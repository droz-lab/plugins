#!/usr/bin/env python3
"""Fabrique « Droz Live.tosc », l'interface TouchOSC de tous les VST de la serie du live.

    python generer.py [sortie.tosc] [--pages machine,kit] [--plan plan.json]

--pages ne garde que ces pages (live, pistes, machine, kit, orbiter, biocycles, oreille) : un petit fichier par VST. Le script et le
bandeau sont les memes dans tous les fichiers et chaque page porte ce qu'elle montre : une page copiee entre deux de ces fichiers garde
ses adresses. Avec --pages, la sortie est a donner : « Droz Live.tosc » reste celui de tous les VST.

Le fichier .tosc est un XML compresse (zlib). Chaque controle porte dans son « tag » ce qu'il fait ; la logique est dans
racine.lua. Le protocole est decrit en tete de ../src/Tablette.h. --plan ecrit aussi la liste des controles (tests)."""
import json, pathlib, re, sys, uuid, zlib
import xml.etree.ElementTree as ET

ICI = pathlib.Path(__file__).resolve().parent
L, H, ONGLETS, BANDE = 1200, 800, 44, 60 # le bandeau du bas reste sous tous les onglets
HP = H - ONGLETS - BANDE
FOND, PANNEAU, TOUCHE, TEXTE, GRIS = '0E0F11', '17191D', '2A2E34', 'FFFFFF', '9AA0A8'
ORANGE, CYAN, AMBRE, VIOLET, VERT, ROUGE = 'FF5C1F', '38C6D9', 'F2B33D', '9B7BFF', '35B59B', 'E0443E'
SCRIPT = 'function onValueChanged(cle)\n  if cle == "touch" or cle == "x" then root:notify(cle, self.name) end\nend\n'
SCRIPT_BOUTON = 'function onValueChanged(cle)\n  if cle == "touch" then root:notify(cle, self.name) end\nend\n'

SCRIPT_PAD = SCRIPT.replace('cle == "x"', 'cle == "x" or cle == "y"')

# La couleur d'un son (droz::reperes::son de la Drum Machine) en fond sombre ; la meme table est dans racine.lua
SOMBRES = ['5A2412', '1F3560', '34502A', '55502A', '5A2D42', '4A3424', '4A463C', '39424A']

compte, dans, rangs = 0, '', {}
def nom():
    """Un nom unique d'un fichier a l'autre : page + rang."""
    global compte
    compte += 1; rangs[dans] = rangs.get(dans, 0) + 1
    return f'{dans}{rangs[dans]}'

def noeud(type_, frame, couleur, nom_, extra=(), valeurs=(), enfants=()):
    return dict(type=type_, frame=[int(round(v)) for v in frame], couleur=couleur, nom=nom_, extra=dict(extra), valeurs=list(valeurs), enfants=list(enfants))

def tag(**k):
    return ';'.join(f'{a.rstrip("_")}={v}' for a, v in k.items() if v is not None)

