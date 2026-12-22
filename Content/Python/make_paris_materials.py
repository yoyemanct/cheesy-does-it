"""Crea los dos materiales propios de París en /Game/Materials: M_RCSimple (color liso) y M_RCSunset (cielo).
Uso: UnrealEditor-Cmd CheesyDoesIt.uproject -run=pythonscript -script=<este archivo> -unattended -AllowCommandletRendering"""
import unreal

FOLDER = "/Game/Materials"
EAL, MEL, MP = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.MaterialProperty

# Dir: del ojo hacia fuera (Z arriba). Sun: hacia el sol. Todo procedural, sin texturas.
SKY = """
struct FNoise
{
	float Hash(float3 P) { P = frac(P * 0.3183099 + 0.1); P *= 17.0; return frac(P.x * P.y * P.z * (P.x + P.y + P.z)); }
	float Value(float3 P)
	{
		float3 I = floor(P), F = frac(P);
		F = F * F * (3.0 - 2.0 * F);
		return lerp(lerp(lerp(Hash(I), Hash(I + float3(1,0,0)), F.x), lerp(Hash(I + float3(0,1,0)), Hash(I + float3(1,1,0)), F.x), F.y),
			lerp(lerp(Hash(I + float3(0,0,1)), Hash(I + float3(1,0,1)), F.x), lerp(Hash(I + float3(0,1,1)), Hash(I + float3(1,1,1)), F.x), F.y), F.z);
	}
	float Fbm(float3 P) { return Value(P) * 0.5 + Value(P * 2.03 + 7.1) * 0.25 + Value(P * 4.11 + 3.7) * 0.125 + Value(P * 8.2 + 1.3) * 0.0625; }
};
FNoise N;
float3 D = normalize(Dir), S = normalize(Sun);
float E = D.z;
float Side = saturate(dot(normalize(D.xy + 0.00001), normalize(S.xy)) * 0.5 + 0.5);
Side *= Side;
float3 Low = lerp(float3(0.50, 0.17, 0.24), float3(1.00, 0.43, 0.11), Side);
float3 Mid = lerp(float3(0.24, 0.09, 0.27), float3(0.66, 0.20, 0.23), Side);
float3 High = float3(0.070, 0.032, 0.170);
float3 C = lerp(Low, Mid, smoothstep(0.02, 0.24, E));
C = lerp(C, High, smoothstep(0.16, 0.62, E));
float Dot = saturate(dot(D, S));
C += float3(1.0, 0.50, 0.16) * (pow(Dot, 90.0) * 0.45 + pow(Dot, 10.0) * 0.12);
float Wisp = N.Fbm(float3(D.xy * 3.2, E * 34.0) + 11.0);
float Mask = smoothstep(0.47, 0.68, Wisp) * smoothstep(0.03, 0.10, E) * (1.0 - smoothstep(0.30, 0.55, E));
C = lerp(C, lerp(float3(0.62, 0.22, 0.30), float3(1.15, 0.55, 0.24), Side), Mask * 0.55);
C = lerp(C, float3(1.9, 1.45, 0.85), smoothstep(0.99930, 0.99945, Dot));
C = lerp(C, float3(0.13, 0.055, 0.15), smoothstep(0.004, -0.03, E));
return C * Gain;
"""


def fresh(name):
    path = FOLDER + "/" + name
    mat = EAL.load_asset(path) if EAL.does_asset_exist(path) else None
    if mat:
        MEL.delete_all_material_expressions(mat)
        return mat
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())


def scalar(mat, name, value, y):
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -500, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", value)
    return node


def vector(mat, name, value, y):
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -500, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", unreal.LinearColor(*value))
    return node


def link(ok, what):
    if not ok:
        raise RuntimeError("no se pudo conectar " + what)


def finish(mat):
    MEL.recompile_material(mat)
    if not EAL.save_loaded_asset(mat, False):
        raise RuntimeError("no se pudo guardar " + mat.get_name())
    unreal.log("[Paris] guardado " + mat.get_path_name())


simple = fresh("M_RCSimple")
link(MEL.connect_material_property(vector(simple, "Color", (0.5, 0.5, 0.5, 1), 0), "", MP.MP_BASE_COLOR), "color")
link(MEL.connect_material_property(scalar(simple, "Rough", 0.85, 250), "", MP.MP_ROUGHNESS), "rugosidad")
simple.set_editor_property("used_with_instanced_static_meshes", True)
finish(simple)

sky = fresh("M_RCSunset")
sky.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
sky.set_editor_property("two_sided", True)
sky.set_editor_property("is_sky", True)
code = MEL.create_material_expression(sky, unreal.MaterialExpressionCustom, -200, 0)
code.set_editor_property("code", SKY)
code.set_editor_property("description", "Atardecer")
code.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
inputs = []
for name in ("Dir", "Sun", "Gain"):
    item = unreal.CustomInput()
    item.set_editor_property("input_name", name)
    inputs.append(item)
code.set_editor_property("inputs", inputs)
camera = MEL.create_material_expression(sky, unreal.MaterialExpressionCameraVectorWS, -800, 0)
away = MEL.create_material_expression(sky, unreal.MaterialExpressionMultiply, -600, 0)
away.set_editor_property("const_b", -1.0)
link(MEL.connect_material_expressions(camera, "", away, "A"), "camara")
link(MEL.connect_material_expressions(away, "", code, "Dir"), "Dir")
link(MEL.connect_material_expressions(vector(sky, "Sun", (1, -0.5, 0.15, 0), 200), "", code, "Sun"), "Sun")
link(MEL.connect_material_expressions(scalar(sky, "Gain", 1.0, 420), "", code, "Gain"), "Gain")
link(MEL.connect_material_property(code, "", MP.MP_EMISSIVE_COLOR), "emision")
finish(sky)
