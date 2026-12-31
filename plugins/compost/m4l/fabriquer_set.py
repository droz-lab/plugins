#!/usr/bin/env python3
"""Fabrique "Compost 8 voix.als", le Set Live pret a jouer : huit pistes, Compost.amxd puis Humus, un preset pose,
et Canopee en retour ("Queues seules").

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
import copy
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
        "choisir un preset, les huit voix et leurs sons suivent. Retour C : Canopée, délai et réverbe "
        "seuls, fermé au départ ; monter le départ C d'une piste pour l'envoyer dedans. Il faut Max for Live (Live Suite), "
        "Compost, Humus et Canopée.")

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

# Le retour C, « Queues Canopee » : l'echo du preset Dub de Canopee, sans le son direct. Humus a deja ses propres effets,
# voix par voix : ce retour sert a jeter une piste dans un delai a la main. Pas de pompe : celle de Humus suffit.
# (identifiant, nom, valeur dans l'etat, valeur de 0 a 1 montree par Live), dans l'ordre du plugin (Canopee 0.1.0).
RETOUR, RETOUR_COULEUR = "Queues Canopée", 20
CANOPEE = [
    ("role", "Rôle", 8, 1), ("chene_dose", "Chêne", 0, 0), ("chene_couleur", "Chêne couleur", 50, 0.5),
    ("chene_type", "Chêne écorce", 0, 0), ("tremble_dose", "Tremble", 0, 0),
    ("tremble_vitesse", "Tremble vitesse", 0.6, 0.468999207), ("tremble_pas", "Tremble durée", 6, 0.6),
    ("tremble_type", "Tremble sorte", 0, 0), ("saule_dose", "Saule", 28, 0.28), ("saule_pas", "Saule temps", 4, 0.4),
    ("saule_retours", "Saule retours", 60, 0.6), ("saule_couleur", "Saule couleur", 35, 0.35),
    ("saule_type", "Saule sorte", 2, 1), ("sequoia_dose", "Séquoia", 18, 0.18), ("sequoia_taille", "Séquoia taille", 35, 0.35),
    ("sequoia_couleur", "Séquoia couleur", 40, 0.4), ("sequoia_recul", "Séquoia recul", 0, 0), ("pompe_dose", "Pompe", 0, 0),
    ("pompe_retour", "Pompe retour", 0.5, 0.5), ("pompe_sur", "Pompe suit", 0, 0), ("pompe_cible", "Pompe baisse", 0, 0),
    ("m_espace", "Espace", 50, 0.5), ("sortie", "Sortie", 1, 1), ("volume", "Volume", 0, 0.9090909362),
]
FERME = "0.0003162277571"  # un depart a -inf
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


def xml_canopee() -> bytes:
    return ('<?xml version="1.0" encoding="UTF-8"?> <ETAT version_etat="1" largeur="928" hauteur="619" role_fixe="1" preset="dub">'
            + "".join(f'<PARAM id="{i}" value="{float(v)}"/>' for i, _, v, _ in sorted(CANOPEE)) + "</ETAT>").encode()


def numero_vst3(ident: str) -> int:
    """Le numero que JUCE donne a un parametre dans un VST3 : juce::String::hashCode, sans le signe."""
    n = 0
    for c in ident:
        n = (n * 31 + ord(c)) & 0xFFFFFFFF
    return n & 0x7FFFFFFF


def est_cible(e) -> bool:
    """Ce qu'une automation peut viser : un numero unique dans tout le Set, sous NextPointeeId."""
    return e.get("Id") is not None and (e.tag == "Pointee" or e.tag.endswith("Target") or e.tag.startswith("ControllerTargets."))


def renumeroter(ls, *morceaux) -> None:
    """Des morceaux copies dans le Set : leurs cibles d'automation prennent des numeros neufs."""
    suivant = ls.find("NextPointeeId")
    n = int(suivant.get("Value"))
    for m in morceaux:
        for e in m.iter():
            if est_cible(e):
                e.set("Id", str(n))
                n += 1
    suivant.set("Value", str(n))


