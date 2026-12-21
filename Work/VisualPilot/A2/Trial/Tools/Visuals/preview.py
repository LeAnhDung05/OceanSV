"""Render the game's mesh library with Cycles, using field samples from SampleWorld.cpp."""
import bpy, mathutils, struct, sys, numpy as np
from pathlib import Path
from math import pi, sin, cos
base=Path(__file__).resolve().parents[2]
args=sys.argv[sys.argv.index('--')+1:]
folder=Path(args[0])
view=args[1]
inland=view in ('forest','falls','gorge','rapids','brook','spring','green','jade','cascade','moss','rain','gold','fern','glade','trail','bamboo','grove','fronds','dawn','ground','hollow','bank','dapple')
skyfile=folder/(view+'.sky')
weather=skyfile.is_file()
instant,wx,wy,breeze,cloud,rain,wet,swell,north,east,altitude,beam=(
    np.loadtxt(skyfile) if weather else (0,.933,.36,.57,.22,0.,0.,0.,-.38,.32,.91,1.))
samples=int(args[2])
width=int(args[3])
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=samples
if '--metal' in args:
    prefs=bpy.context.preferences.addons['cycles'].preferences
    prefs.compute_device_type='METAL'
    prefs.refresh_devices()
    if any(d.type=='METAL' for d in prefs.devices):
        for device in prefs.devices: device.use=(device.type=='METAL')
        scene.cycles.device='GPU'
scene.cycles.use_denoising=True
scene.cycles.max_bounces=4
scene.cycles.transparent_max_bounces=6
scene.render.resolution_x=width
scene.render.resolution_y=round(width*9/16)
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.filepath=str(folder/(view+'.png'))
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.world=bpy.data.worlds.new('Daylight')
scene.world.use_nodes=True
sky=scene.world.node_tree
bg=sky.nodes.get('Background')
atmo=sky.nodes.new('ShaderNodeTexSky')
atmo.sun_elevation=.66
atmo.sun_rotation=2.3
if hasattr(atmo,'sun_disc'): atmo.sun_disc=False
sky.links.new(atmo.outputs[0],bg.inputs[0])
bg.inputs[1].default_value=.20
# Optional CC0 environment for lighting studies. The game uses its own dynamic sky.
env=folder/'cloud_layers_2k.hdr'
if env.is_file():
    texture=sky.nodes.new('ShaderNodeTexEnvironment')
    texture.image=bpy.data.images.load(str(env))
    coord=sky.nodes.new('ShaderNodeTexCoord')
    orient=sky.nodes.new('ShaderNodeMapping')
    orient.inputs['Rotation'].default_value[2]=.73
    orient.inputs['Location'].default_value[2]=.36
    sky.links.new(coord.outputs['Generated'],orient.inputs['Vector'])
    sky.links.new(orient.outputs[0],texture.inputs[0])
    sky.links.new(texture.outputs[0],bg.inputs[0])
    bg.inputs[1].default_value=1.54

def light(rot,strength):
    sun=bpy.data.lights.new('Sun','SUN')
    sun.angle=.028
    sun.energy=strength
    sun.color=(1.,.90,.75)
    ob=bpy.data.objects.new('Sun',sun)
    scene.collection.objects.link(ob)
    ob.rotation_euler=rot
if not inland and not weather:
    light((.62,-.53,-1),4.9)
    light((-.58,.41,1.7),1.04)
scene.view_settings.exposure=.52 if view in ('grove','ridge','path','trail','bamboo','cinnamon','walk','tre','que') else .10

if weather:
    incoming=mathutils.Vector((-east,-north,-altitude)).normalized()
    light(incoming.to_track_quat('-Z','Y').to_euler(),(19.2 if inland else 6.74)*beam)
    bpy.data.lights['Sun'].color=(1.,.69+.21*altitude,.43+.36*altitude)
    bpy.data.lights['Sun'].angle=.013+.065*cloud
    scene.view_settings.exposure=(.43 if view=="jade" else .82) if inland else -.04
    if env.is_file():
        grade=sky.nodes.new('ShaderNodeHueSaturation')
        grade.inputs['Saturation'].default_value=1.-.69*rain
        sky.links.new(texture.outputs[0],grade.inputs['Color'])
        storm=sky.nodes.new('ShaderNodeMixRGB')
        storm.blend_type='MULTIPLY'
        storm.inputs[0].default_value=rain
        storm.inputs[2].default_value=(.48,.66,.84,1.)
        sky.links.new(grade.outputs[0],storm.inputs[1])
        sky.links.new(storm.outputs[0],bg.inputs[0])
        orient.inputs['Rotation'].default_value[2]=mathutils.Vector((east,north)).to_2d().angle_signed(mathutils.Vector((.61,-.7)))
    bg.inputs[1].default_value=((1.85 if inland else 1.53) if env.is_file() else .2)*(1.-.64*rain)
