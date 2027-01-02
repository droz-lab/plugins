# Repertoire de la banque principale (etape CE1, chaine 8) : verification et recettes d'ecoute.
#
#   python3 -I -X utf8 repertoire.py verifier            (test compost_repertoire)
#   python3 -I -X utf8 repertoire.py recettes <dossier>  (une recette par preset, pour la ligne de commande)
#
# verifier : chaque preset principal de recettes/banque/repertoire.json ne nomme que des reglages, des motifs, des
# patrons, des modes, des formes et des poids de style qui existent dans le plugin (lus dans src/ et savoir/, pas
# recopies ici : une liste du plugin qui change fait echouer le test) ; chaque lien a un niveau (P, C, I) et une source
# declaree ; les crans du curseur Morceau vont de 1 a N sans trou ; les esthetiques demandees par CHAINE-8.md sont la.
# Les variantes par genre (recettes/banque/variantes.json) : preset et role connus, numeros de 2 a N sans trou, reglages du
# plugin et du role, phrase ecrite du bon role. Leurs sons sont verifies par humus_sons.
# Bibliotheque standard seulement.
import json, os, re, sys, unicodedata

ICI = os.path.dirname(os.path.abspath(__file__))
COMPOST = os.path.normpath(os.path.join(ICI, "..", ".."))
VARIANTES = os.path.join(COMPOST, "recettes", "banque", "variantes.json")
REPERTOIRE = os.path.join(COMPOST, "recettes", "banque", "repertoire.json")

ESTHETIQUES = ["Pop rock", "Jazz", "Blues", "Latin et Bresil", "Folk et country", "Soul et funk", "Classique", "Electro",
               "Hip-hop", "Reggae", "Metal", "Punk", "Psytrance et Goa", "Techno", "Chillout et Downtempo"]
ROLES = ["basse", "accords", "arpege", "melodie", "batterie", "nappe", "contrechant", "fx"]  # etape CF : + fx
RANG = {"I": 0, "C": 1, "P": 2}  # un lien ne peut pas etre plus sur que sa source
CHOIX = ["tonique", "sons", "duree_accord", "basse_jeu", "basse_approche", "arpege_ordre", "melodie_densite",
         "contrechant_jeu", "nappe_motif", "ternaire", "groove", "fx_jeu",
         "fx_echo", "fx_coupure", "fx_descente", "fx_balayage"]  # etape DB : les quatre options des FX


def lire(chemin):
    with open(chemin, encoding="utf-8") as f:
        return f.read()


def sans_commentaires(code):
    # Les "//" dans une chaine ne sont pas des commentaires.
    return re.sub(r'("(?:\\.|[^"\\\n])*")|//[^\n]*', lambda m: m.group(1) or "", code)


def tableau(code, nom):
    m = re.search(r"\b" + re.escape(nom) + r"\s*\[[^\]]*\]\s*=\s*\{(.*?)\};", code, re.S)
    if not m:
        raise SystemExit("liste introuvable dans le plugin : " + nom)
    return re.findall(r'"([^"]*)"', m.group(1))


def choix_du_parametre(code, ident):
    i = code.find('ParameterID { "' + ident + '"')
    if i < 0:
        raise SystemExit("reglage introuvable dans le plugin : " + ident)
    j = code.find("StringArray", i)
    k = code.find("{", j)
    prof, f = 0, k
    while True:
        if code[f] == "{":
            prof += 1
        elif code[f] == "}":
            prof -= 1
            if prof == 0:
                break
        f += 1
    if code.find("ParameterID", i + 10, k) >= 0:
        raise SystemExit("reglage sans liste de choix ecrite : " + ident)
    return re.findall(r'"([^"]*)"', code[k:f])


