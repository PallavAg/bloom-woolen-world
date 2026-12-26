from loom import *
class Garden:
    def __init__(self,sculpt):
        self.s=sculpt
    def sky(self):
        s=self.s
        s.group('Cyclorama')
        s.puff((0,6,0),88.,'284369',steps=52,rows=26,layer=2)
    def tree(self,x,y,z,h,color,detail=1.,root=None):
        s=self.s
        q=np.array([x,y,z])
        r=h*rnd(.129,.16)
        profile=h*rnd(.39,.416)
        lean=r*rnd(-.37,.36)
        path=spline([[0,0,-.068*h],[0,0,.095*h],[lean*.28,0,.194*h],[lean*.48,0,.29*h]],14)+q
        s.tube(path,np.linspace(.034*h,.023*h,len(path)),'aa5730',WOOD,.19,sides=14,guide=[1,0,0],bump=.005*h,rate=8)
        def shape(v,u,w):
            tap=.08*sin(u*3.+.8)+.035*sin(u*7.-.3)+.024*sin(u*5.+w*3.)
            v[...,0]*=1.+tap
            v[...,1]*=1.+tap
            return v
        nap=None if detail==0 else dict(density=detail*2570,width=.00254,length=.081,lift=.311,steps=8,border=1.31,fuzz=.146)
        s.puff(q+[lean*.71,0,h-profile],(r,r*.94,profile),color,TREE,.46,steps=int(26+detail*29),rows=int(28+detail*37),power=.940,taper=.292,bump=.0108*h,rate=2.48/r,bend=(lean*.41,-r*.14),nap=nap,shape=shape)
    def bush(self,x,y,z,r,c,detail=1.):
        nap=None if detail==0 else dict(density=detail*2340,width=.0024,length=.061,lift=.223,fuzz=.139,steps=6,border=.8)
        self.s.puff((x,y,z),np.array([1.,rnd(.82,1.28),rnd(.67,.97)])*r,c,BANK,.36,steps=int(21+18*detail),taper=.05,bump=.064*r,rate=2.8/r,rot=rotate(.22,rnd(-.4,.43),.11),nap=nap)
    def tuft(self,x,y,z,h,color,fl=6,detail=True):
        s=self.s
        for j in range(fl):
            a=j*2.4
            dist=h*rnd(.315,.839)
            top=np.array([cos(a)*dist,sin(a)*dist,h*rnd(.67,1.10)])
            path=spline([[0.,0.,-.04],top*[.16,.16,.37],top*[.55,.55,.78],top],14)+[x,y,z]
            v=np.linspace(0,1,len(path))
            nap=dict(density=2370,width=.0021,length=.027,steps=6) if detail else None
            s.tube(path,h*(.026+.049*sin(v*pi)**1.35),rgb(color)*rnd(.81,1.12),GRASS,.226,sides=9,nap=nap)
            if detail:
                # Lavender catkins are individually tied around a central wool stem.
                orig1,orig2=random.getstate(),np.random.get_state()
                for k in range(6):
                    a=k*2.42+.68*j
                    step=.482+k*.092+rnd(-.018,.018)
                    centre=respline(path,step*(len(path)-1))
                    radius=h*rnd(.032,.052)
                    bud=centre+radius*np.array([cos(a),sin(a),.18])
                    s.puff(bud,(radius,radius*.92,radius*1.38),rgb(color)*rnd(1.031,1.41),GRASS,.125,steps=8,rows=6,
                           rot=rotate(.51*cos(a),.51*sin(a),a),bump=.0011)
                random.setstate(orig1);np.random.set_state(orig2)
    def butter(self,x,y,z,h,c,detail=True):
        s=self.s
        dx=h*rnd(-.38,.38)
        tip=np.array([x+dx,y+.17*h,z+h])
        s.tube(spline([[x,y,z-.04],[x+dx*.3,y+.075*h,z+.69*h],tip],12),h*.028,'658047',GRASS,.165,sides=8)
        nap=dict(density=5405,length=.028,width=.0021,steps=5) if detail else None
        s.puff(tip,h*np.array([.159,.157,.164]),c,FLOWER,.198,steps=18,bump=.0027,nap=nap)
