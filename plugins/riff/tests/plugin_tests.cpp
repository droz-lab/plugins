// Droz Riff : motifs contre le banc d'essai, regles, lecture, evolution, memoires, drop, etat, effets.
// Avec `mesures` : charge. Avec `niveaux` : volume de chaque son et preset. Avec `rendus <dossier>` : les presets en WAV.
// Avec `captures <dossier> [preset]` : les pages.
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
    // sur le tas : l'instance pese 100 Ko et la pile de Windows ne fait que 1 Mo
    const std::unique_ptr<PluginProcessor> instance = std::make_unique<PluginProcessor>();
    PluginProcessor& p = *instance;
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
        verifier (debut >= 1300 && debut < 1300 + 24 + b.p.getLatencySamples(), "clavier a l'echantillon, bloc " + std::to_string (bloc) + ", lu " + std::to_string (debut));
    }
    // L'hote change de frequence et de bloc sur la meme instance (la reverb lisait hors de son tampon)
    {
        Banc b (192000, 512);
        b.p.choisirEffets (usine::rangEffets (juce::String::fromUTF8 (usine::effets().back().nom)));
        for (int i : { fConv, fLarge, fLofi, fDelay, fReverb, fLimiter })
            b.regler (i, 1);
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
    const auto tasV = std::make_unique<PluginProcessor::Vue>();
    auto& v = *tasV;
    b.p.lireVue (v);
    verifier (v.trajet.n == 7, "six etapes ecrites en six mesures, lu " + std::to_string (v.trajet.n - 1));
    verifier (texte (avant) != texte (v.riff), "le motif a change");
    verifier (noyauPareil (avant, v.riff), "pas le noyau");
    for (const auto& e : v.trajet)
        verifier (textes::fait (e.quoi).isNotEmpty(), "chaque etape a son texte");
    b.p.revenir();
    verifier (texte (b.p.motif()) == texte (avant), "Revenir rend le depart");
    b.p.annuler();
    algos::propre (v.riff); // Annuler range aussi les glisses qui ne menent plus nulle part
    verifier (texte (b.p.motif()) == texte (v.riff), "Annuler rend l'evolution : " + texte (b.p.motif()) + " / " + texte (v.riff));
    b.regler (gEvolution, 0);
    const auto fixe = texte (b.p.motif());
    b.avancer (32);
    verifier (texte (b.p.motif()) == fixe, "evolution arretee : rien ne bouge");
}

/** Ce qui n'est pas coche ne change jamais ; ce qui l'est finit par changer. */
static void testPermis()
{
    using Par = std::array<bool, 5>;
    for (int seul = 0; seul < 5; ++seul)
    {
        Par p {};
        p[(size_t) seul] = true;
        algos::Permis q;
        q.noyau = p[0];
        q.ornements = p[1];
        q.accents = p[2];
        q.hauteurs = p[3];
        q.longueurs = p[4];
        q.caractere = 0;
        q.combien = 1;
        int changements = 0;
        for (int f = 0; f < (int) Famille::nb; ++f)
            for (uint32_t g = 1; g < 12; ++g)
            {
                auto r = algos::creer ((Famille) f, g, {});
                const auto d = r;
                for (uint32_t k = 0; k < 12; ++k)
                    changements += algos::evoluer (r, g * 50 + k, q, false).fait != Fait::rien;
                const auto nom = "permis " + std::to_string (seul) + ", famille " + std::to_string (f) + "/" + std::to_string (g);
                if (seul != 0)
                    verifier (noyauPareil (d, r) || seul == 2 || seul == 4, nom + " : le noyau tient");
                if (seul != 4)
                    for (int i = 0; i < r.nb; ++i)
                        verifier (r.v[(size_t) i].len == d.v[(size_t) i].len, nom + " : les longueurs tiennent");
                for (int i = 0; i < r.nb; ++i)
                {
                    if (seul == 2 || seul == 3) // ni note en plus, ni note en moins
                        verifier (r.v[(size_t) i].notes.n == d.v[(size_t) i].notes.n, nom + " : le nombre de notes tient");
                    for (const auto& n : r.v[(size_t) i].notes)
                        verifier (n.p < r.v[(size_t) i].len && n.l >= 1 && n.bas() >= 12 && n.haut() <= 108, nom + " : note saine");
                }
            }
        verifier (changements > 200, "permis " + std::to_string (seul) + " : il change, lu " + std::to_string (changements));
    }
}

static void testDrop()
{
    for (int quoi = 0; quoi < 3; ++quoi)
    {
        Banc b;
        b.regler (gEvolution, 0);
        b.regler (lMontee, 1); // 2 mesures
        b.regler (lAuDrop, (float) quoi);
        const auto depart = texte (b.p.motif());
        b.p.unPas(); // au hasard : parfois un accent seulement, que `ecart` ne compte pas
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
        verifier (quoi == 0 ? e.plus + e.moins == 0 : quoi == 1 ? e.plus > 1 : texte (b.p.motif()) == depart, "au drop : " + std::to_string (quoi));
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
    b.p.choisirPreset (1);
    b.regler (gEvolution, 0);
    b.p.rangerMemoire (0);
    const auto acid = texte (b.p.motif());
    const float cut = b.p.valeur (parSon (0, sCut));
    b.p.varierMotif (Famille::rock);
    b.p.choisirSon (0, 20);
    b.regler (parSon (0, sCut), 3);
    b.p.choisirEffets (4);
    b.regler (fDuree, 7.5f);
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
    // Rappel au choix : les sons et les effets restent, le motif change
    b.regler (lSons, 0);
    b.regler (lEffets, 0);
    b.p.rappelerMemoire (5);
    b.avancer (4.5);
    b.p.traiterMaintenant();
    verifier (texte (b.p.motif()) == rock && std::abs (cut - b.p.valeur (parSon (0, sCut))) < 0.01f && std::abs (b.p.valeur (fDuree) - 7.5f) > 0.1f, "rappeler le motif seul");
    b.regler (lMotif, 0);
    b.regler (lEffets, 1);
    b.p.varierMotif (Famille::afro);
    const auto garde = texte (b.p.motif());
    b.p.rappelerMemoire (5);
    b.avancer (4.5);
    b.p.traiterMaintenant();
    verifier (texte (b.p.motif()) == garde && std::abs (b.p.valeur (fDuree) - 7.5f) < 0.05f, "rappeler les effets seuls");
    for (int i : { lMotif, lSons, lEffets, lCourbes })
        b.regler (i, 1);
    b.t.joue = false;
    b.avancer (1);
    b.p.rappelerMemoire (0);
    b.avancer (1);
    b.p.traiterMaintenant();
    // Etat complet
    juce::MemoryBlock m;
    b.p.getStateInformation (m);
    const auto tasq = std::make_unique<PluginProcessor>();
    auto& q = *tasq;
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

static bool sain (const juce::AudioBuffer<float>& x)
{
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < x.getNumSamples(); ++i)
            if (! std::isfinite (x.getSample (c, i)) || std::abs (x.getSample (c, i)) > 1.0f)
                return false;
    return true;
}
static double rms (const juce::AudioBuffer<float>& x)
{
    double s = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < x.getNumSamples(); ++i)
            s += x.getSample (c, i) * x.getSample (c, i);
    return 10 * std::log10 (s / (2.0 * x.getNumSamples()) + 1.0e-12);
}

/** Volume percu : ponderation K et fenetres de 400 ms, sans les silences (BS.1770). */
static double sonie (const juce::AudioBuffer<float>& x, double sr)
{
    juce::AudioBuffer<float> y (x);
    for (int c = 0; c < 2; ++c)
    {
        juce::IIRFilter haut, bas;
        haut.setCoefficients (juce::IIRCoefficients::makeHighShelf (sr, 1680, 0.707, juce::Decibels::decibelsToGain (4.0f)));
        bas.setCoefficients (juce::IIRCoefficients::makeHighPass (sr, 38, 0.5));
        haut.processSamples (y.getWritePointer (c), y.getNumSamples());
        bas.processSamples (y.getWritePointer (c), y.getNumSamples());
    }
    std::vector<double> f;
    const int l = (int) (0.4 * sr);
    for (int i = 0; i + l <= y.getNumSamples(); i += l / 4)
    {
        double e = 0;
        for (int c = 0; c < 2; ++c)
            for (int k = i; k < i + l; ++k)
                e += y.getSample (c, k) * y.getSample (c, k);
        f.push_back (e / l);
    }
    double seuil = 1.0e-7;
    for (int tour = 0; tour < 2; ++tour)
    {
        double s = 0;
        int n = 0;
        for (const double e : f)
            if (e > seuil)
                s += e, ++n;
        if (n == 0)
            return -100;
        if (tour == 1)
            return 10 * std::log10 (s / n) - 0.69;
        seuil = juce::jmax (seuil, 0.1 * s / n);
    }
    return -100;
}

/** Chaque effet sur chaque source, a mi-course et a fond : rien d'infini, et pas de saut de volume. */
static void testEffets()
{
    static const char* sources[] = { "analog", "fm", "wavetable", "string", "mallet" };
    struct Cas { const char* nom; std::vector<std::pair<int, float>> mi, fond; float saut; };
    const std::vector<Cas> cas {
        { "convolution", { { fConv, 1 } }, { { fConv, 1 }, { fConvMix, 1 }, { fConvTaille, 1 } }, 7 },
        { "stereo", { { fLarge, 1 } }, { { fLarge, 1 }, { fLargeMix, 1 }, { fLargeur, 1 } }, 4 },
        { "lo-fi", { { fLofi, 1 } }, { { fLofi, 1 }, { fUsure, 1 }, { fWow, 1 } }, 6 },
        { "crush", { { fLofi, 1 }, { fLofiType, 1 } }, { { fLofi, 1 }, { fLofiType, 1 }, { fUsure, 1 } }, 6 },
        { "delay", { { fDelay, 1 } }, { { fDelay, 1 }, { fFeedback, 0.95f }, { fDelay1, 1 } }, 8 },
        { "reverb", { { fReverb, 1 } }, { { fReverb, 1 }, { fReverb1, 1 }, { fDuree, 12 } }, 8 },
        { "limiter", { { fLimiter, 1 } }, { { fLimiter, 1 }, { fPousse, 1 } }, 12 },
        { "ott", { { fLimiter, 1 }, { fLimType, 1 } }, { { fLimiter, 1 }, { fLimType, 1 }, { fPousse, 1 } }, 12 },
    };
    for (int src = 0; src < 5; ++src)
    {
        const auto jouer = [src] (const std::vector<std::pair<int, float>>& l) {
            Banc b;
            b.regler (gEvolution, 0);
            b.regler (parSon (1, sOn), 0);
            b.regler (parSon (0, sSource), (float) src);
            b.regler (fReverb, 0);
            for (const auto& [i, v] : l)
                b.regler (i, v);
            b.avancer (2);
            return b.avancer (4);
        };
        const double sec = rms (jouer ({}));
        for (const auto& c : cas)
            for (int f = 0; f < 2; ++f)
            {
                const auto x = jouer (f ? c.fond : c.mi);
                const double d = rms (x) - sec;
                verifier (sain (x) && std::abs (d) < (f ? c.saut : 0.6 * c.saut + 1), std::string (c.nom) + (f ? " a fond, " : " au milieu, ") + sources[src] + " : " + std::to_string (d) + " dB");
            }
    }
}

