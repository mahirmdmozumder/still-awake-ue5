# makes the base material, greybox material instances and imports the placeholder audio
# safe to run again, it only creates what's missing (audio gets re-imported)
import os
import unreal

PROJ = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
RAW = os.path.join(PROJ, "RawAudio")
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

LOOPS = {"Drone", "Presence", "Buzz", "Lullaby"}


def base_material():
    path = "/Game/Materials/M_SA_Base"
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    m = tools.create_asset("M_SA_Base", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    col = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, -100)
    col.set_editor_property("parameter_name", "Color")
    col.set_editor_property("default_value", unreal.LinearColor(0.5, 0.5, 0.5, 1))
    rough = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 150)
    rough.set_editor_property("parameter_name", "Roughness")
    rough.set_editor_property("default_value", 0.7)
    emi = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 350)
    emi.set_editor_property("parameter_name", "Emissive")
    emi.set_editor_property("default_value", unreal.LinearColor(0, 0, 0, 1))
    mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(emi, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_asset(path)
    return m


def mi(name, color, rough=0.75, emissive=(0, 0, 0)):
    path = "/Game/Materials/" + name
    if eal.does_asset_exist(path):
        m = eal.load_asset(path)
    else:
        m = tools.create_asset(name, "/Game/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    m.set_editor_property("parent", base_material())
    mel.set_material_instance_vector_parameter_value(m, "Color", unreal.LinearColor(color[0], color[1], color[2], 1))
    mel.set_material_instance_scalar_parameter_value(m, "Roughness", rough)
    mel.set_material_instance_vector_parameter_value(m, "Emissive", unreal.LinearColor(emissive[0], emissive[1], emissive[2], 1))
    eal.save_asset(path)


def greybox_materials():
    # albedos kept low/realistic, it's a dark old house
    mi("MI_Wallpaper", (0.075, 0.09, 0.065), 0.85)
    mi("MI_KidsWall", (0.3, 0.17, 0.19), 0.85)
    mi("MI_WoodWall", (0.06, 0.03, 0.017), 0.6)
    mi("MI_Floor", (0.09, 0.05, 0.028), 0.55)
    mi("MI_Ceiling", (0.11, 0.105, 0.1), 0.95)  # was 0.3, torch hotspot on it was blinding
    mi("MI_Trim", (0.05, 0.035, 0.025), 0.5)
    mi("MI_Furniture", (0.07, 0.04, 0.025), 0.5)
    mi("MI_Fabric", (0.12, 0.1, 0.09), 1.0)
    mi("MI_Canvas", (0.04, 0.033, 0.03), 0.9)
    mi("MI_Face", (0.35, 0.3, 0.25), 0.8)
    mi("MI_PortraitEye", (0.2, 0.0, 0.0), 0.3, (0.6, 0.02, 0.0))
    mi("MI_NightSky", (0.0, 0.0, 0.0), 1.0, (0.5, 0.7, 1.5))


def import_audio():
    tasks = []
    for f in sorted(os.listdir(RAW)):
        if not f.lower().endswith(".wav"):
            continue
        t = unreal.AssetImportTask()
        t.filename = os.path.join(RAW, f)
        t.destination_path = "/Game/Audio"
        t.destination_name = "S_" + os.path.splitext(f)[0]
        t.automated = True
        t.replace_existing = True
        t.save = True
        tasks.append(t)
    tools.import_asset_tasks(tasks)
    for f in os.listdir(RAW):
        name = os.path.splitext(f)[0]
        path = "/Game/Audio/S_" + name
        s = eal.load_asset(path)
        if s and name in LOOPS:
            s.set_editor_property("looping", True)
            eal.save_asset(path)
    unreal.log("SA: imported %d sounds" % len(tasks))


base_material()
greybox_materials()
import_audio()
unreal.log("SA: content setup done")
