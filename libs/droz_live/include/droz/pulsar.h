// Pulsar : enregistrer un geste et le faire boucler. On appuie sur Rec, on bouge un reglage, ca tourne.
// Cellule de base : 2 mesures (1 a 16 possibles). Le geste est cale sur la mesure, rejoue a l'identique
// (meme position, meme valeur : export = ecoute). Taille fixe, sans allocation : utilisable dans processBlock.
// Sert a Cosmogony (energie, energie par bus) et a Biocycles (n'importe quel parametre du synthe heberge) ;
// un geste enregistre peut devenir une courbe de Biocycles (points() donne la forme).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace droz::pulsar
{
constexpr int pointsParMesure = 64; // une double-croche = 4 points en 4/4
constexpr int maxMesures = 16;
constexpr int maxPoints = pointsParMesure * maxMesures;

enum class Phase : uint8_t
{
    vide = 0,    // rien d'enregistre : le reglage passe tel quel
    attente,     // Rec appuye : l'enregistrement part a la prochaine mesure
    enregistre,  // on ecrit ce que fait la main
    boucle       // le geste tourne ; toucher le reglage le remplace tant qu'on le tient (voir main())
};

class Pulsar
{
public:
    /** Longueur de la cellule, en mesures (1 a 16). Prise en compte au prochain Rec. */
    void longueur (int mesures) noexcept { longueurDemandee = std::clamp (mesures, 1, maxMesures); }
    int longueur() const noexcept { return nbMesures; }

    /** Rec : arme l'enregistrement. Rec pendant l'enregistrement = arreter tout de suite et boucler ce qui est fait
        (la cellule est raccourcie a la mesure entiere suivante). */
    void rec() noexcept
    {
        if (phase == Phase::enregistre)
        {
            finirTot = true;
            return;
        }
        phase = Phase::attente;
    }

    /** Efface le geste : le reglage repasse a la main. */
    void effacer() noexcept
    {
        phase = Phase::vide;
        rempli = 0;
    }

    /** La main touche ou lache le reglage. Pendant la boucle, la main a la priorite tant qu'elle tient. */
    void main (bool tenue) noexcept { mainTenue = tenue; }

    /**
        Un bloc : position en noires [debut, fin), mesure en noires, valeur actuelle du reglage (0 a 1).
        Renvoie la valeur a utiliser : la boucle quand elle tourne, sinon la valeur de la main.
    */
    float avancer (double debut, double fin, double noiresParMesure, float valeurMain) noexcept
    {
        const double mesure = noiresParMesure > 0.0 ? noiresParMesure : 4.0;
        if (fin < debut)
            debut = fin; // saut de l'hote

        if (phase == Phase::attente)
        {
            const double depart = std::ceil (debut / mesure - 1e-9) * mesure;
            if (depart < fin)
            {
                phase = Phase::enregistre;
                origine = depart;
                nbMesures = longueurDemandee;
                rempli = 0;
                finirTot = false;
                derniere = valeurMain;
            }
        }

        if (phase == Phase::enregistre)
        {
            const int total = nbMesures * pointsParMesure;
            const int jusqua = std::clamp ((int) std::floor ((fin - origine) / mesure * pointsParMesure), 0, total);
            for (int i = rempli; i < jusqua; ++i)
                points_[(size_t) i] = valeurMain;
            rempli = std::max (rempli, jusqua);
            derniere = valeurMain;

            if (finirTot && rempli < total)
            {
                // Arret avant la fin : on garde des mesures entieres (au moins une).
                const int mesuresFaites = std::max (1, (rempli + pointsParMesure - 1) / pointsParMesure);
                for (int i = rempli; i < mesuresFaites * pointsParMesure; ++i)
                    points_[(size_t) i] = valeurMain;
                nbMesures = mesuresFaites;
                rempli = nbMesures * pointsParMesure;
            }
            if (rempli >= nbMesures * pointsParMesure)
            {
                phase = Phase::boucle;
                finirTot = false;
            }
            return valeurMain;
        }

        if (phase == Phase::boucle && ! mainTenue)
            return valeurA (fin, mesure);
        return valeurMain;
    }

    /** Valeur de la boucle a une position donnee (interpolee entre deux points). */
    float valeurA (double position, double noiresParMesure) const noexcept
    {
        if (rempli == 0)
            return derniere;
        const double longueurNoires = nbMesures * noiresParMesure;
        double t = std::fmod (position - origine, longueurNoires);
        if (t < 0.0)
            t += longueurNoires;
        const double x = t / noiresParMesure * pointsParMesure;
        const int total = nbMesures * pointsParMesure;
        const int i = std::clamp ((int) x, 0, total - 1);
        const int j = (i + 1) % total;
        const float f = (float) (x - (double) i);
        return points_[(size_t) i] + f * (points_[(size_t) j] - points_[(size_t) i]);
    }

    Phase etat() const noexcept { return phase; }
    /** Ou en est l'enregistrement ou la boucle, de 0 a 1 (pour l'anneau de l'interface). */
    float progression (double position, double noiresParMesure) const noexcept
    {
        if (phase != Phase::enregistre && phase != Phase::boucle)
            return 0.0f;
        const double l = nbMesures * (noiresParMesure > 0.0 ? noiresParMesure : 4.0);
        double t = std::fmod (position - origine, l);
        if (t < 0.0)
            t += l;
        return (float) (t / l);
    }

    /** La forme enregistree (nbPoints() valeurs de 0 a 1), pour en faire une courbe de Biocycles ou la sauver. */
    const std::array<float, maxPoints>& points() const noexcept { return points_; }
    int nbPoints() const noexcept { return phase == Phase::boucle ? nbMesures * pointsParMesure : 0; }

    /** Recharge une boucle sauvee (etat du plugin). */
    void charger (const float* valeurs, int mesures, double origineNoires) noexcept
    {
        nbMesures = longueurDemandee = std::clamp (mesures, 1, maxMesures);
        const int total = nbMesures * pointsParMesure;
        for (int i = 0; i < total; ++i)
            points_[(size_t) i] = std::clamp (std::isfinite (valeurs[i]) ? valeurs[i] : 0.0f, 0.0f, 1.0f);
        rempli = total;
        origine = origineNoires;
        phase = Phase::boucle;
    }
    double origineNoires() const noexcept { return origine; }

private:
    std::array<float, maxPoints> points_ {};
    Phase phase = Phase::vide;
    int longueurDemandee = 2, nbMesures = 2, rempli = 0;
    double origine = 0.0;
    float derniere = 0.0f;
    bool mainTenue = false, finirTot = false;
};
} // namespace droz::pulsar
