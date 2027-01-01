# Cœurs de minerai magiques : régénère MagicHeart.blend et un FBX par mesh.
# blender --background --factory-startup --python build_magic_heart.py
import bpy, bmesh, math, os, random
from mathutils import Vector, Matrix

OUT = os.path.dirname(os.path.abspath(__file__))
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
REACH = 1.7  # rayon maximal d'un cœur (m)

# Couleurs d'aperçu seulement : les vrais matériaux sont faits dans Unreal.
PREVIEW = {'Crystal': (1, .5, .15), 'Rock': (.16, .15, .18)}
def mat(name):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = (*PREVIEW[name], 1)
    return m

def merge(bm, t, slot):
    for f in t.faces: f.material_index = slot
    me = bpy.data.meshes.new('tmp'); t.to_mesh(me); t.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)

def hull(pts):
    t = bmesh.new()
    for p in pts: t.verts.new(p)
    r = bmesh.ops.convex_hull(t, input=t.verts)
    junk = [v for v in r['geom_interior'] + r['geom_unused'] if isinstance(v, bmesh.types.BMVert)]
    if junk: bmesh.ops.delete(t, geom=list(set(junk)), context='VERTS')
    return t

def add_hull(bm, pts, slot, bevel):
    t = hull(pts)
    bmesh.ops.dissolve_limit(t, angle_limit=.03, verts=t.verts, edges=t.edges)
    bmesh.ops.bevel(t, geom=t.edges[:], offset=bevel, segments=1, affect='EDGES', clamp_overlap=True)
    merge(bm, t, slot)

def rand_dir(r):
    return Vector((r.gauss(0, 1), r.gauss(0, 1), r.gauss(0, 1))).normalized()

def crystal_pts(r, base, d, length, rad):
    """Prisme hexagonal irrégulier, pointe décentrée."""
    side = d.orthogonal().normalized(); up = d.cross(side); turn = r.uniform(0, 1)
    ring = []
    for k in range(6):
        a = (k + turn + r.uniform(-.18, .18)) * math.pi / 3
        ring.append((side * math.cos(a) + up * math.sin(a)) * rad * r.uniform(.8, 1.1))
    tip = base + d * length + (side * r.uniform(-.3, .3) + up * r.uniform(-.3, .3)) * rad
    neck = r.uniform(.62, .78)
    return [base + p * .8 for p in ring] + [base + d * length * (neck + r.uniform(-.06, .06)) + p for p in ring] + [tip]

made = []
def finish(name, bm, mats, hulls, rng, reach):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    uv = bm.loops.layers.uv.new('UVMap'); col = bm.loops.layers.float_color.new('Color')
    for f in bm.faces:
        f.smooth = False; n = f.normal; a = max(range(3), key=lambda i: abs(n[i])); g = rng.uniform(.7, 1)
        for l in f.loops:
            c = l.vert.co
            l[uv].uv = [(c.y, c.z), (c.x, c.z), (c.x, c.y)][a]
            # Rouge : teinte de la facette. Vert : distance au centre, pour éclairer les pointes.
            l[col] = (g, min(c.length / reach, 1), 0, 1)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for m in mats: me.materials.append(mat(m))
    ob = bpy.data.objects.new(name, me); scene.collection.objects.link(ob); kids = []
    for i, pts in enumerate(hulls):
        hb = hull(pts); bmesh.ops.recalc_face_normals(hb, faces=hb.faces)
        hm = bpy.data.meshes.new(f'UCX_{name}_{i:02d}'); hb.to_mesh(hm); hb.free()
        ho = bpy.data.objects.new(hm.name, hm); scene.collection.objects.link(ho); ho.parent = ob; ho.hide_render = True; kids.append(ho)
    made.append((ob, kids)); print(name, len(me.polygons), 'faces', [round(x, 2) for x in ob.dimensions])

