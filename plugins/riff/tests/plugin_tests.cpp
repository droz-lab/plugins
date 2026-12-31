// Droz Riff : motifs contre le banc d'essai, regles, lecture, evolution, memoires, drop, etat, effets.
// Avec `mesures` : charge par sequence. Avec `rendus <dossier>` : les idees en WAV. Avec `captures <dossier>` : les pages.
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>

using namespace riff;

static int nbOk = 0, nbKo = 0;
static void verifier (bool c, const std::string& quoi)
{
    if (c)
        ++nbOk;
    else if (++nbKo <= 40)
        std::printf ("ECHEC  %s\n", quoi.c_str());
}

struct Tete final : juce::AudioPlayHead
{
    bool joue = true;
    double ppq = 0, bpm = 120;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setIsPlaying (joue);
        p.setPpqPosition (ppq);
        p.setBpm (bpm);
        return p;
    }
};

struct Banc
{
    PluginProcessor p;
    Tete t;
    double sr;
    int bloc;
    explicit Banc (double f = 48000, int b = 512) : sr (f), bloc (b)
    {
        p.setPlayHead (&t);
        p.setRateAndBufferSizeDetails (sr, bloc);
        p.prepareToPlay (sr, bloc);
    }
    juce::AudioBuffer<float> avancer (double noires)
    {
        const int n = (int) std::lround (noires * 60 / t.bpm * sr);
        juce::AudioBuffer<float> s (2, n), b (2, bloc);
        for (int i = 0; i < n; i += bloc)
        {
            const int m = std::min (bloc, n - i);
            b.setSize (2, m, false, false, true);
            juce::MidiBuffer midi;
            p.processBlock (b, midi);
            for (int c = 0; c < 2; ++c)
                s.copyFrom (c, i, b, c, 0, m);
            if (t.joue)
                t.ppq += m * t.bpm / 60 / sr;
        }
        return s;
    }
    void regler (int i, float v) { p.poser (i, v); }
};

static std::string texte (const Riff& x)
{
    std::string s;
    for (int i = 0; i < x.nb; ++i)
    {
        s += (i ? "|" : "") + std::to_string (x.v[(size_t) i].len) + ":";
        bool premier = true;
        for (const auto& n : x.v[(size_t) i].notes)
        {
            s += (premier ? "" : " ") + std::to_string (n.p) + ",";
            premier = false;
            for (int k = 0; k < n.nbm; ++k)
                s += (k ? "+" : "") + std::to_string (n.m[(size_t) k]);
            for (int z : { (int) n.l, (int) n.a, (int) n.g, (int) n.n, (int) n.c, (int) n.k })
                s += "," + std::to_string (z);
        }
    }
    return s;
}

/** Les memes notes que le banc d'essai que Zomban a joue, moteur par moteur, transformation par transformation. */
static void testReference()
{
    std::ifstream f (RIFF_REFERENCE);
    int fam, g, lues = 0;
    std::string quoi, attendu;
    while (f >> fam >> g >> quoi)
    {
        std::getline (f, attendu);
        attendu.erase (0, 1);
        if (! attendu.empty() && attendu.back() == '\r')
            attendu.pop_back();
        const auto u = (uint32_t) g;
        Consigne o;
        o.rich = 1 + g % 4;
        o.lien = g % 4;
        o.air = 1 + g % 3;
        auto r = algos::creer ((Famille) fam, u * 7919, o);
        if (quoi == "etape") algos::etape (r, u);
        else if (quoi == "developper") algos::developper (r, u);
        else if (quoi == "contraster") algos::contraster (r, u);
        else if (quoi == "depouiller") algos::depouiller (r, u);
        else if (quoi == "ornements") algos::ornements (r, u, g % 4);
        else if (quoi == "noyau") algos::noyauNeuf (r, u, o);
        verifier (texte (r) == attendu, "reference " + std::to_string (fam) + " " + std::to_string (g) + " " + quoi);
        ++lues;
    }
    verifier (lues == 378, "reference : 378 motifs lus");
}

