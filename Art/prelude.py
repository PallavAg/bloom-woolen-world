"""The first thread. A hank of ivory wool rolls up its name, then lays the trail.

All surfaces, down to the binder threads and the nap on the wool, are geometry.
Blender builds the editable study. Unreal rolls it up along the stored axes.
"""
from atelier import *
seed(12120)
loose=dict(density=5750,length=.041,width=.00242,lift=.304,steps=6,fuzz=.156)
fine=dict(density=2360,length=.029,width=.0021,lift=.32,steps=5,fuzz=.14)
soft=dict(density=1620,length=.049,width=.00251,lift=.384,steps=6)
skein=dict(density=3600,length=.036,width=.00236,lift=.363,steps=6,fuzz=.163)

class Sampler(Loom):
    trace=None
    pin=0
    def axis(self,key,q):
        self.trace=np.array(q)
        self.pin=1
        self.group(key)
    # Near a rounded petal's two poles, offsetting individual meridians
    # along their normals can open a pinhole. Close each end with a single
    # averaged point and gently blend the normals across the little cap.
    capping=False
    def puff(self,*args,**kw):
        self.capping=True
        try:return super().puff(*args,**kw)
        finally:self.capping=False
    def grid(self,x,*args,**kw):
        if self.capping:
            for i,j in [(0,1),(-1,-2)]:
                center=x[i,:-1].mean(axis=0)
                x[i]=center+(x[j]-x[j,:-1].mean(axis=0))*.0001
            ns=normal_grid(x,True)
            for i,j in [(0,1),(-1,-2)]:
                tip=unit(ns[j,:-1].mean(axis=0))
                ns[i]=tip
                ns[j]=unit(.72*ns[j]+.28*tip)
            kw['normals']=ns
        nap=kw.pop('nap',None)
        v,f=super().grid(x,*args,**kw)
        if self.trace is not None:
            p=self.trace
            if len(x) in (len(p),len(p)+2):
                stamp=np.column_stack([p,np.linspace(0,1,len(p))])
                if len(x)>len(p):stamp=stamp[[0,*range(len(p)),len(p)-1]]
                v[:,10:14]=np.repeat(stamp,x.shape[1],axis=0)
            else:
                i=0 if np.linalg.norm(p[0]-v[:,:3].mean(axis=0))<np.linalg.norm(p[-1]-v[:,:3].mean(axis=0)) else -1
                v[:,10:14]=[*p[i],float(i<0)]
        v[:,9]=float(self.pin)
        if nap:self.curl(v,f,**nap)
        return v,f
s=Sampler('Prelude')

# Three marled plies with thin helices running against their twist. The fine
# ridges follow the locks through the bends and pick up separate shadows.
def script(key,nodes,r=.084,lift=.08,loop=False,slim=.0):
    k=spline(nodes,1+len(nodes)*47,closed=loop)
    lengths=distances(k)
    t=np.linspace(0.,1.,int(141*lengths[-1])+3)
    p=np.column_stack([np.interp(t*lengths[-1],lengths,x) for x in k.T])
    if key.startswith('B '):
        p[:,0]=-.081+p[:,0]-.047*(p[:,0]+1.62)
    a=np.column_stack([p,lift+.0061*sin(t*18.85)])
    a[:,1]+=.0027*sin(t*25.133+.43)
    amp=(1.+.021*sin(18.85*t-.951)+.018*sin(37.7*t))
    if not loop:amp*=.791+.209*np.maximum(0.,sin(pi*t))**.31
    rad=r*amp*(1.-slim*smooth(.09,.886,t))
    s.axis(key,a)
    s.tube(a,rad*.628,'da9650',CORD,sides=8)
    A,B,_=basis(a,[0,0,1])
    turns=lengths[-1]/(r*5.52)
    if loop: turns=round(turns*3.)/3.
    spin=t*tau*turns+.048*sin(t*25.133)+.317
    for j,dye in enumerate(('ffe8bc','ffe2ac','fff2d4')):
        angle=spin+tau*j/3.
        out=cos(angle)[:,None]*A+sin(angle)[:,None]*B
        ply=a+out*(rad*.533)[:,None]
        radius=rad*(.549+.018*sin(spin*2.+j))
        s.tube(ply,radius,dye,TWINE,sides=13,nap=loose,bump=.0014,rate=63)
        u,v,_=basis(ply)
        for m in range(9):
            b=tau*m/9.-spin*1.42+.09*sin(spin*2.+.927*m)
            fibre=ply+(u*cos(b)[:,None]+v*sin(b)[:,None])*(radius*.987)[:,None]
            s.tube(fibre,rad*rnd(.038,.060),rgb(dye)*rnd(.88,1.05),CORD,sides=4)
    if not loop:
        for i in [0,-1]:
            s.puff(a[i],rad[i]*.99,'ffe7bb',COAT,steps=21,nap=loose,bump=.0021)
