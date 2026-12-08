#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Systeme de hauteurs de Compost (paliers/PALIER-1.md, module 1).
// Tout s'ecrit modulo la periode du systeme : aucun "12" ni "7" dans ce code, ils viennent
// du fichier du systeme (savoir/systemes/). Limite du format 1 : une alteration vaut un pas.
namespace compost
{
// Une note ou un degre tel qu'on l'ecrit : un nom (rang dans les noms du systeme, depuis 0)
// et un nombre d'alterations (-1 = bemol, +1 = diese).
// Degre relatif ("b3") : par rapport a la tonique, le degre sans alteration etant celui de la
// gamme des notes naturelles prise depuis son premier nom (en 12-tet : la gamme majeure).
struct Degre
{
    int nominal = 0;
    int alteration = 0;
    bool operator== (const Degre&) const = default;
};

// Une qualite d'accord : ses pas au-dessus de la fondamentale, et comment elle s'ecrit.
// Elle s'ecrit chiffre + marque + figure + suffixe : "ii" + "ø" + "65", "V" + "7" + "sus4".
struct Qualite
{
    int sons = 0;
    bool majuscule = true;  // casse du chiffre romain
    std::string marque;     // "", "°", "+", "M", "ø"... : avant la figure
    std::string suffixe;    // "sus4", "sus2"... : apres la figure
    std::vector<int> pas;   // sons - 1 valeurs, croissantes
    std::vector<int> noms;  // sons - 1 valeurs : de combien de noms chaque son est au-dessus de la fondamentale
    bool propre = false;    // ses sons sont dits un a un par le fichier ("4 5" pour sus4), pas empiles par le saut du systeme.
                            // Une telle qualite designe toujours le meme accord, quel que soit le mode
    std::string classique;  // chiffrage classique de l'etat fondamental, s'il differe : "54" pour sus4, "74" pour 7sus4
    std::string retard;     // "4-3" : chiffre + ce texte = cet accord, puis la triade du chiffre sur la meme basse
    bool fixe = false;      // chiffrage classique : la marque suffit a la designer (ø7, °7), quel que soit le mode
};

// Etape BH (palier 6, regle accordage-micro) : un accordage d'un systeme, pour jouer ses notes hors du tempere. Les
// notes restent celles du systeme (memes noms, memes accords) ; chacune sonne a la hauteur que l'accordage donne a son
// degre au-dessus de la tonique. Deux sortes :
// - par division (19 ou 31 pas egaux) : un degre ecrit vaut naturels[nom] + alteration x pas de l'alteration, ce qui
//   distingue do# et reb (le diese et le bemol ne tombent pas sur le meme pas) ;
// - par rapports (juste intonation) : un rapport par degre de "degres".
// "degres" donne l'orthographe d'une classe que le mode ne nomme pas (emprunt, accord de dominante secondaire) : un degre
// par classe du systeme, chaque classe une fois.
struct Accordage
{
    std::string id;
    std::string titre;
    std::vector<Degre> degres;  // periode entrees, une par classe, le 1 en tete
    std::vector<double> cents;  // par rapports : cents de chaque degre au-dessus de la tonique (meme rang que degres)
    int division = 0;           // par division : pas egaux par periode (0 : par rapports)
    std::vector<int> naturels;  // par division : pas des noms sans alteration (autant que de noms), le premier a 0
    int alteration = 0;         // par division : pas d'un diese
};

struct Systeme
{
    std::string id;
    int periode = 0;         // nombre de pas par periode
    double rapport = 2.0;    // rapport de frequence d'une periode (2 = octave)
    int pasReference = 0;    // diapason : ce pas...
    double hzReference = 0;  // ...sonne a cette frequence
    std::vector<int> naturels;  // pas des notes sans alteration, croissants
    std::vector<std::pair<std::string, std::vector<std::string>>> noms; // langue, noms ; la premiere s'affiche

    // Regle de construction d'accords : un son tous les "saut" noms.
    int saut = 0;
    std::vector<Qualite> qualites;
    std::vector<std::vector<std::string>> figures; // la liste a n entrees chiffre les accords de n sons, par renversement
    std::vector<std::pair<std::string, std::string>> alias; // ecritures acceptees en lecture : "o" pour "°"
    std::vector<Accordage> accordages; // etape BH : facultatifs ; aucun = le systeme ne se joue que tempere

    int nominaux() const { return static_cast<int> (naturels.size()); }
    int classe (int pas) const;           // pas ramene dans [0, periode)
    double frequence (int pas) const;

    // Pas d'un nom sans alteration, au-dela de la periode si le rang depasse le nombre de noms.
    int pasNaturel (int nominal) const;
    int pasNote (Degre note) const;       // note absolue
    int pasRelatif (Degre degre) const;   // degre relatif a la tonique : 0 pour "1"
    int classeNote (Degre note) const { return classe (pasNote (note)); }
    int classeRelative (Degre degre) const { return classe (pasRelatif (degre)); }

    Degre reduire (Degre d) const;                          // nom ramene dans la periode
    Degre relatif (int nominal, int pas) const;             // le degre relatif de ce nom qui tombe sur ce pas
    Degre monter (Degre degre, Degre intervalle) const;     // degre relatif + intervalle relatif
    Degre ecart (Degre haut, Degre bas) const;              // intervalle relatif de bas a haut, reduit
    Degre note (Degre tonique, Degre degre) const;          // note absolue d'un degre relatif

    std::string ecrireDegre (Degre degre) const;                 // "b3"
    std::optional<Degre> lireDegre (std::string_view texte) const;
    std::string nomNote (Degre note, std::string_view langue = {}) const; // "sib", ou "Bb" avec langue "en" ; langue inconnue = la premiere
    std::optional<Degre> lireNote (std::string_view texte) const;         // toutes les langues ; casse libre pour les lettres sans accent

    const std::vector<std::string>* figuresPour (int sons) const;
};

// Hauteur absolue : un pas du systeme, octave comprise, en notation scientifique. En 12-tet do4 = 60
// et la4 = 69, comme en MIDI : hauteur = pas de la note + periode x (octave + 1). L'octave suit le
// nom (si#3 = do4 = 60). Limite : la convention "+ 1" est celle de la notation scientifique en 12-tet.
std::optional<int> lireHauteur (const Systeme&, std::string_view texte); // "fa2", "do#4", "sib-1"
std::string ecrireHauteur (const Systeme&, int hauteur);                 // nom naturel ou diese : "fa#2"

std::string alterations (int nombre);                // "bb", "", "#"
std::string chiffreRomain (int rang, bool majuscule); // rang depuis 1
}
