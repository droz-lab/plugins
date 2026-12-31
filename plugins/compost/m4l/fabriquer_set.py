#!/usr/bin/env python3
"""Fabrique "Compost 8 voix.als", le Set Live pret a jouer : huit pistes, Compost.amxd puis Humus, un preset pose.

    python3 tools/banc/construire.py                                    les deux plugins, compiles pour node (une minute)
    python3 plugins/compost/m4l/fabriquer_set.py                        refait le Set (preset Psytrance)
    python3 plugins/compost/m4l/fabriquer_set.py --preset banque-dub    un autre depart
    python3 plugins/compost/m4l/fabriquer_set.py --verifier             lit le Set et dit ce qui cloche, sans rien ecrire

Le Set sert de moule a lui-meme : seuls changent les etats des plugins, le tempo, les noms et les couleurs. Les etats
viennent des vrais plugins (banc d'essai), donc d'une version donnee ; une version suivante les relit (Etat.cpp).
A refaire quand le preset de depart change de reglages ou de sons. Live fait foi pour le reste du fichier : pour changer
le routage ou ajouter une piste, l'ouvrir dans Live, l'enregistrer, le remettre ici et relancer ce script.
"""
import argparse
import base64
import gzip
import json
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ICI = Path(__file__).resolve().parent
RACINE = ICI.parents[2]
SET = ICI / "Compost 8 voix.als"
DEVICE = "Presets/MIDI Effects/Max MIDI Effect/Compost.amxd"  # dans la User Library
NOTE = ("Compost 8 voix : chaque piste porte Compost (device Max) et Humus. La piste Batterie est le chef : bouton Ouvrir, "
        "choisir un preset, les huit voix et leurs sons suivent. Il faut Max for Live (Live Suite), Compost et Humus.")

# Piste, voix du banc, rang dans le menu Role du device (build.py), rang du role dans Humus, couleur de Live la plus
# proche de droz::ui::colours::role.
PISTES = [
    ("Batterie", "batterie", 4, 7, 0),
    ("Basse", "basse", 0, 0, 39),
    ("Nappe", "nappe", 5, 3, 33),
    ("Accords", "accords", 1, 4, 22),
    ("Arpège", "arpege", 2, 5, 20),
    ("Mélodie", "melodie", 3, 2, 17),
    ("Contrechant", "contrechant", 6, 6, 30),
    ("FX", "fx", 7, 8, 41),
]
PARTIES = {"basse": 0, "accords": 1, "arpege": 2, "melodie": 3}
A_PLAT = {"Volume": "1", "Pan": "0", "Speaker": "true"}  # 0 dB, centre, piste active ; tranche Main comprise
A_PART = ("batterie", "nappe", "contrechant", "fx")  # un oui / non chacun, pas une valeur de "partie"

ALPHABET = ".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+"  # juce::MemoryBlock::toBase64Encoding
PRIVE = (b"\0" * 8 + b"JUCEPrivateData\0\x01\x01Bypass\0\x01\x01\x03\0" + b"\x1d" + b"\0" * 7 + b"JUCEPrivateData")


def juce64(d: bytes) -> str:
    v = int.from_bytes(d, "little")
    n = (len(d) * 8 + 5) // 6
    bits = bin(v)[2:].zfill(n * 6)
    return f"{len(d)}." + "".join(ALPHABET[int(bits[len(bits) - 6 * (i + 1):len(bits) - 6 * i], 2)] for i in range(n))


def lire_juce64(s: str) -> bytes:
    n, d = s.split(".", 1)
    v = 0
    for i, c in enumerate(d):
        v |= ALPHABET.index(c) << (6 * i)
    return (v & ((1 << (8 * int(n))) - 1)).to_bytes(int(n), "little")


def vc2(xml: bytes) -> bytes:  # juce::AudioProcessor::copyXmlToBinary
    return b"VC2!" + len(xml).to_bytes(4, "little") + xml + b"\0"


def xml_de(etat: bytes) -> bytes:
    if etat[:4] != b"VC2!":
        raise ValueError("etat de plugin illisible")
    return etat[8:8 + int.from_bytes(etat[4:8], "little")]


def du_banc(texte: str) -> bytes:
    """L'etat donne par le banc, sans son en-tete : en WebAssembly, JUCE l'ecrit gros-boutiste (Live l'attend petit)."""
    return base64.b64decode(texte)[8:].rstrip(b"\0")


def regler(xml: bytes, valeurs: dict) -> bytes:
    for cle, valeur in valeurs.items():
        xml, n = re.subn(rb'(<PARAM id="%s" value=")[^"]*(")' % cle.encode(), rb"\g<1>%s\g<2>" % str(float(valeur)).encode(), xml)
        if n != 1:
            raise ValueError(f"reglage absent de l'etat : {cle}")
    return xml


