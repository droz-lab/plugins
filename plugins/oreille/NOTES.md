# Droz Oreille

Responsable : zomban

## But

Ecoute un musicien du live (energie, attaques, placement, note, couleur harmonique) et le dit a Cosmogony, qui propose des changements a valider. Le son passe tel quel.

## Etat

- 25/12, 0.4.0 (Zomban) : pilotable depuis TouchOSC par Cosmogony 0.11 (`droz/telecommande.h`). Le plugin a maintenant un Mappeur (réglages lus et changés par Cosmogony, identité gardée dans l'état : `instance_mappage`). Analyse et son inchangés.
- v0.2.0 (21/12) : 0.1 + 0.2 d'un coup (go Zomban « Tout ok puis 0.1 et 0.2 direct »). Analyse complete (energie, attaques, placement, note YIN, chroma 8 s, brillance, jeu deduit), visualiseur, publication dans la zone Boson « ecoute » (DrozBosonEcoute1, 20 fois/s) et inscription Boson v2 en role Musicien. Les propositions et le mix subtil sont dans Cosmogony.

- v0.3.0 (24/12) : « ? », engrenage et « i » communs à la série du live (PR commune #343). Analyse et son inchangés.

## Decisions et lecons

- Une instance par musicien, sur sa piste (sortie aux de l'ingé son). Le son n'est jamais modifie : test de transparence exacte.
- YIN calcule un echantillon sur deux apres decimation (~24 kHz) : charge 3.9 % -> 1.15 %, precision inchangee (< 1 cent sur 220 Hz).
- La tonalite est deduite cote commun (`droz::boson::ecoute::tonaliteDe`, profils Krumhansl) pour que Cosmogony et Oreille disent la meme chose.
- Looper audio = plus tard (4 couches, 16 mesures), pas commence.
