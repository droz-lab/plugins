# Breath One

Responsable : yoy. Vient de son depot `YoY-coder/Breath-Plugin-`, etiquette `One-V0.1` (commit `b7dce2d`, 22/11/2026).

## Etat

- v0.1.0 (Droz, 29/12/2026) : premier passage dans la chaine Droz. Memes fonctions, memes parametres et meme son que
  Breath One V0.1 : `src/dsp` et `PluginProcessor` inchanges, rendu compare au bit pres sur la boucle, Self actif
  (seuil auto, 24 dB). Attention : aux reglages par defaut une piste seule ne creuse rien, `outil rendu` sort le son tel quel. Codes VST3 d'origine gardes
  (fabricant `Brth`, code `BrOn`) : les projets existants se rouvrent.
- Habillage Droz, demande par yoy : en-tete avec logo, couleurs, polices, potards, cases a cocher. Memes vues, memes gestes, sauf un :
  sur un potard on glisse, on ne clique plus directement sur une valeur. Info-bulles ajoutees la ou il en manquait.
- Dans le navigateur du DAW, le plugin passe du fabricant "Breath" a "Droz", et de la categorie "Dynamics / EQ" a "Fx".

## Decisions et lecons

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

- A DECIDER par yoy, defaut deja present dans l'original : apres duplication d'une piste qui en creuse une autre (Kick >
  Basse), la Quantite et le Seuil de l'original et de la copie restent lies (meme `slot` dans `BreathHub::restoreIdentity`).
  Piste : `slot = -1` sur la copie quand elle est la source. Change un comportement, donc pas touche a l'import.
- Sans couleur du DAW, la 8e piste reprend la couleur de la 1re (7 teintes sans l'orange, 8 dans l'original).
- `docs/CHANGELOG.md` et `docs/BACKLOG.md` : historique d'origine. Les idees non cochees du backlog sont ouvertes a tous.
