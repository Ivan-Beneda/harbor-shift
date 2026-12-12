"""Build the Brízka tug in Blender 5.3. All dimensions in scene units.

blender --background --factory-startup --python-exit-code 1 --python art/tug.py
The script creates a fresh scene. No existing object is edited or removed.
"""

from collections import defaultdict
from math import cos, sin, tau
from pathlib import Path
import json
import struct
import sys
import bpy
import bmesh
from mathutils import Vector

PAINT = {
    "Baltic blue": ("152d3c", .39, .13),
    "Stack black": ("0e1721", .68, .01),
    "Fender": ("232a32", .83, 0.0),
    "Window": ("26536b", .16, .64),
    "Canvas": ("fff2ce", .47, .12),
    "Flag": ("e23e25", .44, .1),
    "Oak": ("b47b42", .7, .025),
    "Brass": ("f6ae33", .38, .4),
    "Green": ("22cf9c", .28, .15),
    "Rail": ("b6c8c0", .43, .29),
    "Deck": ("865537", .64, .02),
    "Lacquer": ("8b2f22", .52, .12),
}
NAV, BLACK, RUBBER, GLASS, CREAM, RED, OAK, GOLD, GREEN, RAIL, DARK, OXIDE = PAINT


def linear(hex_value):
    def f(i):
        s = int(hex_value[i:i+2], 16) / 255
        return s / 12.92 if s <= .04045 else ((s + .055) / 1.055) ** 2.4
    return (f(0), f(2), f(4), 1.0)


class Parts:
    """One indexed mesh per finish. Each section is closed, no CSG dependency."""

    def __init__(self):
        self.bodies = defaultdict(list)

    def shell(self, paint, rings):
        n = len(rings[0])
        verts = [pt for ring in rings for pt in ring]
        faces = [list(reversed(range(n))), list(range(len(verts) - n, len(verts)))]
        for row in range(len(rings) - 1):
            for i in range(n):
                j = (i + 1) % n
                faces.append([row * n + k for k in [i, j, j+n, i+n]])
        self.bodies[paint].append((verts, faces))

    def slab(self, paint, x, y, z, w, d, h, r=.01):
        x1, x2 = x - w / 2, x + w / 2
        y1, y2 = y - d / 2, y + d / 2
        r = min(r, w * .46, d * .46)
        self.shell(paint, [[(a, b, c) for a, b in [
            (x1+r, y1), (x2-r, y1), (x2, y1+r), (x2, y2-r),
            (x2-r, y2), (x1+r, y2), (x1, y2-r), (x1, y1+r)
        ]] for c in (z-h/2, z+h/2)])

    def post(self, paint, a, b, r, sides=8, end=None):
        axis = (Vector(b) - Vector(a)).normalized()
        u = axis.orthogonal().normalized()
        v = axis.cross(u)
        self.shell(paint, [[Vector(p) + (u * cos(i*tau/sides) + v * sin(i*tau/sides)) * radius
                           for i in range(sides)] for p, radius in [(a, r), (b, end or r)]])

    def ring(self, paint, at, radius, width, n=16, arcs=6):
        x, y, z = at
        vs = []
        fs = []
        for i in range(n):
            angle = tau * i / n
            for j in range(arcs):
                a = tau * j / arcs
                r = radius + width * cos(a)
                vs.append((x + cos(angle)*r, y - sin(a)*width, z + sin(angle)*r))
                k = (j+1) % arcs
                d = (i + 1) % n
                fs.append([i*arcs + j, d*arcs + j, d*arcs + k, i*arcs + k])
        self.bodies[paint].append((vs, fs))

    def finish(self, scene):
        for finish, parts in self.bodies.items():
            vertices, faces = [], []
            for v, f in parts:
                base = len(vertices)
                vertices.extend(v)
                faces.extend([[i + base for i in face] for face in f])
            mesh = bpy.data.meshes.new(finish)
            mesh.from_pydata(vertices, [], faces)
            assert not mesh.validate(), finish
            bm = bmesh.new()
            bm.from_mesh(mesh)
            assert all(e.is_manifold for e in bm.edges), finish
            bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
            bm.to_mesh(mesh)
            bm.free()
            mesh.update()
            color, roughness, metallic = PAINT[finish]
            mat = bpy.data.materials.new(finish)
            if mat.node_tree is None:
                mat.use_nodes = True
            mat.diffuse_color = linear(color)
            bsdf = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
            bsdf.inputs["Base Color"].default_value = mat.diffuse_color
            bsdf.inputs["Metallic"].default_value = metallic
            bsdf.inputs["Roughness"].default_value = roughness
            mesh.materials.append(mat)
            obj = bpy.data.objects.new(finish, mesh)
            scene.collection.objects.link(obj)
            yield obj


