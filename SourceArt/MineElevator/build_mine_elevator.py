# Vieil ascenseur de mine et salle de grotte faite à la main : régénère les .blend et un FBX par mesh.
# blender --background --factory-startup --python build_mine_elevator.py
# Mesures en cm, axes de Blender (Y est inversé dans Unreal). L'axe X va vers la salle.
import bpy, bmesh, math, os, random
from mathutils import Vector, Matrix, Euler
from mathutils.geometry import delaunay_2d_cdt

HERE = os.path.dirname(os.path.abspath(__file__)); HALL = os.path.join(os.path.dirname(HERE), 'CaveHall')
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene; scene.unit_settings.system = 'METRIC'
PREVIEW = {'Wood': (.25, .15, .08), 'Iron': (.2, .19, .18), 'Brass': (.6, .42, .15), 'Rope': (.4, .32, .2), 'Glow': (1, .6, .2), 'Rock': (.35, .3, .26), 'Face': (.03, .03, .03), 'Steel': (.7, .7, .68), 'Plate': (.42, .42, .42)}
SLOTS = list(PREVIEW)

class Model:
    def __init__(self, seed): self.bm = bmesh.new(); self.r = random.Random(seed); self.slots = []
    def slot(self, name):
        if name not in self.slots: self.slots.append(name)
        return self.slots.index(name)
    def take(self, t, name, m):
        t.transform(m); s = self.slot(name)
        bmesh.ops.recalc_face_normals(t, faces=t.faces)
        for f in t.faces: f.material_index = s
        me = bpy.data.meshes.new('tmp'); t.to_mesh(me); t.free(); self.bm.from_mesh(me); bpy.data.meshes.remove(me)
    def box(self, c, size, name='Wood', rot=(0, 0, 0), bevel=.8, wobble=0):
        """Poutre ou planche ; wobble : bois usé, coins et angles irréguliers."""
        t = bmesh.new(); bmesh.ops.create_cube(t, size=1)
        for v in t.verts:
            v.co = Vector(v.co[i] * size[i] + self.r.uniform(-wobble, wobble) for i in range(3))
        if bevel: bmesh.ops.bevel(t, geom=t.edges[:], offset=min(bevel, min(size) * .3), segments=1, affect='EDGES', clamp_overlap=True)
        turn = [math.radians(a) + math.radians(self.r.uniform(-.5, .5) * min(wobble, 1)) for a in rot]
        self.take(t, name, Matrix.Translation(c) @ Euler(turn).to_matrix().to_4x4())
    def bar(self, a, b, w, name='Iron', sides=4, bevel=0):
        """Barre entre deux points."""
        a, b = Vector(a), Vector(b); d = b - a; t = bmesh.new()
        bmesh.ops.create_cone(t, cap_ends=True, segments=sides, radius1=w / 2 * 1.2, radius2=w / 2 * 1.2, depth=d.length)
        if bevel: bmesh.ops.bevel(t, geom=t.edges[:], offset=bevel, segments=1, affect='EDGES', clamp_overlap=True)
        self.take(t, name, Matrix.Translation((a + b) / 2) @ d.to_track_quat('Z', 'Y').to_matrix().to_4x4() @ Matrix.Rotation(math.pi / 4, 4, 'Z'))
    def ring(self, c, radius, w, depth, name='Iron', axis='X', n=16):
        """Anneau plat : section w x depth."""
        t = bmesh.new(); rows = []
        for k in range(n):
            a = k / n * math.tau; u = Vector((math.cos(a), math.sin(a), 0))
            rows.append([t.verts.new(u * (radius + dr) + Vector((0, 0, dz))) for dr, dz in ((-w / 2, -depth / 2), (w / 2, -depth / 2), (w / 2, depth / 2), (-w / 2, depth / 2))])
        for k in range(n):
            p, q = rows[k], rows[(k + 1) % n]
            for i in range(4): t.faces.new((p[i], p[(i + 1) % 4], q[(i + 1) % 4], q[i]))
        m = Matrix.Rotation(math.pi / 2, 4, 'Y') if axis == 'X' else Matrix.Rotation(math.pi / 2, 4, 'X') if axis == 'Y' else Matrix()
        self.take(t, name, Matrix.Translation(c) @ m)
    def bolts(self, pts, axis=(1, 0, 0), size=3):
        for p in pts: self.bar(p, Vector(p) + Vector(axis) * size * .6, size, 'Iron', 6)

