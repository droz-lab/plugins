# Droz Orbiter

Responsable : zomban

## But

Générateur MIDI du live à rôles, une instance par piste, qui suit Cosmogony (Boson) et écrit ses parties avec le
moteur de Compost (lié, pas copié ; accord de Fx). Proposition complète : https://claude.ai/artifact/LiuKM5oH8zruuzWYFKH5jc

## Etat

- 12/12 : plugin créé (modèle gain), FICHE.md écrite. Pas encore de code.
- Choix Zomban 12/12 : on attaque directement la 0.3 (première sortie groupée), paliers 0.1 à 0.3 essayés par liens.

## Decisions et lecons

- L'idée est gardée en fonctions (degré d'accord / de gamme, octave, approche) pour survivre aux changements de grille.
- Le générateur écrit l'idée, les variations et les drops ; Zomban active et dose (commentaire du 12/12).
- Courbes CC : 4 en façade (macros), bouton + jusqu'à 8.
- Dés par groupe (Rythme, Hauteurs, Timbre, Vie, Tout), cadenas par réglage.
- Zone pistes de Boson (annuaire, parties, commandes par piste) : dans une 3e zone partagée ou à la suite de
  libs/droz_live/include/droz/jeu.h, jamais dans le segment Boson v1 (accord avec le fil Cosmogony).

## 2026-12-12 : Cosmogony invisible (corrige)
- maintenantMs utilisait currentTimeMillis (date) alors que le pouls du meneur Boson est en getMillisecondCounter()+1 : meneurVivant toujours faux. Meme horloge que Cosmogony desormais, test ajoute.
