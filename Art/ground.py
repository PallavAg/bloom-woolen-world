"""The creases of the playfield and the hand-cut trail share one surface map."""
from loom import *
# The entire diorama is modelled in the same coordinate frame. The bridge
# stands across the stream at an angle to the lens. w increases uphill.
C=np.array([1.52,7.33])
N=unit(np.array([.515,.857]))
E=np.array([N[1],-N[0]])
H=1.63
SEA=-.714
MILL=np.array([6.235,16.14,.907])
# Keep the whole rotating envelope clear of the rolled arch and window mullions.
HUB=MILL+[0,-1.006,2.042]
def deck(w):
    t=w/H
    return -.416+.043*t+.439*(1.-t*t)+.007*sin(pi*t)
def qa(x,y):
    return ((x-C[0])*E[0]+(y-C[1])*E[1],(x-C[0])*N[0]+(y-C[1])*N[1])
def plan(q,w):
    return v3(C[0]+E[0]*q+N[0]*w,C[1]+E[1]*q+N[1]*w)
def frame(q,w,z):
    p=plan(q,w)
    return v3(p[...,0],p[...,1],z)
def cut(q):
    q=np.asarray(q)
    downstream=-4.84*np.tanh((np.maximum(q-.48,0)/2.73)**1.78)+.12*sin(2.66*q)*smooth(.6,2.4,q)+.24*cos(1.87*q)*smooth(5.,7.,q)
    upstream=5.5*np.tanh((np.maximum(-q-1.,0)/3.88)**3)+.15*sin(2.3*q)*smooth(.64,3.2,-q)
    return downstream+upstream
def channel(q):
    slope=(cut(q+.01)-cut(q-.01))*50.
    return (.874+.076*sin(q*1.86+.5)+.068*sin(.82*q-2.3))*np.sqrt(1.+.78*slope*slope)
def river(x,y):
    q,w=qa(x,y)
    return (w-cut(q))/channel(q)
def along(q,d=0.):
    return plan(q,cut(q)+d*channel(q))
def mid(w):
    x,y=plan(0,w)
    return x,y,deck(w),.461
pins=[(-1.11,-4.2,.036,1.33),(-.66,-2.2,.044,1.16),(-.19,-.78,.027,.942),
      (0.,0.,.0,.743),(.217,1.23,-.073,.679),(.153,2.35,-.154,.614),(-.126,3.58,-.281,.569),
      (.012,4.922,-.395,.527),mid(-H),mid(0.),mid(H),
      (3.379,9.117,-.239,.471),(4.55,9.784,-.054,.445),(5.356,10.568,.133,.434),
      (5.35,11.304,.317,.414),(4.583,12.18,.493,.404),(4.426,12.932,.637,.404),
      (5.006,13.614,.754,.398),(5.712,14.17,.828,.398),(6.125,14.905,.891,.465),(6.235,15.629,.925,.448)]
atStart=3
def pathdata():
    # An exactly straight bridge centerline. A slightly tighter spacing near
    # the hill keeps lane edges from folding where the trail changes direction.
    markers=np.asarray(pins,dtype=float)
    near=np.arange(0,8,.01)
    far=np.arange(10,len(pins)-1+.001,.01)
    t=np.linspace(-H,H,251)
    span=np.column_stack((*plan(0.,t).T,deck(t),np.full_like(t,.46)))
    nearpts=respline(markers,near)
    farpts=respline(markers,far)[1:]
    return np.concatenate((nearpts,span,farpts))
trail=pathdata()
tPath=distances(trail[:,:2])
tPath-=tPath[300]
direction=unit(np.gradient(trail[:,:2],axis=0))
tBridge=tPath[800]
tFar=tPath[1050]
def interp(s,v):return np.interp(s,tPath,v)
def point(s):
    return np.stack([interp(s,v) for v in trail.T],-1)
def reference(x,y):
    dx,dy=x-C[0],y-C[1]
    s=np.interp(y,trail[:,1],tPath)
    # Project onto the spine. Clamp iterations at sharp changes of bend.
    for i in range(5):
        u,v=interp(s,trail[:,0]),interp(s,trail[:,1])
        a,b=interp(s,direction[:,0]),interp(s,direction[:,1])
        step=(x-u)*a+(y-v)*b
        s=np.clip(s+np.clip(step,-1.62,1.62)*.81,tPath[0],tPath[-1])
    u,v=interp(s,trail[:,0]),interp(s,trail[:,1])
    a,b=interp(s,direction[:,0]),interp(s,direction[:,1])
    q=(x-u)*b-(y-v)*a
    d=np.sqrt((x-u)**2+(y-v)**2)
    radius=interp(s,trail[:,3])+.015*sin(2.83*s)+.009*sin(6.1*s+.42)+.004*cos(q*6+s*12.1)
    return s,q,d,radius
