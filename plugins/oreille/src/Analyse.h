// Analyse d'Oreille, en C++ pur (testable sans JUCE) : ce qu'on entend d'un musicien.
// Tout est prepare dans preparer() ; traiter() n'alloue rien, ne verrouille rien (fil audio).
//   energie : RMS lisse 300 ms ; attaques : energie par trames de ~5 ms contre sa moyenne lente ;
//   placement : ecart des attaques a la double-croche de l'hote ; note : YIN sur le signal ramene vers 24 kHz ;
//   chroma : FFT 4096 (signal ramene) toutes les 2048, cumul glissant ~8 s ; brillance : centre spectral.
#pragma once

#include <droz/ecoute.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace oreille
{
namespace ec = droz::boson::ecoute;

/** FFT radix 2 en place (tables preparees une fois). */
class Fft
{
public:
    void preparer (int ordre)
    {
        n = 1 << ordre;
        tw.resize ((size_t) n / 2);
        for (int k = 0; k < n / 2; ++k)
            tw[(size_t) k] = std::polar (1.0f, -2.0f * 3.14159265358979f * (float) k / (float) n);
        rev.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < ordre; ++b)
                if (i & (1 << b))
                    r |= 1 << (ordre - 1 - b);
            rev[(size_t) i] = r;
        }
    }
    int taille() const noexcept { return n; }
    void calculer (std::complex<float>* x) const noexcept
    {
        for (int i = 0; i < n; ++i)
            if (i < rev[(size_t) i])
                std::swap (x[i], x[rev[(size_t) i]]);
        for (int len = 2; len <= n; len <<= 1)
        {
            const int pas = n / len;
            for (int i = 0; i < n; i += len)
                for (int j = 0; j < len / 2; ++j)
                {
                    const auto u = x[i + j], v = x[i + j + len / 2] * tw[(size_t) (j * pas)];
                    x[i + j] = u + v;
                    x[i + j + len / 2] = u - v;
                }
        }
    }

private:
    int n = 0;
    std::vector<std::complex<float>> tw;
    std::vector<int> rev;
};

struct Hote
{
    bool joue = false;
    double ppqDebut = 0.0; // position (noires) du premier echantillon du bloc
    double bpm = 120.0;
};

class Analyseur
{
public:
    static constexpr int tailleYin = 1024;      // fenetre (echantillons ramenes)
    static constexpr int pasYin = 512;
    static constexpr int ordreFft = 12;         // 4096
    static constexpr int pasFft = 2048;
    static constexpr int trame = 128;           // trame d'attaque (echantillons ramenes)

    void preparer (double frequence)
    {
        sr = frequence > 0.0 ? frequence : 48000.0;
        decim = std::max (1, (int) std::lround (sr / 24000.0));
        srD = sr / decim;
        fft.preparer (ordreFft);
        const int nf = fft.taille();
        anneau.assign ((size_t) nf, 0.0f);
        tamponFft.assign ((size_t) nf, {});
        fenetre.resize ((size_t) nf);
        for (int i = 0; i < nf; ++i)
            fenetre[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * 3.14159265f * (float) i / (float) (nf - 1));
        diff.assign ((size_t) tailleYin / 2 + 2, 0.0f);
        // classe de hauteur de chaque bin (55 Hz a 2 kHz), -1 sinon
        classeBin.assign ((size_t) nf / 2, -1);
        for (int k = 1; k < nf / 2; ++k)
        {
            const double f = k * srD / nf;
            if (f >= 55.0 && f <= 2000.0)
                classeBin[(size_t) k] = (int) (((std::lround (12.0 * std::log2 (f / 440.0)) + 69) % 12 + 12) % 12);
        }
        reinitialiser();
    }

    void reinitialiser() noexcept
    {
        std::fill (anneau.begin(), anneau.end(), 0.0f);
        ecrit = 0;
        accDecim = 0.0f;
        nDecim = 0;
        depuisYin = depuisFft = 0;
        energieTrame = 0.0f;
        nTrame = 0;
        lent = 1.0e-6f;
        rms2 = 0.0f;
        depuisAttaque = 1 << 30;
        densite = 0.0f;
        m = ec::Mesures {};
        chromaCumul.fill (0.0f);
        poidsCumul = 0.0f;
        confianceLissee = 0.0f;
    }

    /** Seuil de silence en dB (reglage). */
    void reglerSeuil (float db) noexcept { seuilDb = db; }
    void reglerJeu (ec::Jeu j) noexcept { m.jeu = j; }

