// Le guet : un fil qui regarde si celui de l'interface repond encore. S'il se tait plus d'une seconde et demie, on ecrit
// dans <AppData>/Droz/Drum Machine/blocage.txt ce qu'il faisait (dernier geste, et sous Windows les modules et adresses
// trouves sur sa pile). Sous Windows il ecrit aussi quand la fenetre est cachee ou deplacee par l'hote et quand le curseur
// disparait. Quand tout va bien, il n'ecrit que l'ouverture et la fermeture. Un seul par processus, seulement fenetre ouverte.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <atomic>

namespace ddm
{
class Guet final : private juce::Thread, private juce::Timer
{
public:
    Guet();
    ~Guet() override;

    /** Fil des messages : ce que la main vient de faire. */
    void noter (const juce::String& geste);
    /** Fil des messages : la fenetre d'un editeur a surveiller (nullptr : elle se ferme). */
    void fenetre (const void* editeur, void* poignee);

    static juce::File fichier();
    /** Les tests : combien de blocages ont ete ecrits. */
    int nbBlocages() const { return blocages.load(); }

private:
    void timerCallback() override { pouls = juce::Time::getMillisecondCounter(); }
    void run() override;
    void ecrire (const juce::String& texte) const;
    juce::String pile();
    static juce::String etatFenetre (void* poignee);

    static constexpr juce::uint32 patience = 1500, intervalle = 100;
    std::atomic<juce::uint32> pouls { juce::Time::getMillisecondCounter() };
    struct Vue { std::atomic<const void*> editeur { nullptr }; std::atomic<void*> hwnd { nullptr }; };
    std::array<Vue, 8> vues; // plusieurs Drum Machine ouvertes ; au-dela de huit, les suivantes ne sont pas surveillees
    std::atomic<int> blocages { 0 };
    juce::SpinLock verrou;
    juce::String dernier; // sous verrou
    void* filInterface = nullptr;
    std::array<juce::uint64, 4096> copie {}; // la pile, copiee pendant que le fil est arrete
};
} // namespace ddm
