#!/usr/bin/env python3
"""Fabrique « Droz Live.tosc », l'interface TouchOSC de tous les VST de la serie du live.

    python generer.py [sortie.tosc] [--plan plan.json]

Le fichier .tosc est un XML compresse (zlib). Chaque controle porte dans son « tag » ce qu'il fait ; la logique est dans
racine.lua. Le protocole est decrit en tete de ../src/Tablette.h. --plan ecrit aussi la liste des controles (tests)."""
import json, pathlib, sys, uuid, zlib
import xml.etree.ElementTree as ET

ICI = pathlib.Path(__file__).resolve().parent
L, H, ONGLETS = 1200, 800, 44
HP = H - ONGLETS
FOND, PANNEAU, TOUCHE, TEXTE, GRIS = '0E0F11', '17191D', '2A2E34', 'FFFFFF', '9AA0A8'
ORANGE, CYAN, AMBRE, VIOLET, VERT, ROUGE = 'FF5C1F', '38C6D9', 'F2B33D', '9B7BFF', '35B59B', 'E0443E'
SCRIPT = 'function onValueChanged(cle)\n  if cle == "touch" or cle == "x" then root:notify(cle, self.name) end\nend\n'
SCRIPT_BOUTON = 'function onValueChanged(cle)\n  if cle == "touch" then root:notify(cle, self.name) end\nend\n'

compte = 0
def nom():
    global compte
    compte += 1
    return f'k{compte}'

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
    def menu(self, x, y, w, h, texte, p, moins=None, plus=None, val=None):
        """- valeur + : tenir pour avancer."""
        b = min(h + 6, 52, w * .24)
        self.touche(x, y, b, h, '−', 20, **(moins or dict(a=p, pas=-1)))
        self.touche(x + w - b, y, b, h, '+', 20, **(plus or dict(a=p, pas=1)))
        if texte:
            self.label(x + b, y, w - 2 * b, h * .42, texte, 11, GRIS)
            self.label(x + b, y + h * .38, w - 2 * b, h * .6, '', 14 if w > 200 else 12, **(val or dict(p=p, i=2)))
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
    def etat(self, x, y, w, h, f=None):
        self.label(x, y, w, h, '', 12, TEXTE, PANNEAU, fn='etat', f=f)

def cases(x, y, w, h, cols, lignes, e=6):
    cw, ch = (w - e * (cols - 1)) / cols, (h - e * (lignes - 1)) / lignes
    return [(x + c * (cw + e), y + l * (ch + e), cw, ch) for l in range(lignes) for c in range(cols)]

