// Le role Batterie : les voix et les kits de la Droz Drum Machine (Zomban), utilises par leur chemin et non copies
// (docs/METHODE.md, 4.1), joues par les notes General MIDI de Compost. Humus n'ajoute que ses macros et huit pieces.
#pragma once

#include "Frappes.h"
#include "SaveursKick.h"

#include "drum-machine/src/moteur/Moteur.h"
#include "drum-machine/src/moteur/Usine.h"

#include <atomic>

namespace humus
{
/** Les huit pieces du kit, dans l'ordre de la facade. Numeros stables : un projet les garde. */
enum Piece : int { pKick, pCaisse, pClap, pRim, pCharleys, pToms, pRide, pCrash };

class Batterie
{
public:
    static int nombreDeKits() noexcept { return static_cast<int> (ddm::usine::kits().size()); }
    static const char* nomDuKit (int rang) noexcept;
    static const char* identifiantDuKit (int rang) noexcept;
    /** Le rang d'un kit par son identifiant (stable), -1 s'il est inconnu. */
    static int rangDuKit (const char* id) noexcept;
    /** La piece ou se range un son de la Drum Machine. */
    static Piece pieceDe (droz::kit::Son) noexcept;

    void preparer (double frequence);
    /** Choisit un kit. Le premier appel pour un kit le pese (quelques dizaines de millisecondes) : jamais depuis le fil
        audio. Le fil audio le prend au rendu suivant ; les coups qui sonnent finissent. */
    void poserKit (int rang);
    int kit() const noexcept { return rang.load(); }

    /** La saveur du kick (saveursKick) : 0 joue celui du kit, les autres le kick de teuf, sur la meme note. */
    void poserSaveur (int s) noexcept { saveur = std::clamp (s, 0, nombreDeSaveurs - 1); }

    void regler (const ReglagesFrappes&, const MessagesFrappes&) noexcept;
    /** Rend la piece frappee, -1 si la note n'a pas de son dans le kit. */
    int noteOn (int numero, float velocite) noexcept;
    void toutCouper() noexcept { moteur.toutCouper(); teuf.toutCouper(); }
    /** Les petites differences d'un coup a l'autre repartent du debut : meme passage, meme rendu. */
    void recommencer() noexcept { moteur.recommencer(); }
    void transport (double bpm) noexcept;
    /** Remplit `nombre` echantillons stereo, bornes a 1. */
    void rendre (float* gauche, float* droite, int nombre) noexcept;

private:
    struct KitPret
    {
        ddm::Reglages reglages;
        std::array<ddm::Macros, ddm::nbPistes> macros {};
        std::array<float, ddm::nbPistes> niveaux {}, reverbs {}, delais {};
        float taille = 0.4f, ton = 0.35f;
    };
    static const KitPret& preparerKit (int rang);
    void prendreKit() noexcept;
    void appliquer() noexcept;

    ddm::Moteur moteur;
    ReglagesFrappes reglages;
    MessagesFrappes messages;
    std::array<ddm::ParamsPiste, ddm::nbPistes> pistes {};
    ddm::ParamsKit commun;
    double secondesDelai = 0.375, tempo = 120.0;
    KickTek teuf;
    int saveur = 0;
    float volumeTeuf = 0.0f, pasVolume = 1.0f; // le volume lisse, comme celui du kit
    std::atomic<const KitPret*> demande { nullptr }; // les kits prets ne sont jamais liberes : un pointeur suffit
    const KitPret* joue = nullptr;                   // fil audio
    std::atomic<int> rang { -1 };
};
} // namespace humus
