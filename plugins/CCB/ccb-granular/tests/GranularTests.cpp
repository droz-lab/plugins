// Tests DSP de CCB Granular : moteur de grains, enveloppe, gammes, samples embarques.

#include "TestCommon.h"
#include "dsp/granular/GranularEngine.h"
#include "dsp/granular/GranularWarp.h"
#include "dsp/granular/GranularTonal.h"

using namespace ccb::granular;

namespace
{
    int fails = 0;
    void check (bool ok, const juce::String& what)
    {
        std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
        if (! ok) ++fails;
    }

    constexpr double fs = 48000.0;
    constexpr int block = 256;

    /** Sinus pur a la frequence du Do 60 (261.63 Hz), mono ou stereo. */
    SampleData::Ptr makeSine (double seconds, int channels = 1, double freq = 261.6256)
    {
        SampleData::Ptr s = new SampleData();
        const int n = (int) (fs * seconds);
        s->audio.setSize (channels, n);
        for (int c = 0; c < channels; ++c)
            for (int i = 0; i < n; ++i)
                s->audio.setSample (c, i, (float) (0.5 * std::sin (juce::MathConstants<double>::twoPi * freq * i / fs)));
        s->sampleRate = fs;
        s->name = "sine.wav";
        s->computePeaks();
        return s;
    }

    GranularEngine::Settings baseSettings()
    {
        GranularEngine::Settings s;
        for (auto& l : s.lanes)
        {
            l.sizeMs = 80.0f; l.density = 40.0f; l.cloud = false;
            l.spray = 0.0f; l.spread = 0.0f; l.volumeDb = 0.0f; l.position = 0.4f;
            l.mute = true;   // chaque test active les lanes qu'il veut
        }
        s.env.attackMs = 5.0f; s.env.decayMs = 50.0f; s.env.sustain = 1.0f; s.env.releaseMs = 100.0f;
        s.env.curveA = s.env.curveD = s.env.curveR = 0.0f;
        return s;
    }

    /** Joue des notes et rend `seconds` secondes. Les notes sont relachees a releaseAt (s). */
    juce::AudioBuffer<float> play (GranularEngine& e, std::initializer_list<int> notes, double seconds, double releaseAt = 1.0e9)
    {
        const int total = (int) (seconds * fs);
        juce::AudioBuffer<float> out (2, total), buf (2, block);
        out.clear();
        bool released = false;
        for (int pos = 0; pos < total; pos += block)
        {
            juce::MidiBuffer midi;
            if (pos == 0)
                for (int n : notes) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
            if (! released && pos / fs >= releaseAt)
            {
                for (int n : notes) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                released = true;
            }
            const int n = juce::jmin (block, total - pos);
            buf.setSize (2, n, false, false, true);
            e.process (buf, midi);
            for (int c = 0; c < 2; ++c)
                out.copyFrom (c, pos, buf, c, 0, n);
        }
        return out;
    }

    float rms (const juce::AudioBuffer<float>& b, int start, int len)
    {
        double acc = 0.0;
        for (int c = 0; c < 2; ++c)
            for (int i = start; i < start + len; ++i)
                acc += (double) b.getSample (c, i) * b.getSample (c, i);
        return (float) std::sqrt (acc / (2.0 * len));
    }

    /** Frequence par passages a zero montants (canal gauche). */
    double zeroCrossFreq (const juce::AudioBuffer<float>& b, int start, int len)
    {
        int crossings = 0;
        const float* d = b.getReadPointer (0);
        for (int i = start + 1; i < start + len; ++i)
            if (d[i - 1] <= 0.0f && d[i] > 0.0f) ++crossings;
        return crossings * fs / len;
    }

