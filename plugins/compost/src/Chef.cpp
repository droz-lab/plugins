#include "Chef.h"
#include "Savoir.h"

#include <algorithm>
#include <cstring>
#include <iterator>

namespace compost_plugin
{
// Ordre de la base au 2026-12-02 (savoir/modes/). Ne jamais retirer ni reordonner : ajouter en fin de liste (l'etat
// garde le rang). Les automations de l'hote, elles, sont en valeur de 0 a 1 : un mode ajoute les decale (NOTES.md).
const char* const modesDuPlugin[] = {
    "ionien", "dorien", "phrygien", "lydien", "mixolydien", "eolien", "locrien",
    "mineur-harmonique", "locrien-becarre-6", "ionien-diese-5", "dorien-diese-4", "phrygien-dominant",
    "lydien-diese-2", "superlocrien-double-bemol-7",
    "mineur-melodique", "dorien-bemol-2", "lydien-augmente", "lydien-dominant", "mixolydien-bemol-6",
    "locrien-becarre-2", "altere",
    "pentatonique-majeure", "pentatonique-mineure", "union-pentatonique", "fx-mineur-plus"
};
const int nbModes = static_cast<int> (std::size (modesDuPlugin));

const char* const stylesDuPlugin[] = { "classique-savante", "rock-pop-folk", "jazz-funk-hiphop", "electro", "perso" };
const int nbStyles = static_cast<int> (std::size (stylesDuPlugin));

namespace
{
std::string chaineJson (const std::string& s)
{
    std::string r = "\"";
    for (const char c : s)
    {
        if (c == '"' || c == '\\')
            r += '\\';
        r += c;
    }
    return r + "\"";
}

// Centiemes ecrits sans passer par printf : le separateur decimal ne depend pas de la langue de l'hote.
std::string centiemes (int c)
{
    c = std::clamp (c, 0, 100);
    if (c == 100)
        return "1";
    return std::string ("0.") + static_cast<char> ('0' + c / 10) + static_cast<char> ('0' + c % 10);
}
} // namespace

std::string recetteDe (const compost::Base& base, const Reglages& r, std::string& erreur)
{
    if (! base.valide())
    {
        erreur = "base de connaissances illisible";
        return {};
    }
    if (r.gamme < 0 || r.gamme >= nbModes || r.style < 0 || r.style >= nbStyles || r.tonique < 0 || r.tonique > 11
        || r.accords < 2 || r.accords > 8 || (r.sons != 3 && r.sons != 4) || (r.accordsParMesure != 1 && r.accordsParMesure != 2)
        || r.graine < 0 || r.surprise < 0 || r.surprise > 100)
    {
        erreur = "reglage hors bornes";
        return {};
    }
    const auto* mode = base.mode (modesDuPlugin[r.gamme]);
    const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (mode == nullptr || systeme == nullptr)
    {
        erreur = std::string ("mode absent de la base : ") + modesDuPlugin[r.gamme];
        return {};
    }
    const auto tonique = compost::toniqueSimple (*systeme, *mode, r.tonique);
    if (! tonique)
    {
        erreur = "tonique sans ecriture dans ce mode";
        return {};
    }

    // Une section : le cycle de N accords. Deux accords par mesure et N impair : le cycle se joue deux fois sur N mesures.
    const int mesures = r.accordsParMesure == 2 && r.accords % 2 == 0 ? r.accords / 2 : r.accords;
    std::string j;
    j += "{\n";
    j += "  \"recette\": 1,\n";
    j += "  \"titre\": \"Compost chef\",\n";
    j += "  \"tonique\": " + chaineJson (systeme->nomNote (*tonique)) + ",\n";
    j += "  \"mode\": " + chaineJson (modesDuPlugin[r.gamme]) + ",\n";
    j += "  \"style\": " + chaineJson (stylesDuPlugin[r.style]) + ",\n";
    j += "  \"tempo\": 120,\n";
    j += "  \"graine\": " + std::to_string (r.graine) + ",\n";
    j += "  \"mesure\": \"4/4\",\n";
    j += "  \"harmonie\": { \"sons\": " + std::to_string (r.sons) + ", \"accords_par_mesure\": " + std::to_string (r.accordsParMesure)
         + ", \"depart_tonique\": true, \"boucle\": true },\n";
    j += "  \"sections\": [\n";
    j += "    { \"nom\": \"A\", \"mesures\": " + std::to_string (mesures) + ", \"progression\": \"auto\", \"accords\": "
         + std::to_string (r.accords) + ", \"surprise\": " + centiemes (r.surprise) + " }\n";
    j += "  ],\n";
    j += std::string ("  \"voix\": { \"nombre\": 4, \"texture\": \"") + (r.fusion ? "fusion" : "independantes") + "\" }\n";
    j += "}\n";
    erreur.clear();
    return j;
}

bool tableDe (const compost::Composition& c, Table& t, std::string& erreur)
{
    const auto n = c.accords.size();
    if (! c)
    {
        erreur = c.erreur;
        return false;
    }
    if (n == 0 || n > static_cast<size_t> (casesMax) || c.chiffrages.size() != n || c.realisation.hauteurs.size() != n
        || c.realisation.voix != voixTable)
    {
        erreur = "composition hors des bornes de la table (cases ou voix)";
        return false;
    }
    Table nouvelle;
    nouvelle.cases = static_cast<int> (n);
    nouvelle.accordsParMesure = c.recette.accordsParMesure;
    for (size_t i = 0; i < n; ++i)
    {
        const auto& h = c.realisation.hauteurs[i];
        if (h.size() != static_cast<size_t> (voixTable))
        {
            erreur = "composition : nombre de voix inattendu";
            return false;
        }
        for (int v = 0; v < voixTable; ++v)
        {
            if (h[static_cast<size_t> (v)] < 0 || h[static_cast<size_t> (v)] > 127)
            {
                erreur = "composition : hauteur hors de 0 a 127";
                return false;
            }
            nouvelle.hauteurs[i][v] = h[static_cast<size_t> (v)];
        }
        const auto& ch = c.chiffrages[i];
        if (ch.size() >= static_cast<size_t> (chiffrageMax))
        {
            erreur = "composition : chiffrage trop long pour la table";
            return false;
        }
        std::memcpy (nouvelle.chiffrages[i], ch.data(), ch.size());
    }
    nouvelle.numero = t.numero;
    t = nouvelle;
    erreur.clear();
    return true;
}

bool composerTable (const compost::Base& base, const Reglages& r, Table& t, std::string& erreur)
{
    const auto texte = recetteDe (base, r, erreur);
    if (texte.empty())
        return false;
    const auto lu = compost::lireRecette (base, texte);
    if (! lu)
    {
        erreur = lu.erreur;
        return false;
    }
    return tableDe (compost::composer (base, *lu.valeur), t, erreur);
}

//==============================================================================
std::uint64_t Diffusion::nouvelIdentifiant() noexcept
{
    static std::atomic<std::uint64_t> suivant { 0 };
    return ++suivant;
}

void Diffusion::publier (const Table& t, std::uint64_t auteur)
{
    const juce::SpinLock::ScopedLockType v (verrou);
    table = t;
    table.numero = ++compteur;
    if (table.numero == 0) // apres 4 milliards d'ecritures : 0 veut dire "aucune table" chez le lecteur
        table.numero = ++compteur;
    auteurCourant = auteur;
    numeroSource = t.numero;
}

bool Diffusion::lire (Table& dest, std::uint64_t auteur) noexcept
{
    const juce::SpinLock::ScopedTryLockType v (verrou);
    if (! v.isLocked() || auteur == 0 || auteurCourant.load() != auteur || table.numero == dest.numero)
        return false;
    dest = table;
    return true;
}

Table Diffusion::derniere (std::uint64_t auteur) const
{
    const juce::SpinLock::ScopedLockType v (const_cast<juce::SpinLock&> (verrou));
    return auteur != 0 && auteurCourant.load() == auteur ? table : Table {};
}

//==============================================================================
Chef::Chef (const compost::Base& b, std::function<bool (Reglages&)> reglages, Diffusion* d, std::function<bool()> meneur,
            std::uint64_t id)
    : juce::Thread ("Compost chef"), base (b), lireReglages (std::move (reglages)), diffusion (d), estMeneur (std::move (meneur)),
      auteur (id)
{
    startThread (juce::Thread::Priority::low);
}

void Chef::diffuser()
{
    // Meneur et toujours chef (un meneur passe pupitre sans recevoir de bloc reste meneur : il ne diffuse plus).
    Reglages r;
    if (diffusion == nullptr || auteur == 0 || estMeneur == nullptr || ! estMeneur() || ! lireReglages (r))
        return;
    const auto t = derniere();
    if (t.cases > 0 && ! diffusion->aJour (auteur, t.numero))
        diffusion->publier (t, auteur);
}

Chef::~Chef()
{
    // Une composition en cours se termine (quelques dizaines de ms au plus avec les bornes des reglages).
    signalThreadShouldExit();
    notify();
    stopThread (10000);
}

bool Chef::lire (Table& dest) noexcept
{
    const juce::SpinLock::ScopedTryLockType verrou (verrouTable);
    if (! verrou.isLocked() || publiee.numero == dest.numero)
        return false;
    dest = publiee;
    return true;
}

Table Chef::derniere() const
{
    const juce::SpinLock::ScopedLockType verrou (const_cast<juce::SpinLock&> (verrouTable));
    return publiee;
}

std::string Chef::erreur() const
{
    const juce::ScopedLock verrou (verrouEtat);
    return message;
}

bool Chef::attendre (int millisecondes)
{
    const auto fin = juce::Time::getMillisecondCounterHiRes() + millisecondes;
    while (juce::Time::getMillisecondCounterHiRes() < fin)
    {
        Reglages courants;
        const bool chef = lireReglages (courants);
        {
            const juce::ScopedLock verrou (verrouEtat);
            if (! chef || (dejaTraite && traites == courants))
                return true;
        }
        notify();
        juce::Thread::sleep (2);
    }
    return false;
}

void Chef::run()
{
    // Le lecteur JSON du moteur (choc, strtod) suit la langue du fil : "0.50" doit se lire pareil chez tous les hotes.
    const LocaleC localeC;
    while (! threadShouldExit())
    {
        Reglages r, encore;
        bool nouveau = false;
        // Deux lectures identiques a quelques ms d'ecart : un preset ou un rappel d'etat qui change plusieurs
        // parametres ne donne pas une composition melangee.
        bool chef = lireReglages (r);
        if (chef)
        {
            wait (5);
            chef = lireReglages (encore);
            if (chef && ! (encore == r))
                continue;
        }
        if (chef)
        {
            const juce::ScopedLock verrou (verrouEtat);
            nouveau = ! dejaTraite || ! (traites == r);
        }
        if (nouveau)
        {
            // Une composition a la fois ; si les reglages bougent pendant ce temps, la boucle repart sur les derniers.
            Table t;
            std::string err;
            const bool ok = composerTable (base, r, t, err);
            if (ok)
            {
                const juce::SpinLock::ScopedLockType verrou (verrouTable);
                t.numero = publiee.numero + 1;
                publiee = t;
            }
            const juce::ScopedLock verrou (verrouEtat);
            message = ok ? std::string() : err;
            traites = r;
            dejaTraite = true;
            diffuser();
            continue; // relire tout de suite : la derniere demande gagne
        }
        // Meneur nouveau (le premier chef est parti) ou table pas encore diffusee : les pupitres la recoivent ici.
        diffuser();
        wait (20);
    }
}
}
