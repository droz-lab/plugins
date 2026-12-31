#include "Moteur.h"
#include "Usine.h"

#include <cstring>

namespace ddm
{
using S = droz::kit::Son;

static bool estTom (S s) noexcept { return s == S::tom || s == S::tomAigu || s == S::tomBasse; }
static float hauteurTom (S s) noexcept { return s == S::tomAigu ? 5.0f : s == S::tomBasse ? -5.0f : 0.0f; }

void Moteur::reset() noexcept
{
    for (auto& e : etats)
    {
        for (auto& v : e.voix)
            v.arreter();
        e.elan.reset();
        e.attente = 0;
        reposer (e);
        e.coups = 0;
        e.queue = 0;
        e.pose = false;
    }
    reverb.reset();
    delai.reset();
    compteur = 0;
    pose = false;
    ecritBasse = Vues::nbBasse;
}

void Moteur::reposer (Etat& e) noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        e.filtre[c].reset();
        e.coupeBas[c].reset();
        e.disto[c].reset();
        e.clip[c].reset();
        e.grave[c] = e.tenu[c] = 0.0f;
    }
    e.vite = e.lent = 0.0f;
    e.phaseSale = 1.0f;
}

void Moteur::configurer (const Reglages& r, const Samples& s, uint32_t gen) noexcept
{
    for (int i = 0; i < nbPistes; ++i)
        for (auto& v : etats[(size_t) i].voix)
            if ((v.sample() != nullptr && v.sample() != s[(size_t) i].g) || (r.pistes[(size_t) i].active == 0 && v.active()))
                v.couper (4.0f);
    for (int i = 0; i < nbPistes; ++i)
    {
        const auto &p = reglages.pistes[(size_t) i], &q = r.pistes[(size_t) i];
        if (p.active != q.active || p.machine != q.machine || p.variante != q.variante || std::strncmp (p.nom, q.nom, sizeof (p.nom)) != 0 || samples[(size_t) i].g != s[(size_t) i].g)
        {
            etats[(size_t) i].elan.oublier();
            etats[(size_t) i].attente = 0;
        }
    }
    reglages = r;
    samples = s;
    generation = gen;
}

int Moteur::pisteDeNote (int note, float& transpose) const noexcept
{
    transpose = 0.0f;
    const auto& p = reglages.pistes;
    for (int i = 0; i < nbPistes; ++i)
        if (p[(size_t) i].active != 0 && p[(size_t) i].note == note)
            return i;
    S s;
    if (! droz::kit::sonDeNote (note, s))
        return -1;
    for (int i = 0; i < nbPistes; ++i)
        if (p[(size_t) i].active != 0 && p[(size_t) i].son == s)
            return i;
    if (estTom (s))
        for (int i = 0; i < nbPistes; ++i)
            if (p[(size_t) i].active != 0 && estTom (p[(size_t) i].son))
            {
                transpose = hauteurTom (s) - hauteurTom (p[(size_t) i].son);
                return i;
            }
    for (int i = 0; i < nbPistes; ++i)
        if (p[(size_t) i].active != 0 && p[(size_t) i].varianteDe < 0 && p[(size_t) i].groupe == droz::kit::groupeParDefaut (s))
            return i;
    return -1;
}

void Moteur::note (int n, float force, float demiTons, float duree) noexcept
{
    float t = 0.0f;
    const int p = pisteDeNote (n, t);
    if (p >= 0)
        jouer (p, force, demiTons + t, duree);
}

float Moteur::queueImposee (int i) const noexcept
{
    const auto& p = reglages.pistes[(size_t) i];
    if (kit.tonique < 0 || (p.machine != Machine::kick && p.machine != Machine::kickFantome))
        return 0.0f;
    const int m = p.varianteDe;
    const bool lie = m >= 0 && m < nbPistes && m != i && reglages.pistes[(size_t) m].active != 0;
    if ((lie ? reglages.pistes[(size_t) m] : p).kick.suitTonalite == 0)
        return 0.0f;
    return queueSurTonique (hauteurKick (params[(size_t) (lie ? m : i)].macros[0]), kit.tonique);
}

