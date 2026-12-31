// Banc d'essai : remplace threads/juce_Thread.cpp (inclus par une copie de juce_core.cpp, voir CMakeLists.txt).
//
// Un navigateur n'a pas de fils d'execution sans en-tetes HTTP speciaux que les pages d'essai n'ont pas. Un juce::Thread
// demarre ici ne tourne donc pas a cote : avancerFils (pont.cpp) appelle son run() a tour de role. Quand run() se met
// au repos (attente de 20 ms et plus), on en sort par une exception, et le tour suivant le relance du debut. C'est exact
// pour un fil qui ne garde rien d'un tour a l'autre hors de ses membres : le Chef de Compost est ecrit ainsi. Une
// attente plus courte (sa double lecture des reglages) rend la main tout de suite : rien ne bouge pendant ce temps.
// Limite : un fil qui boucle sur des attentes courtes ne rendrait jamais la main (SortieOsc, PortVirtuel). La page masque
// le port virtuel, et la sortie OSC ne s'allume que depuis la fenetre du plugin.
namespace banc
{
struct Repos {};
static juce::Thread* enCours = nullptr;
static std::vector<juce::Thread*>& fils() { static std::vector<juce::Thread*> v; return v; }

void avancerFils()
{
    for (auto* f : std::vector<juce::Thread*> (fils()))
    {
        enCours = f;
        try { f->run(); } catch (const Repos&) {}
        enCours = nullptr;
    }
}
}

namespace juce
{
Thread::Thread (const String& name, size_t stackSize) : threadName (name), threadStackSize (stackSize) {}
Thread::~Thread() { stopThread(); }

bool Thread::startThread() { return startThread (Priority::normal); }
bool Thread::startThread (Priority)
{
    if (isThreadRunning())
        return false;
    shouldExit = false;
    threadHandle = this;
    banc::fils().push_back (this);
    return true;
}
bool Thread::startRealtimeThread (const RealtimeOptions&) { return startThread(); }
bool Thread::isThreadRunning() const { return threadHandle != nullptr; }
Thread* JUCE_CALLTYPE Thread::getCurrentThread() { return banc::enCours; }
Thread::ThreadID Thread::getThreadId() const noexcept { return threadId; }

void Thread::signalThreadShouldExit()
{
    shouldExit = true;
    listeners.call ([] (Listener& l) { l.exitSignalSent(); });
}
bool Thread::threadShouldExit() const { return shouldExit; }
bool Thread::currentThreadShouldExit() { return banc::enCours != nullptr && banc::enCours->threadShouldExit(); }

void Thread::stopThread()
{
    if (! isThreadRunning())
        return;
    signalThreadShouldExit();
    auto& v = banc::fils();
    v.erase (std::remove (v.begin(), v.end(), this), v.end());
    threadHandle = nullptr;
}
bool Thread::stopThread (int) { stopThread(); return true; }
bool Thread::stopThread (Seconds) { stopThread(); return true; }
void Thread::waitForThreadToExit() const {}
bool Thread::waitForThreadToExit (int) const { return true; }
bool Thread::waitForThreadToExit (Seconds) const { return true; }

void Thread::addListener (Listener* l) { listeners.add (l); }
void Thread::removeListener (Listener* l) { listeners.remove (l); }
bool Thread::isRealtime() const { return false; }
void Thread::setAffinityMask (uint32) {}

bool Thread::wait (double ms) const
{
    if (banc::enCours == this && (ms < 0.0 || ms >= 20.0))
        throw banc::Repos();
    return false;
}
bool Thread::wait (Seconds s) const { return wait (Milliseconds (s).count()); }
void Thread::wait() const { wait (-1.0); }
void Thread::notify() const {}

bool Thread::launch (std::function<void()> f) { f(); return true; }
bool Thread::launch (Priority, std::function<void()> f) { f(); return true; }
}

// Ce que juce_Thread.cpp portait aussi, et les prises reseau que JUCE n'a pas dans un navigateur (sortie OSC de Compost).
namespace juce
{
void SpinLock::enter() const noexcept { while (! tryEnter()) {} }
DatagramSocket::DatagramSocket (bool, const SocketOptions& o) : options (o) {}
DatagramSocket::~DatagramSocket() {}
int DatagramSocket::write (const String&, int, const void*, int) { return -1; }
}
