#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 1;
namespace ec = droz::boson::ecoute;
namespace v2 = droz::boson::v2;
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    pEcoute = apvts.getRawParameterValue ("ecoute");
    pSeuil = apvts.getRawParameterValue ("seuil");
    pJeu = apvts.getRawParameterValue ("jeu");
    instance = (uint64_t) juce::Random::getSystemRandom().nextInt64() & 0xffffffffffffull;
    if (instance == 0)
        instance = 1;
    live2 = std::make_unique<v2::Live>();
    zoneEcoute = std::make_unique<ec::Zone>();
    mappeur.telecommander (instance, {});
    analyse.preparer (sr);
}

PluginProcessor::~PluginProcessor()
{
    *vivant = false;
    zoneEcoute->quitter (instance);
    live2->quitter (instance);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    // Identifiants stables a vie apres la premiere sortie.
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "ecoute", 1 }, juce::String::fromUTF8 ("Écoute"), true));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "seuil", 1 }, "Seuil de silence",
                                                             juce::NormalisableRange<float> (-70.0f, -20.0f, 1.0f), -50.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("dB")));
    juce::StringArray jeux;
    for (int j = 0; j < (int) ec::Jeu::nb; ++j)
        jeux.add (juce::String::fromUTF8 (ec::nomJeu ((ec::Jeu) j)));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "jeu", 1 }, "Type de jeu", jeux, 0));
    return layout;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0.0 ? sampleRate : 48000.0;
    analyse.preparer (sr); // hors fil audio : les tampons sont faits ici
    compteurPresence = compteurPublication = 0;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void PluginProcessor::updateTrackProperties (const TrackProperties& p)
{
    const auto n = p.name.value_or (juce::String());
    {
        const juce::SpinLock::ScopedLockType l (verrouNom);
        nomPiste.fill (0);
        n.copyToUTF8 (nomPiste.data(), nomPiste.size() - 1);
    }
    juce::MessageManager::callAsync ([vie = vivant, this, n] { if (vie->load()) mappeur.nommer (n); });
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);
    // Le son passe tel quel : on ne fait que lire le tampon.

    oreille::Hote hote;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            hote.joue = pos->getIsPlaying();
            hote.ppqDebut = pos->getPpqPosition().orFallback (0.0);
            hote.bpm = pos->getBpm().orFallback (120.0);
        }
    analyse.reglerSeuil (pSeuil->load());
    analyse.reglerJeu ((ec::Jeu) juce::jlimit (0, (int) ec::Jeu::nb - 1, (int) pJeu->load()));
    const int nc = juce::jmax (1, getTotalNumInputChannels());
    analyse.traiter (buffer.getArrayOfReadPointers(), juce::jmin (nc, buffer.getNumChannels()), n, hote);

    // Vue de l'interface (le fil audio n'attend jamais)
    {
        const juce::SpinLock::ScopedTryLockType l (verrouVue);
        if (l.isLocked())
            vue = analyse.mesures();
    }

    const bool ecoute = pEcoute->load() > 0.5f;
    const auto ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
    // Presence (Qui ecoute de Cosmogony) et inscription dans les pistes du live, chaque seconde
    compteurPresence += n;
    if (compteurPresence >= (int) sr)
    {
        compteurPresence = 0;
        cosmogonyVivant = boson.meneurVivant (ms);
        if (ecoute)
        {
            boson.envoyer (droz::boson::presence (droz::boson::Source::oreille, instance, JucePlugin_VersionCode));
            v2::Identite id;
            id.source = droz::boson::Source::oreille;
            id.role = v2::Role::musicien;
            {
                const juce::SpinLock::ScopedTryLockType l (verrouNom);
                if (l.isLocked())
                    std::memcpy (id.nom, nomPiste.data(), sizeof (id.nom));
            }
            live2->inscrire (instance, id, ms);
        }
    }
    // Mesures pour Cosmogony, 20 fois par seconde
    compteurPublication += n;
    if (ecoute && compteurPublication >= (int) (sr / 20.0))
    {
        compteurPublication = 0;
        auto m = analyse.mesures();
        ++numero;
        m.numero = numero;
        char nom[v2::tailleNom] {};
        {
            const juce::SpinLock::ScopedTryLockType l (verrouNom);
            if (l.isLocked())
                std::memcpy (nom, nomPiste.data(), sizeof (nom));
        }
        zoneEcoute->publier (instance, nom[0] != 0 ? nom : nullptr, m, ms);
    }
    else if (! ecoute && aPublie)
    {
        zoneEcoute->quitter (instance);
        live2->quitter (instance);
    }
    aPublie = ecoute;
}

ec::Mesures PluginProcessor::mesuresVues()
{
    const juce::SpinLock::ScopedLockType l (verrouVue);
    return vue;
}

juce::String PluginProcessor::nomPisteVu()
{
    const juce::SpinLock::ScopedLockType l (verrouNom);
    return juce::String::fromUTF8 (nomPiste.data());
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("instance_mappage", juce::String::toHexString ((juce::int64) mappeur.instance()), nullptr);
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
    editorWidth = juce::jlimit (420, 1600, static_cast<int> (state.getProperty ("largeur", 560)));
    editorHeight = juce::jlimit (300, 1200, static_cast<int> (state.getProperty ("hauteur", 380)));
    if (const auto im = state.getProperty ("instance_mappage").toString(); im.isNotEmpty())
        mappeur.poserInstance ((uint64_t) im.getHexValue64());
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
