// Tests de Canopee, les effets de Humus (C++ pur, sans JUCE). Lances par ctest : humus_canopee.
#include "canopee/Canopee.h"

#include <chrono>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace
{
using canopee::Canopee;
using canopee::Reglages;
int echecs = 0;

void verifier (bool condition, const std::string& quoi, double mesure = NAN)
{
    std::printf ("%s  %s", condition ? "ok   " : "ECHEC", quoi.c_str());
    if (! std::isnan (mesure))
        std::printf (" : %.3g", mesure);
    std::printf ("\n");
    echecs += condition ? 0 : 1;
}

struct Son { std::vector<float> g, d; };
using Source = std::function<float (int)>;
constexpr double sr = 48000.0;

struct Essai
{
    Reglages r;
    double bpm = 120.0, frequence = sr;
    bool lecture = true;
    int bloc = 256;
    std::vector<double> kicks;                    // en noires
    std::function<void (Reglages&, double)> geste; // change les reglages a chaque bloc, selon les secondes
};

Son rendre (const Essai& e, double secondes, const Source& gauche, const Source& droite = {})
{
    Canopee c;
    c.preparer (e.frequence);
    const int total = static_cast<int> (secondes * e.frequence);
    Son s { std::vector<float> (static_cast<size_t> (total)), std::vector<float> (static_cast<size_t> (total)) };
    for (int i = 0; i < total; ++i)
    {
        s.g[static_cast<size_t> (i)] = gauche (i);
        s.d[static_cast<size_t> (i)] = droite ? droite (i) : gauche (i);
    }
    const double pas = e.bpm / (60.0 * e.frequence);
    auto r = e.r;
    for (int i = 0; i < total; i += e.bloc)
    {
        const int n = std::min (e.bloc, total - i);
        if (e.geste)
            e.geste (r, i / e.frequence);
        c.regler (r);
        c.transport (e.bpm, i * pas, e.lecture);
        for (const double k : e.kicks)
            if (k >= i * pas && k < (i + n) * pas)
                c.kick (k);
        c.rendre (s.g.data() + i, s.d.data() + i, n);
    }
    return s;
}

double efficace (const std::vector<float>& x, double debut, double fin, double f = sr)
{
    double somme = 0.0;
    const auto a = static_cast<size_t> (debut * f), b = std::min (x.size(), static_cast<size_t> (fin * f));
    for (size_t i = a; i < b; ++i)
        somme += static_cast<double> (x[i]) * x[i];
    return std::sqrt (somme / static_cast<double> (std::max<size_t> (1, b - a)));
}
double db (double v) { return 20.0 * std::log10 (std::max (v, 1.0e-12)); }
float crete (const std::vector<float>& x) { float m = 0.0f; for (float v : x) m = std::max (m, std::abs (v)); return m; }
float saut (const std::vector<float>& x) { float m = 0.0f; for (size_t i = 1; i < x.size(); ++i) m = std::max (m, std::abs (x[i] - x[i - 1])); return m; }

Source sinus (double hz, float niveau, double f = sr) { return [=] (int i) { return niveau * static_cast<float> (std::sin (2.0 * canopee::pi * hz * i / f)); }; }
Source impulsion (float niveau = 0.5f) { return [=] (int i) { return i == 480 ? niveau : 0.0f; }; }
Source bruit (float niveau, int duree)
{
    return [=] (int i) { if (i >= duree) return 0.0f; unsigned x = static_cast<unsigned> (i) * 2654435761u; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
                         return niveau * (static_cast<float> (x & 0xffffff) / 8388608.0f - 1.0f); };
}
Reglages tout (int sorte)
{
    Reglages r;
    r.chene.dose = 0.5f; r.chene.sorte = sorte;
    r.tremble.dose = 0.6f; r.tremble.sorte = sorte;
    r.saule.dose = 0.5f; r.saule.sorte = sorte; r.saule.retours = 0.6f;
    r.sequoia.dose = 0.4f;
    r.pompe.dose = 0.8f; r.pompe.chaqueTemps = true; r.pompe.tout = true;
    return r;
}
/** Part d'une frequence dans un son (Goertzel fenetre), en amplitude. */
double raie (const std::vector<float>& x, double hz, double debut, int n = 32768, double f = sr)
{
    std::complex<double> s;
    const auto a = static_cast<size_t> (debut * f);
    for (int i = 0; i < n; ++i)
        s += static_cast<double> (x[a + static_cast<size_t> (i)]) * (0.5 - 0.5 * std::cos (2.0 * canopee::pi * i / n)) * std::polar (1.0, -2.0 * canopee::pi * hz * i / f);
    return std::abs (s) * 4.0 / n;
}

void testNeutre()
{
    Essai e;
    e.r.pompe.dose = 1.0f; // la pompe des queues, sans queue, ne touche a rien
    e.kicks = { 0.0, 1.0, 2.0 };
    const auto source = bruit (1.0f, 1 << 30);
    const auto s = rendre (e, 1.0, source);
    bool pareil = true;
    for (int i = 0; i < static_cast<int> (s.g.size()); ++i)
        pareil = pareil && s.g[static_cast<size_t> (i)] == source (i) && s.d[static_cast<size_t> (i)] == source (i);
    verifier (pareil, "doses a zero : le son passe au bit pres");
    e.r.sequoia.dose = e.r.saule.dose = 1.0f;
    e.r.espace = 0.0f;
    const auto s2 = rendre (e, 0.5, source);
    pareil = true;
    for (int i = 0; i < static_cast<int> (s2.g.size()); ++i)
        pareil = pareil && s2.g[static_cast<size_t> (i)] == source (i);
    verifier (pareil, "Espace a zero : ni saule ni sequoia");
}

void testChene()
{
    for (int sorte = 0; sorte < 3; ++sorte)
    {
        double pire = 0.0;
        for (const float dose : { 0.02f, 0.25f, 0.5f, 0.75f, 1.0f })
        {
            Essai e;
            e.r.chene.dose = dose;
            e.r.chene.sorte = sorte;
            const auto s = rendre (e, 0.5, sinus (300.0, 0.35f));
            const double ecart = db (efficace (s.g, 0.2, 0.5) / (0.35 / std::sqrt (2.0)));
            if (std::abs (ecart) > std::abs (pire))
                pire = ecart;
        }
        verifier (std::abs (pire) < 2.0, "chene " + std::to_string (sorte) + " : niveau garde de 2 a 100 %, dB", pire);

        // Repliement : un son pur a 5 kHz pousse a fond. Tout ce qui n'est pas un multiple de 5 kHz est du repliement.
        Essai e;
        e.r.chene.dose = 0.7f;
        e.r.chene.sorte = sorte;
        const double hz = 5003.0;
        const auto s = rendre (e, 1.2, sinus (hz, 0.35f));
        double replie = 0.0;
        for (int k = 5; k < 40; ++k)
        {
            double f = std::fmod (k * hz, sr);
            f = f > sr / 2 ? sr - f : f;
            if (std::abs (std::remainder (f, hz)) > 40.0 && f < 18000.0 && f > 60.0)
                replie = std::max (replie, raie (s.g, f, 0.3));
        }
        const double rapport = db (replie / raie (s.g, hz, 0.3));
        verifier (rapport < -45.0, "chene " + std::to_string (sorte) + " : repliement sous la note, dB", rapport);
    }
    Essai e;
    e.r.chene.dose = 0.6f;
    const auto s = rendre (e, 1.2, sinus (200.0, 0.35f));
    verifier (db (raie (s.g, 400.0, 0.3) / raie (s.g, 200.0, 0.3)) > -40.0, "chene chaud : l'octave apparait, dB", db (raie (s.g, 400.0, 0.3) / raie (s.g, 200.0, 0.3)));
}

void testTremble()
{
    for (int sorte : { 0, 2 })
    {
        Essai e;
        e.r.tremble.dose = 1.0f;
        e.r.tremble.sorte = sorte;
        e.r.role = canopee::Role::nappe;
        const auto s = rendre (e, 6.0, bruit (0.3f, 1 << 30));
        const double ecart = db (efficace (s.g, 1.0, 6.0) / (0.3 / std::sqrt (3.0)));
        verifier (std::abs (ecart) < 3.0, "tremble " + std::to_string (sorte) + " : niveau garde, dB", ecart);
        double difference = 0.0;
        for (size_t i = 48000; i < s.g.size(); ++i)
            difference += std::pow (s.g[i] - s.d[i], 2.0);
        verifier (difference > 1.0, "tremble " + std::to_string (sorte) + " : un son au centre s'elargit");
    }
    Essai e;
    e.r.tremble.dose = 1.0f;
    e.r.role = canopee::Role::basse;
    const auto s = rendre (e, 3.0, sinus (50.0, 0.4f));
    double cotes = 0.0, milieu = 0.0;
    for (size_t i = 48000; i < s.g.size(); ++i)
    {
        cotes += std::pow (s.g[i] - s.d[i], 2.0);
        milieu += std::pow (s.g[i] + s.d[i], 2.0);
    }
    verifier (10.0 * std::log10 (cotes / milieu) < -12.0, "tremble sur une basse : le grave reste au centre, dB", 10.0 * std::log10 (cotes / milieu));

    // Tremolo a la croche, 120 : plein sur le temps, creux 125 ms apres, quelle que soit la place dans le morceau.
    e = {};
    e.r.tremble.dose = 1.0f;
    e.r.tremble.sorte = canopee::Tremble::tremolo;
    const auto t = rendre (e, 2.0, sinus (1000.0, 0.5f));
    verifier (db (efficace (t.g, 1.12, 1.13) / efficace (t.g, 1.0, 1.01)) < -20.0, "tremolo : creux entre deux croches, dB", db (efficace (t.g, 1.12, 1.13) / efficace (t.g, 1.0, 1.01)));
    verifier (db (efficace (t.g, 1.0, 1.01) / (0.5 / std::sqrt (2.0))) > -0.5, "tremolo : plein sur le temps");
}

void testSaule()
{
    // 120 a la noire, 1/8 pointee : 375 ms. Ping-pong : gauche, droite, gauche.
    Essai e;
    e.r.saule.dose = 1.0f;
    e.r.saule.retours = 0.6f;
    e.r.saule.pas = 4;
    const auto s = rendre (e, 3.0, impulsion());
    const auto pointe = [] (const std::vector<float>& x, double a, double b)
    {
        size_t ou = static_cast<size_t> (a * sr);
        for (size_t i = ou; i < static_cast<size_t> (b * sr); ++i)
            if (std::abs (x[i]) > std::abs (x[ou]))
                ou = i;
        return ou;
    };
    const auto premier = pointe (s.g, 0.1, 0.6), second = pointe (s.d, 0.5, 1.0);
    verifier (std::abs (static_cast<double> (premier) - 480 - 18000) < 6, "saule : premiere repetition a 375 ms, a gauche", (static_cast<double> (premier) - 480) / 48.0);
    verifier (std::abs (static_cast<double> (second) - 480 - 36000) < 12, "saule : la deuxieme a droite", (static_cast<double> (second) - 480) / 48.0);
    verifier (std::abs (s.d[premier]) < 1.0e-4f, "saule : rien a droite sur la premiere");

    // Baisser la dose laisse finir les repetitions.
    e.geste = [] (Reglages& r, double t) { r.saule.dose = t < 0.1 ? 1.0f : 0.0f; };
    const auto lance = rendre (e, 3.0, impulsion());
    verifier (std::abs (lance.g[premier] - s.g[premier]) < 1.0e-4f, "saule : la dose baissee laisse finir ce qui est parti");
    e.geste = {};

    for (int sorte = 0; sorte < 3; ++sorte)
    {
        e.r.saule.sorte = sorte;
        e.r.saule.retours = 1.0f;
        const auto fou = rendre (e, 20.0, bruit (0.9f, 48000));
        verifier (crete (fou.g) <= 1.0f && crete (fou.d) <= 1.0f, "saule " + std::to_string (sorte) + " : retours a fond, borne", crete (fou.g));
        verifier (efficace (fou.g, 18.0, 20.0) < efficace (fou.g, 3.0, 5.0), "saule " + std::to_string (sorte) + " : retours a fond, il redescend");
    }
    // Tempo tres lent : la mesure ne tient pas dans la memoire, elle se divise.
    e = {};
    e.bpm = 20.0;
    e.r.saule.dose = 1.0f;
    e.r.saule.pas = 0;
    const auto lent = rendre (e, 4.0, impulsion());
    verifier (efficace (lent.g, 3.0, 3.05) > 1.0e-4, "saule : une mesure a 20 BPM se replie sur 3 s");
}

double descente (float taille)
{
    Essai e;
    e.r.sequoia.dose = 1.0f;
    e.r.sequoia.taille = taille;
    e.r.sequoia.couleur = 1.0f;
    const auto s = rendre (e, 14.0, bruit (0.4f, 24000));
    const double depart = efficace (s.g, 0.55, 0.65);
    for (double t = 0.6; t < 13.9; t += 0.05)
        if (db (efficace (s.g, t, t + 0.1) / depart) < -40.0)
            return t - 0.6;
    return 99.0;
}

void testSequoia()
{
    const double petite = descente (0.0f), moyenne = descente (0.5f), grande = descente (0.9f);
    verifier (petite < 0.6, "sequoia : petite taille, s pour perdre 40 dB", petite);
    verifier (moyenne > 0.7 && moyenne < 2.5, "sequoia : taille moyenne", moyenne);
    verifier (grande > 3.0, "sequoia : grande taille", grande);
    double niveaux[2];
    for (int i = 0; i < 2; ++i)
    {
        Essai e;
        e.r.sequoia.dose = 1.0f;
        e.r.sequoia.taille = i == 0 ? 0.2f : 0.9f;
        e.r.role = canopee::Role::nappe;
        const auto sec = bruit (0.2f, 1 << 30);
        auto s = rendre (e, 12.0, sec);
        for (int k = 0; k < static_cast<int> (s.g.size()); ++k)
            s.g[static_cast<size_t> (k)] -= sec (k);
        niveaux[i] = db (efficace (s.g, 9.0, 12.0) / (0.2 / std::sqrt (3.0)));
    }
    verifier (niveaux[0] > -9.0 && niveaux[0] < 1.0, "sequoia : niveau de la queue face au son sec, petite, dB", niveaux[0]);
    verifier (std::abs (niveaux[0] - niveaux[1]) < 5.0, "sequoia : la taille ne regle pas le niveau, grande, dB", niveaux[1]);

    // Recul : rien avant.
    Essai e;
    e.r.sequoia.dose = 1.0f;
    e.r.sequoia.recul = 0.1f;
    const auto s = rendre (e, 1.0, impulsion());
    verifier (efficace (s.g, 0.02, 0.105) < 1.0e-6 && efficace (s.g, 0.2, 0.4) > 1.0e-4, "sequoia : 100 ms de recul");

    // Le grave d'une basse reste sec.
    e = {};
    e.r.sequoia.dose = 1.0f;
    e.r.role = canopee::Role::basse;
    const auto coupe = [&] (double hz) { return efficace (rendre (e, 2.0, [&] (int i) { return i < 48000 ? sinus (hz, 0.4f) (i) : 0.0f; }).g, 1.05, 1.3); };
    const double ecart = db (coupe (55.0) / coupe (900.0));
    verifier (ecart < -10.0, "sequoia sur une basse : le grave n'entre pas, dB", ecart);
}

void testPompe()
{
    Essai e;
    e.r.pompe.dose = 1.0f;
    e.r.pompe.tout = true;
    e.kicks = { 1.0, 2.5 }; // a 120 : 0,5 s et 1,25 s
    const auto s = rendre (e, 2.0, sinus (1000.0, 0.5f));
    const double plein = 0.5 / std::sqrt (2.0);
    verifier (std::abs (db (efficace (s.g, 0.3, 0.49) / plein)) < 0.05, "pompe : rien avant le coup");
    verifier (db (efficace (s.g, 0.506, 0.512) / plein) < -20.0, "pompe : creux au coup, dB", db (efficace (s.g, 0.506, 0.512) / plein));
    verifier (std::abs (db (efficace (s.g, 0.76, 1.2) / plein)) < 0.05, "pompe : revenue une croche apres");
    verifier (db (efficace (s.g, 1.256, 1.262) / plein) < -20.0, "pompe : un coup hors du temps compte aussi");
    e.r.role = canopee::Role::batterie;
    const auto b = rendre (e, 1.0, sinus (1000.0, 0.5f));
    verifier (std::abs (db (efficace (b.g, 0.506, 0.512) / plein)) < 0.05, "pompe : le kick ne se pompe pas lui-meme");
    e.r.role = canopee::Role::nappe;
    e.r.pompe.chaqueTemps = true;
    e.kicks.clear();
    const auto t = rendre (e, 2.0, sinus (1000.0, 0.5f));
    verifier (db (efficace (t.g, 1.006, 1.012) / plein) < -20.0 && std::abs (db (efficace (t.g, 1.26, 1.49) / plein)) < 0.05, "pompe : chaque temps, sans kick");

    // Un retour de boucle oublie les coups de l'ancienne place.
    Canopee c;
    c.preparer (sr);
    e.r.pompe.chaqueTemps = false;
    c.regler (e.r);
    c.transport (120.0, 16.0, true);
    c.kick (16.01);
    std::vector<float> g (512, 0.5f), d (512, 0.5f);
    c.rendre (g.data(), d.data(), 512);
    c.transport (120.0, 0.0, true);
    for (int i = 0; i < 100; ++i)
    {
        g.assign (512, 0.5f);
        d.assign (512, 0.5f);
        c.rendre (g.data(), d.data(), 512);
    }
    verifier (std::abs (g[511] - 0.5f) < 1.0e-5f, "pompe : une boucle oublie l'ancien coup");

    // Une boucle de deux temps, un kick au premier tour, puis plus de batterie : rien ne pompe aux tours suivants.
    c.preparer (sr);
    c.regler (e.r);
    float creux = 1.0f;
    for (int tour = 0; tour < 4; ++tour)
        for (int i = 0; i < 93; ++i)
        {
            c.transport (120.0, i * 512.0 / 24000.0, true);
            if (tour == 0 && i == 0)
                c.kick (0.0);
            g.assign (512, 0.5f);
            d.assign (512, 0.5f);
            c.rendre (g.data(), d.data(), 512);
            if (tour > 0)
                creux = std::min (creux, c.ouverturePompe());
        }
    verifier (creux > 0.999f, "pompe : un kick ne revient pas a chaque tour de boucle", creux);
}

void testMemeInstance()
{
    // Preparee deux fois, la meme instance rend deux fois la meme chose, sans glisser depuis les anciens reglages.
    Canopee c;
    std::vector<float> rendus[2];
    for (auto& s : rendus)
    {
        c.preparer (sr);
        c.regler (tout (2));
        std::vector<float> d;
        for (int i = 0; i < 48000; ++i)
            s.push_back (0.4f * static_cast<float> (std::sin (2.0 * canopee::pi * 330.0 * i / sr)));
        d = s;
        c.transport (120.0, 0.0, true);
        c.rendre (s.data(), d.data(), 48000);
    }
    verifier (rendus[0] == rendus[1], "meme instance, preparee deux fois : au bit pres le meme son");

    // Le Recul glisse sans gresiller : rien de plus dans l'aigu qu'au repos.
    double aigu[2] {};
    for (int bouge = 0; bouge < 2; ++bouge)
    {
        Essai e;
        e.r.sequoia.dose = 1.0f;
        e.r.sequoia.recul = 0.0f;
        e.geste = [bouge] (Reglages& r, double t) { r.sequoia.recul = bouge == 1 && t > 1.0 ? 0.2f : 0.0f; };
        auto s = rendre (e, 2.0, sinus (1000.0, 0.3f));
        droz::FiltreSVF haut;
        haut.regle (sr, 5000.0f, 0.707f);
        for (auto& v : s.g)
            v = haut.passeHaut (0, v);
        aigu[bouge] = db (efficace (s.g, 1.05, 2.0));
    }
    verifier (aigu[1] < aigu[0] + 6.0, "sequoia : le Recul glisse sans gresiller, dB dans l'aigu", aigu[1] - aigu[0]);
}

void testSilenceEtBlocs()
{
    for (int sorte = 0; sorte < 3; ++sorte)
    {
        Essai e;
        e.r = tout (sorte);
        const auto s = rendre (e, 25.0, bruit (0.6f, 24000));
        bool muet = true;
        for (size_t i = static_cast<size_t> (22.0 * sr); i < s.g.size(); ++i)
            muet = muet && s.g[i] == 0.0f && s.d[i] == 0.0f;
        verifier (muet, "tout allume (" + std::to_string (sorte) + ") : silence exact apres la queue");
        e.bloc = 64;
        const auto a = rendre (e, 3.0, bruit (0.6f, 48000));
        e.bloc = 977;
        const auto b = rendre (e, 3.0, bruit (0.6f, 48000));
        float ecart = 0.0f;
        for (size_t i = 0; i < a.g.size(); ++i)
            ecart = std::max (ecart, std::abs (a.g[i] - b.g[i]));
        verifier (ecart < 1.0e-4f, "tout allume (" + std::to_string (sorte) + ") : meme son quelle que soit la taille des blocs", ecart);
    }
}

void testClics()
{
    // Un son pur et doux pendant que tout s'allume, s'eteint et change de sorte : pas de saut plus grand qu'en regime etabli.
    const auto essayer = [] (const char* nom, const std::function<void (Reglages&, bool)>& bascule)
    {
        float etabli = 0.0f, fort = 0.0f;
        for (const bool a : { false, true })
        {
            Essai e;
            bascule (e.r, a);
            const auto s = rendre (e, 4.0, sinus (220.0, 0.3f));
            etabli = std::max (etabli, saut (s.g));
            fort = std::max (fort, crete (s.g));
        }
        Essai e;
        e.geste = [&] (Reglages& r, double t) { bascule (r, static_cast<int> (t / 0.21) % 2 == 1); };
        const auto s = rendre (e, 4.0, sinus (220.0, 0.3f));
        // Une note tenue peut resonner plus fort au passage d'une taille a l'autre : c'est le niveau, pas un clic.
        const float bouge = saut (s.g) / std::max (1.0f, crete (s.g) / fort);
        verifier (bouge < etabli * 1.5f + 0.001f, std::string ("sans clic : ") + nom, bouge / etabli);
    };
    essayer ("chene allume, eteint", [] (Reglages& r, bool a) { r.chene.dose = a ? 0.5f : 0.0f; });
    essayer ("chene change d'ecorce", [] (Reglages& r, bool a) { r.chene.dose = 0.5f; r.chene.sorte = a ? 0 : 2; });
    essayer ("choeur allume, eteint", [] (Reglages& r, bool a) { r.tremble.dose = a ? 1.0f : 0.0f; });
    essayer ("choeur, phaser", [] (Reglages& r, bool a) { r.tremble.dose = 0.8f; r.tremble.sorte = a ? 0 : 2; });
    essayer ("tremolo allume, eteint", [] (Reglages& r, bool a) { r.tremble.dose = a ? 1.0f : 0.0f; r.tremble.sorte = 1; });
    essayer ("saule, dose", [] (Reglages& r, bool a) { r.saule.dose = a ? 1.0f : 0.0f; });
    essayer ("saule, temps", [] (Reglages& r, bool a) { r.saule.dose = 0.7f; r.saule.pas = a ? 4 : 6; });
    essayer ("saule, sorte", [] (Reglages& r, bool a) { r.saule.dose = 0.7f; r.saule.sorte = a ? 0 : 2; });
    essayer ("sequoia, dose", [] (Reglages& r, bool a) { r.sequoia.dose = a ? 1.0f : 0.0f; });
    essayer ("sequoia, taille", [] (Reglages& r, bool a) { r.sequoia.dose = 0.7f; r.sequoia.taille = a ? 0.2f : 0.9f; });
    essayer ("pompe, dose et cible", [] (Reglages& r, bool a) { r.pompe.dose = a ? 1.0f : 0.0f; r.pompe.tout = a; r.pompe.chaqueTemps = true; });
}

void testRobustesse()
{
    unsigned x = 12345;
    const auto hasard = [&] { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return static_cast<float> (x & 0xffff) / 65535.0f; };
    bool sain = true;
    for (const double f : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        Canopee c;
        c.preparer (f);
        std::vector<float> g (2048), d (2048);
        for (int b = 0; b < 1500; ++b)
        {
            Reglages r;
            r.role = static_cast<canopee::Role> (static_cast<int> (hasard() * 8.9f));
            r.espace = hasard();
            r.chene = { hasard(), hasard(), static_cast<int> (hasard() * 5.0f) - 1 };
            r.tremble = { hasard(), hasard() * 20.0f, static_cast<int> (hasard() * 14.0f) - 1, static_cast<int> (hasard() * 5.0f) - 1 };
            r.saule = { hasard(), hasard(), hasard(), static_cast<int> (hasard() * 14.0f) - 1, static_cast<int> (hasard() * 5.0f) - 1 };
            r.sequoia = { hasard(), hasard(), hasard(), hasard() * 0.2f };
            r.pompe = { hasard(), hasard() * 4.0f, hasard() > 0.5f, hasard() > 0.5f };
            if (b % 50 == 7)
                r.saule.dose = r.sequoia.taille = r.chene.dose = NAN;
            c.regler (r);
            c.transport (b % 40 == 3 ? 0.0 : 20.0 + hasard() * 979.0, b % 60 == 5 ? NAN : hasard() * 1000.0 - 10.0, hasard() > 0.3f);
            c.kick (hasard() * 1000.0);
            const int n = 1 + static_cast<int> (hasard() * 2046.0f);
            for (int i = 0; i < n; ++i)
            {
                g[static_cast<size_t> (i)] = hasard() * 2.0f - 1.0f;
                d[static_cast<size_t> (i)] = hasard() * 2.0f - 1.0f;
            }
            if (b % 200 == 99)
                g[0] = NAN;
            c.rendre (g.data(), d.data(), n);
            for (int i = 0; i < n; ++i)
                sain = sain && std::abs (g[static_cast<size_t> (i)]) <= 1.0f && std::abs (d[static_cast<size_t> (i)]) <= 1.0f;
        }
    }
    verifier (sain, "reglages au hasard, NaN compris : toujours entre -1 et 1");
}

void mesurerCharge()
{
    for (int sorte = 0; sorte < 3; ++sorte)
    {
        Essai e;
        e.r = tout (sorte);
        const auto debut = std::chrono::steady_clock::now();
        rendre (e, 10.0, bruit (0.5f, 1 << 30));
        const double part = std::chrono::duration<double> (std::chrono::steady_clock::now() - debut).count() * 10.0;
        std::printf ("info   charge, tout allume (%d) : %.2f %% d'un coeur\n", sorte, part);
    }
}
} // namespace

/** Sans argument : tout. Avec un numero de 0 a 9 : ce groupe seulement, pour en lancer plusieurs a la fois. */
int main (int argc, char** argv)
{
    void (*const groupes[]) () = { testNeutre, testChene, testTremble, testSaule, testSequoia, testPompe,
                                   testSilenceEtBlocs, testClics, testRobustesse, mesurerCharge, testMemeInstance };
    const int seul = argc > 1 ? std::atoi (argv[1]) : -1;
    for (int i = 0; i < 11; ++i)
        if (seul < 0 || seul == i)
            groupes[i]();
    std::printf (echecs == 0 ? "\nTout passe.\n" : "\n%d echec(s).\n", echecs);
    return echecs == 0 ? 0 : 1;
}
