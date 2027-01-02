// Tests de la Drum Machine entiere, et rendus d'ecoute : chaque kit joue un groove de son style.
#include "De.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "moteur/Timbre.h"

#include <functional>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <set>

using namespace ddm;

int testsFusion (const juce::String& seul); // tests_fusion.cpp : le sequenceur, les memoires, la page Live

namespace
{
int echecs = 0;
void verifier (bool ok, const juce::String& quoi)
{
    std::printf ("%s %s\n", ok ? "ok   " : "ECHEC", quoi.toRawUTF8());
    if (! ok)
        ++echecs;
}

struct Coup { double noire; int note; float force; };

struct Tete : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0;
    int num = 4, den = 4;
    bool joue = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (bpm);
        p.setTimeSignature (TimeSignature { num, den });
        p.setIsPlaying (joue);
        return p;
    }
};

juce::AudioBuffer<float> rendre (PluginProcessor& p, const std::vector<Coup>& coups, double bpm, double secondes, double sr = 48000.0, int bloc = 256, int num = 4, int den = 4, float basse = 0.0f,
                                 const std::function<void (double, double)>& autour = {}, double boucle = 0.0) // autour (debut, fin du bloc en noires) : avant chaque bloc
{
    if (auto* q = p.apvts.getParameter ("seq_actif")) // ici, les notes des tests jouent ; le sequenceur a ses tests a part
        q->setValueNotifyingHost (0.0f);
    p.setRateAndBufferSizeDetails (sr, bloc);
    p.prepareToPlay (sr, bloc);
    Tete t;
    t.bpm = bpm;
    t.num = num;
    t.den = den;
    p.setPlayHead (&t);
    const int n = (int) (secondes * sr), canaux = std::max (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels());
    juce::AudioBuffer<float> tout (canaux, n), b (canaux, bloc);
    tout.clear();
    for (int i = 0; i < n; i += bloc)
    {
        const int m = std::min (bloc, n - i);
        b.setSize (canaux, m, false, false, true);
        b.clear();
        for (int k = 0; basse > 0.0f && k < m; ++k)
            for (int ch = 0; ch < 2; ++ch)
                b.setSample (ch, k, basse * (float) std::sin (juce::MathConstants<double>::twoPi * 46.25 * (double) (i + k) / sr));
        juce::MidiBuffer midi;
        for (const auto& c : coups)
        {
            const int e = (int) std::llround (c.noire * 60.0 / bpm * sr);
            if (e >= i && e < i + m)
                midi.addEvent (juce::MidiMessage::noteOn (10, c.note, c.force), e - i);
        }
        t.ppq = i / sr * bpm / 60.0;
        if (boucle > 0.0) // les coups sont donnes dans l'ordre joue, l'hote revient au debut
            t.ppq = std::fmod (t.ppq + 1.0e-9, boucle);
        if (autour)
            autour (i / sr * bpm / 60.0, (i + m) / sr * bpm / 60.0);
        p.processBlock (b, midi);
        for (int c = 0; c < canaux; ++c)
            tout.copyFrom (c, i, b, c, 0, m);
    }
    p.setPlayHead (nullptr);
    return tout;
}

float crete (const juce::AudioBuffer<float>& b, int de = 0, int n = -1) { return b.getMagnitude (de, n < 0 ? b.getNumSamples() - de : n); }

const usine::Kit& kitPar (const char* id) { return *usine::trouverKit (id); }

void regler (PluginProcessor& p, const juce::String& ident, float v)
{
    auto* q = p.apvts.getParameter (ident);
    q->setValueNotifyingHost (q->convertTo0to1 (v));
}

//==============================================================================
// Grooves : seize pas par mesure, un caractere par pas. x fort, o moyen, . faible, espace rien.
struct Ligne { int note; const char* pas; };
struct Groove { double bpm; int num, den; double swing; std::vector<Ligne> l; };

Groove groove (const juce::String& famille, const juce::String& id)
{
    if (id == "ressort" || id == "vieux-break")
        return { id == "ressort" ? 174.0 : 165.0, 4, 4, 0.0,
                 { { 36, "x         x     x  x      x     " }, { 38, "    x       x       x       x   " }, { 40, "       . .    .        . .     .." },
                   { 42, "x o x o x o x o x o x o x o x o " }, { 46, "              o                 " }, { 51, "                x   x   x   x   " }, { 49, "x                               " } } };
    if (famille == "Bass music" || famille == "Trap / Drill")
        return { 140.0, 4, 4, 0.0,
                 { { 36, "x     x         x  x      x     " }, { 35, "          .              .      " }, { 38, "        x               x       " }, { 40, "   .       .  .    .       .   ." },
                   { 42, "o . o . o . o . o .oo . o .o.ooo" }, { 46, "      o               o         " }, { 70, ". o . o . o . o . o . o . o . o " }, { 37, "             o         o     o  " },
                   { 63, "   o      o         o     o     " }, { 45, "                            x o " }, { 49, "x                               " } } };
    if (famille == "Hip-hop" || famille == "Downtempo" || famille == "Funk / Soul")
        return { famille == "Funk / Soul" ? 104.0 : famille == "Hip-hop" ? 90.0 : 84.0, 4, 4, 0.16,
                 { { 36, "x      ox x     x  x   o  x     " }, { 38, "    x       x       x       x   " }, { 40, "       .     .  .      . .     ." }, { 42, "x o x o x o x o x o x o x o x   " },
                   { 46, "                              o " }, { 70, ". . o . . . o . . . o . . . o . " }, { 37, "              o                 " }, { 63, "  o     o  o      o     o  o    " }, { 56, "            .           .       " }, { 49, "x                               " } } };
    if (famille == "Rock / Métal")
        return { 132.0, 4, 4, 0.0,
                 { { 36, "x   ..  x x     x x     x xxxx  " }, { 38, "    x       x       x       x x " }, { 42, "x x x x x x x x                 " }, { 51, "                x x x x x x x x " }, { 45, "                              x " }, { 49, "x               o               " } } };
    if (famille == "Doum-tek" || famille == "Syncopes" || famille == "Tribal")
        return { 108.0, 4, 4, 0.06,
                 { { 36, "x       x       x     x x       " }, { 38, "      x     x         x     x   " }, { 40, "   . .   .     .   . .   .    .." }, { 63, "x  o  x   o x . x  o  x   o x o " }, { 60, "  .  o   .  o   . o   .  o   .  " },
                   { 45, "        x               x       " }, { 56, "x  o  o   o o   x  o  o   o o   " }, { 70, "o . o . o . o . o . o . o . o . " }, { 42, "  o   o   o   o   o   o   o   o " } } };
    if (famille == "Aksak (boiteux)")
        return { 126.0, 7, 8, 0.0, { { 36, "x       o     x       x     " }, { 38, "    x       x     x       x " }, { 42, "o . o . o . o o . o . o . o " }, { 63, "  o   o  o      o   o  o   o" }, { 56, "x   o   o     x   o   o     " } } };
    if (famille == "Ternaire")
        return { 120.0, 6, 8, 0.0, { { 36, "x     o     x  o        " }, { 38, "      x           x     " }, { 40, "    .    .  .   .    .  " }, { 42, "o . o . o . o . o . o . " }, { 63, "  o  o    o   o  o    o " }, { 56, "x   o o   o x   o o   o " } } };
    const bool garage = id == "ruelle";
    return { famille == "Techno" ? 134.0 : famille == "Trance / Psy" ? 143.0 : 126.0, 4, 4, garage ? 0.14 : 0.03,
             { { 36, garage ? "x         x     x         x   o " : "x   x   x   x   x   x   x   x   " }, { 39, "    x       x       x       x   " }, { 38, garage ? "    x       x       x       x  ." : "                            o  x" },
               { 42, "o . o . o . o . o . o . o . o . " }, { 46, "  x   x   x   x   x   x   x   x " }, { 70, "oo.ooo.ooo.ooo.ooo.ooo.ooo.ooo.o" }, { 37, "   o  o    o       o  o    o  o " }, { 63, "      o    o  o       o    o    " },
               { 56, "          o               o     " }, { 67, "             o    o             " }, { 49, "x                               " } } };
}

std::vector<Coup> coupsDe (const Groove& g, int tours)
{
    std::vector<Coup> c;
    juce::Random r (5);
    for (int t = 0; t < tours; ++t)
        for (const auto& l : g.l)
        {
            const int n = (int) std::strlen (l.pas);
            for (int i = 0; i < n; ++i)
                if (l.pas[i] != ' ' && ! (l.note == 49 && t > 0))
                {
                    const float f = l.pas[i] == 'x' ? 0.86f : l.pas[i] == 'o' ? 0.62f : 0.36f;
                    c.push_back ({ t * n * 0.25 + i * 0.25 + ((i & 1) != 0 ? g.swing * 0.25 : 0.0), l.note, juce::jlimit (0.05f, 1.0f, f + (r.nextFloat() - 0.5f) * 0.07f) });
                }
        }
    return c;
}

/** Niveau ressenti (LUFS integre, approche : ponderation K, porte a -70 puis -10). */
double lufs (const juce::AudioBuffer<float>& b, double sr)
{
    Svf pl[2], ba[2];
    std::vector<double> e;
    const int saut = (int) (0.1 * sr);
    double s = 0.0;
    for (int c = 0; c < 2; ++c) { pl[c].regle ((float) sr, 1500.0f, 0.7f); ba[c].regle ((float) sr, 38.0f, 0.5f); }
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        for (int c = 0; c < 2; ++c)
        {
            ba[c].traite (b.getSample (c, i));
            pl[c].traite (ba[c].haut);
            const double y = ba[c].haut + 0.58 * pl[c].haut;
            s += y * y;
        }
        if ((i + 1) % saut == 0) { e.push_back (s / saut); s = 0.0; }
    }
    std::vector<double> f;
    for (size_t i = 0; i + 4 <= e.size(); ++i)
        if (const double m = (e[i] + e[i + 1] + e[i + 2] + e[i + 3]) / 4.0; m > 1.0e-7)
            f.push_back (m);
    auto moyenne = [&f] (double seuil) { double t = 0; int n = 0; for (double x : f) if (x >= seuil) { t += x; ++n; } return n > 0 ? t / n : 1.0e-12; };
    return -0.691 + 10.0 * std::log10 (moyenne (moyenne (0.0) * 0.1));
}

void ecrireWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.getParentDirectory().createDirectory();
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> flux (f.createOutputStream());
    juce::WavAudioFormat w;
    if (auto e = w.createWriterFor (flux, juce::AudioFormatWriterOptions{}.withSampleRate (sr).withNumChannels (2).withBitsPerSample (24)))
        e->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

int rendus (const juce::File& dossier, const juce::String& seul)
{
    dossier.createDirectory();
    std::printf ("%-12s %6s %6s %6s | part de chaque groupe (dB sous le tout)\n", "kit", "LUFS", "crete", "charge");
    for (const auto& k : usine::kits())
    {
        if (seul.isNotEmpty() && seul != k.id)
            continue;
        auto p = std::make_unique<PluginProcessor>();
        p->chargerKit (k);
        const auto g = groove (juce::String::fromUTF8 (k.famille), k.id);
        const int tours = g.bpm < 120 ? 2 : 3;
        const double duree = (double) std::strlen (g.l[0].pas) * 0.25 * tours * 60.0 / g.bpm + 1.5;
        const auto coups = coupsDe (g, tours);
        const auto t0 = std::chrono::steady_clock::now();
        const auto b = rendre (*p, coups, g.bpm, duree, 48000.0, 256, g.num, g.den);
        const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        ecrireWav (dossier.getChildFile (juce::String (k.id) + ".wav"), b, 48000.0);
        const double total = lufs (b, 48000.0);
        std::printf ("%-12s %6.1f %6.1f %5.1f%% |", k.id, total, juce::Decibels::gainToDecibels (crete (b)), 100.0 * s / duree);
        const auto m = p->modele();
        for (int gr = 0; gr < 6; ++gr)
        {
            for (int i = 0; i < nbPistes; ++i)
                regler (*p, PluginProcessor::id (i, "solo"), m.r.pistes[(size_t) i].groupe == gr ? 1.0f : 0.0f);
            std::printf (" %s %5.1f", droz::kit::nomGroupe (gr), lufs (rendre (*p, coups, g.bpm, duree, 48000.0, 256, g.num, g.den), 48000.0) - total);
        }
        std::printf ("\n");
    }
    return 0;
}

//==============================================================================
/** Un petit dossier de samples fabrique avec les sons d'usine. Rend le nombre de fichiers lisibles hors boucles. */
int fabriquerDossier (const juce::File& racine, int parFamille)
{
    struct Rayon { Machine m; const char* dossier; const char* nom; };
    int n = 0;
    for (const auto& r : { Rayon { Machine::kick, "Kicks", "Kick_" }, { Machine::snare, "Snares", "SD " }, { Machine::hat, "Hats", "ClosedHat" }, { Machine::peau, "Percs", "prise " }, { Machine::lame, "Divers", "objet " } })
    {
        int k = 0;
        for (const auto& s : usine::sons())
            if (s.machine == r.m && k < parFamille)
            {
                Piste q;
                const auto mac = usine::poserSon (q, s, false);
                std::vector<float> g, d;
                usine::rendreCoup (q, mac, nullptr, nullptr, 44100.0, g, d, 0.5f);
                const int silence = k == 0 ? 2205 : 0; // 50 ms de vide au debut du premier
                juce::AudioBuffer<float> b (2, (int) g.size() + silence);
                b.clear();
                b.copyFrom (0, silence, g.data(), (int) g.size());
                b.copyFrom (1, silence, d.data(), (int) d.size());
                const float c = b.getMagnitude (0, b.getNumSamples());
                b.applyGain (c > 0.0f ? 0.7f / c : 1.0f);
                const auto f = racine.getChildFile (r.dossier).getChildFile (r.nom + juce::String (++k) + ".wav");
                f.getParentDirectory().createDirectory();
                ecrireWav (f, b, 44100.0);
                ++n;
            }
    }
    return n;
}

juce::AudioBuffer<float> rendreUnCoup()
{
    juce::AudioBuffer<float> b (2, 9000);
    droz::Rng h;
    h.seed (3);
    for (int i = 0; i < b.getNumSamples(); ++i)
        for (int c = 0; c < 2; ++c)
            b.setSample (c, i, 0.5f * h.bi() * std::exp (-(float) i / 2000.0f));
    return b;
}

bool attendre (Dossiers& d)
{
    for (int i = 0; i < 3000 && d.enCours.load(); ++i)
        juce::Thread::sleep (10);
    return ! d.enCours.load();
}

