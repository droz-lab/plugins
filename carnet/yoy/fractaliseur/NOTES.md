# Fractaliseur : prototype HTML (yoy, 2026-12-10)

Idee : automatiser le "fractalizer" de la video de Mr. Bill. Un son passe dans une chaine d'etages ; chaque etage
reprend le rendu precedent, le retourne, ajoute un effet a queue, rend tout (queue comprise), le retourne, et
l'emboite avec ce qui existe. La queue retournee devient l'appel de l'etage d'apres : ca s'emballe.

Reference d'ecoute : le Fractal_Riser de yoy (10,6 s). Analyse : son retourne qui gonfle (0-0,3 s), echos
ping-pong francs qui se resserrent (190 puis 130 ms), nappe de reverb retournee qui monte de ~25 dB jusqu'a une
coupure seche (7,33 s), petite queue a -45 dB.

## Ouvrir
`index.html` dans un navigateur (marche en local, double-clic). Sons de test integres, ou glisser un son.

## Ce que fait un etage (fractal-dsp.js)
1. Retourner avant (option)
2. Effet a queue, rendu complet : Ping-pong, Reverb longue, Spirale (copies plus rapides et plus aigues),
   Echo a bande, Resonateur (accords), Nuage (granulaire)
3. Queue coupee a "Queue" dB sous son pic (sinon l'appel commence par des secondes muettes)
4. Sec / Effet / Niveau, puis Retourner apres (option)
5. Placement : A la suite, Avant, Par-dessus, Remplace ; "Emboite" = chevauchement
Global : longueur max (on garde la fin, c'est le drop), calage sur la mesure (silence ajoute au debut), graine.
Tout est seme : meme recette + meme graine = meme son.

## Decisions
- Prototype HTML d'abord (yoy). Effets : ping-pong et reverb, puis extrapoles (effets a queue).
- SUPPOSE : le plugin sera un instrument (on y glisse un son, on le declenche par note ou transport), WAV
  final glissable vers Live. A confirmer.
- Le moteur est ecrit pour se traduire en C++ tel quel (boucles par echantillon, pas d'API Web Audio).
