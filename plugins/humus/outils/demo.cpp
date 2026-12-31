// Outil de demonstration de Humus : joue des phrases dans le moteur, sans DAW ni JUCE.
//   Humus_demo rendus <dossier>   ecrit basse-psy.wav, basse-psy-kick.wav, acid.wav, melodie.wav, nappe.wav,
//                                 ensemble.wav et les phrases en .mid
//   Humus_demo charge             mesure le temps de calcul des cas les plus lourds
//   Humus_demo sons               liste les sons d'usine
//   Humus_demo son <id> <fichier.mid> <piste> <sortie.wav> [facteur] [effets]
//                                 joue une piste d'un fichier MIDI (ceux de Compost : plugins/compost/recettes/banque/mid)
//                                 avec un son d'usine ; `facteur` multiplie ses niveaux, pour trouver son calibrage ;
//                                 `effets` ajoute ceux du preset (le calibrage se mesure sans)
#include "Effets.h"
#include "Sons.h"
#include "frappes/Batterie.h"
#include "frappes/Fx.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr double fe = 48000.0;

struct Note
{
    double debut, duree; // en doubles croches
    int numero, velocite;
};

struct Evenement
{
    double instant; // en doubles croches
    int numero, velocite; // velocite 0 = note off
};

/** Notes -> evenements tries. A instant egal, le note off passe apres le note on : deux notes qui se touchent
    restent liees (c'est ce qui fait glisser). */
std::vector<Evenement> evenements (const std::vector<Note>& notes)
{
    std::vector<Evenement> e;
    for (const auto& n : notes)
    {
        e.push_back ({ n.debut, n.numero, n.velocite });
        e.push_back ({ n.debut + n.duree, n.numero, 0 });
    }
    std::stable_sort (e.begin(), e.end(), [] (const Evenement& a, const Evenement& b) {
        return a.instant < b.instant || (a.instant == b.instant && a.velocite > b.velocite);
    });
    return e;
}

struct Son
{
    std::vector<float> g, d;
};

/** Joue les notes. `automation (temps en doubles croches, reglages)` peut bouger les reglages en route.
    `messages (temps en doubles croches, moteur)` envoie des controleurs, comme le ferait Compost. */
Son jouer (const std::vector<Note>& notes, double bpm, double doublesCroches, humus::Reglages reglages,
           const std::function<void (double, humus::Reglages&)>& automation = {},
           const std::function<void (double, humus::Moteur&)>& messages = {})
{
    const double parDouble = fe * 60.0 / bpm / 4.0;
    const int total = static_cast<int> (doublesCroches * parDouble);
    const auto e = evenements (notes);
    Son son { std::vector<float> (static_cast<size_t> (total)), std::vector<float> (static_cast<size_t> (total)) };

    humus::Moteur moteur;
    moteur.preparer (fe);
    if (automation)
        automation (0.0, reglages);
    moteur.regler (reglages);

    size_t prochain = 0;
    constexpr int bloc = 64;
    for (int position = 0; position < total;)
    {
        if (automation)
        {
            automation (position / parDouble, reglages);
            moteur.regler (reglages);
        }
        if (messages)
            messages (position / parDouble, moteur);
        moteur.transport (bpm, position / parDouble / 4.0, true);
        const int fin = std::min (total, position + bloc);
        while (position < fin)
        {
            int jusque = fin;
            while (prochain < e.size() && static_cast<int> (e[prochain].instant * parDouble) <= position)
            {
                if (e[prochain].velocite > 0)
                    moteur.noteOn (e[prochain].numero, static_cast<float> (e[prochain].velocite) / 127.0f);
                else
                    moteur.noteOff (e[prochain].numero);
                ++prochain;
            }
            if (prochain < e.size())
                jusque = std::min (jusque, std::max (position + 1, static_cast<int> (e[prochain].instant * parDouble)));
            moteur.rendre (son.g.data() + position, son.d.data() + position, jusque - position);
            position = jusque;
        }
    }
    return son;
}

void octets (std::ofstream& f, std::uint32_t valeur, int nombre)
{
    for (int i = 0; i < nombre; ++i)
        f.put (static_cast<char> ((valeur >> (8 * i)) & 0xff));
}

/** WAV stereo 24 bits. `gain` : le volume du plugin (-6 dB par defaut). */
bool ecrireWav (const std::string& chemin, const Son& son, float gain = 0.5f)
{
    std::ofstream f (chemin, std::ios::binary);
    if (! f)
        return false;
    const auto n = static_cast<std::uint32_t> (son.g.size());
    f.write ("RIFF", 4);
    octets (f, 36 + n * 6, 4);
    f.write ("WAVEfmt ", 8);
    octets (f, 16, 4);
    octets (f, 1, 2);
    octets (f, 2, 2);
    octets (f, static_cast<std::uint32_t> (fe), 4);
    octets (f, static_cast<std::uint32_t> (fe) * 6, 4);
    octets (f, 6, 2);
    octets (f, 24, 2);
    f.write ("data", 4);
    octets (f, n * 6, 4);
    float crete = 0.0f;
    for (std::uint32_t i = 0; i < n; ++i)
        for (const float v : { son.g[i] * gain, son.d[i] * gain })
        {
            crete = std::max (crete, std::abs (v));
            octets (f, static_cast<std::uint32_t> (static_cast<std::int32_t> (std::clamp (v, -1.0f, 1.0f) * 8388607.0f)), 3);
        }
    std::printf ("%s : %.1f s, crete %.1f dBFS\n", chemin.c_str(), n / fe, 20.0 * std::log10 (std::max (crete, 1.0e-9f)));
    return true;
}

