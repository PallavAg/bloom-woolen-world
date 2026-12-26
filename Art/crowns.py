"""The embroidered spots bloom as the little hand lantern rises off the moth."""
from glade import *
s.name='Crowns'
PETAL,HEART=55,56
count=0
palette=['fdf2de','ffb278','ffde96','f4999c','ffe6aa','d6c3f6','ff8067','9dcdd2']
anchors=np.loadtxt('Work/Lantern/Seats.txt')
for seat in anchors:
    key,quality,ring,number=seat[:4]
    seed(43359+int(key)*139)
    centre=seat[4:7]
    axes=seat[7:10]
    basis=seat[10:].reshape(3,3)
    outward=basis[:,2]
    pos=centre+outward*(axes[2]*.621)
    near=quality>.6
    # Keep the distant spots quiet. Stagger the star stitches so every hat
    # has some unadorned wool between the flowers.
    if np.linalg.norm(pos[:2]-[0.,6.])>21.:continue
    if ring==3:
        if int(number+int(key*.065))%3!=0:continue
    elif quality<.1:
        if int(2*ring+number+key)%7>1:continue
    elif (int(ring+number+int(6*quality))%3)==2:continue
    extent=min(.392,axes[0]*rnd(1.117,1.414))
    if ring==3:extent*=.857
    s.group('Calyx%04d'%count,pos)
    tint=pick(palette)
    n=pick([5,5,6,6,7])
    spin=rnd(0.,pi)
    for k in range(n):
        theta=k*tau/n+spin+rnd(-.037,.037)
        motion=rnd(-.256,.012)
        style=basis@rotate(0.,0.,theta)@rotate(rnd(-.19,.19),motion)
        # Pinch the inner end and lift the far end of the felt.
        def cup(p,u,v):
            p[...,2]+=.115*extent*(p[...,0]/(.49*extent))**2
            p[...,2]+=.036*extent*(p[...,1]/(.26*extent))**2
            p[...,1]*=(1.+.278*p[...,0]/(.49*extent))
            return p
        at=pos+style@np.array([.57,.0,.094])*extent
        plume=nap(568,.032,.00211,.207,5) if near else None
        puff(at,extent*np.array([rnd(.429,.523),.317*(5/n),.139]),rgb(tint)*rnd(.901,1.01),
             PETAL,.168,steps=14 if near else 9,rows=9 if near else 6,rot=style,power=.893,shape=cup,
             bump=.027*extent,nap=plume)
        if near:
            t=np.linspace(.25,.819,11)
            stitch=pos+v3(t,.027*sin(6.*t),.243+.071*(2.*t-1.13)**2)@style.T*extent
            tube(stitch,.028*extent,'ffd386',PETAL,.071,sides=4)
    puff(pos+outward*extent*.247,extent*np.array([.333,.317,.214]),'ffab34',HEART,.131,
         steps=16 if near else 11,rows=9 if near else 6,rot=basis,bump=.027*extent,nap=nap(1127,.022) if near else None)
    if near:
        for j in range(7):
            a=j*tau/7.
            bead=pos+extent*(basis@np.array([.211*cos(a),.211*sin(a),.403]))
            puff(bead,.052*extent,'ffdf76',HEART,.083,steps=7,rows=5)
    # The stitches nearest the heart catch the lantern's light. A separate
    # coordinate on the fabric lets the warmth fade towards each petal tip.
    for layer in (0,1):
        for vertices,faces in s.groups.get((s.key,layer),()):
            vertices[:,12]=np.linalg.norm(vertices[:,:3]-pos,axis=1)/extent
    count+=1
print('Moon daisies',count)
s.export()
