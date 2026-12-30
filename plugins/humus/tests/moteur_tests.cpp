// Tests du moteur de son de Humus (C++ pur, sans JUCE). Lances par ctest : humus_moteur.
#include "moteur/Moteur.h"

#include <complex>
#include <cstdio>
#include <string>
#include <vector>

namespace
{
int echecs = 0;

void verifier (bool condition, const std::string& quoi, const std::string& detail = {})
{
    std::printf ("%s  %s%s%s\n", condition ? "ok   " : "ECHEC", quoi.c_str(), detail.empty() ? "" : " : ", detail.c_str());
    if (! condition)
        ++echecs;
}

std::string nombre (double v, const char* unite)
{
    char tampon[64];
    std::snprintf (tampon, sizeof (tampon), "%.1f %s", v, unite);
    return tampon;
}

double db (double v) { return 20.0 * std::log10 (std::max (v, 1.0e-12)); }

struct Son
{
    std::vector<float> g, d;
    void ajouter (humus::Moteur& m, int n)
    {
        const size_t avant = g.size();
        g.resize (avant + static_cast<size_t> (n));
        d.resize (avant + static_cast<size_t> (n));
        m.rendre (g.data() + avant, d.data() + avant, n);
    }
};

double efficace (const std::vector<float>& x, size_t debut, size_t fin)
{
    double somme = 0.0;
    for (size_t i = debut; i < fin && i < x.size(); ++i)
        somme += static_cast<double> (x[i]) * x[i];
    return std::sqrt (somme / static_cast<double> (std::max<size_t> (1, fin - debut)));
}

float sautMax (const std::vector<float>& x, size_t debut, size_t fin)
{
    float saut = 0.0f;
    for (size_t i = std::max<size_t> (1, debut); i < fin && i < x.size(); ++i)
        saut = std::max (saut, std::abs (x[i] - x[i - 1]));
    return saut;
}

/** Transformee de Fourier rapide, taille puissance de deux. */
void fourier (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; (j & bit) != 0; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap (a[i], a[j]);
    }
    for (size_t longueur = 2; longueur <= n; longueur <<= 1)
    {
        const std::complex<double> w = std::polar (1.0, -2.0 * humus::pi / static_cast<double> (longueur));
        for (size_t i = 0; i < n; i += longueur)
        {
            std::complex<double> wk = 1.0;
            for (size_t k = 0; k < longueur / 2; ++k, wk *= w)
            {
                const auto u = a[i + k], v = a[i + k + longueur / 2] * wk;
                a[i + k] = u + v;
                a[i + k + longueur / 2] = u - v;
            }
        }
    }
}

humus::Reglages ouvert()
{
    humus::Reglages r;
    r.geste = humus::Geste::tenu;
    r.filtre = humus::TypeFiltre::passeBas;
    r.coupure = 20000.0f;
    r.resonance = 0.0f;
    r.balayage = 0.0f;
    r.suivi = 0.0f;
    r.saturation = 0.0f;
    return r;
}

//==============================================================================
void testDemiBande()
{
    // Sinus a la frequence double (96 kHz) : la bande utile passe, ce qui replierait est rejete.
    const auto gain = [] (double frequence) {
        humus::DemiBande f;
        double somme = 0.0;
        for (int i = 0; i < 9600; ++i)
        {
            const auto a = static_cast<float> (std::sin (2.0 * humus::pi * frequence * (2 * i) / 96000.0));
            const auto b = static_cast<float> (std::sin (2.0 * humus::pi * frequence * (2 * i + 1) / 96000.0));
            const double y = f.traiter (a, b);
            if (i >= 4800)
                somme += y * y;
        }
        return db (std::sqrt (2.0 * somme / 4800.0));
    };
    double passeMin = 0.0, passeMax = 0.0, rejet = -200.0;
    for (const double f : { 50.0, 1000.0, 5000.0, 12000.0, 18000.0, 20000.0 })
    {
        passeMin = std::min (passeMin, gain (f));
        passeMax = std::max (passeMax, gain (f));
    }
    for (const double f : { 28000.0, 30000.0, 36000.0, 43000.0, 47000.0 })
        rejet = std::max (rejet, gain (f));
    verifier (passeMin > -0.1 && passeMax < 0.1, "demi-bande, bande utile intacte jusqu'a 20 kHz", nombre (passeMin, "dB au pire"));
    verifier (rejet < -90.0, "demi-bande, rejection au-dela de 28 kHz", nombre (rejet, "dB"));
}

