// Acharnement (27/12) : ce qu'un vrai live fait subir a un plugin, tout en meme temps et au hasard (seme).
//   - le son sur son propre fil : notes, transport qui saute, boucle, change de tempo, automation comme un hote VST3
//     (les valeurs arrivent sur le fil audio), blocs irreguliers ;
//   - l'interface a l'ecran sur le fil des messages : clics, glisses, molette, touches, menus, fenetre ouverte et fermee ;
//   - la fenetre du plugin fermee avec chacun de ses menus et dialogues ouverts (leurs reponses arrivent apres) ;
//   - le projet enregistre et rouvert, la frequence qui change, une deuxieme instance qui va et vient (zones Boson).
// Les autres tests font tout sur un seul fil : ils ne voient ni les courses entre fils, ni les gestes a la souris.
// A lancer aussi avec les detecteurs du compilateur (-fsanitize=address,undefined puis -fsanitize=thread).
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <iterator>
#include <memory>
#include <random>
#include <thread>
#include <vector>

namespace acharnement
{
struct Tete final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (bpm);
        i.setTimeSignature (TimeSignature { num, 4 });
        i.setPpqPosition (ppq);
        i.setPpqPositionOfLastBarStart (std::floor (ppq / num) * num);
        i.setTimeInSamples ((juce::int64) (ppq * 60.0 / bpm * sr));
        i.setTimeInSeconds (ppq * 60.0 / bpm);
        i.setIsPlaying (joue);
        i.setIsLooping (boucle);
        i.setLoopPoints (LoopPoints { 0.0, 16.0 });
        return i;
    }
    double bpm = 128.0, ppq = 0.0, sr = 48000.0;
    int num = 4;
    bool joue = true, boucle = false;
};

/** Un plugin et son fil audio. */
class Banc
{
public:
    Banc (std::unique_ptr<juce::AudioProcessor> plugin, unsigned graine) : proc (std::move (plugin)), rng (graine)
    {
        preparer();
        proc->setPlayHead (&tete);
        fil = std::thread ([this] { tourner(); });
    }
    ~Banc()
    {
        fin = true;
        fil.join();
        proc->setPlayHead (nullptr);
        proc->releaseResources();
    }

    /** Frequence et taille de bloc changees, comme l'hote : jamais pendant un bloc. */
    void repreparer (double sr, int bloc)
    {
        const juce::ScopedLock sl (porte);
        proc->releaseResources();
        freq = sr;
        taille = bloc;
        preparer();
    }

    std::unique_ptr<juce::AudioProcessor> proc;
    std::atomic<long> blocs { 0 }, nonFinis { 0 };
    std::atomic<double> pireMs { 0.0 };
    std::atomic<int> geste { 0 }; // pour savoir ce qui tournait en cas de blocage

private:
    void preparer()
    {
        auto l = proc->getBusesLayout();
        for (auto* bus : { &l.inputBuses, &l.outputBuses })
            if (! bus->isEmpty())
                bus->getReference (0) = juce::AudioChannelSet::stereo();
        if (proc->checkBusesLayoutSupported (l))
            proc->setBusesLayout (l);
        proc->setRateAndBufferSizeDetails (freq, taille);
        proc->prepareToPlay (freq, taille);
        tampon.setSize (std::max ({ 2, proc->getTotalNumInputChannels(), proc->getTotalNumOutputChannels() }), taille);
        tete.sr = freq;
    }

    int d (int n) { return (int) (rng() % (unsigned) n); }

