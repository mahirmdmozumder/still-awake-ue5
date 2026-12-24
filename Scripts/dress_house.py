# puts the nasty stuff in the house: eyes in the walls, blood on floors + walls, guts.
# run after build_house.py (and build_gore.py / setup_surfaces.py so the meshes + materials exist)
# everything is tagged SA_Dress in the Dress/ folder. rerun = wipe own stuff + place again,
# build_house.py doesnt touch it (that one only clears SA_Gen)
#
# it gets worse the closer you get to the exit, kids room only has a couple
import math
import random
import unreal

T = 200.0
WALL_H = 270.0
# copy of the plan in build_house.py, keep them the same!!
PLAN = [
    "KKKKKKKK#####OO####OO###",
    "K......K#..............#",
    "K..P...K#..............O",
    "K......K#.......3......#",
    "K......K#..............O",
    "KKK.KKKK#F###.######.F##",
    "#......................#",
    "#......................#",
    "####.###F###.####F#.####",
    "W......W#.....#.....#..O",
    "W..1...W#..M..#..2..#..#",
    "W......W#.....#.....#..#",
    "W......W###.###.....#..#",
    "WWWW.WWW#.........###..#",
    "#......................#",
    "##########EE############",
]
H = len(PLAN)
W = len(PLAN[0])
SOLID = "#KW"  # eyes/blood only go on plain walls. not windows (O), portraits (F) or the door (E)

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eal = unreal.EditorAssetLibrary
G = "/Game/Gore/"
M = "/Game/Materials/"

random.seed(1666)
TRACE = getattr(unreal.TraceTypeQuery, "ECC_VISIBILITY", None) or unreal.TraceTypeQuery.TRACE_TYPE_QUERY1


def cell(x, y):
    if x < 0 or y < 0 or x >= W or y >= H:
        return "#"
    return PLAN[y][x]


def tag(a, folder, label=None):
    a.tags = ["SA_Dress"]
    a.set_folder_path("Dress/" + folder)
    if label:
        a.set_actor_label(label)
    return a


def world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


# ---- wall faces
# walls are whole 2m cells so every face sits on a cell edge.
# face = (centre x, centre y, normal x, normal y), normal points into the room
faces = []
for y in range(H):
    for x in range(W):
        if cell(x, y) in "#KWOFE":
            continue
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            if cell(x + dx, y + dy) in SOLID:
                faces.append((x * T + T / 2 + dx * T / 2, y * T + T / 2 + dy * T / 2, -dx, -dy))


def faces_in(x0, y0, x1, y1):
    return [f for f in faces if x0 - 1 <= f[0] <= x1 + 1 and y0 - 1 <= f[1] <= y1 + 1]


def hits_wall(px, py, z, nx, ny):
    # make sure the spot is actually bare wall (not behind the wardrobe or counter etc)
    a = unreal.Vector(px + nx * 60, py + ny * 60, z)
    b = unreal.Vector(px - nx * 10, py - ny * 10, z)
    h = unreal.SystemLibrary.line_trace_single(world(), a, b, TRACE, False, [],
                                               unreal.DrawDebugTrace.NONE, True)
    t = h.to_tuple()
    if not t[0]:
        return False
    actor = t[9]
    if actor and "Props" in str(actor.get_folder_path()):
        return False
    return abs(t[3] - 60) < 3


def wall_spot(zone, rad, zlo, zhi, tries=40):
    # random point on a bare wall in the zone, keeps 3*rad off the cell corners
    fs = faces_in(*zone)
    for _ in range(tries):
        fx, fy, nx, ny = random.choice(fs)
        u = random.uniform(-(T / 2 - 3 * rad), T / 2 - 3 * rad)
        px, py = fx + (-ny) * u, fy + nx * u
        z = random.uniform(zlo, zhi)
        if hits_wall(px, py, z, nx, ny):
            return px, py, z, nx, ny
    return None


