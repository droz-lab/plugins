// Moteur de son de Humus, palier 1 : les voix, leur attribution selon le role, la saturation, la sortie stereo.
// C++ pur, sans JUCE, sans allocation : ce dossier est fait pour sortir un jour dans libs/ (Compost l'embarquera).
#pragma once

#include "Voix.h"

#include <array>

namespace humus
{
constexpr int notesEnAccord = 8;                // role Libre
constexpr int voixEnReserve = 4;                // pour les fondus de voix reprises
constexpr int nombreDeVoix = notesEnAccord + voixEnReserve;
constexpr float niveauParVoix = 0.5f;
constexpr float seuilAccent = 99.5f / 127.0f;   // velocite 100 et plus

/** Les reglages, en unites lisibles. Le plugin les remplit depuis ses parametres a chaque bloc. */
struct Reglages
{
    float forme = 0.0f;       // 0..1 : scie, carre a 0,5, impulsion fine a 1
    float epaisseur = 0.0f;   // 0..1 : un oscillateur, puis sept de plus en plus desaccordes
    float coupure = 300.0f;   // Hz
    float resonance = 0.25f;  // 0..1
    float balayage = 0.55f;   // 0..1 : ouverture du filtre par son enveloppe
    float duree = 0.5f;       // 0..1 : etire le geste, de 8 fois plus court a 8 fois plus long
    float saturation = 0.2f;  // 0..1
    float glisse = 0.0f;      // secondes
    float accent = 0.5f;      // 0..1
    float suivi = 0.5f;       // 0..1 : le filtre suit la hauteur
    Role role = Role::basse;
    Geste geste = Geste::frappe;
    TypeFiltre filtre = TypeFiltre::echelle;
    ModeGlisse modeGlisse = ModeGlisse::liees;
    bool phaseZero = true;
};

class Moteur
{
public:
    void preparer (double frequenceEchantillonnage) noexcept
    {
        // Sous 70 kHz tout se calcule a la frequence double : le repliement des oscillateurs, du filtre et de la
        // saturation tombe au-dessus de l'audible, et le demi-bande le retire.
        facteur = frequenceEchantillonnage < 70000.0 ? 2 : 1;
        commun.cadence = frequenceEchantillonnage * facteur;
        commun.coupureMax = static_cast<float> (std::min (20000.0, 0.45 * commun.cadence));
        commun.gMax = static_cast<float> (std::tan (pi * 0.45));
        commun.pasFondu = static_cast<float> (1.0 / (0.004 * commun.cadence));
        partLissage = static_cast<float> (1.0 - std::exp (-pasDeControle / (0.008 * commun.cadence)));
        partGain = static_cast<float> (1.0 - std::exp (-1.0 / (0.008 * commun.cadence)));
        partCote = static_cast<float> (1.0 - std::exp (-2.0 * pi * 150.0 / commun.cadence));
        graine = 0x2545f491u;
        aCaler = true;
        dureeCalculee = accentCalcule = -1.0f; // la cadence a change : les enveloppes se recalculent
        toutCouper();
        calculer();
    }

    /** Les reglages vises. Le premier appel apres `preparer` les prend d'un coup, les suivants sont lisses. */
    void regler (const Reglages& r) noexcept
    {
        if (r.role != cible.role)
            toutRelacher();
        cible = r;
        if (aCaler)
        {
            aCaler = false;
            lisse = Lisse { r.forme, r.epaisseur, std::log2 (std::max (20.0f, r.coupure)), r.resonance, r.balayage,
                            r.suivi, r.accent };
            gainSature = gainDeSaturation (r.saturation);
            calculer();
        }
    }

    void noteOn (int numero, float velocite) noexcept
    {
        ++compteur;
        if (cible.role == Role::basse)
        {
            const bool liee = tenues > 0;
            empiler (numero);
            Voix* v = voixSolo();
            if (liee && v != nullptr && cible.glisse > glisseMin)
            {
                v->viser (numero); // le slide : la note change sans reattaquer
                derniere = numero;
                return;
            }
            // Tout ce qui sonne encore s'eteint (la note d'avant, ou les queues d'un accord du role Libre).
            for (auto& autre : voix)
                if (autre.vivante())
                    autre.etouffer();
            demarrer (numero, velocite);
            return;
        }

        int vivantes = 0;
        for (auto& v : voix)
        {
            if (v.vivante() && v.numero() == numero)
                v.etouffer(); // la meme note rejouee : pas deux voix sur la meme hauteur
            else if (v.vivante())
                ++vivantes;
        }
        if (vivantes >= notesEnAccord)
        {
            // On reprend d'abord la plus ancienne en relachement, sinon la plus ancienne tout court.
            Voix* choisie = nullptr;
            for (auto& v : voix)
                if (v.vivante() && ! v.estTenue() && (choisie == nullptr || v.depuis() < choisie->depuis()))
                    choisie = &v;
            if (choisie == nullptr)
                for (auto& v : voix)
                    if (v.vivante() && (choisie == nullptr || v.depuis() < choisie->depuis()))
                        choisie = &v;
            if (choisie != nullptr)
                choisie->etouffer();
        }
        demarrer (numero, velocite);
    }