void testDossiers()
{
    bool boucle = false;
    auto fam = [&boucle] (const char* n) { boucle = false; return Dossiers::familleDuNom (n, boucle); };
    verifier (fam ("OpenHat_01") == Machine::hat && fam ("BD909") == Machine::kick && fam ("808 Snare") == Machine::snare && fam ("Rimshot 3") == Machine::snareFantome && fam ("CustomThat") == Machine::nb, "samples : la famille se lit dans le nom");
    fam ("DnB Loop 174");
    verifier (boucle, "samples : une boucle se reconnait a son nom");

    const auto tmp = juce::File::createTempFile ("samples");
    const auto pack = tmp.getChildFile ("Mon pack");
    const int n = fabriquerDossier (pack, 6) + 1; // et un fichier a la racine
    ecrireWav (pack.getChildFile ("Loops").getChildFile ("top.wav"), juce::AudioBuffer<float> (2, 100), 44100.0);
    ecrireWav (pack.getChildFile ("Snare a la racine.wav"), rendreUnCoup(), 44100.0);
    verifier (pack.getChildFile ("casse.wav").replaceWithText ("ceci n'est pas un son") && pack.getChildFile ("casse.wav").existsAsFile(), "samples : fichier casse pose");
    {
        Dossiers d;
        verifier (d.ajouter (tmp.getChildFile ("nulle part")) == Dossiers::Ajout::refuse, "samples : un dossier absent est refuse");
        verifier (d.ajouter (pack) == Dossiers::Ajout::ok && attendre (d), "samples : le dossier est lu");
        const auto l = d.liste();
        verifier ((int) l->v.size() == n && l->racines.size() == 1 && l->racines[0].ecartes == 1 && l->racines[0].sous.size() == 6, "samples : " + juce::String ((int) l->v.size()) + " sur " + juce::String (n) + " (" + juce::String (l->racines[0].ecartes) + " dehors, " + juce::String ((int) l->racines[0].sous.size()) + " rayons), la boucle et le fichier casse restent dehors");
        int justes = 0, oreille = 0;
        float loin = 0.0f;
        std::set<std::pair<float, float>> places;
        for (const auto& v : l->v)
        {
            const auto f = v.s->sous == "Kicks" ? Machine::kick : v.s->sous != "Hats" && v.s->sous != "Percs" && v.s->sous != "Divers" ? Machine::snare : v.s->sous == "Hats" ? Machine::hat : v.s->sous == "Percs" ? Machine::peau : Machine::lame;
            (f == Machine::lame || f == Machine::peau ? oreille : justes) += v.s->famille == f ? 1 : 0;
            loin = std::max ({ loin, std::abs (v.x - v.s->x), std::abs (v.y - v.s->y) });
            places.insert ({ v.x, v.y });
        }
        verifier (justes == 19 && oreille >= 8, "samples : familles justes (" + juce::String (justes) + " par le nom, " + juce::String (oreille) + " sur 12 a l'oreille)");
        verifier (places.size() == l->v.size() && loin < 0.12f, "samples : chacun sa place, pres de ses voisins (" + juce::String (loin, 3) + ")");
        verifier (d.ajouter (pack.getChildFile ("Kicks")) == Dossiers::Ajout::deja, "samples : un sous-dossier deja la n'entre pas deux fois");
        const auto racine = pack.getFullPathName();
        auto compte = [&] { int k = 0; for (const auto& v : l->v) k += d.visible (*v.s) ? 1 : 0; return k; };
        d.montrer (Echantillon::cleSous (racine, "Kicks"), false);
        verifier (compte() == n - 6, "samples : un sous-dossier se cache");
        d.seulement (Echantillon::cleSous (racine, "Snares"));
        verifier (compte() == 6 && ! d.visible (Dossiers::usine), "samples : un sous-dossier seul");
        d.montrer (racine, false);
        d.montrer (Echantillon::cleSous (racine, "Hats"), true);
        verifier (compte() == 6, "samples : rouvrir un sous-dossier d'un dossier cache ne montre que lui");
    }
    {
        Dossiers d; // une autre ouverture : tout vient de l'index
        d.ouvrir();
        attendre (d);
        verifier ((int) d.liste()->v.size() == n && d.aFaire.load() == 1, "samples : seul le fichier casse est relu a l'ouverture suivante (" + juce::String (d.aFaire.load()) + ")");
        verifier (! d.visible (Dossiers::usine), "samples : les dossiers caches le restent");
        d.seulement ({});
    }
    {
        // Le plugin : un sample prend la piste, seul, sur le temps, au bon niveau
        const auto tas_p = std::make_unique<PluginProcessor>();
        auto& p = *tas_p;
        p.dossiers->ouvrir();
        attendre (*p.dossiers);
        const auto l = p.dossiers->liste();
        const auto* k = l->trouver (pack.getChildFile ("Kicks").getChildFile ("Kick_1.wav").getFullPathName());
        const auto* s = l->trouver (pack.getChildFile ("Snares").getChildFile ("SD 1.wav").getFullPathName());
        verifier (k != nullptr && s != nullptr, "samples : on les retrouve par leur chemin");
        if (k == nullptr || s == nullptr)
            return;
        const float avantK = crete (rendre (p, { { 0.0, 36, 0.9f } }, 120.0, 0.4)), avantS = crete (rendre (p, { { 0.0, 38, 0.9f } }, 120.0, 0.4));
        verifier (p.chargerEchantillon (0, *k->s) && p.chargerEchantillon (2, *s->s), "samples : ils se chargent");
        const auto bk = rendre (p, { { 0.0, 36, 0.9f } }, 120.0, 0.4), bs = rendre (p, { { 0.0, 38, 0.9f } }, 120.0, 0.4);
        const auto db = [] (float a, float b) { return 20.0f * std::log10 (std::max (1.0e-6f, a) / std::max (1.0e-6f, b)); };
        verifier (std::abs (db (crete (bk), avantK)) < 7.0f && std::abs (db (crete (bs), avantS)) < 7.0f, "samples : peses comme les sons d'usine (" + juce::String (db (crete (bk), avantK), 1) + ", " + juce::String (db (crete (bs), avantS), 1) + " dB)");
        verifier (crete (bk, 0, 480) > 0.2f * crete (bk) && crete (bs, 0, 480) > 0.2f * crete (bs), "samples : le vide du debut est retire, le coup tombe sur le temps");
        const auto m = p.modele();
        verifier (crete (rendre (p, { { 0.0, m.r.pistes[1].note, 0.9f } }, 120.0, 0.4)) > 0.01f, "samples : le kick fantome reste entendu derriere un kick en sample");
        verifier (m.sampleSeul (0) && m.sampleSeul (2) && ! m.sampleSeul (4), "samples : la synthese se tait derriere");
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        const auto tas_q = std::make_unique<PluginProcessor>();
        auto& q = *tas_q;
        q.setStateInformation (etat.getData(), (int) etat.getSize());
        const auto rk = rendre (q, { { 0.0, 36, 0.9f } }, 120.0, 0.4);
        verifier (q.modele().sampleSeul (0) && std::abs (crete (rk) - crete (bk)) < 0.02f, "samples : meme son apres rechargement");
        // Un projet d'avant garde le vide du debut : il fait partie du calage
        Piste vp;
        Modele::Extra ve;
        const auto vx = Modele::pisteVersXml (m.r.pistes[0], m.extra[0]);
        const int court = m.extra[0].audio->audio.getNumSamples();
        vx->removeAttribute ("s_rogne");
        Modele::pisteDepuisXml (*vx, vp, ve, false, &m.extra);
        verifier (ve.audio != nullptr && ve.audio->audio.getNumSamples() > court + 2000, "samples : un projet d'avant la 0.3 garde son calage");
        // Le de prend un autre sample de la meme famille, et rien si son dossier est cache
        verifier (p.varier ({ 0 }, 5) == 1 && p.modele().extra[0].sample != m.extra[0].sample && p.modele().extra[0].sample.contains ("Kick_"), "samples : le de prend un autre kick du dossier");
        verifier (p.annuler() && p.modele().extra[0].sample == m.extra[0].sample, "samples : et s'annule");
        p.dossiers->montrer (pack.getFullPathName(), false);
        verifier (p.varier ({ 0 }, 5) == 0, "samples : dossier cache, le de n'y pioche pas");
        p.dossiers->seulement ({});
        p.chargerSon (0, *usine::trouverSon ("k-deep"));
        verifier (! p.modele().sampleSeul (0) && p.modele().extra[0].sample.isEmpty(), "samples : un son d'usine reprend la piste");
        const auto fichier = juce::File (s->s->chemin);
        fichier.deleteFile();
        verifier (! p.chargerEchantillon (2, *s->s) && p.modele().extra[2].sample.isNotEmpty(), "samples : fichier disparu, rien ne change");
    }
    {
        // Deux plugins dans deux processus : chacun garde les dossiers de l'autre
        const auto autre = tmp.getChildFile ("Autre");
        ecrireWav (autre.getChildFile ("clap.wav"), rendreUnCoup(), 44100.0);
        Dossiers a, b;
        a.ouvrir();
        attendre (a);
        juce::Thread::sleep (1100); // la date des fichiers peut etre a la seconde
        verifier (b.ajouter (autre) == Dossiers::Ajout::ok && attendre (b), "samples : un second plugin ajoute un dossier");
        a.montrer (Dossiers::usine, false);
        Dossiers c;
        c.ouvrir();
        attendre (c);
        verifier (c.liste()->racines.size() == 2 && ! c.visible (Dossiers::usine), "samples : le premier ne l'efface pas");
        c.seulement ({});
        c.retirer (autre.getFullPathName());
        attendre (c);
    }
    {
        const auto idx = Dossiers::dossierDonnees().getChildFile ("samples.idx");
        juce::MemoryBlock b;
        idx.loadFileAsData (b);
        idx.replaceWithData (b.getData(), b.getSize() / 2);
        Dossiers d;
        d.ouvrir();
        verifier (attendre (d) && (int) d.liste()->v.size() == n - 1, "samples : index abime, tout se relit");
        const auto ailleurs = tmp.getChildFile ("Debranche");
        pack.moveFileTo (ailleurs);
        d.relire();
        verifier (attendre (d) && d.liste()->racines[0].absente && (int) d.liste()->v.size() == n - 1, "samples : disque debranche, les sons restent connus");
        d.retirer (pack.getFullPathName());
        verifier (attendre (d) && d.liste()->v.empty() && d.liste()->racines.empty(), "samples : dossier retire");
        verifier (ailleurs.getChildFile ("Kicks").getChildFile ("Kick_1.wav").existsAsFile(), "samples : les fichiers restent");
    }
    tmp.deleteRecursively();
}

/** Laisse le chargeur finir, comme le ferait l'horloge de l'interface. */
bool attendreSample (PluginEditor& e)
{
    for (int i = 0; i < 500 && e.biblio().attend(); ++i)
    {
        juce::Thread::sleep (5);
        e.battre();
    }
    e.battre();
    return ! e.biblio().attend();
}

/** La page Kit : huit principales, chaque secondaire sous la sienne, et le rangement a la main. */
void testCases()
{
    int pleins = 0, fantomes = 0, seules = 0;
    for (const auto& k : usine::kits())
    {
        Modele m;
        m.r = preparerKit (k).r;
        const auto c = m.cases();
        std::set<int> vues (c.begin(), c.end());
        vues.erase (-1);
        pleins += (int) vues.size() == m.nbActives() ? 1 : 0;
        for (int i = 0; i < 8; ++i)
        {
            const int haut = c[(size_t) i], bas = c[(size_t) i + 8];
            seules += haut < 0 && bas >= 0 ? 1 : 0;
            if (bas >= 0 && m.r.pistes[(size_t) bas].machine == Machine::kickFantome)
                fantomes += m.r.pistes[(size_t) haut].machine == Machine::kick ? 1 : 0;
        }
    }
    const int n = (int) usine::kits().size();
    verifier (pleins == n && seules == 0, "cases : toutes les pistes ont leur case, aucune secondaire sans principale");
    verifier (fantomes == n, "cases : le kick fantome est sous le kick (" + juce::String (fantomes) + " kits sur " + juce::String (n) + ")");

    auto p = std::make_unique<PluginProcessor>();
    auto c = p->modele().cases();
    verifier (c[0] == 0 && c[8] == 1 && c[1] == 2 && c[9] == 3, "cases : kick, snare, et leurs fantomes dessous");
    p->modifier ([] (Modele& m) { m.echangerCases (0, 7); });
    const auto d = p->modele().cases();
    verifier (d[7] == c[0] && d[0] == c[7] && d[8] == c[8] && d[3] == c[3], "cases : deux pistes echangent leurs places, les autres restent");
    p->chargerSon (0, *usine::trouverSon ("k-house"));
    juce::MemoryBlock etat;
    p->getStateInformation (etat);
    auto q = std::make_unique<PluginProcessor>();
    q->setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (q->modele().cases() == d, "cases : le rangement survit au changement de son et au rechargement");
    q->retirerPiste (1);
    auto r = q->modele().cases();
    verifier (r[8] == -1 && r[7] == d[7], "cases : une piste retiree laisse sa case");
    q->ajouterPiste (1, droz::kit::Son::cloche, 4, *usine::trouverSon ("l-cloche"));
    verifier (q->modele().cases()[8] == 1, "cases : une piste ajoutee prend la case libre");
    q->chargerKit (usine::kits()[3]);
    verifier (q->modele().cases()[0] == 0, "cases : un autre kit se range tout seul");
    for (int i = 5; i < nbPistes; ++i)
        q->retirerPiste (i);
    r = q->modele().cases();
    verifier (r[0] == 0 && r[8] == 1 && std::count (r.begin(), r.end(), -1) == nbPistes - 5, "cases : un petit kit laisse des cases vides");
}

void testStyles()
{
    const auto bass = styles::duNom ("Bass music"), techno = styles::duNom ("Techno"), house = styles::duNom ("House / Garage");
    verifier (bass != 0 && techno != 0 && house != 0 && styles::noms().size() <= 32, "styles : la liste vient des kits");
    verifier (styles::lire ("Drum & Bass/Kicks/DnB_Kick 01") == bass && styles::lire ("Tech House Pack") == house && styles::lire ("Trapdoor Metal Hit") == 0, "styles : lus dans les noms, mots entiers seulement");
    int sans = 0;
    for (const auto& s : usine::sons())
        sans += styles::de (s) == 0 ? 1 : 0;
    verifier (sans < 25, "styles : presque tous les sons d'usine en ont un (" + juce::String (sans) + " sans)");
    verifier ((styles::de (*usine::trouverSon ("k-deep")) & bass) != 0, "styles : le kick deep est dans la bass music");
}

void testFil()
{
    Fil f;
    const auto& s = usine::sons();
    for (size_t i = 0; i < 100; ++i)
    {
        f.noter (Passage::de (s[i]));
        if (i == 2)
            f.epingler (0);
    }
    verifier (f.tous().size() == Fil::nbMax + 1 && f.trouver (Passage::cleDe (s[2])) >= 0 && f.trouver (Passage::cleDe (s[3])) < 0, "derniers sons : 60 au plus, un son epingle ne tombe pas");
    f.aller (5);
    const auto cle = f.tous()[5].cle;
    verifier (f.ici() == 5, "derniers sons : reecouter ne change pas l'ordre");
    f.noter (Passage (f.tous()[5]));
    verifier (f.ici() == 0 && f.tous()[0].cle == cle && f.tous().size() == Fil::nbMax + 1, "derniers sons : repasser sur un son le remet devant, sans doublon");
    f.vider();
    verifier (f.tous().size() == 1 && f.tous()[0].epingle && f.ici() == -1, "derniers sons : vider garde les epingles");
}

