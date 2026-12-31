# Rendu d'ecoute sec (etape N) : des fichiers MIDI de la ligne de commande -> un MP3 mono, synthese simple, deux
# secondes de silence entre chaque fichier. Un timbre par canal : basse (1), accords (2), arpege (3), melodie (4),
# batterie (10, numeros General MIDI : kick, caisse claire, clap, cercle, charleys, ride, crash, toms ; etape T).
# Usage : python3 rendre_mp3.py sortie.mp3 [--tours N] a.mid b.mid ...   (demande mido, numpy et ffmpeg)
# --tours N (etape P) : chaque fichier joue N fois de suite, comme le cycle du plugin qui boucle (la melodie d'un cycle
# est composee pour lui seul : elle revient telle quelle a chaque tour).
# Etape AK : les CC 7 (volume) et 11 (expression) d'un canal reglent le gain de ses notes (lisse en 3 ms), comme l'Ecoute du
# plugin : le ducking s'entend. Les autres CC ne changent rien au rendu (ils sont pour le synthe du DAW).
# Etape AM : la molette (pitch bend) d'un canal change la hauteur de ses notes, a l'etendue annoncee par le RPN 0 (CC 101 et
# 100 a 0, puis CC 6 = demi-tons ; +/-2 sans RPN), tenue entre deux messages : la glissade de la melodie s'entend.
# Etape AN : la nappe (canal 5) a son timbre de pad : attaque lente (0,25 s), tenue sans chute, deux ondes un peu
# desaccordees ; elle ne prend plus le timbre des accords.
# Etape AO : le contrechant (canal 6) a un timbre de cor doux : harmoniques impaires, attaque moyenne (40 ms), tenu,
# sous la melodie pour qu'on distingue les deux lignes.
# Etape CF : les FX (canal 8, notes 36 a 41) ont chacun leur son : impact grave, coup inverse (bruit qui enfle et
# s'arrete net), roulement (caisse claire), montee (sinus qui monte), bruit montant (bruit qui s'eclaircit et enfle),
# bruit descendant (l'inverse). La courbe de CC des FX ne change rien au rendu (les balayages sont deja dans le son).
# Etape DB : la suite des FX (canal 8, notes 42 a 45) : echo (un coup clair repete a la croche pointee, qui s'eteint : la
# queue de delai qu'un pad porterait), coupure (un souffle tres leger, pour entendre que le pad est tenu : l'effet est le
# silence des autres), descente de 808 (sinus qui tombe de 110 a 30 Hz sur la duree de la note), balayage (bruit filtre
# dont la couleur monte puis redescend sur la duree de la note). La queue de l'echo depasse la note ; le tempo est lu
# dans le fichier pour la croche pointee.
# Etape BH : les messages MTS d'accordage de notes (F0 7F <dev> 08 02, ecrits par l'export avec "export.accordage" ou
# --accordage) donnent a chaque touche sa hauteur exacte ; sans MTS, le tempere comme avant.
import subprocess, sys, tempfile, wave
import mido, numpy as np

SR = 44100

def note(freq, duree, canal, vel, facteur=None):
    n = int(duree * SR)
    t = np.arange(n) / SR
    a = vel / 127.0
    tp = t
    if facteur is not None and len(facteur) >= n:  # etape AM : la molette, facteur de frequence par echantillon
        tp = np.cumsum(facteur[:n]) / SR  # "temps de phase" : sin(2 pi f tp) suit la hauteur tournee
    if canal == 1:    # basse : fondamentale et un peu d'octave, attaque nette
        s = np.sin(2 * np.pi * freq * tp) + 0.35 * np.sin(4 * np.pi * freq * tp)
        env = np.minimum(1, t / 0.005) * np.exp(-t * 1.2)
        g = 0.33
    elif canal == 3:  # arpege : pince, decroit vite
        s = np.sin(2 * np.pi * freq * tp) + 0.5 * np.sin(4 * np.pi * freq * tp) + 0.25 * np.sin(6 * np.pi * freq * tp)
        env = np.minimum(1, t / 0.003) * np.exp(-t * 6.0)
        g = 0.16
    elif canal == 4:  # melodie : voix claire, un peu de vibrato d'amplitude, au-dessus des accords
        s = np.sin(2 * np.pi * freq * tp) + 0.3 * np.sin(4 * np.pi * freq * tp) + 0.12 * np.sin(6 * np.pi * freq * tp)
        env = np.minimum(1, t / 0.012) * np.exp(-t * 0.9) * (1 + 0.06 * np.sin(2 * np.pi * 5.5 * t))
        g = 0.2
    elif canal == 5:  # nappe (etape AN) : pad, attaque lente, tenue, chorus leger
        s = (np.sin(2 * np.pi * freq * tp) + np.sin(2 * np.pi * freq * 1.004 * tp)
             + 0.25 * np.sin(4 * np.pi * freq * tp) + 0.1 * np.sin(6 * np.pi * freq * tp))
        env = np.minimum(1, t / 0.25) * (0.85 + 0.15 * np.exp(-t * 0.5))
        g = 0.045
    elif canal == 6:  # contrechant (etape AO) : cor doux, harmoniques impaires, attaque moyenne
        s = np.sin(2 * np.pi * freq * tp) + 0.4 * np.sin(6 * np.pi * freq * tp) + 0.15 * np.sin(10 * np.pi * freq * tp)
        env = np.minimum(1, t / 0.04) * (0.7 + 0.3 * np.exp(-t * 1.5))
        g = 0.17
    else:             # accords : nappe douce
        s = np.sin(2 * np.pi * freq * tp) + 0.2 * np.sin(4 * np.pi * freq * tp)
        env = np.minimum(1, t / 0.03) * np.exp(-t * 0.4)
        g = 0.07
    rel = np.minimum(1, (n - np.arange(n)) / (0.01 * SR))  # fin sans clic
    return g * a * s * env * rel

