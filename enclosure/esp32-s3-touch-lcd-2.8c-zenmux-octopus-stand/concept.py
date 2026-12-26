"""ZenMux desk stand study, millimetres. Run with bpy 4.5, Pillow and numpy."""
from pathlib import Path
from math import sin, cos, radians, pi
import bpy as b
import bmesh
import numpy as np
from mathutils.bvhtree import BVHTree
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
# Offset right and rotate the PCB clockwise as viewed from the front.
offset = 18
clockwise = 30
center = Vector((offset, 6, 124))
rot = Matrix.Rotation(-tilt, 3, 'X')
board_rotation = Matrix.Rotation(radians(clockwise), 3, 'Y')
board_frame = rot @ board_rotation

def board(x, depth, height):
    return center + board_frame @ Vector((x, depth, height))

def rim(angle, radius, depth):
    return board(radius*sin(radians(angle)), depth, radius*cos(radians(angle)))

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

pink = material('Pink PETG',(.98,.29,.40))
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
    spline.radius_interpolation = "LINEAR"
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
    # Bring the right rear foot up to meet the cable as it turns onto the desk.
    for a,length in [(24,53),(84,54),(157,58)]:
        if sign == 1 and a == 157:
            heel = [((12, 4, 12), 11), ((30, 11, 10), 10),
                    ((33, 20, 8), 10), ((27, 31, 5), 9.5),
                    ((23, 43, 3.3), 8), ((20, 52, 3), 6.5),
                    ((19, 55, 3), 5.5)]
            parts += [tube(heel), oval(heel[-1][0], (5.5,)*3)]
            continue
        pts=[]
        for f,da,z,r in [(0,0,14,12),(.42,-5,10,9),(.75,0,4.7,7.1),(.94,7,3.3,4.9),(1,13,4.6,3.7)]:
            t=radians(a+da)
            pts.append(((sign*length*f*sin(t),-length*f*cos(t),z),r))
        parts += [tube(pts),oval(pts[-1][0],(3.7,)*3)]
    # The two arms share a structural ring behind the glass. Each continues
    # along its outer edge, tapering all the way into a small upturned tip.
    if sign == 1:
        arm = [((12, 5, 14), 14.6), ((29, 11, 15), 14.4),
               ((37, 3, 24), 14.1), ((39, -7, 37), 13.8),
               ((34, -18, 52), 13.3), (rim(139, 56, -13), 13.0),
               (rim(120, 54, -9), 10.3), (rim(103, 52, -3), 8.45),
               (rim(88, 51, 2), 6.7), (rim(71, 51, 3), 5.2),
               (rim(57, 51, 3), 4.2), (rim(46, 52, 2), 3.3),
               (rim(38, 57, 1), 2.8), (rim(38, 63, 1), 2.3),
               (rim(42, 65, 1), 1.85), (rim(44, 63, 1), 1.6)]
    else:
        arm = [((-14, 3, 15), 12.8), ((-34, 7, 29), 11.7),
               ((-51, 4, 54), 10.5), ((-54, 2, 81), 9.4),
               ((-46, 4, 108), 8.3), (rim(-106, 53, 5), 7.4),
               (rim(-90, 51, 4), 6.4), (rim(-73, 51, 3), 5.2),
               (rim(-59, 51, 2), 4.1), (rim(-49, 52, 2), 3.3),
               (rim(-42, 56, 1), 2.7), (rim(-41, 61, 1), 2.25),
               (rim(-44, 65, 1), 1.9), (rim(-47, 64, 1), 1.65)]
    assert all(a[1] > b[1] for a, b in zip(arm, arm[1:]))
    parts.extend([tube(arm), oval(arm[-1][0], (arm[-1][1],)*3)])

ring = [(rim(a, 42.6, 5), 5.4) for a in range(-105, 106, 10)]
parts.append(tube(ring))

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
# Discard isolated sub-voxel specks at tangent joints before the booleans.
clean = bmesh.new()
clean.from_mesh(body.data)
bmesh.ops.remove_doubles(clean, verts=list(clean.verts), dist=.001)
bmesh.ops.delete(clean, geom=[v for v in clean.verts if not v.link_faces], context='VERTS')
clean.to_mesh(body.data)
clean.free()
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


