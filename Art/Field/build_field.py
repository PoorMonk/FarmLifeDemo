"""Blender 5.3. Generate the original field kit in an isolated background process.

blender --background --factory-startup --python Art/Field/build_field.py -- Saved/FieldArt
The source uses centimeters. UE reads the face palette as sRGB vertex colors.
"""
from math import cos, sin, pi, tau
from pathlib import Path
from random import Random
import sys

import bpy
import bmesh
from mathutils import Vector, Matrix

out = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
out.mkdir(parents=True, exist_ok=True)
if not bpy.app.background:
    raise RuntimeError("Use a new --background --factory-startup session")
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system = 'METRIC'
bpy.context.scene.unit_settings.scale_length = 0.01
rng = Random(51)
verts, faces, colors = [], [], []


def face(points, color, light=1.0):
    start = len(verts)
    verts.extend(points)
    faces.append(tuple(range(start, len(verts))))
    colors.append(tuple(min(1, int(color[i:i+2], 16) * light / 255) for i in (0, 2, 4)) + (1,))


def beam(a, b, r, s, color, sides=6, angle=0):
    a, b = Vector(a), Vector(b)
    z = (b - a).normalized()
    x = z.orthogonal().normalized()
    y = z.cross(x)
    rim = [x*cos(angle+i*tau/sides)+y*sin(angle+i*tau/sides) for i in range(sides)]
    for i, v in enumerate(rim):
        w = rim[i-1]
        face([a+w*r, a+v*r, b+v*s, b+w*s], color, rng.uniform(.93, 1.05))
    face([a+v*r for v in rim[::-1]], color, .87)
    face([b+v*s for v in rim], color, 1.1)


def stone(p, scale, col, detail=1, wobble=.09):
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=detail, radius=1)
    rot = Matrix.Rotation(rng.random()*tau, 3, 'Z')
    for v in bm.verts:
        v.co = (rot @ v.co) * Vector(scale) * rng.uniform(1-wobble, 1+wobble) + Vector(p)
    for f in bm.faces:
        face([v.co.copy() for v in f.verts], col, rng.uniform(.94, 1.05))
    bm.free()


def export(name):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    attr = mesh.color_attributes.new(name="Color", type='BYTE_COLOR', domain='CORNER')
    uv = mesh.uv_layers.new()
    for f, c in zip(mesh.polygons, colors):
        axes = sorted(range(3), key=lambda j: abs(f.normal[j]))[:2]
        for i in f.loop_indices:
            attr.data[i].color_srgb = c
            v = mesh.vertices[mesh.loops[i].vertex_index].co
            uv.data[i].uv = (v[axes[0]]/100, v[axes[1]]/100)
    # Weld coincident corners while keeping each face's color and hard normals.
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=.0001)
    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    assert all(p.area > .000001 for p in mesh.polygons), name
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(out / (name + ".fbx")), use_selection=True,
        object_types={'MESH'}, use_mesh_modifiers=False, mesh_smooth_type='FACE',
        colors_type='SRGB', use_custom_props=False, bake_anim=False)
    obj.select_set(False)
    print("FIELD", name, len(mesh.polygons), "triangles")
    verts.clear()
    faces.clear()
    colors.clear()


def carrot(stage):
    # Root shoulder rises above the same soil line, with a dark crown and two-tone leaf fans.
    h = [1, 3, 8, 17][stage]
    if stage >= 2:
        rings = []
        for z, r in [(-7, .38), (.5, .91), (.70, 1), (.93, .79), (1, .38)]:
            rings.append([Vector((cos(j*tau/9)*r*h*.92, sin(j*tau/9)*r*h*.92,
                                  z if z < 0 else z*h)) for j in range(9)])
        for k, (lo, hi) in enumerate(zip(rings, rings[1:])):
            for j in range(9):
                face([lo[j-1], lo[j], hi[j], hi[j-1]], ['c33c13','f8540a','ff6512','ff8320'][k], rng.uniform(.93,1.03))
        face(rings[-1], 'e87913')
    beam((0,0,-1), (0,0,h+4), 1.8, 1.3, '70a432')
    for j in range(3+stage*2):
        angle = j*2.4
        vec = Vector((cos(angle),sin(angle),0))
        side = Vector((-sin(angle),cos(angle),0))
        length = [21, 26, 29, 33][stage]*rng.uniform(.82,1.12)
        base = Vector((0,0,h))
        tilt = [.58,.79,.95][j%3] if stage == 0 else [.43,.67,.87][j%3]
        def mid(t):
            return base + vec*length*tilt*t**1.4 + Vector((0,0,length*(1.32*t-.52*tilt*t*t)))
        beam(base,mid(.53),.9,.56,'81ad37',5)
        last = None
        for t,w in [(.26,.025),(.46,.18),(.52,.10),(.7,.20),(.75,.12),(.88,.14),(1,.018)]:
            c = mid(t)
            row = [c-side*length*w, c+Vector((0,0,.05*length)), c+side*length*w]
            if last:
                for n in range(2):
                    face([last[n],row[n],row[n+1],last[n+1]], [('41933c','6bad30'),('67a132','97c33a'),('307d41','59a52a')][j%3][n])
            last = row
    export('SM_Carrot_'+str(stage))


