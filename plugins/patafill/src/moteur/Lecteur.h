// Lecture d'un fill : liste d'evenements (ratchets et swing compris) a l'echantillon pres, 48 voix.
// Sans allocation apres prepare().
#pragma once

#include "DonneesPool.h"
#include "Dynamique.h"
#include "Types.h"

#include <droz/filtres.h>

#include <cstdint>

namespace pf
{
/** Un coup joue par une voix : valeurs deja tirees. */
struct Voix
{
    bool active = false;
    const float* g = nullptr;
    const float* d = nullptr;
    double pos = 0.0, debut = 0.0, fin = 0.0, pas = 1.0;
    double fondu = 1.0;      // longueur du fondu de fin, en echantillons du fichier
    double fonduDebut = 0.0; // fondu d'entree (0 = aucun)
    // Tightness : bosse d'attaque (tsA * eA) puis queue raccourcie (sus decroit) ou remontee (1 + tsS * (1 - eS)).
    float tsA = 0.0f, eA = 0.0f, cA = 1.0f, tsS = 0.0f, eS = 1.0f, cS = 1.0f, sus = 1.0f;
    int tsMaintien = 0;
    bool serre = false;
    float gain = 1.0f;
    std::int64_t age = 0;
    int aEch = 0, dEch = 0, rEch = 1, retard = 0;
    float maintien = 1.0f;      // niveau apres le decay (0 = forme pointue)
    double decalG = 0.0, decalD = 0.0; // Haas : retard de chaque canal, en echantillons du fichier
    bool hp = false, lp = false;
    droz::FiltreSVF svfHp, svfLp;
    std::uint64_t ordre = 0;
    int son = -1;
    // Extinction (Gate, Mono) : a partir de l'echantillon `arretA` du bloc courant, fondu en cosinus de `dureeArret`.
    int arretA = -1;
    float phaseArret = 0.0f, pasArret = 0.0f;
};

class Lecteur
{
public:
    static constexpr int nbVoix = 48;
    static constexpr int maxEvts = maxCoups * 4;

    void prepare (double sampleRate) noexcept;
    void reset() noexcept;

    /** Demarre `fill` a l'echantillon `decalage` du prochain process. Les voix en cours finissent leur son. */
    void lancer (const Fill& fill, const DonneesPool& pool, double bpm, float gainNote, float swing, int decalage) noexcept;

    /** Le fill a change pendant la lecture (edition, courbes) : les evenements sont recalcules, la tete de lecture
        reste ou elle est. Rien si aucun fill n'est en cours. */
    void mettreAJour (const Fill& fill) noexcept;

    /** Gate : arrete le fill a l'echantillon `decalage` du prochain process, les voix s'eteignent en 5 ms. */
    void arreter (int decalage) noexcept;

    /** Pitch de tout le kit (demi-tons), pris a chaque nouveau coup. Mono : un coup eteint les voix en cours. */
    void definirPitchKit (float demiTons) noexcept { pitchKit = demiTons; }
    void definirMono (bool m) noexcept { mono = m; }

    /** Pre-ecoute d'un son avec ses reglages de base. */
    void ecouter (int son, const DonneesPool& pool, int decalage) noexcept;

    /** Ajoute le son du bloc dans g et d (n echantillons). */
    void process (float* g, float* d, int n, const DonneesPool& pool) noexcept;

    /** Coupe tout (changement de pool). */
    void couper() noexcept;

    bool joue() const noexcept;           // un fill en cours ou une voix active
    double ticCourant() const noexcept;   // position dans le fill (tics), -1 hors fill
    int voixActives() const noexcept;

    /** Duree du fill lance, en echantillons. */
    std::int64_t dureeFill() const noexcept { return longueurEch; }

private:
    struct Evt
    {
        std::int64_t t = 0;
        int coup = 0;
        float gain = 1.0f, pitch = 0.0f, serre = 0.0f, haas = 0.0f;
    };

    void demarrerVoix (const Coup& c, float gain, int decalage, const DonneesPool& pool, float pitchPlus = 0.0f, float serre = 0.0f,
                       float haasPlus = 0.0f) noexcept;
    void rendreVoix (Voix& v, float* g, float* d, int n) noexcept;
    void construireEvts() noexcept;
    void eteindre (Voix& v, int a, float secondes) noexcept;

    double sr = 48000.0;
    Fill fill;
    Evt evts[maxEvts];
    int nbEvts = 0, prochain = 0;
    std::int64_t horloge = 0, longueurEch = 0;
    double echParTic = 1000.0;
    bool enFill = false;
    float gainLance = 1.0f, swingLance = 0.0f, pitchKit = 0.0f;
    bool mono = false;
    int arretDemande = -1;
    Voix voix[nbVoix];
    std::uint64_t compteur = 0;
};
} // namespace pf