# ---- spawning helpers
def mesh(name, mat, loc, yaw=0.0, pitch=0.0, roll=0.0, scale=1.0, folder="Organs", shadow=True):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
    c = a.static_mesh_component
    c.set_static_mesh(eal.load_asset(G + name))
    c.set_material(0, eal.load_asset(M + mat))
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    c.set_editor_property("can_ever_affect_navigation", False)
    c.set_cast_shadow(shadow)
    s = scale if isinstance(scale, (tuple, list)) else (scale, scale, scale)
    a.set_actor_scale3d(unreal.Vector(*s))
    return tag(a, folder, name.replace("SM_", "") )


def decal(mat, loc, rot, w, h, depth=40.0, folder="Blood"):
    # default decal box is 128x256x256 half size, so scale = full size / 2x that
    d = eas.spawn_actor_from_class(unreal.DecalActor, unreal.Vector(*loc), rot)
    d.decal.set_decal_material(eal.load_asset(M + mat))
    d.set_actor_scale3d(unreal.Vector(depth / 256.0, w / 512.0, h / 512.0))
    return tag(d, folder)


def floor_blood(mat, x, y, size, yaw=None, stretch=1.0, z=0.0):
    if yaw is None:
        yaw = random.uniform(0, 360)
    return decal(mat, (x, y, z), unreal.Rotator(roll=0, pitch=-90, yaw=yaw), size * stretch, size)


def wall_blood(mat, px, py, z, nx, ny, w, h, roll=90.0):
    # roll 90 stands the texture up (fingers point up for the handprints)
    yaw = math.degrees(math.atan2(-ny, -nx))
    return decal(mat, (px, py, z), unreal.Rotator(roll=roll, pitch=0, yaw=yaw), w, h, depth=24.0)


# ---- clear old
old = [a for a in eas.get_all_level_actors() if "SA_Dress" in [str(t) for t in a.tags]]
for a in old:
    eas.destroy_actor(a)
unreal.log("SA: removed %d old dressing actors" % len(old))

EYE = unreal.load_class(None, "/Script/StillAwake.SAWallEye")
if not EYE:
    raise RuntimeError("SAWallEye class missing, compile the C++ first")

# ---- eyes
# zone rect (x0, y0, x1, y1), how many, radius range
eye_zones = [
    ("Kids", (200, 200, 1400, 1000), 3, (3.5, 5.0)),
    ("Living", (1800, 200, 4600, 1000), 7, (4.0, 7.5)),
    ("Hall", (200, 1200, 4600, 1600), 14, (4.0, 8.0)),
    ("Kitchen", (200, 1800, 1400, 2600), 5, (4.0, 7.0)),
    ("ItsRoom", (1800, 1800, 2800, 2400), 9, (4.5, 9.0)),
    ("MusicRoom", (3000, 1800, 4000, 2800), 5, (4.0, 7.0)),
    ("EastRoom", (4200, 1800, 4600, 2800), 3, (4.0, 6.0)),
    ("Corridor", (1800, 2600, 3600, 2800), 6, (4.0, 8.0)),
    ("ExitHall", (200, 2800, 4600, 3000), 16, (4.0, 10.0)),
]
eyes = []


def room_for_eye(px, py, z, r):
    for (ex, ey, ez, er) in eyes:
        if math.sqrt((ex - px) ** 2 + (ey - py) ** 2 + (ez - z) ** 2) < (r + er) * 3.4:
            return False
    return True


def put_eye(spot, r, label):
    px, py, z, nx, ny = spot
    a = eas.spawn_actor_from_class(EYE, unreal.Vector(px, py, z), unreal.Rotator(roll=random.uniform(-25, 25), pitch=0, yaw=math.degrees(math.atan2(ny, nx))))
    a.set_actor_scale3d(unreal.Vector(r, r, r))
    eyes.append((px, py, z, r))
    return tag(a, "Eyes", label)


