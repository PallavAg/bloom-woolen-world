"""Save a real, editable Blender set and flower-pattern book for the game.
The runtime files are written directly by the sculptors, before this preview.
"""
from atelier import *
from ground import MILL, HUB
def shelf(label):
    c=bpy.data.collections.new(label)
    scene.collection.children.link(c)
    return c
def keep(collection,obj):
    collection.objects.link(obj)
    scene.collection.objects.unlink(obj)
    for part in obj.children:keep(collection,part)
def sun():
    lamp=bpy.data.lights.new('Sun through the linen','SUN')
    lamp.energy=3.16
    lamp.angle=.192
    lamp.color=(1.,.684,.392)
    obj=object_of('Honey light',lamp)
    obj.location=(-9.,11.,8.)
    obj.rotation_euler=Vector((.566,-.705,-.427)).to_track_quat('-Z','Y').to_euler()
    scene.world.use_nodes=True
    w=scene.world.node_tree
    n=w.nodes.get('Background')
    n.inputs[0].default_value=(.37,.47,.668,1.)
    n.inputs[1].default_value=.426
    behind=w.nodes.new('ShaderNodeLightPath')
    backdrop=w.nodes.new('ShaderNodeBackground')
    backdrop.inputs[0].default_value=(.018,.044,.097,1.)
    output=w.nodes.get('World Output')
    mixNode=w.nodes.new('ShaderNodeMixShader')
    w.links.new(behind.outputs['Is Camera Ray'],mixNode.inputs[0])
    w.links.new(n.outputs[0],mixNode.inputs[1])
    w.links.new(backdrop.outputs[0],mixNode.inputs[2])
    w.links.new(mixNode.outputs[0],output.inputs[0])
def botanical():
    pivots,flowers=populate('Petals')
    for j,(k,obj) in enumerate(flowers.items()):
        obj.location=(1.06*(j%3),1.02*(j//3%3),0.)
        if j>=9:obj.hide_set(True);obj.hide_render=True
        for geo in obj.children:
            if j>=9:geo.hide_set(True);geo.hide_render=True
    scene.name='The flower patterns'
    shot((1.,-2.77,4.61),(1.,1.,.45),36.)
    sun()
    visitors=shelf('Folded butterflies')
    _,wings=populate('Visitors')
    for item in wings.values():
        item.location.x+=3.03;item.location.z+=.095
        keep(visitors,item)
    save('Flowers')
def stage():
    bones={}
    for part,label in [('Folds','01 · Felt and trail'),('Bridge','02 · Blanket stitch'),('River','03 · Turquoise skeins'),('Mill','04 · Windmill'),('Meadow','05 · Plants and pebbles'),('Ridges','06 · Sky and hills')]:
        col=shelf(label)
        pivots,joints=populate(part)
        bones.update(joints)
        for key,obj in joints.items():
            keep(col,obj)
            if key=='Sails':
                obj.rotation_mode='XYZ'
                for frame,angle in [(1,0.),(360,2*pi)]:
                    obj.rotation_euler.y=-angle
                    obj.keyframe_insert('rotation_euler',frame=frame)
    fine=shelf('07 · Loose fibres')
    _,fringe=populate('Thistledown')
    for key,group in fringe.items():
        keep(fine,group)
        if key in bones:
            group.parent=bones[key]
            group.location=(0.,0.,0.)
    scene.name='Bloom • the valley'
    scene.frame_start=1;scene.frame_end=360
    sun()
    light('Amber card',(-1.,-.3,5.67),(0.,0.,.45),3.58,226.,(1.,.678,.44))
    light('Window bounce',(2.1,-2.07,3.42),(0.,0.,.65),3.7,128.,(.84,.91,1.))
    # Load the authored puppet, including editable keys, without external links.
    with bpy.data.libraries.load(str(root/'Art'/'Pip.blend'),link=False) as (src,dst):
        dst.objects=list(src.objects)
    col=shelf('08 · The traveler')
    anchor=object_of('Pip',None)
    anchor.rotation_euler.z=-.215
    anchor.location=(0.,0.,.014)
    for obj in dst.objects:
        if obj and obj.type in ['EMPTY','MESH']:
            col.objects.link(obj)
            if obj.parent is None:obj.parent=anchor
    # Accessible detail cameras are included beside the opening view.
    a=shot((-1.698,6.681,2.459),(1.644,7.558,.234),39.315)
    a.name='Crossing'
    b=shot((9.17,11.832,2.049),(6.728,15.497,1.572),40.908)
    b.name='The little door'
    d=shot((5.31,-6.287,6.827),(1.985,9.176,1.618),37.11)
    d.name='The whole valley'
    c=shot((.773,-5.58,1.292),(.773,.04,.869),46.89)
    c.name='Discovery'
    c.data.dof.use_dof=True;c.data.dof.aperture_fstop=1.85;c.data.dof.focus_distance=5.72
    scene.frame_set(1)
    scene.timeline_markers.new('Pip • idle',frame=1)
    scene.timeline_markers.new('Pip • walk',frame=145)
    scene.timeline_markers.new('Pip • leap',frame=179)
    scene.timeline_markers.new('Pip • the valley answers',frame=217)
    save('Valley')
if __name__=='__main__':
    if '--flowers' in sys.argv:botanical()
    else:stage()
