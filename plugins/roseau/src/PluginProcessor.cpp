#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// 2 : la fenetre passe de 820 x 480 a 1100 x 640 (0.2.0).
constexpr int stateVersion = 2;

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }

/** Les reglages qui decrivent l'instrument et le joueur, pas le son. */
constexpr const char* reglagesDuProfil[] = { "souffle_source", "souffle_courbe", "souffle_lissage", "glisse_min", "glisse_courbe",
                                             "roulis_repos", "cc_glisse", "tangage_zone", "cc_timbre", "molette" };
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    const auto lire = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    lu = { lire ("son"), lire ("ouverture"), lire ("eclat"), lire ("timbre"), lire ("epaisseur"), lire ("chaleur"),
           lire ("glisse"), lire ("tangage"), lire ("volume"),
           lire ("souffle_source"), lire ("souffle_courbe"), lire ("souffle_lissage"), lire ("glisse_min"),
           lire ("glisse_courbe"), lire ("roulis_repos"), lire ("cc_glisse"), lire ("tangage_zone"), lire ("cc_timbre"),
           lire ("molette") };
    reprendreProfil();
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Les identifiants et leur numero de version (1) ne changent JAMAIS apres une sortie. Un nouveau parametre
    // s'ajoute en fin de liste.
    const auto plage = [&layout] (const char* id, const char* nom, float bas, float haut, float pas, float defaut, const char* unite, float milieu = 0.0f) {
        juce::NormalisableRange<float> etendue (bas, haut, pas);
        if (milieu > 0.0f)
            etendue.setSkewForCentre (milieu);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, texte (nom), etendue, defaut,
            juce::AudioParameterFloatAttributes().withLabel (texte (unite))));
    };
    const auto pourcent = [&plage] (const char* id, const char* nom, float defaut) { plage (id, nom, 0.0f, 100.0f, 0.1f, defaut, "%"); };
    const auto choix = [&layout] (const char* id, const char* nom, const juce::StringArray& liste) {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, texte (nom), liste, 0));
    };
    const auto entier = [&layout] (const char* id, const char* nom, int bas, int haut, int defaut) {
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, texte (nom), bas, haut, defaut));
    };

    choix ("son", "Son", { texte ("Flûte"), "Lead chaud", "Lead psy" });
    pourcent ("ouverture", "Ouverture", 50.0f);
    pourcent ("eclat", "Éclat", 50.0f);
    pourcent ("timbre", "Timbre", 50.0f);
    pourcent ("epaisseur", "Épaisseur", 0.0f);
    pourcent ("chaleur", "Chaleur", 50.0f);
    plage ("glisse", "Glissé", 20.0f, 3000.0f, 1.0f, 1000.0f, "ms", 500.0f);
    pourcent ("tangage", "Tangage", 50.0f);
    plage ("volume", "Volume", -60.0f, 0.0f, 0.01f, -6.0f, "dB");

    choix ("souffle_source", "Source du souffle", { "Automatique", "CC 11", "CC 2", "Pression", "Sans souffle (clavier)" });
    pourcent ("souffle_courbe", "Courbe du souffle", 50.0f);
    plage ("souffle_lissage", "Lissage du souffle", 0.0f, 100.0f, 0.1f, 15.0f, "ms");
    plage ("glisse_min", "Glissé au repos", 1.0f, 200.0f, 1.0f, 20.0f, "ms", 40.0f);
    pourcent ("glisse_courbe", "Courbe du glissé", 50.0f);
    choix ("roulis_repos", "Repos du roulis", { "En bas (0)", "Au milieu (64)" });
    entier ("cc_glisse", "CC du roulis", 0, 127, 76);
    plage ("tangage_zone", "Zone neutre", 0.0f, 80.0f, 1.0f, 15.0f, "%");
    entier ("cc_timbre", "CC du tangage", 0, 127, 75);
    entier ("molette", "Pitch-bend", 1, 96, 2);

    return layout;
}

roseau::Profil PluginProcessor::lireProfil() const noexcept
{
    const auto rang = [] (const std::atomic<float>* p) { return juce::roundToInt (p->load()); };
    roseau::Profil p;
    p.source = static_cast<roseau::Source> (juce::jlimit (0, roseau::nombreDeSources - 1, rang (lu.source)));
    p.courbe = lu.courbe->load() * 0.01f;
    p.lissage = lu.lissage->load() * 0.001f;
    p.glisseMin = lu.glisseMin->load() * 0.001f;
    p.glisseCourbe = lu.glisseCourbe->load() * 0.01f;
    p.roulisAuMilieu = rang (lu.roulisRepos) == 1;
    p.ccGlisse = rang (lu.ccGlisse);
    p.zone = lu.zone->load() * 0.01f;
    p.ccTimbre = rang (lu.ccTimbre);
    p.molette = lu.molette->load();
    return p;
}

roseau::Facade PluginProcessor::lireFacade() const noexcept
{
    roseau::Facade f;
    f.son = juce::roundToInt (lu.son->load());
    f.ouverture = lu.ouverture->load() * 0.01f;
    f.eclat = lu.eclat->load() * 0.01f;
    f.timbre = lu.timbre->load() * 0.01f;
    f.epaisseur = lu.epaisseur->load() * 0.01f;
    f.chaleur = lu.chaleur->load() * 0.01f;
    f.tangage = lu.tangage->load() * 0.01f;
    f.glisseMax = lu.glisse->load() * 0.001f;
    return f;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    instrument.regler (lireProfil(), lireFacade());
    instrument.preparer (sampleRate);
    volume.reset (sampleRate, 20.0f);
    volume.snap (droz::dbToGain (lu.volume->load(), -60.0f));
    publierGestes();
}

