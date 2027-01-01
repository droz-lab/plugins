// Tests des roles a frappes de Humus, Batterie et FX (C++ pur, sans JUCE). Lances par ctest : humus_frappes.
#include "frappes/Batterie.h"
#include "frappes/Fx.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iomanip>
#include <limits>
#include <memory>
#include <new>
#include <sstream>
#include <string>
#include <vector>

namespace
{
int echecs = 0;
bool compter = false;
int allocations = 0;

void verifier (bool condition, const std::string& quoi, const std::string& detail = {})
{
    std::printf ("%s  %s%s%s\n", condition ? "ok   " : "ECHEC", quoi.c_str(), detail.empty() ? "" : " : ", detail.c_str());
    if (! condition)
        ++echecs;
}

double db (double v) { return 20.0 * std::log10 (std::max (v, 1.0e-12)); }

struct Rendu
{
    std::vector<float> g, d;
    template <typename Moteur>
    void ajouter (Moteur& m, int n, int bloc = 512)
    {
        const size_t avant = g.size();
        g.resize (avant + static_cast<size_t> (n));
        d.resize (avant + static_cast<size_t> (n));
        for (int fait = 0; fait < n; fait += bloc)
            m.rendre (g.data() + avant + fait, d.data() + avant + fait, std::min (bloc, n - fait));
    }
    double crete (size_t debut = 0, size_t fin = std::numeric_limits<size_t>::max()) const
    {
        double c = 0.0;
        fin = std::min (fin, g.size());
        for (size_t i = debut; i < fin; ++i)
            c = std::max ({ c, std::abs (static_cast<double> (g[i])), std::abs (static_cast<double> (d[i])) });
        return c;
    }
    double efficace (size_t debut, size_t fin) const
    {
        double s = 0.0;
        for (size_t i = debut; i < std::min (fin, g.size()); ++i)
            s += static_cast<double> (g[i]) * g[i] + static_cast<double> (d[i]) * d[i];
        return std::sqrt (s / (2.0 * static_cast<double> (std::max<size_t> (1, fin - debut))));
    }
    bool propre() const
    {
        for (size_t i = 0; i < g.size(); ++i)
            if (! std::isfinite (g[i]) || ! std::isfinite (d[i]) || std::abs (g[i]) > 1.0f || std::abs (d[i]) > 1.0f)
                return false;
        return true;
    }
};

// Les notes que Compost envoie en batterie (moteur/src/batterie.cpp).
constexpr int notesDeCompost[] = { 36, 37, 38, 39, 42, 44, 45, 46, 49, 50, 51 };
constexpr const char* nomsDEffets[] = { "impact", "coup inverse", "roulement", "montee", "bruit montant", "bruit descendant", "echo", "coupure", "808", "balayage" };

std::unique_ptr<humus::Batterie> batterie (int kit = 0, double fe = 48000.0)
{
    auto b = std::make_unique<humus::Batterie>();
    b->poserKit (kit);
    b->preparer (fe);
    b->transport (120.0);
    b->regler ({}, {});
    return b;
}

std::unique_ptr<humus::Fx> fx (double fe = 48000.0, const humus::ReglagesFrappes& r = {})
{
    auto f = std::make_unique<humus::Fx>();
    f->regler (r, {});
    f->preparer (fe);
    f->transport (120.0, 4.0);
    return f;
}

void testsBatterie()
{
    {
        auto b = batterie();
        Rendu r;
        r.ajouter (*b, 4800);
        verifier (r.crete() == 0.0, "batterie : sans note, silence exact");
    }
    {
        std::string rates;
        bool fini = true;
        for (int kit = 0; kit < humus::Batterie::nombreDeKits(); kit += 5)
        {
            auto b = batterie (kit);
            for (const int note : notesDeCompost)
            {
                Rendu r;
                b->noteOn (note, 0.8f);
                r.ajouter (*b, 24000);
                if (db (r.crete()) < -30.0 || ! r.propre())
                    rates += " " + std::string (humus::Batterie::nomDuKit (kit)) + "/" + std::to_string (note);
            }
            Rendu queue;
            queue.ajouter (*b, 48000 * 14);
            fini = fini && queue.crete (48000 * 14 - 4800) == 0.0;
        }
        verifier (rates.empty(), "batterie : chaque note de Compost sonne, dans des kits de chaque famille", rates);
        verifier (fini, "batterie : silence exact une fois les queues finies");
    }
    {
        const auto passage = [] (int bloc)
        {
            auto b = batterie (3);
            Rendu r;
            for (int i = 0; i < 12; ++i)
            {
                b->noteOn (notesDeCompost[i % 11], 0.5f + 0.04f * static_cast<float> (i));
                r.ajouter (*b, 6000, bloc);
            }
            return r;
        };
        const auto a = passage (6000), c = passage (37);
        verifier (a.g == c.g && a.d == c.d, "batterie : meme rendu quelle que soit la taille du bloc");
    }
    {
        const auto ouvert = [] (bool ferme)
        {
            auto b = batterie (15);
            Rendu r;
            b->noteOn (46, 0.9f);
            r.ajouter (*b, 2400);
            if (ferme)
                b->noteOn (42, 0.02f);
            r.ajouter (*b, 9600);
            return r.efficace (6000, 12000);
        };
        verifier (db (ouvert (true)) < db (ouvert (false)) - 6.0, "batterie : le charley ferme coupe l'ouvert");
    }
    {
        // Chaque reglage de piece s'entend sur sa piece, et sur elle seule.
        const auto jouer = [] (int note, const std::function<void (humus::ReglagesPiece&)>& changer, int piece)
        {
            auto b = batterie (13);
            humus::ReglagesFrappes r;
            changer (r.pieces[static_cast<size_t> (piece)]);
            b->regler (r, {});
            Rendu s;
            s.ajouter (*b, 4800); // les niveaux se posent
            b->noteOn (note, 0.8f);
            s.ajouter (*b, 24000);
            return s;
        };
        const auto rien = [] (humus::ReglagesPiece&) {};
        const std::pair<const char*, std::function<void (humus::ReglagesPiece&)>> gestes[] = {
            { "Hauteur", [] (humus::ReglagesPiece& p) { p.hauteur = 7.0f; } },
            { "Longueur", [] (humus::ReglagesPiece& p) { p.longueur = 0.1f; } },
            { "Couleur", [] (humus::ReglagesPiece& p) { p.couleur = 0.1f; } },
            { "Niveau", [] (humus::ReglagesPiece& p) { p.niveau = -12.0f; } },
        };
        const int notes[humus::nombreDePieces] = { 36, 38, 39, 37, 42, 45, 51, 49 };
        std::string rates;
        for (int i = 0; i < humus::nombreDePieces; ++i)
        {
            const auto reference = jouer (notes[i], rien, i);
            for (const auto& [nom, geste] : gestes)
            {
                if (jouer (notes[i], geste, i).g == reference.g)
                    rates += " " + std::string (nom) + std::to_string (i + 1);
                if (jouer (notes[i], geste, (i + 1) % humus::nombreDePieces).g != reference.g)
                    rates += " " + std::string (nom) + std::to_string (i + 1) + "-deborde";
            }
            if (jouer (notes[i], [] (humus::ReglagesPiece& p) { p.niveau = humus::niveauMuet; }, i).crete() > 1.0e-4)
                rates += " muet" + std::to_string (i + 1);
        }
        verifier (rates.empty(), "batterie : chaque reglage agit sur sa piece et sur elle seule", rates);
    }
    {
        auto b = batterie (12);
        humus::MessagesFrappes m;
        m.souffle = 0.0f;
        b->regler ({}, m);
        Rendu r;
        r.ajouter (*b, 9600);
        b->noteOn (36, 1.0f);
        r.ajouter (*b, 24000);
        verifier (r.crete() < 1.0e-5, "batterie : CC 11 a zero, silence");
    }
}

/** Les saveurs du kick : elles prennent la place du kick du kit, suivent le tempo, et rien d'autre ne bouge. */
void testsKick()
{
    const auto coup = [] (int saveur, double bpm, const humus::ReglagesFrappes& r, int note, int bloc, int n)
    {
        auto b = batterie (18);
        b->transport (bpm);
        b->poserSaveur (saveur);
        b->regler (r, {});
        Rendu s;
        s.ajouter (*b, 4800, bloc);
        b->noteOn (note, 1.0f);
        s.ajouter (*b, n, bloc);
        return s;
    };
    const auto efficace = [] (const Rendu& r, double de, double a) { return db (r.efficace (4800 + static_cast<size_t> (de * 48000.0), 4800 + static_cast<size_t> (a * 48000.0))); };
    std::string sales, longs, mous, identiques, blocs, ecarts;
    const auto duKit = coup (0, 170.0, {}, 36, 512, 48000);
    double haut = -200.0, bas = 200.0;
    for (int k = 1; k < humus::nombreDeSaveurs; ++k)
    {
        const std::string nom = std::string (" ") + humus::saveursKick[static_cast<size_t> (k)].nom;
        const double temps = 60.0 / 170.0;
        const auto r = coup (k, 170.0, {}, 36, 512, 96000);
        if (! r.propre() || r.crete() > 1.0 || r.crete() < 0.2)
            sales += nom + " " + std::to_string (db (r.crete()));
        if (r.crete (96000, 100800) != 0.0)
            longs += nom;
        const double niveau = efficace (r, 0.0, temps);
        haut = std::max (haut, niveau);
        bas = std::min (bas, niveau);
        // La basse tient : la seconde moitie du temps reste a portee de la premiere. Sauf les kicks courts (psy, techno), sans basse.
        const bool teuf = k <= 12;
        if (teuf && efficace (r, 0.5 * temps, 0.9 * temps) < efficace (r, 0.0, 0.5 * temps) - 15.0)
            mous += nom;
        if (r.g == duKit.g)
            identiques += nom;
        if (coup (k, 170.0, {}, 36, 37, 9600).g != coup (k, 170.0, {}, 36, 9600, 9600).g)
            blocs += nom;
        // Deux fois plus lent : la basse dure deux fois plus.
        if (teuf && efficace (coup (k, 85.0, {}, 36, 512, 96000), 1.05 * temps, 1.5 * temps) < -45.0)
            ecarts += nom;
    }
    verifier (sales.empty(), "kick : chaque saveur sonne, sans depasser 0 dB", sales);
    verifier (longs.empty(), "kick : silence exact une fois le coup fini", longs);
    verifier (mous.empty(), "kick : la basse des saveurs de teuf remplit le temps", mous);
    verifier (identiques.empty(), "kick : aucune saveur n'est le kick du kit", identiques);
    verifier (blocs.empty(), "kick : meme rendu quelle que soit la taille du bloc", blocs);
    verifier (ecarts.empty(), "kick : la basse suit le tempo", ecarts);
    verifier (haut - bas < 3.0, "kick : les saveurs pesent pareil", std::to_string (haut - bas) + " dB d'ecart");
    {
        auto b = batterie (18);
        bool memes = true;
        for (const int note : { 38, 42, 45, 51 })
            memes = memes && coup (0, 170.0, {}, note, 512, 24000).g == coup (12, 170.0, {}, note, 512, 24000).g;
        b->poserSaveur (12);
        verifier (memes && b->noteOn (36, 1.0f) == humus::pKick, "kick : les autres pieces ne bougent pas, et le kick reste le kick pour la pompe");
    }
    {
        std::string rates;
        const auto reference = coup (12, 170.0, {}, 36, 512, 24000);
        const auto essayer = [&] (const char* nom, const std::function<void (humus::ReglagesFrappes&)>& changer)
        {
            humus::ReglagesFrappes r;
            changer (r);
            const auto s = coup (12, 170.0, r, 36, 512, 24000);
            if (s.g == reference.g || ! s.propre() || s.crete() > 1.0)
                rates += std::string (" ") + nom;
        };
        essayer ("Hauteur", [] (auto& r) { r.pieces[humus::pKick].hauteur = -5.0f; });
        essayer ("Longueur", [] (auto& r) { r.pieces[humus::pKick].longueur = 0.2f; });
        essayer ("Couleur", [] (auto& r) { r.pieces[humus::pKick].couleur = 1.0f; });
        essayer ("Niveau", [] (auto& r) { r.pieces[humus::pKick].niveau = 12.0f; });
        essayer ("Saturation", [] (auto& r) { r.saturation = 1.0f; });
        essayer ("Epaisseur", [] (auto& r) { r.epaisseur = 1.0f; });
        essayer ("Eclat", [] (auto& r) { r.eclat = 0.0f; });
        verifier (rates.empty(), "kick : les reglages de la piece et les macros agissent, sans depasser 0 dB", rates);
        humus::ReglagesFrappes muet;
        muet.pieces[humus::pKick].niveau = humus::niveauMuet;
        verifier (coup (12, 170.0, muet, 36, 512, 24000).crete() < 1.0e-4, "kick : Niveau tout en bas, silence");
    }
    {
        // Longueur tout en bas : un coup sec, sans la basse a contretemps. Notes doublees : pas de saut. Retour au kit : la queue s'en va.
        std::string tenus, sauts;
        for (int k = 1; k < humus::nombreDeSaveurs; ++k)
        {
            const std::string nom = std::string (" ") + humus::saveursKick[static_cast<size_t> (k)].nom;
            humus::ReglagesFrappes sec;
            sec.pieces[humus::pKick].longueur = 0.0f;
            if (efficace (coup (k, 170.0, sec, 36, 512, 24000), 0.19, 0.33) > -45.0)
                tenus += nom;
            const auto plusGrandSaut = [k] (int coups)
            {
                auto b = batterie (18);
                b->transport (170.0);
                b->poserSaveur (k);
                Rendu r;
                b->noteOn (36, 1.0f);
                r.ajouter (*b, 8000);
                for (int i = 0; i < coups; ++i)
                {
                    b->noteOn (36, 1.0f);
                    r.ajouter (*b, 40, 40);
                }
                r.ajouter (*b, 4000);
                double saut = 0.0;
                for (size_t i = 8000; i < r.g.size(); ++i)
                    saut = std::max (saut, std::abs (static_cast<double> (r.g[i]) - r.g[i - 1]));
                return saut;
            };
            if (plusGrandSaut (3) > 2.0 * plusGrandSaut (1) + 0.02)
                sauts += nom + " " + std::to_string (plusGrandSaut (1)) + " " + std::to_string (plusGrandSaut (3));
        }
        verifier (tenus.empty(), "kick : Longueur tout en bas donne un coup sec", tenus);
        verifier (sauts.empty(), "kick : des notes doublees ne claquent pas", sauts);
        humus::ReglagesFrappes long_;
        long_.duree = 1.0f;
        const auto apres = [&] (int saveur)
        {
            auto b = batterie (18);
            b->poserSaveur (saveur);
            b->regler (long_, {});
            Rendu r;
            b->noteOn (36, 1.0f);
            r.ajouter (*b, 9600);
            b->poserSaveur (0);
            b->noteOn (36, 1.0f);
            r.ajouter (*b, 48000 * 6);
            return db (r.efficace (48000 * 5, 48000 * 6));
        };
        verifier (apres (3) < apres (0) + 1.0 || apres (3) < -80.0, "kick : revenir au kit coupe la basse", std::to_string (apres (3)) + " " + std::to_string (apres (0)));
    }
    {
        // Toutes les saveurs, a toutes les frequences, aux deux bouts des tempos, en rafale : rien d'infini.
        bool propre = true;
        for (const double fe : { 8000.0, 44100.0, 192000.0 })
            for (int k = 1; k < humus::nombreDeSaveurs; ++k)
                for (const double bpm : { 20.0, 999.0 })
                {
                    auto b = batterie (18, fe);
                    b->transport (bpm);
                    b->poserSaveur (k);
                    Rendu r;
                    for (int i = 0; i < 6; ++i)
                    {
                        b->noteOn (36, 1.0f);
                        r.ajouter (*b, 700);
                    }
                    propre = propre && r.propre() && r.crete() <= 1.0;
                }
        verifier (propre, "kick : toute frequence, tout tempo, en rafale");
    }
    {
        auto b = batterie (18);
        b->poserSaveur (12);
        Rendu r;
        r.g.reserve (48000);
        r.d.reserve (48000);
        r.ajouter (*b, 1024);
        allocations = 0;
        compter = true;
        b->noteOn (36, 1.0f);
        r.ajouter (*b, 9600);
        compter = false;
        verifier (allocations == 0, "kick : aucune allocation", std::to_string (allocations));
    }
}

void testsFx()
{
    {
        auto f = fx();
        Rendu r;
        r.ajouter (*f, 4800);
        verifier (r.crete() == 0.0, "fx : sans note, silence exact");
    }
    for (int e = 0; e < humus::Fx::nombreDEffets; ++e)
    {
        auto f = fx();
        Rendu r;
        const int tenue = e == humus::Fx::roulement ? 6000 : 48000 * 8; // quatre mesures : une montee entiere
        f->noteOn (humus::Fx::premiereNote + e, 0.85f);
        r.ajouter (*f, tenue);
        f->noteOff (humus::Fx::premiereNote + e);
        r.ajouter (*f, 48000 * 11);
        const std::string nom = nomsDEffets[e];
        verifier (e == humus::Fx::coupure ? r.crete() == 0.0 : db (r.crete()) > -14.0, "fx : " + nom + (e == humus::Fx::coupure ? " ne sonne pas" : " sonne"),
                  std::to_string (db (r.crete())) + " dB");
        verifier (r.propre(), "fx : " + nom + " reste borne");
        verifier (r.crete (r.g.size() - 4800) == 0.0, "fx : " + nom + " revient au silence exact");
    }
    {
        // La montee suit la courbe de Compost, meme deux fois plus courte que son temps propre : elle culmine a la fin.
        const auto monter = [] (bool courbe, double noires)
        {
            auto f = fx();
            Rendu r;
            const int pas = 750; // un 32e de noire a 120
            const int n = static_cast<int> (noires * 32.0);
            f->noteOn (40, 0.85f);
            for (int i = 0; i < n; ++i)
            {
                const double x = static_cast<double> (i) / n;
                if (courbe)
                    f->courbe (static_cast<float> (std::round (127.0 * x * x) / 127.0));
                r.ajouter (*f, pas);
            }
            const auto fin = r.g.size();
            return std::pair { r.efficace (fin / 4, fin / 2), r.efficace (fin - 12000, fin) };
        };
        const auto [milieu, fin] = monter (true, 4.0);
        verifier (db (fin) > db (milieu) + 10.0 && db (fin) > -20.0, "fx : une montee d'une mesure suit la courbe et culmine a la fin",
                  std::to_string (db (milieu)) + " puis " + std::to_string (db (fin)) + " dB");
        const auto [milieu2, fin2] = monter (false, 16.0);
        verifier (db (fin2) > db (milieu2) + 10.0 && db (fin2) > -20.0, "fx : sans courbe, elle compte quatre mesures",
                  std::to_string (db (milieu2)) + " puis " + std::to_string (db (fin2)) + " dB");
    }
    {
        // L'impact n'est pas assombri par la courbe, qui vaut 0 a cet instant.
        const auto frapper = [] (float valeur)
        {
            auto f = fx();
            for (int i = 0; i < 4; ++i)
                f->courbe (valeur);
            Rendu r;
            f->noteOn (36, 0.9f);
            r.ajouter (*f, 24000);
            return r;
        };
        verifier (frapper (0.0f).g == frapper (1.0f).g, "fx : la courbe ne touche pas l'impact");
    }
    {
        const auto passage = [] (int bloc)
        {
            auto f = fx();
            Rendu r;
            for (int i = 0; i < 10; ++i)
            {
                f->noteOn (36 + i, 0.8f);
                r.ajouter (*f, 9000, bloc);
                if (i % 2 == 0)
                    f->noteOff (36 + i);
            }
            return r;
        };
        const auto a = passage (9000), c = passage (41);
        verifier (a.g == c.g && a.d == c.d, "fx : meme rendu quelle que soit la taille du bloc");
    }
    {
        // Relacher ou couper ne claque pas : rien au-dessus de ce que le son fait deja.
        auto f = fx();
        Rendu r;
        f->noteOn (44, 0.9f); // la 808, la plus grave : un clic s'y verrait
        r.ajouter (*f, 24000);
        double saut = 0.0, sautFin = 0.0;
        for (size_t i = 12000; i < 24000; ++i)
            saut = std::max (saut, std::abs (static_cast<double> (r.g[i]) - static_cast<double> (r.g[i - 1])));
        f->toutRelacher();
        r.ajouter (*f, 9600);
        for (size_t i = 24000; i < r.g.size(); ++i)
            sautFin = std::max (sautFin, std::abs (static_cast<double> (r.g[i]) - static_cast<double> (r.g[i - 1])));
        verifier (sautFin <= saut * 1.2, "fx : tout relacher ne claque pas");
    }
}

template <typename Moteur>
void testsCommuns (const std::string& nom, const std::function<std::unique_ptr<Moteur> (double)>& creer, const std::vector<int>& notes)
{
    humus::ReglagesFrappes fort;
    for (auto& p : fort.pieces)
        p = { 12.0f, 1.0f, 1.0f, 12.0f };
    fort.eclat = fort.timbre = fort.epaisseur = fort.espace = fort.duree = fort.saturation = fort.accent = 1.0f;
    fort.hauteur = 12.0f;
    bool propre = true;
    for (const double fe : { 44100.0, 96000.0, 192000.0 })
    {
        auto m = creer (fe);
        m->regler (fort, {});
        Rendu r;
        for (int tour = 0; tour < 4; ++tour)
            for (const int n : notes)
            {
                m->noteOn (n, 1.0f);
                r.ajouter (*m, 1500);
            }
        propre = propre && r.propre() && r.crete() > 0.05;
    }
    verifier (propre, nom + " : tout au maximum, de 44,1 a 192 kHz, reste borne");

    auto m = creer (48000.0);
    auto casse = fort;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    casse.eclat = casse.duree = casse.saturation = casse.espace = nan;
    casse.pieces[0] = { nan, nan, nan, nan };
    m->regler (casse, {});
    Rendu r;
    for (const int n : notes)
    {
        m->noteOn (n, 1.0f);
        r.ajouter (*m, 2000);
    }
    verifier (r.propre() && r.crete() > 0.05, nom + " : un reglage non fini est ignore");

    std::vector<float> g (512), d (512);
    allocations = 0;
    compter = true;
    for (int i = 0; i < 200; ++i)
    {
        m->regler (i % 2 == 0 ? fort : humus::ReglagesFrappes {}, {});
        m->noteOn (notes[static_cast<size_t> (i) % notes.size()], 0.7f);
        m->rendre (g.data(), d.data(), 512);
    }
    compter = false;
    verifier (allocations == 0, nom + " : aucune allocation en jouant", std::to_string (allocations));
}
/** Trouve a la relecture : un clic sur « Essayer » ne s'arretait jamais, la Saturation claquait, deux lectures differaient. */
void testsFxDeLaRelecture()
{
    std::string sansFin;
    for (const int note : { 36, 37, 38, 39, 40, 41, 42, 44, 45 })
    {
        auto m = fx (48000.0);
        m->transport (480.0, 4.0);
        m->essayer (note, 0.8f);
        Rendu r;
        r.ajouter (*m, 48000 * 16);
        if (r.crete (0, 48000 * 4) < 0.01 || r.crete (48000 * 15) > 0.0 || m->sonne())
            sansFin += std::to_string (note) + " ";
    }
    verifier (sansFin.empty(), "fx : chaque essai finit seul, en silence exact", sansFin);

    const auto plusGrandPas = [] (bool bouger, int note) {
        auto m = fx (48000.0);
        humus::ReglagesFrappes r;
        r.saturation = 1.0f;
        m->regler (r, {});
        m->noteOn (note, 0.9f);
        Rendu son;
        for (int i = 0; i < 40; ++i)
        {
            if (bouger)
            {
                r.saturation = i % 2 == 0 ? 1.0f : 0.0f;
                r.epaisseur = 1.0f - r.saturation;
                m->regler (r, {});
            }
            son.ajouter (*m, 1200);
        }
        double pas = 0.0;
        for (size_t i = 4800; i < son.g.size(); ++i)
            pas = std::max (pas, std::abs (static_cast<double> (son.g[i]) - son.g[i - 1]));
        return pas;
    };
    const double fixe = plusGrandPas (false, 44), mobile = plusGrandPas (true, 44);
    verifier (mobile < 2.0 * fixe, "fx : Saturation et Epaisseur bougent sans clic", std::to_string (fixe) + " " + std::to_string (mobile));

    auto m = fx (48000.0);
    Rendu un, deux;
    for (auto* r : { &un, &deux })
    {
        m->recommencer();
        m->noteOn (38, 0.8f);
        r->ajouter (*m, 48000 * 12);
    }
    verifier (un.g == deux.g, "fx : deux departs de lecture donnent le meme son");
}

/** Les kits viennent de la Drum Machine de Zomban : son son peut changer sans que Humus le sache. Chaque son de chaque kit
    a donc son empreinte dans tests/empreintes_batterie.txt (niveau, brillance, longueur). Un ecart ne bloque personne : il
    s'ecrit dans le resume du run. Seul un kit disparu ou un son devenu muet est un echec, les presets de Humus le jouent.
    Son change expres : `humus_frappes_tests --empreintes` reecrit le fichier. */
void testsEmpreintes (bool ecrire)
{
    struct Empreinte { double niveau, brillance, longueur; };
    const auto mesurer = [] (int kit, int note) {
        auto m = batterie (kit, 48000.0);
        m->noteOn (note, 0.8f);
        Rendu r;
        r.ajouter (*m, 48000);
        const double tout = r.efficace (0, 12000);
        double pente = 0.0;
        for (size_t i = 1; i < 12000; ++i)
            pente += std::pow (static_cast<double> (r.g[i]) - r.g[i - 1], 2.0);
        const double crete = r.crete();
        size_t fin = r.g.size();
        while (fin > 480 && r.crete (fin - 480, fin) < 0.1 * crete)
            fin -= 480;
        return Empreinte { db (tout), db (std::sqrt (pente / 24000.0) / std::max (tout, 1.0e-9)), static_cast<double> (fin) / 48.0 };
    };
    if (ecrire)
    {
        std::ofstream f (HUMUS_EMPREINTES);
        f << "# kit note niveau_dB brillance_dB longueur_ms (refait par humus_frappes_tests --empreintes)\n" << std::fixed << std::setprecision (1);
        for (int kit = 0; kit < humus::Batterie::nombreDeKits(); ++kit)
            for (const int note : notesDeCompost)
            {
                const auto e = mesurer (kit, note);
                f << humus::Batterie::identifiantDuKit (kit) << " " << note << " " << e.niveau << " " << e.brillance << " " << e.longueur << "\n";
            }
        std::printf ("empreintes ecrites : %s\n", HUMUS_EMPREINTES);
        return;
    }
    std::ifstream f (HUMUS_EMPREINTES);
    std::string ligne, perdus, changes;
    int lus = 0, ecarts = 0;
    while (std::getline (f, ligne))
    {
        std::istringstream mots (ligne);
        std::string id;
        int note = 0;
        Empreinte avant {};
        if (ligne.empty() || ligne[0] == '#' || ! (mots >> id >> note >> avant.niveau >> avant.brillance >> avant.longueur))
            continue;
        ++lus;
        const int kit = humus::Batterie::rangDuKit (id.c_str());
        const auto e = kit >= 0 ? mesurer (kit, note) : Empreinte { -240.0, 0.0, 0.0 };
        if (e.niveau < -60.0)
            perdus += id + " " + std::to_string (note) + ", ";
        else if (std::abs (e.niveau - avant.niveau) > 1.0 || std::abs (e.brillance - avant.brillance) > 1.5
                 || std::abs (e.longueur - avant.longueur) > 20.0 + 0.15 * avant.longueur)
        {
            ++ecarts;
            changes += "- kit " + id + ", note " + std::to_string (note) + " : niveau " + std::to_string (e.niveau - avant.niveau) + " dB, brillance "
                       + std::to_string (e.brillance - avant.brillance) + " dB, longueur " + std::to_string (e.longueur - avant.longueur) + " ms\n";
        }
    }
    verifier (lus > 0, "les empreintes des kits se lisent", std::to_string (lus));
    verifier (perdus.empty(), "chaque son des kits de la Drum Machine existe encore", perdus);
    std::printf ("info   sons de la Drum Machine changes depuis les empreintes : %d\n%s", ecarts, changes.c_str());
    if (const char* resume = std::getenv ("GITHUB_STEP_SUMMARY"); resume != nullptr && ecarts > 0)
        std::ofstream (resume, std::ios::app) << "### Humus : " << ecarts << " son(s) de la Drum Machine ont change\n\nLe role Batterie de Humus joue ces kits. Rien n'est bloque : "
                                                 "a ecouter dans Humus, puis `humus_frappes_tests --empreintes` pour en prendre acte.\n\n" << changes;
}
} // namespace

void* operator new (std::size_t taille)
{
    if (compter)
        ++allocations;
    if (void* p = std::malloc (taille == 0 ? 1 : taille))
        return p;
    throw std::bad_alloc();
}
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

int main (int argc, char** argv)
{
    if (argc > 1 && std::string (argv[1]) == "--empreintes")
    {
        testsEmpreintes (true);
        return 0;
    }
    testsEmpreintes (false);
    testsBatterie();
    testsKick();
    testsFx();
    testsFxDeLaRelecture();
    testsCommuns<humus::Batterie> ("batterie", [] (double fe) { return batterie (18, fe); }, { std::begin (notesDeCompost), std::end (notesDeCompost) });
    testsCommuns<humus::Fx> ("fx", [] (double fe) { return fx (fe); }, { 36, 37, 38, 39, 40, 41, 42, 44, 45 });
    std::printf (echecs == 0 ? "\nTout passe.\n" : "\n%d echec(s).\n", echecs);
    return echecs == 0 ? 0 : 1;
}