made = []
def finish(name, m, folder=HERE, fix=True):
    bm = m.bm; uv = bm.loops.layers.uv.new('UVMap'); col = bm.loops.layers.float_color.new('Color')
    bm.normal_update()
    for f in bm.faces:
        f.smooth = False; n = f.normal; a = max(range(3), key=lambda i: abs(n[i])); g = m.r.uniform(.7, 1)
        for l in f.loops:
            c = l.vert.co / 100
            l[uv].uv = [(c.y, c.z), (c.x, c.z), (c.x, c.y)][a]; l[col] = (g, g, g, 1)
    bmesh.ops.scale(bm, vec=(.01, .01, .01), verts=bm.verts)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for s in m.slots:
        mt = bpy.data.materials.get(s) or bpy.data.materials.new(s); mt.diffuse_color = (*PREVIEW[s], 1); me.materials.append(mt)
    ob = bpy.data.objects.new(name, me); scene.collection.objects.link(ob); made.append((ob, folder))
    print(name, len(me.polygons), 'faces', [round(x, 2) for x in ob.dimensions])

# ---------------------------------------------------------------- Cabine
H, TOP = 115, 250
m = Model(1)
for i in range(9): m.box((m.r.uniform(-1, 1), -102 + i * 25.5, -3 - m.r.uniform(0, 1)), (236, 24, 6), rot=(0, 0, 0), wobble=.7)
for x in (-95, 0, 95): m.box((x, 0, -11), (12, 236, 9), 'Iron')
for x in (-119, 119):
    for y in (-119, 119): m.box((x, y, TOP / 2), (11, 11, TOP + 16), wobble=.5); m.box((x, y, 8), (13, 13, 16), 'Iron'); m.box((x, y, TOP - 8), (13, 13, 14), 'Iron')
for s in (-1, 1):                         # murs de côté : planches, celui des boutons compris
    for i in range(9):
        h = 188 + m.r.uniform(-7, 5)
        m.box((-100 + i * 25, s * 119, h / 2), (23.5, 4, h), wobble=.8, rot=(0, m.r.uniform(-.8, .8), 0))
    for z in (20, 165): m.box((0, s * 115.5 if z == 20 else s * 122.5, z), (236, 3, 9), 'Iron')
    m.box((0, s * 119, TOP), (238, 9, 9), 'Iron')
    for i in range(5): m.bar((-90 + i * 45, s * 119, 186), (-90 + i * 45, s * 119, TOP), 3, 'Iron', 6)
for i in range(9):                        # fond : planches basses, croisillons au-dessus
    h = 98 + m.r.uniform(-4, 4)
    if i != 6: m.box((-119, -100 + i * 25, h / 2), (4, 23.5, h), wobble=.8, rot=(m.r.uniform(-1, 1), 0, 0))
    else: m.box((-119, -100 + i * 25, 31), (4, 23, 62), wobble=2, rot=(2, 0, 0))     # planche cassée
m.box((-119, 0, 104), (8, 236, 9), 'Iron'); m.box((-119, 0, TOP), (9, 238, 9), 'Iron'); m.box((119, 0, TOP), (9, 238, 9), 'Iron')
for i in range(4):
    y = -114 + i * 57; m.bar((-119, y, 108), (-119, y + 57, 246), 3); m.bar((-117, y + 57, 108), (-117, y, 246), 3)
for i in range(8):                        # toit ajouré
    if i != 2: m.box((-100 + i * 28.5, 0, TOP + 6), (24, 240, 4), wobble=.9, rot=(0, 0, m.r.uniform(-.8, .8)))
