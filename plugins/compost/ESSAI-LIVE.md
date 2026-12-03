# Essai de Compost dans Ableton Live

But : savoir si la forme "un chef et des pupitres" tient dans Live, avant d'ecrire le moteur. Un quart d'heure.
Noter chaque reponse a cote de sa question, meme "ca ne marche pas" : c'est le resultat attendu de l'essai.
Premier passage fait le 2026-12-01 (Live 12.4.16) : resultats dans `NOTES.md`.

Installer : Droz Software Center > Compost > Installer. Puis Live > Preferences > Plug-ins > Rescanner.

## 1. Le plugin se charge et joue

1. Piste MIDI A : y deposer Compost (categorie Instruments). Laisser Mode = Chef, Role = Basse.
2. Monter Temoin a 50 %, lancer la lecture.
   - [ ] On entend la basse, calee au clic de Live ?
   - [ ] La grille avance, le pied affiche le tempo de Live ?
3. Arreter, relancer, boucler 2 mesures, changer le tempo en lecture.
   - [ ] Toujours cale ? Une note reste-t-elle pendue ?

## 2. La sortie MIDI vers une autre piste

1. Piste MIDI B avec un synthe. "MIDI From" = piste A. Dans la seconde liste, choisir "Compost" : Live propose
   "Post FX" par defaut, et avec ce choix rien n'arrive. Monitor = In, ou piste armee.
   - [ ] Compost apparait-il dans la seconde liste ?
   - [ ] Le synthe de B joue-t-il la basse ?
2. Sur A, passer Sortie a "Tous les roles".
   - [ ] B recoit-elle les quatre roles melanges ?
   - [ ] Dans B, enregistrer un clip : sur quel canal les notes arrivent-elles ? Peut-on choisir un canal dans "MIDI From" ?
3. Remettre Sortie a "Son role".

## 3. Chef et pupitres

1. Piste MIDI C : Compost, Mode = Pupitre, Role = Arpege, Temoin a 50 %. Piste D : idem, Role = Melodie.
   - [ ] Le pied du chef (piste A) affiche-t-il "2 pupitre(s) vu(s)" ?
   - [ ] Le pied des pupitres affiche-t-il "chef vu" ?
   - [ ] Les trois instances jouent-elles ensemble, sans decalage audible ?
2. Sur le chef, changer Tonique (La vers Do) en lecture.
   - [ ] Les pupitres suivent-ils tout de suite ?
3. Geler la piste C (Freeze), puis exporter la piste C seule.
   - [ ] Le pupitre joue-t-il encore la bonne tonique ?
4. Enregistrer le Set, fermer Live, rouvrir.
   - [ ] Modes, roles et tonique sont-ils revenus ? Le chef revoit-il ses pupitres ?

## 4. Glisser-deposer

1. Tirer le bouton "Glisser le clip" vers une case vide de la Session, puis vers l'Arrangement.
   - [ ] Un clip de 4 mesures arrive-t-il dans les deux cas ? Les notes sont-elles les bonnes ?

## 5. Si le temps le permet

- [ ] Meme essai avec la beta de Live 13 si elle est installee.
- [ ] Charge du processeur avec 8 pupitres.

## Resultat

A recopier dans `NOTES.md` (Ce que le palier 0 a appris) et, pour ce qui sert a tous, dans `docs/PIEGES.md`.

## Session de test (Set unique, depuis le 2026-12-03)

Fx teste Compost dans un seul Set, toujours le meme, sur le M2 :
`C:\PROJETS\0_TOOLS\Compost test Project\Compost test.als` (Live 12.4.16 Suite, 120 BPM).

| Piste | Devices | Mode | Role (canal) |
|---|---|---|---|
| Basse | Compost.amxd, Bassic | Pupitre | Basse (1) |
| Accords | Compost.amxd, Grand Piano | Chef | Accords (2) |
| Arpege | Compost.amxd, Plucked Keys | Pupitre | Arpege (3) |
| Melodie | Compost.amxd, Lead Thing | Pupitre | Melodie (4) |

Regles :
- Chaque etape qui ajoute un role ou un reglage a ecouter met ce Set a jour (piste ajoutee, pas de nouveau Set) et le
  dit dans NOTES.md. On ne cree pas d'autre Set d'ecoute.
- Le device `m4l/Compost.amxd` doit etre a jour dans la User Library
  (`Documents\Ableton\User Library\Presets\MIDI Effects\Max MIDI Effect\Compost.amxd`). Vu le 2026-12-03 : la copie du
  M2 datait de la 0.1.0 (menu Role a deux valeurs, Basse et Accords) alors que le plugin etait en 0.1.5 ; remplacee par
  celle de main (ancienne copie gardee en `.bak-0.1.0`). Le Software Center ne pose que le VST3 : il doit aussi poser
  le device (a faire, chaine 4).
- Construit par Claude via AbletonLiveMCP (pistes creees, devices charges un appel par geste, Mode et Role regles
  par les parametres du device), lecture verifiee : les quatre pistes sortent du son.
