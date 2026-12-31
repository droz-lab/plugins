// Tests du moteur de son de Humus (C++ pur, sans JUCE). Lances par ctest : humus_moteur.
#include "moteur/Moteur.h"

#include <complex>
#include <cstdio>
#include <functional>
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
    r.f1.type = humus::TypeFiltre::passeBas;
    r.f1.coupure = 20000.0f;
    r.f1.resonance = 0.0f;
    r.f1.balayage = 0.0f;
    r.f1.suivi = 0.0f;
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
            r.f1.type = filtre;
            r.a.epaisseur = r.f1.resonance = r.f1.balayage = r.saturation = r.accent = r.f1.suivi = 1.0f;
            r.a.forme = 0.7f;
            r.f1.coupure = 3000.0f;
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
    r.f1.coupure = 250.0f;
    r.f1.balayage = 0.0f;
    r.f1.resonance = 0.0f;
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
    r.f1.coupure = 400.0f; // presque un sinus : la frequence se compte aux passages par zero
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

/** Niveau de la plus forte raie audible (sous 20 kHz) qui n'est pas un harmonique de la note, sous la
    fondamentale : le repliement. Au-dessus de 20 kHz, le demi-bande laisse passer un reste, inaudible. */
double repliementDe (const humus::Reglages& r, int note)
{
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler (r);
    m.noteOn (note, 0.7f);
    Son s;
    s.ajouter (m, 4800 + 32768);
    const size_t n = 32768;
    std::vector<std::complex<double>> spectre (n);
    for (size_t i = 0; i < n; ++i)
        spectre[i] = s.g[4800 + i] * (0.5 - 0.5 * std::cos (2.0 * humus::pi * static_cast<double> (i) / static_cast<double> (n)));
    fourier (spectre);
    const double f0 = humus::frequenceDeHauteur (note), parCase = 48000.0 / static_cast<double> (n);
    double fondamentale = 0.0, parasite = 0.0;
    for (size_t k = 8; static_cast<double> (k) * parCase < 20000.0; ++k)
    {
        const double f = static_cast<double> (k) * parCase, v = std::abs (spectre[k]);
        const double ecart = std::abs (f - f0 * std::round (f / f0));
        if (ecart < 40.0 * parCase)
            fondamentale = std::max (fondamentale, std::round (f / f0) == 1.0 ? v : 0.0);
        else
            parasite = std::max (parasite, v);
    }
    return db (parasite / fondamentale);
}

void testRepliement()
{
    // Note aigue (111, 4978 Hz), filtre ouvert : tout ce qui n'est pas un harmonique est du repliement.
    const double scie = repliementDe (ouvert(), 111);
    verifier (scie < -70.0, "repliement d'une dent de scie a 5 kHz", nombre (scie, "dB sous la fondamentale"));
    struct Cas { const char* nom; int moteur; float forme; };
    for (const Cas c : { Cas { "table Harmoniques pleine", 1, 1.0f }, Cas { "table Voyelles", 2, 0.4f },
                         Cas { "table Resonance", 3, 0.9f }, Cas { "table Creuse", 4, 0.1f }, Cas { "FM douce a fond", 5, 1.0f },
                         Cas { "FM creuse a fond", 6, 1.0f } })
    {
        auto r = ouvert();
        r.a.moteur = c.moteur;
        r.a.forme = c.forme;
        for (const int note : { 111, 96, 84, 72 })
        {
            const double niveau = repliementDe (r, note);
            verifier (niveau < -70.0, std::string ("repliement, ") + c.nom + ", note " + std::to_string (note), nombre (niveau, "dB sous la fondamentale"));
        }
    }
}