def plugin():
    chef = sans_commentaires(lire(os.path.join(COMPOST, "src", "Chef.cpp")))
    proc = sans_commentaires(lire(os.path.join(COMPOST, "src", "PluginProcessor.cpp")))
    p = {
        "motif": tableau(chef, "motifsDuPlugin"),
        "batterie_patron": tableau(chef, "patronsDuPlugin"),
        "arpege_vitesse": tableau(chef, "vitessesArpege"),
        "gamme": tableau(chef, "modesDuPlugin"),
        "poids": tableau(chef, "idsPoids"),
    }
    notes = re.search(r"nomsDesNotes\(\)\s*\{\s*return\s*\{(.*?)\};", proc, re.S)
    p["tonique"] = re.findall(r'"([^"]*)"', notes.group(1))
    for c in CHOIX:
        if c != "tonique":
            p[c] = choix_du_parametre(proc, c)
    formes = json.loads(lire(os.path.join(COMPOST, "savoir", "formes", "formes.json")))["formes"]
    p["forme"] = [f["id"] for f in formes]
    return p


def duree_courante(grille):
    # Grille texte : barres de mesure, accords d'une mesure a parts egales, "." tient l'accord d'avant, "%" redit la mesure
    # (un accord qui la tient toute est prolonge, plusieurs accords sont rejoues). A egalite : la plus courte (le plugin,
    # lui, garde d'abord celle du reglage Duree).
    durees, avant = [], []
    for mesure in grille.split("|"):
        jetons = mesure.split()
        if jetons == ["%"]:
            jetons = avant if len(avant) > 1 else ["."]
        else:
            avant = jetons
        for j in jetons:
            if j == "." and durees:
                durees[-1] += 1 / len(jetons)
            else:
                durees.append(1 / len(jetons))
    c = max(sorted(set(durees)), key=durees.count)
    return {0.5: "1/2 mesure", 1: "1 mesure", 2: "2 mesures", 4: "4 mesures"}.get(c, "?")