void Moteur::jouer (int i, float force, float demiTons, float duree, int coucheSeule) noexcept
{
    if (i < 0 || i >= nbPistes || reglages.pistes[(size_t) i].active == 0)
        return;
    const auto& p = reglages.pistes[(size_t) i];
    auto& e = etats[(size_t) i];
    for (int j = 0; j < nbPistes; ++j)
    {
        const auto& q = reglages.pistes[(size_t) j];
        if (j != i && ((q.coupePistes >> i & 1) != 0 || q.coupePar == i || (q.coupePar >= 0 && q.son == S::hatOuvert && (p.son == S::hatPedale || p.son == S::hatFerme))))
            for (auto& v : etats[(size_t) j].voix)
                v.couper (12.0f);
    }

    const bool grosKick = p.machine == Machine::kick || p.machine == Machine::kickFantome;
    Frappe f;
    f.force = std::clamp (force, 0.0f, 1.0f);
    f.demiTons = demiTons;
    f.duree = duree * expo (1.0f, 0.14f, std::clamp (kit.court, 0.0f, 1.0f)) * (grosKick ? 1.0f - 0.6f * std::clamp (kit.basse, 0.0f, 1.0f) : 1.0f);
    f.graine = (uint32_t) (i + 1) * 2654435761u ^ (e.coups * 40503u + 977u);
    ++e.coups;

    e.voix[(size_t) (1 - e.prochaine)].couper (3.0f);
    auto& v = e.voix[(size_t) e.prochaine];
    e.prochaine = 1 - e.prochaine;
    e.elan.frappe (coucheSeule < 0 ? force : 0.0f);
    v.coucheSeule = coucheSeule;
    const int m = p.varianteDe;
    const Piste* mere = m >= 0 && m < nbPistes && m != i && reglages.pistes[(size_t) m].active != 0 ? &reglages.pistes[(size_t) m] : nullptr;
    f.queueHz = queueImposee (i);
    v.lancer (p, params[(size_t) i].macros, mere, mere != nullptr ? &params[(size_t) m].macros : nullptr, f, samples[(size_t) i]);

    vues.forces[(size_t) i].store (f.force, std::memory_order_relaxed);
    vues.frappes[(size_t) i].fetch_add (1, std::memory_order_release);
    if (p.machine == Machine::kick)
    {
        ecritBasse = 0;
        comptBasse = 0;
        sommeBasse = 0.0f;
    }
}

int Moteur::elanDeNote (int note) const noexcept
{
    for (int i = 0; i < nbPistes; ++i)
        if (elanPret (i) && elanDe (i).note == note)
            return i;
    return -1;
}

void Moteur::couperElans() noexcept
{
    for (auto& e : etats)
        if (e.annonce && e.elan.enCours())
            e.elan.couper();
}

void Moteur::couperElan (int i) noexcept
{
    if (auto& e = etats[(size_t) i]; e.annonce && e.elan.enCours())
        e.elan.couper();
}