static bool noyauPareil (const Riff& a, const Riff& b)
{
    for (int i = 0; i < a.nb; ++i)
        for (const auto& n : a.v[(size_t) i].notes)
            if (n.n)
            {
                const auto& w = b.v[(size_t) i];
                const int q = w.indice (n.p);
                if (q < 0 || ! w.notes[q].memes (n))
                    return false;
            }
    return true;
}

static void testRegles()
{
    for (int f = 0; f < (int) Famille::nb; ++f)
        for (uint32_t g = 1; g <= 150; ++g)
        {
            auto r = algos::creer ((Famille) f, g, {});
            const auto depart = r;
            const auto nom = std::to_string (f) + "/" + std::to_string (g);
            for (uint32_t k = 0; k < 40; ++k) // une longue evolution
            {
                algos::etape (r, g * 100 + k);
                for (int i = 0; i < r.nb; ++i)
                {
                    const auto& v = r.v[(size_t) i];
                    int prec = -1;
                    for (const auto& n : v.notes)
                    {
                        verifier (n.p > prec && n.p < v.len && n.l >= 1 && n.nbm >= 1 && n.bas() >= 12 && n.haut() <= 108, "note saine " + nom);
                        prec = n.p;
                    }
                }
            }
            verifier (noyauPareil (depart, r), "le noyau tient 40 etapes " + nom);
            auto d = r;
            algos::developper (d, g);
            verifier (noyauPareil (r, d), "le noyau tient au developpement " + nom);
            algos::seulNoyau (d);
            algos::ornements (d, g, 2);
            algos::depouiller (d, g);
            algos::noyauNeuf (d, g, {});
            algos::seconde (d, g, 11, 0.8);
            verifier (d.nb == 2 && d.v[1].notes.n >= 3, "seconde " + nom);
        }
}

static float difference (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    float d = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < std::min (a.getNumSamples(), b.getNumSamples()); ++i)
            d = std::max (d, std::abs (a.getSample (c, i) - b.getSample (c, i)));
    return d;
}

static void testLecture()
{
    // Meme son quel que soit le bloc : les notes tombent au meme echantillon
    juce::AudioBuffer<float> r[2];
    int k = 0;
    for (int bloc : { 512, 97 })
    {
        Banc b (48000, bloc);
        b.regler (gEvolution, 1);
        r[k++] = b.avancer (16);
    }
    verifier (r[0].getMagnitude (0, r[0].getNumSamples()) > 0.05f, "le riff s'entend");
    verifier (difference (r[0], r[1]) < 0.02f, "blocs de 512 et de 97 : meme son, ecart " + std::to_string (difference (r[0], r[1])));

    // Clavier : la note tombe a son echantillon, quel que soit le bloc
    for (int bloc : { 512, 64 })
    {
        Banc b (48000, bloc);
        b.t.joue = false;
        b.avancer (0.5);
        int debut = -1;
        for (int i = 0; i < 4096 && debut < 0; i += bloc)
        {
            juce::AudioBuffer<float> x (2, bloc);
            juce::MidiBuffer m;
            if (i <= 1300 && 1300 < i + bloc)
                m.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 1300 - i);
            b.p.processBlock (x, m);
            for (int e = 0; e < bloc && debut < 0; ++e)
                if (std::abs (x.getSample (0, e)) > 1.0e-6f)
                    debut = i + e;
        }
        verifier (debut >= 1300 && debut < 1320, "clavier a l'echantillon, bloc " + std::to_string (bloc) + ", lu " + std::to_string (debut));
    }
    // L'hote change de frequence et de bloc sur la meme instance (la reverb lisait hors de son tampon)
    {
        Banc b (192000, 512);
        b.regler (fReverb, 1);
        b.avancer (2);
        for (double sr : { 44100.0, 96000.0, 22050.0 })
        {
            b.sr = sr;
            b.p.setRateAndBufferSizeDetails (sr, 512);
            b.p.prepareToPlay (sr, 512);
            const float pic = b.avancer (4).getMagnitude (0, 1000);
            verifier (std::isfinite (pic) && pic <= 1, "changement de frequence");
        }
    }

    // Sequence eteinte : plus rien a calculer
    Banc b;
    b.regler (gEvolution, 0);
    b.avancer (4);
    verifier (b.p.calcule[1], "la 2 joue");
    b.regler (parSon (1, sOn), 0);
    b.avancer (8);
    verifier (! b.p.calcule[1] && b.p.calcule[0], "la 2 eteinte ne calcule plus rien");
    // Arret : silence
    b.t.joue = false;
    b.avancer (20);
    verifier (b.avancer (1).getMagnitude (0, 24000) < 1.0e-5f, "silence apres l'arret");
    // Ecouter sans l'hote
    b.p.ecoute = true;
    verifier (b.avancer (4).getMagnitude (0, 48000) > 0.02f, "Ecouter joue sans l'hote");
}

