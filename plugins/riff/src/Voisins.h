// Droz Riff : « Joue avec ». Ce que la Drum Machine ou un autre synthe Droz frappe, retenu mesure par mesure ; qui est la ; et les
// liens miroirs recus. Les notes des autres arrivent par Boson : on suit la mesure d'avant, comme la Drum Machine.
#pragma once

#include <droz/boson.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>

namespace riff
{
/** Les choix de `iAvec`. */
enum class Avec { personne = 0, kick, snare, hats, percs, batterie, synthe };
/** Les choix de `iRelation`. */
enum class Jeu2 { suit = 0, evite, unisson, reponse };

class Voisins
{
public:
    static constexpr int nbParties = 7; // kick, snare, hats, percs, toute la batterie, puis le synthe de chaque sequence
    struct Present { uint64_t instance = 0; droz::boson::Source source = droz::boson::Source::inconnue; };

    static bool batterie (droz::boson::Source s) noexcept { return s == droz::boson::Source::drumMachine || s == droz::boson::Source::drumSequencer; }

    // --- fil audio ---
    void vider() noexcept
    {
        parties = {};
        mesurePrec = aucune;
    }
    void debutDeBloc() noexcept
    {
        for (auto& p : parties)
            p.frais = {};
    }
    void entendre (const droz::boson::Evenement& e, uint64_t moi, uint32_t ms) noexcept
    {
        using T = droz::boson::TypeEvenement;
        if (e.type == T::presence)
        {
            const auto qui = e.positionNoires > 0 && e.positionNoires < 2.9e14 ? (uint64_t) e.positionNoires : 0;
            if (qui == 0 || qui == moi || e.source == droz::boson::Source::cosmogony)
                return;
            size_t ici = presents.size(), vieux = 0;
            for (size_t i = 0; i < presents.size(); ++i)
            {
                const auto x = presents[i].qui.load (std::memory_order_relaxed);
                if ((x & masque48) == qui)
                {
                    ici = i;
                    break;
                }
                if (age (ms, presents[i].vu) > age (ms, presents[vieux].vu))
                    vieux = i;
            }
            if (ici == presents.size())
                ici = vieux;
            presents[ici].qui.store (qui | (uint64_t) e.source << 48, std::memory_order_relaxed);
            presents[ici].vu.store (ms, std::memory_order_relaxed);
            return;
        }
        if (e.type == T::lien)
        {
            droz::boson::LienMiroir l;
            if (droz::boson::lireLien (e, l) && l.dest == (uint32_t) (moi & 0xffffffu) && l.source != l.dest)
            {
                const auto k = ecrit.load (std::memory_order_relaxed);
                if (k - lu.load (std::memory_order_acquire) < recus.size()) // pleine : la personne n'a pas regle huit liens en un trentieme de seconde
                {
                    recus[k % recus.size()] = { l, e.source };
                    ecrit.store (k + 1, std::memory_order_release);
                }
            }
            return;
        }
        if (e.valeur == 0 || ! std::isfinite (e.positionNoires) || std::abs (e.positionNoires) > 1.0e9)
            return;
        if (e.type == T::frappe && batterie (e.source)) // le kick, la snare et les hats par leur piste, quelle que soit leur note
        {
            if (e.note == 36 || e.note == 38 || e.note == 42)
                noter (e.note == 36 ? 0 : e.note == 38 ? 1 : 2, e.positionNoires);
        }
        else if (e.type == T::note)
        {
            const auto qui = droz::boson::instanceNote (e);
            if (batterie (e.source))
            {
                noter (4, e.positionNoires);
                const int n = e.note;
                if (! ((n >= 35 && n <= 40) || n == 42 || n == 44 || n == 46))
                    noter (3, e.positionNoires);
            }
            for (size_t s = 0; s < 2; ++s)
                if (qui != 0 && qui == cible[s].load (std::memory_order_relaxed))
                    noter (5 + (int) s, e.positionNoires);
        }
    }
    /** Au premier pas d'une mesure : ce qui a ete frappe pendant celle d'avant devient le masque. */
    void mesure (long long b) noexcept
    {
        for (auto& p : parties)
        {
            if (mesurePrec == aucune) // un depart : on garde le dernier masque entendu
                continue;
            const auto i = (size_t) (mesurePrec & 1);
            p.masque = p.mes[i] == mesurePrec ? p.m[i] : (uint16_t) 0;
        }
        for (auto& p : parties) // une boucle revient sur une mesure deja entendue : on repart de ce qui vient d'arriver
            if (const auto i = (size_t) (b & 1); p.mes[i] == b)
                p.m[i] = p.frais[i];
        mesurePrec = b;
    }
    void arret() noexcept { mesurePrec = aucune; }
    uint16_t masque (int seq, Avec a) const noexcept
    {
        return a == Avec::personne ? (uint16_t) 0 : parties[a == Avec::synthe ? (size_t) (5 + seq) : (size_t) a - 1].masque;
    }

