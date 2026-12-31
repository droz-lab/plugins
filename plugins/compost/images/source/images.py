# Fabrique les images de la maquette depuis les planches (BHL, domaine public). Usage : images.py <dossier des planches PNG> <sortie>
import sys,json
import numpy as np
from PIL import Image,ImageOps,ImageDraw,ImageFilter
from scipy import ndimage as nd
Image.MAX_IMAGE_PIXELS=None
S,O=sys.argv[1]+'/',sys.argv[2]+'/'
ROLES=["abb2b8","e8c547","d9b796","45c9ad","4fb8e8","9ccf63","b48cf2","f27ba3"]
rgb=lambda h:np.array([int(h[i:i+2],16) for i in(0,2,4)],float)
def lum(n):return Image.open(S+n+'.png').convert('L')
def sauve(c,a,n,t):
    a=np.clip(a,0,255);z=np.dstack([np.broadcast_to(c,a.shape+(3,)),a]).astype('uint8')
    i=Image.fromarray(z,'RGBA').resize(t,Image.LANCZOS);i.save(O+n+'.webp',quality=88)
# 1. Asque (Tulasne, pl. II, fig. 26) : huit spores. v = repere de lecture 462 px de large, 1.182 px source
k=1.182;ox,oy=400+int(320*3000/1100),600+int(255*3000/1100)
B=(ox+int(30*k),oy+int(26*k),ox+int(430*k),oy+int(1493*k))
a=ImageOps.invert(ImageOps.autocontrast(lum('my1').crop((400,600,3400,4700)),cutoff=(0,30)))
a=np.array(a.crop((B[0]-400,B[1]-600,B[2]-400,B[3]-600)),float);H,W=a.shape
g=Image.new('L',(W,H),255);d=ImageDraw.Draw(g);P=lambda x,y:((x-30)*k,(y-26)*k)
d.rectangle(P(384,48)+P(430,84),fill=0)                       # numero de figure
d.polygon([P(20,0),P(58,0),P(56,200),P(30,300),P(20,300)],fill=0)   # figure voisine
d.polygon([P(20,1425),P(60,1435),P(140,1500),P(20,1500)],fill=0)
g=np.array(g.filter(ImageFilter.GaussianBlur(3)),float)/255
fx=np.clip(np.arange(W)/40,0,1);fy=np.clip(np.arange(H)/260,0,1);a=np.clip(a*1.15-10,0,255)*g*fx*fy[:,None]
v=a[...,None]/255;c=(1-v)*rgb('b08a5c')+v*rgb('f3e6cc');sauve(c,a,'asque',(480,1760))
SP=[(137,473,34,71,-7),(122,601,37,62,-22),(111,686,32,52,8),(106,768,33,54,33),(111,853,32,54,-62),(139,935,31,56,-62),(164,1020,35,52,-32),(213,1131,33,60,-24)]
pos=[]
for i,(x,y,rx,ry,r) in enumerate(SP):
    m=Image.new('L',(W,H),0);cx,cy=P(x,y);s=int(90*k);t=Image.new('L',(2*s,2*s),0)
    ImageDraw.Draw(t).ellipse((s-rx*k,s-ry*k,s+rx*k,s+ry*k),fill=255);t=t.rotate(-r,resample=Image.BICUBIC).filter(ImageFilter.GaussianBlur(2))
    x0,y0=int(cx)-s,int(cy)-s;m.paste(t,(x0,y0));m=np.array(m,float)/255
    b=(max(0,x0),y0,min(W,x0+2*s),y0+2*s);sl=(slice(b[1],b[3]),slice(b[0],b[2]))
    q=a[sl]/255;c=q[...,None]*(.45*rgb(ROLES[i])+.0)+.6*rgb(ROLES[i])*(q[...,None]>-1);c=np.clip(c,0,255)
    f=240/W;w,h=(b[2]-b[0])*f,(b[3]-b[1])*f
    sauve(c,m[sl]*(60+195*q),f's{i}',(round(w*2),round(h*2)));pos.append([round(b[0]*f,1),round(b[1]*f,1),round(w,1),round(h,1),round(cx*f),round(cy*f)])
