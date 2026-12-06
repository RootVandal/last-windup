import glob
import os

import unreal

PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
RAW = os.path.join(PROJECT, "RawAssets")
tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty


def log(msg):
    unreal.log("[LW] " + str(msg))


def import_files(pattern, dest):
    tasks = []
    for path in sorted(glob.glob(os.path.join(RAW, pattern))):
        task = unreal.AssetImportTask()
        task.filename = path
        task.destination_path = dest
        task.automated = True
        task.replace_existing = True
        task.save = True
        tasks.append(task)
    tools.import_asset_tasks(tasks)
    log("imported %d files into %s" % (len(tasks), dest))


def fresh_material(name):
    path = "/Game/Mat/" + name
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    return tools.create_asset(name, "/Game/Mat", unreal.Material, unreal.MaterialFactoryNew())


def node(mat, cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


def link(a, out, b, inp):
    if not mel.connect_material_expressions(a, out, b, inp):
        unreal.log_error("[LW] link failed: %s.%s -> %s.%s" % (a.get_name(), out, b.get_name(), inp))


def to_prop(a, out, prop):
    if not mel.connect_material_property(a, out, prop):
        unreal.log_error("[LW] property link failed: %s.%s -> %s" % (a.get_name(), out, prop))


def scalar(mat, name, default, x, y):
    n = node(mat, unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", default)
    return n


def vector(mat, name, default, x, y):
    n = node(mat, unreal.MaterialExpressionVectorParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", unreal.LinearColor(*default))
    return n


def mask(mat, src, channels, x, y):
    n = node(mat, unreal.MaterialExpressionComponentMask, x, y)
    for ch in "rgba":
        n.set_editor_property(ch, ch in channels)
    link(src, "", n, "")
    return n


def binary(mat, cls, a, a_out, b, b_out, x, y):
    n = node(mat, cls, x, y)
    link(a, a_out, n, "A")
    link(b, b_out, n, "B")
    return n


def make_stage_material():
    mat = fresh_material("M_Stage")
    grain = unreal.load_asset("/Game/Tex/T_Grain")

    color = vector(mat, "Color", (0.5, 0.5, 0.5, 1.0), -400, -200)
    rough = scalar(mat, "Rough", 0.6, -400, 200)
    metal = scalar(mat, "Metal", 0.0, -400, 300)
    glow = scalar(mat, "Glow", 0.0, -400, 400)
    amount = scalar(mat, "Grain", 0.0, -400, 0)
    scale = scalar(mat, "GrainScale", 0.004, -1500, -300)

    pos = node(mat, unreal.MaterialExpressionWorldPosition, -1700, -100)
    nrm = node(mat, unreal.MaterialExpressionVertexNormalWS, -1700, 300)
    absn = node(mat, unreal.MaterialExpressionAbs, -1500, 300)
    link(nrm, "", absn, "")
    weights = binary(mat, unreal.MaterialExpressionMultiply, absn, "", absn, "", -1350, 300)

    total = None
    for i, (plane, axis) in enumerate((("rg", "b"), ("rb", "g"), ("gb", "r"))):
        uv = mask(mat, pos, plane, -1500, -100 + i * 120)
        uv_scaled = binary(mat, unreal.MaterialExpressionMultiply, uv, "", scale, "", -1350, -100 + i * 120)
        sample = node(mat, unreal.MaterialExpressionTextureSample, -1150, -100 + i * 120)
        sample.set_editor_property("texture", grain)
        link(uv_scaled, "", sample, "UVs")
        weight = mask(mat, weights, axis, -1150, 320 + i * 60)
        term = binary(mat, unreal.MaterialExpressionMultiply, sample, "R", weight, "", -950, -100 + i * 120)
        total = term if total is None else binary(mat, unreal.MaterialExpressionAdd, total, "", term, "", -800, i * 120)

    one = node(mat, unreal.MaterialExpressionConstant, -800, -300)
    one.set_editor_property("r", 1.0)
    shade = node(mat, unreal.MaterialExpressionLinearInterpolate, -650, -100)
    link(one, "", shade, "A")
    link(total, "", shade, "B")
    link(amount, "", shade, "Alpha")

    base = binary(mat, unreal.MaterialExpressionMultiply, color, "", shade, "", -200, -200)
    to_prop(base, "", MP.MP_BASE_COLOR)
    streaks = node(mat, unreal.MaterialExpressionLinearInterpolate, -650, 150)
    link(one, "", streaks, "A")
    link(total, "", streaks, "B")
    link(amount, "", streaks, "Alpha")
    worn = binary(mat, unreal.MaterialExpressionDivide, rough, "", streaks, "", -200, 150)
    to_prop(worn, "", MP.MP_ROUGHNESS)
    to_prop(metal, "", MP.MP_METALLIC)
    emissive = binary(mat, unreal.MaterialExpressionMultiply, color, "", glow, "", -200, 400)
    to_prop(emissive, "", MP.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log("M_Stage built")


def make_paint_material():
    mat = fresh_material("M_Paint")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)

    tex = node(mat, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0)
    tex.set_editor_property("parameter_name", "Tex")
    tex.set_editor_property("texture", unreal.load_asset("/Game/Tex/T_Clock"))
    tint = vector(mat, "Tint", (1.0, 1.0, 1.0, 1.0), -600, -250)
    glow = scalar(mat, "Glow", 0.0, -600, 300)
    rough = node(mat, unreal.MaterialExpressionConstant, -300, 200)
    rough.set_editor_property("r", 0.85)

    base = binary(mat, unreal.MaterialExpressionMultiply, tex, "RGB", tint, "", -300, -100)
    to_prop(base, "", MP.MP_BASE_COLOR)
    to_prop(tex, "A", MP.MP_OPACITY_MASK)
    to_prop(rough, "", MP.MP_ROUGHNESS)
    emissive = binary(mat, unreal.MaterialExpressionMultiply, base, "", glow, "", -100, 300)
    to_prop(emissive, "", MP.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log("M_Paint built")


def main():
    import_files(os.path.join("tex", "*.png"), "/Game/Tex")
    import_files(os.path.join("audio", "*.wav"), "/Game/Audio")
    import_files(os.path.join("chars", "*.fbx"), "/Game/Chars")

    for name in ("M_Calm", "M_Fight"):
        wave = unreal.load_asset("/Game/Audio/" + name)
        if wave:
            wave.set_editor_property("looping", True)
            eal.save_loaded_asset(wave)

    make_stage_material()
    make_paint_material()
    eal.save_directory("/Game")
    log("asset build finished")


main()
