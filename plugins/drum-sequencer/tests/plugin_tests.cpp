// Tests du plugin entier (synchro hote, note-off, boucle, reproductibilite, rendu WAV d'ecoute).
// Lances par ctest sous le nom drum-sequencer_plugin. Argument facultatif : dossier ou ecrire les WAV.
#include "PluginProcessor.h"
#include "Presets.h"

#include <algorithm>
#include <cstdio>
#include <tuple>
#include <map>
#include <set>
#include <vector>

namespace
{
int echecs = 0;

void verifier (bool ok, const char* nom, const juce::String& detail = {})
{
    std::printf ("  %s  %s %s\n", ok ? "OK   " : "ECHEC", nom, detail.toRawUTF8());
    if (! ok)
        ++echecs;
}

struct Tete final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setTimeSignature (TimeSignature { 4, 4 });
        info.setPpqPosition (ppq);
        info.setIsPlaying (joue);
        return info;
    }
    double bpm = 120.0, ppq = 0.0;
    bool joue = true;
};

struct Ev
{
    int64_t sample;
    int canal, note, vel;
    bool on;
    bool operator== (const Ev& o) const { return sample == o.sample && canal == o.canal && note == o.note && vel == o.vel && on == o.on; }
};

struct Banc
{
    explicit Banc (int bloc = 512, double sr = 48000.0) : bloc (bloc), sr (sr)
    {
        plugin.reset (static_cast<PluginProcessor*> (createPluginFilter()));
        plugin->setPlayHead (&tete);
        plugin->setRateAndBufferSizeDetails (sr, bloc);
        plugin->prepareToPlay (sr, bloc);
    }

    void regler (const juce::String& id, float v)
    {
        auto* p = plugin->apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (v));
    }

    void jouer (int64_t samples, juce::AudioBuffer<float>* rendu = nullptr)
    {
        juce::AudioBuffer<float> audio (2, bloc);
        juce::MidiBuffer midi;
        for (int64_t fait = 0; fait < samples;)
        {
            const int n = static_cast<int> (std::min<int64_t> (bloc, samples - fait));
            audio.setSize (2, n, false, false, true);
            midi.clear();
            plugin->processBlock (audio, midi);
            if (rendu != nullptr)
                for (int c = 0; c < 2; ++c)
                    rendu->copyFrom (c, static_cast<int> (fait), audio, c, 0, n);
            collecter (midi, n);
            if (tete.joue)
            {
                // Comme un hote : position calculee depuis un compte d'echantillons, sans derive d'addition.
                if (tete.ppq != dernierPpq || tete.bpm != bpmBase)
                    ppqBase = tete.ppq, bpmBase = tete.bpm, echantillons = 0;
                echantillons += n;
                tete.ppq = dernierPpq = ppqBase + static_cast<double> (echantillons) * bpmBase / (sr * 60.0);
            }
            fait += n;
        }
    }

    void collecter (const juce::MidiBuffer& midi, int n)
    {
        int dernier = -1;
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (meta.samplePosition < dernier || meta.samplePosition < 0 || meta.samplePosition >= n)
                desordre = true;
            dernier = meta.samplePosition;
            if (m.isController())
                dernierCC[(size_t) m.getControllerNumber()] = m.getControllerValue();
            if (m.isController())
                ccs.push_back ({ position + meta.samplePosition, m.getControllerNumber() });
            if (! m.isNoteOnOrOff())
                continue;
            const Ev e { position + meta.samplePosition, m.getChannel(), m.getNoteNumber(), m.getVelocity(), m.isNoteOn() };
            evs.push_back (e);
            const auto cle = std::make_pair (e.canal, e.note);
            if (e.on)
            {
                if (actives.count (cle))
                    doubleOn = true;
                actives.insert (cle);
            }
            else
                actives.erase (cle); // un note-off de trop est sans danger (arret, saut)
        }
        position += n;
    }

    std::array<int, 128> dernierCC {}; // derniere valeur recue par numero de CC

    std::vector<Ev> onsEntre (int64_t de, int64_t a) const
    {
        std::vector<Ev> out;
        for (const auto& e : evs)
            if (e.on && e.sample >= de && e.sample < a)
                out.push_back ({ e.sample - de, e.canal, e.note, e.vel, true });
        return out;
    }

    int bloc;
    double sr;
    Tete tete;
    std::vector<std::pair<int64_t, int>> ccs; // CC recus (echantillon, numero)
    std::unique_ptr<PluginProcessor> plugin;
    std::vector<Ev> evs;
    std::set<std::pair<int, int>> actives;
    int64_t position = 0, echantillons = 0;
    double ppqBase = 0.0, bpmBase = 0.0, dernierPpq = -1.0;
    bool desordre = false, doubleOn = false;
};

void testArret()
{
    Banc b;
    b.jouer (48000 * 4);
    int ons = 0, canal10 = 0, kick = 0;
    for (const auto& e : b.evs)
        if (e.on)
        {
            ++ons;
            canal10 += e.canal == 10;
            kick += e.note == 36;
        }
    b.tete.joue = false;
    b.jouer (512 * 4);
    verifier (ons > 30 && canal10 == ons && kick > 0, "notes jouees", juce::String (ons) + " notes sur le canal 10, dont " + juce::String (kick) + " kicks");
    verifier (b.actives.empty() && ! b.doubleOn, "note-off a l'arret", juce::String ((int) b.actives.size()) + " note(s) encore active(s)");
    verifier (! b.desordre, "evenements tries et dans le bloc");

    const auto premiers = b.onsEntre (0, 48000);
    b.tete.ppq = 0.0;
    b.tete.joue = true;
    const auto depart = b.position;
    b.jouer (48000);
    verifier (b.onsEntre (depart, depart + 48000) == premiers, "relecture depuis le debut : meme sequence");
}

void testBoucle()
{
    Banc b (300);
    const double fin = 8.0, spb = 48000.0 * 60.0 / 120.0;
    std::vector<int64_t> debuts;
    for (int passage = 0; passage < 3; ++passage)
    {
        b.tete.ppq = 0.0;
        debuts.push_back (b.position);
        b.jouer (static_cast<int64_t> (fin * spb));
    }
    const auto len = static_cast<int64_t> (fin * spb);
    const auto x = b.onsEntre (debuts[0], debuts[0] + len), y = b.onsEntre (debuts[1], debuts[1] + len), z = b.onsEntre (debuts[2], debuts[2] + len);
    b.tete.joue = false;
    b.jouer (300);
    verifier (x == y && y == z && ! x.empty(), "boucle : chaque passage rejoue la meme sequence", juce::String ((int) x.size()) + " notes par passage");
    verifier (b.actives.empty() && ! b.doubleOn, "boucle : aucune note bloquee");
}

void testReproductible()
{
    auto rendu = [] (int bloc, int graine) {
        Banc b (bloc);
        b.regler ("graine", (float) graine);
        b.regler ("style", 6.0f);
        b.jouer (48000 * 6);
        return b.evs;
    };
    const auto a = rendu (512, 77), b = rendu (512, 77), c = rendu (64, 77), d = rendu (512, 78);
    auto ons = [] (const std::vector<Ev>& v) {
        std::vector<Ev> o;
        for (const auto& e : v)
            if (e.on)
                o.push_back (e);
        return o;
    };
    verifier (ons (a) == ons (b), "meme graine, memes reglages : memes notes MIDI");
    verifier (ons (a) == ons (c), "taille de bloc 64 ou 512 : memes notes, au meme echantillon");
    verifier (ons (a) != ons (d), "une autre graine change le groove");
}

void testMuet()
{
    Banc b;
    b.regler ("muet_1", 1.0f);
    b.jouer (48000 * 4);
    int kick = 0;
    for (const auto& e : b.evs)
        kick += e.on && e.note == 36;
    verifier (kick == 0, "piste coupee : plus aucun kick");
}

void testTempoExtremes()
{
    Banc b (128);
    b.tete.bpm = 999.0;
    b.jouer (48000);
    b.tete.bpm = 20.0;
    b.jouer (48000);
    b.tete.joue = false;
    b.jouer (128);
    verifier (b.actives.empty(), "tempos extremes (999 puis 20) : aucune note bloquee");
}


/** Moments des coups (le toucher, lui, varie a chaque passage selon l'ecart de velocite). */
std::vector<int64_t> moments (const std::vector<Ev>& v)
{
    std::vector<int64_t> out;
    for (const auto& e : v)
        out.push_back (e.sample);
    return out;
}

std::vector<Ev> notesDe (const std::vector<Ev>& v, int note)
{
    std::vector<Ev> out;
    for (const auto& e : v)
        if (e.note == note)
            out.push_back (e);
    return out;
}

void testEdition()
{
    // Effacer tous les kicks a la main (A et B), puis annuler : ils reviennent.
    Banc b, ref;
    for (auto* x : { &b, &ref }) // sans courbes de pitch : la note 36 n'est que le kick
        while (x->plugin->courbes().nb > 0)
            x->plugin->supprimerCourbe (0);
    const int64_t cycle = 48000 * 8; // 4 mesures a 120 BPM
    ref.jouer (4 * cycle);
    b.jouer (cycle);
    const auto avant = notesDe (b.onsEntre (0, cycle), 36);
    b.plugin->debutGeste();
    for (int ab = 0; ab < 2; ++ab)
        for (int s = 0; s < 16; ++s)
            b.plugin->ecrirePas (ab, 0, s, dds::Pas {});
    b.jouer (cycle);
    verifier (! avant.empty() && notesDe (b.onsEntre (cycle, 2 * cycle), 36).empty(), "edition : kicks effaces a la main, plus aucun kick");
    b.plugin->annuler();
    b.jouer (cycle);
    verifier (notesDe (b.onsEntre (2 * cycle, 3 * cycle), 36) == notesDe (ref.onsEntre (2 * cycle, 3 * cycle), 36), "annuler : les kicks reviennent, identiques");
    b.plugin->retablir();
    b.jouer (cycle);
    verifier (notesDe (b.onsEntre (3 * cycle, 4 * cycle), 36).empty(), "retablir : de nouveau effaces", juce::String ((int) notesDe (b.onsEntre (3 * cycle, 4 * cycle), 36).size()) + " kicks a " + juce::String (notesDe (b.onsEntre (3 * cycle, 4 * cycle), 36).empty() ? -1.0 : (double) notesDe (b.onsEntre (3 * cycle, 4 * cycle), 36)[0].sample / 24000.0) + " noires, annulations " + juce::String (b.plugin->peutRetablir() ? 1 : 0));
}

void testVerrou()
{
    Banc b, ref;
    for (auto* x : { &b, &ref }) // sans courbes de pitch : la note 36 n'est que le kick
        while (x->plugin->courbes().nb > 0)
            x->plugin->supprimerCourbe (0);
    const int64_t cycle = 48000 * 8;
    b.regler ("dose", 5.0f);
    b.plugin->verrouiller (0, true);
    ref.plugin->verrouiller (0, true);
    b.jouer (cycle);
    ref.jouer (2 * cycle);
    b.plugin->muter();
    b.jouer (cycle);
    const auto attendu = notesDe (ref.onsEntre (cycle, 2 * cycle), 36);
    verifier (! attendu.empty() && moments (notesDe (b.onsEntre (cycle, 2 * cycle), 36)) == moments (attendu)
                  && b.onsEntre (cycle, 2 * cycle) != ref.onsEntre (cycle, 2 * cycle),
              "verrou : la mutation ne touche pas le kick verrouille");
}

