#pragma once

#include <array>

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>

#include "Chef.h"
#include "Macros.h"
#include "Messages.h"
#include "Osc.h"
#include "Micro.h"
#include "PortVirtuel.h"

#include "compost/bend.h"
#include "compost/formes.h"

#include <atomic>
#include <limits>
#include <cstdint>

/** Etat commun aux instances chargees dans le meme processus (verifie dans Live 12.4.16, Windows) : les chefs s'y
    declarent, le premier declare (le meneur) y diffuse sa table, les pupitres la lisent. Un hote qui isole ses
    plugins donne un etat par instance : le pupitre s'y tait et le dit. */
struct Partage
{
    std::atomic<int> instances { 0 };
    std::atomic<int> chefs { 0 };
    std::atomic<std::uint64_t> meneur { 0 }; // identifiant de l'instance chef que suivent les pupitres, 0 : aucune
    compost_plugin::Diffusion diffusion;

    // Reglages des roles (etape R, retour 2 de Fx : un pupitre affiche et edite les reglages de son role, synchro avec le
    // chef). Fil de message seulement (minuteries des instances), valeurs simples : std::atomic. Le meneur publie ses
    // valeurs (pas normalisees, dans l'ordre de PluginProcessor::idsRoles) ; un pupitre depose une demande (valeur et
    // numero qui monte), le meneur l'applique comme un geste et note le dernier numero applique.
    static constexpr int nbReglagesRoles = 70; // variantes par genre : + les quatre phrases ecrites ; etape DB : + quatre options des FX ; etape CF : + muet et trois reglages des FX ; etape AO : + muet et trois reglages du contrechant ; etape AN : + muet et quatre reglages de la nappe ; etape AM : + molette de la melodie ; etape AK : + courbe, numero et ducking des quatre roles tons ; etape AH : + accents des accords et de la melodie ; etape AG : + swing, fantomes, ouverture de la batterie ; etape AF : + les deux ornements d'accords ; etape V : + les trois de la batterie ; etape W : + cinq muets, redemarrage ; Y : gate des accords ; YB : vitesse de la batterie ; ZM : cinq de la melodie
    std::atomic<float> roles[nbReglagesRoles] {};
    std::atomic<bool> rolesPublies { false };
    std::atomic<float> demandes[nbReglagesRoles] {};
    std::atomic<std::uint32_t> numerosDemandes[nbReglagesRoles] {};
    std::atomic<std::uint32_t> numerosAppliques[nbReglagesRoles] {};
    // Portees posees sur le chef meneur (etape W) : bit r = le role r a sa portee. Affichage des pupitres seulement.
    std::atomic<int> portees { (1 << compost_plugin::nbRoles) - 1 };
};
Partage& partage() noexcept;

