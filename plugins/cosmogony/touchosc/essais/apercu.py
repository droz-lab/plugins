"""Dessine une page du plan, avec l'etat releve par tablette.lua : apercu.py plan.json etat.tsv <page : machine, kit...> sortie.png"""
import json, sys
from PIL import Image, ImageDraw, ImageFont
E = 2
doc = json.load(open(sys.argv[1])); etat = {}
for l in open(sys.argv[2], encoding='utf8').read().split('\n'):
    c = l.split('\t')
    if len(c) == 7: etat[c[0]] = c[1:]
W, H = doc['frame'][2:]
im = Image.new('RGB', (W * E, H * E), '#' + doc['couleur']); d = ImageDraw.Draw(im)
import os
P = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
police = lambda t: ImageFont.truetype(P, int(t * E * .92))
def mel(a, b, k): f = lambda h: [int(h[i:i + 2], 16) for i in (0, 2, 4)]; return tuple(int(x * k + y * (1 - k)) for x, y in zip(f(a), f(b)))
debords = []
def dessine(n, ox, oy):
    x, y, w, h = n['frame']; x += ox; y += oy; e = n['extra']; s = etat.get(n['nom'], [n['couleur'], '', 'true', '', '', ''])
    if s[2] == 'false': return
    r = [x * E, y * E, (x + w) * E - 1, (y + h) * E - 1]; t = n['type']; rayon = 5 * E
    if t in ('BOX', 'BUTTON'): d.rounded_rectangle(r, rayon, fill='#' + s[0])
    elif t == 'FADER':
        d.rounded_rectangle(r, rayon, fill=mel(s[0], '0E0F11', .22)); v = float(s[3] or 0)
        if v > 0:
            if e['orientation'][1] == 1: d.rounded_rectangle([r[0], r[1], r[0] + max(2, (r[2] - r[0]) * v), r[3]], rayon, fill=mel(s[0], '0E0F11', .62))
            else: d.rounded_rectangle([r[0], r[3] - max(2, (r[3] - r[1]) * v), r[2], r[3]], rayon, fill=mel(s[0], '0E0F11', .62))
    elif t == 'XY':
        d.rounded_rectangle(r, rayon, fill=mel(s[0], '0E0F11', .16), outline=mel(s[0], '0E0F11', .5), width=E)
        px, py = r[0] + (r[2] - r[0]) * float(s[3] or 0), r[3] - (r[3] - r[1]) * float(s[5] or 0)
        d.line([(r[0] + r[2]) / 2, r[1] + 4, (r[0] + r[2]) / 2, r[3] - 4], fill='#3A3F47'); d.line([r[0] + 4, (r[1] + r[3]) / 2, r[2] - 4, (r[1] + r[3]) / 2], fill='#3A3F47')
        d.line([px, r[1], px, r[3]], fill=mel(s[0], '0E0F11', .6)); d.line([r[0], py, r[2], py], fill=mel(s[0], '0E0F11', .6)); d.ellipse([px - 12 * E, py - 12 * E, px + 12 * E, py + 12 * E], fill='#' + s[0])
    elif t == 'LABEL':
        if e['background'][1]: d.rounded_rectangle(r, rayon, fill='#' + s[0])
        f = police(e['textSize'][1]); lignes = s[4].split('\\n'); ph = e['textSize'][1] * 1.15 * E
        y0 = (r[1] + r[3]) / 2 - ph * (len(lignes) - 1) / 2
        for k, u in enumerate(lignes):
            if not u: continue
            l = d.textlength(u, f)
            if l > w * E: debords.append((n['nom'], u, round(l / E), w))
            a = e['textAlignH'][1]; px = {1: r[0], 2: (r[0] + r[2]) / 2, 3: r[2]}[a]
            c = Image.new('L', (max(1, w * E), max(1, h * E)), 0)
            ImageDraw.Draw(c).text((px - r[0], y0 + k * ph - r[1]), u, 255, f, anchor={1: 'lm', 2: 'mm', 3: 'rm'}[a])
            im.paste(Image.new('RGB', c.size, '#' + (s[1] or 'FFFFFF')), (int(r[0]), int(r[1])), c)
    if t != 'PAGER':
        for q in n['enfants']: dessine(q, x, y)
pager = doc['enfants'][0]; pages = pager['enfants']; num = 1 + [p['nom'] for p in pages].index('page_' + sys.argv[3]); tw = W / len(pages)
for k, p in enumerate(pages):
    on = k == num - 1
    d.rectangle([k * tw * E, 0, (k + 1) * tw * E - 2, 44 * E - 2], fill='#' + (p['extra']['tabColorOn'] if on else p['extra']['tabColorOff'])[1])
    d.text(((k + .5) * tw * E, 22 * E), p['extra']['tabLabel'][1], '#FFFFFF' if on else '#9AA0A8', police(14), anchor='mm')
dessine(pages[num - 1], 0, 0)
for q in doc['enfants'][1:]: dessine(q, 0, 0)
im_ = im; im.save(sys.argv[4]); print('page', sys.argv[3], 'textes trop longs :', debords)
