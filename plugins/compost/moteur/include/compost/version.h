#pragma once

// Versions du moteur de Compost. Le moteur ne depend ni de JUCE ni du plugin.
namespace compost
{
// Monte d'un cran (mineur) a chaque etape qui change le moteur ou ce qu'il produit (etape AA, audit du 05/12) :
// 0.18.0 etape U, 0.19.0 etape Z (notes imposees), 0.20.0 etape ZM (melodie : forme, passage, silences, liees, glide),
// 0.21.0 etape AC (melodie au-dessus des accords, arche a sommet unique, dynamique de phrase), 0.22.0 etape AD
// (cadence en fin de phrase, reprises d'accord mesurees, rythme harmonique qui accelere vers la cadence), 0.23.0 etape
// AE (courbe de tension, profils des parties de la forme), 0.24.0 etape AF (ornements d'accords), 0.25.0 etape AG
// (ternaire, swing, fantomes et charley ouvert de la batterie, dix jeux de basse), 0.26.0 etape AH (grooves, accords et
// melodie sur les accents de la batterie ou des accords), 0.27.0 etape AI (modulation : tons voisins, pivot, dominante
// du nouveau ton, retour au ton principal), 0.28.0 etape AJ (critique d'une piece entiere), 0.29.0 etape AK (messages de
// controle : courbes par role, ducking sur la grosse caisse), 0.30.0 etape AL (batterie hors 4/4 : 3/4, 5/4, 6/8, 7/8, 12/8,
// export a la duree reelle de la mesure), 0.31.0 etape AM (pitch bend de la melodie, reperes de la forme de la phrase), 0.32.0 etape AN (nappe), 0.33.0 etape AO (contrechant),
// 0.34.0 etape BB (grille texte en degres : champ "grille" des sections, compost grille, --grille), 0.35.0 etape BE
// (retouches faites dans Live : clip MIDI relu, lignes retouchees, accords reconnus, champ "retouches", --retouche),
// 0.36.0 etape BH (accordages du systeme : 19 et 31 pas, juste ; "export.accordage", MTS a l'export, --accordage), 0.37.0 etape CF (voix FX / Transitions :
// "roles.fx", piste FX canal 8 et sa courbe), 0.38.0 etape DB (suite des FX, en option : echo, coupure, descente de 808,
// balayage ; "roles.fx.echo", "coupure", "descente", "balayage" ; a reglages egaux, la musique de la 0.37.0).
inline constexpr const char* versionMoteur = "0.38.0";

// Format des fichiers de la base de connaissances (savoir/FORMAT.md).
// Il monte seulement quand un ancien fichier ne peut plus etre lu tel quel.
inline constexpr int formatBase = 1;
}