if inland and not weather:
    scene.view_settings.exposure=.81
    bg.inputs[1].default_value=1.52 if env.is_file() else .18
    # Directional sun and shadowed volume. Use actual tree geometry as the light mask.
    angle=next((float(a[6:]) for a in args if a.startswith('--sun=')),-.32)
    incoming=mathutils.Vector((angle,.58,-.91)).normalized()
    light(incoming.to_track_quat('-Z','Y').to_euler(),26.3)
    bpy.data.lights['Sun'].color=(1.,.766,.445)
    bpy.data.lights['Sun'].angle=.012
if inland:
    # Diffuse sky bounce under the canopy for the standalone Cycles rig.
    for station in [55,71,77,84,93,102,112]:
        skyfill=bpy.data.lights.new('Diffuse canopy bounce','AREA')
        skyfill.energy=446*(1.-.58*rain)
        skyfill.shape='DISK'
        skyfill.size=8.
        skyfill.color=(.75,.88,1.)
        ob=bpy.data.objects.new('Diffuse canopy bounce',skyfill)
        scene.collection.objects.link(ob)
        ob.location=(-75.4,-station,5.4+.084*station)


def mat(label,color=None,texture=None,rough=.61,noise=0,trans=0):
    result=bpy.data.materials.new(label)
    result.use_nodes=True
    nodes=result.node_tree.nodes
    def link(a,b): result.node_tree.links.new(a,b)
    bs=nodes.get('Principled BSDF')
    bs.inputs['Roughness'].default_value=rough
    col=nodes.new('ShaderNodeVertexColor')
    col.layer_name='Tint'
    color_input=col.outputs[0]
    if texture:
        def tex(part):
            res='2k' if texture in ('coast_sand_05','mossy_sandstone','mud_forest','fern_02','grass_medium_02','rock_moss_set_02') else '1k'
            img=bpy.data.images.load(str(base/'Content/Art/Surfaces'/(texture+'_'+part+'_'+res+'.jpg')),check_existing=True)
            if part!='diff': img.colorspace_settings.name='Non-Color'
            obj=nodes.new('ShaderNodeTexImage')
            obj.image=img
            return obj.outputs[0]
        mix=nodes.new('ShaderNodeMixRGB')
        mix.blend_type='MULTIPLY'
        mix.inputs[0].default_value=.98
        link(color_input,mix.inputs[1])
        link(tex('diff'),mix.inputs[2])
        color_input=mix.outputs[0]
        link(tex('rough'),bs.inputs['Roughness'])
        normal=nodes.new('ShaderNodeNormalMap')
        normal.inputs['Strength'].default_value=.63
        split=nodes.new('ShaderNodeSeparateXYZ')
        invert=nodes.new('ShaderNodeMath')
        invert.operation='SUBTRACT'
        invert.inputs[0].default_value=1
        merge=nodes.new('ShaderNodeCombineXYZ')
        link(tex('nor_dx'),split.inputs[0])
        link(split.outputs[1],invert.inputs[1])
        link(invert.outputs[0],merge.inputs[1])
        link(split.outputs[0],merge.inputs[0])
        link(split.outputs[2],merge.inputs[2])
        link(merge.outputs[0],normal.inputs['Color'])
        link(normal.outputs[0],bs.inputs['Normal'])
        if label in ('ScanFern','ScanGrass'):
            link(tex('alpha'),bs.inputs['Alpha'])
            bs.inputs['Subsurface Weight'].default_value=.12
            bs.inputs['Subsurface Scale'].default_value=.0009
        if label in ('Mud','Cliff','ScanFern','ScanGrass','ScanStone','Forest','Bark'):
            gloss=nodes.new('ShaderNodeMath')
            gloss.operation='MULTIPLY'
            gloss.inputs[1].default_value=(.68 if label in ('ScanStone','Mud') else 1.)*(1.-wet*.57)
            link(bs.inputs['Roughness'].links[0].from_socket,gloss.inputs[0])
            link(gloss.outputs[0],bs.inputs['Roughness'])
            if wet: bs.inputs['Coat Weight'].default_value=.29*wet
    if label=='Forest':
        shade=nodes.new('ShaderNodeMixRGB')
        shade.blend_type='MULTIPLY'
        shade.inputs[0].default_value=1.
        link(color_input,shade.inputs[1])
        shade.inputs[2].default_value=(.58,.61,.41,1.)
        color_input=shade.outputs[0]
    if label=='Beach':
        bs.inputs['Coat Weight'].default_value=.16+.45*wet
    if label=='Ravine':
        bs.inputs['Roughness'].default_value=.29
        result.node_tree.links.remove(bs.inputs['Roughness'].links[0])
    if label=='Canvas':
        grey=nodes.new('ShaderNodeRGBToBW')
        link(mix.inputs[2].links[0].from_socket,grey.inputs[0])
        link(grey.outputs[0],mix.inputs[2])
    if color: bs.inputs['Base Color'].default_value=(*color,1)
    else: link(color_input,bs.inputs['Base Color'])
    if noise:
        coord=nodes.new('ShaderNodeTexCoord')
        pattern=nodes.new('ShaderNodeTexNoise')
        pattern.inputs['Scale'].default_value=noise
        pattern.inputs['Detail'].default_value=5
        link(coord.outputs['Object'],pattern.inputs['Vector'])
        bump=nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value=.09 if label=='Skin' else (.38 if label!='Ocean' else .16)
        bump.inputs['Distance'].default_value=1.4/noise if label!='Ocean' else 1.04/noise
        link(pattern.outputs[0],bump.inputs['Height'])
        link(bump.outputs[0],bs.inputs['Normal'])
        mix=nodes.new('ShaderNodeMixRGB')
        mix.blend_type='MULTIPLY'
        mix.inputs[0].default_value=.25 if label=='Ocean' else .36
        link(color_input,mix.inputs[1])
        link(pattern.outputs[0],mix.inputs[2])
        link(mix.outputs[0],bs.inputs[0])
    if trans:
        bs.inputs['IOR'].default_value=1.333
        bs.inputs['Transmission Weight'].default_value=trans
    if label=='Ocean':
        bs.inputs['Roughness'].default_value=.085+.094*breeze
        bump.inputs['Strength'].default_value=.116+.32*breeze
        pattern.inputs['Scale'].default_value=4.31+2.55*breeze
        salt=nodes.new('ShaderNodeTexNoise')
        salt.inputs['Scale'].default_value=6.4
        salt.inputs['Roughness'].default_value=.62
        salt.inputs['Detail'].default_value=6
        salt.inputs['Distortion'].default_value=.52
        link(coord.outputs['Object'],salt.inputs[0])
        add=nodes.new('ShaderNodeMath')
        add.operation='MULTIPLY_ADD'
        link(col.outputs['Alpha'],add.inputs[0])
        add.inputs[1].default_value=.38
        link(salt.outputs[0],add.inputs[2])
        holes=nodes.new('ShaderNodeValToRGB')
        holes.color_ramp.elements[0].position=.708-.067*swell
        holes.color_ramp.elements[1].position=.84-.065*swell
        link(add.outputs[0],holes.inputs[0])
        paint=nodes.new('ShaderNodeMixRGB')
        link(holes.outputs[0],paint.inputs[0])
        link(mix.outputs[0],paint.inputs[1])
        paint.inputs[2].default_value=(.72,.89,.92,1.)
        link(paint.outputs[0],bs.inputs[0])
        gloss=nodes.new('ShaderNodeMapRange')
        gloss.inputs['To Min'].default_value=.087+.064*breeze
        gloss.inputs['To Max'].default_value=.56
        link(holes.outputs[0],gloss.inputs[0])
        link(gloss.outputs[0],bs.inputs['Roughness'])
    if label=='Skin':
        bump.inputs['Strength'].default_value=.11
        mix.inputs[0].default_value=.44
        bs.inputs['Subsurface Weight'].default_value=.093
        bs.inputs['Subsurface Scale'].default_value=.003
    if label in ('Current','Cascade'):
        # Travel in current space. Use seconds for falling jets, metres for channel ripples.
        mapping=nodes.new('ShaderNodeMapping')
        mapping.inputs['Scale'].default_value=(1.07,.59 if label=='Cascade' else .94,1.)
        mapping.name='Drift'
        link(coord.outputs['UV'],mapping.inputs[0])
        link(mapping.outputs[0],pattern.inputs['Vector'])
        pattern.inputs['Scale'].default_value=6.2
        bump.inputs['Distance'].default_value=.029 if label=='Current' else .052
        bump.inputs['Strength'].default_value=.56
        if label=='Current':
            # Capillary ripples, distinct from the long dynamic mesh displacement.
            cap=nodes.new('ShaderNodeTexNoise')
            cap.inputs['Scale'].default_value=31
            cap.inputs['Detail'].default_value=3.
            link(mapping.outputs[0],cap.inputs['Vector'])
            micro=nodes.new('ShaderNodeBump')
            micro.inputs['Strength'].default_value=.29
            micro.inputs['Distance'].default_value=.0075
            link(cap.outputs[0],micro.inputs['Height'])
            link(bump.outputs[0],micro.inputs['Normal'])
            link(micro.outputs[0],bs.inputs['Normal'])
        # Higher frequency ripples sit on the advancing current.
        mix.inputs[0].default_value=.53
        if label=='Current':
            froth=nodes.new('ShaderNodeValToRGB')
            ramp=froth.color_ramp
            ramp.elements[0].position=.544
            ramp.elements[0].color=(0.,0.,0.,1)
            ramp.elements[1].position=.736
            ramp.elements[1].color=(.87,.97,.955,1.)
            link(pattern.outputs[0],froth.inputs[0])
            film=nodes.new('ShaderNodeMixRGB')
            film.inputs[0].default_value=.67
            film.blend_type='ADD'
            link(mix.outputs[0],film.inputs[1])
            link(froth.outputs[0],film.inputs[2])
            link(film.outputs[0],bs.inputs[0])
        if label=='Cascade':
            bs.inputs['Emission Color'].default_value=(.081,.106,.123,1.)
            bs.inputs['Emission Strength'].default_value=1.64
            alpha=nodes.new('ShaderNodeMapRange')
            alpha.inputs[1].default_value=.28
            alpha.inputs[2].default_value=.73
            alpha.inputs[3].default_value=.017
            alpha.inputs[4].default_value=.89
            link(pattern.outputs[0],alpha.inputs[0])
            mask=nodes.new('ShaderNodeAttribute')
            mask.attribute_name='Density'
            fade=nodes.new('ShaderNodeMath')
            fade.operation='MULTIPLY'
            link(mask.outputs['Fac'],fade.inputs[0])
            link(alpha.outputs[0],fade.inputs[1])
            link(fade.outputs[0],bs.inputs['Alpha'])
    if label=='Foam':
        # The renderer and the flow shader share a radial opacity falloff for splash quads.
        uv=nodes.new('ShaderNodeTexCoord')
        radius=nodes.new('ShaderNodeVectorMath')
        radius.operation='DISTANCE'
        radius.inputs[1].default_value=(.5,.5,0.)
        link(uv.outputs['UV'],radius.inputs[0])
        opacity=nodes.new('ShaderNodeMapRange')
        opacity.inputs['From Max'].default_value=.5
        opacity.inputs['To Min'].default_value=.78
        opacity.inputs['To Max'].default_value=0.
        link(radius.outputs['Value'],opacity.inputs[0])
        link(opacity.outputs[0],bs.inputs['Alpha'])
    if label=='Foliage':
        coord=nodes.new('ShaderNodeTexCoord')
        wave=nodes.new('ShaderNodeTexWave')
        wave.bands_direction='Y'
        wave.inputs['Scale'].default_value=7
        wave.inputs['Distortion'].default_value=1.1
        split=nodes.new('ShaderNodeSeparateXYZ')
        link(coord.outputs['UV'],split.inputs[0])
        def scalar(op,x,y):
            f=nodes.new('ShaderNodeMath')
            f.operation=op
            if isinstance(x,float): f.inputs[0].default_value=x
            else: link(x,f.inputs[0])
            if isinstance(y,float): f.inputs[1].default_value=y
            else: link(y,f.inputs[1])
            return f.outputs[0]
        axis=scalar('ABSOLUTE',scalar('SUBTRACT',split.outputs[0],.5),0.)
        vein=scalar('MAXIMUM',scalar('SUBTRACT',1.,scalar('MULTIPLY',axis,41.)),0.)
        uv=nodes.new('ShaderNodeCombineXYZ')
        link(axis,uv.inputs[0])
        link(scalar('SUBTRACT',split.outputs[1],scalar('MULTIPLY',axis,.48)),uv.inputs[1])
        link(uv.outputs[0],wave.inputs['Vector'])
        spot=nodes.new('ShaderNodeTexNoise')
        spot.inputs['Scale'].default_value=9.
        spot.inputs['Detail'].default_value=6.
        link(coord.outputs['Object'],spot.inputs[0])
        fine=scalar('ADD',scalar('MULTIPLY',wave.outputs[0],.23),vein)
        pigment=nodes.new('ShaderNodeMixRGB')
        pigment.blend_type='MULTIPLY'
        pigment.inputs[0].default_value=1.
        link(color_input,pigment.inputs[1])
        tone=scalar('ADD',scalar('MULTIPLY',spot.outputs[0],.86),.36)
        link(scalar('ADD',tone,scalar('MULTIPLY',fine,.54)),pigment.inputs[2])
        color_input=pigment.outputs[0]
        link(color_input,bs.inputs['Base Color'])
        bs.inputs['Roughness'].default_value=.44-.19*wet
        bs.inputs['Coat Weight'].default_value=.29*wet
        bump=nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value=.18
        bump.inputs['Distance'].default_value=.001
        link(scalar('ADD',fine,scalar('MULTIPLY',spot.outputs[0],.44)),bump.inputs['Height'])
        link(bump.outputs[0],bs.inputs['Normal'])
        through=nodes.new('ShaderNodeBsdfTranslucent')
        link(color_input,through.inputs[0])
        mix=nodes.new('ShaderNodeMixShader')
        mix.inputs[0].default_value=.27
        link(bs.outputs[0],mix.inputs[1])
        link(through.outputs[0],mix.inputs[2])
        link(mix.outputs[0],nodes.get('Material Output').inputs[0])
    return result
