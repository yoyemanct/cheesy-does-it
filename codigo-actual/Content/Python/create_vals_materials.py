"""Cheesy Does It: crea en /Game/Materials los materiales del vals (París 2, los tres recorridos del cielo, la Plaza Mayor, el taller, el puerto, Japón, China y la cocina). Unreal 5.9.

Ejecutar en el editor:  Tools > Execute Python Script...   o en el Output Log (Cmd):  py create_vals_materials.py
Se puede repetir: vuelve a escribir los nodos de cada material sin borrar el asset.

ESTE SCRIPT NO SE HA EJECUTADO NUNCA DENTRO DE UNREAL. Los textos HLSL sí están comparados con el prototipo en WebGL
(Tests/ver_cielo.cjs). Lo que depende de la versión va en attempt() y deja un aviso.
"""
import json
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rc_vals_shaders as shaders  # noqa: E402

FOLDER = "/Game/Materials"
EAL, MEL, MP = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.MaterialProperty
OUT = unreal.CustomMaterialOutputType
errors = []


def attempt(what, fn):
    try:
        return fn()
    except Exception as e:  # noqa: BLE001 - unreal lanza Exception, AttributeError o TypeError
        unreal.log_warning("[RC] %s: %s: %s" % (what, type(e).__name__, e))
        return None


class Graph:
    def __init__(self, name, **options):
        self.name, path, self.y = name, FOLDER + "/" + name, 0
        self.mat = EAL.load_asset(path) if EAL.does_asset_exist(path) else None
        if self.mat is None:
            self.mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
        MEL.delete_all_material_expressions(self.mat)
        self.mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        for key, value in options.items():
            attempt("%s.%s" % (name, key), lambda k=key, v=value: self.mat.set_editor_property(k, v))

    def node(self, cls, **options):
        self.y += 140
        made = MEL.create_material_expression(self.mat, getattr(unreal, cls), -900, self.y)
        for key, value in options.items():
            made.set_editor_property(key, value)
        return made

    def link(self, a, out, b, pin):
        if not MEL.connect_material_expressions(a, out, b, pin):
            raise RuntimeError("%s: no se pudo conectar %s con %s" % (self.name, a.get_name(), pin or b.get_name()))

    def to(self, node, out, prop):
        if not MEL.connect_material_property(node, out, prop):
            raise RuntimeError("%s: no se pudo conectar la salida %s" % (self.name, prop))

    def custom(self, code, kind, **pins):
        """Nodo Custom; cada pin es (nodo, nombre de su salida)."""
        made = self.node("MaterialExpressionCustom", code=code, output_type=kind)
        inputs = []
        for pin in pins:
            item = unreal.CustomInput()
            item.set_editor_property("input_name", pin)
            inputs.append(item)
        made.set_editor_property("inputs", inputs)
        for pin, (source, out) in pins.items():
            self.link(source, out, made, pin)
        return made

    def small(self, source):
        """Pasa una posición del mundo de doble precisión a float3, que es lo que admite un nodo Custom."""
        made = attempt("TruncateLWC", lambda: self.node("MaterialExpressionTruncateLWC"))
        if made is None:
            return source
        self.link(source, "", made, "")
        return made

    def metres(self, source):
        """cm de Unreal -> (x, z) en metros del prototipo: x = Y, z = -X."""
        return self.custom("return float2(W.y, -W.x) * 0.01;", OUT.CMOT_FLOAT2, W=(self.small(source), ""))

    def world(self, before_offset=False):
        made = self.node("MaterialExpressionWorldPosition")
        if before_offset:  # la ola se calcula con el sitio de antes de subirla
            made.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        return self.metres(made)

    def camera(self):
        return self.metres(self.node("MaterialExpressionCameraPositionWS"))

    def time(self):
        return self.node("MaterialExpressionTime")

    def scalar(self, name, value):
        return self.node("MaterialExpressionScalarParameter", parameter_name=name, default_value=value)

    def done(self):
        MEL.layout_material_expressions(self.mat)
        MEL.recompile_material(self.mat)
        if not EAL.save_loaded_asset(self.mat):
            raise RuntimeError(self.name + ": no se pudo guardar")
        unreal.log("[RC] " + self.name)


