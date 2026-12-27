// Tests de droz_gen : aucun framework, un executable qui renvoie 0 si tout passe.
#include <droz/gen/acid.h>
#include <droz/gen/euclide.h>
#include <droz/gen/percs.h>
#include <droz/gen/rare.h>

#include <cstdio>

static int echecs = 0;

#define VERIFIE(cond)                                                        \
    do {                                                                     \
        if (! (cond)) {                                                      \
            std::printf ("ECHEC ligne %d : %s\n", __LINE__, #cond);          \
            ++echecs;                                                        \
        }                                                                    \
    } while (false)

namespace g = droz::gen;

static bool memes (const std::vector<g::Evenement>& a, const std::vector<g::Evenement>& b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (a[i].debut != b[i].debut || a[i].pas != b[i].pas || a[i].force != b[i].force || a[i].cc != b[i].cc || a[i].note != b[i].note)
            return false;
    return true;
}

int main()
{
    // Euclide
    VERIFIE (g::euclide (3, 8) == 0b01001001u);
    VERIFIE (g::nombreCoups (g::euclide (7, 16, 3)) == 7);
    VERIFIE (g::euclide (0, 16) == 0u && g::euclide (16, 16) == 0xffffu);
    VERIFIE (g::euclide (3, 8, 1) == 0b10010010u);

    // Percussions : deterministes, evitent les temps, des fantomes en 4e mesure, CC dans les bornes
    for (int jeu = 0; jeu < g::nbJeuxPercs; ++jeu)
        for (int c = 0; c < 3; ++c)
        {
            g::DemandePercs d;
            d.jeu = jeu;
            d.couleur = (g::CouleurPercs) c;
            d.graine = 1234 + (uint64_t) jeu;
            const auto a = g::percs (d), b = g::percs (d);
            VERIFIE (memes (a, b));
            VERIFIE (! a.empty());
            for (const auto& e : a)
            {
                const int s = (int) (e.debut * 4.0 + 0.5) % 16;
                VERIFIE (s % 4 != 0);
                VERIFIE (e.cc >= 0 && e.cc <= 127 && e.cc2 >= 0 && e.cc2 <= 127 && e.force >= 1 && e.force <= 127);
                VERIFIE (e.fin > e.debut && e.debut < 16.0);
            }
        }
    {
        // bruit : la couleur Noise est plus bruitee que Pluck
        g::DemandePercs p, n;
        n.couleur = g::CouleurPercs::bruit;
        double bp = 0, bn = 0;
        const auto a = g::percs (p), b = g::percs (n);
        for (const auto& e : a) bp += e.cc;
        for (const auto& e : b) bn += e.cc;
        VERIFIE (bn / (double) b.size() > bp / (double) a.size() + 40.0);
        // sans eviter : un coup peut tomber sur le temps
        p.evite = false;
        bool surTemps = false;
        for (const auto& e : g::percs (p))
            surTemps = surTemps || ((int) (e.debut * 4.0 + 0.5) % 4) == 0;
        VERIFIE (surTemps);
    }

    // Acid : le corpus se lit en entier, chaque famille a ses motifs
    for (const auto& e : g::corpusAcid)
    {
        g::MotifAcid m;
        VERIFIE (g::lireMotifAcid (e.pas, m));
    }
    for (int f = 0; f < g::nbFamillesAcid; ++f)
        VERIFIE (g::statsAcid ((g::FamilleAcid) f).motifs >= 14);
    VERIFIE (g::tailleCorpusAcid >= 180);
    {
        // psy : le premier pas (le temps) reste au kick
        int surTemps = 0;
        for (uint64_t s = 1; s <= 50; ++s)
        {
            g::DemandeAcid x;
            x.graine = s;
            x.famille = g::FamilleAcid::psy;
            const auto l = g::acid (x);
            for (int k = 0; k < 16; k += 4)
                surTemps += l[(size_t) k].note;
        }
        VERIFIE (surTemps < 40);
    }
    {
        g::MotifAcid m;
        VERIFIE (! g::lireMotifAcid ("A0 0", m));
        VERIFIE (g::lireMotifAcid ("A0^~ . -2v 0 0 0 0 0 0 0 0 0 0 0 0 0", m) && m[0].accent && m[0].slide && m[0].octave == 1 && ! m[1].note
                 && m[2].pas == -2 && m[2].octave == -1);
    }
    {
        g::DemandeAcid d;
        d.graine = 99;
        const auto a = g::acid (d), b = g::acid (d);
        VERIFIE (a.size() == 16 && a[0].note && a[0].pas == 0);
        bool pareil = true;
        for (size_t i = 0; i < a.size(); ++i)
            pareil = pareil && a[i].note == b[i].note && a[i].pas == b[i].pas && a[i].accent == b[i].accent;
        VERIFIE (pareil);
        // les silences sont un reglage : plus haut = plus de trous (sur beaucoup de graines)
        int notesPeu = 0, notesBeaucoup = 0;
        for (uint64_t s = 1; s <= 200; ++s)
        {
            g::DemandeAcid x;
            x.graine = s;
            x.silences = 0.0;
            for (const auto& p : g::acid (x)) notesPeu += p.note;
            x.silences = 1.0;
            for (const auto& p : g::acid (x)) notesBeaucoup += p.note;
        }
        VERIFIE (notesPeu > notesBeaucoup + 800);
        VERIFIE (notesPeu >= 200 * 15);
        // Minimal respire plus que Roulant
        int min = 0, rou = 0;
        for (uint64_t s = 1; s <= 200; ++s)
        {
            g::DemandeAcid x;
            x.graine = s;
            x.famille = g::FamilleAcid::minimal;
            for (const auto& p : g::acid (x)) min += p.note;
            x.famille = g::FamilleAcid::roulant;
            for (const auto& p : g::acid (x)) rou += p.note;
        }
        VERIFIE (rou > min + 1000);
        // les slides lient toujours a une note qui suit
        d.slides = 1.0;
        d.pas = 32;
        const auto l = g::acid (d);
        VERIFIE (l.size() == 32);
        for (size_t i = 0; i < l.size(); ++i)
            if (l[i].slide)
                VERIFIE (l[(i + 1) % l.size()].note);
        const auto ev = g::evenementsAcid (l, 4);
        VERIFIE (! ev.empty() && ev.back().debut < 16.0);
    }

    // Regles d'une bonne ligne : 3 a 4 accents par mesure, aucun sur les temps 2 3 4, la demi-mesure revient
    for (int f = 0; f < g::nbFamillesAcid; ++f)
        for (uint64_t s = 1; s <= 40; ++s)
        {
            g::DemandeAcid x;
            x.graine = s;
            x.famille = (g::FamilleAcid) f;
            x.pas = 32;
            const auto l = g::acid (x);
            for (int m = 0; m < 2; ++m)
            {
                int acc = 0, pareils = 0, slides = 0;
                for (int k = 0; k < 16; ++k)
                {
                    const auto& p = l[(size_t) (m * 16 + k)];
                    acc += p.note && p.accent;
                    slides += p.slide;
                    if (k % 4 == 0 && k != 0)
                        VERIFIE (! p.accent);
                    if (p.slide)
                        VERIFIE (l[(size_t) ((m * 16 + k + 1) % 32)].note);
                }
                for (int k = 0; k < 8; ++k)
                    pareils += l[(size_t) (m * 16 + k)].note == l[(size_t) (m * 16 + k + 8)].note && l[(size_t) (m * 16 + k)].pas == l[(size_t) (m * 16 + k + 8)].pas;
                VERIFIE (acc <= 5 && slides <= 4);
                VERIFIE (pareils >= 6); // une note changee par demi-mesure
            }
        }

    // Ear candy
    {
        g::DemandeRare d;
        d.mesures = 8;
        d.graine = 7;
        const auto a = g::rare (d), b = g::rare (d);
        VERIFIE (memes (a, b) && ! a.empty());
        int groupes = 0;
        for (const auto& e : a)
            groupes = std::max (groupes, e.groupe);
        VERIFIE (groupes == 4);
        // les places prises par les autres pistes restent libres
        d.occupees = 0b1100110011001100u;
        for (const auto& e : g::rare (d))
            if (e.poids == 0)
                VERIFIE (((d.occupees >> ((unsigned) (e.debut * 4.0 + 0.5) % 16u)) & 1u) == 0u);
        d.occupees = 0xffffu;
        VERIFIE (g::rare (d).empty());
        for (int s = 0; s < g::nbSortesRare; ++s)
        {
            g::DemandeRare x;
            x.sorte = (g::SorteRare) s;
            VERIFIE (! g::rare (x).empty());
        }
        VERIFIE (g::chanceObjet (0.0, 4, 2) > g::chanceObjet (1.0, 4, 2));
        VERIFIE (g::chanceObjet (1.0, 16, 1) <= 1.0 && g::chanceObjet (0.0, 16, 1) == 1.0);
    }

    if (echecs == 0)
        std::printf ("droz_gen : tout passe\n");
    return echecs == 0 ? 0 : 1;
}
