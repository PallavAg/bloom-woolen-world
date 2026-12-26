"""Silk and wool lint. Each piece is a little curved thread in three dimensions.
The bend, size and direction live in the exported vertices. Wind is a shader.
"""
from ground import *
seed(71013)
s=Loom('Lint')
s.group('A skein in sunlight')
def loose(center,kind,length):
    phase=rand()
    a=rnd(0.,tau)
    l=length*rnd(.57,1.37)
    w=rnd(.00223,.0044)*(1.44 if kind==4 else 1.14)*(.76+.24*l/length)
    P=np.array(center)
    A=unit(np.random.randn(3))
    B=unit(np.cross(A,np.random.randn(3)))
    C=np.cross(A,B)
    t=np.linspace(0,1,8)
    curve=a+t*rnd(2.,6.1)
    X=P+l*(np.outer(t-.5,A)+np.outer(.187*sin(curve),B)+np.outer(.163*cos(curve),C))
    tangent=unit(np.gradient(X,axis=0))
    n=unit(np.cross(tangent,B))
    side=np.cross(tangent,n)
    th=np.linspace(0,tau,4)
    r=(.21+.79*sin(t*pi)**.47)*w*.5
    verts=X[:,None,:]+r[:,None,None]*(n[:,None,:]*np.cos(th)[None,:,None]+side[:,None,:]*np.sin(th)[None,:,None])
    V=np.ones((len(t)*len(th),18),'f4')
    V[:,:3]=verts.reshape(-1,3)
    V[:,3:6]=np.repeat(n,len(th),axis=0)
    V[:,6:8]=[rand(),rand()]
    V[:,8:10]=[kind,phase]
    V[:,10:13]=P
    V[:,13]=np.repeat(t,len(th))
    V[:,14:17]=rgb(pick(['ffcd78','ffe3ab','fff5d9','fbce8b','ffe6b1']))
    V[:,17]=rnd(.53,1.)
    s.emit(V,tri_grid(len(t),len(th)),3)
# A few flecks float through the cone of light at any time of day.
for i in range(514):
    x,y=rnd(-4.,10.74),rnd(-4.3,17.)
    z=rnd(.21,3.611)
    if i<50:x,y,z=rnd(-3.2,.57),rnd(-2.2,6.17),rnd(.52,2.06)
    loose((x,y,z),0,.0151)
# The nap shakes loose around the soles with each of three overlapping footfalls.
for slot in [1,2,3]:
    for i in range(31):
        loose((0.,0.,0.),slot,.0156)
# A wider, slower floating layer marks the crest of the final wave.
x,y=np.random.uniform(-2.,10.,1750),np.random.uniform(-1.8,17.1,1750)
z=surface(x,y)
for i in range(len(x)):loose((x[i],y[i],z[i]),4,.0287)
s.export('Content/Loom/Lint.loom')
