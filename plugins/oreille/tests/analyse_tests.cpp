// Tests de l'analyse d'Oreille : aucun framework, renvoie 0 si tout passe.
#include "Analyse.h"

#include <cstdio>
#include <vector>

namespace
{
int echecs = 0;
void verifier (bool ok, const char* quoi, double valeur = 0.0)
{
    std::printf ("  %s  %s (%.3f)\n", ok ? "OK    " : "ECHEC ", quoi, valeur);
    if (! ok)
        ++echecs;
}

constexpr double sr = 48000.0;
constexpr double pi = 3.14159265358979;

/** Joue un signal (fonction de l'indice d'echantillon) pendant secondes, par blocs de 512, hote a 120 BPM. */
template <typename F>
void jouer (oreille::Analyseur& a, double secondes, F signal, bool joue = true)
{
    std::vector<float> g (512), d (512);
    const int total = (int) (secondes * sr);
    for (int debut = 0; debut < total; debut += 512)
    {
        for (int i = 0; i < 512; ++i)
            g[(size_t) i] = d[(size_t) i] = (float) signal (debut + i);
        const float* canaux[2] = { g.data(), d.data() };
        oreille::Hote h;
        h.joue = joue;
        h.bpm = 120.0;
        h.ppqDebut = debut / sr * 2.0;
        a.traiter (canaux, 2, 512, h);
    }
}
} // namespace

int main()
{
    namespace ec = droz::boson::ecoute;
    { // silence
        oreille::Analyseur a;
        a.preparer (sr);
        jouer (a, 1.0, [] (int) { return 0.0; });
        verifier (a.mesures().silence == 1 && a.mesures().energie == 0.0f && a.mesures().note == ec::pasDeNote, "silence : rien");
    }
    { // la2 (220 Hz) avec deux harmoniques
        oreille::Analyseur a;
        a.preparer (sr);
        jouer (a, 1.0, [] (int i) { const double t = i / sr; return 0.3 * std::sin (2 * pi * 220 * t) + 0.1 * std::sin (2 * pi * 440 * t) + 0.05 * std::sin (2 * pi * 660 * t); });
        const auto& m = a.mesures();
        verifier (m.note == 57, "sinus 220 Hz : la2 (57)", m.note);
        verifier (std::abs (m.justesse) < 10.0f, "justesse a moins de 10 cents", m.justesse);
        verifier (m.energie > 0.5f && m.silence == 0, "energie", m.energie);
        verifier (m.jeuDeduit == ec::Jeu::melodique, "jeu deduit : melodique");
    }
    { // 96 kHz : meme note
        oreille::Analyseur a;
        a.preparer (96000.0);
        std::vector<float> g (512);
        for (int debut = 0; debut < 96000; debut += 512)
        {
            for (int i = 0; i < 512; ++i)
                g[(size_t) i] = (float) (0.3 * std::sin (2 * pi * 330 * (debut + i) / 96000.0));
            const float* c[1] = { g.data() };
            a.traiter (c, 1, 512, {});
        }
        verifier (a.mesures().note == 64, "96 kHz, mono : mi3 (64)", a.mesures().note);
    }
    { // accord do-mi-sol tenu : chroma do, mi, sol en tete ; tonalite do majeur
        oreille::Analyseur a;
        a.preparer (sr);
        jouer (a, 4.0, [] (int i) { const double t = i / sr; double s = 0;
            for (double f : { 261.63, 329.63, 392.0, 130.81 }) s += 0.15 * std::sin (2 * pi * f * t); return s; });
        const auto& m = a.mesures();
        verifier (m.chroma[0] > 0.6f && m.chroma[4] > 0.6f && m.chroma[7] > 0.6f && m.chroma[2] < 0.3f && m.chroma[9] < 0.4f,
                  "accord do-mi-sol : chroma do, mi, sol", m.chroma[2]);
        const auto t = ec::tonaliteDe (m.chroma);
        verifier (t.tonique == 0 && ! t.mineur, "tonalite : do majeur", t.tonique);
        verifier (m.certitudeChroma > 0.3f, "certitude du chroma", m.certitudeChroma);
    }
    // clics a la noire (120 BPM = 24000 echantillons), a l'heure puis en retard de 30 ms
    for (int retard : { 0, 1440 })
    {
        oreille::Analyseur a;
        a.preparer (sr);
        jouer (a, 6.0, [retard] (int i) {
            const int k = (i - retard) % 24000;
            return (i >= retard && k < 400) ? 0.6 * std::exp (-k / 80.0) * std::sin (k * 0.9) : 0.0; });
        const auto& m = a.mesures();
        verifier (m.attaques >= 11 && m.attaques <= 13, retard == 0 ? "clics a la noire : 12 attaques" : "clics en retard : 12 attaques", m.attaques);
        verifier (std::abs (m.attaquesParTemps - 1.0f) < 0.35f, "densite : environ 1 attaque par temps", m.attaquesParTemps);
        if (retard == 0)
            verifier (std::abs (m.placementMs) < 8.0f, "placement a l'heure", m.placementMs);
        else
            verifier (m.placementMs > 15.0f && m.placementMs < 40.0f, "placement en retard (+30 ms)", m.placementMs);
    }
    std::printf ("%s\n", echecs == 0 ? "oreille analyse : tout passe" : "oreille analyse : ECHEC");
    return echecs == 0 ? 0 : 1;
}
