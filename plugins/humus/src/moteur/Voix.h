// Une voix de Humus : deux couches a moteur interchangeable (analogique, table d'ondes, FM), un grave, un bruit,
// deux filtres avec routage, deux enveloppes, glisse.
// C++ pur, sans JUCE, sans allocation.
#pragma once

#include "Briques.h"
#include "Tables.h"

#include <cstdint>

namespace humus
{
constexpr int oscillateursMax = 7; // un au centre, trois paires desaccordees sur les cotes
constexpr int pasDeControle = 16;  // les filtres, la hauteur et les formes se recalculent tous les 16 echantillons

// Numeros stables a vie (les projets les gardent) : un role nouveau s'ajoute a la fin. Batterie et FX ne passent pas par
// ce moteur : Humus les joue avec src/frappes ; ici ils valent Libre.
enum class Role { basse, libre, melodie, nappe, accords, arpege, contrechant, batterie, fx };
constexpr int nombreDeRoles = 9;
enum class Geste { frappe, pince, souffle, frotte, tenu };
enum class TypeFiltre { echelle, passeBas, passeBande, passeHaut };
enum class ModeGlisse { liees, toujours };
enum class Routage { seul, serie, parallele, separes };
enum class Famille { analogique, table, fm };

/** Les huit moteurs d'une couche, dans l'ordre du reglage Moteur : 0 analogique, 1 a 4 les tables, 5 a 7 la FM. */
constexpr int nombreDeMoteurs = 8;
inline Famille familleDe (int moteur) noexcept
{
    return moteur <= 0 ? Famille::analogique : (moteur <= nombreDeTables ? Famille::table : Famille::fm);
}
/** FM : frequence de l'oscillateur qui secoue, en multiple de celle de la note. */
inline float rapportFmDe (int moteur) noexcept
{
    return moteur == 6 ? 2.0f : (moteur == 7 ? 3.5f : 1.0f);
}
constexpr float niveauFm = 0.75f;    // un son pur est plus fort qu'une dent de scie de meme crete
constexpr float indiceFmMax = 8.0f;  // en radians, Forme a fond

/** Une couche, vue par toutes les voix : calculee par le moteur a chaque pas de controle. */
struct CoucheCommune
{
    bool active = false;
    Famille famille = Famille::analogique;
    float niveau = 0.0f;

    // Analogique : scie - melange * scie decalee de `largeur`. 0 = scie, 1 et largeur 0,5 = carre.
    float melange = 0.0f, largeur = 0.5f;
    // Table : deux ondes voisines et leur fondu.
    int table = 0, onde = 0;
    float fondu = 0.0f;
    // FM : rapport de frequence et indice vise (radians).
    float rapportFm = 1.0f, indice = 0.0f;

    int oscillateurs = 1;
    float gainCentre = 1.0f, gainCote = 0.0f;
    double rapport[oscillateursMax] { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 }; // desaccord et transposition de la couche
    double rapportMax = 1.0;
};

/** Un filtre, vu par toutes les voix. */
struct FiltreCommun
{
    TypeFiltre type = TypeFiltre::echelle;
    float retour = 0.0f;                           // echelle : 0 a 4,1
    float amortissement = 2.0f, entreeEtat = 1.0f; // variables d'etat
    float log2Coupure = 8.0f, balayage = 0.0f, suivi = 0.0f; // en octaves
};

/** Ce que toutes les voix lisent : calcule par le moteur a chaque pas de controle, a partir des reglages lisses. */
struct Commun
{
    double cadence = 96000.0; // frequence de calcul interne (celle de l'hote, doublee sous 70 kHz)
    const Banque* tables = nullptr;

    CoucheCommune a, b;
    float grave = 0.0f;         // niveau du grave, 0 = eteint
    double rapportGrave = 0.5;  // une ou deux octaves sous la note
    bool graveCarre = false;
    float bruit = 0.0f;         // niveau du bruit, 0 = eteint
    float bruitSombre = 0.0f, bruitBlanc = 1.0f, bruitClair = 0.0f, partBruitBas = 0.1f, partBruitHaut = 0.3f;

