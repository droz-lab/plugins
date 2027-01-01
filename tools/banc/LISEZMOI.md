# Banc d'essai

Compost et Humus dans une page web, avec leur vrai moteur : ce sont les sources du depot, compilees en WebAssembly. Un Compost chef joue les huit roles, huit Humus les font sonner, `pont.cpp` tient le role de Live. On choisit un preset, on isole une voix, on bouge les reglages, on note ce qui cloche. Rien a installer, marche au telephone.

Quand s'en servir : `docs/METHODE.md`, partie 1, « Ou essayer ».

## Fabriquer la page

```
python3 tools/banc/construire.py --servir              les fichiers tels qu'ils sont ici, page sur http://localhost:8123
python3 tools/banc/construire.py --ref origin/fx/x     une branche en cours, sans toucher a la sienne
```

Une minute par version. La premiere fois, Emscripten (licence MIT) s'installe dans `build/banc/emsdk`. Tout sort dans `build/banc/page/`. Chaque version s'ajoute au menu Version, pour comparer la version publiee et celle en cours.

## Mettre a jour la page en ligne (pour un Claude)

La page est un artifact prive, un par personne : son lien est dans la memoire du projet, pas ici. La publier sur une adresse ouverte a tous se demande d'abord a la personne.

1. Lire le `versions.json` en ligne et l'enregistrer dans un fichier.
2. `python3 tools/banc/construire.py --ref origin/<branche> --versions <ce fichier>`
3. Publier sur le meme artifact les fichiers listes sous « A publier », retirer ceux listes sous « A retirer ».
4. Ne pas recreer l'artifact : les remarques y sont rangees (base `db`, collection `remarques`).

Une remarque donne la version et le commit, le preset, la voix, l'identifiant du son, les mots choisis, le texte, et chaque reglage bouge avec sa valeur avant et apres. Une fois traitee, y ecrire `reponse` : la personne la voit sous sa remarque.

## Mesurer l'equilibre des presets

`node tools/banc/mesurer.js build/banc/page/versions/main --presets psytrance,dub > mesures.json` : niveau percu, cretes et
grave de chaque voix et du melange, sans navigateur. `--part 0/4` decoupe les 61 presets en quatre taches a lancer en
parallele (3 a 4 minutes en tout). `--gains fichier.json` essaie une correction de niveau par voix sans recompiler.
Avec `--wav <dossier>` : le son de chaque voix en WAV. Pour regler un seul son en boucle : `plugins/humus/outils/sonder.js` (`banc_solo`).

## Ce que le banc ne dit pas

Tempo suivi par le DAW, automation, charge du processeur, reouverture d'un Set, fenetre du plugin : dans Live. L'accordage (micro-tonal) non plus : il passe par le MPE, que le banc ne suit pas. Un limiteur protege la sortie de la page ; il n'agit qu'au-dessus de -2 dB.

Controle du 31/12/2026, version native et version web de Compost 0.9.0 et Humus 0.9.0, 16 secondes d'Ambient, Psychill et Psytrance : les memes messages MIDI, au meme instant ; niveau par bande de frequences egal a 0,15 dB pres.

## Comment c'est fait

- `CMakeLists.txt` : prend tout `plugins/compost/src` sauf la fenetre : un fichier ajoute a Compost suit tout seul. Pour Humus, la liste est ecrite : un nouveau `.cpp` s'y ajoute. JUCE et choc : les versions du depot.
- `adaptation/` : ce qu'un navigateur n'a pas. `fils.cpp` fait tourner les fils de JUCE a tour de role, `minuterie.cpp` regle les minuteries sur le son calcule et non sur l'horloge : meme rendu sur une machine lente.
- `page/ouvrier.js` : le moteur dans un fil a part. `page/index.html` : l'interface et le son.

## Ajouter un plugin (Canopee...)

Un appel a `plugin()` dans `CMakeLists.txt`, son processeur dans `pont.cpp`. Condition : que le moteur se compile sans la fenetre, donc que `PluginProcessor.cpp` ne demande a `PluginEditor.h` que la classe de l'editeur.
