#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>
#include <cstdint>

// Etape BH (chaine 7, palier 6 ; regle accordage-micro) : la sortie micro-tonale. Les notes que le plugin a deja ecrites
// (tempere) passent par ici en fin de bloc ; chacune recoit l'ecart de sa classe (la table d'ecarts du ton, en cents) :
// - MPE (zone basse, RP-053) : chaque note sur son canal membre (2 a 16), molette de ce canal tournee de l'ecart juste
//   avant le note-on (etendue +/-48, celle des canaux membres) ; les autres messages de canal (CC, programme) passent
//   sur le canal maitre 1 ; la batterie (canal 10) ne change pas. Annonce au depart : RPN 6 (15 canaux membres) sur le
//   canal 1, puis RPN 0 = 48 sur chaque canal membre.
// - Molette par canal : la note reste sur le canal de son role ; la molette du canal prend son ecart si aucune autre note
//   n'y sonne. Sinon la note joue au plus pres (la molette d'une autre note) et le compteur "approchees" monte : c'est
//   ce que le role "dit" (une ligne monophonique est juste, des accords ne le sont pas). Annonce : RPN 0 = 2 par canal.
// Sans allocation : tables de taille fixe, octets lus et ecrits tels quels (aucun MidiMessage construit), tampon de
// sortie reserve par l'appelant. Deterministe : meme entree, meme sortie (le canal membre libre le plus ancien).
class SortieMicro
{
public:
    enum Mode { mpe = 0, molette = 1 };
    static constexpr int etendueMpe = 48, etendueMolette = 2;
    static constexpr int canalMaitre = 1, canalBatterie = 10;

    SortieMicro() noexcept { oublier(); }

    // Recopie "entree" dans "sortie" (videe d'abord) en accordant les notes. "ecarts" : 12 valeurs en cents par classe
    // de hauteur (do = 0). actif faux : tout passe tel quel (apres avoir lache ce qui jouait accorde).
    void traiter (const juce::MidiBuffer& entree, juce::MidiBuffer& sortie, const float* ecarts, bool actif, int mode) noexcept;
    // Lache tout ce qui sonne par ici (note-off sur le canal de sortie) et remet les molettes au centre, a "echantillon".
    void lacher (juce::MidiBuffer& sortie, int echantillon) noexcept;
    // Oublie tout, sans rien envoyer (prepareToPlay) : la prochaine note annonce a nouveau la zone et les etendues.
    void oublier() noexcept;

    int etendue() const noexcept { return modeCourant == mpe ? etendueMpe : etendueMolette; }
    bool enMarche() const noexcept { return annonce; }
    int modeEnCours() const noexcept { return modeCourant; }
    std::atomic<std::uint32_t> approchees { 0 }; // notes jouees au plus pres, depuis l'ouverture (vue par l'interface)

private:
    struct Note
    {
        bool sonne = false;
        bool coupee = false; // coupee par ici (note volee, lacher) : son vrai note-off, quand il viendra, est avale
        int source = 0, hauteur = 0, sortie = 0;
        std::uint32_t age = 0;
    };
    static constexpr int notesMax = 64;
    Note notes[notesMax] {};
    int bend[17] {};               // derniere valeur envoyee par canal (1 a 16) ; -1 : jamais (inconnue du synthe)
    std::uint32_t usage[17] {};    // date (compteur) du dernier note-off de chaque canal membre
    std::uint32_t horloge = 0;
    std::atomic<bool> annonce { false };  // lus par l'interface (etat)
    std::atomic<int> modeCourant { mpe };

    void annoncer (juce::MidiBuffer& sortie, int echantillon) noexcept;
    void tourner (juce::MidiBuffer& sortie, int canal, int valeur, int echantillon) noexcept; // la molette d'un canal
    int notesSur (int canal) const noexcept;
    int canalMembre (juce::MidiBuffer& sortie, int echantillon) noexcept;
};
