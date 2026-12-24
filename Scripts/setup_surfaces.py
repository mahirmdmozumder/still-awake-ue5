# imports RawTextures (make_textures.py) + makes the surface, blood decal and eyeball materials.
# surface one is world aligned so the stretched cubes dont stretch the textures
# reparents the old greybox MIs to it so the level updates without a rebuild. run after setup_content
import os
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
RAW = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "RawTextures")
TEX = "/Game/Textures/"
MATS = "/Game/Materials/"
WAT = "/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture"
WAN = "/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal"


def import_textures():
    tasks = []
    for f in sorted(os.listdir(RAW)):
        if not f.endswith(".png"):
            continue
        t = unreal.AssetImportTask()
        t.filename = os.path.join(RAW, f)
        t.destination_path = TEX[:-1]
        t.automated = True
        t.replace_existing = True
        t.save = False
        tasks.append(t)
    at.import_asset_tasks(tasks)
    for f in sorted(os.listdir(RAW)):
        name = f[:-4]
        tex = eal.load_asset(TEX + name)
        if not tex:
            print("SA surfaces: import failed", name)
            continue
        if name.endswith("_N"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
        eal.save_asset(TEX + name, False)
    print("SA surfaces: imported %d textures" % len(tasks))


def fresh_material(name):
    path = MATS + name
    if eal.does_asset_exist(path):
        m = eal.load_asset(path)
        mel.delete_all_material_expressions(m)
        return m
    return at.create_asset(name, MATS[:-1], unreal.Material, unreal.MaterialFactoryNew())


def node(m, cls, x, y, **props):
    e = mel.create_material_expression(m, cls, x, y)
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def link(a, a_out, b, b_in):
    if not mel.connect_material_expressions(a, a_out, b, b_in):
        print("SA surfaces: couldn't connect", a.get_name(), a_out, "->", b.get_name(), b_in)


def func(m, path, x, y):
    e = node(m, unreal.MaterialExpressionMaterialFunctionCall, x, y)
    e.set_editor_property("material_function", unreal.load_asset(path))
    return e


def scalar(m, name, val, x, y):
    return node(m, unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=val)


def const(m, val, x, y):
    return node(m, unreal.MaterialExpressionConstant, x, y, r=val)


def op(m, cls, a, b, x, y, a_out="", b_out=""):
    e = node(m, cls, x, y)
    link(a, a_out, e, "A")
    link(b, b_out, e, "B")
    return e


def surface_material():
    m = fresh_material("M_SA_Surface")
    P = unreal.MaterialProperty
    tile = scalar(m, "TileCM", 150.0, -1400, 0)

    def projected(param, default, y, normal=False):
        t = node(m, unreal.MaterialExpressionTextureObjectParameter, -1400, y, parameter_name=param,
                 texture=eal.load_asset(TEX + default))
        if normal:
            t.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        f = func(m, WAN if normal else WAT, -1100, y)
        link(t, "", f, "TextureObject")
        link(tile, "", f, "TextureSize")
        return f

    base = projected("BaseTex", "T_Wallpaper_D", -300)
    nrm = projected("NormalTex", "T_Wallpaper_N", 300, True)
    rough = projected("RoughTex", "T_Wallpaper_R", 700)

    # big blotchy grime over everything so the tiling doesn't show
    gt = node(m, unreal.MaterialExpressionTextureObjectParameter, -1400, -700, parameter_name="GrimeTex",
              texture=eal.load_asset(TEX + "T_Grime"))
    gf = func(m, WAT, -1100, -700)
    link(gt, "", gf, "TextureObject")
    link(scalar(m, "GrimeCM", 900.0, -1400, -850), "", gf, "TextureSize")
    gmask = node(m, unreal.MaterialExpressionComponentMask, -800, -700, r=True, g=False, b=False, a=False)
    link(gf, "XYZ Texture", gmask, "")
    g2 = op(m, unreal.MaterialExpressionMultiply, gmask, const(m, 0.7, -800, -600), -650, -700)
    g3 = op(m, unreal.MaterialExpressionAdd, g2, const(m, 0.5, -650, -600), -500, -700)
    grime = node(m, unreal.MaterialExpressionLinearInterpolate, -350, -700)
    link(const(m, 1.0, -500, -800), "", grime, "A")
    link(g3, "", grime, "B")
    link(scalar(m, "GrimeAmt", 0.6, -500, -550), "", grime, "Alpha")

    # filthy along the bottom of the walls
    wp = node(m, unreal.MaterialExpressionWorldPosition, -1100, -1100)
    wz = node(m, unreal.MaterialExpressionComponentMask, -900, -1100, r=False, g=False, b=True, a=False)
    link(wp, "", wz, "")
    zz = op(m, unreal.MaterialExpressionDivide, wz, const(m, 45.0, -900, -1000), -750, -1100)
    zs = node(m, unreal.MaterialExpressionSaturate, -600, -1100)
    link(zz, "", zs, "")
    dirt = node(m, unreal.MaterialExpressionLinearInterpolate, -450, -1100)
    link(const(m, 0.4, -600, -1200), "", dirt, "A")
    link(const(m, 1.0, -600, -1000), "", dirt, "B")
    link(zs, "", dirt, "Alpha")
    dirt2 = node(m, unreal.MaterialExpressionLinearInterpolate, -300, -1100)
    link(const(m, 1.0, -450, -1200), "", dirt2, "A")
    link(dirt, "", dirt2, "B")
    link(scalar(m, "BaseboardDirt", 1.0, -450, -950), "", dirt2, "Alpha")

    tint = node(m, unreal.MaterialExpressionVectorParameter, -700, -150, parameter_name="Tint",
                default_value=unreal.LinearColor(1, 1, 1, 1))
    c1 = op(m, unreal.MaterialExpressionMultiply, base, tint, -500, -300, a_out="XYZ Texture")
    c2 = op(m, unreal.MaterialExpressionMultiply, c1, grime, -300, -300)
    c3 = op(m, unreal.MaterialExpressionMultiply, c2, dirt2, -150, -300)
    mel.connect_material_property(c3, "", P.MP_BASE_COLOR)

    rmask = node(m, unreal.MaterialExpressionComponentMask, -800, 700, r=True, g=False, b=False, a=False)
    link(rough, "XYZ Texture", rmask, "")
    r2 = op(m, unreal.MaterialExpressionMultiply, rmask, scalar(m, "RoughScale", 1.0, -800, 850), -500, 700)
    mel.connect_material_property(r2, "", P.MP_ROUGHNESS)
    mel.connect_material_property(nrm, "XYZ Texture", P.MP_NORMAL)
    mel.recompile_material(m)
    eal.save_asset(MATS + "M_SA_Surface", False)
    return m


def blood_material():
    m = fresh_material("M_SA_Blood")
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    P = unreal.MaterialProperty
    t = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0, parameter_name="Mask",
             texture=eal.load_asset(TEX + "T_Blood_Pool"))
    tint = node(m, unreal.MaterialExpressionVectorParameter, -700, -250, parameter_name="Tint",
                default_value=unreal.LinearColor(1, 1, 1, 1))
    c = op(m, unreal.MaterialExpressionMultiply, t, tint, -400, -100, a_out="RGB")
    mel.connect_material_property(c, "", P.MP_BASE_COLOR)
    a = op(m, unreal.MaterialExpressionMultiply, t, scalar(m, "Opacity", 1.0, -700, 300), -400, 150, a_out="A")
    mel.connect_material_property(a, "", P.MP_OPACITY)
    # thick = still wet and shiny, thin edges = dried and dull
    r = node(m, unreal.MaterialExpressionLinearInterpolate, -300, 350)
    link(const(m, 0.6, -500, 300), "", r, "A")
    link(const(m, 0.1, -500, 400), "", r, "B")
    link(t, "A", r, "Alpha")
    mel.connect_material_property(r, "", P.MP_ROUGHNESS)
    mel.recompile_material(m)
    eal.save_asset(MATS + "M_SA_Blood", False)
    # tint pulls it way down, at 1.0 it looked like red paint under the torch
    for nm, k in [("Pool", 0.38), ("Smear", 0.42), ("Spatter", 0.5), ("Hand", 0.5)]:
        mi = make_mi("MI_Blood_" + nm, m)
        mel.set_material_instance_texture_parameter_value(mi, "Mask", eal.load_asset(TEX + "T_Blood_" + nm))
        mel.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(k, k * 0.75, k * 0.75, 1))
        eal.save_asset(MATS + "MI_Blood_" + nm, False)


