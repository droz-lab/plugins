// Moteur de son de Humus, palier 3 : les voix, leur attribution selon le role, les macros et les messages de
// Compost, le mouvement (trois Ondes calees au tempo, la pression, huit liens vers les reglages), la place du role,
// la saturation, la sortie stereo.
// C++ pur, sans JUCE, sans allocation dans `rendre` : ce dossier est fait pour sortir un jour dans libs/ (Compost
// l'embarquera).
#pragma once

#include "Voix.h"

#include <array>
#include <cstdint>

namespace humus
{
constexpr int notesEnAccord = 8;                // roles Nappe et Libre
constexpr int voixEnReserve = 4;                // pour les fondus de voix reprises
constexpr int nombreDeVoix = notesEnAccord + voixEnReserve;
constexpr float niveauParVoix = 0.5f;
constexpr float seuilAccent = 99.5f / 127.0f;   // velocite 100 et plus

/** Les reglages d'une couche. Les deux couches ont les memes. */
struct ReglagesCouche
{
    int moteur = 0;          // 0 analogique, 1 a 4 les tables, 5 a 7 la FM
    float forme = 0.0f;      // 0..1
    float epaisseur = 0.0f;  // 0..1 : un oscillateur, puis sept de plus en plus desaccordes
    float niveau = 1.0f;     // 0..1, 0 = couche eteinte
    int octave = 0;          // -2..2
    float accord = 0.0f;     // demi-tons
    float fin = 0.0f;        // centiemes de demi-ton
};

/** Les reglages d'un filtre. Les deux filtres ont les memes. */
struct ReglagesFiltre
{
    TypeFiltre type = TypeFiltre::echelle;
    float coupure = 300.0f;   // Hz
    float resonance = 0.25f;  // 0..1
    float balayage = 0.55f;   // 0..1 : ouverture du filtre par son enveloppe
    float suivi = 0.5f;       // 0..1 : le filtre suit la hauteur
};

// --- Le mouvement : des sources (trois Ondes, la pression du clavier) font bouger des reglages par des liens.
constexpr int nombreDOndes = 3;
constexpr int nombreDeLiens = 8;
enum class FormeOnde { sinus, rampe, carre, hasard, derive };

/** Les sources d'un lien. Numeros stables : un projet les garde. */
enum Source : int { sAucune, sOnde1, sOnde2, sOnde3, sPression, nombreDeSources };

/** Les reglages qu'un lien peut faire bouger. Numeros stables : un projet les garde, on ajoute a la fin. */
enum Cible : int
{
    cAucune,
    cFormeA, cEpaisseurA, cNiveauA, cAccordA, cFinA,
    cFormeB, cEpaisseurB, cNiveauB, cAccordB, cFinB,
    cGrave, cBruit, cCouleur,
    cCoupure1, cResonance1, cBalayage1, cSuivi1,
    cCoupure2, cResonance2, cBalayage2, cSuivi2,
    cEnergie, cSouffle, cEclat, cTimbre, cEpaisseur, cEspace,
    cHauteur, cSaturation,
    // Les effets de Canopee (src/canopee) : ce moteur calcule leur mouvement, le plugin l'applique apres lui.
    cChene, cTremble, cSaule, cRetours, cSequoia,
    nombreDeCibles,
    nombreDeCiblesDuMoteur = cSaturation + 1
};

/** Calage au tempo : la duree d'un tour d'Onde, en noires (une mesure = quatre noires). De 8 mesures a la triple
    croche, pointees et triolets compris, du plus lent au plus rapide. */
constexpr int nombreDePas = 15;
inline double noiresParTour (int pas) noexcept
{
    static constexpr double noires[nombreDePas] = { 32.0, 16.0, 8.0, 4.0, 2.0, 1.5, 1.0, 0.75, 2.0 / 3.0, 0.5, 0.375,
                                                    1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    return noires[std::clamp (pas, 0, nombreDePas - 1)];
}

struct ReglagesOnde
{
    FormeOnde forme = FormeOnde::sinus;
    bool auTempo = false;   // vrai : un tour dure `pas` ; faux : `hertz` tours par seconde
    int pas = 3;            // rang dans `noiresParTour`
    float hertz = 1.0f;
    bool aLaNote = false;   // vrai : l'Onde repart de zero a chaque note qui demarre
};

/** Un lien : la source fait bouger la cible, de `dose` fois la course du reglage (de -1 a 1). */
struct Lien
{
    int source = sAucune, cible = cAucune;
    float dose = 0.0f;
};

/** Le mouvement d'avant le palier 3 : trois ondulations libres, lentes sur la Forme et sur les filtres, rapide sur la
    hauteur. */
inline std::array<ReglagesOnde, nombreDOndes> ondesDOrigine() noexcept
{
    std::array<ReglagesOnde, nombreDOndes> o;
    o[0].hertz = 0.19f;
    o[1].hertz = 0.31f;
    o[2].hertz = 5.3f;
    return o;
}
inline std::array<Lien, nombreDeLiens> liensDOrigine() noexcept
{
    std::array<Lien, nombreDeLiens> l;
    l[0] = { sOnde1, cFormeA, 0.18f };
    l[1] = { sOnde1, cFormeB, 0.18f };
    l[2] = { sOnde2, cEclat, 0.7f / 8.0f };
    l[3] = { sOnde3, cHauteur, 0.14f / 24.0f };
    return l;
}

/** Les reglages, en unites lisibles. Le plugin les remplit depuis ses parametres a chaque bloc. */
struct Reglages
{
    ReglagesCouche a, b { 0, 0.0f, 0.0f, 0.0f, 0, 0.0f, 0.0f }; // la couche B est eteinte au depart
    float grave = 0.0f;         // 0..1
    int graveOctaves = 1;       // 1 ou 2 octaves sous la note
    bool graveCarre = false;
    float bruit = 0.0f;         // 0..1
    float bruitCouleur = 0.5f;  // 0 sombre, 0,5 blanc, 1 clair
    ReglagesFiltre f1, f2 { TypeFiltre::passeBas, 2000.0f, 0.25f, 0.0f, 0.5f };
    Routage routage = Routage::seul;

    float duree = 0.5f;       // 0..1 : etire le geste, de 8 fois plus court a 8 fois plus long
    float saturation = 0.2f;  // 0..1
    float baffle = 0.0f;      // 0..1 : le haut-parleur d'un ampli, apres la saturation. 0 = rien, aucun calcul
    float niveau = 1.0f;      // 0..2 : le niveau du son, tout au bout (ne change pas la saturation)
    float glisse = 0.0f;      // secondes
    float accent = 0.5f;      // 0..1
    Role role = Role::basse;
    Geste geste = Geste::frappe;
    ModeGlisse modeGlisse = ModeGlisse::liees;
    bool phaseZero = true;

    // Les macros (la huitieme, le volume, est appliquee par le plugin apres le moteur).
    float energie = 1.0f;    // 0..1
    float souffle = 1.0f;    // 0..1
    float eclat = 0.5f;      // 0..1, neutre au milieu
    float timbre = 0.5f;     // 0..1, neutre au milieu
    float epaisseur = 0.0f;  // 0..1, s'ajoute a celle des couches
    float mouvement = 0.0f;  // 0..1 : la dose generale de tous les liens
    float espace = 0.5f;     // 0..1, 0,5 = la largeur d'origine

    float hauteur = 0.0f;    // demi-tons, -12..12 : decale tout le son

    // Le mouvement. Qui utilise le moteur sans regler les liens (Roseau) garde le meme son qu'avant le palier 3
    // quand il monte `mouvement`. Humus, lui, remplit tout depuis ses parametres.
    std::array<ReglagesOnde, nombreDOndes> ondes = ondesDOrigine();
    std::array<Lien, nombreDeLiens> liens = liensDOrigine();
};

/** Les roles qui laissent le bas (sous 100 Hz) a la basse et au kick. */
constexpr bool laisseLeBas (Role r) noexcept
{
    return r == Role::melodie || r == Role::nappe || r == Role::accords || r == Role::arpege || r == Role::contrechant;
}

/** Les messages de Compost que suivent les macros, dans l'ordre de `Moteur::message`. */
enum class Message { energie, souffle, eclat, timbre, volume };
constexpr int nombreDeMessages = 5;

class Moteur
{
public:
    void preparer (double frequenceEchantillonnage) noexcept
    {
        // Sous 70 kHz tout se calcule a la frequence double : le repliement des oscillateurs, du filtre et de la
        // saturation tombe au-dessus de l'audible, et le demi-bande le retire.
        facteur = frequenceEchantillonnage < 70000.0 ? 2 : 1;
        commun.cadence = frequenceEchantillonnage * facteur;
        commun.tables = &banque(); // calculee ici au premier passage, jamais dans `rendre`
        commun.coupureMax = static_cast<float> (std::min (20000.0, 0.45 * commun.cadence));
        commun.gMax = static_cast<float> (std::tan (pi * 0.45));
        commun.pasFondu = static_cast<float> (1.0 / (0.004 * commun.cadence));
        commun.partBruitBas = static_cast<float> (1.0 - std::exp (-2.0 * pi * 400.0 / commun.cadence));
        commun.partBruitHaut = static_cast<float> (1.0 - std::exp (-2.0 * pi * 4000.0 / commun.cadence));
        partLissage = static_cast<float> (1.0 - std::exp (-pasDeControle / (0.008 * commun.cadence)));
        partGain = static_cast<float> (1.0 - std::exp (-1.0 / (0.008 * commun.cadence)));
        partCote = static_cast<float> (1.0 - std::exp (-2.0 * pi * 150.0 / commun.cadence));
        partBas = static_cast<float> (1.0 - std::exp (-2.0 * pi * 100.0 / commun.cadence));
        partSource = static_cast<float> (1.0 - std::exp (-pasDeControle / (0.002 * commun.cadence)));
        partPression = static_cast<float> (1.0 - std::exp (-pasDeControle / (0.020 * commun.cadence)));
        graine = 0x2545f491u;
        avantControle = 0; // une reprise repart comme une instance neuve : meme rendu
        aCaler = true;
        dureeCalculee = accentCalcule = -1.0f; // la cadence a change : les enveloppes se recalculent
        messages.fill (1.0f);
        molette = 0.0f; // l'etendue de la molette, elle, est gardee : Compost ne l'envoie qu'une fois
        rpnFort = rpnFaible = 127;
        for (auto& o : ondes)
            o = EtatOnde {};
        pressionRecue = pressionLisse = 0.0f;
        std::fill (std::begin (mod), std::end (mod), 0.0f);
        tempo = 120.0;
        position = 0.0;
        enLecture = false;
        toutCouper();
        calculer();
    }

    /** Les reglages vises. Le premier appel apres `preparer` les prend d'un coup, les suivants sont lisses. */
    void regler (const Reglages& r) noexcept
    {
        if (r.role != cible.role)
            toutRelacher();
        Reglages sain = r;
        assainir (sain);
        cible = sain;
        if (aCaler)
        {
            aCaler = false;
            for (int i = 0; i < nombreDeLiens; ++i)
                branches[i] = cible.liens[static_cast<size_t> (i)];
            viser (lisse);
            gainSature = gainDeSaturation (cible.saturation);
            gainEntree = entreeVisee();
            gainSortie = sortieVisee();
            largeur = largeurVisee();
            baffleLisse = std::clamp (cible.baffle, 0.0f, 1.0f);
            reglerBaffle();
            baffleG.caler();
            baffleD.caler();
            douceur = douceurVisee();
            calculer();
        }
    }

    /** Le tempo et la position de l'hote, au debut du bloc qui va etre rendu. `noires` : position en noires depuis
        le debut du morceau. `lecture` faux (arret, ou hote qui ne donne pas de position) : les Ondes calees au tempo
        tournent seules. Sans tempo : en donner un non fini ou nul, 120 est pris. */
    void transport (double bpm, double noires, bool lecture) noexcept
    {
        tempo = std::isfinite (bpm) && bpm > 0.0 ? std::clamp (bpm, 20.0, 999.0) : 120.0;
        enLecture = lecture && std::isfinite (noires);
        if (enLecture)
            position = std::clamp (noires, -1.0e9, 1.0e9);
    }

    /** La pression du clavier apres l'attaque (aftertouch de canal), de 0 a 1. */
    void pression (float valeur) noexcept { pressionRecue = std::isfinite (valeur) ? std::clamp (valeur, 0.0f, 1.0f) : 0.0f; }

    /** Pour l'affichage : la valeur d'une source en ce moment (Ondes de -1 a 1, pression de 0 a 1), et la phase
        d'une Onde (0 a 1). */
    float valeurSource (int source) const noexcept
    {
        return source == sPression ? pressionLisse
                                   : (source >= sOnde1 && source <= sOnde3 ? ondes[source - sOnde1].valeur : 0.0f);
    }
    float phaseOnde (int onde) const noexcept
    {
        return static_cast<float> (ondes[std::clamp (onde, 0, nombreDOndes - 1)].phase);
    }

    /** Pour l'affichage : ce que le mouvement ajoute a un reglage en ce moment, en part de sa course. */
    float mouvementDe (int numeroDeCible) const noexcept { return mod[std::clamp (numeroDeCible, 0, nombreDeCibles - 1)]; }

    /** La valeur d'une Onde a une phase (0 a 1) de son tour numero `tour`. Le Hasard et la Derive tirent une valeur
        par tour, semee : meme tour, meme valeur. Publique : l'interface dessine avec. */
    static float formeDOnde (FormeOnde forme, double phase, std::int64_t tour, int onde) noexcept
    {
        const auto tirage = [onde] (std::int64_t n) noexcept
        {
            auto x = static_cast<std::uint64_t> (n) * std::uint64_t { 0x9e3779b97f4a7c15 }
                     + static_cast<std::uint64_t> (onde + 1) * std::uint64_t { 0xbf58476d1ce4e5b9 };
            x ^= x >> 30;
            x *= std::uint64_t { 0xbf58476d1ce4e5b9 };
            x ^= x >> 27;
            x *= std::uint64_t { 0x94d049bb133111eb };
            x ^= x >> 31;
            return static_cast<float> (static_cast<double> (x >> 40) / 8388608.0 - 1.0);
        };
        switch (forme)
        {
            case FormeOnde::sinus:  return static_cast<float> (std::sin (2.0 * pi * phase));
            case FormeOnde::rampe:  return static_cast<float> (2.0 * phase - 1.0);
            case FormeOnde::carre:  return phase < 0.5 ? 1.0f : -1.0f;
            case FormeOnde::hasard: return tirage (tour);
            case FormeOnde::derive:
            {
                const float a = tirage (tour), b = tirage (tour + 1);
                return a + (b - a) * static_cast<float> (0.5 - 0.5 * std::cos (pi * phase));
            }
        }
        return 0.0f;
    }

    /** Un controleur MIDI (0 a 127). CC 1, 11, 74, 71 et 7 : les macros que Compost pilote, 127 = le potard seul.
        CC 101, 100 et 6 : etendue de la molette de hauteur (RPN 0). CC 121 : tout revient au repos.
        CC 120 et 123 : toutes les notes relachees. */
    void controleur (int numero, int valeur) noexcept
    {
        const float v = static_cast<float> (std::clamp (valeur, 0, 127)) / 127.0f;
        switch (numero)
        {
            case 1:   messages[static_cast<size_t> (Message::energie)] = v; break;
            case 11:  messages[static_cast<size_t> (Message::souffle)] = v; break;
            case 74:  messages[static_cast<size_t> (Message::eclat)] = v; break;
            case 71:  messages[static_cast<size_t> (Message::timbre)] = v; break;
            case 7:   messages[static_cast<size_t> (Message::volume)] = v; break;
            case 101: rpnFort = valeur; break;
            case 100: rpnFaible = valeur; break;
            case 6:
                if (rpnFort == 0 && rpnFaible == 0)
                    etendueMolette = static_cast<float> (std::clamp (valeur, 0, 48));
                break;
            case 121:
                messages.fill (1.0f);
                molette = 0.0f;
                etendueMolette = 2.0f;
                rpnFort = rpnFaible = 127;
                pressionRecue = 0.0f;
                break;
            case 120:
            case 123: toutRelacher(); break;
            default: break;
        }
    }

    /** Molette de hauteur, de -1 a 1. */
    void hauteurMolette (float valeur) noexcept { molette = std::isfinite (valeur) ? std::clamp (valeur, -1.0f, 1.0f) : 0.0f; }

    /** Les Ondes qui partent a la note repartent. Pour une note jouee ailleurs que par ce moteur (Batterie, FX). */
    void relancerOndes() noexcept
    {
        for (int i = 0; i < nombreDOndes; ++i)
            if (cible.ondes[static_cast<size_t> (i)].aLaNote)
            {
                ondes[i].phase = 0.0; // depart « a la note » : l'Onde repart avec la note
                // Hasard et Derive : une nouvelle valeur a chaque note, sinon toutes les notes auraient la meme.
                ++ondes[i].tour;
            }
    }

    /** Un message de Compost, de 0 a 1 (1 au repos). */
    float recu (Message m) const noexcept { return message (m); }
    /** Vrai : le volume recu (CC 7) est laisse a l'appelant, qui l'applique apres ses effets. Faux au depart (Roseau). */
    void laisserLeVolume (bool dehors) noexcept { volumeDehors = dehors; }

    void noteOn (int numero, float velocite) noexcept
    {
        ++compteur;
        if (uneSeuleNote())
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
            // Tout ce qui sonne encore s'eteint (la note d'avant, ou les queues d'un accord d'un autre role).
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
        if (uneSeuleNote())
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
                {
                    avancerControle();
                    avancerGains();
                }
                gauche[n] = droite[n] = 0.0f;
                continue;
            }

            float g[2] {}, d[2] {};
            bool sonne = false;
            for (int o = 0; o < facteur; ++o)
            {
                avancerControle();
                avancerGains();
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
                else if (laisseLeBas (cible.role))
                {
                    // Tout ce qui joue au-dessus de la basse : tout est coupe sous 100 Hz (deux poles), le bas reste a la basse et au kick.
                    milieuBas1 += (milieu - milieuBas1) * partBas;
                    milieu -= milieuBas1;
                    milieuBas2 += (milieu - milieuBas2) * partBas;
                    milieu -= milieuBas2;
                    coteBas1 += (cote - coteBas1) * partBas;
                    cote -= coteBas1;
                    coteBas2 += (cote - coteBas2) * partBas;
                    cote -= coteBas2;
                }
                milieu *= gainEntree;
                cote *= gainEntree * largeur;
                // La tangente borne la somme a 1 ; le niveau est rattrape pour que le bouton ne monte pas le volume.
                const float rattrapage = std::sqrt (niveauParVoix / gainSature) * gainSortie;
                g[o] = tanhRapide ((milieu + cote) * gainSature) * rattrapage;
                d[o] = tanhRapide ((milieu - cote) * gainSature) * rattrapage;
            }
            float sortieG = facteur == 2 ? demiG.traiter (g[0], g[1]) : g[0];
            float sortieD = facteur == 2 ? demiD.traiter (d[0], d[1]) : d[0];
            if (baffleG.actif())
            {
                sortieG = std::clamp (baffleG.traiter (sortieG), -1.0f, 1.0f);
                sortieD = std::clamp (baffleD.traiter (sortieD), -1.0f, 1.0f);
            }
            if (! std::isfinite (sortieG) || ! std::isfinite (sortieD))
            {
                // Ne devrait pas arriver : filet contre une valeur non finie. Tout repart a neuf, valeurs lissees
                // comprises (elles sont reprises d'un coup au prochain `regler`).
                toutCouper();
                lisse = Lisse {};
                aCaler = true;
                gainSature = gainDeSaturation (cible.saturation);
                gainEntree = entreeVisee();
                gainSortie = sortieVisee();
                douceur = douceurVisee();
                largeur = largeurVisee();
                calculer();
                sortieG = sortieD = 0.0f;
            }
            repos = sonne ? 0 : repos + 1;
            if (repos == reposMax)
                viderSortie();
            if (douceur > 0.0f)
            {
                sortieG = arrondir (sortieG, douceur);
                sortieD = arrondir (sortieD, douceur);
            }
            gauche[n] = std::clamp (sortieG, -1.0f, 1.0f);
            droite[n] = std::clamp (sortieD, -1.0f, 1.0f);
        }
    }