# USB-C socket axis runs diagonally downwards in the tilted display plane.
plug_face = board(26, 7, -27)
plug_size = (16, 10, 26)
withdrawal = 12
plug_axis = board_frame @ Vector((1, 0, -1)).normalized()
cable_radius = 2.0
straight_run = 30.0
slot_clearance = 0.6
slot_radius = cable_radius + slot_clearance

def cable_path():
    # Cubics share tangents at the strain relief, the arm and the rear toe.
    start = np.array(plug_face + straight_run * plug_axis)
    arm = np.array([38., 4., 29.])
    slope = np.array([-.25, .47, -.84])
    toe = np.array([22., 44., 4.8])
    exit_direction = np.array([-.24, .97, -.035])
    desk = np.array([14., 79., cable_radius])
    curves = [
        (start, start + 14 * np.array(plug_axis), arm - 12*slope, arm),
        (arm, arm + 15*slope, toe - 20*exit_direction, toe),
        (toe, toe + 10*exit_direction, desk + [2.2,-12,0], desk),
    ]
    points = [np.array(plug_face + (plug_size[2] - 2) * plug_axis)]
    for p, q, r, s in curves:
        for t in np.linspace(0, 1, 101, endpoint=False):
            points.append((1-t)**3*p + 3*(1-t)**2*t*q + 3*(1-t)*t**2*r + t**3*s)
    points.extend([desk, desk + [-13.2, 72., 0.]])
    return np.array(points)

path = cable_path()
# A side-entry channel. Its opening rotates from rear-facing on the arm
# to upward-facing on the foot. Leave three short ledges above the cable.
clip_stations = (29, 48, 68)  # arc lengths from the end of the straight run

def groove_tool():
    points = path[1:-1]
    lengths = np.r_[0., np.cumsum(np.linalg.norm(np.diff(points,axis=0),axis=1))]
    verts, faces = [], []
    for i in range(1, len(points) - 1):
        point, distance = points[i], lengths[i]
        if distance < 6 or distance > 115:
            continue
        tangent = Vector(points[i+1] - points[i-1]).normalized()
        opening = Vector((1, 0, 0)).cross(tangent).normalized()
        across = tangent.cross(opening).normalized()
        offset = min(abs(distance - station) for station in clip_stations)
        reach = min(1., max(0., (5.5-offset)/3.0))
        r = slot_radius
        lip = -r + (r+.35)*reach
        profile = [(-r, 0), (-.92*r, -.39*r), (-.71*r, -.71*r),
                   (-.39*r, -.92*r), (0, -r), (1.1, -r+.18),
                   (3.55, -1.35), (4.7, -.4), (5.45, .8),
                   (5.45, 12), (lip, 12), (lip, r+.6),
                   (lip-.35*reach, r+.15), (-r, r-.05)]
        n = len(profile)
        first = len(verts)
        for j, (x,y) in enumerate(profile):
            verts.append(Vector(point) + across*float(x) + opening*float(y))
            if first:
                k = first+j
                l = first+(j+1)%n
                faces.append((k-n,k,l,l-n))
    faces.extend([tuple(range(n)),tuple(reversed(range(len(verts)-n,len(verts))))])
    mesh=b.data.meshes.new('Channel')
    mesh.from_pydata(verts,[],faces)
    tool_mesh = bmesh.new()
    tool_mesh.from_mesh(mesh)
    bmesh.ops.triangulate(tool_mesh, faces=list(tool_mesh.faces))
    tool_mesh.to_mesh(mesh)
    tool_mesh.free()
    return mesh

# Render the same sampled centreline used to carve the groove.
curve=b.data.curves.new('USB lead','CURVE')
curve.dimensions='3D'
curve.bevel_depth=cable_radius
curve.bevel_resolution=6
curve.use_fill_caps=True
line=curve.splines.new('POLY')
line.points.add(len(path)-1)
for point, position in zip(line.points, path):
    point.co=(*position,1)