for y in (-70, 70): m.box((0, y, TOP + 11), (240, 9, 7), 'Iron')
for x, y in ((-95, -70), (95, -70), (-95, 70), (95, 70)): m.bar((x, y, TOP + 12), (0, 0, TOP + 44), 4)
m.ring((0, 0, TOP + 47), 8, 4, 4, 'Iron', 'X', 12)
m.bolts([(113, y, z) for y in (-119, 119) for z in (8, 240)]); m.bolts([(x, s * 113.5, 20) for s in (-1, 1) for x in (-100, -50, 0, 50, 100)], (0, 1, 0), 2.5)
finish('SM_Elevator_Cabin', m)

# ---------------------------------------------------------------- Grille : croisillons de fer plats
m = Model(2); W, GH = 114, 208
for y in (-W, W): m.box((0, y, GH / 2), (4, 6, GH), 'Iron')
for z in (3, 70, 138, GH - 3): m.box((0, 0, z), (4, 2 * W, 6), 'Iron')
for i in range(7):
    y = -W + i * 2 * W / 7; s = 2 * W / 7
    for z0, z1 in ((3, 70), (70, 138), (138, GH - 3)):
        m.bar((1, y, z0), (1, y + s, z1), 2.6); m.bar((-1, y + s, z0), (-1, y, z1), 2.6)
m.box((4, 78, 104), (5, 4, 26), 'Brass')
finish('SM_Elevator_Gate', m)

# ---------------------------------------------------------------- Porte d'étage en bois, avec pancarte
m = Model(3)
for s in (-1, 1):
    m.box((0, s * 148, 158), (28, 30, 330), bevel=2, wobble=1.6); m.box((0, s * 148, 10), (33, 35, 22), 'Iron'); m.box((0, s * 148, 268), (32, 33, 9), 'Iron')
    m.bar((2, s * 136, 236), (2, s * 78, 304), 15, 'Wood', 4, 1.2)
m.box((2, 0, 318), (32, 380, 30), bevel=2, wobble=2, rot=(.7, 0, 0))
m.box((18, 0, 318), (4, 74, 50), bevel=1, wobble=1.2, rot=(-2, 0, 0)); m.bolts([(20, y, z) for y in (-32, 32) for z in (300, 336)])
m.box((-32, 0, -3), (104, 262, 8), 'Iron')   # palier : rejoint presque la cabine
m.bolts([(16, s * 148, z) for s in (-1, 1) for z in (264, 272, 14)])
finish('SM_Elevator_Portal', m)

# ---------------------------------------------------------------- Boisage du puits
m = Model(4)
for x in (-154, 154):
    for y in (-154, 154): m.box((x, y, 100), (15, 15, 200.5), bevel=1.2)
for y in (-137, 137): m.box((0, y, 100), (9, 6, 200.5), 'Iron', bevel=0); m.box((0, y * 1.07, 100), (20, 3, 200.5), 'Iron', bevel=0)
finish('SM_Elevator_Posts', m)
m = Model(5)
for s in (-1, 1):
    m.box((s * 156, 0, 0), (13, 326, 17), bevel=1.2, wobble=1.2); m.box((0, s * 156, 2), (326, 13, 17), bevel=1.2, wobble=1.2)
m.bolts([(s * 148.5, t * 130, 0) for s in (1,) for t in (-1, 1)], (-1, 0, 0), 4)
finish('SM_Elevator_Ring', m)

# ---------------------------------------------------------------- Poulie, treuil, corde, lanterne
m = Model(6); R = 60
m.ring((0, 0, 0), R - 4, 6, 7, 'Iron', 'Y', 24)
for s in (-1, 1): m.ring((0, s * 5, 0), R - 1, 9, 2.5, 'Iron', 'Y', 24)
for k in range(6):
    a = k / 6 * math.tau; m.bar((0, 0, 0), (math.cos(a) * (R - 6), 0, math.sin(a) * (R - 6)), 5, 'Wood')