    bool finite (const juce::AudioBuffer<float>& b)
    {
        for (int c = 0; c < b.getNumChannels(); ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (! std::isfinite (b.getSample (c, i))) return false;
        return true;
    }
}

int runGranularTests()
{
    std::printf ("CCB Granular\n");
    fails = 0;

    // Le moteur doit tenir sur la pile (1 Mo par defaut sous Windows)
    check (sizeof (GranularEngine) < 128 * 1024, "Moteur leger sur la pile (" + juce::String ((int) sizeof (GranularEngine) / 1024) + " Ko)");

    // --- Fonctions partagees ----------------------------------------------------
    check (scanSpeed (0.0f) == 0.0f && scanSpeed (0.04f) == 0.0f && scanSpeed (-0.04f) == 0.0f, "Scan : zone morte au centre (Arret)");
    check (std::abs (scanSpeed (1.0f) - 4.0f) < 1e-4f && std::abs (scanSpeed (-1.0f) + 4.0f) < 1e-4f, "Scan : x4 en butee, dans les deux sens");
    check (octaveProbability (0.0f) == 0.0f && std::abs (octaveProbability (1.0f) - 1.0f) < 1e-5f, "Octave : rien au centre, 100 % en butee");
    {
        bool ok = true;
        for (float c = -0.9f; c <= 0.9f; c += 0.1f)
            ok &= std::abs (curveForMidpoint (envCurve (0.5f, c)) - c) < 0.01f;
        check (ok, "Enveloppe : la poignee de courbe retrouve la courbe (inverse exacte)");
        check (std::abs (envCurve (0.3f, 0.0f) - 0.3f) < 1e-5f, "Enveloppe : courbe 0 = droite");
    }
    {
        const int major = effectiveScaleMask (1, 0);
        check (quantizeToScale (61.4f, 0, major) == 62.0f, "Gamme : 61.4 en Do majeur -> Re (62)");
        check (quantizeToScale (61.4f, 1, major) == 61.0f, "Gamme : tonique Do# -> 61 est dans la gamme");
        check (quantizeToScale (66.0f, 9, effectiveScaleMask (2, 0)) == 65.0f || quantizeToScale (66.0f, 9, effectiveScaleMask (2, 0)) == 67.0f,
               "Gamme : La mineur, Fa# arrondi sur Fa ou Sol");
        check (effectiveScaleMask (persoScaleIndex(), 0) == 1, "Gamme Perso vide : la tonique reste");
        check (scaleNames().size() == (int) scales().size() && noteNames().size() == 12, "Noms des gammes et des notes");
    }
    {
        bool ok = true;
        for (int w = 0; w < numWindows; ++w)
            ok &= GranularEngine::windowValue (w, 0.0f, 0.5f) < 0.02f && GranularEngine::windowValue (w, 1.0f, 0.5f) < 0.02f;
        check (ok, "Fenetres : nulles aux bords (pas de clic)");
        check (GranularEngine::windowValue (0, 0.5f, 0.5f) > 0.99f, "Fenetre Hann : 1 au sommet");
        check (GranularEngine::windowValue (0, 0.04f + 0.092f, 0.1f) > 0.99f, "Forme : sommet deplace vers l'attaque");
    }

    // --- Silence sans sample ----------------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        e.setSettings (s);
        e.prepare (fs, block);
        auto out = play (e, { 60 }, 0.5);
        check (out.getMagnitude (0, out.getNumSamples()) == 0.0f, "Sans sample : silence");
    }

    // --- Hauteur : la note jouee transpose les grains ---------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        s.lanes[0].sizeMs = 200.0f; s.lanes[0].density = 10.0f;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        auto c4 = play (e, { 60 }, 1.0);
        const double f60 = zeroCrossFreq (c4, (int) (0.3 * fs), (int) (0.6 * fs));
        check (rms (c4, (int) (0.3 * fs), (int) (0.6 * fs)) > 0.05f, "Note 60 : le sample sonne");
        check (std::abs (f60 - 261.6) < 6.0, "Note 60 : hauteur d'origine (" + juce::String (f60, 1) + " Hz)");