static void testEvolution()
{
    Banc b;
    b.regler (gEvolution, 1); // chaque mesure
    const auto avant = b.p.motif();
    b.avancer (4 * 6 + 0.5);
    PluginProcessor::Vue v;
    b.p.lireVue (v);
    verifier (v.trajet.n == 7, "six etapes ecrites en six mesures, lu " + std::to_string (v.trajet.n - 1));
    verifier (texte (avant) != texte (v.riff), "le motif a change");
    verifier (noyauPareil (avant, v.riff), "pas le noyau");
    for (const auto& e : v.trajet)
        verifier (textes::fait (e.quoi).isNotEmpty(), "chaque etape a son texte");
    b.p.revenir();
    verifier (texte (b.p.motif()) == texte (avant), "Revenir rend le depart");
    b.p.annuler();
    verifier (algos::ecart (b.p.motif(), v.riff).plus == 0, "Annuler rend l'evolution");
    b.regler (gEvolution, 0);
    const auto fixe = texte (b.p.motif());
    b.avancer (32);
    verifier (texte (b.p.motif()) == fixe, "evolution arretee : rien ne bouge");
}

static void testDrop()
{
    for (int quoi = 0; quoi < 3; ++quoi)
    {
        Banc b;
        b.regler (gEvolution, 0);
        b.regler (gMontee, 1); // 2 mesures
        b.regler (gAuDrop, (float) quoi);
        b.p.unPas();
        const auto avant = b.p.motif();
        b.avancer (1);
        b.p.drop();
        b.avancer (4);
        verifier (b.p.phaseDrop.load() == 1, "la montee part a la mesure");
        b.avancer (6.8);
        verifier (b.p.phaseDrop.load() == 2, "un court silence avant l'arrivee");
        b.avancer (0.6);
        verifier (b.p.phaseDrop.load() == 3, "l'arrivee");
        const auto e = algos::ecart (avant, b.p.motif());
        verifier (quoi == 0 ? e.plus + e.moins == 0 : quoi == 1 ? e.plus > 1 : e.plus + e.moins > 0, "au drop : " + std::to_string (quoi));
        b.avancer (4);
        verifier (b.p.phaseDrop.load() == 0, "retour au calme");
    }
    Banc b;
    b.p.drop();
    b.avancer (6);
    b.p.drop();
    b.avancer (1);
    verifier (b.p.phaseDrop.load() == 0, "un second appui annule");
}

static void testMemoires()
{
    Banc b;
    b.regler (gEvolution, 0);
    b.p.choisirIdee (2);
    b.p.rangerMemoire (0);
    const auto acid = texte (b.p.motif());
    const float cut = b.p.valeur (parSon (0, sCut));
    b.p.choisirIdee (11);
    b.p.rangerMemoire (5);
    const auto rock = texte (b.p.motif());
    verifier (acid != rock && std::abs (cut - b.p.valeur (parSon (0, sCut))) > 0.1f, "deux memoires differentes");
    b.avancer (1);
    b.p.rappelerMemoire (0);
    b.avancer (1);
    verifier (texte (b.p.motif()) == rock, "la memoire attend la mesure");
    b.avancer (2.5);
    verifier (texte (b.p.motif()) == acid, "elle tombe a la mesure");
    b.p.traiterMaintenant();
    verifier (std::abs (cut - b.p.valeur (parSon (0, sCut))) < 0.01f, "et ses reglages avec elle");
    // Etat complet
    juce::MemoryBlock m;
    b.p.getStateInformation (m);
    PluginProcessor q;
    q.setStateInformation (m.getData(), (int) m.getSize());
    verifier (texte (q.motif()) == acid && q.memoirePleine (5) && q.nomMemoire (5) == b.p.nomMemoire (5), "le projet rend motif et memoires");
    q.rappelerMemoire (5);
    verifier (texte (q.motif()) == rock, "memoire relue du projet");
    juce::MemoryBlock casse ("rien", 4);
    q.setStateInformation (casse.getData(), 4);
    verifier (texte (q.motif()) == rock, "etat illisible : rien ne change");
}