materials=[mat('Paint'),mat('Foliage',rough=.42),mat('Bark',texture='palm_tree_bark'),
           mat('Skin',rough=.41,noise=742),mat('Fibres',noise=243),mat('Flint',noise=61),
           mat('Beach',texture='coast_sand_05'),mat('Forest',texture='forest_floor'),
           mat('Ocean',rough=.14,noise=6.45,trans=.31),mat('Foam',noise=18),mat('Canvas',texture='fabric_pattern_05'),mat('Cliff',texture='mossy_sandstone'),mat('Cane',rough=.43,noise=64),
           mat('Ravine',texture='mossy_rock'),mat('Current',rough=.083,noise=9,trans=.51),
           mat('Cascade',rough=.23,noise=12,trans=.11),
           mat('ScanStone',texture='rock_moss_set_02'),mat('ScanFern',texture='fern_02'),
           mat('ScanGrass',texture='grass_medium_02'),mat('Mud',texture='mud_forest')]

def mesh(name,v,faces):
    m=bpy.data.meshes.new(name)
    m.from_pydata((v[:,[1,0,2]]*.01).tolist(),[],faces[:,::-1].tolist())
    m.update()
    indices=np.asarray(faces[:,::-1].flatten(),dtype=np.int32)
    c=m.color_attributes.new('Tint','FLOAT_COLOR','POINT')
    c.data.foreach_set('color',np.column_stack((v[:,10:13],v[:,9] if name=='Water' else np.ones(len(v)))).astype('f').ravel())
    u=m.uv_layers.new()
    uv=v[indices,6:8].copy()
    uv[:,1]=1-uv[:,1]
    u.data.foreach_set('uv',uv.astype('f').ravel())
    for mat in materials: m.materials.append(mat)
    m.polygons.foreach_set('material_index',v[faces[:,0],8].astype(np.int32))
    m.polygons.foreach_set('use_smooth',np.ones(len(faces),dtype=np.bool_))
    return m
