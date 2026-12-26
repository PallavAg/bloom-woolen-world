"""Avenir Next keys, independent labels and a feathered lower edge.
Layout is resolved in the game so each physical key can move under a finger.
"""
from PIL import Image,ImageFont,ImageDraw,ImageFilter,ImageChops
from pathlib import Path
import struct,math,numpy as np
out=Path(__file__).resolve().parents[1]
font='/System/Library/Fonts/Avenir Next.ttc'
S=4
width,height=224,64
cols=4
keys=['W','A','S','D','Shift','Space','Q','E','F','R']
labels=['Move','Run','Hop','Look','Bloom','Enter','Fly','Steer','Boost','Wingbeat','Release','Again','Call fish','Lift','Dive','Glide','Begin','Dash','Through','Ring bells','Wake Luna','Float','Send light']
lengths=[31,31,31,31,72,83,36,36,36,36]
def typeface(size,face=2):
    return ImageFont.truetype(font,int(size*S),index=face)
def layer():return Image.new('RGBA',(width*S,height*S))
def pt(x,y):return (int(S*x),int(S*y))
def center(draw,txt,x,y,f,color):
    x1,y1,x2,y2=draw.textbbox((0,0),txt,font=f)
    draw.text((S*x-.5*(x1+x2),S*y-.5*(y1+y2)),txt,font=f,fill=color)
book=[]
def keep(a):
    book.append(a.resize((2*width,2*height),Image.Resampling.LANCZOS))
for active in [False,True]:
    for n,txt in enumerate(keys):
        a=layer()
        d=ImageDraw.Draw(a)
        w=lengths[n]
        h=30 if n<4 else 36
        x,y=12,32-h/2.
        def cap(off,inset,color):
            d.rounded_rectangle([pt(x+inset,y+inset+off),pt(x+w-inset,y+h-inset+off)],radius=S*(8-inset),fill=color)
        cap(2.5,0,(9,25,38,149))
        a=a.filter(ImageFilter.GaussianBlur(2.53*S))
        d=ImageDraw.Draw(a)
        cap(2.,0.,(15,39,46,219))
        cap(1.2,.2,(145,92,41,250) if active else (163,162,142,231))
        cap(0,0,(255,227,157,255) if active else (255,253,231,247))
        cap(-.41,1.49,(255,187,78,255) if active else (254,246,217,242))
        textfont=typeface(18.9 if n<4 else 19.73,0 if n<4 else 2)
        center(d,txt,x+w/2.,32.-(.09 if txt!='Space' else -.74),textfont,(78,43,16,255) if active else (20,49,56,255))
        keep(a)
for txt in labels:
    a=layer()
    f=typeface(23,2)
    d=ImageDraw.Draw(a)
    left,top,r,b=d.textbbox((0,0),txt,font=f)
    where=(S*12-left,32*S-(b+top)/2.-(0 if txt in ['Hop','Steer','Fly','Begin','Again'] else S*.5))
    d.text((where[0],where[1]+S*1.45),txt,font=f,fill=(10,21,25,224),stroke_width=int(.9*S),stroke_fill=(10,21,25,196))
    a=a.filter(ImageFilter.GaussianBlur(1.67*S))
    d=ImageDraw.Draw(a)
    d.text(where,txt,font=f,fill=(255,250,233,255))
    keep(a)
a=layer()
y=np.linspace(0.,1.,height*S)
opacity=137*(y**1.81)
d=ImageDraw.Draw(a)
for i,v in enumerate(opacity):d.line((0,i,S*width,i),fill=(8,23,32,int(v)))
keep(a)
atlas=Image.new('RGBA',(width*2*cols,height*2*math.ceil(len(book)/cols)))
for i,img in enumerate(book):atlas.paste(img,(i%cols*width*2,i//cols*height*2))
dest=out/'Content'/'Loom'/'Keys.bin'
dest.write_bytes(struct.pack('<II',*atlas.size)+atlas.tobytes('raw','BGRA'))
print(dest,len(book),'sprites',atlas.size)