    /** Variables d'etat : amortissement pour une resonance de 0 a 1 (de plat, Q 0,7, a tres resonant, Q 20),
        et niveau d'entree qui evite que la resonance fasse exploser le niveau. Publics : l'interface dessine avec. */
    static float amortissementDe (float resonance) noexcept { return 1.414f - 1.364f * resonance; }
    static float entreeDe (float amortissement) noexcept { return std::pow (amortissement / 1.414f, 0.35f); }
    static float retourDe (float resonance) noexcept { return 4.1f * resonance; }

    /** Une periode de l'onde d'une couche, pour le dessin (sans epaisseur, FM a mi-geste). `forme` de 0 a 1. */
    static void dessinerOnde (int moteur, float forme, float* sortie, int points) noexcept
    {
        CoucheCommune c;
        formerCouche (c, moteur, std::isfinite (forme) ? std::clamp (forme, 0.0f, 1.0f) : 0.0f);
        const Banque& tables = banque();
        for (int i = 0; i < points; ++i)
        {
            const double t = static_cast<double> (i) / points;
            float v;
            if (c.famille == Famille::analogique)
            {
                const double t1 = t + 0.5 >= 1.0 ? t - 0.5 : t + 0.5; // la scie part de son passage par zero
                double t2 = t1 + static_cast<double> (c.largeur);
                if (t2 >= 1.0)
                    t2 -= 1.0;
                v = static_cast<float> ((2.0 * t1 - 1.0) - static_cast<double> (c.melange) * (2.0 * t2 - 1.0));
            }
            else if (c.famille == Famille::table)
            {
                const float x = lireOnde (tables.onde (c.table, c.onde, 3), t);
                v = x + (lireOnde (tables.onde (c.table, std::min (c.onde + 1, ondesParTable - 1), 3), t) - x) * c.fondu;
            }
            else
            {
                float mod = static_cast<float> (t) * c.rapportFm;
                mod -= std::floor (mod);
                float p = static_cast<float> (t) + 0.75f * c.indice / 6.2831853f * tables.sinusDe (mod);
                p -= std::floor (p);
                v = niveauFm * tables.sinusDe (p);
            }
            sortie[i] = v;
        }
    }

private:
    /** Les valeurs lissees au pas de controle (8 ms). Les messages de Compost y sont deja meles. */
    struct Lisse
    {
        float forme[2] {}, epaisseur[2] {}, niveau[2] {}, transposition[2] {};
        float log2Coupure[2] { 8.0f, 8.0f }, resonance[2] {}, balayage[2] {}, suivi[2] {};
        float grave = 0.0f, bruit = 0.0f, couleur = 0.5f, accent = 0.0f;
        float energie = 1.0f, souffle = 1.0f, eclat = 0.0f, timbre = 0.0f, epaisseurEnPlus = 0.0f, mouvement = 0.0f;
        float molette = 0.0f, hauteur = 0.0f;
        // Les potards seuls, sans octave ni message : le mouvement reste dans leur course (voir `bouge`).
        float accord[2] {}, fin[2] {}, potEnergie = 1.0f, potSouffle = 1.0f, potEclat = 0.5f, potTimbre = 0.5f;
        float msgEnergie = 1.0f, msgSouffle = 1.0f;
        float dose[nombreDeLiens] {};
    };
    static constexpr int nombreDeLisses = static_cast<int> (sizeof (Lisse) / sizeof (float));
    static_assert (sizeof (Lisse) % sizeof (float) == 0 && alignof (Lisse) == alignof (float), "Lisse ne contient que des float");

