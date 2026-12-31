# L'asque aux huit spores, seul : les gaines voisines s'effacent, le pied de la gravure reste entier
from PIL import Image,ImageDraw,ImageFilter,ImageChops
a=Image.open('../asque.webp').convert('RGBA');m=Image.new('L',a.size,0)
P=[(-20,-20),(124,-20),(124,490),(110,540),(112,592),(140,628),(162,700),(214,765),(222,900),(-20,900)]
ImageDraw.Draw(m).polygon([(2*x,2*y) for x,y in P],fill=255)
a.putalpha(ImageChops.multiply(a.getchannel('A'),m.filter(ImageFilter.GaussianBlur(9))));a.save('../asque1.webp',quality=88)
