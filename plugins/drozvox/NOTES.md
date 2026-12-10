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

## Questions ouvertes

- SUPPOSE : Windows seulement en VST3 ; on ne lance pas la compilation Mac.
- SUPPOSE : une latence fixe d'environ 204 ms est acceptable (mix, pas d'enregistrement au casque).
- SUPPOSE : 8 bandes d'EQ (le prototype en avait 12) suffisent.
- SUPPOSE : l'EQ 4 bandes par voix d'harmonie, le mode Post pan, le Vintage et le Freeze de la reverbe attendent une version suivante.
- SUPPOSE : Clipper du comp, sa durete se regle avec `cpN_ratio` (1 = doux, 20 = dur).
