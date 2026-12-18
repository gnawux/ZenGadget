"""ZenMux desk stand study, millimetres. Run with bpy 4.5, Pillow and numpy."""
from pathlib import Path
from math import sin, cos, radians, pi
import bpy as b
from mathutils import Vector, Matrix
from PIL import Image, ImageDraw, ImageFont
import tempfile

out = Path(__file__).resolve().parent
tmp = tempfile.TemporaryDirectory()
b.ops.wm.read_factory_settings(use_empty=True)
scene = b.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = .001
scene.unit_settings.length_unit = 'MILLIMETERS'
tilt = radians(12)
center = Vector((0, 6, 122))
rot = Matrix.Rotation(-tilt, 3, 'X')
def screen(x, depth, height):
    return center + rot @ Vector((x,depth,height))

def material(name, color, rough=.46, metal=0):
    m = b.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (*color,1)
    p.inputs['Roughness'].default_value = rough
    p.inputs['Metallic'].default_value = metal
    m.diffuse_color = (*color,1)
    return m

pink = material('Coral PLA',(.94,.183,.175))
black = material('Ink',(.006,.009,.019),.24)
glass = material('Cover glass',(.004,.007,.013),.16,.22)
navy = material('PCB',(.009,.044,.105))
silver = material('Nickel',(.52,.57,.63),.29,.84)
gold = material('Brass',(.82,.4,.063),.31,.68)
rubber = material('Cable',(.042,.053,.074))
ivory = material('Connector',(.84,.79,.65))
table = material('Studio',(.63,.7,.76))

def obj(name, mat):
    o = b.context.object
    o.name = name
    o.data.materials.append(mat)
    for f in o.data.polygons:
        f.use_smooth = True
    return o

def oval(at, radii, mat=pink):
    b.ops.mesh.primitive_uv_sphere_add(segments=64,ring_count=40,location=at)
    o = obj('Dome', mat)
    o.scale = radii
    return o

def tube(points, mat=pink):
    c = b.data.curves.new('Sweep','CURVE')
    c.dimensions='3D'
    c.bevel_depth=1
    c.bevel_resolution=6
    c.resolution_u=10
    c.use_fill_caps=True
    spline=c.splines.new('BEZIER')
    spline.bezier_points.add(len(points)-1)
    for p,(at,r) in zip(spline.bezier_points,points):
        p.co=at
        p.radius=r
        p.handle_left_type=p.handle_right_type='AUTO'
    o=b.data.objects.new('Sweep',c)
    scene.collection.objects.link(o)
    c.materials.append(mat)
    return o

# A rounded crown tapering into an upright mantle.
parts=[oval((0,-5,43),(25,22,25)),
       tube([((0,-5,42),21.5),((0,-5,27),19.5),((0,-5,12),20)])]
for sign in (-1,1):
    for a,length in [(24,53),(84,54),(157,58)]:
        pts=[]
        for f,da,z,r in [(0,0,14,12),(.42,-5,10,9),(.75,0,4.7,7.1),(.94,7,3.3,4.9),(1,13,4.6,3.7)]:
            t=radians(a+da)
            pts.append(((sign*length*f*sin(t),-length*f*cos(t),z),r))
        parts += [tube(pts),oval(pts[-1][0],(3.7,)*3)]
    arm=[((sign*x,y,z),r) for x,y,z,r in
         [(12,4,17,10),(30,9,32,9),(43,3,51,8.7),(48,-1,68,8.5),
          (54,0,86,8),(51,8,99,7)]]
    arm += [(screen(sign*42.6*sin(radians(a)),d,42.6*cos(radians(a))),r)
            for a,d,r in [(112,11,6.6),(100,5.8,5.8),(85,5,5.4),(65,5,5.4),
                          (45,5,5.4),(25,5,5.4),(8,5,5.4),(-1,5,5.4)]]
    parts.append(tube(arm))

def select(objects):
    b.ops.object.select_all(action='DESELECT')
    for o in objects:
        o.select_set(True)
    b.context.view_layer.objects.active=objects[0]