/** Choisir, porter et retrouver des sons, avec la souris. */
void testPromenade()
{
    const auto tmp = juce::File::createTempFile ("promenade");
    fabriquerDossier (tmp.getChildFile ("Techno Pack"), 5);
    {
        const auto tas_p = std::make_unique<PluginProcessor>();
        auto& p = *tas_p;
        p.dossiers->ajouter (tmp);
        attendre (*p.dossiers);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        auto* e = dynamic_cast<PluginEditor*> (ed.get());
        auto& b = e->biblio();
        e->choisirPiste (2);
        e->montrerSons (2);
        e->montrerCarte (true);
        e->toutesFamilles();
        e->battre();
        const auto l = p.dossiers->liste();
        verifier ((l->v[0].s->styles & styles::duNom ("Techno")) != 0, "styles : ceux d'un sample viennent de son dossier");

        b.poserSur (2, Passage::de (l->v[1].s));
        verifier (attendreSample (*e) && p.modele().extra[2].sample == l->v[1].s->chemin && p.modele().sampleSeul (2), "promenade : le sample se lit derriere et arrive sur sa piste");
        const float direct = p.modele().r.pistes[2].trimDb;
        p.chargerEchantillon (2, *l->v[1].s);
        verifier (std::abs (direct - p.modele().r.pistes[2].trimDb) < 0.01f, "promenade : pese comme d'habitude");
        for (size_t i = 0; i < 6; ++i) // six demandes d'affilee : la derniere gagne
            b.poserSur (2, Passage::de (l->v[i + 2].s));
        verifier (attendreSample (*e) && p.modele().extra[2].sample == l->v[7].s->chemin, "promenade : seul le dernier vise reste");
        b.poserSur (2, Passage::de (l->v[9].s));
        b.poserSur (4, Passage::de (*usine::trouverSon ("h-aes")));
        attendreSample (*e);
        verifier (p.modele().extra[2].sample == l->v[7].s->chemin && p.modele().extra[4].son == "h-aes", "promenade : une demande abandonnee n'arrive pas en retard");
        verifier (p.fil.tous().size() >= 3 && p.fil.tous()[0].cle == "son:h-aes", "promenade : les sons essayes sont dans la bande");
        e->keyPressed (juce::KeyPress (juce::KeyPress::leftKey));
        attendreSample (*e);
        verifier (p.fil.ici() == 1 && p.modele().extra[2].sample == l->v[7].s->chemin, "promenade : la fleche revient au son d'avant");

        // La carte a la souris : appuyer, se promener, sortir vers une piste
        juce::Component *carte = nullptr, *pistes = nullptr;
        for (auto* q : b.getChildren())
            if (q->isVisible() && q->getX() == 240)
            {
                if (carte == nullptr || q->getHeight() > carte->getHeight())
                    carte = q;
                if (pistes == nullptr || q->getBottom() > pistes->getBottom())
                    pistes = q;
            }
        juce::MouseInputSource souris = juce::Desktop::getInstance().getMainMouseSource();
        juce::Point<float> depart;
        const auto ev = [&] (juce::Point<float> ou, int boutons) {
            const auto t = juce::Time::getCurrentTime();
            return juce::MouseEvent (souris, ou, juce::ModifierKeys (boutons), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, carte, carte, t, depart, t, 1, ou != depart);
        };
        const int gauche = juce::ModifierKeys::leftButtonModifier;
        b.poserSur (2, Passage::de (*usine::trouverSon ("s-boombap")));
        b.poserSur (4, Passage::de (*usine::trouverSon ("h-aes")));
        p.figer();
        e->battre();
        const auto z = carte->getLocalBounds().toFloat().reduced (30.0f, 26.0f).withTrimmedBottom (30.0f);
        const auto lieu = [&] (const char* id) { const auto* q = timbre::trouver (id); return juce::Point<float> (z.getX() + q->x * z.getWidth(), z.getBottom() - q->y * z.getHeight()); };
        depart = lieu ("s-plomb");
        carte->mouseDown (ev (depart, gauche));
        attendreSample (*e);
        const auto posee = p.modele().extra[2].son;
        verifier (posee == "s-plomb", "carte : l'appui pose le son sur la piste choisie (" + posee + ")");
        for (int i = 1; i <= 20; ++i) // un geste vif vers le bas, par-dessus d'autres points
            carte->mouseDrag (ev (depart + juce::Point<float> (0.0f, (z.getBottom() - depart.y) * (float) i / 20.0f), gauche));
        // la piste du hat ferme, dans la bande
        const auto cases = p.modele().cases();
        const int k = (int) (std::find (cases.begin(), cases.end(), 4) - cases.begin());
        const auto but = carte->getLocalPoint (pistes, juce::Point<float> (((float) (k % 8) + 0.5f) * (float) pistes->getWidth() / 8.0f, k < 8 ? 12.0f : (float) pistes->getHeight() - 12.0f));
        carte->mouseDrag (ev (but, gauche));
        carte->mouseUp (ev (but, 0));
        attendreSample (*e);
        verifier (p.modele().extra[4].son == "s-plomb", "carte : lache sur le hat, il prend le son ou la main s'etait arretee (" + p.modele().extra[4].son + ")");
        verifier (p.modele().extra[2].son == "s-boombap", "carte : la piste choisie retrouve le sien (" + p.modele().extra[2].son + ")");
        p.figer();
        verifier (p.annuler() && p.modele().extra[4].son == "h-aes" && p.modele().extra[2].son == "s-boombap", "carte : le geste entier s'annule d'un coup");
        b.zoomer (4.0f, { 0.5f, 0.5f });
        e->battre();
        juce::Image im (juce::Image::ARGB, carte->getWidth(), carte->getHeight(), true);
        { juce::Graphics g (im); b.repeindreCarte (g); }
        b.zoomer (0.0f, { 0.5f, 0.5f });

        // Lache a cote : la piste garde le son tenu, pas ceux traverses en sortant
        depart = lieu ("s-plomb");
        carte->mouseDown (ev (depart, gauche));
        for (int i = 1; i <= 20; ++i)
            carte->mouseDrag (ev (depart + juce::Point<float> (0.0f, (z.getBottom() - depart.y) * (float) i / 20.0f), gauche));
        const juce::Point<float> acote (depart.x, (float) carte->getHeight() + 20.0f);
        carte->mouseDrag (ev (acote, gauche));
        carte->mouseUp (ev (acote, 0));
        attendreSample (*e);
        verifier (p.modele().extra[2].son == "s-plomb", "carte : lache a cote des pistes, le son tenu reste (" + p.modele().extra[2].son + ")");

        // Un sample encore en lecture n'ecrase pas ce qui arrive entre-temps
        b.poserSur (2, Passage::de (l->v[11].s));
        p.chargerKit (usine::kits()[2]);
        attendreSample (*e);
        verifier (p.modele().extra[2].sample.isEmpty() && p.modele().kit == usine::kits()[2].id, "promenade : un autre kit charge pendant la lecture l'emporte");
        // Reexporte sous le meme nom : la nouvelle version joue. Disparu : rien ne change, meme sur une case vide.
        b.poserSur (2, Passage::de (l->v[1].s));
        attendreSample (*e);
        const int avantTaille = p.modele().extra[2].audio->audio.getNumSamples();
        ecrireWav (juce::File (l->v[1].s->chemin), juce::AudioBuffer<float> (rendreUnCoup()), 44100.0);
        b.poserSur (2, Passage::de (l->v[1].s));
        attendreSample (*e);
        verifier (p.modele().extra[2].audio->audio.getNumSamples() != avantTaille, "promenade : un fichier reexporte se relit");
        p.retirerPiste (15);
        const int nbAvant = p.modele().nbActives();
        juce::File (l->v[12].s->chemin).deleteFile();
        const auto trous = p.modele().cases();
        b.deposer ((int) (std::find (trous.begin(), trous.end(), -1) - trous.begin()), Passage::de (l->v[12].s));
        attendreSample (*e);
        verifier (p.modele().nbActives() == nbAvant, "bibliotheque : un fichier disparu n'ajoute pas de piste");
        p.chargerKit (usine::kits()[0]);
        p.chargerSon (4, *usine::trouverSon ("h-aes"));
        e->battre();

        // Une case vide ajoute une piste, a cette place
        p.retirerPiste (cases[13]);
        auto avantAjout = p.modele().cases();
        const int vide = (int) (std::find (avantAjout.begin(), avantAjout.end(), -1) - avantAjout.begin());
        b.deposer (vide, Passage::de (l->v[0].s));
        attendreSample (*e);
        const int neuve = p.modele().cases()[(size_t) vide];
        avantAjout[(size_t) vide] = neuve;
        verifier (neuve >= 0 && p.modele().cases() == avantAjout && p.modele().extra[(size_t) neuve].sample == l->v[0].s->chemin, "bibliotheque : une case vide prend le son et devient une piste");

        // Favoris : gardes sur l'ordinateur
        e->choisirPiste (4);
        e->battre();
        e->keyPressed (juce::KeyPress ('f', juce::ModifierKeys(), 'f'));
        p.dossiers->aimer (Passage::cleKit (usine::kits()[1]), true);
        Dossiers autre;
        autre.ouvrir();
        attendre (autre);
        verifier (autre.favori ("son:h-aes") && autre.favori ("kit:" + juce::String (usine::kits()[1].id)) && autre.favoris().size() == 2, "favoris : un son et un kit, relus par un autre projet");
        for (const auto& f : autre.favoris())
            autre.aimer (f, false);
        p.dossiers->retirer (tmp.getFullPathName());
        attendre (*p.dossiers);
        p.editorBeingDeleted (e);
    }
    tmp.deleteRecursively();
}

/** Ce que coute la carte au fil de l'interface, avec beaucoup de samples. */
int mesures (int copies)
{
    const auto tmp = juce::File::createTempFile ("gros");
    fabriquerDossier (tmp.getChildFile ("Pack 0"), 40);
    for (int i = 1; i < copies; ++i)
        tmp.getChildFile ("Pack 0").copyDirectoryTo (tmp.getChildFile ("Pack " + juce::String (i)));
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    p.dossiers->ajouter (tmp);
    attendre (*p.dossiers);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* e = dynamic_cast<PluginEditor*> (ed.get());
    e->choisirPiste (2);
    e->montrerSons (2);
    e->montrerCarte (true);
    e->toutesFamilles();
    e->battre();
    const auto l = p.dossiers->liste();
    auto temps = [] (const char* quoi, int n, const std::function<void (int)>& f) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < n; ++i)
            f (i);
        std::printf ("%-34s %7.2f ms\n", quoi, std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / n);
    };
    std::printf ("%d samples\n", (int) l->v.size());
    juce::Image im (juce::Image::ARGB, e->getWidth() * 2, e->getHeight() * 2, true);
    auto peindre = [&] (int) { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); e->paintEntireComponent (g, true); };
    temps ("premiere image", 1, peindre);
    temps ("image suivante", 10, peindre);
    juce::Image petite (juce::Image::ARGB, 828 * 2, 520 * 2, true);
    auto carteSeule = [&] (int) { juce::Graphics g (petite); g.addTransform (juce::AffineTransform::scale (2.0f)); e->biblio().repeindreCarte (g); };
    temps ("carte seule", 20, carteSeule);
    temps ("carte, zoom ou deplacement", 20, [&] (int i) { e->biblio().zoomer (i < 10 ? 1.2f : 0.85f, { 0.5f, 0.5f }); carteSeule (i); });
    const auto unSample = preparerSample (Chargeur::choix (*l->v[5].s));
    temps ("poser un sample deja lu", 20, [&] (int) { p.chargerEchantillon (2, unSample); });
    temps ("lire et charger un sample", 20, [&] (int i) { p.chargerEchantillon (2, *l->v[(size_t) (i * 7919) % l->v.size()].s); });
    temps ("lire le fichier", 20, [&] (int i) { lireSample (juce::File (l->v[(size_t) (i * 7919) % l->v.size()].s->chemin)); });
    temps ("figer (annulation)", 20, [&] (int i) { p.chargerSon (2, usine::sons()[(size_t) i + 20]); p.figer(); });
    temps ("battre apres un changement", 20, [&] (int i) { p.chargerSon (2, usine::sons()[(size_t) i + 20]); e->battre(); });
    temps ("chargerSon", 20, [&] (int i) { p.chargerSon (2, usine::sons()[(size_t) i + 20]); });
    temps ("filtrer", 10, [&] (int) { e->toutesFamilles(); });
    p.editorBeingDeleted (e);
    tmp.deleteRecursively();
    return 0;
}

/** Une image de chaque page, apres quelques mesures jouees. */
int captures (const juce::File& dossier, const juce::String& idKit)
{
    dossier.createDirectory();
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    for (const auto& k : usine::kits())
        if (idKit.isEmpty() || idKit == "pages" ? &k == &usine::kits().front() : idKit == k.id)
        {
            p.chargerKit (k);
            const auto g = groove (juce::String::fromUTF8 (k.famille), k.id);
            rendre (p, coupsDe (g, 2), g.bpm, (double) std::strlen (g.l[0].pas) * 0.25 * 1.7 * 60.0 / g.bpm, 48000.0, 256, g.num, g.den);
        }
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* e = dynamic_cast<PluginEditor*> (ed.get());
    struct Vue { const char* nom; int onglet, piste; };
    const auto image = [&] (const juce::String& nom) {
        for (int i = 0; i < 90; ++i)
            e->battre();
        const auto f = dossier.getChildFile (nom + ".png");
        f.deleteFile();
        juce::FileOutputStream flux (f);
        juce::PNGImageFormat().writeImageToStream (e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f), flux);
    };
    for (const auto& v : { Vue { "1-kit", PluginEditor::kit, 0 }, { "2-son-kick", PluginEditor::son, 0 }, { "3-son-snare", PluginEditor::son, 2 }, { "4-son-hat", PluginEditor::son, 4 },
                           { "5-son-kick-fantome", PluginEditor::son, 1 }, { "6-mix", PluginEditor::mix, 0 }, { "7-bibliotheque", PluginEditor::bibliotheque, 0 } })
    {
        e->choisirPiste (v.piste);
        e->montrer (v.onglet);
        image (v.nom);
    }
    {
        // Les trois pages, le sequenceur en marche
        struct Tete : juce::AudioPlayHead
        {
            double ppq = 0.0;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo q;
                q.setPpqPosition (ppq);
                q.setBpm (120.0);
                q.setTimeSignature (TimeSignature { 4, 4 });
                q.setIsPlaying (true);
                return q;
            }
        } t;
        regler (p, "seq_actif", 1.0f);
        p.accorder();
        p.setPlayHead (&t);
        p.setRateAndBufferSizeDetails (48000.0, 256);
        p.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> b (std::max (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), 256);
        juce::MidiBuffer m;
        for (; t.ppq < 10.55; t.ppq += 256.0 / 24000.0)
            p.processBlock (b, m);
        const auto style = [&] (float n) { auto* q = p.seq->apvts.getParameter ("style"); q->setValueNotifyingHost (q->convertTo0to1 (n)); };
        for (int i : { 1, 2, 3 })
        {
            style ((float) (i * 7));
            p.seq->rangerMemoire (i, i != 2);
        }
        style (0.0f);
        p.seq->rangerMemoire (0);
        e->choisirPiste (2);
        e->ouvrir (PluginEditor::sequences);
        image ("0-sequences");
        e->laVueSequences().montrerOnglet (2);
        image ("0-roles");
        e->laVueSequences().montrerOnglet (5);
        image ("0-regles");
        e->laVueSequences().montrerOnglet (1);
        e->lesCartes().ouvrir (false);
        e->lesCartes().montrer (ddm::ui::Cartes::Genre::famille, juce::String::fromUTF8 (dds::styleDuRang (0).famille));
        image ("0-patterns");
        image ("0-patterns");
        e->lesCartes().ouvrir (true);
        image ("0-kits");
        image ("0-kits");
        e->lesCartes().fermer();
        e->montrer (PluginEditor::son);
        image ("0-synthese");
        e->lEcranSnare().ouvrir (2);
        juce::Thread::sleep (600); // le calcul de sa forme d'onde
        image ("0-snare-yoy");
        e->lEcranSnare().fermer();
        p.annuler();
        for (const char* id : { "live_vivant", "live_poids", "live_espace", "live_energie", "live_salete" })
            regler (p, id, 40.0f);
        juce::AudioBuffer<float> son (std::max (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), 256);
        juce::MidiBuffer midi;
        son.clear();
        p.processBlock (son, midi); // ce que les macros poussent se calcule la
        e->ouvrir (PluginEditor::live);
        image ("0-live");
        e->laPageLive().montrerBulle (6);
        juce::FileOutputStream bulle (dossier.getChildFile ("0-live-bulle.png"));
        juce::PNGImageFormat().writeImageToStream (e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f), bulle);
        e->montrer (PluginEditor::kit);
        image ("0-kit-macros"); // les points cyan : ou Live pousse les effets
        e->ouvrir (PluginEditor::sequences);
        image ("0-sequences-macros");
        {
            // une case retouchee, avec les macros, l'evolution et les fills
            auto& vue = e->laVueSequences();
            auto& g = vue.laGrille();
            int v = 0, s = 0;
            size_t mieux = 0;
            for (int i = 0; i < 12; ++i)
                for (int k = 0; k < 16; ++k)
                    if (const auto n = g.ficheDe (i, k).influences.size(); n > mieux)
                    {
                        mieux = n;
                        v = i;
                        s = k;
                    }
            vue.laFiche().epingler (v, s);
            for (int i = 0; i < 12; ++i)
                vue.pourTests();
            image ("0-fiche");
            vue.laFiche().fermer();
            e->montrerExport();
            image ("0-export");
            p.reglerBuild (0, 1);
            p.basculerBuild();
            e->ouvrir (PluginEditor::sequences);
            for (int i = 0; i < 12; ++i)
                vue.pourTests();
            image ("0-build");
            p.basculerBuild();
        }
        p.neutreLive();
        p.setPlayHead (nullptr);
        if (idKit == "pages") // les trois pages seulement
            return 0;
    }
    e->choisirPiste (0);
    e->montrer (PluginEditor::son);
    e->montrerFace (2);
    image ("23-kick-transformer");
    e->montrerFace (3);
    image ("24-kick-pads");
    e->montrerFace (0);
    p.changerAffichage ([] (Affichage& a) { a.montrer (Machine::hat, 5, 10); a.montrer (Machine::kick, 1, 9); a.montrer (Machine::snare, 0, 9); });
    e->choisirPiste (4);
    e->montrer (PluginEditor::kit);
    image ("25-kit-macros-choisies");
    p.changerAffichage ([] (Affichage& a) { a = {}; });
    e->montrerElan (true);
    for (const auto& v : { Vue { "11-prekick", PluginEditor::son, 0 }, { "12-presnare", PluginEditor::son, 2 }, { "13-preperc", PluginEditor::son, 10 } })
    {
        e->choisirPiste (v.piste);
        e->montrer (v.onglet);
        image (v.nom);
    }
    e->montrerElan (false);
    // Le kick avec un sample en plus et la basse branchee, puis les sons proposes pour une piste
    const auto wav = juce::File::createTempFile (".wav");
    ecrireWav (wav, rendre (p, { { 0.0, 38, 0.9f } }, 120.0, 0.3), 48000.0);
    p.chargerSample (0, wav);
    p.chargerSample (2, wav);
    p.getBus (true, 0)->enable (true);
    rendre (p, { { 0.0, 36, 0.9f }, { 1.0, 36, 0.9f } }, 120.0, 1.4, 48000.0, 256, 4, 4, 0.3f);
    e->choisirPiste (0);
    e->montrer (PluginEditor::son);
    image ("8-son-kick-sample-basse");
    e->choisirPiste (2);
    image ("9-son-snare-sample");
    e->montrerSons (2);
    image ("10-sons");
    e->montrerProches (2);
    image ("14-sons-proches");
    e->montrerCarte (true);
    image ("15-carte-snares");
    e->choisirPiste (4);
    e->toutesFamilles();
    image ("16-carte");
    // Un pack de samples a cote des sons d'usine
    const auto tmp = juce::File::createTempFile ("pack");
    fabriquerDossier (tmp.getChildFile ("Mon pack"), 40);
    fabriquerDossier (tmp.getChildFile ("Terrain"), 12);
    p.dossiers->ajouter (tmp.getChildFile ("Mon pack"));
    p.dossiers->ajouter (tmp.getChildFile ("Terrain"));
    attendre (*p.dossiers);
    e->ouvrirDossier (tmp.getChildFile ("Mon pack").getFullPathName());
    e->choisirPiste (2);
    p.chargerEchantillon (2, *p.dossiers->liste()->v.back().s);
    image ("17-carte-samples");
    p.dossiers->seulement (tmp.getChildFile ("Mon pack").getFullPathName());
    image ("18-carte-un-dossier");
    p.dossiers->seulement ({});
    const auto& us = usine::sons();
    for (const char* id : { "s-boombap", "s-house", "s-plomb", "s-planche", "s-dubtech", "c-909", "h-aes", "g-sable" })
        for (const auto& q : us)
            if (juce::String (q.id) == id)
                e->biblio().poserSur (2, Passage::de (q));
    p.fil.epingler (3);
    p.dossiers->aimer ("son:s-plomb", true);
    p.dossiers->aimer ("son:s-house", true);
    p.dossiers->aimer ("kit:cave", true);
    image ("20-derniers-sons");
    e->biblio().zoomer (7.0f, { 0.42f, 0.5f });
    image ("21-carte-zoom");
    e->biblio().zoomer (0.0f, { 0.5f, 0.5f });
    e->biblio().filtrerStyle ("Techno");
    image ("22-carte-style");
    e->montrerCarte (false);
    image ("19-liste-samples");
    for (const char* f : { "son:s-plomb", "son:s-house", "kit:cave" })
        p.dossiers->aimer (f, false);
    p.editorBeingDeleted (e);
    wav.deleteFile();
    tmp.deleteRecursively();
    return 0;
}

