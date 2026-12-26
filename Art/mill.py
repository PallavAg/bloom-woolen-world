"""A cone of ivory felt, a tiny plank door and four blanket-bound sails."""
from ground import *
seed(14001)
s=Loom('Mill')
puff,tube,cord=s.puff,s.tube,s.cord
s.group('The mill',MILL)
lin='f5d7a4'
ash='d5996b'
edge='f3d7a3'
walnut='7d3c20'
clay='c1422e'
dense=dict(density=2850,length=.041,width=.00185,lift=.24,steps=6,border=.8)
trim=dict(density=2750,length=.027,width=.0017,lift=.24,steps=5,border=.7)
def ring(z,rx,n=85,p=1.):
    u=np.linspace(0,tau,n)
    return MILL+v3(rx*spow(cos(u),p),rx*spow(sin(u),p),z)
def radius(z):
    return .82-.255*z+.054*sin(pi*z/1.92)
def wall(u,v,off=.0,az=0.):
    r=radius(v)
    d=np.sqrt(np.maximum(.0001,r*r-u*u))+off
    return MILL+v3(u*cos(az)+sin(az)*d,u*sin(az)-cos(az)*d,v)
u=np.linspace(0,tau,112)[None,:]
z=np.linspace(-.125,1.877,82)[:,None]
r=radius(z)+.009*sin(3.*u+z*.41)+.006*sin(2*u+.5*z)+.004*sin(u*8-z*4.3)
pos=MILL+v3(r*cos(u),r*sin(u),z)
pos=fleecy(pos,.011,6.54,.241)
s.grid(pos,grade('dcb279','f7dfba',smooth(-.09,.38,z)*.93+.054*sin(u*11.16-z*1.71)),LINEN,.325,nap=dense)
tube(ring(.044,.808),.04,'dab788',CORD,.215,sides=9,cap=False,nap=trim)
# Blanket-bound cap with roof tiles tucked below.
for i in range(15):
    a=tau*i/15.
    puff(MILL+[.391*cos(a),.391*sin(a),1.691],(.16,.129,.151),rgb(clay)*rnd(.92,1.07),SAIL,.26,
         steps=20,power=.834,rot=rotate(0,rnd(-.14,.12),a),bump=.0064,nap=trim)
puff(MILL+[0,0,1.827],(.56,.546,.333),'c94732',SAIL,.327,steps=59,taper=.166,bump=.016,nap=dense)
cord(ring(1.76,.552,134),.017,'df6046',CORD,.141,turn=.228,sides=7)
for i in range(13):
    a=tau*i/13.
    t=np.linspace(0,1.47,16)
    p=MILL+v3(.56*cos(t)*cos(a),.554*cos(t)*sin(a),1.824+.337*sin(t))
    tube(p,.008,'e36449',CORD,.112,sides=6)
puff(MILL+[0,0,2.151],(.085,.085,.052),'a34a24',WOOD,.167,steps=21)
# Cut the arch as a ruled surface so the door follows the curve of the wall.
def arched(xoff,off=.0,r=.215,rise=.264,az=0.,steps=34):
    u=np.linspace(-r,r,steps)[None,:]
    h=rise+np.sqrt(np.maximum(0,r*r-u*u))
    v=np.linspace(0,1,24)[:,None]*h
    return wall(u+xoff,v,off,az)
def arc(r,rise,off,az=0.):
    x=np.linspace(0,pi,34)
    whole=np.r_[np.full(9,r),r*cos(x),np.full(9,-r)]
    y=np.r_[np.linspace(-.01,rise,10)[:-1],rise+r*sin(x),np.linspace(rise,-.01,10)[1:]]
    return wall(whole,y,off,az)