def verifier():
    r = json.loads(lire(REPERTOIRE))
    p = plugin()
    erreurs = []
    sources = r["sources"]
    familles = {f["id"] for f in r["familles"]}
    vus, crans, numeros, esth = set(), [], [], set()
    comptes = {"P": 0, "C": 0, "I": 0}
    for s in sources.values():
        if s.get("niveau") not in ("P", "C", "I"):
            erreurs.append("source sans niveau P, C ou I : " + s.get("ref", "?")[:40])
    for x in r["presets"]:
        n = x["id"]
        if not n.startswith("banque-") or n in vus:
            erreurs.append(n + " : identifiant double ou sans 'banque-'")
        vus.add(n)
        crans.append(x["cran"])
        numeros.append(x.get("numero", 0))
        esth.add(x["esthetique"])
        if x["famille"] not in familles:
            erreurs.append(n + " : famille inconnue " + x["famille"])
        if x["forme"] not in p["forme"]:
            erreurs.append(n + " : forme absente de la base " + x["forme"])
        if not (20 <= x["tempo"] <= 400):
            erreurs.append(n + " : tempo hors bornes")
        pl = x.get("plage_tempo")
        if pl and not (pl[0] <= x["tempo"] <= pl[1]):
            erreurs.append(n + " : tempo hors de sa plage sourcee")
        g = x["reglages"]
        for cle, v in g.items():
            if cle == "poids":
                for w, val in v.items():
                    if not (0 <= val <= 100):
                        erreurs.append(n + " : poids hors de 0 a 100 " + w)
                    if w not in p["poids"]:
                        erreurs.append(n + " : poids de style inconnu " + w)
            elif cle not in p:
                erreurs.append(n + " : reglage inconnu du plugin " + cle)
            elif v not in p[cle]:
                erreurs.append(n + " : " + cle + " = " + v + " n'existe pas dans le plugin")
        for c in ["poids", "tonique", "gamme", "sons", "duree_accord", "motif", "basse_jeu", "arpege_ordre", "arpege_vitesse",
                  "melodie_densite", "contrechant_jeu", "nappe_motif", "batterie_patron", "fx_jeu"]:
            if c not in g:
                erreurs.append(n + " : le preset ne pose pas " + c + " (tout role doit etre nomme)")
        # Le reglage Duree dit la duree la plus courante de la grille (sinon le plugin le corrige en posant la grille).
        if g.get("duree_accord") != duree_courante(x["grille"]):
            erreurs.append(n + " : duree_accord = " + str(g.get("duree_accord")) + ", la grille dit " + duree_courante(x["grille"]))
        for m in x["muets"]:
            if m not in ROLES:
                erreurs.append(n + " : role muet inconnu " + m)
        if not x["liens"]:
            erreurs.append(n + " : aucun lien source")
        for l in x["liens"]:
            if l["niveau"] not in ("P", "C", "I") or l["source"] not in sources:
                erreurs.append(n + " : lien sans niveau ou source inconnue (" + l["quoi"][:30] + ")")
            elif RANG[l["niveau"]] > RANG[sources[l["source"]]["niveau"]]:
                erreurs.append(n + " : lien plus sur que sa source (" + l["quoi"][:30] + ")")
            comptes[l["niveau"]] += 1
    if sorted(crans) != list(range(1, len(crans) + 1)):
        erreurs.append("crans du curseur Morceau : pas de 1 a N sans trou")
    # Le numero que Compost envoie a Humus (CC 119 = 20 + numero) : fige par identifiant, un preset ajoute prend le suivant.
    if len(set(numeros)) != len(numeros) or not all(isinstance(k, int) and 1 <= k <= 107 for k in numeros):
        erreurs.append("numero : un par preset, tous differents, de 1 a 107")
    # Ce qu'une variante peut poser, par role : rien qui touche une autre voix.
    poses = {"basse": {"phrase_basse"}, "accords": {"motif"}, "arpege": {"phrase_arpege"}, "melodie": {"phrase_melodie"},
             "batterie": {"batterie_patron"}, "nappe": {"nappe_motif"}, "contrechant": {"phrase_contrechant"},
             "fx": {"fx_jeu", "fx_echo", "fx_coupure", "fx_descente", "fx_balayage"}}
    phrases = {str(f["numero"]): f["role"] for f in json.loads(lire(os.path.join(COMPOST, "savoir", "motifs", "phrases.json")))["phrases"]}
    # En tekno, la basse n'enchaine jamais deux doubles (Fx, 02/01/2027).
    for f in json.loads(lire(os.path.join(COMPOST, "savoir", "motifs", "phrases.json")))["phrases"]:
        if f["role"] == "basse" and {"mentalcore", "acidcore", "tribe"} & set(f["genres"]):
            joue = [c not in ".-" for m in f["notes"] for c in m.replace("|", " ").split()]
            if any(x and y for x, y in zip(joue, joue[1:] + joue[:1])):
                erreurs.append("phrase %d : deux doubles de suite dans une basse tekno" % f["numero"])
    places, noms = {}, set()
    for v in json.loads(lire(VARIANTES))["variantes"]:
        n = "%s/%s/%s" % (v["preset"], v["role"], v["numero"])
        if v["preset"] not in vus or v["role"] not in ROLES:
            erreurs.append(n + " : variante d'un preset ou d'un role inconnu")
            continue
        places.setdefault((v["preset"], v["role"]), []).append(v["numero"])
        if not v["nom"] or not v["son"] or (v["preset"], v["role"], v["nom"]) in noms:
            erreurs.append(n + " : variante sans nom, sans son, ou nom en double")
        noms.add((v["preset"], v["role"], v["nom"]))
        for cle, val in v["reglages"].items():
            if cle not in poses[v["role"]]:
                erreurs.append(n + " : " + cle + " n'est pas un reglage de cette voix")
            elif cle.startswith("phrase_"):
                if phrases.get(val) != v["role"]:
                    erreurs.append(n + " : phrase " + val + " absente ou d'un autre role")
            elif val not in p[cle]:
                erreurs.append(n + " : " + cle + " = " + val + " n'existe pas dans le plugin")
    for (preset, role), nn in places.items():
        if sorted(nn) != list(range(2, len(nn) + 2)):
            erreurs.append("%s/%s : numeros de variantes pas de 2 a N" % (preset, role))
    for e in ESTHETIQUES:
        if e not in esth:
            erreurs.append("esthetique absente : " + e)
    for e in erreurs:
        print("ERREUR " + e)
    print("repertoire : %d presets, %d variantes, %d esthetiques, %d liens (%d P, %d C, %d I), %d erreurs" % (
        len(r["presets"]), sum(map(len, places.values())), len(esth), sum(len(x["liens"]) for x in r["presets"]), comptes["P"], comptes["C"], comptes["I"],
        len(erreurs)))
    return 1 if erreurs else 0


