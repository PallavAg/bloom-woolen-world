"""Comb out a few loose ends from the sunlit surfaces, keeping the parent light samples."""
from wisps import *
from ground import reference,SEA
s=Loom('Thistledown')
seed(44351)
keylist={1,2,5,9,10,12,14,16,18,19}
with open('Content/Loom/Valley.loom','rb') as f:
    n=struct.unpack('<4sI',f.read(8))[1]
    for i in range(n):
        label,nv,nf,layer,x,y,z=struct.unpack('<48sIIIfff',f.read(72))
        if layer:
            f.seek(72*nv+12*nf,1)
            continue
        label=label.split(b'\0')[0].decode()
        v=np.fromfile(f,'<f4',nv*18).reshape(-1,18)
        fcs=np.fromfile(f,'<i4',nf*3).reshape(-1,3)
        if v[:,1].max()<-3. or v[:,1].min()>24.:continue
        s.group(label,(x,y,z))
        for k in np.unique(v[:,8]):
            if int(k) not in keylist:continue
            use=fcs[v[fcs[:,0],8]==k]
            j,indices=np.unique(use,return_inverse=True)
            s.emit(v[j],indices.reshape(-1,3))
def centre(p,n):
    return (1.-smooth(4.16,8.482,abs(p[:,0]-p[:,1]*.266)))*(1.-smooth(13.,19.,p[:,1]))*smooth(-2.347,-.677,p[:,1])
def close(p,n):
    return centre(p,n)*(.087+.916*(1.-smooth(.736,3.81,p[:,1])))
def high(p,n):
    return centre(p,n)*smooth(-.441,.383,n[:,2])
def bank(p,n):
    _,_,d,w=reference(p[:,0],p[:,1])
    return (.21*high(p,n)+.79*close(p,n))*smooth(w+.042,w+.196,d)*smooth(SEA+.03,SEA+.18,p[:,2])
picked(s,LAWN,13291,.134,.00213,.281,1.147,bank)
picked(s,GRASS,4911,.073,.00136,.314,1.085,centre)
picked(s,COTTON,813,.161,.00389,.381,1.013)
picked(s,TREE,5621,.119,.00236,.316,1.05,lambda p,n:centre(p,n)*(.38+.62*(1.-smooth(4.,11.4,p[:,1]))))
picked(s,WATER,3618,.083,.002,.221,.87,centre)
picked(s,SAIL,1109,.068,.00187,.29,.941)
picked(s,CORD,832,.076,.00198,.199,.89)
picked(s,RAIL,2670,.083,.00208,.285,.86)
picked(s,BANK,4381,.121,.00261,.241,1.035,centre)
# Tufts in the walking direction lie flatter than the long, partially loose
# loops on either hem. Sample the original triangles to preserve their shadows.
def underfoot(p,n):
    front=1.-smooth(.92,3.74,p[:,1])
    return (.431+.569*front)*smooth(-2.113,-1.393,p[:,1])*smooth(-.34,.42,n[:,2])
def selvedge(p,n):
    _,_,d,w=reference(p[:,0],p[:,1])
    return underfoot(p,n)*smooth(.641,.938,d/np.maximum(.03,w))
def meadow(p,n):
    q,_,d,w=reference(p[:,0],p[:,1])
    dry=smooth(SEA+.021,SEA+.167,p[:,2])
    patch=(.361+.639*smooth(-.3,.281,wobble(p,1.983,.714)))
    mid=1.-smooth(.37,3.68,abs(d-w))
    return high(p,n)*dry*patch*smooth(w-.024,w+.049,d)*(.211+.789*mid)
picked(s,WALK,26879,.071,.00204,.189,.862,underfoot,17)
picked(s,WALK,8793,.094,.00194,.231,.969,selvedge,19)
picked(s,LAWN,29881,.133,.00208,.264,.961,meadow,20)
picked(s,BANK,4881,.086,.00188,.228,1.036,centre,17)
s.groups={k:v for k,v in s.groups.items() if k[1]==1}
s.export()
