// Tests du plugin entier, lances par ctest (compost_routage) : ce que l'essai dans Live suppose deja acquis.
#include <cstdlib>
#include "PluginEditor.h"
#include "EditeurCommun.h" // etape CB : la roue des Preferences
#include "compost/ternaire.h"
#include "compost/navigateur.h"
#include "PluginProcessor.h"
#include "Savoir.h"
#include "Transport.h" // etape BC : le transport de l'application autonome
#include "Fichiers.h"  // etape BD : grille et recette ouvertes et enregistrees par l'application

#include "compost/critique.h"
#include "compost/recette.h"
#include "compost/batterie.h"
#include "compost/retouche.h" // etape BE

#include <cstring>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <clocale>
#include <string>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <tuple>
#include <vector>

#include <compost/version.h>

// Sonde d'allocation (meme principe que tools/outil/outil.cpp) : compte les malloc / free faits par le fil qui
// l'active, pendant processBlock. glibc seulement ; ailleurs le test dit qu'il ne mesure pas.
#if defined(__GLIBC__)
 #define COMPOST_SONDE 1
extern "C"
{
void* __libc_malloc (size_t);
void* __libc_calloc (size_t, size_t);
void* __libc_realloc (void*, size_t);
void* __libc_memalign (size_t, size_t);
void __libc_free (void*);
}
namespace sonde
{
static thread_local bool active = false;
static std::atomic<long> compte { 0 };
static inline void note() noexcept
{
    if (active)
        compte.fetch_add (1, std::memory_order_relaxed);
}
}
extern "C"
{
void* malloc (size_t n) noexcept { sonde::note(); return __libc_malloc (n); }
void* calloc (size_t a, size_t b) noexcept { sonde::note(); return __libc_calloc (a, b); }
void* realloc (void* p, size_t n) noexcept { sonde::note(); return __libc_realloc (p, n); }
void* memalign (size_t a, size_t n) noexcept { sonde::note(); return __libc_memalign (a, n); }
void* aligned_alloc (size_t a, size_t n) noexcept { sonde::note(); return __libc_memalign (a, n); }
int posix_memalign (void** out, size_t a, size_t n) noexcept
{
    sonde::note();
    void* p = __libc_memalign (a, n);
    if (p == nullptr)
        return 12;
    *out = p;
    return 0;
}
void free (void* p) noexcept
{
    if (p != nullptr)
        sonde::note();
    __libc_free (p);
}
}
#else
 #define COMPOST_SONDE 0
namespace sonde
{
static bool active = false;
static std::atomic<long> compte { 0 };
}
#endif

namespace
{
int echecs = 0;

void verifier (bool condition, const char* nom, const juce::String& detail = {})
{
    std::printf ("  %s  %s %s\n", condition ? "OK   " : "ECHEC", nom, detail.toRawUTF8());
    if (! condition)
        ++echecs;
}

struct Tete final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setTimeSignature (TimeSignature { numerateur, denominateur });
        info.setPpqPosition (ppq);
        info.setIsPlaying (lecture);
        return info;
    }
    double bpm = 140.0, ppq = 0.0;
    int numerateur = 4;
    int denominateur = 4; // etape AL
    bool lecture = true;
};

struct Evenement
{
    juce::int64 echantillon;
    int canal, hauteur;
    bool on;
    bool operator== (const Evenement& o) const
    {
        return echantillon == o.echantillon && canal == o.canal && hauteur == o.hauteur && on == o.on;
    }
};

/** Les reglages des roles d'une instance neuve des 0.1.3 a 0.1.11 (avant les defauts de l'etape WB). */
void reglagesDAvantWB (PluginProcessor& plugin)
{
    const std::pair<const char*, float> avant[] = { { "arpege_vitesse", 6.0f }, { "arpege_gate", 0.8f }, { "melodie_ambitus", 12.0f },
                                                    { "melodie_ornements", 0.2f }, { "communes_basse", 0.0f } };
    for (const auto& [id, v] : avant)
        if (auto* p = plugin.apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
}

/** Etape Y : une instance neuve joue 4 mesures par accord. Les tests d'avant decrivent un accord par mesure (defaut des
    0.0.7 a 0.1.14) : ils le remettent ; etapeY essaie le nouveau defaut. */
void reglagesDAvantY (PluginProcessor& plugin)
{
    if (auto* p = plugin.apvts.getParameter ("duree_accord"))
        p->setValueNotifyingHost (p->convertTo0to1 (1.0f));
}

/** Fait tourner le plugin comme un hote et ramasse le MIDI qu'il produit. */
struct Banc
{
    explicit Banc (int bloc = 512, double sr = 48000.0) : tailleBloc (bloc), frequence (sr)
    {
        plugin = std::make_unique<PluginProcessor>();
        // Etape W : une instance neuve part en redemarrage Instantane. Les tests d'avant decrivent la lecture des 0.1.x
        // (table prise au debut de la mesure) : le banc se met en Mesure ; etapeW essaie Instantane et Cycle.
        if (auto* r = plugin->apvts.getParameter ("redemarrage"))
            r->setValueNotifyingHost (r->convertTo0to1 (static_cast<float> (PluginProcessor::redemarrageMesure)));
        // Etape WB : nouveaux defauts des instances neuves (arpege 1/4 et gate 10 %, melodie sans ornement et ambitus au
        // plus bas, notes communes de la basse rejouees). Les tests d'avant decrivent les reglages des 0.1.x : le banc
        // les remet ; etapeWB essaie les nouveaux.
        reglagesDAvantWB (*plugin);
        reglagesDAvantY (*plugin);
        // Etape AA : l'Ecoute reste a 0 % pour une instance neuve (question 8 b) ; le banc la met a 0 de toute facon.
        if (auto* e = plugin->apvts.getParameter ("temoin"))
            e->setValueNotifyingHost (e->convertTo0to1 (0.0f));
        plugin->setPlayHead (&tete);
        plugin->setRateAndBufferSizeDetails (sr, bloc);
        plugin->prepareToPlay (sr, bloc);
    }

    void regler (const char* id, float valeur)
    {
        auto* p = plugin->apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (valeur));
        // Etape AA (question 9) : la sortie 1 devient "Tous les roles". Les tests ecrits pour l'ancienne "4 voix" (basse et
        // accords) la retrouvent : arpege, melodie et batterie muets. etapeAA essaie "Tous les roles" sans muet.
        if (std::string (id) == "sortie" && valeur > 0.5f && quatreVoix)
            for (const char* muet : { "muet_arpege", "muet_melodie", "muet_batterie", "muet_nappe", "muet_contrechant", "muet_fx" }) // etape AN : + la nappe
                if (auto* m = plugin->apvts.getParameter (muet))
                    m->setValueNotifyingHost (1.0f);
        plugin->synchroniserPartie(); // ce que fait la minuterie de l'instance (20 fois par seconde) : "role" et "partie" se suivent
    }
    bool quatreVoix = true; // voir regler ("sortie", 1)

    /** Au depart, le fil audio a deja la derniere table. Il la lit avec un essai de verrou : si le fil du chef tient le
        verrou a cet instant (machine lente), le premier bloc partait sans elle, ou avec l'ancienne, et le test echouait
        au hasard. Des blocs a l'arret la lui donnent avant. */
    void prendreLaTable()
    {
        juce::AudioBuffer<float> audio (2, tailleBloc);
        tete.lecture = false;
        for (int i = 0; i < 500 && plugin->vuNumeroTable.load() != plugin->tableVue().numero; ++i)
        {
            if (i > 0)
                juce::Thread::sleep (1);
            midi.clear();
            sonde::active = true;
            plugin->processBlock (audio, midi);
            sonde::active = false;
            ramasser(); // l'annonce de l'accordage (RPN) peut partir des l'arret
        }
        tete.lecture = true;
        if (plugin->vuNumeroTable.load() != plugin->tableVue().numero)
            verifier (false, "banc : le fil audio n'a pas recu la table avant le depart");
    }
    bool jouait = false;
    bool departDirect = false; // vrai : part sans attendre la table, comme un hote (test "depart direct")

    /** En lecture : des blocs jusqu'a ce que le fil audio ait la table que le chef vient de publier (meme raison). */
    void recevoirLaTable()
    {
        for (int i = 0; i < 500 && plugin->vuNumeroTable.load() != plugin->tableVue().numero; ++i)
        {
            bloc();
            juce::Thread::sleep (1);
        }
    }

    void ramasser()
    {
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn() || m.isNoteOff())
                evenements.push_back ({ total + meta.samplePosition, m.getChannel(), m.getNoteNumber(), m.isNoteOn() });
            else if (m.isController()) // etape AK
                controles.push_back ({ total + meta.samplePosition, m.getChannel(), m.getControllerNumber(), m.getControllerValue() });
            else if (m.isPitchWheel()) // etape AM : la molette, avec le nombre de notes deja sorties (l'ordre au meme echantillon)
                molettes.push_back ({ total + meta.samplePosition, m.getChannel(), m.getPitchWheelValue(), static_cast<int> (evenements.size()) });
        }
    }

    void bloc()
    {
        if (tete.lecture && ! jouait && ! departDirect)
            prendreLaTable();
        jouait = tete.lecture;
        juce::AudioBuffer<float> audio (2, tailleBloc);
        midi.clear();
        tete.ppq = static_cast<double> (position) / frequence * tete.bpm / 60.0 + decalagePpq;
        sonde::active = true; // tout malloc / free d'ici a la ligne suivante vient du fil audio du plugin
        plugin->processBlock (audio, midi);
        sonde::active = false;
        ramasser();
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < tailleBloc; ++i)
                crete = std::max (crete, std::abs (audio.getSample (c, i)));
        if (enregistrement != nullptr) // etape X : le son de l'Ecoute, pour un rendu
            for (int i = 0; i < tailleBloc; ++i)
                enregistrement->push_back (audio.getSample (0, i));
        if (tete.lecture)
            position += tailleBloc;
        total += tailleBloc;
    }

    /** Etape DB : attend la table du chef a l'arret, puis repart de zero, lecture lancee. Le fil audio lit la table avec un
        essai de verrou : partir pendant que le chef la pose donnait parfois un premier bloc sans table. */
    void departAvecTable()
    {
        plugin->chef().attendre (20000);
        tete.lecture = false;
        for (int i = 0; i < 8; ++i)
        {
            bloc();
            juce::Thread::sleep (2);
        }
        tete.lecture = true;
        position = total = 0;
        evenements.clear();
        controles.clear();
        molettes.clear();
    }

    void secondes (double s)
    {
        const auto fin = total + static_cast<juce::int64> (s * frequence);
        while (total < fin)
            bloc();
    }

    int tenues() const
    {
        std::vector<Evenement> ouvertes;
        for (const auto& e : evenements)
        {
            if (e.on)
                ouvertes.push_back (e);
            else
                for (size_t i = 0; i < ouvertes.size(); ++i)
                    if (ouvertes[i].canal == e.canal && ouvertes[i].hauteur == e.hauteur)
                    {
                        ouvertes.erase (ouvertes.begin() + static_cast<std::ptrdiff_t> (i));
                        break;
                    }
        }
        return static_cast<int> (ouvertes.size());
    }

    std::unique_ptr<PluginProcessor> plugin;
    Tete tete;
    int tailleBloc;
    double frequence;
    double decalagePpq = 0.0;
    juce::int64 position = 0, total = 0;
    std::vector<Evenement> evenements;
    struct Controle // etape AK : les messages de controle sortis
    {
        juce::int64 echantillon;
        int canal, numero, valeur;
        bool operator== (const Controle&) const = default;
    };
    std::vector<Controle> controles;
    struct Molette // etape AM : les messages de molette sortis
    {
        juce::int64 echantillon;
        int canal, valeur, rang; // rang : nombre d'evenements de notes sortis avant elle
        bool operator== (const Molette&) const = default;
    };
    std::vector<Molette> molettes;
    float crete = 0.0f;
    std::vector<float>* enregistrement = nullptr;
    juce::MidiBuffer midi = [] { juce::MidiBuffer m; m.ensureSize (65536); return m; }(); // jamais realloue cote banc
};
std::string lireFichier (const std::filesystem::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::ostringstream t;
    t << f.rdbuf();
    return t.str();
}

/** Base embarquee (palier 2, etape 1) : la meme que sur disque, et les memes compositions que la ligne de commande. */
void baseEmbarquee()
{
    const auto debut = std::chrono::steady_clock::now();
    const auto& base = compost_plugin::baseEmbarquee();
    const auto ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - debut).count();
    juce::String erreurs;
    for (const auto& e : base.erreurs)
        erreurs << e << " ; ";
    verifier (base.valide() && ! base.regles.empty(), "base embarquee : valide", erreurs + juce::String (juce::roundToInt (ms)) + " ms");
    verifier (&base == &compost_plugin::baseEmbarquee(), "base embarquee : lue une fois par processus");

    // Chaque fichier JSON de savoir/ est embarque, octet pour octet.
    const std::filesystem::path disque (COMPOST_SAVOIR_DISQUE);
    const auto fichiers = compost_plugin::fichiersEmbarques();
    int surDisque = 0;
    bool memes = true;
    for (const auto& e : std::filesystem::recursive_directory_iterator (disque))
        if (e.is_regular_file() && e.path().extension() == ".json")
        {
            ++surDisque;
            const auto nom = std::filesystem::relative (e.path(), disque).generic_string();
            bool trouve = false;
            for (const auto& f : fichiers)
                if (f.nom == nom)
                    trouve = std::string (f.contenu) == lireFichier (e.path());
            memes = memes && trouve;
        }
    verifier (memes && surDisque == static_cast<int> (fichiers.size()), "base embarquee : tous les fichiers de savoir/, a l'octet",
              juce::String (static_cast<int> (fichiers.size())) + " fichiers");

    const auto sienne = compost::chargerBase (disque);
    bool pareil = sienne.valide() && sienne.regles.size() == base.regles.size() && sienne.modes.size() == base.modes.size()
                  && sienne.tables.size() == base.tables.size() && sienne.profils.size() == base.profils.size();
    for (size_t i = 0; pareil && i < base.regles.size(); ++i)
        pareil = sienne.regles[i].id == base.regles[i].id;
    verifier (pareil, "base embarquee : meme base que sur disque");

    // Memes recettes, memes fichiers que la ligne de commande (recettes/reference, a l'octet).
    const std::filesystem::path recettes (COMPOST_RECETTES);
    int comparees = 0;
    bool identiques = true;
    juce::String ecart;
    for (const char* nom : { "classique-savante", "rock-pop-folk", "jazz-funk-hiphop", "electro", "perso" })
    {
        const auto lu = compost::lireRecette (base, lireFichier (recettes / (std::string (nom) + ".json")));
        const auto c = lu ? compost::composer (base, *lu.valeur) : compost::Composition {};
        const auto midi = compost::exporterMidi (base, c);
        const bool ok = ! midi.empty() && std::string (midi.begin(), midi.end()) == lireFichier (recettes / "reference" / (std::string (nom) + ".mid"))
                        && compost::exporterMusicXml (base, c) == lireFichier (recettes / "reference" / (std::string (nom) + ".musicxml"));
        if (! ok && ecart.isEmpty())
            ecart = nom;
        identiques = identiques && ok;
        ++comparees;
    }
    verifier (identiques && comparees == 5, "base embarquee : les cinq recettes du depot redonnent leurs fichiers de reference", ecart);
}
bool memeTable (const compost_plugin::Table& a, const compost_plugin::Table& b)
{
    if (a.cases != b.cases || a.accordsParMesure != b.accordsParMesure)
        return false;
    return std::memcmp (a.hauteurs, b.hauteurs, sizeof (a.hauteurs)) == 0
           && std::memcmp (a.chiffrages, b.chiffrages, sizeof (a.chiffrages)) == 0;
}

juce::String decrire (const compost_plugin::Table& t)
{
    juce::String s;
    for (int i = 0; i < t.cases; ++i)
        s << juce::String::fromUTF8 (t.chiffrages[i]) << " ";
    return s;
}

/** Le chef (palier 2, etape 2) : reglages -> recette -> composition hors du fil audio -> table publiee. */
void chef()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();

    // Les modes proposes : tous dans la base, et toute la base proposee (un mode ajoute s'ajoute en fin de liste).
    bool tous = static_cast<int> (base.modes.size()) == nbModes;
    for (int i = 0; i < nbModes; ++i)
        tous = tous && base.mode (modesDuPlugin[i]) != nullptr && base.mode (modesDuPlugin[i])->id == modesDuPlugin[i];
    for (int i = 0; i < nbStyles; ++i)
        tous = tous && base.profil (stylesDuPlugin[i]) != nullptr;
    verifier (tous, "chef : les 25 modes et les 5 styles de la base, tous proposes");

    // Les styles pesables (etape H) : tous ceux de la base (profils avec un champ "style"), dans l'ordre fige, chacun
    // avec son reglage de poids et sa place dans les emplacements.
    {
        int dansLaBase = 0;
        for (const auto& p : base.profils)
            dansLaBase += p.style.empty() ? 0 : 1;
        bool pesables = dansLaBase == nbStylesPeses;
        for (int k = 0; k < nbStylesPeses; ++k)
        {
            const auto* p = base.profil (stylesPeses[k]);
            pesables = pesables && p != nullptr && ! p->style.empty()
                       && std::string (PluginProcessor::idsEmplacement[11 + k]) == idsPoids[k];
        }
        verifier (pesables, "styles : les 12 styles pesables de la base, un poids chacun, ranges dans les emplacements");
        verifier (poidsDuStyleAncien (0) == Poids { 0, 0, 0, 0, 0, 0, 100 } && poidsDuStyleAncien (1) == poidsDefaut
                      && poidsDuStyleAncien (2) == Poids { 0, 100, 0, 0, 0, 35, 0 } && poidsDuStyleAncien (3) == poidsDefaut
                      && poidsDuStyleAncien (4) == poidsDefaut,
                  "styles : conversion du reglage style d'avant en poids");
        verifier (proportions (Poids { 50, 0, 0, 0, 0, 0, 0 }) == proportions (poidsDefaut) && proportions (Poids {}) == Poids {}
                      && proportions (Poids { 100, 100, 0, 0, 0, 0, 0 })[0] == 5000,
                  "styles : le contexte garde le melange (proportions), pas les valeurs des reglages");
    }

    // La recette des reglages par defaut est celle du depot (tests/chef-defaut.json) : `compost tests/chef-defaut.json`
    // redonne la progression du chef.
    std::string err;
    const auto recette = recetteDe (base, Reglages {}, err);
    auto attendue = lireFichier (std::filesystem::path (COMPOST_TESTS) / "chef-defaut.json");
    attendue.erase (std::remove (attendue.begin(), attendue.end(), '\r'), attendue.end()); // depot lu sous Windows
    verifier (recette == attendue,
              "chef : recette des reglages par defaut = tests/chef-defaut.json", juce::String (err));

    // Memes reglages = meme table que la ligne de commande : le plugin compose avec la base embarquee ; la vraie ligne
    // de commande compose la meme recette avec la base du disque, et son fichier MIDI est celui de la composition dont
    // la table du plugin est la copie.
    {
        struct Cas { const char* nom; std::vector<std::pair<const char*, float>> reglages; std::vector<const char*> cases = {}; };
        const std::vector<Cas> cas {
            { "defaut", {} },
            { "do ionien classique, surprise 0", { { "tonique", 0 }, { "gamme", 0 }, { "poids_pop_rock", 0.0f }, { "poids_classique", 1.0f }, { "surprise", 0.0f } } },
            { "quatre sons, 8 accords, graine 4242", { { "sons", 1 }, { "accords", 8 }, { "graine", 4242 } } },
            { "fusion, deux par mesure, 5 accords", { { "texture", 1 }, { "duree_accord", 0 }, { "accords", 5 }, { "surprise", 0.83f } } },
            { "fa# fx-mineur-plus, pop rock et un peu de soul", { { "tonique", 6 }, { "gamme", 24 }, { "poids_soul_funk", 0.35f }, { "graine", 9999 } } },
            { "sib dorien jazz, surprise 1", { { "tonique", 10 }, { "gamme", 1 }, { "poids_pop_rock", 0.0f }, { "poids_jazz", 1.0f }, { "surprise", 1.0f } } },
            { "cases saisies : ? iv ? V7, quatre sons", { { "sons", 1 }, { "graine", 31 } }, { "", "iv", "", "V7" } },
            { "cases saisies hors du cycle gardees", { { "accords", 3 } }, { "i", "", "", "VI", "VII" } },
        };
        const auto disque = compost::chargerBase (std::filesystem::path (COMPOST_SAVOIR_DISQUE));
        const auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("compost-chef-tests");
        dossier.deleteRecursively();
        dossier.createDirectory();
        for (const auto& c : cas)
        {
            Banc b;
            for (const auto& [id, v] : c.reglages)
                b.regler (id, v);
            for (size_t i = 0; i < c.cases.size(); ++i)
            {
                juce::String e;
                b.plugin->saisirCase (static_cast<int> (i), c.cases[i], e);
            }
            const bool fini = b.plugin->chef().attendre (20000);
            const auto table = b.plugin->chef().derniere();
            Reglages r;
            b.plugin->reglagesDuChef (r);
            const auto texte = recetteDe (base, r, err);

            // La ligne de commande, sur la recette ecrite dans un fichier.
            const auto fichier = dossier.getChildFile ("chef.json");
            fichier.replaceWithText (juce::String::fromUTF8 (texte.c_str()));
            const auto commande = juce::String ("\"") + COMPOST_CLI + "\" \"" + fichier.getFullPathName() + "\" --sortie \""
                                  + dossier.getFullPathName() + "\" --savoir \"" + COMPOST_SAVOIR_DISQUE + "\" > \""
                                  + dossier.getChildFile ("sortie.txt").getFullPathName() + "\" 2>&1";
           #if JUCE_WINDOWS
            const int code = std::system (("\"" + commande + "\"").toRawUTF8()); // cmd /c retire les guillemets du bord
           #else
            const int code = std::system (commande.toRawUTF8());
           #endif
            const auto midiCli = lireFichier (dossier.getChildFile ("chef.mid").getFullPathName().toStdString());

            const auto lu = compost::lireRecette (disque, texte);
            const auto composition = lu ? compost::composer (disque, *lu.valeur) : compost::Composition {};
            const auto midi = compost::exporterMidi (disque, composition);
            Table reference;
            const bool ok = tableDe (composition, reference, err);
            ecrireOrthographe (disque, composition, reference);
            const bool memeOrthographe = table.orthographiee && reference.orthographiee && table.quintes == reference.quintes
                                         && std::memcmp (table.lettres, reference.lettres, sizeof (table.lettres)) == 0
                                         && std::memcmp (table.alterations, reference.alterations, sizeof (table.alterations)) == 0
                                         && std::memcmp (table.octaves, reference.octaves, sizeof (table.octaves)) == 0;
            verifier (memeOrthographe, "chef : meme orthographe (portee) que la ligne de commande", juce::String (c.nom));
            verifier (fini && ok && code == 0 && table.cases > 0 && memeTable (table, reference)
                          && std::string (midi.begin(), midi.end()) == midiCli,
                      "chef : meme table que la ligne de commande", juce::String (c.nom) + " : " + decrire (table) + juce::String (err));
            dossier.getChildFile ("chef.mid").deleteFile();
        }
        dossier.deleteRecursively();
    }

    // Un pupitre ne compose pas : passe en pupitre, ses reglages bougent, aucune table nouvelle.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        const auto avant = b.plugin->chef().derniere().numero;
        b.regler ("mode", 1.0f);
        b.regler ("graine", 77.0f);
        juce::Thread::sleep (300);
        verifier (avant > 0 && b.plugin->chef().derniere().numero == avant, "chef : un pupitre ne compose rien");
    }

    // Composition impossible par les reglages du plugin : une pentatonique n'a que deux triades, un cycle impair qui
    // boucle ne peut pas les alterner (un accord par case : depuis l'etape AD, une reprise le permet). La table d'avant
    // reste, le message est garde.
    {
        Banc b;
        b.regler ("rythme_harmonique", 1.0f);
        b.plugin->chef().attendre (20000);
        const auto avant = b.plugin->chef().derniere();
        b.regler ("gamme", 21.0f); // pentatonique majeure
        b.regler ("accords", 3.0f);
        b.plugin->chef().attendre (20000);
        const auto apres = b.plugin->chef().derniere();
        verifier (avant.cases > 0 && ! b.plugin->chef().erreur().empty() && memeTable (avant, apres) && apres.numero == avant.numero,
                  "chef : pentatonique, triades, 3 accords : refus, table d'avant gardee, message garde",
                  juce::String::fromUTF8 (b.plugin->chef().erreur().c_str()));
    }

    // Puis un chef a part, pilote avec des reglages hors bornes, et la reprise apres le refus.
    {
        std::atomic<int> gamme { 5 };
        Chef seul (base, [&] (Reglages& r) { r = Reglages {}; r.gamme = gamme.load(); return true; });
        seul.attendre (20000);
        const auto avant = seul.derniere();
        gamme = 99;
        seul.attendre (20000);
        const auto apres = seul.derniere();
        verifier (avant.cases > 0 && ! seul.erreur().empty() && memeTable (avant, apres) && apres.numero == avant.numero,
                  "chef : composition impossible, table d'avant gardee et message garde", juce::String (seul.erreur()));
        Table copie = avant;
        verifier (! seul.lire (copie), "chef : le fil audio garde sa table apres un refus");
        gamme = 0;
        seul.attendre (20000);
        bool recue = seul.lire (copie);
        for (int i = 0; i < 500 && ! recue; ++i) // essai de verrou : le fil du chef peut le tenir a cet instant
        {
            juce::Thread::sleep (1);
            recue = seul.lire (copie);
        }
        verifier (seul.erreur().empty() && seul.derniere().numero == avant.numero + 1 && recue
                      && copie.numero == avant.numero + 1 && copie.chiffrages[0][0] == 'I',
                  "chef : apres un refus, la composition suivante repart", decrire (copie));
    }

    // Tous les modes, styles et nombres de sons, 8 accords : chacun compose, en peu de temps (le fil du chef ne bloque
    // jamais longtemps la fermeture).
    {
        double pire = 0.0;
        int refuses = 0;
        juce::String lent;
        for (int g = 0; g < nbModes; ++g)
            for (int st = 0; st < nbStylesPeses; ++st)
                for (int sons : { 3, 4 })
                {
                    Reglages r;
                    r.gamme = g;
                    r.poids = {};
                    r.poids[static_cast<size_t> (st)] = 100;
                    r.sons = sons;
                    r.accords = 8;
                    r.fusion = st == 3;
                    Table t;
                    const auto debut = std::chrono::steady_clock::now();
                    if (! composerTable (base, r, t, err))
                        ++refuses;
                    const auto ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - debut).count();
                    if (ms > pire)
                    {
                        pire = ms;
                        lent = juce::String (modesDuPlugin[g]) + " " + stylesPeses[st] + " " + juce::String (sons);
                    }
                }
        verifier (refuses == 0 && pire < 2000.0, "chef : 8 accords, chaque mode, style et nombre de sons, compose en moins de 2 s",
                  "pire " + juce::String (juce::roundToInt (pire)) + " ms (" + lent + "), " + juce::String (refuses) + " refus sur " + juce::String (nbModes * nbStylesPeses * 2));
    }

    // Toutes les longueurs de cycle et les deux rythmes : les seuls refus sont les pentatoniques en triades avec un cycle
    // impair (paliers/PALIER-2.md, Questions ouvertes). Si le moteur change, ce test le dit.
    {
        juce::String inattendus;
        int refuses = 0;
        for (int g = 0; g < nbModes; ++g)
            for (int sons : { 3, 4 })
                for (int n = 2; n <= 8; ++n)
                    for (int apm : { 1, 2 })
                    {
                        Reglages r;
                        r.gamme = g;
                        r.sons = sons;
                        r.accords = n;
                        r.accordsParMesure = apm;
                        r.rythmeHarmonique = 1; // un accord par case (avec les reprises du style, tout compose : plus bas)
                        Table t;
                        const bool ok = composerTable (base, r, t, err);
                        const bool pentatonique = std::string (modesDuPlugin[g]).rfind ("pentatonique-", 0) == 0;
                        const bool attendu = ! (pentatonique && sons == 3 && n % 2 == 1);
                        if (! ok)
                            ++refuses;
                        if (ok != attendu && inattendus.length() < 300)
                            inattendus << modesDuPlugin[g] << " " << sons << " sons " << n << "x" << apm << " ; ";
                    }
        verifier (inattendus.isEmpty() && refuses == 12, "chef : 700 combinaisons, refus seulement pentatonique + triades + cycle impair",
                  juce::String (refuses) + " refus " + inattendus);
        // Etape AD : avec les reprises du pop rock (defaut), le cycle impair d'une pentatonique compose (un accord tenu).
        int composes = 0;
        for (int n : { 3, 5, 7 })
        {
            Reglages r;
            r.gamme = 21; // pentatonique majeure
            r.accords = n;
            Table t;
            composes += composerTable (base, r, t, err) ? 1 : 0;
        }
        verifier (composes == 3, "etape AD : pentatonique en triades, cycle impair : compose avec une reprise", juce::String (composes));
    }

    // Langue de l'hote avec virgule decimale : le chef compose quand meme (lecteur JSON en "C" sur son fil).
    {
        const std::string avant = std::setlocale (LC_ALL, nullptr);
        const char* virgule = nullptr;
        for (const char* l : { "fr_FR.UTF-8", "fr_FR.utf8", "de_DE.UTF-8", "de_DE.utf8", "French_France.1252", "fr_FR" })
            if (std::setlocale (LC_ALL, l) != nullptr)
            {
                virgule = l;
                break;
            }
        if (virgule == nullptr)
            verifier (true, "chef : langue a virgule decimale absente de cette machine, non teste");
        else
        {
            Chef seul (base, [] (Reglages& r) { r = Reglages {}; return true; });
            seul.attendre (20000);
            verifier (seul.erreur().empty() && seul.derniere().cases == 4, "chef : compose sous une langue a virgule decimale",
                      juce::String (virgule) + " " + juce::String (seul.erreur()));
        }
        std::setlocale (LC_ALL, avant.c_str());
    }

    // Aucun calcul ni allocation sur le fil audio : la graine change en lecture, de nouvelles tables arrivent, et
    // processBlock ne fait ni malloc ni free.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        b.secondes (0.2); // premiere table prise par le fil audio
        const auto premiere = b.plugin->vuNumeroTable.load();
        const long avant = sonde::compte.load();
        for (int g = 1; g <= 20; ++g)
        {
            b.regler ("graine", static_cast<float> (g));
            b.secondes (0.2); // 4 s en tout : plusieurs mesures, des notes partent et s'arretent
        }
        b.plugin->chef().attendre (20000);
        b.recevoirLaTable();
        b.secondes (0.1);
        const long n = sonde::compte.load() - avant;
        verifier (premiere > 0 && b.plugin->vuNumeroTable.load() > premiere, "chef : le fil audio recoit les nouvelles tables",
                  juce::String (static_cast<int> (premiere)) + " -> " + juce::String (static_cast<int> (b.plugin->vuNumeroTable.load())));
       #if COMPOST_SONDE
        verifier (n == 0, "chef : aucune allocation dans processBlock pendant les compositions", juce::String (n) + " allocation(s)");
       #else
        verifier (true, "chef : allocations non mesurees sur ce systeme (glibc seulement)");
       #endif
    }

    // Etat : version 3 ; un ancien etat (version 1) avec le role Arpege ou Melodie revient en Accords.
    {
        PluginProcessor p;
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        const auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        verifier (xml != nullptr && xml->getIntAttribute ("version_etat") == 10, "etat : version_etat 10"); // etape AA

        for (const double ancien : { 0.0, 1.0, 2.0, 3.0 })
        {
            juce::XmlElement vieux ("ETAT");
            vieux.setAttribute ("version_etat", 1);
            auto* role = vieux.createNewChildElement ("PARAM");
            role->setAttribute ("id", "role");
            role->setAttribute ("value", ancien);
            juce::MemoryBlock b2;
            juce::AudioProcessor::copyXmlToBinary (vieux, b2);
            PluginProcessor q;
            q.setStateInformation (b2.getData(), static_cast<int> (b2.getSize()));
            const int attendu = ancien < 0.5 ? 0 : 1;
            const int lu = juce::roundToInt (q.apvts.getRawParameterValue ("role")->load());
            const int partie = juce::roundToInt (q.apvts.getRawParameterValue ("partie")->load());
            verifier (lu == attendu && partie == attendu, "etat : ancien role converti (0 Basse, 1 Accords, 2 et 3 -> Accords), partie aussi",
                      juce::String (ancien) + " -> " + juce::String (lu) + ", partie " + juce::String (partie));
        }
    }
}
//==============================================================================
// Lecture (palier 2, etape 3) : position de l'hote -> mesure -> case du cycle -> notes du role, accords tenus.
using Ensemble = std::vector<std::pair<int, int>>; // (canal, hauteur), trie

/** Ce qui sonne apres tous les evenements dates jusqu'a "jusqua" compris. */
Ensemble sonnantes (const Banc& b, juce::int64 jusqua)
{
    Ensemble s;
    for (const auto& e : b.evenements)
    {
        if (e.echantillon > jusqua)
            break;
        const std::pair<int, int> n { e.canal, e.hauteur };
        const auto it = std::find (s.begin(), s.end(), n);
        if (e.on && it == s.end())
            s.push_back (n);
        else if (! e.on && it != s.end())
            s.erase (it);
    }
    std::sort (s.begin(), s.end());
    return s;
}

/** Ce que la table demande pour la case c : basse (voix 0, canal 1), accords (voix 1 a 3, canal 2). */
Ensemble attendu (const compost_plugin::Table& t, int c, bool basse, bool accords)
{
    Ensemble s;
    const auto ajouter = [&] (int canal, int v)
    {
        const std::pair<int, int> n { canal, t.hauteurs[c][v] };
        if (std::find (s.begin(), s.end(), n) == s.end())
            s.push_back (n);
    };
    if (basse)
        ajouter (1, 0);
    if (accords)
        for (int v = 1; v < compost_plugin::voixTable; ++v)
            ajouter (2, v);
    std::sort (s.begin(), s.end());
    return s;
}

/** Echantillon (depuis le debut du banc, sans decalage) de la date "noires". */
juce::int64 frontiere (const Banc& b, double noires)
{
    return static_cast<juce::int64> (std::ceil (noires / (b.tete.bpm / (60.0 * b.frequence)) - 1.0e-6));
}

/** Un note-on pour une note qui sonne deja, ou un note-off pour une note qui ne sonne pas. */
int incoherences (const Banc& b)
{
    int n = 0;
    Ensemble s;
    for (const auto& e : b.evenements)
    {
        const std::pair<int, int> note { e.canal, e.hauteur };
        const auto it = std::find (s.begin(), s.end(), note);
        if (e.on == (it != s.end()))
            ++n;
        if (e.on && it == s.end())
            s.push_back (note);
        else if (! e.on && it != s.end())
            s.erase (it);
    }
    return n;
}

/** Evenements hors des debuts de case (a un echantillon pres), a partir de "depuis". */
int horsCases (const Banc& b, double noiresParCase, juce::int64 depuis = 0)
{
    int n = 0;
    for (const auto& e : b.evenements)
    {
        if (e.echantillon < depuis)
            continue;
        const double noires = static_cast<double> (e.echantillon) * b.tete.bpm / (60.0 * b.frequence);
        const auto k = static_cast<juce::int64> (std::llround (noires / noiresParCase));
        if (std::llabs (frontiere (b, static_cast<double> (k) * noiresParCase) - e.echantillon) > 1)
            ++n;
    }
    return n;
}

/** Pour chaque case de 0 a "cases" - 1 : ce qui sonne au debut de la case = ce que la table demande. */
bool suitLaTable (const Banc& b, const compost_plugin::Table& t, double noiresParCase, int cases, bool basse, bool accords,
                  juce::String& detail)
{
    for (int k = 0; k < cases; ++k)
    {
        const auto joue = sonnantes (b, frontiere (b, k * noiresParCase) + 1);
        if (joue != attendu (t, k % t.cases, basse, accords))
        {
            detail << "case " << k << " (" << juce::String::fromUTF8 (t.chiffrages[k % t.cases]) << ") ; ";
            return false;
        }
    }
    return true;
}

bool attendreDiffusion (std::uint32_t apres, int millisecondes = 5000)
{
    const auto fin = juce::Time::getMillisecondCounterHiRes() + millisecondes;
    while (juce::Time::getMillisecondCounterHiRes() < fin)
    {
        const auto t = partage().diffusion.derniere (partage().meneur.load());
        if (t.cases > 0 && t.numero > apres)
            return true;
        juce::Thread::sleep (2);
    }
    return false;
}

void lecture()
{
    using compost_plugin::Table;

    // Le chef joue son role, accords tenus, une case par mesure, le cycle en boucle.
    {
        Banc b; // chef, Accords, 140 BPM, 4/4
        b.plugin->chef().attendre (20000);
        const auto t = b.plugin->chef().derniere();
        b.secondes (16.0); // 9 mesures : le cycle de 4 deux fois et plus
        juce::String d;
        verifier (t.cases == 4 && suitLaTable (b, t, 4.0, 9, false, true, d), "lecture : le chef joue les trois voix du haut, case par mesure", d + decrire (t));
        verifier (horsCases (b, 4.0) == 0 && incoherences (b) == 0, "lecture : evenements seulement aux debuts de mesure, sans note-on double",
                  juce::String (horsCases (b, 4.0)) + " hors case, " + juce::String (incoherences (b)) + " incoherence(s)");

        // Accords tenus : une note commune a deux accords voisins ne s'arrete pas et ne repart pas.
        int coupees = 0, communes = 0;
        for (int k = 1; k < 9; ++k)
        {
            const auto avant = attendu (t, (k - 1) % 4, false, true), apres = attendu (t, k % 4, false, true);
            for (const auto& n : avant)
                if (std::find (apres.begin(), apres.end(), n) != apres.end())
                {
                    ++communes;
                    for (const auto& e : b.evenements)
                        if (e.canal == n.first && e.hauteur == n.second && std::llabs (e.echantillon - frontiere (b, k * 4.0)) <= 1)
                            ++coupees;
                }
        }
        verifier (coupees == 0, "lecture : notes communes tenues d'un accord au suivant",
                  juce::String (communes) + " note(s) commune(s), " + juce::String (coupees) + " evenement(s) sur elles");

        b.tete.lecture = false;
        b.bloc();
        verifier (b.tenues() == 0 && b.plugin->vuCase.load() == -1, "arret : chaque note-on a recu son note-off");
        const auto avant = b.evenements.size();
        b.secondes (1.0);
        verifier (b.evenements.size() == avant, "arret : plus rien ne sort");
    }

    // Basse, puis les quatre voix (basse canal 1, accords canal 2) ; temoin a zero : sortie audio muette.
    {
        Banc basse, quatre;
        basse.regler ("role", 0.0f);
        quatre.regler ("sortie", 1.0f);
        basse.plugin->chef().attendre (20000);
        quatre.plugin->chef().attendre (20000);
        const auto t = basse.plugin->chef().derniere();
        basse.secondes (8.0);
        quatre.secondes (8.0);
        juce::String d;
        verifier (suitLaTable (basse, t, 4.0, 4, true, false, d), "lecture : role Basse, la voix grave sur le canal 1", d);
        verifier (suitLaTable (quatre, t, 4.0, 4, true, true, d), "lecture : sortie les quatre voix, canaux 1 et 2", d);
        verifier (quatre.crete < 1.0e-9f, "temoin a zero : sortie audio muette");
    }

    // Memes notes aux memes echantillons quelle que soit la taille de bloc (rythme a deux accords par mesure : plus
    // de changements).
    {
        Banc petit (32), grand (512), irregulier (441);
        for (auto* b : { &petit, &grand, &irregulier })
        {
            b->regler ("sortie", 1.0f);
            b->regler ("duree_accord", 0.0f) /* 1/2 mesure (etat 10) */;
            b->plugin->chef().attendre (20000);
            b->secondes (8.0);
        }
        verifier (! grand.evenements.empty() && petit.evenements == grand.evenements, "memes notes aux memes echantillons : blocs de 32 et de 512",
                  juce::String (static_cast<int> (grand.evenements.size())) + " evenements");
        verifier (irregulier.evenements == grand.evenements, "memes notes aux memes echantillons : blocs de 441 et de 512");
        juce::String d;
        verifier (suitLaTable (grand, grand.plugin->chef().derniere(), 2.0, 8, true, true, d) && horsCases (grand, 2.0) == 0,
                  "lecture : deux accords par mesure, une case par demi-mesure", d);
    }

    // Partir de la mesure k donne ce que donne la lecture depuis zero a la mesure k (plan, "Protocole").
    {
        Banc zero, k;
        k.decalagePpq = 12.0; // trois mesures
        zero.plugin->chef().attendre (20000);
        k.plugin->chef().attendre (20000);
        zero.secondes (14.0);
        k.secondes (6.0);
        bool memes = true;
        for (int m = 0; m < 3; ++m)
            memes = memes && sonnantes (k, frontiere (k, m * 4.0) + 1) == sonnantes (zero, frontiere (zero, (m + 3) * 4.0) + 1);
        verifier (memes && ! k.evenements.empty() && k.evenements.front().echantillon == 0, "lecture : partir de la mesure 3 = la mesure 3 depuis zero");
    }

    // Depart au milieu d'une mesure : l'accord de la case en cours attaque tout de suite.
    {
        Banc b;
        b.decalagePpq = 5.5;
        b.plugin->chef().attendre (20000);
        b.bloc();
        const auto t = b.plugin->chef().derniere();
        verifier (sonnantes (b, 0) == attendu (t, 1, false, true), "lecture : depart en cours de mesure, l'accord en cours attaque au debut du bloc");
    }

    // Mesure a 3/4 : un accord par mesure de trois noires.
    {
        Banc b;
        b.tete.numerateur = 3;
        b.plugin->chef().attendre (20000);
        b.secondes (8.0);
        juce::String d;
        verifier (suitLaTable (b, b.plugin->chef().derniere(), 3.0, 6, false, true, d) && horsCases (b, 3.0) == 0,
                  "lecture : mesure a 3/4, un accord toutes les trois noires", d);
    }

    // Saut en arriere (boucle de l'hote) : tout ce qui sonne est coupe au debut du bloc, puis l'accord de la case.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        b.secondes (3.0);
        const int tenuesAvant = b.tenues();
        b.decalagePpq = -6.0;
        b.bloc();
        const auto debut = b.total - b.tailleBloc;
        int offs = 0, ons = 0;
        for (const auto& e : b.evenements)
            if (e.echantillon == debut)
                (e.on ? ons : offs)++;
        verifier (tenuesAvant == 3 && offs == 3 && ons == 3 && incoherences (b) == 0, "saut : les notes tenues sont coupees au debut du bloc, l'accord repart",
                  juce::String (offs) + " off, " + juce::String (ons) + " on");
        b.secondes (4.0);
        b.tete.lecture = false;
        b.bloc();
        verifier (b.tenues() == 0, "saut puis arret : aucune note pendue");
    }

    // Contournement : note-off de tout, rien ne sort ; a la reprise, la lecture repart de la position.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        b.secondes (1.0);
        juce::AudioBuffer<float> audio (2, b.tailleBloc);
        b.midi.clear();
        b.plugin->processBlockBypassed (audio, b.midi);
        for (const auto meta : b.midi)
            if (meta.getMessage().isNoteOff())
                b.evenements.push_back ({ b.total, meta.getMessage().getChannel(), meta.getMessage().getNoteNumber(), false });
        b.total += b.tailleBloc;
        b.position += b.tailleBloc;
        verifier (b.tenues() == 0, "contournement : note-off de tout ce qui sonnait");
        b.secondes (1.0);
        verifier (b.tenues() == 3 && incoherences (b) == 0, "contournement leve : l'accord en cours repart");
    }

    // Role et sortie changes en lecture : tout est coupe, les nouvelles voix attaquent, rien ne pend.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        b.secondes (1.0);
        b.regler ("role", 0.0f);
        b.secondes (1.0);
        b.regler ("sortie", 1.0f);
        b.secondes (1.0);
        b.tete.lecture = false;
        b.bloc();
        verifier (b.tenues() == 0 && incoherences (b) == 0, "lecture : role et sortie changes en lecture, aucune note pendue ni doublee");
    }

    // Changement de graine en lecture : la nouvelle table entre a la mesure suivante, rien ne pend, rien ne change ailleurs.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        const auto ancienne = b.plugin->chef().derniere();
        b.secondes (2.5); // dans la deuxieme mesure (mesure = 1,71 s)
        b.regler ("graine", 3.0f); // depuis le rang (0.0.10) : une voisine tiree pres du rang, autre que la mediane
        b.plugin->chef().attendre (20000);
        const auto nouvelle = b.plugin->chef().derniere();
        const auto changement = b.total;
        b.secondes (6.0);
        // Premiere mesure qui commence apres l'arrivee de la table.
        int premiere = 0;
        while (frontiere (b, premiere * 4.0) < changement)
            ++premiere;
        const bool avantPareil = sonnantes (b, frontiere (b, (premiere - 1) * 4.0) + 1) == attendu (ancienne, (premiere - 1) % 4, false, true);
        juce::String d;
        bool apres = true;
        for (int k = premiere; k < premiere + 3; ++k)
            apres = apres && sonnantes (b, frontiere (b, k * 4.0) + 1) == attendu (nouvelle, k % nouvelle.cases, false, true);
        verifier (! memeTable (ancienne, nouvelle) && avantPareil && apres && horsCases (b, 4.0) == 0,
                  "graine changee en lecture : nouvelle table a la mesure suivante, rien entre deux mesures",
                  decrire (ancienne) + "-> " + decrire (nouvelle));
        b.tete.lecture = false;
        b.bloc();
        verifier (b.tenues() == 0 && incoherences (b) == 0, "graine changee en lecture : aucune note pendue ni doublee");
    }

    // Rythme harmonique change en lecture (un puis deux accords par mesure) : la nouvelle table entre a une mesure,
    // ses cases tombent ensuite sur les demi-mesures, rien ne pend.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        b.secondes (2.5);
        b.regler ("duree_accord", 0.0f) /* 1/2 mesure (etat 10) */;
        b.plugin->chef().attendre (20000);
        const auto nouvelle = b.plugin->chef().derniere();
        const auto changement = b.total;
        b.secondes (8.0);
        int premiere = 0;
        while (frontiere (b, premiere * 4.0) < changement)
            ++premiere;
        bool suit = nouvelle.accordsParMesure == 2;
        for (int k = 2 * premiere; k < 2 * premiere + 6; ++k)
            suit = suit && sonnantes (b, frontiere (b, k * 2.0) + 1) == attendu (nouvelle, k % nouvelle.cases, false, true);
        const int hors = horsCases (b, 2.0, frontiere (b, premiere * 4.0)); // avant l'arret, dont les note-off tombent ou il tombe
        b.tete.lecture = false;
        b.bloc();
        verifier (suit && hors == 0 && b.tenues() == 0 && incoherences (b) == 0,
                  "rythme change en lecture : deux accords par mesure a partir de la mesure suivante, rien ne pend", decrire (nouvelle));
    }

    // Pre-roll (position negative) : rien avant le debut du morceau, l'accord de la case 0 a la position 0.
    {
        Banc b;
        b.decalagePpq = -4.0;
        b.plugin->chef().attendre (20000);
        b.secondes (3.0);
        const auto zero = frontiere (b, 4.0); // la position 0 de l'hote
        bool avant = true;
        for (const auto& e : b.evenements)
            avant = avant && e.echantillon >= zero - 1;
        verifier (avant && ! b.evenements.empty() && sonnantes (b, zero + 1) == attendu (b.plugin->chef().derniere(), 0, false, true),
                  "pre-roll : rien avant la position 0, puis la case 0");
    }

    // L'hote rappelle prepareToPlay en lecture : les notes tenues recoivent leur note-off au bloc suivant.
    {
        Banc arret, suite;
        for (auto* b : { &arret, &suite })
        {
            b->plugin->chef().attendre (20000);
            b->secondes (1.0);
            b->plugin->prepareToPlay (b->frequence, b->tailleBloc);
        }
        arret.tete.lecture = false;
        arret.bloc();
        suite.secondes (1.0);
        suite.tete.lecture = false;
        suite.bloc();
        verifier (arret.tenues() == 0 && suite.tenues() == 0 && incoherences (arret) == 0 && incoherences (suite) == 0,
                  "prepareToPlay rappele en lecture : aucune note pendue ni doublee");
    }

    // Diffusion : la table d'un autre auteur (ancien meneur) n'est jamais prise ; identifiants jamais reutilises.
    {
        compost_plugin::Diffusion d;
        Table t;
        t.cases = 2;
        t.numero = 7;
        d.publier (t, 11);
        Table dest;
        const bool autre = ! d.lire (dest, 12) && d.derniere (12).cases == 0 && dest.cases == 0;
        const bool meme = d.lire (dest, 11) && dest.cases == 2 && d.aJour (11, 7) && ! d.aJour (12, 7);
        std::uint64_t ids[3];
        for (auto& id : ids)
        {
            PluginProcessor p;
            id = p.identifiant; // trois instances creees et detruites tour a tour : trois identifiants differents
        }
        verifier (autre && meme && ids[0] != 0 && ids[0] != ids[1] && ids[1] != ids[2] && ids[0] != ids[2],
                  "diffusion : seule la table du meneur courant est lue, identifiants uniques");
    }

    // Chef et pupitre : le pupitre joue la basse de la table du chef, suit ses changements, se tait sans lui.
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero; // 0 : aucun meneur
        auto chef = std::make_unique<Banc>();
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("role", 0.0f);
        pupitre.regler ("tonique", 2.0f); // ignoree : la table vient du chef
        chef->bloc();                     // le chef se declare
        chef->plugin->chef().attendre (20000);
        const auto t = chef->plugin->chef().derniere();
        verifier (attendreDiffusion (n0) && partage().meneur.load() == chef->plugin->identifiant, "chef et pupitre : le chef diffuse sa table");
        verifier (partage().instances.load() == 2 && partage().chefs.load() == 1, "registre : 2 instances, 1 chef");

        pupitre.secondes (8.0);
        juce::String d;
        verifier (suitLaTable (pupitre, t, 4.0, 4, true, false, d) && pupitre.plugin->vuChefPresent.load(),
                  "chef et pupitre : le pupitre joue la basse de la table du chef", d + decrire (t));

        // Le chef change de graine : le pupitre prend la nouvelle table a une mesure, sans note pendue.
        const auto avant = partage().diffusion.derniere (partage().meneur.load()).numero;
        chef->regler ("graine", 4321.0f);
        chef->plugin->chef().attendre (20000);
        const auto nouvelle = chef->plugin->chef().derniere();
        verifier (attendreDiffusion (avant), "chef et pupitre : la nouvelle table est diffusee");
        const auto depuis = pupitre.total;
        pupitre.secondes (8.0);
        int premiere = 0;
        while (frontiere (pupitre, premiere * 4.0) < depuis)
            ++premiere;
        verifier (sonnantes (pupitre, frontiere (pupitre, premiere * 4.0) + 1) == attendu (nouvelle, premiere % nouvelle.cases, true, false)
                      && horsCases (pupitre, 4.0) == 0 && incoherences (pupitre) == 0,
                  "chef et pupitre : graine changee, le pupitre suit a la mesure suivante");

        // Le chef s'en va : le pupitre coupe tout et se tait, et le dit.
        chef.reset();
        pupitre.bloc();
        verifier (pupitre.tenues() == 0 && ! pupitre.plugin->vuChefPresent.load() && partage().meneur.load() == 0,
                  "pupitre sans chef : note-off de tout, plus de chef vu");
        const auto n = pupitre.evenements.size();
        pupitre.secondes (4.0);
        verifier (pupitre.evenements.size() == n && pupitre.plugin->tableVue().cases == 0, "pupitre sans chef : silence");
        verifier (partage().chefs.load() == 0, "registre : plus de chef");
    }

    // Deux chefs : les pupitres suivent le premier declare ; s'il part, le second prend le relais.
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto premier = std::make_unique<Banc>();
        Banc second, pupitre;
        second.regler ("graine", 55.0f);
        pupitre.regler ("mode", 1.0f);
        premier->bloc();
        second.bloc();
        premier->plugin->chef().attendre (20000);
        second.plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        const bool suitLePremier = partage().meneur.load() == premier->plugin->identifiant
                                   && memeTable (partage().diffusion.derniere (premier->plugin->identifiant), premier->plugin->chef().derniere());
        const auto avant = partage().diffusion.derniere (premier->plugin->identifiant).numero;
        premier.reset();
        second.bloc(); // le second se declare meneur a son bloc suivant
        const bool relais = attendreDiffusion (avant) && partage().meneur.load() == second.plugin->identifiant
                            && memeTable (partage().diffusion.derniere (second.plugin->identifiant), second.plugin->chef().derniere());
        pupitre.secondes (8.0);
        juce::String d;
        verifier (suitLePremier && relais && suitLaTable (pupitre, second.plugin->chef().derniere(), 4.0, 4, false, true, d),
                  "deux chefs : le pupitre suit le premier, puis le second quand le premier part", d);
    }

    // Glisser-deposer : le cycle du role, accords tenus, un fichier MIDI lisible.
    {
        PluginProcessor p;
        reglagesDAvantY (p);
        p.chef().attendre (20000);
        const auto t = p.chef().derniere();
        const auto fichier = p.ecrireClip (PluginProcessor::roleAccords);
        juce::MidiFile lu;
        juce::FileInputStream flux (fichier);
        const bool ouvert = flux.openedOk() && lu.readFrom (flux) && lu.getNumTracks() == 1;
        int ons = 0;
        double fin = 0.0;
        if (ouvert)
            for (const auto* e : *lu.getTrack (0))
            {
                if (e->message.isNoteOn())
                    ++ons;
                fin = std::max (fin, e->message.getTimeStamp());
            }
        int attendus = 0;
        for (int c = 0; c < t.cases; ++c)
            for (const auto& n : attendu (t, c, false, true))
            {
                const auto prec = c > 0 ? attendu (t, c - 1, false, true) : Ensemble {};
                if (std::find (prec.begin(), prec.end(), n) == prec.end())
                    ++attendus;
            }
        verifier (ouvert && ons == attendus && fin == t.cases * 3840.0, "clip : le cycle du role, accords tenus, 4 mesures",
                  juce::String (ons) + " notes");
        fichier.deleteFile();

        // Le clip de la basse, sur la meme instance (role Accords) : une note par case, la voix grave.
        const auto basse = p.ecrireClip (PluginProcessor::roleBasse);
        juce::MidiFile lb;
        juce::FileInputStream fb (basse);
        bool grave = fb.openedOk() && lb.readFrom (fb) && lb.getNumTracks() == 1;
        int nb = 0;
        if (grave)
            for (const auto* e : *lb.getTrack (0))
                if (e->message.isNoteOn())
                {
                    const auto c = static_cast<int> (e->message.getTimeStamp() / 3840.0);
                    grave = grave && c < t.cases && e->message.getNoteNumber() == t.hauteurs[c][0];
                    ++nb;
                }
        // Basse : notes communes rejouees par defaut (etape WB) : une note par case, meme quand la case reprend l'accord
        // d'avant (etape AD).
        const int attendusBasse = t.cases;
        verifier (grave && nb == attendusBasse, "clip : la basse se tire aussi, voix grave", juce::String (nb) + " notes, " + juce::String (attendusBasse) + " attendues" + (grave ? "" : ", pas la voix grave"));

        // Nommes : role, tonique, mode, chiffrages, en ASCII.
        juce::String chiffres;
        for (int c = 0; c < t.cases; ++c)
            chiffres << "-" << t.chiffrages[c];
        const auto nomA = fichier.getFileNameWithoutExtension(), nomB = basse.getFileNameWithoutExtension();
        bool ascii = true;
        for (auto car : nomA + nomB)
            ascii = ascii && car > 32 && car < 127;
        verifier (ascii && nomA.startsWith ("Compost-Accords-la-eolien-") && nomB.startsWith ("Compost-Basse-la-eolien-")
                      && nomA.fromFirstOccurrenceOf ("eolien", false, false) == nomB.fromFirstOccurrenceOf ("eolien", false, false)
                      && juce::StringArray::fromTokens (nomA, "-", "").size() == 4 + t.cases,
                  "clip : nomme d'apres le role, la tonique, le mode et les accords, en ASCII", nomA + " / " + nomB + chiffres);
        basse.deleteFile();

        compost_plugin::Table u = t;
        u.tonique = 6;
        u.gamme = 24; // fx-mineur-plus, fa# : ecrit fa#
        std::strcpy (u.chiffrages[0], "vii\xc2\xb0");
        std::strcpy (u.chiffrages[1], "V7/V");
        std::strcpy (u.chiffrages[2], "ii\xc3\xb8""7");
        std::strcpy (u.chiffrages[3], "III+");
        const auto nomU = PluginProcessor::nomDuClip (u, 0);
        verifier (nomU == "Compost-Basse-fad-fx-mineur-plus-viidim-V7deV-iihdim7-IIIaug", "clip : nom traduit en ASCII", nomU);
        p.chef().attendre (20000);
    }
}

/** Palier 2, etape 4 : saisie accord par accord, suggestions, emplacements de presets, etat version 3. */
void etape4()
{
    using namespace compost_plugin;
    const auto disque = compost::chargerBase (std::filesystem::path (COMPOST_SAVOIR_DISQUE));
    const auto chiffrages = [] (const Table& t)
    {
        juce::StringArray a;
        for (int c = 0; c < t.cases; ++c)
            a.add (t.chiffrages[c]);
        return a.joinIntoString (" ");
    };

    // Suggestions : celles du moteur pour le cycle des reglages (base du disque, demande ecrite a la main).
    {
        PluginProcessor p;
        juce::String e;
        p.saisirCase (2, "iv", e);
        const auto s = p.suggestions (1);
        compost::Demande d;
        d.profil = "rock-pop-folk";
        d.mode = "eolien";
        d.cases = { "?", "?", "iv", "?" };
        d.surprise = 0.5;
        d.cadence = 1.0; // etape AD : la cadence de la recette (les suggestions ne tirent pas de reprise)
        const auto ref = compost::suggestions (disque, d, 1);
        bool pareil = s && ref && s.accords.size() == ref.accords.size() && ! s.accords.empty();
        for (size_t i = 0; pareil && i < s.accords.size(); ++i)
            pareil = s.accords[i].chiffrage == ref.accords[i].chiffrage && std::abs (s.accords[i].probabilite - ref.accords[i].probabilite) < 1e-12;
        verifier (pareil, "suggestions : celles du moteur pour le cycle du chef", juce::String (s.erreur));
        bool sansIv = true;
        for (const auto& a : s.accords)
            sansIv = sansIv && a.chiffrage != "iv";
        verifier (sansIv, "suggestions : pas l'accord de la case imposee voisine");
        verifier (! p.suggestions (4) && ! p.suggestions (-1), "suggestions : case hors du cycle refusee");
        p.apvts.getParameter ("mode")->setValueNotifyingHost (1.0f);
        verifier (! p.suggestions (1), "suggestions : refusees sur un pupitre");
    }

    // Saisie : une case imposee est jouee, les autres sont tirees par la graine ; une case liberee rend la table d'avant.
    // Un accord par case (etape AD : avec les reprises du style, une progression tenue peut couvrir toute la fenetre de
    // Nouvelle autour du rang sur un cycle si court).
    {
        Banc b;
        b.regler ("rythme_harmonique", 1.0f);
        b.plugin->chef().attendre (20000);
        const auto libre = b.plugin->chef().derniere();
        juce::String e;
        const bool refuse = ! b.plugin->saisirCase (1, "xyz", e) && e.isNotEmpty() && ! b.plugin->saisirCase (9, "I", e);
        const auto premieres = b.plugin->suggestions (1);
        verifier (premieres && ! premieres.accords.empty(), "saisie : suggestions de la case 1", juce::String (premieres.erreur));
        if (premieres.accords.empty())
            return;
        const auto meilleure = premieres.accords.front().chiffrage;
        const bool pose = b.plugin->saisirCase (1, juce::String::fromUTF8 (meilleure.c_str()), e);
        b.plugin->chef().attendre (20000);
        const auto imposee = b.plugin->chef().derniere();
        verifier (refuse && pose && std::string (imposee.chiffrages[1]) == meilleure && imposee.numero > libre.numero,
                  "saisie : chiffrage illisible refuse, la suggestion en tete se pose a sa case", chiffrages (imposee));

        bool tenue = true, varie = false;
        juce::String vues = chiffrages (imposee);
        for (int g : { 1, 2, 3, 4, 5, 6 })
        {
            b.regler ("graine", static_cast<float> (g));
            b.plugin->chef().attendre (20000);
            const auto t = b.plugin->chef().derniere();
            tenue = tenue && std::string (t.chiffrages[1]) == meilleure;
            varie = varie || chiffrages (t) != chiffrages (imposee);
            vues << " / " << chiffrages (t);
        }
        verifier (tenue && varie, "saisie : la case imposee reste, les cases libres suivent la graine", vues);

        b.regler ("graine", 0.0f);
        b.plugin->saisirCase (1, "", e);
        b.plugin->chef().attendre (20000);
        verifier (memeTable (b.plugin->chef().derniere(), libre), "saisie : case liberee, meme table qu'avant");
        verifier (! b.plugin->casesSaisies()[1][0], "saisie : la case est libre");
    }

    // Emplacements : ranges, rappeles, sauves dans l'etat.
    {
        PluginProcessor p;
        const auto regler = [&p] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        const auto valeur = [&p] (const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
        juce::String e;
        p.synchroniserEmplacement();
        const bool premier = p.emplacementCourant() == 0;
        regler ("graine", 123.0f);
        p.synchroniserEmplacement();
        regler ("emplacement", 2.0f);
        p.synchroniserEmplacement();
        const bool copie = p.emplacementCourant() == 1 && valeur ("graine") == 123.0f; // emplacement neuf : copie
        regler ("graine", 7.0f);
        regler ("tonique", 0.0f);
        regler ("surprise", 0.27f);
        p.saisirCase (0, "i", e);
        p.synchroniserEmplacement();
        regler ("emplacement", 1.0f);
        p.synchroniserEmplacement();
        const bool retour = valeur ("graine") == 123.0f && valeur ("tonique") == 9.0f && std::abs (valeur ("surprise") - 0.5f) < 1e-6f
                            && ! p.casesSaisies()[0][0];
        regler ("emplacement", 2.0f);
        p.synchroniserEmplacement();
        const bool aller = valeur ("graine") == 7.0f && valeur ("tonique") == 0.0f && std::abs (valeur ("surprise") - 0.27f) < 1e-6f
                           && std::string (p.casesSaisies()[0].data()) == "i";
        verifier (premier && copie && retour && aller, "emplacements : reglages et cases ranges par emplacement, rappeles par le parametre");

        // Le chef compose avec les reglages rappeles.
        p.chef().attendre (20000);
        Reglages r;
        p.reglagesDuChef (r);
        Table t;
        std::string err;
        composerTable (compost_plugin::baseEmbarquee(), r, t, err);
        verifier (r.graine == 7 && r.tonique == 0 && memeTable (p.chef().derniere(), t), "emplacements : le chef compose l'emplacement rappele");

        // Etat : emplacements et cases sauves, relus dans une autre instance.
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto valeurQ = [&q] (const char* id) { return q.apvts.getRawParameterValue (id)->load(); };
        q.synchroniserEmplacement();
        const bool relu = q.emplacementCourant() == 1 && valeurQ ("graine") == 7.0f && std::string (q.casesSaisies()[0].data()) == "i";
        q.apvts.getParameter ("emplacement")->setValueNotifyingHost (0.0f);
        q.synchroniserEmplacement();
        verifier (relu && valeurQ ("graine") == 123.0f && valeurQ ("tonique") == 9.0f && ! q.casesSaisies()[0][0],
                  "etat : emplacements et cases relus");
        juce::MemoryBlock bloc2;
        q.getStateInformation (bloc2);
        const auto xml = juce::AudioProcessor::getXmlFromBinary (bloc2.getData(), static_cast<int> (bloc2.getSize()));
        verifier (xml != nullptr && xml->getNumChildElements() > 0 && xml->getChildByName ("EMPLACEMENTS") != nullptr
                      && xml->getChildByName ("CASES") != nullptr,
                  "etat : un seul enfant EMPLACEMENTS et CASES apres relecture");
        int n = 0;
        for (auto* enfant : xml->getChildIterator())
            n += enfant->hasTagName ("EMPLACEMENTS") || enfant->hasTagName ("CASES") ? 1 : 0;
        verifier (n == 2, "etat : pas de doublon apres relecture");

        // Etat sauve pendant qu'un emplacement etait remis (parametres a moitie changes) : l'emplacement fait foi.
        if (auto melange = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize())))
        {
            for (auto* enfant : melange->getChildIterator())
                if (enfant->getStringAttribute ("id") == "graine")
                    enfant->setAttribute ("value", 999.0);
            if (auto* cs = melange->getChildByName ("CASES"))
                cs->setAttribute ("c3", "I\nV"); // caractere de controle : case libre, rien ne casse
            juce::MemoryBlock b3;
            juce::AudioProcessor::copyXmlToBinary (*melange, b3);
            PluginProcessor m;
            m.setStateInformation (b3.getData(), static_cast<int> (b3.getSize()));
            const bool avantRappel = m.apvts.getRawParameterValue ("graine")->load() == 999.0f && ! m.casesSaisies()[3][0];
            m.synchroniserEmplacement();
            verifier (avantRappel && m.apvts.getRawParameterValue ("graine")->load() == 7.0f && m.emplacementCourant() == 1,
                      "etat : apres chargement, l'emplacement courant fait foi ; caractere de controle ignore");
        }
    }

    // Etat version 2 (avant l'etape 4) : cases libres, emplacements vides, l'emplacement courant prend les reglages.
    {
        juce::XmlElement vieux ("ETAT");
        vieux.setAttribute ("version_etat", 2);
        auto* g = vieux.createNewChildElement ("PARAM");
        g->setAttribute ("id", "graine");
        g->setAttribute ("value", 55.0);
        juce::MemoryBlock b;
        juce::AudioProcessor::copyXmlToBinary (vieux, b);
        PluginProcessor q;
        q.setStateInformation (b.getData(), static_cast<int> (b.getSize()));
        const bool avant = q.emplacementCourant() == -1;
        q.synchroniserEmplacement();
        q.apvts.getParameter ("emplacement")->setValueNotifyingHost (q.apvts.getParameter ("emplacement")->convertTo0to1 (3.0f));
        q.synchroniserEmplacement();
        verifier (avant && q.emplacementCourant() == 2 && q.apvts.getRawParameterValue ("graine")->load() == 55.0f
                      && ! q.casesSaisies()[0][0] && q.apvts.getRawParameterValue ("emplacement")->load() == 3.0f,
                  "etat : version 2 relue, emplacements vides");
    }

    // Etat hostile : valeurs hors bornes ou non finies, chiffrage trop long, courant hors bornes. Rien ne plante.
    {
        juce::XmlElement x ("ETAT");
        x.setAttribute ("version_etat", 3);
        auto* c = x.createNewChildElement ("CASES");
        c->setAttribute ("c0", juce::String::repeatedString ("V", 200));
        auto* tous = x.createNewChildElement ("EMPLACEMENTS");
        tous->setAttribute ("courant", 42);
        auto* e = tous->createNewChildElement ("EMPLACEMENT");
        e->setAttribute ("rempli", true);
        e->setAttribute ("graine", "nan");
        e->setAttribute ("accords", 1.0e9);
        e->setAttribute ("c0", juce::String::repeatedString ("V", 200));
        juce::MemoryBlock b;
        juce::AudioProcessor::copyXmlToBinary (x, b);
        PluginProcessor q;
        q.setStateInformation (b.getData(), static_cast<int> (b.getSize()));
        q.synchroniserEmplacement(); // emplacement 1 rempli par l'etat : rappele
        const auto a = q.apvts.getRawParameterValue ("accords")->load();
        const auto gr = q.apvts.getRawParameterValue ("graine")->load();
        verifier (q.emplacementCourant() == 0 && a == 8.0f && gr >= 0.0f && gr <= 9999.0f && std::strlen (q.casesSaisies()[0].data()) == 31,
                  "etat hostile : borne, rien ne plante", juce::String (a) + " " + juce::String (gr));
        q.chef().attendre (20000); // le chiffrage illisible ne compose pas, la table d'avant reste
        verifier (! q.chef().erreur().empty(), "etat hostile : chiffrage illisible signale par le chef");
    }

}

/** Strumming (0.0.7, retour d'ecoute 8 ; paliers/CADRAGE-CATALOGUE.md, section 5) : duree d'un accord et motif. */
void strumming()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();

    // Les motifs proposes : tous dans la base, et toute la base proposee ; le premier est le plaque.
    {
        bool tous = static_cast<int> (base.motifs.size()) == nbMotifs && std::string (motifsDuPlugin[0]) == "motif-plaque";
        for (int i = 0; i < nbMotifs; ++i)
            tous = tous && base.motif (motifsDuPlugin[i]) != nullptr;
        const auto noms = PluginProcessor::nomsDesMotifs();
        for (const auto& n : noms)
            tous = tous && n.isNotEmpty() && ! n.containsChar (':');
        verifier (tous && noms.size() == nbMotifs, "strumming : les motifs de la base, tous proposes, noms courts",
                  noms.joinIntoString (", "));
    }

    // Menu Motif (etape E) : chaque motif une fois, sous des intitules de groupe de la base, aucun intitule vide ni sans
    // motif, et dans chaque groupe du plus simple au plus dense ; le plaque en tete.
    {
        const auto menu = ordreDesMotifs (base);
        std::vector<int> vus (static_cast<size_t> (nbMotifs), 0);
        int intitules = 0, sansMotif = 0, videsOuAutres = 0;
        bool ordonne = true;
        double avant = -1.0;
        for (size_t e = 0; e < menu.size(); ++e)
        {
            if (menu[e].rang < 0)
            {
                ++intitules;
                videsOuAutres += menu[e].intitule.empty() || menu[e].intitule == "Autres" ? 1 : 0;
                sansMotif += e + 1 == menu.size() || menu[e + 1].rang < 0 ? 1 : 0;
                avant = -1.0;
                continue;
            }
            if (menu[e].rang < nbMotifs)
                ++vus[static_cast<size_t> (menu[e].rang)];
            const double d = compost::attaquesParMesure (*base.motif (motifsDuPlugin[menu[e].rang]));
            ordonne = ordonne && d >= avant;
            avant = d;
        }
        const bool uneFois = std::all_of (vus.begin(), vus.end(), [] (int n) { return n == 1; });
        verifier (uneFois && intitules >= 6 && sansMotif == 0 && videsOuAutres == 0 && ! menu.empty() && menu[0].rang < 0
                      && menu.size() > 1 && menu[1].rang == 0,
                  "strumming : menu Motif, chaque motif une fois sous un groupe de la base, aucun intitule vide, plaque en tete");
        verifier (ordonne, "strumming : menu Motif, du plus simple au plus dense dans chaque groupe");
        verifier (nbMotifs >= 39 && std::string (motifsDuPlugin[25]) == "motif-alberti" && std::string (motifsDuPlugin[26]) == "motif-folk",
                  "strumming : nouveaux motifs ajoutes en fin de liste (rangs d'avant inchanges)");
    }

    // Un etat 0.0.5 ou 0.0.6 (version 3) : "Deux par mesure" devient 1/2 mesure, "Un par mesure" 1 mesure, motif plaque, et la
    // table composee est la meme qu'avant (le Set sonne pareil). Les emplacements aussi.
    for (const double ancien : { 0.0, 1.0 })
    {
        juce::XmlElement vieux ("ETAT");
        vieux.setAttribute ("version_etat", 3);
        auto* r = vieux.createNewChildElement ("PARAM");
        r->setAttribute ("id", "rythme");
        r->setAttribute ("value", ancien);
        auto* tous = vieux.createNewChildElement ("EMPLACEMENTS");
        tous->setAttribute ("courant", 0);
        auto* e = tous->createNewChildElement ("EMPLACEMENT");
        e->setAttribute ("rempli", true);
        e->setAttribute ("rythme", ancien);
        e->setAttribute ("graine", 12.0);
        auto* e2 = tous->createNewChildElement ("EMPLACEMENT");
        e2->setAttribute ("rempli", true);
        e2->setAttribute ("rythme", 1.0 - ancien);
        juce::MemoryBlock b;
        juce::AudioProcessor::copyXmlToBinary (vieux, b);
        PluginProcessor q;
        q.setStateInformation (b.getData(), static_cast<int> (b.getSize()));
        q.synchroniserEmplacement();
        const float attendu = ancien > 0.5 ? 0.0f : 1.0f; // etat 10 (etape AA) : 1/2 mesure au rang 0
        const bool lu = q.apvts.getRawParameterValue ("duree_accord")->load() == attendu && q.apvts.getRawParameterValue ("motif")->load() == 0.0f;
        Reglages reg;
        q.reglagesDuChef (reg);
        q.chef().attendre (20000);
        const auto t = q.chef().derniere();
        Reglages avant;
        avant.graine = 12;
        avant.accordsParMesure = ancien > 0.5 ? 2 : 1;
        Table attendue;
        std::string err;
        composerTable (base, avant, attendue, err);
        const bool meme = t.cases == attendue.cases && t.accordsParMesure == attendue.accordsParMesure && t.mesuresParAccord == 1
                          && std::memcmp (t.hauteurs, attendue.hauteurs, sizeof (t.hauteurs)) == 0 && t.motif == 0;
        // L'autre emplacement garde sa propre conversion.
        q.apvts.getParameter ("emplacement")->setValueNotifyingHost (q.apvts.getParameter ("emplacement")->convertTo0to1 (2.0f));
        q.synchroniserEmplacement();
        const bool autre = q.apvts.getRawParameterValue ("duree_accord")->load() == (ancien > 0.5 ? 1.0f : 0.0f);
        verifier (lu && meme && autre, ancien > 0.5 ? "etat version 3 : Deux par mesure -> 1/2 mesure, motif plaque, meme table"
                                                    : "etat version 3 : Un par mesure -> 1 mesure, motif plaque, meme table");
    }

    // La lecture joue ce que dit compost::rythmer (le clip) : pour des motifs et des durees, sortie "les quatre voix",
    // memes notes aux memes dates (a un echantillon pres), notes communes tenues puis rejouees.
    {
        struct Cas { const char* motif; int duree; int communes; int numerateur; };
        const std::vector<Cas> cas {
            { "motif-plaque", 1, 0, 4 }, { "motif-plaque", 2, 1, 4 }, { "motif-plaque", 0, 0, 4 },
            { "motif-blanches", 1, 0, 4 }, { "motif-skank-reggae", 1, 0, 4 }, { "motif-gallop", 2, 0, 4 },
            { "motif-arpege-montant", 0, 1, 4 }, { "motif-clave-son-3-2", 2, 0, 4 }, { "motif-ghost", 1, 1, 4 },
            { "motif-shuffle", 1, 0, 4 }, { "motif-valse", 1, 0, 3 }, { "motif-bossa", 0, 0, 4 }, { "motif-funk", 1, 0, 4 },
        };
        int justes = 0;
        juce::String detail;
        for (const auto& c : cas)
        {
            int rang = 0;
            while (rang < nbMotifs && std::string (motifsDuPlugin[rang]) != c.motif)
                ++rang;
            Banc b;
            b.tete.numerateur = c.numerateur;
            b.regler ("sortie", 1.0f);
            b.regler ("motif", static_cast<float> (rang));
            b.regler ("duree_accord", static_cast<float> (c.duree == 0 ? 2 : (c.duree == 2 ? 0 : c.duree)) /* rangs d'avant l'etat 10 */);
            b.regler ("communes", static_cast<float> (c.communes));
            b.regler ("accords", 3.0f);
            b.regler ("rythme_harmonique", 1.0f); // un accord par case : un accord repris est tenu a la lecture (voir NOTES, etape AD)
            b.plugin->chef().attendre (20000);
            const auto t = b.plugin->chef().derniere();
            const double mesure = c.numerateur;
            const double cycle = t.cases * noiresParCase (t, mesure);
            const double sParNoire = 60.0 / b.tete.bpm;
            b.secondes (2.0 * cycle * sParNoire + 0.05);
            const auto fin = static_cast<juce::int64> (2.0 * cycle * sParNoire * b.frequence);
            std::vector<std::tuple<juce::int64, int, int, bool>> attendus, joues;
            for (int role : { 0, 1 })
                for (const auto& n : notesDuRole (t, role == 0 ? 1u : 0b1110u, c.communes == 0, mesure, 2))
                {
                    const auto ech = [&] (double noires) { return static_cast<juce::int64> (std::ceil (noires * sParNoire * b.frequence - 1.0e-6)); };
                    if (ech (n.debut) < fin - 2)
                        attendus.push_back ({ ech (n.debut), role + 1, n.hauteur, true });
                    if (ech (n.fin) < fin - 2)
                        attendus.push_back ({ ech (n.fin), role + 1, n.hauteur, false });
                }
            for (const auto& e : b.evenements)
                if (e.echantillon < fin - 2)
                    joues.push_back ({ e.echantillon, e.canal, e.hauteur, e.on });
            const auto cle = [] (const auto& a, const auto& z)
            {
                return std::make_tuple (std::get<1> (a), std::get<2> (a), std::get<0> (a), std::get<3> (a))
                       < std::make_tuple (std::get<1> (z), std::get<2> (z), std::get<0> (z), std::get<3> (z));
            };
            std::sort (attendus.begin(), attendus.end(), cle);
            std::sort (joues.begin(), joues.end(), cle);
            bool ok = attendus.size() == joues.size() && ! attendus.empty();
            for (size_t i = 0; ok && i < attendus.size(); ++i)
                ok = std::get<1> (attendus[i]) == std::get<1> (joues[i]) && std::get<2> (attendus[i]) == std::get<2> (joues[i])
                     && std::get<3> (attendus[i]) == std::get<3> (joues[i])
                     && std::abs (std::get<0> (attendus[i]) - std::get<0> (joues[i])) <= 1;
            b.tete.lecture = false;
            b.bloc();
            ok = ok && b.tenues() == 0;
            justes += ok ? 1 : 0;
            if (! ok)
                detail << c.motif << "/" << c.duree << "/" << c.communes << " (" << static_cast<int> (attendus.size()) << " attendus, "
                       << static_cast<int> (joues.size()) << " joues) ; ";
        }
        verifier (justes == static_cast<int> (cas.size()), "strumming : la lecture joue le clip (13 motifs et durees), rien ne pend a l'arret", detail);
    }

    // Duree d'un accord : 2 mesures, 1 mesure, 1/2 mesure.
    {
        Reglages r;
        Table t;
        std::string err;
        bool ok = true;
        for (const auto& [apm, mpa, noires] : { std::tuple { 1, 2, 8.0 }, std::tuple { 1, 1, 4.0 }, std::tuple { 2, 1, 2.0 } })
        {
            r.accordsParMesure = apm;
            r.mesuresParAccord = mpa;
            ok = ok && composerTable (base, r, t, err) && std::abs (noiresParCase (t, 4.0) - noires) < 1.0e-12;
        }
        r.accordsParMesure = 2;
        r.mesuresParAccord = 2;
        ok = ok && ! composerTable (base, r, t, err);
        verifier (ok, "strumming : duree d'un accord, 8, 4 ou 2 noires ; demi-mesure et deux mesures ensemble refusees");
    }

    // Memes notes aux memes echantillons quelle que soit la taille de bloc, avec un motif dense ; aucune allocation.
    {
        Banc petit (32), grand (512), irregulier (441);
        long allocations = 0;
        for (auto* b : { &petit, &grand, &irregulier })
        {
            b->regler ("sortie", 1.0f);
            b->regler ("motif", 12.0f); // funk
            b->regler ("duree_accord", 0.0f) /* 1/2 mesure (etat 10) */;
            b->plugin->chef().attendre (20000);
            b->secondes (0.1);
            const long avant = sonde::compte.load();
            b->secondes (6.0);
            allocations += sonde::compte.load() - avant;
        }
        // Chaque banc finit sur sa taille de bloc : on compare jusqu'a la fin commune.
        const auto finCommune = std::min ({ petit.total, grand.total, irregulier.total });
        for (auto* b : { &petit, &grand, &irregulier })
            b->evenements.erase (std::remove_if (b->evenements.begin(), b->evenements.end(),
                                                 [finCommune] (const Evenement& e) { return e.echantillon >= finCommune; }),
                                 b->evenements.end());
        juce::String ecart;
        for (const auto* autre : { &petit, &irregulier })
            for (size_t i = 0; ecart.isEmpty() && i < std::min (autre->evenements.size(), grand.evenements.size()); ++i)
                if (! (autre->evenements[i] == grand.evenements[i]))
                {
                    const auto& x = autre->evenements[i];
                    const auto& y = grand.evenements[i];
                    ecart << "bloc " << autre->tailleBloc << ", evenement " << static_cast<int> (i) << " : " << x.echantillon << "/" << x.canal
                          << "/" << x.hauteur << "/" << (x.on ? "on" : "off") << " contre " << y.echantillon << "/" << y.canal << "/"
                          << y.hauteur << "/" << (y.on ? "on" : "off");
                }
        verifier (grand.evenements.size() > 100 && petit.evenements == grand.evenements && irregulier.evenements == grand.evenements,
                  "strumming : memes notes aux memes echantillons, blocs de 32, 441 et 512",
                  juce::String (static_cast<int> (grand.evenements.size())) + " evenements " + juce::String (static_cast<int> (petit.evenements.size()))
                      + " " + juce::String (static_cast<int> (irregulier.evenements.size())) + " ; " + ecart);
       #if COMPOST_SONDE
        verifier (allocations == 0, "strumming : aucune allocation dans processBlock", juce::String (allocations));
       #endif
    }

    // Motif change en lecture : le nouveau jeu entre a la mesure suivante, rien ne pend ni ne se double.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        b.secondes (2.3);
        b.regler ("motif", 7.0f); // skank ska
        b.plugin->chef().attendre (20000);
        b.secondes (3.0);
        b.regler ("duree_accord", 2.0f) /* 2 mesures (etat 10) */;
        b.plugin->chef().attendre (20000);
        b.secondes (3.0);
        const auto t = b.plugin->chef().derniere();
        b.tete.lecture = false;
        b.bloc();
        verifier (t.motif == 7 && t.mesuresParAccord == 2 && b.tenues() == 0 && incoherences (b) == 0,
                  "strumming : motif et duree changes en lecture, rien ne pend ni ne se double");
    }

    // Le motif et la duree sont ranges dans les emplacements.
    {
        PluginProcessor p;
        p.synchroniserEmplacement();
        auto* m = p.apvts.getParameter ("motif");
        m->setValueNotifyingHost (m->convertTo0to1 (10.0f));
        p.synchroniserEmplacement();
        auto* e = p.apvts.getParameter ("emplacement");
        e->setValueNotifyingHost (e->convertTo0to1 (2.0f));
        p.synchroniserEmplacement();
        m->setValueNotifyingHost (m->convertTo0to1 (3.0f));
        p.synchroniserEmplacement();
        e->setValueNotifyingHost (e->convertTo0to1 (1.0f));
        p.synchroniserEmplacement();
        verifier (p.apvts.getRawParameterValue ("motif")->load() == 10.0f, "strumming : le motif est range dans l'emplacement");
    }
}
} // namespace

/** Interface (palier 2, etape 5) : selecteur d'accords (accords du mode, emprunts), editeur ouvert et ferme. */
void etape5()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();

    Reglages r; // eolien, triades
    const auto mode = accordsDuModeDe (base, r);
    juce::StringArray m;
    for (const auto& a : mode)
        m.add (juce::String::fromUTF8 (a.c_str()));
    verifier (mode.size() == 7 && mode.front() == "i", "selecteur : les sept triades d'eolien, la tonique en tete", m.joinIntoString (" "));

    // Emprunts : lisibles dans le mode, hors du mode, sans doublon, bornes ; pour toutes les gammes, triades et quatre sons.
    bool lisibles = true, horsMode = true, sansDoublon = true, bornes = true, tousVides = true;
    juce::String detail;
    for (int g = 0; g < nbModes; ++g)
        for (const int sons : { 3, 4 })
        {
            Reglages q;
            q.gamme = g;
            q.sons = sons;
            const auto duMode = accordsDuModeDe (base, q);
            const auto e = empruntsDe (base, q);
            bornes = bornes && static_cast<int> (e.size()) <= empruntsMax;
            tousVides = tousVides && e.empty();
            for (size_t i = 0; i < e.size(); ++i)
            {
                std::string err;
                if (! chiffrageLisible (base, q, e[i].chiffrage, err))
                {
                    lisibles = false;
                    detail = juce::String (modesDuPlugin[g]) + " " + juce::String::fromUTF8 (e[i].chiffrage.c_str());
                }
                horsMode = horsMode && std::find (duMode.begin(), duMode.end(), e[i].chiffrage) == duMode.end();
                for (size_t j = 0; j < i; ++j)
                    sansDoublon = sansDoublon && e[j].chiffrage != e[i].chiffrage;
            }
        }
    verifier (lisibles && horsMode && sansDoublon && bornes && ! tousVides,
              "selecteur : emprunts lisibles, hors du mode, sans doublon, 16 au plus (toutes gammes)", detail);

    // En majeur, les emprunts usuels du mineur et les dominantes secondaires sont la ; imposes, ils se composent (ionien
    // en triades, eolien et dorien en quatre sons).
    Reglages majeur;
    majeur.gamme = 0; // ionien
    juce::StringArray noms;
    bool iv = false, secondaire = false;
    for (const auto& x : empruntsDe (base, majeur))
    {
        noms.add (juce::String::fromUTF8 (x.chiffrage.c_str()));
        iv = iv || x.chiffrage == "iv";
        secondaire = secondaire || x.origine == "dominante secondaire";
    }
    verifier (iv && secondaire, "selecteur : ionien, iv emprunte et dominantes secondaires", noms.joinIntoString (" "));
    int composes = 0, essais = 0;
    juce::String rates;
    for (const auto& [gamme, sons] : { std::pair { 0, 3 }, std::pair { 5, 4 }, std::pair { 1, 4 } })
    {
        Reglages q;
        q.gamme = gamme;
        q.sons = sons;
        for (const auto& x : empruntsDe (base, q))
        {
            Reglages avec = q;
            saisir (avec.cases[1], x.chiffrage);
            Table t;
            std::string err;
            ++essais;
            if (composerTable (base, avec, t, err) && std::string (t.chiffrages[1]) == x.chiffrage && t.accords == q.accords)
                ++composes;
            else
                rates << " " << modesDuPlugin[gamme] << ":" << juce::String::fromUTF8 (x.chiffrage.c_str());
        }
    }
    verifier (composes == essais, "selecteur : chaque emprunt impose a la case 2 se compose (3 gammes)",
              juce::String (composes) + "/" + juce::String (essais) + rates);

    // Les suggestions du moteur s'ecrivent comme les accords du mode du selecteur (sinon tout serait grise).
    {
        bool memeEcriture = true;
        juce::String hors;
        for (const auto& [gamme, sons] : { std::pair { 5, 3 }, std::pair { 0, 4 }, std::pair { 24, 4 } })
        {
            Reglages q;
            q.gamme = gamme;
            q.sons = sons;
            const auto duMode = accordsDuModeDe (base, q);
            const auto sug = suggestionsDe (base, q, 1);
            memeEcriture = memeEcriture && sug && ! sug.accords.empty();
            for (const auto& a : sug.accords)
                if (std::find (duMode.begin(), duMode.end(), a.chiffrage) == duMode.end())
                {
                    memeEcriture = false;
                    hors << " " << juce::String::fromUTF8 (a.chiffrage.c_str());
                }
        }
        verifier (memeEcriture, "selecteur : suggestions ecrites comme les accords du mode", hors);
    }
    {
        Reglages q; // eolien, quatre sons : pour l'oeil
        q.sons = 4;
        juce::StringArray n;
        for (const auto& x : empruntsDe (base, q))
            n.add (juce::String::fromUTF8 (x.chiffrage.c_str()));
        verifier (! n.isEmpty(), "selecteur : eolien quatre sons, emprunts", n.joinIntoString (" "));
    }

    // Editeur : s'ouvre, le selecteur recoit les suggestions hors du fil de message, se ferme ; detruit en plein calcul.
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        verifier (editeur != nullptr && ed->getWidth() >= PluginEditor::largeurMin, "interface : editeur cree a sa taille");
        if (editeur != nullptr)
        {
            editeur->ouvrirSelecteur (1);
            const auto fin = juce::Time::getMillisecondCounter() + 20000;
            while (! editeur->selecteurOuvert().relever() && juce::Time::getMillisecondCounter() < fin)
                juce::Thread::sleep (10);
            verifier (editeur->selecteurOuvert().suggestionsRecues() && editeur->selecteurOuvert().isVisible(),
                      "interface : selecteur ouvert, suggestions recues hors du fil de message");

            // Captures pour la revue (COMPOST_CAPTURE = dossier) : le cycle avec une case jouee, puis le selecteur.
            if (const auto dossier = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {}); dossier.isNotEmpty())
            {
                const auto ecrire = [&] (const char* nom)
                {
                    const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
                    juce::File f = juce::File (dossier).getChildFile (nom);
                    f.deleteFile();
                    juce::FileOutputStream out (f);
                    juce::PNGImageFormat().writeImageToStream (img, out);
                };
                ecrire ("compost-selecteur.png");
                editeur->selecteurOuvert().fermer();
                p.vuCase = 1;
                juce::String e;
                p.saisirCase (2, "iv", e);
                p.chef().attendre (20000);
                ecrire ("compost-interface.png");
                p.saisirCase (2, "", e);
                p.vuCase = -1;

                // Le pire cas a la taille minimale : fx-mineur-plus en quatre sons, 8 accords, deux par mesure.
                const auto regler = [&p] (const char* id, float v)
                {
                    auto* q = p.apvts.getParameter (id);
                    q->setValueNotifyingHost (q->convertTo0to1 (v));
                };
                regler ("gamme", static_cast<float> (nbModes - 1));
                regler ("sons", 1.0f);
                regler ("accords", 8.0f);
                regler ("duree_accord", 0.0f) /* 1/2 mesure (etat 10) */;
                p.chef().attendre (20000);
                ed->setSize (PluginEditor::largeurMin, PluginEditor::hauteurMin);
                editeur->ouvrirSelecteur (3);
                const auto fin2 = juce::Time::getMillisecondCounter() + 20000;
                while (! editeur->selecteurOuvert().relever() && juce::Time::getMillisecondCounter() < fin2)
                    juce::Thread::sleep (10);
                ecrire ("compost-selecteur-min.png");
                editeur->selecteurOuvert().fermer();
                ecrire ("compost-interface-min.png");
            }
            editeur->ouvrirSelecteur (2); // calcul en cours au moment de detruire l'editeur
        }
        p.editorBeingDeleted (ed.get());
        ed.reset();
        verifier (true, "interface : editeur detruit pendant un calcul de suggestions, sans plantage");
    }
}

/** Retours d'ecoute de Fx sur le 0.1 (2026-12-02), etape A : ordre des gammes, chiffrage moderne, notes communes
    rejouees, liberer une case en recliquant. */
void retoursA()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();

    // Ordre du menu des gammes : chaque mode une fois, les modes d'eglise du plus clair au plus sombre en tete.
    {
        std::vector<int> vus (static_cast<size_t> (nbModes), 0);
        std::vector<std::string> ordre;
        int intitules = 0, inconnus = 0;
        for (int e = 0; e < nbEntreesModes; ++e)
        {
            if (ordreDesModes[e].intitule != nullptr)
            {
                ++intitules;
                continue;
            }
            const int r = rangDuMode (ordreDesModes[e].mode);
            if (r < 0)
                ++inconnus;
            else
                ++vus[static_cast<size_t> (r)];
            ordre.push_back (ordreDesModes[e].mode);
        }
        const bool uneFois = std::all_of (vus.begin(), vus.end(), [] (int n) { return n == 1; });
        // Etape R (retour 3) : "Modes diatoniques", du plus sombre au plus lumineux.
        const std::vector<std::string> diatoniques { "locrien", "phrygien", "eolien", "dorien", "mixolydien", "ionien", "lydien" };
        verifier (uneFois && inconnus == 0 && ordreDesModes[0].intitule != nullptr && intitules >= 4
                      && juce::String::fromUTF8 (ordreDesModes[0].intitule) == "Modes diatoniques",
                  "gammes : chaque mode de la base une fois dans le menu, sous des intitules, \"Modes diatoniques\" en tete");
        verifier (ordre.size() >= 8 && std::equal (diatoniques.begin(), diatoniques.end(), ordre.begin()) && ordre[7] == "fx-mineur-plus",
                  "gammes : Locrien, Phrygien, Eolien, Dorien, Mixolydien, Ionien, Lydien, puis fx-mineur-plus");
        // Chaque famille du plus sombre au plus lumineux : ecart au majeur (somme des alterations des degres) croissant,
        // a egalite la tierce mineure d'abord (PALIER-4.md, section 5).
        {
            bool trie = true;
            juce::String detail;
            int ecartAvant = -100, tierceAvant = -1;
            for (int e = 0; e < nbEntreesModes; ++e)
            {
                if (ordreDesModes[e].intitule != nullptr)
                {
                    ecartAvant = -100;
                    tierceAvant = -1;
                    continue;
                }
                const auto* mode = base.mode (ordreDesModes[e].mode);
                if (mode == nullptr)
                {
                    trie = false;
                    continue;
                }
                int ecart = 0, tierce = 0; // tierce : 0 mineure, 1 majeure ou absente
                tierce = 1;
                for (const auto& d : mode->degres)
                {
                    ecart += d.alteration;
                    if (d.nominal == 3 && d.alteration < 0)
                        tierce = 0;
                }
                detail << juce::String (ordreDesModes[e].mode) << " " << ecart << ", ";
                if (ecart < ecartAvant || (ecart == ecartAvant && tierce < tierceAvant))
                    trie = false;
                ecartAvant = ecart;
                tierceAvant = tierce;
            }
            verifier (trie, "gammes : chaque famille du plus sombre au plus lumineux (ecart au majeur, puis tierce)", detail);
        }
        verifier (PluginProcessor::nomsDesModes().size() == nbModes && std::string (modesDuPlugin[5]) == "eolien",
                  "gammes : valeurs du parametre inchangees (ordre de la base, eolien = 5)");
    }

    // Reglages neufs : identifiants nouveaux, defauts, propres a l'instance (pas ranges dans les emplacements).
    {
        PluginProcessor p;
        auto* ch = p.apvts.getParameter ("chiffrage");
        auto* co = p.apvts.getParameter ("communes");
        bool horsEmplacement = true;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            horsEmplacement = horsEmplacement && std::string (PluginProcessor::idsEmplacement[k]) != "chiffrage"
                              && std::string (PluginProcessor::idsEmplacement[k]) != "communes";
        verifier (ch != nullptr && co != nullptr && ch->getDefaultValue() == 0.0f && co->getDefaultValue() == 0.0f && horsEmplacement,
                  "reglages : chiffrage (Classique) et communes (Tenues) par defaut, hors emplacements");
    }

    // Chiffrage moderne : rapporte a la gamme majeure de la tonique ; aller-retour vers le classique.
    {
        const int eolien = rangDuMode ("eolien"), ionien = rangDuMode ("ionien");
        juce::String d;
        const auto aff = [&] (int g, const char* c) { return chiffrageAffiche (base, g, c, true); };
        verifier (aff (eolien, "VI") == "bVI" && aff (eolien, "VII") == "bVII" && aff (eolien, "III") == "bIII" && aff (eolien, "i") == "i"
                      && aff (ionien, "V7") == "V7" && chiffrageAffiche (base, eolien, "VI", false) == "VI",
                  "chiffrage moderne : VI, VII, III d'eolien = bVI, bVII, bIII ; classique inchange",
                  juce::String (aff (eolien, "VI")) + " " + aff (eolien, "VII") + " " + aff (ionien, "V7"));
        bool allerRetour = true;
        for (int g = 0; g < nbModes && allerRetour; ++g)
        {
            Reglages q;
            q.gamme = g;
            q.sons = 4;
            const auto* m = base.mode (modesDuPlugin[g]);
            const auto* sys = m != nullptr ? base.systeme (m->systeme) : nullptr;
            for (const auto& c : accordsDuModeDe (base, q))
            {
                const auto moderne = chiffrageAffiche (base, g, c, true);
                const auto retour = classiqueDepuisModerne (base, g, moderne);
                const auto a = compost::lireAccord (*sys, m->degres, c), b = compost::lireAccord (*sys, m->degres, retour);
                if (! a || ! b || compost::classesAccord (*sys, *a.valeur) != compost::classesAccord (*sys, *b.valeur))
                {
                    allerRetour = false;
                    d << modesDuPlugin[g] << " " << c << " -> " << moderne << " -> " << retour;
                    break;
                }
            }
        }
        verifier (allerRetour, "chiffrage moderne : chaque accord du mode, toutes les gammes, se relit en classique", d);

        PluginProcessor p;
        juce::String e;
        p.apvts.getParameter ("chiffrage")->setValueNotifyingHost (1.0f); // moderne
        const bool ok = p.saisirCase (0, "bVI", e, true);
        const juce::String lu (p.casesSaisies()[0].data());
        const bool ok2 = p.saisirCase (1, "iv", e, true) && juce::String (p.casesSaisies()[1].data()) == "iv"; // commun aux deux
        p.apvts.getParameter ("chiffrage")->setValueNotifyingHost (0.0f); // classique : "VI" reste VI
        const bool ok3 = p.saisirCase (2, "VI", e, true) && juce::String (p.casesSaisies()[2].data()) == "VI";
        p.apvts.getParameter ("chiffrage")->setValueNotifyingHost (1.0f);
        const bool bouton = p.saisirCase (3, "VI", e) && juce::String (p.casesSaisies()[3].data()) == "VI"; // bouton : classique
        verifier (ok && lu == "VI" && ok2 && ok3 && bouton,
                  "saisie : tapee en moderne, bVI est range en classique (VI) ; iv et VI tapes en classique, boutons classiques",
                  lu + " " + e);
    }

    // Notes communes rejouees : a chaque debut de case, tout ce qui sonne s'arrete et repart, au meme echantillon.
    {
        Banc b;
        b.regler ("communes", 1.0f);
        b.regler ("rang", 0.0f); // la plus commune (i VI III VII...) : des notes communes ; la mediane (i VII) n'en a pas
        b.plugin->chef().attendre (20000);
        const auto t = b.plugin->chef().derniere();
        b.secondes (16.0);
        juce::String d;
        int communes = 0, rejouees = 0;
        for (int k = 1; k < 9; ++k)
        {
            const auto avant = attendu (t, (k - 1) % 4, false, true), apres = attendu (t, k % 4, false, true);
            for (const auto& n : avant)
                if (std::find (apres.begin(), apres.end(), n) != apres.end())
                {
                    ++communes;
                    int off = -1, on = -1, i = 0;
                    for (const auto& ev : b.evenements)
                    {
                        if (ev.canal == n.first && ev.hauteur == n.second && std::llabs (ev.echantillon - frontiere (b, k * 4.0)) <= 1)
                            (ev.on ? on : off) = i;
                        ++i;
                    }
                    if (off >= 0 && on > off)
                        ++rejouees;
                }
        }
        verifier (t.cases == 4 && suitLaTable (b, t, 4.0, 9, false, true, d) && communes > 0 && rejouees == communes && incoherences (b) == 0,
                  "lecture : notes communes rejouees (note-off puis note-on au meme echantillon)",
                  juce::String (communes) + " commune(s), " + juce::String (rejouees) + " rejouee(s) " + d);
        b.tete.lecture = false;
        b.bloc();
        verifier (b.tenues() == 0, "lecture : notes rejouees, aucune note pendue a l'arret");

        // Le clip suit le reglage : une attaque par note et par case.
        const auto fichier = b.plugin->ecrireClip (PluginProcessor::roleAccords);
        juce::MidiFile lu;
        juce::FileInputStream flux (fichier);
        int ons = 0, attendus = 0, desordres = 0;
        std::vector<int> ouvertes;
        if (flux.openedOk() && lu.readFrom (flux) && lu.getNumTracks() == 1)
            for (const auto* ev : *lu.getTrack (0))
            {
                const int h = ev->message.getNoteNumber();
                const auto it = std::find (ouvertes.begin(), ouvertes.end(), h);
                if (ev->message.isNoteOn())
                {
                    ++ons;
                    if (it != ouvertes.end())
                        ++desordres; // reprise avant l'arret de la meme hauteur
                    ouvertes.push_back (h);
                }
                else if (ev->message.isNoteOff() && it != ouvertes.end())
                    ouvertes.erase (it);
            }
        desordres += static_cast<int> (ouvertes.size());
        for (int c = 0; c < t.cases; ++c)
            attendus += static_cast<int> (attendu (t, c, false, true).size());
        verifier (ons == attendus && desordres == 0, "clip : notes communes rejouees, une attaque par note et par case, arret avant reprise",
                  juce::String (ons) + " / " + juce::String (attendus) + ", " + juce::String (desordres) + " desordre(s)");
    }

    // Selecteur : recliquer l'accord fixe (allume) libere la case ; plus de bouton "Liberer".
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        juce::String e;
        p.saisirCase (1, "iv", e);
        p.saisirCase (2, "iv", e); // voisine identique : le moteur ne propose plus iv a la case 1, le bouton allume reste actif
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool libere = false, sansBouton = true;
        if (editeur != nullptr)
        {
            editeur->ouvrirSelecteur (1);
            auto& sel = editeur->selecteurOuvert();
            juce::TextButton* allume = nullptr;
            for (auto* enfant : sel.getChildren())
                if (auto* bouton = dynamic_cast<juce::TextButton*> (enfant))
                {
                    if (bouton->getToggleState() && allume == nullptr)
                        allume = bouton;
                    sansBouton = sansBouton && bouton->getButtonText() != juce::String::fromUTF8 ("Libérer");
                }
            const auto finS = juce::Time::getMillisecondCounter() + 20000;
            while (! sel.relever() && juce::Time::getMillisecondCounter() < finS)
                juce::Thread::sleep (10);
            allume = nullptr;
            for (auto* enfant : sel.getChildren())
                if (auto* bouton = dynamic_cast<juce::TextButton*> (enfant); bouton != nullptr && bouton->getToggleState() && bouton->isEnabled())
                    allume = bouton;
            if (allume != nullptr && allume->onClick != nullptr)
                allume->onClick();
            libere = p.casesSaisies()[1][0] == 0 && sel.isVisible(); // 0.0.6 : le selecteur reste ouvert
        }
        verifier (libere && sansBouton, "selecteur : recliquer l'accord fixe (meme grise par le moteur) libere la case, sans bouton Liberer, selecteur ouvert");
        // Accord fixe tape hors des listes (V7/iv en triades) : present, allume, il libere aussi.
        if (editeur != nullptr)
        {
            p.saisirCase (1, "V7/iv", e);
            editeur->ouvrirSelecteur (1);
            juce::TextButton* hors = nullptr;
            for (auto* enfant : editeur->selecteurOuvert().getChildren())
                if (auto* bouton = dynamic_cast<juce::TextButton*> (enfant); bouton != nullptr && bouton->getToggleState())
                    hors = bouton;
            if (hors != nullptr && hors->onClick != nullptr)
                hors->onClick();
            verifier (hors != nullptr && p.casesSaisies()[1][0] == 0, "selecteur : un accord fixe tape hors des listes se libere aussi");
        }

        // Capture pour la revue : chiffrage moderne, notes communes rejouees, selecteur ouvert sur une case fixee.
        if (const auto dossier = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {}); dossier.isNotEmpty() && editeur != nullptr)
        {
            p.apvts.getParameter ("chiffrage")->setValueNotifyingHost (1.0f);
            p.apvts.getParameter ("communes")->setValueNotifyingHost (1.0f);
            p.saisirCase (2, "VI", e);
            p.chef().attendre (20000);
            editeur->ouvrirSelecteur (2);
            const auto fin = juce::Time::getMillisecondCounter() + 20000;
            while (! editeur->selecteurOuvert().relever() && juce::Time::getMillisecondCounter() < fin)
                juce::Thread::sleep (10);
            const auto ecrire = [&] (const char* nom)
            {
                const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
                juce::File f = juce::File (dossier).getChildFile (nom);
                f.deleteFile();
                juce::FileOutputStream out (f);
                juce::PNGImageFormat().writeImageToStream (img, out);
            };
            ecrire ("compost-selecteur-moderne.png");
            editeur->selecteurOuvert().fermer();
            ecrire ("compost-interface-moderne.png");

            // Menu Motif ouvert (etape E) : la fenetre du menu est un composant du bureau, capturee a part.
            editeur->menuMotif().showPopup();
            for (int i = 0; i < juce::Desktop::getInstance().getNumComponents(); ++i)
                if (auto* c = juce::Desktop::getInstance().getComponent (i); c != nullptr && c != ed.get() && c->isShowing())
                {
                    const auto img = c->createComponentSnapshot (c->getLocalBounds(), true, 2.0f);
                    juce::File f = juce::File (dossier).getChildFile ("compost-menu-motif.png");
                    f.deleteFile();
                    juce::FileOutputStream out (f);
                    juce::PNGImageFormat().writeImageToStream (img, out);
                }
            juce::PopupMenu::dismissAllActiveMenus();
        }
        p.editorBeingDeleted (ed.get());
        ed.reset();
    }
}

/** Retours de Fx sur le 0.0.5 (version 0.0.6) : une note seule a l'ecoute, selecteur qui attend "Fixer". */
void retours006()
{
    using namespace compost_plugin;
    namespace pt = compost_plugin::portee;

    // Clic sur une tete : chaque voix dessinee se retrouve sous le centre de sa tete, pour plusieurs tables.
    {
        int justes = 0, essais = 0;
        for (int graine : { 0, 7, 500 })
        {
            Banc b;
            b.regler ("graine", static_cast<float> (graine));
            b.regler ("sons", 1.0f);
            b.plugin->chef().attendre (20000);
            const auto m = pt::modeleDe (b.plugin->chef().derniere());
            const pt::Mise mise { 10.0f, 200.0f };
            for (int k = 0; k < m.cases; ++k)
                for (int v = 0; v < voixTable; ++v)
                {
                    const auto& n = m.accords[static_cast<size_t> (k)].notes[static_cast<size_t> (v)];
                    if (n.unisson)
                        continue;
                    ++essais;
                    justes += pt::voixSous (pt::boiteTete (100.0f, mise, n).getCentre(), 100.0f, mise, m.accords[static_cast<size_t> (k)]) == v ? 1 : 0;
                }
            verifier (pt::voixSous ({ 100.0f, 10.0f }, 100.0f, mise, m.accords[0]) == -1, "portee : clic hors des tetes, aucune voix");
        }
        verifier (essais > 0 && justes == essais, "portee : le clic sur une tete trouve sa voix", juce::String (justes) + " / " + juce::String (essais));
    }

    // Une note seule : sur une instance Accords, la basse cliquee sonne seule, canal 1, une seconde.
    {
        Banc b;
        b.tete.lecture = false;
        b.plugin->chef().attendre (20000);
        b.plugin->ecouterNote (0, 45);
        b.secondes (1.5);
        int ons = 0;
        bool juste = true;
        for (const auto& e : b.evenements)
            if (e.on)
            {
                ++ons;
                juste = juste && e.canal == 1 && e.hauteur == 45;
            }
        verifier (ons == 1 && juste && b.tenues() == 0, "ecoute : une note seule (la basse sur une instance Accords), puis rien ne reste");
    }

    // Selecteur : un clic preselectionne (la case ne change pas, le selecteur reste ouvert) ; "Fixer" l'impose, le
    // selecteur reste ouvert.
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool attend = false, fixe = false;
        juce::String vise;
        if (editeur != nullptr)
        {
            editeur->ouvrirSelecteur (2);
            auto& sel = editeur->selecteurOuvert();
            const auto fin = juce::Time::getMillisecondCounter() + 20000;
            while (! sel.relever() && juce::Time::getMillisecondCounter() < fin)
                juce::Thread::sleep (10);
            juce::TextButton* cible = nullptr;
            bool sansFixer = true;
            for (auto* enfant : sel.getChildren())
                if (auto* bouton = dynamic_cast<juce::TextButton*> (enfant))
                {
                    sansFixer = sansFixer && bouton->getButtonText() != "Fixer";
                    if (cible == nullptr && bouton->getButtonText().isEmpty() && bouton->isEnabled() && ! bouton->getToggleState())
                        cible = bouton;
                }
            if (cible != nullptr && sansFixer)
            {
                // Etape R (retour 10) : un seul geste. Clic : on entend, a l'essai ; reclic : garde ; clic sur l'allume :
                // libere.
                cible->onClick();
                attend = p.casesSaisies()[2][0] == 0 && sel.isVisible() && sel.aLEssai().isNotEmpty();
                cible->onClick();
                fixe = p.casesSaisies()[2][0] != 0 && sel.isVisible();
                const auto garde = sel.aLEssai();
                editeur->ouvrirSelecteur (2); // comme le rappel differe du selecteur apres un choix
                juce::TextButton* allume = nullptr;
                for (auto* enfant : sel.getChildren())
                    if (auto* bouton = dynamic_cast<juce::TextButton*> (enfant); bouton != nullptr && bouton->getToggleState())
                        allume = bouton;
                if (allume != nullptr)
                    allume->onClick();
                fixe = fixe && garde.isEmpty() && allume != nullptr && p.casesSaisies()[2][0] == 0;
            }
        }
        // Clic puis Entree : la case est fixee (le bouton ne garde pas le focus clavier).
        bool entree = false, sansFocus = true;
        if (editeur != nullptr)
        {
            auto& sel = editeur->selecteurOuvert();
            juce::String e;
            p.saisirCase (3, "", e);
            editeur->ouvrirSelecteur (3);
            juce::TextButton* cible = nullptr;
            for (auto* enfant : sel.getChildren())
                if (auto* bouton = dynamic_cast<juce::TextButton*> (enfant); bouton != nullptr && bouton->getButtonText().isEmpty())
                {
                    sansFocus = sansFocus && ! bouton->getWantsKeyboardFocus();
                    if (cible == nullptr && bouton->isEnabled() && ! bouton->getToggleState())
                        cible = bouton;
                }
            if (cible != nullptr)
            {
                cible->onClick();
                const bool avant = p.casesSaisies()[3][0] == 0;
                sel.keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
                entree = avant && p.casesSaisies()[3][0] != 0 && sel.isVisible();
            }
        }
        verifier (entree && sansFocus, "selecteur : clic puis Entree fixe la case ; les accords ne prennent pas le focus clavier");
        verifier (attend, "selecteur : un clic fait entendre l'accord et le met a l'essai, sans fixer la case ni fermer");
        verifier (fixe, "selecteur : un seul geste, reclic garde l'accord (selecteur ouvert), clic sur l'allume libere ; plus de bouton Fixer");
        p.editorBeingDeleted (ed.get());
    }
}

/** Retours de Fx sur le 0.0.4 (version 0.0.5) : ecoute au clic, octave sur la portee, Chiffrage au-dessus du cycle. */
void retours005()
{
    using namespace compost_plugin;
    namespace pt = compost_plugin::portee;
    verifier (pt::nom (5, 0, 4) == "La3" && pt::nom (0, 0, 4) == "Do3" && pt::nom (3, 1, 5) == "Fa#4",
              "portee : octave a la francaise (La3 = 440 Hz, Do3 = do central)");

    // Disposition d'ecoute d'un chiffrage : la mineur, iv = re fa la, basse re ; dessus serre au-dessus du sol3.
    {
        Reglages r;
        r.tonique = 9;
        r.gamme = rangDuMode ("eolien");
        int h[voixTable] {};
        const bool ok = dispositionEcoute (compost_plugin::baseEmbarquee(), r, "iv", h);
        bool classes = true;
        for (int v = 1; v < voixTable; ++v)
            classes = classes && (h[v] % 12 == 2 || h[v] % 12 == 5 || h[v] % 12 == 9) && h[v] >= 55 && h[v] < 79;
        verifier (ok && h[0] == 50 && classes && h[1] < h[2] && h[2] < h[3], "ecoute : disposition de iv en la mineur (re3 a la basse)",
                  juce::String (h[0]) + " " + juce::String (h[1]) + " " + juce::String (h[2]) + " " + juce::String (h[3]));
        int x[voixTable] {};
        verifier (! dispositionEcoute (compost_plugin::baseEmbarquee(), r, "zz", x), "ecoute : chiffrage illisible refuse");
    }

    // A l'arret, les quatre voix : quatre note-on au bloc suivant, les note-off une seconde plus tard ; le temoin sonne.
    {
        Banc b;
        b.tete.lecture = false;
        b.regler ("sortie", 1.0f);
        b.regler ("temoin", 100.0f);
        b.plugin->chef().attendre (20000);
        b.secondes (0.1);
        const auto debut = b.total;
        const int accord[voixTable] { 45, 57, 60, 64 };
        b.plugin->ecouter (accord);
        b.secondes (1.5);
        int ons = 0, offs = 0;
        juce::int64 fin = 0;
        for (const auto& e : b.evenements)
        {
            ons += e.on ? 1 : 0;
            offs += e.on ? 0 : 1;
            if (! e.on)
                fin = juce::jmax (fin, e.echantillon);
        }
        const double duree = static_cast<double> (fin - debut) / b.frequence;
        verifier (ons == 4 && offs == 4 && b.tenues() == 0 && duree > 0.95 && duree < 1.05 && b.crete > 0.05f,
                  "ecoute : a l'arret, l'accord sonne une seconde (MIDI et temoin), rien ne reste",
                  juce::String (ons) + " on, " + juce::String (offs) + " off, " + juce::String (duree, 3) + " s");
    }

    // Role Accords (sortie "son role") : les trois voix du haut seulement, canal 2.
    {
        Banc b;
        b.tete.lecture = false;
        b.plugin->chef().attendre (20000);
        const int accord[voixTable] { 45, 57, 60, 64 };
        b.plugin->ecouter (accord);
        b.secondes (1.5);
        int ons = 0;
        bool canal2 = true;
        for (const auto& e : b.evenements)
            if (e.on)
            {
                ++ons;
                canal2 = canal2 && e.canal == 2 && e.hauteur != 45;
            }
        verifier (ons == 3 && canal2 && b.tenues() == 0, "ecoute : role Accords, les trois voix du haut sur le canal 2");
    }

    // En lecture : l'accord de la case jouee ne double rien ; un autre accord s'ajoute puis s'arrete ; a l'arret du
    // transport, rien ne reste.
    {
        Banc b;
        b.regler ("sortie", 1.0f);
        b.plugin->chef().attendre (20000);
        b.secondes (0.3);
        const auto t = b.plugin->chef().derniere();
        const auto avant = b.evenements.size();
        b.plugin->ecouter (t.hauteurs[0]);
        b.secondes (0.2);
        bool rien = true;
        for (size_t i = avant; i < b.evenements.size(); ++i)
            rien = rien && ! b.evenements[i].on;
        verifier (rien, "ecoute : en lecture, l'accord qui sonne deja n'est pas rejoue");
        const int autre[voixTable] { 41, 65, 69, 72 };
        b.plugin->ecouter (autre);
        b.secondes (3.0);
        b.tete.lecture = false;
        b.secondes (1.5);
        int ajoutees = 0;
        for (const auto& e : b.evenements)
            ajoutees += (e.on && (e.hauteur == 41 || e.hauteur == 72)) ? 1 : 0;
        verifier (ajoutees >= 2 && b.tenues() == 0, "ecoute : en lecture, un autre accord s'ajoute et s'arrete, aucune note pendue",
                  juce::String (ajoutees) + " ajoutee(s), " + juce::String (b.tenues()) + " tenue(s)");
    }

    // L'ecoute et la lecture sur les memes notes : clic sur la case suivante juste avant qu'elle arrive, puis clic a
    // l'arret suivi de Play. Jamais deux note-on de suite pour une meme note, rien ne pend.
    {
        const auto incoherences = [] (const std::vector<Evenement>& ev)
        {
            int n = 0;
            std::vector<std::pair<int, int>> ouvertes;
            for (const auto& e : ev)
            {
                const auto cle = std::make_pair (e.canal, e.hauteur);
                const auto it = std::find (ouvertes.begin(), ouvertes.end(), cle);
                if (e.on)
                {
                    n += it != ouvertes.end() ? 1 : 0;
                    ouvertes.push_back (cle);
                }
                else if (it != ouvertes.end())
                    ouvertes.erase (it);
            }
            return n;
        };
        Banc b;
        b.tete.bpm = 120.0; // une case = 2 s
        b.regler ("sortie", 1.0f);
        b.plugin->chef().attendre (20000);
        b.secondes (1.7);
        const auto t = b.plugin->chef().derniere();
        b.plugin->ecouter (t.hauteurs[1]);
        b.secondes (3.0);
        b.tete.lecture = false;
        b.secondes (1.5);
        const int i1 = incoherences (b.evenements), t1 = b.tenues();

        Banc c;
        c.tete.lecture = false;
        c.regler ("sortie", 1.0f);
        c.plugin->chef().attendre (20000);
        c.plugin->ecouter (c.plugin->chef().derniere().hauteurs[0]);
        c.secondes (0.3);
        c.tete.lecture = true;
        c.secondes (3.0);
        c.tete.lecture = false;
        c.secondes (1.5);
        const int i2 = incoherences (c.evenements), t2 = c.tenues();
        verifier (i1 == 0 && t1 == 0 && i2 == 0 && t2 == 0, "ecoute : meme note que la lecture, ni double note-on ni note pendue",
                  juce::String (i1) + "/" + juce::String (t1) + " ; " + juce::String (i2) + "/" + juce::String (t2));
    }

    // Une demande faite pendant le contournement ne sonne pas a la reprise.
    {
        Banc b;
        b.tete.lecture = false;
        b.plugin->chef().attendre (20000);
        const int accord[voixTable] { 45, 57, 60, 64 };
        b.plugin->ecouter (accord);
        juce::AudioBuffer<float> audio (2, b.tailleBloc);
        juce::MidiBuffer m;
        b.plugin->processBlockBypassed (audio, m);
        b.secondes (0.5);
        verifier (b.evenements.empty(), "ecoute : un clic pendant le contournement ne sonne pas plus tard");
    }

    // Doublure de la fondamentale, pas de la basse : V6 en do majeur, basse si, la sensible n'est pas doublee.
    {
        Reglages r;
        r.tonique = 0;
        r.gamme = rangDuMode ("ionien");
        int h[voixTable] {};
        const bool ok = dispositionEcoute (compost_plugin::baseEmbarquee(), r, "V6", h);
        int si = 0;
        for (int v : h)
            si += v % 12 == 11 ? 1 : 0;
        verifier (ok && h[0] % 12 == 11 && si == 1, "ecoute : V6, basse si, fondamentale doublee (pas la sensible)",
                  juce::String (h[0]) + " " + juce::String (h[1]) + " " + juce::String (h[2]) + " " + juce::String (h[3]));
    }

    // Contournement pendant une ecoute : tout s'arrete.
    {
        Banc b;
        b.tete.lecture = false;
        b.plugin->chef().attendre (20000);
        const int accord[voixTable] { 45, 57, 60, 64 };
        b.plugin->ecouter (accord);
        b.bloc();
        juce::AudioBuffer<float> audio (2, b.tailleBloc);
        juce::MidiBuffer m;
        b.plugin->processBlockBypassed (audio, m);
        for (const auto meta : m)
        {
            const auto x = meta.getMessage();
            if (x.isNoteOff())
                b.evenements.push_back ({ b.total, x.getChannel(), x.getNoteNumber(), false });
        }
        verifier (b.tenues() == 0, "ecoute : le contournement coupe l'ecoute");
    }

    // Chiffrage au-dessus du cycle, visible aussi quand le selecteur est ouvert.
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        juce::Component* cycle = nullptr;
        Crans* menuChiffrage = nullptr;
        if (editeur != nullptr)
        {
            for (auto* enfant : editeur->contenuInterne().getChildren())
                if (dynamic_cast<Cycle*> (enfant) != nullptr)
                    cycle = enfant;
            // Etape BA1 : le Chiffrage est dans les Preferences (la roue de l'en-tete), plus au-dessus du cycle.
            for (auto* enfant : editeur->panneauPreferences().getChildren())
                if (auto* x = dynamic_cast<Crans*> (enfant); x != nullptr && x->getTooltip().startsWith ("Classique : lu"))
                    menuChiffrage = x;
        }
        bool place = cycle != nullptr && menuChiffrage != nullptr && ! editeur->panneauPreferences().isVisible();
        if (editeur != nullptr && menuChiffrage != nullptr)
        {
            editeur->ouvrirSelecteur (1);
            editeur->ouvrirPreferences (true);
            place = place && menuChiffrage->isVisible() && editeur->panneauPreferences().getBounds().contains (
                                 menuChiffrage->getBounds() + editeur->panneauPreferences().getPosition());
            editeur->ouvrirPreferences (false);
            editeur->selecteurOuvert().fermer();
        }
        verifier (place, "interface : Chiffrage dans les Preferences (etape BA1), visible selecteur ouvert ou ferme");
        p.editorBeingDeleted (ed.get());
    }
}

/** Retours de Fx sur le 0.0.4 : le curseur Graine de l'interface change la progression (la minuterie des
    emplacements tourne, comme dans un hote). */
void graineInterface()
{
    using namespace compost_plugin;
    PluginProcessor p;
    p.chef().attendre (20000);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    juce::Slider* curseur = nullptr;
    if (auto* editeur = dynamic_cast<PluginEditor*> (ed.get()))
        for (auto* enfant : editeur->contenuInterne().getChildren())
            if (auto* s = dynamic_cast<juce::Slider*> (enfant); s != nullptr && s->getMaximum() > 9000.0)
                curseur = s;
    juce::String vues;
    int differentes = 0;
    std::string avant;
    for (int g : { 0, 3, 7, 500, 1234 })
    {
        if (curseur != nullptr)
            curseur->setValue (g, juce::sendNotificationSync);
        for (int i = 0; i < 10; ++i) // la minuterie du processeur (20 Hz) : emplacements
        {
            p.synchroniserEmplacement();
            juce::Thread::sleep (50);
        }
        p.chef().attendre (20000);
        const auto t = p.chef().derniere();
        std::string suite;
        for (int k = 0; k < t.cases; ++k)
            suite += std::string (t.chiffrages[k]) + " ";
        vues << juce::String (g) << " -> " << juce::String (p.apvts.getRawParameterValue ("graine")->load()) << " : " << juce::String (suite) << "| ";
        differentes += suite != avant ? 1 : 0;
        avant = suite;
    }
    std::printf ("  %s\n", vues.toRawUTF8());
    verifier (curseur != nullptr && differentes >= 4, "graine : le curseur de l'interface change la progression", vues);
    p.editorBeingDeleted (ed.get());
}

/** Retours d'ecoute de Fx sur le 0.1 (2026-12-02), etape B : portee lisible, selecteur dans la fenetre, taille. */
void retoursB()
{
    using namespace compost_plugin;
    namespace pt = compost_plugin::portee;

    // Pas de portee : do central = 0 ; lignes de la cle de sol mi4 a fa5 (2 a 10), de la cle de fa sol2 a la3 (-10 a -2).
    verifier (pt::pas (0, 4) == 0 && pt::pas (2, 4) == 2 && pt::pas (3, 5) == 10 && pt::pas (4, 2) == -10 && pt::pas (5, 3) == -2,
              "portee : pas des lignes des deux cles");
    verifier (pt::nom (3, 1) == "Fa#" && pt::nom (6, -1) == "Sib" && pt::nom (1, 0) == juce::String::fromUTF8 ("Ré"),
              "portee : noms des notes en francais");
    {
        const auto a = pt::alterationsArmature (2), b = pt::alterationsArmature (-3);
        verifier (a[3] == 1 && a[0] == 1 && a[4] == 0 && b[6] == -1 && b[2] == -1 && b[5] == -1 && b[1] == 0,
                  "portee : armature (re majeur : fa# do# ; mib majeur : sib mib lab)");
        verifier (pt::pasArmature (1, 0) == 10 && pt::pasArmature (-1, 0) == 6, "portee : place du premier diese et du premier bemol");
    }

    // Chaque note dessinee sonne comme la note jouee : lettre, alteration et octave redonnent la hauteur MIDI de la table,
    // pour plusieurs tonalites, modes, sons et longueurs de cycle. Basse et tenor en bas, alto et soprano en haut.
    {
        static constexpr int naturelles[7] { 0, 2, 4, 5, 7, 9, 11 };
        int essais = 0, justes = 0, places = 0;
        juce::String detail;
        for (const char* mode : { "eolien", "ionien", "dorien", "fx-mineur-plus", "phrygien-dominant" })
            for (int tonique : { 9, 1, 6, 10 })
            {
                Banc b;
                if (const int rang = rangDuMode (mode); rang >= 0)
                    b.regler ("gamme", static_cast<float> (rang));
                b.regler ("tonique", static_cast<float> (tonique));
                b.regler ("sons", tonique % 2 == 0 ? 1.0f : 0.0f);
                b.regler ("accords", tonique == 6 ? 7.0f : 4.0f);
                b.regler ("duree_accord", tonique == 6 ? 0.0f : 1.0f);
                b.plugin->chef().attendre (20000);
                const auto t = b.plugin->chef().derniere();
                const auto modele = pt::modeleDe (t);
                ++essais;
                bool ok = t.orthographiee && modele.valide && modele.cases == t.cases;
                for (int k = 0; ok && k < t.cases; ++k)
                    for (int v = 0; v < voixTable; ++v)
                    {
                        const auto& n = modele.accords[static_cast<size_t> (k)].notes[static_cast<size_t> (v)];
                        const int midi = (n.octave + 1) * 12 + naturelles[n.lettre] + n.alteration;
                        ok = ok && midi == t.hauteurs[k][v] && n.pas == pt::pas (n.lettre, n.octave);
                        places += n.bas == (v < 2) ? 0 : 1;
                    }
                justes += ok ? 1 : 0;
                if (! ok)
                    detail << mode << "/" << tonique << " ";
            }
        verifier (justes == essais && places == 0, "portee : chaque note dessinee est la note jouee (20 reglages), voix sur leur portee",
                  detail);
    }

    // Une seconde sur une portee decale la tete du dessus ; deux alterations proches passent en deux colonnes.
    {
        Table t;
        t.cases = 1;
        t.accordsParMesure = 1;
        t.orthographiee = true;
        t.quintes = 0;
        // basse do3, tenor sol3, alto si4 bemol (alteration), soprano do5 : seconde si-do sur la portee du haut.
        const int lettres[4] { 0, 4, 6, 0 }, alterations[4] { 0, 0, -1, 1 }, octaves[4] { 3, 3, 4, 5 }, hauteurs[4] { 48, 55, 70, 73 };
        for (int v = 0; v < 4; ++v)
        {
            t.lettres[0][v] = static_cast<signed char> (lettres[v]);
            t.alterations[0][v] = static_cast<signed char> (alterations[v]);
            t.octaves[0][v] = static_cast<signed char> (octaves[v]);
            t.hauteurs[0][v] = hauteurs[v];
        }
        const auto m = pt::modeleDe (t);
        const auto& n = m.accords[0].notes;
        verifier (m.valide && ! n[2].decalee && n[3].decalee && n[2].alterationVisible && n[3].alterationVisible
                      && n[2].colonneAlteration != n[3].colonneAlteration && ! n[0].alterationVisible,
                  "portee : seconde decalee, alterations en deux colonnes, note naturelle sans alteration");
    }

    // Colonnes d'alterations comptees a la place dessinee : un tenor mib4 (portee du bas) ne pousse pas les alterations
    // de l'alto solb4 et du soprano sib4 (portee du haut) dans une troisieme colonne.
    {
        Table t;
        t.cases = 1;
        t.orthographiee = true;
        const int lettres[4] { 2, 2, 4, 6 }, alterations[4] { -1, -1, -1, -1 }, octaves[4] { 3, 4, 4, 4 }, hauteurs[4] { 51, 63, 66, 70 };
        for (int v = 0; v < 4; ++v)
        {
            t.lettres[0][v] = static_cast<signed char> (lettres[v]);
            t.alterations[0][v] = static_cast<signed char> (alterations[v]);
            t.octaves[0][v] = static_cast<signed char> (octaves[v]);
            t.hauteurs[0][v] = hauteurs[v];
        }
        const auto m = pt::modeleDe (t);
        int colonnes = 0;
        for (const auto& n : m.accords[0].notes)
            colonnes = juce::jmax (colonnes, n.colonneAlteration + 1);
        verifier (m.valide && colonnes == 2, "portee : alterations des deux portees placees a leur hauteur dessinee", juce::String (colonnes));
    }

    // Selecteur dans la fenetre : il prend la place du cadre secondaire sous le cycle, sans recouvrir le cycle ; a la
    // taille par defaut, tout tient (aucun bouton cache) ; fermer rend le cadre.
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        verifier (ed != nullptr && ed->getWidth() == PluginEditor::largeurDefaut && ed->getHeight() == PluginEditor::hauteurDefaut,
                  "interface : taille par defaut 1360 x 697 (85 % d'une page 1600 x 820, etape EA)");
        if (editeur != nullptr)
        {
            juce::Component* cycle = nullptr;
            juce::Component* menuSons = nullptr;
            // Etape DG : les autres reglages de la voix choisie sont dans son bandeau (enfant du contenu).
            auto enfants = editeur->contenuInterne().getChildren();
            enfants.addArray (editeur->bandeauDeLaVoix().getChildren());
            for (auto* enfant : enfants)
            {
                if (dynamic_cast<Cycle*> (enfant) != nullptr)
                    cycle = enfant;
                if (auto* x = dynamic_cast<Crans*> (enfant); x != nullptr && x->getTooltip().startsWith ("Triades"))
                    menuSons = x;
            }
            editeur->choisirVoix (partieAccords);
            for (auto [l, h] : { std::pair { PluginEditor::largeurDefaut, PluginEditor::hauteurDefaut },
                                 std::pair { PluginEditor::largeurMin, PluginEditor::hauteurMin } })
            {
                ed->setSize (l, h);
                editeur->ouvrirSelecteur (1);
                auto& sel = editeur->selecteurOuvert();
                const auto fin = juce::Time::getMillisecondCounter() + 20000;
                while (! sel.relever() && juce::Time::getMillisecondCounter() < fin)
                    juce::Thread::sleep (10);
                // Etape BA4 : un emprunt qui ne tient pas dans la rangee reste joignable par le menu "+N".
                bool tout = true;
                auto& autres = sel.boutonAutresEmprunts();
                for (auto* enfant : sel.getChildren())
                    tout = tout && (enfant->isVisible() || enfant == &autres || autres.isVisible()
                                    || (enfant == &sel.boutonAutresPuces() && sel.sorteDeTete() == 0)); // etape CC : sans notes en tete
                const bool separes = cycle != nullptr && ! cycle->getBounds().intersects (sel.getBounds())
                                     && editeur->contenuInterne().getLocalBounds().contains (sel.getBounds()) && cycle->getHeight() >= 200;
                // Etape WB : le selecteur est un bandeau sous la partition, le cadre du bas reste (plus de double fenetre).
                verifier (sel.isVisible() && sel.indice() == 1 && separes && menuSons != nullptr && menuSons->isVisible()
                              && editeur->bandeauDeLaVoix().getY() >= cycle->getBottom() && editeur->bandeauDeLaVoix().getBottom() <= sel.getY(),
                          "interface : sous le cycle, le bandeau de la voix puis le selecteur, sans recouvrement", juce::String (l) + " x " + juce::String (h));
                if (l == PluginEditor::largeurDefaut)
                    verifier (tout, "interface : a la taille par defaut, tout le selecteur tient");
                sel.fermer();
                verifier (sel.isVisible() && sel.indice() < 0 && menuSons != nullptr && menuSons->isVisible(),
                          "interface : lacher la case laisse le bandeau (la palette) et le cadre en place");
            }
        }
        p.editorBeingDeleted (ed.get());
        ed.reset();
    }

    // Etat : la taille gardee revient ; un etat d'avant plus petit que le minimum est agrandi.
    {
        PluginProcessor p;
        p.editorWidth = 1100;
        p.editorHeight = 800;
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        verifier (q.editorWidth.load() == 1100 && q.editorHeight.load() == 800, "etat : taille de fenetre gardee");
        p.editorWidth = 800;
        p.editorHeight = 560; // taille par defaut du 0.0.3
        p.getStateInformation (bloc);
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const juce::Point<int> defaut (PluginEditor::largeurDefaut, PluginEditor::hauteurDefaut);
        const auto ancienne = PluginEditor::tailleDepart (q.editorWidth.load(), q.editorHeight.load());
        const auto a015 = PluginEditor::tailleDepart (960, 720);
        verifier (ancienne == defaut && a015 == defaut,
                  "etat : une fenetre gardee avant 0.1.6 (800 x 560, 960 x 720) s'ouvre a la taille par defaut");
        // Etape DG : la page passe de 1100 x 880 (et 1100 x 780 avant) a 1600 x 900, puis 1600 x 820 (etape EA) ; une taille gardee aux anciens rapports
        // garde son echelle, 100 % valant la nouvelle taille par defaut (85 %) ; au nouveau rapport, elle est reprise.
        verifier (PluginEditor::tailleDepart (1100, 880) == defaut && PluginEditor::tailleDepart (1100, 780) == defaut
                      && PluginEditor::tailleDepart (1375, 1100) == juce::Point<int> (1700, 871)
                      && PluginEditor::tailleDepart (1600, 900) == juce::Point<int> (1600, 820)
                      && PluginEditor::tailleDepart (1360, 765) == defaut
                      && PluginEditor::tailleDepart (1600, 820) == juce::Point<int> (1600, 820)
                      && PluginEditor::tailleDepart (800, 410) == juce::Point<int> (800, 410)
                      && PluginEditor::tailleDepart (6400, 3280) == juce::Point<int> (3200, 1640),
                  "etat : une taille au rapport de la page est reprise (bornee a 200 %), une taille d'avant garde son echelle",
                  PluginEditor::tailleDepart (1375, 1100).toString());
    }
}

/** Etape G (0.0.10) : le rang "Commune -> Rare", Nouvelle pres du rang, la liste dans l'interface, la progression
    choisie enregistree par ses accords (DECISIONS.md, reponses 1, 2 et 8). */
void rangG()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    const auto regler = [] (PluginProcessor& p, const char* id, float v)
    {
        auto* q = p.apvts.getParameter (id);
        q->setValueNotifyingHost (q->convertTo0to1 (v));
    };
    const auto synchroniser = [] (PluginProcessor& p)
    {
        for (int i = 0; i < 3; ++i)
        {
            p.synchroniserEmplacement();
            p.chef().attendre (20000);
        }
    };
    const auto accordsDe = [] (const Table& t)
    {
        std::vector<std::string> a;
        for (int k = 0; k < t.accords && k < t.cases; ++k)
            a.emplace_back (t.chiffrages[k]);
        return a;
    };
    const auto accordsDuChoix = [] (const Choix& c)
    {
        std::vector<std::string> a;
        for (int k = 0; k < c.contexte.accords; ++k)
            a.push_back (accordDuChoix (c, k));
        return a;
    };
    // Un etat 0.0.9 (version 4) : celui d'aujourd'hui, sans rang ni choix.
    const auto versionQuatre = [] (PluginProcessor& p)
    {
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        xml->setAttribute ("version_etat", 4);
        if (auto* c = xml->getChildByName ("CHOIX"))
            xml->removeChildElement (c, true);
        for (auto* enfant = xml->getFirstChildElement(); enfant != nullptr;)
        {
            auto* suivant = enfant->getNextElement();
            if (enfant->getStringAttribute ("id") == "rang")
                xml->removeChildElement (enfant, true);
            enfant = suivant;
        }
        if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
            for (auto* e : tous->getChildIterator())
            {
                e->removeAttribute ("rang");
                e->removeAttribute ("choix");
                for (int i = 0; i < accordsMax; ++i)
                    e->removeAttribute ("x" + juce::String (i));
            }
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        return vieux;
    };

    // 1. Un etat d'avant (0.0.9) redonne la meme progression : celle de surprise et graine, dans l'etat et dans chaque
    // emplacement. Puis elle est enregistree par ses accords : relue en 0.0.10, toujours la meme.
    {
        PluginProcessor a;
        synchroniser (a);
        regler (a, "sons", 1.0f);
        regler (a, "accords", 8.0f);
        regler (a, "surprise", 0.83f);
        regler (a, "graine", 4242.0f);
        juce::String e;
        a.saisirCase (3, "V7", e);
        synchroniser (a);
        regler (a, "emplacement", 2.0f);
        synchroniser (a);
        regler (a, "accords", 5.0f);
        regler (a, "surprise", 0.3f);
        regler (a, "graine", 77.0f);
        a.saisirCase (3, "", e); // tout le cycle libre : la recette "auto" d'avant
        synchroniser (a);
        regler (a, "emplacement", 1.0f);
        synchroniser (a);
        const auto vieux = versionQuatre (a);

        // Ce que jouait 0.0.9 : la recette d'avant (sans choix), composee par le meme moteur.
        Reglages r1;
        a.reglagesDuChef (r1);
        r1.choix = {};
        r1.rang = rangDefaut;
        r1.styleAncien = true; // etape AD : le calcul d'avant (ni cadence ni reprise)
        Table attendue1;
        composerTable (base, r1, attendue1, err);

        PluginProcessor q;
        q.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        synchroniser (q);
        const auto c1 = q.choixCourant();
        verifier (memeTable (q.chef().derniere(), attendue1) && c1.rempli && ! c1.heritage && accordsDuChoix (c1) == accordsDe (attendue1),
                  "rang : un etat 0.0.9 redonne la meme progression (surprise 0,83, graine 4242, V7 fixe), enregistree par ses accords",
                  decrire (q.chef().derniere()) + "/ " + decrire (attendue1));

        regler (q, "emplacement", 2.0f);
        synchroniser (q);
        Reglages r2;
        q.reglagesDuChef (r2);
        r2.choix = {};
        r2.styleAncien = true; // etape AD : le calcul d'avant (ni cadence ni reprise)
        Table attendue2;
        composerTable (base, r2, attendue2, err);
        verifier (memeTable (q.chef().derniere(), attendue2) && r2.surprise == 30 && r2.graine == 77 && r2.accords == 5,
                  "rang : un emplacement 0.0.9 redonne aussi sa progression (surprise 0,3, graine 77, cycle libre)",
                  decrire (q.chef().derniere()) + "/ " + decrire (attendue2));

        // Sauve en 0.0.10 puis relu : les accords font foi (ni surprise ni graine ne sont recalcules).
        regler (q, "emplacement", 1.0f);
        synchroniser (q);
        juce::MemoryBlock neuf;
        q.getStateInformation (neuf);
        PluginProcessor n;
        n.setStateInformation (neuf.getData(), static_cast<int> (neuf.getSize()));
        synchroniser (n);
        const auto xml = juce::AudioProcessor::getXmlFromBinary (neuf.getData(), static_cast<int> (neuf.getSize()));
        const bool ecrit = xml != nullptr && xml->getChildByName ("CHOIX") != nullptr
                           && xml->getChildByName ("CHOIX")->getIntAttribute ("choix") == 1;
        verifier (ecrit && memeTable (n.chef().derniere(), attendue1) && n.choixCourant() == q.choixCourant(),
                  "rang : etat 0.0.10 relu, meme progression (enfant CHOIX, accords)");

        // Surprise est muet : la tourner ne change rien.
        regler (n, "surprise", 0.05f);
        synchroniser (n);
        verifier (memeTable (n.chef().derniere(), attendue1), "rang : surprise muet, la progression choisie reste");

        // Une recette d'avant (sans choix) : la meme composition qu'avant, par la ligne de commande comme par le plugin.
        const auto texte = recetteDe (base, r1, err);
        verifier (texte.find ("\"surprise\": 0.83") != std::string::npos && texte.find ("\"graine\": 4242") != std::string::npos,
                  "rang : recette d'avant intacte (surprise et graine ecrites, cases libres)", juce::String (err));
    }

    // 2. Le rang sans graine vise la progression dont le segment contient la position ; Nouvelle (graine) reste dans
    // la fenetre de plus ou moins 5 %.
    {
        PluginProcessor p;
        synchroniser (p);
        regler (p, "sons", 1.0f);
        regler (p, "accords", 8.0f);
        Reglages r;
        p.reglagesDuChef (r);
        const auto cat = catalogueDe (base, r, err);
        std::vector<double> debuts;
        double cumul = 0.0;
        for (const auto& x : cat.progressions)
        {
            debuts.push_back (cumul);
            cumul += x.part;
        }
        const auto trouver = [&] (const std::vector<std::string>& a)
        {
            for (size_t i = 0; i < cat.progressions.size(); ++i)
                if (cat.progressions[i].cases == a)
                    return static_cast<int> (i);
            return -1;
        };
        bool exacts = cat && cat.progressions.size() == 500;
        // Des positions dans la masse listee (etape AD : avec les reprises, la liste de 8 cases en quatre sons couvre moins
        // de masse qu'avant, environ 0,16 ; au-dela, c'est la queue).
        for (const double f : { 0.0, 0.2, 0.5, 0.8 })
        {
            const float x = static_cast<float> (std::floor (f * cumul * rangEchelle) / rangEchelle);
            regler (p, "rang", x);
            regler (p, "graine", 0.0f);
            synchroniser (p);
            const int i = trouver (accordsDuChoix (p.choixCourant()));
            exacts = exacts && i >= 0 && debuts[static_cast<size_t> (i)] <= x + 1.0e-9
                     && debuts[static_cast<size_t> (i)] + cat.progressions[static_cast<size_t> (i)].part > x - 1.0e-9
                     && accordsDe (p.chef().derniere()) == cat.progressions[static_cast<size_t> (i)].cases;
        }
        verifier (exacts, "rang : graine 0, la progression du curseur (segment qui contient la position), jouee telle quelle",
                  "masse " + juce::String (cumul, 3));

        int hors = 0, queue = 0, essais = 0;
        std::set<std::vector<std::string>> vues;
        for (const float x : { 0.2f, 0.98f })
        {
            regler (p, "rang", x);
            for (int g = 1; g <= 12; ++g)
            {
                regler (p, "graine", static_cast<float> (g * 37));
                synchroniser (p);
                const auto a = accordsDuChoix (p.choixCourant());
                vues.insert (a);
                const double bas = std::max (0.0, x - compost::fenetreRang), haut = std::min (1.0, x + compost::fenetreRang);
                const int i = trouver (a);
                ++essais;
                if (i >= 0)
                    hors += debuts[static_cast<size_t> (i)] <= haut && debuts[static_cast<size_t> (i)] + cat.progressions[static_cast<size_t> (i)].part >= bas ? 0 : 1;
                else
                {
                    ++queue;
                    hors += haut > cat.masse ? 0 : 1;
                }
                hors += accordsDe (p.chef().derniere()) == a ? 0 : 1;
            }
        }
        verifier (hors == 0 && queue > 0 && vues.size() > 4,
                  "rang : Nouvelle reste dans la fenetre du rang (plus ou moins 5 %), la queue pres du bout Rare",
                  juce::String (hors) + " hors, " + juce::String (queue) + " dans la queue, " + juce::String ((int) vues.size())
                      + " differentes sur " + juce::String (essais));

        // Meme rang, meme graine : meme progression (rendu deterministe).
        regler (p, "rang", 0.3f);
        regler (p, "graine", 4321.0f);
        synchroniser (p);
        const auto une = p.choixCourant();
        PluginProcessor autre;
        synchroniser (autre);
        regler (autre, "sons", 1.0f);
        regler (autre, "accords", 8.0f);
        regler (autre, "rang", 0.3f);
        regler (autre, "graine", 4321.0f);
        synchroniser (autre);
        verifier (accordsDuChoix (une) == accordsDuChoix (autre.choixCourant()) && memeTable (p.chef().derniere(), autre.chef().derniere()),
                  "rang : meme rang, meme graine, meme progression");

        // Fixer une case a l'accord qu'elle joue deja : rien d'autre ne bouge.
        const auto avant = accordsDuChoix (p.choixCourant());
        juce::String e;
        p.saisirCase (5, avant[5], e);
        synchroniser (p);
        verifier (accordsDuChoix (p.choixCourant()) == avant && accordsDe (p.chef().derniere()) == avant && p.casesSaisies()[5][0] != 0,
                  "rang : fixer une case a l'accord qu'elle joue garde la progression");
        p.saisirCase (5, "", e);

        // Sans liste (catalogue refuse : trop de combinaisons), le chef compose quand meme : le generateur au style
        // mesure, avec la graine. Depuis les styles (0.0.11) tous les styles ont une table et la liste se calcule : le
        // repli s'essaie avec une liste vide.
        {
            Reglages r;
            p.reglagesDuChef (r);
            r.choix = {};
            Choix c;
            std::string e2;
            const bool ok = choisirProgression (base, r, compost::Catalogue {}, c, e2);
            verifier (ok && c.rempli && ! accordDuChoix (c, 7).empty(),
                      "rang : sans liste, la progression se choisit quand meme (generateur au style mesure)", juce::String (e2));
        }
        regler (p, "poids_pop_rock", 0.0f);
        regler (p, "poids_jazz", 1.0f);
        regler (p, "gamme", 0.0f);
        synchroniser (p);
        const auto vue = p.chef().liste();
        const auto t = p.chef().derniere();
        verifier (p.chef().erreur().empty() && t.cases == 8 && t.gamme == 0 && p.choixCourant().rempli && vue != nullptr && vue->erreur.empty()
                      && vue->notee,
                  "rang : jazz, ionien, quatre sons, 8 accords : la liste se calcule et se note, la progression se compose",
                  decrire (t) + juce::String::fromUTF8 (vue != nullptr ? vue->erreur.c_str() : ""));
    }

    // 3. La liste dans l'interface : 500 lignes, choisir une ligne fixe ses accords et pose le curseur sur elle ; le
    // choix est range dans l'emplacement et dans l'etat.
    {
        PluginProcessor p;
        synchroniser (p);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        auto& liste = editeur->listeProgressions();
        const auto fin = juce::Time::getMillisecondCounter() + 20000;
        while (! liste.relever() && juce::Time::getMillisecondCounter() < fin)
            juce::Thread::sleep (10);
        Reglages r;
        p.reglagesDuChef (r);
        const auto cat = catalogueDe (base, r, err);
        const auto vue = p.chef().liste();
        bool memes = vue != nullptr && vue->lignes.size() == cat.progressions.size() && cat.complet()
                     && liste.nbLignes() == static_cast<int> (cat.progressions.size());
        for (size_t i = 0; memes && i < cat.progressions.size(); ++i)
            memes = vue->lignes[i].cases == cat.progressions[i].cases && vue->lignes[i].part == cat.progressions[i].part;
        verifier (memes && liste.ligneJouee() >= 0, "liste : le catalogue du moteur (4 cases en triades : toutes), la jouee reperee",
                  liste.texteLigne (0) + " | " + liste.texteLigne (1) + " | " + liste.texteLigne (liste.ligneJouee()));

        const bool choisie = liste.choisir (11);
        synchroniser (p);
        liste.relever();
        const auto& l = vue->lignes[11];
        const float rang = p.apvts.getRawParameterValue ("rang")->load();
        verifier (choisie && accordsDuChoix (p.choixCourant()) == l.cases && accordsDe (p.chef().derniere()) == l.cases
                      && liste.ligneJouee() == 11 && rang >= l.debut - 1.0e-3 && rang <= l.debut + l.part + 1.0e-3,
                  "liste : choisir la ligne 12 la joue, le curseur se pose sur elle", liste.texteLigne (11));

        // Emplacement 2 : une autre ligne ; retour a l'emplacement 1 : la ligne 12.
        regler (p, "emplacement", 2.0f);
        synchroniser (p);
        liste.choisir (3);
        synchroniser (p);
        regler (p, "emplacement", 1.0f);
        synchroniser (p);
        const bool un = accordsDe (p.chef().derniere()) == l.cases;
        regler (p, "emplacement", 2.0f);
        synchroniser (p);
        verifier (un && accordsDe (p.chef().derniere()) == vue->lignes[3].cases, "liste : chaque emplacement garde sa progression choisie");

        // Etat sauve puis relu ailleurs : la meme progression.
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        synchroniser (q);
        verifier (accordsDe (q.chef().derniere()) == vue->lignes[3].cases && memeTable (q.chef().derniere(), p.chef().derniere()),
                  "liste : la progression choisie revient avec l'etat");

        // Une case fixee au selecteur : la liste la respecte, et une ligne qui la contredit est refusee.
        juce::String e;
        p.saisirCase (1, "VI", e);
        synchroniser (p);
        const auto fin2 = juce::Time::getMillisecondCounter() + 20000;
        while (juce::Time::getMillisecondCounter() < fin2)
        {
            liste.relever();
            const auto v = p.chef().liste();
            if (v != nullptr && ! v->lignes.empty() && v->lignes[0].cases.size() > 1 && v->lignes[0].cases[1] == "VI")
                break;
            juce::Thread::sleep (10);
        }
        const auto v2 = p.chef().liste();
        bool respecte = v2 != nullptr && ! v2->lignes.empty();
        for (const auto& x : v2->lignes)
            respecte = respecte && x.cases[1] == "VI";
        verifier (respecte && accordsDe (p.chef().derniere())[1] == "VI" && ! p.choisirDansListe ({ "i", "iv", "i", "v" }),
                  "liste : une case fixee est dans chaque ligne, une progression qui la contredit est refusee");

        // Capture pour la revue (COMPOST_CAPTURE = dossier).
        if (const auto dossier = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {}); dossier.isNotEmpty())
        {
            p.saisirCase (1, "", e);
            regler (p, "emplacement", 1.0f);
            synchroniser (p);
            liste.relever();
            liste.preselectionner (14);
            p.vuCase = 2;
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f = juce::File (dossier).getChildFile ("compost-rang.png");
            f.deleteFile();
            juce::FileOutputStream out (f);
            juce::PNGImageFormat().writeImageToStream (img, out);
            p.vuCase = -1;

            // Taille minimale, cas lourd : fx-mineur-plus en quatre sons, 8 accords (liste tronquee a 500, queue).
            regler (p, "gamme", static_cast<float> (nbModes - 1));
            regler (p, "sons", 1.0f);
            regler (p, "accords", 8.0f);
            regler (p, "rang", 0.3f);
            synchroniser (p);
            const auto fin3 = juce::Time::getMillisecondCounter() + 20000;
            while (juce::Time::getMillisecondCounter() < fin3)
            {
                liste.relever();
                const auto v = p.chef().liste();
                if (v != nullptr && v->contexte.accords == 8 && v->contexte.sons == 4 && liste.nbLignes() == 500)
                    break;
                juce::Thread::sleep (10);
            }
            liste.relever();
            verifier (liste.ligneJouee() >= 0, "liste : fx-mineur-plus, 8 cases en quatre sons, la jouee reperee",
                      juce::String (liste.ligneJouee()) + " " + liste.texteLigne (juce::jmax (0, liste.ligneJouee())));
            ed->setSize (PluginEditor::largeurMin, PluginEditor::hauteurMin);
            const auto petite = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f2 = juce::File (dossier).getChildFile ("compost-rang-min.png");
            f2.deleteFile();
            juce::FileOutputStream out2 (f2);
            juce::PNGImageFormat().writeImageToStream (petite, out2);
        }
        p.editorBeingDeleted (ed.get());
    }

    // 4. Ecouter une ligne : ses accords l'un apres l'autre, 0,6 s chacun, a l'arret, sans allocation ni note pendue.
    {
        Banc b;
        b.tete.lecture = false; // a l'arret : seule l'ecoute sonne
        b.regler ("sortie", 1.0f);
        b.plugin->chef().attendre (20000);
        const std::vector<std::string> suite { "i", "VI", "III", "VII" };
        const bool lue = b.plugin->ecouterProgression (suite);
        sonde::compte = 0;
        b.secondes (3.0);
        const long allocations = sonde::compte.load();
        std::vector<juce::int64> attaques;
        for (const auto& ev : b.evenements)
            if (ev.on && (attaques.empty() || ev.echantillon != attaques.back()))
                attaques.push_back (ev.echantillon);
        bool cadence = attaques.size() == 4;
        for (size_t k = 0; cadence && k < attaques.size(); ++k)
            cadence = std::llabs (attaques[k] - static_cast<juce::int64> (std::llround (k * PluginProcessor::dureeEcouteAccord * 48000.0))) <= 1;
        verifier (lue && cadence && b.tenues() == 0 && incoherences (b) == 0
                      && allocations == 0 && ! b.plugin->ecouterProgression ({ "i", "pas un accord" }),
                  "liste : ecouter une ligne, quatre accords a 0,6 s, rien ne pend, aucune allocation",
                  [&] { juce::String t; for (auto a : attaques) t << a << " "; return t; }() + juce::String (allocations) + " allocations");
    }
}

/** Etape H (cadrage du catalogue, section 3 et etape 4) : les styles peses, leurs scores, le filtre de la liste. */
void stylesH()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    const auto regler = [] (PluginProcessor& p, const char* id, float v)
    {
        auto* q = p.apvts.getParameter (id);
        q->setValueNotifyingHost (q->convertTo0to1 (v));
    };
    const auto synchroniser = [] (PluginProcessor& p)
    {
        for (int i = 0; i < 3; ++i)
        {
            p.synchroniserEmplacement();
            p.chef().attendre (20000);
        }
    };
    const auto accordsDe = [] (const Table& t)
    {
        std::vector<std::string> a;
        for (int k = 0; k < t.accords && k < t.cases; ++k)
            a.emplace_back (t.chiffrages[k]);
        return a;
    };

    // 1. Pop rock pese seul redonne le modele d'avant : memes tables que le profil rock-pop-folk sans ponderation.
    {
        bool memes = true;
        for (int sons : { 3, 4 })
            for (int gamme : { 0, 5 })
            {
                Reglages r;
                r.sons = sons;
                r.gamme = gamme;
                r.accords = 6;
                r.graine = 12;
                Table a, b, c;
                auto ancien = r;
                ancien.styleAncien = true; // "style" rock-pop-folk, sans "styles"
                auto tiers = r;
                tiers.poids = { 30, 0, 0, 0, 0, 0, 0 };
                memes = memes && composerTable (base, r, a, err) && composerTable (base, ancien, b, err) && composerTable (base, tiers, c, err)
                        && memeTable (a, c); // etape AD : "ancien" (b) compose aussi, mais sans cadence ni reprise (le calcul d'avant)
            }
        const auto texte = recetteDe (base, Reglages {}, err);
        verifier (memes && texte.find ("\"styles\": { \"rock-pop-folk\": 1 }") != std::string::npos,
                  "styles : pop rock pese seul (a 100 % ou a 30 %) = les tables d'avant", juce::String (texte));
        Reglages vide;
        vide.poids = {};
        verifier (recetteDe (base, vide, err).empty() && ! err.empty(), "styles : tous les poids nuls, refuse avec un message");
    }

    // 2. Un etat 0.0.10 (version 5) : le style d'alors devient des poids, la progression choisie reste.
    {
        PluginProcessor a;
        synchroniser (a);
        regler (a, "style", 2.0f); // Jazz/Funk/Hip-hop, muet depuis 0.0.11
        regler (a, "sons", 1.0f);
        regler (a, "accords", 5.0f);
        synchroniser (a);
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        xml->setAttribute ("version_etat", 5);
        xml->removeAttribute ("filtre_style");
        for (auto* enfant = xml->getFirstChildElement(); enfant != nullptr;)
        {
            auto* suivant = enfant->getNextElement();
            if (enfant->getStringAttribute ("id").startsWith ("poids_"))
                xml->removeChildElement (enfant, true);
            enfant = suivant;
        }
        if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
            for (auto* e : tous->getChildIterator())
                for (int k = 0; k < nbStylesPeses; ++k)
                    e->removeAttribute (idsPoids[k]);
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        PluginProcessor q;
        q.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        synchroniser (q);
        Reglages r;
        q.reglagesDuChef (r);
        verifier (r.poids == Poids { 0, 100, 0, 0, 0, 35, 0 } && accordsDe (q.chef().derniere()) == accordsDe (a.chef().derniere())
                      && memeTable (q.chef().derniere(), a.chef().derniere()) && q.filtreStyle.load() == -1,
                  "styles : un etat 0.0.10 jazz funk hip-hop devient jazz et un peu de soul et funk, meme progression",
                  decrire (q.chef().derniere()) + "/ " + decrire (a.chef().derniere()));
        // L'emplacement aussi.
        regler (q, "emplacement", 1.0f);
        synchroniser (q);
        q.reglagesDuChef (r);
        verifier (r.poids == Poids { 0, 100, 0, 0, 0, 35, 0 }, "styles : l'emplacement d'un etat 0.0.10 recoit les memes poids");
    }

    // 3. La liste notee et filtree : le filtre ne garde que les lignes courantes dans le style, il revient avec l'etat.
    {
        PluginProcessor p;
        regler (p, "gamme", 0.0f); // ionien
        regler (p, "sons", 1.0f);
        synchroniser (p);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        auto& liste = editeur->listeProgressions();
        const auto fin = juce::Time::getMillisecondCounter() + 20000;
        while (! liste.relever() && juce::Time::getMillisecondCounter() < fin)
            juce::Thread::sleep (10);
        const auto vue = p.chef().liste();
        bool notes = vue != nullptr && vue->notee && ! vue->lignes.empty();
        for (size_t i = 0; notes && i < vue->lignes.size(); ++i)
        {
            float somme = 0.0f;
            for (float x : vue->lignes[i].scores)
                somme += x;
            notes = std::abs (somme / static_cast<float> (nbStylesPeses) - 1.0f) < 1.0e-3f;
        }
        verifier (notes && liste.nbMontrees() == liste.nbLignes(), "liste : chaque ligne notee dans les douze styles (moyenne 1), toutes montrees");

        p.filtreStyle = 1; // jazz
        liste.relever();
        bool filtrees = liste.nbMontrees() > 0 && liste.nbMontrees() < liste.nbLignes();
        int vues = 0;
        for (size_t i = 0; vue != nullptr && i < vue->lignes.size(); ++i)
            if (vue->lignes[i].scores[1] >= 1.0f)
                ++vues;
        filtrees = filtrees && vues == liste.nbMontrees();
        verifier (filtrees, "liste : filtre jazz, seulement les lignes de score jazz >= 1",
                  juce::String (liste.nbMontrees()) + " sur " + juce::String (liste.nbLignes()));

        // Choisir une ligne filtree la joue (le rang dans la liste entiere ne change pas).
        int premiere = -1;
        for (size_t i = 0; vue != nullptr && i < vue->lignes.size() && premiere < 0; ++i)
            if (vue->lignes[i].scores[1] >= 1.0f)
                premiere = static_cast<int> (i);
        const bool choisie = premiere >= 0 && liste.choisir (premiere);
        synchroniser (p);
        liste.relever();
        verifier (choisie && accordsDe (p.chef().derniere()) == vue->lignes[static_cast<size_t> (premiere)].cases
                      && liste.ligneJouee() == premiere,
                  "liste : une ligne choisie dans le filtre se joue", liste.texteLigne (premiere));

        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        verifier (q.filtreStyle.load() == 1, "liste : le filtre revient avec l'etat");

        // Familles de fonctions (etape I, regles famille-...) : chaque ligne porte ses familles, le filtre par famille
        // garde exactement les lignes qui la portent, s'ajoute au filtre par style et revient avec l'etat.
        {
            const int plagale = compost::familleDe ("famille-cadence-plagale");
            p.filtreStyle = -1;
            p.filtreFamille = plagale;
            liste.relever();
            int avecPlagale = 0, avecStyleEtPlagale = 0;
            for (size_t i = 0; vue != nullptr && i < vue->lignes.size(); ++i)
                if ((vue->lignes[i].familles & (1u << plagale)) != 0)
                {
                    ++avecPlagale;
                    if (vue->lignes[i].scores[1] >= 1.0f)
                        ++avecStyleEtPlagale;
                }
            const int premiereMontree = liste.ligneDeMontree (0);
            verifier (vue != nullptr && vue->familles && avecPlagale > 0 && avecPlagale < liste.nbLignes()
                          && liste.nbMontrees() == avecPlagale && liste.texteLigne (premiereMontree).contains ("plagale"),
                      "liste : filtre par famille (plagale), seulement les lignes qui la portent",
                      juce::String (liste.nbMontrees()) + " sur " + juce::String (liste.nbLignes()) + " ; "
                          + liste.texteLigne (premiereMontree));
            int sansFamille = 0;
            for (size_t i = 0; vue != nullptr && i < vue->lignes.size(); ++i)
                sansFamille += vue->lignes[i].familles == 0 ? 1 : 0;
            verifier (vue != nullptr && sansFamille < liste.nbLignes() / 2, "liste : la plupart des lignes portent une famille",
                      juce::String (sansFamille) + " sans famille");
            p.filtreStyle = 1;
            liste.relever();
            verifier (liste.nbMontrees() == avecStyleEtPlagale, "liste : filtres style et famille ensemble",
                      juce::String (liste.nbMontrees()) + " / " + juce::String (avecStyleEtPlagale));
            juce::MemoryBlock bloc2;
            p.getStateInformation (bloc2);
            PluginProcessor r;
            r.setStateInformation (bloc2.getData(), static_cast<int> (bloc2.getSize()));
            verifier (r.filtreFamille.load() == plagale && r.filtreStyle.load() == 1, "liste : le filtre par famille revient avec l'etat");
            // Un etat sans "filtre_famille" (0.0.11) : toutes les familles.
            if (auto xml = juce::AudioProcessor::getXmlFromBinary (bloc2.getData(), static_cast<int> (bloc2.getSize())))
            {
                xml->removeAttribute ("filtre_famille");
                juce::MemoryBlock ancien;
                juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
                PluginProcessor s;
                s.setStateInformation (ancien.getData(), static_cast<int> (ancien.getSize()));
                verifier (s.filtreFamille.load() == -1, "liste : un etat 0.0.11 montre toutes les familles");
            }
            p.filtreFamille = -1;
            liste.relever();
        }

        // Un style principal et un peu d'un autre : la liste se recalcule avec le melange.
        regler (p, "poids_pop_rock", 0.0f);
        regler (p, "poids_jazz", 1.0f);
        regler (p, "poids_latin", 0.35f);
        synchroniser (p);
        const auto fin2 = juce::Time::getMillisecondCounter() + 20000;
        while (juce::Time::getMillisecondCounter() < fin2)
        {
            liste.relever();
            const auto v = p.chef().liste();
            if (v != nullptr && v->contexte.poids == proportions (Poids { 0, 100, 0, 35, 0, 0, 0 }))
                break;
            juce::Thread::sleep (10);
        }
        const auto melange = p.chef().liste();
        verifier (melange != nullptr && melange->contexte.poids == proportions (Poids { 0, 100, 0, 35, 0, 0, 0 }) && melange->erreur.empty()
                      && melange->lignes.size() == 500 && p.chef().erreur().empty(),
                  "liste : jazz et un peu de latin, la liste se recalcule (500 lignes)");

        if (const auto dossier = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {}); dossier.isNotEmpty())
        {
            editeur->releverStyles();
            liste.relever();
            liste.preselectionner (liste.ligneDeMontree (2));
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f = juce::File (dossier).getChildFile ("compost-styles.png");
            f.deleteFile();
            juce::FileOutputStream out (f);
            juce::PNGImageFormat().writeImageToStream (img, out);

            // Etape I : toutes les lignes avec leurs familles, puis l'entree par famille (ii V I) sans filtre de style.
            p.filtreStyle = -1;
            p.filtreFamille = -1;
            liste.relever();
            const auto toutes = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f2 = juce::File (dossier).getChildFile ("compost-familles-liste.png");
            f2.deleteFile();
            juce::FileOutputStream out2 (f2);
            juce::PNGImageFormat().writeImageToStream (toutes, out2);
            p.filtreFamille = compost::familleDe ("famille-ii-v-i");
            liste.relever();
            liste.preselectionner (liste.ligneDeMontree (1));
            const auto iiVI = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f3 = juce::File (dossier).getChildFile ("compost-familles.png");
            f3.deleteFile();
            juce::FileOutputStream out3 (f3);
            juce::PNGImageFormat().writeImageToStream (iiVI, out3);
        }
        p.editorBeingDeleted (ed.get());
    }
}

//==============================================================================
// Etape K2 : cinq styles tires de Chordonomicon (electro, hip-hop, reggae, metal, punk), poids ajoutes en fin de liste.
// Un etat d'avant (sans ces poids) se relit a l'identique ; un style seul compose et sort dans la recette ; les poids
// et le filtre reviennent avec l'etat et les emplacements.
void stylesK2()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    const auto regler = [] (PluginProcessor& p, const char* id, float v)
    {
        auto* q = p.apvts.getParameter (id);
        q->setValueNotifyingHost (q->convertTo0to1 (v));
    };
    const auto synchroniser = [] (PluginProcessor& p)
    {
        for (int i = 0; i < 3; ++i)
        {
            p.synchroniserEmplacement();
            p.chef().attendre (20000);
        }
    };
    const char* const nouveaux[] = { "poids_electro", "poids_hip_hop", "poids_reggae", "poids_metal", "poids_punk" };
    const char* const profils[] = { "style-electro", "style-hip-hop", "style-reggae", "style-metal", "style-punk" };

    // Les cinq a leur place : rangs 7 a 11, reglages et emplacements (rangs 18 a 22), table de Chordonomicon.
    {
        bool places = nbStylesPeses == 12;
        for (int k = 0; k < 5; ++k)
        {
            const auto* pr = base.profil (profils[k]);
            places = places && std::string (stylesPeses[7 + k]) == profils[k] && std::string (idsPoids[7 + k]) == nouveaux[k]
                     && std::string (PluginProcessor::idsEmplacement[18 + k]) == nouveaux[k] && pr != nullptr
                     && pr->tables.size() == 1 && pr->tables[0].rfind ("table-chordonomicon-", 0) == 0;
        }
        verifier (places, "K2 : cinq styles de Chordonomicon en fin de liste, un poids chacun, ranges dans les emplacements");
    }

    // Les cinq nouveaux reglages sont les derniers de l'hote : les rangs des reglages d'avant (port_virtuel compris) ne
    // bougent pas (le device Max et un hote qui designe un reglage par son rang le retrouvent).
    {
        PluginProcessor p;
        const auto& params = p.getParameters();
        const auto rangDe = [&] (const char* id)
        {
            for (int i = 0; i < params.size(); ++i)
                if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (params[i]); r != nullptr && r->getParameterID() == id)
                    return i;
            return -1;
        };
        // Rangs figes (comptes depuis 0) : port_virtuel 26, puis les cinq poids 27 a 31 ; l'etape N ajoute ses reglages apres.
        bool fin = rangDe ("port_virtuel") == 26 && rangDe ("mode") == 0 && rangDe ("role") == 1 && rangDe ("partie") == 32;
        for (int k = 0; k < 5; ++k)
            fin = fin && rangDe (nouveaux[k]) == 27 + k;
        verifier (fin, "K2 : les cinq poids nouveaux en fin de liste des reglages, les rangs d'avant inchanges",
                  juce::String (rangDe ("port_virtuel")) + " / " + juce::String (params.size()));
    }

    // Chaque nouveau style seul compose, en triades et en quatre sons, et sort seul dans la recette.
    {
        bool composes = true;
        juce::String rate;
        for (int k = 7; k < 12; ++k)
            for (int sons : { 3, 4 })
            {
                Reglages r;
                r.poids = {};
                r.poids[static_cast<size_t> (k)] = 100;
                r.sons = sons;
                Table tb;
                const auto texte = recetteDe (base, r, err);
                if (! composerTable (base, r, tb, err)
                    || texte.find (std::string ("\"styles\": { \"") + stylesPeses[k] + "\": 1 }") == std::string::npos)
                {
                    composes = false;
                    rate << stylesPeses[k] << " " << sons << " : " << juce::String (err) << " ; ";
                }
            }
        verifier (composes, "K2 : chaque style de Chordonomicon seul compose et sort dans la recette", rate);
    }

    // Un etat 0.0.13 (version 6, sans les cinq poids) : ils valent 0, la progression et l'emplacement ne changent pas.
    {
        PluginProcessor a;
        regler (a, "poids_pop_rock", 0.0f);
        regler (a, "poids_jazz", 1.0f);
        regler (a, "poids_soul_funk", 0.35f);
        regler (a, "sons", 1.0f);
        synchroniser (a);
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        for (auto* enfant = xml->getFirstChildElement(); enfant != nullptr;)
        {
            auto* suivant = enfant->getNextElement();
            for (const char* id : nouveaux)
                if (enfant->getStringAttribute ("id") == id)
                {
                    xml->removeChildElement (enfant, true);
                    break;
                }
            enfant = suivant;
        }
        if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
            for (auto* e : tous->getChildIterator())
                for (const char* id : nouveaux)
                    e->removeAttribute (id);
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        PluginProcessor q;
        q.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        synchroniser (q);
        Reglages r;
        q.reglagesDuChef (r);
        const Poids attendu { 0, 100, 0, 0, 0, 35, 0, 0, 0, 0, 0, 0 };
        bool nuls = true;
        for (const char* id : nouveaux)
            nuls = nuls && q.apvts.getRawParameterValue (id)->load() == 0.0f;
        const auto ta = a.chef().derniere(), tq = q.chef().derniere();
        bool memes = ta.accords == tq.accords;
        for (int i = 0; memes && i < ta.accords; ++i)
            memes = std::string (ta.chiffrages[i]) == tq.chiffrages[i];
        verifier (nuls && r.poids == attendu && memes, "K2 : un etat 0.0.13 se relit, nouveaux poids a 0, meme progression");
        regler (q, "emplacement", 1.0f);
        synchroniser (q);
        q.reglagesDuChef (r);
        verifier (r.poids == attendu, "K2 : l'emplacement d'un etat 0.0.13 garde ses poids, les nouveaux a 0");
    }

    // Metal et un peu de punk : poids et filtre (punk, rang 11) gardes dans l'etat et dans l'emplacement.
    {
        PluginProcessor a;
        regler (a, "poids_pop_rock", 0.0f);
        regler (a, "poids_metal", 1.0f);
        regler (a, "poids_punk", 0.35f);
        a.filtreStyle = 11;
        synchroniser (a);
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        synchroniser (q);
        Reglages r;
        q.reglagesDuChef (r);
        const Poids attendu { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 35 };
        verifier (r.poids == attendu && q.filtreStyle.load() == 11 && q.chef().erreur().empty(),
                  "K2 : metal et un peu de punk, filtre punk, rendus par l'etat");
        regler (q, "emplacement", 2.0f);
        synchroniser (q);
        regler (q, "poids_metal", 0.0f);
        regler (q, "poids_pop_rock", 1.0f);
        synchroniser (q);
        regler (q, "emplacement", 1.0f);
        synchroniser (q);
        q.reglagesDuChef (r);
        verifier (r.poids == attendu, "K2 : l'emplacement garde metal et un peu de punk");
    }

    // La liste en metal (et un peu de punk), filtre Metal : notee dans les douze styles ; capture si demandee.
    {
        PluginProcessor p;
        regler (p, "gamme", 5.0f); // eolien
        regler (p, "poids_pop_rock", 0.0f);
        regler (p, "poids_metal", 1.0f);
        regler (p, "poids_punk", 0.35f);
        synchroniser (p);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        auto& liste = editeur->listeProgressions();
        const auto fin = juce::Time::getMillisecondCounter() + 20000;
        while (juce::Time::getMillisecondCounter() < fin)
        {
            liste.relever();
            const auto v = p.chef().liste();
            if (v != nullptr && v->notee && v->contexte.poids == proportions (Poids { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 35 }))
                break;
            juce::Thread::sleep (10);
        }
        p.filtreStyle = 10; // metal
        liste.relever();
        const auto vue = p.chef().liste();
        verifier (vue != nullptr && vue->notee && ! vue->lignes.empty() && liste.nbMontrees() > 0
                      && liste.nbMontrees() < liste.nbLignes(),
                  "K2 : metal et un peu de punk, liste notee, filtre Metal",
                  juce::String (liste.nbMontrees()) + " sur " + juce::String (liste.nbLignes()));
        if (const auto dossier = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {}); dossier.isNotEmpty())
        {
            editeur->releverStyles();
            liste.relever();
            liste.preselectionner (liste.ligneDeMontree (0));
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f = juce::File (dossier).getChildFile ("compost-styles-k2.png");
            f.deleteFile();
            juce::FileOutputStream out (f);
            juce::PNGImageFormat().writeImageToStream (img, out);
        }
        p.editorBeingDeleted (ed.get());
    }
}

//==============================================================================
// Etape J (cadrage du catalogue, section 6, option D) : l'option port MIDI virtuel. Coupee par defaut ; rien d'ouvert
// sans port choisi ; aucune allocation dans processBlock quand elle est allumee ; le port choisi est garde dans l'etat ;
// la file du fil audio ne bloque jamais (pleine : evenements perdus et comptes).
struct Recepteur final : juce::MidiInputCallback
{
    std::atomic<int> on { 0 }, off { 0 };
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m) override
    {
        if (m.isNoteOn())
            ++on;
        else if (m.isNoteOff())
            ++off;
    }
};

void portJ()
{
    const auto attendreEtat = [] (PortVirtuel& port, PortVirtuel::Etat voulu)
    {
        for (int i = 0; i < 300 && port.etat() != voulu; ++i)
            juce::Thread::sleep (10);
        return port.etat() == voulu;
    };

    {
        PluginProcessor p;
        auto* param = p.apvts.getParameter ("port_virtuel");
        verifier (param != nullptr && param->getValue() < 0.5f && p.portVirtuel.etat() == PortVirtuel::Etat::coupe
                      && p.portVirtuel.nomChoisi().isEmpty(),
                  "port : option coupee par defaut, aucun port choisi");
    }

    // Allumee sans port : le fil d'envoi tourne, n'ouvre rien, le dit ; la lecture ne fait aucune allocation.
    {
        Banc b;
        b.regler ("sortie", 1.0f);
        b.regler ("port_virtuel", 1.0f);
        b.plugin->portVirtuel.suivre (true);
        b.plugin->chef().attendre (20000);
        b.secondes (0.2);
        const long avant = sonde::compte.load();
        b.secondes (3.0);
        const long n = sonde::compte.load() - avant;
        verifier (attendreEtat (b.plugin->portVirtuel, PortVirtuel::Etat::sansPort), "port : allume sans port choisi, rien d'ouvert");
       #if COMPOST_SONDE
        verifier (n == 0, "port : aucune allocation dans processBlock, option allumee", juce::String (n) + " allocation(s)");
       #else
        juce::ignoreUnused (n);
        verifier (true, "port : allocations non mesurees sur ce systeme (glibc seulement)");
       #endif
        verifier (! b.evenements.empty(), "port : l hote recoit toujours la sortie");

        b.plugin->portVirtuel.choisir ("Port Compost qui n'existe pas");
        verifier (attendreEtat (b.plugin->portVirtuel, PortVirtuel::Etat::absent), "port : port absent du systeme, dit et rien ne casse");
        b.secondes (0.5);
        b.regler ("port_virtuel", 0.0f);
        b.plugin->portVirtuel.suivre (false); // la minuterie du processeur le fait 20 fois par seconde
        b.secondes (0.1);
        verifier (attendreEtat (b.plugin->portVirtuel, PortVirtuel::Etat::coupe), "port : recoupe par son reglage");
    }

    // Etat : le nom du port revient ; un etat d'avant 0.0.13 (sans port_nom ni port_virtuel) donne l'option coupee.
    {
        PluginProcessor a;
        a.portVirtuel.choisir (juce::String::fromUTF8 ("Bouclage Compost é"));
        a.apvts.getParameter ("port_virtuel")->setValueNotifyingHost (1.0f);
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        PluginProcessor b;
        b.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        verifier (b.portVirtuel.nomChoisi() == juce::String::fromUTF8 ("Bouclage Compost é")
                      && b.apvts.getRawParameterValue ("port_virtuel")->load() > 0.5f,
                  "port : nom du port et reglage gardes dans l'etat");

        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        xml->removeAttribute ("port_nom");
        for (auto* enfant : xml->getChildIterator())
            if (enfant->getStringAttribute ("id") == "port_virtuel")
            {
                xml->removeChildElement (enfant, true);
                break;
            }
        juce::MemoryBlock ancien;
        juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
        b.setStateInformation (ancien.getData(), static_cast<int> (ancien.getSize()));
        verifier (b.portVirtuel.nomChoisi().isEmpty() && b.apvts.getRawParameterValue ("port_virtuel")->load() < 0.5f,
                  "port : etat d'avant 0.0.13, option coupee");
    }

    // File pleine (fil d'envoi pas lance) : le fil audio ne bloque pas, les attaques en trop sont comptees, les 255
    // dernieres places restent aux note-off.
    {
        PortVirtuel port;
        juce::MidiBuffer attaques, fins;
        for (int i = 0; i < 5000; ++i)
            attaques.addEvent (juce::MidiMessage::noteOn (1, 60, static_cast<juce::uint8> (90)), i % 512);
        for (int i = 0; i < 200; ++i)
            fins.addEvent (juce::MidiMessage::noteOff (1, 60), i);
        port.pousser (attaques, 48000.0, true);
        const auto perdusAttaques = port.perdus();
        port.pousser (fins, 48000.0, true);
        verifier (perdusAttaques == 5000 - (4095 - 255) && port.perdus() == perdusAttaques,
                  "port : file pleine, rien de bloque, attaques perdues comptees, note-off gardes",
                  juce::String (static_cast<int> (perdusAttaques)) + " / " + juce::String (static_cast<int> (port.perdus())));
    }

    // Export hors temps reel : rien ne part sur le port. Fil d'envoi pas lance : ce qui serait pousse resterait en file.
    {
        Banc b;
        b.regler ("sortie", 1.0f);
        b.regler ("port_virtuel", 1.0f);
        b.plugin->chef().attendre (20000);
        b.plugin->setNonRealtime (true);
        b.secondes (8.0);
        const int horsTempsReel = b.plugin->portVirtuel.enAttente();
        b.plugin->setNonRealtime (false);
        b.secondes (8.0);
        verifier (horsTempsReel == 0 && b.plugin->portVirtuel.enAttente() > 0, "port : export hors temps reel, rien sur le port ; en lecture, si",
                  juce::String (horsTempsReel) + " / " + juce::String (b.plugin->portVirtuel.enAttente()));
    }

    // Bout a bout, si le systeme le permet (ALSA sous Linux, CoreMIDI sous macOS) : un port d'entree virtuel cree par le
    // test, Compost y envoie, chaque note-on a son note-off. Sous Windows, JUCE ne cree pas de port : non teste ici.
    {
        Recepteur recepteur;
        auto entree = juce::MidiInput::createNewDevice ("Compost essai J", &recepteur);
        bool trouve = false;
        if (entree != nullptr)
        {
            entree->start();
            juce::Thread::sleep (100);
            trouve = PortVirtuel::portsDisponibles().contains ("Compost essai J");
        }
        if (! trouve)
            verifier (true, "port : bout a bout non teste (pas de port virtuel sur ce systeme)");
        else
        {
            Banc b;
            b.regler ("sortie", 1.0f);
            b.regler ("port_virtuel", 1.0f);
            b.plugin->portVirtuel.choisir ("Compost essai J");
            b.plugin->portVirtuel.suivre (true);
            const bool ouvert = attendreEtat (b.plugin->portVirtuel, PortVirtuel::Etat::ouvert);
            b.plugin->chef().attendre (20000);
            // Au rythme du temps reel (le fil d'envoi date les evenements a l'horloge) : 2 s de lecture.
            for (int i = 0; i < 2 * 48000 / 512; ++i)
            {
                b.bloc();
                juce::Thread::sleep (10);
            }
            b.tete.lecture = false;
            b.secondes (0.1);
            juce::Thread::sleep (300);
            verifier (ouvert && recepteur.on.load() > 0 && recepteur.on.load() == recepteur.off.load(),
                      "port : bout a bout, les notes arrivent et chaque note-on a son note-off",
                      juce::String (recepteur.on.load()) + " on, " + juce::String (recepteur.off.load()) + " off");
            entree->stop();
        }
    }
}


//==============================================================================
// Etape N (paliers/PALIER-3.md) : basse et arpeges dans le plugin.
using Notes = std::vector<std::pair<juce::int64, int>>; // (echantillon, hauteur) des note-on

Notes notesOn (const Banc& b, int canal)
{
    Notes n;
    for (const auto& e : b.evenements)
        if (e.on && e.canal == canal)
            n.push_back ({ e.echantillon, e.hauteur });
    return n;
}

int autresCanaux (const Banc& b, int canal)
{
    int n = 0;
    for (const auto& e : b.evenements)
        n += e.canal != canal ? 1 : 0;
    return n;
}

/** Les note-on attendus d'une ligne de la table, du debut jusqu'a "noires" (exclues). */
Notes attendusLigne (const Banc& b, const compost_plugin::Table& t, int partie, double noires)
{
    Notes n;
    for (const auto& x : compost_plugin::notesDeLigne (t, partie, 4.0, 16))
        if (x.debut < noires - 1.0e-9)
            n.push_back ({ frontiere (b, x.debut), x.hauteur });
    return n;
}

/** Le texte d'une recette avec une section "roles" ajoutee (avant "voix"). */
std::string avecRoles (std::string recette, const std::string& roles)
{
    const auto i = recette.find ("  \"voix\"");
    if (i != std::string::npos)
        recette.insert (i, "  \"roles\": " + roles + ",\n");
    return recette;
}

void etapeN()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();

    // Le reglage "partie" : quatre roles, 33e reglage (le device Max le designe par son rang), "role" garde.
    {
        PluginProcessor p;
        const auto& params = p.getParameters();
        auto* partie = params.size() > 32 ? dynamic_cast<juce::RangedAudioParameter*> (params[32]) : nullptr;
        verifier (partie != nullptr && partie->getParameterID() == "partie" && PluginProcessor::nomsDesParties().size() == nbParties
                      && p.apvts.getParameter ("role") != nullptr && juce::roundToInt (p.apvts.getRawParameterValue ("partie")->load()) == partieAccords,
                  "etape N : reglage partie (33e, quatre roles, Accords par defaut), role garde");
        bool sansEcart = true;
        for (int k = 0; k < nbParties; ++k)
            sansEcart = sansEcart && std::abs (partie->convertTo0to1 (static_cast<float> (k)) - static_cast<float> (k) / (nbParties - 1)) < 1.0e-6f;
        verifier (sansEcart, "etape N : partie k = valeur normalisee k / 3 (menu Role du device Max)");
        bool idsRoles = true;
        for (const char* id : { "basse_jeu", "basse_approche", "arpege_ordre", "arpege_vitesse", "arpege_octaves", "arpege_gate", "arpege_redemarrage" })
        {
            bool trouve = false;
            for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
                trouve = trouve || std::string (PluginProcessor::idsEmplacement[k]) == id;
            idsRoles = idsRoles && trouve;
        }
        verifier (idsRoles, "etape N : les reglages des roles sont ranges dans les emplacements");
    }

    // "role" (ancien device, automation d'un Set 0.1.0) et "partie" se suivent.
    {
        Banc b;
        const auto lire = [&] (const char* id) { return juce::roundToInt (b.plugin->apvts.getRawParameterValue (id)->load()); };
        b.regler ("role", 0.0f);
        const bool a = lire ("partie") == partieBasse;
        b.regler ("partie", static_cast<float> (partieArpege));
        const bool c = lire ("role") == 0 && lire ("partie") == partieArpege;
        b.regler ("partie", static_cast<float> (partieAccords));
        const bool d = lire ("role") == 1;
        b.regler ("partie", static_cast<float> (partieMelodie));
        b.regler ("role", 0.0f);
        const bool e = lire ("partie") == partieBasse;
        verifier (a && c && d && e, "etape N : role et partie se suivent (role -> partie ; partie Basse ou Accords -> role)");
    }

    // Un Set 0.1.0 rouvert sonne pareil : etat 6 sans "partie" ni reglages des roles. Partie = role, basse "Suivre le
    // motif", memes notes aux memes echantillons qu'une instance neuve reglee pareil.
    for (const float role : { 0.0f, 1.0f })
    {
        juce::MemoryBlock vieux;
        {
            PluginProcessor p;
            p.apvts.getParameter ("role")->setValueNotifyingHost (role);
            p.apvts.getParameter ("partie")->setValueNotifyingHost (p.apvts.getParameter ("partie")->convertTo0to1 (role));
            p.apvts.getParameter ("motif")->setValueNotifyingHost (p.apvts.getParameter ("motif")->convertTo0to1 (5.0f));
            reglagesDAvantY (p); // un Set 0.1.0 : un accord par mesure
            juce::MemoryBlock bloc;
            p.getStateInformation (bloc);
            auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
            xml->setAttribute ("version_etat", 6);
            for (const char* id : { "partie", "basse_jeu", "basse_approche", "arpege_ordre", "arpege_vitesse", "arpege_octaves", "arpege_gate", "arpege_redemarrage" })
                if (auto* e = xml->getChildByAttribute ("id", id))
                    xml->removeChildElement (e, true);
            if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
                for (auto* e : tous->getChildIterator())
                    for (const char* id : { "basse_jeu", "basse_approche", "arpege_ordre", "arpege_vitesse", "arpege_octaves", "arpege_gate", "arpege_redemarrage" })
                        e->removeAttribute (id);
            juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        }
        Banc neuf, rouvert;
        neuf.regler ("partie", role);
        neuf.regler ("motif", 5.0f);
        rouvert.plugin->setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        rouvert.plugin->synchroniserEmplacement();
        rouvert.plugin->synchroniserPartie();
        neuf.plugin->chef().attendre (20000);
        rouvert.plugin->chef().attendre (20000);
        neuf.secondes (8.0);
        rouvert.secondes (8.0);
        const auto lire = [&] (const char* id) { return juce::roundToInt (rouvert.plugin->apvts.getRawParameterValue (id)->load()); };
        verifier (lire ("partie") == juce::roundToInt (role) && lire ("basse_jeu") == 0 && ! neuf.evenements.empty()
                      && neuf.evenements == rouvert.evenements && rouvert.plugin->chef().derniere().nbBasse == 0,
                  role < 0.5f ? "etape N : etat 0.1.0 (Basse) rouvert, partie Basse, basse du 0.1, memes notes"
                              : "etape N : etat 0.1.0 (Accords) rouvert, partie Accords, memes notes",
                  juce::String (static_cast<int> (neuf.evenements.size())) + " / " + juce::String (static_cast<int> (rouvert.evenements.size())) + " evenements");
    }

    // La table : lignes calculees par le moteur sur le fil du chef, memes notes que la recette avec "roles".
    {
        Reglages r;
        r.sons = 4;
        r.basseJeu = 5; // marchante
        Table t;
        std::string err;
        const bool ok = composerTable (base, r, t, err);
        bool registre = t.nbBasse > 0, cibles = true, arp = t.nbArpege > 0;
        for (int i = 0; i < t.nbBasse; ++i)
            registre = registre && t.basse[i].hauteur >= 35 && t.basse[i].hauteur <= 61;
        for (int c = 0; c < t.cases; ++c)
        {
            bool trouve = false;
            for (int i = 0; i < t.nbBasse; ++i)
                if (std::abs (t.basse[i].debut - c) < 1.0e-5) // dates en cases
                    trouve = t.basse[i].hauteur % 12 == t.hauteurs[c][0] % 12;
            cibles = cibles && trouve;
        }
        for (int i = 0; i < t.nbArpege; ++i)
        {
            const int c = static_cast<int> (std::floor (t.arpege[i].debut + 1.0e-9));
            bool dedans = false;
            for (int v = 1; v < voixTable; ++v)
                dedans = dedans || t.hauteurs[c][v] == t.arpege[i].hauteur;
            arp = arp && dedans;
        }
        verifier (ok && t.nbBasse == 4 * t.cases && registre && cibles, "etape N : basse marchante dans la table, 4 noires par case, mi1 a sol3, premier temps sur la voix grave",
                  juce::String (t.nbBasse) + " notes " + juce::String (err));
        verifier (ok && t.nbArpege == 16 * t.cases && arp, "etape N : arpege dans la table, 1/16, notes des voix du haut", juce::String (t.nbArpege) + " notes");

        // Memes lignes que la ligne de commande (recette avec "roles"), en 4/4 a un accord par mesure.
        auto avecChoix = r;
        avecChoix.choix = {};
        std::string e2;
        // La progression choisie par le chef n'est pas dans r (composerTable sans choix : recette d'avant le rang) : meme recette.
        const auto texte = avecRoles (recetteDe (base, r, e2),
                                      "{ \"basse\": { \"jeu\": \"marchante\" }, \"arpege\": { \"ordre\": \"montant\", \"vitesse\": \"1/16\", "
                                      "\"octaves\": 1, \"gate\": 0.8, \"redemarrage\": \"accord\", \"voix\": \"haut\" } }");
        const auto lu = compost::lireRecette (base, texte);
        const auto c = lu ? compost::composer (base, *lu.valeur) : compost::Composition {};
        bool memes = c && static_cast<int> (c.basse.notes.size()) == t.nbBasse && static_cast<int> (c.arpege.notes.size()) == t.nbArpege;
        auto b = c.basse.notes, a = c.arpege.notes;
        std::stable_sort (b.begin(), b.end(), [] (const auto& x, const auto& y) { return x.debut < y.debut; });
        std::stable_sort (a.begin(), a.end(), [] (const auto& x, const auto& y) { return x.debut < y.debut; });
        for (int i = 0; memes && i < t.nbBasse; ++i)
            memes = b[static_cast<size_t> (i)].hauteur == t.basse[i].hauteur && std::abs (b[static_cast<size_t> (i)].debut - 4.0 * t.basse[i].debut) < 1.0e-5
                    && std::abs (b[static_cast<size_t> (i)].fin - 4.0 * t.basse[i].fin) < 1.0e-5;
        for (int i = 0; memes && i < t.nbArpege; ++i)
            memes = a[static_cast<size_t> (i)].hauteur == t.arpege[i].hauteur && std::abs (a[static_cast<size_t> (i)].debut - 4.0 * t.arpege[i].debut) < 1.0e-5;
        verifier (memes, "etape N : lignes de la table = celles de la recette avec roles (ligne de commande)", juce::String (lu.erreur));

        Table defaut;
        composerTable (base, Reglages {}, defaut, err);
        verifier (defaut.nbBasse == 0 && defaut.nbArpege > 0, "etape N : par defaut, basse du 0.1 (pas de ligne), arpege pret pour un pupitre Arpege");

        // La grille de l'hote : 3/4 donne trois noires par case en marchante, deux mesures par accord huit.
        auto r34 = r;
        r34.mesureNoires = 3.0;
        Table t34;
        auto r2 = r;
        r2.mesuresParAccord = 2;
        Table t2;
        verifier (composerTable (base, r34, t34, err) && t34.nbBasse == 3 * t34.cases && composerTable (base, r2, t2, err) && t2.nbBasse == 8 * t2.cases,
                  "etape N : lignes sur la grille de l'hote (3/4 : 3 noires par case ; 2 mesures par accord : 8)");

        // Chaque jeu, chaque ordre, chaque vitesse : une ligne qui tient dans la table, dans le cycle.
        bool tous = true;
        juce::String rate;
        for (int j = 1; j < nbJeuxBasse; ++j)
            for (int o = 0; o < nbOrdresArpege; ++o)
                for (int v = 0; v < nbVitessesArpege; v += 3)
                {
                    auto x = r;
                    x.basseJeu = j;
                    x.arpegeOrdre = o;
                    x.arpegeVitesse = v;
                    x.arpegeOctaves = 1 + (o % 4);
                    x.arpegeRedemarrage = o % nbRedemarrages;
                    Table y;
                    bool bon = composerTable (base, x, y, err) && y.nbBasse > 0 && y.nbArpege > 0 && y.alerte[0] == 0;
                    for (int i = 0; bon && i < y.nbArpege; ++i)
                        bon = y.arpege[i].fin > y.arpege[i].debut && y.arpege[i].fin <= y.cases + 1.0e-5 && (i == 0 || y.arpege[i].debut >= y.arpege[i - 1].debut);
                    if (! bon && rate.isEmpty())
                        rate << j << "/" << o << "/" << v << " " << err;
                    tous = tous && bon;
                }
        verifier (tous, "etape N : tous les jeux de basse et ordres d'arpege tiennent dans la table, tries, dans le cycle", rate);

        // Au plus vite (1/32 triolet, 8 accords de 2 mesures) : 768 notes, ca tient.
        auto vite = r;
        vite.accords = 8;
        vite.mesuresParAccord = 2;
        vite.arpegeVitesse = nbVitessesArpege - 1;
        Table tv;
        verifier (composerTable (base, vite, tv, err) && tv.nbArpege == 768, "etape N : arpege le plus dense (1/32 triolet sur 16 mesures) : 768 notes",
                  juce::String (tv.nbArpege) + " " + juce::String (err));
    }

    // Lecture : un chef Accords et deux pupitres (Basse marchante, Arpege) jouent ensemble, cales, sans note pendue au
    // changement de jeu, d'ordre ou de progression, memes notes en blocs de 32 et de 512.
    std::vector<Evenement> parTaille[2][3];
    for (int k = 0; k < 2; ++k)
    {
        const int taille = k == 0 ? 32 : 512;
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chefBanc = std::make_unique<Banc> (taille);
        Banc basse (taille), arpege (taille);
        chefBanc->regler ("basse_jeu", 5.0f);
        chefBanc->regler ("sons", 1.0f);
        basse.regler ("mode", 1.0f);
        basse.regler ("partie", static_cast<float> (partieBasse));
        arpege.regler ("mode", 1.0f);
        arpege.regler ("partie", static_cast<float> (partieArpege));
        chefBanc->tete.lecture = false;
        chefBanc->bloc(); // le chef se declare (a l'arret : rien ne sort)
        chefBanc->total = 0;
        chefBanc->tete.lecture = true;
        chefBanc->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        const auto t = chefBanc->plugin->chef().derniere();
        const long allocs = sonde::compte.load();
        for (int i = 0; i < static_cast<int> (8.0 * 48000.0 / taille); ++i)
        {
            chefBanc->bloc();
            basse.bloc();
            arpege.bloc();
        }
        const long n = sonde::compte.load() - allocs;
        const double noires = 8.0 * 140.0 / 60.0;
        juce::String d;
        verifier (suitLaTable (*chefBanc, t, 4.0, 4, false, true, d), juce::String ("etape N : chef Accords, les accords comme avant (blocs de " + juce::String (taille) + ")").toRawUTF8(), d);
        const auto attB = attendusLigne (basse, t, partieBasse, noires), attA = attendusLigne (arpege, t, partieArpege, noires);
        const auto oB = notesOn (basse, 1), oA = notesOn (arpege, 3);
        verifier (t.nbBasse > 0 && oB == attB && autresCanaux (basse, 1) == 0 && incoherences (basse) == 0,
                  "etape N : pupitre Basse, la ligne marchante sur le canal 1, a l'echantillon",
                  juce::String (static_cast<int> (oB.size())) + " / " + juce::String (static_cast<int> (attB.size())) + " notes");
        verifier (t.nbArpege > 0 && oA == attA && autresCanaux (arpege, 3) == 0 && incoherences (arpege) == 0,
                  "etape N : pupitre Arpege, l'arpege sur le canal 3, a l'echantillon",
                  juce::String (static_cast<int> (oA.size())) + " / " + juce::String (static_cast<int> (attA.size())) + " notes");
       #if COMPOST_SONDE
        verifier (n == 0, "etape N : aucune allocation dans processBlock (chef et deux pupitres)", juce::String (n));
       #endif
        parTaille[k][0] = chefBanc->evenements;
        parTaille[k][1] = basse.evenements;
        parTaille[k][2] = arpege.evenements;

        // Changements en lecture : jeu, approche, ordre, vitesse, progression ; puis arret.
        const float reglages[][2] = { { 3.0f, 0.0f }, { 4.0f, 8.0f }, { 2.0f, 9.0f }, { 1.0f, 4.0f }, { 0.0f, 2.0f } };
        for (const auto& x : reglages)
        {
            chefBanc->regler ("basse_jeu", x[0]);
            chefBanc->regler ("arpege_ordre", x[1]);
            chefBanc->regler ("arpege_vitesse", x[1]);
            chefBanc->regler ("graine", x[1] * 7.0f);
            for (int i = 0; i < static_cast<int> (1.3 * 48000.0 / taille); ++i)
            {
                chefBanc->bloc();
                basse.bloc();
                arpege.bloc();
            }
        }
        arpege.regler ("partie", static_cast<float> (partieMelodie)); // role change en lecture : tout s'arrete
        const auto avant = arpege.evenements.size();
        for (int i = 0; i < static_cast<int> (2.0 * 48000.0 / taille); ++i)
            arpege.bloc();
        // Etape P : la piste passe a la melodie, sur le canal 4 (avant : elle se taisait).
        bool melodieJoue = false, arpegeApres = false;
        for (size_t i = avant; i < arpege.evenements.size(); ++i)
        {
            const auto& e = arpege.evenements[i];
            melodieJoue = melodieJoue || (e.on && e.canal == 4);
            arpegeApres = arpegeApres || (e.on && e.canal == 3);
        }
        for (auto* b : { chefBanc.get(), &basse, &arpege })
        {
            b->tete.lecture = false;
            b->bloc();
        }
        verifier (chefBanc->tenues() == 0 && basse.tenues() == 0 && arpege.tenues() == 0 && incoherences (*chefBanc) == 0
                      && incoherences (basse) == 0 && incoherences (arpege) == 0,
                  "etape N : jeu, ordre, vitesse et progression changes en lecture, puis arret : aucune note pendue ni doublee");
        verifier (melodieJoue && ! arpegeApres, "etape P : partie Melodie en lecture, la melodie joue sur le canal 4, l'arpege s'arrete");
        chefBanc.reset();
    }
    verifier (! parTaille[1][1].empty() && parTaille[0][0] == parTaille[1][0] && parTaille[0][1] == parTaille[1][1] && parTaille[0][2] == parTaille[1][2],
              "etape N : memes notes (chef, basse, arpege) en blocs de 32 et de 512",
              juce::String (static_cast<int> (parTaille[1][1].size())) + " evenements de basse, "
                  + juce::String (static_cast<int> (parTaille[1][2].size())) + " d'arpege");

    // Depart au milieu d'une note : la note de basse en cours attaque au debut du bloc.
    {
        auto chefBanc = std::make_unique<Banc>();
        chefBanc->regler ("basse_jeu", 1.0f); // tenue : une note par case
        chefBanc->regler ("partie", static_cast<float> (partieBasse));
        chefBanc->decalagePpq = 5.5;
        chefBanc->plugin->chef().attendre (20000);
        chefBanc->bloc();
        const auto t = chefBanc->plugin->chef().derniere();
        const auto on = notesOn (*chefBanc, 1);
        verifier (t.nbBasse == t.cases && on.size() == 1 && on[0].first == 0 && on[0].second == t.basse[1].hauteur,
                  "etape N : depart en cours de case, la note de basse en cours attaque au debut du bloc");
        // Sortie "les quatre voix" : la ligne de basse remplace la voix grave, canal 1, accords canal 2.
        chefBanc->regler ("sortie", 1.0f);
        chefBanc->secondes (2.0);
        bool voixGrave = false;
        for (const auto& e : chefBanc->evenements)
            voixGrave = voixGrave || (e.on && e.canal == 1 && e.hauteur == t.hauteurs[0][0] && t.hauteurs[0][0] != t.basse[0].hauteur);
        verifier (! voixGrave && ! notesOn (*chefBanc, 2).empty() && ! notesOn (*chefBanc, 1).empty(),
                  "etape N : les quatre voix, la ligne de basse remplace la voix grave");
    }

    // Une ligne trop dense est refusee (elle se tait, l'interface le dit), les accords sont publies quand meme.
    {
        Reglages r;
        r.accords = 8;
        r.mesuresParAccord = 2;
        r.mesureNoires = 6.0; // 6/4
        r.arpegeVitesse = nbVitessesArpege - 1;
        Table t;
        std::string err;
        verifier (composerTable (base, r, t, err) && t.cases == 8 && t.nbArpege == 0 && t.alerte[0] != 0,
                  "etape N : arpege au-dela de 1 024 notes refuse, les accords publies, message garde", juce::String::fromUTF8 (t.alerte));
    }

    // Mesure de 7/8 (3,5 noires) : la ligne suit la case de l'hote, la note de basse de chaque case tombe sur son debut.
    {
        Banc b;
        b.tete.numerateur = 7;
        b.regler ("partie", static_cast<float> (partieBasse));
        b.regler ("basse_jeu", 1.0f); // tenue
        b.tete.lecture = false;
        b.bloc(); // l'hote donne sa mesure ; le chef recompose sur elle
        b.total = 0;
        b.tete.lecture = true;
        juce::Thread::sleep (50);
        b.plugin->chef().attendre (20000);
        b.secondes (8.0);
        const auto t = b.plugin->chef().derniere();
        // Mesure de 7 noires ici (Tete : numerateur / 4) : on regle donc 7/4, ce qui compte, c'est la grille de l'hote.
        const double l = 7.0;
        verifier (t.nbBasse == t.cases && horsCases (b, l) == 0 && notesOn (b, 1).size() >= 2 && incoherences (b) == 0,
                  "etape N : mesure de l'hote a 7 noires, une note de basse par case, aux debuts de case",
                  juce::String (static_cast<int> (notesOn (b, 1).size())) + " notes");
    }

    // "role" bouge seul (automation d'un Set 0.1.x, sans la minuterie) : le fil audio le suit tout de suite.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        b.secondes (1.0);
        auto* p = b.plugin->apvts.getParameter ("role");
        p->setValueNotifyingHost (0.0f); // sans synchroniserPartie
        const auto depuis = b.total;
        b.secondes (1.0);
        bool basse = false;
        for (const auto& e : b.evenements)
            basse = basse || (e.on && e.canal == 1 && e.echantillon >= depuis && e.echantillon < depuis + b.tailleBloc);
        verifier (basse, "etape N : role change seul (export hors temps reel) : la basse joue des le bloc suivant");
    }

    // Glisser-deposer : un clip par role, la ligne de la table.
    {
        Banc b;
        b.regler ("basse_jeu", 4.0f); // octaves
        b.plugin->chef().attendre (20000);
        const auto t = b.plugin->chef().derniere();
        const auto lireClip = [] (const juce::File& f)
        {
            juce::MidiFile m;
            juce::FileInputStream flux (f);
            if (flux.openedOk())
                m.readFrom (flux);
            int ons = 0;
            if (m.getNumTracks() > 0)
                for (const auto* e : *m.getTrack (0))
                    ons += e->message.isNoteOn() ? 1 : 0;
            return ons;
        };
        const auto fb = b.plugin->ecrireClip (PluginProcessor::roleBasse), fa = b.plugin->ecrireClip (PluginProcessor::roleArpege);
        const auto fm = b.plugin->ecrireClip (PluginProcessor::roleMelodie);
        verifier (lireClip (fb) == t.nbBasse && lireClip (fa) == t.nbArpege && fa.getFileName().startsWith ("Compost-Arpege")
                      && t.nbMelodie > 0 && lireClip (fm) == t.nbMelodie && fm.getFileName().startsWith ("Compost-Melodie"),
                  "etape N et P : clips de la basse (sa ligne), de l'arpege et de la melodie",
                  juce::String (lireClip (fb)) + " / " + juce::String (t.nbBasse) + ", " + juce::String (lireClip (fa)) + " / " + juce::String (t.nbArpege));
        fb.deleteFile();
        fa.deleteFile();
        fm.deleteFile();
    }
}

void etapeP()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    const char* const idsMelodie[] = { "melodie_densite", "melodie_ambitus", "melodie_phrase", "melodie_ornements" };

    // Les reglages de la melodie : declares apres "partie" (qui reste le 33e), defauts du moteur, ranges dans les
    // emplacements.
    {
        PluginProcessor p;
        const auto& params = p.getParameters();
        auto* partie = params.size() > 32 ? dynamic_cast<juce::RangedAudioParameter*> (params[32]) : nullptr;
        bool defauts = true, ranges = true;
        for (const char* id : idsMelodie)
        {
            defauts = defauts && p.apvts.getParameter (id) != nullptr;
            bool trouve = false;
            for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
                trouve = trouve || std::string (PluginProcessor::idsEmplacement[k]) == id;
            ranges = ranges && trouve;
        }
        const auto lire = [&] (const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
        defauts = defauts && juce::roundToInt (lire ("melodie_densite")) == densiteMelodieNeuve && juce::roundToInt (lire ("melodie_ambitus")) == ambitusMelodieNeuf
                  && juce::roundToInt (lire ("melodie_phrase")) == 4 && std::abs (lire ("melodie_ornements")) < 1.0e-6f; // etape WB : instance neuve
        const compost::ReglagesMelodie moteur;
        defauts = defauts && moteur.densite == densiteDuReglage (densiteMelodieDefaut) && moteur.ambitus == ambitusMelodieDefaut
                  && moteur.phrase == phraseMelodieDefaut && juce::roundToInt (moteur.ornements * 100.0) == ornementsMelodieDefaut
                  && moteur.registre.haut - moteur.registre.bas >= ambitusMelodieMax; // etape AC : do4 a do6
        verifier (partie != nullptr && partie->getParameterID() == "partie" && defauts && ranges,
                  "etape P : reglages de la melodie (defauts du moteur, ambitus au plus le registre), ranges dans les emplacements, partie reste le 33e");
    }

    // La table : la melodie du moteur, dans le registre et l'ambitus, triee, dans le cycle, orthographiee.
    {
        Reglages r;
        Table t;
        std::string err;
        const bool ok = composerTable (base, r, t, err);
        int bas = 127, haut = 0;
        bool triee = true, epelee = true;
        static constexpr int naturels[7] { 0, 2, 4, 5, 7, 9, 11 };
        for (int i = 0; i < t.nbMelodie; ++i)
        {
            const auto& n = t.melodie[i];
            bas = std::min (bas, static_cast<int> (n.hauteur));
            haut = std::max (haut, static_cast<int> (n.hauteur));
            triee = triee && n.fin > n.debut && n.fin <= t.cases + 1.0e-5 && (i == 0 || n.debut >= t.melodie[i - 1].debut);
            epelee = epelee && n.lettre >= 0 && n.lettre <= 6 && ((naturels[n.lettre] + n.alteration - n.hauteur) % 12 + 12) % 12 == 0;
        }
        // Etape AC : la fenetre se place au-dessus des accords, dans le registre do4 a do6 (avant : do4 a sol5, au milieu).
        verifier (ok && t.nbMelodie > 0 && t.alerte[0] == 0 && bas >= 60 && haut <= 84 && triee && epelee,
                  "etape P : melodie dans la table (do4 a do6 depuis l'etape AC, triee, dans le cycle, orthographiee)",
                  juce::String (t.nbMelodie) + " notes, " + juce::String (bas) + " a " + juce::String (haut) + " " + juce::String (t.alerte));

        // Memes notes que la ligne de commande (recette avec "roles"), avec une basse marchante posee : la melodie est
        // jugee contre la basse jouee, comme dans la recette.
        auto rm = r;
        rm.basseJeu = 5;
        Table tm;
        composerTable (base, rm, tm, err);
        std::string e2;
        const auto texte = avecRoles (recetteDe (base, rm, e2),
                                      "{ \"basse\": { \"jeu\": \"marchante\" }, \"melodie\": { \"densite\": \"croches\", \"ambitus\": 12, "
                                      "\"phrase\": 4, \"ornements\": 0.2 } }");
        const auto lu = compost::lireRecette (base, texte);
        const auto c = lu ? compost::composer (base, *lu.valeur) : compost::Composition {};
        auto m = c.melodie.notes;
        std::stable_sort (m.begin(), m.end(), [] (const auto& x, const auto& y) { return x.debut < y.debut; });
        bool memes = c && tm.nbMelodie > 0 && static_cast<int> (m.size()) == tm.nbMelodie;
        for (int i = 0; memes && i < tm.nbMelodie; ++i)
            memes = m[static_cast<size_t> (i)].hauteur == tm.melodie[i].hauteur && std::abs (m[static_cast<size_t> (i)].debut - 4.0 * tm.melodie[i].debut) < 1.0e-5
                    && std::abs (m[static_cast<size_t> (i)].fin - 4.0 * tm.melodie[i].fin) < 1.0e-5;
        verifier (memes, "etape P : melodie de la table = celle de la recette avec roles (ligne de commande), basse marchante posee",
                  juce::String (static_cast<int> (m.size())) + " / " + juce::String (tm.nbMelodie) + " " + juce::String (lu.erreur));

        // Chaque densite, phrase, ornements, sur la grille de l'hote (4/4, 3/4, 6/4), un ou deux accords par mesure,
        // deux mesures par accord : une melodie qui tient, triee, dans le cycle.
        bool tous = true;
        juce::String rate;
        int essais = 0;
        for (int d = 0; d < nbDensitesMelodie; ++d)
            for (const int phrase : { 1, 2, 4, 8 })
                for (const int duree : { 0, 1, 2 }) // deux mesures par accord, une, deux accords par mesure
                    for (const double mesure : { 4.0, 3.0, 6.0 })
                    {
                        auto x = r;
                        x.melodieDensite = d;
                        x.melodiePhrase = phrase;
                        x.melodieOrnements = (essais % 3) * 50;
                        x.melodieAmbitus = ambitusMelodieMin + (essais % (ambitusMelodieMax - ambitusMelodieMin + 1));
                        x.mesuresParAccord = duree == 0 ? 2 : 1;
                        x.accordsParMesure = duree == 2 ? 2 : 1;
                        x.mesureNoires = mesure;
                        x.graine = essais;
                        ++essais;
                        Table y;
                        bool bon = composerTable (base, x, y, err) && y.nbMelodie > 0 && y.alerte[0] == 0;
                        int lo = 127, hi = 0;
                        for (int i = 0; bon && i < y.nbMelodie; ++i)
                        {
                            bon = y.melodie[i].fin > y.melodie[i].debut && y.melodie[i].fin <= y.cases + 1.0e-5
                                  && (i == 0 || y.melodie[i].debut >= y.melodie[i - 1].debut) && y.melodie[i].lettre >= 0;
                            lo = std::min (lo, static_cast<int> (y.melodie[i].hauteur));
                            hi = std::max (hi, static_cast<int> (y.melodie[i].hauteur));
                        }
                        bon = bon && hi - lo <= x.melodieAmbitus;
                        if (! bon && rate.isEmpty())
                            rate << "densite " << d << " phrase " << phrase << " duree " << duree << " mesure " << mesure << " : "
                                 << y.nbMelodie << " notes " << juce::String::fromUTF8 (y.alerte);
                        tous = tous && bon;
                    }
        verifier (tous, "etape P : densites, phrases, ornements, ambitus, mesures de l'hote et durees d'accord : la melodie tient", rate);

        // Mesures longues ou impaires (relecture du 2026-12-03) : la melodie se compose vite (grille de 2 a 4 temps), et
        // avec deux accords par mesure aucune note ne passe par-dessus un changement d'accord.
        {
            bool vite = true, sansChevauchement = true;
            juce::String detail;
            for (const double mesure : { 3.0, 5.0, 7.0, 8.0, 9.0, 12.0, 16.0 })
                for (const int apm : { 1, 2 })
                {
                    auto x = r;
                    x.mesureNoires = mesure;
                    x.accordsParMesure = apm;
                    x.melodieAmbitus = ambitusMelodieMax;
                    x.melodieOrnements = 0; // un retard tient sa note par-dessus le changement d'accord : c'est sa definition
                    Table y;
                    const auto debut = std::chrono::steady_clock::now();
                    const bool ok = composerTable (base, x, y, err) && y.nbMelodie > 0 && y.alerte[0] == 0;
                    const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - debut).count();
                    if (! ok || s > 3.0)
                    {
                        vite = false;
                        detail << mesure << "/" << apm << " : " << s << " s ";
                    }
                    for (int i = 0; i < y.nbMelodie; ++i)
                        if (std::floor (y.melodie[i].debut + 1.0e-4f) < std::ceil (y.melodie[i].fin - 1.0e-4f) - 1.0f)
                        {
                            if (sansChevauchement)
                                detail << "chevauchement " << mesure << "/" << apm << " note " << i << " " << y.melodie[i].debut << "-" << y.melodie[i].fin << " ";
                            sansChevauchement = false;
                        }
                }
            verifier (vite && sansChevauchement, "etape P : mesures de 3 a 16 noires, un ou deux accords par mesure : melodie en moins de 3 s, aucune note sur deux accords", detail);
        }

        // Deux mesures par accord : la melodie se compte en vraies mesures (la fin d'une phrase de 4 mesures tombe sur la
        // case 2, pas sur la case 4).
        auto x2 = r;
        x2.mesuresParAccord = 2;
        x2.melodieDensite = 2; // noires (etape ZM : Rondes, Blanches, Noires, Croches)
        Table y2;
        composerTable (base, x2, y2, err);
        int attaques = 0;
        for (int i = 0; i < y2.nbMelodie; ++i)
            attaques += y2.melodie[i].debut < 2.0f - 1.0e-4f ? 1 : 0;
        // Phrase 1 (cases 0 et 1, 4 mesures de 4 noires) : 3 mesures de noires et une derniere aux temps forts (1 et 3).
        verifier (attaques == 3 * 4 + 2, "etape P : deux mesures par accord, phrases et temps forts comptes en mesures de l'hote",
                  juce::String (attaques) + " attaques sur la premiere phrase");
    }

    // La portee : une note par note de la melodie, a sa hauteur ecrite ; dans une gamme a armature, aucune alteration
    // affichee pour les notes de la gamme.
    {
        Reglages r;
        r.tonique = 4; // mi
        r.gamme = 0;   // ionien : mi majeur, quatre dieses
        Table t;
        std::string err;
        composerTable (base, r, t, err);
        const auto m = portee::modeleMelodie (t);
        bool juste = m.valide && m.n == t.nbMelodie;
        int visibles = 0;
        static constexpr int naturels[7] { 0, 2, 4, 5, 7, 9, 11 };
        for (int i = 0; juste && i < m.n; ++i)
        {
            const auto& n = m.notes[static_cast<size_t> (i)];
            juste = (n.octave + 1) * 12 + naturels[n.lettre] + n.alteration == t.melodie[i].hauteur && n.pas == portee::pas (n.lettre, n.octave)
                    && n.pas >= -2 && n.pas <= 14;
            visibles += n.alterationVisible ? 1 : 0;
        }
        verifier (juste && t.quintes == 4 && visibles == 0, "etape P : portee de la melodie (hauteurs ecrites justes, mi majeur sans alteration ajoutee)",
                  juce::String (m.n) + " / " + juce::String (t.nbMelodie) + ", " + juce::String (visibles) + " alterations");
        auto sans = t;
        sans.nbMelodie = 0;
        verifier (! portee::modeleMelodie (sans).valide, "etape P : pas de melodie, rien sur la portee");
    }

    // Un Set 0.1.3 rouvert (etat 7 sans les reglages de la melodie) sonne pareil : defauts, memes notes.
    for (const float partie : { static_cast<float> (partieAccords), static_cast<float> (partieArpege) })
    {
        juce::MemoryBlock vieux;
        {
            PluginProcessor p;
            p.apvts.getParameter ("partie")->setValueNotifyingHost (p.apvts.getParameter ("partie")->convertTo0to1 (partie));
            p.apvts.getParameter ("basse_jeu")->setValueNotifyingHost (p.apvts.getParameter ("basse_jeu")->convertTo0to1 (3.0f));
            reglagesDAvantWB (p);
            reglagesDAvantY (p); // un etat 0.1.3 porte ses reglages d'arpege (1/16, gate 80 %)
            juce::MemoryBlock bloc;
            p.getStateInformation (bloc);
            auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
            xml->setAttribute ("version_etat", 7);
            if (auto* e = xml->getChildByAttribute ("id", "communes_basse"))
                xml->removeChildElement (e, true);
            for (const char* id : idsMelodie)
                if (auto* e = xml->getChildByAttribute ("id", id))
                    xml->removeChildElement (e, true);
            if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
                for (auto* e : tous->getChildIterator())
                    for (const char* id : idsMelodie)
                        e->removeAttribute (id);
            juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        }
        Banc neuf, rouvert;
        neuf.regler ("partie", partie);
        neuf.regler ("basse_jeu", 3.0f);
        // Reglages de la melodie loin de leur defaut avant de relire : l'etat ancien doit les y remettre.
        rouvert.regler ("melodie_densite", 0.0f);
        rouvert.regler ("melodie_ambitus", 19.0f);
        rouvert.regler ("melodie_phrase", 9.0f);
        rouvert.regler ("melodie_ornements", 0.9f);
        rouvert.plugin->setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        rouvert.plugin->synchroniserEmplacement();
        rouvert.plugin->synchroniserPartie();
        neuf.plugin->chef().attendre (20000);
        rouvert.plugin->chef().attendre (20000);
        neuf.secondes (8.0);
        rouvert.secondes (8.0);
        const auto lire = [&] (const char* id) { return rouvert.plugin->apvts.getRawParameterValue (id)->load(); };
        verifier (juce::roundToInt (lire ("melodie_densite")) == densiteMelodieNeuve && juce::roundToInt (lire ("melodie_ambitus")) == ambitusMelodieNeuf
                      && juce::roundToInt (lire ("melodie_phrase")) == 4 && std::abs (lire ("melodie_ornements")) < 1.0e-6f && ! neuf.evenements.empty()
                      && neuf.evenements == rouvert.evenements,
                  partie < 1.5f ? "etape P : etat 0.1.3 (Accords) rouvert, reglages de la melodie a leur defaut, memes notes"
                                : "etape P : etat 0.1.3 (Arpege) rouvert, memes notes",
                  juce::String (static_cast<int> (neuf.evenements.size())) + " / " + juce::String (static_cast<int> (rouvert.evenements.size())));
    }

    // Lecture : un chef Accords, un pupitre Basse (fondamentale-quinte) et un pupitre Melodie, cales, sans note pendue au
    // changement de reglage ou de progression, memes notes en blocs de 32 et de 512, aucune allocation.
    std::vector<Evenement> parTaille[2][2];
    for (int k = 0; k < 2; ++k)
    {
        const int taille = k == 0 ? 32 : 512;
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chefBanc = std::make_unique<Banc> (taille);
        Banc basse (taille), melodie (taille);
        chefBanc->regler ("basse_jeu", 3.0f);
        basse.regler ("mode", 1.0f);
        basse.regler ("partie", static_cast<float> (partieBasse));
        melodie.regler ("mode", 1.0f);
        melodie.regler ("partie", static_cast<float> (partieMelodie));
        chefBanc->tete.lecture = false;
        chefBanc->bloc();
        chefBanc->total = 0;
        chefBanc->tete.lecture = true;
        chefBanc->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        const auto t = chefBanc->plugin->chef().derniere();
        const long allocs = sonde::compte.load();
        for (int i = 0; i < static_cast<int> (8.0 * 48000.0 / taille); ++i)
        {
            chefBanc->bloc();
            basse.bloc();
            melodie.bloc();
        }
        const long n = sonde::compte.load() - allocs;
        const double noires = 8.0 * 140.0 / 60.0;
        const auto attM = attendusLigne (melodie, t, partieMelodie, noires), attB = attendusLigne (basse, t, partieBasse, noires);
        const auto oM = notesOn (melodie, 4), oB = notesOn (basse, 1);
        verifier (t.nbMelodie > 0 && oM == attM && autresCanaux (melodie, 4) == 0 && incoherences (melodie) == 0,
                  juce::String ("etape P : pupitre Melodie, la melodie sur le canal 4, a l'echantillon (blocs de " + juce::String (taille) + ")").toRawUTF8(),
                  juce::String (static_cast<int> (oM.size())) + " / " + juce::String (static_cast<int> (attM.size())) + " notes");
        verifier (oB == attB && autresCanaux (basse, 1) == 0, "etape P : pupitre Basse cale avec la melodie, canal 1");
       #if COMPOST_SONDE
        verifier (n == 0, "etape P : aucune allocation dans processBlock (chef, basse, melodie)", juce::String (n));
       #endif
        parTaille[k][0] = basse.evenements;
        parTaille[k][1] = melodie.evenements;

        // Changements en lecture : densite, ambitus, phrase, ornements, progression ; puis arret.
        const float reglages[][4] = { { 0.0f, 19.0f, 2.0f, 0.0f }, { 1.0f, 11.0f, 8.0f, 1.0f }, { 2.0f, 15.0f, 1.0f, 0.5f }, { 2.0f, 12.0f, 4.0f, 0.2f } };
        int g = 1;
        for (const auto& x : reglages)
        {
            chefBanc->regler ("melodie_densite", x[0]);
            chefBanc->regler ("melodie_ambitus", x[1]);
            chefBanc->regler ("melodie_phrase", x[2]);
            chefBanc->regler ("melodie_ornements", x[3]);
            chefBanc->regler ("graine", static_cast<float> (11 * g++));
            for (int i = 0; i < static_cast<int> (1.3 * 48000.0 / taille); ++i)
            {
                chefBanc->bloc();
                basse.bloc();
                melodie.bloc();
            }
        }
        const auto avantEmplacement = melodie.evenements.size();
        chefBanc->regler ("accords", 6.0f); // la longueur du cycle change en lecture
        for (int i = 0; i < static_cast<int> (2.0 * 48000.0 / taille); ++i)
        {
            chefBanc->bloc();
            basse.bloc();
            melodie.bloc();
        }
        const bool continue_ = notesOn (melodie, 4).size() > 0 && melodie.evenements.size() > avantEmplacement;
        for (auto* b : { chefBanc.get(), &basse, &melodie })
        {
            b->tete.lecture = false;
            b->bloc();
        }
        verifier (continue_ && chefBanc->tenues() == 0 && basse.tenues() == 0 && melodie.tenues() == 0 && incoherences (melodie) == 0
                      && incoherences (basse) == 0 && incoherences (*chefBanc) == 0,
                  "etape P : densite, ambitus, phrase, ornements, progression et cycle changes en lecture, puis arret : aucune note pendue ni doublee");
        chefBanc.reset();
    }
    verifier (! parTaille[1][1].empty() && parTaille[0][0] == parTaille[1][0] && parTaille[0][1] == parTaille[1][1],
              "etape P : memes notes (basse, melodie) en blocs de 32 et de 512",
              juce::String (static_cast<int> (parTaille[1][1].size())) + " evenements de melodie");

    // Depart au milieu d'une note longue : la note de la melodie en cours attaque au debut du bloc.
    {
        Banc b;
        b.regler ("partie", static_cast<float> (partieMelodie));
        b.regler ("melodie_densite", 1.0f); // blanches : des notes de deux temps au moins (etape ZM : 0 = rondes)
        b.plugin->chef().attendre (20000);
        const auto t0 = b.plugin->chef().derniere();
        // Une date au milieu de la premiere note qui dure plus d'une noire.
        double date = -1.0;
        for (int i = 0; i < t0.nbMelodie && date < 0.0; ++i)
            if ((t0.melodie[i].fin - t0.melodie[i].debut) * 4.0 > 1.5)
                date = (t0.melodie[i].debut + t0.melodie[i].fin) * 2.0; // milieu, en noires (4 noires par case)
        b.decalagePpq = date;
        b.bloc();
        const auto on = notesOn (b, 4);
        int attendue = -1;
        for (int i = 0; i < t0.nbMelodie; ++i)
            if (t0.melodie[i].debut * 4.0 < date && t0.melodie[i].fin * 4.0 > date)
                attendue = t0.melodie[i].hauteur;
        verifier (date > 0.0 && on.size() == 1 && on[0].first == 0 && on[0].second == attendue,
                  "etape P : depart au milieu d'une note de la melodie, elle attaque au debut du bloc");
    }

    // Interface : une piste Melodie s'ouvre et se rouvre, a la taille minimale et par defaut. Captures pour la revue
    // (COMPOST_CAPTURE = dossier) : la melodie sur la portee, la case 2 jouee.
    {
        PluginProcessor p;
        p.apvts.getParameter ("partie")->setValueNotifyingHost (p.apvts.getParameter ("partie")->convertTo0to1 (static_cast<float> (partieMelodie)));
        p.apvts.getParameter ("basse_jeu")->setValueNotifyingHost (p.apvts.getParameter ("basse_jeu")->convertTo0to1 (3.0f));
        p.chef().attendre (20000);
        bool ouverte = true;
        for (const auto& taille : { std::pair<int, int> { PluginEditor::largeurMin, PluginEditor::hauteurMin }, std::pair<int, int> { 960, 720 } })
        {
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
            ouverte = ouverte && ed != nullptr;
            if (ed == nullptr)
                continue;
            ed->setSize (taille.first, taille.second);
            p.vuCase = 1;
            if (const auto dossier = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {}); dossier.isNotEmpty())
            {
                const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
                juce::File f = juce::File (dossier).getChildFile ("compost-melodie-" + juce::String (taille.first) + ".png");
                f.deleteFile();
                juce::FileOutputStream out (f);
                juce::PNGImageFormat().writeImageToStream (img, out);
            }
            p.editorBeingDeleted (ed.get());
        }
        verifier (ouverte && p.chef().derniere().nbMelodie > 0, "etape P : interface d'une piste Melodie ouverte et rouverte (taille minimale et par defaut)");
    }
}

/** Etape R (0.1.6, retouches de PALIER-4.md) : pupitre qui n'affiche que sa voix et renvoie ses reglages au chef, notes
    MIDI entrantes sur la portee, curseurs a crans, taille par paliers. */
void etapeR()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto val = [] (Banc& b, const char* id) { return b.plugin->apvts.getRawParameterValue (id)->load(); };

    // Reglages des roles : le pupitre les recoit du chef ; ce qu'on y change va au chef (dernier geste gagnant).
    {
        auto chef = std::make_unique<Banc>();
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (partieBasse));
        chef->bloc(); // le chef se declare meneur
        chef->regler ("basse_jeu", 3.0f);
        chef->regler ("arpege_octaves", 3.0f);
        chef->plugin->synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
        const bool recu = val (pupitre, "basse_jeu") == 3.0f && val (pupitre, "arpege_octaves") == 3.0f;

        pupitre.regler ("basse_jeu", 5.0f); // geste sur le pupitre
        pupitre.plugin->synchroniserRoles(); // la demande part
        pupitre.plugin->synchroniserRoles(); // pas encore appliquee : la valeur d'ici reste
        const bool garde = val (pupitre, "basse_jeu") == 5.0f;
        chef->plugin->synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
        const bool renvoye = val (*chef, "basse_jeu") == 5.0f && val (pupitre, "basse_jeu") == 5.0f;

        chef->regler ("basse_jeu", 1.0f); // puis un geste sur le chef
        chef->plugin->synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
        const bool suit = val (pupitre, "basse_jeu") == 1.0f;

        // Un rappel d'emplacement sur le pupitre n'est pas un geste : rien ne part au chef, le pupitre se recale.
        pupitre.regler ("basse_jeu", 2.0f);
        pupitre.plugin->synchroniserRoles(); // demande envoyee
        chef->plugin->synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
        const float avantRappel = val (*chef, "basse_jeu");
        pupitre.plugin->synchroniserEmplacement();
        pupitre.regler ("emplacement", 3.0f);
        for (int i = 0; i < 3; ++i)
        {
            pupitre.plugin->synchroniserEmplacement();
            pupitre.plugin->synchroniserRoles();
            chef->plugin->synchroniserRoles();
        }
        verifier (avantRappel == 2.0f && val (*chef, "basse_jeu") == 2.0f && val (pupitre, "basse_jeu") == 2.0f,
                  "pupitre : un rappel d'emplacement sur le pupitre ne change pas les reglages du chef",
                  juce::String (val (*chef, "basse_jeu")) + " / " + juce::String (val (pupitre, "basse_jeu")));
        verifier (recu && garde && renvoye && suit, "pupitre : reglages des roles recus du chef, renvoyes au chef, synchro dans les deux sens",
                  juce::String (recu ? 1 : 0) + juce::String (garde ? 1 : 0) + juce::String (renvoye ? 1 : 0) + juce::String (suit ? 1 : 0));

        // L'interface du pupitre : sa voix et les reglages de son role, rien de grise.
        chef->plugin->chef().attendre (20000);
        pupitre.secondes (0.2);
        juce::MidiBuffer entree;
        entree.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 0);
        entree.addEvent (juce::MidiMessage::noteOn (1, 43, (juce::uint8) 100), 0);
        juce::AudioBuffer<float> audio (2, 512);
        pupitre.plugin->processBlock (audio, entree);
        std::unique_ptr<juce::AudioProcessorEditor> ed (pupitre.plugin->createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool seulement = editeur != nullptr, rienDeGrise = true;
        if (editeur != nullptr)
        {
            editeur->adapter();
            for (auto* enfant : editeur->contenuInterne().getChildren())
                rienDeGrise = rienDeGrise && (! enfant->isVisible() || enfant->isEnabled());
            seulement = ! editeur->listeProgressions().isVisible() && ! editeur->curseurRang().isVisible()
                        && ! editeur->boutonDe().isVisible();
            int roles = 0;
            for (auto* enfant : editeur->contenuInterne().getChildren())
                if (auto* boite = dynamic_cast<juce::ComboBox*> (enfant); boite != nullptr && boite->isVisible()
                                                                             && (boite->getTooltip().startsWith (juce::String::fromUTF8 ("Jeu de basse"))
                                                                                 || boite->getTooltip().startsWith (juce::String::fromUTF8 ("Ordre d'arp"))
                                                                                 || boite->getTooltip().startsWith (juce::String::fromUTF8 ("Motif d'accords"))
                                                                                 || boite->getTooltip().startsWith (juce::String::fromUTF8 ("Patron de batterie"))))
                    ++roles;
            seulement = seulement && roles == 1 && editeur->menuDuRole (partieBasse).isVisible() // le jeu de basse seul
                        && ! editeur->selecteurOuvert().isVisible();
            ecrire (*ed, "compost-pupitre.png", 2.0f);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); // dessine le cycle
            juce::ignoreUnused (img);
        }
        verifier (seulement && rienDeGrise, "pupitre : n'affiche que sa voix et les reglages de son role, rien de grise");
        verifier (pupitre.plugin->noteEntrante (64) && pupitre.plugin->noteEntrante (43) && ! pupitre.plugin->noteEntrante (65)
                      && editeur != nullptr && editeur->cycleInterne().entrantesDessinees == 2,
                  "notes MIDI entrantes : relevees par le fil audio et dessinees sur la portee",
                  editeur != nullptr ? juce::String (editeur->cycleInterne().entrantesDessinees) : juce::String());
        entree.clear();
        entree.addEvent (juce::MidiMessage::noteOff (1, 64), 0);
        pupitre.plugin->processBlock (audio, entree);
        const bool unSeul = ! pupitre.plugin->noteEntrante (64) && pupitre.plugin->noteEntrante (43);
        entree.clear();
        entree.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        pupitre.plugin->processBlock (audio, entree);
        verifier (unSeul && ! pupitre.plugin->noteEntrante (43), "notes MIDI entrantes : note-off et tout couper les effacent");
        pupitre.plugin->editorBeingDeleted (ed.get());
        ed.reset();
    }

    // Taille : paliers, rapport fixe, etat garde ; la page se dessine a la taille de base.
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        if (editeur != nullptr)
        {
            editeur->choisirEchelle (1.5f);
            ok = ed->getWidth() == 2400 && ed->getHeight() == 1230 && p.editorWidth.load() == 2400
                 && editeur->contenuInterne().getWidth() == PluginEditor::largeurBase && std::abs (editeur->echelle() - 1.5f) < 0.001f;
            ecrire (*ed, "compost-interface-150.png", 1.0f);
            editeur->choisirEchelle (1.25f);
            ok = ok && ed->getWidth() == 2000 && p.editorHeight.load() == 1025;
            editeur->choisirEchelle (5.0f);
            ok = ok && ed->getWidth() == 3200;
        }
        verifier (ok, "taille : paliers 150 et 125 %, borne a 200 %, gardee dans l'etat, page a la taille de base");
        p.editorBeingDeleted (ed.get());
    }

    // Curseurs a crans : un clic sur une option la choisit (geste complet) ; noms de facade.
    {
        PluginProcessor p;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        Crans* conduite = nullptr;
        if (editeur != nullptr)
            for (auto* enfant : editeur->controlesDeLigne (partieAccords)) // etape DG : sur la ligne des Accords
                if (auto* x = dynamic_cast<Crans*> (enfant); x != nullptr && x->options.contains ("En bloc"))
                    conduite = x;
        bool ok = conduite != nullptr && conduite->options.size() == 2;
        if (ok)
        {
            conduite->curseur.setValue (1.0, juce::sendNotificationSync);
            ok = p.apvts.getRawParameterValue ("texture")->load() == 1.0f;
        }
        verifier (ok && p.apvts.getParameter ("texture")->getName (64) == "Conduite des voix"
                      && p.apvts.getParameter ("temoin")->getName (64) == juce::String::fromUTF8 ("Écoute"),
                  "crans : Conduite des voix (Classique, En bloc) relie au reglage texture ; Temoin renomme Ecoute");
        p.editorBeingDeleted (ed.get());
    }
}

//==============================================================================
// Etape V (paliers/PALIER-4.md 7.2) : le role Batterie dans le plugin.
void etapeV()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };

    // Les patrons proposes : tous dans la base, aucun remplissage, chacun une fois dans le menu.
    {
        bool connus = true;
        for (int k = 0; k < nbPatrons; ++k)
            connus = connus && base.patron (patronsDuPlugin[k]) != nullptr && ! base.patron (patronsDuPlugin[k])->remplissage;
        int dansMenu = 0;
        for (const auto& e : ordreDesPatrons (base))
            dansMenu += e.rang >= 0 ? 1 : 0;
        verifier (connus && dansMenu == nbPatrons && std::string (patronsDuPlugin[patronDefaut]) == "batterie-rock-simple",
                  "etape V : les patrons de la base, tous au menu par style, Rock simple par defaut", juce::String (dansMenu));
    }

    // La table : la batterie est la ; en Libre, la basse ne change pas ; Suit la cale sur le kick ; hors 4/4 elle se tait.
    {
        Reglages r;
        r.basseJeu = 2; // pulsee
        auto a = std::make_unique<Table>(), b = std::make_unique<Table>(), s = std::make_unique<Table>();
        std::string e;
        const bool okA = composerTable (base, r, *a, e);
        r.batteriePatron = 0; // house simple
        r.batterieRemplissage = 1;
        const bool okB = composerTable (base, r, *b, e);
        const bool memeBasse = a->nbBasse == b->nbBasse && a->nbBasse > 0
                               && std::memcmp (a->basse, b->basse, sizeof (NoteLigne) * static_cast<size_t> (a->nbBasse)) == 0;
        verifier (okA && okB && a->nbBatterie > 0 && b->nbBatterie > a->nbBatterie && memeBasse && a->alerteBatterie[0] == 0,
                  "etape V : batterie dans la table ; en Libre, la basse est celle d'avant la batterie",
                  juce::String (a->nbBatterie) + " / " + juce::String (b->nbBatterie) + " frappes");
        r.batteriePatron = patronDefaut; // rock : kick sur 1 et 3
        r.batterieRemplissage = 0;
        r.batterieBasseKick = basseKickSuit;
        const bool okS = composerTable (base, r, *s, e);
        bool surKick = okS && s->nbBasse > 0;
        for (int i = 0; surKick && i < s->nbBasse; ++i)
        {
            const float d = s->basse[i].debut;
            bool kick = std::abs (d - std::round (d)) < 1.0e-4f; // changement d'accord
            for (int j = 0; ! kick && j < s->nbBatterie; ++j)
                kick = s->batterie[j].hauteur == 36 && std::abs (s->batterie[j].debut - d) < 1.0e-4f;
            surKick = kick;
        }
        verifier (surKick && s->nbBasse != a->nbBasse, "etape V : Suit, la basse attaque sur les kicks (ou au changement d'accord)",
                  juce::String (s->nbBasse) + " notes de basse");
        r.batterieBasseKick = basseKickLibre;
        r.mesureNoires = 2.0; // etape AL : 3/4 joue maintenant ; 2/4 n'a aucun patron
        r.mesureNum = 2;
        auto t3 = std::make_unique<Table>();
        const bool ok3 = composerTable (base, r, *t3, e);
        verifier (ok3 && t3->nbBatterie == 0 && t3->alerteBatterie[0] != 0 && t3->alerte[0] == 0 && t3->nbBasse > 0,
                  "etape V : en 2/4 (aucun patron), la batterie se tait et le dit (a son pupitre seulement), le reste joue", t3->alerteBatterie);
        r.mesureNoires = 4.0;
        r.mesureNum = 4;
        r.mesuresParAccord = 2;
        auto t2 = std::make_unique<Table>();
        const bool ok2 = composerTable (base, r, *t2, e);
        float derniere = 0.0f;
        for (int i = 0; i < t2->nbBatterie; ++i)
            derniere = std::max (derniere, t2->batterie[i].debut);
        // La seconde mesure de la derniere case joue : une frappe dans sa seconde moitie.
        verifier (ok2 && t2->nbBatterie == 2 * a->nbBatterie && derniere > static_cast<float> (t2->cases) - 0.5f && derniere < static_cast<float> (t2->cases),
                  "etape V : deux mesures par accord, deux mesures de batterie par case",
                  juce::String (t2->nbBatterie) + " frappes, fin " + juce::String (derniere) + " / " + juce::String (t2->cases) + " cases");
    }

    // Le reglage "batterie" et "partie" : dernier geste gagnant ; un etat sans eux (avant 0.1.10) : Accords, pas de batterie.
    {
        Banc b;
        b.regler ("mode", 1.0f);
        b.regler ("partie", static_cast<float> (partieArpege));
        b.plugin->choisirRole (partieBatterie);
        b.plugin->synchroniserPartie();
        const bool allume = b.plugin->roleDeLaPiste() == partieBatterie && juce::roundToInt (b.plugin->apvts.getRawParameterValue ("partie")->load()) == partieArpege;
        b.regler ("partie", static_cast<float> (partieMelodie)); // le device Max regle "partie"
        const bool eteint = b.plugin->roleDeLaPiste() == partieMelodie;
        b.plugin->choisirRole (partieBatterie);
        b.plugin->choisirRole (partieBasse);
        b.plugin->synchroniserPartie();
        const bool basse = b.plugin->roleDeLaPiste() == partieBasse && juce::roundToInt (b.plugin->apvts.getRawParameterValue ("role")->load()) == 0;
        PluginProcessor neuf;
        verifier (allume && eteint && basse && neuf.roleDeLaPiste() == partieAccords && PluginProcessor::nomsDesRolesPiste().size() == nbRoles
                      && neuf.getParameters()[47]->getName (64) == "Joue la batterie",
                  "etape V : role Batterie (reglage batterie, 48e) ; un geste sur partie l'eteint",
                  juce::String (allume ? 1 : 0) + juce::String (eteint ? 1 : 0) + juce::String (basse ? 1 : 0));
    }

    // Un pupitre Batterie : canal 10, a l'echantillon, en blocs de 32 et 512, aucune allocation, arret sans note pendue.
    std::vector<Evenement> parTaille[2];
    for (int k = 0; k < 2; ++k)
    {
        const int taille = k == 0 ? 32 : 512;
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chefBanc = std::make_unique<Banc> (taille);
        Banc batterie (taille);
        chefBanc->regler ("batterie_patron", 1.0f); // house
        chefBanc->regler ("batterie_remplissage", 1.0f);
        batterie.regler ("mode", 1.0f);
        batterie.quatreVoix = false; // etape AA : la batterie elle-meme ne se tait pas
        batterie.regler ("sortie", 1.0f); // "les quatre voix" : la batterie joue seule quand meme
        batterie.plugin->choisirRole (partieBatterie);
        chefBanc->tete.lecture = false;
        chefBanc->bloc();
        chefBanc->total = 0;
        chefBanc->tete.lecture = true;
        chefBanc->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        const auto t = chefBanc->plugin->chef().derniere();
        const long allocs = sonde::compte.load();
        for (int i = 0; i < static_cast<int> (8.0 * 48000.0 / taille); ++i)
        {
            chefBanc->bloc();
            batterie.bloc();
        }
        const long n = sonde::compte.load() - allocs;
        const double noires = 8.0 * 140.0 / 60.0;
        const auto att = attendusLigne (batterie, t, partieBatterie, noires);
        const auto o = notesOn (batterie, canalBatterie);
        verifier (t.nbBatterie > 0 && o == att && autresCanaux (batterie, canalBatterie) == 0 && incoherences (batterie) == 0,
                  juce::String ("etape V : pupitre Batterie, canal 10, a l'echantillon (blocs de " + juce::String (taille) + ")").toRawUTF8(),
                  juce::String (static_cast<int> (o.size())) + " / " + juce::String (static_cast<int> (att.size())) + " frappes");
       #if COMPOST_SONDE
        verifier (n == 0, "etape V : aucune allocation dans processBlock (chef, batterie)", juce::String (n));
       #endif
        juce::ignoreUnused (n);
        chefBanc->regler ("batterie_patron", 19.0f); // jazz, douze pas, en lecture
        for (int i = 0; i < static_cast<int> (2.0 * 48000.0 / taille); ++i)
        {
            chefBanc->bloc();
            batterie.bloc();
        }
        for (auto* x : { chefBanc.get(), &batterie })
        {
            x->tete.lecture = false;
            x->bloc();
        }
        verifier (batterie.tenues() == 0 && incoherences (batterie) == 0, "etape V : patron change en lecture puis arret : aucune note pendue");
        parTaille[k] = batterie.evenements;
        chefBanc.reset();
    }
    verifier (! parTaille[1].empty() && parTaille[0] == parTaille[1], "etape V : memes frappes en blocs de 32 et de 512");

    // Sur le fil audio, sans la minuterie (export hors temps reel) : "partie" qui bouge eteint la batterie au bloc meme.
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chefBanc = std::make_unique<Banc>();
        Banc piste;
        piste.regler ("mode", 1.0f);
        piste.plugin->choisirRole (partieBatterie);
        chefBanc->tete.lecture = false;
        chefBanc->bloc();
        chefBanc->total = 0;
        chefBanc->tete.lecture = true;
        chefBanc->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        for (int i = 0; i < 200; ++i)
        {
            chefBanc->bloc();
            piste.bloc();
        }
        auto* partie = piste.plugin->apvts.getParameter ("partie");
        partie->setValueNotifyingHost (partie->convertTo0to1 (static_cast<float> (partieMelodie))); // pas de synchroniserPartie
        const auto bascule = piste.total;
        for (int i = 0; i < 300; ++i)
        {
            chefBanc->bloc();
            piste.bloc();
        }
        bool avant10 = false, apres10 = false, apres4 = false;
        for (const auto& e : piste.evenements)
            if (e.on)
            {
                avant10 = avant10 || (e.canal == canalBatterie && e.echantillon < bascule);
                apres10 = apres10 || (e.canal == canalBatterie && e.echantillon >= bascule);
                apres4 = apres4 || (e.canal == 4 && e.echantillon >= bascule);
            }
        for (auto* x : { chefBanc.get(), &piste })
        {
            x->tete.lecture = false;
            x->bloc();
        }
        verifier (avant10 && ! apres10 && apres4 && piste.tenues() == 0 && incoherences (piste) == 0,
                  "etape V : partie qui bouge seule eteint la batterie sur le fil audio, au bloc (export = ecoute)");
        chefBanc.reset();
    }

    // Un etat d'avant 0.1.10 (sans les reglages de la batterie) : Accords, batterie eteinte, defauts.
    {
        PluginProcessor ancien;
        ancien.apvts.getParameter ("partie")->setValueNotifyingHost (ancien.apvts.getParameter ("partie")->convertTo0to1 (2.0f));
        juce::MemoryBlock bloc;
        ancien.getStateInformation (bloc);
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        int retires = 0;
        if (xml != nullptr)
            for (auto* e = xml->getFirstChildElement(); e != nullptr;)
            {
                auto* suivant = e->getNextElement();
                if (e->getStringAttribute ("id").startsWith ("batterie"))
                {
                    xml->removeChildElement (e, true);
                    ++retires;
                }
                e = suivant;
            }
        juce::MemoryBlock vieux;
        if (xml != nullptr)
            juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        PluginProcessor relu;
        relu.apvts.getParameter ("batterie")->setValueNotifyingHost (1.0f);
        relu.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        verifier (retires == 8 && relu.roleDeLaPiste() == partieArpege // etape YB : + batterie_vitesse ; etape AG : + swing, fantomes, ouverture
                      && juce::roundToInt (relu.apvts.getRawParameterValue ("batterie_patron")->load()) == patronDefaut,
                  "etape V : etat d'avant 0.1.10 relu : son role, batterie eteinte, patron par defaut", juce::String (retires));
    }

    // Rendu d'ecoute (COMPOST_CAPTURE) : ce que sortent un chef (accords), un pupitre Basse (pulsee) et un pupitre Batterie,
    // 8 mesures par reglage : rock en Libre, rock en Suit, house en Evite avec remplissage toutes les 4 mesures.
    if (capture.isNotEmpty())
    {
        struct Essai { const char* nom; float patron, kick, remplissage; };
        for (const auto& x : { Essai { "v-rock-libre.mid", 4.0f, 0.0f, 0.0f }, Essai { "v-rock-suit.mid", 4.0f, 1.0f, 1.0f },
                               Essai { "v-house-evite.mid", 1.0f, 2.0f, 1.0f } })
        {
            const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
            auto chefBanc = std::make_unique<Banc>();
            Banc basse, batterie;
            chefBanc->regler ("basse_jeu", 2.0f);
            chefBanc->regler ("batterie_patron", x.patron);
            chefBanc->regler ("batterie_basse_kick", x.kick);
            chefBanc->regler ("batterie_remplissage", x.remplissage);
            basse.regler ("mode", 1.0f);
            basse.regler ("partie", static_cast<float> (partieBasse));
            batterie.regler ("mode", 1.0f);
            batterie.plugin->choisirRole (partieBatterie);
            chefBanc->tete.lecture = false;
            chefBanc->bloc();
            chefBanc->total = 0;
            chefBanc->tete.lecture = true;
            chefBanc->plugin->chef().attendre (20000);
            attendreDiffusion (n0);
            const double secondes = 8.0 * 4.0 * 60.0 / chefBanc->tete.bpm;
            for (int i = 0; i < static_cast<int> (secondes * 48000.0 / 512); ++i)
            {
                chefBanc->bloc();
                basse.bloc();
                batterie.bloc();
            }
            for (auto* b : { chefBanc.get(), &basse, &batterie })
            {
                b->tete.lecture = false;
                b->bloc();
            }
            juce::MidiMessageSequence seq;
            const double ticks = 960.0 * chefBanc->tete.bpm / 60.0 / 48000.0;
            for (auto* b : { chefBanc.get(), &basse, &batterie })
                for (const auto& e : b->evenements)
                    seq.addEvent (e.on ? juce::MidiMessage::noteOn (e.canal, e.hauteur, (juce::uint8) 96) : juce::MidiMessage::noteOff (e.canal, e.hauteur),
                                  static_cast<double> (e.echantillon) * ticks);
            seq.sort();
            seq.updateMatchedPairs();
            juce::MidiFile mf;
            mf.setTicksPerQuarterNote (960);
            mf.addTrack (seq);
            juce::File f = juce::File (capture).getChildFile (x.nom);
            f.deleteFile();
            juce::FileOutputStream out (f);
            mf.writeTo (out);
            chefBanc.reset();
        }
    }

    // Le clip de la batterie : canal 10, notes General MIDI ; l'interface d'un pupitre Batterie.
    {
        auto chef = std::make_unique<Banc>();
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.plugin->choisirRole (partieBatterie);
        chef->bloc();
        chef->plugin->chef().attendre (20000);
        pupitre.secondes (0.2);
        const auto f = pupitre.plugin->ecrireClip (partieBatterie);
        bool canal10 = false, que10 = true;
        if (juce::FileInputStream in (f); in.openedOk())
        {
            juce::MidiFile mf;
            if (mf.readFrom (in) && mf.getNumTracks() == 1)
                for (const auto* ev : *mf.getTrack (0))
                    if (ev->message.isNoteOn())
                    {
                        canal10 = true;
                        que10 = que10 && ev->message.getChannel() == canalBatterie && ev->message.getNoteNumber() >= 35 && ev->message.getNoteNumber() <= 59;
                    }
        }
        verifier (canal10 && que10 && f.getFileName().startsWith ("Compost-Batterie"), "etape V : clip de la batterie, canal 10", f.getFileName());
        f.deleteFile();

        std::unique_ptr<juce::AudioProcessorEditor> ed (pupitre.plugin->createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        if (editeur != nullptr)
        {
            editeur->adapter();
            ok = pupitre.plugin->roleDeLaPiste() == partieBatterie && editeur->menuPatron().isVisible();
            ecrire (*ed, "compost-pupitre-batterie.png", 2.0f);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); // dessine la portee
            juce::ignoreUnused (img);
            ok = ok && editeur->cycleInterne().batterieDessinee > 0;
            // Etape W, AA, puis AB2 : le role joue se choisit au menu "joue" de l'en-tete.
            const auto cliquer = [&] (int role) { editeur->menuJoue().setSelectedId (role + 1, juce::sendNotificationSync); };
            cliquer (partieBasse);
            pupitre.plugin->synchroniserPartie();
            const bool versBasse = pupitre.plugin->roleDeLaPiste() == partieBasse;
            cliquer (partieBatterie);
            ok = ok && versBasse && pupitre.plugin->roleDeLaPiste() == partieBatterie;
        }
        verifier (ok, "etape V : pupitre Batterie, clic sur les portees Basse puis Batterie, portee de percussion dessinee, reglages de la batterie",
                  editeur != nullptr ? juce::String (editeur->cycleInterne().batterieDessinee) : juce::String());
        pupitre.plugin->editorBeingDeleted (ed.get());
        ed.reset();

        // Le chef montre la rangee Batterie et le clip.
        std::unique_ptr<juce::AudioProcessorEditor> edChef (chef->plugin->createEditorAndMakeActive());
        if (auto* e2 = dynamic_cast<PluginEditor*> (edChef.get()))
        {
            e2->adapter();
            // Etape WB : le patron de la batterie est toujours la sur un chef (bandeau des motifs), quel que soit le role.
            const bool avant = e2->menuPatron().isVisible();
            chef->plugin->choisirRole (partieBatterie);
            e2->adapter();
            verifier (avant && e2->menuPatron().isVisible(), "etape V : chef, patron de la batterie visible quel que soit le role choisi");
            chef->plugin->choisirRole (partieAccords);
            chef->plugin->synchroniserPartie();
            ecrire (*edChef, "compost-chef-batterie.png", 1.0f);
        }
        chef->plugin->editorBeingDeleted (edChef.get());
    }
}

/** Etape W (paliers/CHAINE-5.md) : redemarrage (Instantane, Mesure, Cycle), muet par role, batterie dans l'Ecoute,
    partition d'orchestre (une portee par role, clic = role, + / x), bandeau superieur, etat 0.1.10 rouvert. */
void etapeW()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto idDe = [] (PluginProcessor& p, int rang)
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (p.getParameters()[rang]);
        return r != nullptr ? r->getParameterID() : juce::String();
    };
    const auto valeur = [] (PluginProcessor& p, const char* id) { return juce::roundToInt (p.apvts.getRawParameterValue (id)->load()); };

    // Les nouveaux reglages : declares apres tous les autres (le device Max designe partie et batterie par leur rang),
    // Instantane par defaut, rien de muet ; le device Max refait a le choix Batterie relie au 48e reglage.
    {
        PluginProcessor neuf;
        bool muets = true;
        for (int r = 0; r < partieNappe; ++r) // etape AN : le muet de la nappe est en fin de liste
            muets = muets && idDe (neuf, 49 + r) == PluginProcessor::idsMuets[r] && ! neuf.muet (r);
        const auto patch = juce::File (COMPOST_TESTS).getSiblingFile ("m4l").getChildFile ("Compost.maxpat").loadFileAsString();
        verifier (idDe (neuf, 32) == "partie" && idDe (neuf, 47) == "batterie" && idDe (neuf, 48) == "redemarrage" && muets
                      && neuf.getParameters().size() >= 55 && idDe (neuf, 54) == "communes_basse" && valeur (neuf, "redemarrage") == PluginProcessor::redemarrageInstantane
                      && neuf.porteesVues() == (1 << nbRoles) - 1,
                  "etape W : redemarrage (49e, Instantane par defaut) et cinq muets declares apres tous les autres, toutes les portees posees",
                  juce::String (neuf.getParameters().size()));
        verifier (patch.contains ("pak 48 0.") && patch.contains ("pak 33 0.") && patch.contains ("Batterie") && patch.contains ("== 4") && patch.contains ("\"change\""),
                  "etape W : device Max, menu Role a cinq choix, Batterie relie au 48e reglage (batterie), les autres au 33e (partie)");
    }

    // Un etat 0.1.10 (ni redemarrage, ni muets, ni portees, emplacements sans la batterie) : Mesure, rien de muet,
    // toutes les portees, et le patron de batterie de l'etat garde dans son emplacement (il etait commun a tous).
    {
        PluginProcessor ancien;
        ancien.apvts.getParameter ("batterie_patron")->setValueNotifyingHost (ancien.apvts.getParameter ("batterie_patron")->convertTo0to1 (1.0f));
        ancien.synchroniserEmplacement();
        juce::MemoryBlock bloc;
        ancien.getStateInformation (bloc);
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        int retires = 0;
        if (xml != nullptr)
        {
            for (auto* e = xml->getFirstChildElement(); e != nullptr;)
            {
                auto* suivant = e->getNextElement();
                if (e->getStringAttribute ("id") == "redemarrage" || e->getStringAttribute ("id").startsWith ("muet_"))
                {
                    xml->removeChildElement (e, true);
                    ++retires;
                }
                e = suivant;
            }
            xml->removeAttribute ("portees");
            if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
                for (auto* e : tous->getChildIterator())
                    for (const char* id : { "batterie_patron", "batterie_basse_kick", "batterie_remplissage" })
                        if (e->hasAttribute (id))
                        {
                            e->removeAttribute (id);
                            ++retires;
                        }
        }
        juce::MemoryBlock vieux;
        if (xml != nullptr)
            juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        PluginProcessor relu;
        relu.apvts.getParameter ("muet_basse")->setValueNotifyingHost (1.0f);
        relu.portees = 3;
        relu.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        relu.synchroniserEmplacement(); // l'emplacement courant est rappele
        relu.synchroniserEmplacement();
        verifier (retires == 12 && valeur (relu, "redemarrage") == PluginProcessor::redemarrageMesure && ! relu.muet (partieBasse) // etape CF : + muet_fx
                      && relu.porteesVues() == ((1 << nbRoles) - 1 & ~(1 << partieNappe) & ~(1 << partieContrechant) & ~(1 << partieFx)) && relu.muet (partieNappe) // etape AN
                      && relu.muet (partieContrechant) // etape AO
                      && relu.muet (partieFx) // etape CF
                      && valeur (relu, "batterie_patron") == 1,
                  "etape W : etat 0.1.10 rouvert : redemarrage Mesure, rien de muet, toutes les portees (la nappe, venue apres, muette et retiree), patron de batterie garde",
                  juce::String (retires) + " " + juce::String (valeur (relu, "batterie_patron")) + " " + juce::String (relu.porteesVues()) + " "
                      + juce::String ((int) relu.muet (partieNappe)) + juce::String ((int) relu.muet (partieBasse)) + juce::String (valeur (relu, "redemarrage")));
        // Et un etat de la 0.1.11 revient tel quel (portees, muet, redemarrage, patron par emplacement).
        PluginProcessor a;
        a.poserPortee (partieArpege, false);
        a.apvts.getParameter ("redemarrage")->setValueNotifyingHost (1.0f); // Cycle
        juce::MemoryBlock etat;
        a.getStateInformation (etat);
        PluginProcessor b;
        b.setStateInformation (etat.getData(), static_cast<int> (etat.getSize()));
        verifier (b.porteesVues() == ((1 << nbRoles) - 1 - (1 << partieArpege)) && b.muet (partieArpege) && ! b.muet (partieBasse)
                      && valeur (b, "redemarrage") == PluginProcessor::redemarrageCycle,
                  "etape W : etat 0.1.11 relu : portee retiree, role muet, redemarrage Cycle");
    }

    // Redemarrage : un chef aux accords plaques (une mesure par accord, 140 BPM : 82 286 echantillons par mesure). La
    // tonique change a 1 s. Instantane : les nouvelles notes attaquent tout de suite, les anciennes s'arretent d'abord ;
    // Mesure : au debut de la mesure suivante ; Cycle : au retour du cycle (quatre mesures).
    {
        const double mesure = 4.0 * 60.0 / 140.0 * 48000.0;
        struct Essai { int mode; double plusTot, plusTard; };
        bool ok = true;
        juce::String detail;
        for (const auto& x : { Essai { PluginProcessor::redemarrageInstantane, 48000.0, 48000.0 + 1024.0 },
                               Essai { PluginProcessor::redemarrageMesure, mesure - 1.0, mesure + 512.0 },
                               Essai { PluginProcessor::redemarrageCycle, 4.0 * mesure - 1.0, 4.0 * mesure + 512.0 } })
        {
            Banc b;
            b.regler ("redemarrage", static_cast<float> (x.mode));
            b.plugin->chef().attendre (20000);
            b.secondes (1.0);
            const auto avant = b.evenements.size();
            // La mineur (touches blanches) devient si bemol mineur : chaque accord de la nouvelle table a une touche
            // noire, aucun de l'ancienne n'en a. La premiere touche noire attaquee date la nouvelle table.
            const auto ancienne = b.plugin->chef().derniere();
            std::set<int> anciennes;
            for (int k = 0; k < ancienne.cases; ++k)
                for (int v = 0; v < voixTable; ++v)
                    anciennes.insert (ancienne.hauteurs[k][v]);
            b.regler ("tonique", 10.0f);
            b.plugin->chef().attendre (20000);
            b.secondes (9.0);
            juce::int64 premier = -1;
            for (size_t i = avant; i < b.evenements.size() && premier < 0; ++i)
                if (b.evenements[i].on && anciennes.count (b.evenements[i].hauteur) == 0)
                    premier = b.evenements[i].echantillon;
            b.tete.lecture = false;
            b.bloc();
            const bool bon = premier >= static_cast<juce::int64> (x.plusTot) && premier <= static_cast<juce::int64> (x.plusTard) && b.tenues() == 0
                             && incoherences (b) == 0;
            ok = ok && bon;
            detail << juce::String (premier) << " ";
        }
        verifier (ok, "etape W : redemarrage Instantane (tout de suite), Mesure (mesure suivante), Cycle (retour du cycle), sans note pendue", detail);
    }

    // Instantane : une table qui ne change rien a ce que joue la piste est prise sans rien couper (l'ordre de l'arpege
    // change, le chef joue les accords).
    {
        Banc b;
        b.regler ("redemarrage", 0.0f);
        b.regler ("rythme_harmonique", 1.0f); // un accord nouveau a la mesure suivante (sans reprise, etape AD)
        b.plugin->chef().attendre (20000);
        b.secondes (0.5);
        const auto avant = b.evenements.size();
        const auto numero = b.plugin->vuNumeroTable.load();
        b.regler ("arpege_ordre", 1.0f);
        b.plugin->chef().attendre (20000);
        b.secondes (0.5);
        const bool memes = b.evenements.size() == avant && b.plugin->vuNumeroTable.load() != numero;
        // Et la suite joue la nouvelle table sans accroc : a la mesure suivante, l'accord suivant.
        b.secondes (1.5);
        const bool suite = b.evenements.size() > avant && incoherences (b) == 0;
        b.tete.lecture = false;
        b.bloc();
        verifier (memes && suite && b.tenues() == 0, "etape W : Instantane, une table qui ne change pas le role joue est prise sans couper les notes");
    }

    // Muet : le role se tait tout de suite (note-off), ne rejoue plus, puis reprend la ou en est la lecture ; aucune
    // allocation ; "quatre voix" : la basse muette, les accords jouent seuls.
    {
        Banc b (64);
        b.plugin->chef().attendre (20000);
        b.secondes (0.5);
        const long allocs = sonde::compte.load();
        b.regler ("muet_accords", 1.0f);
        b.bloc();
        const bool coupe = b.tenues() == 0;
        const auto avant = b.evenements.size();
        b.secondes (4.0);
        const bool silence = b.evenements.size() == avant;
        b.regler ("muet_accords", 0.0f);
        b.bloc();
        const bool reprend = b.evenements.size() > avant && b.evenements.back().on;
        b.secondes (2.0);
        const long n = sonde::compte.load() - allocs;
        b.tete.lecture = false;
        b.bloc();
        verifier (coupe && silence && reprend && b.tenues() == 0 && incoherences (b) == 0 && n == 0,
                  "etape W : muet des accords en lecture : coupe, silence, reprise, aucune allocation", juce::String (n));

        Banc q;
        q.regler ("sortie", 1.0f);
        q.regler ("muet_basse", 1.0f);
        q.plugin->chef().attendre (20000);
        q.secondes (4.0);
        bool canal1 = false, canal2 = false;
        for (const auto& e : q.evenements)
        {
            canal1 = canal1 || e.canal == 1;
            canal2 = canal2 || e.canal == 2;
        }
        q.tete.lecture = false;
        q.bloc();
        verifier (! canal1 && canal2 && q.tenues() == 0, "etape W : quatre voix, basse muette : les accords seuls");
    }

    // Le muet se regle sur le chef et les pupitres suivent ; change sur un pupitre, il s'ecrit dans le chef.
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chefBanc = std::make_unique<Banc>();
        Banc basse;
        basse.regler ("mode", 1.0f);
        basse.regler ("partie", static_cast<float> (partieBasse));
        chefBanc->tete.lecture = false;
        chefBanc->bloc();
        chefBanc->total = 0;
        chefBanc->tete.lecture = true;
        chefBanc->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        const auto synchro = [&]
        {
            for (int i = 0; i < 3; ++i)
            {
                chefBanc->plugin->synchroniserRoles();
                basse.plugin->synchroniserRoles();
            }
        };
        synchro();
        chefBanc->plugin->poserPortee (partieMelodie, false);
        chefBanc->regler ("muet_basse", 1.0f);
        synchro();
        const bool suivi = basse.plugin->muet (partieBasse) && basse.plugin->muet (partieMelodie)
                           && basse.plugin->porteesVues() == ((1 << nbRoles) - 1 - (1 << partieMelodie));
        for (int i = 0; i < 200; ++i)
        {
            chefBanc->bloc();
            basse.bloc();
        }
        const bool muette = basse.evenements.empty() && ! chefBanc->evenements.empty();
        basse.regler ("muet_basse", 0.0f); // sur le pupitre : la demande part au chef
        synchro();
        const bool renvoye = ! chefBanc->plugin->muet (partieBasse) && ! basse.plugin->muet (partieBasse);
        for (int i = 0; i < 400; ++i)
        {
            chefBanc->bloc();
            basse.bloc();
        }
        const bool rejoue = ! basse.evenements.empty();
        for (auto* x : { chefBanc.get(), &basse })
        {
            x->tete.lecture = false;
            x->bloc();
        }
        verifier (suivi && muette && renvoye && rejoue && basse.tenues() == 0,
                  "etape W : muet et portees du chef suivis par le pupitre ; muet change sur le pupitre ecrit dans le chef",
                  juce::String (static_cast<int> (suivi)) + juce::String (static_cast<int> (muette)) + juce::String (static_cast<int> (renvoye))
                      + juce::String (static_cast<int> (rejoue)));
        chefBanc.reset();
    }

    // Batterie dans l'Ecoute (retour 16) : une piste Batterie s'entend sans synthe, sans allocation, pareil a chaque
    // rendu (bruit seme), et se tait a l'arret.
    {
        float cretes[2] {};
        long allocs = 0;
        bool silence = true;
        for (int k = 0; k < 2; ++k)
        {
            Banc b;
            b.regler ("temoin", 100.0f);
            b.plugin->choisirRole (partieBatterie);
            b.plugin->chef().attendre (20000);
            const long avant = sonde::compte.load();
            b.secondes (4.0);
            allocs += sonde::compte.load() - avant;
            cretes[k] = b.crete;
            b.tete.lecture = false;
            b.secondes (1.0);
            b.crete = 0.0f;
            b.secondes (0.2);
            silence = silence && b.crete < 1.0e-4f;
        }
        verifier (cretes[0] > 0.05f && cretes[0] <= 1.0f && cretes[0] == cretes[1] && allocs == 0 && silence,
                  "etape W : la batterie s'entend dans l'Ecoute (audible, bornee, deterministe, sans allocation, silence a l'arret)",
                  juce::String (cretes[0], 4) + " " + juce::String (allocs));
    }

    // Le modele de la partition : ce que chaque role joue vraiment. Accords plaques : trois voix par case, sur toute la
    // case ; arpege : toutes les notes de sa ligne ; basse en cle de fa ; batterie : ses frappes.
    {
        Banc b;
        b.regler ("basse_jeu", 2.0f); // pulsee : une note par temps
        b.regler ("communes", 1.0f);  // rejouees : chaque accord attaque
        b.plugin->chef().attendre (20000);
        const auto t = b.plugin->chef().derniere();
        const auto accords = portee::ligneJouee (t, partieAccords, false, 4.0);
        const auto basse = portee::ligneJouee (t, partieBasse, false, 4.0);
        const auto arpege = portee::ligneJouee (t, partieArpege, false, 4.0);
        const auto melodie = portee::ligneJouee (t, partieMelodie, false, 4.0);
        const auto batterie = portee::ligneJouee (t, partieBatterie, false, 4.0);
        bool justes = accords.valide && static_cast<int> (accords.notes.size()) == 3 * t.cases && accords.attaques == t.cases;
        for (const auto& n : accords.notes)
        {
            const int k = static_cast<int> (n.debut);
            static constexpr int naturels[7] { 0, 2, 4, 5, 7, 9, 11 };
            justes = justes && std::abs (n.debut - static_cast<float> (k)) < 1.0e-4f && std::abs (n.fin - static_cast<float> (k + 1)) < 1.0e-4f
                     && (n.octave + 1) * 12 + naturels[n.lettre] + n.alteration == n.hauteur && n.pas == portee::pas (n.lettre, n.octave);
        }
        verifier (justes && basse.valide && basse.cleDeFa && static_cast<int> (basse.notes.size()) == t.nbBasse && basse.attaques == 4 * t.cases
                      && arpege.valide && static_cast<int> (arpege.notes.size()) == t.nbArpege && ! arpege.cleDeFa
                      && melodie.valide && static_cast<int> (melodie.notes.size()) == t.nbMelodie
                      && batterie.valide && static_cast<int> (batterie.notes.size()) == t.nbBatterie,
                  "etape W : partition, chaque portee porte ce que joue son role (accords par case, lignes de basse, d'arpege, de melodie, frappes)",
                  juce::String (static_cast<int> (accords.notes.size())) + " " + juce::String (static_cast<int> (basse.notes.size())) + " "
                      + juce::String (static_cast<int> (arpege.notes.size())));
        // Un motif rythme (pas le plaque) : les accords s'ecrivent a chaque frappe, pas en une seule note par case.
        b.regler ("motif", 3.0f);
        b.plugin->chef().attendre (20000);
        const auto t2 = b.plugin->chef().derniere();
        const auto rythmes = portee::ligneJouee (t2, partieAccords, false, 4.0);
        verifier (t2.nbFrappes > 1 && rythmes.attaques > t2.cases, "etape W : partition, un motif d'accords s'ecrit frappe par frappe",
                  juce::String (rythmes.attaques));
    }

    // L'interface : bandeau superieur, cinq portees, clic sur une portee = role, muet, x et +, pupitre.
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chef = std::make_unique<Banc>();
        Banc pupitre;
        chef->regler ("basse_jeu", 5.0f); // marchante
        chef->regler ("temoin", 40.0f);
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (partieBasse));
        chef->tete.lecture = false;
        chef->bloc();
        chef->total = 0;
        chef->tete.lecture = true;
        chef->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        for (int i = 0; i < 3; ++i)
        {
            chef->plugin->synchroniserRoles();
            pupitre.plugin->synchroniserRoles();
        }
        for (int i = 0; i < 230; ++i) // dans la deuxieme case
        {
            chef->bloc();
            pupitre.bloc();
        }
        const auto dessiner = [] (juce::Component& c) { juce::ignoreUnused (c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f)); };
        const auto cliquer = [] (Cycle& cycle, juce::Point<float> point)
        {
            const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), point, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      &cycle, &cycle, juce::Time::getCurrentTime(), point, juce::Time::getCurrentTime(), 1, false);
            cycle.mouseUp (e);
        };
        const auto doubleCliquer = [] (Cycle& cycle, juce::Point<float> point) // etape AA : le role joue
        {
            const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), point, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      &cycle, &cycle, juce::Time::getCurrentTime(), point, juce::Time::getCurrentTime(), 2, false);
            cycle.mouseDoubleClick (e);
        };

        std::unique_ptr<juce::AudioProcessorEditor> ed (chef->plugin->createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        juce::String detail;
        if (editeur != nullptr)
        {
            auto& p = *chef->plugin;
            auto& cycle = editeur->cycleInterne();
            editeur->choisirEchelle (1.0f);
            editeur->adapter();
            dessiner (*ed);
            const auto t = p.tableVue();
            // En-tete (etape BA1) : Changements a trois cases, Taille en cases 100 a 200 % (100 allume), ecoute, tout dans
            // l'en-tete d'une ligne.
            // Etape CB (R2) : Taille en menu, 50 a 200 % (100 choisi).
            auto& tc = editeur->menuTaille();
            const bool bandeau = editeur->cransRedemarrage().options.size() == 3 && editeur->cransRedemarrage().isVisible()
                                 && tc.getNumItems() == PluginEditor::nbPaliers && tc.getItemText (0) == "50 %" && tc.getItemText (7) == "200 %"
                                 && tc.getSelectedId() == PluginEditor::palierCent + 1 && tc.isVisible() && editeur->curseurEcoute().isVisible()
                                 && editeur->cransRedemarrage().getBottom() <= droz::ui::metrics::header && tc.getBottom() <= droz::ui::metrics::header
                                 && editeur->curseurEcoute().getBottom() <= droz::ui::metrics::header;
            // Cinq portees, chacune avec ses notes ; les boutons dans leur rangee.
            bool portees = cycle.porteesDessinees == nbRoles && cycle.batterieDessinee == t.nbBatterie;
            for (const int r : { partieAccords, partieBasse, partieArpege, partieMelodie })
                portees = portees && cycle.notesDessinees[static_cast<size_t> (r)] == static_cast<int> (cycle.ligne (r, t).notes.size())
                          && cycle.notesDessinees[static_cast<size_t> (r)] > 0;
            const auto geo = cycle.geometrie (t);
            bool boutons = geo.n == nbRoles;
            for (int i = 0; i < geo.n; ++i)
            {
                const auto& r = geo.rangees[static_cast<size_t> (i)];
                const bool b = r.role == Cycle::ordre[i] && cycle.boutonMuet (r.role).isVisible()
                          && cycle.boutonRetirer (r.role).isVisible() == (r.role == p.roleAfficheVu()) // etape EA : x sur la voix choisie
                          && r.zone.toNearestInt().contains (cycle.boutonMuet (r.role).getBounds()) && r.zone.getHeight() > 22.0f; // etape AN : six portees (30 avant)
                if (! b)
                    std::printf ("    W rangee %d : role %d, hauteur %.1f, muet %s dans %s\n", i, r.role, r.zone.getHeight(),
                                 cycle.boutonMuet (r.role).getBounds().toString().toRawUTF8(), r.zone.toNearestInt().toString().toRawUTF8());
                boutons = boutons && b;
            }
            boutons = boutons && ! cycle.boutonAjouter().isVisible();
            ecrire (*ed, "compost-w-chef-100.png", 2.0f);
            // Clic sur le nom d'une portee : le role de la piste, et ses reglages dans le cadre du bas.
            const auto nomDe = [&] (int role) { const auto* r = cycle.geometrie (p.tableVue()).rangeeDe (role); return juce::Point<float> (r->zone.getX() + 30.0f, r->zone.getCentreY()); };
            // Etape AA puis AB2 (question 1, reponse a) : un clic AFFICHE la portee (ses reglages), le role joue ne change pas,
            // un double-clic sur le nom non plus ; seul le menu "joue" de l'en-tete le change.
            cliquer (cycle, nomDe (partieArpege));
            p.synchroniserPartie();
            editeur->adapter();
            // Etape DG : un clic choisit la voix (les huit restent) ; un double-clic sur le nom la montre seule, en grand ; un
            // second les remet toutes.
            const bool toutes = cycle.voixSeule() < 0 && p.roleAfficheVu() == partieArpege;
            doubleCliquer (cycle, nomDe (partieArpege));
            p.synchroniserPartie();
            const bool seule = toutes && cycle.voixSeule() == partieArpege;
            doubleCliquer (cycle, nomDe (partieArpege));
            p.synchroniserPartie();
            const bool affiche = seule && cycle.voixSeule() < 0 && p.roleAfficheVu() == partieArpege && p.roleDeLaPiste() == partieAccords
                                 && editeur->menuVitesse().isVisible() && editeur->menuJoue().getSelectedId() == partieAccords + 1;
            editeur->menuJoue().setSelectedId (partieArpege + 1, juce::sendNotificationSync);
            p.synchroniserPartie();
            editeur->adapter();
            const bool versArpege = affiche && p.roleDeLaPiste() == partieArpege && p.roleAfficheVu() == partieArpege && editeur->menuMotif().isVisible()
                                    && editeur->selecteurOuvert().indice() < 0;
            // Clic dans une case de la portee Melodie : elle s'affiche (le role joue reste Arpege) et le selecteur s'ouvre sur la case.
            {
                const auto g = cycle.geometrie (p.tableVue());
                const auto* r = g.rangeeDe (partieMelodie);
                cliquer (cycle, { g.xCases + 2.5f * g.largeurCase, r->zone.getBottom() - 3.0f });
            }
            p.synchroniserPartie();
            const bool versMelodie = p.roleAfficheVu() == partieMelodie && p.roleDeLaPiste() == partieArpege && editeur->selecteurOuvert().isVisible()
                                     && editeur->selecteurOuvert().indice() == 2;
            // Clic sur un chiffrage : la case, sans changer de role.
            editeur->selecteurOuvert().fermer();
            {
                const auto g = cycle.geometrie (p.tableVue());
                cliquer (cycle, { g.xCases + 0.5f * g.largeurCase, g.chiffrages.getCentreY() });
            }
            const bool chiffrage = p.roleAfficheVu() == partieMelodie && editeur->selecteurOuvert().indice() == 0;
            editeur->adapter();
            for (const auto fin = juce::Time::getMillisecondCounter() + 20000; ! editeur->selecteurOuvert().relever() && juce::Time::getMillisecondCounter() < fin;)
                juce::Thread::sleep (10);
            ecrire (*ed, "compost-w-chef-selecteur.png", 2.0f);
            editeur->selecteurOuvert().fermer();
            editeur->menuJoue().setSelectedId (partieAccords + 1, juce::sendNotificationSync);
            p.synchroniserPartie();
            editeur->adapter();
            const bool retour = p.roleDeLaPiste() == partieAccords && p.roleAfficheVu() == partieAccords && editeur->menuMotif().isVisible();
            // Muet par le haut-parleur ; x retire la portee (role muet, reglages gardes), + la remet.
            cycle.boutonMuet (partieBasse).setToggleState (true, juce::sendNotificationSync);
            const bool muet = p.muet (partieBasse);
            cycle.boutonMuet (partieBasse).setToggleState (false, juce::sendNotificationSync);
            const float gate = p.apvts.getRawParameterValue ("arpege_gate")->load();
            cycle.retirer (partieArpege);
            dessiner (*ed);
            const bool retiree = cycle.porteesDessinees == nbRoles - 1 && p.muet (partieArpege) && ! p.muet (partieBasse) && cycle.boutonAjouter().isVisible()
                                 && ! cycle.boutonMuet (partieArpege).isVisible() && cycle.rolesAbsents() == std::vector<int> { partieArpege };
            ecrire (*ed, "compost-w-chef-sans-arpege.png", 2.0f);
            cycle.ajouter (partieArpege);
            dessiner (*ed);
            const bool remise = cycle.porteesDessinees == nbRoles && ! p.muet (partieArpege) && ! cycle.boutonAjouter().isVisible()
                                && p.apvts.getRawParameterValue ("arpege_gate")->load() == gate;
            // La derniere portee ne se retire pas ; retirer celle du role de la piste fait passer la piste a la premiere qui reste.
            for (const int r : { partieNappe, partieContrechant, partieFx, partieBasse, partieArpege, partieMelodie, partieBatterie }) // etape AN : + la nappe ; AO : + le contrechant ; CF : + les FX
                cycle.retirer (r);
            cycle.retirer (partieAccords);
            const bool derniere = p.porteesVues() == (1 << partieAccords) && ! cycle.boutonRetirer (partieAccords).isVisible();
            for (const int r : { partieBasse, partieArpege, partieMelodie, partieBatterie }) // la nappe et le contrechant restent retires
                cycle.ajouter (r);
            cycle.retirer (partieAccords);
            p.synchroniserPartie();
            const bool passe = p.roleDeLaPiste() == partieMelodie; // etape BA2 : la premiere qui reste, par registre
            cycle.ajouter (partieNappe);
            cycle.ajouter (partieContrechant);
            cycle.ajouter (partieFx); // etape CF
            cycle.ajouter (partieAccords);
            p.choisirRole (partieAccords);
            p.synchroniserPartie();
            // Taille : 50 % (au coin : aucune case allumee), la page reste dessinee a la taille de base ; 150 % pour la capture.
            editeur->choisirEchelle (0.5f);
            editeur->releverTaille();
            const bool petite = ed->getWidth() == PluginEditor::largeurMin && ed->getHeight() == PluginEditor::hauteurMin
                                && editeur->contenuInterne().getWidth() == PluginEditor::largeurBase && editeur->menuTaille().getSelectedId() == 1;
            editeur->choisirEchelle (1.5f);
            editeur->adapter();
            ecrire (*ed, "compost-w-chef-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
            ok = bandeau && portees && boutons && versArpege && versMelodie && chiffrage && retour && muet && retiree && remise && derniere && passe && petite;
            for (const bool x : { bandeau, portees, boutons, versArpege, versMelodie, chiffrage, retour, muet, retiree, remise, derniere, passe, petite })
                detail << static_cast<int> (x);
        }
        verifier (ok, "etape W : interface du chef (bandeau, cinq portees, clic = role, selecteur, muet, x et +, taille 50 %)", detail);
        chef->plugin->editorBeingDeleted (ed.get());
        ed.reset();

        // Pupitre Basse (etape AB2, question 2 a) : sa portee ouverte, les autres repliees ; ni x ni + ; un clic sur une portee
        // repliee l'ouvre (ses reglages) sans changer le role joue ; le menu "joue" change le role.
        for (int i = 0; i < 3; ++i)
        {
            chef->plugin->synchroniserRoles();
            pupitre.plugin->synchroniserRoles();
        }
        std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
        auto* editeurP = dynamic_cast<PluginEditor*> (edP.get());
        bool okP = editeurP != nullptr;
        if (editeurP != nullptr)
        {
            auto& cycle = editeurP->cycleInterne();
            editeurP->adapter();
            dessiner (*edP);
            const auto geoP = cycle.geometrie (pupitre.plugin->tableVue());
            const auto* melodieRepliee = geoP.rangeeDe (partieMelodie);
            okP = cycle.porteesDessinees == 1 && cycle.porteesRepliees == geoP.n - 1 && geoP.n == nbRoles
                  && geoP.rangeeDe (partieBasse) != nullptr && ! geoP.rangeeDe (partieBasse)->repliee
                  && melodieRepliee != nullptr && melodieRepliee->repliee && melodieRepliee->zone.getHeight() < 30.0f
                  && ! cycle.boutonRetirer (partieBasse).isVisible() && ! cycle.boutonAjouter().isVisible()
                  && cycle.boutonMuet (partieBasse).isVisible() && ! editeurP->listeProgressions().isVisible() && ! editeurP->boutonDe().isVisible()
                  && editeurP->cransRedemarrage().isVisible();
            ecrire (*edP, "compost-w-pupitre-100.png", 2.0f);
            editeurP->choisirEchelle (1.5f);
            editeurP->adapter();
            ecrire (*edP, "compost-w-pupitre-150.png", 1.0f);
            editeurP->choisirEchelle (1.0f);
            // Clic sur la portee repliee de la Melodie : elle s'ouvre, ses reglages s'affichent, la piste joue toujours la basse.
            cliquer (cycle, { melodieRepliee->zone.getX() + 30.0f, melodieRepliee->zone.getCentreY() });
            pupitre.plugin->synchroniserPartie();
            editeurP->adapter();
            dessiner (*edP);
            const auto geoM = cycle.geometrie (pupitre.plugin->tableVue());
            const bool ouverte = pupitre.plugin->roleAfficheVu() == partieMelodie && pupitre.plugin->roleDeLaPiste() == partieBasse
                                 && ! geoM.rangeeDe (partieMelodie)->repliee && geoM.rangeeDe (partieBasse)->repliee
                                 && editeurP->menuEtendue().isVisible() && cycle.notesDessinees[static_cast<size_t> (partieMelodie)] > 0;
            editeurP->menuJoue().setSelectedId (partieBatterie + 1, juce::sendNotificationSync);
            pupitre.plugin->synchroniserPartie();
            dessiner (*edP);
            okP = okP && ouverte && pupitre.plugin->roleDeLaPiste() == partieBatterie && cycle.porteesDessinees == 1
                  && cycle.geometrie (pupitre.plugin->tableVue()).rangeeDe (partieBatterie) != nullptr
                  && ! cycle.geometrie (pupitre.plugin->tableVue()).rangeeDe (partieBatterie)->repliee;
            editeurP->adapter();
            ecrire (*edP, "compost-w-pupitre-batterie.png", 2.0f);
        }
        verifier (okP, "etapes W, AA et AB2 : interface du pupitre (sa portee ouverte, les autres repliees, ni x ni +, clic = afficher, menu joue)");
        pupitre.plugin->editorBeingDeleted (edP.get());
        edP.reset();
        for (auto* x : { chef.get(), &pupitre })
        {
            x->tete.lecture = false;
            x->bloc();
        }
        chef.reset();
    }

    // Rendu d'ecoute (COMPOST_CAPTURE) : le son de l'Ecoute, sans aucun synthe : un chef aux accords, un pupitre Basse
    // (pulsee, Suit le kick), un pupitre Batterie ; 4 mesures de rock, 4 de house, 4 de funk, a 120 BPM.
    if (capture.isNotEmpty())
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chef = std::make_unique<Banc>();
        Banc basse, batterie;
        for (auto* x : { chef.get(), &basse, &batterie })
        {
            x->tete.bpm = 120.0;
            x->regler ("temoin", 55.0f);
            x->regler ("redemarrage", 1.0f);
        }
        chef->regler ("basse_jeu", 2.0f);
        chef->regler ("batterie_basse_kick", 1.0f);
        chef->regler ("batterie_remplissage", 1.0f);
        basse.regler ("mode", 1.0f);
        basse.regler ("partie", static_cast<float> (partieBasse));
        batterie.regler ("mode", 1.0f);
        batterie.plugin->choisirRole (partieBatterie);
        chef->tete.lecture = false;
        chef->bloc();
        chef->total = 0;
        chef->tete.lecture = true;
        chef->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        const int blocsParPartie = static_cast<int> (4.0 * 2.0 * 48000.0 / 512.0);
        juce::AudioBuffer<float> rendu (2, 3 * blocsParPartie * 512 + 48000);
        rendu.clear();
        int ecrit = 0;
        const auto jouer = [&] (int blocs)
        {
            for (int i = 0; i < blocs; ++i)
            {
                for (auto* x : { chef.get(), &basse, &batterie })
                {
                    juce::AudioBuffer<float> audio (2, 512);
                    juce::MidiBuffer m;
                    x->tete.ppq = static_cast<double> (x->position) / 48000.0 * x->tete.bpm / 60.0;
                    x->plugin->processBlock (audio, m);
                    if (x->tete.lecture)
                        x->position += 512;
                    for (int c = 0; c < 2; ++c)
                        rendu.addFrom (c, ecrit, audio, c, 0, 512);
                }
                ecrit += 512;
            }
        };
        const float patrons[3] = { 4.0f, 1.0f, 6.0f };
        for (int partie = 0; partie < 3; ++partie)
        {
            const auto numero = partage().diffusion.derniere (partage().meneur.load()).numero;
            chef->regler ("batterie_patron", patrons[partie]);
            chef->plugin->chef().attendre (20000);
            attendreDiffusion (numero);
            jouer (blocsParPartie);
        }
        for (auto* x : { chef.get(), &basse, &batterie })
            x->tete.lecture = false;
        jouer (90);
        juce::File f = juce::File (capture).getChildFile ("w-ecoute-batterie.wav");
        f.deleteFile();
        if (auto flux = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            if (auto ecrivain = juce::WavAudioFormat().createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (48000.0).withNumChannels (2).withBitsPerSample (16)))
                ecrivain->writeFromAudioSampleBuffer (rendu, 0, ecrit);
        chef.reset();
    }
}

/** Etape WB (paliers/CHAINE-5.md) : nouveaux defauts des instances neuves, notes communes de la basse, bandeau des
    motifs (un curseur et un menu par role), selecteur d'accords en bandeau (palette, glisser sur une case, suggestions
    sans clignotement), conduite des voix expliquee. */
void etapeWB()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto idDe = [] (PluginProcessor& p, int rang)
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (p.getParameters()[rang]);
        return r != nullptr ? r->getParameterID() : juce::String();
    };
    const auto lire = [] (PluginProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
    const auto valeur = [&] (PluginProcessor& p, const char* id) { return juce::roundToInt (lire (p, id)); };
    const auto& base = compost_plugin::baseEmbarquee();

    // Instance neuve (retours 12, 13 et 15 de Fx du 04/12) : arpege 1/4, 1 octave, gate 10 % ; notes communes de la
    // basse rejouees (celles des accords restent tenues) ; melodie sans ornement, ambitus au plus bas. Le nouveau
    // reglage est declare apres tous les autres.
    {
        PluginProcessor neuf;
        verifier (juce::String (vitessesArpege[valeur (neuf, "arpege_vitesse")]) == "1/4" && valeur (neuf, "arpege_octaves") == 1
                      && std::abs (lire (neuf, "arpege_gate") - 0.10f) < 1.0e-6f && valeur (neuf, "communes_basse") == 1 && valeur (neuf, "communes") == 0
                      && std::abs (lire (neuf, "melodie_ornements")) < 1.0e-6f && valeur (neuf, "melodie_ambitus") == ambitusMelodieMin
                      && neuf.getParameters().size() >= 55 && idDe (neuf, 54) == "communes_basse" && idDe (neuf, 32) == "partie" && idDe (neuf, 47) == "batterie"
                      && ! neuf.tenirCommunes (partieBasse) && neuf.tenirCommunes (partieAccords),
                  "etape WB : instance neuve : arpege 1/4, 1 octave, gate 10 % ; basse rejouee ; melodie sans ornement, ambitus au plus bas ; communes_basse 55e");
    }

    // Un etat 0.1.11 (sans communes_basse, avec ses reglages d'arpege et de melodie) : la basse prend la valeur de
    // "communes", rien d'autre ne bouge, memes notes.
    for (const float communes : { 0.0f, 1.0f })
    {
        juce::MemoryBlock vieux;
        {
            PluginProcessor p;
            reglagesDAvantWB (p);
            reglagesDAvantY (p);
            p.apvts.getParameter ("communes")->setValueNotifyingHost (communes);
            p.apvts.getParameter ("sortie")->setValueNotifyingHost (1.0f); // la basse et les accords (etape AA : Tous les roles,
            for (const char* muet : { "muet_arpege", "muet_melodie", "muet_batterie", "muet_nappe", "muet_contrechant", "muet_fx" }) // les autres roles muets, comme Banc)
                p.apvts.getParameter (muet)->setValueNotifyingHost (1.0f);
            juce::String erreur;
            p.saisirCase (0, "i", erreur);
            p.saisirCase (1, "VI6", erreur); // la meme basse que la case 1 : une note commune a tenir ou a rejouer
            juce::MemoryBlock bloc;
            p.getStateInformation (bloc);
            auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
            if (auto* e = xml->getChildByAttribute ("id", "communes_basse"))
                xml->removeChildElement (e, true);
            juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        }
        Banc avant, rouvert;
        avant.regler ("communes", communes);
        avant.regler ("communes_basse", communes);
        avant.regler ("sortie", 1.0f);
        {
            juce::String erreur;
            avant.plugin->saisirCase (0, "i", erreur);
            avant.plugin->saisirCase (1, "VI6", erreur);
        }
        // Loin des valeurs de l'etat avant de relire.
        rouvert.regler ("arpege_vitesse", 3.0f);
        rouvert.regler ("arpege_gate", 1.5f);
        rouvert.regler ("melodie_ornements", 0.7f);
        rouvert.regler ("communes_basse", 1.0f - communes);
        rouvert.plugin->setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        rouvert.plugin->synchroniserEmplacement();
        rouvert.plugin->synchroniserPartie();
        avant.plugin->chef().attendre (20000);
        rouvert.plugin->chef().attendre (20000);
        avant.secondes (8.0);
        rouvert.secondes (8.0);
        auto& r = *rouvert.plugin;
        verifier (valeur (r, "communes_basse") == juce::roundToInt (communes) && valeur (r, "arpege_vitesse") == 6 && std::abs (lire (r, "arpege_gate") - 0.8f) < 1.0e-6f
                      && std::abs (lire (r, "melodie_ornements") - 0.2f) < 1.0e-6f && valeur (r, "melodie_ambitus") == 12 && ! avant.evenements.empty()
                      && avant.evenements == rouvert.evenements,
                  communes < 0.5f ? "etape WB : etat 0.1.11 rouvert (Tenues) : basse tenue, reglages gardes, memes notes"
                                  : "etape WB : etat 0.1.11 rouvert (Rejouees) : basse rejouee, reglages gardes, memes notes",
                  juce::String (static_cast<int> (avant.evenements.size())) + " / " + juce::String (static_cast<int> (rouvert.evenements.size())));
    }

    // Notes communes de la basse : deux cases voisines sur la meme note de basse (i puis un accord sur la, impose).
    // Rejouees : une attaque par case ; Tenues : la note continue. Les accords (canal 2) ne changent pas.
    {
        std::vector<Evenement> parReglage[2];
        int casesCycle = 0, memes = 0;
        juce::String pose;
        for (int k = 0; k < 2; ++k)
        {
            Banc b;
            b.regler ("sortie", 1.0f); // 4 voix : basse canal 1 et accords canal 2
            b.regler ("communes_basse", static_cast<float> (k));
            juce::String erreur;
            b.plugin->saisirCase (0, "i", erreur);
            b.plugin->chef().attendre (20000);
            for (const char* x : { "VI6", "iv64", "i6", "VI", "iv" })
            {
                if (! b.plugin->saisirCase (1, x, erreur))
                    continue;
                b.plugin->chef().attendre (20000);
                const auto t = b.plugin->chef().derniere();
                if (t.cases >= 2 && t.hauteurs[0][0] == t.hauteurs[1][0])
                {
                    pose = x;
                    break;
                }
            }
            const auto t = b.plugin->chef().derniere();
            casesCycle = t.cases;
            memes = 0;
            for (int c = 0; c < t.cases; ++c)
                memes += t.hauteurs[c][0] == t.hauteurs[(c + 1) % t.cases][0] ? 1 : 0;
            b.secondes (60.0 / 140.0 * 4.0 * t.cases * 2.0 + 0.5); // deux cycles (une mesure par case)
            parReglage[k] = b.evenements;
        }
        const auto attaques = [] (const std::vector<Evenement>& e, int canal)
        {
            int n = 0;
            for (const auto& x : e)
                n += x.on && x.canal == canal ? 1 : 0;
            return n;
        };
        std::vector<Evenement> accords[2];
        for (int k = 0; k < 2; ++k)
            for (const auto& x : parReglage[k])
                if (x.canal == 2)
                    accords[k].push_back (x);
        verifier (memes > 0 && attaques (parReglage[1], 1) > attaques (parReglage[0], 1) && attaques (parReglage[1], 1) >= 2 * casesCycle
                      && accords[0] == accords[1] && ! accords[0].empty(),
                  "etape WB : notes communes de la basse : Rejouees attaque a chaque case, Tenues prolonge, les accords ne changent pas",
                  pose + ", " + juce::String (memes) + " communes, " + juce::String (attaques (parReglage[0], 1)) + " / " + juce::String (attaques (parReglage[1], 1)));
    }

    // Les echelles des curseurs : tous les motifs (tous les patrons) une fois, du plus simple au plus dense.
    {
        const auto motifs = echelleDesMotifs (base);
        const auto patrons = echelleDesPatrons (base);
        bool croissant = static_cast<int> (motifs.size()) == nbMotifs && static_cast<int> (patrons.size()) == nbPatrons
                         && std::set<int> (motifs.begin(), motifs.end()).size() == motifs.size()
                         && std::set<int> (patrons.begin(), patrons.end()).size() == patrons.size() && ! motifs.empty() && motifs.front() == 0;
        for (size_t i = 1; croissant && i < motifs.size(); ++i)
            croissant = compost::attaquesParMesure (*base.motif (motifsDuPlugin[motifs[i - 1]])) <= compost::attaquesParMesure (*base.motif (motifsDuPlugin[motifs[i]]));
        verifier (croissant, "etape WB : echelles des curseurs : chaque motif et chaque patron une fois, du plus simple au plus dense, le plaque d'abord",
                  juce::String (static_cast<int> (motifs.size())) + " motifs, " + juce::String (static_cast<int> (patrons.size())) + " patrons");
    }

    // L'interface du chef : bandeau des motifs, selecteur en bandeau, glisser un accord sur une case.
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chef = std::make_unique<Banc>();
        Banc pupitre;
        chef->regler ("redemarrage", 0.0f);
        chef->regler ("temoin", 40.0f);
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (partieMelodie));
        // Les reglages d'une instance neuve, pour la capture.
        for (const char* id : { "arpege_vitesse", "arpege_gate", "melodie_ambitus", "melodie_ornements", "communes_basse" })
            if (auto* x = chef->plugin->apvts.getParameter (id))
                x->setValueNotifyingHost (x->getDefaultValue());
        chef->tete.lecture = false;
        chef->bloc();
        chef->total = 0;
        chef->tete.lecture = true;
        chef->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        for (int i = 0; i < 3; ++i)
        {
            chef->plugin->synchroniserRoles();
            pupitre.plugin->synchroniserRoles();
        }
        for (int i = 0; i < 230; ++i) // dans la deuxieme case
        {
            chef->bloc();
            pupitre.bloc();
        }
        const auto dessiner = [] (juce::Component& c) { juce::ignoreUnused (c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f)); };
        const auto attendreSuggestions = [] (Selecteur& sel)
        {
            for (const auto fin = juce::Time::getMillisecondCounter() + 20000; ! sel.relever() && juce::Time::getMillisecondCounter() < fin;)
                juce::Thread::sleep (10);
            return sel.suggestionsRecues();
        };

        std::unique_ptr<juce::AudioProcessorEditor> ed (chef->plugin->createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        juce::String detail;
        if (editeur != nullptr)
        {
            auto& p = *chef->plugin;
            auto& cycle = editeur->cycleInterne();
            auto& sel = editeur->selecteurOuvert();
            editeur->adapter();
            dessiner (*ed);

            // Etape DG : chaque voix a sa barre de motif et son menu (la fleche au bout) sur sa ligne, son clip, et ses autres
            // reglages dans le bandeau.
            bool niveau = true;
            for (int r = 0; r < nbRoles; ++r)
            {
                auto& g = editeur->glisseDuRole (r);
                auto& menu = editeur->menuDuRole (r);
                niveau = niveau && menu.isVisible() && g.isVisible() && editeur->clipDuRole (r).isVisible() && menu.getX() >= g.getRight()
                         && menu.getY() == g.getY() && g.getTooltip().isNotEmpty() && menu.getTooltip().isNotEmpty();
            }
            // Dans l'ordre des portees, de haut en bas.
            for (int i = 1; i < nbRoles; ++i)
                niveau = niveau && editeur->menuDuRole (Cycle::ordre[i]).getY() > editeur->menuDuRole (Cycle::ordre[i - 1]).getBottom();
            // Les menus disent le motif en clair et rangent par categories (les intitules ne comptent pas dans les options).
            const bool menus = editeur->menuDuRole (partieBasse).getNumItems() == nbJeuxBasse && editeur->menuDuRole (partieArpege).getNumItems() == nbOrdresArpege
                               && editeur->menuDuRole (partieMelodie).getNumItems() == nbDensitesMelodie && editeur->menuDuRole (partieAccords).getNumItems() == nbMotifs
                               && editeur->menuDuRole (partieBatterie).getNumItems() == nbPatrons && editeur->menuDuRole (partieAccords).getText().startsWith ("Plaqu")
                               && editeur->menuDuRole (partieBasse).getText() == "Suivre le motif" && editeur->menuDuRole (partieMelodie).getText() == "Rondes"; // etape ZM
            // Le curseur passe d'un motif au suivant : la position k regle le k-ieme de l'echelle, le menu suit ; un
            // reglage change ailleurs (automation) deplace le curseur.
            const auto motifs = echelleDesMotifs (base);
            const auto patrons = echelleDesPatrons (base);
            auto& glisseAccords = editeur->glisseDuRole (partieAccords);
            glisseAccords.setValue (3.0, juce::sendNotificationSync);
            bool glisse = valeur (p, "motif") == motifs[3] && editeur->menuDuRole (partieAccords).getSelectedId() == motifs[3] + 1
                          && juce::roundToInt (glisseAccords.getMaximum()) == nbMotifs - 1;
            glisseAccords.setValue (0.0, juce::sendNotificationSync);
            glisse = glisse && valeur (p, "motif") == 0;
            p.apvts.getParameter ("batterie_patron")->setValueNotifyingHost (p.apvts.getParameter ("batterie_patron")->convertTo0to1 (static_cast<float> (patrons.back())));
            glisse = glisse && juce::roundToInt (editeur->glisseDuRole (partieBatterie).getValue()) == nbPatrons - 1;
            editeur->glisseDuRole (partieBatterie).setValue (0.0, juce::sendNotificationSync);
            glisse = glisse && valeur (p, "batterie_patron") == patrons.front();
            p.apvts.getParameter ("batterie_patron")->setValueNotifyingHost (p.apvts.getParameter ("batterie_patron")->getDefaultValue());
            editeur->glisseDuRole (partieBasse).setValue (2.0, juce::sendNotificationSync);
            // Etape YB : la basse aussi suit une echelle (du plus simple au plus dense), le menu range par familles.
            glisse = glisse && valeur (p, "basse_jeu") == echelleDesJeuxBasse()[2] && editeur->menuDuRole (partieBasse).getSelectedId() == echelleDesJeuxBasse()[2] + 1;
            editeur->glisseDuRole (partieBasse).setValue (0.0, juce::sendNotificationSync);
            editeur->glisseDuRole (partieArpege).setValue (8.0, juce::sendNotificationSync);
            glisse = glisse && valeur (p, "arpege_ordre") == 8 && editeur->menuDuRole (partieArpege).getText() == "Alberti";
            editeur->glisseDuRole (partieArpege).setValue (0.0, juce::sendNotificationSync);
            editeur->glisseDuRole (partieMelodie).setValue (0.0, juce::sendNotificationSync);
            glisse = glisse && valeur (p, "melodie_densite") == 0;
            editeur->glisseDuRole (partieMelodie).setValue (2.0, juce::sendNotificationSync);
            chef->plugin->chef().attendre (20000);

            // Etape DG : choisir une voix l'affiche (ses reglages, dans le bandeau) ; rien d'autre ne bouge.
            const auto cliquerNom = [&] (int role)
            {
                editeur->choisirVoix (role);
                p.synchroniserPartie();
                editeur->adapter();
            };
            const auto boundsCycle = cycle.getBounds();
            const auto boundsSel = sel.getBounds();
            cliquerNom (partieArpege);
            // Etape AA puis AB2 : un clic affiche le role (ses reglages) ; un double-clic ne le fait plus jouer (menu "joue").
            const bool afficheSeul = p.roleAfficheVu() == partieArpege && p.roleDeLaPiste() == partieAccords;
            {
                auto& contenu = editeur->contenuInterne();
                const auto point = editeur->menuDuRole (partieArpege).getBounds().getCentre().toFloat();
                const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), point, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                          &contenu, &contenu, juce::Time::getCurrentTime(), point, juce::Time::getCurrentTime(), 2, false);
                contenu.mouseDoubleClick (e);
                p.synchroniserPartie();
                editeur->adapter();
            }
            const bool nom = afficheSeul && p.roleDeLaPiste() == partieAccords && cycle.getBounds() == boundsCycle && sel.getBounds() == boundsSel;
            cliquerNom (partieAccords);
            p.choisirRole (partieAccords);
            p.synchroniserPartie();
            editeur->adapter();
            // Conduite des voix : l'info-bulle dit l'effet des deux choix (retour 11).
            const auto conduite = dynamic_cast<Crans*> (editeur->controlesDeLigne (partieAccords).front())->getTooltip();
            const bool phrase = p.roleDeLaPiste() == partieAccords && conduite.contains ("Classique") && conduite.contains ("En bloc");

            // Selecteur : un bandeau toujours la. Sans case : la palette (mode et emprunts), un clic fait entendre et ne
            // pose rien.
            const bool palette = sel.isVisible() && sel.indice() < 0 && sel.nbDuMode() == 7 && sel.nbEmprunts() > 0 && sel.nbSuggestions() == 0
                                 && sel.getHeight() == Selecteur::hauteur && ! sel.getBounds().intersects (cycle.getBounds()) && sel.getY() >= cycle.getBottom();
            sel.cliquer (sel.chiffrageDuMode (3));
            bool rienPose = true;
            for (int i = 0; i < accordsMax; ++i)
                rienPose = rienPose && p.casesSaisies()[static_cast<size_t> (i)][0] == 0;
            ecrire (*ed, "compost-wb-chef-palette.png", 2.0f);

            // Une case choisie : ses suggestions arrivent, rien ne bouge (memes places, memes boutons du mode).
            auto* boutonAvant = sel.boutonDuMode (0); // pris dans la palette : il doit rester le meme, case choisie ou non
            const int creesAvant = sel.boutonsCrees;
            editeur->ouvrirSelecteur (1);
            const bool gardes = sel.boutonsCrees == creesAvant;
            const bool recues = attendreSuggestions (sel);
            const int n1 = sel.nbSuggestions();
            const bool caseChoisie = recues && sel.indice() == 1 && cycle.ouverte == 1 && n1 > 0 && sel.getBounds() == boundsSel && cycle.getBounds() == boundsCycle
                                     && sel.boutonDuMode (0) == boutonAvant && gardes && sel.boutonsCrees == creesAvant + n1 && ! sel.suggestionsAttenuees();
            dessiner (*ed);
            ecrire (*ed, "compost-wb-chef-100.png", 2.0f);
            // Autre case : les anciennes suggestions restent, attenuees et pas cliquables, jusqu'aux nouvelles.
            editeur->ouvrirSelecteur (2);
            const bool attenuees = sel.suggestionsAttenuees() && sel.nbSuggestions() == n1 && sel.boutonSuggestion (0) != nullptr
                                   && ! sel.boutonSuggestion (0)->isEnabled() && sel.boutonDuMode (0) == boutonAvant && sel.getBounds() == boundsSel;
            ecrire (*ed, "compost-wb-chef-attente.png", 2.0f);
            const bool arrivees = attendreSuggestions (sel) && ! sel.suggestionsAttenuees() && sel.nbSuggestions() > 0
                                  && sel.boutonSuggestion (0)->isEnabled() && sel.indice() == 2;

            // Glisser un accord sur une case : la partition l'accepte (chef), la case visee est la bonne, l'accord est
            // garde et la case devient la case choisie. Un accord illisible : la case reste libre, le bandeau le dit.
            const auto g = cycle.geometrie (p.tableVue());
            const auto point = juce::Point<float> (g.xCases + 3.5f * g.largeurCase, g.rangees[1].zone.getCentreY()).toInt();
            const juce::DragAndDropTarget::SourceDetails accord (juce::String (Cycle::prefixeAccord) + "iv", nullptr, point);
            const juce::DragAndDropTarget::SourceDetails autre ("un fichier", nullptr, point);
            int caseDepot = -1;
            juce::String accordDepot;
            const auto depot = cycle.depot;
            cycle.depot = [&] (int k, const juce::String& x) { caseDepot = k; accordDepot = x; };
            const bool interesse = cycle.isInterestedInDragSource (accord) && ! cycle.isInterestedInDragSource (autre) && depot != nullptr;
            cycle.itemDragMove (accord);
            const bool visee = cycle.visee == 3;
            cycle.itemDropped (accord);
            cycle.depot = depot;
            const bool lache = caseDepot == 3 && accordDepot == "iv" && cycle.visee < 0;
            editeur->poserAccord (3, "iv");
            p.chef().attendre (20000);
            const bool pose = std::string (p.casesSaisies()[3].data()) == "iv" && sel.indice() == 3 && cycle.ouverte == 3;
            editeur->poserAccord (0, "zzz");
            const bool refuse = p.casesSaisies()[0][0] == 0 && sel.indice() == 0 && sel.detail().isNotEmpty() && ! sel.detail().startsWith ("Libre");
            attendreSuggestions (sel);
            sel.fermer();
            const bool lachee = sel.isVisible() && sel.indice() < 0 && cycle.ouverte < 0 && sel.nbSuggestions() == 0 && sel.getBounds() == boundsSel;
            juce::String erreur;
            p.saisirCase (3, {}, erreur);
            p.chef().attendre (20000);

            editeur->choisirEchelle (1.5f);
            editeur->adapter();
            editeur->ouvrirSelecteur (1);
            attendreSuggestions (sel);
            ecrire (*ed, "compost-wb-chef-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
            sel.fermer();

            ok = niveau && menus && glisse && nom && phrase && palette && rienPose && caseChoisie && attenuees && arrivees && interesse && visee && lache && pose
                 && refuse && lachee;
            for (const bool x : { niveau, menus, glisse, nom, phrase, palette, rienPose, caseChoisie, attenuees, arrivees, interesse, visee, lache, pose, refuse, lachee })
                detail << static_cast<int> (x);
        }
        verifier (ok, "etape WB : interface du chef (motifs au meme niveau, curseurs et menus, nom = role, phrase, palette, case, attente, glisser, depot)", detail);
        chef->plugin->editorBeingDeleted (ed.get());
        ed.reset();

        // Pupitre Melodie : son motif seul (curseur, menu, clip) et ses autres reglages a cote ; pas de selecteur ; la
        // partition n'accepte pas d'accord glisse.
        for (int i = 0; i < 3; ++i)
        {
            chef->plugin->synchroniserRoles();
            pupitre.plugin->synchroniserRoles();
        }
        std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
        auto* editeurP = dynamic_cast<PluginEditor*> (edP.get());
        bool okP = editeurP != nullptr;
        if (editeurP != nullptr)
        {
            editeurP->adapter();
            dessiner (*edP);
            int visibles = 0;
            for (int r = 0; r < nbRoles; ++r)
                visibles += editeurP->glisseDuRole (r).isVisible() && editeurP->menuDuRole (r).isVisible() && editeurP->clipDuRole (r).isVisible() ? 1 : 0;
            const juce::DragAndDropTarget::SourceDetails accord (juce::String (Cycle::prefixeAccord) + "iv", nullptr, { 500, 100 });
            okP = visibles == 1 && editeurP->glisseDuRole (partieMelodie).isVisible() && ! editeurP->selecteurOuvert().isVisible()
                  && ! editeurP->cycleInterne().isInterestedInDragSource (accord);
            bool rienDeGrise = true;
            for (auto* enfant : editeurP->contenuInterne().getChildren())
                rienDeGrise = rienDeGrise && (! enfant->isVisible() || enfant->isEnabled());
            okP = okP && rienDeGrise;
            ecrire (*edP, "compost-wb-pupitre-100.png", 2.0f);
        }
        verifier (okP, "etape WB : pupitre : le motif de son role seul, ses reglages a cote, pas de selecteur, rien de grise");
        pupitre.plugin->editorBeingDeleted (edP.get());
        edP.reset();
        chef.reset();
    }

    // Rendu d'ecoute (COMPOST_CAPTURE) : le son de l'Ecoute, sans synthe : un chef aux accords, des pupitres Basse,
    // Arpege et Melodie, 120 BPM, la case 2 imposee (VI6 : la meme basse que la case 1). Quatre mesures avec les
    // reglages d'une instance 0.1.11, puis quatre avec ceux d'une instance neuve de la 0.1.12.
    if (capture.isNotEmpty())
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chef = std::make_unique<Banc>();
        Banc basse, arpege, melodie;
        Banc* tous[] = { chef.get(), &basse, &arpege, &melodie };
        for (auto* x : tous)
        {
            x->tete.bpm = 120.0;
            x->regler ("temoin", 45.0f);
        }
        basse.regler ("mode", 1.0f);
        basse.regler ("partie", static_cast<float> (partieBasse));
        arpege.regler ("mode", 1.0f);
        arpege.regler ("partie", static_cast<float> (partieArpege));
        melodie.regler ("mode", 1.0f);
        melodie.regler ("partie", static_cast<float> (partieMelodie));
        juce::String erreur;
        chef->plugin->saisirCase (0, "i", erreur);
        chef->plugin->saisirCase (1, "VI6", erreur);
        chef->tete.lecture = false;
        chef->bloc();
        chef->total = 0;
        chef->tete.lecture = true;
        chef->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        const int blocsParPartie = static_cast<int> (4.0 * 2.0 * 48000.0 / 512.0);
        juce::AudioBuffer<float> rendu (2, 2 * blocsParPartie * 512 + 48000);
        rendu.clear();
        int ecrit = 0;
        const auto jouer = [&] (int blocs)
        {
            for (int i = 0; i < blocs; ++i)
            {
                for (auto* x : tous)
                {
                    juce::AudioBuffer<float> audio (2, 512);
                    juce::MidiBuffer m;
                    x->tete.ppq = static_cast<double> (x->position) / 48000.0 * x->tete.bpm / 60.0;
                    x->plugin->processBlock (audio, m);
                    if (x->tete.lecture)
                        x->position += 512;
                    for (int c = 0; c < 2; ++c)
                        rendu.addFrom (c, ecrit, audio, c, 0, 512);
                }
                ecrit += 512;
            }
        };
        const auto suivre = [&]
        {
            for (int i = 0; i < 3; ++i)
                for (auto* x : tous)
                    x->plugin->synchroniserRoles();
        };
        suivre();
        jouer (blocsParPartie);
        {
            const auto numero = partage().diffusion.derniere (partage().meneur.load()).numero;
            for (const char* id : { "arpege_vitesse", "arpege_gate", "melodie_ambitus", "melodie_ornements" })
                if (auto* x = chef->plugin->apvts.getParameter (id))
                    x->setValueNotifyingHost (x->getDefaultValue());
            basse.regler ("communes_basse", 1.0f);
            chef->plugin->chef().attendre (20000);
            attendreDiffusion (numero);
            suivre();
        }
        jouer (blocsParPartie);
        for (auto* x : tous)
            x->tete.lecture = false;
        jouer (90);
        juce::File f = juce::File (capture).getChildFile ("wb-defauts.wav");
        f.deleteFile();
        if (auto flux = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            if (auto ecrivain = juce::WavAudioFormat().createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (48000.0).withNumChannels (2).withBitsPerSample (16)))
                ecrivain->writeFromAudioSampleBuffer (rendu, 0, ecrit);
        chef.reset();
    }
}


//==============================================================================
// Etape X (CHAINE-5.md ; retours 4, 5 et 6 de Fx sur la 0.1.5 et 3 a 6 sur la 0.1.10) : banque de progressions (les
// etiquettes de style sont les poids, recherche rapide), formes du morceau a la place des emplacements, tonalite et mode
// sur leur ligne. Fait quand : la liste est celle du navigateur du moteur (donc de la 0.1.9) ligne a ligne, un etat
// 0.1.x retrouve sa progression et ses emplacements, captures.
void etapeX()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto idDe = [] (PluginProcessor& p, int rang)
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (p.getParameters()[rang]);
        return r != nullptr ? r->getParameterID() : juce::String();
    };
    const auto valeur = [] (PluginProcessor& p, const char* id) { return juce::roundToInt (p.apvts.getRawParameterValue (id)->load()); };
    const auto regler = [] (PluginProcessor& p, const char* id, float v)
    {
        auto* x = p.apvts.getParameter (id);
        x->setValueNotifyingHost (x->convertTo0to1 (v));
    };
    const auto& base = compost_plugin::baseEmbarquee();

    // Instance neuve : "forme" (Boucle) et "enchainer" (coupe) declares apres tous les autres.
    {
        PluginProcessor neuf;
        verifier (neuf.getParameters().size() >= 57 && idDe (neuf, 55) == "forme" && idDe (neuf, 56) == "enchainer"
                      && idDe (neuf, 54) == "communes_basse" && valeur (neuf, "forme") == 0 && valeur (neuf, "enchainer") == 0
                      && neuf.formeEnBoucle() && neuf.planDeForme().emplacements.size() == 8
                      && neuf.getParameters()[55]->getText (neuf.getParameters()[55]->getValue(), 64) == "Boucle",
                  "etape X : instance neuve : forme (56e, Boucle) et enchainer (57e, coupe)");
    }

    // La banque est la liste du navigateur du moteur (etape U) ligne a ligne : memes progressions dans le meme ordre, memes
    // parts. Pop rock seul (le defaut, la liste de la 0.1.9), puis aucune etiquette allumee (tous les styles).
    for (const bool aucune : { false, true })
    {
        PluginProcessor p;
        if (aucune)
            regler (p, "poids_pop_rock", 0.0f);
        p.chef().attendre (20000);
        std::shared_ptr<const ListeVue> vue;
        const auto fin = juce::Time::getMillisecondCounter() + 30000;
        while (juce::Time::getMillisecondCounter() < fin)
        {
            vue = p.chef().liste();
            if (vue != nullptr && vue->contexte.poids == proportions (poidsEffectifs (p.reglagesParametres().poids)) && vue->lignes.size() >= 500)
                break;
            juce::Thread::sleep (10);
        }
        std::string erreur;
        auto r = p.reglagesParametres();
        const auto demande = demandeDe (base, r, erreur);
        bool memes = vue != nullptr && demande.has_value() && p.chef().erreur().empty();
        int n = 0;
        if (memes)
        {
            const auto nav = compost::navigateur (base, *demande, static_cast<int> (vue->lignes.size()));
            memes = nav && nav.lignes.size() == vue->lignes.size();
            for (size_t i = 0; memes && i < nav.lignes.size(); ++i, ++n)
                memes = nav.lignes[i].entree.cases == vue->lignes[i].cases && std::abs (nav.lignes[i].entree.part - vue->lignes[i].part) < 1.0e-12;
        }
        Poids tous {};
        tous.fill (100);
        verifier (memes && n > 0 && n == static_cast<int> (vue->lignes.size()) && (! aucune || r.poids == tous),
                  aucune ? "etape X : aucune etiquette allumee : tous les styles a parts egales, la liste du navigateur ligne a ligne"
                         : "etape X : pop rock (defaut) : la liste est celle du navigateur du moteur ligne a ligne",
                  juce::String (n) + " lignes");
    }

    // Recherche rapide : les accords tapes a la suite, le dernier en debut de chiffrage, majuscules comprises.
    {
        const juce::StringArray prog { "ii", "V7", "I", "vi" };
        verifier (ListeProgressions::contient (prog, { "ii", "V" }) && ListeProgressions::contient (prog, { "V7", "I", "vi" })
                      && ! ListeProgressions::contient (prog, { "II" }) && ! ListeProgressions::contient (prog, { "V", "I" })
                      && ! ListeProgressions::contient (prog, { "I", "ii" }) && ListeProgressions::contient (prog, {}),
                  "etape X : recherche : accords a la suite, le dernier en debut de chiffrage, ii n'est pas II");
    }

    // L'interface : etiquettes, recherche, formes, bande des parties, tonalite et mode sur leur ligne, rien ne se
    // recouvre.
    {
        auto banc = std::make_unique<Banc>();
        auto& p = *banc->plugin;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr && ed->getHeight() == PluginEditor::hauteurDefaut && PluginEditor::hauteurBase == 820;
        if (editeur != nullptr)
        {
            editeur->adapter();
            auto& liste = editeur->listeProgressions();
            const auto fin = juce::Time::getMillisecondCounter() + 30000;
            while (juce::Time::getMillisecondCounter() < fin && ! (liste.relever() && liste.nbLignes() > 0))
                juce::Thread::sleep (10);

            // Etiquettes : pop rock allumee seule (defaut) ; un clic allume jazz (100 %), un autre l'eteint.
            bool etiquettes = editeur->etiquetteStyle (0).getToggleState();
            for (int k = 1; k < nbStylesPeses; ++k)
                etiquettes = etiquettes && ! editeur->etiquetteStyle (k).getToggleState();
            editeur->basculerStyle (1);
            etiquettes = etiquettes && std::abs (p.apvts.getRawParameterValue ("poids_jazz")->load() - 1.0f) < 1.0e-6f && editeur->etiquetteStyle (1).getToggleState();
            editeur->basculerStyle (1);
            etiquettes = etiquettes && p.apvts.getRawParameterValue ("poids_jazz")->load() < 1.0e-6f && ! editeur->etiquetteStyle (1).getToggleState();
            // Un poids partiel (etat d'avant, "un peu de" 35 %) : allumee, le poids dans son texte ; un clic l'eteint.
            regler (p, "poids_latin", 0.35f);
            editeur->releverStyles();
            etiquettes = etiquettes && editeur->etiquetteStyle (3).getToggleState() && editeur->etiquetteStyle (3).getButtonText().contains ("35 %");
            editeur->basculerStyle (3);
            etiquettes = etiquettes && p.apvts.getRawParameterValue ("poids_latin")->load() < 1.0e-6f;
            verifier (etiquettes, "etape X : etiquettes de style : pop rock allumee par defaut, un clic = 100 % ou 0 %, un poids partiel se montre");

            // Recherche dans la liste : moins de lignes, chacune joue les accords tapes ; vide : toutes.
            // Les deux derniers accords de la deuxieme ligne (en la mineur : "VI VII").
            juce::StringArray deux;
            {
                const auto v = p.chef().liste();
                for (size_t k = v->lignes[1].cases.size() - 2; k < v->lignes[1].cases.size(); ++k)
                    deux.add (juce::String::fromUTF8 (v->lignes[1].cases[k].c_str()));
            }
            liste.chercher (deux.joinIntoString (" "));
            bool trouvees = liste.nbMontrees() > 0 && liste.nbMontrees() < liste.nbLignes();
            for (int i = 0; trouvees && i < liste.nbMontrees(); ++i)
                trouvees = liste.texteLigne (liste.ligneDeMontree (i)).contains (deux.joinIntoString ("  "));
            const int avecIV = liste.nbMontrees();
            ecrire (*ed, "compost-x-recherche.png", 1.0f);
            liste.chercher ({});
            verifier (trouvees && liste.nbMontrees() == liste.nbLignes(), "etape X : recherche rapide : deux accords tapes montrent les progressions qui les jouent a la suite",
                      deux.joinIntoString (" ") + " : " + juce::String (avecIV) + " sur " + juce::String (liste.nbLignes()));

            // Boucle : 8 parties "Partie 1" a "Partie 8", la partie jouee pleine.
            p.synchroniserEmplacement();
            p.synchroniserForme();
            auto& bande = editeur->bandeParties();
            ok = ok && bande.nbCases() == 8 && bande.nomCase (0) == "Partie 1" && bande.nomCase (7) == "Partie 8" && bande.caseJouee() == 0;
            bande.mouseUp (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), bande.zoneCase (2).getCentre().toFloat(), {}, 0.0f, 0.0f, 0.0f,
                                             0.0f, 0.0f, &bande, &bande, juce::Time::getCurrentTime(), bande.zoneCase (2).getCentre().toFloat(),
                                             juce::Time::getCurrentTime(), 1, false));
            ok = ok && valeur (p, "emplacement") == 3 && p.emplacementCourant() == 2 && bande.caseJouee() == 2;
            verifier (ok, "etape X : Boucle : la bande montre les 8 emplacements, un clic choisit la partie");

            // Une forme : couplet-refrain avec pont (numero 1). Les parties dans l'ordre ; deux refrains partagent leur
            // emplacement ; un clic sur le second refrain le joue.
            p.choisirForme (1);
            editeur->releverFormes();
            const auto& plan = p.planDeForme();
            bool forme = bande.nbCases() == 8 && bande.nomCase (0) == "Intro" && bande.nomCase (1) == "Couplet" && bande.nomCase (5) == "Pont"
                         && bande.emplacementDe (2) == bande.emplacementDe (4) && bande.emplacementDe (2) == bande.emplacementDe (6)
                         && plan.emplacements.size() == 5 && valeur (p, "forme") == 1 && p.emplacementCourant() == 0 && bande.caseJouee() == 0
                         && editeur->menuForme().getSelectedId() == 2 && editeur->menuForme().getText() == "Couplet-refrain avec pont";
            p.choisirPartie (4);
            p.synchroniserForme();
            forme = forme && p.emplacementCourant() == bande.emplacementDe (4) && bande.caseJouee() == 4 && p.partieDansLaForme() == 4;
            // Par pad (le reglage emplacement) : la partie qui le joue, a partir de la position notee.
            regler (p, "emplacement", 2.0f); // couplet
            p.synchroniserEmplacement();
            p.synchroniserForme();
            forme = forme && (p.partieDansLaForme() == 1 || p.partieDansLaForme() == 3) && bande.emplacementDe (p.partieDansLaForme()) == 1;
            verifier (forme, "etape X : forme couplet-refrain avec pont : parties dans l'ordre, refrains partages, clic et pad");

            // Les formes du menu : la Boucle d'abord ; avec Jazz allume seul, l'AABA et theme-solos-theme avant les formes pop.
            regler (p, "poids_pop_rock", 0.0f);
            regler (p, "poids_jazz", 1.0f);
            editeur->releverFormes();
            auto& menu = editeur->menuForme();
            verifier (menu.getItemId (0) == 1 && menu.getNumItems() == static_cast<int> (base.formes.size())
                          && menu.indexOfItemId (5) < menu.indexOfItemId (2) && menu.indexOfItemId (10) < menu.indexOfItemId (2),
                      "etape X : menu des formes : la Boucle d'abord, les formes des styles allumes ensuite");
            regler (p, "poids_jazz", 0.0f);
            regler (p, "poids_pop_rock", 1.0f);
            editeur->releverStyles();
            editeur->releverFormes();

            // Mise en page : tonalite et mode sur leur ligne, au-dessus de la partition, a gauche de la banque ; la forme
            // au-dessus des deux ; rien ne se recouvre.
            const auto zone = [&] (juce::Component& c) { return c.getBoundsInParent(); };
            const auto banque = editeur->cadreDeLaBanque();
            auto& cycle = editeur->cycleInterne();
            // Etape BA3 (PALIER-5.md 8) : la Tonalite sur la ligne Morceau, au-dessus de la Forme (ligne Parties) ; la banque
            // flotte par-dessus la partition (elle ne la pousse plus), au-dessus du selecteur.
            const bool place = zone (editeur->menuTonique()).getBottom() < zone (editeur->menuForme()).getY()
                               && zone (editeur->menuTonique()).getY() == zone (editeur->menuGamme()).getY()
                               && zone (editeur->menuForme()).getBottom() < zone (cycle).getY() && zone (cycle).contains (banque)
                               && zone (editeur->menuForme()).getBottom() < banque.getY() && banque.getBottom() < zone (editeur->selecteurOuvert()).getY()
                               && zone (bande).getRight() < zone (editeur->boutonEnchainer()).getX() && zone (cycle).getHeight() >= 280 // 300 avant l'etape XM (le bandeau des macros prend 64 points)
                               && zone (liste).getHeight() >= 180 && editeur->montre (bande) && editeur->montre (editeur->etiquetteStyle (11));
            verifier (place, "etape X : forme, tonalite et mode, banque a droite au-dessus du selecteur, partition d'au moins 280 points",
                      juce::String (zone (cycle).getHeight()) + " / " + juce::String (zone (liste).getHeight()));

            // Captures : le chef a 100 % (case et partie choisies) et a 150 %.
            p.choisirPartie (1);
            editeur->ouvrirSelecteur (1);
            for (int i = 0; i < 300 && ! editeur->selecteurOuvert().relever(); ++i)
                juce::Thread::sleep (10);
            p.chef().attendre (20000);
            liste.relever();
            banc->secondes (1.0);
            bande.actualiser();
            ecrire (*ed, "compost-x-chef-100.png", 2.0f);
            editeur->choisirEchelle (1.5f);
            ecrire (*ed, "compost-x-chef-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
            // Pupitre : ni forme, ni tonalite, ni banque.
            regler (p, "mode", 1.0f);
            editeur->adapter();
            verifier (! editeur->montre (bande) && ! editeur->montre (editeur->menuTonique()) && ! editeur->montre (liste)
                          && ! editeur->montre (editeur->etiquetteStyle (0)) && editeur->cadreDeLaBanque().isEmpty(),
                      "etape X : pupitre : ni forme, ni tonalite, ni banque");
            ecrire (*ed, "compost-x-pupitre-100.png", 2.0f);
            regler (p, "mode", 0.0f);
            editeur->adapter();
        }
        p.editorBeingDeleted (ed.get());
        ed.reset();
    }

    // Un etat 0.1.12 (sans forme ni enchainer) : la Boucle, ses 8 emplacements gardes, sa progression retrouvee.
    {
        juce::MemoryBlock vieux;
        Choix choixAvant;
        Table tableAvant;
        {
            PluginProcessor p;
            p.synchroniserEmplacement();
            regler (p, "tonique", 0.0f);
            p.synchroniserEmplacement();
            regler (p, "emplacement", 2.0f);
            p.synchroniserEmplacement();
            regler (p, "tonique", 5.0f);
            regler (p, "gamme", 4.0f);
            p.synchroniserEmplacement();
            regler (p, "emplacement", 1.0f);
            p.synchroniserEmplacement();
            p.chef().attendre (20000);
            p.synchroniserEmplacement();
            choixAvant = p.choixCourant();
            tableAvant = p.chef().derniere();
            juce::MemoryBlock bloc;
            p.getStateInformation (bloc);
            auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
            for (const char* id : { "forme", "enchainer" })
                if (auto* e = xml->getChildByAttribute ("id", id))
                    xml->removeChildElement (e, true);
            juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        }
        PluginProcessor q;
        regler (q, "forme", 3.0f); // loin de la valeur attendue avant de relire
        regler (q, "enchainer", 1.0f);
        q.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        q.synchroniserEmplacement();
        q.synchroniserForme();
        q.chef().attendre (20000);
        bool ok = valeur (q, "forme") == 0 && valeur (q, "enchainer") == 0 && q.formeEnBoucle() && q.emplacementCourant() == 0
                  && q.choixCourant() == choixAvant && choixAvant.rempli && memeTable (q.chef().derniere(), tableAvant) && valeur (q, "tonique") == 0;
        q.choisirPartie (1); // la Boucle : le second emplacement
        q.chef().attendre (20000);
        ok = ok && q.emplacementCourant() == 1 && valeur (q, "tonique") == 5 && valeur (q, "gamme") == 4;
        verifier (ok, "etape X : un etat 0.1.12 rouvert : Boucle, sa progression et ses emplacements retrouves");
    }

    // Enchainer : en lecture, chaque partie joue un tour de son cycle puis la suivante prend la main au retour du cycle,
    // meme en redemarrage Instantane ; a la fin de la forme, on repart du debut. Couplet-refrain (numero 2) : intro,
    // couplet, refrain, couplet, refrain, refrain, outro ; une tonique par partie, la basse le fait entendre.
    {
        Banc b;
        auto& p = *b.plugin;
        b.regler ("sortie", 1.0f); // basse canal 1
        b.regler ("communes_basse", 1.0f); // une attaque de basse a chaque case
        b.regler ("redemarrage", 0.0f);   // Instantane : sans la regle du cycle, la partie suivante couperait l'autre
        p.choisirForme (2);
        const int toniques[] = { 0, 2, 4, 7 }; // intro do, couplet re, refrain mi, outro sol
        const auto& plan = p.planDeForme();
        std::array<Table, 4> tables {};
        bool pret = plan.emplacements.size() == 4 && plan.suite.size() == 7;
        for (int e = 0; pret && e < 4; ++e)
        {
            int rang = -1;
            for (int i = 0; i < static_cast<int> (plan.suite.size()) && rang < 0; ++i)
                if (plan.suite[static_cast<size_t> (i)] == e)
                    rang = i;
            p.choisirPartie (rang);
            regler (p, "tonique", static_cast<float> (toniques[e]));
            regler (p, "accords", e == 0 ? 2.0f : (e == 3 ? 3.0f : 4.0f)); // intro de 2 accords, outro de 3 : des cycles de longueurs differentes
            p.synchroniserEmplacement();
            p.chef().attendre (20000);
            tables[static_cast<size_t> (e)] = p.chef().derniere();
            pret = pret && tables[static_cast<size_t> (e)].cases == (e == 0 ? 2 : (e == 3 ? 3 : 4)) && tables[static_cast<size_t> (e)].tonique == toniques[e];
        }
        p.choisirPartie (0);
        p.chef().attendre (20000);
        b.regler ("enchainer", 1.0f);
        std::vector<float> son;
        if (capture.isNotEmpty())
        {
            // Rendu : chef en "4 voix" (basse et accords) dans l'Ecoute, la forme entiere enchainee.
            b.regler ("temoin", 40.0f);
            son.reserve (static_cast<size_t> (b.frequence * 70.0));
            b.enregistrement = &son;
        }
        // Le banc fait la minuterie de l'instance a chaque bloc ; quand le passage est demande, le chef compose (comme
        // il le fait en quelques ms dans un hote).
        const double mesure = 60.0 / b.tete.bpm * 4.0 * b.frequence; // echantillons
        // La forme entiere (2 + 4 + 4 + 4 + 4 + 4 + 3 mesures), puis l'intro qui revient et le couplet.
        const int suite[] = { 0, 1, 2, 1, 2, 2, 3, 0, 1 };
        std::vector<std::pair<int, int>> attendu; // par mesure : partie (emplacement), case
        for (const int e : suite)
            for (int k = 0; k < tables[static_cast<size_t> (e)].cases; ++k)
                attendu.emplace_back (e, k);
        const int mesures = static_cast<int> (attendu.size());
        b.evenements.clear();
        while (b.total < static_cast<juce::int64> (mesure * mesures + 100.0))
        {
            b.bloc();
            const bool avant = p.chef().auCycle.load();
            p.synchroniserEmplacement();
            p.synchroniserForme();
            if (! avant && p.chef().auCycle.load())
                p.chef().attendre (20000);
        }
        // La basse attaquee au debut de chaque mesure : celle de la table de la partie attendue, case par case.
        int justes = 0;
        juce::String detail;
        for (int m = 0; m < mesures; ++m)
        {
            const auto debut = static_cast<juce::int64> (std::ceil (m * mesure - 1.0e-6));
            int basse = -1;
            for (const auto& e : b.evenements)
                if (e.on && e.canal == 1 && e.echantillon >= debut && e.echantillon <= debut + 1)
                    basse = e.hauteur;
            const auto& t = tables[static_cast<size_t> (attendu[static_cast<size_t> (m)].first)];
            const int voulue = t.hauteurs[attendu[static_cast<size_t> (m)].second][0];
            const bool juste = basse == voulue;
            justes += juste ? 1 : 0;
            if (! juste && detail.length() < 200)
                detail << "m" << m << ":" << basse << "/" << voulue << " ";
        }
        if (capture.isNotEmpty() && ! son.empty())
        {
            juce::File f = juce::File (capture).getChildFile ("x-enchainer.wav");
            f.deleteFile();
            if (auto flux = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
                if (auto ecrivain = juce::WavAudioFormat().createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (b.frequence).withNumChannels (1).withBitsPerSample (16)))
                {
                    const float* canaux[] = { son.data() };
                    ecrivain->writeFromFloatArrays (canaux, 1, static_cast<int> (son.size()));
                }
        }
        verifier (pret && justes == mesures && b.tenues() <= 4, "etape X : enchainer : chaque partie joue son cycle entier depuis sa premiere case (cycles de 2, 3 et 4), la suivante au retour du cycle, la forme reprend au debut",
                  juce::String (justes) + " / " + juce::String (mesures) + " " + detail);
    }
}

//==============================================================================
// Etape XM (CHAINE-5.md, retour 3 de Fx du 04/12) : le bandeau des macros. Huit reglages macro_1 a macro_8 declares apres
// tous les autres ; assignation (plage, sens inverse, plusieurs reglages, apprentissage par un geste) ; l'hote gagne ;
// pages ; etat (assignations gardees, rien ne s'applique au rechargement, etat d'avant XM) ; de seme et annulable.
void etapeXM()
{
    using compost_plugin::Macros;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto idDe = [] (PluginProcessor& p, int rang)
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (p.getParameters()[rang]);
        return r != nullptr ? r->getParameterID() : juce::String();
    };
    const auto norme = [] (PluginProcessor& p, const char* id) { return p.apvts.getParameter (id)->getValue(); };
    const auto geste = [] (PluginProcessor& p, const char* id, float normalisee)
    {
        auto* x = p.apvts.getParameter (id);
        x->beginChangeGesture();
        x->setValueNotifyingHost (normalisee);
        x->endChangeGesture();
    };
    const auto hote = [] (PluginProcessor& p, const char* id, float normalisee) { p.apvts.getParameter (id)->setValueNotifyingHost (normalisee); };
    const auto proche = [] (float a, float b) { return std::abs (a - b) < 0.011f; };

    // Instance neuve : 65 reglages, les macros aux rangs 57 a 64 ; page Libre (etape BA1), la page Jeu garde macro 1 = Commune -> Rare.
    {
        PluginProcessor p;
        auto& m = p.lesMacros();
        bool ok = p.getParameters().size() >= 65 && idDe (p, 56) == "enchainer"; // etape Y : + accords_gate (66)
        for (int k = 0; k < Macros::nb; ++k)
            ok = ok && idDe (p, 57 + k) == Macros::ids[k];
        ok = ok && m.page() == Macros::pageLibre && m.pageVue (0).nom == "Jeu" && m.pageVue (2).nom == juce::String::fromUTF8 ("Mélodie")
             && m.macro (0).cibles.empty() && m.nomDe (0) == "Macro 1" && m.pageVue (3).nom == "Libre";
        m.choisirPage (0);
        ok = ok && m.macro (0).cibles.size() == 1 && m.macro (0).cibles[0].id == "rang" && proche (norme (p, "macro_1"), norme (p, "rang"))
             && m.pageVue (2).macros[7].cibles.size() == 2 && m.pageVue (3).macros[0].cibles.empty();
        verifier (ok, "etape XM : instance neuve : macro_1 a macro_8 declares apres tous les autres, pages Jeu, Rythme, Melodie, Libre, macros posees sur leurs reglages");
    }

    // Assignation : plage, sens inverse, deux reglages pour une macro ; seule une macro qui bouge ecrit.
    {
        PluginProcessor p;
        auto& m = p.lesMacros();
        m.choisirPage (3); // Libre
        bool ok = m.assigner (0, "arpege_gate", 0.2f, 0.8f) && m.assigner (0, "melodie_ornements", 0.9f, 0.1f)
                  && ! m.assigner (0, "macro_2") && ! m.assigner (0, "inconnu") && m.macro (0).cibles.size() == 2;
        geste (p, "macro_1", 0.5f);
        m.suivre();
        ok = ok && proche (norme (p, "arpege_gate"), 0.5f) && proche (norme (p, "melodie_ornements"), 0.5f);
        geste (p, "macro_1", 1.0f);
        m.suivre();
        ok = ok && proche (norme (p, "arpege_gate"), 0.8f) && proche (norme (p, "melodie_ornements"), 0.1f);
        // Un geste sur le reglage lui-meme : la macro ne le reprend pas tant qu'elle ne bouge pas.
        geste (p, "arpege_gate", 0.3f);
        m.suivre();
        ok = ok && proche (norme (p, "arpege_gate"), 0.3f);
        m.reglerPlage (0, 0, 0.0f, 0.4f); // la plage change : ses reglages suivent tout de suite (macro a 100 %)
        ok = ok && proche (norme (p, "arpege_gate"), 0.4f);
        m.retirer (0, 1);
        ok = ok && m.macro (0).cibles.size() == 1 && m.nomDe (0) == p.apvts.getParameter ("arpege_gate")->getName (64);
        // Six reglages au plus.
        const char* six[] = { "accords", "sons", "texture", "motif", "duree_accord", "communes", "tonique" };
        int poses = 0;
        for (const auto* id : six)
            poses += m.assigner (1, id) ? 1 : 0;
        ok = ok && poses == Macros::ciblesMax && m.nomDe (1) == m.nomReglage ("accords") + " +5"; // etape BA1 : le nom du premier
        verifier (ok, "etape XM : assignation : plage min / max, sens inverse, plusieurs reglages par macro (6 au plus), retrait");

        // 0.14.0 : le texte de la macro porte le nom de ce qu'elle pilote (le device Max le montre sous son potard) ; sans
        // reglage, "45 %" comme avant. Le device relie ses potards aux rangs de macro_1 a macro_8, et part ferme (un Set
        // d'avant n'a pas de valeur pour eux).
        {
            m.suivre();
            const auto* m1 = p.apvts.getParameter ("macro_1");
            const auto* m8 = p.apvts.getParameter ("macro_8");
            const auto nom = p.apvts.getParameter ("arpege_gate")->getName (64);
            const auto patch = juce::File (COMPOST_TESTS).getSiblingFile ("m4l").getChildFile ("Compost.maxpat").loadFileAsString();
            bool texte = m1->getText (0.45f, 128) == nom + " : 45 %" && m8->getText (0.45f, 128) == "45 %"
                         && proche (m1->getValueForText (nom + " : 45 %"), 0.45f) && proche (m8->getValueForText ("45"), 0.45f)
                         && m1->getText (0.45f, 5).length() == 5 && patch.contains ("gate 1 0") && patch.contains ("@valuemode 2");
            for (int k = 0; k < Macros::nb; ++k)
                texte = texte && patch.contains ("pak " + juce::String (58 + k) + " 0.") && patch.contains ("get " + juce::String (58 + k))
                        && patch.contains ("\"Macro " + juce::String (k + 1) + "\"");
            verifier (texte, "0.14.0 : macros, nom du reglage dans le texte ; potards du device Max relies aux reglages 58 a 65");
        }

        // Apprentissage : "Assigner", puis un geste sur un controle : son reglage va a la macro.
        m.apprendre (2);
        geste (p, "melodie_phrase", norme (p, "melodie_phrase"));
        m.suivre(); // l'assignation se fait a la minuterie (pas dans le rappel du geste)
        const bool appris = m.apprentissage() == -1 && m.macro (2).cibles.size() == 1 && m.macro (2).cibles[0].id == "melodie_phrase";
        m.apprendre (3);
        geste (p, "macro_5", 0.5f); // une macro ne s'assigne pas
        m.suivre();
        verifier (appris && m.apprentissage() == 3 && m.macro (3).cibles.empty(), "etape XM : apprentissage : le prochain reglage touche va a la macro (pas une macro)");
        m.apprendre (-1);

        // L'hote gagne : un reglage qu'il vient de changer (hors geste) n'est pas touche par la macro.
        m.assigner (4, "melodie_densite");
        hote (p, "melodie_densite", 0.0f);
        geste (p, "macro_5", 0.5f); // la macro bouge vraiment (elle etait posee sur le reglage)
        m.suivre();
        const bool tenu = m.tenuParHote ("melodie_densite") && proche (norme (p, "melodie_densite"), 0.0f);
        // Ce que le plugin ecrit lui-meme (emplacement, etat relu) n'est pas l'hote.
        {
            const Macros::Interne interne (m);
            hote (p, "basse_jeu", 0.5f);
        }
        // Un reglage qu'on tire (geste en cours) n'est pas ecrit par la macro.
        auto* gate = p.apvts.getParameter ("arpege_gate");
        const float gateAvant = gate->getValue();
        gate->beginChangeGesture();
        geste (p, "macro_1", 0.0f);
        m.suivre();
        const bool tire = proche (gate->getValue(), gateAvant);
        gate->endChangeGesture();
        verifier (tenu && tire && ! m.tenuParHote ("basse_jeu") && ! m.tenuParHote ("arpege_gate"),
                  "etape XM : un reglage automatise par l'hote reste a l'hote, un reglage qu'on tire reste au geste ; les ecritures du plugin ne comptent pas",
                  juce::String ((int) tenu) + juce::String ((int) tire) + juce::String ((int) m.tenuParHote ("basse_jeu")) + juce::String ((int) m.tenuParHote ("arpege_gate")) + " "
                      + juce::String (norme (p, "melodie_densite"), 3) + " " + juce::String (gate->getValue(), 3) + "/" + juce::String (gateAvant, 3));

        // Pages : changer de page ne change aucun reglage, les macros se posent sur ceux de la page.
        juce::Array<float> avant;
        for (auto* x : p.getParameters())
            avant.add (x->getValue());
        m.choisirPage (1);
        bool rien = true;
        for (int i = 0; i < 57; ++i)
            rien = rien && avant[i] == p.getParameters()[i]->getValue();
        verifier (rien && m.page() == 1 && proche (norme (p, "macro_1"), norme (p, "batterie_patron")),
                  "etape XM : changer de page ne change pas le son, les macros se posent sur leurs reglages");
    }

    // Etat : assignations et page gardees ; au rechargement, rien ne s'applique (le reglage garde sa valeur meme s'il
    // ne suit pas la macro) ; un etat illisible ou d'avant XM : pages par defaut, macros posees.
    {
        juce::MemoryBlock etat;
        float gate = 0.0f, valeurMacro = 0.0f;
        {
            PluginProcessor p;
            auto& m = p.lesMacros();
            m.choisirPage (3);
            m.assigner (0, "arpege_gate", 0.1f, 0.6f);
            geste (p, "macro_1", 0.7f);
            m.suivre();
            hote (p, "arpege_gate", 0.95f); // l'hote l'a deplace ensuite
            gate = norme (p, "arpege_gate");
            valeurMacro = norme (p, "macro_1");
            p.getStateInformation (etat);
        }
        PluginProcessor q;
        q.setStateInformation (etat.getData(), static_cast<int> (etat.getSize()));
        auto& m = q.lesMacros();
        m.suivre();
        bool ok = m.page() == 3 && m.macro (0).cibles.size() == 1 && m.macro (0).cibles[0].id == "arpege_gate"
                  && proche (m.macro (0).cibles[0].min, 0.1f) && proche (m.macro (0).cibles[0].max, 0.6f)
                  && proche (norme (q, "arpege_gate"), gate) && proche (norme (q, "macro_1"), valeurMacro)
                  && m.pageVue (0).macros[0].cibles[0].id == "rang";
        verifier (ok, "etape XM : etat : page et assignations gardees, rien ne s'applique au rechargement");

        // Etat d'avant XM : ni macros ni pages.
        auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), static_cast<int> (etat.getSize()));
        auto arbre = juce::ValueTree::fromXml (*xml);
        arbre.removeChild (arbre.getChildWithName ("MACROS"), nullptr);
        for (int k = arbre.getNumChildren(); --k >= 0;)
            if (arbre.getChild (k).getProperty ("id").toString().startsWith ("macro_"))
                arbre.removeChild (k, nullptr);
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*arbre.createXml(), vieux);
        PluginProcessor r;
        r.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        r.lesMacros().suivre();
        ok = r.lesMacros().page() == 0 && proche (norme (r, "macro_1"), norme (r, "rang")) && proche (norme (r, "arpege_gate"), gate);
        // Un arbre MACROS abime : lecture tolerante.
        auto abime = juce::ValueTree::fromXml (*xml);
        auto ma = abime.getChildWithName ("MACROS");
        ma.setProperty ("page", 99, nullptr);
        ma.getChild (3).getChild (0).getChild (0).setProperty ("id", "n_existe_pas", nullptr);
        ma.getChild (3).getChild (0).appendChild (juce::ValueTree ("CIBLE").setProperty ("id", "accords", nullptr).setProperty ("min", "x", nullptr), nullptr);
        juce::MemoryBlock blesse;
        juce::AudioProcessor::copyXmlToBinary (*abime.createXml(), blesse);
        PluginProcessor s2;
        s2.setStateInformation (blesse.getData(), static_cast<int> (blesse.getSize()));
        ok = ok && s2.lesMacros().page() == 3 && s2.lesMacros().macro (0).cibles.size() == 1 && s2.lesMacros().macro (0).cibles[0].id == "accords";
        verifier (ok, "etape XM : etat d'avant XM (page Jeu, macros posees, rien ne bouge) et etat abime (lecture tolerante)");
    }

    // Le de : seme (le n-ieme tirage donne les memes valeurs sur deux instances), seules les macros assignees bougent,
    // annulable (reglages et macros d'avant, exactement), et le tirage suivant redonne les memes valeurs.
    {
        PluginProcessor a, b;
        a.lesMacros().choisirPage (2);
        b.lesMacros().choisirPage (2);
        a.lesMacros().tirer();
        b.lesMacros().tirer();
        bool memes = true;
        for (int i = 0; i < 65; ++i)
            memes = memes && a.getParameters()[i]->getValue() == b.getParameters()[i]->getValue();
        auto& m = a.lesMacros();
        bool valeurs = m.tirages() == 1;
        for (int k = 0; k < Macros::nb; ++k)
            valeurs = valeurs && proche (norme (a, Macros::ids[k]), Macros::valeurTiree (1, k));
        juce::Array<float> apres;
        for (auto* x : a.getParameters())
            apres.add (x->getValue());
        m.tirer();
        const bool autre = norme (a, "melodie_densite") != apres[a.apvts.getParameter ("melodie_densite")->getParameterIndex()]
                           || norme (a, "melodie_phrase") != apres[a.apvts.getParameter ("melodie_phrase")->getParameterIndex()];
        m.annuler();
        bool annule = m.tirages() == 1 && m.peutAnnuler();
        for (int i = 0; i < 65; ++i)
            annule = annule && apres[i] == a.getParameters()[i]->getValue();
        m.annuler();
        m.tirer();
        bool rejoue = m.tirages() == 1;
        for (int i = 0; i < 65; ++i)
            rejoue = rejoue && apres[i] == a.getParameters()[i]->getValue();
        // Page Libre (aucune assignation) : le de ne bouge rien.
        m.choisirPage (3);
        const float avant = norme (a, "macro_3");
        m.tirer();
        verifier (memes && valeurs && autre && annule && rejoue && norme (a, "macro_3") == avant,
                  "etape XM : de seme (deux instances, memes valeurs), annulable exactement, rejouable ; une macro libre ne bouge pas");
    }

    // L'interface : le bandeau sous le bandeau superieur, au-dessus de la forme ; le detail d'une macro ; captures.
    {
        auto banc = std::make_unique<Banc>();
        auto& p = *banc->plugin;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        if (editeur != nullptr)
        {
            editeur->adapter();
            auto& liste = editeur->listeProgressions();
            const auto fin = juce::Time::getMillisecondCounter() + 30000;
            while (juce::Time::getMillisecondCounter() < fin && ! (liste.relever() && liste.nbLignes() > 0))
                juce::Thread::sleep (10);
            auto& bande = editeur->bandeMacros();
            bande.actualiser();
            const auto zone = [&] (juce::Component& c) { return c.getBoundsInParent(); };
            ok = editeur->montre (bande) && zone (bande).getBottom() < zone (editeur->menuForme()).getY()
                 && zone (bande).getHeight() == BandeMacros::hauteur && editeur->montre (bande.potard (7))
                 && bande.potard (3).getRight() <= bande.boutonDe().getX() && bande.potard (4).getX() >= bande.boutonAnnuler().getRight() // etape EA : quatre de chaque cote
                 && bande.menuPages().getNumItems() == Macros::nbPages + 1;
            for (int k = 0; k < Macros::nb; ++k)
                ok = ok && bande.potard (k).getValue() == static_cast<double> (norme (p, Macros::ids[k]));
            verifier (ok, "etape XM : interface : bandeau des macros sous le bandeau superieur, 8 potards relies aux reglages, menu des pages");

            ecrire (*ed, "compost-xm-chef-100.png", 2.0f);
            // Le detail : on clique le nom de la macro 8 (page Melodie : Mouvement, deux reglages).
            p.lesMacros().choisirPage (2);
            bande.actualiser();
            const auto nom = bande.potard (7).getBounds().getCentre().translated (36, 0); // etape BA4 : le nom a droite du potard
            const int sous = bande.macroSous (nom);
            bande.ouvrir (sous);
            bande.actualiser();
            bool detail = sous == 7 && bande.ouverte() == 7 && ! bande.potard (0).isVisible() && bande.boutonAssigner().isVisible()
                          && bande.minimum (0).isVisible() && bande.minimum (1).isVisible() && ! bande.minimum (2).isVisible();
            // "Assigner" puis un geste sur un controle de la page (le gate d'arpege) : il s'ajoute, une colonne de plus.
            bande.boutonAssigner().onClick();
            detail = detail && p.lesMacros().apprentissage() == 7;
            bande.actualiser();
            ecrire (*ed, "compost-xm-assigner.png", 2.0f);
            geste (p, "arpege_gate", norme (p, "arpege_gate"));
            p.lesMacros().suivre();
            bande.actualiser();
            detail = detail && p.lesMacros().macro (7).cibles.size() == 3 && bande.minimum (2).isVisible();
            bande.maximum (2).setValue (0.5, juce::sendNotificationSync);
            detail = detail && proche (p.lesMacros().macro (7).cibles[2].max, 0.5f);
            ecrire (*ed, "compost-xm-detail.png", 2.0f);
            bande.boutonRetirer (2).onClick();
            bande.actualiser();
            detail = detail && p.lesMacros().macro (7).cibles.size() == 2 && ! bande.minimum (2).isVisible();
            bande.ouvrir (-1);
            detail = detail && bande.potard (0).isVisible();
            verifier (detail, "etape XM : detail d'une macro : ses reglages et leurs plages, Assigner puis toucher un controle, retirer");
            // Le de et Annuler depuis le bandeau.
            const float avant = norme (p, "melodie_densite");
            bande.boutonDe().onClick();
            bande.actualiser();
            const bool tire = p.lesMacros().tirages() == 1 && bande.boutonAnnuler().isEnabled();
            ecrire (*ed, "compost-xm-de.png", 2.0f);
            bande.boutonAnnuler().onClick();
            bande.actualiser();
            verifier (tire && proche (norme (p, "melodie_densite"), avant) && ! bande.boutonAnnuler().isEnabled(),
                      "etape XM : le de du bandeau tire, Annuler revient");
            editeur->choisirEchelle (1.5f);
            ecrire (*ed, "compost-xm-chef-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
            banc->regler ("mode", 1.0f);
            editeur->adapter();
            verifier (editeur->montre (bande), "etape XM : pupitre : le bandeau des macros reste");
            ecrire (*ed, "compost-xm-pupitre-100.png", 2.0f);
            banc->regler ("mode", 0.0f);
            editeur->adapter();
        }
        p.editorBeingDeleted (ed.get());
        ed.reset();
    }
}

//==============================================================================
// Etape Y (CHAINE-5.md ; PALIER-4.md 4.6 ; retours 12 sur la 0.1.5 et 14 sur la 0.1.10) : duree et motif par case,
// accords de 4 mesures (defaut des instances neuves), gate des accords. Fait quand : une case garde sa duree et son motif
// (etat, emplacement), la lecture joue chaque accord sur toute sa duree sans le rejouer a chaque case, un etat 0.1.x
// sonne pareil, captures, MP3 avant / apres.
void etapeY()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto& base = compost_plugin::baseEmbarquee();
    constexpr std::uint32_t voixHaut = 0xEu;
    const auto attaques = [] (const std::vector<compost::NoteRythmee>& notes, double de, double a)
    {
        int n = 0;
        for (const auto& x : notes)
            n += x.debut >= de - 1.0e-9 && x.debut < a - 1.0e-9 ? 1 : 0;
        return n;
    };

    // Instance neuve : 4 mesures par accord, gate 100 % ; la table : une case par accord, de 16 noires en 4/4.
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        const auto t = p.chef().derniere();
        const auto r = p.reglagesParametres();
        verifier (r.mesuresParAccord == 4 && r.accordsParMesure == 1 && r.gateAccords == 100 && r.parCase.vide() && t.mesuresParAccord == 4
                      && ! t.decoupee && t.cases == r.accords && std::abs (noiresParCase (t, 4.0) - 16.0) < 1.0e-9
                      && p.apvts.getParameter ("duree_accord")->getCurrentValueAsText() == "4 mesures",
                  "etape Y : instance neuve, 4 mesures par accord (une case de 16 noires), gate 100 %, aucune case a part");
        // Melodie et batterie se comptent en vraies mesures : 4 mesures par case.
        int nm = 0, nb = 0;
        const auto* m = ligneDe (t, partieMelodie, nm);
        const auto* bt = ligneDe (t, partieBatterie, nb);
        float finM = 0.0f, finB = 0.0f;
        for (int i = 0; i < nm; ++i)
            finM = std::max (finM, m[i].fin);
        for (int i = 0; i < nb; ++i)
            finB = std::max (finB, bt[i].fin);
        verifier (nm > 0 && nb > 0 && finM <= static_cast<float> (t.cases) + 1.0e-4f && finB <= static_cast<float> (t.cases) + 1.0e-4f && nb >= 16 * t.cases,
                  "etape Y : 4 mesures, la melodie et la batterie remplissent le cycle (une mesure de batterie par mesure)",
                  juce::String (nm) + " notes, " + juce::String (nb) + " frappes");
    }

    // Lecture a 4 mesures : un accord plaque attaque une fois par case (toutes les 16 noires), rien ne pend.
    {
        Banc b;
        b.regler ("duree_accord", 3.0f);
        b.plugin->chef().attendre (20000);
        b.secondes (16.0 * 4.0 * 60.0 / b.tete.bpm * 1.25);
        b.tete.lecture = false;
        b.secondes (0.2);
        juce::String hors;
        for (const auto& e : b.evenements)
        {
            const double noires = static_cast<double> (e.echantillon) * b.tete.bpm / (60.0 * b.frequence);
            if (std::abs (noires / 16.0 - std::round (noires / 16.0)) > 1.0e-3)
                hors << e.canal << ":" << e.hauteur << (e.on ? "+" : "-") << "@" << juce::String (noires, 2) << " ";
        }
        int attaquesHors = 0;
        for (const auto& e : b.evenements)
            if (e.on)
            {
                const double noires = static_cast<double> (e.echantillon) * b.tete.bpm / (60.0 * b.frequence);
                const auto k = std::llround (noires / 16.0);
                attaquesHors += std::llabs (frontiere (b, static_cast<double> (k) * 16.0) - e.echantillon) > 1 ? 1 : 0;
            }
        verifier (! b.evenements.empty() && attaquesHors == 0 && b.tenues() == 0 && incoherences (b) == 0,
                  "etape Y : lecture a 4 mesures par accord : attaques aux debuts de case seulement, rien ne pend",
                  hors.substring (0, 300) + " " + juce::String (b.tenues()) + " " + juce::String (incoherences (b)));
    }

    // Gate des accords : les frappes raccourcies, 100 % = les frappes telles quelles.
    {
        Reglages r;
        Table plein, moitie;
        std::string e1, e2;
        r.motif = 0;
        const bool a = composerTable (base, r, plein, e1);
        r.gateAccords = 50;
        const bool b = composerTable (base, r, moitie, e2);
        const auto n1 = notesDuRole (plein, voixHaut, false, 4.0);
        const auto n2 = notesDuRole (moitie, voixHaut, false, 4.0);
        bool ok = a && b && n1.size() == n2.size() && ! n1.empty() && std::abs (moitie.frappes[0].fin - 0.5) < 1.0e-9;
        for (size_t i = 0; ok && i < n1.size(); ++i)
            ok = std::abs (n1[i].debut - n2[i].debut) < 1.0e-9 && std::abs ((n2[i].fin - n2[i].debut) - 0.5 * (n1[i].fin - n1[i].debut)) < 1.0e-9;
        verifier (ok, "etape Y : gate des accords a 50 % : memes attaques, chaque note dure la moitie de sa frappe", juce::String (e1 + e2));
    }

    // Duree par case : la case 2 dure 2 mesures (les autres 1). Memes accords, memes voix ; la table se decoupe en cases
    // d'une mesure, l'accord 2 en occupe deux et n'est pas rejoue a la seconde.
    {
        Reglages r;
        r.accords = 4;
        Table avant, apres;
        std::string e1, e2;
        const bool a = composerTable (base, r, avant, e1);
        r.parCase.duree[1] = 3; // 2 mesures
        const bool b = composerTable (base, r, apres, e2);
        bool memes = a && b && apres.decoupee && apres.cases == 5 && longueurDe (apres, 1) == 2 && suiteDe (apres, 2) == 1
                     && suiteDe (apres, 1) == 0 && caseDuCycle (apres, 2) == 1 && caseDuCycle (apres, 3) == 2 && caseDuCycle (apres, 4) == 3;
        const int premiere[] = { 0, 1, 3, 4 };
        for (int i = 0; memes && i < 4; ++i)
            for (int v = 0; v < voixTable; ++v)
                memes = memes && avant.hauteurs[i][v] == apres.hauteurs[premiere[i]][v]
                        && std::string (avant.chiffrages[i]) == std::string (apres.chiffrages[premiere[i]]);
        const auto notes = notesDuRole (apres, voixHaut, true, 4.0);
        bool longue = attaques (notes, 8.0, 12.0) == 0;
        for (const auto& n : notes)
            if (std::abs (n.debut - 4.0) < 1.0e-9)
                longue = longue && n.fin >= 12.0 - 1.0e-9; // jusqu'a la fin de l'accord (une note commune tenue va au-dela)
        juce::String quoi;
        for (int k = 0; k < apres.cases; ++k)
            quoi << juce::String::fromUTF8 (apres.chiffrages[k]) << "(" << (int) apres.suite[k] << "/" << (int) apres.longueur[k] << ") ";
        quoi << "| ";
        for (int k = 0; k < avant.cases; ++k)
            quoi << juce::String::fromUTF8 (avant.chiffrages[k]) << " ";
        for (const auto& n : notes)
            quoi << juce::String (n.debut) << "-" << juce::String (n.fin) << " ";
        verifier (memes && longue, "etape Y : duree par case : l'accord 2 dure 2 mesures (cases 2 et 3 de la table), memes accords et memes voix, pas rejoue",
                  juce::String (e1 + e2) + " " + juce::String (apres.cases) + " " + quoi + (memes ? " memes" : " differents"));
        // Une demi-mesure et 4 mesures : cases d'une demi-mesure ; trop de cases : refuse avec un message.
        Reglages m;
        m.accords = 3;
        m.parCase.duree = { 1, 4, 2, 0, 0, 0, 0, 0 };
        Table t;
        std::string e3;
        const bool mixte = composerTable (base, m, t, e3) && t.accordsParMesure == 2 && t.cases == 2 * (1 + 8 + 2) && t.decoupee
                           && std::abs (noiresParCase (t, 4.0) - 2.0) < 1.0e-9;
        Reglages trop;
        trop.accords = 8;
        trop.parCase.duree = { 1, 4, 4, 4, 4, 4, 4, 4 };
        Table t2;
        std::string e4;
        const bool refuse = ! composerTable (base, trop, t2, e4) && e4.find ("trop long") != std::string::npos;
        verifier (mixte && refuse, "etape Y : 1/2 et 4 mesures dans un cycle (cases d'une demi-mesure, cycle joue deux fois si impair) ; au-dela de 64 cases, refuse avec un message",
                  juce::String (e3) + " / " + juce::String (e4) + " / " + juce::String (t.cases));
    }

    // Au defaut neuf (4 mesures) avec une case de 2 mesures : la grille est de 2 mesures, toutes les lignes jouent.
    {
        Reglages r;
        r.mesuresParAccord = 4;
        r.parCase.duree[1] = 3;
        Table t;
        std::string e;
        const bool a = composerTable (base, r, t, e);
        verifier (a && t.decoupee && t.mesuresParAccord == 2 && t.cases == 7 && t.nbMelodie > 0 && t.nbBatterie > 0 && t.nbArpege > 0 && t.alerte[0] == 0,
                  "etape Y : 4 mesures et une case de 2 : cases de 2 mesures, melodie, arpege et batterie jouent", juce::String (e) + " " + juce::String::fromUTF8 (t.alerte));
    }

    // Motif par case : la case 1 joue en croches (son motif), les autres plaquees (le motif du role).
    {
        int croches = -1;
        for (int k = 0; k < nbMotifs; ++k)
            if (std::string (motifsDuPlugin[k]).find ("croche") != std::string::npos)
            {
                croches = k;
                break;
            }
        Reglages r;
        r.accords = 4;
        r.parCase.motif[0] = static_cast<std::int16_t> (croches + 1);
        Table t;
        std::string e;
        const bool a = croches > 0 && composerTable (base, r, t, e);
        const auto notes = notesDuRole (t, voixHaut, false, 4.0);
        verifier (a && t.nbAutres == 1 && t.motifDe[0] == 1 && t.motifDe[1] == 0 && t.autres[0].motif == croches
                      && attaques (notes, 0.0, 4.0) > attaques (notes, 4.0, 8.0) && attaques (notes, 4.0, 8.0) == 3,
                  "etape Y : motif par case : la case 1 a son motif, les autres celui du role",
                  juce::String (croches >= 0 ? motifsDuPlugin[croches] : "?") + " " + juce::String (attaques (notes, 0.0, 4.0)) + " / " + juce::String (attaques (notes, 4.0, 8.0)) + " " + juce::String (e));
    }

    // Lecture : le chef (accords) avec la case 2 sur 2 mesures et la case 1 en croches. Aucune attaque au debut de la
    // seconde mesure de l'accord 2, des attaques en croches dans la case 1, rien ne pend a l'arret.
    {
        Banc b;
        int croches = 0;
        for (int k = 0; k < nbMotifs; ++k)
            if (std::string (motifsDuPlugin[k]).find ("croche") != std::string::npos)
            {
                croches = k;
                break;
            }
        b.plugin->reglerCase (1, 3, 0);
        b.plugin->reglerCase (0, 0, croches + 1);
        b.plugin->chef().attendre (20000);
        const auto t = b.plugin->chef().derniere();
        const double cycle = 5.0 * 4.0;
        b.secondes (2.0 * cycle * 60.0 / b.tete.bpm + 0.1);
        b.tete.lecture = false;
        b.secondes (0.2);
        int auMilieu = 0, dansLaPremiere = 0;
        for (const auto& e : b.evenements)
        {
            if (! e.on || e.canal != 2)
                continue;
            const double noires = static_cast<double> (e.echantillon) * b.tete.bpm / (60.0 * b.frequence);
            const double dans = std::fmod (noires + 1.0e-6, cycle);
            auMilieu += std::abs (dans - 8.0) < 1.0e-3 ? 1 : 0;
            dansLaPremiere += dans < 4.0 - 1.0e-3 ? 1 : 0;
        }
        verifier (t.decoupee && t.cases == 5 && auMilieu == 0 && dansLaPremiere >= 8 * 3 && b.tenues() == 0 && incoherences (b) == 0,
                  "etape Y : lecture : l'accord de 2 mesures n'est pas rejoue a sa seconde mesure, la case 1 joue son motif, rien ne pend",
                  juce::String (auMilieu) + " au milieu, " + juce::String (dansLaPremiere) + " dans la case 1");
    }

    // Etat : les champs par case se gardent (etat et emplacement) ; un etat 7 (sans eux ni gate) se relit comme avant.
    {
        PluginProcessor p;
        p.reglerCase (2, 4, 7);
        p.apvts.getParameter ("accords_gate")->setValueNotifyingHost (p.apvts.getParameter ("accords_gate")->convertTo0to1 (0.4f));
        p.synchroniserEmplacement();
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto lu = q.parCasesCourantes();
        const bool garde = lu.duree[2] == 4 && lu.motif[2] == 7 && lu.duree[1] == 0
                           && std::abs (q.apvts.getRawParameterValue ("accords_gate")->load() - 0.4f) < 1.0e-4f;
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        xml->setAttribute ("version_etat", 7);
        if (auto* e = xml->getChildByAttribute ("id", "accords_gate"))
            xml->removeChildElement (e, true);
        const auto retirer = [] (juce::XmlElement* x)
        {
            for (int i = 0; x != nullptr && i < accordsMax; ++i)
            {
                x->removeAttribute ("d" + juce::String (i));
                x->removeAttribute ("m" + juce::String (i));
                x->removeAttribute ("accords_gate");
            }
        };
        retirer (xml->getChildByName ("CASES"));
        if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
            for (auto* e : tous->getChildIterator())
                retirer (e);
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        PluginProcessor v;
        v.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        v.synchroniserEmplacement();
        const bool ancien = v.parCasesCourantes().vide() && std::abs (v.apvts.getRawParameterValue ("accords_gate")->load() - 1.0f) < 1.0e-4f
                            && v.reglagesParametres().gateAccords == 100;
        verifier (garde && ancien, "etape Y : etat 8 : duree et motif de chaque case et gate relus ; un etat 7 : tout comme la progression, gate 100 %");
    }

    // Interface : le bandeau du selecteur porte "Duree de cet accord" et "Motif de cet accord" ; la case marquee.
    {
        auto banc = std::make_unique<Banc>();
        auto& p = *banc->plugin;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        if (editeur != nullptr)
        {
            editeur->adapter();
            auto& sel = editeur->selecteurOuvert();
            ok = ! sel.menuDuree().isVisible();
            editeur->ouvrirSelecteur (1);
            ok = ok && sel.menuDuree().isVisible() && sel.menuMotif().isVisible() && sel.menuDuree().choisie() == 0
                 && sel.menuMotif().getSelectedId() == 1 && sel.menuMotif().getRight() <= sel.getWidth();
            sel.menuDuree().curseur.setValue (3.0, juce::sendNotificationSync); // 2 mesures (etape AA : crans)
            sel.menuMotif().setSelectedId (2 + 5, juce::sendNotificationSync);
            const auto pc = p.parCasesCourantes();
            ok = ok && pc.duree[1] == 3 && pc.motif[1] == 6;
            const auto numero = p.chef().derniere().numero;
            const auto fin = juce::Time::getMillisecondCounter() + 20000;
            while (juce::Time::getMillisecondCounter() < fin && p.chef().derniere().numero == numero)
                juce::Thread::sleep (10);
            ok = ok && p.chef().derniere().decoupee;
            editeur->ouvrirSelecteur (2);
            ok = ok && sel.menuDuree().choisie() == 0;
            editeur->ouvrirSelecteur (1);
            ok = ok && sel.menuDuree().choisie() == 3 && sel.menuMotif().getSelectedId() == 7;
            editeur->repaint();
            ecrire (*ed, "compost-y-chef-100.png", 2.0f);
            editeur->choisirEchelle (1.5f);
            ecrire (*ed, "compost-y-chef-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
        }
        verifier (ok, "etape Y : interface : Duree et Motif de cet accord dans le bandeau du selecteur, relies a la case ouverte");
        p.editorBeingDeleted (ed.get());
        ed.reset();
    }

    // Rendu d'ecoute (COMPOST_CAPTURE) : l'Ecoute d'un chef en 4 voix (basse et accords), 110 BPM, accords d'une mesure :
    // 8 mesures comme avant, puis 10 avec la case 2 sur 2 mesures, la case 1 en croches et un gate de 60 %.
    if (capture.isNotEmpty())
    {
        Banc b;
        b.tete.bpm = 110.0;
        b.regler ("temoin", 45.0f);
        b.regler ("sortie", 1.0f);
        juce::String erreur;
        b.plugin->chef().attendre (20000);
        std::vector<float> son;
        b.enregistrement = &son;
        const double mesure = 4.0 * 60.0 / b.tete.bpm;
        b.secondes (8.0 * mesure);
        int croches = 0;
        for (int k = 0; k < nbMotifs; ++k)
            if (std::string (motifsDuPlugin[k]).find ("croche") != std::string::npos)
            {
                croches = k;
                break;
            }
        b.plugin->reglerCase (1, 3, 0);
        b.plugin->reglerCase (0, 0, croches + 1);
        b.regler ("accords_gate", 0.6f);
        b.plugin->chef().attendre (20000);
        b.secondes (10.0 * mesure);
        b.tete.lecture = false;
        b.secondes (1.0);
        juce::AudioBuffer<float> rendu (2, static_cast<int> (son.size()));
        for (int c = 0; c < 2; ++c)
            rendu.copyFrom (c, 0, son.data(), static_cast<int> (son.size()));
        juce::File f = juce::File (capture).getChildFile ("y-avant-apres.wav");
        f.deleteFile();
        if (auto flux = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            if (auto ecrivain = juce::WavAudioFormat().createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (48000.0).withNumChannels (2).withBitsPerSample (16)))
                ecrivain->writeFromAudioSampleBuffer (rendu, 0, rendu.getNumSamples());
    }
}

// Etape YB de la chaine 5 (CHAINE-5.md) : jeux de basse en plus, vitesse de la batterie.
void etapeYB()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto& base = compost_plugin::baseEmbarquee();
    const auto idDe = [] (PluginProcessor& p, int rang)
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (p.getParameters()[rang]);
        return r != nullptr ? r->getParameterID() : juce::String();
    };
    const auto val = [] (PluginProcessor& p, const char* id) { return juce::roundToInt (p.apvts.getRawParameterValue (id)->load()); };

    // Reglages : "batterie_vitesse" 67e reglage (rang 66), x1 ; "basse_jeu" garde ses six premieres valeurs, dix de plus au bout.
    {
        PluginProcessor p;
        auto* jeu = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("basse_jeu"));
        const juce::StringArray avant { "Suivre le motif", "Tenue", juce::String::fromUTF8 ("Pulsée"), "Fondamentale-quinte", "Octaves", "Marchante" };
        bool memes = jeu != nullptr && jeu->choices.size() == nbJeuxBasse;
        for (int k = 0; memes && k < avant.size(); ++k)
            memes = jeu->choices[k] == avant[k];
        verifier (memes && jeu->choices[13] == "Tumbao" && jeu->choices[15] == "Shuffle",
                  "etape YB : basse_jeu, les six valeurs d'avant inchangees, dix jeux au bout (16)");
        verifier (p.getParameters().size() >= 67 && idDe (p, 66) == "batterie_vitesse" && val (p, "batterie_vitesse") == vitesseBatterieDefaut
                      && p.apvts.getParameter ("batterie_vitesse")->getCurrentValueAsText() == "x1",
                  "etape YB : batterie_vitesse declare apres tous les autres (67e reglage), x1 par defaut",
                  juce::String (p.getParameters().size()) + " " + idDe (p, 66) + " " + p.apvts.getParameter ("batterie_vitesse")->getCurrentValueAsText());
        bool range = false, suivi = false;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            range = range || juce::String (PluginProcessor::idsEmplacement[k]) == "batterie_vitesse";
        for (int k = 0; k < Partage::nbReglagesRoles; ++k)
            suivi = suivi || juce::String (PluginProcessor::idsRoles[k]) == "batterie_vitesse";
        verifier (range && suivi, "etape YB : la vitesse est rangee dans les emplacements et suivie par les pupitres");
    }

    // Table : chaque jeu de basse ajoute tient dans la table ; le tumbao n'attaque pas au premier temps.
    {
        Reglages r;
        r.mesuresParAccord = 1;
        std::string err;
        bool tous = true;
        juce::String rate;
        for (int j = 6; j < nbJeuxBasse; ++j)
        {
            auto x = r;
            x.basseJeu = j;
            Table t;
            bool bon = composerTable (base, x, t, err) && t.nbBasse > 0 && t.alerte[0] == 0;
            for (int i = 0; bon && i < t.nbBasse; ++i)
                bon = t.basse[i].fin > t.basse[i].debut && t.basse[i].fin <= t.cases + 1.0e-5f && t.basse[i].hauteur >= 35 && t.basse[i].hauteur <= 61;
            if (! bon && rate.isEmpty())
                rate << j << " " << err;
            tous = tous && bon;
        }
        verifier (tous, "etape YB : les dix jeux ajoutes tiennent dans la table, dans le cycle, entre 35 et 61", rate);
        // Fx, 02/01/2027 : tous les presets a la meme hauteur. La tonique se pose entre re (38) et do diese (49) dans les douze tons.
        bool memeHauteur = true;
        for (int ton = 0; ton < 12; ++ton)
        {
            auto x = r;
            x.tonique = ton;
            x.basseJeu = 1;
            Table t;
            const bool bon = composerTable (base, x, t, err) && t.nbBasse > 0 && t.basse[0].hauteur >= 38 && t.basse[0].hauteur <= 49;
            memeHauteur = memeHauteur && bon;
        }
        verifier (memeHauteur, "basse : la premiere note entre 38 et 49 dans les douze tons");
        auto tb = r;
        tb.basseJeu = 13;
        Table t;
        verifier (composerTable (base, tb, t, err) && t.nbBasse == 2 * t.cases && std::abs (t.basse[0].debut - 1.5f / 4.0f) < 1.0e-4f,
                  "etape YB : tumbao dans la table, deux notes par mesure, la premiere sur le et du 2");
        // Accords de deux mesures : l'accord suivant n'est anticipe qu'au 4 de la seconde mesure (relecture).
        tb.mesuresParAccord = 2;
        Table t2;
        bool milieu = composerTable (base, tb, t2, err) && t2.nbBasse == 4 * t2.cases;
        for (int i = 0; milieu && i < t2.nbBasse; ++i)
        {
            const float dans = t2.basse[i].debut - std::floor (t2.basse[i].debut);
            const int k = static_cast<int> (std::floor (t2.basse[i].debut));
            if (std::abs (dans - 3.0f / 8.0f) < 1.0e-4f)
                milieu = t2.basse[i].hauteur % 12 == t2.hauteurs[k][0] % 12;
        }
        verifier (milieu, "etape YB : tumbao, accord de deux mesures : la cible au 4 de la premiere mesure, l'anticipation seulement a la fin");
    }

    // Vitesse : x2 double les frappes du patron (rock simple, sans remplissage), /2 les divise ; x1 = la table d'avant.
    {
        Reglages r;
        r.mesuresParAccord = 1;
        std::string err;
        Table t1, t2, t4, d2;
        auto x2 = r, x4 = r, s2 = r;
        x2.batterieVitesse = 3;
        x4.batterieVitesse = 4;
        s2.batterieVitesse = 1;
        const bool ok = composerTable (base, r, t1, err) && composerTable (base, x2, t2, err) && composerTable (base, x4, t4, err)
                        && composerTable (base, s2, d2, err);
        verifier (ok && t1.nbBatterie > 0 && t2.nbBatterie == 2 * t1.nbBatterie && t4.nbBatterie == 4 * t1.nbBatterie && 2 * d2.nbBatterie == t1.nbBatterie,
                  "etape YB : la vitesse de la batterie dans la table (x2, x4, /2)",
                  juce::String (t1.nbBatterie) + " / " + juce::String (t2.nbBatterie) + " / " + juce::String (t4.nbBatterie) + " / " + juce::String (d2.nbBatterie));
        // Au plus vite (x4, 8 accords de 4 mesures, le patron le plus dense) : refusee avec un message, jamais tronquee.
        auto dense = r;
        dense.accords = 8;
        dense.mesuresParAccord = 4;
        dense.batterieVitesse = 4;
        dense.batteriePatron = echelleDesPatrons (base).back();
        Table td;
        composerTable (base, dense, td, err);
        verifier (td.nbBatterie == 0 ? td.alerteBatterie[0] != 0 : td.nbBatterie <= notesBatterieMax,
                  "etape YB : batterie x4 sur un long cycle dense : jouee, ou refusee avec un message", juce::String (td.alerteBatterie));
    }

    // Etat : jeu et vitesse se gardent ; un etat sans "batterie_vitesse" (0.1.15) se relit en x1.
    {
        PluginProcessor p;
        p.apvts.getParameter ("basse_jeu")->setValueNotifyingHost (p.apvts.getParameter ("basse_jeu")->convertTo0to1 (15.0f));
        p.apvts.getParameter ("batterie_vitesse")->setValueNotifyingHost (p.apvts.getParameter ("batterie_vitesse")->convertTo0to1 (4.0f));
        p.synchroniserEmplacement();
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const bool garde = val (q, "basse_jeu") == 15 && val (q, "batterie_vitesse") == 4 && q.reglagesParametres().batterieVitesse == 4;
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        if (auto* e = xml->getChildByAttribute ("id", "batterie_vitesse"))
            xml->removeChildElement (e, true);
        if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
            for (auto* e : tous->getChildIterator())
                e->removeAttribute ("batterie_vitesse");
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        PluginProcessor v;
        v.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        v.synchroniserEmplacement();
        verifier (garde && val (v, "batterie_vitesse") == vitesseBatterieDefaut && val (v, "basse_jeu") == 15,
                  "etape YB : etat : jeu Shuffle et vitesse x4 relus ; un etat sans la vitesse : x1");
    }

    // Pupitre : la vitesse va du chef au pupitre et revient.
    {
        auto chef = std::make_unique<Banc>();
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (partieBatterie));
        chef->bloc();
        chef->regler ("batterie_vitesse", 3.0f);
        chef->plugin->synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
        const bool recu = val (*pupitre.plugin, "batterie_vitesse") == 3;
        pupitre.regler ("batterie_vitesse", 0.0f);
        pupitre.plugin->synchroniserRoles();
        chef->plugin->synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
        verifier (recu && val (*chef->plugin, "batterie_vitesse") == 0, "etape YB : la vitesse de la batterie va du chef au pupitre et revient");
    }

    // Interface : menu des jeux de basse par familles, curseur sur l'echelle, Vitesse dans les reglages de la batterie.
    {
        auto banc = std::make_unique<Banc>();
        auto& p = *banc->plugin;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        if (editeur != nullptr)
        {
            auto& menu = editeur->menuDuRole (partieBasse);
            ok = menu.getNumItems() == nbJeuxBasse && menu.getText() == "Suivre le motif";
            const auto echelle = echelleDesJeuxBasse();
            std::vector<int> triee (echelle);
            std::sort (triee.begin(), triee.end());
            bool complete = static_cast<int> (triee.size()) == nbJeuxBasse;
            for (int k = 0; complete && k < nbJeuxBasse; ++k)
                complete = triee[static_cast<size_t> (k)] == k;
            auto& g = editeur->glisseDuRole (partieBasse);
            g.setValue (3.0, juce::sendNotificationSync);
            ok = ok && complete && val (p, "basse_jeu") == echelle[3] && menu.getSelectedId() == echelle[3] + 1
                 && juce::roundToInt (g.getMaximum()) == nbJeuxBasse - 1;
            menu.setSelectedId (14 + 1, juce::sendNotificationSync); // Funk, choisi au menu
            ok = ok && val (p, "basse_jeu") == 14 && juce::roundToInt (g.getValue()) == static_cast<int> (std::find (echelle.begin(), echelle.end(), 14) - echelle.begin());
            editeur->adapter();
            editeur->repaint();
            ecrire (*ed, "compost-yb-basse.png", 2.0f);
            p.choisirRole (partieBatterie);
            p.apvts.getParameter ("batterie_vitesse")->setValueNotifyingHost (p.apvts.getParameter ("batterie_vitesse")->convertTo0to1 (3.0f));
            editeur->adapter();
            editeur->resized();
            editeur->repaint();
            ecrire (*ed, "compost-yb-batterie.png", 2.0f);
            editeur->choisirEchelle (1.5f);
            ecrire (*ed, "compost-yb-batterie-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
        }
        verifier (ok, "etape YB : interface : menu des jeux par familles, curseur du simple au dense, menu et curseur relies");
        p.editorBeingDeleted (ed.get());
        ed.reset();
    }
}

// Etape Z de la chaine 5 (CHAINE-5.md ; PALIER-4.md 4.7 volet 3) : edition des notes dans la portee.
void etapeZ()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto nouvelleTable = [] (PluginProcessor& p, std::uint32_t numero)
    {
        const auto fin = juce::Time::getMillisecondCounter() + 20000;
        while (juce::Time::getMillisecondCounter() < fin && p.chef().derniere().numero == numero)
            juce::Thread::sleep (10);
        p.chef().attendre (20000);
        return p.chef().derniere();
    };
    // Un autre son de l'accord de la case k, au-dessus de la voix v (dans l'octave), 0 s'il n'y en a pas.
    const auto autreSon = [] (const Table& t, int k, int v)
    {
        const int h = t.hauteurs[k][v];
        for (int x = h + 1; x <= h + 12; ++x)
            for (int w = 0; w < voixTable; ++w)
                if ((t.hauteurs[k][w] - x) % 12 == 0)
                    return x;
        return 0;
    };

    Banc banc;
    auto& p = *banc.plugin;
    banc.regler ("rythme_harmonique", 1.0f); // etape AD : des cases voisines differentes (le test change l'accord d'une case)
    p.chef().attendre (20000);
    const auto t0 = p.chef().derniere();
    const int k = 1, i = caseDuCycle (t0, k), voix = 3;
    const int cible = autreSon (t0, k, voix);
    verifier (t0.cases >= 4 && cible > 0 && t0.imposees[k] == 0, "etape Z : une table de depart, un autre son de l'accord au-dessus du soprano");

    // Imposer : la note est jouee, la conduite se refait autour (les autres cases restent des dispositions de leur accord).
    juce::String erreur;
    const bool impose = p.imposerNote (i, voix, cible, erreur);
    const auto t1 = nouvelleTable (p, t0.numero);
    bool partout = impose && t1.cases == t0.cases;
    for (int x = 0; partout && x < t1.cases; ++x)
        if (caseDuCycle (t1, x) == i)
            partout = t1.hauteurs[x][voix] == cible && (t1.imposees[x] & (1u << voix)) != 0;
    bool memesAccords = partout;
    for (int x = 0; memesAccords && x < t1.cases; ++x)
        memesAccords = std::strcmp (t1.chiffrages[x], t0.chiffrages[x]) == 0;
    verifier (partout && memesAccords && p.peutAnnulerNote(), "etape Z : note imposee jouee a chaque passage de sa case, memes accords",
              erreur + " " + juce::String (t1.hauteurs[k][voix]) + " / " + juce::String (cible));
    {
        compost_plugin::Reglages r;
        p.reglagesDuChef (r);
        std::string e;
        const auto texte = recetteDe (compost_plugin::baseEmbarquee(), r, e);
        verifier (texte.find ("\"imposees\": [{ \"accord\": " + std::to_string (i + 1) + ", \"voix\": 4") != std::string::npos,
                  "etape Z : la recette du chef porte la note imposee (voix.imposees)", juce::String (texte));
    }

    // Refus : une note hors de l'accord ne change rien et le message nomme la regle.
    {
        int hors = t1.hauteurs[k][voix] + 1;
        for (bool dans = true; dans; ++hors)
        {
            dans = false;
            for (int w = 0; w < voixTable; ++w)
                dans = dans || (t1.hauteurs[k][w] - hors) % 12 == 0;
            if (! dans)
                break;
        }
        const auto avant = p.parCasesCourantes();
        juce::String e;
        const bool refuse = ! p.imposerNote (i, voix, hors, e);
        verifier (refuse && e.contains ("voix-note-imposee") && p.parCasesCourantes() == avant,
                  "etape Z : note hors de l'accord refusee avec la regle, rien ne change", e);
        verifier (! p.imposerNote (i, 0, t1.hauteurs[k][0], e), "etape Z : la basse ne se deplace pas (seules les voix des accords)");
    }

    // Etat : relu tel quel ; un etat d'avant (sans "n") : aucune note imposee.
    {
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        PluginProcessor v;
        v.setStateInformation (etat.getData(), static_cast<int> (etat.getSize()));
        const auto lu = v.parCasesCourantes();
        verifier (lu.note == p.parCasesCourantes().note && lu.noteSur == p.parCasesCourantes().noteSur && lu.notesImposees (i),
                  "etape Z : etat : notes imposees et accord relus");
        auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), static_cast<int> (etat.getSize()));
        bool retire = false;
        if (xml != nullptr)
            for (auto* e : xml->getChildIterator())
                for (int c = 0; c < accordsMax; ++c)
                    if (e->hasAttribute ("n" + juce::String (c)))
                    {
                        e->setAttribute ("n" + juce::String (c), "abc,,");
                        retire = true;
                    }
        juce::MemoryBlock abime;
        if (xml != nullptr)
            juce::AudioProcessor::copyXmlToBinary (*xml, abime);
        PluginProcessor w;
        w.setStateInformation (abime.getData(), static_cast<int> (abime.getSize()));
        verifier (retire && ! w.parCasesCourantes().notesImposees (i), "etape Z : etat abime : notes illisibles = libres, sans planter");
    }

    // Une autre tonique : la note dort aussi (elle serait etrangere a l'accord), sans alerte ; la tonique rendue la rend.
    {
        const int tonique = juce::roundToInt (p.apvts.getRawParameterValue ("tonique")->load());
        const auto n0 = p.chef().derniere().numero;
        banc.regler ("tonique", static_cast<float> ((tonique + 2) % 12));
        const auto ta = nouvelleTable (p, n0);
        bool dort = juce::String (ta.alerte).isEmpty();
        for (int x = 0; x < ta.cases; ++x)
            dort = dort && ta.imposees[x] == 0;
        banc.regler ("tonique", static_cast<float> (tonique));
        const auto tb = nouvelleTable (p, ta.numero);
        verifier (dort && tb.hauteurs[k][voix] == cible && (tb.imposees[k] & (1u << voix)) != 0,
                  "etape Z : une autre tonique laisse dormir la note sans alerte, la tonique rendue la rend", juce::String (ta.alerte));
    }

    // Un autre accord a la case : la note dort (pas jouee, gardee) ; l'accord rendu la rend.
    {
        const auto chiffrage = juce::String::fromUTF8 (t1.chiffrages[k]);
        const auto& base = compost_plugin::baseEmbarquee();
        compost_plugin::Reglages r;
        p.reglagesDuChef (r);
        juce::String autre;
        for (const auto& a : accordsDuModeDe (base, r))
            if (juce::String::fromUTF8 (a.c_str()) != chiffrage && autre.isEmpty()
                && juce::String::fromUTF8 (a.c_str()) != juce::String::fromUTF8 (t1.chiffrages[(k + t1.cases - 1) % t1.cases])
                && juce::String::fromUTF8 (a.c_str()) != juce::String::fromUTF8 (t1.chiffrages[(k + 1) % t1.cases])) // pas deux cases voisines pareilles
                autre = juce::String::fromUTF8 (a.c_str());
        juce::String e;
        p.saisirCase (i, autre, e);
        auto t2 = nouvelleTable (p, t1.numero);
        for (int essai = 0; essai < 100 && juce::String::fromUTF8 (t2.chiffrages[k]) != autre; ++essai)
        {
            juce::Thread::sleep (50);
            p.chef().attendre (20000);
            t2 = p.chef().derniere();
        }
        bool dort = p.parCasesCourantes().notesImposees (i);
        for (int x = 0; x < t2.cases; ++x)
            dort = dort && t2.imposees[x] == 0;
        p.saisirCase (i, chiffrage, e);
        // Le chef peut publier deux fois (la case, puis la progression choisie de nouveau) : on attend l'etat stable.
        auto t3 = nouvelleTable (p, t2.numero);
        for (int essai = 0; essai < 100 && ! (t3.hauteurs[k][voix] == cible && (t3.imposees[k] & (1u << voix)) != 0); ++essai)
        {
            juce::Thread::sleep (50);
            p.chef().attendre (20000);
            t3 = p.chef().derniere();
        }
        verifier (dort && t3.hauteurs[k][voix] == cible && (t3.imposees[k] & (1u << voix)) != 0,
                  "etape Z : un autre accord laisse dormir la note, l'accord rendu la rend",
                  e + " dort " + juce::String ((int) dort) + " " + juce::String::fromUTF8 (t2.chiffrages[k]) + " autre " + autre + " / " + chiffrage + " h " + juce::String (t3.hauteurs[k][voix])
                      + " " + juce::String::fromUTF8 (t3.chiffrages[k]) + " " + juce::String::fromUTF8 (p.parCasesCourantes().noteSur[static_cast<size_t> (i)].data())
                      + " " + juce::String (t3.alerte));
        p.saisirCase (i, {}, e);
        nouvelleTable (p, t3.numero);
    }

    // Annuler, liberer.
    {
        const auto n0 = p.chef().derniere().numero;
        const bool annule = p.annulerNote();
        const auto t4 = nouvelleTable (p, n0);
        bool libre = annule && ! p.parCasesCourantes().notesImposees (i);
        for (int x = 0; libre && x < t4.cases; ++x)
            libre = t4.imposees[x] == 0;
        verifier (libre && ! p.peutAnnulerNote(), "etape Z : Annuler rend la conduite d'avant (aucune note imposee)");
        juce::String e;
        p.imposerNote (i, voix, cible, e);
        p.libererNote (i, voix);
        verifier (! p.parCasesCourantes().notesImposees (i) && p.peutAnnulerNote(), "etape Z : liberer une note (annulable)");
        p.annulerNote();
        verifier (p.parCasesCourantes().notesImposees (i), "etape Z : annuler la liberation rend la note");
        p.libererNote (i, -1);
    }

    // Pupitre : rien ne s'impose.
    {
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        juce::String e;
        verifier (! pupitre.plugin->imposerNote (i, voix, cible, e), "etape Z : un pupitre n'impose rien (le chef compose)");
    }

    // Interface : glisser une tete de note de la portee Accords vers un autre son de l'accord.
    {
        auto banc2 = std::make_unique<Banc>();
        auto& q = *banc2->plugin;
        q.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (q.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        if (editeur != nullptr)
        {
            editeur->adapter();
            auto& cy = editeur->cycleInterne();
            const auto t = q.chef().derniere();
            const auto geo = cy.geometrie (t);
            const auto* rangee = geo.rangeeDe (partieAccords);
            const int c2 = autreSon (t, k, voix);
            ok = rangee != nullptr && c2 > 0;
            if (ok)
            {
                // La cible sous la souris : le y de la tete de cette hauteur sur la portee Accords.
                const auto mise = compost_plugin::portee::miseSeule (geo.interligne, rangee->yDoCentral);
                const float y = mise.y (compost_plugin::portee::noteEntrante (c2, t.orthographiee ? t.quintes : 0).pas, false);
                ok = cy.cibleSous (t, geo, k, t.hauteurs[k][voix], y) == c2
                     && cy.cibleSous (t, geo, k, t.hauteurs[k][voix], mise.y (compost_plugin::portee::noteEntrante (t.hauteurs[k][voix], 0).pas, false)) == t.hauteurs[k][voix];
                ok = ok && cy.deposerNote (k, voix, c2);
                const auto t5 = nouvelleTable (q, t.numero);
                ok = ok && t5.hauteurs[k][voix] == c2 && cy.messageNote.contains (juce::String::fromUTF8 ("imposé"));
                editeur->adapter();
                cy.actualiser();
                ok = ok && cy.boutonAnnuler().isVisible();
                editeur->repaint();
                ecrire (*ed, "compost-z-chef-100.png", 2.0f);
                (void) ed->createComponentSnapshot (ed->getLocalBounds()); // un dessin, meme sans capture (CI)
                ok = ok && cy.notesImposeesDessinees > 0;
                // Une note impossible : refusee, le message le dit.
                const bool refus = ! cy.deposerNote (k, voix, t5.hauteurs[k][voix] + 1);
                ok = ok && refus && cy.messageNote.startsWith ("Impossible");
                editeur->repaint();
                ecrire (*ed, "compost-z-refus.png", 2.0f);
                editeur->choisirEchelle (1.5f);
                ecrire (*ed, "compost-z-chef-150.png", 1.0f);
                editeur->choisirEchelle (1.0f);
            }
        }
        verifier (ok, "etape Z : interface : glisser une note l'aimante sur un son de l'accord, l'impose, la cercle ; refus dit");
        q.editorBeingDeleted (ed.get());
        ed.reset();
    }

    // Rendu d'ecoute (COMPOST_CAPTURE) : l'Ecoute d'un chef en 4 voix, 100 BPM : 8 mesures libres, puis 8 avec le soprano
    // de la case 2 impose un son plus haut (la conduite se refait autour).
    if (capture.isNotEmpty())
    {
        Banc b;
        b.tete.bpm = 100.0;
        b.regler ("temoin", 45.0f);
        b.regler ("sortie", 1.0f);
        b.plugin->chef().attendre (20000);
        std::vector<float> son;
        b.enregistrement = &son;
        const double mesure = 4.0 * 60.0 / b.tete.bpm;
        b.secondes (8.0 * mesure);
        const auto t = b.plugin->chef().derniere();
        juce::String e;
        b.plugin->imposerNote (caseDuCycle (t, 1), 3, autreSon (t, 1, 3), e);
        b.plugin->chef().attendre (20000);
        b.secondes (8.0 * mesure);
        b.tete.lecture = false;
        b.secondes (1.0);
        juce::AudioBuffer<float> rendu (2, static_cast<int> (son.size()));
        for (int c = 0; c < 2; ++c)
            rendu.copyFrom (c, 0, son.data(), static_cast<int> (son.size()));
        juce::File f = juce::File (capture).getChildFile ("z-note-imposee.wav");
        f.deleteFile();
        if (auto flux = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            if (auto ecrivain = juce::WavAudioFormat().createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (48000.0).withNumChannels (2).withBitsPerSample (16)))
                ecrivain->writeFromAudioSampleBuffer (rendu, 0, rendu.getNumSamples());
    }
}

// Etape ZM de la chaine 5 (CHAINE-5.md ; retour 15 de Fx du 04/12 ; PALIER-4.md 4.9) : la melodie. Densite jusqu'a la
// ronde (defaut des instances neuves), forme de la phrase, notes de passage, silences, notes liees (defaut), glide,
// etendue montree en notes.
/** Etape AA de la chaine 6 (audit du 05/12) : corrections sans changer la mise en page. Cache de la table de l'interface,
    macros en rendu hors temps reel, roles affiche et joue (question 1), pupitre a sa seule portee (question 2), Ecoute a
    30 % (question 8), sortie "Tous les roles" (question 9), duree des accords reordonnee (etat 10), noms vus par l'hote,
    anciens reglages non automatisables, reglagesDuRole complet, version du moteur. */
void etapeAA()
{
    using namespace compost_plugin;
    const auto hote = [] (PluginProcessor& p, const char* id, float normalisee) { p.apvts.getParameter (id)->setValueNotifyingHost (normalisee); };
    const auto norme = [] (PluginProcessor& p, const char* id) { return p.apvts.getParameter (id)->getValue(); };
    const auto proche = [] (float a, float b) { return std::abs (a - b) < 0.011f; };

    // Cache de la table : une copie seulement quand elle change ; la meme que tableVue.
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        const bool premiere = p.rafraichirTableAffichee();
        const bool rien = ! p.rafraichirTableAffichee();
        const bool meme = p.tableAffichee().numero == p.tableVue().numero && p.tableAffichee().cases == p.tableVue().cases
                          && std::memcmp (p.tableAffichee().hauteurs, p.tableVue().hauteurs, sizeof (p.tableVue().hauteurs)) == 0;
        const auto numero = p.tableAffichee().numero;
        hote (p, "graine", p.apvts.getParameter ("graine")->convertTo0to1 (77.0f));
        for (const auto fin = juce::Time::getMillisecondCounter() + 20000; p.chef().derniere().numero == numero && juce::Time::getMillisecondCounter() < fin;)
            juce::Thread::sleep (5);
        const bool suit = p.rafraichirTableAffichee() && p.tableAffichee().numero != numero && p.tableAffichee().numero == p.tableVue().numero;
        verifier (premiere && rien && meme && suit, "etape AA : table de l'interface en cache (copiee seulement quand son numero change)");
    }

    // Macros en rendu hors temps reel : l'automation d'une macro s'applique dans processBlock, sans la minuterie.
    {
        PluginProcessor p;
        auto& m = p.lesMacros();
        m.choisirPage (3); // Libre
        const bool assigne = m.assigner (0, "arpege_gate", 0.0f, 1.0f) && m.assigner (0, "melodie_ornements", 1.0f, 0.0f);
        m.suivre(); // la minuterie a vu la page (plan publie)
        p.setRateAndBufferSizeDetails (48000.0, 256);
        p.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> audio (2, 256);
        juce::MidiBuffer midi;
        p.setNonRealtime (true);
        hote (p, "macro_1", 0.7f);
        p.processBlock (audio, midi);
        const bool horsTempsReel = proche (norme (p, "arpege_gate"), 0.7f) && proche (norme (p, "melodie_ornements"), 0.3f);
        hote (p, "macro_1", 0.25f);
        p.processBlock (audio, midi);
        const bool suitLAutomation = proche (norme (p, "arpege_gate"), 0.25f) && proche (norme (p, "melodie_ornements"), 0.75f);
        // En temps reel, rien dans processBlock (la minuterie s'en charge).
        p.setNonRealtime (false);
        hote (p, "macro_1", 0.9f);
        p.processBlock (audio, midi);
        const bool tempsReel = proche (norme (p, "arpege_gate"), 0.25f);
        m.suivre();
        const bool minuterie = proche (norme (p, "arpege_gate"), 0.9f);
        verifier (assigne && horsTempsReel && suitLAutomation && tempsReel && minuterie,
                  "etape AA : macros appliquees en rendu hors temps reel (export), par la minuterie en temps reel");
    }

    // Propriete des assignations de macros (XM), graine fixe : quelle que soit la plage, une macro qui bouge pose chacun
    // de ses reglages a min + v x (max - min), arrondi au pas du reglage ; en rendu hors temps reel, pareil.
    {
        std::mt19937 hasard (20261205);
        const char* const cibles[] = { "arpege_gate", "melodie_ornements", "melodie_passage", "melodie_silences", "accords_gate",
                                       "rang", "accords", "sons", "texture", "melodie_phrase", "batterie_vitesse", "basse_jeu" };
        int justes = 0, essais = 0;
        for (int cas = 0; cas < 40; ++cas)
        {
            PluginProcessor p;
            auto& m = p.lesMacros();
            m.choisirPage (3);
            std::uniform_real_distribution<float> u (0.0f, 1.0f);
            std::vector<std::tuple<juce::String, float, float>> poses;
            const int n = 1 + static_cast<int> (hasard() % 6);
            for (int i = 0; i < n; ++i)
            {
                const juce::String id = cibles[hasard() % std::size (cibles)];
                const float lo = u (hasard), hi = u (hasard);
                if (m.assigner (0, id, lo, hi))
                {
                    poses.erase (std::remove_if (poses.begin(), poses.end(), [&] (const auto& x) { return std::get<0> (x) == id; }), poses.end());
                    poses.emplace_back (id, lo, hi);
                }
            }
            const float v = u (hasard);
            const bool horsTempsReel = (cas % 2) == 1;
            if (horsTempsReel)
            {
                m.suivre();
                p.setNonRealtime (true);
                p.setRateAndBufferSizeDetails (48000.0, 64);
                p.prepareToPlay (48000.0, 64);
                hote (p, "macro_1", v);
                juce::AudioBuffer<float> audio (2, 64);
                juce::MidiBuffer midi;
                p.processBlock (audio, midi);
            }
            else
            {
                auto* x = p.apvts.getParameter ("macro_1");
                x->beginChangeGesture();
                x->setValueNotifyingHost (v);
                x->endChangeGesture();
                m.suivre();
            }
            const float vue = p.apvts.getParameter ("macro_1")->getValue();
            for (const auto& [id, lo, hi] : poses)
            {
                auto* r = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id));
                const float attendue = r->convertTo0to1 (r->convertFrom0to1 (juce::jlimit (0.0f, 1.0f, lo + vue * (hi - lo))));
                ++essais;
                justes += std::abs (r->getValue() - attendue) < 1.0e-4f ? 1 : 0;
            }
        }
        verifier (essais > 40 && justes == essais, "etape AA : propriete des assignations de macros (40 tirages, temps reel et hors temps reel)",
                  juce::String (justes) + " / " + juce::String (essais));
    }

    // Defauts et noms : Ecoute 30 %, sortie "Tous les roles", duree des accords du plus court au plus long, noms alignes
    // sur l'interface, anciens reglages non automatisables, version du moteur.
    {
        PluginProcessor p;
        auto* sortie = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("sortie"));
        auto* duree = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("duree_accord"));
        const bool defauts = p.apvts.getRawParameterValue ("temoin")->load() == 0.0f && sortie != nullptr
                             && sortie->choices[1] == juce::String::fromUTF8 ("Tous les rôles") && duree != nullptr
                             && duree->choices == juce::StringArray { "1/2 mesure", "1 mesure", "2 mesures", "4 mesures" }
                             && juce::roundToInt (p.apvts.getRawParameterValue ("duree_accord")->load()) == 3;
        const bool noms = p.apvts.getParameter ("melodie_ambitus")->getName (64) == juce::String::fromUTF8 ("Mélodie : étendue")
                          && p.apvts.getParameter ("melodie_ambitus")->getCurrentValueAsText() == juce::String::fromUTF8 ("Septième majeure")
                          && p.apvts.getParameter ("duree_accord")->getName (64) == juce::String::fromUTF8 ("Accords : durée")
                          && p.apvts.getParameter ("basse_jeu")->getName (64) == "Basse : jeu"
                          && p.apvts.getParameter ("batterie_patron")->getName (64) == "Batterie : patron";
        bool anciens = true;
        for (const char* id : { "role", "style", "surprise", "rythme" })
            anciens = anciens && ! p.apvts.getParameter (id)->isAutomatable();
        for (const char* id : { "partie", "motif", "macro_1", "temoin" })
            anciens = anciens && p.apvts.getParameter (id)->isAutomatable();
        juce::String d;
        d << static_cast<int> (defauts) << static_cast<int> (noms) << static_cast<int> (anciens) << " " << p.apvts.getParameter ("melodie_ambitus")->getName (64)
          << " | " << p.apvts.getParameter ("melodie_ambitus")->getCurrentValueAsText();
        for (const char* id : { "role", "style", "surprise", "rythme", "partie", "motif", "macro_1", "temoin" })
            d << " " << id << static_cast<int> (p.apvts.getParameter (id)->isAutomatable());
        verifier (defauts && noms && anciens && std::string (compost::versionMoteur) == "0.38.0",
                  "etape AA : Ecoute 0 % (question 8 b), Tous les roles, durees ordonnees, noms de l'hote alignes, anciens reglages non automatisables, moteur 0.38.0 (etape DB)", d);
    }

    // Etat 9 et moins : la duree des accords convertie (2 mesures et 1/2 mesure echangees), dans l'etat et un emplacement.
    {
        PluginProcessor source;
        hote (source, "duree_accord", 0.0f);
        juce::MemoryBlock bloc;
        source.getStateInformation (bloc);
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        bool ok = xml != nullptr;
        if (xml != nullptr)
        {
            xml->setAttribute ("version_etat", 9);
            for (auto* enfant : xml->getChildIterator())
                if (enfant->getStringAttribute ("id") == "duree_accord")
                    enfant->setAttribute ("value", 0.0); // ancien rang 0 : 2 mesures
            if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
                if (auto* e = tous->getFirstChildElement())
                {
                    e->setAttribute ("rempli", true);
                    e->setAttribute ("duree_accord", 2.0); // ancien rang 2 : 1/2 mesure
                }
            juce::MemoryBlock vieux;
            juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
            PluginProcessor q;
            q.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
            ok = juce::roundToInt (q.apvts.getRawParameterValue ("duree_accord")->load()) == 2;
            q.synchroniserEmplacement();
            ok = ok && juce::roundToInt (q.apvts.getRawParameterValue ("duree_accord")->load()) == 0;
            juce::MemoryBlock relu;
            q.getStateInformation (relu);
            auto x2 = juce::AudioProcessor::getXmlFromBinary (relu.getData(), static_cast<int> (relu.getSize()));
            ok = ok && x2 != nullptr && x2->getIntAttribute ("version_etat") == 10;
        }
        verifier (ok, "etape AA : etat 9 relu, duree des accords convertie (etat et emplacement), etat 10 ecrit");
    }

    // reglagesDuRole : chaque reglage d'un role dans exactement un role ; muets et redemarrage dans aucun.
    {
        int compte[Partage::nbReglagesRoles] {};
        for (int r = 0; r < nbRoles; ++r)
        {
            int rangs[PluginProcessor::reglagesParRoleMax] {};
            const int n = PluginProcessor::reglagesDuRole (r, rangs);
            for (int i = 0; i < n; ++i)
                ++compte[rangs[i]];
        }
        bool ok = true;
        for (int i = 0; i < Partage::nbReglagesRoles; ++i)
        {
            const bool muetOuRedemarrage = (i >= 16 && i <= 21) || i == 49 || i == 54 || i == 58; // etape AN : muet_nappe au rang 49 ; AO : muet_contrechant au 54 ; CF : muet_fx au 58
            ok = ok && compte[i] == (muetOuRedemarrage ? 0 : 1);
        }
        int rangs[PluginProcessor::reglagesParRoleMax] {};
        const int nMelodie = PluginProcessor::reglagesDuRole (partieMelodie, rangs);
        ok = ok && nMelodie == 15 && std::string (PluginProcessor::idsRoles[rangs[14]]) == "phrase_melodie" && std::string (PluginProcessor::idsRoles[rangs[8]]) == "melodie_glide"
             && std::string (PluginProcessor::idsRoles[rangs[9]]) == "melodie_accents" // etape AH : + les accents
             && std::string (PluginProcessor::idsRoles[rangs[12]]) == "melodie_ducking" // etape AK : + les messages
             && std::string (PluginProcessor::idsRoles[rangs[13]]) == "melodie_bend"; // etape AM : + la molette
        verifier (ok, "etape AA : reglagesDuRole complet (Y, YB, ZM compris), muets et redemarrage a aucun role");
    }

    // Role affiche et role joue (question 1), pupitre a sa seule portee (question 2).
    {
        Banc chef, pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.plugin->choisirRole (partieBasse);
        pupitre.plugin->synchroniserPartie();
        auto& p = *chef.plugin;
        p.choisirRole (partieAccords);
        p.afficherRole (partieArpege);
        const bool affiche = p.roleAfficheVu() == partieArpege && p.roleDeLaPiste() == partieAccords;
        p.choisirRole (partieMelodie);
        const bool suit = p.roleAfficheVu() == partieMelodie && p.roleAfficheVu() == p.roleDeLaPiste();
        pupitre.plugin->afficherRole (partieArpege); // etape AB2 : un pupitre affiche aussi les autres portees
        const bool pupitreAffiche = pupitre.plugin->roleAfficheVu() == partieArpege && pupitre.plugin->roleDeLaPiste() == partieBasse
                                    && pupitre.plugin->porteesAffichees() == pupitre.plugin->porteesVues() && p.porteesAffichees() == p.porteesVues();
        pupitre.plugin->afficherRole (-1);
        const bool pupitreRevient = pupitre.plugin->roleAfficheVu() == partieBasse;
        verifier (affiche && suit && pupitreAffiche && pupitreRevient,
                  "etapes AA et AB2 : un clic affiche une portee sans changer le role joue, sur un chef comme sur un pupitre");
    }

    // Etape DG (a la place de "Plus", etape AB2) : tous les reglages de la voix choisie a l'ecran ; menu "joue"
    // dans l'en-tete (seul geste qui change le role joue ; un role sans portee y est grise sur un chef).
    {
        Banc b;
        auto& p = *b.plugin;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        juce::String detail;
        if (editeur != nullptr)
        {
            p.choisirRole (partieAccords);
            p.synchroniserPartie();
            p.afficherRole (partieMelodie);
            p.chef().attendre (20000);
            p.rafraichirTableAffichee();
            editeur->adapter();
            // Etape EA : chaque voix, son preset et son motif au bout de sa portee ; tous ses reglages dans le bandeau quand elle
            // est choisie ; rien ne deborde ni ne se chevauche, chef ou pupitre.
            bool lignes = true, bandeaux = true;
            auto& cycle = editeur->cycleInterne();
            const auto g = cycle.geometrie (p.tableVue());
            const auto separes = [] (const std::vector<juce::Component*>& ici)
            {
                bool ok = true;
                for (size_t i = 0; i < ici.size(); ++i)
                    for (size_t j = i + 1; j < ici.size(); ++j)
                        ok = ok && ! ici[i]->getBounds().intersects (ici[j]->getBounds());
                return ok;
            };
            for (int role = 0; role < nbRoles; ++role)
            {
                editeur->choisirVoix (role);
                const auto* rangee = g.rangeeDe (role);
                const auto zone = rangee != nullptr ? rangee->zone.getSmallestIntegerContainer().withLeft (cycle.xDroite()).withRight (cycle.getWidth()) + cycle.getPosition() : juce::Rectangle<int>();
                const std::vector<juce::Component*> ici { &editeur->presetDuRole (role), &editeur->glisseDuRole (role), &editeur->menuDuRole (role) };
                for (auto* x : ici)
                    lignes = lignes && x->isVisible() && zone.contains (x->getBounds()) && x->getWidth() >= 20 && x->getHeight() >= 18;
                lignes = lignes && separes (ici);
                auto& bandeau = editeur->bandeauDeLaVoix();
                auto tous = editeur->controlesDeLigne (role);
                for (auto* x : editeur->controlesDuBandeau (role))
                    tous.push_back (x);
                int vus = 0;
                for (auto* x : bandeau.getChildren())
                    vus += x->isVisible() ? 1 : 0;
                bandeaux = bandeaux && bandeau.isVisible() && vus == static_cast<int> (tous.size()) && separes (tous);
                for (auto* x : tous)
                {
                    const bool bon = x->isVisible() && bandeau.getLocalBounds().contains (x->getBounds()) && x->getWidth() >= 40;
                    if (! bon)
                        std::printf ("    EA role %d : %s dans %s, visible %d\n", role, x->getBounds().toString().toRawUTF8(), bandeau.getLocalBounds().toString().toRawUTF8(), (int) x->isVisible());
                    bandeaux = bandeaux && bon;
                }
                detail << role << ":" << static_cast<int> (lignes) << static_cast<int> (bandeaux) << " ";
            }
            // Les huit voix tiennent dans la partition.
            const bool dansLaPartition = g.n == nbRoles && g.rangees[static_cast<size_t> (g.n - 1)].zone.getBottom() <= static_cast<float> (cycle.getHeight()) + 0.5f;
            // Un etat d'avant (0.1.54 et plus tot) porte "plus_ouverts" : ignore sans erreur, et plus ecrit.
            juce::MemoryBlock etat;
            p.getStateInformation (etat);
            auto arbre = juce::ValueTree::fromXml (*juce::AudioProcessor::getXmlFromBinary (etat.getData(), static_cast<int> (etat.getSize())));
            const bool plusEcrit = arbre.hasProperty ("plus_ouverts") || arbre.hasProperty ("zoom_partition_v");
            arbre.setProperty ("plus_ouverts", "n'importe quoi", nullptr);
            arbre.setProperty ("zoom_partition_v", 3.0, nullptr);
            juce::MemoryBlock ancien;
            juce::AudioProcessor::copyXmlToBinary (*arbre.createXml(), ancien);
            Banc avant;
            avant.plugin->setStateInformation (ancien.getData(), static_cast<int> (ancien.getSize()));
            const bool tolerant = ! plusEcrit && std::abs (avant.plugin->zoomH.load() - p.zoomH.load()) < 1.0e-6f
                                  && avant.plugin->roleDeLaPiste() == p.roleDeLaPiste();
            // Menu "joue" : il suit le role ; le choisir change le role joue ; un role sans portee est grise sur un chef.
            p.afficherRole (-1);
            editeur->adapter();
            const bool suit = editeur->menuJoue().getSelectedId() == partieAccords + 1 && editeur->menuJoue().isVisible()
                              && editeur->menuJoue().getBottom() <= droz::ui::metrics::header;
            editeur->menuJoue().setSelectedId (partieBatterie + 1, juce::sendNotificationSync);
            p.synchroniserPartie();
            const bool change = p.roleDeLaPiste() == partieBatterie && p.roleAfficheVu() == partieBatterie;
            editeur->cycleInterne().retirer (partieArpege);
            editeur->releverJoue();
            const bool grise = ! editeur->menuJoue().isItemEnabled (partieArpege + 1) && editeur->menuJoue().isItemEnabled (partieMelodie + 1);
            editeur->cycleInterne().ajouter (partieArpege);
            editeur->releverJoue();
            const bool reactive = editeur->menuJoue().isItemEnabled (partieArpege + 1);
            ok = lignes && bandeaux && tolerant && suit && change && grise && reactive && dansLaPartition;
            for (const bool x : { lignes, bandeaux, tolerant, suit, change, grise, reactive, dansLaPartition })
                detail << static_cast<int> (x);
        }
        verifier (ok, "etape DG : chaque reglage de la voix choisie a l'ecran (sans debord ni recouvrement), menu joue de l'en-tete", detail);
        p.editorBeingDeleted (ed.get());
    }

    // Sortie "Tous les roles" (question 9) : chaque role pose sur son canal, ensemble ; rien ne reste tenu a l'arret.
    {
        Banc b;
        b.quatreVoix = false;
        b.regler ("sortie", 1.0f);
        b.plugin->chef().attendre (20000);
        const auto t = b.plugin->chef().derniere();
        b.secondes (16.0);
        std::set<int> canaux;
        for (const auto& e : b.evenements)
            if (e.on)
                canaux.insert (e.canal);
        std::set<int> attendus { 1, 2 }; // la basse (sa ligne ou la voix grave) et les accords
        if (t.nbArpege > 0)
            attendus.insert (3);
        if (t.nbMelodie > 0)
            attendus.insert (4);
        if (t.nbBatterie > 0)
            attendus.insert (canalBatterie);
        if (t.nbNappe > 0) // etape AN
            attendus.insert (canalNappe);
        if (t.nbContrechant > 0) // etape AO
            attendus.insert (canalContrechant);
        b.tete.lecture = false;
        b.bloc();
        juce::String d;
        for (const int c : canaux)
            d << c << " ";
        verifier (canaux == attendus && attendus.size() >= 4 && b.tenues() == 0,
                  "etape AA : sortie Tous les roles, chaque role pose sur son canal, rien de tenu a l'arret", d);
        // Un role muet sort de "Tous les roles".
        Banc m;
        m.quatreVoix = false;
        m.regler ("sortie", 1.0f);
        m.regler ("muet_melodie", 1.0f);
        m.plugin->chef().attendre (20000);
        m.secondes (16.0);
        bool sansMelodie = true;
        for (const auto& e : m.evenements)
            sansMelodie = sansMelodie && ! (e.on && e.canal == 4);
        verifier (sansMelodie && ! m.evenements.empty(), "etape AA : Tous les roles sans un role muet");
    }
}

// Etape AC (chaine 6) : la melodie de la table chante au-dessus des accords (aucun avis de croisement ni de doublure
// du critique sur la recette du chef par defaut avec une melodie), velocites de phrase variees, l'etendue en intervalle.
void etapeAC()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    for (const int densite : { 0, 3 })
    {
        Reglages r;
        r.melodieDensite = densite;
        r.melodieAmbitus = 12;
        Table t;
        std::string err;
        const bool ok = composerTable (base, r, t, err);
        std::set<int> forces;
        for (int i = 0; i < t.nbMelodie; ++i)
            forces.insert (t.melodie[i].force);
        std::string e2;
        const auto texte = avecRoles (recetteDe (base, r, e2), densite == 0 ? "{ \"melodie\": { \"densite\": \"rondes\" } }"
                                                                            : "{ \"melodie\": { \"densite\": \"croches\" } }");
        const auto lu = compost::lireRecette (base, texte);
        const auto c = lu ? compost::composer (base, *lu.valeur) : compost::Composition {};
        int croisements = 0;
        for (const auto& a : c.avis)
            croisements += a.regle == "critique-croisement" || a.regle == "critique-doublure";
        verifier (ok && t.nbMelodie > 0 && c && croisements == 0 && (t.nbMelodie < 4 || forces.size() >= 2),
                  "etape AC : melodie au-dessus des accords (aucun croisement ni doublure), velocites de phrase",
                  juce::String (t.nbMelodie) + " notes, " + juce::String (static_cast<int> (forces.size())) + " velocites, "
                      + juce::String (croisements) + " avis " + juce::String (lu.erreur));
    }
    verifier (juce::String::fromUTF8 (nomEtendueMelodie (12)) == "Octave" && juce::String::fromUTF8 (nomEtendueMelodie (19)) == juce::String::fromUTF8 ("Douzième")
                  && juce::String::fromUTF8 (nomEtendueMelodie (18)) == juce::String::fromUTF8 ("Onzième augmentée"),
              "etape AC : l'etendue de la melodie en intervalle");
}

void etapeZM()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto& base = compost_plugin::baseEmbarquee();
    const auto idDe = [] (PluginProcessor& p, int rang)
    {
        auto* r = dynamic_cast<juce::RangedAudioParameter*> (p.getParameters()[rang]);
        return r != nullptr ? r->getParameterID() : juce::String();
    };
    const auto val = [] (PluginProcessor& p, const char* id) { return juce::roundToInt (p.apvts.getRawParameterValue (id)->load()); };
    const char* const nouveaux[] = { "melodie_forme", "melodie_passage", "melodie_silences", "melodie_liees", "melodie_glide" };

    // Reglages : cinq declares apres tous les autres (rangs 67 a 71), defauts, ranges et suivis ; la densite en tete Rondes.
    {
        PluginProcessor p;
        bool rangs = p.getParameters().size() >= 74 && p.getParameters()[73] == p.apvts.getParameter ("energie_partie"); // 72, puis "rythme_harmonique" (etape AD) au rang 72, "energie_partie" (etape AE) au rang 73
        for (int k = 0; rangs && k < 5; ++k)
            rangs = idDe (p, 67 + k) == nouveaux[k];
        auto* densite = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("melodie_densite"));
        const bool defauts = val (p, "melodie_forme") == 0 && p.apvts.getRawParameterValue ("melodie_passage")->load() == 0.0f
                             && p.apvts.getRawParameterValue ("melodie_silences")->load() == 0.0f && val (p, "melodie_liees") == 1
                             && val (p, "melodie_glide") == 0 && densite != nullptr && densite->choices.size() == 4
                             && densite->choices[0] == "Rondes" && densite->choices[3] == "Croches" && val (p, "melodie_densite") == densiteMelodieNeuve
                             && p.reglagesParametres().melodieLiees && densiteDuReglage (val (p, "melodie_densite")) == compost::DensiteMelodie::rondes;
        bool range = true, suivi = true;
        for (const char* id : nouveaux)
        {
            bool r = false, f = false;
            for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
                r = r || juce::String (PluginProcessor::idsEmplacement[k]) == id;
            for (int k = 0; k < Partage::nbReglagesRoles; ++k)
                f = f || juce::String (PluginProcessor::idsRoles[k]) == id;
            range = range && r;
            suivi = suivi && f;
        }
        verifier (rangs && defauts && range && suivi,
                  "etape ZM : cinq reglages de la melodie apres tous les autres (72), defauts (rondes, egale, 0 %, liees, sans glide), ranges et suivis",
                  juce::String (p.getParameters().size()));
    }

    // Table : chaque densite et chaque forme tiennent, sur 4/4 et 3/4, une ou deux mesures par accord ; les reglages de la
    // table sont ceux du moteur (meme melodie qu'une composition directe).
    {
        Reglages r;
        std::string err;
        bool tous = true;
        juce::String rate;
        int essais = 0;
        for (int d = 0; d < nbDensitesMelodie; ++d)
            for (int f = 0; f < nbFormesPhrase; ++f)
                for (const double mesure : { 4.0, 3.0 })
                {
                    auto x = r;
                    x.melodieDensite = d;
                    x.melodieForme = f;
                    x.melodiePassage = (essais % 3) * 50;
                    x.melodieSilences = (essais % 2) * 60;
                    x.melodieLiees = essais % 2 == 0;
                    x.mesuresParAccord = essais % 4 == 0 ? 2 : 1;
                    x.mesureNoires = mesure;
                    x.graine = essais++;
                    Table y;
                    bool bon = composerTable (base, x, y, err) && y.nbMelodie > 0 && y.alerte[0] == 0;
                    for (int i = 0; bon && i < y.nbMelodie; ++i)
                        bon = y.melodie[i].fin > y.melodie[i].debut && y.melodie[i].fin <= y.cases + 1.0e-5f
                              && (i == 0 || y.melodie[i].debut >= y.melodie[i - 1].debut);
                    if (! bon && rate.isEmpty())
                        rate << d << " " << f << " " << mesure << " " << err;
                    tous = tous && bon;
                }
        verifier (tous, "etape ZM : toutes densites et formes, avec passage, silences, liees : une melodie qui tient dans la table", rate);

        // Rondes : moins de notes que Croches ; liees : moins de notes que rejouees, sans deux memes notes qui se touchent ;
        // glide : des chevauchements entre notes differentes.
        auto rondes = r, croches = r, rejouees = r, liees = r, glide = r;
        rondes.melodieDensite = 0;
        rondes.melodieOrnements = 0;
        croches.melodieDensite = 3;
        rejouees.melodieDensite = 3;
        liees.melodieDensite = 3;
        liees.melodieLiees = true;
        rejouees.rythmeHarmonique = liees.rythmeHarmonique = 1; // etape AD : sans accord repris (une note reprise sur un temps faible vers le squelette n'est pas liee)
        glide.melodieDensite = 2;
        glide.melodieLiees = true;
        glide.melodieGlide = true;
        Table tr, tc, tj, tl, tg;
        bool ok = composerTable (base, rondes, tr, err) && composerTable (base, croches, tc, err) && composerTable (base, rejouees, tj, err)
                  && composerTable (base, liees, tl, err) && composerTable (base, glide, tg, err);
        verifier (ok && tr.nbMelodie > 0 && tr.nbMelodie < tc.nbMelodie / 2, "etape ZM : rondes, bien moins de notes que les croches",
                  juce::String (tr.nbMelodie) + " / " + juce::String (tc.nbMelodie));
        // Deux memes notes qui se touchent : moins avec "liees" qu'avec "rejouees" (la regle melodie-liees garde la
        // respiration en fin de phrase et ne lie pas un temps faible a une note du squelette : il peut en rester).
        const auto touchent = [] (const Table& t) {
            int n = 0;
            for (int i = 0; i + 1 < t.nbMelodie; ++i)
                n += t.melodie[i].hauteur == t.melodie[i + 1].hauteur && std::abs (t.melodie[i].fin - t.melodie[i + 1].debut) < 1.0e-5f ? 1 : 0;
            return n;
        };
        const int tL = touchent (tl), tJ = touchent (tj);
        verifier (ok && (tL < tJ || tJ == 0) && tL <= 1 && tl.nbMelodie < tj.nbMelodie, "etape ZM : notes liees dans la table",
                  juce::String (tL) + " / " + juce::String (tJ) + " qui se touchent, " + juce::String (tl.nbMelodie) + " / " + juce::String (tj.nbMelodie));
        int chevauche = 0;
        bool courts = true;
        for (int i = 0; i + 1 < tg.nbMelodie; ++i)
            if (tg.melodie[i].fin > tg.melodie[i + 1].debut + 1.0e-6f)
            {
                ++chevauche;
                courts = courts && tg.melodie[i].hauteur != tg.melodie[i + 1].hauteur;
            }
        verifier (ok && chevauche > 0 && courts, "etape ZM : glide, des notes differentes qui se chevauchent dans la table");
    }

    // Etat : les reglages se gardent ; un etat 8 (0.1.17) se relit avec sa densite au meme nom (Croches reste Croches) et
    // les nouveaux reglages a leur defaut.
    {
        PluginProcessor p;
        const auto poser = [&p] (const char* id, float v) { p.apvts.getParameter (id)->setValueNotifyingHost (p.apvts.getParameter (id)->convertTo0to1 (v)); };
        poser ("melodie_forme", 5.0f);
        poser ("melodie_passage", 0.4f);
        poser ("melodie_silences", 0.3f);
        poser ("melodie_liees", 0.0f);
        poser ("melodie_glide", 1.0f);
        poser ("melodie_densite", 2.0f);
        p.synchroniserEmplacement();
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto rq = q.reglagesParametres();
        const bool garde = rq.melodieForme == 5 && rq.melodiePassage == 40 && rq.melodieSilences == 30 && ! rq.melodieLiees && rq.melodieGlide
                           && rq.melodieDensite == 2;
        // Le meme etat, ecrit comme la 0.1.17 : version 8, sans les cinq reglages, densite "Croches" valant 2.
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        xml->setAttribute ("version_etat", 8);
        for (const char* id : nouveaux)
            if (auto* e = xml->getChildByAttribute ("id", id))
                xml->removeChildElement (e, true);
        if (auto* e = xml->getChildByAttribute ("id", "melodie_densite"))
            e->setAttribute ("value", 2.0);
        if (auto* tous = xml->getChildByName ("EMPLACEMENTS"))
            for (auto* e : tous->getChildIterator())
            {
                for (const char* id : nouveaux)
                    e->removeAttribute (id);
                if (e->hasAttribute ("melodie_densite"))
                    e->setAttribute ("melodie_densite", 2.0);
            }
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
        PluginProcessor v;
        v.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        v.synchroniserEmplacement();
        const auto rv = v.reglagesParametres();
        verifier (garde && rv.melodieDensite == 3 && rv.melodieForme == 0 && rv.melodiePassage == 0 && rv.melodieSilences == 0 && rv.melodieLiees
                      && ! rv.melodieGlide,
                  "etape ZM : etat garde ; un etat 0.1.17 relu : Croches reste Croches, les nouveaux reglages a leur defaut",
                  juce::String (rv.melodieDensite) + " " + juce::String (rv.melodieForme));
    }

    // Pupitre : la forme va du chef au pupitre Melodie et revient.
    {
        auto chef = std::make_unique<Banc>();
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (partieMelodie));
        chef->bloc();
        chef->regler ("melodie_forme", 2.0f);
        chef->plugin->synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
        const bool recu = val (*pupitre.plugin, "melodie_forme") == 2;
        pupitre.regler ("melodie_glide", 1.0f);
        pupitre.plugin->synchroniserRoles();
        chef->plugin->synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
        verifier (recu && val (*chef->plugin, "melodie_glide") == 1, "etape ZM : la forme va du chef au pupitre, le glide revient au chef");
    }

    // Interface : l'etendue en notes, du bas vers le haut ; les reglages de la melodie visibles quand la portee Melodie est
    // choisie ; le curseur de densite va des rondes aux croches.
    {
        auto banc = std::make_unique<Banc>();
        auto& p = *banc->plugin;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        juce::String detail;
        if (editeur != nullptr)
        {
            auto& etendue = editeur->menuEtendue();
            detail << etendue.getItemText (0) << " | " << etendue.getText() << " | ";
            ok = etendue.getNumItems() == ambitusMelodieMax - ambitusMelodieMin + 1 && etendue.getItemText (0) == juce::String::fromUTF8 ("Septième majeure")
                 && etendue.getItemText (1) == "Octave" // etape AC : en intervalle
                 && etendue.getText() == etendue.getItemText (val (p, "melodie_ambitus") - ambitusMelodieMin);
            p.choisirRole (partieMelodie);
            editeur->adapter();
            editeur->resized();
            bool visibles = editeur->montre (editeur->menuFormePhrase());
            for (int k = 0; k < 4; ++k)
                visibles = visibles && editeur->montre (editeur->reglageMelodie (k)) && ! editeur->reglageMelodie (k).getBounds().isEmpty()
                           && editeur->reglageMelodie (k).getRight() <= PluginEditor::largeurBase;
            auto& g = editeur->glisseDuRole (partieMelodie);
            g.setValue (3.0, juce::sendNotificationSync);
            detail << static_cast<int> (ok) << static_cast<int> (visibles) << " " << val (p, "melodie_densite") << " " << editeur->menuDuRole (partieMelodie).getText();
            for (int k = 0; k < 4; ++k)
                detail << " [" << editeur->reglageMelodie (k).getBounds().toString() << "]";
            ok = ok && visibles && val (p, "melodie_densite") == 3 && editeur->menuDuRole (partieMelodie).getText() == "Croches";
            g.setValue (0.0, juce::sendNotificationSync);
            editeur->menuFormePhrase().setSelectedId (5 + 1, juce::sendNotificationSync); // Sentence
            ok = ok && val (p, "melodie_forme") == 5 && editeur->menuDuRole (partieMelodie).getText() == "Rondes";
            p.apvts.getParameter ("melodie_passage")->setValueNotifyingHost (0.5f);
            editeur->adapter();
            editeur->repaint();
            ecrire (*ed, "compost-zm-melodie.png", 2.0f);
            editeur->choisirEchelle (1.5f);
            ecrire (*ed, "compost-zm-melodie-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
            // Pupitre Melodie : la colonne de son motif a gauche, ses huit reglages tiennent encore (relecture).
            p.apvts.getParameter ("mode")->setValueNotifyingHost (1.0f);
            editeur->adapter();
            editeur->resized();
            bool pupitre = true;
            for (int k = 0; k < 4; ++k)
                pupitre = pupitre && editeur->montre (editeur->reglageMelodie (k)) && editeur->reglageMelodie (k).getWidth() >= 70
                          && editeur->reglageMelodie (k).getRight() <= PluginEditor::largeurBase;
            detail << " pupitre " << static_cast<int> (pupitre) << " [" << editeur->reglageMelodie (3).getBounds().toString() << "]";
            ok = ok && pupitre;
            editeur->repaint();
            ecrire (*ed, "compost-zm-pupitre.png", 2.0f);
            p.apvts.getParameter ("mode")->setValueNotifyingHost (0.0f);
        }
        verifier (ok, "etape ZM : interface : etendue en notes (Mi3 a Re#4), reglages de la melodie visibles, densite des rondes aux croches", detail);
        p.editorBeingDeleted (ed.get());
        ed.reset();
    }

    // Rendu d'ecoute (COMPOST_CAPTURE), un fichier par reglage : un chef aux accords et un pupitre Melodie, 100 BPM,
    // 8 mesures, la meme graine. Le glide ne s'entend pas dans l'Ecoute (elle n'a pas de portamento) : le fichier
    // MIDI de la table le montre ; son rendu est garde pour comparer.
    if (capture.isNotEmpty())
    {
        struct Rendu
        {
            const char* nom;
            std::vector<std::pair<const char*, float>> reglages;
        };
        const std::vector<Rendu> rendus {
            { "zm-rondes", { { "melodie_densite", 0.0f } } },
            { "zm-croches-rejouees", { { "melodie_densite", 3.0f }, { "melodie_liees", 0.0f } } },
            { "zm-croches-liees", { { "melodie_densite", 3.0f }, { "melodie_liees", 1.0f } } },
            { "zm-forme-aaba", { { "melodie_densite", 1.0f }, { "melodie_forme", 2.0f } } },
            { "zm-forme-sentence", { { "melodie_densite", 1.0f }, { "melodie_forme", 5.0f } } },
            { "zm-forme-melangee", { { "melodie_densite", 2.0f }, { "melodie_forme", 6.0f } } },
            { "zm-passage", { { "melodie_densite", 1.0f }, { "melodie_passage", 1.0f } } },
            { "zm-silences", { { "melodie_densite", 2.0f }, { "melodie_silences", 0.7f } } },
        };
        for (const auto& rd : rendus)
        {
            const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
            auto chef = std::make_unique<Banc>();
            Banc melodie;
            Banc* tous[] = { chef.get(), &melodie };
            for (auto* x : tous)
            {
                x->tete.bpm = 100.0;
                x->regler ("temoin", 45.0f);
            }
            melodie.regler ("mode", 1.0f);
            melodie.regler ("partie", static_cast<float> (partieMelodie));
            for (const auto& [id, v] : rd.reglages)
                chef->regler (id, v);
            chef->tete.lecture = false;
            chef->bloc();
            chef->total = 0;
            chef->tete.lecture = true;
            chef->plugin->chef().attendre (20000);
            attendreDiffusion (n0);
            for (int i = 0; i < 3; ++i)
                for (auto* x : tous)
                    x->plugin->synchroniserRoles();
            const int blocs = static_cast<int> (8.0 * 2.4 * 48000.0 / 512.0);
            juce::AudioBuffer<float> rendu (2, (blocs + 100) * 512);
            rendu.clear();
            int ecrit = 0;
            const auto jouer = [&] (int nb)
            {
                for (int i = 0; i < nb; ++i)
                {
                    for (auto* x : tous)
                    {
                        juce::AudioBuffer<float> audio (2, 512);
                        juce::MidiBuffer m;
                        x->tete.ppq = static_cast<double> (x->position) / 48000.0 * x->tete.bpm / 60.0;
                        x->plugin->processBlock (audio, m);
                        if (x->tete.lecture)
                            x->position += 512;
                        for (int c = 0; c < 2; ++c)
                            rendu.addFrom (c, ecrit, audio, c, 0, 512);
                    }
                    ecrit += 512;
                }
            };
            jouer (blocs);
            for (auto* x : tous)
                x->tete.lecture = false;
            jouer (90);
            juce::File f = juce::File (capture).getChildFile (juce::String (rd.nom) + ".wav");
            f.deleteFile();
            if (auto flux = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
                if (auto ecrivain = juce::WavAudioFormat().createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (48000.0).withNumChannels (2).withBitsPerSample (16)))
                    ecrivain->writeFromAudioSampleBuffer (rendu, 0, ecrit);
            chef.reset();
        }
    }
}

/** Etape AD de la chaine 6 : cadences et reprises d'accord (reglage "rythme_harmonique"). */
void etapeAD()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    // Le reglage : en fin de liste (rang 72), defaut Comme le style, range dans les emplacements, lu par reglagesDe.
    {
        PluginProcessor p;
        auto* q = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("rythme_harmonique"));
        const bool rang = p.getParameters().size() >= 73 && p.getParameters()[72] == p.apvts.getParameter ("rythme_harmonique");
        bool range = false;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            range = range || juce::String (PluginProcessor::idsEmplacement[k]) == "rythme_harmonique";
        q->setValueNotifyingHost (q->convertTo0to1 (2.0f));
        const bool lu = p.reglagesParametres().rythmeHarmonique == 2;
        verifier (q != nullptr && q->choices.size() == 3 && rang && range && lu,
                  "etape AD : reglage Rythme harmonique en fin de liste, defaut Comme le style, range dans les emplacements");
    }
    // La recette : rien (le style), "repetition": 0, ou les reprises qui accelerent ; le contexte change la liste.
    {
        Reglages a, b, c;
        b.rythmeHarmonique = 1;
        c.rythmeHarmonique = 2;
        const auto ta = recetteDe (base, a, err), tb = recetteDe (base, b, err), tc = recetteDe (base, c, err);
        verifier (ta.find ("repetition") == std::string::npos && tb.find ("\"repetition\": 0") != std::string::npos
                      && tc.find ("\"acceleration\": 1") != std::string::npos && ! memeListe (contexteDe (a), contexteDe (b)),
                  "etape AD : la recette porte le rythme harmonique, la liste se recalcule");
        // Pop rock (defaut) : des progressions de la liste reprennent un accord ; un accord par case : aucune.
        const auto la = catalogueDe (base, a, err), lb = catalogueDe (base, b, err);
        const auto reprises = [] (const compost::Catalogue& l) {
            int n = 0;
            for (const auto& x : l.progressions)
                for (size_t k = 1; k < x.cases.size(); ++k)
                    n += x.cases[k] == x.cases[k - 1] ? 1 : 0;
            return n;
        };
        verifier (la && lb && reprises (la) > 0 && reprises (lb) == 0, "etape AD : la liste du pop rock a des reprises, Un accord par case aucune",
                  juce::String (reprises (la)) + " / " + juce::String (reprises (lb)));
    }
}

void etapeAE()
{
    using namespace compost_plugin;
    const auto regler = [] (PluginProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    // Le reglage : en fin de liste (rang 73), 7 crans, defaut Auto, range dans les emplacements, lu par reglagesParametres
    // et reglagesDe ; la partie de l'emplacement vient de la forme.
    {
        PluginProcessor p;
        auto* q = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("energie_partie"));
        const bool rang = p.getParameters().size() >= 74 && p.getParameters()[73] == p.apvts.getParameter ("energie_partie");
        bool range = false;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            range = range || juce::String (PluginProcessor::idsEmplacement[k]) == "energie_partie";
        const bool defaut = p.reglagesParametres().energie == energieAuto && p.reglagesParametres().partie == 0;
        q->setValueNotifyingHost (q->convertTo0to1 (5.0f));
        const bool lu = p.reglagesParametres().energie == 5;
        // Forme couplet-refrain (numero 2) : emplacements Intro, Couplet, Refrain, Outro.
        regler (p, "forme", 2.0f);
        regler (p, "emplacement", 3.0f);
        const auto& connues = compost::partiesConnues();
        const int partie = p.reglagesParametres().partie;
        const bool refrain = partie >= 0 && partie < static_cast<int> (connues.size()) && connues[static_cast<size_t> (partie)].first == "refrain";
        verifier (q != nullptr && q->choices.size() == nbEnergies && rang && range && defaut && lu && refrain,
                  "etape AE : reglage Energie de cette partie en fin de liste, defaut Auto, range, partie de la forme lue",
                  juce::String (p.getParameters().size()) + " parametres, partie " + juce::String (partie));
    }
    // La recette : Auto -> tension et partie ; Sans ou etat d'avant le rang -> rien ; une energie donnee -> ecrite.
    {
        Reglages a, sans, haute, ancien;
        sans.energie = energieSans;
        haute.energie = 5;
        haute.partie = 4; // refrain
        ancien.styleAncien = true;
        const auto ta = recetteDe (base, a, err), ts = recetteDe (base, sans, err), th = recetteDe (base, haute, err),
                   tn = recetteDe (base, ancien, err);
        verifier (ta.find ("\"tension\": true") != std::string::npos && ta.find ("\"partie\": \"boucle\"") != std::string::npos
                      && ta.find ("\"energie\"") == std::string::npos && ts.find ("tension") == std::string::npos
                      && th.find ("\"partie\": \"refrain\"") != std::string::npos && th.find ("\"energie\": 0.7") != std::string::npos
                      && tn.find ("tension") == std::string::npos,
                  "etape AE : la recette porte la tension, la partie et l'energie donnee ; Sans et l'etat d'avant le rang, rien");
    }
    // La table : velocites des accords par case (nuance), qui varient avec Auto, rien avec Sans ; le refrain plus fort
    // que le couplet, l'intro sans notes fantomes.
    {
        const auto moyenne = [] (const Table& t) {
            double m = 0.0;
            for (int k = 0; k < t.cases; ++k)
                m += t.nuance[k];
            return t.cases > 0 ? m / t.cases : 0.0;
        };
        const auto forces = [] (const NoteLigne* l, int n) {
            double m = 0.0;
            for (int i = 0; i < n; ++i)
                m += l[i].force;
            return n > 0 ? m / n : 0.0;
        };
        Reglages a, sans, couplet, refrain;
        a.accords = sans.accords = couplet.accords = refrain.accords = 4;
        sans.energie = energieSans;
        couplet.partie = 2;
        refrain.partie = 4;
        Table ta, ts, tc, tr;
        const bool ok = composerTable (base, a, ta, err) && composerTable (base, sans, ts, err) && composerTable (base, couplet, tc, err)
                        && composerTable (base, refrain, tr, err);
        bool varie = false, vide = true;
        for (int k = 1; k < ta.cases; ++k)
            varie = varie || ta.nuance[k] != ta.nuance[0];
        for (int k = 0; k < ts.cases; ++k)
            vide = vide && ts.nuance[k] == 0;
        verifier (ok && varie && vide, "etape AE : Auto, velocites des accords par case qui varient ; Sans, aucune", juce::String (err));
        verifier (ok && moyenne (tr) > moyenne (tc) + 10.0 && forces (tr.basse, tr.nbBasse) >= forces (tc.basse, tc.nbBasse)
                      && forces (tr.melodie, tr.nbMelodie) > forces (tc.melodie, tc.nbMelodie),
                  "etape AE : refrain plus fort que le couplet (accords, basse, melodie)",
                  juce::String (moyenne (tr), 1) + " / " + juce::String (moyenne (tc), 1));
    }
    // Clip des accords : chaque case avec sa velocite (la lecture fait le meme calcul, PluginProcessor::frapper).
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        const auto fichier = p.ecrireClip (PluginProcessor::roleAccords);
        juce::MidiFile lu;
        juce::FileInputStream flux (fichier);
        std::set<int> velocites;
        if (flux.openedOk() && lu.readFrom (flux) && lu.getNumTracks() == 1)
            for (const auto* e : *lu.getTrack (0))
                if (e->message.isNoteOn())
                    velocites.insert (e->message.getVelocity());
        verifier (velocites.size() > 1, "etape AE : clip des accords, la velocite suit la courbe", juce::String (static_cast<int> (velocites.size())));
    }
    // Un etat d'avant l'etape AE (sans le reglage) : Sans, le calcul d'avant ; un etat d'apres garde sa valeur.
    {
        PluginProcessor a;
        regler (a, "energie_partie", 6.0f);
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        PluginProcessor b;
        b.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const bool garde = b.reglagesParametres().energie == 6;
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        for (auto* enfant : xml->getChildIterator())
            if (enfant->getStringAttribute ("id") == "energie_partie")
            {
                xml->removeChildElement (enfant, true);
                break;
            }
        juce::MemoryBlock ancien;
        juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
        PluginProcessor c;
        c.setStateInformation (ancien.getData(), static_cast<int> (ancien.getSize()));
        verifier (garde && c.reglagesParametres().energie == energieSans, "etape AE : etat d'avant, Sans ; etat d'apres, sa valeur");
    }
}

/** Etape AF de la chaine 6 : ornements d'accords (reglages "accords_ornement" et "accords_ornements"). */
void etapeAF()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    // Les reglages : en fin de liste (rangs 74 et 75), defauts Appoggiature et 0 %, ranges dans les emplacements, lus par
    // reglagesParametres et reglagesDe, suivis par les pupitres (reglages des Accords).
    {
        PluginProcessor p;
        auto* type = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("accords_ornement"));
        const bool rangs = p.getParameters().size() >= 76 && p.getParameters()[74] == p.apvts.getParameter ("accords_ornement")
                           && p.getParameters()[75] == p.apvts.getParameter ("accords_ornements");
        bool range = false;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            range = range || juce::String (PluginProcessor::idsEmplacement[k]) == "accords_ornements";
        int roles[PluginProcessor::reglagesParRoleMax] {};
        const int n = PluginProcessor::reglagesDuRole (partieAccords, roles);
        bool suivi = false;
        for (int i = 0; i < n; ++i)
            suivi = suivi || std::string (PluginProcessor::idsRoles[roles[i]]) == "accords_ornements";
        const bool defaut = p.reglagesParametres().ornements == 0 && p.reglagesParametres().ornementType == 0;
        type->setValueNotifyingHost (type->convertTo0to1 (2.0f));
        auto* q = p.apvts.getParameter ("accords_ornements");
        q->setValueNotifyingHost (q->convertTo0to1 (0.4f));
        const bool lu = p.reglagesParametres().ornementType == 2 && p.reglagesParametres().ornements == 40;
        verifier (type != nullptr && type->choices.size() == nbTypesOrnement && rangs && range && suivi && defaut && lu,
                  "etape AF : type d'ornement et quantite en fin de liste, defauts Appoggiature et 0 %, ranges, suivis, lus",
                  juce::String (p.getParameters().size()) + " parametres");
    }
    // La recette porte les ornements quand il y en a ; la table : rien a 0 %, une ligne et la voix du haut laissee a 100 %.
    {
        Reglages zero, plein, ajout;
        zero.accords = plein.accords = ajout.accords = 4;
        plein.ornements = ajout.ornements = 100;
        ajout.ornementType = 1;
        const auto tz = recetteDe (base, zero, err), tp = recetteDe (base, plein, err);
        verifier (tz.find ("ornements") == std::string::npos && tp.find ("\"ornements\": { \"type\": \"appoggiature\", \"quantite\": 1") != std::string::npos,
                  "etape AF : la recette porte les ornements (aucun a 0 %)");
        Table a, b, c;
        const bool ok = composerTable (base, zero, a, err) && composerTable (base, plein, b, err) && composerTable (base, ajout, c, err);
        bool aucun = a.nbOrnements == 0, masque = false, libre = true;
        for (int k = 0; k < casesMax; ++k)
        {
            aucun = aucun && a.sansVoix[k] == 0;
            masque = masque || b.sansVoix[k] == (1u << (voixTable - 1));
            libre = libre && c.sansVoix[k] == 0;
        }
        verifier (ok && aucun && masque && b.nbOrnements > 0 && c.nbOrnements > 0 && libre,
                  "etape AF : table sans ornement a 0 % ; appoggiatures : voix du haut a la ligne ; notes ajoutees : en plus",
                  juce::String (b.nbOrnements) + " / " + juce::String (c.nbOrnements) + " " + juce::String (err));
        // La meme graine, les memes ornements ; une autre, d'autres.
        Table b2, b3;
        auto autre = plein;
        autre.graine = plein.graine + 1;
        autre.ornements = 50;
        auto moitie = plein;
        moitie.ornements = 50;
        composerTable (base, plein, b2, err);
        composerTable (base, moitie, b3, err);
        verifier (b2.nbOrnements == b.nbOrnements && std::memcmp (b2.ornements, b.ornements, sizeof (b.ornements)) == 0,
                  "etape AF : memes reglages, memes ornements");
    }
    // La lecture joue le clip : chaque type, plaque et croches, ornements a 100 %, accords sur deux tours ; rien ne pend.
    {
        int justes = 0, total = 0;
        juce::String detail;
        int rangCroches = 0;
        while (rangCroches < nbMotifs && std::string (motifsDuPlugin[rangCroches]) != "motif-gallop")
            ++rangCroches;
        for (int type = 0; type < nbTypesOrnement; ++type)
            for (int motif : { 0, rangCroches })
            {
                ++total;
                Banc b;
                b.regler ("sortie", 1.0f);
                b.regler ("motif", static_cast<float> (motif));
                b.regler ("duree_accord", 1.0f); // 1 mesure
                b.regler ("accords", 4.0f);
                b.regler ("communes", 1.0f);
                b.regler ("communes_basse", 1.0f);
                b.regler ("rythme_harmonique", 1.0f);
                b.regler ("accords_ornement", static_cast<float> (type));
                b.regler ("accords_ornements", 1.0f);
                // Transport arrete d'abord : les blocs voient les reglages et la composition qu'ils demandent finit avant la
                // lecture (sous Windows, une composition demandee au premier bloc arrivait pendant la lecture et changeait
                // le clip joue : 65 notes au lieu de 75, par moments).
                b.tete.lecture = false;
                for (int i = 0; i < 4; ++i)
                    b.bloc();
                b.plugin->chef().attendre (20000);
                b.bloc();
                b.plugin->chef().attendre (20000);
                b.evenements.clear();
                b.total = 0;
                b.position = 0;
                b.tete.lecture = true;
                const auto t = b.plugin->chef().derniere();
                const double mesure = 4.0;
                const double cycle = t.cases * noiresParCase (t, mesure);
                const double sParNoire = 60.0 / b.tete.bpm;
                b.secondes (2.0 * cycle * sParNoire + 0.05);
                const auto fin = static_cast<juce::int64> (2.0 * cycle * sParNoire * b.frequence);
                std::vector<std::tuple<juce::int64, int, int, bool>> attendus, joues;
                for (int role : { 0, 1 })
                    for (const auto& n : notesDuRole (t, role == 0 ? 1u : 0b1110u, false, mesure, 2))
                    {
                        const auto ech = [&] (double noires) { return static_cast<juce::int64> (std::ceil (noires * sParNoire * b.frequence - 1.0e-6)); };
                        if (ech (n.debut) < fin - 2)
                            attendus.push_back ({ ech (n.debut), role + 1, n.hauteur, true });
                        if (ech (n.fin) < fin - 2)
                            attendus.push_back ({ ech (n.fin), role + 1, n.hauteur, false });
                    }
                for (const auto& e : b.evenements)
                    if (e.echantillon < fin - 2 && (e.canal == 1 || e.canal == 2))
                        joues.push_back ({ e.echantillon, e.canal, e.hauteur, e.on });
                const auto cle = [] (const auto& a, const auto& z)
                {
                    return std::make_tuple (std::get<1> (a), std::get<2> (a), std::get<0> (a), std::get<3> (a))
                           < std::make_tuple (std::get<1> (z), std::get<2> (z), std::get<0> (z), std::get<3> (z));
                };
                std::sort (attendus.begin(), attendus.end(), cle);
                std::sort (joues.begin(), joues.end(), cle);
                bool ok = attendus.size() == joues.size() && ! attendus.empty() && t.nbOrnements > 0;
                for (size_t i = 0; ok && i < attendus.size(); ++i)
                    ok = std::get<1> (attendus[i]) == std::get<1> (joues[i]) && std::get<2> (attendus[i]) == std::get<2> (joues[i])
                         && std::get<3> (attendus[i]) == std::get<3> (joues[i])
                         && std::abs (std::get<0> (attendus[i]) - std::get<0> (joues[i])) <= 1;
                b.tete.lecture = false;
                b.bloc();
                ok = ok && b.tenues() == 0;
                justes += ok ? 1 : 0;
                if (! ok)
                    detail << type << "/" << motif << " (" << static_cast<int> (attendus.size()) << " attendus, " << static_cast<int> (joues.size())
                           << " joues, " << t.nbOrnements << " ornements) ; ";
            }
        verifier (justes == total, "etape AF : la lecture joue le clip avec les ornements (4 types, plaque et gallop), rien ne pend", detail);
    }
    // Le clip des accords porte les ornements ; etat sauve et relu.
    {
        PluginProcessor a;
        const auto regler = [] (PluginProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        regler (a, "accords_ornement", 1.0f);
        regler (a, "accords_ornements", 0.7f);
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        PluginProcessor b;
        b.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        verifier (b.reglagesParametres().ornementType == 1 && b.reglagesParametres().ornements == 70, "etape AF : etat sauve et relu");
    }
}

// Etape AG (chaine 6, questions 6 b, 7 et 25 a du 05/12) : ternaire de toute la piste, swing, force des fantomes et
// ouverture du charley de la batterie, dix jeux de basse de plus.
void etapeAG()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    const auto rangDe = [] (const char* const* liste, int n, const char* id) {
        for (int k = 0; k < n; ++k)
            if (std::string (liste[k]) == id)
                return k;
        return -1;
    };
    // Les reglages : en fin de liste (rangs 76 a 79), defauts (droit, 0 %, 35 %, 0 %), ranges, lus ; les trois de la
    // batterie suivis par les pupitres ; "basse_jeu" a 27 valeurs, les 16 d'avant inchangees.
    {
        PluginProcessor p;
        const char* ids[] = { "ternaire", "batterie_swing", "batterie_fantomes", "batterie_ouverture" };
        bool rangs = p.getParameters().size() >= 80; // etape AH : + groove et accents (83)
        for (int k = 0; k < 4; ++k)
            rangs = rangs && p.getParameters()[76 + k] == p.apvts.getParameter (ids[k]);
        bool ranges = true;
        for (const char* id : ids)
            ranges = ranges && rangDe (PluginProcessor::idsEmplacement, PluginProcessor::nbReglagesEmplacement, id) >= 0;
        int roles[PluginProcessor::reglagesParRoleMax] {};
        const int n = PluginProcessor::reglagesDuRole (partieBatterie, roles);
        int suivis = 0;
        for (int i = 0; i < n; ++i)
            for (const char* id : { "batterie_swing", "batterie_fantomes", "batterie_ouverture" })
                suivis += std::string (PluginProcessor::idsRoles[roles[i]]) == id ? 1 : 0;
        const auto r0 = p.reglagesParametres();
        const bool defauts = ! r0.ternaire && r0.batterieSwing == 0 && r0.batterieFantomes == fantomesDefaut && r0.batterieOuverture == 0;
        auto* jeu = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("basse_jeu"));
        const bool jeux = jeu != nullptr && jeu->choices.size() == nbJeuxBasse && jeu->choices[15] == "Shuffle" && jeu->choices[25] == "Afrobeat"
                          && echelleDesJeuxBasse().size() == static_cast<size_t> (nbJeuxBasse);
        int dansMenu = 0;
        for (const auto& e : ordreDesJeuxBasse())
            dansMenu += e.rang >= 0 ? 1 : 0;
        const auto regler = [&p] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        regler ("ternaire", 1.0f);
        regler ("batterie_swing", 0.6f);
        regler ("batterie_fantomes", 0.1f);
        regler ("batterie_ouverture", 0.75f);
        const auto r1 = p.reglagesParametres();
        const bool lus = r1.ternaire && r1.batterieSwing == 60 && r1.batterieFantomes == 10 && r1.batterieOuverture == 75;
        verifier (rangs && ranges && suivis == 3 && defauts && jeux && dansMenu == nbJeuxBasse && lus,
                  "etape AG : ternaire, swing, fantomes, ouverture en fin de liste, defauts, ranges, suivis, lus ; 27 jeux de basse",
                  juce::String (p.getParameters().size()) + " parametres, " + juce::String (suivis) + " suivis, " + juce::String (dansMenu) + " au menu");
        // Etat sauve et relu.
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto r2 = q.reglagesParametres();
        verifier (r2.ternaire && r2.batterieSwing == 60 && r2.batterieFantomes == 10 && r2.batterieOuverture == 75, "etape AG : etat sauve et relu");
    }
    // La table : droit = rien ne bouge ; ternaire : plus aucune attaque au milieu d'un temps, des attaques au tiers.
    {
        const auto milieu = [] (const NoteLigne* l, int n, double nc, int& tiers) {
            int m = 0;
            tiers = 0;
            for (int i = 0; i < n; ++i)
            {
                const double d = l[i].debut * nc, f = d - std::floor (d + 1.0e-6);
                m += std::abs (f - 0.5) < 1.0e-3 ? 1 : 0;
                tiers += std::abs (f - 2.0 / 3.0) < 1.0e-3 ? 1 : 0;
            }
            return m;
        };
        Reglages droit;
        droit.accords = 4;
        droit.basseJeu = 6; // croches
        droit.motif = rangDe (motifsDuPlugin, nbMotifs, "motif-croches");
        droit.arpegeVitesse = 3; // 1/8
        droit.batteriePatron = rangDe (patronsDuPlugin, nbPatrons, "batterie-rock");
        auto tern = droit;
        tern.ternaire = true;
        Table a, b;
        const bool ok = droit.motif > 0 && composerTable (base, droit, a, err) && composerTable (base, tern, b, err);
        const double nc = noiresParCase (a, 4.0);
        int ta = 0, tb = 0, x = 0;
        const int ma = milieu (a.basse, a.nbBasse, nc, ta), mb = milieu (b.basse, b.nbBasse, nc, tb);
        const int aa = milieu (a.arpege, a.nbArpege, nc, x), ab = milieu (b.arpege, b.nbArpege, nc, x);
        const int ba = milieu (a.batterie, a.nbBatterie, nc, x), bb = milieu (b.batterie, b.nbBatterie, nc, x);
        bool triees = true;
        for (int i = 1; i < b.nbBatterie; ++i)
            triees = triees && b.batterie[i].debut >= b.batterie[i - 1].debut;
        int frappesMilieu = 0, frappesTiers = 0;
        for (int i = 0; i < b.nbFrappes; ++i)
        {
            const double d = b.frappes[i].debut * b.noiresMotif, f = d - std::floor (d + 1.0e-6);
            frappesMilieu += std::abs (f - 0.5) < 1.0e-3 ? 1 : 0;
            frappesTiers += std::abs (f - 2.0 / 3.0) < 1.0e-3 ? 1 : 0;
        }
        verifier (ok && ma > 0 && mb == 0 && tb == ma && aa > 0 && ab == 0 && ba > 0 && bb == 0 && triees && frappesMilieu == 0 && frappesTiers > 0
                      && a.nbBasse == b.nbBasse && a.nbBatterie == b.nbBatterie,
                  "etape AG : ternaire, les croches de la basse, de l'arpege, de la batterie et du motif au tiers de temps",
                  juce::String (ma) + "/" + juce::String (mb) + "/" + juce::String (tb) + " " + juce::String (aa) + "/" + juce::String (ab) + " "
                      + juce::String (ba) + "/" + juce::String (bb) + " " + juce::String (frappesTiers) + " " + juce::String (err));
        // Swing de la batterie seule ; la basse calee sur le kick le prend aussi.
        auto swing = droit;
        swing.batterieSwing = 50;
        auto suit = swing;
        suit.batterieBasseKick = basseKickSuit;
        auto suitDroit = droit;
        suitDroit.batterieBasseKick = basseKickSuit;
        Table c, d, e;
        composerTable (base, swing, c, err);
        composerTable (base, suit, d, err);
        composerTable (base, suitDroit, e, err);
        const bool basseIntacte = c.nbBasse == a.nbBasse && std::memcmp (c.basse, a.basse, sizeof (NoteLigne) * static_cast<size_t> (a.nbBasse)) == 0;
        const bool batterieBouge = std::memcmp (c.batterie, a.batterie, sizeof (NoteLigne) * static_cast<size_t> (a.nbBatterie)) != 0;
        bool basseSuit = d.nbBasse == e.nbBasse;
        for (int i = 0; basseSuit && i < d.nbBasse; ++i)
            basseSuit = std::abs (d.basse[i].debut * nc - compost::placerTernaire (e.basse[i].debut * nc, 0.5)) < 1.0e-4
                        || ! compost::surGrilleDoubles (e.basse[i].debut * nc);
        bool frappesIntactes = std::memcmp (c.frappes, a.frappes, sizeof (a.frappes)) == 0;
        verifier (basseIntacte && batterieBouge && basseSuit && frappesIntactes,
                  "etape AG : le swing ne touche que la batterie, et la basse qui suit le kick");
    }
    // Force des fantomes et ouverture du charley dans la table.
    {
        Reglages r;
        r.accords = 4;
        r.energie = energieSans; // sans courbe de tension : les forces du patron telles quelles
        r.batteriePatron = rangDe (patronsDuPlugin, nbPatrons, "batterie-funk");
        auto zero = r;
        zero.batterieFantomes = 0;
        auto ouvert = r;
        ouvert.batteriePatron = rangDe (patronsDuPlugin, nbPatrons, "batterie-rock");
        ouvert.batterieOuverture = 100;
        auto ferme = ouvert;
        ferme.batterieOuverture = 0;
        Table a, b, c, d;
        composerTable (base, r, a, err);
        composerTable (base, zero, b, err);
        composerTable (base, ouvert, c, err);
        composerTable (base, ferme, d, err);
        const auto compte = [] (const Table& t, int hauteur, int force) {
            int n = 0;
            for (int i = 0; i < t.nbBatterie; ++i)
                n += t.batterie[i].hauteur == hauteur || (hauteur < 0 && t.batterie[i].force == force) ? 1 : 0;
            return n;
        };
        const int fantomes = compte (a, -1, compost::forceFantome);
        verifier (fantomes > 0 && compte (b, -1, compost::forceFantome) == 0 && b.nbBatterie == a.nbBatterie - fantomes,
                  "etape AG : fantomes a 0 %, seuls les fantomes se taisent", juce::String (fantomes));
        verifier (compte (d, 46, 0) == 0 && compte (c, 46, 0) > 0 && c.nbBatterie == d.nbBatterie,
                  "etape AG : charley ouvert a 100 %, les contretemps du rock ouverts", juce::String (compte (c, 46, 0)));
    }
    // Chaque jeu de basse ajoute fait une ligne.
    {
        int bons = 0;
        for (int j = 16; j < nbJeuxBasse; ++j)
        {
            Reglages r;
            r.accords = 4;
            r.basseJeu = j;
            Table t;
            bons += composerTable (base, r, t, err) && t.nbBasse > 0 && t.alerte[0] == 0 ? 1 : 0;
        }
        verifier (bons == nbJeuxBasse - 16, "etape AG : les dix jeux de basse ajoutes font chacun une ligne", juce::String (bons));
    }
    // La lecture joue le clip en ternaire (accords en croches, basse en croches), rien ne pend.
    {
        Banc b;
        b.regler ("sortie", 1.0f);
        b.regler ("motif", static_cast<float> (rangDe (motifsDuPlugin, nbMotifs, "motif-croches")));
        b.regler ("duree_accord", 1.0f);
        b.regler ("accords", 4.0f);
        b.regler ("communes", 1.0f);
        b.regler ("communes_basse", 1.0f);
        b.regler ("rythme_harmonique", 1.0f);
        b.regler ("basse_jeu", 6.0f);
        b.regler ("ternaire", 1.0f);
        b.plugin->chef().attendre (20000);
        const auto t = b.plugin->chef().derniere();
        const double mesure = 4.0;
        const double cycle = t.cases * noiresParCase (t, mesure);
        const double sParNoire = 60.0 / b.tete.bpm;
        b.secondes (2.0 * cycle * sParNoire + 0.05);
        const auto fin = static_cast<juce::int64> (2.0 * cycle * sParNoire * b.frequence);
        std::vector<std::tuple<int, int, juce::int64>> attendus, joues;
        const auto ech = [&] (double noires) { return static_cast<juce::int64> (std::ceil (noires * sParNoire * b.frequence - 1.0e-6)); };
        for (const auto& n : notesDuRole (t, 0b1110u, false, mesure, 2))
            if (ech (n.debut) < fin - 2)
                attendus.push_back ({ 2, n.hauteur, ech (n.debut) });
        for (const auto& n : notesDeLigne (t, partieBasse, mesure, 2))
            if (ech (n.debut) < fin - 2)
                attendus.push_back ({ 1, n.hauteur, ech (n.debut) });
        for (const auto& e : b.evenements)
            if (e.on && e.echantillon < fin - 2 && (e.canal == 1 || e.canal == 2))
                joues.push_back ({ e.canal, e.hauteur, e.echantillon });
        std::sort (attendus.begin(), attendus.end());
        std::sort (joues.begin(), joues.end());
        bool ok = attendus.size() == joues.size() && ! attendus.empty();
        int auTiers = 0;
        for (size_t i = 0; ok && i < attendus.size(); ++i)
        {
            ok = std::get<0> (attendus[i]) == std::get<0> (joues[i]) && std::get<1> (attendus[i]) == std::get<1> (joues[i])
                 && std::abs (std::get<2> (attendus[i]) - std::get<2> (joues[i])) <= 1;
            const double noires = static_cast<double> (std::get<2> (joues[i])) / (sParNoire * b.frequence);
            auTiers += std::abs (noires - std::floor (noires + 1.0e-6) - 2.0 / 3.0) < 0.01 ? 1 : 0;
        }
        b.tete.lecture = false;
        b.bloc();
        verifier (ok && auTiers > 0 && b.tenues() == 0, "etape AG : la lecture joue le clip en ternaire, rien ne pend",
                  juce::String (static_cast<int> (attendus.size())) + " attendus, " + juce::String (static_cast<int> (joues.size())) + " joues, "
                      + juce::String (auTiers) + " au tiers");
    }
}

void etapeAH()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    const auto rangDe = [] (const char* const* liste, int n, const char* id) {
        for (int k = 0; k < n; ++k)
            if (std::string (liste[k]) == id)
                return k;
        return -1;
    };
    // Les reglages : en fin de liste (rangs 80 a 82), defauts (aucun, motif, libre), ranges, lus ; les deux accents suivis
    // par les pupitres (Accords et Melodie).
    {
        PluginProcessor p;
        const char* ids[] = { "groove", "accords_accents", "melodie_accents" };
        bool rangs = p.getParameters().size() >= 83; // etape AI : + tonalite et passage (85)
        for (int k = 0; k < 3; ++k)
            rangs = rangs && p.getParameters()[80 + k] == p.apvts.getParameter (ids[k]);
        bool ranges = true;
        for (const char* id : ids)
            ranges = ranges && rangDe (PluginProcessor::idsEmplacement, PluginProcessor::nbReglagesEmplacement, id) >= 0;
        const auto suivi = [] (int partie, const char* id) {
            int roles[PluginProcessor::reglagesParRoleMax] {};
            const int n = PluginProcessor::reglagesDuRole (partie, roles);
            for (int i = 0; i < n; ++i)
                if (std::string (PluginProcessor::idsRoles[roles[i]]) == id)
                    return true;
            return false;
        };
        const auto r0 = p.reglagesParametres();
        const bool defauts = r0.groove == 0 && ! r0.accordsAccents && r0.melodieAccents == 0;
        const auto regler = [&p] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        regler ("groove", 2.0f);
        regler ("accords_accents", 1.0f);
        regler ("melodie_accents", 2.0f);
        const auto r1 = p.reglagesParametres();
        const bool lus = r1.groove == 2 && r1.accordsAccents && r1.melodieAccents == 2;
        verifier (rangs && ranges && suivi (partieAccords, "accords_accents") && suivi (partieMelodie, "melodie_accents") && defauts && lus,
                  "etape AH : groove et accents en fin de liste, defauts, ranges, suivis, lus", juce::String (p.getParameters().size()) + " parametres");
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto r2 = q.reglagesParametres();
        verifier (r2.groove == 2 && r2.accordsAccents && r2.melodieAccents == 2, "etape AH : etat sauve et relu");
    }
    Reglages ref;
    ref.accords = 4;
    ref.basseJeu = 6; // croches
    ref.motif = rangDe (motifsDuPlugin, nbMotifs, "motif-croches");
    ref.arpegeVitesse = 6; // 1/16
    ref.batteriePatron = rangDe (patronsDuPlugin, nbPatrons, "batterie-rock");
    Table a;
    const bool okRef = ref.motif > 0 && composerTable (base, ref, a, err);
    const double nc = noiresParCase (a, 4.0);
    // Groove : Aucun = la table d'avant ; MPC 66 % : les doubles croches paires au tiers de croche, rien d'autre ne bouge,
    // les lignes restent triees.
    {
        auto aucun = ref;
        aucun.groove = 0;
        auto mpc = ref;
        mpc.groove = 4; // MPC 66 %
        Table b, c;
        composerTable (base, aucun, b, err);
        composerTable (base, mpc, c, err);
        const bool identique = std::memcmp (a.arpege, b.arpege, sizeof (NoteLigne) * static_cast<size_t> (a.nbArpege)) == 0 && a.nbArpege == b.nbArpege;
        int auTiers = 0, auQuart = 0;
        bool triee = true;
        for (int i = 0; i < c.nbArpege; ++i)
        {
            const double d = c.arpege[i].debut * nc, f = d * 2.0 - std::floor (d * 2.0 + 1.0e-6); // en part de croche
            auTiers += std::abs (f - 2.0 / 3.0) < 1.0e-3 ? 1 : 0;
            auQuart += std::abs (f - 0.5) < 1.0e-3 ? 1 : 0;
            triee = triee && (i == 0 || c.arpege[i].debut >= c.arpege[i - 1].debut);
        }
        verifier (okRef && identique && auTiers > 0 && auQuart == 0 && triee && c.nbArpege == a.nbArpege,
                  "etape AH : groove MPC 66 %, les doubles croches de l'arpege au tiers de croche", juce::String (auTiers) + " " + juce::String (err));
        auto accents = ref;
        accents.groove = 8;
        Table e;
        composerTable (base, accents, e, err);
        int plusFort = 0, plusDoux = 0;
        for (int i = 0; i < std::min (e.nbArpege, a.nbArpege); ++i)
        {
            plusFort += e.arpege[i].force > a.arpege[i].force ? 1 : 0;
            plusDoux += e.arpege[i].force < a.arpege[i].force ? 1 : 0;
        }
        verifier (plusFort > 0 && plusDoux > 0, "etape AH : groove Accents, des forces plus fortes et plus douces");
    }
    // Accords sur les accents de la batterie : une frappe par accent de la premiere mesure du patron.
    {
        auto acc = ref;
        acc.accordsAccents = true;
        Table b;
        const bool ok = composerTable (base, acc, b, err);
        std::vector<double> accents;
        for (int i = 0; i < b.nbBatterie; ++i)
        {
            const double d = b.batterie[i].debut * nc;
            const int h = b.batterie[i].hauteur;
            if (d < 4.0 - 1.0e-6 && (h == 36 || h == 38 || h == 39 || h == 40 || h == 37) && b.batterie[i].force > compost::forceFantome
                && std::none_of (accents.begin(), accents.end(), [d] (double x) { return std::abs (x - d) < 1.0e-4; }))
                accents.push_back (d);
        }
        bool surAccents = b.nbFrappes == static_cast<int> (accents.size()) && b.noiresMotif == 4.0;
        for (int i = 0; surAccents && i < b.nbFrappes; ++i)
            surAccents = std::any_of (accents.begin(), accents.end(), [&] (double x) { return std::abs (x - b.frappes[i].debut * 4.0) < 1.0e-4; });
        verifier (ok && surAccents && ! accents.empty(), "etape AH : accords sur les accents de la batterie",
                  juce::String (b.nbFrappes) + " frappes, " + juce::String (static_cast<int> (accents.size())) + " accents");
    }
    // Melodie sur la batterie (rock, backbeat) : moins d'attaques sur la caisse claire, autant de notes.
    {
        const auto surCaisse = [nc] (const Table& t) {
            int n = 0;
            for (int i = 0; i < t.nbMelodie; ++i)
                for (int j = 0; j < t.nbBatterie; ++j)
                    if ((t.batterie[j].hauteur == 38 || t.batterie[j].hauteur == 40) && t.batterie[j].force > compost::forceFantome
                        && std::abs (t.batterie[j].debut - t.melodie[i].debut) * nc < 1.0e-3)
                    {
                        ++n;
                        break;
                    }
            return n;
        };
        auto mel = ref;
        mel.melodieAccents = 1;
        auto melAcc = ref;
        melAcc.melodieAccents = 2;
        Table b, c;
        const bool ok = composerTable (base, mel, b, err) && composerTable (base, melAcc, c, err);
        verifier (ok && b.nbMelodie == a.nbMelodie && surCaisse (b) < surCaisse (a) && c.nbMelodie == a.nbMelodie,
                  "etape AH : la melodie sur la batterie evite la caisse claire en backbeat",
                  juce::String (surCaisse (a)) + " -> " + juce::String (surCaisse (b)) + " " + juce::String (err));
    }
}

// Etape AI (regles modulation-*) : tonalite et passage de la partie.
void etapeAI()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    const auto rangDe = [] (const char* const* liste, int n, const char* id) {
        for (int k = 0; k < n; ++k)
            if (std::string (liste[k]) == id)
                return k;
        return -1;
    };
    // Les reglages : en fin de liste (rangs 83 et 84), defauts (Reglee, Pivot), ranges, lus, sauves et relus ; un ton
    // voisin donne la tonique et le mode de la partie depuis le ton principal.
    {
        PluginProcessor p;
        bool rangs = p.getParameters().size() >= 85 && p.getParameters()[83] == p.apvts.getParameter ("tonalite_partie")
                     && p.getParameters()[84] == p.apvts.getParameter ("passage_partie");
        const bool ranges = rangDe (PluginProcessor::idsEmplacement, PluginProcessor::nbReglagesEmplacement, "tonalite_partie") >= 0
                            && rangDe (PluginProcessor::idsEmplacement, PluginProcessor::nbReglagesEmplacement, "passage_partie") >= 0;
        const auto regler = [&p] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        regler ("tonique", 0.0f);
        regler ("gamme", 0.0f); // ionien
        // La premiere partie de la forme donne le ton principal : sa tonalite reste Reglee.
        regler ("tonalite_partie", 2.0f);
        const bool principale = p.reglagesParametres().tonalite == tonaliteReglee && p.reglagesParametres().tonique == 0;
        regler ("tonalite_partie", 0.0f);
        regler ("emplacement", 2.0f); // Partie 2
        const auto r0 = p.reglagesParametres();
        const bool defauts = r0.tonalite == tonaliteReglee && r0.passage == 0 && r0.tonique == 0 && r0.gamme == 0;
        regler ("tonalite_partie", 2.0f); // dominante
        regler ("passage_partie", 1.0f);  // dominante secondaire
        const auto r1 = p.reglagesParametres();
        const bool lus = r1.tonalite == 2 && r1.passage == 1 && r1.tonique == 7 && r1.gamme == 0 && partieModule (r1);
        regler ("tonalite_partie", 4.0f); // relatif : la mineur (eolien)
        const auto r2 = p.reglagesParametres();
        const bool relatif = r2.tonique == 9 && r2.gamme == rangDe (modesDuPlugin, nbModes, "eolien");
        verifier (rangs && ranges && principale && defauts && lus && relatif,
                  "etape AI : tonalite et passage en fin de liste, defauts, ranges, ton voisin applique (pas sur la premiere partie)",
                  juce::String (p.getParameters().size()) + " parametres, " + juce::String (r1.tonique) + " " + juce::String (r2.tonique) + " " + juce::String (r2.gamme));
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto r3 = q.reglagesParametres();
        verifier (r3.tonalite == 4 && r3.passage == 1 && r3.tonique == 9, "etape AI : etat sauve et relu");
    }
    // La table : Reglee = la table d'avant ; Dominante (pivot) depuis do majeur : la partie en sol, IV (do), V/I, I, V/IV
    // (sol, dominante de do) ; Directe : rien d'impose ; la recette porte "modulation".
    Reglages ref;
    ref.tonique = 0;
    ref.gamme = 0;
    ref.accords = 4;
    ref.toniquePrincipale = 0;
    ref.gammePrincipale = 0;
    Table a, b;
    const bool okA = composerTable (base, ref, a, err);
    auto reglee = ref;
    reglee.tonalite = tonaliteReglee;
    appliquerTonalite (reglee);
    composerTable (base, reglee, b, err);
    verifier (okA && std::memcmp (a.chiffrages, b.chiffrages, sizeof (a.chiffrages)) == 0 && std::memcmp (a.hauteurs, b.hauteurs, sizeof (a.hauteurs)) == 0
                  && recetteDe (base, ref, err).find ("modulation") == std::string::npos,
              "etape AI : Reglee, la table d'avant");
    auto dom = ref;
    dom.tonalite = 2;
    appliquerTonalite (dom);
    Table c;
    const bool okC = composerTable (base, dom, c, err);
    const auto recette = recetteDe (base, dom, err);
    const auto classesBasse = [] (const Table& t, int i) { return t.hauteurs[i][0] % 12; };
    verifier (okC && dom.tonique == 7 && std::string (c.chiffrages[0]) == "IV" && std::string (c.chiffrages[1]) == "V/I"
                  && std::string (c.chiffrages[2]) == "I" && std::string (c.chiffrages[3]) == "V/IV" && classesBasse (c, 3) % 12 >= 0
                  && recette.find ("\"modulation\": { \"depuis\": { \"tonique\": \"do\", \"mode\": \"ionien\" }, \"passage\": \"pivot\" }") != std::string::npos,
              "etape AI : dominante par pivot, IV V/I I V/IV en sol, recette avec modulation",
              juce::String (c.chiffrages[0]) + " " + juce::String (c.chiffrages[1]) + " " + juce::String (c.chiffrages[2]) + " " + juce::String (c.chiffrages[3]) + " " + juce::String (err));
    // Toutes les notes de la derniere case : sol si re (dominante de do), sans fa# ; la premiere : do mi sol (commune).
    {
        bool fin = true, debut = true;
        for (int v = 0; v < voixTable; ++v)
        {
            const int x = c.hauteurs[3][v] % 12, y = c.hauteurs[0][v] % 12;
            fin = fin && (x == 7 || x == 11 || x == 2 || x == 5);
            debut = debut && (y == 0 || y == 4 || y == 7);
        }
        verifier (fin && debut, "etape AI : premiere case commune aux deux tons, derniere case dominante de do");
    }
    auto directe = dom;
    directe.passage = 2;
    Table d;
    composerTable (base, directe, d, err);
    bool aucunV = true;
    for (int i = 0; i < d.cases; ++i)
        aucunV = aucunV && std::string (d.chiffrages[i]).find ('/') == std::string::npos;
    verifier (aucunV && recetteDe (base, directe, err).find ("\"passage\": \"directe\"") != std::string::npos, "etape AI : directe, aucun passage");
    // Toutes les tonalites et tous les passages, sur les 7 modes diatoniques et quatre longueurs : la table se compose.
    int refus = 0, essais = 0;
    for (int g = 0; g < 7; ++g)
        for (int t = 0; t < nbTonalites; ++t)
            for (int pa = 0; pa < nbPassages; ++pa)
                for (const int n : { 2, 3, 4, 8 })
                {
                    Reglages r = ref;
                    r.gamme = r.gammePrincipale = g;
                    r.tonique = r.toniquePrincipale = 2;
                    r.accords = n;
                    r.tonalite = t;
                    r.passage = pa;
                    appliquerTonalite (r);
                    Table x;
                    ++essais;
                    refus += composerTable (base, r, x, err) ? 0 : 1;
                }
    verifier (refus == 0, "etape AI : 7 modes x 10 tonalites x 3 passages x 4 longueurs, tout se compose", juce::String (refus) + " refus sur " + juce::String (essais) + " " + juce::String (err));
}

/** Etape AJ (CHAINE-6.md ; regles critique-piece, critique-voyants) : les remarques du critique dans la table, les
    voyants de la partition, leur info-bulle (remarque, regle, niveau de savoir, source), le reglage Critique. */
void etapeAJ()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    std::string err;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    // Le reglage : en fin de liste (rang 85), Visible par defaut, non automatisable, propre a l'instance (pas dans les
    // emplacements), sauve et relu.
    {
        PluginProcessor p;
        auto* q = p.apvts.getParameter ("critique");
        bool hors = true;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            hors = hors && std::string (PluginProcessor::idsEmplacement[k]) != "critique";
        // Etape AK : 12 reglages de plus apres lui (les messages de controle).
        const bool ok = p.getParameters().size() >= 86 && p.getParameters()[85] == q && q != nullptr && q->getValue() == 0.0f
                        && ! q->isAutomatable() && hors;
        q->setValueNotifyingHost (1.0f);
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor r;
        r.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        verifier (ok && r.apvts.getRawParameterValue ("critique")->load() == 1.0f,
                  "etape AJ : reglage Critique en fin de liste, Visible, non automatisable, hors emplacements, sauve et relu",
                  juce::String (p.getParameters().size()));
    }
    // ajouterRemarque : licence, case hors table et regle vide ignorees ; une seule remarque d'une regle par case et par
    // role ; au plus remarquesMax, le reste compte ; texte coupe sans casser un caractere UTF-8.
    {
        Table t;
        t.cases = 8;
        ajouterRemarque (t, partieAccords, 1, 2, compost::Gravite::licence, "voix-paralleles", "x");
        ajouterRemarque (t, partieAccords, 8, 2, compost::Gravite::erreur, "voix-paralleles", "x");
        ajouterRemarque (t, partieAccords, 1, 2, compost::Gravite::erreur, "", "x");
        const bool ignorees = t.nbRemarques == 0;
        ajouterRemarque (t, partieAccords, 1, 2, compost::Gravite::erreur, "voix-paralleles", "quintes paralleles");
        ajouterRemarque (t, partieAccords, 1, 0, compost::Gravite::erreur, "voix-paralleles", "octaves paralleles");
        ajouterRemarque (t, partieMelodie, 1, 3, compost::Gravite::avertissement, "voix-paralleles", "y");
        const bool unique = t.nbRemarques == 2 && t.remarques[0].erreur && t.remarques[0].voix == 2 && t.remarques[1].role == partieMelodie
                            && ! t.remarques[1].erreur;
        std::string long_ (texteRemarqueMax - 2, 'a');
        long_ += "\xC3\xA9\xC3\xA9"; // "ee" accentues a cheval sur la fin
        ajouterRemarque (t, partieBasse, 2, -1, compost::Gravite::avertissement, "basse-x", long_);
        const std::string coupe (t.remarques[2].texte);
        const bool utf8Ok = coupe.size() == texteRemarqueMax - 2 && juce::CharPointer_UTF8::isValidString (coupe.c_str(), static_cast<int> (coupe.size()));
        for (int k = 0; k < 8; ++k)
            for (int i = 0; i < 8; ++i)
                ajouterRemarque (t, partieMelodie, k, -1, compost::Gravite::avertissement, "critique-" + std::to_string (i), "z");
        verifier (ignorees && unique && utf8Ok && t.nbRemarques == remarquesMax && t.remarquesEnTrop == 3 + 64 - remarquesMax,
                  "etape AJ : remarques rangees (licence et hors table ignorees, une par regle et par case, plafond, UTF-8 entier)",
                  juce::String (t.nbRemarques) + " " + juce::String (t.remarquesEnTrop) + " " + juce::String (coupe.size()));
    }
    // La table du chef : sur 7 modes x 6 graines avec basse et melodie, chaque remarque nomme une regle de la base, un role
    // qui a une portee (Accords, Basse, Melodie) et une case de la table ; il y en a ; meme reglage, memes remarques.
    {
        Reglages r;
        r.accords = 4;
        r.basseJeu = 3;
        int total = 0, fausses = 0, refus = 0;
        bool memes = true;
        for (int g = 0; g < 7; ++g)
            for (int graine = 1; graine <= 6; ++graine)
            {
                r.gamme = g;
                r.graine = graine;
                Table t, u;
                if (! composerTable (base, r, t, err))
                {
                    ++refus;
                    continue;
                }
                composerTable (base, r, u, err);
                memes = memes && u.nbRemarques == t.nbRemarques
                        && std::memcmp (u.remarques, t.remarques, sizeof (RemarqueTable) * static_cast<size_t> (t.nbRemarques)) == 0;
                total += t.nbRemarques;
                // Etape Y : deux mesures par accord, puis des durees de case differentes (decoupe) : une remarque Accords
                // tombe sur la premiere case d'un accord, toutes restent dans la table.
                for (int variante = 0; variante < 2; ++variante)
                {
                    Reglages rv = r;
                    if (variante == 0)
                        rv.mesuresParAccord = 2;
                    else
                    {
                        rv.parCase.duree[0] = 3; // 2 mesures
                        rv.parCase.duree[2] = 1; // 1/2 mesure
                    }
                    Table tv;
                    if (! composerTable (base, rv, tv, err))
                    {
                        ++refus;
                        continue;
                    }
                    total += tv.nbRemarques;
                    for (int i = 0; i < tv.nbRemarques; ++i)
                    {
                        const auto& x = tv.remarques[i];
                        fausses += x.kase >= 0 && x.kase < tv.cases && base.trouver (x.regle) != nullptr
                                           && (x.role != partieAccords || suiteDe (tv, x.kase) == 0)
                                       ? 0 : 1;
                    }
                }
                for (int i = 0; i < t.nbRemarques; ++i)
                {
                    const auto& x = t.remarques[i];
                    fausses += base.trouver (x.regle) != nullptr && x.kase >= 0 && x.kase < t.cases
                                       && (x.role == partieAccords || x.role == partieBasse || x.role == partieMelodie || x.role == partieContrechant) && x.texte[0] != 0
                                   ? 0 : 1;
                }
            }
        verifier (refus == 0 && fausses == 0 && total > 0 && memes, "etape AJ : remarques de la table (regle connue, role a portee, case valide, deterministes)",
                  juce::String (total) + " remarques, " + juce::String (fausses) + " fausses, " + juce::String (refus) + " refus " + juce::String (err));
    }
    // L'interface : les voyants dessines (un par portee et par case remarquee), l'info-bulle, Masquee : plus rien.
    {
        auto banc = std::make_unique<Banc>();
        auto& p = *banc->plugin;
        const auto valeurDe = [] (PluginProcessor& q, const char* id) { return q.apvts.getRawParameterValue (id)->load(); };
        juce::String detailGraine;
        p.chef().attendre (20000);
        // Une graine dont la table a des remarques (les voyants se voient sur la capture).
        banc->regler ("basse_jeu", 3.0f);
        p.chef().attendre (20000);
        for (int k = 0; k < 42 && p.chef().derniere().nbRemarques == 0; ++k)
        {
            banc->regler ("gamme", static_cast<float> (k % 7));
            banc->regler ("graine", static_cast<float> (1 + k / 7));
            p.chef().attendre (20000);
        }
        detailGraine = juce::String (valeurDe (p, "gamme")) + "/" + juce::String (valeurDe (p, "graine"));
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        juce::String detail;
        if (editeur != nullptr)
        {
            editeur->adapter();
            editeur->resized();
            auto& cy = editeur->cycleInterne();
            (void) ed->createComponentSnapshot (ed->getLocalBounds()); // un dessin
            const auto t = p.tableAffichee();
            const auto geo = cy.geometrie (t);
            std::set<int> attendus;
            int premier = -1;
            for (int i = 0; i < t.nbRemarques; ++i)
                if (geo.rangeeDe (t.remarques[i].role) != nullptr)
                {
                    attendus.insert (t.remarques[i].role * casesMax + t.remarques[i].kase);
                    if (premier < 0)
                        premier = i;
                }
            detail << "gamme/graine " << detailGraine << ", " << t.nbRemarques << " remarques, " << static_cast<int> (attendus.size()) << " voyants attendus, " << cy.voyantsDessines << " dessines";
            ok = t.nbRemarques > 0 && cy.voyantsDessines == static_cast<int> (attendus.size()) && premier >= 0;
            if (ok)
            {
                const auto& x = t.remarques[premier];
                const auto* rangee = geo.rangeeDe (x.role);
                const auto centre = cy.boiteVoyant (geo, *rangee, x.kase).getCentre();
                const int cle = cy.voyantSous (t, geo, centre);
                const auto texte = cy.texteVoyant (t, cle);
                const auto n = compost::noticeDe (base, x.regle);
                detail << " | " << texte;
                detail << " [" << static_cast<int> (cle == x.role * casesMax + x.kase) << static_cast<int> (texte.contains (juce::String::fromUTF8 ("Règle ") + x.regle))
                       << static_cast<int> (texte.contains (juce::String::fromUTF8 (x.texte))) << static_cast<int> (texte.contains ("Source : "))
                       << static_cast<int> (cy.voyantSous (t, geo, centre + juce::Point<float> (0.0f, 30.0f)) != cle) << "]";
                ok = cle == x.role * casesMax + x.kase && texte.contains (juce::String::fromUTF8 ("Règle ") + x.regle)
                     && texte.contains (juce::String::fromUTF8 (x.texte)) && texte.contains ("Source : ")
                     && texte.contains (n.lettre == "P" ? juce::String::fromUTF8 ("prouvé") : juce::String (n.niveau))
                     && cy.voyantSous (t, geo, centre + juce::Point<float> (0.0f, 30.0f)) != cle;
                // Le survol pose l'info-bulle.
                cy.mouseMove (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), centre, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                &cy, &cy, juce::Time::getCurrentTime(), centre, juce::Time::getCurrentTime(), 1, false));
                ok = ok && cy.getTooltip() == texte;
                detail << " bulle " << static_cast<int> (cy.getTooltip() == texte);
                editeur->repaint();
                ecrire (*ed, "compost-aj-chef-100.png", 2.0f);
                editeur->choisirEchelle (0.75f);
                ecrire (*ed, "compost-aj-chef-75.png", 2.0f);
                editeur->choisirEchelle (1.5f);
                ecrire (*ed, "compost-aj-chef-150.png", 1.0f);
                editeur->choisirEchelle (1.0f);
                // Masquee : aucun voyant, aucune info-bulle de critique.
                banc->regler ("critique", 1.0f);
                (void) ed->createComponentSnapshot (ed->getLocalBounds());
                ok = ok && cy.voyantsDessines == 0 && cy.voyantSous (t, geo, centre) == -1;
                detail << " masquee " << cy.voyantsDessines;
                ecrire (*ed, "compost-aj-masquee.png", 2.0f);
                banc->regler ("critique", 0.0f);
                // Pupitre (un autre processeur, la table du chef) : les voyants aussi, sur les portees repliees (sur leur filet).
                Banc pupitre;
                pupitre.regler ("mode", 1.0f);
                pupitre.regler ("critique", 0.0f);
                pupitre.plugin->choisirRole (partieArpege);
                banc->bloc();
                pupitre.secondes (0.2);
                std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
                if (auto* editeurP = dynamic_cast<PluginEditor*> (edP.get()))
                {
                    editeurP->adapter();
                    editeurP->resized();
                    // La table du chef arrive au pupitre par la diffusion (le chef doit jouer un bloc en meneur).
                    for (int essai = 0; essai < 100; ++essai)
                    {
                        pupitre.plugin->rafraichirTableAffichee();
                        if (pupitre.plugin->tableAffichee().nbRemarques == t.nbRemarques)
                            break;
                        banc->bloc();
                        pupitre.secondes (0.05);
                        juce::Thread::sleep (10);
                    }
                    (void) edP->createComponentSnapshot (edP->getLocalBounds()); // le premier dessin prend la table du chef
                    (void) edP->createComponentSnapshot (edP->getLocalBounds());
                    auto& cyP = editeurP->cycleInterne();
                    ok = ok && cyP.voyantsDessines == static_cast<int> (attendus.size());
                    detail << " pupitre " << cyP.voyantsDessines << " " << pupitre.plugin->tableAffichee().nbRemarques;
                    ecrire (*edP, "compost-aj-pupitre-100.png", 2.0f);
                    pupitre.plugin->editorBeingDeleted (edP.get());
                }
                else
                    ok = false;
            }
        }
        verifier (ok, "etape AJ : voyants dessines, info-bulle (remarque, regle, niveau, source), Masquee", detail);
    }
}

// Etape AK (regles messages-courbes, messages-ducking, messages-sortie) : messages de controle par role, ducking MIDI.
void etapeAK()
{
    using namespace compost_plugin;
    const auto rangDe = [] (const char* const* liste, int n, const char* id) {
        for (int k = 0; k < n; ++k)
            if (std::string (liste[k]) == id)
                return k;
        return -1;
    };
    // Les reglages : en fin de liste (rangs 86 a 97), defauts (rien ne sort), suivis par les pupitres (trois par role ton,
    // aucun pour la batterie), pas ranges dans les emplacements, sauves et relus.
    {
        PluginProcessor p;
        bool rangs = p.getParameters().size() >= 98; // etape AM : + melodie_bend apres eux
        for (int r = 0; rangs && r < rolesMessages; ++r)
            rangs = p.getParameters()[86 + 3 * r] == p.apvts.getParameter (PluginProcessor::idsCourbes[r])
                    && p.getParameters()[87 + 3 * r] == p.apvts.getParameter (PluginProcessor::idsNumeros[r])
                    && p.getParameters()[88 + 3 * r] == p.apvts.getParameter (PluginProcessor::idsDucking[r]);
        bool defauts = true, hors = true;
        for (int r = 0; r < rolesMessages; ++r)
        {
            const auto m = p.reglagesMessages (r);
            defauts = defauts && ! m.actif() && m.numero == 1;
            for (const char* id : { PluginProcessor::idsCourbes[r], PluginProcessor::idsNumeros[r], PluginProcessor::idsDucking[r] })
                hors = hors && rangDe (PluginProcessor::idsEmplacement, PluginProcessor::nbReglagesEmplacement, id) < 0;
        }
        int suivis[nbRoles] {};
        for (int role = 0; role < nbRoles; ++role)
        {
            int rangsRole[PluginProcessor::reglagesParRoleMax] {};
            const int n = PluginProcessor::reglagesDuRole (role, rangsRole);
            for (int i = 0; i < n; ++i)
            {
                const std::string id = PluginProcessor::idsRoles[rangsRole[i]];
                suivis[role] += id.find ("_cc_") != std::string::npos || id.find ("_ducking") != std::string::npos ? 1 : 0;
            }
        }
        const bool parRole = suivis[partieBasse] == 3 && suivis[partieAccords] == 3 && suivis[partieArpege] == 3 && suivis[partieMelodie] == 3
                             && suivis[partieBatterie] == 0;
        const auto regler = [&p] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        regler ("melodie_cc_courbe", 4.0f);
        regler ("melodie_cc_numero", 2.0f);
        regler ("accords_ducking", 0.6f);
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto mm = q.reglagesMessages (partieMelodie), ma = q.reglagesMessages (partieAccords);
        const bool relus = mm.courbe == compost::Courbe::vague && mm.numero == 74 && std::abs (ma.ducking - 0.6) < 1.0e-6 && ma.numero == 1;
        verifier (rangs && defauts && hors && parRole && relus,
                  "etape AK : 12 reglages en fin de liste, rien ne sort par defaut, suivis par role, sauves et relus",
                  juce::String (p.getParameters().size()) + " parametres " + juce::String ((int) rangs) + juce::String ((int) defauts)
                      + juce::String ((int) hors) + juce::String ((int) parRole) + juce::String ((int) relus));
    }
    // Un chef aux accords, batterie house (kick sur les temps) : par defaut aucun message ; avec un ducking de 60 % sur le
    // CC 11, le CC des accords descend a 51 au kick, remonte a 127 avant le suivant, independamment de la taille des blocs.
    const auto jouer = [&] (int tailleBloc, float ducking, int courbe, bool batterieMuette, double secondes)
    {
        auto b = std::make_unique<Banc> (tailleBloc);
        b->regler ("batterie_patron", static_cast<float> (rangDe (patronsDuPlugin, nbPatrons, "batterie-house-simple")));
        b->regler ("accords_cc_numero", 1.0f); // 11 Expression
        b->regler ("accords_ducking", ducking);
        b->regler ("accords_cc_courbe", static_cast<float> (courbe));
        if (batterieMuette)
            b->regler ("muet_batterie", 1.0f);
        b->plugin->chef().attendre (20000);
        b->secondes (secondes);
        return b;
    };
    {
        const auto a = jouer (512, 0.0f, 0, false, 3.0);
        verifier (a->controles.empty() && ! a->evenements.empty(), "etape AK : par defaut, aucun message de controle (comme la 0.1.28)");
    }
    {
        const auto a = jouer (512, 0.6f, 0, false, 6.0);
        const auto b = jouer (97, 0.6f, 0, false, 6.0);
        const auto table = a->plugin->tableVue();
        const double nc = noiresParCase (table, 4.0);
        const double echParNoire = 48000.0 * 60.0 / a->tete.bpm;
        // Les kicks joues dans les 6 secondes (la grille part de 0), en echantillons.
        std::vector<juce::int64> kicks;
        const double cycle = table.cases * nc;
        for (int tour = 0; tour < 8; ++tour)
            for (int i = 0; i < table.nbBatterie; ++i)
                if (table.batterie[i].hauteur == 36)
                {
                    const auto e = static_cast<juce::int64> (std::ceil ((tour * cycle + table.batterie[i].debut * nc) * echParNoire - 1.0e-6));
                    if (e < a->total - 4800)
                        kicks.push_back (e);
                }
        std::sort (kicks.begin(), kicks.end());
        int descentes = 0, retours = 0, autres = 0;
        for (const auto& c : a->controles)
            autres += c.canal != 2 || c.numero != 11 ? 1 : 0;
        for (size_t i = 0; i < kicks.size(); ++i)
        {
            bool descend = false, revient = false;
            for (const auto& c : a->controles)
            {
                descend = descend || (std::abs (c.echantillon - kicks[i]) <= 1 && c.valeur == 51);
                revient = revient || (c.echantillon > kicks[i] && (i + 1 >= kicks.size() || c.echantillon < kicks[i + 1]) && c.valeur == 127);
            }
            descentes += descend ? 1 : 0;
            retours += revient ? 1 : 0;
        }
        verifier (! kicks.empty() && descentes == static_cast<int> (kicks.size()) && retours == static_cast<int> (kicks.size()) && autres == 0,
                  "etape AK : ducking, le CC 11 des accords descend a 51 a chaque kick et remonte avant le suivant",
                  juce::String (descentes) + "/" + juce::String (retours) + " sur " + juce::String (static_cast<int> (kicks.size())) + ", "
                      + juce::String (autres) + " autres");
        // Meme sortie avec des blocs de 97 echantillons (sur la duree commune).
        const auto jusqua = std::min (a->total, b->total) - 2048;
        std::vector<Banc::Controle> ca, cb;
        for (const auto& c : a->controles)
            if (c.echantillon < jusqua)
                ca.push_back (c);
        for (const auto& c : b->controles)
            if (c.echantillon < jusqua)
                cb.push_back (c);
        verifier (! ca.empty() && ca == cb, "etape AK : memes messages, aux memes echantillons, quelle que soit la taille des blocs",
                  juce::String (static_cast<int> (ca.size())) + " / " + juce::String (static_cast<int> (cb.size())));
        verifier (static_cast<double> (a->controles.size()) <= 6.0 * a->tete.bpm / 60.0 * 32.0 + 1.0, "etape AK : au plus 32 messages par noire");
        // A l'arret : le CC revient a sa valeur sans ducking (127).
        a->tete.lecture = false;
        a->secondes (0.1);
        verifier (! a->controles.empty() && a->controles.back().valeur == 127 && a->controles.back().canal == 2,
                  "etape AK : a l'arret, le CC revient a 127");
        // Le clip glisse porte les messages, sur le canal du clip.
        const auto clip = a->plugin->ecrireClip (PluginProcessor::roleAccords);
        juce::MidiFile f;
        int ccClip = 0, bas = 0;
        {
            juce::FileInputStream in (clip);
            if (in.openedOk() && f.readFrom (in) && f.getNumTracks() > 0)
                for (const auto* e : *f.getTrack (0))
                    if (e->message.isController() && e->message.getControllerNumber() == 11)
                    {
                        ++ccClip;
                        bas += e->message.getControllerValue() == 51 ? 1 : 0;
                    }
        }
        verifier (ccClip > 0 && bas > 0, "etape AK : le clip glisse porte le CC 11 et ses descentes", juce::String (ccClip));
        clip.deleteFile();
    }
    {
        // Active en cours de lecture (apres 20 s sans message) : pas de rafale de points passes ; puis changer de numero
        // rend l'ancien CC a 127.
        auto a = jouer (512, 0.0f, 0, false, 20.0);
        a->regler ("accords_ducking", 0.6f);
        const auto avant = a->controles.size();
        a->bloc();
        const auto unBloc = a->controles.size() - avant;
        a->secondes (2.0);
        const bool vu = a->controles.size() > avant;
        a->regler ("accords_cc_numero", 0.0f); // 1 Modulation
        a->secondes (1.0);
        bool rendu = false, nouveau = false;
        for (const auto& c : a->controles)
        {
            rendu = rendu || (c.numero == 11 && c.valeur == 127 && c.echantillon > a->total - 48000 - 512);
            nouveau = nouveau || (c.numero == 1 && c.valeur == 51);
        }
        verifier (unBloc <= 2 && vu && rendu && nouveau, "etape AK : active en lecture sans rafale ; changer de CC rend l'ancien a 127",
                  juce::String (static_cast<int> (unBloc)) + " " + juce::String ((int) vu) + juce::String ((int) rendu) + juce::String ((int) nouveau));
    }
    {
        // Batterie muette : rien ne baisse (un seul message, 127, au depart).
        const auto a = jouer (512, 0.6f, 0, true, 3.0);
        bool haut = ! a->controles.empty();
        for (const auto& c : a->controles)
            haut = haut && c.valeur == 127;
        verifier (haut && a->controles.size() == 1, "etape AK : batterie muette, le ducking ne fait rien",
                  juce::String (static_cast<int> (a->controles.size())));
    }
    {
        // Courbe Vague, sans ducking : le CC va de 0 a 127 sur chaque mesure.
        const auto a = jouer (512, 0.0f, 4, false, 4.0);
        int mini = 127, maxi = 0;
        for (const auto& c : a->controles)
        {
            mini = std::min (mini, c.valeur);
            maxi = std::max (maxi, c.valeur);
        }
        verifier (mini == 0 && maxi == 127, "etape AK : courbe Vague, de 0 a 127", juce::String (mini) + " a " + juce::String (maxi));
    }
    {
        // Tous les roles : chaque role ton sort ses messages sur son canal ; un role muet n'en sort pas.
        Banc b;
        b.quatreVoix = false;
        b.regler ("batterie_patron", static_cast<float> (rangDe (patronsDuPlugin, nbPatrons, "batterie-house-simple")));
        b.regler ("basse_jeu", 6.0f);
        for (const char* id : { "basse_ducking", "accords_ducking", "arpege_ducking", "melodie_ducking" })
            b.regler (id, 0.5f);
        b.regler ("muet_arpege", 1.0f);
        b.regler ("sortie", 1.0f);
        b.plugin->chef().attendre (20000);
        b.secondes (3.0);
        int parCanal[17] {};
        for (const auto& c : b.controles)
            ++parCanal[juce::jlimit (0, 16, c.canal)];
        verifier (parCanal[1] > 0 && parCanal[2] > 0 && parCanal[3] == 0 && parCanal[4] > 0 && parCanal[10] == 0,
                  "etape AK : Tous les roles, un CC par role ton sur son canal, rien pour un role muet ni la batterie",
                  juce::String (parCanal[1]) + " " + juce::String (parCanal[2]) + " " + juce::String (parCanal[3]) + " " + juce::String (parCanal[4]));
    }
    {
        // L'interface : pour chaque role ton, "Plus" montre le bouton CC a la fin des reglages avances ; un clic montre la
        // courbe, le numero et le ducking a leur place (la rangee ne grandit pas), avec leur info-bulle ; "Retour" les rend.
        // La batterie n'a pas de bouton CC. COMPOST_CAPTURE : captures de la Melodie (CC montres), chef a 100 %.
        const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
        Banc b;
        auto& p = *b.plugin;
        b.regler ("batterie_patron", static_cast<float> (rangDe (patronsDuPlugin, nbPatrons, "batterie-house-simple")));
        b.regler ("melodie_cc_courbe", 2.0f);
        b.regler ("melodie_ducking", 0.5f);
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool ok = editeur != nullptr;
        juce::String detail;
        if (editeur != nullptr)
        {
            p.rafraichirTableAffichee();
            for (int role = 0; role < nbRoles; ++role)
            {
                editeur->choisirVoix (role);
                if (role == partieBatterie || role == partieNappe || role == partieContrechant || role == partieFx) // etape AN, AO : pas de messages pour la nappe ni le contrechant ; CF : les FX ont les leurs
                    continue;
                // Etape DG : courbe, numero et ducking toujours a l'ecran : sur la ligne de la basse, dans le bandeau des autres.
                juce::Component* messages[] = { &editeur->menuCourbeCC (role), &editeur->menuNumeroCC (role), &editeur->curseurDucking (role) };
                const auto places = role == partieBasse ? editeur->controlesDeLigne (role) : editeur->controlesDuBandeau (role);
                bool montres = editeur->menuCourbeCC (role).getTooltip().isNotEmpty() && editeur->curseurDucking (role).getTooltip().isNotEmpty();
                for (auto* x : messages)
                    montres = montres && editeur->montre (*x) && std::find (places.begin(), places.end(), x) != places.end();
                if (role == partieMelodie && capture.isNotEmpty())
                    for (const float echelle : { 0.75f, 1.0f, 1.5f })
                    {
                        const auto img = editeur->createComponentSnapshot (editeur->getLocalBounds(), true, echelle);
                        juce::File f = juce::File (capture).getChildFile ("ak-chef-melodie-cc-" + juce::String (juce::roundToInt (echelle * 100.0f)) + ".png");
                        f.deleteFile();
                        juce::FileOutputStream out (f);
                        juce::PNGImageFormat().writeImageToStream (img, out);
                    }
                ok = ok && montres;
                detail << role << ":" << static_cast<int> (montres) << " ";
            }
            if (capture.isNotEmpty())
            {
                p.afficherRole (partieAccords);
                editeur->adapter();
                const auto img = editeur->createComponentSnapshot (editeur->getLocalBounds(), true, 1.0f);
                juce::File f = juce::File (capture).getChildFile ("ak-chef-accords-plus-100.png");
                f.deleteFile();
                juce::FileOutputStream out (f);
                juce::PNGImageFormat().writeImageToStream (img, out);
            }
            p.editorBeingDeleted (ed.get());
        }
        verifier (ok, "etapes AK et DG : courbe, numero et ducking de chaque role ton toujours a l'ecran", detail);
        // Un pupitre de la Basse : son bouton CC et ses messages, comme sur le chef (les demandes vont au chef).
        Banc pu;
        pu.regler ("mode", 1.0f);
        pu.plugin->choisirRole (partieBasse);
        pu.plugin->synchroniserPartie();
        std::unique_ptr<juce::AudioProcessorEditor> edp (pu.plugin->createEditorAndMakeActive());
        bool okp = false;
        if (auto* e = dynamic_cast<PluginEditor*> (edp.get()))
        {
            e->adapter();
            okp = e->menuCourbeCC (partieBasse).isVisible() && e->curseurDucking (partieBasse).isVisible();
            if (capture.isNotEmpty())
            {
                const auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f);
                juce::File f = juce::File (capture).getChildFile ("ak-pupitre-basse-cc-100.png");
                f.deleteFile();
                juce::FileOutputStream out (f);
                juce::PNGImageFormat().writeImageToStream (img, out);
            }
            pu.plugin->editorBeingDeleted (edp.get());
        }
        verifier (okp, "etape AK : pupitre de la Basse, ses messages derriere Plus puis CC");
    }
    {
        // L'Ecoute suit le CC 11 : sur un accord tenu, la crete baisse au kick (ducking 100 %) puis revient.
        auto b = std::make_unique<Banc> (512);
        b->regler ("batterie_patron", static_cast<float> (rangDe (patronsDuPlugin, nbPatrons, "batterie-house-simple")));
        b->regler ("accords_cc_numero", 1.0f);
        b->regler ("accords_ducking", 1.0f);
        b->regler ("muet_batterie", 0.0f);
        b->regler ("temoin", 100.0f);
        b->plugin->chef().attendre (20000);
        std::vector<float> son;
        b->enregistrement = &son;
        b->secondes (2.0);
        // Niveau juste apres un kick (le 3e temps) et juste avant le suivant.
        const double echParNoire = 48000.0 * 60.0 / b->tete.bpm;
        const auto niveau = [&] (double noire, double largeur) {
            const auto d = static_cast<size_t> (noire * echParNoire), f = static_cast<size_t> ((noire + largeur) * echParNoire);
            float m = 0.0f;
            for (size_t i = d; i < f && i < son.size(); ++i)
                m = std::max (m, std::abs (son[i]));
            return m;
        };
        const float apres = niveau (2.01, 0.05), avant = niveau (2.85, 0.1);
        verifier (avant > 0.0f && apres < 0.5f * avant, "etape AK : l'Ecoute suit le CC 11 (la pompe s'entend sans synthe)",
                  juce::String (apres) + " / " + juce::String (avant));
    }
}

// Etape AL (chaine 6 ; regle batterie-mesures) : batterie hors 4/4, signature de l'hote, basse et kick qui suit.
void etapeAL()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };

    // Les patrons : trente-quatre au menu (les vingt d'avant a leur rang), chaque mesure en a.
    {
        bool connus = nbPatrons == 40 && std::string (patronsDuPlugin[34]) == "batterie-groovy-claque" && std::string (patronsDuPlugin[19]) == "batterie-jazz";
        for (int k = 0; k < nbPatrons; ++k)
            connus = connus && base.patron (patronsDuPlugin[k]) != nullptr && nomsPatrons[k] != nullptr;
        int dansMenu = 0;
        for (const auto& e : ordreDesPatrons (base))
            dansMenu += e.rang >= 0 ? 1 : 0;
        PluginProcessor p;
        auto* choixPatron = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("batterie_patron"));
        verifier (connus && dansMenu == nbPatrons && choixPatron != nullptr && choixPatron->choices.size() == nbPatrons
                      && choixPatron->choices[20] == "Valse 3/4",
                  "etape AL : 40 patrons (dix hors 4/4 aux rangs 20 a 29), tous au menu, noms au reglage", juce::String (dansMenu));
    }

    // La table, pour chaque signature : la batterie joue dans la vraie mesure (kicks aux places du patron joue), le patron
    // choisi en 4/4 laisse la place a son equivalent et le dit, la basse en Suit attaque sur chaque kick.
    struct Sig
    {
        int num, den;
    };
    for (const auto sig : { Sig { 3, 4 }, Sig { 5, 4 }, Sig { 6, 8 }, Sig { 7, 8 }, Sig { 12, 8 }, Sig { 4, 4 } })
        for (const int mpa : { 1, 2 })
        {
            Reglages r;
            r.mesureNum = sig.num;
            r.mesureDen = sig.den;
            r.mesureNoires = 4.0 * sig.num / sig.den;
            r.mesuresParAccord = mpa;
            r.basseJeu = 2; // pulsee
            r.batterieBasseKick = basseKickSuit;
            auto t = std::make_unique<Table>();
            std::string e;
            const bool ok = composerTable (base, r, *t, e);
            const auto* choisi = base.patron (patronsDuPlugin[r.batteriePatron]);
            const auto* joue = choisi != nullptr ? compost::patronPourMesure (base, *choisi, sig.num, sig.den) : nullptr;
            juce::String detail;
            detail << sig.num << "/" << sig.den << " x" << mpa << " : " << (joue ? joue->id.c_str() : "?") << ", " << t->nbBatterie << " frappes, "
                   << juce::String::fromUTF8 (t->infoBatterie);
            bool kicks = ok && joue != nullptr && t->nbBatterie > 0 && t->alerteBatterie[0] == 0;
            if (kicks)
            {
                // Une case = mpa mesures : les kicks attendus, en cases.
                std::set<long> attendus, lus;
                std::vector<int> places;
                for (const auto& l : joue->lignes)
                    if (l.instrument == "kick")
                        for (int i = 0; i < joue->pas; ++i)
                            if (l.grille[static_cast<size_t> (i)] != '.')
                                places.push_back (i);
                for (int m = 0; m < t->cases * mpa; ++m)
                    for (const int i : places)
                        attendus.insert (std::lround ((m + static_cast<double> (i) / joue->pas) / mpa * 10000.0));
                for (int j = 0; j < t->nbBatterie; ++j)
                    if (t->batterie[j].hauteur == 36)
                        lus.insert (std::lround (t->batterie[j].debut * 10000.0));
                kicks = lus == attendus;
                detail << ", kicks " << static_cast<int> (lus.size()) << "/" << static_cast<int> (attendus.size());
            }
            const bool dit = (joue == choisi) == (t->infoBatterie[0] == 0);
            bool suit = kicks && t->nbBasse > 0;
            for (int j = 0; suit && j < t->nbBatterie; ++j)
                if (t->batterie[j].hauteur == 36 && t->batterie[j].force > 30)
                {
                    bool basse = false;
                    for (int i = 0; ! basse && i < t->nbBasse; ++i)
                        basse = std::abs (t->basse[i].debut - t->batterie[j].debut) < 1.0e-4f;
                    suit = basse;
                }
            verifier (kicks && dit && suit,
                      "etape AL : batterie dans la vraie mesure de l'hote, patron equivalent annonce, basse sur chaque kick (Suit)", detail);
        }

    // Un patron ecrit dans la mesure de l'hote joue tel quel, sans message ; 2/4 se tait et le dit.
    {
        Reglages r;
        r.mesureNum = 3;
        r.mesureNoires = 3.0;
        for (int k = 0; k < nbPatrons; ++k)
            if (std::string (patronsDuPlugin[k]) == "batterie-valse")
                r.batteriePatron = k;
        auto t = std::make_unique<Table>();
        std::string e;
        verifier (composerTable (base, r, *t, e) && t->nbBatterie > 0 && t->infoBatterie[0] == 0 && t->alerteBatterie[0] == 0,
                  "etape AL : la valse en 3/4 joue telle quelle", juce::String (t->nbBatterie));
        r.mesureNum = 6;
        r.mesureDen = 8; // 6/8 dure 3 noires comme 3/4, mais ne se joue pas pareil
        auto t68 = std::make_unique<Table>();
        verifier (composerTable (base, r, *t68, e) && t68->nbBatterie > 0 && t68->infoBatterie[0] != 0
                      && juce::String::fromUTF8 (t68->infoBatterie).contains ("6/8") && t->nbBatterie != t68->nbBatterie,
                  "etape AL : meme duree, autre signature : le 6/8 joue un patron de 6/8", juce::String::fromUTF8 (t68->infoBatterie));
    }

    // Relecture : accords sur les accents de la batterie, le motif dure une vraie mesure de l'hote ; 2/2 joue comme 4/4.
    for (const auto sig : { Sig { 6, 8 }, Sig { 12, 8 }, Sig { 7, 8 }, Sig { 4, 4 }, Sig { 2, 2 } })
    {
        Reglages r;
        r.mesureNum = sig.num;
        r.mesureDen = sig.den;
        r.mesureNoires = 4.0 * sig.num / sig.den;
        r.accordsAccents = true;
        auto t = std::make_unique<Table>();
        std::string e;
        const bool ok = composerTable (base, r, *t, e);
        verifier (ok && t->nbBatterie > 0 && t->nbFrappes > 0 && std::abs (t->noiresMotif - r.mesureNoires) < 1.0e-6,
                  "etape AL : accords sur les accents de la batterie, un motif d'une vraie mesure (2/2 : joue comme 4/4)",
                  juce::String (sig.num) + "/" + juce::String (sig.den) + " : " + juce::String (t->noiresMotif) + " noires, " + juce::String (t->nbBatterie) + " frappes");
    }

    // La lecture : chef et pupitre Batterie dans un hote en 7/8 puis en 6/8. Chaque frappe a l'echantillon de sa date dans
    // la vraie mesure ; aucune allocation ; arret sans note pendue.
    for (const auto sig : { Sig { 7, 8 }, Sig { 6, 8 }, Sig { 5, 4 } })
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        auto chefBanc = std::make_unique<Banc>();
        Banc batterie;
        for (auto* x : { chefBanc.get(), &batterie })
        {
            x->tete.numerateur = sig.num;
            x->tete.denominateur = sig.den;
        }
        batterie.regler ("mode", 1.0f);
        batterie.quatreVoix = false;
        batterie.plugin->choisirRole (partieBatterie);
        chefBanc->tete.lecture = false;
        chefBanc->bloc();
        batterie.tete.lecture = false;
        batterie.bloc();
        chefBanc->total = 0;
        batterie.total = 0;
        chefBanc->tete.lecture = true;
        batterie.tete.lecture = true;
        juce::Thread::sleep (50);
        chefBanc->plugin->chef().attendre (20000);
        attendreDiffusion (n0);
        const auto t = chefBanc->plugin->chef().derniere();
        const long allocs = sonde::compte.load();
        for (int i = 0; i < static_cast<int> (8.0 * 48000.0 / 512); ++i)
        {
            chefBanc->bloc();
            batterie.bloc();
        }
        const long n = sonde::compte.load() - allocs;
        const double L = 4.0 * sig.num / sig.den;
        const double noires = 8.0 * 140.0 / 60.0;
        Notes att;
        for (const auto& x : compost_plugin::notesDeLigne (t, partieBatterie, L, 16))
            if (x.debut < noires - 1.0e-9)
                att.push_back ({ frontiere (batterie, x.debut), x.hauteur });
        const auto o = notesOn (batterie, canalBatterie);
        juce::String detail;
        detail << sig.num << "/" << sig.den << " : " << static_cast<int> (o.size()) << " / " << static_cast<int> (att.size()) << " frappes, "
               << juce::String::fromUTF8 (t.infoBatterie) << ", table " << t.mesureNum << "/" << t.mesureDen;
        verifier (t.nbBatterie > 0 && t.mesureNum == sig.num && t.mesureDen == sig.den && ! o.empty() && o == att
                      && autresCanaux (batterie, canalBatterie) == 0 && incoherences (batterie) == 0,
                  "etape AL : pupitre Batterie dans un hote hors 4/4, chaque frappe a sa date dans la vraie mesure", detail);
       #if COMPOST_SONDE
        verifier (n == 0, "etape AL : aucune allocation dans processBlock (chef, batterie, hors 4/4)", juce::String (n));
       #endif
        juce::ignoreUnused (n);
        if (sig.num == 7)
        {
            // Captures : le pupitre Batterie en 7/8 (le patron joue a la place du Rock simple, au-dessus de la portee).
            std::unique_ptr<juce::AudioProcessorEditor> ed (batterie.plugin->createEditorAndMakeActive());
            if (auto* editeur = dynamic_cast<PluginEditor*> (ed.get()))
            {
                editeur->adapter();
                editeur->resized();
                for (int essai = 0; essai < 50 && batterie.plugin->tableAffichee().nbBatterie == 0; ++essai)
                {
                    batterie.plugin->rafraichirTableAffichee();
                    chefBanc->bloc();
                    batterie.bloc();
                }
                (void) ed->createComponentSnapshot (ed->getLocalBounds());
                (void) ed->createComponentSnapshot (ed->getLocalBounds());
                verifier (editeur->cycleInterne().batterieDessinee > 0, "etape AL : la portee de batterie se dessine en 7/8",
                          juce::String (editeur->cycleInterne().batterieDessinee));
                ecrire (*ed, "compost-al-pupitre-78-100.png", 2.0f);
                editeur->choisirEchelle (0.75f);
                ecrire (*ed, "compost-al-pupitre-78-75.png", 2.0f);
                editeur->choisirEchelle (1.5f);
                ecrire (*ed, "compost-al-pupitre-78-150.png", 1.0f);
                editeur->choisirEchelle (1.0f);
                batterie.plugin->editorBeingDeleted (ed.get());
            }
            std::unique_ptr<juce::AudioProcessorEditor> edC (chefBanc->plugin->createEditorAndMakeActive());
            if (auto* editeurC = dynamic_cast<PluginEditor*> (edC.get()))
            {
                editeurC->adapter();
                editeurC->resized();
                (void) edC->createComponentSnapshot (edC->getLocalBounds());
                ecrire (*edC, "compost-al-chef-78-100.png", 2.0f);
                chefBanc->plugin->editorBeingDeleted (edC.get());
            }
        }
        for (auto* x : { chefBanc.get(), &batterie })
        {
            x->tete.lecture = false;
            x->bloc();
        }
        verifier (batterie.tenues() == 0 && incoherences (batterie) == 0, "etape AL : arret hors 4/4, aucune note pendue");
        chefBanc.reset();
    }
}

//==============================================================================
// Etape AM (chaine 6, regles melodie-bend et melodie-forme-lettres) : pitch bend de la melodie, lettres de la forme.
void etapeAM()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    // Le reglage : apres tous les autres, Eteint par defaut, dix valeurs, suivi par les pupitres (role Melodie), pas range
    // dans les emplacements, sauve et relu.
    {
        PluginProcessor p;
        auto* q = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("melodie_bend"));
        const auto& params = p.getParameters();
        bool hors = true;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            hors = hors && juce::String (PluginProcessor::idsEmplacement[k]) != "melodie_bend";
        int rangs[PluginProcessor::reglagesParRoleMax] {};
        const int n = PluginProcessor::reglagesDuRole (partieMelodie, rangs);
        bool suivi = false;
        for (int i = 0; i < n; ++i)
            suivi = suivi || std::string (PluginProcessor::idsRoles[rangs[i]]) == "melodie_bend";
        const bool forme = q != nullptr && params.size() >= 99 && params[98] == q // etape AN : la nappe apres elle && q->choices.size() == 10 && q->getIndex() == 0
                           && q->choices[2] == juce::String::fromUTF8 ("±2 demi-tons") && q->choices[7] == juce::String::fromUTF8 ("±12 demi-tons");
        if (q != nullptr)
            q->setValueNotifyingHost (q->convertTo0to1 (7.0f));
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor r;
        r.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        auto* qr = dynamic_cast<juce::AudioParameterChoice*> (r.apvts.getParameter ("melodie_bend"));
        verifier (forme && hors && suivi && qr != nullptr && qr->getIndex() == 7,
                  "etape AM : melodie_bend en fin de liste (99e), Eteint, dix valeurs, suivi par les pupitres, sauve et relu",
                  juce::String (params.size()) + " " + juce::String ((int) forme) + juce::String ((int) hors) + juce::String ((int) suivi));
    }

    // La lecture : un chef qui sort tous les roles, melodie en noires (notes qui se touchent).
    const auto jouer = [&] (int tailleBloc, int bend, double secondes)
    {
        auto b = std::make_unique<Banc> (tailleBloc);
        b->quatreVoix = false;
        b->regler ("sortie", 1.0f);
        for (const char* id : { "muet_basse", "muet_arpege", "muet_batterie" })
            b->regler (id, 1.0f);
        b->regler ("melodie_densite", 2.0f); // noires
        b->regler ("melodie_liees", 1.0f);
        b->regler ("melodie_bend", static_cast<float> (bend));
        b->plugin->chef().attendre (20000);
        b->secondes (secondes);
        return b;
    };
    {
        const auto a = jouer (512, 0, 4.0);
        verifier (a->molettes.empty() && ! notesOn (*a, PluginProcessor::roleMelodie + 1).empty(), "etape AM : par defaut, aucune molette (comme la 0.1.30)");
    }
    {
        const long allocs = sonde::compte.load();
        const auto a = jouer (512, 7, 8.0); // +/-12
        const long nAlloc = sonde::compte.load() - allocs;
        const auto b = jouer (97, 7, 8.0);
        // Chaque attaque de la melodie : la molette du moment (la derniere sortie avant elle). Une note qui suit la
        // precedente sans silence et d'une autre hauteur part tournee de l'ecart ; toute autre attaque part du centre.
        int tournees = 0, justes = 0, fausses = 0, autres = 0;
        int valeur = compost::centreBend;
        size_t m = 0;
        juce::int64 finPrecedente = -1;
        int hauteurPrecedente = -1;
        std::vector<std::pair<juce::int64, int>> ouvertes;
        for (const auto& w : a->molettes)
            autres += w.canal != PluginProcessor::roleMelodie + 1 ? 1 : 0;
        // La premiere note de chaque cycle ne glisse jamais (le tour d'avant ne compte pas).
        const auto tableJouee = a->plugin->tableVue();
        const double cycleNoires = tableJouee.cases * noiresParCase (tableJouee, 4.0);
        const auto debutDeCycle = [&] (juce::int64 e)
        {
            for (int k = 0; k < 64; ++k)
                if (std::abs (frontiere (*a, k * cycleNoires) - e) <= 1)
                    return true;
            return false;
        };
        for (size_t i = 0; i < a->evenements.size(); ++i)
        {
            while (m < a->molettes.size() && a->molettes[m].rang <= static_cast<int> (i))
                valeur = a->molettes[m++].valeur;
            const auto& e = a->evenements[i];
            if (e.canal != PluginProcessor::roleMelodie + 1)
                continue;
            if (! e.on)
            {
                finPrecedente = e.echantillon;
                continue;
            }
            const bool touche = hauteurPrecedente >= 0 && finPrecedente >= e.echantillon - 1 && hauteurPrecedente != e.hauteur
                                && ! debutDeCycle (e.echantillon);
            const int attendu = touche ? compost::valeurBend (hauteurPrecedente - e.hauteur, 12) : compost::centreBend;
            tournees += valeur != compost::centreBend ? 1 : 0;
            (valeur == attendu ? justes : fausses) += 1;
            hauteurPrecedente = e.hauteur;
            finPrecedente = -1; // elle sonne
        }
        // Apres chaque valeur tournee, le centre revient en une double croche au plus (plus un bloc).
        const double echParNoire = 48000.0 * 60.0 / a->tete.bpm;
        int retours = 0, ecarts = 0;
        for (size_t i = 0; i < a->molettes.size(); ++i)
        {
            if (a->molettes[i].valeur == compost::centreBend)
                continue;
            if (i == 0 || a->molettes[i - 1].valeur == compost::centreBend)
            {
                ++ecarts;
                for (size_t j = i + 1; j < a->molettes.size(); ++j)
                    if (a->molettes[j].valeur == compost::centreBend)
                    {
                        retours += a->molettes[j].echantillon - a->molettes[i].echantillon <= static_cast<juce::int64> (0.25 * echParNoire) + 2 ? 1 : 0;
                        break;
                    }
            }
        }
        verifier (tournees > 0 && fausses == 0 && autres == 0,
                  "etape AM : chaque attaque qui suit sans silence part tournee de l'ecart (+/-12), les autres du centre, canal de la melodie seulement",
                  juce::String (tournees) + " tournees, " + juce::String (justes) + " justes, " + juce::String (fausses) + " fausses, " + juce::String (autres) + " autres");
        verifier (ecarts > 0 && retours == ecarts, "etape AM : chaque glissade revient au centre en une double croche",
                  juce::String (retours) + " sur " + juce::String (ecarts));
        const auto jusqua = std::min (a->total, b->total) - 2048;
        std::vector<Banc::Molette> ma, mb;
        for (const auto& w : a->molettes)
            if (w.echantillon < jusqua)
                ma.push_back ({ w.echantillon, w.canal, w.valeur, 0 });
        for (const auto& w : b->molettes)
            if (w.echantillon < jusqua)
                mb.push_back ({ w.echantillon, w.canal, w.valeur, 0 });
        verifier (! ma.empty() && ma == mb, "etape AM : memes molettes aux memes echantillons, blocs de 512 et de 97",
                  juce::String (static_cast<int> (ma.size())) + " / " + juce::String (static_cast<int> (mb.size())));
        // Le RPN 0 annonce +/-12 au depart, puis le RPN nul.
        int rpn = 0;
        for (const auto& c : a->controles)
            rpn += c.canal == PluginProcessor::roleMelodie + 1 && ((c.numero == 101 && c.valeur == 0) || (c.numero == 100 && c.valeur == 0) || (c.numero == 6 && c.valeur == 12)
                                                  || (c.numero == 101 && c.valeur == 127)) ? 1 : 0;
        verifier (rpn == 4 && a->controles.size() == 6, "etape AM : le RPN 0 (+/-12) une fois au depart", juce::String (static_cast<int> (a->controles.size())));
       #if COMPOST_SONDE
        verifier (nAlloc == 0, "etape AM : aucune allocation dans processBlock avec la molette", juce::String (nAlloc));
       #endif
        juce::ignoreUnused (nAlloc);
        // Le clip glisse de la melodie : le RPN, la molette, fini au centre.
        const auto clip = a->plugin->ecrireClip (PluginProcessor::roleMelodie);
        int mClip = 0, rpnClip = 0, derniere = -1;
        {
            juce::MidiFile f;
            juce::FileInputStream in (clip);
            if (in.openedOk() && f.readFrom (in) && f.getNumTracks() > 0)
                for (const auto* e : *f.getTrack (0))
                {
                    if (e->message.isPitchWheel())
                    {
                        ++mClip;
                        derniere = e->message.getPitchWheelValue();
                    }
                    if (e->message.isController() && e->message.getControllerNumber() == 6 && e->message.getControllerValue() == 12)
                        ++rpnClip;
                }
        }
        clip.deleteFile();
        verifier (mClip > 0 && rpnClip == 1 && derniere == compost::centreBend, "etape AM : le clip glisse porte le RPN et la molette, fini au centre",
                  juce::String (mClip));
    }
    {
        // Remise a zero garantie : a l'arret, molette eteinte en route, melodie muette, contournement, en pleine glissade.
        const auto auMilieu = [] (Banc& b)
        {
            // Avance jusqu'a une molette tournee (au plus 8 s).
            for (int i = 0; i < 1000; ++i)
            {
                b.bloc();
                if (! b.molettes.empty() && b.molettes.back().valeur != compost::centreBend)
                    return true;
            }
            return false;
        };
        bool ok = true;
        juce::String detail;
        for (int cas = 0; cas < 4; ++cas)
        {
            auto b = jouer (64, 7, 0.0);
            const bool milieu = auMilieu (*b);
            if (cas == 0)
                b->tete.lecture = false;
            else if (cas == 1)
                b->regler ("melodie_bend", 0.0f);
            else if (cas == 2)
                b->regler ("muet_melodie", 1.0f);
            const auto avant = b->molettes.size();
            if (cas == 3)
            {
                juce::AudioBuffer<float> audio (2, 64);
                juce::MidiBuffer midi;
                b->plugin->processBlockBypassed (audio, midi);
                for (const auto meta : midi)
                    if (meta.getMessage().isPitchWheel())
                        b->molettes.push_back ({ 0, meta.getMessage().getChannel(), meta.getMessage().getPitchWheelValue(), 0 });
            }
            b->secondes (2.0);
            const bool centre = b->molettes.size() > avant && b->molettes[avant].valeur == compost::centreBend;
            const bool plusRien = cas == 3 || b->molettes.size() == avant + 1; // contournement : la lecture repart ensuite
            ok = ok && milieu && centre && plusRien;
            detail << cas << ":" << (int) milieu << (int) centre << (int) plusRien << " ";
        }
        verifier (ok, "etape AM : en pleine glissade, arret, molette eteinte, melodie muette, contournement : la molette revient au centre", detail);
    }
    {
        // L'Ecoute suit la molette : a la meme crete pres, un son entendu (la note glisse, pas de clic hors borne).
        auto b = jouer (512, 7, 0.0);
        b->regler ("temoin", 100.0f);
        b->secondes (6.0);
        verifier (b->crete > 0.02f && b->crete <= 1.0f && ! b->molettes.empty(), "etape AM : l'Ecoute joue la melodie qui glisse, bornee", juce::String (b->crete, 3));
    }

    // Les lettres de la forme dans la table : aaba sur des phrases de 4 mesures, 8 accords.
    {
        const auto& base = compost_plugin::baseEmbarquee();
        const auto lettres = [&] (int forme, int phrase)
        {
            Reglages r;
            r.accords = 8;
            r.melodieForme = forme;
            r.melodiePhrase = phrase;
            auto t = std::make_unique<Table>();
            std::string e;
            juce::String s;
            if (! composerTable (base, r, *t, e) || t->nbMelodie == 0)
                return juce::String ("?") + juce::String (e);
            for (int i = 0; i < t->nbReperes; ++i)
            {
                const auto& x = t->reperes[i];
                if (x.phrase != 0)
                    s << "|" << (x.phrase == 2 ? "A'" : "A") << "@" << juce::String (x.debut, 1);
                if (x.lettre != 0)
                    s << juce::String::charToString (static_cast<juce::juce_wchar> (x.lettre));
            }
            return s;
        };
        const auto aaba = lettres (2, 4), egale = lettres (0, 4), sentence = lettres (5, 4);
        verifier (aaba == "|A@0.0aab|A'@4.0aab" && egale == "|A@0.0|A'@4.0" && sentence == "|A@0.0aab|A'@4.0aab",
                  "etape AM : reperes de la forme dans la table (aaba, Egale, Sentence ; phrases de 4 mesures)", aaba + " " + egale + " " + sentence);
    }
    // La portee de la melodie : ses lettres au-dessus, sur un chef (Melodie affichee) et un pupitre Melodie. Captures.
    {
        Banc b;
        auto& p = *b.plugin;
        b.regler ("accords", 8.0f);
        b.regler ("melodie_forme", 2.0f); // aaba
        b.regler ("melodie_bend", 7.0f);
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        bool ok = false;
        juce::String detail;
        if (auto* editeur = dynamic_cast<PluginEditor*> (ed.get()))
        {
            p.rafraichirTableAffichee();
            p.afficherRole (partieMelodie);
            editeur->adapter();
            editeur->resized();
            (void) ed->createComponentSnapshot (ed->getLocalBounds());
            const int lettresVues = editeur->cycleInterne().lettresDessinees;
            const bool montre = editeur->menuBend().isVisible() && editeur->menuBend().getTooltip().isNotEmpty()
                                && editeur->menuBend().getParentComponent() == &editeur->bandeauDeLaVoix()
                                && editeur->bandeauDeLaVoix().getLocalBounds().contains (editeur->menuBend().getBounds())
                                && editeur->menuBend().getText() == juce::String::fromUTF8 ("±12 demi-tons");
            (void) ed->createComponentSnapshot (ed->getLocalBounds());
            ecrire (*ed, "compost-am-chef-melodie-100.png", 2.0f);
            editeur->choisirEchelle (0.75f);
            ecrire (*ed, "compost-am-chef-melodie-75.png", 2.0f);
            editeur->choisirEchelle (1.5f);
            ecrire (*ed, "compost-am-chef-melodie-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
            ok = lettresVues >= 6 && montre;
            detail << lettresVues << " lettres, " << (int) montre;
            p.editorBeingDeleted (ed.get());
        }
        verifier (ok, "etape AM : lettres de la forme au-dessus de la melodie ; Pitch bend dans le bandeau de la melodie, avec son info-bulle", detail);
    }
}

//==============================================================================
// Etape AN (paliers/CHAINE-6.md ; regles nappe-*) : le role Nappe.
void etapeAN()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    // Les reglages : en fin de liste (les rangs d'avant ne bougent pas : le device Max parle par rang), "nappe" au 100e,
    // suivis par les pupitres, hors des emplacements, sauves et relus.
    {
        PluginProcessor p;
        const auto& params = p.getParameters();
        const auto idDe = [&] (int rang)
        {
            auto* r = dynamic_cast<juce::RangedAudioParameter*> (params[rang]);
            return r != nullptr ? r->getParameterID() : juce::String();
        };
        const bool rangs = params.size() >= 105 && idDe (47) == "batterie" && idDe (32) == "partie" && idDe (98) == "melodie_bend"
                           && idDe (99) == "nappe" && idDe (100) == "muet_nappe" && idDe (101) == "nappe_voix" && idDe (102) == "nappe_ouverture"
                           && idDe (103) == "nappe_motif" && idDe (104) == "nappe_place";
        bool hors = true;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            hors = hors && ! juce::String (PluginProcessor::idsEmplacement[k]).startsWith ("nappe");
        int r[PluginProcessor::reglagesParRoleMax] {};
        const int n = PluginProcessor::reglagesDuRole (partieNappe, r);
        bool suivis = n == 4;
        for (int i = 0; i < n; ++i)
            suivis = suivis && juce::String (PluginProcessor::idsRoles[r[i]]).startsWith ("nappe_");
        const auto defauts = p.reglagesParametres();
        const bool neufs = defauts.nappeVoix == 4 && defauts.nappeOuverture == 1 && defauts.nappeMotif == 0 && defauts.nappePlace == 0
                           && p.roleDeLaPiste() == partieAccords && std::string (PluginProcessor::idsMuets[partieNappe]) == "muet_nappe";
        p.apvts.getParameter ("nappe_voix")->setValueNotifyingHost (p.apvts.getParameter ("nappe_voix")->convertTo0to1 (6.0f));
        p.apvts.getParameter ("nappe_place")->setValueNotifyingHost (1.0f);
        p.choisirRole (partieNappe);
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto relus = q.reglagesParametres();
        verifier (rangs && hors && suivis && neufs && relus.nappeVoix == 6 && relus.nappePlace == 1 && q.roleDeLaPiste() == partieNappe,
                  "etape AN : six reglages en fin de liste (nappe au 100e), defauts, suivis par les pupitres, hors emplacements, sauves et relus",
                  juce::String (params.size()) + " " + juce::String ((int) rangs) + juce::String ((int) hors) + juce::String ((int) suivis) + juce::String ((int) neufs));
    }
    // Le role joue : Nappe et Batterie s'excluent, un role de "partie" les eteint, "partie" bouge seul (device Max) : il
    // eteint la nappe.
    {
        Banc b;
        auto& p = *b.plugin;
        p.choisirRole (partieNappe);
        p.synchroniserPartie();
        const bool nappe = p.roleDeLaPiste() == partieNappe;
        p.choisirRole (partieBatterie);
        p.synchroniserPartie();
        const bool batterie = p.roleDeLaPiste() == partieBatterie && b.plugin->apvts.getRawParameterValue ("nappe")->load() < 0.5f;
        p.choisirRole (partieNappe);
        p.synchroniserPartie();
        const bool retour = p.roleDeLaPiste() == partieNappe && b.plugin->apvts.getRawParameterValue ("batterie")->load() < 0.5f;
        b.regler ("partie", 3.0f); // le device Max regle "partie" seul
        const bool melodie = p.roleDeLaPiste() == partieMelodie;
        b.regler ("nappe", 1.0f); // le device Max allume "nappe"
        const bool encore = p.roleDeLaPiste() == partieNappe;
        verifier (nappe && batterie && retour && melodie && encore, "etape AN : Nappe et Batterie s'excluent ; partie qui bouge eteint la nappe",
                  juce::String ((int) nappe) + juce::String ((int) batterie) + juce::String ((int) retour) + juce::String ((int) melodie) + juce::String ((int) encore));
    }
    // La table : la nappe toujours composee, 4 voix ouvertes, dans le registre, tenue (des notes plus longues qu'une case).
    {
        const auto& base = compost_plugin::baseEmbarquee();
        Reglages r;
        r.accords = 4;
        auto t = std::make_unique<Table>();
        std::string e;
        const bool ok = composerTable (base, r, *t, e);
        bool registre = t->nbNappe > 0, longues = false;
        int attaquesCase0 = 0;
        for (int i = 0; i < t->nbNappe; ++i)
        {
            registre = registre && t->nappe[i].hauteur >= 43 && t->nappe[i].hauteur <= 88;
            longues = longues || t->nappe[i].fin - t->nappe[i].debut > 1.01f;
            attaquesCase0 += t->nappe[i].debut < 0.01f ? 1 : 0;
        }
        r.nappeMotif = 1; // par accord
        auto u = std::make_unique<Table>();
        composerTable (base, r, *u, e);
        verifier (ok && registre && longues && attaquesCase0 == 4 && u->nbNappe == 4 * 4 && t->nbNappe < u->nbNappe,
                  "etape AN : nappe dans la table (4 voix, registre, notes communes liees ; Par accord : 4 x 4 attaques)",
                  juce::String (t->nbNappe) + " / " + juce::String (u->nbNappe) + " " + juce::String (e));
    }
    // La lecture : un pupitre... ici un chef qui joue la Nappe (son role), canal 5 seul ; puis Tous les roles avec la nappe
    // muette ; blocs de 512 et 97 : memes notes ; aucune allocation.
    {
        const auto jouer = [] (int tailleBloc, bool tous, bool muette)
        {
            auto b = std::make_unique<Banc> (tailleBloc);
            b->quatreVoix = false;
            if (tous)
                b->regler ("sortie", 1.0f);
            else
                b->plugin->choisirRole (partieNappe);
            b->plugin->synchroniserPartie();
            if (muette)
                b->regler ("muet_nappe", 1.0f);
            b->plugin->chef().attendre (20000);
            b->secondes (8.0);
            return b;
        };
        const long allocs = sonde::compte.load();
        const auto a = jouer (512, false, false);
        const long nAlloc = sonde::compte.load() - allocs;
        const auto c = jouer (97, false, false);
        int autres = 0;
        for (const auto& e : a->evenements)
            autres += e.canal != canalNappe ? 1 : 0;
        const auto n512 = notesOn (*a, canalNappe), n97 = notesOn (*c, canalNappe);
        verifier (n512.size() >= 4 && autres == 0, "etape AN : la piste Nappe joue sur le canal 5 seul", juce::String (static_cast<int> (n512.size())) + " notes, " + juce::String (autres) + " ailleurs");
        const auto jusqua = std::min (a->total, c->total) - 2048;
        Notes x, y;
        for (const auto& v : n512)
            if (v.first < jusqua)
                x.push_back (v);
        for (const auto& v : n97)
            if (v.first < jusqua)
                y.push_back (v);
        verifier (! x.empty() && x == y, "etape AN : memes notes de nappe aux memes echantillons, blocs de 512 et de 97");
        // Chaque note-on a son note-off (aucune note pendue a l'arret).
        int ouvertes = 0;
        for (const auto& e : a->evenements)
            ouvertes += e.canal == canalNappe ? (e.on ? 1 : -1) : 0;
        a->tete.lecture = false;
        a->secondes (0.5);
        int apres = 0;
        for (const auto& e : a->evenements)
            apres += e.canal == canalNappe ? (e.on ? 1 : -1) : 0;
        verifier (apres == 0, "etape AN : a l'arret, toutes les notes de la nappe s'eteignent", juce::String (ouvertes) + " -> " + juce::String (apres));
       #if COMPOST_SONDE
        verifier (nAlloc == 0, "etape AN : aucune allocation dans processBlock avec la nappe", juce::String (nAlloc));
       #endif
        juce::ignoreUnused (nAlloc);
        const auto t = jouer (512, true, false);
        const auto m = jouer (512, true, true);
        verifier (! notesOn (*t, canalNappe).empty() && notesOn (*m, canalNappe).empty() && ! notesOn (*m, 2).empty(),
                  "etape AN : Tous les roles joue la nappe au canal 5 ; muette, elle se tait et les accords jouent");
        // Le clip de la nappe : ses notes, comme la table.
        const auto clip = a->plugin->ecrireClip (PluginProcessor::roleNappe);
        int notesClip = 0;
        {
            juce::MidiFile f;
            juce::FileInputStream in (clip);
            if (in.openedOk() && f.readFrom (in) && f.getNumTracks() > 0)
                for (const auto* e : *f.getTrack (0))
                    notesClip += e->message.isNoteOn() ? 1 : 0;
        }
        const bool nomClip = clip.getFileName().startsWith ("Compost-Nappe");
        clip.deleteFile();
        const auto tableA = a->plugin->tableVue();
        verifier (notesClip == tableA.nbNappe && nomClip, "etape AN : le clip de la nappe porte ses notes", juce::String (notesClip) + " / " + juce::String (tableA.nbNappe));
    }
    // L'interface : la portee Nappe sous les Accords, sa colonne de motif, ses reglages en facade. Captures.
    {
        Banc b;
        auto& p = *b.plugin;
        b.regler ("accords", 4.0f);
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        bool ok = false;
        juce::String detail;
        if (auto* editeur = dynamic_cast<PluginEditor*> (ed.get()))
        {
            p.rafraichirTableAffichee();
            p.afficherRole (partieNappe);
            editeur->adapter();
            editeur->resized();
            (void) ed->createComponentSnapshot (ed->getLocalBounds());
            bool visibles = true;
            for (int k = 0; k < 4; ++k)
            {
                auto& x = editeur->reglageNappe (k);
                visibles = visibles && x.isVisible() && editeur->contenuInterne().getLocalBounds().contains (editeur->contenuInterne().getLocalArea (&x, x.getLocalBounds())) && ! x.getBounds().isEmpty();
            }
            const auto geo = editeur->cycleInterne().geometrie (p.tableAffichee());
            const bool portee = geo.rangeeDe (partieNappe) != nullptr && geo.rangeeDe (partieAccords) != nullptr
                                && geo.rangeeDe (partieNappe)->zone.getY() > geo.rangeeDe (partieAccords)->zone.getY();
            ecrire (*ed, "compost-an-chef-nappe-100.png", 2.0f);
            editeur->choisirEchelle (0.75f);
            ecrire (*ed, "compost-an-chef-nappe-75.png", 2.0f);
            editeur->choisirEchelle (1.5f);
            ecrire (*ed, "compost-an-chef-nappe-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
            ok = visibles && portee;
            detail << (int) visibles << (int) portee;
            p.editorBeingDeleted (ed.get());
        }
        verifier (ok, "etape AN : portee Nappe sous les Accords, motif, voix, ouverture et place visibles", detail);
    }
}

void etapeAO()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    // Les reglages : en fin de liste, "contrechant" au 106e (le device Max parle par rang), suivis par les pupitres, hors
    // des emplacements, sauves et relus.
    {
        PluginProcessor p;
        const auto& params = p.getParameters();
        const auto idDe = [&] (int rang)
        {
            auto* r = dynamic_cast<juce::RangedAudioParameter*> (params[rang]);
            return r != nullptr ? r->getParameterID() : juce::String();
        };
        const bool rangs = params.size() == 125 /* etape DB : + 4 ; les quatre phrases : + 4 */ && idDe (99) == "nappe" // etape BH : + accordage et micro_sortie apres && idDe (104) == "nappe_place" && idDe (105) == "contrechant"
                           && idDe (106) == "muet_contrechant" && idDe (107) == "contrechant_jeu" && idDe (108) == "contrechant_place"
                           && idDe (109) == "contrechant_contraire";
        bool hors = true;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            hors = hors && ! juce::String (PluginProcessor::idsEmplacement[k]).startsWith ("contrechant");
        int r[PluginProcessor::reglagesParRoleMax] {};
        const int n = PluginProcessor::reglagesDuRole (partieContrechant, r);
        bool suivis = n == 4 && std::string (PluginProcessor::idsRoles[r[3]]) == "phrase_contrechant";
        for (int i = 0; i < 3; ++i)
            suivis = suivis && juce::String (PluginProcessor::idsRoles[r[i]]).startsWith ("contrechant_");
        const auto defauts = p.reglagesParametres();
        const bool neufs = defauts.contrechantJeu == 1 && defauts.contrechantPlace == 0 && defauts.contrechantContraire == 60
                           && p.roleDeLaPiste() == partieAccords && std::string (PluginProcessor::idsMuets[partieContrechant]) == "muet_contrechant"
                           && PluginProcessor::nomsDesRolesPiste().size() == nbRoles;
        p.apvts.getParameter ("contrechant_jeu")->setValueNotifyingHost (1.0f); // Reponse
        p.apvts.getParameter ("contrechant_place")->setValueNotifyingHost (1.0f);
        p.choisirRole (partieContrechant);
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto relus = q.reglagesParametres();
        const auto patch = juce::File (COMPOST_TESTS).getSiblingFile ("m4l").getChildFile ("Compost.maxpat").loadFileAsString();
        verifier (rangs && hors && suivis && neufs && relus.contrechantJeu == 2 && relus.contrechantPlace == 1
                      && q.roleDeLaPiste() == partieContrechant && patch.contains ("pak 106 0.") && patch.contains ("Contrechant"),
                  "etape AO : cinq reglages en fin de liste (contrechant au 106e), defauts, suivis, hors emplacements, sauves et relus, device Max",
                  juce::String (params.size()) + " " + juce::String ((int) rangs) + juce::String ((int) hors) + juce::String ((int) suivis) + juce::String ((int) neufs));
    }
    // Le role joue : Batterie, Nappe, Contrechant s'excluent ; "partie" qui bouge seul (device Max) eteint le contrechant.
    {
        Banc b;
        auto& p = *b.plugin;
        p.choisirRole (partieContrechant);
        p.synchroniserPartie();
        const bool contre = p.roleDeLaPiste() == partieContrechant;
        p.choisirRole (partieNappe);
        p.synchroniserPartie();
        const bool nappe = p.roleDeLaPiste() == partieNappe && p.apvts.getRawParameterValue ("contrechant")->load() < 0.5f;
        b.regler ("contrechant", 1.0f); // le device Max allume "contrechant" : il eteint la nappe
        const bool retour = p.roleDeLaPiste() == partieContrechant && p.apvts.getRawParameterValue ("nappe")->load() < 0.5f;
        b.regler ("batterie", 1.0f);
        const bool batterie = p.roleDeLaPiste() == partieBatterie && p.apvts.getRawParameterValue ("contrechant")->load() < 0.5f;
        b.regler ("contrechant", 1.0f);
        b.regler ("partie", 3.0f); // le device Max regle "partie" seul
        const bool melodie = p.roleDeLaPiste() == partieMelodie && p.apvts.getRawParameterValue ("contrechant")->load() < 0.5f;
        verifier (contre && nappe && retour && batterie && melodie, "etape AO : Batterie, Nappe et Contrechant s'excluent ; partie qui bouge eteint le contrechant",
                  juce::String ((int) contre) + juce::String ((int) nappe) + juce::String ((int) retour) + juce::String ((int) batterie) + juce::String ((int) melodie));
    }
    // La table : le contrechant toujours compose avec la melodie ; une note a la fois, sous la melodie (Dessous) ; Notes
    // longues : une attaque par accord au plus ; Dessus : au-dessus de la melodie.
    {
        const auto& base = compost_plugin::baseEmbarquee();
        Reglages r;
        r.accords = 4;
        auto t = std::make_unique<Table>();
        std::string e;
        const bool ok = composerTable (base, r, *t, e);
        const auto sonne = [] (const NoteLigne* l, int n, float d)
        {
            int h = -1;
            for (int i = 0; i < n; ++i)
                if (l[i].debut <= d + 1.0e-4f && d < l[i].fin - 1.0e-4f)
                    h = l[i].hauteur;
            return h;
        };
        const auto cote = [&] (const Table& x, bool dessous)
        {
            bool bon = x.nbContrechant > 0;
            for (int i = 0; i < x.nbContrechant; ++i)
            {
                const int m = sonne (x.melodie, x.nbMelodie, x.contrechant[i].debut);
                if (m >= 0)
                    bon = bon && (dessous ? x.contrechant[i].hauteur < m : x.contrechant[i].hauteur > m);
                if (i > 0)
                    bon = bon && x.contrechant[i].debut >= x.contrechant[i - 1].fin - 1.0e-4f;
            }
            return bon;
        };
        r.contrechantJeu = 0; // notes longues
        auto u = std::make_unique<Table>();
        composerTable (base, r, *u, e);
        bool parAccord = u->nbContrechant > 0;
        for (int i = 0; i < u->nbContrechant; ++i)
            parAccord = parAccord && std::abs (u->contrechant[i].debut - std::round (u->contrechant[i].debut)) < 1.0e-3f;
        r.contrechantJeu = 1;
        r.contrechantPlace = 1; // dessus
        auto d = std::make_unique<Table>();
        composerTable (base, r, *d, e);
        verifier (ok && cote (*t, true) && parAccord && u->nbContrechant <= u->cases && cote (*d, false),
                  "etape AO : contrechant dans la table (une note a la fois, sous la melodie ; Notes longues : une par accord ; Dessus : au-dessus)",
                  juce::String (t->nbContrechant) + " / " + juce::String (u->nbContrechant) + " / " + juce::String (d->nbContrechant) + " " + juce::String (e));
    }
    // La lecture : un chef qui joue le Contrechant, canal 6 seul ; blocs de 512 et 97 : memes notes ; aucune allocation ;
    // Tous les roles et muet ; clip.
    {
        const auto jouer = [] (int tailleBloc, bool tous, bool muet)
        {
            auto b = std::make_unique<Banc> (tailleBloc);
            b->quatreVoix = false;
            if (tous)
                b->regler ("sortie", 1.0f);
            else
                b->plugin->choisirRole (partieContrechant);
            b->plugin->synchroniserPartie();
            if (muet)
                b->regler ("muet_contrechant", 1.0f);
            b->plugin->chef().attendre (20000);
            b->secondes (8.0);
            return b;
        };
        const long allocs = sonde::compte.load();
        const auto a = jouer (512, false, false);
        const long nAlloc = sonde::compte.load() - allocs;
        const auto c = jouer (97, false, false);
        int autres = 0;
        for (const auto& e : a->evenements)
            autres += e.canal != canalContrechant ? 1 : 0;
        const auto n512 = notesOn (*a, canalContrechant), n97 = notesOn (*c, canalContrechant);
        verifier (n512.size() >= 2 && autres == 0, "etape AO : la piste Contrechant joue sur le canal 6 seul",
                  juce::String (static_cast<int> (n512.size())) + " notes, " + juce::String (autres) + " ailleurs");
        const auto jusqua = std::min (a->total, c->total) - 2048;
        Notes x, y;
        for (const auto& v : n512)
            if (v.first < jusqua)
                x.push_back (v);
        for (const auto& v : n97)
            if (v.first < jusqua)
                y.push_back (v);
        verifier (! x.empty() && x == y, "etape AO : memes notes de contrechant aux memes echantillons, blocs de 512 et de 97");
        a->tete.lecture = false;
        a->secondes (0.5);
        int apres = 0;
        for (const auto& e : a->evenements)
            apres += e.canal == canalContrechant ? (e.on ? 1 : -1) : 0;
        verifier (apres == 0, "etape AO : a l'arret, aucune note de contrechant pendue", juce::String (apres));
       #if COMPOST_SONDE
        verifier (nAlloc == 0, "etape AO : aucune allocation dans processBlock avec le contrechant", juce::String (nAlloc));
       #endif
        juce::ignoreUnused (nAlloc);
        const auto t = jouer (512, true, false);
        const auto m = jouer (512, true, true);
        verifier (! notesOn (*t, canalContrechant).empty() && notesOn (*m, canalContrechant).empty() && ! notesOn (*m, 4).empty(),
                  "etape AO : Tous les roles joue le contrechant au canal 6 ; muet, il se tait et la melodie joue");
        const auto clip = a->plugin->ecrireClip (PluginProcessor::roleContrechant);
        int notesClip = 0;
        {
            juce::MidiFile f;
            juce::FileInputStream in (clip);
            if (in.openedOk() && f.readFrom (in) && f.getNumTracks() > 0)
                for (const auto* e : *f.getTrack (0))
                    notesClip += e->message.isNoteOn() ? 1 : 0;
        }
        const bool nomClip = clip.getFileName().startsWith ("Compost-Contrechant");
        clip.deleteFile();
        const auto tableA = a->plugin->tableVue();
        verifier (notesClip == tableA.nbContrechant && nomClip, "etape AO : le clip du contrechant porte ses notes",
                  juce::String (notesClip) + " / " + juce::String (tableA.nbContrechant));
    }
    // L'interface : la portee Contrechant sous la Melodie, sa colonne de jeu, ses reglages en facade. Captures.
    {
        Banc b;
        auto& p = *b.plugin;
        b.regler ("accords", 4.0f);
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        bool ok = false;
        juce::String detail;
        if (auto* editeur = dynamic_cast<PluginEditor*> (ed.get()))
        {
            p.rafraichirTableAffichee();
            p.afficherRole (partieContrechant);
            editeur->adapter();
            editeur->resized();
            (void) ed->createComponentSnapshot (ed->getLocalBounds());
            bool visibles = true;
            for (int k = 0; k < 3; ++k)
            {
                auto& x = editeur->reglageContrechant (k);
                visibles = visibles && x.isVisible() && editeur->contenuInterne().getLocalBounds().contains (editeur->contenuInterne().getLocalArea (&x, x.getLocalBounds())) && ! x.getBounds().isEmpty();
            }
            const auto geo = editeur->cycleInterne().geometrie (p.tableAffichee());
            const bool portee = geo.rangeeDe (partieContrechant) != nullptr && geo.rangeeDe (partieMelodie) != nullptr
                                && geo.rangeeDe (partieContrechant)->zone.getY() > geo.rangeeDe (partieMelodie)->zone.getY();
            ecrire (*ed, "compost-ao-chef-contrechant-100.png", 2.0f);
            editeur->choisirEchelle (0.75f);
            ecrire (*ed, "compost-ao-chef-contrechant-75.png", 2.0f);
            editeur->choisirEchelle (1.5f);
            ecrire (*ed, "compost-ao-chef-contrechant-150.png", 1.0f);
            editeur->choisirEchelle (1.0f);
            ok = visibles && portee;
            detail << (int) visibles << (int) portee;
            p.editorBeingDeleted (ed.get());
        }
        verifier (ok, "etape AO : portee Contrechant sous la Melodie, jeu, place et contraire visibles", detail);
    }
}

//==============================================================================
// Etape BA1 (CHAINE-7.md ; PALIER-5.md 8, annotations de Fx) : en-tete d'une ligne (Chef | Pupitre et sa bulle, Joue avec
// "Tous les roles", Changements, Taille, Ecoute, Preferences), intitules centres au-dessus, curseurs a cases, menus en
// colonnes au-dela de 10 choix, macros (page Libre, noms sous les potards, repli, fleche de retour), mode Assigner.
void etapeBA1()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto norme = [] (PluginProcessor& p, const char* id) { return p.apvts.getParameter (id)->getValue(); };

    // Menus : une seule colonne jusqu'a 10 choix, puis une colonne par dizaine (6 au plus).
    verifier (LookCompost::colonnesPour (7) == 1 && LookCompost::colonnesPour (10) == 1 && LookCompost::colonnesPour (11) == 2
                  && LookCompost::colonnesPour (39) == 4 && LookCompost::colonnesPour (200) == 6,
              "etape BA1 : menus en colonnes au-dela de 10 choix");

    auto chef = std::make_unique<Banc>();
    auto& p = *chef->plugin;
    p.chef().attendre (20000);
    Banc pupitre;
    pupitre.regler ("mode", 1.0f);
    pupitre.regler ("partie", static_cast<float> (partieMelodie));
    for (int i = 0; i < 3; ++i)
    {
        p.synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
    if (editeur == nullptr)
    {
        verifier (false, "etape BA1 : editeur");
        return;
    }
    editeur->adapter();
    auto& liste = editeur->listeProgressions();
    const auto fin = juce::Time::getMillisecondCounter() + 30000;
    while (juce::Time::getMillisecondCounter() < fin && ! (liste.relever() && liste.nbLignes() > 0))
        juce::Thread::sleep (10);
    const int haut = droz::ui::metrics::header;

    // En-tete d'une ligne : tout tient dans les 44 points de l'en-tete, a la meme hauteur ; Chef | Pupitre et Changements
    // en cases ; la roue a droite ; rien d'autre au-dessus des macros (plus de second bandeau).
    {
        auto& mode = editeur->cransMode();
        auto& ch = editeur->cransRedemarrage();
        auto& ta = editeur->menuTaille(); // etape CB (R2) : un menu
        juce::Component* enTete[] = { &mode, &editeur->menuJoue(), &ch, &ta, &editeur->curseurEcoute(), &editeur->boutonPreferences() };
        bool ok = mode.compact && ch.compact && ch.options[0] == "Direct" && mode.options.size() == 2;
        for (auto* x : enTete)
            ok = ok && x->isVisible() && x->getBottom() <= haut && x->getHeight() == droz::ui::metrics::row && x->getY() == enTete[0]->getY();
        ok = ok && mode.getRight() < editeur->menuJoue().getX() && editeur->menuJoue().getRight() < PluginEditor::largeurBase / 2 - 50
             && ch.getX() > PluginEditor::largeurBase / 2 + 50 && ch.getRight() < ta.getX() && ta.getRight() < editeur->curseurEcoute().getX()
             && editeur->curseurEcoute().getRight() < editeur->boutonPreferences().getX()
             && editeur->bandeMacros().getY() < haut + 2 * droz::ui::metrics::margin && editeur->bandeMacros().getHeight() == BandeMacros::hauteur;
        // Les options tiennent dans leurs cases (aucune coupee).
        ok = ok && mode.getWidth() >= mode.largeurCompacte() && ch.getWidth() >= ch.largeurCompacte()
             && ta.getWidth() >= juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), "200 %")) + 20;
        verifier (ok, "etape BA1 : en-tete d'une ligne (Instance, Joue ; Changements, Taille, Ecoute, Preferences), meme hauteur, cases entieres");
    }

    // Joue : les roles, puis "Tous les roles" (reglage sortie) ; choisir un role remet sortie a "son role".
    {
        auto& joue = editeur->menuJoue();
        bool ok = joue.getItemText (joue.getNumItems() - 1) == juce::String::fromUTF8 ("Tous les rôles")
                  && joue.indexOfItemId (PluginEditor::idTousLesRoles) == joue.getNumItems() - 1;
        joue.setSelectedId (PluginEditor::idTousLesRoles, juce::sendNotificationSync);
        ok = ok && norme (p, "sortie") > 0.5f;
        editeur->releverJoue();
        ok = ok && joue.getSelectedId() == PluginEditor::idTousLesRoles;
        joue.setSelectedId (partieBasse + 1, juce::sendNotificationSync);
        ok = ok && norme (p, "sortie") < 0.5f && p.roleDeLaPiste() == partieBasse;
        joue.setSelectedId (partieAccords + 1, juce::sendNotificationSync);
        ok = ok && p.roleDeLaPiste() == partieAccords;
        verifier (ok, "etape BA1 : menu Joue avec Tous les roles (le reglage sortie), un role le remet a son role");
    }

    // Preferences : la roue ouvre un panneau flottant sous elle (Assigner, Port MIDI, Chiffrage, Critique, Croches,
    // Groove), par-dessus la page ; un clic ailleurs le ferme. Rien ne bouge en dessous.
    {
        auto& panneau = editeur->panneauPreferences();
        const auto avant = editeur->bandeMacros().getBounds();
        bool ok = ! panneau.isVisible();
        editeur->boutonPreferences().onClick();
        ok = ok && panneau.isVisible() && panneau.getY() >= editeur->boutonPreferences().getBottom()
             && panneau.getRight() == editeur->boutonPreferences().getRight() && editeur->boutonAssigner().getParentComponent() == &panneau
             && panneau.getNumChildComponents() == 9 && // etape DG : Croches et Groove sont sur la ligne Morceau
              editeur->bandeMacros().getBounds() == avant; // etape BA2 : + Partition ; etape BG : + OSC et son adresse ; etape BH : + Accordage et Sortie micro-tonale
        for (auto* x : panneau.getChildren())
            ok = ok && x->isVisible() && panneau.getLocalBounds().contains (x->getBounds());
        ecrire (*ed, "compost-ba1-preferences-100.png", 2.0f);
        editeur->ouvrirPreferences (false);
        ok = ok && ! panneau.isVisible();
        verifier (ok, "etape BA1 : Preferences en panneau flottant, sans rien pousser", juce::String (panneau.getNumChildComponents()));
    }

    // Macros : une instance neuve est sur la page Libre ; 8 potards, "Macro 1" a "Macro 8".
    {
        auto& bande = editeur->bandeMacros();
        auto& m = p.lesMacros();
        m.choisirPage (Macros::pageLibre);
        bande.actualiser();
        bool ok = m.nomDe (0) == "Macro 1" && bande.potard (7).isVisible() && bande.boutonAnnuler().isVisible()
                  && bande.boutonAnnuler().getX() > bande.boutonDe().getRight() && bande.potard (3).getRight() < bande.boutonDe().getX()
                  && bande.potard (4).getX() > bande.boutonAnnuler().getRight(); // etape EA : quatre de chaque cote
        const auto sous = bande.macroSous (bande.potard (2).getBounds().getCentre().translated (36, 0)); // etape BA4 : a droite
        ok = ok && sous == 2;
        verifier (ok, "etape BA1 : macros (page Libre, Macro 1 a 8, nom a cote du potard, fleche de retour)");
    }

    // Mode Assigner : page Libre, la Macro 1 apprend ; un geste sur un reglage la lui donne (elle prend son nom), la
    // Macro 2 apprend ensuite ; Termine arrete.
    {
        auto& m = p.lesMacros();
        m.choisirPage (0);
        editeur->assigner (true);
        bool ok = editeur->assignerActif() && m.page() == Macros::pageLibre && m.apprentissage() == 0
                  && editeur->bandeMacros().getY() < haut + 2 * droz::ui::metrics::margin // etape EA : la consigne est au pied de la page
                  && editeur->boutonTermine().isVisible() && editeur->boutonTermine().getY() >= editeur->selecteurOuvert().getBottom();
        for (int r = 0; r < nbRoles; ++r) // etape DG : les huit lignes restent
            ok = ok && editeur->glisseDuRole (r).isVisible();
        ecrire (*ed, "compost-ba1-assigner.png", 2.0f);
        auto* x = p.apvts.getParameter ("arpege_gate");
        x->beginChangeGesture();
        x->setValueNotifyingHost (x->getValue());
        x->endChangeGesture();
        m.suivre();
        editeur->suivreAssignerPourTests();
        ok = ok && m.macro (0).cibles.size() == 1 && m.nomDe (0) == x->getName (64) && m.apprentissage() == 1
             && editeur->texteAssigner().contains ("Macro 2");
        editeur->assigner (false);
        ok = ok && ! editeur->assignerActif() && m.apprentissage() < 0;
        m.retirer (0, 0);
        verifier (ok, "etape BA1 : mode Assigner (page Libre, la macro libre apprend et prend le nom du reglage, Termine)");
    }

    // Captures du chef a 75, 100 et 150 % ; Taille : la case du palier allumee, aucune a 75 % (au coin).
    {
        editeur->choisirEchelle (0.75f);
        editeur->releverTaille();
        // Etape CB (R2) : un menu de huit paliers (75 % en est un) ; entre deux paliers, le pourcentage sans choix.
        bool ok = editeur->menuTaille().getSelectedId() == 3;
        ecrire (*ed, "compost-ba1-chef-75.png", 1.0f);
        editeur->choisirEchelle (0.8f);
        editeur->releverTaille();
        ok = ok && editeur->menuTaille().getSelectedId() == 0 && editeur->menuTaille().getText() == "80 %";
        editeur->choisirEchelle (1.0f);
        editeur->releverTaille();
        ok = ok && editeur->menuTaille().getSelectedId() == PluginEditor::palierCent + 1;
        ecrire (*ed, "compost-ba1-chef-100.png", 2.0f);
        editeur->choisirEchelle (1.5f);
        editeur->releverTaille();
        ok = ok && editeur->menuTaille().getSelectedId() == 7;
        ecrire (*ed, "compost-ba1-chef-150.png", 1.0f);
        editeur->menuTaille().setSelectedId (2, juce::sendNotificationSync); // 67 % par le menu
        ok = ok && std::abs (editeur->echelle() - 0.67f) < 0.01f;
        editeur->choisirEchelle (1.0f);
        verifier (ok, "etape CB : Taille en menu (50, 67, 75, 85, 100, 125, 150, 200 %), le pourcentage entre deux paliers");
    }
    p.editorBeingDeleted (ed.get());
    ed.reset();

    // Le pupitre : le meme en-tete (sans Croches ni Groove dans ses Preferences). Quelques blocs : il voit le chef.
    for (int i = 0; i < 20; ++i)
    {
        chef->bloc();
        pupitre.bloc();
        p.synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
    }
    {
        std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
        auto* e = dynamic_cast<PluginEditor*> (edP.get());
        bool ok = e != nullptr;
        if (e != nullptr)
        {
            e->adapter();
            e->ouvrirPreferences (true);
            int visibles = 0;
            for (auto* x : e->panneauPreferences().getChildren())
                visibles += x->isVisible() ? 1 : 0;
            ok = e->cransMode().isVisible() && e->cransMode().choisie() == 1 && e->cransRedemarrage().getBottom() <= haut && visibles == 8; // etape BG : + OSC et son adresse ; etape BH : + Sortie micro-tonale
            e->ouvrirPreferences (false);
            for (const float k : { 0.75f, 1.0f, 1.5f })
            {
                e->choisirEchelle (k);
                e->adapter();
                ecrire (*edP, k < 0.8f ? "compost-ba1-pupitre-75.png" : (k < 1.2f ? "compost-ba1-pupitre-100.png" : "compost-ba1-pupitre-150.png"),
                        k < 1.2f && k > 0.8f ? 2.0f : 1.0f);
            }
            e->choisirEchelle (1.0f);
        }
        verifier (ok, "etape BA1 : pupitre, meme en-tete, Preferences sans Croches ni Groove");
        pupitre.plugin->editorBeingDeleted (edP.get());
        edP.reset();
    }
}


//==============================================================================
// Etape BA2 (CHAINE-7.md ; PALIER-5.md 8) : partition classique (figures, hampes, ligatures, cle, armure, chiffre de
// mesure), voix par registre et en couleur, voix seule en grand, M / S, croix a gauche, Clip au bout de la portee, fond
// Noir ou Papier.
void etapeBA2()
{
    using namespace compost_plugin;
    namespace pt = compost_plugin::portee;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto dessiner = [] (juce::Component& c) { juce::ignoreUnused (c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f)); };

    // Les figures : la plus proche de la duree, pointees comprises.
    {
        const auto v = [] (float n) { return pt::valeurDe (n); };
        const bool ok = v (4.0f).figure == pt::Figure::ronde && v (8.0f).figure == pt::Figure::ronde && v (2.0f).figure == pt::Figure::blanche
                        && v (3.0f).figure == pt::Figure::blanche && v (3.0f).pointee && v (1.0f).figure == pt::Figure::noire && ! v (1.0f).pointee
                        && v (1.5f).pointee && v (0.5f).figure == pt::Figure::croche && v (0.25f).figure == pt::Figure::doubleCroche
                        && v (0.1f).figure == pt::Figure::doubleCroche && pt::crochets (pt::Figure::croche) == 1 && ! pt::aHampe (pt::Figure::ronde);
        verifier (ok, "etape BA2 : figures de notes (ronde a double croche, pointees)");
    }

    // L'ordre par registre et les couleurs (une par voix, jamais l'orange).
    {
        bool ok = Cycle::ordre[0] == partieFx && Cycle::ordre[1] == partieMelodie && Cycle::ordre[2] == partieContrechant // etape DG : les FX en haut
                  && Cycle::ordre[3] == partieArpege && Cycle::ordre[4] == partieAccords && Cycle::ordre[5] == partieNappe
                  && Cycle::ordre[6] == partieBasse && Cycle::ordre[7] == partieBatterie;
        for (int a = 0; a < nbRoles; ++a)
        {
            ok = ok && Cycle::couleurVoix (a) != droz::ui::colours::accent;
            for (int b = a + 1; b < nbRoles; ++b)
                ok = ok && Cycle::couleurVoix (a) != Cycle::couleurVoix (b);
        }
        verifier (ok, "etape BA2 : voix par registre (melodie en haut, batterie en bas), sept couleurs distinctes, sans orange");
    }

    // Fond Papier : garde dans l'etat, absent = Noir.
    {
        PluginProcessor a;
        a.partitionPapier = true;
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        PluginProcessor b;
        b.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        PluginProcessor c;
        verifier (b.partitionPapier.load() && ! c.partitionPapier.load(), "etape BA2 : fond Papier garde dans l'etat, Noir par defaut");
    }

    auto chef = std::make_unique<Banc>();
    auto& p = *chef->plugin;
    p.chef().attendre (20000);
    Banc pupitre;
    pupitre.regler ("mode", 1.0f);
    pupitre.regler ("partie", static_cast<float> (partieBasse));
    for (int i = 0; i < 20; ++i)
    {
        chef->bloc();
        pupitre.bloc();
        p.synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
    if (editeur == nullptr)
    {
        verifier (false, "etape BA2 : editeur");
        return;
    }
    editeur->adapter();
    auto& cycle = editeur->cycleInterne();
    dessiner (*ed);
    const auto t = p.tableVue();

    // La partition : les sept voix, figures avec hampes et ligatures ; la croix a gauche du nom, M et S a droite, le Clip au
    // bout de chaque portee ; aucune tete de note hors de sa portee.
    {
        auto geo = cycle.geometrie (t);
        bool ok = geo.n == nbRoles && cycle.porteesDessinees == nbRoles && cycle.hampesDessinees > 0 && cycle.ligaturesDessinees > 0;
        for (int i = 0; i < geo.n; ++i)
        {
            const auto& r = geo.rangees[static_cast<size_t> (i)];
            const auto x = cycle.boutonRetirer (r.role).getBounds();
            const auto m = cycle.boutonMuet (r.role).getBounds();
            const auto s = cycle.boutonSolo (r.role).getBounds();
            const auto clip = editeur->clipDuRole (r.role).getBounds() - cycle.getPosition();
            const bool place = r.role == Cycle::ordre[i] && m.getRight() < s.getX() && s.getRight() < x.getX() && x.getRight() <= geo.xPortees; // etape DG : M, S, cadenas, x
            const bool auBout = editeur->clipDuRole (r.role).isVisible() && clip.getX() >= geo.zone.getRight()
                                && clip.getCentreY() >= r.zone.getY() && clip.getCentreY() <= r.zone.getBottom(); // dans la rangee, a droite des portees
            if (! place || ! auBout)
                std::printf ("    BA2 %d place %d clip %d (%s / zone %.0f)\n", r.role, (int) place, (int) auBout, clip.toString().toRawUTF8(), geo.zone.getRight());
            ok = ok && place && auBout;
        }
        for (const int role : { partieMelodie, partieAccords, partieBasse, partieArpege })
        {
            const auto* r = geo.rangeeDe (role);
            const auto mise = pt::miseSeule (geo.interligne, r->yDoCentral);
            for (const auto& n : cycle.ligne (role, t).notes)
                ok = ok && r->zone.contains (pt::boiteNoteJouee (geo.xCases, mise, n).getCentre().withX (r->zone.getCentreX()));
        }
        verifier (ok, "etape BA2 : sept portees par registre, hampes et ligatures, M S x au bout du nom, Clip au bout, notes dans leur portee",
                  juce::String (cycle.hampesDessinees) + " hampes, " + juce::String (cycle.ligaturesDessinees) + " ligatures");
        ecrire (*ed, "compost-ba2-chef-100.png", 2.0f);
        // Etape BA4 : batterie en notation standard, aucune tete qui en touche une autre ; mesures de la partition.
        const auto* rb = geo.rangeeDe (partieBatterie);
        verifier (rb != nullptr && cycle.batterieDessinee > 0 && cycle.chevauchementsBatterie == 0 && rb->ecart >= geo.interligne, // etape CB : a la hauteur des autres voix (6 avant)
                  "etape BA4 : batterie en notation standard, sans chevauchement",
                  juce::String (cycle.batterieDessinee) + " frappes, " + juce::String (cycle.chevauchementsBatterie) + " chevauchements");
        std::printf ("  MESURE etape BA4 : partition %d px, interligne %.2f, case %.0f px, batterie %.1f\n", cycle.getHeight(),
                     static_cast<double> (geo.interligne), static_cast<double> (geo.largeurCase), rb != nullptr ? static_cast<double> (rb->ecart) : 0.0);
    }

    // Voix seule en grand (chef) : double-clic sur le nom (etape DG) ; une autre : y passer ; de nouveau : tout deplier. La taille des signes ne
    // change pas au-dela de Cycle::interligneSeule points d'interligne (12, etape BA4).
    {
        const auto nomDe = [&] (int role)
        {
            const auto* r = cycle.geometrie (p.tableVue()).rangeeDe (role);
            return juce::Point<float> (r->zone.getX() + 60.0f, r->zone.getCentreY());
        };
        const auto cliquer = [&] (juce::Point<float> point)
        {
            const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), point, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      &cycle, &cycle, juce::Time::getCurrentTime(), point, juce::Time::getCurrentTime(), 2, false);
            cycle.mouseDoubleClick (e);
        };
        cliquer (nomDe (partieMelodie));
        dessiner (*ed);
        auto geo = cycle.geometrie (t);
        bool ok = cycle.voixSeule() == partieMelodie && cycle.porteesDessinees == 1 && cycle.porteesRepliees == nbRoles - 1
                  && geo.interligne <= Cycle::interligneSeule && p.roleAfficheVu() == partieMelodie;
        ecrire (*ed, "compost-ba2-chef-melodie-seule.png", 2.0f);
        // Une autre, repliee : un clic y passe ; un double-clic aussi (son premier clic l'ouvre, il ne la referme pas).
        const auto relacher = [&] (juce::Point<float> point, int clics)
        {
            const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), point, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      &cycle, &cycle, juce::Time::getCurrentTime(), point, juce::Time::getCurrentTime(), clics, false);
            cycle.mouseUp (e);
        };
        relacher (nomDe (partieArpege), 1);
        ok = ok && cycle.voixSeule() == partieArpege;
        const auto surBasse = nomDe (partieBasse);
        relacher (surBasse, 1);
        relacher (surBasse, 2);
        cliquer (surBasse);
        dessiner (*ed);
        ok = ok && cycle.voixSeule() == partieBasse && cycle.porteesDessinees == 1;
        // Entre les reglages de la ligne, un double-clic ne replie rien.
        relacher ({ 300.0f, nomDe (partieBasse).y - 20.0f }, 1);
        cliquer ({ 300.0f, nomDe (partieBasse).y - 20.0f });
        ok = ok && cycle.voixSeule() == partieBasse;
        cliquer (nomDe (partieBasse));
        dessiner (*ed);
        ok = ok && cycle.voixSeule() < 0 && cycle.porteesDessinees == nbRoles;
        verifier (ok, "etape BA2 : voix seule en grand (double-clic sur son nom), passer a une autre, de nouveau : tout deplier");
    }

    // S : la voix seule sonne (les autres posees en muet) ; reclic : toutes rejouent.
    {
        cycle.boutonSolo (partieBasse).onClick();
        bool ok = cycle.estSolo (partieBasse) && p.muet (partieAccords) && p.muet (partieMelodie) && ! p.muet (partieBasse);
        cycle.actualiser();
        ok = ok && cycle.boutonSolo (partieBasse).getToggleState();
        dessiner (*ed);
        ecrire (*ed, "compost-ba2-solo-basse.png", 2.0f);
        cycle.boutonSolo (partieBasse).onClick();
        for (int r = 0; r < nbRoles; ++r)
            ok = ok && ! p.muet (r);
        ok = ok && ! cycle.estSolo (partieBasse);
        verifier (ok, "etape BA2 : S (solo) par les muets, reclic : toutes rejouent");
    }

    // Fond Papier depuis les Preferences ; captures du chef a 75, 100 et 150 %.
    {
        auto& fond = editeur->cransFondPartition();
        fond.curseur.setValue (1.0, juce::dontSendNotification);
        fond.surChoix();
        bool ok = p.partitionPapier.load();
        dessiner (*ed);
        ecrire (*ed, "compost-ba2-chef-papier-100.png", 2.0f);
        fond.curseur.setValue (0.0, juce::dontSendNotification);
        fond.surChoix();
        ok = ok && ! p.partitionPapier.load();
        for (const float k : { 0.75f, 1.5f })
        {
            editeur->choisirEchelle (k);
            editeur->adapter();
            ecrire (*ed, k < 1.0f ? "compost-ba2-chef-75.png" : "compost-ba2-chef-150.png", 1.0f);
        }
        editeur->choisirEchelle (1.0f);
        verifier (ok, "etape BA2 : fond de partition Noir | Papier dans les Preferences");
    }
    p.editorBeingDeleted (ed.get());
    ed.reset();

    // Le pupitre : sa portee ouverte, en couleur, les autres repliees avec leur Clip.
    {
        std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
        auto* e = dynamic_cast<PluginEditor*> (edP.get());
        bool ok = e != nullptr;
        if (e != nullptr)
        {
            e->adapter();
            dessiner (*edP);
            auto& c = e->cycleInterne();
            ok = c.porteesDessinees == 1 && c.porteesRepliees >= 1 && e->clipDuRole (partieBasse).isVisible();
            for (const float k : { 0.75f, 1.0f, 1.5f })
            {
                e->choisirEchelle (k);
                e->adapter();
                ecrire (*edP, k < 0.8f ? "compost-ba2-pupitre-75.png" : (k < 1.2f ? "compost-ba2-pupitre-100.png" : "compost-ba2-pupitre-150.png"),
                        k < 1.2f && k > 0.8f ? 2.0f : 1.0f);
            }
            e->choisirEchelle (1.0f);
        }
        verifier (ok, "etape BA2 : pupitre, sa portee ouverte, les autres repliees, Clip au bout");
        pupitre.plugin->editorBeingDeleted (edP.get());
        edP.reset();
    }
}


void etapeBA3()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto dessiner = [] (juce::Component& c) { juce::ignoreUnused (c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f)); };

    // Ligne Morceau repliee : gardee dans l'etat, absente = depliee.
    {
        PluginProcessor a;
        a.morceauReplie = true;
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        PluginProcessor b;
        b.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        PluginProcessor c;
        verifier (b.morceauReplie.load() && ! c.morceauReplie.load(), "etape BA3 : ligne Morceau repliee gardee dans l'etat, depliee par defaut");
    }

    auto chef = std::make_unique<Banc>();
    auto& p = *chef->plugin;
    p.chef().attendre (20000);
    Banc pupitre;
    pupitre.regler ("mode", 1.0f);
    pupitre.regler ("partie", static_cast<float> (partieBasse));
    for (int i = 0; i < 20; ++i)
    {
        chef->bloc();
        pupitre.bloc();
        p.synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
    if (editeur == nullptr)
    {
        verifier (false, "etape BA3 : editeur");
        return;
    }
    auto& liste = editeur->listeProgressions();
    const auto fin = juce::Time::getMillisecondCounter() + 20000;
    while (! liste.relever() && juce::Time::getMillisecondCounter() < fin)
        juce::Thread::sleep (10);
    editeur->adapter();
    editeur->releverPresets();
    auto& cycle = editeur->cycleInterne();
    dessiner (*ed);
    const auto zone = [] (juce::Component& c) { return c.getBoundsInParent(); };

    // Ligne Morceau puis ligne Parties, intitules au-dessus ; la partition sur toute la largeur, la banque fermee.
    {
        const auto ton = zone (editeur->menuTonique()), mode = zone (editeur->menuGamme()), prog = zone (editeur->boutonProgression()),
                   pre = zone (editeur->curseurPresets()), de = zone (editeur->boutonDe()), forme = zone (editeur->menuForme()),
                   parts = zone (editeur->bandeParties()), ench = zone (editeur->boutonEnchainer());
        bool ok = ton.getY() == mode.getY() && ton.getY() == prog.getY() && pre.getBottom() <= ton.getY() && ton.getRight() < mode.getX()
                  && mode.getRight() < prog.getX() && prog.getRight() < de.getX() && pre.getCentreX() == PluginEditor::largeurBase / 2 // etape EB : sous le titre
                  && ton.getBottom() < forme.getY() && forme.getY() == parts.getY() && forme.getRight() < parts.getX()
                  && parts.getRight() < ench.getX() && forme.getBottom() < zone (cycle).getY()
                  && editeur->bandeParties().largeurVoulue() <= parts.getWidth()
                  && zone (cycle).getWidth() >= 1000 && ! editeur->banqueOuverte()
                  && editeur->boutonProgression().getButtonText().isNotEmpty() && ! editeur->curseurRang().isVisible();
        for (int i = 0; i < editeur->bandeParties().nbCases(); ++i) // chaque case a au moins la largeur de son nom
            ok = ok && editeur->bandeParties().zoneCase (i).getWidth() + 1 >= juce::roundToInt (editeur->bandeParties().largeurNaturelle (i));
        verifier (ok, "etape BA3 : ligne Morceau (tonalite, progression, presets, de) puis ligne Parties (forme a gauche, cases entieres, Enchainer), partition pleine largeur",
                  prog.toString() + " / " + parts.toString() + " v" + juce::String (editeur->bandeParties().largeurVoulue()) + " / " + zone (cycle).toString());
        ecrire (*ed, "compost-ba3-chef-100.png", 2.0f);
    }

    // Presets : etape CE2, le curseur devient la banque principale (un cran par preset principal) ; detail dans etapeCE2.
    {
        auto& pre = editeur->curseurPresets();
        verifier (juce::roundToInt (pre.getMaximum()) == static_cast<int> (PluginProcessor::banquePrincipale().size())
                      && editeur->textePresets().contains (" / "),
                  "etape BA3 : Presets en crans (etape CE2 : un par preset principal, \"n / N\")", editeur->textePresets());
    }

    // La banque en panneau flottant : ouverte par Progression, par-dessus la partition, styles en pastilles, liste d'une
    // ligne par grille ; fermee, la partition n'a pas bouge.
    {
        const auto avant = zone (cycle);
        editeur->boutonProgression().onClick();
        const auto banque = zone (editeur->panneauBanque());
        bool ok = editeur->banqueOuverte() && zone (cycle).contains (banque) && zone (cycle) == avant
                  && liste.getHeight() >= 180 && ListeProgressions::hauteurLigne == 24
                  && editeur->listeProgressions().menuFamille().getItemText (0).startsWith ("Fonctions");
        for (int k = 0; k < nbStylesPeses; ++k)
            ok = ok && editeur->etiquetteStyle (k).getBounds().getRight() <= editeur->panneauBanque().getWidth()
                 && editeur->etiquetteStyle (k).getWidth() >= static_cast<Pastille&> (editeur->etiquetteStyle (k)).largeurVoulue();
        dessiner (*ed);
        ecrire (*ed, "compost-ba3-banque.png", 2.0f);
        editeur->boutonProgression().onClick();
        ok = ok && ! editeur->banqueOuverte();
        verifier (ok, "etape BA3 : banque flottante (Progression l'ouvre et la ferme), pastilles de style, liste compacte", banque.toString());
    }

    // La case : etape BA3 en panneau flottant sous son chiffrage ; etape CC (R7) dans la rangee du haut du selecteur, rien
    // sur la partition. Rien ne bouge ; fermer cache la duree et le motif. La palette toujours la.
    {
        const auto avant = zone (cycle), sel = zone (editeur->selecteurOuvert());
        editeur->ouvrirSelecteur (1);
        auto& s = editeur->selecteurOuvert();
        auto& panneau = s.panneauCase();
        bool ok = ! panneau.isVisible() && zone (cycle) == avant && zone (s) == sel && s.menuDuree().isVisible()
                  && s.menuDuree().getParentComponent() == &s && s.nbDuMode() == 7 && Selecteur::hauteur == 44
                  && (s.nbSuggestions() == 0 || s.boutonSuggestion (0)->getParentComponent() == &s);
        dessiner (*ed);
        ecrire (*ed, "compost-ba3-case.png", 2.0f);
        s.fermer();
        ok = ok && ! panneau.isVisible() && ! s.menuDuree().isVisible() && s.isVisible();
        verifier (ok, "etapes BA3 et CC : reglages de la case dans le selecteur (rien sur la partition), palette toujours la",
                  panneau.getBounds().toString());
    }

    // Bandeau des voix : curseurs crantes dans la couleur de la voix, menus abreges, tous a la meme largeur.
    {
        bool ok = true;
        const int largeur = editeur->menuDuRole (Cycle::ordre[0]).getWidth();
        for (const int r : Cycle::ordre)
        {
            ok = ok && editeur->glisseDuRole (r).getProperties().contains ("voix") && editeur->menuDuRole (r).getProperties().contains ("abrege")
                 && editeur->menuDuRole (r).getWidth() == largeur && editeur->menuDuRole (r).isVisible() && editeur->glisseDuRole (r).isVisible();
            ok = ok && juce::Colour (static_cast<juce::uint32> (static_cast<juce::int64> (editeur->glisseDuRole (r).getProperties()["voix"]))) == Cycle::couleurVoix (r);
        }
        verifier (ok, "etape BA3 : sept curseurs de motif crantes dans la couleur de leur voix, menus de meme largeur");
    }

    // Morceau replie : une ligne (le resume), la partition grandit ; deplie : tout revient.
    {
        const int avant = zone (cycle).getHeight();
        const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), editeur->zoneDuMorceau().getCentre().toFloat(), juce::ModifierKeys(),
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &editeur->contenuInterne(), &editeur->contenuInterne(), juce::Time::getCurrentTime(),
                                  editeur->zoneDuMorceau().getCentre().toFloat(), juce::Time::getCurrentTime(), 1, false);
        editeur->contenuInterne().mouseUp (e);
        bool ok = editeur->morceauReplie() && ! editeur->menuTonique().isVisible() && ! editeur->menuForme().isVisible()
                  && zone (cycle).getHeight() > avant + 40 && editeur->resumeMorceau().isNotEmpty();
        dessiner (*ed);
        ecrire (*ed, "compost-ba3-morceau-replie.png", 2.0f);
        editeur->replierMorceau (false);
        ok = ok && ! editeur->morceauReplie() && editeur->menuTonique().isVisible() && zone (cycle).getHeight() == avant;
        verifier (ok, "etape BA3 : MORCEAU se replie en une ligne (resume) et se deplie", editeur->resumeMorceau());
    }

    for (const float k : { 0.75f, 1.5f })
    {
        editeur->choisirEchelle (k);
        editeur->adapter();
        ecrire (*ed, k < 1.0f ? "compost-ba3-chef-75.png" : "compost-ba3-chef-150.png", 1.0f);
    }
    editeur->choisirEchelle (1.0f);
    p.editorBeingDeleted (ed.get());
    ed.reset();

    // Le pupitre : ni Morceau, ni Parties, ni banque ; sa ligne "Pupitre de ...", sa colonne de motif et ses reglages.
    {
        std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
        auto* e = dynamic_cast<PluginEditor*> (edP.get());
        bool ok = e != nullptr;
        if (e != nullptr)
        {
            e->adapter();
            dessiner (*edP);
            ok = ! e->boutonProgression().isVisible() && ! e->menuForme().isVisible() && ! e->banqueOuverte()
                 && ! e->selecteurOuvert().isVisible() && e->glisseDuRole (partieBasse).isVisible()
                 && e->zoneDuMorceau().isEmpty();
            for (const float k : { 0.75f, 1.0f, 1.5f })
            {
                e->choisirEchelle (k);
                e->adapter();
                ecrire (*edP, k < 0.8f ? "compost-ba3-pupitre-75.png" : (k < 1.2f ? "compost-ba3-pupitre-100.png" : "compost-ba3-pupitre-150.png"),
                        k < 1.2f && k > 0.8f ? 2.0f : 1.0f);
            }
            e->choisirEchelle (1.0f);
        }
        verifier (ok, "etape BA3 : pupitre aligne (ni morceau, ni parties, ni banque ; sa colonne de motif)");
        pupitre.plugin->editorBeingDeleted (edP.get());
        edP.reset();
    }
}


// Etape BB (CHAINE-7.md ; regle grille-texte) : la grille texte du chef, en aller-retour avec les cases.
void etapeBB()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };

    // Fonctions pures : la grille devient un cycle (nombre, accords, durees), erreurs nommees.
    {
        Reglages r; // la eolien, accords de 4 mesures par defaut
        r.accordsParMesure = 1;
        r.mesuresParAccord = 1;
        const auto c = lireGrilleCycle (base, r, "i VI | III | VII . | ? iv", false);
        bool ok = c && c.accords == 6 && std::string (c.cases[0].data()) == "i" && std::string (c.cases[1].data()) == "VI"
                  && std::string (c.cases[2].data()) == "III" && c.cases[4][0] == 0 && std::string (c.cases[5].data()) == "iv";
        ok = ok && c.duree[0] == 1 && c.duree[1] == 1 && c.duree[2] == dureeCommeProgression && c.duree[3] == dureeCommeProgression
             && c.duree[4] == 1 && c.duree[5] == 1;
        verifier (ok, "etape BB : grille -> cycle (6 accords, demi-mesures, duree du reglage, ? libre)", juce::String (c.erreur));
        const auto e = lireGrilleCycle (base, r, "i | Vx", false);
        const auto neuf = lireGrilleCycle (base, r, "i ii | III iv | v VI | VII i | V", false);
        const auto trois = lireGrilleCycle (base, r, "i VI III | V", false);
        const auto longue = lireGrilleCycle (base, r, "i | % | % | V", false);
        const auto un = lireGrilleCycle (base, r, "i", false);
        verifier (! e && e.position == 5 && ! neuf && ! trois && ! longue && ! un,
                  "etape BB : refus nommes (accord illisible au caractere 5, 9 accords, 3 accords par mesure, 3 mesures, 1 accord)",
                  juce::String (e.erreur + " / " + neuf.erreur + " / " + trois.erreur + " / " + longue.erreur + " / " + un.erreur));
        const auto m = lireGrilleCycle (base, r, "i bVI | bVII", true);
        verifier (m && std::string (m.cases[1].data()) == "VI" && std::string (m.cases[2].data()) == "VII",
                  "etape BB : grille en chiffrage moderne (bVI = VI en eolien)", juce::String (m.erreur));
    }

    // Processeur : poser la grille, la relire du cycle joue ; une case changee reecrit la grille ; Moderne.
    Banc b;
    auto& p = *b.plugin;
    const auto valeur = [] (PluginProcessor& q, const char* id) { return juce::roundToInt (q.apvts.getRawParameterValue (id)->load()); };
    p.chef().attendre (20000);
    juce::String erreur;
    int position = -1;
    const bool pose = p.appliquerGrille ("i | VI | III | VII", erreur, position);
    p.chef().attendre (20000);
    for (int i = 0; i < 4; ++i)
        b.bloc();
    p.chef().attendre (20000);
    p.rafraichirTableAffichee();
    verifier (pose && valeur (p, "accords") == 4 && p.grilleTexte() == "i | VI | III | VII",
              "etape BB : grille posee, relue du cycle joue a l'identique", p.grilleTexte() + " " + erreur);
    juce::String e2;
    p.saisirCase (1, "iv", e2);
    p.chef().attendre (20000);
    b.bloc();
    p.chef().attendre (20000);
    p.rafraichirTableAffichee();
    verifier (p.grilleTexte() == "i | iv | III | VII", "etape BB : une case changee reecrit la grille", p.grilleTexte());
    const bool deux = p.appliquerGrille ("i VI | % | iv | V7", erreur, position);
    p.chef().attendre (20000);
    b.bloc();
    p.chef().attendre (20000);
    p.rafraichirTableAffichee();
    verifier (deux && valeur (p, "accords") == 6 && p.grilleTexte() == "i VI | % | iv | V7",
              "etape BB : demi-mesures et mesure repetee", p.grilleTexte() + " " + erreur);
    const auto avant = p.casesSaisies();
    const bool refus = ! p.appliquerGrille ("i | VI | Vx", erreur, position);
    verifier (refus && position == 10 && erreur.contains ("mesure 3") && p.casesSaisies() == avant,
              "etape BB : grille refusee, rien ne change, caractere et mesure nommes", erreur + " @" + juce::String (position));
    b.regler ("chiffrage", 1.0f);
    verifier (p.grilleTexte().contains ("bVI"), "etape BB : la grille suit le reglage Chiffrage (moderne)", p.grilleTexte());
    b.regler ("chiffrage", 0.0f);

    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
    if (editeur == nullptr)
    {
        verifier (false, "etape BB : editeur");
        return;
    }
    editeur->adapter();
    // Etape DG (Q3, « ces choix se font sur la partition ») : plus de champ sous la partition ; la grille en texte reste celle
    // du processeur (l'application ouvre les .txt).
    p.chef().attendre (20000);
    juce::String erreurGrille;
    int ou = 0;
    const bool posee = p.appliquerGrille ("i VI | III VII | iv | V", erreurGrille, ou);
    p.chef().attendre (20000);
    b.bloc();
    p.chef().attendre (20000);
    p.rafraichirTableAffichee();
    verifier (posee && valeur (p, "accords") == 6 && p.grilleTexte() == "i VI | III VII | iv | V", "etape BB : une grille en texte se pose", p.grilleTexte());
    verifier (! p.appliquerGrille ("i | Vx", erreurGrille, ou) && erreurGrille.contains ("caractere 5") && valeur (p, "accords") == 6, "etape BB : une grille fausse est refusee, le cycle reste",
              erreurGrille);
    for (const float k : { 0.75f, 1.5f })
    {
        editeur->choisirEchelle (k);
        editeur->adapter();
        ecrire (*ed, k < 1.0f ? "compost-bb-chef-75.png" : "compost-bb-chef-150.png", 1.0f);
    }
    editeur->choisirEchelle (1.0f);
    p.editorBeingDeleted (ed.get());
    ed.reset();

    Banc pupitre;
    pupitre.regler ("mode", 1.0f);
    pupitre.regler ("partie", static_cast<float> (partieBasse));
    std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
    if (auto* e = dynamic_cast<PluginEditor*> (edP.get()))
    {
        e->adapter();
        for (const float k : { 0.75f, 1.0f, 1.5f })
        {
            e->choisirEchelle (k);
            e->adapter();
            ecrire (*edP, k < 0.8f ? "compost-bb-pupitre-75.png" : (k < 1.2f ? "compost-bb-pupitre-100.png" : "compost-bb-pupitre-150.png"),
                    k < 1.2f && k > 0.8f ? 2.0f : 1.0f);
        }
        e->choisirEchelle (1.0f);
    }
    pupitre.plugin->editorBeingDeleted (edP.get());
    edP.reset();
}

// Etape BC (CHAINE-7.md ; regle 21 : un format de sortie ajoute = un test d'aller-retour) : l'application autonome.
// L'export du cycle (tous les roles) se relit et chaque piste est le clip du role, sur son canal ; le transport interne
// fait jouer le plugin sans hote (lecture, tempo, mesure, arret propre) ; l'en-tete n'affiche pas Chef | Pupitre.
void etapeBC()
{
    // Note d'un fichier relu : date en ticks, hauteur, velocite (0 : fin), canal.
    struct NoteLue
    {
        double date;
        int hauteur, velocite, canal;
        bool operator== (const NoteLue&) const = default;
    };
    const auto notesDe = [] (const juce::MidiMessageSequence& seq, int canalForce)
    {
        std::vector<NoteLue> v;
        for (const auto* e : seq)
            if (e->message.isNoteOnOrOff())
                v.push_back ({ e->message.getTimeStamp(), e->message.getNoteNumber(),
                               e->message.isNoteOn() ? static_cast<int> (e->message.getVelocity()) : 0,
                               canalForce > 0 ? canalForce : e->message.getChannel() });
        return v;
    };
    const auto lire = [] (const juce::File& f, juce::MidiFile& lu)
    {
        juce::FileInputStream flux (f);
        return flux.openedOk() && lu.readFrom (flux);
    };
    static constexpr int canaux[compost_plugin::nbRoles] = { 1, 2, 3, 4, 10, 5, 6, 8 }; // etape CF : FX canal 8

    // Aller-retour de l'export : tempo, signature, une piste par role qui joue, chaque piste = le clip du role.
    {
        PluginProcessor p;
        if (auto* x = p.apvts.getParameter ("sortie"))
            x->setValueNotifyingHost (1.0f);
        p.chef().attendre (20000);
        const auto dossier = juce::File::createTempFile ("compost-bc");
        dossier.createDirectory();
        const auto cible = dossier.getChildFile ("cycle.mid");
        juce::String erreur;
        const bool ecrit = p.ecrireCycle (cible, 100.0, erreur);
        juce::MidiFile lu;
        bool ok = ecrit && lire (cible, lu) && lu.getTimeFormat() == 960;
        // Piste 1 : tempo 100 (600 000 microsecondes la noire) et 4/4.
        bool tempo = false, signature = false;
        if (ok)
            for (const auto* e : *lu.getTrack (0))
            {
                tempo = tempo || (e->message.isTempoMetaEvent() && std::abs (e->message.getTempoSecondsPerQuarterNote() - 0.6) < 1.0e-6);
                int n = 0, d = 0;
                if (e->message.isTimeSignatureMetaEvent())
                {
                    e->message.getTimeSignatureInfo (n, d);
                    signature = n == 4 && d == 4;
                }
            }
        int pistes = 1, rolesQuiJouent = 0;
        juce::String detail;
        for (int role = 0; ok && role < compost_plugin::nbRoles; ++role)
        {
            const auto clip = p.ecrireClip (role);
            juce::MidiFile lc;
            const bool clipLu = lire (clip, lc) && lc.getNumTracks() == 1;
            clip.deleteFile();
            auto attendues = clipLu ? notesDe (*lc.getTrack (0), canaux[role]) : std::vector<NoteLue> {};
            if (attendues.empty() || p.muet (role) || (p.porteesVues() & (1 << role)) == 0)
                continue;
            ++rolesQuiJouent;
            const auto* piste = pistes < lu.getNumTracks() ? lu.getTrack (pistes) : nullptr;
            const auto relues = piste != nullptr ? notesDe (*piste, 0) : std::vector<NoteLue> {};
            if (relues != attendues)
            {
                ok = false;
                detail << "role " << role << " : " << (int) relues.size() << " notes relues, " << (int) attendues.size() << " attendues ";
            }
            ++pistes;
        }
        ok = ok && lu.getNumTracks() == pistes && rolesQuiJouent >= 4;
        // Meme table, meme fichier, a l'octet.
        const auto seconde = dossier.getChildFile ("cycle2.mid");
        juce::MemoryBlock a, b;
        const bool pareil = p.ecrireCycle (seconde, 100.0, erreur) && cible.loadFileAsData (a) && seconde.loadFileAsData (b) && a == b;
        verifier (ok && tempo && signature && pareil, "application : l'export du cycle se relit, une piste par role = son clip sur son canal",
                  detail + juce::String (rolesQuiJouent) + " roles, " + erreur);

        // Tous les roles muets : rien a exporter, un message, aucun fichier.
        for (const char* id : { "muet_basse", "muet_accords", "muet_arpege", "muet_melodie", "muet_batterie", "muet_nappe", "muet_contrechant", "muet_fx" })
            if (auto* x = p.apvts.getParameter (id))
                x->setValueNotifyingHost (1.0f);
        const auto vide = dossier.getChildFile ("vide.mid");
        juce::String message;
        verifier (! p.ecrireCycle (vide, 120.0, message) && ! vide.exists() && message.isNotEmpty(),
                  "application : tous les roles muets, export refuse avec un message", message);
        dossier.deleteRecursively();
    }

    // Le transport interne : lecture, tempo, mesure, arret ; l'Ecoute sonne, la sortie MIDI part, rien ne reste tenu.
    {
        PluginProcessor p;
        p.autonome = true;
        if (auto* x = p.apvts.getParameter ("sortie"))
            x->setValueNotifyingHost (1.0f);
        if (auto* x = p.apvts.getParameter ("temoin"))
            x->setValueNotifyingHost (x->convertTo0to1 (80.0f));
        compost_app::Transport t;
        compost_app::Moteur moteur (p, t);
        moteur.preparer (48000.0, 512);
        p.chef().attendre (20000);
        int ons = 0, offs = 0;
        float crete = 0.0f;
        std::set<int> canauxVus;
        const auto tourner = [&] (double secondes)
        {
            const int n = static_cast<int> (secondes * 48000.0 / 512.0);
            for (int k = 0; k < n; ++k)
            {
                moteur.bloc (512);
                for (const auto meta : moteur.dernierMidi())
                {
                    const auto m = meta.getMessage();
                    if (m.isNoteOn())
                    {
                        ++ons;
                        canauxVus.insert (m.getChannel());
                    }
                    else if (m.isNoteOff())
                        ++offs;
                }
                crete = std::max (crete, moteur.dernierSon().getMagnitude (0, 512));
            }
        };
        tourner (0.5);
        const bool silenceArret = ons == 0 && ! t.enLecture();
        t.lancer();
        tourner (4.0);
        const double apres4s = t.positionNoires(); // 120 a la noire : 8 noires
        t.reglerTempo (60.0);
        tourner (2.0); // 60 : 2 noires de plus
        const double apres6s = t.positionNoires();
        t.reglerMesure (3, 4);
        tourner (1.0);
        const bool signature = p.vuSignature.load() == ((3 << 8) | 4);
        t.arreter();
        tourner (0.5);
        const bool joue = ons > 10 && canauxVus.size() >= 3 && crete > 0.01f && crete <= 1.0f;
        const bool positions = std::abs (apres4s - 8.0) < 0.1 && std::abs (apres6s - 10.0) < 0.1 && t.positionNoires() == 0.0;
        verifier (silenceArret && joue && positions && signature && ons == offs && ! t.enLecture(),
                  "application : le transport interne fait jouer le chef (tempo, mesure, arret sans note tenue)",
                  juce::String (ons) + " on, " + juce::String (offs) + " off, " + juce::String ((int) canauxVus.size()) + " canaux, crete "
                      + juce::String (crete, 3) + ", " + juce::String (apres4s, 2) + " puis " + juce::String (apres6s, 2) + " noires");

        // L'en-tete de l'application : pas de Chef | Pupitre.
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        verifier (editeur != nullptr && ! editeur->cransMode().isVisible() && editeur->menuJoue().isVisible(),
                  "application : l'en-tete n'a pas Chef | Pupitre");
        p.editorBeingDeleted (ed.get());
        ed.reset();
    }
}

void etapeBD()
{
    using namespace compost_app;
    const auto dossier = juce::File::createTempFile ("compost-bd");
    dossier.createDirectory();
    const auto poser = [] (PluginProcessor& p, const char* id, float valeur)
    {
        if (auto* x = p.apvts.getParameter (id))
            x->setValueNotifyingHost (x->convertTo0to1 (valeur));
    };
    const auto recette = [] (PluginProcessor& p, double tempo = 120.0, int num = 4, int den = 4)
    {
        juce::String e;
        return p.recetteTexte (tempo, num, den, e);
    };

    // Grille texte (regle 21) : enregistree, relue sur un autre chef, meme grille et memes cases.
    {
        PluginProcessor p;
        juce::String erreur;
        int position = 0;
        bool ok = p.appliquerGrille ("i VI | III VII | iv . | V", erreur, position);
        verifier (p.chef().attendre (20000), "etape BD : le chef compose");
        const auto f = dossier.getChildFile ("grille.txt");
        ok = ok && enregistrer (p, f, 120.0, 4, 4, erreur);
        p.rafraichirTableAffichee();
        const auto ecrite = p.grilleTexte();
        PluginProcessor q;
        const auto o = ouvrir (q, f);
        verifier (q.chef().attendre (20000), "etape BD : le chef compose");
        q.rafraichirTableAffichee();
        verifier (ok && o.ok && ! o.transport && f.loadFileAsString() == ecrite + "\n" && q.grilleTexte() == ecrite
                      && q.casesSaisies() == p.casesSaisies() && recette (q) == recette (p),
                  "etape BD : grille .txt enregistree puis rouverte (meme grille, memes cases)",
                  ecrite + " / " + q.grilleTexte() + " / " + erreur + o.message);
        // Retours a la ligne (une mesure par ligne), CRLF, ligne vide finale : la meme grille.
        const auto g2 = dossier.getChildFile ("lignes.txt");
        g2.replaceWithText ("i VI\r\nIII VII\r\niv .\r\nV\r\n\r\n");
        PluginProcessor r;
        const auto o2 = ouvrir (r, g2);
        verifier (r.chef().attendre (20000), "etape BD : le chef compose");
        verifier (o2.ok && r.casesSaisies() == p.casesSaisies(), "etape BD : grille ecrite une mesure par ligne (CRLF)", o2.message);
        // Refus : rien ne change, le caractere fautif est nomme.
        const auto avant = recette (r);
        const auto g3 = dossier.getChildFile ("faute.txt");
        g3.replaceWithText ("i | Vx | iv");
        const auto o3 = ouvrir (r, g3);
        verifier (! o3.ok && o3.message.contains ("5") && recette (r) == avant, "etape BD : grille illisible refusee, chef inchange", o3.message);
    }

    // Recette JSON (regle 21) : tous les reglages qu'elle porte, le tempo et la mesure du transport, aller-retour.
    {
        PluginProcessor p;
        poser (p, "tonique", 2.0f);  // re
        poser (p, "gamme", 1.0f);    // dorien
        poser (p, "sons", 1.0f);
        poser (p, "motif", 3.0f);
        poser (p, "ternaire", 1.0f);
        poser (p, "groove", 2.0f);
        poser (p, "graine", 17.0f);
        poser (p, "energie_partie", 4.0f);
        poser (p, "accords_ornement", 1.0f);
        poser (p, "accords_ornements", 0.3f);
        poser (p, "rythme_harmonique", 1.0f);
        poser (p, "texture", 1.0f);
        poser (p, "poids_jazz", 0.6f);
        juce::String erreur, avertissement;
        poser (p, "accords", 4.0f);
        bool ok = p.saisirCase (0, "i", erreur) && p.saisirCase (1, "IV", erreur) && p.saisirCase (3, "v", erreur);
        verifier (p.chef().attendre (20000), "etape BD : le chef compose");
        // Une note imposee (etape Z) : elle passe par la recette.
        p.rafraichirTableAffichee();
        const int haut = p.tableAffichee().hauteurs[0][3];
        ok = ok && p.imposerNote (0, 3, p.tableAffichee().hauteurs[0][1] + 12, erreur) && haut > 0;
        verifier (p.chef().attendre (20000), "etape BD : le chef compose");
        const auto f = dossier.getChildFile ("recette.json");
        ok = ok && enregistrer (p, f, 97.0, 3, 4, erreur, &avertissement) && avertissement.isEmpty()
             && f.loadFileAsString().contains ("imposees");
        // Le fichier est une recette du moteur : la ligne de commande la lit, tempo et mesure compris.
        const auto lue = compost::lireRecette (compost_plugin::baseEmbarquee(), f.loadFileAsString().toStdString());
        ok = ok && lue && lue.valeur->tempo == 97 && compost::numerateurMesure (*lue.valeur) == 3 && compost::denominateurMesure (*lue.valeur) == 4;
        PluginProcessor q;
        const auto o = ouvrir (q, f);
        verifier (q.chef().attendre (20000), "etape BD : le chef compose");
        const auto a = recette (p, 97.0, 3, 4), b = recette (q, 97.0, 3, 4);
        verifier (ok && o.ok && o.message.isEmpty() && o.transport && o.tempo == 97 && o.num == 3 && o.den == 4 && a == b && a.isNotEmpty(),
                  "etape BD : recette .json enregistree puis rouverte (memes reglages, tempo 97, 3/4, rien de perdu)",
                  erreur + o.message + "\n" + a + "\n" + b + juce::String (lue.erreur));
        // Le son : la meme recette donne la meme table (meme cycle, memes hauteurs).
        p.rafraichirTableAffichee();
        q.rafraichirTableAffichee();
        bool memeTable = p.tableAffichee().cases == q.tableAffichee().cases && p.tableAffichee().cases > 0;
        for (int i = 0; memeTable && i < p.tableAffichee().cases; ++i)
            for (int v = 0; v < compost_plugin::voixTable; ++v)
                memeTable = memeTable && p.tableAffichee().hauteurs[i][v] == q.tableAffichee().hauteurs[i][v];
        juce::String vu;
        for (const auto* t : { &p.tableAffichee(), &q.tableAffichee() })
        {
            vu << t->cases << " cases :";
            for (int i = 0; i < t->cases; ++i)
                vu << " " << t->chiffrages[i] << "(" << t->hauteurs[i][0] << "," << t->hauteurs[i][1] << "," << t->hauteurs[i][2] << "," << t->hauteurs[i][3] << ")";
            vu << " / ";
        }
        verifier (memeTable, "etape BD : recette rouverte, meme table composee (memes accords, memes hauteurs)", vu);

        // Durees propres a une case (grille) : la recette s'enregistre et dit ce qu'elle ne garde pas.
        int position = 0;
        const auto f5 = dossier.getChildFile ("durees.json");
        const bool d = p.appliquerGrille ("i IV | ? v | i | IV", erreur, position) && enregistrer (p, f5, 120.0, 4, 4, erreur, &avertissement);
        verifier (d && avertissement.contains (juce::String::fromUTF8 ("durées")), "etape BD : recette d'un cycle a durees par case, avertissement",
                  avertissement + erreur);

        // Refus : mode hors du plugin, champ inconnu, clip .mid abime (etape BE : il se relit, celui-ci est illisible) : rien ne change.
        const auto avant = recette (q, 97.0, 3, 4);
        const auto f2 = dossier.getChildFile ("faux.json");
        f2.replaceWithText (juce::String (a).replace ("\"tempo\"", "\"tempox\""));
        const auto o2 = ouvrir (q, f2);
        const auto f3 = dossier.getChildFile ("clip.mid");
        f3.replaceWithText ("x");
        const auto o3 = ouvrir (q, f3);
        verifier (! o2.ok && o2.message.contains ("tempox") && ! o3.ok && o3.message.contains ("MIDI") && recette (q, 97.0, 3, 4) == avant,
                  "etape BD : recette fausse et clip MIDI abime refuses avec un message, chef inchange", o2.message + " / " + o3.message);

        // Ce que le chef ne porte pas est nomme (deux sections, notes imposees).
        const auto f4 = dossier.getChildFile ("deux.json");
        f4.replaceWithText (R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 140, "graine": 3,
  "sections": [ { "nom": "A", "mesures": 4, "progression": [ "I", "vi", "IV", "V" ] },
                { "nom": "B", "mesures": 4, "progression": [ "IV", "V", "I", "I" ] } ] })");
        PluginProcessor r;
        const auto o4 = ouvrir (r, f4);
        verifier (r.chef().attendre (20000), "etape BD : le chef compose");
        const auto cases = r.casesSaisies();
        verifier (o4.ok && o4.tempo == 140 && o4.message.contains ("section 2") && std::string (cases[0].data()) == "I"
                      && std::string (cases[3].data()) == "V" && juce::roundToInt (r.apvts.getRawParameterValue ("accords")->load()) == 4,
                  "etape BD : recette de deux sections, la premiere devient le cycle, la seconde est nommee",
                  o4.message + " [" + juce::String (cases[0].data()) + " " + juce::String (cases[3].data()) + " "
                      + juce::String (r.apvts.getRawParameterValue ("accords")->load()) + " " + juce::String (o4.tempo) + "]");
    }

    // Relecture : une recette qui ne se relirait pas n'est pas ecrite ; un cycle hors de 2 a 8 est refuse sans rien changer ;
    // les accents des accords (pas dans une recette sans batterie) restent.
    {
        PluginProcessor p;
        poser (p, "duree_accord", 0.0f); // deux accords par mesure
        poser (p, "accords_accents", 1.0f);
        p.chef().attendre (20000);
        juce::String erreur;
        const auto f = dossier.getChildFile ("trois.json");
        const bool refusee = ! enregistrer (p, f, 120.0, 3, 4, erreur) && ! f.exists() && erreur.contains ("3/4");
        const auto f2 = dossier.getChildFile ("quatre.json");
        const bool ecrite = enregistrer (p, f2, 120.0, 4, 4, erreur);
        const auto avant = recette (p);
        const auto f3 = dossier.getChildFile ("neuf.json");
        f3.replaceWithText (R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "graine": 1, "tempo": 120,
  "sections": [ { "nom": "A", "mesures": 9, "progression": [ "I", "ii", "iii", "IV", "V", "vi", "I", "IV", "V" ] } ] })");
        const auto o3 = ouvrir (p, f3);
        const auto o2 = ouvrir (p, f2);
        verifier (refusee && ecrite && ! o3.ok && o3.message.contains ("9") && o2.ok && recette (p) == avant
                      && juce::roundToInt (p.apvts.getRawParameterValue ("accords_accents")->load()) == 1,
                  "etape BD : recette illisible en 3/4 non ecrite, cycle de 9 refuse, accents des accords gardes",
                  erreur + " / " + o3.message + " / " + o2.message);
    }

    // Toutes les recettes d'ecoute : chacune s'ouvre (ou est refusee avec un message) ; une fois ouverte, la recette du
    // chef enregistree puis rouverte ne bouge plus (point fixe).
    {
        int ouvertes = 0, refusees = 0, stables = 0;
        juce::String detail;
        for (const auto& entree : juce::RangedDirectoryIterator (juce::File (COMPOST_RECETTES).getChildFile ("ecoute"), true, "*.json"))
        {
            const auto f = entree.getFile();
            PluginProcessor p;
            const auto o = ouvrir (p, f);
            if (! o.ok)
            {
                ++refusees;
                if (o.message.isEmpty())
                    detail << f.getFileName() << " refusee sans message ; ";
                continue;
            }
            ++ouvertes;
            verifier (p.chef().attendre (20000), "etape BD : le chef compose");
            const auto copie = dossier.getChildFile ("copie.json");
            juce::String erreur;
            if (! enregistrer (p, copie, o.tempo, o.num, o.den, erreur))
            {
                detail << f.getFileName() << " : " << erreur << " ; ";
                continue;
            }
            PluginProcessor q;
            const auto o2 = ouvrir (q, copie);
            verifier (q.chef().attendre (20000), "etape BD : le chef compose");
            if (o2.ok && o2.message.isEmpty() && recette (q, o.tempo, o.num, o.den) == copie.loadFileAsString())
                ++stables;
            else
                detail << f.getFileName() << " instable " << o2.message << " ; ";
        }
        verifier (ouvertes > 50 && stables == ouvertes && detail.isEmpty(),
                  "etape BD : recettes d'ecoute ouvertes, recette du chef stable a l'aller-retour",
                  juce::String (ouvertes) + " ouvertes, " + juce::String (refusees) + " refusees, " + juce::String (stables) + " stables. " + detail);
    }
    dossier.deleteRecursively();
}

// Etape BE (CHAINE-7.md ; regles retouche-*) : un clip retouche dans Live, relu par le chef. Aller-retour (regle 21) :
// chaque ligne exportee par Clip puis relue redonne la meme ligne ; les accords relus redonnent les memes cases et les
// memes voix ; une melodie changee est jouee telle quelle et le contrechant se refait autour ; etat sauve et relu ;
// annuler ; refus nommes (pupitre, fichier abime, le clip que la fenetre vient d'exporter).
void etapeBE()
{
    using namespace compost_plugin;
    const auto dossier = juce::File::createTempFile ("compost-be");
    dossier.createDirectory();
    const auto poser = [] (PluginProcessor& p, const char* id, float valeur)
    {
        if (auto* x = p.apvts.getParameter (id))
            x->setValueNotifyingHost (x->convertTo0to1 (valeur));
    };
    // Une copie du clip, comme Live l'exporte (un autre fichier), eventuellement changee.
    const auto copie = [&dossier] (const juce::File& f, const juce::String& nom, std::function<void (juce::MidiMessageSequence&)> changer = {})
    {
        juce::FileInputStream in (f);
        juce::MidiFile m;
        m.readFrom (in);
        juce::MidiFile out;
        out.setTicksPerQuarterNote (m.getTimeFormat());
        for (int k = 0; k < m.getNumTracks(); ++k)
        {
            juce::MidiMessageSequence s (*m.getTrack (k));
            if (changer)
                changer (s);
            out.addTrack (s);
        }
        const auto cible = dossier.getChildFile (nom);
        cible.deleteFile();
        juce::FileOutputStream o (cible);
        out.writeTo (o);
        o.flush();
        return cible;
    };
    const auto notes = [] (const Table& t, int partie) { return notesDeLigne (t, partie, 4.0, 1); };
    const auto memes = [] (const std::vector<compost::NoteRythmee>& a, const std::vector<compost::NoteRythmee>& b)
    {
        if (a.size() != b.size() || a.empty())
            return false;
        for (size_t k = 0; k < a.size(); ++k)
            if (a[k].hauteur != b[k].hauteur || std::abs (a[k].debut - b[k].debut) > 2.0e-3 || std::abs (a[k].fin - b[k].fin) > 2.0e-3)
                return false;
        return true;
    };

    PluginProcessor p;
    poser (p, "basse_jeu", 2.0f);     // une basse posee
    poser (p, "melodie_densite", 3.0f); // croches
    poser (p, "accords", 4.0f);
    verifier (p.chef().attendre (20000), "etape BE : le chef compose");
    p.rafraichirTableAffichee();
    const Table avant = p.tableAffichee();
    juce::String m;

    // 1. Aller-retour de chaque ligne : Clip, copie, relue : la meme ligne.
    for (const auto& [role, nom] : { std::pair { PluginProcessor::roleBasse, "basse" }, std::pair { PluginProcessor::roleArpege, "arpege" },
                                      std::pair { PluginProcessor::roleMelodie, "melodie" }, std::pair { PluginProcessor::roleNappe, "nappe" },
                                      std::pair { PluginProcessor::roleContrechant, "contrechant" },
                                      std::pair { PluginProcessor::roleBatterie, "batterie" } })
    {
        const auto f = p.ecrireClip (role);
        const auto g = copie (f, juce::String ("live-") + nom + ".mid");
        const bool ok = p.retoucherClip (g, PluginProcessor::roleAccords, m);
        verifier (p.chef().attendre (20000), "etape BE : le chef compose");
        p.rafraichirTableAffichee();
        verifier (ok && memes (notes (p.tableAffichee(), role), notes (avant, role)),
                  (std::string ("etape BE : ") + nom + " exportee puis relue, meme ligne").c_str(), m);
        p.oublierRetouches (-1);
        verifier (p.chef().attendre (20000), "etape BE : le chef compose");
    }

    // 2. Le clip que la fenetre vient d'exporter n'est pas repris ; un pupitre renvoie au chef ; un fichier abime est
    //    refuse sans rien changer.
    {
        const auto f = p.ecrireClip (PluginProcessor::roleMelodie);
        verifier (! p.retoucherClip (f, PluginProcessor::roleAccords, m) && p.retouchesCourantes().vide(), "etape BE : le clip exporte n'est pas relu", m);
        const auto abime = dossier.getChildFile ("abime.mid");
        abime.replaceWithText ("MThd pas un clip");
        verifier (! p.retoucherClip (abime, PluginProcessor::roleAccords, m) && p.retouchesCourantes().vide() && m.isNotEmpty(),
                  "etape BE : clip abime refuse, message", m);
        PluginProcessor pupitre;
        poser (pupitre, "mode", 1.0f);
        verifier (! pupitre.retoucherClip (copie (f, "pupitre.mid"), PluginProcessor::roleMelodie, m) && m.contains ("chef"),
                  "etape BE : un pupitre renvoie au chef", m);
    }

    // 3. Une melodie changee dans Live (une tierce plus haut sur la deuxieme moitie) : jouee telle quelle, le contrechant
    //    se refait autour ; l'etat la garde ; annuler revient a la piece d'avant.
    {
        const auto f = p.ecrireClip (PluginProcessor::roleMelodie);
        const double moitie = avant.cases * noiresParCase (avant, 4.0) / 2.0;
        const auto g = copie (f, "melodie-changee.mid", [moitie] (juce::MidiMessageSequence& s) {
            for (int i = 0; i < s.getNumEvents(); ++i)
            {
                auto& e = s.getEventPointer (i)->message;
                if (e.isNoteOnOrOff() && e.getTimeStamp() >= moitie * 960.0 - 1.0)
                    e.setNoteNumber (juce::jlimit (0, 127, e.getNoteNumber() + 3));
            }
        });
        const bool ok = p.retoucherClip (g, PluginProcessor::roleAccords, m);
        verifier (p.chef().attendre (20000), "etape BE : le chef compose");
        p.rafraichirTableAffichee();
        const auto relu = compost::separerRoles (compost::lireClip ([&] { juce::MemoryBlock b; g.loadFileAsData (b);
            return std::vector<std::uint8_t> (static_cast<const std::uint8_t*> (b.getData()), static_cast<const std::uint8_t*> (b.getData()) + b.getSize()); }()), "accords");
        std::vector<compost::NoteRythmee> attendues;
        if (relu.size() == 1)
            for (const auto& x : relu[0].notes)
                attendues.push_back ({ x.debut, x.fin, 0, x.hauteur, x.force });
        const auto jouee = notes (p.tableAffichee(), PluginProcessor::roleMelodie);
        verifier (ok && relu.size() == 1 && relu[0].role == "melodie" && memes (jouee, attendues) && ! memes (jouee, notes (avant, PluginProcessor::roleMelodie)),
                  "etape BE : melodie changee dans Live, jouee telle quelle", m);
        verifier (! memes (notes (p.tableAffichee(), PluginProcessor::roleContrechant), notes (avant, PluginProcessor::roleContrechant)),
                  "etape BE : le contrechant se refait autour de la melodie retouchee");
        verifier (m.contains (juce::String::fromUTF8 ("Mélodie")), "etape BE : le message nomme le role", m);
        // Etat sauve et relu : la retouche reste.
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        PluginProcessor q;
        q.setStateInformation (etat.getData(), static_cast<int> (etat.getSize()));
        verifier (q.chef().attendre (20000), "etape BE : le chef compose");
        q.rafraichirTableAffichee();
        verifier (q.retouchesCourantes() == p.retouchesCourantes() && memes (notes (q.tableAffichee(), PluginProcessor::roleMelodie), jouee),
                  "etape BE : retouche gardee dans l'etat");
        // Un etat abime : la ligne illisible est oubliee, rien ne plante.
        auto arbre = juce::ValueTree::fromXml (*juce::AudioProcessor::getXmlFromBinary (etat.getData(), static_cast<int> (etat.getSize())));
        arbre.getChildWithName ("CASES").setProperty ("rt2", "4|0 x 60 80;1 2", nullptr);
        juce::MemoryBlock abime;
        juce::AudioProcessor::copyXmlToBinary (*arbre.createXml(), abime);
        PluginProcessor r;
        r.setStateInformation (abime.getData(), static_cast<int> (abime.getSize()));
        verifier (r.retouchesCourantes().vide(), "etape BE : ligne retouchee illisible dans l'etat : oubliee");
        // Annuler.
        verifier (p.peutAnnulerRetouche() && p.annulerRetouche() && p.retouchesCourantes().vide() && ! p.peutAnnulerRetouche(),
                  "etape BE : annuler la retouche");
        verifier (p.chef().attendre (20000), "etape BE : le chef compose");
        p.rafraichirTableAffichee();
        verifier (memes (notes (p.tableAffichee(), PluginProcessor::roleMelodie), notes (avant, PluginProcessor::roleMelodie)),
                  "etape BE : apres annulation, la melodie d'avant");
    }

    // 4. Les accords : le clip Accords relu redonne les memes chiffrages (cases imposees) et les memes voix ; un accord
    //    change dans Live est reconnu et la conduite se refait.
    {
        const auto f = p.ecrireClip (PluginProcessor::roleAccords);
        const bool ok = p.retoucherClip (copie (f, "accords.mid"), PluginProcessor::roleMelodie, m);
        verifier (p.chef().attendre (20000), "etape BE : le chef compose");
        p.rafraichirTableAffichee();
        const auto& t = p.tableAffichee();
        bool memesAccords = t.cases == avant.cases && t.cases > 0;
        juce::String vu;
        for (int k = 0; k < t.cases; ++k)
        {
            memesAccords = memesAccords && std::string (t.chiffrages[k]) == std::string (avant.chiffrages[k]);
            for (int v = 1; v < voixTable; ++v)
                memesAccords = memesAccords && t.hauteurs[k][v] == avant.hauteurs[k][v];
            vu << avant.chiffrages[k] << "/" << t.chiffrages[k] << " ";
        }
        const auto cs = p.casesSaisies();
        verifier (ok && memesAccords && cs[0][0] != 0 && m.contains (juce::String::fromUTF8 ("notes imposées")),
                  "etape BE : accords exportes puis relus, memes accords et memes voix (cases imposees)", m + " / " + vu);
        // Le premier accord change : toutes ses notes un ton plus haut (un autre accord du mode, ou d'emprunt).
        const double npc = noiresParCase (avant, 4.0);
        const int l0 = longueurDe (avant, 0);
        const auto g = copie (f, "accords-changes.mid", [npc, l0] (juce::MidiMessageSequence& s) {
            for (int i = 0; i < s.getNumEvents(); ++i)
            {
                auto& e = s.getEventPointer (i)->message;
                if (e.isNoteOnOrOff() && e.getTimeStamp() < l0 * npc * 960.0 - 1.0)
                    e.setNoteNumber (juce::jlimit (0, 127, e.getNoteNumber() + 2));
            }
        });
        const bool ok2 = p.retoucherClip (g, PluginProcessor::roleMelodie, m);
        verifier (p.chef().attendre (20000), "etape BE : le chef compose");
        p.rafraichirTableAffichee();
        verifier (ok2 && std::string (p.tableAffichee().chiffrages[0]) != std::string (avant.chiffrages[0]),
                  "etape BE : un accord change dans Live est reconnu", m + " : " + juce::String (avant.chiffrages[0]) + " -> " + juce::String (p.tableAffichee().chiffrages[0]));
        verifier (p.annulerRetouche() && p.casesSaisies() == cs, "etape BE : annuler revient aux cases d'avant la derniere retouche");
    }

    // 5. L'editeur : glisser le clip sur la fenetre fait la meme chose, et le message s'affiche. Captures avant / apres a 75,
    //    100 et 150 % (COMPOST_CAPTURE = dossier), chef et pupitre.
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto echelles = [&] (PluginEditor& e, juce::Component& c, const char* prefixe)
    {
        for (const float k : { 0.75f, 1.0f, 1.5f })
        {
            e.choisirEchelle (k);
            e.adapter();
            e.cycleInterne().actualiser();
            ecrire (c, (std::string (prefixe) + (k < 0.8f ? "-75.png" : (k < 1.2f ? "-100.png" : "-150.png"))).c_str(),
                    k > 0.8f && k < 1.2f ? 2.0f : 1.0f);
        }
        e.choisirEchelle (1.0f);
        e.adapter();
    };
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* e = dynamic_cast<PluginEditor*> (ed.get());
        if (e == nullptr)
        {
            verifier (false, "etape BE : editeur");
            return;
        }
        e->adapter();
        echelles (*e, *ed, "compost-be-chef-avant");
        const auto f = p.ecrireClip (PluginProcessor::roleMelodie);
        verifier (! e->isInterestedInFileDrag (juce::StringArray (f.getFullPathName())), "etape BE : la fenetre ignore le clip qu'elle exporte");
        const auto g = copie (f, "glisse.mid");
        verifier (e->isInterestedInFileDrag (juce::StringArray (g.getFullPathName())) && ! e->isInterestedInFileDrag (juce::StringArray ("x.wav")),
                  "etape BE : la fenetre accepte un clip .mid");
        e->fileDragEnter (juce::StringArray (g.getFullPathName()), 10, 10);
        ecrire (*ed, "compost-be-survol.png", 1.0f);
        e->fileDragExit (juce::StringArray (g.getFullPathName()));
        verifier (e->deposerClip (g) && e->messageRetouche().startsWith ("Retouche") && ! p.retouchesCourantes().vide(),
                  "etape BE : clip glisse sur la fenetre, relu", e->messageRetouche());
        p.chef().attendre (20000);
        p.rafraichirTableAffichee();
        e->cycleInterne().actualiser();
        verifier (e->cycleInterne().boutonRetouche().isVisible(), "etape BE : bouton Annuler la retouche visible");
        echelles (*e, *ed, "compost-be-chef-apres");
        if (e->cycleInterne().boutonRetouche().onClick) // triggerClick passe par la boucle de messages
            e->cycleInterne().boutonRetouche().onClick();
        verifier (p.retouchesCourantes().vide(), "etape BE : le bouton annule la retouche");
        p.chef().attendre (20000);
        p.editorBeingDeleted (ed.get());
    }
    {
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (partieMelodie));
        std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
        if (auto* e = dynamic_cast<PluginEditor*> (edP.get()))
        {
            e->adapter();
            echelles (*e, *edP, "compost-be-pupitre-avant");
            const auto g = copie (p.ecrireClip (PluginProcessor::roleMelodie), "pupitre-glisse.mid");
            verifier (! e->deposerClip (g) && e->messageRetouche().contains ("chef"), "etape BE : pupitre, le message renvoie au chef", e->messageRetouche());
            echelles (*e, *edP, "compost-be-pupitre-apres");
        }
        pupitre.plugin->editorBeingDeleted (edP.get());
    }
    dossier.deleteRecursively();
}

// Etape BF (CHAINE-7.md, palier 6, question 4 a) : les presets. Sauver, rappeler, renommer (tous les roles ou un role),
// presets d'usine par style, identifiants stables, lecture tolerante d'un preset d'avant ; editeur et captures.
bool presetsUsineValides (PluginProcessor&, juce::String&);
void etapeBF()
{
    using namespace compost_plugin;
    const auto dossier = juce::File::createTempFile ("compost-bf");
    dossier.createDirectory();
    const auto poser = [] (PluginProcessor& p, const char* id, float valeur)
    {
        if (auto* x = p.apvts.getParameter (id))
            x->setValueNotifyingHost (x->convertTo0to1 (valeur));
    };
    const auto lire = [] (PluginProcessor& p, const char* id)
    {
        auto* x = p.apvts.getParameter (id);
        return x != nullptr ? x->convertFrom0to1 (x->getValue()) : -1.0f;
    };
    const auto table = [] (PluginProcessor& p)
    {
        p.chef().attendre (20000);
        p.rafraichirTableAffichee();
        return p.tableAffichee();
    };
    const auto memesAccords = [] (const Table& a, const Table& b)
    {
        if (a.cases != b.cases || a.cases <= 0)
            return false;
        for (int i = 0; i < a.cases; ++i)
            if (std::string (a.chiffrages[i]) != std::string (b.chiffrages[i]))
                return false;
        return true;
    };
    juce::String m;

    // 1. Usine : douze presets, un par etiquette de style, identifiants stables a vie ; chaque reglage nomme se lit.
    {
        const auto u = PluginProcessor::presetsUsine();
        const char* attendus[] = { "usine-pop-rock", "usine-jazz", "usine-blues", "usine-latin", "usine-folk", "usine-soul-funk",
                                   "usine-classique", "usine-electro", "usine-hip-hop", "usine-reggae", "usine-metal", "usine-punk" };
        bool ok = u.size() == std::size (attendus) && static_cast<int> (u.size()) == nbStylesPeses;
        for (size_t k = 0; ok && k < u.size(); ++k)
            ok = u[k].id == attendus[k] && u[k].usine && u[k].portee == PluginProcessor::presetTous;
        verifier (ok, "etape BF : douze presets d'usine, identifiants stables");
        PluginProcessor p;
        verifier (presetsUsineValides (p, m), "etape BF : chaque reglage d'usine se lit", m);
    }

    // 2. Tous les roles : sauve, change, rappele : memes reglages, memes cases, meme table ; ce qui tient a l'instance
    //    (sortie, taille) n'est ni ecrit ni change.
    {
        PluginProcessor p;
        p.choisirDossierPresets (dossier);
        poser (p, "tonique", 2.0f);
        poser (p, "motif", 12.0f);
        poser (p, "basse_jeu", 5.0f);
        poser (p, "poids_jazz", 0.6f);
        verifier (p.saisirCase (1, "VI", m, false), "etape BF : une case imposee", m);
        const auto avant = table (p);
        const auto cases = p.casesSaisies();
        juce::File f;
        verifier (p.sauverPreset (juce::String::fromUTF8 ("Mon morceau é"), PluginProcessor::presetTous, false, m, &f) && f.existsAsFile(),
                  "etape BF : preset de tous les roles sauve", m);
        const auto texte = f.loadFileAsString();
        verifier (texte.contains ("COMPOST_PRESET") && texte.contains ("portee=\"tous\"") && ! texte.contains ("id=\"mode\"")
                      && ! texte.contains ("id=\"sortie\"") && ! texte.contains ("largeur="),
                  "etape BF : le fichier ne garde rien de l'instance");
        verifier (p.presetCourant() == juce::String::fromUTF8 ("Mon morceau é"), "etape BF : le preset sauve devient le courant");
        poser (p, "tonique", 7.0f);
        poser (p, "motif", 0.0f);
        poser (p, "basse_jeu", 0.0f);
        poser (p, "sortie", 1.0f);
        p.saisirCase (1, "", m, false);
        p.editorWidth = 1375;
        table (p);
        const auto liste = p.presetsUtilisateur();
        verifier (liste.size() == 1 && liste[0].nom == juce::String::fromUTF8 ("Mon morceau é") && liste[0].portee == PluginProcessor::presetTous,
                  "etape BF : le preset dans la liste", juce::String (static_cast<int> (liste.size())));
        verifier (! liste.empty() && p.rappelerPreset (liste[0], m), "etape BF : preset rappele", m);
        const auto apres = table (p);
        verifier (lire (p, "tonique") == 2.0f && lire (p, "motif") == 12.0f && lire (p, "basse_jeu") == 5.0f
                      && std::abs (lire (p, "poids_jazz") - 0.6f) < 0.006f && p.casesSaisies() == cases,
                  "etape BF : reglages et cases revenus");
        verifier (memesAccords (avant, apres), "etape BF : meme table apres le rappel");
        verifier (lire (p, "sortie") == 1.0f && p.editorWidth.load() == 1375, "etape BF : sortie et taille de l'instance gardees");
        // Aller-retour du texte (regle 21) : sauve, relu, resauve : le meme texte (hors nom).
        const auto t1 = p.textePreset ("x", PluginProcessor::presetTous, m);
        verifier (p.appliquerPreset (t1, m), "etape BF : texte relu", m);
        table (p);
        verifier (p.textePreset ("x", PluginProcessor::presetTous, m) == t1, "etape BF : aller-retour du texte, identique");
    }

    // 3. Un role : seuls ses reglages ; le reste du morceau ne bouge pas. Remplacer, renommer, refus nommes.
    {
        PluginProcessor p;
        p.choisirDossierPresets (dossier);
        poser (p, "basse_jeu", 5.0f); // Marchante
        poser (p, "basse_approche", 5.0f);
        verifier (p.sauverPreset ("Ma basse", PluginProcessor::roleBasse, false, m), "etape BF : preset de la basse sauve", m);
        verifier (! p.sauverPreset ("Ma basse", PluginProcessor::roleBasse, false, m) && m.contains (juce::String::fromUTF8 ("existe déjà")),
                  "etape BF : un nom pris est refuse", m);
        verifier (p.sauverPreset ("Ma basse", PluginProcessor::roleBasse, true, m), "etape BF : remplacer", m);
        verifier (! p.sauverPreset ("  ", PluginProcessor::roleBasse, false, m) && m.isNotEmpty(), "etape BF : nom vide refuse", m);
        verifier (p.sauverPreset (".cache", PluginProcessor::roleBasse, false, m) && dossier.getChildFile ("cache.compost").existsAsFile()
                      && p.sauverPreset ("CON", PluginProcessor::roleBasse, false, m) && dossier.getChildFile ("_CON.compost").existsAsFile(),
                  "etape BF : point de tete retire, nom reserve de Windows prefixe", m);
        dossier.getChildFile ("cache.compost").deleteFile();
        dossier.getChildFile ("_CON.compost").deleteFile();
        verifier (dossier.findChildFiles (juce::File::findFiles, false, "*.tmp").isEmpty(), "etape BF : aucun fichier temporaire laisse");
        poser (p, "basse_jeu", 1.0f);
        poser (p, "basse_approche", 0.0f);
        poser (p, "tonique", 4.0f);
        PluginProcessor::Preset basse;
        for (const auto& x : p.presetsUtilisateur())
            if (x.nom == "Ma basse")
                basse = x;
        verifier (basse.portee == PluginProcessor::roleBasse && p.rappelerPreset (basse, m) && lire (p, "basse_jeu") == 5.0f
                      && lire (p, "basse_approche") == 5.0f && lire (p, "tonique") == 4.0f,
                  "etape BF : rappel de la basse seule (tonique gardee)", m);
        verifier (p.renommerPreset (basse, "Basse marchante", m) && ! basse.fichier.exists()
                      && dossier.getChildFile ("Basse marchante.compost").existsAsFile() && p.presetCourant() == "Basse marchante",
                  "etape BF : renommer (fichier et nom courant)", m);
        PluginProcessor::Preset tous;
        for (const auto& x : p.presetsUtilisateur())
            if (x.portee == PluginProcessor::presetTous)
                tous = x;
        verifier (! p.renommerPreset (tous, "Basse marchante", m) && m.contains (juce::String::fromUTF8 ("existe déjà")), "etape BF : renommer vers un nom pris, refus", m);
        verifier (! p.renommerPreset (PluginProcessor::presetsUsine()[0], "x", m), "etape BF : un preset d'usine ne se renomme pas", m);
        // Un pupitre : sauve et rappelle un role, pas tous les roles.
        PluginProcessor pupitre;
        pupitre.choisirDossierPresets (dossier);
        poser (pupitre, "mode", 1.0f);
        verifier (! pupitre.sauverPreset ("Pupitre", PluginProcessor::presetTous, false, m) && m.contains ("chef"), "etape BF : pupitre, tous les roles refuse", m);
        verifier (! pupitre.rappelerPreset (tous, m) && m.contains ("chef"), "etape BF : pupitre, rappel de tous les roles refuse", m);
        verifier (pupitre.rappelerPreset ({ "Basse marchante", "Basse marchante", PluginProcessor::roleBasse, false,
                                            dossier.getChildFile ("Basse marchante.compost") }, m)
                      && lire (pupitre, "basse_jeu") == 5.0f,
                  "etape BF : pupitre, rappel d'un role (renvoye au chef comme un geste)", m);
    }

    // 4. Lecture tolerante : un preset d'avant (etat 8 : densite de melodie avant Rondes, reglages absents) se relit et se
    //    convertit ; un reglage inconnu est ignore ; un texte qui n'est pas un preset est refuse sans rien changer.
    {
        PluginProcessor p;
        poser (p, "melodie_ambitus", 20.0f);
        const juce::String ancien = "<?xml version=\"1.0\"?><COMPOST_PRESET version_preset=\"1\" nom=\"Ancien\" portee=\"tous\">"
                                    "<ETAT version_etat=\"8\"><PARAM id=\"tonique\" value=\"5\"/><PARAM id=\"melodie_densite\" value=\"2\"/>"
                                    "<PARAM id=\"reglage_futur\" value=\"3\"/></ETAT></COMPOST_PRESET>";
        const bool okAncien = p.appliquerPreset (ancien, m);
        verifier (okAncien && lire (p, "tonique") == 5.0f && lire (p, "melodie_densite") == 3.0f, "etape BF : preset d'un etat 8 converti", m);
        auto* amb = p.apvts.getParameter ("melodie_ambitus");
        verifier (amb != nullptr && std::abs (amb->getValue() - amb->getDefaultValue()) < 1.0e-4f, "etape BF : reglage absent du preset, son defaut");
        const juce::String role = "<COMPOST_PRESET version_preset=\"2\" nom=\"Futur\" portee=\"melodie\"><PARAM id=\"melodie_densite\" value=\"0\"/>"
                                  "<PARAM id=\"melodie_inconnu\" value=\"9\"/></COMPOST_PRESET>";
        verifier (p.appliquerPreset (role, m) && lire (p, "melodie_densite") == 0.0f && lire (p, "tonique") == 5.0f,
                  "etape BF : preset de role d'une version d'apres, reglage inconnu ignore", m);
        verifier (! p.appliquerPreset ("pas un preset", m) && ! p.appliquerPreset ("<COMPOST_PRESET portee=\"orgue\"/>", m)
                      && ! p.appliquerPreset ("<COMPOST_PRESET portee=\"tous\"/>", m) && lire (p, "tonique") == 5.0f,
                  "etape BF : textes faux refuses, rien ne change", m);
        // Le nom du preset courant est garde avec le morceau.
        juce::MemoryBlock b;
        p.getStateInformation (b);
        PluginProcessor q;
        q.setStateInformation (b.getData(), static_cast<int> (b.getSize()));
        verifier (q.presetCourant() == "Futur", "etape BF : le preset courant garde dans l'etat", q.presetCourant());
    }

    // 5. Usine : chaque preset pose son style seul et ses reglages ; mesures (la piece change, critique) ; MP3 si capture.
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    {
        PluginProcessor p;
        const auto defaut = table (p);
        const auto remarques = [] (const Table& t) { return t.nbRemarques + t.remarquesEnTrop; };
        if (capture.isNotEmpty())
        {
            juce::String e;
            p.ecrireCycle (juce::File (capture).getChildFile ("bf-00-defaut.mid"), 110.0, e);
        }
        std::printf ("  MESURE etape BF : defaut %s, %d remarques\n", p.grilleTexte().toRawUTF8(), remarques (defaut));
        int differentes = 0, styleSeul = 0, n = 0;
        for (const auto& u : PluginProcessor::presetsUsine())
        {
            ++n;
            const bool ok = p.rappelerPreset (u, m);
            const auto t = table (p);
            bool seul = ok;
            for (int k = 0; k < nbStylesPeses; ++k)
            {
                const float w = lire (p, idsPoids[k]);
                seul = seul && (w > 0.5f) == (stylesPeses[k] == std::string (stylesPeses[n - 1]));
            }
            styleSeul += seul ? 1 : 0;
            const bool autre = ! memesAccords (t, defaut) || lire (p, "motif") != 0.0f;
            differentes += autre ? 1 : 0;
            std::printf ("  MESURE etape BF : %-18s %s %s | %s | %d remarques\n", u.nom.toRawUTF8(),
                         PluginProcessor::nomsDesNotes()[juce::roundToInt (lire (p, "tonique"))].toRawUTF8(),
                         PluginProcessor::nomsDesModes()[juce::roundToInt (lire (p, "gamme"))].toRawUTF8(), p.grilleTexte().toRawUTF8(),
                         remarques (t));
            verifier (ok && p.presetCourant() == u.nom, (std::string ("etape BF : usine ") + u.id.toStdString()).c_str(), m);
            if (capture.isNotEmpty())
            {
                juce::String e;
                p.ecrireCycle (juce::File (capture).getChildFile (juce::String ("bf-") + juce::String (n).paddedLeft ('0', 2) + "-"
                                                                  + u.id.fromFirstOccurrenceOf ("usine-", false, false) + ".mid"),
                               110.0, e);
            }
        }
        verifier (styleSeul == n, "etape BF : chaque preset d'usine allume son style seul", juce::String (styleSeul) + " / " + juce::String (n));
        verifier (differentes == n, "etape BF : chaque preset d'usine change la piece", juce::String (differentes) + " / " + juce::String (n));
        std::printf ("  MESURE etape BF : %d / %d presets d'usine changent la piece, %d / %d n'allument que leur style\n", differentes, n, styleSeul, n);
    }

    // 6. L'editeur : le menu (usine, les miens, Sauver, Renommer, dossier), le panneau Sauver ; captures (COMPOST_CAPTURE).
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto echelles = [&] (PluginEditor& e, juce::Component& c, const char* prefixe)
    {
        for (const float k : { 0.75f, 1.0f, 1.5f })
        {
            e.choisirEchelle (k);
            e.adapter();
            e.cycleInterne().actualiser();
            ecrire (c, (std::string (prefixe) + (k < 0.8f ? "-75.png" : (k < 1.2f ? "-100.png" : "-150.png"))).c_str(),
                    k > 0.8f && k < 1.2f ? 2.0f : 1.0f);
        }
        e.choisirEchelle (1.0f);
        e.adapter();
    };
    {
        PluginProcessor p;
        p.choisirDossierPresets (dossier);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* e = dynamic_cast<PluginEditor*> (ed.get());
        if (e == nullptr)
        {
            verifier (false, "etape BF : editeur");
            return;
        }
        e->adapter();
        e->releverPresets();
        verifier (e->boutonTitre().isVisible() && e->boutonTitre().getButtonText() == "Compost", "etapes BF et DG : les presets dans le menu du titre");
        const auto compter = [&]
        {
            // Etape EB : le panneau des presets (actions, banque, les miens).
            const auto l = e->listePresets();
            std::array<int, 3> n { l.avecMiens ? 3 : 0, 0, static_cast<int> (l.miens.size()) };
            for (const auto& g : l.groupes)
                n[1] += static_cast<int> (g.articles.size());
            return n;
        };
        const auto n0 = compter();
        verifier (n0[0] == 3 && n0[1] == static_cast<int> (PluginProcessor::banquePrincipale().size()) && n0[2] == static_cast<int> (p.presetsUtilisateur().size()),
                  "etape DG : le menu du titre liste la banque et les actions, sans doublon", juce::String (n0[0]) + " " + juce::String (n0[1]) + " " + juce::String (n0[2]));
        const size_t premier = 0; // le premier preset de la banque
        e->choisirDansMenuPresets (1000 + static_cast<int> (premier));
        table (p);
        e->releverPresets();
        verifier (p.principalCourant() == PluginProcessor::banquePrincipale()[premier].id && e->boutonTitre().getButtonText() == PluginProcessor::banquePrincipale()[premier].nom,
                  "etape DG : le menu du titre pose un preset de la banque", e->boutonTitre().getButtonText());
        echelles (*e, *ed, "compost-bf-chef");
        e->choisirDansMenuPresets (1); // Sauver...
        verifier (e->panneauPresets().isVisible() && e->champNomPreset().getText() == PluginProcessor::banquePrincipale()[premier].nom,
                  "etape BF : Sauver ouvre le panneau, nom propose", e->champNomPreset().getText());
        e->champNomPreset().setText ("Jazz du soir", juce::sendNotification);
        e->cransPorteePreset().curseur.setValue (0.0, juce::dontSendNotification);
        ecrire (*ed, "compost-bf-chef-sauver-100.png", 2.0f);
        e->validerPanneauPreset();
        verifier (! e->panneauPresets().isVisible() && dossier.getChildFile ("Jazz du soir.compost").existsAsFile(),
                  "etape BF : Sauver ecrit le fichier et ferme", e->messagePresetVu());
        e->choisirDansMenuPresets (1);
        e->champNomPreset().setText ("Jazz du soir", juce::sendNotification);
        e->validerPanneauPreset();
        verifier (e->panneauPresets().isVisible() && e->messagePresetVu().contains ("Remplacer") && e->boutonValiderPreset().getButtonText() == "Remplacer",
                  "etape BF : nom pris, le bouton propose Remplacer", e->messagePresetVu());
        ecrire (*ed, "compost-bf-chef-remplacer-100.png", 2.0f);
        e->validerPanneauPreset();
        verifier (! e->panneauPresets().isVisible(), "etape BF : second clic, remplace");
        e->choisirDansMenuPresets (2); // Renommer
        e->champNomPreset().setText ("Jazz de nuit", juce::sendNotification);
        e->validerPanneauPreset();
        verifier (dossier.getChildFile ("Jazz de nuit.compost").existsAsFile() && ! dossier.getChildFile ("Jazz du soir.compost").exists(),
                  "etape BF : Renommer depuis le menu");
        e->releverPresets();
        verifier (compter()[2] == n0[2] + 1 && e->boutonTitre().getButtonText() == "Jazz de nuit", "etape DG : le mien est dans le menu du titre, qui porte son nom",
                  e->boutonTitre().getButtonText());
        p.editorBeingDeleted (ed.get());
    }
    {
        Banc pupitre;
        pupitre.plugin->choisirDossierPresets (dossier);
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (partieMelodie));
        std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
        if (auto* e = dynamic_cast<PluginEditor*> (edP.get()))
        {
            e->adapter();
            echelles (*e, *edP, "compost-bf-pupitre");
            e->choisirDansMenuPresets (1);
            verifier (e->panneauPresets().isVisible() && ! e->cransPorteePreset().isEnabled() && e->cransPorteePreset().choisie() == 1,
                      "etape BF : pupitre, Sauver garde le role seul");
            ecrire (*edP, "compost-bf-pupitre-sauver-100.png", 2.0f);
        }
        pupitre.plugin->editorBeingDeleted (edP.get());
    }
    dossier.deleteRecursively();
}


// Etape BG (CHAINE-7.md, palier 6) : sortie OSC vers VJ et lumiere. Coupee par defaut ; paquets OSC 1.0 ; un recepteur de
// test (une prise UDP locale) recoit le depart, chaque temps, chaque accord (chiffrage, fonction, tension) et chaque note
// par role, autant de notes que le MIDI ; aucune allocation dans processBlock ; etat garde, preset sans effet.
namespace osc_test
{
struct Message
{
    std::string adresse, types;
    std::vector<int> entiers;
    std::vector<float> reels;
    std::vector<std::string> chaines;
};
bool lireChaine (const char* d, int n, int& i, std::string& s)
{
    s.clear();
    while (i < n && d[i] != 0)
        s += d[i++];
    if (i >= n)
        return false;
    i = (i + 4) & ~3;
    return i <= n;
}
std::int32_t lireEntier (const unsigned char* d) { return static_cast<std::int32_t> ((std::uint32_t (d[0]) << 24) | (std::uint32_t (d[1]) << 16) | (std::uint32_t (d[2]) << 8) | d[3]); }
bool lire (const char* d, int n, Message& m)
{
    int i = 0;
    if (! lireChaine (d, n, i, m.adresse) || ! lireChaine (d, n, i, m.types) || m.types.empty() || m.types[0] != ',')
        return false;
    for (size_t k = 1; k < m.types.size(); ++k)
    {
        const char t = m.types[k];
        if (t == 'i' || t == 'f')
        {
            if (i + 4 > n)
                return false;
            const auto v = lireEntier (reinterpret_cast<const unsigned char*> (d + i));
            i += 4;
            if (t == 'i')
                m.entiers.push_back (v);
            else
            {
                float f;
                std::memcpy (&f, &v, 4);
                m.reels.push_back (f);
            }
        }
        else if (t == 's')
        {
            std::string c;
            if (! lireChaine (d, n, i, c))
                return false;
            m.chaines.push_back (c);
        }
        else
            return false;
    }
    return i == n && (i & 3) == 0;
}
std::vector<Message> recevoir (juce::DatagramSocket& prise, int attente)
{
    std::vector<Message> r;
    char tampon[1024];
    while (prise.waitUntilReady (true, attente) == 1)
    {
        const int n = prise.read (tampon, sizeof tampon, false);
        if (n <= 0)
            break;
        Message m;
        if (lire (tampon, n, m))
            r.push_back (m);
        else
            r.push_back ({ "?illisible", "", {}, {}, {} });
        attente = 300;
    }
    return r;
}
} // namespace osc_test

void etapeBG()
{
    using namespace osc_test;

    // 1. Coupee par defaut, adresse 127.0.0.1:9000 ; lecture de l'adresse.
    {
        PluginProcessor p;
        verifier (! p.oscActif.load() && p.osc.adresse() == "127.0.0.1:9000" && p.osc.etat() == SortieOsc::Etat::coupe,
                  "etape BG : OSC coupe par defaut, 127.0.0.1:9000");
        juce::String h;
        int port = 0;
        const bool bons = SortieOsc::lireAdresse ("192.168.1.20:8000", h, port) && h == "192.168.1.20" && port == 8000
                          && SortieOsc::lireAdresse (" regie.local : 7000 ", h, port) && h == "regie.local" && port == 7000;
        const bool refuses = ! SortieOsc::lireAdresse ("127.0.0.1", h, port) && ! SortieOsc::lireAdresse (":9000", h, port)
                             && ! SortieOsc::lireAdresse ("hote:0", h, port) && ! SortieOsc::lireAdresse ("hote:70000", h, port)
                             && ! SortieOsc::lireAdresse ("hote:9a", h, port) && ! SortieOsc::lireAdresse ("", h, port);
        verifier (bons && refuses, "etape BG : adresse hote:port lue, les fausses refusees");
        verifier (! p.osc.choisir ("pas une adresse") && p.osc.adresse() == "127.0.0.1:9000", "etape BG : adresse fausse, l'ancienne reste");
    }

    // 2. Paquets OSC 1.0 (alignes sur 4 octets, gros-boutiste), relus par le lecteur du recepteur.
    {
        SortieOsc::Evenement e;
        e.type = SortieOsc::Type::accord;
        e.a = 3;
        e.f = 0.25f;
        std::strcpy (e.texte, "V7");
        std::strcpy (e.fonction, "D");
        char t[256];
        const int n = SortieOsc::encoder (e, t, sizeof t);
        Message m;
        const bool accord = n > 0 && lire (t, n, m) && m.adresse == "/compost/accord" && m.types == ",ssfi" && m.chaines.size() == 2
                            && m.chaines[0] == "V7" && m.chaines[1] == "D" && m.reels.size() == 1 && m.reels[0] == 0.25f && m.entiers == std::vector<int> { 3 };
        // "/compost/accord" : 15 octets + zero = 16 ; ",ssfi" : 8 ; "V7" : 4 ; "D" : 4 ; f : 4 ; i : 4.
        verifier (accord && n == 40, "etape BG : paquet /compost/accord", juce::String (n));
        SortieOsc::Evenement note;
        note.type = SortieOsc::Type::note;
        note.a = 10;
        note.b = 36;
        note.c = 100;
        Message mn;
        const int nn = SortieOsc::encoder (note, t, sizeof t);
        verifier (nn > 0 && lire (t, nn, mn) && mn.adresse == "/compost/batterie/note" && mn.entiers == std::vector<int> { 36, 100 },
                  "etape BG : note de batterie, canal 10");
        note.a = 7; // canal sans role : rien
        verifier (SortieOsc::encoder (note, t, sizeof t) == 0 && SortieOsc::encoder (e, t, 20) == 0,
                  "etape BG : canal sans role ou tampon trop petit, aucun paquet");
    }

    // 3. Un recepteur de test : tous les roles, 4 s de lecture a 140 BPM.
    juce::DatagramSocket prise (false);
    const bool lie = prise.bindToPort (0, "127.0.0.1");
    verifier (lie && prise.getBoundPort() > 0, "etape BG : recepteur de test sur une prise locale");
    if (! lie)
        return;
    {
        Banc b;
        b.quatreVoix = false;
        b.regler ("sortie", 1.0f);
        for (const char* m : { "muet_arpege", "muet_melodie", "muet_batterie", "muet_nappe", "muet_contrechant", "muet_fx" })
            b.regler (m, 0.0f);
        b.plugin->chef().attendre (20000);
        verifier (b.plugin->osc.choisir ("127.0.0.1:" + juce::String (prise.getBoundPort())), "etape BG : adresse du recepteur");
        b.plugin->oscActif = true;
        b.plugin->osc.suivre (true);
        b.tete.lecture = false;
        b.secondes (0.1);
        b.tete.lecture = true;
        const long avant = sonde::compte.load();
        b.secondes (4.0);
        const long n = sonde::compte.load() - avant;
       #if COMPOST_SONDE
        verifier (n == 0, "etape BG : aucune allocation dans processBlock, OSC allume", juce::String (n) + " allocation(s)");
       #else
        juce::ignoreUnused (n);
       #endif
        b.tete.lecture = false;
        b.secondes (0.1);
        const auto recus = recevoir (prise, 3000);

        int transports = 0, premierTransport = -1, dernierTransport = -1, positions = 0, accords = 0, notes = 0, illisibles = 0;
        bool positionsSuivies = true, accordsBons = true, fonctionVue = false, tensionVue = false;
        int mesureAvant = 0, tempsAvant = 0;
        std::set<std::string> roles;
        const std::set<std::string> fonctions { "", "T", "S", "D", "Tx" };
        for (const auto& m : recus)
        {
            if (m.adresse == "?illisible")
                ++illisibles;
            else if (m.adresse == "/compost/transport" && m.entiers.size() == 1)
            {
                if (transports++ == 0)
                    premierTransport = m.entiers[0];
                dernierTransport = m.entiers[0];
            }
            else if (m.adresse == "/compost/position" && m.entiers.size() == 2 && m.reels.size() == 1)
            {
                const int mesure = m.entiers[0], temps = m.entiers[1];
                const bool suit = positions == 0 ? (mesure == 1 && temps == 1)
                                                 : (temps == tempsAvant + 1 && mesure == mesureAvant) || (temps == 1 && tempsAvant == 4 && mesure == mesureAvant + 1);
                positionsSuivies = positionsSuivies && suit && std::abs (m.reels[0] - 140.0f) < 0.01f;
                mesureAvant = mesure;
                tempsAvant = temps;
                ++positions;
            }
            else if (m.adresse == "/compost/accord" && m.chaines.size() == 2 && m.reels.size() == 1 && m.entiers.size() == 1)
            {
                accordsBons = accordsBons && ! m.chaines[0].empty() && fonctions.count (m.chaines[1]) == 1 && m.reels[0] >= 0.0f
                              && m.reels[0] <= 1.0f && m.entiers[0] >= 1;
                fonctionVue = fonctionVue || ! m.chaines[1].empty();
                tensionVue = tensionVue || m.reels[0] > 0.0f;
                ++accords;
            }
            else if (m.adresse.rfind ("/compost/", 0) == 0 && m.adresse.size() > 14 && m.adresse.substr (m.adresse.size() - 5) == "/note"
                     && m.entiers.size() == 2)
            {
                roles.insert (m.adresse.substr (9, m.adresse.size() - 14));
                ++notes;
            }
            else
                ++illisibles;
        }
        std::printf ("  MESURE etape BG : 4 s a 140 BPM, tous les roles : %d messages (%d temps, %d accords, %d notes, %d transports), %u perdus\n",
                     static_cast<int> (recus.size()), positions, accords, notes, transports, b.plugin->osc.perdus());
        // 4 s a 140 BPM : 9,33 noires, donc 10 temps annonces (le premier au depart).
        verifier (illisibles == 0 && transports == 2 && premierTransport == 1 && dernierTransport == 0,
                  "etape BG : depart et arret recus, tout se lit",
                  juce::String (recus.size()) + " recus, " + juce::String (illisibles) + " illisibles, " + juce::String (transports) + " transports");
        verifier (positions == 10 && positionsSuivies, "etape BG : chaque temps, mesure et temps qui se suivent, tempo",
                  juce::String (positions) + " temps");
        verifier (accords >= 2 && accordsBons && fonctionVue && tensionVue, "etape BG : accords avec chiffrage, fonction, tension",
                  juce::String (accords) + " accords");
        verifier (notes == static_cast<int> (b.evenements.size()) && roles.count ("basse") == 1 && roles.count ("accords") == 1
                      && roles.count ("melodie") == 1 && roles.count ("batterie") == 1,
                  "etape BG : autant de notes OSC que de notes MIDI, par role",
                  juce::String (notes) + " / " + juce::String (static_cast<int> (b.evenements.size())));
        verifier (b.plugin->osc.envoyes() == static_cast<std::uint32_t> (recus.size()) && b.plugin->osc.perdus() == 0,
                  "etape BG : rien de perdu", juce::String (b.plugin->osc.envoyes()) + " envoyes");

        // Essai : un message /compost/essai, meme a l'arret.
        b.plugin->osc.essai();
        const auto essai = recevoir (prise, 3000);
        verifier (essai.size() == 1 && essai[0].adresse == "/compost/essai" && essai[0].chaines == std::vector<std::string> { "Compost" },
                  "etape BG : bouton Essai");

        // Coupee en pleine lecture : l'arret et la fin de chaque note allumee partent une fois, puis plus rien.
        b.tete.lecture = true;
        b.secondes (1.0);
        juce::Thread::sleep (100);
        b.plugin->oscActif = false;
        b.plugin->osc.suivre (false);
        b.secondes (0.2);
        const auto avantCoupe = recevoir (prise, 1000);
        std::map<std::string, int> tenues;
        for (const auto& m : avantCoupe)
            if (m.entiers.size() == 2 && m.adresse.size() > 5 && m.adresse.substr (m.adresse.size() - 5) == "/note")
                tenues[m.adresse + "/" + std::to_string (m.entiers[0])] = m.entiers[1] > 0 ? 1 : 0; // allumee ou eteinte, la derniere fois
        bool equilibre = true;
        for (const auto& [cle, n] : tenues)
            equilibre = equilibre && n == 0;
        verifier (! avantCoupe.empty() && avantCoupe.back().adresse == "/compost/transport" && avantCoupe.back().entiers == std::vector<int> { 0 } && equilibre,
                  "etape BG : coupee en lecture, l'arret et la fin des notes partent", juce::String (static_cast<int> (avantCoupe.size())) + " recus");
        b.secondes (1.0);
        verifier (recevoir (prise, 500).empty(), "etape BG : coupe, plus rien ne part");

        // Rallumee en pleine lecture : le depart, puis l'accord en cours, sans attendre l'accord suivant.
        b.plugin->oscActif = true;
        b.plugin->osc.suivre (true);
        b.secondes (0.3);
        const auto rallume = recevoir (prise, 1000);
        verifier (rallume.size() >= 3 && rallume[0].adresse == "/compost/transport" && rallume[0].entiers == std::vector<int> { 1 }
                      && std::any_of (rallume.begin(), rallume.end(), [] (const Message& m) { return m.adresse == "/compost/accord"; }),
                  "etape BG : rallumee en lecture, depart et accord en cours");
        b.plugin->oscActif = false;
        b.plugin->osc.suivre (false);
        b.secondes (0.2);
        recevoir (prise, 500);
    }

    // 3 bis. Mesure a 3/4 : temps 1 a 3. Pupitre : ses notes seulement (transport, temps et accords viennent du chef).
    {
        Banc chef;
        chef.tete.numerateur = 3;
        chef.plugin->chef().attendre (20000);
        chef.plugin->osc.choisir ("127.0.0.1:" + juce::String (prise.getBoundPort()));
        chef.plugin->oscActif = true;
        chef.plugin->osc.suivre (true);
        chef.secondes (3.0);
        chef.plugin->oscActif = false;
        chef.plugin->osc.suivre (false);
        int positions = 0, tempsMax = 0;
        bool suite = true;
        int ta = 0, ma = 0;
        for (const auto& m : recevoir (prise, 1000))
            if (m.adresse == "/compost/position")
            {
                const int mesure = m.entiers[0], t = m.entiers[1];
                suite = suite && (positions == 0 ? (mesure == 1 && t == 1) : ((t == ta + 1 && mesure == ma) || (t == 1 && ta == 3 && mesure == ma + 1)));
                tempsMax = std::max (tempsMax, t);
                ta = t;
                ma = mesure;
                ++positions;
            }
        verifier (positions == 8 && suite && tempsMax == 3, "etape BG : 3/4, trois temps par mesure", juce::String (positions) + " temps");

        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (compost_plugin::partieMelodie));
        pupitre.plugin->osc.choisir ("127.0.0.1:" + juce::String (prise.getBoundPort()));
        pupitre.plugin->oscActif = true;
        pupitre.plugin->osc.suivre (true);
        chef.tete.numerateur = 4;
        chef.secondes (0.5);
        pupitre.secondes (4.0);
        pupitre.tete.lecture = false;
        pupitre.secondes (0.1);
        pupitre.plugin->oscActif = false;
        pupitre.plugin->osc.suivre (false);
        int notes = 0, autres = 0;
        for (const auto& m : recevoir (prise, 1000))
            (m.adresse == "/compost/melodie/note" ? notes : autres)++;
        verifier (notes > 0 && notes == static_cast<int> (pupitre.evenements.size()) && autres == 0, "etape BG : pupitre, ses notes seules",
                  juce::String (notes) + " notes, " + juce::String (autres) + " autres, " + juce::String (static_cast<int> (pupitre.evenements.size())) + " MIDI");
    }

    // 4. Export hors temps reel : rien ne part.
    {
        Banc b;
        b.plugin->chef().attendre (20000);
        b.plugin->osc.choisir ("127.0.0.1:" + juce::String (prise.getBoundPort()));
        b.plugin->oscActif = true;
        b.plugin->osc.suivre (true);
        b.plugin->setNonRealtime (true);
        b.secondes (1.0);
        verifier (recevoir (prise, 500).empty(), "etape BG : export hors temps reel, aucun envoi");
    }

    // 5. Etat : garde l'OSC ; un etat d'avant (sans osc_*) le laisse coupe ; un preset rappele n'y touche pas.
    {
        PluginProcessor a;
        a.oscActif = true;
        a.osc.choisir ("10.0.0.5:7001");
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        PluginProcessor b;
        b.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        verifier (b.oscActif.load() && b.osc.adresse() == "10.0.0.5:7001", "etape BG : OSC garde dans l'etat");

        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        xml->removeAttribute ("osc_actif");
        xml->setAttribute ("osc_adresse", "illisible");
        juce::MemoryBlock ancien;
        juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
        PluginProcessor c;
        c.setStateInformation (ancien.getData(), static_cast<int> (ancien.getSize()));
        verifier (! c.oscActif.load() && c.osc.adresse() == "127.0.0.1:9000", "etape BG : etat d'avant ou adresse illisible, OSC coupe par defaut");

        juce::String m;
        const auto usine = PluginProcessor::presetsUsine();
        verifier (! usine.empty() && b.rappelerPreset (usine[1], m) && b.oscActif.load() && b.osc.adresse() == "10.0.0.5:7001",
                  "etape BG : un preset rappele garde l'OSC de l'instance", m);
    }

    // 6. Fonctions de la table : la tonique est T, une dominante D (theorie de Quinn ou celle du style).
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        p.rafraichirTableAffichee();
        const auto t = p.tableAffichee();
        bool toutes = t.cases > 0, tension = false;
        for (int k = 0; k < t.cases; ++k)
        {
            const std::string f (t.fonctions[k]);
            toutes = toutes && (f == "T" || f == "S" || f == "D" || f == "Tx" || f.empty());
            tension = tension || t.tension[k] > 0;
            const std::string ch (t.chiffrages[k]);
            if (ch == "i" || ch == "I")
                toutes = toutes && f == "T";
            if (ch == "V" || ch == "V7")
                toutes = toutes && f == "D";
        }
        verifier (toutes && tension, "etape BG : fonction et tension de chaque case de la table");
    }

    // 7. L'editeur : Preferences, ligne OSC (Coupe / Allume, Essai) et adresse ; captures (COMPOST_CAPTURE).
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const std::string& nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto echelles = [&] (PluginEditor& e, juce::Component& c, const std::string& prefixe)
    {
        for (const float k : { 0.75f, 1.0f, 1.5f })
        {
            e.choisirEchelle (k);
            e.adapter();
            e.ouvrirPreferences (true);
            ecrire (c, prefixe + (k < 0.8f ? "-75.png" : (k < 1.2f ? "-100.png" : "-150.png")), k > 0.8f && k < 1.2f ? 2.0f : 1.0f);
        }
        e.choisirEchelle (1.0f);
        e.adapter();
    };
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* e = dynamic_cast<PluginEditor*> (ed.get());
        if (e == nullptr)
        {
            verifier (false, "etape BG : editeur");
            return;
        }
        e->adapter();
        e->ouvrirPreferences (true);
        verifier (e->panneauPreferences().isParentOf (&e->menuOsc()) && e->panneauPreferences().isVisible() && e->ligneOscVisible()
                      && e->menuOsc().getSelectedId() == 1 && e->champAdresseOsc().getText() == "127.0.0.1:9000" && ! e->boutonEssaiOsc().isEnabled(),
                  "etape BG : Preferences, OSC coupe et son adresse");
        echelles (*e, *ed, "compost-bg-chef-preferences");
        e->menuOsc().setSelectedId (2, juce::sendNotificationSync);
        e->champAdresseOsc().setText ("192.168.1.20:7000", juce::dontSendNotification);
        if (e->champAdresseOsc().onReturnKey)
            e->champAdresseOsc().onReturnKey();
        e->releverOsc();
        verifier (p.oscActif.load() && p.osc.adresse() == "192.168.1.20:7000" && e->boutonEssaiOsc().isEnabled(),
                  "etape BG : Allume et adresse depuis les Preferences", p.osc.adresse());
        e->champAdresseOsc().setText ("rien", juce::dontSendNotification);
        if (e->champAdresseOsc().onReturnKey)
            e->champAdresseOsc().onReturnKey();
        verifier (p.osc.adresse() == "192.168.1.20:7000" && e->champAdresseOsc().getText() == "192.168.1.20:7000",
                  "etape BG : adresse illisible refusee, l'ancienne revient");
        ecrire (*ed, "compost-bg-chef-allume-100.png", 2.0f);
        e->menuOsc().setSelectedId (1, juce::sendNotificationSync);
        verifier (! p.oscActif.load(), "etape BG : Coupe depuis les Preferences");
        p.editorBeingDeleted (ed.get());
    }
    {
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (compost_plugin::partieMelodie));
        std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
        if (auto* e = dynamic_cast<PluginEditor*> (edP.get()))
        {
            e->adapter();
            e->ouvrirPreferences (true);
            verifier (e->panneauPreferences().isVisible() && e->panneauPreferences().isParentOf (&e->champAdresseOsc()) && e->ligneOscVisible(), "etape BG : pupitre, OSC dans les Preferences");
            echelles (*e, *edP, "compost-bg-pupitre-preferences");
        }
        pupitre.plugin->editorBeingDeleted (edP.get());
    }
}

/** Etape BH (chaine 7, palier 6 ; regle accordage-micro) : accordage, sortie MPE et molette par canal. */
void etapeBH()
{
    using namespace compost_plugin;
    // 1. Les deux reglages : en fin de liste, Tempere et MPE par defaut, sauves et relus ; la sortie est a l'instance.
    {
        PluginProcessor p;
        const auto& params = p.getParameters();
        auto* a = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("accordage"));
        auto* m = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("micro_sortie"));
        bool instance = false, sortieInstance = false;
        for (int k = 0; PluginProcessor::reglagesInstance[k] != nullptr; ++k)
        {
            instance = instance || std::string (PluginProcessor::reglagesInstance[k]) == "accordage";
            sortieInstance = sortieInstance || std::string (PluginProcessor::reglagesInstance[k]) == "micro_sortie";
        }
        // Etape CF : les cinq reglages des FX viennent apres eux.
        const bool forme = a != nullptr && m != nullptr && params.size() >= 15 && params[params.size() - 15] == a && params[params.size() - 14] == m /* etape DB puis les phrases : huit reglages apres */
                           && a->choices.size() == nbAccordages && m->choices.size() == 2 && a->getIndex() == 0 && m->getIndex() == 0;
        if (a != nullptr && m != nullptr)
        {
            a->setValueNotifyingHost (a->convertTo0to1 (3.0f));
            m->setValueNotifyingHost (m->convertTo0to1 (1.0f));
        }
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor r;
        r.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        auto* ar = dynamic_cast<juce::AudioParameterChoice*> (r.apvts.getParameter ("accordage"));
        auto* mr = dynamic_cast<juce::AudioParameterChoice*> (r.apvts.getParameter ("micro_sortie"));
        verifier (forme && ! instance && sortieInstance && ar != nullptr && mr != nullptr && ar->getIndex() == 3 && mr->getIndex() == 1,
                  "etape BH : accordage et micro_sortie en fin de liste, Tempere et MPE, sauves et relus ; la sortie reste a l'instance");
    }

    // 2. La table du chef porte l'accordage : la mineur (defaut) en juste, do = b3 = 6/5.
    {
        Reglages r;
        r.accordage = 3;
        std::string erreur;
        const auto texte = recetteDe (compost_plugin::baseEmbarquee(), r, erreur);
        Table t;
        const bool ok = composerTable (compost_plugin::baseEmbarquee(), r, t, erreur);
        verifier (texte.find ("\"accordage\": \"juste\"") != std::string::npos && ok && t.accordage == 3 && std::abs (t.ecarts[9]) < 0.01f
                      && std::abs (t.ecarts[0] - 15.641f) < 0.01f && std::abs (t.ecarts[4] - 1.955f) < 0.01f,
                  "etape BH : la recette et la table du chef portent l'accordage (la mineur juste : do +15,64, mi +1,96)", erreur);
        r.accordage = 0;
        Table t0;
        composerTable (compost_plugin::baseEmbarquee(), r, t0, erreur);
        bool zeros = t0.accordage == 0;
        for (const float e : t0.ecarts)
            zeros = zeros && e == 0.0f;
        verifier (zeros && recetteDe (compost_plugin::baseEmbarquee(), r, erreur).find ("accordage") == std::string::npos, "etape BH : tempere, aucun ecart ni champ");
    }

    // Lecture : un chef qui joue tous les roles, sous un accordage, dans une sortie.
    const auto jouer = [&] (int accordage, int sortie, std::initializer_list<const char*> muets, double secondes, int bloc = 512)
    {
        auto b = std::make_unique<Banc> (bloc);
        b->quatreVoix = false;
        b->regler ("sortie", 1.0f);
        for (const char* id : muets)
            b->regler (id, 1.0f);
        b->regler ("accordage", static_cast<float> (accordage));
        b->regler ("micro_sortie", static_cast<float> (sortie));
        b->plugin->chef().attendre (20000);
        b->secondes (secondes);
        return b;
    };
    // La molette en vigueur sur un canal juste avant l'evenement de note de rang "rang".
    const auto moletteAvant = [] (const Banc& b, int canal, size_t rang)
    {
        int v = -1;
        for (const auto& w : b.molettes)
            if (w.canal == canal && static_cast<size_t> (w.rang) <= rang)
                v = w.valeur;
        return v;
    };

    // 3. Tempere (defaut) : rien ne change, ni molette ni canal.
    {
        const auto b = jouer (0, 0, {}, 3.0);
        bool canaux = true;
        for (const auto& e : b->evenements)
            canaux = canaux && (e.canal <= 6 || e.canal == 10);
        verifier (b->molettes.empty() && canaux && ! b->plugin->micro.enMarche(), "etape BH : tempere, sortie d'avant (canaux des roles, aucune molette)");
    }

    // 4. Juste en MPE : annonce de la zone, une note par canal membre, molette de son ecart avant chaque note.
    {
        const long allocs0 = sonde::compte.load();
        auto b = jouer (3, 0, {}, 8.0);
        const long allocs = sonde::compte.load() - allocs0;
        const auto t = b->plugin->tableVue();
        bool annonce = false;
        for (size_t i = 0; i + 2 < b->controles.size(); ++i)
            annonce = annonce || (b->controles[i].canal == 1 && b->controles[i].numero == 101 && b->controles[i].valeur == 0 && b->controles[i + 1].numero == 100
                                  && b->controles[i + 1].valeur == 6 && b->controles[i + 2].numero == 6 && b->controles[i + 2].valeur == 15);
        int etendues = 0;
        for (size_t i = 0; i + 2 < b->controles.size(); ++i)
            etendues += b->controles[i].canal >= 2 && b->controles[i].numero == 100 && b->controles[i].valeur == 0 && b->controles[i + 1].numero == 6
                                && b->controles[i + 1].valeur == 48 ? 1 : 0;
        int notes = 0, justes = 0, batterie = 0, horsZone = 0, partagees = 0;
        std::map<int, int> sonnent; // canal -> notes ouvertes
        for (size_t i = 0; i < b->evenements.size(); ++i)
        {
            const auto& e = b->evenements[i];
            if (e.canal == 10)
            {
                batterie += e.on ? 1 : 0;
                continue;
            }
            if (! e.on)
            {
                --sonnent[e.canal];
                continue;
            }
            ++notes;
            horsZone += e.canal < 2 ? 1 : 0;
            partagees += sonnent[e.canal] > 0 ? 1 : 0;
            ++sonnent[e.canal];
            const int attendu = compost::valeurBend (t.ecarts[e.hauteur % 12] / 100.0, 48);
            justes += moletteAvant (*b, e.canal, i) == attendu ? 1 : 0;
        }
        verifier (t.accordage == 3 && annonce && etendues >= 14 && notes > 20 && justes == notes && horsZone == 0 && partagees == 0 && batterie > 0,
                  "etape BH : juste en MPE, zone annoncee (RPN 6 = 15, RPN 0 = 48 sauf sur le 10), chaque note sur un canal membre libre avec la molette de son ecart, batterie sur 10",
                  juce::String (notes) + " notes, " + juce::String (justes) + " justes, " + juce::String (horsZone) + " hors zone, " + juce::String (partagees) + " partagees");
        verifier (allocs == 0, "etape BH : aucune allocation dans processBlock (MPE)", juce::String (allocs));
        // L'hote rappelle prepareToPlay en lecture (taille de bloc) : ce qui sonnait accorde s'arrete quand meme.
        b->plugin->prepareToPlay (48000.0, 512);
        b->secondes (1.0);
        // Arret : tout se relache, aucune note pendante sur un canal membre.
        b->tete.lecture = false;
        b->secondes (0.5);
        verifier (b->tenues() == 0, "etape BH : a l'arret, aucune note pendante (MPE)", juce::String (b->tenues()));
        // Retour au tempere : les molettes reviennent au centre, les notes reprennent le canal de leur role.
        b->tete.lecture = true;
        b->regler ("accordage", 0.0f);
        b->plugin->chef().attendre (20000);
        const auto avant = b->evenements.size();
        b->secondes (4.0);
        bool centre = false, roles = true;
        for (const auto& w : b->molettes)
            centre = centre || w.valeur == compost::centreBend;
        for (size_t i = avant; i < b->evenements.size(); ++i)
            roles = roles && (b->evenements[i].canal <= 6 || b->evenements[i].canal == 10 || ! b->evenements[i].on);
        verifier (centre && roles && ! b->plugin->micro.enMarche(), "etape BH : retour au tempere, molettes au centre, canaux des roles");
    }

    // 5. Molette par canal : une ligne seule (melodie) est juste ; la glissade de la melodie se coupe.
    {
        auto b = jouer (2, 1, { "muet_basse", "muet_accords", "muet_arpege", "muet_batterie", "muet_nappe", "muet_contrechant", "muet_fx" }, 0.1);
        b->regler ("melodie_bend", 7.0f);
        b->regler ("melodie_densite", 2.0f); // noires
        b->plugin->chef().attendre (20000);
        b->recevoirLaTable();
        b->secondes (8.0);
        const auto t = b->plugin->tableVue();
        int notes = 0, justes = 0;
        for (size_t i = 0; i < b->evenements.size(); ++i)
        {
            const auto& e = b->evenements[i];
            if (! e.on)
                continue;
            ++notes;
            justes += e.canal == PluginProcessor::roleMelodie + 1 && moletteAvant (*b, e.canal, i) == compost::valeurBend (t.ecarts[e.hauteur % 12] / 100.0, 2) ? 1 : 0;
        }
        std::set<int> valeurs;
        for (int k = 0; k < 12; ++k)
            valeurs.insert (compost::valeurBend (t.ecarts[k] / 100.0, 2));
        valeurs.insert (compost::centreBend);
        bool sansGlissade = true;
        for (const auto& w : b->molettes)
            sansGlissade = sansGlissade && valeurs.count (w.valeur) > 0;
        verifier (t.accordage == 2 && notes > 8 && justes == notes && b->plugin->micro.approchees.load() == 0 && sansGlissade,
                  "etape BH : 31 pas a la molette, melodie seule juste sur son canal, glissade coupee",
                  juce::String (notes) + " notes, " + juce::String (justes) + " justes");
    }
    {
        auto b = jouer (1, 1, { "muet_basse", "muet_arpege", "muet_batterie", "muet_melodie", "muet_nappe", "muet_contrechant", "muet_fx" }, 8.0);
        verifier (b->plugin->micro.approchees.load() > 0, "etape BH : accords a la molette, les notes tenues ensemble sont comptees (au plus pres)",
                  juce::String (static_cast<int> (b->plugin->micro.approchees.load())));
    }

    // 6. Contournement en MPE : ce qui sonne s'arrete sur son canal membre.
    {
        auto b = jouer (1, 0, { "muet_batterie" }, 3.0);
        juce::AudioBuffer<float> audio (2, 512);
        b->midi.clear();
        b->plugin->processBlockBypassed (audio, b->midi);
        for (const auto meta : b->midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOff() || m.isNoteOn())
                b->evenements.push_back ({ b->total, m.getChannel(), m.getNoteNumber(), m.isNoteOn() });
        }
        verifier (b->tenues() == 0, "etape BH : contournement en MPE, aucune note pendante", juce::String (b->tenues()));
    }

    // 7. L'editeur : Accordage (chef) et Sortie micro-tonale dans les Preferences ; captures (COMPOST_CAPTURE).
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const std::string& nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto echelles = [&] (PluginEditor& e, juce::Component& c, const std::string& prefixe)
    {
        for (const float k : { 0.75f, 1.0f, 1.5f })
        {
            e.choisirEchelle (k);
            e.adapter();
            e.ouvrirPreferences (true);
            ecrire (c, prefixe + (k < 0.8f ? "-75.png" : (k < 1.2f ? "-100.png" : "-150.png")), k > 0.8f && k < 1.2f ? 2.0f : 1.0f);
        }
        e.choisirEchelle (1.0f);
        e.adapter();
    };
    {
        PluginProcessor p;
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        if (auto* e = dynamic_cast<PluginEditor*> (ed.get()))
        {
            e->adapter();
            e->ouvrirPreferences (true);
            const bool places = e->panneauPreferences().isParentOf (&e->menuAccordage()) && e->menuAccordage().isVisible()
                                && e->menuMicroSortie().isVisible() && ! e->menuAccordage().getBounds().isEmpty()
                                && e->menuAccordage().getBottom() <= e->panneauPreferences().getHeight();
            verifier (places && e->menuAccordage().getSelectedId() == 1 && e->menuMicroSortie().getSelectedId() == 1
                          && e->menuAccordage().getTooltip().isNotEmpty() && e->menuMicroSortie().getTooltip().isNotEmpty(),
                      "etape BH : chef, Accordage et Sortie micro-tonale dans les Preferences (Tempere, MPE), avec leur aide");
            echelles (*e, *ed, "compost-bh-chef-preferences");
            e->menuAccordage().setSelectedId (4, juce::sendNotificationSync);
            verifier (juce::roundToInt (p.apvts.getRawParameterValue ("accordage")->load()) == 3, "etape BH : le menu regle l'accordage");
            p.editorBeingDeleted (ed.get());
        }
        else
            verifier (false, "etape BH : editeur");
    }
    {
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("partie", static_cast<float> (partieMelodie));
        std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
        if (auto* e = dynamic_cast<PluginEditor*> (edP.get()))
        {
            e->adapter();
            e->ouvrirPreferences (true);
            verifier (! e->menuAccordage().isVisible() && e->menuMicroSortie().isVisible() && ! e->menuMicroSortie().getBounds().isEmpty(),
                      "etape BH : pupitre, la sortie seule (l'accordage vient du chef)");
            echelles (*e, *edP, "compost-bh-pupitre-preferences");
        }
        pupitre.plugin->editorBeingDeleted (edP.get());
    }
}


// Etape CB (CHAINE-8.md, R10, P1, P3, R2, R6, R9, question 2 b) : zoom de la partition seule, voix a la meme hauteur,
// plus aucun nom de note sur une portee, Taille en menu, roue crantee, chiffrages plus gros, grille flottante, Tonalite
// et Passage lisibles. Captures chef et pupitre a 75, 100 et 150 % ; mesures.
void etapeCB()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (juce::Component& c, const char* nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    const auto dessiner = [] (juce::Component& c) { juce::ignoreUnused (c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f)); };

    // Le zoom est garde dans l'etat ; absent, illisible ou hors bornes : 1.
    {
        PluginProcessor a;
        a.zoomH = 2.5f;
        juce::MemoryBlock bloc;
        a.getStateInformation (bloc);
        PluginProcessor b;
        b.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        PluginProcessor c;
        verifier (std::abs (b.zoomH.load() - 2.5f) < 1.0e-4f && c.zoomH.load() == 1.0f,
                  "etape CB : zoom de la partition garde dans l'etat, 1 par defaut");
    }

    auto chef = std::make_unique<Banc>();
    auto& p = *chef->plugin;
    p.chef().attendre (20000);
    for (int i = 0; i < 20; ++i)
    {
        chef->bloc();
        p.synchroniserRoles();
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
    if (editeur == nullptr)
    {
        verifier (false, "etape CB : editeur");
        return;
    }
    editeur->adapter();
    auto& cycle = editeur->cycleInterne();
    dessiner (*ed);
    const auto t = p.tableVue();

    // R9 : toutes les voix ouvertes a la meme hauteur, batterie comprise, sans chevauchement de tetes. P3 : aucune bande de
    // noms de notes.
    {
        const auto geo = cycle.geometrie (t);
        bool ok = geo.n == nbRoles && cycle.chevauchementsBatterie == 0 && cycle.batterieDessinee > 0;
        juce::String hauteurs;
        for (int i = 0; i < geo.n; ++i)
        {
            const auto& r = geo.rangees[static_cast<size_t> (i)];
            ok = ok && ! r.noms && std::abs (r.zone.getHeight() - geo.rangees[0].zone.getHeight()) < 0.5f;
            hauteurs << r.role << " " << juce::String (r.zone.getHeight(), 1) << " ; ";
        }
        verifier (ok, "etape CB : sept voix a la meme hauteur (batterie comprise, sans chevauchement), aucun nom de note", hauteurs);
        const auto* rb = geo.rangeeDe (partieBatterie);
        std::printf ("  MESURE etape CB : partition %d px, rangee %.1f px (x %d), interligne %.2f, batterie %.2f, case %.0f px, chiffrages %.0f px\n",
                     cycle.getHeight(), static_cast<double> (geo.rangees[0].zone.getHeight()), geo.n, static_cast<double> (geo.interligne),
                     rb != nullptr ? static_cast<double> (rb->ecart) : 0.0, static_cast<double> (geo.largeurCase),
                     static_cast<double> (Cycle::hauteurChiffrages));
        // Une portee peu dense (une note par case) n'a pas non plus de noms : la geometrie ne les pose jamais.
        cycle.montrerSeule (partieBasse);
        const auto seule = cycle.geometrie (t);
        bool aucun = true;
        for (int i = 0; i < seule.n; ++i)
            aucun = aucun && ! seule.rangees[static_cast<size_t> (i)].noms;
        cycle.montrerSeule (partieBasse);
        verifier (aucun, "etape CB : aucun nom de note, meme sur une voix seule peu dense");
    }

    // R10, puis etape DG (Fx, 30/12) : zoom de la partition en largeur seule, les huit voix restent. "+" elargit les mesures, la molette fait
    // defiler, le defilement est borne, sous les cles aucune case ; "Ajuster" revient a 1.
    {
        const auto avant = cycle.geometrie (t);
        const int largeurFenetre = ed->getWidth();
        bool ok = ! cycle.boutonZoom (0).isEnabled() && cycle.boutonZoom (1).isEnabled() && ! cycle.boutonZoom (2).isEnabled()
                  && cycle.boutonZoom (0).isVisible();
        cycle.boutonZoom (1).onClick();
        cycle.boutonZoom (1).onClick();
        const auto apres = cycle.geometrie (t);
        ok = ok && ed->getWidth() == largeurFenetre && std::abs (p.zoomH.load() - 1.5625f) < 1.0e-3f
             && apres.largeurCase > avant.largeurCase * 1.5f && apres.n == nbRoles && std::abs (apres.rangees[0].zone.getHeight() - avant.rangees[0].zone.getHeight()) < 0.01f && apres.xPortees == avant.xPortees
             && cycle.boutonZoom (0).isEnabled() && cycle.boutonZoom (2).isEnabled();
        dessiner (*ed);
        ok = ok && cycle.chevauchementsBatterie == 0;
        ecrire (*ed, "compost-cb-zoom-156.png", 2.0f);
        // Molette (avec ou sans Maj) : les mesures defilent ; au bout, ca s'arrete.
        const auto molette = [&] (float dy, juce::ModifierKeys mods)
        {
            const auto point = cycle.getLocalBounds().getCentre().toFloat();
            const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), point, mods, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      &cycle, &cycle, juce::Time::getCurrentTime(), point, juce::Time::getCurrentTime(), 1, false);
            juce::MouseWheelDetails w {};
            w.deltaY = dy;
            cycle.mouseWheelMove (e, w);
        };
        molette (-1.0f, juce::ModifierKeys());
        const auto unCran = cycle.geometrie (t);
        ok = ok && cycle.defilementH() > 0.0f && std::abs (unCran.rangees[static_cast<size_t> (unCran.n - 1)].zone.getBottom() - avant.rangees[static_cast<size_t> (avant.n - 1)].zone.getBottom()) < 0.01f;
        for (int i = 0; i < 40; ++i)
            molette (-1.0f, juce::ModifierKeys (juce::ModifierKeys::shiftModifier));
        const auto finH = cycle.geometrie (t);
        ok = ok && cycle.defilementH() > 0.0f
             && std::abs (finH.xCases + finH.largeurCase * static_cast<float> (t.cases) - finH.zone.getRight()) < 0.5f;
        // Sous les cles, aucune case (meme si une case a defile dessous).
        ok = ok && cycle.caseSous ({ finH.xCasesFixe - 6.0f, finH.chiffrages.getCentreY() }) < 0;
        dessiner (*ed);
        ecrire (*ed, "compost-cb-zoom-defile.png", 2.0f);
        molette (1.0f, juce::ModifierKeys (juce::ModifierKeys::ctrlModifier)); // Ctrl + molette : zoom
        ok = ok && p.zoomH.load() > 1.6f;
        for (int i = 0; i < 40; ++i)
            cycle.boutonZoom (1).onClick();
        ok = ok && std::abs (p.zoomH.load() - PluginProcessor::zoomMax) < 1.0e-4f && ! cycle.boutonZoom (1).isEnabled();
        cycle.boutonZoom (2).onClick();
        const auto ajuste = cycle.geometrie (t);
        ok = ok && p.zoomH.load() == 1.0f && cycle.defilementH() == 0.0f
             && std::abs (ajuste.largeurCase - avant.largeurCase) < 0.01f;
        verifier (ok, "etape CB : zoom de la partition (+, -, Ajuster, Ctrl + molette), defilement borne, fenetre inchangee",
                  juce::String (p.zoomH.load()) + " " + juce::String (cycle.defilementH()));
    }

    // R2 : la roue crantee (un trou au centre : le milieu n'est pas plein). R6 : chiffrages en 21 sur 36.
    {
        const auto r = compost_editeur::roue();
        verifier (! r.contains (8.0f, 8.0f) && r.contains (8.0f, 8.0f - 4.0f) && Cycle::hauteurChiffrages >= 34.0f,
                  "etape CB : roue crantee des Preferences (trou au centre), rangee des chiffrages agrandie");
    }

    // Tonalite et Passage : grises exprès, et le controle le dit (info-bulle).
    {
        editeur->adapter();
        editeur->releverTonaliteTests();
        const auto bulle = editeur->menuTonalitePartie().getTooltip();
        const auto bulleP = editeur->menuPassagePartie().getTooltip();
        verifier (! editeur->menuTonalitePartie().isEnabled() && bulle.contains ("principale") && ! editeur->menuPassagePartie().isEnabled()
                      && bulleP.contains (juce::String::fromUTF8 ("change de ton")),
                  "etape CB : Tonalite et Passage grises sur la partie principale, l'info-bulle dit pourquoi", bulle + " / " + bulleP);
    }

    // Mesures (P1) : polices des menus, boutons, intitules ; part de fond sans rien a 100 %.
    {
        LookCompost look;
        juce::ComboBox cb;
        juce::TextButton tb;
        const float menu = look.getComboBoxFont (cb).getHeight(), bouton = look.getTextButtonFont (tb, 24).getHeight();
        editeur->choisirEchelle (1.0f);
        editeur->adapter();
        const auto img = editeur->contenuInterne().createComponentSnapshot (editeur->contenuInterne().getLocalBounds(), true, 1.0f);
        juce::int64 fond = 0, total = 0;
        for (int y = 0; y < img.getHeight(); y += 2)
            for (int x = 0; x < img.getWidth(); x += 2)
            {
                const auto px = img.getPixelAt (x, y);
                ++total;
                if (std::abs (px.getRed() - droz::ui::colours::background.getRed()) <= 3 && std::abs (px.getGreen() - droz::ui::colours::background.getGreen()) <= 3
                    && std::abs (px.getBlue() - droz::ui::colours::background.getBlue()) <= 3)
                    ++fond;
            }
        std::printf ("  MESURE etape CB : menus %.0f pt, boutons %.0f pt (capitales), fond nu %.1f %% de la page a 100 %%\n",
                     static_cast<double> (menu), static_cast<double> (bouton), 100.0 * static_cast<double> (fond) / static_cast<double> (juce::jmax<juce::int64> (1, total)));
        verifier (menu >= 14.0f && bouton >= 12.0f, "etape CB : menus en 14, boutons en capitales 12");
    }

    // Captures du chef a 75, 100, 150 %.
    for (const float k : { 0.75f, 1.0f, 1.5f })
    {
        editeur->choisirEchelle (k);
        editeur->adapter();
        ecrire (*ed, k < 0.9f ? "compost-cb-chef-75.png" : (k < 1.2f ? "compost-cb-chef-100.png" : "compost-cb-chef-150.png"), k < 1.2f ? 2.0f : 1.0f);
    }
    editeur->choisirEchelle (1.0f);
    p.editorBeingDeleted (ed.get());
    ed.reset();

    // Le pupitre a 75, 100, 150 %.
    Banc pupitre;
    pupitre.regler ("mode", 1.0f);
    pupitre.regler ("partie", static_cast<float> (partieBasse));
    for (int i = 0; i < 20; ++i)
    {
        chef->bloc();
        pupitre.bloc();
        p.synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
    }
    std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
    if (auto* e = dynamic_cast<PluginEditor*> (edP.get()))
    {
        for (const float k : { 0.75f, 1.0f, 1.5f })
        {
            e->choisirEchelle (k);
            e->adapter();
            ecrire (*edP, k < 0.9f ? "compost-cb-pupitre-75.png" : (k < 1.2f ? "compost-cb-pupitre-100.png" : "compost-cb-pupitre-150.png"), k < 1.2f ? 2.0f : 1.0f);
        }
        verifier (e->cycleInterne().boutonZoom (1).isVisible(), "etape CB : le zoom aussi sur un pupitre");
        pupitre.plugin->editorBeingDeleted (edP.get());
    }
}

// Etape CE2 (CHAINE-8.md, R4 ; reponses de Fx a CE1) : la banque principale. Environ 45 presets (trois par esthetique),
// crans par tempo croissant ; chacun se pose (reglages gouvernes, poids, muets, forme, grille) ; salsa avec le patron
// bossa, psytrance et Goa en mineur+ ; garde dans l'etat ; refuse sur un pupitre ; titre et curseur Morceau dans
// l'editeur ; mesures ; MP3 et captures si COMPOST_CAPTURE.
bool valeurReglageTexte (juce::RangedAudioParameter& p, const char* id, const char* texte, float& v);

void etapeCE2()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto lire = [] (PluginProcessor& p, const juce::String& id)
    {
        auto* x = p.apvts.getParameter (id);
        return x != nullptr ? x->convertFrom0to1 (x->getValue()) : -1.0f;
    };
    const auto& b = PluginProcessor::banquePrincipale();
    const int n = static_cast<int> (b.size());

    // 1. Le repertoire embarque : 61 presets, 15 esthetiques, au moins trois chacune, crans 1..N par tempo croissant.
    {
        std::map<juce::String, int> esth;
        juce::StringArray ids;
        bool ordre = true;
        for (int k = 0; k < n; ++k)
        {
            const auto& x = b[static_cast<size_t> (k)];
            esth[x.esthetique]++;
            ordre = ordre && x.cran == k + 1 && (k == 0 || b[static_cast<size_t> (k - 1)].tempo <= x.tempo);
            ids.addIfNotAlreadyThere (x.id);
        }
        int moins = 0;
        for (const auto& e : esth)
            moins += e.second < 3 ? 1 : 0;
        verifier (n == 61 && esth.size() == 15 && moins == 0 && ids.size() == n && ordre
                      && PluginProcessor::famillesPrincipales().size() == 5,
                  "etape CE2 : 61 presets principaux, 15 esthetiques (trois au moins), crans par tempo croissant",
                  juce::String (n) + " presets, " + juce::String (static_cast<int> (esth.size())) + " esthetiques");
    }

    // 2. Chaque preset se pose : reglages gouvernes, poids, muets, forme et grille ; mesures entre crans voisins.
    {
        Banc banc;
        auto& p = *banc.plugin;
        p.chef().attendre (20000);
        int poses = 0, styleChange = 0, formeChange = 0, motifChange = 0;
        float formeAvant = -1.0f, motifAvant = -1.0f;
        juce::String stylesAvant, fautes;
        for (int k = 0; k < n; ++k)
        {
            const auto& x = b[static_cast<size_t> (k)];
            juce::String e;
            const bool pose = p.poserPrincipal (k, e);
            bool ok = pose && p.principalCourant() == x.id;
            if (! ok)
                e << (pose ? "nom " : "refus ");
            for (int r = 0; PluginProcessor::reglagesPrincipaux[r] != nullptr; ++r)
            {
                const juce::String id (PluginProcessor::reglagesPrincipaux[r]);
                auto* q = p.apvts.getParameter (id);
                float attendu = q->convertFrom0to1 (q->getDefaultValue());
                for (const auto& g : x.reglages)
                    if (g.first == id)
                        if (! valeurReglageTexte (*q, id.toRawUTF8(), g.second.toRawUTF8(), attendu))
                        {
                            ok = false;
                            e << "lecture " << id << " ";
                        }
                if (std::abs (lire (p, id) - attendu) >= 1.0e-3f)
                {
                    ok = false;
                    e << id << " ";
                }
            }
            juce::String styles;
            for (int w = 0; w < nbStylesPeses; ++w)
            {
                int attendu = 0;
                for (const auto& g : x.poids)
                    if (g.first == idsPoids[w])
                        attendu = g.second;
                if (std::abs (lire (p, idsPoids[w]) * 100.0f - static_cast<float> (attendu)) >= 0.6f)
                {
                    ok = false;
                    e << idsPoids[w] << " ";
                }
                if (attendu > 0)
                    styles << idsPoids[w];
            }
            for (int r = 0; r < nbRoles; ++r)
                ok = ok && (lire (p, juce::String ("muet_") + PluginProcessor::idsPortees[r]) > 0.5f) == (((x.muets >> r) & 1) != 0);
            p.chef().attendre (20000);
            p.rafraichirTableAffichee();
            const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), juce::roundToInt (lire (p, "forme")));
            const auto sansBlancs = [] (juce::String t) { return t.removeCharacters (" \t\r\n"); };
            if (f == nullptr || x.forme != juce::String (f->id))
            {
                ok = false;
                e << "forme ";
            }
            if (sansBlancs (p.grilleTexte()) != sansBlancs (x.grille))
            {
                ok = false;
                e << "grille [" << p.grilleTexte() << "] ";
            }
            if (! ok)
                fautes << x.id << " (" << e << ") ";
            poses += ok ? 1 : 0;
            if (k > 0)
            {
                styleChange += styles != stylesAvant ? 1 : 0;
                formeChange += lire (p, "forme") != formeAvant ? 1 : 0;
                motifChange += lire (p, "motif") != motifAvant ? 1 : 0;
            }
            stylesAvant = styles;
            formeAvant = lire (p, "forme");
            motifAvant = lire (p, "motif");
        }
        verifier (poses == n, "etape CE2 : chaque preset principal se pose (reglages, poids, muets, forme, grille)", fautes);

        // Relecture CE2 : la grille se lit en classique meme si l'affichage est en Moderne.
        {
            if (auto* c = p.apvts.getParameter ("chiffrage"))
                c->setValueNotifyingHost (c->convertTo0to1 (1.0f));
            int justes = 0;
            for (int k = 0; k < n; ++k)
            {
                juce::String e;
                const bool pose = p.poserPrincipal (k, e);
                if (auto* c = p.apvts.getParameter ("chiffrage"))
                    c->setValueNotifyingHost (c->convertTo0to1 (0.0f));
                p.chef().attendre (20000);
                p.rafraichirTableAffichee();
                justes += pose && p.grilleTexte().removeCharacters (" ") == b[static_cast<size_t> (k)].grille.removeCharacters (" ") ? 1 : 0;
                if (auto* c = p.apvts.getParameter ("chiffrage"))
                    c->setValueNotifyingHost (c->convertTo0to1 (1.0f));
            }
            if (auto* c = p.apvts.getParameter ("chiffrage"))
                c->setValueNotifyingHost (c->convertTo0to1 (0.0f));
            verifier (justes == n, "etape CE2 : grilles lues en classique, Chiffrage moderne ou non", juce::String (justes) + " / " + juce::String (n));
        }

        // Relecture CE2 : le meme preset donne le meme morceau, quoi qu'il y ait eu avant (autre preset, graine, octaves,
        // case imposee).
        {
            const int k = PluginProcessor::indicePrincipal ("banque-bossa");
            PluginProcessor neuf, use;
            juce::String e1, e2, e3;
            neuf.poserPrincipal (k, e1);
            use.poserPrincipal (PluginProcessor::indicePrincipal ("banque-techno"), e2);
            for (const auto& r : { std::pair<const char*, float> { "graine", 77.0f }, { "arpege_octaves", 3.0f }, { "texture", 2.0f } })
                if (auto* q = use.apvts.getParameter (r.first))
                    q->setValueNotifyingHost (q->convertTo0to1 (r.second));
            use.reglerCase (1, 0, 5);
            use.poserPrincipal (k, e3);
            juce::String ecarts;
            for (int i = 0; i < PluginProcessor::nbReglagesEmplacement; ++i)
                if (std::abs (lire (neuf, PluginProcessor::idsEmplacement[i]) - lire (use, PluginProcessor::idsEmplacement[i])) > 1.0e-4f)
                    ecarts << PluginProcessor::idsEmplacement[i] << " ";
            const bool memesCases = neuf.parCasesCourantes() == use.parCasesCourantes();
            for (auto* q : { &neuf, &use })
            {
                q->chef().attendre (20000);
                q->rafraichirTableAffichee();
            }
            verifier (ecarts.isEmpty() && memesCases && neuf.grilleTexte() == use.grilleTexte() && neuf.grilleTexte().isNotEmpty(),
                      "etape CE2 : un preset principal donne le meme morceau quel que soit l'etat d'avant", ecarts);
        }
        std::printf ("  MESURE etape CE2 : %d / %d presets poses ; entre deux crans voisins (%d) : style change %d, forme %d, motif "
                     "d'accords %d\n", poses, n, n - 1, styleChange, formeChange, motifChange);

        // Reponses de Fx : salsa avec le patron bossa (batterie jouee), psytrance et Goa en mineur+.
        const auto patron = [&] () { return juce::String (patronsDuPlugin[juce::roundToInt (lire (p, "batterie_patron"))]); };
        juce::String m;
        bool ok = p.poserPrincipal (PluginProcessor::indicePrincipal ("banque-salsa"), m) && patron() == "batterie-bossa"
                  && lire (p, "muet_batterie") < 0.5f;
        verifier (ok, "etape CE2 : salsa avec le patron bossa en attendant un patron de salsa (reponse 3 b)", m);
        ok = true;
        for (const char* id : { "banque-psytrance", "banque-goa", "banque-dark-psy" })
            ok = ok && p.poserPrincipal (PluginProcessor::indicePrincipal (id), m)
                 && juce::roundToInt (lire (p, "gamme")) == rangDuMode ("fx-mineur-plus");
        verifier (ok, "etape CE2 : psytrance et Goa en mineur+ (reponse 4 b)", m);

        // Garde dans l'etat ; un identifiant inconnu se relit sans preset ; un preset d'usine efface le principal.
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        auto xml = PluginProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        xml->setAttribute ("principal", "banque-inconnue");
        juce::MemoryBlock faux;
        PluginProcessor::copyXmlToBinary (*xml, faux);
        PluginProcessor r;
        r.setStateInformation (faux.getData(), static_cast<int> (faux.getSize()));
        ok = q.principalCourant() == p.principalCourant() && p.principalCourant().isNotEmpty() && r.principalCourant().isEmpty();
        ok = ok && p.rappelerPreset (PluginProcessor::presetsUsine().front(), m) && p.principalCourant().isEmpty();
        verifier (ok, "etape CE2 : preset principal garde dans l'etat, inconnu ou preset d'usine : aucun", q.principalCourant());
    }

    // 3. Sur un pupitre : refuse, rien ne change.
    {
        PluginProcessor pu;
        if (auto* x = pu.apvts.getParameter ("mode"))
            x->setValueNotifyingHost (x->convertTo0to1 (1.0f));
        juce::String m;
        const float avant = lire (pu, "motif");
        verifier (! pu.poserPrincipal (0, m) && m.isNotEmpty() && lire (pu, "motif") == avant && pu.principalCourant().isEmpty(),
                  "etape CE2 : la banque principale se pose sur le chef seulement", m);
    }

    // 4. L'editeur : le titre ouvre le grand menu (une colonne par famille, un article par preset, le courant coche) ; le
    // curseur Morceau a un cran par preset, le cran vise pose le preset ; le titre le nomme.
    auto chef = std::make_unique<Banc>();
    auto& p = *chef->plugin;
    p.chef().attendre (20000);
    for (int i = 0; i < 20; ++i)
    {
        chef->bloc();
        p.synchroniserRoles();
    }
    const auto ecrire = [&] (juce::Component& c, const juce::String& nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
    if (editeur == nullptr)
    {
        verifier (false, "etape CE2 : editeur");
        return;
    }
    editeur->adapter();
    {
        const auto l = editeur->listePresets();
        int articles = 0;
        for (const auto& g : l.groupes)
            articles += static_cast<int> (g.articles.size());
        const int entetes = static_cast<int> (l.groupes.size());
        editeur->releverPresets();
        bool ok = articles == n && entetes == 5 && l.avecMiens && editeur->boutonTitre().getButtonText() == "Compost"
                  && editeur->textePresets().startsWith (juce::String::fromUTF8 ("– / "))
                  && juce::roundToInt (editeur->curseurPresets().getMaximum()) == n;
        verifier (ok, "etape CE2 : grand menu (5 familles en colonnes puis les miens, un article par preset), curseur a un cran par preset",
                  juce::String (articles) + " articles, " + juce::String (entetes) + " familles");
        editeur->curseurPresets().setValue (12.0, juce::sendNotificationSync);
        editeur->releverPresets();
        ok = p.principalCourant() == b[11].id && editeur->boutonTitre().getButtonText() == b[11].nom
             && editeur->textePresets().startsWith ("12 / ");
        editeur->choisirDansMenuPresets (1000 + PluginProcessor::indicePrincipal ("banque-psytrance"));
        editeur->releverPresets();
        const int kPsy = PluginProcessor::indicePrincipal ("banque-psytrance");
        ok = ok && juce::roundToInt (editeur->curseurPresets().getValue()) == kPsy + 1 && editeur->boutonTitre().getButtonText() == "Psytrance";
        bool coche = false;
        for (const auto& g : editeur->listePresets().groupes)
            for (const auto& a : g.articles)
                coche = coche || (a.coche && a.id == 1000 + kPsy);
        verifier (ok && coche, "etape CE2 : le curseur pose le preset du cran ; le titre et le menu nomment le preset pose",
                  editeur->textePresets());
        // Le titre tient au centre de l'en-tete, sans toucher le menu Preset ni Changements.
        const auto t = editeur->boutonTitre().getBounds();
        verifier (t.getCentreX() == PluginEditor::largeurBase / 2 && t.getRight() < editeur->cransRedemarrage().getX()
                      && t.getX() > editeur->menuJoue().getRight(),
                  "etape CE2 : titre au centre de l'en-tete", t.toString());
    }
    // Captures : chef a 75, 100, 150 % avec un preset pose ; le grand menu ouvert ; pupitre.
    p.chef().attendre (20000);
    p.rafraichirTableAffichee();
    for (const float k : { 0.75f, 1.0f, 1.5f })
    {
        editeur->choisirEchelle (k);
        editeur->adapter();
        editeur->cycleInterne().actualiser();
        ecrire (*ed, k < 0.9f ? "compost-ce2-chef-75.png" : (k < 1.2f ? "compost-ce2-chef-100.png" : "compost-ce2-chef-150.png"), k < 1.2f ? 2.0f : 1.0f);
    }
    editeur->choisirEchelle (1.0f);
    editeur->adapter();
    if (capture.isNotEmpty())
    {
        editeur->boutonTitre().onClick(); // etape EB : un panneau de la page
        ecrire (*ed, "compost-presets.png", 1.7f);
        editeur->boutonTitre().onClick();
    }
    // MP3 : le meme passage (la premiere partie de la forme) sur plusieurs crans, au tempo conseille de chacun.
    if (capture.isNotEmpty())
    {
        int rang = 0;
        for (int k = 0; k < n; k += 4)
        {
            const auto& x = b[static_cast<size_t> (k)];
            juce::String e;
            p.poserPrincipal (k, e);
            p.chef().attendre (20000);
            p.ecrireCycle (juce::File (capture).getChildFile (juce::String ("ce2-") + juce::String (++rang).paddedLeft ('0', 2) + "-"
                                                              + x.id.fromFirstOccurrenceOf ("banque-", false, false) + ".mid"),
                           static_cast<double> (x.tempo), e);
        }
    }
    p.editorBeingDeleted (ed.get());
    ed.reset();

    Banc pupitre;
    pupitre.regler ("mode", 1.0f);
    pupitre.regler ("partie", static_cast<float> (partieBasse));
    for (int i = 0; i < 20; ++i)
    {
        chef->bloc();
        pupitre.bloc();
        p.synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
    }
    std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
    if (auto* e = dynamic_cast<PluginEditor*> (edP.get()))
    {
        e->releverPresets();
        const auto banqueVue = e->listePresets().groupes.size();
        verifier (e->boutonTitre().isEnabled() && e->boutonTitre().getButtonText() == "Compost" && banqueVue == 0,
                  "etape DG : sur un pupitre, le menu du titre porte les presets de l'utilisateur, sans la banque");
        for (const float k : { 0.75f, 1.0f, 1.5f })
        {
            e->choisirEchelle (k);
            e->adapter();
            ecrire (*edP, k < 0.9f ? "compost-ce2-pupitre-75.png" : (k < 1.2f ? "compost-ce2-pupitre-100.png" : "compost-ce2-pupitre-150.png"), k < 1.2f ? 2.0f : 1.0f);
        }
        pupitre.plugin->editorBeingDeleted (edP.get());
    }
}

// Etape CC (chaine 8, R8 et R7 de Fx) : les voix en ligne. Le titre de chaque voix porte son menu de motifs et la roue de
// ses reglages (panneau flottant sous sa ligne) ; le bandeau des motifs sous la partition disparait. Les suggestions de
// la case passent en tete du selecteur, selon la voix affichee (accords, notes, frappes), avec la duree, le motif et la
// saisie de la case : plus rien ne flotte sur la partition. Mesures, captures si COMPOST_CAPTURE.
void etapeCC()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    auto chef = std::make_unique<Banc>();
    auto& p = *chef->plugin;
    // Une instance neuve pose les sept portees.
    p.chef().attendre (20000);
    for (int i = 0; i < 20; ++i)
    {
        chef->bloc();
        p.synchroniserRoles();
    }
    p.rafraichirTableAffichee();
    const auto ecrire = [&] (juce::Component& c, const juce::String& nom, float echelleImage)
    {
        if (capture.isEmpty())
            return;
        const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, echelleImage);
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
    if (editeur == nullptr)
    {
        verifier (false, "etape CC : editeur");
        return;
    }
    editeur->choisirEchelle (1.0f);
    editeur->adapter();
    auto& cycle = editeur->cycleInterne();
    cycle.actualiser();
    auto& sel = editeur->selecteurOuvert();

    // 1. Plus de bandeau des motifs : la partition descend jusqu'au selecteur ; chaque voix posee a son menu de motifs et
    // sa barre a droite de sa portee (etape EA), sans rien chevaucher (M, S, x, l'autre voix).
    {
        const auto zc = cycle.getBounds();
        int menus = 0, fautes = 0;
        juce::String detail;
        std::vector<juce::Rectangle<int>> vus;
        for (int r = 0; r < nbRoles; ++r)
        {
            auto& menu = editeur->menuDuRole (r);
            auto& roue = editeur->glisseDuRole (r); // etape DG : la barre de motif, a la place de la roue
            if (! menu.isVisible())
                continue;
            ++menus;
            const auto b = menu.getBounds();
            const bool dedans = zc.contains (b) && b.getX() >= zc.getX() + cycle.xDroite() && roue.getX() >= zc.getX() + cycle.xDroite() && roue.isVisible() // etape EA : a droite
                                && zc.contains (roue.getBounds()) && ! roue.getBounds().intersects (b);
            const auto bm = cycle.boutonMuet (r).getBounds() + zc.getPosition();
            const auto bs = cycle.boutonSolo (r).getBounds() + zc.getPosition();
            bool libre = ! b.intersects (bm) && ! b.intersects (bs) && b.getY() >= editeur->presetDuRole (r).getBottom();
            for (const auto& v : vus)
                libre = libre && ! v.intersects (b);
            vus.push_back (b);
            if (! dedans || ! libre)
            {
                ++fautes;
                detail << nomDePortee (r) << " " << b.toString() << " ; ";
            }
        }
        const bool sansBandeau = editeur->bandeauDeLaVoix().getY() >= zc.getBottom() && sel.getY() >= editeur->bandeauDeLaVoix().getBottom();
        verifier (menus == nbRoles && fautes == 0 && sansBandeau, // etape CF : huit voix
                  "etapes CC et DG : la barre et le menu de motifs au bout de chaque portee, le bandeau puis le selecteur sous la partition",
                  juce::String (menus) + " menus, " + juce::String (fautes) + " fautes " + detail);
        std::printf ("  MESURE etape CC : partition %d points de haut a 100 %% (362 en 0.1.47), selecteur %d (52 + le panneau de la case "
                     "en 0.1.47), rangee d'une voix sur sept %.0f\n",
                     zc.getHeight(), sel.getHeight(), (zc.getHeight() - Cycle::hauteurChiffrages) / 7.0);
    }

    // 2. Le menu du titre regle le motif de la voix (le meme reglage que l'ancien bandeau, identifiant inchange).
    {
        auto& menu = editeur->menuDuRole (partieBasse);
        const int avant = menu.getSelectedId();
        const int autre = avant == 1 ? 2 : 1;
        menu.setSelectedId (autre, juce::sendNotificationSync);
        auto* x = p.apvts.getParameter ("basse_jeu");
        const int vaut = juce::roundToInt (x->convertFrom0to1 (x->getValue()));
        menu.setSelectedId (avant, juce::sendNotificationSync);
        verifier (vaut == autre - 1 && juce::roundToInt (x->convertFrom0to1 (x->getValue())) == avant - 1,
                  "etape CC : le menu sous le nom de la Basse regle son jeu (basse_jeu)", juce::String (vaut));
    }

    // 3. Etape DG : choisir une voix met ses autres reglages dans le bandeau, a la meme place ; la partition ne bouge pas.
    {
        const auto partition = cycle.getBounds(), place = editeur->bandeauDeLaVoix().getBounds();
        editeur->choisirVoix (partieMelodie);
        const bool ok = p.roleAfficheVu() == partieMelodie && editeur->montre (editeur->reglageMelodie (3)) && editeur->montre (editeur->menuEtendue());
        editeur->choisirVoix (partieBatterie);
        const bool passe = p.roleAfficheVu() == partieBatterie && ! editeur->montre (editeur->reglageMelodie (3)) && ! editeur->montre (editeur->menuEtendue());
        verifier (ok && passe && cycle.getBounds() == partition && editeur->bandeauDeLaVoix().getBounds() == place,
                  "etape DG : le bandeau suit la voix choisie, a la meme place", place.toString());
    }

    // 4. R7 : une case ouverte ne pose rien sur la partition ; la tete du selecteur montre les suggestions selon la voix
    // affichee (accords, notes, frappes), avec la duree, le motif et la saisie de la case.
    {
        p.afficherRole (partieAccords);
        editeur->ouvrirSelecteur (1);
        for (int i = 0; i < 200 && ! sel.relever(); ++i)
            juce::Thread::sleep (10);
        sel.suivreRole();
        const bool accords = sel.sorteDeTete() == 0 && sel.nbSuggestions() > 0 && sel.boutonSuggestion (0) != nullptr
                             && sel.boutonSuggestion (0)->getParentComponent() == &sel && sel.menuDuree().isVisible()
                             && sel.menuDuree().getParentComponent() == &sel && ! sel.panneauCase().isVisible()
                             && ! sel.getBounds().intersects (cycle.getBounds());
        if (capture.isNotEmpty())
            ecrire (*ed, "compost-cc-case-accords.png", 2.0f);
        p.afficherRole (partieMelodie);
        editeur->ouvrirSelecteur (0); // la premiere case : la melodie y chante
        sel.suivreRole();
        bool notes = sel.sorteDeTete() == 1 && sel.nbPuces() > 0;
        for (int k = 0; k < sel.nbPuces(); ++k)
            notes = notes && sel.textePuce (k).containsAnyOf ("0123456789") && sel.boutonPuce (k)->getParentComponent() == &sel;
        const int nbNotes = sel.nbPuces();
        if (capture.isNotEmpty())
            ecrire (*ed, "compost-cc-case-melodie.png", 2.0f);
        p.afficherRole (partieBatterie);
        sel.suivreRole();
        bool frappes = sel.sorteDeTete() == 2 && sel.nbPuces() > 0;
        for (int k = 0; k < sel.nbPuces(); ++k)
            frappes = frappes && sel.textePuce (k).contains (juce::String::fromUTF8 ("×"));
        verifier (accords && notes && frappes && ! sel.panneauCase().isVisible(),
                  "etape CC : la tete du selecteur suit la voix affichee (accords, notes, frappes), rien ne couvre la partition",
                  juce::String (sel.nbSuggestions()) + " accords, " + juce::String (nbNotes) + " notes, " + juce::String (sel.nbPuces()) + " frappes");
        sel.fermer();
        p.afficherRole (partieAccords);
        sel.suivreRole();
    }

    // 5. Captures : chef a 75, 100, 150 %.
    for (const float k : { 0.75f, 1.0f, 1.5f })
    {
        editeur->choisirEchelle (k);
        editeur->adapter();
        cycle.actualiser();
        ecrire (*ed, k < 0.9f ? "compost-cc-chef-75.png" : (k < 1.2f ? "compost-cc-chef-100.png" : "compost-cc-chef-150.png"), k < 1.2f ? 2.0f : 1.0f);
    }
    p.editorBeingDeleted (ed.get());
    ed.reset();

    // 6. Pupitre : sa voix ouverte porte son menu et sa roue ; les autres, repliees, ni menu ni roue.
    Banc pupitre;
    pupitre.regler ("mode", 1.0f);
    pupitre.regler ("partie", static_cast<float> (partieBasse));
    for (int i = 0; i < 20; ++i)
    {
        chef->bloc();
        pupitre.bloc();
        p.synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
    }
    std::unique_ptr<juce::AudioProcessorEditor> edP (pupitre.plugin->createEditorAndMakeActive());
    if (auto* e = dynamic_cast<PluginEditor*> (edP.get()))
    {
        e->adapter();
        e->cycleInterne().actualiser();
        int autres = 0;
        for (int r = 0; r < nbRoles; ++r)
            autres += r != partieBasse && e->menuDuRole (r).isVisible() ? 1 : 0;
        verifier (e->menuDuRole (partieBasse).isVisible() && e->glisseDuRole (partieBasse).isVisible() && autres == 0,
                  "etape CC : pupitre, le menu et la barre de motif de sa voix seulement", juce::String (autres));
        for (const float k : { 0.75f, 1.0f, 1.5f })
        {
            e->choisirEchelle (k);
            e->adapter();
            e->cycleInterne().actualiser();
            ecrire (*edP, k < 0.9f ? "compost-cc-pupitre-75.png" : (k < 1.2f ? "compost-cc-pupitre-100.png" : "compost-cc-pupitre-150.png"), k < 1.2f ? 2.0f : 1.0f);
        }
        pupitre.plugin->editorBeingDeleted (edP.get());
    }
}

// Etape CD (CHAINE-8.md : R5, R3 et les cadenas de R4) : cadenas par role, voix et forme "(modifié)", sous-presets
// utilisateur (case vide a la disquette), parties ajoutees ou supprimees, page Motifs des macros. Allers-retours.
void etapeCD()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto norme = [] (PluginProcessor& p, const char* id) { return p.apvts.getParameter (id)->getValue(); };
    const auto poser = [] (PluginProcessor& p, const char* id, float v)
    {
        auto* x = p.apvts.getParameter (id);
        x->beginChangeGesture();
        x->setValueNotifyingHost (x->convertTo0to1 (v));
        x->endChangeGesture();
    };
    const auto suffixe = juce::String::fromUTF8 (" (modifié)");
    const auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("compost-cd-" + juce::String (juce::Random::getSystemRandom().nextInt (1000000)));
    dossier.deleteRecursively();

    // 1. Cadenas : un role verrouille garde motif, reglages propres et muet quand un preset principal se pose ; les autres
    // changent. Garde dans l'etat, propre a l'instance (pas dans un preset de tous les roles).
    {
        Banc banc;
        auto& p = *banc.plugin;
        p.chef().attendre (20000);
        p.verrouillerRole (partieBasse, true);
        poser (p, "basse_jeu", 3.0f);
        poser (p, "basse_approche", 1.0f);
        poser (p, "muet_basse", 1.0f);
        const float jeu = norme (p, "basse_jeu"), approche = norme (p, "basse_approche");
        int gardes = 0, poses = 0, accordsChanges = 0;
        float motifAvant = norme (p, "motif");
        const int n = static_cast<int> (PluginProcessor::banquePrincipale().size());
        for (int k = 0; k < n; k += 4)
        {
            juce::String e;
            if (! p.poserPrincipal (k, e))
                continue;
            ++poses;
            gardes += norme (p, "basse_jeu") == jeu && norme (p, "basse_approche") == approche && norme (p, "muet_basse") > 0.5f ? 1 : 0;
            accordsChanges += norme (p, "motif") != motifAvant ? 1 : 0;
            motifAvant = norme (p, "motif");
        }
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        PluginProcessor q;
        q.setStateInformation (etat.getData(), static_cast<int> (etat.getSize()));
        juce::String e;
        const auto tous = p.textePreset ("t", PluginProcessor::presetTous, e);
        verifier (poses >= 10 && gardes == poses && accordsChanges >= 5 && q.roleVerrouille (partieBasse) && ! q.roleVerrouille (partieAccords)
                      && ! tous.contains ("cadenas="),
                  "etape CD : cadenas, la basse verrouillee garde son jeu, son approche et son muet ; les accords changent ; gardes dans l'etat, pas dans un preset",
                  juce::String (gardes) + " / " + juce::String (poses) + ", accords " + juce::String (accordsChanges));
    }

    // 2. "(modifié)" : un reglage propre de la voix s'ecarte de sa reference ; changer de motif reprend la reference.
    {
        Banc banc;
        auto& p = *banc.plugin;
        for (int r = 0; r < nbRoles; ++r)
            p.prendreReference (r);
        const auto nom = p.texteMenuVoix (partieArpege);
        bool ok = ! p.voixModifiee (partieArpege) && ! nom.endsWith (suffixe);
        poser (p, "arpege_octaves", 3.0f);
        p.suivreReferences();
        ok = ok && p.voixModifiee (partieArpege) && p.texteMenuVoix (partieArpege) == nom + suffixe && ! p.voixModifiee (partieBasse);
        poser (p, "arpege_ordre", 2.0f);
        p.suivreReferences();
        ok = ok && ! p.voixModifiee (partieArpege) && ! p.texteMenuVoix (partieArpege).endsWith (suffixe);
        // Relecture CD : chaque partie a ses references ; revenir sur une partie retrouve son "(modifié)" ; un pupitre jamais.
        int numero = -1;
        for (int k = 1; k <= PluginProcessor::formeMax && numero < 0; ++k)
            if (const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), k); f != nullptr && compost::planForme (*f).emplacements.size() >= 3)
                numero = k;
        p.choisirForme (numero);
        p.suivreReferences();
        poser (p, "arpege_octaves", 4.0f);
        p.suivreReferences();
        const bool avant = p.voixModifiee (partieArpege);
        int autre = 1;
        while (autre < static_cast<int> (p.planDeForme().suite.size()) && p.planDeForme().suite[static_cast<size_t> (autre)] == p.planDeForme().suite[0])
            ++autre;
        p.choisirPartie (autre);
        p.suivreReferences();
        const bool ailleurs = p.voixModifiee (partieArpege);
        p.choisirPartie (0);
        p.suivreReferences();
        ok = ok && avant && ! ailleurs && p.voixModifiee (partieArpege);
        poser (p, "mode", 1.0f);
        ok = ok && ! p.voixModifiee (partieArpege);
        verifier (ok, "etape CD : une voix modifiee dit \"(modifié)\" ; un autre motif la remet a zero", nom);
    }

    // 3. Sous-presets d'une voix : la case vide sauve "<nom> (modifié)" (numerote ensuite), le rappel remet les reglages, le
    // menu Preset de l'en-tete garde son nom. Aller-retour par fichier.
    {
        Banc banc;
        auto& p = *banc.plugin;
        p.choisirDossierPresets (dossier);
        for (int r = 0; r < nbRoles; ++r)
            p.prendreReference (r);
        p.nommerPresetCourant ("Mon morceau");
        poser (p, "arpege_octaves", 3.0f);
        poser (p, "arpege_gate", 40.0f);
        const float oct = norme (p, "arpege_octaves"), gate = norme (p, "arpege_gate");
        juce::String nom, e, nom2;
        bool ok = p.sauverSousPreset (partieArpege, nom, e) && nom.endsWith (suffixe) && ! p.voixModifiee (partieArpege)
                  && p.texteMenuVoix (partieArpege) == nom;
        poser (p, "arpege_octaves", 1.0f);
        poser (p, "arpege_gate", 80.0f);
        ok = ok && p.voixModifiee (partieArpege) && p.sauverSousPreset (partieArpege, nom2, e) && nom2 == nom + " 2";
        const auto liste = p.sousPresets (partieArpege);
        ok = ok && liste.size() == 2 && p.sousPresets (partieBasse).empty() && p.sousPresets (PluginProcessor::presetForme).empty();
        const PluginProcessor::Preset* premier = nullptr;
        for (const auto& x : liste)
            if (x.nom == nom)
                premier = &x;
        ok = ok && premier != nullptr && p.rappelerSousPreset (*premier, e) && std::abs (norme (p, "arpege_octaves") - oct) < 1.0e-5f
             && std::abs (norme (p, "arpege_gate") - gate) < 1.0e-5f && ! p.voixModifiee (partieArpege)
             && p.texteMenuVoix (partieArpege) == nom && p.presetCourant() == "Mon morceau";
        // Le menu Preset de l'en-tete les liste dans les presets de l'arpege (les memes fichiers que l'etape BF).
        int dansMenu = 0;
        for (const auto& x : p.presetsUtilisateur())
            dansMenu += x.portee == partieArpege ? 1 : 0;
        verifier (ok && dansMenu == 2, "etape CD : sous-preset d'une voix, sauve d'un clic \"(modifié)\", numerote, rappele tel quel",
                  nom + " / " + nom2 + " " + e);
    }

    // 4. Parties : ajouter, supprimer, "(modifié)", sous-preset de forme (aller-retour), pas sur la Boucle ; etat.
    {
        Banc banc;
        auto& p = *banc.plugin;
        p.chef().attendre (20000);
        p.choisirDossierPresets (dossier);
        int numero = -1;
        for (int k = 1; k <= PluginProcessor::formeMax && numero < 0; ++k)
            if (const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), k); f != nullptr && compost::planForme (*f).suite.size() >= 4
                && compost::planForme (*f).emplacements.size() >= 3)
                numero = k;
        p.choisirForme (0);
        bool ok = ! p.ajouterPartie (0, 0) && ! p.formeModifiee(); // la Boucle
        p.choisirForme (numero);
        const auto base = p.planDeForme().suite;
        const auto nomBase = p.texteMenuForme();
        ok = ok && ! p.formeModifiee() && p.ajouterPartie (0, 2) && p.planDeForme().suite.size() == base.size() + 1
             && p.planDeForme().suite[1] == 2 && p.formeModifiee() && p.texteMenuForme() == nomBase + suffixe;
        ok = ok && p.supprimerPartie (static_cast<int> (p.planDeForme().suite.size()) - 1) && p.supprimerPartie (0)
             && p.planDeForme().suite.size() == base.size() - 1;
        const auto perso = p.planDeForme().suite;
        juce::String nom, e;
        ok = ok && p.sauverSousPreset (PluginProcessor::presetForme, nom, e) && ! p.formeModifiee() && p.texteMenuForme() == nom;
        // Etat : la suite changee et son nom reviennent.
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        PluginProcessor q;
        q.setStateInformation (etat.getData(), static_cast<int> (etat.getSize()));
        ok = ok && q.planDeForme().suite == perso && q.texteMenuForme() == nom && ! q.formeModifiee();
        // Une autre forme oublie la suite ; le sous-preset la remet.
        p.choisirForme (numero == 1 ? 2 : 1);
        p.choisirForme (numero);
        ok = ok && p.planDeForme().suite == base;
        const auto formes = p.sousPresets (PluginProcessor::presetForme);
        ok = ok && formes.size() == 1 && p.rappelerSousPreset (formes.front(), e) && p.planDeForme().suite == perso
             && p.texteMenuForme() == nom && juce::roundToInt (p.apvts.getRawParameterValue ("forme")->load()) == numero;
        // Il ne reste jamais moins d'une partie.
        while (p.planDeForme().suite.size() > 1)
            p.supprimerPartie (0);
        ok = ok && ! p.supprimerPartie (0);
        verifier (ok, "etape CD : parties ajoutees et supprimees, forme \"(modifié)\", sous-preset de forme et etat (allers-retours)",
                  nomBase + " -> " + nom + " " + e);
    }

    // 5. Lecture tolerante : un etat d'avant CD (rien), un etat abime (suite illisible, cadenas hors plage).
    {
        PluginProcessor p;
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), static_cast<int> (etat.getSize()));
        auto arbre = juce::ValueTree::fromXml (*xml);
        for (const char* id : { "cadenas", "suite_perso", "suite_forme", "suite_ref", "suite_ref_forme", "suite_ref_nom" })
            arbre.removeProperty (id, nullptr);
        arbre.removeChild (arbre.getChildWithName ("REFERENCES"), nullptr);
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*arbre.createXml(), vieux);
        PluginProcessor q;
        q.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        const auto masque = [] (PluginProcessor& x) { int v = 0; for (int r = 0; r < nbRoles; ++r) v |= x.roleVerrouille (r) ? 1 << r : 0; return v; };
        bool ok = masque (q) == 0 && ! q.formeModifiee() && ! q.voixModifiee (partieAccords);
        arbre.setProperty ("cadenas", 99999, nullptr);
        arbre.setProperty ("suite_perso", "x,99,-3", nullptr);
        arbre.setProperty ("suite_forme", 2, nullptr);
        auto refs = juce::ValueTree ("REFERENCES");
        refs.appendChild (juce::ValueTree ("VOIX").setProperty ("role", "accords", nullptr).setProperty ("valeurs", "nan,7", nullptr), nullptr);
        arbre.appendChild (refs, nullptr);
        juce::MemoryBlock blesse;
        juce::AudioProcessor::copyXmlToBinary (*arbre.createXml(), blesse);
        PluginProcessor s2;
        s2.setStateInformation (blesse.getData(), static_cast<int> (blesse.getSize()));
        const auto plan = s2.planDeForme();
        bool indices = true;
        for (const int x : plan.suite)
            indices = indices && x >= 0 && x < static_cast<int> (plan.emplacements.size());
        ok = ok && masque (s2) == 0 && indices && ! s2.voixModifiee (partieAccords);
        verifier (ok, "etape CD : etat d'avant CD et etat abime (lecture tolerante)");
        // Etape DB : une reference FX a trois valeurs (0.1.50) garde son nom, les quatre options neuves lues coupees.
        {
            PluginProcessor source, relu;
            source.prendreReference (partieFx, "Mes FX");
            juce::MemoryBlock etat;
            source.getStateInformation (etat);
            auto vieux = juce::ValueTree::fromXml (*juce::AudioProcessor::getXmlFromBinary (etat.getData(), static_cast<int> (etat.getSize())));
            bool raccourci = false;
            for (auto voix : vieux.getChildWithName ("REFERENCES"))
                if (voix.getProperty ("role").toString() == "fx")
                {
                    auto v = juce::StringArray::fromTokens (voix.getProperty ("valeurs").toString(), ",", {});
                    raccourci = v.size() == 7;
                    v.removeRange (3, v.size() - 3);
                    voix.setProperty ("valeurs", v.joinIntoString (","), nullptr);
                }
            juce::MemoryBlock ancien;
            juce::AudioProcessor::copyXmlToBinary (*vieux.createXml(), ancien);
            relu.setStateInformation (ancien.getData(), static_cast<int> (ancien.getSize()));
            verifier (raccourci && relu.nomSousPreset (partieFx) == "Mes FX" && ! relu.voixModifiee (partieFx),
                      "etape DB : un Set de la 0.1.50 garde le nom de son sous-preset FX", relu.nomSousPreset (partieFx));
        }
    }

    // 6. Page Motifs des macros (R3) : sept macros, une par voix, dans l'ordre de leur curseur (du plus simple au plus dense).
    {
        Banc banc;
        auto& p = *banc.plugin;
        auto& m = p.lesMacros();
        m.choisirPage (Macros::pageMotifs);
        const auto& page = m.pageVue (Macros::pageMotifs);
        juce::StringArray ids;
        for (const auto& x : page.macros)
            for (const auto& c : x.cibles)
                ids.add (c.id);
        bool ok = page.nom == "Motifs" && ids.size() == 8 && ids.contains ("fx_jeu") && ids.contains ("motif") // etape CF : + les FX (8e) && ids.contains ("batterie_patron")
                  && ids.contains ("basse_jeu") && ids.contains ("contrechant_jeu") && ids.contains ("nappe_motif")
                  && ids.contains ("melodie_densite") && ids.contains ("arpege_ordre");
        // La macro des accords (4e) parcourt l'echelle des motifs : 0 = le premier, 1 = le dernier, et chaque pas dans
        // l'ordre de l'echelle.
        const auto echelle = echelleDesMotifs (compost_plugin::baseEmbarquee());
        auto* macro4 = p.apvts.getParameter ("macro_4");
        std::vector<int> vus;
        for (int k = 0; k <= 20; ++k)
        {
            macro4->beginChangeGesture();
            macro4->setValueNotifyingHost (static_cast<float> (k) / 20.0f);
            macro4->endChangeGesture();
            m.suivre();
            vus.push_back (juce::roundToInt (p.apvts.getParameter ("motif")->convertFrom0to1 (norme (p, "motif"))));
        }
        int dernier = -1;
        bool monotone = true;
        for (const int v : vus)
        {
            const auto it = std::find (echelle.begin(), echelle.end(), v);
            const int pos = it == echelle.end() ? -1 : static_cast<int> (it - echelle.begin());
            monotone = monotone && pos >= dernier;
            dernier = pos;
        }
        ok = ok && ! echelle.empty() && vus.front() == echelle.front() && vus.back() == echelle.back() && monotone;
        // Etat : la page et l'echelle des cibles gardees.
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        PluginProcessor q;
        q.setStateInformation (etat.getData(), static_cast<int> (etat.getSize()));
        ok = ok && q.lesMacros().page() == Macros::pageMotifs && q.lesMacros().macro (3).cibles.size() == 1
             && q.lesMacros().macro (3).cibles[0].echelle;
        verifier (ok, "etape CD : page Motifs des macros, un curseur de motif par voix, dans l'ordre de l'echelle ; etat",
                  juce::String (static_cast<int> (echelle.size())) + " motifs");
    }

    // 7. Interface : cadenas au bout du menu de chaque voix (chef), case vide a la disquette dans chaque menu (active
    // seulement si modifie), les sous-presets listes, le bouton des parties a droite des cases ; pupitre sans cadenas.
    {
        auto chef = std::make_unique<Banc>();
        auto& p = *chef->plugin;
        p.chef().attendre (20000);
        for (int i = 0; i < 20; ++i)
        {
            chef->bloc();
            p.synchroniserRoles();
        }
        p.rafraichirTableAffichee();
        p.choisirDossierPresets (dossier);
        for (int r = 0; r < nbRoles; ++r)
            p.prendreReference (r);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        if (editeur == nullptr)
        {
            verifier (false, "etape CD : editeur");
            return;
        }
        editeur->choisirEchelle (1.0f);
        editeur->adapter();
        editeur->cycleInterne().actualiser();
        editeur->releverSousPresets();
        juce::String trace;
        int cadenas = 0, fautes = 0;
        for (int r = 0; r < nbRoles; ++r)
        {
            auto& menu = editeur->menuDuRole (r);
            auto& cad = editeur->cadenasDuRole (r);
            if (! menu.isVisible())
                continue;
            cadenas += cad.isVisible() ? 1 : 0;
            fautes += cad.getBounds().intersects (menu.getBounds()) || cad.getWidth() < 16 ? 1 : 0;
        }
        const auto chercher = [] (const juce::PopupMenu& menu, int id, bool& actif)
        {
            for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();)
                if (it.getItem().itemID == id)
                {
                    actif = it.getItem().isEnabled;
                    return true;
                }
            return false;
        };
        bool actif = true;
        bool ok = cadenas >= 5 && fautes == 0;
        trace << (ok ? "1" : "0");
        ok = ok && chercher (editeur->menuDuRole (partieArpege).menuComplet(), MenuSousPresets::idExtras, actif) && ! actif;
        trace << (ok ? "1" : "0");
        poser (p, "arpege_octaves", 3.0f);
        editeur->releverSousPresets();
        ok = ok && chercher (editeur->menuDuRole (partieArpege).menuComplet(), MenuSousPresets::idExtras, actif) && actif
             && editeur->menuDuRole (partieArpege).getText().endsWith (suffixe);
        trace << (ok ? "1" : "0");
        // La disquette sauve ; le sous-preset apparait dans le menu (les deux de la section 3 aussi : meme dossier).
        juce::String nom, e;
        p.sauverSousPreset (partieArpege, nom, e);
        editeur->releverSousPresets();
        int articles = 0;
        const auto menuArpege = editeur->menuDuRole (partieArpege).menuComplet();
        for (juce::PopupMenu::MenuItemIterator it (menuArpege, true); it.next();)
            articles += it.getItem().itemID > MenuSousPresets::idExtras ? 1 : 0;
        ok = ok && articles == 3 && editeur->menuDuRole (partieArpege).getText() == nom;
        trace << (ok ? "1" : "0");
        // Le cadenas se ferme d'un clic.
        editeur->cadenasDuRole (partieBasse).onClick();
        ok = ok && p.roleVerrouille (partieBasse) && editeur->cadenasDuRole (partieBasse).getToggleState();
        trace << (ok ? "1" : "0");
        // Le bouton des parties, sur une forme a plusieurs parties : a droite des cases ; son menu ajoute apres la partie jouee.
        int numero = 1;
        for (int k = 1; k <= PluginProcessor::formeMax; ++k)
            if (const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), k); f != nullptr && compost::planForme (*f).suite.size() >= 4)
            {
                numero = k;
                break;
            }
        p.choisirForme (numero);
        editeur->releverSousPresets();
        editeur->adapter();
        const auto zb = editeur->boutonParties().getBoundsInParent(), zp = editeur->bandeParties().getBoundsInParent();
        const int avant = static_cast<int> (p.planDeForme().suite.size());
        editeur->choisirDansMenuParties (1);
        editeur->releverSousPresets();
        ok = ok && editeur->boutonParties().isVisible() && zb.getX() >= zp.getRight() && zb.getY() == zp.getY()
             && static_cast<int> (p.planDeForme().suite.size()) == avant + 1 && editeur->menuForme().getText().endsWith (suffixe);
        trace << (ok ? "1" : "0");
        bool formeActive = false;
        ok = ok && chercher (editeur->menuForme().menuComplet(), MenuSousPresets::idExtras, formeActive) && formeActive;
        trace << (ok ? "1" : "0");
        if (capture.isNotEmpty())
        {
            for (const float t : { 0.75f, 1.0f, 1.5f })
            {
                editeur->choisirEchelle (t);
                editeur->adapter();
                editeur->releverSousPresets();
                const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                auto f = juce::File (capture).getChildFile ("compost-cd-chef-" + juce::String (juce::roundToInt (t * 100)) + ".png");
                f.deleteFile();
                juce::FileOutputStream out (f);
                juce::PNGImageFormat().writeImageToStream (img, out);
            }
            editeur->choisirEchelle (1.0f);
            editeur->adapter();
        }
        verifier (ok, "etape CD : interface, cadenas (chef), case vide a la disquette (active si modifie), sous-presets listes, bouton des parties",
                  juce::String (cadenas) + " cadenas, " + juce::String (fautes) + " fautes " + trace);
        ed.reset();

        // Pupitre : pas de cadenas.
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (pupitre.plugin->createEditorAndMakeActive());
        auto* e2 = dynamic_cast<PluginEditor*> (ed2.get());
        int vus = 0;
        if (e2 != nullptr)
        {
            e2->adapter();
            e2->cycleInterne().actualiser();
            e2->releverSousPresets();
            for (int r = 0; r < nbRoles; ++r)
                vus += e2->cadenasDuRole (r).isVisible() ? 1 : 0;
            if (capture.isNotEmpty())
                for (const float t : { 0.75f, 1.0f, 1.5f })
                {
                    e2->choisirEchelle (t);
                    e2->adapter();
                    const auto img = ed2->createComponentSnapshot (ed2->getLocalBounds(), true, 1.0f);
                    auto f = juce::File (capture).getChildFile ("compost-cd-pupitre-" + juce::String (juce::roundToInt (t * 100)) + ".png");
                    f.deleteFile();
                    juce::FileOutputStream out (f);
                    juce::PNGImageFormat().writeImageToStream (img, out);
                }
        }
        verifier (e2 != nullptr && vus == 0, "etape CD : pupitre, aucun cadenas");
    }
    dossier.deleteRecursively();
}

//==============================================================================
// Etape CF (CHAINE-8.md, R1 de Fx : 8e voix FX / Transitions ; regles fx-*) : reglages en fin de liste, role qui exclut
// Batterie, Nappe et Contrechant, table calee sur les parties voisines, canal 8 seul et sa courbe (CC), blocs de 512 et
// 97, aucune note pendue, aucune allocation, Tous les roles et muet, clip, portee rythmique. Captures chef et pupitre.
void etapeCF()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto& connues = compost::partiesConnues();
    const auto rangPartie = [&connues] (const char* id)
    {
        for (size_t k = 0; k < connues.size(); ++k)
            if (connues[k].first == id)
                return static_cast<int> (k);
        return -1;
    };
    int formeElectro = -1;
    for (int k = 0; k <= PluginProcessor::formeMax && formeElectro < 0; ++k)
        if (const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), k); f != nullptr && f->id == "forme-electro")
            formeElectro = k;
    // Les reglages : en fin de liste, "fx" au 113e (le device Max parle par rang), suivis par les pupitres, hors des
    // emplacements, sauves et relus.
    {
        PluginProcessor p;
        const auto& params = p.getParameters();
        const auto idDe = [&] (int rang)
        {
            auto* r = dynamic_cast<juce::RangedAudioParameter*> (params[rang]);
            return r != nullptr ? r->getParameterID() : juce::String();
        };
        const bool rangs = params.size() == 125 /* etape DB : + 4 ; les quatre phrases : + 4 */ && idDe (112) == "fx" && idDe (113) == "muet_fx" && idDe (114) == "fx_jeu"
                           && idDe (115) == "fx_montee" && idDe (116) == "fx_courbe";
        bool hors = true;
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            hors = hors && ! juce::String (PluginProcessor::idsEmplacement[k]).startsWith ("fx");
        int r[PluginProcessor::reglagesParRoleMax] {};
        const int n = PluginProcessor::reglagesDuRole (partieFx, r);
        bool suivis = n == 7; // etape DB : 3 + les quatre options
        for (int i = 0; i < n; ++i)
            suivis = suivis && juce::String (PluginProcessor::idsRoles[r[i]]).startsWith ("fx_");
        const auto defauts = p.reglagesParametres();
        const bool neufs = defauts.fxJeu == jeuFxDefaut && defauts.fxMontee == monteeFxDefaut && defauts.fxCourbe == courbeFxDefaut
                           && mesuresDeMonteeFx (defauts.fxMontee) == 4 && numeroDeCourbeFx (defauts.fxCourbe) == 74
                           && p.roleDeLaPiste() == partieAccords && std::string (PluginProcessor::idsMuets[partieFx]) == "muet_fx"
                           && PluginProcessor::nomsDesRolesPiste().size() == nbRoles && std::string (PluginProcessor::idsMotifs[partieFx]) == "fx_jeu";
        p.apvts.getParameter ("fx_jeu")->setValueNotifyingHost (1.0f); // Plein
        p.apvts.getParameter ("fx_courbe")->setValueNotifyingHost (p.apvts.getParameter ("fx_courbe")->convertTo0to1 (2.0f)); // CC 1
        p.choisirRole (partieFx);
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto relus = q.reglagesParametres();
        const auto patch = juce::File (COMPOST_TESTS).getSiblingFile ("m4l").getChildFile ("Compost.maxpat").loadFileAsString();
        verifier (rangs && hors && suivis && neufs && relus.fxJeu == 2 && relus.fxCourbe == 2 && q.roleDeLaPiste() == partieFx
                      && patch.contains ("pak 113 0.") && patch.contains ("\"FX\""),
                  "etape CF : cinq reglages en fin de liste (fx au 113e), defauts, suivis, hors emplacements, sauves et relus, device Max",
                  juce::String (params.size()) + " " + juce::String ((int) rangs) + juce::String ((int) hors) + juce::String ((int) suivis) + juce::String ((int) neufs));
    }
    // Un etat d'avant les FX : muets et sans portee.
    {
        PluginProcessor p;
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        bool retire = false;
        if (xml != nullptr)
            for (auto* e = xml->getFirstChildElement(); e != nullptr;)
            {
                auto* suivant = e->getNextElement();
                if (e->getStringAttribute ("id") == "muet_fx")
                {
                    xml->removeChildElement (e, true);
                    retire = true;
                }
                e = suivant;
            }
        juce::MemoryBlock ancien;
        if (xml != nullptr)
            juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
        PluginProcessor q;
        q.setStateInformation (ancien.getData(), static_cast<int> (ancien.getSize()));
        verifier (retire && q.muet (partieFx) && (q.porteesVues() & (1 << partieFx)) == 0,
                  "etape CF : un etat d'avant les FX les garde muets et sans portee");
    }
    // Le role joue : Batterie, Nappe, Contrechant et FX s'excluent ; "partie" qui bouge seul (device Max) eteint les FX.
    {
        Banc b;
        auto& p = *b.plugin;
        p.choisirRole (partieFx);
        p.synchroniserPartie();
        const bool fx = p.roleDeLaPiste() == partieFx;
        p.choisirRole (partieContrechant);
        p.synchroniserPartie();
        const bool contre = p.roleDeLaPiste() == partieContrechant && p.apvts.getRawParameterValue ("fx")->load() < 0.5f;
        b.regler ("fx", 1.0f); // le device Max allume "fx" : il eteint le contrechant
        const bool retour = p.roleDeLaPiste() == partieFx && p.apvts.getRawParameterValue ("contrechant")->load() < 0.5f;
        b.regler ("batterie", 1.0f);
        const bool batterie = p.roleDeLaPiste() == partieBatterie && p.apvts.getRawParameterValue ("fx")->load() < 0.5f;
        b.regler ("fx", 1.0f);
        b.regler ("partie", 3.0f);
        const bool melodie = p.roleDeLaPiste() == partieMelodie && p.apvts.getRawParameterValue ("fx")->load() < 0.5f;
        verifier (fx && contre && retour && batterie && melodie, "etape CF : Batterie, Nappe, Contrechant et FX s'excluent ; partie qui bouge eteint les FX",
                  juce::String ((int) fx) + juce::String ((int) contre) + juce::String ((int) retour) + juce::String ((int) batterie) + juce::String ((int) melodie));
    }
    // La table : les FX suivent les parties voisines. Montee (partie) vers un drop : bruit montant de bout en bout, coup
    // inverse sur la derniere mesure, une rampe ; drop apres une montee : impact au premier temps ; sans voisine : rien ;
    // une boucle seule : un coup inverse discret.
    {
        const auto& base = compost_plugin::baseEmbarquee();
        Reglages r;
        r.accords = 4;
        r.partie = rangPartie ("montee");
        r.partiePrecedente = rangPartie ("intro");
        r.partieSuivante = rangPartie ("drop");
        auto t = std::make_unique<Table>();
        std::string e;
        const bool ok = composerTable (base, r, *t, e);
        const auto a = [] (const Table& x, int h, float debut, float fin)
        {
            for (int i = 0; i < x.nbFx; ++i)
                if (x.fx[i].hauteur == h && std::abs (x.fx[i].debut - debut) < 1.0e-3f && (fin < 0.0f || std::abs (x.fx[i].fin - fin) < 1.0e-3f))
                    return true;
            return false;
        };
        const float c = static_cast<float> (t->cases);
        const bool montee = ok && a (*t, compost::noteBruitMontant, 0.0f, c) && t->nbRampesFx == 1 && t->ccFx == 74
                            && std::abs (t->rampesFx[0].fin - c) < 1.0e-3f && t->rampesFx[0].a > 0.99f;
        bool inverse = false;
        for (int i = 0; i < t->nbFx; ++i)
            inverse = inverse || (t->fx[i].hauteur == compost::noteInverse && std::abs (t->fx[i].fin - c) < 1.0e-3f);
        r.partie = rangPartie ("drop");
        r.partiePrecedente = rangPartie ("montee");
        r.partieSuivante = rangPartie ("break");
        auto d = std::make_unique<Table>();
        composerTable (base, r, *d, e);
        const bool impact = a (*d, compost::noteImpact, 0.0f, -1.0f);
        r.partiePrecedente = r.partieSuivante = -1;
        auto seul = std::make_unique<Table>();
        composerTable (base, r, *seul, e);
        r.partie = rangPartie ("boucle");
        r.partiePrecedente = r.partieSuivante = rangPartie ("boucle");
        auto boucle = std::make_unique<Table>();
        composerTable (base, r, *boucle, e);
        r.fxCourbe = 0;
        auto sansCC = std::make_unique<Table>();
        composerTable (base, r, *sansCC, e);
        verifier (montee && inverse && impact && seul->nbFx == 0 && boucle->nbFx == 1 && boucle->fx[0].hauteur == compost::noteInverse
                      && sansCC->ccFx == 0,
                  "etape CF : FX dans la table, calees sur les parties voisines (montee, impact, rien sans voisine, boucle discrete)",
                  juce::String ((int) montee) + juce::String ((int) inverse) + juce::String ((int) impact) + " " + juce::String (seul->nbFx) + " "
                      + juce::String (boucle->nbFx) + " " + juce::String (e));
    }
    // La lecture : un chef en forme electro, sur la partie Montee, qui joue les FX : canal 8 seul (notes et CC 74 qui
    // monte) ; blocs de 512 et 97 : memes notes ; aucune note pendue ; aucune allocation ; Tous les roles et muet ; clip.
    {
        const auto jouer = [&] (int tailleBloc, bool tous, bool muet)
        {
            auto b = std::make_unique<Banc> (tailleBloc);
            b->quatreVoix = false;
            b->regler ("accords", 4.0f);
            b->plugin->choisirForme (formeElectro);
            b->plugin->choisirPartie (1); // la Montee
            b->plugin->synchroniserForme();
            if (tous)
                b->regler ("sortie", 1.0f);
            else
                b->plugin->choisirRole (partieFx);
            b->plugin->synchroniserPartie();
            if (muet)
                b->regler ("muet_fx", 1.0f);
            b->departAvecTable();
            b->secondes (8.0);
            return b;
        };
        const long allocs = sonde::compte.load();
        const auto a = jouer (512, false, false);
        const long nAlloc = sonde::compte.load() - allocs;
        const auto c = jouer (97, false, false);
        int autres = 0;
        for (const auto& e : a->evenements)
            autres += e.canal != canalFx ? 1 : 0;
        int ccAutres = 0, montees = 0, descentes = 0, dernier = -1;
        for (const auto& x : a->controles)
        {
            if (x.canal != canalFx || x.numero != 74)
            {
                ++ccAutres;
                continue;
            }
            if (dernier >= 0)
                (x.valeur > dernier ? montees : descentes) += 1;
            dernier = x.valeur;
        }
        const auto n512 = notesOn (*a, canalFx), n97 = notesOn (*c, canalFx);
        verifier (n512.size() >= 2 && autres == 0 && ccAutres == 0 && montees > 10,
                  "etape CF : la piste FX joue sur le canal 8 seul, sa courbe (CC 74) monte pendant la montee",
                  juce::String (static_cast<int> (n512.size())) + " notes, " + juce::String (autres) + " ailleurs, " + juce::String (ccAutres)
                      + " CC ailleurs, " + juce::String (montees) + " / " + juce::String (descentes));
        const auto jusqua = std::min (a->total, c->total) - 2048;
        Notes x, y;
        for (const auto& v : n512)
            if (v.first < jusqua)
                x.push_back (v);
        for (const auto& v : n97)
            if (v.first < jusqua)
                y.push_back (v);
        verifier (! x.empty() && x == y, "etape CF : memes FX aux memes echantillons, blocs de 512 et de 97");
        a->tete.lecture = false;
        a->secondes (0.5);
        int apres = 0;
        for (const auto& e : a->evenements)
            apres += e.canal == canalFx ? (e.on ? 1 : -1) : 0;
        int repos = -1;
        for (const auto& v : a->controles)
            if (v.canal == canalFx)
                repos = v.valeur;
        verifier (apres == 0 && repos == 0, "etape CF : a l'arret, aucun FX pendu, la courbe revient a 0", juce::String (apres) + " " + juce::String (repos));
       #if COMPOST_SONDE
        verifier (nAlloc == 0, "etape CF : aucune allocation dans processBlock avec les FX", juce::String (nAlloc));
       #endif
        juce::ignoreUnused (nAlloc);
        const auto t = jouer (512, true, false);
        const auto m = jouer (512, true, true);
        verifier (! notesOn (*t, canalFx).empty() && notesOn (*m, canalFx).empty() && ! notesOn (*m, 2).empty(),
                  "etape CF : Tous les roles joue les FX au canal 8 ; muets, ils se taisent et les accords jouent");
        const auto clip = a->plugin->ecrireClip (PluginProcessor::roleFx);
        int notesClip = 0, ccClip = 0;
        {
            juce::MidiFile f;
            juce::FileInputStream in (clip);
            if (in.openedOk() && f.readFrom (in) && f.getNumTracks() > 0)
                for (const auto* e : *f.getTrack (0))
                {
                    notesClip += e->message.isNoteOn() ? 1 : 0;
                    ccClip += e->message.isController() && e->message.getControllerNumber() == 74 ? 1 : 0;
                }
        }
        const bool nomClip = clip.getFileName().startsWith ("Compost-FX");
        clip.deleteFile();
        const auto tableA = a->plugin->tableVue();
        verifier (notesClip == tableA.nbFx && ccClip > 10 && nomClip, "etape CF : le clip des FX porte leurs frappes et leur courbe",
                  juce::String (notesClip) + " / " + juce::String (tableA.nbFx) + ", " + juce::String (ccClip) + " CC");
    }
    // L'interface : la portee FX sous la Batterie, en frappes ; reglages en facade. Captures chef et pupitre.
    {
        Banc b;
        auto& p = *b.plugin;
        b.regler ("accords", 4.0f);
        p.choisirForme (formeElectro);
        p.choisirPartie (1);
        p.synchroniserForme();
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        bool ok = false;
        juce::String detail;
        if (auto* editeur = dynamic_cast<PluginEditor*> (ed.get()))
        {
            p.rafraichirTableAffichee();
            p.afficherRole (partieFx);
            editeur->adapter();
            editeur->resized();
            (void) ed->createComponentSnapshot (ed->getLocalBounds());
            const auto geo = editeur->cycleInterne().geometrie (p.tableAffichee());
            const bool portee = geo.rangeeDe (partieFx) != nullptr && geo.rangeeDe (partieBatterie) != nullptr
                                && geo.rangeeDe (partieFx)->zone.getY() < geo.rangeeDe (partieMelodie)->zone.getY(); // etape DG : au-dessus de la melodie
            const bool frappes = editeur->cycleInterne().fxDessinees > 0 && editeur->cycleInterne().chevauchementsFx == 0
                                 && editeur->cycleInterne().batterieDessinee > 0;
            const bool menu = editeur->menuDuRole (partieFx).getNumItems() >= nbJeuxFx;
            if (capture.isNotEmpty())
                for (const float k : { 0.75f, 1.0f, 1.5f })
                {
                    editeur->choisirEchelle (k);
                    editeur->adapter();
                    const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                    auto f = juce::File (capture).getChildFile ("compost-cf-chef-" + juce::String (juce::roundToInt (k * 100)) + ".png");
                    f.deleteFile();
                    juce::FileOutputStream out (f);
                    juce::PNGImageFormat().writeImageToStream (img, out);
                }
            editeur->choisirEchelle (1.0f);
            ok = portee && frappes && menu;
            detail << (int) portee << (int) frappes << (int) menu << " " << editeur->cycleInterne().fxDessinees << " frappes, "
                   << editeur->cycleInterne().chevauchementsFx << " chevauchements";
            p.editorBeingDeleted (ed.get());
        }
        verifier (ok, "etape CF : portee FX au-dessus de la Melodie, en frappes sans chevauchement, menu des trois jeux", detail);
        // Pupitre FX.
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.plugin->choisirRole (partieFx);
        pupitre.plugin->synchroniserPartie();
        b.secondes (0.5); // le chef publie sa table, le pupitre la prend
        pupitre.secondes (0.5);
        pupitre.plugin->rafraichirTableAffichee();
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (pupitre.plugin->createEditorAndMakeActive());
        if (auto* e2 = dynamic_cast<PluginEditor*> (ed2.get()); e2 != nullptr && capture.isNotEmpty())
            for (const float k : { 0.75f, 1.0f, 1.5f })
            {
                e2->choisirEchelle (k);
                e2->adapter();
                const auto img = ed2->createComponentSnapshot (ed2->getLocalBounds(), true, 1.0f);
                auto f = juce::File (capture).getChildFile ("compost-cf-pupitre-" + juce::String (juce::roundToInt (k * 100)) + ".png");
                f.deleteFile();
                juce::FileOutputStream out (f);
                juce::PNGImageFormat().writeImageToStream (img, out);
            }
    }
}

/** Variantes par genre : chaque variante de la banque se pose, joue sa phrase et demande son son, sans toucher aux autres voix. */
void variantesParGenre()
{
    using namespace compost_plugin;
    const auto& base = compost_plugin::baseEmbarquee();
    const auto canalDuRole = [] (int r) { return r == partieNappe ? canalNappe : r == partieContrechant ? canalContrechant
                                                      : r == partieBatterie ? canalBatterie : r == partieFx ? canalFx : r + 1; };
    const auto& banque = PluginProcessor::banquePrincipale();
    int posees = 0, presets = 0, phrases = 0;
    juce::String ecarts, e;
    for (int k = 0; k < static_cast<int> (banque.size()); ++k)
    {
        bool en = false;
        for (int r = 0; r < nbRoles; ++r)
            en = en || ! PluginProcessor::variantes (k, r).empty();
        if (! en)
            continue;
        ++presets;
        PluginProcessor p;
        p.poserPrincipal (k, e);
        const auto lireLesAutres = [&p] (int saufCeRole)
        {
            std::vector<float> v;
            for (int r = 0; r < nbRoles; ++r)
            {
                int rangs[PluginProcessor::reglagesParRoleMax] {};
                const int n = PluginProcessor::reglagesDuRole (r, rangs);
                for (int i = 0; i < n && r != saufCeRole; ++i)
                    v.push_back (p.apvts.getParameter (PluginProcessor::idsRoles[rangs[i]])->getValue());
            }
            return v;
        };
        const auto notesDe = [&p, &base] (int role)
        {
            auto t = std::make_unique<Table>();
            std::string erreur;
            composerTable (base, p.reglagesAffiches(), *t, erreur);
            std::vector<std::array<float, 3>> v;
            const auto prendre = [&v] (const NoteLigne* n, int nb)
            {
                for (int i = 0; i < nb; ++i)
                    v.push_back ({ n[i].debut, n[i].fin, static_cast<float> (n[i].hauteur) });
            };
            if (role == partieBasse)
                prendre (t->basse, t->nbBasse);
            else if (role == partieArpege)
                prendre (t->arpege, t->nbArpege);
            else if (role == partieMelodie)
                prendre (t->melodie, t->nbMelodie);
            else if (role == partieContrechant)
                prendre (t->contrechant, t->nbContrechant);
            return v;
        };
        for (int r = 0; r < nbRoles; ++r)
        {
            const auto origine = notesDe (r);
            const auto autres = lireLesAutres (r);
            auto precedente = origine;
            for (const auto& v : PluginProcessor::variantes (k, r))
            {
                const auto qui = banque[static_cast<size_t> (k)].id + "/" + juce::String (r) + "/" + juce::String (v.numero) + " ";
                if (! p.poserVariante (r, v.numero, e) || p.varianteDeVoix (r) != v.numero || p.nomSousPreset (r) != v.nom || p.voixModifiee (r))
                    ecarts << "pose " << qui;
                if (lireLesAutres (r) != autres)
                    ecarts << "autres " << qui;
                if (p.apvts.getParameter (juce::String ("phrase_") + PluginProcessor::idsPortees[r]) != nullptr)
                {
                    const auto notes = notesDe (r);
                    if (notes.empty() || notes == precedente || notes == origine)
                        ecarts << "notes " << qui;
                    precedente = notes;
                    // La meme hauteur que les autres basses : la fondamentale entre 38 et 49, rien sous 35.
                    if (r == partieBasse && ! notes.empty()
                        && (std::min_element (notes.begin(), notes.end(), [] (const auto& x, const auto& y) { return x[2] < y[2]; })->at (2) < 35.0f || notes.front()[2] > 61.0f))
                        ecarts << "hauteur " << qui;
                    ++phrases;
                }
                ++posees;
            }
            if (! PluginProcessor::variantes (k, r).empty())
            {
                if (! p.poserVariante (r, 1, e) || p.varianteDeVoix (r) != 1 || notesDe (r) != origine)
                    ecarts << "retour " << r << " ";
                if (p.poserVariante (r, 99, e))
                    ecarts << "inconnue acceptee ";
            }
        }
    }
    verifier (presets == 4 && posees == 57 && phrases > 20 && ecarts.isEmpty(),
              "variantes : chacune se pose, change les notes de sa voix et rien d'autre ; la 1 rend le preset",
              juce::String (presets) + " " + juce::String (posees) + " " + juce::String (phrases) + " " + ecarts);

    // Le CC 118 part avec le CC 119, avant lui ; changer la variante seule renvoie les deux ; gardee dans l'etat.
    Banc b;
    auto& p = *b.plugin;
    b.quatreVoix = false;
    b.regler ("sortie", 1.0f);
    p.poserPrincipal (PluginProcessor::indicePrincipal ("banque-psy-groovy"), e);
    b.departAvecTable();
    b.secondes (0.5);
    const auto dernier = [&b, &canalDuRole] (size_t debut, int role, int numero)
    {
        int v = -1;
        for (size_t i = debut; i < b.controles.size(); ++i)
            if (b.controles[i].canal == canalDuRole (role) && b.controles[i].numero == numero)
                v = b.controles[i].valeur;
        return v;
    };
    const bool depart = dernier (0, partieBasse, 118) == 1 && dernier (0, partieBasse, 119) == 70;
    const size_t debut = b.controles.size();
    p.poserVariante (partieBasse, 3, e);
    p.chef().attendre (20000);
    b.secondes (4.0);
    bool ordre = false;
    for (size_t i = debut; i + 1 < b.controles.size(); ++i)
        ordre = ordre || (b.controles[i].numero == 118 && b.controles[i].valeur == 3 && b.controles[i + 1].numero == 119 && b.controles[i + 1].valeur == 70);
    const bool seule = dernier (debut, partieArpege, 118) == -1;
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    PluginProcessor relu;
    relu.setStateInformation (etat.getData(), static_cast<int> (etat.getSize()));
    const auto phrase = [] (PluginProcessor& q, const char* role) { return juce::roundToInt (q.apvts.getRawParameterValue (juce::String ("phrase_") + role)->load()); };
    const bool garde = relu.varianteDeVoix (partieBasse) == 3 && relu.varianteDeVoix (partieArpege) == 1 && phrase (relu, "basse") == 2;
    // Un autre preset : la variante s'oublie, sauf sous cadenas.
    p.poserVariante (partieArpege, 2, e);
    p.verrouillerRole (partieBasse, true);
    p.poserPrincipal (PluginProcessor::indicePrincipal ("banque-techno"), e);
    const bool oubli = p.varianteDeVoix (partieArpege) == 1 && phrase (p, "arpege") == 0 && p.varianteDeVoix (partieBasse) == 3 && phrase (p, "basse") == 2;
    verifier (depart && ordre && seule && garde && oubli, "variantes : CC 118 avant le 119, sur la seule voix changee ; etat ; oubliee au preset suivant, sauf cadenas",
              juce::String ((int) depart) + juce::String ((int) ordre) + juce::String ((int) seule) + juce::String ((int) garde) + juce::String ((int) oubli));

    // Choisir un autre jeu dans le menu quitte la phrase : sinon il ne s'entendrait pas.
    {
        PluginProcessor q;
        q.poserPrincipal (PluginProcessor::indicePrincipal ("banque-psy-groovy"), e);
        q.poserVariante (partieBasse, 2, e);
        q.suivreReferences();
        const bool reste = phrase (q, "basse") == 1;
        auto* jeu = q.apvts.getParameter ("basse_jeu");
        jeu->setValueNotifyingHost (jeu->convertTo0to1 (1.0f));
        q.suivreReferences();
        verifier (reste && phrase (q, "basse") == 0 && ! q.voixModifiee (partieBasse), "variantes : un autre jeu choisi quitte la phrase ecrite");
    }

    // Hors de quatre vrais temps, aucune voix ne joue sa phrase, quelle que soit la duree des accords ; a 4/4, toutes.
    {
        struct Mesure { double noires; int num, den, parAccord; bool phrases; };
        juce::String faux;
        for (const auto& m : { Mesure { 4.0, 4, 4, 1, true }, Mesure { 4.0, 4, 4, 2, true }, Mesure { 4.0, 2, 2, 1, true }, Mesure { 3.0, 3, 4, 1, false },
                               Mesure { 3.0, 3, 4, 4, false }, Mesure { 2.0, 2, 4, 2, false }, Mesure { 3.0, 6, 8, 4, false }, Mesure { 5.0, 5, 4, 1, false },
                               Mesure { 3.5, 7, 8, 1, false }, Mesure { 6.0, 12, 8, 1, false } })
        {
            Reglages r;
            r.basseJeu = 1;
            r.mesureNoires = m.noires;
            r.mesureNum = m.num;
            r.mesureDen = m.den;
            r.mesuresParAccord = m.parAccord;
            auto sans = std::make_unique<Table>(), avec = std::make_unique<Table>();
            std::string erreur;
            composerTable (base, r, *sans, erreur);
            r.phraseBasse = 1;
            r.phraseArpege = 5;
            r.phraseMelodie = 9;
            r.phraseContrechant = 12;
            composerTable (base, r, *avec, erreur);
            const auto pareil = [] (const NoteLigne* x, int nx, const NoteLigne* y, int ny)
            {
                bool p = nx == ny;
                for (int i = 0; p && i < nx; ++i)
                    p = x[i].hauteur == y[i].hauteur && std::abs (x[i].debut - y[i].debut) < 1.0e-6f && std::abs (x[i].fin - y[i].fin) < 1.0e-6f;
                return p;
            };
            const bool basse = pareil (sans->basse, sans->nbBasse, avec->basse, avec->nbBasse), arpege = pareil (sans->arpege, sans->nbArpege, avec->arpege, avec->nbArpege);
            const bool melodie = pareil (sans->melodie, sans->nbMelodie, avec->melodie, avec->nbMelodie);
            const bool contrechant = pareil (sans->contrechant, sans->nbContrechant, avec->contrechant, avec->nbContrechant);
            if (sans->nbBasse == 0 || sans->nbMelodie == 0 || basse == m.phrases || arpege == m.phrases || melodie == m.phrases || contrechant == m.phrases)
                faux << m.num << "/" << m.den << "x" << m.parAccord << ":" << (int) basse << (int) arpege << (int) melodie << (int) contrechant << " ";
        }
        verifier (faux.isEmpty(), "variantes : phrases a 4/4 seulement, toutes les voix ensemble, quelle que soit la duree des accords", faux);
    }

    // Un projet d'avant : ses voix gardent leur nom et ne se disent pas modifiees.
    {
        PluginProcessor q;
        q.poserPrincipal (PluginProcessor::indicePrincipal ("banque-psytrance"), e);
        for (const int r : { partieBasse, partieArpege, partieMelodie, partieContrechant, partieBatterie })
            q.poserPrincipalVoix (r, PluginProcessor::indicePrincipal ("banque-psytrance"), e);
        juce::MemoryBlock m;
        q.getStateInformation (m);
        auto arbre = juce::ValueTree::fromXml (*juce::AudioProcessor::getXmlFromBinary (m.getData(), static_cast<int> (m.getSize())));
        auto refs = arbre.getChildWithName ("REFERENCES");
        refs.removeProperty ("patrons", nullptr);
        for (auto voix : refs)
        {
            auto valeurs = juce::StringArray::fromTokens (voix["valeurs"].toString(), ",", {});
            const auto role = voix["role"].toString();
            if (role == "batterie")
            {
                const auto avant = [] (double x) { return juce::String (x * (nbPatrons - 1) / 33.0, 6); };
                voix.setProperty ("motif", avant (voix["motif"]), nullptr);
                valeurs.set (0, avant (valeurs[0].getDoubleValue()));
            }
            else if (role == "basse" || role == "arpege" || role == "melodie" || role == "contrechant")
                valeurs.remove (valeurs.size() - 1);
            voix.setProperty ("valeurs", valeurs.joinIntoString (","), nullptr);
        }
        juce::MemoryBlock vieux;
        juce::AudioProcessor::copyXmlToBinary (*arbre.createXml(), vieux);
        PluginProcessor relu2;
        relu2.setStateInformation (vieux.getData(), static_cast<int> (vieux.getSize()));
        relu2.suivreReferences();
        relu2.suivreReferences();
        juce::String perdus;
        for (const int r : { partieBasse, partieArpege, partieMelodie, partieContrechant, partieBatterie })
            if (relu2.nomSousPreset (r) != q.nomSousPreset (r) || relu2.voixModifiee (r))
                perdus << r << ":" << relu2.texteMenuVoix (r) << " ";
        verifier (refs.getNumChildren() > 0 && q.nomSousPreset (partieBasse) == "Psytrance" && perdus.isEmpty(), "variantes : un projet d'avant garde le nom de ses voix", perdus);
    }

    // Le menu de la voix : la section en tete, la posee cochee ; un clic la pose. Un preset sans variantes n'a pas la section.
    {
        PluginProcessor q;
        q.prepareToPlay (48000.0, 480);
        q.poserPrincipal (PluginProcessor::indicePrincipal ("banque-psy-groovy"), e);
        q.synchroniserForme();
        q.synchroniserPartie();
        std::unique_ptr<juce::AudioProcessorEditor> ed (q.createEditor());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        const auto compter = [editeur] (int& cochee)
        {
            int n = 0;
            cochee = 0;
            const auto menu = editeur->menuDuRole (partieBasse).menuComplet();
            for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();)
                if (const int id = it.getItem().itemID - MenuSousPresets::idVariantes; id > 0)
                {
                    ++n;
                    cochee = it.getItem().isTicked ? id : cochee;
                }
            return n;
        };
        int cochee = 0;
        bool ok = editeur != nullptr && compter (cochee) == 5 && cochee == 1;
        editeur->menuDuRole (partieBasse).choisirExtra (MenuSousPresets::idVariantes + 3);
        ok = ok && compter (cochee) == 5 && cochee == 3 && q.varianteDeVoix (partieBasse) == 3
             && editeur->menuDuRole (partieBasse).getText() == PluginProcessor::variantes (q.principalDeVoix (partieBasse), partieBasse)[1].nom;
        if (const auto dossier = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {}); dossier.isNotEmpty())
        {
            const auto ecrire = [&dossier] (juce::Component& c, const char* nom)
            {
                const auto f = juce::File (dossier).getChildFile (nom);
                f.deleteFile();
                juce::FileOutputStream out (f);
                juce::PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f), out);
            };
            ecrire (*ed, "compost-variantes.png");
            editeur->menuDuRole (partieBasse).showPopup();
            for (int i = 0; i < juce::Desktop::getInstance().getNumComponents(); ++i)
                if (auto* c = juce::Desktop::getInstance().getComponent (i); c != nullptr && c != ed.get() && c->isShowing())
                    ecrire (*c, "compost-variantes-menu.png");
            juce::PopupMenu::dismissAllActiveMenus();
        }
        // Le jeu d'origine rechoisi dans la liste : le reglage du jeu ne bouge pas, la phrase s'arrete quand meme.
        if (editeur->menuDuRole (partieBasse).choisi)
            editeur->menuDuRole (partieBasse).choisi();
        ok = ok && phrase (q, "basse") == 0 && ! q.voixModifiee (partieBasse);
        q.poserPrincipal (PluginProcessor::indicePrincipal ("banque-techno"), e);
        ok = ok && compter (cochee) == 0;
        q.editorBeingDeleted (ed.get());
        ed.reset();
        verifier (ok, "variantes : en tete du menu de la voix, la posee cochee, un clic la pose ; rien pour un preset sans variantes");
    }
}

/** Lien avec Humus : le numero du preset principal (CC 119 = 20 + numero fige), par role joue ; preset pour une voix. */
void lienHumus()
{
    using namespace compost_plugin;
    // Les numeros ne changent plus jamais (Humus les connait) : un preset ajoute prend le suivant, a la fin de cette liste.
    static const char* const figes[] = {
        "banque-blues-lent", "banque-jazz-ballade", "banque-soul-ballade", "banque-classique-prelude",
        "banque-metal-lent", "banque-ambient", "banque-pop-ballade", "banque-reggae",
        "banque-lofi", "banque-dub", "banque-trip-hop", "banque-blues",
        "banque-hip-hop", "banque-chillout", "banque-reggaeton", "banque-classique",
        "banque-folk", "banque-metal-six-huit", "banque-soul-funk", "banque-country-boom-chicka",
        "banque-pop-rock", "banque-afrobeat", "banque-pop-synthe", "banque-country",
        "banque-blues-rock", "banque-deep-house", "banque-dub-techno", "banque-house",
        "banque-bossa", "banque-techno", "banque-techno-roulante", "banque-goa",
        "banque-metal", "banque-jazz", "banque-trap", "banque-ska",
        "banque-psytrance", "banque-jazz-valse", "banque-dark-psy", "banque-classique-valse",
        "banque-drum-and-bass", "banque-punk", "banque-pop-punk", "banque-salsa",
        "banque-punk-hardcore",
        "banque-psychill", "banque-psybient", "banque-chillgressive", "banque-psy-progressive",
        "banque-psy-groovy", "banque-full-on", "banque-forest", "banque-hitech",
        "banque-mentalcore", "banque-acidcore", "banque-tribe", "banque-disco",
        "banque-synthwave", "banque-cloud", "banque-post-rock", "banque-rock-psyche"
    };
    bool connus = PluginProcessor::jeuDuPreset (-1) == 0 && PluginProcessor::banquePrincipale().size() == std::size (figes);
    for (int k = 0; k < static_cast<int> (std::size (figes)); ++k)
        connus = connus && PluginProcessor::jeuDuPreset (PluginProcessor::indicePrincipal (figes[k])) == 21 + k;
    verifier (connus, "lien Humus : chaque preset de la banque a son numero, fige par identifiant (21 et plus)");

    // Le canal des notes de chaque role : Nappe 5, Contrechant 6 (pas le rang du role + 1).
    const auto canalDuRole = [] (int r) { return r == partieNappe ? canalNappe : r == partieContrechant ? canalContrechant
                                                      : r == partieBatterie ? canalBatterie : r == partieFx ? canalFx : r + 1; };
    // Les CC 119 sortis depuis "debut", par canal (dernier numero, 0 : aucun) ; "autres" : sur un canal interdit.
    const auto recus = [] (const Banc& b, size_t debut)
    {
        std::array<int, 17> v {};
        for (size_t i = debut; i < b.controles.size(); ++i)
            if (b.controles[i].numero == PluginProcessor::ccJeuDeSons)
                v[static_cast<size_t> (b.controles[i].canal)] = b.controles[i].valeur;
        return v;
    };
    const auto attendu = [&] (int basse, int reste)
    {
        std::array<int, 17> v {};
        for (int r = 0; r < nbRoles; ++r)
            v[static_cast<size_t> (canalDuRole (r))] = r == partieBasse ? basse : reste;
        return v;
    };
    const auto nommer = [] (Banc& b, const char* id)
    {
        juce::String e;
        const bool ok = b.plugin->poserPrincipal (PluginProcessor::indicePrincipal (id), e);
        b.plugin->synchroniserForme();
        b.plugin->synchroniserPartie();
        return ok;
    };
    const auto numeroDe = [] (const char* id)
    {
        return PluginProcessor::jeuDuPreset (PluginProcessor::indicePrincipal (id));
    };
    Banc chef;
    chef.quatreVoix = false;
    chef.regler ("sortie", 1.0f);
    chef.departAvecTable();
    chef.secondes (0.5);
    const auto rien = recus (chef, 0);
    chef.tete.lecture = false;
    chef.secondes (0.1);
    const int reggae = numeroDe ("banque-reggae"), trap = numeroDe ("banque-trap");
    size_t debut = chef.controles.size();
    bool pose = nommer (chef, "banque-reggae");
    chef.plugin->chef().attendre (20000);
    chef.secondes (0.2);
    const auto arret = recus (chef, debut);
    verifier (pose && reggae > 0 && trap > 0 && reggae != trap && rien == std::array<int, 17> {} && arret == attendu (reggae, reggae),
              "lien Humus : rien sans preset principal ; pose a l'arret, le numero sort sur chaque role, batterie et FX compris",
              juce::String (reggae) + " " + juce::String (arret[1]) + " " + juce::String (arret[2]) + " " + juce::String (arret[7]));

    // Au depart de la lecture : redit, avant la premiere note ; puis plus rien, meme a l'arret.
    debut = chef.controles.size();
    const size_t notes = chef.evenements.size();
    chef.tete.lecture = true;
    const long allocs = sonde::compte.load();
    chef.secondes (3.0);
    const long nAlloc = sonde::compte.load() - allocs;
    chef.tete.lecture = false;
    chef.secondes (0.2);
    int envois = 0;
    juce::int64 premier = -1;
    for (size_t i = debut; i < chef.controles.size(); ++i)
        if (chef.controles[i].numero == PluginProcessor::ccJeuDeSons)
        {
            ++envois;
            premier = premier < 0 ? chef.controles[i].echantillon : premier;
        }
    bool avant = premier >= 0 && chef.evenements.size() > notes;
    if (avant)
        avant = premier <= chef.evenements[notes].echantillon;
    verifier (envois == nbRoles && avant && recus (chef, debut) == attendu (reggae, reggae),
              "lien Humus : redit une fois par role au depart, pas apres la premiere note, pas de retour au repos a l'arret", juce::String (envois));
   #if COMPOST_SONDE
    verifier (nAlloc == 0, "lien Humus : aucune allocation dans processBlock", juce::String (nAlloc));
   #endif
    juce::ignoreUnused (nAlloc);

    // Cadenas : la basse garde son jeu de sons ; garde dans l'etat ; un etat d'avant prend l'esthetique du preset.
    chef.plugin->verrouillerRole (partieBasse, true);
    pose = nommer (chef, "banque-trap");
    chef.plugin->chef().attendre (20000);
    chef.secondes (0.2);
    debut = chef.controles.size();
    chef.tete.lecture = true;
    chef.secondes (0.5);
    const bool cadenas = recus (chef, debut) == attendu (reggae, trap);
    juce::MemoryBlock etat;
    chef.plugin->getStateInformation (etat);
    const auto relire = [&] (bool ancien)
    {
        auto arbre = juce::ValueTree::fromXml (*juce::AudioProcessor::getXmlFromBinary (etat.getData(), static_cast<int> (etat.getSize())));
        if (ancien)
            arbre.removeProperty ("jeux_sons", nullptr);
        juce::MemoryBlock m;
        juce::AudioProcessor::copyXmlToBinary (*arbre.createXml(), m);
        Banc b;
        b.plugin->setStateInformation (m.getData(), static_cast<int> (m.getSize()));
        b.departAvecTable();
        b.secondes (0.5);
        return recus (b, 0);
    };
    const bool garde = relire (false) == attendu (reggae, trap), vieux = relire (true) == attendu (trap, trap);
    verifier (pose && cadenas && garde && vieux, "lien Humus : un role a cadenas garde son jeu de sons, dans l'etat aussi ; Set d'avant : celui du preset",
              juce::String ((int) cadenas) + juce::String ((int) garde) + juce::String ((int) vieux));

    // Preset "tous les roles" rappele : plus de preset principal, mais le role a cadenas garde son numero.
    {
        PluginProcessor p;
        juce::String e;
        p.poserPrincipal (PluginProcessor::indicePrincipal ("banque-reggae"), e);
        p.verrouillerRole (partieBasse, true);
        const auto usine = PluginProcessor::presetsUsine();
        const bool ok = ! usine.empty() && p.rappelerPreset (usine.front(), e);
        const auto apres = p.numerosJeuxSons();
        verifier (ok && apres[partieBasse] == reggae && apres[partieMelodie] == 0, "lien Humus : un preset rappele ne touche pas au numero d'un role a cadenas",
                  juce::String (apres[partieBasse]) + " " + juce::String (apres[partieMelodie]) + " " + e);
    }

    // En lecture, redemarrage Mesure : un autre preset, le numero sort avant les notes de la nouvelle table ; et sur les
    // canaux ou sortent vraiment des notes de Nappe et de Contrechant.
    {
        Banc b;
        b.quatreVoix = false;
        b.regler ("sortie", 1.0f);
        nommer (b, "banque-reggae");
        for (const char* muet : { "muet_nappe", "muet_contrechant" })
            b.regler (muet, 0.0f);
        b.departAvecTable();
        b.secondes (4.0);
        std::set<int> canaux;
        for (const auto& x : b.evenements)
            if (x.canal != canalBatterie && x.canal != canalFx)
                canaux.insert (x.canal);
        std::set<int> canauxCC;
        for (const auto& x : b.controles)
            if (x.numero == PluginProcessor::ccJeuDeSons)
                canauxCC.insert (x.canal);
        const size_t depuis = b.controles.size();
        nommer (b, "banque-trap");
        b.plugin->chef().attendre (20000);
        b.secondes (4.0);
        verifier (canaux.count (canalNappe) == 1 && canaux.count (canalContrechant) == 1
                      && std::includes (canauxCC.begin(), canauxCC.end(), canaux.begin(), canaux.end()) && recus (b, depuis) == attendu (trap, trap),
                  "lien Humus : le numero sort sur les canaux des notes ; preset change en lecture : le nouveau numero",
                  juce::String (static_cast<int> (canaux.size())) + " " + juce::String (static_cast<int> (canauxCC.size())));
    }

    // Un preset pour une seule voix : ses reglages et son numero, dans toutes les parties ; rien d'autre ne bouge.
    {
        Banc b;
        b.quatreVoix = false;
        b.regler ("sortie", 1.0f);
        nommer (b, "banque-pop-rock");
        auto& p = *b.plugin;
        const auto lire = [&p] (const juce::String& id) { return p.apvts.getRawParameterValue (id)->load(); };
        // Le temoin : la basse du preset vise, pose en entier ailleurs.
        PluginProcessor temoin;
        juce::String e;
        const int vise = PluginProcessor::indicePrincipal ("banque-dub");
        temoin.poserPrincipal (vise, e);
        // Deux parties deja reglees (le couplet et une autre), la basse muette.
        const int partie = juce::roundToInt (lire ("emplacement"));
        b.regler ("emplacement", static_cast<float> (partie == 2 ? 1 : 2));
        p.synchroniserPartie();
        b.regler ("emplacement", static_cast<float> (partie));
        p.synchroniserPartie();
        b.regler ("muet_basse", 1.0f);
        std::map<juce::String, float> avant;
        for (auto* x : p.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (x))
                avant[r->paramID] = r->getValue();
        const auto principal = p.principalCourant();
        const float courbe = 2.0f, numero = 1.0f; // des messages de controle regles pour le synthe de la piste : gardes
        b.regler ("basse_cc_courbe", courbe);
        b.regler ("basse_cc_numero", numero);
        for (const char* id : { "basse_cc_courbe", "basse_cc_numero" })
            avant[id] = p.apvts.getParameter (id)->getValue();
        p.verrouillerRole (partieBasse, true); // un cadenas n'empeche pas un choix fait pour la voix
        const bool ok = p.poserPrincipalVoix (partieBasse, vise, e);
        juce::StringArray change;
        for (auto* x : p.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (x); r != nullptr && std::abs (avant[r->paramID] - r->getValue()) > 1.0e-6f)
                change.add (r->paramID);
        bool seule = change.contains ("muet_basse") && change.contains ("basse_jeu");
        for (const auto& id : change)
            seule = seule && (id == "muet_basse" || id == "basse_jeu" || id == "basse_approche");
        const float voulu = temoin.apvts.getRawParameterValue ("basse_jeu")->load();
        const bool ici = lire ("basse_jeu") == voulu && lire ("muet_basse") < 0.5f && p.principalCourant() == principal
                         && p.principalDeVoix (partieBasse) == vise && p.principalDeVoix (partieMelodie) == PluginProcessor::indicePrincipal ("banque-pop-rock")
                         && p.texteMenuVoix (partieBasse) == PluginProcessor::banquePrincipale()[static_cast<size_t> (vise)].nom;
        b.regler ("emplacement", static_cast<float> (partie == 2 ? 1 : 2));
        p.synchroniserPartie();
        const bool ailleurs = lire ("basse_jeu") == voulu && ! p.voixModifiee (partieBasse)
                              && p.texteMenuVoix (partieBasse) == PluginProcessor::banquePrincipale()[static_cast<size_t> (vise)].nom;
        verifier (ok && seule && ici && ailleurs, "preset pour une voix : sa voix seule change, dans chaque partie, et n'est plus muette",
                  juce::String ((int) ok) + juce::String ((int) seule) + juce::String ((int) ici) + juce::String ((int) ailleurs) + " " + change.joinIntoString (","));
        b.departAvecTable();
        b.secondes (0.5);
        const bool sort = recus (b, 0) == attendu (numeroDe ("banque-dub"), numeroDe ("banque-pop-rock"));
        juce::MemoryBlock m;
        p.getStateInformation (m);
        PluginProcessor relu;
        relu.setStateInformation (m.getData(), static_cast<int> (m.getSize()));
        const bool memoire = relu.numerosJeuxSons() == p.numerosJeuxSons() && relu.principalDeVoix (partieBasse) == vise
                             && relu.texteMenuVoix (partieBasse) == p.texteMenuVoix (partieBasse);
        verifier (sort && memoire, "preset pour une voix : son numero sort sur son canal, garde dans l'etat", juce::String ((int) sort) + juce::String ((int) memoire));

        // Les noms suivent dans les parties jamais visitees ; un preset du morceau pose ensuite les efface partout.
        {
            PluginProcessor q;
            const auto aller = [&q] (int n)
            {
                auto* x = q.apvts.getParameter ("emplacement");
                x->setValueNotifyingHost (x->convertTo0to1 (static_cast<float> (n)));
                q.synchroniserEmplacement();
                q.suivreReferences();
            };
            const auto nom = [] (int k) { return PluginProcessor::banquePrincipale()[static_cast<size_t> (k)].nom; };
            q.poserPrincipal (PluginProcessor::indicePrincipal ("banque-pop-rock"), e);
            const int ici2 = juce::roundToInt (q.apvts.getRawParameterValue ("emplacement")->load()), la = ici2 == 3 ? 4 : 3;
            q.poserPrincipalVoix (partieNappe, vise, e);
            aller (la);
            const bool neuve = q.texteMenuVoix (partieNappe) == nom (vise);
            q.poserPrincipal (PluginProcessor::indicePrincipal ("banque-goa"), e);
            const int apres = juce::roundToInt (q.apvts.getRawParameterValue ("emplacement")->load());
            bool efface = q.texteMenuVoix (partieNappe) != nom (vise);
            aller (apres == la ? ici2 : la);
            efface = efface && ! q.texteMenuVoix (partieNappe).startsWith (nom (vise)) && ! q.voixModifiee (partieNappe);
            verifier (neuve && efface, "preset pour une voix : son nom suit dans une partie neuve, un preset du morceau l'efface partout",
                      juce::String ((int) neuve) + juce::String ((int) efface) + " " + q.texteMenuVoix (partieNappe));
        }

        PluginProcessor pu;
        if (auto* x = pu.apvts.getParameter ("mode"))
            x->setValueNotifyingHost (1.0f);
        verifier (! pu.poserPrincipalVoix (partieBasse, vise, e) && ! p.poserPrincipalVoix (partieBasse, 999, e) && ! p.poserPrincipalVoix (nbRoles, vise, e)
                      && p.principalDeVoix (partieBasse) == vise,
                  "preset pour une voix : refuse sur un pupitre, hors banque ou sans role");

        // Le menu de la voix : une ligne qui ouvre la banque, le preset de la voix coche ; choisir un article le pose.
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
        bool menuOk = editeur != nullptr;
        if (menuOk)
        {
            editeur->adapter();
            auto& boite = editeur->presetDuRole (partieBasse); // etape DG : son propre bouton, sur la ligne de la voix
            int presets = 0, coches = 0;
            for (const auto& g : editeur->listePresets (partieBasse).groupes)
                for (const auto& a : g.articles)
                {
                    ++presets;
                    coches += a.coche && a.id == 1000 + vise ? 1 : 0;
                }
            const int goa = PluginProcessor::indicePrincipal ("banque-goa");
            editeur->choisirPresetVoix (partieBasse, goa);
            menuOk = presets == static_cast<int> (PluginProcessor::banquePrincipale().size()) && coches == 1 && p.principalDeVoix (partieBasse) == goa
                     && boite.isVisible() && boite.getButtonText() == PluginProcessor::banquePrincipale()[static_cast<size_t> (goa)].nom;
            if (const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {}); capture.isNotEmpty())
            {
                const auto ecrire = [&capture] (juce::Component& c, const char* nom)
                {
                    auto f = juce::File (capture).getChildFile (nom);
                    f.deleteFile();
                    juce::FileOutputStream out (f);
                    juce::PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds(), true, 1.5f), out);
                };
                p.chef().attendre (20000);
                p.rafraichirTableAffichee();
                editeur->cycleInterne().actualiser();
                ecrire (*ed, "compost-voix-chef.png");
                const auto fenetres = [&] (const char* nom)
                {
                    for (int i = 0; i < juce::Desktop::getInstance().getNumComponents(); ++i)
                        if (auto* c = juce::Desktop::getInstance().getComponent (i); c != nullptr && c != ed.get() && c->isShowing())
                            ecrire (*c, nom);
                    juce::PopupMenu::dismissAllActiveMenus();
                };
                boite.onClick();
                fenetres ("compost-voix-banque.png");
            }
        }
        verifier (menuOk, "preset pour une voix : son bouton ouvre la banque, coche le preset de la voix et le pose");
    }

    // Un pupitre Nappe : son canal seul, le numero du chef.
    Banc pupitre;
    pupitre.regler ("mode", 1.0f);
    pupitre.plugin->choisirRole (partieNappe);
    pupitre.plugin->synchroniserPartie();
    chef.secondes (0.2);
    pupitre.secondes (1.0);
    std::array<int, 17> nappe {};
    nappe[static_cast<size_t> (canalNappe)] = trap;
    verifier (recus (pupitre, 0) == nappe, "lien Humus : un pupitre envoie le numero du chef, sur le canal de son role seul");
}

/** Etape DB (chaine 9) : la suite des FX. Quatre options de la voix FX, coupees par defaut : echo (42), coupure (43, les
    roles tons se taisent une mesure avant une partie plus forte), descente de 808 (44), balayage (45, courbe en
    aller-retour). Regles fx-echo, fx-coupure, fx-descente, fx-balayage. */
void etapeDB()
{
    using namespace compost_plugin;
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto& connues = compost::partiesConnues();
    const auto rangPartie = [&connues] (const char* id)
    {
        for (size_t k = 0; k < connues.size(); ++k)
            if (connues[k].first == id)
                return static_cast<int> (k);
        return -1;
    };
    int formeElectro = -1;
    for (int k = 0; k <= PluginProcessor::formeMax && formeElectro < 0; ++k)
        if (const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), k); f != nullptr && f->id == "forme-electro")
            formeElectro = k;
    static const char* const ids[4] = { "fx_echo", "fx_coupure", "fx_descente", "fx_balayage" };
    // Les reglages : quatre de plus en fin de liste (les 117 d'avant a leur rang), a deux positions, coupes par defaut,
    // suivis par les pupitres, hors des emplacements, poses par la banque principale, sauves et relus ; absents d'un etat
    // d'avant : coupes.
    {
        PluginProcessor p;
        const auto& params = p.getParameters();
        const auto idDe = [&] (int rang)
        {
            auto* r = dynamic_cast<juce::RangedAudioParameter*> (params[rang]);
            return r != nullptr ? r->getParameterID() : juce::String();
        };
        bool rangs = params.size() == 125 && idDe (112) == "fx" && idDe (116) == "fx_courbe";
        bool deux = true, hors = true, principaux = true;
        for (int k = 0; k < 4; ++k)
        {
            rangs = rangs && idDe (117 + k) == ids[k];
            auto* c = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (ids[k]));
            deux = deux && c != nullptr && c->choices.size() == (k == 3 ? 3 : 2) && c->getIndex() == 0 && c->choices[0] == juce::String::fromUTF8 ("Coupé")
                   && c->choices[1] == (k == 3 ? juce::String ("8 mesures") : juce::String::fromUTF8 ("Allumé")) && std::abs (static_cast<juce::AudioProcessorParameter*> (c)->getDefaultValue()) < 1.0e-6f;
            bool dedans = false;
            for (int i = 0; PluginProcessor::reglagesPrincipaux[i] != nullptr; ++i)
                dedans = dedans || std::string (PluginProcessor::reglagesPrincipaux[i]) == ids[k];
            principaux = principaux && dedans;
            hors = hors && std::string (PluginProcessor::idsRoles[62 + k]) == ids[k];
        }
        for (int k = 0; k < PluginProcessor::nbReglagesEmplacement; ++k)
            hors = hors && ! juce::String (PluginProcessor::idsEmplacement[k]).startsWith ("fx");
        int r[PluginProcessor::reglagesParRoleMax] {};
        const bool suivis = PluginProcessor::reglagesDuRole (partieFx, r) == 7 && r[3] == 62 && r[6] == 65;
        const auto defauts = p.reglagesParametres();
        const bool neufs = defauts.fxEcho == 0 && defauts.fxCoupure == 0 && defauts.fxDescente == 0 && defauts.fxBalayage == 0
                           && Reglages {}.fxEcho == 0 && Reglages {}.fxCoupure == 0 && Reglages {}.fxDescente == 0 && Reglages {}.fxBalayage == 0;
        p.apvts.getParameter ("fx_echo")->setValueNotifyingHost (1.0f);
        p.apvts.getParameter ("fx_balayage")->setValueNotifyingHost (1.0f);
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        PluginProcessor q;
        q.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        const auto relus = q.reglagesParametres();
        // Un etat d'avant (sans les quatre) relu par une instance qui les avait allumes : coupes.
        auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        int retires = 0;
        if (xml != nullptr)
            for (auto* e = xml->getFirstChildElement(); e != nullptr;)
            {
                auto* suivant = e->getNextElement();
                for (const char* id : ids)
                    if (e->getStringAttribute ("id") == id)
                    {
                        xml->removeChildElement (e, true);
                        ++retires;
                        break;
                    }
                e = suivant;
            }
        juce::MemoryBlock ancien;
        if (xml != nullptr)
            juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
        PluginProcessor v;
        for (const char* id : ids)
            v.apvts.getParameter (id)->setValueNotifyingHost (1.0f);
        v.setStateInformation (ancien.getData(), static_cast<int> (ancien.getSize()));
        const auto vieux = v.reglagesParametres();
        verifier (rangs && deux && hors && principaux && suivis && neufs && relus.fxEcho == 1 && relus.fxCoupure == 0 && relus.fxDescente == 0
                      && relus.fxBalayage == 2 && retires == 4 && vieux.fxEcho == 0 && vieux.fxCoupure == 0 && vieux.fxDescente == 0 && vieux.fxBalayage == 0,
                  "etape DB : quatre reglages en fin de liste (rangs 118 a 121), Coupe / Allume, coupes par defaut, suivis, hors emplacements, "
                  "sauves et relus, absents d'un etat d'avant = coupes",
                  juce::String (params.size()) + " " + juce::String ((int) rangs) + juce::String ((int) deux) + juce::String ((int) hors)
                      + juce::String ((int) principaux) + juce::String ((int) suivis) + juce::String ((int) neufs) + " " + juce::String (retires));
    }
    // La table. Options coupees : aucune frappe 42 a 45, aucune coupure. Allumees : chaque frappe a sa place ; la coupure
    // vide la derniere mesure des lignes des roles tons, pas la batterie.
    {
        const auto& base = compost_plugin::baseEmbarquee();
        const auto compter = [] (const Table& x, int h)
        {
            int n = 0;
            for (int i = 0; i < x.nbFx; ++i)
                n += x.fx[i].hauteur == h ? 1 : 0;
            return n;
        };
        const auto a = [] (const Table& x, int h, float debut, float fin)
        {
            for (int i = 0; i < x.nbFx; ++i)
                if (x.fx[i].hauteur == h && std::abs (x.fx[i].debut - debut) < 1.0e-3f && std::abs (x.fx[i].fin - fin) < 1.0e-3f)
                    return true;
            return false;
        };
        const auto dans = [] (const NoteLigne* l, int n, float d, float f)
        {
            int k = 0;
            for (int i = 0; i < n; ++i)
                k += l[i].fin > d + 1.0e-3f && l[i].debut < f - 1.0e-3f ? 1 : 0;
            return k;
        };
        Reglages r;
        r.accords = 4;
        r.partie = rangPartie ("couplet");
        r.partiePrecedente = rangPartie ("intro");
        r.partieSuivante = rangPartie ("refrain");
        auto sans = std::make_unique<Table>();
        std::string e;
        const bool ok = composerTable (base, r, *sans, e);
        const float c = static_cast<float> (sans->cases);
        const float mesure = c / 4.0f; // quatre accords d'une mesure
        bool aucune = ok && ! aCoupure (*sans);
        for (int h = compost::noteEcho; h <= compost::noteBalayage; ++h)
            aucune = aucune && compter (*sans, h) == 0;
        auto r2 = r;
        r2.fxEcho = r2.fxCoupure = 1;
        auto avec = std::make_unique<Table>();
        const bool ok2 = composerTable (base, r2, *avec, e);
        const bool frappes = ok2 && a (*avec, compost::noteCoupure, c - mesure, c) && a (*avec, compost::noteEcho, c - mesure / 2.0f, c)
                             && compter (*avec, compost::noteCoupure) == 1 && compter (*avec, compost::noteEcho) == 1;
        const bool fenetre = aCoupure (*avec) && std::abs (avec->coupureDebut - (c - mesure)) < 1.0e-3f && std::abs (avec->coupureFin - c) < 1.0e-3f;
        const float d = c - mesure;
        const int tonsSans = dans (sans->basse, sans->nbBasse, d, c) + dans (sans->arpege, sans->nbArpege, d, c) + dans (sans->melodie, sans->nbMelodie, d, c)
                             + dans (sans->nappe, sans->nbNappe, d, c) + dans (sans->contrechant, sans->nbContrechant, d, c);
        const int tonsAvec = dans (avec->basse, avec->nbBasse, d, c) + dans (avec->arpege, avec->nbArpege, d, c) + dans (avec->melodie, avec->nbMelodie, d, c)
                             + dans (avec->nappe, avec->nbNappe, d, c) + dans (avec->contrechant, avec->nbContrechant, d, c)
                             + dans (avec->ornements, avec->nbOrnements, d, c);
        bool batterie = avec->nbBatterie == sans->nbBatterie && sans->nbBatterie > 0 && dans (avec->batterie, avec->nbBatterie, d, c) > 0;
        for (int i = 0; i < sans->nbBatterie && batterie; ++i)
            batterie = avec->batterie[i].debut == sans->batterie[i].debut && avec->batterie[i].hauteur == sans->batterie[i].hauteur;
        // Avant la coupure, rien ne change dans les lignes.
        bool debutPareil = true;
        for (int i = 0; i < avec->nbArpege && debutPareil; ++i)
            debutPareil = avec->arpege[i].debut == sans->arpege[i].debut && avec->arpege[i].hauteur == sans->arpege[i].hauteur;
        // Les accords du clip et de la portee (notesDuRole) : rien dans la mesure coupee, deux tours.
        const double l = noiresParCase (*avec, 4.0);
        int accordsSans = 0, accordsAvec = 0;
        for (const auto& n : notesDuRole (*sans, 0b1110u, false, 4.0, 2))
            for (int k = 0; k < 2; ++k)
                accordsSans += n.fin > (k * c + d) * l + 1.0e-6 && n.debut < (k + 1) * c * l - 1.0e-6 ? 1 : 0;
        for (const auto& n : notesDuRole (*avec, 0b1110u, false, 4.0, 2))
            for (int k = 0; k < 2; ++k)
                accordsAvec += n.fin > (k * c + d) * l + 1.0e-6 && n.debut < (k + 1) * c * l - 1.0e-6 ? 1 : 0;
        verifier (aucune && frappes && fenetre && tonsSans > 0 && tonsAvec == 0 && batterie && debutPareil && accordsSans > 0 && accordsAvec == 0,
                  "etape DB : options coupees, la table d'avant ; coupure : derniere mesure sans role ton (lignes et accords), batterie intacte, "
                  "frappes 43 tenue et 42 sur le 3e temps",
                  juce::String ((int) aucune) + juce::String ((int) frappes) + juce::String ((int) fenetre) + " " + juce::String (tonsSans) + " -> "
                      + juce::String (tonsAvec) + ", accords " + juce::String (accordsSans) + " -> " + juce::String (accordsAvec) + " "
                      + juce::String ((int) batterie) + juce::String ((int) debutPareil) + " " + juce::String (e));
        // Avec des ornements d'accords (ecrits apres les autres lignes) : la ligne et le clip se taisent aussi.
        auto ro = r;
        ro.ornements = 100;
        auto orneSans = std::make_unique<Table>(), orneAvec = std::make_unique<Table>();
        composerTable (base, ro, *orneSans, e);
        ro.fxCoupure = 1;
        composerTable (base, ro, *orneAvec, e);
        const auto clipDans = [&] (const Table& x)
        {
            int n = 0;
            for (const auto& y : notesDuRole (x, 0b1110u, false, 4.0, 1))
                n += y.fin > d * l + 1.0e-6 && y.debut < c * l - 1.0e-6 ? 1 : 0;
            return n;
        };
        const int ornSans = dans (orneSans->ornements, orneSans->nbOrnements, d, c), ornAvec = dans (orneAvec->ornements, orneAvec->nbOrnements, d, c);
        verifier (ornSans > 0 && ornAvec == 0 && orneAvec->nbOrnements > 0 && clipDans (*orneSans) > 0 && clipDans (*orneAvec) == 0,
                  "etape DB : les ornements d'accords se taisent aussi pendant la coupure (table et clip)",
                  juce::String (ornSans) + " -> " + juce::String (ornAvec) + ", clip " + juce::String (clipDans (*orneSans)) + " -> "
                      + juce::String (clipDans (*orneAvec)));
        // Avec un groove, aucune note d'accord de quelques milliemes juste avant la coupure.
        int miettes = 0;
        for (int g = 1; g < nbGrooves; ++g)
            for (int m = 0; m < nbMotifs; ++m) // le motif decide de ce que le groove avance
            {
                auto rg = r;
                rg.groove = g;
                rg.motif = m;
                rg.fxCoupure = 1;
                auto t = std::make_unique<Table>();
                composerTable (base, rg, *t, e);
                for (const auto& y : notesDuRole (*t, 0b1110u, false, 4.0, 1))
                    miettes += y.debut >= d * l - 0.05 && y.debut < d * l - 1.0e-6 ? 1 : 0;
            }
        verifier (miettes == 0, "etape DB : avec un groove, pas de note d'accord ecourtee juste avant la coupure", juce::String (miettes));
        // Pas de coupure dans une boucle (pas de partie plus forte apres) ; l'echo y joue.
        auto rb = r2;
        rb.partie = rb.partiePrecedente = rb.partieSuivante = rangPartie ("boucle");
        auto boucle = std::make_unique<Table>();
        composerTable (base, rb, *boucle, e);
        // Descente : au premier temps d'une partie plus forte, une mesure, avec l'impact.
        auto rd = r;
        rd.partie = rangPartie ("refrain");
        rd.partiePrecedente = rangPartie ("couplet");
        rd.partieSuivante = rangPartie ("couplet");
        rd.fxDescente = 1;
        auto descente = std::make_unique<Table>();
        composerTable (base, rd, *descente, e);
        // Balayage : quatre accords de quatre mesures (16 mesures), deux tranches ; huit mesures : aucune.
        auto rl = r;
        rl.partie = rangPartie ("drop");
        rl.partiePrecedente = rangPartie ("montee");
        rl.partieSuivante = rangPartie ("break");
        rl.fxBalayage = 1;
        auto court = std::make_unique<Table>();
        composerTable (base, rl, *court, e);
        rl.mesuresParAccord = 4;
        auto longue = std::make_unique<Table>();
        const bool ok3 = composerTable (base, rl, *longue, e);
        const float cl = static_cast<float> (longue->cases);
        int rampesBalayage = 0;
        for (int i = 0; i < longue->nbRampesFx; ++i)
            rampesBalayage += std::abs ((longue->rampesFx[i].fin - longue->rampesFx[i].debut) - cl / 4.0f) < 1.0e-3f ? 1 : 0;
        // Les quatre ensemble, Plein, 32 mesures : tout tient dans la table.
        auto rt = rl;
        rt.accords = 8;
        rt.fxJeu = 2;
        rt.fxMontee = 3;
        rt.fxEcho = rt.fxCoupure = rt.fxDescente = 1;
        rt.partiePrecedente = rangPartie ("couplet");
        rt.partie = rangPartie ("montee");
        rt.partieSuivante = rangPartie ("drop");
        auto tout = std::make_unique<Table>();
        const bool ok4 = composerTable (base, rt, *tout, e);
        verifier (! aCoupure (*boucle) && compter (*boucle, compost::noteCoupure) == 0 && compter (*boucle, compost::noteEcho) == 1
                      && a (*descente, compost::noteDescente, 0.0f, mesure) && compter (*descente, compost::noteImpact) == 1
                      && compter (*court, compost::noteBalayage) == 0 && ok3 && a (*longue, compost::noteBalayage, 0.0f, cl / 2.0f)
                      && a (*longue, compost::noteBalayage, cl / 2.0f, cl) && rampesBalayage == 4 && longue->nbRampesFx <= rampesFxMax
                      && ok4 && tout->nbFx > 0 && tout->nbFx <= 256 && tout->nbRampesFx <= rampesFxMax && aCoupure (*tout),
                  "etape DB : boucle sans coupure, descente avec l'impact, balayage a partir de 16 mesures (deux tranches, quatre rampes), "
                  "les quatre en Plein sur 32 mesures tiennent dans la table",
                  juce::String (compter (*boucle, compost::noteEcho)) + " " + juce::String (compter (*court, compost::noteBalayage)) + " "
                      + juce::String (compter (*longue, compost::noteBalayage)) + " " + juce::String (rampesBalayage) + " rampes, " + juce::String (tout->nbFx)
                      + " frappes, " + juce::String (tout->nbRampesFx) + " rampes " + juce::String (e));
    }
    // La lecture, chef en "Tous les roles", forme electro sur l'Intro (suivie de la Montee, plus forte), 120 a la noire :
    // cycle de 4 mesures = 8 s, la mesure coupee de 6 a 8 s puis de 14 a 16 s. Sans l'option : tout joue. Avec : aucun role
    // ton n'attaque ni ne sonne dans la mesure coupee, la batterie y joue les memes frappes, la frappe 43 y est tenue.
    {
        const auto jouer = [&] (int tailleBloc, bool coupure, int role, bool autres)
        {
            auto b = std::make_unique<Banc> (tailleBloc);
            b->quatreVoix = false;
            b->tete.bpm = 120.0;
            b->regler ("accords", 4.0f);
            b->plugin->choisirForme (formeElectro);
            b->plugin->choisirPartie (0); // l'Intro : la Montee la suit
            b->plugin->synchroniserForme();
            if (role < 0)
            {
                b->regler ("sortie", 1.0f);
                for (const char* muet : { "muet_nappe", "muet_contrechant", "muet_fx" })
                    b->regler (muet, 0.0f);
            }
            else
                b->plugin->choisirRole (role);
            if (coupure)
                b->regler ("fx_coupure", 1.0f);
            if (autres)
                for (const char* id : { "fx_echo", "fx_descente", "fx_balayage" })
                    b->regler (id, 1.0f);
            b->plugin->synchroniserPartie();
            b->departAvecTable();
            b->secondes (16.0);
            return b;
        };
        constexpr juce::int64 sr = 48000;
        const auto dansCoupure = [] (juce::int64 e) { return (e >= 6 * sr && e < 8 * sr) || (e >= 14 * sr && e < 16 * sr); };
        // Notes des canaux "de" a "a" attaquees dans une mesure coupee, ou qui y sonnent encore 20 ms apres son debut.
        const auto presentes = [&] (const Banc& b, int de, int a)
        {
            int n = 0;
            std::vector<std::pair<int, int>> ouvertes;
            juce::int64 passe[2] = { 6 * sr + sr / 50, 14 * sr + sr / 50 };
            int k = 0;
            for (const auto& e : b.evenements)
            {
                while (k < 2 && e.echantillon > passe[k])
                {
                    n += static_cast<int> (ouvertes.size());
                    ++k;
                }
                if (e.canal < de || e.canal > a)
                    continue;
                if (e.on)
                {
                    ouvertes.push_back ({ e.canal, e.hauteur });
                    n += dansCoupure (e.echantillon) ? 1 : 0;
                }
                else
                    for (auto it = ouvertes.begin(); it != ouvertes.end(); ++it)
                        if (it->first == e.canal && it->second == e.hauteur)
                        {
                            ouvertes.erase (it);
                            break;
                        }
            }
            return n;
        };
        const auto frappesDans = [&] (const Banc& b, int canal)
        {
            Notes n;
            for (const auto& e : b.evenements)
                if (e.on && e.canal == canal && dansCoupure (e.echantillon))
                    n.push_back ({ e.echantillon, e.hauteur });
            return n;
        };
        const long allocs = sonde::compte.load();
        const auto avec = jouer (512, true, -1, false);
        const long nAlloc = sonde::compte.load() - allocs;
        const auto sans = jouer (512, false, -1, false);
        const auto petit = jouer (97, true, -1, false);
        int tenue43 = 0;
        for (const auto& e : avec->evenements)
            tenue43 += e.on && e.canal == canalFx && e.hauteur == compost::noteCoupure && (std::abs (e.echantillon - 6 * sr) <= 2 || std::abs (e.echantillon - 14 * sr) <= 2) ? 1 : 0;
        int fxNeufsSans = 0;
        for (const auto& e : sans->evenements)
            fxNeufsSans += e.on && e.canal == canalFx && e.hauteur >= compost::noteEcho ? 1 : 0;
        verifier (presentes (*sans, 1, 6) > 0 && presentes (*avec, 1, 6) == 0 && ! frappesDans (*sans, canalBatterie).empty()
                      && frappesDans (*avec, canalBatterie) == frappesDans (*sans, canalBatterie) && tenue43 == 2 && fxNeufsSans == 0,
                  "etape DB : lecture, la coupure fait taire basse, accords, arpege, melodie, nappe et contrechant ; batterie intacte ; frappe 43 tenue",
                  juce::String (presentes (*sans, 1, 6)) + " -> " + juce::String (presentes (*avec, 1, 6)) + ", batterie "
                      + juce::String (static_cast<int> (frappesDans (*avec, canalBatterie).size())) + ", 43 : " + juce::String (tenue43));
        // Hors des mesures coupees, les memes attaques que sans l'option (canaux 1 a 6 et 10).
        const auto hors = [&] (const Banc& b)
        {
            Notes n;
            for (const auto& e : b.evenements)
                if (e.on && e.canal != canalFx && ! dansCoupure (e.echantillon) && e.echantillon < 16 * sr - 2048)
                    n.push_back ({ e.echantillon, e.canal * 128 + e.hauteur });
            return n;
        };
        verifier (! hors (*avec).empty() && hors (*avec) == hors (*sans), "etape DB : hors de la mesure coupee, les memes notes que sans l'option");
        Notes x, y;
        for (const auto& e : avec->evenements)
            if (e.on && e.echantillon < 16 * sr - 2048)
                x.push_back ({ e.echantillon, e.canal * 128 + e.hauteur });
        for (const auto& e : petit->evenements)
            if (e.on && e.echantillon < 16 * sr - 2048)
                y.push_back ({ e.echantillon, e.canal * 128 + e.hauteur });
        verifier (! x.empty() && x == y, "etape DB : memes notes aux memes echantillons, blocs de 512 et de 97");
        avec->tete.lecture = false;
        avec->secondes (0.5);
        verifier (avec->tenues() == 0, "etape DB : a l'arret, aucune note pendue", juce::String (avec->tenues()));
       #if COMPOST_SONDE
        verifier (nAlloc == 0, "etape DB : aucune allocation dans processBlock avec la coupure", juce::String (nAlloc));
       #endif
        juce::ignoreUnused (nAlloc);
        // Les quatre options ensemble : la piste FX seule ne joue que le canal 8 ; echo sur le 3e temps de la mesure 4.
        const auto fx = jouer (512, true, partieFx, true);
        int ailleurs = 0, echos = 0;
        for (const auto& e : fx->evenements)
        {
            ailleurs += e.canal != canalFx ? 1 : 0;
            echos += e.on && e.hauteur == compost::noteEcho && (std::abs (e.echantillon - 7 * sr) <= 2 || std::abs (e.echantillon - 15 * sr) <= 2) ? 1 : 0;
        }
        verifier (ailleurs == 0 && echos == 2, "etape DB : pupitre FX, canal 8 seul, echo sur le 3e temps de la derniere mesure",
                  juce::String (ailleurs) + " " + juce::String (echos));
        // Coupure allumee au milieu de la mesure concernee (redemarrage Instantane) : l'accord deja tenu s'arrete.
        for (const bool allumer : { false, true })
        {
            Banc direct;
            direct.tete.bpm = 120.0;
            direct.regler ("redemarrage", static_cast<float> (PluginProcessor::redemarrageInstantane));
            direct.regler ("accords", 4.0f);
            direct.plugin->choisirForme (formeElectro);
            direct.plugin->choisirPartie (0);
            direct.plugin->synchroniserForme();
            direct.plugin->choisirRole (partieAccords);
            direct.plugin->synchroniserPartie();
            direct.departAvecTable();
            direct.secondes (6.5);
            const int avant = direct.tenues();
            if (allumer)
                direct.regler ("fx_coupure", 1.0f);
            direct.plugin->chef().attendre (20000);
            direct.secondes (0.5);
            const int apres = direct.tenues();
            verifier (avant > 0 && (allumer ? apres == 0 : apres > 0),
                      allumer ? "etape DB : coupure allumee pendant la mesure concernee, l'accord tenu s'arrete" : "etape DB : sans elle, l'accord tient",
                      juce::String (avant) + " -> " + juce::String (apres));
        }
        // Un pupitre Accords relie a ce chef respecte la coupure (elle est dans la table qu'il recoit).
        auto chef = jouer (512, true, -1, false);
        Banc pupitre;
        pupitre.tete.bpm = 120.0;
        pupitre.regler ("mode", 1.0f);
        pupitre.plugin->choisirRole (partieAccords);
        pupitre.plugin->synchroniserPartie();
        chef->secondes (0.5);
        pupitre.secondes (16.0);
        int avantCoupure = 0;
        for (const auto& e : pupitre.evenements)
            avantCoupure += e.on && e.canal == 2 && e.echantillon >= 8 * sr && e.echantillon < 14 * sr ? 1 : 0;
        int pendant = 0;
        for (const auto& e : pupitre.evenements)
            pendant += e.on && e.echantillon >= 14 * sr && e.echantillon < 16 * sr ? 1 : 0;
        verifier (avantCoupure > 0 && pendant == 0, "etape DB : un pupitre Accords se tait pendant la mesure coupee du chef",
                  juce::String (avantCoupure) + " " + juce::String (pendant));
    }
    // La banque principale : les presets dont le champ fx decrit un des quatre effets allument l'option et jouent les FX.
    {
        Banc b;
        auto& p = *b.plugin;
        const auto poser = [&] (const char* id)
        {
            const int k = PluginProcessor::indicePrincipal (id);
            if (k < 0)
                return false;
            juce::String e;
            return p.poserPrincipal (k, e);
        };
        const auto allume = [&] (const char* id) { return p.apvts.getRawParameterValue (id)->load() > 0.5f; };
        const bool reggae = poser ("banque-reggae") && allume ("fx_echo") && ! allume ("fx_coupure") && ! p.muet (partieFx);
        const bool hiphop = poser ("banque-hip-hop") && allume ("fx_coupure") && ! allume ("fx_echo") && ! p.muet (partieFx);
        const bool trap = poser ("banque-trap") && allume ("fx_descente") && ! allume ("fx_coupure") && ! p.muet (partieFx);
        const bool ambient = poser ("banque-ambient") && allume ("fx_balayage") && ! allume ("fx_descente") && ! p.muet (partieFx);
        const bool folk = poser ("banque-folk") && ! allume ("fx_echo") && ! allume ("fx_coupure") && ! allume ("fx_descente") && ! p.muet (partieFx);
        verifier (reggae && hiphop && trap && ambient && folk,
                  "etape DB : banque principale, reggae (echo), hip-hop (coupure), trap (descente), ambient (balayage) ; un preset qui ne les nomme pas les recoupe",
                  juce::String ((int) reggae) + juce::String ((int) hiphop) + juce::String ((int) trap) + juce::String ((int) ambient) + juce::String ((int) folk));
    }
    // L'interface : les quatre options de la voix FX a l'ecran, a cote de Montee et Courbe, visibles sans "Plus",
    // avec info-bulle et double-clic = defaut, sans recouvrement, dans le panneau. Captures chef et pupitre.
    {
        Banc b;
        auto& p = *b.plugin;
        b.regler ("accords", 4.0f);
        p.choisirForme (formeElectro);
        p.choisirPartie (0);
        p.synchroniserForme();
        b.regler ("fx_echo", 1.0f);
        b.regler ("fx_coupure", 1.0f);
        p.chef().attendre (20000);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        bool ok = false;
        juce::String detail;
        if (auto* editeur = dynamic_cast<PluginEditor*> (ed.get()))
        {
            p.rafraichirTableAffichee();
            editeur->choisirVoix (partieFx);
            editeur->adapter();
            editeur->resized();
            (void) ed->createComponentSnapshot (ed->getLocalBounds());
            bool visibles = true, bulles = true, defauts = true, dedans = true, separes = true;
            for (int k = 1; k <= 6; ++k)
            {
                auto& x = editeur->reglageFx (k);
                // Pas de fenetre a l'ecran ici : visible = chaque composant jusqu'a l'editeur l'est.
                bool vu = x.getWidth() >= 72 && x.getHeight() >= 20;
                for (juce::Component* c = &x; c != nullptr && c != ed.get(); c = c->getParentComponent())
                    vu = vu && c->isVisible();
                visibles = visibles && vu;
                detail << x.getWidth() << "x" << x.getHeight() << " ";
                dedans = dedans && x.getParentComponent() == &editeur->bandeauDeLaVoix() && x.getParentComponent()->getLocalBounds().contains (x.getBounds());
                if (auto* cr = dynamic_cast<Crans*> (&x))
                {
                    bulles = bulles && cr->getTooltip().length() > 40 && cr->curseur.getTooltip() == cr->getTooltip();
                    if (k >= 3)
                        defauts = defauts && cr->options.size() == (k == 6 ? 3 : 2) && cr->curseur.isDoubleClickReturnEnabled() && cr->defaut() == 0;
                }
                else
                    bulles = false;
                for (int j = k + 1; j <= 6; ++j)
                    separes = separes && ! ed->getLocalArea (&x, x.getLocalBounds()).intersects (ed->getLocalArea (&editeur->reglageFx (j), editeur->reglageFx (j).getLocalBounds()));
            }
            const bool valeurs = dynamic_cast<Crans&> (editeur->reglageFx (3)).choisie() == 1 && dynamic_cast<Crans&> (editeur->reglageFx (4)).choisie() == 1
                                 && dynamic_cast<Crans&> (editeur->reglageFx (5)).choisie() == 0 && dynamic_cast<Crans&> (editeur->reglageFx (6)).choisie() == 0;
            const bool frappes = editeur->cycleInterne().fxDessinees > 0 && editeur->cycleInterne().chevauchementsFx == 0;
            if (capture.isNotEmpty())
                for (const float k : { 0.75f, 1.0f, 1.5f })
                {
                    editeur->choisirEchelle (k);
                    editeur->adapter();
                    const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                    auto f = juce::File (capture).getChildFile ("compost-db-chef-" + juce::String (juce::roundToInt (k * 100)) + ".png");
                    f.deleteFile();
                    juce::FileOutputStream out (f);
                    juce::PNGImageFormat().writeImageToStream (img, out);
                }
            editeur->choisirEchelle (1.0f);
            ok = visibles && bulles && defauts && dedans && separes && valeurs && frappes;
            detail << (int) visibles << (int) bulles << (int) defauts << (int) dedans << (int) separes << (int) valeurs << (int) frappes
                   << " " << editeur->cycleInterne().fxDessinees << " frappes, " << editeur->cycleInterne().chevauchementsFx << " chevauchements";
            p.editorBeingDeleted (ed.get());
        }
        verifier (ok, "etape DB : les quatre options de la voix FX a l'ecran (visibles, info-bulle, double-clic = Coupe, sans recouvrement)", detail);
        ed.reset();
        // Pupitre FX : le meme panneau, les valeurs du chef.
        Banc pupitre;
        pupitre.regler ("mode", 1.0f);
        pupitre.plugin->choisirRole (partieFx);
        pupitre.plugin->synchroniserPartie();
        b.secondes (0.5);
        pupitre.secondes (0.5);
        p.synchroniserRoles();
        pupitre.plugin->synchroniserRoles();
        pupitre.plugin->rafraichirTableAffichee();
        const bool suivi = pupitre.plugin->apvts.getRawParameterValue ("fx_echo")->load() > 0.5f
                           && pupitre.plugin->apvts.getRawParameterValue ("fx_coupure")->load() > 0.5f
                           && pupitre.plugin->apvts.getRawParameterValue ("fx_descente")->load() < 0.5f;
        verifier (suivi, "etape DB : un pupitre FX suit les options du chef");
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (pupitre.plugin->createEditorAndMakeActive());
        if (auto* e2 = dynamic_cast<PluginEditor*> (ed2.get()); e2 != nullptr && capture.isNotEmpty())
        {
            e2->choisirVoix (partieFx);
            e2->adapter();
            e2->resized();
            for (const float k : { 0.75f, 1.0f, 1.5f })
            {
                e2->choisirEchelle (k);
                e2->adapter();
                const auto img = ed2->createComponentSnapshot (ed2->getLocalBounds(), true, 1.0f);
                auto f = juce::File (capture).getChildFile ("compost-db-pupitre-" + juce::String (juce::roundToInt (k * 100)) + ".png");
                f.deleteFile();
                juce::FileOutputStream out (f);
                juce::PNGImageFormat().writeImageToStream (img, out);
            }
        }
        if (ed2 != nullptr)
            pupitre.plugin->editorBeingDeleted (ed2.get());
    }
}

// Retour de Fx (30/12) : "la macro duree des accords ne semble pas fonctionner". Un preset principal (ou une grille ecrite)
// donnait a chaque case sa propre duree des que le reglage Duree disait autre chose que la grille : le reglage, et la macro
// qui le pilote, n'avaient plus prise. La grille pose maintenant sa duree la plus courante dans le reglage.
void macroDuree()
{
    using namespace compost_plugin;
    const auto lire = [] (PluginProcessor& p, const char* id) { return juce::roundToInt (p.apvts.getRawParameterValue (id)->load()); };
    const auto composer = [] (PluginProcessor& p)
    {
        p.chef().attendre (20000);
        p.rafraichirTableAffichee();
        return p.grilleTexte().removeCharacters (" ");
    };
    const auto tourner = [] (PluginProcessor& p, float v) // le potard de la 6e macro de la page Jeu : Duree
    {
        auto* x = p.apvts.getParameter ("macro_6");
        x->beginChangeGesture();
        x->setValueNotifyingHost (v);
        x->endChangeGesture();
        p.lesMacros().suivre();
    };

    const auto& b = PluginProcessor::banquePrincipale();
    int vivants = 0, muets = 0;
    juce::String fautes, hauteurs;
    Banc banc;
    auto& p = *banc.plugin;
    juce::Thread::sleep (static_cast<int> (Macros::tenueHote) + 100); // le banc regle la duree comme un hote : la macro attend
    p.lesMacros().choisirPage (0);
    const bool bonne = p.lesMacros().macro (5).cibles.size() == 1 && p.lesMacros().macro (5).cibles[0].id == "duree_accord";
    for (int k = 0; k < static_cast<int> (b.size()); ++k)
    {
        const auto& x = b[static_cast<size_t> (k)];
        juce::String e;
        p.poserPrincipal (k, e);
        const auto posee = composer (p);
        // Fx, 02/01/2027 : meme hauteur dans tous les presets. La basse commence entre 38 et 49 ; dans les jeux sur une seule note,
        // une fondamentale garde son octave d'un bout a l'autre de la boucle.
        {
            const auto& t = p.tableAffichee();
            const auto jeu = p.apvts.getParameter ("basse_jeu")->getCurrentValueAsText();
            std::array<int, 12> vue {};
            bool ok = t.nbBasse > 0 && t.basse[0].hauteur >= 38 && t.basse[0].hauteur <= 49;
            if (juce::StringArray { "Tenue", "Croches", "Contretemps", "Deux doubles", "Psytrance", "Roulante", "Galop" }.contains (jeu))
                for (int i = 0; i < t.nbBasse; ++i)
                {
                    auto& v = vue[static_cast<size_t> (t.basse[i].hauteur % 12)];
                    ok = ok && (v == 0 || v == t.basse[i].hauteur);
                    v = t.basse[i].hauteur;
                }
            if (! ok)
                hauteurs << x.id << " ";
        }
        const int duree = lire (p, "duree_accord");
        juce::StringArray vues;
        for (int d = 0; d < 4; ++d)
        {
            tourner (p, static_cast<float> (d) / 3.0f);
            const auto g = composer (p);
            vues.addIfNotAlreadyThere (g);
            // La table jouee aussi (la grille texte lit les durees dans les reglages) : la longueur du cycle, en noires.
            const auto& t = p.tableAffichee();
            const auto pc = p.parCasesCourantes();
            int demis = 0;
            for (int i = 0; i < lire (p, "accords"); ++i)
                demis += pc.duree[static_cast<size_t> (i)] != 0 ? demiMesuresDe (pc.duree[static_cast<size_t> (i)]) : (1 << d);
            const double noires = t.cases * noiresParCase (t, 4.0), cycle = 2.0 * demis;
            if (std::abs (noires - cycle) > 1.0e-6 && std::abs (noires - 2.0 * cycle) > 1.0e-6) // cycle impair : joue deux fois
                fautes << x.id << " (cran " << d << " : table de " << noires << " noires, " << cycle << " attendues) ";
            if (d == duree && g != posee)
                fautes << x.id << " (revenir a la duree du preset ne rend pas sa grille) ";
        }
        if (vues.size() == 4)
            ++vivants;
        else
        {
            muets += vues.size() == 1 ? 1 : 0;
            fautes << x.id << " (" << vues.size() << " grilles sur 4) ";
        }
    }
    std::printf ("  MESURE macro duree : %d presets sur %d suivent les 4 durees, %d ne bougent pas du tout\n", vivants,
                 static_cast<int> (b.size()), muets);
    verifier (hauteurs.isEmpty(), "basse : meme hauteur dans tous les presets, une fondamentale garde son octave", hauteurs);
    verifier (bonne && fautes.isEmpty(), "macro Duree : sur chaque preset principal, chaque cran change la longueur des accords", fautes);

    // Une grille ecrite a la main : la duree la plus courante va au reglage, une case differente garde la sienne.
    {
        Banc neuf;
        auto& q = *neuf.plugin;
        juce::String e;
        int position = 0;
        neuf.regler ("duree_accord", 3.0f);
        bool ok = q.appliquerGrille ("i | VI | III | VII", e, position) && lire (q, "duree_accord") == 1;
        for (const auto d : q.parCasesCourantes().duree)
            ok = ok && d == dureeCommeProgression;
        ok = ok && composer (q) == "i|VI|III|VII";
        ok = ok && q.appliquerGrille ("i VI | III VII | iv . | V", e, position) && lire (q, "duree_accord") == 0
             && q.parCasesCourantes().duree[0] == dureeCommeProgression && q.parCasesCourantes().duree[4] == 2
             && q.parCasesCourantes().duree[5] == 2 && composer (q) == "iVI|IIIVII|iv|V";
        // A egalite, la duree du reglage reste : rien ne bouge sans raison.
        neuf.regler ("duree_accord", 1.0f);
        ok = ok && q.appliquerGrille ("i | VI | III | . | VII | .", e, position) && lire (q, "duree_accord") == 1;
        neuf.regler ("duree_accord", 2.0f);
        ok = ok && q.appliquerGrille ("i | VI | III | . | VII | .", e, position) && lire (q, "duree_accord") == 2;
        // Une grille refusee ne touche pas au reglage.
        ok = ok && ! q.appliquerGrille ("i | VI | Vx", e, position) && lire (q, "duree_accord") == 2;
        verifier (ok, "grille ecrite : sa duree la plus courante va au reglage Duree, les autres restent sur leur case", composer (q));
    }
}

// Demandes de Fx du 30/12 : un preset principal demarre sur le climax de sa forme, qui tourne en boucle (Enchainer
// eteint) ; les presets electro tournent sur un seul accord.
void climaxEtElectro()
{
    const auto lire = [] (PluginProcessor& q, const char* id) { return q.apvts.getRawParameterValue (id)->load(); };
    const auto& b = PluginProcessor::banquePrincipale();
    const auto attendue = [] (const juce::String& forme) -> juce::String
    {
        if (forme == "forme-electro") return "drop";
        if (forme.startsWith ("forme-couplet-refrain") || forme == "forme-pre-refrain" || forme == "forme-aaba-composee") return "refrain";
        if (forme == "forme-theme-solos") return "solo";
        if (forme == "forme-strophique") return "couplet";
        if (forme == "forme-blues") return "grille";
        if (forme == "forme-aaba" || forme == "forme-rondo") return "a";
        return "boucle";
    };
    PluginProcessor p;
    juce::String fautes, plusieurs;
    for (int k = 0; k < static_cast<int> (b.size()); ++k)
    {
        const auto& x = b[static_cast<size_t> (k)];
        if (auto* q = p.apvts.getParameter ("enchainer"))
            q->setValueNotifyingHost (1.0f);
        juce::String e;
        const bool pose = p.poserPrincipal (k, e);
        const auto& plan = p.planDeForme();
        const int emp = p.emplacementCourant();
        const juce::String partie = juce::isPositiveAndBelow (emp, static_cast<int> (plan.parties.size())) ? plan.parties[static_cast<size_t> (emp)] : "?";
        if (! pose || partie != attendue (x.forme) || lire (p, "enchainer") > 0.5f)
            fautes << x.id << " (" << partie << ") ";
        const bool electro = x.esthetique == "Electro" || x.esthetique == "Techno" || x.esthetique == "Psytrance et Goa" || x.esthetique == "Chillout et Downtempo";
        auto accords = juce::StringArray::fromTokens (x.grille, "|", {});
        accords.trim();
        accords.removeDuplicates (false);
        if (electro && x.id != "banque-synthwave" && accords.size() != 1) // synthwave : une chanson (couplet, refrain)
            plusieurs << x.id << " ";
    }
    verifier (fautes.isEmpty(), "preset principal : demarre sur le climax, Enchainer eteint", fautes);
    verifier (plusieurs.isEmpty(), "presets electro : un seul accord en boucle", plusieurs);

    // Les autres parties se choisissent a la main et reprennent le preset ; le ton change au climax les suit.
    {
        juce::String e;
        p.poserPrincipal (PluginProcessor::indicePrincipal ("banque-house"), e);
        const float motif = lire (p, "motif");
        if (auto* q = p.apvts.getParameter ("tonique"))
            q->setValueNotifyingHost (q->convertTo0to1 (3.0f));
        p.synchroniserEmplacement();
        p.choisirPartie (0);
        verifier (p.emplacementCourant() == 0 && std::abs (lire (p, "motif") - motif) < 0.01f && std::abs (lire (p, "tonique") - 3.0f) < 0.01f,
                  "climax : l'intro choisie a la main reprend les reglages et le ton du climax");
    }

    // Boucle de l'hote sur le drop (retour pile au debut, puis un peu apres), et reglage tourne en Instantane pendant que
    // l'impact sonnerait : l'entree ne rejoue pas.
    {
        Banc c;
        c.quatreVoix = false;
        c.regler ("sortie", 1.0f);
        c.regler ("redemarrage", static_cast<float> (PluginProcessor::redemarrageInstantane));
        juce::String e;
        c.plugin->poserPrincipal (PluginProcessor::indicePrincipal ("banque-house"), e);
        c.regler ("fx_descente", 1.0f);
        c.plugin->synchroniserForme();
        c.plugin->rafraichirTableAffichee();
        const auto entrees = [&c]
        {
            int nb = 0;
            for (const auto& v : c.evenements)
                nb += v.on && v.canal == PluginProcessor::roleFx + 1
                              && (v.hauteur == compost::noteImpact || v.hauteur == compost::noteBruitDescendant || v.hauteur == compost::noteDescente) ? 1 : 0;
            return nb;
        };
        const double mesure = 4.0 * 60.0 / c.tete.bpm;
        c.departAvecTable();
        c.secondes (8.0 * mesure);
        const int premier = entrees();
        c.position = 0; // la boucle revient a 0
        c.secondes (8.0 * mesure);
        c.position = static_cast<juce::int64> (0.01 * mesure * c.frequence);
        c.secondes (8.0 * mesure);
        const int boucles = entrees();
        c.secondes (0.5 * mesure); // dans la premiere mesure du tour suivant
        const auto avant = c.evenements.size();
        c.regler ("tonique", 5.0f);
        c.plugin->synchroniserEmplacement();
        c.plugin->chef().attendre (20000);
        c.secondes (mesure);
        const int apres = entrees();
        verifier (premier == 3 && boucles == 3 && apres == 3 && c.evenements.size() > avant, "climax : ni la boucle de l'hote ni un reglage tourne ne rejouent l'entree du drop",
                  juce::String (premier) + " " + juce::String (boucles) + " " + juce::String (apres));
    }

    // Une forme choisie dans son menu commence toujours par sa premiere partie.
    p.choisirForme (8);
    verifier (p.emplacementCourant() == 0, "forme choisie au menu : premiere partie");

    // En lecture, le climax reste la partie jouee au-dela de son cycle.
    {
        Banc c;
        c.regler ("enchainer", 1.0f); // le preset l'eteint
        juce::String e;
        c.plugin->poserPrincipal (PluginProcessor::indicePrincipal ("banque-psytrance"), e);
        c.plugin->chef().attendre (20000);
        const int depart = c.plugin->emplacementCourant();
        c.departAvecTable();
        bool reste = true;
        for (int k = 0; k < 24; ++k)
        {
            c.secondes (1.0);
            c.plugin->synchroniserForme();
            reste = reste && c.plugin->emplacementCourant() == depart;
        }
        verifier (reste && depart > 0, "climax : la meme partie tourne en boucle en lecture", juce::String (depart));
    }

    // L'entree du drop (impact, crash, descente) ne joue qu'une fois tant qu'il tourne ; un autre depart, ou un retour au
    // drop apres une autre partie, la rejoue.
    {
        Banc c;
        c.quatreVoix = false;
        c.regler ("sortie", 1.0f); // tous les roles
        juce::String e;
        c.plugin->poserPrincipal (PluginProcessor::indicePrincipal ("banque-house"), e);
        c.regler ("fx_descente", 1.0f);
        c.plugin->synchroniserForme(); // les voisines du drop
        c.plugin->rafraichirTableAffichee();
        const int drop = c.plugin->emplacementCourant();
        const auto compter = [&c] (int hauteur)
        {
            int nb = 0;
            for (const auto& v : c.evenements)
                nb += v.canal == PluginProcessor::roleFx + 1 && v.hauteur == hauteur && v.on ? 1 : 0;
            return nb;
        };
        const double cycle = 8.0 * 4.0 * 60.0 / c.tete.bpm; // 8 cases d'une mesure
        const auto jouer = [&c] (double s)
        {
            for (int k = 0; k < static_cast<int> (s / 0.25); ++k)
            {
                c.secondes (0.25);
                c.plugin->synchroniserForme();
            }
        };
        c.departAvecTable();
        jouer (3.5 * cycle);
        const int impacts = compter (compost::noteImpact), crashs = compter (compost::noteBruitDescendant), descentes = compter (compost::noteDescente);
        int kicks = 0;
        for (const auto& v : c.evenements)
            kicks += v.canal == 10 && v.on ? 1 : 0;
        // Un reglage tourne (nouvelle table, meme partie) ne la rejoue pas.
        c.regler ("fx_jeu", 1.0f);
        c.plugin->synchroniserEmplacement();
        c.plugin->chef().attendre (20000);
        jouer (1.5 * cycle);
        const int apresReglage = compter (compost::noteImpact);
        // Le break, puis le retour au drop.
        c.plugin->choisirPartie (3);
        c.plugin->synchroniserForme();
        c.plugin->chef().attendre (20000);
        jouer (1.5 * cycle);
        const int auBreak = compter (compost::noteImpact);
        c.plugin->choisirPartie (2);
        c.plugin->synchroniserForme();
        c.plugin->chef().attendre (20000);
        jouer (2.5 * cycle);
        const int retour = compter (compost::noteImpact);
        // Un nouveau depart.
        c.departAvecTable();
        jouer (2.5 * cycle);
        const int depart = compter (compost::noteImpact);
        verifier (drop == 2 && impacts == 1 && crashs == 1 && descentes == 1 && kicks > 60 && apresReglage == 1 && auBreak == 1 && retour == 2 && depart == 1,
                  "climax : l'entree du drop ne joue qu'une fois tant qu'il tourne",
                  juce::String (drop) + " " + juce::String (impacts) + " " + juce::String (crashs) + " " + juce::String (descentes) + " " + juce::String (kicks) + " "
                      + juce::String (apresReglage) + " " + juce::String (auBreak) + " " + juce::String (retour) + " " + juce::String (depart));
    }
}

void muetsHuitPistes()
{
    using namespace compost_plugin;
    // Depart direct (un preset pose juste avant Play, un export) : la lecture part sans table, puis joue des qu'elle arrive,
    // sans attendre la mesure suivante (le banc est en redemarrage Mesure).
    {
        Banc d;
        d.departDirect = true;
        d.bloc();
        const bool sansTable = d.plugin->vuNumeroTable.load() == 0 && d.evenements.empty();
        d.plugin->chef().attendre (20000);
        d.recevoirLaTable();
        const double temps = static_cast<double> (d.position) / d.frequence * d.tete.bpm / 60.0;
        verifier (sansTable && d.plugin->vuNumeroTable.load() > 0 && ! d.evenements.empty() && temps < 3.9,
                  "depart direct : parti sans table, joue des que la table arrive", juce::String (temps, 2) + " noires");
    }

    // Un Set a huit pistes, une par role : le chef (batterie) change de preset en lecture ; les pupitres des voix coupees se taisent.
    for (int ordre = 0; ordre < 3; ++ordre)
    {
        const auto n0 = partage().diffusion.derniere (partage().meneur.load()).numero;
        std::vector<std::unique_ptr<Banc>> pistes;
        for (int r = 0; r < nbRoles; ++r)
            pistes.push_back (std::make_unique<Banc>());
        const auto roler = [] (Banc& b, int r)
        {
            if (r < partieBatterie)
                b.regler ("partie", static_cast<float> (r));
            else
                b.regler (r == partieBatterie ? "batterie" : r == partieNappe ? "nappe" : r == partieContrechant ? "contrechant" : "fx", 1.0f);
        };
        auto& ch = *pistes[partieBatterie];
        for (int r = 0; r < nbRoles; ++r)
            if (r != partieBatterie)
            {
                pistes[(size_t) r]->regler ("mode", 1.0f);
                if (ordre != 1) roler (*pistes[(size_t) r], r);
            }
        roler (ch, partieBatterie);
        for (auto& b : pistes) b->regler ("redemarrage", 0.0f);
        const auto synchro = [&]
        {
            ch.plugin->synchroniserEmplacement();
            ch.plugin->synchroniserForme();
            for (int i = 0; i < 2; ++i)
                for (auto& b : pistes) { b->plugin->synchroniserPartie(); b->plugin->synchroniserRoles(); }
        };
        const auto jouer = [&] (double s)
        {
            const int n = (int) (s * 48000 / 512);
            for (int i = 0; i < n; ++i)
            {
                for (auto& b : pistes) b->bloc();
                if (i % 5 == 0) { synchro(); juce::Thread::sleep (1); }
            }
        };
        juce::String e;
        verifier (ch.plugin->poserPrincipal (PluginProcessor::indicePrincipal ("banque-ambient"), e), "huit pistes : preset de depart pose", e);
        ch.tete.lecture = false;
        ch.bloc(); // le chef se declare (a l'arret : rien ne sort)
        ch.tete.lecture = true;
        ch.plugin->chef().attendre (20000);
        verifier (attendreDiffusion (n0), "huit pistes : le chef diffuse sa table");
        synchro();
        jouer (ordre == 2 ? 0.01 : 6.0);
        if (ordre == 1)
            for (int r = 0; r < nbRoles; ++r) if (r != partieBatterie) roler (*pistes[(size_t) r], r);
        jouer (2.0);
        for (const char* id : { "banque-psytrance", "banque-acidcore" })
        {
            const int rang = PluginProcessor::indicePrincipal (id);
            const bool pose = ch.plugin->poserPrincipal (rang, e);
            if (ordre == 2)
                for (auto& b : pistes) b->tete.lecture = false; // le preset se pose a l'arret
            // Depuis la 0.10.0 aucun preset ne coupe de voix : c'est l'utilisateur qui en coupe, ici deux.
            const bool huit = PluginProcessor::banquePrincipale()[static_cast<size_t> (rang)].muets == 0;
            for (int r = 0; r < nbRoles; ++r)
                ch.regler (PluginProcessor::idsMuets[r], r == partieNappe || r == partieContrechant ? 1.0f : 0.0f);
            jouer (0.2);
            ch.plugin->chef().attendre (20000);
            jouer (3.0);
            for (auto& b : pistes) b->tete.lecture = false;
            jouer (0.5);
            for (auto& b : pistes) { b->tete.lecture = true; b->position = 0; }
            jouer (0.1);
            std::vector<size_t> avant;
            for (auto& b : pistes)
                avant.push_back (b->evenements.size());
            jouer (10.0);
            juce::String fautes;
            int muets = 0;
            for (int r = 0; r < nbRoles; ++r)
                muets |= ch.plugin->muet (r) ? 1 << r : 0;
            if (! pose || ! huit || muets != ((1 << partieNappe) | (1 << partieContrechant)))
                fautes << "preset mal pose, ";
            for (int r = 0; r < nbRoles; ++r)
            {
                const auto& b = *pistes[static_cast<size_t> (r)];
                const bool joue = b.evenements.size() > avant[static_cast<size_t> (r)], coupe = ch.plugin->muet (r);
                // Les FX : l'entree du drop est passee, rien de plus a attendre ici.
                if (b.plugin->muet (r) != coupe || (coupe && (joue || b.tenues() != 0)) || (! coupe && ! joue && r != partieFx))
                    fautes << b.plugin->roleDeLaPiste() << (coupe ? " sonne, " : " se tait, ");
            }
            verifier (fautes.isEmpty(), "huit pistes : une voix coupee se tait, les autres jouent", juce::String (id) + " " + fautes);
        }
    }
}

void fxEnBoucleEtRole()
{
    using namespace compost_plugin;
    // 0.10.0 : les huit voix jouent dans chaque preset, et chacun a un FX qui revient en boucle.
    {
        juce::String fautes;
        for (const auto& x : PluginProcessor::banquePrincipale())
            if (x.muets != 0)
                fautes << x.id << " ";
        Banc b;
        auto& p = *b.plugin;
        juce::String e;
        const auto rangPlein = PluginProcessor::indicePrincipal ("banque-psytrance"), rangFolk = PluginProcessor::indicePrincipal ("banque-folk");
        const bool psy = p.poserPrincipal (rangPlein, e) && p.reglagesParametres().fxBalayage == 2 && p.reglagesParametres().fxEnBoucle;
        const bool folk = p.poserPrincipal (rangFolk, e) && p.reglagesParametres().fxBalayage == 2;
        verifier (fautes.isEmpty() && psy && folk, "0.10.0 : aucun preset ne coupe de voix, FX en boucle", fautes + e);
    }
    // La table : un drop en boucle de 4 mesures, une relance toutes les 8 (un tour sur deux), sans impact de plus.
    {
        const auto& base = compost_plugin::baseEmbarquee();
        const auto rang = [] (const char* id)
        {
            const auto& c = compost::partiesConnues();
            for (size_t k = 0; k < c.size(); ++k)
                if (c[k].first == id)
                    return static_cast<int> (k);
            return -1;
        };
        Reglages r;
        r.accords = 4;
        r.partie = rang ("drop");
        r.partiePrecedente = rang ("montee");
        r.partieSuivante = rang ("break");
        r.fxBalayage = 1;
        std::string e;
        const auto table = [&] (bool boucle, int periode, int jeu, int mesuresParAccord)
        {
            auto x = r;
            x.fxEnBoucle = boucle;
            x.fxBalayage = periode;
            x.fxJeu = jeu;
            x.mesuresParAccord = mesuresParAccord;
            auto t = std::make_unique<Table>();
            composerTable (base, x, *t, e);
            return t;
        };
        const auto compte = [] (const Table& t, int h) { int n = 0; for (int i = 0; i < t.nbFx; ++i) n += t.fx[i].hauteur == h ? 1 : 0; return n; };
        const auto enchaine = table (false, 1, 2, 1), plein = table (true, 1, 2, 1), souple = table (true, 2, 1, 1), longue = table (true, 1, 1, 4);
        verifier (enchaine->relanceFxTours == 0 && compte (*enchaine, compost::noteBruitMontant) == 0
                      && plein->relanceFxTours == 2 && compte (*plein, compost::noteBruitMontant) == 1 && compte (*plein, compost::noteImpact) == 1
                      && plein->nbRampesRelance == 1 && plein->nbRampesFx == enchaine->nbRampesFx
                      && souple->relanceFxTours == 4 && compte (*souple, compost::noteBalayage) == 1 && souple->nbRampesRelance == 2
                      && longue->relanceFxTours == 0 && compte (*longue, compost::noteBalayage) == 2,
                  "0.10.0 : relance des FX dans la table (montee en Plein, balayage sinon, rien si la partie s'enchaine ou en a deja)",
                  juce::String (plein->relanceFxTours) + " " + juce::String (souple->relanceFxTours) + " " + juce::String (longue->relanceFxTours) + " " + juce::String (e));
        verifier (notesDeLigne (*plein, partieFx, 4.0, 1).size() + 1 == notesDeLigne (*plein, partieFx, 4.0, 2).size() - notesDeLigne (*plein, partieFx, 4.0, 1).size(),
                  "0.10.0 : la relance ne va pas dans un clip d'un tour");
    }
    // La lecture, en noires : cycle de 4 mesures ; toutes les 8 mesures, la relance dure 2 mesures : de 24 a 32 et de 56 a 64.
    {
        int electro = -1;
        for (int k = 0; k <= PluginProcessor::formeMax && electro < 0; ++k)
            if (const auto* f = compost::formeDeNumero (compost_plugin::baseEmbarquee(), k); f != nullptr && f->id == "forme-electro")
                electro = k;
        const auto jouer = [&] (int tailleBloc, bool enchainer)
        {
            auto b = std::make_unique<Banc> (tailleBloc);
            b->quatreVoix = false;
            b->regler ("accords", 4.0f);
            b->plugin->choisirForme (electro);
            b->plugin->choisirPartie (2); // le Drop
            b->plugin->synchroniserForme();
            b->regler ("fx_jeu", 2.0f);
            b->regler ("fx_balayage", 1.0f);
            b->regler ("enchainer", enchainer ? 1.0f : 0.0f);
            b->plugin->choisirRole (partieFx);
            b->plugin->synchroniserPartie();
            b->departAvecTable();
            b->secondes (66.0 * 60.0 / b->tete.bpm);
            return b;
        };
        const auto dates = [] (const Banc& b, int h)
        {
            std::vector<double> d;
            for (const auto& e : b.evenements)
                if (e.on && e.canal == canalFx && e.hauteur == h)
                    d.push_back (static_cast<double> (e.echantillon) / b.frequence * b.tete.bpm / 60.0);
            return d;
        };
        const long allocs = sonde::compte.load();
        const auto a = jouer (512, false);
        const long nAlloc = sonde::compte.load() - allocs;
        const auto c = jouer (97, false), en = jouer (512, true);
        const auto montees = dates (*a, compost::noteBruitMontant), autres = dates (*c, compost::noteBruitMontant);
        const auto presque = [] (double x, double y) { return std::abs (x - y) < 0.05; };
        double hors = 0, dedans = 0;
        for (const auto& x : a->controles)
            if (x.canal == canalFx)
            {
                const double s = static_cast<double> (x.echantillon) / a->frequence * a->tete.bpm / 60.0;
                double& cible = (s > 23.9 && s < 32.1) || (s > 55.9 && s < 64.1) ? dedans : hors;
                cible = std::max (cible, static_cast<double> (x.valeur));
            }
        juce::String detail;
        for (const double d : montees)
            detail << juce::String (d, 2) << " ";
        verifier (montees.size() == 2 && presque (montees[0], 24.0) && presque (montees[1], 56.0) && dates (*a, compost::noteImpact).size() == 1
                      && autres.size() == 2 && presque (autres[0], 24.0) && presque (autres[1], 56.0) && dates (*en, compost::noteBruitMontant).empty()
                      && dedans > 60 && dedans < 90 && hors < 1,
                  "0.10.0 : drop en boucle, une montee discrete toutes les 8 mesures, un seul impact, la courbe suit",
                  detail + "impacts " + juce::String (static_cast<int> (dates (*a, compost::noteImpact).size())) + " CC " + juce::String (dedans) + " / " + juce::String (hors));
       #if COMPOST_SONDE
        verifier (nAlloc == 0, "0.10.0 : relance des FX sans allocation", juce::String (nAlloc));
       #endif
        juce::ignoreUnused (nAlloc);
    }
    // Etat relu alors que le device a deja envoye le meme "partie" : la piste joue la Melodie, pas l'ancien "role" (Basse).
    {
        Banc de, vers;
        for (auto* b : { &de, &vers })
        {
            b->quatreVoix = false;
            b->regler ("sortie", 0.0f);
        }
        de.regler ("role", 0.0f);
        de.regler ("partie", 3.0f);
        const bool ancien = juce::roundToInt (de.plugin->apvts.getRawParameterValue ("role")->load()) == 0;
        juce::MemoryBlock bloc;
        de.plugin->getStateInformation (bloc);
        vers.tete.lecture = false;
        vers.regler ("partie", 3.0f);
        vers.bloc();
        vers.plugin->setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
        vers.bloc();
        vers.tete.lecture = true;
        vers.departAvecTable();
        vers.secondes (6.0);
        int melodie = 0, basse = 0;
        for (const auto& x : vers.evenements)
            (x.canal == 4 ? melodie : basse) += x.on ? 1 : 0;
        verifier (ancien && melodie > 0 && basse == 0, "0.10.0 : etat relu apres le menu du device, une piste Melodie joue la Melodie",
                  juce::String ((int) ancien) + " " + juce::String (melodie) + " " + juce::String (basse));
    }
    // Une boucle de l'hote de 2 tours (8 mesures), relance toutes les 16 : elle joue au quatrieme tour entendu, puis au huitieme.
    {
        Banc b;
        b.quatreVoix = false;
        b.regler ("accords", 4.0f);
        juce::String e;
        b.plugin->poserPrincipal (PluginProcessor::indicePrincipal ("banque-acidcore"), e);
        b.plugin->synchroniserForme();
        b.regler ("fx_balayage", 2.0f);
        b.plugin->choisirRole (partieFx);
        b.plugin->synchroniserPartie();
        b.departAvecTable();
        const double noire = 60.0 / b.tete.bpm;
        for (int k = 0; k < 4; ++k)
        {
            if (k > 0)
                b.position = 0;
            b.secondes (32.0 * noire);
        }
        int n = 0;
        for (const auto& x : b.evenements)
            n += x.on && x.canal == canalFx && x.hauteur == compost::noteBalayage ? 1 : 0;
        verifier (n == 2, "0.10.0 : dans une boucle de l'hote plus courte que la periode, le balayage revient quand meme", juce::String (n));
    }
    // Le role a l'ouverture d'un Set : le device Max renvoie son menu apres l'etat. Un etat mal range se repare ; un role
    // choisi dans la fenetre reste ; le geste suivant gagne.
    {
        const auto relire = [] (PluginProcessor& de, PluginProcessor& vers)
        {
            juce::MemoryBlock bloc;
            de.getStateInformation (bloc);
            vers.setStateInformation (bloc.getData(), static_cast<int> (bloc.getSize()));
            vers.synchroniserPartie();
        };
        const auto regler = [] (PluginProcessor& p, const char* id, float v)
        {
            auto* param = p.apvts.getParameter (id);
            param->setValueNotifyingHost (param->convertTo0to1 (v));
        };
        PluginProcessor mal, ouvert, encore;
        regler (mal, "partie", 0.0f);
        mal.synchroniserPartie();
        relire (mal, ouvert);
        const bool basse = ouvert.roleDeLaPiste() == partieBasse;
        for (const char* id : { "fx", "contrechant", "batterie" })
            regler (ouvert, id, 0.0f);
        regler (ouvert, "nappe", 1.0f); // le menu dit Nappe
        ouvert.synchroniserPartie();
        relire (ouvert, encore);
        const bool repare = ouvert.roleDeLaPiste() == partieNappe && encore.roleDeLaPiste() == partieNappe;

        PluginProcessor fenetre, rouvert;
        fenetre.synchroniserPartie();
        fenetre.choisirRole (partieContrechant);
        fenetre.synchroniserPartie();
        relire (fenetre, rouvert);
        regler (rouvert, "contrechant", 0.0f); // le menu dit Melodie, en deux messages separes par une synchronisation
        rouvert.synchroniserPartie();
        regler (rouvert, "partie", 3.0f);
        rouvert.synchroniserPartie();
        rouvert.synchroniserPartie();
        const bool garde = rouvert.roleDeLaPiste() == partieContrechant;
        juce::Thread::sleep (1600);
        regler (rouvert, "contrechant", 0.0f); // plus tard, un vrai choix dans le menu
        regler (rouvert, "partie", 2.0f);
        rouvert.synchroniserPartie();
        const bool ensuite = rouvert.roleDeLaPiste() == partieArpege;
        const auto patch = juce::File (COMPOST_TESTS).getSiblingFile ("m4l").getChildFile ("Compost.maxpat").loadFileAsString();
        verifier (basse && repare && garde && ensuite && patch.contains ("delay 1000") && patch.contains ("set -1"),
                  "0.10.0 : a l'ouverture, le menu Role du device repare un etat sans son role ; un role choisi dans la fenetre reste",
                  juce::String ((int) basse) + juce::String ((int) repare) + juce::String ((int) garde) + juce::String ((int) ensuite));
    }
}

// Etape EA : la page symetrique et ses spores. Une spore de gauche choisit sa voix ou la remet ; celle de droite porte le Clip.
void etapeEA()
{
    std::printf ("etape EA : la page symetrique, les spores\n");
    Banc b;
    auto& p = *b.plugin;
    p.chef().attendre (20000);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
    if (editeur == nullptr)
    {
        verifier (false, "etape EA : editeur");
        return;
    }
    editeur->choisirEchelle (1.0f);
    editeur->adapter();
    const auto symetrique = [] (juce::Rectangle<int> r) { return std::abs (r.getX() + r.getRight() - PluginEditor::largeurBase) <= 1; };
    verifier (symetrique (editeur->cycleInterne().getBounds()) && symetrique (editeur->bandeMacros().getBounds()) && symetrique (editeur->bandeauDeLaVoix().getBounds())
                  && symetrique (editeur->selecteurOuvert().getBounds()) && editeur->selecteurOuvert().getBottom() <= PluginEditor::hauteurBase - 26,
              "etape EA : partition, macros, reglages et palette centres dans la page");

    auto& gauche = editeur->colonneDeSpores (false);
    auto& droite = editeur->colonneDeSpores (true);
    const auto cliquer = [&gauche] (int rangee)
    {
        const auto point = (Spores::zone (rangee, false, PluginEditor::largeurBase).getCentre() - gauche.getPosition()).toFloat();
        const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), point, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &gauche, &gauche,
                                  juce::Time::getCurrentTime(), point, juce::Time::getCurrentTime(), 1, false);
        gauche.mouseUp (e);
        return gauche.hitTest (juce::roundToInt (point.x), juce::roundToInt (point.y));
    };
    bool choisit = true, clips = true;
    for (int i = 0; i < Spores::nb; ++i)
    {
        const int role = Cycle::ordre[i];
        choisit = choisit && cliquer (i) && p.roleAfficheVu() == role && gauche.lumiere (i) > 0.7f;
        const auto zone = Spores::zone (i, true, PluginEditor::largeurBase);
        clips = clips && editeur->clipDuRole (role).isVisible() && editeur->clipDuRole (role).getBounds() == zone && ! zone.intersects (editeur->cycleInterne().getBounds())
                && zone.getX() + zone.getRight() == 2 * PluginEditor::largeurBase - Spores::zone (i, false, PluginEditor::largeurBase).getX() - Spores::zone (i, false, PluginEditor::largeurBase).getRight();
    }
    // Etape EC (retour de Fx) : un morceau redessine ne fait pas passer le reste de la colonne pour a jour.
    {
        juce::Image im (juce::Image::ARGB, gauche.getWidth(), gauche.getHeight(), true);
        const auto muet = [&] (float v) { p.apvts.getParameter (PluginProcessor::idsMuets[compost_plugin::partieBasse])->setValueNotifyingHost (v); };
        gauche.relever();
        bool suitMuet = ! gauche.relever();
        for (const float v : { 1.0f, 0.0f })
        {
            muet (v);
            juce::Graphics g (im);
            g.reduceClipRegion (0, 0, 10, 10);
            gauche.paint (g);
            suitMuet = suitMuet && gauche.relever() && ! gauche.relever();
        }
        verifier (suitMuet, "etape EC : muet, la spore suit meme apres un dessin partiel");
    }
    verifier (choisit, "etape EA : un clic sur une spore de gauche choisit sa voix, qui s'eclaire");
    verifier (clips && ! droite.hitTest (100, 260), "etape EA : le Clip de chaque voix sur sa spore de droite, en miroir de la gauche");

    // Zoom : une case qui defile sous le preset et le motif des voix n'est ni dessinee ni visee la.
    auto& cycle = editeur->cycleInterne();
    p.zoomH = 3.0f;
    const auto y = static_cast<float> (cycle.getHeight() / 2);
    const bool coupee = cycle.caseSous ({ static_cast<float> (cycle.xDroite() + 10), y }) == -1 && cycle.caseSous ({ static_cast<float> (cycle.xDroite() - 60), y }) >= 0;
    p.zoomH = 1.0f;
    verifier (coupee, "etape EA : zoom, rien ne se pose sur une case cachee sous le bloc de droite");

    // Une voix seule en grand : la spore d'une autre voix passe a celle-ci.
    cycle.montrerSeule (compost_plugin::partieBasse);
    cliquer (0);
    const bool suit = cycle.voixSeule() == Cycle::ordre[0] && p.roleAfficheVu() == Cycle::ordre[0];
    cycle.montrerSeule (Cycle::ordre[0]);
    verifier (suit && cycle.voixSeule() < 0, "etape EA : voix seule, une autre spore y passe");

    // Toutes les formes : le nom de chaque partie tient dans sa case.
    juce::String courte;
    for (int i = 0; i < editeur->menuForme().getNumItems(); ++i)
    {
        editeur->menuForme().setSelectedId (editeur->menuForme().getItemId (i), juce::sendNotificationSync);
        editeur->adapter();
        auto& parties = editeur->bandeParties();
        if (parties.getWidth() < parties.largeurVoulue() || parties.getX() < 100 || editeur->boutonEnchainer().getRight() > PluginEditor::largeurBase - 100)
            courte << editeur->menuForme().getItemText (i) << " " << parties.getWidth() << " / " << parties.largeurVoulue() << " ; ";
    }
    verifier (courte.isEmpty(), "etape EA : chaque forme, les noms des parties entiers", courte);

    editeur->cycleInterne().retirer (compost_plugin::partieArpege);
    int rangee = 0;
    while (Cycle::ordre[rangee] != compost_plugin::partieArpege)
        ++rangee;
    const bool eteinte = gauche.lumiere (rangee) < 0.2f && (p.porteesAffichees() & (1 << compost_plugin::partieArpege)) == 0;
    cliquer (rangee);
    verifier (eteinte && (p.porteesAffichees() & (1 << compost_plugin::partieArpege)) != 0, "etape EA : une voix retiree eteint sa spore, un clic dessus la remet");
    p.editorBeingDeleted (ed.get());
}

// Etape EB (demandes de Fx du 31/12/2026, 15 h 15) : la banque des presets autour du titre et son panneau symetrique, les
// reglages aux fleches du clavier, la vue Reglages (tous les reglages des huit voix, une ligne chacune).
void etapeEB()
{
    std::printf ("etape EB : presets autour du titre, clavier, vue Reglages\n");
    Banc b;
    auto& p = *b.plugin;
    p.chef().attendre (20000);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* editeur = dynamic_cast<PluginEditor*> (ed.get());
    if (editeur == nullptr)
    {
        verifier (false, "etape EB : editeur");
        return;
    }
    editeur->choisirEchelle (1.0f);
    editeur->adapter();
    const auto capture = juce::SystemStats::getEnvironmentVariable ("COMPOST_CAPTURE", {});
    const auto ecrire = [&] (const char* nom)
    {
        if (capture.isEmpty())
            return;
        juce::File f = juce::File (capture).getChildFile (nom);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.7f), out);
    };
    const auto& banque = PluginProcessor::banquePrincipale();
    const int n = static_cast<int> (banque.size());
    const auto pose = [&] { return PluginProcessor::indicePrincipal (p.principalCourant()); };

    // Precedent et suivant : ils bouclent ; sans preset, on entre dans la banque la ou est le curseur.
    editeur->presetVoisin (1);
    bool ok = pose() == 0;
    editeur->presetVoisin (-1);
    ok = ok && pose() == n - 1 && juce::roundToInt (editeur->curseurPresets().getValue()) == n;
    editeur->presetVoisin (1);
    editeur->presetVoisin (1);
    verifier (ok && pose() == 1 && editeur->boutonTitre().getButtonText() == banque[1].nom && editeur->textePresets().startsWith ("2 / "),
              "etape EB : preset precedent et suivant", juce::String (pose()));

    // Etape EC (retour de Fx sur la 0.12.0) : le titre et le rang suivent le curseur qu'on glisse ; le preset se pose a l'arret.
    auto& glisse = editeur->curseurPresets();
    glisse.onDragStart();
    glisse.setValue (6.0, juce::sendNotificationSync);
    ok = pose() == 1 && editeur->boutonTitre().getButtonText() == banque[5].nom && editeur->textePresets().startsWith ("6 / ");
    const double t1 = juce::Time::getMillisecondCounterHiRes();
    editeur->suivreCurseurPresets (t1);
    ok = ok && pose() == 1;
    editeur->suivreCurseurPresets (t1 + PluginEditor::attentePreset + 1.0);
    ok = ok && pose() == 5;
    glisse.setValue (9.0, juce::sendNotificationSync);
    ok = ok && pose() == 5;
    glisse.onDragEnd();
    verifier (ok && pose() == 8 && editeur->boutonTitre().getButtonText() == banque[8].nom, "etape EC : le curseur des presets suit le glisser", juce::String (pose()));

    // Le panneau : chaque preset une fois, les familles en miroir autour du centre, rien ne deborde.
    editeur->ouvrirBanquePresets (true);
    auto& panneau = editeur->panneauDesPresets();
    ok = panneau.isVisible() && panneau.getBounds().getCentreX() == PluginEditor::largeurBase / 2 && panneau.getBottom() <= PluginEditor::hauteurBase && panneau.getX() >= 0;
    juce::Rectangle<int> tout;
    for (int k = 0; k < static_cast<int> (panneau.liste().groupes.size()); ++k)
    {
        const auto z = panneau.zoneDuGroupe (k);
        tout = k == 0 ? z : tout.getUnion (z);
        bool miroir = false;
        for (int j = 0; j < static_cast<int> (panneau.liste().groupes.size()); ++j)
            miroir = miroir || (panneau.zoneDuGroupe (j).getX() == panneau.getWidth() - z.getRight() && panneau.zoneDuGroupe (j).getWidth() == z.getWidth());
        ok = ok && miroir;
    }
    for (int k = 0; k < n; ++k)
        ok = ok && tout.contains (panneau.zoneDe (1000 + k));
    verifier (ok, "etape EB : panneau des presets centre, familles en miroir, aucun preset oublie", panneau.getBounds().toString());
    ecrire ("compost-presets.png");
    panneau.choisir (1000 + 20);
    ok = panneau.isVisible() && pose() == 20;
    bool coche = false;
    for (const auto& g : panneau.liste().groupes)
        for (const auto& a : g.articles)
            coche = coche || (a.coche && a.id == 1020);
    ok = ok && coche && panneau.keyPressed (juce::KeyPress (juce::KeyPress::downKey)) && panneau.keyPressed (juce::KeyPress (juce::KeyPress::downKey))
         && panneau.keyPressed (juce::KeyPress (juce::KeyPress::returnKey)) && pose() != 20 && panneau.isVisible();
    ok = ok && panneau.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)) && ! panneau.isVisible();
    verifier (ok, "etape EB : un preset se pose panneau ouvert, au clic comme au clavier ; Echap ferme", juce::String (pose()));
    const int avantVoix = pose();
    editeur->ouvrirBanquePresets (true, compost_plugin::partieBasse);
    panneau.choisir (1000 + 3);
    verifier (p.principalDeVoix (compost_plugin::partieBasse) == 3 && pose() == avantVoix && ! panneau.liste().avecMiens, "etape EB : le meme panneau pour le preset d'une voix");
    ecrire ("compost-presets-voix.png");
    editeur->ouvrirBanquePresets (false);

    // Clavier : le reglage choisi bouge d'un cran ; sans reglage, ou une autre touche : elle va a l'hote.
    const juce::KeyPress droite (juce::KeyPress::rightKey), gauche (juce::KeyPress::leftKey), haut (juce::KeyPress::upKey), espace (juce::KeyPress::spaceKey),
        majDroite (juce::KeyPress::rightKey, juce::ModifierKeys::shiftModifier, 0), ctrlDroite (juce::KeyPress::rightKey, juce::ModifierKeys::ctrlModifier, 0);
    editeur->choisirReglage (nullptr);
    ok = ! editeur->touche (droite);
    auto& tonique = editeur->menuTonique();
    editeur->choisirReglage (tonique.getChildComponent (0)); // un clic tombe sur le texte du menu
    const int t0 = tonique.getSelectedItemIndex();
    ok = ok && editeur->reglageAuClavier() == &tonique && ! tonique.getWantsKeyboardFocus() && editeur->touche (t0 > 0 ? gauche : droite)
         && std::abs (tonique.getSelectedItemIndex() - t0) == 1 && ! editeur->touche (espace) && ! editeur->touche (ctrlDroite);
    auto& crans = editeur->cransRedemarrage();
    editeur->choisirReglage (&crans.curseur);
    crans.choisir (0);
    ok = ok && editeur->reglageAuClavier() == &crans && editeur->touche (droite) && crans.choisie() == 1 && editeur->touche (gauche) && editeur->touche (gauche) && crans.choisie() == 0;
    verifier (ok, "etape EB : fleches sur un menu et sur des cases");
    p.afficherRole (compost_plugin::partieAccords);
    editeur->adapter();
    juce::Slider* curseur = nullptr;
    for (auto* x : editeur->bandeauDeLaVoix().getChildren())
        if (auto* s = dynamic_cast<juce::Slider*> (x); s != nullptr && s->isVisible() && curseur == nullptr)
            curseur = s;
    ok = curseur != nullptr;
    if (ok)
    {
        const double course = curseur->getMaximum() - curseur->getMinimum();
        curseur->setValue (curseur->getMinimum() + course * 0.5, juce::sendNotificationSync);
        const double v = curseur->getValue();
        editeur->choisirReglage (curseur);
        ok = editeur->touche (haut) && std::abs (curseur->getValue() - v - course * 0.01) < course * 0.006 && editeur->touche (majDroite)
             && std::abs (curseur->getValue() - v - course * 0.11) < course * 0.02 && editeur->touche (juce::KeyPress (juce::KeyPress::escapeKey))
             && editeur->reglageAuClavier() == nullptr;
    }
    verifier (ok, "etape EB : fleches sur un curseur, un centieme, dix avec Maj ; Echap le lache", curseur != nullptr ? juce::String (curseur->getValue()) : juce::String ("aucun"));

    // La vue Reglages : chaque controle dans la page, sans en toucher un autre ; retour aux portees a l'identique.
    const auto places = [&]
    {
        juce::String t;
        for (auto* x : editeur->bandeauDeLaVoix().getChildren())
            if (x->isVisible())
                t << x->getBounds().toString() << ";";
        return t;
    };
    const auto avant = places();
    // Etape EC (retour de Fx) : la page ne bouge pas d'une vue a l'autre.
    const auto cadre = [&]
    {
        juce::String t = editeur->cycleInterne().getBounds().toString();
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            t << ";" << editeur->cycleInterne().boutonMuet (r).getBounds().toString() << editeur->presetDuRole (r).getBounds().toString();
        return t;
    };
    const auto cadreAvant = cadre();
    editeur->montrerReglages (true);
    {
        // La portee de la voix choisie, sous les voix : dessinee, en Noir comme en Papier, sans toucher les bords de sa zone.
        auto& partition = editeur->cycleInterne();
        juce::String manque;
        const auto essayer = [&] (const char* cas, bool papier)
        {
            p.partitionPapier = papier;
            for (const int r : { compost_plugin::partieAccords, compost_plugin::partieBatterie, compost_plugin::partieMelodie })
            {
                p.afficherRole (r);
                juce::Image im (juce::Image::ARGB, partition.getWidth(), 82, true);
                {
                    juce::Graphics g (im);
                    partition.dessinerPortee (g, im.getBounds());
                }
                // Un pixel qui n'est pas celui du fond, a la meme hauteur que le coin vide de la zone.
                const auto fond = im.getPixelAt (im.getWidth() - 140, 41 - 38);
                int encre = 0, bords = 0;
                for (int y = 4; y < im.getHeight() - 4; ++y)
                    for (int x = 130; x < im.getWidth() - 145; ++x)
                        if (im.getPixelAt (x, y) != fond)
                        {
                            ++encre;
                            bords += y < 6 || y >= im.getHeight() - 6 ? 1 : 0;
                        }
                if (encre < 1500 || bords > 0 || papier != (fond.getAlpha() == 255))
                    manque << cas << " role " << r << " : " << encre << ", bords " << bords << " ; ";
            }
        };
        const bool papierAvant = p.partitionPapier.load();
        essayer ("noir", false);
        essayer ("papier", true);
        for (const int r : { compost_plugin::partieFx, compost_plugin::partieContrechant, compost_plugin::partieArpege, compost_plugin::partieNappe, compost_plugin::partieBasse })
            partition.retirer (r);
        essayer ("trois voix", false);
        for (const int r : { compost_plugin::partieFx, compost_plugin::partieContrechant, compost_plugin::partieArpege, compost_plugin::partieNappe, compost_plugin::partieBasse })
            partition.ajouter (r);
        p.partitionPapier = papierAvant;
        p.afficherRole (compost_plugin::partieAccords);
        editeur->adapter();
        verifier (manque.isEmpty(), "etape EC : la portee de la voix choisie, sous les voix", manque);
    }
    verifier (cadre() == cadreAvant, "etape EC : la vue Reglages garde la place de chaque voix", cadre());
    auto& table = editeur->tableDesReglages();
    int vus = 0;
    juce::String heurts;
    std::set<std::pair<int, int>> colonnes; // debut et largeur : les memes colonnes pour toutes les voix, en miroir
    for (auto* x : table.getChildren())
        if (x->isVisible())
        {
            ++vus;
            colonnes.insert ({ x->getX(), x->getWidth() });
            if (! table.getLocalBounds().contains (x->getBounds()) || x->getWidth() < 34)
                heurts << "hors " << x->getBounds().toString() << " ; ";
            for (auto* y : table.getChildren())
                if (y > x && y->isVisible() && y->getBounds().intersects (x->getBounds()))
                    heurts << x->getBounds().toString() << " / " << y->getBounds().toString() << " ; ";
        }
    bool miroir = colonnes.size() == 13;
    for (const auto& [x, l] : colonnes)
    {
        bool trouve = false;
        for (const auto& [x2, l2] : colonnes)
            trouve = trouve || (std::abs (x + l + x2 - table.getWidth()) <= 2 && std::abs (l - l2) <= 1);
        miroir = miroir && trouve;
    }
    verifier (miroir, "etape EB : treize colonnes communes aux huit voix, en miroir", juce::String (static_cast<int> (colonnes.size())));
    verifier (vus > 50 && heurts.isEmpty() && ! editeur->bandeauDeLaVoix().isVisible(), "etape EB : vue Reglages, tous les controles separes", juce::String (vus) + " " + heurts);
    ecrire ("compost-reglages.png");
    // Relecture : une voix seule n'y replie rien ; un panneau ouvert reste devant le bouton Reglages, meme replace.
    editeur->cycleInterne().montrerSeule (compost_plugin::partieBasse);
    editeur->ouvrirBanquePresets (true);
    editeur->adapter();
    auto& page = editeur->contenuInterne();
    const auto devant = [&] (juce::Point<int> q)
    {
        auto* x = page.getComponentAt (q);
        return x == &panneau || panneau.isParentOf (x);
    };
    ok = editeur->cycleInterne().voixSeule() < 0 && devant ({ panneau.getRight() - 20, panneau.getY() + 150 }) && editeur->touche (juce::KeyPress (juce::KeyPress::escapeKey))
         && ! panneau.isVisible();
    // Aller et retour par le pupitre : les reglages du cycle reviennent sous la partition.
    const auto mode = [&] (float v) { p.apvts.getParameter ("mode")->setValueNotifyingHost (v); editeur->adapter(); };
    mode (1.0f);
    ok = ok && ! editeur->cycleInterne().sansPortees && table.getNumChildComponents() == 0;
    mode (0.0f);
    p.afficherRole (compost_plugin::partieAccords);
    editeur->adapter();
    verifier (ok && places() == avant, "etape EB : vue Reglages, voix seule, panneau devant, passage en pupitre");
    editeur->montrerReglages (true);
    // Une liste au texte hors liste : la fleche part de l'article qu'il nomme.
    auto& forme = editeur->menuForme();
    forme.setText (forme.getItemText (2) + juce::String::fromUTF8 (" (modifié)"), juce::dontSendNotification);
    editeur->choisirReglage (&forme);
    verifier (editeur->touche (droite) && forme.getSelectedItemIndex() == 3, "etape EB : fleche sur une forme modifiee", forme.getText());
    editeur->choisirReglage (nullptr);
    editeur->cycleInterne().retirer (compost_plugin::partieArpege);
    editeur->adapter();
    int apres = 0;
    for (auto* x : table.getChildren())
        apres += x->isVisible() ? 1 : 0;
    editeur->cycleInterne().ajouter (compost_plugin::partieArpege);
    editeur->montrerReglages (false);
    p.afficherRole (compost_plugin::partieAccords);
    editeur->adapter();
    verifier (apres < vus && places() == avant && editeur->bandeauDeLaVoix().isVisible(), "etape EB : une voix retiree quitte la table ; les portees reviennent comme avant");
    ecrire ("compost-portees.png");
    p.editorBeingDeleted (ed.get());
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Compost : tests de routage\n");

    baseEmbarquee();
    chef();
    verifier (PluginProcessor().baseValide, "processeur : base embarquee lue a la construction");

    // COMPOST_ROUTAGE="etape4 rangG" : seulement ces groupes (mise au point ; vide ou absent : tout).
    const char* seul = std::getenv ("COMPOST_ROUTAGE");
    const auto lancer = [seul] (const char* nom, void (*f)()) {
        if (seul == nullptr || *seul == 0 || (" " + std::string (seul) + " ").find (" " + std::string (nom) + " ") != std::string::npos)
            f();
    };
    lancer ("lecture", lecture);
    lancer ("etape4", etape4);
    lancer ("etape5", etape5);
    lancer ("retoursA", retoursA);
    lancer ("retoursB", retoursB);
    lancer ("graineInterface", graineInterface);
    lancer ("retours005", retours005);
    lancer ("retours006", retours006);
    lancer ("strumming", strumming);
    lancer ("rangG", rangG);
    lancer ("stylesH", stylesH);
    lancer ("stylesK2", stylesK2);
    lancer ("portJ", portJ);
    lancer ("etapeN", etapeN);
    lancer ("etapeP", etapeP);
    lancer ("etapeR", etapeR);
    lancer ("etapeV", etapeV);
    lancer ("etapeW", etapeW);
    lancer ("etapeWB", etapeWB);
    lancer ("etapeX", etapeX);
    lancer ("etapeXM", etapeXM);
    lancer ("etapeY", etapeY);
    lancer ("etapeYB", etapeYB);
    lancer ("etapeZ", etapeZ);
    lancer ("etapeZM", etapeZM);
    lancer ("etapeAA", etapeAA);
    lancer ("etapeAC", etapeAC);
    lancer ("etapeAD", etapeAD);
    lancer ("etapeAE", etapeAE);
    lancer ("etapeAF", etapeAF);
    lancer ("etapeAG", etapeAG);
    lancer ("etapeAH", etapeAH);
    lancer ("etapeAI", etapeAI);
    lancer ("etapeAJ", etapeAJ);
    lancer ("etapeAK", etapeAK);
    lancer ("etapeAL", etapeAL);
    lancer ("etapeAM", etapeAM);
    lancer ("etapeAN", etapeAN);
    lancer ("etapeAO", etapeAO);
    lancer ("etapeBA1", etapeBA1);
    lancer ("etapeBA2", etapeBA2);
    lancer ("etapeBA3", etapeBA3);
    lancer ("etapeBB", etapeBB);
    lancer ("etapeBC", etapeBC);
    lancer ("etapeBD", etapeBD);
    lancer ("etapeBE", etapeBE);
    lancer ("etapeBF", etapeBF);
    lancer ("etapeBG", etapeBG);
    lancer ("etapeBH", etapeBH);
    lancer ("etapeCB", etapeCB);
    lancer ("etapeCE2", etapeCE2);
    lancer ("etapeCC", etapeCC);
    lancer ("etapeCD", etapeCD);
    lancer ("etapeCF", etapeCF);
    lancer ("etapeDB", etapeDB);
    lancer ("etapeEA", etapeEA);
    lancer ("etapeEB", etapeEB);
    lancer ("lienHumus", lienHumus);
    lancer ("variantesParGenre", variantesParGenre);
    lancer ("macroDuree", macroDuree);
    lancer ("climaxEtElectro", climaxEtElectro);
    lancer ("muetsHuitPistes", muetsHuitPistes);
    lancer ("fxEnBoucleEtRole", fxEnBoucleEtRole);

    {
        Banc b;
        b.regler ("temoin", 100.0f);
        b.regler ("sortie", 1.0f);
        b.plugin->chef().attendre (20000);
        b.secondes (4.0);
        verifier (b.crete > 0.05f && b.crete <= 1.0f, "temoin : audible et borne", juce::String (b.crete, 3));
    }

    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