    FiltreCommun f1, f2;
    Routage routage = Routage::seul;
    bool cotes = false;         // une source au moins est stereo : les filtres des cotes tournent

    float accentFiltre = 0.0f;  // en octaves
    float gMax = 1.0f, coupureMax = 20000.0f;
    double decalage = 0.0;      // molette de hauteur et vibrato, en demi-tons

    float partGlisse = 1.0f;  // part du chemin vers la note visee a chaque pas de controle (1 = d'un coup)
    float gainAccent = 1.0f;
    float pasFondu = 0.01f;   // vitesse d'extinction d'une voix reprise

    FormeEnveloppe niveau;                         // a la cadence interne
    FormeEnveloppe formeFiltre, formeFiltreAccent; // a la cadence de controle
};

class Voix
{
public:
    void couper() noexcept
    {
        active = tenue = etouffee = cotesOuverts = false;
        envNiveau.couper();
        envFiltre.couper();
        for (auto& f : filtres)
            f.vider();
        bruitBas[0] = bruitBas[1] = bruitHaut[0] = bruitHaut[1] = 0.0f;
        fondu = 1.0f;
    }

    /** Depart d'une voix au repos. `depart` : hauteur d'ou part le glisse (la note elle-meme sans glisse).
        `graine` : tirage seme des phases libres et du bruit, avance ici. */
    void demarrer (int numero, float velocite, bool accent, double depart, std::uint64_t instant, bool phaseZero,
                   std::uint32_t& graine, const Commun& c) noexcept
    {
        couper();
        active = tenue = true;
        note = numero;
        hauteur = depart;
        accentuee = accent;
        gain = (0.4f + 0.6f * velocite) * (accent ? c.gainAccent : 1.0f);
        age = instant;

        // Remis a zero : l'oscillateur du centre part de son passage par zero, les cotes d'un etalement fixe.
        // Libre : tirage seme, pour que deux rendus restent identiques.
        static constexpr double fixes[oscillateursMax] = { 0.5, 0.137, 0.803, 0.345, 0.621, 0.914, 0.258 };
        const auto tirer = [&graine]() noexcept
        {
            graine = graine * 1664525u + 1013904223u;
            return static_cast<double> (graine >> 8) / 16777216.0;
        };
        for (auto* couche : { &coucheA, &coucheB })
        {
            // Une dent de scie passe par zero au milieu de sa periode, une table ou un son pur au debut.
            const double decale = (couche == &coucheA ? c.a : c.b).famille == Famille::analogique ? 0.0 : 0.5;
            for (int i = 0; i < oscillateursMax; ++i)
            {
                const double tirage = tirer();
                double p = (phaseZero ? fixes[i] : tirage) + decale;
                couche->phase[i] = p >= 1.0 ? p - 1.0 : p;
                couche->phaseMod[i] = 0.0;
            }
        }
        const double tirage = tirer();
        phaseGrave = phaseZero ? 0.0 : tirage;
        tirer();
        bruitEtat = graine | 1u;

        envNiveau.declencher();
        envFiltre.declencher();
        neuve = true;
        controler (c);
    }

    /** Note liee : la voix change de cible sans reattaquer. */
    void viser (int numero) noexcept { note = numero; }

    void relacher() noexcept
    {
        tenue = false;
        envNiveau.relacher();
        envFiltre.relacher();
    }

    /** Voix reprise : elle s'eteint en quelques millisecondes pendant que la nouvelle note part ailleurs. */
    void etouffer() noexcept
    {
        tenue = false;
        etouffee = true;
    }

    bool estLibre() const noexcept { return ! active; }
    bool estTenue() const noexcept { return tenue; }
    bool estEtouffee() const noexcept { return etouffee; }
    bool vivante() const noexcept { return active && ! etouffee; }
    int numero() const noexcept { return note; }
    float reste() const noexcept { return fondu; }
    std::uint64_t depuis() const noexcept { return age; }