void testSilenceEtBornes()
{
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler ({});
    Son s;
    s.ajouter (m, 4800);
    bool nul = true;
    for (const float v : s.g)
        nul = nul && v == 0.0f;
    verifier (nul, "sans note : silence exact");

    m.noteOn (40, 0.7f);
    s.ajouter (m, 4800);
    m.noteOff (40);
    s.ajouter (m, 48000);
    verifier (efficace (s.g, 4800, 9600) > 0.01, "une note sonne", nombre (db (efficace (s.g, 4800, 9600)), "dB efficaces"));
    nul = true;
    for (size_t i = s.g.size() - 24000; i < s.g.size(); ++i)
        nul = nul && s.g[i] == 0.0f && s.d[i] == 0.0f;
    verifier (nul && m.voixActives() == 0, "apres la note : silence exact, plus aucune voix");

    // Tout a fond, huit notes accentuees, aux trois frequences : borne et fini.
    for (const double fe : { 44100.0, 96000.0, 192000.0 })
        for (const auto filtre : { humus::TypeFiltre::echelle, humus::TypeFiltre::passeBande })
        {
            humus::Reglages r;
            r.role = humus::Role::libre;
            r.geste = humus::Geste::tenu;
            r.filtre = filtre;
            r.epaisseur = r.resonance = r.balayage = r.saturation = r.accent = r.suivi = 1.0f;
            r.forme = 0.7f;
            r.coupure = 3000.0f;
            humus::Moteur fort;
            fort.preparer (fe);
            fort.regler (r);
            for (int i = 0; i < 12; ++i)
                fort.noteOn (30 + 7 * i, 1.0f);
            Son t;
            t.ajouter (fort, static_cast<int> (fe));
            float crete = 0.0f;
            bool fini = true;
            for (size_t i = 0; i < t.g.size(); ++i)
            {
                fini = fini && std::isfinite (t.g[i]) && std::isfinite (t.d[i]);
                crete = std::max ({ crete, std::abs (t.g[i]), std::abs (t.d[i]) });
            }
            verifier (fini && crete <= 1.0f && crete > 0.05f && fort.voixActives() <= humus::nombreDeVoix,
                      "tout a fond a " + nombre (fe / 1000.0, "kHz") + (filtre == humus::TypeFiltre::echelle ? ", echelle" : ", passe-bande"),
                      "crete " + nombre (db (crete), "dBFS"));
        }
}

void testVolDeVoix()
{
    // Filtre ferme : le son est rond, un vol de voix sans fondu ferait un saut bien plus grand que le son lui-meme.
    humus::Reglages r;
    r.geste = humus::Geste::tenu;
    r.coupure = 250.0f;
    r.balayage = 0.0f;
    r.resonance = 0.0f;
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler (r);
    Son s;
    m.noteOn (36, 0.7f);
    s.ajouter (m, 9600);
    const float calme = sautMax (s.g, 4800, 9600);
    for (int i = 0; i < 20; ++i) // la meme note et d'autres, rejouees sans relacher, a des instants quelconques
    {
        m.noteOn (i % 3 == 0 ? 36 : 36 + i, 0.7f);
        s.ajouter (m, 1000 + 137 * i);
    }
    const float vole = sautMax (s.g, 9600, s.g.size());
    verifier (vole < 4.0f * calme, "vol de voix sans clic", "saut " + nombre (db (vole), "dB") + ", son tenu " + nombre (db (calme), "dB"));
    verifier (m.voixActives() <= 2, "role Basse : une seule voix, plus celle qui s'eteint");

    // Role Libre : treize notes tenues, jamais plus de voix que la reserve.
    r.role = humus::Role::libre;
    humus::Moteur accord;
    accord.preparer (48000.0);
    accord.regler (r);
    Son t;
    for (int i = 0; i < 13; ++i)
    {
        accord.noteOn (36 + 2 * i, 0.6f);
        t.ajouter (accord, 30);
    }
    t.ajouter (accord, 4800);
    verifier (accord.voixActives() == humus::notesEnAccord, "role Libre : huit notes au plus apres les fondus");
}