models={}
plant_weights={}
moving_plants=[]
with (base/'Content/Art/Island.osm').open('rb') as inp:
    tag,n=struct.unpack('<4sI',inp.read(8))
    for i in range(n):
        key,nv,ni=struct.unpack('<24sII',inp.read(32))
        key=key.rstrip(b'\0').decode()
        verts=np.frombuffer(inp.read(nv*52),dtype='<f4').reshape(-1,13)
        faces=np.frombuffer(inp.read(ni*4),dtype='<u4').reshape(-1,3)
        verts=verts.copy()
        scans=verts[:,8]>=9
        verts[scans,8]+=7
        textile=verts[:,8]==6
        verts[textile,10:13]*=3.15
        verts[textile,8]=10
        verts[verts[:,8]==7,8]=12
        crag=verts[:,8]==8
        verts[crag,10:13]*=np.array([.68,.78,.67])
        verts[crag,8]=13
        models[key]=mesh(key,verts,faces)
        plant_weights[key]=verts[:,9].copy()
def place(key,x=0,y=0,z=0,yaw=0,scale=1):
    ob=bpy.data.objects.new(key,models[key])
    scene.collection.objects.link(ob)
    ob.location=(y,x,z)
    ob.rotation_euler.z=-yaw
    ob.scale=(scale,)*3
    return ob

