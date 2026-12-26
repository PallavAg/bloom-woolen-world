"""A honey-coloured lantern knitted inside an acorn cup. Pivot at the top of its handle."""
from glade import *
s.name='Acorn'
s.group('Bearlight')
seed(7921)
NUT,LATTICE,PITH=49,50,51
def thin(d=7691):return nap(d,.016,.000847,.322,5,border=1.3)
a=np.linspace(0.,tau,94)
def ring(r,z):return v3(r*cos(a),r*sin(a),z)
# Handle and two knots.
p=spline([[-.035,0.,-.115],[-.047,0.,-.061],[-.042,0.,-.016],[-.015,0.,.0003],[.021,0.,.0004],[.041,0.,-.023],[.043,0.,-.066],[.032,0.,-.111]],72)
cord(p,.0073,'744121',NUT,.051,count=3,sides=6,turn=.052,nap=thin())
for i in [-1,1]:
    puff([i*.033,0,-.093],[.013,.011,.016],'c37537',NUT,.061,steps=15,bump=.00094,nap=thin())
# Mottled diffuser and a bead at its lowest point.
puff([0.,0.,-.162],[.074,.072,.096],'ffbe61',PITH,.084,steps=42,taper=.237,power=.921,bump=.00151,nap=thin(12062))
puff([0.,0.,-.253],[.012,.012,.012],'eca849',NUT,.074,steps=16)
# Trace the actual latitude of the tapered diffuser to lay a tiny
# diamond net on its outside. Alternate which cord passes over a crossing.
for j in range(7):
    v=np.linspace(-pi*.499,.344,48)
    sn=spow(sin(v),.921)
    rr=spow(cos(v),.921)*(1.-sn*.237)
    offset=j*tau/7.
    for side in (-1.,1.):
        th=offset+side*((v+pi*.5)*.942-.056)
        lift=.00192+.00116*side*cos((v+pi*.5)*13.19)
        x=(.074*rr+lift)*cos(th)
        y=(.072*rr+lift)*sin(th)
        p=v3(x,y,-.162+.096*sn)
        strand=.00225*(.41+.63*rr)
        tube(p,strand,'d88439' if side<0 else 'f3ac45',LATTICE,.049,sides=5)
    v0=-.545
    s0=spow(sin(v0),.921)
    r0=spow(cos(v0),.921)*(1.-s0*.237)
    th=offset+(v0+pi*.5)*.942-.056
    puff([(.074*r0+.003)*cos(th),(.072*r0+.003)*sin(th),-.162+.096*s0],[.0038,.0041,.0047],'ffce60',LATTICE,.04,steps=9)
puff([0,0,-.254],[.009,.009,.012],'ab6424',NUT,.042,steps=14,bump=.00037,nap=thin())
# Scalloped cap made of overlapping seed stitches.
puff([0.,0.,-.116],[.089,.086,.045],'9f5029',NUT,.081,power=.761,steps=43,bump=.002,nap=thin(15513))
cord(ring(.084,-.128),.0072,'bb6c27',NUT,.066,turn=.052,sides=5,cap=False,nap=thin(7214))
for i in range(3):
    for j in range(16):
        a0=(j+.5*i)*tau/16
        x=np.linspace(-1.,1.,13)
        th=a0+x*.187
        r=[.057,.076,.086][i]+.0041*x
        z=-.082-i*.015+.008*x
        tube(v3(r*cos(th),r*sin(th),z),.0067*(1.-.496*x*x),'bd6a31' if j%3 else 'c68738',NUT,.057,sides=6,nap=thin())
for i in [1,-1]:
    R=rotate(.04,i*1.061,.44)
    puff(np.array([0.,0.,-.082])+R@[0,0,.028],[.012,.023,.043],pick(['8ca045','679755']),NUT,.087,rot=R,steps=21,taper=.21,nap=thin())
haze([0.,0.,-.179],.581,.574)
s.export()