void testArc()
{
    // Arc sur 8 mesures : le groove bouge, et reste le meme quelle que soit la taille de bloc.
    const int64_t n = 48000 * 16; // 8 mesures a 120 BPM
    Banc sans, avec (512), avec64 (64);
    avec.regler ("arc", 1.0f);
    avec64.regler ("arc", 1.0f);
    sans.jouer (n);
    avec.jouer (n);
    avec64.jouer (n);
    verifier (avec.onsEntre (0, n) != sans.onsEntre (0, n), "arc : le groove change au fil des mesures");
    verifier (avec.onsEntre (0, n) == avec64.onsEntre (0, n), "arc : memes notes en blocs de 64 ou 512");
    verifier (avec.actives.empty() || ! avec.doubleOn, "arc : aucune note doublee");
}

void testExport()
{
    // L'export MIDI rejoue exactement ce qui joue : memes notes, memes velocites, au meme moment.
    for (const int cas : { 0, 1, 2, 3, 4, 5 })
    {
        const bool arc = cas == 1 || cas == 5;
        Banc b;
        if (cas == 5)
            b.regler ("evolution", 60.0f); // evolution + arc, sur 4 cycles
        b.regler ("style", 6.0f);
        b.regler ("mesure", cas == 3 ? 1.0f : (cas == 4 ? 4.0f : 0.0f)); // 12/8 ternaire, 7/8
        if (cas == 4)
            b.plugin->reglerLongueur (5, 12); // polymetrie : hat 2 sur 12 pas
        b.regler ("arc", arc ? 1.0f : 0.0f);
        b.regler ("vitesse", cas == 2 ? 2.0f : 1.0f); // double-time
        b.tete.bpm = 120.0;
        b.plugin->hostBpm = 120.0;
        PluginProcessor::OptionsExport o;
        o.cycles = cas == 5 ? 4 : 2;
        auto notes = b.plugin->notesExport (o);
        const auto fenetre = static_cast<int64_t> (b.plugin->longueurExport (o) * 24000.0 + 0.5); // noires du DAW a 120 BPM
        b.jouer (fenetre);
        auto joues = b.onsEntre (0, fenetre);
        std::sort (notes.begin(), notes.end(), [] (const auto& p, const auto& q) { return std::tie (p.debut, p.note, p.vel) < std::tie (q.debut, q.note, q.vel); });
        std::sort (joues.begin(), joues.end(), [] (const auto& p, const auto& q) { return std::tie (p.sample, p.note, p.vel) < std::tie (q.sample, q.note, q.vel); });
        bool pareil = notes.size() == joues.size();
        for (size_t i = 0; pareil && i < notes.size(); ++i)
        {
            const auto& e = joues[i];
            const auto& x = notes[i];
            pareil = std::abs (static_cast<double> (e.sample) - x.debut * 24000.0) <= 1.0 && e.vel == x.vel && e.note == x.note;
        }
        static const char* const noms[] = { "export MIDI = lecture", "export MIDI = lecture (avec arc)", "export MIDI = lecture (double-time)",
                                            "export MIDI = lecture (12/8 ternaire)", "export MIDI = lecture (7/8, hat 2 sur 12 pas)",
                                            "export MIDI = lecture (evolution 60 % + arc, 4 cycles)" };
        verifier (pareil, noms[cas],
                  juce::String ((int) notes.size()) + " notes exportees, " + juce::String ((int) joues.size()) + " jouees");
        juce::MidiFile f;
        juce::MemoryInputStream flux (b.plugin->midiExport (o), true);
        verifier (f.readFrom (flux) && f.getNumTracks() == 1, "export : fichier .mid relisible");
    }
}

void testGroove()
{
    // Groove importe : un clip dont les contretemps sont en retard d'un tiers de pas et plus forts.
    juce::MidiMessageSequence seq;
    for (int k = 0; k < 64; ++k)
    {
        const double t = k * 240.0 + (k % 2 == 1 ? 80.0 : 0.0); // 960 PPQ : un pas = 240
        seq.addEvent (juce::MidiMessage::noteOn (10, 42, (juce::uint8) (k % 2 == 1 ? 120 : 60)), t);
        seq.addEvent (juce::MidiMessage::noteOff (10, 42), t + 60.0);
    }
    juce::MidiFile f;
    f.setTicksPerQuarterNote (960);
    f.addTrack (seq);
    const auto fichier = juce::File::createTempFile (".mid");
    {
        juce::FileOutputStream out (fichier);
        f.writeTo (out);
    }
    Banc b;
    b.regler ("style", 6.0f);
    PluginProcessor::OptionsExport o;
    const auto avant = b.plugin->notesExport (o);
    const auto err = b.plugin->importerGroove (fichier);
    fichier.deleteFile();
    const auto& ed = b.plugin->editions();
    verifier (err.isEmpty() && ed.groove == 1 && std::abs (ed.grooveDecal[1] - 1.0f / 3.0f) < 0.01f && std::abs (ed.grooveDecal[0]) < 0.01f
                  && ed.grooveVel[1] > 0.2f && ed.grooveVel[0] < -0.2f,
              "groove : retard et toucher lus dans le clip", err);
    const auto apres = b.plugin->notesExport (o);
    int decales = 0, contretemps = 0;
    for (const auto& n : apres)
    {
        const double pas = n.debut * 4.0;
        const double frac = pas - std::floor (pas);
        if (static_cast<int64_t> (std::floor (pas)) % 2 == 1)
        {
            ++contretemps;
            decales += frac > 0.2 ? 1 : 0;
        }
    }
    verifier (apres.size() == avant.size() && contretemps > 0 && decales * 10 >= contretemps * 9, "groove : les contretemps sont joues en retard",
              juce::String (decales) + " sur " + juce::String (contretemps));
    b.plugin->retirerGroove();
    const auto sans = b.plugin->notesExport (o);
    bool pareil = sans.size() == avant.size();
    for (size_t i = 0; pareil && i < sans.size(); ++i)
        pareil = std::abs (sans[i].debut - avant[i].debut) < 1e-9 && sans[i].vel == avant[i].vel;
    verifier (pareil, "groove retire : le groove d'origine revient");
}

void testAnciensEtats()
{
    // Une memoire rangee par la 0.4-0.5 (sans les reglages 0.6) se relit, avec les valeurs par defaut.
    dds::Instantane x;
    for (int i = 0; i < dds::nbValeurs05; ++i)
        x.val[i] = static_cast<float> (i + 1);
    juce::MemoryBlock mb;
    mb.append (x.val, sizeof (float) * dds::nbValeurs05);
    mb.append (x.decalage, sizeof (x.decalage));
    dds::Editions06 e06;
    e06.def[0][4][3] = 1;
    e06.pas[0][4][3] = dds::note (77);
    mb.append (&e06, offsetof (dds::Editions06, fillVerrou));
    dds::Instantane y;
    const bool ok = dds::lireInstantane (mb.getData(), mb.getSize(), y);
    verifier (ok && y.val[dds::vArc] == static_cast<float> (dds::vArc + 1) && y.val[dds::vDialogue] == 40.0f && y.val[dds::vVarChangent] == 1.0f
                  && y.ed.varVerrou == -1 && y.ed.groove == 0 && y.val[dds::vMesure] == 0.0f && y.ed.def[0][4][3] == 1 && y.ed.pas[0][4][3].vel == 77,
              "memoire 0.5 relue (reglages 0.6 par defaut)");
}

void testMemoire()
{
    // Memoire rappelee en pleine lecture : bascule a la mesure suivante, puis joue exactement le pattern range.
    const int64_t mesure = 96000; // 120 BPM
    Banc ref;
    ref.jouer (mesure * 4);
    Banc b;
    b.plugin->rangerMemoire (0);
    b.plugin->choisirStyle (6);
    b.regler ("bascule", 1.0f); // mesure
    b.jouer (mesure * 3 / 2);
    b.plugin->rappelerMemoire (0);
    verifier (b.plugin->memoireEnAttente.load() == 0, "memoire : en attente pendant la lecture");
    b.jouer (mesure * 4 - mesure * 3 / 2);
    verifier (b.onsEntre (2 * mesure, 4 * mesure) == ref.onsEntre (2 * mesure, 4 * mesure)
                  && b.onsEntre (mesure, 2 * mesure) != ref.onsEntre (mesure, 2 * mesure),
              "memoire : bascule pile au debut de la mesure suivante");
    b.plugin->synchroniser();
    verifier (b.plugin->memoireEnAttente.load() == -1 && b.plugin->memoireActive.load() == 0, "memoire : basculee");
    verifier (static_cast<int> (b.plugin->apvts.getRawParameterValue ("style")->load()) == 0, "memoire : les parametres suivent");
    b.jouer (mesure * 2);
    verifier (b.actives.empty() || ! b.doubleOn, "memoire : aucune note doublee");
}

void rendreWav (const juce::File& dossier)
{
    // Rendu d'ecoute (batterie d'esquisse) : 8 mesures a 140 BPM, Trap puis House.
    // 0.16 : aussi Drill UK (caisse sur 2.4 et 4.3) et Psytrance (kick sur tous les temps)
    for (const auto& [rang, nom] : { std::pair<int, const char*> { 0, "trap" }, { 6, "house" }, { 1, "drill" }, { 21, "psytrance" }, { 34, "afro-house" } })
    {
        Banc b (512, 48000.0);
        b.tete.bpm = rang == 0 ? 140.0 : (rang == 1 ? 142.0 : (rang == 21 ? 145.0 : (rang == 34 ? 122.0 : 124.0)));
        b.regler ("style", (float) rang);
        b.regler ("ecoute", 1.0f);
        b.regler ("volume_ecoute", -6.0f);
        const auto n = static_cast<int> (48000.0 * 32 * 60.0 / b.tete.bpm);
        juce::AudioBuffer<float> rendu (2, n);
        b.jouer (n, &rendu);
        float pic = 0.0f;
        bool fini = true;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                pic = std::max (pic, std::abs (rendu.getSample (c, i)));
                fini = fini && std::isfinite (rendu.getSample (c, i));
            }
        verifier (fini && pic > 0.05f && pic <= 1.0f, "ecoute", juce::String (nom) + juce::String::formatted (" : pic %.2f", pic));
        if (dossier != juce::File())
        {
            dossier.createDirectory();
            const auto f = dossier.getChildFile (juce::String ("drum-sequencer-") + nom + ".wav");
            f.deleteFile();
            juce::WavAudioFormat wav;
            if (auto flux = f.createOutputStream())
                if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (flux.get(), 48000.0, 2, 24, {}, 0)))
                {
                    flux.release();
                    w->writeFromAudioSampleBuffer (rendu, 0, n);
                }
        }
    }
}
} // namespace