camera=bpy.data.objects.new('FirstPerson',bpy.data.cameras.new('Eyes'))
scene.collection.objects.link(camera)
scene.camera=camera
camera.data.angle=92*pi/180
camera.data.clip_start=.03
camera.data.clip_end=2500
camera.rotation_euler=(pi/2,0,0)
body=bpy.data.objects.new('Rig',None)
scene.collection.objects.link(body)
posefile=folder/(view+'.pose')
swap=np.eye(3)[[1,0,2]]
parts={}
def place_part(line):
    key,*numbers=line.split()
    pos=np.array(list(map(float,numbers)))
    m=mathutils.Matrix((swap@pos[3:].reshape(3,3)@swap).tolist()).to_4x4()
    m.translation=mathutils.Vector((swap@pos[:3]).tolist())
    if key not in parts: parts[key]=place(key)
    parts[key].matrix_world=m

if posefile.is_file():
    lines=posefile.read_text().splitlines()
    camera.data.angle=float(lines[0])*pi/180
    for line in lines[1:]: place_part(line)
elif view not in ('grove','ridge','path','trail','bamboo','cinnamon','mountains','karst','highlands','islet'):
    item=next((a[7:] for a in args if a.startswith('--item=')),view if view in ['Spear','Hammer','Coconut','Cooked'] else 'Axe')
    grips={'Axe':'Grip','Spear':'Thrust','Hammer':'Mallet','Coconut':'Hold','Cooked':'Skewer'}
    for part in ([] if item=='None' else [grips[item],item]+([] if item in ('Spear','Coconut') else ['Left'])):
        held=place(part)
        held.parent=body
        parts[part]=held