def mot(t):
    t = unicodedata.normalize("NFD", t.lower())
    t = "".join(c for c in t if unicodedata.category(c) != "Mn")
    return t.replace(" ", "-")


BASSE = {"suivre-le-motif": "motif"}
CONTRECHANT = {"notes-longues": "longues"}
NAPPE = {"par-accord": "accord", "par-mesure": "mesure"}
STYLES = {"poids_pop_rock": "rock-pop-folk", "poids_jazz": "style-jazz", "poids_blues": "style-blues", "poids_latin": "style-latin",
          "poids_folk": "style-folk", "poids_soul_funk": "style-soul-funk", "poids_classique": "style-classique",
          "poids_electro": "style-electro", "poids_hip_hop": "style-hip-hop", "poids_reggae": "style-reggae",
          "poids_metal": "style-metal", "poids_punk": "style-punk"}


def recette(x):
    # Ce que le plugin poserait, ecrit en recette : une section qui repete la grille sur 8 mesures (12 pour le blues). La forme n'est pas
    # rendue (une recette n'a pas de forme du plugin) ; les roles muets sont absents (les accords, eux, sont toujours
    # exportes : le rendu les retire, canal 2).
    g = x["reglages"]
    roles = {}
    if "basse" not in x["muets"]:
        j = mot(g["basse_jeu"])
        roles["basse"] = {"jeu": BASSE.get(j, j)}
    if "arpege" not in x["muets"]:
        roles["arpege"] = {"ordre": mot(g["arpege_ordre"]), "vitesse": g["arpege_vitesse"]}
    if "melodie" not in x["muets"]:
        roles["melodie"] = {"densite": mot(g["melodie_densite"])}
    if "contrechant" not in x["muets"]:
        j = mot(g["contrechant_jeu"])
        roles["contrechant"] = {"jeu": CONTRECHANT.get(j, j)}
    if "nappe" not in x["muets"]:
        j = mot(g["nappe_motif"])
        roles["nappe"] = {"motif": NAPPE.get(j, j)}
    if "batterie" not in x["muets"]:
        roles["batterie"] = {"patron": g["batterie_patron"]}
    t = mot(g["tonique"])
    rec = {
        "recette": 1, "titre": x["nom"], "tonique": t, "mode": g["gamme"], "style": "rock-pop-folk",
        "styles": {STYLES[k]: v / 100 for k, v in g["poids"].items()}, "tempo": x["tempo"], "graine": 20261209,
        "mesure": x["mesure"],
        "harmonie": {"sons": 4 if g["sons"] == "Quatre sons" else 3, "motif": g["motif"]},
        "sections": [{"nom": "A", "mesures": max(8, x["grille"].count("|") + 1), "grille": x["grille"]}],
        "roles": roles,
    }
    if g.get("ternaire") == "Ternaires":
        rec["ternaire"] = True
    if g.get("groove"):
        rec["groove"] = g["groove"].lower().replace(" %", "").replace(" ", "-")
    return rec


def recettes(dossier):
    r = json.loads(lire(REPERTOIRE))
    os.makedirs(dossier, exist_ok=True)
    for x in sorted(r["presets"], key=lambda x: x["cran"]):
        nom = "%02d-%s.json" % (x["cran"], x["id"][len("banque-"):])
        with open(os.path.join(dossier, nom), "w", encoding="utf-8") as f:
            json.dump(recette(x), f, ensure_ascii=False, indent=1)
        print(nom, "muets:" + ",".join(x["muets"]))
    return 0


if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "verifier":
        sys.exit(verifier())
    if len(sys.argv) >= 3 and sys.argv[1] == "recettes":
        sys.exit(recettes(sys.argv[2]))
    print(__doc__ or "usage : repertoire.py verifier | recettes <dossier>")
    sys.exit(2)
