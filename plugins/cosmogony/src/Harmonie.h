// Harmonie de Cosmogony, en C++ pur : gammes, accords en degres -> notes, notes jouees -> accord en degres, noms.
// Un accord est garde en degres (b::Accord) : il reste juste quand la tonalite change.
#pragma once

#include <algorithm>
#include <droz/boson.h>
#include <droz/jeu.h>

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace cosmo::harmonie
{
namespace b = droz::boson;

/** Les 7 notes de la gamme (rang dans b::gammes(), les 25 de Compost) qui sert a batir les accords en degres. Une
    gamme de 5 ou 8 notes prend celles de sa parente a 7 notes ; la gamme exacte part aux generateurs par Boson. */
inline const std::array<int, 7>& gamme (int mode) noexcept
{
    static const auto tables = []
    {
        std::array<std::array<int, 7>, b::nbGammes> t {};
        for (int r = 0; r < b::nbGammes; ++r)
        {
            auto m = b::gammes()[(size_t) r].masque;
            int n = 0;
            for (int k = 0; k < 12; ++k)
                n += (m >> k) & 1;
            if (n != 7)
                m = b::gammes()[(size_t) (int) b::gammes()[(size_t) r].parente].masque;
            int j = 0;
            for (int k = 0; k < 12 && j < 7; ++k)
                if ((m >> k) & 1)
                    t[(size_t) r][(size_t) j++] = k;
        }
        return t;
    }();
    return tables[(size_t) (mode < 0 || mode >= b::nbGammes ? 0 : mode)];
}

inline int mod12 (int x) noexcept { return ((x % 12) + 12) % 12; }

inline int compter (unsigned bits) noexcept
{
    int n = 0;
    for (; bits != 0; bits &= bits - 1)
        ++n;
    return n;
}

/** Hauteur (0-11 au-dessus de la tonique) du degre d (0-6, au-dela : octaves) de la gamme. */
inline int degreGamme (int mode, int d) noexcept
{
    const int o = d >= 0 ? d / 7 : (d - 6) / 7;
    return gamme (mode)[(size_t) (d - 7 * o)] + 12 * o;
}

enum Qualite : uint8_t { selonGamme = 0, majeur, mineur, diminue, augmente, sus2, sus4 };

/** Intervalles de la triade (fondamentale comprise) et de la septieme, selon la qualite. */
inline void triade (const b::Accord& a, int mode, int (&t)[3], int& septieme) noexcept
{
    const int d = a.degre - 1;
    if (a.qualite == selonGamme)
    {
        const int r = degreGamme (mode, d);
        t[0] = 0;
        t[1] = degreGamme (mode, d + 2) - r;
        t[2] = degreGamme (mode, d + 4) - r;
        septieme = degreGamme (mode, d + 6) - r;
        return;
    }
    static const int tpl[7][3] = { { 0, 4, 7 }, { 0, 4, 7 }, { 0, 3, 7 }, { 0, 3, 6 }, { 0, 4, 8 }, { 0, 2, 7 }, { 0, 5, 7 } };
    const int q = a.qualite > 6 ? 1 : a.qualite;
    for (int i = 0; i < 3; ++i)
        t[i] = tpl[q][i];
    septieme = q == diminue ? 9 : 10;
}

/** Fondamentale (0-11, depuis do) de l'accord dans la tonalite. */
inline int fondamentale (const b::Accord& a, int tonique, int mode, int transposition) noexcept
{
    return mod12 (tonique + transposition + degreGamme (mode, a.degre - 1) + a.alteration);
}

/** Notes MIDI de l'accord, voicing serre a partir de la fondamentale au-dessus de 'base'. Retourne le nombre (0 a 5). */
inline int notes (const b::Accord& a, int tonique, int mode, int transposition, int base, int (&out)[5]) noexcept
{
    if (a.degre < 1 || a.degre > 7)
        return 0;
    int t[3] {}, sept = 10;
    triade (a, mode, t, sept);
    // 25/12 : le registre part de la tonique (le V juste au-dessus d'elle, ou en dessous a l'octave -1), quelle que soit
    // la tonalite ; avant, la fondamentale se comptait depuis do et le V sautait d'une octave selon la tonique.
    const int r = base + mod12 (tonique + transposition) + b::demiTonsDepuisTonique (a, degreGamme (mode, a.degre - 1));
    int n = 0;
    for (int i = 0; i < 3; ++i)
        out[n++] = r + t[i];
    if (a.ajouts & 1) out[n++] = r + sept;
    if (a.ajouts & 2) out[n++] = r + 14;
    return n;
}

/** Nom en chiffres romains : I, ii, V7, bVI, vii°, IVsus4... */
inline void nom (const b::Accord& a, int mode, char* dst, int taille) noexcept
{
    if (taille <= 0)
        return;
    if (a.degre < 1 || a.degre > 7)
    {
        std::snprintf (dst, (size_t) taille, "%s", a.tenu ? "-" : ".");
        return;
    }
    static const char* hauts[] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    static const char* bas[] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };
    int t[3] {}, sept = 10;
    triade (a, mode, t, sept);
    const bool mineure = t[1] == 3;
    const char* chiffre = mineure ? bas[a.degre - 1] : hauts[a.degre - 1];
    const char* alt = a.alteration < 0 ? "b" : (a.alteration > 0 ? "#" : "");
    const char* suffixe = "";
    if (t[1] == 3 && t[2] == 6) suffixe = "°";
    else if (t[1] == 4 && t[2] == 8) suffixe = "+";
    else if (t[1] == 2) suffixe = "sus2";
    else if (t[1] == 5) suffixe = "sus4";
    // 25/12 : l'octave choisie se lit apres le nom, comme sur une partition (V 8vb = une octave en dessous de la tonique,
    // V 8va au-dessus, 15mb / 15ma pour deux octaves). Les polices Droz n'ont pas de fleches.
    static const char* oct[] = { " 15mb", " 8vb", "", " 8va", " 15ma" };
    const char* o = oct[(a.octave < -2 ? -2 : (a.octave > 2 ? 2 : a.octave)) + 2];
    std::snprintf (dst, (size_t) taille, "%s%s%s%s%s%s", alt, chiffre, suffixe, (a.ajouts & 1) ? "7" : "", (a.ajouts & 2) ? "9" : "", o);
}