def brizka():
    b = Parts()
    box, stick = b.slab, b.post
    # Positive x is the stem. The hull rises towards the bow.
    waterlines = [(-2.01,.36), (-1.88,.63), (-1.60,.79), (-1.1,.85),
                  (.47,.86), (1.21,.789), (1.74,.61), (2.09,.295), (2.23,.035)]

    def edge(z, scale, bow):
        return [(x * scale, y * side * scale, z + max(x-.48, 0)**2 * bow)
                for side in (-1, 1)
                for x, y in (waterlines if side == -1 else reversed(waterlines))]
    b.shell(OXIDE, [edge(-.31,.78,.024), edge(-.16,.94,.036), edge(.07,.985,.04)])
    b.shell(NAV, [edge(.06,.983,.04), edge(.36,1.0,.049), edge(.48,1.0,.055)])
    b.shell(RED, [edge(.405,1.012,.052), edge(.47,1.014,.055)])
    b.shell(RUBBER, [edge(.455,1.018,.055), edge(.524,1.018,.055)])
    b.shell(OAK, [edge(.5,.996,.055), edge(.545,.996,.055)])
    b.shell(CREAM, [edge(.525,1,.055), edge(.557,1,.055)])
    b.shell(OAK, [edge(.548,.951,.055), edge(.568,.951,.055)])

    # Raised wheelhouse. Sloped glazing, visor, square skylight on top.
    box(CREAM, -.066, 0, .816, 1.525, 1.184, .55, .141)
    box(RED, -.06, 0, 1.083, 1.58, 1.214, .059, .15)
    outline = [(-.72,-.63), (.60,-.63), (.81,-.43), (.81,.43),
               (.60,.63), (-.72,.63), (-.856,.46), (-.856,-.46)]
    b.shell(GLASS, [[(x*s, y*s, z) for x,y in outline] for s,z in
                    [(.956,1.11), (1.048,1.502)]])
    box(NAV, 0, 0, 1.495, 1.96, 1.537, .071, .19)
    box(CREAM, 0, 0, 1.551, 1.971, 1.536, .081, .193)
    box(RED, 0, 0, 1.591, 1.87, 1.44, .041, .18)
    box(CREAM, .35, 0, 1.63, .49, .71, .06, .055)
    box(GLASS, .36, 0, 1.664, .384, .594, .02, .019)
    for x, y in outline + [(.81, 0), (-.856, 0)]:
        stick(CREAM, (x*.953,y*.955,1.073), (x*1.059,y*1.055,1.5), .032)
    for s in (-1,1):
        for x in (-.31,.17):
            stick(CREAM, (x,s*.605,1.086),(x,s*.667,1.5),.031)
        # Starboard and port lights. Lifering and boarding step.
        stick(GREEN if s == -1 else RED, (.71,s*.56,1.607),(.71,s*.56,1.727), .063)
        stick(CREAM, (.71,s*.56,1.727),(.71,s*.56,1.75), .065)
        b.ring(RED, (-.362,s*.62,.823), .15, .043)
        for k in (-1,1):
            box(CREAM, -.362+k*.153, s*.62,.823,.096,.097,.063)
            box(CREAM, -.362, s*.62,.823+k*.153,.062,.097,.095)
        for x in (.035, .385):
            stick(GOLD,(x,s*.583,.844),(x,s*.622,.844),.118,12)
            stick(GLASS,(x,s*.621,.844),(x,s*.63,.844),.091,12)
        # Mooring fenders on individual hangers.
        for x,y in [(-1.57,.82),(-.98,.879),(-.335,.896),(.33,.90),(.99,.859),(1.59,.723)]:
            z = .301 + max(x-.48,0)**2*.052
            b.ring(RUBBER,(x,s*y,z),.152,.061,12)
            stick(DARK,(x,s*(y-.084),z+.29),(x,s*(y+.032),z+.162),.02)
        # Ladder and bow rail.
        for x in (-1.3,-1.067):
            stick(RAIL, (x,s*.635,.565),(x,s*.635,1.056),.018)
        for z in (.65,.80,.95):
            stick(RAIL,(-1.30,s*.636,z),(-1.067,s*.636,z),.02)
        rail = [(.94,.743,.883),(1.39,.65,.935),(1.74,.514,1.005),(2.04,.21,1.079)]
        for i, (x,y,z) in enumerate(rail):
            stick(CREAM,(x,y*s,.55),(x,y*s,z),.018)
            if i:
                a,h,c=rail[i-1]
                stick(CREAM,(a,s*h,c),(x,s*y,z),.021)
    stick(CREAM,(2.04,-.21,1.079),(2.04,.21,1.079),.021)
    # Tow hook, flared stack, radio mast and a folded cloth pennant.
    box(NAV,1.316,0,.68,.44,.55,.13,.035)
    for s in (-1,1):
        stick(BLACK,(1.324,.16*s,.731),(1.324,.16*s,.89),.061)
        stick(BLACK,(1.324,.16*s,.88),(1.324,.16*s,.92),.09)
    box(DARK,-1.685,0,.63,.388,.958,.14,.054)
    for z1,z2,r1,r2,paint in [(.543,1.444,.249,.207,NAV),(1.44,1.606,.215,.21,RED),
                               (1.606,1.692,.215,.215,CREAM),(1.692,1.78,.229,.229,BLACK)]:
        stick(paint,(-1.185-z1*.059,0,z1),(-1.185-z2*.059,0,z2),r1,16,r2)
    stick(GOLD,(-.302,0,1.611),(-.302,0,2.464),.039,8,.021)
    stick(NAV,(-.73,0,2.148),(.104,0,2.148),.023)
    stick(RED,(-.302,0,2.439),(-.302,0,2.525),.048)
    stick(RAIL,(-.609,-.44,1.621),(-.639,-.44,2.025),.017)
    b.shell(RED, [[(x,y-.012,z-.187), (x,y+.012,z-.187), (x,y+.012,z), (x,y-.012,z)]
                  for x,y,z in [(-.323,0,2.405),(-.533,-.086,2.393),
                                (-.766,-.038,2.329),(-.925,-.108,2.373)]])
    return b


