# Compost : sortie OSC vers VJ et lumiere (etape BG)

Compost envoie ce qu'il joue en messages OSC 1.0 (UDP) a un logiciel de VJ ou de lumiere (Resolume, TouchDesigner,
QLC+, MadMapper, Max, Pure Data...). Propre a chaque instance (chef ou pupitre), coupe par defaut.

## Regler

Preferences (roue de l'en-tete) :
- **OSC (VJ, lumiere)** : Coupe / Allume, et **Essai** (envoie `/compost/essai` tout de suite).
- **Adresse OSC (hote:port)** : `127.0.0.1:9000` par defaut (cette machine). Une autre machine : son adresse IP, par
  exemple `192.168.1.20:7000`. Entree pour valider ; une adresse illisible est refusee. Double-clic : defaut.

Gardes dans l'etat de l'instance (le Set de Live), jamais dans un preset. La ligne d'etat dit "OSC vers ...".
L'export hors temps reel (Freeze, export de piste) n'envoie rien.

## Messages

| Adresse | Types | Arguments | Quand |
|---|---|---|---|
| `/compost/transport` | `i` | 1 lecture, 0 arret | au depart et a l'arret |
| `/compost/position` | `iif` | mesure (1...), temps dans la mesure (1...), tempo en BPM | a chaque temps (unite du denominateur : la noire en 4/4, la croche en 6/8), mesures et temps : voir plus bas |
| `/compost/accord` | `ssfi` | chiffrage (`V7`, `bVI`...), fonction (`T`, `S`, `D`, `Tx`, ou vide), tension de 0 a 1, case du cycle (1...) | a chaque accord qui commence, et a l'entree dans un accord (depart, saut) |
| `/compost/<role>/note` | `ii` | hauteur MIDI (batterie : numero General MIDI), velocite (0 : fin de la note) | a chaque note jouee par l'instance |
| `/compost/essai` | `s` | `Compost` | bouton Essai |

Roles (`<role>`) : `basse`, `accords` (ornements compris), `arpege`, `melodie`, `nappe`, `contrechant`, `batterie`. Une
instance n'envoie que les notes qu'elle joue : un chef en "Joue : Tous les roles" envoie tout, un pupitre son role.
Transport, temps et accords viennent du chef seul : allumer l'OSC sur le chef suffit pour la lumiere ; un pupitre allume
vers le meme logiciel ajoute ses notes sans doubler le reste.

Fonction : theorie de fonctions du style choisi, sinon celle de Quinn (`savoir/fonctions/quinn.json`) : T tonique,
S sous-dominante, D dominante, Tx tonique destabilisee (degres 6, 1, 3). Vide hors des systemes a douze pas.
Tension : la courbe de tension de la piece (harmonie, energie de la partie, arche), la meme que celle qui pilote les
velocites quand "Tension" est allumee.

Les messages partent a leur date (decalage dans le bloc audio compris), dans l'ordre de la musique, sans compensation de
latence (un hote qui calcule ses blocs en avance les envoie un peu tot ; sous Windows, environ 1 a 2 ms de jeu). Pas de
bundle : un paquet par message. Mesure et temps : depuis le debut de la derniere mesure de l'hote quand il le donne (une
signature qui change reste juste), sinon depuis le debut du morceau.

Coupe pendant la lecture : la fin de chaque note encore allumee et `/compost/transport 0` partent une fois. Allume pendant
la lecture : `/compost/transport 1` puis l'accord en cours. Une reprise sur place (muet, role) ne redit pas l'accord.

Adresse : IPv4 seulement (`localhost` = `127.0.0.1` ; un nom est resolu en IPv4 a chaque changement, puis toutes les 2 s
s'il ne se trouve pas). Introuvable ou envoi refuse : la ligne d'etat le dit ("adresse INTROUVABLE"), comme les messages
perdus.

## Essayer sans logiciel

`python3 plugins/compost/outils/osc/recepteur.py 9000` affiche chaque message recu. Le test `etapeBG`
(`tests/routage_tests.cpp`) fait la meme chose avec une prise UDP locale.

## Exemples de branchements

- Resolume : Preferences > OSC, port d'entree 9000 ; mapper `/compost/accord` (tension) sur l'opacite d'une couche,
  `/compost/batterie/note` sur un declenchement de clip.
- QLC+ : entree OSC sur l'univers, port 9000 ; un canal par adresse.
- TouchDesigner : OSC In DAT sur le port 9000.