int rangStyle (const char* nom)
{
    for (int i = 0; i < dds::catalogue().nb; ++i)
        if (std::strcmp (dds::styleDuRang (i).nom, nom) == 0)
            return i;
    return 0;
}

void testHauteur()
{
    using C = PluginProcessor::ChampPiste;
    // 0.31 : avec la carte Droz Drum Machine (defaut), la hauteur ne change jamais la note : chaque coup reste
    // sur l'element de sa piste (en Dubstep, le 2e hat descendu de 6 demi-tons sortait en caisse 38)
    {
        Banc b;
        b.tete.bpm = 140.0;
        b.regler ("style", (float) rangStyle ("Dubstep"));
        for (int v = 1; v <= dds::nbPistes; ++v)
            if (v != 6)
                b.regler ("muet_" + juce::String (v), 1.0f); // seul le 2e hat (piste 6) joue
        for (int v = dds::nbPistes; v < dds::maxPistes; ++v)
            b.plugin->basculerMuet (v);
        b.jouer (48000 * 14);
        const auto ons = b.onsEntre (0, 48000 * 14);
        int hors = 0;
        for (const auto& e : ons)
            hors += e.note == 44 ? 0 : 1;
        const bool surKit = ! ons.empty() && hors == 0;
        verifier (surKit, "hauteur : carte de kit, notes de l'element", juce::String (hors) + " notes hors du kit");
    }
    // Notes : la hauteur decale la note ; l'export rejoue la lecture.
    {
        Banc b;
        b.plugin->carteNotes = 0; // carte GM : la hauteur decale la note (une carte de kit garde la note de l'element)
        b.regler ("style", (float) rangStyle ("Afro house"));
        b.regler ("complexite", 80.0f);
        b.plugin->hostBpm = 120.0;
        PluginProcessor::OptionsExport o;
        const auto notes = b.plugin->notesExport (o);
        const auto kit = dds::kitDu (dds::styleDuRang (rangStyle ("Afro house")));
        int decalees = 0;
        for (const auto& n : notes)
            decalees += n.note != kit.note[n.piste];
        verifier (decalees > 0, "hauteur : percus melodiques sur d'autres notes", juce::String (decalees) + " notes decalees");

        // CC : la note reste celle du pad, un CC porte la hauteur juste avant
        for (int v = 8; v < 12; ++v)
            b.plugin->reglerPiste (v, C::sortiePitch, 1);
        b.plugin->reglerPiste (10, C::ccPitch, 20);
        const auto n2 = b.plugin->notesExport (o);
        int fixes = 0, avecCC = 0, total = 0;
        for (const auto& n : n2)
            if (n.piste >= 8)
            {
                ++total;
                fixes += n.note == kit.note[n.piste];
                avecCC += n.cc >= 0;
            }
        b.tete.bpm = 120.0;
        const auto fenetre = static_cast<int64_t> (b.plugin->longueurExport (o) * 24000.0 + 0.5);
        b.jouer (fenetre);
        int ccJoues = 0;
        for (const auto& c : b.ccs) // CC de hauteur seulement (pas ceux des courbes)
            ccJoues += c.first < fenetre && (c.second == 20 || c.second == 110 || c.second == 111 || c.second == 113);
        verifier (fixes == total && avecCC > 0 && ccJoues == avecCC, "hauteur en CC : note fixe + CC avant la note",
                  juce::String (avecCC) + " CC exportes, " + juce::String (ccJoues) + " joues");
    }
    // Solo : seules les pistes en solo jouent ; le clip d'une piste reste complet.
    {
        Banc b;
        b.regler ("style", 6.0f);
        b.plugin->reglerPiste (0, C::solo, 1);
        PluginProcessor::OptionsExport o;
        bool queKick = true;
        const auto notes = b.plugin->notesExport (o);
        for (const auto& n : notes)
            queKick = queKick && n.piste == 0;
        o.piste = 4;
        verifier (queKick && ! notes.empty() && ! b.plugin->notesExport (o).empty(), "solo : les autres pistes se taisent");
    }
    // Etat 0.7 (12 pistes, pas sans hauteur) relu et converti.
    {
        dds::Instantane x;
        for (int i = 0; i < dds::nbValeurs07; ++i)
            x.val[i] = 0.0f;
        juce::MemoryBlock mb;
        mb.append (x.val, sizeof (float) * dds::nbValeurs07);
        mb.append (x.decalage, sizeof (x.decalage));
        auto e07 = std::make_unique<dds::Editions07>();
        e07->def[1][9][20] = 1;
        e07->pas[1][9][20] = dds::note (66);
        e07->longueur[5] = 12;
        mb.append (e07.get(), sizeof (dds::Editions07));
        dds::Instantane y;
        const bool ok = dds::lireInstantane (mb.getData(), mb.getSize(), y);
        verifier (ok && y.ed.def[1][9][20] == 1 && y.ed.pas[1][9][20].vel == 66 && ! y.ed.pas[1][9][20].aPt && y.ed.longueur[5] == 12
                      && y.val[dds::vGamme] == 0.0f,
                  "memoire 0.7 relue (pas sans hauteur convertis)");
    }
}

void testCourbes()
{
    // Les courbes CC du style partent en lecture comme dans l'export (meme pas, memes valeurs).
    for (const char* style : { "Trap", "Techno", "Afro house" })
    {
        Banc b;
        b.regler ("style", (float) rangStyle (style));
        b.plugin->choisirStyle (rangStyle (style));
        b.plugin->hostBpm = 120.0;
        b.tete.bpm = 120.0;
        PluginProcessor::OptionsExport o;
        const auto ex = b.plugin->ccExport (o);
        const auto fenetre = static_cast<int64_t> (b.plugin->longueurExport (o) * 24000.0 + 0.5);
        b.jouer (fenetre);
        std::vector<std::pair<int64_t, int>> joues;
        for (const auto& c : b.ccs)
            if (c.first < fenetre)
                joues.push_back (c);
        bool pareil = ! ex.empty() && ex.size() == joues.size();
        for (size_t i = 0; pareil && i < ex.size(); ++i)
            pareil = std::abs (static_cast<double> (joues[i].first) - ex[i].debut * 24000.0) <= 1.0 && joues[i].second == ex[i].cc;
        verifier (pareil && b.plugin->courbes().nb >= 2, (juce::String ("courbes CC : lecture = export (") + style + ")").toRawUTF8(),
                  juce::String ((int) ex.size()) + " CC exportes, " + juce::String ((int) joues.size()) + " joues");
    }
}

void testBibliotheque()
{
    // Style par groupe et presets de la bibliotheque commune : un pattern enregistre puis recharge rend exactement
    // le meme jeu ; il ne touche pas aux sons ; le cadenas des reglages les garde ; une fiche son revient.
    const int64_t mesure = 96000;
    Banc b;
    b.plugin->choisirStyle (3);
    b.plugin->reglerStyleGroupe (1, 10);
    verifier (b.plugin->styleGroupe (1) == 10 && b.plugin->styleGroupe (0) == -1, "groupes : style des hats change seul");
    const auto pattern = b.plugin->presetPattern();
    verifier (! pattern.empty(), "bibliotheque : pattern ecrit");
    b.jouer (mesure * 4);
    const auto ref = b.onsEntre (0, 4 * mesure);
    b.plugin->choisirStyle (7);
    b.plugin->muter();
    verifier (b.plugin->chargerPresetPattern (pattern), "bibliotheque : pattern recharge");
    verifier (b.plugin->styleGroupe (1) == 10, "bibliotheque : le style des groupes revient");
    verifier (! b.plugin->chargerPresetPattern ("pas du base64 valable"), "bibliotheque : preset illisible refuse sans planter");
    b.plugin->synchroniser();
    Banc c;
    c.plugin->setStateInformation (nullptr, 0);
    juce::MemoryBlock etat;
    b.plugin->getStateInformation (etat);
    c.plugin->setStateInformation (etat.getData(), (int) etat.getSize());
    c.jouer (mesure * 4);
    verifier (c.onsEntre (0, 4 * mesure) == ref, "bibliotheque : le pattern recharge joue pareil");

    // 0.37 : noms des parametres pilotes par les courbes, gardes dans l'etat
    {
        b.plugin->nomsCourbes[0] = juce::String::fromUTF8 ("Filtre ouvert");
        b.plugin->nomsCourbes[2] = "Macro 3";
        juce::MemoryBlock e2;
        b.plugin->getStateInformation (e2);
        Banc d;
        d.plugin->setStateInformation (e2.getData(), (int) e2.getSize());
        verifier (d.plugin->nomsCourbes[0] == juce::String::fromUTF8 ("Filtre ouvert") && d.plugin->nomsCourbes[1].isEmpty()
                      && d.plugin->nomsCourbes[2] == "Macro 3",
                  "courbes : les noms « vers… » sont gardes dans l'etat");
    }

    // format neutre : des pistes et des pas
    const auto r = b.plugin->rythmeNeutre();
    verifier (! r.pistes.empty() && r.pasParTemps * r.tempsParMesure == (int) r.pistes.front().velocites.size(),
              "bibliotheque : rythme neutre lisible par les autres plugins");
    droz::biblio::Rythme relu;
    verifier (droz::biblio::lireRythme (droz::biblio::ecrireRythme (r), relu) && relu.pistes.size() == r.pistes.size(),
              "bibliotheque : rythme neutre relu");

    // fiche son : les notes des pistes
    const auto sons = b.plugin->presetSons();
    auto* swing = b.plugin->apvts.getParameter ("swing");
    Banc d;
    verifier (d.plugin->chargerPresetSons (sons) && d.plugin->presetSons() == sons, "bibliotheque : fiche son rechargee");
    verifier (! d.plugin->chargerPresetSons ("rien=1"), "bibliotheque : fiche son vide refusee");

    // cadenas des reglages : le swing d'avant reste
    if (swing != nullptr)
    {
        swing->setValueNotifyingHost (0.0f);
        const auto sansSwing = b.plugin->presetPattern();
        swing->setValueNotifyingHost (0.8f);
        b.plugin->cadenas.reglages = true;
        b.plugin->chargerPresetPattern (sansSwing);
        verifier (swing->getValue() > 0.7f, "bibliotheque : cadenas R garde les reglages");
        b.plugin->cadenas.reglages = false;
        b.plugin->chargerPresetPattern (sansSwing);
        verifier (swing->getValue() < 0.1f, "bibliotheque : sans cadenas, les reglages du preset reviennent");
    }
}

