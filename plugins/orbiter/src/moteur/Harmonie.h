// L'harmonie que le generateur suit : tonalite, gamme et grille, lues dans Boson (Cosmogony) ou locales.
// C++ pur, sans JUCE ni allocation apres construction : utilisable partout.
#pragma once

#include <droz/boson.h>
#include <droz/jeu.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace gen
{
namespace b = droz::boson;

/** Un accord de la grille, place dans le temps (en noires depuis le debut du cycle). */
struct Case
{
    b::Accord accord {};
    double debut = 0.0, duree = 4.0;
};

/** Tout ce qu'il faut pour ecrire et jouer une partie. Taille fixe. */
struct Harmonie
{
    int tonique = 9;                  // 0 = do ... 11 = si
    int transposition = 0;
    int rangGamme = 1;                // rang dans droz::boson::gammes()
    uint16_t masque = 0;              // notes de la gamme (bit n = n demi-tons au-dessus de la tonique)
    std::array<int, 7> modeParent {}; // les 7 degres du mode parent (demi-tons depuis la tonique)
    int nbCases = 0;
    std::array<Case, b::maxPas> cases {};
    double cycle = 16.0;              // longueur de la grille en noires
    bool deCosmogony = false;

    /** La case qui joue a `t` noires depuis le debut du cycle (t ramene dans le cycle). */
    int caseA (double t) const noexcept
    {
        if (nbCases <= 0)
            return -1;
        t = std::fmod (t, cycle);
        if (t < 0.0)
            t += cycle;
        for (int i = nbCases - 1; i >= 0; --i)
            if (t >= cases[(size_t) i].debut - 1.0e-9)
                return i;
        return 0;
    }

    /** Fondamentale (classe 0-11, absolue) d'un accord. */
    int fondamentale (const b::Accord& a) const noexcept
    {
        const int d = std::clamp ((int) a.degre, 1, 7) - 1;
        return ((tonique + transposition + modeParent[(size_t) d] + a.alteration) % 12 + 12) % 12;
    }

    /** La gamme vue depuis la classe absolue c : vrai si c est dans la gamme. */
    bool dansGamme (int c) const noexcept
    {
        const int rel = ((c - tonique - transposition) % 12 + 12) % 12;
        return (masque >> rel) & 1u;
    }

    /** Monte (pas > 0) ou descend de `pas` notes de la gamme depuis la hauteur h (h dans la gamme ou non). */
    int pasDeGamme (int h, int pas) const noexcept
    {
        int x = h;
        const int dir = pas >= 0 ? 1 : -1;
        for (int k = 0; k != pas; k += dir)
        {
            int essais = 0;
            do
            {
                x += dir;
            } while (! dansGamme (((x % 12) + 12) % 12) && ++essais < 12);
        }
        return x;
    }

    /** Nombre de pas de gamme entre la classe de la fondamentale r et la hauteur h (signe : au-dessus = positif),
        et l'ecart chromatique restant (0 si h est dans la gamme). */
    void distance (int racine, int h, int& pas, int& reste) const noexcept
    {
        // On part d'une fondamentale situee juste sous h, et on compte les notes de la gamme jusqu'a h.
        int base = h - (((h - racine) % 12) + 12) % 12; // la fondamentale <= h
        int x = base;
        pas = 0;
        while (true)
        {
            const int suivant = pasDeGamme (x, 1);
            if (suivant > h)
                break;
            x = suivant;
            ++pas;
        }
        reste = h - x;
        // repere : octave de la fondamentale comprise dans `pas` via base ; on y ajoute 7 pas par octave au-dessus de 0
        const int octave = (int) std::floor ((base - racine) / 12.0);
        pas += octave * nbNotesGamme();
    }

    int nbNotesGamme() const noexcept
    {
        int n = 0;
        for (int i = 0; i < 12; ++i)
            n += (masque >> i) & 1;
        return n > 0 ? n : 7;
    }

    /** L'inverse de distance : la hauteur a `pas` notes de gamme au-dessus de la fondamentale r (classe), octave 0 =
        la fondamentale dans [0, 12). */
    int hauteur (int racine, int pas, int reste) const noexcept
    {
        const int n = nbNotesGamme();
        const int octave = (int) std::floor ((double) pas / n);
        const int dans = pas - octave * n;
        int x = racine + 12 * octave;
        // Une fondamentale hors gamme (emprunt) : on avance depuis elle comme si elle en faisait partie
        for (int k = 0; k < dans; ++k)
            x = pasDeGamme (x, 1);
        return x + reste;
    }
};

/** Les 7 degres du mode de Boson (meme ordre que droz::boson::Mode). */
inline std::array<int, 7> degresMode (b::Mode m) noexcept
{
    switch (m)
    {
        case b::Mode::majeur: return { 0, 2, 4, 5, 7, 9, 11 };
        case b::Mode::mineur: return { 0, 2, 3, 5, 7, 8, 10 };
        case b::Mode::dorien: return { 0, 2, 3, 5, 7, 9, 10 };
        case b::Mode::phrygien: return { 0, 1, 3, 5, 7, 8, 10 };
        case b::Mode::lydien: return { 0, 2, 4, 6, 7, 9, 11 };
        case b::Mode::mixolydien: return { 0, 2, 4, 5, 7, 9, 10 };
        case b::Mode::locrien: return { 0, 1, 3, 5, 6, 8, 10 };
        case b::Mode::mineurHarmonique: return { 0, 2, 3, 5, 7, 8, 11 };
    }
    return { 0, 2, 3, 5, 7, 8, 10 };
}

/** Les degres d'une gamme a 7 notes depuis son masque ; sinon ceux du mode parent. */
inline std::array<int, 7> degresDe (uint16_t masque, b::Mode parente) noexcept
{
    std::array<int, 7> d {};
    int n = 0;
    for (int i = 0; i < 12 && n < 8; ++i)
        if ((masque >> i) & 1u)
        {
            if (n < 7)
                d[(size_t) n] = i;
            ++n;
        }
    return n == 7 ? d : degresMode (parente);
}

/** Grille locale (sans Cosmogony) : i VI III VII, une mesure par accord, en la mineur. */
inline Harmonie harmonieLocale (int tonique = 9, int rangGamme = 1) noexcept
{
    Harmonie h;
    const auto& g = b::gamme (rangGamme);
    h.tonique = tonique;
    h.rangGamme = rangGamme;
    h.masque = g.masque;
    h.modeParent = degresDe (g.masque, g.parente);
    const int8_t degres[4] = { 1, 6, 3, 7 };
    for (int i = 0; i < 4; ++i)
    {
        h.cases[(size_t) i].accord.degre = degres[i];
        h.cases[(size_t) i].accord.duree = 16;
        h.cases[(size_t) i].debut = 4.0 * i;
        h.cases[(size_t) i].duree = 4.0;
    }
    h.nbCases = 4;
    h.cycle = 16.0;
    return h;
}

/** L'harmonie que publie Cosmogony (etat + zone de jeu ; `jeu` peut etre nul). Grille vide : la tonique tenue une mesure. */
inline Harmonie harmonieDe (const b::Etat& e, const b::Jeu* jeu) noexcept
{
    Harmonie h;
    h.deCosmogony = true;
    h.tonique = ((int) e.tonique % 12 + 12) % 12;
    h.transposition = std::clamp ((int) e.transposition, -12, 12);
    h.rangGamme = (jeu != nullptr && jeu->numero != 0 && jeu->gamme < b::nbGammes) ? (int) jeu->gamme : (int) e.mode;
    const auto& g = b::gamme (h.rangGamme);
    h.masque = g.masque;
    h.modeParent = degresDe (g.masque, g.parente);
    double t = 0.0;
    int n = 0;
    for (int i = 0; i < (int) e.nbPas && i < b::maxPas; ++i)
    {
        const auto& a = e.grille[(size_t) i];
        const double duree = std::max (1, (int) a.duree) / 4.0;
        if (a.degre == 0)
        {
            // pas vide : l'accord d'avant continue (ou la tonique au debut)
            if (n > 0)
            {
                h.cases[(size_t) (n - 1)].duree += duree;
                t += duree;
                continue;
            }
        }
        if (a.tenu && n > 0)
        {
            h.cases[(size_t) (n - 1)].duree += duree;
            t += duree;
            continue;
        }
        auto& c = h.cases[(size_t) n++];
        c.accord = a;
        if (c.accord.degre == 0)
            c.accord.degre = 1;
        c.debut = t;
        c.duree = duree;
        t += duree;
    }
    if (n == 0)
    {
        h.cases[0].accord.degre = 1;
        h.cases[0].debut = 0.0;
        h.cases[0].duree = 4.0;
        n = 1;
        t = 4.0;
    }
    h.nbCases = n;
    h.cycle = t;
    return h;
}

/** Qualite de la triade construite sur le degre d (0-6) du mode parent : 1 majeur, 2 mineur, 3 diminue, 4 augmente. */
inline int qualiteDansMode (const std::array<int, 7>& m, int d) noexcept
{
    const auto note = [&] (int k) { const int i = (d + k) % 7; return m[(size_t) i] + (d + k >= 7 ? 12 : 0); };
    const int tierce = note (2) - note (0), quinte = note (4) - note (0);
    if (tierce == 4 && quinte == 8) return 4;
    if (tierce == 3 && quinte == 6) return 3;
    if (tierce == 3) return 2;
    return 1;
}

/** Le chiffrage classique de Compost pour un accord de Boson, lu dans le mode parent (alteration ecrite devant). */
inline std::string chiffrage (const Harmonie& h, const b::Accord& a)
{
    static const char* romains[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    const int d = std::clamp ((int) a.degre, 1, 7) - 1;
    int q = a.qualite;
    if (q == 0)
        q = a.alteration != 0 ? 1 : qualiteDansMode (h.modeParent, d);
    std::string s;
    if (a.alteration < 0) s += "b";
    if (a.alteration > 0) s += "#";
    std::string r = romains[d];
    const bool minuscule = (q == 2 || q == 3);
    if (minuscule)
        for (auto& c : r)
            c = (char) (c + 32);
    s += r;
    const bool septieme = (a.ajouts & 1u) != 0;
    if (q == 5) { s += "sus2"; return s; }
    if (q == 6) { s += septieme ? "74" : "54"; return s; }
    if (q == 4) s += "+";
    if (q == 3)
    {
        if (septieme)
        {
            // septieme du mode au-dessus d'une triade diminuee : mineure = demi-diminue, sinon diminuee
            const int sept = (h.modeParent[(size_t) ((d + 6) % 7)] + 12 - h.modeParent[(size_t) d]) % 12;
            s += sept == 10 ? "\xC3\xB8" "7" : "\xC2\xB0" "7";
            return s;
        }
        s += "\xC2\xB0";
        return s;
    }
    if (septieme && a.alteration == 0)
        s += "7";
    return s;
}

/** Nom de la tonique pour une recette de Compost (systeme 12-tet). */
inline const char* nomTonique (int classe) noexcept
{
    static const char* noms[12] = { "do", "reb", "re", "mib", "mi", "fa", "fa#", "sol", "lab", "la", "sib", "si" };
    return noms[((classe % 12) + 12) % 12];
}
/** 0.22 (Mes- / Mes+ en « Suit Cosmogony ») : une phrase de `mesures` mesures sur une grille d'une autre longueur.
    `compo` = la grille repetee puis coupee a la phrase (pour ecrire l'idee) ; `jeu` = la grille repetee sur le plus
    petit commun multiple des deux longueurs (la table jouee : la phrase y revient sur d'autres accords, et la grille
    reste calee sur celle de Cosmogony). false : rien a faire, ou trop long (plus de 32 mesures ou de cases). */
inline bool etendrePhrase (const Harmonie& g, int mesures, Harmonie& compo, Harmonie& jeu) noexcept
{
    const int G = std::max (1, (int) std::lround (g.cycle / 4.0));
    if (mesures <= 0 || mesures == G || g.nbCases <= 0 || std::abs (g.cycle - 4.0 * G) > 1.0e-6)
        return false;
    int a = G, bb = mesures;
    while (bb != 0) { const int r = a % bb; a = bb; bb = r; }
    const int T = G / a * mesures;
    if (T > 32)
        return false;
    const auto repeter = [&g, G] (Harmonie& out, int barres) {
        out = g;
        out.cycle = 4.0 * barres;
        int n = 0;
        for (int rep = 0; rep * G < barres; ++rep)
            for (int i = 0; i < g.nbCases; ++i)
            {
                const double debut = 4.0 * G * rep + g.cases[(size_t) i].debut;
                if (debut >= out.cycle - 1.0e-9)
                    break;
                if (n >= (int) out.cases.size())
                    return false;
                out.cases[(size_t) n] = g.cases[(size_t) i];
                out.cases[(size_t) n].debut = debut;
                out.cases[(size_t) n].duree = std::min (g.cases[(size_t) i].duree, out.cycle - debut);
                ++n;
            }
        out.nbCases = n;
        return true;
    };
    Harmonie c, j;
    if (! repeter (c, mesures) || ! repeter (j, T))
        return false;
    compo = c;
    jeu = j;
    return true;
}

} // namespace gen