if (folder/(view+'.bin')).is_file():
    with (folder/(view+'.bin')).open('rb') as inp:
        x,y,z,yaw,pitch=struct.unpack('<5d',inp.read(40))
        body.location=(y,x,z)
        body.rotation_euler=(pitch,0,-yaw)
        camera.parent=body
        for key in ['Ground','Water']:
            row=struct.unpack('<I',inp.read(4))[0]
            v=np.frombuffer(inp.read(row*row*52),dtype='<f4').reshape(-1,13)
            a=np.arange(row*row).reshape(row,row)[:-1,:-1].flatten()
            f=np.vstack([np.column_stack([a,a+1,a+row+1]),np.column_stack([a,a+row+1,a+row])])
            models[key]=mesh(key,v,f)
            place(key)
    for line in (folder/(view+'.txt')).read_text().splitlines():
        key,*coords=line.split()
        ob=place(key,*map(float,coords))
        if (weather or '--sequence' in args) and (ob.location-body.location).length<13.5 and key not in ('Litter','Gravel') and plant_weights[key].max()>.03:
            ob.data=ob.data.copy()
            local=np.empty(len(ob.data.vertices)*3,dtype='f')
            ob.data.vertices.foreach_get('co',local)
            local=local.reshape(-1,3)
            a=ob.rotation_euler.z
            mat=np.array([[cos(a),-sin(a),0],[sin(a),cos(a),0],[0,0,1]],dtype='f')*ob.scale[0]
            world=local@mat.T
            y0,x0,_=ob.location
            height=np.maximum(0,world[:,2])
            f=1.33 if key.startswith('Bamboo') else (.7 if key.startswith('Fig') else 1.)
            weight=np.minimum(1.28,height*.071)*f
            moving_plants.append((ob.data,local,world[:,1]+x0,world[:,0]+y0,weight,
                                  plant_weights[key].clip(0,1),.19*x0+.43*y0,np.linalg.inv(mat.T)))
if weather and rain>.01:
    streaks=bpy.data.curves.new('Passing shower','CURVE')
    streaks.dimensions='3D'
    streaks.bevel_depth=.0027
    streaks.bevel_resolution=0
    coords=np.loadtxt(folder/(view+'.drops'))
    for px,py,pz,length in coords:
        strand=streaks.splines.new('POLY')
        strand.points.add(1)
        strand.points[0].co=(py,px,pz,1.)
        strand.points[0].radius=.36
        strand.points[1].co=(py+.39*breeze*wy*length,px+.39*breeze*wx*length,pz-length,1.)
    dropMat=bpy.data.materials.new('Rain streak')
    dropMat.use_nodes=True
    drop=dropMat.node_tree.nodes.get('Principled BSDF')
    drop.inputs['Base Color'].default_value=(.64,.78,.89,1)
    drop.inputs['Alpha'].default_value=.28*rain
    drop.inputs['Emission Color'].default_value=(.18,.27,.31,1)
    drop.inputs['Emission Strength'].default_value=1.
    streaks.materials.append(dropMat)
    scene.collection.objects.link(bpy.data.objects.new('Rain shower',streaks))
