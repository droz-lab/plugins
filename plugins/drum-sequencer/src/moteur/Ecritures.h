#pragma once
// 0.31 (Zomban, 2026-12-25, etape 2 de la refonte « des patterns pour tous les sons de la Drum Machine ») :
// les parties ecrites par style pour les sons qui n'ont pas de voix dans le style (crash pose sur une piste,
// tom, peau, cloche...). Une ligne = un style (ou une famille), un metier, un son (-1 : tous les sons du metier),
// une plage d'intensite, la partie A et la partie B (nullptr : comme A). Les caracteres sont ceux des grooves
// (lireNote) : 1 a 9 = force, r R q = rolls, t T = triolets, '.' = rien.
// Sans ligne pour le style, le metier joue sa partie generique (Generateur::ecrireMetier).
// Ordre des familles : Bass music d'abord (le live de Zomban), puis Downtempo, Techno, Trance / Psy, le reste.

#include <cstdint>
#include <cstring>

#include "Metiers.h"

namespace dds::ecritures
{
struct Ecriture
{
    const char* style; // nom du style, ou nom de sa famille (le nom passe devant)
    uint8_t metier;
    int8_t son;        // -1 : tous les sons du metier (un son precis passe devant)
    uint8_t iMin, iMax;
    const char* a;
    const char* b;
};

namespace m = metiers;

// Les styles en demi-temps (caisse sur le 3) : Dubstep, Riddim, Halftime.
// Les styles a caisse sur 2 et 4 : Mid-tempo, Drum & bass, Liquid, Jungle, Breakbeat.
inline constexpr Ecriture table[] = {
    // ---- Dubstep : lourd, aere, beaucoup de vide autour de la caisse
    { "Dubstep", m::grain, -1, 1, 2, "..5...5...5...5.", nullptr },
    { "Dubstep", m::grain, -1, 3, 3, "3.5.3.5.3.5.3.6.", "3.5.3.5.3.5.3r6." },
    { "Dubstep", m::grain, -1, 4, 5, "35353535353535r6", "3535353r35353r6r" },
    { "Dubstep", m::grain, m::tambourin, 1, 3, "........7.......", nullptr },
    { "Dubstep", m::grain, m::tambourin, 4, 5, "....5...7.....5.", nullptr },
    { "Dubstep", m::timeline, -1, 1, 2, "...6......6.....", nullptr },
    { "Dubstep", m::timeline, -1, 3, 5, "...6..5...6..6..", "...6..5...6...5." },
    { "Dubstep", m::timeline, m::triangle, 1, 5, "..5...5...5...5.", nullptr },
    { "Dubstep", m::peaux, -1, 1, 2, "......5.......5.", nullptr },
    { "Dubstep", m::peaux, -1, 3, 3, "...5..5....5..5.", "...5..5....5.55." },
    { "Dubstep", m::peaux, -1, 4, 5, "..5..56...5..656", "..5..56...55.6t." },
    { "Dubstep", m::peaux, m::tomBasse, 1, 5, "6.........6.....", "6.........6...5." },
    { "Dubstep", m::peaux, m::peau, 1, 5, "7.....5.........", "7.....5...5....." },
    { "Dubstep", m::peaux, m::conga, 1, 5, "...6..5....6..5.", nullptr },
    { "Dubstep", m::rimshot, -1, 1, 3, "......4.......5.", nullptr },
    { "Dubstep", m::rimshot, -1, 4, 5, "...4..4....4..5.", "...4..4....4.45." },
    { "Dubstep", m::backbeat, -1, 1, 3, "........8.......", nullptr },
    { "Dubstep", m::backbeat, -1, 4, 5, "........8.....5.", nullptr },

    // ---- Riddim : sec, mecanique, trous francs
    { "Riddim", m::grain, -1, 1, 3, "....6.......6...", nullptr },
    { "Riddim", m::grain, -1, 4, 5, "..6...6...6...66", nullptr },
    { "Riddim", m::timeline, -1, 1, 5, "......6.......6.", "......6.....6.6." },
    { "Riddim", m::peaux, -1, 1, 3, "..........6.....", nullptr },
    { "Riddim", m::peaux, -1, 4, 5, "......6...6...66", nullptr },
    { "Riddim", m::rimshot, -1, 1, 5, "..............5.", "...........5..5." },
    { "Riddim", m::backbeat, -1, 1, 5, "........8.......", nullptr },

    // ---- Halftime : la caisse sur le 3, des doubles croches qui roulent dessous
    { "Halftime", m::grain, -1, 1, 2, "5.3.5.3.5.3.5.3.", nullptr },
    { "Halftime", m::grain, -1, 3, 5, "5353535353535r53", "5353535353r35r5r" },
    { "Halftime", m::timeline, -1, 1, 5, "...6...6..6.....", nullptr },
    { "Halftime", m::peaux, -1, 1, 3, "......5.....5...", nullptr },
    { "Halftime", m::peaux, -1, 4, 5, "...5..5...5.5.66", nullptr },
    { "Halftime", m::rimshot, -1, 1, 5, "...4.......4..4.", nullptr },
    { "Halftime", m::backbeat, -1, 1, 5, "........8.......", nullptr },

    // ---- Mid-tempo : lent et lourd, caisse sur 2 et 4
    { "Mid-tempo", m::grain, -1, 1, 3, "..5...5...5...5.", nullptr },
    { "Mid-tempo", m::grain, -1, 4, 5, "3.5.3.5.3.5.3.5.", nullptr },
    { "Mid-tempo", m::timeline, -1, 1, 5, "...6......6.....", nullptr },
    { "Mid-tempo", m::peaux, -1, 1, 3, "..........5.....", nullptr },
    { "Mid-tempo", m::peaux, -1, 4, 5, "......5...5...65", nullptr },
    { "Mid-tempo", m::rimshot, -1, 1, 5, ".......4.......4", nullptr },
    { "Mid-tempo", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },

    // ---- Drum & bass, Liquid, Jungle, Breakbeat : caisse sur 2 et 4, doubles croches rapides
    { "Bass music", m::grain, -1, 1, 2, "6.6.6.6.6.6.6.6.", nullptr },
    { "Bass music", m::grain, -1, 3, 5, "6363636363636363", "636363636363r363" },
    { "Bass music", m::grain, m::tambourin, 1, 5, "....7.......7...", nullptr },
    { "Bass music", m::timeline, -1, 1, 5, "..6...6...6..6..", nullptr },
    { "Bass music", m::timeline, m::woodblock, 1, 5, "...5......5.....", "...5......5...5." },
    { "Bass music", m::timeline, m::triangle, 1, 5, "..5...5...5...5.", nullptr },
    { "Bass music", m::peaux, -1, 1, 2, "..........5.....", nullptr },
    { "Bass music", m::peaux, -1, 3, 5, "......5...5...5.", "......5...5..565" },
    { "Bass music", m::peaux, m::tomBasse, 1, 5, "..........6.....", "..........6...5." },
    { "Bass music", m::peaux, m::conga, 1, 5, "..5..5....5..5.5", nullptr },
    { "Bass music", m::rimshot, -1, 1, 5, "..4.....4.....4.", nullptr },
    { "Bass music", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },
    { "Liquid", m::grain, -1, 1, 5, "5.3.5.3.5.3.5.3.", "5.3.5.3.5.3.5r3." },
    { "Liquid", m::peaux, -1, 1, 5, "..........4.....", "......4...4....." },
    { "Jungle", m::peaux, -1, 1, 5, "...5..5...5..5.5", "...5..5..55..t.." },
    { "Jungle", m::rimshot, -1, 1, 5, "..4..4....4...4.", nullptr },

    // ---- Downtempo, Folktronica : pose, boise, la main plus que la machine (caisse sur 2 et 4)
    { "Downtempo", m::grain, -1, 1, 2, "..4...4...4...4.", nullptr },
    { "Downtempo", m::grain, -1, 3, 5, "3.5.3.5.3.5.3.5.", "3.5.3.5.3.5.3r5." },
    { "Downtempo", m::grain, m::tambourin, 1, 5, "....6.......6...", "....6.......6.4." },
    { "Downtempo", m::timeline, -1, 1, 5, "...5..5...5.....", nullptr },
    { "Downtempo", m::timeline, m::triangle, 1, 5, "..4...4...4...4.", nullptr },
    { "Downtempo", m::peaux, -1, 1, 2, "......4.........", "......4.......4." },
    { "Downtempo", m::peaux, -1, 3, 5, "...4..5....4..5.", "...4..5...4.4.5." },
    { "Downtempo", m::peaux, m::tomBasse, 1, 5, "..........5.....", nullptr },
    { "Downtempo", m::peaux, m::conga, 1, 5, "...5..4....5.44.", nullptr },
    { "Downtempo", m::rimshot, -1, 1, 5, "....6.......6...", nullptr },
    { "Downtempo", m::backbeat, -1, 1, 5, "....7.......7...", nullptr },

    // ---- Techno : quatre temps au kick, tout tourne autour du contretemps
    { "Techno", m::grain, -1, 1, 2, "..5...5...5...5.", nullptr },
    { "Techno", m::grain, -1, 3, 5, "3.5.3.5.3.5.3.5.", "353535353535353r" },
    { "Techno", m::grain, m::tambourin, 1, 5, "....7.......7...", nullptr },
    { "Techno", m::timeline, -1, 1, 3, "...5......5.....", nullptr },
    { "Techno", m::timeline, -1, 4, 5, "...5..5...5..5..", nullptr },
    { "Techno", m::timeline, m::triangle, 1, 5, "..5...5...5...5.", nullptr },
    { "Techno", m::peaux, -1, 1, 2, "...........5....", nullptr },
    { "Techno", m::peaux, -1, 3, 5, "...5.......5..5.", "...5...5...5..5." },
    { "Techno", m::peaux, m::tomBasse, 1, 5, "......5.......5.", nullptr },
    { "Techno", m::peaux, m::conga, 1, 5, "..5..5....5..5..", nullptr },
    { "Techno", m::rimshot, -1, 1, 3, ".......4.......4", nullptr },
    { "Techno", m::rimshot, -1, 4, 5, "...4...4..4....4", nullptr },
    { "Techno", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },
    { "Dub techno", m::grain, -1, 1, 5, "..4...4...4...4.", "..4...4...4..34." },
    { "Dub techno", m::peaux, -1, 1, 5, "......4.........", "......4.....4..." },
    { "Dub techno", m::rimshot, -1, 1, 5, "...4......4.....", nullptr },

    // ---- Trance / Psy : quatre temps, doubles croches qui roulent (Psydub : caisse sur le 3)
    { "Trance / Psy", m::grain, -1, 1, 2, "..6...6...6...6.", nullptr },
    { "Trance / Psy", m::grain, -1, 3, 5, "3636363636363636", nullptr },
    { "Trance / Psy", m::grain, m::tambourin, 1, 5, "....7.......7...", nullptr },
    { "Trance / Psy", m::timeline, -1, 1, 5, "..5..5..5..5..5.", nullptr },
    { "Trance / Psy", m::peaux, -1, 1, 3, "..............5.", "...........5..5." },
    { "Trance / Psy", m::peaux, -1, 4, 5, "......5.......55", "...5..5....5..55" },
    { "Trance / Psy", m::rimshot, -1, 1, 5, ".......4.......4", nullptr },
    { "Trance / Psy", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },
    { "Psydub", m::grain, -1, 1, 5, "..4...4...4...4.", "..4...4...4..r4." },
    { "Psydub", m::timeline, -1, 1, 5, "...5......5.....", nullptr },
    { "Psydub", m::peaux, -1, 1, 5, "......4.......4.", "......4...4...4." },
    { "Psydub", m::rimshot, -1, 1, 5, "......4.......5.", nullptr },
    { "Psydub", m::backbeat, -1, 1, 5, "........8.......", nullptr },

    // ---- House / Garage : quatre temps, clap sur 2 et 4, percus qui dansent autour du contretemps
    { "House / Garage", m::grain, -1, 1, 2, "..5...5...5...5.", nullptr },
    { "House / Garage", m::grain, -1, 3, 5, "3.5.3.5.3.5.3.5.", "3.5.3.5.3.5.335." },
    { "House / Garage", m::grain, m::tambourin, 1, 5, "..5...5...5...5.", "..5...5...5..55." },
    { "House / Garage", m::timeline, -1, 1, 5, "...5..5...5.....", "...5..5...5..5.." },
    { "House / Garage", m::timeline, m::cloche, 1, 5, "..5..5....5...5.", nullptr },
    { "House / Garage", m::timeline, m::triangle, 1, 5, "..4...4...4...4.", nullptr },
    { "House / Garage", m::peaux, -1, 1, 2, "...........5....", nullptr },
    { "House / Garage", m::peaux, -1, 3, 5, "...5..5....5....", "...5..5....5..5." },
    { "House / Garage", m::peaux, m::conga, 1, 5, "..5..5....5..54.", "..5..5..4.5..54." },
    { "House / Garage", m::rimshot, -1, 1, 5, "...4......4.....", "...4......4...4." },
    { "House / Garage", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },
    { "UK garage", m::grain, -1, 1, 5, "..5..35...5..35.", nullptr },
    { "UK garage", m::peaux, -1, 1, 5, "......5.......5.", "......5....5..5." },
    { "UK garage", m::rimshot, -1, 1, 5, "...4.......4..4.", nullptr },
    { "UK bass", m::peaux, -1, 1, 5, "......5...5.....", "......5...5...5." },

    // ---- Hip-hop : caisse sur 2 et 4, en arriere, des trous
    { "Hip-hop", m::grain, -1, 1, 3, "..4...4...4...4.", nullptr },
    { "Hip-hop", m::grain, -1, 4, 5, "3.4.3.4.3.4.3.4.", nullptr },
    { "Hip-hop", m::grain, m::tambourin, 1, 5, "....6.......6...", nullptr },
    { "Hip-hop", m::timeline, -1, 1, 5, "......5.......5.", "......5.....5..." },
    { "Hip-hop", m::peaux, -1, 1, 3, "...........4....", nullptr },
    { "Hip-hop", m::peaux, -1, 4, 5, "......4....4..5.", nullptr },
    { "Hip-hop", m::rimshot, -1, 1, 5, ".......4.......4", nullptr },
    { "Hip-hop", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },

    // ---- Trap / Drill : caisse sur le 3 (Drill UK : decalee), le reste rare et sec
    { "Trap / Drill", m::grain, -1, 1, 3, "....5.......5...", nullptr },
    { "Trap / Drill", m::grain, -1, 4, 5, "..5...5...5..r5.", nullptr },
    { "Trap / Drill", m::timeline, -1, 1, 5, "...5......5.....", nullptr },
    { "Trap / Drill", m::peaux, -1, 1, 3, "..............5.", nullptr },
    { "Trap / Drill", m::peaux, -1, 4, 5, "......5.....5.56", nullptr },
    { "Trap / Drill", m::rimshot, -1, 1, 5, "......4.......4.", nullptr },
    { "Trap / Drill", m::backbeat, -1, 1, 5, "........8.......", nullptr },
    { "Drill UK", m::backbeat, -1, 1, 5, ".......8......8.", nullptr },
    { "Drill UK", m::peaux, -1, 1, 5, "...5......5.....", "...5......5...5." },

    // ---- Syncopes : afro house, amapiano, afrobeat, dembow, reggae
    { "Syncopes", m::grain, -1, 1, 2, "..5...5...5...5.", nullptr },
    { "Syncopes", m::grain, -1, 3, 5, "3.5.3.5.3.5.3.5.", "353535353.5.3.5." },
    { "Syncopes", m::grain, m::tambourin, 1, 5, "..5...5...5...5.", nullptr },
    { "Syncopes", m::timeline, -1, 1, 5, "6..6..6...6.6...", nullptr },
    { "Syncopes", m::timeline, m::cloche, 1, 5, "6.5.6.56.5.6.56.", "6.5.6.56.5.65.6." },
    { "Syncopes", m::timeline, m::triangle, 1, 5, "..4...4...4...4.", nullptr },
    { "Syncopes", m::peaux, -1, 1, 2, "...5......5.....", nullptr },
    { "Syncopes", m::peaux, -1, 3, 5, "...5..5...5..5.5", "...5..5...5.55.5" },
    { "Syncopes", m::peaux, m::conga, 1, 5, "..5..5.4..5..5.4", nullptr },
    { "Syncopes", m::peaux, m::tomBasse, 1, 5, "......5.......5.", nullptr },
    { "Syncopes", m::rimshot, -1, 1, 5, "...4..4....4..4.", nullptr },
    { "Syncopes", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },
    { "Amapiano", m::peaux, -1, 1, 5, "......5...5.....", "......5...5...55" },
    { "Amapiano", m::backbeat, -1, 1, 5, "......8.......8.", nullptr },
    { "Afro house", m::backbeat, -1, 1, 5, "......8.......8.", nullptr },
    // ---- Tribal (28/12) : les peaux portent le rythme, chaque style a son dialogue de tambours
    { "Tribal", m::grain, -1, 1, 5, "3.5.3.5.3.5.3.5.", nullptr },
    { "Tribal", m::timeline, -1, 1, 5, "6.6.66.6.6.66.6.", nullptr },
    { "Tribal", m::peaux, -1, 1, 2, "......5.......5.", nullptr },
    { "Tribal", m::peaux, -1, 3, 5, "..5...55..5...55", nullptr },
    { "Tribal", m::rimshot, -1, 3, 5, "....4.......4...", nullptr },
    { "Tribal", m::backbeat, -1, 3, 5, "....6.......6...", nullptr },
    { "Djembé", m::peaux, m::tom, 1, 2, "......6.......6.", nullptr },
    { "Djembé", m::peaux, m::tom, 3, 5, "....66......66..", "....66....6.66.." },
    { "Djembé", m::peaux, m::peau, 2, 5, "7..5......7.5...", "7..5......7.5.5." },
    { "Taïko", m::grain, -1, 1, 5, "....3.......3...", nullptr },
    { "Taïko", m::peaux, m::tom, 1, 2, "............6...", nullptr },
    { "Taïko", m::peaux, m::tom, 3, 5, "8..8..8.8...8...", "8..8..8.8.8.8.88" },
    { "Taïko", m::peaux, m::peau, 2, 5, "......5.......55", "..55..5...55..55" },
    { "Taïko", m::rimshot, -1, 2, 5, "..5...5...5...5.", nullptr },
    { "Chamane", m::peaux, m::tom, 2, 5, "......5.......5.", "......5...5...5." },
    { "Chamane", m::peaux, m::peau, 2, 5, "7...............", "7.........5....." },
    { "Chamane", m::rimshot, -1, 1, 5, "..............4.", nullptr },
    { "Derbouka", m::peaux, m::tom, 2, 5, "7.......7.......", "7.......7..5...." },
    { "Derbouka", m::peaux, m::peau, 2, 5, "...4.4.....4.4.4", "...4.4...4.4.444" },
    { "Derbouka", m::rimshot, -1, 3, 5, "..5...5.....5...", nullptr },
    { "Tribal techno", m::peaux, m::tom, 1, 2, "..........6..6..", nullptr },
    { "Tribal techno", m::peaux, m::tom, 3, 5, "...6..6...6..6..", "...6..6...6..6.6" },
    { "Tribal techno", m::peaux, m::peau, 2, 5, "6.....5..6......", "6.....5..6....5." },
    { "Tribal techno", m::rimshot, -1, 2, 5, "...4..4....4..4.", nullptr },
    { "Batucada", m::peaux, m::tom, 2, 5, "7.......7.......", "7.......7.....6." },
    { "Batucada", m::peaux, m::peau, 3, 5, "..6..6..6..6..6.", "..6..6..6..6.66." },
    { "Batucada", m::rimshot, -1, 2, 5, "6..6..6...6.6...", nullptr },
    { "Drill UK", m::rimshot, -1, 1, 5, "......4.....4...", nullptr },
    { "Dembow", m::backbeat, -1, 1, 5, "...8..8....8..8.", nullptr },
    { "Reggae one drop", m::grain, -1, 1, 5, "..4...4...4...4.", nullptr },
    { "Reggae one drop", m::timeline, -1, 1, 5, "....5.......5...", nullptr },
    { "Reggae one drop", m::peaux, -1, 1, 5, "..............5.", "...........5..5." },
    { "Reggae one drop", m::rimshot, -1, 1, 5, "........7.......", nullptr },
    { "Reggae one drop", m::backbeat, -1, 1, 5, "........8.......", nullptr },

    // ---- Funk / Soul, Rock / Metal : caisse sur 2 et 4, des percus qui servent le groove
    { "Funk / Soul", m::grain, -1, 1, 5, "3.5.3.5.3.5.3.5.", "3.5.3.5.3.5.3355" },
    { "Funk / Soul", m::grain, m::tambourin, 1, 5, "....7.......7...", "....7.......7.5." },
    { "Funk / Soul", m::timeline, -1, 1, 5, "6..6..6...6..6..", nullptr },
    { "Funk / Soul", m::peaux, -1, 1, 5, "...5......5..5..", "...5..5...5..5.5" },
    { "Funk / Soul", m::rimshot, -1, 1, 5, "...4......4.....", nullptr },
    { "Funk / Soul", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },
    { "Rock / Métal", m::grain, -1, 1, 5, "..5...5...5...5.", nullptr },
    { "Rock / Métal", m::grain, m::tambourin, 1, 5, "....7.......7...", nullptr },
    { "Rock / Métal", m::timeline, -1, 1, 5, "6...6...6...6...", nullptr },
    { "Rock / Métal", m::peaux, -1, 1, 3, "..............55", nullptr },
    { "Rock / Métal", m::peaux, -1, 4, 5, "............5566", nullptr },
    { "Rock / Métal", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },

    // ---- 0.34 : nouveaux styles (en fin de liste, les rangs des autres ne bougent pas)
    // Deep dubstep : massif et lent, presque rien autour de la caisse sur le 3
    { "Deep dubstep", m::grain, -1, 1, 3, "......4.......4.", nullptr },
    { "Deep dubstep", m::grain, -1, 4, 5, "..4...4...4...4.", nullptr },
    { "Deep dubstep", m::timeline, -1, 1, 5, "...5..........5.", "...5......5....." },
    { "Deep dubstep", m::peaux, -1, 1, 3, "......5.........", "......5.......5." },
    { "Deep dubstep", m::peaux, -1, 4, 5, "......5...5...5.", "...5..5...5..55." },
    { "Deep dubstep", m::peaux, m::peau, 1, 5, "7.........5.....", nullptr },
    { "Deep dubstep", m::rimshot, -1, 1, 5, "......4.........", "......4.......4." },
    { "Deep dubstep", m::backbeat, -1, 1, 5, "........8.......", nullptr },
    // Trip-hop : lourd, en arriere, la bande
    { "Trip-hop", m::grain, -1, 1, 5, "..4...4...4...4.", "..4...4...4..34." },
    { "Trip-hop", m::grain, m::tambourin, 1, 5, "....6.......6...", nullptr },
    { "Trip-hop", m::timeline, -1, 1, 5, "......5.......5.", nullptr },
    { "Trip-hop", m::peaux, -1, 1, 3, "...........4....", nullptr },
    { "Trip-hop", m::peaux, -1, 4, 5, "......4....4..5.", nullptr },
    { "Trip-hop", m::rimshot, -1, 1, 5, "....6.......6...", nullptr },
    { "Trip-hop", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },
    // Electro : 808, cloche et clap, toms qui repondent
    { "Électro", m::grain, -1, 1, 5, "3535353535353535", nullptr },
    { "Électro", m::timeline, -1, 1, 5, "..5...5...5..5..", "..5..5..5.5..5.." },
    { "Électro", m::peaux, -1, 1, 3, "...........5.5..", nullptr },
    { "Électro", m::peaux, -1, 4, 5, "......5....5.5.5", nullptr },
    { "Électro", m::rimshot, -1, 1, 5, "...4.......4....", nullptr },
    { "Électro", m::backbeat, -1, 1, 5, "....9.......9...", nullptr },
    // IDM / Glitch : casse, eclats courts, jamais deux mesures pareilles (A et B differents)
    { "IDM / Glitch", m::grain, -1, 1, 5, "35..35.535..3.55", "3..53.35..353.5." },
    { "IDM / Glitch", m::timeline, -1, 1, 5, "..4.......4.....", "......4....4..4." },
    { "IDM / Glitch", m::peaux, -1, 1, 5, ".5..5....5...5..", "..5...5.5....5.5" },
    { "IDM / Glitch", m::rimshot, -1, 1, 5, ".4.......4......", "....4.....4...4." },
    { "IDM / Glitch", m::backbeat, -1, 1, 5, "......8.....8...", "....8.....8...8." },
};

/** La ligne qui ecrit ce son pour ce style, ou nullptr (le metier joue sa partie generique).
    Plus precise d'abord : le nom du style avant la famille, le son avant le metier. Parmi les egales, la graine choisit. */
inline const Ecriture* trouver (const char* nom, const char* famille, int metier, int son, int intensite, double alea) noexcept
{
    const Ecriture* meilleures[8] {};
    int nb = 0, rang = -1;
    for (const auto& l : table)
    {
        if (l.metier != metier || intensite < l.iMin || intensite > l.iMax)
            continue;
        const bool parNom = std::strcmp (l.style, nom) == 0;
        if (! parNom && std::strcmp (l.style, famille) != 0)
            continue;
        if (l.son >= 0 && l.son != son)
            continue;
        const int r = (parNom ? 2 : 0) + (l.son >= 0 ? 1 : 0);
        if (r > rang)
        {
            rang = r;
            nb = 0;
        }
        if (r == rang && nb < 8)
            meilleures[nb++] = &l;
    }
    if (nb == 0)
        return nullptr;
    const int i = static_cast<int> (alea * nb);
    return meilleures[i < nb ? i : nb - 1];
}
} // namespace dds::ecritures