class Page:
    def __init__(self, titre):
        self.titre, self.n = titre, []
    def label(self, x, y, w, h, texte='', taille=13, couleur=TEXTE, fond=None, aligne=2, **t):
        self.n.append(noeud('LABEL', (x, y, w, h), fond or PANNEAU, nom(),
                            {'background': ('b', int(fond is not None)), 'interactive': ('b', 0), 'outline': ('b', 0), 'font': ('i', 0), 'cornerRadius': ('f', 4),
                             'textAlignH': ('i', aligne), 'textAlignV': ('i', 2), 'textClip': ('b', 1), 'textColor': ('c', couleur),
                             'textLength': ('i', 0), 'textSize': ('i', taille), 'tag': ('s', tag(k='l', **t) if t else '')},
                            [('text', texte), ('touch', 'false')]))
    def panneau(self, x, y, w, h, titre=None):
        self.n.append(noeud('BOX', (x, y, w, h), PANNEAU, nom(), {'interactive': ('b', 0), 'outline': ('b', 0), 'cornerRadius': ('f', 6)}, [('touch', 'false')]))
        if titre:
            self.label(x + 8, y + 2, w - 16, 20, titre.upper(), 11, GRIS, aligne=1)
    def touche(self, x, y, w, h, texte, taille=14, c=ORANGE, encre=None, fond=None, etiq=None, **t):
        """Un bouton : la surface sensible, et par-dessus le texte qui porte la couleur (allume ou non)."""
        self.n.append(noeud('BUTTON', (x, y, w, h), fond or TOUCHE, nom(),
                            {'buttonType': ('i', 0), 'press': ('b', 1), 'release': ('b', 1), 'valuePosition': ('b', 0), 'outline': ('b', 0), 'cornerRadius': ('f', 4),
                             'tag': ('s', tag(k='b', **t)), 'script': ('s', SCRIPT_BOUTON)}, [('x', 0), ('touch', 'false')]))
        e = dict(etiq or {})
        if not e and ('lit' in t or t.get('do_') == 'garder'):
            e = {k: v for k, v in t.items() if k in ('lit', 'eq', 'ne', 'i', 'do_')}
            e.update(c=c, ec=encre)
        self.label(x + 1, y + 1, w - 2, h - 2, texte, taille, TEXTE, fond or TOUCHE, **e)
    def bascule(self, x, y, w, h, texte, p, c=ORANGE, encre=None, taille=14):
        self.touche(x, y, w, h, texte, taille, c, encre, a=p + '/bascule', lit=p)
    def fader(self, x, y, w, h, texte, p, c=ORANGE, etiq=None, a=None, i=None, valeur=True, actif=True, d=None):
        """Horizontal si plus large que haut : le nom a gauche, la valeur a droite, dans la barre."""
        horiz = w > h
        haut = 0 if horiz else 20
        self.n.append(noeud('FADER', (x, y + haut, w, h - 2 * haut), c, nom(),
                            {'bar': ('b', 1), 'barDisplay': ('i', 0), 'cursor': ('b', int(actif)), 'cursorDisplay': ('i', 0), 'grid': ('b', 0), 'gridColor': ('c', '000000'),
                             'gridSteps': ('i', 10), 'response': ('i', 0), 'responseFactor': ('i', 100), 'grabFocus': ('b', 1), 'interactive': ('b', int(actif)),
                             'orientation': ('i', 1 if horiz else 0), 'cornerRadius': ('f', 4), 'outline': ('b', 1), 'outlineStyle': ('i', 1),
                             'tag': ('s', tag(k='f', p=p, a=a, i=i, d=d)), 'script': ('s', SCRIPT if actif else '')}, [('x', 0), ('touch', 'false')]))
        if horiz:
            self.label(x + 8, y, w * (.62 if valeur else 1) - 8, h, texte, 13, aligne=1, **(etiq or {}))
            if valeur: self.label(x + w * .6, y, w * .4 - 8, h, '', 13, aligne=3, p=p, i=2)
        else:
            if valeur: self.label(x - 4, y, w + 8, 20, '', 11, GRIS, p=p, i=2)
            self.label(x - 4, y + h - 20, w + 8, 20, texte, 12, **(etiq or {}))
    def pad(self, x, y, w, h, texte, px, py, nx='', ny='', c=ORANGE, etiq=None, d='.5', res=None, sur=None, plus=None):
        """Deux macros sous un doigt : nx vers la droite, ny vers le haut. sur / plus : boutons autour du titre."""
        ex, ey = (etiq[1], etiq[2]) if etiq else ({}, {})
        b = 40 if sur else 0
        if sur: self.touche(x, y, b, 30, '◀', 13, **sur); self.touche(x + w - b, y, b, 30, '▶', 13, **plus)
        self.label(x + b, y, w - 2 * b, 30, texte, 14, **(etiq[0] if etiq else {}))
        self.n.append(noeud('XY', (x, y + 34, w, h - 34), c, nom(),
                            {'cursor': ('b', 1), 'cursorDisplay': ('i', 0), 'lines': ('b', 1), 'linesDisplay': ('i', 0), 'lockX': ('b', 0), 'lockY': ('b', 0), 'gridX': ('b', 1), 'gridY': ('b', 1),
                             'gridStepsX': ('i', 2), 'gridStepsY': ('i', 2), 'gridColor': ('c', '3A3F47'), 'response': ('i', 0), 'responseFactor': ('i', 100), 'grabFocus': ('b', 1), 'cornerRadius': ('f', 4),
                             'outline': ('b', 1), 'outlineStyle': ('i', 1), 'tag': ('s', tag(k='x', p=px, q=py, d=d, res=res)), 'script': ('s', SCRIPT_PAD)}, [('x', 0.5), ('y', 0.5), ('touch', 'false')]))
        self.label(x + 8, y + 38, w - 16, 18, ny and '↑ ' + ny, 11, GRIS, aligne=1, **ey)
        self.label(x + 8, y + h - 22, w - 16, 18, nx and nx + ' →', 11, GRIS, aligne=3, **ex)
    def menu(self, x, y, w, h, texte, p, moins=None, plus=None, val=None, ordre=None, taille=None):
        """- valeur + : tenir pour avancer. ordre : les choix du parametre dans l'ordre de l'ecran, quand il differe."""
        b = min(h + 6, 52, w * .24)
        self.touche(x, y, b, h, '−', 20, **(moins or dict(a=p, pas=-1, ord=ordre)))
        self.touche(x + w - b, y, b, h, '+', 20, **(plus or dict(a=p, pas=1, ord=ordre)))
        if texte:
            self.label(x + b, y, w - 2 * b, h * .42, texte, 11, GRIS)
            self.label(x + b, y + h * .38, w - 2 * b, h * .6, '', taille or (14 if w > 200 else 12), **(val or dict(p=p, i=2)))
        else:
            self.label(x + b, y, w - 2 * b, h, '', 14, **(val or dict(p=p, i=2)))
    def groupe(self, x, y, w, h, contenu, **t):
        """Un groupe visible selon une valeur ; contenu dessine avec sa propre origine."""
        g = Page(''); contenu(g)
        self.n.append(noeud('GROUP', (x, y, w, h), PANNEAU, nom(), {'background': ('b', 0), 'outline': ('b', 0), 'interactive': ('b', 1), 'tag': ('s', tag(k='g', **t))},
                            [('touch', 'false')], g.n))
    def memoires(self, x, y, w, h, m=None, cols=8):
        for n, r in enumerate(cases(x, y, w, h, cols, 16 // cols), 1):
            if m is None: t = dict(do_='scene', n=n)
            else: t = dict(a=m + 'cmd/memoire', v=n)
            self.touche(*r, str(n), 13 if w / cols > 70 else 11, etiq=dict(fn='scene', n=n, m=m), **t)
    def choix(self, x, y, w, h, f, nb, cols=None):
        for n, r in enumerate(cases(x, y, w, h, cols or nb, -(-nb // (cols or nb))), 1):
            self.touche(*r, str(n), 13, etiq=dict(fn='place', f=f, n=n), do_='choisir', f=f, n=n)
    def etat(self, x, y, w, h, f=None, s=None):
        self.label(x, y, w, h, '', 12, TEXTE, PANNEAU, fn='etat', f=f, s=s)

def cases(x, y, w, h, cols, lignes, e=6):
    cw, ch = (w - e * (cols - 1)) / cols, (h - e * (lignes - 1)) / lignes
    return [(x + c * (cw + e), y + l * (ch + e), cw, ch) for l in range(lignes) for c in range(cols)]

PARTIES = ['Libre', 'Intro', 'Couplet', 'Montée', 'Drop', 'Respir.', 'Pont', 'Outro']

# ---- 1. Live ---------------------------------------------------------------------------------------------------------
def live():
    p = Page('LIVE'); C = '/droz/cosmo/'
    p.touche(8, 8, 200, 130, 'DROP', 26, etiq=dict(fn='drop'), a=C + 'cmd/drop')
    p.touche(8, 144, 200, 40, 'Annuler le drop', a=C + 'cmd/annuler')
    for k, (t, i) in enumerate([('Montée', 'montee'), ('Respiration', 'respiration'), ('Intensité', 'intensite'), ('Tempo', 'tempo')]):
        p.menu(8, 192 + k * 60, 200, 54, t, C + i)
    x, w = 220, 732
    p.label(x, 8, 110, 34, 'SCÈNES', 12, GRIS, aligne=1)
    p.touche(x + 116, 8, 50, 34, '◀', do_='galaxie', n=-1)
    p.label(x + 170, 8, 240, 34, '', 14, TEXTE, PANNEAU, fn='galaxie')
    p.touche(x + 414, 8, 50, 34, '▶', do_='galaxie', n=1)
    p.touche(x + 512, 8, 220, 34, 'Garder dans une case', 13, do_='garder')
    p.memoires(x, 48, w, 170)
    p.label(x, 220, w, 18, 'PARTIES', 11, GRIS, aligne=1)
    for n, (r, t) in enumerate(zip(cases(x, 238, w, 54, 8, 1), PARTIES)):
        p.touche(*r, t, 13, etiq=dict(fn='partie', n=n), a='/cosmo/partie', v=n)
    p.label(x, 294, w, 18, "GRILLES D'ACCORDS", 11, GRIS, aligne=1)
    for n, r in enumerate(cases(x, 312, w, 54, 8, 1), 1):
        p.touche(*r, str(n), 16, etiq=dict(fn='grille', n=n), a='/cosmo/grille', v=n)
    for r, (t, a) in zip(cases(x, 374, w, 58, 4, 1), [('Varier', 'varier'), ('Développer', 'developper'), ('Contraster', 'contraster'), ('Dépouiller', 'depouiller')]):
        p.touche(*r, t, 15, fond='17424A', a=C + 'cmd/' + a)
    x = 966
    p.etat(x, 8, 226, 34)
    for k, (t, i) in enumerate([('Tonalité', 'tonique'), ('Mode', 'mode'), ('Transposition', 'transposition'), ('Tombe à la', 'quantification')]):
        p.menu(x, 50 + k * 62, 226, 56, t, C + i)
    p.bascule(x, 298, 226, 60, 'Préparer la suite', C + 'preparer', taille=14)
    a, b = cases(x, 366, 226, 66, 2, 1)
    p.touche(*a, 'Annuler', 14, a=C + 'cmd/note', v=240); p.touche(*b, 'Rétablir', 14, a=C + 'cmd/note', v=241)
    y, h = 440, HP - 448
    for r, (t, i, j, ni, nj, c) in zip(cases(8, y, 640, h, 4, 1, 8), [('Jeu', 'densite', 'complexite', 'Densité', 'Complexité', ORANGE), ('Lumière', 'registre', 'brillance', 'Registre', 'Brillance', AMBRE),
                                       ('Tension', 'mouvement', 'dissonance', 'Mouvement', 'Dissonance', VIOLET), ('Batterie', 'batt_ks', 'batt_hats', 'Kick/Snare', 'Hats', CYAN)]):
        p.pad(*r, t, C + i, C + j, ni, nj, c)
    p.panneau(656, y, 366, h, 'Bus')
    for n, (r, t) in enumerate(zip(cases(662, y + 22, 354, h - 28, 8, 1, 5), ['K/S', 'Basse', 'Hats', 'Percs', 'Pads', 'Acc.', 'Leads', 'FX']), 1):
        x, yy, w, hh = r
        p.fader(x, yy - 18, w, hh - 20, t, f'/cosmo/etat/bus/{n}', c=CYAN, a=f'/cosmo/bus/{n}', valeur=False)
        p.touche(x, yy + hh - 34, w, 34, 'Verrou', 11, do_='bascule', a=f'/cosmo/verrou/{n}', lit=f'/cosmo/etat/verrou/{n}')
    p.panneau(1030, y, 162, h, 'Effets')
    for n, (r, t) in enumerate(zip(cases(1036, y + 22, 150, h - 28, 2, 4, 5), ['Freeze', '1/2', 'x2', '- Kick/Sn', '- Hats', '- Percs', 'FX 7', 'FX 8']), 1):
        p.bascule(*r, t, C + f'effet{n}', c=VIOLET, taille=12)
    return p

# ---- 2. Pistes -------------------------------------------------------------------------------------------------------
def pistes():
    p = Page('PISTES')
    p.label(8, 8, 700, 30, 'TOUS LES GÉNÉRATEURS OUVERTS', 12, GRIS, aligne=1); p.etat(966, 8, 226, 34)
    for n, (x, y, w, h) in enumerate([r for c in range(2) for r in cases(8 + c * 596, 50, 588, HP - 58, 1, 8)], 1):
        p.label(x, y, 236, h, '', 16, TEXTE, PANNEAU, fn='piste', n=n)
        def boutons(g):
            for r, (t, a, i, c) in zip(cases(0, 0, w - 242, h, 4, 1), [('Muet', 'coupe', 4, ROUGE), ('Solo', 'solo', 5, AMBRE), ('Figer', 'fige', 6, CYAN), ('Regénérer', 'regenerer', None, VERT)]):
                if i: g.touche(*r, t, 14, c, do_='bascule', a=f'/droz/piste/{n}/{a}', lit=f'/droz/piste/{n}', i=i)
                else: g.touche(*r, t, 13, a=f'/droz/piste/{n}/{a}')
        p.groupe(x + 242, y, w - 242, h, boutons, p=f'/droz/piste/{n}', dans=1)
    return p

# ---- 3. Drum Machine : la page Live ----------------------------------------------------------------------------------
def machine():
    """Memes macros et memes pads que la page Live du plugin (Live.h) : changer ici change la-bas, et l'inverse."""
    p = Page('DRUM MACHINE'); D, S = '/droz/{dm}/', '/droz/{ds}/'; note = D + 'cmd/note'
    p.choix(8, 8, 120, 46, 'dm', 2)
    p.menu(134, 8, 270, 46, 'Kit', None, dict(a=note, v=100), dict(a=note, v=101), dict(p=D + 'etiquette/128'))
    p.menu(410, 8, 210, 46, 'Rythme', None, dict(a=S + 'cmd/note', v=100), dict(a=S + 'cmd/note', v=101), dict(p=S + 'etiquette/12'))
    p.menu(626, 8, 240, 46, 'Style', S + 'style')
    p.bascule(872, 8, 74, 46, 'Pattern', D + 'seq_actif', taille=12); p.bascule(952, 8, 74, 46, 'Sons', D + 'son_actif', taille=12)
    p.etat(1032, 8, 160, 46, 'dm', s=1)
    x, w = 8, 196
    p.touche(x, 62, w, 72, 'DROP', 24, etiq=dict(fn='drop', m=S), a=S + 'cmd/drop')
    p.touche(x, 140, w, 30, 'Annuler le drop', 13, a=S + 'cmd/annuler')
    p.menu(x, 176, w, 42, 'Montée', S + 'drop_montee')
    a, b = cases(x, 224, w, 64, 2, 1)
    p.touche(*a, 'FILL\n(tenir)', 14, fond='3A2C66', a=note, v=230, rel=231); p.touche(*b, 'ROLL\n(tenir)', 14, fond='5A4312', a=note, v=232, rel=233)
    a, b = cases(x, 294, w, 54, 2, 1)
    p.bascule(*a, 'FREEZE', S + 'freeze', c=CYAN, encre='0E0F11'); p.touche(*b, 'BUILD', 14, etiq=dict(fn='choix_live', n=4, v=1), a=note, v=249)
    p.menu(x, 354, w, 42, 'Longueur du freeze', S + 'freeze_longueur', ordre='4.5.6.0.1.2.3') # de ½ temps a 4 mesures
    p.menu(x, 402, w, 42, 'Chemin', None, dict(a=note, v=254), dict(a=note, v=255), dict(fn='chemin'), taille=11)
    p.menu(x, 450, w, 42, 'Étape', None, dict(a=note, v=250), dict(a=note, v=251), dict(fn='etape'), taille=11)
    a, b = cases(x, 498, w, 34, 2, 1)
    p.touche(*a, 'Neutre', 13, a=note, v=238); p.touche(*b, 'Ressort', 13, etiq=dict(fn='choix_live', n=1, v=1), a=note, v=239)
    for n, r in enumerate(cases(212, 62, 980, 226, 4, 1, 8), 1):
        p.pad(*r, '', D + '{X%d}' % n, D + '{Y%d}' % n, etiq=(dict(fn='pad', n=n, ax=1), dict(fn='pad', n=n, ax=2), dict(fn='pad', n=n, ax=3)), d='macro', res=1,
              sur=dict(a=note, v=215 + n), plus=dict(a=note, v=219 + n))
    for n, (x, y, w, h) in enumerate(cases(212, 294, 980, 184, 8, 1, 8), 1):
        p.touche(x, y, 28, 30, '◀', 12, a=note, v=199 + n); p.touche(x + w - 28, y, 28, 30, '▶', 12, a=note, v=207 + n)
        p.label(x + 28, y, w - 56, 30, '', 11, fn='macro', n=n)
        p.fader(x, y + 14, w, h - 14, '', D + '{L%d}' % n, d='macro', valeur=False, etiq=dict(p=D + '{L%d}' % n, i=2))
    for n, (r, t) in enumerate(zip(cases(212, 484, 222, 48, 3, 1), ['Tout', 'Pattern', 'Sons'])): p.touche(*r, t, 13, etiq=dict(fn='choix_live', n=2, v=n), a=note, v=240 + n)
    for r, (t, v) in zip(cases(442, 484, 750, 48, 5, 1), [('Varier', 236), ('Développer', 246), ('Contraster', 247), ('Dépouiller', 248), ('Avant', 237)]):
        p.touche(*r, t, 15, fond=None if v == 237 else '17424A', a=note, v=v)
    p.panneau(8, 538, 552, 150, 'Mémoires')
    p.touche(432, 541, 120, 24, 'Garder', 12, a=S + 'cmd/garder')
    p.memoires(16, 570, 536, 112, S)
    p.panneau(568, 538, 624, 150, 'Pistes : toucher pour couper')
    for r, (t, v, c) in zip(cases(810, 541, 374, 24, 4, 1), [('Kick', 234, 0), ('Snares', 252, 1), ('Hats', 235, 2), ('Percus', 253, 4)]):
        p.touche(*r, t, 12, fond=SOMBRES[c], a=note, v=v)
    for s, r in enumerate(cases(576, 570, 608, 112, 8, 2), 1):
        p.touche(*r, '', 10, etiq=dict(fn='coupe', n=s), a=D + 'p{s%d}_coupe/bascule' % s)
    return p

# ---- 4. Kit : le melange et le son d'une piste -----------------------------------------------------------------------
def kit():
    p = Page('KIT'); D = '/droz/{dm}/'; cmd = D + 'cmd/'
    p.choix(8, 8, 120, 46, 'dm', 2)
    p.menu(134, 8, 300, 46, 'Kit', None, dict(a=cmd + 'note', v=100), dict(a=cmd + 'note', v=101), dict(p=D + 'etiquette/128'))
    p.touche(440, 8, 130, 46, 'Varier les sons', 13, fond='17424A', a=cmd + 'varier'); p.touche(576, 8, 90, 46, 'Revenir', 13, a=cmd + 'revenir')
    p.fader(672, 8, 288, 46, 'Volume', D + 'volume'); p.etat(966, 8, 226, 46, 'dm')
    for s, (x, y, w, h) in enumerate(cases(8, 62, 1184, 356, 8, 2, 8), 1):
        p.panneau(x, y, w, h); q = D + 'p{s%d}_' % s
        p.touche(x + 4, y + 4, w - 8, 36, '', 13, etiq=dict(fn='kit', n=s), do_='piste', n=s)
        p.fader(x + 10, y + 44, 62, h - 48, '', q + 'niveau')
        for r, (t, a) in zip(cases(x + 82, y + 46, w - 88, h - 52, 1, 3), [('M', 'coupe'), ('S', 'solo'), ('►', None)]):
            if a: p.bascule(*r, t, q + a, c=ROUGE if a == 'coupe' else AMBRE)
            else: p.touche(*r, t, 16, a=cmd + 'note', v=170, plus='s%d' % s)
    y, h = 426, HP - 434
    p.panneau(8, y, 660, h)
    p.label(16, y + 6, 150, 38, '', 16, aligne=1, p=D + 'etiquette/{n0}')
    p.menu(170, y + 6, 320, 38, None, None, dict(a=cmd + 'note', v=130, plus='t'), dict(a=cmd + 'note', v=150, plus='t'), dict(p=D + 'etiquette/{n16}'))
    p.touche(496, y + 6, 78, 38, 'Écouter', 12, a=cmd + 'note', v=170, plus='t'); p.touche(580, y + 6, 80, 38, 'Varier', 14, fond='17424A', a=cmd + 'note', v=110, plus='t')
    r = cases(16, y + 50, 644, h - 58, 3, 3)
    for m in range(6): p.fader(*r[m], '', D + 'p{t}_{c%d}' % (m + 1), etiq=dict(p=D + 'etiquette/{m%d}' % m, apres=1))
    for k, (t, i, c) in enumerate([('Panoramique', 'pan', CYAN), ('Délai', 'delai', VIOLET), ('Réverb', 'reverb', VIOLET)]): p.fader(*r[6 + k], t, D + 'p{t}_' + i, c=c, d=.5 if i == 'pan' else None)
    p.panneau(676, y, 516, h, 'Tout le kit')
    K = [('Filtre', 'kit_filtre'), ('Disto', 'kit_disto'), ('Punch', 'kit_punch'), ('Clipper', 'kit_clipper'), ('Grave', 'kit_grave'), ('Court', 'kit_court'), ('Loin', 'kit_loin'), ('Largeur', 'kit_largeur')]
    for q, (t, i) in zip(cases(684, y + 26, 500, h - 34, 2, 4), K): p.fader(*q, t, D + i, d=.5 if i in ('kit_filtre', 'kit_punch', 'kit_grave', 'kit_largeur') else 0)
    return p

# ---- 5. Orbiter ------------------------------------------------------------------------------------------------------
def orbiter():
    p = Page('ORBITER'); D = '/droz/{orb}/'; cmd = D + 'cmd/'
    p.choix(8, 8, 1184, 50, 'orb', 12)
    r = cases(8, 66, 950, 54, 4, 1)
    p.menu(*r[0], 'Rôle', D + 'role'); p.menu(*r[1], 'Style', D + 'style')
    p.menu(*r[2], 'Jeu', None, dict(a=cmd + 'note', v=100), dict(a=cmd + 'note', v=101), dict(p=D + 'etiquette/0'))
    p.menu(*r[3], 'Idée', None, dict(a=cmd + 'note', v=102), dict(a=cmd + 'note', v=103), dict(p=D + 'etiquette/1'))
    p.etat(966, 66, 226, 54, 'orb')
    for q, (t, i, j, ni, nj, c, d) in zip(cases(8, 128, 880, 316, 3, 1, 8), [('Intensité', 'vie', 'energie_decalage', 'Vie', 'Énergie', ORANGE, None), ('Ornement', 'vie_silences', 'vie_ornements', 'Silences', 'Ornements', CYAN, None),
                                               ('Relief', 'phrase_dose', 'force_globale', 'Dose de phrase', 'Force', AMBRE, None)]):
        p.pad(*q, t, D + i, D + j, ni, nj, c, d=d)
    x, w = 896, 296
    p.touche(x, 128, w, 80, 'Varier', 22, fond='17424A', a=cmd + 'varier')
    p.bascule(x, 214, 145, 70, 'FREEZE', D + 'freeze', c=CYAN, encre='0E0F11', taille=16); p.menu(x + 151, 214, 145, 70, 'Longueur', D + 'freeze_longueur')
    for z, (t, a) in zip(cases(x, 290, w, 154, 2, 2), [('Octave −', 'octave_bas'), ('Octave +', 'octave_haut'), ('Muter', 'muter'), ('Garder', 'garder')]): p.touche(*z, t, 15, a=cmd + a)
    p.panneau(8, 452, 1184, HP - 460, 'Mémoires'); p.memoires(16, 476, 1168, HP - 492, D)
    return p

# ---- 6. Biocycles ----------------------------------------------------------------------------------------------------
def biocycles():
    p = Page('BIOCYCLES'); D = '/droz/{bio}/'; cmd = D + 'cmd/'
    p.choix(8, 8, 620, 50, 'bio', 8)
    p.menu(634, 8, 324, 50, 'Ensemble', None, dict(a=cmd + 'note', v=100), dict(a=cmd + 'note', v=101), dict(p=D + 'etiquette/8'))
    p.etat(966, 8, 226, 50, 'bio')
    p.panneau(8, 66, 588, 386, 'Les huit courbes')
    for n, (x, y, w, h) in enumerate(cases(16, 90, 572, 354, 1, 8, 5), 1):
        o = D + f'o{n}_'
        p.label(x, y, 150, h, '', 13, TEXTE, PANNEAU, aligne=1, p=D + f'etiquette/{n - 1}', def_=f'Courbe {n}')
        p.fader(x + 154, y, 94, h, '', D + f'sortie_{n}', c=AMBRE, valeur=False, actif=False)
        p.fader(x + 254, y, 156, h, 'Max', o + 'max', c=ORANGE)
        p.bascule(x + w - 156, y, 48, h, 'M', o + 'mute', c=ROUGE); p.bascule(x + w - 102, y, 48, h, 'S', o + 'solo', c=AMBRE); p.bascule(x + w - 48, y, 48, h, 'Évo', o + 'evolution', c=CYAN, taille=12)
    a, b = cases(604, 66, 588, 326, 2, 1, 8)
    p.pad(*a, 'Écosystème', D + 'eco_densite', D + 'eco_vie', 'Densité', 'Vie', VERT, d=None); p.pad(*b, 'Évolution', D + 'p_varier', D + 'intensite', 'Varier', 'Intensité', CYAN, d=None)
    r = cases(604, 398, 588, 54, 3, 1)
    p.menu(*r[0], 'Milieu', D + 'eco_type'); p.menu(*r[1], 'Cycle', D + 'eco_cycle'); p.menu(*r[2], 'Partie', D + 'partie')
    y, h = 460, HP - 468
    p.panneau(8, y, 1000, h, 'Mémoires'); p.memoires(16, y + 24, 984, h - 32, D)
    p.touche(1016, y, 176, h / 2 - 3, 'Varier', 20, fond='17424A', a=cmd + 'varier'); p.touche(1016, y + h / 2 + 3, 176, h / 2 - 3, 'Garder', 16, a=cmd + 'garder')
    return p

# ---- 7. Oreille ------------------------------------------------------------------------------------------------------
def oreille():
    p = Page('OREILLE')
    p.label(8, 8, 700, 30, "CE QUE COSMOGONY ENTEND DES MUSICIENS", 12, GRIS, aligne=1); p.etat(966, 8, 226, 34)
    for n, (x, y, w, h) in enumerate(cases(8, 50, 784, HP - 58, 1, 6), 1):
        D = f'/droz/ore{n}/'
        p.panneau(x, y, w, h)
        p.label(x + 6, y + 6, 300, h - 12, '', 16, TEXTE, PANNEAU, fn='musicien', n=n)
        def reglages(g):
            g.fader(0, 0, 240, h / 2 - 9, 'Énergie', f'/droz/musicien/{n}', c=AMBRE, i=3, valeur=False, actif=False)
            g.fader(0, h / 2 - 3, 240, h / 2 - 9, 'Seuil', D + 'seuil', c=VERT)
            g.bascule(248, 0, w - 568, h / 2 - 9, 'Écoute', D + 'ecoute', c=VERT); g.menu(248, h / 2 - 3, w - 568, h / 2 - 9, 'Jeu', D + 'jeu')
        p.groupe(x + 314, y + 6, w - 320, h - 12, reglages, p=f'/droz/ore{n}/nom', i=3, dans=1)
    p.panneau(800, 50, 392, HP - 140, 'Propositions')
    for n, ((x, y, w, h), t) in enumerate(zip(cases(808, 74, 376, HP - 172, 1, 3, 10), ['Tonalité entendue', 'Densité', 'Énergie']), 1):
        p.label(x, y, w, 24, t, 13, GRIS, aligne=1); p.label(x, y + 26, w, h - 80, '', 22, TEXTE, PANNEAU, fn='proposition', n=n)
        a, b = cases(x, y + h - 48, w, 48, 2, 1); p.touche(*a, 'Appliquer', 16, fond='17352C', a='/droz/cosmo/cmd/note', v=219 + n); p.touche(*b, 'Ignorer', 14, a='/droz/cosmo/cmd/note', v=229 + n)
    p.bascule(800, HP - 82, 392, 74, 'Les musiciens agissent sur le mix', '/droz/cosmo/mix_musiciens', c=VERT, taille=16)
    return p

# ---- Le bandeau : sous tous les onglets ------------------------------------------------------------------------------
def bandeau():
    """Le looper, et rien d'autre (Zomban, 28/12) : une seule ligne."""
    p = Page(''); E = '/droz/looper/'; y, h = 6, BANDE - 12
    p.touche(6, y, 96, h, 'REC', 20, etiq=dict(fn='rec'), do_='bascule', a=E + 'rec', lit='/droz/live/looper')
    p.menu(108, y, 146, h, 'Boucle', None, dict(a=E + 'longueur', v=-1), dict(a=E + 'longueur', v=1), dict(fn='longueur'))
    p.touche(260, y, 74, h, '↶ prise', 12, a=E + 'annuler'); p.touche(340, y, 74, h, 'Vider\n(tenir)', 11, a=E + 'vider', tenir=1)
    for n, (x, _, w, _) in enumerate(cases(422, y, 772, h, 6, 1, 6), 1):
        p.touche(x, y, w - 34, h - 10, '', 11, etiq=dict(fn='prise', n=n), a=E + f'prise/{n}/muet')
        p.fader(x, y + h - 8, w - 34, 8, '', f'/droz/live/prise/{n}/avance', c=ROUGE, valeur=False, actif=False)
        p.touche(x + w - 32, y, 32, h, '✕', 13, a=E + f'prise/{n}/effacer')
    return p

# ---- Ecriture --------------------------------------------------------------------------------------------------------
def rgba(h): return [round(int(h[k:k + 2], 16) / 255, 4) for k in (0, 2, 4)] + [1]

def ecrire(n, parent):
    e = ET.SubElement(parent, 'node', ID=str(uuid.uuid5(uuid.NAMESPACE_URL, 'droz-live/' + n['nom'])), type=n['type'])
    props = {'background': ('b', 1), 'color': ('c', n['couleur']), 'cornerRadius': ('f', 1), 'frame': ('r', n['frame']), 'grabFocus': ('b', 0), 'interactive': ('b', 1), 'locked': ('b', 0),
             'name': ('s', n['nom']), 'orientation': ('i', 0), 'outline': ('b', 0), 'outlineStyle': ('i', 1), 'pointerPriority': ('i', 0), 'shape': ('i', 1), 'visible': ('b', 1)}
    props.update(n['extra'])
    pe = ET.SubElement(e, 'properties')
    for cle in sorted(props):
        t, v = props[cle]
        if t == 's' and v == '' and cle in ('tag', 'script'): continue
        q = ET.SubElement(pe, 'property', type=t); ET.SubElement(q, 'key').text = cle; w = ET.SubElement(q, 'value')
        if t == 'r':
            for k, a in zip('xywh', v): ET.SubElement(w, k).text = str(a)
        elif t == 'c':
            for k, a in zip('rgba', rgba(v)): ET.SubElement(w, k).text = str(a)
        else: w.text = str(v)
    ve = ET.SubElement(e, 'values')
    for cle, v in n['valeurs']:
        w = ET.SubElement(ve, 'value')
        for k, a in (('key', cle), ('locked', 0), ('lockedDefaultCurrent', 0), ('default', v), ('defaultPull', 0)): ET.SubElement(w, k).text = str(a)
    if n['type'] not in ('GROUP', 'BOX'): ET.SubElement(e, 'messages')
    if n['enfants'] or n['type'] in ('GROUP', 'PAGER'):
        c = ET.SubElement(e, 'children')
        for q in n['enfants']: ecrire(q, c)

def tables_live():
    """Les macros et les pads de la page Live de la Drum Machine, dans l'ordre de Live.h : la tablette n'en recoit que le rang."""
    h = (ICI / '../../drum-machine/src/Live.h').read_text('utf8')
    macros = re.findall(r'^    \{ "(\w+)", "([^"]+)", ".*?", (true|false),', h, re.M)
    bloc = h[h.index('padsLive[] = {'):]; bloc = bloc[:bloc.index('};')]
    pads = re.findall(r'\{ "([^"]+)", (?:"(\w+)", "(\w+)"|nullptr, nullptr) \}', bloc)
    ids = [m[0] for m in macros]
    table = h[h.index('macros[] = {'):]; table = table[:table.index('\n};')]
    assert len(macros) == len(re.findall(r'^    \{ "', table, re.M)) and len(pads) == bloc.count('{') - 1 and all(not x or (x in ids and y in ids) for _, x, y in pads), 'Live.h a change : revoir tables_live'
    lua = lambda l: '{ ' + ', '.join('{ ' + ', '.join(v if v in ('true', 'false') else f'"{v}"' for v in x) + ' }' for x in l) + ' }'
    f = (ICI / '../../drum-machine/src/Fusion.cpp').read_text('utf8'); f = f[f.index(' chemins['):]; f = f[:f.index('\n};')]
    chemins = [(n, re.findall(r'\{ "([^"]+)", e', x)) for n, x in re.findall(r'^    \{ "([^"]+)", \{(.*?)\} \},?$', f, re.M | re.S)] # Build : chaque chemin et ses etapes
    assert len(chemins) == 5 and all(len(e) == 5 for _, e in chemins), 'Fusion.cpp a change : revoir les chemins de Build'
    return f'local MACROS = {lua(macros)}\nlocal PADS = {lua(pads)}\nlocal CHEMINS = {lua([[n, *e] for n, e in chemins])}'

# Chaque page : ses places (ce que Cosmogony doit envoyer quand elle est a l'ecran)
PAGES = {'live': (live, 'cosmo'), 'pistes': (pistes, 'cosmo'), 'machine': (machine, 'cosmo,{dm},{ds}'), 'kit': (kit, 'cosmo,{dm}'), 'orbiter': (orbiter, 'cosmo,{orb}'),
         'biocycles': (biocycles, 'cosmo,{bio}'), 'oreille': (oreille, 'cosmo,' + ','.join(f'ore{n}' for n in range(1, 7)))}

def document(voulues):
    global dans
    pages = []
    for k in voulues:
        dans = k + '_'; p = PAGES[k][0]()
        pages.append(noeud('GROUP', (0, ONGLETS, L, HP), FOND, 'page_' + k, {'tag': ('s', tag(k='p', vue=PAGES[k][1])), 'tabLabel': ('s', p.titre), 'tabColorOff': ('c', '1B1D21'), 'tabColorOn': ('c', ORANGE if len(voulues) > 1 else '1B1D21'), 'textColorOff': ('c', GRIS), 'textColorOn': ('c', TEXTE),
                           'interactive': ('b', 1)}, [('touch', 'false')], p.n))
    pager = noeud('PAGER', (0, 0, L, H - BANDE), FOND, 'pages', {'tabLabels': ('b', 1), 'tabbar': ('b', 1), 'tabbarDoubleTap': ('b', 0), 'tabbarSize': ('i', ONGLETS), 'textSizeOff': ('i', 14), 'textSizeOn': ('i', 14)},
                  [('page', 0), ('touch', 'false')], pages)
    dans = 'bandeau_'
    bas = noeud('GROUP', (0, H - BANDE, L, BANDE), '1E2126', 'bandeau', {'interactive': ('b', 1), 'cornerRadius': ('f', 0)}, [('touch', 'false')], bandeau().n)
    logique = (ICI / 'racine.lua').read_text('utf8').replace('--@LIVE@', tables_live())
    return noeud('GROUP', (0, 0, L, H), FOND, 'Droz Live', {'script': ('s', logique)}, [('touch', 'false')], [pager, bas])

if __name__ == '__main__':
    args = sys.argv[1:]
    plan = args.pop(args.index('--plan') + 1) if '--plan' in args else None
    voulues = args.pop(args.index('--pages') + 1).split(',') if '--pages' in args else list(PAGES)
    args = [a for a in args if a not in ('--plan', '--pages')]
    if voulues != list(PAGES) and not args: sys.exit('--pages : donner aussi le fichier de sortie')
    doc = document(voulues)
    racine = ET.Element('lexml', version='6'); ecrire(doc, racine)
    xml = b'<?xml version="1.0" encoding="UTF-8"?>\n' + ET.tostring(racine, encoding='utf-8')
    sortie = pathlib.Path(args[0]) if args else ICI / 'Droz Live.tosc'
    sortie.write_bytes(zlib.compress(xml, 9))
    if plan: pathlib.Path(plan).write_text(json.dumps(doc, ensure_ascii=False), 'utf8')
    print(f'{sortie} : {compte} controles, {len(xml) // 1024} Ko de XML, {sortie.stat().st_size // 1024} Ko')