//==============================================================================
void testSons()
{
    int mauvais = 0;
    for (const auto& s : usine::sons())
    {
        Piste p, mere;
        const auto m = usine::poserSon (p, s, false);
        const auto* origine = usine::trouverSon (s.machine == Machine::snareFantome ? "s-boombap" : "k-deep");
        const auto mm = usine::poserSon (mere, *origine, false);
        for (double sr : { 44100.0, 96000.0 })
        {
            std::vector<float> g, d;
            usine::rendreCoup (p, m, &mere, &mm, sr, g, d, 0.5f);
            float c = 0.0f;
            bool fini = true;
            for (size_t i = 0; i < g.size(); ++i)
            {
                fini = fini && std::isfinite (g[i]) && std::isfinite (d[i]);
                c = std::max ({ c, std::abs (g[i]), std::abs (d[i]) });
            }
            if (! fini || c < 0.01f || c > 8.0f)
            {
                ++mauvais;
                std::printf ("      %s a %.0f Hz : crete %.3f\n", s.id, sr, (double) c);
            }
        }
    }
    verifier (mauvais == 0, juce::String ((int) usine::sons().size()) + " sons d'usine finis et audibles");
}

/** Les macros 7 a 12 : chacune s'entend, reste finie, garde un niveau jouable, et ne fait rien au neutre. */
void testMacros (bool dire)
{
    int sourdes = 0, folles = 0;
    for (int k = 0; k < nbMachines; ++k)
    {
        const usine::Son* s = nullptr;
        for (const auto& q : usine::sons())
            if (s == nullptr && q.machine == (Machine) k)
                s = &q;
        if (s == nullptr)
            continue;
        Piste p, mere;
        const auto m = usine::poserSon (p, *s, false);
        const auto mm = usine::poserSon (mere, *usine::trouverSon (s->machine == Machine::snareFantome ? "s-boombap" : "k-deep"), false);
        usine::peser (p, m, &mere, &mm);
        for (double sr : { 48000.0, 192000.0 })
        {
            std::vector<float> g, d;
            usine::rendreCoup (p, m, &mere, &mm, sr, g, d, 0.8f, -1, 0.55f);
            const float ref = usine::poids (g.data(), d.data(), (int) g.size(), sr);
            for (int i = nbBase; i < nbMacros; ++i)
                for (float v : { 0.0f, 0.5f, 1.0f })
                {
                    if (std::abs (v - neutreMacro (i)) < 0.01f || (i >= nbBase + 2 && v < 0.1f))
                        continue;
                    auto n = m;
                    n[(size_t) i] = v;
                    std::vector<float> u, w;
                    usine::rendreCoup (p, n, &mere, &mm, sr, u, w, 0.8f, -1, 0.55f);
                    float c = 0.0f, ecart = 0.0f;
                    bool fini = true;
                    for (size_t j = 0; j < u.size(); ++j)
                    {
                        fini = fini && std::isfinite (u[j]) && std::isfinite (w[j]);
                        c = std::max ({ c, std::abs (u[j]), std::abs (w[j]) });
                        ecart = std::max ({ ecart, std::abs (u[j] - g[j]), std::abs (w[j] - d[j]) });
                    }
                    const float db = usine::poids (u.data(), w.data(), (int) u.size(), sr) - ref;
                    // Drive a fond : c'est voulu qu'il remonte la queue, surtout sur des grains espaces (192 kHz)
                    const bool fou = ! fini || c > 4.0f || db > (info ((Machine) k).effets[i - nbBase] == Effet::drive ? 11.0f : 9.0f) || db < -26.0f, sourd = ecart < 0.004f;
                    folles += fou ? 1 : 0;
                    sourdes += sourd ? 1 : 0;
                    if (fou || sourd || (dire && sr < 50000.0))
                        std::printf ("      %-14s %-12s %3.0f %%  %.0f Hz : %+5.1f dB, crete %.2f, ecart %.3f%s\n", info ((Machine) k).id, info ((Machine) k).macros[i], (double) v * 100.0, sr, (double) db, (double) c, (double) ecart, fou ? "  FOU" : sourd ? "  SOURD" : "");
                }
        }
    }
    verifier (sourdes == 0, "macros 7 a 12 : chacune s'entend");
    verifier (folles == 0, "macros 7 a 12 : niveau tenu, rien d'infini");
}

/** Le choix des macros montrees : il ne touche pas au son, se garde, et supporte un texte abime. */
void testAffichage()
{
    Affichage a;
    verifier (a.versTexte().isEmpty(), "macros montrees : rien a garder au depart");
    a.montrer (Machine::hat, 0, 10);
    a.montrer (Machine::hat, 1, 3); // deja montree a la place 3 : echange
    a.axe (Machine::kick, 0, true, 1); // deja l'axe horizontal : echange
    const auto& h = a.de (Machine::hat).kit;
    verifier (h[0] == 10 && h[1] == 3 && h[3] == 1 && std::set<int> (h.begin(), h.end()).size() == (size_t) nbBase, "macros montrees : remplacer et echanger, jamais deux fois la meme");
    verifier (a.de (Machine::kick).pads[0].x == 6 && a.de (Machine::kick).pads[0].y == 1, "pads : les deux axes restent differents");
    verifier (Affichage::depuisTexte (a.versTexte()).versTexte() == a.versTexte(), "macros montrees : relues pareil");
    for (const char* sale : { "hat=9,9,9,9,9,9/0,1,2,3", "hat=1,2/3", "hat=0,1,2,3,4,99/0,1,2,3", "hat", "=;;=/,,", "hat=0,1,2,3,4,-5/0,0,0,0" })
        verifier (Affichage::depuisTexte (sale).versTexte().isEmpty(), "macros montrees : texte abime ignore");

    auto p = std::make_unique<PluginProcessor>();
    p->ouvrirAffichage();
    const auto son = p->photo()->toString();
    p->changerAffichage ([] (Affichage& q) { q.montrer (Machine::snare, 2, 9); });
    verifier (p->photo()->toString() == son && p->affichage().de (Machine::snare).kit[2] == 9, "macros montrees : le kit ne change pas");
    juce::MemoryBlock etat;
    p->getStateInformation (etat);
    auto neuf = std::make_unique<PluginProcessor>();
    neuf->ouvrirAffichage();
    verifier (neuf->affichage().de (Machine::snare).kit[2] == 9, "macros montrees : un nouveau projet part du dernier choix");
    neuf->changerAffichage ([] (Affichage& q) { q = {}; });
    neuf->setStateInformation (etat.getData(), (int) etat.getSize());
    neuf->ouvrirAffichage();
    verifier (neuf->affichage().de (Machine::snare).kit[2] == 9, "macros montrees : gardees dans le projet");
    neuf->changerAffichage ([] (Affichage& q) { q = {}; });

    // Les macros 7 a 12 s'annulent, et un kit enregistre avant la 0.5 les remet au neutre
    {
        const auto tas_q = std::make_unique<PluginProcessor>();
        auto& q = *tas_q;
        q.figer();
        auto* m9 = q.apvts.getParameter ("p1_m9");
        m9->beginChangeGesture(); // comme la main : l'historique ne suit pas l'automation
        regler (q, "p1_m9", 80.0f);
        m9->endChangeGesture();
        q.figer();
        verifier (q.photo()->getDoubleAttribute ("p1_m9") > 79.0 && q.annuler() && q.macros (0)[8] < 0.01f, "macros 7 a 12 : dans le kit, et s'annulent");
        const auto ancien = q.photo();
        for (int i = 1; i <= nbPistes; ++i)
            for (int j = nbBase + 1; j <= nbMacros; ++j)
                ancien->removeAttribute ("p" + juce::String (i) + "_m" + juce::String (j));
        regler (q, "p1_m9", 80.0f);
        regler (q, "p3_m7", 5.0f);
        q.remettre (*ancien);
        verifier (q.macros (0)[8] < 0.01f && std::abs (q.macros (2)[6] - 0.5f) < 0.01f, "macros 7 a 12 : un kit d'avant la 0.5 les remet au neutre");
        // Le rang de chaque reglage est ce que l'hote a retenu : p1_m7 a p16_m12 se suivent, apres ceux d'avant la 0.5, et tout le reste vient derriere
        const auto rang = [&tous = q.getParameters()] (const char* id) {
            for (int i = 0; i < tous.size(); ++i)
                if (dynamic_cast<juce::AudioProcessorParameterWithID*> (tous[i])->paramID == id)
                    return i;
            return -1;
        };
        verifier (rang ("p16_m12") - rang ("p1_m7") == 16 * (nbMacros - nbBase) - 1 && rang ("p16_m6") >= 0 && rang ("p16_m6") < rang ("p1_m7")
                      && rang ("seq_actif") == rang ("p16_m12") + 1, "macros 7 a 12 : a la suite, les numeros d'avant ne bougent pas");
    }
    // Un son retouche au Drive ou au Grain reste au bon niveau
    {
        float pire = 0.0f;
        for (const char* nom : { "y-sombre", "h-aes" })
            for (int i = nbBase; i < nbMacros; ++i)
            {
                Piste p2;
                auto m2 = usine::poserSon (p2, *usine::trouverSon (nom), false);
                const auto e = info (p2.machine).effets[i - nbBase];
                if (e != Effet::drive && e != Effet::grain)
                    continue;
                m2[(size_t) i] = 1.0f;
                usine::peser (p2, m2, nullptr, nullptr);
                pire = std::max (pire, std::abs (usine::trimPour (p2.son, p2.machine, usine::mesurerPoids (p2, m2, nullptr, nullptr, {}, p2.trimDb))));
            }
        verifier (pire < 0.5f, "macros 7 a 12 : le niveau vise est tenu (" + juce::String (pire, 2) + " dB)");
    }

    // Un projet d'avant la 0.5 n'a pas les macros 7 a 12 : elles sont neutres, meme apres un son qui s'en sert
    auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize());
    for (auto* e = xml->getFirstChildElement(); e != nullptr;)
    {
        auto* suivant = e->getNextElement();
        const auto id = e->getStringAttribute ("id");
        if (id.contains ("_m") && id.fromLastOccurrenceOf ("_m", false, false).getIntValue() > nbBase)
            xml->removeChildElement (e, true);
        e = suivant;
    }
    juce::MemoryBlock vieux;
    juce::AudioProcessor::copyXmlToBinary (*xml, vieux);
    regler (*neuf, "p1_m9", 80.0f);
    regler (*neuf, "p1_m7", 10.0f);
    neuf->setStateInformation (vieux.getData(), (int) vieux.getSize());
    bool neutres = true;
    for (int i = 0; i < nbPistes; ++i)
        for (int j = nbBase; j < nbMacros; ++j)
            neutres = neutres && std::abs (neuf->macros (i)[(size_t) j] - neutreMacro (j)) < 0.001f;
    verifier (neutres, "un projet d'avant garde son son : les macros ajoutees sont neutres");
}