# ---- 1. Live ---------------------------------------------------------------------------------------------------------
def live():
    p = Page('LIVE'); C = '/droz/cosmo/'
    p.touche(8, 8, 200, 168, 'DROP', 26, etiq=dict(fn='drop'), a=C + 'cmd/drop')
    p.touche(8, 182, 200, 40, 'Annuler le drop', a=C + 'cmd/annuler')
    for k, (t, i) in enumerate([('Montée', 'montee'), ('Respiration', 'respiration'), ('Intensité', 'intensite')]):
        p.menu(8, 230 + k * 52, 200, 46, t, C + i)
    p.menu(8, 390, 200, 46, 'Tempo', C + 'tempo')
    p.bascule(8, 442, 97, 38, 'Tempo piloté', C + 'tempo_pilote', taille=12)
    p.label(111, 442, 97, 38, '', 13, TEXTE, PANNEAU, fn='mesure')
    p.fader(222, 8, 84, 472, 'ÉNERGIE', C + 'energie')
    x, w = 320, 632
    p.label(x, 8, 110, 34, 'SCÈNES', 12, GRIS, aligne=1)
    p.touche(x + 116, 8, 40, 34, '◀', do_='galaxie', n=-1)
    p.label(x + 160, 8, 196, 34, '', 14, TEXTE, PANNEAU, fn='galaxie')
    p.touche(x + 360, 8, 40, 34, '▶', do_='galaxie', n=1)
    p.touche(x + 412, 8, 220, 34, 'Garder dans une case', 13, do_='garder')
    p.memoires(x, 48, w, 148)
    p.label(x, 200, w, 18, 'PARTIES', 11, GRIS, aligne=1)
    for n, (r, t) in enumerate(zip(cases(x, 218, w, 52, 8, 1), ['Libre', 'Intro', 'Couplet', 'Montée', 'Drop', 'Respir.', 'Pont', 'Outro'])):
        p.touche(*r, t, 13, etiq=dict(fn='partie', n=n), a='/cosmo/partie', v=n)
    p.label(x, 274, w, 18, "GRILLES D'ACCORDS", 11, GRIS, aligne=1)
    for n, r in enumerate(cases(x, 292, w, 52, 8, 1), 1):
        p.touche(*r, str(n), 16, etiq=dict(fn='grille', n=n), a='/cosmo/grille', v=n)
    p.label(x, 348, w, 18, 'DÉVELOPPER', 11, GRIS, aligne=1)
    for r, (t, a) in zip(cases(x, 366, w, 54, 4, 1), [('Varier', 'varier'), ('Développer', 'developper'), ('Contraster', 'contraster'), ('Dépouiller', 'depouiller')]):
        p.touche(*r, t, 15, fond='17424A', a=C + 'cmd/' + a)
    r = cases(x, 426, w, 54, 5, 1)
    p.touche(*r[0], 'Annuler', 13, a=C + 'cmd/note', v=240)
    p.touche(*r[1], 'Rétablir', 13, a=C + 'cmd/note', v=241)
    p.touche(*r[2], 'Geste', 12, etiq=dict(fn='geste'), a='/cosmo/rec')
    p.touche(*r[3], 'Effacer le geste', 12, a='/cosmo/effacer')
    p.bascule(*r[4], 'Préparer la suite', C + 'preparer', taille=12)
    x = 966
    p.etat(x, 8, 226, 34)
    for k, (t, i) in enumerate([('Tonalité', 'tonique'), ('Mode', 'mode'), ('Transposition', 'transposition'), ('Tombe à la', 'quantification'), ('Style général', 'style_general'),
                                ('Clave', 'clave_morceau'), ('Groove', 'groove'), ('Préparé : quand', 'prepa_quand')]):
        p.menu(x, 50 + k * 54, 226, 48, t, C + i)
    y, h = 492, HP - 500
    p.panneau(8, y, 592, h, 'Bus')
    for n, t in enumerate(['Kick/Sn', 'Basse', 'Hats', 'Percs', 'Pads', 'Accords', 'Leads', 'FX'], 1):
        bx = 18 + (n - 1) * 73
        p.fader(bx, y + 24, 62, h - 76, t, f'/cosmo/etat/bus/{n}', c=CYAN, a=f'/cosmo/bus/{n}', valeur=False)
        p.touche(bx, y + h - 46, 62, 38, 'Verrou', 12, do_='bascule', a=f'/cosmo/verrou/{n}', lit=f'/cosmo/etat/verrou/{n}')
    p.panneau(608, y, 344, h, 'La main')
    for r, (t, i) in zip(cases(616, y + 24, 328, h - 32, 2, 6, 5), [('Registre', 'registre'), ('Brillance', 'brillance'), ('Groupe', 'groupe'), ('Dialogue', 'dialogue'), ('Dissonance', 'dissonance'),
                          ('Mouvement', 'mouvement'), ('Hats', 'batt_hats'), ('Kick/Snare', 'batt_ks'), ('Densité', 'densite'), ('Complexité', 'complexite'), ('Symétrie', 'symetrie'), ('Swing', 'swing')]):
        p.fader(*r, t, C + i, c=VERT, d=.5 if i != 'swing' else None)
    p.panneau(960, y, 232, h, 'Effets des générateurs')
    for n, (r, t) in enumerate(zip(cases(968, y + 24, 216, h - 32, 2, 4), ['Freeze', '1/2', 'x2', '- Kick/Sn', '- Hats', '- Percs', 'FX 7', 'FX 8']), 1):
        p.bascule(*r, t, C + f'effet{n}', c=VIOLET)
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

