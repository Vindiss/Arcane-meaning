# Dome du ciel et faisceaux de lumiere. A lancer avec Blender en arriere-plan. 1 unite = 1 cm.
import bpy, math, os, random
OUT = os.path.dirname(os.path.abspath(__file__)); bpy.ops.wm.read_factory_settings(use_empty=True)
def make(name, verts, faces, uvs, cols=None):
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); uv = me.uv_layers.new(name='UVMap')
    col = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER') if cols else None
    for l in me.loops:
        uv.data[l.index].uv = uvs[l.vertex_index]
        if cols: col.data[l.index].color = cols[l.vertex_index]
    for p in me.polygons: p.use_smooth = True
    ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'), use_selection=True, global_scale=.01, apply_scale_options='FBX_SCALE_NONE', axis_forward='-Z', axis_up='Y', mesh_smooth_type='FACE', colors_type='LINEAR')
    print('OK', name, len(faces))
# Dome : demi-sphere vue de l'interieur, qui descend juste sous le bord du puits.
R, S, T = 3000, 32, 12; v, f, u = [], [], []
for j in range(T + 1):
    a = math.radians(-1.5 + 91.5 * j / T)
    for i in range(S): b = math.tau * i / S; v.append((R * math.cos(a) * math.cos(b), R * math.cos(a) * math.sin(b), R * math.sin(a))); u.append((i / S, j / T))
for j in range(T):
    for i in range(S): k = (i + 1) % S; f.append((j * S + i, (j + 1) * S + i, (j + 1) * S + k, j * S + k))
make('SM_SkyDome', v, f, u)
# Faisceaux : tubes ouverts autour de l'axe, de tailles variees, qui s'elargissent un peu vers le bas.
r = random.Random(4); TOP, LOW, N, ROWS = 1560, -3040, 14, 8; v, f, u, c = [], [], [], []
for k in range(12):
    a = k * 2.39996 + r.uniform(-.3, .3); d = 205 * math.sqrt((k + .4) / 12); rad = r.choice((26, 34, 48, 66, 90)) * r.uniform(.85, 1.15)
    x, y = d * math.cos(a), d * math.sin(a); col = (r.uniform(.35, 1), r.random(), 0, 1); base = len(v)
    for j in range(ROWS + 1):
        t = j / ROWS; z = TOP + (LOW - TOP) * t; w = rad * (.8 + .55 * t); s = .9 + .2 * t
        for i in range(N): b = math.tau * i / N; v.append((x * s + w * math.cos(b), y * s + w * math.sin(b), z)); u.append((i / N, t)); c.append(col)
    for j in range(ROWS):
        for i in range(N): n = (i + 1) % N; f.append((base + j * N + i, base + (j + 1) * N + i, base + (j + 1) * N + n, base + j * N + n))
make('SM_GodRays', v, f, u, c)