void testBibliothequeCourbes()
{
    // Motifs > Courbe : la courbe du DS revient a l'identique ; une courbe d'un autre plugin devient un dessin ;
    // la pre-ecoute rend le pattern d'avant.
    Banc b;
    b.plugin->choisirStyle (3);
    {
        auto pr = ds_presets::fabriquer (*b.plugin, droz::biblio::sc::rythme);
        verifier (pr && ! droz::biblio::etiquette (*pr, droz::biblio::cle::style).empty()
                      && ! droz::biblio::etiquette (*pr, droz::biblio::cle::energie).empty()
                      && droz::biblio::etiquette (*pr, droz::biblio::cle::longueur) != "",
                  "bibliotheque : etiquettes communes (style, energie, longueur)");
    }
    {
        // Tablette : « rythme suivant » suit les idees de la bibliotheque
        b.plugin->choisirGroove (3, PluginProcessor::graineIdee (7), 2);
        const int k = b.plugin->ideeDroz();
        b.plugin->choisirGroove (3, PluginProcessor::graineIdee (PluginProcessor::nbIdeesDroz - 1), 2);
        verifier (k == 7 && b.plugin->ideeDroz() == PluginProcessor::nbIdeesDroz - 1, "tablette : l'idee qui joue est reconnue");
    }
    {
        // Grille des scenes de Cosmogony : la memoire rangee est publiee (banque A = Galaxy 1)
        b.plugin->rangerMemoire (3);
        b.plugin->publierScenes();
        droz::boson::Scenes zone;
        auto m = std::make_unique<droz::boson::MemoiresPubliees>();
        verifier (zone.lire (b.plugin->instancePresence(), *m) && m->pleine (0, 3) && ! m->pleine (0, 4),
                  "scenes : memoires publiees pour Cosmogony");
        b.plugin->viderMemoire (3);
    }
    if (b.plugin->courbes().nb == 0)
        b.plugin->ajouterCourbe();
    verifier (b.plugin->courbes().nb > 0, "courbes : au moins une courbe");
    b.plugin->courbeVisee = 0;
    const auto avant = b.plugin->courbes().c[0];
    auto p = ds_presets::fabriquer (*b.plugin, droz::biblio::sc::courbe);
    verifier (p.has_value() && p->format == droz::biblio::format::courbe, "courbes : preset ecrit");
    droz::courbes::Courbe neutre;
    double longueur = 0.0;
    verifier (p && droz::biblio::lireCourbe (p->contenu, neutre, longueur) && neutre.taille() > 0 && longueur > 0.0,
              "courbes : format neutre lisible (Biocycles)");
    b.plugin->courbeAuDe (0);
    if (p)
        ds_presets::charger (*b.plugin, *p);
    const auto apres = b.plugin->courbes().c[0];
    verifier (std::memcmp (&avant, &apres, sizeof (avant)) == 0, "courbes : la courbe revient a l'identique");

    droz::biblio::Preset autre;
    autre.format = droz::biblio::format::courbe;
    droz::courbes::Courbe c;
    c.ajouter (0.0f, 0.0f);
    c.ajouter (0.5f, 1.0f);
    autre.contenu = droz::biblio::ecrireCourbe (c, 16.0);
    ds_presets::charger (*b.plugin, autre);
    verifier (b.plugin->courbes().c[0].forme == dds::courbes::dessin && b.plugin->courbes().c[0].nbPts > 0,
              "courbes : une courbe de Biocycles devient un dessin");

    const auto pattern = b.plugin->presetPattern();
    auto pe = droz::ui::presets::preecoute (*b.plugin, [&b] (const droz::biblio::Preset& x) { ds_presets::charger (*b.plugin, x); });
    auto rythme = ds_presets::fabriquer (*b.plugin, droz::biblio::sc::rythme);
    b.plugin->choisirStyle (9);
    auto autreRythme = ds_presets::fabriquer (*b.plugin, droz::biblio::sc::rythme);
    b.plugin->chargerPresetPattern (pattern);
    const auto ref = b.plugin->presetPattern();
    if (autreRythme)
        pe (*autreRythme);
    verifier (b.plugin->presetPattern() != ref, "pre-ecoute : le preset joue");
    pe (std::nullopt);
    verifier (b.plugin->presetPattern() == ref, "pre-ecoute : le pattern d'avant revient");
    juce::ignoreUnused (rythme);
}