def oval(key,x,y,angle,rx=.265,ry=.34):
    u=np.linspace(.18,tau+.18,28,endpoint=False)
    k=np.array([rx*(1.+.032*sin(3*u))*cos(u),ry*sin(u),0*u])
    p=(rotate(0,0,angle)@k).T+[x,y,0.]
    script(key,p[:,:2],.084,.086,True)

# The B has an overhand knot and a softly turned foot. The l is a loose
# loop, the o's are sisters, and the m ends in a little upturned foot.
script('B stem',[(-2.019,-.478),(-2.003,-.107),(-1.993,.235),(-1.965,.566)],.099,.063)
script('B crown',[(-2.164,.427),(-2.039,.586),(-1.786,.682),(-1.499,.635),(-1.366,.482),(-1.385,.267),(-1.567,.117),(-1.828,.074)],.089,.145)
script('B foot',[(-1.831,.069),(-1.624,.073),(-1.375,-.01),(-1.285,-.212),(-1.384,-.402),(-1.647,-.505),(-1.885,-.504),(-2.055,-.437)],.094,.117)
script('Loop',[(-1.061,.079),(-.924,.223),(-.797,.484),(-.823,.662),(-.957,.691),(-1.065,.499),(-1.09,.19),(-1.103,-.227),(-1.063,-.411),(-.971,-.461),(-.897,-.418)],.071,.109,slim=.023)
oval('Butter',-.463,-.11,-.122,.25,.354)
oval('Honey',.298,-.086,-.123,.256,.356)
script('m upright',[(.851,-.451),(.876,-.158),(.91,.202)],.082,.069)
script('m first',[(.89,-.103),(1.015,.147),(1.184,.211),(1.301,.093),(1.28,-.173),(1.261,-.434)],.084,.105)
script('m last',[(1.289,-.091),(1.418,.169),(1.605,.199),(1.705,.057),(1.671,-.266),(1.715,-.432),(1.839,-.435),(1.911,-.374)],.089,.102,slim=.134)
s.trace=None
s.pin=0

# The same little flower is carried into the second world.
def leaf(p,a,r,dye=None,fold=.23):
    p=np.array(p)
    def taper(q,u,v):
        q[...,1]*=1.-q[...,0]*.21/r
        q[...,2]+=(np.abs(q[...,1])*.291+q[...,0]**2*fold/r)
        return q
    rot=rotate(0,-.047,a)
    s.puff(p+rot@np.array([r,0.,0.]),(r,.442*r,.204*r),dye or pick(['62a280','94ad54','6fbd95']),
           COAT,steps=27,power=1.27,rot=rot,bump=.0024,nap=fine,shape=taper)
    u=np.linspace(.0,1.,25)
    x=u*r*1.836
    tip=(x/r-1.)*r
    pts=p+(rot@v3(x,0.,r*.213*np.sqrt(1.-(u-.5)**2*3.7)+tip*tip*fold/r+.003).T).T
    s.cord(pts,r*(.027-.015*u),'b2c169',CORD,turn=r*.49,sides=5)
def bloom(p,r,tone=0,count=8,angle=0.):
    p=np.array(p)
    hues=[('fff3d5','ffedc1','fce5b6'),('ff734e','dc4536','ec533c'),('ffb449','ffa436','f47735'),('d99ebe','bc75a3','e6969e')]
    face=rotate(.156*sin(17*p[1]),-.23*sin(2.*p[0]),angle)
    for j in range(count):
        a=j*tau/count+rnd(-.053,.056)
        s.puff(p+r*(face@np.array([.607*cos(a),.607*sin(a),.035*(j%3)])),r*np.array([rnd(.417,.485),rnd(.216,.256)*(8./count)**.84,.158]),
               pick(hues[tone]),COAT,.15,steps=24,rot=face@rotate(.165,-.077,a),bump=.00271,rate=29.,nap=fine)
    s.puff(p+r*face[:,2]*.168,r*np.array([.393,.391,.303]),'e68a25' if tone==0 else '823c25',COAT,steps=26,bump=.0036,rot=face,nap=fine)
    for j in range(15 if r>.18 else 8):
        th=j*2.39996
        v=.084*sqrt(.3+j)
        q=p+r*(face@np.array([v*cos(th),v*sin(th),.462-.97*v*v]))
        s.puff(q,r*rnd(.052,.085),pick(['ffc447','ffb23a','ffd362']) if tone!=2 else pick(['ba5e21','68272c']),FELT,steps=9,rows=7)
