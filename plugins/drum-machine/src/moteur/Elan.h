// L'elan : ce qui monte avant un coup (presnare, prekick, preperc). Deux pieces : VoixElan le joue, Devin sait quand.
// Rien n'est retarde : le Devin annonce le coup d'apres ceux deja joues, une a seize mesures plus tot.
#pragma once

#include "Voix.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace ddm
{
/** Le son qui monte. Il retient le dernier coup franc de la piste pour pouvoir le jouer a l'envers. */
class VoixElan
{
public:
    void prepare (double frequence)
    {
        sr = (float) frequence;
        taille = (int) (secondesMax * sr);
        pasFin = std::exp (-1.0f / (0.0007f * sr));
        for (auto& p : prises)
        {
            for (auto& t : p.son)
                t.assign ((size_t) taille, 0.0f);
            p.niveau.assign ((size_t) (taille / grain + 2), 0.0f);
        }
        for (auto& v : coups)
            v.prepare (frequence);
        reset();
    }

    void reset() noexcept
    {
        for (auto& p : prises)
            p.n = 0;
        ecrit = -1;
        reste = 0;
        dernierG = dernierD = finG = finD = 0.0f;
        for (auto& v : coups)
            v.arreter();
    }

    bool enCours() const noexcept { return reste > 0; }
    bool active() const noexcept { return reste > 0 || coups[0].active() || coups[1].active() || std::abs (finG) + std::abs (finD) > 1.0e-6f; }
    /** Vrai si une petite frappe lit encore un autre sample que celui-la. */
    bool litAutre (const float* s) const noexcept
    {
        return std::any_of (std::begin (coups), std::end (coups), [s] (const Voix& v) { return v.sample() != nullptr && v.sample() != s; });
    }

    /** Un vrai coup part : l'elan s'efface, et un coup franc devient la nouvelle prise. */
    void frappe (float force) noexcept
    {
        // Le motif a glisse de quelques millisecondes : cet elan annonce le coup suivant, on le laisse monter.
        if (reste <= 0 || total - reste >= (int) (0.012f * sr))
            couper();
        finPrise();
        if (force < 0.4f)
            return;
        ecrit = 1 - lue;
        prises[ecrit].n = 0;
        prises[ecrit].gain = 1.0f / std::pow (force, 1.35f);
    }

    /** Arrete l'elan. Ce qui sonnait redescend en deux millisecondes. */
    void couper() noexcept
    {
        if (reste > 0)
        {
            finG += dernierG;
            finD += dernierD;
            dernierG = dernierD = 0.0f;
            reste = 0;
        }
        for (auto& v : coups)
            v.couper (3.0f);
    }

    /** Le son de la piste a change : ses prises ne valent plus rien. */
    void oublier() noexcept
    {
        couper();
        ecrit = -1;
        for (auto& p : prises)
            p.n = 0;
    }

    /** Retient ce que la piste vient de jouer. */
    void retenir (const float* g, const float* d, int n) noexcept
    {
        if (ecrit < 0)
            return;
        auto& p = prises[ecrit];
        for (int i = 0; i < n; ++i)
        {
            if (p.n >= taille)
                return finPrise();
            p.son[0][(size_t) p.n] = g[i];
            p.son[1][(size_t) p.n] = d[i];
            auto& e = p.niveau[(size_t) (p.n / grain)];
            const float a = std::max (std::abs (g[i]), std::abs (d[i]));
            e = p.n % grain == 0 ? a : std::max (e, a);
            ++p.n;
        }
    }
    void finPrise() noexcept
    {
        if (ecrit >= 0 && prises[ecrit].n > (int) (0.03f * sr))
            lue = ecrit;
        ecrit = -1;
    }

    /** Part maintenant, pour un coup attendu dans `duree` echantillons. niveauSon : le poids du son de la piste. */
    void lancer (const Elan& e, int duree, float force, float niveauSon, float hzCible, float queueKick, uint32_t graine) noexcept
    {
        couper();
        el = e;
        queueHz = queueKick;
        laGraine = graine;
        // Le creux prend au plus la moitie de la montee : sur un elan court, il resterait seul.
        total = std::max (32, duree - std::min (duree / 2, (int) (std::clamp (e.creuxMs, 0.0f, 80.0f) * 0.001f * sr)));
        reste = total;
        gain = gainFrappes = dbGain (std::clamp (e.niveauDb, -60.0f, 12.0f)) * std::pow (std::clamp (force, 0.0f, 1.0f), 1.35f);
        niveau = niveauSon;
        hz = hzCible;
        rng.seed (graine * 2654435761u + 191u);
        rngD.seed (graine * 2246822519u + 397u);
        for (int i = 0; i < 4; ++i) { rng.next(); rngD.next(); }
        for (auto* q : { &f1, &f2, &f3, &f4 })
            q->reset();
        phase = 0.0f;
        frappesFaites = 0;
        if ((TypeElan) el.type == TypeElan::aspire)
        {
            if (ecrit >= 0 && prises[ecrit].n > (int) (0.03f * sr)) // la prise en cours suffit : on la fige
                finPrise();
            auto& p = prises[lue];
            crete = 1.0e-4f;
            for (int i = 0; i * grain < p.n; ++i)
                crete = std::max (crete, p.niveau[(size_t) i]);
            // Un son plus court que l'elan est lu un peu plus lentement, jusqu'a une octave : il monte de plus loin.
            vitesse = p.n > 0 ? std::clamp ((float) p.n / (float) total, 0.5f, 1.0f) : 1.0f;
        }
    }

    /** Ajoute n echantillons d'elan. Les reglages de la piste (et de son origine) servent aux petites frappes. */
    void rendre (float* g, float* d, int n, const Piste& p, const Macros& m, const Piste* mere, const Macros* mMere, Son2 son) noexcept
    {
        for (int i = 0; i < n && std::abs (finG) + std::abs (finD) > 1.0e-6f; ++i)
        {
            g[i] += finG;
            d[i] += finD;
            finG *= pasFin;
            finD *= pasFin;
        }
        if (std::abs (finG) + std::abs (finD) <= 1.0e-6f)
            finG = finD = 0.0f;

        const bool frappes = reste > 0 && (TypeElan) el.type == TypeElan::frappes;
        if (frappes || coups[0].active() || coups[1].active())
        {
            float x[64], y[64];
            const int nb = std::clamp ((int) el.coups, 1, 6);
            for (int fait = 0; fait < n;)
            {
                int bloc = std::min (n - fait, 64);
                if (frappes && reste > 0)
                {
                    // Chaque frappe part a son echantillon : le son ne depend pas de la taille des blocs.
                    if (frappesFaites < nb)
                    {
                        const int attente = (int) ((float) frappesFaites / (float) nb * (float) total) - (total - reste);
                        if (attente <= 0)
                            lancerFrappe (nb, p, m, mere, mMere, son);
                        else
                            bloc = std::min (bloc, attente);
                    }
                    bloc = std::min (bloc, reste);
                    reste -= bloc;
                }
                std::fill_n (x, bloc, 0.0f);
                std::fill_n (y, bloc, 0.0f);
                for (auto& v : coups)
                    v.rendre (x, y, bloc);
                if (frappes && reste == 0)
                    for (auto& v : coups)
                        v.couper (3.0f);
                for (int i = 0; i < bloc; ++i)
                {
                    g[fait + i] += x[i] * gainFrappes;
                    d[fait + i] += y[i] * gainFrappes;
                }
                fait += bloc;
            }
        }
        if (frappes)
            return;
        for (int i = 0; i < n && reste > 0; ++i, --reste)
        {
            const int age = total - reste;
            const float t = (float) age / (float) total;
            if (age % 16 == 0)
                regler (t);
            float l = 0.0f, r = 0.0f;
            switch ((int) el.type)
            {
                case (int) TypeElan::aspire:
                {
                    const auto& prise = prises[lue];
                    const float place = (float) (reste - 1) * vitesse;
                    const int k = (int) place;
                    if (k + 1 < prise.n)
                    {
                        const float f = place - (float) k;
                        // La queue remonte : un son qui s'eteint vite monte quand meme sur toute la longueur.
                        const float w = (place - (float) (k / grain * grain)) / (float) grain;
                        const float env = melange (prise.niveau[(size_t) (k / grain)], (k / grain + 1) * grain < prise.n ? prise.niveau[(size_t) (k / grain + 1)] : 0.0f, w);
                        const float q = prise.gain * std::pow (crete / std::max (env, crete * 0.002f), 0.55f) * t * std::sqrt (t);
                        f1.traite (melange (prise.son[0][(size_t) k], prise.son[0][(size_t) k + 1], f) * q);
                        f2.traite (melange (prise.son[1][(size_t) k], prise.son[1][(size_t) k + 1], f) * q);
                        l = f1.bas;
                        r = f2.bas;
                    }
                    break;
                }
                case (int) TypeElan::souffle:
                {
                    const float a = rng.bi(), b = melange (a, rngD.bi(), 0.7f);
                    f1.traite (a);
                    f2.traite (b);
                    const float q = niveau * 5.0f * t * t * std::sqrt (t);
                    l = f1.bande * q;
                    r = f2.bande * q;
                    break;
                }
                case (int) TypeElan::montee:
                {
                    // Timbre a gauche : la note monte vers le son ; a droite, elle descend dessus.
                    const float ecart = (el.timbre - 0.5f) * 48.0f;
                    phase += hz * std::pow (2.0f, ecart * (1.0f - t) * (1.0f - t) / 12.0f) / sr;
                    phase -= std::floor (phase);
                    const float s = std::sin (deuxPi * phase);
                    l = r = (s + 0.12f * s * s * s) * niveau * 2.6f * t * t;
                    break;
                }
                default: break;
            }
            const float bord = std::min (1.0f, (float) reste / (0.0025f * sr));
            dernierG = l * gain * bord;
            dernierD = r * gain * bord;
            g[i] += dernierG;
            d[i] += dernierD;
        }
    }

private:
    static constexpr float secondesMax = 1.0f;
    static constexpr int grain = 128;
    struct Prise { std::vector<float> son[2], niveau; int n = 0; float gain = 1.0f; };

    void lancerFrappe (int nb, const Piste& p, const Macros& m, const Piste* mere, const Macros* mMere, Son2 son) noexcept
    {
        Frappe f;
        f.force = nb == 1 ? 0.6f : 0.32f + 0.38f * (float) frappesFaites / (float) (nb - 1);
        f.duree = std::clamp ((float) total / (float) nb / (0.18f * sr), 0.15f, 1.0f);
        f.demiTons = (el.timbre - 0.5f) * 14.0f;
        f.queueHz = queueHz;
        f.graine = laGraine + (uint32_t) frappesFaites * 7919u;
        coups[1 - prochaine].couper (3.0f);
        coups[prochaine].lancer (p, m, mere, mMere, f, son);
        prochaine = 1 - prochaine;
        ++frappesFaites;
    }

    void regler (float t) noexcept
    {
        if ((TypeElan) el.type == TypeElan::aspire)
        {
            f1.regle (sr, expo (300.0f, expo (1200.0f, 19000.0f, el.timbre), std::sqrt (t)), 0.8f);
            f2 = copieReglage (f1, f2);
        }
        else if ((TypeElan) el.type == TypeElan::souffle)
        {
            f1.regle (sr, expo (expo (180.0f, 900.0f, el.timbre), expo (1400.0f, 11000.0f, el.timbre), t), 0.9f + 1.4f * t);
            f2 = copieReglage (f1, f2);
        }
    }
    static Svf copieReglage (const Svf& de, Svf vers) noexcept
    {
        vers.a1 = de.a1;
        vers.a2 = de.a2;
        vers.a3 = de.a3;
        vers.k = de.k;
        return vers;
    }

    float sr = 48000.0f;
    int taille = 0;
    Prise prises[2];
    int ecrit = -1, lue = 0; // prise en cours d'ecriture (-1 : aucune), prise complete
    Voix coups[2]; // les petites frappes, une sur deux
    int prochaine = 0;
    float dernierG = 0.0f, dernierD = 0.0f, finG = 0.0f, finD = 0.0f, pasFin = 0.99f; // la descente d'un elan coupe
    float gainFrappes = 1.0f, queueHz = 0.0f;
    uint32_t laGraine = 1;
    Elan el;
    int total = 1, reste = 0, frappesFaites = 0;
    float gain = 1.0f, niveau = 0.1f, hz = 200.0f, crete = 1.0f, vitesse = 1.0f, phase = 0.0f;
    Svf f1, f2, f3, f4;
    droz::Rng rng, rngD;
};

//==============================================================================
/** Retient les coups d'une piste (dates en noires) et annonce le suivant : la periode (boucle de l'hote, 1, 2 ou 4
    mesures) qui explique le mieux la derniere mesure. */
class Devin
{
public:
    void oublier() noexcept { n = 0; debut = 1.0e18; boucle = 0.0; cran = -1; laPeriode = 0.0; parcouru = 0.0; finBoucle = 1.0e18; }
    /** Le transport saute. Retour de boucle (un nombre entier de temps en arriere) : le passe glisse avec lui et la
        fonction rend vrai. Autre saut : tout est oublie. */
    bool sauter (double ecart) noexcept
    {
        if (ecart > -0.2 || std::abs (ecart - std::round (ecart * 2.0) * 0.5) > 0.03)
        {
            oublier();
            return false;
        }
        for (int i = 0; i < nbMax; ++i)
            dates[(size_t) i] += ecart;
        debut += ecart;
        parcouru += std::round (-ecart * 2.0) * 0.5; // une boucle courte avance quand meme dans la phrase
        finBoucle = -1.0; // connue au prochain `depuis`
        boucle = -ecart;
        cran = -1;
        return true;
    }
    void noter (double date, float force) noexcept
    {
        debut = std::min (debut, date);
        dates[(size_t) (n % nbMax)] = date;
        forces[(size_t) (n % nbMax)] = force;
        ++n;
    }
    /** Le transport tourne depuis cette date (meme sans coup). */
    void depuis (double date) noexcept
    {
        debut = std::min (debut, date);
        if (finBoucle < 0.0)
            finBoucle = date + boucle;
        else if (date > finBoucle + 0.3) // sorti de la boucle : la position du morceau fait foi
        {
            parcouru = 0.0;
            finBoucle = 1.0e18;
            boucle = std::round (boucle * 2.0) * 0.5;
        }
    }

    /** Un coup franc attendu dans [de, a[ ? Rien si un autre coup de la piste tombe dans les `libre` noires d'avant. */
    bool attendu (double de, double a, double maintenant, double mesure, double libre, double& date, float& force) noexcept
    {
        // La periode se recalcule a chaque double croche : meme reponse a toute taille de bloc.
        if (const auto k = (int64_t) std::floor (maintenant * 4.0); k != cran || cran < 0)
        {
            cran = k;
            laPeriode = periode ((double) k * 0.25 - 0.2, mesure); // un peu avant : hors des pas, et deja joue a toute taille de bloc
        }
        const double p = laPeriode;
        if (p <= 0.0)
            return false;
        int trouve = -1;
        for (int i = 0; i < std::min (n, nbMax); ++i)
            if (const double t = dates[(size_t) i] + p; t >= de && t < a && forces[(size_t) i] >= 0.45f && (trouve < 0 || t < dates[(size_t) trouve] + p))
                trouve = i;
        if (trouve < 0)
            return false;
        date = dates[(size_t) trouve] + p;
        force = forces[(size_t) trouve];
        for (int i = 0; i < std::min (n, nbMax); ++i)
            if (const double t = dates[(size_t) i] + p; i != trouve && t > date - libre + 0.02 && t < date - 0.02)
                return false;
        return true;
    }

    /** La place d'un coup annonce dans la phrase, de 0 (le premier a meriter un elan) a 1 (le dernier). L'elan part si
        ce rang ne depasse pas la presence. Fins de phrase d'abord, puis l'entree d'une phrase, puis le reste.
        Meme endroit du morceau, meme reponse ; d'une phrase a l'autre, l'ordre bouge un peu.
        `barre` : debut d'une mesure proche (la signature a pu changer en route). */
    float rang (double date, double maintenant, double mesure, double barre, uint32_t graine) const noexcept
    {
        const double cellule = std::floor (maintenant * 4.0) * 0.25; // meme reponse a toute taille de bloc
        const double tours = tourne (cellule);
        const double t = date + tours + 0.02 - barre; // un coup un peu en avance compte pour son temps
        const double plein = std::floor (t / mesure), dedans = t - plein * mesure;
        const auto m = (int64_t) (std::floor (barre / mesure + 0.1) + plein);
        const int huit = (int) (((m % 8) + 8) % 8);
        bool dernier = true; // aucun coup franc attendu plus tard dans la mesure
        for (int i = 0; i < std::min (n, nbMax); ++i)
        {
            // Ce qui n'a pas encore ete joue se lit une periode plus tot
            const double q = dates[(size_t) i], vu = cellule - 0.5, de = date + 0.05, a = date + mesure - dedans;
            const bool une = q <= vu && q + laPeriode > de && q + laPeriode < a;
            const bool deux = q + laPeriode > vu && q + 2.0 * laPeriode > de && q + 2.0 * laPeriode < a;
            if (forces[(size_t) i] >= 0.45f && (une || deux))
                dernier = false;
        }
        return place (date + tours, huit, dedans, dernier, graine);
    }
    /** Le meme rang pour un coup annonce par le Drum Sequencer. fin : le dernier vrai coup de la phrase. */
    float rangAnnonce (double date, bool fin, double maintenant, double mesure, double barre, uint32_t graine) const noexcept
    {
        if (fin)
            return 0.04f;
        const double tours = tourne (maintenant), t = date + tours + 0.02 - barre;
        const double plein = std::floor (t / mesure), dedans = t - plein * mesure;
        const auto m = (int64_t) (std::floor (barre / mesure + 0.1) + plein);
        return place (date + tours, (int) (((m % 8) + 8) % 8), dedans, dedans >= 0.5 * mesure, graine);
    }

    /** Sans le Drum Sequencer, on ne sait que le passe : vrai si le coup prevu est tres probablement un vrai coup.
        Non si le motif vient de changer (fill), si un roll l'entoure, si le coup n'a ete joue qu'une fois (il vient
        peut-etre d'un fill), ou en fin de phrase si les huit mesures d'avant ne l'avaient pas a la meme place. */
    bool sur (double date, double maintenant, double mesure, double barre) const noexcept
    {
        const double cellule = std::floor (maintenant * 4.0) * 0.25; // meme reponse a toute taille de bloc
        const int nb = std::min (n, nbMax);
        auto poids = [this] (int i) { return forces[(size_t) i] >= 0.45f ? 2 : 1; }; // un coup franc compte pour deux ghosts
        int imprevus = 0, avant = 0, apres = 0;
        for (int i = 0; i < nb; ++i)
        {
            const double q = dates[(size_t) i], a = q + laPeriode;
            if (q > cellule - 1.2 && q <= cellule - 0.2 && ! existe (q - laPeriode, 0.0f))
                imprevus += poids (i);
            if (a > cellule - 1.2 && a <= cellule - 0.2 && poids (i) == 2 && ! existe (a, 0.0f))
                imprevus += 2; // le coup prevu n'est pas venu
            avant += a > date - 0.55 && a < date - 0.02 ? poids (i) : 0;
            apres += a > date + 0.02 && a < date + 0.55 ? poids (i) : 0;
        }
        if (imprevus >= 2 || avant >= 4 || apres >= 4)
            return false;
        if (std::abs (laPeriode - boucle) > 0.01)
        {
            bool connu = false, confirme = false;
            for (const double p : { mesure, 2.0 * mesure, 4.0 * mesure })
                if (std::abs (p - laPeriode) > 0.01 && couvre (date - p))
                {
                    connu = true;
                    confirme = confirme || existe (date - p, 0.45f);
                }
            if (connu && ! confirme)
                return false;
        }
        const auto m = (int64_t) (std::floor (barre / mesure + 0.1) + std::floor ((date + tourne (cellule) + 0.02 - barre) / mesure));
        if (((m % 4) + 4) % 4 != 3)
            return true;
        const double phrase = 8.0 * mesure;
        if (! couvre (date - phrase - 0.55))
            return false; // on ne connait pas encore cette fin de phrase
        int autour = 0;
        for (int i = 0; i < nb; ++i)
            autour += std::abs (dates[(size_t) i] - date + phrase) < 0.55 ? poids (i) : 0;
        return existe (date - phrase, 0.45f) && autour < 6;
    }

private:
    static constexpr int nbMax = 256;

    /** Noires deja parcourues en boucle, a ajouter a la position de l'hote. */
    double tourne (double maintenant) const noexcept { return std::floor (maintenant * 4.0) * 0.25 >= finBoucle - 0.03 ? 0.0 : parcouru; }

    static float place (double date, int huit, double dedans, bool dernier, uint32_t graine) noexcept
    {
        static constexpr float fins[] = { 0.52f, 0.28f, 0.44f, 0.12f, 0.48f, 0.2f, 0.4f, 0.04f };
        float r = dernier ? fins[huit] : 0.58f + 0.35f * (1.0f - fins[huit]);
        if (dedans < 0.1 && huit % 4 == 0) // le coup qui ouvre la phrase
            r = huit == 0 ? 0.06f : 0.16f;
        droz::Rng h;
        h.seed ((uint32_t) std::llround (date * 4.0) * 2654435761u + graine * 40503u + 11u);
        h.next();
        h.next();
        return std::clamp (r + 0.08f * h.bi(), 0.0f, 1.0f);
    }

    bool existe (double date, float force) const noexcept
    {
        for (int i = 0; i < std::min (n, nbMax); ++i)
            if (std::abs (dates[(size_t) i] - date) < 0.04 && forces[(size_t) i] >= force)
                return true;
        return false;
    }
    /** Vrai si tout ce qui a ete joue depuis cette date est encore en memoire. */
    bool couvre (double date) const noexcept
    {
        return debut <= date + 0.6 && (n < nbMax || dates[(size_t) (n % nbMax)] <= date);
    }

    double periode (double maintenant, double mesure) const noexcept
    {
        double mieux = 0.0;
        float note = 0.0f;
        const double essais[] = { boucle, mesure, 2.0 * mesure, 4.0 * mesure };
        for (const double p : essais)
        {
            if (p < 0.24 || p > 64.0 || maintenant - p < debut - 0.23)
                continue;
            float s = 0.5f; // pas encore de quoi comparer
            const double fen = std::min (mesure, maintenant - p - debut);
            if (fen > 0.9 * mesure)
            {
                int a = 0, b = 0, communs = 0;
                for (int i = 0; i < std::min (n, nbMax); ++i)
                {
                    const double t = dates[(size_t) i];
                    a += t > maintenant - fen && t <= maintenant ? 1 : 0;
                    if (t > maintenant - p - fen && t <= maintenant - p)
                    {
                        ++b;
                        for (int j = 0; j < std::min (n, nbMax); ++j)
                            if (std::abs (dates[(size_t) j] - t - p) < 0.04)
                            {
                                ++communs;
                                break;
                            }
                    }
                }
                s = a + b > 0 ? 2.0f * (float) communs / (float) (a + b) : 0.5f;
            }
            if (s > note + 0.05f)
            {
                note = s;
                mieux = p;
            }
        }
        return note >= 0.4f ? mieux : 0.0;
    }

    std::array<double, nbMax> dates {};
    std::array<float, nbMax> forces {};
    int n = 0;
    double debut = 1.0e18, boucle = 0.0, laPeriode = 0.0, parcouru = 0.0, finBoucle = 1.0e18;
    int64_t cran = -1;
};
} // namespace ddm
