# Etape CE2 (chaine 8) : complete le repertoire de la banque principale selon les reponses de Fx aux questions de CE1
# (CHAINE-8.md) : environ 45 presets (trois par esthetique), crans du curseur Morceau par tempo croissant (a tempo egal :
# l'ordre du grand menu), patron bossa pour la salsa en attendant un patron de salsa, ton mineur+ (fx-mineur-plus) pour la
# psytrance et la Goa. Lance une fois ; relancer ne change rien (les presets deja la sont gardes).
#
#   python3 -I -X utf8 repertoire_ce2.py
import json, os

ICI = os.path.dirname(os.path.abspath(__file__))
REPERTOIRE = os.path.normpath(os.path.join(ICI, "..", "..", "recettes", "banque", "repertoire.json"))

FAMILLES = ["savant", "guitares", "afro-americain", "caraibes-latin", "electronique"]


def preset(id_, nom, famille, esth, tempo, mesure, forme, grille, poids, ton, gamme, sons, duree, motif, basse, arp, vit,
           mel, contre, nappe, batt, muets, fx, liens, plage=None, extra=None, note=None):
    r = {"poids": {poids: 100}, "tonique": ton, "gamme": gamme, "sons": sons, "duree_accord": duree, "motif": motif,
         "basse_jeu": basse, "arpege_ordre": arp, "arpege_vitesse": vit, "melodie_densite": mel, "contrechant_jeu": contre,
         "nappe_motif": nappe, "batterie_patron": batt}
    r.update(extra or {})
    x = {"id": id_, "nom": nom, "famille": famille, "cran": 0, "esthetique": esth, "tempo": tempo, "plage_tempo": plage,
         "mesure": mesure, "forme": forme, "grille": grille, "reglages": r, "muets": muets, "fx": fx,
         "liens": [{"quoi": q, "niveau": n, "source": s} for q, n, s in liens]}
    if note:
        x["note"] = note
    return x