void Moteur::elan (int i, int echantillons, float force, bool frapper, bool annonce, uint32_t graine) noexcept
{
    if (i < 0 || i >= nbPistes || ! elanPret (i))
        return;
    const auto& p = reglages.pistes[(size_t) i];
    auto& e = etats[(size_t) i];
    const auto& m = params[(size_t) i].macros;
    float hz = 220.0f; // la note vers laquelle glisse le type Montee
    const float queue = queueImposee (i);
    if (queue > 0.0f)
        hz = queue;
    else if (p.machine == Machine::kick)
        hz = hauteurKick (m[0]);
    else if (p.machine == Machine::kickFantome) // meme hauteur que Voix::lancer : le kick d'origine, dose par Lien
    {
        const int o = p.varianteDe;
        const bool lie = o >= 0 && o < nbPistes && o != i && reglages.pistes[(size_t) o].active != 0;
        hz = hauteurKick (melange (0.38f, lie ? params[(size_t) o].macros[0] : 0.38f, m[5]));
    }
    else if (p.machine == Machine::snare)
        hz = expo (130.0f, 520.0f, m[0]);
    else if (p.machine == Machine::peau)
        hz = expo (peaux[p.variante % nbPeaux].hzMin, peaux[p.variante % nbPeaux].hzMax, m[0]);
    else if (p.machine == Machine::lame)
        hz = expo (lames[p.variante % nbLames].hzMin, lames[p.variante % nbLames].hzMax, m[0]);
    e.elan.lancer (p.elan, echantillons, force, dbGain (usine::poidsVise (p.son, p.machine)), hz, queue, (uint32_t) (i + 1) * 2654435761u ^ ((annonce ? graine : e.coups) * 40503u + 31u));
    e.annonce = annonce;
    e.attente = frapper ? std::max (1, echantillons) : 0;
    e.forceAttente = force;
}

void Moteur::controler() noexcept
{
    const float a = pose ? lisse : 1.0f;
    auto va = [a] (float& x, float cible) { if (! std::isfinite (cible)) return; if (! std::isfinite (x)) x = cible; x += a * (cible - x); if (std::abs (x - cible) < 1.0e-4f) x = cible; };
    va (k.filtre, kit.filtre);
    va (k.disto, kit.disto);
    va (k.clipper, kit.clipper);
    va (k.punch, kit.punch);
    va (k.grave, kit.grave);
    va (k.sale, kit.sale);
    va (k.loin, kit.loin);
    va (k.largeur, kit.largeur);
    va (k.basse, kit.basse);
    volume1 = pose ? k.volume : kit.volume;
    va (k.volume, kit.volume);

    const float af = std::abs (k.filtre);
    mixFiltre = std::min (1.0f, af * 25.0f);
    hzFiltre = k.filtre < 0.0f ? expo (18000.0f, 110.0f, af) : expo (22.0f, 7000.0f, af);
    mixBasse = std::min (1.0f, k.basse * 25.0f);
    hzBasse = expo (25.0f, 190.0f, k.basse);
    gainGrave = dbGain (k.grave * (k.grave < 0.0f ? 15.0f : 8.0f)) - 1.0f;
    coefGrave = 1.0f - std::exp (-deuxPi * 105.0f / sr);
    gDisto = dbGain (k.disto * 32.0f);
    cDisto = std::pow (gDisto, -0.62f);
    mixDisto = std::min (1.0f, k.disto * 12.0f);
    seuil = dbGain (-4.0f - 20.0f * k.clipper);
    cClip = std::pow (seuil, -0.45f);
    mixClip = std::min (1.0f, k.clipper * 25.0f);
    pasSale = std::min (1.0f, expo (44000.0f, 4500.0f, k.sale) / sr);
    crans = std::pow (2.0f, 11.0f - 7.0f * k.sale);
    mixSale = std::min (1.0f, k.sale * 12.0f);
    vA = 1.0f - std::exp (-1.0f / (0.0006f * sr));
    vR = 1.0f - std::exp (-1.0f / (0.030f * sr));
    lA = 1.0f - std::exp (-1.0f / (0.022f * sr));
    lR = vR;

    bool solo = false;
    for (int i = 0; i < nbPistes; ++i)
        solo = solo || (params[(size_t) i].solo && reglages.pistes[(size_t) i].active != 0);
    for (int i = 0; i < nbPistes; ++i)
    {
        auto& e = etats[(size_t) i];
        const auto& p = params[(size_t) i];
        const bool grosKick = reglages.pistes[(size_t) i].groupe == droz::kit::gKick;
        const bool muette = p.muette || (solo && ! p.solo);
        const float gain = muette ? 0.0f : p.niveau * dbGain (-k.loin * (grosKick ? 2.0f : 7.0f));
        const float angle = (std::clamp (p.pan, -1.0f, 1.0f) + 1.0f) * pi * 0.25f;
        const float cG = gain * std::cos (angle) * 1.41421356f, cD = gain * std::sin (angle) * 1.41421356f;
        const float cR = muette ? 0.0f : p.niveau * std::min (1.2f, p.reverb * p.reverb + k.loin * (grosKick ? 0.18f : 0.75f));
        const float cE = muette ? 0.0f : p.niveau * p.delai * p.delai;
        const float b = e.pose ? lisse : 1.0f;
        auto vers = [b] (float& x, float& avant, float cible) {
            if (! std::isfinite (cible))
                cible = 0.0f;
            if (! std::isfinite (x))
                x = cible;
            avant = b >= 1.0f ? cible : x;
            x += b * (cible - x);
            if (std::abs (x - cible) < 1.0e-5f)
                x = cible;
        };
        vers (e.gG, e.gG1, cG);
        vers (e.gD, e.gD1, cD);
        vers (e.eR, e.eR1, cR);
        vers (e.eD, e.eD1, cE);
        e.pose = true;
        for (int c = 0; c < 2; ++c)
        {
            if (mixFiltre > 0.0f)
            {
                e.filtre[c].regle (sr, hzFiltre, 1.1f);
            }
            if (mixBasse > 0.0f)
                e.coupeBas[c].regle (sr, hzBasse, 0.707f);
        }
    }
    reverb.regler (kit.taille, kit.ton);
    delai.regler (kit.secondesDelai, kit.retour);
    pose = true;
}