void testKits()
{
    int absents = 0, doubles = 0, muets = 0;
    for (const auto& k : usine::kits())
    {
        for (const auto* s : k.sons)
            if (s != nullptr && usine::trouverSon (s) == nullptr)
            {
                ++absents;
                std::printf ("      %s : son inconnu %s\n", k.id, s);
            }
        const auto q = preparerKit (k);
        std::array<int, 128> notes {};
        for (const auto& p : q.r.pistes)
            if (p.active != 0 && ++notes[p.note] > 1)
            {
                ++doubles;
                std::printf ("      %s : note %d deux fois\n", k.id, (int) p.note);
            }
        const auto tas_p = std::make_unique<PluginProcessor>();
        auto& p = *tas_p;
        p.chargerKit (k);
        for (int n : { 35, 36, 37, 38, 39, 40, 42, 44, 46, 49, 51, 70 }) // les notes du Drum Sequencer
            if (crete (rendre (p, { { 0.0, n, 0.8f } }, 120.0, 0.2)) < 0.003f)
            {
                ++muets;
                std::printf ("      %s : note %d muette\n", k.id, n);
            }
    }
    verifier (absents == 0, "tous les sons des kits existent");
    verifier (doubles == 0, "une note par piste dans chaque kit");
    verifier (muets == 0, "chaque kit repond aux notes du Drum Sequencer");
}

void testBlocs()
{
    const auto tas_a = std::make_unique<PluginProcessor>();
    auto& a = *tas_a;
    const auto tas_b = std::make_unique<PluginProcessor>();
    auto& b = *tas_b;
    for (auto* p : { &a, &b })
    {
        p->chargerKit (kitPar ("bristol"));
        for (const char* m : { "kit_disto", "kit_clipper", "kit_punch", "kit_sale", "kit_loin", "kit_grave", "kit_basse", "kit_court" })
            regler (*p, m, 35.0f);
        regler (*p, "kit_filtre", -30.0f);
    }
    const auto g = groove ("Hip-hop", "");
    const auto c = coupsDe (g, 1);
    const auto x = rendre (a, c, g.bpm, 4.0, 48000.0, 37), y = rendre (b, c, g.bpm, 4.0, 48000.0, 1024);
    float ecart = 0.0f;
    for (int i = 0; i < x.getNumSamples(); ++i)
        ecart = std::max (ecart, std::abs (x.getSample (0, i) - y.getSample (0, i)));
    verifier (ecart < 1.0e-5f, "blocs de 37 et de 1024, macros du kit allumees : meme son (ecart " + juce::String (ecart, 7) + ")");
}

void testSilence()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    for (const char* m : { "kit_disto", "kit_clipper", "kit_punch", "kit_grave", "kit_sale", "kit_loin" })
        regler (p, m, 100.0f);
    for (int i = 0; i < nbPistes; ++i)
    {
        regler (p, PluginProcessor::id (i, "delai"), 100.0f);
        regler (p, PluginProcessor::id (i, "niveau"), 12.0f);
    }
    regler (p, "delai_retour", 60.0f);
    regler (p, "volume", 6.0f);
    std::vector<Coup> c;
    for (int n = 35; n < 82; ++n)
        for (int k = 0; k < 4; ++k)
            c.push_back ({ k * 0.5, n, 1.0f });
    const auto b = rendre (p, c, 120.0, 40.0);
    verifier (crete (b) < 1.0f && crete (b) > 0.3f, "tout au maximum : crete " + juce::String (crete (b), 3));
    verifier (juce::exactlyEqual (crete (b, b.getNumSamples() - 48000), 0.0f), "silence exact une fois les queues eteintes");
}

void testNotes()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    rendre (p, {}, 120.0, 0.05);
    auto piste = [&p] (int note) { float t = 0.0f; return p.moteur.pisteDeNote (note, t); };
    verifier (piste (36) == 0 && piste (35) == 1 && piste (38) == 2 && piste (42) == 4 && piste (46) == 6, "notes exactes");
    p.modifier ([] (Modele& m) { m.r.pistes[4].note = 100; });
    rendre (p, {}, 120.0, 0.05);
    verifier (piste (42) == 4 && piste (100) == 4, "note deplacee : le meme son repond encore a sa note GM");
    float t = 0.0f;
    const int tom = p.moteur.pisteDeNote (50, t);
    verifier (tom >= 0 && t > 0.0f, "un tom aigu joue le tom, plus haut");
    verifier (piste (3) == -1, "une note hors batterie ne joue rien");
    p.retirerPiste (0);
    rendre (p, {}, 120.0, 0.05);
    verifier (p.modele().r.pistes[1].varianteDe == -1 && piste (36) == 1, "kick retire : le fantome prend sa note et perd son lien");
}

void testLien()
{
    // Toucher le kick change son fantome, et pas l'inverse.
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    const auto avant = rendre (p, { { 0.0, 35, 0.8f } }, 120.0, 0.4);
    regler (p, "p1_m1", 85.0f);
    const auto apres = rendre (p, { { 0.0, 35, 0.8f } }, 120.0, 0.4);
    float e = 0.0f;
    for (int i = 0; i < avant.getNumSamples(); ++i)
        e = std::max (e, std::abs (avant.getSample (0, i) - apres.getSample (0, i)));
    verifier (e > 0.02f, "le kick fantome suit la hauteur du kick");
    regler (p, "p1_m1", 40.0f);
    const auto k1 = rendre (p, { { 0.0, 36, 0.8f } }, 120.0, 0.4);
    regler (p, "p2_m1", 90.0f);
    const auto k2 = rendre (p, { { 0.0, 36, 0.8f } }, 120.0, 0.4);
    e = 0.0f;
    for (int i = 0; i < k1.getNumSamples(); ++i)
        e = std::max (e, std::abs (k1.getSample (0, i) - k2.getSample (0, i)));
    verifier (juce::exactlyEqual (e, 0.0f), "toucher le fantome ne change pas le kick");
}

void testChoke()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    p.chargerKit (kitPar ("trottoir"));
    for (int i = 0; i < nbPistes; ++i)
        regler (p, PluginProcessor::id (i, "reverb"), 0.0f);
    regler (p, "p7_m2", 90.0f);
    regler (p, "p5_niveau", -60.0f);
    const auto libre = rendre (p, { { 0.0, 46, 0.9f } }, 120.0, 0.5), coupe = rendre (p, { { 0.0, 46, 0.9f }, { 0.25, 42, 0.9f } }, 120.0, 0.5);
    verifier (crete (libre, 9600, 4800) > 0.003f && crete (coupe, 9600, 4800) < 1.0e-4f, "le hat ferme coupe l'ouvert");
}

void testSorties()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    auto l = p.getBusesLayout();
    for (int b = 1; b <= 3; ++b)
        l.outputBuses.getReference (b) = juce::AudioChannelSet::stereo();
    l.inputBuses.getReference (0) = juce::AudioChannelSet::stereo();
    verifier (p.setBusesLayout (l), "trois sorties separees et l'entree Basse acceptees");
    p.repartirSorties (true);
    for (int i = 0; i < nbPistes; ++i)
        regler (p, PluginProcessor::id (i, "reverb"), 0.0f);
    const auto b = rendre (p, { { 0.0, 36, 0.9f } }, 120.0, 0.3);
    verifier (b.getMagnitude (2, 0, b.getNumSamples()) > 0.1f && b.getMagnitude (0, 0, b.getNumSamples()) < 1.0e-6f, "le kick sort par la sortie 1, plus par la principale");
    const auto tas_q = std::make_unique<PluginProcessor>();
    auto& q = *tas_q;
    q.repartirSorties (true);
    verifier (crete (rendre (q, { { 0.0, 36, 0.9f } }, 120.0, 0.3)) > 0.1f, "sortie separee eteinte dans l'hote : la piste reste dans la principale");
}

void testEtat()
{
    const auto tas_a = std::make_unique<PluginProcessor>();
    auto& a = *tas_a;
    const auto tas_b = std::make_unique<PluginProcessor>();
    auto& b = *tas_b;
    a.chargerKit (kitPar ("racines"));
    a.modifier ([] (Modele& m) {
        m.r.pistes[0].kick.hauteur.p[1] = { 0.4f, 0.5f, -0.3f };
        m.r.pistes[0].kick.couches[2].decalageMs = 4.5f;
        m.r.pistes[0].kick.suitTonalite = 1;
        m.r.pistes[5].groupe = 7;
        m.r.groupes[7].actif = 1;
        droz::kit::copierNom (m.r.groupes[7].nom, "Forêt");
        m.r.pistes[9].sortie = 3;
    });
    a.retirerPiste (15);
    regler (a, "p3_m5", 77.0f);
    juce::MemoryBlock etat;
    a.getStateInformation (etat);
    b.setStateInformation (etat.getData(), (int) etat.getSize());
    const auto x = a.modele(), y = b.modele();
    for (int i = 0; i < a.getParameters().size(); ++i)
        if (const float u = a.getParameters()[i]->getValue(), v = b.getParameters()[i]->getValue(); std::abs (u - v) > 1.0e-5f)
            std::printf ("      %s : %f / %f\n", a.getParameters()[i]->getName (40).toRawUTF8(), (double) u, (double) v);
    verifier (x.versXml()->toString() == y.versXml()->toString(), "etat complet garde et relu");
    verifier (y.nomGroupe (7) == juce::String::fromUTF8 ("Forêt") && y.r.pistes[15].active == 0 && y.nomKit == "Racines", "groupe nomme, piste retiree et nom du kit gardes");
    const auto g = coupsDe (groove ("Downtempo", ""), 1);
    const auto s = rendre (a, g, 90.0, 3.0), t = rendre (b, g, 90.0, 3.0);
    float e = 0.0f;
    for (int i = 0; i < s.getNumSamples(); ++i)
        e = std::max (e, std::abs (s.getSample (0, i) - t.getSample (0, i)));
    if (e >= 1.0e-3f)
        for (const auto& pi : x.r.pistes)
        {
            const auto u = rendre (a, { { 0.0, pi.note, 0.8f } }, 90.0, 0.5), v = rendre (b, { { 0.0, pi.note, 0.8f } }, 90.0, 0.5);
            float d = 0.0f;
            for (int i = 0; i < u.getNumSamples(); ++i)
                d = std::max (d, std::abs (u.getSample (0, i) - v.getSample (0, i)));
            std::printf ("      %s : %f\n", pi.nom, (double) d);
        }
    verifier (e < 1.0e-3f, "le projet rouvert sonne pareil (ecart " + juce::String (e, 6) + ")");

    // Un etat abime ne fait pas planter
    juce::XmlElement casse ("KIT");
    auto* p = casse.createNewChildElement ("PISTE");
    p->setAttribute ("numero", 400);
    p->setAttribute ("note", -50);
    p->setAttribute ("de", 99);
    p->setAttribute ("poids", "nan");
    auto* k = p->createNewChildElement ("KICK");
    k->setAttribute ("hauteur", "0 1 0;nan nan 9;0.2;1 0 0");
    k->setAttribute ("passe_bas", "inf");
    b.modifier ([&casse] (Modele& m) { m.depuisXml (casse); });
    const auto u = rendre (b, { { 0.0, 0, 1.0f }, { 0.1, 36, 1.0f } }, 120.0, 0.5);
    verifier (std::isfinite (crete (u)) && crete (u) < 1.0f, "un etat abime est ramene dans ses bornes");
}

void testSample()
{
    const auto f = juce::File::createTempFile (".wav");
    juce::AudioBuffer<float> s (1, 22050);
    for (int i = 0; i < s.getNumSamples(); ++i)
        s.setSample (0, i, 0.5f * std::sin ((float) i * 0.1f));
    {
        std::unique_ptr<juce::OutputStream> flux (f.createOutputStream());
        juce::WavAudioFormat w;
        if (auto e = w.createWriterFor (flux, juce::AudioFormatWriterOptions{}.withSampleRate (44100.0).withNumChannels (1).withBitsPerSample (16)))
            e->writeFromAudioSampleBuffer (s, 0, s.getNumSamples());
    }
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    verifier (p.chargerSample (4, f), "un sample se charge sur une piste");
    verifier (! p.chargerSample (4, juce::File ("/nulle/part.wav")), "un fichier absent est refuse");
    const auto b = rendre (p, { { 0.0, 42, 0.9f } }, 120.0, 0.6);
    verifier (crete (b, 14400, 4800) > 0.02f, "le sample sonne sous le hat");
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    f.deleteFile();
    const auto tas_q = std::make_unique<PluginProcessor>();
    auto& q = *tas_q;
    q.setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (q.modele().extra[4].audio == nullptr && q.modele().extra[4].sample.isNotEmpty(), "sample absent a l'ouverture : son chemin reste, le reste joue");
    verifier (crete (rendre (q, { { 0.0, 42, 0.9f } }, 120.0, 0.2)) > 0.01f, "la synthese joue sans son sample");
}

void testRobustesse()
{
    // Un projet abime : valeurs illisibles dans les parametres et dans le kit
    const auto tas_a = std::make_unique<PluginProcessor>();
    auto& a = *tas_a;
    a.chargerKit (kitPar ("racines"));
    juce::MemoryBlock etat;
    a.getStateInformation (etat);
    auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize());
    for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
        if (const auto i = e->getStringAttribute ("id"); i == "kit_disto" || i == "p1_m1" || i == "p1_pan" || i == "volume")
            e->setAttribute ("value", "nan");
    for (auto* e : xml->getChildByName ("KIT")->getChildWithTagNameIterator ("PISTE"))
        if (auto* k = e->getChildByName ("KICK"))
        {
            k->setAttribute ("corps", "0 nan 0 0");
            k->setAttribute ("sub", "nan 0 inf 0");
        }
    juce::MemoryBlock abime;
    juce::AudioProcessor::copyXmlToBinary (*xml, abime);
    const auto tas_b = std::make_unique<PluginProcessor>();
    auto& b = *tas_b;
    b.setStateInformation (abime.getData(), (int) abime.getSize());
    verifier (crete (rendre (b, { { 0.0, 36, 0.9f } }, 120.0, 0.3)) > 0.1f, "un projet abime (nan) joue quand meme");

    // Une piste retiree muette puis rajoutee s'entend
    regler (a, "p5_coupe", 1.0f);
    a.retirerPiste (4);
    a.ajouterPiste (4, droz::kit::Son::hatFerme, 2, *usine::trouverSon ("h-aes"));
    const int note = a.modele().r.pistes[4].note;
    verifier (crete (rendre (a, { { 0.0, note, 0.9f } }, 120.0, 0.3)) > 0.01f, "une piste rajoutee n'est plus muette");

    // Les liens des fantomes suivent les sons charges
    a.chargerSon (0, *usine::trouverSon ("t-tole"));
    verifier (a.modele().r.pistes[1].varianteDe == -1, "le kick fantome lache un kick devenu tole");
    a.chargerSon (0, *usine::trouverSon ("k-deep"));
    verifier (a.modele().r.pistes[1].varianteDe == 0, "et le retrouve quand le kick revient");

    // Un sample s'entend aussi sur un kick fantome
    const int n = a.modele().r.pistes[1].note;
    const auto sans = rendre (a, { { 0.0, n, 0.9f } }, 120.0, 0.3);
    const auto f = juce::File::createTempFile (".wav");
    ecrireWav (f, rendre (a, { { 0.0, 38, 0.9f } }, 120.0, 0.3), 48000.0);
    a.chargerSample (1, f);
    const auto avec = rendre (a, { { 0.0, n, 0.9f } }, 120.0, 0.3);
    float ecart = 0.0f;
    for (int i = 0; i < sans.getNumSamples(); ++i)
        ecart = std::max (ecart, std::abs (sans.getSample (0, i) - avec.getSample (0, i)));
    verifier (ecart > 0.01f, "le sample d'un kick fantome s'entend");
    f.deleteFile();
}

