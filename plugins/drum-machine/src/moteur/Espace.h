// Delai et reverb des envois. Memoire reservee dans prepare, rien d'alloue ensuite. Au repos : exactement zero.
#pragma once

#include "Voix.h"

#include <vector>

namespace ddm
{
/** Reverb a huit lignes (matrice de Hadamard) : d'une petite piece sombre a un grand espace. */
class Reverb
{
public:
    void prepare (double frequence)
    {
        sr = (float) frequence;
        masque = 1;
        while (masque < (int) (sr * 0.13f) + 8)
            masque <<= 1;
        tampon.assign ((size_t) masque * nb, 0.0f);
        for (int i = 0; i < nbDiffus; ++i)
        {
            tailleDiffus[i] = std::max (4, (int) (msDiffus[i] * 0.001f * sr));
            diffus[i].assign ((size_t) tailleDiffus[i], 0.0f);
        }
        --masque;
        reset();
    }

    void reset() noexcept
    {
        std::fill (tampon.begin(), tampon.end(), 0.0f);
        for (int i = 0; i < nbDiffus; ++i)
        {
            std::fill (diffus[i].begin(), diffus[i].end(), 0.0f);
            posDiffus[i] = 0;
        }
        amorti.fill (0.0f);
        coupe[0] = coupe[1] = 0.0f;
        pos = 0;
        eveil = 0;
        echelle = 0.0f;
    }

    /** Toutes les 16 echantillons. taille et ton de 0 a 1. */
    void regler (float taille, float ton) noexcept
    {
        const float vise = expo (0.22f, 1.0f, taille);
        echelle = echelle <= 0.0f ? vise : echelle + (vise - echelle) * std::min (1.0f, 16.0f / (0.35f * sr));
        const float rt = expo (0.25f, 7.0f, taille);
        for (int i = 0; i < nb; ++i)
        {
            retard[i] = msLignes[i] * 0.001f * sr * echelle;
            retour[i] = std::pow (10.0f, -3.0f * retard[i] / (rt * sr));
        }
        a = 1.0f - std::exp (-deuxPi * expo (1100.0f, 13000.0f, ton) / sr);
        h = 1.0f - std::exp (-deuxPi * 170.0f / sr);
    }

    bool dort() const noexcept { return eveil <= 0; }

    void traite (float eg, float ed, float& sg, float& sd) noexcept
    {
        if (std::abs (eg) + std::abs (ed) > 1.0e-6f)
            eveil = (int) (sr * 0.3f);
        else if (eveil <= 0)
            return;

        coupe[0] += h * (eg - coupe[0]); // le grave reste sec
        coupe[1] += h * (ed - coupe[1]);
        const float g = passe (1, passe (0, eg - coupe[0]));
        const float d = passe (3, passe (2, ed - coupe[1]));

        float x[nb];
        for (int i = 0; i < nb; ++i)
        {
            const int r = (int) retard[i];
            const float f = retard[i] - (float) r;
            const float* t = tampon.data() + (size_t) i * (size_t) (masque + 1);
            const float v = t[(pos - r) & masque] * (1.0f - f) + t[(pos - r - 1) & masque] * f;
            amorti[(size_t) i] += a * (v - amorti[(size_t) i]);
            x[i] = amorti[(size_t) i] * retour[i];
        }
        const float og = x[0] + x[2] - x[4] - x[6], od = x[1] + x[3] - x[5] - x[7];
        for (int pas = 1; pas < nb; pas <<= 1)
            for (int i = 0; i < nb; i += pas * 2)
                for (int k = i; k < i + pas; ++k)
                {
                    const float u = x[k], v = x[k + pas];
                    x[k] = u + v;
                    x[k + pas] = u - v;
                }
        for (int i = 0; i < nb; ++i)
            tampon[(size_t) i * (size_t) (masque + 1) + (size_t) pos] = x[i] * 0.35355339f + ((i & 1) != 0 ? d : g) * 0.5f;
        pos = (pos + 1) & masque;
        sg += og * 0.55f;
        sd += od * 0.55f;
        if (std::abs (og) + std::abs (od) > 2.0e-5f)
            eveil = (int) (sr * 0.3f);
        else if (--eveil <= 0)
            reset();
    }

private:
    float passe (int i, float x) noexcept
    {
        auto& t = diffus[i];
        auto& p = posDiffus[i];
        const float v = t[(size_t) p];
        const float y = v - 0.62f * x;
        t[(size_t) p] = x + 0.62f * y;
        if (++p >= tailleDiffus[i])
            p = 0;
        return y;
    }