void Moteur::traiter (Etat& e, bool grosKick, float* g, float* d, int n) noexcept
{
    float* x[2] = { g, d };
    if (std::abs (k.punch) > 0.0f)
        for (int i = 0; i < n; ++i)
        {
            const float c = std::max (std::abs (g[i]), std::abs (d[i]));
            e.vite += (c > e.vite ? vA : vR) * (c - e.vite);
            e.lent += (c > e.lent ? lA : lR) * (c - e.lent);
            const float ecart = std::clamp ((e.vite + 1.0e-4f) / (e.lent + 1.0e-4f), 1.0f, 8.0f); // 1 = tenue, plus = attaque
            const float q = std::pow (ecart, k.punch * (k.punch > 0.0f ? 0.42f : 0.7f));
            g[i] *= q;
            d[i] *= q;
        }
    for (int c = 0; c < 2; ++c)
    {
        float* y = x[c];
        if (std::abs (gainGrave) > 0.0f)
            for (int i = 0; i < n; ++i)
            {
                e.grave[c] += coefGrave * (y[i] - e.grave[c]);
                y[i] += gainGrave * e.grave[c];
            }
        if (mixDisto > 0.0f)
            for (int i = 0; i < n; ++i)
                y[i] += mixDisto * (e.disto[c].tanh (y[i] * gDisto) * cDisto - y[i]);
        if (mixClip > 0.0f)
            for (int i = 0; i < n; ++i)
                y[i] += mixClip * (e.clip[c].clip (y[i] / seuil) * seuil * cClip - y[i]);
    }
    if (mixSale > 0.0f)
        for (int i = 0; i < n; ++i)
        {
            e.phaseSale += pasSale;
            if (e.phaseSale >= 1.0f)
            {
                e.phaseSale -= std::floor (e.phaseSale);
                e.tenu[0] = std::round (g[i] * crans) / crans;
                e.tenu[1] = std::round (d[i] * crans) / crans;
            }
            g[i] += mixSale * (e.tenu[0] - g[i]);
            d[i] += mixSale * (e.tenu[1] - d[i]);
        }
    for (int c = 0; c < 2; ++c)
    {
        float* y = x[c];
        if (mixFiltre > 0.0f)
            for (int i = 0; i < n; ++i)
            {
                e.filtre[c].traite (y[i]);
                y[i] += mixFiltre * ((k.filtre < 0.0f ? e.filtre[c].bas : e.filtre[c].haut) - y[i]);
            }
        if (mixBasse > 0.0f && ! grosKick)
            for (int i = 0; i < n; ++i)
            {
                e.coupeBas[c].traite (y[i]);
                y[i] += mixBasse * (e.coupeBas[c].haut - y[i]);
            }
    }
    if (std::abs (k.largeur - 1.0f) > 0.0f)
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (g[i] + d[i]), s = 0.5f * (g[i] - d[i]) * k.largeur;
            g[i] = m + s;
            d[i] = m - s;
        }
}

