# guts + the wall eye bits -> /Game/Gore. same voxel wrap thing as build_creature
# eye parts are radius 1 (pupil on +X), SAWallEye scales the actor to the size in cm
import math
import random
import unreal
import build_creature as bc

P = unreal.GeometryScript_Primitives
BOOL = unreal.GeometryScript_MeshBooleans
XFM = unreal.GeometryScript_MeshTransforms
NRM = unreal.GeometryScript_Normals
bc.FOLDER = "/Game/Gore/"
random.seed(66)


def tube(m, pts, r, bulge=0.0):
    for i in range(len(pts) - 1):
        rr = r * (1 + bulge * math.sin(i * 1.7) * random.uniform(0.3, 1))
        bc.capsule(m, pts[i], pts[i + 1], rr)


def wander(start, steps, step, turn, zlo, zhi, heading=None):
    # random walk on the floor that keeps curling, for intestines
    x, y, z = start
    h = heading if heading is not None else random.uniform(0, math.pi * 2)
    dh = 0.0
    pts = [(x, y, z)]
    for _ in range(steps):
        dh = dh * 0.85 + random.uniform(-turn, turn)
        h += dh
        x += math.cos(h) * step
        y += math.sin(h) * step
        z = min(zhi, max(zlo, z + random.uniform(-1.2, 1.2)))
        pts.append((x, y, z))
    return pts


def guts_pile():
    m = unreal.DynamicMesh()
    for k in range(3):
        tube(m, wander((random.uniform(-6, 6), random.uniform(-6, 6), 3 + k * 2.5), 45, 4.2, 0.55, 2.4, 3 + k * 3.5), 2.5, 0.25)
    bc.ball(m, (0, 0, 2), 1, (14, 11, 2.5))  # wet mess under it
    bc.wrap(m, 0.4, close=0.6, smoothing=3)
    bc.lumps(m, 0.35, 0.25)
    return bc.finish(m, 30000)


def guts_trail():
    m = unreal.DynamicMesh()
    pts = wander((0, 0, 2.4), 60, 4.0, 0.25, 2.2, 3.2, heading=0.0)
    tube(m, pts, 2.3, 0.2)
    bc.wrap(m, 0.4, close=0.5, smoothing=3)
    bc.lumps(m, 0.3, 0.25)
    return bc.finish(m, 20000)


def heart():
    m = unreal.DynamicMesh()
    bc.ball(m, (0, 0, 6), 1, (5.5, 4.8, 7), unreal.Rotator(roll=0, pitch=18, yaw=0))
    bc.ball(m, (1.5, 2.5, 8), 1, (4, 3.5, 4.5))
    bc.ball(m, (0, -1, 1.5), 1, (3, 3, 3))  # tip
    for a, b, r in [((0, 1, 11), (1, 2.5, 17), 1.6), ((1, 2.5, 17), (4, 3, 18.5), 1.5),
                    ((-1, -1, 11), (-2, -2, 16), 1.3), ((1, -2, 11), (3, -4, 14), 1.1)]:
        bc.capsule(m, a, b, r)  # torn off vessels
    bc.wrap(m, 0.2, close=0.4, smoothing=4)
    bc.lumps(m, 0.25, 0.35)
    return bc.finish(m, 16000)


def meat_chunk():
    m = unreal.DynamicMesh()
    for _ in range(7):
        bc.ball(m, (random.uniform(-6, 6), random.uniform(-4, 4), 2.5), 1,
                (random.uniform(3, 6), random.uniform(2.5, 4.5), random.uniform(1.5, 3)))
    bc.wrap(m, 0.25, close=0.5, smoothing=3)
    bc.lumps(m, 0.6, 0.3)
    return bc.finish(m, 10000)


def nerve():
    # optic nerve tail for loose eyeballs on the floor, eye radius 1
    m = unreal.DynamicMesh()
    tube(m, [(-0.8, 0, 0), (-1.8, 0.3, -0.2), (-2.8, 0.1, -0.5), (-3.6, -0.4, -0.6)], 0.28)
    bc.wrap(m, 0.04, close=0.05, smoothing=2)
    bc.lumps(m, 0.03, 2.0)
    return bc.finish(m, 3000)