class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    /** Ecrit le cycle d'un role (roleBasse ou roleAccords, accords tenus) dans un fichier MIDI temporaire nomme
        d'apres le role, la tonique, le mode et les chiffrages (fil de l'interface). Fichier inexistant si aucune table
        n'est la (pupitre sans chef, chef qui n'a encore rien compose). */
    juce::File ecrireClip (int role) const;
    static juce::String nomDuClip (const compost_plugin::Table&, int role); // ASCII, sans extension
    /** Le clip d'un role sur le canal "canal" (1 a 16) : nom de piste, messages, notes, fin du cycle. "notes" : vrai si
        le role joue au moins une note. Fil de message. */
    juce::MidiMessageSequence sequenceDuRole (const compost_plugin::Table&, int role, int canal, bool& notes) const;
    /** Etape BC (application autonome) : exporte le cycle, tous les roles poses et non muets, chacun sur sa piste et son
        canal, avec le tempo "bpm" et la signature courante (format 1). Faux, avec le message, si rien ne s'ecrit. */
    bool ecrireCycle (const juce::File& cible, double bpm, juce::String& erreur) const;
    /** Etape BC : l'instance tourne dans l'application autonome (pose par l'application avant createEditor). Un chef
        seul : l'en-tete n'affiche pas Chef | Pupitre. */
    bool autonome = false;

    /** Etape BE (retouches faites dans Live ; regles retouche-*) : relit un clip MIDI redonne (glisse sur la fenetre du
        chef) et retouche les roles qu'il contient. Une ligne (basse, arpege, melodie, nappe, contrechant, batterie) prend
        les notes du clip, telles quelles, sur le cycle ; les accords sont reconnus case par case (cases imposees) et leurs
        notes deviennent des notes imposees (etape Z) si la conduite les tient. Le role d'une piste se lit dans son nom
        ("Compost-Melodie-...", "Basse"), sinon dans les canaux de la table des sorties, sinon "roleParDefaut". Vrai si
        quelque chose a change ; "message" dit ce qui a ete fait ou pourquoi rien. Annulable (annulerRetouche). Fil de
        message, chef seulement ; rien dans processBlock. */
    bool retoucherClip (const std::vector<std::uint8_t>& octets, int roleParDefaut, juce::String& message);
    bool retoucherClip (const juce::File& fichier, int roleParDefaut, juce::String& message);
    /** Revient a l'etat d'avant la derniere retouche (lignes, cases, notes imposees). Faux s'il n'y a rien a annuler. */
    bool annulerRetouche();
    /** Rend au role (roleBasse...) sa ligne composee ; -1 : tous. */
    void oublierRetouches (int role = -1);
    compost_plugin::Retouches retouchesCourantes() const;
    bool peutAnnulerRetouche() const;
    /** Un geste a la main (case, note) apres une retouche : elle ne s'annule plus (l'annuler l'effacerait). */
    void oublierAnnulationRetouche();
    /** Le dernier clip que l'editeur a exporte par glisser : relache sur la fenetre, il n'est pas relu. */
    juce::File dernierClipEcrit() const;

    //==============================================================================
    // Saisie accord par accord (palier 2, etape 4). Fil de l'interface (ou des tests), jamais le fil audio.
    /** Impose un chiffrage a la case i du cycle (0 a 7), ou la libere si "chiffrage" est vide. Faux, avec le message,
        si le chiffrage ne se lit pas dans la gamme courante. Le chef recompose. "tape" : texte tape a la main, lu d'abord
        dans l'ecriture affichee (reglage "chiffrage"), l'autre en repli ; sinon (boutons, tests) : chiffrage classique. */
    bool saisirCase (int i, const juce::String& chiffrage, juce::String& erreur, bool tape = false);
    compost_plugin::CasesSaisies casesSaisies() const;
    // Etape Y : duree et motif de chaque case du cycle (0 : comme la progression, comme le role). Fil de message.
    compost_plugin::ParCase parCasesCourantes() const;
    void reglerCase (int i, int duree, int motif);
    /** Etape BB (CHAINE-7.md ; regle grille-texte) : la grille texte du chef. "grilleTexte" : le cycle joue en grille,
        dans l'ecriture affichee (vide sans table a jour). "appliquerGrille" : la grille devient le cycle (nombre
        d'accords, accords imposes, "?" libre, durees) ; faux, avec le message et le caractere fautif (depuis 1, 0 :
        aucun), sans rien changer, si elle ne se lit pas. Chef seulement ; fil de message. */
    juce::String grilleTexte() const;
    bool appliquerGrille (const juce::String& texte, juce::String& erreur, int& position);
    bool appliquerGrilleEcrite (const juce::String& texte, juce::String& erreur, int& position, bool moderne); // CE2
    /** Etape BD (CHAINE-7.md) : la recette JSON du chef (src/Recette.cpp). "recetteTexte" : celle que le chef compose
        (compost_plugin::recetteDe), avec ce tempo et cette mesure (le transport de l'application) ; vide, avec le
        message, sur un pupitre ou si elle ne s'ecrit pas. "ouvrirRecette" : la recette, lue par le moteur, devient les
        reglages du chef (tonique, mode, styles, sons, duree, rythme harmonique, motif, ornements, ternaire, groove,
        texture, energie, graine, surprise, cycle de la premiere section) ; "infos" rend son tempo, sa mesure et ce qui
        n'a pas ete repris. Faux, avec le message, sans rien changer si elle ne se lit pas ou sort du plugin (mode).
        Fil de message. */
    struct RecetteOuverte
    {
        int tempo = 120, num = 4, den = 4;
        juce::StringArray nonRepris;
    };
    juce::String recetteTexte (double tempo, int num, int den, juce::String& erreur) const;
    bool ouvrirRecette (const juce::String& json, juce::String& erreur, RecetteOuverte& infos);

    /** Etape BF (CHAINE-7.md, palier 6 ; regle presets dans FICHE.md) : les presets, des jeux de reglages sauves dans un
        fichier (.compost, XML) du dossier de l'utilisateur, a rappeler dans un autre morceau ou a partager. Portee "tous
        les roles" (presetTous) : l'etat entier du chef (reglages, cases, parties, macros) sauf ce qui tient a l'instance
        (Chef ou Pupitre, role joue, sortie, port, taille, vues) ; rappele par la lecture tolerante de l'etat (un preset
        d'une version d'avant se relit comme un Set d'avant). Portee d'un role (partieBasse... partieContrechant) : les
        reglages de ce role (reglagesDuRole), rappeles comme des gestes (un pupitre les renvoie au chef). Presets d'usine :
        un par etiquette de style de la banque, identifiants stables "usine-<style>". Rien dans processBlock, pas de
        reseau. Fil de message. */
    static constexpr int presetTous = -1;
    static constexpr int versionPreset = 1;
    struct Preset
    {
        juce::String id;    // "usine-jazz" ou le nom du fichier (sans extension)
        juce::String nom;   // le nom montre
        int portee = presetTous;
        bool usine = false;
        juce::File fichier; // vide pour un preset d'usine
    };
    static const char* const idsPortees[compost_plugin::nbRoles]; // "basse"... "contrechant" (dans l'ordre des parties)
    static juce::String nomDeLaPortee (int portee);               // "Tous les rôles", "Basse"...
    juce::File dossierPresets() const;
    void choisirDossierPresets (const juce::File& dossier) { dossierPresetsChoisi = dossier; } // tests
    static std::vector<Preset> presetsUsine();
    std::vector<Preset> presetsUtilisateur() const; // tries par nom
    /** Le preset en texte (XML), "portee" : presetTous ou un role. Vide, avec le message, si rien ne s'ecrit (tous les
        roles sur un pupitre). */
    juce::String textePreset (const juce::String& nom, int portee, juce::String& erreur) const;
    /** Pose un preset lu (texte XML). Faux, avec le message, sans rien changer s'il ne se lit pas ou ne va pas ici (tous
        les roles sur un pupitre). "portee" rend la portee lue. */
    bool appliquerPreset (const juce::String& texte, juce::String& erreur, int* portee = nullptr);
    /** Sauve dans le dossier ; "remplacer" : un fichier du meme nom est ecrase (sinon refus nomme). "ecrit" : le fichier. */
    bool sauverPreset (const juce::String& nom, int portee, bool remplacer, juce::String& erreur, juce::File* ecrit = nullptr);
    bool rappelerPreset (const Preset& p, juce::String& erreur);
    bool renommerPreset (const Preset& p, const juce::String& nouveau, juce::String& erreur);
    /** Le texte d'un preset d'usine (meme format qu'un fichier) : les reglages d'une instance neuve, le style seul allume
        et les reglages propres au style ; cases libres, Boucle. Vide si l'identifiant est inconnu. */
    juce::String texteUsine (const juce::String& id) const;
    // Le dernier preset rappele ou sauve (montre dans l'en-tete), garde dans l'etat ("preset_nom" ; une vue).
    juce::String presetCourant() const;
    void nommerPresetCourant (const juce::String& nom);
    // L'identite du preset courant : id d'usine ou chemin du fichier (vide : inconnue, etat relu). Pas dans l'etat.
    juce::String identitePresetCourant() const;
    void identifierPresetCourant (const juce::String& id);

    /** Etape CE2 (CHAINE-8.md, R4 ; paliers/CADRAGE-BANQUE.md) : la banque principale. Le repertoire
        (recettes/banque/repertoire.json, embarque a part de la base) donne 61 presets principaux, chacun le jeu
        coherent d'une esthetique : poids du style, tonalite, sons, duree d'un accord, motif de chaque role (meme muet),
        roles coupes, forme et grille. Tries par cran du curseur Morceau (tempo croissant, puis l'ordre du grand menu).
        "poserPrincipal" pose la forme, puis les reglages du morceau comme des gestes (chef seulement : ceux que le preset
        nomme, tout autre reglage d'emplacement a son defaut), vide les autres parties, les cases, notes imposees et
        retouches, puis pose la grille (lue en classique) sur le climax de la forme (Enchainer eteint) : le resultat ne depend pas de ce qui
        etait la avant. Faux, avec le message, sur un pupitre (rien ne change) ou si la grille ne se lit pas (le reste est
        deja pose, le preset n'est pas nomme). Le preset courant est garde dans l'etat ("principal", son identifiant
        stable). Fil de message ; rien dans processBlock. */
    struct Principal
    {
        juce::String id, nom, famille, esthetique, mesure, forme, grille, note;
        int cran = 0, tempo = 120;
        int numero = 0; // fige par identifiant (Humus le connait), pas le cran ; 0 : aucun
        std::vector<std::pair<juce::String, juce::String>> reglages; // identifiant du reglage, valeur en texte
        std::vector<std::pair<juce::String, int>> poids;             // "poids_jazz", 0 a 100
        int muets = 0;                                               // bit r : role r (ordre de idsPortees) coupe
    };
    struct FamillePrincipale
    {
        juce::String id, nom;
    };
    static const std::vector<Principal>& banquePrincipale();
    static const std::vector<FamillePrincipale>& famillesPrincipales();
    static int indicePrincipal (const juce::String& id); // -1 : inconnu
    bool poserPrincipal (int indice, juce::String& erreur);
    juce::String principalCourant() const; // identifiant, vide : aucun
    void nommerPrincipal (const juce::String& id);
    /** Un preset principal pour une seule voix : son motif, ses reglages propres et son son dans Humus, dans toutes les
        parties ; la voix n'est plus muette. Rien d'autre ne change (grille, tonalite, forme, style, autres voix). Un
        cadenas ne protege que du preset du morceau : ce choix-ci est explicite. */
    bool poserPrincipalVoix (int role, int indice, juce::String& erreur, int variante = 1);
    /** Les variantes par genre (recettes/banque/variantes.json) : pour une voix d'un preset, d'autres motifs, chacun avec
        le son de Humus taille pour lui (CC 118 = le numero de la variante, avant le CC 119). La variante 1 est le preset
        tel quel ; les numeros sont stables. Une variante ne change que sa voix. */
    struct Variante
    {
        juce::String nom, son;
        int numero = 1;
        std::vector<std::pair<juce::String, juce::String>> reglages; // comme Principal::reglages, par-dessus ceux du preset
    };
    static const std::vector<Variante>& variantes (int indice, int role); // sans la 1 ; vide : le preset n'en a pas pour ce role
    int varianteDeVoix (int role) const noexcept;                          // 1 : d'origine
    bool poserVariante (int role, int numero, juce::String& erreur);      // dans le preset dont la voix a le son
    static constexpr int ccVariante = 118;
    int principalDeVoix (int role) const; // le preset dont la voix a le son (indice ; -1 : aucun)
    /** Lien avec Humus : ce que Compost envoie en CC 119 (ccJeuDeSons) sur le canal de chaque role joue
        (batterie et FX aussi depuis la 0.1.54) : 20 + numero du preset principal (21 a 127 ; 0 : rien). La 0.1.52 envoyait l'esthetique, de 1 a 15 : un Set
        enregistre avec elle garde sa valeur, Humus comprend les deux. */
    static constexpr int premierJeuPreset = 20;
    static int jeuDuPreset (int indice);
    static constexpr int ccJeuDeSons = 119;
    std::array<int, compost_plugin::nbRoles> numerosJeuxSons() const noexcept // par role ; pour les tests
    {
        std::array<int, compost_plugin::nbRoles> v {};
        for (size_t k = 0; k < v.size(); ++k)
            v[k] = jeuxSons[k].load();
        return v;
    }
    // Les reglages que gouverne un preset principal (en plus des poids et des muets), pour les tests.
    static const char* const reglagesPrincipaux[];

    /** Etape CD (CHAINE-8.md, R5, R3 et les cadenas de R4 ; src/SousPresets.cpp). Fil de message.
        Cadenas par role : un role verrouille garde ses reglages (son motif, ses reglages propres, son muet) quand un preset
        principal se pose. Garde dans l'etat ("cadenas", un bit par role), propre a l'instance (jamais dans un preset). */
    bool roleVerrouille (int role) const noexcept { return role >= 0 && role < compost_plugin::nbRoles && ((cadenas.load() >> role) & 1) != 0; }
    void verrouillerRole (int role, bool verrouille) noexcept;
    /** Sous-presets des voix : la reference d'une voix est la valeur de ses reglages (reglagesDuRole) au dernier geste qui
        l'a posee (preset principal, sous-preset rappele ou sauve, motif choisi, etat relu). Un reglage qui s'en ecarte rend
        la voix "modifiee" : son menu dit "<nom> (modifié)" et sa case vide (la disquette) la sauve d'un clic. Changer le
        motif de la voix reprend la reference (c'est un autre sous-preset). */
    void prendreReference (int role, const juce::String& nom = {});
    bool voixModifiee (int role) const;
    juce::String nomSousPreset (int role) const;   // le sous-preset rappele, sinon le motif ("Marchante")
    juce::String texteMenuVoix (int role) const;   // "Marchante" ou "Marchante (modifié)"
    void quitterPhrase (int role);                 // la voix reprend son jeu calcule (rien sur un pupitre)
    void suivreReferences();                       // minuterie : un motif change reprend la reference
    static const char* const idsMotifs[compost_plugin::nbRoles]; // le reglage du menu de motifs de chaque role
    /** Parties (R5) : ajouter ou supprimer des parties dans la forme. La suite ainsi changee vaut pour la forme du reglage
        "forme" (une autre forme choisie l'oublie) ; une partie ajoutee reprend un emplacement de la forme (Couplet,
        Refrain...), pas de sorte nouvelle. Gardee dans l'etat ("suite_perso"). Faux sur la Boucle, hors plage, ou s'il ne
        resterait aucune partie. */
    bool ajouterPartie (int apresRang, int emplacement);
    bool supprimerPartie (int rang);
    bool formeModifiee() const;
    bool formeHorsBase() const;             // la suite n'est plus celle de la base (rechoisir la forme la remet)
    juce::String nomFormeCourante() const;  // la forme rappelee (sous-preset), sinon celle de la base
    juce::String texteMenuForme() const;    // "Couplet-refrain" ou "Couplet-refrain (modifié)"
    /** Sous-presets utilisateur : un fichier .compost du dossier des presets, portee "forme" (presetForme) ou un role.
        "sauverSousPreset" ecrit "<nom> (modifié)" (numerote s'il existe deja) et en fait la reference ; le menu Preset
        de l'en-tete n'est pas renomme. */
    static constexpr int presetForme = -3;
    std::vector<Preset> sousPresets (int portee) const;
    bool sauverSousPreset (int portee, juce::String& nom, juce::String& erreur);
    bool rappelerSousPreset (const Preset& p, juce::String& erreur);