BRUIT = np.random.default_rng(20261203).uniform(-1, 1, SR * 2)  # bruit seme : meme fichier, meme son

def aigu(x):  # bruit eclairci (difference premiere, deux fois) pour les cymbales
    return np.diff(np.diff(x, prepend=0), prepend=0)

def frappe(num, vel):
    """Une frappe de batterie synthetique (canal 10, carte General MIDI)."""
    a = vel / 127.0
    def env(d, n):
        t = np.arange(n) / SR
        return np.exp(-t / d) * np.minimum(1, t / 0.001), t
    if num in (35, 36):                      # kick : sinus qui tombe de 150 a 50 Hz
        n = int(0.35 * SR); e, t = env(0.12, n)
        f = 50 + 100 * np.exp(-t / 0.03)
        return 0.9 * a * np.sin(2 * np.pi * np.cumsum(f) / SR) * e
    if num in (38, 40):                      # caisse claire : bruit et corps a 190 Hz
        n = int(0.25 * SR); e, t = env(0.07, n)
        return 0.45 * a * (0.7 * BRUIT[:n] + 0.5 * np.sin(2 * np.pi * 190 * t)) * e
    if num == 39:                            # clap : trois salves de bruit
        n = int(0.25 * SR); e, t = env(0.06, n)
        salves = sum(((t >= k * 0.01) & (t < k * 0.01 + 0.004)) for k in range(3)) + (t >= 0.03)
        return 0.45 * a * aigu(BRUIT[:n]) * e * salves
    if num == 37:                            # cercle (side stick) : clic boise
        n = int(0.06 * SR); e, t = env(0.012, n)
        return 0.4 * a * (np.sin(2 * np.pi * 1700 * t) + 0.5 * BRUIT[:n]) * e
    if num in (42, 44, 46):                  # charleys : ferme, pied, ouvert
        d = {42: 0.025, 44: 0.02, 46: 0.18}[num]
        n = int((d * 6) * SR); e, t = env(d, n)
        return 0.22 * a * aigu(BRUIT[1000:1000 + n]) * e
    if num in (51, 53):                      # ride : partiels inharmoniques
        n = int(0.8 * SR); e, t = env(0.35, n)
        s = sum(np.sin(2 * np.pi * f * t) for f in (3150, 4230, 5370, 6800))
        return 0.05 * a * (s + 0.6 * aigu(BRUIT[:n])) * e
    if num in (49, 57):                      # crash : bruit long
        n = int(1.6 * SR); e, t = env(0.5, n)
        return 0.25 * a * aigu(BRUIT[:n]) * e
    if 41 <= num <= 50:                      # toms : sinus qui tombe, plus aigu avec le numero
        n = int(0.4 * SR); e, t = env(0.15, n)
        f0 = 80 + (num - 41) * 18
        return 0.6 * a * np.sin(2 * np.pi * np.cumsum(f0 * (1 + 0.5 * np.exp(-t / 0.05))) / SR) * e
    n = int(0.05 * SR); e, t = env(0.01, n)  # autre : clic
    return 0.3 * a * BRUIT[:n] * e

NOIRE = 0.5  # duree d'une noire en secondes (etape DB : l'echo se cale dessus ; rendre() la lit dans le fichier)

