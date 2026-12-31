// Banc d'essai : remplace timers/juce_Timer.cpp et donne a MessageManager sa file de messages. Le temps des minuteries
// est celui du son calcule (banc_avancer), pas celui de l'horloge : un rendu plus rapide que l'ecoute sonne pareil.
namespace banc
{
struct Echeance { juce::Timer* t; double reste; };
static std::vector<Echeance>& minuteries() { static std::vector<Echeance> v; return v; }
static juce::ReferenceCountedArray<juce::MessageManager::MessageBase>& messages()
{
    static juce::ReferenceCountedArray<juce::MessageManager::MessageBase> m;
    return m;
}
}

namespace juce
{
class Timer::TimerThread {};
Timer::Timer() noexcept {}
Timer::Timer (const Timer&) noexcept {}
Timer::~Timer() { stopTimer(); }

void Timer::startTimer (int interval) noexcept
{
    stopTimer();
    timerPeriodMs = jmax (1, interval);
    banc::minuteries().push_back ({ this, (double) timerPeriodMs.load() });
}
void Timer::startTimerHz (int hz) noexcept { if (hz > 0) startTimer (1000 / hz); else stopTimer(); }
void Timer::stopTimer() noexcept
{
    timerPeriodMs = 0;
    auto& v = banc::minuteries();
    v.erase (std::remove_if (v.begin(), v.end(), [this] (const auto& e) { return e.t == this; }), v.end());
}
void JUCE_CALLTYPE Timer::callPendingTimersSynchronously() {}
void JUCE_CALLTYPE Timer::callAfterDelay (int, std::function<void()> f) { MessageManager::callAsync (std::move (f)); }

void MessageManager::doPlatformSpecificInitialisation() {}
void MessageManager::doPlatformSpecificShutdown() {}
bool MessageManager::postMessageToSystemQueue (MessageManager::MessageBase* m) { banc::messages().add (m); return true; }
void MessageManager::broadcastMessage (const String&) {}
bool dispatchNextMessageOnSystemQueue (bool)
{
    if (auto m = banc::messages().removeAndReturn (0)) { m->messageCallback(); return true; }
    return false;
}
}

namespace banc
{
void avancerMinuteries (double ms)
{
    for (auto& e : minuteries())
        e.reste -= ms;
    for (const auto& e : std::vector<Echeance> (minuteries()))
        if (e.reste <= 0.0)
            for (auto& x : minuteries())
                if (x.t == e.t)
                {
                    x.reste = juce::jmax (0.0, x.reste + x.t->getTimerInterval());
                    e.t->timerCallback();
                    break;
                }
    while (juce::dispatchNextMessageOnSystemQueue (true)) {}
}
}