private:
    std::atomic<int> cadenas { 0 };
    struct Reference
    {
        std::vector<float> valeurs; // normalisees, dans l'ordre de reglagesDuRole
        juce::String nom;           // sous-preset rappele ou sauve ; vide : le motif
        float motif = -1.0f;        // valeur normalisee du reglage du menu a la prise
    };
    // Une reference par partie (emplacement) et par role : revenir sur une partie retrouve son "(modifié)". Fil de message
    // (et l'etat), sous verrouEmplacements.
    std::array<std::array<Reference, compost_plugin::nbRoles>, 8> references;
    Reference& referenceDe (int role) { return references[static_cast<size_t> (juce::jlimit (0, 7, emplacementCourant()))][static_cast<size_t> (role)]; }
    const Reference& referenceDe (int role) const { return references[static_cast<size_t> (juce::jlimit (0, 7, emplacementCourant()))][static_cast<size_t> (role)]; }
    std::vector<float> valeursDuRole (int role) const;
    int emplacementReference = -1; // la partie dont les references ont ete prises (une autre partie : reprises)
    std::vector<int> suitePerso; // sous verrouEmplacements ; vide : la suite de la base
    int formeDeLaSuite = -1;
    std::vector<int> suiteReference; // la suite du sous-preset de forme rappele (vide : celle de la base)
    int formeDeReference = -1;
    juce::String nomFormeReference;
    std::atomic<std::uint32_t> versionSuite { 0 };
    mutable std::uint32_t versionSuiteVue = 0;
    std::vector<int> suiteDeBase (int numero) const;
    void ecrireSousPresets (juce::ValueTree& state) const;
    void lireSousPresets (const juce::ValueTree& state);
    juce::String textePresetForme (const juce::String& nom) const;
    bool appliquerPresetForme (const juce::XmlElement& xml, juce::String& erreur);

private:
    juce::String idPrincipal; // sous verrouEmplacements
    // Le jeu de sons pose sur chaque role : un role a cadenas garde le sien quand un autre preset principal se pose.
    std::array<std::atomic<int>, compost_plugin::nbRoles> jeuxSons {};
    std::array<std::atomic<int>, compost_plugin::nbRoles> variantesSons {}; // 0 ou 1 : le son d'origine du preset
    juce::String nomPresetCourant, idPresetCourant; // sous verrouEmplacements (l'etat se sauve depuis un autre fil)
    juce::File dossierPresetsChoisi;
    // Les proprietes et reglages de l'etat qui tiennent a l'instance, pas au morceau : jamais dans un preset "tous".
    static const char* const proprietesInstance[];
public:
    static const char* const reglagesInstance[]; // etape BH : lue par les tests (micro_sortie y est)
private:
    bool poserEtatPreset (juce::ValueTree etat, juce::String& erreur);

