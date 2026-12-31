# Device Max for Live "Compost" (etape J puis cadrage des pistes, 2026-12-03).
# Heberge Compost (VST3) dans un vst~ et envoie son MIDI au synthe place apres lui sur la meme piste.
# python3 build.py ecrit Compost.amxd et Compost.maxpat a cote.
# Pose du .amxd : User Library/Presets/MIDI Effects/Max MIDI Effect/.
# Face : Mode (Chef, Pupitre), Role (Basse, Accords, Arpege, Melodie, Batterie, Nappe, Contrechant, FX), bouton Ouvrir (fenetre de Compost).
# Les menus du device font foi au chargement, sauf un role choisi dans la fenetre de Compost (il n'y remonte pas).
# vst~ : parametre n (compte a partir de 1) regle par la liste "n valeur", valeur normalisee 0..1.
# Ordre des parametres de Compost (PluginProcessor.cpp) : 1 mode, 2 role (ancien, Basse ou Accords), ..., 33 partie
# (etape N, quatre roles). Un choix a n valeurs : index k = valeur normalisee k / (n - 1) (Mode : 0 ou 1 ; Role :
# 0, 1/3, 2/3, 1). Le menu Role regle "partie" ; un Set qui garde l'ancien device (Role sur le parametre 2) joue pareil,
# Compost recopie "role" dans "partie".
# Etape W (question 12 de PALIER-4.md, decision du 04/12) : le menu Role a un cinquieme choix, Batterie, relie au 48e
# parametre ("batterie", oui / non). A chaque choix le device envoie d'abord "48 1." (Batterie) ou "48 0." (un autre
# role) quand ce oui / non change (objet change, parti de 0), puis, pour un autre role, "33 k/3". Au chargement du Set le
# menu renvoie sa valeur : s'il n'est pas sur Batterie, rien ne part vers le 48e (une piste mise en Batterie dans la
# fenetre de Compost le reste) ; pour sortir d'une Batterie choisie dans la fenetre, cliquer une portee, ou passer le
# menu sur Batterie puis sur le role voulu.
# Les quatre premiers choix gardent leur rang : un Set fait avec l'ancien device retrouve son role.
# Etape AN (chaine 6) : un sixieme choix, Nappe, relie au 100e parametre ("nappe", oui / non), comme Batterie : "100 1."
# (Nappe) ou "100 0." (un autre role) quand ce oui / non change, avant "48" et "33". Batterie et Nappe s'excluent dans
# Compost (allumer l'une eteint l'autre).
# Etape AO (chaine 6) : un septieme choix, Contrechant, relie au 106e parametre ("contrechant", oui / non), de meme :
# "106 1." ou "106 0." quand ce oui / non change, avant la Nappe, la Batterie et "33". Les trois s'excluent dans Compost.
# Etape CF (chaine 8) : un huitieme choix, FX, relie au 113e parametre ("fx", oui / non), de meme : "113 1." ou "113 0."
# quand ce oui / non change, avant le Contrechant. Les quatre s'excluent dans Compost.
# 0.14.0 (demande de Fx, 31/12) : les huit macros de Compost sur la face. Live ne voit pas les reglages d'un plugin heberge
# dans vst~ (ni « Configurer », ni MIDI Map, ni automation) : il ne voit que les objets live.* du device. Un reglage a mapper
# se donne donc a une macro dans la fenetre (« Assigner »), et le potard Macro n de la face se mappe et s'automatise.
# La 4e sortie de vst~ (index 4 avec 2 sorties audio) porte le MIDI du plugin.
import json, struct

boxes, lines = [], []

def obj(i, text, rect, nin, nout, types=None, pres=None, **extra):
    b = {"id": i, "maxclass": "newobj", "text": text, "patching_rect": rect, "numinlets": nin, "numoutlets": nout}
    if types: b["outlettype"] = types
    b.update(extra)
    if pres:
        b["presentation"] = 1
        b["presentation_rect"] = pres
    boxes.append({"box": b})

