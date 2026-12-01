import os
from PIL import Image, ImageDraw
O=os.path.dirname(os.path.abspath(__file__)); S=512
g=Image.new("RGBA",(S,S)); px=[]
for y in range(S):
    for x in range(S):
        t=(x+y)/(2.0*(S-1))
        px.append((int(124-90*t),int(92+119*t),int(255-17*t),255))
g.putdata(px)
m=Image.new("L",(S,S),0); ImageDraw.Draw(m).rounded_rectangle([6,6,S-6,S-6],radius=116,fill=255)
img=Image.new("RGBA",(S,S),(0,0,0,0)); img.paste(g,(0,0),m)
hl=Image.new("RGBA",(S,S),(0,0,0,0)); ImageDraw.Draw(hl).ellipse([-140,-300,S+140,190],fill=(255,255,255,40))
img=Image.alpha_composite(img,Image.composite(hl,Image.new("RGBA",(S,S),(0,0,0,0)),m))
sh=Image.new("RGBA",(S,S),(0,0,0,0)); ds=ImageDraw.Draw(sh)
ds.line([(160,158),(256,378)],fill=(10,12,20,70),width=56); ds.line([(352,158),(256,378)],fill=(10,12,20,70),width=56)
img=Image.alpha_composite(img,sh); d=ImageDraw.Draw(img)
d.line([(160,150),(256,370)],fill=(255,255,255,255),width=54)
d.line([(352,150),(256,370)],fill=(255,255,255,255),width=54)
for cx,cy in ((256,370),(160,150),(352,150)): d.ellipse([cx-27,cy-27,cx+27,cy+27],fill=(255,255,255,255))
img.save(os.path.join(O,"logo.png"))
img.save(os.path.join(O,"vemulator.ico"),sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
print("icon ok")