m.bar((0, -26, 0), (0, 26, 0), 9, 'Iron', 8); m.bar((0, -9, 0), (0, 9, 0), 18, 'Iron', 10)
finish('SM_Elevator_Wheel', m)
m = Model(7)                              # origine : haut de la corde, la poulie est à x = -60
for s in (-1, 1):
    m.box((0, s * 24, -9), (326, 14, 20), bevel=1.5, wobble=1); m.box((-60, s * 24, 4), (26, 15, 12), 'Iron')
m.bar((-128, -70, -130), (-128, 70, -130), 30, 'Wood', 10); m.bar((-128, -95, -130), (-128, 95, -130), 7, 'Iron', 8)
for y in (-32, 32): m.ring((-128, y, -130), 20, 9, 4, 'Iron', 'Y', 14)
for i in range(9): m.ring((-128, -24 + i * 6, -130), 20, 4.5, 5, 'Rope', 'Y', 12)
for y in (-84, 84): m.box((-138, y, -130), (22, 12, 60), bevel=1, wobble=.6)
m.bar((-120, 0, 0), (-112, 0, -116), 4, 'Rope', 6)
finish('SM_Elevator_Headframe', m)
m = Model(8); m.bar((0, 0, -100), (0, 0, 0), 4, 'Rope', 7); finish('SM_Elevator_Rope', m)
m = Model(9)
m.bar((0, 0, -14), (0, 0, 0), 1.2, 'Iron', 5); m.ring((0, 0, -16), 4, 1.5, 1.5, 'Iron', 'X', 8)
t = bmesh.new(); bmesh.ops.create_cone(t, cap_ends=True, segments=6, radius1=10, radius2=3, depth=8); m.take(t, 'Iron', Matrix.Translation((0, 0, -23)))
m.bar((0, 0, -44), (0, 0, -27), 9, 'Glow', 6); m.bar((0, 0, -48), (0, 0, -44), 14, 'Iron', 6)
for k in range(6):
    a = k / 6 * math.tau; m.bar((math.cos(a) * 8, math.sin(a) * 8, -45), (math.cos(a) * 8, math.sin(a) * 8, -26), 1, 'Iron', 4)
finish('SM_Elevator_Lantern', m)

# ---------------------------------------------------------------- Boutons : tableau 3 x 3, emplacement vide, chiffres
# Mêmes mesures que SFMineElevator.cpp : pas des cases, et place du bouton à droite de sa plaque noire.
PITCH_Y, PITCH_Z, PLAQUE_Y, BUTTON_Y = 26, 15.5, -7, 6
def shrink(m, k=.62): bmesh.ops.scale(m.bm, vec=(k, k, k), verts=m.bm.verts); return m
def digit(m, d, slot, size, x, y=0, z=0, depth=.35):
    """Chiffre en relief, lisible depuis +X."""
    cu = bpy.data.curves.new('d', 'FONT'); cu.body = str(d); cu.size = size; cu.align_x = 'CENTER'; cu.align_y = 'CENTER'; cu.extrude = depth; cu.resolution_u = 3; cu.offset = size * .022
    o = bpy.data.objects.new('d', cu); scene.collection.objects.link(o)
    me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); t = bmesh.new(); t.from_mesh(me)
    lo = [min(v.co[i] for v in t.verts) for i in range(2)]; hi = [max(v.co[i] for v in t.verts) for i in range(2)]
    bmesh.ops.translate(t, vec=(-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, 0), verts=t.verts); bmesh.ops.triangulate(t, faces=t.faces)
    m.take(t, slot, Matrix.Translation((x, y, z)) @ Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))); bpy.data.objects.remove(o)

def socket(m, x):                         # bague ronde et fils qui dépassent
    m.ring((x + .6, 0, 0), 10.2, 2.6, 2.4, 'Iron', 'X', 20); m.ring((x + .1, 0, 0), 6.5, 1.5, .8, 'Brass', 'X', 16)
    for y, z, c in ((-2, 2, 'Brass'), (2.5, 1, 'Rope'), (0, -3, 'Brass')):
        m.bar((x - .6, y, z), (x + 2.4, y * 1.3, z - .5), .8, c, 5); m.bar((x + 2.4, y * 1.3, z - .5), (x + 3.4, y * 1.9, z - 3), .8, c, 5)
