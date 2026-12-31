// Tests des quatre jeunes arbres et du mode Mix (plugins/humus/src/canopee/JeunesArbres.h, src/Huit.h). Lances par ctest :
// canopee_arbres. `arbres_tests charge` mesure le calcul, sans rien verifier.
#include "Huit.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <random>
#include <string>

namespace
{
using namespace canopee;
int echecs = 0;
void verifier (bool condition, const std::string& quoi, double mesure = 0.0)
{
    std::printf ("%s  %s (%.4g)\n", condition ? "ok   " : "ECHEC", quoi.c_str(), mesure);
    if (! condition)
        ++echecs;
}

constexpr double sr = 48000.0;
double db (double x) { return 20.0 * std::log10 (std::max (1.0e-9, x)); }

struct Banc
{
    explicit Banc (bool greffe = true, double frequence = sr) : cadence (frequence)
    {
        if (greffe)
            effets.greffer (jeunes);
        effets.preparer (frequence);
    }
    /** Rend `n` echantillons par blocs de `bloc`, l'hote en lecture a 120. */
    std::vector<float> jouer (const Reglages& r, const std::function<float (int)>& son, int n, int bloc = 256)
    {
        std::vector<float> g ((size_t) n), d;
        for (int i = 0; i < n; ++i)
            g[(size_t) i] = son (i);
        d = g;
        for (int i = 0; i < n; i += bloc)
        {
            effets.regler (r);
            effets.transport (bpm, noiresA (faits), true);
            effets.rendre (g.data() + i, d.data() + i, std::min (bloc, n - i));
            faits += std::min (bloc, n - i);
        }
        droite = d;
        return g;
    }
    double noiresA (long i) const { return (double) i * bpm / (60.0 * cadence); }
    double cadence, bpm = 120.0;
    long faits = 0;
    std::vector<float> droite;
    Canopee effets;
    JeunesArbres jeunes;
};

std::function<float (int)> sinus (double hertz, float niveau = 0.3f)
{
    return [=] (int i) { return niveau * (float) std::sin (2.0 * pi * hertz * i / sr); };
}
std::function<float (int)> bruit (float niveau = 0.2f)
{
    auto h = std::make_shared<std::minstd_rand> (5);
    auto z = std::make_shared<float> (0.0f);
    return [=] (int) { // vers le rose : un morceau a plus de grave que d'aigu
        const float b = std::uniform_real_distribution<float> (-1.0f, 1.0f) (*h);
        *z += 0.12f * (b - *z);
        return niveau * (*z * 2.5f + 0.25f * b);
    };
}
double force (const std::vector<float>& s, int de, int a)
{
    double e = 0.0;
    for (int i = de; i < a; ++i)
        e += (double) s[(size_t) i] * s[(size_t) i];
    return std::sqrt (e / (a - de));
}
/** Le plus grand ecart de pente d'un echantillon a l'autre : un clic sur un son grave se voit la. */
double cassure (const std::vector<float>& s, int de, int a)
{
    double pire = 0.0;
    for (int i = de + 2; i < a; ++i)
        pire = std::max (pire, std::abs ((double) s[(size_t) i] - 2.0 * s[(size_t) i - 1] + s[(size_t) i - 2]));
    return pire;
}

void testerLaGreffe()
{
    Reglages r;
    r.chene.dose = 0.4f;
    r.tremble.dose = 0.5f;
    r.saule.dose = 0.3f;
    r.sequoia.dose = 0.3f;
    r.pompe = { 0.6f, 0.5f, true, true };
    Banc sans (false), avec;
    const auto a = sans.jouer (r, bruit(), 96000), b = avec.jouer (r, bruit(), 96000);
    verifier (std::memcmp (a.data(), b.data(), a.size() * sizeof (float)) == 0 && std::memcmp (sans.droite.data(), avec.droite.data(), a.size() * sizeof (float)) == 0,
              "jeunes arbres a zero : le son de Humus, au bit pres");
    Banc neutre;
    Mix m;
    auto repos = m.reglages (120.0);
    repos.graveProtege = repos.volumeCompense = true;
    const auto son = bruit (1.2f), meme = bruit (1.2f);
    const auto s = neutre.jouer (repos, son, 48000);
    bool pareil = true;
    for (int i = 0; i < 48000; ++i)
        pareil = pareil && juce::exactlyEqual (s[(size_t) i], meme (i));
    verifier (pareil, "Mix au repos : le morceau ressort au bit pres");
}

void testerLeHetre()
{
    const auto niveau = [] (float dose, int sorte, double hertz) {
        Reglages r;
        r.hetre = { dose, 0.3f, 0.0f, 0, sorte };
        Banc b;
        const auto s = b.jouer (r, sinus (hertz), 48000);
        return db (force (s, 24000, 48000) / (0.3 / std::sqrt (2.0)));
    };
    double x = niveau (-0.6f, Hetre::doux, 8000.0);
    verifier (x < -35.0, "hetre a gauche : les aigus partent (dB a 8 kHz)", x);
    x = niveau (-0.6f, Hetre::doux, 100.0);
    verifier (std::abs (x) < 1.0, "... le grave reste", x);
    x = niveau (0.6f, Hetre::doux, 60.0);
    verifier (x < -35.0, "hetre a droite : le grave part (dB a 60 Hz)", x);
    x = niveau (0.6f, Hetre::doux, 9000.0);
    verifier (std::abs (x) < 1.0, "... les aigus restent", x);
    x = niveau (-0.6f, Hetre::resonant, 2400.0);
    verifier (x < niveau (-0.6f, Hetre::doux, 2400.0) - 12.0, "resonant : deux fois plus raide", x);
    x = niveau (0.05f, Hetre::doux, 1000.0);
    verifier (std::abs (x) < 0.5, "tout pres du milieu, presque rien", x);
}

void testerLeBouleau()
{
    Reglages r;
    r.bouleau = { 1.0f, 1.0f, 0.0f, pDouble, Bouleau::droit, 0 };
    Banc b;
    const auto s = b.jouer (r, sinus (1000.0), 96000);
    const int pas = 6000; // une double croche a 120
    double ouvert = 1.0, ferme = 0.0;
    for (int k = 2; k < 16; ++k)
        (k % 2 == 0 ? ouvert : ferme) = k % 2 == 0 ? std::min (ouvert, force (s, k * pas + 200, (k + 1) * pas)) : std::max (ferme, force (s, k * pas + 200, (k + 1) * pas));
    verifier (ouvert > 0.21, "bouleau Droit : un pas sur deux passe entier", ouvert);
    verifier (ferme < 1.0e-4, "... l'autre se tait", ferme);
    verifier (Bouleau::motifDe (Bouleau::galop, 0) == 0xdddd && Bouleau::motifDe (Bouleau::libre, 0x1234) == 0x1234, "les motifs");
}

void testerLeGinkgo()
{
    // Un son qui ne se repete jamais : si la sortie se repete, c'est la boucle.
    Mix m;
    Banc b;
    const auto avant = m.reglages (120.0);
    b.jouer (avant, bruit(), 60000); // il ecoute en dormant
    m.gestes[Prises::ginkgo] = 0.5f; // une croche : 12000 echantillons
    const auto s = b.jouer (m.reglages (120.0), bruit(), 72000);
    double ecart = 0.0, plus = 0.0;
    for (int i = 24000; i < 60000; ++i)
    {
        ecart = std::max (ecart, std::abs ((double) s[(size_t) i] - s[(size_t) i - 12000]));
        plus = std::max (plus, std::abs ((double) s[(size_t) i]));
    }
    verifier (ecart < 1.0e-5 && plus > 0.05, "ginkgo tenu : la derniere croche tourne en boucle", ecart);
    m.gestes[Prises::ginkgo] = 1.0f;
    const auto court = b.jouer (m.reglages (120.0), bruit(), 24000);
    ecart = 0.0;
    for (int i = 9000; i < 24000; ++i)
        ecart = std::max (ecart, std::abs ((double) court[(size_t) i] - court[(size_t) i - 3000]));
    verifier (ecart < 1.0e-5, "... plus on tourne, plus elle est courte", ecart);
    m.gestes[Prises::ginkgo] = 0.0f;
    const auto relache = b.jouer (m.reglages (120.0), sinus (500.0), 24000);
    const auto son = sinus (500.0);
    ecart = 0.0;
    for (int i = 6000; i < 24000; ++i)
        ecart = std::max (ecart, std::abs ((double) relache[(size_t) i] - son (i)));
    verifier (ecart < 1.0e-6, "... relache, le morceau revient", ecart);

    // Tenu, et plus rien n'entre : il continue, puis s'arrete seul.
    m.gestes[Prises::ginkgo] = 0.5f;
    b.jouer (m.reglages (120.0), bruit(), 24000);
    const auto seul = b.jouer (m.reglages (120.0), [] (int) { return 0.0f; }, 48000 * 11);
    verifier (force (seul, 48000 * 5, 48000 * 6) > 0.01, "tenu sans entree : la boucle continue", force (seul, 48000 * 5, 48000 * 6));
    verifier (force (seul, 48000 * 10, 48000 * 11) < 1.0e-7, "... et se tait apres huit secondes", force (seul, 48000 * 10, 48000 * 11));

    // En mode Piste : le dernier temps de chaque mesure repete ce qui le precede.
    Reglages r;
    r.ginkgo = { 1.0f, 0.0f, pDouble, Ginkgo::boucle, false };
    Banc p;
    const auto piste = p.jouer (r, bruit(), 96000 * 2);
    const auto meme = bruit();
    double direct = 0.0;
    for (int i = 0; i < 72000; ++i)
        direct = std::max (direct, std::abs ((double) piste[(size_t) i] - meme (i)));
    ecart = 0.0;
    for (int i = 72000 + 1000; i < 96000 - 1000; ++i)
        ecart = std::max (ecart, std::abs ((double) piste[(size_t) i] - piste[(size_t) (i - (i >= 79000 ? 6000 : 0))]));
    verifier (direct < 1.0e-6, "en piste : trois temps passent tels quels", direct);
    verifier (ecart < 1.0e-5, "... le quatrieme repete la derniere double croche", ecart);

    for (const int sorte : { (int) Ginkgo::grains, (int) Ginkgo::gel })
    {
        r.ginkgo = { 1.0f, 0.0f, pCroche, sorte, false };
        Banc g;
        const auto t = g.jouer (r, bruit(), 192000);
        const double x = db (force (t, 96000, 192000) / force (piste, 0, 72000));
        verifier (std::abs (x) < 4.0, sorte == Ginkgo::grains ? "grains : a peu pres la force du son (dB)" : "gel : a peu pres la force du son (dB)", x);
        const auto fin = g.jouer (r, [] (int) { return 0.0f; }, 192000);
        verifier (force (fin, 144000, 192000) < 1.0e-7, "... plus rien n'entre : silence", force (fin, 144000, 192000));
    }
}

void testerLeMix()
{
    // Le grave protege : chaque geste a fond, un son de 50 Hz garde sa force (sauf le hetre, qui est la pour l'enlever).
    for (int a = 0; a < nombreDArbres; ++a)
    {
        if (a == Prises::hetre)
            continue;
        Mix m;
        m.gestes[(size_t) a] = 1.0f;
        if (a == Prises::bouleau)
            m.pompe = 1.0f;
        auto r = m.reglages (120.0);
        r.graveProtege = true;
        Banc b;
        const auto s = b.jouer (r, sinus (50.0), 144000);
        double bas = 10.0, haut = 0.0;
        for (int i = 48000; i + 2880 <= 144000; i += 960) // trois periodes
        {
            const double f = force (s, i, i + 2880);
            bas = std::min (bas, f);
            haut = std::max (haut, f);
        }
        verifier (db (bas / 0.2121) > -2.0 && db (haut / 0.2121) < 2.0, std::string ("grave protege : 50 Hz passe a travers « ") + nomDArbre (a) + " » (dB au plus bas)", db (bas / 0.2121));
        std::printf ("      au plus haut : %.2f dB\n", db (haut / 0.2121));
    }
    // Le volume compense, sur un bruit de morceau, a mi-course et a fond.
    for (int a = 0; a < nombreDArbres; ++a)
        for (const float x : { 0.5f, 1.0f, -0.5f })
        {
            if (x < 0.0f && a != Prises::hetre)
                continue;
            Mix m; // le morceau passe d'abord une seconde sans rien
            m.gestes[(size_t) a] = x;
            auto r = m.reglages (120.0);
            r.graveProtege = r.volumeCompense = true;
            Banc b;
            b.jouer (Mix().reglages (120.0), bruit(), 48000);
            const auto s = b.jouer (r, bruit(), 240000);
            const auto meme = bruit();
            std::vector<float> e (240000);
            for (int i = 0; i < 240000; ++i)
                e[(size_t) i] = meme (i);
            const double ecart = db (force (s, 96000, 240000) / force (e, 96000, 240000));
            const bool vide = a == Prises::hetre && x >= 1.0f; // il ne reste presque rien a compenser
            verifier (vide || std::abs (ecart) < 1.5, std::string ("volume compense : « ") + nomDArbre (a) + " » a " + std::to_string ((int) (100 * x)) + " % (dB d'ecart)", ecart);
        }
}

/** Des coups brefs et repetes, comme en jouant, avec le grave protege et le volume compense. */
void testerLesCoups()
{
    for (int a = 0; a < nombreDArbres; ++a)
        for (const int repos : { 2400, 9600, 24000 })
        {
            Banc b;
            double pire = 0.0;
            for (int k = 0; k < 16; ++k)
            {
                Mix m;
                if (k % 2 == 1)
                    m.gestes[(size_t) a] = Mix::tenus[(size_t) a];
                auto r = m.reglages (120.0);
                r.graveProtege = r.volumeCompense = true;
                const int depart = (int) b.faits;
                const auto y = b.jouer (r, [depart] (int i) { return 0.3f * (float) std::sin (2.0 * pi * 110.0 * (i + depart) / sr); }, k % 2 == 1 ? 30000 : repos);
                pire = std::max (pire, cassure (y, 0, (int) y.size()));
            }
            if (a != Prises::erable) // lui fait des marches : c'est son metier
                verifier (pire < 0.012, std::string ("« Tenir » repete sans clic : ") + nomDArbre (a) + ", repos de " + std::to_string (repos / 48) + " ms", pire);
        }
}

void testerLesReprises()
{
    const auto muet = [] (int) { return 0.0f; };
    // Le ginkgo reste monte, le morceau s'arrete dix secondes puis reprend.
    Mix m;
    m.gestes[Prises::ginkgo] = 0.3f;
    auto r = m.reglages (120.0);
    for (const bool protege : { false, true })
        for (const bool ancien : { false, true })
        {
            r.graveProtege = protege;
            Banc b;
            if (ancien)
            {
                b.jouer (r, bruit(), 96000);
                b.jouer (r, muet, 480000);
            }
            const auto s = b.jouer (r, bruit(), 240000), e = [] { const auto son = bruit(); std::vector<float> v (240000); for (int i = 0; i < 240000; ++i) v[(size_t) i] = son (i); return v; }();
            double creux = 100.0;
            for (int i = 0; i + 12000 <= 240000; i += 6000)
                creux = std::min (creux, db (force (s, i, i + 12000) / force (e, 0, 240000)));
            verifier (creux > -3.0, std::string (ancien ? "ginkgo reste monte, dix secondes de silence, reprise" : "ginkgo monte avant le premier son") + (protege ? ", grave protege" : "") + " : le morceau est la (dB au plus bas)", creux);
        }

    // Un tempo qui tremble (Link, horloge MIDI) : la boucle ne bouge pas.
    Banc t;
    t.jouer (Mix().reglages (120.0), bruit(), 60000);
    std::vector<float> s;
    r.graveProtege = false;
    for (int k = 0; k < 400; ++k)
    {
        t.bpm = 120.0 + (k % 2 == 0 ? 0.1 : -0.1);
        const auto y = t.jouer (r, bruit(), 256);
        s.insert (s.end(), y.begin(), y.end());
    }
    double ecart = 0.0; // la noire au tempo de la prise, 120,1 : 23980 echantillons
    for (int i = 60000; i < 100000; ++i)
        ecart = std::max (ecart, (double) std::abs (s[(size_t) i] - s[(size_t) i - 23980]));
    verifier (ecart < 0.02, "un tempo qui tremble : la boucle tient", ecart);

    // Le volume compense ne touche pas aux queues, et ne garde rien d'un effet a l'autre.
    const auto queue = [&muet] (bool compense) {
        Mix q;
        q.gestes[Prises::sequoia] = 0.8f;
        auto z = q.reglages (120.0);
        z.volumeCompense = compense;
        Banc b;
        b.jouer (z, bruit(), 144000);
        const double avant = force (b.jouer (z, muet, 9600), 0, 9600);
        return db (force (b.jouer (z, muet, 48000), 24000, 48000) / avant);
    };
    const double fuite = queue (true) - queue (false);
    verifier (std::abs (fuite) < 0.7, "volume compense : la queue de la reverbe tombe comme sans lui (dB)", fuite);
    Banc g;
    Mix h1, h2;
    h1.gestes[Prises::hetre] = -1.0f;
    h2.gestes[Prises::hetre] = -0.05f;
    auto fort = h1.reglages (120.0), leger = h2.reglages (120.0), rien = Mix().reglages (120.0);
    fort.volumeCompense = leger.volumeCompense = rien.volumeCompense = true;
    g.jouer (rien, bruit(), 24000);
    g.jouer (fort, bruit(), 96000);
    g.jouer (rien, bruit(), 96000);
    const auto y = g.jouer (leger, bruit(), 9600);
    const auto son = bruit();
    std::vector<float> e (9600);
    for (int i = 0; i < 9600; ++i)
        e[(size_t) i] = son (i);
    const double saut = db (force (y, 0, 9600) / force (e, 0, 9600));
    verifier (saut < 0.3 && saut > -1.5, "volume compense : l'effet suivant ne part pas avec le gain du precedent (dB)", saut);
}

Reglages auHasard (std::minstd_rand& h)
{
    const auto t = [&h] { return std::uniform_real_distribution<float> (0.0f, 1.0f) (h); };
    const auto dose = [&t] { return t() < 0.3f ? 0.0f : t(); };
    Reglages r;
    r.role = static_cast<Role> ((int) (t() * 9.0f) % 9);
    r.espace = t();
    r.chene = { dose(), t(), (int) (t() * 3.0f) };
    r.erable = { dose(), t(), t(), (int) (t() * 5.0f) - 1 };
    r.hetre = { 2.0f * dose() - 1.0f, t(), t(), (int) (t() * 13.0f) - 1, (int) (t() * 5.0f) - 1 };
    r.tremble = { dose(), 10.0f * t(), (int) (t() * 11.0f), (int) (t() * 3.0f) };
    r.bouleau = { dose(), t(), t(), (int) (t() * 13.0f) - 1, (int) (t() * 5.0f) - 1, (int) (t() * 65535.0f) };
    r.ginkgo = { dose(), t(), (int) (t() * 13.0f) - 1, (int) (t() * 5.0f) - 1, t() > 0.5f };
    r.saule = { dose(), t(), t(), (int) (t() * 11.0f), (int) (t() * 3.0f) };
    r.sequoia = { dose(), t(), t(), 0.2f * t() };
    r.pompe = { dose(), 2.0f * t(), t() > 0.5f, t() > 0.5f };
    r.graveProtege = t() > 0.5f;
    r.volumeCompense = t() > 0.5f;
    r.morceauEntier = t() > 0.5f;
    return r;
}

void testerLaSolidite()
{
    std::minstd_rand h (11);
    double pire = 0.0;
    bool fini = true;
    for (const double cadence : { 44100.0, 48000.0, 192000.0 })
        for (int essai = 0; essai < 12; ++essai)
        {
            Banc b (true, cadence);
            b.bpm = essai % 3 == 0 ? 20.0 : essai % 3 == 1 ? 145.0 : 999.0;
            for (int k = 0; k < 8; ++k)
            {
                if (k == 5)
                    b.faits += 12345; // l'hote saute
                for (const float x : b.jouer (auHasard (h), bruit (k == 3 ? 20.0f : 0.8f), 9000, 1 + (int) (h() % 700)))
                {
                    fini = fini && std::isfinite (x);
                    pire = std::max (pire, (double) std::abs (x));
                }
            }
        }
    verifier (fini && pire <= 1.0, "au hasard, a toutes les cadences : fini, jamais plus de 0 dB", pire);

    // La meme musique quelle que soit la taille des blocs.
    pire = 0.0;
    for (int essai = 0; essai < 10; ++essai)
    {
        const auto r = auHasard (h);
        Banc a, b;
        const auto x = a.jouer (r, bruit(), 96000, 64), y = b.jouer (r, bruit(), 96000, 1000);
        for (size_t i = 0; i < x.size(); ++i)
            pire = std::max (pire, (double) std::abs (x[i] - y[i]));
    }
    verifier (pire < 2.0e-3, "blocs de 64 ou de 1000 : le meme son", pire);
}

/** Chaque reglage saute d'un bout a l'autre sur un son grave et lisse : pas de marche. */
void testerLesClics()
{
    struct Saut { const char* nom; std::function<void (Reglages&, bool)> faire; };
    const Saut sauts[] = {
        { "hetre allume", [] (Reglages& r, bool b) { r.hetre.dose = b ? -0.8f : 0.0f; } },
        { "hetre d'un cote a l'autre", [] (Reglages& r, bool b) { r.hetre.dose = b ? -0.5f : 0.5f; } },
        { "hetre change de sorte", [] (Reglages& r, bool b) { r.hetre.dose = -0.6f; r.hetre.sorte = b ? Hetre::voyelle : Hetre::resonant; } },
        { "bouleau allume", [] (Reglages& r, bool b) { r.bouleau.dose = b ? 1.0f : 0.0f; r.bouleau.pente = 0.3f; } },
        { "ginkgo tenu et lache", [] (Reglages& r, bool b) { r.ginkgo.dose = b ? 1.0f : 0.0f; r.ginkgo.tenu = true; } },
        { "ginkgo change de duree", [] (Reglages& r, bool b) { r.ginkgo.dose = 1.0f; r.ginkgo.tenu = true; r.ginkgo.pas = b ? pCroche : pDouble; } },
        { "ginkgo change de sorte", [] (Reglages& r, bool b) { r.ginkgo.dose = 1.0f; r.ginkgo.sorte = b ? Ginkgo::gel : Ginkgo::grains; } },
        { "grave protege", [] (Reglages& r, bool b) { r.bouleau.dose = 0.0f; r.chene.dose = 0.3f; r.graveProtege = b; } },
        { "volume compense", [] (Reglages& r, bool b) { r.hetre.dose = -1.0f; r.volumeCompense = b; } },
        { "piste ou mix", [] (Reglages& r, bool b) { r.hetre.dose = -0.2f; r.morceauEntier = b; } },
    };
    for (const auto& s : sauts)
    {
        Banc b;
        Reglages r;
        double pire = 0.0;
        for (int k = 0; k < 24; ++k)
        {
            s.faire (r, k % 2 == 0);
            const int depart = (int) b.faits;
            const auto y = b.jouer (r, [depart] (int i) { return 0.3f * (float) std::sin (2.0 * pi * 110.0 * (i + depart) / sr); }, 9700);
            pire = std::max (pire, cassure (y, 0, 9700));
        }
        verifier (pire < 0.012, std::string ("sans clic : ") + s.nom, pire); // un saut net de 0,3 ferait 0,3
    }
}

void testerLesDosages()
{
    int ecoutes = 0, basses = 0, neufs = 0;
    for (const char* id : { "psychill", "full-on", "hitech", "tribe", "dub", "dub-techno", "house", "lofi", "trip-hop", "cloud", "classique", "metal" })
        for (int r = 0; r < 9; ++r)
        {
            const auto e = dosageHuit (id, static_cast<Role> (r)), vieux = dosage (id, static_cast<Role> (r));
            ecoutes += juce::exactlyEqual (e.saule.dose, vieux.saule.dose) && juce::exactlyEqual (e.sequoia.dose, vieux.sequoia.dose) ? 1 : 0;
            neufs += JeunesArbres::veut (e) ? 1 : 0;
            basses += r == 0 && JeunesArbres::veut (e) ? 1 : 0;
        }
    verifier (ecoutes == 12 * 9, "les doses de Humus ne bougent pas", ecoutes);
    verifier (neufs > 15 && basses == 0, "les jeunes arbres servent, jamais sur la basse", neufs);
}

void mesurerLaCharge()
{
    const auto part = [] (const char* nom, const Reglages& r) {
        Banc b;
        b.jouer (r, bruit(), 48000);
        std::vector<float> g (48000 * 10), d;
        const auto s = bruit();
        for (int i = 0; i < (int) g.size(); ++i)
            g[(size_t) i] = s (i);
        d = g;
        const auto debut = std::chrono::steady_clock::now();
        for (int i = 0; i < (int) g.size(); i += 256)
        {
            b.effets.regler (r);
            b.effets.transport (120.0, b.noiresA (48000 + i), true);
            b.effets.rendre (g.data() + i, d.data() + i, 256);
        }
        std::printf ("%-28s %.3f %% d'un coeur\n", nom, 10.0 * std::chrono::duration<double> (std::chrono::steady_clock::now() - debut).count());
    };
    Reglages r;
    part ("rien d'allume", r);
    r.erable.dose = 0.5f; part ("erable seul", r); r.erable.dose = 0.0f;
    r.hetre.dose = -0.5f; r.hetre.sorte = 1; part ("hetre seul", r); r.hetre.sorte = 2; part ("hetre voyelle seul", r); r.hetre.dose = 0.0f;
    r.bouleau.dose = 0.5f; part ("bouleau seul", r); r.bouleau.dose = 0.0f;
    r.ginkgo.dose = 0.5f; part ("ginkgo boucle seul", r); r.ginkgo.sorte = 1; part ("ginkgo grains seul", r); r.ginkgo.sorte = 2; part ("ginkgo gel seul", r); r.ginkgo.dose = 0.0f;
    r.chene.dose = r.tremble.dose = r.saule.dose = r.sequoia.dose = 0.5f; part ("les quatre premiers", r);
    r.erable.dose = r.bouleau.dose = r.ginkgo.dose = 0.5f; r.hetre.dose = -0.5f; part ("les huit", r);
    r.graveProtege = r.volumeCompense = true; part ("les huit, en mode Mix", r);
}
} // namespace

int main (int argc, char** argv)
{
    if (argc > 1 && std::string (argv[1]) == "charge")
    {
        mesurerLaCharge();
        return 0;
    }
    testerLaGreffe();
    testerLeHetre();
    testerLeBouleau();
    testerLeGinkgo();
    testerLeMix();
    testerLesClics();
    testerLesCoups();
    testerLesReprises();
    testerLaSolidite();
    testerLesDosages();
    std::printf (echecs == 0 ? "Tous les tests passent.\n" : "%d echec(s).\n", echecs);
    return echecs == 0 ? 0 : 1;
}
