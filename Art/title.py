"""A small, sewn wool title while the Mac application warms its shaders."""
from atelier import *
s=Loom('Title')
seed(11027)
loose=dict(density=7702,length=.046,width=.00195,lift=.33,steps=7)
thin=dict(density=5140,length=.028,width=.0018,lift=.285,steps=6)
s.group('A little piece of twilight')
x,y=np.meshgrid(np.linspace(-2.72,2.72,142),np.linspace(-1.5,1.5,91))
v=v3(x,y,.0041*sin(3.*x-4.*y)+.009*sin(x*1.41+1.02)*cos(6.8*y))
c=grade('0b2637','135264',.08+.75*np.exp(-((x+.57)**2*.39+(y+.27)**2*.51))+.17*wobble(v,7.,.32))
s.grid(v,c,FELT,.38,loop=False,nap=dict(density=5957,length=.047,width=.00262,lift=.24,steps=6))
u=np.linspace(0,tau,2049)
seam=v3(2.353*spow(cos(u),.146),1.136*spow(sin(u),.247),.015)
curve=distances(seam)
for j in range(89):
    t=np.linspace(0.,1.,11)
    p=(j+t*rnd(.48,.648))/89.
    a=np.column_stack([np.interp(p*curve[-1],curve,x) for x in seam.T])
    a[:,2]+=.011*sin(t*pi)
    s.cord(a,.00734,pick(['619a94','70adab','57848a']),TWINE,.12,turn=.134,count=2,sides=5)
s.group('Bloom')
def script(nodes,r=.073,dye='ffedc5',lift=.075):
    k=spline(nodes,1+len(nodes)*27)
    lengths=distances(k)
    t=np.linspace(0.,1.,int(108*lengths[-1])+3)
    p=np.column_stack([np.interp(t*lengths[-1],lengths,x) for x in k.T])
    a=np.column_stack([p,lift+.0032*sin(t*16.)])
    a[:,1]+=.0032*sin(t*23.91+.43)
    amp=(1.+.021*sin(17.*t-.951)+.019*sin(39.*t))*(.899+.101*sin(pi*t)**.34)
    s.cord(a,r*amp,dye,TWINE,.12,turn=.493,count=3,sides=11,nap=loose)
    for end in (a[0],a[-1]):
        s.puff(end,(r*.84,r*.91,r*.836),dye,COAT,.17,steps=24,bump=.0018,nap=thin)
def oval(x,y,angle,rx=.257,ry=.326):
    u=np.linspace(.1,tau+.1,112)
    k=np.array([rx*cos(u),ry*sin(u),.003*sin(3*u+.17)])
    p=(rotate(0,0,angle)@k).T+[x,y,.076]
    s.cord(p,.078,'ffebc0',TWINE,.16,turn=.502,count=3,sides=11,nap=loose)
# A capital B with a little loop on the baseline, an upright l, two
# generous round counters and a final m with a long turned-up tail.
script([(-1.818,-.476),(-1.832,-.047),(-1.832,.277),(-1.802,.551)],.086)
script([(-1.944,.462),(-1.725,.568),(-1.465,.555),(-1.322,.428),(-1.338,.235),(-1.553,.115),(-1.773,.094)],.081)
script([(-1.681,.081),(-1.372,.052),(-1.235,-.113),(-1.294,-.362),(-1.545,-.482),(-1.861,-.462)],.085)
script([(-.975,.619),(-.990,.364),(-1.01,-.113),(-.995,-.381),(-.914,-.472),(-.83,-.426)],.075)
oval(-.423,-.139,-.13,.231,.323)
oval(.285,-.11,-.092,.248,.323)
script([(.807,-.459),(.803,-.205),(.816,.174)],.073)
script([(.827,-.10),(.925,.123),(1.088,.185),(1.239,.079),(1.249,-.164),(1.232,-.436)],.076)
script([(1.262,-.085),(1.37,.135),(1.532,.162),(1.646,.042),(1.656,-.279),(1.738,-.401),(1.89,-.356)],.079)
s.group('Morning daisy')
def leaf(p,a,r):
    def taper(q,u,v):
        q[...,1]*=.89+q[...,0]*.78
        q[...,2]+=.105*abs(q[...,1])+q[...,0]**2*.674
        return q
    s.puff(np.array(p)+(rotate(0,0,a)@np.array([r,0.,0.])),(r,.42*r,.188*r),pick(['489f7d','82ac64','72b587']),COAT,.17,steps=27,power=1.17,rot=rotate(0,-.078,a),bump=.00255,nap=thin,shape=taper)
    q=np.linspace(.02,1.64,18)
    s.tube(np.array(p)+(rotate(0,0,a)@v3(q*r,0.,r*(.19+.125*q)).T).T,.0049,'b6cc78',CORD,.1,sides=5)
for a in (2.85,.58):leaf((-.035,.457,.052),a,.163)
leaf((-.127,.508,.035),2.22,.117)
def bloom(p,r):
    p=np.array(p)
    for j in range(8):
        a=j*tau/8+rnd(-.052,.038)
        s.puff(p+r*np.array([.61*cos(a),.61*sin(a),.02*(j%3)]),r*np.array([rnd(.403,.482),rnd(.219,.252),.141]),
               pick(['fff1cb','feeab6','fff3bf']),COAT,.15,steps=24,rot=rotate(.196,-.061,a),bump=.0029,rate=19.,nap=thin)
    s.puff(p+[0.,0.,.14*r],r*np.array([.43,.42,.32]),'ef8216',COAT,.18,steps=31,bump=.0042,rate=47,nap=loose)
bloom((.014,.637,.119),.283)
s.group('The loose end')
u=np.linspace(0,1,131)
q=v3(-1.29+2.57*u,-.683-.079*sin(u*pi)+.028*sin(u*6.28),.038+.003*cos(6.*u))
s.cord(q,.01421,'f59941',CORD,.12,turn=.142,sides=7,nap=thin)
for sign in (-1,1):
    for j in range(3):
        p=[1.386*sign+.089*j*sign,-.754+(.057 if j==1 else .015*j),.046]
        s.puff(p,(.038,.033,.031),pick(['eb963b','da6427','d75335']),COAT,.105,steps=17,nap=thin)
s.export()
populate('Title')
scene.name='One little walk'
scene.render.resolution_x=1120;scene.render.resolution_y=560
scene.cycles.samples=72
scene.cycles.use_denoising=True
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGB'
hair.node_tree.nodes.get('Principled BSDF').inputs['Sheen Weight'].default_value=.18
scene.view_settings.look='AgX - High Contrast'
folder=root/'Content/Splash';folder.mkdir(parents=True,exist_ok=True)
scene.render.filepath=str(folder/'Splash.png')
scene.render.threads_mode='FIXED';scene.render.threads=8
light('Back left',(-3.55,3.27,3.88),(0.,0.,.1),2.62,711.,(1.,.785,.53))
light('Bounce',(1.33,-1.88,3.66),(0.,0.,.1),3.05,145.,(.824,.937,1.))
c=shot((0.,0.,6.5),(0.,0.,0.),49.)
c.data.type='ORTHO';c.data.ortho_scale=4.976
save('Title')
bpy.ops.render.render(write_still=True)
