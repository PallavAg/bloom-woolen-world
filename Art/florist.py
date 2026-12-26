"""Tiny cut-petal patterns for bouquets and the seedbed that sweeps the valley."""
from ground import *
seed(77114)
patterns=[
('Chamomile','fff1c9','f8aa27',8,.346,.41),
('Clover pink','e95c64','ffbf5e',5,.377,.58),
('Buttercup','f8aa27','ba501e',6,.326,.69),
('Periwinkle','9481bf','ffe0a7',5,.308,.53),
('Nasturtium','e56627','772a27',5,.373,.55),
('Peach','ff9770','ffbe4f',7,.346,.72),
('Powder blue','65b9c5','ffe4a9',5,.291,.58),
('Plum','ab4c72','eea341',6,.33,.71),
('Snowdrop','fff4d8','e39c39',5,.327,.62)]
s=Loom('Petals')
def petal_form(axis):
    def sculpt(x,u,v):
        x[...,2]+=axis*(x[...,0]**2*1.23+x[...,1]**2*2.19)
        x[...,1]*=1.+x[...,0]*1.81
        return x
    return sculpt
def pattern(entry,hand):
    name,color,heart,num,r,tilt=entry
    s.group(('Botanical ' if hand else 'Speck ')+name)
    hb,wb=(15,8) if hand else (9,5)
    # Two differently folded leaves.
    stem=pick(['507343','638744','40794a','39694c','779035'])
    curl=rnd(.045,.201)
    centre=rnd(.721,.879)
    path=spline([[0.,0.,-.116],[-.046,0.,.20],[.012,.026,.57],[curl,.0,centre]],10 if hand else 5)
    s.tube(path,.033 if hand else .043,stem,FLOWER,1.13,sides=6 if hand else 4,cap=False)
    for i in [-1,1]:
        a=rnd(.35,.76)
        p=pick(['579254','86a64b','668e43','40845a'])
        v,_=s.puff((.158*i-.02,0,.247+.026*i),(.211,.092,.037),p,FLOWER,1.28,
                   rot=rotate(.32,-i*a,.176*i),steps=hb-2,rows=wb-1,shape=petal_form(1.2))
        v[:,14:17]*=(.71+.31*smooth(.16,.39,v[:,2]))[:,None]
    n=rotate(rnd(.358,.897),rnd(-.35,.31),rnd(-.17,.17))
    c=path[-1]
    # Plump, shallow cups with smaller discs of fleece in their throats.
    for j in range(num):
        a=j*tau/num+rnd(-.065,.065)
        radius=r*rnd(.936,1.1)
        position=c+n@np.array([radius*.53*cos(a),radius*.53*sin(a),.016+rnd(-.02,.02)])
        pr=radius*.523
        w=radius*3.022/num*.903
        R=n@rotate(0,-.51*tilt+rnd(-.126,.094),a)
        v,_=s.puff(position,(pr,w,.051),rgb(color)*rnd(.935,1.066),FLOWER,1.124,
                   steps=hb,rows=wb,rot=R,shape=petal_form(tilt),power=.885)
        edge=norm(v[:,0:3]-c)
        v[:,14:17]*=(.72+.34*smooth(.03,.233,edge))[:,None]
        v[:,10]=.70+.29*smooth(.015,.17,edge)
    center=c+n[:,2]*.072
    s.puff(center,(r*.358,r*.353,.086),heart,FLOWER,1.146,rot=n,steps=hb+1,rows=wb)
    if hand:
        for j in range(7):
            a=j*tau/7.
            dot= center+n@np.array([.066*sin(a),.066*cos(a),.067])
            s.puff(dot,(.015,.015,.021),rgb(heart)*rnd(.84,1.28),FLOWER,.416,steps=5,rows=3,rot=n)
for hand in [True,False]:
    for entry in patterns:pattern(entry,hand)
# Separate the pattern pieces while baking their tiny self shadows.
for i,((key,_),batch) in enumerate(s.groups.items()):
    offset=np.array([3.4*i,0.,0.])
    s.pivots[key]=offset
    for verts,_ in batch:verts[:,:3]+=offset
s.export()

# Original dye map. The sweep runs through pools of apricot, madder, flax and blue.
seeds=[]
def cluster(x,y,h,patch,strength=0.):
    tone=pick(patch)
    seeds.append([x,y,h,(rnd(-1.15,1.095) if strength>0 else rnd(-2.72,2.61)),rnd(-.227,.23),tone,strength])
