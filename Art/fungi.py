"""The forest is pieced from bias-cut wool. The gills follow each cap's scalloped edge."""
from glade import *
def mushroom(name,x,y,z,r,c,stalk='584658',quality=.28,lean=0.,roll=.0,tip=.0,stem=0.,tall=.386,lamps=(),scatter=0,spots='cd797d',roots=-4.,lift=0.):
    s.group(name)
    a0=rnd(0,5);a1=rnd(0,5)
    R=rotate(tip,roll,a1*.1)
    frame=np.array([x,y,z])
    def hood(u,d,h=0.):
        wav=1.+(.032*sin(3.*u+a0)+.016*cos(5.*u+a1)+.007*sin(10.*u+2.))*d**.6
        return v3(d*wav*cos(u),d*wav*sin(u),h+(.029*sin(3.*u+a1)+.016*cos(2.*u+a0)+.009*sin(11.*u))*d**2)
    def point(u,d,h):
        return frame+(hood(u,d,h)@R.T)*r
    def top(u,d):
        return point(u,d,.031+tall*np.maximum(0.,1-d**2.58)**.67+.036*(1.-d**3)*cos(2.*u+a1)*d)
    def axis(t):
        return v3(x+lean*t+.048*r*sin(t*4.)*sin(pi*t),y+.053*r*sin(t*5.+a0)*t,(z+r*.145)*(1.-t)+roots*t)
    def girth(t):return (stem or r*.247)*(.877+.671*exp(-12.*t)+.373*t**1.7+lift*exp(-53.*(t-.516)**2))
    def back(u,t):
        p=axis(t);rho=girth(t)*(1.+.085*sin(u*6.+t*5.27+a1)+.039*sin(u*13.-t*3.76+a0)+.043*cos(u*4.-9.*t+a0))
        return p+v3(rho*cos(u),rho*sin(u),0)
    q=quality
    n=int(31+102*q);m=int(22+82*q)
    th=np.linspace(0,tau,n+1)[None,:]
    t=np.linspace(1.,0.,m)[:,None]
    # Vertical ridges in the trunk follow the growth of the mushroom.
    p=back(th,t)
    p=fleecy(p,.012*r,4.7/r,a0)
    ink=grade(rgb(stalk)*[.785,.71,.76],rgb(stalk)*[1.36,1.25,1.2],.54+.167*sin(th*11.+t*2.)+.17*sin(th*27.-t*11.12+a0)+.13*cos(th*18.+t*7.28))
    def barkmask(p,n):
        return smooth(-2.,-.13,p[:,2])*(.127+.873*smooth(.61,-.41,n[:,1]))
    s.grid(p,ink,STIPE,.439,nap=nap(q*q*1430,.095,.00292,.209,5,mask=barkmask))
    if q>.52:
        for i in range(int(20*q)):
            u=i*tau/int(20*q)+rnd(-.055,.055)
            t=np.linspace(rnd(.006,.073),rnd(.56,.76),51)
            pt=back(u+.036*sin(t*8.73+i),t)
            tube(pt,r*rnd(.009,.018),rgb(stalk)*rnd(.85,1.185),STIPE,.268,sides=7,nap=nap(247,.064,.00236,.164,5))
    if q>.61 or name in ('Sister','Duchess'):
        # Bound roots spread over banks and fall away into the cloud bed.
        for j in range(9):
            heading=a0+tau*j/9.
            u=np.linspace(0,1,28)
            foot=.707 if name=='Nest' else rnd(-1.059,-.33)
            width=stem or r*.25
            taper=.387*width*(1.-.867*u)
            dist=width*(.482+.33*u+1.21*u**2)
            z=foot+1.61*(1.-u)**2-.19*u
            centre=axis((float(frame[2])+r*.145-z)/(float(frame[2])+r*.145-roots))
            loc=centre+v3(cos(heading+.263*u)*dist,sin(heading+.263*u)*dist,0.)
            if name!='Nest' or sin(heading)>-.56:
                tube(loc,taper,rgb(stalk)*.923,STIPE,.321,sides=13,bump=.005,nap=nap(271,.056))
    # The ribbed underside is a continuous fluted sheet, with fewer ribs for distant caps.
    count=int(24+26*q)
    n=count*(9 if q>.5 else 6 if q>.21 else 4)
    u=np.linspace(0,tau,n+1)[None,:];d=np.linspace(.132,.936,int(12+28*q))[:,None]
    fold=.5+.5*cos(u*count+sin(3.*u+a1)*.88+.75*sin(d*3.+a1))
    h=.211*(1.-d)**2-.03-.047*(.15+.85*d)*fold**.791*(1.-smooth(.778,.938,d))+.065*smooth(.829,.927,d)
    p=point(u,d,h)
    dye=grade('734144','fbd390',(.158+.666*fold**.654+.061*cos(u*4.+a1))*(.488+.512*smooth(.205,.435,d)))
    p=fleecy(p,.0057*r,5.77/r,a0)
    s.grid(p,dye,GILL,.374,nap=nap(241*q,.069,.00267,.12,4))
    # One low rounded welt is rolled back around the edge of the hood.
    n=int(47+113*q)
    u=np.linspace(0,tau,n+1)[None,:]
    d=np.linspace(.946,.001,int(20+52*q))[:,None]
    p=top(u,d)
    arc=np.linspace(-pi*.658,.997,15)[:,None]
    d0=.89+.11*cos(arc)
    brim=point(u,d0,.025+.118*sin(arc))
    seal=np.linspace(0,1,9)[:,None]
    turn=point(u,.784+.0547*seal,.018-.099*seal)
    p=np.concatenate([turn,brim,p],axis=0)
    p=fleecy(p,.0084*r,3.7/r,a1)
    def mask(pos,normal):
        return (.19+.81*smooth(.61,-.35,normal[:,1]))*(.29+.71*smooth(-.34,.64,normal[:,2]*-1.))
    pigment=rgb(c)*(1.+wobble(p,2.1/r,a1)*.153+.043*sin(u*11.))[...,None]
    pigment[:16]*=np.linspace(.632,1.,16)[:,None,None]
    s.grid(p,pigment,CAP,.634,nap=nap(824*q*q,.082,.00298,.19,6,mask=mask))
    # An inner hem joins the fluted lining to the rolled outer edge.
    u=np.linspace(0.,tau,n+1)[None,:]
    v=np.linspace(0.,1.,8)[:,None]
    p=point(u,.843+.106*v,-.020+.057*v)
    s.grid(p,rgb(c)*.851,CAP,.346)
    if q>.475:
        ledge=point(np.linspace(0,tau,201),.918,-.089)
        tube(ledge,.012*r,rgb(c)*1.09,CAP,.333,sides=8,cap=False,nap=nap(581,.054,.00214,.181,5))
    # Needle-punched blush dots are separate, imperfectly circular pieces of felt.
    for j,(u0,num,dist) in enumerate([(a0,11,.824),(a1,7,.557),(a1+1.,4,.295)]):
        for i in range(num):
            u=u0+tau*i/num+rnd(-.133,.133)
            d=rnd(-.055,.055)+dist
            cen=top(u,d)
            scale=rnd(.072,.14)*r
            a=unit(top(u+.002,d)-cen)
            b=unit(top(u,d+.002)-cen)
            normal=unit(np.cross(b,a))
            rot=np.stack((a,np.cross(normal,a),normal),axis=1)@rotate(0,0,rnd(-.58,.58))
            axes=(scale,scale*rnd(.738,1.056),scale*.287)
            seats.append([len(seats),q,j,i,*(cen+normal*.0024*r),*axes,*rot.ravel()])
            puff(cen+normal*.0024*r,axes,rgb(spots)*rnd(.91,1.145),DOT,.29,
                 steps=int(10+14*q),rows=int(6+6*q),rot=rot,power=.849,bump=.033*scale,nap=nap(638*q,.045,.00256,.14,5))
    if name in ('Nest','Duchess','Porch','Orchid'):
        # Shallow blush patches follow the roll of the bound edge. Only a
        # sliver of the crown is visible from the log below these mushrooms.
        saved=random.getstate()
        before=np.random.get_state()
        seed({'Nest':8312,'Duchess':1461,'Porch':928,'Orchid':367}[name])
        def wrapped(u,b):
            return point(u,.89+.11*cos(b),.025+.118*sin(b))
        for j in range(16):
            a=j*tau/16.+rnd(-.102,.102)
            b=rnd(.28,.74)
            p0=wrapped(a,b)
            first=unit(wrapped(a+.002,b)-p0)
            second=unit(wrapped(a,b+.002)-p0)
            normal=unit(np.cross(first,second))
            span=rnd(.045,.091)*r
            basis=np.stack((first,np.cross(normal,first),normal),axis=1)@rotate(0.,0.,rnd(-.398,.398))
            seats.append([len(seats),q,3,j,*(p0-normal*(span*.04)),span,span*.636,span*.275,*basis.ravel()])
            puff(p0-normal*(span*.04),(span,span*.636,span*.275),rgb(spots)*rnd(.884,1.11),
                 DOT,.221,steps=23,rows=12,rot=basis,power=.873,bump=span*.041,nap=nap(973,.049,.00241,.175,5))
        random.setstate(saved)
        np.random.set_state(before)
    # Lamp roots go into the true fluted surface. A short curved peduncle carries each bell.
    if lamps or scatter:
        ornaments=list(lamps)
        for j in range(scatter):
            a=-pi*.5+1.32*sin(2.4*j+a0)
            d=rnd(.439,.825)
            k=point(a,d,-.186-rnd(.045,.189))
            ornaments.append((*k,r*rnd(.036,.057)))
        for i,(a,b,h,rad) in enumerate(ornaments):
            s.group(name+' lamp '+str(i),(a,b,h+rad*2.7))
            pos=np.array([a,b,h])
            delta=(pos-frame)@R
            angle=np.arctan2(delta[1],delta[0])
            d0=np.clip(np.linalg.norm(delta[:2])/r,.21,.913)
            start=point(angle+.091+.13*cos(i*3.),d0*.657,.175*(1.-d0*.82)**2-.032)
            if name=='Porch':
                start=point(angle-.198,d0*.741,.174*(1.-d0*.741)**2-.041)
            pathlamp(start,pos,rad,q,1.47)
        s.group(name)