if view in ('bamboo','cinnamon','mountains','karst','highlands','islet'):
    camera.data.angle=(67 if view=='islet' else (58 if view in ('mountains','highlands','karst') else 78))*pi/180
river=[]
droplets=[]
if inland:
    # Flow topology and texture coordinates come from the runtime surface sampler.
    with (folder/'ravine.water').open('rb') as inp:
        while header:=inp.read(8):
            cols,rows=struct.unpack('<II',header)
            d=np.frombuffer(inp.read(cols*rows*36),dtype='<f4').reshape(-1,9)
            u,v,kind,mask,depth,travel=d[:,3:].T
            if kind[0]>2.5:
                # Same launch speed, gravity, phase and horizontal velocity as Drift.hlsl.
                droplets.append(d)
                continue
            if kind[0]>1.5: continue
            a=np.arange(cols*rows).reshape(rows,cols)[:-1,:-1].flatten()
            f=np.vstack([np.column_stack([a,a+1,a+cols+1]),np.column_stack([a,a+cols+1,a+cols])])
            data=np.zeros((len(d),13))
            data[:,:3]=d[:,:3]*100.
            data[:,6:8]=d[:,3:5]
            if kind[0]>.5:
                data[:,8]=15
                noise=np.sin(33*u+3*v+np.sin(v*12+u*2))*.22+np.sin(14*u+4*v)*.21
                data[:,10:13]=np.array([.82,.93,1.])*np.clip(.54+.25*mask+noise+.09*abs(v),.27,1.18)[:,None]
            else:
                data[:,8]=14
                data[:,7]=travel
                noise=np.sin(19*u+11*v+4*np.sin(u*5-4*v))*.21+np.sin(14*u-7*v)*.11
                w=np.clip(.068+mask*.93+noise,0,1)**1.71
                data[:,10:13]=np.array([.018,.13,.112])*(1.-w[:,None])+w[:,None]*np.array([.92,.95,.99])
            models['Flow']=mesh('Flow',data,f)
            flow=place('Flow')
            if kind[0]>.5:
                density=flow.data.attributes.new(name='Density',type='FLOAT',domain='POINT')
                density.data.foreach_set('value',np.ascontiguousarray(mask))
            river.append((flow.data,d))
    drops=np.vstack(droplets)
    idx=np.arange(0,len(drops),4)
    faces=np.vstack([np.column_stack([idx,idx+1,idx+3]),np.column_stack([idx,idx+3,idx+2])])
    attribs=np.zeros((len(drops),13))
    attribs[:,:3]=drops[:,:3]*100.
    attribs[:,6:8]=drops[:,3:5]
    attribs[:,8]=9
    attribs[:,10:13]=[1.12,1.24,1.32]
    models['Spray']=mesh('Spray',attribs,faces)
    splash=place('Spray')
    def mist(loc,size,density):
        fog=bpy.data.materials.new('Mist')
        fog.use_nodes=True
        nt=fog.node_tree
        nt.nodes.remove(nt.nodes.get('Principled BSDF'))
        scatter=nt.nodes.new('ShaderNodeVolumeScatter')
        scatter.inputs['Density'].default_value=density
        scatter.inputs['Color'].default_value=(.93,.92,.84,1.)
        scatter.inputs['Anisotropy'].default_value=.50
        nt.links.new(scatter.outputs[0],nt.nodes.get('Material Output').inputs['Volume'])
        bpy.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=12,location=loc)
        ball=bpy.context.object
        ball.scale=size
        ball.data.materials.append(fog)
    mist((-74,-98,14),(36,49,28),.008+.009*rain)
    mist((-75.7,-115,8.85),(5.5,4.7,2.94),.28)
    mist((-75.4,-116,10.4),(3.1,3.6,5.2),.067)
    camera.data.angle=90*pi/180