public:
    /** Etape Z (CHAINE-5.md ; PALIER-4.md 4.7 volet 3) : impose la hauteur MIDI "hauteur" a la voix "voix" (1 a 3 : les
        voix des accords) de la case i du cycle, sur l'accord que la case joue. Verifie d'abord qu'une conduite existe
        (regle voix-note-imposee) : faux, avec le message, sinon (rien ne change). Le chef recompose autour. Chef
        seulement ; fil de message. Chaque changement reussi peut s'annuler (annulerNote). */
    bool imposerNote (int i, int voix, int hauteur, juce::String& erreur);
    /** Libere la note imposee de la voix "voix" de la case i (-1 : toutes celles de la case). Annulable. */
    void libererNote (int i, int voix);
    /** Revient a l'etat des notes imposees d'avant le dernier changement. Faux s'il n'y a rien a annuler. */
    bool annulerNote();
    bool peutAnnulerNote() const;
    /** Les accords qu'on peut poser a la case i, classes par probabilite dans le style (compost::suggestions). */
    compost::Suggestions suggestions (int i) const;

    /** Ecoute au clic (retours de Fx sur le 0.0.4) : fait entendre un accord (quatre hauteurs, de la basse vers le
        haut) pendant une seconde, sur la sortie MIDI et dans le temoin, a l'arret comme en lecture. Comme la lecture :
        les voix du role de l'instance (ou les quatre en sortie "les quatre voix"), basse canal 1, accords canal 2. Une
        note que la lecture fait deja sonner n'est ni rejouee ni coupee. Fil de l'interface : rien n'attend le fil audio. */
    void ecouter (const int (&hauteurs)[compost_plugin::voixTable]) noexcept;
    /** Une note seule (clic sur sa tete dans la portee) : la voix "voix" a la hauteur "hauteur", sur le canal de son role,
        meme si l'instance joue l'autre role (on a clique dessus pour l'entendre). */
    void ecouterNote (int voix, int hauteur) noexcept;
    /** La meme chose pour un chiffrage du mode courant (bouton du selecteur), dispose par dispositionEcoute. */
    bool ecouterChiffrage (const juce::String& chiffrage);
    /** Une progression entiere (clic sur une ligne de la liste) : ses accords l'un apres l'autre, dureeEcouteAccord
        chacun, disposes par dispositionEcoute. Faux si un accord ne se lit pas. */
    bool ecouterProgression (const std::vector<std::string>& cases);
    static constexpr double dureeEcoute = 1.0;       // secondes
    static constexpr double dureeEcouteAccord = 0.6; // secondes, par accord d'une progression (SUPPOSE)

    //==============================================================================
    // Le rang et la liste (etape G). Fil de l'interface ou des tests.
    /** La progression choisie (accords) et son contexte. */
    compost_plugin::Choix choixCourant() const;
    /** Le contexte des reglages courants (parametres et cases fixees), pour savoir si une liste est encore la bonne. */
    compost_plugin::Contexte contexteCourant() const;
    /** Choix dans la liste : impose ces accords au cycle (enregistres dans l'etat et l'emplacement courant). "position"
        (0 a 1, facultatif) : le curseur Commune -> Rare y est pose d'abord, pour qu'il montre la ligne choisie. Faux si
        les accords n'ont pas la longueur du cycle ou si l'instance est pupitre. */
    bool choisirDansListe (const std::vector<std::string>& cases, double position = -1.0);
    /** Fil du chef : enregistre un choix qu'il a fait, si rien n'a bouge depuis qu'il a lu "vu" (ni le choix, ni les
        reglages du contexte), et si aucun etat ni emplacement n'est en cours de rappel. */
    bool retenirChoix (const compost_plugin::Choix& vu, const compost_plugin::Choix& nouveau);

    //==============================================================================
    // Emplacements de presets (palier 2, etape 4) : le parametre "emplacement" (1 a 8, automatisable) choisit une case
    // ou sont ranges les reglages du chef (tonique, gamme, style, surprise, graine, accords, sons, duree d'un accord,
    // motif, texture) et
    // les cases saisies. Changer d'emplacement remet ces reglages ; tourner un reglage le range dans l'emplacement
    // courant ; un emplacement vide prend une copie des reglages du moment. Fil de message (minuterie, 20 fois par
    // seconde), appele aussi par les tests.
    void synchroniserEmplacement();
    static constexpr int nbEmplacements = 8;
    static const char* const idsEmplacement[]; // les reglages du chef ranges par emplacement
    static constexpr int nbReglagesEmplacement = 11 + compost_plugin::nbStylesPeses + 7 + 4 + 3 + 1 + 1 + 5 + 4 + 1 + 1 + 2 + 4 + 3 + 2; // variantes par genre : les quatre phrases, avant le rythme harmonique ; AI : tonalite et passage de la partie ; AH : groove, accents des accords et de la melodie ; AG : ternaire, swing, fantomes, ouverture ; AF : ornements d'accords (type, quantite) ; AE : energie de la partie ; AD : rythme harmonique ; 0.0.11 : les poids ; etape N : les roles ; P : la melodie ; W : la batterie ; Y : gate des accords ; YB : vitesse de la batterie ; ZM : melodie
    int emplacementCourant() const; // 0 a 7, -1 avant la premiere synchronisation

    // Forme du morceau (etape X, retour 6 de Fx sur la 0.1.5 ; PALIER-4.md 6 ; decision du 04/12, question 5 : les
    // deux). Le reglage "forme" (numero stable de la forme dans savoir/formes/formes.json, 0 = Boucle) nomme les
    // emplacements et donne la suite des parties ; chaque partie est un emplacement (deux parties de meme nom partagent
    // le leur). La partie jouee se choisit a la main ou par pad (le reglage "emplacement", inchange pour l'hote) ;
    // "enchainer" allume, le chef passe seul a la partie suivante a la fin du cycle de chaque partie. Un etat 0.1.x n'a
    // pas "forme" : Boucle, ses 8 emplacements gardes ("Partie 1" a "Partie 8"). Fil de message.
    static constexpr int formeMax = 31; // le reglage va de 0 a 31 : une forme ajoutee a la base garde son numero
    const compost::PlanForme& planDeForme() const; // la forme du reglage (inconnue : la Boucle)
    juce::String nomDeForme (int numero) const;     // "Couplet-refrain" ; inconnue : "Forme n"
    bool formeEnBoucle() const;                     // la forme est la Boucle (une seule partie, 8 emplacements)
    int partieDansLaForme() const noexcept { return positionSuite.load(); } // rang dans la suite, -1 : aucune
    void choisirPartie (int rang); // la partie de ce rang dans la suite devient la partie jouee (geste sur "emplacement")
    // Geste sur "forme" ; la partie jouee devient la premiere, ou le climax de la forme (preset principal, demande de Fx
    // du 30/12).
    void choisirForme (int numero, bool auClimax = false);
    int rangDuClimax() const; // rang, dans la suite de la forme, de sa partie la plus energique
    void synchroniserForme();       // minuterie : suit l'emplacement ; enchaine les parties en lecture

    // Reglages des roles (etape R) : un chef meneur les publie et applique les demandes des pupitres ; un pupitre en fait
    // des miroirs (ecrits par le chef, jamais lus pour composer) et renvoie au chef ce qu'on y change (dernier geste
    // gagnant). Fil de message (minuterie, 20 fois par seconde), appele aussi par les tests.
    void synchroniserRoles();
    static const char* const idsRoles[Partage::nbReglagesRoles];
    // Les reglages du role "partie" : leurs rangs dans idsRoles, ecrits dans "rangs" ; rend leur nombre. Ce que montre
    // un pupitre de ce role. Etape AA : complete avec les reglages ajoutes par Y, YB et ZM (rangs 22 a 28) ; les muets
    // et le redemarrage (16 a 21) ne sont a aucun role.
    static constexpr int reglagesParRoleMax = 15; // la melodie en a 15 (variantes par genre : + sa phrase)
    static int reglagesDuRole (int partie, int (&rangs)[reglagesParRoleMax]) noexcept;

    // Notes MIDI qui entrent dans le plugin (etape R, retour 11 volet 2) : bit n = la note n sonne. Ecrit par le fil audio,
    // lu par l'interface (la portee les montre).
    std::atomic<std::uint64_t> notesEntrantes[2] {};
    bool noteEntrante (int hauteur) const noexcept
    {
        return hauteur >= 0 && hauteur < 128 && ((notesEntrantes[hauteur / 64].load (std::memory_order_relaxed) >> (hauteur % 64)) & 1u) != 0;
    }

    static juce::StringArray nomsDesRoles();   // Basse, Accords (version_etat 2) : reglage "role", alias depuis l'etape N
    static juce::StringArray nomsDesParties(); // Basse, Accords, Arpege, Melodie : reglage "partie" (etape N)
    static juce::StringArray nomsDesRolesPiste(); // les cinq roles d'une piste : nomsDesParties puis Batterie (etape V)
    // Le role que joue la piste (etape V) : partieBatterie si le reglage "batterie" est allume, sinon "partie". Fil de
    // message ou de l'interface (le fil audio a le sien, qui suit aussi l'ancien "role").
    int roleDeLaPiste() const noexcept;
    // Choisit le role de la piste (0 a nbRoles - 1) comme un geste : Batterie allume "batterie", un autre role l'eteint et
    // regle "partie".
    void choisirRole (int role);
    // Etape AA, puis AB2 (question 1 du 05/12, reponse de Fx : a) : la portee AFFICHEE (ses reglages dans le cadre du bas)
    // est distincte du role JOUE. Un clic sur une portee l'affiche, sur un chef comme sur un pupitre (on regle les autres
    // parties depuis n'importe quelle instance ; un pupitre les renvoie au chef, synchroniserRoles) ; le role joue ne
    // change que par le menu "joue" de l'en-tete (choisirRole). Sur un pupitre, la portee affichee est la seule ouverte,
    // les autres sont repliees (question 2, reponse a). -1 : la portee affichee suit le role joue (choisirRole y revient).
    // Pas dans l'etat (une vue).
    int roleAfficheVu() const noexcept;
    void afficherRole (int role) noexcept { roleAffiche = role >= 0 && role < compost_plugin::nbRoles ? role : -1; }
    std::atomic<int> roleAffiche { -1 };
    // Etape BA2 (PALIER-5.md 8, Preferences) : fond de la partition, Noir (defaut) ou Papier. Une vue, gardee dans l'etat.
    std::atomic<bool> partitionPapier { false };
    std::atomic<bool> morceauReplie { false }; // etape BA3 : la ligne Morceau repliee (une vue, gardee dans l'etat)
    // Etape CB (R10 de Fx, 09/12) : zoom de la partition seule (1 = ajustee a la fenetre ; 1 a zoomMax), en largeur
    // seulement depuis l'etape DG. Une vue, gardee dans l'etat ("zoom_partition_h"), independante de la Taille.
    static constexpr float zoomMax = 4.0f;
    std::atomic<float> zoomH { 1.0f };

    // Etape W (CHAINE-5.md) : un reglage "muet" par role (idsMuets, dans l'ordre des roles), automatisable et mappable ;
    // le chef le publie, les pupitres le suivent (idsRoles). Une portee retiree ("x") : son role est muet et sa portee
    // cachee, ses reglages gardes ; "portees" (bit r = le role r a sa portee) est garde dans l'etat, pas un parametre de
    // l'hote (il ne change pas le son : c'est le muet qui fait taire).
    static const char* const idsMuets[compost_plugin::nbRoles];
    // Etape AK (regles messages-*) : les reglages des messages de controle de chaque role ton (basse, accords, arpege,
    // melodie : rang = role).
    static const char* const idsCourbes[compost_plugin::rolesMessages];
    static const char* const idsNumeros[compost_plugin::rolesMessages];
    static const char* const idsDucking[compost_plugin::rolesMessages];
    // Les reglages de messages du role (0 a 3) tels que les parametres les donnent (fil audio ou de message).
    compost::ReglagesMessages reglagesMessages (int role) const noexcept;
    bool muet (int role) const noexcept;
    /** Notes communes tenues (vrai) ou rejouees pour ce role : "communes_basse" pour la basse, "communes" sinon
        (etape WB). Fil de message (affichage, clip). */
    bool tenirCommunes (int role) const noexcept
    {
        return (role == roleBasse ? pCommunesBasse : pCommunes)->load() < 0.5f;
    }
    std::atomic<int> portees { (1 << compost_plugin::nbRoles) - 1 };
    // Les portees a montrer : celles de l'instance sur un chef, celles du chef meneur sur un pupitre qui en voit un.
    int porteesVues() const noexcept;
    // Les portees que dessine l'interface (etape AA, puis AB2, question 2 du 05/12, reponse a avec la nuance de Fx) :
    // porteesVues, chef comme pupitre ; sur un pupitre, seule la portee affichee est ouverte, les autres sont repliees en
    // une ligne avec leur nom (Cycle::geometrie).
    int porteesAffichees() const noexcept;
    // Pose ou retire la portee d'un role (fil de l'interface) : retiree, le role devient muet ; posee, il rejoue.
    void poserPortee (int role, bool posee);
    // Redemarrage (retours 2 et 18 du 04/12) : quand une nouvelle table du chef s'entend.
    static constexpr int redemarrageInstantane = 0, redemarrageMesure = 1, redemarrageCycle = 2;

    // Etape N : "role" (ancien device Max, automations d'un Set 0.1.0) et "partie" se suivent. Un changement de "role"
    // met "partie" a la meme valeur ; "partie" mise a Basse ou Accords met "role" pareil (Arpege, Melodie : "role" ne
    // bouge pas). Fil de message (minuterie), appele aussi par les tests.
    void synchroniserPartie();
    static juce::StringArray nomsDesModes();   // modesDuPlugin, nommes comme dans la base
    static juce::StringArray nomsDesNotes();
    static juce::StringArray nomsDesMotifs(); // motifsDuPlugin, nommes par leur titre court

    // Ce que joue un role : les voix de la table (0 = basse ; 1 a 3 = les trois voix du haut), ou une ligne de la table
    // (basse posee, arpege). Le role est la valeur du reglage "partie" (compost_plugin::partie...) ; canal = role + 1.
    static constexpr int roleBasse = compost_plugin::partieBasse, roleAccords = compost_plugin::partieAccords;
    static constexpr int roleArpege = compost_plugin::partieArpege, roleMelodie = compost_plugin::partieMelodie;
    static constexpr int velociteBasse = 96, velociteAccords = 80; // fixes au 0.1 : les nuances viennent au palier 3
    static constexpr int velociteArpege = 80;
    // Melodie (etape P) : un peu au-dessus des accords pour qu'elle se detache (SUPPOSE, a regler a l'oreille).
    static constexpr int velociteMelodie = 90;
    static constexpr int roleBatterie = compost_plugin::partieBatterie;
    // Etape AN : la nappe joue la force de ses notes telle quelle (compost::forceNappe, 72 : un fond, sous les accords).
    static constexpr int roleNappe = compost_plugin::partieNappe;
    static constexpr int velociteNappe = compost::forceAttaque;
    // Etape AO : le contrechant joue lui aussi la force de ses notes (compost::forceContrechant, 74 ; 66 hors temps fort).
    static constexpr int roleContrechant = compost_plugin::partieContrechant;
    static constexpr int velociteContrechant = compost::forceAttaque;
    // Etape CF : les FX jouent la force de leurs frappes telle quelle (comme la batterie).
    static constexpr int roleFx = compost_plugin::partieFx;
    static constexpr int velociteDe (int role) noexcept
    {
        return role == roleBasse ? velociteBasse
               : role == roleArpege ? velociteArpege
               : role == roleMelodie ? velociteMelodie
               : role == roleNappe ? velociteNappe
               : role == roleContrechant ? velociteContrechant : velociteAccords;
    }

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<int> editorWidth { 1360 }, editorHeight { 765 }; // PluginEditor::largeurDefaut, hauteurDefaut
    // Filtre par style de la liste (etape H, regle style-filtre) : rang dans stylesPeses, -1 = tous. Affichage seulement,
    // garde dans l'etat (pas un parametre de l'hote : il ne change pas le son).
    std::atomic<int> filtreStyle { -1 };
    // Filtre par famille de fonctions (etape I, regle famille-filtre) : rang dans compost::familles(), -1 = toutes. Meme
    // statut que le filtre par style ; les deux s'ajoutent.
    std::atomic<int> filtreFamille { -1 };

    // Option port MIDI virtuel (etape J) : le reglage "port_virtuel" l'allume, le port se choisit par son nom (garde
    // dans l'etat, "port_nom" : pas un parametre de l'hote). Fil de message pour choisir et lire l'etat.
    PortVirtuel portVirtuel;

    // Etape BG (CHAINE-7.md, palier 6) : sortie OSC vers VJ et lumiere (Osc.h). Allumee par "oscActif" et l'adresse
    // "hote:port" de "osc" : gardees dans l'etat ("osc_actif", "osc_adresse"), pas des parametres de l'hote (un reglage
    // de la machine, comme le port MIDI). Coupee par defaut.
    SortieOsc osc;
    // Etape BH (palier 6, micro-tonalite) : la sortie accordee (MPE ou molette par canal), en fin de bloc. Publique pour
    // l'interface (compteur des notes jouees au plus pres) et les tests.
    SortieMicro micro;
    bool microActif() const noexcept; // la table jouee a un accordage autre que le tempere
    const float* ecartsJoues() const noexcept;
    std::atomic<int> vuAccordage { 0 }; // l'accordage de la table jouee (fil audio -> interface)
    std::atomic<bool> oscActif { false };

    // Identifiant unique de l'instance dans le processus (Diffusion::nouvelIdentifiant).
    const std::uint64_t identifiant;

    // Lu par l'interface et les tests, ecrit par le fil audio.
    std::atomic<double> vuPpq { 0.0 }, vuBpm { 0.0 };
    std::atomic<bool> vuLecture { false };
    std::atomic<bool> vuChefPresent { false };  // pupitre : un chef diffuse dans ce processus
    std::atomic<int> vuCase { -1 };             // case du cycle jouee, -1 si rien ne joue
    std::atomic<int> vuCases { 0 };             // nombre de cases de la table jouee (etape X : fin du cycle)
    std::atomic<std::uint32_t> vuAdoptionsAuCycle { 0 }; // etape X : tables "auCycle" prises par le fil audio
    std::atomic<double> vuMesureNoires { 4.0 }; // longueur de la mesure de l'hote, en noires
    std::atomic<int> vuSignature { (4 << 8) | 4 }; // etape AL : sa signature, numerateur << 8 | denominateur
    std::atomic<std::uint32_t> vuNumeroTable { 0 }; // numero de la table recue par le fil audio (tests)

    // Base de connaissances embarquee (src/Savoir.h), lue a la construction, sur le fil de message : la premiere
    // instance du processus l'analyse (environ 50 ms), les suivantes la retrouvent.
    const bool baseValide;

    // Reglages du chef lus dans les parametres (atomiques) : le fil du chef s'en sert. Faux si l'instance est pupitre.
    bool reglagesDuChef (compost_plugin::Reglages&) const noexcept;
    // Les memes, chef ou pupitre (sans le choix ni les cases : verrous libres).
    compost_plugin::Reglages reglagesParametres() const noexcept;

    // Le chef (src/Chef.h) : compose hors du fil audio, publie une table fixe. Cree a la construction.
    compost_plugin::Chef& chef() noexcept { return *compositeur; }

    // La table que montre l'interface : celle du chef sur un chef, la table diffusee sur un pupitre qui voit un chef.
    // Fil de l'interface seulement (verrou bloquant bref).
    compost_plugin::Table tableVue() const;

    // Etape AA (audit du 05/12) : la meme table, gardee en cache pour l'interface. rafraichirTableAffichee() la recopie
    // seulement quand son numero ou sa source (chef, meneur suivi) change ; l'editeur l'appelle une fois par tic de sa
    // minuterie, et tous ses dessins et gestes lisent tableAffichee() sans copie (avant : 160 Ko copies sous verrou
    // a chaque evenement souris). Fil de message seulement.
    bool rafraichirTableAffichee();
    const compost_plugin::Table& tableAffichee() const noexcept { return *affichee; }

    // Bandeau des macros (etape XM, src/Macros.h) : huit reglages "macro_1" a "macro_8" (declares apres tous les autres),
    // leurs assignations par page, le de. Fil de message.
    compost_plugin::Macros& lesMacros() noexcept { return *macros; }

