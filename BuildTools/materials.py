"""Build the masters via the Unreal editor Python commandlet, including art sources."""
import unreal as u
import os
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
assets=u.AssetToolsHelpers.get_asset_tools()
ed=u.EditorAssetLibrary
me=u.MaterialEditingLibrary
dest='/Game/Felt'
ed.make_directory(dest)
def setp(a,**kw):
    for k,v in kw.items(): a.set_editor_property(k,v)
    return a
def texture(key):
    texpath=dest+'/'+key
    if not ed.does_asset_exist(texpath) or os.getenv("BLOOM_REFRESH_TEXTURES")=="1":
        job=setp(u.AssetImportTask(),filename=str(root/'Art'/(key+'.tga')),destination_path=dest,automated=True,replace_existing=True,save=True)
        assets.import_asset_tasks([job])
    tex=ed.load_asset(texpath)
    assert tex is not None
    setp(tex,srgb=False,compression_settings=u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP,never_stream=True,
         mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    ed.save_loaded_asset(tex,False)
    return tex
tex={k:texture(k) for k in ['Nap','Ply','Pile','Carded']}
def material(name, file, keys, wpo=None, instanced=False, window=0):
    if os.getenv('BLOOM_MILL_ONLY')=='1' and file not in ('felt','fringe'):return
    if os.getenv('BLOOM_COVER_ONLY')=='1' and name not in ('M_Title','M_Arc','M_Spool','M_Pasture'):return
    path=dest+'/'+name
    if ed.does_asset_exist(path):
        mat=ed.load_asset(path)
        me.delete_all_material_expressions(mat)
    else:
        mat=assets.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    setp(mat,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True)
    if window:setp(mat,blend_mode=u.BlendMode.BLEND_MASKED)
    if file=='halation':
        setp(mat,blend_mode=u.BlendMode.BLEND_ADDITIVE)
    if file=='loupe':
        setp(mat,material_domain=u.MaterialDomain.MD_POST_PROCESS,
             blendable_location=u.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM)
    if instanced:
        me.set_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    nodes={}
    def node(name,x,y,**props):
        obj=me.create_material_expression(mat,getattr(u,'MaterialExpression'+name),x,y)
        return setp(obj,**props)
    def source(key):
        if key in nodes: return nodes[key]
        x,y=-1250+(len(nodes)%2)*300,-700+(len(nodes)//2)*290
        if key in ['Plate','DistanceCM','Kind','Batting']:
            channels=dict(Plate='PPI_POST_PROCESS_INPUT0',DistanceCM='PPI_SCENE_DEPTH',
                          Kind='PPI_CUSTOM_STENCIL',Batting='PPI_CUSTOM_DEPTH')
            a=node('SceneTexture',x,y,scene_texture_id=getattr(u.SceneTextureId,channels[key]))
        elif key.startswith('UV'):
            a=node('TextureCoordinate',x,y,coordinate_index=int(key[-1]))
        elif key=='FlowerPrint':
            a=node('TextureObjectParameter',x,y,parameter_name='FlowerPrint',texture=tex['Nap'],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        elif key in ['Nap','Ply','Pile','Carded']:
            a=node('TextureObject',x,y,texture=tex[key],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        elif key=='WPos':
            a=node('WorldPosition',x,y,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        elif key in ['Tint','Nrm','Eye','Face','CamPoint']:
            a=node(dict(CamPoint='CameraPositionWS',Tint='VertexColor',Nrm='PixelNormalWS',Eye='CameraVectorWS',Face='TwoSidedSign')[key],x,y)
        else:
            a=node('VectorParameter',x,y,parameter_name=key,default_value=u.LinearColor(0,0,-100,0) if key.startswith('Pulse') else u.LinearColor(0,0,0,0))
        nodes[key]=a
        return a
    def custom(label,filename,inputs,prop,y):
        arg=[]
        for key in inputs:
            s=u.CustomInput()
            s.set_editor_property('input_name',key)
            arg.append(s)
        code=(root/'Art'/('forest.ush' if filename=='staple' else filename+'.ush')).read_text()
        if '// @mist' in code:code=code.replace('// @mist',(root/'Art'/'mist.ush').read_text())
        if filename=='staple':code=code.replace('// @strand','dye*=1.25; rim=pow(1.-face,1.69); sky=.113+.887*sky;')
        if '// @common' in code:code=code.replace('// @common',(root/'Art'/'light.ush').read_text())
        if '// @air' in code:code=code.replace('// @air',(root/'Art'/'air.ush').read_text())
        if '// @shaft' in code:code=code.replace('// @shaft',(root/'Art'/'shafts.ush').read_text())
        if name in ('M_Ride','M_Cocoon') and filename in ('felt','fringe'):
            cloth=(root/'Art'/'forest.ush').read_text().replace('// @mist',(root/'Art'/'mist.ush').read_text())
            if filename=='fringe':cloth=cloth.replace('// @strand','dye*=1.25; rim=pow(1.-face,1.69); sky=.113+.887*sky;')
            daylight=code.replace('return max(col,0.);','daylight=max(col,0.);')
            shade=cloth.replace('return max(col,0.);','shade=max(col,0.);')
            code='float3 daylight,shade;\n{\n'+daylight+'\n}\n{\n'+shade+'\n}\nreturn lerp(daylight,shade,smoothstep(.017,.551,Porthole.y));'
        if filename=='hem' and window<0:code=code.replace("return inside;","return 1.-inside;")
        if name=='M_Arc' and filename=='sky':
            code=code.replace('return col;', (root/'Art'/'selvedge.ush').read_text()+'\nreturn col;')
        if name in ('M_Pasture','M_Spool'):
            if filename=='motion':
                code=code.replace('return offset.yxz;', (root/'Art'/'caston.ush').read_text()+'\nreturn offset.yxz;')
            elif filename=='hem':
                code=('if(Weaving.y>.5){\n'
                      'float birth=Knot<.012 ? 4.36+(WPos.z*.01-.835)*.26 : Knot*5.8;\n'
                      'if(Weaving.x < birth)return 0.;}\n'+code)
            elif filename in ('felt','fringe'):
                code=code.replace('return max(col,0.);',(root/'Art'/'firstlight.ush').read_text()+'\nreturn max(col,0.);')
        typ=u.CustomMaterialOutputType.CMOT_FLOAT1 if filename=='hem' else u.CustomMaterialOutputType.CMOT_FLOAT3
        c=node('Custom',-420,y,description=label,inputs=arg,output_type=typ,code=code)
        for key in inputs:
            if not me.connect_material_expressions(source('Tint' if key=='Knot' else key),'A' if key=='Knot' else '',c,key):
                raise RuntimeError('Missing pin '+str(key))
        assert me.connect_material_property(c,'',prop)
    stitching=name in ('M_Pasture','M_Spool')
    if stitching:keys+=' Weaving Knot Cotton Honey'
    custom(name,file,keys.split(),u.MaterialProperty.MP_EMISSIVE_COLOR,-350)
    if window:
        custom('The buttonhole','hem',('WPos CamPoint Gate Porthole'+(' Weaving Knot' if stitching else '')).split(),u.MaterialProperty.MP_OPACITY_MASK,150)
    if wpo:
        pos='WPos UV0 UV1 UV3 Clock Spool Pulse0 Pulse1 Pulse2'
        if wpo=='motion':pos+=' Wake0 Wake1 Wake2 Wake3'
        if stitching:pos+=' Weaving Knot'
        if wpo=='unwind':pos='WPos UV1 UV2 UV3 Weaving HoopO HoopR HoopU Cotton Honey Rebound'
        if wpo=='rock':pos+=' StageShift Walker Luna Voyage'
        if wpo=='halopos':pos+=' StageShift Walker CamPoint Tint UV2'
        if wpo=='breeze':pos+=' UV2 Heights CamPoint'
        custom('Gentle motion',wpo,pos.split(),u.MaterialProperty.MP_WORLD_POSITION_OFFSET,540)
    me.layout_material_expressions(mat)
    me.recompile_material(mat)
    ed.save_loaded_asset(mat,False)
    u.log('BLOOM master saved '+name)
base='Pulse0 Pulse1 Pulse2 Wake0 Wake1 Wake2 Wake3 MinnowA MinnowB FlowerPrint LeftSole RightSole CamPoint Tint UV0 UV1 UV2 UV3 Nrm Eye Face WPos Walker Clock Spool'
material('M_Felt','felt',base+' Nap Ply Pile Carded','motion',True)
material('M_Fringe','fringe',base+' Nap','motion')
material('M_Horizon','sky','Eye WPos Nap Clock CamPoint')
material('M_Lint','silk','UV0 UV1 UV3 Clock Tint','breeze')
material('M_Loupe','loupe','Plate DistanceCM Kind Batting Objective')
wood='Pulse0 Pulse1 Pulse2 LeftSole RightSole CamPoint Tint UV0 UV1 UV2 UV3 Nrm Eye Face WPos Walker Clock Spool Nap Ply Pile Carded StageShift Firelight Luna Voyage NightSeed'
material('M_Forest','forest',wood,'rock')
material('M_Staple','staple',wood,'rock')
material('M_Dusk','dusk','Eye WPos Nap Clock CamPoint StageShift')
material('M_Halo','halation','Clock WPos CamPoint UV0 UV1 UV3 Tint Walker StageShift Eye Gate Porthole','halopos')
material('M_Rosette','rosette','Tint UV0 UV1 Nrm Eye Face WPos Clock Gate Porthole Nap Pile')
material('M_Pasture','felt',base+' Nap Ply Pile Carded','motion',True,-1)
material('M_Spool','fringe',base+' Nap','motion',False,-1)
material('M_Title','embroidery','Eye Face Nrm WPos Tint UV0 UV1 UV3 Nap Ply Pile Clock Weaving Knot Cotton Honey','unwind')
material('M_Arc','sky','Eye WPos Nap Clock CamPoint Weaving',None,False,-1)
material('M_Thicket','forest',wood,'rock',False,1)
material('M_Down','staple',wood,'rock',False,1)
material('M_Night','dusk','Eye WPos Nap Clock CamPoint StageShift',None,False,1)
for name,kind in [('M_Ride','felt'),('M_Cocoon','fringe')]:
    material(name,kind,base+' Nap Ply Pile Carded StageShift Firelight Luna Voyage NightSeed Porthole','motion')
u.log('BLOOM materials complete')