for sign in [-1,1]:
    for t in np.arange(-1.52,tPath[-1]-.63,.099):
        q=point(t)[3]
        arch=tBridge-.078<t<tFar+.078
        colors=pick([[0,0,2,1,1,3],[0,5,2,4,4],[6,7,8,5,8],[1,1,8,3,3],[2,4,5,8,8]])
        if rand()<.77:
            offset=rnd(.274,.431) if arch else q*rnd(.57,.983)
            a=walk(t,sign*offset)
            cluster(*a,rnd(.082,.159) if arch else rnd(.097,.197),colors,1.)
        if not arch:
            for j in range(random.randint(1,3)):
                p=walk(t+rnd(-.083,.072),sign*(q+rnd(.006,.668)))
                cluster(*p,rnd(.112,.257),colors,2.)
        if rand()<.22 and not arch:
            p=walk(t,q*sign*rnd(.21,.48))
            cluster(*p,rnd(.061,.111),[0,5,2,3],1.)
# Little crescents set away from the trail for the finale. Each has a dominant hue.
for j in range(518):
    x,y=rnd(-2.91,9.62),rnd(-1.09,18.383)
    Q=sin(.891*x+.48*y)*sin(.291*y-.606*x)
    if Q<-.44 and j%3!=0:continue
    dominant=int(3.927+3.41*sin(2.53*x+.737*y)+.68*cos(x*1.71-y*.824)+rnd(-.37,.37))%8
    colors=[dominant,dominant,dominant,dominant,(dominant+1)%8,pick([0,8,4,2,5])]
    h=rnd(.113,.303)
    theta=rnd(0,tau)
    for i in range(random.randint(5,14)):
        a=theta+i*2.399
        r=.089*sqrt(i+.5)*rnd(.87,1.232)
        cluster(x+r*cos(a),y+r*sin(a),h*rnd(.72,1.34),colors)
seedlings=np.asarray(seeds)
x,y,height,yaw,tilt,tone,kind=seedlings.T
ss,off,dd,rr=reference(x,y)
margin=dd-rr
crossing=(ss>tBridge-.067)&(ss<tFar+.067)&(dd<.51)
protect=np.hypot(x-MILL[0],y-MILL[1])
land=surface(x,y)
keep=(land>SEA+.12)&(protect>.854)&((np.abs(river(x,y))>1.041)|crossing)
keep&=(kind>0)|(margin>.028)
keep&=(kind!=2)|(~crossing)
# Use the exact road and deck at close range.
with open('Content/Loom/Trail.bin','rb') as f:
    magic,rows,nx,ny,ox,oy,res,*_=struct.unpack('<4sIII7f',f.read(44))
    f.seek(36*rows,1)
    table=np.fromfile(f,dtype='<f4').reshape(ny,nx)
ix,iy=(x-ox)/res,(y-oy)/res
inside=(ix>=0)&(iy>=0)&(ix<nx-1)&(iy<ny-1)
u,v=np.clip(np.floor(ix).astype(int),0,nx-2),np.clip(np.floor(iy).astype(int),0,ny-2)
z=mix(mix(table[v,u],table[v,u+1],ix-u),mix(table[v+1,u],table[v+1,u+1],ix-u),iy-v)
land=np.where(inside,z,land)
# Broad pools of related dye read as one gesture when the crane rises.
# The stem positions, delay and opening order do not depend on the palette.
zone=np.sin(.64*x-.271*y+.6*np.sin(x*.92+y*.516))+.37*np.cos(.46*x+.791*y)
harmony=np.array([[3,3,6,6,0,8,7],[5,5,5,0,8,1,2],[1,1,7,7,5,5,0],
                  [2,2,4,5,0,0,8],[3,6,3,6,8,0,5]])
band=np.digitize(zone,[-.91,-.14,.46,1.011])
randomizer=np.random.default_rng(65917)
chance=randomizer.uniform(0,1,len(x))
choice=randomizer.integers(0,harmony.shape[1],len(x))
dye=harmony[band,choice]
tone=np.where((kind==0)&(chance<.814),dye,tone)
tone=np.where((kind>0)&(chance<.43),dye,tone)
tone=np.where(crossing&(chance<.706),np.array([0,0,0,6,3,5,8])[choice],tone)
height*=np.where((kind==0),.90+.139*np.sin(.64*x-.19*y),1.)
tone+=np.where((dd<1.35)&(kind>0),0,len(patterns))
record=np.column_stack([x,y,land,height,yaw,tilt,tone,kind])[keep]
record.astype('<f4').tofile('Content/Loom/Seeds.bin')
print(len(record),'sewn seeds,',int((record[:,6]<len(patterns)).sum()),'on the trail')