private:
    std::unique_ptr<compost_plugin::Macros> macros; // cree a la fin du constructeur (les parametres d'abord)

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void timerCallback() override
    {
        // Etape XM : les macros d'abord (comme un geste), puis ce que le plugin ecrit lui-meme (pas l'hote).
        if (! chargement.load())
            macros->suivre();
        {
            const compost_plugin::Macros::Interne interne (*macros);
            synchroniserEmplacement();
            synchroniserForme();
            releverPrincipal();
            synchroniserPartie();
            synchroniserRoles();
            suivreReferences(); // etape CD
        }
        portVirtuel.suivre (pPort->load() > 0.5f);
        osc.suivre (oscActif.load());
    }

    struct Emplacement
    {
        bool rempli = false;
        float valeurs[nbReglagesEmplacement] {}; // valeurs des parametres (pas normalisees), dans l'ordre d'idsEmplacement
        compost_plugin::CasesSaisies cases {};
        compost_plugin::ParCase parCase;         // etape Y : duree et motif par case
        compost_plugin::Retouches retouches;     // etape BE : lignes retouchees
        compost_plugin::Choix choix;             // la progression choisie, pour ces reglages
    };
    // Contexte d'un emplacement ; "partie" : la partie de la forme qu'il joue (etape AE, rang dans compost::partiesConnues).
    // Etape AI : le ton principal (tonique, rang de gamme ; -1 : celui de l'emplacement lui-meme).
    // "principal" : cet emplacement est la premiere partie de la forme (sa tonalite est toujours Reglee).
    static compost_plugin::Reglages reglagesDe (const Emplacement&, int partie = 0, int toniquePrincipale = -1, int gammePrincipale = -1,
                                                bool principal = false);
    // Etape AI : le ton principal tel que les emplacements le rangent (premiere partie de la forme "forme") ; faux si
    // son emplacement n'est pas rempli. Sous verrouEmplacements ou pendant le chargement.
    bool principalRange (int forme, int& tonique, int& gamme, int* emplacement = nullptr) const;
    void releverPrincipal(); // minuterie : met a jour toniquePrincipale et gammePrincipale
public:
    // Etape AI, pour l'interface : le ton principal releve (tonique x 100 + gamme ; -1 : inconnu) et les reglages de la
    // partie jouee, tonalite appliquee.
    int tonPrincipal() const noexcept { const int t = toniquePrincipale.load(); return t < 0 ? -1 : t * 100 + gammePrincipale.load(); }
    compost_plugin::Reglages reglagesAffiches() const noexcept { return reglagesParametres(); }
    // La partie jouee est la premiere de la forme : elle donne le ton principal, sa tonalite est toujours Reglee.
    bool partiePrincipale() const noexcept
    {
        return juce::jlimit (1, nbEmplacements, juce::roundToInt (pEmplacement->load())) - 1 == emplacementPrincipal.load();
    }
