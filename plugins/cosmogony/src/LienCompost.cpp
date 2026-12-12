#include "LienCompost.h"
#include "Harmonie.h"

#include "compost/progression.h"
#include "compost/savoir.h"

#include "CosmoSavoir.h"      // fabrique par juce_add_binary_data (plugin.cmake)
#include "CosmoSavoirNoms.h"  // fabrique par plugin.cmake : nom relatif a la base, nom du fichier embarque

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
    static const char* modes[8] = { "ionien", "eolien", "dorien", "phrygien", "lydien", "mixolydien", "locrien", "mineur-harmonique" };
    static std::mutex verrou; // un calcul a la fois (le chargement de la base est deja protege par le static)
    const std::lock_guard<std::mutex> l (verrou);
    Resultat r;
    const auto& b = base();
    const LocaleC localeC;
    compost::Demande d;
    d.profil = idsStyles[style < 0 || style >= nbStyles ? 0 : style];
    d.mode = modes[mode < 0 || mode > 7 ? 1 : mode];
    d.sons = quatreSons ? 4 : 3;
    d.cases.assign ((size_t) (nb < 1 ? 1 : (nb > droz::boson::maxPas ? droz::boson::maxPas : nb)), "?");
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
            r.accords.back().duree = (uint16_t) std::min (256, r.accords.back().duree + duree); // meme accord : on l'allonge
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
} // namespace cosmo::compostlien
