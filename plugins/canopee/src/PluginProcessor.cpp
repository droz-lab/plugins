#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// 2 : les jeunes arbres et le mode Mix. Un etat d'avant n'en dit rien : ils restent a leur valeur de depart, sans effet.
constexpr int stateVersion = 2;

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    roleLu = apvts.getRawParameterValue ("role");
    espaceLu = apvts.getRawParameterValue ("m_espace");
    sortieLue = apvts.getRawParameterValue ("sortie");
    volumeLu = apvts.getRawParameterValue ("volume");
    arbres.lier (apvts);
    effets.greffer (jeunes);
    apvts.addParameterListener ("relacher", this);
}

PluginProcessor::~PluginProcessor()
{
    apvts.removeParameterListener ("relacher", this);
    cancelPendingUpdate();
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Les identifiants et leur numero de version (1) ne changent JAMAIS apres une sortie : les projets et les
    // automations des DAW en dependent. Le libelle, lui, peut changer. Un nouveau parametre s'ajoute en fin de liste.
    // Les roles : dans l'ordre de canopee::Role.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "role", 1 }, texte ("Rôle"),
        juce::StringArray { "Basse", "Accords", texte ("Arpège"), texte ("Mélodie"), "Nappe", "Contrechant", "Batterie", "FX", "Libre" }, nombreDeRoles - 1));
    canopee::ajouterParametres (layout); // les vingt reglages de Humus : chene, tremble, saule, sequoia, pompe
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "m_espace", 1 }, "Espace", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sortie", 1 }, "Sortie", juce::StringArray { "Son et queues", "Queues seules" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 }, "Volume", juce::NormalisableRange<float> (-60.0f, 6.0f, 0.01f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    canopee::ajouterJeunesArbres (layout); // depuis la 0.2.0
    return layout;
}

canopee::Reglages PluginProcessor::lire() const noexcept
{
    auto r = arbres.lire (bpm.load (std::memory_order_relaxed), aRelacher.load (std::memory_order_relaxed));
    r.espace = 0.01f * espaceLu->load();
    if (! enMix())
    {
        r.role = role();
        r.direct = sortieLue->load() < 0.5f; // en Mix, le morceau passe toujours
    }
    return r;
}

double PluginProcessor::getTailLengthSeconds() const
{
    const auto r = lire();
    double queue = r.sequoia.dose > 0.0f ? 12.0 : 0.0;
    if (r.ginkgo.dose > 0.0f)
        queue += 8.0; // tenue, la boucle s'arrete huit secondes apres le dernier son
    if (r.saule.dose > 0.0f)
    {
        // Jusqu'a -60 dB, compte a 60 a la noire, une minute au plus.
        const double retours = juce::jlimit (0.01, 0.97, 0.97 * (double) r.saule.retours);
        queue += juce::jmin (60.0, canopee::noires (r.saule.pas) * (1.0 + std::ceil (-3.0 / std::log10 (retours))));
    }
    return queue;
}