s.group('Morning daisy',(.013,.711,.128))
leaf((-.022,.629,.059),2.9,.192,'78ab68')
leaf((.086,.521,.044),.26,.168,'509f7c')
bloom((.013,.711,.128),.291,angle=.38)

# Single hero ball. Cross-wind the hank in broad bands, closing the gaps
# with a plush, slightly darker core. Change the pitch after each pass.
def bobbin(c,r):
    s.group('Bobbin',c)
    s.pin=-8
    core=np.array(c)
    s.puff(c,r*.933,'d5a66c',COAT,steps=42,bump=r*.019,nap=soft)
    for i,(pos,alpha,bias) in enumerate([(.09,.67,.024),(-.14,-.74,-.285),(.173,1.145,.292),(-.162,-.53,.137),(.136,.718,-.299)]):
        az=rotate(.0,.087,alpha)@rotate(pos,0.,0.)
        for j in range(10 if i<4 else 8):
            b=(j-4.5)*.118+bias
            t=np.linspace(0,tau,161)
            tilt=b+.042*sin(2*t+i+.11*j)+.005*cos(9.*t+.42*j)
            radius=r*(.838+.049*i+.007*cos(3*t+i)+.006*sin(5*t+j*.19))
            arc=v3(cos(t)*cos(tilt),sin(tilt),sin(t)*cos(tilt))
            p=core+(arc@az.T)*radius[:,None]
            col=rgb(pick(['fee8b4','ffedc9','fff2d5','ffecd2']))*rnd(.923,1.035)
            s.cord(p,r*.061,col,TWINE,.13,turn=r*.47,sides=8,nap=skein if i>0 else None)
    # A continuous winding below the cross-bands. A turn of the ball
    # should never expose the stuffing between two diagonals.
    state=random.getstate()
    lat=np.linspace(-1.535,1.535,2987)
    t=(lat+1.535)*56.85
    spiral=v3(cos(lat)*cos(t),sin(lat),cos(lat)*sin(t))
    layer=core+(spiral@rotate(.48,.36,1.437).T)*(r*.931)
    s.cord(layer,r*.056,'efd5a8',TWINE,.128,turn=r*.44,sides=7)
    random.setstate(state)
bobbin((2.393,-.768,.332),.429)
# Soft terraces. Graded blue-green nap sits on each raised bank. Tiny clumps
# and sprigs develop into full-sized felt plants as the ball starts to move.
for i,(base,h,dye) in enumerate([(-1.057,-.287,'3a6973'),(-1.289,-.109,'35776b'),(-1.501,.178,'205667'),(-1.79,.413,'0d3b4a')]):
    s.pin=-2-i
    s.group('Bank %d'%i)
    def shape(x):
        return base+.327*(x/3.42)**2+.168*sin(1.479*x+1.79*i)+.051*sin(3.36*x+1.358*i)-.039
    x=np.linspace(-4.27,4.27,320)
    row=np.linspace(-.28,1.5,43)
    X,Y=np.meshgrid(x,row)
    Z=h+.115*sin(Y*4.33)+.041*cos(2.47*X+i)
    m=v3(X,shape(X)-Y*Y+.02,Z-.068*(Y-.63)**2)
    m=fleecy(m,.022,5.6,.82*i,loop=False)
    s.grid(m,dye,COAT,loop=False,flip=True,nap=dict(density=1954,length=.054,width=.00233,lift=.372,steps=5,mask=lambda p,n:(p[:,1]>-2.116).astype(float)))
    for j in range(11):
        p=rnd(-3.483,3.483)
        if abs(p)<1.992:continue
        r=rnd(.091,.287)
        s.puff((p,shape(p)-.591*r,h+.179),(r*1.2,r,r*.683),pick(['46958c','449984','2d716a','70945e','295e65','7b985b']),
               COAT,steps=24,nap=soft,bump=r*.033)
# A loose bouquet frames each side. No cord spans the field of view.
def stem(a,b,width=.015):
    a,b=np.array(a),np.array(b)
    m=(a+b)*.5+[rnd(-.121,.121),rnd(-.04,.04),rnd(-.025,.025)]
    p=spline([a,m,b],42)
    s.cord(p,width,'72954c',CORD,turn=.173,sides=6,nap=fine)
    return p