void testDrumMachine()
{
    // 0.29 : avec la carte "Droz Drum Machine" (celle d'un nouveau DS), le DS prend le son et la note de chaque piste
    // de la Drum Machine, et ecrit pour ces sons (un crash sur la piste 9 ne joue plus le shaker).
    Banc b;
    droz::kit::Kits zone;
    droz::kit::Kit k;
    droz::kit::groupesDeDepart (k);
    for (int v = 0; v < 16; ++v)
    {
        auto& p = k.pistes[(size_t) v];
        p.active = 1;
        p.son = v == 8 ? droz::kit::Son::crash : (v == 12 ? droz::kit::Son::triangle : droz::kit::Son::kick);
        p.note = (uint8_t) (v == 8 ? 49 : (v == 12 ? 81 : 36));
        p.groupe = droz::kit::groupeParDefaut (p.son);
    }
    zone.publier (0x123456, droz::boson::Source::drumMachine, k, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    b.plugin->suivreDrumMachine();
    verifier (b.plugin->sonDe (8) == droz::kit::Son::crash && b.plugin->reglagePiste (8, PluginProcessor::ChampPiste::note) == 49
                  && b.plugin->sonDe (12) == droz::kit::Son::triangle && b.plugin->nbPistesActives() == 16,
              "drum machine : le DS suit son kit (son et note par piste)");
    b.plugin->carteNotes = 0;
    k.pistes[8].son = droz::kit::Son::shaker;
    zone.publier (0x123456, droz::boson::Source::drumMachine, k, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    b.plugin->suivreDrumMachine();
    verifier (b.plugin->sonDe (8) == droz::kit::Son::crash, "drum machine : avec une autre carte, le DS ne suit plus");
    zone.quitter (0x123456);
}

void testPistesAjoutees()
{
    // Pistes libres : jouees telles qu'ecrites, coupables, retirables, gardees dans l'etat et exportees.
    const int64_t mesure = 96000;
    Banc b;
    // 0.29 : un nouveau DS a les 16 places de la Drum Machine, toutes jouees (la piste 14, un tom, joue sans rien ecrire)
    verifier (b.plugin->nbPistesActives() == 16, "pistes ajoutees : 16 pistes par defaut");
    {
        Banc t;
        t.plugin->synchroniser();
        t.jouer (mesure * 2);
        int toms = 0;
        for (const auto& e : t.onsEntre (0, 2 * mesure))
            toms += e.note == 45;
        verifier (toms > 0, "pistes ajoutees : la piste Tom joue sa partie (metier)");
    }
    for (int v = 15; v >= 12; --v)
        b.plugin->retirerPiste (v);
    b.plugin->ajouterPiste();
    b.plugin->ajouterPiste();
    verifier (b.plugin->nbPistesActives() == 14, "pistes ajoutees : deux pistes en plus");
    // un crash ne s'ecrit pas dans la grille : seul le coup ecrit a la main joue (note 61)
    b.plugin->choisirSon (13, (int) droz::kit::Son::crash);
    b.plugin->reglerPiste (13, PluginProcessor::ChampPiste::note, 61);
    b.plugin->ecrirePas (0, 13, 0, dds::note (100));
    b.plugin->ecrirePas (1, 13, 0, dds::note (100));
    b.plugin->synchroniser();
    b.jouer (mesure * 4);
    const auto compte = [] (const std::vector<Ev>& evs, int note) {
        int n = 0;
        for (const auto& e : evs)
            n += e.note == note;
        return n;
    };
    verifier (compte (b.onsEntre (0, 4 * mesure), 61) == 4, "pistes ajoutees : le coup ecrit joue a chaque mesure (note 61)");
    PluginProcessor::OptionsExport o;
    o.piste = 13;
    verifier (! b.plugin->notesExport (o).empty(), "pistes ajoutees : exportee");
    juce::MemoryBlock etat;
    b.plugin->getStateInformation (etat);
    Banc c;
    c.plugin->setStateInformation (etat.getData(), (int) etat.getSize());
    c.plugin->synchroniser();
    c.jouer (mesure * 2);
    verifier (c.plugin->nbPistesActives() == 14 && compte (c.onsEntre (0, 2 * mesure), 61) == 2, "pistes ajoutees : gardees dans l'etat");
    c.plugin->basculerMuet (13);
    c.plugin->synchroniser();
    c.jouer (mesure * 2);
    verifier (c.plugin->piste_muette (13) && compte (c.onsEntre (2 * mesure, 4 * mesure), 61) == 0, "pistes ajoutees : coupee");
    c.plugin->retirerPiste (12);
    verifier (c.plugin->nbPistesActives() == 13 && c.plugin->editions().def[0][12][0] == 1 && c.plugin->piste_muette (12),
              "pistes ajoutees : retirer remonte les suivantes");
}

void testBanques()
{
    // Banques au-dela de D : rangees, gardees dans l'etat, une banque vide se retire et les suivantes remontent.
    Banc b;
    for (int k = 0; k < 4; ++k)
        b.plugin->ajouterBanque();
    verifier (b.plugin->banquesVisibles.load() == 8, "banques : jusqu'a H");
    b.plugin->rangerMemoire (7 * 16 + 3);
    juce::MemoryBlock etat;
    b.plugin->getStateInformation (etat);
    Banc c;
    c.plugin->setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (c.plugin->banquesVisibles.load() == 8 && c.plugin->memoire (7 * 16 + 3).pleine, "banques : gardees dans l'etat");
    verifier (! c.plugin->retirerBanque (7) && c.plugin->retirerBanque (5), "banques : seule une banque vide se retire");
    verifier (c.plugin->banquesVisibles.load() == 7 && c.plugin->memoire (6 * 16 + 3).pleine && ! c.plugin->memoire (7 * 16 + 3).pleine,
              "banques : les suivantes remontent");
    c.plugin->rappelerMemoire (6 * 16 + 3);
    verifier (c.plugin->memoireActive.load() == 6 * 16 + 3, "banques : la memoire deplacee se rappelle");
}

void testConditions()
{
    // Conditions par pas sur une piste ajoutee : 1:2, PRE (suit la condition d'avant), FILL (mesure a fill, la 4e par defaut).
    const int64_t mesure = 96000;
    Banc b;
    for (int v = 15; v >= 12; --v)
        b.plugin->retirerPiste (v);
    b.plugin->ajouterPiste();
    b.plugin->choisirSon (12, (int) droz::kit::Son::crash); // 0.29 : rien d'ecrit par le moteur dans la grille
    b.plugin->reglerPiste (12, PluginProcessor::ChampPiste::note, 60);
    auto x = dds::note (100);
    x.cd = 1; // 1:2
    b.plugin->ecrirePas (0, 12, 0, x);
    b.plugin->ecrirePas (1, 12, 0, x);
    x.cd = 9; // PRE
    b.plugin->ecrirePas (0, 12, 4, x);
    b.plugin->ecrirePas (1, 12, 4, x);
    x.cd = 7; // FILL
    b.plugin->ecrirePas (0, 12, 15, x);
    b.plugin->ecrirePas (1, 12, 15, x);
    b.plugin->synchroniser();
    b.jouer (mesure * 4);
    std::vector<int> pas;
    for (const auto& e : b.onsEntre (0, 4 * mesure))
        if (e.note == 60)
            pas.push_back (static_cast<int> (e.sample / (mesure / 16)));
    verifier (pas == std::vector<int> { 0, 4, 32, 36, 63 }, "conditions : 1:2 et PRE sur les mesures 1 et 3, FILL sur la mesure 4");
    PluginProcessor::OptionsExport o;
    o.piste = 12;
    verifier (b.plugin->notesExport (o).size() == 5, "conditions : l'export suit les memes conditions");

    // 0.35 : PHR (1re mesure de la phrase), APF (apres un fill, fill en mesure 4 par defaut), sur 8 mesures
    Banc c;
    for (int v = 15; v >= 12; --v)
        c.plugin->retirerPiste (v);
    c.plugin->ajouterPiste();
    c.plugin->choisirSon (12, (int) droz::kit::Son::crash);
    c.plugin->reglerPiste (12, PluginProcessor::ChampPiste::note, 60);
    x.cd = 10; // PHR
    c.plugin->ecrirePas (0, 12, 0, x);
    c.plugin->ecrirePas (1, 12, 0, x);
    x.cd = 11; // APF
    c.plugin->ecrirePas (0, 12, 8, x);
    c.plugin->ecrirePas (1, 12, 8, x);
    c.plugin->synchroniser();
    c.jouer (mesure * 8);
    pas.clear();
    for (const auto& e : c.onsEntre (0, 8 * mesure))
        if (e.note == 60)
            pas.push_back (static_cast<int> (e.sample / (mesure / 16)));
    verifier (pas == std::vector<int> { 0, 64, 72 }, "conditions : PHR sur les mesures 1 et 5, APF sur la mesure 5 (apres le fill de la 4)");
}

void testAnnonces()
{
    // 0.38 (fil Drum Machine) : chaque coup de fond est annonce par Boson, avec sa note et sa date ; chaque annonce
    // qui reste (non annulee) tombe sur un vrai coup joue ; pas d'annonce quand la sortie est coupee
    const int64_t mesure = 96000, noire = mesure / 4;
    droz::boson::Lien lien;
    Banc b;
    uint32_t curseur = lien.teteActuelle();
    b.jouer (mesure * 8);
    struct A { int64_t sample; int note; bool fin; };
    std::vector<A> gardees;
    droz::boson::Evenement ev;
    int nb = 0, nbFin = 0;
    bool placeOk = true;
    while (lien.recevoir (curseur, ev))
        if (ev.type == droz::boson::TypeEvenement::annonce && ev.source == droz::boson::Source::drumSequencer)
        {
            const auto smp = static_cast<int64_t> (std::llround (ev.positionNoires * noire));
            if (droz::boson::forceAnnonce (ev) == 0)
            {
                gardees.erase (std::remove_if (gardees.begin(), gardees.end(), [&] (const A& a) { return a.note == ev.note && std::llabs (a.sample - smp) <= 2; }),
                               gardees.end());
                continue;
            }
            ++nb;
            nbFin += droz::boson::finAnnonce (ev) ? 1 : 0;
            placeOk = placeOk && ev.extra >= 0.0f && ev.extra <= 64.0f; // 0 : une autre piste frappe la meme note en meme temps
            gardees.push_back ({ smp, ev.note, droz::boson::finAnnonce (ev) });
        }
    const auto ons = b.onsEntre (0, 8 * mesure);
    int sansCoup = 0;
    for (const auto& a : gardees)
    {
        if (a.sample >= 8 * mesure - 2)
            continue; // annoncees pour apres la fin du test
        bool vu = false;
        for (const auto& e : ons)
            vu = vu || (e.note == a.note && std::llabs (e.sample - a.sample) <= 2);
        sansCoup += vu ? 0 : 1;
    }
    verifier (nb > 20 && sansCoup == 0, "annonces : chaque coup annonce est joue",
              std::to_string (nb) + " annonces, " + std::to_string (sansCoup) + " sans coup");
    verifier (nbFin > 0 && nbFin < nb, "annonces : fins de phrase marquees", std::to_string (nbFin));
    verifier (placeOk, "annonces : place libre avant chaque coup (0 a 64 noires)");
}

void testCompleter()
{
    // Grille vide + un beat dessine (kick 4 temps, clap 2 et 4) : Completer garde les pistes dessinees et remplit les autres.
    Banc b;
    b.plugin->grilleVide();
    verifier (b.plugin->completer().isEmpty(), "completer : grille vide, rien a lire");
    for (int s : { 0, 4, 8, 12 })
        b.plugin->ecrirePas (0, 0, s, dds::note (110));
    for (int s : { 4, 12 })
        b.plugin->ecrirePas (0, 2, s, dds::note (110));
    const auto lu = b.plugin->completer();
    verifier (lu.isNotEmpty(), ("completer : style lu (" + std::string (lu.toRawUTF8()) + ")").c_str());
    const auto& ed = b.plugin->editions();
    bool kickGarde = true, kickB = true;
    for (int s = 0; s < 16; ++s)
    {
        kickGarde = kickGarde && ed.def[0][0][s] == 1 && ed.pas[0][0][s].on == (s % 4 == 0);
        kickB = kickB && ed.def[1][0][s] == 1 && ed.pas[1][0][s].on == (s % 4 == 0);
    }
    verifier (kickGarde && kickB, "completer : le kick dessine est garde, et recopie dans B");
    dds::Motif a, bb;
    dds::generer (b.plugin->reglages(), a, bb, &ed);
    int hats = 0;
    for (int s = 0; s < 16; ++s)
        hats += a.pistes[4].pas[s].on;
    verifier (hats > 0, "completer : les hats sont generes");
}

// 0.12 : Freeze (la mesure figee boucle, la timeline continue) et Drop (montee, respiration, impact = nouveau cycle).
void testAutourDeMaGrille()
{
    // Nouveau pattern, quelques coups dessines, Regenerer : la grille change, le kick du 1 et la caisse restent
    Banc b (256);
    auto& p = *b.plugin;
    p.grilleVide();
    dds::Pas x; x.on = true; x.vel = 110;
    for (int s : { 0, 8, 10 }) p.ecrirePas (0, 0, s, x);
    for (int s : { 4, 12 }) p.ecrirePas (0, 2, s, x);
    x.vel = 80;
    for (int s = 0; s < 16; s += 2) p.ecrirePas (0, 4, s, x);
    const auto avant = p.editions();
    verifier (avant.sourceGrille == 1, "ma grille : Nouveau pattern passe la source sur la grille");
    b.regler ("dose", 4.0f);
    int change = 0;
    bool garde = true;
    for (int essai = 0; essai < 6; ++essai)
    {
        p.muter();
        const auto& e = p.editions();
        garde = garde && e.pas[0][0][0].on && e.pas[0][2][4].on && e.pas[0][2][12].on;
        for (int v = 0; v < dds::nbPistes; ++v)
            for (int s = 0; s < 16; ++s)
                change += e.pas[0][v][s].on != avant.pas[0][v][s].on;
    }
    verifier (change > 0, "ma grille : la Regeneration modifie la grille dessinee", juce::String (change) + " pas changes");
    verifier (garde, "ma grille : kick du 1 et backbeat gardes");
    p.choisirStyle (0);
    verifier (p.editions().sourceGrille == 0, "ma grille : rechoisir un style revient au style");
}



void testCarteNotes()
{
    // 0.24 (Zomban) : Addictive Drums 2 ne range pas ses sons en GM (42 = sidestick) : la carte change les notes de sortie
    Banc b;
    PluginProcessor::OptionsExport o;
    const auto gm = b.plugin->notesExport (o);
    b.plugin->carteNotes = (int) dds::Carte::addictiveDrums2;
    const auto ad = b.plugin->notesExport (o);
    int n42 = 0, n49 = 0, hats42 = 0;
    for (const auto& n : gm)
        n42 += n.piste == 4 && n.note == 42;
    for (const auto& n : ad)
    {
        n49 += n.piste == 4 && n.note == 49;
        hats42 += n.piste == 4 && n.note == 42;
    }
    verifier (hats42 == 0, "carte AD2 : le hat ferme ne sort plus en 42 (sidestick)");
    verifier (gm.size() == ad.size() && n42 > 0 && n49 >= n42, "carte AD2 : le hat ferme sort en 49 (closed tip)",
              juce::String (n42) + " / " + juce::String (n49));
}

void testInterface2412()
{
    // 24/12 (Zomban) : lettre A/B cliquable (16 sequences), disposition des fenetres et clave gardees dans l'etat
    verifier (dds::formeBasculee (0, 2) == dds::formeDeTexte ("AAAA") && dds::formeBasculee (4, 0) == dds::formeDeTexte ("BAAA")
                  && std::string (dds::formeTexte (dds::formeBasculee (dds::formeBasculee (2, 3), 3))) == "ABAB",
              "lettre A/B : bascule d'une mesure, aller et retour");
    Banc b;
    b.regler ("forme", (float) dds::formeDeTexte ("BBAB"));
    b.plugin->dispositionUI = 3 | (1 << 4) | (1 << 9);
    b.plugin->editionRepliee = true;
    b.plugin->hauteurBasUI = 260; // 25/12 : hauteur de la fenetre du bas reglee a la souris
    b.plugin->reglerClaveModele (3);
    juce::MemoryBlock mb;
    b.plugin->getStateInformation (mb);
    Banc c;
    c.plugin->setStateInformation (mb.getData(), (int) mb.getSize());
    verifier (c.plugin->dispositionUI.load() == (3 | (1 << 4) | (1 << 9)) && c.plugin->editionRepliee.load(), "fenetres bas/droite et barre d'edition gardees");
    verifier (std::string (dds::formeTexte (c.plugin->reglages().forme)) == "BBAB", "sequence libre (BBAB) gardee");
    verifier (c.plugin->claveModele() == 3, "clave gardee");
    verifier (c.plugin->hauteurBasUI.load() == 260, "hauteur de la fenetre du bas gardee");
}

void testKitVariable()
{
    // 0.28 (Zomban) : sons et groupes variables, le modele commun avec la boite a rythme (droz/kit.h)
    namespace K = droz::kit;
    Banc b;
    verifier (b.plugin->groupeDe (0) == K::gKick && b.plugin->groupeDe (2) == K::gSnare && b.plugin->groupeDe (4) == K::gHats,
              "kit : groupes de depart (kick, snare, hats)");
    b.plugin->choisirSon (4, (int) K::Son::crash);
    verifier (b.plugin->groupeDe (4) == K::gCymbales && b.plugin->nomPiste (4) == "Crash" && b.plugin->reglagePiste (4, PluginProcessor::ChampPiste::note) == 49,
              "kit : un crash va dans Cymbales, note 49");
    b.plugin->choisirSon (5, (int) K::Son::shaker);
    verifier (b.plugin->groupeDe (5) == K::gHats, "kit : un shaker va dans Hats");
    const int g = b.plugin->ajouterGroupe();
    b.plugin->choisirGroupe (5, g);
    b.plugin->renommerGroupe (g, juce::String::fromUTF8 ("Bruits"));
    const auto k = b.plugin->kitPublie();
    verifier (k.pistes[4].son == K::Son::crash && k.pistes[5].groupe == g && k.pistes[1].varianteDe == 0 && k.groupes[(size_t) g].actif,
              "kit : publie pour la boite a rythme (son, groupe, variante)");
    juce::MemoryBlock mb;
    b.plugin->getStateInformation (mb);
    Banc c;
    c.plugin->setStateInformation (mb.getData(), (int) mb.getSize());
    verifier (c.plugin->sonDe (4) == K::Son::crash && c.plugin->groupeDe (5) == g && c.plugin->nomGroupe (g) == juce::String::fromUTF8 ("Bruits"),
              "kit : sons et groupes gardes dans l'etat");
    c.plugin->choisirSon (4, -1);
    verifier (! c.plugin->sonChoisi (4) && c.plugin->groupeDe (4) == K::gHats && c.plugin->reglagePiste (4, PluginProcessor::ChampPiste::note) == 0,
              "kit : retour au son du style");
}

void testFillsOrchestres()
{
    // 0.25 (Zomban) : un fill de batteur se joue sur plusieurs pistes, orchestre par les roles : la Reponse (rim,
    // percu) prend des accents, la caisse est la piste Backbeat
    int reponse = 0, caisse = 0, essais = 0;
    for (int g = 1; g <= 24; ++g)
    {
        Banc b;
        b.regler ("type_fill", 10.0f); // Batteur
        b.regler ("graine", (float) g);
        const uint32_t rep = b.plugin->pistesDuRole (dds::roles::reponse);
        if (rep == 0)
            continue;
        ++essais;
        PluginProcessor::OptionsExport o;
        o.cycles = 4;
        o.courbes = false;
        for (const auto& n : b.plugin->notesExport (o))
        {
            const double pos = std::fmod (n.debut, 4.0); // dans la mesure (4/4)
            if (pos < 2.0)
                continue; // les fills sont en fin de mesure
            reponse += ((rep >> n.piste) & 1u) != 0;
            caisse += n.piste == 2;
        }
    }
    verifier (essais > 0 && reponse > 0 && caisse > 0, "fills : la Reponse et la caisse jouent dans les fills de batteur",
              juce::String (reponse) + " reponse, " + juce::String (caisse) + " caisse sur " + juce::String (essais) + " graines");
}

void testBibliothequeVisuelle()
{
    // 0.24 (Zomban) : choisir dans la bibliotheque au lieu du de : poser une phrase sur un role, garder, revenir
    Banc b (256);
    auto& p = *b.plugin;
    const uint32_t accomp = p.pistesDuRole (dds::roles::accompagnement);
    verifier (accomp != 0, "bibliotheque : le role Accompagnement a des pistes");
    const auto idee = p.phraseDroz (static_cast<int> (p.apvts.getRawParameterValue ("style")->load()), 4321, 5);
    const auto avant = p.phraseActuelle (~0u);
    const int idees0 = p.nbIdees();
    p.appliquerPhrase (accomp, idee);
    const auto apres = p.phraseActuelle (~0u);
    int egaux = 0, total = 0, horsRole = 0;
    for (int v = 0; v < dds::nbPistes; ++v)
        for (int s = 0; s < 16; ++s)
        {
            if ((accomp >> v) & 1u)
            {
                ++total;
                egaux += apres.a[v][s].on == idee.a[v][s].on;
            }
            else
                horsRole += apres.a[v][s].on != avant.a[v][s].on;
        }
    verifier (egaux == total, "bibliotheque : la phrase choisie joue sur le role", juce::String (egaux) + " / " + juce::String (total));
    verifier (horsRole == 0, "bibliotheque : les autres roles ne bougent pas", juce::String (horsRole) + " pas changes");
    verifier (p.nbIdees() == idees0 + 1, "bibliotheque : l'idee d'avant est gardee (Avant)");
    p.annuler();
    const auto annule = p.phraseActuelle (~0u);
    int diff = 0;
    for (int v = 0; v < dds::nbPistes; ++v)
        for (int s = 0; s < 16; ++s)
            diff += annule.a[v][s].on != avant.a[v][s].on;
    verifier (diff == 0, "bibliotheque : Annuler revient en arriere");
    p.choisirGroove (static_cast<int> (p.apvts.getRawParameterValue ("style")->load()), 777, 2);
    verifier (static_cast<int> (p.apvts.getRawParameterValue ("graine")->load()) == 777, "bibliotheque : un groove complet regle la graine");
}

void testRegenererUnePartie()
{
    // 0.13 (Zomban) : Regenerer seulement kick+snare, hats ou percus ; les pistes des autres groupes gardent leur pattern
    Banc b (256);
    auto& p = *b.plugin;
    juce::Random::getSystemRandom().setSeed (2212); // 0.23 : tirages fixes, le test ne depend plus du hasard du jour
    static dds::Motif a0, b0, a1, b1;
    for (int dose : { 2, 5 })
        for (int g = 0; g < 3; ++g)
        {
            b.regler ("dose", static_cast<float> (dose));
            int dedans = 0, dehors = 0, total = 0;
            for (int essai = 0; essai < 4; ++essai)
            {
                dds::generer (p.reglages(), a0, b0, &p.editions());
                p.muter (g);
                dds::generer (p.reglages(), a1, b1, &p.editions());
                for (int v = 0; v < 12; ++v)
                    for (int s = 0; s < 16; ++s)
                    {
                        const bool diff = a0.pistes[v].pas[s].on != a1.pistes[v].pas[s].on || a0.pistes[v].pas[s].vel != a1.pistes[v].pas[s].vel;
                        (v / 4 == g ? dedans : dehors) += diff;
                        total += a1.pistes[v].pas[s].on;
                    }
            }
            const auto nom = juce::String ("groupe ") + juce::String (g) + ", dose " + juce::String (dose);
            verifier (dedans > 0, "partie : le groupe regenere change", nom + " : " + juce::String (dedans) + " pas");
            // 0.23 : depuis les roles (0.21), la snare et le premier hat repondent un peu aux percus (pas 16) : un tiers toléré
            verifier (dehors <= dedans / 3, "partie : les autres groupes gardent (presque) leur pattern",
                      nom + " : " + juce::String (dehors) + " pas hors du groupe pour " + juce::String (dedans) + " dedans");
        }
    // cadenas : une piste verrouillee du groupe ne bouge pas
    p.verrouiller (4, true);
    dds::generer (p.reglages(), a0, b0, &p.editions());
    b.regler ("dose", 5.0f);
    p.muter (1);
    dds::generer (p.reglages(), a1, b1, &p.editions());
    bool garde = true;
    for (int s = 0; s < 16; ++s)
        garde = garde && a0.pistes[4].pas[s].on == a1.pistes[4].pas[s].on;
    verifier (garde, "partie : la piste a cadenas reste telle quelle");
    p.verrouiller (4, false);
}

void testMesRegles()
{
    // Mes regles : pas de charley sur le kick, toujours un kick sur le 1 (notes generees seulement)
    Banc b (256);
    auto& p = *b.plugin;
    p.reglerRegles (dds::regles::pasHatSurKick | dds::regles::kick1 | dds::regles::pasRollHats);
    auto r = p.reglages();
    static dds::Motif a, c;
    dds::generer (r, a, c, &p.editions());
    bool ok = a.pistes[0].pas[0].on;
    for (int s = 0; s < r.pas; ++s)
    {
        if (a.pistes[0].pas[s].on && a.pistes[0].pas[s].prob >= 50)
            ok = ok && ! a.pistes[4].pas[s].on && ! a.pistes[5].pas[s].on;
        for (int v : { 4, 5, 6, 7 })
            ok = ok && (! a.pistes[v].pas[s].on || a.pistes[v].pas[s].roll <= 1);
    }
    verifier (ok, "mes regles : kick sur le 1, pas de charley sur le kick, pas de rolls");
    p.reglerRegles (0); // le choix est garde sur le poste : on le remet a zero
}

void testFreezeDrop()
{
    const int64_t mesure = 96000; // 4/4 a 120 bpm, 48 kHz
    {
        Banc b (256);
        b.regler ("humain", 0.0f);
        b.jouer (2 * mesure);
        b.regler ("freeze", 1.0f);
        b.jouer (4 * mesure);
        const auto m2 = b.onsEntre (2 * mesure, 3 * mesure), m3 = b.onsEntre (3 * mesure, 4 * mesure), m4 = b.onsEntre (4 * mesure, 5 * mesure),
                   m5 = b.onsEntre (5 * mesure, 6 * mesure);
        verifier (! m2.empty() && m2 == m3 && m3 == m4 && m4 == m5, "freeze : la mesure figee boucle a l'identique",
                  juce::String ((int) m2.size()) + " notes par mesure");
        b.regler ("freeze", 0.0f);
        b.jouer (mesure);
        b.tete.joue = false;
        b.jouer (512);
        verifier (b.actives.empty() && ! b.doubleOn && ! b.desordre, "freeze : aucune note bloquee");
    }
    {
        Banc b (256);
        b.regler ("humain", 0.0f);
        b.regler ("drop_montee", 1.0f);      // 2 mesures
        b.regler ("drop_respiration", 2.0f); // 1 temps
        b.regler ("drop_intensite", 3.0f);
        const auto kit = dds::kitDe (b.plugin->reglages());
        const int kick = kit.note[0], caisse = kit.note[2];
        b.jouer (mesure / 2);
        b.plugin->demanderDrop();
        b.jouer (mesure / 2 + 4 * mesure);
        const auto compte = [&] (int note, int64_t de, int64_t a) {
            int n = 0;
            for (const auto& e : b.onsEntre (de, a))
                n += e.note == note ? 1 : 0;
            return n;
        };
        const auto souffle = b.onsEntre (2 * mesure + 3 * mesure / 4 + 500, 3 * mesure);
        verifier (souffle.empty(), "drop : respiration d'un temps avant l'impact", juce::String ((int) souffle.size()) + " notes dans le trou");
        // 0.13 : la montee est jouee en jeux de batteur (la fin peut etre un stop) : elle joue, et autre chose que le groove
        const auto notes = [&] (int64_t de, int64_t a) {
            std::vector<int> n;
            for (const auto& e : b.onsEntre (de, a))
                n.push_back (static_cast<int> ((e.sample - de) / 64) * 128 + e.note);
            return n;
        };
        verifier (! b.onsEntre (mesure, 2 * mesure + 3 * mesure / 4).empty() && notes (2 * mesure, 3 * mesure - mesure / 4) != notes (0, mesure - mesure / 4),
                  "drop : la montee joue autre chose que le groove");
        (void) caisse;
        bool impact = false;
        for (const auto& e : b.onsEntre (3 * mesure, 3 * mesure + 200))
            impact = impact || (e.note == kick && e.vel >= 120);
        verifier (impact, "drop : impact (kick plein) au debut de la mesure qui suit la montee");
        b.tete.joue = false;
        b.jouer (512);
        verifier (b.actives.empty() && ! b.doubleOn && ! b.desordre, "drop : aucune note bloquee",
                  juce::String ((int) b.actives.size()) + (b.doubleOn ? " double" : "") + (b.desordre ? " desordre" : ""));
    }
    {
        // 0.13 (Zomban) : un arc de 8 mesures tourne, Drop pendant la 2e mesure : l'impact tombe a la fin de l'arc
        Banc b (256);
        b.regler ("humain", 0.0f);
        b.regler ("arc", 1.0f);              // 8 mesures
        b.regler ("drop_montee", 1.0f);      // 2 mesures
        b.regler ("drop_intensite", 3.0f);
        const int kick = dds::kitDe (b.plugin->reglages()).note[0];
        b.jouer (mesure + mesure / 2);
        b.plugin->demanderDrop();
        b.jouer (mesure / 2 + 8 * mesure);
        const auto impactA = [&] (int64_t debut) {
            for (const auto& e : b.onsEntre (debut, debut + 200))
                if (e.note == kick && e.vel >= 120)
                    return true;
            return false;
        };
        verifier (impactA (8 * mesure), "drop + arc : l'impact tombe quand l'arc repart (mesure 9)");
        verifier (! impactA (4 * mesure), "drop + arc : pas d'impact a la fin d'une montee lancee tout de suite");
        b.tete.joue = false;
        b.jouer (512);
        verifier (b.actives.empty() && ! b.doubleOn, "drop + arc : aucune note bloquee");
    }
}

/** 0.13 : un drop de Cosmogony (par Boson) declenche celui du Drum Sequencer, impact sur la meme noire. */
void testCosmogony()
{
    droz::boson::Lien lien;
    constexpr uint64_t instance = 0xC05A0001u;
    const auto ms = [] { return (uint64_t) juce::Time::getMillisecondCounter() + 1; };
    if (! lien.devenirMeneur (instance, ms()))
    {
        std::printf ("  (un autre Cosmogony publie sur cette machine : test Cosmogony saute)\n");
        return;
    }
    droz::boson::Etat e;
    e.tonique = 0; // do : les notes ne bougent pas (la tonalite a son test plus bas)
    e.drop = droz::boson::PhaseDrop::montee;
    e.monteeMesures = 2;
    e.mesureImpact = 16.0; // mesure 5
    e.intensite = 4;
    lien.publier (e);

    Banc b;
    b.jouer (48000); // 2 noires a 120
    const float p = b.plugin->dropProgression.load();
    verifier (b.plugin->cosmogonyEntendu.load(), "Cosmogony entendu par Boson");
    verifier (p != -1.0f, "drop de Cosmogony suivi", juce::String (p));

    Banc sans;
    sans.plugin->suitCosmogony = false;
    sans.jouer (48000);
    verifier (sans.plugin->dropProgression.load() == -1.0f, "Suivre Cosmogony coupe : pas de drop");

    // Impact pile sur la noire 16 annoncee par Cosmogony
    {
        Banc c;
        c.jouer (16 * 24000 + 12000);
        bool kickImpact = false;
        for (const auto& ev : c.onsEntre (16 * 24000, 16 * 24000 + 1))
            kickImpact = kickImpact || ev.note == 36;
        verifier (kickImpact, "impact de Cosmogony : kick a la noire 16");
    }

    // Energie des bus batterie : la Vie monte ou baisse par paliers, au debut d'une mesure
    {
        auto h = e;
        h.drop = droz::boson::PhaseDrop::aucun;
        h.mesureImpact = 0.0;
        h.energieBus = { 1.0f, 0.5f, 1.0f, 1.0f, 0.5f, 0.5f, 0.5f, 0.5f };
        lien.publier (h);
        Banc v;
        v.jouer (5 * 24000);
        verifier (v.plugin->paliersVieCosmo.load() == 2, "energie haute : Vie poussee", juce::String (v.plugin->paliersVieCosmo.load()));
        h.energieBus[0] = h.energieBus[2] = h.energieBus[3] = 0.0f;
        lien.publier (h);
        v.jouer (24000); // milieu de mesure : rien ne change encore
        verifier (v.plugin->paliersVieCosmo.load() == 2, "Vie inchangee en milieu de mesure");
        v.jouer (4 * 24000);
        verifier (v.plugin->paliersVieCosmo.load() == -2, "energie basse : Vie retenue", juce::String (v.plugin->paliersVieCosmo.load()));
        Banc nv;
        nv.plugin->vieCosmogony = false;
        nv.jouer (5 * 24000);
        verifier (nv.plugin->paliersVieCosmo.load() == 0, "Vie de Cosmogony coupee");
        lien.publier (e);
    }

    // Tonalite : en la mineur, kick, snare et percus descendent de 3 demi-tons, les hats ne bougent pas
    {
        auto t = e;
        t.drop = droz::boson::PhaseDrop::aucun;
        t.mesureImpact = 0.0;
        t.tonique = 9;
        lien.publier (t);
        Banc k;
        k.jouer (4 * 24000);
        bool k36t = false, k33 = false;
        for (const auto& ev : k.onsEntre (0, 4 * 24000))
        {
            k36t = k36t || ev.note == 36;
            k33 = k33 || ev.note == 33;
        }
        verifier (k36t && ! k33 && k.plugin->decalTonalVu.load() == -3, "tonalite la : le kick reste en 36", "d=" + juce::String (k.plugin->decalTonalVu.load()));
        verifier (k.dernierCC[102] == 48, "tonalite la : hauteur du kick par CC 102 (64 - 3 x 64 / 12)", juce::String (k.dernierCC[102]));
        t.tonique = 0; // retour en do : le CC revient a 64, il ne reste pas sur l'ancienne hauteur
        lien.publier (t);
        k.jouer (4 * 24000);
        verifier (k.dernierCC[102] == 64, "retour en do : CC 102 a 64", juce::String (k.dernierCC[102]));
        t.tonique = 9;
        lien.publier (t);
        Banc ks;
        ks.plugin->tonaliteCosmogony = false;
        ks.jouer (4 * 24000);
        bool k36 = false;
        for (const auto& ev : ks.onsEntre (0, 4 * 24000))
            k36 = k36 || ev.note == 36;
        verifier (k36, "tonalite coupee : kick en 36");
        lien.publier (e);
    }

    // 0.26 : panneau Pistes de Cosmogony. Couper = plus une note ; une autre piste en solo aussi ; Cosmogony ferme = rien d'impose
    {
        namespace v2 = droz::boson::v2;
        auto t = e;
        t.drop = droz::boson::PhaseDrop::aucun;
        t.mesureImpact = 0.0;
        lien.publier (t);
        const auto ms = [] { return (uint64_t) juce::Time::getMillisecondCounter() + 1; };
        const uint64_t voisin = 0x515151ull;
        auto live = std::make_unique<v2::Live>();
        Banc b;
        b.plugin->inscrireLive();
        std::array<v2::VuePiste, v2::maxPistes> vues;
        uint64_t moi = 0;
        for (int i = 0, nb = live->lister (vues, ms()); i < nb; ++i)
            if (vues[(size_t) i].id.role == v2::Role::batterie && (vues[(size_t) i].instance & 0xffffffffffffull) == (b.plugin->instancePresence() & 0xffffffffffffull))
                moi = vues[(size_t) i].instance;
        verifier (moi != 0, "Pistes : le Drum Sequencer est inscrit");
        int64_t pos = 0;
        const auto notes = [&] {
            lien.devenirMeneur (instance, ms());
            const int64_t de = pos;
            b.jouer (2 * 96000);
            pos += 2 * 96000;
            return (int) b.onsEntre (de, pos).size();
        };
        const int avant = notes();
        v2::Pilotage pl;
        pl.coupee = 1;
        live->piloter (moi, pl);
        const int coupee = notes();
        live->piloter (moi, {});
        const int remise = notes();
        v2::Identite id;
        id.role = v2::Role::lead;
        live->inscrire (voisin, id, ms());
        pl = {};
        pl.solo = 1;
        live->piloter (voisin, pl);
        const int soloAilleurs = notes();
        live->piloter (moi, pl);
        const int soloAussi = notes();
        live->piloter (moi, {});
        lien.quitterMeneur (instance);
        const int64_t de = pos;
        b.jouer (2 * 96000);
        const int sans = (int) b.onsEntre (de, de + 2 * 96000).size();
        live->quitter (voisin);
        lien.devenirMeneur (instance, ms());
        verifier (avant > 0 && coupee == 0 && remise > 0, "Pistes : couper le Drum Sequencer, puis le remettre",
                  juce::String (avant) + " " + juce::String (coupee) + " " + juce::String (remise));
        verifier (soloAilleurs == 0 && soloAussi > 0, "Pistes : solo d'une autre piste, puis le sien");
        verifier (sans > 0, "Pistes : sans Cosmogony, rien n'est impose");
        lien.publier (e);
    }

    // Snapshot de Cosmogony : la case 3 de la Galaxy 1 rappelle la memoire A3, a la position de Cosmogony
    // (et non a notre bascule, ici reglee sur le cycle)
    {
        auto t = e;
        t.drop = droz::boson::PhaseDrop::aucun;
        t.mesureImpact = 0.0;
        lien.publier (t);
        const int64_t mesure = 96000;
        Banc ref;
        ref.jouer (mesure * 4);
        Banc s;
        s.plugin->rangerMemoire (2);
        s.plugin->choisirStyle (6);
        s.regler ("bascule", 2.0f); // cycle
        s.jouer (mesure * 3 / 2);
        lien.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotArme, 0, 2, 0.0));
        s.jouer (512);
        s.plugin->synchroniser();
        lien.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotTombe, 0, 2, 8.0)); // mesure 3
        s.jouer (mesure * 4 - mesure * 3 / 2 - 512);
        verifier (s.onsEntre (2 * mesure, 4 * mesure) == ref.onsEntre (2 * mesure, 4 * mesure)
                      && s.onsEntre (mesure, 2 * mesure) != ref.onsEntre (mesure, 2 * mesure),
                  "snapshot de Cosmogony : memoire A3 pile a la mesure 3");
        lien.publier (e);
    }

    // 0.14 : le jeu de Cosmogony (zone « jeu ») regle style, swing, humain, groove et gestes ; seul ce qui change est recopie
    {
        auto t = e;
        t.drop = droz::boson::PhaseDrop::aucun;
        t.mesureImpact = 0.0;
        lien.publier (t);
        droz::boson::LienJeu lj;
        droz::boson::Jeu j;
        j.numero = 1;
        lj.publier (j); // valeurs par defaut : rien ne bouge
        Banc s;
        s.jouer (512);
        const auto val = [&] (const char* id) { return s.plugin->apvts.getRawParameterValue (id)->load(); };
        const float swing0 = val ("swing"), dens0 = val ("densite");
        s.plugin->synchroniser();
        verifier (val ("swing") == swing0 && val ("densite") == dens0, "jeu par defaut : rien n'est impose");
        j.numero = 2;
        j.swing = 1.0f;
        j.humain = 0.4f;
        j.densite = 0.8f;
        j.styleDS = 6;
        j.groove = 2;
        lj.publier (j);
        s.plugin->synchroniser();
        verifier (std::abs (val ("swing") - 75.0f) < 0.6f && std::abs (val ("humain") - 10.0f) < 0.6f, "jeu : swing et humain recus",
                  juce::String (val ("swing")) + " " + juce::String (val ("humain")));
        verifier (std::abs (val ("densite") - 80.0f) < 0.6f && static_cast<int> (val ("style")) == 6, "jeu : densite et style recus");
        verifier (s.plugin->editions().groove == 1, "jeu : groove Dilla pose");
        {
            auto en = t;
            en.energieBus = { 0.9f, 0.5f, 0.9f, 0.9f, 0.5f, 0.5f, 0.5f, 0.5f };
            lien.publier (en);
            s.plugin->synchroniser();
            verifier (std::abs (val ("energie") - 90.0f) < 0.6f, "energie de Cosmogony 90 % -> Energie du DS 90 %", juce::String (val ("energie")));
            lien.publier (t);
        }
        s.regler ("densite", 30.0f); // retouche locale : tient tant que Cosmogony ne bouge pas la densite
        s.plugin->synchroniser();
        verifier (std::abs (val ("densite") - 30.0f) < 0.6f, "retouche locale gardee");
        j.verrousBus = 0b1101; // bus 1, 3, 4 verrouilles a leur valeur propre
        j.densiteBus = { 0.2f, 0.5f, 0.2f, 0.2f, 0.5f, 0.5f, 0.5f, 0.5f };
        lj.publier (j);
        s.plugin->synchroniser();
        verifier (std::abs (val ("densite") - 20.0f) < 0.6f, "densite des bus batterie verrouilles", juce::String (val ("densite")));
        // 0.19 : effets FX1 a FX8 (FX1 Freeze, FX2 Half-time, FX5 Coupe hats par defaut) et mode Entrer
        {
            const float vit0 = val ("vitesse");
            j.effets = 0b10011; // FX1, FX2, FX5
            j.busEntre = 2;     // bus 3 = hats
            lj.publier (j);
            s.plugin->synchroniser();
            verifier (val ("freeze") > 0.5f && static_cast<int> (val ("vitesse")) == 0 && s.plugin->groupeMuet (1),
                      "effets de Cosmogony : freeze, half-time, hats coupes");
            verifier (s.plugin->groupeEntreCosmo.load() == 1, "mode Entrer : groupe hats vise");
            j.effets = 0;
            j.busEntre = droz::boson::aucunRang;
            lj.publier (j);
            s.plugin->synchroniser();
            verifier (val ("freeze") < 0.5f && val ("vitesse") == vit0 && ! s.plugin->groupeMuet (1) && s.plugin->groupeEntreCosmo.load() == -1,
                      "effets eteints : tout revient comme avant");
            s.plugin->basculerMuetGroupe (2); // percus coupees a la main
            s.plugin->actionsEffets[0] = (uint8_t) PluginProcessor::ActionEffet::coupePercus;
            j.effets = 1;
            lj.publier (j);
            s.plugin->synchroniser();
            j.effets = 0;
            lj.publier (j);
            s.plugin->synchroniser();
            verifier (s.plugin->groupeMuet (2), "une coupure mise a la main reste apres l'effet");
            s.plugin->basculerMuetGroupe (2);
            s.plugin->actionsEffets[0] = (uint8_t) PluginProcessor::ActionEffet::freeze;
        }
        Banc sans;
        sans.plugin->jeuCosmogony = false;
        sans.plugin->synchroniser();
        verifier (sans.plugin->apvts.getRawParameterValue ("swing")->load() == swing0, "jeu de Cosmogony coupe");
        lj.publier (droz::boson::Jeu {});

        // « Garder partout » : la case 5 de la Galaxy 2 range l'etat dans la memoire B5
        verifier (! s.plugin->memoire (16 + 4).pleine, "memoire B5 vide avant");
        lien.envoyer (droz::boson::commandeSnapshot (droz::boson::Commande::snapshotGarde, 1, 4, 0.0));
        s.jouer (512);
        s.plugin->synchroniser();
        verifier (s.plugin->memoire (16 + 4).pleine, "garder partout : memoire B5 rangee");
        lien.publier (e);
    }

    // 0.15 : looper de Cosmogony (mappage) : un geste de la main part en evenement, une ligne de Cosmogony regle le parametre
    {
        Banc m;
        int iDens = -1;
        const auto& ps = m.plugin->getParameters();
        for (int i = 0; i < ps.size(); ++i)
            if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (ps[i]); w != nullptr && w->paramID == "densite")
                iDens = i;
        verifier (iDens >= 0, "mappage : densite trouvee");
        uint32_t curseur = lien.teteActuelle();
        auto* pd = ps[iDens];
        pd->beginChangeGesture();
        pd->setValueNotifyingHost (0.3f);
        pd->endChangeGesture();
        droz::boson::Evenement ev;
        bool vu = false, fin = false;
        while (lien.recevoir (curseur, ev))
            if (ev.type == droz::boson::TypeEvenement::geste && droz::boson::instanceGeste (ev) == m.plugin->mappeur->instance()
                && droz::boson::numeroGeste (ev) == iDens)
            {
                vu = vu || std::abs (ev.extra - 0.3f) < 1.0e-4f;
                fin = fin || droz::boson::finGeste (ev);
            }
        verifier (vu && fin, "mappage : geste envoye (valeur puis fin)");
        droz::boson::Reglages rg;
        rg.ecrire (5, m.plugin->mappeur->instance(), iDens, 0.8f);
        m.plugin->mappeur->traiter();
        verifier (std::abs (pd->getValue() - 0.8f) < 1.0e-3f, "mappage : la ligne de Cosmogony regle la densite");
        curseur = lien.teteActuelle();
        verifier (! lien.recevoir (curseur, ev), "mappage : ce qui est rejoue ne repart pas en geste");
        rg.ecrire (5, 0, 0, 0.0f);
        droz::boson::Annuaire an;
        droz::boson::Fiche f;
        char nom[droz::boson::tailleNomParam];
        verifier (an.lire (m.plugin->mappeur->instance(), f, iDens, nom) && juce::String::fromUTF8 (nom).startsWith ("Densit"), "mappage : inscrit dans l'annuaire");
        // instance gardee dans l'etat
        juce::MemoryBlock etat;
        m.plugin->getStateInformation (etat);
        Banc r;
        r.plugin->setStateInformation (etat.getData(), (int) etat.getSize());
        verifier (r.plugin->mappeur->instance() == m.plugin->mappeur->instance(), "mappage : instance relue avec le projet");
    }

    // Cosmogony annule : le drop suivi s'arrete
    e.drop = droz::boson::PhaseDrop::aucun;
    e.mesureImpact = 0.0;
    lien.publier (e);
    b.jouer (24000);
    verifier (b.plugin->dropProgression.load() == -1.0f, "drop annule par Cosmogony");

    // Cosmogony ferme : son etat laisse n'est plus suivi
    e.drop = droz::boson::PhaseDrop::montee;
    e.mesureImpact = 32.0;
    lien.publier (e);
    lien.quitterMeneur (instance);
    Banc apres;
    apres.jouer (48000);
    verifier (! apres.plugin->cosmogonyEntendu.load() && apres.plugin->dropProgression.load() == -1.0f, "Cosmogony ferme : etat ignore");
}

