#include "ExportAudio.h"

#include "Sequenceur.h"

juce::Optional<juce::AudioPlayHead::PositionInfo> ExportAudio::Tete::getPosition() const
{
    PositionInfo p;
    p.setPpqPosition (ppq);
    p.setPpqPositionOfLastBarStart (std::floor (ppq * den / (4.0 * num)) * 4.0 * num / den);
    p.setBpm (bpm);
    p.setTimeSignature (TimeSignature { num, den });
    p.setIsPlaying (true);
    return p;
}

bool ExportAudio::lancer (PluginProcessor& source, const juce::File& fichier, int nbMesures, bool parGroupe)
{
    if (occupe())
        return false;
    waitForThreadToExit (-1);
    juce::MemoryBlock etat;
    source.getStateInformation (etat);
    copie = std::make_unique<PluginProcessor> (true);
    copie->setStateInformation (etat.getData(), (int) etat.getSize());
    copie->refaireSnaresYoy(); // la copie n'a pas d'horloge
    copie->setNonRealtime (true);
    copie->seq->baseMasque = source.seq->baseMasque.load();
    copie->seq->suspendus = source.seq->suspendus.load(); // « Tel quel » s'exporte comme il s'entend
    copie->accorder();
    copie->tonique = source.tonique.load();
    cible = fichier.withFileExtension ("wav");
    mesures = nbMesures;
    ecrits.clear();
    sr = source.frequence.load();
    const double bpm = source.seq->hostBpm.load(), noires = source.seq->mesurePpq();
    tete.bpm = bpm > 1.0 ? bpm : 120.0;
    tete.den = std::abs (noires - std::round (noires)) < 0.01 ? 4 : 8;
    tete.num = std::max (1, juce::roundToInt (noires * tete.den / 4.0));
    groupes.clear();
    pistesDuGroupe.assign (ddm::nbPistes, -1);
    const auto m = copie->modele();
    for (int i = 0; i < ddm::nbPistes; ++i)
        if (const auto& p = m.r.pistes[(size_t) i]; p.active != 0)
            pistesDuGroupe[(size_t) i] = p.groupe;
    if (parGroupe)
        for (int g = 0; g < droz::kit::maxGroupes; ++g)
            if (std::find (pistesDuGroupe.begin(), pistesDuGroupe.end(), g) != pistesDuGroupe.end())
                groupes.push_back ({ g, m.nomGroupe (g) });
    startThread (juce::Thread::Priority::background);
    return true;
}

void ExportAudio::run()
{
    if (groupes.empty())
    {
        if (rendre (cible))
            ecrits.add (cible);
    }
    else
    {
        std::vector<float> coupe;
        for (int i = 0; i < ddm::nbPistes; ++i)
            coupe.push_back (copie->parametre (i, "coupe")->getValue());
        for (const auto& [g, nom] : groupes)
        {
            for (int i = 0; i < ddm::nbPistes; ++i)
                copie->parametre (i, "coupe")->setValueNotifyingHost (pistesDuGroupe[(size_t) i] == g ? coupe[(size_t) i] : 1.0f);
            // Deux groupes du meme nom, ou un export d'avant : on n'ecrase rien
            const auto f = cible.getSiblingFile (juce::File::createLegalFileName (cible.getFileNameWithoutExtension() + " - " + nom) + ".wav").getNonexistentSibling();
            if (! threadShouldExit() && rendre (f))
                ecrits.add (f);
        }
    }
    if (! threadShouldExit())
        triggerAsyncUpdate();
}

bool ExportAudio::rendre (const juce::File& f)
{
    // A cote d'abord : un disque plein ou un arret n'abime pas le fichier d'avant
    juce::TemporaryFile provisoire (f);
    std::unique_ptr<juce::OutputStream> flux = provisoire.getFile().createOutputStream();
    if (flux == nullptr)
        return false;
    juce::WavAudioFormat wav;
    auto ecrivain = wav.createWriterFor (flux, juce::AudioFormatWriterOptions {}.withSampleRate (sr).withNumChannels (2).withBitsPerSample (24));
    if (ecrivain == nullptr)
        return false;
    constexpr int bloc = 512;
    tete.ppq = 0.0;
    copie->setPlayHead (&tete);
    copie->setRateAndBufferSizeDetails (sr, bloc);
    copie->prepareToPlay (sr, bloc);
    juce::AudioBuffer<float> b (std::max (copie->getTotalNumInputChannels(), copie->getTotalNumOutputChannels()), bloc);
    juce::MidiBuffer midi;
    const auto total = (juce::int64) std::llround (mesures * 4.0 * tete.num / tete.den * 60.0 / tete.bpm * sr);
    bool ok = true;
    int latence = copie->getLatencySamples();
    for (juce::int64 fait = 0, rendus = 0; fait < total && ok && ! threadShouldExit(); rendus += bloc)
    {
        tete.ppq = (double) rendus / sr * tete.bpm / 60.0;
        b.clear();
        midi.clear();
        copie->processBlock (b, midi);
        const int saut = std::min (latence, bloc), n = (int) std::min<juce::int64> (bloc - saut, total - fait);
        latence -= saut;
        ok = n <= 0 || ecrivain->writeFromAudioSampleBuffer (b, saut, n);
        fait += n;
    }
    copie->setPlayHead (nullptr);
    ecrivain.reset();
    return ok && ! threadShouldExit() && provisoire.overwriteTargetFileWithTemporary();
}

void ExportAudio::handleAsyncUpdate()
{
    waitForThreadToExit (-1);
    copie = nullptr;
    if (fini)
        fini (ecrits);
}
