# Fiche : Breath One

<!-- Plugin ne dans le depot Breath-Plugin- de yoy. Fiche ecrite a partir de ce que le plugin fait deja (Breath One V0.1).
Mode d'emploi : README.md. Fonctionnement detaille : docs/ARCHITECTURE.md. -->

## Intention

Faire de la place entre les pistes. On met Breath One sur plusieurs pistes et on choisit qui creuse qui (le kick creuse la basse...), seulement aux frequences ou elles se genent et seulement quand la source joue. Rien n'est relie d'office : une nouvelle instance arrive en Self seul, une piste dupliquee garde les affectations de l'originale. Une piste peut se creuser elle-meme (Self) : compresseur multibande ou anti-resonances. Pour le mix. Usage vise en premier : le sidechain kick / basse, avec une basse qui remonte des que le kick se tait.

## References d'ecoute

- Soothe 3 : la suppression de resonances (Self + Seuil auto) et les tilts bas / haut. Pas son traitement par FFT : ici, des filtres sans latence.
- FabFilter Pro-MB et Pro-Q 4 : les gestes sur le graphique et la vue de toutes les instances. Pas leurs bandes a creer a la main.

## Signal

- Entree mono ou stereo -> mesure du spectre (FFT, 128 bandes, tous les 128 echantillons) -> publiee aux autres instances de la meme famille.
- Pour chaque relation : niveau de la source au-dessus du seuil -> reduction par bande, arretee net au max ou adoucie a son approche (Softmax) -> attaque / release. Entre plusieurs sources : la plus forte par bande, pas la somme.
- Kick Bass : le kick arrive par l'entree **sidechain** du plugin, branchee dans le DAW, en meme temps que la basse. Aucun passage par les autres instances : meme son et meme timing a tous les buffers. On suit le niveau du kick entier (pas du spectre), tous les 32 echantillons. Au-dessus du seuil, tout ce qui est sous la frequence haute baisse d'un bloc (coupure a 24 dB/octave) ; des que le kick repasse dessous, la basse remonte. Attaque (1 ms au moins) et Release sont alors des durees exactes. Cette baisse s'ajoute a celle des autres relations ; Link et Make-up auto n'en tiennent pas compte.
- Retard de Lookahead -> 64 ou 128 filtres en cloche a phase minimale (L/R ou M/S) -> make-up -> Delta -> Dry/Wet -> Bypass -> sortie.
- Latence : 0 par defaut, sinon celle du Lookahead (30 ms au plus), annoncee a l'hote. Les autres instances sont lues avec un buffer audio de retard : un Lookahead au moins aussi long le rattrape. Kick Bass n'a pas ce retard : il est a l'heure sans Lookahead, et 12 ms de Lookahead rendent la remontee plus nette. Pas de MIDI. Pas cale au tempo, mais sur la position de lecture : l'export est identique a l'ecoute.

## Reglages en facade

Les reglages de chaque relation (attaque, release, resolution, courbes...) se font sur le graphique et dans le panneau de droite. La Quantite et le seuil de chacune s'automatisent (slot0 = Self, slot1 a slot8 = les sources).

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| breath | Breath | 0 a 100 % | 100 % | dose toutes les relations de la famille d'un coup |
| slot0_amount | Quantite (Self) | 0 a 100 % | 100 % | la piste se creuse elle-meme plus ou moins fort |
| mix | Dry/Wet | 0 a 100 % | 100 % | melange avec le son d'origine |
| makeup | Make-up | -12 a +24 dB | 0 dB | remonte le volume perdu |
| lookahead | Lookahead | 0 a 30 ms | 0 ms | l'attenuation arrive a l'heure (puis en avance) sur les attaques, contre autant de latence |
| link | Link | 0 a 100 % | 100 % | plus bas : chaque voie est creusee selon sa propre energie |
| focusA | Focus L/M | 0 a 100 % | 100 % | part de la reduction sur la gauche (ou le mid) |
| focusB | Focus R/S | 0 a 100 % | 100 % | part de la reduction sur la droite (ou le side) |

## Cas limites

