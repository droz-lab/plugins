// Droz Riff : ce qu'est un riff, en C++ pur, sans JUCE ni allocation (tout se copie tel quel, l'evolution tourne sur le fil audio).
// Une note a un pas, une a six hauteurs, une duree en pas. Le « noyau » est ce qui fait reconnaitre le riff : l'evolution n'y touche pas.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <type_traits>

namespace riff
{
/** Liste a place fixe. Pleine, elle refuse en silence. */
template <typename T, int N>
struct Liste
{
    std::array<T, (size_t) N> d {};
    int n = 0;

    bool push (const T& x) noexcept
    {
        if (n >= N)
            return false;
        d[(size_t) n++] = x;
        return true;
    }
    void retirer (int i) noexcept
    {
        for (int k = i; k + 1 < n; ++k)
            d[(size_t) k] = d[(size_t) k + 1];
        --n;
    }
    T& operator[] (int i) noexcept { return d[(size_t) i]; }
    const T& operator[] (int i) const noexcept { return d[(size_t) i]; }
    T* begin() noexcept { return d.data(); }
    T* end() noexcept { return d.data() + n; }
    const T* begin() const noexcept { return d.data(); }
    const T* end() const noexcept { return d.data() + n; }
};

/** Tri par insertion, stable et sans allocation (std::stable_sort alloue). `avant (a, b)` : a passe avant b. */
template <typename L, typename F>
void trier (L& l, F&& avant) noexcept
{
    for (int i = 1; i < l.n; ++i)
    {
        const auto x = l[i];
        int j = i - 1;
        for (; j >= 0 && avant (x, l[j]); --j)
            l[j + 1] = l[j];
        l[j + 1] = x;
    }
}

constexpr int maxPas = 128, maxNotes = 96, maxVoix = 6;

enum class Genre : uint8_t { note = 0, accord, liaison, pedale };

struct Note
{
    uint8_t p = 0;                          // pas
    uint8_t l = 1;                          // duree en pas
    uint8_t nbm = 1;                        // nombre de hauteurs
    std::array<int8_t, maxVoix> m {};       // hauteurs MIDI, en la mineur ; la derniere est la plus haute
    uint8_t a = 0, g = 0, n = 0, c = 0;     // accent, glisse vers la suivante, noyau, vient de changer
    Genre k = Genre::note;

    int bas() const noexcept { return m[0]; }
    int haut() const noexcept { return m[(size_t) (nbm - 1)]; }
    bool memes (const Note& o) const noexcept
    {
        if (nbm != o.nbm)
            return false;
        for (int i = 0; i < nbm; ++i)
            if (m[(size_t) i] != o.m[(size_t) i])
                return false;
        return true;
    }
};

struct Voie
{
    int len = 16;
    Liste<Note, maxNotes> notes;

    int indice (int p) const noexcept
    {
        for (int i = 0; i < notes.n; ++i)
            if (notes[i].p == p)
                return i;
        return -1;
    }
    bool a (Genre k) const noexcept
    {
        return std::any_of (notes.begin(), notes.end(), [k] (const Note& n) { return n.k == k; });
    }
    /** Une basse de pedale : lente, elle ne bouge pas avec le reste. */
    bool lente() const noexcept { return a (Genre::pedale); }
    void ranger() noexcept { trier (notes, [] (const Note& x, const Note& y) { return x.p < y.p; }); }
};

/** Ce que l'algorithme a decide entre deux accords : la raison d'une liaison, ou celle de se taire. */
enum class Raison : uint8_t { aucune = 0, passage, approche, anticipation, broderie, reponseGrave, tropProches, voixProches, silence, tropFaible, dejaUne, pasDemandee };
struct Dit
{
    Raison quoi = Raison::aucune; // la raison trouvee
    Raison tu = Raison::aucune;   // pourquoi on se tait quand meme ; aucune = la liaison est jouee
    uint8_t nb = 0;               // notes de passage
    int8_t h0 = 0, h1 = 0;        // voix du haut de l'accord, puis du suivant
};

enum class Famille : uint8_t { imbrique = 0, acid, accords, melodie, lourd, poly, ostinato, rock, afro, nb };

struct Riff
{
    Famille fam = Famille::imbrique;
    int nb = 1; // nombre de voies ecrites (1 ou 2)
    std::array<Voie, 2> v {};
    Liste<Dit, 8> dit;
};
static_assert (std::is_trivially_copyable_v<Riff>);

/** Reglages des generateurs. */
struct Consigne
{
    double imb = 0.8; // 1 : la sequence 2 remplit les trous ; 0 : elle frappe avec la 1
    int rich = 3;     // 1 a 4
    int lien = 2;     // 0 a 3
    int air = 2;      // 1 a 3
    int lenA = 0, lenB = 0; // 0 : au choix du generateur
};
} // namespace riff