I = "claude-ce2"
# Le blues en 7 accords (I7 sur 4 mesures, IV 2, I7 2, puis V7 IV I7 V7) : le cycle du plugin en tient 8 au plus, sans le
# IV de la deuxieme mesure (quick change).
BLUES = "I7 | % | % | % | IV | % | I7 | % | V7 | IV | I7 | V7"  # "%" : la mesure d'avant (ecriture du plugin)
NOUVEAUX = [
    # Classique
    preset("banque-classique-valse", "Valse", "savant", "Classique", 160, "3/4", "forme-rondo", "I | V7 | V7 | I",
           "poids_classique", "Sol", "ionien", "Triades", "1 mesure", "motif-valse", "Tenue", "Montant", "1/8", "Croches",
           "Notes longues", "Tenue", "batterie-valse", ["batterie", "arpege", "nappe"], "aucun",
           [("valse aux accords (basse sur le temps, accord sur 2 et 3)", "C", "jeux"),
            ("I V7 : tonique et dominante en alternance", "I", I), ("tempo 160 a la noire, rondo, sol majeur", "I", I)]),
    preset("banque-classique-prelude", "Prélude (arpèges)", "savant", "Classique", 70, "4/4", "forme-strophique",
           "I | ii7 | V7 | I", "poids_classique", "Do", "ionien", "Triades", "1 mesure", "motif-arpege-montant", "Tenue",
           "Montant", "1/16", "Blanches", "Notes longues", "Tenue", "batterie-rock-simple", ["batterie", "nappe", "arpege"], "aucun",
           [("accords arpeges en montant (jeu de clavier)", "C", "jeux"),
            ("grille I ii7 V7 I, tempo 70, melodie en blanches", "I", I)]),
    # Folk et country
    preset("banque-country-boom-chicka", "Country (boom-chicka)", "guitares", "Folk et country", 110, "4/4",
           "forme-couplet-refrain", "I | IV | V | I", "poids_folk", "La", "ionien", "Triades", "1 mesure",
           "motif-boom-chicka", "Fondamentale-quinte", "Montant", "1/8", "Croches", "Réponse", "Tenue",
           "batterie-rock-simple", ["arpege", "nappe"], "aucun",
           [("boom-chicka a la guitare, basse fondamentale-quinte", "C", "jeux"),
            ("country 70-160", "C", "orphiq"), ("grille I IV V I, la majeur", "I", I)], plage=[70, 160]),
    # Pop rock
    preset("banque-pop-ballade", "Ballade pop", "guitares", "Pop rock", 72, "4/4", "forme-pre-refrain",
           "I | V | vi | IV", "poids_pop_rock", "Ré", "ionien", "Triades", "1 mesure", "motif-noires", "Tenue", "Montant",
           "1/8", "Noires", "Notes longues", "Tenue", "batterie-rock-simple", [], "montee avant le refrain",
           [("grille I V vi IV, sans releve du catalogue", "I", I),
            ("rock 80-160 (ballade en dessous)", "C", "orphiq"),
            ("pre-refrain, accords en noires, arpege en croches", "I", I)]),
    preset("banque-pop-synthe", "Pop synthé", "guitares", "Pop rock", 118, "4/4", "forme-pre-refrain",
           "i | VI | III | VII", "poids_pop_rock", "La", "eolien", "Triades", "1 mesure", "motif-doubles", "Pulsée",
           "Montant", "1/16", "Croches", "Complémentaire", "Tenue", "batterie-rock", [], "montee et impact au refrain",
           [("i VI III VII : rang 3 du catalogue electro (8,3 %), pris ici pour la pop", "I", I), ("rock 80-160", "C", "orphiq"),
            ("accords en doubles, basse pulsee, arpege 1/16", "I", I)], plage=[80, 160]),
    # Punk
    preset("banque-pop-punk", "Pop punk", "guitares", "Punk", 180, "4/4", "forme-pre-refrain", "I | V | vi | IV",
           "poids_punk", "Ré", "ionien", "Triades", "1 mesure", "motif-croches", "Croches", "Montant", "1/8", "Croches",
           "Complémentaire", "Tenue", "batterie-rock", ["arpege", "nappe"], "aucun",
           [("punk 160-200", "C", "orphiq"), ("I V vi IV en croches, basse en croches", "I", I)], plage=[160, 200]),
    preset("banque-punk-hardcore", "Hardcore", "guitares", "Punk", 200, "4/4", "forme-couplet-refrain",
           "i | VI | VII | i", "poids_punk", "Mi", "eolien", "Triades", "1/2 mesure", "motif-croches-rock", "Croches",
           "Montant", "1/8", "Noires", "Notes longues", "Tenue", "batterie-rock", ["arpege", "nappe", "contrechant"],
           "aucun", [("punk 160-200", "C", "orphiq"), ("mi mineur, un accord par demi-mesure", "I", I)], plage=[160, 200]),
    # Metal
    preset("banque-metal-lent", "Metal lent (doom)", "guitares", "Metal", 70, "4/4", "forme-couplet-refrain",
           "i | i | VI | V", "poids_metal", "Ré", "mineur-harmonique", "Triades", "2 mesures", "motif-blanches", "Tenue",
           "Montant", "1/8", "Blanches", "Notes longues", "Tenue", "batterie-rock-simple", ["arpege"], "impact a chaque partie",
           [("ré mineur harmonique, V majeur, accords en blanches, tempo 70", "I", I)]),
    preset("banque-metal-six-huit", "Metal (6/8)", "guitares", "Metal", 100, "6/8", "forme-couplet-refrain",
           "i | VII | VI | VII", "poids_metal", "Mi", "eolien", "Triades", "1 mesure", "motif-croches", "Croches",
           "Montant", "1/8", "Croches", "Notes longues", "Tenue", "batterie-six-huit-roulee", ["arpege"],
           "impact au refrain",
           [("patron 6/8 roule", "C", "patrons"), ("i VII VI VII en mi mineur, tempo 100", "I", I)]),
    # Blues
    preset("banque-blues-lent", "Blues lent (12/8)", "afro-americain", "Blues", 60, "12/8", "forme-blues",
           BLUES, "poids_blues", "Mi", "mixolydien", "Quatre sons",
           "1 mesure", "motif-cloche-12-8", "Marchante", "Montant", "1/8", "Noires", "Réponse", "Tenue",
           "batterie-blues-douze-huit", ["arpege", "nappe"], "aucun",
           [("patron de blues lent en 12/8", "C", "patrons"), ("12 mesures (meme grille que le blues)", "I", "formes"),
            ("tempo 60, mi, basse marchante", "I", I)]),
    preset("banque-blues-rock", "Blues rock", "afro-americain", "Blues", 120, "4/4", "forme-blues",
           BLUES, "poids_blues", "Mi", "mixolydien", "Triades",
           "1 mesure", "motif-croches-rock", "Fondamentale-quinte-octave", "Montant", "1/8", "Croches", "Réponse",
           "Tenue", "batterie-rock", ["arpege", "nappe"], "aucun",
           [("rock 80-160", "C", "orphiq"), ("12 mesures en croches droites, basse fondamentale-quinte-octave", "I", I)],
           plage=[80, 160]),
    # Jazz
    preset("banque-jazz-ballade", "Ballade jazz", "afro-americain", "Jazz", 66, "4/4", "forme-aaba", "I | vi7 | ii7 | V7",
           "poids_jazz", "Do", "ionien", "Quatre sons", "1 mesure", "motif-blanches", "Tenue", "Montant", "1/8", "Noires",
           "Notes longues", "Tenue", "batterie-jazz", ["arpege"], "aucun",
           [("I vi7 ii7 V7 (turnaround) : rang 3 du catalogue jazz (13,1 %, releve CE1)", "P", "catalogue"), ("jazz 60-200", "C", "orphiq"),
            ("do majeur, accords en blanches, nappe tenue, balais : batterie jazz", "I", I)],
           plage=[60, 200], extra={"ternaire": "Ternaires"}),
    # Latin
    preset("banque-reggaeton", "Reggaeton", "caraibes-latin", "Latin et Bresil", 95, "4/4", "forme-couplet-refrain",
           "i | VI | III | VII", "poids_latin", "Do#", "eolien", "Triades", "1 mesure", "motif-dembow", "Pulsée", "Montant",
           "1/16", "Croches", "Complémentaire", "Tenue", "batterie-dembow", ["contrechant"], "montee avant le refrain",
           [("dembow aux accords et a la batterie", "C", "patrons"), ("i VI III VII, do# mineur, tempo 95", "I", I)]),
    # Soul et funk
    preset("banque-soul-ballade", "Soul (6/8)", "afro-americain", "Soul et funk", 66, "6/8", "forme-couplet-refrain-pont",
           "I | vi7 | IV | V7", "poids_soul_funk", "Do", "ionien", "Quatre sons", "1 mesure", "motif-ternaire", "Tenue",
           "Montant", "1/8", "Noires", "Réponse", "Tenue", "batterie-six-huit", ["arpege"], "aucun",
           [("patron 6/8", "C", "patrons"), ("forme couplet-refrain-pont de la soul", "C", "formes"),
            ("I vi7 IV V7, do majeur, tempo 66", "I", I)]),
    preset("banque-afrobeat", "Afrobeat", "afro-americain", "Soul et funk", 110, "4/4", "forme-boucle", "i7 | i7 | IV7 | IV7",
           "poids_soul_funk", "Mi", "dorien", "Quatre sons", "2 mesures", "motif-funk", "Afrobeat", "Montant", "1/8",
           "Croches", "Réponse", "Tenue", "batterie-funk", ["arpege", "nappe"], "aucun",
           [("basse afrobeat", "C", "basse"), ("funk 90-110", "C", "orphiq"),
            ("dorien i7 IV7 en boucle, guitare funk, batterie funk faute de patron afrobeat", "I", I)],
           plage=[90, 110], extra={"groove": "MPC 58 %"}),
    # Hip-hop
    preset("banque-lofi", "Lo-fi hip-hop", "afro-americain", "Hip-hop", 80, "4/4", "forme-boucle", "ii7 | V7 | I | vi7",
           "poids_hip_hop", "Ré", "ionien", "Quatre sons", "1 mesure", "motif-blanches", "Hip-hop", "Montant", "1/8",
           "Blanches", "Notes longues", "Tenue", "batterie-boom-bap", ["arpege", "contrechant"], "aucun",
           [("hip-hop 70-100", "C", "orphiq"), ("ii7 V7 I vi7 en quatre sons, groove MPC 66 %", "I", I)],
           plage=[70, 100], extra={"groove": "MPC 66 %"}),
    # Reggae
    preset("banque-ska", "Ska", "caraibes-latin", "Reggae", 140, "4/4", "forme-couplet-refrain", "I | vi | IV | V",
           "poids_reggae", "Sol", "ionien", "Triades", "1 mesure", "motif-skank-ska", "Marchante", "Montant", "1/8",
           "Croches", "Réponse", "Tenue", "batterie-rock-simple", ["arpege", "nappe"], "aucun",
           [("skank ska aux accords (contretemps a chaque croche)", "C", "jeux"),
            ("sol majeur, basse marchante, tempo 140, batterie rock simple faute de patron ska", "I", I)]),
    # Chillout et downtempo
    preset("banque-trip-hop", "Trip-hop", "electronique", "Chillout et Downtempo", 85, "4/4", "forme-boucle",
           "i | i | VI | VII", "poids_hip_hop", "Do", "eolien", "Quatre sons", "2 mesures", "motif-blanches", "Tenue",
           "Montant", "1/8", "Blanches", "Notes longues", "Tenue", "batterie-boom-bap-simple", ["arpege", "contrechant"],
           "echos sur la caisse claire",
           [("trip hop = hip-hop et electronique lents ; downtempo vers 90", "C", "downtempo"),
            ("table hip-hop, do mineur, tempo 85", "I", I)], extra={"groove": "MPC 62 %"}),
    preset("banque-ambient", "Ambient", "electronique", "Chillout et Downtempo", 70, "4/4", "forme-boucle",
           "I | I | II | II", "poids_electro", "Fa", "lydien", "Quatre sons", "4 mesures", "motif-plaque", "Tenue",
           "Montant-descendant", "1/8", "Rondes", "Notes longues", "Par mesure", "batterie-house-simple",
           ["batterie", "accords"], "balayages lents",
           [("downtempo proche de l'ambient", "C", "downtempo"),
            ("fa lydien, I II, nappe par mesure, sans batterie", "I", I)]),
    # Electro
    preset("banque-deep-house", "Deep house", "electronique", "Electro", 120, "4/4", "forme-electro", "i7 | i7 | iv7 | iv7",
           "poids_electro", "Fa", "dorien", "Quatre sons", "2 mesures", "motif-house", "Contretemps", "Montant", "1/16",
           "Noires", "Notes longues", "Tenue", "batterie-house", ["contrechant", "arpege"], "montee avant chaque drop",
           [("house 120-130", "C", "orphiq"), ("ordre des parties de l'EDM", "P", "raveform"),
            ("dorien en quatre sons, accords house", "I", I)], plage=[120, 130]),
    preset("banque-drum-and-bass", "Drum and bass", "electronique", "Electro", 174, "4/4", "forme-electro",
           "i | i | VI | VII", "poids_electro", "Ré", "eolien", "Triades", "2 mesures", "motif-blanches", "Drum and bass",
           "Montant", "1/16", "Noires", "Notes longues", "Tenue", "batterie-dnb", ["contrechant", "arpege"],
           "montee et impact au drop",
           [("patron drum and bass", "C", "patrons"), ("basse drum and bass", "C", "basse"),
            ("ordre des parties de l'EDM", "P", "raveform"), ("tempo 174, re mineur", "I", I)]),
    # Techno
    preset("banque-dub-techno", "Dub techno", "electronique", "Techno", 122, "4/4", "forme-boucle", "i7 | i7 | i7 | i7",
           "poids_electro", "Do", "eolien", "Quatre sons", "4 mesures", "motif-ghost", "Pédale", "Montant", "1/16",
           "Noires", "Notes longues", "Tenue", "batterie-techno-simple", ["melodie", "contrechant", "arpege"],
           "echos d'accords",
           [("techno et trance 120-140", "C", "ableton"),
            ("un accord mineur 7 tenu, accords fantomes, basse pedale", "I", I)], plage=[120, 140]),
    # Psytrance et Goa (ton mineur+, reponse 4 de Fx)
    preset("banque-dark-psy", "Dark psy", "electronique", "Psytrance et Goa", 150, "4/4", "forme-electro",
           "i | i | i | VI", "poids_electro", "Do#", "fx-mineur-plus", "Triades", "2 mesures", "motif-plaque", "Psytrance",
           "Pivot aigu", "1/16", "Croches", "Notes longues", "Tenue", "batterie-techno-simple",
           ["accords", "contrechant", "nappe", "melodie"], "balayage de bruit toutes les 8 mesures",
           [("kick a chaque noire, basse KBBB", "C", "charles"), ("psytrance 138-150+", "C", "djpool"),
            ("ton mineur+ de Fx (reponse 4 du 09/12)", "I", I), ("do#, arpege pivot aigu, harmonie quasi statique", "I", I)],
           plage=[138, 150]),
]