    /** Un bloc mono (moyenne des canaux faite par l'appelant ou ici avec deux pointeurs). */
    void traiter (const float* const* canaux, int nbCanaux, int n, const Hote& hote) noexcept
    {
        if (nbCanaux <= 0 || n <= 0)
            return;
        const float aRms = (float) std::exp (-1.0 / (0.3 * sr));
        const float invC = 1.0f / (float) nbCanaux;
        if (! hote.joue || (aJoue && std::abs (hote.ppqDebut - ppqAttendu) > 0.05))
            m.placement *= 0.0f; // saut de position ou arret : le placement repart de zero
        aJoue = hote.joue;
        for (int i = 0; i < n; ++i)
        {
            float x = 0.0f;
            for (int c = 0; c < nbCanaux; ++c)
                x += canaux[c][i];
            x *= invC;
            if (! std::isfinite (x))
                x = 0.0f;
            rms2 = aRms * rms2 + (1.0f - aRms) * x * x;
            accDecim += x;
            if (++nDecim < decim)
                continue;
            const float y = accDecim / (float) decim;
            accDecim = 0.0f;
            nDecim = 0;
            echantillonRamene (y, hote, i);
        }
        if (hote.joue)
            ppqAttendu = hote.ppqDebut + n / sr * hote.bpm / 60.0;
        // densite : attaques par noire, decroissance sur ~4 s
        densite *= (float) std::exp (-(double) n / (4.0 * sr));
        m.niveauDb = rms2 > 1.0e-12f ? 10.0f * std::log10 (rms2) : -120.0f;
        m.silence = m.niveauDb < seuilDb ? 1 : 0;
        m.energie = std::clamp ((m.niveauDb + 60.0f) / 60.0f, 0.0f, 1.0f);
        const double bpm = hote.bpm > 1.0 ? hote.bpm : 120.0;
        m.attaquesParTemps = densite / 4.0f * (float) (60.0 / bpm); // attaques sur ~4 s -> par noire
        m.placementMs = (float) (m.placement * 0.25 * 60000.0 / bpm);
        if (m.silence)
            m.note = ec::pasDeNote;
    }

    const ec::Mesures& mesures() const noexcept { return m; }

private:
    void echantillonRamene (float y, const Hote& hote, int indexBloc) noexcept
    {
        const int nf = (int) anneau.size();
        anneau[(size_t) ecrit] = y;
        ecrit = (ecrit + 1) % nf;
        // attaques
        energieTrame += y * y;
        if (++nTrame >= trame)
        {
            const float e = energieTrame / (float) trame;
            energieTrame = 0.0f;
            nTrame = 0;
            const float db = e > 1.0e-12f ? 10.0f * std::log10 (e) : -120.0f;
            const int minTrames = (int) (0.06 * srD / trame);
            ++depuisAttaque;
            if (db > seuilDb && e > lent * 4.0f && depuisAttaque >= minTrames)
            {
                depuisAttaque = 0;
                ++m.attaques;
                densite += 1.0f;
                if (hote.joue)
                {
                    const double pos = hote.ppqDebut + indexBloc / sr * hote.bpm / 60.0;
                    m.positionAttaque = pos;
                    const double d = pos / 0.25;
                    const float ecart = (float) (d - std::round (d)); // -0.5 .. 0.5 double-croche
                    m.placement = 0.8f * m.placement + 0.2f * ecart;
                }
                else
                    m.positionAttaque = -1.0;
            }
            const float aLent = (float) std::exp (-(double) trame / (0.15 * srD));
            lent = aLent * lent + (1.0f - aLent) * e + 1.0e-9f;
        }
        if (++depuisYin >= pasYin)
        {
            depuisYin = 0;
            yin();
        }
        if (++depuisFft >= pasFft)
        {
            depuisFft = 0;
            spectre();
        }
    }

    float lire (int retard) const noexcept // retard 1 = dernier echantillon
    {
        const int nf = (int) anneau.size();
        return anneau[(size_t) ((ecrit - retard + nf * 2) % nf)];
    }