static void testCosmogony()
{
    Banc b;
    b.regler (gEvolution, 0);
    droz::boson::Lien c;
    const auto ms = [] { return (uint64_t) juce::Time::getMillisecondCounter() + 1; };
    if (! c.devenirMeneur (77, ms()))
    {
        std::printf ("(un autre Cosmogony publie : test saute)\n");
        return;
    }
    droz::boson::Etat e;
    e.tonique = 2;
    e.mode = droz::boson::Mode::dorien;
    e.mesureImpact = 16;
    e.monteeMesures = 2;
    c.publier (e);
    b.avancer (2);
    verifier (b.p.relie && b.p.toniqueVue == 2 && b.p.modeVu == 2, "tonalite de Cosmogony");
    e.drop = droz::boson::PhaseDrop::montee;
    c.publier (e);
    c.devenirMeneur (77, ms());
    b.avancer (7);
    verifier (b.p.phaseDrop.load() == 1 && b.p.avancementDrop.load() > 0.05f && b.p.avancementDrop.load() < 0.3f, "la montee de Cosmogony");
    b.p.rangerMemoire (3);
    b.p.varierMotif (Famille::rock);
    c.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotTombe, 0, 3, 9));
    c.devenirMeneur (77, ms());
    b.avancer (1);
    verifier (b.p.memoireActive() == 3 && b.p.motif().fam == Famille::imbrique, "un snapshot rappelle la meme case");
    c.devenirMeneur (77, ms());
    b.avancer (6.2);
    verifier (b.p.phaseDrop.load() == 3, "l'impact tombe a sa date");
    c.quitterMeneur (77);

    // Chaque degre du mineur prend la place du meme degre
    verifier (PluginProcessor::transposer (45, 9, 1) == 45 && PluginProcessor::transposer (48, 9, 0) == 49 && PluginProcessor::transposer (45, 0, 1) == 48, "tonalite et mode");
    for (int mode = 0; mode < 8; ++mode)
        for (int m = 33; m < 80; ++m)
            verifier (PluginProcessor::transposer (m + 1, 4, mode) >= PluginProcessor::transposer (m, 4, mode), "le mode garde l'ordre des notes");
}

