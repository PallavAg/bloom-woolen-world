"""Small glow moths from the light inside the acorn. Each wing hinges at the thorax."""
from glade import *
s.name='Skippers'
seed(792685)
candle,foil,edge=52,53,54
for i in range(24):
    base='Glimmer%02d'%i
    s.group(base)
    puff((0,0,0),(.0127,.0546,.0139),'f49838',candle,.103,steps=12,bump=.0009)
    puff((0,.041,.004),(.013,.017,.014),'ffc668',foil,.074,steps=9)
    haze([0.,-.019,.0],.287,.371,0,rnd(.1,.9))
    a0=pick(['dd4b32','e77a39','ee9356','f1ae43','e56a53'])
    for side in [-1,1]:
        s.group(base+('L' if side<0 else 'R'))
        for fore in [False,True]:
            r=.101 if fore else .077
            turn=rotate(.04,-.052,.237 if fore else -.48)
            def q(p,u,t):
                f=.469+.51*p[...,0]/r
                p[...,1]*=.811+.462*f
                p[...,1]+=r*.314*np.maximum(f,0.)**1.8
                p[...,2]+=r*(.105*sin(f*pi)+.071*cos(t))
                p[...,0]+=.975*r
                p[:]=p@turn.T
                p[...,0]*=side
                return p
            v,_=puff((0,0,0 if fore else -.008),[r*.521,.046 if fore else .038,.0078],a0,foil,.079,
                steps=16,rows=8,power=.862,bump=.0009,shape=q,flip=side<0)
            d=norm(v[:,:3])/r
            v[:,14:17]=grade('fff3c4',a0,smooth(.297,1.031,d))
            for j in range(3 if fore else 2):
                p=turn@[r*(1.179+.034*sin(j*.8)),r*(j*.19+.078),r*.083]
                p[0]*=side
                puff(p,(.005,.005,.0084),'ffdb6c',edge,.068,steps=6,rows=4)
s.export()