def studio(scene, destination):
    """Frame the editable boat with a ready-to-render product camera."""
    def point(obj, xyz):
        obj.location = xyz
        obj.rotation_euler = (Vector((.135, 0, 1.055)) - Vector(xyz)).to_track_quat('-Z', 'Y').to_euler()
        scene.collection.objects.link(obj)
    lens = bpy.data.cameras.new("Product camera")
    lens.type = 'ORTHO'
    lens.ortho_scale = 5.79
    camera = bpy.data.objects.new("Three-quarter", lens)
    point(camera, (6, -10, 5.7))
    scene.camera = camera
    rig = [("Window light", (3,-5,7), (1,.87,.70), 930, 5.2),
           ("Sky fill", (-5,-4,4), (.71,.90,1), 620, 5.6),
           ("Edge", (1.3,4,5), (1,.88,.68), 1190, 3.9)]
    for name, pos, color, watts, size in rig:
        light = bpy.data.lights.new(name, 'AREA')
        light.energy = watts
        light.color = color
        light.size = size
        point(bpy.data.objects.new(name, light), pos)
    if not scene.world:
        scene.world = bpy.data.worlds.new("Sky")
    scene.world.color = (.15,.24,.31)
    scene.render.film_transparent = True
    scene.render.resolution_x = 1440
    scene.render.resolution_y = 1080
    scene.render.resolution_percentage = 100
    scene.render.filepath = "//brizka.png"
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                view = area.spaces.active
                view.overlay.show_overlays = False
                view.shading.color_type = "MATERIAL"
                view.region_3d.view_rotation = camera.rotation_euler.to_quaternion()
                view.region_3d.view_location = (.13,0,1.05)
                view.region_3d.view_distance = 6.4
                view.region_3d.view_perspective = 'ORTHO'
    # Blender keeps directory values in a fixed-size buffer. Setting only
    # a shorter relative path can leave bytes from the previous directory.
    for screen in bpy.data.screens:
        for area in screen.areas:
            for space in area.spaces:
                if space.type == 'FILE_BROWSER' and space.params:
                    params = space.params
                    params.directory = b'/' * max(64, len(params.directory))
                    params.directory = b'//'
                    assert params.directory == b'//'
    bpy.context.preferences.filepaths.save_version = 0
    result = bpy.ops.wm.save_as_mainfile(filepath=str(destination), copy=True,
                                         check_existing=False, compress=True)
    assert 'FINISHED' in result and destination.stat().st_size > 10000


def build(dest, save=False):
    if save:
        if not (bpy.app.background and not bpy.data.filepath and "--factory-startup" in sys.argv):
            raise RuntimeError("Only save an editable copy from a fresh factory batch session")
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.name = "Brízka"
    else:
        scene = bpy.data.scenes.new("Brízka")
        bpy.context.window.scene = scene
    objects = list(brizka().finish(scene))
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    triangles = sum(len(obj.data.loop_triangles) for obj in objects)
    assert 1800 < triangles < 12000
    dest = Path(dest).resolve()
    print("Brízka", len(objects), "finishes", triangles, "triangles")
    result = bpy.ops.export_scene.gltf(
        filepath=str(dest), check_existing=False, use_selection=True, use_active_scene=True,
        export_animations=False, export_texcoords=False, export_normals=True,
        export_yup=True, export_copyright="Harbor Shift")
    data = dest.read_bytes()
    assert "FINISHED" in result and struct.unpack("<4sII", data[:12]) == (b"glTF", 2, len(data))
    length = struct.unpack_from("<I", data, 12)[0]
    manifest = json.loads(data[20:20+length])
    assert len(manifest["meshes"]) == len(objects)
    assert len(manifest["scenes"]) == 1
    assert sum(manifest["accessors"][p["indices"]]["count"]
               for mesh in manifest["meshes"] for p in mesh["primitives"]) == triangles * 3
    for obj in objects:
        obj.select_set(False)
    if save:
        studio(scene, dest.with_suffix('.blend'))
    print("Verified", len(data), "bytes")
    return scene


if __name__ == "__main__":
    build(Path(__file__).with_suffix(".glb"), "--blend" in sys.argv)
