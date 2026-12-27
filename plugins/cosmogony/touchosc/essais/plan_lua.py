"""plan.json (generer.py --plan) -> plan.lua, lu par tablette.lua."""
import json, sys
def q(s): return '"' + ''.join('\\%03d' % b if b < 32 or b > 126 or b in b'"\\' else chr(b) for b in str(s).encode()) + '"'
def v(x): return {'false': 'false', 'true': 'true'}.get(x) or (str(x) if isinstance(x, (int, float)) else q(x))
def n(d):
    e = d['extra']; g = lambda k: q(e[k][1]) if k in e and e[k][1] else 'nil'
    return '{type=%s,frame={x=%d,y=%d,w=%d,h=%d},nom=%s,couleur=%s,encre=%s,tag=%s,script=%s,valeurs={%s},enfants={%s}}' % (q(d['type']), *d['frame'], q(d['nom']), q(d['couleur']), g('textColor'), g('tag'), g('script'),
        ','.join(f'{k}={v(x)}' for k, x in d['valeurs']), ',\n'.join(map(n, d['enfants'])))
open(sys.argv[2], 'w').write('return ' + n(json.load(open(sys.argv[1]))))