    static constexpr int nb = 8, nbDiffus = 4;
    static constexpr float msLignes[nb] = { 31.7f, 37.1f, 43.3f, 53.9f, 61.7f, 73.1f, 86.3f, 101.9f };
    static constexpr float msDiffus[nbDiffus] = { 4.7f, 9.1f, 5.3f, 8.3f };
    float sr = 48000.0f, a = 0.5f, h = 0.02f, echelle = 0.0f;
    std::vector<float> tampon, diffus[nbDiffus];
    int tailleDiffus[nbDiffus] {}, posDiffus[nbDiffus] {};
    std::array<float, nb> amorti {};
    float retard[nb] {}, retour[nb] {}, coupe[2] {};
    int masque = 0, pos = 0, eveil = 0;
};

/** Delai stereo croise, sombre : chaque repetition perd du grave et de l'aigu. */
class Delai
{
public:
    void prepare (double frequence)
    {
        sr = (float) frequence;
        masque = 1;
        while (masque < (int) (sr * secondesMax) + 8)
            masque <<= 1;
        for (auto& t : tampon)
            t.assign ((size_t) masque, 0.0f);
        --masque;
        reset();
    }

    void reset() noexcept
    {
        for (auto& t : tampon)
            std::fill (t.begin(), t.end(), 0.0f);
        for (int c = 0; c < 2; ++c)
            bas[c] = haut[c] = 0.0f;
        pos = 0;
        eveil = 0;
        ecrits = 0;
        retard = 0.0;
    }

    void regler (double secondes, float retour) noexcept
    {
        vise = std::clamp (secondes, 0.01, (double) secondesMax) * sr;
        if (retard <= 0.0)
            retard = vise;
        gain = std::clamp (retour, 0.0f, 0.92f);
        a = 1.0f - std::exp (-deuxPi * 3800.0f / sr);
        h = 1.0f - std::exp (-deuxPi * 220.0f / sr);
        glisse = 1.0 - std::exp (-1.0 / (0.12 * sr));
    }

    void traite (float eg, float ed, float& sg, float& sd) noexcept
    {
        if (std::abs (eg) + std::abs (ed) > 1.0e-6f)
            eveil = (int) (vise * 1.2) + 64;
        else if (eveil <= 0)
            return;
        retard += (vise - retard) * glisse;
        const int r = (int) retard;
        const float f = (float) (retard - r);
        float o[2];
        for (int c = 0; c < 2; ++c)
        {
            const auto& t = tampon[c];
            const float v = r + 1 > ecrits ? 0.0f : t[(size_t) ((pos - r) & masque)] * (1.0f - f) + t[(size_t) ((pos - r - 1) & masque)] * f;
            bas[c] += a * (v - bas[c]);
            haut[c] += h * (bas[c] - haut[c]);
            o[c] = bas[c] - haut[c];
        }
        tampon[0][(size_t) pos] = eg + o[1] * gain;
        tampon[1][(size_t) pos] = ed + o[0] * gain;
        pos = (pos + 1) & masque;
        ecrits = std::min (ecrits + 1, masque);
        sg += o[0];
        sd += o[1];
        if (std::abs (o[0]) + std::abs (o[1]) > 2.0e-5f)
            eveil = (int) (vise * 1.2) + 64;
        else if (--eveil <= 0)
        {
            ecrits = 0;
            retard = 0.0;
            for (int c = 0; c < 2; ++c)
                bas[c] = haut[c] = 0.0f;
        }
    }

private:
    static constexpr float secondesMax = 4.0f;
    float sr = 48000.0f, gain = 0.3f, a = 0.5f, h = 0.02f;
    double retard = 0.0, vise = 1000.0, glisse = 0.0;
    std::vector<float> tampon[2];
    float bas[2] {}, haut[2] {};
    int masque = 0, pos = 0, eveil = 0;
    int ecrits = 0; // depuis le reveil : plus vieux, le tampon ne compte pas (l'effacer couterait trop sur le fil audio)
};
} // namespace ddm
