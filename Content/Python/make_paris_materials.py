"""Crea los materiales propios de París en /Game/Materials: M_RCSimple (color liso), M_RCSunset (cielo), M_RCWater (río),
M_RCGlow (halos) y M_RCSmoke (humo).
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
Side = Side * Side * Side;
float3 Low = lerp(float3(0.36, 0.11, 0.17), float3(0.92, 0.33, 0.13), Side);
float3 Mid = lerp(float3(0.14, 0.034, 0.125), float3(0.37, 0.076, 0.15), Side);
float3 High = float3(0.036, 0.014, 0.090);
float3 C = lerp(Low, Mid, smoothstep(0.0, 0.17, E));
C = lerp(C, High, smoothstep(0.11, 0.48, E));
float Dot = saturate(dot(D, S));
C += float3(1.0, 0.50, 0.16) * (pow(Dot, 90.0) * 0.45 + pow(Dot, 10.0) * 0.06);
float Wisp = N.Fbm(float3(D.xy * 3.2, E * 34.0) + 11.0);
float Mask = smoothstep(0.47, 0.68, Wisp) * smoothstep(0.03, 0.10, E) * (1.0 - smoothstep(0.30, 0.55, E));
C = lerp(C, lerp(float3(0.34, 0.10, 0.17), float3(0.85, 0.30, 0.15), Side), Mask * 0.55);
C = lerp(C, float3(1.9, 1.45, 0.85), smoothstep(0.99950, 0.99962, Dot));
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


simple.set_editor_property("used_with_nanite", True)  # la rueda y varias piezas son Nanite; sin esto salen grises en el paquete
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


# ---------------------------------------------------------------- agua: refleja el mismo cielo por fórmula, sin trazar rayos
def custom(mat, text, names, kind, x=-200, y=0):
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, x, y)
    node.set_editor_property("code", text)
    node.set_editor_property("output_type", kind)
    items = []
    for name in names:
        item = unreal.CustomInput()
        item.set_editor_property("input_name", name)
        items.append(item)
    node.set_editor_property("inputs", items)
    return node


def plain(mat, cls, y):
    return MEL.create_material_expression(mat, cls, -500, y)


HEAD, BODY = SKY.split("float3 D = normalize(Dir)", 1)
BODY = "float3 D = normalize(Dir)" + BODY
WATER = HEAD + """
float2 P = Pos.xy * 0.01;
float Far = length(Pos - Eye) * 0.01;
float2 Q = P * float2(0.16, 0.05);
float2 Tilt = float2(N.Value(float3(Q, Clock * 0.35)) - 0.5, N.Value(float3(Q * 1.7 + 31.0, Clock * 0.3)) - 0.5);
Tilt += (float2(N.Value(float3(P * 0.55, Clock * 0.6)), N.Value(float3(P * 0.55 + 17.0, Clock * 0.6))) - 0.5) * 0.6 * saturate(1.0 - Far / 350.0);
float3 Up = normalize(float3(Tilt * 0.16 * lerp(1.0, 0.35, saturate(Far / 900.0)), 1.0));
float3 Ray = normalize(Pos - Eye);
Dir = reflect(Ray, Up);
Dir.z = abs(Dir.z);
float Mirror = 0.05 + 0.95 * pow(1.0 - saturate(dot(-Ray, Up)), 4.0);
""" + BODY.replace("return C * Gain;", "return lerp(float3(0.030, 0.022, 0.085), C * float3(0.72, 0.62, 0.78), Mirror * 0.85) * Gain;")

water = fresh("M_RCWater")
water.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
code = custom(water, WATER, ("Dir", "Sun", "Gain", "Pos", "Eye", "Clock"), unreal.CustomMaterialOutputType.CMOT_FLOAT3)
up = MEL.create_material_expression(water, unreal.MaterialExpressionConstant3Vector, -500, -200)
up.set_editor_property("constant", unreal.LinearColor(0, 0, 1, 0))
for node, pin in ((up, "Dir"), (vector(water, "Sun", (0.95, -0.47, 0.14, 0), 0), "Sun"), (scalar(water, "Gain", 1.0, 200), "Gain"),
                  (plain(water, unreal.MaterialExpressionWorldPosition, 300), "Pos"), (plain(water, unreal.MaterialExpressionCameraPositionWS, 400), "Eye"),
                  (plain(water, unreal.MaterialExpressionTime, 500), "Clock")):
    link(MEL.connect_material_expressions(node, "", code, pin), pin)
link(MEL.connect_material_property(code, "", MP.MP_EMISSIVE_COLOR), "agua")
finish(water)

# ---------------------------------------------------------------- halos y humo: esferas que se apagan hacia el borde
FACING = "return pow(saturate(dot(normalize(Normal), normalize(View))), Power);"


def soft_ball(mat, power):
    ball = custom(mat, FACING, ("Normal", "View", "Power"), unreal.CustomMaterialOutputType.CMOT_FLOAT1, -250, 100)
    link(MEL.connect_material_expressions(plain(mat, unreal.MaterialExpressionVertexNormalWS, 100), "", ball, "Normal"), "Normal")
    link(MEL.connect_material_expressions(plain(mat, unreal.MaterialExpressionCameraVectorWS, 200), "", ball, "View"), "View")
    link(MEL.connect_material_expressions(scalar(mat, "Power", power, 300), "", ball, "Power"), "Power")
    return ball


def times(mat, a, b, y):
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -100, y)
    link(MEL.connect_material_expressions(a, "", node, "A"), "A")
    link(MEL.connect_material_expressions(b, "", node, "B"), "B")
    return node


def translucent(name, blend):
    mat = fresh(name)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", blend)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    return mat


glow = translucent("M_RCGlow", unreal.BlendMode.BLEND_ADDITIVE)
fade = plain(glow, unreal.MaterialExpressionDepthFade, 500)
fade.set_editor_property("fade_distance_default", 120.0)
amount = times(glow, times(glow, soft_ball(glow, 5.0), fade, 200), scalar(glow, "Gain", 0.55, 600), 300)
link(MEL.connect_material_property(times(glow, vector(glow, "Color", (1, 0.6, 0.25, 1), -100), amount, 0), "", MP.MP_EMISSIVE_COLOR), "halo")
finish(glow)

smoke = translucent("M_RCSmoke", unreal.BlendMode.BLEND_TRANSLUCENT)
age = plain(smoke, unreal.MaterialExpressionPerInstanceCustomData, 500)
link(MEL.connect_material_property(vector(smoke, "Color", (0.62, 0.42, 0.50, 1), -100), "", MP.MP_EMISSIVE_COLOR), "humo")
link(MEL.connect_material_property(times(smoke, times(smoke, soft_ball(smoke, 2.5), age, 200), scalar(smoke, "Gain", 0.32, 600), 300), "", MP.MP_OPACITY), "opacidad")
finish(smoke)