    void yin() noexcept
    {
        // un echantillon sur deux (vers 12 kHz) : 4 fois moins de calcul, notes jusqu'a 1,5 kHz
        constexpr int pas = 2;
        const double srY = srD / pas;
        const int W = tailleYin / (2 * pas);
        const int tauMin = std::max (2, (int) (srY / 1500.0)), tauMax = std::min (W, (int) (srY / 50.0));
        const int debut = tailleYin; // les tailleYin derniers echantillons
        diff[0] = 1.0f;
        float cumul = 0.0f;
        int choisi = -1;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            float s = 0.0f;
            for (int j = 0; j < W; ++j)
            {
                const float d = lire (debut - pas * j) - lire (debut - pas * (j + tau));
                s += d * d;
            }
            cumul += s;
            diff[(size_t) tau] = cumul > 0.0f ? s * (float) tau / cumul : 1.0f;
        }
        for (int tau = tauMin; tau < tauMax; ++tau)
            if (diff[(size_t) tau] < 0.15f)
            {
                while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau])
                    ++tau;
                choisi = tau;
                break;
            }
        if (choisi < 0 || m.silence)
        {
            confianceLissee *= 0.7f;
            m.confianceNote = confianceLissee;
            m.note = ec::pasDeNote;
            return;
        }
        // interpolation parabolique
        float t = (float) choisi;
        if (choisi > 1 && choisi + 1 <= tauMax)
        {
            const float a = diff[(size_t) choisi - 1], b = diff[(size_t) choisi], c = diff[(size_t) choisi + 1];
            const float den = a - 2.0f * b + c;
            if (std::abs (den) > 1.0e-9f)
                t += 0.5f * (a - c) / den;
        }
        const double f = srY / t;
        const double midi = 69.0 + 12.0 * std::log2 (f / 440.0);
        const int note = (int) std::lround (midi);
        const float conf = std::clamp (1.0f - diff[(size_t) choisi], 0.0f, 1.0f);
        confianceLissee = 0.6f * confianceLissee + 0.4f * conf;
        m.confianceNote = confianceLissee;
        m.justesse = (float) ((midi - note) * 100.0);
        m.note = (note >= 0 && note <= 127 && confianceLissee > 0.7f) ? (uint8_t) note : ec::pasDeNote;
    }

    void spectre() noexcept
    {
        const int nf = fft.taille();
        for (int i = 0; i < nf; ++i)
            tamponFft[(size_t) i] = { lire (nf - i) * fenetre[(size_t) i], 0.0f };
        fft.calculer (tamponFft.data());
        std::array<float, 12> trameChroma {};
        double sf = 0.0, sm = 0.0;
        for (int k = 1; k < nf / 2; ++k)
        {
            const float mag = std::abs (tamponFft[(size_t) k]);
            sf += mag * (k * srD / nf);
            sm += mag;
            if (const int c = classeBin[(size_t) k]; c >= 0)
                trameChroma[(size_t) c] += mag * mag;
        }
        m.brillance = sm > 1.0e-9 ? (float) (sf / sm) : 0.0f;
        const float decroit = (float) std::exp (-(double) pasFft / (8.0 * srD));
        const float poids = m.silence ? 0.0f : m.energie;
        float total = 0.0f;
        for (float v : trameChroma)
            total += v;
        for (int c = 0; c < 12; ++c)
            chromaCumul[(size_t) c] = chromaCumul[(size_t) c] * decroit + (total > 1.0e-12f ? trameChroma[(size_t) c] / total * poids : 0.0f);
        poidsCumul = poidsCumul * decroit + poids;
        const float mx = *std::max_element (chromaCumul.begin(), chromaCumul.end());
        for (int c = 0; c < 12; ++c)
            m.chroma[(size_t) c] = mx > 1.0e-9f ? chromaCumul[(size_t) c] / mx : 0.0f;
        // 1 quand le cumul a recu ~3 s de jeu franc
        m.certitudeChroma = std::clamp (poidsCumul / 20.0f, 0.0f, 1.0f);
        // type de jeu deduit
        int fortes = 0;
        for (float v : m.chroma)
            fortes += v > 0.5f ? 1 : 0;
        if (m.silence)
            ;
        else if (confianceLissee > 0.75f)
            m.jeuDeduit = ec::Jeu::melodique;
        else if (fortes >= 3)
            m.jeuDeduit = ec::Jeu::harmonique;
        else if (densite > 2.0f)
            m.jeuDeduit = ec::Jeu::percussif;
    }

    double sr = 48000.0, srD = 24000.0;
    int decim = 2;
    Fft fft;
    std::vector<float> anneau, fenetre, diff;
    std::vector<std::complex<float>> tamponFft;
    std::vector<int> classeBin;
    int ecrit = 0, nDecim = 0, depuisYin = 0, depuisFft = 0, nTrame = 0, depuisAttaque = 1 << 30;
    float accDecim = 0.0f, energieTrame = 0.0f, lent = 1.0e-6f, rms2 = 0.0f, densite = 0.0f, seuilDb = -50.0f;
    float poidsCumul = 0.0f, confianceLissee = 0.0f;
    std::array<float, 12> chromaCumul {};
    bool aJoue = false;
    double ppqAttendu = 0.0;
    ec::Mesures m;
};
} // namespace oreille