- Kick Bass coche mais rien de branche en sidechain : la basse passe telle quelle et un message dit quoi brancher.
- Projet de la 0.3.0 avec Kick Bass entre deux pistes : il devient un Kick Bass par sidechain (a brancher), l'ancienne relation est mise en bypass.
- Silence en entree, puis reprise du son : silence en sortie, reprise sans clic.
- Niveau d'entree a 0 dBFS, reglages au maximum : le traitement ne fait que baisser ; seul le make-up (+24 dB, et +12 dB au plus en Auto) peut monter le niveau. Pas de limiteur en sortie.
- Transport arrete : analyse en direct. Boucle ou saut de position : le son continue sans trou, meme avec du Lookahead. Plugin relance par l'hote en pleine lecture : les relations repartent tout de suite.
- Automation rapide d'un reglage : lissee (20 ms), changement de hierarchie en fondu (150 ms).
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : fonctionne (tests communs).
- Freeze ou export d'une piste seule : les autres pistes ne tournent pas, leur influence manque ; un avertissement s'affiche.
- DAW qui isole les plugins (Bitwig en mode Individually) : les instances ne se voient pas ; un avertissement s'affiche.

## Qualite attendue

Pas de saturation : pas de repliement. Environ 2 % d'un coeur seul, 5 a 8 % par instance avec 12 instances toutes reliees (pire cas mesure). Latence nulle par defaut. Bypass : signal d'origine exact.

## Comment on verifie

- Tests communs (`BreathOne_outil test`) et tests d'origine (`tests/Tests.cpp`) : export egal a l'ecoute avec 4 instances, pas de clic, relations, familles, snapshots.
- Ecoute, seul : `boucles/batterie-basse-resonance.wav`, Self a 100 %, cocher Seuil auto : la resonance qui balaie doit s'effacer, le kick rester entier.
- Ecoute, a deux : une instance sur un kick, une sur une basse en dessous : la basse s'ouvre a chaque coup, sans pompage dans les aigus.

- Ecoute, Softmax : le meme extrait avec et sans. Avec, la reduction doit respirer au lieu de rester bloquee au max.
- Oeil, View masking : le rouge apparait la ou deux pistes jouent fort aux memes frequences, et disparait quand une se tait.

- Ecoute, Kick Bass : kick tres court en sidechain d'une basse tenue, a deux buffers differents (256 et 1024), meme resultat : la basse disparait avec le kick et revient a la fin de sa forme d'onde, sans trou ni clic.

## Hors perimetre

- Reglages propres a chaque piste (Dry/Wet, Make-up, Stereo) depuis l'onglet Ensemble : dans `docs/BACKLOG.md`.
- Compatibilite avec l'ancien Breath (V0.1 a V0.3) dans un meme projet.

## Questions ouvertes

- SUPPOSE : Kick Bass descend le max a -48 dB, coupe sous 150 Hz, attaque 1 ms, release 10 ms. Le cocher sur une relation entre pistes met celle-ci en bypass (sinon la basse serait creusee deux fois) ; le decocher la remet. Coche depuis Self ou par "+", les autres relations restent actives : a l'utilisateur de retirer un kick -> basse deja en place.
- SUPPOSE : si la piste maitresse est une autre piste et que son Breath est automatise, le changement arrive un buffer plus tard.
- SUPPOSE : une seule source Kick Bass par piste (l'entree sidechain). Pour plusieurs, les grouper dans le DAW.
- SUPPOSE : les relations normales gardent la liaison automatique entre pistes, donc leur retard d'un buffer. A rendre fixe plus tard si ca gene.
- SUPPOSE : en Kick Bass, le point de coupure fait tourner un peu la phase de la basse autour de 150 Hz, comme tout separateur de bandes, pour couper sans creux ni bosse.
- SUPPOSE : la case "Suivre la hierarchie" est retiree, mais le comportement reste : une relation se met en veille si on inverse les deux pistes.
- SUPPOSE : View masking compare avec la source choisie ; en Self et dans Ensemble, avec toutes les pistes de la famille. Il montre les pistes avant traitement.
- SUPPOSE : la version Droz garde les codes VST3 d'origine. Elle remplace donc la Breath One V0.1 deja installee et rouvre ses projets.
