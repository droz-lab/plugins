// Le moteur de Humus au bout d'un tuyau, pour outils/tailler.py : il joue un extrait avec des reglages quelconques.
// Sans JUCE ni fichier : tout passe par l'entree et la sortie standard.
//   entree  jeu <role> <bpm> <noires au debut> <secondes> <nombre de notes>, puis par note : debut duree (secondes) numero velocite
//           joue <une valeur par reglage>   -> gauche puis droite, en float 32 bits
//           usine                           -> une ligne par son d'usine : id, puis ses valeurs
//           reglages                        -> une ligne : le nom de chaque valeur, dans l'ordre
#include "Effets.h"
#include "Sons.h"

#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
 #include <fcntl.h>
 #include <io.h>
#endif

namespace
{
constexpr double fe = 48000.0;
constexpr int bloc = 64;

struct Note { double debut, duree; int numero; float velocite; };
struct Evenement { int ou; int numero; float velocite; };

struct Patch
{
    humus::Reglages r;
    canopee::Reglages e;
};

/** Appelle `f (nom, lire, ecrire)` pour chaque reglage, toujours dans le meme ordre. Les listes et interrupteurs sont des nombres entiers. */
template <typename F>
void parcourir (Patch& p, F&& f)
{
    const auto reel = [&f] (const char* nom, float& v) { f (nom, [&v] { return v; }, [&v] (float x) { v = x; }); };
    const auto rang = [&f] (const char* nom, auto& v) {
        using T = std::remove_reference_t<decltype (v)>;
        f (nom, [&v] { return static_cast<float> (static_cast<int> (v)); }, [&v] (float x) { v = static_cast<T> (static_cast<int> (std::lround (x))); });
    };
    auto& r = p.r;
    auto& e = p.e;
    rang ("a_moteur", r.a.moteur); reel ("a_forme", r.a.forme); reel ("a_epaisseur", r.a.epaisseur); reel ("a_niveau", r.a.niveau);
    rang ("a_octave", r.a.octave); reel ("a_accord", r.a.accord); reel ("a_fin", r.a.fin);
    rang ("b_moteur", r.b.moteur); reel ("b_forme", r.b.forme); reel ("b_epaisseur", r.b.epaisseur); reel ("b_niveau", r.b.niveau);
    rang ("b_octave", r.b.octave); reel ("b_accord", r.b.accord); reel ("b_fin", r.b.fin);
    reel ("grave", r.grave); rang ("grave_octaves", r.graveOctaves); rang ("grave_carre", r.graveCarre);
    reel ("bruit", r.bruit); reel ("bruit_couleur", r.bruitCouleur);
    rang ("f1_type", r.f1.type); reel ("f1_coupure", r.f1.coupure); reel ("f1_resonance", r.f1.resonance);
    reel ("f1_balayage", r.f1.balayage); reel ("f1_suivi", r.f1.suivi);
    rang ("routage", r.routage);
    rang ("f2_type", r.f2.type); reel ("f2_coupure", r.f2.coupure); reel ("f2_resonance", r.f2.resonance);
    reel ("f2_balayage", r.f2.balayage); reel ("f2_suivi", r.f2.suivi);
    rang ("geste", r.geste); reel ("duree", r.duree); reel ("saturation", r.saturation); reel ("baffle", r.baffle);
    reel ("glisse", r.glisse); rang ("mode_glisse", r.modeGlisse); reel ("accent", r.accent); rang ("phase_zero", r.phaseZero); reel ("espace", r.espace);
    // Le mouvement, reduit a ce qu'une mesure sait retrouver : une Onde au tempo sur la Coupure, une Onde libre sur la Hauteur.
    rang ("onde_forme", r.ondes[0].forme); rang ("onde_pas", r.ondes[0].pas); reel ("onde_dose", r.liens[0].dose);
    reel ("vibrato_hertz", r.ondes[2].hertz); reel ("vibrato_dose", r.liens[7].dose);
    rang ("tremble_sorte", e.tremble.sorte); reel ("tremble_dose", e.tremble.dose); reel ("tremble_hertz", e.tremble.hertz);
    rang ("saule_sorte", e.saule.sorte); rang ("saule_pas", e.saule.pas); reel ("saule_dose", e.saule.dose); reel ("saule_retours", e.saule.retours); reel ("saule_couleur", e.saule.couleur);
    reel ("sequoia_dose", e.sequoia.dose); reel ("sequoia_taille", e.sequoia.taille); reel ("sequoia_couleur", e.sequoia.couleur); reel ("sequoia_recul", e.sequoia.recul);
}

/** Les liens du son d'usine sont retires : le mouvement se regle a part. */
void simplifier (Patch& p)
{
    p.r.mouvement = 1.0f;
    p.r.liens = {};
    p.r.liens[0] = { humus::sOnde1, humus::cCoupure1, 0.0f };
    p.r.liens[7] = { humus::sOnde3, humus::cHauteur, 0.0f };
    p.r.ondes[0] = { humus::FormeOnde::sinus, true, 3, 1.0f, false };
    p.r.ondes[2] = { humus::FormeOnde::sinus, false, 12, 5.2f, false };
    p.r.niveau = 1.0f;
    p.e.pompe.dose = 0.0f; // la pompe appartient au morceau
    p.e.chene.dose = 0.0f; // la saturation du son suffit
}

struct Jeu
{
    humus::Role role = humus::Role::basse;
    double bpm = 120.0, noires = 0.0;
    int total = 0;
    std::vector<Evenement> evenements;
};

void jouer (const Jeu& jeu, Patch p, std::vector<float>& son)
{
    static auto moteur = std::make_unique<humus::Moteur>();
    static auto effets = std::make_unique<canopee::Canopee>();
    p.r.role = jeu.role;
    p.e.espace = p.r.espace;
    p.e.role = humus::roleDeCanopee (jeu.role);
    const auto n = static_cast<size_t> (jeu.total);
    son.assign (2 * n, 0.0f);
    float* g = son.data();
    float* d = g + n;
    moteur->preparer (fe);
    moteur->regler (p.r);
    size_t prochain = 0;
    for (int i = 0; i < jeu.total;)
    {
        if (i % bloc == 0)
            moteur->transport (jeu.bpm, jeu.noires + i / fe * jeu.bpm / 60.0, true);
        for (; prochain < jeu.evenements.size() && jeu.evenements[prochain].ou <= i; ++prochain)
        {
            const auto& e = jeu.evenements[prochain];
            e.velocite > 0.0f ? moteur->noteOn (e.numero, e.velocite) : moteur->noteOff (e.numero);
        }
        int fin = std::min (jeu.total, (i / bloc + 1) * bloc);
        if (prochain < jeu.evenements.size())
            fin = std::min (fin, jeu.evenements[prochain].ou);
        moteur->rendre (g + i, d + i, fin - i);
        i = fin;
    }
    if (p.e.tremble.dose > 0.0f || p.e.saule.dose > 0.0f || p.e.sequoia.dose > 0.0f)
    {
        effets->preparer (fe);
        effets->regler (p.e);
        effets->transport (jeu.bpm, jeu.noires, true);
        effets->rendre (g, d, jeu.total);
    }
}

Patch usine (const humus::SonUsine& s)
{
    Patch p { s.reglages, humus::effetsDuSon (s) };
    simplifier (p);
    return p;
}
} // namespace

