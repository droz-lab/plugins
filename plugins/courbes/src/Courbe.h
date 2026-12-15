// Le moteur de courbes vit maintenant dans libs/droz_live (droz::courbes), partage par tous les plugins Droz.
// Biocycles garde son nom court : courbes::...
#pragma once

#include <droz/courbes/courbe.h>

namespace courbes = droz::courbes;