cable=b.data.objects.new('USB-C lead',curve)
scene.collection.objects.link(cable)
curve.materials.append(rubber)
mesh=groove_tool()
tool=b.data.objects.new('Slot tool',mesh)
scene.collection.objects.link(tool)
select([body])
cut=body.modifiers.new('Open cable guide','BOOLEAN')
cut.operation='DIFFERENCE'
cut.object=tool
b.ops.object.modifier_apply(modifier=cut.name)
b.data.objects.remove(tool,do_unlink=True)
# Seat the glass against the arc and cut a concentric recess in the arm.
b.ops.mesh.primitive_cylinder_add(vertices=256, radius=48.45, depth=40,
    location=screen(0,-19.46,0), rotation=(pi/2-tilt,0,0))
recess = b.context.object
select([body])
cut = body.modifiers.new('Glass seat', 'BOOLEAN')
cut.operation = 'DIFFERENCE'
cut.object = recess
b.ops.object.modifier_apply(modifier=cut.name)
b.data.objects.remove(recess, do_unlink=True)
# The underside of the curved palm sits in front of the plug. Leave a
# rear-accessible pocket through the whole withdrawal stroke.
def carve(tool, name):
    select([body])
    cut = body.modifiers.new(name, 'BOOLEAN')
    cut.operation = 'DIFFERENCE'
    cut.object = tool
    b.ops.object.modifier_apply(modifier=cut.name)
    b.data.objects.remove(tool, do_unlink=True)

b.ops.mesh.primitive_cube_add(size=1, location=plug_face + plug_axis*21)
pocket = b.context.object
pocket.dimensions = (23, 18, 44)
b.ops.object.transform_apply(location=False, rotation=False, scale=True)
pocket.rotation_euler = (board_frame @ Matrix.Rotation(-pi/4, 3, 'Y')).to_euler()
rounding = pocket.modifiers.new('Entry fillets', 'BEVEL')
rounding.width = 2
rounding.segments = 5
b.ops.object.modifier_apply(modifier=rounding.name)
carve(pocket, 'Finger relief')
b.ops.mesh.primitive_cylinder_add(vertices=192, radius=38.1, depth=17,
    location=screen(0,-2.5,0), rotation=(pi/2-tilt,0,0))
carve(b.context.object, 'PCB clearance')

# A recessed chevron on the rear arc marks the PCB top, opposite the FPC.
outline = [(-3.6, 42.1), (0, 45.5), (3.6, 42.1), (3.6, 40.0),
           (0, 43.4), (-3.6, 40.0)]
vertices = [board(x, depth, z) for depth in (8.2, 13) for x, z in outline]
faces = [tuple(reversed(range(6))), tuple(range(6, 12))]
for i in range(6):
    j = (i+1) % 6
    faces.append((i, j, j+6, i+6))
mesh = b.data.meshes.new('Index mark')
mesh.from_pydata(vertices, [], faces)
marker = b.data.objects.new('Top of PCB', mesh)
scene.collection.objects.link(marker)
carve(marker, 'FPC alignment')

stand=[o for o in scene.objects if o!=cable]

# Flat adhesive face. Open at the bottom, angle measured from twelve o'clock.
verts,faces=[],[]
for i in range(211):
    a=radians(i-105)
    for radius,d in [(39,0),(46,0),(46,5),(39,5)]:
        verts.append(board(radius*sin(a),d,radius*cos(a)))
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

bm=bmesh.new()
bm.from_mesh(body.data)
bmesh.ops.triangulate(bm,faces=list(bm.faces))
# Weld the small boolean slivers at the cable relief and index mark.
bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=.005)
toe_exit = [v for v in bm.verts if v.co.y > 58 and v.co.z < 4]
bmesh.ops.remove_doubles(bm, verts=toe_exit, dist=.01)
# Ease short edges at the recessed mark and the opening of the cable guide.
seam = [v for v in bm.verts if (v.co - board(3.25, 10.23, 42.43)).length < .09
        or (v.co - Vector((48, -7.58, 50.1))).length < .09]
bmesh.ops.smooth_vert(bm, verts=seam, factor=.25,
                      use_axis_x=True, use_axis_y=True, use_axis_z=True)
