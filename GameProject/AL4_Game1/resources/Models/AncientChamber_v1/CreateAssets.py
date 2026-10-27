import bpy
import math
from pathlib import Path
from collections import defaultdict
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
materials = {}
parts = defaultdict(list)


def material(name, rgb):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb, 1)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    nodes.clear()
    output = nodes.new('ShaderNodeOutputMaterial')
    emission = nodes.new('ShaderNodeEmission')
    emission.inputs['Color'].default_value = (*rgb, 1)
    mat.node_tree.links.new(emission.outputs[0], output.inputs[0])
    materials[name] = mat
    return mat


# Linear RGB; the OBJ materials also use these exact values.
material('NearStone', (.024, .042, .054))
material('NearEdge', (.038, .061, .073))
material('MiddleStone', (.031, .054, .069))
material('MiddleEdge', (.042, .070, .084))
material('FarStone', (.042, .069, .084))
material('FarEdge', (.050, .080, .095))
material('Backdrop', (.054, .086, .102))
material('CyanInlay', (.045, .30, .35))
material('DistantInlay', (.045, .13, .16))
material('AmberInlay', (.35, .16, .036))
material('FloorTop', (.13, .16, .16))
material('FloorSide', (.042, .060, .069))


def box(group, name, center, size, mat, bevel=0):
    # Authoring coordinates are game X/Y/Z. Blender uses Z up.
    x, y, z = center
    sx, sy, sz = size
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, -z, y))
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = (sx, sz, sy)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(materials[mat])
    if bevel:
        modifier = obj.modifiers.new('Small edge cuts', 'BEVEL')
        modifier.width = bevel
        modifier.segments = 1
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    parts[group].append(obj)
    return obj


def tapered_base(group, name, x, z, height, width, depth, mat):
    bottom = [(-width / 2, -depth / 2), (width / 2, -depth / 2), (width / 2, depth / 2), (-width / 2, depth / 2)]
    top = [(a * .62, b * .72) for a, b in bottom]
    vertices = [(x + a, -(z + b), y) for y, ring in ((0, bottom), (height, top)) for a, b in ring]
    faces = [(3, 0, 1, 2), (4, 7, 6, 5), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)]
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(materials[mat])
    parts[group].append(obj)
    return obj


def pillar(group, x=0, z=0, height=23, width=3, depth=3, layer='Near', inlay=True):
    stone = layer + 'Stone'
    edge = layer + 'Edge'
    box(group, 'Footing', (x, .3, z), (width * 1.5, .6, depth * 1.35), edge, .045)
    tapered_base(group, 'Sloping plinth', x, z, 5, width * 1.4, depth * 1.25, stone)
    box(group, 'Monolith', (x, 5 + (height - 5) / 2, z), (width * .86, height - 5, depth), stone, .065)
    box(group, 'Vertical shoulder', (x - width * .46, height * .5, z + .1), (.18, height, depth * .88), edge, .025)
    # Raised horizontal joints, rather than a small repeated brick texture.
    for y in (5.2, 11, 17):
        if y < height:
            box(group, 'Stone joint', (x, y, z - depth / 2 - .012), (width * .85, .055, .035), edge)
    if inlay:
        glow = 'CyanInlay' if layer == 'Near' else 'DistantInlay'
        box(group, 'Energy channel', (x + width * .23, 9, z - depth / 2 - .024), (.045, 8, .025), glow)
        box(group, 'Lower energy channel', (x - width * .1, 2.3, z - depth * .58 - .03), (.045, 2.5, .04), glow)


# Standalone modules, hidden from the assembled scene render later.
pillar('Pillar')
pillar('PillarMiddle', layer='Middle')
pillar('PillarFar', layer='Far', inlay=False)
box('Backdrop', 'Distant chamber color', (0, 0, 0), (1, 1, 1), 'Backdrop')
box('Monolith', 'Solid monolith', (0, .5, 0), (1, 1, 1), 'MiddleStone')
box('EnergyLine', 'Dim energy line', (0, .5, 0), (1, 1, 1), 'DistantInlay')
box('RearPlatform', 'Rear platform', (0, 1.5, 0), (7, 3, 6), 'NearStone', .06)
for step in range(6):
    box('Staircase', 'Stair step', (0, step * .2, step * .8), (12, .2, 2), 'MiddleEdge')
box('WallPanel', 'Wall slab', (0, 5, .5), (8, 10, 1), 'MiddleStone', .06)
box('WallPanel', 'Inset lintel', (0, 8.6, -.03), (5.8, .45, .3), 'MiddleEdge', .025)
box('WallPanel', 'Inset left', (-2.8, 4.6, -.03), (.35, 8, .3), 'MiddleEdge', .025)
box('WallPanel', 'Inset right', (2.8, 4.6, -.03), (.35, 8, .3), 'MiddleEdge', .025)
box('WallPanel', 'Dim seam', (0, 4.5, -.065), (.04, 5, .03), 'DistantInlay')