def spike(root,tip,w,dyes=('744970','a479a1','ce9fbc')):
    p=stem(root,tip,w*.183)
    a=np.arctan2(*(p[-1]-p[0])[1::-1])
    for j,k in enumerate(range(19,42,3)):
        h=j/8.
        spin=a+(.504-.244*h)*(-1 if j%2 else 1)
        r=(1.-.25*h)*w
        q=p[k]+r*np.array([.621*cos(spin),.621*sin(spin),.293+.073*(j%2)])
        s.puff(q,(r*1.193,r*.597,r*.56),grade(dyes[0],dyes[-1],.22+.7*h),COAT,steps=17,rot=rotate(0.,-.154,spin),nap=fine,bump=.0029)
def sprig(origin,tip,dyes):
    p=stem(origin,tip)
    a=np.arctan2(*(p[-1]-p[0])[1::-1])
    for j,k in enumerate(range(12,42,5)):
        leaf(p[k],a+(-1 if j%2 else 1)*(.916-.065*j),.182-.012*j,dyes[j%len(dyes)])
    leaf(p[-1],a-.032,.119,dyes[-1])
for side in [-1,1]:
    s.pin=-6 if side<0 else -7
    s.group('Hedgerow '+('L' if side<0 else 'R'))
    sprig((3.003*side,-1.355,-.106),(3.168*side,.671 if side<0 else .474,-.06),['37887d','4f9679','9eaf63','679a67'])
    sprig((2.952*side,-1.323,.097),(2.611*side,.172 if side<0 else .297,.001),['99b462','5d9973','a7b769','4d9a80'])
    spike((3.14*side,-1.118,.018),(2.601*side,.646 if side<0 else .962,-.09),.122)
    spike((3.24*side,-1.341,.003),(2.892*side,.473 if side<0 else .813,-.087),.094,('825574','a985a7','de9bb0'))
    for j in range(13):
        x=rnd(1.523,3.592)
        y=rnd(-1.588,-1.19)+.145*(x-1.522)/2.17
        if side>0 and abs(x-2.393)<.532:y-=.21
        basepoint=(x*side,y,.119)
        leaf(basepoint,rnd(.73,2.747),rnd(.097,.248),pick(['4c947d','638f57','3e765b','679c71','4f956b']))
        # Pull a real length of stem back behind the velvet cushion.
        s.tube(spline([(x*side,y-.468,.056),(x*side+.021,y-.217,.062),basepoint],21),.014,'436548',CORD,sides=6)
    for x,y,z,r,k in ([(2.991,-.296,.161,.317,1),(2.471,-.645,.178,.238,0),(3.271,.254,.041,.153,2),
                         (2.859,.227,.024,.144,0),(2.631,.192,.119,.08,2),(1.809,-.862,.032,.113,2),
                         (1.589,-.924,.03,.092,0),(3.24,-.799,.41,.202,3),(2.033,-1.224,.417,.139,1)]
                       if side<0 else [(3.023,-.259,.226,.257,0),(3.31,.437,.152,.201,1),(2.498,.451,.083,.096,2),
                                         (2.682,.068,.046,.175,1),(2.303,.112,.04,.094,0),(1.727,-.928,.043,.136,3),
                                         (1.506,-1.043,.026,.089,2),(3.334,-.674,.314,.203,2),(2.979,-1.083,.476,.159,1)]):
        plant=(x*side,y,z-.051)
        stemline=stem((x*side+.213*side,min(-1.471,y-.304),z-.274),plant,.0145)
        if (side>0 and x in (2.498,2.303)) or (side<0 and x==3.271):
            py_state,np_state=random.getstate(),np.random.get_state()
            for index,direction in [(26,.68),(31,2.41)]:
                leaf(stemline[index],direction,.117 if index==26 else .101,'659963' if index==26 else '96aa56')
            random.setstate(py_state)
            np.random.set_state(np_state)
        bloom((x*side,y,z),r,k,8 if k==0 else 6,rnd(-.4,.49))
    for j in range(9):
        x=rnd(2.59,3.77)
        y=rnd(-1.8,-1.269)
        z=rnd(.859,1.116)
        s.puff((side*x,y-.091,z),(rnd(.132,.33),.188,.141),pick(['12344b','143449','195251','356867']),COAT,steps=25,bump=.006,nap=soft)
    bloom((3.155*side,-1.135 if side>0 else -1.194,.969),.191 if side>0 else .295,2 if side>0 else 1,6)