    /** Un reglage non fini (un hote ou un etat abime peut en donner) reprend la valeur en cours : rien de non
        fini n'entre dans le moteur. */
    void assainir (Reglages& r) const noexcept
    {
        const auto garder = [] (float& v, float avant) noexcept { if (! std::isfinite (v)) v = avant; };
        const auto couche = [&garder] (ReglagesCouche& c, const ReglagesCouche& avant) noexcept
        {
            garder (c.forme, avant.forme);
            garder (c.epaisseur, avant.epaisseur);
            garder (c.niveau, avant.niveau);
            garder (c.accord, avant.accord);
            garder (c.fin, avant.fin);
        };
        const auto filtre = [&garder] (ReglagesFiltre& f, const ReglagesFiltre& avant) noexcept
        {
            garder (f.coupure, avant.coupure);
            garder (f.resonance, avant.resonance);
            garder (f.balayage, avant.balayage);
            garder (f.suivi, avant.suivi);
        };
        couche (r.a, cible.a);
        couche (r.b, cible.b);
        filtre (r.f1, cible.f1);
        filtre (r.f2, cible.f2);
        garder (r.grave, cible.grave);
        garder (r.bruit, cible.bruit);
        garder (r.bruitCouleur, cible.bruitCouleur);
        garder (r.duree, cible.duree);
        garder (r.saturation, cible.saturation);
        garder (r.baffle, cible.baffle);
        garder (r.niveau, cible.niveau);
        garder (r.glisse, cible.glisse);
        garder (r.accent, cible.accent);
        garder (r.energie, cible.energie);
        garder (r.souffle, cible.souffle);
        garder (r.eclat, cible.eclat);
        garder (r.timbre, cible.timbre);
        garder (r.epaisseur, cible.epaisseur);
        garder (r.mouvement, cible.mouvement);
        garder (r.espace, cible.espace);
        garder (r.hauteur, cible.hauteur);
        for (int i = 0; i < nombreDOndes; ++i)
            garder (r.ondes[static_cast<size_t> (i)].hertz, cible.ondes[static_cast<size_t> (i)].hertz);
        for (int i = 0; i < nombreDeLiens; ++i)
            garder (r.liens[static_cast<size_t> (i)].dose, cible.liens[static_cast<size_t> (i)].dose);
    }