/** Tous les sons, toutes les frequences, reglages aux extremes : rien d'infini, rien au-dessus de 0 dB. */
static void testExtremes()
{
    for (double sr : { 44100.0, 96000.0, 192000.0 })
        for (int s = 0; s < (int) usine::sons().size(); ++s)
        {
            Banc b (sr, 256);
            b.p.choisirSon (0, s);
            b.regler (parSon (1, sOn), 0);
            const auto x = b.avancer (2);
            const float pic = x.getMagnitude (0, x.getNumSamples());
            verifier (pic > 0.02f && sain (x), "son " + std::to_string (s) + " a " + std::to_string ((int) sr) + " : pic " + std::to_string (pic));
        }
    for (int f = 0; f < 4; ++f)
        for (int sat = 0; sat < 4; ++sat)
            for (float v : { 0.0f, 1.0f })
            {
                Banc b;
                b.regler (parSon (0, sSource), (float) ((f + sat) % 5));
                for (int i = 0; i < nbPar; ++i) // tout ce qui est continu, a un bout de sa course
                    if (table()[(size_t) i].courbable())
                        b.regler (i, v > 0.5f ? table()[(size_t) i].max : table()[(size_t) i].min);
                for (int i : { (int) fConv, (int) fLarge, (int) fLofi, (int) fDelay, (int) fReverb, (int) fLimiter, parSon (0, sEq1), parSon (0, sEq2) })
                    b.regler (i, 1);
                b.regler (parSon (0, sFiltre), (float) f);
                b.regler (parSon (0, sSat), (float) sat);
                b.regler (gVolume, 6);
                verifier (sain (b.avancer (4)), "extremes filtre " + std::to_string (f) + " saturation " + std::to_string (sat));
            }
}

static void testUsine()
{
    for (const auto& s : usine::sons())
    {
        Valeurs v {};
        verifier (lire (juce::String::fromUTF8 (s.texte), v, "s1_") == 0, std::string ("son d'usine, noms connus : ") + s.nom);
    }
    for (const auto& s : usine::effets())
    {
        Valeurs v {};
        verifier (lire (juce::String::fromUTF8 (s.texte), v) == 0, std::string ("effets d'usine, noms connus : ") + s.nom);
    }
    int courbes = 0, evolutions = 0;
    std::vector<std::string> vus;
    for (int i = 0; i < (int) usine::presets().size(); ++i)
    {
        const auto& q = usine::presets()[(size_t) i];
        const std::string nom = q.nom;
        verifier (usine::rangSon (juce::String::fromUTF8 (q.son1)) >= 0 && (q.son2 == nullptr || usine::rangSon (juce::String::fromUTF8 (q.son2)) >= 0) && usine::rangEffets (juce::String::fromUTF8 (q.effets)) >= 0, "preset, ses sons existent : " + nom);
        Valeurs v {};
        verifier (lire (juce::String::fromUTF8 (q.reglages), v) == 0, "preset, noms connus : " + nom);
        auto m = std::make_unique<Mouvements>();
        for (int k = 0; k < nbPar; ++k)
            v[(size_t) k] = table()[(size_t) k].defaut;
        verifier (usine::lireCourbes (q.courbes, *m), "preset, courbes lisibles : " + nom);
        Banc b;
        b.p.choisirPreset (i);
        verifier (b.p.affiches.preset == juce::String::fromUTF8 (q.nom), "preset, son nom s'affiche : " + nom);
        const auto x = b.avancer (16);
        verifier (sain (x) && rms (x) > -45 && rms (x) < -8, "preset " + nom + " : " + std::to_string (rms (x)) + " dB");
        courbes += b.p.mouvements().liens.n > 0;
        evolutions += b.p.valeur (gEvolution) > 0.5f;
        vus.push_back (texte (b.p.motif()));
        // Ecrit puis relu : le meme preset
        const auto t = b.p.texteComplet();
        const auto tasc = std::make_unique<PluginProcessor>();
        auto& c = *tasc;
        verifier (c.poserTexteComplet (t, "x") && c.texteComplet() == t, "preset ecrit puis relu : " + nom);
    }
    const auto total = (int) usine::presets().size();
    verifier (courbes > 2 && courbes < total * 2 / 3 && evolutions > 2 && evolutions < total * 2 / 3, "courbes et evolutions seulement ou elles servent : " + std::to_string (courbes) + " et " + std::to_string (evolutions) + " sur " + std::to_string (total));
    std::sort (vus.begin(), vus.end());
    verifier (std::unique (vus.begin(), vus.end()) == vus.end(), "tous les motifs d'usine sont differents");
}

static void testCourbes()
{
    Banc b;
    b.regler (gEvolution, 0);
    const int cut = parSon (0, sCut), res = parSon (0, sRes);
    b.regler (cut, 5);
    b.avancer (1);
    verifier (std::abs (b.p.entendu[(size_t) cut] - 5) < 0.01f, "sans courbe, on entend le potard");
    const int c = b.p.relier (cut, -1);
    verifier (c == 0 && b.p.relier (res, c) == 0 && b.p.mouvements().combien (0) == 2, "une courbe, deux reglages");
    verifier (b.p.relier (gTonalite, 0) < 0 && b.p.relier (gVolume, 0) < 0, "ce qui n'est pas du son ne se relie pas");
    float lo = 99, hi = -99;
    for (int i = 0; i < 64; ++i)
    {
        b.avancer (0.25);
        lo = std::min (lo, b.p.entendu[(size_t) cut].load());
        hi = std::max (hi, b.p.entendu[(size_t) cut].load());
    }
    const auto l = b.p.mouvements().liens[0];
    const auto& d = table()[(size_t) cut];
    const float ici = d.versPart (5), am = b.p.mouvements().c[0].amount;
    verifier (hi - lo > 0.3f && lo >= d.dePart (ici + am * l.moins) - 0.02f && hi <= d.dePart (ici + am * l.plus) + 0.02f, "la courbe tient dans sa course : " + std::to_string (lo) + " a " + std::to_string (hi));
    verifier (std::abs (b.p.valeur (cut) - 5) < 0.01f, "le potard, lui, n'a pas bouge");
    { // relative : elle suit le potard, et a 0 % le potard a la main
        b.regler (cut, 7);
        float l2 = 99, h2 = -99;
        for (int i = 0; i < 64; ++i)
        {
            b.avancer (0.25);
            l2 = std::min (l2, b.p.entendu[(size_t) cut].load());
            h2 = std::max (h2, b.p.entendu[(size_t) cut].load());
        }
        verifier (std::abs (l2 - lo - 2) < 0.15f && std::abs (h2 - hi - 2) < 0.15f, "potard deux octaves plus haut, courbe aussi : " + std::to_string (l2) + " a " + std::to_string (h2));
        b.p.editerCourbes ([] (Mouvements& m) { m.c[0].amount = 0; }, false);
        b.avancer (1);
        verifier (std::abs (b.p.entendu[(size_t) cut] - 7) < 0.001f, "Amount a zero : exactement le potard");
        b.p.editerCourbes ([am] (Mouvements& m) { m.c[0].amount = am; }, false);
        b.regler (cut, 5);
    }
    b.p.editerCourbes ([] (Mouvements& m) { m.c[0].muette = true; }, true);
    b.avancer (1);
    verifier (std::abs (b.p.entendu[(size_t) cut] - 5) < 0.01f, "courbe coupee : le potard reprend la main");
    b.p.annuler();
    verifier (! b.p.mouvements().c[0].muette, "Annuler couvre les courbes");
    b.p.delier (cut);
    b.p.delier (res);
    verifier (! b.p.mouvements().c[0].on, "plus de lien : la place se libere");
    static constexpr int huit[] = { sCut, sRes, sEnv, sDec, sAccent, sGlide, sDrive, sChaud };
    for (int i = 0; i < nbCourbes; ++i)
        verifier (b.p.relier (parSon (1, huit[i]), -1) == i, "huit courbes");
    verifier (b.p.relier (parSon (0, sDrive), -1) < 0, "pas neuf");
    // Projet
    juce::MemoryBlock m;
    b.p.getStateInformation (m);
    const auto tasq = std::make_unique<PluginProcessor>();
    auto& q = *tasq;
    q.setStateInformation (m.getData(), (int) m.getSize());
    verifier (ecrire (q.mouvements()) == ecrire (b.p.mouvements()), "le projet rend les courbes");
    { // une courbe en pilote une autre : force, vitesse, forme ; jamais en rond
        Banc x;
        x.regler (gEvolution, 0);
        x.regler (cut, 5);
        x.p.relier (cut, -1);
        const auto course = [&x, cut] {
            float a = 99, z = -99;
            double chemin = 0;
            float avantLui = 0;
            for (int i = 0; i < 256; ++i)
            {
                x.avancer (0.125);
                const float y = x.p.entendu[(size_t) cut];
                chemin += i > 0 ? std::abs (y - avantLui) : 0;
                avantLui = y;
                a = std::min (a, y);
                z = std::max (z, y);
            }
            return std::pair { z - a, chemin };
        };
        x.p.editerCourbes ([] (Mouvements& q) { naitre (q.c[0], 1, 0, 16); q.c[0].amount = 0.2f; }, false);
        const auto seule = course();
        verifier (x.p.nouvelleCourbe() == 1, "une courbe neuve, sans lien");
        x.p.editerCourbes ([] (Mouvements& q) { naitre (q.c[1], 1, 0, 64); }, false);
        verifier (x.p.relier (cibleCourbe (0, cAmount), 1) == 1 && course().first > 1.3f * seule.first, "Amount pilote : la course grandit");
        verifier (x.p.relier (cibleCourbe (1, cAmount), 0) < 0 && x.p.relier (cibleCourbe (0, cVitesse), 0) < 0, "pas de boucle");
        x.p.delier (cibleCourbe (0, cAmount));
        verifier (! x.p.mouvements().c[1].on, "elle ne pilote plus rien : place libre");
        x.p.nouvelleCourbe();
        x.p.relier (cibleCourbe (0, cVitesse), 1);
        x.p.editerCourbes ([] (Mouvements& q) { q.liens[q.lienDe (cibleCourbe (0, cVitesse))].moins = 0.2f; q.c[1].amount = 1; }, false);
        verifier (course().second > 1.4 * seule.second, "Vitesse pilotee : elle va plus vite");
        for (int k = cFamille; k < nbReglagesCourbe; ++k)
            x.p.relier (cibleCourbe (0, k), k % 2 != 0 ? 1 : 2);
        verifier (sain (x.avancer (8)), "forme pilotee");
        const auto t = ecrire (x.p.mouvements());
        Mouvements lu;
        lire (t, {}, lu);
        verifier (ecrire (lu) == t && lu.liens.n == x.p.mouvements().liens.n, "liens entre courbes ecrits puis relus : " + t.toStdString());
        x.p.editerCourbes ([] (Mouvements& q) { q.retirerCourbe (0); }, true);
        verifier (x.p.mouvements().liens.n == 0 && ! x.p.mouvements().c[1].on, "sans sa cible, la pilote s'en va aussi");
        // Un projet de la 0.2 : deux places fixes, lues autour du potard
        Valeurs w {};
        w[(size_t) cut] = d.dePart (0.4f);
        Mouvements vieux;
        lire ("1,32,0,0,7,0.5,0.5,0.5,0.5#s1_cut,0,0.3,0.6", w, vieux);
        verifier (vieux.liens.n == 1 && std::abs (vieux.liens[0].moins + 0.1f) < 1.0e-3f && std::abs (vieux.liens[0].plus - 0.2f) < 1.0e-3f && vieux.c[0].amount == 1.0f, "courbe de la 0.2");
    }
    for (int i = 0; i < (int) usine::presets().size(); ++i) // une courbe qui va avec chaque preset
    {
        Banc x;
        x.p.choisirPreset (i);
        const int n = x.p.mouvements().liens.n;
        int k = -1;
        const auto dit = x.p.genererCourbe (k);
        const auto q = x.p.mouvements();
        verifier (k >= 0 && dit.isNotEmpty() && q.liens.n == n + 1 && q.combien (k) == 1, "courbe generee, preset " + std::to_string (i) + " : " + dit.toStdString());
        verifier (sain (x.avancer (8)), "et il sonne");
    }
    // Elles evoluent si elles le disent
    Banc e;
    e.p.relier (parSon (0, sCut), -1);
    for (int i : { eNoyau, eOrnements, eAccents, eHauteurs, eLongueurs })
        e.regler (i, 0);
    e.regler (gEvolution, 1);
    const auto fixe = ecrire (e.p.mouvements());
    e.avancer (16);
    verifier (ecrire (e.p.mouvements()) == fixe, "sans la marque, une courbe ne change pas toute seule");
    e.p.editerCourbes ([] (Mouvements& x) { x.c[0].evolue = true; }, true);
    const auto marque = ecrire (e.p.mouvements());
    e.avancer (16);
    verifier (ecrire (e.p.mouvements()) != marque, "avec la marque, elle change");
    e.p.revenir();
    e.regler (lFiger, 1);
    const auto gele = ecrire (e.p.mouvements());
    e.avancer (16);
    verifier (ecrire (e.p.mouvements()) == gele, "Figer arrete tout");
}

