#include "PluginProcessor.h"
#include "Savoir.h"
#include "PluginEditor.h"

#include <cctype>
#include <cmath>
#include <cstring>

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// 2 (palier 2, etape 2) : role ramene a Basse, Accords ; un ancien Arpege ou Melodie devient Accords.
// 3 (palier 2, etape 4) : cases saisies du cycle (enfant CASES) et emplacements de presets (enfant EMPLACEMENTS).
//   Un etat 2 n'en a pas : cases libres, emplacements vides (le courant prend les reglages de l'etat).
constexpr int stateVersion = 3;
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
    return { "Basse", "Accords" };
}

juce::StringArray PluginProcessor::nomsDesModes()
{
    juce::StringArray noms;
    const auto& base = compost_plugin::baseEmbarquee();
    for (int i = 0; i < compost_plugin::nbModes; ++i)
    {
        const auto* m = base.mode (compost_plugin::modesDuPlugin[i]);
        noms.add (juce::String::fromUTF8 (m != nullptr ? m->nom.c_str() : compost_plugin::modesDuPlugin[i]));
    }
    return noms;
}

juce::StringArray PluginProcessor::nomsDesNotes()
{
    return { "Do", "Do#", juce::String::fromUTF8 ("Ré"), juce::String::fromUTF8 ("Ré#"), "Mi", "Fa",
             "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout()),
      baseValide (compost_plugin::baseEmbarquee().valide()),
      identifiant (compost_plugin::Diffusion::nouvelIdentifiant())
{
    pMode = apvts.getRawParameterValue ("mode");
    pRole = apvts.getRawParameterValue ("role");
    pTonique = apvts.getRawParameterValue ("tonique");
    pSortie = apvts.getRawParameterValue ("sortie");
    pTemoin = apvts.getRawParameterValue ("temoin");
    pGamme = apvts.getRawParameterValue ("gamme");
    pStyle = apvts.getRawParameterValue ("style");
    pSurprise = apvts.getRawParameterValue ("surprise");
    pGraine = apvts.getRawParameterValue ("graine");
    pAccords = apvts.getRawParameterValue ("accords");
    pSons = apvts.getRawParameterValue ("sons");
    pRythme = apvts.getRawParameterValue ("rythme");
    pTexture = apvts.getRawParameterValue ("texture");
    pEmplacement = apvts.getRawParameterValue ("emplacement");
    pCommunes = apvts.getRawParameterValue ("communes");
    pChiffrage = apvts.getRawParameterValue ("chiffrage");
    partage().instances.fetch_add (1);
    compositeur = std::make_unique<compost_plugin::Chef> (
        compost_plugin::baseEmbarquee(),
        [this] (compost_plugin::Reglages& r) { return reglagesDuChef (r); },
        &partage().diffusion,
        [this] { return partage().meneur.load() == identifiant; },
        identifiant);
    startTimerHz (20);
}

PluginProcessor::~PluginProcessor()
{
    stopTimer();
    compositeur.reset(); // arrete le fil du chef avant que les parametres disparaissent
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
        juce::ParameterID { "role", 1 }, juce::String::fromUTF8 ("Rôle"), nomsDesRoles(), 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tonique", 1 }, "Tonique", nomsDesNotes(), 9));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sortie", 1 }, "Sortie",
        juce::StringArray { juce::String::fromUTF8 ("Son rôle"), "Les quatre voix" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "temoin", 1 },
        juce::String::fromUTF8 ("Témoin"),
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    // Palier 2, etape 2 : les reglages du chef (paliers/PALIER-2.md, "Reglages"). Identifiants figes des leur sortie.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "gamme", 1 }, "Gamme", nomsDesModes(), 5)); // eolien
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "style", 1 }, "Style",
        juce::StringArray { "Classique", "Rock/Pop/Folk", "Jazz/Funk/Hip-hop", "Electro", "Perso" }, 1));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "surprise", 1 }, "Surprise", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "graine", 1 }, "Graine", 0, 9999, 0));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "accords", 1 }, "Accords", 2, 8, 4));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sons", 1 }, "Sons", juce::StringArray { "Triades", "Quatre sons" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "rythme", 1 }, "Rythme",
        juce::StringArray { "Un par mesure", "Deux par mesure" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "texture", 1 }, "Texture",
        juce::StringArray { juce::String::fromUTF8 ("Voix indépendantes"), "Voix en fusion" }, 0));

    // Palier 2, etape 4 : preset choisi depuis l'hote (plan : plutot que la liste de programmes VST3).
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "emplacement", 1 }, "Emplacement", 1, nbEmplacements, 1));

    // 0.0.3 (retours d'ecoute de Fx, 2026-12-02) : propres a l'instance, pas ranges dans les emplacements.
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "chiffrage", 1 }, "Chiffrage", juce::StringArray { "Classique", "Moderne" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "communes", 1 }, "Notes communes",
        juce::StringArray { "Tenues", juce::String::fromUTF8 ("Rejouées") }, 0));

    return layout;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    frequence = sampleRate > 0.0 ? sampleRate : 48000.0;
    oublierEcoute();
    temoin.reset (frequence, 20.0f);
    temoin.snap (pTemoin->load() * 0.01f);

    const auto coef = [this] (double secondes) { return static_cast<float> (std::exp (-1.0 / (secondes * frequence))); };
    coefAttaque = coef (0.002);
    coefTenue = coef (0.35);
    coefRelache = coef (0.03);

    sortieMidi.ensureSize (16384);
    sortieMidi.clear();
    // Les notes tenues ne sont pas oubliees : l'hote peut rappeler prepareToPlay en lecture (frequence, taille de
    // bloc), leurs note-off partent au bloc suivant (lecture reprise ou arret).
    for (auto& v : voix)
        v = {};
    enLecture = false;
    vuCase = -1;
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
    // Un chef sans meneur dans le processus le devient (premier declare) : c'est sa table que suivent les pupitres.
    if (chef)
    {
        std::uint64_t aucun = 0;
        partage().meneur.compare_exchange_strong (aucun, identifiant);
    }
    if (chef == chefDeclare)
        return;
    chefDeclare = chef;
    if (chef)
        partage().chefs.fetch_add (1);
    else
    {
        partage().chefs.fetch_sub (1);
        std::uint64_t moi = identifiant;
        partage().meneur.compare_exchange_strong (moi, 0); // un autre chef pourra mener
    }
}