    /** Pas de controle : glisse, pas des oscillateurs, ondes des tables, indice de la FM, coupure des filtres. */
    void controler (const Commun& c) noexcept
    {
        hauteur += (static_cast<double> (note) - hauteur) * static_cast<double> (c.partGlisse);
        if (std::abs (static_cast<double> (note) - hauteur) < 0.002)
            hauteur = note;
        const double pasCentre = frequenceDeHauteur (hauteur + c.decalage) / c.cadence;

        const float e = envFiltre.suivant (accentuee ? c.formeFiltreAccent : c.formeFiltre);
        preparer (c.a, coucheA, pasCentre, e, c);
        preparer (c.b, coucheB, pasCentre, e, c);
        pasGrave = std::min (0.24, pasCentre * c.rapportGrave);

        const float cibles[2] = { coupureDe (c.f1, e, c), coupureDe (c.f2, e, c) };
        for (int i = 0; i < 2; ++i)
        {
            if (neuve)
            {
                g[i] = cibles[i];
                pasG[i] = 0.0f;
            }
            else
                pasG[i] = (cibles[i] - g[i]) / static_cast<float> (pasDeControle);
        }
        neuve = false;
    }

    /** Un echantillon a la cadence interne, ajoute au milieu et aux cotes. */
    void suivant (const Commun& c, float& milieu, float& cote) noexcept
    {
        // Les sources : A et le grave d'un cote, B et le bruit de l'autre (ce que separe le routage « Separes »).
        float m1 = 0.0f, s1 = 0.0f, m2 = 0.0f, s2 = 0.0f;
        if (c.a.active)
            jouer (c.a, coucheA, *c.tables, m1, s1);
        if (c.b.active)
            jouer (c.b, coucheB, *c.tables, m2, s2);
        if (c.grave > 0.0f)
        {
            const double t = phaseGrave, dt = pasGrave;
            float x;
            if (c.graveCarre)
            {
                const double t2 = t >= 0.5 ? t - 0.5 : t + 0.5;
                x = static_cast<float> ((2.0 * t - 1.0 - polyBlep (t, dt)) - (2.0 * t2 - 1.0 - polyBlep (t2, dt)));
            }
            else
                x = c.tables->sinusDe (static_cast<float> (t));
            phaseGrave = t + dt >= 1.0 ? t + dt - 1.0 : t + dt;
            m1 += x * c.grave;
        }
        if (c.bruit > 0.0f)
        {
            m2 += bruitSuivant (c, 0) * c.bruit;
            s2 += bruitSuivant (c, 1) * c.bruit * 0.6f;
        }

        // Une fois ouverts, les filtres des cotes tournent jusqu'a la fin de la note : les arreter en route (Niveau ou
        // Epaisseur qui passe par zero) couperait net leur resonance.
        cotesOuverts = cotesOuverts || c.cotes;
        g[0] += pasG[0];
        g[1] += pasG[1];
        float m = 0.0f, s = 0.0f;
        switch (c.routage)
        {
            case Routage::seul:
                m = filtrer (c.f1, filtres[0], m1 + m2, g[0]);
                if (cotesOuverts)
                    s = filtrer (c.f1, filtres[1], s1 + s2, g[0]);
                break;
            case Routage::serie:
                m = filtrer (c.f2, filtres[2], filtrer (c.f1, filtres[0], m1 + m2, g[0]), g[1]);
                if (cotesOuverts)
                    s = filtrer (c.f2, filtres[3], filtrer (c.f1, filtres[1], s1 + s2, g[0]), g[1]);
                break;
            case Routage::parallele:
                m = 0.707f * (filtrer (c.f1, filtres[0], m1 + m2, g[0]) + filtrer (c.f2, filtres[2], m1 + m2, g[1]));
                if (cotesOuverts)
                    s = 0.707f * (filtrer (c.f1, filtres[1], s1 + s2, g[0]) + filtrer (c.f2, filtres[3], s1 + s2, g[1]));
                break;
            case Routage::separes:
                m = filtrer (c.f1, filtres[0], m1, g[0]) + filtrer (c.f2, filtres[2], m2, g[1]);
                if (cotesOuverts)
                    s = filtrer (c.f1, filtres[1], s1, g[0]) + filtrer (c.f2, filtres[3], s2, g[1]);
                break;
        }

        float a = envNiveau.suivant (c.niveau) * gain;
        if (etouffee)
        {
            fondu -= c.pasFondu;
            if (fondu <= 0.0f)
            {
                couper();
                return;
            }
            a *= fondu;
        }
        else if (envNiveau.eteinte (c.niveau))
        {
            couper();
            return;
        }
        milieu += m * a;
        cote += s * a;
    }

private:
    struct EtatCouche
    {
        double phase[oscillateursMax] {}, pas[oscillateursMax] {};
        double phaseMod[oscillateursMax] {}; // en double comme la porteuse : les deux ne derivent pas l'une de l'autre
        Onde onde0, onde1;
        float indice = 0.0f; // FM : en tours (radians / 2 pi)
    };

