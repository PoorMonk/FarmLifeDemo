"""Run blender -b --factory-startup -P Art/Tools/build_tools.py -- Saved/ToolKit

Tools are in centimetres with the origin on the grip. FBX import mirrors Y.
The icon renderer projects the same faceted meshes at hotbar scale.
"""
import math
from pathlib import Path
import struct
import sys
import zlib

import bmesh
import bpy
from mathutils import Vector

if not bpy.app.background:
    raise RuntimeError("Build in an isolated background Blender session.")
out = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = .01

wood, leather, brass = 'ba7136', '723c29', 'e0a344'
socket, steel, bevel, edge = '38435a', '61758b', '96b6c5', 'd4e6df'
verts, faces, colors = [], [], []


def rgb(color, factor=1):
    return tuple(min(255, round(factor * x)) for x in bytes.fromhex(color))


def face(indices, color, light=1):
    faces.append(indices)
    colors.append(rgb(color, light))


def loft(rings, paint, lights):
    """Join cross sections with flat facets. All coordinates use UE's tool axes."""
    start = len(verts)
    n = len(rings[0])
    for i, ring in enumerate(rings):
        assert len(ring) == n
        verts.extend((x, -y, z) for x, y, z in ring)
        if i == 0:
            face(list(range(start, start+n)), paint[0], .78)
            continue
        for j in range(n):
            a = start + (i-1)*n + j
            b = start + (i-1)*n + (j+1) % n
            face([a, b, b+n, a+n], paint[i-1], lights[j % len(lights)])
    face(list(range(len(verts)-n, len(verts))), paint[-1], 1.1)


def lathe(profile, paint):
    angles = [(i+.5)*math.pi/4 for i in range(8)]
    loft([[(r*math.cos(t), r*math.sin(t), z) for t in angles] for z, r in profile],
         paint, [1.15, .97, .84, .93, 1.09, 1.13, 1.02, .92])


def band(z, radius, length, color):
    lathe([(z, radius-.22), (z+.22, radius), (z+length-.22, radius),
           (z+length, radius-.22)], [color]*3)


def handle(top, bottom, wrap):
    lathe([(bottom, 2.5), (bottom+.8, 2.95), (bottom+2.6, 2.9), (-6.5, 2.16),
           (8, 2.06), (top-9, 2.3), (top+4, 2.62), (top+4.8, 2.24)],
          [leather, wood, wood, wood, wood, wood, 'efb766'])
    band(bottom+1.3, 3.05, 1.2, brass)
    band(-6.6, 2.37, 13.6, leather)
    for z in (-6.7, 5.95):
        band(z, 2.5, 1.2, brass)
    band(top-13, 2.53, 8, wrap)
    band(top-14, 2.64, 1.45, brass)
    band(top-6.2, 2.76, 1.4, brass)
    band(top-4.9, 3.15, 3.4, socket)


def head(sections, paint):
    # Cross section perpendicular to Y. Octagonal corners catch the light.
    shape = [(-.78,-1), (.78,-1), (1,-.68), (1,.68),
             (.78,1), (-.78,1), (-1,.68), (-1,-.68)]
    loft([[(x*w, y, z+a*h) for x,a in shape] for y,z,w,h in sections],
         paint, [.83, .98, 1.03, 1.18, 1.1, 1.16, .92, .76])


def hoe():
    handle(76, -14, 'b04f25')
    head([(-4,76,3,2.6), (-3,76,4,3.4), (4,76,4,3.4), (10,75,3.2,2.4),
          (15,73,4.1,1.85), (20,71,10.8,1.55), (29,67,12.2,1.2),
          (32,65.5,12,.32)], [bevel, socket, steel, steel, steel, steel, edge])
    band(78.9, 3.6, 1.5, brass)


def sickle():
    handle(19, -10, '39845a')
    band(20.8, 2.95, 2.4, brass)
    # The polished cutting bevel follows only the inside of the crescent.
    profile = [(0,-1), (.88,-.58), (1,.45), (.68,1),
               (-.68,1), (-1,.45), (-.88,-.58)]
    rings = []
    for angle, half, thick in [(232,2.25,1.7), (218,2.65,1.55), (201,3.2,1.32),
                                (183,3.9,1.22), (165,4.2,1.1), (147,4.5,1.05),
                                (129,4.4,1), (111,4.25,.95), (93,3.85,.9),
                                (75,3.1,.85), (57,2.25,.7), (39,1.3,.5), (20,.12,.12)]:
        a = math.radians(angle)
        rings.append([(x*thick, 12+(20+r*half)*math.cos(a), 36+(20+r*half)*math.sin(a))
                      for x,r in profile])
    loft(rings, [socket]+[steel]*(len(rings)-2), [1.85, 1.15, .87, .73, .97, 1.17, 1.85])


def axe():
    handle(54, -17, 'aa3422')
    head([(-8,54,3.6,5.2), (-6.5,54,4.35,6), (3,54,4.35,6.4),
          (7,54,3.7,6.8), (12,52.7,3.05,9.2), (17,51.5,2.1,12.4),
          (20.6,51.5,.42,12.7)], [bevel,socket,steel,steel,steel,edge])
    band(59.5, 3.1, 1.7, brass)


