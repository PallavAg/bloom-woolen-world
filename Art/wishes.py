"""The little lights take flight. Embroidered moon, quilted cloud bank and floating seedpods."""
from glade import *
s.name='Wishes'
LUNAR,HEM,STARLET,CLOUD,PETAL=range(43,48)
seed(85347)
s.group('Harvest')
theta=.447
u=np.array([cos(theta),-sin(theta),0.])
v=np.array([0.,0.,1.])
n=np.array([sin(theta),cos(theta),0.])
origin=50*n+np.array([-5.,.22,14.139])
def disc(x,y,z):
    return origin+np.asarray(x)[...,None]*u+np.asarray(y)[...,None]*v+np.asarray(z)[...,None]*n
# Two felt circles, blanket-stitched through the margin. A few uneven patches
# of cream wool in the nap are the moon's seas.
R=3.852
a=np.linspace(0,tau,121)[None,:]
b=np.linspace(0,pi,64)[:,None]
rr=R*sin(b)**.797*(1.+.007*sin(4*a)+.003*cos(13*a+.812))
xx,yy=rr*cos(a),rr*sin(a)
p=disc(xx,yy,-.811*np.sign(cos(b))*abs(cos(b))**.663)
p=fleecy(p,.053,1.423)
s.grid(p,grade('ffbd69','ffeea1',.435+.306*yy/R+.161*wobble(p,.641)+.21*wobble(p,1.376)+.109*sin(1.67*xx+yy)*cos(1.42*yy-.47)),LUNAR,1.47,flip=False,nap=nap(39,.11,.012,.6,4))
a=np.linspace(0,tau,521)
cord(disc(R*cos(a),R*sin(a),-.113),.092,'f9aa5c',HEM,1.497,turn=.834,count=3,sides=6,cap=False)
for j in range(68):
    phi=j*tau/68+rnd(-.007,.007)
    q=np.linspace(.0,1.,13)
    angle=phi+.024*q
    r=R-rnd(.194,.353)+q*.418
    tube(disc(r*cos(angle),r*sin(angle),-.63+.744*q*q),rnd(.035,.049),'fff0af',STARLET,1.14,sides=6)
haze(origin-n*.893,13.66,.67)
# Fine stars are embroidered crosses, a few with softly wound loops around them.
s.group('Constellation')
for j in range(623):
    a=rnd(-pi,pi);e=rnd(.089,.671)
    p=np.array([sin(a)*55,cos(a)*55,55*sin(e)+.6])
    if np.linalg.norm(p-origin)<6.:continue
    size=.025+.187*rand()**4
    up=np.array([0.,0.,1.])
    right=np.array([cos(a),-sin(a),0])
    c=pick(['ffc584','ffe8be','fff9d4','f8ab7d'])
    angle=rnd(-.53,.53)
    for vec in [right*cos(angle)+up*sin(angle),up*cos(angle)-right*sin(angle)]:
        t=np.linspace(-1.,1.,6)
        tube(p+vec*size*t[:,None],size*(.13+.117*(1.-abs(t))),c,STARLET,.8,sides=4)
    if size>.122:haze(p,size*5.616,.375,0,rand())
# Banks of loose blue-violet roving curl around the lower edge of the moon.
seed(7341)
s.group('Night clouds')
for i in range(27):
    a=(i+rnd(-.318,.312))*tau/27
    d=rnd(30.3,46.3)
    height=rnd(4.33,8.48)+1.26*cos(a*5.5)
    if abs(a-.447)<.28:height=6.05
    centre=np.array([d*sin(a),d*cos(a),height])
    dx=np.array([cos(a),-sin(a),0.])
    for j in range(-5,6):
        w=rnd(1.14,2.57)*(1.-.79*(j/6)**2)
        q=centre+j*dx*.95+[0,0,.311*cos(j*2.+a)]
        puff(q,(w*1.43,w*.88,w*.646),pick(['6777a6','6a729a','616d9a','736e8c']),CLOUD,1.73,
             steps=16,rows=9,bump=.169,rate=2.,rot=rotate(0,.03,-a),taper=.116)