float PluginProcessor::gainDeSortie() const noexcept
{
    // Au centieme de dB, le pas du reglage : selon la machine, 0 dB arrive ici a un millionieme pres, et le son ne
    // ressortirait plus au bit pres.
    return droz::dbToGain (0.01f * std::round (100.0f * volumeLu->load()), -60.0f);
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    frequence = sampleRate > 0.0 ? sampleRate : 48000.0;
    effets.preparer (frequence);
    effets.regler (lire());
    live.preparer (boson);
    volume.reset (frequence, 20.0f);
    volume.snap (gainDeSortie());
    noires = 0.0;
    ouverturePompe = 1.0f;
    ouvertureDuLive = 0.0f;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void PluginProcessor::suivre (int numSamples)
{
    double tempo = 0.0;
    bool lecture = false;
    if (auto* tete = getPlayHead())
        if (const auto info = tete->getPosition())
        {
            tempo = info->getBpm().orFallback (0.0);
            if (const auto ppq = info->getPpqPosition())
            {
                noires = *ppq;
                lecture = info->getIsPlaying();
            }
        }
    if (std::isfinite (tempo) && tempo > 0.0)
        bpm.store (juce::jlimit (20.0, 999.0, tempo), std::memory_order_relaxed);
    effets.transport (tempo, noires, lecture);
    live.ecouter (boson, effets, numSamples / frequence, false, lecture, noires, juce::Time::getMillisecondCounter() + 1);
    auto reglages = lire();
    reglages.ouverture = live.ouvertureDesQueues();
    effets.regler (reglages);
    ouvertureDuLive.store (reglages.ouverture, std::memory_order_relaxed);
    sourceDuKick.store (live.source(), std::memory_order_relaxed);
}

void PluginProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() == 0 || buffer.getNumSamples() == 0)
        return;
    // Le son passe tel quel. Les queues finissent en silence : sinon elles ressortiraient au reveil.
    suivre (buffer.getNumSamples());
    for (int debut = 0; debut < buffer.getNumSamples(); debut += tranche)
    {
        gauche.fill (0.0f);
        droite.fill (0.0f);
        effets.rendre (gauche.data(), droite.data(), juce::jmin (tranche, buffer.getNumSamples() - debut));
    }
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());
    const int numChannels = juce::jmin (2, buffer.getNumChannels()), numSamples = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    suivre (numSamples);
    volume.setTarget (gainDeSortie());

    const bool montrer = ecoutes.load (std::memory_order_relaxed) > 0;
    canopee::Prises p;
    for (int a = 0; a < canopee::Prises::nombre; ++a)
        p.arbres[a] = prises[(size_t) a].data();
    auto* g = buffer.getWritePointer (0);
    auto* d = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int debut = 0; debut < numSamples; debut += tranche)
    {
        const int n = juce::jmin (tranche, numSamples - debut);
        for (int i = 0; i < n; ++i)
        {
            const float x = g[debut + i], y = d != nullptr ? d[debut + i] : x;
            // Une valeur non finie ne doit pas entrer dans une queue.
            gauche[(size_t) i] = std::isfinite (x) ? x : 0.0f;
            droite[(size_t) i] = std::isfinite (y) ? y : 0.0f;
        }
        effets.rendre (gauche.data(), droite.data(), n, montrer ? &p : nullptr);
        for (int i = 0; i < n; ++i)
        {
            const float v = volume.next(), sg = gauche[(size_t) i], sd = droite[(size_t) i];
            g[debut + i] = (d != nullptr ? sg : 0.5f * (sg + sd)) * v;
            if (d != nullptr)
                d[debut + i] = sd * v;
        }
        if (montrer)
        {
            const auto tete = teteEcoute.load (std::memory_order_relaxed);
            for (size_t a = 0; a < prises.size(); ++a)
                for (int i = 0; i < n; ++i)
                {
                    const auto ou = (tete + (std::uint32_t) i) & (std::uint32_t) (tailleEcoute - 1);
                    ecoute[a][0][ou].store (prises[a][(size_t) i].g, std::memory_order_relaxed);
                    ecoute[a][1][ou].store (prises[a][(size_t) i].d, std::memory_order_relaxed);
                }
            teteEcoute.store (tete + (std::uint32_t) n, std::memory_order_release);
        }
    }
    lieu.store (effets.lieu(), std::memory_order_relaxed);
    ouverturePompe.store (effets.ouverturePompe(), std::memory_order_relaxed);
}

//==============================================================================
PluginProcessor::Valeurs PluginProcessor::valeursDe (int numero, canopee::Role pourQui) const
{
    const bool aucun = numero < 1 || numero > humus::nombreDePresets;
    Valeurs v;
    canopee::poserDosageHuit (aucun ? canopee::Reglages {} : canopee::dosageHuit (humus::preset (numero).id, pourQui), [this, &v] (const char* id, float valeur) {
        if (auto* p = apvts.getParameter (id))
            v.emplace_back (p, p->getNormalisableRange().snapToLegalValue (valeur));
    });
    return v;
}

PluginProcessor::Valeurs PluginProcessor::valeursDuMoment() const
{
    auto v = valeursDe (0, canopee::Role::libre);
    for (auto& [parametre, valeur] : v)
        valeur = parametre->convertFrom0to1 (parametre->getValue());
    return v;
}

void PluginProcessor::appliquer (const Valeurs& v)
{
    for (const auto& [parametre, valeur] : v)
        if (const float n = parametre->convertTo0to1 (valeur); ! juce::approximatelyEqual (n, parametre->getValue()))
        {
            parametre->beginChangeGesture();
            parametre->setValueNotifyingHost (n);
            parametre->endChangeGesture();
        }
}

bool PluginProcessor::pareil (const Valeurs& v)
{
    for (const auto& [parametre, valeur] : v)
        if (std::abs (parametre->convertTo0to1 (valeur) - parametre->getValue()) > 1.0e-4f)
            return false;
    return true;
}

bool PluginProcessor::presetModifie() const { return presetCourant() > 0 && ! pareil (valeursDe (presetCourant(), role())); }

void PluginProcessor::poserPreset (int numero)
{
    numero = juce::jlimit (1, humus::nombreDePresets, numero);
    const auto neuf = valeursDe (numero, role());
    if (numero == presetCourant() && pareil (neuf))
        return;
    avant = valeursDuMoment();
    avantPerime = false;
    presetAvant = presetCourant();
    preset = numero;
    appliquer (neuf);
}

void PluginProcessor::revenir()
{
    if (! peutRevenir())
        return;
    auto maintenant = valeursDuMoment();
    appliquer (avant);
    avant = std::move (maintenant);
    presetAvant = preset.exchange (presetAvant);
}

