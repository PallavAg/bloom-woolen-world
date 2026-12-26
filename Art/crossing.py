"""The bound bridge and thirty hanks of moving turquoise water."""
from ground import *
s=Loom('Bridge')
seed(437)
s.group('Stitched arches')
red='c34532'
scarlet='cb4935'
lin='ffdfa3'
def seat(q,u,h=0.,d=0):
    tangent=(.043-1.038*u/H)/H
    f=np.sqrt(1.+tangent*tangent)
    return frame(q,u-h*tangent/f+d/f,deck(u)+h/f+d*tangent/f)
w=np.linspace(-H-.047,H+.047,106)[:,None]
q=np.linspace(-.591,.591,42)[None,:]
felt=seat(q,w,-.012- .024*(q/.591)**8+.006*cos(4.2*w+q*2.1))
s.grid(fleecy(felt,.011,6.6,.1,False),grade('edbf9c','e3ac7c',.5+.38*sin(2*w+q*4.)),WALK,.30,loop=False,nap=dict(density=2900,length=.033,width=.0018,lift=.23,steps=5))
# Folded underside, turned ends.
u=np.linspace(0,tau,34)[None,:]
base=seat(.589*spow(cos(u),.34),w,-.145+.093*spow(sin(u),.64))
s.grid(base,'9f4330',RAIL,.433)
for a in [-H,H]:
    s.tube(seat(np.linspace(-.57,.57,42),a,-.09),.101,'c87653',RAIL,.36,sides=18,aspect=1.05)
for sign in [-1,1]:
    center=sign*.539
    w=np.linspace(-H-.10,H+.10,127)[:,None]
    u=np.linspace(0,tau,36)[None,:]
    d=.117*spow(cos(u),.81)
    z=.023+.179*spow(sin(u),.79)
    cap=smooth(H+.017,H+.103,abs(w))
    thickness=(.99+.031*cos(w*6.4)+.012*sin(w*11.2))*(1.-.76*cap)
    rib=seat(center+d*thickness,w,z*(1.-.67*cap)-.031*(w/H)**2+.007*sin(3.2*w)-.057*cap)
    rib=fleecy(rib,.0081,7.95,sign+1.)
    c=grade('ad302b','db4631',smooth(-.178,.229,z)+.031*sin(w*6.))
    s.grid(rib,c,RAIL,.382,nap=dict(density=3483,width=.00229,length=.052,lift=.281,steps=7,fuzz=.131))
    for outside in [-1,1]:
        s.tube(seat(center+.081*outside,w[2:-2,0],-.095-.031*(w[2:-2,0]/H)**2),.017,'8d271d',CORD,.135,sides=8)
    # Anchor cord of the blanket stitches on the top ridge.
    s.cord(seat(center+.009*sign,w[:,0], .204-.031*(w[:,0]/H)**2+.007*sin(3.2*w[:,0])-.20*cap[:,0]),.0083,'d04e39',CORD,.115,turn=.18,sides=5)
    for i,t in enumerate(np.linspace(-H+.012,H-.012,18)):
        a=np.linspace(-.067,pi+.27,25)
        q1=center+.128*spow(cos(a),.8)*(.991+.031*cos(t*6.4)+.012*sin(t*11.2))
        he=.023+.192*spow(sin(a),.82)-.031*(t/H)**2+.007*sin(3.2*t)
        q1[0]=center+.109
        q1[-1]=center-.103
        where=t+rnd(-.011,.011)+np.linspace(-.015,.015,len(a))+sin(a)*rnd(-.007,.007)
        path=seat(q1,where,he)
        s.cord(path,rnd(.0159,.0189),pick(['f9dfb1','ffe1b2','ffe3be','ffe5ba']),CORD,.099,turn=.121,count=3,sides=6,
               nap=dict(density=1920,width=.00136,length=.019,lift=.23,steps=5))
    for end in [-1,1]:
        s.puff(seat(center,end*(H+.076),-.049),(.126,.141,.192),red,RAIL,.39,steps=28,rot=rotate(0,0,-.54),bump=.006,nap=dict(density=1760,width=.0021,length=.039,steps=5))