def bed():
    # A low bevel joins the ridges. All faces take the dynamic dry/wet tint.
    edge = [(-44,-51),(42,-51),(51,-41),(51,44),(43,51),(-42,51),(-51,43),(-51,-42)]
    outer = [(x,y,-1) for x,y in edge]
    inner = [(x*.93,y*.94,3.1) for x,y in edge]
    for i in range(len(edge)):
        face([outer[i-1], outer[i], inner[i], inner[i-1]], 'b3947a')
        face([inner[i-1], inner[i], (0,0,3.1)], 'ceaf96')
    for x in (-32,0,32):
        stone((x,0,1), (19,49,6.4),'efd9bc',2,.07)
    for i in range(54):
        x,y = rng.uniform(-46,46),rng.uniform(-46,46)
        s=rng.uniform(1,3.5)
        stone((x,y,4.6-sum((max(abs(y)-30,0)*.1,abs(x-round(x/32)*32)*.08))), (s,s*.83,s*.7),rng.choice(['cda789','dfc3a1','ffe4c0']))
    export('SM_Furrows')


def fence(x, y, dx, dy, count):
    for i in range(count+1):
        a,b=x+i*dx,y+i*dy
        top=rng.uniform(75,85)
        beam((a,b,-5),(a,b,top),10,9,'99603b',5)
        beam((a,b,top-2),(a,b,top+2),9.8,9,'e8af6b',5)
        if i:
            for z in (28,58):
                beam((a-dx,b-dy,z),(a,b,z+2),7,7,'c78b50',5)
                beam((a,b,z),(a-dy*.082,b+dx*.082,z),2,2,'523e35')


def tree(x,y,h):
    beam((x,y,-8),(x+10,y,h*.74),h*.081,h*.042,'855135',7)
    for i in range(4):
        a=i*2.39
        p=(x+cos(a)*h*.19,y+sin(a)*h*.19,h*(.56+.072*i))
        beam((x,y,h*.31),p,h*.045,h*.023,'975e39')
        stone(p,(h*.25,h*.235,h*.22),['57853c','80a73c','609745','8ab63e'][i],2,.14)
    stone((x+10,y,h*.89),(h*.29,h*.28,h*.23),'a5c742',2,.14)


def meadow():
    # Flat central board. The irregular edge tucks into the existing landscape.
    N=48
    prev=None
    for r,z in [(1,1.3),(330,1.3),(440,1.2),(635,-4)]:
        ring=[]
        for k in range(N):
            a=tau*k/N
            radius=r*(1+r/700*.10*sin(7*a)+r/700*.06*sin(13*a))
            ring.append((cos(a)*radius,sin(a)*radius,z))
        if prev:
            for k in range(N):
                face([prev[k-1],ring[k-1],ring[k],prev[k]],'86ac45',rng.uniform(.97,1.02))
        else:
            face(ring,'86ac45')
        prev=ring
    for i in range(-2,2):
        for j in range(-2,2):
            x,y=i*100,j*100
            face([(x+1,y+1,1.8),(x+99,y+1,1.8),(x+99,y+99,1.8),(x+1,y+99,1.8)],'a8bf57' if (i+j)%2 else '9cb94d')
    for i in range(1150):
        x,y=rng.uniform(-470,470),rng.uniform(-470,470)
        if x*x+y*y>470**2 or max(abs(x),abs(y))<208:continue
        for j in range(3):
            a=rng.random()*tau
            w=rng.uniform(1.4,3.5)
            h=rng.uniform(5,15)
            dx,dy=w*cos(a),w*sin(a)
            face([(x+dx,y+dy,0),(x-dx,y-dy,0),(x-dy*2,y+dx*2,h)],rng.choice(['b2cf55','91bb41','d3da59','62993b']))
        if i%12==0:
            z=rng.uniform(12,19)
            beam((x,y,-1),(x,y,z),.52,.42,'628b38',4)
            col=rng.choice(['fff6da','ffb71a','ff8055','faf6ea'])
            for j in range(5):
                a=j*tau/5
                stone((x+cos(a)*2.35,y+sin(a)*2.35,z),(2.05,2.05,1.5),col)
            stone((x,y,z+1),(2.2,2.2,1.9),'ffb211')
    fence(-233,247,117,0,4)
    fence(247,220,0,-114,3)
    for x,y,h in [(330,301,355),(71,410,285),(-214,378,354),(386,-46,256)]:
        tree(x,y,h)
    for i in range(40):
        x=rng.uniform(-270,400)
        y=rng.uniform(285,350)
        if i%3==0:x,y=rng.uniform(292,350),rng.uniform(-135,275)
        s=rng.uniform(19,55)
        stone((x,y,9),(s,s*.88,s*.84),rng.choice(['779b37','438344','93ad31','75959a','7c9463']),2,.16)
    for x in (-207,207):
        for y in (-207,207):
            beam((x,y,-1),(x,y,24),5,4,'bc7b3c',6)
            beam((x,y,19),(x,y,23),4.6,4.5,'fff0c0',6)
    export('SM_Meadow')


for i in range(4):
    carrot(i)
bed()
meadow()
for x in (-1,1):
    for y in (-1,1):
        for a,b,c,d in [(48,27,48,48),(27,48,48,48)]:
            beam((a*x,b*y,0),(c*x,d*y,0),2.1,2.1,'ffffff',5)
export('SM_Brackets')
stone((0,0,0),(1,1,1),'ffffff',1,0)
export('SM_Drop')

# Lay out an editable preview only after exporting each mesh at its own origin.
for stage in range(4):
    bpy.data.objects[f'SM_Carrot_{stage}'].location = (stage*100-150, 50, 9)
bpy.data.objects['SM_Furrows'].location = (150, 50, 2)
bpy.data.objects['SM_Brackets'].location = (150, 50, 12)
bpy.data.objects['SM_Drop'].location = (150, -50, 10)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type == 'VIEW_3D':
            space = area.spaces.active
            space.shading.color_type = 'VERTEX'
            space.overlay.show_overlays = False
            space.clip_end = 10000
            space.region_3d.view_location = (0, 40, 32)
            space.region_3d.view_distance = 640
bpy.context.view_layer.objects.active = bpy.data.objects['SM_Carrot_3']
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Field.blend'))
