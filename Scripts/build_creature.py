# creature meshes. bunch of capsules + balls voxel wrapped into one skin (just the capsules looked like a toy)
# run in the editor: py Scripts/build_creature.py
# part names = scene comps in ASAStalker. cm, X fwd Y right Z up, relative to each part's pivot
import math
import random
import unreal

P = unreal.GeometryScript_Primitives
VOX = unreal.GeometryScript_MeshVoxelProcessing
DEF = unreal.GeometryScript_MeshDeformers
SIMP = unreal.GeometryScript_MeshSimplification
BOOL = unreal.GeometryScript_MeshBooleans
NRM = unreal.GeometryScript_Normals
eal = unreal.EditorAssetLibrary

FOLDER = "/Game/Creature/"
PO = unreal.GeometryScriptPrimitiveOptions()
CENTER = unreal.GeometryScriptPrimitiveOriginMode.CENTER

random.seed(7)


def V(x, y, z):
    return unreal.Vector(x, y, z)


def xf(loc, rot=None, scale=(1, 1, 1)):
    return unreal.Transform(loc, rot or unreal.Rotator(0, 0, 0), V(*scale))


def capsule(m, a, b, r):
    # capsule from point a to point b
    a, b = V(*a), V(*b)
    d = b - a
    ln = d.length()
    rot = unreal.MathLibrary.make_rot_from_z(d.normal())
    P.append_capsule(m, PO, xf((a + b) * 0.5, rot), r, max(ln, 0.01), 4, 10, 0, CENTER)


def ball(m, c, r, scale=(1, 1, 1), rot=None):
    P.append_sphere_lat_long(m, PO, xf(V(*c), rot, scale), r, 10, 14, CENTER)


def limb(m, a, b, r0, r1, n=6):
    # tapered limb, a row of capsules that get thinner from a to b
    for i in range(n):
        t0, t1 = i / n, (i + 1) / n
        p0 = [a[k] + (b[k] - a[k]) * t0 for k in range(3)]
        p1 = [a[k] + (b[k] - a[k]) * t1 for k in range(3)]
        capsule(m, p0, p1, r0 + (r1 - r0) * (t0 + t1) * 0.5)


def chain(m, pts, radii, knuckle=0.0):
    for i in range(len(pts) - 1):
        capsule(m, pts[i], pts[i + 1], radii[i])
        if knuckle and i > 0:
            ball(m, pts[i], radii[i] + knuckle)


def cone(m, base, d, ln, r):
    d = V(*d).normal()
    rot = unreal.MathLibrary.make_rot_from_z(d)
    P.append_cone(m, PO, xf(V(*base), rot), r, 0.05, ln, 8, 2, True)


def grid(cell):
    g = unreal.GeometryScript3DGridParameters()
    g.size_method = unreal.GeometryScriptGridSizingMethod.GRID_CELL_SIZE
    g.grid_cell_size = cell
    return g


def smooth(m, n, alpha=0.3):
    sm = unreal.GeometryScriptIterativeMeshSmoothingOptions()
    sm.num_iterations = n
    sm.alpha = alpha
    DEF.apply_iterative_smoothing_to_mesh(m, unreal.GeometryScriptMeshSelection(), sm)


def lumps(m, mag, freq):
    no = unreal.GeometryScriptPerlinNoiseOptions()
    no.apply_along_normal = True
    lay = no.base_layer
    lay.magnitude = mag
    lay.frequency = freq
    lay.random_seed = random.randint(1, 9999)
    no.base_layer = lay
    DEF.apply_perlin_noise_to_mesh2(m, unreal.GeometryScriptMeshSelection(), no)


def finish(m, tris):
    SIMP.apply_simplify_to_triangle_count(m, tris, unreal.GeometryScriptSimplifyMeshOptions())
    NRM.recompute_normals(m, unreal.GeometryScriptCalculateNormalsOptions())
    return m