static void testJeu()
{
    // Au centre, les macros et les pads ne changent rien ; aux bouts, chacune change quelque chose
    Valeurs v {};
    for (int k = 0; k < nbPar; ++k)
        v[(size_t) k] = table()[(size_t) k].defaut;
    for (int r = 1; r < (int) rolesMacro().size(); ++r)
    {
        auto x = v;
        for (int k : { parSon (0, sSource), parSon (1, sSource) })
            x[(size_t) k] = 1; // FM : chaque role a de quoi faire
        for (int k = 0; k < nbMacros; ++k)
            x[(size_t) (mRole1 + k)] = 0;
        for (int k = 0; k < nbAxes; ++k)
            x[(size_t) (aRole1 + k)] = 0;
        x[(size_t) mRole1] = (float) r;
        const auto ecart = [&x] (float m) {
            auto y = x;
            y[(size_t) mValeur1] = m;
            auto z = y;
            appliquerMacros (z);
            double d = 0;
            for (int k = 0; k < nbPar; ++k)
                d += std::abs (z[(size_t) k] - y[(size_t) k]);
            return d;
        };
        verifier (ecart (0.5f) < 1.0e-5 && ecart (1) > 0.01, std::string ("macro ") + rolesMacro()[(size_t) r].nom + " : " + std::to_string (ecart (0.5f)) + ", " + std::to_string (ecart (1)));
    }
    // Gestes
    const auto niveau = [] (int geste, double apres) {
        Banc b;
        b.regler (gEvolution, 0);
        b.regler (fReverb, 0);
        b.avancer (4);
        b.regler (geste, 1);
        b.avancer (apres);
        const auto x = b.avancer (2);
        b.regler (geste, 0);
        const auto y = b.avancer (4);
        return std::pair { rms (x), rms (y) };
    };
    verifier (niveau (lMute, 3).first < -55, "Mute : " + std::to_string (niveau (lMute, 3).first) + " dB");
    verifier (niveau (lMute, 3).second > -40, "et le riff revient");
    for (int g : { lDelayThrow, lReverbThrow, lStutter, lNoyau })
        verifier (niveau (g, 0.5).first > -45 && niveau (g, 0.5).second > -45, "geste " + std::to_string (g));
    {
        Banc b; // la queue du throw reste apres le geste, effets eteints
        b.regler (gEvolution, 0);
        b.regler (fReverb, 0);
        b.regler (fDelay, 0);
        b.avancer (4);
        b.regler (lReverbThrow, 1);
        b.avancer (4);
        b.regler (lReverbThrow, 0);
        b.t.joue = false;
        b.avancer (0.5);
        verifier (rms (b.avancer (1)) > -65, "Reverb throw : la queue reste");
    }
    // Des : un bloc ferme ne bouge pas, et un Annuler rend tout
    Banc b;
    // a un cent-millieme pres : le passage par 0 a 1 de l'hote arrondit les grandes valeurs, comme 20000 Hz
    const auto memeSon = [] (const Valeurs& x, int i, const Valeurs& y, int j) {
        for (int k = sSource; k < finParSon; ++k)
        {
            if (! duSon (k))
                continue;
            const auto& d = table()[(size_t) parSon (0, k)];
            if (std::abs (d.versPart (x[(size_t) parSon (i, k)]) - d.versPart (y[(size_t) parSon (j, k)])) > 1.0e-5f)
            {
                std::printf ("  %s : %g et %g\n", d.id.toRawUTF8(), (double) x[(size_t) parSon (i, k)], (double) y[(size_t) parSon (j, k)]);
                return false;
            }
        }
        return true;
    };
    const auto lire = [&b] {
        Valeurs lues {};
        for (int k = 0; k < nbPar; ++k)
            lues[(size_t) k] = b.p.valeur (k);
        return lues;
    };
    const auto t0 = lire();
    b.p.cadenasser (0, PluginProcessor::bFiltre, true);
    const float cut = b.p.valeur (parSon (0, sCut)), drive = b.p.valeur (parSon (0, sDrive));
    bool bouge = false;
    for (int i = 0; i < 12; ++i)
    {
        b.p.varierSon (0);
        verifier (std::abs (b.p.valeur (parSon (0, sCut)) - cut) < 1.0e-4f, "cadenas : le filtre tient");
        bouge |= std::abs (b.p.valeur (parSon (0, sDrive)) - drive) > 0.01f;
    }
    verifier (bouge, "le reste bouge");
    for (int i = 0; i < 12; ++i)
        b.p.annuler();
    verifier (memeSon (lire(), 0, t0, 0), "douze annulations rendent le son");
    // Copier, echanger
    const auto avant = lire();
    b.p.echangerSons();
    verifier (memeSon (lire(), 0, avant, 1) && memeSon (lire(), 1, avant, 0), "echanger les sons");
    b.p.copierSon (0, 1);
    verifier (memeSon (lire(), 1, lire(), 0), "copier le son");
    // Sons au hasard : toujours audibles, jamais enormes
    for (int s = 0; s < 5; ++s)
        for (int i = 0; i < 6; ++i)
        {
            Banc h;
            h.regler (parSon (0, sSource), (float) s);
            h.regler (parSon (1, sOn), 0);
            h.p.varierSon (0);
            h.p.varierEffets();
            h.avancer (2);
            const double n = rms (h.avancer (6));
            verifier (n > -48 && n < -5, "son tire au hasard, source " + std::to_string (s) + " : " + std::to_string (n) + " dB");
        }
    // Ecrire au clavier, a l'arret : un accord, puis une note deux pas plus loin
    Banc w;
    w.t.joue = false;
    w.regler (gEvolution, 0);
    w.p.editer ([] (Riff& r) { r.v[0].notes.n = 0; }, true);
    w.p.ecritClavier = true;
    const auto note = [&w] (std::initializer_list<int> l) {
        juce::AudioBuffer<float> x (2, 512);
        juce::MidiBuffer m;
        for (int n : l)
            m.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
        w.p.processBlock (x, m);
        w.p.traiterMaintenant();
        m.clear();
        for (int n : l)
            m.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        w.p.processBlock (x, m);
        juce::Thread::sleep (90);
    };
    note ({ 57, 60 });
    note ({ 64 });
    const auto r = w.p.motif();
    verifier (r.v[0].notes.n == 2 && r.v[0].notes[0].nbm == 2 && r.v[0].notes[1].p == r.v[0].notes[0].p + 2, "ecrire au clavier : " + texte (r));
    verifier (r.v[0].notes.n == 2 && w.p.hauteurEntendue (r.v[0].notes[1].m[0], 0) == 64, "la note ecrite est celle jouee");
}

