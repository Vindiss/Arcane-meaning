# Modèles du prototype de filons : régénère VeinPrototype.blend et un FBX par mesh.
# blender --background --factory-startup --python build_vein_prototype.py
import bpy, bmesh, math, os, random
from mathutils import Vector, Matrix, noise

OUT = os.path.dirname(os.path.abspath(__file__))
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'

# Couleurs d'aperçu seulement : les vrais matériaux sont faits dans Unreal.
PREVIEW = {'Rock': (.35, .34, .36), 'Bedrock': (.14, .14, .17), 'Ore': (.75, .4, .22), 'Ice': (.6, .85, 1),
           'Bronze': (.5, .32, .14), 'Stone': (.4, .4, .43), 'Rune': (.2, .9, 1), 'Wood': (.35, .2, .1), 'Iron': (.2, .2, .22)}
def mat(name):
    m = bpy.data.materials.get(name)
    if not m:
        m = bpy.data.materials.new(name)
        m.diffuse_color = (*PREVIEW[name], 1)
        m.use_nodes = True
        n = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
        n.inputs['Base Color'].default_value = (*PREVIEW[name], 1)
    return m

made = []
def finish(name, bm, mats, hulls, rng):
    """Mesh facetté : UV cubiques, teinte par face, coques de collision UCX."""
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    uv = bm.loops.layers.uv.new('UVMap')
    col = bm.loops.layers.color.new('Color')
    for f in bm.faces:
        f.smooth = False
        n = f.normal
        a = max(range(3), key=lambda i: abs(n[i]))
        g = rng.uniform(.72, 1.0)
        for l in f.loops:
            c = l.vert.co
            l[uv].uv = [(c.y, c.z), (c.x, c.z), (c.x, c.y)][a]
            l[col] = (g, g, g, 1)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for m in mats: me.materials.append(mat(m))
    ob = bpy.data.objects.new(name, me); scene.collection.objects.link(ob)
    kids = []
    for i, pts in enumerate(hulls):
        hb = bmesh.new()
        for p in pts: hb.verts.new(p)
        r = bmesh.ops.convex_hull(hb, input=hb.verts)
        junk = [v for v in r['geom_interior'] + r['geom_unused'] if isinstance(v, bmesh.types.BMVert)]
        if junk: bmesh.ops.delete(hb, geom=junk, context='VERTS')
        bmesh.ops.recalc_face_normals(hb, faces=hb.faces)
        hm = bpy.data.meshes.new(f'UCX_{name}_{i:02d}'); hb.to_mesh(hm); hb.free()
        ho = bpy.data.objects.new(hm.name, hm); scene.collection.objects.link(ho); ho.parent = ob; ho.hide_render = True
        ho.display_type = 'WIRE'; kids.append(ho)
    made.append((ob, kids))
    return ob

def box_pts(c, s, rot=None):
    c = Vector(c); r = rot or Matrix.Identity(3)
    return [c + r @ Vector((x * s[0] / 2, y * s[1] / 2, z * s[2] / 2)) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)]

def add_hull(bm, pts, slot, bevel=0.0):
    """Ajoute un solide convexe, arêtes chanfreinées."""
    t = bmesh.new()
    for p in pts: t.verts.new(p)
    bmesh.ops.convex_hull(t, input=t.verts)
    bmesh.ops.dissolve_limit(t, angle_limit=.02, verts=t.verts, edges=t.edges)
    if bevel: bmesh.ops.bevel(t, geom=t.edges[:], offset=bevel, segments=1, affect='EDGES', clamp_overlap=True)
    merge(bm, t, slot)

def merge(bm, t, slot):
    for f in t.faces: f.material_index = slot
    me = bpy.data.meshes.new('tmp'); t.to_mesh(me); t.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)

def add_box(bm, c, s, slot, bevel=.02, rot=None): add_hull(bm, box_pts(c, s, rot), slot, bevel)

def add_cyl(bm, a, b, r, slot, seg=8, r2=None):
    a, b = Vector(a), Vector(b); d = b - a
    t = bmesh.new()
    bmesh.ops.create_cone(t, cap_ends=True, segments=seg, radius1=r, radius2=r if r2 is None else r2, depth=d.length)
    q = d.to_track_quat('Z', 'Y').to_matrix().to_4x4(); q.translation = (a + b) / 2
    bmesh.ops.transform(t, matrix=q, verts=t.verts); merge(bm, t, slot)

def add_ring(bm, c, r1, r2, h, slot, seg=16):
    t = bmesh.new(); rows = []
    for r, z in ((r1, 0), (r1, h), (r2, h), (r2, 0)):
        rows.append([t.verts.new((c[0] + r * math.cos(2 * math.pi * i / seg), c[1] + r * math.sin(2 * math.pi * i / seg), c[2] + z)) for i in range(seg)])
    for k in range(4):
        for i in range(seg):
            t.faces.new((rows[k][i], rows[k][(i + 1) % seg], rows[(k + 1) % 4][(i + 1) % seg], rows[(k + 1) % 4][i]))
    bmesh.ops.recalc_face_normals(t, faces=t.faces); merge(bm, t, slot)