select(parts)
b.ops.object.convert(target='MESH')
b.ops.object.join()
b.ops.object.transform_apply(location=False,rotation=False,scale=True)
body=b.context.object
body.name='ZenMux • six feet and two arms'
body.data.remesh_voxel_size=.46
b.ops.object.voxel_remesh()
smooth=body.modifiers.new('Blend','SMOOTH')
smooth.factor=.92
smooth.iterations=32
b.ops.object.modifier_apply(modifier=smooth.name)
for v in body.data.vertices:
    v.co.z=max(v.co.z,-43)
    local=rot.transposed() @ (body.matrix_world @ v.co-center)
    if local.z > -17 and local.y < .5:
        v.co += rot @ Vector((0,.5-local.y,0))
    radius=(local.x**2+local.z**2)**.5
    if -2 < local.y < 6 and 32 < radius < 38:
        v.co += rot @ (Vector((local.x,0,local.z))*(38/radius-1))
b.ops.object.shade_smooth()
# Single-colour relief. Profiles use (horizontal radius, outward distance)
# relative to the tangent plane on each side of the face, in millimetres.
body.data.materials.clear()
body.data.materials.append(pink)
body.data.materials.append(black)
def eye_feature(sign, profile, operation):
    origin=Vector((sign*11.1,-24.6,45))
    frame=Matrix.Rotation(sign*.41,3,'Z') @ Matrix.Rotation(.07,3,'X').transposed()
    n=80
    verts,faces=[],[]
    for r,d in profile:
        start=len(verts)
        for i in range(n):
            a=2*pi*i/n
            verts.append(origin+frame @ Vector((r*cos(a),-d,1.16*r*sin(a))))
            if start:
                k=start+i
                l=start+(i+1)%n
                faces.append((k-n,l-n,l,k))
    faces.extend([tuple(reversed(range(n))),tuple(range(len(verts)-n,len(verts)))])
    mesh=b.data.meshes.new('Eye profile')
    mesh.from_pydata(verts,[],faces)
    mesh.materials.append(pink)
    mesh.materials.append(black)
    for f in mesh.polygons:
        f.use_smooth=True
        f.material_index=int(operation=='UNION')
    tool=b.data.objects.new('Relief tool',mesh)
    scene.collection.objects.link(tool)
    select([body])
    mod=body.modifiers.new('Eye relief','BOOLEAN')
    mod.operation=operation
    mod.object=tool
    b.ops.object.modifier_apply(modifier=mod.name)
    b.data.objects.remove(tool,do_unlink=True)

for sign in (-1,1):
    eye_feature(sign,[(4.05,-1.55),(4.46,-1.4),(5.65,.08),(5.8,2)],'DIFFERENCE')
    eye_feature(sign,[(4.1,-3),(3.95,-1.45),(3.7,.4),(3.48,1.04),
                      (3.1,1.46),(2.55,1.8),(1.8,2.06),(.95,2.24),(.16,2.3)],'UNION')

# Cable centreline in world coordinates. The channel opens towards +Y.
cable_radius=2.0
clearance=.6
route=[screen(38,7,-39), (44,4.9,76), (47,5.3,68),
       (46,6.5,60),(43,9,51),(38,12.4,42),(33,16,34),
       (25,24,26),(13,38,15),(2,55,4),(-6,77,2),(-23,200,2)]
cable=tube([(v,cable_radius) for v in route],rubber)
cable.name='USB-C • 4 mm'
from mathutils.geometry import interpolate_bezier
b.context.view_layer.update()
knots=cable.data.splines[0].bezier_points
path=[]
for i in range(8):
    a,bp=knots[i],knots[i+1]
    path.extend(interpolate_bezier(a.co,a.handle_right,bp.handle_left,bp.co,11)[:-1])
verts,faces=[],[]
width=cable_radius+clearance
profile=[(width*cos(j*pi/16),-width*sin(j*pi/16)) for j in range(17)]
profile.extend([(-width,14),(width,14)])
n=len(profile)
for i,pt in enumerate(path):
    t=path[min(i+1,len(path)-1)]-path[max(0,i-1)]
    side=Vector((-t.z,0,t.x)).normalized()
    for u,v in profile:
        verts.append(pt+side*u+Vector((0,v,0)))
    if i:
        for j in range(n):
            k=n*i+j
            l=n*i+(j+1)%n
            faces.append((k-n,l-n,l,k))
