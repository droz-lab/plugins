# Droz Vox

Responsable : yoy

## But

Chaine voix complete : autotune temps reel, 4 harmonies (A B C D), EQ dynamique, de-esser, compression, multibande,
doubleur, reverbe. Portage en C++ du prototype web de yoy (voir `carnet/yoy/`).

## Etat

- v0.1.0 (2026-12-10) : premiere version, tous les modules d'un coup. VST3, cible Windows (pas de compilation Mac).
  - Tests communs : 0 echec, 0 alerte (charge ~6 % d'un coeur a 48 kHz / 512). pluginval niveau 5 : passe (Linux).
  - Tune a Force 0 : sortie identique a l'entree retardee (bit pres) ; tous modules eteints : ecart -99 dB.
  - Correction comparee au prototype JS sur la meme prise : ecart moyen 0,1 cent, distance moyenne a la note juste
    10,4 cents (prototype 10,3).
- 2026-12-10, apres l'essai de yoy dans Ableton : interface refaite comme le prototype HTML (retour de yoy : "plus de
  gestion graphique des effets, plutot que plein de potards"). Avant la sortie de la 0.1.0, donc identifiants changes
  sans conversion d'etat :
  - Tune : jauge a geometrie tournante + frise + clavier des 12 notes (gamme Personnalisee, `tune_n0..11`), presets.
  - EQ : spectre avant / apres, double-clic aux extremites = coupe-bas / coupe-haut, Maj = fin.
  - De-esser : spectre, plafond, baisse par frequence, historique des S, bords a glisser.
  - Comp : forme d'onde entree / sortie, seuils a glisser dedans, reduction par etage, trois boites d'etage.
  - Multibande : 3 bandes fixes (`mb_bandes` retire, `mb_coup3/4` et bandes 4-5 retirees), seuils haut et bas dans le
    graphe, molette = ratio.
  - Doubleur : losange M/S du prototype.
  - Harmonies : 4 tranches toujours visibles, EQ 4 bandes par voix (`hX_eqB_*`) qui s'ouvre sur la vignette, bouton
    HARMONIES SEULES, `hX_degre` en entier -14..+14.
  - Reverbe : ecran Focus + brume, sections de potards, faders d'envois.
  - Fenetre par defaut 1180 x 820 (min 1060 x 760).

## Decisions et lecons

- Tune en flux : un compteur d'echantillons global, analyse YIN toutes les 4 ms, nettoyage (mediane, ilots, trous),
  anticipation de 30 ms, PSOLA par voix. Latence fixe = fenetre max + analyse + (3 + ilot + trou + anticipation + 3) pas,
  soit 8777 echantillons a 48 kHz. Plus le de-esser (STFT, 1024) : 9801 annonces, que les modules soient allumes ou non.
- Les harmonies sont produites par le meme Tune (courbes de hauteur par voix), puis retard "humain", coupe-bas/haut
  24 dB, volume, pan. L'envoi reverbe est pris apres le volume, avant le pan.
- Interrupteur du module harmonies renomme `harm_on` / `harm_seules` : `ha_on` est l'interrupteur de la voix A.
- Clipper du comp : ADAA ; il faut recalculer la primitive au point precedent quand la courbe change, sinon clic
  (trouve par le test "clics" sur `cp3_seuil`).
- Plages en dB avec centre 0 : pas de skew (sinon la plage est faussee).
- Comp : gain auto eteint par defaut (demande de yoy). Sur une prise chaude, le reglage par defaut baisse le niveau
  d'environ 8 dB : c'est le comp qui travaille, on remonte avec sa Sortie.
- Reverbe : moteur "hall" de CCB (mode moderne seulement), focus, largeur, retour.
- Securite : limiteur -3 dBFS (1 ms / 120 ms) puis plafond doux a -1 dBFS.
- Ecrans : le fil audio ecrit des anneaux d'atomiques (`vox::Sonde`, `HistoComp`, tableaux du de-esser et du Tune) ;
  l'interface les lit sans verrou et fait elle-meme la FFT des spectres (4096 points). Aucune couleur hors droz::ui.
- Latence (~204 ms) : Tune ~183 ms (analyse, nettoyage, anticipation, grains), de-esser ~21 ms. Un mode "direct"
  faible latence demanderait un second chemin d'analyse (decision a part, yoy a juste pose la question).

## Questions ouvertes

- SUPPOSE : Windows seulement en VST3 ; on ne lance pas la compilation Mac.
- SUPPOSE : une latence fixe d'environ 204 ms est acceptable (mix, pas d'enregistrement au casque).
- SUPPOSE : 8 bandes d'EQ (le prototype en avait 12) suffisent.
- SUPPOSE : le mode Post pan, le Vintage, le Freeze et le ducking de la reverbe attendent une version suivante.
- SUPPOSE : dans l'EQ, double-clic sur un point = le retirer (pas d'etat "eteinte mais gardee").
- SUPPOSE : Clipper du comp, sa durete se regle avec `cpN_ratio` (1 = doux, 20 = dur).