    static bool lienValable (const Lien& l) noexcept
    {
        return l.source > sAucune && l.source < nombreDeSources && l.cible > cAucune && l.cible < nombreDeCibles;
    }

    static constexpr float glisseMin = 0.0005f;  // en dessous, pas de glisse : chaque note repart
    static constexpr int reposMax = 4096;        // echantillons de silence avant l'arret complet
    static constexpr float largeurCotes = 0.7f;  // la largeur d'origine, Espace au milieu
    // Niveau d'entree de la saturation : la somme des voix y entre a 0,5 par voix. De 1 (presque propre) a 32.
    static float gainDeSaturation (float saturation) noexcept
    {
        return niveauParVoix * std::exp2 (5.0f * std::clamp (saturation, 0.0f, 1.0f));
    }

    bool uneSeuleNote() const noexcept { return cible.role == Role::basse || cible.role == Role::melodie || cible.role == Role::contrechant; }
    bool volumeDehors = false;
    float message (Message m) const noexcept { return messages[static_cast<size_t> (m)]; }

    // Energie : le niveau qui entre dans la saturation, de -12 dB a 0. Souffle et CC 7 : le niveau qui en sort.
    // Nappe et Accords entrent 6 dB plus bas, pour que plusieurs notes ensemble restent propres ; l'Arpege 3 dB plus
    // bas, ses notes se recouvrent un peu.
    float entreeVisee() const noexcept
    {
        return (0.25f + 0.75f * std::clamp (cible.energie + mod[cEnergie], 0.0f, 1.0f) * message (Message::energie))
               * (cible.role == Role::nappe || cible.role == Role::accords ? 0.5f : (cible.role == Role::arpege ? 0.7f : 1.0f));
    }
    float sortieVisee() const noexcept
    {
        const float souffle = std::clamp (cible.souffle + mod[cSouffle], 0.0f, 1.0f) * message (Message::souffle);
        const float volume = volumeDehors ? 1.0f : message (Message::volume);
        return souffle * souffle * volume * volume * std::clamp (cible.niveau, 0.0f, 2.0f);
    }
    /** Au-dessus de 0 dB, Niveau peut depasser le maximum : les cretes s'arrondissent au lieu de casser net. De 0 (rien ne
        change, jusqu'a 0 dB) a 1 (l'arrondi commence a -4 dB, des +1 dB environ). */
    float douceurVisee() const noexcept { return std::clamp ((cible.niveau - 1.0f) * 8.0f, 0.0f, 1.0f); }
    static float arrondir (float x, float douceur) noexcept
    {
        const float place = 0.4f * douceur, seuil = 1.0f - place, a = std::abs (x);
        return a <= seuil ? x : std::copysign (seuil + place * std::tanh ((a - seuil) / place), x);
    }
    float largeurVisee() const noexcept { return 2.0f * largeurCotes * std::clamp (cible.espace + mod[cEspace], 0.0f, 1.0f); }