def slab(group, x=0, z=0, width=4, depth=4):
    obj = box(group, 'Platform slab', (x, -.5, z), (width - .035, 1, depth - .035), 'FloorSide', .04)
    obj.data.materials.append(materials['FloorTop'])
    for face in obj.data.polygons:
        if face.normal.z > .8:
            face.material_index = 1


slab('FloorSlab')
for x in range(-24, 24, 4):
    for z in (0, 4, 8):
        slab('PlatformStrip', x + 2, z)

box('Background', 'Distant chamber darkness', (0, 35, 100), (260, 120, 1), 'Backdrop')
for x, z, height, width in [(-40, 65, 44, 6), (-27, 56, 39, 5), (-15, 62, 29, 4), (13, 57, 32, 4), (26, 64, 43, 5), (41, 60, 46, 6)]:
    pillar('Background', x, z, height, width, 4, 'Far', False)
for x, z, height in [(-22, 30, 35), (-10, 35, 27), (9, 34, 25), (21, 29, 36)]:
    pillar('Background', x, z, height, 3.3, 3.5, 'Middle', True)
pillar('Background', -15, 12, 32, 4, 4, 'Near', True)
pillar('Background', 15, 12, 32, 4, 4, 'Near', True)
box('Background', 'Central monolith', (0, 24, 48), (5, 48, 4), 'MiddleStone', .08)
box('Background', 'Central hairline', (0, 22, 45.97), (.045, 29, .025), 'DistantInlay')
for side in (-1, 1):
    box('Background', 'Rear platform edge', (side * 10, 1.5, 21), (7, 3, 6), 'NearStone', .06)
    box('Background', 'Orange residual energy', (side * 19.7, 5.5, 10), (.04, 6, .03), 'AmberInlay')
for step in range(6):
    box('Background', 'Distant central stair', (0, step * .2, 22 + step * .8), (12, .2, 2), 'MiddleEdge')


# Bake three simple face tones so unlit drawing still shows each column's volume.
for objects in parts.values():
    for obj in objects:
        for face in obj.data.polygons:
            base = obj.data.materials[face.material_index]
            if 'Stone' not in base.name and 'Edge' not in base.name:
                continue
            factor = 1.0
            if face.normal.z > .5:
                factor = 1.15
            elif face.normal.y < .5:
                factor = .72
            name = base.name + '_' + str(round(factor * 100))
            if name not in materials:
                material(name, tuple(v * factor for v in base.diffuse_color[:3]))
            if name not in obj.data.materials:
                obj.data.materials.append(materials[name])
            face.material_index = obj.data.materials.find(name)


def export_obj(group):
    path = ROOT / (group + '.obj')
    vertices = []
    faces_by_material = defaultdict(list)
    for obj in parts[group]:
        mesh = obj.data
        matrix = obj.matrix_world
        for polygon in mesh.polygons:
            normal = (matrix.to_3x3().inverted().transposed() @ polygon.normal).normalized()
            face = []
            # Reflection in X compensates for NemoEngine's OBJ import reflection.
            for index in reversed(polygon.vertices):
                p = matrix @ mesh.vertices[index].co
                vertices.append(((-p.x, p.z, -p.y), (-normal.x, normal.z, -normal.y)))
                face.append(len(vertices))
            mat = obj.data.materials[polygon.material_index].name
            for i in range(1, len(face) - 1):
                faces_by_material[mat].append((face[0], face[i], face[i + 1]))
    lines = ['# Y-up, centimeters are not used; one unit is one game unit', 'mtllib Chamber.mtl']
    for position, normal in vertices:
        lines.append('v ' + ' '.join(f'{v:.6f}' for v in position))
    for position, normal in vertices:
        lines.append('vn ' + ' '.join(f'{v:.6f}' for v in normal))
    for name, faces in faces_by_material.items():
        lines.append('usemtl ' + name)
        lines.extend('f ' + ' '.join(f'{i}//{i}' for i in face) for face in faces)
    path.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    return sum(map(len, faces_by_material.values())), len(faces_by_material)


mtl = []
for name, mat in materials.items():
    mtl.extend(['newmtl ' + name, 'Kd ' + ' '.join(f'{v:.6f}' for v in mat.diffuse_color[:3]), 'd 1.0', ''])
(ROOT / 'Chamber.mtl').write_text('\n'.join(mtl), encoding='utf-8')
for group in parts:
    print('ASSET', group, export_obj(group))
    for obj in parts[group]:
        obj.hide_render = group not in ('Background', 'PlatformStrip')
        obj.hide_set(obj.hide_render)

scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 8
scene.render.resolution_x = 1280
scene.render.resolution_y = 720
scene.render.resolution_percentage = 100
scene.view_settings.view_transform = 'Standard'
scene.world.color = (.03, .05, .06)
bpy.ops.object.camera_add(location=(0, 14, 4))
camera = bpy.context.object
target = Vector((0, -8, 4.6))
camera.rotation_euler = (target - camera.location).to_track_quat('-Z', 'Y').to_euler()
camera.data.type = 'PERSP'
camera.data.angle = math.radians(62)
scene.camera = camera
scene.render.filepath = str(ROOT / 'Preview.png')
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / 'AncientChamber.blend'))
bpy.ops.render.render(write_still=True)
