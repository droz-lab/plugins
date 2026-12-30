// Tables d'ondes d'usine de Humus et table de sinus de la FM. Calculees une fois, au premier `banque()` (donc hors
// du fil audio : le moteur l'appelle dans `preparer`), et partagees par toutes les instances.
// C++ pur, sans JUCE. Aucune allocation apres la construction.
#pragma once

#include "Briques.h"

#include <complex>
#include <vector>

namespace humus
{
constexpr int nombreDeTables = 4;   // Harmoniques, Voyelles, Resonance, Creuse
constexpr int ondesParTable = 8;    // Forme passe de l'une a l'autre en fondu
constexpr int niveauxDeTable = 18;  // 512, 384, 256, 192, ... 3, 2, 1 harmoniques
constexpr double bandeUtile = 0.3;  // part de la frequence de calcul que les harmoniques ne depassent pas
constexpr int harmoniquesMax = 512;
constexpr int tailleSinus = 2048;

/** Une onde a un niveau : `taille` echantillons d'une periode, avec une garde avant et trois apres pour
    l'interpolation cubique. `donnees` pointe sur l'echantillon 0. */
struct Onde
{
    const float* donnees = nullptr;
    int taille = 0;
};

/** Interpolation cubique (Hermite, quatre points) dans une onde. `phase` de 0 inclus a 1 exclu. */
inline float lireOnde (const Onde& o, double phase) noexcept
{
    const double x = phase * o.taille;
    const int i = static_cast<int> (x);
    const float f = static_cast<float> (x - i);
    const float* t = o.donnees + i;
    const float y0 = t[-1], y1 = t[0], y2 = t[1], y3 = t[2];
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + y1;
}

class Banque
{
public:
    Banque()
    {
        // Taille d'une periode par niveau : une puissance de deux, au moins huit echantillons par periode de
        // l'harmonique la plus haute, et jamais moins de 512 (l'interpolation cubique laisse alors ses images sous -90 dB).
        size_t total = 0;
        for (int n = 0; n < niveauxDeTable; ++n)
        {
            int puissance = 512;
            while (puissance < 8 * harmoniquesDe (n))
                puissance *= 2;
            taille[n] = puissance;
            total += static_cast<size_t> (taille[n] + garde) * nombreDeTables * ondesParTable;
        }
        donnees.assign (total, 0.0f);

        size_t position = 0;
        std::vector<double> spectre (harmoniquesMax + 1);
        std::vector<std::complex<double>> tampon;
        for (int table = 0; table < nombreDeTables; ++table)
            for (int onde = 0; onde < ondesParTable; ++onde)
            {
                remplirSpectre (table, onde, spectre.data());
                // Meme niveau efficace pour toutes les ondes (celui d'une dent de scie a peu pres), mesure sur le
                // spectre complet : une note aigue, qui perd ses harmoniques, ne monte pas en niveau.
                double energie = 0.0;
                for (int k = 1; k <= harmoniquesMax; ++k)
                    energie += 0.5 * spectre[static_cast<size_t> (k)] * spectre[static_cast<size_t> (k)];
                const double gain = 0.58 / std::sqrt (std::max (energie, 1.0e-12));
                for (int n = 0; n < niveauxDeTable; ++n)
                {
                    const int t = taille[n], harmoniques = harmoniquesDe (n);
                    tampon.assign (static_cast<size_t> (t), {});
                    for (int k = 1; k <= harmoniques; ++k)
                    {
                        // Toutes les harmoniques en phase de sinus : l'onde part de zero, deux ondes voisines
                        // se fondent sans s'annuler.
                        const double a = gain * spectre[static_cast<size_t> (k)];
                        tampon[static_cast<size_t> (k)] = { 0.0, -0.5 * a };
                        tampon[static_cast<size_t> (t - k)] = { 0.0, 0.5 * a };
                    }
                    fourierInverse (tampon);
                    float* d = donnees.data() + position + 1;
                    for (int i = -1; i < t + 3; ++i)
                        d[i] = static_cast<float> (tampon[static_cast<size_t> ((i + t) % t)].real());
                    ondes[table][onde][n] = { d, t };
                    position += static_cast<size_t> (t + garde);
                }
            }

        for (int i = 0; i < tailleSinus + 2; ++i)
            sinus[i] = static_cast<float> (std::sin (2.0 * pi * i / tailleSinus));
    }

    const Onde& onde (int table, int numero, int niveau) const noexcept { return ondes[table][numero][niveau]; }

    /** Sinus d'une phase en tours, de 0 inclus a 1 exclu (interpolation lineaire, erreur sous -110 dB). */
    float sinusDe (float phase) const noexcept
    {
        const float x = phase * tailleSinus;
        const int i = static_cast<int> (x);
        return sinus[i] + (sinus[i + 1] - sinus[i]) * (x - static_cast<float> (i));
    }