    /** Les cibles des valeurs lissees : les reglages, et ce que les messages de Compost y changent. */
    void viser (Lisse& v) const noexcept
    {
        const ReglagesCouche* couches[2] = { &cible.a, &cible.b };
        const ReglagesFiltre* filtres[2] = { &cible.f1, &cible.f2 };
        for (int i = 0; i < 2; ++i)
        {
            v.forme[i] = couches[i]->forme;
            v.epaisseur[i] = couches[i]->epaisseur;
            v.niveau[i] = couches[i]->niveau;
            v.transposition[i] = 12.0f * static_cast<float> (std::clamp (couches[i]->octave, -2, 2))
                                 + std::clamp (couches[i]->accord, -24.0f, 24.0f) + 0.01f * std::clamp (couches[i]->fin, -100.0f, 100.0f);
            v.log2Coupure[i] = std::log2 (std::clamp (filtres[i]->coupure, 20.0f, 20000.0f));
            v.accord[i] = couches[i]->accord;
            v.fin[i] = couches[i]->fin;
            v.resonance[i] = filtres[i]->resonance;
            v.balayage[i] = filtres[i]->balayage;
            v.suivi[i] = filtres[i]->suivi;
        }
        v.grave = cible.grave;
        v.bruit = cible.bruit;
        v.couleur = cible.bruitCouleur;
        v.accent = cible.accent;
        v.energie = std::clamp (cible.energie * message (Message::energie), 0.0f, 1.0f);
        v.souffle = std::clamp (cible.souffle * message (Message::souffle), 0.0f, 1.0f);
        v.potEnergie = cible.energie;
        v.potSouffle = cible.souffle;
        v.potEclat = cible.eclat;
        v.potTimbre = cible.timbre;
        v.msgEnergie = message (Message::energie);
        v.msgSouffle = message (Message::souffle);
        // Eclat, en octaves : quatre de chaque cote du milieu, et le message de Compost referme jusqu'a cinq.
        v.eclat = (std::clamp (cible.eclat, 0.0f, 1.0f) - 0.5f) * 8.0f - (1.0f - message (Message::eclat)) * 5.0f;
        // Timbre : decalage de la Forme, d'une demi-course de chaque cote, et le message la ramene vers le bas.
        v.timbre = (std::clamp (cible.timbre, 0.0f, 1.0f) - 0.5f) - (1.0f - message (Message::timbre)) * 0.5f;
        v.epaisseurEnPlus = cible.epaisseur;
        v.mouvement = cible.mouvement;
        v.molette = molette * etendueMolette;
        v.hauteur = std::clamp (cible.hauteur, -24.0f, 24.0f);
        for (int i = 0; i < nombreDeLiens; ++i)
        {
            // Un lien retire ou rebranche ailleurs descend d'abord a zero (voir `rebrancher`) : pas de saut.
            const auto& l = cible.liens[static_cast<size_t> (i)];
            const bool enPlace = lienValable (l) && l.source == branches[i].source && l.cible == branches[i].cible;
            v.dose[i] = enPlace ? std::clamp (l.dose, -1.0f, 1.0f) : 0.0f;
        }
    }

