# Rendu d'ecoute sec (etape N) : des fichiers MIDI de la ligne de commande -> un MP3 mono, synthese simple, deux
# secondes de silence entre chaque fichier. Un timbre par canal : basse (1), accords (2), arpege (3), melodie (4).
# Usage : python3 rendre_mp3.py sortie.mp3 [--tours N] a.mid b.mid ...   (demande mido, numpy et ffmpeg)
# --tours N (etape P) : chaque fichier joue N fois de suite, comme le cycle du plugin qui boucle (la melodie d'un cycle
# est composee pour lui seul : elle revient telle quelle a chaque tour).
import subprocess, sys, tempfile, wave
import mido, numpy as np

SR = 44100

def note(freq, duree, canal, vel):
    n = int(duree * SR)
    t = np.arange(n) / SR
    a = vel / 127.0
    if canal == 1:    # basse : fondamentale et un peu d'octave, attaque nette
        s = np.sin(2 * np.pi * freq * t) + 0.35 * np.sin(4 * np.pi * freq * t)
        env = np.minimum(1, t / 0.005) * np.exp(-t * 1.2)
        g = 0.33
    elif canal == 3:  # arpege : pince, decroit vite
        s = np.sin(2 * np.pi * freq * t) + 0.5 * np.sin(4 * np.pi * freq * t) + 0.25 * np.sin(6 * np.pi * freq * t)
        env = np.minimum(1, t / 0.003) * np.exp(-t * 6.0)
        g = 0.16
    elif canal == 4:  # melodie : voix claire, un peu de vibrato d'amplitude, au-dessus des accords
        s = np.sin(2 * np.pi * freq * t) + 0.3 * np.sin(4 * np.pi * freq * t) + 0.12 * np.sin(6 * np.pi * freq * t)
        env = np.minimum(1, t / 0.012) * np.exp(-t * 0.9) * (1 + 0.06 * np.sin(2 * np.pi * 5.5 * t))
        g = 0.2
    else:             # accords : nappe douce
        s = np.sin(2 * np.pi * freq * t) + 0.2 * np.sin(4 * np.pi * freq * t)
        env = np.minimum(1, t / 0.03) * np.exp(-t * 0.4)
        g = 0.07
    rel = np.minimum(1, (n - np.arange(n)) / (0.01 * SR))  # fin sans clic
    return g * a * s * env * rel

def rendre(chemin, tours=1):
    m = mido.MidiFile(chemin)
    ouvertes, notes, t = {}, [], 0.0
    for msg in m:  # temps en secondes (tempo du fichier)
        t += msg.time
        if msg.type == 'note_on' and msg.velocity > 0:
            ouvertes[(msg.channel, msg.note)] = (t, msg.velocity)
        elif msg.type in ('note_off', 'note_on'):
            k = (msg.channel, msg.note)
            if k in ouvertes:
                d, v = ouvertes.pop(k)
                notes.append((d, t, msg.channel + 1, msg.note, v))
    cycle = max(n[1] for n in notes)
    notes = [(d + k * cycle, f + k * cycle, c, h, v) for k in range(tours) for d, f, c, h, v in notes]
    fin = max(n[1] for n in notes) + 1.0
    sortie = np.zeros(int(fin * SR) + SR)
    for d, f, c, h, v in notes:
        x = note(440.0 * 2 ** ((h - 69) / 12), f - d + 0.02, c, v)
        i = int(d * SR)
        sortie[i:i + len(x)] += x
    return sortie

def main():
    morceaux, args, tours = [], sys.argv[2:], 1
    if len(args) >= 2 and args[0] == '--tours':
        tours, args = max(1, int(args[1])), args[2:]
    for chemin in args:
        morceaux += [rendre(chemin, tours), np.zeros(2 * SR)]
    x = np.concatenate(morceaux)
    x = x / max(1.0, np.max(np.abs(x)) / 0.89)  # crete sous -1 dBFS, rien de non fini
    x = np.nan_to_num(x)
    with tempfile.NamedTemporaryFile(suffix='.wav') as w:
        with wave.open(w.name, 'wb') as f:
            f.setnchannels(1); f.setsampwidth(2); f.setframerate(SR)
            f.writeframes((x * 32767).astype('<i2').tobytes())
        subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-i', w.name, '-ac', '1', '-b:a', '96k', sys.argv[1]], check=True)

main()
