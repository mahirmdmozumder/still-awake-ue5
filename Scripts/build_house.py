# builds the greybox house from the same floor plan as the original game.
# everything it spawns is tagged SA_Gen and lives in the Greybox/ outliner folder,
# so running it again only replaces its own stuff (your own art stays)
import math
import unreal

MAP_PATH = "/Game/Maps/House"
T = 200.0  # one tile = 2m
WALL_H = 270.0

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
WALLS = set("#KWOFE")

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary
CUBE = eal.load_asset("/Engine/BasicShapes/Cube")
SPHERE = eal.load_asset("/Engine/BasicShapes/Sphere")
PLANE = eal.load_asset("/Engine/BasicShapes/Plane")


def mat(name):
    return eal.load_asset("/Game/Materials/" + name)


MATS = {"#": mat("MI_Wallpaper"), "K": mat("MI_KidsWall"), "W": mat("MI_WoodWall"), "O": mat("MI_Wallpaper"), "F": mat("MI_Wallpaper")}


def tag(a, folder):
    a.tags = ["SA_Gen"]
    a.set_folder_path("Greybox/" + folder)
    return a


def box(x0, y0, z0, x1, y1, z1, material, folder, label=None, shadow=True):
    # axis aligned box from min/max corners in cm
    a = eas.spawn_actor_from_object(CUBE, unreal.Vector((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    a.set_actor_scale3d(unreal.Vector((x1 - x0) / 100.0, (y1 - y0) / 100.0, (z1 - z0) / 100.0))
    c = a.static_mesh_component
    c.set_material(0, material)
    c.set_cast_shadow(shadow)
    if label:
        a.set_actor_label(label)
    return tag(a, folder)


def cell(x, y):
    if x < 0 or y < 0 or x >= W or y >= H:
        return "#"
    return PLAN[y][x]


def is_floor(x, y):
    return cell(x, y) not in WALLS


# ---- start
if eal.does_asset_exist(MAP_PATH):
    les.load_level(MAP_PATH)
    old = [a for a in eas.get_all_level_actors() if "SA_Gen" in [str(t) for t in a.tags]]
    for a in old:
        eas.destroy_actor(a)
    unreal.log("SA: removed %d old greybox actors" % len(old))
else:
    les.new_level(MAP_PATH)

# floor + ceiling
box(0, 0, -20, W * T, H * T, 0, mat("MI_Floor"), "Shell", "Floor")
box(0, 0, WALL_H, W * T, H * T, WALL_H + 20, mat("MI_Ceiling"), "Shell", "Ceiling")

# walls. merge runs of the same type along each row so its not 300 cubes
for y in range(H):
    x = 0
    while x < W:
        c = PLAN[y][x]
        if c in "#KWF":  # plain wall types (F gets a portrait on top later)
            kind = "#" if c == "F" else c
            x1 = x
            while x1 + 1 < W and (PLAN[y][x1 + 1] == c or (PLAN[y][x1 + 1] in "#F" and kind == "#")):
                x1 += 1
            box(x * T, y * T, 0, (x1 + 1) * T, (y + 1) * T, WALL_H, MATS[kind], "Walls")
            x = x1 + 1
        else:
            x += 1

# windows: thin frame on the inside face, the rest of the tile is an open recess to the "outside"
moon_backdrops = 0
for y in range(H):
    for x in range(W):
        if PLAN[y][x] != "O":
            continue
        # which way is inside
        for dx, dy in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            if is_floor(x + dx, y + dy):
                break
        x0, y0, x1, y1 = x * T, y * T, (x + 1) * T, (y + 1) * T
        trim = mat("MI_Trim")
        th = 22.0  # frame thickness
        if dy != 0:  # window in a horizontal wall
            fy0, fy1 = (y1 - th, y1) if dy > 0 else (y0, y0 + th)
            sky_y = y0 if dy > 0 else y1
            box(x0, fy0, 0, x1, fy1, 95, trim, "Windows")
            box(x0, fy0, 215, x1, fy1, WALL_H, trim, "Windows")
            box(x0, fy0, 95, x0 + 18, fy1, 215, trim, "Windows")
            box(x1 - 18, fy0, 95, x1, fy1, 215, trim, "Windows")
            box((x0 + x1) / 2 - 3, fy0 + 6, 95, (x0 + x1) / 2 + 3, fy1 - 6, 215, trim, "Windows")
            box(x0, fy0 + 6, 152, x1, fy1 - 6, 158, trim, "Windows")
            # night sky backdrop at the outer edge (no shadow so the moon gets through)
            box(x0, sky_y - 2 if dy > 0 else sky_y, 0, x1, sky_y if dy > 0 else sky_y + 2, WALL_H, mat("MI_NightSky"), "Windows", shadow=False)
        else:
            fx0, fx1 = (x1 - th, x1) if dx > 0 else (x0, x0 + th)
            sky_x = x0 if dx > 0 else x1
            box(fx0, y0, 0, fx1, y1, 95, trim, "Windows")
            box(fx0, y0, 215, fx1, y1, WALL_H, trim, "Windows")
            box(fx0, y0, 95, fx1, y0 + 18, 215, trim, "Windows")
            box(fx0, y1 - 18, 95, fx1, y1, 215, trim, "Windows")
            box(fx0 + 6, (y0 + y1) / 2 - 3, 95, fx1 - 6, (y0 + y1) / 2 + 3, 215, trim, "Windows")
            box(fx0 + 6, y0, 152, fx1 - 6, y1, 158, trim, "Windows")
            box(sky_x - 2 if dx > 0 else sky_x, y0, 0, sky_x if dx > 0 else sky_x + 2, y1, WALL_H, mat("MI_NightSky"), "Windows", shadow=False)
        moon_backdrops += 1

# portraits on the hallway side of the F walls
for y in range(H):
    for x in range(W):
        if PLAN[y][x] != "F":
            continue
        s = 1 if y + 1 in (6, 7) else -1  # which side is the hallway
        face_y = (y + 1) * T if s > 0 else y * T
        cx = x * T + T / 2
        # frame, canvas, a pale face, two eyes that catch the light
        box(cx - 45, min(face_y, face_y + s * 6), 95, cx + 45, max(face_y, face_y + s * 6), 205, mat("MI_Trim"), "Portraits")
        box(cx - 37, min(face_y + s * 6, face_y + s * 8), 103, cx + 37, max(face_y + s * 6, face_y + s * 8), 197, mat("MI_Canvas"), "Portraits")
        fy = face_y + s * 9
        f = eas.spawn_actor_from_object(SPHERE, unreal.Vector(cx, fy, 165))
        f.set_actor_scale3d(unreal.Vector(0.22, 0.02, 0.3))
        f.static_mesh_component.set_material(0, mat("MI_Face"))
        tag(f, "Portraits")
        for ex in (-6, 6):
            e = eas.spawn_actor_from_object(SPHERE, unreal.Vector(cx + ex, fy + s * 1.2, 172))
            e.set_actor_scale3d(unreal.Vector(0.022, 0.01, 0.016))
            e.static_mesh_component.set_material(0, mat("MI_PortraitEye"))
            e.static_mesh_component.set_cast_shadow(False)
            tag(e, "Portraits")

# header above the front door (door is 250 tall, wall 270)
door_tiles = [(x, y) for y in range(H) for x in range(W) if PLAN[y][x] == "E"]
dx0 = min(t[0] for t in door_tiles) * T
dx1 = (max(t[0] for t in door_tiles) + 1) * T
dy0 = door_tiles[0][1] * T
box(dx0, dy0, 250, dx1, dy0 + T, WALL_H, MATS["#"], "Walls", "DoorHeader")
# side jambs so the door sits in a frame
box(dx0, dy0, 0, dx0 + 8, dy0 + T, 250, mat("MI_Trim"), "Walls")
box(dx1 - 8, dy0, 0, dx1, dy0 + T, 250, mat("MI_Trim"), "Walls")

door = eas.spawn_actor_from_class(unreal.load_class(None, "/Script/StillAwake.SAFrontDoor"), unreal.Vector((dx0 + dx1) / 2, dy0 + T / 2, 0))
door.set_editor_property("width", dx1 - dx0 - 16)
tag(door, "Gameplay").set_actor_label("FrontDoor")

# ---- furniture (placeholder blocks, mostly for scale)
F = mat("MI_Furniture")
FAB = mat("MI_Fabric")
items = {}
for y in range(H):
    for x in range(W):
        c = PLAN[y][x]
        if c in "123":
            items[int(c) - 1] = (x * T + T / 2, y * T + T / 2)
        if c == "P":
            start = (x * T + T / 2, y * T + T / 2)
        if c == "M":
            mon = (x * T + T / 2, y * T + T / 2)

# kids room: bed against the left wall, wardrobe
box(220, 230, 0, 420, 330, 45, F, "Props", "Bed")
box(225, 235, 45, 415, 325, 60, FAB, "Props", "Mattress")
box(200, 230, 0, 215, 330, 95, F, "Props", "Headboard")
box(1180, 220, 0, 1390, 290, 210, F, "Props", "Wardrobe")
# hallway: a chair facing the wall. nobody put it there
box(1240, 1210, 0, 1290, 1260, 46, F, "Props", "ChairSeat")
box(1240, 1260, 0, 1290, 1266, 100, F, "Props", "ChairBack")
# kitchen counter along the west wall
box(220, 1830, 0, 290, 2580, 92, F, "Props", "Counter")
# living room sofa + low table
box(1900, 260, 0, 2400, 350, 45, FAB, "Props", "Sofa")
box(1900, 220, 0, 2400, 260, 90, FAB, "Props", "SofaBack")

# little tables under the three items, item sits on top
table_h = [78, 96, 70]
table_size = [(140, 90), (100, 50), (60, 60)]
for i in range(3):
    ix, iy = items[i]
    w, d = table_size[i]
    box(ix - w / 2, iy - d / 2, 0, ix + w / 2, iy + d / 2, table_h[i], F, "Props", "ItemTable%d" % i)
    p = eas.spawn_actor_from_class(unreal.load_class(None, "/Script/StillAwake.SAPickup"), unreal.Vector(ix, iy, table_h[i]), unreal.Rotator(roll=0, pitch=0, yaw=(90 if i == 2 else -90)))
    p.set_editor_property("item_index", i)
    tag(p, "Gameplay").set_actor_label(["Item_Bear", "Item_MusicBox", "Item_Photo"][i])

# ---- gameplay actors
ps = eas.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(start[0], start[1], 100), unreal.Rotator(roll=0, pitch=0, yaw=90))
tag(ps, "Gameplay").set_actor_label("PlayerStart")
st = eas.spawn_actor_from_class(unreal.load_class(None, "/Script/StillAwake.SAStalker"), unreal.Vector(mon[0], mon[1], 130), unreal.Rotator(roll=0, pitch=0, yaw=-90))
tag(st, "Gameplay").set_actor_label("Stalker")

# spawn_actor_from_object goes through the actor factory, which gives the volume its box brush
nav = eas.spawn_actor_from_object(unreal.NavMeshBoundsVolume.static_class(), unreal.Vector(W * T / 2, H * T / 2, 120))
nav.set_actor_scale3d(unreal.Vector(W * T / 200 + 1, H * T / 200 + 1, 2.5))
tag(nav, "Gameplay").set_actor_label("NavBounds")

# ---- lighting
# one low moon, comes in from the north-east so it gets through both sets of windows
moon = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(W * T / 2, H * T / 2, 800), unreal.Rotator(roll=0, pitch=-24, yaw=135))
def setp(obj, name, value):
    # property names move around between engine versions, dont die over one
    try:
        obj.set_editor_property(name, value)
    except Exception as e:
        unreal.log_warning("SA: couldnt set %s: %s" % (name, e))


mc = moon.light_component
mc.set_intensity(25.0)  # 2.5 was invisible next to the flashlight
mc.set_light_color(unreal.LinearColor(0.55, 0.66, 1.0, 1))
setp(mc, "volumetric_scattering_intensity", 2.0)
setp(mc, "atmosphere_sun_light", False)
setp(mc, "light_source_angle", 0.5)
tag(moon, "Lighting").set_actor_label("Moon")

fog = eas.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
fc = fog.component
setp(fc, "fog_density", 0.045)
setp(fc, "fog_height_falloff", 0.2)
setp(fc, "fog_inscattering_luminance", unreal.LinearColor(0.0, 0.0, 0.0, 1))
setp(fc, "enable_volumetric_fog", True)
setp(fc, "volumetric_fog_scattering_distribution", 0.7)
setp(fc, "volumetric_fog_extinction_scale", 1.5)
setp(fc, "volumetric_fog_albedo", unreal.Color(r=200, g=200, b=200, a=255))
tag(fog, "Lighting").set_actor_label("DustFog")

ppv = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
setp(ppv, "unbound", True)
s = ppv.settings
setp(s, "override_auto_exposure_method", True)
setp(s, "auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
setp(s, "override_auto_exposure_apply_physical_camera_exposure", True)
setp(s, "auto_exposure_apply_physical_camera_exposure", False)
setp(s, "override_auto_exposure_bias", True)
setp(s, "auto_exposure_bias", 0.0)
setp(s, "override_bloom_intensity", True)
setp(s, "bloom_intensity", 0.4)
ppv.settings = s
tag(ppv, "Lighting").set_actor_label("PostProcess")

les.save_current_level()
unreal.log("SA: house built, %d windows" % moon_backdrops)