s.grid(arched(0,.029,.228,.263),'542c1c',WOOD,.25,loop=False)
for i in range(6):
    x=np.linspace(-.198+.066*i,-.198+.066*(i+1)-.0026,10)[None,:]
    top=.259+np.sqrt(np.maximum(0,.2**2-x**2))
    y=np.linspace(.0,1.,29)[:,None]*top
    wood=wall(x,y,.043+.005*cos((x+.198)/.066*tau+pi))
    s.grid(wood,pick(['ac572d','99532c','a96437','aa6031','99502c']),WOOD,.286,uv=v3(x,y),loop=False)
    for l in [-.017,.011]:
        k=x.mean()+l
        h=np.linspace(.013,.26+np.sqrt(.2**2-k**2)-.009,27)
        tube(wall(k+.0024*sin(37*h+i)+.0015*sin(h*14),h,.045),.00084,'744029',WOOD,.101,sides=4)
tube(arc(.203,.26,.052),.014,'68341c',WOOD,.153,sides=9)
cord(arc(.242,.264,.044),.029,'ebc081',CORD,.125,turn=.219,sides=7,nap=trim)
# Two little forged strap hinges and the brass latch.
for h in [.082,.274]:
    tube(wall(np.linspace(-.208,-.107,8),h,.056),.0095,'543226',BRASS,.095,sides=7)
    for xx in [-.197,-.11]:
        puff(wall(xx,h,.066),(.009,.007,.008),'db9046',BRASS,.22,steps=12)
puff(wall(.116,.205,.064),(.018,.01,.038),'542b22',WOOD,.14,steps=16)
puff(wall(.116,.206,.082),(.021,.017,.022),'eb9d43',BRASS,.126,steps=18,bump=.0011)
puff(MILL+[0,-.897,.002],(.272,.123,.049),'92613b',WOOD,.207,power=.61,steps=27,bump=.005)
def pane(az,z0=.948,scale=1.):
    for j in range(2):
        for i in range(2):
            x0=(i-.5)*.186*scale
            y0=z0+(j-.5)*.19*scale
            t=np.linspace(0,tau,32)
            x=x0+.087*scale*spow(cos(t),.448)
            h=y0+.092*scale*spow(sin(t),.448)
            tube(wall(x,h,.036,az),.0178*scale,'e4ba82',CORD,.142,sides=8,cap=False,nap=trim)
            tail=wall(x0,y0,.032,az)
            puff(tail,np.array([.087,.024,.091])*scale,'542f1e',WOOD,.19,steps=17,power=.45,rot=rotate(-.226,0,az),bump=.001)
            u,v=np.meshgrid(np.linspace(-1.,1.,13),np.linspace(-1.,1.,14))
            tex=grade('ad4f1c','ed9d47',np.clip((1.-u*u*.72-v*v*.54)*(.45-.25*v)+.1,0.,1.))
            pos=wall(x0+.068*u*scale,y0+.071*v*scale,.064,az)
            s.grid(pos,tex,LAMP,.067,loop=False)
    tube(wall(np.linspace(-.212,.212,18)*scale,z0-.207*scale,.042,az),.022*scale,'c58e52',WOOD,.24,sides=9)
pane(0,1.005,.90)
pane(1.49,.852,.78)
pane(-1.438,.835,.69)
# Set the bearing in the cap. A turned ferrule joins the spindle to the
# button. Stop the fixed parts inside the button, short of the cloth.
spindle=HUB-MILL
tube(MILL+v3(0.,np.linspace(0.,spindle[1]+.049,37),spindle[2]),.081,'93502d',WOOD,.28,sides=22)
u=np.linspace(0.,tau,56)
for forward,dia,wire,dye in [(.337,.091,.033,'843b26'),(.368,.092,.014,'d59752'),
                             (.816,.081,.013,'d99644'),(.836,.082,.011,'a85d27')]:
    tube(MILL+v3(dia*cos(u),-forward,spindle[2]+dia*sin(u)),wire,dye,WOOD,.129,sides=9,cap=False)


# Cut two layers of cloth, pad the ends and edge them with individual stitches.
s.group('Sails',HUB)
# Shorten the arm and outer hems together, keeping each individual stitch
# and preserving the breadth of the paddles against the skyline.
reach=.898
def shape(u):
    return (.067+.238*smooth(.11,1.46,u)+.026*sin(u*1.71))*(1.-.36*smooth(1.404,1.494,u))