/** Demande de Zomban (26/12) : la presnare tombe toujours devant une vraie snare, jamais sur un fill ni un roll. */
void testPresnareCalee()
{
    using Dates = std::vector<double>;
    // Snare sur 2 et 4 ; toutes les `cycle` mesures, un fill different a chaque fois. ghosts : deux coups doux apres le 2
    struct Motif { std::vector<Coup> coups; Dates vraies; };
    auto motif = [] (int mesures, int cycle, bool ghosts) {
        static constexpr double fills[][6] = { { 2.0, 2.5, 3.0, 3.25, 3.5, 3.75 }, { 2.5, 2.75, 3.0, 3.5, 3.75, 3.875 }, { 1.5, 2.0, 2.25, 3.0, 3.25, 3.5 }, { 3.0, 3.125, 3.25, 3.375, 3.5, 3.75 } };
        Motif r;
        for (int m = 0; m < mesures; ++m)
        {
            const bool fill = m % cycle == cycle - 1;
            for (double t : { 1.0, 3.0 })
                if (! fill || t < 2.0)
                {
                    r.vraies.push_back (m * 4.0 + t);
                    r.coups.push_back ({ m * 4.0 + t, 38, 0.9f });
                    if (ghosts && t < 2.0 && ! fill)
                        for (double g : { 0.25, 0.5 })
                            r.coups.push_back ({ m * 4.0 + t + g, 38, 0.2f });
                }
            if (fill)
                for (double t : fills[(m / cycle) % 4])
                    r.coups.push_back ({ m * 4.0 + t, 38, 0.75f });
        }
        return r;
    };
    auto texte = [] (const Dates& v) { juce::String s; for (double t : v) s << t << " "; return s.trim(); };
    // Les coups vises par les elans, dans l'ordre. annoncer (lien, debut, fin) : le Drum Sequencer, avant chaque bloc
    auto elans = [] (const Motif& m, double noires, float presence, int longueur, int bloc, const std::function<void (droz::boson::Lien&, double, double)>& annoncer, double boucle = 0.0) {
        const auto p = std::make_unique<PluginProcessor>();
        p->chargerKit (kitPar ("aes"));
        p->modifier ([&] (Modele& q) { q.r.pistes[2].elan = { (uint8_t) TypeElan::souffle, (uint8_t) longueur, 3, 255, 0.0f, 0.5f, 10.0f, presence }; });
        droz::boson::Lien lien;
        Dates ou;
        double avant = -1.0e18;
        rendre (*p, m.coups, 120.0, noires * 0.5, 48000.0, bloc, 4, 4, 0.0f, [&] (double de, double a) {
            const double v = p->elanVise (2);
            if (v > -1.0e17 && std::abs (v - avant) > 0.05)
                ou.push_back (std::round ((v + (boucle > 0.0 ? std::floor ((de - 0.05) / boucle) * boucle : 0.0)) * 1000.0) / 1000.0);
            avant = v;
            if (annoncer)
                annoncer (lien, de, a);
        }, boucle);
        return ou;
    };
    auto fautes = [] (const Dates& ou, const Dates& vraies) {
        return (int) std::count_if (ou.begin(), ou.end(), [&] (double t) { return std::none_of (vraies.begin(), vraies.end(), [t] (double v) { return std::abs (v - t) < 0.05; }); });
    };
    const auto ds = droz::boson::Source::drumSequencer;
    // Ce que fait le Drum Sequencer : chaque vraie snare, 1,25 noire avant la fin du bloc, ou tout de suite au depart
    auto dit = [&] (const Motif& m, bool repete) {
        return [&m, repete, ds] (droz::boson::Lien& lien, double de, double a) {
            for (size_t i = 0; i < m.vraies.size(); ++i)
            {
                const double t = m.vraies[i], quand = t - 1.25;
                if ((quand < a && quand >= de) || (de <= 0.0 && quand < 0.0) || (repete && quand < a && t > a))
                {
                    double place = 4.0;
                    for (const auto& c : m.coups)
                        if (c.noire < t - 0.01)
                            place = std::min (place, t - c.noire);
                    const bool fin = i + 1 < m.vraies.size() && m.vraies[i + 1] - t > 3.0;
                    lien.envoyer (droz::boson::annonce (ds, 38, 114, fin, (float) place, t));
                }
            }
        };
    };

    const auto a = motif (16, 4, false);
    const auto dits = elans (a, 64.0, 1.0f, 4, 256, dit (a, false));
    verifier (fautes (dits, a.vraies) == 0 && dits.size() + 1 >= a.vraies.size(), "presnare annoncee : devant chaque vraie snare, jamais un fill (" + juce::String ((int) dits.size()) + " sur " + juce::String ((int) a.vraies.size()) + ")");
    verifier (elans (a, 64.0, 1.0f, 4, 1024, dit (a, false)) == dits && elans (a, 64.0, 1.0f, 4, 37, dit (a, false)) == dits, "presnare annoncee : pareil a toute taille de bloc");
    verifier (elans (a, 64.0, 1.0f, 4, 256, dit (a, true)) == dits, "presnare annoncee : une annonce repetee ne la relance pas");
    const auto peu = elans (a, 64.0, 0.25f, 4, 256, dit (a, false));
    bool finsVues = true;
    for (double t : { 13.0, 29.0, 45.0, 61.0 })
        finsVues = finsVues && (t > 60.0 || std::find (peu.begin(), peu.end(), t) != peu.end());
    verifier (finsVues && peu.size() < dits.size() / 2, "presnare annoncee : peu de presence, d'abord la derniere snare avant le fill (" + texte (peu) + ")");
    const auto gh = motif (16, 4, true);
    verifier (fautes (elans (gh, 64.0, 1.0f, 6, 256, dit (gh, false)), gh.vraies) == 0, "presnare annoncee : des ghosts entre les snares");

    // Annulee pendant la montee : elle s'arrete
    {
        const auto vraie = dit (a, false);
        auto coupe = [&] (droz::boson::Lien& l, double de, double f) {
            vraie (l, de, f);
            if (de <= 10.75 && f > 10.75)
                l.envoyer (droz::boson::annonce (ds, 38, 0, false, 0.0f, 11.0));
        };
        float reste[2] {};
        for (int k = 0; k < 2; ++k)
        {
            const auto p = std::make_unique<PluginProcessor>();
            p->chargerKit (kitPar ("aes"));
            p->modifier ([] (Modele& q) { for (auto& r : q.r.pistes) r.elan = {}; q.r.pistes[2].elan = { (uint8_t) TypeElan::souffle, 4, 3, 255, 0.0f, 0.5f, 0.0f, 1.0f }; });
            for (int i = 1; i <= nbPistes; ++i)
                for (const char* s : { "_reverb", "_delai" })
                    regler (*p, "p" + juce::String (i) + s, 0.0f);
            droz::boson::Lien lien;
            auto c = a.coups;
            std::erase_if (c, [] (const Coup& q) { return std::abs (q.noire - 11.0) < 0.01; });
            const auto x = rendre (*p, c, 120.0, 6.0, 48000.0, 64, 4, 4, 0.0f, [&] (double de, double f) { if (k == 0) vraie (lien, de, f); else coupe (lien, de, f); });
            reste[k] = crete (x, (int) (10.8 * 24000.0), (int) (0.19 * 24000.0));
        }
        verifier (reste[0] > 0.01f && reste[1] < reste[0] * 0.05f, "presnare annoncee : une snare annulee coupe la montee (" + juce::String (reste[0], 4) + ", " + juce::String (reste[1], 5) + ")");
    }
    // Un autre Drum Sequencer annonce des coups qui n'arrivent jamais ici : on ne le suit pas
    {
        const auto b = motif (16, 100, false);
        auto ailleurs = [&] (droz::boson::Lien& l, double de, double f) {
            const double t = std::ceil (de + 1.25) + 0.5;
            if (t - 1.25 < f)
                l.envoyer (droz::boson::annonce (ds, 38, 114, false, 4.0f, t));
        };
        const auto ou = elans (b, 64.0, 1.0f, 4, 256, ailleurs);
        verifier (fautes (ou, b.vraies) == 0 && ou.size() >= 20, "presnare : les annonces d'un autre morceau sont ignorees (" + juce::String ((int) ou.size()) + ")");
    }

    // Sans le Drum Sequencer : la prevision se tait plutot que de viser un fill
    for (int cycle : { 4, 8 })
        for (int longueur : { 2, 4, 6 })
        {
            const auto m = motif (32, cycle, false);
            const auto ou = elans (m, 128.0, 1.0f, longueur, 256, {});
            verifier (fautes (ou, m.vraies) == 0 && ou.size() >= m.vraies.size() / 3, "presnare devinee, fill toutes les " + juce::String (cycle) + " mesures, elan " + juce::String (longueur) + " : jamais sur un fill (" + juce::String ((int) ou.size()) + " sur " + juce::String ((int) m.vraies.size()) + ", " + juce::String (fautes (ou, m.vraies)) + " faute(s))");
        }
    const auto g8 = motif (32, 100, true);
    const auto og = elans (g8, 128.0, 1.0f, 4, 256, {});
    verifier (og.size() >= 45 && fautes (og, g8.vraies) == 0, "presnare devinee : des ghosts reguliers ne la font pas taire (" + juce::String ((int) og.size()) + " sur 64)");
    const auto m8 = motif (32, 8, false);
    const auto fin8 = elans (m8, 128.0, 1.0f, 4, 37, {}), gros8 = elans (m8, 128.0, 1.0f, 4, 1024, {});
    Dates differe;
    std::set_symmetric_difference (fin8.begin(), fin8.end(), gros8.begin(), gros8.end(), std::back_inserter (differe));
    verifier (differe.empty(), "presnare devinee : pareil a toute taille de bloc (" + texte (differe) + ")");
    const auto bo = motif (32, 100, false); // une mesure en boucle
    verifier (elans (bo, 128.0, 1.0f, 4, 256, {}, 4.0).size() >= 45, "presnare devinee : une boucle d'une mesure en a");
}

