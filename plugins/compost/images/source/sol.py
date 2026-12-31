# Fond de la fenetre : les huit couches de Muller (c0..c7, fond) repetees en miroir sur 1600 points, 240 points par motif
import numpy as np
from PIL import Image
from scipy import ndimage as nd
A=lambda n:np.array(Image.open('../'+n+'.webp').convert('RGB').resize((240,{'fond':208}.get(n,57)),Image.LANCZOS),float)
def large(t,d):
    t=np.roll(t,d,1);b=np.concatenate([t,t[:,::-1]],1);return np.concatenate([b]*4,1)[:,:1600]
z=np.zeros((900,1600,3));z[:]=(15,12,9)
im=np.concatenate([large(A(f'c{i}'),i*53) for i in range(8)]);im=np.array(Image.fromarray(im.astype('uint8')).resize((1600,452),Image.LANCZOS),float)
z[240:692]=im;z[692:900]=large(A('fond'),20)
# surface : la couche noire du dessus remonte jusqu'en haut
z[:240]=A("c0")[:8].mean((0,1))
s=nd.gaussian_filter1d(z,3.5,axis=0);w=np.zeros(900)              # joints adoucis, grain garde ailleurs
for y in [240+56.5*i for i in range(9)]:w=np.maximum(w,np.exp(-((np.arange(900)-y)/5)**2))
z=z*(1-w[:,None,None])+s*w[:,None,None]
L=z.mean(2,keepdims=True);z=L+(z-L)*1.1;z=255*(np.clip(z,0,255)/255)**1.25   # clairs contenus
f=np.ones(900);f[:240]=np.linspace(.35,1,240);f[692:]=np.linspace(1,.12,208);z*=f[:,None,None]
Image.fromarray(np.clip(z,0,255).astype('uint8')).save('../sol.webp',quality=84)
# Version alignee : une bande unie par voix, centree sur la portee (Y+25), clarte rapprochee, grain leger, joint fin
fond=np.array((15,12,9.));z=np.zeros((900,1600,3));z[:]=fond
for i in range(8):
    t=large(A(f'c{i}'),i*53)[:57];m=t.mean((0,1));l=m.mean();c=m*(118+.12*(l-118))/l
    g=t.mean(2);g=g-nd.gaussian_filter(g,9);y=round(240+56.5*i-3)
    z[y+1:y+56]=np.clip(c+.35*g[:55,:,None],0,255)
Image.fromarray(z.astype('uint8')).save('../aligne.webp',quality=86)