    void noteOff (int numero) noexcept
    {
        if (cible.role == Role::basse)
        {
            depiler (numero);
            Voix* v = voixSolo();
            if (v == nullptr || v->numero() != numero)
                return;
            if (tenues > 0)
            {
                v->viser (pile[static_cast<size_t> (tenues - 1)]); // retour a la note encore tenue
                derniere = v->numero();
            }
            else
                v->relacher();
            return;
        }
        for (auto& v : voix)
            if (v.vivante() && v.estTenue() && v.numero() == numero)
                v.relacher();
    }

    /** Toutes les notes relachees (CC 123, CC 120, changement de role). */
    void toutRelacher() noexcept
    {
        tenues = 0;
        for (auto& v : voix)
            if (v.vivante() && v.estTenue())
                v.relacher();
    }

    /** Silence immediat, etat remis a neuf. */
    void toutCouper() noexcept
    {
        for (auto& v : voix)
            v.couper();
        tenues = 0;
        derniere = -1;
        viderSortie();
        repos = reposMax;
    }

    /** Nombre de voix qui sonnent (fondus compris) : pour l'affichage et les tests. */
    int voixActives() const noexcept
    {
        int n = 0;
        for (const auto& v : voix)
            n += v.estLibre() ? 0 : 1;
        return n;
    }

    /** Ecrit `nombre` echantillons stereo, bornes a 1 en valeur absolue. */
    void rendre (float* gauche, float* droite, int nombre) noexcept
    {
        for (int n = 0; n < nombre; ++n)
        {
            if (repos >= reposMax && voixActives() == 0)
            {
                // Plus rien ne sonne et les filtres de sortie se sont vides : silence exact, sans calcul.
                // Le pas de controle continue de tourner pour que les reglages restent lisses.
                for (int o = 0; o < facteur; ++o)
                    avancerControle();
                gauche[n] = droite[n] = 0.0f;
                continue;
            }

            float g[2] {}, d[2] {};
            bool sonne = false;
            for (int o = 0; o < facteur; ++o)
            {
                avancerControle();
                float milieu = 0.0f, cote = 0.0f;
                for (auto& v : voix)
                    if (! v.estLibre())
                    {
                        v.suivant (commun, milieu, cote);
                        sonne = true;
                    }
                if (cible.role == Role::basse)
                {
                    // Le grave reste au centre : les cotes passent par un passe-haut a 150 Hz, deux poles.
                    coteBas1 += (cote - coteBas1) * partCote;
                    cote -= coteBas1;
                    coteBas2 += (cote - coteBas2) * partCote;
                    cote -= coteBas2;
                }
                gainSature += (gainDeSaturation (cible.saturation) - gainSature) * partGain;
                // La tangente borne la somme a 1 ; le niveau est rattrape pour que le bouton ne monte pas le volume.
                const float rattrapage = std::sqrt (niveauParVoix / gainSature);
                g[o] = tanhRapide ((milieu + cote * largeurCotes) * gainSature) * rattrapage;
                d[o] = tanhRapide ((milieu - cote * largeurCotes) * gainSature) * rattrapage;
            }
            float sortieG = facteur == 2 ? demiG.traiter (g[0], g[1]) : g[0];
            float sortieD = facteur == 2 ? demiD.traiter (d[0], d[1]) : d[0];
            if (! std::isfinite (sortieG) || ! std::isfinite (sortieD))
            {
                toutCouper(); // ne devrait pas arriver : filet contre une valeur non finie
                sortieG = sortieD = 0.0f;
            }
            repos = sonne ? 0 : repos + 1;
            if (repos == reposMax)
                viderSortie();
            gauche[n] = std::clamp (sortieG, -1.0f, 1.0f);
            droite[n] = std::clamp (sortieD, -1.0f, 1.0f);
        }
    }

private:
    struct Lisse
    {
        float forme = 0.0f, epaisseur = 0.0f, log2Coupure = 8.0f, resonance = 0.0f, balayage = 0.0f, suivi = 0.0f,
              accent = 0.0f;
    };