bool PluginProcessor::reglagesDuChef (compost_plugin::Reglages& r) const noexcept
{
    if (choix (pMode, 1) != 0)
        return false;
    r.tonique = choix (pTonique, 11);
    r.gamme = choix (pGamme, compost_plugin::nbModes - 1);
    r.style = choix (pStyle, compost_plugin::nbStyles - 1);
    r.surprise = juce::jlimit (0, 100, juce::roundToInt (pSurprise->load() * 100.0f));
    r.graine = choix (pGraine, 9999);
    r.accords = juce::jlimit (2, 8, juce::roundToInt (pAccords->load()));
    r.sons = choix (pSons, 1) == 1 ? 4 : 3;
    r.accordsParMesure = choix (pRythme, 1) == 1 ? 2 : 1;
    r.fusion = choix (pTexture, 1) == 1;
    {
        const juce::SpinLock::ScopedLockType v (verrouCases); // fil du chef ou de l'interface, jamais le fil audio
        r.cases = saisies;
    }
    return true;
}

//==============================================================================
const char* const PluginProcessor::idsEmplacement[] = { "tonique", "gamme", "style", "surprise", "graine",
                                                        "accords", "sons", "rythme", "texture" };
static_assert (std::size (PluginProcessor::idsEmplacement) == PluginProcessor::nbReglagesEmplacement);

compost_plugin::CasesSaisies PluginProcessor::casesSaisies() const
{
    const juce::SpinLock::ScopedLockType v (verrouCases);
    return saisies;
}

bool PluginProcessor::saisirCase (int i, const juce::String& chiffrage, juce::String& erreur, bool tape)
{
    if (i < 0 || i >= compost_plugin::accordsMax)
    {
        erreur = "case hors du cycle";
        return false;
    }
    const auto texte = chiffrage.trim().toStdString();
    compost_plugin::CaseSaisie c {};
    if (! texte.empty() && texte != "?")
    {
        compost_plugin::Reglages r;
        reglagesDuChef (r);
        r.gamme = choix (pGamme, compost_plugin::nbModes - 1); // aussi sur un pupitre : la gamme de l'instance
        // La case range toujours le chiffrage classique. Le texte tape se lit d'abord dans l'ecriture affichee (reglage
        // "chiffrage") : en moderne, "bVI" est le VI d'eolien ; en classique, ce serait le VI du mode abaisse. L'autre
        // ecriture sert de repli.
        const auto& base = compost_plugin::baseEmbarquee();
        const auto moderne = [&] { return compost_plugin::classiqueDepuisModerne (base, r.gamme, texte); };
        std::string e, e2;
        std::string classique;
        if (tape && choix (pChiffrage, 1) == 1)
        {
            classique = moderne();
            if (classique.empty() || ! compost_plugin::chiffrageLisible (base, r, classique, e2))
                classique = texte;
        }
        else
            classique = texte;
        if (! compost_plugin::chiffrageLisible (base, r, classique, e))
        {
            if (! tape)
            {
                erreur = juce::String::fromUTF8 (e.c_str());
                return false;
            }
            classique = moderne();
            if (classique.empty() || ! compost_plugin::chiffrageLisible (base, r, classique, e2))
            {
                // Le message de la lecture tentee d'abord : l'ecriture affichee.
                erreur = juce::String::fromUTF8 (choix (pChiffrage, 1) == 1 ? "ni en moderne ni en classique : " : "")
                         + juce::String::fromUTF8 (e.c_str());
                return false;
            }
        }
        compost_plugin::saisir (c, classique);
    }
    {
        const juce::SpinLock::ScopedLockType v (verrouCases);
        saisies[static_cast<size_t> (i)] = c;
    }
    erreur.clear();
    return true;
}

