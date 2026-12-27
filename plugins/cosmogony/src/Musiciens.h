#pragma once

// Ce que Cosmogony tire des Oreilles (un plugin Droz Oreille par musicien) : propositions a valider
// (tonalite, densite, energie) et mix subtil (energie +/- 10 %). Logique pure, sans JUCE, testee a part.

#include <droz/ecoute.h>
#include <droz/jeu.h>

#include <array>
#include <cmath>
#include <cstdint>

namespace cosmo
{
namespace ec = droz::boson::ecoute;

class Musiciens
{
public:
    enum Type { tonalite = 0, densite, energie, nbTypes };
    static constexpr int aucune = -1;

    /** Ce que joue Cosmogony en ce moment. */
    struct Courant { int tonique = 9; bool mineur = true; float densite = 0.5f, energie = 0.5f; };

    /** Une analyse : a appeler a intervalle regulier (dt en secondes, ~0.2 s). */
    void analyser (const std::array<ec::VueMusicien, ec::maxMusiciens>& vues, int n, const Courant& c, double dt) noexcept
    {
        nbActifs = 0;
        float sommeE = 0.0f, sommeA = 0.0f, poidsA = 0.0f;
        std::array<float, 12> chroma {};
        float poidsChroma = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const auto& m = vues[(size_t) i].m;
            if (m.silence)
                continue;
            ++nbActifs;
            sommeE += m.energie;
            // les percussifs ne disent rien de la tonalite, mais tout de la densite
            const auto jeu = m.jeu == ec::Jeu::autoDetecte ? m.jeuDeduit : m.jeu;
            sommeA += m.attaquesParTemps;
            poidsA += 1.0f;
            if (jeu != ec::Jeu::percussif)
            {
                const float w = m.certitudeChroma * (0.3f + m.energie);
                for (int k = 0; k < 12; ++k)
                    chroma[(size_t) k] += w * m.chroma[(size_t) k];
                poidsChroma += m.certitudeChroma;
            }
        }

        // Moyennes lissees (~4 s) : une phrase ne doit pas faire changer d'avis
        const float a = (float) (1.0 - std::exp (-dt / 4.0));
        if (nbActifs > 0)
        {
            energieMoy += a * (sommeE / (float) nbActifs - energieMoy);
            if (poidsA > 0.0f)
                densiteMoy += a * (densiteDe (sommeA / poidsA) - densiteMoy);
        }
        else
        {
            energieMoy += a * (0.5f - energieMoy);
        }

        // Mix subtil : l'energie des musiciens pousse celle du live de +/- 10 % au plus
        decalage = nbActifs > 0 ? clamp ((energieMoy - 0.5f) * 0.2f, -0.1f, 0.1f) : 0.0f;

        for (auto& t : attente)
            t = t > 0.0 ? t - dt : 0.0;

        // Tonalite
        int voulue = aucune;
        if (poidsChroma > 0.4f)
        {
            const auto t = ec::tonaliteDe (chroma);
            if (t.avance > 0.04f && t.score > 0.5f)
                voulue = t.tonique + (t.mineur ? 12 : 0);
        }
        const int actuelle = c.tonique + (c.mineur ? 12 : 0);
        suivre (tonalite, nbActifs > 0 && voulue != aucune && voulue != actuelle, voulue, dt);

        // Densite et energie : un ecart franc et qui dure
        const auto proche = [] (float x) { return (int) std::lround (clamp (x, 0.0f, 1.0f) * 20.0f) * 5; }; // pas de 5 %
        suivre (densite, nbActifs > 0 && std::abs (densiteMoy - c.densite) > 0.2f, proche (densiteMoy), dt);
        suivre (energie, nbActifs > 0 && std::abs (energieMoy - c.energie) > 0.2f, proche (energieMoy), dt);
    }

    /** La proposition en cours pour ce type (aucune = -1). Tonalite : tonique + 12 si mineur ; densite, energie : 0-100. */
    int proposition (int type) const noexcept { return props[(size_t) type]; }
    /** Ignorer : plus de proposition de ce type pendant une minute. */
    void ignorer (int type) noexcept
    {
        props[(size_t) type] = aucune;
        duree[(size_t) type] = 0.0;
        derniere[(size_t) type] = aucune;
        attente[(size_t) type] = 60.0;
    }
    /** Validee : la proposition part, on la laisse se poser avant d'en refaire une. */
    void validee (int type) noexcept
    {
        props[(size_t) type] = aucune;
        duree[(size_t) type] = 0.0;
        derniere[(size_t) type] = aucune;
        attente[(size_t) type] = 20.0;
    }

    float decalageEnergie() const noexcept { return decalage; }
    int actifs() const noexcept { return nbActifs; }
    float energieMoyenne() const noexcept { return energieMoy; }
    float densiteMoyenne() const noexcept { return densiteMoy; }

    /** Attaques par temps -> densite 0-1 : 4 par temps (doubles croches) = tout dense. */
    static float densiteDe (float attaquesParTemps) noexcept { return clamp (attaquesParTemps / 4.0f, 0.0f, 1.0f); }
    /** Une gamme est-elle mineure (tierce mineure, pas de tierce majeure) ? */
    static bool gammeMineure (int rang) noexcept
    {
        const auto m = droz::boson::gamme (rang).masque;
        return (m & (1u << 3)) != 0 && (m & (1u << 4)) == 0;
    }
    static constexpr float secondesAvantProposition = 8.0f;

private:
    static float clamp (float x, float lo, float hi) noexcept { return x < lo ? lo : (x > hi ? hi : x); }

    void suivre (int type, bool ecart, int valeur, double dt) noexcept
    {
        auto& d = duree[(size_t) type];
        auto& p = props[(size_t) type];
        if (! ecart)
        {
            d = 0.0;
            p = aucune;
            derniere[(size_t) type] = aucune;
            return;
        }
        if (attente[(size_t) type] > 0.0)
            return;
        // il faut que ce soit la meme idee qui dure : la meme tonalite, ou un ecart dans le meme sens
        const int ref = derniere[(size_t) type];
        if (ref == aucune || (type == tonalite && valeur != ref))
        {
            d = 0.0;
            derniere[(size_t) type] = valeur;
        }
        d += dt;
        if (d >= secondesAvantProposition)
            p = valeur; // la valeur la plus recente
    }

    std::array<int, nbTypes> props { aucune, aucune, aucune }, derniere { aucune, aucune, aucune };
    std::array<double, nbTypes> duree {}, attente {};
    float energieMoy = 0.5f, densiteMoy = 0.5f, decalage = 0.0f;
    int nbActifs = 0;
};
} // namespace cosmo