def hexa(d: bytes) -> str:
    h = d.hex().upper()
    return "\n" + "\n".join(h[i:i + 80] for i in range(0, len(h), 80)) + "\n"


def blob_max(etat: bytes) -> bytes:
    """Ce que vst~ garde dans un Set : l'etat du VST3 vu par un hote JUCE, dans un instantane de Max."""
    vst3 = vc2(b'<?xml version="1.0" encoding="UTF-8"?> <VST3PluginState><IComponent>' + juce64(etat + PRIVE).encode()
               + b"</IComponent></VST3PluginState>")
    j = {"vst~": [{"filetype": "C74Snapshot", "version": 2, "minorversion": 0, "name": "Compost",
                   "origin": "Compost.vst3info", "type": "VST3", "subtype": "Instrument", "embed": 1,
                   "snapshot": {"pluginname": "Compost.vst3info", "plugindisplayname": "Compost", "pluginsavedname": "",
                                "pluginsaveduniqueid": -944945773, "version": 1, "isbank": 0, "isbase64": 1,
                                "blob": juce64(vst3)}}]}
    return json.dumps(j, indent=4).replace("\n", "\r\n").encode() + b"\0"


def etat_compost(blob: str) -> bytes:
    j = json.loads(bytes.fromhex(re.sub(r"\s", "", blob)).rstrip(b"\0"))
    dehors = ET.fromstring(xml_de(lire_juce64(j["vst~"][0]["snapshot"]["blob"])))
    return xml_de(lire_juce64(dehors.findtext("IComponent")))


def parametre(xml: bytes, cle: str) -> float:
    return float(re.search(rb'<PARAM id="%s" value="([^"]*)"' % cle.encode(), xml).group(1))


def pistes_de(ls):
    return [t for t in ls.find("Tracks") if t.tag == "MidiTrack"]


def menus(piste) -> dict:
    return {p.find(".//Name").get("Value"): p.find(".//Manual") for p in piste.iter("MxDEnumParameter")}


def etats_du_banc(dossier: Path | None, preset: str) -> dict:
    if dossier is None:
        trouves = sorted((RACINE / "build/banc/page/versions").glob("*/banc.js"), key=lambda p: p.stat().st_mtime)
        if not trouves:
            sys.exit("Banc absent : lancer d'abord python3 tools/banc/construire.py")
        dossier = trouves[-1].parent
    r = subprocess.run(["node", str(ICI / "etats_du_banc.js"), str(dossier), preset], capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"Banc : {r.stderr.strip()}")
    return json.loads(r.stdout)


def fabriquer(racine, etats: dict) -> None:
    ls = racine.find("LiveSet")
    pistes = pistes_de(ls)
    if len(pistes) != len(PISTES):
        sys.exit(f"Le moule a {len(pistes)} pistes MIDI, il en faut {len(PISTES)}")
    tempo = etats["preset"]["tempo"]
    if etats["preset"]["mesure"] != "4/4":
        sys.exit("Le moule est en 4/4 : choisir un preset en 4/4")
    chef, pupitre = (du_banc(etats[k]) for k in ("chef", "pupitre"))
    for i, (piste, (nom, voix, rang, _, couleur)) in enumerate(zip(pistes, PISTES)):
        for n in ("EffectiveName", "UserName"):
            piste.find(f"Name/{n}").set("Value", nom)
        piste.find("Color").set("Value", str(couleur))
        m = menus(piste)
        m["Mode"].set("Value", str(int(i > 0)))
        m["Role"].set("Value", str(rang))
        valeurs = {"mode": int(i > 0), "sortie": 0, "partie": PARTIES.get(voix, 1), "role": 0 if voix == "basse" else 1}
        valeurs.update({k: int(k == voix) for k in A_PART})
        piste.find(".//Blob").text = hexa(blob_max(vc2(regler(chef if i == 0 else pupitre, valeurs))))
        piste.find(".//PluginDevice//ProcessorState").text = hexa(vc2(du_banc(etats["voix"][voix])) + PRIVE)

    # Console a plat : le moule a ete enregistre avec les niveaux d'ecoute de quelqu'un.
    for m in ls.iter("Mixer"):
        for cle, valeur in A_PLAT.items():
            m.find(f"{cle}/Manual").set("Value", valeur)

    # Deux retours (A Reverb, B Delay) : pas d'envoi en trop.
    retours = sum(t.tag == "ReturnTrack" for t in ls.find("Tracks"))
    for liste in [*ls.iter("Sends"), ls.find("SendsPre")]:
        for envoi in list(liste)[retours:]:
            liste.remove(envoi)

    # Rien de la machine ou le moule a ete fait : Live retrouve le device par sa place dans la User Library (type 6).
    for ref in racine.iter("FileRef"):
        if ref.find("RelativePath").get("Value") == DEVICE:
            ref.find("Path").set("Value", "")

    principal = ls.find("MainTrack")
    m = principal.find("DeviceChain/Mixer/Tempo")
    m.find("Manual").set("Value", str(tempo))
    cible = m.find("AutomationTarget").get("Id")
    for env in principal.iter("AutomationEnvelope"):
        if env.find("EnvelopeTarget/PointeeId").get("Value") == cible:
            for e in env.iter("FloatEvent"):
                e.set("Value", str(tempo))
    ls.find("Annotation").set("Value", NOTE)
    ls.find("HighlightedTrackIndex").set("Value", "0")
    ls.find("Transport/CurrentTime").set("Value", "0")