# ---- 3. Drum Sequencer -----------------------------------------------------------------------------------------------
def sequenceur():
    p = Page('DRUM SEQ'); D = '/droz/{ds}/'; cmd = D + 'cmd/'
    p.choix(8, 8, 380, 40, 'ds', 2); p.etat(966, 8, 226, 40, 'ds')
    p.bascule(400, 8, 130, 40, 'Écoute', D + 'ecoute', c=VERT); p.fader(536, 8, 416, 40, "Volume de l'écoute", D + 'volume_ecoute', c=VERT)
    for r, (t, i) in zip(cases(8, 58, 290, 356, 1, 7), [('Style', 'style'), ('Intensité', 'intensite'), ('Forme', 'forme'), ('Vitesse', 'vitesse'), ('Mesure', 'mesure'), ('Clave', 'clave_modele'), ('Tombe à la', 'bascule')]):
        p.menu(*r, t, D + i)
    F = [('Densité', 'densite', ORANGE), ('Complexité', 'complexite', ORANGE), ('Énergie', 'energie', ORANGE), ('Symétrie', 'symetrie', ORANGE), ('Swing', 'swing', ORANGE), ('Humain', 'humain', ORANGE),
         ('Dialogue', 'dialogue', ORANGE), ('Variation', 'variation', CYAN), ('Vie', 'vie', CYAN), ('Évolution', 'evolution', AMBRE), ('Vie des fills', 'vie_fills', VIOLET), ('Vie des courbes', 'vie_courbes', CYAN)]
    for r, (t, i, c) in zip(cases(306, 58, 560, 356, 2, 6), F): p.fader(*r, t, D + i, c=c)
    x = 874
    p.touche(x, 58, 156, 84, 'DROP', 22, fond='5A2412', a=cmd + 'drop'); p.touche(x + 162, 58, 156, 84, 'Varier', 18, fond='17424A', a=cmd + 'varier')
    for n, (r, t) in enumerate(zip(cases(x, 148, 318, 46, 3, 1), ['Kick/Snare', 'Hats', 'Percs']), 1): p.touche(*r, 'Varier ' + t, 11, a=cmd + 'partie', v=n)
    for r, (t, a) in zip(cases(x, 200, 318, 98, 3, 2), [('Développer', 'developper'), ('Contraster', 'contraster'), ('Dépouiller', 'depouiller'), ('Garder', 'garder'), ('Revenir', 'revenir'), ('Annuler drop', 'annuler')]):
        p.touche(*r, t, 13, a=cmd + a)
    p.bascule(x, 304, 156, 50, 'FREEZE', D + 'freeze', c=CYAN, encre='0E0F11'); p.menu(x + 162, 304, 156, 50, 'Longueur', D + 'freeze_longueur')
    p.menu(x, 360, 156, 54, 'Montée', D + 'drop_montee'); p.menu(x + 162, 360, 156, 54, 'Respiration', D + 'drop_respiration')
    p.panneau(8, 422, 500, 184, 'Mémoires'); p.memoires(16, 446, 484, 152, D)
    p.panneau(516, 422, 676, 184, 'Fills et variations')
    for n, r in enumerate(cases(524, 446, 320, 152, 4, 2), 1):
        p.bascule(*r, f'Var {n}' if n <= 4 else f'Fill {n - 4}', D + (f'var_{n}' if n <= 4 else f'fill_{n - 4}'), c=CYAN if n <= 4 else VIOLET)
    r = cases(852, 446, 332, 152, 2, 3)
    p.bascule(*r[0], 'Fills', D + 'fills', c=VIOLET); p.menu(*r[1], 'Longueur', D + 'longueur_fill'); p.menu(*r[2], 'Type', D + 'type_fill', val=dict(p=D + 'type_fill', i=2, court=1)); p.menu(*r[3], 'Dose', D + 'dose')
    p.menu(*r[4], 'Var. changent', D + 'variations_changent'); p.menu(*r[5], 'Évol. revient', D + 'evolution_retour')
    p.panneau(8, 614, 1184, HP - 622, 'Pistes : toucher pour couper')
    for n, r in enumerate(cases(16, 638, 1168, HP - 654, 6, 2), 1):
        p.touche(*r, '', 14, etiq=dict(p=D + f'etiquette/{n - 1}', lit=D + f'muet_{n}', c=ROUGE, z='17352C'), a=D + f'muet_{n}/bascule')
    return p