def fxson(num, vel, duree):
    """Un FX synthetique (canal 8, etape CF) : 36 impact, 37 coup inverse, 38 roulement, 39 montee, 40 bruit montant,
    41 bruit descendant ; etape DB : 42 echo, 43 coupure, 44 descente de 808, 45 balayage. Bruit seme par note : meme
    fichier, meme son."""
    a = vel / 127.0
    duree = max(0.05, duree)
    if num == 42:                            # echo : un coup clair, repete a la croche pointee, six fois, de moins en moins fort
        pas = 0.75 * NOIRE
        n = int((6 * pas + 0.4) * SR); s = np.zeros(n)
        m = int(0.18 * SR); t = np.arange(m) / SR
        coup = (np.sin(2 * np.pi * 880 * t) + 0.5 * np.sin(2 * np.pi * 1320 * t)) * np.exp(-t / 0.045) * np.minimum(1, t / 0.002)
        for k in range(7):
            i = int(k * pas * SR)
            s[i:i + m] += coup[:max(0, min(m, n - i))] * 0.62 ** k
        return 0.3 * a * s
    if num == 44:                            # descente de 808 : sinus de 110 a 30 Hz sur la note, qui s'eteint
        n = int(duree * SR); t = np.arange(n) / SR; x = t / duree
        f = 110 * (30 / 110) ** x
        fin = np.minimum(1, (n - np.arange(n)) / (0.01 * SR))
        return 0.6 * a * np.sin(2 * np.pi * np.cumsum(f) / SR) * (1 - 0.6 * x) * np.minimum(1, t / 0.004) * fin
    if num in (43, 45):
        n = int(duree * SR); t = np.arange(n) / SR; x = t / duree
        bruit = np.random.default_rng(1000 + num).uniform(-1, 1, n)
        fin = np.minimum(1, (n - np.arange(n)) / (0.01 * SR)) * np.minimum(1, t / 0.01)
        if num == 43:                        # coupure : un souffle tres leger (le pad est tenu), rien d'autre
            return 0.02 * a * np.convolve(bruit, np.ones(32) / 32, mode='same') * 4.0 * fin
        # balayage : filtre a un pole dont la coupure suit la courbe (monte en x^2 jusqu'au milieu, redescend en miroir)
        c = np.where(x < 0.5, (2 * x) ** 2, (2 - 2 * x) ** 2)
        k = 0.004 + 0.5 * c ** 1.5
        s = np.zeros(n); y = 0.0
        for i in range(n):
            y += k[i] * (bruit[i] - y)
            s[i] = y
        return 0.22 * a * s * (0.35 + 0.65 * c) * fin
    if num == 38:
        return 0.8 * frappe(38, vel)
    if num == 36:                            # impact : sinus qui tombe de 90 a 32 Hz, et un souffle bref
        n = int(1.6 * SR); t = np.arange(n) / SR
        f = 32 + 58 * np.exp(-t / 0.08)
        corps = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / 0.55)
        souffle = BRUIT[:n] * np.exp(-t / 0.06) if n <= len(BRUIT) else 0
        return 0.75 * a * (corps + 0.35 * souffle) * np.minimum(1, t / 0.002)
    n = int(duree * SR); t = np.arange(n) / SR; x = t / duree
    bruit = np.random.default_rng(1000 + num).uniform(-1, 1, n)
    sombre = np.convolve(bruit, np.ones(48) / 48, mode='same') * 4.0
    clair = aigu(bruit) * 0.5
    fin = np.minimum(1, (n - np.arange(n)) / (0.004 * SR))
    if num == 37:                            # coup inverse : bruit clair qui enfle et s'arrete net sur le temps
        return 0.35 * a * clair * (x ** 3) * fin
    if num == 39:                            # montee : sinus de 180 a 1400 Hz, qui enfle
        f = 180 * (1400 / 180) ** x
        return 0.12 * a * np.sin(2 * np.pi * np.cumsum(f) / SR) * (0.2 + 0.8 * x ** 2) * fin
    if num == 40:                            # bruit montant : du sombre au clair, qui enfle
        return 0.3 * a * (sombre * (1 - x) + clair * x) * (0.15 + 0.85 * x ** 2) * fin
    if num == 41:                            # bruit descendant : du clair au sombre, qui s'eteint
        return 0.3 * a * (clair * (1 - x) + sombre * x) * (1 - x) ** 2 * np.minimum(1, t / 0.003) * fin
    return frappe(num, vel)