m = Model(10); t = bmesh.new(); bmesh.ops.create_cone(t, cap_ends=True, segments=20, radius1=9.2, radius2=9.2, depth=.6)
m.take(t, 'Face', Matrix.Translation((.3, 0, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'Y')); socket(m, 1.6); finish('SM_Elevator_Socket', shrink(m))
m = Model(12); m.box((.8, 0, 0), (1.6, 27, 27), 'Iron', bevel=.5); socket(m, 1.6)
m.bolts([(1.6, y, z) for y in (-11, 11) for z in (-11, 11)], (1, 0, 0), 2.4); finish('SM_Elevator_CallPlate', shrink(m))
m = Model(13); W, T = 3 * PITCH_Y + 6, 3 * PITCH_Z + 7     # tôle usée : neuf cases, 1 en haut à gauche
m.box((-.9, 0, 0), (1.8, W, T), 'Plate', bevel=.6); m.box((-2.6, 0, 0), (2, W + 4, T + 4), 'Iron', bevel=.6)
for k in range(9):
    y = (k % 3 - 1) * PITCH_Y; z = (1 - k // 3) * PITCH_Z
    m.box((.25, y + PLAQUE_Y, z), (.9, 8.2, 10), 'Face', bevel=.25); digit(m, k + 1, 'Steel', 8.6, .75, y + PLAQUE_Y, z, .25)
m.bolts([(0, y, z) for y in (-W / 2 + 2, W / 2 - 2) for z in (-T / 2 + 2, T / 2 - 2) if (y, z) != (W / 2 - 2, -T / 2 + 2)], (1, 0, 0), 2)
m.bar((0, W / 2 - 2, -T / 2 + 2), (.1, W / 2 - 2, -T / 2 + 2), 1.4, 'Face', 8)      # une vis manque
finish('SM_Elevator_Panel', m)
m = Model(11)
t = bmesh.new(); bmesh.ops.create_cone(t, cap_ends=True, segments=20, radius1=8.6, radius2=8.6, depth=5); bmesh.ops.bevel(t, geom=t.edges[:], offset=.5, segments=1, affect='EDGES', clamp_overlap=True)
m.take(t, 'Iron', Matrix.Translation((3.4, 0, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'Y'))
t = bmesh.new(); bmesh.ops.create_cone(t, cap_ends=True, segments=20, radius1=7.4, radius2=6.6, depth=2.6)
m.take(t, 'Face', Matrix.Translation((7, 0, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'Y'))
m.ring((6.2, 0, 0), 7.9, 1.4, 1.6, 'Brass', 'X', 20)
finish('SM_Elevator_Button', shrink(m))
for d in range(1, 10): m = Model(20 + d); digit(m, d, 'Glow', 11.5, 8.4); finish(f'SM_Elevator_Digit_{d}', shrink(m))

# ---------------------------------------------------------------- Salle faite à la main. Mêmes mesures que SFCaveFloor.
ROOM, RIM, MID, SHAFT, EDGE, CUT_X, CUT_Y = 1200, 620, 900, 400, 1420, 1230, 190
def sheet(seed, inner, height, up, step=56):
    """Nappe de triangles entre deux cercles ; height(r, bruit) donne sa hauteur, up le côté visible."""
    m = Model(seed); pts = []
    rings = max(round((EDGE - inner) / step), 1)
    for k in range(rings + 1):
        r0 = inner + (EDGE - inner) * k / rings; n = max(round(math.tau * r0 / step), 3) if r0 > 1 else 1
        if k == 0 and inner: n = 48
        for i in range(n):
            j = 0 if k in (0, rings) else step * .3
            a = (i + (k % 2) * .5 * (k > 0)) / n * math.tau; r = r0 + m.r.uniform(-j, j); a += m.r.uniform(-j, j) / max(r0, 1)
            pts.append(Vector((math.cos(a) * r, math.sin(a) * r)))
    # Découpe du puits de l'ascenseur, du côté X : rien ne doit traverser le passage de la cabine.
    k = len(pts); far = math.sqrt(EDGE ** 2 - CUT_Y ** 2); pts += [Vector((far, -CUT_Y)), Vector((CUT_X, -CUT_Y)), Vector((CUT_X, CUT_Y)), Vector((far, CUT_Y))]
    vs, _, fs, *_ = delaunay_2d_cdt(pts, [(k, k + 1), (k + 1, k + 2), (k + 2, k + 3)], [], 0, .001); t = m.bm
    bv = [t.verts.new((v.x, v.y, height(v.length, m.r.uniform(0, 1) if v.length > inner + 2 else 0))) for v in vs]
    for f in fs:
        c = sum((vs[i] for i in f), Vector((0, 0))) / 3
        if c.length < inner * .985 or (c.x > CUT_X and abs(c.y) < CUT_Y): continue
        face = t.faces.new([bv[i] for i in f]); face.normal_update()
        if (face.normal.z > 0) != up: face.normal_flip()
    m.slot('Rock'); return m
def smooth(a, b, x): x = min(max((x - a) / (b - a), 0), 1); return x * x * (3 - 2 * x)
def ground(r, n): return (n - .5) * 5 * (1 - smooth(1080, 1180, r)) - 38 * smooth(1170, 1260, r)
def ceiling(r, n):
    a = max((r - SHAFT) / (ROOM - SHAFT), 0); return MID + (RIM - MID) * a * a - n * 34 * (1 - smooth(1060, 1180, r)) - 14 * smooth(1120, 1200, r)
m = sheet(31, 0, ground, True); finish('SM_CaveHall_Floor', m, HALL)
def tube(m, rows, n=48, inward=True):
    """Anneaux empilés (rayon, hauteur, irrégularité) reliés par des triangles."""
    grid = []
    for k, (r, z, j) in enumerate(rows):
        grid.append([m.bm.verts.new((math.cos(i / n * math.tau) * (r + m.r.uniform(-j, j)), math.sin(i / n * math.tau) * (r + m.r.uniform(-j, j)), z + m.r.uniform(-j, j) * .6)) for i in range(n)])
    for k in range(len(rows) - 1):
        for i in range(n):
            a, b, c, d = grid[k][i], grid[k][(i + 1) % n], grid[k + 1][(i + 1) % n], grid[k + 1][i]
            for q in (((a, b, c), (a, c, d)) if (i + k) % 2 else ((a, b, d), (b, c, d))):
                f = m.bm.faces.new(q if not inward else q[::-1]); f.normal_update()
# Les collisions du sol sont des boîtes épaisses, ajoutées dans Unreal : une nappe mince laisserait passer les petits objets.
# Sol percé : une margelle de pierre autour du trou, puis le puits s'élargit dessous.
m = sheet(32, 368, ground, True); tube(m, [(368, 0, 0), (360, 24, 3), (318, 27, 3), (300, 14, 3), (304, -30, 4), (345, -62, 4), (400, -90, 0)], inward=True)
finish('SM_CaveHall_FloorHole', m, HALL)
m = sheet(33, SHAFT, ceiling, False); finish('SM_CaveHall_Ceiling', m, HALL)
m = Model(34); m.slot('Rock'); tube(m, [(400, 0, 0)] + [(408, z, 20) for z in (57, 114, 171, 228, 285, 342)] + [(400, 400, 0)], inward=True); finish('SM_CaveHall_Shaft', m, HALL)

for ob, folder in made:
    bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(folder, ob.name + '.fbx'), use_selection=True, object_types={'MESH'}, add_leaf_bones=False,
                             apply_scale_options='FBX_SCALE_UNITS', mesh_smooth_type='FACE', colors_type='LINEAR', bake_anim=False)
x = 0
for ob, folder in made:
    xs = [v.co.x for v in ob.data.vertices]; ob.location.x = x - min(xs); x += max(xs) - min(xs) + .5
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, 'MineElevator.blend'))