def light():
    g = Graph("M_RC_Luz", used_with_nanite=True, used_with_instanced_static_meshes=True)
    color = g.node("MaterialExpressionVectorParameter", parameter_name="Color", default_value=unreal.LinearColor(1.0, 0.54, 0.12, 1.0))
    made = g.custom("return C.rgb * F;", OUT.CMOT_FLOAT3, C=(color, ""), F=(g.scalar("Fuerza", 1.7), ""))
    g.to(made, "", MP.MP_EMISSIVE_COLOR)
    g.done()


def halo():
    g = Graph("M_RC_Halo", blend_mode=unreal.BlendMode.BLEND_ADDITIVE, used_with_instanced_static_meshes=True)
    color = g.node("MaterialExpressionPerInstanceCustomData3Vector", data_index=0)
    # coseno entre la superficie y la cámara: 1 en el centro del halo, 0 en su borde
    facing = g.custom("return saturate(dot(normalize(N), normalize(V)));", OUT.CMOT_FLOAT1,
                      N=(g.node("MaterialExpressionVertexNormalWS"), ""), V=(g.node("MaterialExpressionCameraVectorWS"), ""))
    made = g.custom(shaders.halo(), OUT.CMOT_FLOAT3, C=(color, ""), F=(facing, ""),
                    S=(g.node("MaterialExpressionPerInstanceRandom"), ""), T=(g.time(), ""))
    g.to(made, "", MP.MP_EMISSIVE_COLOR)
    g.done()