    /** Les gains de la sortie, lisses a chaque echantillon (8 ms) : pas d'escalier sur un geste de Compost. */
    void avancerGains() noexcept
    {
        // Chaque gain finit son trajet : a zero il est vraiment a zero (Souffle ou CC 11 tout en bas = silence).
        const auto vers = [this] (float& gain, float visee) noexcept
        {
            gain += (visee - gain) * partGain;
            if (std::abs (visee - gain) < 1.0e-6f)
                gain = visee;
        };
        vers (gainSature, gainDeSaturation (cible.saturation + mod[cSaturation]));
        vers (gainEntree, entreeVisee());
        vers (gainSortie, sortieVisee());
        vers (largeur, largeurVisee());
        vers (douceur, douceurVisee());
    }

    void avancerControle() noexcept
    {
        if (enLecture)
            position += tempo / (60.0 * commun.cadence); // la position de l'hote, suivie a l'echantillon
        if (--avantControle > 0)
            return;
        avantControle = pasDeControle;

        Lisse visee;
        viser (visee);
        // Meme lissage pour toutes les valeurs : la structure n'est faite que de `float`.
        auto* valeur = reinterpret_cast<float*> (&lisse);
        const auto* vers = reinterpret_cast<const float*> (&visee);
        for (int i = 0; i < nombreDeLisses; ++i)
            valeur[i] += (vers[i] - valeur[i]) * partLissage;

        if (const float baffleVise = std::clamp (cible.baffle, 0.0f, 1.0f); std::abs (baffleVise - baffleLisse) > 0.0f)
        {
            if (! baffleG.actif())
            {
                baffleG.vider();
                baffleD.vider();
            }
            baffleLisse += (baffleVise - baffleLisse) * partLissage;
            if (std::abs (baffleVise - baffleLisse) < 1.0e-4f)
                baffleLisse = baffleVise;
            reglerBaffle();
        }

        avancerSources();
        calculer();
        for (auto& v : voix)
            if (! v.estLibre())
                v.controler (commun);
    }

    /** Le mouvement, a chaque pas de controle : les Ondes avancent, puis chaque lien ajoute a sa cible la valeur de
        sa source fois sa dose fois la macro Mouvement, en part de la course du reglage. Les Ondes tournent
        meme sans lien : l'interface les montre. */
    void avancerSources() noexcept
    {
        const bool actifs = rebrancher();
        if (modActif)
        {
            std::fill (std::begin (mod), std::end (mod), 0.0f);
            modActif = false;
        }
        pressionLisse += (pressionRecue - pressionLisse) * partPression;

        for (int i = 0; i < nombreDOndes; ++i)
        {
            const auto& r = cible.ondes[static_cast<size_t> (i)];
            auto& o = ondes[i];
            const double longueur = noiresParTour (r.pas);
            if (r.auTempo && enLecture && ! r.aLaNote)
            {
                // Calee sur le morceau : la phase se lit dans la position de l'hote, un tour commence avec la mesure.
                // Le milliardieme en plus : une position arrondie juste sous le debut d'un tour compte comme lui.
                const double tours = position / longueur + 1.0e-9, entier = std::floor (tours);
                o.phase = tours - entier;
                o.tour = static_cast<std::int64_t> (entier);
            }
            else
            {
                const double parSeconde = r.auTempo ? tempo / (60.0 * longueur)
                                                    : static_cast<double> (std::clamp (r.hertz, 0.01f, 50.0f));
                o.phase += parSeconde * pasDeControle / commun.cadence;
                while (o.phase >= 1.0)
                {
                    o.phase -= 1.0;
                    ++o.tour;
                }
            }
            // Adoucie sur 2 ms : un Carre, un tirage ou un saut de position ne claque pas.
            o.valeur += (formeDOnde (r.forme, o.phase, o.tour, i) - o.valeur) * partSource;
        }

        // Trajet fini : la dose lissee ne tombe jamais tout a fait a zero.
        const float mouvement = cible.mouvement <= 0.0f && lisse.mouvement < 1.0e-5f ? 0.0f : std::clamp (lisse.mouvement, 0.0f, 1.0f);
        if (! actifs || mouvement <= 0.0f)
            return;
        for (int i = 0; i < nombreDeLiens; ++i)
            if (lienValable (branches[i]))
                mod[branches[i].cible] += lisse.dose[i] * valeurSource (branches[i].source) * mouvement;
        modActif = true;
    }

