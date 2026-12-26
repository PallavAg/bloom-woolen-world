"""Satsuma and Pippin. Two orange-filled wool carp and their spun spray."""
from loom import *
seed(8339)
s=Loom('Brook')
nap=dict(density=9320,width=.00139,length=.021,steps=5,lift=.28,fuzz=.12)
frill=dict(density=7013,width=.00164,length=.018,steps=5,lift=.29)
# Nose at +Y. Each tail is joined to the felt body by a small pivot.
for fish in range(2):
    orange,light,berry=(('f16821','ffa42c','b62b23') if not fish else ('ec9426','ffd561','d64923'))
    cream='fff0bc'
    s.group('Koi%d'%fish,[0,0,0])
    def here(v,a):
        # Ribbed along the spine with a fuller cheek at the front.
        b=np.cos(v)*(.95+.32*np.sin(v))
        return v3(.126*b*np.cos(a),.261*np.sin(v),.155*b*np.sin(a)+.021*np.sin(v))
    v=np.linspace(-pi*.5+.001,pi*.5-.001,60)[:,None]
    a=np.linspace(0,tau,85)[None,:]
    shell=here(v,a)
    y=shell[...,1];z=shell[...,2];x=shell[...,0]
    base=grade(berry,orange,smooth(-.24,.017,y))
    hot=grade(light,orange,smooth(.019,.146,z))
    base=mix(base,hot,smooth(-.075,.043,y)[...,None])
    base=mix(base,rgb(cream),smooth(-.051,-.098,z+sin(y*22.)*.009)[...,None])
    # Cream piebald patches run over the crown and around the belly.
    b=sin(a+fish*.4)*.041+.016*cos(4.7*a)+.013*sin(7.31*a)
    white=1.-smooth(.031,.045,abs(y+b+.031))
    white+=1.-smooth(.022,.034,abs(y-.173+.044*sin(a-.74))+np.maximum(0.,.12-z))
    base=mix(base,rgb('ffe3a5'),np.minimum(1.,white)[...,None])
    s.grid(fleecy(shell,.0042,24,.419),base,FELT,.204,flip=True,nap=nap)
    # The gills are embroidered, with a loop of ivory thread on each scale.
    for j in [-1,1]:
        def flank(v,a,relief=.0):
            r=here(v,np.where(j>0,a,pi-a))
            r[...,0]+=j*relief
            return r
        eye=flank(.7,.19,.0012)
        s.puff(eye,[.019,.034,.034],'fdefaf',CORD,.055,steps=21,bump=.001)
        s.puff(eye+[.009*j,.003,.003],[.019,.028,.027],'311923',SKIN,.084,steps=21)
        s.puff(eye+[.026*j,.007,.013],[.0047,.0066,.0062],'fff7d6',LINEN,.106,steps=12)
        s.puff(flank(.747,-.138,.0),[.009,.028,.017],'eb4e26',COAT,.133,steps=14)
        u=np.linspace(-.57,.489,25)
        s.cord(flank(.42-.128*cos(2.96*u),u,.0036),.0056,'ba361d',CORD,.057,turn=.046,sides=5)
        for h in [-.47,.51]:
            s.tube(flank(.224+.044*cos(u*6.),u*.331+h,.002),.0045,cream,CORD,.054,sides=6)
        for k in range(3):
            for l in range(3):
                v0=-.699+k*.239+.04*(l%2)
                a0=(l-1)*.416+.31
                u=np.linspace(-1.36,1.36,13)
                s.tube(flank(v0-.083*cos(u),a0+.148*sin(u),.003),.00396+.0011*sin(u),pick(['ffcb6a','ffd07a','ffe999']),CORD,.067,sides=6)
        # Fleshy red pectoral fins with three embroidered rays.
        root=flank(.10,-.126,-.024)
        for t in range(3):
            p=root+np.array([j*(.076-.009*t),-.046-.017*t,.013-.024*t])
            axis=p-root
            s.puff(p,[.073,.033,.019],pick(['e6521f','f47725','ec5721']),COAT,.11,
                   rot=rotate(.341,-.13*j,-.64*j),steps=20,bump=.00171,nap=frill)
            s.tube(spline([p-axis*.601,p+[0,0,.0187],p+axis*.703],12),.0037,'ffbb51',CORD,.083,sides=6)
    mouth=np.linspace(0,tau,21)
    s.tube(v3(.033*cos(mouth),.257+.002*sin(mouth),.010+.014*sin(mouth)),.006,'cc461a',CORD,.083,sides=7)
    for k in range(4):
        s.puff([0,.055-k*.049,.161-.012*k],[.016,.027,.048],pick([berry,'f07520']),COAT,.113,
               rot=rotate(.639,0.,.04),flat=.827,steps=16,bump=.0016,nap=frill)
    joint=[0.,-.183,-.008]
    s.group('Fan%d'%fish,joint)
    # Forked felt fan, shaped and rolled round a hem of contrasting thread.
    for j in [-1,1]:
        def lobe(v,a):
            dist=.177*v+.023*sin(v*pi)
            width=(.026+.056*v**.5)*np.maximum(.003,1.-v**6)**.333
            return v3(.035*sin(v*pi)*j+.023*cos(a)*(1.-.728*v),-.192-dist-j*width*.27*sin(a),
                      -.012+j*(.019+.126*v)+width*sin(a))
        t=np.linspace(0,1,31)[:,None]
        a=np.linspace(0,tau,34)[None,:]
        tone=grade(berry,orange,smooth(.0,.58,t)+np.zeros_like(a))
        tone=mix(tone,rgb('ffc256'),smooth(.814,.948,t)[...,None])
        s.grid(lobe(t,a),tone,COAT,.158,nap=frill)
        for side in (0,pi):
            for f in [-.91,0.,.91]:
                u=np.linspace(.172,.919,17)
                s.tube(lobe(u,side+f)+[.002*cos(side),0,0],.0031,'ffdd79',CORD,.043,sides=5)
