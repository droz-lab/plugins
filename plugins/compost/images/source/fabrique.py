# Fabrique les images du plugin depuis celles de la maquette. Usage : fabrique.py <dossier maquette-sol> <sortie>
# Les dessins sortent en gris + transparence : le plugin les teinte avec les couleurs de droz::ui (src/Sol.cpp).
import json, sys
import numpy as np
from PIL import Image
E, S = sys.argv[1] + '/', sys.argv[2] + '/'
def gris(im, haut=None):
    """Gris = part de la couleur la plus claire (0 a 255), alpha garde."""
    a = np.array(im.convert('RGBA'), float)
    g = a[..., :3].max(2)
    ref = haut or np.percentile(g[a[..., 3] > 128], 99)
    return Image.fromarray(np.dstack([np.clip(g / ref * 255, 0, 255), a[..., 3]]).astype('uint8'), 'LA')
# La gaine (asque), 480 x 1760 : la moitie gauche de la fenetre ; la droite est son miroir.
# Ses spores s'effacent aux trois quarts : le plugin pose dessus celles de la couleur de chaque voix, qu'il eteint au besoin.
gaine = gris(Image.open(E + 'asque1.webp'))
trou = np.zeros((gaine.height, gaine.width))
for i, (x, y, *_) in enumerate(json.JSONDecoder().raw_decode(open(E + 'source/positions.json').read())[0]):
    s = np.array(Image.open(E + f's{i}.webp').convert('RGBA'), float)[..., 3]
    s = np.clip(s / 60, 0, 1)
    x, y = round(x * 2), round(y * 2)
    h, l = min(s.shape[0], gaine.height - y), min(s.shape[1], gaine.width - x)
    trou[y:y + h, x:x + l] = np.maximum(trou[y:y + h, x:x + l], s[:h, :l])
p = np.array(gaine, float)
p[..., 1] *= 1 - 0.75 * trou
Image.fromarray(p.astype('uint8'), 'LA').save(S + 'asque.png', optimize=True)
# Les huit spores et les huit graines, chacune sur une ligne de sa planche.
sp = [gris(Image.open(E + f's{i}.webp')) for i in range(8)]
L = max(i.width for i in sp); H = max(i.height for i in sp)
p = Image.new('LA', (L * 8, H))
for i, im in enumerate(sp): p.paste(im, (i * L, 0))
p.save(S + 'spores.png', optimize=True)
gr = [gris(Image.open(E + f'k{i}.png')) for i in range(8)]
p = Image.new('LA', (44 * 8, 36))
for i, im in enumerate(gr): p.paste(im, (i * 44 + (44 - im.width) // 2, (36 - im.height) // 2))
p.save(S + 'graines.png', optimize=True)
# Le sol, bord gauche seulement (270 points sur 870).
Image.open(E + 'sol.webp').convert('RGB').crop((0, 0, 270, 870)).save(S + 'sol.jpg', quality=88)
print(L, H, [i.size for i in sp], [i.size for i in gr])