double frequenceMesuree (const std::vector<float>& x, size_t debut, size_t fin)
{
    int passages = 0;
    for (size_t i = debut + 1; i < fin; ++i)
        passages += (x[i - 1] < 0.0f && x[i] >= 0.0f) ? 1 : 0;
    return passages * 48000.0 / static_cast<double> (fin - debut);
}

void testGlisse()
{
    humus::Reglages r = ouvert();
    r.coupure = 400.0f; // presque un sinus : la frequence se compte aux passages par zero
    r.glisse = 0.1f;
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler (r);
    Son s;
    m.noteOn (45, 0.7f);
    s.ajouter (m, 9600);
    m.noteOn (57, 0.7f); // liee : la premiere est encore tenue
    verifier (m.voixActives() == 1, "note liee : pas de nouvelle voix, la note glisse");
    s.ajouter (m, 1200);
    const double enRoute = frequenceMesuree (s.g, 9600, 10800);
    s.ajouter (m, 24000);
    const double arrivee = frequenceMesuree (s.g, s.g.size() - 9600, s.g.size());
    verifier (enRoute > 115.0 && enRoute < 215.0, "glisse : en route entre les deux notes", nombre (enRoute, "Hz"));
    verifier (std::abs (arrivee - 220.0) < 2.0, "glisse : arrive sur la note", nombre (arrivee, "Hz"));
    m.noteOff (57);
    s.ajouter (m, 12000);
    verifier (std::abs (frequenceMesuree (s.g, s.g.size() - 4800, s.g.size()) - 110.0) < 2.0, "note relachee : retour a la note encore tenue");

    r.glisse = 0.0f;
    humus::Moteur sec;
    sec.preparer (48000.0);
    sec.regler (r);
    sec.noteOn (45, 0.7f);
    Son t;
    t.ajouter (sec, 4800);
    sec.noteOn (57, 0.7f);
    verifier (sec.voixActives() == 2, "glisse a zero : la note repart sur une voix neuve");
}

void testAccent()
{
    const auto niveau = [] (float accent, float velocite) {
        humus::Reglages r;
        r.geste = humus::Geste::tenu;
        r.accent = accent;
        humus::Moteur m;
        m.preparer (48000.0);
        m.regler (r);
        m.noteOn (40, velocite);
        Son s;
        s.ajouter (m, 9600);
        return db (efficace (s.g, 0, 9600));
    };
    const double ecartFort = niveau (1.0f, 110.0f / 127.0f) - niveau (1.0f, 99.0f / 127.0f);
    const double ecartNul = niveau (0.0f, 110.0f / 127.0f) - niveau (0.0f, 99.0f / 127.0f);
    verifier (ecartFort > 2.5, "accent a fond : la note accentuee sort plus fort", nombre (ecartFort, "dB"));
    verifier (ecartNul < 1.5, "accent a zero : il ne reste que la velocite", nombre (ecartNul, "dB"));
}