def cottage():
    # Chunky plank door with an inset round window, embroidery and an iron knocker.
    s.group('Keeper')
    wall=np.array([4.17,10.982,.746])
    radius=.568
    def arch(x,y,z):
        return wall+v3(x,y+.194*x*x,z)
    for rr,yy,color in [(.691,.184,'553946'),(.578,-.016,'402632')]:
        a=np.linspace(-rr,rr,65)[None,:]
        h=.604+np.sqrt(np.maximum(0.,rr*rr-a*a))
        z=np.linspace(-.08,1.,15)[:,None]*h
        s.grid(arch(a,yy,z),color,BARK,.346,loop=False)
    for i in range(8):
        a=np.linspace(-.543+i*.136,-.543+(i+1)*.136-.006,11)[None,:]
        h=.593+np.sqrt(np.maximum(0.,.545**2-a*a))
        z=np.linspace(-.08,1.,32)[:,None]*h
        u=np.linspace(0,1,11)[None,:]
        s.grid(arch(a,-.061-.014*sin(u*pi),z),pick(['9a5331','99522c','9f5730','a45735']),DOOR,.275,uv=v3(a,z),loop=False,nap=nap(356,.043,.00265,.143,5))
        for j in range(3):
            t=np.linspace(0.,1.,23)
            x=a[0,0]+.028+j*.035+.006*sin(13*t+j*2.)
            tube(arch(x,-.078,h.min()*t),.0028,'6f3623',DOOR,.23,sides=4)
    def rim(r,y):
        t=np.linspace(0.,pi,99)
        a=np.r_[np.full(14,r),r*cos(t),np.full(14,-r)]
        z=np.r_[np.linspace(-.07,.59,15)[:-1],.59+r*sin(t),np.linspace(.59,-.07,15)[1:]]
        return arch(a,y,z)
    for r,width,ink in [(.737,.106,'67474a'),(.614,.079,'814235'),(.55,.028,'d98938')]:
        tube(rim(r,-.064),width,ink,BARK if r>.565 else BELL,.186,sides=13,nap=nap(1290,.054,.0022,.19,5))
    for a in np.linspace(0,pi,17):
        x=np.linspace(.645,.842,16)
        a1=a+.031*sin(np.linspace(0,pi,16))-.032*x
        tube(arch(x*cos(a1),-.154-.029*sin(np.linspace(0,pi,16)),.59+x*sin(a1)),.012,'e8b66d',CORD,.126,sides=6,nap=nap(774,.039))
    cen=arch(0.,-.111,.667)
    puff(cen,(.239,.035,.241),'ffd78e',WINDOW,.211,steps=45)
    for radius,ink in [(.27,'583534'),(.243,'a06536')]:
        cord(circle(cen+[0,-.026,0],radius,n=116),.023,ink,CORD,.147,sides=6,turn=.237,cap=False)
    for d in [[1.,0.,0.],[0.,0.,1.]]:
        tube(cen+[0,-.063,0]+np.array(d)*np.linspace(-.254,.254,18)[:,None],.022,'643021',DOOR,.13,sides=9)
    puff(arch(.364,-.155,.322),(.061,.078,.061),'fbb247',BRASS,.178,steps=20)
    haze(cen,1.15,.802)
    haze(arch(.357,-.213,.384),.72,.738)
    filament(arch(0.,-.36,.59),.599,2.02)
    filament(arch(.36,-.42,.375),.241,1.52)
    tube(arch(np.linspace(-.44,.44,38),-.089,.027),.016,'fbbb55',BULB,.15,sides=9)

