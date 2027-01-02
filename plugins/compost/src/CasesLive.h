#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

// « Configurer » pour Live (0.16.0, demande de Fx du 02/01/2027 : « n'importe quel paramètre mappable dans la device view »).
// Live ne voit pas les reglages d'un plugin heberge dans vst~ : le device Max (m4l/build.py) porte donc 32 potards vides, les
// cases. Ce fichier tient la table des cases (quel reglage va dans quelle case), gardee dans l'etat, et les reglages par
// lesquels le device la lit. Le potard d'une case regle ensuite le reglage lui-meme, a son rang, sans passer par ici.
//
// Canal vers le device : vst~ ne sait lire d'un plugin que la valeur et le texte de ses reglages ("get n"). D'ou 34 reglages
// de service, declares apres tous les autres, non automatisables, hors de l'apvts (donc ni dans l'etat ni dans un preset) :
//   "live_configurer"  ecrit par le device : au-dessus de 0,5, ouvre le mode Configurer ; entre 0 et 0,5, le ferme. Texte : "<0|1>|<revision>".
//   "live_case_1..32"  texte : "<rang vst~ du reglage>|<valeur 0 a 1>|<nom>|<valeur affichee>", "0" si la case est vide.
//                      Ecrit a plus de 0,5 par le device : vide la case.
//   "live_preset"      texte : "<compteur>|<tempo>|<tonique 0 a 11>|<nom de la gamme dans Live>" ; le compteur monte quand on
//                      pose un preset, jamais quand un etat est relu. Tempo 0 : ce preset n'en a pas. Gamme vide : Live ne
//                      l'a pas.
// Leur valeur lue est toujours 0 (tout est dans le texte) : un hote qui la garde ou la remet ne change rien.
// JUCE n'ecrit pas une valeur egale a la valeur lue, ni deux fois la meme : le device n'envoie donc jamais 0 et alterne.
namespace compost_plugin
{
/** Un reglage de service : sa valeur et son texte viennent de fonctions. */
class ReglageService final : public juce::AudioProcessorParameterWithID
{
public:
    ReglageService (const juce::String& id, const juce::String& nom) : AudioProcessorParameterWithID (juce::ParameterID { id, 1 }, nom) {}

    std::function<void (float)> ecrire;
    std::function<juce::String()> texte;

    float getValue() const override { return 0.0f; }
    void setValue (float v) override
    {
        if (ecrire)
            ecrire (v);
    }
    float getDefaultValue() const override { return 0.0f; }
    bool isAutomatable() const override { return false; }
    juce::String getText (float, int longueurMax) const override
    {
        const auto t = texte ? texte() : juce::String();
        return longueurMax > 0 ? t.substring (0, longueurMax) : t;
    }
    float getValueForText (const juce::String& t) const override { return juce::jlimit (0.0f, 1.0f, t.getFloatValue()); }
};

class CasesLive final : private juce::AudioProcessorParameter::Listener
{
public:
    static constexpr int nb = 32;
    static constexpr int rafale = 3; // plus de reglages touches d'un coup : un preset ou un de, pas un geste

    /** Ajoute ses reglages de service au processeur : a construire apres l'apvts. */
    explicit CasesLive (juce::AudioProcessor&);
    ~CasesLive() override;

    /** Vrai pendant une ecriture du plugin lui-meme (macro, emplacement) : pas un geste de la personne. */
    std::function<bool()> ecritureDuPlugin;

    /** Tant qu'il existe, aucun geste ne prend de place (un preset se pose). Fil de message. */
    struct Pause
    {
        explicit Pause (CasesLive& c) noexcept : cases (c) { ++cases.pauses; }
        ~Pause() { --cases.pauses; }
        CasesLive& cases;
        JUCE_DECLARE_NON_COPYABLE (Pause)
    };

    bool actif() const noexcept { return marche.load(); }
    void activer (bool oui) noexcept { marche = oui; }

    /** Le reglage d'une case (rang dans getParameters), -1 : vide. */
    int rang (int k) const noexcept { return juce::isPositiveAndBelow (k, nb) ? rangs[static_cast<size_t> (k)].load() : -1; }
    juce::String idDe (int k) const;
    juce::String nomDe (int k) const;
    /** Met un reglage dans la premiere case libre. Rend sa case (celle ou il est deja), -1 : refuse ou plus de place. */
    int ajouter (const juce::String& id);
    void vider (int k) noexcept;
    bool pleine() const noexcept;
    int derniere() const noexcept { return derniereCase; } // la derniere case remplie depuis l'ouverture du mode, -1
    bool proposable (int rang) const;                      // un reglage que Live pourrait mapper

    /** Minuterie (fil de message) : les reglages touches vont dans les cases. */
    void suivre();
    /** Un preset vient d'etre pose par la personne. */
    void presetPose (int tempo, int tonique, const juce::String& gammeDeLive);

    juce::ValueTree ecrire() const; // un enfant "CASES_LIVE"
    void lire (const juce::ValueTree&); // tolerante : reglage inconnu = case vide ; arbre invalide = tout est vide

    /** Le nom d'un mode de Compost (modesDuPlugin) dans le menu des gammes de Live ; vide : Live ne l'a pas. */
    static juce::String gammeDeLive (const juce::String& mode);

private:
    void parameterValueChanged (int, float) override {}
    void parameterGestureChanged (int index, bool debut) override;
    juce::String texteCase (int k) const;
    int rangDe (const juce::String& id) const;

    juce::AudioProcessor& processor;
    int nbReglages = 0; // les reglages d'avant ceux de service
    std::array<std::atomic<int>, nb> rangs;
    std::atomic<bool> marche { false };
    bool marcheVue = false;
    std::atomic<int> revision { 1 };
    int derniereCase = -1;
    int pauses = 0;
    std::vector<int> touches; // fil de message

    // Le dernier preset pose, en un mot de 64 bits : lu d'un fil quelconque sans verrou ni melange de deux presets.
    std::atomic<std::uint64_t> pose { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CasesLive)
};
} // namespace compost_plugin