def main():
    r = json.load(open(REPERTOIRE, encoding="utf-8"))
    r["sources"].setdefault(I, {
        "ref": "Choix de Claude a l'etape CE2 (09/12), sans source lue : a juger a l'oreille par Fx (SUPPOSE)",
        "url": "paliers/CADRAGE-BANQUE.md", "niveau": "I"})
    ids = {x["id"] for x in r["presets"]}
    for x in NOUVEAUX:
        if x["id"] not in ids:
            r["presets"].append(x)
    for x in r["presets"]:
        if x["id"] == "banque-salsa":  # reponse 3 b de Fx
            x["muets"] = [m for m in x["muets"] if m != "batterie"]
            x["note"] = "Batterie : le patron bossa en attendant un patron de salsa (choix de Fx, 09/12)."
            x["liens"] = [l for l in x["liens"] if not l["quoi"].startswith("batterie coupee")]
            if not any("patron bossa" in l["quoi"] for l in x["liens"]):
                x["liens"].append({"quoi": "patron bossa en attendant un patron de salsa (reponse 3 b de Fx)",
                                   "niveau": "I", "source": I})
        if x["forme"] == "forme-blues" and x["grille"] != BLUES:
            x["grille"] = BLUES
        if x["forme"] == "forme-blues" and not any("quick change" in l["quoi"] for l in x["liens"]):
            x["liens"].append({"quoi": "sans le IV de la mesure 2 (quick change) : le cycle du plugin a 8 accords au plus",
                               "niveau": "I", "source": I})
        if x["id"] in ("banque-goa", "banque-psytrance"):  # reponse 4 b de Fx
            x["reglages"]["gamme"] = "fx-mineur-plus"
            x["grille"] = "i | i | V | V" if x["id"] == "banque-goa" else "i | i | VI | VII"
            x["liens"] = [l for l in x["liens"] if "phrygien" not in l["quoi"] and not l["quoi"].startswith("grille")]
            if not any("mineur+" in l["quoi"] for l in x["liens"]):
                x["liens"].append({"quoi": "ton mineur+ de Fx (reponse 4 b du 09/12), grille "
                                   + x["grille"].replace(" |", ""), "niveau": "I", "source": I})
    for f in r["familles"]:  # les noms montres dans le grand menu, accentues
        f["nom"] = {"caraibes-latin": "Caraïbes et Amérique latine", "electronique": "Électronique"}.get(f["id"], f["nom"])
    # Reponse 2 b : crans par tempo croissant ; a tempo egal, l'ordre du grand menu (famille, puis tempo, puis nom).
    ordre = sorted(r["presets"], key=lambda x: (x["tempo"], FAMILLES.index(x["famille"]), x["nom"]))
    for k, x in enumerate(ordre):
        x["cran"] = k + 1
    r["presets"] = ordre
    r["titre"] = "Repertoire de la banque principale (etapes CE1 et CE2, chaine 8). Voir paliers/CADRAGE-BANQUE.md."
    with open(REPERTOIRE, "w", encoding="utf-8") as f:
        json.dump(r, f, ensure_ascii=False, indent=1)
        f.write("\n")
    print(len(r["presets"]), "presets")


if __name__ == "__main__":
    main()