def wrap(m, cell, close=1.2, smoothing=6):
    # voxel wrap everything into one skin, then fillet the joints a bit
    so = unreal.GeometryScriptSolidifyOptions()
    so.grid_parameters = grid(cell)
    so.winding_threshold = 0.5
    so.solid_at_boundaries = True
    so.extend_bounds = 4.0
    so.surface_search_steps = 4
    VOX.apply_mesh_solidify(m, so)
    if close > 0:
        mo = unreal.GeometryScriptMorphologyOptions()
        mo.operation = unreal.GeometryScriptMorphologicalOpType.CLOSE
        mo.distance = close
        mo.sdf_grid_parameters = grid(cell)
        mo.mesh_grid_parameters = grid(cell)
        VOX.apply_mesh_morphology(m, mo)
    if smoothing:
        smooth(m, smoothing)
    return m


def cut(m, c, r, scale=(1, 1, 1), rot=None):
    tool = unreal.DynamicMesh()
    ball(tool, c, r, scale, rot)
    BOOL.apply_mesh_boolean(m, unreal.Transform(), tool, unreal.Transform(),
                            unreal.GeometryScriptBooleanOperation.SUBTRACT, unreal.GeometryScriptMeshBooleanOptions())


def save(m, name):
    path = FOLDER + name
    if eal.does_asset_exist(path):
        sm = eal.load_asset(path)
        unreal.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
            m, sm, unreal.GeometryScriptCopyMeshToAssetOptions(), unreal.GeometryScriptMeshWriteLOD())
    else:
        o = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
        o.enable_collision = False
        o.enable_nanite = False
        o.enable_recompute_normals = False
        o.enable_recompute_tangents = True
        unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(m, path, o)
    eal.save_asset(path, False)
    # print(m.get_triangle_count(), m.get_vertex_count())
    print("SA creature: saved %s (%d tris)" % (name, m.get_triangle_count()))


# ---- body
# hunched, way too thin, ribs and spine showing through the skin. feet at 0
SPINE = [(118, -3), (140, -7), (162, -8), (184, -4), (200, 4), (207, 13)]  # (z, x)


def spine_x(z):
    for (z0, x0), (z1, x1) in zip(SPINE, SPINE[1:]):
        if z <= z1:
            return x0 + (x1 - x0) * (z - z0) / (z1 - z0)
    return SPINE[-1][1]


def chest(z):
    # ribcage cross section at height z -> (center x, rx, ry) or None
    k = 1 - ((z - 175) / 22.0) ** 2
    if k <= 0:
        return None
    k = math.sqrt(k)
    return spine_x(z) + 6, 10.5 * k + 1, 13.5 * k + 1


