"""A sunflower buttonhole. The braided rim surrounds the actual view into the wood."""
from glade import *
seed(11295)
s.name='Buttonhole'
s.group('Portal')
def ring(r,y,n=250,a=0.,b=tau):
    t=np.linspace(a,b,n)
    return v3(r*sin(t),y,r*cos(t))
for i,(radius,thread,w,dye,k) in enumerate([(1.012,.203,.067,'873e2b',BARK),(.997,.223,.054,'f5cb63',CORD),
                                            (.96,.131,.025,'ffe89f',BULB),(1.069,.234,.024,'f8cc74',BELL)]):
    path=ring(radius,-.036 if i==2 or i==1 else -.008,359)
    cord(path,w,dye,k,.139,turn=thread,sides=6,cap=False,nap=nap(1500,.027,.00171,.185,5))
for i in range(15):
    a=i*tau/15.
    length=rnd(.192,.236)
    tilt=rnd(-.099,.055)
    ink=pick(['ff9843','f8a93c','f49a39','f78932'])
    n=rotate(0.,a,0.)
    p=np.array([sin(a),0,cos(a)])*1.17
    s.group('Ray'+str(i),[sin(a),0,cos(a)])
    puff(p,(.167,.065,length),ink,SAIL,.227,steps=24,taper=-.267,power=.867,rot=n@rotate(tilt,.164,0),bump=.008,nap=nap(3147,.029,.00169,.216,5))
    f=np.linspace(-1.7,1.76,38)
    braid=v3(.122*sin(f),-.053,cos(f)*length*.83)
    tube(p+braid@rotate(tilt,.164,0).T@n.T,.0087,'fddd87',TWINE,.115,sides=6)
    for step in range(5):
        t=np.linspace(-1.42+step*.62,-1.07+step*.62,7)
        z=.169*cos(t);x=.154*sin(t)
        line=v3(x,-.046,z)
        tube(p+line@rotate(tilt,.164,0).T@n.T,.0064,'fff3b7',BELL,.081,sides=5)
s.group('Spooling')
for j in range(27):
    a=j*tau/27.
    p=np.array([sin(a),0,cos(a)])*1.034+[0.,-.079,0.]
    puff(p,(.039,.023,.044),'ffecc1' if j%3 else 'efe280',BULB if j%3==0 else BELL,.086,
         steps=11,rot=rotate(0.,a,0.),nap=nap(1478,.024,.00146,.26,5))
    if j%3==0:haze(p,.301,.422)
for i in range(2):
    t=np.linspace(0.,tau,251)
    r=.928+.016*cos(t*11.+i*pi)
    p=v3(r*sin(t),-.072+.022*sin(t*11.+i*pi),r*cos(t))
    tube(p,.011,'fff6ad',BULB if i==0 else TWINE,.072,sides=5,nap=nap(3021,.024,.00137,.16,5))
s.export()
