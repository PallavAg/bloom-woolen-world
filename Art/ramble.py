"""One trunk over the ravine. Soft embroidered footfall islands and a twisted handrail."""
from glade import *
mush=['74733d','52623e','98a552','698044','9d974d','507059','7d8645']
def pad(p,r,c,moist=1.,material=MOSS,stretch=(1.,1.,1.)):
    a=np.array(stretch)*r*np.array([1.,rnd(.867,1.139),rnd(.689,.944)])
    puff(p,a,c,material,.286 if r<.22 else .437,steps=int(13+9*moist),bump=r*.077,rate=3/r,
        power=rnd(.83,1.01),nap=nap(moist*1033,.065,.00239,.207,5,border=.57))
def fiddle(p,h,a,color,quality=1.,w=.21):
    # A single paisley-shaped shoot is a continuous crook of five wound yarn plies.
    rot=rotate(rnd(-.18,.11),rnd(-.209,.217),a)
    t=np.linspace(0,1,26)
    arc=np.linspace(0.,tau*1.23,84)[1:]
    rr=w*np.linspace(1.,.18,len(arc))
    y=np.r_[.024*sin(t*6.+.141)*t,.009*sin(arc)]
    l=np.r_[t**1.43*w, w+rr*cos(arc)-w]
    z=np.r_[t*.736,.736+rr*sin(arc)]
    pts=p+v3(l,y,z)@rot.T*h
    thick=h*(.041+.032*smooth(.13,.735,z))*(.916+.091*sin(np.arange(len(pts))*.392))*(1.-.44*smooth(.915,1.,np.linspace(0,1,len(pts))))
    if quality>.67:
        cord(pts,thick,color,FERN,.143,turn=h*.257,count=4,sides=5,nap=nap(1193,.023,.00185,.174,5))
        trunk=t[4:13:3]
        for j,u in enumerate(trunk):
            pt=pts[3+j*3]
            for side in [-1,1]:
                target=rot@np.array([side*.079,.004,.036])*h
                puff(pt+target,(h*.093,h*.028,h*.039),rgb(color)*.874,FERN,.162,
                     rot=rot@rotate(0,-.548*side,0),steps=11,bump=.003,nap=nap(606,.025,.00167))
    else:tube(pts[::2],thick[::2],color,FERN,.184,sides=6,nap=nap(189,.024,.00187))
def spray(x,y,z,h,r,side,number,quality):
    p=np.array([x,y,z])
    for j in range(number):
        v=(j+.1)/number
        col=pick(['b97594','986497','b086ad','a95c94','ad719c','c68499'])
        pc=p+[side*rnd(-.39,.547)*r,rnd(-.44,.433)*r,0]
        hi=h*(.42+.658*v)
        tilt=.44*side*(.638-v)
        rd=rotate(0,tilt,0)
        fiddle(pc,hi,pi*(side<0)+rnd(-.721,.317),col,quality,w=rnd(.198,.249))