    static void preparer (const CoucheCommune& cc, EtatCouche& e, double pasCentre, float enveloppe, const Commun& c) noexcept
    {
        if (! cc.active)
            return;
        // La correction de l'analogique demande un pas sous 0,25 ; une table ou un son pur vont jusqu'a la moitie.
        const double plafond = cc.famille == Famille::analogique ? 0.24 : 0.49;
        for (int i = 0; i < cc.oscillateurs; ++i)
            e.pas[i] = std::min (plafond, pasCentre * cc.rapport[i]);
        const double pasMax = std::min (plafond, pasCentre * cc.rapportMax);
        if (cc.famille == Famille::table)
        {
            const int niveau = Banque::niveauPour (pasMax);
            e.onde0 = c.tables->onde (cc.table, cc.onde, niveau);
            e.onde1 = c.tables->onde (cc.table, std::min (cc.onde + 1, ondesParTable - 1), niveau);
        }
        else if (cc.famille == Famille::fm)
        {
            // Les raies d'une FM montent jusqu'a (1 + rapport * (indice + 1)) fois la note : l'indice est plafonne
            // pour qu'elles tiennent dans la bande utile, comme les harmoniques d'une table. Le geste anime l'indice.
            const float plafondIndice = std::max (0.0f, (static_cast<float> (bandeUtile / pasMax) - 1.0f) / cc.rapportFm - 1.0f);
            e.indice = std::min (cc.indice * (0.5f + 0.5f * enveloppe), plafondIndice) * (1.0f / 6.2831853f);
        }
    }