void Moteur::rendre (float* const (*sorties)[2], int n, const float* basse, double phaseMesure, double pasMesure) noexcept
{
    for (int fait = 0; fait < n;)
    {
        const int debut = (int) (compteur % (uint32_t) pas);
        if (debut == 0)
            controler();
        const int bloc = std::min (n - fait, pas - debut);

        float deG[pas] {}, deD[pas] {}, reG[pas] {}, reD[pas] {};
        float groupes[droz::kit::maxGroupes] {};
        for (int i = 0; i < nbPistes; ++i)
        {
            auto& e = etats[(size_t) i];
            if (e.attente > 0 && (e.attente -= bloc) <= 0)
            {
                e.attente = 0;
                jouer (i, e.forceAttente, 0.0f, 1.0f);
            }
            const bool sonne = e.voix[0].active() || e.voix[1].active() || e.elan.active();
            if (! sonne && e.queue <= 0)
            {
                e.crete *= 0.99f;
                continue;
            }
            float g[pas] {}, d[pas] {};
            for (auto& v : e.voix)
                v.rendre (g, d, bloc);
            const auto& p = reglages.pistes[(size_t) i];
            if (p.elan.type != 0 || e.elan.active())
            {
                e.elan.retenir (g, d, bloc);
                const int m = p.varianteDe;
                const bool lie = m >= 0 && m < nbPistes && m != i && reglages.pistes[(size_t) m].active != 0;
                e.elan.rendre (g, d, bloc, p, params[(size_t) i].macros, lie ? &reglages.pistes[(size_t) m] : nullptr, lie ? &params[(size_t) m].macros : nullptr, samples[(size_t) i]);
            }
            traiter (e, p.groupe == droz::kit::gKick, g, d, bloc);
            if (sonne)
                e.queue = (int) (0.12f * sr);
            else if ((e.queue -= bloc) <= 0)
                reposer (e);

            const int bus = p.sortie < nbBus && sorties[p.sortie][0] != nullptr ? p.sortie : 0;
            float* sG = sorties[bus][0];
            float* sD = sorties[bus][1];
            float crete = 0.0f;
            for (int j = 0; j < bloc; ++j)
            {
                const float t = (float) (debut + j + 1) / (float) pas;
                const float a = g[j], b = d[j];
                const float l = a * (e.gG1 + (e.gG - e.gG1) * t), r = b * (e.gD1 + (e.gD - e.gD1) * t);
                sG[fait + j] += l;
                sD[fait + j] += r;
                const float er = e.eR1 + (e.eR - e.eR1) * t, ed = e.eD1 + (e.eD - e.eD1) * t;
                reG[j] += a * er;
                reD[j] += b * er;
                deG[j] += a * ed;
                deD[j] += b * ed;
                crete = std::max (crete, std::max (std::abs (l), std::abs (r)));
            }
            e.crete = std::max (crete, e.crete * 0.995f);
            auto& pg = groupes[p.groupe % droz::kit::maxGroupes];
            pg = std::max (pg, crete);
        }
        for (int i = 0; i < nbPistes; ++i)
            vues.cretes[(size_t) i].store (etats[(size_t) i].crete, std::memory_order_relaxed);

        float* mG = sorties[0][0];
        float* mD = sorties[0][1];
        for (int j = 0; j < bloc; ++j)
        {
            float dg = 0.0f, dd = 0.0f;
            delai.traite (deG[j], deD[j], dg, dd);
            mG[fait + j] += dg;
            mD[fait + j] += dd;
            reverb.traite (reG[j] + dg * 0.15f, reD[j] + dd * 0.15f, mG[fait + j], mD[fait + j]);
        }
        float crete = 0.0f;
        bool fini = true;
        for (int b = 0; b < nbBus; ++b)
            for (int c = 0; c < 2; ++c)
                if (float* y = sorties[b][c]; y != nullptr)
                    for (int j = 0; j < bloc; ++j)
                    {
                        const float t = (float) (debut + j + 1) / (float) pas;
                        const float v = doux (y[fait + j] * (volume1 + (k.volume - volume1) * t));
                        fini = fini && std::isfinite (v);
                        y[fait + j] = v;
                        crete = std::max (crete, std::abs (v));
                    }
        if (! fini) // ne doit jamais arriver : on repart propre plutot que d'envoyer du bruit
        {
            for (int b = 0; b < nbBus; ++b)
                for (int c = 0; c < 2; ++c)
                    if (sorties[b][c] != nullptr)
                        std::fill_n (sorties[b][c] + fait, bloc, 0.0f);
            const uint32_t garde = compteur;
            reset();
            compteur = garde;
            controler();
        }
        vues.sortie.store (std::max (crete, vues.sortie.load (std::memory_order_relaxed) * 0.9995f), std::memory_order_relaxed);

        // Vues
        if (phaseMesure >= 0.0)
        {
            const double ph = phaseMesure + pasMesure * fait;
            const int c = std::clamp ((int) ((ph - std::floor (ph)) * Vues::nbCases), 0, Vues::nbCases - 1);
            const bool neuve = c != vues.caseCourante.load (std::memory_order_relaxed);
            for (int g = 0; g < droz::kit::maxGroupes; ++g)
            {
                auto& v = vues.mesure[(size_t) g][(size_t) c];
                v.store (neuve ? groupes[g] : std::max (groupes[g], v.load (std::memory_order_relaxed)), std::memory_order_relaxed);
            }
            vues.caseCourante.store (c, std::memory_order_relaxed);
        }
        else
            vues.caseCourante.store (-1, std::memory_order_relaxed);
        if (ecritBasse < Vues::nbBasse)
        {
            const int diviseur = std::max (1, (int) (sr / 6000.0f + 0.5f));
            for (int j = 0; j < bloc && ecritBasse < Vues::nbBasse; ++j)
            {
                const float v = basse != nullptr ? basse[fait + j] : 0.0f;
                sommeBasse += v;
                creteBasse = std::max (std::abs (v), creteBasse);
                if (++comptBasse >= diviseur)
                {
                    vues.basse[(size_t) ecritBasse++].store (sommeBasse / (float) diviseur, std::memory_order_relaxed);
                    comptBasse = 0;
                    sommeBasse = 0.0f;
                }
            }
            if (ecritBasse >= Vues::nbBasse)
            {
                vues.basseVue.store (creteBasse > 1.0e-3f, std::memory_order_relaxed);
                creteBasse = 0.0f;
            }
        }

        fait += bloc;
        compteur += (uint32_t) bloc;
    }

    // Samples : tant qu'un coup lit un ancien son, sa generation n'est pas liberee
    bool propre = true;
    for (int i = 0; i < nbPistes; ++i)
        for (auto& v : etats[(size_t) i].voix)
            propre = propre && (v.sample() == nullptr || v.sample() == samples[(size_t) i].g);
    for (int i = 0; i < nbPistes; ++i)
        if (etats[(size_t) i].elan.litAutre (samples[(size_t) i].g))
            propre = false;
    if (propre)
        generationPropre.store (generation, std::memory_order_release);
}
} // namespace ddm