/** Reconnait un accord joue (classes de hauteur, bit k = note k) et le range en degres dans la tonalite.
    Une seule note = l'accord de la gamme sur ce degre. Faux si rien de lisible. 'basse' = note la plus grave (0-11). */
inline bool reconnaitre (uint16_t classes, int basse, int tonique, int mode, int transposition, b::Accord& a) noexcept
{
    if (classes == 0)
        return false;
    const int ton = mod12 (tonique + transposition);
    const auto degreDe = [&] (int pc, int& alteration) {
        const int r = mod12 (pc - ton);
        const auto& g = gamme (mode);
        for (int d = 0; d < 7; ++d) if (g[(size_t) d] == r) { alteration = 0; return d; }
        for (int d = 0; d < 7; ++d) if (g[(size_t) d] == mod12 (r + 1)) { alteration = -1; return d; }
        for (int d = 0; d < 7; ++d) if (g[(size_t) d] == mod12 (r - 1)) { alteration = 1; return d; }
        alteration = 0;
        return 0;
    };
    a = b::Accord {};
    int nb = 0;
    for (int k = 0; k < 12; ++k)
        nb += (classes >> k) & 1;
    if (nb == 1)
    {
        int alt = 0;
        a.degre = (int8_t) (degreDe (basse, alt) + 1);
        a.alteration = (int8_t) alt;
        a.qualite = alt == 0 ? selonGamme : majeur;
        return true;
    }
    static const int tpl[6][3] = { { 0, 4, 7 }, { 0, 3, 7 }, { 0, 3, 6 }, { 0, 4, 8 }, { 0, 2, 7 }, { 0, 5, 7 } };
    int meilleur = -1, meilleureRacine = 0, meilleurTpl = 0;
    for (int essai = 0; essai < 12; ++essai)
    {
        const int racine = mod12 (basse + essai); // la basse d'abord : prefere la position fondamentale
        if (! ((classes >> racine) & 1))
            continue;
        for (int q = 0; q < 6; ++q)
        {
            int dans = 0;
            uint16_t couvert = 0;
            for (int i = 0; i < 3; ++i)
            {
                const int pc = mod12 (racine + tpl[q][i]);
                if ((classes >> pc) & 1) { ++dans; couvert |= (uint16_t) (1u << pc); }
            }
            const int pc7a = mod12 (racine + 10), pc7b = mod12 (racine + 11), pc9 = mod12 (racine + 2);
            for (int pc : { pc7a, pc7b, pc9 })
                if ((classes >> pc) & 1) couvert |= (uint16_t) (1u << pc);
            const int reste = compter ((unsigned) (classes & ~couvert));
            const int score = dans * 10 - reste * 8 - essai - q; // triade complete, rien d'inexplique, basse = fondamentale
            if (dans >= 2 && score > meilleur)
            {
                meilleur = score;
                meilleureRacine = racine;
                meilleurTpl = q;
            }
        }
    }
    if (meilleur < 0)
        return false;
    int alt = 0;
    const int d = degreDe (meilleureRacine, alt);
    a.degre = (int8_t) (d + 1);
    a.alteration = (int8_t) alt;
    static const uint8_t qualites[6] = { majeur, mineur, diminue, augmente, sus2, sus4 };
    a.qualite = qualites[meilleurTpl];
    // Si c'est l'accord de la gamme, on le dit : il suivra un changement de mode.
    b::Accord diat = a;
    diat.qualite = selonGamme;
    int t[3] {}, sept = 10, td[3] {}, septd = 10;
    triade (a, mode, t, sept);
    triade (diat, mode, td, septd);
    if (alt == 0 && t[1] == td[1] && t[2] == td[2])
        a.qualite = selonGamme;
    const bool a7 = ((classes >> mod12 (meilleureRacine + 10)) & 1) || ((classes >> mod12 (meilleureRacine + 11)) & 1);
    const bool a9 = meilleurTpl != 4 && ((classes >> mod12 (meilleureRacine + 2)) & 1);
    a.ajouts = (uint8_t) ((a7 ? 1 : 0) | (a9 ? 2 : 0));
    return true;
}