def poser_canopee(ls) -> None:
    """Ajoute le retour C s'il manque (copie du retour B et d'un Humus, qui ont la meme forme), puis regle Canopee."""
    pistes = ls.find("Tracks")
    retours = [t for t in pistes if t.tag == "ReturnTrack"]
    if len(retours) == 2:
        retour = copy.deepcopy(retours[1])
        retour.set("Id", str(max(int(t.get("Id")) for t in pistes) + 1))
        devices = retour.find("DeviceChain/DeviceChain/Devices")
        for d in list(devices):
            devices.remove(d)
        devices.append(copy.deepcopy(pistes_de(ls)[1].find(".//PluginDevice")))
        devices[0].set("Id", "0")
        renumeroter(ls, retour)
        pistes.insert(list(pistes).index(retours[1]) + 1, retour)
        for liste in ls.iter("Sends"):
            if len(liste):
                envoi = copy.deepcopy(liste[1])
                envoi.set("Id", "2")
                envoi.find("Send/Manual").set("Value", FERME)
                renumeroter(ls, envoi)
                liste.append(envoi)
        avant = copy.deepcopy(ls.find("SendsPre")[1])
        avant.set("Id", "2")
        ls.find("SendsPre").append(avant)
    retour = [t for t in pistes if t.tag == "ReturnTrack"][2]
    retour.find("Name/EffectiveName").set("Value", "C-" + RETOUR)
    retour.find("Name/UserName").set("Value", RETOUR)
    retour.find("Color").set("Value", str(RETOUR_COULEUR))
    d = retour.find(".//PluginDevice")
    for n in ("LastSelectedTimeableIndex", "LastSelectedClipEnvelopeIndex"):
        d.find(n).set("Value", "0")
    d.find(".//BrowserContentPath").set("Value", "query:Plugins#VST3:Droz:Canopee")
    d.find(".//BranchDeviceId").set("Value", "device:vst3:audiofx:abcdef01-9182-faeb-4472-6f7a43616e31")
    info = d.find("PluginDesc/Vst3PluginInfo")
    info.find("Name").set("Value", "Canopee")
    info.find("NumAudioInputs").set("Value", "1")
    for e in info.iter("DeviceType"):
        e.set("Value", "2")  # un effet
    for e in info.iter("Fields.3"):
        e.set("Value", str(int.from_bytes(b"Can1", "big")))
    info.find(".//ProcessorState").text = hexa(vc2(xml_canopee()) + PRIVE)
    for i, p in enumerate(d.find("ParameterList")):
        ident, nom, _, valeur = CANOPEE[i] if i < len(CANOPEE) else (None, "", 0, 0.1234567687)  # emplacement libre de Live
        p.find("ParameterName").set("Value", nom)
        p.find("ParameterId").set("Value", str(numero_vst3(ident) if ident else -1))
        p.find("VisualIndex").set("Value", str(i if ident else 1073741823))
        p.find("ParameterValue/Manual").set("Value", str(valeur))
        for borne, v in (("First", "0"), ("Last", "1")):
            p.find(f"LastUserRange/{borne}").set("Value", v if ident else "Invalid")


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

    # Trois retours (A Reverb, B Delay, C Canopee) : pas d'envoi en trop.
    poser_canopee(ls)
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
    retours = [t for t in ls.find("Tracks") if t.tag == "ReturnTrack"]
    if [t.find("Name/UserName").get("Value") for t in retours][2:] != [RETOUR]:
        fautes.append(f"retour C absent ou mal nomme : {RETOUR}")
    else:
        canopee = xml_de(bytes.fromhex(re.sub(r"\s", "", retours[2].findtext(".//ProcessorState"))))
        fautes += [f"{RETOUR} : {i} vaut {parametre(canopee, i)}, attendu {float(v)}" for i, _, v, _ in CANOPEE
                   if parametre(canopee, i) != v]
    for t in [*pistes, *retours]:
        departs = t.findall(".//Sends/TrackSendHolder")
        if [d.get("Id") for d in departs] != [str(i) for i in range(len(retours))]:
            fautes.append(f"{t.find('Name/EffectiveName').get('Value')} : {len(departs)} departs pour {len(retours)} retours")
        elif departs[-1].find("Send/Manual").get("Value") != FERME:
            fautes.append(f"{t.find('Name/EffectiveName').get('Value')} : depart C ouvert")
    if len(ls.find("SendsPre")) != len(retours):
        fautes.append("SendsPre ne suit pas le nombre de retours")
    ids = [e.get("Id") for e in racine.iter() if est_cible(e)]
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
    print(f"{SET.name} : {len(PISTES)} pistes, trois retours, rien a redire ({SET.stat().st_size // 1024} Ko)")


if __name__ == "__main__":
    main()