void testRepliement()
{
    // Dent de scie aigue (note 111, 4978 Hz), filtre ouvert : tout ce qui n'est pas un harmonique est du repliement.
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler (ouvert());
    m.noteOn (111, 0.7f);
    Son s;
    s.ajouter (m, 4800 + 32768);
    const size_t n = 32768;
    std::vector<std::complex<double>> spectre (n);
    for (size_t i = 0; i < n; ++i)
        spectre[i] = s.g[4800 + i] * (0.5 - 0.5 * std::cos (2.0 * humus::pi * static_cast<double> (i) / static_cast<double> (n)));
    fourier (spectre);
    const double f0 = humus::frequenceDeHauteur (111.0), parCase = 48000.0 / static_cast<double> (n);
    double fondamentale = 0.0, parasite = 0.0;
    for (size_t k = 8; k < n / 2; ++k)
    {
        const double f = static_cast<double> (k) * parCase, v = std::abs (spectre[k]);
        const double ecart = std::abs (f - f0 * std::round (f / f0));
        if (ecart < 40.0 * parCase)
            fondamentale = std::max (fondamentale, std::round (f / f0) == 1.0 ? v : 0.0);
        else
            parasite = std::max (parasite, v);
    }
    const double niveau = db (parasite / fondamentale);
    verifier (niveau < -70.0, "repliement d'une dent de scie a 5 kHz", nombre (niveau, "dB sous la fondamentale"));
}

void testGraveAuCentre()
{
    // Role Basse, epaisseur a fond : les cotes existent, mais pas dans le grave.
    humus::Reglages r = ouvert();
    r.epaisseur = 1.0f;
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler (r);
    m.noteOn (28, 0.7f); // mi 1, 41 Hz
    Son s;
    s.ajouter (m, 48000);
    // Passe-bas deux poles a 90 Hz sur le milieu et sur les cotes.
    double bm1 = 0, bm2 = 0, bs1 = 0, bs2 = 0, em = 0, es = 0, eCotes = 0;
    const double c = 1.0 - std::exp (-2.0 * humus::pi * 90.0 / 48000.0);
    for (size_t i = 4800; i < s.g.size(); ++i)
    {
        const double milieu = 0.5 * (s.g[i] + s.d[i]), cote = 0.5 * (s.g[i] - s.d[i]);
        bm1 += (milieu - bm1) * c;
        bm2 += (bm1 - bm2) * c;
        bs1 += (cote - bs1) * c;
        bs2 += (bs1 - bs2) * c;
        em += bm2 * bm2;
        es += bs2 * bs2;
        eCotes += cote * cote;
    }
    verifier (eCotes > 1.0e-3 * 43200.0 * 0.01, "epaisseur : le son est stereo");
    verifier (10.0 * std::log10 (es / em) < -18.0, "role Basse : le grave reste au centre", nombre (10.0 * std::log10 (es / em), "dB de cotes sous 90 Hz"));
}

void testAutomation()
{
    // Chaque reglage continu saute d'un bout a l'autre pendant une note tenue : pas de saut plus grand que ce que
    // le son fait deja quand le reglage est tenu a un bout ou a l'autre.
    struct Cas { const char* nom; float humus::Reglages::* champ; float bas, haut; };
    const Cas cas[] = { { "forme", &humus::Reglages::forme, 0.0f, 1.0f },
                        { "epaisseur", &humus::Reglages::epaisseur, 0.0f, 1.0f },
                        { "coupure", &humus::Reglages::coupure, 60.0f, 6000.0f },
                        { "resonance", &humus::Reglages::resonance, 0.0f, 1.0f },
                        { "balayage", &humus::Reglages::balayage, 0.0f, 1.0f },
                        { "saturation", &humus::Reglages::saturation, 0.0f, 1.0f },
                        { "suivi", &humus::Reglages::suivi, 0.0f, 1.0f } };
    for (const auto& c : cas)
    {
        const auto rendu = [&c] (int mode) { // 0 : saute, 1 : tenu en bas, 2 : tenu en haut
            humus::Reglages r;
            r.geste = humus::Geste::souffle;
            r.coupure = 250.0f;
            r.*(c.champ) = mode == 2 ? c.haut : c.bas;
            humus::Moteur m;
            m.preparer (48000.0);
            m.regler (r);
            m.noteOn (40, 0.7f);
            Son s;
            for (int bloc = 0; bloc < 150; ++bloc)
            {
                if (mode == 0)
                    r.*(c.champ) = (bloc / 30) % 2 == 1 ? c.haut : c.bas;
                m.regler (r);
                s.ajouter (m, 256);
            }
            return sautMax (s.g, 4800, s.g.size());
        };
        const float saute = rendu (0), tenu = std::max ({ rendu (1), rendu (2), 1.0e-4f });
        verifier (saute < 1.5f * tenu, std::string ("automation sans clic : ") + c.nom,
                  "saut " + nombre (db (saute), "dB") + ", tenu " + nombre (db (tenu), "dB"));
    }
}

