// Les styles du Drum Sequencer, dans l'ordre de son catalogue (rang = droz::boson::Jeu::styleDS). Copie de
// plugins/drum-sequencer (moteur/Generateur.h, catalogue()), relevee le 12/12/2026 : 39 styles. Si le Drum Sequencer
// ajoute des styles, les ajouter ici A LA FIN, dans le meme ordre (le rang voyage par Boson).
#pragma once

namespace cosmo
{
struct StyleDS { const char* nom; const char* famille; };
inline constexpr StyleDS stylesDS[] = {
    {"Trap","Trap / Drill"},
    {"Drill UK","Trap / Drill"},
    {"Phonk","Trap / Drill"},
    {"Boom bap","Hip-hop"},
    {"Lo-fi","Hip-hop"},
    {"Hip-hop","Hip-hop"},
    {"Downtempo","Downtempo"},
    {"Folktronica","Downtempo"},
    {"House","House / Garage"},
    {"Deep house","House / Garage"},
    {"Organic house","House / Garage"},
    {"UK garage","House / Garage"},
    {"UK bass","House / Garage"},
    {"Dance","House / Garage"},
    {"Techno","Techno"},
    {"Dub techno","Techno"},
    {"Minimal","Techno"},
    {"Hard techno","Techno"},
    {"Industrial","Techno"},
    {"Trance","Trance / Psy"},
    {"Progressive","Trance / Psy"},
    {"Psytrance","Trance / Psy"},
    {"Psydub","Trance / Psy"},
    {"Dubstep","Bass music"},
    {"Riddim","Bass music"},
    {"Halftime","Bass music"},
    {"Mid-tempo","Bass music"},
    {"Drum & bass","Bass music"},
    {"Liquid","Bass music"},
    {"Jungle","Bass music"},
    {"Breakbeat","Bass music"},
    {"Rock","Rock / Métal"},
    {"Métal","Rock / Métal"},
    {"Funk","Funk / Soul"},
    {"Afro house","Syncopes"},
    {"Amapiano","Syncopes"},
    {"Dembow","Syncopes"},
    {"Afrobeat","Syncopes"},
    {"Reggae one drop","Syncopes"},
};
inline constexpr int nbStylesDS = (int) (sizeof (stylesDS) / sizeof (stylesDS[0]));

/** Style general du live (12/12) : pour chaque style du DS, le style de Compost le plus proche (rang dans
    compostlien::nomsStyles : 0 pop rock, 1 jazz, 2 blues, 3 latin, 4 folk, 5 soul et funk, 6 classique, 7 electro,
    8 hip-hop, 9 reggae, 10 metal, 11 punk). */
inline constexpr int compostDuStyleDS[] = {
    8, 8, 8, 8, 8, 8,          // trap, drill, phonk, boom bap, lo-fi, hip-hop
    7, 4,                      // downtempo, folktronica
    7, 7, 7, 7, 7, 7,          // house ... dance
    7, 7, 7, 7, 7,             // techno ... industrial
    7, 7, 7, 9,                // trance, progressive, psytrance, psydub
    7, 7, 7, 7, 7, 7, 7, 7,    // dubstep ... breakbeat
    0, 10,                     // rock, metal
    5,                         // funk
    3, 3, 3, 5, 9,             // afro house, amapiano, dembow, afrobeat, reggae one drop
};
static_assert ((int) (sizeof (compostDuStyleDS) / sizeof (compostDuStyleDS[0])) == nbStylesDS);
} // namespace cosmo