    void tourner()
    {
        juce::MidiBuffer midi;
        auto& ps = proc->getParameters();
        while (! fin)
        {
            {
                const juce::ScopedLock sl (porte);
                const int n = d (4) == 0 ? 1 + d (taille) : taille;
                if (d (400) == 0) tete.joue = ! tete.joue;
                if (d (500) == 0) tete.ppq = d (3) == 0 ? 0.0 : (double) d (4096) * 0.25 - 8.0;
                if (d (700) == 0) tete.bpm = 20.0 + d (300);
                if (d (3000) == 0) tete.num = 2 + d (6);
                if (d (900) == 0) tete.boucle = ! tete.boucle;
                midi.clear();
                for (int k = d (4) == 0 ? d (6) : 0; k > 0; --k)
                {
                    const int canal = d (3) == 0 ? 16 : 1 + d (16), note = d (128), ou = d (n);
                    switch (d (8))
                    {
                        case 0: midi.addEvent (juce::MidiMessage::controllerEvent (canal, d (128), d (128)), ou); break;
                        case 1: midi.addEvent (juce::MidiMessage::programChange (canal, d (128)), ou); break;
                        case 2: midi.addEvent (juce::MidiMessage::pitchWheel (canal, d (16384)), ou); break;
                        case 3: case 4: midi.addEvent (juce::MidiMessage::noteOff (canal, note), ou); break;
                        default: midi.addEvent (juce::MidiMessage::noteOn (canal, note, (juce::uint8) (1 + d (127))), ou); break;
                    }
                }
                // automation : l'enveloppe VST3 de JUCE donne les valeurs sur le fil audio, juste avant le bloc
                if (! ps.isEmpty() && d (6) == 0)
                    for (int k = 1 + d (4); k > 0; --k)
                    {
                        auto* p = ps[d (ps.size())];
                        const float v = d (5) == 0 ? (float) d (2) : (float) d (10001) / 10000.0f;
                        p->setValue (v);
                        p->sendValueChangedMessageToListeners (v);
                    }
                juce::AudioBuffer<float> vue (tampon.getArrayOfWritePointers(), tampon.getNumChannels(), n);
                for (int c = 0; c < vue.getNumChannels(); ++c)
                    for (int i = 0; i < n; ++i)
                        vue.setSample (c, i, ((float) d (2001) / 1000.0f - 1.0f) * 0.2f);
                const auto t0 = juce::Time::getMillisecondCounterHiRes();
                {
                    const juce::ScopedLock verrou (proc->getCallbackLock());
                    if (! proc->isSuspended())
                        proc->processBlock (vue, midi);
                }
                const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
                if (ms > pireMs.load()) pireMs = ms;
                for (int c = 0; c < std::min (vue.getNumChannels(), proc->getTotalNumOutputChannels()); ++c)
                    for (int i = 0; i < n; ++i)
                        if (! std::isfinite (vue.getSample (c, i)))
                        {
                            ++nonFinis;
                            break;
                        }
                if (tete.joue) tete.ppq += n / freq * tete.bpm / 60.0;
                if (tete.boucle && tete.ppq >= 16.0) tete.ppq = 0.0;
                ++blocs;
            }
            std::this_thread::sleep_for (std::chrono::microseconds (300)); // laisse l'interface prendre la porte
        }
    }

    std::minstd_rand rng;
    Tete tete;
    juce::AudioBuffer<float> tampon;
    juce::CriticalSection porte;
    double freq = 48000.0;
    int taille = 512;
    std::atomic<bool> fin { false };
    std::thread fil;
};

/** Le robot : un geste au hasard toutes les quelques millisecondes, sur le fil des messages. */
class Robot final : private juce::Timer
{
public:
    Robot (std::function<std::unique_ptr<juce::AudioProcessor>()> f, double secondes, unsigned graine)
        : fabrique (std::move (f)), rng (graine), dureeMs (secondes * 1000.0)
    {
        banc = std::make_unique<Banc> (fabrique(), graine + 1);
        ouvrir();
        startTimer (8);
    }
    ~Robot() override
    {
        stopTimer();
        fermer();
        autre = nullptr;
        banc = nullptr;
    }
    std::unique_ptr<Banc> banc;
    long gestes = 0, reprises = 0, ouvertures = 0, fermeesSousMenu = 0;

private:
    int d (int n) { return (int) (rng() % (unsigned) juce::jmax (1, n)); }

    void ouvrir()
    {
        if (! banc->proc->hasEditor())
            return;
        fenetre.reset (banc->proc->createEditorAndMakeActive());
        if (fenetre != nullptr)
        {
            fenetre->addToDesktop (0);
            fenetre->setVisible (true);
            ++ouvertures;
        }
    }
    void fermer()
    {
        // sans fermer les menus ni les dialogues d'abord : l'hote ne previent pas, et leurs reponses arrivent APRES
        if (fenetre != nullptr)
            banc->proc->editorBeingDeleted (fenetre.get());
        fenetre = nullptr;
        enfonce = false;
    }