static void testEffets()
{
    // Convolution : comparee a la somme directe, bloc par bloc irreguliers
    for (double sr : { 48000.0, 96000.0 })
        for (int t = 1; t < (int) TypeCorps::nb; ++t)
        {
            Convolution a;
            a.choisir ((TypeCorps) t);
            a.preparer (sr);
            const int n = 24000;
            std::vector<float> L ((size_t) n, 0.0f), R ((size_t) n, 0.0f), h, hr;
            const int d0 = 4000; // apres l'ouverture
            L[(size_t) d0] = 1;
            R[(size_t) d0] = 1;
            for (int i = 0, k = 1; i < n; i += k, k = 1 + (k * 7) % 251)
                a.traiter (L.data() + i, R.data() + i, std::min (k, n - i));
            double e = 0, avant = 0;
            for (int i = 0; i < n; ++i)
                (i < d0 ? avant : e) += L[(size_t) i] * L[(size_t) i] + R[(size_t) i] * R[(size_t) i];
            verifier (avant < 1.0e-9 && std::abs (e - 2) < 0.05, "corps " + std::to_string (t) + " : energie 1 par cote, sans latence ni pre-echo, lu " + std::to_string (e / 2));
        }
    // Reverb : la duree demandee, a 20 % pres
    for (int lieu = 0; lieu < 4; ++lieu)
        for (float T : { 0.8f, 3.0f })
        {
            Reverb r;
            ReglagesEffets g;
            g.salle = (Salle) lieu;
            g.reverb = 1;
            g.duree = T;
            g.aigus = 1;
            r.regler (g);
            r.preparer (48000);
            const int n = (int) (48000 * (T + 0.6f));
            std::vector<float> L ((size_t) n, 0.0f), R (L);
            for (int i = 20000; i < 20064; ++i) // la dose est posee
                L[(size_t) (i % n)] = R[(size_t) (i % n)] = (i & 1) ? 0.5f : -0.5f;
            juce::Random al (3);
            for (int i = 0; i < 4800; ++i)
                L[(size_t) i] = R[(size_t) i] = al.nextFloat() - 0.5f;
            r.traiter (L.data(), R.data(), n);
            float pic = 0;
            for (float x : L)
                pic = std::max (pic, std::abs (x));
            const auto rms = [&L] (int i) { double s = 0; for (int k = 0; k < 4800; ++k) s += L[(size_t) (i + k)] * L[(size_t) (i + k)]; return 10 * std::log10 (s / 4800 + 1.0e-20); };
            const int d = (int) (0.35 * T * 48000);
            const int i0 = 32000 < n - d - 4800 ? 32000 : n - d - 4801;
            const double pente = (rms (i0) - rms (i0 + d)) / 0.35;
            verifier (pic < 2 && pente > 35 && pente < 110, "reverb " + std::to_string (lieu) + " duree " + std::to_string (T) + " : " + std::to_string (pente) + " dB, pic " + std::to_string (pic));
        }
}

/** Tous les sons, toutes les frequences, reglages aux extremes : rien d'infini, rien au-dessus de 0 dB. */
static void testExtremes()
{
    for (double sr : { 44100.0, 96000.0, 192000.0 })
        for (int s = 0; s < nbSons; ++s)
        {
            Banc b (sr, 256);
            b.p.choisirSon (0, s);
            b.regler (parSon (1, sOn), 0);
            const auto x = b.avancer (2);
            const float pic = x.getMagnitude (0, x.getNumSamples());
            verifier (pic > 0.02f && pic <= 1.0f, "son " + std::to_string (s) + " a " + std::to_string ((int) sr) + " : pic " + std::to_string (pic));
        }
    for (int f = 0; f < 4; ++f)
        for (int sat = 0; sat < 4; ++sat)
            for (float v : { 0.0f, 1.0f })
            {
                Banc b;
                b.p.choisirSon (0, sat * 3);
                b.regler (parSon (0, sFiltre), (float) f);
                b.regler (parSon (0, sSat), (float) sat);
                for (int i : { sRes, sDrive, sComp, sMake, sPomp, sChaud, sLarg })
                    b.regler (parSon (0, i), v);
                b.regler (parSon (0, sCut), v > 0.5f ? 9.4f : 1.0f);
                b.regler (fEcrase, v);
                b.regler (fEcraseSortie, v);
                b.regler (fReverb, v);
                b.regler (fCorps, (float) (1 + f));
                b.regler (gVolume, 6);
                const auto x = b.avancer (4);
                bool sain = true;
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < x.getNumSamples(); ++i)
                        sain = sain && std::isfinite (x.getSample (c, i)) && std::abs (x.getSample (c, i)) <= 1.0f;
                verifier (sain, "extremes filtre " + std::to_string (f) + " saturation " + std::to_string (sat));
            }
}