        e.reset();
        auto c5 = play (e, { 72 }, 1.0);
        const double f72 = zeroCrossFreq (c5, (int) (0.3 * fs), (int) (0.6 * fs));
        check (std::abs (f72 - 523.3) < 10.0, "Note 72 : une octave plus haut (" + juce::String (f72, 1) + " Hz)");

        s.lanes[0].tuneSt = -12;
        e.setSettings (s);
        e.reset();
        auto t = play (e, { 72 }, 1.0);
        const double ft = zeroCrossFreq (t, (int) (0.3 * fs), (int) (0.6 * fs));
        check (std::abs (ft - 261.6) < 6.0, "Accord -12 st : retombe sur 261 Hz (" + juce::String (ft, 1) + " Hz)");
    }

    // --- Key coupe : hauteur fixe, un seul nuage pour un accord -------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        s.lanes[0].key = false;
        s.lanes[0].sizeMs = 200.0f; s.lanes[0].density = 10.0f;   // grains en phase (voir le test de hauteur)
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        auto one = play (e, { 60 }, 1.0);
        e.reset();
        auto chord = play (e, { 72, 76, 79, 84 }, 1.0);
        const float r1 = rms (one, (int) (0.3 * fs), (int) (0.6 * fs));
        const float r4 = rms (chord, (int) (0.3 * fs), (int) (0.6 * fs));
        check (r1 > 0.05f && std::abs (r4 / r1 - 1.0f) < 0.25f,
               "Key coupe : un accord de 4 notes = un seul nuage (rapport " + juce::String (r4 / r1, 2) + ")");
        const double f = zeroCrossFreq (chord, (int) (0.3 * fs), (int) (0.6 * fs));
        check (std::abs (f - 261.6) < 6.0, "Key coupe : hauteur fixe quelle que soit la note (" + juce::String (f, 1) + " Hz)");
    }

    // --- Enveloppe : release jusqu'au silence ------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[1].mute = false;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (1, makeSine (4.0, 2));
        auto out = play (e, { 64 }, 1.2, 0.5);
        check (rms (out, (int) (0.3 * fs), (int) (0.15 * fs)) > 0.05f, "Lane 2 stereo : sonne pendant la note");
        check (out.getMagnitude ((int) (0.8 * fs), (int) (0.4 * fs)) < 1.0e-4f, "Release termine : silence");
        check (e.getActiveVoices() == 0, "Release termine : plus aucune voix active");
    }

    // --- Mute / solo ------------------------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false; s.lanes[1].mute = false; s.lanes[1].solo = true;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        auto out = play (e, { 60 }, 0.6);
        check (out.getMagnitude ((int) (0.2 * fs), (int) (0.3 * fs)) < 1.0e-4f, "Solo sur une lane vide : la lane 1 se tait");
    }

    // --- Cas extremes : pas de NaN, niveau borne ---------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        for (auto& l : s.lanes)
        {
            l.mute = false; l.density = 200.0f; l.sizeMs = 2000.0f; l.cloud = true;
            l.spray = 1.0f; l.spread = 1.0f; l.reverse = 0.5f; l.randomCt = 1200.0f; l.octave = 1.0f;
            l.scan = 1.0f; l.window = 4; l.shape = 0.0f; l.pitch = 24;
        }
        s.voices = 16;
        e.setSettings (s);
        e.prepare (fs, block);
        for (int l = 0; l < numLanes; ++l)
            e.getBank().set (l, makeSine (0.5, 2, 1000.0));
        auto out = play (e, { 36, 48, 60, 72, 84, 96, 100, 40, 43, 47, 50, 53, 57, 62, 65, 67 }, 1.5);
        check (finite (out), "Extremes : aucune valeur NaN / infinie");
        check (out.getMagnitude (0, out.getNumSamples()) < 8.0f,
               "Extremes : niveau borne (crete " + juce::String (out.getMagnitude (0, out.getNumSamples()), 2) + ")");
    }

    // --- Tete de lecture : Scan, Freeze --------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        s.lanes[0].scan = 0.6f;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (8.0));
        play (e, { 60 }, 0.5);
        const float moved = e.getPlayhead (0);
        check (moved > 0.405f, "Scan : la tete avance pendant la note (" + juce::String (moved, 3) + ")");

        s.lanes[0].freeze = true;
        e.setSettings (s);
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer none;
        const float before = e.getPlayhead (0);
        for (int i = 0; i < 40; ++i) e.process (buf, none);
        check (std::abs (e.getPlayhead (0) - before) < 1.0e-6f, "Freeze : la tete ne bouge plus");

        s.lanes[0].freeze = false;
        e.setSettings (s);
        e.setPlayheadHeld (0, true);
        const float held = e.getPlayhead (0);
        for (int i = 0; i < 40; ++i) e.process (buf, none);
        check (std::abs (e.getPlayhead (0) - held) < 1.0e-6f, "Tete tenue a la souris : le Scan est suspendu");
        e.setPlayheadHeld (0, false);

        GranularEngine::GrainEvent ev[256];
        check (e.popGrainEvents (ev, 256) > 0, "Affichage : des grains sont signales a l'interface");
    }

    // --- Mono / Legato ------------------------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        s.lanes[0].mute = false;
        s.mode = PlayMode::legato;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        play (e, { 60, 64, 67 }, 0.3);
        check (e.getActiveVoices() == 1, "Legato : une seule voix pour un accord");
    }

    // --- Sample embarque (FLAC) ---------------------------------------------------
    {
        auto s = makeSine (1.0, 2);
        juce::MemoryBlock flac;
        const bool enc = encodeEmbedded (*s, flac);
        auto back = enc ? loadEmbedded (flac, s->name, "") : nullptr;
        check (enc && back != nullptr && back->numFrames() == s->numFrames() && back->audio.getNumChannels() == 2,
               "Sample embarque : FLAC aller-retour (" + juce::String ((int) flac.getSize() / 1024) + " Ko)");
        if (back != nullptr)
        {
            float err = 0.0f;
            for (int i = 0; i < s->numFrames(); ++i)
                err = juce::jmax (err, std::abs (back->audio.getSample (0, i) - s->audio.getSample (0, i)));
            check (err < 1.0e-5f, "Sample embarque : fidele (ecart " + juce::String (err, 7) + ")");
            check (back->peaks.size() == (size_t) SampleData::numPeaks * 2, "Sample embarque : resume de forme d'onde");
        }
        check (formatManager().getNumKnownFormats() >= 4 && isSupportedFile (juce::File ("/x/boucle.MP3")),
               "Formats : WAV, AIFF, FLAC, MP3 acceptes");
    }

    // --- v2 : grains colores ------------------------------------------------------
    {
        auto run = [] (int colour, float dose)
        {
            GranularEngine e;
            auto s = baseSettings();
            auto& L = s.lanes[0];
            L.mute = false; L.sizeMs = 200.0f; L.density = 10.0f;
            L.colorDose = dose; L.colorInt = 1.0f;
            L.colors = { colour == 0, colour == 1, colour == 2, colour == 3 };
            e.setSettings (s);
            e.prepare (fs, block);
            e.getBank().set (0, makeSine (4.0));
            return play (e, { 60 }, 0.8);
        };
        const auto clean = run (0, 0.0f);
        const char* names[] = { "Tape", "Crush", "Drive", "Filter" };
        for (int c = 0; c < 4; ++c)
        {
            const auto col = run (c, 1.0f);
            double diff = 0.0;
            for (int i = (int) (0.3 * fs); i < (int) (0.7 * fs); ++i)
                diff += std::abs (col.getSample (0, i) - clean.getSample (0, i));
            diff /= 0.4 * fs;
            check (finite (col) && diff > 0.002 && col.getMagnitude (0, col.getNumSamples()) < 2.0f,
                   juce::String ("Grains colores ") + names[c] + " : le son change, reste borne (ecart moyen " + juce::String (diff, 4) + ")");
        }
    }

    // --- v2 : zone de grains ---------------------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        auto& L = s.lanes[0];
        L.mute = false; L.zoneStart = 0.6f; L.zoneEnd = 0.7f; L.position = 0.1f; L.scan = 1.0f; L.spray = 1.0f;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        bool inside = true;
        GranularEngine::GrainEvent ev[1024];
        for (int k = 0; k < 8; ++k)
        {
            play (e, { 60 }, 0.1);
            const float h = e.getPlayhead (0);
            inside &= h >= 0.6f - 1.0e-4f && h <= 0.7f + 1.0e-4f;
            const int n = e.popGrainEvents (ev, 1024);
            for (int i = 0; i < n; ++i)
                inside &= ev[i].position >= 0.6f - 1.0e-4f && ev[i].position <= 0.7f + 1.0e-4f;
        }
        check (inside, "Zone : la tete et tous les grains restent dans la zone");
    }

    // --- v2 : synchro au tempo -------------------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        auto& L = s.lanes[0];
        L.mute = false; L.sync = true; L.cloud = false; L.sizeDiv = 7; L.densDiv = 7;   // 1/4
        e.setSettings (s);
        e.prepare (fs, block);
        e.setTransport (120.0, 0.0, false);
        e.getBank().set (0, makeSine (4.0));
        play (e, { 60 }, 2.05);
        GranularEngine::GrainEvent ev[1024];
        const int n = e.popGrainEvents (ev, 1024);
        check (n >= 4 && n <= 6 && std::abs (ev[0].duration - 0.5f) < 1.0e-3f,
               "Sync : 1/4 a 120 BPM = un grain de 0.5 s par temps (" + juce::String (n) + " grains en 2 s)");
        check (std::abs (syncScanMultiple (0.0f)) < 1.0e-6f && std::abs (syncScanMultiple (1.0f) - 4.0f) < 1.0e-6f
               && std::abs (syncScanMultiple (-0.5f) + 0.5f) < 1.0e-6f, "Sync : Scan en multiples du tempo, Arret au centre");
    }

    // --- Filtre de lane (coupe-bas / coupe-haut) ---------------------------------------
    {
        auto level = [] (float lowCut, float highCut)
        {
            GranularEngine e;
            auto s = baseSettings();
            auto& L = s.lanes[0];
            L.mute = false; L.sizeMs = 200.0f; L.density = 10.0f; L.lowCut = lowCut; L.highCut = highCut;
            e.setSettings (s);
            e.prepare (fs, block);
            e.getBank().set (0, makeSine (4.0));
            auto out = play (e, { 60 }, 0.8);
            return rms (out, (int) (0.4 * fs), (int) (0.3 * fs));
        };
        const float open = level (20.0f, 20000.0f), lc = level (2000.0f, 20000.0f), hc = level (20.0f, 60.0f);
        check (open > 0.05f && lc < open * 0.03f && hc < open * 0.03f,
               "Filtre de lane : coupe-bas 2 kHz et coupe-haut 60 Hz eteignent un Do 261 Hz ("
                   + juce::String (juce::Decibels::gainToDecibels (lc / open), 1) + " / "
                   + juce::String (juce::Decibels::gainToDecibels (hc / open), 1) + " dB)");
        check (std::abs (level (20.0f, 20000.0f) / open - 1.0f) < 0.02f, "Filtre de lane grand ouvert : niveau inchange");
    }

    // --- Plafond de grains ---------------------------------------------------------------
    {
        GranularEngine e;
        auto s = baseSettings();
        auto& L = s.lanes[0];
        L.mute = false; L.sizeMs = 600.0f; L.density = 200.0f; L.cloud = false;
        e.setSettings (s);
        e.prepare (fs, block);
        e.getBank().set (0, makeSine (4.0));
        play (e, { 60 }, 0.8);
        GranularEngine::GrainEvent ev[1024];
        const int n = e.popGrainEvents (ev, 1024);
        check (n > 140, "Plafond de grains remonte : 200 grains/s de 600 ms passent (" + juce::String (n) + " grains en 0.8 s)");
    }

    // --- Separation tonal / transitoires -------------------------------------------------
    {
        // Un La 220 Hz tenu + des clics secs toutes les 250 ms
        SampleData::Ptr smp = new SampleData();
        const int n = (int) (2.0 * fs);
        smp->audio.setSize (2, n);
        juce::Random rr (9);
        for (int i = 0; i < n; ++i)
        {
            float v = 0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / fs);
            const int ph = i % (int) (0.25 * fs);
            if (ph < 96) v += (rr.nextFloat() * 2.0f - 1.0f) * 0.9f * std::exp (-(float) ph / 20.0f);
            smp->audio.setSample (0, i, v);
            smp->audio.setSample (1, i, v);
        }
        smp->sampleRate = fs;
        smp->computePeaks();
        auto layers = separateLayers (*smp);
        check (layers != nullptr && layers->tonal.getNumSamples() == n, "Separation : couches calculees");
        if (layers != nullptr)
        {
            float sumErr = 0.0f;
            for (int i = 0; i < n; i += 3)
                sumErr = juce::jmax (sumErr, std::abs (layers->tonal.getSample (0, i) + layers->transient.getSample (0, i) - smp->audio.getSample (0, i)));
            check (sumErr < 1.0e-5f, "Separation : tonal + transitoires = original");

            // Energie des clics (ecart au La pur, autour de chaque clic) et du La (entre les clics)
            auto clickRms = [&] (const juce::AudioBuffer<float>& b)
            {
                double acc = 0; int cnt = 0;
                for (int c = 1; c < 7; ++c)
                    for (int i = -256; i < 512; ++i)
                    {
                        const int k = c * (int) (0.25 * fs) + i;
                        const float x = b.getSample (0, k) - 0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * k / fs);
                        acc += x * x; ++cnt;
                    }
                return std::sqrt (acc / cnt);
            };
            auto toneRms = [&] (const juce::AudioBuffer<float>& b)
            {
                double acc = 0; int cnt = 0;
                for (int c = 1; c < 7; ++c)
                    for (int i = 3000; i < 8000; ++i) { const float x = b.getSample (0, c * (int) (0.25 * fs) + i); acc += x * x; ++cnt; }
                return std::sqrt (acc / cnt);
            };
            const double clicksIn = clickRms (smp->audio), clicksTonal = clickRms (layers->tonal);
            const double toneIn = toneRms (smp->audio), toneTonal = toneRms (layers->tonal), toneTrans = toneRms (layers->transient);
            check (clicksTonal < clicksIn * 0.3, "Separation : les clics quittent la couche tonale ("
                   + juce::String (juce::Decibels::gainToDecibels ((float) (clicksTonal / clicksIn)), 1) + " dB)");
            check (toneTonal > toneIn * 0.85 && toneTrans < toneIn * 0.25, "Separation : le La reste dans la couche tonale ("
                   + juce::String ((float) (toneTonal / toneIn), 2) + ", transitoires " + juce::String ((float) (toneTrans / toneIn), 2) + ")");
        }

        // Dans le moteur : Tonal a fond = les clics disparaissent des grains, Trim +12 dB = 4x plus fort
        auto run = [&] (float tonal, float trimDb, bool withLayers)
        {
            GranularEngine e;
            auto st = baseSettings();
            auto& L = st.lanes[0];
            L.mute = false; L.sizeMs = 400.0f; L.density = 8.0f; L.tonal = tonal; L.trimDb = trimDb; L.spray = 1.0f; L.cloud = true;
            e.setSettings (st);
            e.prepare (fs, block);
            e.getBank().set (0, smp);
            if (withLayers) e.getBank().setLayers (0, layers);
            auto out = play (e, { 60 }, 1.5);
            return out;
        };
        const auto plain = run (0.0f, 0.0f, true), smooth = run (1.0f, 0.0f, true), loud = run (0.0f, 12.0f, true);
        auto crest = [&] (const juce::AudioBuffer<float>& b)
        {
            const int a0 = (int) (0.4 * fs), len = (int) (1.0 * fs);
            return b.getMagnitude (0, a0, len) / juce::jmax (1.0e-6f, rms (b, a0, len));
        };
        check (crest (smooth) < crest (plain) * 0.75f, "Tonal a fond : grains plus lisses (facteur de crete "
               + juce::String (crest (plain), 1) + " -> " + juce::String (crest (smooth), 1) + ")");
        const float ratio = rms (loud, (int) (0.4 * fs), (int) fs) / rms (plain, (int) (0.4 * fs), (int) fs);
        check (std::abs (ratio - 3.98f) < 0.2f, "Trim +12 dB : grains 4x plus forts (x" + juce::String (ratio, 2) + ")");
    }

    // --- v3 : warp -------------------------------------------------------------------
    {
        // Boucle de batterie synthetique a 100 BPM, 2 mesures
        const double bpm = 100.0, beat = 60.0 / bpm;
        SampleData::Ptr loop = new SampleData();
        const int n = (int) (8 * beat * fs);
        loop->audio.setSize (1, n);
        loop->audio.clear();
        juce::Random r (5);
        for (int b = 0; b < 8; ++b)
            for (int i = 0; i < (int) (0.15 * fs); ++i)
            {
                const double t = i / fs;
                const float v = (float) ((std::sin (juce::MathConstants<double>::twoPi * (60.0 + 140.0 * std::exp (-t * 30.0)) * t)
                                          + (b % 2 ? 0.6 * (r.nextFloat() * 2.0 - 1.0) : 0.0)) * std::exp (-t * 18.0) * 0.7);
                loop->audio.setSample (0, (int) (b * beat * fs) + i, v);
            }
        loop->sampleRate = fs;
        loop->computePeaks();

        const auto an = analyseSample (*loop);
        check (std::abs (an.bpm - bpm) < 1.0, "Warp : tempo detecte (" + juce::String (an.bpm, 2) + " BPM pour 100)");
        check (an.transients.size() >= 7 && an.transients.size() <= 10, "Warp : attaques detectees (" + juce::String ((int) an.transients.size()) + " pour 8)");

        const WarpMap map (WarpMap::defaults (loop->lengthSeconds(), an.bpm));
        check (std::abs (map.totalBeats() - 8.0) < 0.05, "Warp : la boucle fait 8 temps");
        check (std::abs (map.srcAtBeat (4.0) - 4 * beat) < 0.01 && std::abs (map.beatAtSrc (map.srcAtBeat (3.3)) - 3.3) < 1.0e-6,
               "Warp : carte des marqueurs aller-retour");

        const char* names[] = { "Beats", "Tones", "Texture", "Complex" };
        for (int m = 0; m < 4; ++m)
        {
            auto w = renderWarp (*loop, map, (WarpMode) m, 120.0, an.transients);
            const double expect = 8.0 * 60.0 / 120.0;
            const bool lenOk = w != nullptr && std::abs (w->lengthSeconds() - expect) < 0.01;
            float rmsSrc = loop->audio.getRMSLevel (0, 0, n), rmsOut = w != nullptr ? w->audio.getRMSLevel (0, 0, w->numFrames()) : 0.0f;
            const float ratio = rmsOut / juce::jmax (1.0e-6f, rmsSrc);
            bool ok = lenOk && ratio > 0.5f && ratio < 2.0f && w->warpTempo > 119.0;
            for (int i = 0; ok && i < w->numFrames(); i += 7) ok &= std::isfinite (w->audio.getSample (0, i));
            check (ok, juce::String ("Warp ") + names[m] + " : 100 -> 120 BPM, " + juce::String (expect, 2) + " s, niveau garde (x"
                           + juce::String (ratio, 2) + ")");
        }

        // Marqueur deplace : l'attaque du 3e temps tombe sur le temps 2.5
        auto moved = map.get();
        moved.insert (moved.begin() + 1, { 2 * beat, 2.5 });
        const WarpMap mm (WarpMap::sanitise (moved, loop->lengthSeconds()));
        auto w = renderWarp (*loop, mm, WarpMode::beats, 120.0, an.transients);
        const int at = (int) (2.5 * 0.5 * fs);
        check (w != nullptr && w->audio.getMagnitude (0, at, (int) (0.02 * fs)) > 0.3f
                   && w->audio.getMagnitude (0, at - (int) (0.06 * fs), (int) (0.05 * fs)) < 0.05f,
               "Warp Beats : l'attaque deplacee tombe sur son nouveau temps");

        const auto clean = WarpMap::sanitise ({ { 0.5, 9.0 }, { 0.0, 0.0 }, { 0.3, 1.0 }, { 0.4, 0.5 }, { 4.8, 8.0 } }, 4.8);
        bool mono = clean.front().src == 0.0 && clean.back().src == 4.8;
        for (size_t i = 1; i < clean.size(); ++i) mono &= clean[i].src > clean[i - 1].src && clean[i].beat > clean[i - 1].beat;
        check (mono, "Warp : marqueurs remis en ordre (debut et fin gardes, croissants)");
    }

    std::printf ("  -> %d echec%s\n", fails, fails > 1 ? "s" : "");
    return fails;
}