def ridge(x,y,a,b,rx,ry): return exp(-((x-a)/rx)**2-((y-b)/ry)**2)
def field(x,y):
    x,y=np.broadcast_arrays(np.asarray(x),np.asarray(y))
    q,w=qa(x,y)
    r=(w-cut(q))/channel(q)
    s,edge,d,width=reference(x,y)
    # Upstream and downstream banks are deliberately different. Low shoulders
    # around the bridge keep a view all the way up the stream from the start.
    garden=.11-.088*y
    garden+=.54*ridge(x,y,-2.17,1.25,1.59,1.71)+.089*ridge(x,y,2.25,.25,1.11,1.45)
    garden+=.04*ridge(x,y,1.46,2.4,.94,1.62)+.32*ridge(x,y,-2.06,4.9,2.55,1.9)
    garden+=1.08*ridge(x,y,-5.5,7.45,3.5,3.58)
    garden-=.613*smooth(.70,1.74,x)*ridge(x,y,2.19,1.82,1.93,4.53)
    garden-=.244*smooth(.35,1.37,x)*ridge(x,y,1.27,4.74,1.27,2.78)
    garden+=.66*ridge(x,y,-4.0,-2.84,2.6,3.3)
    garden+=.56*ridge(x,y,6.15,-3.43,3.61,3.3)
    summit=-.682+1.726*ridge(x,y,6.62,16.87,5.51,5.84)
    summit+=.193*ridge(x,y,1.344,11.55,2.61,3.40)
    # A long rising shoulder behind the bridge, then a second closer fold.
    summit+=.324*ridge(x,y,3.066,13.324,2.27,2.48)
    summit+=.203*ridge(x,y,5.56,7.527,1.77,1.912)
    summit+=.115*ridge(x,y,6.911,12.696,1.504,1.972)
    summit+=.497*ridge(x,y,5.41,7.32,1.95,2.67)
    summit+=.863*ridge(x,y,4.46,3.22,1.87,2.39)
    summit+=.298*ridge(x,y,-.91,16.56,4.47,3.36)
    summit+=.188*ridge(x,y,9.17,10.37,2.45,3.79)
    summit+=.435*ridge(x,y,11.53,16.89,3.5,3.9)
    summit+=.74*ridge(x,y,1.,21.,4.14,3.93)
    z=mix(garden,summit,smooth(-.85,.85,r))
    z+=.033*sin(1.48*x+.28*y)*sin(y*1.146)+.016*cos(x*2.7-y*.31)+.014*sin(y*2.38+.23*x)
    z=np.maximum(z,SEA+.211)
    # Keep the little lanes in shallow depressions, lifting the banks gently.
    routeHeight=interp(s,trail[:,2])-.027
    routeHeight=np.where((s>tBridge)&(s<tFar),-.443+.026*(s-tBridge),routeHeight)
    routeHeight=routeHeight+.023*(d/np.maximum(.43,width))**2*smooth(1.6,.82,d)
    road=smooth(width+1.28,width*.71,d)
    z=mix(z,routeHeight,road)
    z+=.009*sin(x*4.45+y*5.13)+.004*cos(y*8.37+.75*x)
    # Under the mill the hill is flattened to seat the felt foundation.
    millDist=np.hypot(x-MILL[0],y-MILL[1])
    z=mix(z,MILL[2]-.016-.019*millDist**2,smooth(1.86,.77,millDist))
    bank=np.abs(r)+.035*sin(4.14*q)+.032*sin(2.59*q+.2)
    z=mix(SEA-.28,z,smooth(.624,1.41,bank))
    ends=np.abs(w)-H
    z=mix(z,deck(np.sign(w)*H)-.041,smooth(.43,0,abs(ends))*smooth(1.17,.62,abs(q)))
    # Add fine creasing at an appropriate scale for sculpted wool.
    z+=.017*wobble(v3(x,y,z),1.94,13.)*(1.-road*.68)
    z+=.005*wobble(v3(x,y,z),5.4,3.)*(1.-road*.71)
    return z
def surface(x,y):
    s,q,d,width=reference(x,y)
    z=field(x,y)
    bridge=(s>tBridge-.0001)&(s<tFar+.0001)&(d<.625)
    path=z+.022+.008*(1.-np.minimum((d/width)**2,1))
    return np.where(bridge,deck(s-tBridge-H),mix(z,path,smooth(width+.036,width-.038,d)))
