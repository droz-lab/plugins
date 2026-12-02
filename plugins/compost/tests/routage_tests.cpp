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
        info.setTimeSignature (TimeSignature { 4, 4 });
        info.setPpqPosition (ppq);
        info.setIsPlaying (lecture);
        return info;
    }
    double bpm = 140.0, ppq = 0.0;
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
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Compost : tests de routage\n");

    baseEmbarquee();
    chef();
    verifier (PluginProcessor().baseValide, "processeur : base embarquee lue a la construction");

    {
        Banc b;
        b.regler ("sortie", 1.0f);
        b.secondes (8.0);
        int ons = 0;
        bool canaux[5] = {};
        for (const auto& e : b.evenements)
            if (e.on)
            {
                ++ons;
                if (e.canal >= 1 && e.canal <= 4)
                    canaux[e.canal] = true;
            }
        verifier (ons > 150, "tous les roles : des notes sortent", juce::String (ons) + " note-on en 8 s");
        verifier (canaux[1] && canaux[2] && canaux[3] && canaux[4], "tous les roles : canaux 1 a 4 utilises");
        verifier (b.crete < 1.0e-9f, "temoin a zero : sortie audio muette");

        b.tete.lecture = false;
        b.bloc();
        verifier (b.tenues() == 0, "arret : chaque note-on a recu son note-off");
        const auto avant = b.evenements.size();
        b.secondes (1.0);
        verifier (b.evenements.size() == avant, "arret : plus rien ne sort");
    }

    {
        Banc petit (32), grand (512), irregulier (441);
        for (auto* b : { &petit, &grand, &irregulier })
        {
            b->regler ("sortie", 1.0f);
            b->secondes (6.0);
        }
        const auto debut = [] (const Banc& b, juce::int64 limite)
        {
            std::vector<Evenement> v;
            for (const auto& e : b.evenements)
                if (e.echantillon < limite)
                    v.push_back (e);
            std::stable_sort (v.begin(), v.end(), [] (const Evenement& x, const Evenement& y)
            {
                if (x.echantillon != y.echantillon) return x.echantillon < y.echantillon;
                if (x.canal != y.canal) return x.canal < y.canal;
                if (x.hauteur != y.hauteur) return x.hauteur < y.hauteur;
                return x.on < y.on;
            });
            return v;
        };
        const juce::int64 limite = 5 * 48000;
        verifier (debut (petit, limite) == debut (grand, limite), "memes notes aux memes echantillons : blocs de 32 et de 512");
        verifier (debut (irregulier, limite) == debut (grand, limite), "memes notes aux memes echantillons : blocs de 441 et de 512");
    }

    {
        Banc b;
        b.regler ("role", 1.0f); // accords : notes longues, en cours au moment du saut
        b.secondes (1.0);
        const int tenuesAvant = b.tenues();
        b.decalagePpq = -2.0; // la position recule de deux noires, comme a un point de boucle
        b.bloc();
        bool offAuDebut = false;
        for (const auto& e : b.evenements)
            if (! e.on && e.echantillon == b.total - b.tailleBloc)
                offAuDebut = true;
        verifier (tenuesAvant == 3 && offAuDebut, "saut : les notes tenues sont coupees au debut du bloc");
        b.secondes (4.0);
        b.tete.lecture = false;
        b.bloc();
        verifier (b.tenues() == 0, "saut puis arret : aucune note pendue");
    }

    {
        Banc chef, pupitre;
        chef.regler ("mode", 0.0f);
        chef.regler ("tonique", 0.0f); // do
        chef.regler ("role", 0.0f);    // basse
        pupitre.regler ("role", 0.0f);
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("tonique", 9.0f); // la, ignoree tant qu'un chef est la
        chef.secondes (0.5);
        pupitre.secondes (0.5);
        bool enDo = ! pupitre.evenements.empty();
        for (const auto& e : pupitre.evenements)
            if (e.on && e.echantillon < 20000 && e.hauteur != 24)
                enDo = false;
        verifier (enDo && pupitre.plugin->vuChefPresent.load(), "chef et pupitre : le pupitre joue la tonique du chef");
        verifier (partage().instances.load() == 2 && partage().chefs.load() == 1, "registre : 2 instances, 1 chef");

        chef.plugin.reset();
        pupitre.evenements.clear();
        const auto depuis = pupitre.total;
        pupitre.secondes (4.0);
        bool enLa = false;
        for (const auto& e : pupitre.evenements)
            if (e.on && e.echantillon > depuis + 24000 && e.hauteur == 33)
                enLa = true;
        verifier (enLa && ! pupitre.plugin->vuChefPresent.load(), "chef retire : le pupitre reprend sa tonique");
        verifier (partage().chefs.load() == 0, "registre : plus de chef");
    }

    {
        Banc b;
        b.regler ("temoin", 100.0f);
        b.regler ("sortie", 1.0f);
        b.secondes (4.0);
        verifier (b.crete > 0.05f && b.crete <= 1.0f, "temoin : audible et borne", juce::String (b.crete, 3));
    }

    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