/** La grille a la souris et au clavier, comme un musicien s'en sert. */
static void testGrille()
{
    Banc b;
    b.t.joue = false;
    b.p.choisirPreset (0);
    b.regler (parSon (1, sOn), 0);
    b.p.varierMotif (riff::Famille::acid); // ligne acid : une seule sequence
    verifier (b.p.motif().nb == 1, "grille : on part d'une sequence");
    b.p.allumer (1, true);
    verifier (b.p.motif().nb == 2 && b.p.motif().v[1].notes.n > 0 && b.p.valeur (parSon (1, sOn)) > 0.5f, "allumer la sequence 2 l'ecrit");
    b.p.annuler();
    verifier (b.p.motif().nb == 1 && b.p.valeur (parSon (1, sOn)) < 0.5f, "un seul Annuler la retire");
    b.p.retablir();
    b.p.varierMotif (riff::Famille::acid);
    verifier (b.p.motif().nb == 2 && b.p.motif().v[1].notes.n > 0, "un motif neuf garde la sequence 2 allumee garnie");

    const auto tasE = std::make_unique<PluginEditor> (b.p);
    auto& ed = *tasE;
    ed.contenu.montrerPage (0);
    std::vector<Grille*> gr;
    std::function<void (juce::Component&)> chercher = [&] (juce::Component& c) {
        for (auto* x : c.getChildren())
        {
            if (auto* q = dynamic_cast<Grille*> (x))
                gr.push_back (q);
            chercher (*x);
        }
    };
    chercher (ed.contenu);
    verifier (gr.size() == 2, "deux grilles");
    const auto voir = [&] { ed.contenu.tic (true); };
    const auto voix = [&] (int s) -> riff::Voie { return b.p.motif().v[(size_t) s]; };
    juce::Point<float> debut;
    const auto ev = [&] (Grille& q, juce::Point<float> x, int mods, int clics, bool bouge) {
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), x, juce::ModifierKeys (mods), 0, 0, 0, 0, 0, &q, &q, {}, debut, {}, clics, bouge);
    };
    const auto geste = [&] (int s, juce::Point<float> de, juce::Point<float> a, int mods = 0) {
        auto& q = *gr[(size_t) s];
        debut = de;
        q.mouseDown (ev (q, de, mods | juce::ModifierKeys::leftButtonModifier, 1, false));
        if (de != a)
            for (int i = 1; i <= 4; ++i)
                q.mouseDrag (ev (q, de + (a - de) * ((float) i / 4.0f), mods | juce::ModifierKeys::leftButtonModifier, 1, true));
        q.mouseUp (ev (q, a, mods, 1, de != a));
        voir();
    };
    const auto touche = [&] (const juce::KeyPress& k) { const bool r = ed.contenu.keyPressed (k); voir(); return r; };
    // Une boucle connue : trois notes, aux pas 0, 4 et 8
    const auto depart = [&] {
        b.p.editer ([] (riff::Riff& r) {
            r.v[0] = {};
            r.v[0].len = 16;
            for (int p : { 0, 4, 8 })
            {
                riff::Note n;
                n.p = (uint8_t) p;
                n.m[0] = 57;
                r.v[0].notes.push (n);
            }
        }, true);
        voir();
    };
    depart();
    auto& g0 = *gr[0];
    const auto ou = [&] (int s, int pas, int m) { return gr[(size_t) s]->place (pas, m, 1).getCentre(); };
    const float w = ou (0, 1, 57).x - ou (0, 0, 57).x;
    touche (juce::KeyPress ('2', {}, '2'));
    geste (0, ou (0, 2, 57), ou (0, 2, 57));
    verifier (voix (0).indice (2) >= 0 && voix (0).notes.n == 4, "le crayon pose une note d'un clic");
    geste (0, ou (0, 12, 57), ou (0, 14, 57));
    verifier (voix (0).indice (12) >= 0 && voix (0).notes[voix (0).indice (12)].l == 3, "glisser l'allonge");
    b.p.annuler();
    voir();
    verifier (voix (0).indice (12) < 0 && voix (0).notes.n == 4, "un geste, un Annuler");
    geste (0, ou (0, 4, 60), ou (0, 4, 60));
    verifier (voix (0).notes[voix (0).indice (4)].nbm == 2, "sur un pas pris, la note entre dans l'accord");
    touche (juce::KeyPress ('3', {}, '3'));
    geste (0, ou (0, 4, 60), ou (0, 4, 60));
    verifier (voix (0).notes[voix (0).indice (4)].nbm == 1, "la gomme n'enleve que la hauteur visee");
    geste (0, ou (0, 2, 57), ou (0, 2, 57));
    verifier (voix (0).notes.n == 3, "la gomme enleve");
    touche (juce::KeyPress ('4', {}, '4'));
    geste (0, ou (0, 0, 57), ou (0, 8, 57));
    verifier (voix (0).notes[0].a && voix (0).notes[1].a && voix (0).notes[2].a, "accentuer en passant");
    touche (juce::KeyPress ('1', {}, '1'));
    geste (0, ou (0, 3, 57).translated (0, -25), ou (0, 9, 57).translated (0, 25));
    verifier (g0.choix(), "le lasso choisit");
    geste (0, ou (0, 4, 57), ou (0, 5, 57));
    verifier (voix (0).indice (0) >= 0 && voix (0).indice (5) >= 0 && voix (0).indice (9) >= 0 && voix (0).notes.n == 3, "deplacer ensemble, sans la premiere : " + texte (b.p.motif()));
    verifier (touche (juce::KeyPress (juce::KeyPress::rightKey)) && voix (0).indice (6) >= 0 && voix (0).indice (10) >= 0, "les fleches poussent");
    touche (juce::KeyPress (juce::KeyPress::upKey));
    verifier (voix (0).notes[voix (0).indice (6)].m[0] > 57 && voix (0).notes[0].m[0] == 57, "et montent d'un degre");
    for (int i = 0; i < 40; ++i)
        touche (juce::KeyPress (juce::KeyPress::rightKey));
    verifier (voix (0).notes.n == 3 && voix (0).indice (15) >= 0 && voix (0).indice (11) >= 0, "rien ne sort de la boucle");
    verifier (touche (juce::KeyPress (juce::KeyPress::deleteKey)) && voix (0).notes.n == 1, "Suppr");
    depart();
    touche (juce::KeyPress ('a', juce::ModifierKeys::ctrlModifier, 0));
    verifier (g0.copier(), "copier");
    const int avant = voix (1).len;
    verifier (gr[1]->coller() && voix (1).len == avant && voix (1).indice (0) >= 0 && voix (1).notes[voix (1).indice (0)].m[0] == 57, "coller dans l'autre sequence");
    juce::SystemClipboard::copyTextToClipboard ("n'importe quoi");
    verifier (! g0.coller(), "un texte etranger ne colle rien");
    juce::ignoreUnused (w);
    // Ecrire soi-meme dans une sequence vide
    b.p.varierMotif (riff::Famille::acid);
    b.p.editer ([] (riff::Riff& r) { r.nb = 1; }, true);
    b.regler (parSon (1, sOn), 0);
    voir();
    touche (juce::KeyPress ('2', {}, '2'));
    geste (1, gr[1]->getLocalBounds().getCentre().toFloat().translated (-300, 0), gr[1]->getLocalBounds().getCentre().toFloat().translated (-300, 0));
    verifier (b.p.motif().nb == 2 && voix (1).notes.n == 1 && b.p.valeur (parSon (1, sOn)) > 0.5f, "un clic dans la sequence vide la cree");
}

/** Chaque page s'ouvre, se dessine, et supporte qu'on change tout dessous. */
static std::vector<Bloc*> blocs (juce::Component& c)
{
    std::vector<Bloc*> l;
    for (auto* q : c.getChildren())
    {
        if (auto* b = dynamic_cast<Bloc*> (q))
            l.push_back (b);
        for (auto* b : blocs (*q))
            l.push_back (b);
    }
    return l;
}

/** L'ordre des effets se change en glissant un titre, et se voit. */
static void testOrdre()
{
    Banc b;
    const auto tasE = std::make_unique<PluginEditor> (b.p);
    tasE->contenu.montrerPage (3);
    std::vector<Bloc*> g;
    for (auto* q : blocs (*tasE))
        if (q->deplacer != nullptr)
            g.push_back (q);
    verifier (g.size() == 3, "trois effets se deplacent");
    if (g.size() != 3)
        return;
    g[0]->deplacer (420, false); // Convolution, tout a droite
    verifier (juce::roundToInt (b.p.valeur (fOrdre)) == 0, "rien ne change avant de lacher");
    g[0]->deplacer (0, true);
    verifier (juce::roundToInt (b.p.valeur (fOrdre)) == 3 && g[1]->getX() < g[2]->getX() && g[2]->getX() < g[0]->getX(), "Stereo, Lo-fi, Convolution");
    g[2]->deplacer (-210, false);
    g[2]->deplacer (0, true);
    verifier (juce::roundToInt (b.p.valeur (fOrdre)) == 5 && g[2]->getX() < g[1]->getX(), "Lo-fi, Stereo, Convolution");
    b.p.annuler();
    for (int k = 0; k < 2; ++k)
        tasE->contenu.tic (true);
    verifier (juce::roundToInt (b.p.valeur (fOrdre)) == 3 && g[1]->getX() < g[2]->getX(), "Annuler remet l'ordre et les places");
}

static void testFenetre()
{
    Banc b;
    b.p.choisirPreset (0);
    const auto tasE = std::make_unique<PluginEditor> (b.p);
    auto& ed = *tasE;
    for (int tour = 0; tour < 2; ++tour)
        for (int i = 0; i < Contenu::nbOnglets; ++i)
        {
            ed.contenu.montrerPage (i);
            b.avancer (0.3);
            ed.contenu.tic (false);
            verifier (ed.createComponentSnapshot (ed.getLocalBounds(), true, 0.5f).isValid(), "page " + std::to_string (i));
            b.p.choisirPreset ((tour * 7 + i) % (int) usine::presets().size());
        }
    // Tout ce qui se voit se touche : un clic au milieu d'une piece arrive a cette piece
    b.p.choisirPreset (0);
    if (b.p.mouvements().liens.n == 0)
        b.p.relier (parSon (0, sCut), -1);
    std::function<void (juce::Component&, int)> cliquer = [&] (juce::Component& c, int page) {
        for (auto* x : c.getChildren())
        {
            if (! x->isVisible() || ! x->isEnabled() || x->getWidth() < 4 || dynamic_cast<juce::Label*> (x) != nullptr)
                continue;
            bool lui = false, enfants = false;
            x->getInterceptsMouseClicks (lui, enfants);
            const auto centre = x->getLocalBounds().getCentre();
            if (lui && x->hitTest (centre.x, centre.y))
            {
                auto* la = ed.contenu.getComponentAt (ed.contenu.getLocalPoint (x, centre));
                verifier (la != nullptr && (la == x || x->isParentOf (la)), "page " + std::to_string (page) + " : une piece ne recoit pas les clics, " + x->getBounds().toString().toStdString() + " " + x->getName().toStdString());
            }
            if (enfants)
                cliquer (*x, page);
        }
    };
    for (int i = 0; i < Contenu::nbOnglets; ++i)
    {
        ed.contenu.montrerPage (i);
        b.avancer (0.1);
        ed.contenu.tic (true);
        cliquer (ed.contenu, i);
    }
}