    // --- fil de l'interface ---
    std::array<std::atomic<uint32_t>, 2> cible {}; // le synthe de chaque sequence, 24 bits bas ; 0 : absent
    struct Recu { droz::boson::LienMiroir lien; droz::boson::Source source = droz::boson::Source::inconnue; };
    bool prendre (Recu& r) noexcept
    {
        const auto k = lu.load (std::memory_order_relaxed);
        if (k == ecrit.load (std::memory_order_acquire))
            return false;
        r = recus[k % recus.size()];
        lu.store (k + 1, std::memory_order_release);
        return true;
    }
    /** Ceux qui ont donne signe de vie depuis moins de 5 s. Rend leur nombre. */
    int lire (std::array<Present, 32>& s, uint32_t ms) const noexcept
    {
        int n = 0;
        for (const auto& c : presents)
            if (const auto x = c.qui.load (std::memory_order_relaxed); x != 0 && age (ms, c.vu) < 5000)
                s[(size_t) n++] = { x & masque48, (droz::boson::Source) (x >> 48) };
        return n;
    }

private:
    /** L'audio a pu noter l'heure juste apres que l'interface a lu la sienne : un age negatif, pas 49 jours. */
    static int32_t age (uint32_t ms, const std::atomic<uint32_t>& vu) noexcept { return (int32_t) (ms - vu.load (std::memory_order_relaxed)); }
    void noter (int partie, double noires) noexcept
    {
        const auto k = (long long) std::floor (noires * 4 + 0.4); // un swing en retard reste sur son pas
        const auto b = k >= 0 ? k / 16 : -((15 - k) / 16);
        auto& p = parties[(size_t) partie];
        const auto i = (size_t) (b & 1);
        if (p.mes[i] != b)
        {
            p.mes[i] = b;
            p.m[i] = 0;
        }
        const auto bit = (uint16_t) (1u << (k & 15));
        p.m[i] = (uint16_t) (p.m[i] | bit);
        p.frais[i] = (uint16_t) (p.frais[i] | bit);
    }
    static constexpr long long aucune = std::numeric_limits<long long>::min() / 4;
    static constexpr uint64_t masque48 = 0xffffffffffffull;
    struct Partie
    {
        std::array<long long, 2> mes { aucune, aucune };
        std::array<uint16_t, 2> m {};
        std::array<uint16_t, 2> frais {}; // arrive pendant ce bloc
        uint16_t masque = 0;
    };
    std::array<Partie, nbParties> parties;
    long long mesurePrec = aucune;
    struct Case { std::atomic<uint64_t> qui { 0 }; std::atomic<uint32_t> vu { 0 }; };
    std::array<Case, 32> presents;
    std::array<Recu, 8> recus;
    std::atomic<uint32_t> ecrit { 0 }, lu { 0 };
};
} // namespace riff
