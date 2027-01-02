// Le niveau de sortie de chaque variante, en dB, dans l'ordre de SonsVariantes.h. Ecrit par outils/calibrer.py :
// ne pas modifier a la main.
#pragma once

namespace humus::detail
{
constexpr float niveauxDesVariantes[] = {
    0.5f, // Psy groovy (offbeat), Basse qui claque
    -4.0f, // Psy groovy (offbeat), Basse caoutchouc
    -0.5f, // Psy groovy (offbeat), Basse râpeuse
    -6.8f, // Psy groovy (offbeat), Basse qui glisse
    3.4f, // Psy groovy (offbeat), Stab acide
    3.8f, // Psy groovy (offbeat), Bois qui cogne
    1.1f, // Psy groovy (offbeat), Séquence FM
    0.7f, // Psy groovy (offbeat), Élastique sec
    -0.2f, // Psy groovy (offbeat), Porte creuse
    1.2f, // Psy groovy (offbeat), Billes
    -7.6f, // Psy groovy (offbeat), Lead qui parle
    3.4f, // Psy groovy (offbeat), Lead haché
    -9.1f, // Psy groovy (offbeat), Lead en glissade
    3.9f, // Psy groovy (offbeat), Zap court
    4.6f, // Psy groovy (offbeat), Goutte d'eau
    -6.2f, // Psy groovy (offbeat), Nappe en porte
    -6.3f, // Psy groovy (offbeat), Bourdon qui parle
    0.2f, // Psy groovy (offbeat), Médina sèche
    0.0f, // Psy groovy (offbeat), Orbite balancée
    0.0f, // Psy groovy (offbeat), Terre qui roule
    -5.9f, // Psy groovy (offbeat), Échos de grotte
    2.7f, // Mentalcore, Basse de hangar
    -2.2f, // Mentalcore, Basse qui gronde
    3.8f, // Mentalcore, Coup d'entrepôt
    3.3f, // Mentalcore, Spirale FM
    -3.5f, // Mentalcore, Acide noire
    -7.7f, // Mentalcore, Sirène à la main
    1.2f, // Mentalcore, Métal frappé
    0.6f, // Mentalcore, Relance creuse
    -4.9f, // Mentalcore, Drone haché
    -1.5f, // Mentalcore, Fonderie nue
    -1.3f, // Mentalcore, Bitume mental
    -7.0f, // Mentalcore, Spirale longue
    2.0f, // Acidcore, Basse courte
    -0.7f, // Acidcore, Basse au carré
    2.3f, // Acidcore, Coup acide
    -2.6f, // Acidcore, Acide en scie
    -3.7f, // Acidcore, Acide au carré
    -1.6f, // Acidcore, Riff acide
    -7.6f, // Acidcore, Sirène acide
    -0.9f, // Acidcore, Relance acide
    -6.6f, // Acidcore, Nappe qui pompe
    -1.3f, // Acidcore, Enclume nue
    -1.3f, // Acidcore, Fonderie qui roule
    -6.8f, // Acidcore, Filtre qui monte
    -0.4f, // Tribe, Basse de teuf
    1.3f, // Tribe, Basse ronde
    3.0f, // Tribe, Stab de teuf
    1.4f, // Tribe, Pompe à scie
    -1.7f, // Tribe, Acide ronde
    -3.3f, // Tribe, Riff de teuf
    1.8f, // Tribe, Coups de sifflet
    -3.0f, // Tribe, Relance de cuivre
    -6.3f, // Tribe, Nappe qui respire
    -0.6f, // Tribe, Hangar qui roule
    -0.6f, // Tribe, Racines de teuf
    -7.7f, // Tribe, Montée large
};
} // namespace humus::detail