def add_nugget(bm, c, r, slot, rng, stretch=None):
    t = bmesh.new(); bmesh.ops.create_icosphere(t, subdivisions=1, radius=r)
    rot = Matrix.Rotation(rng.uniform(0, 6.3), 3, Vector((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1))).normalized())
    for v in t.verts:
        v.co = rot @ Vector((v.co.x * rng.uniform(.75, 1.2), v.co.y * rng.uniform(.75, 1.1), v.co.z * rng.uniform(.75, 1.1))) + Vector(c)
    merge(bm, t, slot)

def rock_cube(rng, flat=False):
    """Bloc d'un mètre taillé à la main : les faces bombent, les arêtes rentrent."""
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=3, use_grid_fill=True)
    for v in bm.verts:
        c = v.co.copy(); border = sum(abs(abs(x) - .5) < 1e-4 for x in c)
        for i in range(3):
            if abs(abs(c[i]) - .5) < 1e-4:
                out = rng.uniform(.0, .055) if border == 1 else rng.uniform(-.015, .012) if border == 2 else rng.uniform(-.03, .0)
                if flat: out = min(out * .4, .008)
                v.co[i] += math.copysign(out, c[i])
            else:
                v.co[i] += rng.uniform(-.055, .055)
    bmesh.ops.triangulate(bm, faces=bm.faces[:], quad_method='SHORT_EDGE')
    bmesh.ops.dissolve_limit(bm, angle_limit=math.radians(5), verts=bm.verts, edges=bm.edges)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    return bm

CUBE = [box_pts((0, 0, 0), (1, 1, 1))]
for i in range(3):
    r = random.Random(10 + i); finish(f'SM_Vein_Rock_0{i+1}', rock_cube(r), ['Rock'], CUBE, r)
r = random.Random(20); finish('SM_Vein_Bedrock_01', rock_cube(r, True), ['Bedrock'], CUBE, r)

# Bloc de minerai : pépites groupées qui dépassent de chaque face.
r = random.Random(31); bm = rock_cube(r)
for axis in range(3):
    for sign in (-1, 1):
        cx, cy = r.uniform(-.14, .14), r.uniform(-.14, .14)
        for k in range(5):
            p = [0, 0, 0]; p[axis] = sign * r.uniform(.49, .53)
            o = [a for a in range(3) if a != axis]
            d = 0 if k == 0 else r.uniform(.16, .3); an = r.uniform(0, 6.3)
            p[o[0]] = cx + d * math.cos(an); p[o[1]] = cy + d * math.sin(an)
            add_nugget(bm, p, .17 if k == 0 else r.uniform(.07, .125), 1, r)
finish('SM_Vein_Ore_01', bm, ['Rock', 'Ore'], CUBE, r)

# Cœur de filon : socle de roche d'où sort une gerbe de minerai.
r = random.Random(47); bm = bmesh.new()
for k in range(9):
    a = k / 9 * 6.283; add_nugget(bm, (.42 * math.cos(a), .42 * math.sin(a), .07), r.uniform(.17, .24), 0, r)
add_nugget(bm, (0, 0, .1), .42, 0, r)
def shard(a, tilt, L, rad, base):
    d = Vector((math.cos(a) * math.sin(tilt), math.sin(a) * math.sin(tilt), math.cos(tilt)))
    b = Vector((math.cos(a) * base, math.sin(a) * base, .12))
    add_cyl(bm, b, b + d * L * .72, rad * .8, 1, 6, rad); add_cyl(bm, b + d * L * .72, b + d * L, rad, 1, 6, .015)
shard(0, 0.05, .82, .16, 0)
for k in range(6): shard(k / 6 * 6.283 + .3, r.uniform(.35, .6), r.uniform(.45, .65), r.uniform(.08, .12), .16)
finish('SM_Vein_Heart', bm, ['Rock', 'Ore'], [[Vector((x * math.cos(a), x * math.sin(a), z)) for x, z in ((.6, 0), (.55, .22), (.25, .75)) for a in [i / 8 * 6.283 for i in range(8)]]], r)