    /** Les liens joues suivent les liens regles. Un lien retire ou rebranche s'eteint d'abord (sa dose lissee descend,
        voir `viser`), puis prend sa nouvelle source et sa nouvelle cible. Rend vrai si un lien au moins joue. */
    bool rebrancher() noexcept
    {
        bool actifs = false;
        for (int i = 0; i < nombreDeLiens; ++i)
        {
            const auto& voulu = cible.liens[static_cast<size_t> (i)];
            auto& joue = branches[i];
            if ((voulu.source != joue.source || voulu.cible != joue.cible)
                && (! lienValable (joue) || std::abs (lisse.dose[i]) < 1.0e-4f))
            {
                joue = voulu;
                lisse.dose[i] = 0.0f;
            }
            actifs = actifs || lienValable (joue);
        }
        return actifs;
    }

    /** Une couche : du moteur et de la Forme vers ce que lisent les voix (sans niveau, ni epaisseur, ni hauteur). */
    static void formerCouche (CoucheCommune& c, int moteur, float forme) noexcept
    {
        moteur = std::clamp (moteur, 0, nombreDeMoteurs - 1);
        c.famille = familleDe (moteur);
        if (c.famille == Famille::analogique)
        {
            c.melange = std::min (1.0f, 2.0f * forme);
            c.largeur = forme <= 0.5f ? 0.5f : 0.5f - (forme - 0.5f) * 0.9f; // jusqu'a 5 % : impulsion fine
        }
        else if (c.famille == Famille::table)
        {
            const float position = forme * static_cast<float> (ondesParTable - 1);
            c.table = moteur - 1;
            c.onde = std::min (ondesParTable - 2, static_cast<int> (position));
            c.fondu = position - static_cast<float> (c.onde);
        }
        else
        {
            c.rapportFm = rapportFmDe (moteur);
            c.indice = indiceFmMax * forme * std::sqrt (forme);
        }
    }

    /** Ce que le mouvement ajoute vraiment a un reglage, dans son unite : le potard deplace reste dans sa course, comme
        l'anneau le montre. Rien a ajouter : exactement zero. */
    float bouge (int numeroDeCible, float potard, float bas, float haut) const noexcept
    {
        const float m = mod[numeroDeCible];
        if (std::abs (m) <= 0.0f)
            return 0.0f;
        return std::clamp (potard + m * (haut - bas), std::min (bas, potard), std::max (haut, potard)) - potard;
    }