    static constexpr float glisseMin = 0.0005f;  // en dessous, pas de glisse : chaque note repart
    static constexpr int reposMax = 4096;        // echantillons de silence avant l'arret complet
    static constexpr float largeurCotes = 0.7f;
    // Niveau d'entree de la saturation : la somme des voix y entre a 0,5 par voix. De 1 (presque propre) a 32.
    static float gainDeSaturation (float saturation) noexcept
    {
        return niveauParVoix * std::exp2 (5.0f * std::clamp (saturation, 0.0f, 1.0f));
    }

public:
    /** Variables d'etat : amortissement pour une resonance de 0 a 1 (de plat, Q 0,7, a tres resonant, Q 20),
        et niveau d'entree qui evite que la resonance fasse exploser le niveau. Publics : l'interface dessine avec. */
    static float amortissementDe (float resonance) noexcept { return 1.414f - 1.364f * resonance; }
    static float entreeDe (float amortissement) noexcept { return std::pow (amortissement / 1.414f, 0.35f); }
    static float retourDe (float resonance) noexcept { return 4.1f * resonance; }

private:
    void avancerControle() noexcept
    {
        if (--avantControle > 0)
            return;
        avantControle = pasDeControle;
        const auto vers = [this] (float& valeur, float visee) { valeur += (visee - valeur) * partLissage; };
        vers (lisse.forme, cible.forme);
        vers (lisse.epaisseur, cible.epaisseur);
        vers (lisse.log2Coupure, std::log2 (std::max (20.0f, cible.coupure)));
        vers (lisse.resonance, cible.resonance);
        vers (lisse.balayage, cible.balayage);
        vers (lisse.suivi, cible.suivi);
        vers (lisse.accent, cible.accent);
        calculer();
        for (auto& v : voix)
            if (! v.estLibre())
                v.controler (commun);
    }

    /** Des reglages lisses vers ce que lisent les voix. */
    void calculer() noexcept
    {
        auto& c = commun;
        const float forme = std::clamp (lisse.forme, 0.0f, 1.0f);
        c.melange = std::min (1.0f, 2.0f * forme);
        c.largeur = forme <= 0.5f ? 0.5f : 0.5f - (forme - 0.5f) * 0.9f; // jusqu'a 5 % : impulsion fine

        const float e = std::clamp (lisse.epaisseur, 0.0f, 1.0f);
        if (e < 1.0e-4f)
        {
            c.oscillateurs = 1;
            c.gainCentre = 1.0f;
            c.gainCote = 0.0f;
        }
        else
        {
            // Sept oscillateurs. Les cotes arrivent vite (pleins a 25 %), puis c'est le desaccord qui grandit.
            static constexpr double ecart[oscillateursMax] = { 0.0, -1.0, 1.0, -0.62, 0.66, -0.3, 0.34 };
            const float cotes = 0.8f * std::sqrt (std::min (1.0f, 4.0f * e));
            const float norme = 1.0f / std::sqrt (1.0f + 6.0f * cotes * cotes);
            const double cents = 60.0 * std::pow (static_cast<double> (e), 1.5);
            c.oscillateurs = oscillateursMax;
            c.gainCentre = norme;
            c.gainCote = cotes * norme;
            for (int i = 1; i < oscillateursMax; ++i)
                c.rapport[i] = std::exp2 (cents * ecart[i] / 1200.0);
        }

        const float r = std::clamp (lisse.resonance, 0.0f, 1.0f);
        c.filtre = cible.filtre;
        c.retour = retourDe (r);
        c.amortissement = amortissementDe (r);
        c.entreeEtat = entreeDe (c.amortissement);
        c.log2Coupure = lisse.log2Coupure;
        c.balayage = 7.0f * std::clamp (lisse.balayage, 0.0f, 1.0f);
        c.suivi = std::clamp (lisse.suivi, 0.0f, 1.0f);
        const float accent = std::clamp (lisse.accent, 0.0f, 1.0f);
        c.accentFiltre = 2.5f * accent;
        c.gainAccent = 1.0f + 0.6f * accent;

        // Glisse : `glisse` est le temps pour faire 95 % du chemin.
        c.partGlisse = cible.glisse <= glisseMin
                           ? 1.0f
                           : static_cast<float> (1.0 - std::exp (-pasDeControle * 3.0 / (static_cast<double> (cible.glisse) * c.cadence)));

        if (cible.geste != gesteCalcule || std::abs (cible.duree - dureeCalculee) > 1.0e-6f || std::abs (accent - accentCalcule) > 1.0e-6f)
        {
            gesteCalcule = cible.geste;
            dureeCalculee = cible.duree;
            accentCalcule = accent;
            formerLeGeste (accent);
        }
    }