# Toboggan de glace : gouttière en U, posée dans l'axe X.
def slide(name, L, seed):
    r = random.Random(seed); bm = bmesh.new()
    n = int(L * 2)
    for i in range(n):  # plaques de glace jointes, bord supérieur irrégulier
        x = -L / 2 + (i + .5) * L / n
        for s in (-1, 1):
            h = .30 + r.uniform(-.03, .05)
            add_hull(bm, [Vector((x + dx * L / n / 2, s * y, z)) for dx in (-1, 1) for y, z in ((.5, .0), (.62, .0), (.56, h), (.66, h - .03))], 0, .012)
    add_box(bm, (0, 0, .05), (L, 1.12, .10), 0, .01)
    for i in range(max(2, int(L))):
        x = -L / 2 + (i + .5) * L / max(2, int(L))
        add_box(bm, (x, 0, -.03), (.12, 1.3, .08), 1, .015)
        for s in (-1, 1): add_box(bm, (x, s * .68, .1), (.12, .07, .3), 1, .015)
    H = [box_pts((0, 0, .015), (L, 1.3, .17))] + [[Vector((x, s * y, z)) for x in (-L / 2, L / 2) for y, z in ((.5, .0), (.7, .0), (.56, .32), (.7, .32))] for s in (-1, 1)]
    finish(name, bm, ['Ice', 'Bronze'], H, r)
slide('SM_IceSlide_400', 4, 51); slide('SM_IceSlide_200', 2, 52)

# Rune de rebond : dalle octogonale et rune en relief.
r = random.Random(61); bm = bmesh.new()
add_cyl(bm, (0, 0, 0), (0, 0, .13), .62, 0, 8, .58); add_cyl(bm, (0, 0, .13), (0, 0, .16), .54, 0, 8, .52)
add_ring(bm, (0, 0, .15), .40, .46, .035, 1, 24)
for k in range(3):  # flèches vers le haut : trois chevrons
    for s in (-1, 1):
        m = Matrix.Rotation(k * 2.094, 3, 'Z')
        add_box(bm, m @ Vector((s * .075, .2, .165)), (.2, .05, .04), 1, .005, m @ Matrix.Rotation(-s * .75, 3, 'Z'))
add_cyl(bm, (0, 0, .15), (0, 0, .19), .07, 1, 6)
finish('SM_BounceRune', bm, ['Stone', 'Rune'], [[Vector((q * math.cos(a), q * math.sin(a), z)) for q, z in ((.62, 0), (.55, .16)) for a in [i / 8 * 6.283 for i in range(8)]]], r)

# Catapulte : +X est l'avant. Le panier est au repos à l'arrière.
r = random.Random(71); bm = bmesh.new()
for s in (-1, 1):
    add_box(bm, (-.1, s * .55, .1), (2.0, .16, .16), 0)
    add_box(bm, (.35, s * .55, .5), (.16, .13, .75), 0)
    add_hull(bm, [Vector((x, s * y, z)) for y in (.5, .6) for x, z in ((.8, .16), (.68, .16), (.36, .85), (.44, .85))], 0, .01)
    add_cyl(bm, (.35, s * .48, .36), (.35, s * .66, .36), .12, 1, 8)
for x in (-1.0, .15, .8): add_box(bm, (x, 0, .1), (.15, 1.1, .14), 0)
add_cyl(bm, (.35, -.6, .36), (.35, .6, .36), .055, 1, 8)
add_box(bm, (.4, 0, .93), (.17, 1.28, .15), 0); add_box(bm, (.3, 0, .93), (.05, .5, .13), 1)
add_box(bm, (-.6, 0, .11), (.5, .9, .1), 0)
c = Vector((-.6, 0, 0)); H = [box_pts((-.1, 0, .1), (2.0, 1.26, .2)), box_pts((.38, .57, .6), (.3, .16, .8)), box_pts((.38, -.57, .6), (.3, .16, .8)), box_pts((-.6, 0, .28), (.95, .95, .16))]
H += [box_pts((-1.09, 0, .45), (.1, 1.0, .5)), box_pts((-.13, 0, .37), (.1, 1.0, .18))]
H += [box_pts((-.6, s * .5, .45), (1.0, .1, .5)) for s in (-1, 1)]
finish('SM_Catapult_Base', bm, ['Wood', 'Iron', 'Rune'], H, r)
# Bras : origine sur le pivot (.35, 0, .36).
bm = bmesh.new()
add_box(bm, (-.32, 0, -.0), (.85, .13, .12), 0)
seg = 10; t = bmesh.new(); rows = []
for q, z in ((.22, -.06), (.46, .06), (.52, .3), (.46, .3), (.40, .08), (.2, .0)):
    rows.append([t.verts.new((-.95 + q * math.cos(i / seg * 6.283), q * math.sin(i / seg * 6.283), z - (.1 if q > .43 and z > .2 and math.cos(i / seg * 6.283) > .5 else 0))) for i in range(seg)])
for k in range(5):
    for i in range(seg): t.faces.new((rows[k][i], rows[k][(i + 1) % seg], rows[k + 1][(i + 1) % seg], rows[k + 1][i]))
