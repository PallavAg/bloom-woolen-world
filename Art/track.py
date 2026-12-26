"""Author the navigation ribbon and the sole-height lookup in the same coordinates."""
from ground import *
def tracks():
    path=Path('Content/Loom/Trail.bin')
    rows=trail.shape[0]
    # Steering is free inside the banks. The side clearances are measured in
    # metres at reference stations, interpolated between them for continuity.
    stations=np.array([
        (-1.21,.39,.51),(0.,.67,.657),(1.14,.879,.789),
        (2.14,.687,.661),(3.46,.706,.669),(4.71,.667,.595),
        (tBridge-.58,.58,.631),(tBridge-.095,.304,.304),
        (tBridge+.01,.267,.266),(tFar-.01,.267,.268),(tFar+.28,.39,.425),
        (tFar+.84,.69,.68),(10.926,.754,.752),(11.98,.786,.761),
        (12.634,.587,.613),(13.59,.711,.569),(14.63,.693,.653),
        (15.4,.594,.626),(16.9,.826,.81),(17.66,.876,.758),(18.33,.701,.677),(19.8,.51,.491)])
    tmin=-1.067
    tmax=float(tPath[-1]-.691)
    width=np.interp(tPath,stations[:,0],stations[:,1])
    right=np.interp(tPath,stations[:,0],stations[:,2])
    # Read back the true surface rather than estimating height with a collision capsule.
    ox,oy,step=-3.,-3.,.016
    nx,ny=804,1307
    zs=[]
    for y0 in range(0,ny,84):
        xx,yy=np.meshgrid(ox+step*np.arange(nx),oy+step*np.arange(y0,min(ny,y0+84)))
        z=surface(xx,yy)
        zs.append(z)
    heights=np.concatenate(zs).astype('f4')
    values=np.column_stack([tPath,trail,direction,width,right])
    with open(path,'wb') as stream:
        stream.write(struct.pack('<4sIII7f',b'BW01',rows,nx,ny,ox,oy,step,tmin,tmax,tBridge,tFar))
        values.astype('<f4').tofile(stream)
        heights.tofile(stream)
    print('Maps',path,'length',tmax,'bridge',tBridge,tFar)
tracks()