def body():
    m = unreal.DynamicMesh()
    for s in (-1, 1):
        hip, knee, ankle = (-2, s * 10, 112), (9, s * 12.5, 62), (-1, s * 11, 9)
        limb(m, hip, knee, 5.6, 3.6)
        limb(m, knee, ankle, 3.4, 2.3)
        ball(m, knee, 4.6, (1.15, 1, 1.1))  # bony knee
        ball(m, (3, s * 12, 44), 1, (3, 3, 9))  # bit of calf, barely
        ball(m, (-1, s * 11, 10), 2.9)  # ankle
        capsule(m, (-1, s * 11, 8), (22, s * 12.5, 2.5), 2.6)  # long foot
        ball(m, (-4, s * 11, 4), 3.4)  # heel
        for t in (-1, 0, 1):
            capsule(m, (19, s * 12.5 + t * 2, 2.6), (30, s * 12.5 + t * 3.2, 1.4), 1.1)

    ball(m, (-2, 0, 115), 1, (8, 12.5, 7.5))  # pelvis
    for s in (-1, 1):
        ball(m, (3, s * 10, 121), 1, (4.5, 2, 2.2), unreal.Rotator(0, 0, s * 25))  # hip bones poking out
        capsule(m, (5, s * 8, 118), (6, s * 2, 108), 1.4)  # the v lines down to the groin

    # spine core, thin at the waist
    for (z0, x0), (z1, x1) in zip(SPINE, SPINE[1:]):
        capsule(m, (x0, 0, z0), (x1, 0, z1), 6 if z1 < 160 else 7)

    # ribcage as a stack of slices so the ribs can sit right on its surface
    z = 154
    while z <= 197:
        c = chest(z)
        if c:
            ball(m, (c[0], 0, z), 1, (c[1] - 1.2, c[2] - 1.2, 3.2))
        z += 2.5
    for i, zr in enumerate([158, 164, 170, 176, 182, 188, 193]):
        for s in (-1, 1):
            pts = []
            for k in range(10):
                a = math.radians(170 - k * 16)  # back -> front
                zz = zr - (1 - math.cos(a)) * 3.5  # ribs drop toward the front
                c = chest(zz) or chest(zr)
                pts.append((c[0] + c[1] * math.cos(a), s * c[2] * math.sin(a), zz))
            chain(m, pts, [1.5] * 9)
    # sunken belly under the ribs
    capsule(m, (spine_x(130) + 4, 0, 128), (spine_x(150) + 5, 0, 152), 5.5)
    # vertebrae
    for i in range(18):
        zz = 124 + i * 4.6
        c = chest(zz)
        bx = (c[0] - c[1] if c else spine_x(zz) - 5.5) - 0.6
        ball(m, (bx, 0, zz), 2.0, (1, 0.8, 1))
    for s in (-1, 1):
        ball(m, (spine_x(188) - 5, s * 9, 189), 1, (2.2, 6, 8.5), unreal.Rotator(roll=s * 10, pitch=-12, yaw=0))
        capsule(m, (11, 0, 204), (7, s * 23, 200), 2.8)  # collarbone
        ball(m, (6, s * 23, 199), 4.8)  # shoulder
    # neck, long and leaning out, tendons + adam's apple
    limb(m, (12, 0, 203), (25, 0, 221), 4.0, 3.2, 4)
    for s in (-1, 1):
        capsule(m, (14, s * 4.5, 201), (25, s * 2.4, 219), 1.3)
    ball(m, (20, 0, 210), 1.6)
    wrap(m, 0.6, close=1.0, smoothing=4)
    lumps(m, 0.55, 0.13)
    return finish(m, 40000)


# ---- head (pivot = top of neck)
def head():
    m = unreal.DynamicMesh()
    ball(m, (0, 0, 13), 1, (12.5, 8.2, 10), unreal.Rotator(0, -22, 0))  # skull, swept back and up
    ball(m, (8, 0, 6), 1, (7.5, 6.3, 10))  # long narrow face
    for s in (-1, 1):
        ball(m, (11.2, s * 5.4, 6.8), 1, (2.4, 1.2, 1.2))  # cheekbones, sharp
        capsule(m, (11, s * 5.8, 7), (2, s * 6.6, 7.5), 1.1)  # arch back to the ear
        capsule(m, (13.5, s * 3.5, 0.3), (8, s * 6.2, 2.5), 1.0)  # mouth corners, stretched way back
    ball(m, (11.8, 0, 1.6), 1, (4.2, 4.4, 2.8))  # upper jaw
    capsule(m, (2, 0, 4), (-4, 0, 9), 3.0)  # base of skull
    wrap(m, 0.3, close=0.5, smoothing=3)
    for s in (-1, 1):
        cut(m, (14.3, s * 3.6, 10.0), 1, (2.9, 2.3, 2.8))  # eye sockets, deep
        cut(m, (15.7, s * 0.9, 5.6), 1, (1.6, 0.55, 1.9))  # nose slits
    smooth(m, 2, 0.2)
    lumps(m, 0.18, 0.25)
    return finish(m, 18000)


def jaw():
    # pivot is the hinge, (3,0,3) on the head. hangs open in C++
    m = unreal.DynamicMesh()
    for s in (-1, 1):
        capsule(m, (0, s * 5.2, 0), (7, s * 3.7, -8), 1.5)
        capsule(m, (7, s * 3.7, -8), (11.2, s * 1.2, -9.6), 1.4)
    ball(m, (11.6, 0, -9.8), 1.9)
    wrap(m, 0.25, close=0.4, smoothing=3)
    lumps(m, 0.1, 0.3)
    return finish(m, 6000)