for j in range(4):
    a=pi*.239+j*pi*.5
    along=np.array([cos(a),0,sin(a)])
    side=np.array([-sin(a),0,cos(a)])
    face=np.array([0.,-1.,0.])
    def blade(l,d,f):
        l,d,f=np.broadcast_arrays(l,d,f)
        y=f+.035*sin(l*3.05+.3*j)+d*(.13-.34*l)
        off=d+.021*sin(2.17*l+j*.57)
        return HUB+reach*l[...,None]*along+.952*off[...,None]*side+y[...,None]*face
    t=np.linspace(.04,1.486,70)[:,None]
    u=np.linspace(0,tau,39)[None,:]
    cross=shape(t)*spow(cos(u),.495)
    depth=(.064+.013*sin(4*t))*spow(sin(u),.477)
    # The edge is slightly fuller than the fabric at the center.
    depth*=1.-.68*smooth(1.416,1.486,t)
    l=t-.037*smooth(1.164,1.486,t)*(cross/.34)**2
    p=blade(l,cross,depth)
    p=fleecy(p,.0061,9.7,j*1.87)
    v,f=s.grid(p,grade('b93224','e96044',.16+.74*smooth(-.078,.078,depth)+.09*sin(t*4)),SAIL,.266,nap=dict(density=2332,length=.062,width=.00197,lift=.318,border=1.61,steps=6))
    # Close the distal seam with rolled coral thread.
    tip=spline([blade(1.451,-.255,0),blade(1.483,-.134,0),blade(1.49,0,0),blade(1.475,.157,0),blade(1.451,.255,0)],27)
    tube(tip,.025,'db4c34',SAIL,.178,sides=9,nap=trim)
    for e in [-1.,1.]:
        t=np.linspace(.14,1.451,86)
        c=blade(t,e*(shape(t)+.001),.006)
        tube(c,.0134,'eb9d68',CORD,.143,sides=7)
        for l in np.linspace(.268,1.361,10):
            l+=rnd(-.017,.017)
            w=shape(l)
            d=(.064+.013*sin(l*4))
            st=spline([[l+.016,e*(w-.086),.028],[l+.017,e*(w-.066),d+.014],[l+.012,e*(w-.018),d*.868+.012],[l,e*(w+.013),.014],[l-.008,e*(w+.013),-.021],[l-.014,e*(w-.026),-d*.944-.008],[l-.024,e*(w-.061),-.033]],20)
            cord(blade(*st.T),rnd(.0146,.0172),pick(['ffe7b1','ffd499','ffdaab']),CORD,.1,turn=.133,sides=6,nap=trim)
    for d in np.linspace(-.225,.225,6):
        end=1.493-d*d*.66
        st=spline([[end-.081,d+.016,.025],[end-.064,d+.008,.065],[end-.033,d,.059],[end+.02,d-.006,.019],[end+.018,d-.008,-.015],[end-.033,d-.016,-.045],[end-.071,d-.024,-.014]],20)
        cord(blade(*st.T),.013,'ffdfa4',CORD,.11,turn=.137,sides=6,nap=trim)
puff(HUB+[0,0,0],(.216,.105,.216),'bc422e',SAIL,.199,steps=37,bump=.005,nap=dense)
puff(HUB+[0,-.098,0],(.151,.095,.151),'b07532',FELT,.231,steps=35,bump=.005,nap=dense)
puff(HUB+[0,-.171,0],(.085,.038,.085),'ce8530',WOOD,.18,steps=29,bump=.004)
# Through the middle of the wooden button is a tiny crossed length of ochre thread.
for a in [0,pi/2]:
    t=np.linspace(-.037,.037,17)
    tube(HUB+v3(t*cos(a),-.208+.019*(t/.037)**2,t*sin(a)),.009,'e9a749',TWINE,.071,sides=7)
s.export()
