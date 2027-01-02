#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <memory>

/** La chaine de plugins VST3 chargee dans Courbes (comme Stride) : un instrument puis des effets, en serie.

    Fil de l'interface : charger, retirer, ouvrir la fenetre d'un plugin, sauver et relire la chaine.
    Fil audio : `Session` prend la chaine sans attendre (essai de verrou tournant) ; si elle est en train
    d'etre changee, le bloc sort en silence. Les instances ne sont detruites que sur le fil de l'interface,
    une fois le verrou pris, donc jamais pendant que le fil audio s'en sert.

    Map : quand on touche un reglage d'un plugin charge (debut de geste), `toucheEmplacement` et
    `toucheParametre` le notent et `compteurTouche` avance ; l'interface le lit dans son minuteur. */
class Hote final : private juce::AudioProcessorListener
{
public:
    static constexpr int maxPlugins = 4;
    static constexpr int maxCanaux = 16; // < 32 : AudioBuffer garde ses pointeurs de canaux sans allouer
    static constexpr int tailleTranche = 64; // la chaine est traitee par tranches de 64 echantillons au plus

    Hote();
    ~Hote() override;

    //== Fil de l'interface ======================================================================
    /** Les paquets .vst3 des dossiers habituels du systeme (sans Courbes lui-meme). */
    juce::Array<juce::File> paquetsDisponibles();
    /** v0.7.1 : ou chercher : dossiers VST3 du systeme, celui du Droz Software Center, ceux ajoutes a la main. */
    static juce::Array<juce::File> dossiersRecherche();
    static juce::StringArray dossiersAjoutes();
    static void ajouterDossier (const juce::File& dossier);
    static void retirerDossier (const juce::String& chemin);
    /** Relit les dossiers au prochain appel de paquetsDisponibles(). */
    void relireDossiers() noexcept { paquetsLus = false; }
    /** Charge le premier plugin du paquet dans l'emplacement `e`. Faux (et `erreur` remplie) si impossible. */
    bool chargerFichier (int e, const juce::File& paquet, juce::String& erreur);
    bool chargerDescription (int e, const juce::PluginDescription&, const juce::MemoryBlock* etat, juce::String& erreur);
    void retirer (int e);
    /** Premier emplacement vide de la chaine, ou -1 si elle est pleine. */
    int premierLibre() const noexcept;
    /** Preset VST3 (.vstpreset) : l'applique au plugin de la chaine qui le reconnait, sinon charge ce plugin dans
        le premier emplacement libre puis l'applique. Renvoie l'emplacement, ou -1 (et `message` dit pourquoi). */
    int chargerPreset (const juce::File& preset, juce::String& message);
    /** Identifiant JUCE (PluginDescription::uniqueId) du plugin d'un preset VST3, lu dans son en-tete. */
    static bool idDuPreset (const juce::MemoryBlock& donnees, int& uniqueId) noexcept;
    bool occupe (int e) const noexcept;
    bool manquant (int e) const noexcept; // decrit dans le projet mais introuvable sur cette machine
    juce::String nom (int e) const;
    juce::String nomParametre (int e, int index) const;
    int nombreParametres (int e) const;
    /** Le plugin charge dans l'emplacement `e` (fil de l'interface), ou nullptr. */
    juce::AudioPluginInstance* instance (int e) const noexcept { return occupe (e) ? emplacements[static_cast<size_t> (e)].instance.get() : nullptr; }
    void ouvrirFenetre (int e);
    void fermerFenetres();

    /** Chaine sauvee dans le projet : description et etat de chaque plugin. */
    juce::ValueTree versArbre() const;
    /** Relit la chaine. Hors du fil de l'interface, le chargement est remis a ce fil (asynchrone). */
    void depuisArbre (const juce::ValueTree&);

    /** Appelee (fil de l'interface) apres un changement de la chaine : latence a annoncer. */
    std::function<void (int latence)> onLatence;

    /** 0.19 : la main tourne (puis lache) un reglage dans la fenetre d'un plugin charge. Fil de l'interface. */
    std::function<void (int e, int index, float valeur)> onPotard;
    std::function<void (int e, int index)> onPotardLache;

    std::atomic<int> toucheEmplacement { -1 }, toucheParametre { -1 }, compteurTouche { 0 };
    std::atomic<int> versionChaine { 0 }; // avance a chaque changement (pour l'interface)

    //== Fil audio ===============================================================================
    void preparer (double sampleRate, int tailleBloc);
    void liberer();

    /** Acces a la chaine pendant un bloc audio, sans attendre. */
    class Session
    {
    public:
        explicit Session (Hote& h) noexcept : hote (h), essai (h.verrou) {}
        bool active() const noexcept { return essai.isLocked() && hote.nombreCharges > 0; }
        /** Le reglage `index` du plugin `e`, ou nullptr. */
        juce::AudioProcessorParameter* parametre (int e, int index) const noexcept;
        /** Fait passer la tranche [debut, debut + n) de `sortie` dans la chaine. Instrument : la chaine part du
            silence et son son est ajoute au contenu. `effet` (Biocycles FX) : la chaine traite le contenu de
            `sortie` et le remplace. */
        void traiter (juce::AudioBuffer<float>& sortie, int debut, int n, const juce::MidiBuffer& notes,
                      const juce::Optional<juce::AudioPlayHead::PositionInfo>& position, double sampleRate,
                      bool effet = false) noexcept;

    private:
        Hote& hote;
        juce::SpinLock::ScopedTryLockType essai;
    };

private:
    struct Emplacement
    {
        std::unique_ptr<juce::AudioPluginInstance> instance;
        juce::PluginDescription description;
        juce::MemoryBlock etatGarde; // plugin manquant : on garde son etat pour le resauver tel quel
        bool decrit = false;
        int canaux = 2;
    };

    /** Tete de lecture decalee au debut de chaque tranche, pour que les plugins cales au tempo restent cales. */
    struct TeteTranche final : juce::AudioPlayHead
    {
        juce::Optional<PositionInfo> position;
        juce::Optional<PositionInfo> getPosition() const override { return position; }
    };

    void audioProcessorParameterChanged (juce::AudioProcessor*, int index, float valeur) override;
    void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override {}
    void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int index) override;
    void audioProcessorParameterChangeGestureEnd (juce::AudioProcessor*, int index) override;
    int emplacementDe (const juce::AudioProcessor*) const noexcept;
    /** Reglages tenus par la main (plusieurs a la fois : pad XY, noeud d'EQ). Fil de l'interface seulement. */
    struct Geste { int emplacement, parametre; float depart; };
    std::vector<Geste> gestes;
    void lacherTout (int e); // fenetre fermee, plugin retire ou remplace : plus rien n'est tenu

    bool preparerInstance (juce::AudioPluginInstance&, int& canaux); // faux : plus de canaux que la chaine n'en porte
    void apresChangement();
    static bool estCourbes (const juce::PluginDescription&);

    juce::AudioPluginFormatManager formats;
    std::array<Emplacement, maxPlugins> emplacements;
    std::array<std::unique_ptr<juce::DocumentWindow>, maxPlugins> fenetres;
    juce::SpinLock verrou;
    int nombreCharges = 0;
    double sr = 48000.0;
    int bloc = tailleTranche;
    bool prepare = false;

    // Fil audio seulement.
    juce::AudioBuffer<float> travail { maxCanaux, tailleTranche };
    juce::MidiBuffer notesTranche, midiVide;
    TeteTranche tete;

    juce::Array<juce::File> paquets;
    bool paquetsLus = false;

    JUCE_DECLARE_WEAK_REFERENCEABLE (Hote)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Hote)
};
