// Acid : des lignes facon 303 tirees d'un corpus de motifs en degres (16 doubles croches). On n'en rejoue aucun : on
// en garde les statistiques (ou tombent les silences, les accents, les slides, les sauts d'octave, quelle note suit
// quelle note) et on ecrit une ligne neuve qui leur ressemble. Les SILENCES sont un reglage a part (demande de Zomban) :
// a 0 la ligne roule, au milieu elle respire comme le corpus, en haut elle est pleine de trous.
//
// Le corpus (188 motifs, 11 familles) est ecrit pour Droz (motifs originaux, dans l'esprit des lignes acid house et acid techno : pedale sur la
// fondamentale, octaves, accents en contretemps, slides vers la note suivante). Une famille = un caractere.
//
// Ecriture d'un pas : "." silence ; sinon [A]<pas>[^|v][~] : A accent, pas de gamme depuis la fondamentale de l'accord
// (peut etre negatif), ^ octave au-dessus, v octave au-dessous, ~ slide (la note se lie a la suivante).
#pragma once

#include "hasard.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <string>
#include <vector>

namespace droz::gen
{
struct PasAcid
{
    bool note = false;
    int pas = 0;       // pas de gamme depuis la fondamentale
    int octave = 0;    // -1, 0, +1
    bool accent = false;
    bool slide = false;
};

using MotifAcid = std::array<PasAcid, 16>;

// L'ordre est celui des jeux du role Acid d'Orbiter : ne jamais le changer, ajouter au bout.
enum class FamilleAcid : int { tout = 0, classique, roulant, minimal, squelch, melodique, hypnotique,
                               acidTechno, acidTrance, dubAcid, psy, electro };
inline constexpr int nbFamillesAcid = 12;
inline constexpr const char* nomsFamillesAcid[nbFamillesAcid] = { "Tout le corpus", "Classique", "Roulant", "Minimal", "Squelch",
                                                                   "M\xC3\xA9lodique", "Hypnotique", "Acid techno", "Acid trance",
                                                                   "Dub acid", "Psy", "Electro" };

struct EntreeCorpus
{
    FamilleAcid famille;
    const char* pas;
};

inline constexpr EntreeCorpus corpusAcid[] = {
    { FamilleAcid::classique, "A0 0 0^ 0 . 0 A0^~ 0 0 . A2 0 0^ . 0 -1" },
    { FamilleAcid::classique, "A0 . 0 0^~ 0 . 0 2 A0 . 0^ 0 . 4 A0 0" },
    { FamilleAcid::classique, "A0 0~ 2 0 . 0^ A0 . 0 4~ 2 . A0^ 0 0 -2" },
    { FamilleAcid::classique, "A0 . 2 . A0^ 0 . 0 A4 . 2~ 0 . 0^ A0 ." },
    { FamilleAcid::roulant, "A0 0 0 0^ 0 0 A0 0 0 0^~ 0 0 A0 0 2 0" },
    { FamilleAcid::roulant, "A0 0^ 0 0 A0 0^ 0 2 A0 0^ 0 0 A0 0^~ 2 4" },
    { FamilleAcid::roulant, "0 A0 0 0^~ 0 A0 0 0 0 A0 2 0^ 0 A0 0 -1" },
    { FamilleAcid::roulant, "A0 0 2 0 A0^ 0 2 0 A0 0 4 0 A0^ 2~ 0 -2" },
    { FamilleAcid::minimal, "A0 . . 0 . . A0 . . 0^ . . . . 0 ." },
    { FamilleAcid::minimal, "A0 . . . 0~ 0^ . . A0 . . . . . 0 ." },
    { FamilleAcid::minimal, ". . A0 . . . 0 . . . A0^ . . . . 0" },
    { FamilleAcid::minimal, "A0 . 0 . . . . 0^ . . A0 . . . -1 ." },
    { FamilleAcid::squelch, "A0^ 0 A0^~ 0 . 0v A0^ 0 0^ . A0v 0^~ 0 . A0^ 0" },
    { FamilleAcid::squelch, "A0 0^~ 0v . A0^ . 0v~ 0^ A0 . 0^ 0v~ 0 A0^ . 0" },
    { FamilleAcid::squelch, "A0v~ 0 0^ A0^ . 0v 0^~ 0 A2^ 0 . 0v A0^~ 0 0^ ." },
    { FamilleAcid::squelch, "0 A0^ 0v A0^~ 0^ . A0v 0 0^ A0^ 0v . 0 A0^~ 0 0v" },
    { FamilleAcid::melodique, "A0 2 4 2~ 0 . A4 3 2 . A0 -1 0 2 A4~ 2" },
    { FamilleAcid::melodique, "A0 . 2 3~ 4 . A6 4 2 . A3~ 2 0 . -2 0" },
    { FamilleAcid::melodique, "A0 4 2 0 A-1 0 2 . A4 5~ 4 2 A0 . -3 -1" },
    { FamilleAcid::melodique, "A2 0 . 4 A2~ 0 -1 0 A4 . 2 0 A-2~ 0 2 ." },
    { FamilleAcid::hypnotique, "A0 0 0^ 0 A0 0 0^ 0 A0 0 0^ 0 A0 0 0^~ 1" },
    { FamilleAcid::hypnotique, "A0 . 0 1~ 0 . A0 . 0 . 0 1~ A0 . 0 ." },
    { FamilleAcid::hypnotique, "A0 0~ 0^ . A0 0~ 0^ . A0 0~ 0^ . A0 0 -1 ." },
    { FamilleAcid::hypnotique, "A0 . A0 . 0^ . A0 . 0 . A0 0^ . 0 A0 ." },
    // 21/12 : corpus agrandi (demande de Zomban), toujours ecrit pour Droz, et cinq familles de plus
    { FamilleAcid::classique, "A0 0 . 0 0^ . A0 0 . 2 0 . A0^ 0 -1 0" },
    { FamilleAcid::classique, "A0 . 0^ 0 . A0 . 0 0~ 2 . 0 A0 . 0^ ." },
    { FamilleAcid::classique, "A0 0 2~ 0 . A0 0^ . 0 . A4 2 0 . 0 -2" },
    { FamilleAcid::classique, "0 A0 . 0 0^~ 0 . A0 0 . 0 2 A0 . 0 0^" },
    { FamilleAcid::classique, "A0 . . 0 0 A0^ . 0 . 0 A2~ 0 . 0 0^ 0" },
    { FamilleAcid::classique, "A0 0 0^ . A2 0 . 0 A0 . 0^ 0 . A4~ 2 0" },
    { FamilleAcid::classique, "A0 . 0 0 A0^~ 0 . 0 A0 . -1 0 . 0^ A0 ." },
    { FamilleAcid::classique, "A0 0~ 0^ 0 . 0 A0 . 2 0 . A0 0 0^ . -2" },
    { FamilleAcid::classique, "A0 . 4 . A0 . 2 . A0^ 0 . 0 A-1 . 0 ." },
    { FamilleAcid::classique, "A0 0 . A0^ . 0 2 . A0 0 . A0^ . 0 4~ 2" },
    { FamilleAcid::classique, "0 0 A0 . 0^ 0 A0 . 0 0 A2 . 0^ 0 A0 ." },
    { FamilleAcid::classique, "A0 . 0 2 0 . A0^ 0 . 0 2~ 3 A0 . 0 ." },
    { FamilleAcid::classique, "A0 0^ . 0 0 . A0 0^ . 0 A-2 . 0 0^ . 0" },
    { FamilleAcid::classique, "A0 . 0~ 0^ 0 . A0 . 0 0 . A4 2 0 . 0" },
    { FamilleAcid::roulant, "A0 0 0 0 A0^ 0 0 0 A0 0 0 0 A0^ 0 2 0" },
    { FamilleAcid::roulant, "A0 0 0^ 0 0 0 A0 0 0^ 0 0 0 A0 0 0^~ 0" },
    { FamilleAcid::roulant, "0 A0 0 0 0 A0^ 0 0 0 A0 0 0 0 A2 0 0" },
    { FamilleAcid::roulant, "A0 0 2 0 0 0 A0 2 0 0 A0^ 0 2 0 0 -1" },
    { FamilleAcid::roulant, "A0 0 0 0^~ 0 0 A0 0 0 0 0^~ 0 A0 0 0 -2" },
    { FamilleAcid::roulant, "A0 0^ 0 0^ A0 0^ 0 0^ A0 0^ 0 0^ A0 0^ 2 0^" },
    { FamilleAcid::roulant, "0 0 A0 0 0 0 A0 0 0 0 A0^ 0 0 0 A0 0" },
    { FamilleAcid::roulant, "A0 0 0 -1 A0 0 0 -1 A0 0 0 -2 A0 0 2 0" },
    { FamilleAcid::roulant, "A0 0 0 0 0 0^ A0 0 0 0 0 0^ A0 0 4~ 2" },
    { FamilleAcid::roulant, "A0 2 0 0 A0 2 0 0 A0 3 0 0 A0 2~ 0 0" },
    { FamilleAcid::roulant, "A0 0 0 0 A0 0 0^ 0 A0 0 0 0 A0 0 0^~ 0v" },
    { FamilleAcid::roulant, "0 A0 0^ 0 0 A0 0^ 0 0 A0 0^ 0 0 A0 0^ 2" },
    { FamilleAcid::roulant, "A0 0 0 0 A2 0 0 0 A0 0 0 0 A-1 0 0 0" },
    { FamilleAcid::roulant, "A0 0~ 0 0 A0 0~ 0 0 A0 0~ 0 0 A0 0 0^ 0" },
    { FamilleAcid::minimal, "A0 . . . . . 0 . . . . . A0 . . ." },
    { FamilleAcid::minimal, ". . . A0 . . . . . . . A0 . . . ." },
    { FamilleAcid::minimal, "A0 . . 0^ . . . . A0 . . . . . 0 ." },
    { FamilleAcid::minimal, "A0 . . . . 0~ 0^ . . . A0 . . . . ." },
    { FamilleAcid::minimal, ". . A0 . . . . . . . A0^ . . . . ." },
    { FamilleAcid::minimal, "A0 . . . A0 . . . . . . 0 . . . ." },
    { FamilleAcid::minimal, "A0 . . . . . . . 0 . . . . 0^ . ." },
    { FamilleAcid::minimal, ". A0 . . . A0 . . . A0 . . . . . ." },
    { FamilleAcid::minimal, "A0 . . . . . . 0 . . . . . . -1 ." },
    { FamilleAcid::minimal, "A0 . . 0 . . . . . . . . A0^ . . ." },
    { FamilleAcid::minimal, ". . . . A0 . . . . . . . A0 . 0 ." },
    { FamilleAcid::minimal, "A0 . . . 0~ 2 . . . . . . . . . ." },
    { FamilleAcid::minimal, "A0 . . . . . . . A0^ . . . . . . ." },
    { FamilleAcid::minimal, ". . A0 . . 0 . . . . A0 . . 0 . ." },
    { FamilleAcid::squelch, "A0^ 0v A0^ 0v . A0^ 0v 0 A0^ . 0v~ 0^ A0 0v . 0^" },
    { FamilleAcid::squelch, "A0v 0^ . A0v~ 0^ 0 . A0^ 0v . A0 0^~ 0v . A0^ ." },
    { FamilleAcid::squelch, "0v A0^~ 0 0v . A0^ 0v 0^ . A0v~ 0^ . A0^ 0v 0 ." },
    { FamilleAcid::squelch, "A0^ . A0v~ 0^ . 0 A0^ 0v . A0^~ 0v . 0^ A0 . 0v" },
    { FamilleAcid::squelch, "A0 0^ 0v A0^~ 0 . 0v A0^ . 0 0^~ 0v A0 . 0^ 0v" },
    { FamilleAcid::squelch, "A0v~ 0^ 0v A0^ . A0v 0^~ 0 . A0^ 0v . A0v~ 0^ . 0" },
    { FamilleAcid::squelch, "A0^~ 0v 0^ . A0^ 0v . A0^~ 0 0v . A0^ . 0v 0^ ." },
    { FamilleAcid::squelch, "A0 . A0^ 0v~ 0^ . A0 0v 0^ . A0^~ 0v 0 . A0^ 0v" },
    { FamilleAcid::squelch, "0^ A0v . 0^~ 0v A0^ . 0 0v~ 0^ A0 . 0v A0^ . 0" },
    { FamilleAcid::squelch, "A0^ 0 0v . A0^~ 0v 0^ . A0^ 0 0v . A2^~ 0v 0 ." },
    { FamilleAcid::squelch, "A0v 0 0^ A0^~ 0v . A0 0^ 0v A0^~ 0 . A0v 0^ . 0^" },
    { FamilleAcid::squelch, "A0^ 0v . A0^ 0v . A0^~ 0v 0^ . A0 0v . A0^ 0v ." },
    { FamilleAcid::squelch, "0 A0^~ 0v 0 A0^ . 0v~ 0^ 0 A0^~ 0v . 0 A0^ 0v ." },
    { FamilleAcid::squelch, "A0^ . 0v A0^~ 0 0v . A0^ . 0v~ 0^ A0 . 0v 0^ ." },
    { FamilleAcid::melodique, "A0 2 3 4 . A2 0 . A4 5 4~ 2 . A0 -1 0" },
    { FamilleAcid::melodique, "A0 . 2 . A4 . 5 4~ 2 . A0 . -1 0 2 ." },
    { FamilleAcid::melodique, "A0 4 2 . A5 4 2 0 . A-1 0 2 A4~ 5 4 ." },
    { FamilleAcid::melodique, "A0 2 4 6 A4 2 0 . A2 4 6 7 A6~ 4 2 0" },
    { FamilleAcid::melodique, "A0 . -1 0 A2 . 0 2 A3~ 2 0 . A-2 . 0 ." },
    { FamilleAcid::melodique, "A0 4 . 3 A2 . 0 . A4 . 6 5~ 4 . A2 ." },
    { FamilleAcid::melodique, "A2 0 -1 0 A2 . 4 . A3 2 0 . A-1 0 . 2" },
    { FamilleAcid::melodique, "A0 2 0 4 A2 . 5 4 A2 0 . -1 A0~ 2 . ." },
    { FamilleAcid::melodique, "A4 2 0 2 A4 . 7 . A6 4 2 . A0 . 2~ 4" },
    { FamilleAcid::melodique, "A0 . 3 2 A0 . -2 0 A3 . 5 4~ 3 . A0 ." },
    { FamilleAcid::melodique, "A0 2 4 . A5~ 4 2 . A0 2 4 . A7~ 6 4 2" },
    { FamilleAcid::melodique, "A0 -1 0 2 A3 2 0 . A0 -1 -3 . A-1~ 0 . ." },
    { FamilleAcid::melodique, "A2 4 2 0 . A0 2 . A4 5 4 2 . A0 . -1" },
    { FamilleAcid::melodique, "A0 . 4 3~ 2 . A0 . 5 4~ 2 . A0 . -1 0" },
    { FamilleAcid::hypnotique, "A0 0 1 0 A0 0 1 0 A0 0 1 0 A0 0 1~ 0" },
    { FamilleAcid::hypnotique, "A0 . 0^ . A0 . 0^ . A0 . 0^ . A0 . 0^ 1" },
    { FamilleAcid::hypnotique, "A0 0~ 0^ 0 A0 0~ 0^ 0 A0 0~ 0^ 0 A0 0 -1 0" },
    { FamilleAcid::hypnotique, "A0 . 0 0 A0 . 0 0 A0 . 0 0 A0 . 1 0" },
    { FamilleAcid::hypnotique, "0 A0 0^ . 0 A0 0^ . 0 A0 0^ . 0 A0 0^ ." },
    { FamilleAcid::hypnotique, "A0 1 0 . A0 1 0 . A0 1 0 . A0 -1 0 ." },
    { FamilleAcid::hypnotique, "A0 0 0 0^ A0 0 0 0^ A0 0 0 0^ A0 0 0 1" },
    { FamilleAcid::hypnotique, "A0 . 0 . 0^ . A0 . 0 . 0^ . A0 . 0 ." },
    { FamilleAcid::hypnotique, "A0 0^~ 0 . A0 0^~ 0 . A0 0^~ 0 . A0 0^~ 1 ." },
    { FamilleAcid::hypnotique, "A0 . . 0 A0 . . 0 A0 . . 0 A0 . 1 0" },
    { FamilleAcid::hypnotique, "A0 0 -1 0 A0 0 -1 0 A0 0 -1 0 A0 0 -2 0" },
    { FamilleAcid::hypnotique, "0^ A0 0 0^ A0 0 0^ A0 0 0^ A0 0 0^ A0 0 ." },
    { FamilleAcid::hypnotique, "A0 0~ 1 0 A0 0~ 1 0 A0 0~ 1 0 A0 . 0 ." },
    { FamilleAcid::hypnotique, "A0 . 0^ 0 . A0 . 0^ 0 . A0 . 0^ 0 . 0" },
    { FamilleAcid::acidTechno, "A0 0 0^ 0 A0 0 . 0 A0 0 0^ 0 A0 . 0 2" },
    { FamilleAcid::acidTechno, "A0 0 . 0^ A0 0 . 0 A0 2 . 0 A0^ 0 . -1" },
    { FamilleAcid::acidTechno, "A0 0^ 0 0 . A0 0 0^ 0 . A0 0 0^ 0 . 0" },
    { FamilleAcid::acidTechno, "0 A0 0 0^~ 0 A0 0 . 0 A0 0 0^~ 0 A0 2 ." },
    { FamilleAcid::acidTechno, "A0 0 0 0 A0^ 0 . 0 A0 0 0 0 A2~ 0 . 0" },
    { FamilleAcid::acidTechno, "A0 . 0 0^ A0 . 0 0 A0 . 0 0^ A0 . -2 0" },
    { FamilleAcid::acidTechno, "A0 0 0^~ 0v A0 0 . 0 A0 0 0^~ 0v A0 0 2 0" },
    { FamilleAcid::acidTechno, "A0 0 -1 0 A0^ 0 . 0 A0 0 -1 0 A0^ 0 0 ." },
    { FamilleAcid::acidTechno, "A0 0 . A0 0 . A0 0 . A0 0 . A0^ 0 2 ." },
    { FamilleAcid::acidTechno, "A0 0^ . 0 A0 0^ . 0 A0 0^ . 2 A0 0^ . 0" },
    { FamilleAcid::acidTechno, "0 0 A0 0 0 0 A0^ 0 0 0 A0 0 0 0 A0~ 2" },
    { FamilleAcid::acidTechno, "A0 0 0 0^ . 0 A0 0 0 0^ . 0 A0 0 4~ 2" },
    { FamilleAcid::acidTechno, "A0 . 0 A0 . 0 A0 . 0 A0 . 0 A0^ . 0 ." },
    { FamilleAcid::acidTechno, "A0 0~ 0 0^ A0 0~ 0 0^ A0 0~ 0 2 A0 0 0^ 0" },
    { FamilleAcid::acidTechno, "A0 0 0 . A0^ 0 0 . A0 0 0 . A-1 0 0 ." },
    { FamilleAcid::acidTechno, "A0 0^ 0 0 A0 0^ 0 0 A0 2^ 0 0 A0 0^~ 0 0" },
    { FamilleAcid::acidTrance, "A0 0^ 2 0^ A4 0^ 2 0^ A0 0^ 2 0^ A5 0^ 4 0^" },
    { FamilleAcid::acidTrance, "A0 2 4 0^ A0 2 4 0^ A-1 2 4 0^ A0 2 4~ 7" },
    { FamilleAcid::acidTrance, "A0 0^ 4 0^ A2 0^ 4 0^ A0 0^ 5 0^ A4~ 2 0 ." },
    { FamilleAcid::acidTrance, "A0 4 0^ 4 A0 4 0^ 4 A2 4 0^ 4 A0 4~ 5 4" },
    { FamilleAcid::acidTrance, "A0 . 0^ 4 A2 . 0^ 4 A0 . 0^ 5 A4~ 2 0 ." },
    { FamilleAcid::acidTrance, "A0 0^ 0 4 A0 0^ 0 4 A0 0^ 0 5 A0 0^ 0 2" },
    { FamilleAcid::acidTrance, "A0 2 4 7 A4 2 0 . A0 2 4 7 A9~ 7 4 2" },
    { FamilleAcid::acidTrance, "A0 0^ 2^ 0^ A4 0^ 2^ 0^ A0 0^ 2^ 4^ A2^~ 0^ 0 ." },
    { FamilleAcid::acidTrance, "A0 4 2 0^ A0 4 2 0^ A0 5 4 0^ A0 4~ 2 0" },
    { FamilleAcid::acidTrance, "A0 0^ 4 0^ 2 0^ A0 0^ 4 0^ 2 0^ A5 4 2 0" },
    { FamilleAcid::acidTrance, "A0 2 0^ 2 A4 2 0^ 2 A0 2 0^ 2 A5~ 4 2 0" },
    { FamilleAcid::acidTrance, "A0 . 4 0^ A0 . 4 0^ A0 . 5 0^ A0 . 4~ 2" },
    { FamilleAcid::acidTrance, "A0 0^ 4 2 A0 0^ 4 2 A0 0^ 5 4 A0 0^ 7~ 5" },
    { FamilleAcid::acidTrance, "A2 0^ 4 0^ A2 0^ 4 0^ A0 0^ 4 0^ A-1 0^ 2 0^" },
    { FamilleAcid::acidTrance, "A0 4 7 4 A0 4 7 4 A0 5 7 5 A0 4~ 2 0" },
    { FamilleAcid::acidTrance, "A0 0^ 0 0^ A2 2^ 2 2^ A4 4^ 4 4^ A2~ 0 0^ ." },
    { FamilleAcid::dubAcid, "A0v . . 0 . . 0v~ 0 . . A0v . . . 0 ." },
    { FamilleAcid::dubAcid, "A0 . . . 0v . . 0 . . . A0 . . -2 ." },
    { FamilleAcid::dubAcid, "A0v . 0 . . . 0v . . A0 . . . 0v~ 0 ." },
    { FamilleAcid::dubAcid, ". . A0v . . 0 . . . . A0v . . 0 . ." },
    { FamilleAcid::dubAcid, "A0v~ 0 . . . . 0v . A0 . . . . 0v . ." },
    { FamilleAcid::dubAcid, "A0 . . 0v . . . . A0 . . 0v . . -1 ." },
    { FamilleAcid::dubAcid, "A0v . . . . 0 . 0v . . . . A0 . . ." },
    { FamilleAcid::dubAcid, "A0 . 0v . . . 0 . . 0v . . A0 . . ." },
    { FamilleAcid::dubAcid, ". A0v . . . . 0~ 0v . . . A0 . . . ." },
    { FamilleAcid::dubAcid, "A0v . . . A0 . . . . . 0v . . . 0 ." },
    { FamilleAcid::dubAcid, "A0 . . . . . 0v . . A0 . . . . 2 ." },
    { FamilleAcid::dubAcid, "A0v . . 0 . 0v . . A0 . . . 0v . . ." },
    { FamilleAcid::dubAcid, "A0 . 0v~ 0 . . . . A0v . . . . . 0 ." },
    { FamilleAcid::dubAcid, ". . . A0v . . . 0 . . . A0v . . . ." },
    { FamilleAcid::dubAcid, "A0v . . . . . . . A0 . . 0v . . . ." },
    { FamilleAcid::dubAcid, "A0 . . . 0v . 0 . . . A0v . . 0 . ." },
    { FamilleAcid::psy, ". A0 0 0 . A0 0 0 . A0 0 0 . A0 0 0" },
    { FamilleAcid::psy, ". A0 0^ 0 . A0 0 0^ . A0 0^ 0 . A0 0 2" },
    { FamilleAcid::psy, ". A0 0 0 . A0 0 -1 . A0 0 0 . A0 2 0" },
    { FamilleAcid::psy, ". 0 A0 0 . 0 A0 0 . 0 A0 0^ . 0 A0 0" },
    { FamilleAcid::psy, ". A0 0 0^ . A0 0 0 . A0 0 0^ . A2 0 0" },
    { FamilleAcid::psy, ". A0 0 0 . A0^ 0 0 . A0 0 0 . A-1 0 0" },
    { FamilleAcid::psy, ". A0 0~ 0^ . A0 0 0 . A0 0~ 0^ . A0 0 0" },
    { FamilleAcid::psy, ". A0 1 0 . A0 1 0 . A0 1 0 . A0 -1 0" },
    { FamilleAcid::psy, ". A0 0 0 . A0 0 0 . A0 0 0 . A0 0^ 0^" },
    { FamilleAcid::psy, ". A0 0^ 0^ . A0 0 0 . A0 0^ 0^ . A0 0 -2" },
    { FamilleAcid::psy, ". A0 0 2 . A0 0 2 . A0 0 3 . A0 0 2" },
    { FamilleAcid::psy, ". 0 A0 0^ . 0 A0 0 . 0 A0 0^ . 0 A2 0" },
    { FamilleAcid::psy, ". A0 0 0 . A0 0 0 . A2 2 2 . A0 0 0" },
    { FamilleAcid::psy, ". A0~ 0 0 . A0~ 0 0 . A0~ 0 0 . A0 0^ 0" },
    { FamilleAcid::psy, ". A0 0v 0 . A0 0v 0 . A0 0v 0 . A0 0 0^" },
    { FamilleAcid::psy, ". A0 0 0 . A0 0 0 . A-1 -1 -1 . A0 0 0" },
    { FamilleAcid::electro, "A0 . . 0 . . A0 . . 0 . A0 . . 0^ ." },
    { FamilleAcid::electro, "A0 . 0 . . A0^ . 0 . . A0 . 0 . 2 ." },
    { FamilleAcid::electro, "A0 . . A0 . . 0 . A0^ . . 0 . . A-1 ." },
    { FamilleAcid::electro, ". . A0 . . A0 . . 0^ . A0 . . 0 . ." },
    { FamilleAcid::electro, "A0 . . 0^~ 0 . A0 . . . A0 . 0 . . -2" },
    { FamilleAcid::electro, "A0 0 . . A0 . . 0 . A0^ . . 0 . A2 ." },
    { FamilleAcid::electro, "A0 . . 0 A0 . . . 0^ . A0 . . 2~ 0 ." },
    { FamilleAcid::electro, "A0 . 0^ . . A0 . . 0 . . A0 . 0^ . ." },
    { FamilleAcid::electro, ". A0 . . 0 . . A0 . . 0^ . A0 . . 0" },
    { FamilleAcid::electro, "A0 . . 0 . A0 . . 0 . . A0^ . 0 . ." },
    { FamilleAcid::electro, "A0 . . . A0 . 0 . . A0 . . 0~ 0^ . ." },
    { FamilleAcid::electro, "A0 0 . A0 . . 0 . . A0 . 0 . . A-1 ." },
    { FamilleAcid::electro, "A0 . . 0^ . . A0 . 0 . . A0 . 4~ 2 ." },
    { FamilleAcid::electro, ". . A0 . 0 . . A0 . . 0 . A0^ . . ." },
    { FamilleAcid::electro, "A0 . 0 . . A0 . . A0^ . 0 . . A0 . ." },
    { FamilleAcid::electro, "A0 . . A0 . . A0 . . A0 . . 0 . 0^ ." },
};
inline constexpr int tailleCorpusAcid = (int) (sizeof (corpusAcid) / sizeof (corpusAcid[0]));

/** Lit un motif ecrit (16 pas separes par des espaces). Faux si l'ecriture est fausse. */
inline bool lireMotifAcid (const char* texte, MotifAcid& m)
{
    m = {};
    std::string s (texte);
    size_t i = 0;
    int k = 0;
    while (i < s.size() && k <= 16)
    {
        while (i < s.size() && s[i] == ' ') ++i;
        if (i >= s.size()) break;
        size_t j = i;
        while (j < s.size() && s[j] != ' ') ++j;
        const std::string t = s.substr (i, j - i);
        i = j;
        if (k == 16) return false;
        PasAcid p;
        if (t != ".")
        {
            size_t a = 0;
            p.note = true;
            if (t[a] == 'A') { p.accent = true; ++a; }
            size_t b = a;
            if (b < t.size() && t[b] == '-') ++b;
            while (b < t.size() && t[b] >= '0' && t[b] <= '9') ++b;
            if (b == a || (b == a + 1 && t[a] == '-')) return false;
            p.pas = std::atoi (t.substr (a, b - a).c_str());
            for (; b < t.size(); ++b)
            {
                if (t[b] == '^') p.octave = 1;
                else if (t[b] == 'v') p.octave = -1;
                else if (t[b] == '~') p.slide = true;
                else return false;
            }
        }
        m[(size_t) k++] = p;
    }
    return k == 16;
}

/** Ce qu'on garde du corpus (d'une famille) : les statistiques par place dans la mesure. */
struct StatsAcid
{
    std::array<double, 16> silence {}, accent {};
    double slide = 0.0, octaveHaut = 0.0, octaveBas = 0.0;
    std::array<std::array<double, 15>, 15> suite {}; // pas precedent (-7..7) -> pas suivant (-7..7)
    std::array<double, 15> depart {};
    int motifs = 0;
    bool octaveLibre = false; // Squelch, Acid trance : les sauts d'octave sont le style
};

inline StatsAcid statsAcid (FamilleAcid f)
{
    StatsAcid st;
    st.octaveLibre = f == FamilleAcid::squelch || f == FamilleAcid::acidTrance;
    int notes = 0;
    for (const auto& e : corpusAcid)
    {
        if (f != FamilleAcid::tout && e.famille != f)
            continue;
        MotifAcid m;
        if (! lireMotifAcid (e.pas, m))
            continue;
        ++st.motifs;
        int prec = 99;
        for (int s = 0; s < 16; ++s)
        {
            const auto& p = m[(size_t) s];
            if (! p.note) { st.silence[(size_t) s] += 1.0; continue; }
            ++notes;
            if (p.accent) st.accent[(size_t) s] += 1.0;
            if (p.slide) st.slide += 1.0;
            if (p.octave > 0) st.octaveHaut += 1.0;
            if (p.octave < 0) st.octaveBas += 1.0;
            const int v = std::clamp (p.pas, -7, 7) + 7;
            if (prec == 99) st.depart[(size_t) v] += 1.0;
            else st.suite[(size_t) prec][(size_t) v] += 1.0;
            prec = v;
        }
    }
    if (st.motifs > 0)
        for (int s = 0; s < 16; ++s)
        {
            const double notesIci = st.motifs - st.silence[(size_t) s];
            st.accent[(size_t) s] = notesIci > 0.0 ? st.accent[(size_t) s] / notesIci : 0.0;
            st.silence[(size_t) s] /= st.motifs;
        }
    if (notes > 0)
    {
        st.slide /= notes;
        st.octaveHaut /= notes;
        st.octaveBas /= notes;
    }
    return st;
}

struct DemandeAcid
{
    FamilleAcid famille = FamilleAcid::tout;
    int pas = 16;              // 16 (une mesure) ou 32 (deux)
    double silences = 0.5;     // 0 : roule ; 0.5 : comme le corpus ; 1 : plein de trous
    double slides = 0.5;       // 0.5 : comme le corpus
    double accents = 0.5;      // 0.5 : comme le corpus
    uint64_t graine = 1;
};

/** Les regles d'une bonne ligne acid (guides de production, voir la fiche d'Orbiter), appliquees apres le tirage :
    1. une cellule qui revient : chaque demi-mesure (8 pas) reprend la premiere, une seule note changee, sur un pas faible ;
    2. 3 a 4 accents par mesure, en contretemps, jamais sur les temps 2, 3 et 4 (la place du kick) ;
    3. des slides la ou ils s'entendent (une quinte, une octave), 1 a 4 par mesure, jamais vers un silence ;
    4. la ligne tient dans une octave environ : au plus 3 sauts d'octave par mesure (sauf Squelch et Acid trance, qui en
       vivent). */
inline void reglesAcid (std::vector<PasAcid>& r, const StatsAcid& st, uint64_t graine)
{
    const int n = (int) r.size();
    const auto t = [&] (uint64_t a, uint64_t b) { return tirage (graine ^ 0xAC1Dull, a, b); };
    (void) st;
    // 1. la cellule : la 2e demi-mesure (et la 2e mesure) reprend la premiere, une note faible changee
    for (int s = 8; s < n; ++s)
        r[(size_t) s] = r[(size_t) (s % 8)];
    for (int moitie = 1; moitie * 8 < n; ++moitie)
    {
        const int base = moitie * 8;
        static constexpr int faibles[4] = { 3, 5, 6, 7 };
        const int k = base + faibles[(int) (t (11, (uint64_t) moitie) * 4.0) % 4];
        auto& p = r[(size_t) k];
        const double x = t (12, (uint64_t) moitie);
        if (! p.note) { p.note = true; p.pas = 0; }
        else if (x < 0.4) p.pas += (t (13, (uint64_t) moitie) < 0.5 ? 2 : -1);
        else if (x < 0.7) p.octave = p.octave == 0 ? 1 : 0;
        else p.note = false;
    }
    for (int m = 0; m * 16 < n; ++m)
    {
        const int a = m * 16, b = std::min (n, a + 16);
        // 2. accents : pas sur les temps 2, 3, 4 ; 3 a 4 par mesure, en contretemps
        for (int s = a; s < b; ++s)
            if (((s - a) % 4) == 0 && s != a)
                r[(size_t) s].accent = false;
        int accents = 0;
        for (int s = a; s < b; ++s) accents += r[(size_t) s].note && r[(size_t) s].accent;
        static constexpr int ordreRetrait[] = { 0, 6, 14, 10, 1, 5, 9, 13, 3, 7, 11, 15, 2 };
        for (int i : ordreRetrait)
            if (accents > 4 && a + i < b && r[(size_t) (a + i)].accent && i != 0) { r[(size_t) (a + i)].accent = false; --accents; }
        static constexpr int ordreAjout[] = { 2, 10, 14, 6, 3, 11, 7, 15 };
        for (int i : ordreAjout)
            if (accents < 3 && a + i < b && r[(size_t) (a + i)].note && ! r[(size_t) (a + i)].accent) { r[(size_t) (a + i)].accent = true; ++accents; }
        // 3. slides : vers une note, sur un intervalle qui s'entend, 1 a 4
        int slides = 0;
        for (int s = a; s < b; ++s)
        {
            auto& p = r[(size_t) s];
            const auto& q = r[(size_t) ((s + 1) % n)];
            if (! p.slide) continue;
            const int ecart = std::abs ((q.pas + 7 * q.octave) - (p.pas + 7 * p.octave));
            if (! q.note || (ecart < 3 && t (14, (uint64_t) s) < 0.7) || slides >= 4)
                p.slide = false;
            else
                ++slides;
        }
        for (int s = a; s < b && slides == 0; ++s)
        {
            auto& p = r[(size_t) s];
            const auto& q = r[(size_t) ((s + 1) % n)];
            if (p.note && q.note && std::abs ((q.pas + 7 * q.octave) - (p.pas + 7 * p.octave)) >= 4) { p.slide = true; ++slides; }
        }
        // 4. une octave environ
        int sauts = 0;
        for (int s = a; s < b; ++s)
        {
            auto& p = r[(size_t) s];
            if (! p.note) continue;
            p.pas = std::clamp (p.pas, -4, 9);
            if (p.octave != 0 && ++sauts > 3 && ! st.octaveLibre)
                p.octave = 0;
        }
    }
}

/** Une ligne neuve qui ressemble au corpus. Le premier pas joue toujours (la ligne se reconnait sur le temps). */
inline std::vector<PasAcid> acid (const DemandeAcid& d)
{
    const auto st = statsAcid (d.famille);
    const int n = d.pas >= 32 ? 32 : 16;
    std::vector<PasAcid> r ((size_t) n);
    const auto dose = [] (double reglage) { return reglage <= 0.5 ? reglage * 2.0 : 1.0 + (reglage - 0.5) * 3.0; }; // 0 -> 0, 0.5 -> 1, 1 -> 2.5
    const double kS = dose (std::clamp (d.silences, 0.0, 1.0)), kA = dose (std::clamp (d.accents, 0.0, 1.0)),
                 kL = dose (std::clamp (d.slides, 0.0, 1.0));
    int prec = 7; // la fondamentale
    const uint64_t graine = hacher (d.graine ^ (0xFA41ull * (uint64_t) (1 + (int) d.famille))); // chaque famille sa ligne
    for (int s = 0; s < n; ++s)
    {
        const int place = s % 16;
        auto& p = r[(size_t) s];
        const auto t = [&] (uint64_t a) { return tirage (graine, (uint64_t) s, a); };
        const double pSilence = std::min (0.92, st.silence[(size_t) place] * kS + (kS > 1.0 ? (kS - 1.0) * 0.12 : 0.0));
        // le premier pas joue, sauf dans une famille qui laisse le temps au kick (psy : silence sur le temps)
        const bool premierJoue = st.silence[0] < 0.5;
        if ((s != 0 || ! premierJoue) && t (1) < pSilence)
            continue;
        p.note = true;
        // la note : la suite apprise, adoucie vers les petits pas (temperature)
        std::array<double, 15> poids {};
        double somme = 0.0;
        const auto& ligne = (s == 0 || prec < 0) ? st.depart : st.suite[(size_t) prec];
        double total = 0.0;
        for (double v : ligne) total += v;
        for (int k = 0; k < 15; ++k)
        {
            const double appris = total > 0.0 ? ligne[(size_t) k] / total : 0.0;
            const double doux = (k == 7 ? 3.0 : 1.0) / (1.0 + std::abs (k - 7));
            poids[(size_t) k] = 0.9 * appris + 0.1 * doux / 6.0;
            somme += poids[(size_t) k];
        }
        int v = 7; // le premier pas est la fondamentale : la ligne se reconnait sur le temps
        double x = t (2) * somme;
        for (int k = 0; k < 15 && (s != 0 || ! premierJoue); ++k)
        {
            x -= poids[(size_t) k];
            if (x <= 0.0) { v = k; break; }
        }
        p.pas = v - 7;
        prec = v;
        const double o = t (3);
        p.octave = o < st.octaveHaut ? 1 : (o < st.octaveHaut + st.octaveBas ? -1 : 0);
        p.accent = t (4) < std::min (0.95, st.accent[(size_t) place] * kA) || (s == 0 && kA > 0.0);
        p.slide = t (5) < std::min (0.9, st.slide * kL);
    }
    reglesAcid (r, st, graine);
    return r;
}

/** La ligne en evenements sur `mesures` mesures (la ligne se repete) : double croche 0,25 noire, gate 50 % (une note
    en slide tient jusqu'a la suivante et la chevauche un peu, pour le portamento). cc = l'accent (110 / 40). */
inline std::vector<Evenement> evenementsAcid (const std::vector<PasAcid>& ligne, int mesures)
{
    std::vector<Evenement> r;
    if (ligne.empty())
        return r;
    const int n = (int) ligne.size();
    const int total = std::clamp (mesures, 1, 16) * 16;
    for (int s = 0; s < total; ++s)
    {
        const auto& p = ligne[(size_t) (s % n)];
        if (! p.note)
            continue;
        Evenement e;
        e.debut = s * 0.25;
        e.fin = e.debut + (p.slide ? 0.25 + 0.03 : 0.125);
        e.pas = p.pas;
        e.octave = p.octave;
        e.force = p.accent ? 120 : 84;
        e.cc = p.accent ? 110 : 40;
        e.poids = (p.accent || (s % 4) == 0) ? 0 : ((s % 2) == 0 ? 1 : 2);
        r.push_back (e);
    }
    return r;
}
} // namespace droz::gen