# ---- 4. Drum Machine -------------------------------------------------------------------------------------------------
def machine():
    p = Page('DRUM MACHINE'); D = '/droz/{dm}/'; cmd = D + 'cmd/'
    p.choix(8, 8, 200, 40, 'dm', 2); p.etat(966, 8, 226, 40, 'dm')
    p.menu(216, 8, 300, 40, None, None, dict(a=cmd + 'note', v=100), dict(a=cmd + 'note', v=101), dict(p=D + 'etiquette/128'))
    p.touche(524, 8, 130, 40, 'Varier le kit', 13, fond='17424A', a=cmd + 'varier'); p.touche(660, 8, 90, 40, 'Revenir', 13, a=cmd + 'revenir')
    p.fader(758, 8, 200, 40, 'Volume', D + 'volume')
    for s, (x, y, w, h) in enumerate(cases(8, 56, 1184, 412, 8, 2, 8), 1):
        p.panneau(x, y, w, h); q = D + 'p{s%d}_' % s
        p.touche(x + 4, y + 4, w - 8, 38, '', 13, etiq=dict(fn='kit', n=s), do_='piste', n=s)
        p.fader(x + 10, y + 46, 62, h - 50, '', q + 'niveau')
        for r, (t, a) in zip(cases(x + 82, y + 50, w - 88, h - 58, 1, 3), [('M', 'coupe'), ('S', 'solo'), ('►', None)]):
            if a: p.bascule(*r, t, q + a, c=ROUGE if a == 'coupe' else AMBRE)
            else: p.touche(*r, t, 16, a=cmd + 'note', v=170, plus='s%d' % s)
    y, h = 476, HP - 484
    p.panneau(8, y, 600, h)
    p.label(16, y + 6, 130, 38, '', 16, aligne=1, p=D + 'etiquette/{n0}')
    p.menu(150, y + 6, 290, 38, None, None, dict(a=cmd + 'note', v=130, plus='t'), dict(a=cmd + 'note', v=150, plus='t'), dict(p=D + 'etiquette/{n16}'))
    p.touche(446, y + 6, 74, 38, 'Écouter', 12, a=cmd + 'note', v=170, plus='t'); p.touche(526, y + 6, 74, 38, 'Dé', 14, fond='17424A', a=cmd + 'note', v=110, plus='t')
    r = cases(16, y + 52, 584, h - 60, 3, 3)
    for m in range(6): p.fader(*r[m], '', D + 'p{t}_m%d' % (m + 1), etiq=dict(p=D + 'etiquette/{m%d}' % m))
    for k, (t, i, c) in enumerate([('Panoramique', 'pan', CYAN), ('Délai', 'delai', VIOLET), ('Réverb', 'reverb', VIOLET)]): p.fader(*r[6 + k], t, D + 'p{t}_' + i, c=c, d=.5 if i == 'pan' else None)
    p.panneau(616, y, 576, h, 'Tout le kit')
    K = [('Filtre', 'kit_filtre', ORANGE), ('Disto', 'kit_disto', ORANGE), ('Clipper', 'kit_clipper', ORANGE), ('Punch', 'kit_punch', ORANGE), ('Grave', 'kit_grave', ORANGE), ('Court', 'kit_court', ORANGE),
         ('Sale', 'kit_sale', ORANGE), ('Loin', 'kit_loin', ORANGE), ('Largeur', 'kit_largeur', ORANGE), ('Basse', 'kit_basse', ORANGE), ('Écart du dé', 'varier_ecart', CYAN), ('Taille réverb', 'reverb_taille', VIOLET),
         ('Ton réverb', 'reverb_ton', VIOLET), ('Retour délai', 'delai_retour', VIOLET)]
    r = cases(624, y + 26, 560, h - 34, 3, 5)
    for q, (t, i, c) in zip(r, K): p.fader(*q, t, D + i, c=c, d=.5 if i in ('kit_filtre', 'kit_punch', 'kit_grave', 'kit_largeur') else None)
    p.menu(*r[14], 'Temps délai', D + 'delai_temps')
    return p