void testGraveAuCentre()
{
    // Role Basse, epaisseur a fond : les cotes existent, mais pas dans le grave.
    humus::Reglages r = ouvert();
    r.a.epaisseur = 1.0f;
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

/** Part de l'energie d'un son au-dessus d'une frequence (un pole, a 48 kHz) : dit si le son est clair ou sourd. */
double partAigue (const std::vector<float>& x, size_t debut, size_t fin, double frequence)
{
    const double part = 1.0 - std::exp (-2.0 * humus::pi * frequence / 48000.0);
    double bas = 0.0, haut = 0.0, tout = 0.0;
    for (size_t i = debut; i < fin && i < x.size(); ++i)
    {
        bas += (x[i] - bas) * part;
        haut += (x[i] - bas) * (x[i] - bas);
        tout += static_cast<double> (x[i]) * x[i];
    }
    return haut / std::max (tout, 1.0e-20);
}

/** Niveau d'une frequence dans un son (correlation sur la fenetre, a 48 kHz). */
double niveauA (const std::vector<float>& x, size_t debut, size_t fin, double frequence)
{
    std::complex<double> somme = 0.0;
    for (size_t i = debut; i < fin && i < x.size(); ++i)
    {
        const double fenetre = 0.5 - 0.5 * std::cos (2.0 * humus::pi * static_cast<double> (i - debut) / static_cast<double> (fin - debut));
        somme += static_cast<double> (x[i]) * fenetre * std::polar (1.0, -2.0 * humus::pi * frequence * static_cast<double> (i) / 48000.0);
    }
    return 4.0 * std::abs (somme) / static_cast<double> (fin - debut);
}

Son jouerNote (const humus::Reglages& r, int note, int echantillons, void (*avant) (humus::Moteur&) = nullptr)
{
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler (r);
    if (avant != nullptr)
        avant (m);
    m.noteOn (note, 0.7f);
    Son s;
    s.ajouter (m, echantillons);
    return s;
}

void testMoteurs()
{
    // Chaque moteur sonne, reste borne, part sans clic et revient au silence exact.
    static const char* noms[humus::nombreDeMoteurs] = { "analogique", "table Harmoniques", "table Voyelles", "table Resonance",
                                                        "table Creuse", "FM douce", "FM creuse", "FM cloche" };
    for (int moteur = 0; moteur < humus::nombreDeMoteurs; ++moteur)
        for (const float epaisseur : { 0.0f, 0.6f })
        {
            auto r = ouvert();
            r.a.moteur = moteur;
            r.a.forme = 0.6f;
            r.a.epaisseur = epaisseur;
            humus::Moteur m;
            m.preparer (48000.0);
            m.regler (r);
            m.noteOn (57, 0.7f);
            Son s;
            s.ajouter (m, 24000);
            const double niveau = db (efficace (s.g, 4800, 24000));
            float crete = 0.0f;
            bool fini = true;
            for (const float v : s.g)
            {
                crete = std::max (crete, std::abs (v));
                fini = fini && std::isfinite (v);
            }
            m.noteOff (57);
            s.ajouter (m, 24000);
            bool nul = m.voixActives() == 0;
            for (size_t i = s.g.size() - 4800; i < s.g.size(); ++i)
                nul = nul && s.g[i] == 0.0f && s.d[i] == 0.0f;
            verifier (fini && niveau > -26.0 && niveau < -6.0 && crete <= 1.0f && nul,
                      std::string ("moteur ") + noms[moteur] + (epaisseur > 0.0f ? ", epais" : "") + " : sonne, borne, silence apres",
                      nombre (niveau, "dB efficaces"));
        }

    // La table suit Forme : Harmoniques a zero est un son pur, a fond une dent de scie pleine.
    auto r = ouvert();
    r.a.moteur = 1;
    const auto sourd = jouerNote (r, 45, 24000);
    r.a.forme = 1.0f;
    const auto clair = jouerNote (r, 45, 24000);
    const double h5Sourd = niveauA (sourd.g, 4800, 24000, 550.0), h5Clair = niveauA (clair.g, 4800, 24000, 550.0);
    verifier (h5Sourd < 0.002 && h5Clair > 0.02, "table Harmoniques : Forme va du son pur au son plein",
              nombre (db (h5Clair / std::max (h5Sourd, 1.0e-9)), "dB sur l'harmonique 5"));
    // La FM suit Forme de la meme facon.
    r.a.moteur = 5;
    r.a.forme = 0.0f;
    const auto pur = jouerNote (r, 45, 24000);
    r.a.forme = 1.0f;
    const auto riche = jouerNote (r, 45, 24000);
    const double h5Pur = niveauA (pur.g, 4800, 24000, 550.0), h5Riche = niveauA (riche.g, 4800, 24000, 550.0);
    verifier (h5Pur < 0.002 && h5Riche > 0.02, "FM : Forme va du son pur au son riche",
              nombre (db (h5Riche / std::max (h5Pur, 1.0e-9)), "dB sur l'harmonique 5"));
}

void testSources()
{
    // Couche B eteinte : au bit pres le son de la couche A seule, quels que soient ses autres reglages.
    auto r = ouvert();
    const auto seule = jouerNote (r, 45, 12000);
    r.b.moteur = 6;
    r.b.forme = 0.8f;
    r.b.accord = 7.0f;
    const auto eteinte = jouerNote (r, 45, 12000);
    verifier (seule.g == eteinte.g && seule.d == eteinte.d, "couche B a zero : rien ne change");

    // Couche B a la quinte : les deux hauteurs sont la.
    r.b.niveau = 1.0f;
    r.b.moteur = 1; // table Harmoniques a zero : un son pur
    r.b.forme = 0.0f;
    const auto quinte = jouerNote (r, 45, 24000);
    const double la = niveauA (quinte.g, 4800, 24000, 110.0), mi = niveauA (quinte.g, 4800, 24000, 110.0 * std::exp2 (7.0 / 12.0));
    verifier (la > 0.02 && mi > 0.02, "couche B a la quinte : les deux notes sonnent", nombre (db (mi / la), "dB entre les deux"));

    // Grave : une octave ou deux sous la note, au centre.
    r = ouvert();
    r.a.niveau = 0.0f;
    r.grave = 1.0f;
    const auto uneOctave = jouerNote (r, 57, 24000);
    r.graveOctaves = 2;
    const auto deuxOctaves = jouerNote (r, 57, 24000);
    verifier (niveauA (uneOctave.g, 4800, 24000, 110.0) > 0.1 && niveauA (uneOctave.g, 4800, 24000, 55.0) < 0.001
                  && niveauA (deuxOctaves.g, 4800, 24000, 55.0) > 0.1 && uneOctave.g == uneOctave.d,
              "grave : une ou deux octaves sous la note, au centre");

    // Bruit : pas de hauteur, large, et la couleur le fait passer de sombre a clair. Seme : deux rendus identiques.
    r.grave = 0.0f;
    r.bruit = 1.0f;
    r.bruitCouleur = 0.0f;
    const auto sombre = jouerNote (r, 57, 24000);
    r.bruitCouleur = 1.0f;
    const auto clair = jouerNote (r, 57, 24000), encore = jouerNote (r, 57, 24000);
    verifier (efficace (sombre.g, 4800, 24000) > 0.01 && efficace (clair.g, 4800, 24000) > 0.01 && sombre.g != sombre.d
                  && partAigue (sombre.g, 4800, 24000, 3000.0) < 0.25 && partAigue (clair.g, 4800, 24000, 3000.0) > 0.5 && clair.g == encore.g,
              "bruit : large, de sombre a clair, identique d'un rendu a l'autre",
              nombre (100.0 * partAigue (sombre.g, 4800, 24000, 3000.0), "% d'aigu") + " puis " + nombre (100.0 * partAigue (clair.g, 4800, 24000, 3000.0), "%"));

    // Tout a zero : silence.
    r.bruit = 0.0f;
    const auto rien = jouerNote (r, 57, 4800);
    verifier (efficace (rien.g, 0, 4800) == 0.0, "toutes les sources a zero : silence");
}

void testRoutage()
{
    // Deux couches reconnaissables : A grave (note), B un son pur trois octaves au-dessus.
    auto r = ouvert();
    r.a.moteur = 1;
    r.b.moteur = 1;
    r.b.niveau = 1.0f;
    r.b.octave = 2;
    r.b.accord = 12.0f;
    r.f2 = { humus::TypeFiltre::passeBas, 150.0f, 0.0f, 0.0f, 0.0f }; // le filtre 2 ne laisse passer que le bas
    const double fA = 110.0, fB = 880.0;
    const auto mesurer = [&] (humus::Routage routage, double& a, double& b) {
        r.routage = routage;
        const auto s = jouerNote (r, 45, 24000);
        a = niveauA (s.g, 4800, 24000, fA);
        b = niveauA (s.g, 4800, 24000, fB);
    };
    double aSeul, bSeul, aSerie, bSerie, aPara, bPara, aSepare, bSepare;
    mesurer (humus::Routage::seul, aSeul, bSeul);
    mesurer (humus::Routage::serie, aSerie, bSerie);
    mesurer (humus::Routage::parallele, aPara, bPara);
    mesurer (humus::Routage::separes, aSepare, bSepare);
    verifier (db (bSeul / aSeul) > -6.0, "filtre 1 seul : le filtre 2 ne compte pas", nombre (db (bSeul / aSeul), "dB entre B et A"));
    verifier (db (bSerie / bSeul) < -25.0 && db (aSerie / aSeul) > -6.0, "en serie : le filtre 2 retire l'aigu", nombre (db (bSerie / bSeul), "dB sur B"));
    verifier (db (bPara / bSeul) > -6.0 && db (bPara / bSeul) < -1.0 && db (aPara / aSeul) > -1.0,
              "en parallele : l'aigu passe par le filtre 1, le grave par les deux", nombre (db (bPara / bSeul), "dB sur B"));
    verifier (db (bSepare / bSeul) < -25.0 && db (aSepare / aSeul) > -1.0, "separes : la couche B ne passe que par le filtre 2",
              nombre (db (bSepare / bSeul), "dB sur B"));
}

void testRoles()
{
    // Melodie : une note a la fois, comme la Basse. Nappe : huit notes.
    auto r = ouvert();
    r.role = humus::Role::melodie;
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler (r);
    Son s;
    for (const int note : { 60, 64, 67 })
    {
        m.noteOn (note, 0.7f);
        s.ajouter (m, 2400);
    }
    verifier (m.voixActives() == 1, "role Melodie : une seule note a la fois");
    r.role = humus::Role::nappe;
    m.regler (r);
    s.ajouter (m, 4800);
    for (int note = 48; note < 60; ++note)
    {
        m.noteOn (note, 0.7f);
        s.ajouter (m, 600);
    }
    verifier (m.voixActives() == humus::notesEnAccord, "role Nappe : huit notes en accord");

    // Melodie et Nappe laissent le bas a la basse : un mi grave (41 Hz) y perd au moins 12 dB, pas un la medium.
    const auto niveauDe = [] (humus::Role role, int note) {
        auto reglages = ouvert();
        reglages.role = role;
        reglages.a.moteur = 1; // son pur
        return efficace (jouerNote (reglages, note, 24000).g, 9600, 24000);
    };
    const double bas = db (niveauDe (humus::Role::nappe, 28) / niveauDe (humus::Role::libre, 28));
    const double medium = db (niveauDe (humus::Role::melodie, 69) / niveauDe (humus::Role::libre, 69));
    verifier (bas < -12.0 && medium > -1.0, "roles Melodie et Nappe : le bas est laisse a la basse", nombre (bas, "dB a 41 Hz") + ", " + nombre (medium, "dB a 440 Hz"));
}

void testMacros()
{
    auto r = ouvert();
    r.a.epaisseur = 0.5f;
    const auto reference = jouerNote (r, 45, 24000);
    const double niveau = efficace (reference.g, 9600, 24000);

    // Les messages de Compost a 127 : le son du potard seul, au bit pres.
    const auto repos = jouerNote (r, 45, 24000, [] (humus::Moteur& m) { for (const int cc : { 1, 11, 74, 71, 7 }) m.controleur (cc, 127); });
    verifier (reference.g == repos.g, "messages a 127 : le son des potards seuls");

    // CC 11 et CC 7 : le niveau. A zero, silence.
    const auto demi = jouerNote (r, 45, 24000, [] (humus::Moteur& m) { m.controleur (7, 64); });
    const auto muet = jouerNote (r, 45, 24000, [] (humus::Moteur& m) { m.controleur (11, 0); });
    const double ecart = db (efficace (demi.g, 9600, 24000) / niveau);
    verifier (ecart < -11.0 && ecart > -13.0 && efficace (muet.g, 12000, 24000) < 1.0e-6, "CC 7 a 64 : -12 dB ; CC 11 a zero : silence", nombre (ecart, "dB"));

    // CC 74 (Eclat) referme le filtre, et CC 121 remet tout au repos.
    r.f1.coupure = 4000.0f;
    const auto ouvertSon = jouerNote (r, 45, 24000);
    const auto ferme = jouerNote (r, 45, 24000, [] (humus::Moteur& m) { m.controleur (74, 20); });
    const auto remis = jouerNote (r, 45, 24000, [] (humus::Moteur& m) { m.controleur (74, 20); m.controleur (1, 3); m.controleur (121, 0); });
    verifier (partAigue (ferme.g, 9600, 24000, 1500.0) < 0.25 * partAigue (ouvertSon.g, 9600, 24000, 1500.0) && remis.g == ouvertSon.g,
              "CC 74 referme le filtre, CC 121 remet les messages au repos");

    // Potard et message se multiplient : Souffle a 50 % et CC 11 a 64 = Souffle a 25 %.
    auto moitie = r, quart = r;
    moitie.souffle = 0.5f;
    quart.souffle = 0.5f * 64.0f / 127.0f;
    const auto produit = jouerNote (moitie, 45, 24000, [] (humus::Moteur& m) { m.controleur (11, 64); });
    const auto direct = jouerNote (quart, 45, 24000);
    verifier (std::abs (db (efficace (produit.g, 9600, 24000) / efficace (direct.g, 9600, 24000))) < 0.1, "potard et message se multiplient");

    // Energie : a zero le son sort plus bas. Espace : a zero tout est au centre, a fond plus large.
    auto doux = r;
    doux.energie = 0.0f;
    const double plusBas = db (efficace (jouerNote (doux, 45, 24000).g, 9600, 24000) / efficace (ouvertSon.g, 9600, 24000));
    auto centre = r, large = r;
    centre.espace = 0.0f;
    large.espace = 1.0f;
    const auto sCentre = jouerNote (centre, 45, 24000), sLarge = jouerNote (large, 45, 24000);
    const auto cotes = [] (const Son& s) {
        double somme = 0.0;
        for (size_t i = 9600; i < s.g.size(); ++i)
            somme += static_cast<double> (s.g[i] - s.d[i]) * (s.g[i] - s.d[i]);
        return std::sqrt (somme);
    };
    verifier (plusBas < -9.0 && plusBas > -14.0 && cotes (sCentre) == 0.0 && cotes (sLarge) > 1.5 * cotes (ouvertSon),
              "Energie a zero : plus bas ; Espace : du centre au large", nombre (plusBas, "dB"));

    // Timbre et Epaisseur agissent comme les reglages des couches.
    auto parMacro = ouvert(), parCouche = ouvert();
    parMacro.a.moteur = parCouche.a.moteur = 2;
    parMacro.a.forme = 0.3f;
    parMacro.timbre = 0.7f;
    parMacro.epaisseur = 0.4f;
    parCouche.a.forme = 0.5f;
    parCouche.a.epaisseur = 0.4f;
    verifier (jouerNote (parMacro, 45, 12000).g == jouerNote (parCouche, 45, 12000).g, "Timbre et Epaisseur : comme Forme et Epaisseur des couches");

    // Mouvement : le son bouge (deux moments differents n'ont plus le meme timbre), et reste identique d'un rendu a l'autre.
    auto bouge = ouvert();
    bouge.a.moteur = 2;
    bouge.a.forme = 0.5f;
    bouge.mouvement = 1.0f;
    const auto s1 = jouerNote (bouge, 45, 144000), s2 = jouerNote (bouge, 45, 144000);
    const double avant = partAigue (s1.g, 9600, 33600, 1500.0), apres = partAigue (s1.g, 110000, 134000, 1500.0);
    verifier (std::abs (db (avant / apres)) > 1.0 && s1.g == s2.g, "Mouvement : le timbre ondule, rendu identique", nombre (std::abs (db (avant / apres)), "dB d'ecart"));
}

void testMolette()
{
    auto r = ouvert();
    r.a.moteur = 1; // son pur
    const auto mesurer = [&r] (void (*avant) (humus::Moteur&)) {
        const auto s = jouerNote (r, 57, 24000, avant);
        return frequenceMesuree (s.g, 9600, 24000);
    };
    const double haut = mesurer ([] (humus::Moteur& m) { m.hauteurMolette (1.0f); });
    const double octave = mesurer ([] (humus::Moteur& m) { m.controleur (101, 0); m.controleur (100, 0); m.controleur (6, 12); m.hauteurMolette (-1.0f); });
    const double ignore = mesurer ([] (humus::Moteur& m) { m.controleur (101, 0); m.controleur (100, 1); m.controleur (6, 12); m.hauteurMolette (1.0f); });
    verifier (std::abs (haut - 220.0 * std::exp2 (2.0 / 12.0)) < 1.0 && std::abs (octave - 110.0) < 1.0 && std::abs (ignore - haut) < 1.0,
              "molette : deux demi-tons par defaut, etendue reglee par RPN 0 seulement", nombre (haut, "Hz") + ", " + nombre (octave, "Hz"));
}

/** Un son sans aucun lien, Mouvement a fond : la base des tests du mouvement. */
humus::Reglages sansLien()
{
    auto r = ouvert();
    r.liens = {};
    r.mouvement = 1.0f;
    return r;
}

/** Joue une note tenue, la position de l'hote donnee a chaque bloc comme le fait le plugin. `noiresDe` : position en
    noires a un echantillon donne, negative = hote a l'arret. */
Son jouerCale (const humus::Reglages& r, int note, int total, int bloc, double bpm, const std::function<double (int)>& noiresDe,
               std::vector<float>* valeurs = nullptr)
{
    humus::Moteur m;
    m.preparer (48000.0);
    m.regler (r);
    m.noteOn (note, 0.7f);
    Son s;
    for (int n = 0; n < total; n += bloc)
    {
        const double noires = noiresDe (n);
        m.transport (bpm, std::max (0.0, noires), noires >= 0.0);
        m.regler (r);
        s.ajouter (m, std::min (bloc, total - n));
        if (valeurs != nullptr)
            valeurs->push_back (m.valeurSource (humus::sOnde1));
    }
    return s;
}

void testMouvement()
{
    const double bpm = 138.0;
    const auto enLecture = [bpm] (int n) { return n / 48000.0 * bpm / 60.0; };

    // Les valeurs de note : dans l'ordre annonce, et toutes au-dessus de zero.
    verifier (humus::noiresParTour (0) == 32.0 && humus::noiresParTour (3) == 4.0 && humus::noiresParTour (9) == 0.5
                  && std::abs (humus::noiresParTour (13) * 6.0 - 1.0) < 1.0e-12 && humus::noiresParTour (14) == 0.125,
              "durees d'un tour : huit mesures, une mesure, croche, triolet, triple croche");

    // Les cinq formes restent entre -1 et 1 ; Hasard et Derive changent d'un tour a l'autre, et se refont a l'identique.
    bool bornes = true;
    for (int f = 0; f < 5; ++f)
        for (int i = 0; i < 4000; ++i)
        {
            const float v = humus::Moteur::formeDOnde (static_cast<humus::FormeOnde> (f), (i % 100) / 100.0, i / 100 - 20, i % 3);
            bornes = bornes && std::isfinite (v) && std::abs (v) <= 1.0f;
        }
    const auto tire = [] (int tour, int onde) { return humus::Moteur::formeDOnde (humus::FormeOnde::hasard, 0.3, tour, onde); };
    const float finDeTour = humus::Moteur::formeDOnde (humus::FormeOnde::derive, 0.999999, 4, 1);
    verifier (bornes && tire (3, 0) == tire (3, 0) && tire (3, 0) != tire (4, 0) && tire (3, 0) != tire (3, 1)
                  && std::abs (finDeTour - tire (5, 1)) < 1.0e-3f,
              "formes d'Onde : bornees, tirage seme, la Derive rejoint la valeur suivante");

    // Calee au tempo : en lecture, l'Onde vaut ce que dit la position du morceau.
    auto r = sansLien();
    r.ondes[0] = { humus::FormeOnde::sinus, true, 6, 1.0f, false }; // une noire
    r.liens[0] = { humus::sOnde1, humus::cCoupure1, 0.3f };
    r.f1.coupure = 800.0f;
    std::vector<float> valeurs;
    jouerCale (r, 45, 96000, 64, bpm, enLecture, &valeurs);
    double pire = 0.0;
    for (size_t i = 100; i < valeurs.size(); ++i)
    {
        // La sortie adoucie sur 2 ms suit avec 2 ms de retard.
        const double noires = ((static_cast<double> (i) + 1.0) * 64.0 / 48000.0 - 0.002) * bpm / 60.0;
        pire = std::max (pire, std::abs (std::sin (2.0 * humus::pi * noires) - valeurs[i]));
    }
    verifier (pire < 0.02, "Onde calee : elle suit la position du morceau", nombre (100.0 * pire, "% d'ecart au pire"));

    // Le meme son quelle que soit la taille du bloc.
    r.ondes[0].forme = humus::FormeOnde::carre;
    const auto petits = jouerCale (r, 45, 65536, 32, bpm, enLecture), grands = jouerCale (r, 45, 65536, 1024, bpm, enLecture);
    float ecart = 0.0f;
    for (size_t i = 0; i < petits.g.size(); ++i)
        ecart = std::max (ecart, std::abs (petits.g[i] - grands.g[i]));
    verifier (ecart < 1.0e-4f, "Onde calee : meme son en blocs de 32 et de 1024", nombre (db (ecart), "dB d'ecart au pire"));

    // Un saut de position recale l'Onde (boucle de deux noires et quart), sans clic.
    r.ondes[0].forme = humus::FormeOnde::rampe;
    const auto boucle = [&enLecture] (int n) { return std::fmod (enLecture (n), 2.25); };
    std::vector<float> enBoucle;
    const auto saute = jouerCale (r, 45, 96000, 64, bpm, boucle, &enBoucle);
    const int juste = static_cast<int> (std::ceil (2.25 * 60.0 / bpm * 48000.0 / 64.0)) + 12; // 16 ms apres le saut
    const double attendu = 2.0 * std::fmod (std::fmod ((juste + 1) * 64.0 / 48000.0 * bpm / 60.0, 2.25), 1.0) - 1.0;
    const auto droit = jouerCale (r, 45, 96000, 64, bpm, enLecture);
    verifier (std::abs (enBoucle[static_cast<size_t> (juste)] - attendu) < 0.03
                  && sautMax (saute.g, 4800, 96000) < 1.5f * sautMax (droit.g, 4800, 96000),
              "boucle de l'hote : l'Onde se recale, sans clic");

    // A l'arret : elle tourne seule au tempo. Une noire a 120 : deux tours par seconde.
    r.ondes[0].forme = humus::FormeOnde::sinus;
    valeurs.clear();
    jouerCale (r, 45, 96000, 64, 120.0, [] (int) { return -1.0; }, &valeurs);
    int montees = 0;
    for (size_t i = 1; i < valeurs.size(); ++i)
        montees += valeurs[i - 1] < 0.0f && valeurs[i] >= 0.0f ? 1 : 0;
    verifier (montees == 3 || montees == 4, "hote a l'arret : l'Onde continue seule au tempo", std::to_string (montees) + " tours en deux secondes");

    // Tempo ou position absurdes : rien ne casse.
    bool fini = true;
    for (const double t : { 0.0, -10.0, 1.0e9, std::nan (""), 20.0 })
    {
        const auto s = jouerCale (r, 45, 4800, 64, t, [] (int n) { return n % 128 == 0 ? 1.0e12 : std::nan (""); });
        for (const float v : s.g)
            fini = fini && std::isfinite (v) && std::abs (v) <= 1.0f;
    }
    verifier (fini, "tempo et position absurdes : sortie finie");

    // Depart a la note : l'Onde repart de zero avec la note, sinon elle tourne sans s'en occuper.
    for (const bool aLaNote : { false, true })
    {
        auto d = r;
        d.ondes[0] = { humus::FormeOnde::rampe, false, 3, 1.0f, aLaNote };
        humus::Moteur m;
        m.preparer (48000.0);
        m.regler (d);
        m.noteOn (45, 0.7f);
        Son s;
        s.ajouter (m, 24000);
        m.noteOn (52, 0.7f);
        s.ajouter (m, 960);
        const float v = m.valeurSource (humus::sOnde1);
        verifier (aLaNote ? v < -0.9f : std::abs (v) < 0.1f, aLaNote ? "depart a la note : l'Onde repart" : "depart continu : la note ne change rien");
    }

    // Mouvement a zero, ou doses a zero : le son des potards, au bit pres.
    auto nu = sansLien(), eteint = r, dosesNulles = r;
    nu.f1.coupure = r.f1.coupure;
    eteint.mouvement = 0.0f;
    dosesNulles.liens[0].dose = 0.0f;
    const auto sNu = jouerCale (nu, 45, 24000, 64, bpm, enLecture);
    verifier (sNu.g == jouerCale (eteint, 45, 24000, 64, bpm, enLecture).g && sNu.g == jouerCale (dosesNulles, 45, 24000, 64, bpm, enLecture).g,
              "Mouvement a zero, ou dose a zero : le son des potards");

    // Un numero de source ou de cible inconnu est ignore.
    auto inconnu = nu;
    inconnu.liens[0] = { 12, humus::cCoupure1, 0.5f };
    inconnu.liens[1] = { humus::sOnde1, 60, 0.5f };
    inconnu.liens[2] = { -4, -7, 0.5f };
    verifier (sNu.g == jouerCale (inconnu, 45, 24000, 64, bpm, enLecture).g, "source ou cible inconnue : ignoree");

    // Chaque cible change le son, et ne claque pas sous un Carre a la croche.
    auto riche = sansLien();
    riche.a = { 2, 0.4f, 0.4f, 0.8f, 0, 0.0f, 0.0f };
    riche.b = { 5, 0.4f, 0.3f, 0.6f, 0, 7.0f, 3.0f };
    riche.routage = humus::Routage::serie;
    riche.grave = riche.bruit = 0.4f;
    riche.f1 = { humus::TypeFiltre::echelle, 900.0f, 0.4f, 0.4f, 0.4f };
    riche.f2 = { humus::TypeFiltre::passeBas, 3000.0f, 0.4f, 0.4f, 0.4f };
    riche.energie = riche.souffle = 0.6f;
    riche.saturation = 0.4f;
    riche.ondes[0] = { humus::FormeOnde::carre, true, 9, 1.0f, false };
    const auto fixe = jouerCale (riche, 45, 48000, 64, bpm, enLecture);
    std::string muettes;
    bool finies = true;
    for (int cible = 1; cible < humus::nombreDeCiblesDuMoteur; ++cible)
    {
        auto lie = riche;
        lie.liens[0] = { humus::sOnde1, cible, 0.4f };
        const auto s = jouerCale (lie, 45, 48000, 64, bpm, enLecture);
        double e = 0.0;
        for (size_t i = 0; i < s.g.size(); ++i)
        {
            finies = finies && std::isfinite (s.g[i]) && std::abs (s.g[i]) <= 1.0f;
            e += static_cast<double> (s.g[i] - fixe.g[i]) * (s.g[i] - fixe.g[i]);
        }
        if (std::sqrt (e / 48000.0) < 1.0e-4)
            muettes += " " + std::to_string (cible);
    }
    verifier (finies && muettes.empty(), "chaque cible bouge le son", muettes.empty() ? "" : "sans effet :" + muettes);

    // Un Carre sur le Souffle, le Niveau, la Coupure, la Saturation, la Hauteur : pas de clic. Le son : une basse douce.
    for (const int cible : { (int) humus::cSouffle, (int) humus::cNiveauA, (int) humus::cCoupure1, (int) humus::cSaturation,
                             (int) humus::cHauteur, (int) humus::cGrave })
    {
        auto doux = sansLien();
        doux.f1.coupure = 250.0f;
        doux.grave = 0.4f;
        doux.a.niveau = doux.souffle = 0.6f;
        doux.ondes[0] = { humus::FormeOnde::carre, true, 9, 1.0f, false };
        const auto rendu = [&] (float dose, humus::FormeOnde forme) {
            doux.ondes[0].forme = forme;
            doux.liens[0] = { humus::sOnde1, cible, dose };
            const auto s = jouerCale (doux, 40, 48000, 64, bpm, enLecture);
            return sautMax (s.g, 4800, s.g.size());
        };
        // Reference : la meme cible tenue tout en haut et tout en bas (Hasard sans tour : ici un reglage fixe).
        const auto tenue = [&] (float dose) {
            auto f = doux;
            f.liens[0] = { humus::sPression, cible, dose };
            humus::Moteur m;
            m.preparer (48000.0);
            m.pression (1.0f);
            m.regler (f);
            m.noteOn (40, 0.7f);
            Son s;
            s.ajouter (m, 24000);
            return sautMax (s.g, 9600, s.g.size());
        };
        const float bouge = rendu (0.3f, humus::FormeOnde::carre), reference = std::max (tenue (0.3f), tenue (-0.3f));
        verifier (bouge < 1.6f * reference, "Carre sans clic, cible " + std::to_string (cible),
                  "saut " + nombre (db (bouge), "dB") + ", tenu " + nombre (db (reference), "dB"));
    }

    // Le reglage deplace reste dans la course de son potard : Hauteur a +12 et un lien vers le haut, toujours +12.
    {
        const auto avecPression = [] (humus::Moteur& m) { m.pression (1.0f); };
        auto h = sansLien();
        h.hauteur = 12.0f;
        h.liens[0] = { humus::sPression, humus::cHauteur, 1.0f };
        const double haut = frequenceMesuree (jouerNote (h, 45, 48000, avecPression).g, 24000, 48000);
        h = sansLien();
        h.a.accord = 12.0f;
        h.liens[0] = { humus::sPression, humus::cAccordA, 1.0f };
        const double accord = frequenceMesuree (jouerNote (h, 45, 48000, avecPression).g, 24000, 48000);
        h = sansLien();
        h.eclat = 0.0f;
        const auto bute = jouerNote (h, 45, 24000);
        h.liens[0] = { humus::sPression, humus::cCoupure1, 0.5f }; // la coupure est deja a 20 kHz
        const double ecartDeButee = std::abs (db (efficace (jouerNote (h, 45, 24000, avecPression).g, 9600, 24000) / efficace (bute.g, 9600, 24000)));
        verifier (std::abs (haut - 220.0) < 1.0 && std::abs (accord - 220.0) < 1.0 && ecartDeButee < 0.1,
                  "le mouvement reste dans la course du potard", nombre (haut, "Hz") + ", " + nombre (accord, "Hz"));
    }

    // CC 11 a zero : silence, meme avec un lien sur le Souffle.
    {
        auto p = sansLien();
        p.souffle = 0.5f;
        p.ondes[0].hertz = 3.0f;
        p.liens[0] = { humus::sOnde1, humus::cSouffle, 0.5f };
        const auto muet = jouerNote (p, 45, 48000, [] (humus::Moteur& m) { m.controleur (11, 0); });
        verifier (efficace (muet.g, 12000, 48000) < 1.0e-6, "CC 11 a zero : silence, meme si le Souffle bouge");
    }

    // Niveau d'une couche epaisse qui passe par zero, filtre tres resonant : les cotes ne se coupent pas net.
    {
        auto e = sansLien();
        e.a.epaisseur = e.a.niveau = 0.5f;
        e.f1 = { humus::TypeFiltre::echelle, 300.0f, 1.0f, 0.0f, 0.0f };
        const auto cotesDe = [] (const Son& s) {
            float pireCassure = 0.0f;
            for (size_t i = 9602; i < s.g.size(); ++i)
            {
                const auto c = [&s] (size_t k) { return s.g[k] - s.d[k]; };
                pireCassure = std::max (pireCassure, std::abs (c (i) - 2.0f * c (i - 1) + c (i - 2)));
            }
            return pireCassure;
        };
        const float tenu = cotesDe (jouerNote (e, 45, 96000));
        e.ondes[0] = { humus::FormeOnde::carre, false, 3, 4.0f, false };
        e.liens[0] = { humus::sOnde1, humus::cNiveauA, 0.5f };
        const float lie = cotesDe (jouerNote (e, 45, 96000));
        verifier (lie < 5.0f * tenu, "Niveau par zero, filtre qui siffle : les cotes sans cassure",
                  nombre (db (lie), "dB") + ", tenu " + nombre (db (tenu), "dB"));
    }

    // Hasard « a la note » : une autre valeur a chaque note, la meme suite d'un rendu a l'autre.
    {
        auto h = sansLien();
        h.ondes[0] = { humus::FormeOnde::hasard, false, 3, 0.5f, true };
        const auto suite = [&h] {
            humus::Moteur m;
            m.preparer (48000.0);
            m.regler (h);
            std::vector<float> v;
            Son s;
            for (int n = 0; n < 6; ++n)
            {
                m.noteOn (45, 0.7f);
                s.ajouter (m, 4800);
                m.noteOff (45);
                v.push_back (m.valeurSource (humus::sOnde1));
            }
            return v;
        };
        const auto s1 = suite(), s2 = suite();
        bool change = true;
        for (size_t i = 1; i < s1.size(); ++i)
            change = change && std::abs (s1[i] - s1[i - 1]) > 0.001f;
        verifier (change && s1 == s2, "Hasard a la note : une autre valeur a chaque note, rendu identique");
    }

    // Lien retire puis rebranche ailleurs pendant la note : pas de saut, et le nouveau lien joue.
    {
        auto l = sansLien();
        l.f1.coupure = 250.0f;
        l.ondes[0] = { humus::FormeOnde::sinus, false, 3, 0.02f, false };
        l.liens[0] = { humus::sPression, humus::cNiveauA, -0.5f };
        humus::Moteur m;
        m.preparer (48000.0);
        m.pression (1.0f);
        m.regler (l);
        m.noteOn (40, 0.7f);
        Son s;
        s.ajouter (m, 24000);
        const float avant = sautMax (s.g, 9600, 24000);
        l.liens[0] = { humus::sPression, humus::cCoupure1, 0.2f };
        m.regler (l);
        s.ajouter (m, 24000);
        const float pendant = sautMax (s.g, 24000, 26400), apres = sautMax (s.g, 38400, 48000);
        verifier (pendant < 1.5f * std::max (avant, apres) && std::abs (m.mouvementDe (humus::cCoupure1) - 0.2f) < 0.01f
                      && m.mouvementDe (humus::cNiveauA) == 0.0f,
                  "lien rebranche pendant une note : sans saut");
    }

    // La Pression : a zero rien ne change, a fond le filtre s'ouvre, CC 121 la remet a zero.
    {
        auto p = sansLien();
        p.f1.coupure = 300.0f;
        const auto sans = jouerNote (p, 45, 24000);
        p.liens[0] = { humus::sPression, humus::cCoupure1, 0.5f };
        const auto repos = jouerNote (p, 45, 24000);
        const auto appuye = jouerNote (p, 45, 24000, [] (humus::Moteur& m) { m.pression (1.0f); });
        const auto remis = jouerNote (p, 45, 24000, [] (humus::Moteur& m) { m.pression (1.0f); m.controleur (121, 0); });
        verifier (sans.g == repos.g && repos.g == remis.g
                      && partAigue (appuye.g, 9600, 24000, 1500.0) > 2.0 * partAigue (repos.g, 9600, 24000, 1500.0),
                  "Pression : elle ouvre le filtre, CC 121 la remet a zero");
    }
}

void testAutomation()
{
    // Chaque reglage continu saute d'un bout a l'autre pendant une note tenue : pas de saut plus grand que ce que
    // le son fait deja quand le reglage est tenu a un bout ou a l'autre.
    using R = humus::Reglages;
    struct Cas { const char* nom; float& (*champ) (R&); float bas, haut; void (*avant) (R&); };
    const auto rien = [] (R&) {};
    const auto deuxCouches = [] (R& r) { r.b.niveau = 1.0f; r.b.moteur = 2; r.a.moteur = 5; r.a.forme = 0.4f; r.routage = humus::Routage::serie; };
    const auto sources = [] (R& r) { r.grave = 0.5f; r.bruit = 0.3f; r.a.epaisseur = 0.4f; };
    const Cas cas[] = { { "forme", [] (R& r) -> float& { return r.a.forme; }, 0.0f, 1.0f, rien },
                        { "epaisseur", [] (R& r) -> float& { return r.a.epaisseur; }, 0.0f, 1.0f, rien },
                        { "coupure", [] (R& r) -> float& { return r.f1.coupure; }, 60.0f, 6000.0f, rien },
                        { "resonance", [] (R& r) -> float& { return r.f1.resonance; }, 0.0f, 1.0f, rien },
                        { "balayage", [] (R& r) -> float& { return r.f1.balayage; }, 0.0f, 1.0f, rien },
                        { "saturation", [] (R& r) -> float& { return r.saturation; }, 0.0f, 1.0f, rien },
                        { "baffle", [] (R& r) -> float& { return r.baffle; }, 0.0f, 1.0f, [] (R& r) { r.saturation = 0.5f; } },
                        { "baffle (son propre)", [] (R& r) -> float& { return r.baffle; }, 0.0f, 1.0f, [] (R& r) { r.saturation = 0.0f; } },
                        { "niveau du son", [] (R& r) -> float& { return r.niveau; }, 0.1f, 2.0f, sources },
                        { "suivi", [] (R& r) -> float& { return r.f1.suivi; }, 0.0f, 1.0f, rien },
                        { "niveau A", [] (R& r) -> float& { return r.a.niveau; }, 0.0f, 1.0f, deuxCouches },
                        { "niveau B", [] (R& r) -> float& { return r.b.niveau; }, 0.0f, 1.0f, rien },
                        { "forme B (table)", [] (R& r) -> float& { return r.b.forme; }, 0.0f, 1.0f, deuxCouches },
                        { "forme A (FM)", [] (R& r) -> float& { return r.a.forme; }, 0.0f, 1.0f, deuxCouches },
                        { "accord B", [] (R& r) -> float& { return r.b.accord; }, -12.0f, 12.0f, deuxCouches },
                        { "fin A", [] (R& r) -> float& { return r.a.fin; }, -50.0f, 50.0f, rien },
                        { "coupure 2", [] (R& r) -> float& { return r.f2.coupure; }, 60.0f, 6000.0f, deuxCouches },
                        { "resonance 2", [] (R& r) -> float& { return r.f2.resonance; }, 0.0f, 1.0f, deuxCouches },
                        { "grave", [] (R& r) -> float& { return r.grave; }, 0.0f, 1.0f, rien },
                        { "bruit", [] (R& r) -> float& { return r.bruit; }, 0.0f, 1.0f, rien },
                        { "couleur du bruit", [] (R& r) -> float& { return r.bruitCouleur; }, 0.0f, 1.0f, sources },
                        { "energie", [] (R& r) -> float& { return r.energie; }, 0.0f, 1.0f, sources },
                        { "souffle", [] (R& r) -> float& { return r.souffle; }, 0.0f, 1.0f, sources },
                        { "eclat", [] (R& r) -> float& { return r.eclat; }, 0.0f, 1.0f, sources },
                        { "timbre", [] (R& r) -> float& { return r.timbre; }, 0.0f, 1.0f, deuxCouches },
                        { "epaisseur (macro)", [] (R& r) -> float& { return r.epaisseur; }, 0.0f, 1.0f, rien },
                        { "mouvement", [] (R& r) -> float& { return r.mouvement; }, 0.0f, 1.0f, sources },
                        { "hauteur", [] (R& r) -> float& { return r.hauteur; }, -12.0f, 12.0f, rien },
                        { "dose d'un lien", [] (R& r) -> float& { return r.liens[2].dose; }, -1.0f, 1.0f, [] (R& r) { r.mouvement = 1.0f; } },
                        { "espace", [] (R& r) -> float& { return r.espace; }, 0.0f, 1.0f, sources } };
    for (const auto& c : cas)
    {
        const auto rendu = [&c] (int mode) { // 0 : saute, 1 : tenu en bas, 2 : tenu en haut
            humus::Reglages r;
            r.geste = humus::Geste::souffle;
            r.f1.coupure = 250.0f;
            c.avant (r);
            c.champ (r) = mode == 2 ? c.haut : c.bas;
            humus::Moteur m;
            m.preparer (48000.0);
            m.regler (r);
            m.noteOn (40, 0.7f);
            Son s;
            for (int bloc = 0; bloc < 150; ++bloc)
            {
                if (mode == 0)
                    c.champ (r) = (bloc / 30) % 2 == 1 ? c.haut : c.bas;
                m.regler (r);
                s.ajouter (m, 256);
            }
            return std::max (sautMax (s.g, 4800, s.g.size()), sautMax (s.d, 4800, s.d.size()));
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

void testSolidite()
{
    // Un reglage non fini pendant une note, pour chaque famille de moteur : rien ne plante, rien de non fini ne
    // sort, et le son revient des que le reglage redevient sain.
    const float nan = std::nanf ("");
    for (const int moteur : { 0, 2, 6 })
    {
        auto r = ouvert();
        r.a.moteur = moteur;
        humus::Moteur m;
        m.preparer (48000.0);
        m.regler (r);
        m.noteOn (57, 0.7f);
        Son s;
        s.ajouter (m, 2400);
        auto abime = r;
        abime.a.forme = abime.a.epaisseur = abime.a.fin = abime.f1.coupure = abime.f1.resonance = abime.saturation = nan;
        abime.energie = abime.souffle = abime.eclat = abime.timbre = abime.espace = abime.mouvement = abime.grave = abime.duree = nan;
        m.regler (abime);
        m.hauteurMolette (nan);
        s.ajouter (m, 4800);
        m.regler (r);
        s.ajouter (m, 4800);
        bool fini = true;
        for (const float v : s.g)
            fini = fini && std::isfinite (v);
        verifier (fini && efficace (s.g, 7200, 12000) > 0.01, "reglages non finis, moteur " + std::to_string (moteur) + " : sortie finie, le son continue");
    }

    // Tout allume et tout a fond, huit notes : borne.
    humus::Reglages r;
    r.role = humus::Role::nappe;
    r.a = { 2, 1.0f, 1.0f, 1.0f, 2, 12.0f, 50.0f };
    r.b = { 7, 1.0f, 1.0f, 1.0f, -2, -12.0f, -50.0f };
    r.grave = r.bruit = r.bruitCouleur = r.saturation = r.accent = r.mouvement = r.espace = r.eclat = 1.0f;
    r.graveCarre = true;
    r.f1 = { humus::TypeFiltre::echelle, 3000.0f, 1.0f, 1.0f, 1.0f };
    r.f2 = { humus::TypeFiltre::passeBande, 800.0f, 1.0f, 1.0f, 1.0f };
    for (const auto routage : { humus::Routage::serie, humus::Routage::parallele, humus::Routage::separes })
    {
        r.routage = routage;
        humus::Moteur m;
        m.preparer (44100.0);
        m.regler (r);
        Son s;
        for (int i = 0; i < 12; ++i)
        {
            m.noteOn (24 + 9 * i, 1.0f);
            s.ajouter (m, 2000);
        }
        float crete = 0.0f;
        bool fini = true;
        for (size_t i = 0; i < s.g.size(); ++i)
        {
            crete = std::max ({ crete, std::abs (s.g[i]), std::abs (s.d[i]) });
            fini = fini && std::isfinite (s.g[i]) && std::isfinite (s.d[i]);
        }
        verifier (fini && crete <= 1.0f && crete > 0.05f, "tout allume, tout a fond, routage " + std::to_string (static_cast<int> (routage)), nombre (db (crete), "dBFS en crete"));
    }
}

void testDeterminisme()
{
    const auto rendu = [] (int bloc) {
        humus::Reglages r;
        r.a.epaisseur = 0.5f;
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
    // Une instance deja servie puis repreparee rend comme une neuve, messages et molette compris.
    const auto avecMessages = [] (int avant) {
        humus::Reglages r;
        r.role = humus::Role::melodie;
        r.glisse = 0.05f;
        r.a.moteur = 6;
        r.a.epaisseur = 0.4f;
        r.mouvement = 0.5f;
        humus::Moteur m;
        m.preparer (48000.0);
        m.regler (r);
        if (avant > 0)
        {
            Son jete;
            m.noteOn (50, 0.9f);
            m.controleur (74, 30);
            jete.ajouter (m, avant);
            m.preparer (48000.0);
            m.regler (r);
        }
        Son s;
        m.noteOn (57, 0.8f);
        s.ajouter (m, 3000);
        m.controleur (11, 70);
        m.hauteurMolette (0.5f);
        m.noteOn (64, 0.8f); // liee : elle glisse
        s.ajouter (m, 3001);
        m.controleur (121, 0);
        s.ajouter (m, 3000);
        return s;
    };
    const auto neuve = avecMessages (0);
    bool reprise = true;
    for (const int avant : { 1, 7, 333 })
    {
        const auto servie = avecMessages (avant);
        reprise = reprise && servie.g == neuve.g && servie.d == neuve.d;
    }
    verifier (reprise, "une instance repreparee rend comme une neuve (messages, molette, note liee)");
    for (size_t i = 0; i < a.d.size(); ++i)
        memesBlocs = memesBlocs && a.d[i] == c.d[i];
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
    testMoteurs();
    testSources();
    testRoutage();
    testRoles();
    testMacros();
    testMolette();
    testMouvement();
    testAutomation();
    testRelecture();
    testSolidite();
    testDeterminisme();
    std::printf ("%s\n", echecs == 0 ? "tout passe" : "des tests echouent");
    return echecs == 0 ? 0 : 1;
}
