// Le jeu au souffle : ce qui separe un instrument a vent MIDI du moteur de Humus.
// Souffle, roulis, tangage et molette deviennent des reglages du moteur, recalcules a pas fixe.
// C++ pur, sans JUCE, sans allocation dans `rendre`.
#pragma once

#include "Moteur.h" // plugins/humus/src/moteur : utilise par son chemin, jamais copie

#include <algorithm>
#include <array>
#include <cmath>

namespace roseau
{
enum class Source { automatique, cc11, cc2, pression, clavier };
constexpr int nombreDeSources = 5;
constexpr int nombreDeSons = 3;

/** L'instrument et le joueur. Ne depend jamais du son choisi. */
struct Profil
{
    Source source = Source::automatique;
    float courbe = 0.5f;        // 0..1 : 0,5 droite ; plus haut, un souffle doux donne deja du son
    float lissage = 0.015f;     // secondes
    float glisseMin = 0.020f;   // secondes, roulis au repos
    float glisseCourbe = 0.5f;  // 0..1 : plus haut, le long glisse n'arrive qu'en fin de course
    bool roulisAuMilieu = false; // repos a 64 (reglage « bidirectionnel » du Sylphyo), sinon a 0
    int ccGlisse = 76, ccTimbre = 75;
    float zone = 0.15f;         // 0..1 : part de la course du tangage qui ne fait rien autour de l'horizontale
    float molette = 2.0f;       // demi-tons
};

/** La facade. Au milieu, chaque potard laisse le son tel qu'il est ecrit. */
struct Facade
{
    int son = 0;
    float ouverture = 0.5f, eclat = 0.5f, timbre = 0.5f, epaisseur = 0.0f, chaleur = 0.5f, tangage = 0.5f; // 0..1
    float glisseMax = 1.0f; // secondes
};

/** Un son : des reglages du moteur, et la course qu'y prennent les gestes. */
struct Son
{
    humus::Reglages r;
    float ouverture = 3.0f;     // octaves que le souffle ouvre, potard Ouverture au milieu
    float courseTimbre = 0.2f;  // deplacement de la Forme, potard Timbre ou tangage a fond
    float gain = 1.0f;          // pour que les trois sons aient le meme niveau
};

inline Son sonNumero (int numero) noexcept
{
    Son s;
    auto& r = s.r;
    r.role = humus::Role::melodie;
    r.geste = humus::Geste::tenu;
    r.modeGlisse = humus::ModeGlisse::liees;
    r.accent = 0.0f;
    r.f1.balayage = 0.0f;
    switch (std::clamp (numero, 0, nombreDeSons - 1))
    {
        case 0: // Flute : presque un son pur, un peu d'air
            r.a = { 5, 0.12f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
            r.b = { 5, 0.0f, 0.0f, 0.30f, 1, 0.0f, 3.0f };
            r.bruit = 0.3f;
            r.bruitCouleur = 0.6f;
            r.f1 = { humus::TypeFiltre::passeBas, 420.0f, 0.05f, 0.0f, 0.9f };
            r.saturation = 0.05f;
            s.ouverture = 2.0f;
            s.courseTimbre = 0.12f;
            s.gain = 0.93f;
            break;
        case 1: // Lead chaud : deux scies a peine desaccordees, filtre ferme, grave dessous
            r.a = { 0, 0.18f, 0.0f, 0.85f, 0, 0.0f, -2.0f };
            r.b = { 0, 0.0f, 0.0f, 0.5f, 0, 0.0f, 3.0f };
            r.grave = 0.28f;
            r.f1 = { humus::TypeFiltre::echelle, 600.0f, 0.12f, 0.0f, 0.6f };
            r.saturation = 0.25f;
            s.ouverture = 2.5f;
            s.courseTimbre = 0.3f;
            s.gain = 1.0f;
            break;
        default: // Lead psy : le filtre chante et s'ouvre avec le souffle
            r.a = { 0, 0.0f, 0.0f, 0.9f, 0, 0.0f, 0.0f };
            r.b = { 0, 0.4f, 0.0f, 0.55f, -1, 0.0f, 5.0f };
            r.f1 = { humus::TypeFiltre::echelle, 900.0f, 0.55f, 0.0f, 0.5f };
            r.saturation = 0.35f;
            s.ouverture = 3.5f;
            s.courseTimbre = 0.35f;
            s.gain = 0.77f;
            break;
    }
    return s;
}

class Instrument
{
public:
    void preparer (double frequence) noexcept
    {
        cadence = frequence;
        moteur.preparer (frequence);
        // L'etendue de la molette est geree ici : le moteur recoit toujours des demi-tons sur sa plus grande etendue.
        moteur.controleur (101, 0);
        moteur.controleur (100, 0);
        moteur.controleur (6, etendueMoteur);
        reposer();
        trouvee = Source::automatique;
        recu = false;
        notes.fill (false);
        tenues = 0;
        enSuspens = -1;
        lisse = 0.0f;
        penche = 0.0f;
        avantPas = 0;
        phase = PhaseSon::joue;
        fondu = 1.0f;
        sonEnCours = std::clamp (facade.son, 0, nombreDeSons - 1);
        son = sonNumero (sonEnCours);
        gain = son.gain;
        appliquer();
    }

    void regler (const Profil& p, const Facade& f) noexcept
    {
        if (p.source != profil.source)
        {
            trouvee = Source::automatique;
            souffle = 0.0f;
            recu = false;
        }
        // Un geste dont le sens change repart du repos : l'ancienne valeur n'y veut plus rien dire.
        if (p.roulisAuMilieu != profil.roulisAuMilieu || p.ccGlisse != profil.ccGlisse)
            roulis = p.roulisAuMilieu ? 64 : 0;
        if (p.ccTimbre != profil.ccTimbre)
            tangage = 64;
        const bool moletteChange = std::abs (p.molette - profil.molette) > 1.0e-6f;
        profil = p;
        facade = f;
        if (moletteChange)
            envoyerMolette();
    }

    void noteOn (int numero, float velocite) noexcept
    {
        if (numero < 0 || numero > 127)
            return;
        if (profil.source == Source::clavier)
            souffle = std::clamp (velocite, 0.0f, 1.0f);
        if (! notes[static_cast<size_t> (numero)])
        {
            notes[static_cast<size_t> (numero)] = true;
            ++tenues;
        }
        // La velocite n'a pas d'effet : le souffle seul fait le niveau.
        moteur.noteOn (numero, velociteFixe);
        if (enSuspens >= 0 && enSuspens != numero)
            moteur.noteOff (enSuspens); // la note d'avant attendait : la nouvelle l'a prise sans trou
        enSuspens = -1;
    }

    void noteOff (int numero) noexcept
    {
        if (numero < 0 || numero > 127 || ! notes[static_cast<size_t> (numero)])
            return;
        notes[static_cast<size_t> (numero)] = false;
        --tenues;
        if (tenues == 0 && profil.source != Source::clavier && souffle > 0.0f)
        {
            // On souffle encore : la note tient un instant, le temps que la suivante arrive.
            enSuspens = numero;
            resteSuspens = static_cast<int> (tenueEntreNotes * cadence);
            return;
        }
        moteur.noteOff (numero);
    }

    void controleur (int numero, int valeur) noexcept
    {
        const int v = std::clamp (valeur, 0, 127);
        if (numero == 11)
            souffler (Source::cc11, v);
        else if (numero == 2)
            souffler (Source::cc2, v);
        if (numero == profil.ccGlisse)
            roulis = v;
        if (numero == profil.ccTimbre)
            tangage = v;
        if (numero == 121)
            reposer();
        else if (numero == 120 || numero == 123)
            toutRelacher();
        // Tout le reste (slider CC 1, 12, 13, boussole, volume CC 7, RPN) est ignore expres.
    }

    void pression (int valeur) noexcept { souffler (Source::pression, std::clamp (valeur, 0, 127)); }

    /** Molette de hauteur, de -1 a 1. */
    void hauteurMolette (float valeur) noexcept
    {
        molette = std::isfinite (valeur) ? std::clamp (valeur, -1.0f, 1.0f) : 0.0f;
        envoyerMolette();
    }

    void toutRelacher() noexcept
    {
        notes.fill (false);
        tenues = 0;
        enSuspens = -1;
        moteur.toutRelacher();
    }

    /** Silence tout de suite, gestes au repos : l'hote a coupe le plugin et a pu avaler des messages. */
    void couper() noexcept
    {
        toutRelacher();
        moteur.toutCouper();
        reposer();
        lisse = penche = 0.0f;
    }

    void rendre (float* gauche, float* droite, int nombre) noexcept
    {
        int position = 0;
        while (position < nombre)
        {
            if (avantPas == 0)
            {
                avancer();
                avantPas = pas;
            }
            const int n = std::min (avantPas, nombre - position);
            moteur.rendre (gauche + position, droite + position, n);
            for (int i = position; i < position + n; ++i)
            {
                avancerFondu();
                gauche[i] = nettoyer (gauche[i] * fondu * gain);
                droite[i] = nettoyer (droite[i] * fondu * gain);
            }
            position += n;
            avantPas -= n;
        }
    }

    // Pour l'interface et les tests.
    float souffleLisse() const noexcept { return lisse; }                 // 0..1, apres la courbe
    float roulisNormal() const noexcept
    {
        return profil.roulisAuMilieu ? std::min (1.0f, std::abs (static_cast<float> (roulis) - 64.0f) / 63.0f)
                                     : static_cast<float> (roulis) / 127.0f;
    }
    float tangageNormal() const noexcept                                  // -1..1, zone neutre retiree
    {
        const float x = std::clamp ((static_cast<float> (tangage) - 64.0f) / 63.0f, -1.0f, 1.0f);
        const float zone = std::clamp (profil.zone, 0.0f, 0.9f);
        const float dehors = std::max (0.0f, std::abs (x) - zone) / (1.0f - zone);
        return x < 0.0f ? -dehors : dehors;
    }
    float tempsDeGlisse() const noexcept                                  // secondes
    {
        const float bas = std::max (0.001f, profil.glisseMin);
        const float haut = std::max (bas, facade.glisseMax);
        const float course = std::pow (roulisNormal(), std::exp2 (4.0f * (profil.glisseCourbe - 0.5f)));
        return bas * std::pow (haut / bas, course);
    }
    bool souffleRecu() const noexcept { return recu; }
    int voixActives() const noexcept { return moteur.voixActives(); }

private:
    enum class PhaseSon { joue, descend, attend };

    static constexpr int pas = 32;                 // echantillons entre deux lectures des gestes
    static constexpr int etendueMoteur = 48;       // demi-tons, le plus large que le moteur accepte
    static constexpr float velociteFixe = 0.75f;   // sous le seuil d'accent du moteur
    static constexpr double tenueEntreNotes = 0.12;

    /** Sous -300 dB, zero : les filtres de sortie du moteur finissent en restes infimes, le silence doit etre exact. */
    static float nettoyer (float x) noexcept { return std::abs (x) < 1.0e-15f ? 0.0f : x; }

    void souffler (Source venue, int valeur) noexcept
    {
        if (profil.source == Source::clavier)
            return;
        if (profil.source == Source::automatique)
        {
            // Le premier message qui porte du souffle designe la source : le Sylphyo peut en envoyer plusieurs
            // copies, et deux courbes melees feraient trembler le son.
            if (trouvee == Source::automatique && valeur > 0)
                trouvee = venue;
            if (venue != trouvee)
                return;
        }
        else if (venue != profil.source)
            return;
        recu = true;
        souffle = static_cast<float> (valeur) / 127.0f;
    }

    void reposer() noexcept
    {
        souffle = 0.0f;
        roulis = profil.roulisAuMilieu ? 64 : 0;
        tangage = 64;
        molette = 0.0f;
        envoyerMolette();
    }

    void envoyerMolette() noexcept
    {
        moteur.hauteurMolette (molette * profil.molette / static_cast<float> (etendueMoteur));
    }

    void avancer() noexcept
    {
        const float vise = souffle <= 0.0f ? 0.0f : std::pow (souffle, std::exp2 (4.0f * (0.5f - profil.courbe)));
        // Un petit pas se lisse a fond (les marches des 7 bits), un grand passe vite (un coup de langue).
        const float ecart = std::abs (vise - lisse);
        const float temps = std::max (0.0005f, profil.lissage / (1.0f + 12.0f * ecart));
        lisse += (vise - lisse) * (1.0f - std::exp (-static_cast<float> (pas) / (temps * static_cast<float> (cadence))));
        if (std::abs (vise - lisse) < 1.0e-5f)
            lisse = vise;
        penche += (tangageNormal() - penche) * (1.0f - std::exp (-static_cast<float> (pas) / (0.03f * static_cast<float> (cadence))));

        if (enSuspens >= 0)
        {
            resteSuspens -= pas;
            if (resteSuspens <= 0 || (souffle <= 0.0f && lisse <= 0.0f))
            {
                moteur.noteOff (enSuspens);
                enSuspens = -1;
            }
        }
        appliquer();
    }

    void appliquer() noexcept
    {
        humus::Reglages r = son.r;
        const float penchant = penche * facade.tangage * 2.0f;
        // En octaves autour de la coupure ecrite du son. Le moteur en retire encore une et demie sans
        // souffle ; le dernier terme les rend, pour qu'Ouverture a zero ne touche vraiment pas au filtre.
        const float octaves = (facade.eclat - 0.5f) * 5.0f + 0.8f * penchant
                              - son.ouverture * 2.0f * facade.ouverture * (1.0f - lisse)
                              + 1.5f * std::max (0.0f, 1.0f - 2.0f * facade.ouverture) * (1.0f - lisse);
        r.eclat = std::clamp (0.5f + octaves / 8.0f, 0.0f, 1.0f);
        r.timbre = std::clamp (0.5f + son.courseTimbre * (2.0f * facade.timbre - 1.0f + 0.5f * penchant), 0.0f, 1.0f);
        r.epaisseur = facade.epaisseur;
        r.saturation = std::clamp (r.saturation + 0.8f * (facade.chaleur - 0.5f), 0.0f, 1.0f);
        r.souffle = lisse;
        r.glisse = tempsDeGlisse();
        moteur.regler (r);
    }

    /** Changer de son : on descend, on change quand plus rien ne s'entend, on laisse le moteur s'installer, on remonte. */
    void avancerFondu() noexcept
    {
        const float pasFondu = static_cast<float> (1.0 / (0.008 * cadence));
        switch (phase)
        {
            case PhaseSon::joue:
                if (std::clamp (facade.son, 0, nombreDeSons - 1) != sonEnCours)
                    phase = PhaseSon::descend;
                else if (fondu < 1.0f)
                    fondu = std::min (1.0f, fondu + pasFondu);
                break;
            case PhaseSon::descend:
                fondu = std::max (0.0f, fondu - pasFondu);
                if (fondu <= 0.0f)
                {
                    sonEnCours = std::clamp (facade.son, 0, nombreDeSons - 1);
                    son = sonNumero (sonEnCours);
                    gain = son.gain;
                    attente = static_cast<int> (0.04 * cadence);
                    phase = PhaseSon::attend;
                }
                break;
            case PhaseSon::attend:
                if (--attente <= 0)
                    phase = PhaseSon::joue;
                break;
        }
    }

    humus::Moteur moteur;
    Profil profil;
    Facade facade;
    Son son;
    double cadence = 48000.0;
    std::array<bool, 128> notes {};
    int tenues = 0, enSuspens = -1, resteSuspens = 0;
    Source trouvee = Source::automatique;
    bool recu = false;
    float souffle = 0.0f, lisse = 0.0f, penche = 0.0f, molette = 0.0f;
    int roulis = 0, tangage = 64, avantPas = 0;
    int sonEnCours = 0, attente = 0;
    PhaseSon phase = PhaseSon::joue;
    float fondu = 1.0f, gain = 1.0f;
};
} // namespace roseau