int main()
{
#ifdef _WIN32
    _setmode (_fileno (stdout), _O_BINARY);
#endif
    std::ios::sync_with_stdio (false);
    Jeu jeu;
    std::vector<float> son;
    std::string ordre;
    while (std::cin >> ordre)
    {
        if (ordre == "reglages")
        {
            Patch p;
            parcourir (p, [] (const char* nom, auto&&, auto&&) { std::printf ("%s ", nom); });
            std::printf ("\n");
        }
        else if (ordre == "usine")
        {
            for (const auto& s : humus::sonsDUsine())
                if (s.role != humus::Role::batterie && s.role != humus::Role::fx)
                {
                    auto p = usine (s);
                    std::printf ("%s", s.id.c_str());
                    parcourir (p, [] (const char*, auto&& lire, auto&&) { std::printf (" %.6g", static_cast<double> (lire())); });
                    std::printf ("\n");
                }
            std::printf ("fin\n");
        }
        else if (ordre == "jeu")
        {
            int role = 0, nombre = 0;
            double secondes = 0.0;
            std::cin >> role >> jeu.bpm >> jeu.noires >> secondes >> nombre;
            jeu.role = static_cast<humus::Role> (role);
            jeu.total = static_cast<int> (std::lround (secondes * fe));
            jeu.evenements.clear();
            std::vector<Note> notes (static_cast<size_t> (nombre));
            for (auto& n : notes)
                std::cin >> n.debut >> n.duree >> n.numero >> n.velocite;
            for (const auto& n : notes)
            {
                const int debut = static_cast<int> (std::lround (n.debut * fe));
                int fin = static_cast<int> (std::lround ((n.debut + n.duree) * fe));
                // La meme note rejouee : la premiere finit juste avant, sinon sa fin couperait la seconde.
                for (const auto& autre : notes)
                    if (const int d = static_cast<int> (std::lround (autre.debut * fe)); autre.numero == n.numero && d > debut)
                        fin = std::min (fin, d - 1);
                jeu.evenements.push_back ({ debut, n.numero, n.velocite });
                jeu.evenements.push_back ({ fin, n.numero, 0.0f });
            }
            // A instant egal, la note qui part passe avant celle qui finit : deux notes qui se touchent restent liees.
            std::stable_sort (jeu.evenements.begin(), jeu.evenements.end(), [] (const Evenement& x, const Evenement& y) {
                return x.ou < y.ou || (x.ou == y.ou && x.velocite > y.velocite);
            });
        }
        else if (ordre == "joue")
        {
            Patch p;
            simplifier (p);
            parcourir (p, [] (const char*, auto&&, auto&& ecrire) { float v = 0.0f; std::cin >> v; ecrire (v); });
            jouer (jeu, p, son);
            std::fwrite (son.data(), sizeof (float), son.size(), stdout);
        }
        else
            return 2;
        std::fflush (stdout);
    }
    return 0;
}