# A tiny tomato-coloured wool butterfly folded at the top of the capital.
s.pin=-11
perch=(-1.841,.791,.163)
s.group('Fritillary',perch)
p=np.array(perch)
s.puff(p,(.028,.078,.029),'5c2b28',CORD,rot=rotate(0,0,-.48),nap=fine)
for j in [-1,1]:
    a=1.08+j*.304
    s.tube([p+np.array([cos(a)*l,sin(a)*l,.01+l*.25]) for l in np.linspace(.0,.147,12)],.006,'693923',CORD,sides=5)
    s.puff(p+np.array([cos(a)*.147,sin(a)*.147,.048]),.013,'f1b449',FELT,steps=13)
    s.group('Wing '+('L' if j<0 else 'R'),perch)
    for a,d,length,w,dye in [(1.144-1.283*j,.091,.083,.060,'c24932'),(1.099-.741*j,.134,.144,.077,'ff7033')]:
        rot=rotate(.19*j,-.257,a)
        c=p+rot@np.array([d,0.,0.])
        s.puff(c,(length,w,.028),dye,COAT,steps=23,bump=.0029,rot=rot,nap=fine)
        s.puff(c+rot@np.array([.439*length,0.,.028]),(.032,.017,.011),'ffdd8b',COAT,rot=rot,steps=16)
        for i in (-1,1):
            s.puff(c+rot@np.array([.219*length,.558*w*i,.023]),(.011,.009,.006),'ffe3a2',COAT,rot=rot,steps=9)
s.pin=-9
for j,(x,y,r) in enumerate([(-2.62,1.262,.055),(-1.17,1.257,.036),(-.568,.866,.071),(-.324,1.387,.031),
                            (.637,1.2,.059),(1.184,.695,.081),(1.63,.924,.034),(2.079,.563,.041),
                            (2.32,1.383,.071),(-2.39,-.196,.041),(-.681,-.793,.031),(.81,-.805,.044)]):
    z=rnd(-.327,-.094)
    s.group('Starlight %02d'%j,(x,y,z))
    for a,q1 in ((.07,1.28),(pi/2,.82)):
        v=np.linspace(-1,1,17)
        s.tube(v3(x+q1*r*v*sin(a),y+q1*r*v*cos(a),z+.051*r*cos(pi*v)),r*(.052+.136*(1.-abs(v))**2),'ffcc64',BRASS,sides=8)
s.group('Pinpricks')
for j in range(111):
    x,y,z=rnd(-3.91,3.91),rnd(-1.33,1.92),rnd(-1.5,.088)
    if (abs(x)<2.4 and -.77<y<.988) or (abs(x)>2.56 and y<.74):continue
    s.pin=-10
    s.puff((x,y,z),rnd(.004,.0127),pick(['ffd784','f99a41','81cfc6']),BRASS,steps=8)

# The last turn closes around the rising tower itself.
s.pin=-12
s.group('Spindle')
u=np.linspace(0,1,320)
p=v3(cos(2.16*pi*u),sin(2.16*pi*u),.096*(u-.5))
s.cord(p,.042*(.12+.88*np.minimum(1.,(1.-u)*3.8)), 'ffe1a7',TWINE,.14,turn=.296,sides=9,nap=fine)

s.group('Solar dust')
s.pin=-16
for j in range(104):
    p=np.random.uniform(-1.,1.,3)
    p=p/np.sqrt((p*p).sum())*rnd(.707,1.36)
    start=len(s.groups.get((s.key,0),[]))
    if j%3:
        s.puff(p,rnd(.004,.0138),pick(['fff6c6','fecc7b','fff4d7']),BRASS,steps=7,rows=5)
    else:
        k=np.linspace(-.86,.86,12)
        s.tube(p+v3(.01*sin(5*k),.033*k,.017*k*k),.003*abs(1.-k*k),'ffdf97',TWINE,sides=4)
    for v,f in s.groups[s.key,0][start:]:
        v[:,10:14]=[*p,rnd(.0,1.)]

s.export()
shutil.copyfile('Work/Prelude.raw','Content/Loom/Prelude.loom')
populate('Prelude')
scene.name='One strand of ivory'
light('Honey',(-4.,3.,2.),(0.,0.,.12),3.2,570.,(1.,.75,.49))
light('Indigo',(1.6,-2.,3.6),(0.,0.,.12),4.,129.,(.59,.82,1.))
shot((0.,0.,8.61),(0.,0.,.0),44.)
save('Prelude')
