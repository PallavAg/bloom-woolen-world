"""Small creatures folded from the scraps left over from the embroidered petals.
There are two moving, slightly cupped pieces of fabric on a body of dark thread.
"""
from loom import *
seed(60012)
s=Loom('Visitors')
puff,tube=s.puff,s.tube
nap=dict(density=6350,width=.00124,length=.013,lift=.234,steps=5)
dyes=[('e4781a','ffcf61','a84424'),('efe2b6','fff3ce','b87631'),
      ('df7842','ffb887','9b393d'),('f5b83c','ffe6a6','bb5529'),
      ('f1ddb1','fff2c9','8f6175'),('d86c54','ffa65e','a53e33')]
for i in range(12):
    anchor=np.array([float(i%4)*.53,float(i//4)*.431,0.])
    s.group('WingBody%d'%i,anchor)
    puff(anchor,(.009,.045,.008),'794328',COAT,.08,power=.883,taper=.116,steps=16,bump=.00062,nap=nap)
    puff(anchor+[0,.038,.001],(.012,.014,.013),'4a3026',COAT,.094,steps=14,nap=nap)
    mid,light,edge=dyes[(i+1)%6] if i else ('1d9b9c','94e5ca','125362')
    for sign in (-1,1):
        path=spline([[0,.047,.004],[.008*sign,.055,.012],[.015*sign,.061,.027],[.021*sign,.067,.024]],11)+anchor
        tube(path,.00159,'563636',CORD,.04,sides=5)
        puff(path[-1],(.0025,.00255,.00287),'d88e27',COAT,.06,steps=7)
    for sign,side in [(-1,'L'),(1,'R')]:
        s.group('Wing%s%d'%(side,i),anchor)
        for fg in [False,True]:
            # A broad tapered forewing and a round scallop cut from a second dye lot.
            angle=.424 if fg else -.637
            depth=.0017 if fg else -.00341
            length=rnd(.072,.077) if fg else rnd(.052,.055)
            width=rnd(.043,.048) if fg else rnd(.036,.041)
            turn=rotate(0.,-.137,angle)
            def shape(x,u,v):
                x[...,1]*=(1.+x[...,0]/length*.52)*(.974+.049*cos(u*8.))
                x[...,1]+=.293*x[...,0]**2/length
                x[...,2]+=.88*x[...,0]**2+.72*x[...,1]**2
                x[...,0]+=length*.977
                x[:]=x@turn.T
                x[...,0]*=sign
                return x
            v,_=puff(anchor+[0,0,depth],(length,width,.0065),mid,COAT,.061,
                 power=.972,steps=23,rows=12,bump=.00077,rate=34,nap=nap,shape=shape,flip=sign<0)
            r=norm(v[:,:3]-anchor)/length
            v[:,14:17]=grade(light,mid,smooth(.35,1.53,r))
            v[:,14:17]=mix(v[:,14:17],rgb(edge),smooth(1.69,1.84,r)[:,None])
            # Little French knots pass all the way through the cloth.
            for j in range(3 if fg else 2):
                x=np.zeros((1,1,3))
                a=j*(.47 if fg else .54)-.42
                x[0,0]=(.645*length*cos(a),width*sin(a)*.825,0.)
                p=anchor+shape(x,a,0)[0,0]+[0.,0.,depth]
                puff(p,(.0067,.0051,.0073),'fff1c6' if mid not in ('efe2b6','f1ddb1') else 'd27832',
                     COAT,.045,steps=7,rows=5,power=.99)
s.export()