# Each drop is a small hand-rolled thread with an off-centre specular stitch.
for i in range(4):
    s.group('Spray%d'%i,[0,0,0])
    for j in range(21):
        a=j*2.399963+rnd(-.229,.219)
        height=rnd(.089,.452)
        d=rnd(.166,.532)*(1.29-.96*height)
        p=[d*cos(a),d*sin(a),height]
        r=rnd(.011,.029)
        c=pick(['4dcab1','7ad5c3','b6efe0','fff0b9','f6f0c1'])
        s.puff(p,[r,r,r*1.69],c,23,.126,steps=10,taper=.311,rot=rotate(-.36*sin(a),.36*cos(a)))
    s.group('Foam%d'%i,[0,0,0])
    for j in range(13):
        t=(np.linspace(.021,.941,17)+j)*tau/13.
        d=1.+.034*sin(t*6.83+i)
        s.cord(v3(d*cos(t),d*sin(t),.013*sin(t*12.-j)),.0184+.004*cos(t*11.),
               pick(['b5edcf','77dac2','d6f5df']),22,.13,sides=5,turn=.169)
def seeds(parent,where,k,colors):
    for j in range(26):
        parent.group(where+str(j),[0.,0.,0.])
        c=pick(colors)
        if j%4==3:
            parent.puff([0,0,0],[.019,.017,.021],c,k,.131,steps=10,bump=.001)
        else:
            parent.puff([0,0,0],[.028,.053,.012],c,k,.146,steps=12,
                shape=lambda x,u,v:x+v3(0.,0.,5.*x[...,1]**2),bump=.0017)
            parent.tube(spline([[0,-.041,.016],[0,.012,.013],[0,.043,.018]],8),.0021,'fff2bf',k,.129,sides=4)
seeds(s,'Flake',24,['f97730','fcad2f','e79183','ffe592','fff3df','d298d8'])
s.export()
b=Loom('Breezes')
seeds(b,'Glow',57,['fff2c0','ffd376','fbbe63','ff9045','ffaf51'])
# Loose specks of light peel off Luna's velvet wing tips. Four pairs of
# curved stitches, long in the direction of flight, instead of flat cards.
for j in range(32):
    b.group('Ribbon'+str(j),[0,0,0])
    u=np.linspace(0.,1.,9)
    b.tube(v3(.002*sin(u*tau),.082*(u-.5),.015*sin(u*pi)),.0046+.0087*sin(u*pi)**.68,pick(['ffca6f','fff8bd','fdebb3','98e0d3']),58,.043,sides=6)
b.export()
# The editable fish and the four sets of foam/spray share the game's origins.
from atelier import populate,scene,light,shot,save
from mathutils import Quaternion
poses,pieces=populate('Brook')
for name,obj in pieces.items():
    if name.startswith(('Flake','Spray','Foam')):
        obj.hide_render=True
        for mesh in obj.children:
            mesh.hide_set(True)
    else:
        i=int(name[-1])
        shift=np.array([.014*i,-.57*i,-.067-.098*i])
        obj.location=poses[name]+shift
        if name.startswith('Fan'):
            for f in range(1,50):
                obj.rotation_quaternion=Quaternion((0.,0.,1.),.462*sin((f-1)*tau/12.+i))
                obj.keyframe_insert(data_path='rotation_quaternion',frame=f)
scene.frame_start=1;scene.frame_end=49;scene.frame_set(1)
light('Window',(-1.29,.241,1.6),(0,0,0),1.36,93.,(1.,.72,.45))
light('Reflection',(1.63,1.39,.92),(0,0,0),2.,41.,(.72,.84,1.))
shot((1.59,.092,.427),(0,-.397,-.025),39.)
save('Brook')