/** Fichier MIDI format 0, 480 pas par noire, un octet de statut a chaque evenement (docs/PIEGES.md). */
bool ecrireMidi (const std::string& chemin, const std::vector<Note>& notes, double bpm)
{
    std::vector<unsigned char> piste;
    const auto longueurVariable = [&piste] (std::uint32_t v) {
        unsigned char tampon[4];
        int n = 0;
        do
        {
            tampon[n++] = static_cast<unsigned char> (v & 0x7f);
            v >>= 7;
        } while (v > 0);
        while (n > 0)
        {
            --n;
            piste.push_back (static_cast<unsigned char> (tampon[n] | (n > 0 ? 0x80 : 0)));
        }
    };
    const auto microsecondes = static_cast<std::uint32_t> (60000000.0 / bpm);
    piste.insert (piste.end(), { 0x00, 0xff, 0x51, 0x03, static_cast<unsigned char> (microsecondes >> 16),
                                 static_cast<unsigned char> (microsecondes >> 8), static_cast<unsigned char> (microsecondes) });
    std::uint32_t dernier = 0;
    for (const auto& e : evenements (notes))
    {
        const auto tic = static_cast<std::uint32_t> (e.instant * 120.0 + 0.5);
        longueurVariable (tic - dernier);
        dernier = tic;
        piste.insert (piste.end(), { static_cast<unsigned char> (e.velocite > 0 ? 0x90 : 0x80),
                                     static_cast<unsigned char> (e.numero), static_cast<unsigned char> (e.velocite > 0 ? e.velocite : 64) });
    }
    piste.insert (piste.end(), { 0x00, 0xff, 0x2f, 0x00 });

    std::ofstream f (chemin, std::ios::binary);
    if (! f)
        return false;
    const auto grosBout = [&f] (std::uint32_t v, int nombre) {
        for (int i = nombre - 1; i >= 0; --i)
            f.put (static_cast<char> ((v >> (8 * i)) & 0xff));
    };
    f.write ("MThd", 4);
    grosBout (6, 4);
    grosBout (0, 2);
    grosBout (1, 2);
    grosBout (480, 2);
    f.write ("MTrk", 4);
    grosBout (static_cast<std::uint32_t> (piste.size()), 4);
    f.write (reinterpret_cast<const char*> (piste.data()), static_cast<std::streamsize> (piste.size()));
    std::printf ("%s : %d notes\n", chemin.c_str(), static_cast<int> (notes.size()));
    return true;
}

//==============================================================================
// Basse psytrance, 145 BPM, fa dièse : rien sur le temps (la place du kick), trois doubles croches derriere.
constexpr double bpmPsy = 145.0;
constexpr int mesuresPsy = 8;

std::vector<Note> phrasePsy()
{
    std::vector<Note> notes;
    for (int mesure = 0; mesure < mesuresPsy; ++mesure)
        for (int temps = 0; temps < 4; ++temps)
            for (int pas = 1; pas < 4; ++pas)
            {
                int numero = 30; // fa diese 1
                // Seconde moitie : la ligne bouge un peu (octave, tierce mineure, septieme) pour entendre le suivi.
                if (mesure >= 4 && pas == 3 && (temps == 1 || temps == 3))
                    numero = temps == 1 ? 42 : (mesure % 2 == 0 ? 33 : 40);
                notes.push_back ({ mesure * 16.0 + temps * 4.0 + pas, 0.62, numero, 92 });
            }
    return notes;
}

humus::Reglages sonPsy()
{
    humus::Reglages r; // le depart du role Basse, a peine retouche
    r.saturation = 0.3f; // tout le reste est le reglage par defaut : scie, echelle, 300 Hz, Frappe
    return r;
}

/** Kick de synthese (sinus qui descend), pour entendre la basse a sa place. Fait ici, sans droits. */
void ajouterKick (Son& son, double bpm, int mesures)
{
    const double parNoire = fe * 60.0 / bpm;
    for (int temps = 0; temps < mesures * 4; ++temps)
    {
        const auto debut = static_cast<size_t> (temps * parNoire);
        double phase = 0.0;
        for (size_t i = 0; i < static_cast<size_t> (0.22 * fe) && debut + i < son.g.size(); ++i)
        {
            const double t = i / fe;
            const double frequence = 48.0 + 190.0 * std::exp (-t / 0.022);
            phase += frequence / fe;
            const double niveau = std::exp (-t / 0.085) * std::min (1.0, (0.22 - t) / 0.01);
            const auto v = static_cast<float> (0.9 * niveau * std::sin (2.0 * humus::pi * phase));
            son.g[debut + i] += v;
            son.d[debut + i] += v;
        }
    }
}