# ---- 5. Orbiter ------------------------------------------------------------------------------------------------------
def orbiter():
    p = Page('ORBITER'); D = '/droz/{orb}/'; cmd = D + 'cmd/'
    p.choix(8, 8, 1184, 50, 'orb', 12)
    r = cases(8, 66, 290, 356, 1, 7)
    p.menu(*r[0], 'Rôle', D + 'role')
    p.menu(*r[1], 'Jeu', None, dict(a=cmd + 'note', v=100), dict(a=cmd + 'note', v=101), dict(p=D + 'etiquette/0'))
    for q, (t, i) in zip(r[2:], [('Style', 'style'), ('Octave', 'octave'), ("Suit l'énergie", 'energie_source'), ('Bus', 'bus'), ('Tombe à la', 'quantif')]): p.menu(*q, t, D + i)
    r = cases(306, 66, 290, 356, 1, 7)
    for q, (t, i, c) in zip(r, [('Vie', 'vie', CYAN), ('Énergie fixe', 'energie_fixe', ORANGE), ("Décalage d'énergie", 'energie_decalage', ORANGE), ('Force', 'force_globale', ORANGE), ('Dose de phrase', 'phrase_dose', AMBRE)]): p.fader(*q, t, D + i, c=c, d=.5 if i == 'energie_decalage' else None)
    q = cases(306, r[5][1], 290, 422 - r[5][1], 3, 2)
    for z, (t, a, v) in zip(q, [('Dé Vie', 'note', 67), ('Dé Tout', 'note', 68), ('Muter', 'muter', 1), ('Oct −', 'octave_bas', 1), ('Oct +', 'octave_haut', 1), ('Garder', 'garder', 1)]): p.touche(*z, t, 13, a=cmd + a, v=v)
    p.touche(604, 66, 180, 76, 'Varier', 20, fond='17424A', a=cmd + 'varier')
    p.bascule(790, 66, 180, 76, 'FREEZE', D + 'freeze', c=CYAN, encre='0E0F11', taille=18); p.menu(976, 66, 216, 35, None, D + 'freeze_longueur'); p.etat(976, 107, 216, 35, 'orb')
    p.panneau(604, 150, 588, 272, 'Réglages du rôle')
    def role(dans, regles):
        def dessine(g):
            for q, (genre, t, i) in zip(cases(8, 24, 572, 240, 2, 4), regles):
                if genre == 'm': g.menu(*q, t, D + i)
                elif genre == 'b': g.bascule(*q, t, D + i)
                else: g.fader(*q, t, D + i)
        p.groupe(604, 150, 588, 272, dessine, p=D + 'role', nb=12, dans=dans)
    sub = ('m', 'Subdivision', 'subdivision')
    role('0,1', [('m', 'Approche', 'approche'), ('m', 'Glide', 'glide'), sub])
    role('2,3', [('m', 'Voix', 'nappe_voix'), ('m', 'Ouverture', 'nappe_ouverture'), ('m', 'Rejeu', 'nappe_rejeu'), ('m', 'Place', 'nappe_place'), ('b', 'Évite le lead', 'nappe_evite'), sub])
    role('4', [('m', "Sons de l'accord", 'acc_sons'), ('b', 'Basse', 'acc_basse'), ('m', 'Ouverture', 'nappe_ouverture'), sub])
    role('5', [('m', 'Vitesse', 'arp_vitesse'), ('m', 'Octaves', 'arp_octaves'), ('f', 'Durée', 'arp_gate'), ('m', 'Redémarrage', 'arp_redemarrage')])
    role('6', [('m', 'Forme', 'mel_forme'), ('m', 'Phrase', 'mel_phrase'), ('f', 'Ambitus', 'mel_ambitus'), ('f', 'Ornements', 'mel_ornements'), ('f', 'Notes de passage', 'mel_passage'), ('b', 'Notes liées', 'mel_liees'), sub])
    role('7', [('m', 'Place', 'contre_place'), ('f', 'Sens contraire', 'contre_contraire'), ('f', 'Ornements', 'mel_ornements'), ('f', 'Ambitus', 'mel_ambitus'), sub])
    role('8', [('f', 'Silences', 'acid_silences'), ('f', 'Slides', 'acid_slides'), ('f', 'Accents', 'acid_accents'), ('m', 'Longueur', 'acid_longueur')])
    role('9', [('m', 'Couleur', 'perc_couleur'), ('b', 'Évite les frappes', 'perc_evite'), sub])
    role('10', [('f', 'Rareté', 'rarete'), sub])
    role('11', [('b', 'Aux fins de phrase', 'trans_fins'), sub])
    y, h = 430, HP - 438
    p.panneau(8, y, 588, 150, 'Mémoires'); p.memoires(16, y + 24, 572, 118, D)
    p.panneau(8, y + 158, 588, h - 158, 'Vie, en détail')
    for q, (t, i) in zip(cases(16, y + 182, 572, h - 190, 3, 3, 5), [('Silences', 'vie_silences'), ('Ornements', 'vie_ornements'), ('Notes tonales', 'vie_tonales'), ('Rythme', 'vie_rythme'), ('Vélocité', 'vie_velocite'),
                         ('Humain', 'vie_humain'), ('Longueur', 'vie_longueur'), ('Mémoire', 'vie_memoire')]): p.fader(*q, t, D + i, c=CYAN)
    p.menu(*cases(16, y + 182, 572, h - 190, 3, 3, 5)[8], 'Évolution', D + 'vie_evolution')
    p.panneau(604, y, 330, h, 'Écoute les autres')
    for (x, yy, w, hh), (t, i, d) in zip(cases(612, y + 24, 314, h - 32, 1, 6, 5), [('Kick', 'kick', 'kick_dose'), ('Snare', 'snare', 'snare_dose'), ('Hats', 'hats', 'hats_dose'), ('Orbiter A', 'orb1', 'orb1_dose'), ('Orbiter B', 'orb2', 'orb2_dose'), ('Clave', 'clave_rel', 'clave')]):
        p.menu(x, yy, 170, hh, t, D + i); p.fader(x + 176, yy, w - 176, hh, 'Dose', D + d, c=VERT)
    p.panneau(942, y, 250, h, 'Courbes CC : dose')
    for n, (x, yy, w, hh) in enumerate(cases(950, y + 24, 234, h - 32, 1, 8, 5), 1): p.fader(x, yy, w, hh, '', D + f'c{n}_dose', c=AMBRE, etiq=dict(p=D + f'c{n}_famille', i=2))
    return p

