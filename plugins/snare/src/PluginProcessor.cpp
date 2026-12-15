#include "PluginProcessor.h"
#include "PluginEditor.h"


namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 1;
} // namespace

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", snare::creerLayout())
{
    hote.attacher (apvts);
    hote.lire (params);
    hote.lire (master);
    moteur.setParams (params);
    modele = std::make_unique<snare::ModeleSnare> (apvts, *this);
}

PluginProcessor::~PluginProcessor()
{
    modele = nullptr;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    frequenceCourante.store (sampleRate);
    moteur.prepare (sampleRate);
    chaine.prepare (sampleRate, samplesPerBlock);
    travail.setSize (2, std::max (64, samplesPerBlock), false, true, false);
    aCaler = true;
    {
        const juce::SpinLock::ScopedLockType l (verrouModele);
        nouveauModele.store (true);
    }
}

void PluginProcessor::publier (const snare::Modele& m)
{
    const juce::SpinLock::ScopedLockType l (verrouModele);
    aPublier = m;
    nouveauModele.store (true);
}

void PluginProcessor::auditionner (snare::EchPtr e)
{
    audition.store (e.get());
    auditionNeuve.store (true);
    if (e != nullptr)
        auditionsGardees.push_back (std::move (e));
    // le fil audio peut encore lire les precedentes un instant : on en garde quelques-unes
    while (auditionsGardees.size() > 6)
        auditionsGardees.pop_front();
}

void PluginProcessor::rendre (float* L, float* R, int n) noexcept
{
    // rendu par morceaux de la taille du tampon de travail, puis ajout dans la sortie
    for (int pos = 0; pos < n;)
    {
        const int k = std::min (travail.getNumSamples(), n - pos);
        float* tl = travail.getWritePointer (0);
        float* tr = travail.getWritePointer (1);
        moteur.rendre (tl, tr, k);
        for (int i = 0; i < k; ++i)
        {
            L[pos + i] += tl[i];
            R[pos + i] += tr[i];
        }
        pos += k;
    }
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int canaux = buffer.getNumChannels();
    if (n <= 0 || canaux <= 0)
        return;
    buffer.clear();

    if (nouveauModele.load())
    {
        const juce::SpinLock::ScopedTryLockType l (verrouModele);
        if (l.isLocked())
        {
            moteur.setModele (aPublier);
            nouveauModele.store (false);
        }
    }
    hote.lire (params);
    hote.lire (master);
    moteur.setParams (params);
    if (aCaler)
    {
        moteur.caler();
        chaine.caler (master);
        aCaler = false;
    }

    // position de l'hote : meme passage du morceau = memes micro-variations
    juce::int64 temps = -1;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (pos->getIsPlaying())
                if (auto t = pos->getTimeInSamples())
                    temps = *t;

    float* L = buffer.getWritePointer (0);
    float* R = canaux > 1 ? buffer.getWritePointer (1) : nullptr;
    // en mono, la droite est rendue dans le meme canal (somme), moyennee avant la chaine master
    float* droite = R != nullptr ? R : L;

    auto declencher = [&] (int offset, int note, float vel) {
        snare::OptionsCoup o;
        o.note = note;
        o.velocite = vel;
        o.graine = temps >= 0 ? static_cast<std::uint32_t> ((temps + offset) & 0x7fffffff) * 2654435761u + 1u
                              : compteurCoups++;
        moteur.declencher (o);
    };

    int pos = 0;
    if (ecouteDemandee.exchange (false))
        declencher (0, 60, 1.0f);
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (! msg.isNoteOn())
            continue; // one-shot : le relachement est ignore
        const int ici = std::clamp (meta.samplePosition, 0, n);
        if (ici > pos)
        {
            rendre (L + pos, droite + pos, ici - pos);
            pos = ici;
        }
        declencher (ici, msg.getNoteNumber(), msg.getFloatVelocity());
    }
    if (pos < n)
        rendre (L + pos, droite + pos, n - pos);

    // audition d'un sample de la Bibliotheque (avant le master : on l'entend comme le layer)
    if (auditionNeuve.exchange (false))
        auditionPos = 0.0;
    if (const auto* a = audition.load())
    {
        const double pas = a->sr / frequenceCourante.load();
        for (int i = 0; i < n; ++i)
        {
            const int j = static_cast<int> (auditionPos);
            if (j >= a->taille() - 1)
            {
                audition.store (nullptr);
                break;
            }
            const float f = static_cast<float> (auditionPos - j);
            const float g = a->g[static_cast<size_t> (j)] + f * (a->g[static_cast<size_t> (j + 1)] - a->g[static_cast<size_t> (j)]);
            const float d = a->stereo() ? a->d[static_cast<size_t> (j)] + f * (a->d[static_cast<size_t> (j + 1)] - a->d[static_cast<size_t> (j)]) : g;
            L[i] += 0.7f * g;
            if (R != nullptr)
                R[i] += 0.7f * d;
            auditionPos += pas;
        }
    }

    if (R != nullptr)
        chaine.traiter (L, R, n, master);
    else
    {
        // mono : les deux canaux ont ete sommes dans L ; la chaine travaille en stereo sur une copie
        for (int done = 0; done < n;)
        {
            const int k = std::min (travail.getNumSamples(), n - done);
            float* a = travail.getWritePointer (0);
            float* b = travail.getWritePointer (1);
            for (int i = 0; i < k; ++i)
                a[i] = b[i] = 0.5f * L[done + i];
            chaine.traiter (a, b, k, master);
            for (int i = 0; i < k; ++i)
                L[done + i] = 0.5f * (a[i] + b[i]);
            done += k;
        }
    }

    genVue.store (moteur.generationMin());
    posCoup.store (moteur.positionDernierCoup());
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    state.appendChild (modele->versArbre (true), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // version_etat 1 : format actuel.
    editorWidth = juce::jlimit (largeurMin, largeurMax, static_cast<int> (state.getProperty ("largeur", 1180)));
    editorHeight = juce::jlimit (hauteurMin, hauteurMax, static_cast<int> (state.getProperty ("hauteur", 820)));
    const auto m = state.getChildWithName ("MODELE").createCopy();
    state.removeChild (state.getChildWithName ("MODELE"), nullptr);
    apvts.replaceState (state);
    if (m.isValid())
    {
        juce::String err;
        modele->depuisArbre (m, err);
        if (err.isNotEmpty())
            modele->dire (juce::String::fromUTF8 ("Projet rouvert, ") + err);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
