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
        verifier (usine::lireCourbes (q.courbes, v, *m), "preset, courbes lisibles : " + nom);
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
    verifier (hi - lo > 0.3f && lo >= d.dePart (l.bas) - 0.02f && hi <= d.dePart (l.haut) + 0.02f, "la courbe tient dans sa course : " + std::to_string (lo) + " a " + std::to_string (hi));
    verifier (std::abs (b.p.valeur (cut) - 5) < 0.01f, "le potard, lui, n'a pas bouge");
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
        for (int k = sSource; k <= sNiveau; ++k)
        {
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

/** Chaque page s'ouvre, se dessine, et supporte qu'on change tout dessous. */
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
        return 0;
    }
    // Sans mot : tout. Avec un mot : cette partie seulement.
    const std::pair<const char*, void (*)()> parties[] = { { "reference", testReference }, { "regles", testRegles }, { "lecture", testLecture },
                                                           { "evolution", testEvolution }, { "permis", testPermis }, { "courbes", testCourbes }, { "jeu", testJeu }, { "usine", testUsine }, { "fenetre", testFenetre }, { "drop", testDrop }, { "memoires", testMemoires },
                                                           { "cosmogony", testCosmogony }, { "effets", testEffets }, { "extremes", testExtremes }, { "relecture", testRelecture } };
    for (const auto& [nom, f] : parties)
        if (quoi.isEmpty() || quoi == nom)
            f();
    std::printf ("%d verifications, %d echec(s)\n", nbOk + nbKo, nbKo);
    return nbKo == 0 ? 0 : 1;
}