faces.extend([tuple(reversed(range(n))),tuple(range(len(verts)-n,len(verts)))])
mesh=b.data.meshes.new('Slot tool')
mesh.from_pydata(verts,[],faces)
tool=b.data.objects.new('Slot tool',mesh)
scene.collection.objects.link(tool)
select([body])
cut=body.modifiers.new('Open cable guide','BOOLEAN')
cut.operation='DIFFERENCE'
cut.object=tool
b.ops.object.modifier_apply(modifier=cut.name)
b.data.objects.remove(tool,do_unlink=True)
stand=[o for o in scene.objects if o!=cable]

# Flat adhesive face. Open at the bottom, angle measured from twelve o'clock.
verts,faces=[],[]
for i in range(211):
    a=radians(i-105)
    for radius,d in [(39,0),(46,0),(46,5),(39,5)]:
        verts.append(screen(radius*sin(a),d,radius*cos(a)))
    if i:
        for j in range(4):
            k=4*i+j
            l=4*i+(j+1)%4
            faces.append((k-4,l-4,l,k))
faces.extend([(3,2,1,0),(840,841,842,843)])
mesh=b.data.meshes.new('Contact')
mesh.from_pydata(verts,[],faces)
pad=b.data.objects.new('Adhesive land • provisional',mesh)
scene.collection.objects.link(pad)
mesh.materials.append(pink)
# Merge the mounting surface before exporting the single-material stand.
mesh.flip_normals()
mesh.update()
select([body])
join=body.modifiers.new('Fuse contact arc','BOOLEAN')
join.operation='UNION'
join.object=pad
b.ops.object.modifier_apply(modifier=join.name)
b.data.objects.remove(pad,do_unlink=True)
b.ops.object.transform_apply(location=True,rotation=True,scale=True)

# At the two ends of the groove, triangulation folds tiny slivers back
# over the opening. Relax only the vertices next to those transitions.
import bmesh
bm=bmesh.new()
bm.from_mesh(body.data)
bmesh.ops.triangulate(bm,faces=list(bm.faces))
for point in [(31.58,17.29,36.44),(43.115,4.47,72.41)]:
    center_point=Vector(point)
    nearby=[v for v in bm.verts if (v.co-center_point).length < .18]
    for _ in range(3):
        bmesh.ops.smooth_vert(bm,verts=nearby,factor=.45,use_axis_x=True,use_axis_y=True,use_axis_z=True)
assert all(e.is_manifold and e.is_contiguous for e in bm.edges)
assert bm.calc_volume(signed=True)>0
bm.to_mesh(body.data)
bm.free()
body.data.update()
b.ops.wm.stl_export(filepath=str(out/'stand.stl'),export_selected_objects=True,use_scene_unit=False)


def block(at,size,mat,angle=0,edge=.5):
    b.ops.mesh.primitive_cube_add(size=1,location=screen(*at))
    o=obj('Hardware',mat)
    o.dimensions=size
    b.ops.object.transform_apply(location=False,rotation=False,scale=True)
    o.rotation_euler=(rot @ Matrix.Rotation(angle,3,'Y')).to_euler()
    mod=o.modifiers.new('Edge','BEVEL')
    mod.width=edge
    mod.segments=4
    o.modifiers.new('Normals','WEIGHTED_NORMAL')
    return o

def disk(radius,d,h,mat,x=0,z=0):
    b.ops.mesh.primitive_cylinder_add(vertices=192,radius=radius,depth=h,location=screen(x,d,z),rotation=(pi/2-tilt,0,0))
    o=obj('Round module',mat)
    for p in o.data.polygons:
        p.use_smooth=len(p.vertices)==4
    return o

disk(47.93,-.9,1.8,glass)
disk(37.2,2,4,silver)
disk(36,4.5,1.3,navy)
block((0,7,-34),(30,2,21),black)
block((0,7,-21),(21,1,5),gold)
block((0,7,-17),(25,3,5),ivory)
block((0,7,5),(10,2,10),black)
block((-18,7,17),(16,3,15),silver,.74)
for s in [-1,1]:
    disk(2.4,6,2,gold,29*s,11)
    disk(1.25,7.1,.4,black,29*s,11)
    for i in range(3):
        block((s*17,6.4,1-i*5),(7,2,3),black)
    block((s*23,7,-24),(10,4,8),silver,-s*pi/4)
block((33,7,-34),(12,7,20),rubber,-pi/4,1.7)
# Illustrative dashboard with the original brand mark.
im=Image.new('RGB',(800,800),'#cef0ff')
draw=ImageDraw.Draw(im)
for x in range(800):
    y=int(390+18*sin(x*.011))
    draw.line((x,y,x,800),'#0874cc')
    draw.line((x,y+20,x,800),'#0856a6')
