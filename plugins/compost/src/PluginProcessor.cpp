#include "PluginProcessor.h"
#include "Savoir.h"
#include "PluginEditor.h"

#include <cmath>

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 1;
constexpr double pasEnNoires = 0.25; // un pas = une double croche
constexpr double tolerancePpq = 1.0e-3;

int choix (const std::atomic<float>* p, int max) noexcept
{
    return juce::jlimit (0, max, juce::roundToInt (p->load()));
}
} // namespace

Partage& partage() noexcept
{
    static Partage commun;
    return commun;
}

juce::StringArray PluginProcessor::nomsDesRoles()
{
    return { "Basse", "Accords", juce::String::fromUTF8 ("Arpège"), juce::String::fromUTF8 ("Mélodie") };
}

juce::StringArray PluginProcessor::nomsDesNotes()
{
    return { "Do", "Do#", juce::String::fromUTF8 ("Ré"), juce::String::fromUTF8 ("Ré#"), "Mi", "Fa",
             "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout()),
      baseValide (compost_plugin::baseEmbarquee().valide())
{
    pMode = apvts.getRawParameterValue ("mode");
    pRole = apvts.getRawParameterValue ("role");
    pTonique = apvts.getRawParameterValue ("tonique");
    pSortie = apvts.getRawParameterValue ("sortie");
    pTemoin = apvts.getRawParameterValue ("temoin");
    partage().instances.fetch_add (1);
}

PluginProcessor::~PluginProcessor()
{
    declarerChef (false);
    partage().instances.fetch_sub (1);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Identifiants et numeros de version : figes a la premiere sortie (0.0.1). Les libelles peuvent changer.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "mode", 1 }, "Mode", juce::StringArray { "Chef", "Pupitre" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "role", 1 }, juce::String::fromUTF8 ("Rôle"), nomsDesRoles(), 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tonique", 1 }, "Tonique", nomsDesNotes(), 9));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sortie", 1 }, "Sortie",
        juce::StringArray { juce::String::fromUTF8 ("Son rôle"), juce::String::fromUTF8 ("Tous les rôles") }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "temoin", 1 },
        juce::String::fromUTF8 ("Témoin"),
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    return layout;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    frequence = sampleRate > 0.0 ? sampleRate : 48000.0;
    temoin.reset (frequence, 20.0f);
    temoin.snap (pTemoin->load() * 0.01f);

    const auto coef = [this] (double secondes) { return static_cast<float> (std::exp (-1.0 / (secondes * frequence))); };
    coefAttaque = coef (0.002);
    coefTenue = coef (0.35);
    coefRelache = coef (0.03);

    sortieMidi.ensureSize (16384);
    sortieMidi.clear();
    for (auto& a : actives)
        a.tenue = false;
    for (auto& v : voix)
        v = {};
    enLecture = false;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet().isDisabled();
}

void PluginProcessor::declarerChef (bool chef) noexcept
{
    if (chef == chefDeclare)
        return;
    chefDeclare = chef;
    if (chef)
        partage().chefs.fetch_add (1);
    else
        partage().chefs.fetch_sub (1);
}

//==============================================================================
void PluginProcessor::voixOn (int canal, int hauteur, int velocite) noexcept
{
    Voix* cible = &voix[0];
    for (auto& v : voix)
    {
        if (v.libre)
        {
            cible = &v;
            break;
        }
        if (v.enveloppe < cible->enveloppe)
            cible = &v; // toutes prises : on reprend la plus faible
    }
    cible->libre = false;
    cible->tenue = true;
    cible->attaque = true;
    cible->canal = canal;
    cible->hauteur = hauteur;
    cible->phase = 0.0;
    cible->increment = 440.0 * std::pow (2.0, (hauteur - 69) / 12.0) / frequence;
    cible->niveau = 0.17f * static_cast<float> (velocite) / 127.0f; // -12 dBFS au plus par voix, harmoniques comprises
}

void PluginProcessor::voixOff (int canal, int hauteur) noexcept
{
    for (auto& v : voix)
        if (! v.libre && v.tenue && v.canal == canal && v.hauteur == hauteur)
            v.tenue = false;
}

PluginProcessor::Active* PluginProcessor::jouer (int canal, const compost_essai::Note& note, double debutPpq, int echantillon) noexcept
{
    const int hauteur = juce::jlimit (0, 127, note.hauteur);
    for (auto& a : actives)
    {
        if (a.tenue)
            continue;
        a.tenue = true;
        a.canal = canal;
        a.hauteur = hauteur;
        a.finPpq = debutPpq + note.duree * pasEnNoires;
        sortieMidi.addEvent (juce::MidiMessage::noteOn (canal, hauteur, static_cast<juce::uint8> (juce::jlimit (1, 127, note.velocite))),
                             echantillon);
        return &a;
    }
    return nullptr; // table pleine : la note n'est pas jouee, plutot qu'un note-on sans note-off
}