def wind(t):
    for m,local,x,y,flex,tip,seed,inv in moving_plants:
        along=wx*x+wy*y
        across=-wy*x+wx*y
        wave=np.sin(.183*along-.91*t+.38*np.sin(across*.23-.52*t))
        gust=.61+.24*wave+.15*np.sin(.31*across+.136*along-1.82*t)
        phase=seed+.32*along-2.37*t
        bend=flex*(.27+.73*gust)*(.61+.63*np.sin(phase)+.19*np.sin(.51*phase+1.6))
        whip=tip*(.23+.77*gust)
        flutter=np.sin(2.7*along-6.36*t+1.35*np.sin(across*1.7+t*2.49))
        reach=21*bend+whip*(5.47*wave+2.1*flutter)
        side=5.1*flex*np.cos(.74*phase)+whip*3.3*np.sin(phase+across*.89)
        dz=-flex*1.16*abs(bend)+whip*(3.61*flutter+1.3*np.sin(2.36*phase))
        motion=(.26+1.54*breeze)*np.column_stack((wy*reach+wx*side,wx*reach-wy*side,dz))
        m.vertices.foreach_set('co',(local+.01*(motion@inv)).astype('f').ravel())
        m.update()

def ripple(t):
    k=drops[:,6]
    h=drops[:,7]
    launch=(2.1+3.91*np.mod(k*.897,1))*np.sqrt(h)
    age=np.mod(t*4.905/launch+k*.712,1)*launch/4.905
    loc=drops[:,[1,0,2]].copy()
    loc[:,0]+=age*h*1.34*np.sin(k*3.76)
    loc[:,1]+=age*h*(.77+.55*np.cos(k))
    loc[:,2]+=age*(launch-4.905*age)-.08
    splash.data.vertices.foreach_set('co',loc.astype('f').ravel())
    splash.data.update()
    for m,d in river:
        x,y,z,u,v,kind,mask,depth,travel=d.T
        loc=d[:,[1,0,2]].copy()
        if kind[0]>.5:
            phase=1.6*(v+t)
            loc[:,0]+=(-v)*(.041*np.sin(2.4*u+6*phase)+.048*np.cos(13*phase-3*u))
            loc[:,1]+=(-v)*(.079*np.sin(6*phase-1.7*u)+.071*np.cos(12*phase+4.3*u))
        else:
            phase=travel+t
            loc[:,2]+=np.clip(depth*4,0,1)*(.012+.041*mask)*(np.sin(phase*9+u*2)+.47*np.sin(phase*13-4.1*u))
        m.vertices.foreach_set('co',loc.astype('f').ravel())
        m.update()
    for label,velocity in [('Current',.94),('Cascade',.59)]:
        bpy.data.materials[label].node_tree.nodes['Drift'].inputs['Location'].default_value[1]=velocity*t

if weather:
    wind(instant)
    camera.data.angle=(70 if view in ('moss','fern','glade','fronds','ground','grove','hollow','bank','bamboo','trail','storm','shore','tempest','coral') else 90)*pi/180
    if view in ('fronds','glade','ground'):
        camera.data.angle=59*pi/180
        camera.data.dof.use_dof=True
        camera.data.dof.focus_distance=1.69
        camera.data.dof.aperture_fstop=4.6
if inland: ripple(instant)
if '--save' in args:
    bpy.ops.wm.save_as_mainfile(filepath=str(folder/(view+'.blend')))
if '--sequence' in args:
    scene.render.use_persistent_data=True
    scene.cycles.max_bounces=2
    scene.render.fps=24
    frames=(folder/(view+'.motion')).read_text().split('camera ')[1:]
    for frame,data in enumerate(frames):
        lines=data.splitlines()
        x,y,z,yaw,pitch,*extra=map(float,lines[0].split())
        body.location=(y,x,z)
        body.rotation_euler=(pitch,0,-yaw)
        if extra:
            roll,fov=extra
            camera.data.angle=fov*pi/180
            camera.rotation_euler.z=0
            camera.rotation_euler.y=roll*pi/180
            if inland:
                ripple(frame/24)
                wind(frame/24)
            for line in lines[1:]:
                key,*numbers=line.split()
                pos=np.array(list(map(float,numbers)))
                m=mathutils.Matrix((swap@pos[3:].reshape(3,3)@swap).tolist()).to_4x4()
                m.translation=mathutils.Vector((swap@pos[:3]).tolist())
                parts[key].matrix_basis=m
        else:
            for line in lines[1:]: place_part(line)
        scene.render.filepath=str(folder/(view+'-%03d.png'%frame))
        bpy.ops.render.render(write_still=True)
else:
    bpy.ops.render.render(write_still=True)
