#include "Usine.h"
#include "Voix.h"

#include <iterator>
#include <memory>

namespace ddm::usine
{
namespace
{
using M = Machine;
enum Forme { fRef = 0, fRond, fDeep, f808, fDub, fTech, fHard, fIndus, fPunch, fAcoustique, fCarton, fPsy, fRock, fPeau, fHouse, fRiddim, fGalet, fBulle, fOeuf, fLune, fGrain, fRepli, fCloche, fRebond, fSouche };
}

const std::vector<Son>& sons()
{
    static const std::vector<Son> t = {
        // Kicks : Hauteur, Chute, Longueur, Click, Sub, Drive
        { "k-deep", "Deep 46", M::kick, 0, { 40, 62, 40, 24, 45, 14 }, "lourd,massif,deep dubstep,court", fDeep },
        { "k-cave", "Cave", M::kick, 2, { 32, 58, 64, 10, 62, 12 }, "lourd,doux,deep dubstep,long", fDeep },
        { "k-plomb", "Plomb", M::kick, 0, { 36, 66, 52, 34, 50, 34 }, "lourd,massif,dubstep", fPunch },
        { "k-riddim", "Mâchoire", M::kick, 0, { 47, 68, 34, 46, 30, 46 }, "claquant,sale,riddim", fRiddim },
        { "k-808", "808 long", M::kick, 2, { 38, 44, 80, 22, 60, 20 }, "lourd,trap,long", f808 },
        { "k-drill", "808 court", M::kick, 0, { 42, 50, 56, 34, 48, 30 }, "lourd,trap,drill", f808 },
        { "k-phonk", "808 brûlé", M::kick, 0, { 44, 52, 62, 38, 40, 66 }, "sale,phonk,massif", f808 },
        { "k-poussiere", "Poussière", M::kick, 1, { 50, 50, 36, 30, 20, 22 }, "doux,acoustique,lo-fi,hip-hop", fCarton },
        { "k-boombap", "Boom bap", M::kick, 1, { 53, 56, 34, 44, 26, 30 }, "claquant,acoustique,hip-hop", fCarton },
        { "k-bristol", "Bristol", M::kick, 1, { 42, 52, 46, 24, 42, 24 }, "lourd,sale,acoustique,trip-hop", fCarton },
        { "k-coton", "Coton", M::kick, 2, { 46, 48, 38, 8, 40, 6 }, "doux,downtempo", fRond },
        { "k-tronc", "Tronc", M::kick, 1, { 52, 44, 40, 34, 24, 8 }, "organique,acoustique,folktronica,bois", fPeau },
        { "k-racine", "Racine", M::kick, 1, { 38, 46, 52, 20, 40, 6 }, "organique,acoustique,lourd,peau", fPeau },
        { "k-house", "Parquet", M::kick, 0, { 46, 62, 40, 32, 34, 18 }, "claquant,house", fHouse },
        { "k-garage", "Ruelle", M::kick, 0, { 53, 60, 30, 38, 30, 16 }, "claquant,court,uk garage", fHouse },
        { "k-dubtech", "Brume", M::kick, 2, { 35, 42, 62, 4, 58, 6 }, "doux,lourd,dub techno", fDub },
        { "k-techno", "Hangar", M::kick, 0, { 44, 66, 44, 28, 40, 34 }, "massif,techno", fTech },
        { "k-hard", "Presse", M::kick, 0, { 46, 78, 54, 36, 30, 72 }, "sale,massif,hard techno", fHard },
        { "k-indus", "Enclume", M::kick, 1, { 48, 66, 38, 62, 28, 62 }, "claquant,sale,industriel,acoustique", fIndus },
        { "k-justice", "Béton", M::kick, 1, { 53, 60, 32, 70, 24, 52 }, "claquant,industriel,acoustique", fIndus },
        { "k-psy", "Laser", M::kick, 0, { 50, 60, 28, 50, 20, 20 }, "claquant,court,psytrance", fPsy },
        { "k-trance", "Horizon", M::kick, 0, { 46, 88, 36, 50, 24, 20 }, "massif,trance", fTech },
        { "k-dnb", "Ressort", M::kick, 0, { 58, 58, 28, 48, 26, 30 }, "claquant,court,drum & bass", fPunch },
        { "k-jungle", "Vieux break", M::kick, 1, { 74, 40, 20, 62, 6, 48 }, "acoustique,sale,jungle", fCarton },
        { "k-rock", "Grosse caisse", M::kick, 1, { 52, 48, 42, 56, 22, 14 }, "acoustique,rock", fRock },
        { "k-metal", "Double pédale", M::kick, 1, { 56, 54, 28, 84, 20, 26 }, "claquant,acoustique,métal", fRock },
        { "k-funk", "Feutre", M::kick, 1, { 58, 46, 30, 38, 16, 10 }, "acoustique,court,funk", fRock },
        { "k-doum", "Doum", M::kick, 1, { 60, 40, 50, 26, 20, 4 }, "organique,peau,oriental", fPeau },
        { "k-afro", "Terre", M::kick, 2, { 48, 54, 40, 22, 40, 12 }, "organique,lourd,afro house", fHouse },
        { "k-galet", "Galet", M::kick, 2, { 51, 70, 28, 18, 14, 2 }, "doux,lourd,rond,court,deep dubstep", fGalet },
        { "k-lune", "Pleine lune", M::kick, 2, { 34, 64, 62, 6, 34, 6 }, "lourd,massif,rond,long,deep dubstep", fLune },
        { "k-bulle", "Bulle", M::kick, 2, { 50, 66, 34, 12, 20, 2 }, "doux,rond,court,downtempo,house", fBulle },
        { "k-oeuf", "Œuf", M::kick, 2, { 54, 48, 36, 16, 24, 16 }, "doux,rond,hip-hop,lo-fi", fOeuf },
        { "k-coussin", "Coussin", M::kick, 2, { 40, 52, 54, 4, 50, 8 }, "doux,lourd,rond,dub techno", fGalet },

        // Fantomes : Douceur, Longueur, Filtre, Click, Hauteur, Lien
        { "kf-lie", "Lié au kick", M::kickFantome, 0, { 58, 48, 42, 30, 18, 100 }, "lié" },
        { "kf-sourd", "Sourd", M::kickFantome, 0, { 72, 40, 24, 12, 10, 100 }, "lié,doux" },
        { "kf-tape", "Tapé", M::kickFantome, 0, { 40, 34, 68, 70, 40, 100 }, "lié,claquant" },

        // Snares : Hauteur, Corps, Claque, Timbre, Queue, Drive
        { "s-plomb", "Dalle", M::snare, 2, { 34, 82, 36, 28, 56, 22 }, "lourd,massif,deep dubstep" },
        { "s-cave", "Grotte", M::snare, 10, { 26, 70, 22, 16, 62, 8 }, "lourd,doux,deep dubstep" },
        { "s-dubstep", "Mur", M::snare, 3, { 42, 78, 60, 48, 48, 40 }, "claquant,massif,dubstep" },
        { "s-riddim", "Tronçon", M::snare, 9, { 52, 90, 66, 66, 26, 66 }, "claquant,sale,riddim" },
        { "s-trap", "Lame", M::snare, 11, { 62, 40, 58, 80, 30, 14 }, "claquant,trap" },
        { "s-drill", "Verrou", M::snare, 1, { 76, 60, 78, 40, 14, 30 }, "claquant,court,drill" },
        { "s-poussiere", "Vieux cuir", M::snare, 6, { 44, 50, 28, 30, 30, 18 }, "doux,acoustique,lo-fi" },
        { "s-boombap", "Trottoir", M::snare, 0, { 56, 66, 58, 46, 36, 36 }, "claquant,acoustique,hip-hop" },
        { "s-bristol", "Bristol", M::snare, 7, { 36, 66, 34, 34, 50, 30 }, "sale,acoustique,trip-hop" },
        { "s-balais", "Balais", M::snare, 4, { 50, 40, 14, 44, 44, 4 }, "doux,acoustique,organique" },
        { "s-ecorce", "Écorce", M::snare, 12, { 52, 70, 44, 34, 18, 4 }, "organique,acoustique,folktronica" },
        { "s-house", "Vitrine", M::snare, 1, { 46, 62, 42, 66, 40, 10 }, "claquant,house" },
        { "s-garage", "Craie", M::snare, 9, { 74, 62, 70, 74, 16, 12 }, "claquant,court,uk garage" },
        { "s-techno", "Néon", M::snare, 8, { 46, 40, 40, 62, 46, 30 }, "claquant,techno" },
        { "s-dubtech", "Vapeur", M::snare, 8, { 30, 26, 10, 30, 60, 6 }, "doux,dub techno" },
        { "s-indus", "Tôle froissée", M::snare, 5, { 40, 84, 80, 60, 46, 70 }, "claquant,sale,industriel,acoustique" },
        { "s-justice", "Parpaing", M::snare, 3, { 58, 76, 84, 64, 34, 58 }, "claquant,industriel,acoustique" },
        { "s-psy", "Fouet", M::snare, 9, { 86, 44, 78, 92, 24, 20 }, "claquant,psytrance" },
        { "s-dnb", "Fusée", M::snare, 3, { 40, 92, 80, 80, 26, 30 }, "claquant,drum & bass" },
        { "s-jungle", "Amen", M::snare, 7, { 64, 78, 66, 66, 26, 40 }, "acoustique,sale,jungle" },
        { "s-rock", "Laiton", M::snare, 2, { 50, 72, 60, 58, 44, 16 }, "acoustique,rock" },
        { "s-metal", "Marteau", M::snare, 2, { 62, 88, 92, 40, 20, 26 }, "acoustique,claquant,métal" },
        { "s-funk", "Piccolo", M::snare, 5, { 70, 40, 56, 66, 22, 4 }, "acoustique,court,funk" },

        { "s-ressac", "Ressac", M::snare, 10, { 44, 60, 30, 40, 78, 14 }, "massif,aéré,long,deep dubstep" },
        { "s-fil", "Fil de fer", M::snare, 7, { 78, 44, 30, 84, 40, 6 }, "aéré,acoustique,texturé,idm" },
        { "s-craquelure", "Craquelure", M::snare, 6, { 66, 30, 50, 82, 20, 34 }, "texturé,court,froid,idm" },
        { "s-galet", "Galet", M::snare, 9, { 34, 80, 30, 34, 30, 6 }, "lourd,doux,synthèse,trap" },
        { "s-planche", "Planche", M::snare, 12, { 30, 80, 70, 56, 34, 24 }, "massif,organique,bois" },

        // Snare fantome et rim : Douceur, Melange, Bois, Timbre, Queue, Lien
        { "sf-lie", "Lié à la snare", M::snareFantome, 0, { 56, 94, 50, 44, 34, 100 }, "lié,doux" },
        { "sf-effleure", "Effleurée", M::snareFantome, 0, { 74, 86, 46, 58, 44, 100 }, "lié,doux" },
        { "sf-rim", "Rim lié", M::snareFantome, 0, { 14, 12, 56, 50, 24, 100 }, "lié,rim" },
        { "sf-rimsec", "Rim sec", M::snareFantome, 0, { 4, 0, 72, 60, 10, 100 }, "lié,rim,court" },
        { "sf-rimgrave", "Rim grave", M::snareFantome, 0, { 10, 18, 26, 32, 40, 100 }, "lié,rim,lourd" },

        // Claps : Mains, Ecart, Corps, Queue, Filtre, Drive
        { "c-mains", "4 mains", M::clap, 0, { 50, 46, 60, 40, 52, 12 }, "organique,house" },
        { "c-foule", "Foule", M::clap, 0, { 100, 66, 66, 58, 40, 8 }, "organique,massif" },
        { "c-sec", "Sec", M::clap, 1, { 42, 34, 52, 26, 60, 22 }, "claquant,court,trap" },
        { "c-909", "Machine", M::clap, 1, { 50, 48, 44, 50, 62, 16 }, "claquant,techno,house" },
        { "c-sombre", "Sombre", M::clap, 0, { 60, 58, 84, 58, 18, 20 }, "lourd,deep dubstep" },
        { "c-ecrase", "Écrasé", M::clap, 1, { 66, 40, 62, 38, 56, 70 }, "claquant,sale,industriel" },
        { "c-doigts", "Doigts", M::clap, 2, { 20, 30, 40, 24, 60, 0 }, "doux,court,lo-fi" },
        { "c-pierre", "Pierres", M::clap, 0, { 30, 74, 20, 18, 72, 4 }, "organique,folktronica" },

        // Hats : Hauteur, Longueur, Metal, Souffle, Filtre, Humain
        { "h-aes", "Aes", M::hat, 5, { 56, 42, 62, 20, 72, 18 }, "aéré,brillant,fin,downtempo" },
        { "h-aes2", "Aes court", M::hat, 5, { 72, 22, 14, 74, 96, 16 }, "aéré,brillant,fin,court" },
        { "h-aeso", "Aes ouvert", M::hat, 5, { 58, 60, 46, 44, 62, 24 }, "aéré,brillant,fin,ouvert" },
        { "h-sombre", "Velours", M::hat, 6, { 30, 44, 14, 84, 24, 40 }, "doux,sombre,deep dubstep" },
        { "h-sombre2", "Velours court", M::hat, 6, { 34, 20, 4, 96, 30, 10 }, "doux,sombre,court" },
        { "h-sombreo", "Velours ouvert", M::hat, 6, { 38, 66, 32, 70, 24, 20 }, "doux,sombre,ouvert" },
        { "h-808", "808", M::hat, 0, { 44, 30, 98, 10, 56, 6 }, "froid,trap,machine" },
        { "h-8082", "808 court", M::hat, 0, { 60, 18, 96, 6, 74, 12 }, "froid,trap,court,machine" },
        { "h-808o", "808 ouvert", M::hat, 0, { 40, 72, 98, 8, 50, 4 }, "froid,trap,ouvert,machine" },
        { "h-909", "909", M::hat, 0, { 84, 40, 34, 62, 66, 8 }, "claquant,house,techno,machine" },
        { "h-909o", "909 ouvert", M::hat, 0, { 64, 68, 62, 58, 58, 8 }, "claquant,house,techno,ouvert,machine" },
        { "h-papier", "Papier", M::hat, 3, { 42, 46, 4, 98, 44, 80 }, "organique,texturé,folktronica" },
        { "h-papier2", "Papier fin", M::hat, 3, { 58, 24, 4, 96, 84, 60 }, "organique,texturé,court" },
        { "h-papiero", "Papier long", M::hat, 3, { 46, 62, 22, 88, 48, 46 }, "organique,texturé,ouvert" },
        { "h-anneau", "Anneau", M::hat, 4, { 40, 34, 74, 40, 60, 22 }, "froid,texturé,idm" },
        { "h-anneauo", "Anneau ouvert", M::hat, 4, { 48, 74, 92, 14, 60, 8 }, "froid,texturé,ouvert,idm" },
        { "h-lofi", "Fumée", M::hat, 0, { 22, 34, 56, 44, 8, 40 }, "doux,sale,lo-fi" },
        { "h-lofio", "Fumée ouvert", M::hat, 0, { 36, 60, 54, 54, 22, 34 }, "doux,sale,ouvert,lo-fi" },
        { "h-laiton", "Laiton", M::hat, 1, { 54, 40, 82, 24, 40, 46 }, "acoustique,rock,funk" },
        { "h-laiton2", "Pédale", M::hat, 4, { 74, 20, 34, 60, 70, 34 }, "acoustique,court" },
        { "h-laitono", "Laiton ouvert", M::hat, 1, { 62, 70, 62, 44, 42, 30 }, "acoustique,ouvert" },
        { "h-indus", "Limaille", M::hat, 4, { 18, 38, 96, 40, 30, 20 }, "froid,sale,industriel" },
        { "h-induso", "Limaille ouvert", M::hat, 4, { 14, 56, 76, 80, 40, 20 }, "froid,sale,ouvert,industriel" },
        { "h-insecte", "Élytre", M::hat, 7, { 96, 10, 80, 6, 90, 60 }, "aéré,fin,court,idm" },
        { "h-givre", "Givre", M::hat, 7, { 44, 40, 84, 14, 60, 12 }, "aéré,froid,brillant,fin" },
        { "h-givreo", "Givre ouvert", M::hat, 7, { 50, 62, 66, 36, 62, 18 }, "aéré,froid,brillant,ouvert" },
        { "h-plume", "Plume", M::hat, 6, { 70, 46, 6, 94, 90, 62 }, "doux,aéré,fin,downtempo" },

        // Shakers : Grain, Longueur, Souffle, Filtre, Humain, Largeur
        { "g-graines", "Graines", M::grains, 0, { 34, 48, 34, 50, 40, 46 }, "organique,shaker" },
        { "g-sable", "Sable", M::grains, 1, { 10, 42, 58, 52, 34, 70 }, "doux,aéré,shaker" },
        { "g-coquilles", "Shekere", M::grains, 2, { 62, 52, 14, 54, 46, 50 }, "organique,shaker,afro" },
        { "g-papier", "Papier froissé", M::grains, 3, { 54, 50, 24, 60, 60, 80 }, "organique,texturé,shaker" },
        { "g-machine", "Machine", M::grains, 1, { 4, 28, 78, 62, 8, 34 }, "froid,court,shaker" },
        { "g-tambourin", "Tambourin", M::grains, 4, { 30, 46, 26, 50, 30, 46 }, "acoustique,tambourin" },
        { "g-riq", "Jingles", M::grains, 4, { 24, 34, 20, 66, 34, 40 }, "organique,tambourin,oriental" },
        { "g-cabasa", "Cabasa", M::grains, 0, { 14, 24, 40, 70, 26, 50 }, "organique,court,shaker" },

        // Cymbales : Hauteur, Cloche, Brillance, Longueur, Frappe, Largeur
        { "y-sombre", "Ride sombre", M::cymbale, 0, { 34, 34, 34, 62, 34, 60 }, "doux,sombre,ride" },
        { "y-ride", "Ride", M::cymbale, 0, { 48, 44, 60, 62, 48, 60 }, "acoustique,ride" },
        { "y-machine", "Ride machine", M::cymbale, 0, { 62, 16, 74, 52, 34, 40 }, "froid,ride,techno" },
        { "y-cloche", "Cloche de ride", M::cymbale, 0, { 56, 96, 46, 50, 40, 40 }, "acoustique,ride,cloche" },
        { "y-voile", "Voile", M::cymbale, 1, { 38, 20, 48, 66, 20, 82 }, "doux,aéré,crash" },
        { "y-crash", "Crash", M::cymbale, 1, { 50, 24, 68, 66, 56, 70 }, "acoustique,crash" },
        { "y-china", "China", M::cymbale, 2, { 44, 18, 62, 56, 64, 60 }, "sale,crash,métal" },
        { "y-gong", "Gong", M::cymbale, 3, { 44, 60, 36, 66, 40, 70 }, "organique,massif,long,asie" },

        // Peaux : Hauteur, Peau, Glisse, Longueur, Frappe, Drive
        { "p-conga", "Peau chaude", M::peau, 0, { 48, 54, 20, 50, 46, 6 }, "organique,conga" },
        { "p-bongo", "Bongo", M::peau, 0, { 88, 50, 16, 36, 58, 4 }, "organique,court,conga" },
        { "p-taiko", "Taïko grave", M::peau, 1, { 34, 62, 24, 66, 54, 14 }, "lourd,massif,asie" },
        { "p-djembe", "Djembé", M::peau, 2, { 52, 56, 22, 46, 70, 6 }, "organique,afrique" },
        { "p-darbuka", "Darbuka", M::peau, 3, { 44, 66, 12, 42, 74, 4 }, "organique,claquant,oriental" },
        { "p-ka", "Tek", M::peau, 3, { 92, 74, 6, 24, 92, 4 }, "organique,claquant,court,oriental" },
        { "p-tabla", "Tabla na", M::peau, 4, { 58, 82, 8, 54, 56, 4 }, "organique,asie" },
        { "p-bayan", "Bayan", M::peau, 5, { 48, 46, 66, 60, 36, 10 }, "organique,lourd,asie" },
        { "p-udu", "Udu", M::peau, 6, { 50, 50, 54, 48, 40, 4 }, "organique,doux,afrique" },
        { "p-cadre", "Tambour chamane", M::peau, 7, { 36, 66, 14, 74, 38, 6 }, "organique,lourd,long" },
        { "p-bendir", "Bendir", M::peau, 7, { 58, 72, 12, 58, 58, 8 }, "organique,oriental" },
        { "p-riq", "Riq", M::peau, 8, { 50, 56, 8, 36, 66, 4 }, "organique,claquant,oriental" },
        { "p-tom", "Tom rond", M::peau, 9, { 44, 48, 34, 52, 44, 10 }, "acoustique,tom" },
        { "p-tombas", "Tom basse", M::peau, 9, { 22, 50, 32, 60, 46, 10 }, "acoustique,lourd,tom" },
        { "p-tomaigu", "Tom aigu", M::peau, 9, { 66, 48, 32, 46, 48, 8 }, "acoustique,tom" },
        { "p-tomtech", "Tom machine", M::peau, 9, { 36, 14, 74, 46, 22, 34 }, "froid,techno,tom" },
        { "p-surdo", "Surdo", M::peau, 10, { 50, 46, 20, 64, 34, 6 }, "organique,lourd,brésil" },
        { "p-cajon", "Cajón", M::peau, 11, { 50, 54, 10, 34, 74, 6 }, "organique,claquant,bois" },
        { "p-log", "Log drum", M::peau, 12, { 48, 50, 40, 62, 30, 38 }, "lourd,amapiano,afrique" },

        // Bois et metal : Hauteur, Matiere, Resonance, Longueur, Frappe, Largeur
        { "l-wood", "Woodblock", M::lame, 0, { 48, 20, 50, 30, 50, 20 }, "organique,bois" },
        { "l-teck", "Teck", M::lame, 0, { 24, 14, 60, 34, 40, 24 }, "organique,bois,doux" },
        { "l-clave", "Clave", M::lame, 1, { 50, 24, 40, 32, 46, 12 }, "organique,bois,claquant" },
        { "l-bambou", "Bambou", M::lame, 2, { 46, 22, 58, 36, 44, 46 }, "organique,bois,asie" },
        { "l-cloche", "Cloche", M::lame, 3, { 50, 62, 56, 44, 46, 30 }, "organique,métal" },
        { "l-cowbell", "Cloche 808", M::lame, 3, { 38, 40, 44, 34, 66, 10 }, "froid,trap,phonk,métal" },
        { "l-bol", "Bol chantant", M::lame, 4, { 40, 82, 46, 74, 24, 60 }, "organique,doux,long,asie" },
        { "l-kalimba", "Kalimba", M::lame, 5, { 52, 46, 48, 48, 40, 40 }, "organique,doux,afrique" },
        { "l-triangle", "Triangle", M::lame, 6, { 40, 82, 50, 54, 40, 40 }, "brillant,métal" },
        { "l-verre", "Verre", M::lame, 7, { 44, 56, 52, 40, 52, 56 }, "aéré,fin,texturé" },
        { "l-os", "Os", M::lame, 8, { 42, 16, 62, 24, 60, 40 }, "organique,claquant,court" },
        { "l-rim", "Rim bois", M::lame, 9, { 50, 24, 60, 24, 66, 14 }, "claquant,rim,court" },
        { "l-sagates", "Sagates", M::lame, 10, { 44, 70, 48, 40, 46, 50 }, "brillant,métal,oriental" },

        // Glitch : Ratio, Index, Chute, Longueur, Bits, Hasard
        { "f-insecte", "Insecte", M::fm, 0, { 58, 48, 30, 26, 22, 42 }, "texturé,court,idm" },
        { "f-goutte", "Goutte", M::fm, 1, { 28, 22, 34, 34, 0, 26 }, "aéré,doux,idm" },
        { "f-clic", "Clic", M::fm, 2, { 46, 56, 14, 14, 30, 50 }, "texturé,court,glitch" },
        { "f-radio", "Fréquence", M::fm, 3, { 64, 62, 46, 38, 46, 60 }, "sale,texturé,glitch" },
        { "f-larve", "Larve", M::fm, 0, { 22, 66, 44, 40, 54, 34 }, "sale,texturé,psy" },

        // Tole : Hauteur, Metal, Resonance, Longueur, Frappe, Drive
        { "t-tole", "Tôle frappée", M::tole, 0, { 46, 56, 56, 46, 66, 34 }, "sale,métal,industriel" },
        { "t-fut", "Fût", M::tole, 1, { 40, 40, 44, 58, 60, 26 }, "lourd,métal,industriel" },
        { "t-chaine", "Chaîne", M::tole, 2, { 42, 58, 60, 46, 46, 14 }, "texturé,métal,industriel" },
        { "t-rouille", "Rouille", M::tole, 0, { 24, 26, 60, 40, 74, 58 }, "sale,massif,industriel" },

        // 0.3 : 88 sons de plus, regles pour s'ecarter de leurs voisins (test : distance entre empreintes)
        { "k-soufre", "Soufre", M::kick, 0, { 33, 72, 58, 20, 56, 28 }, "lourd,massif,sombre,deep dubstep", fRepli },
        { "k-abysse", "Abysse", M::kick, 2, { 40, 47, 80, 13, 82, 20 }, "lourd,doux,sombre,long,deep dubstep", fLune },
        { "k-gravier", "Gravier", M::kick, 0, { 45, 56, 34, 78, 24, 40 }, "texturé,sale,idm", fGrain },
        { "k-boue", "Boue", M::kick, 2, { 36, 33, 58, 33, 60, 75 }, "lourd,sale,sombre,trip-hop", fSouche },
        { "k-ecorce", "Souche", M::kick, 1, { 68, 31, 40, 47, 24, 39 }, "organique,acoustique,bois,folktronica", fSouche },
        { "k-balle", "Balle", M::kick, 2, { 58, 84, 42, 14, 16, 8 }, "rond,doux,house,funk", fRebond },
        { "k-gong", "Bourdon", M::kick, 0, { 42, 46, 66, 34, 30, 10 }, "texturé,long,froid,idm", fCloche },
        { "k-piston", "Piston", M::kick, 0, { 69, 41, 38, 81, 30, 63 }, "claquant,court,techno,industriel", fRepli },
        { "k-coque", "Coque", M::kick, 2, { 48, 19, 18, 43, 4, 18 }, "court,rond,froid,uk garage", fCloche },
        { "k-ogre", "Ogre", M::kick, 0, { 38, 82, 50, 52, 44, 84 }, "massif,sale,riddim,hard techno", fRepli },
        { "k-tapis", "Tapis", M::kick, 1, { 34, 32, 14, 1, 33, 0 }, "doux,acoustique,court,lo-fi", fDub },
        { "k-fusain", "Fusain", M::kick, 1, { 80, 57, 47, 36, 28, 79 }, "sale,acoustique,jungle,breakbeat", fGrain },

        { "s-orage", "Orage", M::snare, 13, { 34, 70, 60, 40, 60, 40 }, "massif,lourd,sale,dubstep" },
        { "s-cratere", "Cratère", M::snare, 13, { 22, 84, 40, 16, 44, 56 }, "lourd,massif,sombre,deep dubstep" },
        { "s-ferraille", "Ferraille", M::snare, 13, { 66, 46, 76, 78, 30, 66 }, "claquant,sale,froid,industriel" },
        { "s-carton", "Carton", M::snare, 14, { 44, 64, 40, 30, 18, 20 }, "court,doux,lo-fi,hip-hop" },
        { "s-bouchon", "Bouchon", M::snare, 14, { 77, 61, 57, 52, 22, 0 }, "court,claquant,rond,uk garage" },
        { "s-bulle", "Bulle", M::snare, 14, { 54, 40, 20, 70, 40, 4 }, "doux,aéré,synthèse,downtempo" },
        { "s-grele", "Grêle", M::snare, 15, { 76, 21, 60, 85, 40, 28 }, "texturé,claquant,froid,idm" },
        { "s-pluie", "Averse", M::snare, 15, { 40, 30, 20, 50, 56, 6 }, "texturé,aéré,doux,downtempo" },
        { "s-foulee", "Foulée", M::snare, 15, { 24, 86, 74, 36, 14, 46 }, "organique,lourd,acoustique,trip-hop" },
        { "s-maree", "Marée basse", M::snare, 16, { 16, 66, 8, 9, 56, 0 }, "lourd,massif,long,deep dubstep" },
        { "s-houle", "Houle", M::snare, 16, { 48, 40, 40, 60, 64, 20 }, "aéré,long,dub techno" },
        { "s-copeau", "Copeau", M::snare, 17, { 74, 39, 62, 51, 34, 33 }, "organique,texturé,bois,folktronica" },
        { "s-braise", "Braise", M::snare, 17, { 28, 60, 30, 26, 40, 50 }, "sale,texturé,sombre,trip-hop" },
        { "s-cuivre", "Cuivre", M::snare, 5, { 36, 76, 44, 44, 56, 10 }, "acoustique,long,rock" },
        { "s-militaire", "Caserne", M::snare, 7, { 67, 68, 54, 46, 22, 12 }, "acoustique,claquant,funk" },
        { "s-pave", "Pavé", M::snare, 3, { 26, 92, 72, 30, 22, 48 }, "lourd,massif,claquant,hip-hop" },
        { "s-papier", "Buvard", M::snare, 4, { 38, 64, 13, 28, 15, 9 }, "doux,sombre,organique,lo-fi" },
        { "s-eclat", "Éclat", M::snare, 8, { 80, 22, 70, 92, 18, 40 }, "claquant,court,froid,trap" },

        { "sf-souffle", "Souffle", M::snareFantome, 0, { 100, 85, 48, 91, 68, 100 }, "lié,doux,aéré" },
        { "sf-rimclair", "Rim clair", M::snareFantome, 0, { 11, 3, 100, 89, 28, 100 }, "lié,rim,claquant" },
        { "sf-roulee", "Mi-peau", M::snareFantome, 0, { 22, 56, 22, 15, 14, 100 }, "lié,sombre" },

        { "c-hangar", "Hangar", M::clap, 1, { 76, 70, 70, 86, 34, 30 }, "massif,long,techno" },
        { "c-nuit", "Nuit", M::clap, 0, { 36, 84, 72, 70, 10, 10 }, "lourd,sombre,doux,deep dubstep" },
        { "c-snap", "Claquement", M::clap, 2, { 10, 10, 70, 40, 84, 30 }, "claquant,court,trap" },
        { "c-eventail", "Éventail", M::clap, 0, { 90, 100, 30, 46, 80, 4 }, "aéré,texturé,idm" },
        { "c-bois", "Tablettes", M::clap, 1, { 8, 20, 90, 10, 24, 44 }, "court,organique,bois" },
        { "c-poing", "Poing", M::clap, 1, { 83, 24, 88, 18, 37, 95 }, "massif,sale,riddim" },

        { "h-soie2", "Fil d'argent", M::hat, 5, { 91, 43, 80, 6, 93, 0 }, "fin,brillant,aéré,court" },
        { "h-soieo", "Traîne", M::hat, 5, { 25, 95, 66, 33, 59, 32 }, "fin,aéré,ouvert,long,downtempo" },
        { "h-brume", "Buée", M::hat, 6, { 10, 54, 0, 100, 35, 70 }, "doux,aéré,sombre,texturé" },
        { "h-brumeo", "Buée ouvert", M::hat, 6, { 50, 95, 3, 74, 43, 44 }, "doux,aéré,ouvert" },
        { "h-cristal", "Cristal", M::hat, 7, { 75, 37, 89, 3, 85, 22 }, "froid,brillant,fin,court" },
        { "h-cristalo", "Cristal ouvert", M::hat, 7, { 25, 88, 81, 14, 51, 22 }, "froid,brillant,ouvert,long" },
        { "h-feuille", "Feuille", M::hat, 3, { 16, 26, 8, 96, 6, 87 }, "organique,texturé,sombre,folktronica" },
        { "h-graphite", "Graphite", M::hat, 2, { 62, 10, 68, 34, 39, 12 }, "sombre,fin,court,techno" },
        { "h-graphiteo", "Graphite ouvert", M::hat, 2, { 26, 80, 41, 65, 60, 22 }, "sombre,ouvert,techno" },
        { "h-aiguille", "Aiguille", M::hat, 1, { 94, 0, 91, 23, 91, 24 }, "claquant,court,fin,uk garage" },
        { "h-rouille", "Rouille", M::hat, 0, { 21, 43, 100, 36, 17, 57 }, "sale,sombre,trip-hop" },
        { "h-cage", "Cage", M::hat, 4, { 58, 19, 100, 8, 18, 54 }, "froid,texturé,industriel,idm" },
        { "h-poudre", "Poudre", M::hat, 2, { 87, 25, 0, 81, 61, 47 }, "aéré,fin,court,texturé" },
        { "h-carillon", "Carillon", M::hat, 5, { 15, 66, 86, 16, 41, 45 }, "texturé,froid,brillant,idm" },

        { "g-pluie", "Bâton de pluie", M::grains, 2, { 20, 92, 30, 58, 70, 90 }, "organique,long,aéré,shaker" },
        { "g-sel", "Sel", M::grains, 1, { 0, 0, 26, 81, 4, 46 }, "fin,court,brillant,shaker" },
        { "g-gousse", "Gousse", M::grains, 0, { 97, 31, 13, 16, 62, 55 }, "organique,sombre,shaker,folktronica" },
        { "g-grelots", "Grelots", M::grains, 4, { 66, 64, 10, 80, 50, 70 }, "brillant,organique,tambourin" },

        { "y-nappe", "Nappe", M::cymbale, 1, { 10, 3, 14, 75, 1, 100 }, "doux,aéré,long,sombre,crash" },
        { "y-splash", "Splash", M::cymbale, 1, { 84, 30, 80, 24, 70, 50 }, "court,brillant,acoustique,crash" },
        { "y-lame", "Ride froide", M::cymbale, 0, { 72, 34, 76, 29, 44, 16 }, "froid,brillant,ride,idm" },
        { "y-poubelle", "Couvercle", M::cymbale, 2, { 20, 40, 40, 34, 80, 40 }, "sale,court,industriel,métal" },
        { "y-temple", "Temple", M::cymbale, 3, { 20, 80, 24, 80, 24, 80 }, "organique,massif,sombre,long,asie" },

        { "p-frame", "Peau tendue", M::peau, 0, { 54, 73, 18, 15, 77, 32 }, "organique,claquant,court,conga" },
        { "p-grandtaiko", "Taïko géant", M::peau, 1, { 2, 50, 29, 84, 81, 16 }, "lourd,massif,long,asie" },
        { "p-dunun", "Doundoun", M::peau, 2, { 36, 31, 24, 67, 52, 30 }, "organique,lourd,afrique" },
        { "p-goutte", "Peau d'eau", M::peau, 5, { 62, 40, 74, 21, 4, 0 }, "organique,texturé,aéré,asie" },
        { "p-jarre", "Jarre", M::peau, 6, { 20, 71, 73, 44, 11, 2 }, "organique,doux,lourd,afrique" },
        { "p-voile", "Peau lointaine", M::peau, 7, { 61, 25, 15, 87, 5, 6 }, "organique,doux,long,downtempo" },
        { "p-tomfuse", "Tom laser", M::peau, 9, { 68, 20, 91, 27, 24, 29 }, "froid,synthèse,trap,tom" },
        { "p-caisse", "Caisse à thé", M::peau, 11, { 85, 41, 0, 8, 46, 30 }, "organique,bois,court,claquant" },

        { "l-galet", "Galets", M::lame, 0, { 81, 32, 28, 2, 87, 51 }, "organique,claquant,court,bois" },
        { "l-marimba", "Marimba", M::lame, 1, { 16, 34, 30, 52, 20, 40 }, "organique,doux,bois,afrique" },
        { "l-bambou2", "Mikado", M::lame, 2, { 70, 14, 89, 8, 78, 79 }, "organique,court,bois,texturé" },
        { "l-cloche2", "Clocher", M::lame, 3, { 30, 85, 69, 78, 50, 49 }, "lourd,long,métal,sombre" },
        { "l-bol2", "Petit bol", M::lame, 4, { 74, 90, 60, 84, 14, 70 }, "organique,doux,long,brillant,asie" },
        { "l-boite", "Boîte à musique", M::lame, 5, { 84, 59, 29, 45, 42, 49 }, "doux,fin,brillant,lo-fi" },
        { "l-glace", "Glaçon", M::lame, 7, { 94, 62, 70, 13, 66, 83 }, "froid,court,brillant,idm" },

        { "f-criquet", "Criquet", M::fm, 0, { 91, 49, 50, 15, 21, 55 }, "texturé,court,fin,idm" },
        { "f-mercure", "Mercure", M::fm, 1, { 60, 50, 60, 50, 0, 40 }, "aéré,froid,synthèse,idm" },
        { "f-morse", "Morse", M::fm, 2, { 83, 29, 50, 32, 79, 6 }, "court,froid,glitch" },
        { "f-panne", "Panne", M::fm, 3, { 30, 86, 30, 60, 84, 70 }, "sale,long,glitch,industriel" },
        { "f-bille", "Bille", M::fm, 1, { 17, 21, 14, 3, 0, 0 }, "doux,rond,court,downtempo" },
        { "f-moteur", "Moteur", M::fm, 3, { 8, 60, 80, 54, 30, 20 }, "lourd,sale,sombre,industriel" },
        { "f-lucioles", "Lucioles", M::fm, 0, { 74, 16, 40, 40, 40, 100 }, "aéré,texturé,fin,idm" },

        { "t-gouttiere", "Gouttière", M::tole, 1, { 70, 60, 70, 34, 40, 8 }, "métal,texturé,froid,industriel" },
        { "t-cle", "Trousseau", M::tole, 2, { 76, 80, 40, 24, 70, 6 }, "métal,texturé,court,brillant" },
        { "t-coffre", "Coffre", M::tole, 1, { 12, 20, 24, 36, 90, 60 }, "lourd,massif,métal,industriel" },
        { "t-plaque", "Plaque", M::tole, 0, { 80, 90, 80, 60, 40, 10 }, "métal,brillant,long,froid" },
    };
    return t;
}

const Son& sonDeDepart (droz::kit::Son s) noexcept
{
    static constexpr const char* t[] = { "k-house", "kf-tape", "s-boombap", "sf-effleure", "sf-rimsec", "c-mains", "h-aes", "h-aes", "h-aeso", "g-sable", "g-cabasa", "g-tambourin",
                                         "y-ride", "l-cloche", "y-voile", "p-tomaigu", "p-tom", "p-tombas", "p-conga", "l-wood", "l-clave", "l-cloche", "l-triangle", "p-djembe", "t-tole", "f-insecte" };
    static_assert (std::size (t) == (size_t) droz::kit::nbSons);
    const auto* q = trouverSon (t[(int) s < droz::kit::nbSons ? (int) s : 0]);
    return q != nullptr ? *q : sons().front();
}

const Son* trouverSon (const char* id) noexcept
{
    if (id != nullptr)
        for (const auto& s : sons())
            if (std::strcmp (s.id, id) == 0)
                return &s;
    return nullptr;
}

Kick formeKick (int forme) noexcept
{
    Kick k;
    auto harmo = [&k] (std::initializer_list<float> h) { int i = 0; for (float x : h) k.harmoniques[(size_t) i++] = x; };
    auto vol = [&k] (float x1, float y1, float c0, float c1) { k.volume.p[0].courbure = c0; k.volume.p[1] = { x1, y1, c1 }; };
    switch (forme)
    {
        case fRond:  k.etendue = 26; k.typeClick = 1; vol (0.3f, 0.7f, 0.0f, 0.4f); break;
        case fDeep:  k.etendue = 40; k.typeClick = 1; vol (0.4f, 0.72f, 0.05f, 0.35f); harmo ({ 0.12f, 0.05f }); break;
        case f808:   k.etendue = 24; k.typeClick = 2; vol (0.4f, 0.66f, 0.05f, 0.35f); harmo ({ 0.16f, 0.1f }); k.typeDrive = (uint8_t) Drive::lampe; break;
        case fDub:   k.etendue = 28; k.typeClick = 1; k.passeBas = 3200; vol (0.35f, 0.7f, 0.0f, 0.4f); break;
        case fTech:  k.etendue = 46; k.typeClick = 0; vol (0.4f, 0.7f, 0.05f, 0.45f); harmo ({ 0.1f }); k.plafondDb = -2.0f; break;
        case fHard:  k.etendue = 54; k.typeClick = 2; vol (0.5f, 0.75f, 0.0f, 0.4f); harmo ({ 0.2f, 0.18f, 0.08f }); k.typeDrive = (uint8_t) Drive::clipper; k.plafondDb = -5.0f; break;
        case fIndus: k.etendue = 40; k.typeClick = 1; vol (0.34f, 0.74f, 0.0f, 0.5f); harmo ({ 0.14f, 0.2f }); k.typeDrive = (uint8_t) Drive::clipper; k.plafondDb = -6.0f; break;
        case fPunch: k.etendue = 48; k.typeClick = 0; vol (0.34f, 0.76f, 0.0f, 0.5f); harmo ({ 0.1f }); k.plafondDb = -3.0f; break;
        case fAcoustique: k.etendue = 18; k.typeClick = 1; vol (0.24f, 0.55f, 0.1f, 0.5f); break;
        case fCarton: k.etendue = 17; k.typeClick = 1; vol (0.26f, 0.58f, 0.1f, 0.5f); harmo ({ 0.22f, 0.1f }); k.passeBas = 6500; k.typeDrive = (uint8_t) Drive::lampe; break;
        case fPsy:   k.etendue = 56; k.typeClick = 2; vol (0.5f, 0.8f, 0.0f, 0.6f); break;
        case fRock:  k.etendue = 14; k.typeClick = 1; vol (0.22f, 0.5f, 0.1f, 0.5f); harmo ({ 0.12f, 0.06f }); break;
        case fPeau:  k.etendue = 9; k.typeClick = 1; vol (0.22f, 0.52f, 0.1f, 0.5f); harmo ({ 0.16f, 0.05f }); k.passeBas = 7000; break;
        case fHouse: k.etendue = 38; k.typeClick = 0; vol (0.3f, 0.66f, 0.05f, 0.5f); harmo ({ 0.08f }); break;
        case fRiddim: k.etendue = 50; k.typeClick = 0; vol (0.42f, 0.82f, 0.0f, 0.55f); harmo ({ 0.16f, 0.16f }); k.typeDrive = (uint8_t) Drive::clipper; k.plafondDb = -4.0f; break;
        // Les ronds : pas de drive, peu d'aigu, une chute plus lente et un ventre qui tient
        case fGalet: k.etendue = 24; k.typeClick = 1; k.passeBas = 1500; vol (0.45f, 0.84f, -0.05f, 0.3f); k.hauteur.p[1] = { 0.32f, 0.3f, 0.35f }; break;
        case fLune:  k.etendue = 32; k.typeClick = 1; k.passeBas = 2200; vol (0.5f, 0.88f, -0.05f, 0.25f); k.hauteur.p[1] = { 0.36f, 0.26f, 0.3f }; harmo ({ 0.08f }); break;
        case fBulle: k.etendue = 40; k.typeClick = 1; k.passeBas = 3600; vol (0.4f, 0.8f, 0.0f, 0.3f); k.hauteur.p[1] = { 0.42f, 0.36f, 0.3f }; break;
        case fOeuf:  k.etendue = 15; k.typeClick = 1; k.passeBas = 1900; vol (0.36f, 0.74f, 0.0f, 0.35f); harmo ({ 0.3f, 0.04f }); k.typeDrive = (uint8_t) Drive::lampe; break;
        // 0.3 : des matieres que les premiers n'avaient pas
        case fGrain:  k.etendue = 34; k.typeClick = 3; vol (0.3f, 0.7f, 0.0f, 0.45f); harmo ({ 0.05f, 0.12f, 0.0f, 0.08f }); k.typeDrive = (uint8_t) Drive::lampe; break;
        case fRepli:  k.etendue = 36; k.typeClick = 0; vol (0.45f, 0.8f, 0.0f, 0.4f); harmo ({ 0.1f }); k.typeDrive = (uint8_t) Drive::repli; k.plafondDb = -3.0f; k.passeBas = 5200; break;
        case fCloche: k.etendue = 20; k.typeClick = 2; vol (0.28f, 0.6f, 0.1f, 0.4f); harmo ({ 0.1f, 0.0f, 0.24f, 0.0f, 0.16f }); break;
        case fRebond: k.etendue = 30; k.typeClick = 1; vol (0.35f, 0.66f, 0.0f, 0.3f); k.hauteur.p[1] = { 0.5f, 0.6f, -0.3f }; k.passeBas = 4200; break;
        case fSouche: k.etendue = 12; k.typeClick = 3; vol (0.2f, 0.62f, 0.2f, 0.5f); harmo ({ 0.3f, 0.2f, 0.1f }); k.passeBas = 2600; k.typeDrive = (uint8_t) Drive::lampe; break;
        default: break;
    }
    return k;
}

//==============================================================================
// Pistes, dans l'ordre du Drum Sequencer : kick, kick fantome, snare, snare fantome, hat, hat 2, hat ouvert, ride,
// shaker, clap, conga, cloche, puis rim, tom ou bois, crash, et une couleur propre au kit.
const std::vector<Kit>& kits()
{
    static const std::vector<Kit> t = {
        { "fumee", "Fumée", "Bass music", "lourd,massif,sombre,hybride,deep dubstep", 2,
          { "k-deep", "kf-sourd", "s-plomb", "sf-lie", "h-sombre", "h-sombre2", "h-sombreo", "y-sombre", "g-sable", "c-sombre", "p-cadre", "l-bol", "sf-rimgrave", "p-taiko", "y-voile", "f-goutte" },
          { 0, 0, 0, 0, 0, -1, 0, 0, 0, -1, 0, -2, 0, 0, 0, 0 }, 0.16f, 0.12f, 0.55f, 0.22f },
        { "cave", "Cave 140", "Bass music", "lourd,doux,sombre,hybride,deep dubstep", 2,
          { "k-cave", "kf-sourd", "s-cave", "sf-effleure", "h-aes2", "h-sombre2", "h-sombreo", "y-sombre", "g-sable", "c-sombre", "p-udu", "l-verre", "sf-rimgrave", "l-teck", "y-voile", "p-taiko" },
          { 0, 0, 0, 0, -1, -1, 0, 0, 0, -1, 0, -2, 0, 0, 0, 0 }, 0.24f, 0.2f, 0.66f, 0.18f },
        { "riddim", "Mâchoire", "Bass music", "claquant,massif,sale,synthèse,dubstep,riddim", 5,
          { "k-plomb", "kf-lie", "s-dubstep", "sf-lie", "h-909", "h-anneau", "h-909o", "y-machine", "g-machine", "c-sec", "t-rouille", "t-tole", "sf-rimsec", "f-moteur", "y-crash", "f-radio" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, 0, 0, 0, -1 }, 0.07f, 0.05f, 0.3f, 0.4f },
        { "ressort", "Ressort 174", "Bass music", "claquant,massif,hybride,drum & bass", 4,
          { "k-dnb", "kf-lie", "s-dnb", "sf-lie", "h-cage", "h-aes2", "h-909o", "y-lame", "g-graines", "c-poing", "p-tomfuse", "t-cle", "sf-rimclair", "p-tom", "y-crash", "f-clic" },
          { 0, 0, 0, 1, 0, 0, 0, 0, 0, -1, 0, -2, 0, 0, 0, 0 }, 0.09f, 0.06f, 0.32f, 0.42f },
        { "vieux-break", "Vieux break", "Bass music", "sale,acoustique,hybride,jungle,breakbeat", 4,
          { "k-fusain", "kf-tape", "s-jungle", "sf-lie", "h-rouille", "h-laiton2", "h-lofio", "y-ride", "g-tambourin", "c-ecrase", "p-tomaigu", "l-cowbell", "sf-rimclair", "p-tom", "y-crash", "k-gong" },
          { 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, -1, 0, 0, 0, -4 }, 0.12f, 0.08f, 0.36f, 0.34f },
        { "bitume", "Bitume", "Trap / Drill", "lourd,claquant,froid,synthèse,trap", 3,
          { "k-drill", "kf-tape", "s-galet", "sf-lie", "h-808", "h-8082", "h-808o", "y-machine", "g-machine", "c-sec", "p-tomfuse", "l-cowbell", "sf-rimsec", "l-wood", "y-crash", "h-carillon" },
          { 0, -2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -2 }, 0.08f, 0.06f, 0.36f, 0.4f },
        { "phonk", "Asphalte brûlé", "Trap / Drill", "massif,sale,synthèse,phonk,drill", 5,
          { "k-phonk", "kf-lie", "s-drill", "sf-lie", "h-808", "h-lofi", "h-808o", "y-machine", "g-machine", "c-ecrase", "p-tomtech", "l-cowbell", "sf-rimsec", "l-wood", "y-crash", "f-radio" },
          { 0, -2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, -2 }, 0.08f, 0.05f, 0.32f, 0.34f },
        { "trottoir", "Trottoir", "Hip-hop", "claquant,sale,acoustique,boom bap", 3,
          { "k-boombap", "kf-tape", "s-pave", "sf-lie", "h-laiton", "h-lofi", "h-laitono", "y-sombre", "g-papier", "c-doigts", "p-cajon", "l-boite", "sf-rim", "l-bambou", "y-splash", "g-grelots" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, -1, 0, 0, 0, 0 }, 0.09f, 0.04f, 0.28f, 0.32f },
        { "cassette", "Cassette", "Hip-hop", "doux,sale,acoustique,lo-fi", 1,
          { "k-poussiere", "kf-sourd", "s-papier", "sf-effleure", "h-lofi", "h-plume", "h-lofio", "y-sombre", "g-sable", "c-doigts", "p-bongo", "l-kalimba", "sf-rim", "l-marimba", "y-voile", "g-tambourin" },
          { 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0 }, 0.14f, 0.06f, 0.36f, 0.2f },
        { "bristol", "Bristol", "Downtempo", "lourd,sale,sombre,hybride,trip-hop", 2,
          { "k-bristol", "kf-lie", "s-bristol", "sf-lie", "h-lofi", "h-plume", "h-sombreo", "y-sombre", "g-papier", "c-sombre", "p-cadre", "l-bol", "sf-rimgrave", "p-tombas", "y-voile", "f-radio" },
          { 0, 0, 0, 0, 0, 0, 0, 1, 0, -1, 0, -1, 0, 0, 0, -3 }, 0.2f, 0.1f, 0.5f, 0.2f },
        { "lichen", "Lichen", "Downtempo", "organique,aéré,doux,acoustique,folktronica", 2,
          { "k-tronc", "kf-lie", "s-ecorce", "sf-effleure", "h-papier", "h-papier2", "h-papiero", "y-sombre", "g-papier", "c-pierre", "p-udu", "l-kalimba", "sf-rim", "l-bambou", "y-voile", "l-verre" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.18f, 0.14f, 0.42f, 0.4f },
        { "racines", "Racines", "Downtempo", "organique,lourd,acoustique,peau,folktronica", 2,
          { "k-racine", "kf-sourd", "s-balais", "sf-effleure", "h-aes", "h-papier2", "h-aeso", "y-ride", "g-coquilles", "c-pierre", "p-djembe", "l-kalimba", "l-os", "p-taiko", "y-gong", "p-tabla" },
          { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0 }, 0.2f, 0.12f, 0.52f, 0.34f },
        { "aes", "Rosée", "Downtempo", "aéré,doux,hybride,downtempo", 2,
          { "k-coton", "kf-sourd", "s-bulle", "sf-effleure", "h-givre", "h-aes2", "h-givreo", "y-sombre", "g-sable", "c-mains", "p-goutte", "l-verre", "sf-rim", "l-clave", "y-voile", "f-goutte" },
          { 0, 0, 0, 0, 1, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0 }, 0.24f, 0.22f, 0.62f, 0.46f },
        { "parquet", "Parquet", "House / Garage", "claquant,hybride,house", 3,
          { "k-house", "kf-lie", "s-house", "sf-lie", "h-909", "h-soie2", "h-909o", "y-machine", "g-cabasa", "c-909", "p-conga", "l-teck", "sf-rimsec", "l-bambou2", "y-crash", "l-clave" },
          { 0, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.1f, 0.08f, 0.34f, 0.42f },
        { "ruelle", "Ruelle", "House / Garage", "claquant,froid,synthèse,uk garage,uk bass", 3,
          { "k-garage", "kf-tape", "s-garage", "sf-lie", "h-909", "h-insecte", "h-givreo", "y-machine", "g-cabasa", "c-sec", "p-bongo", "l-wood", "sf-rimsec", "l-verre", "y-crash", "f-goutte" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.12f, 0.12f, 0.4f, 0.38f },
        { "hangar", "Hangar", "Techno", "massif,froid,synthèse,techno", 4,
          { "k-piston", "kf-lie", "s-techno", "sf-lie", "h-909", "h-graphite", "h-909o", "y-machine", "g-machine", "c-hangar", "p-tomtech", "t-gouttiere", "sf-rimclair", "p-tombas", "y-crash", "f-morse" },
          { 0, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0 }, 0.11f, 0.1f, 0.42f, 0.34f },
        { "brume", "Brume", "Techno", "doux,lourd,aéré,synthèse,dub techno", 2,
          { "k-dubtech", "kf-sourd", "s-houle", "sf-effleure", "h-aes", "h-sombre2", "h-aeso", "y-sombre", "g-sable", "c-sombre", "p-udu", "l-bol2", "sf-rim", "p-tomtech", "y-voile", "f-goutte" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0 }, 0.26f, 0.3f, 0.7f, 0.22f },
        { "enclume", "Enclume", "Techno", "claquant,sale,massif,hybride,industriel", 5,
          { "k-indus", "kf-tape", "s-indus", "sf-lie", "h-indus", "h-8082", "h-induso", "y-china", "g-machine", "c-ecrase", "t-fut", "t-tole", "sf-rimsec", "t-rouille", "y-crash", "t-chaine" },
          { 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.1f, 0.06f, 0.36f, 0.32f },
        { "parpaing", "Parpaing", "Techno", "claquant,sale,acoustique,industriel,électro", 4,
          { "k-justice", "kf-lie", "s-justice", "sf-lie", "h-laiton", "h-indus", "h-laitono", "y-ride", "g-tambourin", "c-ecrase", "p-tombas", "t-tole", "sf-rimsec", "t-fut", "y-crash", "t-chaine" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.08f, 0.04f, 0.26f, 0.42f },
        { "orbite", "Orbite", "Trance / Psy", "claquant,froid,synthèse,psytrance,trance", 4,
          { "k-trance", "kf-lie", "s-psy", "sf-lie", "h-cristal", "h-insecte", "h-cristalo", "y-machine", "g-machine", "c-909", "p-tomtech", "l-glace", "sf-rimsec", "f-lucioles", "y-crash", "f-insecte" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.11f, 0.14f, 0.44f, 0.42f },
        { "laiton", "Laiton", "Rock / Métal", "claquant,massif,acoustique,rock,métal", 4,
          { "k-metal", "kf-lie", "s-metal", "sf-lie", "h-laiton", "h-laiton2", "h-laitono", "y-ride", "g-grelots", "c-foule", "y-china", "y-cloche", "sf-rim", "p-tom", "y-crash", "p-tombas" },
          { 0, 0, 0, 0, 1, 1, 1, 1, 0, -2, 0, 0, 0, 1, 0, 1 }, 0.14f, 0.02f, 0.36f, 0.42f },
        { "feutre", "Feutre", "Funk / Soul", "doux,acoustique,funk,soul", 3,
          { "k-funk", "kf-lie", "s-funk", "sf-effleure", "h-laiton", "h-papier2", "h-laitono", "y-cloche", "g-coquilles", "c-mains", "p-tabla", "l-wood", "sf-rimsec", "p-tom", "y-voile", "p-bongo" },
          { 0, 0, -3, -1, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0 }, 0.1f, 0.03f, 0.28f, 0.4f },
        { "medina", "Médina", "Doum-tek", "organique,claquant,acoustique,peau,oriental,asie", 3,
          { "k-doum", "kf-sourd", "p-darbuka", "sf-effleure", "h-aes2", "h-papier2", "h-aeso", "y-sombre", "g-riq", "c-mains", "p-bendir", "l-sagates", "l-os", "p-ka", "y-voile", "p-bayan" },
          { 0, 0, 1, 0, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.14f, 0.05f, 0.4f, 0.4f },
        { "boiteux", "Sept et demi", "Aksak (boiteux)", "organique,acoustique,peau,oriental,balkans", 3,
          { "k-racine", "kf-lie", "p-riq", "sf-effleure", "h-papier2", "h-aes2", "h-papiero", "y-ride", "g-riq", "c-pierre", "p-darbuka", "l-sagates", "l-rim", "p-ka", "y-voile", "p-cadre" },
          { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.15f, 0.06f, 0.42f, 0.4f },
        { "ronde", "Ronde", "Ternaire", "organique,doux,acoustique,hybride,ternaire", 2,
          { "k-tronc", "kf-lie", "s-balais", "sf-effleure", "h-laiton", "h-papier2", "h-laitono", "y-ride", "g-coquilles", "c-mains", "p-djembe", "l-cloche", "sf-rim", "p-tom", "y-crash", "p-conga" },
          { 0, 0, 1, 0, 0, 0, 0, 1, 0, -1, 0, 0, 0, 0, 0, 0 }, 0.14f, 0.05f, 0.38f, 0.36f },
        { "terre", "Terre", "Syncopes", "organique,lourd,hybride,afro house,amapiano", 3,
          { "k-afro", "kf-lie", "s-planche", "sf-lie", "h-aes", "h-aes2", "h-909o", "y-machine", "g-coquilles", "c-mains", "p-conga", "l-cloche", "sf-rimsec", "p-log", "y-voile", "l-clave" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0 }, 0.14f, 0.14f, 0.44f, 0.4f },
        // 0.3 : dix kits batis sur les nouveaux sons
        { "abysse", "Abysse", "Bass music", "lourd,massif,sombre,long,deep dubstep", 3,
          { "k-abysse", "kf-sourd", "s-cratere", "sf-roulee", "h-sombre", "h-graphite", "h-graphiteo", "y-sombre", "g-gousse", "c-nuit", "p-grandtaiko", "l-cloche2", "sf-rimgrave", "p-dunun", "y-nappe", "t-coffre" },
          { -3, -1, 0, 0, 2, 2, 2, 1, 6, 0, 0, -1, 3, 0, 0, 0 }, 0.2f, 0.16f, 0.68f, 0.18f },
        { "ogre", "Ogre", "Bass music", "massif,sale,claquant,synthèse,dubstep,riddim", 5,
          { "k-ogre", "kf-lie", "s-orage", "sf-lie", "h-cage", "h-poudre", "h-909o", "y-poubelle", "g-machine", "c-poing", "t-coffre", "f-moteur", "sf-rimclair", "f-panne", "y-crash", "t-plaque" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 5, 0, 0 }, 0.08f, 0.06f, 0.34f, 0.36f },
        { "eclat", "Éclat", "Trap / Drill", "claquant,court,froid,trap", 4,
          { "k-808", "kf-tape", "s-eclat", "sf-lie", "h-aiguille", "h-poudre", "h-808o", "y-machine", "g-sel", "c-snap", "p-tomfuse", "l-boite", "sf-rimclair", "l-bambou2", "y-splash", "f-morse" },
          { -3, -3, 3, 0, 1, 4, 4, 3, 0, 1, 1, 0, 0, 0, 0, 0 }, 0.09f, 0.08f, 0.34f, 0.44f },
        { "grenier", "Grenier", "Hip-hop", "doux,sale,acoustique,lo-fi,hip-hop", 2,
          { "k-tapis", "kf-sourd", "s-carton", "sf-souffle", "h-rouille", "h-lofi", "h-lofio", "y-sombre", "g-gousse", "c-doigts", "p-caisse", "l-boite", "sf-rim", "l-marimba", "y-voile", "g-grelots" },
          { -2, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0 }, 0.15f, 0.07f, 0.38f, 0.24f },
        { "maree", "Marée basse", "Downtempo", "lourd,sale,sombre,hybride,trip-hop", 2,
          { "k-boue", "kf-lie", "s-braise", "sf-roulee", "h-rouille", "h-brume", "h-brumeo", "y-nappe", "g-pluie", "c-nuit", "p-jarre", "l-cloche2", "sf-rimgrave", "p-voile", "y-temple", "f-bille" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.22f, 0.14f, 0.56f, 0.22f },
        { "sousbois", "Sous-bois", "Downtempo", "organique,aéré,texturé,acoustique,folktronica", 2,
          { "k-ecorce", "kf-lie", "s-copeau", "sf-souffle", "h-feuille", "h-papier2", "h-papiero", "y-sombre", "g-gousse", "c-bois", "p-frame", "l-marimba", "l-os", "l-galet", "y-voile", "g-pluie" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0 }, 0.18f, 0.14f, 0.44f, 0.4f },
        { "pluie", "Averse", "Downtempo", "aéré,fin,texturé,hybride,downtempo,idm", 2,
          { "k-coque", "kf-sourd", "s-pluie", "sf-souffle", "h-soie2", "h-poudre", "h-soieo", "y-lame", "g-sel", "c-eventail", "p-goutte", "l-bol2", "sf-rim", "l-glace", "y-nappe", "f-lucioles" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.24f, 0.24f, 0.62f, 0.48f },
        { "circuit", "Court-circuit", "Techno", "claquant,froid,texturé,synthèse,idm,glitch", 4,
          { "k-gravier", "kf-tape", "s-craquelure", "sf-lie", "h-cristal", "h-cage", "h-anneauo", "y-lame", "g-sel", "c-snap", "f-morse", "f-mercure", "sf-rimclair", "t-cle", "y-splash", "f-criquet" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.12f, 0.16f, 0.4f, 0.42f },
        { "fonderie", "Fonderie", "Techno", "massif,sale,claquant,industriel,hard techno", 5,
          { "k-soufre", "kf-tape", "s-ferraille", "sf-lie", "h-indus", "h-cage", "h-induso", "y-poubelle", "g-machine", "c-hangar", "t-coffre", "t-gouttiere", "sf-rimsec", "t-cle", "y-crash", "t-plaque" },
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.1f, 0.07f, 0.4f, 0.3f },
        { "rebond", "Rebond", "House / Garage", "rond,claquant,hybride,uk garage,house", 3,
          { "k-balle", "kf-lie", "s-bouchon", "sf-lie", "h-aiguille", "h-graphite", "h-givreo", "y-machine", "g-cabasa", "c-sec", "p-frame", "l-galet", "sf-rimclair", "l-bambou2", "y-splash", "f-bille" },
          { 0, 0, 0, 0, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0.12f, 0.12f, 0.38f, 0.42f },
        // ---- Tribal (28/12) : six tambours de six endroits, les peaux devant, peu de metal
        { "djembe", "Cercle de djembés", "Tribal", "organique,claquant,acoustique,tribal,djembe", 4,
          { "k-tronc", "kf-lie", "s-planche", "sf-effleure", "h-papier2", "h-plume", "h-papiero", "y-sombre", "g-coquilles", "c-mains", "p-djembe", "l-cloche", "sf-rimsec", "p-bongo", "y-crash", "p-dunun" },
          { 0, 0, -2, 0, -3, -2, -3, -3, 1, 0, 4, 0, 0, 3, -3, 3 }, 0.12f, 0.04f, 0.36f, 0.42f },
        { "taiko", "Taïko", "Tribal", "massif,acoustique,sombre,tribal,taiko", 5,
          { "k-ogre", "kf-lie", "s-cratere", "sf-rimsec", "h-feuille", "h-plume", "h-brumeo", "y-nappe", "g-graines", "c-bois", "p-taiko", "l-bambou", "sf-rimclair", "p-grandtaiko", "y-gong", "p-tombas" },
          { 0, 0, -2, 3, -4, -2, -3, -2, -3, -1, 4, 1, 3, 3, -3, 2 }, 0.3f, 0.04f, 0.72f, 0.28f },
        { "chamane", "Chamane", "Tribal", "organique,sombre,aéré,tribal,downtempo,chamanique", 2,
          { "k-lune", "kf-sourd", "s-poussiere", "sf-souffle", "h-lofi", "h-plume", "h-lofio", "y-voile", "g-grelots", "c-doigts", "p-cadre", "l-os", "sf-rimgrave", "p-udu", "y-temple", "p-voile" },
          { 0, 0, -3, 0, -4, -2, -4, -2, 1, -1, 4, 1, 0, 2, -3, 2 }, 0.28f, 0.16f, 0.66f, 0.2f },
        { "derbouka", "Derbouka", "Tribal", "claquant,sec,acoustique,tribal,oriental,darbuka", 4,
          { "k-doum", "kf-sourd", "s-foulee", "sf-roulee", "h-soie2", "h-plume", "h-soieo", "y-sombre", "g-riq", "c-doigts", "p-darbuka", "l-sagates", "sf-rimclair", "p-bendir", "y-splash", "p-riq" },
          { 0, 0, -1, 0, -2, -1, -1, -2, 1, 0, 4, -1, 0, 2, -2, 2 }, 0.14f, 0.06f, 0.4f, 0.5f },
        { "tribaltek", "Rite", "Tribal", "lourd,texturé,hybride,tribal,techno,tribal techno", 5,
          { "k-techno", "kf-lie", "s-dubtech", "sf-lie", "h-graphite", "h-laiton2", "h-909o", "y-machine", "g-cabasa", "c-nuit", "p-conga", "l-teck", "sf-rimsec", "p-tombas", "y-crash", "p-ka" },
          { 0, 0, -1, 0, -3, -3, -3, -3, 0, 0, 3, 1, 0, 3, -3, 2 }, 0.16f, 0.14f, 0.46f, 0.38f },
        { "batucada", "Batucada", "Tribal", "claquant,fin,acoustique,tribal,samba,latin", 5,
          { "k-racine", "kf-sourd", "s-militaire", "sf-effleure", "h-laiton", "h-papier2", "h-laitono", "y-ride", "g-tambourin", "c-foule", "p-caisse", "l-wood", "sf-rimsec", "p-surdo", "y-crash", "p-tom" },
          { 0, 0, -1, 3, -4, -3, -5, -4, 1, -1, 3, 0, 0, 4, -3, 1 }, 0.12f, 0.03f, 0.42f, 0.5f },
    };
    return t;
}

const Kit* trouverKit (const char* id) noexcept
{
    if (id != nullptr)
        for (const auto& k : kits())
            if (std::strcmp (k.id, id) == 0)
                return &k;
    return nullptr;
}

Elan elanDuKit (const char* kit, int piste) noexcept
{
    using T = TypeElan;
    struct Ligne { const char* kit; int piste; T type; uint8_t longueur, coups; float niveauDb, timbre, creuxMs, presence; };
    static constexpr Ligne t[] = {
        { "fumee", 2, T::aspire, 4, 2, -5.0f, 0.4f, 18.0f, 0.3f },   { "cave", 2, T::souffle, 5, 2, -9.0f, 0.25f, 25.0f, 0.25f },
        { "riddim", 2, T::aspire, 4, 2, -3.0f, 0.75f, 14.0f, 0.35f }, { "riddim", 0, T::montee, 2, 2, -12.0f, 0.2f, 8.0f, 0.15f },
        { "ressort", 2, T::frappes, 2, 2, -9.0f, 0.45f, 0.0f, 0.2f }, { "bitume", 2, T::frappes, 2, 3, -10.0f, 0.6f, 0.0f, 0.2f },
        { "bristol", 2, T::aspire, 4, 2, -9.0f, 0.3f, 12.0f, 0.2f }, { "lichen", 10, T::frappes, 2, 2, -8.0f, 0.55f, 0.0f, 0.3f },
        { "racines", 10, T::frappes, 3, 3, -9.0f, 0.4f, 0.0f, 0.3f }, { "aes", 2, T::aspire, 6, 2, -8.0f, 0.7f, 10.0f, 0.25f },
        { "abysse", 2, T::aspire, 5, 2, -5.0f, 0.3f, 22.0f, 0.3f }, { "abysse", 10, T::montee, 4, 2, -11.0f, 0.3f, 15.0f, 0.15f },
        { "ogre", 2, T::souffle, 4, 2, -6.0f, 0.7f, 14.0f, 0.35f }, { "eclat", 2, T::frappes, 1, 3, -10.0f, 0.65f, 0.0f, 0.2f },
        { "maree", 2, T::aspire, 5, 2, -8.0f, 0.25f, 18.0f, 0.25f }, { "sousbois", 10, T::frappes, 2, 2, -9.0f, 0.5f, 0.0f, 0.3f },
        { "circuit", 2, T::montee, 2, 2, -12.0f, 0.7f, 6.0f, 0.2f }, { "fonderie", 2, T::aspire, 4, 2, -5.0f, 0.7f, 12.0f, 0.3f },
    };
    for (const auto& l : t)
        if (kit != nullptr && l.piste == piste && std::strcmp (l.kit, kit) == 0)
            return { (uint8_t) l.type, l.longueur, l.coups, 255, l.niveauDb, l.timbre, l.creuxMs, l.presence };
    return {};
}

//==============================================================================
droz::kit::Son roleSon (int piste, const Son* s) noexcept
{
    using S = droz::kit::Son;
    static constexpr S base[nbPistes] = { S::kick, S::kickFantome, S::snare, S::snareFantome, S::hatFerme, S::hatPedale, S::hatOuvert, S::ride,
                                          S::shaker, S::clap, S::conga, S::cloche, S::rim, S::tom, S::crash, S::peau };
    const S d = base[std::clamp (piste, 0, nbPistes - 1)];
    if (s == nullptr || piste < 10)
        return d;
    // Les percussions disent elles-memes ce qu'elles sont.
    const auto a = [s] (const char* e) { return std::strstr (s->etiquettes, e) != nullptr; };
    const auto est = [s] (const char* e) { return std::strcmp (s->id, e) == 0; };
    switch ((int) s->machine)
    {
        case (int) Machine::kick: return S::tomBasse;
        case (int) Machine::snareFantome: return S::rim;
        case (int) Machine::cymbale: return s->variante == 0 ? S::clocheRide : piste == 14 ? S::crash : S::metal;
        case (int) Machine::grains: return a ("tambourin") ? S::tambourin : S::cabasa;
        case (int) Machine::peau:
            if (a ("tom"))
                return est ("p-tombas") && piste == 15 ? S::tomBasse : S::tom;
            return piste == 10 ? S::conga : piste == 13 ? S::tom : S::peau;
        case (int) Machine::lame:
            if (est ("l-clave")) return S::clave;
            if (est ("l-triangle") || (est ("l-verre") && piste == 15) || est ("l-sagates")) return piste == 11 && ! est ("l-triangle") ? S::cloche : S::triangle;
            if (est ("l-rim") || est ("l-os")) return S::rim;
            return piste == 11 ? S::cloche : S::woodblock;
        case (int) Machine::fm: return S::glitch;
        case (int) Machine::tole: return piste == 11 ? S::cloche : piste == 10 ? S::conga : piste == 13 ? S::tom : S::metal;
        default: return d;
    }
}

Macros poserSon (Piste& p, const Son& s, bool garderPlace) noexcept
{
    p.active = 1;
    p.machine = s.machine;
    p.variante = s.variante;
    p.kick = formeKick (s.machine == Machine::kick ? s.forme : -1);
    p.sample = {};
    p.trimDb = 0.0f;
    droz::kit::copierNom (p.nom, s.nom);
    if (! garderPlace)
    {
        p.note = droz::kit::info (p.son).note;
        p.groupe = droz::kit::groupeParDefaut (p.son);
        p.sortie = 0;
        p.varianteDe = -1;
        p.coupePar = -1;
        p.coupePistes = 0;
    }
    Macros m;
    for (int i = 0; i < nbMacros; ++i)
        m[(size_t) i] = i < nbBase ? (float) s.macros[(size_t) i] * 0.01f : neutreMacro (i);
    return m;
}

float poidsVise (droz::kit::Son son, Machine m) noexcept
{
    using S = droz::kit::Son;
    switch ((int) son)
    {
        case (int) S::kick: return -14.5f;
        case (int) S::kickFantome: return -22.5f;
        case (int) S::snare: return -16.0f;
        case (int) S::snareFantome: return -23.5f;
        case (int) S::rim: return -21.5f;
        case (int) S::clap: return -18.5f;
        case (int) S::hatFerme: return -24.0f;
        case (int) S::hatPedale: return -25.5f;
        case (int) S::hatOuvert: return -23.5f;
        case (int) S::shaker: case (int) S::cabasa: case (int) S::tambourin: return -26.0f;
        case (int) S::ride: case (int) S::clocheRide: return -26.5f;
        case (int) S::crash: return -23.5f;
        case (int) S::tomAigu: case (int) S::tom: case (int) S::tomBasse: return -19.0f;
        case (int) S::triangle: return -27.5f;
        case (int) S::glitch: return -24.5f;
        default: break;
    }
    return m == Machine::tole ? -20.0f : m == Machine::peau ? -20.0f : -22.5f;
}

float poids (const float* g, const float* d, int n, double sr) noexcept
{
    // Ponderation K (ITU-R BS.1770) en deux filtres simples, puis la fenetre de 60 ms la plus forte.
    Svf plateauG, plateauD, basG, basD;
    for (auto* q : { &plateauG, &plateauD }) q->regle ((float) sr, 1500.0f, 0.7f);
    for (auto* q : { &basG, &basD }) q->regle ((float) sr, 38.0f, 0.5f);
    const int fen = std::max (1, (int) (0.06 * sr)), saut = std::max (1, fen / 4);
    std::vector<double> e ((size_t) (n / saut + 1), 0.0);
    for (int i = 0; i < n; ++i)
    {
        basG.traite (g[i]);
        basD.traite (d[i]);
        plateauG.traite (basG.haut);
        plateauD.traite (basD.haut);
        const double a = basG.haut + 0.58 * plateauG.haut, b = basD.haut + 0.58 * plateauD.haut;
        e[(size_t) (i / saut)] += a * a + b * b;
    }
    double plus = 0.0;
    for (size_t i = 0; i < e.size(); ++i)
    {
        double s = 0.0;
        for (size_t k = i; k < std::min (e.size(), i + 4); ++k)
            s += e[k];
        plus = std::max (plus, s);
    }
    return (float) (10.0 * std::log10 (std::max (1.0e-12, plus / (2.0 * fen))));
}

void rendreCoup (const Piste& p, const Macros& m, const Piste* mere, const Macros* mMere, double sr, std::vector<float>& g, std::vector<float>& d, float secondes, int coucheSeule, float force, Son2 sample)
{
    const int n = std::max (16, (int) (secondes * sr));
    g.assign ((size_t) n, 0.0f);
    d.assign ((size_t) n, 0.0f);
    auto v = std::make_unique<Voix>();
    v->prepare (sr);
    v->coucheSeule = coucheSeule;
    Frappe f;
    f.force = force;
    f.graine = 7;
    v->lancer (p, m, mere, mMere, f, sample);
    v->rendre (g.data(), d.data(), n);
}

Pesee mesurerPoids (Piste p, const Macros& m, const Piste* mere, const Macros* mMere, Son2 sample, float trimDb)
{
    p.trimDb = trimDb;
    std::vector<float> g, d;
    rendreCoup (p, m, mere, mMere, 48000.0, g, d, 0.6f, -1, 0.8f, sample);
    Pesee q { 0.0f, 1.0e-6f };
    for (size_t i = 0; i < g.size(); ++i)
        q.crete = std::max ({ q.crete, std::abs (g[i]), std::abs (d[i]) });
    q.poids = poids (g.data(), d.data(), (int) g.size(), 48000.0);
    return q;
}

float trimPour (droz::kit::Son son, Machine machine, const Pesee& q) noexcept
{
    // Un son tres bref pese peu : on borne sa crete plutot que de le pousser. Le clipper du kit fait le reste.
    const float creteMax = son == droz::kit::Son::kick || son == droz::kit::Son::snare ? -3.0f : -8.0f;
    return std::clamp (std::min (poidsVise (son, machine) - q.poids, creteMax - 20.0f * std::log10 (q.crete)), -40.0f, 30.0f);
}

void peser (Piste& p, const Macros& m, const Piste* mere, const Macros* mMere, Son2 sample)
{
    p.trimDb = trimPour (p.son, p.machine, mesurerPoids (p, m, mere, mMere, sample));
    bool mord = false; // saturation et grain dependent du niveau : la premiere mesure ne suffit pas
    for (int i = nbBase; i < nbMacros; ++i)
    {
        const auto e = info (p.machine).effets[i - nbBase];
        mord = mord || ((e == Effet::drive || e == Effet::grain) && m[(size_t) i] > 0.004f);
    }
    for (int tour = 0; mord && tour < 8; ++tour)
    {
        const float ecart = trimPour (p.son, p.machine, mesurerPoids (p, m, mere, mMere, sample, p.trimDb));
        p.trimDb = std::clamp (p.trimDb + ecart, -40.0f, 30.0f);
        if (std::abs (ecart) < 0.2f)
            break;
    }
}
} // namespace ddm::usine
