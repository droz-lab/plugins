#pragma once

#include "compost/motifs.h"

#include <algorithm>
#include <cmath>
#include <vector>

// Pitch bend de la melodie (etape AM de la chaine 6 ; regle melodie-bend de savoir/regles/lignes.json).
//
// Une glissade pour un synthe sans portamento : quand deux notes differentes de la melodie se touchent (la seconde
// attaque a la fin de la premiere, ou avant si le glide les fait chevaucher), la seconde attaque avec la molette deja
// tournee de l'ecart entre les deux (elle sonne a la hauteur de la premiere), puis la molette revient au centre en
// ligne droite (en demi-tons) pendant la duree de la glissade : la note "glisse" jusqu'a sa hauteur. Le synthe doit
// avoir la meme etendue de molette (le plugin l'annonce par le RPN 0 au depart ; un synthe qui l'ignore se regle a la
// main). Un ecart plus grand que l'etendue est borne : la glissade part de l'etendue, et la note arrive juste.
//
// Remise a zero garantie : chaque glissade finit au centre (8192), aucune note ne commence en dehors d'une glissade
// avec la molette tournee, et la premiere note du cycle ne glisse jamais (le cycle se rejoue sans heritage du tour
// d'avant). Le plugin renvoie le centre a l'arret, au saut, au contournement, au role muet ou change.
//
// Tout est calcule sur une grille propre a chaque glissade (son debut, puis un pas de pasBend) : meme entree, meme
// sortie, quelle que soit la taille des blocs. Aucune allocation dans les fonctions de valeur.
namespace compost
{
inline constexpr int centreBend = 8192;   // molette au repos (14 bits : 0 a 16383)
inline constexpr int maxBend = 16383;
inline constexpr double pasBend = 1.0 / 128.0;    // en noires : un message au plus par 128e de noire (environ 4 ms a 120 BPM)
inline constexpr double dureeBendDefaut = 0.25;   // en noires : une double croche (SUPPOSE), au plus la moitie de la note
inline constexpr double contactBend = 1.0e-3;     // en noires : deux notes separees de moins se touchent

// Les etendues proposees (demi-tons de part et d'autre du centre). 2 : celle de la plupart des synthes et du General
// MIDI ; 12 et 24 : la glissade d'une octave ou deux ; 48 : le plus que les synthes acceptent d'ordinaire.
inline constexpr int etenduesBend[] = { 1, 2, 3, 4, 5, 7, 12, 24, 48 };
inline constexpr int nbEtenduesBend = 9;
inline constexpr int etendueBendDefaut = 2;

struct ReglagesBend
{
    bool actif = false;
    int etendue = etendueBendDefaut; // demi-tons, de 1 a 96
    double duree = dureeBendDefaut;  // en noires, de 1/32 a 1
};

// Une glissade : de "ecart" demi-tons (deja borne a l'etendue, signe : la premiere note moins la seconde) au centre,
// de "debut" a "debut + duree" (en noires).
struct Glissade
{
    double debut = 0.0, duree = 0.0;
    double ecart = 0.0;
    bool bornee = false; // l'ecart reel depassait l'etendue
};

// Valeur de la molette pour un ecart en demi-tons : 8192 + ecart / etendue x 8192, bornee a 0 et 16383.
int valeurBend (double demiTons, int etendue) noexcept;

// Les glissades d'une ligne monophonique de "n" notes, rendues par "note (i, debut, fin, hauteur)" (dates en noires,
// triees par debut). Ecrit au plus "max" glissades dans "sortie", triees, et rend leur nombre. Une note qui commence a la
// meme date que la precedente (accord) ne glisse pas. Sans allocation : le fil du chef et le clip l'appellent tels quels.
template <typename Note>
int calculerGlissades (int n, Note note, const ReglagesBend& r, Glissade* sortie, int max) noexcept
{
    if (! r.actif || n < 2 || sortie == nullptr || max <= 0 || r.etendue < 1)
        return 0;
    const double duree = std::isfinite (r.duree) ? std::clamp (r.duree, 1.0 / 32.0, 1.0) : dureeBendDefaut;
    int nb = 0;
    double d0 = 0.0, f0 = 0.0;
    int h0 = -1;
    note (0, d0, f0, h0);
    for (int i = 1; i < n && nb < max; ++i)
    {
        double d = 0.0, f = 0.0;
        int h = -1;
        note (i, d, f, h);
        const bool valides = std::isfinite (d) && std::isfinite (f) && std::isfinite (d0) && std::isfinite (f0) && h >= 0 && h0 >= 0;
        if (valides && h != h0 && d > d0 + contactBend && d <= f0 + contactBend && f > d)
        {
            const double reel = static_cast<double> (h0 - h);
            const double e = static_cast<double> (r.etendue);
            Glissade g;
            g.debut = d;
            g.duree = std::min (duree, (f - d) * 0.5);
            g.ecart = std::clamp (reel, -e, e);
            g.bornee = std::abs (reel) > e;
            if (g.duree > 1.0e-6 && (nb == 0 || g.debut >= sortie[nb - 1].debut + sortie[nb - 1].duree - 1.0e-9))
                sortie[nb++] = g;
        }
        d0 = d;
        f0 = f;
        h0 = h;
    }
    return nb;
}

// Ce que lisent les valeurs sur un cycle : les glissades triees (pointeur a l'appelant), la longueur du cycle (0 : pas
// de repetition, dates prises telles quelles).
struct ContexteBend
{
    const Glissade* glissades = nullptr;
    int nb = 0;
    int etendue = etendueBendDefaut;
    double cycle = 0.0;
};

// La molette a la date (ramenee dans le cycle) : dans une glissade, l'ecart au dernier point de sa grille atteint
// (debut + k x pasBend, le dernier point a debut + duree vaut le centre) ; ailleurs, le centre.
int valeurBendA (const ContexteBend&, double date) noexcept;

// La prochaine date ou la molette peut changer, a "date" ou apres (dates absolues, le cycle se repete depuis 0) : un
// point de la grille d'une glissade. Rend faux s'il n'y a aucune glissade.
bool prochaineDateBend (const ContexteBend&, double date, double& prochaine) noexcept;

// Les messages d'un cycle (ou d'une piece, cycle = 0) : a chaque point de chaque glissade ou la valeur change, le
// dernier au centre.
struct MessageBend
{
    double date = 0.0; // en noires
    int valeur = centreBend;
};
std::vector<MessageBend> messagesBend (const ContexteBend&);

// Les glissades d'une ligne du moteur (notes triees par debut ; une ligne de melodie est monophonique).
std::vector<Glissade> glissadesDeLigne (const std::vector<NoteRythmee>& notes, const ReglagesBend&);

// Les octets du RPN 0 (etendue de la molette) sur un canal de 0 a 15 : CC 101 = 0, CC 100 = 0, CC 6 = demi-tons,
// CC 38 = 0 (cents), puis le RPN nul (101 et 100 a 127) qui protege le reglage d'une donnee suivante. 18 octets.
void octetsRpnEtendue (int canal, int etendue, unsigned char (&octets)[18]) noexcept;
}
