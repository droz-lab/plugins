#pragma once

#include "compost/savoir.h"

// Base de connaissances de Compost embarquee dans le plugin (paliers/PALIER-2.md, etape 1) : les fichiers JSON de
// savoir/, mis dans le binaire par juce_add_binary_data, lus par le meme chargeur que la ligne de commande et le
// serveur MCP. Meme base, memes resultats.
namespace compost_plugin
{
// Le fil courant lit et ecrit les nombres en "C" (point decimal) le temps de sa vie, quelle que soit la langue reglee
// par l'hote. Le lecteur JSON du moteur s'appuie sur strtod, qui suit la langue.
class LocaleC
{
public:
    LocaleC();
    ~LocaleC();
    LocaleC (const LocaleC&) = delete;
    LocaleC& operator= (const LocaleC&) = delete;

private:
    void* ancienne = nullptr;
    void* neuve = nullptr;
    int mode = 0;
};

// Lue une seule fois par processus, au premier appel (chef et pupitres la partagent), puis jamais modifiee.
// Le premier appel analyse quelques centaines de ko de JSON : jamais depuis le fil audio.
const compost::Base& baseEmbarquee();

// Les fichiers embarques, nommes comme dans la base ("modes/fx.json"). Exposes pour les tests.
std::vector<compost::FichierBase> fichiersEmbarques();
}