/** Lit un chiffrage classique (celui du moteur de Compost : "bVII", "V7", "iv", "vii°", "iiø7", "Vsus4", "IM7",
    "V7/ii", "I64"...) ecrit dans le mode, et le range en degres. Faux si illisible. */
inline bool depuisChiffrage (const char* c, int mode, b::Accord& a) noexcept
{
    if (c == nullptr)
        return false;
    struct Lu { int alteration = 0, degre = -1; bool minuscule = false; const char* suite = nullptr; };
    const auto lireRomain = [] (const char* p, Lu& l) {
        if (*p == 'b') { l.alteration = -1; ++p; }
        else if (*p == '#') { l.alteration = 1; ++p; }
        static const char* romains[] = { "vii", "vi", "v", "iv", "iii", "ii", "i" };
        static const int degres[] = { 6, 5, 4, 3, 2, 1, 0 };
        for (int k = 0; k < 7; ++k)
        {
            const char* r = romains[k];
            int n = 0;
            bool min = true, ok = true;
            for (; r[n] != 0; ++n)
            {
                const char x = p[n];
                if (x == r[n]) continue;
                if (x == r[n] - 32) { min = false; continue; }
                ok = false;
                break;
            }
            if (ok)
            {
                l.degre = degres[k];
                l.minuscule = min;
                l.suite = p + n;
                return true;
            }
        }
        return false;
    };
    Lu l;
    if (! lireRomain (c, l))
        return false;
    const char* s = l.suite;
    // Qualite et ajouts, jusqu'a la barre d'un accord secondaire
    bool dim = false, demiDim = false, aug = false, sus4 = false, sus2 = false, maj7 = false, sept = false;
    const char* cible = nullptr;
    for (const char* p = s; *p != 0; ++p)
    {
        if (*p == '/') { cible = p + 1; break; }
        if ((unsigned char) p[0] == 0xC2 && (unsigned char) p[1] == 0xB0) dim = true;       // °
        if ((unsigned char) p[0] == 0xC3 && (unsigned char) p[1] == 0xB8) demiDim = true;   // ø
        if (*p == '+') aug = true;
        if (*p == 'M' && p[1] == '7') maj7 = true;
        if (p[0] == 's' && p[1] == 'u' && p[2] == 's') { if (p[3] == '4') sus4 = true; if (p[3] == '2') sus2 = true; p += 3; continue; }
        if (*p == '7' || (p[0] == '6' && p[1] == '5') || (p[0] == '4' && p[1] == '3') || (p[0] == '4' && p[1] == '2')) sept = true;
    }
    int racine = degreGamme (mode, l.degre) + l.alteration;
    if (cible != nullptr)
    {
        // Accord secondaire : le degre se lit dans la gamme majeure de la cible (V/ii = la dominante de ii).
        Lu t;
        if (! lireRomain (cible, t))
            return false;
        static const int majeure[7] = { 0, 2, 4, 5, 7, 9, 11 };
        racine = degreGamme (mode, t.degre) + t.alteration + majeure[l.degre] + l.alteration;
    }
    racine = mod12 (racine);
    int tierce = l.minuscule ? 3 : 4, quinte = 7;
    if (dim || demiDim) { tierce = 3; quinte = 6; }
    if (aug) { tierce = 4; quinte = 8; }
    if (sus4) tierce = 5;
    if (sus2) tierce = 2;
    uint16_t classes = (uint16_t) ((1u << racine) | (1u << mod12 (racine + tierce)) | (1u << mod12 (racine + quinte)));
    if (sept || demiDim || maj7)
        classes |= (uint16_t) (1u << mod12 (racine + (maj7 ? 11 : 10)));
    if (! reconnaitre (classes, racine, 0, mode, 0, a))
        return false;
    // reconnaitre range depuis la gamme ; on garde la qualite lue quand elle differe de celle de la gamme.
    // 25/12 : l'octave ecrite par nom() (8vb, 8va, 15mb, 15ma), relue pour qu'un nom garde son registre
    int o = 0;
    if (std::strstr (c, "15mb") != nullptr) o = -2;
    else if (std::strstr (c, "15ma") != nullptr) o = 2;
    else if (std::strstr (c, "8vb") != nullptr) o = -1;
    else if (std::strstr (c, "8va") != nullptr) o = 1;
    a.octave = (int8_t) std::clamp (o, -2, 2);
    return true;
}
} // namespace cosmo::harmonie
