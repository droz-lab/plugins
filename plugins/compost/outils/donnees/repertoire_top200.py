# Les presets regles d'apres les morceaux preferes de Fx (01/01/2027). Ce script modifie repertoire.json ; le relancer ne change rien.
#
#   python3 -I -X utf8 repertoire_top200.py
#
# 278 morceaux mesures sur son ordinateur (rien n'en sort que des medianes, sans titre ni artiste).
# Regle : le tempo prend la mediane du style quand il y a au moins quatre morceaux au tempo sans ambiguite
# (un reggae a 136 se lit aussi 68 : ceux-la ne bougent pas). La plage va jusqu'aux quartiles.
import json, os

ICI = os.path.dirname(os.path.abspath(__file__))
REPERTOIRE = os.path.normpath(os.path.join(ICI, "..", "..", "recettes", "banque", "repertoire.json"))
SOURCE = "top200-fx"
FAMILLES = ["savant", "guitares", "afro-americain", "caraibes-latin", "electronique"]

# id : (nombre de morceaux, tempo, plage)
TEMPOS = {
    "psybient": (7, 102, [70, 122]), "psychill": (6, 115, [90, 120]), "chillgressive": (9, 115, [105, 128]),
    "goa": (7, 145, [130, 148]), "full-on": (7, 145, [140, 148]), "psytrance": (5, 148, [138, 150]),
    "psy-progressive": (15, 140, [130, 142]), "psy-groovy": (5, 138, [134, 145]),
    "forest": (6, 160, [150, 176]), "dark-psy": (10, 158, [138, 165]), "hitech": (24, 183, [170, 200]),
    "acidcore": (6, 170, [150, 172]), "tribe": (9, 167, [150, 180]), "mentalcore": (11, 160, [150, 185]),
    "house": (17, 125, [120, 130]), "deep-house": (4, 122, [120, 130]), "synthwave": (5, 140, [80, 140]),
    "post-rock": (7, 105, [97, 130]),
    "techno": (10, 140, [125, 160]),  # 3 morceaux de techno et 7 de hard techno, entre 144 et 164 : a mi-chemin de l'usage courant
}
DEUX = "basse sur les deux dernieres doubles du temps (la premiere apres le kick reste vide)"
# Fx, 02/01/2027 : « c'est rare qu'on ait des basses roulantes ou double basses en tekno ». Son oreille passe devant la mesure : la
# separation range une partie de la basse dans la batterie.
ENTRE = "basse a contretemps, une note entre deux kicks (oreille de Fx, 02/01/2027)"
BASSES = {
    "psy-groovy": ("Deux doubles", DEUX + " : trois morceaux sur cinq"), "acidcore": ("Contretemps", ENTRE),
    "tribe": ("Contretemps", ENTRE), "mentalcore": ("Contretemps", ENTRE), "techno": ("Contretemps", ENTRE),
}

PERIMES = [(", une note de basse entre les kicks", ""), (", basse a contretemps", ""),
           ("basse roulante (premiere double du temps laissee au kick)", "premiere double du temps laissee au kick")]


def main():
    with open(REPERTOIRE, encoding="utf-8") as f:
        r = json.load(f)
    r["sources"][SOURCE] = {
        "ref": "Mesures de 278 morceaux choisis ou joues par Fx (01/01/2027) : medianes par style, sans titre ni artiste ; outil plugins/humus/outils/mesurer_morceaux.py",
        "niveau": "P"}
    par_id = {x["id"].removeprefix("banque-"): x for x in r["presets"]}

    def lien(x, debut, quoi, niveau):
        x["liens"] = [l for l in x["liens"] if not (l["source"] == SOURCE and l["quoi"].startswith(debut))]
        x["liens"].append({"quoi": quoi, "niveau": niveau, "source": SOURCE})

    for nom, (n, tempo, plage) in TEMPOS.items():
        x = par_id[nom]
        x["tempo"], x["plage_tempo"] = tempo, plage
        lien(x, "tempo", f"tempo {tempo}, d'apres {n} morceaux", "I" if nom == "techno" else "P")
    for l in par_id["synthwave"]["liens"]:  # le tempo du tutoriel ; les morceaux de Fx vont plus vite
        l["quoi"] = l["quoi"].replace("100 BPM, charley", "charley")
    for nom, (jeu, quoi) in BASSES.items():
        par_id[nom]["reglages"]["basse_jeu"] = jeu
        for l in par_id[nom]["liens"]:  # ce que les mesures contredisent
            for avant, apres in PERIMES:
                if l["source"] != SOURCE:
                    l["quoi"] = l["quoi"].replace(avant, apres)
        lien(par_id[nom], "basse", quoi, "I")  # I : la separation range une partie de la basse dans la batterie
    groovy = par_id["psy-groovy"]  # le nom disait offbeat, sa basse ne l'est pas ; Fx : groovy n'est pas toujours offbeat
    groovy["nom"] = "Psy groovy"
    groovy["liens"] = [l for l in groovy["liens"] if not l["quoi"].startswith("groovy lu comme")]
    # crans par tempo croissant ; a tempo egal, l'ordre d'avant
    r["presets"].sort(key=lambda x: (x["tempo"], FAMILLES.index(x["famille"]), x["nom"]))
    for k, x in enumerate(r["presets"]):
        x["cran"] = k + 1
    with open(REPERTOIRE, "w", encoding="utf-8") as f:
        json.dump(r, f, ensure_ascii=False, indent=1)
        f.write("\n")
    print(len(r["presets"]), "presets")


main()