    static void jouer (const CoucheCommune& cc, EtatCouche& e, const Banque& tables, float& milieu, float& cote) noexcept
    {
        float m = 0.0f, s = 0.0f;
        const auto ranger = [&] (int i, float x) noexcept
        {
            if (i == 0)
                m += x * cc.gainCentre;
            else
            {
                m += x * cc.gainCote;
                s += (i & 1) != 0 ? x * cc.gainCote : -x * cc.gainCote;
            }
        };
        switch (cc.famille)
        {
            case Famille::analogique:
                for (int i = 0; i < cc.oscillateurs; ++i)
                {
                    const double t = e.phase[i], dt = e.pas[i];
                    double v = 2.0 * t - 1.0 - polyBlep (t, dt);
                    if (cc.melange > 0.0f)
                    {
                        double t2 = t + static_cast<double> (cc.largeur);
                        if (t2 >= 1.0)
                            t2 -= 1.0;
                        v -= static_cast<double> (cc.melange) * (2.0 * t2 - 1.0 - polyBlep (t2, dt));
                    }
                    e.phase[i] = t + dt >= 1.0 ? t + dt - 1.0 : t + dt;
                    ranger (i, static_cast<float> (v));
                }
                break;
            case Famille::table:
                for (int i = 0; i < cc.oscillateurs; ++i)
                {
                    const double t = e.phase[i], dt = e.pas[i];
                    float x = lireOnde (e.onde0, t);
                    if (cc.fondu > 0.0f)
                        x += (lireOnde (e.onde1, t) - x) * cc.fondu;
                    e.phase[i] = t + dt >= 1.0 ? t + dt - 1.0 : t + dt;
                    ranger (i, x);
                }
                break;
            case Famille::fm:
                for (int i = 0; i < cc.oscillateurs; ++i)
                {
                    const double t = e.phase[i], dt = e.pas[i];
                    float p = static_cast<float> (t) + e.indice * tables.sinusDe (static_cast<float> (e.phaseMod[i]));
                    p -= std::floor (p);
                    double pm = e.phaseMod[i] + dt * static_cast<double> (cc.rapportFm);
                    pm -= std::floor (pm);
                    e.phaseMod[i] = pm < 1.0 ? pm : 0.0;
                    e.phase[i] = t + dt >= 1.0 ? t + dt - 1.0 : t + dt;
                    ranger (i, niveauFm * tables.sinusDe (p));
                }
                break;
        }
        milieu += m * cc.niveau;
        cote += s * cc.niveau;
    }

    /** Bruit blanc seme, colore par deux filtres a un pole : le grave du bruit, et le bruit prive de son grave. */
    float bruitSuivant (const Commun& c, int canal) noexcept
    {
        bruitEtat = bruitEtat * 1664525u + 1013904223u;
        const float blanc = static_cast<float> (static_cast<std::int32_t> (bruitEtat)) * (0.7f / 2147483648.0f);
        bruitBas[canal] += (blanc - bruitBas[canal]) * c.partBruitBas;
        bruitHaut[canal] += (blanc - bruitHaut[canal]) * c.partBruitHaut;
        return bruitBas[canal] * c.bruitSombre + blanc * c.bruitBlanc + (blanc - bruitHaut[canal]) * c.bruitClair;
    }

    float coupureDe (const FiltreCommun& f, float enveloppe, const Commun& c) const noexcept
    {
        const float octaves = f.log2Coupure + (f.balayage + (accentuee ? c.accentFiltre : 0.0f)) * enveloppe
                              + f.suivi * static_cast<float> ((hauteur - 36.0) / 12.0); // pivot au do 1 : une basse n'est pas assombrie
        const float coupure = std::clamp (std::exp2 (std::min (octaves, 15.0f)), 20.0f, c.coupureMax);
        return std::min (c.gMax, static_cast<float> (std::tan (pi * static_cast<double> (coupure) / c.cadence)));
    }

    static float filtrer (const FiltreCommun& f, EtatFiltre& e, float x, float g) noexcept
    {
        if (f.type == TypeFiltre::echelle)
            return filtreEchelle (e, x, g, f.retour);
        float bas, bande, haut;
        filtreEtat (e, x * f.entreeEtat, g, f.amortissement, bas, bande, haut);
        return f.type == TypeFiltre::passeBas ? bas : (f.type == TypeFiltre::passeBande ? bande : haut);
    }

    EtatCouche coucheA, coucheB;
    double phaseGrave = 0.0, pasGrave = 0.0;
    double hauteur = 60.0;
    Enveloppe envNiveau, envFiltre;
    EtatFiltre filtres[4]; // filtre 1 milieu, filtre 1 cotes, filtre 2 milieu, filtre 2 cotes
    float bruitBas[2] {}, bruitHaut[2] {};
    std::uint32_t bruitEtat = 1u;
    float g[2] { 0.01f, 0.01f }, pasG[2] {}, gain = 0.0f, fondu = 1.0f;
    int note = -1;
    bool active = false, tenue = false, etouffee = false, accentuee = false, neuve = false, cotesOuverts = false;
    std::uint64_t age = 0;
};
} // namespace humus