def teeth(upper):
    # thin needle teeth. upper ones in head space, lower ones in jaw space
    m = unreal.DynamicMesh()
    if upper:
        cx, cz, rad, d = 11.3, -0.2, 4.3, -1
    else:
        cx, cz, rad, d = 8.2, -8.4, 3.0, 1
    for i in range(-5, 6):
        a = math.radians(i * 13)
        base = (cx + rad * math.cos(a), rad * math.sin(a), cz)
        ln = random.uniform(2.4, 4.5) if upper else random.uniform(1.8, 3.2)
        tilt = (random.uniform(-0.3, 0.3), random.uniform(-0.2, 0.2), d)
        cone(m, base, tilt, ln, random.uniform(0.3, 0.5))
    NRM.recompute_normals(m, unreal.GeometryScriptCalculateNormalsOptions())
    return m


# ---- arms (pivot = shoulder, hanging down)
def arm(s):
    # s = -1 left, 1 right. way too long, fingers end around the knees
    m = unreal.DynamicMesh()
    inward = -s
    elbow = (3, s * 3, -70)
    wrist = (12, s * 1, -136)
    ball(m, (0, s * 1, -5), 1, (4.6, 4.6, 8))  # deltoid, blends into the body shoulder
    limb(m, (0, 0, -2), elbow, 4.0, 2.8)
    ball(m, elbow, 3.4)
    ball(m, (0.5, s * 3, -72.5), 2.4)  # pointy elbow
    limb(m, elbow, wrist, 3.0, 1.9)
    limb(m, (1.5, s * 3.5, -75), (10.5, s * 1.4, -133), 2.0, 1.5, 4)  # second forearm bone
    ball(m, wrist, 2.2, (1, 1.2, 1))
    palm = (wrist[0] + 2, wrist[1], wrist[2] - 7)
    ball(m, palm, 1, (5.2, 1.8, 6.5))

    for j, dx in enumerate([4.5, 1.5, -1.5, -4.5]):
        ln = [11, 9.5, 8] if j in (1, 2) else [9.5, 8.5, 7]
        spread = math.radians([9, 3, -3, -9][j])
        base = (palm[0] + dx, palm[1], palm[2] - 6)
        pts = [base]
        ang = 0.0
        p = base
        for L, curl in zip(ln, [10, 16, 22]):
            ang += math.radians(curl + random.uniform(-4, 4))
            dvec = (math.sin(spread), inward * math.sin(ang), -math.cos(ang))
            p = (p[0] + dvec[0] * L, p[1] + dvec[1] * L, p[2] + dvec[2] * L)
            pts.append(p)
        chain(m, pts, [1.25, 1.08, 0.92], knuckle=0.35)
        cone(m, p, (math.sin(spread), inward * math.sin(ang + 0.3), -math.cos(ang + 0.3)), 4.0, 0.8)  # nail
    tb = (palm[0] + 5, palm[1] + inward * 1.5, palm[2] + 1)
    t1 = (tb[0] + 4, tb[1] + inward * 2, tb[2] - 6)
    t2 = (t1[0] + 3, t1[1] + inward * 2.5, t1[2] - 6)
    chain(m, [tb, t1, t2], [1.45, 1.2], knuckle=0.3)
    cone(m, t2, (0.4, inward * 0.4, -0.8), 3.0, 0.75)  # TODO thumb still looks a bit off from the side
    wrap(m, 0.3, close=0.4, smoothing=3)
    lumps(m, 0.3, 0.2)
    return finish(m, 26000)


def build(which=None):
    parts = {
        "SM_Creature_Body": body,
        "SM_Creature_Head": head,
        "SM_Creature_Jaw": jaw,
        "SM_Creature_TeethUp": lambda: teeth(True),
        "SM_Creature_TeethLow": lambda: teeth(False),
        "SM_Creature_ArmL": lambda: arm(-1),
        "SM_Creature_ArmR": lambda: arm(1),
    }
    for name, fn in parts.items():
        if which and name not in which:
            continue
        save(fn(), name)


if __name__ == "__main__":
    build()