def ui(i, cls, rect, nin, nout, types, pres, **extra):
    b = {"id": i, "maxclass": cls, "patching_rect": rect, "numinlets": nin, "numoutlets": nout,
         "outlettype": types, "presentation": 1, "presentation_rect": pres}
    b.update(extra)
    boxes.append({"box": b})

def line(a, ao, b, bi):
    lines.append({"patchline": {"source": [a, ao], "destination": [b, bi]}})

def saved(longname, shortname, enums=None, typ=2):
    v = {"parameter_longname": longname, "parameter_shortname": shortname, "parameter_type": typ}
    if enums:
        v["parameter_enum"] = enums
        v["parameter_mmax"] = len(enums) - 1
    return {"valueof": v}

# Passage du MIDI d'entree (regle Max for Live : tout ce qui entre ressort)
obj("in", "midiin", [20, 20, 60, 22], 1, 1, ["int"])
obj("out", "midiout", [20, 420, 60, 22], 1, 0)
line("in", 0, "out", 0)

# Compost
obj("vst", "vst~ 2 2 Compost @prefer VST3 @valuemode 2", [200, 260, 260, 22], 2, 8,
    ["signal", "signal", "", "", "int", "", "", ""])
line("vst", 4, "out", 0)

# Face
ui("titre", "comment", [200, 20, 120, 20], 1, 0, [], [4, 2, 120, 18], text="COMPOST",
   fontsize=11.0, fontface=1)
ui("mode", "live.menu", [200, 60, 100, 15], 1, 3, ["", "", "float"], [4, 34, 90, 15],
   parameter_enable=1, saved_attribute_attributes=saved("Mode", "Mode", ["Chef", "Pupitre"]),
   varname="Mode")
ui("role", "live.menu", [320, 60, 100, 15], 1, 3, ["", "", "float"], [4, 70, 90, 15],
   parameter_enable=1, saved_attribute_attributes=saved("Role", "Role", ["Basse", "Accords", "Arpege", "Melodie", "Batterie", "Nappe", "Contrechant", "FX"]),
   varname="Role")
ui("lm", "comment", [200, 40, 60, 20], 1, 0, [], [4, 20, 60, 14], text="Mode", fontsize=9.0)
ui("lr", "comment", [320, 40, 60, 20], 1, 0, [], [4, 56, 60, 14], text="Role", fontsize=9.0)
ui("ouvrir", "live.text", [440, 60, 80, 20], 1, 2, ["", ""], [4, 100, 90, 18],
   text="Ouvrir", texton="Ouvrir", mode=0, parameter_enable=0)

