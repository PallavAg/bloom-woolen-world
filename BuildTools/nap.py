"""Generate seamless channel-packed samples for the real-time felt shader."""
import numpy as np, subprocess,sys,os
from pathlib import Path
from scipy.ndimage import gaussian_filter as blur
from PIL import Image
root=Path(__file__).resolve().parent.parent
os.chdir(root)
np.random.seed(60451)
n=1024
def smooth(data,s):
    return blur(data, s, mode='wrap')
def std(data):
    return (data-data.mean())/max(1e-8,data.std())
def noise(s):
    return std(smooth(np.random.randn(n,n),s))
for name,args in [('Nap',[]),('Ply',['spun'])]:
    spun=name=='Ply'
    data=np.frombuffer(subprocess.check_output(['Work/nap',*args]),np.float32).reshape((4,n,n))
    h,t,d,upper=data
    grain=noise(.38)
    # Compressed mats of wool, broader thumbprints and separate filament ridges.
    undulate=noise((38,5) if spun else 9.5)
    clumps=noise(51)
    felt=noise(2.3)
    z=(.88*std(h)+.38*std(smooth(d,1.3))+.42*grain+.78*felt+1.92*undulate+4.4*clumps)
    z=smooth(z,.45)
    du=.295*(np.roll(z,-1,1)-np.roll(z,1,1))
    dv=.295*(np.roll(z,-1,0)-np.roll(z,1,0))
    density=std(.39*std(h)+.27*std(t)+.11*std(upper)+.15*grain+.20*felt+.13*undulate+.25*clumps)
    broad=std(.35*noise(5)+.24*noise(15)+.56*noise(47)+.49*noise(109)+.19*grain)
    pixels=np.stack((.5+.365*du,.5+.365*dv,.5+.164*density,.5+.166*broad),2)
    im=Image.fromarray(np.clip(np.rint(pixels*255),0,255).astype('uint8'))
    im.save('Art/'+name+'.tga')
print('Packed nap and plied thread')