def pod(p,r,index,quality):
    # Each glowing float is one closed bud, wrapped in five pleated petals.
    s.group('Wish%03d'%index,p)
    t=np.linspace(0.,1.,13 if quality else 10)[:,None]
    z=np.linspace(0.,tau,31 if quality else 21)[None,:]
    a=z+.487*t
    pleat=.5+.5*cos(z*5.)
    width=(.088+.771*(sin(pi*t)**.614))*(1.+.167*pleat)
    q=p+r*v3(width*cos(a),width*sin(a),2.418*(t-.49)+.139*pleat)
    c=grade(pick(['bb3952','bd4159','dc6140']),pick(['ffb347','ffe9a6','ffab77']),.262+.637*sin(pi*t)**.731-.127*pleat+.087*sin(z))
    s.grid(q,c,PETAL,.24,nap=nap(47,.032,.00186,.224,4) if quality else None)
    u=np.linspace(0,tau,15)
    for j in [0,-1]:
        tube(q[j],.068*r,'fbc982',HEM,.181,sides=5,cap=False)
    if quality:
        for k in range(3,31,6):
            tube(q[:,k],.021*r,'ffcf89',HEM,.137,sides=4)
    # Fine brushed tassel and two short leaves.
    m=np.linspace(0.,1.,9)
    tube(p+r*v3(.17*m+.21*m*m,.231*sin(m*2.56),-1.16-.863*m),.041*r,'d69568',HEM,.143,sides=4)
    puff(p+r*np.array([.385,.127,-2.03]),(.075*r,.072*r,.203*r),'ffc579',STARLET,.149,steps=8)
    haze(p,r*4.95,.593,0,rand())
seed(9072)
idx=0
for i in range(325):
    a=rnd(-pi,pi)
    d=rnd(8.82,25.61)
    x=1.17+d*sin(a);y=4.41+d*cos(a)
    if -8.31<x<9.66 and -7.12<y<14.364:continue
    q=rnd(4.02,13.44)
    if rand()<.16:q+=3.87
    pod(np.array([x,y,q]),rnd(.054,.187)*(1.+.187*(d/20.)),idx,d<13.5)
    idx+=1
# Some closer lights thread through the gap beside the log. The pilot can
# see these rise past the ropes during the final glide.
for j in range(32):
    y=rnd(-.61,10.26)
    x=midline(y)+pick([-1,1])*rnd(1.19,3.966)
    if 1.3<x<6.61 and y>7.24:continue
    z=rnd(.465,3.18)
    pod(np.array([x,y,z]),rnd(.039,.091),500+j,True)
# One close seed drifts into Pip's cupped hand and leaves on a wingbeat.
# Keep this separate from the background lanterns so the game can follow
# the hand joint even when the rider banks.
seed(13132)
p=np.array([-.363,8.153,6.721])
s.group('Dawn',p)
r=.091
t=np.linspace(0.,1.,32)[:,None]
z=np.linspace(0.,tau,73)[None,:]
a=z+.274*t
pleat=.5+.5*cos(z*6.)
width=(.069+.794*sin(pi*t)**.597)*(1.+.16*pleat)
q=p+r*v3(width*cos(a),width*sin(a),2.197*(t-.488)+.197*pleat*sin(pi*t))
c=grade('ba442f','ffdc86',.19+.761*sin(pi*t)**.87-.163*pleat+.073*sin(5*z))
s.grid(q,c,PETAL,.123,nap=nap(11676,.021,.00155,.438,6))
for k in range(6,72,12):
    cord(q[:,k],.0031,'ffd595',HEM,.071,turn=.047,count=3,sides=5,nap=nap(5639,.013,.00136,.28))
    for j in [9,15,21]:
        puff(q[j,k],(.0048,.0047,.0062),'fff7df',STARLET,.053,steps=8)
for k in range(0,72,12):
    u=np.linspace(0,1,17)
    th=tau*k/72+.141
    px=(.008+.079*u)
    pts=p+v3(px*cos(th+.14*u),px*sin(th+.14*u),-.098+.047*u**1.1+.009*sin(u*tau))
    tube(pts,.003+.017*sin(u*pi)**.826,'eb7631',HEM,.081,sides=10,nap=nap(3180,.021,.00115,.265))
cord(p+spline([[.0,.0,-.094],[.006,.006,-.126],[.013,.014,-.154],[.0,.0,-.173]],24),.0049,'f0ad54',HEM,.094,turn=.036,count=3,sides=4)
puff(p+[0.,0.,-.162],(.009,.009,.016),'ffe8a1',STARLET,.081,steps=10)
haze(p,.437,.528)
s.export()
