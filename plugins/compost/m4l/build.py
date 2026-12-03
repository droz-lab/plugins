# Device Max for Live "Compost" (etape J puis cadrage des pistes, 2026-12-03).
# Heberge Compost (VST3) dans un vst~ et envoie son MIDI au synthe place apres lui sur la meme piste.
# python3 build.py ecrit Compost.amxd et Compost.maxpat a cote.
# Pose du .amxd : User Library/Presets/MIDI Effects/Max MIDI Effect/.
# Face : Mode (Chef, Pupitre), Role (Basse, Accords, Arpege, Melodie), bouton Ouvrir (fenetre de Compost).
# Les menus du device font foi : un changement fait dans la fenetre de Compost n'y remonte pas.
# vst~ : parametre n (compte a partir de 1) regle par la liste "n valeur", valeur normalisee 0..1.
# Ordre des parametres de Compost (PluginProcessor.cpp) : 1 mode, 2 role (ancien, Basse ou Accords), ..., 33 partie
# (etape N, quatre roles). Un choix a n valeurs : index k = valeur normalisee k / (n - 1) (Mode : 0 ou 1 ; Role :
# 0, 1/3, 2/3, 1). Le menu Role regle "partie" ; un Set qui garde l'ancien device (Role sur le parametre 2) joue pareil,
# Compost recopie "role" dans "partie".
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
obj("vst", "vst~ 2 2 Compost @prefer VST3", [200, 260, 260, 22], 2, 8,
    ["signal", "signal", "", "", "int", "", "", ""])
line("vst", 4, "out", 0)

# Face
ui("titre", "comment", [200, 20, 120, 20], 1, 0, [], [4, 2, 120, 18], text="COMPOST",
   fontsize=11.0, fontface=1)
ui("mode", "live.menu", [200, 60, 100, 15], 1, 3, ["", "", "float"], [4, 34, 90, 15],
   parameter_enable=1, saved_attribute_attributes=saved("Mode", "Mode", ["Chef", "Pupitre"]),
   varname="Mode")
ui("role", "live.menu", [320, 60, 100, 15], 1, 3, ["", "", "float"], [4, 70, 90, 15],
   parameter_enable=1, saved_attribute_attributes=saved("Role", "Role", ["Basse", "Accords", "Arpege", "Melodie"]),
   varname="Role")
ui("lm", "comment", [200, 40, 60, 20], 1, 0, [], [4, 20, 60, 14], text="Mode", fontsize=9.0)
ui("lr", "comment", [320, 40, 60, 20], 1, 0, [], [4, 56, 60, 14], text="Role", fontsize=9.0)
ui("ouvrir", "live.text", [440, 60, 80, 20], 1, 2, ["", ""], [4, 100, 90, 18],
   text="Ouvrir", texton="Ouvrir", mode=0, parameter_enable=0)

obj("pm", "pak 1 0.", [200, 120, 60, 22], 2, 1, [""])
obj("div", "/ 3.", [320, 90, 40, 22], 2, 1, ["float"])
obj("pr", "pak 33 0.", [320, 120, 60, 22], 2, 1, [""])
line("mode", 0, "pm", 1)
line("role", 0, "div", 0)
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
obj("msgopen", "t open", [440, 120, 50, 22], 1, 1, [""])
line("ouvrir", 0, "msgopen", 0)
line("msgopen", 0, "vst", 0)

pat = {"patcher": {
    "fileversion": 1,
    "appversion": {"major": 9, "minor": 0, "revision": 0, "architecture": "x64", "modernui": 1},
    "classnamespace": "box", "rect": [100, 100, 640, 480],
    "openinpresentation": 1, "devicewidth": 100.0,
    "boxes": boxes, "lines": lines}}

js = json.dumps(pat).encode() + b"\n\x00"
data = (b"ampf" + struct.pack("<I", 4) + b"mmmm" + b"meta" + struct.pack("<I", 4) + struct.pack("<I", 7)
        + b"ptch" + struct.pack("<I", len(js)) + js)
open("Compost.amxd", "wb").write(data)
open("Compost.maxpat", "w").write(json.dumps(pat, indent=1))
print(len(data))
