"""Flower bells open on impact, each group attached to a point on the walking surface."""
from glade import *
s.name='Kindles'
seed(10431)
sprout=0
def flame(origin,side,size,dye,az):
    h=size
    u=np.linspace(0,1,12)
    stem=origin+h*v3(.213*u**1.167*cos(az),.25*u*sin(az)+.065*sin(pi*u),u-.072*u**6)
    tube(stem,.027*h,'5e9858',MOSS,.145,sides=5)
    for i in range(3):
        p=stem[1+i]
        R=rotate(.11,-.79+.35*i,i*1.934+az)
        puff(p+R@[0.,0.,h*.216],h*np.array([.087,.056,.251]),pick(['629146','699f5a','8c9a4a']),MOSS,.128,
             steps=8,rows=5,power=.778,taper=.252,rot=R)
    cap=stem[-1]
    puff(cap+[0.,0.,.044*h],h*np.array([.102,.1,.116]),'ffcf71',SPROUT,.171,steps=9)
    for j in range(5):
        angle=j*tau/5+az
        R=rotate(0.,.741+.114*sin(j*4.+az),angle)
        p=cap+R@[0.,0.,h*.154]
        puff(p,h*np.array([.067,.121,.189]),dye,48,.134,steps=9,rows=6,power=.836,taper=-.264,rot=R,nap=nap(1758,.021,.00164,.198,4))
    haze(cap+[0.,0.,.139*h],h*.834,.416,0,0.)
def cluster(y,side,far=False):
    global sprout
    x=midline(y)+side*((rnd(.394,.792) if far else rnd(.282,.914))*radius(y))
    if far:x+=side*rnd(.374,1.527)
    z=island(x,y) if y>7.78 else grade_at(x,y)
    o=np.array([x,y,z-.039])
    s.group('Fireflower%03d'%sprout,o)
    sprout+=1
    h=rnd(.119,.251) if far or abs(x-midline(y))>.397 else rnd(.079,.163)
    hue=pick(['f5b045','f7775d','ede6bb','f09e7c','ff9356'])
    for j in range(2 if rand()<.748 else 3):
        p=o+[rnd(-.039,.036),rnd(-.05,.038),0]
        flame(p,side,h*(1.-.164*j),hue,j*2.4+rnd(-.809,.826))
for i in range(56):
    cluster(-1.52+i*.211+rnd(-.066,.063),1 if i%2 else -1)
for i in range(42):
    cluster(rnd(8.31,10.85),pick([1,-1]),True)
s.export()