void testElan()
{
    // Sur le tas : Windows ne donne qu'un Mo de pile, et ces objets pesent des centaines de Ko.
    // La prevision : boucle de l'hote, puis motif d'une et de deux mesures
    {
        Devin d;
        double date = 0.0;
        float force = 0.0f;
        d.depuis (8.0);
        d.noter (9.0, 0.9f);
        d.noter (11.0, 0.9f);
        verifier (! d.attendu (11.0, 12.5, 10.9, 4.0, 0.5, date, force), "premiere mesure : rien a annoncer");
        d.sauter (-4.0); // boucle de quatre noires : 12 redevient 8
        verifier (d.attendu (8.5, 9.5, 8.2, 4.0, 0.5, date, force) && std::abs (date - 9.0) < 1.0e-9, "au deuxieme tour de boucle, le coup est annonce a sa place");
        Devin e;
        e.depuis (0.0);
        for (int m = 0; m < 4; ++m) // deux mesures : 1 et 3, puis 1 et 2,5
        {
            const double t = m * 4.0;
            e.noter (t + 1.0, 0.9f);
            if (m < 3)
                e.noter (t + (m % 2 == 0 ? 3.0 : 2.5), 0.9f);
        }
        verifier (e.attendu (14.4, 14.6, 14.2, 4.0, 0.3, date, force) && ! e.attendu (14.9, 15.1, 14.2, 4.0, 0.3, date, force), "un motif de deux mesures est reconnu");
        Devin f;
        f.depuis (0.0);
        f.noter (1.0, 0.2f);
        verifier (! f.attendu (4.9, 5.1, 4.8, 4.0, 0.3, date, force), "un coup fantome n'est pas annonce");
    }
    // La presence : 32 mesures de snare sur 2 et 4, puis une boucle d'une seule mesure
    {
        int joues[3] {}, fins = 0, boucle = 0;
        Devin d, e;
        double date = 0.0;
        float force = 0.0f;
        d.depuis (0.0);
        e.depuis (0.0);
        for (int m = 0; m < 33; ++m)
            for (double t : { 1.0, 3.0 })
            {
                const double q = m * 4.0 + t;
                if (m > 0 && d.attendu (q - 0.1, q + 0.1, q - 0.5, 4.0, 0.4, date, force))
                {
                    const float r = d.rang (date, q - 0.5, 4.0, 0.0, 2);
                    joues[0] += r <= 0.25f ? 1 : 0;
                    joues[1] += r <= 0.6f ? 1 : 0;
                    joues[2] += r <= 1.0f ? 1 : 0;
                    fins += r <= 0.25f && t > 2.0 && m % 2 == 1 ? 1 : 0;
                }
                d.noter (q, 0.9f);
            }
        for (int tour = 0; tour < 17; ++tour)
        {
            for (double t : { 1.0, 3.0 })
            {
                if (tour > 0 && e.attendu (t - 0.1, t + 0.1, t - 0.5, 4.0, 0.4, date, force))
                    boucle += e.rang (date, t - 0.5, 4.0, 0.0, 2) <= 0.25f ? 1 : 0;
                e.noter (t, 0.9f);
            }
            e.sauter (-4.0);
            e.depuis (0.0);
        }
        verifier (joues[2] == 64 && joues[0] >= 8 && joues[0] <= 18 && joues[1] > joues[0] + 10 && joues[1] < 50 && fins >= joues[0] - 1,
                  "presence : fins de phrase d'abord, tous a 100 % (" + juce::String (joues[0]) + ", " + juce::String (joues[1]) + ", " + juce::String (joues[2]) + " sur 64)");
        verifier (boucle >= 3 && boucle <= 10, "presence : une boucle d'une mesure avance dans la phrase (" + juce::String (boucle) + " sur 32)");
    }
    // Le transport simule bloc par bloc : quels coups ont droit a l'elan
    {
        struct Trajet { double bloc; int tours; double erreur; double mesure2; }; // tours de la mesure 1, puis la suite
        auto choisis = [] (const Trajet& g, double avance) {
            Devin d;
            std::vector<int> r;
            double ppq = 0.0, attendu = 0.0;
            int tour = 0;
            const double fin = 132.0;
            while (ppq < fin)
            {
                double a = ppq + g.bloc;
                if (tour < g.tours)
                    a = std::min (a, 4.0);
                if (std::abs (ppq - attendu) > 0.05)
                    d.sauter (ppq - attendu);
                attendu = a;
                d.depuis (ppq);
                const double mes = g.mesure2 > 0.0 && ppq >= 16.0 ? g.mesure2 : 4.0, base = mes < 4.0 || mes > 4.0 ? 16.0 : 0.0;
                const double barre = base + std::floor ((ppq - base) / mes + 1.0e-9) * mes;
                for (double de = ppq; de < a;)
                {
                    const double b = std::min (a, (std::floor (de * 4.0) + 1.0) * 0.25), x = de;
                    de = b;
                    double date = 0.0;
                    float force = 0.0f;
                    if (d.attendu (x + 1.0, b + 1.0, x, mes, 1.0, date, force) && d.rang (date, x, mes, barre, 0) <= 0.25f && tour >= g.tours)
                        r.push_back ((int) std::lround (date * 4.0));
                }
                // Kick au premier et au dernier temps
                for (double m = base + std::floor ((ppq - base) / mes) * mes - mes; m < a + mes; m += mes)
                    for (double q : { m, m + mes - 1.0 - avance })
                        if (q >= ppq && q < a)
                            d.noter (q, 0.9f);
                ppq = a;
                if (tour < g.tours && a >= 4.0)
                {
                    ++tour;
                    ppq = g.erreur;
                }
            }
            return r;
        };
        const auto fin = choisis ({ 0.0007, 0, 0.0, 0.0 }, 0.01);
        bool pareil = true;
        for (double b : { 0.0027, 0.021, 0.085, 0.17 })
            pareil = pareil && choisis ({ b, 0, 0.0, 0.0 }, 0.01) == fin;
        verifier (pareil && fin.size() >= 8 && fin.size() <= 24, "presence : memes coups choisis a toute taille de bloc, jeu en avance (" + juce::String ((int) fin.size()) + " sur 66)");
        // Sortie de boucle : on retrouve les choix du morceau joue d'une traite
        const auto droit = choisis ({ 0.021, 0, 0.0, 0.0 }, 0.0), sorti = choisis ({ 0.021, 3, 0.0, 0.0 }, 0.0), derive = choisis ({ 0.021, 60, 0.02, 0.0 }, 0.0);
        // (l'erreur de l'hote fait sauter le premier kick de chaque tour : on laisse le motif revenir)
        auto apres = [] (std::vector<int> v) { v.erase (std::remove_if (v.begin(), v.end(), [] (int q) { return q < 72; }), v.end()); return v; };
        verifier (apres (droit) == apres (sorti) && apres (droit) == apres (derive), "presence : apres une boucle, les memes endroits que d'une traite");
        // Signature qui change : les choix tombent sur les bords des mesures de 7/8
        int hors = 0, vus = 0;
        for (int q : choisis ({ 0.021, 0, 0.0, 3.5 }, 0.0))
            if (q > 100)
            {
                const double x = std::fmod (q * 0.25 - 16.0, 3.5);
                hors += x < 0.01 || std::abs (x - 2.5) < 0.01 ? 0 : 1;
                ++vus;
            }
        verifier (hors == 0 && vus >= 4 && vus <= 20, "presence : changement de signature suivi (" + juce::String (vus) + ")");
    }
    // Dans le plugin : rien avant le deuxieme coup de la premiere mesure, un elan avant celui de la deuxieme
    const int types = (int) TypeElan::nb;
    for (int t = 0; t < types; ++t)
    {
        const auto pa = std::make_unique<PluginProcessor>(), pb = std::make_unique<PluginProcessor>();
        auto &a = *pa, &b = *pb;
        for (auto* p : { &a, &b })
        {
            p->chargerKit (kitPar ("aes"));
            p->modifier ([t] (Modele& m) { m.r.pistes[2].elan = { (uint8_t) t, 4, 3, 255, -3.0f, 0.5f, 10.0f, 1.0f }; });
            regler (*p, "p3_reverb", 0.0f);
            regler (*p, "p3_delai", 0.0f);
        }
        const std::vector<Coup> c { { 1.0, 38, 0.9f }, { 5.0, 38, 0.9f } };
        const auto x = rendre (a, c, 120.0, 3.2, 48000.0, 37), y = rendre (b, c, 120.0, 3.2, 48000.0, 1024);
        const int demi = 24000, l = 12000; // une noire, une croche
        const float avant1 = crete (x, 0, demi - 1), avant2 = crete (x, 5 * demi - l, l - 480), creux = crete (x, 5 * demi - 440, 430);
        float ecart = 0.0f;
        for (int i = 0; i < x.getNumSamples(); ++i)
            ecart = std::max (ecart, std::abs (x.getSample (0, i) - y.getSample (0, i)));
        const juce::String nom = "elan " + juce::String (t);
        if (t == 0)
            verifier (avant2 < 1.0e-3f, nom + " : aucun, rien avant le coup");
        else
            verifier (avant1 < 1.0e-6f && avant2 > 0.02f && avant2 < crete (x, 5 * demi, 4800) * 1.2f, nom + " : monte avant le coup de la deuxieme mesure (" + juce::String (avant2, 3) + ")");
        verifier (creux < 0.012f, nom + " : silence juste avant le coup (" + juce::String (creux, 4) + ")");
        verifier (ecart < 2.0e-4f, nom + " : meme son a toute taille de bloc (" + juce::String (ecart, 6) + ")");
        // Le coup lui-meme ne bouge pas : apres l'impact, le meme son que sans elan
        const auto pc = std::make_unique<PluginProcessor>();
        pc->chargerKit (kitPar ("aes"));
        pc->modifier ([] (Modele& m) { m.r.pistes[2].elan.type = 0; });
        regler (*pc, "p3_reverb", 0.0f);
        regler (*pc, "p3_delai", 0.0f);
        const auto sans = rendre (*pc, c, 120.0, 3.2, 48000.0, 1024);
        float bouge = 0.0f;
        for (int i = 5 * demi; i < 5 * demi + 9600; ++i)
            bouge = std::max (bouge, std::abs (y.getSample (0, i) - sans.getSample (0, i)));
        verifier (bouge < 0.01f, nom + " : le coup reste a sa place (" + juce::String (bouge, 5) + ")");
    }
    // Coups aussi serres que l'elan : il monte entre chaque
    for (int t = 1; t < types; ++t)
    {
        const auto pa = std::make_unique<PluginProcessor>(), pb = std::make_unique<PluginProcessor>();
        auto &a = *pa, &b = *pb;
        for (auto* p : { &a, &b })
        {
            p->chargerKit (kitPar ("fumee"));
            p->modifier ([t] (Modele& m) { m.r.pistes[0].elan = { (uint8_t) t, 6, 5, 255, 0.0f, 0.6f, 5.0f, 1.0f }; });
        }
        std::vector<Coup> c;
        for (int i = 0; i < 12; ++i)
            c.push_back ({ (double) i, 36, 0.9f });
        const auto x = rendre (a, c, 133.0, 5.6, 48000.0, 37), y = rendre (b, c, 133.0, 5.6, 48000.0, 1024);
        b.modifier ([] (Modele& m) { m.r.pistes[0].elan.type = 0; });
        const auto z = rendre (b, c, 133.0, 5.6, 48000.0, 1024);
        float ecart = 0.0f, apport = 0.0f;
        const int de = (int) (6.75 * 60.0 / 133.0 * 48000.0);
        for (int i = 0; i < x.getNumSamples(); ++i)
        {
            ecart = std::max (ecart, std::abs (x.getSample (0, i) - y.getSample (0, i)));
            if (i > de && i < de + 4000)
                apport = std::max (apport, std::abs (y.getSample (0, i) - z.getSample (0, i)));
        }
        verifier (apport > 0.01f && ecart < 2.0e-4f, "elan " + juce::String (t) + " : un kick par temps, elan d'un temps (" + juce::String (apport, 3) + ", blocs " + juce::String (ecart, 6) + ")");
    }
    // Coupe en pleine montee : elle s'eteint, sans sursaut
    for (int t = 1; t < types; ++t)
    {
        const auto pm = std::make_unique<Moteur>();
        auto& m = *pm;
        m.prepare (48000.0);
        auto pret = preparerKit (kitPar ("fumee"));
        for (auto& q : pret.r.pistes)
            q.elan = {};
        pret.r.pistes[2].elan = { (uint8_t) t, 6, 4, 255, 0.0f, 0.6f, 0.0f };
        std::array<ParamsPiste, nbPistes> pp {};
        for (int i = 0; i < nbPistes; ++i)
            pp[(size_t) i].macros = pret.macros[(size_t) i];
        m.configurer (pret.r, {}, 1);
        m.regler (pp, {});
        std::vector<float> g (96000), d (96000);
        auto avance = [&] (int de, int n) {
            float* s[Moteur::nbBus][2] {};
            s[0][0] = g.data() + de;
            s[0][1] = d.data() + de;
            m.rendre (s, n, nullptr, -1.0, 0.0);
        };
        m.jouer (2, 0.9f, 0.0f, 1.0f);
        avance (0, 47000);
        m.elan (2, 24000, 0.9f);
        avance (47000, 12000);
        const float avant = juce::FloatVectorOperations::findMaximum (g.data() + 55000, 4000);
        m.toutCouper();
        avance (59000, 20000);
        float pendant = 0.0f, apres = 0.0f;
        for (int i = 59000; i < 79000; ++i)
            (i < 60000 ? pendant : apres) = std::max (i < 60000 ? pendant : apres, std::abs (g[(size_t) i]));
        verifier (avant > 1.0e-3f && pendant < avant * 1.5f && apres < 1.0e-4f, "elan " + juce::String (t) + " : coupe en pleine montee sans sursaut (" + juce::String (avant, 3) + ", " + juce::String (pendant, 3) + ", " + juce::String (apres, 5) + ")");
        // Le son change : l'elan a l'envers ne ressort pas l'ancien
        if (t == (int) TypeElan::aspire)
        {
            usine::poserSon (pret.r.pistes[2], *usine::trouverSon ("s-fil"), true);
            m.configurer (pret.r, {}, 2);
            m.elan (2, 12000, 0.9f);
            avance (79000, 12000);
            verifier (std::abs (juce::FloatVectorOperations::findMaximum (g.data() + 79000, 12000)) < 1.0e-4f, "apres un changement de son, l'ancien ne revient pas a l'envers");
        }
    }
    // Une note le declenche, et il survit a l'etat
    const auto pa = std::make_unique<PluginProcessor>(), pb = std::make_unique<PluginProcessor>();
    auto &a = *pa, &b = *pb;
    a.chargerKit (kitPar ("aes"));
    a.modifier ([] (Modele& m) { m.r.pistes[2].elan = { (uint8_t) TypeElan::souffle, 4, 2, 24, 0.0f, 0.7f, 0.0f }; });
    juce::MemoryBlock etat;
    a.getStateInformation (etat);
    b.setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (crete (rendre (b, { { 0.0, 24, 0.9f } }, 120.0, 0.3)) > 0.02f, "une note choisie lance l'elan, meme apres rechargement");
    b.ecouterElan (2);
    const auto x = rendre (b, {}, 120.0, 0.6);
    verifier (crete (x, 12100, 4000) > 0.05f, "ecouter : l'elan puis le coup");
    b.modifier ([] (Modele& m) { m.r.pistes[2].elan.type = (uint8_t) TypeElan::aspire; });
    verifier (std::isfinite (crete (rendre (b, { { 0.0, 24, 1.0f }, { 0.02, 38, 1.0f }, { 0.03, 24, 1.0f }, { 0.04, 38, 1.0f } }, 120.0, 0.3))), "aspire sans prise, puis coups serres : fini");
}

void testTonalite()
{
    verifier (std::abs (queueSurTonique (48.0f, 9) - 55.0f) < 0.01f && std::abs (queueSurTonique (48.0f, 7) - 48.9994f) < 0.01f, "la queue va sur la tonique la plus proche");
}
} // namespace

//==============================================================================
/** Calcule la carte des sons (src/moteur/CarteSons.inc) : t-SNE depart grave > aigu et court > long, puis on ecarte les points. */
int carte (const juce::File& sortie)
{
    const auto& sons = usine::sons();
    const size_t n = sons.size();
    std::vector<timbre::Empreinte> e;
    for (const auto& s : sons)
        e.push_back (timbre::mesurerUsine (s));
    std::vector<double> x (n), y (n), grave (n), longs (n);
    for (size_t i = 0; i < n; ++i)
    {
        double poids = 1.0e-9, centre = 0.0, duree = 0.0;
        for (int b = 0; b < timbre::nbBandes; ++b)
            for (int t = 0; t < timbre::nbInstants; ++t)
            {
                const double v = std::pow (10.0, (double) e[i][(size_t) (b * timbre::nbInstants + t)] / 63.0 * 2.4);
                poids += v;
                centre += v * b;
                duree += v * t;
            }
        grave[i] = centre / poids;
        longs[i] = duree / poids;
    }
    auto rang = [n] (const std::vector<double>& v) {
        std::vector<double> r (n);
        for (size_t i = 0; i < n; ++i)
            r[i] = (double) std::count_if (v.begin(), v.end(), [&] (double a) { return a < v[i]; }) / (double) n - 0.5;
        return r;
    };
    x = rang (grave);
    y = rang (longs);
    // Voisinages : une gaussienne par son, reglee pour une dizaine de voisins
    std::vector<double> p (n * n, 0.0);
    for (size_t i = 0; i < n; ++i)
    {
        double a = 1.0e-4, b = 1.0e4;
        std::vector<double> ligne (n);
        for (int tour = 0; tour < 60; ++tour)
        {
            const double beta = std::sqrt (a * b);
            double somme = 1.0e-300, h = 0.0;
            for (size_t j = 0; j < n; ++j)
            {
                const double d = timbre::distance (e[i], e[j]);
                ligne[j] = i == j ? 0.0 : std::exp (-beta * d * d);
                somme += ligne[j];
            }
            for (auto& v : ligne)
            {
                v /= somme;
                if (v > 1.0e-12)
                    h -= v * std::log (v);
            }
            (h > std::log (10.0) ? a : b) = beta;
        }
        for (size_t j = 0; j < n; ++j)
        {
            p[i * n + j] += ligne[j] / (2.0 * (double) n);
            p[j * n + i] += ligne[j] / (2.0 * (double) n);
        }
    }
    for (size_t i = 0; i < n; ++i)
    {
        x[i] *= 20.0;
        y[i] *= 20.0;
    }
    std::vector<double> vx (n, 0.0), vy (n, 0.0);
    for (int tour = 0; tour < 1500; ++tour)
    {
        double z = 1.0e-12;
        for (size_t i = 0; i < n; ++i)
            for (size_t j = 0; j < n; ++j)
                if (i != j)
                    z += 1.0 / (1.0 + (x[i] - x[j]) * (x[i] - x[j]) + (y[i] - y[j]) * (y[i] - y[j]));
        std::vector<double> gx (n, 0.0), gy (n, 0.0);
        for (size_t i = 0; i < n; ++i)
            for (size_t j = 0; j < n; ++j)
            {
                const double dx = x[i] - x[j], dy = y[i] - y[j], q = 1.0 / (1.0 + dx * dx + dy * dy);
                const double f = 4.0 * (p[i * n + j] - q / z) * q;
                gx[i] += f * dx;
                gy[i] += f * dy;
            }
        for (size_t i = 0; i < n; ++i)
        {
            vx[i] = 0.8 * vx[i] - 15.0 * gx[i];
            vy[i] = 0.8 * vy[i] - 15.0 * gy[i];
            x[i] += vx[i];
            y[i] += vy[i];
        }
    }
    auto ajuste = [n] (std::vector<double>& v) {
        const auto [a, b] = std::minmax_element (v.begin(), v.end());
        const double bas = *a, l = std::max (1.0e-9, *b - *a);
        for (size_t i = 0; i < n; ++i)
            v[i] = (v[i] - bas) / l;
    };
    ajuste (x);
    ajuste (y);
    // Deux points se touchent : ils s'ecartent (la carte est plus large que haute)
    for (int tour = 0; tour < 400; ++tour)
        for (size_t i = 0; i < n; ++i)
            for (size_t j = 0; j < i; ++j)
            {
                double dx = (x[i] - x[j]) * 1.35, dy = y[i] - y[j];
                const double d = std::sqrt (dx * dx + dy * dy) + 1.0e-9, mini = 0.042;
                if (d >= mini)
                    continue;
                const double f = 0.25 * (mini - d) / d;
                x[i] += f * dx / 1.35;
                x[j] -= f * dx / 1.35;
                y[i] += f * dy;
                y[j] -= f * dy;
            }
    ajuste (x);
    ajuste (y);
    auto lien = [n] (const std::vector<double>& a, const std::vector<double>& b) {
        double ma = 0, mb = 0, ab = 0, aa = 0, bb = 0;
        for (size_t i = 0; i < n; ++i) { ma += a[i] / (double) n; mb += b[i] / (double) n; }
        for (size_t i = 0; i < n; ++i) { ab += (a[i] - ma) * (b[i] - mb); aa += (a[i] - ma) * (a[i] - ma); bb += (b[i] - mb) * (b[i] - mb); }
        return ab / std::sqrt (aa * bb);
    };
    int voisins = 0;
    for (size_t i = 0; i < n; ++i) // le plus proche a l'oreille est-il parmi les 8 plus proches sur la carte ?
    {
        size_t m = i == 0 ? 1 : 0;
        for (size_t j = 0; j < n; ++j)
            if (j != i && timbre::distance (e[i], e[j]) < timbre::distance (e[i], e[m]))
                m = j;
        auto d = [&] (size_t j) { return std::hypot ((x[i] - x[j]) * 1.35, y[i] - y[j]); };
        int devant = 0;
        for (size_t j = 0; j < n; ++j)
            devant += j != i && d (j) < d (m) ? 1 : 0;
        voisins += devant < 8 ? 1 : 0;
    }
    std::printf ("%zu sons ; gauche-droite / grave-aigu %.2f, bas-haut / court-long %.2f ; voisins gardes %d %%\n", n, lien (x, grave), lien (y, longs), voisins * 100 / (int) n);
    juce::String t;
    for (size_t i = 0; i < n; ++i)
    {
        t << "    { \"" << sons[i].id << "\", " << juce::roundToInt (x[i] * 1000.0) << ", " << juce::roundToInt (y[i] * 1000.0) << ", R\"(";
        for (auto v : e[i])
            t << juce::String::charToString ((juce::juce_wchar) ('0' + v));
        t << ")\" },\n";
    }
    return sortie.replaceWithText (t, false, false, "\n") ? 0 : 1;
}

