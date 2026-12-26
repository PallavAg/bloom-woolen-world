"""Measure the rotating envelope, including stitches and loose fibres, in game metres."""
from pathlib import Path
import struct
import numpy as np

WOOD, BRASS, CORD = 6, 8, 16

def groups(root):
    for name in ['Valley','Thistledown']:
        with open(root/(name+'.loom'),'rb') as f:
            magic,n=struct.unpack('<4sI',f.read(8))
            assert magic == b'LOM1', f'Unknown loom format in {name}'
            for _ in range(n):
                tag,nv,nf,layer,*origin=struct.unpack('<48sIIIfff',f.read(72))
                label=tag.split(b'\0')[0].decode()
                if label in ('Sails','The mill'):
                    v=np.fromfile(f,dtype='<f4',count=nv*18).reshape((-1,18))
                    yield label,layer,np.array(origin),v
                else:f.seek(nv*72,1)
                f.seek(nf*12,1)

def clearance(root):
    house,rotor=[],[]
    for key,layer,p,mesh in groups(root):
        if key=='Sails':
            if rotor:assert np.allclose(hub,p)
            hub=p
            rotor.append(mesh[:,:3])
        else:
            origin=p
            house.append(mesh[:,[0,1,2,8]])
    assert len(rotor)==3, 'Expected stitched sails and both fiber layers'
    h=np.concatenate(house)
    tips=np.concatenate(rotor)
    # A triangle reaches its greatest radius at a vertex. Subtracting
    # this radius from the pivot height checks all angles without sampling.
    radial=np.linalg.norm((tips-hub)[:,[0,2]],axis=1)
    X,Y,Z=(h[:,:3]-origin).T
    # Restrict the trim to the front arch below the first window in Art/mill.py.
    door=(abs(X)<.29)&(Y<-.58)&(Z<.62)&np.isin(h[:,3].round(),[WOOD,BRASS,CORD])
    trim_top=h[door,2].max()
    rotor_bottom=hub[2]-radial.max()
    free=rotor_bottom-trim_top
    facade=h[(h[:,2]>=rotor_bottom)&(Y<-.49)&(Z<1.54),1].min()
    axial=facade-tips[:,1].max()
    print(f'{len(tips):,} rotating vertices. Vertical clearance {free*100:.2f} cm. '
          f'Facade clearance {axial*100:.2f} cm.')
    return free,axial


if __name__ == '__main__':
    gap,offset=clearance(Path(__file__).resolve().parents[1]/'Content'/'Loom')
    assert gap>0 and offset>0, 'The sails can reach the entrance or facade'