compost::Suggestions PluginProcessor::suggestions (int i) const
{
    compost_plugin::Reglages r;
    if (! reglagesDuChef (r))
    {
        compost::Suggestions s;
        s.erreur = "pupitre : la progression se saisit sur le chef";
        return s;
    }
    if (i < 0 || i >= r.accords)
    {
        compost::Suggestions s;
        s.erreur = "case hors du cycle";
        return s;
    }
    return compost_plugin::suggestionsDe (compost_plugin::baseEmbarquee(), r, i);
}

PluginProcessor::Emplacement PluginProcessor::releve() const
{
    Emplacement e;
    e.rempli = true;
    for (int k = 0; k < nbReglagesEmplacement; ++k)
        e.valeurs[k] = apvts.getRawParameterValue (idsEmplacement[k])->load();
    e.cases = casesSaisies();
    return e;
}

void PluginProcessor::appliquer (const Emplacement& e) // fil de message, verrouEmplacements libre
{
    for (int k = 0; k < nbReglagesEmplacement; ++k)
        if (auto* p = apvts.getParameter (idsEmplacement[k]))
        {
            const float v = p->convertTo0to1 (e.valeurs[k]);
            if (std::abs (p->getValue() - v) > 1.0e-6f)
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (v);
                p->endChangeGesture();
            }
        }
    const juce::SpinLock::ScopedLockType v (verrouCases);
    saisies = e.cases;
}

int PluginProcessor::emplacementCourant() const
{
    const juce::ScopedLock v (verrouEmplacements);
    return courant;
}