//==============================================================================
// Ligne acid, 138 BPM, la mineur : 16 pas avec slides (S) et accents (A), jouee 16 mesures.
constexpr double bpmAcid = 138.0;
constexpr int mesuresAcid = 16;

std::vector<Note> phraseAcid()
{
    struct Pas { int numero; bool accent, slide; };
    static const Pas motif[16] = {
        { 33, true, false }, { 33, false, false }, { 45, false, true }, { 48, false, false },
        { 33, false, false }, { -1, false, false }, { 36, true, true }, { 43, false, false },
        { 33, false, false }, { 33, true, false }, { 45, false, false }, { -1, false, false },
        { 40, false, true }, { 43, true, false }, { 31, false, false }, { 45, true, true },
    };
    std::vector<Note> notes;
    for (int mesure = 0; mesure < mesuresAcid; ++mesure)
        for (int pas = 0; pas < 16; ++pas)
            if (motif[pas].numero >= 0)
                notes.push_back ({ mesure * 16.0 + pas, motif[pas].slide ? 1.15 : 0.5, motif[pas].numero,
                                   motif[pas].accent ? 120 : 84 });
    return notes;
}

humus::Reglages sonAcid()
{
    humus::Reglages r;
    r.geste = humus::Geste::tenu;
    r.duree = 0.45f;
    r.f1.resonance = 0.8f;
    r.f1.balayage = 0.5f;
    r.accent = 0.8f;
    r.glisse = 0.06f;
    r.f1.suivi = 0.2f;
    r.saturation = 0.35f;
    return r;
}

/** Mesures 1 a 8 en dent de scie, la coupure s'ouvre puis se referme. Mesures 9 a 16 en carre, plus sature. */
void automationAcid (double doubleCroche, humus::Reglages& r)
{
    const double mesure = doubleCroche / 16.0;
    const double dansLaMoitie = std::fmod (mesure, 8.0) / 8.0;          // 0..1 sur 8 mesures
    const double ouverture = std::sin (humus::pi * dansLaMoitie);       // 0 -> 1 -> 0
    r.f1.coupure = static_cast<float> (160.0 * std::exp2 (3.4 * ouverture)); // 160 Hz -> 1,7 kHz
    r.a.forme = mesure < 8.0 ? 0.0f : 0.5f;
    r.saturation = mesure < 8.0 ? 0.35f : 0.55f;
}

//==============================================================================
// Melodie et nappe, 138 BPM, la mineur, sur la grille la mineur, fa, do, sol (deux mesures par accord).
constexpr double bpmTrance = 138.0;
constexpr int mesuresTrance = 8;

/** La nappe : quatre notes par accord, tenues deux mesures, les voix bougent le moins possible. */
std::vector<Note> phraseNappe()
{
    static const int accords[4][4] = { { 57, 60, 64, 69 }, { 57, 60, 65, 69 }, { 55, 60, 64, 67 }, { 55, 59, 62, 67 } };
    std::vector<Note> notes;
    for (int accord = 0; accord < 4; ++accord)
        for (const int numero : accords[accord])
            notes.push_back ({ accord * 32.0, 31.0, numero, 80 });
    return notes;
}

/** La melodie : une phrase de deux mesures par accord. Quelques notes liees (elles glissent), accent sur les appuis. */
std::vector<Note> phraseMelodie()
{
    struct Pas { double debut, duree; int numero; bool accent, liee; };
    static const Pas phrase[] = {
        { 0, 3, 76, true, false },   { 3, 3, 74, false, false },  { 6, 2, 72, false, false },  { 8, 3, 76, false, false },
        { 11, 3, 81, true, true },   { 14, 2, 79, false, false }, { 16, 6, 76, true, false },  { 22, 2, 74, false, false },
        { 24, 4, 72, false, true },  { 28, 2, 71, false, false }, { 30, 2, 72, false, false },
        { 32, 3, 69, true, false },  { 35, 3, 72, false, false }, { 38, 2, 77, false, false }, { 40, 3, 76, false, false },
        { 43, 3, 72, true, true },   { 46, 2, 69, false, false }, { 48, 6, 77, true, false },  { 54, 2, 76, false, false },
        { 56, 4, 72, false, true },  { 60, 2, 74, false, false }, { 62, 2, 76, false, false },
        { 64, 3, 79, true, false },  { 67, 3, 76, false, false }, { 70, 2, 72, false, false }, { 72, 3, 79, false, false },
        { 75, 3, 84, true, true },   { 78, 2, 83, false, false }, { 80, 6, 79, true, false },  { 86, 2, 76, false, false },
        { 88, 4, 74, false, true },  { 92, 2, 76, false, false }, { 94, 2, 79, false, false },
        { 96, 3, 74, true, false },  { 99, 3, 79, false, false }, { 102, 2, 83, false, false }, { 104, 3, 81, false, false },
        { 107, 3, 79, true, true },  { 110, 2, 74, false, false }, { 112, 6, 71, true, false }, { 118, 2, 74, false, false },
        { 120, 4, 79, false, true }, { 124, 2, 81, false, false }, { 126, 2, 83, false, false } };
    std::vector<Note> notes;
    for (const auto& pas : phrase)
        notes.push_back ({ pas.debut, pas.liee ? pas.duree + 0.25 : pas.duree * 0.8, pas.numero, pas.accent ? 112 : 86 });
    return notes;
}