def walk(s,q=0):
    center=point(s)
    dx,dy=interp(s,direction[:,0]),interp(s,direction[:,1])
    return v3(center[...,0]+dy*q,center[...,1]-dx*q)
def terrain(sculpt,thick=True):
    s=sculpt
    def coord(lo,start,finish,hi,step):
        return np.concatenate([np.arange(lo,start-.05,.137),np.arange(start,finish,step),np.arange(finish,hi,.137)])
    xs=coord(-16,-3.43,8.78,19,.0413)
    ys=coord(-9,-3.515,18.68,30,.0425)
    xx,yy=np.meshgrid(xs,ys)
    z=field(xx,yy)
    x=v3(xx,yy,z)
    # Modulate pigments across the banks with a few deliberate pieces of dyed wool.
    crinkle=wobble(x,1.174,1.2)*.146+wobble(x,3.73,.282)*.087
    face=(.48+.33*sin(.71*xx+.437*yy+.467)*cos(.15*xx-.594*yy)+crinkle)
    c=grade('397065','798f5e',np.clip(face,0,1))
    c=mix(c,rgb('356f67'),(.74*ridge(xx,yy,1.2,3.96,1.31,2.34)+.68*ridge(xx,yy,2.,11.51,1.75,1.71))[...,None])
    c=mix(c,rgb('839648'),(.52*ridge(xx,yy,5.9,14.68,3.6,3.95))[...,None])
    c=mix(c,rgb('4c8065'),(.52*ridge(xx,yy,7.63,8.7,2.74,2.5))[...,None])
    c=mix(c,rgb('234f46'),(.72*ridge(xx,yy,2.12,10.84,2.05,1.53)+.33*ridge(xx,yy,4.46,8.09,2.7,1.42))[...,None])
    c=mix(c,rgb('2b6558'),(.51*ridge(xx,yy,6.126,9.46,1.799,2.73))[...,None])
    c=c*(.969+.56*crinkle[...,None])
    normals=normal_grid(x,False)
    # Section bounds are also the UE streaming/culling boundaries.
    aX=[0,np.searchsorted(xs,-3.),np.searchsorted(xs,2.7),np.searchsorted(xs,8.6),len(xs)-1]
    aY=[0,np.searchsorted(ys,-3.),np.searchsorted(ys,3.3),np.searchsorted(ys,9.4),np.searchsorted(ys,14.84),np.searchsorted(ys,18.44),len(ys)-1]
    for i,(x0,x1) in enumerate(zip(aX,aX[1:])):
        for j,(y0,y1) in enumerate(zip(aY,aY[1:])):
            block=np.s_[y0:y1+1,x0:x1+1]
            s.group('Fold_%d%d'%(i,j))
            def mask(p,n):
                u,v,z=p.T
                t,_,d,w=reference(u,v)
                return (smooth(3.35,1.04,d)*.14+smooth(1.18,.59,abs(d-w))*.63+smooth(3.,.2,abs(v))*.52)*smooth(SEA-.04,SEA+.14,z)*smooth(-2.8,-2.,v)*smooth(w-.09,w+.0,d)*smooth(18.,16.,v)
            nap=dict(density=1620,length=.067,width=.00212,lift=.246,fuzz=.138,steps=6,mask=mask) if i in (1,2) and j in (1,2,3,4) and thick else None
            s.grid(x[block],c[block],LAWN,.428,uv=x[block][...,:2],normals=normals[block],loop=False,nap=nap,phase=(0,0))
    for name,start,finish in [('Walk in',tPath[0],tBridge+.024),('Walk home',tFar-.024,tPath[-1])]:
        s.group(name)
        times=np.linspace(start,finish,round((finish-start)*32))[:,None]
        w=interp(times,trail[:,3])+.015*sin(2.83*times)+.009*sin(6.1*times+.42)
        q=np.linspace(-1.015,1.015,42)[None,:]*w
        a=walk(times,q)
        x,y=a[...,0],a[...,1]
        z=field(x,y)+.022+.008*(1.-(q/w)**2)
        z-=.054*smooth(.921,1.013,abs(q/w))
        z+=.004*sin(q*16+times*1.335)
        # A few irregular, frayed borders are part of the silhouette.
        pos=v3(x,y,z)
        dye=grade('dfaf87','e9c397',.50+.31*wobble(pos,3.,7.4))
        nap=dict(density=1540,length=.037,width=.00167,lift=.182,fuzz=.09,steps=5) if thick else None
        s.grid(pos,dye,WALK,.37,uv=v3(q,times),loop=False,nap=nap)
