"""Crea los materiales de la partida en /Game/Materials: M_RCBeam (haz del arco encendido) y M_RCRing (anillo bajo cada ratón).
Uso: UnrealEditor-Cmd CheesyDoesIt.uproject -run=pythonscript -script=<este archivo> -unattended -AllowCommandletRendering"""
import unreal

FOLDER = "/Game/Materials"
EAL, MEL, MP = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.MaterialProperty


def fresh(name, blend, two_sided):
    path = FOLDER + "/" + name
    mat = EAL.load_asset(path) if EAL.does_asset_exist(path) else None
    if mat:
        MEL.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", blend)
    mat.set_editor_property("two_sided", two_sided)
    return mat


def param(mat, cls, name, value, y):
    node = MEL.create_material_expression(mat, cls, -500, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", value)
    return node


def link(ok, what):
    if not ok:
        raise RuntimeError("no se pudo conectar " + what)


def finish(mat):
    MEL.recompile_material(mat)
    if not EAL.save_loaded_asset(mat, False):
        raise RuntimeError("no se pudo guardar " + mat.get_name())
    unreal.log("[Madrid] guardado " + mat.get_path_name())


beam = fresh("M_RCBeam", unreal.BlendMode.BLEND_ADDITIVE, True)
color = param(beam, unreal.MaterialExpressionVectorParameter, "Color", unreal.LinearColor(1.0, 0.68, 0.133, 1), 0)
gain = param(beam, unreal.MaterialExpressionScalarParameter, "Gain", 0.2, 200)
mul = MEL.create_material_expression(beam, unreal.MaterialExpressionMultiply, -200, 0)
link(MEL.connect_material_expressions(color, "", mul, "A"), "A")
link(MEL.connect_material_expressions(gain, "", mul, "B"), "B")
link(MEL.connect_material_property(mul, "", MP.MP_EMISSIVE_COLOR), "haz")
finish(beam)

# el radio interior es 0,62/0,8 del exterior; fwidth suaviza los dos bordes
ring = fresh("M_RCRing", unreal.BlendMode.BLEND_TRANSLUCENT, True)
color = param(ring, unreal.MaterialExpressionVectorParameter, "Color", unreal.LinearColor(1, 1, 1, 1), 0)
link(MEL.connect_material_property(color, "", MP.MP_EMISSIVE_COLOR), "color")
mask = MEL.create_material_expression(ring, unreal.MaterialExpressionCustom, -200, 200)
mask.set_editor_property("code", "float R = length(UV - 0.5) * 2.0; float W = max(fwidth(R), 0.0001); return saturate((0.99 - R) / W) * saturate((R - 0.775) / W) * 0.9;")
mask.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
item = unreal.CustomInput()
item.set_editor_property("input_name", "UV")
mask.set_editor_property("inputs", [item])
link(MEL.connect_material_expressions(MEL.create_material_expression(ring, unreal.MaterialExpressionTextureCoordinate, -500, 200), "", mask, "UV"), "UV")
link(MEL.connect_material_property(mask, "", MP.MP_OPACITY), "opacidad")
finish(ring)