def eye_material():
    m = fresh_material("M_SA_EyeBall")
    P = unreal.MaterialProperty
    t = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0, parameter_name="EyeTex",
             texture=eal.load_asset(TEX + "T_EyeBall"))
    mel.connect_material_property(t, "RGB", P.MP_BASE_COLOR)
    mel.connect_material_property(const(m, 0.06, -300, 200), "", P.MP_ROUGHNESS)
    mel.connect_material_property(const(m, 0.9, -300, 300), "", P.MP_SPECULAR)
    # little bit of glow so you can find them in the dark. C++ pushes it up when the torch hits
    e = op(m, unreal.MaterialExpressionMultiply, t, scalar(m, "Glow", 0.02, -600, 300), -300, 400, a_out="RGB")
    mel.connect_material_property(e, "", P.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_asset(MATS + "M_SA_EyeBall", False)


def make_mi(name, parent):
    path = MATS + name
    if eal.does_asset_exist(path):
        mi = eal.load_asset(path)
    else:
        mi = at.create_asset(name, MATS[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent)
    return mi


def hook_up(surface):
    # name: (texture set, tile cm, tint, grime, baseboard dirt, rough scale)
    sets = {
        "MI_Wallpaper": ("Wallpaper", 150, 0.85, 0.6, 1.0, 1.0),
        "MI_KidsWall": ("KidsWall", 160, 0.75, 0.6, 1.0, 1.0),
        "MI_WoodWall": ("WoodWall", 220, 0.9, 0.5, 1.0, 1.0),
        "MI_Floor": ("Floor", 240, 0.55, 0.9, 0.0, 1.25),  # was way too orange + shiny at 0.9
        "MI_Ceiling": ("Ceiling", 300, 0.3, 0.6, 0.0, 1.0),  # kept dark, the torch hotspot on it was blinding
    }
    for mi_name, (tex, tile, tint, grime, dirt, rough) in sets.items():
        mi = make_mi(mi_name, surface)
        for p, suffix in (("BaseTex", "_D"), ("NormalTex", "_N"), ("RoughTex", "_R")):
            mel.set_material_instance_texture_parameter_value(mi, p, eal.load_asset(TEX + "T_" + tex + suffix))
        mel.set_material_instance_scalar_parameter_value(mi, "TileCM", tile)
        mel.set_material_instance_scalar_parameter_value(mi, "GrimeAmt", grime)
        mel.set_material_instance_scalar_parameter_value(mi, "BaseboardDirt", dirt)
        mel.set_material_instance_scalar_parameter_value(mi, "RoughScale", rough)
        mel.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(tint, tint, tint, 1))
        eal.save_asset(MATS + mi_name, False)
    print("SA surfaces: hooked up", ", ".join(sets))


def gore_mis():
    base = eal.load_asset(MATS + "M_SA_Base")
    for name, c, r in [("MI_Flesh", (0.075, 0.014, 0.013), 0.34),
                       ("MI_Guts", (0.1, 0.024, 0.021), 0.17),
                       ("MI_FleshDark", (0.035, 0.009, 0.009), 0.38)]:
        mi = make_mi(name, base)
        mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(*c, 1))
        mel.set_material_instance_scalar_parameter_value(mi, "Roughness", r)
        eal.save_asset(MATS + name, False)


def run():
    import_textures()
    hook_up(surface_material())
    blood_material()
    eye_material()
    gore_mis()
    print("SA surfaces: done")


if __name__ == "__main__":
    run()
