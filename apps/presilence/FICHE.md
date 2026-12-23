# Fiche : Droz Pre-Silence

Appli annexe (pas un plugin), responsable : yoy. Hors Droz Software Center.

## Intention

Apres un export de mastering, ajouter un silence numerique (200 ms par defaut) avant le debut de l'audio,
sans rien changer d'autre au son. En option, convertir en meme temps la resolution et la frequence
d'echantillonnage (ex. master 24 bits / 48 kHz vers 16 bits / 44,1 kHz). Moment : livraison du master.

## References d'ecoute

- Le master lui-meme : en sortie "comme l'original", le fichier doit etre identique a l'echantillon pres,
  silence en plus. Rien a entendre d'autre que le silence.
- Conversion de frequence : qualite d'un convertisseur de mastering (r8brain, comme dans de nombreux editeurs audio).
  On n'en prend pas de "couleur" : le but est de ne rien entendre.

## Signal

Fichier WAV en entree (16, 24 ou 32 bits flottant, toute frequence, mono ou stereo) :

1. Lecture integrale en 64 bits flottants.
2. Si la frequence de sortie differe : reechantillonnage (r8brain, phase lineaire, 24 bits de qualite).
   Le retard du filtre est compense : le premier echantillon reste au meme instant.
3. Si le fichier doit etre rearrondi (resolution plus basse, frequence changee vers un format entier,
   flottant vers entier) : dither TPDF (seme, donc rendu reproductible), desactivable. Les echantillons qui depassent 0 dBFS apres conversion sont ecretes et comptes.
4. Silence numerique ajoute en tete : `round(silence_ms * frequence_sortie / 1000)` echantillons a zero exact,
   jamais dithere.
5. Ecriture d'un nouveau WAV a cote de l'original. Metadonnees du fichier (BWF, ISRC, infos) recopiees.

Hors ligne, pas de latence, pas de tempo. Traitement en tache de fond : la fenetre reste utilisable.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce que ca change |
|---|---|---|---|---|
| `silence_ms` | Silence | 0 a 2000 ms, par pas de 1 ms | 200 | longueur du silence ajoute en tete |
| `resolution` | Resolution | Comme l'original, 16 bits, 24 bits, 32 bits flottant | Comme l'original | resolution du fichier ecrit |
| `frequence` | Frequence | Comme l'original, 44,1, 48, 88,2, 96 kHz | Comme l'original | frequence du fichier ecrit (reechantillonnage) |
| `dither` | Dither | oui / non | oui | bruit de dither TPDF quand le fichier est rearrondi ; sans effet sinon |

On glisse un ou plusieurs WAV dans la fenetre (ou bouton "Choisir") : ils se rangent dans une liste d'attente,
rien n'est ecrit. On regle, puis le bouton **Print** (ou Entree) ecrit tous les fichiers de la liste avec les reglages
du moment. "Vider" retire la liste sans rien ecrire. Reglages gardes d'une ouverture a l'autre.

## Cas limites

- Fichier qui n'est pas un WAV, illisible ou vide : refuse avec un message, les autres fichiers continuent.
- Silence a 0 ms : seule la conversion eventuelle est faite.
- Fichier de sortie deja present : jamais ecrase, on ajoute `_2`, `_3`...
- Niveau a 0 dBFS : sans conversion, rien ne bouge. Avec reechantillonnage, des pics inter-echantillons peuvent
  depasser : ecretes et signales dans le pied de fenetre (nombre d'echantillons).
- Resolution plus haute que l'original (16 vers 24 bits) : pas de dither, valeurs recopiees exactement.
- Mono, stereo, plusieurs canaux ; 44,1 a 192 kHz en entree ; fichiers longs (plus d'une heure) acceptes.

## Qualite attendue

- "Comme l'original" partout : sortie identique bit a bit a l'entree apres le silence (verifie par l'essai).
- Reechantillonnage : bande passante jusqu'a ~0,45 x la plus petite frequence, rejection > 140 dB, pas de
  decalage dans le temps.
- Dither TPDF de +-1 LSB, sans mise en forme du bruit. Sortie 32 bits flottant : ni dither ni ecretage.

## Comment on verifie

- Essai automatique (`--essai`) : sinus et bruit fabriques, sortie relue, nombre exact de zeros en tete,
  echantillons identiques ensuite, longueur, format ; 48 -> 44,1 kHz : frequence et niveau du sinus conserves,
  aucun retard.
- Ecoute : un master de yoy, avant / apres, dans Live. Le debut doit tomber 200 ms plus tard, rien d'autre.

## Hors perimetre

- AIFF, FLAC, MP3 (un MP3 se refait a partir du WAV traite).
- Silence en fin de fichier, fondus, normalisation, limiteur.
- Mac et Linux (Linux compile seulement pour l'essai et les captures).
- Distribution par le Droz Software Center.

## Questions ouvertes

- Decide (yoy, 22/12/2026) : glisser ne lance rien, un bouton Print valide l'ecriture.
- Decide (yoy, 21/12/2026) : habillage Droz ; dither = interrupteur ; silence en champ libre 0-2000 ms ; copie a cote
  de l'original. Hors Software Center.
- SUPPOSE : nom "Droz Pre-Silence", dossier `apps/presilence`.
- SUPPOSE : fichier de sortie `<nom>_pre200ms.wav` ; si conversion, `<nom>_pre200ms_44k1_16b.wav`.
- SUPPOSE : le silence reste a zero exact, meme avec le dither allume (pas de souffle dans le silence).
- SUPPOSE : ecretage simple des pics apres reechantillonnage, signale, plutot qu'un limiteur qui changerait le son.
- SUPPOSE : on recupere l'appli en telechargeant l'artifact du run Actions (Windows), pas d'installeur pour l'instant.
