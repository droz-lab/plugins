#include "Savoir.h"

#include "CompostSavoir.h"      // fabrique par juce_add_binary_data (plugin.cmake)
#include "CompostSavoirNoms.h"  // fabrique par plugin.cmake : nom relatif a la base, nom du fichier embarque

#include <clocale>
#include <cstring>
#include <string>

#if defined(_WIN32)
 #include <locale.h>
#else
 #include <locale.h>
 #if defined(__APPLE__)
  #include <xlocale.h>
 #endif
#endif

namespace compost_plugin
{
#if defined(_WIN32)
LocaleC::LocaleC()
{
    mode = _configthreadlocale (_ENABLE_PER_THREAD_LOCALE);
    if (const char* l = std::setlocale (LC_NUMERIC, nullptr))
        ancienne = new std::string (l); // hors fil audio : le chef et le chargement de la base seulement
    std::setlocale (LC_NUMERIC, "C");
}
LocaleC::~LocaleC()
{
    if (auto* l = static_cast<std::string*> (ancienne))
    {
        std::setlocale (LC_NUMERIC, l->c_str());
        delete l;
    }
    _configthreadlocale (mode);
}
#else
LocaleC::LocaleC()
{
    if (locale_t c = newlocale (LC_NUMERIC_MASK, "C", static_cast<locale_t> (nullptr)))
    {
        neuve = static_cast<void*> (c);
        ancienne = static_cast<void*> (uselocale (c));
    }
}
LocaleC::~LocaleC()
{
    if (neuve != nullptr)
    {
        uselocale (static_cast<locale_t> (ancienne));
        freelocale (static_cast<locale_t> (neuve));
    }
}
#endif

std::vector<compost::FichierBase> fichiersEmbarques()
{
    std::vector<compost::FichierBase> fichiers;
    for (const auto& [relatif, court] : compostSavoirNoms)
        for (int i = 0; i < CompostSavoir::namedResourceListSize; ++i)
            if (std::strcmp (CompostSavoir::originalFilenames[i], court) == 0)
            {
                int taille = 0;
                if (const char* donnees = CompostSavoir::getNamedResource (CompostSavoir::namedResourceList[i], taille))
                    fichiers.push_back ({ relatif, std::string_view (donnees, static_cast<size_t> (taille)) });
                break;
            }
    return fichiers;
}

const compost::Base& baseEmbarquee()
{
    static const compost::Base base = []
    {
        const LocaleC localeC;
        return compost::chargerBase (fichiersEmbarques());
    }();
    return base;
}
}
