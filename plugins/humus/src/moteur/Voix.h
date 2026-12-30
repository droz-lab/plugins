// Une voix de Humus : oscillateur analogique (un ou sept), filtre, deux enveloppes, glisse.
// C++ pur, sans JUCE, sans allocation.
#pragma once

#include "Briques.h"

#include <cstdint>

namespace humus
{
constexpr int oscillateursMax = 7; // un au centre, trois paires desaccordees sur les cotes
constexpr int pasDeControle = 16;  // le filtre, la hauteur et les formes se recalculent tous les 16 echantillons

enum class Role { basse, libre };
enum class Geste { frappe, pince, souffle, frotte, tenu };
enum class TypeFiltre { echelle, passeBas, passeBande, passeHaut };
enum class ModeGlisse { liees, toujours };

/** Ce que toutes les voix lisent : calcule par le moteur a chaque pas de controle, a partir des reglages lisses. */
struct Commun
{
    double cadence = 96000.0; // frequence de calcul interne (celle de l'hote, doublee sous 70 kHz)

    // Oscillateur : scie - melange * scie decalee de `largeur`. 0 = scie, 1 et largeur 0,5 = carre.
    float melange = 0.0f, largeur = 0.5f;
    int oscillateurs = 1;
    float gainCentre = 1.0f, gainCote = 0.0f;
    double rapport[oscillateursMax] { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 };

    TypeFiltre filtre = TypeFiltre::echelle;
    float retour = 0.0f;                               // echelle : 0 a 4,1
    float amortissement = 2.0f, entreeEtat = 1.0f;     // variables d'etat
    float log2Coupure = 8.0f, balayage = 0.0f, accentFiltre = 0.0f, suivi = 0.0f; // en octaves
    float gMax = 1.0f, coupureMax = 20000.0f;

    float partGlisse = 1.0f;  // part du chemin vers la note visee a chaque pas de controle (1 = d'un coup)
    float gainAccent = 1.0f;
    float pasFondu = 0.01f;   // vitesse d'extinction d'une voix reprise

    FormeEnveloppe niveau;                 // a la cadence interne
    FormeEnveloppe formeFiltre, formeFiltreAccent; // a la cadence de controle
};

class Voix
{
public:
    void couper() noexcept
    {
        active = tenue = etouffee = false;
        envNiveau.couper();
        envFiltre.couper();
        filtreMilieu.vider();
        filtreCote.vider();
        fondu = 1.0f;
    }

    /** Depart d'une voix au repos. `depart` : hauteur d'ou part le glisse (la note elle-meme sans glisse). */
    void demarrer (int numero, float velocite, bool accent, double depart, std::uint64_t instant,
                   const double* phases, const Commun& c) noexcept
    {
        couper();
        active = tenue = true;
        note = numero;
        hauteur = depart;
        accentuee = accent;
        gain = (0.4f + 0.6f * velocite) * (accent ? c.gainAccent : 1.0f);
        age = instant;
        for (int i = 0; i < oscillateursMax; ++i)
            phase[i] = phases[i];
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

    /** Pas de controle : glisse, pas des oscillateurs, coupure du filtre. */
    void controler (const Commun& c) noexcept
    {
        hauteur += (static_cast<double> (note) - hauteur) * static_cast<double> (c.partGlisse);
        if (std::abs (static_cast<double> (note) - hauteur) < 0.002)
            hauteur = note;
        const double pasCentre = frequenceDeHauteur (hauteur) / c.cadence;
        for (int i = 0; i < c.oscillateurs; ++i)
            pas[i] = std::min (0.24, pasCentre * c.rapport[i]); // la correction demande un pas sous 0,25

        const float e = envFiltre.suivant (accentuee ? c.formeFiltreAccent : c.formeFiltre);
        const float octaves = c.log2Coupure + (c.balayage + (accentuee ? c.accentFiltre : 0.0f)) * e
                              + c.suivi * static_cast<float> ((hauteur - 36.0) / 12.0); // pivot au do 1 : une basse n'est pas assombrie
        const float coupure = std::clamp (std::exp2 (octaves), 20.0f, c.coupureMax);
        const float cible = std::min (c.gMax, static_cast<float> (std::tan (pi * static_cast<double> (coupure) / c.cadence)));
        if (neuve)
        {
            g = cible;
            pasG = 0.0f;
            neuve = false;
        }
        else
            pasG = (cible - g) / static_cast<float> (pasDeControle);
    }

    /** Un echantillon a la cadence interne, ajoute au milieu et aux cotes. */
    void suivant (const Commun& c, float& milieu, float& cote) noexcept
    {
        float m = 0.0f, s = 0.0f;
        for (int i = 0; i < c.oscillateurs; ++i)
        {
            const double t = phase[i], dt = pas[i];
            double v = 2.0 * t - 1.0 - polyBlep (t, dt);
            if (c.melange > 0.0f)
            {
                double t2 = t + static_cast<double> (c.largeur);
                if (t2 >= 1.0)
                    t2 -= 1.0;
                v -= static_cast<double> (c.melange) * (2.0 * t2 - 1.0 - polyBlep (t2, dt));
            }
            phase[i] = t + dt >= 1.0 ? t + dt - 1.0 : t + dt;

            const float x = static_cast<float> (v);
            if (i == 0)
                m += x * c.gainCentre;
            else
            {
                m += x * c.gainCote;
                s += (i & 1) != 0 ? x * c.gainCote : -x * c.gainCote;
            }
        }

        g += pasG;
        m = filtrer (c, filtreMilieu, m);
        if (c.oscillateurs > 1)
            s = filtrer (c, filtreCote, s);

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
    float filtrer (const Commun& c, EtatFiltre& e, float x) const noexcept
    {
        if (c.filtre == TypeFiltre::echelle)
            return filtreEchelle (e, x, g, c.retour);
        float bas, bande, haut;
        filtreEtat (e, x * c.entreeEtat, g, c.amortissement, bas, bande, haut);
        return c.filtre == TypeFiltre::passeBas ? bas : (c.filtre == TypeFiltre::passeBande ? bande : haut);
    }

    double phase[oscillateursMax] {}, pas[oscillateursMax] {};
    double hauteur = 60.0;
    Enveloppe envNiveau, envFiltre;
    EtatFiltre filtreMilieu, filtreCote;
    float g = 0.01f, pasG = 0.0f, gain = 0.0f, fondu = 1.0f;
    int note = -1;
    bool active = false, tenue = false, etouffee = false, accentuee = false, neuve = false;
    std::uint64_t age = 0;
};
} // namespace humus