private:
    int partieDeLEmplacement (int forme, int emplacement) const noexcept
    {
        return partiesDesFormes[static_cast<size_t> (juce::jlimit (0, formeMax, forme))][static_cast<size_t> (juce::jlimit (0, nbEmplacements - 1, emplacement))];
    }
    Emplacement releve() const;            // reglages courants (verrouEmplacements tenu)
    void appliquer (const Emplacement&);   // fil de message (verrouEmplacements tenu)

    // Cases saisies et progression choisie : ecrites par l'interface et le fil du chef, lues par le fil du chef (jamais
    // le fil audio).
    mutable juce::SpinLock verrouCases;
    compost_plugin::CasesSaisies saisies {};
    compost_plugin::ParCase parCases;      // etape Y : duree et motif de chaque case (fil de message et du chef)
    compost_plugin::Retouches retouches;   // etape BE : lignes retouchees (fil de message et du chef, sous verrouCases)
    // Etape BE : l'etat d'avant la derniere retouche (fil de message), pour l'annuler.
    struct AvantRetouche
    {
        bool rempli = false;
        compost_plugin::Retouches retouches;
        compost_plugin::CasesSaisies saisies {};
        compost_plugin::ParCase parCases;
        compost_plugin::Choix choisie;
    };
    std::unique_ptr<AvantRetouche> avantRetouche;
    mutable juce::CriticalSection verrouClip;
    mutable juce::File clipEcrit; // etape BE : le dernier clip exporte par glisser
    // Etape Z : notes imposees d'avant chaque changement (fil de message seulement), 32 au plus.
    std::vector<compost_plugin::ParCase> historiqueNotes;
    compost_plugin::Choix choisie;

    mutable juce::CriticalSection verrouEmplacements; // fil de message et sauvegarde de l'etat ; jamais le fil audio
    Emplacement emplacements[nbEmplacements];
    int courant = -1;
    // Jamais tenu pendant qu'on previent l'hote (risque d'interblocage avec un hote qui sauve depuis un autre fil).
    std::atomic<bool> chargement { false };   // setStateInformation en cours : la minuterie ne touche a rien
    // 0.10.0 : le role choisi dans la fenetre de Compost (choisirRole), garde avec l'etat ; -1 : le role vient de l'hote (menu
    // du device Max, automation). Le device renvoie son menu une fois le Set charge : ce rappel n'efface pas le choix fait
    // dans la fenetre (synchroniserPartie). Fil de message, sauf l'ecriture de l'etat.
    std::atomic<int> roleFenetre { -1 };
    std::uint32_t rappelEcarte = 0;            // date du premier message de role ecarte (0 : aucun depuis le chargement)
    static std::atomic<std::uint32_t> dernierChargement; // toutes instances : un Set se charge piste apres piste
    std::atomic<bool> rappelAttendu { false }; // un etat vient d'etre relu
    std::atomic<bool> enApplication { false }; // un emplacement est remis : la sauvegarde garde ce qu'il range
    bool rappeler = false;                     // apres un chargement, l'emplacement courant fait foi (verrou tenu)

    struct Active
    {
        bool tenue = false;
        int canal = 1, hauteur = 60;
        double fin = 0.0;     // date de fin, en noires depuis le debut du morceau
        bool entiere = false; // dure toute sa case (notes communes tenues : regle motif-notes-communes)
    };

    // Une attaque du motif a une date : voix de la table (masque), fin, force, duree de toute la case.
    struct Attaque
    {
        std::uint32_t voix = 0;
        double fin = 0.0;
        int force = 85;
        bool entiere = false;
    };
    static constexpr int attaquesMax = compost_plugin::frappesMax + 1;

    // Batterie de l'Ecoute (etape W, retour 16) : une petite synthese par frappe du canal 10 (kick, caisse claire,
    // charleys, toms, cymbales), bruit seme a chaque frappe (meme entree, meme sortie), aucune allocation.
    struct Tambour
    {
        bool actif = false;
        int note = 0;
        double phase = 0.0, frequence = 0.0, frequenceFin = 0.0; // en cycles par echantillon
        float glisse = 1.0f;                                     // la frequence rejoint frequenceFin
        float ton = 0.0f, coefTon = 0.0f, niveauTon = 0.0f;
        float bruit = 0.0f, coefBruit = 0.0f, niveauBruit = 0.0f;
        float passeHaut = 0.0f, grave = 0.0f; // filtre du bruit : coefficient du passe-bas retire (0 : aucun), son etat
        std::uint32_t graine = 1;
    };
    static constexpr int maxTambours = 8;
    Tambour tambours[maxTambours];
    void tambourOn (int note, int velocite) noexcept;

    struct Voix
    {
        bool libre = true, tenue = false, attaque = false;
        int canal = 1, hauteur = 60;
        double phase = 0.0, increment = 0.0;
        float enveloppe = 0.0f, niveau = 0.0f;
    };

    enum class Source { aucune, chef, diffusion };

    void declarerChef (bool chef) noexcept;
    void releverEntrees (const juce::MidiBuffer&) noexcept;

    // synchroniserRoles (fil de message seulement).
    bool etaitMeneur = false;
    std::uint32_t demandesVues[Partage::nbReglagesRoles] {};
    bool miroirPret = false;
    float miroirVu[Partage::nbReglagesRoles] {};
    std::uint32_t envoyees[Partage::nbReglagesRoles] {}; // 0 : rien en attente
    int emplacementRoles = -2;                // emplacement vu au dernier tic (un rappel n'est pas un geste)
    std::atomic<bool> rolesARecaler { false }; // etat relu : se recaler sur le chef
    void toutCouper (int echantillon) noexcept;
    // "continuer" (etape Y) : on passe a la case suivante de la meme table ; dans la suite d'un accord, ce qui sonne deja
    // n'est pas rejoue.
    void entrerCase (std::int64_t indice, double date, int echantillon, bool continuer = false) noexcept;
    bool prochaineFrappe (double& date) const noexcept;
    // Etape Y : debut et fin, en noires, de l'accord de la case "indice" (un accord peut durer plusieurs cases).
    void bornesAccord (std::int64_t indice, double& debutAccord, double& finAccord) const noexcept;
    void frapper (const Attaque* attaques, int n, double date, int echantillon) noexcept;
    bool coupureDuTour (double date, double& debut, double& fin) const noexcept; // etape DB
    void finir (double date, int echantillon) noexcept;
    void adopter() noexcept;

    // Lignes des roles (etape N) : la ligne que joue l'instance (partieBasse, partieArpege, -1 : aucune) et son curseur,
    // la prochaine note (tour du cycle, rang dans la ligne). Dates absolues = tour x longueur du cycle + date de la note.
    // Etape AA (question 9) : plusieurs lignes a la fois quand la sortie est "Tous les roles" (basse, arpege, melodie,
    // batterie), un curseur par ligne.
    static constexpr int lignesMax = 8; // etape CF : + les FX ; etape AF : + la ligne des ornements d'accords ; etape AN : + la nappe ; etape AO : + le contrechant
    int lignesAJouer (int (&dest)[lignesMax]) const noexcept;
    void placerLigne (double date) noexcept;              // curseurs sur la premiere note qui commence a "date" ou apres
    void reprendreLigne (double date, int echantillon) noexcept; // + reprendreOrnements : la seule ligne des ornements (etape AF)
    void reprendreOrnements (double date, int echantillon) noexcept; // notes commencees avant "date" et qui sonnent encore
    bool prochaineNoteLigne (double& date, int& quelle) const noexcept; // la plus proche, et sa ligne (rang dans lignesJouees)
    void jouerNoteLigne (double date, int echantillon, int quelle) noexcept;
    void attaquerLigne (int canal, int hauteur, int velocite, double fin, int echantillon) noexcept;
    // Canal et velocite d'une note de ligne : canal = role + 1, la batterie au canal 10 avec la force du patron telle
    // quelle (accent, normale, fantome : regle batterie-lecture) ; les autres a leur velocite de reference.
    // Etape AF : la ligne des ornements joue sur le canal des accords, a leur velocite.
    static int canalDeLigne (int ligne) noexcept
    {
        return ligne == compost_plugin::partieBatterie ? compost_plugin::canalBatterie
               : ligne == compost_plugin::partieNappe   ? compost_plugin::canalNappe // etape AN
               : ligne == compost_plugin::partieContrechant ? compost_plugin::canalContrechant // etape AO
               : ligne == compost_plugin::partieFx ? compost_plugin::canalFx // etape CF
                                                        : (ligne == compost_plugin::partieOrnements ? roleAccords + 1 : ligne + 1);
    }
    static int velociteLigne (int ligne, int force) noexcept
    {
        return ligne == compost_plugin::partieBatterie || ligne == compost_plugin::partieFx ? juce::jlimit (1, 127, force) // etape CF
                                                       : juce::jlimit (1, 127, velociteDe (ligne) * force / compost::forceAttaque);
    }
    // Etape AF : la velocite d'une note de ligne ; les ornements prennent aussi la nuance de leur case (courbe de tension).
    int velociteNote (int ligne, const compost_plugin::NoteLigne& n) const noexcept
    {
        if (ligne == compost_plugin::partieOrnements && tableJouee.cases > 0)
        {
            // Comme le clip : un seul arrondi (velocite du role x force x nuance de la case).
            const int k = juce::jlimit (0, compost_plugin::casesMax - 1, static_cast<int> (std::floor (n.debut + 1.0e-4f)) % tableJouee.cases);
            const int centiemes = tableJouee.nuance[k] > 0 ? tableJouee.nuance[k] : 100;
            return juce::jlimit (1, 127, velociteDe (ligne) * n.force * centiemes / (compost::forceAttaque * 100));
        }
        return velociteLigne (ligne, n.force);
    }
    int lignesJouees[lignesMax] {};
    int nbLignes = 0;
    int roleAudio = 1, partieAudio = 1, roleEffectif = 1; // fil audio : derniers "role" et "partie" lus, role joue
    int batterieAudio = 0;          // fil audio : dernier "batterie" lu (etape V)
    bool batterieEffective = false; // fil audio : la piste joue la batterie
    int nappeAudio = 0;             // etape AN : dernier "nappe" lu
    bool nappeEffective = false;    // fil audio : la piste joue la nappe
    int contrechantAudio = 0;          // etape AO : dernier "contrechant" lu
    bool contrechantEffectif = false;  // fil audio : la piste joue le contrechant
    int fxAudio = 0;                   // etape CF : dernier "fx" lu
    bool fxEffectif = false;           // fil audio : la piste joue les FX
    std::atomic<bool> etatRelu { false }; // setStateInformation -> fil audio : "batterie" relu fait foi
    std::int64_t toursLigne[lignesMax] {};
    std::int64_t toursAvantSaut = 0; // 0.10.0 : tours deja joues avant une boucle de l'hote (la relance des FX compte ceux qu'on entend)
    int indicesLigne[lignesMax] {};
    // Une partie qui tourne en boucle ne rejoue pas son entree (demande de Fx du 31/12) : l'impact, son crash et la descente
    // de 808 sortent au premier debut de cycle apres un depart ou un changement de partie, pas aux tours suivants.
    int partieEntreeFx = -1;     // partie de la table jouee
    bool entreeFxFaite = false;
    double dateEntreeFx = 0.0;   // en noires : les frappes de la meme date vont ensemble
    bool entreeFxDejaJouee (const compost_plugin::NoteLigne* notes, int n, const compost_plugin::NoteLigne& note, double date) noexcept;
    void rendreTemoin (juce::AudioBuffer<float>& buffer) noexcept;
    void voixOn (int canal, int hauteur, int velocite) noexcept;
    void voixOff (int canal, int hauteur) noexcept;

    std::atomic<float>* pMode = nullptr;
    std::atomic<float>* pRole = nullptr;
    std::atomic<float>* pTonique = nullptr;
    std::atomic<float>* pSortie = nullptr;
    std::atomic<float>* pTemoin = nullptr;
    std::atomic<float>* pGamme = nullptr;
    std::atomic<float>* pStyle = nullptr;
    std::array<std::atomic<float>*, compost_plugin::nbStylesPeses> pPoids {};
    std::atomic<float>* pSurprise = nullptr; // muet depuis le rang (etape G) : sert a recalculer les etats d'avant
    std::atomic<float>* pRang = nullptr;
    std::atomic<float>* pGraine = nullptr;
    std::atomic<float>* pAccords = nullptr;
    std::atomic<float>* pSons = nullptr;
    std::atomic<float>* pRythme = nullptr; // muet depuis 0.0.7 (la conversion des anciens etats lit l'arbre)
    std::atomic<float>* pDuree = nullptr;
    std::atomic<float>* pRythmeHarmonique = nullptr; // etape AD
    std::atomic<float>* pEnergie = nullptr; // etape AE : "energie_partie"
    // Etape AE : la partie de chaque emplacement de chaque forme (rang dans compost::partiesConnues), calculee a la
    // construction : le fil du chef la lit sans verrou (reglagesParametres).
    std::array<std::array<std::int8_t, 8>, 32> partiesDesFormes {};
    std::atomic<float>* pGateAccords = nullptr; // etape Y
    std::atomic<float>* pOrnementType = nullptr; // etape AF : "accords_ornement"
    std::atomic<float>* pOrnements = nullptr;    // etape AF : "accords_ornements"
    std::atomic<float>* pTernaire = nullptr;     // etape AG : "ternaire"
    std::atomic<float>* pGroove = nullptr, *pAccordsAccents = nullptr, *pMelodieAccents = nullptr; // etape AH
    std::atomic<float>* pTonalite = nullptr, *pPassage = nullptr; // etape AI
    // Etape AK : messages de controle. Fil audio : le contexte de la table jouee, le curseur de la grille (la prochaine
    // date a traiter), la derniere valeur et le dernier numero envoyes par role (-1 : rien). Temoin : gain par canal
    // suivant les CC 7 et 11 qu'il voit passer.
    std::array<std::atomic<float>*, compost_plugin::rolesMessages> pCourbes {}, pNumeros {}, pDucking {};
    compost_plugin::ContexteTable contexteMessages;
    double curseurMessages = 0.0;
    int dernierCC[compost_plugin::rolesMessages] { -1, -1, -1, -1 };
    int dernierNumero[compost_plugin::rolesMessages] { -1, -1, -1, -1 };
    int dernierCCFx = -1, dernierNumeroFx = -1; // etape CF : la courbe des FX (repos : 0)
    bool fxParle() const noexcept;
    int jeuxEnvoyes[compost_plugin::nbRoles] {}; // lien avec Humus : le dernier numero sorti pour chaque role (0 : aucun)
    void envoyerJeuxSons (const compost_plugin::Table&, int echantillon) noexcept;
    float gainCanal[16] {}, gainCible[16] {};
    float coefGain = 0.01f;
    bool roleEnvoieMessages (int role) const noexcept;
    bool prochainMessage (double& date) const noexcept;
    void envoyerMessages (double date, int echantillon) noexcept;
    void relacherMessages (int echantillon) noexcept;
    // Etape AM (regle melodie-bend) : la molette de la melodie. Fil audio : les glissades de la table jouee (dates en
    // noires du cycle), le curseur de leur grille, la derniere valeur envoyee (-1 : rien depuis le centre annonce) et
    // l'etendue annoncee par le RPN 0 (-1 : pas encore). Temoin : le facteur de frequence de chaque canal.
    std::atomic<float>* pMelodieBend = nullptr;
    std::atomic<float>* pAccordage = nullptr;   // etape BH : "accordage" (rang dans accordagesDuPlugin)
    std::atomic<float>* pMicroSortie = nullptr; // etape BH : "micro_sortie" (SortieMicro::Mode)
    juce::MidiBuffer tamponMicro;               // etape BH : reserve dans prepareToPlay, echange avec sortieMidi
    compost::Glissade glissades[compost_plugin::notesLigneMax] {};
    compost::ContexteBend contexteBend;
    double curseurBend = 0.0;
    int dernierBend = -1, etendueAnnoncee = -1;
    double facteurCanal[16] { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 };
    int etendueBend() const noexcept;        // 0 : eteint
    bool melodieEnvoieBend() const noexcept; // l'instance joue la melodie, molette allumee
    void remplirBend() noexcept;
    bool prochainBend (double& date) const noexcept;
    void envoyerBend (double date, int echantillon) noexcept;
    void relacherBend (int echantillon) noexcept;
    std::atomic<int> toniquePrincipale { -1 }, gammePrincipale { -1 }; // etape AI : le ton de la premiere partie de la forme
    std::atomic<int> emplacementPrincipal { 0 };                         // etape AI : son emplacement (de 0 a 7)
    std::atomic<float>* pBatterieSwing = nullptr, *pBatterieFantomes = nullptr, *pBatterieOuverture = nullptr; // etape AG
    std::atomic<float>* pMotif = nullptr;
    std::atomic<float>* pTexture = nullptr;
    std::atomic<float>* pEmplacement = nullptr;
    std::atomic<float>* pCommunes = nullptr;
    std::atomic<float>* pCommunesBasse = nullptr; // etape WB : la basse a son reglage
    std::atomic<float>* pChiffrage = nullptr;
    std::atomic<float>* pPort = nullptr;
    std::atomic<float>* pPartie = nullptr;
    std::atomic<float>* pBasseJeu = nullptr;
    std::atomic<float>* pBasseApproche = nullptr;
    std::atomic<float>* pArpegeOrdre = nullptr;
    std::atomic<float>* pArpegeVitesse = nullptr;
    std::atomic<float>* pArpegeOctaves = nullptr;
    std::atomic<float>* pArpegeGate = nullptr;
    std::atomic<float>* pArpegeRedemarrage = nullptr;
    std::atomic<float>* pMelodieDensite = nullptr;
    std::atomic<float>* pMelodieAmbitus = nullptr;
    std::atomic<float>* pMelodiePhrase = nullptr;
    std::atomic<float>* pMelodieOrnements = nullptr;
    std::atomic<float>* pBatterie = nullptr;
    std::atomic<float>* pNappe = nullptr; // etape AN
    std::atomic<float>* pNappeVoix = nullptr;
    std::atomic<float>* pNappeOuverture = nullptr;
    std::atomic<float>* pNappeMotif = nullptr;
    std::atomic<float>* pNappePlace = nullptr;
    std::atomic<float>* pContrechant = nullptr; // etape AO
    std::atomic<float>* pContrechantJeu = nullptr;
    std::atomic<float>*pPhraseBasse = nullptr, *pPhraseArpege = nullptr, *pPhraseMelodie = nullptr, *pPhraseContrechant = nullptr; // variantes par genre
    std::atomic<float>* pContrechantPlace = nullptr;
    std::atomic<float>* pContrechantContraire = nullptr;
    std::atomic<float>* pFx = nullptr; // etape CF
    std::atomic<float>* pFxJeu = nullptr;
    std::atomic<float>* pFxMontee = nullptr;
    std::atomic<float>* pFxCourbe = nullptr;
    std::atomic<float>* pFxEcho = nullptr; // etape DB
    std::atomic<float>* pFxCoupure = nullptr;
    std::atomic<float>* pFxDescente = nullptr;
    std::atomic<float>* pFxBalayage = nullptr;
    std::atomic<float>* pBatteriePatron = nullptr;
    std::atomic<float>* pBatterieBasseKick = nullptr;
    std::atomic<float>* pBatterieRemplissage = nullptr;
    std::atomic<float>* pBatterieVitesse = nullptr; // etape YB
    std::atomic<float>* pMelodieForme = nullptr;    // etape ZM
    std::atomic<float>* pMelodiePassage = nullptr;
    std::atomic<float>* pMelodieSilences = nullptr;
    std::atomic<float>* pMelodieLiees = nullptr;
    std::atomic<float>* pMelodieGlide = nullptr;
    std::atomic<float>* pRedemarrage = nullptr;
    std::array<std::atomic<float>*, compost_plugin::nbRoles> pMuets {};
    std::atomic<float>* pForme = nullptr;     // etape X
    std::atomic<float>* pEnchainer = nullptr; // etape X
    // Forme (fil de message) : le plan de la forme du reglage (refait quand elle change), la partie jouee (rang dans la
    // suite), et le passage a la partie suivante deja demande pour ce tour du cycle.
    mutable compost::PlanForme planVu;
    mutable int formeDuPlan = -1;
    std::atomic<int> positionSuite { -1 };
    // Etape CF : les parties avant et apres la partie jouee dans la suite (rangs dans compost::partiesConnues, -1 :
    // aucune), notees par le fil de message, lues par le chef (les FX se calent sur elles).
    std::atomic<int> partieAvant { -1 }, partieApres { -1 };
    void noterVoisines (const compost::PlanForme& plan, int position) noexcept;
    bool passageDemande = false;
    bool autreCaseVue = true;         // une case autre que la derniere vue depuis le dernier passage
    std::uint32_t adoptionsAuPassage = 0;
    int muetsAudio = 0; // fil audio : masque des roles muets au dernier bloc
    bool muetAudio (int role) const noexcept { return (muetsAudio >> role) & 1; }
    // Fil audio : vrai si ce que joue l'instance (son role, ou basse et accords en "quatre voix") est le meme dans les
    // deux tables ; une nouvelle table qui ne change rien pour elle est alors prise sans couper les notes.
    bool memeJeu (const compost_plugin::Table&, const compost_plugin::Table&) const noexcept;
    int batterieVue = -1; // synchroniserPartie (fil de message)
    int nappeVue = -1;    // etape AN : de meme pour "nappe"
    int contrechantVu = -1; // etape AO : de meme pour "contrechant"
    int fxVu = -1;          // etape CF : de meme pour "fx"
    std::atomic<int> roleVu { -1 }, partieVue { -1 }; // synchroniserPartie (fil de message), -1 : a relever

    std::unique_ptr<compost_plugin::Chef> compositeur;

    // Fil audio. "recue" : la derniere table arrivee de la source ; "jouee" : celle qu'on lit, remplacee par "recue"
    // seulement a un debut de mesure (ou a la reprise de la lecture).
    compost_plugin::Table tableRecue, tableJouee;
    Source source = Source::aucune;

    static constexpr int maxActives = 48; // 4 voix d'accord, les lignes en legato (gate jusqu'a 200 %), Tous les roles ; marge
    static constexpr int maxVoix = 16; // etape CF : + les FX (jusqu a 4 frappes ensemble) ; etape AN : + la nappe (jusqu a 6 voix) en "Tous les roles" ; etape AO : + le contrechant
    Active actives[maxActives];

    // Ecoute au clic : demandee par l'interface (copie fixe sous SpinLock, numero qui monte), jouee par le fil audio.
    struct DemandeEcoute
    {
        int hauteurs[compost_plugin::voixTable] {};
        int suite[compost_plugin::accordsMax][compost_plugin::voixTable] {}; // progression : un accord par case
        int nbSuite = 0;                                                     // 0 : un accord seul ("hauteurs")
        bool seule[compost_plugin::voixTable] {}; // note seule : cette voix, quel que soit le role ; les autres muettes
        bool noteSeule = false;
        std::uint32_t numero = 0;
    };
    juce::SpinLock verrouEcoute;
    DemandeEcoute demandeEcoute; // ecrite sous verrouEcoute
    std::uint32_t ecouteVue = 0; // fil audio
    struct NoteEcoute
    {
        int canal = 0, hauteur = 0;
        bool sonne = false;
    };
    NoteEcoute ecoute[compost_plugin::voixTable];
    std::int64_t resteEcoute = 0; // echantillons avant la fin de l'accord ecoute (fil audio)
    DemandeEcoute ecouteJouee;    // fil audio : la demande en cours (sa suite d'accords)
    int accordEcoute = 0;         // fil audio : rang de l'accord joue dans la suite
    void attaquerEcoute (int echantillon) noexcept;
    bool ecouteEnCours() const noexcept { return resteEcoute > 0; }
    void jouerEcoute (int numSamples) noexcept;
    void couperEcoute (int echantillon) noexcept;
    void oublierEcoute() noexcept;
    bool lectureFaitSonner (int canal, int hauteur) const noexcept;
    Voix voix[maxVoix];
    juce::MidiBuffer sortieMidi; // reservee dans prepareToPlay, recopiee dans le tampon de l'hote

    droz::Smoother temoin;
    double frequence = 48000.0;
    float coefAttaque = 0.0f, coefTenue = 0.0f, coefRelache = 0.0f;

    // Lecture : la grille des cases est ancree au debut du morceau (case k = [k, k+1[ x longueurCase noires). Dans une
    // case, le motif repart de son debut ; "repFrappe" et "indiceFrappe" disent la prochaine frappe a jouer.
    bool enLecture = false;
    bool chefDeclare = false;
    double ppqAttendu = 0.0;
    double mesureNoires = 4.0;     // de l'hote ; 4/4 s'il ne la donne pas
    int mesureNum = 4, mesureDen = 4; // etape AL : sa signature
    double longueurCase = 4.0;     // en noires, celle de la table jouee
    std::int64_t caseCourante = 0;
    // Etape BG (OSC) : la lecture vue par la sortie OSC (transport) et le prochain temps a annoncer (rang du temps depuis
    // le debut du morceau ; -1 : se recaler sur la position recue).
    bool oscLecture = false;
    std::int64_t oscProchainTemps = -1;
    bool oscRecaler = true;
    // Le debut de la derniere mesure et son numero, quand l'hote les donne (une signature qui change, un morceau qui ne
    // commence pas au ppq 0) ; sinon les mesures se comptent depuis le ppq 0 avec la signature du moment.
    bool oscBarreConnue = false;
    double oscBarreDebut = 0.0;
    std::int64_t oscBarre = 0;
    // Le dernier accord annonce (debut de l'accord en cases, numero de table) : une reprise sur place ne le redit pas.
    std::int64_t oscAccordDebut = std::numeric_limits<std::int64_t>::min();
    std::uint32_t oscAccordTable = 0;
    bool oscEnvoie() const noexcept { return oscActif.load (std::memory_order_relaxed) && ! isNonRealtime(); }
    // Transport, temps et accords : le chef seul (des pupitres allumes vers le meme logiciel ne les doublent pas) ; les
    // notes : toute instance, ce qu'elle joue.
    bool oscCommun() const noexcept { return oscEnvoie() && pMode != nullptr && pMode->load (std::memory_order_relaxed) < 0.5f; }
    void oscTemps (double ppq, double ppqParEchantillon, int numSamples, double bpm) noexcept;
    void oscAccord (int echantillon, bool force) noexcept;
    // Etape X : debut de la grille des cases, en noires (0 : le debut du morceau). Une partie enchainee la pose a son
    // entree pour commencer a sa premiere case ; un depart ou un saut la remet a 0.
    double origine = 0.0;
    int repFrappe = 0, indiceFrappe = 0;
    int roleJoue = -1;
    bool joueTout = false;

    // Etape AA : cache de la table montree par l'interface (fil de message).
    std::unique_ptr<compost_plugin::Table> affichee = std::make_unique<compost_plugin::Table>();
    std::uint64_t sourceAffichee = ~std::uint64_t (0);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
