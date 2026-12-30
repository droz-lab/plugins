#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// 1 : volume seul (0.1.0). 2 : les reglages de la voix (0.2.0), ajoutes avec leur valeur par defaut.
constexpr int stateVersion = 2;

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    const auto lire = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    lu = { lire ("volume"), lire ("a_forme"), lire ("a_epaisseur"), lire ("f1_coupure"), lire ("f1_resonance"),
           lire ("f1_env"), lire ("duree"), lire ("saturation"), lire ("role"), lire ("geste"), lire ("f1_type"),
           lire ("glisse"), lire ("glisse_mode"), lire ("accent"), lire ("f1_suivi"), lire ("a_phase") };
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Les identifiants et leur numero de version (1) ne changent JAMAIS apres une sortie : les projets et les
    // automations des DAW en dependent. Le libelle, lui, peut changer (il changera avec le theme, palier 5).
    // Un nouveau parametre s'ajoute en fin de liste. Prefixes : a_ = premiere couche, f1_ = premier filtre.
    const auto pourcent = [&layout] (const char* id, const char* nom, float defaut) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, texte (nom), juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), defaut,
            juce::AudioParameterFloatAttributes().withLabel ("%")));
    };
    const auto choix = [&layout] (const char* id, const char* nom, const juce::StringArray& liste) {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, texte (nom), liste, 0));
    };

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 },
        "Volume",
        juce::NormalisableRange<float> (-60.0f, 0.0f, 0.01f),
        -6.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    pourcent ("a_forme", "Forme", 0.0f);
    pourcent ("a_epaisseur", "Épaisseur", 0.0f);
    // Coupure : echelle logarithmique, une octave prend la meme course partout.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "f1_coupure", 1 },
        "Coupure",
        juce::NormalisableRange<float> (
            20.0f, 20000.0f,
            [] (float debut, float fin, float n) { return debut * std::pow (fin / debut, n); },
            [] (float debut, float fin, float v) { return std::log (v / debut) / std::log (fin / debut); },
            [] (float debut, float fin, float v) { return juce::jlimit (debut, fin, v); }),
        300.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
            [] (float v, int) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) : juce::String (v / 1000.0f, 2) + " k"; })));
    pourcent ("f1_resonance", "Résonance", 25.0f);
    pourcent ("f1_env", "Balayage", 55.0f);
    pourcent ("duree", "Durée", 50.0f);
    pourcent ("saturation", "Saturation", 20.0f);

    choix ("role", "Rôle", { "Basse", "Libre" });
    choix ("geste", "Geste", { texte ("Frappé"), texte ("Pincé"), texte ("Soufflé"), texte ("Frotté"), "Tenu" });
    choix ("f1_type", "Filtre", { texte ("Échelle 24 dB"), "Passe-bas 12 dB", "Passe-bande", "Passe-haut" });
    {
        juce::NormalisableRange<float> plage (0.0f, 1000.0f, 1.0f);
        plage.setSkewForCentre (150.0f);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { "glisse", 1 }, texte ("Glissé"), plage, 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("ms")));
    }
    choix ("glisse_mode", "Quand glisser", { texte ("Notes liées"), "Toujours" });
    pourcent ("accent", "Accent", 50.0f);
    pourcent ("f1_suivi", "Suivi", 50.0f);
    choix ("a_phase", "Départ d'onde", { texte ("Remis à zéro"), "Libre" });

    return layout;
}

humus::Reglages PluginProcessor::lireReglages() const noexcept
{
    const auto rang = [] (const std::atomic<float>* p) { return juce::roundToInt (p->load()); };
    humus::Reglages r;
    r.forme = lu.forme->load() * 0.01f;
    r.epaisseur = lu.epaisseur->load() * 0.01f;
    r.coupure = lu.coupure->load();
    r.resonance = lu.resonance->load() * 0.01f;
    r.balayage = lu.balayage->load() * 0.01f;
    r.duree = lu.duree->load() * 0.01f;
    r.saturation = lu.saturation->load() * 0.01f;
    r.glisse = lu.glisse->load() * 0.001f;
    r.accent = lu.accent->load() * 0.01f;
    r.suivi = lu.suivi->load() * 0.01f;
    r.role = rang (lu.role) == 0 ? humus::Role::basse : humus::Role::libre;
    r.geste = static_cast<humus::Geste> (juce::jlimit (0, 4, rang (lu.geste)));
    r.filtre = static_cast<humus::TypeFiltre> (juce::jlimit (0, 3, rang (lu.filtre)));
    r.modeGlisse = rang (lu.modeGlisse) == 0 ? humus::ModeGlisse::liees : humus::ModeGlisse::toujours;
    r.phaseZero = rang (lu.phase) == 0;
    return r;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    moteur.preparer (sampleRate);
    moteur.regler (lireReglages());
    volume.reset (sampleRate, 20.0f);
    volume.snap (droz::dbToGain (lu.volume->load(), -60.0f));
    niveauSortie = 0.0f;
    voixActives = 0;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Instrument : pas d'entree audio, sortie mono ou stereo.
    const auto out = layouts.getMainOutputChannelSet();
    return layouts.getMainInputChannelSet().isDisabled()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0)
        return;

    moteur.regler (lireReglages());
    volume.setTarget (droz::dbToGain (lu.volume->load(), -60.0f));

    // Le son se calcule par tranches entre deux messages MIDI : chaque note part a l'echantillon pres, quelle que
    // soit la taille du bloc (l'export sonne comme l'ecoute). Sortie mono : la demi-somme des deux canaux.
    float* gauche = buffer.getWritePointer (0);
    float* droite = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;
    float crete = 0.0f;
    int position = 0;
    const auto rendre = [&] (int fin)
    {
        constexpr int tranche = 128;
        float g[tranche], d[tranche];
        while (position < fin)
        {
            const int n = juce::jmin (tranche, fin - position);
            moteur.rendre (g, d, n);
            for (int i = 0; i < n; ++i)
            {
                const float v = volume.next();
                if (droite != nullptr)
                {
                    gauche[position + i] = g[i] * v;
                    droite[position + i] = d[i] * v;
                }
                else
                    gauche[position + i] = 0.5f * (g[i] + d[i]) * v;
                crete = juce::jmax (crete, std::abs (g[i] * v), std::abs (d[i] * v));
            }
            position += n;
        }
    };

    for (const auto meta : midi)
    {
        rendre (juce::jlimit (position, numSamples, meta.samplePosition));
        if (meta.numBytes > 3)
            continue; // SysEx : rien pour nous, et le lire en juce::MidiMessage allouerait
        const auto message = meta.getMessage();
        if (message.isNoteOn())
            moteur.noteOn (message.getNoteNumber(), message.getFloatVelocity());
        else if (message.isNoteOff())
            moteur.noteOff (message.getNoteNumber());
        else if (message.isAllNotesOff() || message.isAllSoundOff())
            moteur.toutRelacher();
    }
    rendre (numSamples);

    for (int ch = 2; ch < numChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    niveauSortie.store (crete, std::memory_order_relaxed);
    voixActives.store (moteur.voixActives(), std::memory_order_relaxed);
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

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // Etat de la 0.1.0 (version 1) : il ne porte que le volume. Rien a convertir, les reglages de la voix
    // absents gardent leur valeur par defaut. La fenetre de la 0.1.0 etait plus petite que le minimum actuel.
    editorWidth = juce::jlimit (656, 1640, static_cast<int> (state.getProperty ("largeur", 820)));
    editorHeight = juce::jlimit (384, 960, static_cast<int> (state.getProperty ("hauteur", 480)));
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
