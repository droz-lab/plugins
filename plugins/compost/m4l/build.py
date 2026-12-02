# Device Max for Live d'essai (etape J, 2026-12-03) : heberge Compost (VST3) dans un vst~ et envoie son MIDI
# au synthe place apres lui sur la meme piste. python3 build.py ecrit le .amxd et le .maxpat a cote.
# Pose du .amxd : User Library/Presets/MIDI Effects/Max MIDI Effect/. Clic sur "open" : fenetre de Compost.
# Les print vst_outN servent au diagnostic (console Max) : la sortie 4 de vst~ porte le MIDI du plugin.
import json,struct
boxes=[];lines=[]
def box(i,text,x,y,nin,nout,out_types=None):
    b={"box":{"id":i,"maxclass":"newobj","text":text,"patching_rect":[x,y,200,22],"numinlets":nin,"numoutlets":nout}}
    if out_types: b["box"]["outlettype"]=out_types
    boxes.append(b)
def line(a,ao,b,bi): lines.append({"patchline":{"source":[a,ao],"destination":[b,bi]}})
box("in","midiin",20,20,1,1,["int"])
box("out","midiout",20,300,1,0)
line("in",0,"out",0)
# vst~ : 2 sorties signal + 6 sorties messages (MIDI = 4e depuis la droite = index 4)
box("vst","vst~ 2 2 Compost @prefer VST3",200,80,2,8,["signal","signal","","","int","","",""])
for k in [2,3,5,6,7]:
    box(f"p{k}",f"print vst_out{k}",200+60*k,200,1,0); line("vst",k,f"p{k}",0)
box("pm","print compost_midi",200,240,1,0); line("vst",4,"pm",0)
line("vst",4,"out",0)
box("ed","message",420,20,2,1); boxes[-1]["box"].update({"maxclass":"message","text":"open"})
line("ed",0,"vst",0)
pat={"patcher":{"fileversion":1,"appversion":{"major":9,"minor":0,"revision":0,"architecture":"x64","modernui":1},
 "classnamespace":"box","rect":[100,100,700,400],"openinpresentation":0,"boxes":boxes,"lines":lines}}
js=json.dumps(pat).encode()+b"\n\x00"
data=b"ampf"+struct.pack("<I",4)+b"mmmm"+b"meta"+struct.pack("<I",4)+struct.pack("<I",7)+b"ptch"+struct.pack("<I",len(js))+js
open("Compost Pupitre M4L test.amxd","wb").write(data)
open("Compost Pupitre M4L test.maxpat","w").write(json.dumps(pat,indent=1))
print(len(data))