# ---- 6. Biocycles ----------------------------------------------------------------------------------------------------
def biocycles():
    p = Page('BIOCYCLES'); D = '/droz/{bio}/'; cmd = D + 'cmd/'; O = D + 'o{o}_'
    p.choix(8, 8, 950, 46, 'bio', 8); p.etat(966, 8, 226, 46, 'bio')
    p.panneau(8, 62, 588, 400, 'Les huit courbes')
    for n, (x, y, w, h) in enumerate(cases(16, 86, 572, 368, 1, 8, 5), 1):
        o = D + f'o{n}_'
        p.touche(x, y, 170, h, '', 13, etiq=dict(p=D + f'etiquette/{n - 1}', def_=f'Courbe {n}', do_='choisir', f='o', n=n, c=ORANGE), do_='choisir', f='o', n=n)
        p.fader(x + 176, y, w - 176 - 162, h, '', D + f'sortie_{n}', c=AMBRE, valeur=False, actif=False)
        p.bascule(x + w - 156, y, 48, h, 'M', o + 'mute', c=ROUGE); p.bascule(x + w - 102, y, 48, h, 'S', o + 'solo', c=AMBRE); p.bascule(x + w - 48, y, 48, h, 'Évo', o + 'evolution', c=CYAN, taille=12)
    p.panneau(604, 62, 588, 400, 'La courbe choisie')
    R = [('m', 'Longueur', 'longueur', 0), ('m', 'Grille', 'grille', 0), ('f', 'Minimum', 'min', ORANGE), ('f', 'Maximum', 'max', ORANGE), ('f', 'Phase', 'phase', ORANGE), ('f', 'Lissage', 'lissage', ORANGE),
         ('f', 'Swing', 'swing', ORANGE), ('f', 'Cohérence', 'coherence', CYAN), ('f', 'Fondu', 'fondu', CYAN), ('f', 'Couplage', 'couplage', VERT), ('f', 'Grain', 'grain', CYAN), ('f', 'Inclinaison', 'tilt', CYAN),
         ('m', 'Rôle', 'role', 0), ('m', 'Suit', 'reference', 0), ('m', 'Zone', 'zone', 0)]
    r = cases(612, 86, 572, 368, 2, 8, 5)
    for q, (g, t, i, c) in zip(r, R):
        if g == 'm': p.menu(*q, t, O + i)
        else: p.fader(*q, t, O + i, c=c, d=.5 if i == 'tilt' else None)
    a, b = cases(*r[15], 2, 1); p.bascule(*a, 'Liée', O + 'lie', c=CYAN); p.bascule(*b, 'Verrou', O + 'verrou', c=AMBRE)
    y, h = 470, HP - 478
    p.panneau(8, y, 380, h, 'Écosystème')
    r = cases(16, y + 24, 364, h - 32, 1, 4)
    p.menu(*r[0], 'Milieu', D + 'eco_type'); p.menu(*r[1], 'Cycle', D + 'eco_cycle'); p.fader(*r[2], 'Vie', D + 'eco_vie', c=VERT); p.fader(*r[3], 'Densité', D + 'eco_densite', c=VERT)
    p.panneau(396, y, 396, h, 'Évolution')
    r = cases(404, y + 24, 380, h - 32, 2, 4)
    p.menu(*r[0], 'Rythme', D + 'evol_rythme'); p.menu(*r[1], 'Mesures', D + 'evol_mesures')
    for q, (t, i) in zip(r[2:], [('Garder', 'p_garder'), ('Revenir', 'p_revenir'), ('Varier', 'p_varier'), ('Changer', 'p_changer'), ('Intensité', 'intensite')]): p.fader(*q, t, D + i, c=CYAN)
    p.menu(*r[7], 'Partie', D + 'partie')
    p.panneau(800, y, 392, h, 'Mémoires')
    p.memoires(808, y + 24, 376, h - 90, D, 4)
    a, b = cases(808, y + h - 58, 376, 50, 2, 1); p.touche(*a, 'Varier', 16, fond='17424A', a=cmd + 'varier'); p.touche(*b, 'Garder', 14, a=cmd + 'garder')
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
    p.panneau(800, 50, 392, HP - 170, 'Propositions')
    for n, ((x, y, w, h), t) in enumerate(zip(cases(808, 76, 376, HP - 204, 1, 3, 12), ['Tonalité entendue', 'Densité', 'Énergie']), 1):
        p.label(x, y, w, 24, t, 13, GRIS, aligne=1); p.label(x, y + 26, w, h - 84, '', 22, TEXTE, PANNEAU, fn='proposition', n=n)
        a, b = cases(x, y + h - 52, w, 52, 2, 1); p.touche(*a, 'Appliquer', 16, fond='17352C', a='/droz/cosmo/cmd/note', v=219 + n); p.touche(*b, 'Ignorer', 14, a='/droz/cosmo/cmd/note', v=229 + n)
    p.bascule(800, HP - 112, 392, 104, 'Les musiciens agissent sur le mix', '/droz/cosmo/mix_musiciens', c=VERT, taille=16)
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

