// Tests des hauteurs, des gammes, des modes et des accords en degres, sur la vraie base savoir/.
#include "essais.h"

#include "compost/accords.h"
#include "compost/savoir.h"

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace
{
using namespace compost;

Gamme gamme (std::vector<int> classes) { return Gamme::depuisClasses (12, classes).value_or (Gamme {}); }

std::string chiffrages (const Systeme& s, const Mode& m, const std::vector<Accord>& accords)
{
    std::string t;
    for (const auto& a : accords)
        t += (t.empty() ? "" : " ") + ecrireAccord (s, m.degres, a);
    return t;
}

std::string nomsDe (const Systeme& s, const char* tonique, const Lu<Accord>& a)
{
    const auto t = s.lireNote (tonique);
    if (! a || ! t)
        return "illisible : " + a.erreur;
    std::string r;
    for (const auto& n : notesAccord (s, *t, *a.valeur))
        r += (r.empty() ? "" : " ") + s.nomNote (n);
    return r;
}

void hauteurs (const Systeme& s)
{
    verifier (s.periode == 12 && s.nominaux() == 7, "12-tet : douze pas, sept noms");
    verifier (s.classe (-1) == 11 && s.classe (25) == 1, "classe ramenee dans la periode");
    verifier (std::abs (s.frequence (69) - 440.0) < 1e-9 && std::abs (s.frequence (81) - 880.0) < 1e-9
                  && std::abs (s.frequence (60) - 261.6256) < 1e-3, "frequences : la 440, la 880, do 261,63");

    verifier (s.lireNote ("la") == Degre { 5, 0 } && s.lireNote ("A") == Degre { 5, 0 }, "la et A");
    verifier (s.lireNote ("sib") == Degre { 6, -1 } && s.lireNote ("Bb") == Degre { 6, -1 }, "sib et Bb");
    verifier (s.lireNote ("do") == Degre { 0, 0 } && s.lireNote ("D") == Degre { 1, 0 }, "do n'est pas D suivi de o");
    verifier (s.lireNote ("ré") == Degre { 1, 0 } && s.lireNote ("FA##") == Degre { 3, 2 }, "accent accepte, casse libre pour les lettres sans accent");
    verifier (s.nomNote ({ 5, 0 }, "langue-inconnue") == "la", "langue inconnue : la premiere du systeme");
    verifier (! s.lireNote ("h") && ! s.lireNote ("la#b") && ! s.lireNote (""), "note illisible refusee");
    verifier (s.nomNote ({ 6, -1 }) == "sib" && s.nomNote ({ 6, -1 }, "en") == "Bb" && s.nomNote ({ 3, 2 }) == "fa##",
              "noms de notes, deux langues");
    verifier (s.classeNote ({ 6, 1 }) == 0 && s.classeNote ({ 0, -1 }) == 11, "si# = classe 0, dob = classe 11");

    verifier (s.lireDegre ("b3") == Degre { 2, -1 } && s.lireDegre ("#4") == Degre { 3, 1 } && s.lireDegre ("1") == Degre {},
              "degres lus");
    verifier (! s.lireDegre ("3b") && ! s.lireDegre ("b") && ! s.lireDegre ("0") && ! s.lireDegre ("b#3"), "degre illisible refuse");
    verifier (s.ecrireDegre ({ 6, -2 }) == "bb7", "degre ecrit");
    verifier (s.classeRelative ({ 2, -1 }) == 3 && s.classeRelative ({ 6, 0 }) == 11, "b3 = 3 pas, 7 = 11 pas");

    // L'orthographe suit la tonique : la tierce mineure de la est do, celle de do# est mi.
    const auto la = *s.lireNote ("la");
    verifier (s.nomNote (s.note (la, { 2, -1 })) == "do" && s.nomNote (s.note (*s.lireNote ("do#"), { 2, -1 })) == "mi",
              "note d'un degre : b3 de la = do, b3 de do# = mi");
    verifier (s.nomNote (s.note (*s.lireNote ("mib"), { 6, 0 })) == "re" && s.nomNote (s.note (la, { 6, 0 })) == "sol#",
              "7 de mib = re, 7 de la = sol#");
    verifier (s.ecart ({ 0, 0 }, { 5, 0 }) == Degre { 2, -1 } && s.ecart ({ 4, 0 }, { 0, 0 }) == Degre { 4, 0 },
              "ecart : de 6 a 1 il y a une tierce mineure");
    verifier (s.reduire (s.monter ({ 4, 0 }, { 4, 0 })) == Degre { 1, 0 }, "une quinte au-dessus de 5 : 2");
    verifier (chiffreRomain (4, false) == "iv" && chiffreRomain (7, true) == "VII", "chiffres romains");
}

void gammes()
{
    const auto majeure = gamme ({ 0, 2, 4, 5, 7, 9, 11 });
    verifier (majeure.masque == 2741, "gamme majeure = masque 2741");
    verifier (majeure.cardinal() == 7 && majeure.contient (16) && ! majeure.contient (1), "cardinal, appartenance");
    verifier (! Gamme::depuisClasses (12, { 2, 4 }) && ! Gamme::depuisClasses (12, { 0, 12 }) && ! Gamme::depuisClasses (65, { 0 }),
              "gamme sans tonique, hors periode ou trop grande : refusee");

    // Modes par rotation, et brillance : l'ordre de la ligne des quintes.
    const int rang[] = { 3, 0, 4, 1, 5, 2, 6 }; // lydien, ionien, mixolydien, dorien, eolien, phrygien, locrien
    bool ordre = true;
    for (int i = 0; i < 7; ++i)
        ordre = ordre && majeure.mode (rang[i]).brillance() == 39 - i;
    verifier (ordre, "brillance : lydien 39, puis un de moins a chaque mode le long des quintes");
    verifier (majeure.mode (1).classes() == std::vector<int> { 0, 2, 3, 5, 7, 9, 10 }, "mode 1 de la majeure = dorien");
    verifier (majeure.mode (7) == majeure && majeure.mode (-1) == majeure.mode (6), "rotation complete, rang negatif");
    verifier (majeure.vecteurIntervalles() == std::vector<int> { 2, 5, 4, 3, 6, 1 }, "vecteur d'intervalles de la majeure");

    int palindromes = 0;
    for (int k = 0; k < 7; ++k)
        palindromes += majeure.mode (k).palindrome() ? 1 : 0;
    verifier (palindromes == 1 && majeure.mode (1).palindrome(), "le dorien est le seul mode diatonique palindrome");
    verifier (majeure.symetrie() == 1 && majeure.transpositions() == 12 && majeure.modesDistincts() == 7 && majeure.axes() == 1,
              "majeure : aucune symetrie de rotation, 12 transpositions, 7 modes, 1 axe");

    // Modes a transpositions limitees : ils sortent du meme calcul.
    const auto tons = gamme ({ 0, 2, 4, 6, 8, 10 });
    verifier (tons.symetrie() == 6 && tons.transpositions() == 2 && tons.modesDistincts() == 1 && tons.axes() == 6,
              "gamme par tons : 2 transpositions, 1 mode");
    const auto octatonique = gamme ({ 0, 1, 3, 4, 6, 7, 9, 10 });
    verifier (octatonique.symetrie() == 4 && octatonique.transpositions() == 3 && octatonique.modesDistincts() == 2,
              "octatonique : 3 transpositions, 2 modes");
    verifier (octatonique.vecteurIntervalles() == std::vector<int> { 4, 4, 8, 4, 4, 4 }, "vecteur de l'octatonique (triton compte une fois)");
    verifier (gamme ({ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }).modesDistincts() == 1, "chromatique : 1 mode");
    verifier (majeure.miroir() == majeure.mode (2), "miroir de la majeure = phrygien");
}

void modes (const Base& base, const Systeme& s)
{
    verifier (base.modes.size() == 25, "25 modes livres (" + std::to_string (base.modes.size()) + ")");
    for (const char* id : { "ionien", "dorien", "phrygien", "lydien", "mixolydien", "eolien", "locrien", "mineur-harmonique",
                            "mineur-melodique", "pentatonique-majeure", "pentatonique-mineure", "fx-mineur-plus",
                            "union-pentatonique", "phrygien-dominant", "altere", "lydien-dominant" })
        verifier (base.mode (id) != nullptr, std::string ("mode present : ") + id);
    verifier (base.mode ("mineur") == base.mode ("eolien") && base.mode ("majeur") == base.mode ("ionien")
                  && base.mode ("phrygien-majeur") == base.mode ("phrygien-dominant"), "alias de modes");
    verifier (base.mode ("inconnu") == nullptr, "mode inconnu : nul");
    if (base.mode ("fx-mineur-plus") == nullptr || base.mode ("ionien") == nullptr || base.mode ("eolien") == nullptr)
        return;

    const auto& fx = *base.mode ("fx-mineur-plus");
    verifier (fx.gamme.classes() == std::vector<int> { 0, 2, 3, 5, 7, 8, 10, 11 }, "fx-mineur-plus : 0 2 3 5 7 8 10 11");
    verifier ((fx.gamme.masque | base.mode ("eolien")->gamme.masque) == fx.gamme.masque
                  && (fx.gamme.masque | base.mode ("mineur-harmonique")->gamme.masque) == fx.gamme.masque
                  && fx.gamme.cardinal() == 8, "fx-mineur-plus = mineur naturel + mineur harmonique");
    const auto* notice = base.trouver (fx.famille);
    verifier (notice != nullptr && notice->niveau == Niveau::imaginaire && notice->signe == "fx", "fx-mineur-plus : niveau I, signe fx");

    const auto pMaj = base.mode ("pentatonique-majeure")->gamme.masque;
    const auto pMin = base.mode ("pentatonique-mineure")->gamme.masque;
    verifier ((pMaj & base.mode ("ionien")->gamme.masque) == pMaj && (pMin & base.mode ("eolien")->gamme.masque) == pMin,
              "pentatoniques : dans la majeure et dans le mineur naturel");
    verifier ((pMaj | pMin) == base.mode ("union-pentatonique")->gamme.masque, "union pentatonique = les deux pentatoniques reunies");
    // Ces modes n'ont pas d'oracle music21 : leurs classes sont ecrites ici en clair.
    verifier (base.mode ("pentatonique-majeure")->gamme.classes() == std::vector<int> { 0, 2, 4, 7, 9 }
                  && base.mode ("pentatonique-mineure")->gamme.classes() == std::vector<int> { 0, 3, 5, 7, 10 }
                  && base.mode ("union-pentatonique")->gamme.classes() == std::vector<int> { 0, 2, 3, 4, 5, 7, 9, 10 },
              "pentatoniques et union : classes attendues");

    for (const auto& m : base.modes)
    {
        const auto* n = base.trouver (m.famille);
        verifier (n != nullptr && ! n->source.ref.empty(), "le mode " + m.id + " a une famille sourcee");
        verifier (m.gamme.cardinal() == static_cast<int> (m.degres.size()) && base.systeme (m.systeme) == &s,
                  "le mode " + m.id + " : un degre par son, systeme connu");
    }
    // Les sept modes d'une famille de sept sons sont les sept rotations d'un meme masque.
    const auto harmonique = base.mode ("mineur-harmonique")->gamme;
    verifier (base.mode ("phrygien-dominant")->gamme == harmonique.mode (4) && base.mode ("ultralocrien")->gamme == harmonique.mode (6),
              "modes du mineur harmonique = rotations");
    verifier (base.mode ("altere")->gamme == base.mode ("mineur-melodique")->gamme.mode (6), "altere = 7e mode du mineur melodique");
}

// L'ecriture de reference : sans mode, fondamentale comptee sur la gamme majeure, qualite entiere dans le symbole.
void reference (const Base& base, const Systeme& s)
{
    for (const char* t : { "I", "i", "ii°", "III+", "bVII", "#iv°", "bbVII", "V6", "i64", "V7", "IM7", "i7", "iM7", "viiø7",
                           "vii°7", "I+7", "I+M7", "V65", "V43", "V42", "IM65", "iiø65", "V7/ii", "vii°7/V", "V/bVII", "bII6",
                           "V5", "V4", "bVII5", "Isus4", "I6sus4", "I64sus4", "IVsus2", "bIII6sus2", "V7sus4", "V65sus4",
                           "V43sus4", "V42sus4", "V7sus4/ii", "Vsus4/vi", "I5/V" })
    {
        const auto a = lireAccordReference (s, t);
        verifier (a && ecrireAccordReference (s, *a.valeur) == t, std::string ("reference relue a l'identique : ") + t);
    }
    for (const char* t : { "", "Iv", "VIII", "I°", "iø", "i+", "V7/", "V7/ii7", "H", "bb", "b#I", "V8", "IM",
                           "vsus4", "isus2", "v5", "Vsus", "Vsus3", "V7sus2", "VM7sus4", "V5sus4", "Vsus47", "V56", "V2" })
    {
        const auto a = lireAccordReference (s, t);
        verifier (! a && ! a.erreur.empty(), std::string ("reference refusee avec un message : \"") + t + "\"");
    }
    const auto classes = [&] (const char* t) {
        const auto a = lireAccordReference (s, t);
        return a ? classesAccord (s, *a.valeur) : std::vector<int> {};
    };
    verifier (classes ("i") == std::vector<int> { 0, 3, 7 } && classes ("V7") == std::vector<int> { 7, 11, 2, 5 }, "i et V7");
    verifier (classes ("bVII") == std::vector<int> { 10, 2, 5 } && classes ("bIII+") == std::vector<int> { 3, 7, 11 }, "bVII et bIII+");
    verifier (classes ("V65") == std::vector<int> { 11, 2, 5, 7 } && classes ("i64") == std::vector<int> { 7, 0, 3 }, "renversements : la basse en tete");
    verifier (classes ("V7/ii") == std::vector<int> { 9, 1, 4, 7 } && classes ("vii°7/V") == std::vector<int> { 6, 9, 0, 3 }, "accords appliques");
    verifier (classes ("I7") == std::vector<int> { 0, 4, 7, 10 } && classes ("IM7") == std::vector<int> { 0, 4, 7, 11 },
              "reference : 7 = septieme mineure, M7 = septieme majeure");

    // Accords sans tierce : quinte a vide, quarte ou seconde suspendue, septieme de dominante suspendue.
    verifier (classes ("V5") == std::vector<int> { 7, 2 } && classes ("V4") == std::vector<int> { 2, 7 }, "V5 = sol re ; V4 = la quinte a la basse");
    verifier (classes ("Isus4") == std::vector<int> { 0, 5, 7 } && classes ("Isus2") == std::vector<int> { 0, 2, 7 }
                  && classes ("V7sus4") == std::vector<int> { 7, 0, 2, 5 } && classes ("bVIIsus4") == std::vector<int> { 10, 3, 5 },
              "sus4 = quarte et quinte, sus2 = seconde et quinte, 7sus4 = sus4 et septieme mineure");
    verifier (classes ("I6sus4") == std::vector<int> { 5, 7, 0 } && classes ("I64sus4") == std::vector<int> { 7, 0, 5 }
                  && classes ("V42sus4") == std::vector<int> { 5, 7, 0, 2 } && classes ("V7sus4/ii") == std::vector<int> { 9, 2, 4, 7 },
              "accords sans tierce : renversements et accord applique");
    // Leurs sons portent le bon nom : une quarte, pas une tierce augmentee.
    const auto notes = [&] (const char* tonique, const char* t) { return nomsDe (s, tonique, lireAccordReference (s, t)); };
    verifier (notes ("do", "Isus4") == "do fa sol" && notes ("do", "Isus2") == "do re sol" && notes ("do", "V7sus4") == "sol do re fa"
                  && notes ("do", "V5") == "sol re" && notes ("fa#", "Isus4") == "fa# si do#" && notes ("mib", "IVsus2") == "lab sib mib"
                  && notes ("la", "bVII7sus4") == "sol do re fa" && notes ("do", "#IVsus4") == "fa# si do#",
              "accords sans tierce : noms des notes");
    int propres = 0;
    for (const auto& q : s.qualites)
        propres += q.propre ? 1 : 0;
    verifier (s.qualites.size() == 16 && propres == 4, "seize qualites, dont quatre sans tierce");

    // Un accord rempli a la main avec des rangs qui n'existent pas : rien, sans plantage.
    const auto& majeur = base.mode ("ionien")->degres;
    for (const Accord& faux : { Accord { {}, 99, 0, {} }, Accord { {}, -1, 0, {} }, Accord { {}, 0, 5, {} }, Accord { {}, 0, -1, {} } })
        verifier (! accordValide (s, faux) && ecrireAccordReference (s, faux).empty() && ecrireAccord (s, majeur, faux).empty()
                      && degresAccord (s, faux).empty() && classesAccord (s, faux).empty(), "accord invalide : texte vide, liste vide");
    verifier (Gamme {}.cardinal() == 0 && ! Gamme {}.contient (0) && Gamme {}.transpositions() == 0 && Systeme {}.classe (5) == 0
                  && ! lireAccord (Systeme {}, {}, "I"), "gamme et systeme vides : aucun calcul ne plante");
}

// Le chiffrage classique : lu dans un mode.
void accords (const Base& base, const Systeme& s)
{
    const auto dans = [&] (const char* mode, const char* tonique, const char* chiffrage) {
        return nomsDe (s, tonique, lireAccord (s, base.mode (mode)->degres, chiffrage));
    };

    // Le chiffre designe le degre du mode, le 7 est la septieme que donne le mode.
    verifier (dans ("ionien", "do", "I7") == "do mi sol si" && dans ("ionien", "do", "V7") == "sol si re fa"
                  && dans ("ionien", "do", "ii65") == "fa la do re" && dans ("ionien", "do", "viiø7") == "si re fa la",
              "majeur : I7 = do mi sol si, V7, ii65, viiø7");
    verifier (dans ("eolien", "la", "VII") == "sol si re" && dans ("eolien", "la", "III") == "do mi sol"
                  && dans ("eolien", "la", "VI") == "fa la do" && dans ("eolien", "la", "i7") == "la do mi sol",
              "la mineur : VII = sol si re, III = do mi sol, VI = fa la do, i7 = la do mi sol");
    verifier (dans ("eolien", "la", "V7") == "mi sol# si re" && dans ("eolien", "la", "bII6") == "re fa sib"
                  && dans ("eolien", "la", "#vii°") == "sol# si re" && dans ("eolien", "la", "IV") == "re fa# la",
              "la mineur : la casse fait la tierce (V7, IV), b et # alterent le degre du mode");
    verifier (dans ("dorien", "re", "IV7") == "sol si re fa" && dans ("lydien", "fa", "II7") == "sol si re fa"
                  && dans ("mixolydien", "sol", "I7") == "sol si re fa" && dans ("phrygien", "mi", "II") == "fa la do",
              "modes : IV7 en re dorien, II7 en fa lydien, I7 en sol mixolydien, II en mi phrygien");

    // Accords fixes, crochets, accords appliques.
    verifier (dans ("ionien", "do", "vii°7") == "si re fa lab" && dans ("eolien", "la", "iiø7") == "si re fa la",
              "°7 et ø7 : la marque suffit, quel que soit le mode");
    verifier (dans ("ionien", "do", "I7[b7]") == "do mi sol sib" && dans ("eolien", "la", "i7[#7]") == "la do mi sol#"
                  && dans ("ionien", "do", "I65[b7]") == "mi sol sib do", "crochet : la septieme du mode, alteree");
    verifier (dans ("ionien", "do", "V7/ii") == "la do# mi sol" && dans ("ionien", "do", "vii°7/V") == "fa# la do mib"
                  && dans ("eolien", "la", "V7/III") == "sol si re fa" && dans ("eolien", "la", "V/VII") == "re fa# la",
              "accords appliques : le degre vise se lit dans le mode");
    const auto pareil = [&] (const char* a, const char* b) {
        const auto x = lireAccord (s, base.mode ("ionien")->degres, a);
        const auto y = lireAccord (s, base.mode ("ionien")->degres, b);
        return x && y && *x.valeur == *y.valeur;
    };
    verifier (pareil ("viio7", "vii°7") && pareil ("vii/o7", "viiø7") && pareil ("iio", "ii°") && pareil ("vii/o65/V", "viiø65/V"),
              "ecritures acceptees : o pour °, /o pour ø");

    // Accords sans tierce : le chiffre designe le degre du mode, le reste ne depend pas du mode.
    verifier (dans ("ionien", "do", "Vsus4") == "sol do re" && dans ("ionien", "do", "V7sus4") == "sol do re fa"
                  && dans ("ionien", "do", "I5") == "do sol" && dans ("ionien", "do", "IVsus2") == "fa sol do",
              "majeur : Vsus4, V7sus4, I5, IVsus2");
    verifier (dans ("eolien", "la", "VII7sus4") == "sol do re fa" && dans ("eolien", "la", "Isus2") == "la si mi"
                  && dans ("eolien", "la", "V5") == "mi si" && dans ("eolien", "la", "VI5") == "fa do" && dans ("eolien", "la", "bIIsus4") == "sib mib fa",
              "la mineur : VII7sus4 = sol do re fa, Isus2, V5, VI5, bIIsus4");
    verifier (dans ("ionien", "do", "I7sus4") == "do fa sol sib" && dans ("lydien", "fa", "I7sus4") == "fa sib do mib",
              "7sus4 : toujours une septieme mineure, quel que soit le mode");
    verifier (dans ("fx-mineur-plus", "la", "VIIsus4") == "sol do re" && dans ("fx-mineur-plus", "la", "VII5") == "sol re"
                  && dans ("fx-mineur-plus", "la", "#VII5") == "sol# re#",
              "fx-mineur-plus : VIIsus4 et VII5 tiennent sur sol, #VII5 = sol# re#");
    verifier (dans ("ionien", "do", "V7sus4/ii") == "la re mi sol" && dans ("pentatonique-majeure", "do", "IVsus4") == "fa sib do",
              "accord sans tierce applique ; mode sans le degre : la gamme majeure");
    // Notation classique (decision de Fx, 2026-12-01) : V54 = Vsus4, V74 = V7sus4. On lit les deux
    // ecritures, on ecrit la classique. V5 et Vsus2 n'ont pas de chiffrage classique : inchanges.
    const auto majeur = base.mode ("ionien")->degres;
    const auto mineur = base.mode ("eolien")->degres;
    const auto recrit = [&] (const std::vector<Degre>& mode, const char* chiffrage) {
        const auto a = lireAccord (s, mode, chiffrage);
        return a ? ecrireAccord (s, mode, *a.valeur) : "illisible : " + a.erreur;
    };
    verifier (pareil ("V54", "Vsus4") && pareil ("V74", "V7sus4") && pareil ("bVII54", "bVIIsus4") && pareil ("V74/ii", "V7sus4/ii"),
              "V54 et Vsus4 designent le meme accord, V74 et V7sus4 aussi");
    verifier (dans ("ionien", "do", "V54") == "sol do re" && dans ("ionien", "do", "V74") == "sol do re fa"
                  && dans ("eolien", "la", "VII74") == "sol do re fa" && dans ("lydien", "fa", "IV54") == "si mi fa#",
              "V54 = sol do re, V74 = sol do re fa ; la quarte est toujours juste, quel que soit le mode");
    verifier (recrit (majeur, "Vsus4") == "V54" && recrit (majeur, "V7sus4") == "V74" && recrit (mineur, "VII7sus4") == "VII74"
                  && recrit (majeur, "V7sus4/ii") == "V74/ii",
              "ecriture classique : V54, V74");
    verifier (recrit (majeur, "V6sus4") == "V6sus4" && recrit (majeur, "V65sus4") == "V65sus4" && recrit (majeur, "V5") == "V5"
                  && recrit (majeur, "Vsus2") == "Vsus2" && recrit (majeur, "V4") == "V4",
              "renversements, quinte a vide et sus2 : pas de chiffrage classique, ecriture inchangee");
    {
        const auto a = lireAccord (s, majeur, "V54");
        verifier (a && ecrireAccordReference (s, *a.valeur) == "Vsus4" && ! lireAccordReference (s, "V54"),
                  "l'ecriture de reference (tables) reste Vsus4 et ne lit pas V54");
    }
    verifier (! lireAccord (s, majeur, "v54") && ! lireAccord (s, majeur, "V45") && ! lireAccord (s, majeur, "V754") && ! lireAccord (s, majeur, "V47"),
              "v54, V45, V754, V47 : refuses");

    // Retard : V4-3 = deux accords sur la meme basse, Vsus4 puis V. La casse dit la triade d'arrivee.
    const auto retard = [&] (const std::vector<Degre>& mode, const char* tonique, const char* chiffrage) {
        const auto lus = lireAccords (s, mode, chiffrage);
        if (! lus)
            return "illisible : " + lus.erreur;
        std::string texte;
        for (const auto& a : *lus.valeur)
            texte += (texte.empty() ? "" : " | ") + nomsDe (s, tonique, Lu<Accord> { a, {} });
        if (lus.valeur->size() == 2)
            texte += " = " + ecrireRetard (s, mode, (*lus.valeur)[0], (*lus.valeur)[1]);
        return texte;
    };
    verifier (retard (majeur, "do", "V4-3") == "sol do re | sol si re = V4-3" && retard (mineur, "la", "v4-3") == "mi la si | mi sol si = v4-3"
                  && retard (mineur, "la", "V4-3") == "mi la si | mi sol# si = V4-3" && retard (majeur, "do", "I4-3") == "do fa sol | do mi sol = I4-3",
              "V4-3, v4-3, I4-3 : l'accord retarde puis la triade, et ils se recrivent pareil");
    verifier (retard (majeur, "do", "V4-3/ii") == "la re mi | la do# mi = V4-3/ii" && retard (mineur, "la", "VII4-3") == "sol do re | sol si re = VII4-3",
              "retard applique, retard sur un degre du mode");
    verifier (retard (majeur, "do", "V7") == "sol si re fa" && retard (majeur, "do", "V54") == "sol do re",
              "lireAccords : un chiffrage ordinaire rend un seul accord");
    verifier (! lireAccords (s, majeur, "V64-3") && ! lireAccords (s, majeur, "V74-3") && ! lireAccords (s, majeur, "4-3")
                  && ! lireAccords (s, majeur, "V4-3-3") && ! lireAccord (s, majeur, "V4-3"),
              "retard refuse sur un renversement ou un accord de septieme ; lireAccord ne lit qu'un accord");
    {
        const auto sus = lireAccord (s, majeur, "V54"), cinq = lireAccord (s, majeur, "V"), quatre = lireAccord (s, majeur, "IV"),
                   six = lireAccord (s, majeur, "V6"), sept = lireAccord (s, majeur, "V7");
        verifier (sus && cinq && quatre && six && sept && ecrireRetard (s, majeur, *sus.valeur, *cinq.valeur) == "V4-3"
                      && ecrireRetard (s, majeur, *sus.valeur, *quatre.valeur).empty() && ecrireRetard (s, majeur, *sus.valeur, *six.valeur).empty()
                      && ecrireRetard (s, majeur, *sus.valeur, *sept.valeur).empty() && ecrireRetard (s, majeur, *cinq.valeur, *sus.valeur).empty(),
                  "ecrireRetard : seulement sus4 puis triade, meme basse, etat fondamental");
    }

    // Ecrits dans chaque mode sur chaque degre, ils se relisent tels quels.
    for (const auto& m : base.modes)
        for (size_t q = 0; q < s.qualites.size(); ++q)
            for (const auto& d : m.degres)
                if (s.qualites[q].propre)
                {
                    const Accord a { d, static_cast<int> (q), 0, std::nullopt };
                    const auto texte = ecrireAccord (s, m.degres, a);
                    const auto relu = lireAccord (s, m.degres, texte);
                    verifier (relu && *relu.valeur == a, "accord sans tierce du mode " + m.id + " relu a l'identique : " + texte);
                }

    // Deux degres du meme chiffre (b7 et 7 dans fx-mineur-plus) : celui sur lequel l'accord tient dans le mode.
    verifier (dans ("fx-mineur-plus", "la", "VII") == "sol si re" && dans ("fx-mineur-plus", "la", "vii°") == "sol# si re"
                  && dans ("fx-mineur-plus", "la", "V7") == "mi sol# si re" && dans ("fx-mineur-plus", "la", "v7") == "mi sol si re",
              "fx-mineur-plus : VII = sol majeur, vii° = sol# diminue, V7 et v7");
    verifier (dans ("fx-mineur-plus", "la", "#VII") == "sol# si# re#" && dans ("fx-mineur-plus", "la", "bvii°") == "sol sib reb"
                  && dans ("fx-mineur-plus", "la", "i7") == "la do mi sol" && dans ("fx-mineur-plus", "la", "i7[#7]") == "la do mi sol#",
              "fx-mineur-plus : # monte depuis le plus bas, b descend depuis le plus haut ; i7 prend le premier 7 du mode");

    // Un mode sans le degre demande : gamme des notes naturelles pour la fondamentale, message pour la septieme.
    const auto sansSeptieme = lireAccord (s, base.mode ("pentatonique-majeure")->degres, "I7");
    verifier (! sansSeptieme && sansSeptieme.erreur.find ("entre crochets") != std::string::npos, "pentatonique : I7 refuse, le message dit quoi ecrire");
    verifier (dans ("pentatonique-majeure", "do", "I7[b7]") == "do mi sol sib" && dans ("pentatonique-majeure", "do", "IV") == "fa la do"
                  && dans ("pentatonique-majeure", "do", "vi7") == "la do mi sol", "pentatonique : I7[b7], IV, vi7");

    for (const char* t : { "", "Iv", "VIII", "I°", "iø", "i+", "V7/", "V7/ii7", "V7/ii/V", "H", "b#I", "V8", "I7[", "I7[]", "I7[b9]",
                           "I[b7]", "IM7", "vii°7[b7]", "vsus4", "V7sus4[b7]", "Vsus4[4]", "V7sus2", "V5[5]", "isus2" })
    {
        const auto a = lireAccord (s, base.mode ("ionien")->degres, t);
        verifier (! a && ! a.erreur.empty(), std::string ("chiffrage refuse avec un message : \"") + t + "\"");
    }

    // Accords construits par la regle du systeme dans un mode, ecrits dans ce mode.
    const auto du = [&] (const char* mode, int sons, std::vector<std::string>* refus = nullptr) {
        const auto* m = base.mode (mode);
        return m != nullptr ? chiffrages (s, *m, accordsDuMode (s, m->degres, sons, refus)) : std::string ("mode absent");
    };
    verifier (du ("ionien", 3) == "I ii iii IV V vi vii°", "triades de la majeure");
    verifier (du ("ionien", 4) == "I7 ii7 iii7 IV7 V7 vi7 viiø7", "septiemes de la majeure");
    verifier (du ("eolien", 3) == "i ii° III iv v VI VII", "triades du mineur naturel");
    verifier (du ("eolien", 4) == "i7 iiø7 III7 iv7 v7 VI7 VII7", "septiemes du mineur naturel");
    verifier (du ("dorien", 4) == "i7 ii7 III7 IV7 v7 viø7 VII7", "septiemes du dorien");
    verifier (du ("mineur-harmonique", 3) == "i ii° III+ iv V VI vii°", "triades du mineur harmonique");
    verifier (du ("mineur-harmonique", 4) == "i7 iiø7 III+7 iv7 V7 VI7 vii°7", "septiemes du mineur harmonique");
    verifier (du ("mineur-melodique", 3) == "i ii III+ IV V vi° vii°", "triades du mineur melodique");
    verifier (du ("phrygien-dominant", 3) == "I II iii° iv v° VI+ vii", "triades du phrygien dominant");
    verifier (du ("fx-mineur-plus", 3) == "i ii° III III+ iv v V VI VII vii°", "fx-mineur-plus : v et V sur le cinquieme degre");
    verifier (du ("fx-mineur-plus", 4) == "i7 i7[#7] iiø7 III7 III+7 iv7 v7 V7 VI7 VII7 vii°7", "fx-mineur-plus : v7 et V7, i7 et i7[#7]");

    // Les memes accords, en reference : la fondamentale ne depend plus du mode.
    std::string enReference;
    for (const auto& a : accordsDuMode (s, base.mode ("eolien")->degres, 3))
        enReference += (enReference.empty() ? "" : " ") + ecrireAccordReference (s, a);
    verifier (enReference == "i ii° bIII iv v bVI bVII", "triades du mineur naturel, ecriture de reference");

    // Un mode a cinq sons : la regle rend ce qu'elle peut et dit pourquoi le reste manque.
    std::vector<std::string> refus;
    verifier (du ("pentatonique-majeure", 3, &refus) == "I vi" && refus.size() == 3, "pentatonique majeure : I et vi, trois degres refuses");
    for (const auto& r : refus)
        verifier (r.find ("degre ") == 0 && r.find ("pas d'accord") != std::string::npos, "refus explique : " + r);
    std::vector<std::string> peu;
    verifier (accordsDuMode (s, base.mode ("ionien")->degres, 1, &peu).empty() && peu.size() == 1, "moins de deux sons : un seul refus");

    // Dans chaque mode : chaque accord du mode tient dans sa gamme, et se relit tel qu'il s'ecrit.
    for (const auto& m : base.modes)
        for (int sons : { 3, 4 })
            for (auto a : accordsDuMode (s, m.degres, sons))
                for (a.renversement = 0; a.renversement < sons; ++a.renversement)
                {
                    const auto texte = ecrireAccord (s, m.degres, a);
                    const auto relu = lireAccord (s, m.degres, texte);
                    verifier (accordDansGamme (s, m.gamme, a) && relu && *relu.valeur == a,
                              "accord du mode " + m.id + " : dans sa gamme et relu a l'identique : " + texte);
                }
    const auto v7 = lireAccordReference (s, "V7");
    verifier (v7 && ! accordDansGamme (s, base.mode ("eolien")->gamme, *v7.valeur)
                  && accordDansGamme (s, base.mode ("fx-mineur-plus")->gamme, *v7.valeur), "V7 : hors du mineur naturel, dans fx-mineur-plus");
}

bool contient (const Base& base, const std::string& a, const std::string& b)
{
    for (const auto& e : base.erreurs)
        if (e.find (a) != std::string::npos && e.find (b) != std::string::npos)
            return true;
    return false;
}

void refus (const std::filesystem::path& dossier)
{
    const auto base = chargerBase (dossier);
    verifier (! base.valide() && base.systemes.empty() && base.modes.empty() && base.regles.empty(), "base fautive : rien n'est rendu");
    verifier (contient (base, "systemes.json", "systemes[1].periode"), "periode hors bornes signalee");
    verifier (contient (base, "systemes.json", "systemes[2].naturels"), "noms naturels non croissants signales");
    verifier (contient (base, "systemes.json", "systemes[3].accords.qualites[1].marque"), "deux qualites ecrites pareil signalees");
    verifier (contient (base, "systemes.json", "systemes[4].noms.fr"), "nombre de noms de notes faux signale");
    verifier (contient (base, "modes.json", "familles[0].systeme"), "systeme inconnu signale");
    verifier (contient (base, "modes.json", "familles[1].modes[0].degres") && contient (base, "modes.json", "attendu \"1 2 b3 4 5 6 b7\""),
              "mode qui n'est pas la rotation annoncee : signale, avec l'ecriture attendue");
    verifier (contient (base, "modes.json", "familles[1].modes[1].couleur"), "champ inconnu d'un mode signale");
    verifier (contient (base, "modes.json", "familles[2].degres"), "famille qui ne part pas de 1 signalee");
    verifier (contient (base, "mode \"deux\"", "\"un\" existe deja"), "nom de mode en double signale");
    verifier (contient (base, "modes.json", "familles[3].modes[2].poids.melodie"), "poids : un nombre par degre");
    verifier (contient (base, "modes.json", "familles[4].modes[0].rotation") && contient (base, "modes.json", "b1"),
              "rotation qui demanderait un b1 : refusee");
    verifier (contient (base, "modes.json", "familles[4].modes[1].descendants"), "chemin descendant hors du mode signale");
    verifier (contient (base, "systemes.json", "systemes[5].accords") && contient (base, "systemes.json", "ne se relit pas"),
              "marque qui rend la lecture ambigue signalee");
    verifier (contient (base, "systemes.json", "systemes[6].naturels") && contient (base, "systemes.json", "hors bornes"),
              "nombre trop grand refuse au lieu d'etre tronque");
    verifier (contient (base, "systemes.json", "systemes[7].accords"), "nom de note ambigu signale");
    verifier (contient (base, "profond.json", "imbrication"), "fichier trop imbrique refuse sans plantage");
    // Qualites qui disent leurs sons un a un (accords sans tierce) et suffixes.
    verifier (contient (base, "systemes.json", "systemes[8].accords.qualites[12].degres") && contient (base, "systemes.json", "l'un ou l'autre"),
              "qualite avec des pas et des degres a la fois : refusee");
    verifier (contient (base, "systemes.json", "systemes[9].accords.qualites[12].degres"), "degres d'une qualite qui ne montent pas : refuses");
    verifier (contient (base, "systemes.json", "systemes[10].accords.qualites[13].marque") && contient (base, "systemes.json", "\"sus\" s'ecrit deja"),
              "deux qualites ecrites pareil a cause du suffixe : signalees");
    verifier (contient (base, "systemes.json", "systemes[11].accords.qualites[12].sons"), "qualite de deux sons sans figures : signalee");
    verifier (contient (base, "systemes.json", "systemes[12].accords.qualites[12].degres"), "le 1 parmi les degres d'une qualite : refuse");
    verifier (contient (base, "systemes.json", "systemes[13].accords.qualites[0].classique") && contient (base, "systemes.json", "reserve a une qualite"),
              "chiffrage classique sur une qualite empilee par tierces : refuse");
    verifier (contient (base, "systemes.json", "systemes[14].accords.qualites[12].classique") && contient (base, "systemes.json", "\"7\" s'ecrit deja"),
              "chiffrage classique qui se confond avec une autre ecriture : signale");
    verifier (contient (base, "systemes.json", "systemes[15].accords.qualites[12].retard"), "retard ecrit comme le chiffrage classique : signale");
    if (base.erreurs.size() != 24)
        for (const auto& e : base.erreurs)
            std::cout << "  " << e << "\n";
    verifier (base.erreurs.size() == 24, "vingt-quatre erreurs, pas une de plus (" + std::to_string (base.erreurs.size()) + ")");
}
}

void essaisTheorie (const std::filesystem::path& exemples, const std::filesystem::path& savoir)
{
    gammes();
    refus (exemples / "invalide-theorie");

    const auto base = chargerBase (savoir);
    const auto* s = base.systeme ("12-tet");
    verifier (s != nullptr, "le systeme 12-tet est dans la base");
    if (s == nullptr)
        return;
    hauteurs (*s);
    modes (base, *s);
    reference (base, *s);
    accords (base, *s);
}