def heart(name, seed, stretch, clusters):
    r = random.Random(seed); bm = bmesh.new(); hulls = []
    stretch = Vector(stretch)
    def on_body(d, k=1): return Vector((d.x * stretch.x, d.y * stretch.y, d.z * stretch.z)) * k
    # Corps : gros cristal bosselé.
    body = [on_body(rand_dir(r), r.uniform(.72, 1)) for _ in range(34)]
    add_hull(bm, body, 0, .018); hulls.append(body)
    # Gerbes de cristaux : quelques directions dominantes, donc une silhouette jamais symétrique.
    dirs = []
    while len(dirs) < clusters:
        d = rand_dir(r)
        if all(d.angle(o) > .95 for o in dirs): dirs.append(d)
    for i, d in enumerate(dirs):
        big = crystal_pts(r, d * .15, d, r.uniform(1.25, 1.62) if i < 4 else r.uniform(.95, 1.2), r.uniform(.24, .34) if i < 4 else .2)
        add_hull(bm, big, 0, .012); hulls.append(big)
        for _ in range(r.randint(2, 3)):
            e = (d + rand_dir(r) * .55).normalized()
            add_hull(bm, crystal_pts(r, d * .2, e, r.uniform(.85, 1.2), r.uniform(.1, .18)), 0, .008)
    # Croûte de roche éclatée : plaques posées entre les gerbes.
    plates = []
    for _ in range(400):
        d = rand_dir(r)
        if len(plates) < 9 and all(d.angle(o) > .5 for o in dirs) and all(d.angle(o) > .6 for o in plates): plates.append(d)
    for d in plates:
        s = d.orthogonal().normalized(); u = d.cross(s); pts = []
        for k in range(7):
            a = (k + r.uniform(-.3, .3)) / 7 * 6.283; w = r.uniform(.2, .38)
            e = (d + (s * math.cos(a) + u * math.sin(a)) * w).normalized()
            pts += [on_body(e, .8), on_body(e, r.uniform(.98, 1.1))]
        pts.append(on_body(d, 1.16)); add_hull(bm, pts, 1, .014)
    finish(name, bm, ['Crystal', 'Rock'], hulls, r, REACH)

heart('SM_MagicHeart_01', 11, (.78, .7, .95), 6)
heart('SM_MagicHeart_02', 27, (.95, .68, .74), 7)
heart('SM_MagicHeart_03', 42, (.7, .8, .8), 5)
for i, (L, w) in enumerate(((.3, .1), (.22, .12), (.16, .07))):
    r = random.Random(70 + i); bm = bmesh.new()
    pts = [Vector((0, 0, L)), Vector((.02, .01, -L * .8))]
    for k in range(5): a = (k + r.uniform(-.2, .2)) / 5 * 6.283; pts.append(Vector((math.cos(a) * w * r.uniform(.8, 1.1), math.sin(a) * w * r.uniform(.8, 1.1), r.uniform(-.06, .1))))
    add_hull(bm, pts, 0, .006); finish(f'SM_MagicHeart_Shard_0{i+1}', bm, ['Crystal'], [], r, L)

for ob, kids in made:
    bpy.ops.object.select_all(action='DESELECT')
    for o in [ob] + kids: o.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, ob.name + '.fbx'), use_selection=True, object_types={'MESH'}, add_leaf_bones=False,
                             apply_scale_options='FBX_SCALE_UNITS', mesh_smooth_type='FACE', colors_type='LINEAR', bake_anim=False)
x = 0
for ob, kids in made:
    xs = [v.co.x for v in ob.data.vertices]; ob.location.x = x - min(xs); x += max(xs) - min(xs) + .4
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'MagicHeart.blend'))

cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); scene.collection.objects.link(cam); scene.camera = cam
cam.data.type = 'ORTHO'; cam.data.ortho_scale = x + .5; cam.rotation_euler = (math.radians(75), 0, math.radians(8))
cam.location = Vector((x / 2, 0, 0)) + cam.rotation_euler.to_matrix() @ Vector((0, 0, 40))
scene.render.engine = 'BLENDER_WORKBENCH'; scene.display.shading.color_type = 'MATERIAL'; scene.display.shading.show_cavity = True
scene.render.resolution_x = 1800; scene.render.resolution_y = 560; scene.render.filepath = os.environ['PREVIEW_PNG']
bpy.ops.render.render(write_still=True)