    /** Nombre d'harmoniques d'un niveau : 512, 384, 256, 192, 128, 96... puis 3, 2, 1. */
    static constexpr int harmoniquesDe (int niveau) noexcept
    {
        const int base = harmoniquesMax >> (niveau / 2);
        return niveau % 2 == 0 ? base : 3 * base / 4;
    }

    /** Le niveau dont toutes les harmoniques tiennent dans la bande utile (0,3 fois la frequence de calcul, soit
        un peu plus que ce que l'hote peut rendre) : rien d'inutile n'entre dans le filtre et la saturation, qui
        le replieraient. `pas` = frequence de la note / frequence de calcul. */
    static int niveauPour (double pas) noexcept
    {
        const double harmoniques = bandeUtile / std::max (pas, 1.0e-6);
        int n = 0;
        while (n < niveauxDeTable - 1 && static_cast<double> (harmoniquesDe (n)) > harmoniques)
            ++n;
        return n;
    }

private:
    static constexpr int garde = 4;

    /** Amplitude de chaque harmonique (1 a 512) d'une onde d'usine. */
    static void remplirSpectre (int table, int onde, double* a)
    {
        for (int k = 1; k <= harmoniquesMax; ++k)
        {
            const double scie = 1.0 / k;
            double v = 0.0;
            switch (table)
            {
                case 0:
                {
                    // Harmoniques : du son pur a la dent de scie pleine, les aigus arrivent peu a peu.
                    static constexpr double portee[ondesParTable] = { 0.05, 0.8, 1.8, 3.5, 7.0, 14.0, 40.0, 1.0e9 };
                    v = scie * std::exp (-(k - 1) / portee[onde]);
                    break;
                }
                case 1:
                {
                    // Voyelles : une dent de scie passee dans trois formants, pour une note a 110 Hz.
                    static constexpr double formants[ondesParTable][3] = {
                        { 300, 750, 2300 },  { 400, 800, 2600 },  { 750, 1200, 2600 }, { 550, 1750, 2500 },
                        { 400, 2100, 2800 }, { 280, 2300, 3000 }, { 280, 1750, 2200 }, { 400, 1450, 2300 } };
                    static constexpr double poids[3] = { 1.0, 0.55, 0.3 };
                    const double f = 110.0 * k;
                    double filtre = 0.02;
                    for (int i = 0; i < 3; ++i)
                    {
                        const double ecart = (f - formants[onde][i]) / (60.0 + 0.04 * formants[onde][i]);
                        filtre += poids[i] / (1.0 + ecart * ecart);
                    }
                    v = std::pow (scie, 0.6) * filtre;
                    break;
                }
                case 2:
                {
                    // Resonance : une dent de scie avec un pic qui monte dans les harmoniques.
                    const double centre = 2.0 * std::pow (1.55, onde);
                    const double ecart = (k - centre) / (0.6 + 0.12 * centre);
                    v = scie * (0.35 + 5.0 * std::exp (-ecart * ecart)) * std::exp (-k / (6.0 * centre + 8.0));
                    break;
                }
                default:
                {
                    // Creuse : une harmonique sur deux (carre), puis sur trois, sur quatre... Les autres restent,
                    // tres bas, pour que le fondu d'une onde a l'autre soit lisse.
                    const int ecart = onde + 2;
                    v = std::pow (scie, 0.85) * ((k - 1) % ecart == 0 ? 1.0 : 0.03);
                    break;
                }
            }
            a[k] = v;
        }
    }

    /** Transformee de Fourier inverse, taille puissance de deux, sans normalisation. */
    static void fourierInverse (std::vector<std::complex<double>>& a)
    {
        const size_t n = a.size();
        for (size_t i = 1, j = 0; i < n; ++i)
        {
            size_t bit = n >> 1;
            for (; (j & bit) != 0; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap (a[i], a[j]);
        }
        for (size_t longueur = 2; longueur <= n; longueur <<= 1)
        {
            const std::complex<double> w = std::polar (1.0, 2.0 * pi / static_cast<double> (longueur));
            for (size_t i = 0; i < n; i += longueur)
            {
                std::complex<double> wk = 1.0;
                for (size_t k = 0; k < longueur / 2; ++k, wk *= w)
                {
                    const auto u = a[i + k], v = a[i + k + longueur / 2] * wk;
                    a[i + k] = u + v;
                    a[i + k + longueur / 2] = u - v;
                }
            }
        }
    }

    std::vector<float> donnees;
    Onde ondes[nombreDeTables][ondesParTable][niveauxDeTable];
    int taille[niveauxDeTable] {};
    float sinus[tailleSinus + 2] {}; // deux gardes : une phase arrondie a 1 reste dans la table
};

/** La banque commune. Le premier appel la calcule (quelques millisecondes) : a faire hors du fil audio. */
inline const Banque& banque()
{
    static const Banque b;
    return b;
}
} // namespace humus
