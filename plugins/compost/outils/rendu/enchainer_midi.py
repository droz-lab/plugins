# Enchaine des fichiers MIDI de la ligne de commande, chacun de N mesures de 4/4, en un seul (etape AE : une forme
# entiere, une recette par partie, comme le plugin compose chaque partie a part et les enchaine).
# Usage : python3 enchainer_midi.py sortie.mid --mesures 4 a.mid b.mid ...   (demande mido)
# Etape AI : "b.mid@8" donne a ce fichier sa propre longueur (8 mesures), les autres gardent --mesures.
import sys
import mido


def main(argv):
    if len(argv) < 4 or argv[2] != "--mesures":
        print(__doc__ or "usage : enchainer_midi.py sortie.mid --mesures N a.mid b.mid ...")
        return 2
    sortie, mesures, fichiers = argv[1], int(argv[3]), argv[4:]
    pistes, decal, tpb = {}, 0, None
    for arg in fichiers:
        f, _, n = arg.partition("@")
        longueur = int(n) if n else mesures
        m = mido.MidiFile(f)
        tpb = tpb or m.ticks_per_beat
        for i, t in enumerate(m.tracks):
            absolu = 0
            ev = pistes.setdefault(i, [])
            for x in t:
                absolu += x.time
                if x.is_meta and x.type == "end_of_track":
                    continue
                if x.is_meta and decal > 0 and x.type in ("track_name", "set_tempo", "time_signature", "key_signature"):
                    continue
                ev.append((absolu + decal, x))
        decal += longueur * 4 * m.ticks_per_beat
    out = mido.MidiFile(ticks_per_beat=tpb)
    for i in sorted(pistes):
        piste, prec = mido.MidiTrack(), 0
        for t, x in sorted(pistes[i], key=lambda e: e[0]):
            piste.append(x.copy(time=t - prec))
            prec = t
        out.tracks.append(piste)
    out.save(sortie)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