font='/System/Library/Fonts/Supplemental/Arial Bold.ttf'
def label(x,y,msg,size,color):
    draw.text((x,y),msg,font=ImageFont.truetype(font,size),fill=color,anchor='mm')
def mark(x,y,size,color):
    mask=Image.open(out.parents[1]/'resources/ZenMux brand/PNG/logo_light.png').getchannel('A').resize((size,size))
    im.paste(color,(x-size//2,y-size//2,x+size//2,y+size//2),mask)
mark(277,126,88,'#133359')
label(450,126,'5-HOUR QUOTA',32,'#133359')
label(400,255,'68%',140,'#073963')
label(400,340,'remaining',35,'#133359')
mark(400,564,210,'#ff817d')
for x,y,r in [(269,579,10),(252,534,6),(527,499,14),(545,456,6)]:
    draw.ellipse((x-r,y-r,x+r,y+r),outline='#70cff9',width=4)
for x in [368,400,432]:
    draw.ellipse((x-7,709,x+7,723),fill='white' if x==368 else '#669ed3')
file=Path(tmp.name)/'preview.png'
im.save(file)
ui=material('Dashboard',(.01,.01,.01))
nodes=ui.node_tree.nodes
tex=nodes.new('ShaderNodeTexImage')
tex.image=b.data.images.load(str(file))
tex.image.pack()
shader=nodes['Principled BSDF']
ui.node_tree.links.new(tex.outputs[0],shader.inputs['Emission Color'])
shader.inputs['Emission Strength'].default_value=1.15
panel=disk(35.065,-1.83,.04,ui)
for l in panel.data.loops:
    v=panel.data.vertices[l.vertex_index].co
    panel.data.uv_layers.active.data[l.index].uv=(.5+v.x/70.13,.5+v.y/70.13)
hardware=[o for o in scene.objects if o not in stand]

b.ops.mesh.primitive_plane_add(size=5000)
obj('Ground',table)
scene.world=b.data.worlds.new('Softbox')
scene.world.color=(.43,.47,.55)
def aim(o,point):
    o.rotation_euler=(Vector(point)-o.location).to_track_quat('-Z','Y').to_euler()
for pos,power,size in [((-180,-180,290),1450000,180),((120,140,230),1100000,145),((140,-160,115),340000,135)]:
    b.ops.object.light_add(type='AREA',location=pos)
    light=b.context.object
    aim(light,(0,0,72))
    light.data.energy=power
    light.data.shape='DISK'
    light.data.size=size
b.ops.object.camera_add()
cam=b.context.object
scene.camera=cam
cam.data.type='ORTHO'
cam.data.ortho_scale=207
cam.data.clip_end=3000
scene.render.engine='CYCLES'
scene.cycles.samples=16
scene.cycles.use_denoising=True
scene.cycles.max_bounces=3
scene.render.resolution_x=1120
scene.render.resolution_y=1280
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
for view,pos in [('eyes',(110,-480,102)),('front',(65,-510,165)),('rear',(-120,510,221)),('open',(-93,-520,220)),('guide',(210,510,177))]:
    # Colour only the raised eye faces for the product views.
    body.data.materials[1]=pink if view=="eyes" else black
    cam.location=pos
    cam.data.ortho_scale=94 if view=="guide" else 207
    aim(cam,(32,4,54) if view=="guide" else (0,0,82))
    for o in hardware:
        o.hide_render=view in ('open','guide')
    if view=="eyes":
        cam.data.ortho_scale=76
        aim(cam,(0,-12,38))
    if view=="front":
        select([body])
        scene.render.filepath="//front.png"
        scene.render.use_file_extension=True
        b.context.preferences.filepaths.save_version=0
        b.ops.wm.save_as_mainfile(filepath=str(out/"concept.blend"),compress=True)
    scene.render.filepath=str(out/(view+'.png'))
    b.ops.render.render(write_still=True)

sheet=Image.new('RGB',(3384,1280),'white')
for i,name in enumerate(['front','rear','open']):
    sheet.paste(Image.open(out/(name+'.png')),(1132*i,0))
sheet.save(out/'concept.jpg',quality=94)