# tete de note : la premiere spore, couchee, teintee par voix
x,y,rx,ry,r=SP[0];cx,cy=P(x,y);n=a[int(cy-85):int(cy+85),int(cx-45):int(cx+45)]
for i in range(8):
    yy,xx=np.mgrid[0:n.shape[0],0:n.shape[1]];al=np.clip((1-((xx-45)/40)**2-((yy-85)/82)**2)*900,0,255)
    c=np.clip(rgb(ROLES[i])*(.55+.6*n[...,None]/255),0,255);im=Image.fromarray(np.dstack([c,al]).astype('uint8'),'RGBA').rotate(78,expand=True,resample=Image.BICUBIC);im=im.crop(im.getbbox());im.thumbnail((44,44));im.save(O+f'n{i}.png')
print(json.dumps(pos),im.size)
# 2. Coupe de sol (Muller, 1887, pl. III, fig. 6) : huit couches reelles, chacune ramenee a la hauteur d'une voix
q=1846/1211;m=np.array(Image.open(S+'sol.png').convert('RGB'),float)
Y=[(1032,1074),(1078,1121),(1126,1165),(1168,1206),(1212,1268),(1272,1334),(1340,1424),(1428,1480)]
x0,x1=int(402*q),int(582*q);T=[]
for u,w in Y:T.append(np.array(Image.fromarray(m[int(u*q):int(w*q),x0:x1].astype('uint8')).resize((480,113),Image.LANCZOS),float))
terre=rgb('fff0d8')/255
for i,t in enumerate(T):Image.fromarray((np.clip(t*terre*.92,0,255)).astype('uint8')).save(O+f'c{i}.webp',quality=86)
z=np.concatenate([np.broadcast_to(t.mean(1,keepdims=True),(113,8,3)) for t in T]);Image.fromarray((z*terre).astype('uint8')).save(O+'couches.png')
b=Image.fromarray(m[int(1428*q):int(1700*q),x0:x1].astype('uint8')).resize((480,416),Image.LANCZOS);Image.fromarray(np.clip(np.array(b)*terre*.92,0,255).astype('uint8')).save(O+'fond.webp',quality=86)
# 3. Graines (Gaertner, 1807, pl. 204) : huit graines d'une meme planche
G=[(97,605,208,752,0),(95,818,186,1008,90),(384,835,486,978,0),(338,608,435,748,0),(125,148,284,550,90),(638,825,740,968,0),(213,612,320,752,0),(222,812,320,995,90)]
p=lum('gr2');u=2463/800;p=np.array(p,float);dim=[]
for i,(xa,ya,xb,yb,r) in enumerate(G):
    t=p[int(ya*u):int(yb*u),int(xa*u):int(xb*u)];pap=np.percentile(t,92)
    e=nd.gaussian_filter(t,1.5)<pap*.86;e=nd.binary_closing(np.pad(e,30),iterations=9);e=nd.binary_fill_holes(e);e=nd.binary_opening(e,iterations=16);l,_=nd.label(e);e=(l==np.argmax(np.bincount(l.ravel())[1:])+1)[30:-30,30:-30]
    e=np.clip(nd.gaussian_filter(nd.binary_erosion(e,iterations=2).astype(float),1.2)*1.0,0,1)
    v=np.clip((t-40)/(pap-40),0,1)[...,None]
    def im(c):
        j=Image.fromarray(np.dstack([np.clip(c,0,255),e*255]).astype('uint8'),'RGBA').rotate(r,expand=True);j=j.crop(j.getbbox());h=100;w=j.width*h/j.height
        if w>300:h=h*300/w;w=300
        return j.resize((round(w),round(h)),Image.LANCZOS)
    j=im(rgb('1c120a')*(1-v)+rgb('d8bd92')*v);j.save(O+f'g{i}.webp',quality=90);dim.append(j.size)
    im(rgb(ROLES[i])*(.12+.95*v)).save(O+f'h{i}.webp',quality=90)
    j=im(rgb(ROLES[i])*(.45+.7*v));j=j if j.width>j.height else j.rotate(90,expand=True);j.thumbnail((44,44),Image.LANCZOS);j.save(O+f'k{i}.png')
print(json.dumps(dim))
