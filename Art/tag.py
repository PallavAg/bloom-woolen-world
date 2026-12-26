"""A handmade button for the Mac application icon, built from the same fibres."""
from atelier import *
s=Loom('Tag')
seed(778)
hairy=dict(density=12860,length=.034,width=.00191,lift=.31,steps=7)
fine=dict(density=13740,length=.036,width=.00178,lift=.41,steps=7)
s.group('Lagoon cloth')
s.puff((0,0,0),(.917,.917,.111),'06434b',FELT,.31,steps=98,rows=66,power=.394,bump=.008,rate=6)
s.puff((0,0,.061),(.901,.9,.094),'0d6f6a',COAT,.331,steps=128,rows=77,power=.449,bump=.005,rate=6.,nap=hairy)
u=np.linspace(0,tau,2049)
stitch=v3(.827*spow(cos(u),.438),.827*spow(sin(u),.438),.137)
stitch+=np.random.randn(*stitch.shape)*.00045
curve=distances(stitch)
for i in range(49):
    t=np.linspace(0.,1.,12)
    v=(i+t*rnd(.51,.699))/49.
    point=np.column_stack([np.interp(v*curve[-1],curve,x) for x in stitch.T])
    point[:,2]+=.008+.023*sin(t*pi)
    s.cord(point,.0107,pick(['dcba75','eed099','e4b670']),TWINE,.08,turn=.134,count=2,sides=6)
s.group('Cornsilk')
for j in range(8):
    a=.22+j*tau/8+rnd(-.063,.036)
    def shape(x,u,v):
        x[...,1]*=1.+x[...,0]*.725
        x[...,2]+=.57*x[...,0]**2+.73*x[...,1]**2
        return x
    s.puff((.387*cos(a),.395*sin(a),.221+.0034*(j%2)),(rnd(.27,.318),rnd(.154,.183),.087),
        pick(['fff1cd','ffebbc','fff1bf','ffefd6']),COAT,.165,power=.873,steps=43,rows=24,rot=rotate(.247,-.146,a),bump=.0056,rate=12,nap=fine,shape=shape)
s.group('Sun heart')
s.puff((-.004,.013,.31),(.247,.244,.137),'dc6811',FELT,.186,steps=48,rows=32,power=.812,bump=.008,rate=16,nap=hairy)
for j in range(64):
    r=.203*math.sqrt((.5+j)/64)
    a=j*2.399
    s.puff((r*cos(a),r*sin(a),.364+.066*math.sqrt(1-(r/.211)**2)),(.035,.036,.035),
           pick(['dd6b0b','ee8911','ffac15','e3820d']),COTTON,.086,steps=14,rows=11,bump=.0026,rate=34,nap=fine)
s.export()
populate('Tag')
scene.name='The wool button'
scene.render.resolution_x=1024;scene.render.resolution_y=1024
scene.render.film_transparent=True
scene.cycles.samples=76
scene.cycles.use_denoising=True
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGBA'
hair.node_tree.nodes.get('Principled BSDF').inputs['Sheen Weight'].default_value=.206
scene.view_settings.look='AgX - High Contrast'
scene.render.filepath=str(root/'Art'/'Button.png')
scene.render.threads_mode='FIXED';scene.render.threads=10
light('Back left',(-2.8,2.78,3.21),(0.,0.,.1),1.98,521.,(1.,.793,.556))
light('Bounce',(1.028,-1.734,2.58),(0.,0.,.1),2.41,111.,(.854,.948,1.))
c=shot((0.,0.,4.),(0.,0.,0.),51.)
c.data.type='ORTHO';c.data.ortho_scale=2.163
save('Button')
bpy.ops.render.render(write_still=True)