def forest():
    seed(1917)
    # The near growths frame the trail. The gap just above the first rope is deliberately dark.
    mushroom('Porch',-2.89,1.279,1.976,2.971,'2a6466','355961',1.01,-.23,-.113,-.222,.683,.418,
       [(-1.477,-.517,1.262,.153),(-1.239,-.19,1.47,.147),(-.934,-.07,1.694,.139)],spots='db7770')
    mushroom('Orchid',5.363,1.681,2.211,2.218,'375563','355763',.739,-.314,.064,-.195,.648,.435,
       [(4.428,.642,1.832,.134),(4.94,.315,1.639,.095)],spots='d77270')
    mushroom('Nest',4.288,12.043,3.081,2.88,'303f66','694d59',.98,-.177,.015,-.297,.753,.47,
       [(2.578,11.49,2.326,.17),(3.04,11.07,2.261,.185),(3.449,11.06,2.43,.13),
        (5.02,10.541,2.44,.137),(5.488,10.731,2.219,.161)],spots='db7684',roots=-2.155,lift=.222)
    cottage()
    mushroom('Duchess',-1.565,8.94,2.315,2.729,'464763','5c4358',.763,-.539,-.146,-.213,.607,.476,
           [(-.374,7.562,1.449,.146),(.056,7.829,1.613,.142),(-2.829,7.449,1.175,.131)],spots='bb697b')
    mushroom('Sister',2.607,19.772,1.698,1.982,'344960','554256',.398,.1,.079,-.234,.408,.51,lamps=[(1.959,18.131,.674,.135),(2.616,18.179,.848,.151),(3.18,18.7,.672,.112)])
    mushroom('Edge',7.668,16.887,2.23,2.122,'365e64','4a555b',.388,.24,-.056,-.248,.415,.488,scatter=3)
    mushroom('Nook',-1.31,16.6,3.227,2.162,'435e6f','4f4c67',.34,-.71,.04,.092,.45,.471,scatter=3)
    mushroom('Watch',-4.04,12.329,1.244,1.447,'395a6b','485369',.31,.36,-.052,-.151,.338,.625,scatter=2)
    mushroom('Windward',-3.47,18.581,2.306,1.86,'3e5367','36536a',.306,-.06,-.071,-.211,.472,.637,scatter=3)
    # Each successive strip has its own hue and a different rhythm of empty space and light.
    seed(8878)
    for i in range(55):
        ring=i//11
        u=(i%11)*tau/11.+.307*ring+rnd(-.12,.12)
        span=11.36+5.435*ring+rnd(-1.28,1.07)
        x=2.+span*sin(u);y=6.+span*cos(u)
        if -5.<x<9.7 and -10.<y<21.4:continue
        r=rnd(1.38,3.45);z=rnd(.448,5.891)+ring*.669
        mushroom('Moonwood %02d'%i,x,y,z,r,pick(['335263','394a66','355863','555573','494461']),
             pick(['484458','354560','34485a']),.155 if ring==0 else .058,rnd(-.76,.76),rnd(-.15,.141),rnd(-.077,.091),r*rnd(.128,.275),rnd(.32,.61),scatter=2 if ring<3 else 1,roots=-7.)
    # From above we see a whole scalloped skyline of small distant homes.
    # From below the same stems stack into cool layers beyond the near trees.
    s.group('Blue distance')
    for j in range(3):
        count=41+j*4
        for i in range(count):
            a=(i+rnd(-.26,.26))*tau/count+.068*j
            r=25.+j*7.93+rnd(-2.84,2.81)
            x,y=2.+r*sin(a),6.+r*cos(a)
            h=rnd(3.6,7.63)+.671*j+1.35*cos(a*4.31+j)-1.83*cos(a-.23)
            d=rnd(1.26,3.61)
            z=np.linspace(-7.,h+.28,13)
            tube(v3(x+.673*sin(z*.245+i),y+.284*sin(z*.64+i),z),d*rnd(.165,.254)*(1.+.124*sin(z*.61)),'364553',STIPE,.52,sides=10,cap=False)
            x+=.673*sin(z[-1]*.245+i);y+=.284*sin(z[-1]*.64+i)
            t=np.linspace(.0,1.,11)[:,None]
            u=np.linspace(0,tau,27)[None,:]
            rad=d*sin(t*pi*.591)*(1.+.063*sin(u*3.04+a)+.035*cos(u*6.+.52))
            px,py=rad*cos(u),rad*sin(u)
            p=v3(x+px,y+py,h+d*(.519*(1.-t**2)+.037*cos(u*3.+1.)*t)+.09*px)
            s.grid(p,pick(['42537e','466575','434570','396278']),CAP,.83,flip=True)
            s.grid(v3(x+t*px[-1],y+t*py[-1],h+.19*(1.-t)**2+t*(p[-1,:,2]-h)),'cb8d76',GILL,.76,flip=False)
            for w in range(3 if j==0 else 1):
                b=a+rnd(-.63,.636);q=rnd(.4,.8)*d
                centre=[x-q*sin(b),y-q*cos(b),h-rnd(.345,.64)]
                puff(centre,(.091,.09,.116),'ffd599',FIRE,.144,steps=7)
                haze(centre,.865,.469)
    s.group('Nocturne')
    puff((1.,8.,0.),78.,'16283a',MOON,.35,steps=52,layer=2)