def haze():
    g = Graph("M_RC_Bruma", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    made = g.custom(shaders.haze(), OUT.CMOT_FLOAT4, P=(g.world(), ""), O=(g.camera(), ""), T=(g.time(), ""),
                    Alfa=(g.scalar("Alfa", 0.8), ""), Escala=(g.scalar("Escala", 0.015), ""))
    for channels, prop in (("rgb", MP.MP_EMISSIVE_COLOR), ("a", MP.MP_OPACITY)):
        mask = g.node("MaterialExpressionComponentMask", **{c: c in channels for c in "rgba"})
        g.link(made, "", mask, "")
        g.to(mask, "", prop)
    g.done()


def sky(hour):
    g = Graph("M_RC_Cielo_" + hour, two_sided=True, is_sky=True)
    # CameraVector va de la superficie a la cámara; aquí hace falta al revés y en los ejes del prototipo
    view = g.custom("return -float3(V.y, V.z, -V.x);", OUT.CMOT_FLOAT3, V=(g.node("MaterialExpressionCameraVectorWS"), ""))
    g.to(g.custom(shaders.sky(hour), OUT.CMOT_FLOAT3, V=(view, ""), T=(g.time(), "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def sea(hour):
    g = Graph("M_RC_Nubes_" + hour)
    place, clock = g.world(True), g.time()
    g.to(g.custom(shaders.sea_color(hour), OUT.CMOT_FLOAT3, P=(place, ""), O=(g.camera(), ""), T=(clock, "")), "", MP.MP_EMISSIVE_COLOR)
    wave = g.custom(shaders.sea_height(), OUT.CMOT_FLOAT1, P=(place, ""), T=(clock, ""))
    g.to(g.custom("return float3(0.0, 0.0, H * 100.0);", OUT.CMOT_FLOAT3, H=(wave, "")), "", MP.MP_WORLD_POSITION_OFFSET)
    g.done()


def glossy():
    """Pieza iluminada que además emite: ventanas de la Plaza y arco encendido."""
    g = Graph("M_RC_Brillo", shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, used_with_nanite=True)
    color = g.node("MaterialExpressionVectorParameter", parameter_name="Color", default_value=unreal.LinearColor(0.07, 0.018, 0.005, 1.0))
    glow = g.node("MaterialExpressionVectorParameter", parameter_name="Emision", default_value=unreal.LinearColor(1.0, 0.41, 0.07, 1.0))
    g.to(color, "", MP.MP_BASE_COLOR)
    g.to(g.scalar("Aspereza", 0.6), "", MP.MP_ROUGHNESS)
    g.to(g.custom("return C.rgb * F;", OUT.CMOT_FLOAT3, C=(glow, ""), F=(g.scalar("Fuerza", 1.0), "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def string():
    """Cuerda de la guitarra: quieta en los extremos y con todo el vaivén en el centro."""
    g = Graph("M_RC_Cuerda", has_pixel_animation=True)  # sin esto el suavizado deja una estela sucia entre las cuerdas
    g.to(g.node("MaterialExpressionVectorParameter", parameter_name="Color", default_value=unreal.LinearColor(0.8, 0.55, 0.26, 1.0)), "", MP.MP_EMISSIVE_COLOR)
    up = g.node("MaterialExpressionVectorParameter", parameter_name="Arriba", default_value=unreal.LinearColor(0.0, 0.0, 1.0, 0.0))
    made = g.custom(shaders.string(), OUT.CMOT_FLOAT3, UV=(g.node("MaterialExpressionTextureCoordinate"), ""), D=(up, ""), A=(g.scalar("Amplitud", 0.0), ""))
    g.to(made, "", MP.MP_WORLD_POSITION_OFFSET)
    g.done()


def beam():
    g = Graph("M_RC_Haz", blend_mode=unreal.BlendMode.BLEND_ADDITIVE, two_sided=True)
    made = g.custom(shaders.beam(), OUT.CMOT_FLOAT3, N=(g.node("MaterialExpressionVertexNormalWS"), ""), V=(g.node("MaterialExpressionCameraVectorWS"), ""),
                    UV=(g.node("MaterialExpressionTextureCoordinate"), ""), F=(g.scalar("Fuerza", 0.5), ""))
    g.to(made, "", MP.MP_EMISSIVE_COLOR)
    g.done()


def ember():
    g = Graph("M_RC_Brasa", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT)
    g.to(g.node("MaterialExpressionVectorParameter", parameter_name="Color", default_value=unreal.LinearColor(1.0, 0.3231, 0.0232, 1.0)), "", MP.MP_EMISSIVE_COLOR)
    g.to(g.scalar("Alfa", 0.3), "", MP.MP_OPACITY)
    g.done()


def plaza():
    g = Graph("M_RC_Cielo_plaza", two_sided=True, is_sky=True)
    made = g.custom(shaders.plaza(), OUT.CMOT_FLOAT3, V=(g.node("MaterialExpressionCameraVectorWS"), ""))
    g.to(made, "", MP.MP_EMISSIVE_COLOR)
    g.done()


def workshop():
    g = Graph("M_RC_Cielo_taller", two_sided=True, is_sky=True)
    view = g.custom("return -float3(V.y, V.z, -V.x);", OUT.CMOT_FLOAT3, V=(g.node("MaterialExpressionCameraVectorWS"), ""))
    g.to(g.custom(shaders.workshop(), OUT.CMOT_FLOAT3, V=(view, "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def workshop_light(name, code, strength):
    """Manchas y rayos de luz pintados: suman luz y la niebla no los toca."""
    g = Graph("M_RC_Taller_" + name, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, two_sided=True, use_translucency_vertex_fog=False)
    made = g.custom(code, OUT.CMOT_FLOAT3, UV=(g.node("MaterialExpressionTextureCoordinate"), ""), F=(g.scalar("Fuerza", strength), ""))
    g.to(made, "", MP.MP_EMISSIVE_COLOR)
    g.done()


def workshop_shadow():
    g = Graph("M_RC_Taller_Blob", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT)
    g.to(g.node("MaterialExpressionConstant3Vector", constant=unreal.LinearColor(0.0006, 0.0012, 0.0037, 1.0)), "", MP.MP_EMISSIVE_COLOR)
    g.to(g.custom(shaders.blob(), OUT.CMOT_FLOAT1, UV=(g.node("MaterialExpressionTextureCoordinate"), "")), "", MP.MP_OPACITY)
    # dos centímetros más arriba, para que no parpadee contra la mesa
    g.to(g.node("MaterialExpressionConstant3Vector", constant=unreal.LinearColor(0.0, 0.0, 2.0, 0.0)), "", MP.MP_WORLD_POSITION_OFFSET)
    g.done()


def clear_glass(name, color, opacity, two_sided=True):
    g = Graph("M_RC_" + name, shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, two_sided=two_sided)
    attempt("luz del vidrio", lambda: g.mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING))
    g.to(g.node("MaterialExpressionConstant3Vector", constant=unreal.LinearColor(*shaders.linear(color), 1.0)), "", MP.MP_BASE_COLOR)
    g.to(g.scalar("Aspereza", 0.04), "", MP.MP_ROUGHNESS)
    g.to(g.scalar("Alfa", opacity), "", MP.MP_OPACITY)
    g.done()


def drawing(name):
    found = [p for p in EAL.list_assets("/Game/Meshes", recursive=True) if (name + "_BC") in p]
    texture = EAL.load_asset(found[0]) if found else None
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError("no está la textura T_%s_BC en /Game/Meshes: importar primero las mallas" % name)
    return texture


def workshop_drawing(name):
    """Gran esfera y ventana: dibujo importado con luz propia, sin que la niebla lo apague."""
    texture = drawing("rl" + name)
    g = Graph("M_RC_Taller_" + name, used_with_nanite=True)
    picture = g.node("MaterialExpressionTextureSample", texture=texture)
    far = g.node("MaterialExpressionPixelDepth")
    made = g.custom(shaders.clear(), OUT.CMOT_FLOAT3, C=(picture, "RGB"), F=(g.scalar("Fuerza", 1.0), ""), D=(far, ""))
    g.to(made, "", MP.MP_EMISSIVE_COLOR)
    g.done()


TO_PROTOTYPE = "return float3(W.y, W.z, -W.x) * 0.01;"  # cm y ejes de Unreal -> metros y ejes del prototipo


def harbor_sky():
    g = Graph("M_RC_Cielo_puerto", two_sided=True, is_sky=True)
    view = g.custom("return -float3(V.y, V.z, -V.x);", OUT.CMOT_FLOAT3, V=(g.node("MaterialExpressionCameraVectorWS"), ""))
    g.to(g.custom(shaders.harbor_sky(), OUT.CMOT_FLOAT3, V=(view, ""), T=(g.time(), "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def harbor_sea():
    data = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "Data", "puerto_extra.json")
    with open(data, encoding="utf-8") as f:
        lights = json.load(f)["reflejos"]
    g = Graph("M_RC_Mar_puerto", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, use_translucency_vertex_fog=False)  # translúcido solo para que la niebla no lo tiña
    place, eye = (g.custom(TO_PROTOTYPE, OUT.CMOT_FLOAT3, W=(g.small(g.node(q)), "")) for q in ("MaterialExpressionWorldPosition", "MaterialExpressionCameraPositionWS"))
    made = g.custom(shaders.harbor_sea(lights), OUT.CMOT_FLOAT3, P=(place, ""), O=(eye, ""), T=(g.time(), ""))
    g.to(made, "", MP.MP_EMISSIVE_COLOR)
    g.to(g.node("MaterialExpressionConstant", r=1.0), "", MP.MP_OPACITY)
    g.done()


def harbor_beam():
    g = Graph("M_RC_Haz_puerto", blend_mode=unreal.BlendMode.BLEND_ADDITIVE, two_sided=True, use_translucency_vertex_fog=False)
    made = g.custom(shaders.harbor_beam(), OUT.CMOT_FLOAT3, N=(g.node("MaterialExpressionVertexNormalWS"), ""), V=(g.node("MaterialExpressionCameraVectorWS"), ""),
                    UV=(g.node("MaterialExpressionTextureCoordinate"), ""), F=(g.scalar("Fuerza", 0.32), ""))
    g.to(made, "", MP.MP_EMISSIVE_COLOR)
    g.done()


def harbor_flag():
    """Bandera que ondea: la tela se mueve en el material y Fase la pone ARCVals al compás."""
    g = Graph("M_RC_Bandera", shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, tangent_space_normal=False)
    picture = g.node("MaterialExpressionTextureSample", texture=drawing("puBandera"))
    place, phase = g.node("MaterialExpressionTextureCoordinate"), g.scalar("Fase", 0.0)
    g.to(picture, "RGB", MP.MP_BASE_COLOR)
    g.to(g.scalar("Aspereza", 0.85), "", MP.MP_ROUGHNESS)
    g.to(g.custom("return C * F;", OUT.CMOT_FLOAT3, C=(picture, "RGB"), F=(g.scalar("Brillo", 0.42), "")), "", MP.MP_EMISSIVE_COLOR)
    move = g.custom(shaders.harbor_flag(), OUT.CMOT_FLOAT3, UV=(place, ""), S=(phase, ""))
    g.to(g.custom("return float3(-W.z, W.x, W.y) * 100.0;", OUT.CMOT_FLOAT3, W=(move, "")), "", MP.MP_WORLD_POSITION_OFFSET)
    face = g.custom(shaders.harbor_flag_normal(), OUT.CMOT_FLOAT3, UV=(place, ""), S=(phase, ""))
    g.to(g.custom("return float3(-W.z, W.x, W.y);", OUT.CMOT_FLOAT3, W=(face, "")), "", MP.MP_NORMAL)
    g.done()


def japan_sky():
    g = Graph("M_RC_Cielo_japon", two_sided=True, is_sky=True)
    view = g.custom("return -float3(V.y, V.z, -V.x);", OUT.CMOT_FLOAT3, V=(g.node("MaterialExpressionCameraVectorWS"), ""))
    g.to(g.custom(shaders.japan_sky(), OUT.CMOT_FLOAT3, V=(view, "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def japan_lake():
    g = Graph("M_RC_Lago_japon", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, use_translucency_vertex_fog=False)  # translúcido solo para que la niebla no lo tiña
    place, eye = (g.custom(TO_PROTOTYPE, OUT.CMOT_FLOAT3, W=(g.small(g.node(q)), "")) for q in ("MaterialExpressionWorldPosition", "MaterialExpressionCameraPositionWS"))
    g.to(g.custom(shaders.japan_lake(), OUT.CMOT_FLOAT3, P=(place, ""), O=(eye, ""), T=(g.time(), "")), "", MP.MP_EMISSIVE_COLOR)
    g.to(g.node("MaterialExpressionConstant", r=1.0), "", MP.MP_OPACITY)
    g.done()


def japan_water():
    """Chorro que llena la caña."""
    g = Graph("M_RC_Chorro", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, two_sided=False)
    g.to(g.node("MaterialExpressionConstant3Vector", constant=unreal.LinearColor(*shaders.linear("#c9f4ff"), 1.0)), "", MP.MP_EMISSIVE_COLOR)
    g.to(g.node("MaterialExpressionConstant", r=0.75), "", MP.MP_OPACITY)
    g.done()


def china_sky():
    g = Graph("M_RC_Cielo_china", two_sided=True, is_sky=True)
    view = g.custom("return -float3(V.y, V.z, -V.x);", OUT.CMOT_FLOAT3, V=(g.node("MaterialExpressionCameraVectorWS"), ""))
    g.to(g.custom(shaders.china_sky(), OUT.CMOT_FLOAT3, V=(view, "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def china_mist():
    g = Graph("M_RC_Nubes_china", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, use_translucency_vertex_fog=False)  # lleva su propia bruma
    place, eye = (g.custom(TO_PROTOTYPE, OUT.CMOT_FLOAT3, W=(g.small(g.node(q)), "")) for q in ("MaterialExpressionWorldPosition", "MaterialExpressionCameraPositionWS"))
    g.to(g.custom(shaders.china_mist(), OUT.CMOT_FLOAT3, P=(place, ""), O=(eye, ""), T=(g.time(), "")), "", MP.MP_EMISSIVE_COLOR)
    g.to(g.node("MaterialExpressionConstant", r=0.96), "", MP.MP_OPACITY)
    g.done()


def china_dragon(name, picture, repeat, color, force, roughness):
    """Cuerpo del dragón: la malla es recta y la dobla el material. Fase la pone ARCVals con el reloj de la física."""
    data = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "Data", "china_extra.json")
    with open(data, encoding="utf-8") as f:
        dragon = json.load(f)["dragon"]
    g = Graph("M_RC_Dragon_" + name, shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, tangent_space_normal=False)
    world = g.node("MaterialExpressionWorldPosition")
    world.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    place, phase = g.custom(TO_PROTOTYPE, OUT.CMOT_FLOAT3, W=(g.small(world), "")), g.scalar("Fase", 0.0)
    face = g.custom("return float3(N.y, N.z, -N.x);", OUT.CMOT_FLOAT3, N=(g.node("MaterialExpressionVertexNormalWS"), ""))
    # el dibujo se reparte por metros a lo largo del cuerpo, no por las UV importadas, que ahí pierden precisión
    where = g.custom("return float2(UV.x, (-P.z - %.4f) / %.4f);" % (dragon["f"], repeat), OUT.CMOT_FLOAT2, UV=(g.node("MaterialExpressionTextureCoordinate"), ""), P=(place, ""))
    paper = g.node("MaterialExpressionTextureSample", texture=drawing(picture))
    g.link(where, "", paper, "UVs")
    g.to(paper, "RGB", MP.MP_BASE_COLOR)
    g.to(g.scalar("Aspereza", roughness), "", MP.MP_ROUGHNESS)
    tint = g.node("MaterialExpressionConstant3Vector", constant=unreal.LinearColor(*shaders.linear(color), 1.0))
    g.to(g.custom("return C * L * F;", OUT.CMOT_FLOAT3, C=(paper, "RGB"), L=(tint, ""), F=(g.scalar("Fuerza", force), "")), "", MP.MP_EMISSIVE_COLOR)
    move = g.custom(shaders.dragon_wave(dragon), OUT.CMOT_FLOAT3, P=(place, ""), S=(phase, ""))
    g.to(g.custom("return float3(-W.z, W.x, W.y) * 100.0;", OUT.CMOT_FLOAT3, W=(move, "")), "", MP.MP_WORLD_POSITION_OFFSET)
    bent = g.custom(shaders.dragon_normal(dragon), OUT.CMOT_FLOAT3, P=(place, ""), N=(face, ""), S=(phase, ""))
    g.to(g.custom("return float3(-W.z, W.x, W.y);", OUT.CMOT_FLOAT3, W=(bent, "")), "", MP.MP_NORMAL)
    g.done()


def china_fin():
    """Aletas doradas: muchas copias, por las dos caras."""
    g = Graph("M_RC_Aleta", shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, used_with_instanced_static_meshes=True)
    g.to(g.node("MaterialExpressionConstant3Vector", constant=unreal.LinearColor(*shaders.linear("#ffc23f"), 1.0)), "", MP.MP_BASE_COLOR)
    g.to(g.node("MaterialExpressionConstant", r=0.3), "", MP.MP_METALLIC)
    g.to(g.node("MaterialExpressionConstant", r=0.36), "", MP.MP_ROUGHNESS)
    g.to(g.node("MaterialExpressionConstant3Vector", constant=unreal.LinearColor(*(0.45 * q for q in shaders.linear("#8a4c06")), 1.0)), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def china_rock():
    """Peñas: dibujo y relieve importados, por el color de cada punto, que viaja en UV1 (rojo, verde) y UV2 (azul)."""
    g = Graph("M_RC_Pena", shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, used_with_nanite=True)
    picture = g.node("MaterialExpressionTextureSample", texture=drawing("chPena"))
    first, second = (g.node("MaterialExpressionTextureCoordinate", coordinate_index=q) for q in (1, 2))
    g.to(g.custom("return C * float3(A.x, A.y, B.x);", OUT.CMOT_FLOAT3, C=(picture, "RGB"), A=(first, ""), B=(second, "")), "", MP.MP_BASE_COLOR)
    relief = [p for p in EAL.list_assets("/Game/Meshes", recursive=True) if "chPena_N" in p]
    if relief:
        bump = g.node("MaterialExpressionTextureSample", texture=EAL.load_asset(relief[0]), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        g.to(bump, "RGB", MP.MP_NORMAL)
    else:
        unreal.log_warning("[RC] M_RC_Pena: falta T_chPena_N, queda sin relieve")
    g.to(g.node("MaterialExpressionConstant", r=0.92), "", MP.MP_ROUGHNESS)
    g.done()


def kitchen_sky():
    g = Graph("M_RC_Cielo_abuela", two_sided=True, is_sky=True)
    view = g.custom("return -float3(V.y, V.z, -V.x);", OUT.CMOT_FLOAT3, V=(g.node("MaterialExpressionCameraVectorWS"), ""))
    g.to(g.custom(shaders.kitchen(), OUT.CMOT_FLOAT3, V=(view, "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def kitchen_rain():
    """Las tres ventanas con lluvia: dibujo con luz propia, sin que la niebla lo apague."""
    g = Graph("M_RC_Abuela_Lluvia")
    glass = g.custom(shaders.kitchen_rain(), OUT.CMOT_FLOAT3, UV=(g.node("MaterialExpressionTextureCoordinate"), ""), T=(g.time(), ""), D=(g.node("MaterialExpressionPixelDepth"), ""))
    g.to(glass, "", MP.MP_EMISSIVE_COLOR)
    g.done()


def main():
    EAL.make_directory(FOLDER)
    jobs = [("luz", light), ("halo", halo), ("bruma", haze), ("brillo", glossy), ("cuerda", string), ("haz", beam), ("brasa", ember), ("cielo plaza", plaza)]
    for hour in shaders.HOURS:
        jobs += [("cielo " + hour, lambda q=hour: sky(q)), ("nubes " + hour, lambda q=hour: sea(q))]
    # el taller usa dibujos de sus mallas: si todavía no se importaron, se salta
    if EAL.does_asset_exist("/Game/Meshes/SM_Taller_Static"):
        jobs += [("cielo taller", workshop), ("taller sombra", workshop_shadow),
                 ("taller vidrio", lambda: clear_glass("Taller_Glass", "#cfe2ff", .13)), ("taller lente", lambda: clear_glass("Taller_Lens", "#bcd8ff", .22)),
                 ("taller rayo", lambda: workshop_light("Beam", shaders.moonbeam(), .8)), ("taller cono", lambda: workshop_light("Cone", shaders.lampcone(), .3))]
        jobs += [("taller " + q, lambda n=q: workshop_light(n, shaders.glow(n), .5 if n == "Halo" else 1.0)) for q in shaders.GLOWS]
        jobs += [("taller " + q, lambda n=q: workshop_drawing(n)) for q in ("Opal", "Glow", "Night")]
    if EAL.does_asset_exist("/Game/Meshes/SM_Puerto_Static"):
        jobs += [("cielo puerto", harbor_sky), ("mar del puerto", harbor_sea), ("haz del faro", harbor_beam), ("bandera", harbor_flag)]
    if EAL.does_asset_exist("/Game/Meshes/SM_Japon_Static"):
        jobs += [("cielo japón", japan_sky), ("lago", japan_lake), ("chorro", japan_water)]
    if EAL.does_asset_exist("/Game/Meshes/SM_China_Static"):
        jobs += [("cielo china", china_sky), ("nubes de china", china_mist), ("aleta", china_fin), ("peñas", china_rock),
                 ("dragón, lomo", lambda: china_dragon("Lomo", "chLomo", 3.4, "#ffb060", .28, .65)),
                 ("dragón, escamas", lambda: china_dragon("Escamas", "chEsc", 3.0, "#ff8a4a", .42, .55))]
    if EAL.does_asset_exist("/Game/Meshes/SM_Abuela_Static"):
        jobs += [("cielo cocina", kitchen_sky), ("ventanas con lluvia", kitchen_rain), ("frascos", lambda: clear_glass("Abuela_Vidrio", "#e8fbff", .2, False))]
    for name, job in jobs:
        try:
            job()
        except Exception as e:  # noqa: BLE001 - seguir y contarlo todo al final
            errors.append("%s: %s" % (name, e))
            unreal.log_error("[RC] " + errors[-1])
    # los adornos usan este parámetro para que las ventanas de París latan
    window = "/Game/Meshes/SM_Paris_Static"
    if EAL.does_asset_exist(window):
        for item in EAL.load_asset(window).get_editor_property("static_materials"):
            m = item.get_editor_property("material_interface")
            if m and "tjFac" in str(item.get_editor_property("material_slot_name")):
                names = attempt("parámetros de " + m.get_name(), lambda: [str(q) for q in MEL.get_scalar_parameter_names(m)])
                unreal.log("[RC] parámetros de %s: %s" % (m.get_name(), names))
                break
    if errors:
        raise RuntimeError("Materiales del vals con %d errores:\n  %s" % (len(errors), "\n  ".join(errors)))
    unreal.log("[RC] %d materiales listos" % len(jobs))


if __name__ == "__main__":
    main()