void PluginProcessor::synchroniserEmplacement()
{
    if (chargement.load())
        return; // un etat se charge (peut-etre depuis un autre fil) : on attend qu'il soit en place
    Emplacement cible;
    {
        const juce::ScopedLock v (verrouEmplacements);
        const int voulu = juce::jlimit (1, nbEmplacements, juce::roundToInt (pEmplacement->load())) - 1;
        if (voulu == courant && ! rappeler)
        {
            emplacements[courant] = releve(); // ce qu'on vient de tourner est range dans l'emplacement courant
            return;
        }
        if (courant >= 0 && ! rappeler)
            emplacements[courant] = releve();
        rappeler = false;
        courant = voulu;
        if (! emplacements[courant].rempli)
        {
            emplacements[courant] = releve(); // emplacement neuf : copie des reglages du moment
            return;
        }
        cible = emplacements[courant];
        enApplication = true;
    }
    // Hors du verrou : l'hote est prevenu de chaque reglage remis.
    appliquer (cible);
    enApplication = false;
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

void PluginProcessor::toutCouper (int echantillon) noexcept
{
    for (auto& a : actives)
    {
        if (! a.tenue)
            continue;
        a.tenue = false;
        sortieMidi.addEvent (juce::MidiMessage::noteOff (a.canal, a.hauteur), echantillon);
    }
    vuCase = -1;
}

void PluginProcessor::adopter() noexcept
{
    tableJouee = tableRecue;
    casesParMesure = tableJouee.cases > 0 ? juce::jlimit (1, 2, tableJouee.accordsParMesure) : 1;
}

void PluginProcessor::jouerCase (std::int64_t indice, int echantillon) noexcept
{
    // Les notes de la case : par role joue, les voix de la table, sans doublon sur un meme canal.
    struct Cible { int canal, hauteur, velocite; };
    Cible cibles[compost_plugin::voixTable];
    int n = 0;
    const int cases = tableJouee.cases;
    if (indice >= 0 && cases > 0 && cases <= compost_plugin::casesMax)
    {
        const int c = static_cast<int> (indice % cases);
        vuCase = c;
        for (int r : { roleBasse, roleAccords })
        {
            if (! joueTout && r != roleJoue)
                continue;
            const int premiere = r == roleBasse ? 0 : 1;
            const int derniere = r == roleBasse ? 0 : compost_plugin::voixTable - 1;
            for (int v = premiere; v <= derniere; ++v)
            {
                const int h = juce::jlimit (0, 127, tableJouee.hauteurs[c][v]);
                bool double_ = false;
                for (int i = 0; i < n; ++i)
                    double_ = double_ || (cibles[i].canal == r + 1 && cibles[i].hauteur == h);
                if (! double_)
                    cibles[n++] = { r + 1, h, r == roleBasse ? velociteBasse : velociteAccords };
            }
        }
    }
    else
        vuCase = -1;

    // Accords tenus : une note qui reste dans l'accord suivant continue (notes communes "Tenues", par defaut) ; les
    // autres s'arretent, puis les nouvelles attaquent, au meme echantillon (les note-off d'abord). Notes communes
    // "Rejouees" : tout s'arrete et tout repart a chaque case.
    const bool rejouer = choix (pCommunes, 1) == 1;
    for (auto& a : actives)
    {
        if (! a.tenue)
            continue;
        bool reste = false;
        for (int i = 0; i < n; ++i)
            reste = reste || (cibles[i].canal == a.canal && cibles[i].hauteur == a.hauteur);
        if (! reste || rejouer)
        {
            a.tenue = false;
            sortieMidi.addEvent (juce::MidiMessage::noteOff (a.canal, a.hauteur), echantillon);
        }
    }
    for (int i = 0; i < n; ++i)
    {
        bool sonne = false;
        for (const auto& a : actives)
            sonne = sonne || (a.tenue && a.canal == cibles[i].canal && a.hauteur == cibles[i].hauteur);
        if (sonne)
            continue;
        // Une ecoute fait deja sonner cette note : la lecture la reprend a son compte, sans second note-on (le note-off
        // viendra de la lecture).
        bool reprise = false;
        for (auto& e : ecoute)
            if (e.sonne && e.canal == cibles[i].canal && e.hauteur == cibles[i].hauteur)
            {
                e.sonne = false;
                reprise = true;
            }
        for (auto& a : actives)
        {
            if (a.tenue)
                continue;
            a.tenue = true;
            a.canal = cibles[i].canal;
            a.hauteur = cibles[i].hauteur;
            if (! reprise)
                sortieMidi.addEvent (juce::MidiMessage::noteOn (a.canal, a.hauteur, static_cast<juce::uint8> (cibles[i].velocite)), echantillon);
            break; // table pleine (impossible : 4 notes au plus) : la note n'est pas jouee plutot que sans note-off
        }
    }
}

void PluginProcessor::ecouter (const int (&hauteurs)[compost_plugin::voixTable]) noexcept
{
    const juce::SpinLock::ScopedLockType v (verrouEcoute);
    for (int k = 0; k < compost_plugin::voixTable; ++k)
    {
        demandeEcoute.hauteurs[k] = juce::jlimit (0, 127, hauteurs[k]);
        demandeEcoute.seule[k] = false;
    }
    demandeEcoute.noteSeule = false;
    ++demandeEcoute.numero;
}

void PluginProcessor::ecouterNote (int voix, int hauteur) noexcept
{
    if (voix < 0 || voix >= compost_plugin::voixTable)
        return;
    const juce::SpinLock::ScopedLockType v (verrouEcoute);
    for (int k = 0; k < compost_plugin::voixTable; ++k)
    {
        demandeEcoute.hauteurs[k] = juce::jlimit (0, 127, hauteur);
        demandeEcoute.seule[k] = k == voix;
    }
    demandeEcoute.noteSeule = true;
    ++demandeEcoute.numero;
}

bool PluginProcessor::ecouterChiffrage (const juce::String& chiffrage)
{
    compost_plugin::Reglages r;
    reglagesDuChef (r);
    r.gamme = choix (pGamme, compost_plugin::nbModes - 1);
    r.tonique = choix (pTonique, 11);
    int h[compost_plugin::voixTable] {};
    if (! compost_plugin::dispositionEcoute (compost_plugin::baseEmbarquee(), r, chiffrage.toStdString(), h))
        return false;
    ecouter (h);
    return true;
}

void PluginProcessor::oublierEcoute() noexcept
{
    // Une demande faite pendant le contournement (ou avant prepareToPlay) ne sonne pas plus tard.
    const juce::SpinLock::ScopedTryLockType v (verrouEcoute);
    if (v.isLocked())
        ecouteVue = demandeEcoute.numero;
}

bool PluginProcessor::lectureFaitSonner (int canal, int hauteur) const noexcept
{
    for (const auto& a : actives)
        if (a.tenue && a.canal == canal && a.hauteur == hauteur)
            return true;
    return false;
}

void PluginProcessor::couperEcoute (int echantillon) noexcept
{
    for (auto& n : ecoute)
    {
        if (n.sonne && ! lectureFaitSonner (n.canal, n.hauteur))
            sortieMidi.addEvent (juce::MidiMessage::noteOff (n.canal, n.hauteur), echantillon);
        n.sonne = false;
    }
    resteEcoute = 0;
}

void PluginProcessor::jouerEcoute (int numSamples) noexcept
{
    // Une nouvelle demande : la precedente s'arrete, la nouvelle attaque au debut du bloc. Verrou pris : on verra la
    // demande au bloc suivant.
    DemandeEcoute d;
    bool nouvelle = false;
    {
        const juce::SpinLock::ScopedTryLockType v (verrouEcoute);
        if (v.isLocked() && demandeEcoute.numero != ecouteVue)
        {
            d = demandeEcoute;
            ecouteVue = d.numero;
            nouvelle = true;
        }
    }
    if (nouvelle)
    {
        couperEcoute (0);
        for (int v = 0; v < compost_plugin::voixTable; ++v)
        {
            const int role = v == 0 ? roleBasse : roleAccords;
            if (d.noteSeule ? ! d.seule[v] : (! joueTout && role != roleJoue))
                continue;
            const int canal = role + 1, h = d.hauteurs[v];
            bool deja = lectureFaitSonner (canal, h);
            for (const auto& n : ecoute)
                deja = deja || (n.sonne && n.canal == canal && n.hauteur == h);
            if (deja)
                continue;
            ecoute[v] = { canal, h, true };
            sortieMidi.addEvent (juce::MidiMessage::noteOn (canal, h, static_cast<juce::uint8> (role == roleBasse ? velociteBasse
                                                                                                           : velociteAccords)), 0);
        }
        resteEcoute = static_cast<std::int64_t> (dureeEcoute * frequence) - numSamples; // ce bloc compte
        if (resteEcoute <= 0)
            couperEcoute (numSamples - 1);
        return;
    }
    if (resteEcoute > 0)
    {
        if (resteEcoute <= numSamples)
            couperEcoute (static_cast<int> (juce::jmax<std::int64_t> (0, resteEcoute - 1)));
        else
            resteEcoute -= numSamples;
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
    toutCouper (0); // contournement : tout ce qui sonne s'arrete ; a la reprise, la lecture repart de la position
    couperEcoute (0);
    oublierEcoute();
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
    if (numSamples == 0)
    {
        midi.clear(); // bloc vide (parametres seuls chez certains hotes) : ni la lecture ni la grille ne bougent
        return;
    }
    const bool chef = choix (pMode, 1) == 0;
    declarerChef (chef);
    auto& commun = partage();

    // D'ou vient la table : le chef joue la sienne ; un pupitre celle que diffuse le meneur ; sans chef, rien.
    bool reprise = false;
    const auto meneur = commun.meneur.load();
    const auto voulue = chef ? Source::chef : (meneur != 0 ? Source::diffusion : Source::aucune);
    if (voulue != source)
    {
        source = voulue;
        tableRecue = {}; // numero 0 : la table de la nouvelle source sera copiee
        reprise = true;
    }
    // Copie de taille fixe si une plus recente est publiee (ScopedTryLock, aucun calcul ici).
    if (source == Source::chef)
        compositeur->lire (tableRecue);
    else if (source == Source::diffusion)
        commun.diffusion.lire (tableRecue, meneur);
    vuNumeroTable = tableRecue.numero;
    vuChefPresent = source != Source::aucune;

    // Role ou sortie changes : tout s'arrete et la case en cours repart avec les nouvelles voix.
    const int r = choix (pRole, 1);
    const bool tous = choix (pSortie, 1) == 1;
    if (r != roleJoue || tous != joueTout)
    {
        roleJoue = r;
        joueTout = tous;
        reprise = true;
    }

    // Position de l'hote : tout peut manquer (docs/METHODE.md, 5.5). Sans position ou a l'arret : rien ne joue.
    bool lecture = false;
    double ppq = 0.0, bpm = 0.0, mesure = 4.0;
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
            if (const auto sig = position->getTimeSignature())
                if (sig->numerator >= 1 && sig->numerator <= 64 && sig->denominator >= 1 && sig->denominator <= 64)
                    mesure = 4.0 * sig->numerator / sig->denominator;
        }
    if (mesure != mesureNoires)
    {
        mesureNoires = mesure;
        vuMesureNoires = mesure;
        reprise = true;
    }

    if (! lecture)
    {
        toutCouper (0); // rien si rien ne sonne ; sinon les note-off (arret, ou prepareToPlay rappele)
        enLecture = false;
    }
    else
    {
        const double ppqParEchantillon = bpm / (60.0 * frequence);

        // Premier echantillon a la date ou juste apres. Un evenement qui tombe apres le bloc attend le suivant :
        // la date absolue ne depend donc pas de la taille de bloc.
        const auto echantillonDe = [&] (double date)
        {
            return static_cast<int> (std::ceil ((date - ppq) / ppqParEchantillon - 1.0e-6));
        };

        // Depart, boucle, saut, ou changement de source, de role, de sortie, de mesure : la position recue n'est pas
        // celle attendue, ou ce qui sonne n'est plus juste. On coupe tout, la table recue est prise tout de suite, et
        // l'accord de la case en cours attaque au debut du bloc.
        if (! enLecture || reprise || std::abs (ppq - ppqAttendu) > tolerancePpq)
        {
            toutCouper (0);
            adopter();
            const double longueur = mesureNoires / casesParMesure;
            const auto courante = static_cast<std::int64_t> (std::floor (ppq / longueur + 1.0e-9));
            jouerCase (courante, 0);
            prochaineCase = courante + 1;
            enLecture = true;
        }

        for (;;)
        {
            const double longueur = mesureNoires / casesParMesure;
            const int e = echantillonDe (static_cast<double> (prochaineCase) * longueur);
            if (e >= numSamples)
                break;

            // Debut de mesure : une table arrivee entre-temps devient celle qu'on joue. Le rythme harmonique peut
            // changer avec elle : on renumerote la case dans la grille de la nouvelle table (meme date).
            const auto parMesure = static_cast<std::int64_t> (casesParMesure);
            const auto reste = ((prochaineCase % parMesure) + parMesure) % parMesure;
            if (reste == 0 && tableRecue.numero != tableJouee.numero)
            {
                const auto m = (prochaineCase - reste) / parMesure;
                adopter();
                prochaineCase = m * casesParMesure;
            }
            jouerCase (prochaineCase, juce::jmax (0, e));
            ++prochaineCase;
        }

        ppqAttendu = ppq + numSamples * ppqParEchantillon;
        vuPpq = ppq;
        vuBpm = bpm;
    }
    vuLecture = enLecture;
    if (! enLecture)
        vuCase = -1;

    // Role ou sortie changes : roleJoue et joueTout sont a jour (plus haut) avant l'ecoute.
    jouerEcoute (numSamples);

    // A l'arret, le temoin relache tout, sauf les notes d'une ecoute en cours (leur note-off viendra a la fin).
    if (! enLecture && ! ecouteEnCours())
        for (auto& v : voix)
            v.tenue = false;

    rendreTemoin (buffer);
    midi.clear();
    midi.addEvents (sortieMidi, 0, -1, 0);
}

//==============================================================================
compost_plugin::Table PluginProcessor::tableVue() const
{
    if (choix (pMode, 1) == 0)
        return compositeur->derniere();
    if (const auto meneur = partage().meneur.load(); meneur != 0)
        return partage().diffusion.derniere (meneur);
    return {};
}

juce::String PluginProcessor::nomDuClip (const compost_plugin::Table& table, int role)
{
    // Nom en ASCII (docs/PIEGES.md, Distribution) : il sert au fichier et au clip. Role, tonique, mode, chiffrages :
    // "Compost-Accords-la-eolien-i-VI-III-VII". Ce que Windows refuse dans un nom de fichier est traduit ou retire.
    const auto ascii = [] (const std::string& texte)
    {
        juce::String r;
        for (size_t k = 0; k < texte.size(); ++k)
        {
            const auto c = static_cast<unsigned char> (texte[k]);
            if (std::isalnum (c) != 0 && c < 128)
                r += static_cast<char> (c);
            else if (c == '#')
                r += "d";
            else if (c == '+')
                r += "aug";
            else if (c == '/')
                r += "de";
            else if (c == 0xC2 && k + 1 < texte.size() && static_cast<unsigned char> (texte[k + 1]) == 0xB0) // degre : diminue
            {
                r += "dim";
                ++k;
            }
            else if (c == 0xC3 && k + 1 < texte.size() && static_cast<unsigned char> (texte[k + 1]) == 0xB8) // o barre : semi-diminue
            {
                r += "hdim";
                ++k;
            }
        }
        return r;
    };
    static const char* const roles[] = { "Basse", "Accords" };
    juce::String nom = juce::String ("Compost-") + roles[juce::jlimit (0, 1, role)];
    const auto& base = compost_plugin::baseEmbarquee();
    if (table.gamme >= 0 && table.gamme < compost_plugin::nbModes && table.tonique >= 0 && table.tonique < 12)
    {
        const auto* mode = base.mode (compost_plugin::modesDuPlugin[table.gamme]);
        const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
        const auto tonique = systeme != nullptr ? compost::toniqueSimple (*systeme, *mode, table.tonique) : std::nullopt;
        if (tonique)
            nom << "-" << ascii (systeme->nomNote (*tonique));
        nom << "-" << compost_plugin::modesDuPlugin[table.gamme];
    }
    for (int c = 0; c < table.cases && c < compost_plugin::casesMax && nom.length() < 100; ++c)
        nom << "-" << ascii (std::string (table.chiffrages[c], ::strnlen (table.chiffrages[c], compost_plugin::chiffrageMax)));
    return nom;
}

juce::File PluginProcessor::ecrireClip (int role) const
{
    const auto table = tableVue();
    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
        return {};
    role = juce::jlimit (0, 1, role);
    constexpr int ticksParNoire = 960;
    const int parMesure = juce::jlimit (1, 2, table.accordsParMesure);
    const int ticksParCase = juce::roundToInt (vuMesureNoires.load() * ticksParNoire / parMesure);

    // Sans nom de piste dans le fichier, Live appelle le clip "Track 0".
    const auto nom = nomDuClip (table, role);

    // Comme a la lecture : une note qui reste dans l'accord suivant est tenue (sauf notes communes "Rejouees"), le clip
    // s'arrete a la fin du cycle.
    const bool rejouer = choix (pCommunes, 1) == 1;
    const int premiere = role == roleBasse ? 0 : 1;
    const int derniere = role == roleBasse ? 0 : compost_plugin::voixTable - 1;
    const int velocite = role == roleBasse ? velociteBasse : velociteAccords;
    const auto dans = [&] (int c, int h)
    {
        if (rejouer)
            return false;
        for (int v = premiere; v <= derniere; ++v)
            if (table.hauteurs[c][v] == h)
                return true;
        return false;
    };

    juce::MidiMessageSequence sequence;
    sequence.addEvent (juce::MidiMessage::textMetaEvent (3, nom), 0.0); // 3 = nom de piste
    for (int c = 0; c < table.cases; ++c)
        for (int v = premiere; v <= derniere; ++v)
        {
            const int h = juce::jlimit (0, 127, table.hauteurs[c][v]);
            bool dejaPlusHaut = false; // doublon dans l'accord : une seule note
            for (int w = premiere; w < v; ++w)
                dejaPlusHaut = dejaPlusHaut || table.hauteurs[c][w] == h;
            if (dejaPlusHaut || (c > 0 && dans (c - 1, h)))
                continue; // tenue depuis la case d'avant
            int fin = c + 1;
            while (fin < table.cases && dans (fin, h))
                ++fin;
            sequence.addEvent (juce::MidiMessage::noteOn (1, h, static_cast<juce::uint8> (velocite)), static_cast<double> (c * ticksParCase));
            sequence.addEvent (juce::MidiMessage::noteOff (1, h), static_cast<double> (fin * ticksParCase));
        }
    sequence.updateMatchedPairs();
    sequence.addEvent (juce::MidiMessage::endOfTrack(), static_cast<double> (table.cases * ticksParCase)); // le cycle pile

    juce::MidiFile fichier;
    fichier.setTicksPerQuarterNote (ticksParNoire);
    fichier.addTrack (sequence);

    // Un fichier du meme nom encore ouvert par le DAW (meme clip tire deux fois) ne s'efface pas : on en prend un autre
    // plutot que d'ecrire a la suite de l'ancien.
    const auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory);
    auto cible = dossier.getChildFile (nom + ".mid");
    if (cible.exists() && ! cible.deleteFile())
        cible = dossier.getNonexistentChildFile (nom, ".mid", false);
    auto flux = cible.createOutputStream();
    if (flux == nullptr || flux->failedToOpen())
        return {};
    flux->setPosition (0);
    flux->truncate();
    fichier.writeTo (*flux);
    flux->flush();
    return cible;
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Le verrou des emplacements d'abord : une sauvegarde depuis un autre fil voit les emplacements et les parametres
    // du meme instant. Pendant qu'un emplacement est remis, celui-ci fait foi (au rechargement, il est rappele).
    const juce::ScopedLock verrou (verrouEmplacements);
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    for (const char* type : { "CASES", "EMPLACEMENTS" })
        state.removeChild (state.getChildWithName (type), nullptr);

    const auto ecrireCases = [] (juce::ValueTree& arbre, const compost_plugin::CasesSaisies& c)
    {
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
        {
            const auto& texte = c[static_cast<size_t> (i)];
            arbre.setProperty ("c" + juce::String (i),
                               juce::String::fromUTF8 (texte.data(), static_cast<int> (::strnlen (texte.data(), texte.size()))), nullptr);
        }
    };
    juce::ValueTree casesArbre ("CASES");
    ecrireCases (casesArbre, casesSaisies());
    state.appendChild (casesArbre, nullptr);
    {
        if (courant >= 0 && ! enApplication.load() && ! rappeler)
            emplacements[courant] = releve();
        juce::ValueTree tous ("EMPLACEMENTS");
        tous.setProperty ("courant", courant, nullptr);
        for (int k = 0; k < nbEmplacements; ++k)
        {
            juce::ValueTree e ("EMPLACEMENT");
            e.setProperty ("rempli", emplacements[k].rempli, nullptr);
            if (emplacements[k].rempli)
            {
                for (int r = 0; r < nbReglagesEmplacement; ++r)
                    e.setProperty (idsEmplacement[r], emplacements[k].valeurs[r], nullptr);
                ecrireCases (e, emplacements[k].cases);
            }
            tous.appendChild (e, nullptr);
        }
        state.appendChild (tous, nullptr);
    }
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
    chargement = true; // la minuterie ne touche plus aux emplacements ni aux parametres jusqu'a la fin
    // Etat d'avant la version 2 : quatre roles (Basse, Accords, Arpege, Melodie). Arpege et Melodie deviennent Accords.
    if (static_cast<int> (state.getProperty ("version_etat", 1)) < 2)
        for (auto enfant : state)
            if (enfant.getProperty ("id").toString() == "role" && static_cast<double> (enfant.getProperty ("value", 0.0)) >= 1.5)
                enfant.setProperty ("value", 1.0, nullptr);
    editorWidth = juce::jlimit (760, 1600, static_cast<int> (state.getProperty ("largeur", 960)));
    editorHeight = juce::jlimit (640, 1200, static_cast<int> (state.getProperty ("hauteur", 720)));
    // Tolerance : un parametre absent de l'etat (etat d'avant son arrivee) reprend sa valeur par defaut, pas la valeur
    // courante de l'instance.
    for (auto* parametre : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (parametre))
            if (! state.getChildWithProperty ("id", p->getParameterID()).isValid())
            {
                juce::ValueTree enfant ("PARAM");
                enfant.setProperty ("id", p->getParameterID(), nullptr);
                enfant.setProperty ("value", p->convertFrom0to1 (p->getDefaultValue()), nullptr);
                state.appendChild (enfant, nullptr);
            }

    // Cases saisies et emplacements (version 3) : lus avec tolerance, retires de l'arbre des parametres.
    const auto lireCases = [] (const juce::ValueTree& arbre)
    {
        compost_plugin::CasesSaisies c {};
        for (int i = 0; i < compost_plugin::accordsMax; ++i)
            compost_plugin::saisir (c[static_cast<size_t> (i)], arbre.getProperty ("c" + juce::String (i)).toString().toStdString());
        return c;
    };
    const auto casesArbre = state.getChildWithName ("CASES");
    const auto tous = state.getChildWithName ("EMPLACEMENTS");
    const auto lues = lireCases (casesArbre); // arbre absent : toutes libres
    state.removeChild (casesArbre, nullptr);
    state.removeChild (tous, nullptr);
    {
        const juce::ScopedLock v (verrouEmplacements);
        for (auto& e : emplacements)
            e = {};
        courant = -1;
        if (tous.isValid())
        {
            for (int k = 0; k < nbEmplacements && k < tous.getNumChildren(); ++k)
            {
                const auto e = tous.getChild (k);
                if (! static_cast<bool> (e.getProperty ("rempli", false)))
                    continue;
                emplacements[k].rempli = true;
                for (int r = 0; r < nbReglagesEmplacement; ++r)
                {
                    const auto* p = apvts.getParameter (idsEmplacement[r]);
                    const float defaut = p != nullptr ? p->convertFrom0to1 (p->getDefaultValue()) : 0.0f;
                    const auto lu = static_cast<float> (static_cast<double> (e.getProperty (idsEmplacement[r], defaut)));
                    emplacements[k].valeurs[r] = std::isfinite (lu) && p != nullptr
                                                     ? p->convertFrom0to1 (p->convertTo0to1 (lu)) // borne et arrondi au pas
                                                     : defaut;
                }
                emplacements[k].cases = lireCases (e);
            }
            const int c = static_cast<int> (tous.getProperty ("courant", -1));
            courant = c >= 0 && c < nbEmplacements && emplacements[c].rempli ? c : -1;
        }
        // L'emplacement courant fait foi : la prochaine synchronisation le remet (parametres et cases), ce qui repare un
        // etat sauve pendant qu'un emplacement etait remis.
        rappeler = courant >= 0;
        const juce::SpinLock::ScopedLockType vc (verrouCases);
        saisies = lues;
    }
    apvts.replaceState (state);
    chargement = false;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