void PluginProcessor::publierGestes() noexcept
{
    souffle.store (instrument.souffleLisse(), std::memory_order_relaxed);
    tangage.store (instrument.tangageNormal(), std::memory_order_relaxed);
    roulis.store (instrument.roulisNormal(), std::memory_order_relaxed);
    tempsDeGlisse.store (instrument.tempsDeGlisse(), std::memory_order_relaxed);
    souffleRecu.store (instrument.souffleRecu(), std::memory_order_relaxed);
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

    instrument.regler (lireProfil(), lireFacade());
    volume.setTarget (droz::dbToGain (lu.volume->load(), -60.0f));

    // Par tranches entre deux messages : chaque geste agit a sa place, quelle que soit la taille du bloc.
    float* gauche = buffer.getWritePointer (0);
    float* droite = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;
    int position = 0;
    const auto rendre = [&] (int fin)
    {
        constexpr int tranche = 128;
        float g[tranche], d[tranche];
        while (position < fin)
        {
            const int n = juce::jmin (tranche, fin - position);
            instrument.rendre (g, d, n);
            for (int i = 0; i < n; ++i)
            {
                const float v = volume.next();
                gauche[position + i] = droite != nullptr ? g[i] * v : 0.5f * (g[i] + d[i]) * v;
                if (droite != nullptr)
                    droite[position + i] = d[i] * v;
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
            instrument.noteOn (message.getNoteNumber(), message.getFloatVelocity());
        else if (message.isNoteOff())
            instrument.noteOff (message.getNoteNumber());
        else if (message.isController())
            instrument.controleur (message.getControllerNumber(), message.getControllerValue());
        else if (message.isChannelPressure())
            instrument.pression (message.getChannelPressureValue());
        else if (message.isPitchWheel())
            instrument.hauteurMolette (static_cast<float> (message.getPitchWheelValue() - 8192) / 8192.0f);
    }
    rendre (numSamples);

    for (int ch = 2; ch < numChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    publierGestes();
}

void PluginProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // Contourne, le plugin ne voit plus passer ni souffle ni fin de note : tout au repos, sinon la note repart seule.
    juce::ScopedNoDenormals noDenormals;
    instrument.couper();
    buffer.clear();
    publierGestes();
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

//==============================================================================
juce::File PluginProcessor::fichierDuProfil()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Droz").getChildFile ("Roseau").getChildFile ("profil.xml");
}

bool PluginProcessor::garderProfil() const
{
    juce::XmlElement xml ("PROFIL");
    for (const auto* id : reglagesDuProfil)
        xml.setAttribute (id, static_cast<double> (apvts.getRawParameterValue (id)->load()));
    const auto fichier = fichierDuProfil();
    return fichier.getParentDirectory().createDirectory().wasOk() && xml.writeTo (fichier);
}

void PluginProcessor::reprendreProfil()
{
    // Fichier absent ou abime : les reglages d'usine.
    const auto xml = juce::parseXML (fichierDuProfil());
    if (xml == nullptr || ! xml->hasTagName ("PROFIL"))
        return;
    for (const auto* id : reglagesDuProfil)
        if (auto* parametre = apvts.getParameter (id); parametre != nullptr && xml->hasAttribute (id))
        {
            const auto valeur = static_cast<float> (xml->getDoubleAttribute (id));
            if (std::isfinite (valeur))
                parametre->setValueNotifyingHost (parametre->convertTo0to1 (valeur));
        }
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    state.setProperty ("page", page.load(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // La taille d'une fenetre d'avant la 0.2.0 ne vaut plus rien : ses proportions ont change. Elle repart a neuf.
    const bool ancienne = static_cast<int> (state.getProperty ("version_etat", 1)) < 2;
    const int largeur = ancienne ? 0 : static_cast<int> (state.getProperty ("largeur", 0)), hauteur = ancienne ? 0 : static_cast<int> (state.getProperty ("hauteur", 0));
    const bool connue = largeur > 0 && hauteur > 0;
    if (connue || getActiveEditor() == nullptr) // fenetre ouverte et taille inconnue : elle garde la sienne
    {
        editorWidth = connue ? juce::jlimit (largeurDeBase * 3 / 4, largeurDeBase * 2, largeur) : 0;
        editorHeight = connue ? juce::jlimit (hauteurDeBase * 3 / 4, hauteurDeBase * 2, hauteur) : 0;
    }
    page = juce::jlimit (0, 1, static_cast<int> (state.getProperty ("page", 0)));
    // Un reglage absent de l'etat (projet d'une version plus ancienne) reprend sa valeur par defaut.
    juce::StringArray presents;
    for (const auto& enfant : state)
        presents.add (enfant.getProperty ("id").toString());
    apvts.replaceState (state);
    for (auto* parametre : getParameters())
        if (auto* avecId = dynamic_cast<juce::RangedAudioParameter*> (parametre))
            if (! presents.contains (avecId->getParameterID()))
                avecId->setValueNotifyingHost (avecId->getDefaultValue());
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