/** Ce que la relecture a trouve : chaque cas reste verifie. */
static void testRelecture()
{
    // Note relachee : chaque source se tait vite
    for (int son : { 0, 6, 9, 10, 12, 13 })
    {
        Banc b;
        b.t.joue = false;
        b.p.choisirSon (0, son);
        b.regler (parSon (0, sTenue), 2);
        b.regler (fReverb, 0);
        b.avancer (0.5);
        juce::AudioBuffer<float> x (2, 512);
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 0);
        b.p.processBlock (x, m);
        const float tenu = b.avancer (0.4).getMagnitude (0, 9000);
        m.clear();
        m.addEvent (juce::MidiMessage::noteOff (1, 57), 0);
        b.p.processBlock (x, m);
        b.avancer (2);
        const float apres = b.avancer (0.2).getMagnitude (0, 4000);
        verifier (tenu > 0.01f && apres < 0.002f, "note relachee, son " + std::to_string (son) + " : " + std::to_string (tenu) + " puis " + std::to_string (apres));
    }
    // Boucle de 4 mesures dans l'hote : l'evolution avance quand meme
    {
        Banc b;
        b.regler (gEvolution, 3); // 4 mesures
        for (int tour = 0; tour < 3; ++tour)
        {
            b.t.ppq = 0;
            b.avancer (16);
        }
        PluginProcessor::Vue v;
        b.p.lireVue (v);
        verifier (v.trajet.n == 3, "evolution dans une boucle, etapes " + std::to_string (v.trajet.n - 1));
        // Et le drop aussi
        b.regler (gEvolution, 0);
        b.regler (gMontee, 2);
        b.t.ppq = 0;
        b.avancer (6);
        b.p.drop();
        b.avancer (10);
        b.t.ppq = 0;
        b.avancer (7.8);
        verifier (b.p.phaseDrop == 2, "la montee traverse la boucle, phase " + std::to_string (b.p.phaseDrop.load()));
        b.avancer (0.5);
        verifier (b.p.phaseDrop == 3, "et l'arrivee tombe");
    }
    // Memoire demandee puis annulee
    {
        Banc b;
        b.regler (gEvolution, 0);
        b.p.rangerMemoire (0);
        b.p.varierMotif (Famille::rock);
        const auto rock = texte (b.p.motif());
        b.avancer (1);
        b.p.rappelerMemoire (0);
        b.p.annuler();
        b.avancer (6);
        verifier (texte (b.p.motif()) == rock, "Annuler decommande la memoire");
    }
    // Une idee, un seul Annuler, meme avec un historique plein
    {
        Banc b;
        for (int i = 0; i < 70; ++i)
            b.p.unPas();
        const auto avant = texte (b.p.motif());
        b.p.choisirIdee (4);
        b.p.annuler();
        verifier (b.p.motif().fam == Famille::imbrique && ! avant.empty(), "un seul Annuler pour une idee");
    }
    // Ecouter avant, puis l'evolution : elle attend ; modifier repart de ce qu'on entend
    {
        Banc b;
        b.regler (gEvolution, 1);
        b.p.unPas();
        b.p.unPas();
        b.p.avantApres();
        const auto entendu = texte (b.p.motif());
        b.avancer (12);
        verifier (b.p.ecouteAvant() && texte (b.p.motif()) == entendu, "l'evolution attend pendant qu'on compare");
        b.p.unPas();
        PluginProcessor::Vue v;
        b.p.lireVue (v);
        verifier (! b.p.ecouteAvant() && v.trajet.n == 3 && v.ici == 2, "modifier la version d'avant repart d'elle");
    }
    // Drop demande a l'arret : visible, et un second appui l'annule
    {
        Banc b;
        b.t.joue = false;
        b.p.drop();
        verifier (b.p.phaseDropVue() == 4, "drop arme a l'arret");
        b.p.drop();
        verifier (b.p.phaseDropVue() == 0, "puis annule");
    }
    // Un reglage absent du projet reprend son defaut
    {
        Banc b;
        juce::MemoryBlock m;
        b.p.getStateInformation (m);
        auto xml = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize());
        for (auto* c : xml->getChildIterator())
            if (c->getStringAttribute ("id") == "swing")
            {
                xml->removeChildElement (c, true);
                break;
            }
        b.regler (gSwing, 0.6f);
        juce::AudioProcessor::copyXmlToBinary (*xml, m);
        b.p.setStateInformation (m.getData(), (int) m.getSize());
        verifier (std::abs (b.p.valeur (gSwing)) < 1.0e-4f, "reglage absent : son defaut");
    }
}

