"""Prepare dans Ableton Live la seance d'ecoute du palier 1 (etape 8) : une piste MIDI, une scene par progression.

Usage, sur la machine ou Live tourne, Set ouvert, script de controle AbletonLiveMCP actif (port 16619) :
    python preparer_ecoute.py <fichier .mid> [<fichier .mid> ...]

Chaque fichier .mid doit avoir sa recette a cote (<nom>.json, ou recettes/<nom>.json pour les fichiers de
recettes/reference/) : le nom de la scene, le tempo et la mesure en viennent. Toutes les pistes du fichier vont dans
un seul clip. Bibliotheque standard de Python seulement (lecteur MIDI minimal : notes, format 0 ou 1).

Chaque geste est un appel a part (docs/PIEGES.md : creer une piste et la router dans le meme appel a fait planter
Live une fois). Rien n'est efface : les clips vont dans les cases vides de la piste "Compost ecoute", creee au besoin.
"""

from __future__ import annotations

import json
import socket
import struct
import sys
from pathlib import Path

PORT = 16619
PISTE = "Compost ecoute"


def lom(code: str):
    with socket.create_connection(("127.0.0.1", PORT), timeout=20) as s:
        s.sendall(json.dumps({"code": code}).encode("utf-8") + b"\n")
        tampon = b""
        while not tampon.endswith(b"\n"):
            morceau = s.recv(65536)
            if not morceau:
                break
            tampon += morceau
    r = json.loads(tampon)
    if r.get("status") != "ok":
        raise RuntimeError(f"Live : {r.get('error')}\n{r.get('traceback', '')}")
    return r.get("result")


def _vlq(d: bytes, i: int) -> tuple[int, int]:
    v = 0
    while True:
        b = d[i]
        i += 1
        v = (v << 7) | (b & 0x7F)
        if not b & 0x80:
            return v, i


def lire_midi(chemin: Path) -> list[tuple[int, float, float, int]]:
    """Notes (hauteur, debut en noires, duree en noires, velocite), toutes pistes confondues."""
    d = chemin.read_bytes()
    if d[:4] != b"MThd":
        raise ValueError(f"{chemin} : pas un fichier MIDI")
    _, _, pistes, division = struct.unpack(">IHHH", d[4:14])
    if division & 0x8000:
        raise ValueError(f"{chemin} : division SMPTE non lue")
    i, notes = 14, []
    for _ in range(pistes):
        if d[i:i + 4] != b"MTrk":
            raise ValueError(f"{chemin} : piste attendue")
        taille = struct.unpack(">I", d[i + 4:i + 8])[0]
        j, fin, t, statut, ouvertes = i + 8, i + 8 + taille, 0, 0, {}
        while j < fin:
            delta, j = _vlq(d, j)
            t += delta
            if d[j] & 0x80:
                statut = d[j]
                j += 1
            if statut == 0xFF:
                j += 1
                n, j = _vlq(d, j)
                j += n
            elif statut in (0xF0, 0xF7):
                n, j = _vlq(d, j)
                j += n
            else:
                genre = statut & 0xF0
                if genre in (0xC0, 0xD0):
                    j += 1
                    continue
                a, b = d[j], d[j + 1]
                j += 2
                if genre == 0x90 and b > 0:
                    ouvertes.setdefault(a, []).append((t, b))
                elif genre in (0x80, 0x90) and ouvertes.get(a):
                    debut, v = ouvertes[a].pop(0)
                    notes.append((a, debut / division, (t - debut) / division, v))
        i = fin
    return sorted(notes, key=lambda n: (n[1], n[0]))


def recette_de(mid: Path) -> dict:
    for c in (mid.with_suffix(".json"), mid.parent.parent / (mid.stem + ".json")):
        if c.is_file():
            return json.loads(c.read_text(encoding="utf-8"))
    raise FileNotFoundError(f"{mid} : recette introuvable a cote ({mid.stem}.json)")


def main(fichiers: list[str]) -> None:
    if not lom("1 + 1") == 2:
        raise RuntimeError("Live ne repond pas")
    # 1. La piste (creee seule, dans son propre appel).
    rang = lom(f"result = next((i for i, t in enumerate(song.tracks) if t.name == {PISTE!r}), -1)")
    if rang < 0:
        rang = lom("song.create_midi_track(-1)\nresult = len(song.tracks) - 1")
        lom(f"song.tracks[{rang}].name = {PISTE!r}")
    # 2. Un piano, s'il n'y a pas deja un instrument.
    if not lom(f"result = len(song.tracks[{rang}].devices)"):
        try:
            nom = lom(f"result = load_to(song.tracks[{rang}], browser.sounds, 'Grand Piano').name")
            print("instrument :", nom)
        except RuntimeError as e:
            print("pas de piano trouve dans la bibliotheque, a poser a la main :", str(e).splitlines()[0])
    for k, f in enumerate(fichiers, 1):
        mid = Path(f)
        r = recette_de(mid)
        notes = lire_midi(mid)
        longueur = max(n[1] + n[2] for n in notes)
        temps = int(r.get("mesure", "4/4").split("/")[0])
        # 3. Une case vide (une scene de plus au besoin), dans son propre appel.
        case = lom(f"result = next((i for i, c in enumerate(song.tracks[{rang}].clip_slots) if not c.has_clip), -1)")
        if case < 0:
            case = lom("song.create_scene(-1)\nresult = len(song.scenes) - 1")
        titre = f"{k} {mid.stem} : {r.get('titre', '')} ({r['tempo']})"
        lom(f"c = song.tracks[{rang}].clip_slots[{case}]\nc.create_clip({longueur!r})\nc.clip.name = {titre!r}")
        specs = ", ".join(f"MidiNoteSpecification(pitch={h}, start_time={d!r}, duration={u!r}, velocity={v})"
                          for h, d, u, v in notes)
        lom(f"song.tracks[{rang}].clip_slots[{case}].clip.add_new_notes(({specs},))")
        # 4. La scene porte le nom, le tempo et la mesure de la recette.
        lom(f"s = song.scenes[{case}]\ns.name = {titre!r}\ns.tempo = {float(r['tempo'])!r}")
        for attribut, valeur in (("tempo_enabled", True), ("time_signature_numerator", temps),
                                 ("time_signature_denominator", 4), ("time_signature_enabled", True)):
            try:
                lom(f"song.scenes[{case}].{attribut} = {valeur!r}")
            except RuntimeError:
                pass
        print(f"scene {case + 1} : {titre}, {len(notes)} notes, {longueur:g} noires")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(2)
    main(sys.argv[1:])
