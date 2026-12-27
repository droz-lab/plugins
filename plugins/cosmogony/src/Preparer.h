// « Preparer la suite » (22/12, Zomban) : pendant que l'idee joue, on prepare ce qui doit changer, et tout bascule
// d'un bloc au moment choisi (cycle, mesure, impact du drop, ou mesure + fondu).
//
// Reglages de Cosmogony : le moteur ne lit jamais l'APVTS directement, il lit `joue[k]`. Hors preparation, joue = la
// valeur de l'APVTS a chaque bloc. Pendant la preparation, joue reste fige : les potards (souris, hote, controleur
// mappe dans l'hote) bougent, mais rien ne change dans le son. La difference joue / APVTS = les pastilles.
// Reglages des autres plugins Droz : leurs gestes arrivent par Boson (droz/mappeur.h). Pendant la preparation, la
// valeur de depart et la valeur voulue sont notees ; au relache, Cosmogony remet le reglage a son depart (zone
// Reglages), puis impose la valeur voulue a la bascule.
// Tout ce qui tourne ici est sur le fil audio : tableaux de taille fixe, pas d'allocation, pas de verrou.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace cosmo::prepa
{
constexpr int maxLocaux = 40;
constexpr int maxDistants = 24;
constexpr int premiereLigne = 224; // lignes de la zone Reglages (droz/mappage.h) reservees a la preparation
constexpr double mesuresFondu = 2.0;

enum class Etat : int { aucun = 0, capture = 1, arme = 2 };
enum class Quand : int { cycle = 0, mesure = 1, drop = 2, fondu = 3 };

/** Un reglage d'un autre plugin, touche pendant la preparation. Champs atomiques : l'interface les lit. */
struct Distant
{
    std::atomic<uint64_t> instance { 0 }; // 0 = case libre
    std::atomic<int> numero { 0 };
    std::atomic<float> depart { 0.0f }, cible { 0.0f };
    std::atomic<int> source { 0 };
    // fil audio seulement
    bool rendu = false;     // remis a son depart
    bool tenu = false;      // le geste est en cours
    int blocsCalme = 0;     // blocs depuis la derniere valeur (automation de l'hote : pas de fin de geste)
};

/** Ce que fait la bascule, pour le processeur (ecrire les lignes, ordonner aux pistes, garder l'historique). */
struct Bascule
{
    bool tombe = false;
    double position = 0.0;
};

class Preparer
{
public:
    /** Branche le reglage k (a l'ouverture). continu : il glisse pendant un fondu (sinon il change a la bascule). */
    std::atomic<float>* lier (int k, std::atomic<float>* brut, bool continu) noexcept
    {
        if (k < 0 || k >= maxLocaux || brut == nullptr)
            return nullptr;
        bruts[(size_t) k] = brut;
        continus[(size_t) k] = continu;
        joue[(size_t) k].store (brut->load());
        nbLocaux = std::max (nbLocaux, k + 1);
        return &joue[(size_t) k];
    }
    int nombre() const noexcept { return nbLocaux; }
    float valeurJouee (int k) const noexcept { return k >= 0 && k < nbLocaux ? joue[(size_t) k].load (std::memory_order_relaxed) : 0.0f; }
    float valeurVoulue (int k) const noexcept { return k >= 0 && k < nbLocaux && bruts[(size_t) k] ? bruts[(size_t) k]->load (std::memory_order_relaxed) : 0.0f; }
    bool differe (int k) const noexcept { return std::abs (valeurVoulue (k) - valeurJouee (k)) > 1.0e-4f; }

    Etat etat() const noexcept { return (Etat) etat_.load (std::memory_order_relaxed); }

    /** Quelque chose a basculer : un reglage different, un reglage d'un autre plugin, une grille ou une idee choisie. */
    bool aBasculer() const noexcept
    {
        for (int k = 0; k < nbLocaux; ++k)
            if (differe (k))
                return true;
        for (const auto& d : distants)
            if (d.instance.load (std::memory_order_relaxed) != 0)
                return true;
        return grillePreparee.load() >= 0 || ideePreparee.load() >= 0 || regenerer.load();
    }

    /** Debut de bloc. demande : le bouton Preparer (reglage de l'hote). tombeIci(debut, fin, t) : le processeur dit si le
        moment choisi tombe dans le bloc (selon Quand). Renvoie la bascule si elle tombe. */
    template <typename Tombe>
    Bascule debutBloc (bool demande, double debut, double fin, Tombe&& tombeIci) noexcept
    {
        Bascule b;
        auto e = etat();
        // L'interface (gestes, Avant) fige, regle, puis arme : meme si aucun bloc ne passe entre les trois
        if (capturesUI.exchange (0) > 0)
            figeUI = true;
        if ((demande || figeUI) && e != Etat::capture)
            e = Etat::capture;
        if (figeUI && armesUI.exchange (0) > 0)
            figeUI = false;
        if (! demande && ! figeUI && e == Etat::capture)
            e = aBasculer() ? Etat::arme : Etat::aucun;
        if (e == Etat::arme)
        {
            double t = debut;
            if (lancerTout.exchange (false) || tombeIci (debut, fin, t))
            {
                b.tombe = true;
                b.position = t;
                e = Etat::aucun;
                if (quand.load() == (int) Quand::fondu)
                {
                    for (int k = 0; k < nbLocaux; ++k)
                        departsFondu[(size_t) k] = joue[(size_t) k].load (std::memory_order_relaxed);
                    debutFondu = t;
                    fonduEnCours = true;
                }
            }
        }
        etat_.store ((int) e, std::memory_order_relaxed);
        if (e == Etat::aucun)
        {
            if (fonduEnCours && longueurFondu > 0.0)
            {
                const double x = std::clamp ((debut - debutFondu) / longueurFondu, 0.0, 1.0);
                for (int k = 0; k < nbLocaux; ++k)
                {
                    const float v = bruts[(size_t) k]->load (std::memory_order_relaxed);
                    joue[(size_t) k].store (continus[(size_t) k] ? departsFondu[(size_t) k] + (float) x * (v - departsFondu[(size_t) k]) : v,
                                            std::memory_order_relaxed);
                }
                if (x >= 1.0)
                    fonduEnCours = false;
            }
            else
                for (int k = 0; k < nbLocaux; ++k)
                    joue[(size_t) k].store (bruts[(size_t) k]->load (std::memory_order_relaxed), std::memory_order_relaxed);
        }
        return b;
    }

    /** Un geste d'un autre plugin pendant la preparation (fil audio). Faux si on ne prepare pas (le looper le prend). */
    bool geste (uint64_t instance, int numero, int source, float valeur, bool fin) noexcept
    {
        if (etat() != Etat::capture || instance == 0)
            return false;
        Distant* d = trouver (instance, numero);
        if (d == nullptr)
        {
            for (auto& x : distants)
                if (x.instance.load (std::memory_order_relaxed) == 0)
                {
                    d = &x;
                    break;
                }
            if (d == nullptr)
                return true; // plein : le geste est ignore (il ne joue pas pour autant : il sera remis a son depart)
            d->numero.store (numero, std::memory_order_relaxed);
            d->source.store (source, std::memory_order_relaxed);
            d->depart.store (valeur, std::memory_order_relaxed);
            d->instance.store (instance, std::memory_order_release);
        }
        d->cible.store (valeur, std::memory_order_relaxed);
        d->rendu = false;
        d->tenu = ! fin;
        d->blocsCalme = fin ? (1 << 20) : 0; // fin du geste : rendu tout de suite ; automation : apres un temps calme
        return true;
    }

    /** Fin de bloc : rend a leur depart les reglages distants lâches (fin de geste, ou 0.4 s sans nouvelle valeur).
        ecrire(ligne, instance, numero, valeur). */
    template <typename Ecrire>
    void rendreDistants (int blocsPourCalme, Ecrire&& ecrire) noexcept
    {
        for (int i = 0; i < maxDistants; ++i)
        {
            auto& d = distants[(size_t) i];
            const auto inst = d.instance.load (std::memory_order_relaxed);
            if (inst == 0 || d.rendu)
                continue;
            if (d.tenu || ++d.blocsCalme < blocsPourCalme)
                continue;
            ecrire (premiereLigne + i, inst, d.numero.load(), d.depart.load());
            d.rendu = true;
        }
    }

    /** A la bascule : impose la valeur voulue de chaque reglage distant, puis libere les cases. */
    template <typename Ecrire>
    void imposerDistants (Ecrire&& ecrire) noexcept
    {
        for (int i = 0; i < maxDistants; ++i)
        {
            auto& d = distants[(size_t) i];
            const auto inst = d.instance.load (std::memory_order_relaxed);
            if (inst == 0)
                continue;
            ecrire (premiereLigne + i, inst, d.numero.load(), d.cible.load());
            d.instance.store (0, std::memory_order_release);
            d.rendu = false;
            d.tenu = false;
        }
    }

    /** L'interface retire une pastille distante : le reglage reste a son depart (deja rendu, sinon rendu au prochain bloc). */
    void retirerDistant (int i) noexcept
    {
        if (i >= 0 && i < maxDistants)
            retraits[(size_t) i].store (true);
    }
    /** Fil audio : les retraits demandes par l'interface. */
    template <typename Ecrire>
    void appliquerRetraits (Ecrire&& ecrire) noexcept
    {
        for (int i = 0; i < maxDistants; ++i)
            if (retraits[(size_t) i].exchange (false))
            {
                auto& d = distants[(size_t) i];
                const auto inst = d.instance.load();
                if (inst != 0 && ! d.rendu)
                    ecrire (premiereLigne + i, inst, d.numero.load(), d.depart.load());
                d.instance.store (0);
                d.rendu = d.tenu = false;
            }
    }

    void reglerLongueurFondu (double noires) noexcept { longueurFondu = std::max (0.0, noires); }

    std::array<std::atomic<float>, maxLocaux> joue {};
    std::array<Distant, maxDistants> distants {};
    std::atomic<int> quand { (int) Quand::mesure };
    std::atomic<int> grillePreparee { -1 }, ideePreparee { -1 };
    std::atomic<bool> regenerer { false };   // Varier : chaque piste refait sa phrase a la bascule
    std::atomic<bool> lancerTout { false };  // « Lancer maintenant » : bascule au prochain bloc
    /** Fil de l'interface : figer (avant de regler des valeurs), puis armer (apres). */
    void figerUI() noexcept { capturesUI.fetch_add (1); }
    void armerUI() noexcept { armesUI.fetch_add (1); }

private:
    Distant* trouver (uint64_t instance, int numero) noexcept
    {
        for (auto& x : distants)
            if (x.instance.load (std::memory_order_relaxed) == instance && x.numero.load (std::memory_order_relaxed) == numero)
                return &x;
        return nullptr;
    }

    std::array<std::atomic<float>*, maxLocaux> bruts {};
    std::array<bool, maxLocaux> continus {};
    std::array<float, maxLocaux> departsFondu {};
    std::array<std::atomic<bool>, maxDistants> retraits {};
    int nbLocaux = 0;
    std::atomic<int> etat_ { 0 };
    std::atomic<int> capturesUI { 0 }, armesUI { 0 };
    bool figeUI = false;
    double debutFondu = 0.0, longueurFondu = 8.0;
    bool fonduEnCours = false;
};
} // namespace cosmo::prepa