void testCarte()
{
    verifier (timbre::carte().size() == usine::sons().size(), "carte : tous les sons d'usine y sont (sinon : tests carte src/moteur/CarteSons.inc)");
    float pire = 0.0f;
    for (const auto& p : timbre::carte())
        pire = std::max (pire, timbre::distance (p.e, timbre::mesurerUsine (*p.son)));
    verifier (pire < 1.0f, "carte : les empreintes livrees sont celles des sons (ecart " + juce::String (pire, 2) + " dB)");
    if (const auto* s = timbre::trouver ("s-boombap"))
    {
        const auto v = de::proches (s->e, Machine::snare);
        verifier (! v.empty() && juce::String (v.front()->id) == "s-boombap", "sons proches : le premier est le son lui-meme");
        verifier (std::all_of (v.begin(), v.end(), [] (const usine::Son* q) { return q->machine == Machine::snare; }), "sons proches : meme machine");
    }
}

void testDe()
{
    auto p = std::make_unique<PluginProcessor>();
    auto etat = [&p] { return p->photo()->toString(); };
    const auto depart = etat();
    std::vector<int> tout (nbPistes);
    std::iota (tout.begin(), tout.end(), 0);

    p->cadenas (2, true);
    p->cadenas (5, true);
    const auto avec = etat();
    const auto avant = p->modele();
    const auto macros2 = p->macros (2);
    auto ecart = [&p] (float v) { auto* e = p->apvts.getParameter ("varier_ecart"); e->setValueNotifyingHost (e->convertTo0to1 (v)); };

    ecart (100.0f);
    const int changees = p->varier (tout, 1234);
    const auto apres = p->modele();
    const auto tire = etat();
    int autres = 0;
    bool machines = true, places = true;
    for (int i = 0; i < nbPistes; ++i)
    {
        const auto k = (size_t) i;
        autres += apres.extra[k].son != avant.extra[k].son ? 1 : 0;
        machines = machines && apres.r.pistes[k].machine == avant.r.pistes[k].machine;
        places = places && apres.r.pistes[k].note == avant.r.pistes[k].note && apres.r.pistes[k].groupe == avant.r.pistes[k].groupe && apres.r.pistes[k].varianteDe == avant.r.pistes[k].varianteDe
                 && apres.r.pistes[k].elan.type == avant.r.pistes[k].elan.type;
    }
    verifier (changees == avant.nbActives() - 2 && autres >= 8, "de : un grand ecart change les sons (" + juce::String (autres) + ")");
    verifier (machines && places, "de : types, notes, groupes et elans restent");
    verifier (apres.extra[2].son == avant.extra[2].son && p->macros (2) == macros2 && apres.extra[5].son == avant.extra[5].son && apres.extra[2].cadenas, "de : une piste au cadenas ne bouge pas");

    // Poids : le kit reste mixe
    float pire = 0.0f;
    for (int i = 0; i < nbPistes; ++i)
        if (const auto& q = apres.r.pistes[(size_t) i]; q.active != 0)
        {
            const auto m = p->macros (i);
            const auto* mere = apres.mere (i);
            const auto mm = mere != nullptr ? p->macros (q.varianteDe) : Macros {};
            Piste r = q;
            usine::peser (r, m, mere, mere != nullptr ? &mm : nullptr);
            pire = std::max (pire, std::abs (r.trimDb - q.trimDb));
        }
    verifier (pire < 0.5f, "de : chaque son pese ce qu'il doit (" + juce::String (pire, 2) + " dB)");

    verifier (p->annuler() && etat() == avec, "annuler : l'etat exact d'avant le de");
    verifier (p->retablir() && etat() == tire, "retablir : l'etat exact d'apres le de");
    verifier (p->annuler() && p->varier (tout, 1234) == changees && etat() == tire, "de : meme graine, meme tirage");
    verifier (! p->peutRetablir(), "annuler : un nouveau geste efface la suite");
    p->varier (tout, 1);
    p->varier (tout, 2);
    verifier (p->annuler() && p->annuler() && etat() == tire, "annuler : deux tirages de suite, un par un");
    while (p->annuler()) {}
    verifier (etat() == depart, "annuler : jusqu'au depart");

    ecart (0.0f);
    p->varier (tout, 77);
    const auto petit = p->modele();
    bool memes = true;
    for (size_t i = 0; i < nbPistes; ++i)
        memes = memes && petit.extra[i].son == avant.extra[i].son;
    verifier (memes && etat() != depart, "de : un petit ecart garde les sons et bouge les macros");

    for (int i = 0; i < nbPistes; ++i)
        p->cadenas (i, true);
    verifier (p->varierKit() == 0, "de : tout au cadenas, rien ne change");
    for (int i = 0; i < nbPistes; ++i)
        p->cadenas (i, false);

    // Notes de commande : canal 16, aucun son, et le tirage arrive sur le fil des messages
    regler (*p, "seq_actif", 0.0f); // allume, c'est le sequenceur qui les recoit
    p->figer();
    const auto calme = etat();
    p->setPlayConfigDetails (0, 2, 48000.0, 256);
    p->prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), 256);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (16, droz::gestes::noteVarier, 0.9f), 0);
    p->processBlock (b, midi);
    verifier (juce::approximatelyEqual (b.getMagnitude (0, 256), 0.0f), "commande : aucun son");
    p->traiterCommandes();
    verifier (etat() != calme, "commande : la note 52 varie le kit");
    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOn (16, droz::gestes::noteRevenir, 0.9f), 0);
    p->processBlock (b, midi);
    p->traiterCommandes();
    verifier (etat() == calme, "commande : la note 62 revient");

    // Ce qui bouge sans geste (automation) n'est ni un pas, ni defait par l'annulation d'autre chose
    {
        auto* m1 = p->parametre (0, "m1");
        m1->setValueNotifyingHost (0.9f);
        const auto automatise = etat();
        p->varierPartie (2, 5);
        verifier (p->annuler() && etat() == automatise, "annuler : l'automation d'avant reste");
        auto* taille = p->apvts.getParameter ("reverb_taille");
        const float t0 = taille->getValue();
        taille->beginChangeGesture();
        taille->setValueNotifyingHost (0.95f);
        taille->endChangeGesture();
        verifier (p->annuler() && juce::approximatelyEqual (taille->getValue(), t0), "annuler : la reverb est un geste comme un autre");
        taille->beginChangeGesture();
        p->finirGestes();
        p->figer();
    }
    // Un sample : le de ne change pas son niveau, annuler ne le recharge pas
    {
        const auto wav = juce::File::createTempFile (".wav");
        ecrireWav (wav, rendre (*p, { { 0.0, 38, 0.9f } }, 120.0, 0.3), 48000.0);
        p->chargerSample (2, wav);
        p->modifier ([] (Modele& k) { k.r.pistes[2].sample.synthese = 0.0f; });
        const auto k0 = p->modele();
        ecart (100.0f);
        p->varier (tout, 9);
        const auto k1 = p->modele();
        verifier (juce::approximatelyEqual (k0.r.pistes[2].trimDb, k1.r.pistes[2].trimDb) && k1.extra[2].audio == k0.extra[2].audio, "de : une piste avec un sample garde son niveau et son sample");
        p->annuler();
        verifier (p->modele().extra[2].audio == k0.extra[2].audio, "annuler : le sample n'est pas recharge");
        wav.deleteFile();
    }
    // Un kit de sons personnels : le de mesure chaque son, il doit rester vif
    {
        p->modifier ([] (Modele& k) { for (auto& e : k.extra) { e.son = {}; e.sample = {}; e.audio = nullptr; } });
        const auto t = std::chrono::steady_clock::now();
        p->varier (tout, 3);
        const auto ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t).count();
        verifier (ms < 1500.0, "de : seize sons personnels en " + juce::String (ms, 0) + " ms");
    }

    // Un projet recharge : cadenas et canal gardes, historique vide
    p->cadenas (3, true);
    p->canalCommandes = 5;
    juce::MemoryBlock m;
    p->getStateInformation (m);
    auto q = std::make_unique<PluginProcessor>();
    q->setStateInformation (m.getData(), (int) m.getSize());
    q->figer();
    verifier (q->modele().extra[3].cadenas && ! q->modele().extra[4].cadenas && q->canalCommandes.load() == 5 && ! q->peutAnnuler(), "etat : cadenas et canal des commandes");
}

/** Un groove, puis une macro de plus a chaque passage : de quoi les juger a l'oreille. */
int apercuMacros (const juce::File& dossier)
{
    dossier.createDirectory();
    struct Pas { const char* nom; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Pas> pas {
        { "origine", {} },
        { "kick-ecrase-harmoniques", { { "p1_m10", 75 }, { "p1_m9", 60 } } },
        { "kick-plongeon-rondeur", { { "p1_m7", 95 }, { "p1_m11", 60 } } },
        { "snare-piece-fils", { { "p3_m10", 55 }, { "p3_m9", 70 } } },
        { "snare-tube-glisse", { { "p3_m11", 65 }, { "p3_m7", 85 } } },
        { "hats-tremble-attaque", { { "p5_m11", 60 }, { "p6_m11", 70 }, { "p6_m9", 45 } } },
        { "hats-grain-glisse", { { "p5_m12", 65 }, { "p6_m12", 65 }, { "p5_m7", 90 } } },
    };
    for (const auto& k : usine::kits())
        if (juce::String (k.id) == "fumee")
        {
            const auto g = groove (juce::String::fromUTF8 (k.famille), k.id);
            int n = 0;
            for (const auto& q : pas)
            {
                const auto tas_p = std::make_unique<PluginProcessor>();
                auto& p = *tas_p;
                p.chargerKit (k);
                for (const auto& [id, v] : q.v)
                    regler (p, id, v);
                ecrireWav (dossier.getChildFile (juce::String (n++) + "-" + q.nom + ".wav"), rendre (p, coupsDe (g, 2), g.bpm, 2.0 * (double) std::strlen (g.l[0].pas) * 0.25 * 60.0 / g.bpm, 48000.0, 256, g.num, g.den), 48000.0);
            }
        }
    return 0;
}

/** Le meme groove, le kit d'origine puis varie de plus en plus : de quoi juger le de a l'oreille. */
int variations (const juce::File& dossier, const juce::String& idKit)
{
    dossier.createDirectory();
    for (const auto& k : usine::kits())
        if (idKit == k.id)
        {
            const auto tas_p = std::make_unique<PluginProcessor>();
            auto& p = *tas_p;
            const auto g = groove (juce::String::fromUTF8 (k.famille), k.id);
            const double s = 2.0 * (double) std::strlen (g.l[0].pas) * 0.25 * 60.0 / g.bpm;
            int n = 0;
            for (float e : { 0.0f, 20.0f, 50.0f, 100.0f })
            {
                p.chargerKit (k);
                auto* q = p.apvts.getParameter ("varier_ecart");
                q->setValueNotifyingHost (q->convertTo0to1 (e));
                std::vector<int> tout (nbPistes);
                std::iota (tout.begin(), tout.end(), 0);
                if (e > 0.0f)
                    p.varier (tout, 2026);
                ecrireWav (dossier.getChildFile (idKit + "-" + juce::String (n++) + "-ecart-" + juce::String ((int) e) + ".wav"), rendre (p, coupsDe (g, 2), g.bpm, s, 48000.0, 256, g.num, g.den), 48000.0);
            }
        }
    return 0;
}

/** Une position de potard infinie fait dessiner un arc sans fin : l'hote plante (0.7.0, le Clipper du kick).
    Verifie avant de peindre, sinon le test lui-meme ne rend jamais la main. */
void testPotards()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* e = dynamic_cast<PluginEditor*> (ed.get());
    juce::StringArray fautifs;
    int vus = 0;
    const std::function<void (juce::Component&)> visiter = [&] (juce::Component& parent) {
        for (auto* enfant : parent.getChildren())
        {
            if (auto* s = dynamic_cast<juce::Slider*> (enfant))
            {
                ++vus;
                const double a = s->getMinimum(), b = s->getMaximum();
                bool ok = true;
                for (int i = 0; i <= 20; ++i)
                {
                    const double x = s->valueToProportionOfLength (a + (b - a) * i / 20.0);
                    ok = ok && std::isfinite (x) && x >= 0.0 && x <= 1.0;
                    const double v = s->proportionOfLengthToValue (i / 20.0);
                    ok = ok && std::isfinite (v) && v >= a - 1.0e-6 && v <= b + 1.0e-6;
                }
                // la souris doit pouvoir atteindre autre chose que les bouts
                const double milieu = s->proportionOfLengthToValue (0.5);
                ok = ok && (b <= a || (milieu > a && milieu < b));
                if (! ok)
                    fautifs.addIfNotAlreadyThere (s->getTooltip().isEmpty() ? s->getName() : s->getTooltip());
            }
            visiter (*enfant);
        }
    };
    visiter (*e);
    verifier (vus > 50 && fautifs.isEmpty(), "potards : la course de chacun reste entre 0 et 1 (" + juce::String (vus) + " vus) " + fautifs.joinIntoString (" | "));
    if (! fautifs.isEmpty())
    {
        p.editorBeingDeleted (e);
        return;
    }
    // Chaque kit d'usine, page Son ouverte sur son kick : elle se dessine
    for (const auto& k : usine::kits())
    {
        p.chargerKit (k);
        e->choisirPiste (0);
        e->montrer (PluginEditor::son);
        e->battre();
        e->createComponentSnapshot (e->getLocalBounds(), true, 0.5f);
    }
    p.editorBeingDeleted (e);
    verifier (true, "potards : la page Son se dessine pour le kick de chaque kit d'usine");
}

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0); // un plantage ne doit pas avaler les dernieres lignes
    juce::ScopedJuceInitialiser_GUI juceVivant;
    // Les dossiers de samples de la machine ne se melent pas aux tests
    struct Donnees
    {
        juce::File f = juce::File::createTempFile ("donnees");
        Donnees()
        {
           #if JUCE_WINDOWS
            _putenv_s ("DROZ_DONNEES", f.getFullPathName().toRawUTF8());
           #else
            setenv ("DROZ_DONNEES", f.getFullPathName().toRawUTF8(), 1);
           #endif
        }
        ~Donnees() { f.deleteRecursively(); }
    } donnees;
    if (argc >= 3 && juce::String (argv[1]) == "rendus")
        return rendus (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]), argc > 3 ? argv[3] : "");
    if (argc >= 3 && juce::String (argv[1]) == "captures")
        return captures (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]), argc > 3 ? argv[3] : "");
    if (argc >= 3 && juce::String (argv[1]) == "apercu-macros")
        return apercuMacros (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
    if (argc >= 4 && juce::String (argv[1]) == "variations")
        return variations (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]), argv[3]);
    if (argc >= 2 && juce::String (argv[1]) == "macros")
        return testMacros (true), echecs;
    if (argc >= 2 && juce::String (argv[1]) == "mesures")
        return mesures (argc > 2 ? juce::String (argv[2]).getIntValue() : 24);
    if (argc >= 3 && juce::String (argv[1]) == "carte")
        return carte (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
    if (argc >= 2 && juce::String (argv[1]) == "fusion")
        return testsFusion (argc > 2 ? argv[2] : "");
    if (argc >= 2 && juce::String (argv[1]) == "potards")
        return testPotards(), echecs;
    const bool sansFusion = argc >= 2 && juce::String (argv[1]) == "sons";
    testCases();
    testStyles();
    testFil();
    testPromenade();
    testSons();
    testMacros (false);
    testAffichage();
    testKits();
    testBlocs();
    testSilence();
    testNotes();
    testLien();
    testChoke();
    testSorties();
    testEtat();
    testSample();
    testTonalite();
    testRobustesse();
    testPresnareCalee();
    testElan();
    testCarte();
    testDe();
    testDossiers();
    testPotards();
    if (! sansFusion)
        echecs += testsFusion ("");
    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