# ---- wall eye (unit radius)
def eye_ball():
    m = unreal.DynamicMesh()
    # lat-long sphere, poles on Z. rotate so the v=0 pole (pupil in T_EyeBall) looks down +X
    P.append_sphere_lat_long(m, bc.PO, unreal.Transform(), 1.0, 24, 32, bc.CENTER)
    XFM.transform_mesh(m, unreal.Transform(unreal.Vector(0, 0, 0), unreal.Rotator(roll=0, pitch=EYE_PITCH, yaw=0), unreal.Vector(1, 1, 1)))
    NRM.recompute_normals(m, unreal.GeometryScriptCalculateNormalsOptions())
    return m


EYE_PITCH = -90.0  # was 90, pupil ended up facing into the wall lol


def lid(upper):
    m = unreal.DynamicMesh()
    P.append_sphere_lat_long(m, bc.PO, unreal.Transform(), 1.12, 20, 28, bc.CENTER)
    o = unreal.GeometryScriptMeshPlaneCutOptions()
    o.fill_holes = True
    o.flip_cut_side = True
    # keep the front half, then the top (or bottom) quarter of that
    BOOL.apply_mesh_plane_cut(m, unreal.Transform(unreal.Vector(0, 0, 0), unreal.Rotator(roll=0, pitch=-90, yaw=0), unreal.Vector(1, 1, 1)), o)
    BOOL.apply_mesh_plane_cut(m, unreal.Transform(unreal.Vector(0, 0, 0), unreal.Rotator(roll=0, pitch=0 if upper else 180, yaw=0), unreal.Vector(1, 1, 1)), o)
    bc.lumps(m, 0.02, 3.0)
    NRM.recompute_normals(m, unreal.GeometryScriptCalculateNormalsOptions())
    return m


def socket():
    # lumpy wet ring the eye sits in, plus veins crawling out over the wall (wall plane is x=0)
    m = unreal.DynamicMesh()
    P.append_torus(m, bc.PO, unreal.Transform(unreal.Vector(0.05, 0, 0), unreal.Rotator(roll=0, pitch=90, yaw=0), unreal.Vector(1, 1, 1)),
                   unreal.GeometryScriptRevolveOptions(), 1.18, 0.34, 24, 10, bc.CENTER)
    bc.ball(m, (-0.25, 0, 0), 1, (0.45, 1.9, 1.7))  # swollen bit of wall around it
    for k in range(8):
        a = k / 8.0 * math.pi * 2 + random.uniform(-0.3, 0.3)
        r = 1.4
        y, z = math.cos(a) * r, math.sin(a) * r
        pts = [(0.02, y, z)]
        h = a
        rad = 0.09
        for i in range(random.randint(10, 18)):
            h += random.uniform(-0.45, 0.45)
            y += math.cos(h) * 0.35
            z += math.sin(h) * 0.35
            pts.append((0.0, y, z))
        for i in range(len(pts) - 1):
            bc.capsule(m, pts[i], pts[i + 1], max(0.045, rad * (1 - i / len(pts))))
    bc.wrap(m, 0.035, close=0.05, smoothing=2)
    bc.lumps(m, 0.04, 2.5)
    return bc.finish(m, 24000)


def build(which=None):
    parts = {
        "SM_Guts_Pile": guts_pile,
        "SM_Guts_Trail": guts_trail,
        "SM_Heart": heart,
        "SM_Meat_Chunk": meat_chunk,
        "SM_Nerve": nerve,
        "SM_WallEye_Ball": eye_ball,
        "SM_WallEye_LidUp": lambda: lid(True),
        "SM_WallEye_LidLow": lambda: lid(False),
        "SM_WallEye_Socket": socket,
    }
    for name, fn in parts.items():
        if which and name not in which:
            continue
        bc.save(fn(), name)


if __name__ == "__main__":
    build()