// Rendu d'ecoute : le synthe de demonstration charge dans les trois lanes,
// un accord tenu 6 s (nappe), puis le meme avec Octave et Reverse.
int renderGranular (const juce::File& dir, const juce::AudioBuffer<float>& dry, double rate)
{
    auto render = [&] (const juce::String& name, auto&& tweak)
    {
        GranularEngine e;
        auto s = baseSettings();
        for (int l = 0; l < numLanes; ++l)
        {
            auto& L = s.lanes[(size_t) l];
            L.mute = false; L.volumeDb = -3.0f; L.cloud = true; L.spread = 0.6f; L.spray = 0.08f;
            L.position = 0.15f + 0.3f * (float) l; L.scan = 0.2f; L.sizeMs = 180.0f; L.density = 18.0f;
        }
        s.env.attackMs = 600.0f; s.env.releaseMs = 2000.0f; s.env.sustain = 0.8f;
        tweak (s);
        e.setSettings (s);
        e.prepare (rate, block);
        SampleData::Ptr smp = new SampleData();
        smp->audio.makeCopyOf (dry);
        smp->sampleRate = rate;
        smp->computePeaks();
        for (int l = 0; l < numLanes; ++l)
            e.getBank().set (l, smp);
        const int total = (int) (8.0 * rate);
        juce::AudioBuffer<float> out (2, total), buf (2, block);
        for (int pos = 0; pos < total; pos += block)
        {
            juce::MidiBuffer midi;
            if (pos == 0) for (int n : { 57, 60, 64 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 90), 0);
            if (pos / rate >= 6.0 && (pos - block) / rate < 6.0) for (int n : { 57, 60, 64 }) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            const int n = juce::jmin (block, total - pos);
            buf.setSize (2, n, false, false, true);
            e.process (buf, midi);
            for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, n);
        }
        ccbtest::writeWav (dir.getChildFile (name), out, rate);
    };
    render ("granular_01_nappe.wav", [] (GranularEngine::Settings&) {});
    render ("granular_02_octaves_reverse.wav", [] (GranularEngine::Settings& s)
    {
        for (auto& L : s.lanes) { L.octave = 0.5f; L.reverse = 0.4f; L.randomCt = 30.0f; }
    });
    return 0;
}