def path():
    seed(47108)
    s.group('Spindle')
    yy=np.linspace(-4.,7.944,351)[:,None]
    qq=np.linspace(-1.,1.,68)[None,:]
    rr=radius(yy)*1.095
    x=midline(yy)+qq*rr
    z=grade_at(x,yy)
    edge=smooth(.64,.996,abs(qq))
    xz=v3(x,yy,z)
    m=smooth(.424,.86,abs(qq)+.153*wobble(xz,4.14))
    wool=grade('ab6846','7d5b3d',.416+.255*sin(yy*6.-x*3.)+wobble(xz,3.8)*.413)
    tint=grade(wool,grade('53643e','92a34d',.46+.38*wobble(xz,2.195)),m)
    s.grid(xz,tint,LOG,.331,uv=v3(x,yy),loop=False,nap=nap(4710,.061,.00219,.183,6))
    # Retain exposed rolled layers under the log and a visible blanket stitch in its moss.
    a=np.linspace(-.014,-pi+.014,68)[None,::-1]
    u=cos(a)*(1.+.057*sin(15.*a+2.*yy)*sin(a)**2)
    x=midline(yy)+rr*u
    z=grade_at(midline(yy)+rr,yy)+.017+rr*(.66*sin(a)+.038*cos(a*17.+1.4*yy)*sin(a))
    geom=v3(x,yy,z)
    s.grid(geom,grade('5e4436','855342',.33+.21*cos(a*17+yy)+.14*sin(a*26-1.1*yy)),BARK,.322,loop=False,flip=True,
         nap=nap(1567,.067,.00271,.224,6))
    for j in range(11):
        t=np.linspace(-3.94,7.91,198)
        a=-.095-j*.28+.112*sin(1.35*t+j)
        r=radius(t)*1.095
        x=midline(t)+r*cos(a)
        z=grade_at(midline(t)+r,t)+.011+r*.665*sin(a)
        tube(v3(x,t,z),r*rnd(.032,.069),pick(['774432','5c4238','8c5d42']),BARK,.273,sides=8,nap=nap(615,.057,.00239,.184,5))
    # Moss patches on the edges never interrupt the walking ribbon.
    for side in [-1.,1.]:
        for i in range(72):
            y=rnd(-3.049,7.112)
            if rand()<.29 and y<2.:continue
            r=radius(y)
            x=midline(y)+r*side*rnd(.965,1.102)
            rad=rnd(.045,.162)
            z=grade_at(x,y)-.493*rad
            pad((x,y,z),rad,pick(mush),.762,stretch=(.674,1.45,1.028))
        for i in range(25):
            y=rnd(-3.2,7.31)
            x=midline(y)+radius(y)*side*1.016
            rad=rnd(.09,.29)
            z=grade_at(x,y)-.73*rad
            pad((x,y,z),rad,pick(mush),.715,stretch=(.618,1.456,.83))
    # Tall wooden posts lean into the weight of the hanging cable.
    s.group('Tow')
    posts=[]
    for y0,x0,r,h in [(-.289,-1.214,.093,.736),(4.36,1.294,.081,.654),(6.56,2.22,.067,.541)]:
        bottom=grade_at(midline(y0)-radius(y0)*.99,y0)
        a=np.array([x0,y0,bottom-.18]);b=np.array([x0-.043,y0+.01,bottom+h])
        if y0>0:b[2]-=.018
        posts.append(b-[0.,0.,.102])
        u=np.linspace(0.,1.,34)
        stem=a+(b-a)*u[:,None]
        tube(stem,r*(.952+.069*sin(7.*u)),'63483e',BARK,.233,sides=17,cap=False,bump=.004,nap=nap(2280,.042,.00214,.22,6))
        puff(b,(r*.987,r*.986,r*.486),'7e5a47',BARK,.204,steps=23,nap=nap(2840,.039,.00192,.219,5))
        t=np.linspace(0,tau*2.714,77)
        ring=b+v3((r+.013)*cos(t),(r+.013)*sin(t),-.041-.112*t/t[-1])
        cord(ring,.023,'d1a16c',CORD,.139,turn=.227,sides=5,nap=nap(1274,.029,.00178,.199,5))
    for a,b,slack in zip([[-2.8,-2.861,.471],posts[0],posts[1]],[*posts],[.129,.213,.154]):
        t=np.linspace(0,1,218)
        bend=sin(pi*t)**1.05
        path=np.asarray(a)+(np.asarray(b)-a)*t[:,None]+v3(-.054*bend,.012*sin(t*2*pi),-slack*bend)
        cord(path,.0189,'c19674',CORD,.109,turn=.204,sides=6,nap=nap(2447,.044,.00188,.222,5))
    # The hillside rises into the keeper's door. Side walls descend into blue wool.
    s.group('The landing')
    u=np.linspace(0,tau,179)[None,:]
    v=np.linspace(1.48,.001,141)[:,None]
    xx=4.312+4.736*v*cos(u)
    yy=10.81+4.433*v*sin(u)
    z=island(xx,yy)-.145-.217*smooth(.69,1.,v)-6.*smooth(.939,1.39,v)
    z+=.079*wobble(v3(xx,yy,z),1.974)
    s.grid(v3(xx,yy,z),grade('36564a','626b3c',.53+.434*sin(xx*2.7)*cos(yy*1.56)),MOSS,.509,uv=v3(xx,yy),nap=nap(136,.071,.00285,.216,5))
    a=np.linspace(-1.,1.,107)[None,:]
    y=np.linspace(6.684,11.72,198)[:,None]
    width=.456+2.09*smooth(6.68,9.6,y)
    x=midline(y)+width*a
    z=island(x,y)-.19*smooth(.76,1.,abs(a))-.117*smooth(7.499,6.684,y)
    d=abs(x-midline(y))
    pos=v3(x,y,z)
    tint=grade('805945','647242',smooth(.172,.49,d+.056*wobble(pos,3.5)))
    s.grid(pos,tint,MOSS,.326,uv=v3(x,y),loop=False,nap=nap(868,.051,.00226,.199,5))
    for side in [-1,1]:
        for i in range(113):
            y=rnd(6.945,11.943)
            width=.538+1.966*smooth(6.68,9.6,y)
            x=midline(y)+side*rnd(.532,width+.36)
            r=rnd(.065,.404)
            height=island(x,y)-.473*r
            pad((x,y,height),r,pick(mush+['32554e','3a624e','476046']),.558,stretch=(.866,1.,.98))
        for i in range(6):
            y=7.672+i*.639+rnd(-.194,.142)
            x=midline(y)+side*rnd(.729,1.489)
            spray(x,y,island(x,y)-.129,rnd(.19,.49),.276,-side,3,.515)
    for i in range(12):
        y=7.671+i*.274
        x=midline(y)+.094*cos(i*1.171)
        slope=(level(y+.11)-level(y-.11))/.22
        puff((x,y,level(y)-.044),(.338+rnd(-.035,.041),.139,.063),pick(['e0a85e','c79067','d98f50']),LOG,.23,steps=31,
             power=.691,rot=rotate(math.atan(slope),0,rnd(-.34,.35)),bump=.008,nap=nap(1472,.046,.00212,.196,5))
    # Moss wraps every post all the way under its knots.
    for x,y,z,r in [(-1.208,-.31,.091,.247),(-.976,-.55,.024,.294),
                    (1.31,4.45,-.229,.207),(2.239,6.45,.024,.186),
                    (1.655,-1.137,-.522,.431),(1.384,-1.686,-.557,.323)]:
        pad((x,y,z),r,pick(mush),.934)
    # First, soft shapes close to the lens. A few open coronets peer out of the mist below.
    for j,(x,y,h,r) in enumerate([(-1.89,-.16,-.166,.957),(3.068,.562,-.545,1.22),(-1.11,-1.726,-.159,.698),(-1.91,1.896,-.633,.934)]):
        s.group('Footing%d'%j)
        pad((x,y,h-.16),r,'436054',.723,stretch=(1.,1.1,.838))
        for a in range(21):
            u=rnd(0.,tau)
            d=rnd(.315,.993)
            cx=x+r*cos(u)*d
            cy=y+r*sin(u)*d
            if abs(cx-midline(cy))<.73:continue
            pad((cx,cy,h+r*sqrt(1.-d*d)*.595-.166),rnd(.096,.307),pick(mush),.834)
    s.group('Purple croziers')
    for p in [(-1.33,-1.806,.121,.447,.516,1,3),(-1.09,-1.614,.146,.407,.214,1,2),
              (-1.411,-1.622,.148,.69,.39,1,1),(1.505,-1.567,-.251,.514,.351,-1,3),
              (1.419,-1.165,-.366,.676,.508,-1,3),(2.041,-.716,.077,.645,.393,-1,3)]:
        spray(*p,.987)
    # Two larger unfurling spiral ferns lead the eye into the very first pair of lamps.
    s.group('Unfurling')
    for x,y,z,h,side in [(-1.34,-1.685,.143,.524,1.),(-1.558,-1.35,.085,.708,1.),(1.652,-1.537,-.096,.651,-1.)]:
        w=.207
        t=np.linspace(0.,1.,43)
        ar=np.linspace(0.,tau*1.329,167)[1:]
        r=w*np.linspace(1.,.143,len(ar))
        lateral=np.r_[.099*t**1.434,.099+w-r*cos(ar)]
        elevated=np.r_[.669*t,.669+r*sin(ar)]
        p=np.array([x,y,z])+h*v3(side*lateral,.063*sin(lateral*7.653),elevated)
        u=np.linspace(0.,1.,len(p))
        cord(p,h*.053*(.887+.131*sin(u*5.)-.376*smooth(.889,1.,u)),'a885b8',FERN,.146,turn=h*.199,count=4,sides=5,nap=nap(1096,.046,.00189,.197,5))
    seed(3713)
    s.group('Porch acolytes')
    for x,y,z,r in [(-1.65,-.52,.272,.361),(-1.912,.046,.437,.296),(2.366,-.16,.312,.619),(2.864,.526,.428,.519)]:
        puff((x,y,z),(r,r*1.26,r*.635),'356362',CAP,.345,steps=31,bump=.013,nap=nap(1694,.064,.00263,.246,6))
        for j in range(4):
            a=j*1.52+1.09
            axis=unit(np.array([cos(a)*.6,sin(a)*.632,.9]))
            p=(x,y,z)+axis*np.array([r,r*1.28,r*.637])
            puff(p,(.284*r,.216*r,.11*r),'c36d77',DOT,.179,steps=19,rot=stem_frame(axis),bump=.006,nap=nap(1311,.039))