/** Nappe « voyelles » : table Voyelles epaisse, une dent de scie un peu fausse une octave dessous, un souffle,
    geste Frotte. */
humus::Reglages sonNappeVoyelles()
{
    humus::Reglages r;
    r.role = humus::Role::nappe;
    r.geste = humus::Geste::frotte;
    r.duree = 0.5f;
    r.phaseZero = false;
    r.a = { 2, 0.3f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { 0, 0.0f, 0.5f, 0.8f, -1, 0.0f, 8.0f };
    r.bruit = 0.12f;
    r.bruitCouleur = 0.8f;
    r.f1 = { humus::TypeFiltre::passeBas, 900.0f, 0.15f, 0.3f, 0.5f };
    r.saturation = 0.1f;
    r.mouvement = 0.7f;
    r.espace = 0.75f;
    return r;
}

/** Nappe « verre » : une FM creuse et une table Harmoniques une octave dessous, chacune dans son filtre. */
humus::Reglages sonNappeVerre()
{
    humus::Reglages r;
    r.role = humus::Role::nappe;
    r.geste = humus::Geste::souffle;
    r.duree = 0.75f;
    r.phaseZero = false;
    r.a = { 6, 0.45f, 0.3f, 0.9f, 0, 0.0f, 0.0f };
    r.b = { 1, 0.45f, 0.5f, 0.8f, -1, 0.0f, -6.0f };
    r.routage = humus::Routage::separes;
    r.f1 = { humus::TypeFiltre::passeBas, 4000.0f, 0.1f, 0.35f, 0.6f };
    r.f2 = { humus::TypeFiltre::echelle, 500.0f, 0.2f, 0.4f, 0.5f };
    r.saturation = 0.1f;
    r.mouvement = 0.5f;
    r.espace = 0.7f;
    return r;
}

/** Melodie « pincee » : table Resonance, un carre une octave dessous, filtre en echelle qui s'ouvre a chaque note. */
humus::Reglages sonMelodiePincee()
{
    humus::Reglages r;
    r.role = humus::Role::melodie;
    r.geste = humus::Geste::pince;
    r.duree = 0.35f;
    r.a = { 3, 0.35f, 0.25f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { 0, 0.5f, 0.0f, 0.5f, -1, 0.0f, 0.0f };
    r.f1 = { humus::TypeFiltre::echelle, 600.0f, 0.3f, 0.5f, 0.6f };
    r.glisse = 0.05f;
    r.accent = 0.6f;
    r.saturation = 0.25f;
    r.espace = 0.6f;
    return r;
}

/** Melodie « soufflee » : deux FM a l'octave, geste Souffle, un peu de vibrato par le Mouvement. */
humus::Reglages sonMelodieSoufflee()
{
    humus::Reglages r;
    r.role = humus::Role::melodie;
    r.geste = humus::Geste::souffle;
    r.duree = 0.35f;
    r.a = { 5, 0.5f, 0.2f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { 6, 0.3f, 0.0f, 0.35f, 1, 0.0f, 4.0f };
    r.f1 = { humus::TypeFiltre::passeBas, 2500.0f, 0.1f, 0.4f, 0.5f };
    r.glisse = 0.07f;
    r.saturation = 0.15f;
    r.mouvement = 0.35f;
    r.espace = 0.6f;
    return r;
}

/** Palier 3, le mouvement. Un son sans lien, Mouvement a fond : chaque son ci-dessous ajoute les siens. */
humus::Reglages enMouvement (humus::Reglages r)
{
    r.mouvement = 1.0f;
    r.liens = {};
    return r;
}

/** Basse : la Coupure ondule a la croche pointee. */
humus::Reglages sonBasseQuiOndule()
{
    auto r = enMouvement (sonPsy());
    r.geste = humus::Geste::tenu;
    r.f1.coupure = 260.0f;
    r.f1.balayage = 0.25f;
    r.ondes[0] = { humus::FormeOnde::sinus, true, 7, 1.0f, false };
    r.liens[0] = { humus::sOnde1, humus::cCoupure1, 0.17f };
    return r;
}

/** Acid : la Resonance et la Forme changent a chaque double croche, au hasard (seme). */
humus::Reglages sonAcidAuHasard()
{
    auto r = enMouvement (sonAcid());
    r.f1.coupure = 420.0f;
    r.f1.resonance = 0.68f;
    r.a.forme = 0.25f;
    r.ondes[0] = { humus::FormeOnde::hasard, true, 12, 1.0f, false };
    r.ondes[1] = { humus::FormeOnde::sinus, true, 1, 1.0f, false };
    r.liens[0] = { humus::sOnde1, humus::cResonance1, 0.2f };
    r.liens[1] = { humus::sOnde1, humus::cFormeA, 0.2f };
    r.liens[2] = { humus::sOnde2, humus::cCoupure1, 0.12f };
    return r;
}

/** Nappe : le filtre s'ouvre et se referme sur deux mesures, le timbre derive a la blanche. */
humus::Reglages sonNappeQuiRespire()
{
    auto r = enMouvement (sonNappeVoyelles());
    r.ondes[0] = { humus::FormeOnde::sinus, true, 2, 1.0f, false };
    r.ondes[1] = { humus::FormeOnde::derive, true, 4, 1.0f, false };
    r.liens[0] = { humus::sOnde1, humus::cCoupure1, 0.12f };
    r.liens[1] = { humus::sOnde2, humus::cTimbre, 0.25f };
    return r;
}

/** Melodie soufflee : un vibrato, une Onde libre a 5,5 Hz sur la Hauteur. */
humus::Reglages sonMelodieQuiVibre()
{
    auto r = enMouvement (sonMelodieSoufflee());
    r.ondes[2] = { humus::FormeOnde::sinus, false, 3, 5.5f, false };
    r.liens[0] = { humus::sOnde3, humus::cHauteur, 0.008f };
    return r;
}

/** Ce que Compost envoie avec la courbe « Montee » sur CC 74 : l'Eclat monte sur huit mesures. */
void monteeEclat (double doubleCroche, humus::Moteur& moteur)
{
    const double avance = std::clamp (doubleCroche / (mesuresTrance * 16.0), 0.0, 1.0);
    moteur.controleur (74, static_cast<int> (50.0 + 77.0 * avance));
}

/** Ce que Compost envoie avec le ducking a 60 % sur CC 11 : a chaque kick le Souffle tombe, puis remonte en une croche. */
void ducking (double doubleCroche, humus::Moteur& moteur)
{
    const double depuis = std::fmod (doubleCroche, 4.0) / 2.0; // 0 au kick, 1 une croche apres
    const double retour = depuis >= 1.0 ? 0.0 : (1.0 - depuis) * (1.0 - depuis);
    moteur.controleur (11, static_cast<int> (127.0 * (1.0 - 0.6 * retour)));
}

/** Deux sons l'un apres l'autre, sur la meme phrase. */
Son enchainer (const Son& premier, const Son& second)
{
    Son tout = premier;
    tout.g.insert (tout.g.end(), second.g.begin(), second.g.end());
    tout.d.insert (tout.d.end(), second.d.begin(), second.d.end());
    return tout;
}

void melanger (Son& dans, const Son& son, float gain)
{
    for (size_t i = 0; i < dans.g.size() && i < son.g.size(); ++i)
    {
        dans.g[i] += son.g[i] * gain;
        dans.d[i] += son.d[i] * gain;
    }
}

int rendus (const std::string& dossier)
{
    const auto psy = phrasePsy();
    auto basse = jouer (psy, bpmPsy, mesuresPsy * 16.0, sonPsy());
    bool ok = ecrireWav (dossier + "/basse-psy.wav", basse);
    ajouterKick (basse, bpmPsy, mesuresPsy);
    ok = ecrireWav (dossier + "/basse-psy-kick.wav", basse) && ok;
    ok = ecrireMidi (dossier + "/basse-psy.mid", psy, bpmPsy) && ok;

    const auto acid = phraseAcid();
    ok = ecrireWav (dossier + "/acid.wav", jouer (acid, bpmAcid, mesuresAcid * 16.0, sonAcid(), automationAcid)) && ok;
    ok = ecrireMidi (dossier + "/acid.mid", acid, bpmAcid) && ok;

    // Palier 2. Melodie : huit mesures pincees (table), puis les memes soufflees (FM).
    const double longueur = mesuresTrance * 16.0;
    const auto melodie = phraseMelodie(), nappe = phraseNappe();
    const auto pincee = jouer (melodie, bpmTrance, longueur, sonMelodiePincee());
    ok = ecrireWav (dossier + "/melodie.wav", enchainer (pincee, jouer (melodie, bpmTrance, longueur, sonMelodieSoufflee()))) && ok;
    ok = ecrireMidi (dossier + "/melodie.mid", melodie, bpmTrance) && ok;
    // Nappe : huit mesures « voyelles » dont l'Eclat monte (CC 74, comme la courbe Montee de Compost), puis « verre ».
    ok = ecrireWav (dossier + "/nappe.wav", enchainer (jouer (nappe, bpmTrance, longueur, sonNappeVoyelles(), {}, monteeEclat),
                                                        jouer (nappe, bpmTrance, longueur, sonNappeVerre()))) && ok;
    ok = ecrireMidi (dossier + "/nappe.mid", nappe, bpmTrance) && ok;

    // Ensemble : kick, basse (palier 1) sur les fondamentales, nappe qui pompe sous le kick (CC 11), melodie pincee.
    {
        static const int fondamentales[4] = { 33, 29, 36, 31 };
        std::vector<Note> ligne;
        for (int mesure = 0; mesure < mesuresTrance; ++mesure)
            for (int temps = 0; temps < 4; ++temps)
                for (int pas = 1; pas < 4; ++pas)
                    ligne.push_back ({ mesure * 16.0 + temps * 4.0 + pas, 0.62, fondamentales[mesure / 2], 92 });
        Son ensemble = jouer (ligne, bpmTrance, longueur, sonPsy());
        for (auto* canal : { &ensemble.g, &ensemble.d })
            for (auto& v : *canal)
                v *= 0.8f;
        ajouterKick (ensemble, bpmTrance, mesuresTrance);
        melanger (ensemble, jouer (nappe, bpmTrance, longueur, sonNappeVoyelles(), {}, ducking), 0.7f);
        melanger (ensemble, pincee, 0.55f);
        float crete = 0.0f;
        for (size_t i = 0; i < ensemble.g.size(); ++i)
            crete = std::max ({ crete, std::abs (ensemble.g[i]), std::abs (ensemble.d[i]) });
        ok = ecrireWav (dossier + "/ensemble.wav", ensemble, std::min (0.5f, 0.89f / std::max (crete, 1.0e-6f))) && ok;
    }

    // Palier 3, le mouvement : quatre mesures de basse, quatre d'acid, huit de nappe et de melodie.
    {
        std::vector<Note> tenues, ligne;
        static const int racines[4] = { 33, 33, 36, 31 };
        for (int mesure = 0; mesure < 4; ++mesure)
        {
            tenues.push_back ({ mesure * 16.0, 15.5, racines[mesure], 96 });
            static const int pas[16] = { 0, 0, 12, 0, 3, 0, 0, 12, 0, 7, 0, 0, 10, 0, 12, 3 };
            for (int i = 0; i < 16; ++i)
                ligne.push_back ({ mesure * 16.0 + i, i % 5 == 3 ? 1.2 : 0.6, 33 + pas[i], i % 4 == 2 ? 115 : 88 });
        }
        Son debut = jouer (tenues, bpmTrance, 64.0, sonBasseQuiOndule());
        ajouterKick (debut, bpmTrance, 4);
        Son acide = jouer (ligne, bpmTrance, 64.0, sonAcidAuHasard());
        ajouterKick (acide, bpmTrance, 4);
        Son fin = jouer (nappe, bpmTrance, longueur, sonNappeQuiRespire());
        melanger (fin, jouer (melodie, bpmTrance, longueur, sonMelodieQuiVibre()), 0.6f);
        const Son tout = enchainer (enchainer (debut, acide), fin);
        float crete = 0.0f;
        for (size_t i = 0; i < tout.g.size(); ++i)
            crete = std::max ({ crete, std::abs (tout.g[i]), std::abs (tout.d[i]) });
        ok = ecrireWav (dossier + "/mouvement.wav", tout, std::min (0.5f, 0.89f / std::max (crete, 1.0e-6f))) && ok;
    }
    if (! ok)
        std::printf ("ecriture impossible dans %s\n", dossier.c_str());
    return ok ? 0 : 1;
}

/** Les cas les plus lourds : huit notes tenues, sept oscillateurs par couche, 10 secondes. */
int charge()
{
    const auto mesurer = [] (const char* nom, const humus::Reglages& r) {
        std::vector<Note> notes;
        for (int i = 0; i < 8; ++i)
            notes.push_back ({ 0.0, 1000.0, 36 + 5 * i, 90 });
        const double secondes = 10.0;
        const auto debut = std::chrono::steady_clock::now();
        const auto son = jouer (notes, 120.0, secondes * 8.0, r);
        const double temps = std::chrono::duration<double> (std::chrono::steady_clock::now() - debut).count();
        std::printf ("%s, 8 notes tenues, %.0f s de son a 48 kHz : %.1f %% d'un coeur\n", nom, secondes, 100.0 * temps / secondes);
        return ! son.g.empty();
    };
    humus::Reglages r;
    r.role = humus::Role::libre;
    r.geste = humus::Geste::frotte;
    r.a.epaisseur = 0.6f;
    r.a.forme = 0.5f;
    r.f1.coupure = 2000.0f;
    bool ok = mesurer ("une couche analogique epaisse (le pire cas de la 0.2.0)", r);
    r.a.moteur = 2;
    ok = mesurer ("une couche table epaisse", r) && ok;
    r.a.moteur = 6;
    ok = mesurer ("une couche FM epaisse", r) && ok;
    r.b = r.a;
    r.b.moteur = 2;
    r.grave = r.bruit = 0.5f;
    r.routage = humus::Routage::serie;
    ok = mesurer ("tout allume : deux couches epaisses, grave, bruit, deux filtres en echelle", [&r] { r.f2.type = humus::TypeFiltre::echelle; return r; }()) && ok;
    ok = mesurer ("nappe voyelles (rendu de demonstration)", sonNappeVoyelles()) && ok;

    const auto basse = std::chrono::steady_clock::now();
    jouer (phrasePsy(), bpmPsy, mesuresPsy * 16.0, sonPsy());
    const double tempsBasse = std::chrono::duration<double> (std::chrono::steady_clock::now() - basse).count();
    std::printf ("basse psy (une voix) : %.1f %% d'un coeur\n", 100.0 * tempsBasse / (mesuresPsy * 4.0 * 60.0 / bpmPsy));
    return ok ? 0 : 1;
}
/** Les notes d'une piste (par son nom) d'un fichier MIDI, format 0 ou 1. Rend le tempo dans `bpm`. */
std::vector<Note> lireMidi (const std::string& chemin, const std::string& piste, double& bpm)
{
    std::ifstream f (chemin, std::ios::binary);
    const std::vector<unsigned char> o ((std::istreambuf_iterator<char> (f)), {});
    const auto lire = [&o] (size_t ou, int n) {
        std::uint32_t v = 0;
        for (int i = 0; i < n; ++i)
            v = (v << 8) | (ou + (size_t) i < o.size() ? o[ou + (size_t) i] : 0u);
        return v;
    };
    std::vector<Note> notes;
    if (o.size() < 14)
        return notes;
    const double parDouble = lire (12, 2) / 4.0;
    for (size_t debut = 14; debut + 8 <= o.size();)
    {
        const size_t fin = std::min (o.size(), debut + 8 + lire (debut + 4, 4));
        size_t p = debut + 8;
        debut = fin;
        const auto variable = [&] {
            std::uint32_t v = 0;
            while (p < fin)
            {
                const auto x = o[p++];
                v = (v << 7) | (x & 0x7fu);
                if ((x & 0x80) == 0)
                    break;
            }
            return v;
        };
        std::string nom;
        std::vector<Note> ici;
        double tic = 0.0;
        unsigned char statut = 0;
        while (p < fin)
        {
            tic += variable();
            if (p < fin && (o[p] & 0x80) != 0)
                statut = o[p++];
            if (statut == 0xff)
            {
                const auto type = lire (p++, 1);
                const auto taille = variable();
                if (type == 0x03)
                    nom.assign (o.begin() + (long) p, o.begin() + (long) std::min (fin, p + (size_t) taille));
                if (type == 0x51)
                    bpm = 60000000.0 / std::max (1u, lire (p, 3));
                p += taille;
            }
            else if (statut == 0xf0 || statut == 0xf7)
                p += variable();
            else
            {
                const int genre = statut & 0xf0, numero = (int) lire (p, 1), force = (int) lire (p + 1, 1);
                p += genre == 0xc0 || genre == 0xd0 ? 1 : 2;
                if (genre == 0x90 && force > 0)
                    ici.push_back ({ tic / parDouble, -1.0, numero, force });
                else if (genre == 0x80 || genre == 0x90)
                    for (auto& n : ici)
                        if (n.numero == numero && n.duree < 0.0)
                        {
                            n.duree = tic / parDouble - n.debut;
                            break;
                        }
            }
        }
        // Une note rejouee juste apres elle-meme : la premiere s'arrete un rien plus tot, sinon son note off, joue apres
        // le note on (voir `evenements`), couperait la seconde.
        for (auto& n : ici)
            for (const auto& suivante : ici)
                if (suivante.numero == n.numero && std::abs (suivante.debut - (n.debut + n.duree)) < 0.01)
                    n.duree -= 0.03;
        if (nom == piste)
            notes = ici;
    }
    return notes;
}

int listerSons()
{
    for (const auto& s : humus::sonsDUsine())
        std::printf ("%s|%d|%s|%s\n", s.id.c_str(), s.preset, humus::preset (s.preset).nom, s.nom);
    return 0;
}

/** Les transitions d'une fin de partie, comme Compost les ecrit : il n'y en a pas dans ses motifs d'exemple. */
std::vector<Note> phraseFx()
{
    return { { 0, 8, 36, 110 },   { 16, 16, 45, 90 }, { 48, 16, 41, 90 },  { 64, 60, 39, 100 }, { 96, 32, 40, 90 }, { 112, 16, 38, 100 },
             { 120, 8, 37, 100 }, { 128, 8, 36, 120 }, { 128, 16, 44, 110 }, { 160, 4, 42, 100 }, { 176, 16, 37, 100 }, { 192, 8, 36, 110 } };
}

/** Les roles Batterie et FX : memes reglages que le plugin, sans mouvement ni message. */
Son jouerFrappes (const std::vector<Note>& notes, double bpm, double doubles, const humus::SonUsine& son)
{
    const auto& r = son.reglages;
    humus::ReglagesFrappes f;
    for (size_t i = 0; i < f.pieces.size(); ++i)
        f.pieces[i] = son.pieces[i];
    f.energie = r.energie;
    f.souffle = r.souffle;
    f.eclat = r.eclat;
    f.timbre = r.timbre;
    f.epaisseur = r.epaisseur;
    f.espace = r.espace;
    f.saturation = r.saturation;
    f.hauteur = r.hauteur;
    f.duree = r.duree;
    f.accent = r.accent;
    const auto batterie = std::make_unique<humus::Batterie>();
    const auto fx = std::make_unique<humus::Fx>();
    const bool kit = son.role == humus::Role::batterie;
    batterie->preparer (fe);
    fx->preparer (fe);
    if (kit)
        batterie->poserKit (humus::Batterie::rangDuKit (son.kit));
    batterie->poserSaveur (son.saveur);
    batterie->regler (f, {});
    fx->regler (f, {});
    batterie->transport (bpm);
    fx->transport (bpm, 4.0);
    const double parDouble = fe * 15.0 / bpm;
    Son s;
    s.g.resize ((size_t) (doubles * parDouble));
    s.d.resize (s.g.size());
    constexpr int bloc = 16;
    for (size_t i = 0; i + bloc <= s.g.size(); i += bloc)
    {
        const auto ici = [&] (double quand) { const auto e = (size_t) (quand * parDouble); return e >= i && e < i + bloc; };
        for (const auto& n : notes)
        {
            if (! kit && ici (n.debut + n.duree))
                fx->noteOff (n.numero);
            if (ici (n.debut))
                kit ? batterie->noteOn (n.numero, (float) n.velocite / 127.0f) : fx->noteOn (n.numero, (float) n.velocite / 127.0f);
        }
        kit ? batterie->rendre (s.g.data() + i, s.d.data() + i, bloc) : fx->rendre (s.g.data() + i, s.d.data() + i, bloc);
    }
    for (auto* cote : { &s.g, &s.d })
        for (auto& x : *cote)
            x *= r.niveau;
    return s;
}

int jouerSon (const std::string& id, const std::string& midi, const std::string& piste, const std::string& sortie, float facteur, bool avecEffets)
{
    const int rang = humus::rangDuSon (id.c_str());
    double bpm = 120.0;
    auto notes = lireMidi (midi, piste, bpm);
    if (rang >= 0 && humus::sonsDUsine()[(size_t) rang].role == humus::Role::fx && notes.empty())
        notes = phraseFx();
    if (rang < 0 || notes.empty())
    {
        std::printf ("son ou piste introuvable : %s, %s\n", id.c_str(), piste.c_str());
        return 1;
    }
    auto reglages = humus::sonsDUsine()[(size_t) rang].reglages;
    humus::detail::calibrer (reglages, facteur);
    double fin = 0.0;
    for (const auto& n : notes)
        fin = std::max (fin, n.debut + n.duree);
    const auto& son = humus::sonsDUsine()[(size_t) rang];
    const bool frappes = son.role == humus::Role::batterie || son.role == humus::Role::fx;
    auto rendu = frappes ? jouerFrappes (notes, bpm, fin + 24.0, son) : jouer (notes, bpm, fin + 8.0, reglages);
    if (avecEffets)
    {
        auto e = humus::effetsDuSon (son);
        e.espace = son.reglages.espace;
        e.role = son.role == humus::Role::batterie ? canopee::Role::batterie : canopee::Role::libre;
        auto effets = std::make_unique<canopee::Canopee>();
        effets->preparer (fe);
        effets->regler (e);
        effets->transport (bpm, 0.0, true);
        effets->rendre (rendu.g.data(), rendu.d.data(), static_cast<int> (rendu.g.size()));
    }
    return ecrireWav (sortie, rendu) ? 0 : 1;
}
} // namespace

int main (int argc, char** argv)
{
    if (argc >= 3 && std::strcmp (argv[1], "rendus") == 0)
        return rendus (argv[2]);
    if (argc >= 2 && std::strcmp (argv[1], "charge") == 0)
        return charge();
    if (argc >= 2 && std::strcmp (argv[1], "sons") == 0)
        return listerSons();
    if (argc >= 6 && std::strcmp (argv[1], "son") == 0)
        return jouerSon (argv[2], argv[3], argv[4], argv[5], argc >= 7 ? static_cast<float> (std::atof (argv[6])) : 1.0f, argc >= 8 && std::strcmp (argv[7], "effets") == 0);
    std::printf ("usage : rendus <dossier> | charge | sons | son <id> <fichier.mid> <piste> <sortie.wav> [facteur] [effets]\n");
    return 2;
}