    /** Des reglages lisses vers ce que lisent les voix. */
    void calculer() noexcept
    {
        auto& c = commun;
        c.decalage = static_cast<double> (lisse.molette) + static_cast<double> (lisse.hauteur + bouge (cHauteur, lisse.hauteur, -12.0f, 12.0f));
        const float timbre = lisse.timbre + bouge (cTimbre, lisse.potTimbre, 0.0f, 1.0f);
        const float epaisseurEnPlus = lisse.epaisseurEnPlus + bouge (cEpaisseur, lisse.epaisseurEnPlus, 0.0f, 1.0f);

        const ReglagesCouche* reglages[2] = { &cible.a, &cible.b };
        CoucheCommune* couches[2] = { &c.a, &c.b };
        for (int n = 0; n < 2; ++n)
        {
            auto& couche = *couches[n];
            const int m = n * (cFormeB - cFormeA); // les cibles de la couche B suivent celles de la couche A
            const float niveau = std::clamp (lisse.niveau[n] + bouge (cNiveauA + m, lisse.niveau[n], 0.0f, 1.0f), 0.0f, 1.0f);
            couche.active = niveau > 1.0e-4f;
            couche.niveau = niveau * niveau;
            formerCouche (couche, reglages[n]->moteur, std::clamp (lisse.forme[n] + timbre + bouge (cFormeA + m, lisse.forme[n], 0.0f, 1.0f), 0.0f, 1.0f));

            const float decale = bouge (cAccordA + m, lisse.accord[n], -12.0f, 12.0f) + 0.01f * bouge (cFinA + m, lisse.fin[n], -50.0f, 50.0f);
            const double transposition = std::exp2 (static_cast<double> (lisse.transposition[n] + decale) / 12.0);
            const float e = std::clamp (lisse.epaisseur[n] + bouge (cEpaisseurA + m, lisse.epaisseur[n], 0.0f, 1.0f) + epaisseurEnPlus, 0.0f, 1.0f);
            if (e < 1.0e-4f)
            {
                couche.oscillateurs = 1;
                couche.gainCentre = 1.0f;
                couche.gainCote = 0.0f;
                couche.rapport[0] = couche.rapportMax = transposition;
            }
            else
            {
                // Sept oscillateurs. Les cotes arrivent vite (pleins a 25 %), puis c'est le desaccord qui grandit.
                static constexpr double ecart[oscillateursMax] = { 0.0, -1.0, 1.0, -0.62, 0.66, -0.3, 0.34 };
                const float cotes = 0.8f * std::sqrt (std::min (1.0f, 4.0f * e));
                const float norme = 1.0f / std::sqrt (1.0f + 6.0f * cotes * cotes);
                const double cents = 60.0 * std::pow (static_cast<double> (e), 1.5);
                couche.oscillateurs = oscillateursMax;
                couche.gainCentre = norme;
                couche.gainCote = cotes * norme;
                for (int i = 0; i < oscillateursMax; ++i)
                    couche.rapport[i] = transposition * std::exp2 (cents * ecart[i] / 1200.0);
                couche.rapportMax = couche.rapport[2];
            }
        }

        const float grave = std::clamp (lisse.grave + mod[cGrave], 0.0f, 1.0f);
        c.graveCarre = cible.graveCarre;
        c.grave = grave > 1.0e-4f ? grave * grave * (c.graveCarre ? 0.6f : 0.9f) : 0.0f;
        c.rapportGrave = cible.graveOctaves >= 2 ? 0.25 : 0.5;
        const float bruit = std::clamp (lisse.bruit + mod[cBruit], 0.0f, 1.0f);
        c.bruit = bruit > 1.0e-4f ? bruit * bruit : 0.0f;
        const float couleur = std::clamp (lisse.couleur + mod[cCouleur], 0.0f, 1.0f);
        c.bruitSombre = couleur < 0.5f ? 5.0f * (1.0f - 2.0f * couleur) : 0.0f;
        c.bruitBlanc = couleur < 0.5f ? 2.0f * couleur : 2.0f - 2.0f * couleur;
        c.bruitClair = couleur > 0.5f ? 1.4f * (2.0f * couleur - 1.0f) : 0.0f;

        // Le mouvement deplace le potard, puis le message de Compost multiplie : CC 11 a zero reste un silence.
        const float energie = std::clamp (lisse.energie + bouge (cEnergie, lisse.potEnergie, 0.0f, 1.0f) * lisse.msgEnergie, 0.0f, 1.0f);
        const float souffle = std::clamp (lisse.souffle + bouge (cSouffle, lisse.potSouffle, 0.0f, 1.0f) * lisse.msgSouffle, 0.0f, 1.0f);
        // Souffle : un instrument a vent s'eclaircit quand on souffle plus fort. Eclat : huit octaves de course.
        const float octaves = lisse.eclat + 8.0f * bouge (cEclat, lisse.potEclat, 0.0f, 1.0f) - 1.5f * (1.0f - souffle);
        const ReglagesFiltre* types[2] = { &cible.f1, &cible.f2 };
        FiltreCommun* filtres[2] = { &c.f1, &c.f2 };
        for (int n = 0; n < 2; ++n)
        {
            auto& f = *filtres[n];
            const int m = n * (cCoupure2 - cCoupure1);
            const float r = std::clamp (lisse.resonance[n] + mod[cResonance1 + m], 0.0f, 1.0f);
            f.type = types[n]->type;
            f.retour = retourDe (r);
            f.amortissement = amortissementDe (r);
            f.entreeEtat = entreeDe (f.amortissement);
            // Coupure, en octaves : de 20 Hz (2^4,322) a 20 kHz (2^14,288).
            f.log2Coupure = lisse.log2Coupure[n] + bouge (cCoupure1 + m, lisse.log2Coupure[n], 4.3219f, 14.2877f) + octaves;
            f.balayage = 7.0f * std::clamp (lisse.balayage[n] + mod[cBalayage1 + m], 0.0f, 1.0f) * (0.4f + 0.6f * energie);
            f.suivi = std::clamp (lisse.suivi[n] + mod[cSuivi1 + m], 0.0f, 1.0f);
        }
        c.routage = cible.routage;
        c.cotes = (c.a.active && c.a.oscillateurs > 1) || (c.b.active && c.b.oscillateurs > 1) || c.bruit > 0.0f;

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

        const bool glisseToujours = cible.glisse > glisseMin && cible.modeGlisse == ModeGlisse::toujours && derniere >= 0;
        relancerOndes();
        libre->demarrer (numero, velocite, velocite >= seuilAccent, glisseToujours ? derniere : numero, compteur,
                         cible.phaseZero, graine, commun);
        derniere = numero;
        repos = 0;
    }

    /** La voix de la note tenue quand le role ne joue qu'une note. Une voix en relachement n'en est pas une : apres
        un changement de role, les queues de l'accord sonnent encore et ne doivent pas prendre les note off. */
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
        baffleG.vider();
        baffleD.vider();
        coteBas1 = coteBas2 = milieuBas1 = milieuBas2 = 0.0f;
    }

    std::array<Voix, nombreDeVoix> voix;
    Commun commun;
    Reglages cible;
    Lisse lisse;
    DemiBande demiG, demiD;
    Baffle baffleG, baffleD; // a la frequence de l'hote
    float baffleLisse = 0.0f;
    void reglerBaffle() noexcept
    {
        baffleG.regler (commun.cadence / facteur, baffleLisse);
        baffleD.regler (commun.cadence / facteur, baffleLisse);
        baffleG.allumer (cible.baffle > 0.0f);
        baffleD.allumer (cible.baffle > 0.0f);
    }
    std::array<int, 16> pile {}; // notes tenues quand le role ne joue qu'une note, la derniere au bout
    std::array<float, nombreDeMessages> messages { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
    int tenues = 0, derniere = -1;
    int facteur = 2, avantControle = 0, repos = reposMax;
    int rpnFort = 127, rpnFaible = 127;
    float molette = 0.0f, etendueMolette = 2.0f;
    float partLissage = 1.0f, partGain = 1.0f, partCote = 0.0f, partBas = 0.0f;
    float douceur = 0.0f;
    float gainSature = niveauParVoix, gainEntree = 1.0f, gainSortie = 1.0f, largeur = largeurCotes;
    float coteBas1 = 0.0f, coteBas2 = 0.0f, milieuBas1 = 0.0f, milieuBas2 = 0.0f;
    struct EtatOnde
    {
        double phase = 0.0;      // 0..1 dans le tour
        std::int64_t tour = 0;   // numero du tour : la graine du Hasard et de la Derive
        float valeur = 0.0f;     // la sortie, adoucie
    };
    EtatOnde ondes[nombreDOndes];
    float mod[nombreDeCibles] {};
    float pressionRecue = 0.0f, pressionLisse = 0.0f, partSource = 1.0f, partPression = 1.0f;
    double tempo = 120.0, position = 0.0;
    bool enLecture = false, modActif = false;
    Lien branches[nombreDeLiens]; // les liens joues, qui suivent ceux des reglages sans saut
    Geste gesteCalcule = Geste::tenu;
    float dureeCalculee = -1.0f, accentCalcule = -1.0f;
    std::uint32_t graine = 0x2545f491u;
    std::uint64_t compteur = 0;
    bool aCaler = true;
};
} // namespace humus
