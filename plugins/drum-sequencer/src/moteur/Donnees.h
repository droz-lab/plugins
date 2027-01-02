// Fichier genere par outils/donnees_cpp.py a partir de donnees/styles.json : ne pas modifier a la main.
#pragma once
#include "Types.h"

namespace dds::donnees
{
inline constexpr PisteBase pistesBase[12] = {
    { "Kick", "kick", 36, 112, 'K' },
    { "Ghost kick", "kick", 35, 45, 'K' },
    { "Snare", "snare", 38, 104, 'K' },
    { "Ghost snare", "snare", 40, 38, 'K' },
    { "Closed hat", "ch", 42, 96, 'H' },
    { "Closed hat 2", "ch2", 44, 80, 'H' },
    { "Open hat", "oh", 46, 90, 'H' },
    { "Ride", "ride", 51, 84, 'H' },
    { "Shaker", "shk", 70, 78, 'P' },
    { "Clap", "clap", 39, 88, 'P' },
    { "Conga", "conga", 63, 86, 'P' },
    { "Cowbell", "bell", 56, 76, 'P' },
};

inline constexpr Groove s0_grooves[] = {
    { "Aéré", 1, { "x.........x.....", nullptr, "........x.......", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, "........9.......", nullptr, nullptr, nullptr } },
    { "Lent", 1, { "x......x..x.....", nullptr, "........x.......", nullptr, "9.6.9.6.9.6.9.6.", nullptr, nullptr, nullptr, "........9.......", nullptr, nullptr, "..............6." } },
    { "Rebond", 2, { "x.....x..x......", nullptr, "........x.......", nullptr, "9.5.9.559.5.9.5.", nullptr, "..............7.", nullptr, "........9.......", "...5..........5.", nullptr, nullptr } },
    { "Bounce", 2, { "x..x......x..x..", nullptr, "........x.......", "...............3", "9.5.9.5r9.5.9.5.", nullptr, nullptr, nullptr, "........9.......", nullptr, "..........6.....", nullptr } },
    { "Roulant", 3, { "x......x..x.....", nullptr, "........x.......", nullptr, "956595r59565956r", nullptr, "......6.......7.", nullptr, "........9......5", "...5......5.....", nullptr, nullptr } },
    { "Roulant 2", 3, { "x.....x...x..x..", nullptr, "........x.......", ".......3........", "9.5.9.5q9.5.9.5r", nullptr, nullptr, nullptr, "........9.......", nullptr, "...6.......6....", nullptr } },
    { "Triolets", 4, { "x......x.x....x.", nullptr, "........x.......", ".............3..", "9.5.t.t.9.5.t.t.", nullptr, "..............7.", nullptr, "........9.......", nullptr, "..........6...6.", nullptr } },
    { "Triolets 2", 4, { "x.x....x..x.....", nullptr, "........x......x", nullptr, "9595t.959595t.95", nullptr, "......6.......6.", nullptr, "........9......9", "...5......5..5..", nullptr, "..............6." } },
    { "Chargé", 5, { "x.x...x..x.x..x.", nullptr, "........x.......", "...3.......3.3..", "9595959q9595t.T.", nullptr, "......6.......7.", nullptr, "........9......5", "...5..5...5..5..", ".....6.....6....", "..............6." } },
    { "Rafales", 5, { "x......xx.x...x.", nullptr, "........x.....x.", ".....3.....3...3", "T.95t.95T.95t.qq", nullptr, "..............7.", nullptr, "........9.....8.", nullptr, "...6......6.....", nullptr } },
};
inline constexpr const char* s0_c_g[] = { ".......3.....3..", "...........3...3" };
inline constexpr const char* s0_c_h[] = { "9595959595959t.5", "9.5.9.5q9.5.9.T.", "9.5.t.t.9.5.9.5r", "9595959r95959595" };
inline constexpr const char* s0_c_o[] = { "..............7.", "......6.......7." };
inline constexpr const char* s0_c_p1[] = { "........9.......", "........9......5" };
inline constexpr const char* s0_c_p2[] = { "...5......5.....", "......5.....5..." };
inline constexpr const char* s0_c_p3[] = { "..........6.....", "...6.......6..6." };
inline constexpr const char* s0_c_p4[] = { "................", "..............6." };
inline constexpr KickSnare s0_ks[] = { { "x......x..x.....", "........x......." }, { "x.....x..x....x.", "........x......." } };
inline constexpr Groove s1_grooves[] = {
    { "Squelette", 1, { "x.....x...x.....", nullptr, ".......x......x.", nullptr, "9..7..8.9..7..8.", nullptr, nullptr, nullptr, nullptr, ".......9......8.", nullptr, "9..............." } },
    { "Glisse", 2, { "x.....x..x......", nullptr, ".......x......x.", nullptr, "9..7..8.9..7..8r", nullptr, nullptr, nullptr, "..5.4..5..5.4..5", ".......9......8.", nullptr, "9..............." } },
    { "Sombre", 2, { "x.....x....x....", nullptr, ".......x......x.", "...3............", "9..7..t.9..7..8.", nullptr, nullptr, nullptr, nullptr, ".......9......8.", nullptr, nullptr } },
    { "Marche", 3, { "x.x...x...x.....", nullptr, ".......x......x.", "...3......3.....", "9..7.r8.9..7..t.", nullptr, nullptr, nullptr, "..4..5.5..4..5.5", ".......9......8.", ".....6.......6..", nullptr } },
    { "Tendu", 3, { "x.....x..x...x..", nullptr, ".......x......x.", "...3......3.....", "9..7..8.9..R..8.", nullptr, "..............6.", nullptr, nullptr, ".......9......8.", "..6.......6.....", "9.......6......." } },
    { "Triolets", 4, { "x.....x...x..x..", nullptr, ".......x......x.", "...3......3.....", "9..7..8.t.t.9..8", nullptr, nullptr, nullptr, "..5.4..5..5.4..5", ".......9......8.", ".....6.......6..", nullptr } },
    { "Pressé", 4, { "x.....x.x..x....", nullptr, ".......x......x.", "...3..3...3.....", "9..7..t.9..7.rt.", nullptr, "......5.......6.", nullptr, "..5.4..5..5.4..5", ".......9......8.", ".....6.......6..", nullptr } },
    { "Assaut", 5, { "x.x...x..x.x.x..", nullptr, ".......x......x.", "..3..3....3..3.3", "9r.7.r8.9..R.r8q", nullptr, "......5.......6.", nullptr, "..5.4.55..5.4.55", ".......9......8.", "..6..6....6..6..", "9.......6......." } },
};
inline constexpr const char* s1_c_g[] = { "...3......3.....", "...3......3....." };
inline constexpr const char* s1_c_h[] = { "9..7..8.9..7..8.", "9..7..t.9..7..8r", "9..7..8.9..R..8.", "9..7.r8.9..7..t." };
inline constexpr const char* s1_c_o[] = { "..............6.", "......5.......6." };
inline constexpr const char* s1_c_p1[] = { "..5.4..5..5.4..5", "..4..5.5..4..5.5" };
inline constexpr const char* s1_c_p2[] = { ".......9......8." };
inline constexpr const char* s1_c_p3[] = { ".....6.......6..", "..6.......6....." };
inline constexpr const char* s1_c_p4[] = { "9...............", "9.......6......." };
inline constexpr KickSnare s1_ks[] = { { "x.....x...x.....", ".......x......x." }, { "x.....x..x......", ".......x......x." } };
inline constexpr Groove s2_grooves[] = {
    { "Nu", 1, { "x.........x.....", nullptr, "........x.......", nullptr, "9...9...9...9...", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "9..6..9........." } },
    { "Memphis", 1, { "x.....x...x.....", nullptr, "........x.......", nullptr, "9.7.9.7.9.7.9.7.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Cloche", 2, { "x.........x..x..", nullptr, "........x.......", nullptr, "9.7.9.7.9.7.9.7.", nullptr, nullptr, nullptr, "........9.......", nullptr, nullptr, "9..7..9...7.9..." } },
    { "Drift", 2, { "x..x......x.....", nullptr, "........x.......", nullptr, "9797979797979797", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "9..9..9..9..9.9." } },
    { "Roulé", 3, { "x.....x...x..x..", nullptr, "........x.......", ".............3..", "9.7.9.7.9.7.9qq.", nullptr, nullptr, nullptr, "........9.......", nullptr, nullptr, "9..7..9...7.9.7." } },
    { "Sombre", 3, { "x..x..x...x.....", nullptr, "........x.......", nullptr, "9797979r97979797", nullptr, "..............7.", nullptr, nullptr, "...5......5.....", nullptr, "9..7..9...7....." } },
    { "Brutal", 4, { "x..x..x...x..x..", nullptr, "........x.....x.", "......3......3..", "9797t.979797t.97", nullptr, nullptr, nullptr, nullptr, nullptr, "3535353535353535", "9.79..9.7.9..7.9" } },
    { "Sommet", 5, { "x.xx..x...x.xx..", nullptr, "........x.......", "...3...3.....3..", "9r97T.979r97T.97", nullptr, "..............7.", nullptr, "........9.....9.", nullptr, "3535353535353535", "9.79.79.9.79.7.9" } },
};
inline constexpr const char* s2_c_h[] = { "9.7.9.7.9.7.9.7.", "9.7.9.7.9.7.9qq.", "9797979797979r97" };
inline constexpr const char* s2_c_o[] = { "..............6." };
inline constexpr const char* s2_c_p1[] = { "....9.......9..." };
inline constexpr const char* s2_c_p2[] = { "..........5.....", "......5.....5..." };
inline constexpr const char* s2_c_p3[] = { "5353535353535353", "..5...5...5...5." };
inline constexpr const char* s2_c_p4[] = { "9...8..9...8..9.", "9..8..9.8..9..8.", "9.8.9.8.9.8.9..8" };
inline constexpr KickSnare s2_ks[] = { { "x.....x...x.....", "....x.......x..." }, { "x.x...x...x.....", "....x.......x..." } };
inline constexpr Groove s3_grooves[] = {
    { "Basique", 1, { "x.......x.x.....", nullptr, "....x.......x...", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Classique", 2, { "x......xx.......", nullptr, "....x.......x...", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "....7.......7..." } },
    { "Ghostée", 2, { "x.......x.x.....", nullptr, "....x.......x...", ".......3......3.", "9.4.9.4.9.4.9.6.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Swing", 3, { "x..x....x.x.....", nullptr, "....x.......x...", "..3....3..3.....", "9.5.9.5.9.5.9.55", nullptr, "..............6.", nullptr, nullptr, "....7.......7...", nullptr, nullptr } },
    { "Rebond", 3, { "x......x..x..x..", nullptr, "....x.......x..x", ".......3........", "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "....7.......7..4" } },
    { "Chargé", 4, { "x..x...xx.x.....", nullptr, "....x.......x...", "..3....3..3...3.", "9.559.5.9.559.5.", nullptr, nullptr, nullptr, "..3...3...3...3.", nullptr, "..........5.....", "....7.......7..." } },
    { "Dense", 5, { "x..x..x.x.x..x..", nullptr, "....x.......x..x", "..3..3.3..3...3.", "9.559.559.559.55", nullptr, "......5.......6.", nullptr, "3434343434343434", nullptr, "...5......5.....", "....7.......7..4" } },
};
inline constexpr const char* s3_c_g[] = { ".......3......3.", "..3....3..3....." };
inline constexpr const char* s3_c_h[] = { "9.5.9.5.9.5.9.5.", "9.4.9.4.9.4.9.6.", "9.5.9.5.9.5.9.55" };
inline constexpr const char* s3_c_o[] = { "................", "..............6." };
inline constexpr const char* s3_c_p1[] = { "................", "..3...3...3...3." };
inline constexpr const char* s3_c_p2[] = { "....7.......7...", "................" };
inline constexpr const char* s3_c_p3[] = { "..........5.....", "......5........." };
inline constexpr const char* s3_c_p4[] = { "....7.......7...", "....7.......7..4" };
inline constexpr KickSnare s3_ks[] = { { "x.......x.x.....", "....x.......x..." }, { "x......xx.......", "....x.......x..x" } };
inline constexpr Groove s4_grooves[] = {
    { "Poussière", 1, { "x.........x.....", nullptr, "....x.......x...", nullptr, "7.4.7.4.7.4.7.4.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Paresse", 1, { "x......x..x.....", nullptr, "....x.......x...", nullptr, "7...7...7...7...", nullptr, nullptr, nullptr, "..3...3...3...3.", nullptr, nullptr, nullptr } },
    { "Vinyle", 2, { "x......x..x.....", nullptr, "....x.......x...", "..........2.....", "7.4.7.4.7.4.7.4.", nullptr, nullptr, nullptr, "3.3.3.3.3.3.3.3.", nullptr, nullptr, nullptr } },
    { "Balade", 2, { "x.....x...x..x..", nullptr, "....x.......x...", nullptr, "7..47..47..47.4.", nullptr, nullptr, nullptr, nullptr, nullptr, "...........5....", nullptr } },
    { "Jazz", 3, { "x......x..x..x..", nullptr, "....x.......x...", ".......2.....2..", "7.4.7.44.7.4.7.4", nullptr, nullptr, nullptr, nullptr, "............9...", nullptr, "..4...4...4...4." } },
    { "Bande", 3, { "x..x......x.....", nullptr, "....x.......x.x.", "..2.......2.....", "7.4.7.4.7.4.7.47", nullptr, nullptr, nullptr, "3.3.3.3.3.3.3.3.", nullptr, ".....5.....5....", nullptr } },
    { "Soir", 4, { "x......x.xx.....", nullptr, "....x.......x...", "..2...2...2..2..", "7.47.4.47.4.7.4.", nullptr, "..............5.", nullptr, "3333333333333333", nullptr, "...5.......5....", nullptr } },
    { "Dense", 5, { "x..x...x.xx..x..", nullptr, "....x..x....x...", ".2..2.2...2..2.2", "7.47.447.4.47.47", nullptr, "......5.......5.", nullptr, "3333333333333333", "....9.......9...", nullptr, "..4...4...4...4." } },
};
inline constexpr const char* s4_c_g[] = { ".......3......3.", "..3.......3....3" };
inline constexpr const char* s4_c_h[] = { "7.4.7.4.7.4.7.4.", "7..47..47..47.4.", "7.4.7.44.7.4.7.4" };
inline constexpr const char* s4_c_o[] = { "......4.......4.", "................" };
inline constexpr const char* s4_c_p1[] = { "3535353535353535", "..3...3...3...3." };
inline constexpr const char* s4_c_p2[] = { "....6.......6..." };
inline constexpr const char* s4_c_p3[] = { "...4......4.....", ".......4.....4.." };
inline constexpr const char* s4_c_p4[] = { "................", "....5.......5..." };
inline constexpr KickSnare s4_ks[] = { { "x.....x...x.....", "....x.......x..." }, { "x..x......x.....", "....x.......x..." } };
inline constexpr Groove s5_grooves[] = {
    { "Simple", 1, { "x.......x.x.....", nullptr, "....x.......x...", nullptr, "7.5.7.5.7.5.7.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Tête", 2, { "x......x..x.....", nullptr, "....x.......x...", nullptr, "7.5.7.5.7.5.7.5.", nullptr, nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Groove", 3, { "x..x...x..x.....", nullptr, "....x.......x...", ".......3......3.", "7575757575757575", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "..4...4...4...4." } },
    { "Dense", 5, { "x..x...x.xx..x..", nullptr, "....x.......x..x", "..3....3..3...3.", "7575757r75757575", nullptr, "..............6.", nullptr, "3333333333333333", "....9.......9...", "......5.......5.", nullptr } },
};
inline constexpr const char* s5_c_p1[] = { "................", "3434343434343434" };
inline constexpr const char* s5_c_p2[] = { "................", "....6.......6..." };
inline constexpr const char* s5_c_p3[] = { "...5......5.....", "................" };
inline constexpr const char* s5_c_p4[] = { "................", "....6.......6..." };
inline constexpr KickSnare s5_ks[] = { { "x.x.....x.......", "....x.......x..." }, { "x.......x.x.....", "....x.........x." } };
inline constexpr Groove s6_grooves[] = {
    { "Brume", 1, { "x.........x.....", nullptr, "....x.......x...", nullptr, "7.4.7.4.7.4.7.4.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Coton", 1, { "x......x..x.....", nullptr, "....x.......x...", nullptr, "7...7...7...7...", nullptr, nullptr, nullptr, "..3...3...3...3.", nullptr, nullptr, nullptr } },
    { "Fumée", 2, { "x......x..x.....", nullptr, "....x.......x...", "..........3.....", "7.4.7.4.7.4.7.4.", nullptr, nullptr, nullptr, "3.3.3.3.3.3.3.3.", nullptr, "...5......5.....", nullptr } },
    { "Crépuscule", 3, { "x.........x..x..", nullptr, "....x.......x...", ".......3......3.", "7..47.4.7..47.4.", nullptr, "..............5.", nullptr, "3535353535353535", nullptr, nullptr, "......4.......4." } },
    { "Velours", 4, { "x......x..x..x..", nullptr, "....x.......x...", "..3.......3....3", "7.4.7.447.4.7.4.", nullptr, "......5.......5.", nullptr, "3535353535353535", "............5...", "......5.....5..5", nullptr } },
    { "Nuit chaude", 5, { "x..x...x..x..x..", nullptr, "....x.......x..x", ".2..2.2...2..2.2", "7.47.4.47.4.7.47", nullptr, "......5.......5.", nullptr, "3535353535353535", "....5.......5...", "...5......5..5..", "..4.....4.....4." } },
    { "Marche", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..6...6...6...6.", nullptr, "3...3...3...3...", nullptr, nullptr, nullptr } },
    { "Rivage", 2, { "x...x...x...x...", nullptr, "................", nullptr, "5.3.5.3.5.3.5.3.", nullptr, "..6...6...6...6.", nullptr, nullptr, "....6.......6...", "...5......5.....", nullptr } },
    { "Pas lent", 3, { "x...x...x...x...", nullptr, "....x.......x...", ".......3......3.", "5.435.4.5.435.4.", nullptr, "..6...6...6...6.", nullptr, "3535353535353535", nullptr, "...5..5...5.....", nullptr } },
    { "Dune", 4, { "x...x...x...x...", nullptr, "................", nullptr, "5.435.4.5.435.44", nullptr, "..6...6...6...6.", nullptr, "3535353535353535", "....7.......7...", "...5..5...5..5..", "......4.......4." } },
    { "Aube", 5, { "x...x...x...x...", nullptr, "....x.......x...", "..3....3..3....3", "6.446.446.446.44", nullptr, "..7...7...7...7.", nullptr, "3535353535353535", "....6.......6...", "...5..5..5.5..5.", "..4.....4.....4." } },
};
inline constexpr const char* s6_c_g[] = { ".......3......3.", "..3.......3....3" };
inline constexpr const char* s6_c_h[] = { "7.4.7.4.7.4.7.4.", "7..47.4.7..47.4.", "7.4.7.447.4.7.4." };
inline constexpr const char* s6_c_o[] = { "......5.......5.", "..............5." };
inline constexpr const char* s6_c_p1[] = { "3535353535353535", "..3...3...3...3." };
inline constexpr const char* s6_c_p2[] = { "....5.......5...", "............5..." };
inline constexpr const char* s6_c_p3[] = { "...5......5.....", "......5.....5..5" };
inline constexpr const char* s6_c_p4[] = { "......4.......4.", "..4.....4.....4." };
inline constexpr KickSnare s6_ks[] = { { "x......x..x.....", "....x.......x..." }, { "x.........x..x..", "....x.......x..." } };
inline constexpr Groove s7_grooves[] = {
    { "Bois", 1, { "x.......x.x.....", nullptr, "....x.......x...", nullptr, nullptr, nullptr, nullptr, nullptr, "3535353535353535", nullptr, nullptr, nullptr } },
    { "Sentier", 2, { "x.......x.x.....", nullptr, "....x.......x...", nullptr, "6.4.6.4.6.4.6.4.", nullptr, nullptr, nullptr, "..5...5...5...5.", nullptr, "..5....5..5.....", nullptr } },
    { "Mousse", 2, { "x..x......x.....", nullptr, "....x.......x...", ".......3.....3..", "6.4.6.4.6.4.6.4.", nullptr, nullptr, nullptr, nullptr, nullptr, ".5...5....5...5.", nullptr } },
    { "Clairière", 3, { "x..x......x.....", nullptr, "....x.......x...", nullptr, "6.446.4.6.446.4.", nullptr, nullptr, nullptr, "3535353535353535", "....5.......5...", "..5....5..5.....", ".....4.......4.." } },
    { "Ruisseau", 4, { "x......x..x.....", nullptr, "....x.......x...", "...3......3....3", "6.4.6.4r6.4.6.4.", nullptr, nullptr, nullptr, "3535353535353535", "....5.......5..4", "...5.5.....5..5.", "..........4....4" } },
    { "Fête", 5, { "x..x...x..x..x..", nullptr, "....x.......x..x", ".2..2.2...2..2.2", "6.446.446.446.44", nullptr, nullptr, nullptr, "3535353535353535", "....5..4....5..4", ".5.5.5..5.5..5.5", ".....4.......4.." } },
    { "Sabots", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "..5...5...5...5.", nullptr, "...5......5.....", nullptr } },
    { "Ronde", 2, { "x...x...x...x...", nullptr, "................", nullptr, "..5...5...5...5.", nullptr, nullptr, nullptr, "3.533.533.533.53", "....6.......6...", nullptr, nullptr } },
    { "Veillée", 3, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "..6...6...6...6.", nullptr, nullptr, nullptr, "3535353535353535", nullptr, "..5..5..5..5....", "......4.......4." } },
    { "Grange", 4, { "x...x...x...x...", nullptr, "................", nullptr, "5.645.645.645.64", nullptr, nullptr, nullptr, "3535353535353535", "....7.......7..4", "..5..5..5.55..5.", ".....4....4..4.." } },
    { "Bal", 5, { "x...x...x...x...", nullptr, "....x.......x...", "..3....3..3...3.", "5.645.645.645.64", nullptr, nullptr, nullptr, "3535353535353535", "....6..4....6..4", ".55..5..5.55.5..", "...4.....4...4.." } },
};
inline constexpr const char* s7_c_g[] = { ".......3.....3..", "...3......3....3" };
inline constexpr const char* s7_c_h[] = { "6.4.6.4.6.4.6.4.", "6.446.4.6.446.4.", "6.4.6.4r6.4.6.4." };
inline constexpr const char* s7_c_p1[] = { "3535353535353535", "3.3.3.3.3.3.3.3.", "..5...5...5...5." };
inline constexpr const char* s7_c_p2[] = { "....5.......5...", "....5.......5..4" };
inline constexpr const char* s7_c_p3[] = { "..5....5..5.....", ".5...5....5...5.", "...5.5.....5..5." };
inline constexpr const char* s7_c_p4[] = { ".....4.......4..", "..........4....4" };
inline constexpr KickSnare s7_ks[] = { { "x.......x.x.....", "....x.......x..." }, { "x..x......x.....", "....x.......x..." } };
inline constexpr Groove s8_grooves[] = {
    { "Nu", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, nullptr, "....8.......8...", nullptr, nullptr } },
    { "Doux", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..9...9...9...9.", nullptr, "3.3.3.3.3.3.3.3.", "....9.......9...", nullptr, nullptr } },
    { "Classique", 2, { "x...x...x...x...", nullptr, "................", nullptr, "64.464.464.464.4", nullptr, "..9...9...9...9.", nullptr, "3637363736373637", "....9.......9...", nullptr, nullptr } },
    { "Shuffle", 2, { "x...x...x...x...", nullptr, "................", nullptr, "6..46..46..46..4", nullptr, "..9...9...9...9.", nullptr, "3637363736373637", "....9.......9...", nullptr, ".6.......6......" } },
    { "Roulant", 3, { "x...x...x...x...", nullptr, "................", nullptr, "64.464.464.464.4", nullptr, "..9...9...9...9.", nullptr, "3637363736373637", "....9.......9..4", "..6.....6.6.....", ".6.......6......" } },
    { "Syncopé", 3, { "x...x...x...x...", nullptr, "................", nullptr, "...5...5...5...5", nullptr, "..9...9...9...9.", nullptr, "3637363736373637", "....9.......9...", "..6...6...6...5.", nullptr } },
    { "Percus", 4, { "x...x...x...x...", nullptr, "................", nullptr, "64.464.464.464.4", nullptr, "..9...9...9...9.", nullptr, "4594459444594459", "....9..4....9...", "..6..5..6.6...5.", ".6..5....6...5.." } },
    { "Disco", 4, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "65.565.565.565.5", nullptr, "..9...9...9...9.", nullptr, "..4...4...4...4.", "....9.......9...", nullptr, "..........6....." } },
    { "Sommet", 5, { "x...x...x...x...", nullptr, "....x.......x...", "..............3.", "65.565.565.565.5", nullptr, "..9...9...9...9.", nullptr, "4594459444594459", "....9..4....9.44", "..6..5..6.6..55.", ".6..5..6.6...5.." } },
    { "Sommet 2", 5, { "x...x...x...x...", nullptr, "....x.......x..x", nullptr, "65.565.565.565.5", nullptr, "..9...9...9...9.", nullptr, "4594459444594459", "....9..4....9...", "..6...6...6...66", ".6.6.....6.6...." } },
};
inline constexpr const char* s8_c_h[] = { "64.464.464.464.4", "...5...5...5...5", "6..46..46..46..4" };
inline constexpr const char* s8_c_o[] = { "..9...9...9...9.", "..9...9...9...8." };
inline constexpr const char* s8_c_p1[] = { "3637363736373637", "3536353635363536" };
inline constexpr const char* s8_c_p2[] = { "....9.......9...", "....9.......9..4" };
inline constexpr const char* s8_c_p3[] = { "..6.....6.6.....", "..6...6...6...5." };
inline constexpr const char* s8_c_p4[] = { ".6.......6......", ".6..5....6...5.." };
inline constexpr KickSnare s8_ks[] = { { "x...x...x...x...", "....x.......x..." }, { "x...x...x...x..x", "....x.......x..." } };
inline constexpr Groove s9_grooves[] = {
    { "Feutré", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Velours", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..6...6...6...6.", nullptr, "3.3.3.3.3.3.3.3.", "....9.......9...", nullptr, nullptr } },
    { "Chaloupé", 2, { "x...x...x...x...", nullptr, "................", nullptr, "...4...4...4...4", nullptr, "..7...7...7...7.", nullptr, "3637363736373637", "....9.......9...", nullptr, "......5.....5..." } },
    { "Conga", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..9...9...9...9.", nullptr, "3.3.3.3.3.3.3.3.", "....9.......9...", nullptr, "..5..5....5..5.." } },
    { "Nuit", 3, { "x...x...x...x...", nullptr, "................", nullptr, ".3.3.3.3.3.3.3.3", nullptr, "..7...7...7...7.", nullptr, "3637363736373637", "....9.......9...", "...5.....5..5...", "..5..5....5..5.." } },
    { "Rim", 3, { "x...x...x...x...", nullptr, "................", nullptr, "...4...4...4...4", nullptr, "..9...9...9...9.", nullptr, "3637363736373637", "....9.......9..4", ".5..5..5.5..5...", nullptr } },
    { "Profond", 4, { "x...x...x...x...", "..........3.....", "................", nullptr, ".3.3.3.3.3.3.3.3", nullptr, "..7...7...7...7.", nullptr, "3637363736373637", "....9.......9...", "...5..5..5...5..", "..5..5..5.5..5.." } },
    { "Sommet", 5, { "x...x...x...x...", "...3.......3....", "................", nullptr, "4343434343434343", nullptr, "..9...9...9...9.", nullptr, "3637363736373637", "....9..4....9..4", ".5..5..5.5..5.5.", "..5..56...5..56." } },
    { "Feutré", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "......6.......6.", nullptr, nullptr, "....7.......7...", nullptr, nullptr } },
    { "Salon", 2, { "x...x...x...x...", nullptr, "................", nullptr, "...5...5...5...5", nullptr, nullptr, nullptr, nullptr, "....7.......7...", nullptr, "......5..5......" } },
    { "Chaloupé", 2, { "x...x...x...x...", nullptr, "................", nullptr, ".3.5.3.5.3.5.3.5", nullptr, "......6.......6.", nullptr, nullptr, nullptr, "...........5....", nullptr } },
    { "Conga", 3, { "x...x...x...x...", nullptr, "................", nullptr, "...5...5...5...5", nullptr, "..6...6...6...6.", nullptr, nullptr, "....7.......7...", nullptr, "..5..56...5..5.." } },
    { "Rim", 3, { "x...x...x...x...", nullptr, "................", nullptr, ".3.5.3.5.3.5.3.5", nullptr, nullptr, nullptr, nullptr, "....7.......7..3", "..5....5..5....5", "......5.......5." } },
    { "Nuit", 4, { "x...x...x...x...", nullptr, "................", nullptr, ".3.5.3.5.3.5.335", nullptr, "..6...7...6...7.", nullptr, nullptr, "....8.......8..4", "..5....5..5....5", "...5..56...5..5." } },
    { "Sueur", 5, { "x...x...x...x...", nullptr, "................", nullptr, ".345.345.345.345", nullptr, "..7...7...7...7.", nullptr, nullptr, "....8..4....8..4", "..5..5.5..5..5.5", "5..5..56.5.5..56" } },
};
inline constexpr const char* s9_c_h[] = { ".3.3.3.3.3.3.3.3", "...4...4...4...4" };
inline constexpr const char* s9_c_o[] = { "..7...7...7...7.", "..7...7...7....." };
inline constexpr const char* s9_c_p1[] = { "3637363736373637", "3536353635363536" };
inline constexpr const char* s9_c_p2[] = { "....8.......8..." };
inline constexpr const char* s9_c_p3[] = { "...5..5....5..5.", "......5.....5..5" };
inline constexpr const char* s9_c_p4[] = { "...6..6....6..6.", "...6...6...6..66", "......6.6.....6.", "..6..6....6..6.." };
inline constexpr KickSnare s9_ks[] = { { "x...x...x...x...", "....x.......x..." }, { "x...x...x...x.x.", "....x.......x..." } };
inline constexpr Groove s10_grooves[] = {
    { "Sable", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..5...5...5...5.", nullptr, "3.3.3.3.3.3.3.3.", "....6.......6...", nullptr, nullptr } },
    { "Racines", 2, { "x...x...x...x...", nullptr, "................", nullptr, "...3...3...3...3", nullptr, nullptr, nullptr, "3637363736373637", "....6.......6...", "...5..5....5....", nullptr } },
    { "Feu de camp", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..5...5...5...5.", nullptr, "3.353.353.353.35", "....6.......6...", nullptr, "..5..5....5....." } },
    { "Désert", 3, { "x...x...x...x...", nullptr, "................", nullptr, ".3.3.3.3.3.3.3.3", nullptr, "..5.......5.....", nullptr, "3637363736373637", "....6.......6..4", "...5..5....5.5..", "..5..5....5....." } },
    { "Cérémonie", 4, { "x...x...x...x...", "..........3.....", "................", nullptr, "...3...3...3...3", nullptr, "..5...5...5...5.", nullptr, "3637363736373637", "....6.......6...", "..5..5....5..5.5", "...5..5...5....." } },
    { "Transe douce", 5, { "x...x...x...x...", "...3.......3....", "................", nullptr, ".3.3.3.3.3.3.3.3", nullptr, "..5...5...5...5.", nullptr, "3536353635363536", "....6..4....6..4", "..5..5.5..5..5.5", ".5..5..5.5..5..." } },
    { "Sable", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5.3.5.3.5.3.5.3.", nullptr, nullptr, nullptr } },
    { "Racines", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5.3.5.3.5.3.5.3.", nullptr, "...6..5....6..5.", nullptr } },
    { "Feu de camp", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "6..56..56..56..5", "9..9..9...9.9..." } },
    { "Désert", 3, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5.355.355.355.35", nullptr, "..65..6...65..6.", "9..9..9...9.9..." } },
    { "Oasis", 3, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5353535353535353", "......6.......6.", "6.56..5.6.56..5.", nullptr } },
    { "Cérémonie", 4, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5.355.355.355.35", "......6.....6...", "6.56.56.6.56.566", "9..9..9...9.9..." } },
    { "Aube rouge", 5, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "......5.......5.", nullptr, "5355535553555355", "...6..6....6..6.", "6565.5656565.566", "9..9..9...9.9..9" } },
};
inline constexpr const char* s10_c_h[] = { "...3...3...3...3", ".3.3.3.3.3.3.3.3" };
inline constexpr const char* s10_c_o[] = { "..5...5...5...5.", "..5.......5....." };
inline constexpr const char* s10_c_p1[] = { "3536353635363536", "3.353.353.353.35" };
inline constexpr const char* s10_c_p2[] = { "....6.......6...", "....6.......6..4" };
inline constexpr const char* s10_c_p3[] = { "...5..5....5.5..", "..5..5....5..5.5", "......5.5.....5." };
inline constexpr const char* s10_c_p4[] = { "..5..5....5.....", "...5..5...5....." };
inline constexpr KickSnare s10_ks[] = { { "x...x...x...x...", "................" }, { "x...x...x...x..x", "................" } };
inline constexpr Groove s11_grooves[] = {
    { "2-step", 1, { "x.........x.....", nullptr, "....x.......x...", nullptr, "6.6.6.6.6.6.6.6.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Shuffle", 2, { "x.........x.....", nullptr, "....x.......x...", nullptr, "6.646.646.646.64", nullptr, nullptr, nullptr, nullptr, "...5......5.....", nullptr, nullptr } },
    { "Skippy", 2, { "x......x..x.....", nullptr, "....x.......x...", nullptr, "6464646464646464", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "....9.......9..." } },
    { "Rims", 3, { "x.........x..x..", nullptr, "....x.......x...", nullptr, "6.646.646.646.64", nullptr, nullptr, nullptr, "3636363636363636", "...5..5...5....5", ".....4.......4..", nullptr } },
    { "Speed", 3, { "x..x......x.....", nullptr, "....x.......x...", "..........3.....", "6464646464646464", nullptr, nullptr, nullptr, nullptr, "...5......5..5..", nullptr, "....9.......9..." } },
    { "Basse", 4, { "x......x.x......", nullptr, "....x.......x..x", nullptr, "6.646.646.646.64", nullptr, "..............6.", nullptr, "3636363636363636", "...5..5...5..5..", ".4.......4......", nullptr } },
    { "Sous-sol", 4, { "x.....x...x..x..", nullptr, "....x.......x...", ".......3.......3", "6464646464646464", nullptr, nullptr, nullptr, nullptr, "...5..5...5....5", ".....4..4....4..", "....9.......9..." } },
    { "Sommet", 5, { "x..x...x..x..x..", nullptr, "....x.......x..x", "..3....3...3...3", "6464646r64646464", nullptr, "..............6.", nullptr, "3636363636363636", "...5..5...5..5..", ".4...4..4....4..", "....9.......9..." } },
    { "Droit", 1, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, nullptr, nullptr, "..8...8...8...8.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Quatre", 2, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "5..45..45..45..4", nullptr, "..8...8...8...8.", nullptr, nullptr, "...5......5.....", nullptr, nullptr } },
    { "Speed droit", 3, { "x...x...x...x...", nullptr, "....x.......x...", ".......3......3.", "5.645.645.645.64", nullptr, "..8...8...8...8.", nullptr, nullptr, "...5..5...5.....", nullptr, nullptr } },
    { "Organ", 4, { "x...x...x...x...", nullptr, "....x.......x...", ".......3..3....3", "5.645.645.645.64", nullptr, "..8...8...8...8.", nullptr, "3636363636363636", "...5..5...5..5..", nullptr, "....9.......9..." } },
    { "Bassline", 5, { "x...x...x...x...", nullptr, "....x.......x..x", "..3....3..3.....", "64646464646464r4", nullptr, "..9...9...9...9.", nullptr, "3636363636363636", "...5..5..5.5..5.", ".....4..4....4..", "....9.......9..." } },
};
inline constexpr const char* s11_c_h[] = { "6464646464646464", "6.646.646.646.64" };
inline constexpr const char* s11_c_o[] = { "..............7.", "......6.......7." };
inline constexpr const char* s11_c_p1[] = { "..7...7...7...7." };
inline constexpr const char* s11_c_p2[] = { ".....7....7.....", "...7......7..7.." };
inline constexpr const char* s11_c_p3[] = { "...6......6..6..", ".......6.....6.6" };
inline constexpr const char* s11_c_p4[] = { "....9.......9..." };
inline constexpr KickSnare s11_ks[] = { { "x.........x.....", "....x.......x..." }, { "x......x..x.....", "....x.......x..." } };
inline constexpr Groove s12_grooves[] = {
    { "Sec", 1, { "x.....x...x.....", nullptr, "....x.......x...", nullptr, "7.5.7.5.7.5.7.5.", nullptr, nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Roll", 2, { "x.........x..x..", nullptr, "....x.......x...", nullptr, "7.5.7.5r7.5.7.55", nullptr, nullptr, nullptr, nullptr, "....9.......9...", "...5..5...5..5..", nullptr } },
    { "Sub", 2, { "x.....x.....x...", nullptr, "....x.......x...", nullptr, "7.5.7.5.7.5.7.5.", nullptr, "..........6.....", nullptr, "..4...4...4...4.", "....9.......9...", nullptr, nullptr } },
    { "Cassé", 3, { "x.....x..x......", nullptr, "....x.......x...", nullptr, "7.5.7.5r7.5.7.5.", nullptr, "..............6.", nullptr, nullptr, "....9.......9..5", "......5.....5..5", ".......6........" } },
    { "Tribal", 4, { "x..x..x...x.....", nullptr, "....x.......x...", ".......3......3.", "7.5.7.557.5.7.55", nullptr, nullptr, nullptr, "4545454545454545", "....9.......9...", "...5..5...5..5..", ".......6......5." } },
    { "Pression", 5, { "x..x..x...x..x..", nullptr, "....x.......x...", "..3....3..3...3.", "7r5.7.5r7.5.t.55", nullptr, "..........6.....", nullptr, "4545454545454545", "....9.......9..5", "...5..5...5..5..", ".......6......5." } },
    { "Ligne", 1, { "x...x...x...x...", nullptr, "................", nullptr, "..6...6...6...6.", nullptr, nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Cave", 2, { "x...x...x...x...", nullptr, "................", nullptr, "..7...7...7...7.", nullptr, nullptr, nullptr, nullptr, "....9.......9...", "...5..5...5.....", nullptr } },
    { "Tambour", 3, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "5.755.7.5.755.7.", nullptr, nullptr, nullptr, nullptr, "....9.......9..5", "..5..5..5..5..5.", ".......6........" } },
    { "Percussif", 4, { "x...x...x...x...", nullptr, "................", nullptr, "5.755.7.5.755.75", nullptr, "..........6.....", nullptr, "4545454545454545", "....9.......9...", "5..5..5..5..5.5.", ".......6......5." } },
    { "Hangar", 5, { "x...x...x...x...", nullptr, "....x.......x...", "..3....3..3...3.", "5.755.7r5.755.75", nullptr, "..6.......6.....", nullptr, "4545454545454545", "....9.......9..5", "5..5..5..5.55.5.", ".......6.....65." } },
};
inline constexpr const char* s12_c_h[] = { "7.5.7.5r7.5.7.55", "7.5.7.5.7.5.7.5." };
inline constexpr const char* s12_c_o[] = { "..........6.....", "..............6." };
inline constexpr const char* s12_c_p1[] = { "..4...4...4...4.", "4545454545454545" };
inline constexpr const char* s12_c_p2[] = { "....9.......9..." };
inline constexpr const char* s12_c_p3[] = { "...5..5...5..5..", "......5.....5..5" };
inline constexpr const char* s12_c_p4[] = { ".......6........", ".......6......5." };
inline constexpr KickSnare s12_ks[] = { { "x.....x...x.....", "....x.......x..." }, { "x.........x..x..", "....x.......x..." } };
inline constexpr Groove s13_grooves[] = {
    { "Base", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..8...8...8...8.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Pop", 2, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "6.6.6.6.6.6.6.6.", nullptr, "..8...8...8...8.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Club", 3, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "6464646464646464", nullptr, "..8...8...8...8.", nullptr, "3637363736373637", "....9.......9...", nullptr, nullptr } },
    { "Sommet", 5, { "x...x...x...x...", "...3.......3....", "....x.......x...", nullptr, "6464646464646r64", nullptr, "..8...8...8...8.", nullptr, "3637363736373637", "....9.......9..5", nullptr, "..............5." } },
    { "Radio", 1, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, nullptr, nullptr, "..9...9...9...9.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Pop", 2, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "7...7...7...7...", nullptr, "..9...9...9...9.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Club", 2, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "7.7.7.7.7.7.7.7.", nullptr, nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Podium", 3, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "7.7.7.7.7.7.7.7.", nullptr, "..9...9...9...9.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Refrain", 3, { "x...x...x...x...", nullptr, "....x.......x.x.", nullptr, nullptr, nullptr, "..9...9...9...9.", nullptr, nullptr, "....9.......9...", nullptr, "..............66" } },
    { "Lasers", 4, { "x...x...x...x...", nullptr, "....x.......x.x.", nullptr, "7.7.7.7.7.7.7.77", nullptr, "..9...9...9...9.", nullptr, nullptr, "....9.......9.6.", nullptr, "............6.66" } },
    { "Stade", 5, { "x...x...x...x...", nullptr, "....x..x....x.xx", nullptr, "7.7.7.7.7.7.7777", nullptr, "..9...9...9...9.", nullptr, nullptr, "....9..6....9.66", nullptr, "..........6.6666" } },
};
inline constexpr KickSnare s13_ks[] = { { "x...x...x...x...", "....x.......x..." }, { "x..x....x..x.x..", "....x.......x..." } };
inline constexpr Groove s14_grooves[] = {
    { "Squelette", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..8...8...8...8.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Sec", 1, { "x...x...x...x...", nullptr, "................", nullptr, "..8...8...8...8.", nullptr, nullptr, nullptr, nullptr, "......5.....5..5", nullptr, nullptr } },
    { "Pulsé", 2, { "x...x...x...x...", "...4.......4....", "................", nullptr, nullptr, "4343434343434343", "..8...8...8...8.", nullptr, "....9.......9...", nullptr, nullptr, nullptr } },
    { "Toms", 2, { "x...x...x...x...", nullptr, "................", nullptr, "..8...8...8...8.", "4.434.434.434.43", nullptr, nullptr, "....9.......9...", nullptr, ".5...5...5...5..", nullptr } },
    { "Roulant", 3, { "x...x...x...x...", "...4.......4....", "................", nullptr, "..8...8...8...8.", "4343434343434343", "....7.......4...", nullptr, "....9..3....9.3.", nullptr, ".5...5...5...5..", "...4...4...4...4" } },
    { "Rims", 3, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, "4343434343434343", "..8...8...8...8.", nullptr, "....9.......9...", "..5.....5.5.....", ".5.5...5.5...5..", nullptr } },
    { "Hypnotique", 4, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, "4.434.434.434.43", "..8...8...8...8.", nullptr, "....9.......9...", "..5..5..5..5..5.", ".5..5..5..5..5..", nullptr } },
    { "Moteur", 4, { "x...x...x...x...", "...4.......4...4", "................", nullptr, "..8...8...8...8.", "5454545454545454", "....7.......4...", nullptr, "....9..3....9.3.", "......5.....5..5", ".5...5...5...5..", "...4...4...4...4" } },
    { "Tunnel", 5, { "x...x...x...x...", "...4.......4...4", "................", nullptr, "..8...8...8...8.", "5454545454545454", nullptr, nullptr, "....9..3....9.3.", "..5..5..5..5..5.", ".5.5.5.5.5.5.5.5", "...4...4...4..44" } },
    { "Martèlement", 5, { "x...x...x...x...", "...4...4...4...4", "................", nullptr, nullptr, "5454545454545454", "..8...8...8...8.", nullptr, "....9.4.....9.44", "......5.....5..5", ".5..5..5..5..5..", "..4...4...4...4." } },
};
inline constexpr const char* s14_c_gk[] = { "...4.......4....", "...4.......4...4" };
inline constexpr const char* s14_c_h[] = { "..8...8...8...8." };
inline constexpr const char* s14_c_h2[] = { "4343434343434343", "4.434.434.434.43" };
inline constexpr const char* s14_c_o[] = { "....7.......4...", "....7..........." };
inline constexpr const char* s14_c_p1[] = { "....9..3....9.3.", "....9.......9..3" };
inline constexpr const char* s14_c_p2[] = { "......5.....5..5", "..5.....5.5....." };
inline constexpr const char* s14_c_p3[] = { ".5...5...5...5..", ".5.5...5.5...5.." };
inline constexpr const char* s14_c_p4[] = { "...4...4...4...4", ".......4.......4" };
inline constexpr KickSnare s14_ks[] = { { "x...x...x...x...", "................" }, { "x...x...x...x...", "....x.......x..." } };
inline constexpr Groove s15_grooves[] = {
    { "Brume", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..6...6...6...6.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Écho", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..6...6...6...6.", nullptr, nullptr, nullptr, "......4.........", nullptr } },
    { "Grain", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, "3.3.3.3.3.3.3.3.", "..6...6...6...6.", nullptr, "..3...3...3...3.", nullptr, nullptr, nullptr } },
    { "Rim dub", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..6...6...6...6.", nullptr, nullptr, "............6...", "...4..4.....4...", nullptr } },
    { "Profond", 3, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, "3333333333333333", "..6...6...6...6.", nullptr, nullptr, "....6.......6...", "...4..4....4..4.", nullptr } },
    { "Vapeur", 3, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, "3.333.333.333.33", "..7...7...7...7.", nullptr, "3637363736373637", nullptr, "......4.....4...", nullptr } },
    { "Dense", 4, { "x...x...x...x...", "...3.......3....", "................", nullptr, nullptr, "3333333333333333", "..7...7...7...7.", nullptr, "3.3.3.3.3.3.3.3.", "....6.......6...", "...4..4....4..4.", "..........5....." } },
    { "Sommet", 5, { "x...x...x...x...", "...3.......3...3", "................", nullptr, "..5...5...5...5.", "3434343434343434", "..7...7...7...7.", nullptr, "3637363736373637", "....7.......7...", ".4.4..4..4.4..4.", "......5.....5..." } },
};
inline constexpr const char* s15_c_o[] = { "..8...8...8...8." };
inline constexpr const char* s15_c_r[] = { "................" };
inline constexpr const char* s15_c_p1[] = { "3434343434343434", "..3...3...3...3." };
inline constexpr const char* s15_c_p2[] = { "....6.......6..." };
inline constexpr const char* s15_c_p3[] = { "...6..4..3......", ".6..4..3....6..4", ".....6..4..3...." };
inline constexpr const char* s15_c_p4[] = { "..5..4...5...4..", "......5..4..3..." };
inline constexpr KickSnare s15_ks[] = { { "x...x...x...x...", "................" }, { "x...x...x...x..x", "................" } };
inline constexpr Groove s16_grooves[] = {
    { "Clic", 1, { "x...x...x...x...", nullptr, "................", nullptr, "..4...4...4...4.", nullptr, nullptr, nullptr, nullptr, nullptr, "......4.........", nullptr } },
    { "Micro", 2, { "x...x...x...x...", nullptr, "................", nullptr, "4.3.4..34.3.4..3", nullptr, nullptr, nullptr, nullptr, "............6...", "...4..4.....4...", nullptr } },
    { "Glitch", 3, { "x...x...x...x...", "...3.......3....", "................", nullptr, "4.3.4..34.3.4..3", nullptr, "..6...6...6...6.", nullptr, nullptr, nullptr, ".4..4..4.4..4...", "......5.....5..." } },
    { "Sommet", 5, { "x...x...x...x...", "...3.......3...3", "................", nullptr, ".4.4.4.4.4.4.4.4", "4.3.4..34.3.4..3", "..6...6...6...6.", nullptr, "3637363736373637", "....6.......6...", ".4.44..4.4..4.4.", "..5...5...5..5.." } },
};
inline constexpr const char* s16_c_h[] = { "4.3.4..34.3.4..3", ".4.4.4.4.4.4.4.4" };
inline constexpr const char* s16_c_o[] = { "..6...6...6...6.", "..6.......6....." };
inline constexpr const char* s16_c_p2[] = { "....8.......8...", "....8.....5.8..." };
inline constexpr const char* s16_c_p3[] = { "...5..5...5....5", ".5....5..5....5." };
inline constexpr const char* s16_c_p4[] = { ".....6.....6..6.", "...6.....6......" };
inline constexpr KickSnare s16_ks[] = { { "x...x...x...x...", "....x.......x..." }, { "x...x...x...x...", "....x.....x.x..." } };
inline constexpr Groove s17_grooves[] = {
    { "Marteau", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..8...8...8...8.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Acier", 2, { "x...x...x...x...", nullptr, "................", nullptr, "6.656.656.656.65", nullptr, "..8...8...8...8.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Usine", 3, { "x...x...x...x...", "...4.......4....", "................", nullptr, "6565656565656565", nullptr, "..8...8...8...8.", nullptr, nullptr, "....9.......9...", ".5...5...5...5..", nullptr } },
    { "Sommet", 5, { "x...x...x...x...", "...4...4...4...4", "................", nullptr, "6565656565656r65", nullptr, "..8...8...8...8.", nullptr, "4545454545454545", "....9.......9..5", ".5.5.5.5.5.5.5.5", "......5.......5." } },
};
inline constexpr const char* s17_c_h[] = { "6565656565656565", "6.656.656.656.65" };
inline constexpr const char* s17_c_o[] = { "..9...9...9...9.", "..9...9...9...8." };
inline constexpr const char* s17_c_p2[] = { "....9.......9..." };
inline constexpr const char* s17_c_p3[] = { "..5...5...5...5.", ".5.5.5.5.5.5.5.5" };
inline constexpr const char* s17_c_p4[] = { ".......6.......6", "...6.......6...." };
inline constexpr KickSnare s17_ks[] = { { "x...x...x...x...", "................" }, { "x...x...x...x.x.", "................" } };
inline constexpr Groove s18_grooves[] = {
    { "Usine", 1, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "7.7.7.7.7.7.7.7.", nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr, nullptr } },
    { "Acier", 2, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "7575757575757575", nullptr, "..8...8...8...8.", nullptr, "....9.......9...", nullptr, nullptr, nullptr } },
    { "Néon", 2, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "7.757.757.757.75", nullptr, nullptr, nullptr, "....9.......9...", "..6...6...6...6.", nullptr, nullptr } },
    { "Machine", 3, { "x...x...x...x.xx", nullptr, "....x.......x...", nullptr, "7575757575757575", nullptr, "..8.......8...8.", nullptr, "....9.......9...", "...6..6...6..6..", ".......6.......6", nullptr } },
    { "Cyber", 4, { "x...x...x..xx...", nullptr, "....x.......x...", ".......3.......3", "9.5.9.5.9.5.9.5r", nullptr, "..8...8...8...8.", nullptr, "....9.......9...", ".6..6..6.6..6..6", nullptr, "...5.......5...." } },
    { "Émeute", 5, { "x...x.x.x...x.xx", nullptr, "....x.......x..x", "...3...3...3...3", "9595959595959595", nullptr, "..8...8...8...8.", nullptr, "....9..5....9..5", ".6..6..6.6..6..6", ".....6.......6.6", ".5.....5.5.....5" } },
};
inline constexpr const char* s18_c_g[] = { ".......3.......3", "...3.......3...." };
inline constexpr const char* s18_c_h[] = { "7575757575757575", "7.757.757.757.75", "9.5.9.5.9.5.9.5r" };
inline constexpr const char* s18_c_o[] = { "..8...8...8...8.", "..8.......8...8." };
inline constexpr const char* s18_c_p1[] = { "....9.......9...", "....9.......9..5" };
inline constexpr const char* s18_c_p2[] = { "..6...6...6...6.", "...6..6...6..6..", ".6..6..6.6..6..6" };
inline constexpr const char* s18_c_p3[] = { ".......6.......6", ".....6.......6.." };
inline constexpr const char* s18_c_p4[] = { "...5.......5....", ".5.....5.5.....5" };
inline constexpr KickSnare s18_ks[] = { { "x...x...x...x...", "....x.......x..." }, { "x...x...x...x.xx", "....x.......x..." } };
inline constexpr Groove s19_grooves[] = {
    { "Base", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..8...8...8...8.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Pont", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Classique", 2, { "x...x...x...x...", nullptr, "................", nullptr, "64.464.464.464.4", nullptr, "..8...8...8...8.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Roulant", 2, { "x...x...x...x...", nullptr, "................", nullptr, "6464646464646464", nullptr, "..8...8...8...8.", nullptr, "3.3.3.3.3.3.3.3.", "....9.......9...", nullptr, nullptr } },
    { "Envol", 3, { "x...x...x...x...", nullptr, "................", nullptr, "64.464.464.464.4", nullptr, "..8...8...8...8.", nullptr, "3637363736373637", "....9.......9...", "..............5.", nullptr } },
    { "Galop", 3, { "x...x...x...x...", nullptr, "................", nullptr, "6.666.666.666.66", nullptr, "..8...8...8...8.", nullptr, nullptr, "....9.......9...", nullptr, "...4.......4...." } },
    { "Euphorie", 4, { "x...x...x...x...", "..............3.", "................", nullptr, "6464646464646464", nullptr, "..8...8...8...8.", nullptr, "3637363736373637", "....9.......9...", ".......5.......5", "...4.......4...." } },
    { "Sommet", 5, { "x...x...x...x...", "...3.......3....", "................", nullptr, "6464646464646r64", nullptr, "..8...8...8...8.", nullptr, "3637363736373637", "....9.......9..5", "...5...5...5..55", ".4...4...4...4.." } },
    { "Aurore", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..8...8...8...8.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Galop", 2, { "x...x...x...x...", nullptr, "................", nullptr, "6.666.666.666.66", nullptr, nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Ciel", 2, { "x...x...x...x...", nullptr, "................", nullptr, "6464646464646464", nullptr, "..8...8...8...8.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Envol", 3, { "x...x...x...x...", nullptr, "................", nullptr, "6.666.666.666.66", nullptr, "..9...9...9...9.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Cascade", 3, { "x...x...x...x...", nullptr, "................", nullptr, "6465646564656465", nullptr, "..8...8...8...8.", nullptr, nullptr, "....9.......9...", nullptr, "............5.67" } },
    { "Euphorie", 4, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "6665666566656665", nullptr, "..9...9...9...9.", nullptr, nullptr, "....9.......9...", nullptr, "..........4.5.67" } },
    { "Mains en l'air", 5, { "x...x...x...x...", nullptr, "....x.......x.xx", nullptr, "76657665766576r5", nullptr, "..9...9...9...9.", nullptr, nullptr, "....9.......9.55", nullptr, "........4.4.5567" } },
};
inline constexpr const char* s19_c_h[] = { "64.464.464.464.4", ".5.5.5.5.5.5.5.5" };
inline constexpr const char* s19_c_o[] = { "..9...9...9...9.", "..9...9...9...8." };
inline constexpr const char* s19_c_p1[] = { "3637363736373637", "3536353635363536" };
inline constexpr const char* s19_c_p2[] = { "....9.......9..." };
inline constexpr const char* s19_c_p3[] = { ".......5.......5", "................" };
inline constexpr KickSnare s19_ks[] = { { "x...x...x...x...", "....x.......x..." }, { "x...x...x...x...", "....x.......x..." } };
inline constexpr Groove s20_grooves[] = {
    { "Lent", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Montée", 2, { "x...x...x...x...", nullptr, "................", nullptr, "5.5.5.5.5.5.5.5.", nullptr, "..7...7...7...7.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Voyage", 3, { "x...x...x...x...", nullptr, "................", nullptr, "5454545454545454", nullptr, "..7...7...7...7.", nullptr, "3637363736373637", "....9.......9...", nullptr, "......4.......4." } },
    { "Sommet", 5, { "x...x...x...x...", "..............3.", "................", nullptr, "5454545454545454", nullptr, "..7...7...7...7.", nullptr, "3637363736373637", "....9.......9...", "...5...5...5..5.", ".4....4...4...4." } },
    { "Rosée", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "..4...4...4...4.", nullptr, "......5.........", nullptr } },
    { "Lenteur", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..........6.....", nullptr, "3.4.3.4.3.4.3.4.", nullptr, "...5.....5......", nullptr } },
    { "Rivage", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "..43..43..43..43", nullptr, nullptr, "......5..5......" } },
    { "Voyage", 3, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "......6.......6.", nullptr, "3.433.433.433.43", "............7...", "...5..5...5.....", nullptr } },
    { "Désert", 3, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "3343334333433343", nullptr, "...5..5....5....", ".....5..5....5.." } },
    { "Horizon", 4, { "x...x...x...x...", nullptr, "................", nullptr, "...4..4...4..4..", nullptr, "......6.......6.", nullptr, "3.433.433.433.43", "....6.......7...", "...5..5...5..5..", "5....5..5....5.." } },
    { "Crête", 5, { "x...x...x...x...", nullptr, "................", nullptr, "..4..4..4..4..4.", nullptr, "......7.......7.", nullptr, "3343334333433343", "....7.......8...", "...5..5..5.5..5.", "5..5.5..5..5.5.5" } },
};
inline constexpr const char* s20_c_o[] = { "..7...7...7...7." };
inline constexpr const char* s20_c_p1[] = { "3637363736373637", "3536353635363536" };
inline constexpr const char* s20_c_p2[] = { "....9.......9..." };
inline constexpr const char* s20_c_p3[] = { "...5..5....5..5.", "......5.....5..." };
inline constexpr const char* s20_c_p4[] = { "..........5.....", "..........5...4." };
inline constexpr KickSnare s20_ks[] = { { "x...x...x...x...", "....x.......x..." }, { "x...x...x...x...", "....x.......x..x" } };
inline constexpr Groove s21_grooves[] = {
    { "Mécanique", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Grille", 1, { "x...x...x...x...", nullptr, "................", nullptr, ".6.6.6.6.6.6.6.6", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Full-on", 2, { "x...x...x...x...", nullptr, "................", nullptr, ".6.7.6.7.6.7.6.7", nullptr, "..7...7...7...7.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Forêt", 2, { "x...x...x...x...", nullptr, "................", nullptr, ".6.6.6.6.6.6.6.6", nullptr, "..7...7...7...7.", nullptr, nullptr, nullptr, ".5...5....5..5..", nullptr } },
    { "Spirale", 3, { "x...x...x...x...", nullptr, "................", nullptr, ".6.7.6.7.6.7.6.7", nullptr, "..7...7...7...7.", nullptr, "3333333333333333", "....9.......9...", "...5..5....5....", nullptr } },
    { "Nuit", 3, { "x...x...x...x...", nullptr, "................", nullptr, ".7.7.7.7.7.7.7.7", nullptr, "..7...7...7...7.", nullptr, nullptr, "....9.......9...", ".5...5...5...5..", "......4.......4." } },
    { "Tribal", 4, { "x...x...x...x...", nullptr, "................", nullptr, ".6.7.6.7.6.7.6.7", nullptr, "..7...7...7...7.", nullptr, "3333333333333333", "....9.......9...", ".5.5..5..5.5..5.", "...4......4..4.." } },
    { "Sommet", 5, { "x...x...x...x...", "..............3.", "................", nullptr, ".6.7.6.7.6.7.6r7", nullptr, "..7...7...7...7.", nullptr, "3434343434343434", "....9.......9.5.", ".5.5..5..5.5.55.", "...4..4...4..4.." } },
    { "Sonde", 1, { "x...x...x...x...", nullptr, "................", nullptr, ".6.6.6.6.6.6.6.6", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Insectes", 2, { "x...x...x...x...", nullptr, "................", nullptr, ".7.5.7.5.7.5.7.5", nullptr, nullptr, nullptr, nullptr, nullptr, "...........5....", nullptr } },
    { "Liane", 2, { "x...x...x...x...", nullptr, "................", nullptr, ".6.6.6.6.6.6.6.6", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".........5.5.5.." } },
    { "Spirale", 3, { "x...x...x...x...", nullptr, "................", nullptr, ".7.6.7.6.7.6.7.6", nullptr, "..............7.", nullptr, nullptr, nullptr, ".5..5..5..5..5..", nullptr } },
    { "Forêt", 3, { "x...x...x...x...", nullptr, "................", nullptr, ".755.755.755.755", nullptr, nullptr, nullptr, nullptr, "............8...", nullptr, "......5..5..5..." } },
    { "Nuit", 4, { "x...x...x...x...", nullptr, "................", nullptr, ".7.67.6.7.67.6.7", nullptr, "..............7.", nullptr, nullptr, "....8.......8...", ".5..5..5..5..5.5", "..........5.6.7." } },
    { "Vortex", 5, { "x...x...x...x...", nullptr, "................", nullptr, ".777.777.777.7r7", nullptr, "......7.......7.", nullptr, nullptr, "....9.......9...", ".55.55.55.55.55.", "...5..5..5.5.6.7" } },
};
inline constexpr const char* s21_c_h[] = { ".7.7.7.7.7.7.7.7", ".6.7.6.7.6.7.6.7" };
inline constexpr const char* s21_c_o[] = { "..9...9...9...9.", "..9...9...9...8." };
inline constexpr const char* s21_c_p1[] = { "3637363736373637", "3536353635363536" };
inline constexpr const char* s21_c_p2[] = { "....9.......9..." };
inline constexpr const char* s21_c_p3[] = { "...5...5....5..5", ".......5.......5" };
inline constexpr const char* s21_c_p4[] = { "..........6.6.6.", "..............66" };
inline constexpr KickSnare s21_ks[] = { { "x...x...x...x...", "....x.......x..." }, { "x...x...x...x...", "....x.......x..x" } };
inline constexpr Groove s22_grooves[] = {
    { "Souffle", 1, { "x.........x.....", nullptr, "........x.......", nullptr, "5.3.5.3.5.3.5.3.", nullptr, nullptr, nullptr, nullptr, nullptr, "...........5....", nullptr } },
    { "Dub", 2, { "x.....x...x.....", nullptr, "........x.......", nullptr, "5.4.5.4.5.4.5.4.", nullptr, "......5.......5.", nullptr, nullptr, nullptr, "...6..4..3......", "..........5....." } },
    { "Écho", 2, { "x.........x..x..", nullptr, "........x.......", nullptr, "5..45.4.5..45.4.", nullptr, nullptr, nullptr, "..4...4...4...4.", nullptr, ".......6..4..3..", nullptr } },
    { "Tribal", 3, { "x.....x...x.....", nullptr, "........x.......", nullptr, "6.4.6.4.6.4.6.4r", nullptr, nullptr, nullptr, "..4...4...4...4.", nullptr, "...6..4..3......", "......5.......4." } },
    { "Spirale", 4, { "x..x......x.....", nullptr, "........x.....x.", ".....3.......3..", "6.4.t.4.6.4.6.4.", nullptr, "..............6.", nullptr, nullptr, nullptr, "...6..4..3....5.", "......5...5...4." } },
    { "Transe", 5, { "x.....x...x..x..", nullptr, "........x.......", "...3.....3...3..", "6464646r6464t.64", nullptr, "......5.......6.", nullptr, "4545454545454545", nullptr, "...6..4..3..6...", "......5.......4." } },
    { "Vapeur", 1, { "x...x...x...x...", nullptr, "................", nullptr, "..5...5...5...5.", nullptr, nullptr, nullptr, nullptr, nullptr, "...........5....", nullptr } },
    { "Steppers", 2, { "x...x...x...x...", nullptr, "........x.......", nullptr, "..5...5...5...5.", nullptr, nullptr, nullptr, nullptr, nullptr, "...6..4..3......", "..........5....." } },
    { "Racines", 3, { "x...x...x...x...", nullptr, "........x.......", nullptr, "4.5.4.544.5.4.5.", nullptr, nullptr, nullptr, "..4...4...4...4.", nullptr, "...6..4..3......", "......5.......4." } },
    { "Cosmos", 4, { "x...x...x...x...", nullptr, "................", nullptr, "4.6.4.644.6.4.64", nullptr, "......5.......6.", nullptr, "4545454545454545", "....6.......6...", "...6..4..3....5.", "......5...5...4." } },
    { "Ascension", 5, { "x...x...x...x...", nullptr, "....x.......x...", "...3.....3...3..", "4464446r4464446t", nullptr, "..6...6...6...6.", nullptr, "4545454545454545", nullptr, "...6..4..3..6...", "......5.......4." } },
};
inline constexpr const char* s22_c_h[] = { "7.4.7.4.7.4.7.4.", "7..47.4.7..47.4." };
inline constexpr const char* s22_c_p1[] = { "..4...4...4...4." };
inline constexpr const char* s22_c_p2[] = { "........6......." };
inline constexpr const char* s22_c_p3[] = { "...6..4..3......", ".......6..4..3.." };
inline constexpr const char* s22_c_p4[] = { "......5.......4.", "..........5....." };
inline constexpr KickSnare s22_ks[] = { { "x.........x.....", "........x......." }, { "x.....x...x.....", "........x......." } };
inline constexpr Groove s23_grooves[] = {
    { "Aéré", 1, { "x.........x.....", nullptr, "........x.......", nullptr, "9...9...9...9...", nullptr, nullptr, nullptr, nullptr, "........9.......", nullptr, nullptr } },
    { "Lourd", 1, { "x...............", nullptr, "........x.......", nullptr, "9.6.9.6.9.6.9.6.", nullptr, nullptr, nullptr, nullptr, nullptr, "...6............", nullptr } },
    { "Balancé", 2, { "x.........x.....", nullptr, "........x.......", nullptr, "9.6.9.6.9.6.9.6.", nullptr, nullptr, nullptr, nullptr, "........9.......", "...6.......6....", nullptr } },
    { "Triolets", 3, { "x.....x...x.....", nullptr, "........x.......", nullptr, "9.6.9.t.9.6.9.t.", nullptr, nullptr, nullptr, nullptr, nullptr, "...6.......6....", ".....5........5." } },
    { "Roulant", 3, { "x......x..x.....", nullptr, "........x.......", "..............3.", "9696t.969696t.96", nullptr, nullptr, nullptr, nullptr, nullptr, "...6.......6..6.", nullptr } },
    { "Brisé", 4, { "x..x......x..x..", nullptr, "........x.......", ".......3.....3..", "9.6.t.t.9.6.t.t.", nullptr, "..............7.", nullptr, nullptr, nullptr, "...6..6....6..6.", ".....5........5." } },
    { "Assaut", 5, { "x.x...x...x.x...", nullptr, "........x.....x.", "...3...3.....3..", "T.96t.96T.96t.qq", nullptr, "......6.......7.", nullptr, "3535353535353535", nullptr, "...6..6....6..6.", ".5...5...5...5.." } },
    { "Rafales", 5, { "x......x.xx.....", nullptr, "........x.......", ".....3.....3...3", "9r6r9r6r9r6rt.T.", nullptr, nullptr, nullptr, nullptr, "........9.....8.", "..6.....6..6....", nullptr } },
};
inline constexpr const char* s23_c_h[] = { "9.6.9.t.9.6.9.t.", "9.6.9.6.9.6.9.6.", "9...9..r9...9.t." };
inline constexpr const char* s23_c_o[] = { "..............7." };
inline constexpr const char* s23_c_p2[] = { "........9......." };
inline constexpr const char* s23_c_p3[] = { "...6.......6....", "...6.......6..6." };
inline constexpr const char* s23_c_p4[] = { ".....5........5.", "................" };
inline constexpr KickSnare s23_ks[] = { { "x.........x.....", "........x......." }, { "x.....x.........", "........x.....x." } };
inline constexpr Groove s24_grooves[] = {
    { "Vide", 1, { "x...............", nullptr, "........x.......", nullptr, "9...9...9...9...", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Riddim", 2, { "x.........x.....", nullptr, "........x.......", nullptr, "9..9..9.9..9..9.", nullptr, nullptr, nullptr, nullptr, nullptr, "...6......6.....", nullptr } },
    { "Saccadé", 3, { "x.....x...x.....", nullptr, "........x.......", nullptr, "9..9..9.9..9..9.", nullptr, nullptr, nullptr, nullptr, "........9.......", "...6..6...6..6..", ".....5.......5.." } },
    { "Sommet", 5, { "x..x..x...x..x..", nullptr, "........x.....x.", "......3......3..", "9..9..9r9..9..9r", nullptr, nullptr, nullptr, "3535353535353535", nullptr, "...6..6...6..6..", ".5...5...5...5.." } },
};
inline constexpr const char* s24_c_h[] = { "9..9..9.9..9..9.", "9...9...9...9..." };
inline constexpr const char* s24_c_p2[] = { "........9......." };
inline constexpr const char* s24_c_p3[] = { "...6.......6...." };
inline constexpr const char* s24_c_p4[] = { "................", "..............5." };
inline constexpr KickSnare s24_ks[] = { { "x.........x.....", "........x......." }, { "x.....x...x.....", "........x......." } };
inline constexpr Groove s25_grooves[] = {
    { "Lent", 1, { "x.........x.....", nullptr, "........x.......", nullptr, "9.6.9.6.9.6.9.6.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Roulé", 2, { "x......x..x.....", nullptr, "........x.......", nullptr, "9.6.9.6r9.6.9.6.", nullptr, nullptr, nullptr, nullptr, nullptr, "...6............", nullptr } },
    { "Brisé", 3, { "x..x......x..x..", nullptr, "........x.......", "......3......3..", "9.6.9.6.9.6.9.t.", nullptr, nullptr, nullptr, nullptr, nullptr, "...6.......6....", nullptr } },
    { "Sommet", 5, { "x..x...x..x..x..", nullptr, "........x.....x.", "..3...3...3..3..", "9r6.9.6r9.6.9.t.", nullptr, "..............7.", nullptr, "3535353535353535", nullptr, "...6..6....6..6.", ".5.......5......" } },
};
inline constexpr const char* s25_c_g[] = { "...3...3.....3..", ".......3.....3.3" };
inline constexpr const char* s25_c_h[] = { "9.6.9.6.9.6.9.t.", "9.6.9.6r9.6.9.6." };
inline constexpr const char* s25_c_p2[] = { "........9......." };
inline constexpr const char* s25_c_p3[] = { "......5.....5...", "...5......5....." };
inline constexpr KickSnare s25_ks[] = { { "x.........x.....", "........x......." }, { "x..x......x.....", "........x......." } };
inline constexpr Groove s26_grooves[] = {
    { "Lent", 1, { "x.......x.......", nullptr, "....x.......x...", nullptr, "9...9...9...9...", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Hypnose", 2, { "x.......x.......", nullptr, "....x.......x...", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr, nullptr } },
    { "Ombre", 2, { "x.....x.x.......", nullptr, "....x.......x...", nullptr, "9...9...9.5.9...", nullptr, nullptr, nullptr, nullptr, "......6.......6.", nullptr, nullptr } },
    { "Chrome", 3, { "x.....x.x.......", nullptr, "....x.......x...", ".......3......3.", "9.5.9.5.9.5.9.t.", nullptr, "..............7.", nullptr, "....9.......9...", nullptr, ".....5........5.", nullptr } },
    { "Androïde", 4, { "x..x....x.x.....", nullptr, "....x.......x...", "...3.......3....", "9.5.9.5r9.5.9.5.", nullptr, "......6.......7.", nullptr, "....9.......9...", "...6.......6..6.", nullptr, "..........6....." } },
    { "Mégapole", 5, { "x..x..x.x.x.....", nullptr, "....x.......x..x", ".......3..3...3.", "9.5.9.5r9.5.9.T.", nullptr, "......6.......7.", nullptr, "....9.......9..5", "...6.......6..6.", "..5.......5.....", ".......6.......6" } },
    { "Pas lourd", 1, { "x...x...x...x...", nullptr, "................", nullptr, "..8...8...8...8.", nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr, nullptr } },
    { "Néon", 2, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "5.8.5.8.5.8.5.8.", nullptr, nullptr, nullptr, nullptr, "......6.......6.", nullptr, nullptr } },
    { "Cuir", 3, { "x...x...x...x...", nullptr, "....x.......x...", ".......3......3.", "5.8.5.855.8.5.8.", nullptr, "..............7.", nullptr, nullptr, nullptr, ".....5........5.", nullptr } },
    { "Poursuite", 4, { "x...x...x...x...", nullptr, "....x.......x...", "...3.......3....", "5.855.8r5.855.8.", nullptr, "......6.......7.", nullptr, "....9.......9...", "...6.......6..6.", nullptr, nullptr } },
    { "Boulevard", 5, { "x...x...x...x...", nullptr, "....x.......x..x", ".......3..3.....", "5.855.8r5.855.8r", nullptr, "..7...7...7...7.", nullptr, "....9.......9...", "...6.......6..6.", nullptr, ".......6.......6" } },
};
inline constexpr const char* s26_c_g[] = { ".......3......3.", "...3.......3...." };
inline constexpr const char* s26_c_h[] = { "9.5.9.5.9.5.9.5.", "9...9...9.5.9...", "9.5.9.5.9.5.9.t." };
inline constexpr const char* s26_c_o[] = { "..............7.", "......6.......7." };
inline constexpr const char* s26_c_p1[] = { "....9.......9..." };
inline constexpr const char* s26_c_p2[] = { "......6.......6.", "...6.......6..6." };
inline constexpr const char* s26_c_p3[] = { ".....5........5.", "..5.......5....." };
inline constexpr const char* s26_c_p4[] = { "..........6.....", ".......6.......6" };
inline constexpr KickSnare s26_ks[] = { { "x.......x.......", "....x.......x..." }, { "x.....x.x.......", "....x.......x..." } };
inline constexpr Groove s27_grooves[] = {
    { "Two-step", 1, { "x.........x.....", nullptr, "....x.......x...", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Rouleau", 2, { "x.........x.....", nullptr, "....x.......x...", ".......4........", "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, "3535353535353535", nullptr, nullptr, nullptr } },
    { "Ghosté", 2, { "x.........x..x..", nullptr, "....x.......x...", ".......4.4.....4", "9.5.9.5.9.5.9.55", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Ride", 3, { "x.........x.....", nullptr, "....x.......x...", ".......4.4.....4", nullptr, nullptr, nullptr, "9.7.9.7.9.7.9.7.", "3535353535353535", nullptr, "...5.....5......", nullptr } },
    { "Steppers", 3, { "x.....x...x.....", nullptr, "....x.......x...", ".......4.4......", "9585958595859585", nullptr, "..............6.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Breaké", 4, { "x.x.......xx....", nullptr, "....x..x.x..x..x", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, "9.7.9.7.9.7.9.7.", nullptr, nullptr, "...5......5.....", nullptr } },
    { "Neuro", 4, { "x......x..x.....", nullptr, "....x.......x...", "..3....4.4..3..4", "9595959595959595", nullptr, nullptr, nullptr, "3535353535353535", nullptr, nullptr, "......5.......5." } },
    { "Rush", 5, { "x.x.......x.x...", nullptr, "....x..x.x..x..x", "..3........3....", "9r5.9.5r9.5.9r5r", nullptr, nullptr, "9.7.9.7.9.7.9.7.", "4545454545454545", nullptr, "...5..5...5..5..", ".......5.......5" } },
};
inline constexpr const char* s27_c_g[] = { ".......4.4.....4", ".......4.4...4.4" };
inline constexpr const char* s27_c_h[] = { "9.5.9.5.9.5.9.5.", "9.5.9.5.9.5.9.55" };
inline constexpr const char* s27_c_o[] = { "..............6.", "................" };
inline constexpr const char* s27_c_p1[] = { "3535353535353535" };
inline constexpr const char* s27_c_p2[] = { "....7.......7...", "................" };
inline constexpr const char* s27_c_p3[] = { "...5.....5....5.", ".........5......" };
inline constexpr KickSnare s27_ks[] = { { "x.........x.....", "....x.......x..." }, { "x.........x..x..", "....x.......x..." } };
inline constexpr Groove s28_grooves[] = {
    { "Doux", 1, { "x.........x.....", nullptr, "....x.......x...", nullptr, "7.4.7.4.7.4.7.4.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Coulé", 2, { "x.........x.....", nullptr, "....x.......x...", nullptr, "7454745474547454", nullptr, nullptr, nullptr, "3535353535353535", nullptr, nullptr, nullptr } },
    { "Ghosté", 2, { "x.........x..x..", nullptr, "....x.......x...", ".......3.3.....3", "7.4.7.4.7.4.7.45", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Ride", 3, { "x.....x...x.....", nullptr, "....x.......x...", ".......3.3.....3", nullptr, nullptr, nullptr, "7.5.7.5.7.5.7.5.", "3535353535353535", nullptr, "...4.....4......", nullptr } },
    { "Rouleau", 4, { "x.........x..x..", nullptr, "....x.......x...", "..3....3.3..3..3", "7454745474547r54", nullptr, "..............5.", nullptr, "3535353535353535", nullptr, "...4.....4......", nullptr } },
    { "Envolée", 5, { "x.x.......x..x..", nullptr, "....x.......x...", "..3....3.3..3..3", "7454745r74547t.4", nullptr, "......5.......5.", "7.5.7.5.7.5.7.5.", "4545454545454545", nullptr, "...4..4..4....4.", nullptr } },
};
inline constexpr const char* s28_c_g[] = { ".......3.3.....3" };
inline constexpr const char* s28_c_h[] = { "7454745474547454", "7.4.7.4.7.4.7.45" };
inline constexpr const char* s28_c_p1[] = { "3535353535353535" };
inline constexpr const char* s28_c_p3[] = { "...4.....4......" };
inline constexpr KickSnare s28_ks[] = { { "x.........x.....", "....x.......x..." }, { "x.....x...x.....", "....x.......x..." } };
inline constexpr Groove s29_grooves[] = {
    { "Roller", 1, { "x.........x.....", nullptr, "....x.......x...", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Amen", 2, { "x.x.......xx....", nullptr, "....x..x.x..x..x", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Think", 3, { "x.x.......x.....", nullptr, "....x..x.x..x..x", "..3.......3.....", "9595959595959595", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "......4.......4." } },
    { "Sommet", 5, { "x.x...x...xx..x.", nullptr, "....x..x.x..x..x", ".3.3..3...3..3..", "9595959r95959595", nullptr, "..............7.", nullptr, "3535353535353535", nullptr, "...5.....5......", nullptr } },
};
inline constexpr const char* s29_c_g[] = { ".......4.4.....4", ".......4.4..4..4" };
inline constexpr const char* s29_c_r[] = { "9.7.9.7.9.7.9.7." };
inline constexpr const char* s29_c_p3[] = { "...5......5....." };
inline constexpr KickSnare s29_ks[] = { { "x.........x.....", "....x.......x..." }, { "x.x.......x.....", "....x..x....x..." }, { "x.x.......xx....", "....x..x.x..x..x" }, { "x.x.......x.....", "....x..x.x..x..x" } };
inline constexpr Groove s30_grooves[] = {
    { "Nu", 1, { "x.........x.....", nullptr, "....x.......x...", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Funky", 2, { "x.x.......x.....", nullptr, "....x.......x...", nullptr, "9585958595859585", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Cassé", 2, { "x.........xx....", nullptr, "....x.......x...", ".......2........", "9.5.9.5.9.5.9.55", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Cascade", 3, { "x.x.......xx....", nullptr, "....x.......x...", ".......3.3.....3", "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Big beat", 3, { "x..x..x...x.....", nullptr, "....x.......x...", nullptr, "9585958595859585", nullptr, "..............7.", nullptr, nullptr, "....9.......9...", nullptr, nullptr } },
    { "Rolling", 4, { "x.x...x...xx....", nullptr, "....x.......x...", "......3..3....3.", "9585958595859r85", nullptr, nullptr, nullptr, "3636363636363636", nullptr, nullptr, nullptr } },
    { "Breaks", 4, { "x..x......x..x..", nullptr, "....x..x....x...", "..3......3....3.", "9.5.9.559.5.9.55", nullptr, "......6.........", nullptr, nullptr, nullptr, ".........4......", nullptr } },
    { "Sommet", 5, { "x.x..x....xx..x.", nullptr, "....x.......x...", ".3.3...3.3..3.33", "9585958595859585", nullptr, "..............7.", nullptr, "3636363636363636", "....9.......9...", nullptr, "..4...4...4...4." } },
};
inline constexpr const char* s30_c_g[] = { "..3....3.3....3.", ".......3.3......" };
inline constexpr const char* s30_c_h[] = { "9585958595859585", "9.5.9.5.9.5.9.55" };
inline constexpr const char* s30_c_o[] = { "..............6." };
inline constexpr KickSnare s30_ks[] = { { "x.........x.....", "....x.......x..." }, { "x.x.......x.....", "....x.......x..." } };
inline constexpr Groove s31_grooves[] = {
    { "Basique", 1, { "x.......x.......", nullptr, "....x.......x...", nullptr, "8.8.8.8.8.8.8.8.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Croches", 1, { "x.......x.x.....", nullptr, "....x.......x...", nullptr, "8.6.8.6.8.6.8.6.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Ride", 2, { "x.......x.x.....", nullptr, "....x.......x...", nullptr, nullptr, nullptr, nullptr, "8.6.8.6.8.6.8.6.", nullptr, nullptr, nullptr, "9..............." } },
    { "Pousse", 2, { "x.....x.x.......", nullptr, "....x.......x...", nullptr, "8.6.8.6.8.6.8.6.", nullptr, "..............7.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Doubles", 3, { "x.......x.x.....", nullptr, "....x.......x...", "..........2.....", "8686868686868686", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Toms", 3, { "x.....x.x.....x.", nullptr, "....x.......x...", nullptr, nullptr, nullptr, nullptr, "8.6.8.6.8.6.8.6.", ".............5..", nullptr, "..............6.", "9..............." } },
    { "Lourd", 4, { "x.x.....x.x..x..", nullptr, "....x.......x...", ".......2........", "8686868686868686", nullptr, "......7.......7.", nullptr, nullptr, nullptr, nullptr, "9..............." } },
    { "Sommet", 5, { "x.xx....x.xx..x.", nullptr, "....x.......x...", ".......2...2....", nullptr, nullptr, "..............7.", "8686868686868686", "............5.5.", nullptr, ".............6.6", "9.......9......." } },
};
inline constexpr KickSnare s31_ks[] = { { "x...x...x...x...", "....x.......x..." }, { "..x.x..x..x.x..x", "....x.......x..." } };
inline constexpr Groove s32_grooves[] = {
    { "Lourd", 1, { "x.....x.x.......", nullptr, "........x.......", nullptr, nullptr, nullptr, nullptr, "9...9...9...9...", nullptr, nullptr, nullptr, nullptr } },
    { "Mid", 1, { "x.x.....x.x.....", nullptr, "....x.......x...", nullptr, "9.7.9.7.9.7.9.7.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Galop", 2, { "x.xx....x.xx....", nullptr, "....x.......x...", nullptr, "9.9.9.9.9.9.9.9.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Thrash", 3, { "x.x.x.x.x.x.x.x.", nullptr, "..x...x...x...x.", nullptr, "9.9.9.9.9.9.9.9.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "China", 3, { "x.x.x.x.x.x.x.x.", nullptr, "....x.......x...", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "9.7.9.7.9.7.9.7.", nullptr, nullptr } },
    { "Double", 4, { "xxxxxxxxxxxxxxxx", nullptr, "....x.......x...", nullptr, nullptr, nullptr, nullptr, "9.7.9.7.9.7.9.7.", nullptr, nullptr, nullptr, "9..............." } },
    { "Blast", 5, { "x.x.x.x.x.x.x.x.", nullptr, ".x.x.x.x.x.x.x.x", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "9.9.9.9.9.9.9.9." } },
    { "Sommet", 5, { "xxxxxxxxxxxxxxxx", nullptr, "....x.......x...", nullptr, nullptr, nullptr, nullptr, nullptr, "............55..", "9.9.9.9.9.9.9.9.", "..............66", nullptr } },
};
inline constexpr const char* s32_c_h[] = { "9.7.9.7.9.7.9.7.", "9.9.9.9.9.9.9.9." };
inline constexpr const char* s32_c_o[] = { "................" };
inline constexpr const char* s32_c_r[] = { "................", "9...9...9...9..." };
inline constexpr const char* s32_c_p2[] = { "................", "....9.......9..." };
inline constexpr KickSnare s32_ks[] = { { "x.x.x.x.x.x.x.x.", "....x.......x..." }, { "xxx.xxx.xxx.xxx.", "....x.......x..." }, { "x.x.x.x.x.x.x.x.", "..x...x...x...x." }, { "x.....x...x..x..", "........x......." }, { "x.xxx.xxx.xxx.xx", "....x.......x..." } };
inline constexpr Groove s33_grooves[] = {
    { "Poche", 1, { "x.........x.....", nullptr, "....x.......x...", nullptr, "8.6.8.6.8.6.8.6.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Seize", 2, { "x..x......x.....", nullptr, "....x.......x...", ".......2........", "8686868686868686", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Ghosts", 3, { "x..x......x..x..", nullptr, "....x.......x...", "..2....2.2....2.", "8686868686868686", nullptr, "..............6.", nullptr, "....6.......6...", nullptr, nullptr, nullptr } },
    { "Sommet", 5, { "x.xx..x...x..x..", nullptr, "....x..x....x...", ".2.2.2..2.2..2.2", "8686868686868686", nullptr, "......6.......6.", nullptr, "..6...6...6...6.", "...........5....", nullptr, "9..............." } },
    { "Piste", 1, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "..7...7...7...7.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Paillettes", 2, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "7.5.7.5.7.5.7.5.", nullptr, "..6...6...6...6.", nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Boule", 3, { "x...x...x...x...", nullptr, "....x.......x...", ".......3.......3", "7.557.557.557.55", nullptr, "..7...7...7...7.", nullptr, "3535353535353535", nullptr, nullptr, nullptr } },
    { "Cordes", 4, { "x...x...x...x...", nullptr, "....x.......x...", "..3....3.3....3.", "7.557.557.557.55", nullptr, "..7...7...7...7.", nullptr, "3535353535353535", "....7.......7...", nullptr, nullptr } },
    { "Minuit", 5, { "x...x...x...x...", nullptr, "....x.......x..x", "..3....3.3......", "7.557.557.557.55", nullptr, "..8...8...8...8.", nullptr, "4545454545454545", "....7.......7...", "...5..5...5..5..", nullptr } },
};
inline constexpr const char* s33_c_p1[] = { "3637363736373637", "....8.......8..." };
inline constexpr KickSnare s33_ks[] = { { "x..x.x.x...x....", "....x.......x..." }, { "x.......x.......", "....x.......x..." } };
inline constexpr const char* s34_c_p1[] = { "....8.......8...", "..4.8.4...4.8.4." };
inline constexpr KickSnare s34_ks[] = { { "x.........x.....", "....x.......x..." }, { "x.......x.......", "....x.......x..." } };
inline constexpr const char* s35_c_h[] = { "................" };
inline constexpr const char* s35_c_p1[] = { "7.6...6.7...6...", "7464.464746.6464" };
inline constexpr const char* s35_c_p2[] = { "................", "....6.......6..." };
inline constexpr const char* s35_c_p3[] = { "....5.....5...45", ".4..5.4...5.4.45" };
inline constexpr const char* s35_c_p4[] = { "9.7.9.7.9.7.9.7.", "9.779.779.779.77" };
inline constexpr KickSnare s35_ks[] = { { "x.......x.......", "..x...x.....x..." }, { "x.......x.x.....", "..x...x.....x.x." } };
inline constexpr const char* s36_c_h[] = { "................" };
inline constexpr const char* s36_c_p1[] = { "7.6...6.7...6...", "7464.464746.6464" };
inline constexpr const char* s36_c_p2[] = { "................", "..6.......6....." };
inline constexpr const char* s36_c_p3[] = { "....5.....5.4.5.", ".4..5.....5.4.45" };
inline constexpr const char* s36_c_p4[] = { "9.7.9.7.9.7.9.7." };
inline constexpr KickSnare s36_ks[] = { { "x.....x.x.......", "..x.........x..." }, { "x.....x.x.....x.", "..x.........x.x." } };
inline constexpr const char* s37_c_h[] = { "................" };
inline constexpr const char* s37_c_p2[] = { "................", "....6.......6.6.6." };
inline constexpr const char* s37_c_p3[] = { "..4...4...4.......", "..4.4.4.4.4...4..." };
inline constexpr KickSnare s37_ks[] = { { "x.......x.........", "....x.......x.x..." }, { "x.x.....x.........", "....x.......x.x.x." }, { "x.......x.........", "....x.......x.x.x." } };
inline constexpr KickSnare s38_ks[] = { { "x..x..x..x..", "..x.x...x.x." }, { "x..x..x..xx.", "..x.x...x..x" } };
inline constexpr KickSnare s39_ks[] = { { "xx.x..xx.x..", "....x.....x." }, { "xx.x..xx.xx.", "....x.....xx" } };
inline constexpr const char* s40_c_p1[] = { "....8...8.....8." };
inline constexpr const char* s40_c_p2[] = { "......6...5.....", "......6.6.5.5..." };
inline constexpr const char* s40_c_p3[] = { "9.7.........7...", "9.7.......6.7..." };
inline constexpr const char* s40_c_p4[] = { "9.......7.......", "9...6...7...6..." };
inline constexpr KickSnare s40_ks[] = { { "x.x.........x...", "....x...x......." }, { "x.x.......x.x...", "....x...x.....x." } };
inline constexpr KickSnare s41_ks[] = { { "x.....x.....", "...x.....x.." }, { "x.....x.x...", "...x.....x.x" } };
inline constexpr KickSnare s42_ks[] = { { "x.....x.....", "...x.....x.." }, { "x....xx.....", "...x.....x.." } };
inline constexpr KickSnare s43_ks[] = { { "x.......x.x.", "......x....." }, { "x.x.....x...", "......x....." } };
inline constexpr const char* s44_c_p1[] = { "5.55.55.55.5" };
inline constexpr const char* s44_c_p3[] = { "..5..6..5..6", "..5..6..56.6" };
inline constexpr const char* s44_c_p4[] = { "9.7.97.7.9.7", "9.7.97.7.9.7" };
inline constexpr KickSnare s44_ks[] = { { "x.....x.....", "...x.....x.." }, { "x.....x..x..", "...x.....x.." } };
inline constexpr Groove s45_grooves[] = {
    { "Nu", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, nullptr, nullptr, nullptr, "9..9..9...9.9..." } },
    { "Tumbao", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..9...9...9...9.", nullptr, "5353535353535353", nullptr, "...6..6....6..6.", "9..9..9...9.9..." } },
    { "Clave 2-3", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..9...9...9...9.", nullptr, "5353535353535353", nullptr, "...6...6...6..66", "..9.9...9..9..9." } },
    { "Roulant", 3, { "x...x...x...x...", nullptr, "......x.......x.", nullptr, nullptr, nullptr, "..9...9...9...9.", nullptr, "4594459444594459", "....9.......9...", "...6..6....6..6.", "9..9..9...9.9..." } },
    { "Percus", 4, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..9...9...9...9.", nullptr, "4594459444594459", "......9.......9.", "..56..6..5.6..66", "..9.9...9..9..9." } },
    { "Sommet", 5, { "x...x...x...x...", nullptr, "......x.......x.", nullptr, "64.464.464.464.4", nullptr, "..9...9...9...9.", nullptr, "4594459444594459", "....9.......9...", ".556..6..5.6.566", "9..9..9...9.9..." } },
};
inline constexpr const char* s45_c_p1[] = { "5353535353535353", "4594459444594459" };
inline constexpr const char* s45_c_p3[] = { "...6..6....6..6.", "...6...6...6..66", "......6.6.....6." };
inline constexpr const char* s45_c_p4[] = { "9..9..9...9.9...", "..9.9...9..9..9." };
inline constexpr KickSnare s45_ks[] = { { "x...x...x...x...", "......x.......x." }, { "x...x...x...x...", "....x.......x..." } };
inline constexpr Groove s46_grooves[] = {
    { "Nu", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5353535353535353", nullptr, nullptr, "9..9..9........." } },
    { "Classique", 2, { "x...x...x...x...", nullptr, "......x.......x.", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, "5353535353535353", nullptr, "....8..8..8.8...", "9..9..9.....9..." } },
    { "Sans le 1", 2, { "....x...x...x...", nullptr, "......x.......x.", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, "5353535353535353", nullptr, "....8..8..8.8...", "..9..9...9....9." } },
    { "Log roulant", 3, { "x...x...x...x...", nullptr, "......x.......x.", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, "5353535353535353", "......7..5....7.", "....8..8..8.8...", "9..9..9...9..9.." } },
    { "Syncopé", 4, { "x...x...x..x....", nullptr, "......x.......x.", nullptr, nullptr, nullptr, "..7...7...7...7.", nullptr, "4594459444594459", "......7..5....7.", "....8..8..8.8...", "9..9..9...9..9.5" } },
    { "Sommet", 5, { "x...x...x...x...", nullptr, "......x.......x.", nullptr, "..........5..5..", nullptr, "..7...7...7...7.", nullptr, "4594459444594459", "...5..7..5....7.", "....8..8..8.8...", "9..9..9.9..9.9.." } },
};
inline constexpr const char* s46_c_o[] = { "..7...7...7...7." };
inline constexpr const char* s46_c_p1[] = { "5353535353535353" };
inline constexpr const char* s46_c_p2[] = { "......7.......7.", "......7..5....7." };
inline constexpr const char* s46_c_p3[] = { "....8..8..8.8...", "....8..8..8....." };
inline constexpr const char* s46_c_p4[] = { "9..9..9.....9...", "9..9..9...9..9..", "..9..9...9....9." };
inline constexpr KickSnare s46_ks[] = { { "....x...x...x...", "......x.......x." }, { "x.......x...x...", "......x.......x." }, { "x...x...x...x...", "......x.......x." } };
inline constexpr Groove s47_grooves[] = {
    { "Base", 1, { "x...x...x...x...", nullptr, "...x..x....x..x.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Hat", 1, { "x...x...x...x...", nullptr, "...x..x....x..x.", nullptr, "9.7.9.7.9.7.9.7.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Shaker", 2, { "x...x...x...x...", nullptr, "...x..x....x..x.", nullptr, "9.7.9.7.9.7.9.7.", nullptr, nullptr, nullptr, "3535353535353535", nullptr, nullptr, nullptr } },
    { "Timbal", 2, { "x...x...x...x...", nullptr, "...x..x....x..x.", nullptr, "..7...7...7...7.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "............5.55" } },
    { "Perreo", 3, { "x...x...x...x...", nullptr, "...x..x....x..x.", nullptr, "9.7.9.7.9.7.9.7.", nullptr, nullptr, nullptr, "3535353535353535", "....9.......9...", nullptr, nullptr } },
    { "Rim", 3, { "x...x...x...x...", nullptr, "...x..x....x..x.", nullptr, "9797979797979797", nullptr, nullptr, nullptr, nullptr, nullptr, ".5....5...5...5.", nullptr } },
    { "Calle", 4, { "x...x...x...x...", nullptr, "...x..x....x..x.", nullptr, "9.7.9.7.9.7.9r7.", nullptr, "..............7.", nullptr, "3535353535353535", "....9.......9...", nullptr, "..........5.5.55" } },
    { "Sommet", 5, { "x...x...x...x.x.", nullptr, "...x..x..x.x..x.", nullptr, "9797979797979r97", nullptr, "......7.......7.", nullptr, "3535353535353535", "....9.......9...", ".5....5...5...5.", ".....5....5.5.55" } },
};
inline constexpr const char* s47_c_h[] = { "9...9...9...9..." };
inline constexpr const char* s47_c_h2[] = { "................", "5.5r5.5r5.5r5.5r" };
inline constexpr const char* s47_c_p1[] = { "3377337733773377" };
inline constexpr const char* s47_c_p2[] = { "...9............", "...9..........9." };
inline constexpr const char* s47_c_p3[] = { "................", "..........5....." };
inline constexpr const char* s47_c_p4[] = { "................", "..............6." };
inline constexpr KickSnare s47_ks[] = { { "x...x...x...x...", "...x..x....x..x." }, { "x...x...x...x...", "...x..x....x..x." }, { "x...x...x...x...", "...x..x..x.x..x." } };
inline constexpr Groove s48_grooves[] = {
    { "Base", 1, { "x.......x.......", nullptr, "....x.......x...", nullptr, "7.7.7.7.7.7.7.7.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "9.9..9.9.9..9.9." } },
    { "Fela", 2, { "x.....x...x.....", nullptr, "....x.......x...", nullptr, "7.77.77.7.77.77.", nullptr, nullptr, nullptr, nullptr, nullptr, "...5..5....5..5.", "9.9..9.9.9..9.9." } },
    { "Lagos", 3, { "x.....x.x.....x.", nullptr, "....x..x....x...", "..2.......2.....", "7777777777777777", nullptr, nullptr, nullptr, "3535353535353535", nullptr, "...5..5....5..5.", "9.9..9.9.9..9.9." } },
    { "Sommet", 5, { "x..x..x.x..x..x.", nullptr, "....x..x....x..x", ".2..2.....2..2..", "7777777777777r77", nullptr, "..............6.", nullptr, "3535353535353535", "....9.......9...", ".5.5..5..5.5..5.", "9.9..9.9.9..9.9." } },
};
inline constexpr KickSnare s48_ks[] = { { "x......x..x..x..", "....x.......x..." }, { "x.x...xx..x..x..", "....x....x..x..." } };
inline constexpr Groove s49_grooves[] = {
    { "One drop", 1, { "........x.......", nullptr, "........x.......", nullptr, "7.5.7.5.7.5.7.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Rim", 2, { "........x.......", nullptr, "........x.......", nullptr, "7.5.7.5.7.5.7.5.", nullptr, nullptr, nullptr, nullptr, nullptr, "......5.....5...", nullptr } },
    { "Skank", 3, { "........x.......", nullptr, "........x.......", "..........2.....", "7.57.5.57.5.7.57", nullptr, nullptr, nullptr, "3.3.3.3.3.3.3.3.", nullptr, "......5.....5...", nullptr } },
    { "Steppers", 5, { "x...x...x...x...", nullptr, "........x.......", ".2...2....2...2.", "7.57.5.57.5.7.57", nullptr, "..............6.", nullptr, "3333333333333333", nullptr, "...5..5.....5...", "....4.......4..." } },
};
inline constexpr KickSnare s49_ks[] = { { "........x.......", "........x......." }, { "....x.......x...", "........x......." } };
inline constexpr Groove s50_grooves[] = {
    { "Vide", 1, { "x...............", nullptr, "........x.......", nullptr, "....9.......9...", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "......5........." } },
    { "Pas", 2, { "x.........x.....", nullptr, "........x.......", nullptr, "9...9...9...9...", nullptr, nullptr, nullptr, "..5...5...5...5.", nullptr, nullptr, "...........5...." } },
    { "Rebond", 3, { "x......x..x.....", nullptr, "........x.......", "..............3.", "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, "...5......5.....", "......5.......5." } },
    { "Roulant", 4, { "x.....x...x..x..", nullptr, "........x.......", ".....3.......3..", "9.5.9.5t9.5.9.5.", nullptr, "..............6.", nullptr, "3535353535353535", nullptr, "...5......5..5..", nullptr } },
    { "Lourd", 5, { "x..x......x..x..", nullptr, "........x.....x.", "...3...3.....3..", "9r5.9.5.9r5.9.t.", nullptr, "......6.......6.", nullptr, "3535353535353535", nullptr, "...5..5...5..5..", "......5.......5." } },
};
inline constexpr const char* s50_c_h[] = { "9...9...9...9...", "9.5.9.5.9.5.9.5." };
inline constexpr const char* s50_c_o[] = { "..............6." };
inline constexpr const char* s50_c_p3[] = { "...5......5.....", "...5..5...5....." };
inline constexpr const char* s50_c_p4[] = { "......5.......5.", "...........5...." };
inline constexpr KickSnare s50_ks[] = { { "x.........x.....", "........x......." }, { "x.....x.........", "........x.....x." } };
inline constexpr Groove s51_grooves[] = {
    { "Fumée", 1, { "x.........x.....", nullptr, "....x.......x...", nullptr, "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Bristol", 2, { "x......x..x.....", nullptr, "....x.......x...", ".......3......3.", "9.5.9.5.9.5.9.5.", nullptr, nullptr, nullptr, nullptr, "...........4....", nullptr, nullptr } },
    { "Bande", 3, { "x.....x...x..x..", nullptr, "....x.......x...", "..3....3.3....3.", "9.6.9.669.6.9.6.", nullptr, "..............6.", nullptr, "..4...4...4...4.", nullptr, "....6.......6...", nullptr } },
    { "Lourd", 4, { "x..x..x...x.....", nullptr, "....x.......x.x.", "..3..3.3.3...3..", "9.6.9.6t9.6.9.6.", nullptr, "......5.......5.", nullptr, "3535353535353535", "...4......4.....", "....6.......6...", nullptr } },
    { "Massif", 5, { "x..x..x.x.x..x..", nullptr, "....x..3....x.x.", "..3..3.3.3...3.3", "9.6r9.6t9.6.9r6.", nullptr, "......5.......5.", nullptr, "3535353535353535", "...4..4...4.....", "....6.......6..6", nullptr } },
    { "Nuit droite", 1, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "..6...6...6...6.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Sillon", 2, { "x...x...x...x...", nullptr, "....x.......x...", ".......3.......3", "7.4.7.4.7.4.7.4.", nullptr, nullptr, nullptr, nullptr, "...........4....", nullptr, nullptr } },
    { "Port", 3, { "x...x...x...x...", nullptr, "....x.......x...", "..3....3.3....3.", "7.5.7.557.5.7.5.", nullptr, nullptr, nullptr, "..4...4...4...4.", nullptr, "......5.......5.", nullptr } },
    { "Docks", 4, { "x...x...x...x...", nullptr, "....x.......x...", "..3..3.3.3...3..", "7.5.7.5t7.5.7.5.", nullptr, "......5.......5.", nullptr, "3535353535353535", "...4......4.....", nullptr, nullptr } },
    { "Orage", 5, { "x...x...x...x...", nullptr, "....x.......x..x", "..3..3.3.3...3..", "7.5r7.5t7.5.7r5.", nullptr, "......6.......6.", nullptr, "3535353535353535", "...4..4...4.....", "......6.......6.", nullptr } },
};
inline constexpr const char* s51_c_g[] = { ".......3......3.", "..3....3.3....3." };
inline constexpr const char* s51_c_h[] = { "9.5.9.5.9.5.9.5.", "9.6.9.669.6.9.6." };
inline constexpr const char* s51_c_o[] = { "..............6." };
inline constexpr const char* s51_c_p2[] = { "...........4....", "...4......4....." };
inline constexpr const char* s51_c_p3[] = { "....6.......6..." };
inline constexpr KickSnare s51_ks[] = { { "x......x..x.....", "....x.......x..." }, { "x.........x..x..", "....x.......x..." } };
inline constexpr Groove s52_grooves[] = {
    { "Robot", 1, { "x.....x...x.....", nullptr, "....x.......x...", nullptr, "9.9.9.9.9.9.9.9.", nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr, nullptr } },
    { "Planète", 2, { "x.....x..x......", nullptr, "....x.......x...", nullptr, "9595959595959595", nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr, "..5...5...5..5.." } },
    { "Break", 3, { "x.....x...x..x..", nullptr, "....x.......x..3", nullptr, "9595959595959595", nullptr, "..6.......6.....", nullptr, nullptr, nullptr, "...........5.5..", "..5...5...5..5.." } },
    { "Glitch", 4, { "x..x..x...x..x..", nullptr, "....x.......x.x.", nullptr, "959595r5959595r5", nullptr, "..6.......6.....", nullptr, nullptr, nullptr, "......5....5.5.5", "..5..5..5.5..5.." } },
    { "Assaut", 5, { "x..x..x.x.x..x..", nullptr, "....x..3....x.x3", nullptr, "95r595959595r595", nullptr, "..6.......6...6.", nullptr, "....9.......9...", nullptr, "......5....5.555", "..5..5..5.5..5.." } },
    { "Usine", 1, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "..7...7...7...7.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
    { "Circuit", 2, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "5.7.5.7.5.7.5.7.", nullptr, nullptr, nullptr, "....9.......9...", nullptr, nullptr, "..5...5...5..5.." } },
    { "Moteur", 3, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "5575557555755575", nullptr, "..6...6...6...6.", nullptr, nullptr, nullptr, "...........5.5..", "...5..5...5..5.." } },
    { "Signal", 4, { "x...x...x...x...", nullptr, "....x.......x...", nullptr, "557555r5557555r5", nullptr, "..6...6...6...6.", nullptr, "....9.......9...", nullptr, "......5....5.5.5", "..5..5..5.5..5.." } },
    { "Surcharge", 5, { "x...x...x...x...", nullptr, "....x.......x.x3", nullptr, "55r5557555r5557r", nullptr, "..7...7...7...7.", nullptr, "....9.......9...", nullptr, "......5....5.555", "..5..5..5.5..5.." } },
};
inline constexpr const char* s52_c_h[] = { "9595959595959595", "9.9.9.9.9.9.9.9." };
inline constexpr const char* s52_c_o[] = { "..6.......6....." };
inline constexpr const char* s52_c_p1[] = { "....9.......9..." };
inline constexpr const char* s52_c_p4[] = { "..5...5...5..5..", "..5..5..5.5..5.." };
inline constexpr KickSnare s52_ks[] = { { "x.........x.....", "....x.......x..." }, { "x.x.......x.....", "....x.......x..." } };
inline constexpr Groove s53_grooves[] = {
    { "Fil", 1, { "x.....x.........", nullptr, "........x.......", nullptr, "9..5.9..5..9.5..", nullptr, nullptr, nullptr, nullptr, nullptr, "..4.......4.....", nullptr } },
    { "Grain", 2, { "x..x......x.....", nullptr, "......x.....x...", nullptr, "95..95.595..9.55", nullptr, nullptr, nullptr, "...........5....", ".5.......5......", nullptr, nullptr } },
    { "Éclat", 3, { "x..x...x..x.....", nullptr, "....x.....x...x.", ".3.....3..3.....", "9r..95.59.r.95.5", nullptr, nullptr, nullptr, nullptr, ".5..5....5...5..", nullptr, "......5.......5." } },
    { "Brisé", 4, { "x.x....x..x..x..", nullptr, "....x..x....x...", "..3..3....3..3.3", "9595r.959.95r.95", nullptr, ".......6........", nullptr, nullptr, ".5..5....5...5..", "..4.......4.....", "......5.......5." } },
    { "Fracas", 5, { "x.xx...x.xx..x..", nullptr, "....x..x..x.x..x", "..3..3....3..3.3", "9r95r.959r95r.9q", nullptr, ".......6.....6..", nullptr, "...........5....", ".5..5..5.5...5..", nullptr, "..5...5...5...5." } },
};
inline constexpr const char* s53_c_h[] = { "95..95.595..9.55", "9..5.9..5..9.5.." };
inline constexpr const char* s53_c_p2[] = { ".5.......5......", ".5..5....5...5.." };
inline constexpr const char* s53_c_p3[] = { "..4.......4....." };
inline constexpr KickSnare s53_ks[] = { { "x.........x.....", "....x.......x..." }, { "x.x.......x.....", "....x.......x..." } };
inline constexpr Groove s54_grooves[] = {
    { "Appel", 1, { "x.......x.x.....", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "9...5.5.9...5.5.", "9.9.99.9.9.99.9." } },
    { "Dununs", 2, { "x..x....x.x.....", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5.3.5.3.5.3.5.3.", nullptr, "9..55.9.9..55.9.", "9.9.99.9.9.99.9." } },
    { "Kuku", 3, { "x..x....x.x.....", "......4.......4.", "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5353535353535353", nullptr, "9.559.559.55.99.", "9..9..9..9.9..9." } },
    { "Réponse", 3, { "x.....x.x..x....", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5.3.5.3.5.3.5.3.", "....6.......6...", "..99.55...99.555", "9.9.99.9.9.99.9." } },
    { "Ronde", 4, { "x..x..x.x.x.....", "....4.......4...", "................", nullptr, nullptr, nullptr, nullptr, nullptr, "7353735373537353", "....6.......6...", "95595.5995595.59", "9.9.99.9.9.99.9." } },
    { "Transe", 5, { "x..x..x.x.x..x..", "....4.......4...", "................", "..3...3...3...3.", nullptr, nullptr, nullptr, nullptr, "7353735373537353", "....7..5....7..5", "955995599559r599", "9.9.99.9.9.99.99" } },
};
inline constexpr const char* s54_c_p1[] = { "5353535353535353", "7353735373537353" };
inline constexpr const char* s54_c_p3[] = { "9..55.9.9..55.9.", "9.559.559.55.99.", "..99.55...99.555" };
inline constexpr const char* s54_c_p4[] = { "9.9.99.9.9.99.9." };
inline constexpr KickSnare s54_ks[] = { { "x..x....x.x.....", "................" }, { "x.....x.x..x....", "................" } };
inline constexpr Groove s55_grooves[] = {
    { "Souffle", 1, { "x...............", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "........7.......", "....5.......5..." } },
    { "Don", 2, { "x.......x.x.....", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "....7.......7.7.", "..5...5...5...5." } },
    { "Don doko", 3, { "x...x.x.x.......", "..............5.", "................", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "..77..7...77..7.", "5...5...5...5.5." } },
    { "Ka", 3, { "x.......x.x.....", nullptr, "................", "..4...4...4...4.", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "....9.77....9.77", "5.555.555.555.55" } },
    { "Unisson", 4, { "x..x..x.x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "............8...", "9..9..9.9...9.77", "..5...5...5.5.5." } },
    { "Tempête", 5, { "x..x..x.x..x..x.", ".............5..", "................", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "....8.......8...", "9779779797797r77", "5.555.555.555.55" } },
};
inline constexpr const char* s55_c_p3[] = { "....7.......7.7.", "..77..7...77..7.", "9..9..9.9...9.77" };
inline constexpr const char* s55_c_p4[] = { "..5...5...5...5.", "5...5...5...5.5." };
inline constexpr KickSnare s55_ks[] = { { "x.......x.x.....", "................" }, { "x...x.x.x.......", "................" } };
inline constexpr Groove s56_grooves[] = {
    { "Veille", 1, { "x.......x.......", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "..3...3...3...3.", nullptr, "4...4...4...4...", nullptr } },
    { "Marche", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "..5...5...5...5.", nullptr, "..4...4...4...45", nullptr } },
    { "Coeur", 2, { "x..xx..xx..xx..x", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "....5.......5...", nullptr, "........7.......", "..............4." } },
    { "Cercle", 3, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "3.533.533.533.53", nullptr, "7..47..47..47.44", "......5.......5." } },
    { "Vision", 4, { "x..xx...x..xx...", "......3.......3.", "................", nullptr, nullptr, nullptr, nullptr, nullptr, "3535353535353535", nullptr, "7.447.447.447.44", "..5...5...5..5.." } },
    { "Feu", 5, { "x..xx..xx..xx.xx", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5355535553555355", "....6.......6...", "7447744774477r44", "..5..5..5..5..5." } },
};
inline constexpr const char* s56_c_p1[] = { "..5...5...5...5.", "3.533.533.533.53" };
inline constexpr const char* s56_c_p3[] = { "..4...4...4...45", "7..47..47..47.44" };
inline constexpr KickSnare s56_ks[] = { { "x...x...x...x...", "................" }, { "x..xx...x..xx...", "................" } };
inline constexpr Groove s57_grooves[] = {
    { "Maqsum nu", 1, { "x.......x.......", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "..9...9.....9...", nullptr } },
    { "Maqsum", 2, { "x.......x.......", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5...5...5...5...", nullptr, "..9.3.9.3.3.9.3.", nullptr } },
    { "Baladi", 3, { "x.x.....x.......", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5.335.335.335.33", nullptr, "....3.9.3.339.33", "..5...5...5...5." } },
    { "Malfuf", 3, { "x.....x.x.....x.", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5.335.335.335.33", nullptr, "...9..9.33.9..9.", "9..5..9.9..5..9." } },
    { "Ayoub", 4, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5335533553355335", nullptr, "...99..9...99.99", "..5...5...5...5." } },
    { "Solo", 5, { "x.......x..x....", "......4.........", "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5335533553355335", "....6.......6...", "3.99359933993r99", "..5.5.5...5.5.5." } },
};
inline constexpr const char* s57_c_p1[] = { "5.335.335.335.33", "5335533553355335" };
inline constexpr const char* s57_c_p3[] = { "..9.3.9.3.3.9.3.", "....3.9.3.339.33", "...9..9.33.9..9." };
inline constexpr KickSnare s57_ks[] = { { "x.......x.......", "................" }, { "x..x....x.......", "................" } };
inline constexpr Groove s58_grooves[] = {
    { "Tunnel", 1, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "..5...5...5...5.", nullptr, "...6.....6......", nullptr } },
    { "Peaux", 2, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "3.533.533.533.53", nullptr, "..6..6....6..6.6", nullptr } },
    { "Emboîté", 3, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..6...6...6...6.", nullptr, "3.533.533.533.53", nullptr, ".66..6.6.66..6..", "...5..5....5..5." } },
    { "Jungle", 4, { "x...x...x...x...", nullptr, "................", nullptr, nullptr, nullptr, "..6...6...6...6.", nullptr, "3595359535953595", "....6.......6...", "..66.6.6..66.66.", "5..5..5..5..5.5." } },
    { "Rouleau", 4, { "x...x...x...x...", "..............4.", "................", nullptr, nullptr, nullptr, nullptr, nullptr, "3595359535953595", nullptr, "6.66.66.6.66.666", "......5...5....." } },
    { "Rite", 5, { "x...x...x...x...", nullptr, "................", "...3..3....3..3.", nullptr, nullptr, "..7...7...7...7.", nullptr, "5595559555955595", "....7.......7..5", ".6696.696.66966r", "5..5..5..5..5.5." } },
};
inline constexpr const char* s58_c_p1[] = { "3.533.533.533.53", "3595359535953595" };
inline constexpr const char* s58_c_p3[] = { "..6..6....6..6.6", ".66..6.6.66..6..", "6.66.66.6.66.666" };
inline constexpr const char* s58_c_p4[] = { "...5..5....5..5.", "5..5..5..5..5.5." };
inline constexpr KickSnare s58_ks[] = { { "x...x...x...x...", "................" }, { "x...x...x...x...", "................" } };
inline constexpr Groove s59_grooves[] = {
    { "Surdo", 1, { "....x.......x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5335533553355335", nullptr, nullptr, nullptr } },
    { "Tamborim", 2, { "....x.......x...", nullptr, "................", nullptr, nullptr, nullptr, nullptr, nullptr, "5335533553355335", nullptr, nullptr, "9.9.9.99.9.9.99." } },
    { "Caixa", 3, { "....x.......x...", "x.......x.......", "................", "4335433543354335", nullptr, nullptr, nullptr, nullptr, "5335533553355335", nullptr, nullptr, "9.9.9.99.9.9.99." } },
    { "Terceira", 3, { "....x.......x..x", "x.......x.......", "................", "4..54..54..54..5", nullptr, nullptr, nullptr, nullptr, "5335533553355335", nullptr, "......7..7......", ".9.99.9.9.9.99.9" } },
    { "Défilé", 4, { "x...x...x...x..x", nullptr, "................", "5335533553355335", nullptr, nullptr, nullptr, nullptr, "7335733573357335", "......6.......6.", "..7..7..7.....77", "9.9.9.99.9.9.99." } },
    { "Carnaval", 5, { "x...x..xx...x.xx", nullptr, "......x.......x.", "5355535553555355", nullptr, nullptr, nullptr, nullptr, "7355735573557355", "....7..7....7.7.", "7..7..7.7..7..rr", "9.9.9.9999.9.999" } },
};
inline constexpr const char* s59_c_p1[] = { "5335533553355335", "7335733573357335" };
inline constexpr const char* s59_c_p3[] = { "......7..7......", "..7..7..7.....77" };
inline constexpr const char* s59_c_p4[] = { "9.9.9.99.9.9.99.", ".9.99.9.9.9.99.9" };
inline constexpr KickSnare s59_ks[] = { { "....x.......x...", "................" }, { "x...x.......x..x", "................" } };

inline constexpr Style styles[] = {
    {
        "Trap", "Trap / Drill", 140, 52, 16,
        false, false, true, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s0_grooves, 10, 0, 0.0,
        s0_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s0_c_g, 2 }, { s0_c_h, 4 }, { nullptr, 0 }, { s0_c_o, 2 }, { nullptr, 0 }, { s0_c_p1, 2 }, { s0_c_p2, 2 }, { s0_c_p3, 2 }, { s0_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, ".....r.......r..", nullptr, nullptr, nullptr, nullptr, nullptr, ".....5.........5", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Perc", "wood", 76 }, { "Cloche 808", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, "........9r9r9RqT", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Drill UK", "Trap / Drill", 142, 50, 16,
        false, false, false, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s1_grooves, 8, 0, 0.0,
        s1_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s1_c_g, 2 }, { s1_c_h, 4 }, { nullptr, 0 }, { s1_c_o, 2 }, { nullptr, 0 }, { s1_c_p1, 2 }, { s1_c_p2, 1 }, { s1_c_p3, 2 }, { s1_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, ".....r.....r....", nullptr, nullptr, nullptr, nullptr, nullptr, "..........5....5", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Perc", "wood", 76 }, { "Triangle", "tri", 81 } },
        { nullptr, nullptr, nullptr, "....3.4.3.4.5.56", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Phonk", "Trap / Drill", 130, 50, 16,
        false, false, true, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s2_grooves, 8, 0, 0.0,
        s2_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s2_c_h, 3 }, { nullptr, 0 }, { s2_c_o, 1 }, { nullptr, 0 }, { s2_c_p1, 1 }, { s2_c_p2, 2 }, { s2_c_p3, 2 }, { s2_c_p4, 3 } },
        { nullptr, nullptr, nullptr, nullptr, ".......r.......r", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Shaker", "shk", 70 }, { "Cowbell", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Boom bap", "Hip-hop", 90, 62, 16,
        false, false, false, true, false,
        1.5f,
        { 0, 0, 14, 8, 4, 0, 0, 0, 0, 0, 0, 0 },
        s3_grooves, 7, 0, 0.0,
        s3_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s3_c_g, 2 }, { s3_c_h, 3 }, { nullptr, 0 }, { s3_c_o, 2 }, { nullptr, 0 }, { s3_c_p1, 2 }, { s3_c_p2, 2 }, { s3_c_p3, 2 }, { s3_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tambourin", "tamb", 54 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Lo-fi", "Hip-hop", 82, 64, 16,
        false, false, false, true, false,
        1.5f,
        { 0, 0, 18, 10, 6, 0, 0, 0, 6, 0, 0, 0 },
        s4_grooves, 8, 0, 0.0,
        s4_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s4_c_g, 2 }, { s4_c_h, 3 }, { nullptr, 0 }, { s4_c_o, 2 }, { nullptr, 0 }, { s4_c_p1, 2 }, { s4_c_p2, 1 }, { s4_c_p3, 2 }, { s4_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Snap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tambourin", "tamb", 54 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Hip-hop", "Hip-hop", 92, 50, 16,
        false, false, false, true, false,
        1.5f,
        { 0, 0, 10, 0, 3, 0, 0, 0, 0, 0, 0, 0 },
        s5_grooves, 4, 0, 0.0,
        s5_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s5_c_p1, 2 }, { s5_c_p2, 2 }, { s5_c_p3, 2 }, { s5_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tambourin", "tamb", 54 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Downtempo", "Downtempo", 90, 56, 16,
        false, false, false, false, false,
        1.4f,
        { 0, 0, 10, 6, 0, 0, 0, 0, 4, 0, 0, 0 },
        s6_grooves, 6, 5, 0.5,
        s6_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s6_c_g, 2 }, { s6_c_h, 3 }, { nullptr, 0 }, { s6_c_o, 2 }, { nullptr, 0 }, { s6_c_p1, 2 }, { s6_c_p2, 2 }, { s6_c_p3, 2 }, { s6_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Rim", "rim", 37 }, { "Bongo", "conga", 63 }, { "Clave", "clave", 75 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Folktronica", "Downtempo", 105, 58, 16,
        false, false, false, false, false,
        1.4f,
        { 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 5, 4 },
        s7_grooves, 6, 5, 0.45,
        s7_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s7_c_g, 2 }, { s7_c_h, 3 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s7_c_p1, 3 }, { s7_c_p2, 2 }, { s7_c_p3, 3 }, { s7_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".......4.......4", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Tambourin", "tamb", 54 }, { "Clap", "clap", 39 }, { "Woodblock", "wood", 76 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "House", "House / Garage", 124, 54, 16,
        false, true, true, false, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 5, 3, 0, 0 },
        s8_grooves, 10, 0, 0.0,
        s8_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s8_c_h, 3 }, { nullptr, 0 }, { s8_c_o, 2 }, { nullptr, 0 }, { s8_c_p1, 2 }, { s8_c_p2, 2 }, { s8_c_p3, 2 }, { s8_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".......4.......5", "...4......5....4" },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Tom", "tom", 45 }, { "Perc", "conga", 63 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Deep house", "House / Garage", 120, 58, 16,
        false, true, true, false, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 5, 0 },
        s9_grooves, 8, 7, 1.0,
        s9_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s9_c_h, 2 }, { nullptr, 0 }, { s9_c_o, 2 }, { nullptr, 0 }, { s9_c_p1, 2 }, { s9_c_p2, 1 }, { s9_c_p3, 2 }, { s9_c_p4, 4 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".4.......4......", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Conga", "conga", 63 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Organic house", "House / Garage", 118, 57, 16,
        false, true, true, false, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 5, 4 },
        s10_grooves, 6, 7, 1.0,
        s10_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s10_c_h, 2 }, { nullptr, 0 }, { s10_c_o, 2 }, { nullptr, 0 }, { s10_c_p1, 2 }, { s10_c_p2, 2 }, { s10_c_p3, 3 }, { s10_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".4.......4......", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Rim", "rim", 37 }, { "Bongo", "conga", 63 }, { "Clave", "clave", 75 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "UK garage", "House / Garage", 132, 64, 16,
        false, false, false, false, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 6, 0 },
        s11_grooves, 8, 5, 0.4,
        s11_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s11_c_h, 2 }, { nullptr, 0 }, { s11_c_o, 2 }, { nullptr, 0 }, { s11_c_p1, 1 }, { s11_c_p2, 2 }, { s11_c_p3, 2 }, { s11_c_p4, 1 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".......5.......5", nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Cabasa", "cab", 69 }, { "Rim 1", "rim", 37 }, { "Rim 2", "rim2", 37 }, { "Clap", "clap", 39 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "UK bass", "House / Garage", 134, 58, 16,
        false, false, true, false, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s12_grooves, 6, 5, 0.35,
        s12_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s12_c_h, 2 }, { nullptr, 0 }, { s12_c_o, 2 }, { nullptr, 0 }, { s12_c_p1, 2 }, { s12_c_p2, 1 }, { s12_c_p3, 2 }, { s12_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Dance", "House / Garage", 137, 50, 16,
        false, true, true, false, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s13_grooves, 4, 7, 1.0,
        s13_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Techno", "Techno", 130, 50, 16,
        false, true, true, false, false,
        0.5f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s14_grooves, 10, 0, 0.0,
        s14_ks, 2,
        { { nullptr, 0 }, { s14_c_gk, 2 }, { nullptr, 0 }, { nullptr, 0 }, { s14_c_h, 1 }, { s14_c_h2, 2 }, { s14_c_o, 2 }, { nullptr, 0 }, { s14_c_p1, 2 }, { s14_c_p2, 2 }, { s14_c_p3, 2 }, { s14_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom 1", "tom", 45 }, { "Tom 2", "tomh", 47 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Dub techno", "Techno", 122, 52, 16,
        false, true, true, false, false,
        0.5f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 6 },
        s15_grooves, 8, 0, 0.0,
        s15_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s15_c_o, 1 }, { s15_c_r, 1 }, { s15_c_p1, 2 }, { s15_c_p2, 1 }, { s15_c_p3, 3 }, { s15_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Minimal", "Techno", 126, 54, 16,
        false, true, true, false, false,
        0.5f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s16_grooves, 4, 0, 0.0,
        s16_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s16_c_h, 2 }, { nullptr, 0 }, { s16_c_o, 2 }, { nullptr, 0 }, { nullptr, 0 }, { s16_c_p2, 2 }, { s16_c_p3, 2 }, { s16_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Perc", "conga", 63 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Hard techno", "Techno", 150, 50, 16,
        false, true, true, false, false,
        0.5f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s17_grooves, 4, 0, 0.0,
        s17_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s17_c_h, 2 }, { nullptr, 0 }, { s17_c_o, 2 }, { nullptr, 0 }, { nullptr, 0 }, { s17_c_p2, 1 }, { s17_c_p3, 2 }, { s17_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Industrial", "Techno", 130, 50, 16,
        false, true, true, false, false,
        0.5f,
        { 0, 0, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s18_grooves, 6, 0, 0.0,
        s18_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s18_c_g, 2 }, { s18_c_h, 3 }, { nullptr, 0 }, { s18_c_o, 2 }, { nullptr, 0 }, { s18_c_p1, 2 }, { s18_c_p2, 3 }, { s18_c_p3, 2 }, { s18_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, ".......r.......r", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Clap", "clap", 39 }, { "Métal", "bell", 56 }, { "Tom", "tom", 45 }, { "Rim", "rim", 37 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Trance", "Trance / Psy", 138, 50, 16,
        false, true, true, false, false,
        0.5f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s19_grooves, 8, 7, 1.0,
        s19_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s19_c_h, 2 }, { nullptr, 0 }, { s19_c_o, 2 }, { nullptr, 0 }, { s19_c_p1, 2 }, { s19_c_p2, 1 }, { s19_c_p3, 2 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Progressive", "Trance / Psy", 126, 52, 16,
        false, true, true, false, false,
        0.5f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s20_grooves, 4, 7, 1.0,
        s20_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s20_c_o, 1 }, { nullptr, 0 }, { s20_c_p1, 2 }, { s20_c_p2, 1 }, { s20_c_p3, 2 }, { s20_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Psytrance", "Trance / Psy", 145, 50, 16,
        false, true, true, false, false,
        0.5f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s21_grooves, 8, 7, 1.0,
        s21_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s21_c_h, 2 }, { nullptr, 0 }, { s21_c_o, 2 }, { nullptr, 0 }, { s21_c_p1, 2 }, { s21_c_p2, 1 }, { s21_c_p3, 2 }, { s21_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "........5.5.6.7R" },
    },
    {
        "Psydub", "Trance / Psy", 100, 56, 16,
        false, false, false, false, false,
        0.5f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s22_grooves, 6, 5, 0.4,
        s22_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s22_c_h, 2 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s22_c_p1, 1 }, { s22_c_p2, 1 }, { s22_c_p3, 2 }, { s22_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Dubstep", "Bass music", 140, 50, 16,
        false, false, true, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s23_grooves, 8, 0, 0.0,
        s23_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s23_c_h, 3 }, { nullptr, 0 }, { s23_c_o, 1 }, { nullptr, 0 }, { nullptr, 0 }, { s23_c_p2, 1 }, { s23_c_p3, 2 }, { s23_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Perc", "wood", 76 }, { "Rim", "rim", 37 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Riddim", "Bass music", 140, 50, 16,
        false, false, true, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s24_grooves, 4, 0, 0.0,
        s24_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s24_c_h, 2 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s24_c_p2, 1 }, { s24_c_p3, 1 }, { s24_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Perc", "wood", 76 }, { "Rim", "rim", 37 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Halftime", "Bass music", 170, 50, 16,
        false, false, true, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s25_grooves, 4, 0, 0.0,
        s25_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s25_c_g, 2 }, { s25_c_h, 2 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s25_c_p2, 1 }, { s25_c_p3, 2 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Perc", "wood", 76 }, { "Rim", "rim", 37 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Mid-tempo", "Bass music", 100, 50, 16,
        false, false, true, true, false,
        0.7f,
        { 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s26_grooves, 6, 5, 0.35,
        s26_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s26_c_g, 2 }, { s26_c_h, 3 }, { nullptr, 0 }, { s26_c_o, 2 }, { nullptr, 0 }, { s26_c_p1, 1 }, { s26_c_p2, 2 }, { s26_c_p3, 2 }, { s26_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Clap", "clap", 39 }, { "Métal", "bell", 56 }, { "Perc", "wood", 76 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Drum & bass", "Bass music", 174, 50, 16,
        false, false, true, true, false,
        0.7f,
        { 0, 0, 0, -4, 0, 0, 0, 0, 0, 0, 0, 0 },
        s27_grooves, 8, 0, 0.0,
        s27_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s27_c_g, 2 }, { s27_c_h, 2 }, { nullptr, 0 }, { s27_c_o, 2 }, { nullptr, 0 }, { s27_c_p1, 1 }, { s27_c_p2, 2 }, { s27_c_p3, 2 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Liquid", "Bass music", 172, 52, 16,
        false, false, true, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s28_grooves, 6, 0, 0.0,
        s28_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s28_c_g, 1 }, { s28_c_h, 2 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s28_c_p1, 1 }, { nullptr, 0 }, { s28_c_p3, 1 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Jungle", "Bass music", 170, 54, 16,
        false, false, false, true, false,
        0.7f,
        { 0, 0, 0, -3, 0, 0, 0, -2, 0, 0, 0, 0 },
        s29_grooves, 4, 0, 0.0,
        s29_ks, 4,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s29_c_g, 2 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s29_c_r, 1 }, { nullptr, 0 }, { nullptr, 0 }, { s29_c_p3, 1 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Breakbeat", "Bass music", 130, 54, 16,
        false, false, true, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s30_grooves, 8, 0, 0.0,
        s30_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s30_c_g, 2 }, { s30_c_h, 2 }, { nullptr, 0 }, { s30_c_o, 1 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Rock", "Rock / Métal", 105, 50, 16,
        false, false, false, false, false,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s31_grooves, 8, 0, 0.0,
        s31_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Tom haut", "tomh", 50 }, { "Rim", "rim", 37 }, { "Tom basse", "toml", 41 }, { "Crash", "crash", 49 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Métal", "Rock / Métal", 170, 50, 16,
        false, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s32_grooves, 8, 0, 0.0,
        s32_ks, 5,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s32_c_h, 2 }, { nullptr, 0 }, { s32_c_o, 1 }, { s32_c_r, 2 }, { nullptr, 0 }, { s32_c_p2, 2 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Tom haut", "tomh", 50 }, { "China", "crash", 52 }, { "Tom basse", "toml", 41 }, { "Crash", "crash", 49 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Funk", "Funk / Soul", 100, 50, 16,
        false, false, false, false, false,
        1.5f,
        { 0, 0, 0, 0, -3, 0, 0, 0, 0, 0, 0, 0 },
        s33_grooves, 4, 5, 0.3,
        s33_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s33_c_p1, 2 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Tambourin", "tamb", 54 }, { "Rim", "rim", 37 }, { "Tom basse", "toml", 41 }, { "Crash", "crash", 49 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Soul", "Funk / Soul", 102, 50, 16,
        true, false, false, false, false,
        1.5f,
        { 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        nullptr, 0, 0, 0.0,
        s34_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s34_c_p1, 2 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Tambourin", "tamb", 54 }, { "Rim", "rim", 37 }, { "Tom basse", "toml", 41 }, { "Crash", "crash", 49 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Maqsum", "Doum-tek", 100, 54, 16,
        false, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -3, 0 },
        nullptr, 0, 0, 0.0,
        s35_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s35_c_h, 1 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s35_c_p1, 2 }, { s35_c_p2, 2 }, { s35_c_p3, 2 }, { s35_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Riq", "tamb", 54 }, { "Clap", "clap", 39 }, { "Ka", "ka", 60 }, { "Sagat", "zill", 81 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "4545454556565RqT", nullptr },
    },
    {
        "Saïdi", "Doum-tek", 110, 54, 16,
        true, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -3, 0 },
        nullptr, 0, 0, 0.0,
        s36_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s36_c_h, 1 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s36_c_p1, 2 }, { s36_c_p2, 2 }, { s36_c_p3, 2 }, { s36_c_p4, 1 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Riq", "tamb", 54 }, { "Clap", "clap", 39 }, { "Ka", "ka", 60 }, { "Sagat", "zill", 81 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "4545454556565RqT", nullptr },
    },
    {
        "Karşılama", "Aksak (boiteux)", 120, 50, 18,
        false, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        nullptr, 0, 0, 0.0,
        s37_ks, 3,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s37_c_h, 1 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s37_c_p2, 2 }, { s37_c_p3, 2 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Riq", "tamb", 54 }, { "Clap", "clap", 39 }, { "Ka", "ka", 60 }, { "Sagat", "zill", 81 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "..........4545RqTq", nullptr },
    },
    {
        "Shesh-o-hasht", "Ternaire", 105, 50, 12,
        true, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        nullptr, 0, 0, 0.0,
        s38_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Jingles", "shk", 54 }, { "Clap", "clap", 39 }, { "Frappes", "conga", 63 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Dadra", "Ternaire", 90, 52, 12,
        true, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        nullptr, 0, 0, 0.0,
        s39_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Jingles", "shk", 54 }, { "Clap", "clap", 39 }, { "Frappes", "conga", 63 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Keherwa", "Doum-tek", 95, 52, 16,
        true, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        nullptr, 0, 0, 0.0,
        s40_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s40_c_p1, 1 }, { s40_c_p2, 2 }, { s40_c_p3, 2 }, { s40_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Na", "ka", 60 }, { "Ti-ka", "rim", 37 }, { "Ge (bayan)", "doum", 64 }, { "Manjira", "zill", 81 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Shuffle", "Ternaire", 110, 50, 12,
        false, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        nullptr, 0, 0, 0.0,
        s41_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Jingles", "shk", 54 }, { "Clap", "clap", 39 }, { "Frappes", "conga", 63 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Blues 12/8", "Ternaire", 70, 50, 12,
        false, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        nullptr, 0, 0, 0.0,
        s42_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Jingles", "shk", 54 }, { "Clap", "clap", 39 }, { "Frappes", "conga", 63 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Half-time shuffle", "Ternaire", 90, 50, 12,
        true, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        nullptr, 0, 0, 0.0,
        s43_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Jingles", "shk", 54 }, { "Clap", "clap", 39 }, { "Frappes", "conga", 63 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Bembé", "Ternaire", 115, 50, 12,
        false, false, false, false, true,
        1.3f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        nullptr, 0, 0, 0.0,
        s44_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s44_c_p1, 1 }, { nullptr, 0 }, { s44_c_p3, 2 }, { s44_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, true },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Conga", "conga", 63 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Afro house", "Syncopes", 122, 56, 16,
        false, true, true, false, false,
        1.0f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 0 },
        s45_grooves, 6, 0, 0.0,
        s45_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s45_c_p1, 2 }, { nullptr, 0 }, { s45_c_p3, 3 }, { s45_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".4.......4......", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, true },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Conga", "conga", 63 }, { "Clave", "clave", 75 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Amapiano", "Syncopes", 112, 58, 16,
        false, false, false, false, false,
        1.0f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 4 },
        s46_grooves, 6, 0, 0.0,
        s46_ks, 3,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s46_c_o, 1 }, { nullptr, 0 }, { s46_c_p1, 1 }, { s46_c_p2, 2 }, { s46_c_p3, 2 }, { s46_c_p4, 3 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "...........5...5" },
        { false, false, false, false, false, false, false, false, false, false, true, false },
        { { "Shaker", "shk", 70 }, { "Rim", "rim", 37 }, { "Clave", "clave", 75 }, { "Log drum", "log", 45 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Dembow", "Syncopes", 98, 50, 16,
        false, false, false, false, true,
        1.0f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s47_grooves, 8, 0, 0.0,
        s47_ks, 3,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s47_c_h, 1 }, { s47_c_h2, 2 }, { nullptr, 0 }, { nullptr, 0 }, { s47_c_p1, 1 }, { s47_c_p2, 2 }, { s47_c_p3, 2 }, { s47_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Timbale", "tomh", 65 } },
        { nullptr, nullptr, nullptr, "4.5.5.6.6.7.7889", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Afrobeat", "Syncopes", 98, 50, 16,
        false, false, false, false, false,
        1.0f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0 },
        s48_grooves, 4, 0, 0.0,
        s48_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Conga", "conga", 63 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Reggae one drop", "Syncopes", 126, 50, 16,
        false, false, false, false, false,
        1.0f,
        { 8, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s49_grooves, 4, 0, 0.0,
        s49_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Conga", "conga", 63 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Deep dubstep", "Bass music", 140, 50, 16,
        false, false, false, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s50_grooves, 5, 0, 0.0,
        s50_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s50_c_h, 2 }, { nullptr, 0 }, { s50_c_o, 1 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s50_c_p3, 2 }, { s50_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Woodblock", "wood", 76 }, { "Rim", "rim", 37 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Trip-hop", "Downtempo", 88, 58, 16,
        false, false, false, false, false,
        1.4f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s51_grooves, 5, 5, 0.25,
        s51_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s51_c_g, 2 }, { s51_c_h, 2 }, { nullptr, 0 }, { s51_c_o, 1 }, { nullptr, 0 }, { nullptr, 0 }, { s51_c_p2, 2 }, { s51_c_p3, 1 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Rim", "rim", 37 }, { "Tambourin", "tamb", 54 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Électro", "Techno", 128, 52, 16,
        false, false, false, false, false,
        0.5f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s52_grooves, 5, 5, 0.35,
        s52_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s52_c_h, 2 }, { nullptr, 0 }, { s52_c_o, 1 }, { nullptr, 0 }, { s52_c_p1, 1 }, { nullptr, 0 }, { nullptr, 0 }, { s52_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Clap", "clap", 39 }, { "Rim", "rim", 37 }, { "Tom", "tom", 45 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "IDM / Glitch", "Bass music", 120, 50, 16,
        false, false, false, true, false,
        0.7f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s53_grooves, 5, 0, 0.0,
        s53_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s53_c_h, 2 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s53_c_p2, 2 }, { s53_c_p3, 1 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Clap", "clap", 39 }, { "Clic", "rim2", 37 }, { "Triangle", "tri", 81 }, { "Woodblock", "wood", 76 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Djembé", "Tribal", 116, 54, 16,
        false, false, false, false, false,
        1.4f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s54_grooves, 6, 0, 0.0,
        s54_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s54_c_p1, 2 }, { nullptr, 0 }, { s54_c_p3, 3 }, { s54_c_p4, 1 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "..3..4...3..4..3", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, true },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Conga", "conga", 63 }, { "Cloche", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Taïko", "Tribal", 88, 50, 16,
        false, false, false, false, false,
        1.4f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s55_grooves, 6, 0, 0.0,
        s55_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s55_c_p3, 3 }, { s55_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".......3.......3", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Bambou", "shk", 70 }, { "Mains", "clap", 39 }, { "Taïko", "conga", 63 }, { "Claves de bois", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Chamane", "Tribal", 96, 50, 16,
        false, false, false, false, false,
        1.4f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s56_grooves, 6, 0, 0.0,
        s56_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s56_c_p1, 2 }, { nullptr, 0 }, { s56_c_p3, 2 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".2...2...2...2..", nullptr, nullptr, nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Hochet", "shk", 70 }, { "Mains", "clap", 39 }, { "Tambour cadre", "conga", 63 }, { "Os", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Derbouka", "Tribal", 104, 50, 16,
        false, false, false, false, false,
        1.4f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s57_grooves, 6, 0, 0.0,
        s57_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s57_c_p1, 2 }, { nullptr, 0 }, { s57_c_p3, 3 }, { nullptr, 0 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".3.3.3.3.3.3.3.3", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Riq", "shk", 54 }, { "Mains", "clap", 39 }, { "Derbouka", "conga", 63 }, { "Zills", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Tribal techno", "Tribal", 130, 52, 16,
        false, true, false, false, false,
        1.4f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s58_grooves, 6, 0, 0.0,
        s58_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s58_c_p1, 2 }, { nullptr, 0 }, { s58_c_p3, 3 }, { s58_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".3..3..3.3..3..3", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, false },
        { { "Shaker", "shk", 70 }, { "Clap", "clap", 39 }, { "Conga", "conga", 63 }, { "Bois", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
    {
        "Batucada", "Tribal", 128, 56, 16,
        false, false, false, false, false,
        1.4f,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        s59_grooves, 6, 0, 0.0,
        s59_ks, 2,
        { { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { nullptr, 0 }, { s59_c_p1, 2 }, { nullptr, 0 }, { s59_c_p3, 2 }, { s59_c_p4, 2 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, ".....4.......4..", nullptr },
        { false, false, false, false, false, false, false, false, false, false, false, true },
        { { "Ganzá", "shk", 70 }, { "Mains", "clap", 39 }, { "Repique", "conga", 63 }, { "Agogô", "bell", 56 } },
        { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
    },
};
inline constexpr int nbStyles = 60;
} // namespace dds::donnees