for name, zone, n, (rlo, rhi) in eye_zones:
    placed = 0
    for i in range(n * 6):
        if placed >= n:
            break
        r = random.uniform(rlo, rhi)
        if random.random() < 0.12:
            r *= 1.5  # the odd big one
        s = wall_spot(zone, r, 60 + r, 225 - r)
        if s and room_for_eye(s[0], s[1], s[2], r):
            put_eye(s, r, "WallEye_%s%d" % (name, placed))
            placed += 1
            # sometimes little ones grow round a big one
            if r > 6.5 and random.random() < 0.6:
                px, py, z, nx, ny = s
                for k in range(random.randint(2, 4)):
                    rr = random.uniform(2.5, 3.8)
                    ang = random.uniform(0, math.tau)
                    d = (r + rr) * 3.6
                    u, v = math.cos(ang) * d, math.sin(ang) * d
                    qx, qy, qz = px + (-ny) * u, py + nx * u, z + v
                    if qz < 40 or qz > 240 or not room_for_eye(qx, qy, qz, rr):
                        continue
                    if hits_wall(qx, qy, qz, nx, ny):
                        put_eye((qx, qy, qz, nx, ny), rr, "WallEye_%s%d_%d" % (name, placed, k))
    if placed < n:
        unreal.log_warning("SA: only fit %d/%d eyes in %s" % (placed, n, name))

# ---- floor blood
# something got dragged out of its room, down the corridor and to the front door
drag = [(2300, 2150), (2300, 2350), (2300, 2550), (2290, 2700), (2270, 2850), (2230, 2960), (2200, 3040)]
for i in range(len(drag) - 1):
    (ax, ay), (bx, by) = drag[i], drag[i + 1]
    yaw = math.degrees(math.atan2(by - ay, bx - ax))
    t = random.uniform(0.4, 0.6)
    floor_blood("MI_Blood_Smear", ax + (bx - ax) * t + random.uniform(-10, 10), ay + (by - ay) * t, random.uniform(75, 95), yaw + random.uniform(-8, 8), 2.3)
floor_blood("MI_Blood_Pool", 2300, 2120, 170)
floor_blood("MI_Blood_Pool", 2210, 2950, 210)  # right in front of the exit
floor_blood("MI_Blood_Pool", 2050, 1990, 120)  # under the guts in its room
floor_blood("MI_Blood_Pool", 2700, 2900, 110)  # + the pile by the exit

# hallway, a trail that just stops at the chair
x = 2700
while x > 1330:
    floor_blood("MI_Blood_Smear", x, 1400 + math.sin(x * 0.004) * 50, random.uniform(65, 85), 180 + random.uniform(-10, 10), 2.3)
    x -= random.uniform(190, 260)
floor_blood("MI_Blood_Pool", 1300, 1330, 130)

floor_blood("MI_Blood_Pool", 600, 2300, 110)  # kitchen, by the counter
floor_blood("MI_Blood_Pool", 4420, 1430, 140)  # east end of the hall
floor_blood("MI_Blood_Pool", 2650, 600, 120)  # living room
floor_blood("MI_Blood_Pool", 3500, 2500, 100)  # music box room
floor_blood("MI_Blood_Pool", 520, 380, 55)  # kids room, little one next to the bed

# crawling handprints toward the door
for i, (hx, hy) in enumerate([(2330, 2610), (2270, 2660), (2320, 2760), (2250, 2810), (2280, 2900)]):
    floor_blood("MI_Blood_Hand", hx, hy, 26, 90 + (15 if i % 2 else -15))

# random spatter everywhere, more of it lower down the map
for zone, n in [((300, 300, 1300, 900), 3), ((1900, 300, 4500, 900), 6), ((300, 1250, 4500, 1550), 12),
                ((300, 1900, 1300, 2500), 5), ((1900, 1900, 2700, 2300), 8), ((3100, 1900, 3900, 2700), 4),
                ((1900, 2650, 3500, 2750), 5), ((300, 2850, 4500, 2950), 14)]:
    for _ in range(n):
        floor_blood("MI_Blood_Spatter", random.uniform(zone[0], zone[2]), random.uniform(zone[1], zone[3]), random.uniform(40, 110))

# blood on the counter where the heart is
floor_blood("MI_Blood_Pool", 255, 2010, 60, z=92)
floor_blood("MI_Blood_Spatter", 255, 2300, 70, z=92)

