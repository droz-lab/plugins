#pragma once

#include <juce_core/juce_core.h>

#include "compost/familles.h"
#include "compost/motifs.h"
#include "compost/progression.h"
#include "compost/recette.h"
#include "compost/tension.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

// Le chef (paliers/PALIER-2.md, etape 2) : ses reglages deviennent une recette, le moteur la compose dans un fil hors
// temps reel, et le resultat est copie dans une table de taille fixe, publiee sous juce::SpinLock. Le fil audio ne
// fait qu'un ScopedTryLock et une copie : aucun calcul, aucune allocation. Si la composition echoue, la table d'avant
// reste publiee et le message est garde pour l'interface.
namespace compost_plugin
{
// Les modes et les styles proposes, dans un ordre fige : le rang est la valeur du reglage, gardee dans l'etat et dans
// les automations de l'hote. Un mode ajoute a la base s'ajoute en fin de liste (test compost_routage).
extern const char* const modesDuPlugin[];
extern const int nbModes;
extern const char* const stylesDuPlugin[]; // identifiants de profils de style (savoir/profils/) ; reglage "style",
extern const int nbStyles;                 // muet depuis 0.0.11 (sert aux etats d'avant, Reglages::styleAncien)

// Les styles pesables (etape H, regle style-ponderation) : les profils de la base qui ont un champ "style", dans un ordre
// fige. Le rang k est le reglage "poids_..." idsPoids[k] (identifiants stables a vie) ; un style ajoute a la base
// s'ajoute en fin de liste (test compost_routage).
constexpr int nbStylesPeses = 12; // 0.0.11 : 7 (pop rock et ChoCo) ; K2 : + 5 de Chordonomicon
extern const char* const stylesPeses[nbStylesPeses]; // identifiants de profils
extern const char* const idsPoids[nbStylesPeses];    // identifiants des reglages
using Poids = std::array<int, nbStylesPeses>;        // en centiemes, de 0 a 100
constexpr Poids poidsDefaut { 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; // pop rock seul : le modele d'avant les styles
// Un etat d'avant les poids (reglage "style" d'avant 0.0.11) : la famille choisie devient une ponderation (classique
// -> Classique ; rock pop folk -> Pop rock ; jazz funk hip-hop -> Jazz, et un peu de Soul et funk ; electro et
// perso, sans table, -> Pop rock, SUPPOSE).
Poids poidsDuStyleAncien (int style) noexcept;
// Le style le plus lourd (le premier a egalite) : sa theorie (fonctions) sert ; -1 si tous les poids sont nuls.
int styleLePlusLourd (const Poids&) noexcept;
// Les poids en proportions (dix-milliemes de leur somme, arrondis) : deux reglages qui font le meme melange (pop rock
// seul a 100 % ou a 50 %) donnent les memes. Tous nuls : tous nuls.
Poids proportions (const Poids&) noexcept;
// Etape X (banque de progressions, retour 4 de Fx sur la 0.1.5 ; PALIER-4.md 4.4 ; regle navigateur-poids) : les poids
// tels que le chef les compose. Les etiquettes de style sont les poids ; aucune allumee (tous nuls) = tous les styles a
// parts egales (tous a 100). Sinon les poids tels quels.
Poids poidsEffectifs (const Poids&) noexcept;
// Etape X : un nom de la base (ecrit sans accents : "Pre-refrain", "Electro : montee et drop") avec ses accents, pour
// l'affichage (formes et parties).
juce::String accentuer (const std::string& nom);
// Les motifs de jeu d'accords proposes (savoir/motifs/), dans un ordre fige : le rang est la valeur du reglage "motif".
// Un motif ajoute a la base s'ajoute en fin de liste ; le premier (plaque) est celui d'avant les motifs.
extern const char* const motifsDuPlugin[];
extern const int nbMotifs;

// Ordre d'affichage du menu Motif (etape E) : les groupes d'usage de la base (regles "groupe-motif-...", champ
// "groupe" de chaque motif), chacun sous un intitule, et dans un groupe du plus simple au plus dense (attaques par
// mesure). Affichage seulement : la valeur du reglage reste le rang dans motifsDuPlugin. Calcule hors temps reel.
struct EntreeMotifs
{
    std::string intitule; // non vide : un intitule de groupe (rang = -1)
    int rang = -1;        // rang dans motifsDuPlugin
};
std::vector<EntreeMotifs> ordreDesMotifs (const compost::Base&);
// Echelle du curseur de motif (etape WB, retour 10 de Fx du 04/12 : un controle glissant qui passe d'un motif au
// suivant) : tous les motifs du plus simple au plus dense (attaques par mesure), familles confondues ; a egalite,
// l'ordre du menu. Le menu, lui, range par familles (ordreDesMotifs). Rangs dans motifsDuPlugin. Hors temps reel.
std::vector<int> echelleDesMotifs (const compost::Base&);

// Ordre d'affichage du menu des gammes (retour de Fx du 2026-12-02, DECISIONS.md) : les modes d'eglise du plus clair
// au plus sombre (Lydien, Ionien, Mixolydien, Dorien, Eolien, Phrygien, Locrien), puis les autres par familles de la
// base, chacune sous un intitule. Affichage seulement : la valeur du reglage reste le rang dans modesDuPlugin.
struct EntreeModes
{
    const char* intitule; // non nul : un intitule de categorie (pas un mode)
    const char* mode;     // identifiant dans modesDuPlugin
};
extern const EntreeModes ordreDesModes[];
extern const int nbEntreesModes;
int rangDuMode (const std::string& id); // rang dans modesDuPlugin, -1 si absent

// Etape Y (duree par case) : une case de la table est une unite de temps, la plus petite duree d'accord du cycle ; un
// accord plus long en occupe plusieurs. Au plus 64 cases : 8 accords de 4 mesures en cases d'une demi-mesure ne tiennent
// que si le total est pair (un total impair de demi-mesures fait jouer le cycle deux fois) ; sinon la composition est refusee.
constexpr int casesMax = 64;     // 16 avant l'etape Y : 8 accords, deux par mesure, cycle impair joue deux fois
constexpr int accordsMax = 8;    // longueur du cycle au plus
constexpr int voixTable = 4;     // quatre voix realisees : la basse, puis les trois voix des accords
constexpr int chiffrageMax = 32; // octets, zero final compris
// Etape BH (palier 6, regle accordage-micro) : les accordages proposes, dans l'ordre du reglage "accordage" (0 : tempere,
// aucun ecart ; les autres sont des accordages du systeme 12-tet de la base).
constexpr const char* accordagesDuPlugin[] = { "", "19-tet", "31-tet", "juste" };
constexpr int nbAccordages = 4;
constexpr int classesAccordage = 12; // une table d'ecarts par classe de hauteur (le plugin joue le 12-tet)
constexpr int fonctionMax = 8;   // etape BG : etiquette de fonction ("T", "S", "D", "Tx"), zero final compris

// Une case du cycle saisie par le chef (palier 2, etape 4) : un chiffrage classique lu dans le mode ("V7"), ou vide
// pour une case libre, tiree par la graine. Taille fixe : les reglages restent de simples valeurs.
using CaseSaisie = std::array<char, chiffrageMax>;
using CasesSaisies = std::array<CaseSaisie, accordsMax>;

// Etape Y (CHAINE-5.md ; PALIER-4.md 4.6 ; retour 12 de Fx sur la 0.1.5) : deux champs par case du cycle, rangés avec
// les cases saisies. "duree" : 0 = comme la progression (le reglage "duree_accord"), puis 1/2, 1, 2, 4 mesures ;
// "motif" : 0 = comme le role (le reglage "motif"), sinon le rang + 1 dans motifsDuPlugin. Tout a 0 : le cycle d'avant
// l'etape Y, note pour note.
constexpr int dureeCommeProgression = 0, nbDureesCase = 5;
extern const char* const nomsDureesCase[nbDureesCase]; // "Comme la progression", "1/2 mesure", ...
int demiMesuresDe (int dureeCase) noexcept;           // 1, 2, 4, 8 ; 0 pour "comme la progression"
struct ParCase
{
    std::array<std::int8_t, accordsMax> duree {};
    std::array<std::int16_t, accordsMax> motif {};
    // Etape Z (CHAINE-5.md ; PALIER-4.md 4.7 volet 3) : notes imposees a la main dans la portee. Par case du cycle et par
    // voix de la table (0 = la basse), la hauteur MIDI imposee (0 = libre) ; "noteSur" : le chiffrage classique de
    // l'accord sur lequel elles ont ete posees. Elles ne valent que tant que la case joue cet accord (un autre accord
    // les laisse dormir, sans les effacer : rendre l'accord les rend).
    std::array<std::array<std::uint8_t, voixTable>, accordsMax> note {};
    std::array<CaseSaisie, accordsMax> noteSur {};
    bool operator== (const ParCase&) const = default;
    bool vide() const noexcept { return *this == ParCase {}; }
    bool notesImposees (int i) const noexcept
    {
        if (i < 0 || i >= accordsMax)
            return false;
        for (auto h : note[static_cast<size_t> (i)])
            if (h != 0)
                return true;
        return false;
    }
    bool differe (int i) const noexcept
    {
        return i >= 0 && i < accordsMax && (duree[static_cast<size_t> (i)] != 0 || motif[static_cast<size_t> (i)] != 0);
    }
};

// Etape BE (CHAINE-7.md ; regles retouche-clip, retouche-ligne) : les lignes retouchees dans Live. Un clip glisse sur la
// fenetre donne a un role ligne les notes du clip, telles quelles ; les roles composes apres lui (le contrechant apres la
// melodie) et la critique se refont autour. Dates en cases de la table depuis le debut du cycle ; "cases" : la longueur
// du cycle (en cases de la table) quand elles ont ete posees. Elles ne valent que pour un cycle de cette longueur (un
// autre cycle les laisse dormir, sans les effacer). Taille fixe : copiees avec les reglages, sans allocation.
constexpr int notesRetoucheMax = 512;
constexpr int rolesRetouche = 6; // basse, arpege, melodie, nappe, contrechant, batterie (rangs de partieDeRetouche)
struct NoteRetouche
{
    float debut = 0.0f, fin = 0.0f;
    std::uint8_t hauteur = 0;
    std::uint8_t force = 85;
    bool operator== (const NoteRetouche&) const = default;
};
struct LigneRetouche
{
    std::int16_t n = 0;
    std::int16_t cases = 0;
    std::array<NoteRetouche, notesRetoucheMax> notes {};
    bool operator== (const LigneRetouche&) const = default;
};
struct Retouches
{
    std::array<LigneRetouche, rolesRetouche> lignes {};
    bool operator== (const Retouches&) const = default;
    bool vide() const noexcept
    {
        for (const auto& l : lignes)
            if (l.n > 0)
                return false;
        return true;
    }
};
// La partie (partieBasse...) d'un rang de retouche, et l'inverse (-1 : pas un role ligne, les accords par exemple).
int partieDeRetouche (int rang) noexcept;
int rangDeRetouche (int partie) noexcept;

// Le rang (etape G, regle catalogue-rang) : le curseur "Commune -> Rare" en cent-milliemes de la masse du style (assez
// fin pour retrouver une ligne rare de la liste : une part de 0,001 %).
constexpr int rangEchelle = 100000;
constexpr int rangDefaut = rangEchelle / 2; // le milieu : la progression mediane du style mesure (DECISIONS.md, reponse 2)
constexpr int tailleListe = compost::catalogueDefaut; // progressions montrees (DECISIONS.md, reponse 1)

// Les reglages dont depend une progression choisie : la liste (gamme, style, sons, longueur, cases imposees) et la
// position (rang, graine). Pas la tonique : un choix est en degres.
struct Contexte
{
    int gamme = -1, style = -1, sons = 0, accords = 0, rang = -1, graine = -1; // style : plus utilise depuis les poids
    int rythme = 0;         // etape AD : le reglage "rythme_harmonique" (il change la liste)
    int cadence = 100;      // etape AE : le facteur de cadence de la partie, en centiemes (il change la liste)
    int modulation = 0;     // etape AI : tonalite, passage et ton principal d'une partie qui module (0 : aucune)
    Poids poids {};         // en proportions (proportions ()) : le melange, pas les valeurs des reglages
    CasesSaisies cases {};
    bool operator== (const Contexte&) const = default;
};

// La progression choisie (DECISIONS.md, reponse 8 : son identite, ce qui est enregistre, ce sont ses accords). Rangee
// dans l'etat et dans chaque emplacement ; elle ne vaut que pour son contexte. Hors de son contexte (un reglage a
// bouge), le chef en choisit une autre au rang et l'enregistre.
struct Choix
{
    bool rempli = false;   // "accords" porte la progression
    bool heritage = false; // etat d'avant le rang (version_etat 4) : le chef la recalcule une fois a l'ancienne
                           // (surprise et graine), pour que le morceau sonne pareil
    Contexte contexte;
    CasesSaisies accords {}; // chiffrages classiques, un par case du cycle
    bool operator== (const Choix&) const = default;
};

// Roles lies aux accords (paliers/PALIER-3.md, etape N) : les reglages "partie", "basse_jeu", "basse_approche",
// "arpege_..." et leurs valeurs, dans un ordre fige (le rang est la valeur du reglage, gardee dans l'etat et les
// automations). Les noms sont ceux de la recette (moteur, lignes.h) ; le premier jeu de basse, "Suivre le motif", est
// la basse du 0.1 (la voix grave realisee, jouee avec le motif d'accords) : pas de section "roles.basse".
constexpr int partieBasse = 0, partieAccords = 1, partieArpege = 2, partieMelodie = 3, nbParties = 4;
// Batterie (etape V, PALIER-4.md 7.2) : un cinquieme role, hors du reglage "partie" (quatre valeurs, que le device Max
// regle en k / 3 : lui en ajouter une deplacerait Arpege et Melodie dans les Sets existants). Un pupitre joue la batterie
// quand son reglage "batterie" est allume ; il sort sur le canal 10 (General MIDI, regle batterie-gm).
constexpr int partieBatterie = 4;
// Etape AN : la Nappe, sixieme role, hors du reglage "partie" comme la batterie (reglage "nappe", oui / non). Elle sort sur
// le canal 5 (comme a l'export du moteur : basse 1, accords 2, arpege 3, melodie 4, nappe 5, batterie 10).
constexpr int partieNappe = 5;
// Etape AO : le Contrechant, septieme role, hors du reglage "partie" comme la batterie et la nappe (reglage
// "contrechant", oui / non ; les trois s'excluent). Il sort sur le canal 6 (export du moteur : contrechant 6).
constexpr int partieContrechant = 6;
// Etape CF (chaine 8, R1) : FX / Transitions, huitieme role, hors du reglage "partie" comme les trois precedents (reglage
// "fx", oui / non ; les quatre s'excluent). Il sort sur le canal 8 (export du moteur : fx 8), portee rythmique.
constexpr int partieFx = 7, nbRoles = 8;
// Etape AF : la ligne des ornements d'accords (pas un role : elle joue avec les Accords, sur leur canal). Etape AN : 6 ;
// etape AO : 7 ; etape CF : 8 ; ce rang n'est garde nulle part (ni etat ni reglage).
constexpr int partieOrnements = 8;
constexpr int canalBatterie = 10, canalNappe = 5, canalContrechant = 6, canalFx = 8;
// Etape CF (regles fx-*) : les reglages des FX, rangs des menus = valeurs du moteur (compost::JeuFx) ; Montee : 1, 2, 4,
// 8 mesures (rang 0 a 3) ; Courbe : Aucune, 74 brillance, 1 modulation, 71 timbre.
constexpr int nbJeuxFx = 3, jeuFxDefaut = 1, nbMonteesFx = 4, monteeFxDefaut = 2, nbCourbesFx = 4, courbeFxDefaut = 1;
inline int mesuresDeMonteeFx (int rang) noexcept { return 1 << std::clamp (rang, 0, nbMonteesFx - 1); }
inline int numeroDeCourbeFx (int rang) noexcept
{
    constexpr int numeros[nbCourbesFx] { 0, 74, 1, 71 }; // pas 7 ni 11 : a 0 hors des montees, ils feraient taire les FX
    return numeros[std::clamp (rang, 0, nbCourbesFx - 1)];
}
// Etape AO (regles contrechant-*) : les reglages du contrechant, rangs des menus = valeurs du moteur
// (compost::JeuContrechant, PlaceContrechant). Contraire : 0 a 100 %.
constexpr int nbJeuxContrechant = 3, jeuContrechantDefaut = 1, nbPlacesContrechant = 2, contraireContrechantDefaut = 60;
// Etape AN (regles nappe-*) : les reglages de la nappe, rangs des menus = valeurs du moteur (compost::OuvertureNappe,
// MotifNappe, PlaceNappe). Voix : 3 a 6.
constexpr int voixNappeDefaut = 4, nbOuverturesNappe = 3, ouvertureNappeDefaut = 1, nbMotifsNappe = 3, nbPlacesNappe = 2;
// Les patrons proposes (savoir/batterie/patrons.json, sans les remplissages), dans un ordre fige : le rang est la valeur
// du reglage "batterie_patron". Un patron ajoute a la base s'ajoute en fin de liste.
extern const char* const patronsDuPlugin[];
extern const int nbPatrons;
constexpr int numeroPhraseMax = 255; // phrases ecrites : la course du reglage, figee (l'automation la normalise)
/** L'identifiant de la phrase ecrite de ce numero pour ce role ("basse"...), vide : aucune, le jeu calcule joue. */
std::string phraseDuRole (const compost::Base&, int numero, const char* role);
extern const char* const nomsPatrons[]; // noms courts, dans l'ordre de patronsDuPlugin (le reglage et le menu)
constexpr int patronDefaut = 4; // batterie-rock-simple : kick 1 et 3, caisse claire 2 et 4, charley en croches
// "Basse et kick" (regles batterie-basse-*) : Libre d'abord, pour qu'un Set d'avant la batterie sonne pareil (un jeu de
// basse choisi garde la main, regle batterie-basse-defaut, question 11 de PALIER-4.md).
constexpr int basseKickLibre = 0, basseKickSuit = 1, basseKickEvite = 2, nbBasseKick = 3;
constexpr int nbRemplissages = 4; // compost::Remplissage : aucun, toutes les 4 mesures, toutes les 8, fin du cycle
// Ordre d'affichage du menu des patrons : par style (intitule), du plus simple au plus dense (compost::patronsDuStyle).
// Affichage seulement : la valeur du reglage reste le rang dans patronsDuPlugin.
std::vector<EntreeMotifs> ordreDesPatrons (const compost::Base&);
// Echelle du curseur de patron (etape WB) : tous les patrons du plus simple au plus dense (regle batterie-densite :
// attaques par mesure), styles confondus ; a egalite, l'ordre du menu. Rangs dans patronsDuPlugin.
std::vector<int> echelleDesPatrons (const compost::Base&);
constexpr int nbJeuxBasse = 27;      // suivre le motif (0.1), puis compost::JeuBasse tenue a deuxDoubles (meme rang ; etape AG : 16 a 25)
// Etape YB : le menu des jeux de basse par familles, et l'echelle du curseur (du plus simple au plus dense : attaques
// par mesure de 4 temps, puis l'ordre du menu). Rangs = valeurs du reglage "basse_jeu". Hors temps reel.
std::vector<EntreeMotifs> ordreDesJeuxBasse();
std::vector<int> echelleDesJeuxBasse();
// Etape YB : vitesse de la batterie (reglage "batterie_vitesse") : /4, /2, x1, x2, x4 ; facteur 2^(rang - 2).
constexpr int nbVitessesBatterie = 5, vitesseBatterieDefaut = 2;
// Etape AG : la force des fantomes par defaut, en centiemes de la force d'une attaque (35 : 30, celle des patrons).
constexpr int fantomesDefaut = 35;
// Etape AE (reglage "energie_partie", par partie de la forme) : Auto (le profil de la partie), Sans (pas de courbe de
// tension : le calcul d'avant), puis cinq energies de Nue a Pleine.
constexpr int nbEnergies = 7, energieAuto = 0, energieSans = 1;
// L'energie voulue d'un reglage : -1 pour Auto (celle du profil de la partie).
inline double energieDuReglage (int rang) noexcept
{
    constexpr double valeurs[] { -1.0, -1.0, 0.15, 0.35, 0.5, 0.7, 0.9 };
    return valeurs[std::clamp (rang, 0, nbEnergies - 1)];
}
// Etape AI (reglages "tonalite_partie" et "passage_partie", par partie de la forme ; regles modulation-*) : Reglee (la
// Tonique et le Mode de la partie, comme avant), Ton principal (celui de la premiere partie de la forme), puis les tons
// voisins (compost::TonVoisin dominante a ton, meme ordre). Passage : Pivot, Dominante secondaire, Directe.
constexpr int nbTonalites = 10, tonaliteReglee = 0, tonalitePrincipale = 1;
constexpr int nbPassages = 3;
// La tonique et le mode (rang dans modesDuPlugin) d'une partie depuis le ton principal ; faux pour Reglee, ou si le
// ton ne se calcule pas (mode a tierce ni majeure ni mineure, relatif hors des modes du plugin). Sans allocation apres
// le premier appel (table calculee une fois, hors du fil audio).
bool tonaliteDeLaPartie (int toniquePrincipale, int gammePrincipale, int tonalite, int& tonique, int& gamme) noexcept;
constexpr int nbApproches = 6;       // selon le jeu, puis compost::Approche aucune a corpus
constexpr int nbOrdresArpege = 10;   // compost::OrdreArpege, dans son ordre
constexpr int nbRedemarrages = 4;    // compost::Redemarrage, dans son ordre
extern const char* const vitessesArpege[]; // "1/4", "1/4.", "1/4t", "1/8" ... (noms de la recette)
extern const int nbVitessesArpege;
constexpr int vitesseArpegeDefaut = 6;     // 1/16 (moteur : ReglagesArpege)
// Melodie (etape P) : bornes et defauts du moteur (compost::ReglagesMelodie, regles melodie-*).
// Etape ZM : le reglage "melodie_densite" va du plus lent au plus rapide, Rondes, Blanches, Noires, Croches (densiteDuReglage
// donne la valeur du moteur). Un etat d'avant (version 8 et moins) est converti (+1 : Blanches reste Blanches).
constexpr int nbDensitesMelodie = 4;
constexpr int densiteMelodieDefaut = 3;    // croches (le defaut du moteur)
constexpr int densiteMelodieNeuve = 0;     // rondes (retour 15 de Fx du 04/12)
compost::DensiteMelodie densiteDuReglage (int rang) noexcept;
// Etape ZM : forme rythmique de la phrase (compost::FormePhrase, meme ordre), notes de passage, silences, liees, glide.
constexpr int nbFormesPhrase = 7;
constexpr int ambitusMelodieMin = 11, ambitusMelodieMax = 19, ambitusMelodieDefaut = 12; // demi-tons
// Etape AC (chaine 6) : la fenetre de la melodie se place au-dessus des accords, sur la tonique ou la dominante (regle
// melodie-registre) ; elle n'a plus de notes fixes. L'etendue se dit en intervalle, de 11 a 19 demi-tons (UTF-8).
inline const char* nomEtendueMelodie (int demiTons) noexcept
{
    static const char* const noms[] = { "Septi\xc3\xa8me majeure", "Octave", "Neuvi\xc3\xa8me mineure", "Neuvi\xc3\xa8me",
                                        "Dixi\xc3\xa8me mineure", "Dixi\xc3\xa8me", "Onzi\xc3\xa8me", "Onzi\xc3\xa8me augment\xc3\xa9" "e",
                                        "Douzi\xc3\xa8me" };
    return noms[demiTons < ambitusMelodieMin ? 0 : demiTons > ambitusMelodieMax ? ambitusMelodieMax - ambitusMelodieMin
                                                                                 : demiTons - ambitusMelodieMin];
}
constexpr int phraseMelodieMin = 1, phraseMelodieMax = 16, phraseMelodieDefaut = 4;      // mesures
constexpr int ornementsMelodieDefaut = 20; // en centiemes
// Etape WB (CHAINE-5.md, retours 12, 13 et 15 de Fx du 04/12) : les reglages d'une instance neuve du plugin, a part des
// defauts du moteur ci-dessus (que gardent la recette, la ligne de commande et la structure Reglages). Un etat 0.1.x
// porte ses valeurs : il sonne pareil.
constexpr int vitesseArpegeNeuve = 0;                    // 1/4
constexpr int gateArpegeNeuf = 10;                       // en centiemes du pas
constexpr int ambitusMelodieNeuf = ambitusMelodieMin;    // au plus bas
constexpr int ornementsMelodieNeufs = 0;                 // en centiemes

struct Reglages
{
    int tonique = 9;        // classe de hauteur, do = 0
    int gamme = 5;          // rang dans modesDuPlugin (eolien)
    int style = 1;          // rang dans stylesDuPlugin (rock-pop-folk) : muet, sauf avec styleAncien
    Poids poids = poidsDefaut; // ponderation des styles (stylesPeses), en centiemes
    bool styleAncien = false;  // le modele du profil "style", sans ponderation : le calcul d'un etat d'avant le rang
    int surprise = 50;      // en centiemes, de 0 a 100 : muet depuis le rang (sert aux etats d'avant, Choix::heritage)
    int graine = 0;         // de 0 a 9999 : 0, la progression visee par le rang ; sinon une voisine tiree (Nouvelle)
    int rang = rangDefaut;  // de 0 (la plus commune) a rangEchelle (le bout Rare)
    int accords = 4;        // longueur du cycle, de 2 a 8
    int sons = 3;           // 3 (triades) ou 4 (quatre sons)
    int accordsParMesure = 1; // 2 : une demi-mesure par accord (reglage "duree_accord")
    // Etape AD (reglage "rythme_harmonique") : 0 comme le style (reprises d'accord mesurees, aucune hors pop rock),
    // 1 un accord nouveau par case (comme avant), 2 accelere vers la cadence (reprises en debut de phrase).
    int rythmeHarmonique = 0;
    int mesuresParAccord = 1; // 2 ou 4 (etape Y) : deux ou quatre mesures par accord (avec accordsParMesure = 1)
    int motif = 0;            // rang dans motifsDuPlugin (0 : plaque)
    int gateAccords = 100;    // etape Y : part de la duree de chaque frappe du motif d'accords, en centiemes (10 a 100)
    ParCase parCase;          // etape Y : duree et motif propres a chaque case du cycle
    Retouches retouches;      // etape BE : lignes retouchees dans Live (vides : comme avant)
    bool fusion = false;    // texture : voix independantes ou fusion
    CasesSaisies cases {};  // case i du cycle : imposee (chiffrage) ou libre (vide) ; au-dela de "accords", gardees
    Choix choix;            // la progression choisie (accords), si elle vaut encore

    // Roles (etape N). Ne changent ni la recette des accords ni la liste : seulement les lignes de la table.
    int basseJeu = 0;          // 0 : suivre le motif (la basse du 0.1) ; 1 a 15 : compost::JeuBasse tenue a shuffle
    int basseApproche = 0;     // 0 : selon le jeu ; 1 a 5 : aucune, diatonique, quinte, chromatique, corpus
    int arpegeOrdre = 0;       // compost::OrdreArpege
    int arpegeVitesse = vitesseArpegeDefaut; // rang dans vitessesArpege
    int arpegeOctaves = 1;     // 1 a 4
    int arpegeGate = 80;       // en centiemes du pas, de 10 a 200
    int arpegeRedemarrage = 0; // compost::Redemarrage
    // Melodie (etape P), sur la grille de la mesure de l'hote.
    int melodieDensite = densiteMelodieDefaut;     // compost::DensiteMelodie
    int melodieAmbitus = ambitusMelodieDefaut;     // demi-tons
    int melodiePhrase = phraseMelodieDefaut;       // mesures
    int melodieOrnements = ornementsMelodieDefaut; // centiemes : chance d'une appoggiature ou d'un retard
    // Etape ZM (retour 15 de Fx du 04/12). Les valeurs par defaut redonnent la melodie d'avant (structure, recette) ;
    // une instance neuve a les notes liees (parametres du plugin).
    int melodieForme = 0;       // compost::FormePhrase
    int melodiePassage = 0;     // centiemes : chance qu'une tierce ou une quarte se remplisse de notes de passage
    int melodieSilences = 0;    // centiemes : chance qu'une note d'au moins un temps ne dure que sa moitie
    bool melodieLiees = false;  // deux memes notes qui se suivent liees
    bool melodieGlide = false;  // notes differentes qui se chevauchent un peu (portamento d'un synthe mono)
    // Batterie (etape V) : toujours calculee (un pupitre Batterie peut la jouer), elle ne change la basse qu'en Suit ou Evite.
    int batteriePatron = patronDefaut;          // rang dans patronsDuPlugin
    int batterieBasseKick = basseKickLibre;     // basseKick...
    int batterieRemplissage = 0;                // compost::Remplissage
    int batterieVitesse = vitesseBatterieDefaut; // etape YB : rang dans /4, /2, x1, x2, x4
    double mesureNoires = 4.0; // mesure de l'hote en noires : les lignes se calculent sur sa grille
    int mesureNum = 4, mesureDen = 4; // etape AL : la signature de l'hote (3/4 et 6/8 ont la meme duree)
    // Etape AE : l'energie de la partie (energieAuto, energieSans, 2 a 6 : Nue a Pleine) et la partie de la forme que
    // joue l'emplacement (rang dans compost::partiesConnues, 0 : boucle). Sans : ni courbe ni profil (comme avant).
    int energie = energieAuto;
    int partie = 0;
    // Etape AF (question 5 du 05/12, reponse b) : ornements d'accords, le type (compost::TypeOrnement : appoggiature,
    // note ajoutee, anticipation, les trois) et la quantite en centiemes (0 : aucun, le son d'avant).
    int ornementType = 0;
    int ornements = 0;
    // Etape AG (questions 6 b et 25 a du 05/12 ; regles rythme-ternaire, batterie-fantomes, batterie-ouverture) : toute la
    // piste en ternaire ; swing, force des fantomes et ouverture du charley de la batterie, en centiemes. Les valeurs par
    // defaut redonnent la table d'avant.
    bool ternaire = false;
    int accordage = 0; // etape BH : rang dans accordagesDuPlugin (0 : tempere)
    int batterieSwing = 0;
    int batterieFantomes = fantomesDefaut;
    int batterieOuverture = 0;
    // Etape AH (regles groove-gabarits, accents-grille-commune, melodie-caisse-claire) : le groove de toute la piste
    // (rang de compost::Groove, 0 : aucun) ; les accords sur les accents de la batterie (faux : leur motif) ; la grille
    // de la melodie (rang de compost::AccentsMelodie, 0 : libre). Les valeurs par defaut redonnent la table d'avant.
    int groove = 0;
    bool accordsAccents = false;
    int melodieAccents = 0;
    // Etape AI : la tonalite de la partie (tonaliteReglee... : rang du reglage) et son passage (0 pivot, 1 dominante,
    // 2 directe) ; le ton principal (tonique, rang de gamme ; -1 : inconnu). Quand la tonalite est un ton voisin,
    // "tonique" et "gamme" ci-dessus sont deja ceux de la partie (appliquerTonalite) et la recette dit d'ou elle vient.
    int tonalite = tonaliteReglee;
    int passage = 0;
    int toniquePrincipale = -1, gammePrincipale = -1;
    // Etape AN : la nappe (toujours calculee : un pupitre Nappe ou "Tous les roles" la joue).
    int nappeVoix = voixNappeDefaut;
    int nappeOuverture = ouvertureNappeDefaut; // serree, ouverte, large
    int nappeMotif = 0;                        // tenue, par accord, par mesure
    int nappePlace = 0;                        // autour, dessus
    // Etape AO : le contrechant (toujours calcule, avec la melodie : un pupitre Contrechant ou "Tous les roles" le joue).
    int contrechantJeu = jeuContrechantDefaut;   // longues, complementaire, reponse
    int contrechantPlace = 0;                    // dessous, dessus
    int contrechantContraire = contraireContrechantDefaut;
    // Etape CF : les FX (toujours calcules : un pupitre FX ou "Tous les roles" les joue), et la partie qui vient avant
    // et apres celle-ci dans la suite de la forme (rangs dans compost::partiesConnues ; -1 : aucune).
    int fxJeu = jeuFxDefaut;       // discret, transitions, plein
    int fxMontee = monteeFxDefaut; // 1, 2, 4, 8 mesures
    int fxCourbe = courbeFxDefaut; // aucune, CC 74, 1, 11, 7, 71
    // Etape DB (regles fx-echo, fx-coupure, fx-descente, fx-balayage) : quatre options, 0 coupe (defaut), 1 allume.
    int fxEcho = 0, fxCoupure = 0, fxDescente = 0, fxBalayage = 0;
    // 0.10.0 : fxBalayage vaut 0 (coupe), 1 (toutes les 8 mesures) ou 2 (toutes les 16) ; fxEnBoucle : la partie tourne sur
    // elle-meme (Enchainer coupe), un FX discret revient alors a cette periode, sans impact (relanceFx).
    bool fxEnBoucle = false;
    int partiePrecedente = -1, partieSuivante = -1;
    // Lien avec Humus : le numero du jeu de sons de chaque role (20 + numero du preset principal ; 0 : aucun). Ne
    // change aucune note : la table le transporte jusqu'aux pupitres.
    std::array<std::uint8_t, nbRoles> jeuxSons {};
    std::array<std::uint8_t, nbRoles> variantesSons {}; // la variante du son (CC 118) ; 0 ou 1 : celui d'origine
    // Variantes par genre : le numero stable d'une phrase ecrite (savoir/motifs/phrases.json) qui remplace le jeu calcule
    // de la voix. 0 : le jeu. Une phrase inconnue, d'un autre role, ou hors d'une mesure a 4 temps : le jeu aussi.
    int phraseBasse = 0, phraseArpege = 0, phraseMelodie = 0, phraseContrechant = 0;
    bool operator== (const Reglages&) const = default;

    bool imposee (int i) const noexcept { return i >= 0 && i < accordsMax && cases[static_cast<size_t> (i)][0] != 0; }
    // Etape Y : la duree d'un accord du reglage, et celle de la case i du cycle, en demi-mesures.
    int demiMesures() const noexcept { return accordsParMesure == 2 ? 1 : 2 * mesuresParAccord; }
    int demiMesuresCase (int i) const noexcept
    {
        const int d = i >= 0 && i < accordsMax ? demiMesuresDe (parCase.duree[static_cast<size_t> (i)]) : 0;
        return d > 0 ? d : demiMesures();
    }
    std::string chiffrage (int i) const; // vide si la case est libre
};

// Etape AI : met dans r.tonique et r.gamme le ton de la partie (tonalite autre que Reglee, ton principal connu).
void appliquerTonalite (Reglages& r) noexcept;
// La partie module : un ton voisin, et un ton different du ton principal (la recette porte alors "modulation").
bool partieModule (const Reglages& r) noexcept;

// Ecrit "texte" dans une case (tronque a chiffrageMax - 1 octets, jamais au milieu d'un caractere UTF-8). Un caractere
// de controle laisse la case libre.
void saisir (CaseSaisie&, const std::string& texte) noexcept;

// Une frappe du motif dans la table (compost::Frappe en taille fixe) : dates en fraction de la longueur du motif.
struct FrappeTable
{
    double debut = 0.0, fin = 0.0;
    std::uint32_t voix = 0; // masque, bit 0 = basse
    int force = 85; // compost::forceAttaque (litteral : GCC 13 refuse sinon "Table t = {}")
};
static_assert (compost::forceAttaque == 85);
constexpr int frappesMax = 64;

// Etape Y : un motif propre a une ou plusieurs cases (ParCase::motif), de la meme forme que celui de la table.
struct MotifCase
{
    int motif = 0;            // rang dans motifsDuPlugin
    int nbFrappes = 0;
    FrappeTable frappes[frappesMax] {};
    double noiresMotif = 0.0; // 0 : le motif dure l'accord
    bool basseTenue = false;
};

// Une note d'une ligne (basse, arpege, melodie) dans la table : dates en cases depuis le debut du cycle (1,5 = au milieu de la
// deuxieme case) ; la lecture les multiplie par la duree d'une case de l'hote.
// Serree (8 octets) : la table est copiee sur la pile des fils (1 Mo par defaut sous Windows, 512 Ko pour un fil
// secondaire sur Mac). En float, une date en cases (16 au plus) garde mieux que le millionieme de case.
struct NoteLigne
{
    float debut = 0.0f, fin = 0.0f;
    std::uint8_t hauteur = 0;
    std::uint8_t force = 85;
    // Orthographe (etape P, melodie seulement, pour la portee) : lettre 0 = do ... 6 = si, -1 si inconnue ; alteration
    // -2 a +2. L'octave se deduit de la hauteur. Tient dans le bourrage : la note reste sur 12 octets.
    std::int8_t lettre = -1;
    std::int8_t alteration = 0;
};
static_assert (sizeof (NoteLigne) <= 12);
// Au plus par ligne : un arpege au 1/32 en triolets sur 16 mesures de 4/4 fait 768 notes. Au-dela, la composition est
// refusee avec un message (garde de cout), jamais tronquee en silence.
constexpr int notesLigneMax = 1024;
// Etape AO : le contrechant attaque au plus une fois par temps (32 mesures de 4/4 : 128) ; 512 laisse de la marge sans
// grossir la table copiee sur la pile.
constexpr int notesContrechantMax = 512;
// Etape CF : les FX d'un cycle (une partie) : 30 coups de roulement par noire de mesure sur 8 mesures (12/8 etire : 480 au
// plus) et une dizaine de frappes.
// Etape DB : le balayage pose deux rampes par tranche de 8 mesures ; un cycle fait 32 mesures au plus (8 accords de 4
// mesures) : 8 rampes, plus la montee, la retombee et le passage egal (mesure : 10 au plus, recettes/ecoute/mesures-db.md).
constexpr int notesFxMax = 512, rampesFxMax = 16;
// Une rampe de la courbe des FX (compost::RampeFx), dates en cases comme les lignes.
struct RampeTable
{
    float debut = 0.0f, fin = 0.0f, de = 0.0f, a = 0.0f;
};
// Batterie (etape YB) : la vitesse x4 quadruple les frappes ; le plus long cycle (8 accords de 4 mesures, 32 mesures) du
// patron le plus dense (bossa, 108 frappes par mesure a x4 : 3 456) tient.
constexpr int notesBatterieMax = 4096;

// Etape AM (regle melodie-forme-lettres) : un repere de la forme de la melodie, pour la portee : ou commence une phrase
// (A, ou A' pour la seconde d'une paire) et ou commence une part de sa forme (a, b, c). Dates en cases, comme les notes.
struct RepereTable
{
    float debut = 0.0f;
    char lettre = 0;          // 'a', 'b', 'c' ; 0 : pas de part
    std::uint8_t phrase = 0;  // 0 : pas un debut de phrase ; 1 : A ; 2 : A'
    std::uint8_t mesures = 0; // jusqu'au repere suivant
};
constexpr int reperesMax = 128; // un par mesure du plus long cycle (8 accords de 4 mesures : 32), et de la marge

// Etape AJ (regles critique-piece, critique-voyants) : une remarque du critique, en taille fixe, pour les voyants de la
// partition. "role" : partieAccords, partieBasse ou partieMelodie ; "kase" : case de la table ; "voix" : voix de la
// realisation en cause (-1 : aucune) ; "erreur" : faux pour un avertissement. La regle nomme la notice de la base (niveau,
// source), que l'interface lit au survol ; le texte dit ce qui est constate (tronque proprement s'il est trop long).
constexpr int remarquesMax = 48, regleMax = 40, texteRemarqueMax = 160;
struct RemarqueTable
{
    std::int8_t role = 1; // partieAccords (litteral : GCC 13 refuse sinon "t = {}")
    std::int8_t kase = 0;
    std::int8_t voix = -1;
    bool erreur = false;
    char regle[regleMax] {};
    char texte[texteRemarqueMax] {};
};

// Table publiee aux pupitres : de taille fixe, copiable par memcpy.
struct Table
{
    int cases = 0;            // 0 : aucune table encore
    int accordsParMesure = 1;
    int mesuresParAccord = 1; // une case dure mesure x mesuresParAccord / accordsParMesure (1, 2 ou 4)

    // Le motif de jeu d'accords (compost::MotifCompile en taille fixe). Aucune frappe : le plaque (table d'avant 0.0.7).
    int motif = 0;            // rang dans motifsDuPlugin
    int nbFrappes = 0;
    FrappeTable frappes[frappesMax] {};
    double noiresMotif = 0.0; // 0 : le motif dure l'accord (la case, ou les cases de l'accord a l'etape Y)
    bool basseTenue = false;
    // Etape Y (duree et motif par case). Une case de la table = une unite de temps ; un accord en occupe "longueur" (1 a
    // l'unite), "suite" = rang de la case dans son accord (0 : l'accord commence), "caseDe" = sa case du cycle (saisie),
    // "motifDe" = 0 : le motif ci-dessus, k : autres[k - 1]. Tout a 0 : une case par accord, le motif de la table (une
    // table d'avant l'etape Y). Le motif d'un accord se lit depuis son debut, sur toute sa duree.
    bool decoupee = false;    // des accords durent plusieurs cases (sinon caseDe = case % accords)
    std::int8_t suite[casesMax] {};
    std::int8_t longueur[casesMax] {};
    std::int8_t caseDe[casesMax] {};
    std::int8_t motifDe[casesMax] {};
    int nbAutres = 0;
    MotifCase autres[accordsMax] {};
    int gateAccords = 100;    // centiemes, deja applique aux frappes (pour l'affichage)
    int hauteurs[casesMax][voixTable] {};   // MIDI, de la basse vers le haut
    // Etape AE : velocite des accords de chaque case, en centiemes de la velocite du role (la courbe de tension) ; 0 : 100.
    std::uint8_t nuance[casesMax] {};
    // Etape BG (OSC) : par case, la fonction de l'accord (theorie de fonctions du style, sinon celle de Quinn : "T", "S",
    // "D", "Tx" ; vide si aucune ou systeme sans fonctions) et sa tension sur la courbe de la piece, en centiemes (0 a
    // 100, calculee meme quand la tension ne pilote pas les velocites).
    char fonctions[casesMax][fonctionMax] {};
    // Etape BH (regle accordage-micro) : l'accordage de la table et l'ecart de chaque classe de hauteur, en cents, dans
    // le ton de la partie (compost::ecartsDuTon). accordage = 0 : tempere, tout a 0. Les pupitres le recoivent avec la
    // table : tout l'ensemble joue le meme accordage, celui du chef.
    int accordage = 0;
    float ecarts[classesAccordage] {};
    std::uint8_t tension[casesMax] {};
    // Etape AF : ornements d'accords. Par case, les voix des accords que les frappes du motif ne jouent pas (bit v = voix
    // v : la voix du haut d'un accord ornemente) ; la ligne "ornements" les joue a leur place, ornement compris, avec les
    // notes ajoutees. Dates en cases comme les autres lignes, force du motif (la nuance de la case s'y applique a la
    // lecture). Tout a 0 : pas d'ornement.
    std::uint8_t sansVoix[casesMax] {};
    int nbOrnements = 0;
    NoteLigne ornements[notesLigneMax] {};
    char chiffrages[casesMax][chiffrageMax] {};
    int tonique = -1, gamme = -1; // reglages du chef qui l'a composee (nom du clip), -1 si inconnus
    int accords = 0;              // longueur du cycle de ces reglages : case k de la table = case k % accords du cycle
    std::uint32_t numero = 0; // monte a chaque publication
    // Etape Z : par case de la table, les voix dont la note est imposee (bit v = voix v) et realisee telle quelle.
    std::uint8_t imposees[casesMax] {};

    // Orthographe pour la portee de l'interface (compost::orthographier, regle export-orthographe) : par case et par
    // voix, lettre (0 = do ... 6 = si), alteration (-2 a +2), octave (4 = celle du do central) ; armature en quintes.
    // "orthographiee" faux : pas d'orthographe (systeme autre que sept noms en douze pas, ou note hors de l'accord) ;
    // l'interface montre alors les chiffrages sans portee.
    bool orthographiee = false;
    int quintes = 0;
    signed char lettres[casesMax][voixTable] {};
    signed char alterations[casesMax][voixTable] {};
    signed char octaves[casesMax][voixTable] {};

    // Lignes des roles (etape N, PALIER-3.md 4.5) : calculees sur le fil du chef par le moteur (compost::ligneDeBasse,
    // compost::arpeger), sur un cycle, dates en cases (calculees pour une mesure de mesureLignes noires), triees par
    // debut. Le fil audio ne fait que les lire. nbBasse = 0 : la basse du 0.1 (voix 0 et motif).
    int nbBasse = 0, nbArpege = 0;
    NoteLigne basse[notesLigneMax] {};
    NoteLigne arpege[notesLigneMax] {};
    // Melodie (etape P) : compost::composerMelodie, memes dates en cases, notes orthographiees (lettre, alteration).
    int nbMelodie = 0;
    NoteLigne melodie[notesLigneMax] {};
    // Etape AM : les reperes de la forme de la melodie (compost::reperesForme), tries par debut.
    int nbReperes = 0;
    RepereTable reperes[reperesMax] {};
    // Batterie (etape V) : compost::jouerBatterie, hauteur = numero General MIDI de l'instrument, memes dates en cases.
    int nbBatterie = 0;
    NoteLigne batterie[notesBatterieMax] {}; // etape YB : notesBatterieMax
    // Etape AN : la nappe (compost::composerNappe), polyphonique, memes dates en cases.
    int nbNappe = 0;
    NoteLigne nappe[notesLigneMax] {};
    // Etape AO : le contrechant (compost::composerContrechant), monophonique, memes dates en cases.
    int nbContrechant = 0;
    NoteLigne contrechant[notesContrechantMax] {};
    // Etape CF : les FX (compost::composerFx), frappes 36 a 41, memes dates en cases ; la courbe et son CC (0 : aucun).
    int nbFx = 0;
    int partieFormeFx = -1; // la partie de la forme (rang dans compost::partiesConnues) : ses frappes d'entree ne jouent qu'une fois
    NoteLigne fx[notesFxMax] {};
    int nbRampesFx = 0;
    RampeTable rampesFx[rampesFxMax] {};
    int ccFx = 0;
    // 0.10.0 : la relance des FX d'une partie en boucle. Sa frappe est dans "fx" (hauteur relanceFxNote, la seule de cette
    // hauteur), mais ne joue qu'au dernier de chaque groupe de relanceFxTours tours du cycle ; sa courbe est a part. 0 : aucune.
    int relanceFxTours = 0, relanceFxNote = 0;
    int nbRampesRelance = 0;
    RampeTable rampesRelance[2] {};
    std::array<std::uint8_t, nbRoles> jeuxSons {}; // lien avec Humus, voir Reglages::jeuxSons
    std::array<std::uint8_t, nbRoles> variantesSons {};
    bool basseEcrite = false; // la basse joue une phrase ecrite : ni calee sur le kick, ni liee d'une case a l'autre
    // Etape DB (regle fx-coupure) : la mesure coupee du cycle, en cases comme les lignes (fin <= debut : aucune). Les
    // lignes des roles tons sont deja coupees dans la table (couperTable) ; les accords, que le motif rythme a la lecture,
    // le sont par le fil audio (PluginProcessor::frapper) et par notesDuRole (clip, portee).
    float coupureDebut = 0.0f, coupureFin = 0.0f;
    char alerteBatterie[128] {}; // batterie refusee (aucun patron dans la mesure de l'hote) : vide sinon
    char infoBatterie[128] {};   // etape AL : le patron joue a la place de celui choisi (autre mesure) ; vide sinon
    double mesureLignes = 4.0;
    int mesureNum = 4, mesureDen = 4; // etape AL : la signature de l'hote pour laquelle la table est calculee
    char alerte[128] {}; // une ligne refusee (vide sinon) : elle se tait, les accords jouent, l'interface le dit
    // Etape X (forme enchainee) : composee pour la partie suivante de la forme. Le fil audio (chef et pupitres) la prend
    // au retour du cycle de la table jouee, quel que soit le redemarrage : chaque partie joue son cycle entier.
    bool auCycle = false;
    // Etape AJ : les remarques du critique (accords, puis basse, puis melodie ; au plus remarquesMax, les suivantes sont
    // comptees dans "remarquesEnTrop" sans etre gardees).
    int nbRemarques = 0, remarquesEnTrop = 0;
    RemarqueTable remarques[remarquesMax] {};
};
static_assert (std::is_trivially_copyable_v<Table>);
static_assert (sizeof (Table) < 160 * 1024, "la table est copiee sur la pile des fils");

// Etape Y : lecture bornee des champs par case de la table (une table abimee ne fait rien de faux).
inline int longueurDe (const Table& t, int k) noexcept
{
    return k >= 0 && k < casesMax && t.decoupee ? std::clamp (static_cast<int> (t.longueur[k]), 1, casesMax) : 1;
}
inline int suiteDe (const Table& t, int k) noexcept
{
    return k >= 0 && k < casesMax && t.decoupee ? std::clamp (static_cast<int> (t.suite[k]), 0, longueurDe (t, k) - 1) : 0;
}
inline int caseDuCycle (const Table& t, int k) noexcept
{
    const int accords = std::clamp (t.accords > 0 ? t.accords : t.cases, 1, accordsMax);
    if (k < 0)
        return 0;
    if (t.decoupee && k < casesMax)
        return std::clamp (static_cast<int> (t.caseDe[k]), 0, accords - 1);
    return k % accords;
}
// Le motif de la case k : frappes, nombre, longueur en noires (0 : l'accord), basse tenue.
struct MotifVu
{
    const FrappeTable* frappes = nullptr;
    int n = 0;
    double noires = 0.0;
    bool basseTenue = false;
};
inline MotifVu motifDeCase (const Table& t, int k) noexcept
{
    const int j = k >= 0 && k < casesMax ? static_cast<int> (t.motifDe[k]) : 0;
    if (j >= 1 && j <= std::min (t.nbAutres, accordsMax))
    {
        const auto& m = t.autres[j - 1];
        return { m.frappes, std::clamp (m.nbFrappes, 0, frappesMax), m.noiresMotif >= 1.0e-3 ? m.noiresMotif : 0.0, m.basseTenue };
    }
    return { t.frappes, std::clamp (t.nbFrappes, 0, frappesMax), t.noiresMotif >= 1.0e-3 ? t.noiresMotif : 0.0, t.basseTenue };
}
// La ligne d'une partie (partieBasse, partieArpege, partieMelodie, partieBatterie) et son nombre de notes (borne a notesLigneMax) ;
// nullptr et 0 pour les accords.
// 0.10.0 : la relance des FX joue-t-elle au tour "tour" du cycle (compte depuis l'origine des cases) ? Au dernier de chaque groupe.
inline bool tourDeRelanceFx (int tours, std::int64_t tour) noexcept
{
    return tours > 0 && ((tour % tours) + tours) % tours == tours - 1;
}
// Une frappe de la ligne des FX qui se tait a ce tour.
inline bool relanceFxMuette (const Table& t, int hauteur, std::int64_t tour) noexcept
{
    return t.relanceFxTours > 0 && hauteur == t.relanceFxNote && ! tourDeRelanceFx (t.relanceFxTours, tour);
}

inline const NoteLigne* ligneDe (const Table& t, int partie, int& n) noexcept
{
    const NoteLigne* l = partie == partieBasse ? t.basse
                         : partie == partieArpege ? t.arpege
                         : partie == partieMelodie ? t.melodie
                         : partie == partieBatterie ? t.batterie
                         : partie == partieNappe ? t.nappe
                         : partie == partieContrechant ? t.contrechant
                         : partie == partieFx ? t.fx
                         : partie == partieOrnements ? t.ornements : nullptr;
    const int nb = partie == partieBasse ? t.nbBasse
                   : partie == partieArpege ? t.nbArpege
                   : partie == partieMelodie ? t.nbMelodie
                   : partie == partieBatterie ? t.nbBatterie
                   : partie == partieNappe ? t.nbNappe
                   : partie == partieContrechant ? t.nbContrechant
                   : partie == partieFx ? t.nbFx
                   : partie == partieOrnements ? t.nbOrnements : 0;
    const int max = partie == partieBatterie ? notesBatterieMax
                    : (partie == partieContrechant ? notesContrechantMax : (partie == partieFx ? notesFxMax : notesLigneMax));
    n = l == nullptr ? 0 : (nb < 0 ? 0 : (nb > max ? max : nb));
    return l;
}
// Etape DB (regle fx-coupure) : la table a une mesure coupee.
inline bool aCoupure (const Table& t) noexcept
{
    return std::isfinite (t.coupureDebut) && std::isfinite (t.coupureFin) && t.coupureFin > t.coupureDebut + 1.0e-6f && t.coupureDebut >= 0.0f;
}
// Pose la coupure [debut, fin) (en cases) dans la table et coupe ses lignes de roles tons (basse, arpege, melodie, nappe,
// contrechant, ornements) : une note attaquee dans la coupure tombe, une note qui y deborde s'arrete a son debut. La
// batterie et les FX restent. Sans allocation.
void couperTable (Table&, float debut, float fin) noexcept;
// Les notes d'une ligne de la table ("partie" : partieBasse, partieArpege ou partieMelodie), "cycles" tours, dates en noires depuis le
// debut (clip et tests). Vide si la table n'a pas cette ligne.
std::vector<compost::NoteRythmee> notesDeLigne (const Table&, int partie, double mesureNoires, int cycles = 1);

// Copie le motif de rang "motif" dans la table. Faux si le motif manque a la base ou ne tient pas (la table n'est alors
// pas publiee).
bool ecrireMotif (const compost::Base&, int motif, Table&, std::string& erreur);
// Bornes remises (longueur, dates des frappes) ; une table sans frappe recoit celle du plaque (une frappe, tout
// l'accord). Sans allocation : aussi sur le fil audio.
void completerMotif (Table&) noexcept;
// Le motif de la table, pour compost::rythmer (fil de l'interface et tests).
compost::MotifCompile motifDe (const Table&);
// Etape AL (regle batterie-mesures) : les temps de la grille de composition d'une mesure de l'hote (compost::tempsDeGrille :
// 6/8 en deux noires pointees, 12/8 en quatre, 7/8 en quatre temps etires, x/4 jusqu'a 5 temps) ; une autre mesure :
// sa duree arrondie a la noire, comme avant l'etape AL.
int tempsGrilleHote (double mesureNoires, int num, int den) noexcept;
// Vrai si la grille de la table n'est pas en noires reelles (6/8, 12/8, 7/8) : pas de swing ni de groove.
bool grilleEtiree (const Table&) noexcept;
/** La mesure de l'hote porte une phrase ecrite : quatre vrais temps (4/4, 2/2). Ailleurs, et dans une mesure etiree sur
    quatre (7/8, 12/8), toutes les voix jouent leur jeu calcule, quelle que soit la duree des accords. */
bool mesureAQuatreTemps (const Reglages&) noexcept;

// Longueur d'une case de la table en noires, pour une mesure de "mesureNoires" noires.
double noiresParCase (const Table&, double mesureNoires) noexcept;
// Les notes d'un role (masque de voix de la table) sur "cycles" tours du cycle, comme la lecture les joue : motif de la
// table, notes communes tenues ou rejouees (regle motif-notes-communes). Dates en noires depuis le debut du cycle.
std::vector<compost::NoteRythmee> notesDuRole (const Table&, std::uint32_t voix, bool tenir, double mesureNoires, int cycles = 1);

// La recette JSON des reglages, telle que la ligne de commande la lirait (meme base = meme composition).
// Vide si les reglages ne se traduisent pas (mode absent de la base...) : "erreur" dit pourquoi.
std::string recetteDe (const compost::Base&, const Reglages&, std::string& erreur);

// Etape Z : le chiffrage classique que joue la case i du cycle d'apres les reglages (la progression choisie, sinon la
// case saisie) ; vide si on ne le sait pas avant de composer (cycle tire sans choix).
std::string accordDeCase (const Reglages&, int i);
// Etape Z : ce que range ParCase::noteSur : l'accord de la case, la tonique et le mode ("V7@9.5") ; vide si l'accord
// n'est pas connu. Une note imposee ne vaut que sous la meme cle (une autre tonique en ferait une note etrangere).
std::string cleDeNote (const Reglages&, int i);
// Etape Z : les notes imposees qui valent pour ces reglages (case du cycle, voix, hauteur), dans l'ordre des cases.
struct NoteCase
{
    int indice = 0, voix = 0, hauteur = 0;
};
std::vector<NoteCase> notesQuiValent (const Reglages&);
// Etape Z : verifie qu'une conduite des voix existe avec les notes imposees des reglages (recette et composition des
// accords seulement, sans les lignes). Faux : "erreur" dit pourquoi (regle voix-note-imposee). Fil de message.
bool conduitePossible (const compost::Base&, const Reglages&, std::string& erreur);

// Copie une composition dans une table. Faux si elle n'y tient pas (trop de cases, autre nombre de voix, hauteur hors
// de 0 a 127, chiffrage trop long) : "erreur" dit pourquoi.
bool tableDe (const compost::Composition&, Table&, std::string& erreur);
// Etape Y : raccourcit les frappes du motif d'accords (et des motifs des cases) a "gate" centiemes de leur duree.
void appliquerGate (Table&, int gate) noexcept;
// Etape AG (regle rythme-ternaire) : le ternaire et le swing poses sur la table, au dernier moment, sur des notes ecrites
// droit (lignes, frappes des motifs d'accords, ornements) ; les lignes restent triees. Ternaire : 1 pour tous les roles ;
// la batterie prend le plus grand de son swing et du ternaire, la basse calee sur le kick celui de la batterie. Rien a
// faire (ni ternaire ni swing) : la table d'avant, a l'octet.
void appliquerTernaire (Table&, const Reglages&) noexcept;
// Etape AH (regle groove-gabarits) : les forces du groove, sur les dates droites (avant appliquerTernaire), puis ses
// decalages (apres), sur toutes les lignes et les frappes des motifs ; les lignes restent triees. Aucun : rien ne change.
void grooverForcesTable (Table&, const Reglages&) noexcept;
void grooverDatesTable (Table&, const Reglages&) noexcept;
constexpr int nbGrooves = 9;      // compost::nbGrooves (meme rang)
constexpr int nbAccentsMelodie = 3; // libre, batterie, accords (compost::AccentsMelodie)

// Etape AF : les ornements d'accords des reglages (type, quantite, graine) dans la table : compost::orner sur les notes
// des accords telles que la lecture les joue (motifs, durees, gate), puis sansVoix et la ligne "ornements". Sans
// ornement (quantite 0, mode hors douze pas) : tout a 0. Faux si la ligne ne tient pas (elle est alors vide).
bool ecrireOrnements (const compost::Base&, const Reglages&, Table&, std::string& erreur);
// Les noms du menu "Type d'ornement", dans l'ordre fige du reglage (rang = compost::TypeOrnement).
constexpr int nbTypesOrnement = 4;

// Recopie dans la table l'orthographe de la composition (compost::orthographier), pour la portee de l'interface.
// Laisse "orthographiee" a faux si le systeme ne s'y prete pas.
void ecrireOrthographe (const compost::Base&, const compost::Composition&, Table&);
// Etape AJ : range une remarque du critique dans la table (fil du chef). Case hors de la table, regle vide ou licence :
// rien. Pleine : compte dans remarquesEnTrop. Deux remarques de meme regle a la meme case du meme role : une seule.
void ajouterRemarque (Table&, int role, int kase, const compost::Verdict&);
void ajouterRemarque (Table&, int role, int kase, int voix, compost::Gravite, const std::string& regle, const std::string& texte);

// La demande au generateur pour le cycle des reglages (memes contraintes que la recette : depart sur la tonique,
// boucle). Rien si les reglages ne se traduisent pas.
std::optional<compost::Demande> demandeDe (const compost::Base&, const Reglages&, std::string& erreur);

// Saisie accord par accord : les accords qu'on peut poser a la case "indice" du cycle, classes par probabilite dans le
// style (compost::suggestions, memes modele et contraintes que le generateur). Jusqu'a 0,5 s (8 cases, quatre sons,
// 21 accords possibles) : l'interface le lancera hors du fil de message (etape 5).
compost::Suggestions suggestionsDe (const compost::Base&, const Reglages&, int indice);

// Ecoute au clic (retours de Fx sur le 0.0.4) : une disposition simple de l'accord "chiffrage" dans le mode et la tonique
// des reglages, pour l'entendre avant de le choisir. Basse : la note de basse de l'accord (fondamentale, ou celle du
// renversement), entre mi2 et re#3 ; dessus : les autres sons (les trois premiers apres la basse, la fondamentale
// reprise s'il en manque), serres au-dessus du sol3. "hauteurs" de la basse vers le haut. Faux si l'accord ne se lit pas.
bool dispositionEcoute (const compost::Base&, const Reglages&, const std::string& chiffrage, int (&hauteurs)[voixTable]);

// Vrai si "chiffrage" se lit dans le mode des reglages (le generateur l'acceptera comme case imposee).
bool chiffrageLisible (const compost::Base&, const Reglages&, const std::string& chiffrage, std::string& erreur);

// Selecteur d'accords (palier 2, etape 5). Les accords du mode des reglages (triades ou quatre sons), en chiffrage
// classique, dans l'ordre des degres. Vide si le mode n'est pas dans la base.
std::vector<std::string> accordsDuModeDe (const compost::Base&, const Reglages&);

// Un accord hors du mode qu'on peut imposer a une case : emprunt a un mode parallele (meme tonique) ou dominante
// secondaire. "origine" : le nom court du mode d'ou il vient, ou "dominante secondaire".
struct Emprunt
{
    std::string chiffrage;
    std::string origine;
};
// Au plus empruntsMax, sans doublon (memes sons, meme basse) ni accord du mode ; chacun se relit dans le mode
// (chiffrageLisible). Ordre : les modes paralleles usuels (majeur, mineur, dorien, mixolydien, phrygien, lydien, mineur
// harmonique, mineur melodique), puis les dominantes secondaires.
constexpr int empruntsMax = 16;
std::vector<Emprunt> empruntsDe (const compost::Base&, const Reglages&);

// Chiffrage affiche (reglage "chiffrage", retour de Fx du 2026-12-02). Classique : tel quel, lu dans le mode ("VII" en
// la mineur = sol majeur). Moderne : l'ecriture de reference, rapportee a la gamme majeure de la tonique ("bVII",
// "IM7", "Vsus4"). Un chiffrage qui ne se relit pas dans le mode reste tel quel.
std::string chiffrageAffiche (const compost::Base&, int gamme, const std::string& classique, bool moderne);
// L'inverse pour la saisie : un chiffrage moderne ("bVI") rendu en chiffrage classique du mode ("VI" en eolien). Vide
// s'il ne se lit pas en ecriture de reference.
std::string classiqueDepuisModerne (const compost::Base&, int gamme, const std::string& moderne);

// Etape BB (CHAINE-7.md ; regle grille-texte) : la grille texte du chef, sous la partition, en aller-retour avec les
// cases. "grilleDuCycle" : le cycle joue (accords de la table, tires compris, sur leurs durees) en grille texte, dans
// l'ecriture affichee ; vide si la table n'est pas celle de ces reglages. "lireGrilleCycle" : une grille texte devenue
// cycle : 2 a 8 accords, chacun de 1/2, 1, 2 ou 4 mesures ("?" : case libre) ; la duree "comme la progression" quand
// elle est celle du reglage Duree. Une erreur dit le caractere, la mesure et ce qui etait attendu.
std::string grilleDuCycle (const compost::Base&, const Reglages&, const Table&, bool moderne);
struct CycleDeGrille
{
    int accords = 0;
    CasesSaisies cases {};
    std::array<std::int8_t, accordsMax> duree {};
    std::string erreur;  // vide : lue
    int position = 0;    // caractere fautif, depuis 1 (0 : aucun)
    explicit operator bool() const noexcept { return erreur.empty(); }
};
CycleDeGrille lireGrilleCycle (const compost::Base&, const Reglages&, const std::string& texte, bool moderne);

// Compose une table a partir des reglages, comme le fera le fil du chef (pour lui et pour les tests). Avec un choix
// rempli (Reglages::choix), ses accords sont imposes a toutes les cases du cycle ; sans choix, la recette d'avant le
// rang (cases libres tirees par surprise et graine).
bool composerTable (const compost::Base&, const Reglages&, Table&, std::string& erreur);
// Les lignes des roles (etapes N et P) dans la table : basse si un jeu est choisi (sinon nbBasse = 0, la basse du 0.1),
// arpege toujours (sans la voix grave), melodie toujours (compost::composerMelodie, sur la grille de la mesure de
// l'hote, jugee contre la basse jouee ; notes orthographiees pour la portee). Faux si le moteur refuse ou si une ligne ne tient pas : "erreur" dit pourquoi,
// la ligne refusee est vide. composerTable range alors le message dans Table::alerte et publie les accords.
// Etape AE : "courbe" = la tension de chaque case de la table (vide : aucune) ; les lignes la lisent (velocites) et le
// profil de la partie (composition.recette) regle registre, densite et ouverture.
bool ecrireLignes (const compost::Base&, const compost::Composition&, const Reglages&, Table&, std::string& erreur,
                   const std::vector<double>& courbe = {});
// La melodie seule (etape P), appelee par ecrireLignes : "basse" est la ligne de basse posee (vide : la voix grave),
// ses dates en noires d'une case de "noiresCaseBasse". Faux (avec le message) si le moteur refuse ou si elle ne tient
// pas : nbMelodie = 0.
// Le nombre de temps sur lequel la melodie se compose pour une mesure de l'hote de "temps" noires (2, 3 ou 4 : ce que
// le moteur sait faire ; pair avec deux accords par mesure).
int grilleMelodie (int temps, int accordsParMesure) noexcept;
// Etape AH : "batterie" (dates en noires d'une case de "noiresCaseBasse", forces du patron) sert a la grille de la
// melodie (reglage melodieAccents) ; les attaques des accords se lisent sur les frappes de la table.
bool ecrireMelodie (const compost::Base&, const compost::Composition&, const Reglages&, const compost::LigneRole& basse,
                    double noiresCaseBasse, Table&, std::string& erreur, const std::vector<double>& courbe = {},
                    const compost::LigneRole& batterie = {});
// Etape AO : de meme, et le contrechant (table.contrechant) ; "alerteContrechant" dit pourquoi il est refuse (vide sinon).
bool ecrireMelodie (const compost::Base&, const compost::Composition&, const Reglages&, const compost::LigneRole& basse,
                    double noiresCaseBasse, Table&, std::string& erreur, const std::vector<double>& courbe,
                    const compost::LigneRole& batterie, std::string& alerteContrechant);

//==============================================================================
// Le rang et la liste (etape G ; cadrage du catalogue, sections 2.4 a 2.7).
Contexte contexteDe (const Reglages&);
bool memeListe (const Contexte&, const Contexte&); // memes reglages de liste (sans le rang ni la graine)
std::string accordDuChoix (const Choix&, int i); // chiffrage de la case i, vide si absent

// Vrai si le choix des reglages vaut pour eux : rempli, pas a recalculer, meme contexte, un accord lisible par case du
// cycle, egal a la case imposee quand il y en a une.
bool choixValide (const compost::Base&, const Reglages&);

// Le catalogue des reglages (compost::catalogue, liste de K = 500) : la demande sans le choix, cases imposees comprises.
compost::Catalogue catalogueDe (const compost::Base&, const Reglages&, std::string& erreur);

// Choisit la progression des reglages et la rend en Choix (contexte = celui des reglages). Choix a recalculer
// (heritage) : l'ancien calcul (surprise, graine), qui redonne la progression d'avant. Sinon : compost::choisirAuRang
// sur "liste" (le catalogue des memes reglages), a la position du rang, tiree pres du rang si la graine n'est pas 0.
// Catalogue refuse (trop de combinaisons : styles sans table en quatre sons sur 7 ou 8 cases, par exemple) : le
// generateur au style mesure (surprise 0,5) avec la graine, comme avant le rang. Faux si rien ne se choisit (accord
// trop long, generateur qui refuse) : "erreur" dit pourquoi.
bool choisirProgression (const compost::Base&, const Reglages&, const compost::Catalogue& liste, Choix&, std::string& erreur);

// Ecrit les accords d'une progression du catalogue dans un choix pour ces reglages. Faux si elle n'a pas la longueur du
// cycle ou un chiffrage trop long.
bool remplirChoix (const Reglages&, const std::vector<std::string>& cases, Choix&);

// La liste que montre l'interface (catalogue du chef), copiee pour le fil de message.
struct LigneListe
{
    std::vector<std::string> cases; // chiffrages classiques
    double part = 0.0;              // de 0 a 1
    double debut = 0.0;             // masse cumulee avant elle, de 0 a 1 (sa place sous le curseur)
    int rotationDe = -1;            // en boucle : rang d'une ligne d'avant dont elle est une rotation, -1 sinon
    // Scores de style (regle style-score), dans l'ordre de stylesPeses : 1 = aussi courante qu'en moyenne des styles.
    std::array<float, nbStylesPeses> scores {};
    // Familles de fonctions (regles famille-...) : bit k = compost::familles()[k].
    std::uint32_t familles = 0;
};
struct ListeVue
{
    std::uint32_t numero = 0;  // monte a chaque nouvelle liste
    Contexte contexte;         // ses reglages (rang et graine sans effet sur elle)
    std::vector<LigneListe> lignes;
    double masse = 0.0, permises = 0.0;
    bool complet = false;
    bool notee = false;        // les scores de style sont la
    bool familles = false;     // les familles de fonctions sont la
    std::string erreur;
};
// Rotations : pour chaque ligne, la premiere ligne d'avant qui joue la meme boucle a partir d'une autre case.
void marquerRotations (std::vector<LigneListe>&);
// Note les lignes dans chaque style (compost::scoresStyle, memes contraintes que la demande). Faux si le moteur refuse.
bool noterStyles (const compost::Base&, const compost::Demande&, std::vector<LigneListe>&, std::string& erreur);
// Le filtre par style de la liste (regle style-filtre) : la ligne est montree si son score dans le style "filtre"
// (rang dans stylesPeses) atteint compost::seuilFiltreStyle ; filtre -1 : toutes.
bool montreeParFiltre (const LigneListe&, int filtre) noexcept;
// Les familles de fonctions de chaque ligne (compost::famillesDe, lues dans le mode et la boucle de la demande). Faux si
// le mode est inconnu ou un accord illisible.
bool noterFamilles (const compost::Base&, const compost::Demande&, std::vector<LigneListe>&, std::string& erreur);
// Le filtre par famille (regle famille-filtre) : la ligne porte la famille "filtre" (rang dans compost::familles()) ;
// filtre -1 : toutes. Il s'ajoute au filtre par style.
bool montreeParFamille (const LigneListe&, int filtre) noexcept;

// Table du chef mise a disposition des pupitres du meme processus (palier 2, etape 3). Un seul chef y ecrit a la fois
// (le meneur), depuis son fil hors temps reel ; les pupitres la lisent sur leur fil audio par un ScopedTryLock et
// gardent leur copie si le verrou est pris. Le numero de la table diffusee monte a chaque ecriture, quel que soit le
// chef qui ecrit : un pupitre voit donc aussi un changement de meneur.
class Diffusion
{
public:
    // Les auteurs sont designes par un identifiant unique dans le processus (jamais 0, jamais reutilise), pas par une
    // adresse : une instance neuve peut reprendre l'adresse d'une disparue.
    static std::uint64_t nouvelIdentifiant() noexcept;

    // Fil du chef : publie "t" au nom de "auteur". Verrou bloquant bref.
    void publier (const Table& t, std::uint64_t auteur);
    // Fil audio d'un pupitre : copie la table diffusee si elle vient de "auteur" et a change. Vrai si "dest" a change.
    // La table d'un autre auteur (l'ancien meneur, avant que le nouveau ait publie) n'est pas prise.
    bool lire (Table& dest, std::uint64_t auteur) noexcept;
    // Fil de l'interface ou des tests : la table diffusee, vide si elle n'est pas de "auteur".
    Table derniere (std::uint64_t auteur) const;
    // Fil de l'interface (etape AA) : copie la table diffusee dans "dest" seulement si elle a change (numero), ou la
    // vide si elle n'est pas de "auteur". Pas de copie de 160 Ko quand rien n'a bouge. Vrai si "dest" a change.
    bool derniereSi (Table& dest, std::uint64_t auteur) const;
    bool aJour (std::uint64_t auteur, std::uint32_t numeroDuChef) const noexcept
    {
        return auteurCourant.load() == auteur && numeroSource.load() == numeroDuChef;
    }

private:
    juce::SpinLock verrou;
    Table table;
    std::uint32_t compteur = 0;
    std::atomic<std::uint64_t> auteurCourant { 0 };
    std::atomic<std::uint32_t> numeroSource { 0 }; // numero de la table chez son chef
};

class Chef final : private juce::Thread
{
public:
    // "reglages" est appele depuis le fil du chef : il lit les parametres (atomiques) et rend faux si l'instance n'est
    // pas chef (rien a composer). "meneur" dit si ce chef est celui que suivent les pupitres : sa table est alors
    // recopiee dans "diffusion" au nom de "auteur" (facultatif : sans diffusion, rien n'est partage).
    // "retenir" (facultatif) enregistre un choix fait par le chef chez son proprietaire : il recoit le choix lu avec les
    // reglages et le nouveau, et rend faux si les reglages ou le choix ont bouge entre-temps (le chef recommence).
    Chef (const compost::Base&, std::function<bool (Reglages&)> reglages, Diffusion* diffusion = nullptr,
          std::function<bool()> meneur = {}, std::uint64_t auteur = 0,
          std::function<bool (const Choix& vu, const Choix& nouveau)> retenir = {});
    ~Chef() override;

    // Fil audio : copie la table publiee si elle est plus recente que "dest". Verrou pris : on garde l'ancienne.
    // Rend vrai si "dest" a change.
    bool lire (Table& dest) noexcept;

    // Fil de l'interface ou des tests.
    Table derniere() const;               // la table publiee (verrou bloquant bref, jamais sur le fil audio)
    bool derniereSi (Table& dest) const;  // la meme, copiee seulement si son numero a change (etape AA)
    std::string erreur() const;           // vide si la derniere composition a reussi
    std::shared_ptr<const ListeVue> liste() const; // la derniere liste calculee, nul avant la premiere
    bool attendre (int millisecondes);    // vrai quand les reglages courants ont ete traites (tests)

    // Etape X : vrai pendant qu'on passe a la partie suivante d'une forme enchainee (fil de message) ; les tables
    // publiees pendant ce temps portent Table::auCycle.
    std::atomic<bool> auCycle { false };

private:
    void run() override;

    void diffuser();
    const compost::Catalogue& catalogueDe (const Reglages&, std::string& erreur);

    const compost::Base& base;
    std::function<bool (Reglages&)> lireReglages;
    std::function<bool (const Choix&, const Choix&)> retenir;

    // Fil du chef seulement : le dernier catalogue et sa demande (la liste se recalcule quand elle change).
    std::string cleCatalogue;
    compost::Catalogue catalogue;
    std::string erreurCatalogue;
    std::shared_ptr<const ListeVue> vue; // sous verrouEtat
    std::uint32_t numeroListe = 0;
    Diffusion* diffusion;
    std::function<bool()> estMeneur;
    std::uint64_t auteur;

    juce::SpinLock verrouTable;
    Table publiee;

    mutable juce::CriticalSection verrouEtat; // erreur et derniers reglages traites : jamais touches par le fil audio
    std::string message;
    Reglages traites;
    bool dejaTraite = false;
};
}
