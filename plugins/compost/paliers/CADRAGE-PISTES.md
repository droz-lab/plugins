# Compost : cadrage des pistes (un role, une piste dans Live)

Cadrage seul. Ecrit le 2026-12-03 par Claude apres l'essai de l'etape J sur le M2 (`NOTES.md`, "Essai du
2026-12-03"). `DECISIONS.md` fait foi (section "Pistes") : on garde trois chemins, device Max for Live, groupes
replies et option port. Ce fichier dit ce qu'il reste a construire et ce que Fx doit trancher.

## 1. Les trois chemins

| Chemin | Demande | Pistes par role | Etat |
| --- | --- | --- | --- |
| Device Max for Live (Compost dans `vst~`, synthe apres) | Live Suite ou Max for Live | 1 | essai `m4l/`, verifie sur Windows |
| Groupes replies (Compost puis piste de son, "MIDI From") | rien | 2, vues comme 1 | marche depuis 0.0.2, modele a monter |
| Port MIDI (option `port_virtuel`) | un bouclage MIDI du systeme | 1 + le port | code 0.0.13, jamais essaye dans Live |

## 2. Device Max propre

Fait le 2026-12-03 dans la nuit (`m4l/Compost.amxd`, `m4l/build.py`) : points 1, 2, 3 et 5 ci-dessous, Mode et
Role seulement. Verifie sur le M2 : roles separes depuis la face (basse 43 45, accords 59 a 74), modele "Compost deux
roles" refait et rouvert (Pupitre, Basse, bouton Ouvrir). Les menus du device font foi : un changement fait dans la
fenetre de Compost n'y remonte pas, et le device renvoie ses deux reglages a Compost a chaque chargement.

Ce qui manquait au device d'essai :

1. Mode, Role (et peut-etre Sortie) dans la face du device, en `live.menu` relies aux parametres de Compost par
   `vst~` (message `params` pour les noms, puis reglage par index). SUPPOSE : les parametres VST3 de Compost sont
   exposes par `vst~` sous leur nom ; a verifier dans la console Max.
2. Bouton "Ouvrir Compost" a la place du message "open". Retirer les `print` de diagnostic.
3. Nom du device : "Compost" (fichier `Compost.amxd`), habillage : couleurs de `docs/HABILLAGE.md` si `live.*` le
   permet. SUPPOSE : pas de charte imposee aux devices Max, `droz::ui` ne s'y applique pas.
4. Livraison : `m4l/build.py` genere le `.amxd` ; le Droz Software Center ne pose que des VST3. SUPPOSE : le device
   part dans la Release de Compost (zip a part), pose a la main dans la User Library.
5. Modele "Compost deux roles" refait avec ce device.

A verifier avant de dire "fait" : export audio et gel de piste (rendu hors temps reel de `vst~`), Mac, deux devices
plus un Compost natif ensemble, recharge du device (Max dit que recharger un device remet ses reglages : ici l'etat
de Compost vit dans `vst~`, a verifier).

## 3. Groupes replies

Rien a coder. Monter le modele "Compost groupes" (marche a suivre dans `NOTES.md`, option C) sur une machine sans
Max for Live, ou le documenter dans l'aide de Compost pour YoY et Zomban.

## 4. Port MIDI

Garde tel quel en option. Essai a faire seulement quand un bouclage existe (protocole dans `NOTES.md`, etape J).
SUPPOSE : pas d'installation de loopMIDI ou du SDK Windows MIDI Services tant que Fx ne le demande pas.

## 5. Questions pour Fx

1. Mode et Role dans la face du device, ou aussi d'autres reglages (Sortie, Temoin) ? SUPPOSE : Mode et Role.
2. YoY et Zomban ont-ils Live Suite (donc Max for Live) ? Sinon les groupes sont leur chemin.
3. Le device part-il dans la Release de Compost, ou dans un depot ou dossier Drive a part ?
