// Le moteur : seize pistes, deux voix chacune, leur traitement, les envois et les sorties. Sans JUCE, sans allocation
// apres prepare. Le rendu ne depend pas de la taille des blocs : tout se regle toutes les 16 echantillons.
#pragma once

#include "Elan.h"
#include "Espace.h"

#include <atomic>

namespace ddm
{
struct ParamsPiste
{
    Macros macros {};
    float niveau = 1.0f, pan = 0.0f, delai = 0.0f, reverb = 0.0f; // gain, -1..1, 0..1, 0..1
    bool muette = false, solo = false;
};

struct ParamsKit
{
    float filtre = 0, disto = 0, clipper = 0, punch = 0, grave = 0, court = 0, sale = 0, loin = 0, largeur = 1, basse = 0;
    float volume = 1.0f, taille = 0.4f, ton = 0.35f, retour = 0.35f;
    double secondesDelai = 0.375;
    int tonique = -1; // 0 = do ... 11 = si ; -1 = personne ne la donne
};

/** Ce que le moteur montre a l'interface, sans verrou. */
struct Vues
{
    static constexpr int nbCases = 384;     // une mesure
    static constexpr int nbBasse = 2400;    // 400 ms apres le dernier kick
    std::array<std::atomic<uint32_t>, nbPistes> frappes {};
    std::array<std::atomic<float>, nbPistes> forces {}, cretes {};
    std::array<std::array<std::atomic<float>, nbCases>, droz::kit::maxGroupes> mesure {}; // crete par groupe, calee sur la mesure
    std::atomic<int> caseCourante { -1 };
    std::array<std::atomic<float>, nbBasse> basse {}; // entree laterale depuis la frappe du kick
    std::atomic<bool> basseVue { false };
    std::atomic<float> sortie { 0.0f };
};

class Moteur
{
public:
    static constexpr int pas = 16;
    static constexpr int nbBus = 1 + nbSortiesSeparees;
    using Samples = std::array<Son2, nbPistes>;

    void prepare (double frequence)
    {
        sr = (float) frequence;
        for (auto& e : etats)
            for (auto& v : e.voix)
                v.prepare (frequence);
        for (auto& e : etats)
            e.elan.prepare (frequence);
        reverb.prepare (frequence);
        delai.prepare (frequence);
        lisse = 1.0f - std::exp (-(float) pas / (0.012f * sr));
        reset();
    }

    void reset() noexcept;

    /** Nouvelle configuration (fil audio). Les coups dont le sample a disparu s'eteignent. */
    void configurer (const Reglages& r, const Samples& s, uint32_t generation) noexcept;
    /** Plus aucun coup ne lit un sample absent de cette generation. */
    std::atomic<uint32_t> generationPropre { 0 };

    void regler (const std::array<ParamsPiste, nbPistes>& p, const ParamsKit& q) noexcept { params = p; kit = q; }

    void note (int note, float force, float demiTons, float duree) noexcept;
    /** Joue une piste (ecoute a la souris). coucheSeule : -1 = toutes. */
    void jouer (int piste, float force, float demiTons, float duree, int coucheSeule = -1) noexcept;
    /** Lance l'elan d'une piste ; le coup est attendu dans `echantillons`. frapper : le coup part tout seul (ecoute). */
    void elan (int piste, int echantillons, float force, bool frapper = false, bool annonce = false, uint32_t graine = 0) noexcept;
    /** Coupe les elans que l'annonce a lances (pas ceux d'une note ni de l'ecoute). */
    void couperElans() noexcept;
    void couperElan (int piste) noexcept;
    const Piste& piste (int i) const noexcept { return reglages.pistes[(size_t) i]; }
    const Elan& elanDe (int piste) const noexcept { return reglages.pistes[(size_t) piste].elan; }
    bool elanPret (int piste) const noexcept { return reglages.pistes[(size_t) piste].active != 0 && reglages.pistes[(size_t) piste].elan.type != 0; }
    /** Piste dont l'elan repond a cette note, -1 si aucune. */
    int elanDeNote (int note) const noexcept;

    void toutCouper() noexcept
    {
        for (auto& e : etats)
        {
            e.elan.couper();
            e.attente = 0;
        }
        for (auto& e : etats)
            for (auto& v : e.voix)
                v.couper (6.0f);
    }
    /** Les petites differences d'un coup a l'autre repartent du debut (depart du transport) : rendu repetable. */
    void recommencer() noexcept
    {
        for (auto& e : etats)
            e.coups = 0;
    }

    /** Rend n echantillons. sorties[b] : { gauche, droite } a remplir, ou nullptr si la sortie est eteinte (la piste
        va alors dans la principale). phaseMesure : place dans la mesure, negative si le transport est arrete. */
    void rendre (float* const (*sorties)[2], int n, const float* basse, double phaseMesure, double pasMesure) noexcept;

    /** Piste jouee par une note, -1 si aucune. transpose : demi-tons a ajouter (toms). */
    int pisteDeNote (int note, float& transpose) const noexcept;

    Vues vues;

private:
    /** Hauteur imposee a la queue d'un kick par la tonalite, 0 = libre. */
    float queueImposee (int piste) const noexcept;
    struct Etat
    {
        std::array<Voix, 2> voix {};
        VoixElan elan;
        bool annonce = false;      // l'elan vient de l'annonce, pas d'une note
        int attente = 0;           // echantillons avant le coup d'ecoute, 0 = aucun
        float forceAttente = 0.0f;
        int prochaine = 0;
        uint32_t coups = 0;
        int queue = 0; // echantillons de traitement restants apres le dernier coup
        float gG = 0, gD = 0, eD = 0, eR = 0;         // gains lisses
        float gG1 = 0, gD1 = 0, eD1 = 0, eR1 = 0;     // valeur au debut du pas
        Svf filtre[2], coupeBas[2];
        Satur disto[2], clip[2];
        float grave[2] {}, vite = 0, lent = 0, tenu[2] {}, phaseSale = 1.0f;
        float crete = 0.0f;
        bool pose = false;
    };

    void controler() noexcept;
    void traiter (Etat& e, bool estKick, float* g, float* d, int n) noexcept;
    void reposer (Etat& e) noexcept;
    static float doux (float x) noexcept
    {
        const float a = std::abs (x);
        return a <= 0.7f ? x : std::copysign (0.7f + 0.28f * std::tanh ((a - 0.7f) / 0.28f), x);
    }

    float sr = 48000.0f, lisse = 0.1f;
    uint32_t compteur = 0;
    Reglages reglages;
    Samples samples {};
    std::array<ParamsPiste, nbPistes> params {};
    ParamsKit kit;
    std::array<Etat, nbPistes> etats {};
    Reverb reverb;
    Delai delai;
    uint32_t generation = 0;

    // Macros du kit, lissees, et ce qu'on en tire
    struct Lisse { float filtre = 0, disto = 0, clipper = 0, punch = 0, grave = 0, sale = 0, loin = 0, largeur = 1, basse = 0, volume = 1; } k;
    float volume1 = 1.0f;
    bool pose = false;
    float hzFiltre = 20000, mixFiltre = 0, hzBasse = 20, mixBasse = 0, gainGrave = 0, coefGrave = 0, gDisto = 1, cDisto = 1, mixDisto = 0;
    float seuil = 1, cClip = 1, mixClip = 0, pasSale = 1, crans = 0, mixSale = 0, vA = 0, vR = 0, lA = 0, lR = 0;

    // Vue de la basse
    int ecritBasse = Vues::nbBasse, comptBasse = 0;
    float sommeBasse = 0.0f, creteBasse = 0.0f;
};
} // namespace ddm