obj("pm", "pak 1 0.", [200, 120, 60, 22], 2, 1, [""])
obj("div", "/ 3.", [320, 132, 40, 22], 2, 1, ["float"])
obj("pr", "pak 33 0.", [320, 160, 60, 22], 2, 1, [""])
line("mode", 0, "pm", 1)
# Role : t i i sort a droite d'abord. A droite : == 4 (Batterie ?) vers le parametre 48. A gauche : les roles 0 a 3
# seulement (split) vers "partie" ; Batterie (4) ne touche pas a "partie" (la piste y revient quand on en sort).
obj("tii", "t i i i i i", [320, 76, 70, 22], 1, 5, ["int", "int", "int", "int", "int"])
obj("estbat", "== 4", [400, 90, 40, 22], 2, 1, ["int"])
obj("chg", "change", [400, 104, 50, 22], 1, 3, ["", "int", "int"])
obj("pb", "pak 48 0.", [400, 132, 60, 22], 2, 1, [""])
obj("split", "split 0 3", [320, 104, 60, 22], 3, 2, ["int", "int"])
# Etape AN : la sortie de droite d'abord : == 5 (Nappe ?) vers le parametre 100 ; puis celle du milieu (Batterie).
obj("estnap", "== 5", [480, 90, 40, 22], 2, 1, ["int"])
obj("chgn", "change", [480, 104, 50, 22], 1, 3, ["", "int", "int"])
obj("pn", "pak 100 0.", [480, 132, 66, 22], 2, 1, [""])
# Etape AO : la sortie la plus a droite d'abord : == 6 (Contrechant ?) vers le parametre 106.
obj("estcon", "== 6", [560, 90, 40, 22], 2, 1, ["int"])
obj("chgc", "change", [560, 104, 50, 22], 1, 3, ["", "int", "int"])
obj("pc", "pak 106 0.", [560, 132, 66, 22], 2, 1, [""])
# Etape CF : la sortie la plus a droite d'abord : == 7 (FX ?) vers le parametre 113.
obj("estfx", "== 7", [640, 90, 40, 22], 2, 1, ["int"])
obj("chgf", "change", [640, 104, 50, 22], 1, 3, ["", "int", "int"])
obj("pf", "pak 113 0.", [640, 132, 66, 22], 2, 1, [""])
line("role", 0, "tii", 0)
line("tii", 4, "estfx", 0)
line("estfx", 0, "chgf", 0)
line("chgf", 0, "pf", 1)
line("pf", 0, "vst", 0)
line("tii", 3, "estcon", 0)
line("estcon", 0, "chgc", 0)
line("chgc", 0, "pc", 1)
line("pc", 0, "vst", 0)
line("tii", 2, "estnap", 0)
line("estnap", 0, "chgn", 0)
line("chgn", 0, "pn", 1)
line("pn", 0, "vst", 0)
line("tii", 1, "estbat", 0)
line("estbat", 0, "chg", 0)
line("chg", 0, "pb", 1)
line("pb", 0, "vst", 0)
line("tii", 0, "split", 0)
line("split", 0, "div", 0)
line("div", 0, "pr", 1)
line("pm", 0, "vst", 0)
line("pr", 0, "vst", 0)
# Au chargement du device, les menus renvoient leur valeur (sinon un menu reste muet tant qu'on n'y touche pas,
# et Compost garde son reglage par defaut, Role Accords).
obj("init", "live.thisdevice", [600, 20, 90, 22], 1, 3, ["bang", "int", "int"])
obj("tbb", "t b b", [600, 50, 40, 22], 1, 2, ["bang", "bang"])
line("init", 0, "tbb", 0)
line("tbb", 0, "role", 0)
line("tbb", 1, "mode", 0)
# 0.10.0 : le role est renvoye une seconde fois, le Set charge. Constat dans Live (31/12) : a l'ouverture, l'etat garde par
# vst~ se pose apres le premier envoi et efface le role du menu ; un etat enregistre sans role Nappe ou Contrechant
# faisait jouer la Basse a ces pistes, a chaque ouverture. Les objets change sont d'abord vides (set -1) : les quatre
# oui / non repartent tous. Un role choisi dans la fenetre de Compost est garde : Compost ecarte ce rappel
# (PluginProcessor::synchroniserPartie). Le Mode n'est pas renvoye.
obj("attente", "delay 1000", [720, 50, 70, 22], 2, 1, ["bang"])
obj("apres", "deferlow", [720, 78, 60, 22], 1, 1, [""])
obj("tbb2", "t b b", [720, 106, 40, 22], 1, 2, ["bang", "bang"])
boxes.append({"box": {"id": "vider", "maxclass": "message", "text": "set -1", "patching_rect": [740, 134, 50, 22],
                      "numinlets": 2, "numoutlets": 1, "outlettype": [""]}})
line("init", 0, "attente", 0)
line("attente", 0, "apres", 0)
line("apres", 0, "tbb2", 0)
line("tbb2", 1, "vider", 0)
for c in ("chg", "chgn", "chgc", "chgf"):
    line("vider", 0, c, 0)
