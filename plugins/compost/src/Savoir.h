#pragma once

#include "compost/savoir.h"

// Base de connaissances de Compost embarquee dans le plugin (paliers/PALIER-2.md, etape 1) : les fichiers JSON de
// savoir/, mis dans le binaire par juce_add_binary_data, lus par le meme chargeur que la ligne de commande et le
// serveur MCP. Meme base, memes resultats.
namespace compost_plugin
{
// Lue une seule fois par processus, au premier appel (chef et pupitres la partagent), puis jamais modifiee.
// Le premier appel analyse quelques centaines de ko de JSON : jamais depuis le fil audio.
const compost::Base& baseEmbarquee();

// Les fichiers embarques, nommes comme dans la base ("modes/fx.json"). Exposes pour les tests.
std::vector<compost::FichierBase> fichiersEmbarques();
}
