// Tests du plugin entier, lances par ctest (compost_routage) : ce que l'essai dans Live suppose deja acquis.
#include "PluginProcessor.h"
#include "Savoir.h"

#include "compost/recette.h"

#include <cstring>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <clocale>
#include <string>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <vector>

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
        info.setTimeSignature (TimeSignature { numerateur, 4 });
        info.setPpqPosition (ppq);
        info.setIsPlaying (lecture);
        return info;
    }
    double bpm = 140.0, ppq = 0.0;
    int numerateur = 4;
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

/** Fait tourner le plugin comme un hote et ramasse le MIDI qu'il produit. */
struct Banc
{
    explicit Banc (int bloc = 512, double sr = 48000.0) : tailleBloc (bloc), frequence (sr)
    {
        plugin = std::make_unique<PluginProcessor>();
        plugin->setPlayHead (&tete);
        plugin->setRateAndBufferSizeDetails (sr, bloc);
        plugin->prepareToPlay (sr, bloc);
    }

    void regler (const char* id, float valeur)
    {
        auto* p = plugin->apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (valeur));
    }

    void bloc()
    {
        juce::AudioBuffer<float> audio (2, tailleBloc);
        midi.clear();
        tete.ppq = static_cast<double> (position) / frequence * tete.bpm / 60.0 + decalagePpq;
        sonde::active = true; // tout malloc / free d'ici a la ligne suivante vient du fil audio du plugin
        plugin->processBlock (audio, midi);
        sonde::active = false;
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn() || m.isNoteOff())
                evenements.push_back ({ total + meta.samplePosition, m.getChannel(), m.getNoteNumber(), m.isNoteOn() });
        }
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < tailleBloc; ++i)
                crete = std::max (crete, std::abs (audio.getSample (c, i)));
        if (tete.lecture)
            position += tailleBloc;
        total += tailleBloc;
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
    float crete = 0.0f;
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
        struct Cas { const char* nom; std::vector<std::pair<const char*, float>> reglages; };
        const std::vector<Cas> cas {
            { "defaut", {} },
            { "do ionien classique, surprise 0", { { "tonique", 0 }, { "gamme", 0 }, { "style", 0 }, { "surprise", 0.0f } } },
            { "quatre sons, 8 accords, graine 4242", { { "sons", 1 }, { "accords", 8 }, { "graine", 4242 } } },
            { "fusion, deux par mesure, 5 accords", { { "texture", 1 }, { "rythme", 1 }, { "accords", 5 }, { "surprise", 0.83f } } },
            { "fa# fx-mineur-plus electro", { { "tonique", 6 }, { "gamme", 24 }, { "style", 3 }, { "graine", 9999 } } },
            { "sib dorien jazz, surprise 1", { { "tonique", 10 }, { "gamme", 1 }, { "style", 2 }, { "surprise", 1.0f } } },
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
    // boucle ne peut pas les alterner. La table d'avant reste, le message est garde.
    {
        Banc b;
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
        const bool recue = seul.lire (copie);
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
            for (int st = 0; st < nbStyles; ++st)
                for (int sons : { 3, 4 })
                {
                    Reglages r;
                    r.gamme = g;
                    r.style = st;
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
                        lent = juce::String (modesDuPlugin[g]) + " " + stylesDuPlugin[st] + " " + juce::String (sons);
                    }
                }
        verifier (refuses == 0 && pire < 2000.0, "chef : 8 accords, chaque mode, style et nombre de sons, compose en moins de 2 s",
                  "pire " + juce::String (juce::roundToInt (pire)) + " ms (" + lent + "), " + juce::String (refuses) + " refus sur 250");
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

    // Etat : version 2 ; un ancien etat (version 1) avec le role Arpege ou Melodie revient en Accords.
    {
        PluginProcessor p;
        juce::MemoryBlock bloc;
        p.getStateInformation (bloc);
        const auto xml = juce::AudioProcessor::getXmlFromBinary (bloc.getData(), static_cast<int> (bloc.getSize()));
        verifier (xml != nullptr && xml->getIntAttribute ("version_etat") == 2, "etat : version_etat 2");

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
            verifier (lu == attendu, "etat : ancien role converti (0 Basse, 1 Accords, 2 et 3 -> Accords)",
                      juce::String (ancien) + " -> " + juce::String (lu));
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
            b->regler ("rythme", 1.0f);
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
        b.regler ("graine", 1234.0f);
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
        b.regler ("rythme", 1.0f);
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
        p.chef().attendre (20000);
        const auto t = p.chef().derniere();
        const auto fichier = p.ecrireClip();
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
    }
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Compost : tests de routage\n");

    baseEmbarquee();
    chef();
    verifier (PluginProcessor().baseValide, "processeur : base embarquee lue a la construction");

    lecture();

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