t.faces.new(rows[0]); t.faces.new(rows[5]); bmesh.ops.recalc_face_normals(t, faces=t.faces); merge(bm, t, 1)
add_ring(bm, (-.95, 0, .02), .16, .21, .02, 2, 12)
finish('SM_Catapult_Arm', bm, ['Wood', 'Iron', 'Rune'], [], r)

# Trémie : origine au centre du puits, au niveau du sol ; +X s'éloigne du puits.
r = random.Random(81); bm = bmesh.new()
prof = [(1.2, 1.75, .5), (3.0, 2.35, .5), (4.9, 3.1, 1.15)]  # x, z du fond, demi-largeur
H = []
def seg_box(a, b, ta, tb, grow=0):
    (x1, z1, w1), (x2, z2, w2) = a, b
    return [Vector((x, s * (w + grow), z + dz)) for x, z, w in ((x1, z1, w1), (x2, z2, w2)) for s in (-1, 1) for dz in (ta, tb)]
for i in range(2):
    a, b = prof[i], prof[i + 1]
    p = seg_box(a, b, -.12, 0, .08); add_hull(bm, p, 0, .01); H.append(p)
    for s in (-1, 1):
        ha, hb = ((.6, .75), (.75, .95))[i]
        w = [Vector((x, s * (wd + e), z)) for x, z0, wd, h in ((a[0], a[1], a[2], ha), (b[0], b[1], b[2], hb)) for e in (0, .1) for z in (z0 - .05, z0 + h)]
        add_hull(bm, w, 0, .01); H.append(w)
        top = [w[k] + Vector((0, 0, dz)) for k in (1, 3, 5, 7) for dz in (-.04, .04)]; add_hull(bm, top, 1, .01)
w = [Vector((x, s * 1.25, z)) for x in (4.9, 5.0) for s in (-1, 1) for z in (3.0, 4.05)]; add_hull(bm, w, 0, .01); H.append(w)
for x, y, z in ((3.1, .62, 2.3), (4.75, 1.1, 3.0)):
    for s in (-1, 1): add_box(bm, (x, s * y, z / 2), (.17, .17, z), 0); H.append(box_pts((x, s * y, z / 2), (.17, .17, z)))
add_box(bm, (3.1, 0, 1.1), (.12, 1.3, .14), 0); add_box(bm, (4.75, 0, 1.1), (.12, 2.2, .14), 0)
for s in (-1, 1):
    add_box(bm, (1.55, s * .62, 2.45), (.16, .1, 1.35), 1); 
    add_hull(bm, [Vector((x, s * (y + dy), z + dz)) for x, y, z in ((3.05, .6, 1.2), (1.75, .5, 1.88)) for dy in (-.05, .05) for dz in (-.05, .05)], 0, .01)
add_box(bm, (1.55, 0, 3.12), (.18, 1.36, .12), 1); add_box(bm, (1.45, 0, 3.12), (.04, .4, .07), 2, .005)
finish('SM_ShaftHopper', bm, ['Wood', 'Iron', 'Rune'], H, r)
bm = bmesh.new(); add_box(bm, (0, 0, .35), (.07, .98, .7), 0, .01)
for z in (.15, .55): add_box(bm, (0, 0, z), (.1, .98, .07), 0, .01)
finish('SM_ShaftHopper_Gate', bm, ['Iron'], [box_pts((0, 0, .35), (.1, 1.0, .7))], r)

for i, (ob, kids) in enumerate(made):
    bpy.ops.object.select_all(action='DESELECT')
    for o in [ob] + kids: o.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, ob.name + '.fbx'), use_selection=True, object_types={'MESH'},
        mesh_smooth_type='FACE', apply_scale_options='FBX_SCALE_UNITS', add_leaf_bones=False, bake_anim=False, use_mesh_modifiers=True)
    print('MESH', ob.name, len(ob.data.polygons), [round(v, 2) for v in ob.dimensions])
# Rangés côte à côte dans le .blend, après l'export à l'origine.
x = 0
for ob, kids in made:
    w = max(1, ob.dimensions.x); xs = [v.co.x for v in ob.data.vertices]
    ob.location.x = x - min(xs); x += w + .6
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'VeinPrototype.blend'))

# Rendu de contrôle.
cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); scene.collection.objects.link(cam); scene.camera = cam
cam.data.type = 'ORTHO'; cam.data.ortho_scale = x + 1
cam.rotation_euler = (math.radians(62), 0, math.radians(20))
cam.location = Vector((x / 2, 0, 1)) + cam.rotation_euler.to_matrix() @ Vector((0, 0, 40))
scene.render.engine = 'BLENDER_WORKBENCH'; scene.display.shading.color_type = 'MATERIAL'; scene.display.shading.show_cavity = True
scene.render.resolution_x = 2400; scene.render.resolution_y = 520; scene.render.filepath = os.environ.get('PREVIEW_PNG', os.path.join(OUT, 'preview.png'))
bpy.ops.render.render(write_still=True)