def rendre(chemin, tours=1):
    m = mido.MidiFile(chemin)
    ouvertes, notes, t = {}, [], 0.0
    gains = {}  # etape AK : canal -> [(date, gain)] des CC 7 et 11
    molettes, etendues, rpn = {}, {}, {}  # etape AM : canal -> [(date, valeur)] ; etendue ; RPN choisi (101, 100)
    accord = {}  # etape BH : touche -> hauteur MIDI exacte (MTS)
    for msg in m:  # temps en secondes (tempo du fichier)
        t += msg.time
        if msg.type == 'control_change' and msg.control in (7, 11):
            gains.setdefault(msg.channel + 1, []).append((t, msg.value / 127.0))
        if msg.type == 'control_change' and msg.control in (101, 100):
            rpn.setdefault(msg.channel, [127, 127])[0 if msg.control == 101 else 1] = msg.value
        if msg.type == 'control_change' and msg.control == 6 and rpn.get(msg.channel) == [0, 0]:
            etendues[msg.channel + 1] = max(1, msg.value)
        if msg.type == 'sysex' and len(msg.data) >= 6 and msg.data[0] == 0x7F and msg.data[2] == 0x08 and msg.data[3] == 0x02:
            octets = msg.data[6:]
            for i in range(0, min(len(octets), 4 * msg.data[5]) - 3, 4):
                k, xx, yy, zz = octets[i:i + 4]
                if (xx, yy, zz) != (127, 127, 127):
                    accord[k] = xx + ((yy << 7) | zz) / 16384.0
        if msg.type == 'pitchwheel':
            molettes.setdefault(msg.channel + 1, []).append((t, msg.pitch))  # mido : -8192 a 8191
        if msg.type == 'note_on' and msg.velocity > 0:
            ouvertes[(msg.channel, msg.note)] = (t, msg.velocity)
        elif msg.type in ('note_off', 'note_on'):
            k = (msg.channel, msg.note)
            if k in ouvertes:
                d, v = ouvertes.pop(k)
                notes.append((d, t, msg.channel + 1, msg.note, v))
    global NOIRE
    for piste in m.tracks:  # etape DB : le tempo du fichier (le premier), pour la croche pointee de l'echo
        for msg in piste:
            if msg.type == 'set_tempo':
                NOIRE = msg.tempo / 1.0e6
                break
        else:
            continue
        break
    cycle = max(n[1] for n in notes)
    notes = [(d + k * cycle, f + k * cycle, c, h, v) for k in range(tours) for d, f, c, h, v in notes]
    fin = max(n[1] for n in notes) + 1.0
    n = int(fin * SR) + SR
    # Etape AM : le facteur de frequence de chaque canal tourne, tenu entre deux messages, repete a chaque tour.
    facteurs = {}
    for c, liste in molettes.items():
        dates = np.array([int((d + k * cycle) * SR) for k in range(tours) for (d, p) in liste])
        valeurs = np.array([p for k in range(tours) for (d, p) in liste], dtype=float)
        ordre = np.argsort(dates, kind='stable')
        dates, valeurs = dates[ordre], valeurs[ordre]
        idx = np.searchsorted(dates, np.arange(n), side='right') - 1
        demi = np.where(idx >= 0, valeurs[np.maximum(idx, 0)], 0.0) / 8192.0 * etendues.get(c, 2)
        facteurs[c] = 2.0 ** (demi / 12.0)
    pistes = {}  # un tampon par canal : le gain des CC s'y applique
    for d, f, c, h, v in notes:
        fac = facteurs[c][int(d * SR):] if c in facteurs else None
        x = frappe(h, v) if c == 10 else fxson(h, v, f - d) if c == 8 else note(440.0 * 2 ** ((accord.get(h, h) - 69) / 12), f - d + 0.02, c, v, fac)
        i = int(d * SR)
        b = pistes.setdefault(c, np.zeros(n))
        b[i:i + len(x)] += x[:max(0, n - i)]
    sortie = np.zeros(n)
    for c, b in pistes.items():
        if c in gains:
            # Gain tenu entre deux messages, repete a chaque tour.
            dates = np.array([int((d + k * cycle) * SR) for k in range(tours) for (d, g) in gains[c]])
            valeurs = np.array([g for k in range(tours) for (d, g) in gains[c]])
            ordre = np.argsort(dates, kind='stable')
            dates, valeurs = dates[ordre], valeurs[ordre]
            idx = np.searchsorted(dates, np.arange(n), side='right') - 1
            pas = np.where(idx >= 0, valeurs[np.maximum(idx, 0)], 1.0)
            lisse = np.empty(n)
            a, y = 1.0 - np.exp(-1.0 / (0.003 * SR)), 1.0
            for i in range(n):  # passe-bas a un pole (3 ms) : pas de clic
                y += (pas[i] - y) * a
                lisse[i] = y
            b = b * lisse
        sortie += b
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