    void souris (bool appuie, juce::Point<float> ou, juce::ComponentPeer& pair)
    {
        auto m = mods;
        if (appuie)
            m = m.withFlags (bouton);
        juce::ModifierKeys::currentModifiers = m;
        pair.handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, ou, m, 0.0f, 0.0f, juce::Time::currentTimeMillis());
    }

    void unGeste()
    {
        auto& bureau = juce::Desktop::getInstance();
        if (bureau.getNumComponents() == 0)
            return;
        // les menus et bulles sont des fenetres a part, les plus recentes en dernier : les viser souvent
        auto* c = bureau.getComponent (d (3) == 0 ? d (bureau.getNumComponents()) : bureau.getNumComponents() - 1);
        auto* pair = c != nullptr ? c->getPeer() : nullptr;
        if (pair == nullptr)
            return;
        if (! enfonce)
            place = { (float) d (c->getWidth()), (float) d (c->getHeight()) };
        const juce::Component::SafePointer<juce::Component> garde (c);
        if (enfonce)
        {
            place += { (float) (d (81) - 40), (float) (d (81) - 40) };
            if (d (4) != 0)
                souris (true, place, *pair);
            else
            {
                enfonce = false;
                souris (false, place, *pair);
            }
            return;
        }
        souris (false, place, *pair); // le survol d'abord
        if (garde == nullptr || garde->getPeer() != pair)
            return;
        switch (d (12))
        {
            case 0:
            {
                juce::MouseWheelDetails w;
                w.deltaX = 0.0f;
                w.deltaY = (float) (d (201) - 100) / 100.0f;
                w.isReversed = w.isInertial = false;
                w.isSmooth = d (2) == 0;
                pair->handleMouseWheel (juce::MouseInputSource::InputSourceType::mouse, place, juce::Time::currentTimeMillis(), w);
                break;
            }
            case 1:
            {
                static const int touches[] = { juce::KeyPress::returnKey, juce::KeyPress::escapeKey, juce::KeyPress::deleteKey,
                                               juce::KeyPress::backspaceKey, juce::KeyPress::upKey, juce::KeyPress::downKey,
                                               juce::KeyPress::leftKey, juce::KeyPress::rightKey, juce::KeyPress::tabKey,
                                               'a', 'c', 'v', 'z', 'y', 'd', '0', '9', ' ' };
                const int t = touches[d ((int) std::size (touches))];
                const auto m = juce::ModifierKeys (d (3) == 0 ? juce::ModifierKeys::ctrlModifier : 0);
                pair->handleKeyPress (juce::KeyPress (t, m, t < 128 ? (juce::juce_wchar) t : 0));
                break;
            }
            default:
                bouton = d (6) == 0 ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier;
                mods = juce::ModifierKeys (d (5) == 0 ? (d (3) == 0 ? juce::ModifierKeys::shiftModifier
                                                         : d (2) == 0 ? juce::ModifierKeys::ctrlModifier : juce::ModifierKeys::altModifier) : 0);
                enfonce = true;
                souris (true, place, *pair);
                if (d (3) != 0 && garde != nullptr && garde->getPeer() == pair) // simple clic
                {
                    enfonce = false;
                    souris (false, place, *pair);
                }
                break;
        }
    }

    /** D'abord : clic gauche puis clic droit partout sur la fenetre, un point tous les 26 pixels. Des qu'un menu ou un
        dialogue s'ouvre, on ferme la fenetre sous lui, et on la rouvre. Faux : fini. */
    bool balayer()
    {
        if (fenetre == nullptr)
            return false;
        const int nx = fenetre->getWidth() / 26, ny = fenetre->getHeight() / 26;
        for (int k = 0; k < 40; ++k, ++point)
        {
            if (point >= 2 * nx * ny)
                return false;
            auto* pair = fenetre->getPeer();
            if (pair == nullptr)
                return false;
            const int i = point / 2;
            const auto avant = juce::Desktop::getInstance().getNumComponents();
            mods = {};
            bouton = point % 2 == 0 ? juce::ModifierKeys::leftButtonModifier : juce::ModifierKeys::rightButtonModifier;
            const juce::Point<float> ou { 13.0f + 26.0f * (float) (i % nx), 13.0f + 26.0f * (float) (i / nx) };
            souris (false, ou, *pair);
            souris (true, ou, *pair);
            souris (false, ou, *pair);
            if (juce::Desktop::getInstance().getNumComponents() > avant || juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0)
            {
                ++point;
                ++fermeesSousMenu;
                fermer();
                rouvrir = true;
                break;
            }
        }
        return true;
    }

    void timerCallback() override
    {
        if (rouvrir) // un tour apres : les reponses des menus fermes sont arrivees entre-temps
        {
            rouvrir = false;
            ouvrir();
            return;
        }
        if (! balaye)
        {
            balaye = ! balayer();
            finMs = juce::Time::getMillisecondCounterHiRes() + dureeMs;
            return;
        }
        if (juce::Time::getMillisecondCounterHiRes() > finMs)
        {
            stopTimer();
            juce::MessageManager::getInstance()->stopDispatchLoop();
            return;
        }
        ++gestes;
        const int r = d (1000);
        if (r < 3)
        {
            fermer();
            if (d (2) == 0)
                ouvrir();
        }
        else if (r < 6)
        {
            etats.push_back ({});
            banc->proc->getStateInformation (etats.back());
            if (etats.size() > 6)
                etats.erase (etats.begin());
        }
        else if (r < 9 && ! etats.empty())
        {
            const auto& e = etats[(size_t) d ((int) etats.size())];
            banc->proc->setStateInformation (e.getData(), (int) e.getSize());
            ++reprises;
        }
        else if (r == 9)
        {
            static const double f[] = { 44100.0, 48000.0, 96000.0, 192000.0 };
            static const int b[] = { 16, 64, 128, 512, 1024, 2048 };
            banc->repreparer (f[d (4)], b[d (6)]);
        }
        else if (r == 10)
        {
            autre = nullptr;
            if (d (3) != 0)
            {
                autre = std::make_unique<Banc> (fabrique(), (unsigned) rng());
                if (! etats.empty()) // piste dupliquee : meme etat, donc memes identifiants
                    autre->proc->setStateInformation (etats.back().getData(), (int) etats.back().getSize());
            }
        }
        else if (r == 11 && banc->proc->getNumPrograms() > 1)
            banc->proc->setCurrentProgram (d (banc->proc->getNumPrograms()));
        else if (r == 12 && fenetre != nullptr)
            fenetre->setSize (juce::jmax (200, fenetre->getWidth() + d (401) - 200), juce::jmax (150, fenetre->getHeight() + d (301) - 150));
        else if (fenetre == nullptr)
        {
            if (d (40) == 0)
                ouvrir();
        }
        else
            unGeste();
    }

    std::function<std::unique_ptr<juce::AudioProcessor>()> fabrique;
    std::minstd_rand rng;
    double dureeMs, finMs = 0.0;
    int point = 0;
    bool balaye = false, rouvrir = false;
    std::unique_ptr<Banc> autre;
    std::unique_ptr<juce::AudioProcessorEditor> fenetre;
    std::vector<juce::MemoryBlock> etats;
    juce::Point<float> place;
    juce::ModifierKeys mods;
    int bouton = juce::ModifierKeys::leftButtonModifier;
    bool enfonce = false;
};

inline int lancer (const std::function<std::unique_ptr<juce::AudioProcessor>()>& fabrique, double secondes, unsigned graine)
{
    std::printf ("Acharnement : %.0f s, graine %u\n", secondes, graine);
    std::fflush (stdout);
    auto robot = std::make_unique<Robot> (fabrique, secondes, graine);
    juce::MessageManager::getInstance()->runDispatchLoop();
    const long blocs = robot->banc->blocs, nonFinis = robot->banc->nonFinis;
    const double pire = robot->banc->pireMs;
    const long gestes = robot->gestes, reprises = robot->reprises, ouvertures = robot->ouvertures, sousMenu = robot->fermeesSousMenu;
    robot = nullptr;
    std::printf ("  %ld gestes, %ld fenetres ouvertes, %ld fermees avec un menu ouvert, %ld projets rouverts, %ld blocs audio (pire %.2f ms), %ld canaux non finis\n",
                 gestes, ouvertures, sousMenu, reprises, blocs, pire, nonFinis);
    if (nonFinis > 0 || blocs == 0)
    {
        std::printf ("  ECHEC\n");
        return 1;
    }
    std::printf ("  OK\n");
    return 0;
}
} // namespace acharnement