line("tbb2", 0, "role", 0)
# Les huit macros : potard live.dial (0 a 100) <-> parametres 58 a 65 de Compost, dans les deux sens.
# Au chargement le plugin fait foi : l'etat garde par vst~ porte les macros, et un Set d'avant n'a pas de valeur pour ces
# potards (0 : tout serait remis au minimum). "ouvre" (gate) ne laisse partir les potards vers vst~ qu'une fois l'etat pose.
# Retour : un metro demande les huit valeurs deux fois par seconde (get), vst~ repond "n valeur texte" (valuemode 2). Le potard
# se pose par "set", qui n'emet rien (pas de boucle), seulement si l'ecart depasse 0,4, et jamais dans les 600 ms qui
# suivent un mouvement du potard (geste ou automation) : un retour en retard ne le tire pas en arriere.
# Le texte ("Densite de melodie : 45 %", ReglageMacro::getText) va sous le potard.
MACRO1, NB = 58, 8
obj("ouvre", "gate 1 0", [760, 420, 60, 22], 2, 1, [""])
line("ouvre", 0, "vst", 0)
obj("trie", "route " + " ".join(str(MACRO1 + k) for k in range(NB)), [900, 300, 260, 22], NB + 1, NB + 1, [""] * (NB + 1))
line("vst", 3, "trie", 0)
for k in range(NB):
    x, y = 900 + 150 * k, 60
    px, py = 104 + 66 * (k % 4), 4 + 82 * (k // 4)
    nom = f"Macro {k + 1}"
    v = saved(nom, nom, typ=0)
    v["valueof"].update({"parameter_mmin": 0.0, "parameter_mmax": 100.0, "parameter_unitstyle": 5})
    ui(f"m{k}", "live.dial", [x, y, 44, 48], 1, 2, ["", "float"], [px + 9, py, 44, 48],
       parameter_enable=1, saved_attribute_attributes=v, varname=nom, shownumber=0)
    ui(f"n{k}", "comment", [x, 480, 64, 30], 1, 0, [], [px, py + 38, 64, 40], text="", fontsize=8.5,
       textjustification=1, linecount=3)
    # Aller : ferme le retour, le rouvre 600 ms plus tard, retient la valeur, l'envoie.
    obj(f"mt{k}", "t f f b 0", [x, 120, 60, 22], 1, 4, ["float", "float", "bang", "int"])
    obj(f"md{k}", "delay 600", [x + 60, 150, 60, 22], 2, 1, ["bang"])
    obj(f"mu{k}", "t 1", [x + 60, 176, 30, 22], 1, 1, ["int"])
    obj(f"mg{k}", "gate 1 1", [x + 60, 380, 50, 22], 2, 1, [""])
    obj(f"mx{k}", "* 0.01", [x, 150, 50, 22], 2, 1, ["float"])
    obj(f"mp{k}", f"pak {MACRO1 + k} 0.", [x, 200, 60, 22], 2, 1, [""])
    # Un "set" qui emettrait quand meme (vu par d'autres dans Live) rend la valeur qu'on vient de poser : elle s'arrete la.
    obj(f"mv{k}", "if abs($f1 - $f2) > 0.001 then $f1", [x, 100, 140, 22], 2, 1, [""])
    line(f"m{k}", 0, f"mv{k}", 0)
    line(f"mv{k}", 0, f"mt{k}", 0)
    line(f"mt{k}", 1, f"mv{k}", 1)
    line(f"mt{k}", 3, f"mg{k}", 0)
    line(f"mt{k}", 2, f"md{k}", 0)
    line(f"md{k}", 0, f"mu{k}", 0)
    line(f"mu{k}", 0, f"mg{k}", 0)
    line(f"mt{k}", 1, f"mi{k}", 1)
    line(f"mt{k}", 0, f"mx{k}", 0)
    line(f"mx{k}", 0, f"mp{k}", 1)
    line(f"mp{k}", 0, "ouvre", 1)
    # Retour : la valeur au potard (si elle a change), le texte dessous.
    obj(f"ms{k}", "zl slice 1", [x, 330, 60, 22], 2, 2, ["", ""])
    obj(f"mc{k}", "* 100.", [x, 356, 50, 22], 2, 1, ["float"])
    obj(f"mi{k}", "if abs($f1 - $f2) > 0.4 then $f1", [x, 380, 140, 22], 2, 1, [""])
    obj(f"mr{k}", "t f f", [x, 406, 40, 22], 1, 2, ["float", "float"])
    obj(f"mw{k}", "prepend set", [x, 432, 70, 22], 1, 1, [""])
    obj(f"ml{k}", "prepend set", [x + 62, 440, 70, 22], 1, 1, [""])
    line("trie", k, f"ms{k}", 0)
    line(f"ms{k}", 1, f"ml{k}", 0)
    line(f"ml{k}", 0, f"n{k}", 0)
    line(f"ms{k}", 0, f"mc{k}", 0)
    line(f"mc{k}", 0, f"mg{k}", 1)
    # Retenue seulement quand elle part : l'ecart se compte depuis ce que le potard montre, un reglage lent finit par passer.
    line(f"mg{k}", 0, f"mi{k}", 0)
    line(f"mi{k}", 0, f"mr{k}", 0)
    line(f"mr{k}", 1, f"mi{k}", 1)
    line(f"mr{k}", 1, f"mv{k}", 1)
    line(f"mr{k}", 0, f"mw{k}", 0)
    line(f"mw{k}", 0, f"m{k}", 0)

def msg(i, text, rect):
    boxes.append({"box": {"id": i, "maxclass": "message", "text": text, "patching_rect": rect,
                          "numinlets": 2, "numoutlets": 1, "outlettype": [""]}})

# Une demi-seconde apres le second envoi du role : "jamais recu" (-1000) aux huit retours, le premier releve pose donc tous
# les potards ; puis les potards sont relies, et le releve tourne.
obj("attente2", "delay 500", [760, 170, 70, 22], 2, 1, ["bang"])
obj("apres2", "deferlow", [760, 196, 60, 22], 1, 1, [""])
obj("tbb3", "t b b b", [760, 222, 60, 22], 1, 3, ["bang", "bang", "bang"])
msg("jamais", "-1000.", [840, 250, 50, 22])
msg("un", "1", [800, 250, 30, 22])
msg("marche", "1", [760, 250, 30, 22])
obj("horloge", "metro 500", [760, 280, 70, 22], 2, 1, ["bang"])
msg("releve", ", ".join(f"get {MACRO1 + k}" for k in range(NB)), [760, 310, 120, 22])
line("apres", 0, "attente2", 0)
line("attente2", 0, "apres2", 0)
line("apres2", 0, "tbb3", 0)
line("tbb3", 2, "jamais", 0)
for k in range(NB):
    line("jamais", 0, f"mi{k}", 1)
line("tbb3", 1, "marche", 0)
line("marche", 0, "horloge", 0)
line("horloge", 0, "releve", 0)
line("releve", 0, "vst", 0)
line("tbb3", 0, "un", 0)
line("un", 0, "ouvre", 0)

obj("msgopen", "t open", [440, 120, 50, 22], 1, 1, [""])
line("ouvrir", 0, "msgopen", 0)
line("msgopen", 0, "vst", 0)

pat = {"patcher": {
    "fileversion": 1,
    "appversion": {"major": 9, "minor": 0, "revision": 0, "architecture": "x64", "modernui": 1},
    "classnamespace": "box", "rect": [100, 100, 640, 480],
    "openinpresentation": 1, "devicewidth": 372.0,
    "boxes": boxes, "lines": lines}}

js = json.dumps(pat).encode() + b"\n\x00"
data = (b"ampf" + struct.pack("<I", 4) + b"mmmm" + b"meta" + struct.pack("<I", 4) + struct.pack("<I", 7)
        + b"ptch" + struct.pack("<I", len(js)) + js)
open("Compost.amxd", "wb").write(data)
open("Compost.maxpat", "w").write(json.dumps(pat, indent=1))
print(len(data))