def document():
    pages = []
    for k, p in enumerate([live(), pistes(), sequenceur(), machine(), orbiter(), biocycles(), oreille()], 1):
        pages.append(noeud('GROUP', (0, ONGLETS, L, HP), FOND, f'page{k}', {'tabLabel': ('s', p.titre), 'tabColorOff': ('c', '1B1D21'), 'tabColorOn': ('c', ORANGE), 'textColorOff': ('c', GRIS), 'textColorOn': ('c', TEXTE),
                           'interactive': ('b', 1)}, [('touch', 'false')], p.n))
    pager = noeud('PAGER', (0, 0, L, H), FOND, 'pages', {'tabLabels': ('b', 1), 'tabbar': ('b', 1), 'tabbarDoubleTap': ('b', 0), 'tabbarSize': ('i', ONGLETS), 'textSizeOff': ('i', 14), 'textSizeOn': ('i', 14)},
                  [('page', 0), ('touch', 'false')], pages)
    return noeud('GROUP', (0, 0, L, H), FOND, 'Droz Live', {'script': ('s', (ICI / 'racine.lua').read_text('utf8'))}, [('touch', 'false')], [pager])

if __name__ == '__main__':
    args = sys.argv[1:]
    plan = args.pop(args.index('--plan') + 1) if '--plan' in args else None
    args = [a for a in args if a != '--plan']
    doc = document()
    racine = ET.Element('lexml', version='6'); ecrire(doc, racine)
    xml = b'<?xml version="1.0" encoding="UTF-8"?>\n' + ET.tostring(racine, encoding='utf-8')
    sortie = pathlib.Path(args[0]) if args else ICI / 'Droz Live.tosc'
    sortie.write_bytes(zlib.compress(xml, 9))
    if plan: pathlib.Path(plan).write_text(json.dumps(doc, ensure_ascii=False), 'utf8')
    print(f'{sortie} : {compte} controles, {len(xml) // 1024} Ko de XML, {sortie.stat().st_size // 1024} Ko')
