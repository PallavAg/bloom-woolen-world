"""Draw the loose curls of the upper pile into a seamless macro detail map."""
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter as gaussian
random=np.random.default_rng(48711)
rand=random.uniform
size=1024
F=size*3
filament=np.zeros((F,F),np.float32)
density=np.zeros_like(filament)
shine=np.zeros_like(filament)
# A long staple with a twist tighter at one end and tiny changes in tension.
for layer,count in enumerate((2450,1330,740)):
    field=np.zeros_like(filament)
    spec=np.zeros_like(filament)
    for i in range(count):
        n=int(rand(82,318))
        t=np.linspace(0,1,n)
        k=np.linspace(rand(-.032,.031),rand(-.031,.038),n)
        if i%4==0:k+=rand(-.083,.083)*np.exp(-((t-rand(.1,.9))/.33)**2)
        k+=.031*np.sin(t*rand(7.,26.)+rand(0,6.28))
        k+=random.standard_normal(n)*.057
        d=np.cumsum(k)+rand(0.,2*np.pi)
        x=((rand(0.,F)+np.cumsum(np.cos(d))*1.12).astype(np.int32))%F
        y=((rand(0.,F)+np.cumsum(np.sin(d))*1.12).astype(np.int32))%F
        arc=(np.clip(np.sin(np.pi*t)*3.41,0.,1.)**.64)
        a=arc*(.74+.26*np.cos(d+rand(0.,6.28)))*rand(.53,1.18)
        field[y,x]=a
        spec[y,x]=a*rand(-.76,1.23)
    def blur(a,s):return gaussian(a,s,mode='wrap')
    s=(1.52,1.67,1.58)[layer]
    f=np.clip(blur(field,s)*5.6,0.,1.)
    filament=filament*(1.-f)+f
    density=density*.726+f
    shine=shine*(1.-f)+blur(spec,s)*4.8
def quarter(x):return x.reshape(size,3,size,3).mean(axis=(1,3))
high=quarter(filament)
packed=quarter(density)
spec=quarter(shine)
v=high*.6+packed*.5
v=v+.13*blur(v,1.78)
dx=np.roll(v,1,1)-np.roll(v,-1,1)
dy=np.roll(v,1,0)-np.roll(v,-1,0)
volume=.65*high+.54*packed+.24*spec
volume=(volume-volume.mean())
channels=np.stack([.5+dx*.78,.5+dy*.78,.5+.69*volume,.5+spec*.71],axis=2)
img=Image.fromarray(np.uint8(np.clip(channels*255.+.5,0.,255.)))
img.save(Path(__file__).resolve().parents[1]/'Art'/'Pile.tga')
print('Wool filament coverage',high.mean().round(3),'contrast',np.std(volume).round(3))