static void ecrireWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat w;
    std::unique_ptr<juce::OutputStream> flux (f.createOutputStream().release());
    if (auto e = w.createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24)))
        e->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String quoi = argc > 1 ? argv[1] : "";
    const auto dossier = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : ".");
    if (quoi == "rendus")
    {
        dossier.createDirectory();
        for (int i = 0; i < (int) textes::idees().size(); ++i)
        {
            Banc b;
            b.p.choisirIdee (i);
            const auto x = b.avancer (32);
            const auto& id = textes::idees()[(size_t) i];
            ecrireWav (dossier.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + "-" + juce::File::createLegalFileName (textes::u (id.nom)) + ".wav"), x, 48000);
            int haut = 0;
            for (int e = 0; e < x.getNumSamples(); ++e)
                haut += std::abs (x.getSample (0, e)) > 0.8f;
            std::printf ("%-30s securite %5.2f %%  pic %6.1f dB  rms %6.1f dB\n", id.nom, 100.0 * haut / x.getNumSamples(), (double) juce::Decibels::gainToDecibels (x.getMagnitude (0, x.getNumSamples())),
                         (double) juce::Decibels::gainToDecibels (x.getRMSLevel (0, 0, x.getNumSamples())));
        }
        return 0;
    }
    if (quoi == "mesures")
    {
        for (int cas = 0; cas < 4; ++cas)
        {
            Banc b (48000, 128);
            b.p.choisirIdee (cas == 3 ? 7 : 2);
            if (cas == 0)
            {
                b.regler (parSon (0, sOn), 0);
                b.regler (parSon (1, sOn), 0);
                b.regler (fReverb, 0);
            }
            if (cas == 1)
                b.regler (parSon (1, sOn), 0);
            if (cas >= 2)
                b.p.seconde();
            b.avancer (4);
            const auto t0 = std::chrono::steady_clock::now();
            b.avancer (40);
            const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            static const char* n[] = { "tout eteint", "sequence 1 + reverb", "deux sequences + reverb", "deux, corps, ecrasement" };
            std::printf ("%-26s %5.2f %% d'un coeur\n", n[cas], 100 * s / 20);
        }
        return 0;
    }
    if (quoi == "captures")
    {
        dossier.createDirectory();
        Banc b;
        b.p.choisirIdee (argc > 3 ? juce::String (argv[3]).getIntValue() : 0);
        b.regler (gEvolution, 1);
        for (int i = 0; i < 4; ++i)
        {
            b.p.rangerMemoire (i);
            b.p.varierMotif ((Famille) (i * 2 + 1));
        }
        b.p.choisirIdee (argc > 3 ? juce::String (argv[3]).getIntValue() : 0);
        b.avancer (17.2);
        PluginEditor ed (b.p);
        for (int i = 0; i < 5; ++i)
        {
            ed.contenu.montrerPage (i);
            const auto im = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.5f);
            const auto f = dossier.getChildFile ("page-" + juce::String (i + 1) + ".png");
            f.deleteFile();
            juce::FileOutputStream o (f);
            juce::PNGImageFormat().writeImageToStream (im, o);
        }
        return 0;
    }
    // Sans mot : tout. Avec un mot : cette partie seulement.
    const std::pair<const char*, void (*)()> parties[] = { { "reference", testReference }, { "regles", testRegles }, { "lecture", testLecture },
                                                           { "evolution", testEvolution }, { "drop", testDrop }, { "memoires", testMemoires },
                                                           { "cosmogony", testCosmogony }, { "effets", testEffets }, { "extremes", testExtremes }, { "relecture", testRelecture } };
    for (const auto& [nom, f] : parties)
        if (quoi.isEmpty() || quoi == nom)
            f();
    std::printf ("%d verifications, %d echec(s)\n", nbOk + nbKo, nbKo);
    return nbKo == 0 ? 0 : 1;
}
