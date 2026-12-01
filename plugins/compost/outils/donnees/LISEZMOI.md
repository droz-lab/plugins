# Outils de donnees de Compost

Scripts Python de preparation et de verification. Jamais embarques, jamais lances par la compilation.

## oracle_music21.py

Compare le moteur a music21 : memes notes pour les modes et pour les accords chiffres.

```
python -m venv venv && venv/bin/pip install -r requirements.txt
```

- `python oracle_music21.py generer ../../moteur/tests/donnees/oracle/music21.json` : reecrit le fichier de reference.
  Le test `compost_moteur` le relit a chaque passage, sans Python. A relancer quand la grille change ou quand on
  monte music21 (version dans `requirements.txt` et en tete du fichier).
- `python oracle_music21.py verifier releve.json` : sens inverse. `releve.json` est la sortie de
  `compost_moteur_releve <dossier savoir>` : tous les modes de la base et tous leurs accords.

Deux ecritures sont comparees : l'ecriture de reference (sans mode, music21 interroge en ton majeur) et le
chiffrage classique, lu dans sept modes que music21 connait (majeur, mineur, dorien, phrygien, lydien, mixolydien,
locrien).

Ce que l'oracle ne couvre pas :

- les modes absents de music21 (pentatoniques, union pentatonique, `fx-mineur-plus`), verifies par les tests du moteur ;
- les chiffrages classiques ou music21 suit une autre regle que Compost. Trois filtres, dans `comparable()` : `vi` et
  `vii` en minuscules en mineur (music21 les hausse), septieme sur une triade etrangere au mode (music21 ne la prend
  pas dans le mode), accord hors du vocabulaire du systeme (Compost le refuse).

music21 : licence BSD-3. Rien de music21 n'est copie dans le depot, seulement les noms de notes qu'il calcule.
