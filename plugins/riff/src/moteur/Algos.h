// Droz Riff : les moteurs de motifs, portes du banc d'essai (docs dans FICHE.md). Aucun son ici, seulement des notes.
// C++ pur, sans allocation ni verrou. Meme graine = memes notes, sur toutes les machines : tests/reference.txt vient du banc d'essai.
#pragma once

#include "Motif.h"

#include <cmath>
#include <cstdlib>
#include <initializer_list>

namespace riff
{
/** Tirage reproductible (mulberry32). */
struct Hasard
{
    uint32_t a;
    explicit Hasard (uint32_t graine) noexcept : a (graine) {}
    double operator()() noexcept
    {
        a += 0x6D2B79F5u;
        uint32_t t = (a ^ (a >> 15)) * (1u | a);
        t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t;
        return (double) (t ^ (t >> 14)) / 4294967296.0;
    }
    int rang (int n) noexcept { return (int) ((*this)() * n); }
    template <typename T>
    T de (std::initializer_list<T> l) noexcept { return *(l.begin() + rang ((int) l.size())); }
    /** Rang tire selon des poids. */
    int poids (const double* w, int n) noexcept
    {
        double s = 0;
        for (int i = 0; i < n; ++i)
            s += w[i];
        double x = (*this)() * s;
        for (int i = 0; i < n; ++i)
            if ((x -= w[i]) <= 0)
                return i;
        return 0;
    }
    template <typename L>
    void meler (L& l) noexcept
    {
        for (int i = l.n - 1; i > 0; --i)
            std::swap (l[i], l[rang (i + 1)]);
    }
};

using Rangs = Liste<int, maxPas>;

/** Ce qui s'est passe a une etape : assez pour l'ecrire en toutes lettres (texte dans Textes.h), sans chaine sur le fil audio. */
enum class Fait : uint8_t { rien = 0, depart, liaisonAjoutee, noteAjoutee, noteRetiree, hauteur, octave, decalee, glisse,
                            developpe, contraste, depouille, seulNoyau, ornements, noyauNeuf, retour, main, memoire, seconde,
                            longueur, noyauBouge, accent, courbes, premiere };
struct Compte
{
    Fait fait = Fait::rien;
    uint8_t nombre = 0;
    uint8_t sequence = 0; // 1 ou 2, 0 = les deux ou une seule ecrite
    uint8_t autres = 0;   // changements de plus dans la meme etape
};

namespace algos
{
int pgcd (int a, int b) noexcept;
int ppcm (int a, int b) noexcept;
bool dansGamme (int m, int ton) noexcept;
/** Avance de d degres dans la gamme mineure de ton. */
int marche (int m, int d, int ton) noexcept;

struct Rencontres { int cycle = 0, ensemble = 0, seule = 0, dures = 0, trou = 0; };
Rencontres rencontres (const Voie& A, const Voie& B) noexcept;
/** La seconde sequence, choisie en rejouant tout le cycle commun contre la premiere. Fil de l'interface (250 essais). */
Voie imbriquer (const Voie& A, int len, Hasard& r, int ton, double imb, int k = 0) noexcept;

int base (Famille f) noexcept; // hauteur de la tonique du moteur, en la
Riff creer (Famille f, uint32_t graine, const Consigne& c) noexcept;

// Transformations : r devient la nouvelle version. Le noyau garde sa place. Appelables sur le fil audio, sauf noyauNeuf.
Compte etape (Riff& r, uint32_t graine, bool premiereSeule = false) noexcept;
/** Ce que l'evolution a le droit de changer, et vers ou elle va. */
struct Permis
{
    bool noyau = false, ornements = true, accents = true, hauteurs = true, longueurs = false;
    int caractere = 0; // 0 vivante, 1 en construction, 2 en deconstruction
    int combien = 1;
};
/** Une etape de l'evolution, dans les limites donnees. Fil audio. */
Compte evoluer (Riff& r, uint32_t graine, const Permis& p, bool premiereSeule) noexcept;
Compte developper (Riff& r, uint32_t graine) noexcept;
Compte contraster (Riff& r, uint32_t graine) noexcept;
Compte depouiller (Riff& r, uint32_t graine) noexcept;
Compte seulNoyau (Riff& r) noexcept;
Compte ornements (Riff& r, uint32_t graine, int quantite) noexcept;
Compte noyauNeuf (Riff& r, uint32_t graine, const Consigne& c) noexcept;
/** Ecrit une seconde sequence contre la premiere. */
Compte seconde (Riff& r, uint32_t graine, int len, double imb) noexcept;

struct Ecart { int plus = 0, moins = 0; };
Ecart ecart (const Riff& a, const Riff& b) noexcept;
/** Efface les marques « vient de changer ». */
void propre (Riff& r) noexcept;
} // namespace algos
} // namespace riff