# The sewn sill narrows at each foot of the arch.
for end in [-1,1]:
    for j in range(14):
        a=np.linspace(-.405,.405,15)
        f=np.linspace(.14,.86,8)
        q=a[j]+(a[j+1]-a[j])*f
        s.tube(seat(q,end*(H-.012),.005+.0049*sin(pi*f)),.0049,'f6cca0',CORD,.085,sides=6)
s.export()

s=Loom('River')
seed(718)
deeps=['23918f','207a74','348f7e','24a49d','49b39b','328c83','499f94']
for i,(start,finish) in enumerate([(-16.,-6.55),(-6.55,6.7),(6.7,16.)]):
    s.group('Current_%d'%i)
    a=np.linspace(start-.10,finish+.10,int((finish-start)*18))[:,None]
    b=np.linspace(-1.52,1.52,27)[None,:]
    bed=frame(a,cut(a)+b*channel(a),SEA-.107+.016*sin(a*4.824+b*3.3))
    s.grid(bed,'1e676c',WATER,.34,loop=False,flip=True)
    near=i==1
    rate=38 if near else 16
    for j in range(30):
        q=np.linspace(start-.16,finish+.16,int((finish-start)*rate))
        d=(j-14.5)*.082+.039*sin(q*2.32+j*.37)+.023*cos(q*3.5-j*.38)
        pos=frame(q,cut(q)+channel(q)*d,SEA-.033+.009*cos(q*4.68+.58*j)+.006*sin(q*6.5-j*.64)+.026*sin(j*.87-q*1.76))
        r=.052*(.97+.059*sin(q*2.33+j)+.15*(channel(q)-.935))
        color=rgb(deeps[(j*7+j//4+j*j)%len(deeps)])*rnd(.91,1.08)
        if near:
            # Concentric plies wind round one another like a hank. The short
            # overtwist at the surface catches the same light as the stitches.
            A,B,_=basis(pos,[0.,0.,1.])
            length=distances(pos)
            twist=length*tau/(1.376+.249*sin(j*1.19))+.23*sin(q*4.)+rnd(0.,tau)
            s.tube(pos,r*.624,color*.78,WATER,.185,sides=6)
            for t in range(3):
                angle=twist+t*tau/3
                out=A*cos(angle)[:,None]+B*sin(angle)[:,None]
                side=B*cos(angle)[:,None]-A*sin(angle)[:,None]
                ply=pos+out*(r*.446)[:,None]
                s.tube(ply,r*.634,color*rnd(.894,1.084),WATER,.162,sides=8,bump=.00185,rate=11.,
                       nap=dict(density=794,length=.045,width=.00254,steps=6,lift=.22))
                spin=.43*sin(13.*length+t)+.73*cos(q*4.-t)+.202*j
                if 2<j<27:
                    dart=out*cos(spin)[:,None]+side*sin(spin)[:,None]
                    s.tube(ply+dart*(.625*r)[:,None],.00486+.00189*cos(q*11.+j),color*rnd(1.18,1.38),WATER,.12,sides=4)
        else:
            s.tube(pos,r,color,WATER,.29,sides=7,guide=[0,0,1])
    for j in range(7):
        length=rnd(.84,2.27)
        q=np.linspace(start+rnd(.26,.8)*(finish-start),finish,48)
        q=np.linspace(q[0],min(finish,q[0]+length),48)
        d=rnd(-.82,.82)+.04*sin(q*5.61+j)
        pos=frame(q,cut(q)+channel(q)*d,SEA-.011+.038*sin(np.linspace(0,pi,len(q))))
        s.tube(pos,.0075*sin(np.linspace(.035,pi-.035,len(q)))**.56,'63a69d',WATER,.127,sides=6)
s.export()