void PluginProcessor::toutCouper (int echantillon) noexcept
{
    for (auto& a : actives)
    {
        if (! a.tenue)
            continue;
        a.tenue = false;
        sortieMidi.addEvent (juce::MidiMessage::noteOff (a.canal, a.hauteur), echantillon);
    }
}

void PluginProcessor::rendreTemoin (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numChannels == 0)
        return;

    temoin.setTarget (pTemoin->load() * 0.01f);
    auto* gauche = buffer.getWritePointer (0);
    constexpr double deuxPi = 6.283185307179586;

    auto evenement = sortieMidi.cbegin();
    const auto fin = sortieMidi.cend();

    for (int i = 0; i < numSamples; ++i)
    {
        for (; evenement != fin && (*evenement).samplePosition <= i; ++evenement)
        {
            const auto m = (*evenement).getMessage();
            if (m.isNoteOn())
                voixOn (m.getChannel(), m.getNoteNumber(), m.getVelocity());
            else if (m.isNoteOff())
                voixOff (m.getChannel(), m.getNoteNumber());
        }

        float somme = 0.0f;
        for (auto& v : voix)
        {
            if (v.libre)
                continue;
            if (v.attaque)
            {
                v.enveloppe = 1.0f + (v.enveloppe - 1.0f) * coefAttaque;
                if (v.enveloppe > 0.99f)
                    v.attaque = false;
            }
            else
            {
                v.enveloppe *= v.tenue ? coefTenue : coefRelache;
                if (v.enveloppe < 1.0e-5f)
                {
                    v.libre = true;
                    v.enveloppe = 0.0f;
                    continue;
                }
            }
            const double a = deuxPi * v.phase;
            somme += v.niveau * v.enveloppe
                     * static_cast<float> (std::sin (a) + 0.3 * std::sin (2.0 * a) + 0.15 * std::sin (3.0 * a));
            v.phase += v.increment;
            if (v.phase >= 1.0)
                v.phase -= 1.0;
        }
        gauche[i] = juce::jlimit (-1.0f, 1.0f, somme * temoin.next());
    }

    for (int ch = 1; ch < numChannels; ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);
}

//==============================================================================
void PluginProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    sortieMidi.clear();
    toutCouper (0);
    for (auto& v : voix)
        v = {};
    enLecture = false;
    vuLecture = false;
    midi.clear();
    midi.addEvents (sortieMidi, 0, -1, 0);
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    sortieMidi.clear(); // le MIDI entrant est ignore : il n'est pas renvoye

    const int numSamples = buffer.getNumSamples();
    const bool chef = choix (pMode, 1) == 0;
    const int role = choix (pRole, compost_essai::nbRoles - 1);
    const bool tousLesRoles = choix (pSortie, 1) == 1;

    // Etat partage : le chef publie sa tonique, le pupitre la lit s'il voit un chef.
    declarerChef (chef);
    int tonique = choix (pTonique, 11);
    const bool chefPresent = partage().chefs.load() > 0;
    if (chef)
        partage().tonique.store (tonique);
    else if (chefPresent)
        tonique = juce::jlimit (0, 11, partage().tonique.load());
    vuTonique = tonique;
    vuChefPresent = chefPresent;

    // Position de l'hote : tout peut manquer (docs/METHODE.md, 5.5). Sans position ou a l'arret : rien ne joue.
    bool lecture = false;
    double ppq = 0.0, bpm = 0.0;
    if (auto* tete = getPlayHead())
        if (const auto position = tete->getPosition())
        {
            const auto p = position->getPpqPosition();
            const auto b = position->getBpm();
            if (position->getIsPlaying() && p.hasValue() && b.hasValue() && *b > 1.0 && std::isfinite (*p) && std::isfinite (*b))
            {
                lecture = true;
                ppq = *p;
                bpm = *b;
            }
        }

    if (! lecture || numSamples == 0)
    {
        if (enLecture)
            toutCouper (0);
        enLecture = false;
    }
    else
    {
        const double ppqParEchantillon = bpm / (60.0 * frequence);

        // Arret, boucle ou saut : la position recue n'est pas celle attendue. On coupe et on repart du pas suivant.
        if (! enLecture || std::abs (ppq - ppqAttendu) > tolerancePpq)
        {
            toutCouper (0);
            prochainPas = static_cast<std::int64_t> (std::ceil (ppq / pasEnNoires - 1.0e-9));
            enLecture = true;
        }

        // Premier echantillon a la date ou juste apres. Un evenement qui tombe apres le bloc attend le suivant :
        // la date absolue ne depend donc pas de la taille de bloc.
        const auto echantillonDe = [&] (double date)
        {
            return static_cast<int> (std::ceil ((date - ppq) / ppqParEchantillon - 1.0e-6));
        };

        // Fins de notes deja parties.
        for (auto& a : actives)
        {
            if (! a.tenue)
                continue;
            const int e = echantillonDe (a.finPpq);
            if (e < numSamples)
            {
                a.tenue = false;
                sortieMidi.addEvent (juce::MidiMessage::noteOff (a.canal, a.hauteur), juce::jmax (0, e));
            }
        }

        // Nouveaux pas de ce bloc.
        for (;; ++prochainPas)
        {
            const double date = static_cast<double> (prochainPas) * pasEnNoires;
            const int e = echantillonDe (date);
            if (e >= numSamples)
                break;
            const int debut = juce::jmax (0, e);

            for (int r = 0; r < compost_essai::nbRoles; ++r)
            {
                if (! tousLesRoles && r != role)
                    continue;
                const auto pas = compost_essai::motif (r, prochainPas, tonique);
                for (int i = 0; i < pas.n; ++i)
                {
                    // Note plus courte que le reste du bloc : son note-off part dans le meme bloc.
                    if (auto* active = jouer (r + 1, pas.notes[i], date, debut))
                    {
                        const int f = echantillonDe (active->finPpq);
                        if (f < numSamples)
                        {
                            active->tenue = false;
                            sortieMidi.addEvent (juce::MidiMessage::noteOff (active->canal, active->hauteur), juce::jmax (debut, f));
                        }
                    }
                }
            }
        }

        ppqAttendu = ppq + numSamples * ppqParEchantillon;
        vuPpq = ppq;
        vuBpm = bpm;
    }
    vuLecture = enLecture;

    if (! enLecture)
        for (auto& v : voix)
            v.tenue = false;

    rendreTemoin (buffer);
    midi.clear();
    midi.addEvents (sortieMidi, 0, -1, 0);
}