assert all(e.is_manifold and e.is_contiguous for e in bm.edges)
assert bm.calc_volume(signed=True)>0
# Test the box swept out by a straight unplugging motion and the seated cable.
# Both the mesh and the guide are in world-space millimetres after Apply Scale.
tree = BVHTree.FromBMesh(bm)
width, depth, length = plug_size
plug_frame = board_frame @ Matrix.Rotation(-pi/4, 3, 'Y')
box = [plug_face + plug_frame @ Vector((x, y, z))
       for z in (0, -(length + withdrawal))
       for x, y in [(-width/2, -depth/2), (width/2, -depth/2),
                    (width/2, depth/2), (-width/2, depth/2)]]
sides = [(j, (j+1)%4, (j+1)%4+4, j+4) for j in range(4)]
sweep = BVHTree.FromPolygons(box, sides + [(0,1,2,3), (4,5,6,7)])
assert not tree.overlap(sweep), "USB-C insertion path obstructed"
min_radius = min(tree.find_nearest(Vector(point))[3] for point in path)
assert min_radius > cable_radius, "USB-C cable intersects the stand"
bm.to_mesh(body.data)
bm.free()
body.data.update()
b.ops.wm.stl_export(filepath=str(out/'stand.stl'),export_selected_objects=True,use_scene_unit=False)


# Keep a full-size section of the upper retainer for a short fit check.
def export_clip_sample():
    sample = body.copy()
    sample.data = body.data.copy()
    scene.collection.objects.link(sample)
    b.ops.mesh.primitive_cube_add(size=1, location=(39, 0, 31))
    window = b.context.object
    window.dimensions = (26, 41, 18)
    b.ops.object.transform_apply(location=False, rotation=False, scale=True)
    select([sample])
    crop = sample.modifiers.new('Upper clip', 'BOOLEAN')
    crop.operation = 'INTERSECT'
    crop.object = window
    b.ops.object.modifier_apply(modifier=crop.name)
    sample.location = (-39, 0, -22)
    b.ops.wm.stl_export(filepath=str(out/'clip-test.stl'),
                        export_selected_objects=True, use_scene_unit=False)
    b.data.objects.remove(window, do_unlink=True)
    b.data.objects.remove(sample, do_unlink=True)
    select([body])


export_clip_sample()


def block(at,size,mat,angle=0,edge=.5):
    b.ops.mesh.primitive_cube_add(size=1,location=board(*at))
    o=obj('Hardware',mat)
    o.dimensions=size
    b.ops.object.transform_apply(location=False,rotation=False,scale=True)
    o.rotation_euler=(board_frame @ Matrix.Rotation(angle,3,'Y')).to_euler()
    mod=o.modifiers.new('Edge','BEVEL')
    mod.width=edge
    mod.segments=4
    o.modifiers.new('Normals','WEIGHTED_NORMAL')
    return o

def disk(radius,d,h,mat,x=0,z=0):
    b.ops.mesh.primitive_cylinder_add(vertices=192,radius=radius,depth=h,location=board(x,d,z),rotation=(pi/2-tilt,0,0))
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
plug = block((26, 7, -27), plug_size, rubber, -pi/4, 1.7)
plug.location = plug_face + plug_axis * (plug_size[2] / 2)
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
cam.data.ortho_scale=217
cam.data.clip_end=3000
scene.render.engine='CYCLES'
scene.cycles.samples=12
scene.cycles.use_denoising=True
scene.cycles.max_bounces=3
scene.render.resolution_x=1120
scene.render.resolution_y=1280
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
for view,pos in [('eyes',(110,-480,102)),('front',(0,-510,160)),('rear',(0,510,174)),('open',(-76,-520,221)),('guide',(178,480,228)),('routed',(178,480,228))]:
    # Colour only the raised eye faces for the product views.
    body.data.materials[1]=pink if view=="eyes" else black
    cam.location=pos
    cam.data.ortho_scale=142 if view in ("guide","routed") else 229
    aim(cam,(33,14,48) if view in ("guide","routed") else (offset*.33,0,88))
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