# ---- wall blood
def wall_decals(zone, n, mat, size, zlo, zhi, roll=90.0):
    for _ in range(n):
        s = wall_spot(zone, size / 6, zlo, zhi)
        if s:
            px, py, z, nx, ny = s
            wall_blood(mat, px, py, z, nx, ny, size, size, roll + random.uniform(-25, 25))


wall_decals((200, 1200, 4600, 1600), 6, "MI_Blood_Hand", 24, 90, 150)
wall_decals((200, 2800, 4600, 3000), 10, "MI_Blood_Hand", 24, 70, 160)
wall_decals((1800, 1800, 2800, 2400), 4, "MI_Blood_Hand", 24, 100, 190)
wall_decals((200, 200, 1400, 1000), 1, "MI_Blood_Hand", 16, 60, 90)  # small hand. low down
wall_decals((200, 1200, 4600, 1600), 8, "MI_Blood_Spatter", 90, 70, 180)
wall_decals((1800, 1800, 2800, 2400), 6, "MI_Blood_Spatter", 110, 80, 200)
wall_decals((200, 2800, 4600, 3000), 8, "MI_Blood_Spatter", 100, 60, 190)
wall_decals((200, 1800, 1400, 2600), 3, "MI_Blood_Spatter", 80, 100, 180)
# hand dragged along the wall, sideways smear at hand height
wall_decals((200, 1200, 4600, 1600), 3, "MI_Blood_Smear", 110, 95, 125, roll=0.0)
wall_decals((200, 2800, 4600, 3000), 4, "MI_Blood_Smear", 110, 90, 130, roll=0.0)

# ---- organs
mesh("SM_Guts_Pile", "MI_Guts", (2050, 1990, 0), random.uniform(0, 360), scale=1.3)
mesh("SM_Guts_Pile", "MI_Guts", (2700, 2900, 0), random.uniform(0, 360))
mesh("SM_Guts_Pile", "MI_Guts", (4420, 1450, 0), random.uniform(0, 360), scale=0.9)
mesh("SM_Guts_Trail", "MI_Guts", (2300, 2380, 0), 90 + random.uniform(-10, 10))
mesh("SM_Guts_Trail", "MI_Guts", (2280, 2720, 0), 95)
mesh("SM_Guts_Trail", "MI_Guts", (2090, 2050, 0), 30)

mesh("SM_Heart", "MI_Flesh", (255, 2010, 92), 75, pitch=8, roll=80)  # on its side on the counter
mesh("SM_Meat_Chunk", "MI_FleshDark", (250, 2290, 92), 20)
mesh("SM_Meat_Chunk", "MI_Flesh", (262, 2470, 92), 130, scale=0.8)
mesh("SM_Meat_Chunk", "MI_Flesh", (340, 285, 60), 200, scale=0.7)  # on the bed. sweet dreams
mesh("SM_Meat_Chunk", "MI_FleshDark", (2380, 2180, 0), 0)
mesh("SM_Meat_Chunk", "MI_Flesh", (2240, 2990, 0), 300, scale=1.2)
mesh("SM_Meat_Chunk", "MI_FleshDark", (1310, 1345, 0), 45)
mesh("SM_Heart", "MI_FleshDark", (2150, 2930, 0), 200, roll=90, scale=0.9)

# loose eyeballs, ball + optic nerve. pupil is +X so yaw = where its staring
for (ex, ey, ez, yaw) in [(1275, 1238, 46.0, -90), (1350, 1420, 0, 130), (270, 2140, 92, 0), (285, 2190, 92, 25),
                          (2200, 2870, 0, -80), (2330, 2930, 0, 250), (3480, 2080, 96, 180), (650, 330, 0, -40)]:
    r = 1.35
    p = random.uniform(-10, 25)
    mesh("SM_WallEye_Ball", "M_SA_EyeBall", (ex, ey, ez + r), yaw, pitch=p, scale=r, folder="Eyeballs", shadow=False)
    mesh("SM_Nerve", "MI_Flesh", (ex, ey, ez + r), yaw, pitch=p, scale=r, folder="Eyeballs")

les.save_current_level()
unreal.log("SA: dressed the house, %d wall eyes" % len(eyes))