def pickaxe():
    handle(64, -23, '25638a')
    head([(-32,53,.27,.32), (-26,56.9,1.4,1.63), (-17,60.9,2.28,2.55),
          (-8,63.3,2.95,3), (-4,64,3.6,3.6), (4,64,3.6,3.6),
          (8,63.3,2.95,3), (17,60.9,2.28,2.55), (26,56.9,1.4,1.63),
          (32,53,.27,.32)], [edge,steel,steel,bevel,socket,bevel,steel,steel,edge])
    band(67, 3.45, 1.5, brass)


def icon(mesh, name):
    """Paint an orthographic inventory sprite with an ink border and a thicker grip."""
    size = 128
    across = Vector((.72, -.7, 0) if name == 'FarmHoe' else (.26, -.97, 0)).normalized()
    eye = Vector((-across.y, across.x, -.76 if name == 'FarmHoe' else .25)).normalized()
    up = eye.cross(across).normalized() * -1
    points = []
    for vertex in mesh.vertices:
        v = vertex.co.copy()
        # The shaft needs roughly three pixels at the smallest HUD scale.
        if v.xy.length < 4.5:
            v.x *= 1.55
            v.y *= 1.55
        a, b = across.dot(v), up.dot(v)
        points.append(Vector((-.74*a-.672*b, .672*a-.74*b, eye.dot(v))))
    lo, hi = [Vector([fn(v[i] for v in points) for i in range(3)]) for fn in (min, max)]
    zoom = (size - 16) / max(hi.x-lo.x, hi.y-lo.y)
    points = [(v-(hi+lo)/2)*zoom + Vector((size/2, size/2, 0)) for v in points]
    depth, pixels = {}, {}
    light = (eye+up*.85+across*.35).normalized()
    attr = mesh.color_attributes['Color']
    for f in mesh.polygons:
        a, b, c = [points[i] for i in f.vertices]
        v, w = b-a, c-a
        det = v.x*w.y-v.y*w.x
        if abs(det) < 1e-6:
            continue
        color = attr.data[f.loop_start].color_srgb
        gain = .65 + .64 * max(0, light.dot(f.normal))
        paint = tuple(min(255, round(255*x*gain)) for x in color[:3])
        for y in range(int(min(a.y,b.y,c.y)), int(max(a.y,b.y,c.y))+1):
            for x in range(int(min(a.x,b.x,c.x)), int(max(a.x,b.x,c.x))+1):
                dx, dy = x+.5-a.x, y+.5-a.y
                s = (dx*w.y-dy*w.x)/det
                t = (dy*v.x-dx*v.y)/det
                if s >= 0 and t >= 0 and s+t <= 1:
                    z = a.z+s*v.z+t*w.z
                    if depth.get((x,y), -1e6) < z:
                        pixels[x,y] = bytes((*paint, 255))
                        depth[x,y] = z
    ink = bytes.fromhex('31252aff')
    clear = bytes(4)
    for x, y in depth:
        for dx in range(-3, 4):
            for dy in range(-3, 4):
                if dx*dx+dy*dy <= 10:
                    pixels.setdefault((x+dx, y+dy), ink)
    rows = b''.join(b'\x00'+b''.join(pixels.get((x,y), clear) for x in range(size))
                    for y in range(size))

    def chunk(kind, data):
        return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data))
    header = struct.pack('>IIBBBBB', size, size, 8, 6, 0, 0, 0)
    (out/('T_'+name+'.png')).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',header)
        +chunk(b'IDAT',zlib.compress(rows,9))+chunk(b'IEND',b''))


def export(name, index):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    color = mesh.color_attributes.new(name='Color', type='BYTE_COLOR', domain='CORNER')
    uv = mesh.uv_layers.new()
    for f, c in zip(mesh.polygons, colors):
        axes = sorted(range(3), key=lambda j: abs(f.normal[j]))[:2]
        for i in f.loop_indices:
            color.data[i].color_srgb = tuple(v/255 for v in c) + (1,)
            v = mesh.vertices[mesh.loops[i].vertex_index].co
            uv.data[i].uv = (v[axes[0]]/50, v[axes[1]]/50)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    assert all(e.is_manifold for e in bm.edges)
    assert all(f.calc_area() > .001 for f in bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    obj = bpy.data.objects.new('SM_'+name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(out/(obj.name+'.fbx')), use_selection=True,
        object_types={'MESH'}, use_mesh_modifiers=False, mesh_smooth_type='FACE',
        colors_type='SRGB', use_custom_props=False, bake_anim=False)
    obj.select_set(False)
    icon(mesh, name)
    obj.location = (0, index*72, 0)
    print('TOOLS', obj.name, len(mesh.polygons), 'triangles')
    verts.clear()
    faces.clear()
    colors.clear()


for index, (name, build) in enumerate([('FarmHoe', hoe), ('Sickle', sickle),
                                       ('Axe', axe), ('Pickaxe', pickaxe)]):
    build()
    export(name, index)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type == 'VIEW_3D':
            space = area.spaces.active
            space.shading.color_type = 'VERTEX'
            space.overlay.show_overlays = False
            space.region_3d.view_location = (0, 100, 30)
            space.region_3d.view_distance = 230
            space.region_3d.view_rotation = Vector((-1, .2, -.22)).to_track_quat('-Z','Y')
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Tools.blend'))
