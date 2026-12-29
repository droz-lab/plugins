// Droz Snare, moteur : layers, zones, fondus, enveloppes, oscillateur, variations. C++ pur, sans JUCE.
// Plusieurs instances peuvent coexister (aucune variable globale). Aucune allocation apres prepare().
#pragma once

#include "Types.h"

#include <vector>

#include <droz/dsp.h>
#include <droz/filtres.h>

namespace snare
{
/** Options d'un coup. */
struct OptionsCoup
{
    int note = 60;
    float velocite = 1.0f;          // 0..1
    std::uint32_t graine = 1;       // hasard des micro-variations
    bool variations = true;         // false : l'ecran et l'export (son sans variation)
};

/** Options d'un rendu hors temps reel (ecran, export, analyse). */
struct OptionsRendu
{
    int seulLayer = -1;             // >= 0 : seulement ce layer (analyse, traits des layers a l'ecran)
    int seulRole = -1;              // >= 0 : seulement les layers de ce role (mesure de ressemblance)
    bool sansZones = false;         // true : les zones ne coupent pas (mesure de ressemblance)
    bool forcerActif = false;       // true : ignore mute / solo / on (traits des layers)
    float velocite = 1.0f;
    int note = 60;
};

class Moteur
{
public:
    Moteur();

    void prepare (double sampleRate);
    void reinitialiser() noexcept;     // coupe tout, sans fondu

    /** Fil audio : nouveaux reglages (copies). Les samples et enveloppes sont pris au coup suivant. */
    void setParams (const Params& p) noexcept { params = p; }
    void setModele (const Modele& m) noexcept { modele = m; }
    const Modele& getModele() const noexcept { return modele; }

    /** Declenche un coup au debut du prochain echantillon rendu. */
    void declencher (const OptionsCoup& o) noexcept;

    /** Rend n echantillons (ecrase L et R). */
    void rendre (float* L, float* R, int n) noexcept;

    /** Lissage : les reglages continus sautent a leur cible (debut de rendu, rendu hors ligne). */
    void caler() noexcept;

    bool actif() const noexcept;
    /** Position du coup le plus recent, en secondes (tete de lecture de l'ecran), -1 si rien ne joue. */
    double positionDernierCoup() const noexcept;
    /** Plus vieille generation de modele encore utilisee par un coup qui sonne (purge des samples). */
    std::uint64_t generationMin() const noexcept;

    //==========================================================================
    // Rendus hors temps reel (allouent : jamais dans le fil audio).

    /** Un coup complet, sans variation, dans L et R (taille = n). */
    static void rendreCoup (const Params& p, const Modele& m, double sr, int n, float* L, float* R,
                            const OptionsRendu& o = {});

    /** Ressemblance (correlation 0..1) des deux sons de part et d'autre de chaque frontiere. */
    static void mesurerRho (const Params& p, Modele& m, double sr);

    /** Gain de zone d'un role au temps t (ms), avec la loi de fondu. Public pour les tests et l'ecran. */
    static float gainZone (Role r, float tMs, const Params& p, const float rho[2]) noexcept;
    /** Loi de fondu croise : u dans 0..1, rho dans 0..1. entrant = true : le son qui arrive. */
    static float loiFondu (float u, float rho, bool entrant) noexcept;
    /** Frontieres et fondus reellement appliques (fondus raccourcis s'ils se chevauchent). */
    static void zonesEffectives (const Params& p, float b[2], float x[2]) noexcept;

private:
    struct EtatLayer
    {
        double pos = 0.0;         // position de lecture dans le sample
        double phase = 0.0;       // SYNTH
        bool demarre = false, fini = false, entreeVide = false, microFondu = false;
        int depuis = 0;
        int curseur[3] {};
        droz::FiltreSVF filtre;
        float filtreX = 0.0f;     // reglage applique au filtre (pour la mise a jour par paquets)
        float varVol = 1.0f, varPitch = 0.0f, varFiltre = 0.0f;
        int varDepart = 0;
        float keyRatio = 1.0f;
    };

    struct Voix
    {
        bool active = false;
        long long t = 0;          // echantillons depuis le coup
        int fondu = 0;            // > 0 : en train d'etre coupee (echantillons restants)
        int silence = 0;          // echantillons consecutifs sous le seuil apres la fin des layers
        float velGain = 1.0f, velX = 0.0f, attaqueGain = 1.0f;
        int note = 60;
        Modele m;                 // modele fige au declenchement
        float decal[nbLayers] {}, fin[nbLayers] {}, fout[nbLayers] {}, cin[nbLayers] {}, cout[nbLayers] {};
        Role role[nbLayers] {};
        bool keytrack[nbLayers] {}, envPitch[nbLayers] {}, inverse[nbLayers] {}, joue[nbLayers] {};
        bool parts = false;
        Params zones;             // frontieres et fondus figes
        bool masterEnv = true;    // Master env allumee au declenchement
        int curseurMaster = 0;
        double phase0 = 0.0;      // SYNTH
        EtatLayer e[nbLayers];
    };

    void demarrerVoix (Voix& v, const OptionsCoup& o) noexcept;
    float tirage (int layer, int quoi, std::uint32_t graine) noexcept;
    void rendreVoix (Voix& v, float* L, float* R, int n) noexcept;

    double sr = 48000.0;
    Params params;
    Modele modele;
    Voix voix[maxVoix];
    std::uint64_t ordre[maxVoix] {}, compteur = 0;
    float precedent[nbLayers][4] {};    // dernier tirage, pour ne jamais retomber presque pareil

    struct Lisses
    {
        droz::Smoother vol, panL, panR, pitch, filtre, sat, haas, largeur;
    } lisse[nbLayers];

    // Sortie de chaque layer, toutes voix confondues, pour l'echantillon en cours : Width, Haas et pan s'y appliquent.
    float accL[nbLayers] {}, accR[nbLayers] {};
    // Haas : une ligne de retard par layer et par canal (taille fixee dans prepare), ecriture commune.
    std::vector<float> retard[nbLayers][2];
    int tailleRetard = 1, ecriture = 0;
    int queueRetard = 0;                // echantillons a rendre encore apres la derniere voix (fin des retards)
    void sortirLayers (float& L, float& R) noexcept;
    float coupeFondu = 0.003f;          // s, coupe d'un coup par le suivant
};
} // namespace snare
