"""Openable Blender masters with the actual workpieces and their local pivots.
The video and the game both render in Unreal. Lens flares and depth fog are engine effects.
"""
from workshop import *
def rack(source,title):
    col=shelf(title)
    pivots,pieces=populate(source)
    for obj in pieces.values():
        keep(col,obj)
    return pieces
def lamps():
    scene.world.color=(.042,.079,.168)
    light('Moon bounce',(-3.1,3.42,8.01),(0.,0.,0.),7.93,564.,(.46,.657,1.))
    light('Lantern',(-1.23,-1.21,1.75),(0.,0.,.5),1.21,125.,(1.,.547,.17))
    light('Rim',(.32,.772,1.08),(0.,0.,.462),.657,54.,(1.,.639,.28))
def luna():
    scene.name='Luna • a dancing silk moth'
    pieces=rack('Luna','Four hinged silk wings')
    scene.frame_start=1
    scene.frame_end=64
    for k,p in pieces.items():
        if not k.startswith(('Fore','Hind')):continue
        rear=k.startswith('Hind')
        for frame in range(1,65):
            a=(frame-1)*tau/21.-(.467 if rear else .0)
            wave=sin(a)+.092*sin(2.*a+.18)
            tilt=9.+(28.2 if rear else 38.1)*wave
            p.rotation_quaternion=Quaternion((0.,1.,0.),math.radians(tilt*(-1 if k.endswith('R') else 1)))
            p.keyframe_insert('rotation_quaternion',frame=frame,group='Wingbeat')
    scene.frame_set(12)
    guests=rack('Skippers','Light motes • wingbeat response')
    for k,p in guests.items():
        i=int(k[7:9]);p.location=(1.79+(i%3)*.397,-1.57+(i//3)*.336,.037)
    lamps()
    shot((.24,3.86,3.91),(0.,0.,-.122),51.).name='Embroidered silk'
    save('Luna')
def portal():
    scene.name='The buttonhole • a folding sunflower'
    pieces=rack('Buttonhole','Golden ring and petals')
    scene.frame_start=1;scene.frame_end=72
    for k,p in pieces.items():
        if not k.startswith('Ray'):continue
        j=int(k[3:])
        for f in range(1,73,2):
            start=5+((j*4)%15)*.95
            u=smooth(0.,36.,f-start)
            p.scale=(max(.002,u*(1.-.583*math.sin(u*7.76)*(1.-u))),)*3
            p.rotation_quaternion=Quaternion((0,1,0),math.radians((1-u)*74.))
            for prop in ['scale','rotation_quaternion']:p.keyframe_insert(prop,frame=f,group='Petals')
    scene.frame_set(57)
    lamps()
    shot((.29,-5.97,1.03),(0.,0.,0.),42.).name='Petals'
    save('Portal')
def wood():
    scene.name='Bloom • Lantern Wood'
    rack('Grove','01 · Moss, gills and lamp cords')
    rack('Kindles','02 · Flower bells')
    rack('Wishes','03 · Moon, sky and lanterns')
    torch=rack('Acorn','04 · Acorn lantern')['Bearlight']
    pieces=rack('Pip','05 · Pip')
    arm=pieces['ArmR']
    grip=Vector((.0664,.014,-.193))
    aim=Vector((.1694,.0427,.0541))
    arm.rotation_quaternion=grip.rotation_difference(aim)
    torch.location=arm.location+arm.rotation_quaternion@grip
    moth=rack('Luna','06 · Keeper of the light')
    flowers=rack('Crowns','07 · Moon daisies')
    for flower in flowers.values():
        x,y,_=flower.location
        wait=9.51+8.04*((x-12.2)**2+(y-19.19)**2)**.5+4.2*sin(7.1*x)
        for step,scale in [(0.,.001),(14.,1.093),(24.,.989),(34.,1.)]:
            flower.scale=(scale,)*3
            flower.keyframe_insert(data_path='scale',frame=wait+step,group='As the light rises')
    scene.frame_start=1
    scene.frame_end=384
    scene.frame_set(1)
    root=object_of('Hover',None)
    for p in moth.values():p.parent=root
    root.location=(.628,.467,.792)
    root.scale=(.071,)*3
    lamps()
    for i,(x,y,z,power,dist) in enumerate(np.loadtxt('Work/Lantern/Lights.txt')):
        if y>16 or abs(x)>12:continue
        lamp=bpy.data.lights.new('Honey light %03d'%i,'POINT')
        lamp.energy=power*143.
        lamp.color=(1.,.392,.076)
        lamp.shadow_soft_size=.096
        obj=object_of(lamp.name,lamp)
        obj.location=(x,y,z-.042)
    shot((3.261,6.26,1.768),(4.249,10.614,1.46),41.72).name='Doorway'
    shot((-5.504,.793,7.512),(-4.051,6.267,7.732),39.43).name='Rising moon'
    shot((.22,-5.77,.909),(.135,0.,.832),45.68).name='Lamp walk'
    save('Lantern Wood')
if '--portal' in sys.argv:portal()
elif '--luna' in sys.argv:luna()
else:wood()