void testGlisserNom()
{
    // 0.23 (Zomban) : glisser le nom d'une piste (velocite) ne doit retirer aucun pas, meme sur la piste qui porte la clave
    Banc b (256);
    auto& p = *b.plugin;
    b.regler ("style", (float) ddsui::nomsStyles().indexOf ("UK garage"));
    static dds::Motif a0, b0, a1, b1;
    int perdus = 0, avant = 0;
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        dds::generer (p.reglages(), a0, b0, &p.editions());
        dds::Pas pas[dds::maxPas];
        const int n = p.reglages().pas;
        for (int s = 0; s < n; ++s)
        {
            pas[s] = a0.pistes[v].pas[s];
            if (pas[s].on)
                pas[s].vel = (uint8_t) std::min (127, pas[s].vel + 20);
        }
        p.ecrirePartiePiste (0, v, pas, n, true);
        dds::generer (p.reglages(), a1, b1, &p.editions());
        for (int s = 0; s < n; ++s)
        {
            avant += a0.pistes[v].pas[s].on;
            perdus += a0.pistes[v].pas[s].on && ! a1.pistes[v].pas[s].on;
        }
    }
    verifier (perdus == 0, "glisser le nom : aucun pas perdu", juce::String (perdus) + " perdus sur " + juce::String (avant));
    // ce qui joue (export = lecture) : autant de coups avant et apres le glisser, piste par piste
    Banc b2 (256);
    auto& q = *b2.plugin;
    b2.regler ("style", (float) ddsui::nomsStyles().indexOf ("UK garage"));
    q.hostBpm = 120.0;
    PluginProcessor::OptionsExport o;
    o.cycles = 1;
    const auto compte = [&q, &o] (int note) { int c = 0; for (const auto& e : q.notesExport (o)) c += e.note == note; return c; };
    int ecarts = 0;
    juce::String detail;
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        const int note = dds::kitDe (q.reglages()).note[v];
        const int c0 = compte (note);
        dds::generer (q.reglages(), a0, b0, &q.editions());
        for (int ab = 0; ab < 2; ++ab)
        {
            dds::Pas pas[dds::maxPas];
            const int n = q.reglages().pas;
            for (int s = 0; s < n; ++s)
            {
                pas[s] = (ab == 0 ? a0 : b0).pistes[v].pas[s];
                if (pas[s].on)
                    pas[s].vel = (uint8_t) std::min (127, pas[s].vel + 20);
            }
            q.ecrirePartiePiste (ab, v, pas, n, true);
        }
        const int c1 = compte (note);
        if (c1 < c0)
        {
            ++ecarts;
            detail << "piste " << (v + 1) << " : " << c0 << " -> " << c1 << "  ";
        }
    }
    verifier (ecarts == 0, "glisser le nom : ce qui joue garde ses coups", detail);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Drum Sequencer : tests du plugin\n");
    testArret();
    testBoucle();
    testReproductible();
    testMuet();
    testTempoExtremes();
    testEdition();
    testVerrou();
    testMemoire();
    testArc();
    testExport();
    testGroove();
    testAnciensEtats();
    testHauteur();
    testCourbes();
    testBibliotheque();
    testBibliothequeCourbes();
    testPistesAjoutees();
    testDrumMachine();
    testBanques();
    testConditions();
    testAnnonces();
    testCompleter();
    testFreezeDrop();
    testAutourDeMaGrille();
    testMesRegles();
    testRegenererUnePartie();
    testCosmogony();
    testBibliothequeVisuelle();
    testCarteNotes();
    testFillsOrchestres();
    testGlisserNom();
    testInterface2412();
    testKitVariable();
    rendreWav (argc > 1 ? juce::File (juce::String (argv[1])) : juce::File());
    std::printf ("%s\n", echecs == 0 ? "Tout est bon." : "Des tests echouent.");
    return echecs == 0 ? 0 : 1;
}
