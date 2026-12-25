#include "Voix.h"

namespace ddm
{
namespace
{
constexpr float duree60 = 1.2f; // une queue s'arrete a -72 dB
}

//==============================================================================
void Voix::lancerModes (const Matiere& mat, float f0, float duree, float amorti, float dur, float largeur) noexcept
{
    nbModes = std::min (mat.nb, maxModes);
    for (int i = 0; i < nbModes; ++i)
    {
        auto& q = modes[(size_t) i];
        const float ratio = mat.ratios[i];
        q = {};
        q.hz = f0 * ratio;
        if (q.hz > sr * 0.45f)
        {
            nbModes = i;
            break;
        }
        const float t = duree * std::pow (ratio, -amorti);
        q.r = std::exp (-6.9078f / (std::max (0.004f, t) * sr));
        // Coup doux : les modes aigus parlent a peine.
        const float niveau = mat.niveaux[i] * std::pow (ratio, -1.4f * (1.0f - dur));
        const float cote = i == 0 ? 0.0f : ((i & 1) ? 1.0f : -1.0f) * largeur * (0.5f + 0.5f * rng.uni());
        q.g = niveau * std::sqrt (0.5f * (1.0f - cote)) * 1.41421f;
        q.d = niveau * std::sqrt (0.5f * (1.0f + cote)) * 1.41421f;
        q.x = 1.0f;
        poserMode (q, q.hz * std::pow (2.0f, glisseDt / 12.0f));
    }
}

//==============================================================================
void Voix::lancer (const Piste& p, const Macros& macros, const Piste* mere, const Macros* mMere, const Frappe& f, Son2 s2) noexcept
{
    machine = p.machine;
    variante = std::clamp ((int) p.variante, 0, nbVariantes (machine) - 1);
    m = macros;
    for (auto& x : m)
        x = std::isfinite (x) ? std::clamp (x, 0.0f, 1.0f) : 0.5f;
    force = std::clamp (f.force, 0.0f, 1.0f);
    gain = std::pow (force, 1.35f) * dbGain (p.trimDb);
    demiTons = f.demiTons;
    trim = p.trimDb;
    // Le tuyau s'accorde sur la hauteur du son, quand sa premiere macro en est une
    const bool accorde = machine != Machine::clap && machine != Machine::snareFantome && machine != Machine::grains && machine != Machine::fm;
    preparerEffets (accorde ? m[0] : 0.4f);
    rng.seed (f.graine * 2654435761u + 77u);
    rngD.seed (f.graine * 2246822519u + 1013u);
    for (int i = 0; i < 4; ++i) { rng.next(); rngD.next(); }

    age = 0;
    coupe = false;
    coupeGain = 1.0f;
    nbModes = 0;
    glisseDt = 0.0f;
    glisseT = 0.03f;
    larg = 0.0f;
    a1 = a2 = a3 = a4 = 0.0f;
    e1 = e2 = e3 = e4 = {};
    grainEnv = 0.0f;
    bandePart = bourdon = pasHachure = souffleLent = gModes = 0.0f;
    retardTimbre = reprises = 0;
    modesPeau = 0;
    driveGain = driveComp = 1.0f;
    for (auto* q : { &f1, &f2, &f3, &f4, &f5, &f6, &f7, &f8 })
        q->reset();
    for (auto* q : { &satG, &satD, &satG2, &satD2 })
        q->reset();
    for (int i = 0; i < 6; ++i)
        phCarre[i] = rng.uni();
    fondu = std::max (32, (int) (0.006f * sr));

    const float dureeF = std::clamp (f.duree, 0.05f, 4.0f);
    const float haut = std::pow (2.0f, demiTons / 12.0f);
    float total = 0.2f;

    gainSynthe = std::clamp (p.sample.synthese, 0.0f, 1.0f);
    gainSon = s2.n > 1 ? dbGain (p.sample.niveauDb) * (p.sample.inverse ? -1.0f : 1.0f) : 0.0f;
    departSon = (int) (std::max (0.0f, p.sample.decalageMs) * 0.001f * sr);
    son = s2;
    posSon = 0.0;
    pasSon = s2.frequence / sr * std::pow (2.0, (double) (p.sample.demiTons + demiTons) / 12.0);

    switch (machine)
    {
        case Machine::kick:
        case Machine::kickFantome:
        {
            Macros k = m;
            douceur = 0.0f;
            float longueurF = 1.0f, montee = 0.0f;
            if (machine == Machine::kickFantome)
            {
                static constexpr Macros neutre = macrosDeBase (0.38f, 0.4f, 0.4f, 0.3f, 0.4f, 0.1f);
                const float lien = m[5];
                kick = mere != nullptr ? mere->kick : Kick {};
                // Le kick joue un sample seul (ses couches de synthese sont eteintes) : le fantome, lui, reste entendu
                if (auto& c = kick.couches; c[0].muette != 0 && c[1].muette != 0 && c[2].muette != 0)
                    c[0].muette = c[1].muette = c[2].muette = 0;
                if (mere != nullptr)
                    variante = std::clamp ((int) mere->variante, 0, 2);
                for (int i = 0; i < nbMacros; ++i)
                    k[(size_t) i] = melange (neutre[(size_t) i], mMere != nullptr ? (*mMere)[(size_t) i] : neutre[(size_t) i], lien);
                douceur = m[0];
                longueurF = expo (0.25f, 1.1f, m[1]);
                k[3] *= m[3];
                k[5] *= 0.6f;
                montee = m[4] * 7.0f;
                f1.regle (sr, expo (110.0f, 9000.0f, m[2]), 0.7f);
                f2 = f1;
                f2.reset();
            }
            else
                kick = p.kick;
            kick = kickJoue (kick, k);

            queue = f.queueHz > 10.0f ? f.queueHz : hauteurKick (k[0]);
            queue *= haut * std::pow (2.0f, montee / 12.0f);
            tChute = chuteKick (k[1]);
            tLong = longueurKick (k[2]) * longueurF * dureeF;
            gClick = k[3] * k[3] * 2.6f * (1.0f - 0.7f * douceur);
            gSub = k[4] * 0.8f;
            reglerDrive (k[5]);

            float tot = 0.0f;
            for (const auto& c : kick.couches)
                tot = std::min (tot, c.decalageMs);
            for (int i = 0; i < nbCouches; ++i)
                depart[(size_t) i] = (int) ((kick.couches[(size_t) i].decalageMs - tot) * 0.001f * sr);
            auto niveau = [&] (Couche c) {
                const auto& r = kick.couches[(size_t) c];
                const bool muette = r.muette != 0 || (coucheSeule >= 0 && coucheSeule != (int) c);
                return muette ? 0.0f : dbGain (r.niveauDb);
            };
            auto signe = [&] (Couche c) { return std::abs (std::remainder (kick.couches[(size_t) c].phase, 360.0f)) > 90.0f ? -1.0f : 1.0f; };
            gSub *= niveau (Couche::sub);
            gCorps = niveau (Couche::corps) * 0.9f;
            gClick *= niveau (Couche::click) * signe (Couche::click);
            if (machine == Machine::kick) // le fantome garde les reglages de son propre sample
            {
                gainSon = s2.n > 1 ? niveau (Couche::matiere) * signe (Couche::matiere) : 0.0f;
                departSon = depart[(size_t) Couche::matiere];
            }
            phCorps = kick.couches[(size_t) Couche::corps].phase / 360.0;
            phSub = kick.couches[(size_t) Couche::sub].phase / 360.0;

            // Click
            static constexpr float clickHz[] = { 3200.0f, 1500.0f, 6500.0f, 4200.0f };
            static constexpr float clickS[] = { 0.012f, 0.028f, 0.0035f, 0.03f };
            const int tc = std::min ((int) kick.typeClick, 3);
            f3.regle (sr, clickHz[tc] * (0.75f + 0.35f * force), tc == 1 ? 2.2f : 0.8f);
            e2.lance (sr, clickS[tc]);

            // Peau et piece du kick acoustique ; le rond adoucit l'attaque
            if (variante == 1)
            {
                static constexpr Matiere caisse { "", 0, 0, 0.9f, 0, 1, 0, 6, { 1.59f, 2.14f, 2.65f, 3.5f, 4.9f, 7.2f }, { .30f, .2f, .16f, .1f, .07f, .05f } };
                lancerModes (caisse, queue * 1.7f, std::min (tLong, 0.35f), 0.7f, 0.5f + 0.4f * force, 0.0f);
                f4.regle (sr, 380.0f, 0.6f);
                e3.lance (sr, std::min (0.32f, tLong));
                a3 = 0.10f;
            }
            attaque = 1.0f / ((variante == 2 ? 0.0035f : 0.0004f) * sr + 0.012f * sr * douceur);
            filtreBas = kick.passeBas < 18000.0f;
            filtreHaut = kick.passeHaut > 21.0f;
            f5.regle (sr, kick.passeBas, 0.7f + kick.resonance * 7.0f);
            f6.regle (sr, kick.passeHaut, 0.7f);
            f7 = f5;
            f8 = f6;
            plafond = kick.plafondDb < -0.05f ? dbGain (kick.plafondDb) : 0.0f;
            if (machine == Machine::kick)
                gainSynthe = 1.0f;
            if ((Drive) kick.typeDrive == Drive::lampe)
                for (auto* q : { &satG, &satD })
                    q->amorcerTanh (0.35);
            gain *= 1.0f - 0.45f * douceur;
            total = tLong + (float) std::max (depart[(size_t) Couche::sub], depart[(size_t) Couche::corps]) / sr + 0.01f;
            pasCorps = pasSub = 0.0;
            volB = kick.volume.valeur (0.0f);
            break;
        }

        case Machine::snare:
        case Machine::snareFantome:
        {
            Macros k = m;
            float rim = 0.0f;
            douceur = 0.0f;
            if (machine == Machine::snareFantome)
            {
                static constexpr Macros neutre = macrosDeBase (0.55f, 0.5f, 0.4f, 0.5f, 0.3f, 0.1f);
                const float lien = m[5];
                for (int i = 0; i < nbMacros; ++i)
                    k[(size_t) i] = melange (neutre[(size_t) i], mMere != nullptr ? (*mMere)[(size_t) i] : neutre[(size_t) i], lien);
                variante = mere != nullptr && mere->machine == Machine::snare ? std::clamp ((int) mere->variante, 0, nbSnares - 1) : 0;
                douceur = m[0];
                rim = 1.0f - m[1];
                k[2] *= 0.5f;
                k[3] = std::clamp (k[3] + (m[3] - 0.5f) * 0.8f, 0.0f, 1.0f);
                k[4] = std::clamp (k[4] * 0.55f + (m[4] - 0.5f) * 0.5f, 0.0f, 1.0f);
            }
            const float f0 = expo (130.0f, 520.0f, k[0]) * haut;
            const float tq = expo (0.09f, 1.7f, k[4]) * dureeF;
            const auto& type = snares[variante];
            const float tc = expo (0.10f, 0.34f, k[1]) * type.corpsDuree * std::sqrt (dureeF);
            if (rim < 0.98f)
            {
                glisseDt = type.glisse;
                glisseT = type.glisseT;
                lancerModes (type.peau, f0, tc, type.peau.amorti, 0.45f + 0.5f * force, 0.12f);
                modesPeau = nbModes;
            }
            a1 = (0.12f + 0.75f * k[1]) * type.corps * (1.0f - rim);   // corps
            a2 = (variante == 4 ? 1.9f : 1.25f + 0.9f * k[3]) * type.timbre * (1.0f - rim) * (0.55f + 0.45f * force);  // timbre
            a3 = k[2] * 2.2f * (1.0f - 0.8f * douceur) * (1.0f - rim);                       // claque
            a4 = type.piece + 1.6f * (machine == Machine::snareFantome ? m[8] + 0.5f * k[9] : k[9]);  // piece
            a4 *= 1.0f - rim;
            const float clair = k[3];
            f1.regle (sr, expo (260.0f, 1500.0f, clair), 0.7f);     // passe-haut du bruit
            f2 = f1;
            f3.regle (sr, expo (2600.0f, 13500.0f, clair) * (0.8f + 0.25f * force), 0.75f); // passe-bas
            f4 = f3;
            f5.regle (sr, 1900.0f, 0.6f);
            f6 = f5;
            for (auto* q : { &f1, &f2, &f3, &f4, &f5, &f6 })
                q->reset();
            bandePart = type.bande;
            bandeHz = expo (700.0f, 5200.0f, clair);
            bandeQ = type.bandeQ;
            pasHachure = type.hachure * expo (0.6f, 1.9f, clair) / sr;
            phHachure = 1.0f;
            bourdon = type.bourdon + (0.95f - type.bourdon) * k[8];
            phBourdon = 0.0f;
            pasBourdon = 0.5f * f0 / sr;
            retardTimbre = (int) (type.retard * sr);
            reprises = type.reprises;
            ecartReprise = std::max (1, (int) (0.0105f * sr));
            e1.lance (sr, tq);
            e2.lance (sr, 0.009f);
            e3.lance (sr, std::max (tq * 1.7f, 0.25f * dureeF));
            attaque = 1.0f / (sr * (variante == 4 ? 0.014f : 0.0006f + 0.008f * douceur));
            larg = 0.32f;
            reglerDrive (std::min (1.0f, k[5] + type.drive));
            gain *= 1.0f - 0.45f * douceur;
            total = std::max (tc, a4 > 0.0f ? std::max (tq * 1.7f, 0.25f * dureeF) : tq);
            if (rim > 0.02f) // le bois du rim : deux modes de plus, a cote de la peau
            {
                const float fr = expo (380.0f, 1500.0f, m[2]) * haut;
                const auto& rm = lames[9];
                for (int i = 0; i < rm.nb && nbModes < maxModes; ++i)
                {
                    auto& q = modes[(size_t) nbModes++];
                    q = {};
                    q.hz = std::min (fr * rm.ratios[i], sr * 0.4f);
                    q.r = std::exp (-6.9078f / (0.075f * std::pow (rm.ratios[i], -0.8f) * sr * std::sqrt (dureeF)));
                    const float g = rm.niveaux[i] * rim * 0.8f / std::max (0.12f, a1);
                    q.g = g * (1.0f + 0.15f * (float) (i & 1));
                    q.d = g * (1.15f - 0.15f * (float) (i & 1));
                    q.x = 1.0f;
                    poserMode (q, q.hz);
                }
                a1 = std::max (0.12f, a1);
                total = std::max (total, 0.09f);
            }
            break;
        }

        case Machine::clap:
        {
            mains = variante == 2 ? 1 : 2 + (int) std::lround (m[0] * 4.0f);
            const float ecart = expo (0.004f, 0.026f, m[1]);
            float t = 0.0f;
            for (int i = 0; i < mains; ++i)
            {
                dateMain[(size_t) i] = (int) (t * sr);
                forceMain[(size_t) i] = i == mains - 1 ? 1.0f : 0.55f + 0.35f * rng.uni();
                t += ecart * (variante == 1 ? 1.0f : 0.75f + 0.5f * rng.uni());
            }
            const float centre = (variante == 2 ? 1900.0f : expo (1500.0f, 720.0f, m[2])) * haut;
            f1.regle (sr, centre, variante == 1 ? 1.5f : 1.1f);
            f2.regle (sr, centre * 1.07f, variante == 1 ? 1.5f : 1.1f);
            f3.regle (sr, expo (2400.0f, 14000.0f, m[4]), 0.7f);
            f4 = f3;
            f5.regle (sr, 380.0f, 0.7f);
            f6 = f5;
            for (auto* q : { &f1, &f2, &f3, &f4, &f5, &f6 })
                q->reset();
            const float tq = expo (0.05f, 0.75f, m[3]) * dureeF;
            e1.lance (sr, 0.018f);
            e2.lance (sr, tq);
            e2.v = 0.0f;
            a1 = 1.0f;
            a2 = 0.38f + 0.2f * m[3];
            a3 = 0.6f + 0.9f * m[4]; // part d'aigu large bande
            larg = 0.42f;
            if (variante == 2)
            {
                static constexpr Matiere doigt { "", 0, 0, 0.6f, 0, 1, 0, 3, { 1, 1.46f, 2.3f }, { .5f, .35f, .2f } };
                lancerModes (doigt, centre * 0.8f, 0.05f, 0.6f, 0.8f, 0.3f);
            }
            reglerDrive (m[5]);
            total = t + tq;
            break;
        }

        case Machine::hat:
        {
            const float h = m[5];
            const float vHaut = 1.0f + (rng.bi() * 0.06f) * h, vLong = 1.0f + rng.bi() * 0.35f * h, vFiltre = 1.0f + rng.bi() * 0.2f * h;
            gain *= 1.0f + rng.bi() * 0.22f * h;
            const float t = expo (0.022f, 2.1f, m[1]) * vLong * dureeF * (0.7f + 0.3f * force);
            const float base = expo (170.0f, 760.0f, m[0]) * vHaut * haut;
            metal (base * (variante == 1 ? 1.9f : variante == 4 ? 1.35f : 1.0f));
            const float fc = expo (3400.0f, 10500.0f, m[4]) * vFiltre * (0.88f + 0.12f * force);
            f1.regle (sr, fc, variante == 2 ? 0.8f : 1.1f);
            f2.regle (sr, fc * 1.06f, variante == 2 ? 0.8f : 1.1f);
            f3.regle (sr, fc * 0.72f, 0.75f);
            f4 = f3;
            f5.regle (sr, expo (6500.0f, 19000.0f, m[4]), 0.7f);
            f6 = f5;
            for (auto* q : { &f1, &f2, &f3, &f4, &f5, &f6 })
                q->reset();
            e1.lance (sr, t);          // metal
            e2.lance (sr, t * (variante == 2 ? 1.0f : 0.75f)); // souffle
            e3.lance (sr, variante == 5 ? 0.0012f : 0.004f); // frappe
            a1 = m[2] * (variante == 2 ? 0.45f : 1.0f);
            a2 = m[3] * (variante == 1 ? 0.8f : 1.0f);
            static constexpr float tics[] = { 0.35f, 0.18f, 0.05f, 0.25f, 0.3f, 0.35f, 0.0f, 0.12f };
            a3 = tics[variante];
            gModes = 0.35f * a1;
            static constexpr float largeurs[] = { 0.45f, 0.9f, 0.95f, 1.0f, 0.7f, 0.8f, 0.9f, 0.6f };
            larg = largeurs[variante];
            if (variante == 3) // papier : le souffle se dechire en grains
                grainProba = 900.0f / sr;
            if (variante == 4) // anneau : quelques modes aigus et fins
            {
                static constexpr Matiere anneau { "", 0, 0, 0.3f, 0, 1, 0, 7, { 1, 1.18f, 1.43f, 1.79f, 2.07f, 2.51f, 2.96f }, { .5f, .45f, .4f, .32f, .3f, .22f, .16f } };
                lancerModes (anneau, base * 7.0f, t * 1.2f, 0.4f, 1.0f, 0.8f);
            }
            if (variante == 5) // soie : beaucoup de partiels aigus et fins, chacun avec sa duree
            {
                droz::Rng plaque;
                plaque.seed (6151u);
                nbModes = 20;
                const float bas = fc * 0.85f, sommet = std::min (17500.0f, sr * 0.42f);
                for (int i = 0; i < nbModes; ++i)
                {
                    auto& q = modes[(size_t) i];
                    q = {};
                    q.hz = std::min (sommet, bas * std::pow (sommet / bas, ((float) i + 0.8f * plaque.uni()) / (float) nbModes) * vHaut);
                    q.r = std::exp (-6.9078f / (std::max (0.004f, t * (0.45f + 1.1f * plaque.uni())) * sr));
                    const float cote = plaque.bi() * larg, niveau = 0.24f * (0.4f + 0.6f * plaque.uni());
                    q.g = niveau * (1.0f - cote);
                    q.d = niveau * (1.0f + cote);
                    const float ph = deuxPi * plaque.uni();
                    q.x = std::cos (ph);
                    q.y = std::sin (ph) * 0.3f;
                    poserMode (q, q.hz);
                }
                gModes = 0.35f + 0.9f * m[2];
                a1 = 0.0f;
                a2 *= 0.55f;
                e2.lance (sr, t * 0.5f);
            }
            if (variante == 6) // plume : un souffle qui frissonne, sans attaque seche
            {
                a1 *= 0.15f;
                souffleLent = 0.7f;
            }
            if (variante == 7) // givre : les carres se multiplient, une bande etroite et haute
            {
                metal (base * 2.9f);
                f1.regle (sr, std::min (15000.0f, fc * 1.35f), 3.2f);
                f2.regle (sr, std::min (15600.0f, fc * 1.47f), 3.2f);
                f1.reset();
                f2.reset();
                a1 *= 2.2f;
                a2 *= 0.35f;
            }
            total = std::max (t, 0.02f) * (variante == 4 ? 1.2f : variante == 5 ? 1.55f : 1.0f);
            break;
        }

        case Machine::grains:
        {
            const float h = m[4];
            gain *= 1.0f + rng.bi() * 0.25f * h;
            const float t = expo (0.03f, 0.7f, m[1]) * dureeF * (1.0f + rng.bi() * 0.25f * h);
            static constexpr float centres[] = { 3600.0f, 6800.0f, 2600.0f, 5200.0f, 7600.0f };
            const float fc = centres[variante] * expo (0.55f, 1.9f, m[3]) * (1.0f + rng.bi() * 0.12f * h) * haut;
            f1.regle (sr, fc, variante == 2 ? 3.0f : 1.4f);
            f2.regle (sr, fc * 1.11f, variante == 2 ? 3.0f : 1.4f);
            f3.regle (sr, fc * 0.6f, 0.7f);
            f4 = f3;
            f4.reset();
            f3.reset();
            attaque = 1.0f / (sr * (0.002f + std::min (0.05f, t * 0.16f)));
            e1.lance (sr, t);
            e2.lance (sr, melange (0.0016f, 0.009f, m[0])); // duree d'un grain
            e2.v = 0.0f;
            e3 = e2;
            grainProba = expo (4200.0f, 160.0f, m[0]) / sr;
            a1 = 1.0f;
            a2 = m[2] * 0.6f;
            larg = m[5];
            if (variante == 4)
            {
                static constexpr Matiere cymbalettes { "", 0, 0, 0.3f, 0, 1, 0, 8, { 1, 1.09f, 1.27f, 1.51f, 1.73f, 1.96f, 2.27f, 2.6f }, { .3f, .28f, .3f, .25f, .22f, .2f, .15f, .1f } };
                lancerModes (cymbalettes, fc * 0.72f, t * 1.3f, 0.3f, 1.0f, m[5]);
            }
            total = t * 1.3f;
            break;
        }

        case Machine::cymbale:
        {
            const bool gong = variante == 3;
            const float t = (gong ? expo (1.5f, 13.0f, m[3]) : variante == 0 ? expo (0.5f, 9.0f, m[3]) : expo (0.6f, 11.0f, m[3])) * dureeF;
            const float f0 = (gong ? expo (85.0f, 330.0f, m[0]) : expo (260.0f, 760.0f, m[0])) * haut;
            // Plaque : des modes serres et inharmoniques, semes par la variante pour rester la meme cymbale.
            droz::Rng plaque;
            plaque.seed (9176u + (uint32_t) variante * 7919u);
            nbModes = maxModes;
            float ratio = 1.0f;
            for (int i = 0; i < maxModes; ++i)
            {
                auto& q = modes[(size_t) i];
                q = {};
                q.hz = f0 * ratio;
                ratio += (gong ? 0.33f : 0.55f) + plaque.uni() * (gong ? 0.75f : 1.15f);
                if (q.hz > sr * 0.42f)
                {
                    nbModes = i;
                    break;
                }
                const float cloche = i < 6 ? m[1] * 1.6f : 0.35f + 0.4f * m[1];
                const float clair = std::pow (q.hz / f0, melange (-1.1f, -0.15f, m[2]));
                const float niveau = (gong ? 0.17f : variante == 0 ? 0.085f : 0.06f) * cloche * clair * (0.5f + plaque.uni());
                q.r = std::exp (-6.9078f / (t * (gong ? 1.0f : 0.8f) * std::pow (q.hz / f0, -0.35f) * sr));
                const float cote = plaque.bi() * m[5];
                q.g = niveau * (1.0f - cote);
                q.d = niveau * (1.0f + cote);
                q.x = std::cos ((float) i * 2.4f);
                q.y = std::sin ((float) i * 2.4f) * (gong ? 0.2f : 1.0f);
                poserMode (q, q.hz);
            }
            metal (f0 * (variante == 2 ? 1.35f : 1.0f));
            const float fc = expo (3000.0f, 8200.0f, m[2]);
            f1.regle (sr, fc, 0.9f);
            f2.regle (sr, fc * 1.13f, 0.9f);
            f3.regle (sr, fc * 0.6f, 0.7f);
            f4 = f3;
            f5.regle (sr, expo (5200.0f, 18000.0f, m[2]), 0.7f);
            f6 = f5;
            for (auto* q : { &f1, &f2, &f3, &f4, &f5, &f6 })
                q->reset();
            e1.lance (sr, t * 0.75f);
            e2.lance (sr, t * (variante == 0 ? 0.45f : 0.65f));
            e3.lance (sr, 0.012f);
            a1 = gong ? 0.05f : variante == 0 ? 0.42f : variante == 2 ? 0.7f : 0.34f;
            a2 = gong ? 0.06f : variante == 0 ? 0.34f : 0.6f;
            a3 = m[4] * (gong ? 0.15f : 0.6f);
            attaque = 1.0f / (sr * (gong ? 0.06f : variante == 1 ? 0.004f + 0.02f * (1.0f - m[4]) : 0.0008f));
            larg = m[5];
            total = t;
            break;
        }

        case Machine::peau:
        {
            const auto& mat = peaux[variante];
            const float f0 = expo (mat.hzMin, mat.hzMax, m[0]) * haut;
            const float t = expo (0.06f, 2.4f, m[3]) * dureeF;
            glisseDt = mat.sens * m[2] * 9.0f * (0.5f + 0.5f * force);
            glisseT = mat.sens < 0.0f ? 0.09f : 0.028f;
            lancerModes (mat, f0, t, melange (mat.amorti * 2.1f, mat.amorti * 0.75f, m[1]), std::clamp (0.2f + 0.45f * m[4] + 0.35f * force, 0.0f, 1.0f), 0.1f);
            for (int i = 1; i < nbModes; ++i)
            {
                modes[(size_t) i].g *= melange (0.35f, 1.25f, m[1]);
                modes[(size_t) i].d *= melange (0.35f, 1.25f, m[1]);
            }
            f1.regle (sr, mat.bruitHz * (0.7f + 0.6f * m[4]), 0.9f);
            f2 = f1;
            f2.reset();
            e1.lance (sr, melange (0.045f, 0.012f, m[4]));
            a1 = m[4] * m[4] * 4.5f + 0.12f;
            a2 = mat.jingles;
            if (a2 > 0.0f)
            {
                metal (900.0f * haut);
                f3.regle (sr, 7200.0f, 1.0f);
                f4.regle (sr, 7900.0f, 1.0f);
                f3.reset();
                f4.reset();
                e2.lance (sr, 0.22f * dureeF);
            }
            larg = 0.15f + 0.5f * mat.jingles;
            attaque = 1.0f / (sr * melange (0.004f, 0.0003f, m[4]));
            reglerDrive (std::min (1.0f, m[5] + (variante == 12 ? 0.18f : 0.0f)));
            total = std::max (t, a2 > 0.0f ? 0.25f * dureeF : 0.0f);
            break;
        }

        case Machine::lame:
        {
            const auto& mat = lames[variante];
            const float f0 = expo (mat.hzMin, mat.hzMax, m[0]) * haut;
            const float t = expo (0.03f, 3.2f, m[3]) * dureeF;
            lancerModes (mat, f0, t, melange (mat.amorti * 1.7f, mat.amorti * 0.45f, m[1]), std::clamp (0.25f + 0.5f * m[4] + 0.25f * force, 0.0f, 1.0f), m[5]);
            for (int i = 1; i < nbModes; ++i)
            {
                modes[(size_t) i].g *= melange (0.25f, 1.5f, m[2]);
                modes[(size_t) i].d *= melange (0.25f, 1.5f, m[2]);
            }
            f1.regle (sr, mat.bruitHz * (0.6f + 0.8f * m[4]), 1.0f);
            f2 = f1;
            f2.reset();
            e1.lance (sr, 0.007f);
            a1 = m[4] * 2.0f;
            larg = m[5];
            attaque = 1.0f / (sr * melange (0.003f, 0.0002f, m[4]));
            total = t;
            break;
        }

        case Machine::fm:
        {
            const float h = m[5];
            static constexpr float porteuses[] = { 520.0f, 340.0f, 190.0f, 110.0f };
            const float ratioH = std::pow (2.0f, rng.bi() * 1.6f * h);
            const float hz = porteuses[variante] * haut * std::pow (2.0f, rng.bi() * 0.8f * h);
            const float t = expo (0.02f, 1.3f, m[3]) * dureeF * (variante == 2 ? 0.45f : 1.0f);
            pasFm = hz / sr;
            pasMod = std::min (0.45f, hz * expo (0.37f, 11.0f, m[0]) * ratioH / sr);
            phFm = 0.0;
            phMod = 0.0;
            index = m[1] * m[1] * 9.0f * (1.0f + rng.bi() * 0.5f * h);
            glisseDt = variante == 1 ? -14.0f : variante == 2 ? 24.0f : 0.0f;
            glisseT = variante == 1 ? t * 0.5f : 0.004f;
            e1.lance (sr, t);
            e2.lance (sr, expo (0.005f, 0.8f, m[2]) * dureeF);
            a1 = 1.0f;
            a2 = variante == 3 ? 0.4f : 0.08f;
            f1.regle (sr, 3800.0f, 0.8f);
            maintien = 1 + (int) (m[4] * m[4] * 26.0f * sr / 48000.0f);
            crans = m[4] < 0.02f ? 0.0f : std::pow (2.0f, melange (11.0f, 2.5f, m[4]));
            compteur = 0;
            larg = rng.bi() * (0.35f + 0.6f * h);
            attaque = 1.0f / (sr * 0.0003f);
            total = t;
            break;
        }

        case Machine::tole:
        {
            const float f0 = (variante == 1 ? expo (48.0f, 220.0f, m[0]) : variante == 2 ? expo (500.0f, 2200.0f, m[0]) : expo (70.0f, 480.0f, m[0])) * haut;
            const float t = expo (0.07f, 4.0f, m[3]) * dureeF;
            droz::Rng plaque;
            plaque.seed (4241u + (uint32_t) variante * 104729u);
            nbModes = variante == 2 ? 14 : 20;
            for (int i = 0; i < nbModes; ++i)
            {
                auto& q = modes[(size_t) i];
                q = {};
                // Plaque rectangulaire : m2 + a n2, legerement tordue
                const float a = 1.0f + (float) (i % 5), b = 1.0f + (float) (i / 5);
                const float ratio = (a * a + 1.43f * b * b) / 2.43f * (1.0f + 0.05f * plaque.bi());
                q.hz = f0 * ratio;
                if (q.hz > sr * 0.42f)
                    q.hz = f0 * (1.0f + (float) i * 0.31f);
                const float niveau = (i == 0 ? 0.9f : 0.3f * melange (0.3f, 1.6f, m[2])) * std::pow (ratio, melange (-0.95f, -0.2f, m[1])) * (0.5f + plaque.uni());
                q.r = std::exp (-6.9078f / (std::max (0.02f, t * std::pow (ratio, melange (-0.75f, -0.18f, m[1]))) * sr));
                const float cote = i == 0 ? 0.0f : plaque.bi() * 0.7f;
                q.g = niveau * (1.0f - cote);
                q.d = niveau * (1.0f + cote);
                q.x = 1.0f;
                poserMode (q, q.hz);
            }
            f1.regle (sr, expo (1200.0f, 6800.0f, m[1]), 0.7f);
            f2 = f1;
            f2.reset();
            e1.lance (sr, 0.02f + 0.03f * m[4]);
            a1 = m[4] * 1.1f;
            larg = 0.5f;
            attaque = 1.0f / (sr * 0.0003f);
            grainProba = variante == 2 ? 38.0f / sr : 0.0f; // la chaine retombe plusieurs fois
            e2.lance (sr, t * 0.7f);
            reglerDrive (m[5]);
            total = t;
            break;
        }

        case Machine::nb: break;
    }

    fin = (int) (std::max (0.02f, total * duree60) * sr) + fondu;
    if (std::abs (gainSon) > 0.0f && pasSon > 0.0)
        fin = std::max (fin, std::min ((int) (20.0f * sr), departSon + (int) ((double) son.n / pasSon) + 2));
    if (effets.actif)
    {
        if (effets.montee > 0.0f) // un son bref garde de quoi s'entendre
            effets.montee = std::max (effets.montee, 1.0f / (0.3f * total * sr));
        if (effets.tube > 0) // le tuyau sonne encore un peu apres le coup
            fin += (int) (std::min (2.5f, 6.9f / std::max (0.05f, -std::log (effets.tubeRetour)) * (float) effets.tube / sr) * sr);
        if (effets.etouffeR < 1.0f)
            fin = std::min (fin, std::max (fondu * 2, (int) (-8.0f / std::log (effets.etouffeR))));
    }
    vivante = true;
}

//==============================================================================
void Voix::controler() noexcept
{
    const float t = (float) age / sr;
    if (machine == Machine::kick || machine == Machine::kickFantome)
    {
        const float tc = (float) std::max (0, age + pasControle - depart[(size_t) Couche::corps]) / sr;
        float hz = queue * std::pow (2.0f, kick.etendue * kick.hauteur.valeur (tc / tChute) / 12.0f);
        if (std::abs (pliage) > 0.0f)
            hz *= std::pow (2.0f, pliage * std::exp (-tc / pliageT) / 12.0f);
        pasCorps = std::min (0.45f, hz / sr);
        pasSub = queue / sr;
        volA = volB;
        volB = tc >= tLong ? 0.0f : kick.volume.valeur (tc / tLong);
        return;
    }
    if (bandePart > 0.0f) // la bande du timbre descend d'une octave et demie
    {
        f7.regle (sr, bandeHz * (1.0f + 1.9f * std::exp (-t / 0.045f)), bandeQ);
        f8.regle (sr, bandeHz * 1.06f * (1.0f + 1.9f * std::exp (-t / 0.045f)), bandeQ);
    }
    const bool plie = std::abs (pliage) > 0.0f && t < pliageT * 8.0f;
    if (plie)
        pliageVif = std::pow (2.0f, pliage * std::exp (-t / pliageT) / 12.0f);
    if (plie || (std::abs (glisseDt) > 0.0f && t < glisseT * 8.0f))
    {
        const float g = pliageVif * std::pow (2.0f, glisseDt * std::exp (-t / glisseT) / 12.0f);
        const int n = machine == Machine::snareFantome && ! plie ? std::min (nbModes, modesPeau) : nbModes;
        for (int i = 0; i < n; ++i)
            poserMode (modes[(size_t) i], modes[(size_t) i].hz * g);
        a4 = machine == Machine::fm ? g : a4;
    }
}

/** Fin de chaine du kick : saturation au choix, clipper, filtres ; puis l'etouffement du fantome. */
void Voix::finirKick (float& l, float& r) noexcept
{
    auto cote = [this] (float x, Satur& s, Satur& s2, Svf& bas, Svf& haut, Svf& etouffe) {
        if (driveGain > 1.001f)
            switch ((int) kick.typeDrive)
            {
                case (int) Drive::lampe: x = (s.tanh (x * driveGain * 0.8f + 0.35f) - 0.3364f) * driveComp * 1.15f; break;
                case (int) Drive::clipper: x = s.clip (x * driveGain) * driveComp; break;
                case (int) Drive::repli: x = std::sin (std::clamp (x * std::sqrt (driveGain) * 1.3f, -9.0f, 9.0f)) * std::sqrt (driveComp); break;
                default: x = s.tanh (x * driveGain) * driveComp; break;
            }
        if (plafond > 0.0f)
            x = s2.clip (x / plafond) * plafond / std::sqrt (plafond);
        if (filtreHaut) { haut.traite (x); x = haut.haut; }
        if (filtreBas) { bas.traite (x); x = bas.bas; }
        if (machine == Machine::kickFantome) { etouffe.traite (x); x = etouffe.bas; }
        return x;
    };
    l = cote (l, satG, satG2, f5, f6, f1);
    r = cote (r, satD, satD2, f7, f8, f2);
}

void Voix::preparerEffets (float hauteur) noexcept
{
    effets = {};
    pliage = 0.0f;
    pliageVif = 1.0f;
    satG3.reset();
    satD3.reset();
    auto& e = effets;
    e.norme = std::max (0.05f, 2.0f * dbGain (trim)); // le son tel qu'il sera entendu : la saturation et le grain mordent pareil partout
    for (int i = nbBase; i < nbMacros; ++i)
    {
        const float v = m[(size_t) i], bi = (v - 0.5f) * 2.0f;
        if (std::abs (v - neutreMacro (i)) < 0.004f)
            continue;
        switch ((int) info (machine).effets[i - nbBase])
        {
            case (int) Effet::glisse: pliage = bi * std::abs (bi) * 24.0f; break;
            case (int) Effet::nuance: gain *= std::pow (std::max (0.02f, force) / 0.8f, 1.35f * (std::pow (2.6f, bi) - 1.0f)); break;
            case (int) Effet::couleur:
                e.actif = true;
                e.tilt = 1.0f - std::exp (-deuxPi * 900.0f / sr);
                e.basG = dbGain (bi > 0.0f ? -12.0f * bi : -4.0f * bi);
                e.hautG = dbGain (bi > 0.0f ? 4.0f * bi : 12.0f * bi);
                break;
            case (int) Effet::largeur: e.actif = true; e.largeur = v * 2.0f; break;
            case (int) Effet::attaque:
                e.actif = true;
                e.montee = 1.0f / (sr * (machine == Machine::kick || machine == Machine::kickFantome ? expo (0.0015f, 0.03f, v) : expo (0.002f, 0.15f, v)) * std::min (1.0f, 10.0f * v)); // part de rien
                break;
            case (int) Effet::drive:
                e.actif = true;
                e.drive = dbGain (v * 26.0f);
                e.driveComp = 0.4621f / std::tanh (0.5f * e.drive) * std::pow (e.drive, 0.04f); // un coup franc garde sa force
                break;
            case (int) Effet::grain:
                e.actif = true;
                e.grainPas = 1.0f / std::max (1.0f, (1.0f + v * v * 24.0f) * sr / 48000.0f);
                e.grainCrans = std::pow (2.0f, melange (11.0f, 3.5f, v));
                break;
            case (int) Effet::tube:
            {
                e.actif = true;
                const float hz = expo (150.0f, 620.0f, hauteur) * std::pow (2.0f, demiTons / 12.0f);
                e.tube = std::clamp ((int) std::lround (sr / hz), 8, tailleTube - 1);
                e.tubeRetour = 0.25f + 0.67f * std::sqrt (v);
                e.tubeG = v; // dosage
                std::fill (memoireG.begin(), memoireG.begin() + e.tube, 0.0f);
                std::fill (memoireD.begin(), memoireD.begin() + e.tube, 0.0f);
                break;
            }
            case (int) Effet::tremble:
            {
                e.actif = true;
                e.tremble = std::min (0.92f, 1.05f * std::pow (v, 0.6f));
                const float w = deuxPi * expo (7.0f, 48.0f, v) / sr;
                e.trembleC = std::cos (w);
                e.trembleS = std::sin (w);
                break;
            }
            case (int) Effet::etouffe: e.actif = true; e.etouffeR = std::exp (-6.9078f / (expo (3.0f, 0.03f, std::pow (v, 0.6f)) * sr)); break;
            default: break; // propre : la machine s'en charge
        }
    }
}

void Voix::passerEffets (float& l, float& r) noexcept
{
    auto& e = effets;
    if (e.drive > 1.0f)
    {
        l = satG3.tanh (l * e.norme * e.drive) * e.driveComp / e.norme;
        r = satD3.tanh (r * e.norme * e.drive) * e.driveComp / e.norme;
    }
    if (e.grainPas > 0.0f)
    {
        if ((e.grainPhase += e.grainPas) >= 1.0f)
        {
            e.grainPhase -= 1.0f;
            const float c = e.grainCrans * e.norme;
            e.tenuG = std::round (l * c) / c;
            e.tenuD = std::round (r * c) / c;
        }
        l = e.tenuG;
        r = e.tenuD;
    }
    if (e.tube > 0) // un peigne accorde, amorti dans l'aigu
    {
        auto passe = [&e] (std::array<float, tailleTube>& memoire, float x, float& etat) {
            float& b = memoire[(size_t) e.tubePos];
            etat += 0.55f * (b - etat);
            b = x + etat * e.tubeRetour;
            return b;
        };
        const float g = passe (memoireG, l, e.lisseG), d = passe (memoireD, r, e.lisseD);
        if (++e.tubePos >= e.tube)
            e.tubePos = 0;
        const float comp = 1.0f - 0.3f * e.tubeG;
        l = melange (l, g * comp, e.tubeG);
        r = melange (r, d * comp, e.tubeG);
    }
    if (e.tilt > 0.0f)
    {
        e.lpG += e.tilt * (l - e.lpG);
        e.lpD += e.tilt * (r - e.lpD);
        l = e.lpG * e.basG + (l - e.lpG) * e.hautG;
        r = e.lpD * e.basG + (r - e.lpD) * e.hautG;
    }
    if (std::abs (e.largeur - 1.0f) > 0.0f)
    {
        const float mi = 0.5f * (l + r), co = 0.5f * (l - r) * e.largeur;
        l = mi + co;
        r = mi - co;
    }
    float a = 1.0f;
    if (e.montee > 0.0f)
        a = std::min (1.0f, (float) (age + 1) * e.montee);
    if (e.tremble > 0.0f)
    {
        a *= 1.0f - e.tremble * (0.5f - 0.5f * e.trembleCos);
        const float co = e.trembleCos * e.trembleC - e.trembleSin * e.trembleS;
        e.trembleSin = e.trembleSin * e.trembleC + e.trembleCos * e.trembleS;
        e.trembleCos = co;
    }
    if (e.etouffeR < 1.0f)
        a *= (e.etouffe *= e.etouffeR);
    l *= a;
    r *= a;
}

void Voix::echantillon (float& l, float& r) noexcept
{
    const float montee = std::min (1.0f, (float) (age + 1) * attaque);
    switch (machine)
    {
        case Machine::kick:
        case Machine::kickFantome:
        {
            const float w = (float) (age % pasControle) / (float) pasControle;
            float x = 0.0f;
            if (age >= depart[(size_t) Couche::corps])
            {
                const float a = std::min (1.0f, (float) (age - depart[(size_t) Couche::corps] + 1) * attaque);
                const float ph = deuxPi * (float) phCorps;
                float c = std::sin (ph);
                for (int h = 0; h < 7; ++h)
                    if (kick.harmoniques[(size_t) h] > 0.001f)
                        c += kick.harmoniques[(size_t) h] * 0.5f * std::sin (ph * (float) (h + 2));
                phCorps += pasCorps;
                phCorps -= std::floor (phCorps);
                const float v = volA + (volB - volA) * w;
                x += c * v * a * gCorps;
                if (variante == 1)
                {
                    float ml = 0.0f, mr = 0.0f;
                    passerModes (ml, mr);
                    f4.traite (rng.bi());
                    x += (ml * 1.7f + f4.bas * e3.suivant() * a3 * 9.0f) * a * gCorps;
                }
            }
            if (gSub > 0.0f && age >= depart[(size_t) Couche::sub])
            {
                const float ts = (float) (age - depart[(size_t) Couche::sub]) / sr;
                const float entree = std::min (1.0f, ts / std::max (0.004f, tChute * 0.35f));
                const float v = ts < tLong ? 1.0f - ts / tLong : 0.0f;
                x += std::sin (deuxPi * (float) phSub) * gSub * entree * v * std::sqrt (v);
                phSub += pasSub;
                phSub -= std::floor (phSub);
            }
            if (std::abs (gClick) > 0.0f && age >= depart[(size_t) Couche::click])
            {
                const float b = kick.typeClick == 2 ? (age - depart[(size_t) Couche::click] < 3 ? 2.5f : 0.0f)
                              : kick.typeClick == 3 ? (rng.uni() < 0.08f ? rng.bi() * 2.4f : 0.0f) : rng.bi();
                f3.traite (b);
                x += (kick.typeClick == 1 ? f3.bande * 1.6f : f3.bande + 0.35f * f3.haut) * e2.suivant() * gClick * 1.5f;
            }
            l = r = x; // le sample s'ajoute avant la saturation : voir finirKick
            break;
        }

        case Machine::snare:
        case Machine::snareFantome:
        {
            float ml = 0.0f, mr = 0.0f;
            passerModes (ml, mr);
            float bg = rng.bi(), bd = melange (bg, rngD.bi(), larg);
            if (pasHachure > 0.0f)
            {
                if ((phHachure += pasHachure) >= 1.0f)
                {
                    phHachure -= 1.0f;
                    tenuG = bg;
                    tenuD = bd;
                }
                bg = tenuG;
                bd = tenuD;
            }
            f1.traite (bg);
            f2.traite (bd);
            float hg = f1.haut, hd = f2.haut;
            if (bandePart > 0.0f)
            {
                f7.traite (bg);
                f8.traite (bd);
                hg = melange (hg, f7.bande * 2.4f, bandePart);
                hd = melange (hd, f8.bande * 2.4f, bandePart);
            }
            f3.traite (hg);
            f4.traite (hd);
            if (reprises > 0 && age == ecartReprise)
            {
                --reprises;
                ecartReprise += (int) (0.0125f * sr);
                e1.v = e2.v = 1.0f;
            }
            float en = 0.0f, ec = 0.0f;
            if (age >= retardTimbre)
            {
                en = e1.suivant() * std::min (1.0f, (float) (age - retardTimbre + 1) * attaque) * a2;
                ec = e2.suivant() * a3;
            }
            if (bourdon > 0.0f)
            {
                phBourdon += pasBourdon;
                phBourdon -= std::floor (phBourdon);
                const float b = std::sin (deuxPi * phBourdon);
                en *= 1.0f - bourdon + bourdon * 2.2f * b * b * b * b;
            }
            l = ml * a1 * montee + f3.bas * en + f1.haut * ec;
            r = mr * a1 * montee + f4.bas * en + f2.haut * ec;
            if (a4 > 0.0f)
            {
                const float piece = e3.suivant() * a4 * std::min (1.0f, (float) age / (0.012f * sr));
                f5.traite (rngD.bi());
                f6.traite (rng.bi());
                l += f5.bas * piece * 1.6f;
                r += f6.bas * piece * 1.6f;
            }
            l = saturer (satG, l);
            r = saturer (satD, r);
            break;
        }

        case Machine::clap:
        {
            for (int i = 0; i < mains; ++i)
                if (age == dateMain[(size_t) i])
                {
                    a1 = forceMain[(size_t) i];
                    const float cote = i == mains - 1 ? 0.0f : rng.bi() * 0.5f;
                    a4 = cote;
                    e1.v = 1.0f;
                    if (i == mains - 1)
                        e2.v = 1.0f;
                }
            const float bg = rng.bi(), bd = melange (bg, rngD.bi(), larg);
            f1.traite (bg);
            f2.traite (bd);
            const float env = e1.suivant() * a1 + e2.suivant() * a2;
            f5.traite ((f1.bande * 1.8f + bg * 0.28f * a3) * env);
            f6.traite ((f2.bande * 1.8f + bd * 0.28f * a3) * env);
            f3.traite (f5.haut);
            f4.traite (f6.haut);
            float ml = 0.0f, mr = 0.0f;
            if (nbModes > 0)
                passerModes (ml, mr);
            l = saturer (satG, f3.bas * (1.0f - a4) + ml);
            r = saturer (satD, f4.bas * (1.0f + a4) + mr);
            break;
        }

        case Machine::hat:
        {
            float met = passerMetal();
            if (variante == 7)
                met = met * met * met * 6.0f - met * 0.5f;
            met *= 2.2f * a1 * e1.suivant();
            float bg = rng.bi(), bd = melange (bg, rngD.bi(), larg);
            if (variante == 3)
            {
                if (rng.uni() < grainProba)
                    grainEnv = 0.6f + 0.8f * rng.uni();
                grainEnv *= 0.9945f;
                bg *= grainEnv * 1.8f;
                bd *= grainEnv * 1.8f;
            }
            float env = e2.suivant() * a2 + e3.suivant() * a3;
            if (souffleLent > 0.0f)
            {
                grainEnv += 0.012f * (48000.0f / sr) * (rngD.bi() * 9.0f - grainEnv);
                env *= std::min (1.0f, (float) (age + 1) / (0.0025f * sr)) * std::clamp (1.0f + souffleLent * grainEnv, 0.1f, 2.0f);
            }
            f1.traite (met + bg * env);
            f2.traite (met * (1.0f - 0.35f * larg) + bd * env);
            f3.traite (f1.bande + 0.5f * f1.haut);
            f4.traite (f2.bande + 0.5f * f2.haut);
            f5.traite (f3.haut);
            f6.traite (f4.haut);
            l = f5.bas;
            r = f6.bas;
            if (nbModes > 0)
            {
                float ml = 0.0f, mr = 0.0f;
                passerModes (ml, mr);
                l += ml * gModes;
                r += mr * gModes;
            }
            break;
        }

        case Machine::grains:
        {
            const float geste = montee * e1.suivant();
            if (rng.uni() < grainProba * (0.35f + 0.65f * geste))
                e2.v = 0.45f + 0.55f * rng.uni();
            if (rngD.uni() < grainProba * (0.35f + 0.65f * geste))
                e3.v = 0.45f + 0.55f * rngD.uni();
            const float gg = e2.suivant(), gd = e3.suivant();
            const float bg = rng.bi(), bd = rngD.bi();
            const float cg = bg * (gg + a2), cd = bd * (gd + a2);
            f1.traite (melange (0.5f * (cg + cd), cg, larg));
            f2.traite (melange (0.5f * (cg + cd), cd, larg));
            f3.traite (f1.bande);
            f4.traite (f2.bande);
            l = f3.haut * geste * 2.0f;
            r = f4.haut * geste * 2.0f;
            if (nbModes > 0)
            {
                float ml = 0.0f, mr = 0.0f;
                passerModes (ml, mr);
                l = l * 0.4f + ml * montee * (0.6f + 0.6f * gg);
                r = r * 0.4f + mr * montee * (0.6f + 0.6f * gd);
            }
            break;
        }

        case Machine::cymbale:
        {
            float ml = 0.0f, mr = 0.0f;
            passerModes (ml, mr);
            const float met = passerMetal() * a1 * e1.suivant();
            const float bg = rng.bi(), bd = melange (bg, rngD.bi(), larg);
            const float env = e2.suivant() * a2;
            const float coup = e3.suivant() * a3;
            f1.traite (met + bg * env);
            f2.traite (met + bd * env);
            f3.traite (f1.bande + 0.6f * f1.haut + bg * coup);
            f4.traite (f2.bande + 0.6f * f2.haut + bd * coup);
            f5.traite (f3.haut);
            f6.traite (f4.haut);
            l = (ml + f5.bas) * montee;
            r = (mr + f6.bas) * montee;
            break;
        }

        case Machine::peau:
        {
            float ml = 0.0f, mr = 0.0f;
            passerModes (ml, mr);
            const float bg = rng.bi(), bd = melange (bg, rngD.bi(), larg);
            f1.traite (bg);
            f2.traite (bd);
            const float c = e1.suivant() * a1;
            l = ml * montee + f1.bande * c;
            r = mr * montee + f2.bande * c;
            if (a2 > 0.0f)
            {
                const float j = passerMetal() * e2.suivant() * (0.7f + 0.3f * rng.bi());
                f3.traite (j + bg * 0.12f * e2.v);
                f4.traite (j + bd * 0.12f * e2.v);
                l += f3.haut * 1.1f;
                r += f4.haut * 1.1f;
            }
            l = saturer (satG, l);
            r = saturer (satD, r);
            break;
        }

        case Machine::lame:
        {
            float ml = 0.0f, mr = 0.0f;
            passerModes (ml, mr);
            const float bg = rng.bi(), bd = melange (bg, rngD.bi(), larg);
            f1.traite (bg);
            f2.traite (bd);
            const float c = e1.suivant() * a1;
            l = ml * montee + f1.bande * c;
            r = mr * montee + f2.bande * c;
            break;
        }

        case Machine::fm:
        {
            if (compteur <= 0)
            {
                compteur = maintien;
                f1.traite (rng.bi());
                const float mod = std::sin (deuxPi * (float) phMod) + a2 * f1.bande * 3.0f;
                float x = std::sin (deuxPi * (float) phFm + index * e2.v * mod);
                if (crans > 0.0f)
                    x = std::round (x * crans) / crans;
                tenue = x;
            }
            --compteur;
            e2.suivant();
            phFm += pasFm * ((std::abs (glisseDt) > 0.0f || std::abs (pliage) > 0.0f) && a4 > 0.0f ? a4 : 1.0f);
            phFm -= std::floor (phFm);
            phMod += pasMod;
            phMod -= std::floor (phMod);
            const float x = tenue * e1.suivant() * montee;
            l = x * (1.0f - std::max (0.0f, larg));
            r = x * (1.0f + std::min (0.0f, larg));
            break;
        }

        case Machine::tole:
        {
            if (grainProba > 0.0f && rng.uni() < grainProba * e2.v)
                for (int i = rng.range (3); i < nbModes; i += 3)
                    modes[(size_t) i].y += 0.35f + 0.4f * rng.uni();
            e2.suivant();
            float ml = 0.0f, mr = 0.0f;
            passerModes (ml, mr);
            const float bg = rng.bi(), bd = melange (bg, rngD.bi(), larg);
            f1.traite (bg);
            f2.traite (bd);
            const float c = e1.suivant() * a1;
            l = saturer (satG, (ml + f1.bande * c) * montee);
            r = saturer (satD, (mr + f2.bande * c) * montee);
            break;
        }

        case Machine::nb: break;
    }

    const float synth = gainSynthe;
    l *= synth;
    r *= synth;
    if (std::abs (gainSon) > 0.0f && age >= departSon)
    {
        const int i = (int) posSon;
        if (i + 1 < son.n)
        {
            const float w = (float) (posSon - i);
            const auto lit = [&] (const float* t) {
                const float a = i > 0 ? t[i - 1] : t[0], b = t[i], c = t[i + 1], d2 = i + 2 < son.n ? t[i + 2] : 0.0f;
                const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * d2, c3 = 0.5f * (d2 - a) + 1.5f * (b - c);
                return ((c3 * w + c2) * w + c1) * w + b;
            };
            l += lit (son.g) * gainSon;
            r += lit (son.d) * gainSon;
            posSon += pasSon * pliageVif;
        }
    }
    if (machine == Machine::kick || machine == Machine::kickFantome)
        finirKick (l, r);
    if (effets.actif)
        passerEffets (l, r);
    l *= gain;
    r *= gain;
}
} // namespace ddm
