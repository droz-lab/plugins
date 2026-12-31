#pragma once
// Banc d'essai : pas de port MIDI dans un navigateur. Juste ce que PortVirtuel (Compost) nomme : aucun appareil.
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_events/juce_events.h>

namespace juce
{
struct MidiDeviceInfo { String name, identifier; };
class MidiOutput
{
public:
    static Array<MidiDeviceInfo> getAvailableDevices() { return {}; }
    static std::unique_ptr<MidiOutput> openDevice (const String&) { return {}; }
    static std::unique_ptr<MidiOutput> createNewDevice (const String&) { return {}; }
    MidiDeviceInfo getDeviceInfo() const { return {}; }
    String getName() const { return {}; }
    String getIdentifier() const { return {}; }
    void sendMessageNow (const MidiMessage&) {}
    void sendBlockOfMessagesNow (const MidiBuffer&) {}
    void sendBlockOfMessages (const MidiBuffer&, double, double) {}
    void clearAllPendingMessages() {}
    void startBackgroundThread() {}
    void stopBackgroundThread() {}
};
}