/** Ce que la relecture a trouve : chaque cas reste verifie. */
static void testRelecture()
{
    { // un projet de la 0.1 : motif et tonalite gardes, synthese au depart
        Banc b;
        juce::XmlElement x ("PARAMS");
        {
            juce::MemoryBlock m;
            b.p.getStateInformation (m);
            if (const auto y = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()))
                x = *y;
        }
        x.setAttribute ("version_etat", 1);
        for (auto* c : x.getChildIterator())
            if (c->hasTagName ("PARAM"))
                c->setAttribute ("value", c->getStringAttribute ("id") == "tonalite" ? 2.0 : 0.37);
        juce::MemoryBlock m;
        juce::AudioProcessor::copyXmlToBinary (x, m);
        b.p.setStateInformation (m.getData(), (int) m.getSize());
        verifier (juce::roundToInt (b.p.valeur (gTonalite)) == 2 && b.p.valeur (fReverb) > 0.5f && std::abs (b.p.valeur (parSon (0, sCut)) - table()[(size_t) parSon (0, sCut)].defaut) < 0.01f, "projet de la 0.1");
    }
    { // un echo de deux mesures revient plusieurs fois
        Banc b;
        b.regler (gEvolution, 0);
        b.regler (parSon (1, sOn), 0);
        b.regler (fReverb, 0);
        b.regler (fDelay, 1);
        b.regler (fDelay1, 1);
        b.regler (fDelayTemps, 22);
        b.regler (fFeedback, 0.8f);
        b.regler (fDelayDuck, 0);
        b.avancer (4);
        b.regler (lMute, 1);
        b.avancer (16);
        verifier (rms (b.avancer (8)) > -70, "echo de deux mesures");
        verifier (b.p.getTailLengthSeconds() > 20, "la queue annoncee compte le Delay");
    }
    { // Annuler : un clic sans effet n'est pas un pas, et une memoire ramene ses noms
        Banc b;
        b.t.joue = false;
        b.p.choisirPreset (0);
        b.p.rangerMemoire (0);
        const float cut = b.p.valeur (parSon (0, sCut));
        b.p.retenirGeste (parSon (0, sCut));
        b.p.poser (parSon (0, sCut), cut > 5 ? 3.0f : 8.0f);
        b.p.retenirGeste (fReverb);
        b.p.retenirGeste (gVolume);
        b.p.annuler();
        verifier (std::abs (b.p.valeur (parSon (0, sCut)) - cut) < 0.01f, "un seul Annuler");
        b.p.choisirPreset (5);
        b.p.rappelerMemoire (0);
        verifier (b.p.affiches.preset == textes::u (usine::presets()[0].nom), "la memoire ramene le nom du preset");
        b.t.joue = true;
        b.p.choisirPreset (5);
        b.avancer (1);
        b.p.rappelerMemoire (0);
        b.avancer (8); // elle tombe dans l'audio, les parametres ne le savent pas encore
        b.p.annuler();
        verifier (b.p.affiches.preset == textes::u (usine::presets()[5].nom) && b.p.motif().fam == usine::presets()[5].fam, "Annuler juste apres la chute d'une memoire");
    }
    { // la latence annoncee est celle qu'on entend, et ne change pas en jouant
        Banc b;
        const int avant = b.p.getLatencySamples();
        b.avancer (4);
        verifier (avant > 0 && b.p.getLatencySamples() == avant && b.p.latenceChaine() == avant, "latence " + std::to_string (avant) + ", en jouant " + std::to_string (b.p.latenceChaine()));
        // Un projet enregistre pendant un geste tenu s'ouvre relache
        b.regler (lMute, 1);
        juce::MemoryBlock m;
        b.p.getStateInformation (m);
        Banc c;
        c.p.setStateInformation (m.getData(), (int) m.getSize());
        c.avancer (1);
        c.p.traiterMaintenant();
        verifier (c.p.valeur (lMute) < 0.5f, "geste relache a l'ouverture");
    }
    // Note relachee : chaque source se tait vite
    for (int son = 0; son < (int) usine::sons().size(); son += 2)
    {
        Banc b;
        b.t.joue = false;
        b.p.choisirSon (0, son);
        b.regler (parSon (0, sTenue), 2);
        for (int i : { fReverb, fDelay })
            b.regler (i, 0);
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
        const auto tasV = std::make_unique<PluginProcessor::Vue>();
        auto& v = *tasV;
        b.p.lireVue (v);
        verifier (v.trajet.n == 3, "evolution dans une boucle, etapes " + std::to_string (v.trajet.n - 1));
        // Et le drop aussi
        b.regler (gEvolution, 0);
        b.regler (lMontee, 2);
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
        b.p.choisirPreset (4);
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
        const auto tasV = std::make_unique<PluginProcessor::Vue>();
        auto& v = *tasV;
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

/** Joue avec : les quatre relations contre une fausse Drum Machine, puis le lien miroir entre deux Riff. */
static void testAvec()
{
    namespace bo = droz::boson;
    bo::Lien dm;
    constexpr uint64_t moi = 0x123456789abull;
    // Ce que Riff annonce, pas par pas, quand la batterie frappe aux pas `coups`
    const auto jouer = [&dm] (Avec avec, Jeu2 rel, bool adapte, uint16_t coups, uint8_t note, bool frappe) {
        Banc b;
        b.regler (parSon (1, sOn), 0);
        b.regler (gEvolution, 0);
        b.regler (gSuivre, 0);
        b.regler (iAvec, (float) avec);
        b.regler (iRelation, (float) rel);
        b.regler (iAdapte, adapte ? 0.0f : 1.0f);
        Riff r;
        r.nb = 1;
        r.v[0].len = 16;
        for (int p : { 0, 3, 6, 10, 12 })
        {
            Note n;
            n.p = p;
            n.m[0] = 45;
            n.nbm = 1;
            n.l = 1;
            n.n = p == 0 || p == 6 ? 1 : 0; // noyau : 0 et 6
            r.v[0].notes.push (n);
        }
        b.p.editer ([&r] (Riff& x) { x = r; }, true);
        auto c = dm.teteActuelle();
        std::array<uint16_t, 3> joues {};
        for (int k = 0; k < 48; ++k)
        {
            if ((coups >> (k % 16) & 1) != 0)
            {
                bo::Evenement e;
                e.type = frappe ? bo::TypeEvenement::frappe : bo::TypeEvenement::note;
                e.source = bo::Source::drumMachine;
                e.note = note;
                e.valeur = 100;
                e.extra = (float) (moi & 0xffffff);
                e.positionNoires = k / 4.0 + 0.02;
                dm.envoyer (e);
            }
            b.avancer (0.25);
        }
        bo::Evenement e;
        while (dm.recevoir (c, e))
            if (e.type == bo::TypeEvenement::note && e.source == bo::Source::riff && e.valeur > 0)
                if (const int k = (int) std::floor (e.positionNoires * 4 + 0.1); k >= 0 && k < 48)
                    joues[(size_t) (k / 16)] = (uint16_t) (joues[(size_t) (k / 16)] | 1u << (k % 16));
        return joues;
    };
    constexpr uint16_t motif = 1 | 1 << 3 | 1 << 6 | 1 << 10 | 1 << 12, kick = 1 | 1 << 3 | 1 << 8 | 1 << 11;
    const auto rien = jouer (Avec::personne, Jeu2::evite, true, kick, 36, true);
    verifier (rien[0] == motif && rien[2] == motif, "sans lien, le motif joue tel quel, et s'annonce aux autres");
    const auto evite = jouer (Avec::kick, Jeu2::evite, true, kick, 36, true);
    verifier (evite[0] == motif, "la premiere mesure ecoute");
    verifier ((evite[1] & kick) == 0 && (evite[1] & 1 << 1) != 0 && (evite[1] & 1 << 6) != 0, "Evite : rien sur le kick, et le noyau passe juste apres");
    verifier (evite[1] == evite[2], "et la boucle reste la meme");
    const auto uni = jouer (Avec::kick, Jeu2::unisson, true, kick, 36, true);
    verifier ((uni[1] & kick) == kick && (uni[1] & motif) == motif, "Unisson : elle frappe avec, sans rien perdre");
    const auto rep = jouer (Avec::kick, Jeu2::reponse, true, kick, 36, true);
    verifier ((rep[1] & kick) == 0 && rep[1] != evite[1], "Reponse : jamais dessus, et des notes juste apres");
    const auto suit = jouer (Avec::kick, Jeu2::suit, true, kick, 36, true);
    verifier ((suit[1] & (1 | 1 << 6)) == (1 | 1 << 6), "Suit : le noyau reste");
    verifier (jouer (Avec::kick, Jeu2::evite, false, kick, 36, true)[1] == motif, "si c'est l'autre qui s'adapte, rien ne change ici");
    verifier (jouer (Avec::snare, Jeu2::evite, true, kick, 36, true)[1] == motif, "la snare n'est pas le kick");
    verifier (jouer (Avec::percs, Jeu2::evite, true, kick, 60, false)[1] == evite[1] && jouer (Avec::percs, Jeu2::evite, true, kick, 42, false)[1] == motif, "les percs, pas les hats");
    verifier (jouer (Avec::batterie, Jeu2::evite, true, kick, 42, false)[1] == evite[1], "toute la batterie");

    // Le miroir : regle d'un cote, il se regle de l'autre
    Banc a, b;
    a.p.nommerPiste ("Piste A");
    b.p.nommerPiste ("Piste B");
    const auto tourner = [&] {
        for (int i = 0; i < 3; ++i)
        {
            a.avancer (2.2); // la presence part une fois par seconde
            b.avancer (2.2);
            for (int k = 0; k < 31; ++k)
            {
                a.p.traiterMaintenant();
                b.p.traiterMaintenant();
            }
        }
    };
    tourner();
    bool vu = false;
    for (const auto& x : a.p.synthes())
        vu |= x.nom == "Piste B";
    verifier (vu, "A voit la piste B");
    a.regler (iRelation, (float) Jeu2::evite);
    a.p.jouerAvec (0, Avec::synthe, "Piste B");
    tourner();
    const auto lu = [] (Banc& x, int i) { return juce::roundToInt (x.p.valeur (i)); };
    verifier (lu (b, iAvec) == (int) Avec::synthe && b.p.nomAvec (0) == "Piste A" && lu (b, iRelation) == (int) Jeu2::evite, "B affiche le lien");
    verifier (lu (a, iAdapte) == 0 && lu (b, iAdapte) == 1, "un seul des deux s'adapte");
    b.regler (iRelation, (float) Jeu2::reponse);
    b.regler (iAdapte, 0);
    tourner();
    verifier (lu (a, iRelation) == (int) Jeu2::reponse && lu (a, iAdapte) == 1, "regle en face, il revient ici");
    a.regler (iRelation, (float) Jeu2::suit);
    tourner();
    verifier (lu (b, iRelation) == (int) Jeu2::suit && lu (b, iAdapte) == 0, "et encore dans l'autre sens");
    juce::MemoryBlock m;
    a.p.getStateInformation (m);
    b.p.jouerAvec (0, Avec::personne);
    tourner();
    verifier (lu (a, iAvec) == 0 && lu (b, iAvec) == 0, "retire d'un cote, retire des deux");
    a.p.setStateInformation (m.getData(), (int) m.getSize());
    tourner();
    verifier (lu (a, iAvec) == (int) Avec::synthe && a.p.nomAvec (0) == "Piste B", "le projet rend le lien");
    a.regler (iRelation, (float) Jeu2::evite);
    tourner();
    verifier (lu (b, iRelation) == (int) Jeu2::evite, "et les reglages repartent apres un etat recharge");

    // La piste d'en face change de nom : le lien reste
    b.p.nommerPiste ("Piste C");
    tourner();
    verifier (a.p.nomAvec (0) == "Piste C", "le nouveau nom s'affiche");
    b.regler (iRelation, (float) Jeu2::unisson);
    tourner();
    verifier (lu (a, iRelation) == (int) Jeu2::unisson, "le lien survit au changement de nom");
    a.p.jouerAvec (0, Avec::personne);
    tourner();

    // La sequence 2 : c'est elle que l'autre regle
    a.p.jouerAvec (1, Avec::synthe, "Piste C");
    tourner();
    b.regler (iRelation, (float) Jeu2::reponse);
    tourner();
    verifier (lu (a, iAvec) == 0 && lu (a, iAvec + 1) == (int) Avec::synthe && lu (a, iRelation + 1) == (int) Jeu2::reponse, "la sequence 2 garde son lien " + std::to_string (lu (a, iAvec)) + std::to_string (lu (a, iAvec + 1)) + std::to_string (lu (a, iRelation + 1)) + " " + std::to_string (lu (b, iAvec)) + std::to_string (lu (b, iAvec + 1)) + std::to_string (lu (b, iRelation)));

    // Un troisieme prend la place : l'ancien l'apprend
    Banc c;
    c.p.nommerPiste ("Piste D");
    const auto tous = [&] {
        for (int i = 0; i < 3; ++i)
        {
            c.avancer (2.2);
            tourner();
            for (int k = 0; k < 31; ++k)
                c.p.traiterMaintenant();
        }
    };
    tous();
    b.p.jouerAvec (0, Avec::synthe, "Piste D");
    tous();
    verifier (lu (a, iAvec + 1) == 0 && lu (c, iAvec) == (int) Avec::synthe, "l'ancien partenaire est prevenu");
    a.p.jouerAvec (0, Avec::synthe, "Piste D");
    tous();
    verifier (lu (b, iAvec) == (int) Avec::synthe && lu (c, iAvec + 1) == (int) Avec::synthe, "une seconde demande prend la sequence libre");
    a.p.jouerAvec (1, Avec::synthe, "Piste D"); // les deux sont prises : la premiere change de partenaire
    tous();
    verifier (lu (b, iAvec) == 0 && lu (a, iAvec + 1) == (int) Avec::synthe && c.p.nomAvec (0) == "Piste A", "l'ancien est prevenu aussi quand c'est l'autre qui choisit");

    // Une boucle de deux mesures : un coup deplace ne laisse pas l'ancien derriere lui
    Voisins w;
    const auto coup = [] (double noires) {
        droz::boson::Evenement e;
        e.type = droz::boson::TypeEvenement::frappe;
        e.source = droz::boson::Source::drumMachine;
        e.note = 36;
        e.valeur = 100;
        e.positionNoires = noires;
        return e;
    };
    for (int tour = 0; tour < 4; ++tour)
        for (int b2 = 0; b2 < 2; ++b2)
        {
            w.debutDeBloc();
            if (tour == 0)
                w.entendre (coup (b2 * 4), 1, 0);
            w.mesure (b2);
            w.debutDeBloc();
            if (tour > 0)
                w.entendre (coup (b2 * 4 + 2), 1, 0);
        }
    verifier (w.masque (0, Avec::kick) == 1 << 8, "le coup deplace remplace l'ancien");
}

/** Le clavier en accords : une touche relachee s'eteint, les autres tiennent. Et une attaque lente le reste a chaque note. */
static void testTouches()
{
    Voix v;
    v.preparer (48000, 1);
    Son s;
    s.source = Source::analog;
    s.poly = true;
    s.tient = 1;
    s.relache = 0.05f;
    v.regler (s);
    std::vector<float> L (512), R (512);
    const auto rms = [&] (double secondes) {
        double e = 0;
        int n = 0;
        for (; n < secondes * 48000; n += 512)
        {
            std::fill (L.begin(), L.end(), 0.0f);
            std::fill (R.begin(), R.end(), 0.0f);
            v.rendre (L.data(), R.data(), 512);
            e = 0;
            for (const float x : L)
                e += x * x;
        }
        return std::sqrt (e / 512);
    };
    const int grave = 48, aigu = 69;
    v.jouer (&grave, 1, 0.6f, false, 60, false);
    rms (0.5);
    v.jouer (&aigu, 1, 0.6f, false, 60, false);
    rms (0.5);
    v.relacher (grave);
    rms (0.6);
    verifier (rms (0.1) > 1.0e-3, "l'autre touche tient");
    v.relacher (aigu);
    rms (0.6);
    const double reste = rms (0.1);
    verifier (reste < 1.0e-4, "chaque touche relachee s'eteint " + std::to_string (reste));
}

/** 0.3 : enveloppe, interrupteurs, reglages en plus des effets, des qui restent dans le type de son. */
static void testSon()
{
    const auto dB = [] (float x) { return juce::Decibels::gainToDecibels (x, -120.0f); };
    // Une seule note longue de 4 temps, toutes les 8 noires
    const auto note = [] (Banc& b, int source) {
        b.regler (parSon (1, sOn), 0);
        b.regler (gEvolution, 0);
        Riff r;
        r.nb = 1;
        r.v[0].len = 32;
        Note n;
        n.p = 0;
        n.m[0] = 57;
        n.nbm = 1;
        n.l = 16;
        r.v[0].notes.push (n);
        b.p.editer ([&r] (Riff& x) { x = r; }, true);
        b.p.choisirEffets (0);
        for (int i : { fConv, fLarge, fLofi, fDelay, fReverb, fLimiter })
            b.regler (i, 0);
        b.regler (parSon (0, sSource), (float) source);
        b.regler (parSon (0, sPoly), 0);
        b.regler (parSon (0, sCompOn), 0);
        b.regler (parSon (0, sTenue), 0.1f);
        b.regler (parSon (0, sEnv), 0);
        b.regler (parSon (0, sAttaqueA), 0.001f);
        b.regler (parSon (0, sRelache), 0.05f);
        b.regler (parSon (0, sSustain), 0.5f);
        b.t.joue = false;
        b.avancer (8);
        b.t.ppq = 0;
        b.t.joue = true;
    };
    const auto niveau = [&dB] (const juce::AudioBuffer<float>& x, double de, double a) {
        const int i = (int) (de * 48000), n = (int) ((a - de) * 48000);
        return dB (x.getRMSLevel (0, i, n));
    };
    for (int src : { 0, 1, 2 })
    {
        const double k = src == 1 ? 2 : 1;
        Banc b;
        note (b, src);
        const auto x = b.avancer (8); // Decay 0,1 s tient la moitie de la note : 1 s
        const float tenu1 = niveau (x, 0.5 * k, 0.65 * k), tenu2 = niveau (x, 0.8 * k, 0.95 * k), fin = niveau (x, 1.6 * k, 2 * k);
        verifier (tenu1 > -50 && std::abs (tenu1 - tenu2) < 1.5f, "Sustain : la note tient, source " + std::to_string (src));
        verifier (fin < tenu1 - 40, "Release court : elle s'arrete, source " + std::to_string (src) + " " + std::to_string (fin));
        note (b, src);
        b.regler (parSon (0, sSustain), 0);
        const auto y = b.avancer (8);
        verifier (niveau (y, 0.7 * k, 0.95 * k) < tenu1 - 25, "Sustain a zero : elle retombe, source " + std::to_string (src) + " " + std::to_string (niveau (y, 0.7 * k, 0.95 * k)) + " " + std::to_string (tenu1));
        note (b, src);
        b.regler (parSon (0, sAttaqueA), 0.5f);
        b.regler (parSon (0, sSustain), 1);
        const auto z = b.avancer (8);
        verifier (niveau (z, 0.02, 0.08) < niveau (z, 0.7 * k, 0.95 * k) - 8, "Attack : elle monte, source " + std::to_string (src));
        note (b, src);
        b.regler (parSon (0, sSustain), 1);
        b.regler (parSon (0, sRelache), 1.5f);
        const auto w = b.avancer (8);
        verifier (niveau (w, 1.2 * k, 1.4 * k) > niveau (w, 0.7 * k, 0.95 * k) - 20 && niveau (w, 3 + 0.7 * (k - 1), 3.2 + 0.7 * (k - 1)) < niveau (w, 1.2 * k, 1.4 * k) - 10, "Release long : elle s'eteint doucement, source " + std::to_string (src));
    }
    // Les interrupteurs : eteint, le bloc ne change plus rien
    {
        const auto difference = [&note] (int inter, int reglage, float v) {
            std::array<juce::AudioBuffer<float>, 2> x;
            for (int k = 0; k < 2; ++k)
            {
                Banc b;
                note (b, 0);
                b.regler (parSon (0, sCut), 5);
                b.regler (parSon (0, inter), 0);
                if (k == 1)
                    b.regler (parSon (0, reglage), v);
                x[(size_t) k] = b.avancer (4);
            }
            float d = 0;
            for (int i = 0; i < x[0].getNumSamples(); ++i)
                d = std::max (d, std::abs (x[0].getSample (0, i) - x[1].getSample (0, i)));
            return d;
        };
        verifier (difference (sFiltreOn, sCut, 2) < 1.0e-4f, "filtre eteint : Cutoff ne change rien");
        verifier (difference (sSatOn, sDrive, 1) < 1.0e-4f, "saturation eteinte : Drive ne change rien");
        verifier (difference (sCompOn, sForce, 1) < 1.0e-4f, "compression eteinte : elle ne change rien");
    }
    // Chaque reglage de plus s'entend, et aux deux bouts rien ne deborde
    {
        struct Cas { int effet, type, valeur, param; float de, a; };
        const std::vector<Cas> cas {
            { fConv, fConvType, 2, fConvDecay, 0, 1 }, { fConv, fConvType, 2, fConvAvance, 0, 120 }, { fConv, fConvType, 2, fConvBas, 20, 1000 }, { fConv, fConvType, 2, fConvLargeur, 0, 1.6f },
            { fReverb, fRevType, 0, fAigu, 2000, 20000 }, { fReverb, fRevType, 0, fDiffusion, 0, 1 }, { fReverb, fRevType, 0, fGrave, 0.5f, 2 }, { fReverb, fRevType, 0, fPremieres, -60, 0 },
            { fReverb, fRevType, 0, fNageVite, 0.05f, 3 }, { fReverb, fRevType, 0, fDuckFin, 50, 2000 },
            { fLimiter, fLimType, 1, fOttTemps, 0, 1 }, { fLimiter, fLimType, 1, fOttStyle, 0, 1 }, { fLimiter, fLimType, 1, fOttEntree, -18, 18 },
            { fLimiter, fLimType, 1, fOttGrave, -12, 12 }, { fLimiter, fLimType, 1, fOttMedium, -12, 12 }, { fLimiter, fLimType, 1, fOttAigu, -12, 12 },
            { fLarge, fLargeType, 3, fVitesse, 0, 1 }, { fLarge, fLargeType, 3, fLargeur, 0, 1 } };
        for (const auto& c : cas)
        {
            std::array<juce::AudioBuffer<float>, 2> x;
            for (int k = 0; k < 2; ++k)
            {
                Banc b;
                note (b, 0);
                b.regler (c.effet, 1);
                b.regler (c.type, (float) c.valeur);
                for (int i : { fReverb1, fNage, fRevDuck, fConvMix, fLargeMix })
                    b.regler (i, 1);
                b.regler (fPousse, 0.8f);
                b.regler (c.param, k == 0 ? c.de : c.a);
                x[(size_t) k] = b.avancer (8);
            }
            double d = 0, e = 0;
            for (int v = 0; v < 2; ++v)
                for (int i = 0; i < x[0].getNumSamples(); ++i)
                {
                    const double p = x[0].getSample (v, i), q = x[1].getSample (v, i);
                    d += (p - q) * (p - q);
                    e += p * p + q * q;
                }
            const auto nom = table()[(size_t) c.param].nom.toStdString();
            verifier (std::sqrt (d / (e + 1.0e-12)) > 0.02, "s'entend : " + nom + " " + std::to_string (std::sqrt (d / (e + 1.0e-12))));
            verifier (x[0].getMagnitude (0, x[0].getNumSamples()) <= 1 && x[1].getMagnitude (0, x[1].getNumSamples()) <= 1, "ne deborde pas : " + nom);
        }
    }
    // Les des
    Banc b;
    for (int k = 0; k < (int) usine::sons().size(); ++k)
    {
        b.p.choisirSon (0, k);
        const auto lus = [&b] { std::vector<float> v; for (int i = 0; i < nbPar; ++i) v.push_back (b.p.valeur (i)); return v; };
        const auto avant = lus();
        b.p.varierReglages (0);
        const auto x = lus();
        int bouge = 0;
        bool type = true;
        for (int i = sSource; i < finParSon; ++i)
            if (duSon (i))
            {
                const auto j = (size_t) parSon (0, i);
                const auto& d = table()[j];
                const bool pareil = std::abs (d.versPart (avant[j]) - d.versPart (x[j])) < 1.0e-5f;
                type &= d.continu() || pareil;
                bouge += ! pareil;
            }
        verifier (type && bouge > 5, "Reglages seuls : meme type de son, autres valeurs, " + std::string (usine::sons()[(size_t) k].nom));
    }
    b.p.choisirPreset (3);
    verifier (b.p.affiches.preset.isNotEmpty(), "un preset a un nom");
    b.p.varierSon (0);
    verifier (b.p.affiches.preset.isEmpty() && b.p.affiches.son[0] == "Son au hasard", "apres un tirage, plus de nom de preset");
    b.p.annuler();
    verifier (b.p.affiches.preset.isNotEmpty(), "Annuler rend aussi le nom");
}

static Valeurs valeursDe (PluginProcessor& p)
{
    Valeurs v {};
    for (int i = 0; i < nbPar; ++i)
        v[(size_t) i] = p.valeur (i);
    return v;
}

/** 0.4 : Seq. 1 seule, Dry/Wet, Bypass, Delta, sorties separees, dessins a glisser, Suppr, Generer partout, charge. */
static void testRetours4()
{
    // Un nouveau motif pour la 1 : la 2 reste note pour note
    for (int i = 0; i < (int) usine::presets().size(); ++i)
    {
        Banc b;
        b.p.choisirPreset (i);
        for (int k = 0; k < 20; ++k)
        {
            Riff x = b.p.motif();
            b.p.reecrirePremiere();
            Riff y = b.p.motif();
            algos::propre (x);
            algos::propre (y);
            verifier (texte (x) != texte (y) && y.v[0].notes.n > 0, "Seq. 1 seule : chaque clic change la 1, preset " + std::to_string (i));
            x.v[0] = y.v[0] = {};
            verifier (texte (x) == texte (y) && x.nb == y.nb && x.fam == y.fam, "et la 2 ne bouge pas");
        }
    }
    // Varier la source : ni le type ni l'instrument ne changent, et rien hors de la source
    for (int s = 0; s < 5; ++s)
    {
        Banc b;
        b.regler (parSon (0, sSource), (float) s);
        const auto avant = valeursDe (b.p);
        b.p.varierBloc (0, PluginProcessor::bSource);
        const auto apres = valeursDe (b.p);
        int autres = 0, dedans = 0;
        for (int i = 0; i < nbPar; ++i)
            if (std::abs (avant[(size_t) i] - apres[(size_t) i]) > 1.0e-4f)
            {
                const auto q = placeSon (i);
                const bool source = q.seq == 0 && ((q.p > sSource && q.p <= sTube && table()[(size_t) i].continu()) || q.p == sGlide);
                (source ? dedans : autres)++;
            }
        verifier (autres == 0 && dedans > 0, "varier la source " + std::to_string (s) + " : " + std::to_string (dedans) + " dedans, " + std::to_string (autres) + " ailleurs");
    }
    // Le moteur d'effets seul : sec, contourne, delta, sorties a part
    {
        constexpr int n = 256;
        using Pistes = std::array<std::vector<float>, 8>; // les quatre entrees, la principale, puis la gauche de chaque sortie
        const auto rendre = [] (const std::function<void (Effets&, ReglagesEffets&, int)>& regle, int blocs, Pistes& s) {
            const auto fx = std::make_unique<Effets>();
            fx->preparer (48000, n);
            std::array<std::vector<float>, 4> e;
            for (auto& x : e)
                x.resize (n);
            for (auto& x : s)
                x.clear();
            std::vector<float> L (n), R (n);
            for (int k = 0; k < blocs; ++k)
            {
                ReglagesEffets r;
                r.conv = r.large = r.lofi = r.delay = r.reverb = r.limiter = true;
                regle (*fx, r, k);
                for (int i = 0; i < n; ++i)
                {
                    const double t = (k * n + i) / 48000.0;
                    e[0][(size_t) i] = e[1][(size_t) i] = (float) (0.3 * std::sin (6.2831853 * 220 * t));
                    e[2][(size_t) i] = e[3][(size_t) i] = (float) (0.2 * std::sin (6.2831853 * 331 * t));
                }
                for (size_t c = 0; c < 4; ++c)
                    s[c].insert (s[c].end(), e[c].begin(), e[c].end());
                float* a[2] = { e[0].data(), e[1].data() };
                float* b[2] = { e[2].data(), e[3].data() };
                fx->traiter (a, b, L.data(), R.data(), n, r, 120);
                s[4].insert (s[4].end(), L.begin(), L.end());
                s[5].insert (s[5].end(), R.begin(), R.end());
                for (int q = 0; q < 2; ++q)
                    s[(size_t) (6 + q)].insert (s[(size_t) (6 + q)].end(), fx->part (q, 0), fx->part (q, 0) + n);
            }
        };
        const auto ecart = [] (const std::vector<float>& x, const std::function<float (size_t)>& f, size_t de) {
            float m = 0;
            for (size_t i = de; i < x.size(); ++i)
                m = std::max (m, std::abs (x[i] - f (i)));
            return m;
        };
        const auto somme2 = [] (const Pistes& s) {
            auto x = s[0];
            for (size_t i = 0; i < x.size(); ++i)
                x[i] += s[2][i];
            return x;
        };
        Pistes plein, sec, delta, contourne, part, tout;
        const size_t fin = 120 * n;
        rendre ([] (Effets&, ReglagesEffets&, int) {}, 200, plein);
        rendre ([] (Effets&, ReglagesEffets& r, int) { r.dosage = 0; }, 200, sec);
        rendre ([] (Effets&, ReglagesEffets& r, int) { r.delta = true; }, 200, delta);
        rendre ([] (Effets&, ReglagesEffets& r, int k) { r.bypass = k >= 60; r.delta = k >= 60; }, 200, contourne);
        const auto somme = [&] (size_t i) { return sec[0][i] + sec[2][i]; };
        verifier (ecart (plein[4], somme, fin) > 0.02f, "les effets s'entendent");
        verifier (ecart (sec[4], somme, fin) < 1.0e-4f, "Dry/Wet a 0 : le son sec");
        verifier (ecart (delta[4], [&] (size_t i) { return plein[4][i] - somme (i); }, fin) < 1.0e-4f, "Delta : le traite moins le sec");
        verifier (ecart (contourne[4], somme, fin) < 1.0e-6f, "Bypass : le son sec exact, meme avec Delta");
        const auto saut = [] (const std::vector<float>& x, size_t de, size_t a) {
            float m = 0;
            for (size_t i = de; i < a; ++i)
                m = std::max (m, std::abs (x[i] - x[i - 1]));
            return m;
        };
        verifier (saut (contourne[4], 55 * n, 90 * n) < 1.3f * std::max (saut (plein[4], 20 * n, 200 * n), saut (sec[4], 20 * n, 200 * n)), "Bypass entre sans claquer");
        rendre ([] (Effets& f, ReglagesEffets& r, int) { f.separer (0, true); f.separer (1, true); r.conv = r.large = r.lofi = r.delay = r.reverb = r.limiter = false; }, 60, part);
        verifier (ecart (part[4], [] (size_t) { return 0.0f; }, 0) < 1.0e-6f, "les deux a part, sans envoi : la principale se tait");
        verifier (ecart (part[6], [&] (size_t i) { return part[0][i]; }, 0) < 1.0e-6f && ecart (part[7], [&] (size_t i) { return part[2][i]; }, 0) < 1.0e-6f, "chaque son dans sa sortie");
        rendre ([] (Effets& f, ReglagesEffets& r, int k) { f.separer (0, k >= 60); r.conv = r.large = r.lofi = r.delay = r.reverb = r.limiter = false; }, 120, part);
        for (size_t c : { (size_t) 4, (size_t) 6 })
            verifier (saut (part[c], 50 * n, 90 * n) < 1.1f * saut (somme2 (part), 1, 50 * n), "la sortie separee s'ouvre sans claquer");
        rendre ([] (Effets&, ReglagesEffets& r, int k) { r.dosage = 0; r.delta = k < 60; r.bypass = k >= 60; }, 120, part);
        verifier (saut (part[4], 50 * n, 90 * n) < 1.1f * saut (somme2 (part), 1, 50 * n), "Bypass depuis Delta muet non plus");
        rendre ([] (Effets&, ReglagesEffets& r, int) { r.delta = true; r.dosage = 0; }, 4, part);
        verifier (ecart (part[4], [] (size_t) { return 0.0f; }, 0) < 1.0e-6f, "Delta des la premiere note");
        rendre ([] (Effets&, ReglagesEffets& r, int) { r.limiter = false; }, 120, tout);
        rendre ([] (Effets& f, ReglagesEffets& r, int) { f.separer (0, true); r.limiter = false; }, 120, part);
        verifier (ecart (part[4], [&] (size_t i) { return tout[4][i] - part[6][i]; }, 0) < 1.0e-4f, "principale + sortie 1 = tout");
        rendre ([] (Effets& f, ReglagesEffets& r, int) { f.separer (0, true); r.bypass = true; }, 120, part);
        verifier (ecart (part[6], [&] (size_t i) { return part[0][i]; }, 60 * n) < 1.0e-6f, "Bypass vaut aussi pour la sortie separee");
    }
    // Les sorties, par l'hote
    {
        Banc b;
        b.p.choisirPreset (0);
        auto l = b.p.getBusesLayout();
        verifier (l.outputBuses.size() == 3 && ! b.p.sortieActive (0), "trois sorties, les deux separees eteintes au depart");
        b.regler (iSortie, 1);
        b.regler (iSortie + 1, 1);
        verifier (rms (b.avancer (8)) > -50, "sortie absente de l'hote : le son reste dans la principale");
        b.p.releaseResources();
        l.outputBuses.getReference (1) = l.outputBuses.getReference (2) = juce::AudioChannelSet::stereo();
        verifier (b.p.setBusesLayout (l) && b.p.sortieActive (0) && b.p.sortieActive (1), "les deux sorties s'allument");
        b.p.prepareToPlay (b.sr, b.bloc);
        const auto jouer = [&b] {
            std::array<double, 3> e {};
            juce::AudioBuffer<float> x (6, 512);
            for (int k = 0; k < 400; ++k)
            {
                juce::MidiBuffer midi;
                b.p.processBlock (x, midi);
                b.t.ppq += 512 * 2 / 48000.0;
                for (int c = 0; c < 6; ++c)
                    e[(size_t) (c / 2)] += x.getMagnitude (c, 0, 512);
            }
            return e;
        };
        for (int f : { fReverb, fDelay, fLimiter })
            b.regler (f, 0);
        jouer();
        auto e = jouer();
        verifier (e[0] < 1.0e-2 && e[1] > 1 && e[2] > 1, "chacun chez soi " + std::to_string (e[0]));
        b.regler (iSortie, 0);
        b.regler (iSortie + 1, 0);
        jouer();
        e = jouer();
        verifier (e[0] > 1 && e[1] < 1.0e-9 && e[2] < 1.0e-9, "sans le bouton, tout reste dans la principale");
        verifier (b.p.chargeActuelle() > 0, "la charge se mesure");
        for (int i : { (int) iSortie, (int) fBypass, (int) fDelta })
            b.regler (i, 1);
        b.p.choisirPreset (3);
        verifier (b.p.valeur (iSortie) > 0.5f && b.p.valeur (fBypass) > 0.5f && b.p.valeur (fDelta) > 0.5f, "un preset laisse les sorties, Bypass et Delta");
    }
    // Les dessins : chaque point se glisse, et ne bouge que ses reglages
    {
        Banc b;
        b.p.choisirPreset (0);
        const auto tas = std::make_unique<PluginEditor> (b.p);
        auto& ed = *tas;
        const auto source = juce::Desktop::getInstance().getMainMouseSource();
        const auto geste = [&] (Ecran& e, juce::Point<float> de, juce::Point<float> a) {
            const auto ev = [&] (juce::Point<float> ou) { return juce::MouseEvent (source, ou, juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, &e, &e, juce::Time::getCurrentTime(), de, juce::Time::getCurrentTime(), 1, true); };
            e.mouseDown (ev (de));
            e.mouseDrag (ev (a));
            e.mouseUp (ev (a));
        };
        struct Gestes final : juce::AudioProcessorParameter::Listener
        {
            int ouverts = 0, doubles = 0;
            void parameterValueChanged (int, float) override {}
            void parameterGestureChanged (int, bool debut) override
            {
                ouverts += debut ? 1 : -1;
                doubles += ouverts < 0 || ouverts > 2;
            }
        } gestes;
        for (auto* p : b.p.getParameters())
            p->addListener (&gestes);
        std::vector<Ecran*> ecrans;
        std::function<void (juce::Component&)> chercher = [&] (juce::Component& c) {
            for (auto* x : c.getChildren())
            {
                if (auto* e = dynamic_cast<Ecran*> (x))
                    ecrans.push_back (e);
                chercher (*x);
            }
        };
        chercher (ed.contenu);
        verifier (ecrans.size() == 20, "vingt dessins");
        for (const float type : { 0.0f, 1.0f })
        {
            b.regler (fLimType, type);
            for (auto* e : ecrans)
                for (int k = 0; k < e->combien() && e->getWidth() > 60; ++k)
                {
                    const auto de = e->place (k);
                    const auto avant = valeursDe (b.p);
                    geste (*e, de, de + juce::Point<float> (de.x > (float) e->getWidth() / 2 ? -30.0f : 30.0f, de.y > (float) e->getHeight() / 2 ? -25.0f : 25.0f));
                    const auto apres = valeursDe (b.p);
                    int n = 0;
                    for (int i = 0; i < nbPar; ++i)
                        n += std::abs (avant[(size_t) i] - apres[(size_t) i]) > 1.0e-6f && ! table()[(size_t) i].bascule;
                    verifier (n >= 1 && n <= 2, "dessin " + std::to_string (e->lequel()) + ", point " + std::to_string (k) + " : " + std::to_string (n) + " reglages bougent");
                    b.p.annuler();
                    const auto retour = valeursDe (b.p);
                    float pire = 0;
                    for (size_t i = 0; i < (size_t) nbPar; ++i)
                        pire = std::max (pire, std::abs (retour[i] - avant[i]) / std::max (1.0f, std::abs (avant[i])));
                    verifier (pire < 1.0e-4f, "et Annuler le ramene");
                }
        }
        // Suppr : la courbe choisie s'en va, Annuler la ramene
        b.p.relier (parSon (0, sDrive), -1);
        ed.contenu.montrerPage (Contenu::oCourbes);
        const auto avant = ecrire (b.p.mouvements());
        const auto combien = [&b] {
            int n = 0;
            const auto m = b.p.mouvements();
            for (const auto& c : m.c)
                n += c.on;
            return n;
        };
        const int n = combien();
        const juce::KeyPress suppr (juce::KeyPress::deleteKey);
        verifier (ed.contenu.keyPressed (suppr) && n > 0 && combien() == n - 1, "Suppr enleve une courbe");
        b.p.annuler();
        verifier (ecrire (b.p.mouvements()) == avant, "Annuler la ramene");
        ed.contenu.tic (true);
        for (int k = 0; k < 10; ++k)
            ed.contenu.keyPressed (suppr);
        verifier (gestes.ouverts == 0 && gestes.doubles == 0, "chaque geste ouvert se ferme");
        for (auto* p : b.p.getParameters())
            p->removeListener (&gestes);
        verifier (combien() == 0, "jusqu'a la derniere");
    }
    // Generer : partout, sur ce qui s'entend, effets compris
    {
        std::array<int, 4> ou {}; // source, filtre, le reste du son, effets
        int muets = 0;
        for (int i = 0; i < (int) usine::presets().size(); ++i)
        {
            Banc b;
            for (int k = 0; k < 12; ++k)
            {
                b.p.choisirPreset (i);
                int c = -1;
                b.p.genererCourbe (c);
                const auto m = b.p.mouvements();
                if (c < 0)
                    continue;
                const int p = m.liens[m.liens.n - 1].param;
                const auto q = placeSon (p);
                ou[q.seq < 0 ? 3 : q.p > sSource && q.p <= sTube ? 0 : q.p == sCut || q.p == sRes || q.p == sEnv || q.p == sDec ? 1 : 2]++;
                const auto eteint = [&b] (int inter) { return b.p.valeur (inter) < 0.5f; };
                const auto dans = [p] (int de, int a) { return p >= de && p < a; };
                muets += ((dans (fConv, fLarge) || p == fConvDecay) && eteint (fConv)) || (dans (fLarge, fLofi) && eteint (fLarge)) || (dans (fLofi, fDelay) && eteint (fLofi)) || (dans (fDelay, fReverb) && eteint (fDelay))
                         || ((dans (fReverb, fLimiter) || p == fAigu) && eteint (fReverb)) || (q.seq >= 0 && (q.p == sDrive || q.p == sChaud) && eteint (parSon (q.seq, sSatOn)))
                         || (q.seq >= 0 && ((q.p > sEq1 && q.p <= sEq1Haut) || (q.p > sEq2 && q.p <= sEq2Haut)) && std::abs (b.p.valeur (p + 1)) <= 1)
                         || ((p == fConvTon || p == fConvDecay) && b.p.valeur (fConvMix) < 0.02f);
            }
        }
        const int total = ou[0] + ou[1] + ou[2] + ou[3];
        std::printf ("Generer : source %d, filtre %d, reste du son %d, effets %d\n", ou[0], ou[1], ou[2], ou[3]);
        verifier (muets == 0, "jamais sur un effet eteint");
        for (int k : ou)
            verifier (k * 100 > total * 10, "chaque endroit a sa part");
        int avec = 0; // jusqu'a huit de suite, tirees au hasard : le plus souvent, les effets en ont
        for (int essai = 0; essai < 100; ++essai)
        {
            Banc b;
            b.p.choisirPreset (0);
            for (int c = 0; c >= 0;)
                b.p.genererCourbe (c);
            int effets = 0;
            const auto m = b.p.mouvements();
            for (const auto& l : m.liens)
                effets += ! estCourbe (l.param) && placeSon (l.param).seq < 0;
            avec += effets > 0;
        }
        std::printf ("Huit courbes : %d fois sur 100 avec les effets\n", avec);
        verifier (avec >= 70, "huit courbes : les effets en ont");
    }
}

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0); // si un test plante, ce qui precede reste lisible
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String quoi = argc > 1 ? argv[1] : "";
    const auto dossier = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : ".");
    if (quoi == "rendus")
    {
        dossier.createDirectory();
        for (int i = 0; i < (int) usine::presets().size(); ++i)
        {
            Banc b;
            b.p.choisirPreset (i);
            const auto x = b.avancer (32);
            ecrireWav (dossier.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + "-" + juce::File::createLegalFileName (juce::String::fromUTF8 (usine::presets()[(size_t) i].nom)) + ".wav"), x, 48000);
        }
        return 0;
    }
    if (quoi == "niveaux") // meme motif pour tous les sons, puis chaque preset
    {
        for (int i = 0; i < (int) usine::sons().size(); ++i)
        {
            Banc b;
            b.regler (gEvolution, 0);
            b.regler (parSon (1, sOn), 0);
            b.regler (fReverb, 0);
            b.p.choisirSon (0, i);
            b.avancer (4);
            const auto x = b.avancer (8);
            std::printf ("son|%s|%.1f|%.1f|%.1f\n", usine::sons()[(size_t) i].nom, sonie (x, b.sr), (double) juce::Decibels::gainToDecibels (x.getMagnitude (0, x.getNumSamples())), (double) b.p.valeur (parSon (0, sNiveau)));
        }
        for (int i = 0; i < (int) usine::presets().size(); ++i)
        {
            Banc b;
            b.p.choisirPreset (i);
            b.avancer (4);
            const auto x = b.avancer (32);
            int haut = 0;
            for (int e = 0; e < x.getNumSamples(); ++e)
                haut += std::abs (x.getSample (0, e)) > 0.8f;
            std::printf ("preset|%s|%.1f|%.1f|%.2f %% en securite\n", usine::presets()[(size_t) i].nom, sonie (x, b.sr), (double) juce::Decibels::gainToDecibels (x.getMagnitude (0, x.getNumSamples())), 100.0 * haut / x.getNumSamples());
        }
        return 0;
    }
    if (quoi == "mesures") // `mesures <cas> <temps>` : un seul cas, pour un profileur
    {
        const int seul = argc > 2 ? std::atoi (argv[2]) : -1, temps = argc > 3 ? std::atoi (argv[3]) : 40;
        for (int cas = seul < 0 ? 0 : seul; cas < (seul < 0 ? 4 : seul + 1); ++cas)
        {
            Banc b (48000, 128);
            b.regler (gEvolution, 0);
            for (int i : { fConv, fLarge, fLofi, fDelay, fReverb, fLimiter })
                b.regler (i, cas == 3 ? 1.0f : 0.0f);
            if (cas == 0)
                b.regler (parSon (0, sOn), 0);
            if (cas <= 1)
                b.regler (parSon (1, sOn), 0);
            b.avancer (4);
            const auto t0 = std::chrono::steady_clock::now();
            b.avancer (temps);
            const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            static const char* n[] = { "tout eteint", "un son", "deux sons", "deux sons, tous les effets" };
            std::printf ("%-28s %5.2f %% d'un coeur\n", n[cas], 100 * s / (temps * 0.5));
        }
        for (const double sr : { 48000.0, 192000.0 }) // le plus long bloc autour de l'entree en Bypass, qui vide les effets
        {
            Banc b (sr, 64);
            for (int i : { fConv, fLarge, fLofi, fDelay, fReverb, fLimiter })
                b.regler (i, 1);
            b.avancer (4);
            std::array<double, 2> pire {};
            for (int k = 0; k < 2; ++k)
            {
                b.regler (fBypass, (float) k);
                for (int i = 0; i < (int) (0.5 * sr / 64); ++i)
                {
                    const auto t0 = std::chrono::steady_clock::now();
                    b.avancer (64 * 2 / sr);
                    pire[(size_t) k] = std::max (pire[(size_t) k], std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count());
                }
            }
            std::printf ("%.0f Hz, bloc de 64 (%.2f ms) : pire %.2f ms, entree en Bypass %.2f ms\n", sr, 64000 / sr, pire[0], pire[1]);
        }
        return 0;
    }
    if (quoi == "captures")
    {
        dossier.createDirectory();
        const int q = argc > 3 ? juce::String (argv[3]).getIntValue() : 0;
        Banc b;
        for (int i = 0; i < 6; ++i)
        {
            b.p.choisirPreset ((q + 3 * i) % (int) usine::presets().size());
            b.p.rangerMemoire (i);
        }
        b.p.choisirPreset (q);
        if (b.p.mouvements().liens.n == 0)
            b.p.relier (parSon (0, sCut), -1);
        b.p.relier (parSon (0, sDrive), 0);
        b.regler (gEvolution, 1);
        b.avancer (17.2);
        const auto tasE = std::make_unique<PluginEditor> (b.p);
        auto& ed = *tasE;
        const auto photo = [&] (const juce::String& nom) {
            const auto im = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
            const auto f = dossier.getChildFile (nom + ".png");
            f.deleteFile();
            juce::FileOutputStream o (f);
            juce::PNGImageFormat().writeImageToStream (im, o);
        };
        static const char* noms[] = { "1-motifs", "2-son-1", "3-son-2", "4-effets", "5-courbes", "6-evolution", "7-live" };
        for (int i = 0; i < Contenu::nbOnglets; ++i)
        {
            ed.contenu.montrerPage (i);
            b.avancer (0.1);
            for (int k = 0; k < 4; ++k)
                ed.contenu.tic (true);
            photo (noms[i]);
        }
        // Le plus charge : les EQ ouverts, l'OTT, et tous les reglages de la Reverb et de la Convolution
        b.regler (parSon (0, sSource), (float) Source::string);
        b.regler (fLimType, 1);
        b.regler (fLargeType, 3);
        for (auto* q : blocs (ed))
            if (q->pliable && q->plie)
            {
                q->plie = false;
                q->change();
            }
        for (int i : { 1, 3 })
        {
            ed.contenu.montrerPage (i);
            b.avancer (0.1);
            for (int k = 0; k < 4; ++k)
                ed.contenu.tic (true);
            photo (juce::String (noms[i]) + "-tout");
        }
        return 0;
    }
    // Sans mot : tout. Avec un mot : cette partie seulement.
    const std::pair<const char*, void (*)()> parties[] = { { "reference", testReference }, { "regles", testRegles }, { "lecture", testLecture },
                                                           { "evolution", testEvolution }, { "permis", testPermis }, { "courbes", testCourbes }, { "jeu", testJeu }, { "usine", testUsine }, { "fenetre", testFenetre }, { "ordre", testOrdre }, { "touches", testTouches }, { "grille", testGrille }, { "drop", testDrop }, { "memoires", testMemoires },
                                                           { "cosmogony", testCosmogony }, { "effets", testEffets }, { "son", testSon }, { "avec", testAvec }, { "retours4", testRetours4 }, { "extremes", testExtremes }, { "relecture", testRelecture } };
    for (const auto& [nom, f] : parties)
        if (quoi.isEmpty() || quoi == nom)
            f();
    std::printf ("%d verifications, %d echec(s)\n", nbOk + nbKo, nbKo);
    return nbKo == 0 ? 0 : 1;
}
