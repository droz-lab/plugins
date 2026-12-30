// Outil de demonstration de Humus : joue des phrases dans le moteur, sans DAW ni JUCE.
//   Humus_demo rendus <dossier>   ecrit basse-psy.wav, basse-psy-kick.wav, acid.wav et les memes phrases en .mid
//   Humus_demo charge             mesure le temps de calcul du cas le plus lourd
#include "moteur/Moteur.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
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

/** Joue les notes. `automation (temps en doubles croches, reglages)` peut bouger les reglages en route. */
Son jouer (const std::vector<Note>& notes, double bpm, double doublesCroches, humus::Reglages reglages,
           const std::function<void (double, humus::Reglages&)>& automation = {})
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
    r.resonance = 0.8f;
    r.balayage = 0.5f;
    r.accent = 0.8f;
    r.glisse = 0.06f;
    r.suivi = 0.2f;
    r.saturation = 0.35f;
    return r;
}

/** Mesures 1 a 8 en dent de scie, la coupure s'ouvre puis se referme. Mesures 9 a 16 en carre, plus sature. */
void automationAcid (double doubleCroche, humus::Reglages& r)
{
    const double mesure = doubleCroche / 16.0;
    const double dansLaMoitie = std::fmod (mesure, 8.0) / 8.0;          // 0..1 sur 8 mesures
    const double ouverture = std::sin (humus::pi * dansLaMoitie);       // 0 -> 1 -> 0
    r.coupure = static_cast<float> (160.0 * std::exp2 (3.4 * ouverture)); // 160 Hz -> 1,7 kHz
    r.forme = mesure < 8.0 ? 0.0f : 0.5f;
    r.saturation = mesure < 8.0 ? 0.35f : 0.55f;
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
    if (! ok)
        std::printf ("ecriture impossible dans %s\n", dossier.c_str());
    return ok ? 0 : 1;
}

/** Le cas le plus lourd : huit notes tenues, sept oscillateurs chacune, filtre en echelle, 10 secondes. */
int charge()
{
    humus::Reglages r;
    r.role = humus::Role::libre;
    r.geste = humus::Geste::frotte;
    r.epaisseur = 0.6f;
    r.forme = 0.5f;
    r.coupure = 2000.0f;
    std::vector<Note> notes;
    for (int i = 0; i < 8; ++i)
        notes.push_back ({ 0.0, 1000.0, 36 + 5 * i, 90 });
    const double secondes = 10.0;
    const auto debut = std::chrono::steady_clock::now();
    const auto son = jouer (notes, 120.0, secondes * 8.0, r);
    const double temps = std::chrono::duration<double> (std::chrono::steady_clock::now() - debut).count();
    std::printf ("8 voix x 7 oscillateurs, %.0f s de son a 48 kHz : %.2f s de calcul, %.1f %% d'un coeur\n", secondes, temps,
                 100.0 * temps / secondes);
    const auto basse = std::chrono::steady_clock::now();
    jouer (phrasePsy(), bpmPsy, mesuresPsy * 16.0, sonPsy());
    const double tempsBasse = std::chrono::duration<double> (std::chrono::steady_clock::now() - basse).count();
    std::printf ("basse psy (une voix) : %.1f %% d'un coeur\n", 100.0 * tempsBasse / (mesuresPsy * 4.0 * 60.0 / bpmPsy));
    return son.g.empty() ? 1 : 0;
}
} // namespace

int main (int argc, char** argv)
{
    if (argc >= 3 && std::strcmp (argv[1], "rendus") == 0)
        return rendus (argv[2]);
    if (argc >= 2 && std::strcmp (argv[1], "charge") == 0)
        return charge();
    std::printf ("usage : rendus <dossier> | charge\n");
    return 2;
}