//==============================================================================
juce::File PluginProcessor::ecrireClip() const
{
    const int role = choix (pRole, compost_essai::nbRoles - 1);
    const int tonique = vuTonique.load();
    constexpr int ticksParNoire = 960;
    constexpr int ticksParPas = ticksParNoire / 4;
    const int nbPas = compost_essai::pasParMesure * compost_essai::mesuresDuCycle;

    // Nom en ASCII (docs/PIEGES.md, Distribution). Il sert au fichier et au clip : sans nom de piste dans le
    // fichier, Live appelle le clip "Track 0".
    static const char* const roles[] = { "Basse", "Accords", "Arpege", "Melodie" };
    static const char* const notes[] = { "Do", "DoD", "Re", "ReD", "Mi", "Fa", "FaD", "Sol", "SolD", "La", "LaD", "Si" };
    const auto nom = juce::String ("Compost-") + roles[role] + "-" + notes[juce::jlimit (0, 11, tonique)];

    juce::MidiMessageSequence sequence;
    sequence.addEvent (juce::MidiMessage::textMetaEvent (3, nom), 0.0); // 3 = nom de piste
    for (int pas = 0; pas < nbPas; ++pas)
    {
        const auto m = compost_essai::motif (role, pas, tonique);
        for (int i = 0; i < m.n; ++i)
        {
            const int hauteur = juce::jlimit (0, 127, m.notes[i].hauteur);
            const double debut = pas * ticksParPas;
            sequence.addEvent (juce::MidiMessage::noteOn (1, hauteur, static_cast<juce::uint8> (m.notes[i].velocite)), debut);
            sequence.addEvent (juce::MidiMessage::noteOff (1, hauteur), debut + m.notes[i].duree * ticksParPas);
        }
    }
    sequence.updateMatchedPairs();
    sequence.addEvent (juce::MidiMessage::endOfTrack(), nbPas * ticksParPas); // le clip fait 4 mesures pile

    juce::MidiFile fichier;
    fichier.setTicksPerQuarterNote (ticksParNoire);
    fichier.addTrack (sequence);

    const auto cible = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (nom + ".mid");
    cible.deleteFile();
    if (auto flux = cible.createOutputStream())
    {
        fichier.writeTo (*flux);
        flux->flush();
    }
    return cible;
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
    editorWidth = juce::jlimit (560, 1600, static_cast<int> (state.getProperty ("largeur", 640)));
    editorHeight = juce::jlimit (360, 1200, static_cast<int> (state.getProperty ("hauteur", 400)));
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
