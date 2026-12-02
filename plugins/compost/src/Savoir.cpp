#include "Savoir.h"

#include "CompostSavoir.h"      // fabrique par juce_add_binary_data (plugin.cmake)
#include "CompostSavoirNoms.h"  // fabrique par plugin.cmake : nom relatif a la base, nom du fichier embarque

#include <cstring>

namespace compost_plugin
{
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
    static const compost::Base base = compost::chargerBase (fichiersEmbarques());
    return base;
}
}
