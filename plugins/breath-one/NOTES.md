# Breath One

Responsable : yoy. Vient de son depot `YoY-coder/Breath-Plugin-`, etiquette `One-V0.1` (commit `b7dce2d`, 22/11/2026).

## Etat

- v0.4.0 (30/12/2026), demande de yoy : en 0.3.0 le timing de Kick Bass dependait du buffer (le kick arrivait par la memoire partagee).
  - Kick Bass lit maintenant l'entree sidechain (bus 1), au meme echantillon que la basse. Teste : son identique au bit pres de 16 a 2048
    echantillons de buffer et a l'export. Sans Lookahead : baisse a +2 ms, retour 15 ms apres la fin du kick ; avec 12 ms : +1 et 5 ms.
  - Source virtuelle `kSidechain` (indice 16, id "sidechain") : une relation comme les autres pour l'etat, l'annulation et l'automation,
    mais sans emplacement dans le Hub. Le niveau rapide publie dans le Hub en 0.3.0 est supprime.
  - Relecture par un second agent : premier kick encore lie au buffer si Breath < 100 %, automation perdue a la conversion 0.3.0, message
    "Aucun son" qui ne revenait pas, Matrice sans acces aux reglages. Corrige ; ces corrections-la ne sont pas relues.
  - Ecarte : latence fixe de 30 ms (gene pour jouer, et repose sur la latence vue par Ableton).
  - Les relations normales gardent leur retard d'un buffer : a rendre fixe si ca gene.
- v0.3.0 (29/12/2026), demandes de yoy apres essai de la 0.2.0 dans Ableton (kick -> basse). Le son change : le plugin n'etait dans aucun projet.
  - Kick Bass. Ne passe ni par la FFT ni par les cloches : fenetre de 85 ms dans le grave, et une cloche etroite met ~30 ms a s'installer
    a 50 Hz. `LevelFollower` (crete tenue une demi-periode) + `LowSplit` (gain direct sur le grave). Lookahead plus long que la synchro :
    on voit la derniere crete d'avance, la remontee part plus tot.
  - Mesure (note tenue, kick de 60 ms coupe net, buffer 256) : baisse a +1 ms du kick, basse revenue a -6 dB 5,7 ms apres sa fin avec
    17 ms de Lookahead, 14 ms avec 6,6 ms, 21 ms sans Lookahead.
  - Lookahead : le retard etait vide a chaque boucle (trou), sautait sans fondu, et la latence s'annoncait depuis le fil audio. Une instance
    relancee en pleine lecture perdait ses relations jusqu'au prochain depart. Verifie avec un hote VST3 JUCE, PAS dans Ableton.
  - Lookahead auto retire (parametre `autoLookahead` : ne pas reutiliser cet identifiant). Quantite a 100 % par defaut.
  - Cause du "0 sample" affiche par Ableton NON prouvee : la 0.2.0 annoncait deja bien sa latence a cet hote de test.
  - Relecture par un second agent : premier kick mal creuse, bord bas cache qui decalait la coupure, kick fantome (piste desactivee), basse
    coincee a l'arret, valeur non finie, synchro figee sur le buffer du projet. Tout corrige ; un test pour chacun sauf la synchro.
    Seconde relecture : quatre defauts mineurs (buffer de 16 a l'arret, relation en veille dephasee, Bypass All, fin d'export), corriges, non relus.
  - Laisse : Dry/Wet a 0 % en Kick Bass rend un son dephase autour de la coupure, pas l'original exact (Bypass, si).
    pluginval (niveau 5) a plante deux fois a sa fermeture avant les dernieres corrections ; la pile
    relevee est dans sa propre boucle d'evenements Linux, apres SUCCESS. Pas revu ensuite en 7 essais (ni en 6 sur la 0.2.0).
  - Grave en mode normal : plafonne par le niveau reel de la piste (`lowCapDb`), il retombe avec le son.
- v0.2.0 (29/12/2026), demandes de yoy :
  - Plus de relation d'office : nouvelle instance en Self seul, seuil fixe. Un projet d'avant la 0.2.0 garde ses relations
    implicites (`withExplicitRelations`, propriete `explicit` de l'etat du hub).
  - Duplication : memes affectations, et la copie a son propre emplacement d'automation (avant, regler l'une reglait l'autre).
  - Softmax (`RelationSettings::softLimit`), eteint par defaut. Le debordement de la Resolution garde la proportion du max,
    sinon il butait encore sur la courbe max faconnee.
  - Masking devient "Work on masking" ; "View masking" (affichage seul, garde dans l'etat de l'instance).
  - Case "Suivre la hierarchie" retiree, comportement garde.
  - Annuler ou changer de snapshot ne touche plus aux affectations d'une piste arrivee apres cet etat (`applyState`).
  - Relecture par un second agent : cinq defauts trouves et corriges, chacun du moteur a son test. Laisse : la case
    View masking est aussi dans Matrice, qui n'a pas de spectre.
- v0.1.0 (Droz, 29/12/2026) : premier passage dans la chaine Droz. Memes fonctions, memes parametres et meme son que
  Breath One V0.1 : `src/dsp` et `PluginProcessor` inchanges, rendu compare au bit pres sur la boucle, Self actif
  (seuil auto, 24 dB). Attention : aux reglages par defaut une piste seule ne creuse rien, `outil rendu` sort le son tel quel. Codes VST3 d'origine gardes
  (fabricant `Brth`, code `BrOn`) : les projets existants se rouvrent.
- Habillage Droz, demande par yoy : en-tete avec logo, couleurs, polices, potards, cases a cocher. Memes vues, memes gestes, sauf un :
  sur un potard on glisse, on ne clique plus directement sur une valeur. Info-bulles ajoutees la ou il en manquait.
- Dans le navigateur du DAW, le plugin passe du fabricant "Breath" a "Droz", et de la categorie "Dynamics / EQ" a "Fx".

## Decisions et lecons

- Titre "BREATH ONE" dessine par yoy (lettres decoupees) : EXCEPTION a l'habillage commun, demandee par yoy le 29/12/2026.
  Logo Droz, version et filet restent ceux de `drawHeader`. Ne pas le remettre au titre standard.
- Rouge `enregistre` de la charte utilise pour les conflits (View masking), a la demande de yoy.
- L'orange porte la reduction et les reglages. Une piste sans couleur donnee par le DAW prend donc une teinte
  `colours::track` autre que l'orange. Une piste orange dans le DAW reste orange sur le graphique.
- Famille Alpha : orange au lieu du bleu d'origine. Les quatre autres gardent une teinte proche.
- `src/ui/Theme.*` fait le pont entre les vues d'origine et `droz::ui` : aucune couleur en dur ailleurs.
- Quatre symboles manquent a Hanken Grotesk (fleches doubles, etoile, triple barre) : etoile dessinee, aide ecrite en mots.

## Defauts corriges a l'import (a reporter dans le depot d'origine s'il continue)

- Piste dupliquee : la copie recevait une relation Self fantome et sa Quantite Self automatisable revenait a 50 %
  (`BreathHub::restoreIdentity`, trouve par le test commun "etat").
- Graduations de la reduction (-3, -6, -9 dB...) jamais affichees : liste temporaire lue apres sa destruction
  (`SpectrumView::paint`).

## Laisse en l'etat

- Sans couleur du DAW, la 8e piste reprend la couleur de la 1re (7 teintes sans l'orange, 8 dans l'original).
- `docs/CHANGELOG.md` et `docs/BACKLOG.md` : historique d'origine. Les idees non cochees du backlog sont ouvertes a tous.