void PluginProcessor::roleChoisi (canopee::Role ancien)
{
    roleFixe = true;
    if (presetCourant() > 0 && pareil (valeursDe (presetCourant(), ancien)))
        appliquer (valeursDe (presetCourant(), role()));
}

canopee::Role PluginProcessor::roleDuNom (const juce::String& nom)
{
    using R = canopee::Role;
    const auto n = nom.toLowerCase().replaceCharacters (texte ("éèêàâôîïûç"), "eeeaaoiiuc");
    // Le premier mot trouve dans cet ordre : « contrechant » avant tout, « basse » avant « batterie ».
    static constexpr std::pair<const char*, R> mots[] = {
        { "contrechant", R::contrechant }, { "counter", R::contrechant }, { "bass", R::basse }, { "accord", R::accords }, { "chord", R::accords },
        { "stab", R::accords }, { "skank", R::accords }, { "arp", R::arpege }, { "melod", R::melodie }, { "lead", R::melodie }, { "nappe", R::nappe },
        { "batterie", R::batterie }, { "drum", R::batterie }, { "kick", R::batterie }, { "perc", R::batterie }, { "pad", R::nappe }, { "fx", R::fx }, { "effet", R::fx }
    };
    for (const auto& [mot, r] : mots)
        if (n.contains (mot))
            return r;
    return R::libre;
}

void PluginProcessor::updateTrackProperties (const TrackProperties& piste)
{
    if (! piste.name.has_value())
        return;
    {
        const juce::ScopedLock garde (verrouDuNom);
        nomDePiste = *piste.name;
    }
    nomArrive = true;
    triggerAsyncUpdate(); // l'hote peut appeler d'un autre fil que celui de l'interface
}

void PluginProcessor::parameterChanged (const juce::String&, float valeur)
{
    // « Tout relacher » depuis un controleur ou une automation : le son est rendu tout de suite (Huit.h), les potards suivent,
    // et le bouton remonte seul, pret pour l'appui suivant.
    if (valeur > 0.5f)
    {
        aRelacher = true;
        triggerAsyncUpdate();
    }
}

void PluginProcessor::toutRelacher()
{
    const auto remettre = [this] (const juce::String& id) {
        if (auto* p = apvts.getParameter (id); p != nullptr && ! juce::approximatelyEqual (p->getValue(), p->getDefaultValue()))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getDefaultValue());
            p->endChangeGesture();
        }
    };
    for (int i = 0; i < canopee::nombreDArbres; ++i)
    {
        remettre (juce::String ("mix_") + canopee::nomDArbre (i));
        remettre (juce::String ("tenir_") + canopee::nomDArbre (i));
    }
    remettre ("mix_pompe");
    remettre ("relacher");
    aRelacher = false;
}

void PluginProcessor::handleAsyncUpdate()
{
    if (aRelacher.load())
        toutRelacher();
    if (nomArrive.exchange (false))
        suivreLeNom();
}

void PluginProcessor::suivreLeNom()
{
    // Un role pose par l'hote (automation, controleur) compte aussi comme choisi.
    if (roleFixe.load())
        return;
    juce::String nom;
    {
        const juce::ScopedLock garde (verrouDuNom);
        nom = nomDePiste;
    }
    const auto trouve = roleDuNom (nom), ancien = role();
    auto* p = apvts.getParameter ("role");
    if (trouve == canopee::Role::libre || ancien != canopee::Role::libre || p == nullptr)
        return;
    p->setValueNotifyingHost (p->convertTo0to1 ((float) trouve));
    roleChoisi (ancien);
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
    state.setProperty ("role_fixe", roleFixe.load(), nullptr);
    // Par son identifiant : la liste peut changer d'ordre, pas lui.
    state.setProperty ("preset", presetCourant() > 0 ? humus::preset (presetCourant()).id : "", nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // Ici : convertir les anciens formats si state["version_etat"] < stateVersion.
    const auto taille = [&state] (const char* nom, int base) {
        const int v = state.getProperty (nom, 0);
        return v <= 0 ? 0 : juce::jlimit (base * 3 / 4, base * 2, v);
    };
    editorWidth = taille ("largeur", PluginEditor::largeurBase);
    editorHeight = taille ("hauteur", PluginEditor::hauteurBase);
    // Un projet range avec un role garde ce role, meme si sa piste change de nom ; sans role choisi, le nom peut encore parler.
    roleFixe = (bool) state.getProperty ("role_fixe", true);
    const auto id = state.getProperty ("preset", {}).toString();
    int trouve = 0;
    for (int n = 1; n <= humus::nombreDePresets; ++n)
        if (id == humus::preset (n).id)
            trouve = n;
    preset = trouve;
    avantPerime = true; // ces reglages-la etaient ceux d'un autre etat
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
