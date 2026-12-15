// La base savoir/ de Compost, embarquee (plugin.cmake) et chargee une fois par processus.
#include "Base.h"

#include "compost/savoir.h"

#include "GenSavoir.h"     // fabrique par juce_add_binary_data (plugin.cmake)
#include "GenSavoirNoms.h" // fabrique par plugin.cmake

#include <clocale>
#include <cstring>
#include <string>
#include <vector>

#if ! defined(_WIN32)
 #include <locale.h>
 #if defined(__APPLE__)
  #include <xlocale.h>
 #endif
#endif

namespace gen
{
LocaleC::LocaleC()
{
#if defined(_WIN32)
    mode = _configthreadlocale (_ENABLE_PER_THREAD_LOCALE);
    if (const char* l = std::setlocale (LC_NUMERIC, nullptr))
        ancienne = l;
    std::setlocale (LC_NUMERIC, "C");
#else
    if (locale_t c = newlocale (LC_NUMERIC_MASK, "C", static_cast<locale_t> (nullptr)))
    {
        neuve = c;
        precedente = uselocale (c);
    }
#endif
}

LocaleC::~LocaleC()
{
#if defined(_WIN32)
    std::setlocale (LC_NUMERIC, ancienne.c_str());
    _configthreadlocale (mode);
#else
    if (neuve != nullptr)
    {
        uselocale (static_cast<locale_t> (precedente));
        freelocale (static_cast<locale_t> (neuve));
    }
#endif
}

const compost::Base& base()
{
    static const compost::Base b = []
    {
        const LocaleC localeC;
        std::vector<compost::FichierBase> fichiers;
        for (const auto& [relatif, court] : genSavoirNoms)
            for (int i = 0; i < GenSavoir::namedResourceListSize; ++i)
                if (std::strcmp (GenSavoir::originalFilenames[i], court) == 0)
                {
                    int taille = 0;
                    if (const char* donnees = GenSavoir::getNamedResource (GenSavoir::namedResourceList[i], taille))
                        fichiers.push_back ({ relatif, std::string_view (donnees, static_cast<size_t> (taille)) });
                    break;
                }
        return compost::chargerBase (fichiers);
    }();
    return b;
}
} // namespace gen
