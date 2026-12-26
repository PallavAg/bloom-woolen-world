from loom import *
from garden import Garden
s=Loom('Dawn')
g=Garden(s)
seed(2720)
g.sky()
s.group('First fold')
x,y=np.meshgrid(np.linspace(-5,5,188),np.linspace(-4,10,226))
d=np.abs(x-.098*y**2/(1+y*y*.014))
m=smooth(.91,1.01,d+.061*np.sin(y*2.5)+.05*np.cos(x*1.3-y*1.9))
z=.019*np.sin(x*2+y*3)-.048*y+.44*smooth(.65,2.,d)+.11*np.sin(y+x)*m
geo=v3(x,y,z)
geo=fleecy(geo,.014,3.5,0,False)
geo[...,2]*=smooth(.08,.36,np.hypot(x,y))
col=grade('e7b98e','607f53',m)*(1.+wobble(geo,2.8)*.083)[...,None]
def band(x,n):return smooth(4.,.3,x[:,1])*smooth(3.5,1.7,np.abs(x[:,0]))*smooth(-3.7,-2.,x[:,1])
s.grid(geo,col,LAWN,.42,loop=False,uv=v3(x,y),nap=dict(density=2500,width=.0021,length=.047,mask=band,lift=.19,steps=5))
g.tree(-1.667,1.93,.387,1.482,'dc6b16',1.0)
g.tree(2.82,3.73,.258,1.37,'a66c83',.6)
g.tree(-.74,6.43,.167,.97,'c37f93',.46)
for xx,yy,zz,rad,c in [(-1.99,.36,.32,.29,'547c4e'),(-1.3,-.45,.14,.31,'73945d'),(-1.67,-.89,.24,.34,'7e9060'),(1.33,-.31,.17,.34,'4e865a'),(1.46,-.52,.26,.29,'748e45'),(1.09,.354,.06,.18,'ab855e'),(.984,.713,.02,.117,'a4846d'),(1.75,-.18,.41,.27,'99a34c')]:
    g.bush(xx,yy,zz,rad,c)
for x,y,z in [(-1.2,-.73,.23),(.85,-.42,.09),(-1.10,.18,.26)]:
    g.tuft(x,y,z,.353,'a67690',7)
for j in range(9):
    g.butter(rnd(1.78,2.57),rnd(-2.2,-1.72),.28,rnd(.18,.61),pick(['e27430','ee8442','f69b58']))
for j in range(6):
    g.butter(rnd(-1.3,-.82),rnd(-1.3,-.6),.045,rnd(.31,.60),pick(['ed9845','e8814c','ffe6b1']))
s.group('Layered')
for x,y,z,w,h,c in [(-1.,14.,.38,6.,1.56,'4a8782'),(-5.94,10.,.14,5.87,1.95,'cf8275'),(5.,13,.26,5.97,1.45,'749762'),(-2.37,8.4,-.06,3.89,1.4,'7c8f54')]:
    s.puff((x,y,z),(w,4.1,h),c,FELT,.8,steps=62,rows=53,bump=.075,rate=1.7)
for j in range(8):
    s.puff((-.49+.4*cos(j*1.08),10.,2.53+.24*sin(j*1.08)),(.459,.43,.30),'f2e2cb',COTTON,.32,steps=27,bump=.022)
s.export()
