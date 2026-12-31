// Briques du moteur de son de Humus : correction d'oscillateur, saturation, filtres, enveloppe, demi-bande.
// C++ pur, sans JUCE, sans allocation : ce dossier est fait pour sortir un jour dans libs/ (Compost l'embarquera).
#pragma once

#include <algorithm>
#include <cmath>

namespace humus
{
constexpr double pi = 3.14159265358979323846;

/** Frequence d'une hauteur MIDI (fractionnaire pendant un glisse), la 440 Hz au numero 69. */
inline double frequenceDeHauteur (double hauteur) noexcept
{
    return 440.0 * std::exp2 ((hauteur - 69.0) / 12.0);
}

/** Correction d'une discontinuite de dent de scie, sur quatre echantillons (deux avant, deux apres) : residu de
    l'echelon lisse par une B-spline cubique (Valimaki, Pekonen, Nam, « Perceptually informed synthesis of bandlimited
    classical waveforms using integrated polynomial interpolation », 2012). Environ 15 dB de repliement en moins que
    la correction sur deux echantillons. `t` = phase (0..1), `dt` = pas de phase, 0,25 au plus.
    La dent de scie corrigee vaut 2t - 1 - polyBlep (t, dt). */
inline double polyBlep (double t, double dt) noexcept
{
    if (t < dt)
    {
        const double d = t / dt;
        return (((3.0 * d - 8.0) * d * d + 16.0) * d - 12.0) / 12.0;
    }
    if (t < 2.0 * dt)
    {
        const double d = t / dt - 1.0;
        return ((((-d + 4.0) * d - 6.0) * d + 4.0) * d - 1.0) / 12.0;
    }
    if (t > 1.0 - dt)
    {
        const double d = (t - 1.0) / dt + 1.0;
        return ((((-3.0 * d + 4.0) * d + 6.0) * d + 4.0) * d + 1.0) / 12.0;
    }
    if (t > 1.0 - 2.0 * dt)
    {
        const double d = (t - 1.0) / dt + 2.0;
        return d * d * d * d / 12.0;
    }
    return 0.0;
}

/** Tangente hyperbolique approchee (fraction rationnelle) : pente 1 a zero, vaut exactement 1 a partir de 3,
    avec une pente nulle au raccord. Bornee a 1 en valeur absolue : c'est elle qui borne le filtre et la sortie. */
inline float tanhRapide (float x) noexcept
{
    if (x >= 3.0f)
        return 1.0f;
    if (x <= -3.0f)
        return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/** Etat d'un filtre (quatre etages pour l'echelle, deux pour les variables d'etat). */
struct EtatFiltre
{
    float s1 = 0.0f, s2 = 0.0f, s3 = 0.0f, s4 = 0.0f;
    void vider() noexcept { s1 = s2 = s3 = s4 = 0.0f; }
};

constexpr float rattrapageEchelle = 0.4f; // part du niveau perdu par la resonance, rendue en sortie

/** Filtre en echelle a quatre etages (24 dB par octave), forme trapezoidale sans retard dans la boucle
    (Zavalishin, The Art of VA Filter Design, chap. 5). La boucle est resolue comme si elle etait lineaire, puis
    l'entree du premier etage passe par une saturation : c'est elle qui borne l'auto-oscillation et donne le grain.
    `g` = tan (pi * coupure / frequence d'echantillonnage), `k` = retour, de 0 a un peu plus de 4 (il siffle a 4). */
inline float filtreEchelle (EtatFiltre& e, float x, float g, float k) noexcept
{
    // Niveau d'entree dans la saturation. Bas : un oscillateur seul reste propre et la resonance garde sa pointe
    // (mesure : a 0,6 la pointe etait ecrasee, 3 dB au lieu de 9 pour une resonance de 80 %).
    constexpr float pousse = 0.3f;
    const float G = g / (1.0f + g), un = 1.0f - G;
    const float G2 = G * G;
    const float S = (G2 * G * e.s1 + G2 * e.s2 + G * e.s3 + e.s4) * un;
    float u = (x - k * S) / (1.0f + k * G2 * G2);
    u = tanhRapide (u * pousse) / pousse;
    // Une echelle perd du niveau quand la resonance monte : la sortie le rattrape en partie.
    const float sortie = 1.0f + rattrapageEchelle * k;

    float v = (u - e.s1) * G;
    float y = v + e.s1;
    e.s1 = y + v;
    v = (y - e.s2) * G;
    y = v + e.s2;
    e.s2 = y + v;
    v = (y - e.s3) * G;
    y = v + e.s3;
    e.s3 = y + v;
    v = (y - e.s4) * G;
    y = v + e.s4;
    e.s4 = y + v;
    return y * sortie;
}

/** Filtre a variables d'etat, forme trapezoidale (Cytomic, SvfLinearTrapOptimised2). Stable quelle que soit la
    vitesse a laquelle la coupure bouge. `k` = amortissement (2 = sans resonance, vers 0 = tres resonant). */
inline void filtreEtat (EtatFiltre& e, float x, float g, float k, float& bas, float& bande, float& haut) noexcept
{
    const float a1 = 1.0f / (1.0f + g * (g + k));
    const float a2 = g * a1, a3 = g * a2;
    const float v3 = x - e.s2;
    const float v1 = a1 * e.s1 + a2 * v3;
    const float v2 = e.s2 + a2 * e.s1 + a3 * v3;
    e.s1 = 2.0f * v1 - e.s1;
    e.s2 = 2.0f * v2 - e.s2;
    bas = v2;
    bande = v1;
    haut = x - k * v1 - v2;
}

/** Le haut-parleur d'un ampli : coupe le bas sous 80 Hz et le haut au-dessus de 4 kHz (24 dB par octave), avec une bosse
    vers 2,5 kHz. `dose` de 0 (rien) a 1 : les coupures descendent des bords vers ces valeurs. */
class Baffle
{
public:
    /** Fondu de 10 ms entre le son direct et le baffle : ses filtres partent vides, un saut du reglage claquerait. */
    void allumer (bool oui) noexcept { visee = oui ? 1.0f : 0.0f; }
    void caler() noexcept { melange = visee; }
    bool actif() const noexcept { return visee > 0.0f || melange > 0.0f; }
    void vider() noexcept { bas.vider(); haut1.vider(); haut2.vider(); presence.vider(); }
    void regler (double cadence, float dose) noexcept
    {
        const auto g = [cadence] (float hertz) noexcept
        { return static_cast<float> (std::tan (3.14159265358979323846 * std::min (static_cast<double> (hertz), 0.45 * cadence) / cadence)); };
        gBas = g (15.0f * std::exp2 (2.415f * dose));       // 15 -> 80 Hz
        gHaut = g (18000.0f * std::exp2 (-2.17f * dose));   // 18 -> 4 kHz
        gPresence = g (2500.0f);
        bosse = 0.9f * dose;
        pas = static_cast<float> (100.0 / cadence);
    }
    float traiter (float x) noexcept
    {
        float b, m, h;
        filtreEtat (bas, x, gBas, 1.41f, b, m, h);
        float y = h;
        filtreEtat (presence, y, gPresence, 1.0f, b, m, h);
        y += bosse * m;
        filtreEtat (haut1, y, gHaut, 1.85f, b, m, h);
        filtreEtat (haut2, b, gHaut, 0.77f, y, m, h);
        melange = visee > melange ? std::min (visee, melange + pas) : std::max (visee, melange - pas);
        return x + (y - x) * melange;
    }

private:
    EtatFiltre bas, haut1, haut2, presence;
    float gBas = 0.0f, gHaut = 1.0f, gPresence = 0.1f, bosse = 0.0f, melange = 0.0f, visee = 0.0f, pas = 0.002f;
};

/** Coefficients d'une enveloppe, pour une cadence donnee : communs a toutes les voix. */
struct FormeEnveloppe
{
    float attaque = 1.0f, chute = 1.0f, relache = 1.0f; // part du chemin faite a chaque pas (1 = d'un coup)
    float tenue = 0.0f;                                 // niveau tenu apres la chute (0 = la note s'eteint seule)

    /** Durees en secondes. Attaque : temps pour arriver en haut. Chute et relache : temps pour arriver en bas. */
    void regler (double cadence, double tAttaque, double tChute, float niveauTenu, double tRelache) noexcept
    {
        attaque = part (cadence, tAttaque / 1.466); // vise 1,3 et s'arrete a 1 : montee presque droite
        chute = part (cadence, tChute / 6.9);       // vise un cheveu sous la cible : arrive vraiment, en temps fini
        relache = part (cadence, tRelache / 6.9);
        tenue = niveauTenu;
    }

private:
    static float part (double cadence, double tau) noexcept
    {
        return tau * cadence < 0.05 ? 1.0f : static_cast<float> (1.0 - std::exp (-1.0 / (tau * cadence)));
    }
};

/** Enveloppe attaque, chute, tenue, relache, a segments exponentiels. Elle retombe a zero exact (silence vrai) :
    chaque descente vise un peu sous sa cible et s'y arrete, au lieu de s'en approcher sans fin. */
class Enveloppe
{
public:
    void couper() noexcept
    {
        valeur = 0.0f;
        phase = Phase::repos;
    }

    /** Repart de la valeur courante : pas de saut si l'enveloppe sonnait encore. */
    void declencher() noexcept { phase = Phase::attaque; }

    void relacher() noexcept
    {
        if (phase != Phase::repos)
            phase = Phase::relache;
    }

    /** Vrai quand l'enveloppe ne produira plus rien sans nouveau declenchement. */
    bool eteinte (const FormeEnveloppe& f) const noexcept
    {
        return phase == Phase::repos || (phase == Phase::chute && f.tenue <= 0.0f && valeur <= 0.0f);
    }

    float courante() const noexcept { return valeur; }

    float suivant (const FormeEnveloppe& f) noexcept
    {
        constexpr float marge = 0.001f;
        switch (phase)
        {
            case Phase::attaque:
                valeur += (1.3f - valeur) * f.attaque;
                if (valeur >= 1.0f)
                {
                    valeur = 1.0f;
                    phase = Phase::chute;
                }
                break;
            case Phase::chute:
                if (valeur > f.tenue)
                    valeur = std::max (f.tenue, valeur + (f.tenue - marge - valeur) * f.chute);
                else
                    valeur = std::min (f.tenue, valeur + (f.tenue + marge - valeur) * f.chute);
                break;
            case Phase::relache:
                valeur += (-marge - valeur) * f.relache;
                if (valeur <= 0.0f)
                {
                    valeur = 0.0f;
                    phase = Phase::repos;
                }
                break;
            case Phase::repos:
                break;
        }
        return valeur;
    }

private:
    enum class Phase { repos, attaque, chute, relache };
    float valeur = 0.0f;
    Phase phase = Phase::repos;
};

/** Filtre demi-bande qui divise la frequence d'echantillonnage par deux : deux branches de passe-tout en
    parallele (structure polyphase), six sections chacune. Phase non lineaire, pas de retard a annoncer.
    Coefficients : filtre d'ordre 12 « raide » des Polyphase halfband filters de musicdsp.org (bande de transition
    de 0,01, rejection verifiee dans tests/moteur_tests.cpp). */
class DemiBande
{
public:
    void vider() noexcept
    {
        for (auto& b : branches)
            b = {};
    }

    /** Deux echantillons a la frequence double (`ancien` puis `recent`) -> un echantillon a la frequence simple. */
    float traiter (float ancien, float recent) noexcept
    {
        return 0.5f * (branches[0].traiter (recent, coefA) + branches[1].traiter (ancien, coefB));
    }

private:
    struct Branche
    {
        float x[6] {}, y[6] {};
        float traiter (float entree, const float* coef) noexcept
        {
            for (int i = 0; i < 6; ++i)
            {
                const float sortie = coef[i] * (entree - y[i]) + x[i];
                x[i] = entree;
                y[i] = sortie;
                entree = sortie;
            }
            return entree;
        }
    };

    static constexpr float coefA[6] = { 0.036681502163648017f, 0.2746317593794541f, 0.56109896978791948f,
                                        0.769741833862266f, 0.8922608180038789f, 0.962094548378084f };
    static constexpr float coefB[6] = { 0.13654762463195771f, 0.42313861743656667f, 0.6775400499741616f,
                                        0.839889624849638f, 0.9315419599631839f, 0.9878163707328971f };
    Branche branches[2];
};
} // namespace humus