void testRelecture()
{
    // Passage du role Libre au role Basse pendant que l'accord s'eteint : la note de basse doit se relacher.
    humus::Reglages r;
    r.role = humus::Role::libre;
    r.geste = humus::Geste::frotte;
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler (r);
    Son s;
    for (const int n : { 48, 52, 55 })
        m.noteOn (n, 0.7f);
    s.ajouter (m, 4800);
    for (const int n : { 48, 52, 55 })
        m.noteOff (n);
    r.role = humus::Role::basse;
    m.regler (r);
    m.noteOn (36, 0.7f);
    s.ajouter (m, 4800);
    m.noteOff (36);
    s.ajouter (m, 480000);
    verifier (m.voixActives() == 0, "changement de role pendant un accord : aucune note coincee");

    // La meme instance preparee a une autre frequence garde les memes durees.
    const auto relachement = [] (bool dejaPreparee) {
        humus::Reglages f;
        f.geste = humus::Geste::frotte;
        humus::Moteur moteur;
        if (dejaPreparee)
        {
            moteur.preparer (44100.0);
            moteur.regler (f);
        }
        moteur.preparer (192000.0);
        moteur.regler (f);
        moteur.noteOn (40, 0.7f);
        Son t;
        t.ajouter (moteur, 192000);
        moteur.noteOff (40);
        int n = 0;
        for (; moteur.voixActives() > 0 && n < 400; ++n)
            t.ajouter (moteur, 960);
        return n * 5; // millisecondes
    };
    const int neuve = relachement (false), reprise = relachement (true);
    verifier (neuve == reprise && neuve > 100, "changement de frequence : memes durees d'enveloppe",
              nombre (neuve, "ms") + " et " + nombre (reprise, "ms"));
}

void testDeterminisme()
{
    const auto rendu = [] (int bloc) {
        humus::Reglages r;
        r.epaisseur = 0.5f;
        r.phaseZero = false;
        humus::Moteur m;
        m.preparer (48000.0);
        m.regler (r);
        Son s;
        for (int position = 0; position < 24000; position += bloc)
        {
            if (position == 0)
                m.noteOn (33, 0.8f);
            if (position == 9600)
                m.noteOn (45, 0.9f);
            m.regler (r);
            s.ajouter (m, bloc);
        }
        return s;
    };
    const auto a = rendu (480), b = rendu (480), c = rendu (32);
    bool memes = true, memesBlocs = true;
    for (size_t i = 0; i < a.g.size(); ++i)
    {
        memes = memes && a.g[i] == b.g[i] && a.d[i] == b.d[i];
        memesBlocs = memesBlocs && a.g[i] == c.g[i];
    }
    verifier (memes, "deux rendus identiques au bit pres (phases libres semees)");
    verifier (memesBlocs, "meme son quelle que soit la taille de bloc");
}
} // namespace

int main()
{
    testDemiBande();
    testSilenceEtBornes();
    testVolDeVoix();
    testGlisse();
    testAccent();
    testRepliement();
    testGraveAuCentre();
    testAutomation();
    testRelecture();
    testDeterminisme();
    std::printf ("%s\n", echecs == 0 ? "tout passe" : "des tests echouent");
    return echecs == 0 ? 0 : 1;
}