    /** Les cinq gestes : la forme du niveau et celle du filtre. Durees en secondes pour Duree au milieu. */
    void formerLeGeste (float accent) noexcept
    {
        const double k = std::exp2 ((static_cast<double> (std::clamp (cible.duree, 0.0f, 1.0f)) - 0.5) * 6.0);
        const double cadence = commun.cadence, controle = commun.cadence / pasDeControle;
        const double vif = 1.0 - 0.5 * static_cast<double> (accent); // une note accentuee referme le filtre plus vite
        const auto former = [&] (double aN, double cN, float tN, double rN, double aF, double cF, float tF) {
            commun.niveau.regler (cadence, aN, cN, tN, rN);
            commun.formeFiltre.regler (controle, aF, cF, tF, rN);
            commun.formeFiltreAccent.regler (controle, aF, cF * vif, tF, rN);
        };
        switch (cible.geste)
        {
            case Geste::frappe:  former (0.0005, 0.60 * k, 0.0f, std::max (0.02, 0.03 * k), 0.0005, 0.25 * k, 0.0f); break;
            case Geste::pince:   former (0.001, 1.80 * k, 0.0f, 0.25 * k, 0.0005, 0.50 * k, 0.0f); break;
            case Geste::souffle: former (0.05 * k, 0.30 * k, 0.75f, 0.12 * k, 0.08 * k, 0.40 * k, 0.5f); break;
            case Geste::frotte:  former (0.30 * k, 0.30 * k, 1.0f, 0.45 * k, 0.50 * k, 0.50 * k, 1.0f); break;
            case Geste::tenu:    former (0.001, 0.10, 1.0f, 0.012, 0.0005, 0.20 * k, 0.0f); break;
        }
    }

    void demarrer (int numero, float velocite) noexcept
    {
        Voix* libre = nullptr;
        for (auto& v : voix)
            if (v.estLibre())
            {
                libre = &v;
                break;
            }
        if (libre == nullptr)
        {
            // Toutes prises (huit notes et quatre fondus) : on reprend net la voix la plus eteinte.
            for (auto& v : voix)
                if (v.estEtouffee() && (libre == nullptr || v.reste() < libre->reste()))
                    libre = &v;
            if (libre == nullptr)
                libre = &voix[0];
        }

        double phases[oscillateursMax];
        for (int i = 0; i < oscillateursMax; ++i)
        {
            // Remis a zero : l'oscillateur du centre part de son passage par zero, les cotes d'un etalement fixe.
            // Libre : tirage seme, pour que deux rendus restent identiques.
            static constexpr double fixes[oscillateursMax] = { 0.5, 0.137, 0.803, 0.345, 0.621, 0.914, 0.258 };
            graine = graine * 1664525u + 1013904223u;
            phases[i] = cible.phaseZero ? fixes[i] : static_cast<double> (graine >> 8) / 16777216.0;
        }
        const bool glisseToujours = cible.glisse > glisseMin && cible.modeGlisse == ModeGlisse::toujours && derniere >= 0;
        libre->demarrer (numero, velocite, velocite >= seuilAccent, glisseToujours ? derniere : numero, compteur,
                         phases, commun);
        derniere = numero;
        repos = 0;
    }

    /** La voix de la note tenue en role Basse. Une voix en relachement n'en est pas une : apres un passage du role
        Libre au role Basse, les queues de l'accord sonnent encore et ne doivent pas prendre les note off. */
    Voix* voixSolo() noexcept
    {
        for (auto& v : voix)
            if (v.vivante() && v.estTenue())
                return &v;
        return nullptr;
    }

    void empiler (int numero) noexcept
    {
        depiler (numero);
        if (tenues == static_cast<int> (pile.size()))
        {
            std::copy (pile.begin() + 1, pile.end(), pile.begin());
            --tenues;
        }
        pile[static_cast<size_t> (tenues++)] = numero;
    }

    void depiler (int numero) noexcept
    {
        const auto fin = pile.begin() + tenues;
        const auto ou = std::find (pile.begin(), fin, numero);
        if (ou != fin)
        {
            std::copy (ou + 1, fin, ou);
            --tenues;
        }
    }

    void viderSortie() noexcept
    {
        demiG.vider();
        demiD.vider();
        coteBas1 = coteBas2 = 0.0f;
    }

    std::array<Voix, nombreDeVoix> voix;
    Commun commun;
    Reglages cible;
    Lisse lisse;
    DemiBande demiG, demiD;
    std::array<int, 16> pile {}; // notes tenues en role Basse, la derniere au bout
    int tenues = 0, derniere = -1;
    int facteur = 2, avantControle = 0, repos = reposMax;
    float partLissage = 1.0f, partGain = 1.0f, partCote = 0.0f, gainSature = niveauParVoix;
    float coteBas1 = 0.0f, coteBas2 = 0.0f;
    Geste gesteCalcule = Geste::tenu;
    float dureeCalculee = -1.0f, accentCalcule = -1.0f;
    std::uint32_t graine = 0x2545f491u;
    std::uint64_t compteur = 0;
    bool aCaler = true;
};
} // namespace humus