def verifier(racine) -> list[str]:
    """Les fautes du Set : un role faux joue la mauvaise voix sans rien dire (vu le 31/12/2026 sur Nappe et Contrechant)."""
    ls, fautes = racine.find("LiveSet"), []
    pistes = pistes_de(ls)
    if [p.find("Name/UserName").get("Value") for p in pistes] != [p[0] for p in PISTES]:
        fautes.append("pistes absentes ou dans le desordre")
    for i, (piste, (nom, voix, rang, humus, _)) in enumerate(zip(pistes, PISTES)):
        m = menus(piste)
        compost = etat_compost(piste.findtext(".//Blob"))
        synthe = xml_de(bytes.fromhex(re.sub(r"\s", "", piste.findtext(".//PluginDevice//ProcessorState"))))
        attendu = {"menu Mode": (float(m["Mode"].get("Value")), i > 0), "menu Role": (float(m["Role"].get("Value")), rang),
                   "mode": (parametre(compost, "mode"), i > 0), "sortie": (parametre(compost, "sortie"), 0),
                   "partie": (parametre(compost, "partie"), PARTIES.get(voix, 1)),
                   "role de Humus": (parametre(synthe, "role"), humus)}
        attendu.update({k: (parametre(compost, k), k == voix) for k in A_PART})
        attendu.update({f"muet_{v}": (parametre(compost, f"muet_{v}"), 0) for _, v, *_ in PISTES})
        fautes += [f"{nom} : {k} vaut {a}, attendu {float(b)}" for k, (a, b) in attendu.items() if a != float(b)]
        if not re.search(rb' son="humus-[a-z0-9-]+-%s"' % voix.encode(), synthe):
            fautes.append(f"{nom} : Humus n'a pas de son du role")
    for m in ls.iter("Mixer"):
        fautes += [f"console : {k} a {m.find(f'{k}/Manual').get('Value')}, attendu {v}" for k, v in A_PLAT.items()
                   if m.find(f"{k}/Manual").get("Value") != v]
    ids = [e.get("Id") for e in racine.iter() if e.tag in ("AutomationTarget", "ModulationTarget", "Pointee")]
    if len(ids) != len(set(ids)) or max(map(int, ids)) >= int(ls.find("NextPointeeId").get("Value")):
        fautes.append("identifiants de Live en double ou hors borne")
    texte = ET.tostring(racine, encoding="unicode")
    fautes += [f"chemin d'une machine : {c}" for c in sorted(set(re.findall(r'Value="([A-Z]:/[^"]*)"', texte)))]
    return fautes


def main() -> None:
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--preset", default="banque-psytrance")
    a.add_argument("--banc", type=Path, help="dossier qui contient banc.js (defaut : la derniere version construite)")
    a.add_argument("--moule", type=Path, default=SET, help="Set d'ou partir (defaut : celui du depot)")
    a.add_argument("--verifier", action="store_true")
    o = a.parse_args()
    racine = ET.fromstring(gzip.decompress(o.moule.read_bytes()))
    if not o.verifier:
        fabriquer(racine, etats_du_banc(o.banc, o.preset))
    if fautes := verifier(racine):
        sys.exit("\n".join(fautes))
    if not o.verifier:
        xml = b'<?xml version="1.0" encoding="UTF-8"?>\n' + ET.tostring(racine, encoding="utf-8") + b"\n"
        SET.write_bytes(gzip.compress(xml, 9, mtime=0))
    print(f"{SET.name} : {len(PISTES)} pistes, rien a redire ({SET.stat().st_size // 1024} Ko)")


if __name__ == "__main__":
    main()
