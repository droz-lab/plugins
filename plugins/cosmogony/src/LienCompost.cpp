#include "LienCompost.h"
#include <droz/jeu.h>
#include "Harmonie.h"

#include "compost/familles.h"
#include "compost/progression.h"
#include "compost/savoir.h"

#include "CosmoSavoir.h"      // fabrique par juce_add_binary_data (plugin.cmake)
#include "CosmoSavoirNoms.h"  // fabrique par plugin.cmake : nom relatif a la base, nom du fichier embarque

#include <algorithm>
#include <clocale>
#include <cstring>
#include <mutex>

#if defined(_WIN32)
 #include <locale.h>
#else
 #include <locale.h>
 #if defined(__APPLE__)
  #include <xlocale.h>
 #endif
#endif

namespace cosmo::compostlien
{
const char* const idsStyles[nbStyles] = { "rock-pop-folk", "style-jazz", "style-blues", "style-latin", "style-folk", "style-soul-funk",
                                          "style-classique", "style-electro", "style-hip-hop", "style-reggae", "style-metal", "style-punk" };
const char* const nomsStyles[nbStyles] = { "Pop rock", "Jazz", "Blues", "Latin", "Folk", "Soul et funk",
                                           "Classique", "Electro", "Hip-hop", "Reggae", "Metal", "Punk" };

namespace
{
// Le lecteur JSON du moteur s'appuie sur strtod, qui suit la langue de l'hote : le temps du calcul, point decimal "C"
// (comme src/Savoir.cpp de Compost).
class LocaleC
{
public:
#if defined(_WIN32)
    LocaleC()
    {
        mode = _configthreadlocale (_ENABLE_PER_THREAD_LOCALE);
        if (const char* l = std::setlocale (LC_NUMERIC, nullptr))
            ancienne = l;
        std::setlocale (LC_NUMERIC, "C");
    }
    ~LocaleC()
    {
        std::setlocale (LC_NUMERIC, ancienne.c_str());
        _configthreadlocale (mode);
    }
    std::string ancienne;
    int mode = 0;
#else
    LocaleC()
    {
        if (locale_t c = newlocale (LC_NUMERIC_MASK, "C", static_cast<locale_t> (nullptr)))
        {
            neuve = c;
            ancienne = uselocale (c);
        }
    }
    ~LocaleC()
    {
        if (neuve != static_cast<locale_t> (nullptr))
        {
            uselocale (ancienne);
            freelocale (neuve);
        }
    }
    locale_t neuve = static_cast<locale_t> (nullptr), ancienne = static_cast<locale_t> (nullptr);
#endif
};

std::mutex& verrouCalcul()
{
    static std::mutex m;
    return m;
}

const compost::Base& base()
{
    static const compost::Base b = []
    {
        const LocaleC localeC;
        std::vector<compost::FichierBase> fichiers;
        for (const auto& [relatif, court] : cosmoSavoirNoms)
            for (int i = 0; i < CosmoSavoir::namedResourceListSize; ++i)
                if (std::strcmp (CosmoSavoir::originalFilenames[i], court) == 0)
                {
                    int taille = 0;
                    if (const char* donnees = CosmoSavoir::getNamedResource (CosmoSavoir::namedResourceList[i], taille))
                        fichiers.push_back ({ relatif, std::string_view (donnees, static_cast<size_t> (taille)) });
                    break;
                }
        return compost::chargerBase (fichiers);
    }();
    return b;
}
} // namespace

Resultat generer (int style, int mode, int nb, bool quatreSons, double surprise, uint64_t graine, int duree)
{
    const std::lock_guard<std::mutex> l (verrouCalcul()); // un calcul a la fois
    Resultat r;
    const auto& b = base();
    const LocaleC localeC;
    compost::Demande d;
    d.profil = idsStyles[style < 0 || style >= nbStyles ? 0 : style];
    d.mode = droz::boson::gamme (mode).id; // les 25 gammes de Compost
    d.sons = quatreSons ? 4 : 3;
    d.cases.assign ((size_t) (nb < 1 ? 1 : (nb > 64 ? 64 : nb)), "?");
    d.surprise = surprise < 0.0 ? 0.0 : (surprise > 1.0 ? 1.0 : surprise);
    d.cadence = 1.0;
    d.repetition = -1.0;
    d.graine = graine;
    const auto p = compost::progression (b, d);
    if (! p)
    {
        r.erreur = p.erreur;
        return r;
    }
    for (const auto& pas : p.pas)
    {
        droz::boson::Accord a;
        if (pas.tenu && ! r.accords.empty())
        {
            r.accords.back().duree = (uint16_t) std::min (65535, r.accords.back().duree + duree); // meme accord : on l'allonge
            continue;
        }
        if (! harmonie::depuisChiffrage (pas.chiffrage.c_str(), mode, a))
        {
            r.erreur = "accord illisible : " + pas.chiffrage;
            return r;
        }
        a.duree = (uint16_t) duree;
        r.accords.push_back (a);
        r.chiffrages.push_back (pas.chiffrage);
    }
    return r;
}

int nbFamilles() { return compost::nbFamilles; }
const char* nomFamille (int k) { return k >= 0 && k < compost::nbFamilles ? compost::familles()[(size_t) k].nom : ""; }
std::string nomsFamilles (uint32_t m) { return compost::nomsFamilles (m); }

Bibliotheque bibliotheque (int style, int mode, int nb, bool quatreSons, int k, int duree)
{
    const std::lock_guard<std::mutex> l (verrouCalcul());
    Bibliotheque r;
    const auto& b = base();
    const LocaleC localeC;
    compost::Demande d;
    d.profil = idsStyles[style < 0 || style >= nbStyles ? 0 : style];
    d.mode = droz::boson::gamme (mode).id;
    d.sons = quatreSons ? 4 : 3;
    d.cases.assign ((size_t) (nb < 1 ? 1 : (nb > 16 ? 16 : nb)), "?");
    d.cadence = 1.0;
    d.repetition = -1.0;
    const auto c = compost::catalogue (b, d, k < 1 ? 1 : (k > compost::catalogueDefaut ? compost::catalogueDefaut : k));
    if (! c)
    {
        r.erreur = c.erreur;
        return r;
    }
    r.masse = c.masse;
    const auto* m = b.mode (d.mode);
    const auto* sys = m != nullptr ? b.systeme (m->systeme) : nullptr;
    for (const auto& e : c.progressions)
    {
        Proposition p;
        p.part = e.part;
        if (sys != nullptr)
            p.familles = compost::famillesDe (*sys, m->degres, e.accords, d.boucle);
        bool lisible = true;
        for (size_t i = 0; i < e.cases.size(); ++i)
        {
            const auto& ch = e.cases[i];
            p.chiffrages.push_back (ch);
            if (i > 0 && ch == e.cases[i - 1] && ! p.accords.empty())
            {
                p.accords.back().duree = (uint16_t) std::min (65535, p.accords.back().duree + duree);
                continue;
            }
            droz::boson::Accord a;
            if (! harmonie::depuisChiffrage (ch.c_str(), mode, a))
            {
                lisible = false;
                break;
            }
            a.duree = (uint16_t) duree;
            p.accords.push_back (a);
        }
        if (lisible)
            r.liste.push_back (std::move (p));
    }
    return r;
}
} // namespace cosmo::compostlien
