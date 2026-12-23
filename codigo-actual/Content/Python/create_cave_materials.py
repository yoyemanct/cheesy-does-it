"""Cheesy Does It: importa las texturas de la cueva y crea sus materiales en /Game/Materials. Unreal 5.9.

Ejecutar en el editor después de import_assets.py:  py create_cave_materials.py
Se puede repetir. Necesita SourceAssets/Textures/T_Cueva_*.png y las mallas SM_Cueva_*.

ESTE SCRIPT NO SE HA EJECUTADO NUNCA DENTRO DE UNREAL. Los textos HLSL sí están comparados con el prototipo en WebGL (Tests/ver_cueva.cjs).
"""
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rc_cave_shaders as shaders  # noqa: E402
from create_vals_materials import EAL, FOLDER, MEL, MP, OUT, Graph, attempt  # noqa: E402

SRC = os.path.join(os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())), "SourceAssets", "Textures")
TEXTURES = FOLDER + "/Textures"
# datos (no color): sin sRGB y sin compresión, que rompería el relieve y las grietas
DATA = ("T_Cueva_Ruido", "T_Cueva_Relieve", "T_Cueva_Reflejo")
MESHES = ("SM_Cueva_Static", "SM_Cueva_Lejos", "SM_Cueva_Techo", "SM_Mover_Cueva_Puerta", "SM_Mover_Cueva_Montacargas", "SM_Cueva_Barca")
SAMPLER = unreal.MaterialSamplerType
errors = []


def texture(name):
    path = TEXTURES + "/" + name
    filename = os.path.join(SRC, name + ".png")
    if not os.path.isfile(filename):
        raise RuntimeError("falta " + filename)
    task = unreal.AssetImportTask()
    for key, value in (("filename", filename), ("destination_path", TEXTURES), ("destination_name", name), ("replace_existing", True), ("automated", True), ("save", False)):
        task.set_editor_property(key, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    made = EAL.load_asset(path)
    if not isinstance(made, unreal.Texture2D):
        raise RuntimeError("no se importó " + name)
    data = name in DATA
    made.set_editor_property("srgb", not data)
    made.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP if data else unreal.TextureCompressionSettings.TC_BC7)
    made.set_editor_property("address_x", unreal.TextureAddress.TA_WRAP)
    made.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP if name == "T_Cueva_Reflejo" else unreal.TextureAddress.TA_WRAP)
    if name == "T_Cueva_Reflejo":  # con mips aparecería una raya donde se une la vuelta
        made.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    if data:
        made.set_editor_property("never_stream", True)
    if not EAL.save_loaded_asset(made):
        raise RuntimeError("no se pudo guardar " + name)


class Cave(Graph):
    """Graph con posiciones de tres ejes, texturas y salidas añadidas."""

    def metres(self, source):
        """cm de Unreal -> metros en los ejes del prototipo."""
        return self.custom("return float3(W.y, W.z, -W.x) * 0.01;", OUT.CMOT_FLOAT3, W=(self.small(source), ""))

    def local(self):
        """Sitio dentro de la propia malla: así el dibujo viaja con la puerta, el montacargas y la barca."""
        space = unreal.MaterialPositionTransformSource
        made = self.node("MaterialExpressionTransformPosition", transform_source_type=space.TRANSFORMPOSSOURCE_WORLD, transform_type=space.TRANSFORMPOSSOURCE_LOCAL)
        self.link(self.node("MaterialExpressionWorldPosition"), "", made, "")
        return self.metres(made)

    def normal(self):
        return self.custom("return float3(N.y, N.z, -N.x);", OUT.CMOT_FLOAT3, N=(self.node("MaterialExpressionVertexNormalWS"), ""))

    def uv(self, index):
        return self.node("MaterialExpressionTextureCoordinate", coordinate_index=index)

    def slope(self, source, axis):
        made = self.node("MaterialExpressionDD" + axis)
        self.link(source, "", made, "")
        return made

    def picture(self, name):
        found = EAL.load_asset(TEXTURES + "/" + name)
        if found is None:
            raise RuntimeError("falta la textura " + name)
        return self.node("MaterialExpressionTextureObject", texture=found, sampler_type=SAMPLER.SAMPLERTYPE_LINEAR_COLOR if name in DATA else SAMPLER.SAMPLERTYPE_COLOR)

    def also(self, custom, **kinds):
        """Salidas añadidas de un nodo Custom."""
        outputs = []
        for name, kind in kinds.items():
            item = unreal.CustomOutput()
            item.set_editor_property("output_name", name)
            item.set_editor_property("output_type", kind)
            outputs.append(item)
        custom.set_editor_property("additional_outputs", outputs)

    def facing(self):
        return self.custom("return saturate(dot(normalize(N), normalize(V)));", OUT.CMOT_FLOAT1,
                           N=(self.node("MaterialExpressionVertexNormalWS"), ""), V=(self.node("MaterialExpressionCameraVectorWS"), ""))

    def distance(self, place):
        return self.custom("return length(W - O);", OUT.CMOT_FLOAT1, W=(place, ""), O=(self.camera(), ""))


def surface(name, masked=False):
    options = {"shading_model": unreal.MaterialShadingModel.MSM_DEFAULT_LIT, "tangent_space_normal": False, "used_with_nanite": True}
    if masked:
        options["blend_mode"] = unreal.BlendMode.BLEND_MASKED
    g = Cave(name, **options)
    place, uv2 = g.local(), g.uv(2)
    made = g.custom(shaders.surface(), OUT.CMOT_FLOAT3, Ruido=(g.picture("T_Cueva_Ruido"), ""), Relieve=(g.picture("T_Cueva_Relieve"), ""),
                    W=(g.world(), ""), L=(place, ""), N=(g.normal(), ""), U0=(g.uv(0), ""), U1=(g.uv(1), ""), U2=(uv2, ""), U3=(g.uv(3), ""),
                    O=(g.camera(), ""), T=(g.time(), ""), DX=(g.slope(place, "X"), ""), DY=(g.slope(place, "Y"), ""),
                    GU=(g.slope(uv2, "X"), ""), GV=(g.slope(uv2, "Y"), ""))
    g.also(made, Normal=OUT.CMOT_FLOAT3, Aspereza=OUT.CMOT_FLOAT1, Metal=OUT.CMOT_FLOAT1, Brillo=OUT.CMOT_FLOAT3, Corte=OUT.CMOT_FLOAT1)
    g.to(made, "", MP.MP_BASE_COLOR)
    g.to(g.custom("return float3(-N.z, N.x, N.y);", OUT.CMOT_FLOAT3, N=(made, "Normal")), "", MP.MP_NORMAL)
    g.to(made, "Aspereza", MP.MP_ROUGHNESS)
    g.to(made, "Metal", MP.MP_METALLIC)
    g.to(made, "Brillo", MP.MP_EMISSIVE_COLOR)
    # el relleno ya va en Brillo: con la oclusión a cero la luz del cielo no lo suma otra vez
    g.to(g.node("MaterialExpressionConstant", r=0.0), "", MP.MP_AMBIENT_OCCLUSION)
    if masked:
        g.to(made, "Corte", MP.MP_OPACITY_MASK)
    g.done()


def signs():
    g = Cave("M_cuCartel", shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    picture = g.node("MaterialExpressionTextureSample", texture=EAL.load_asset(TEXTURES + "/T_Cueva_Carteles"))
    g.to(picture, "RGB", MP.MP_BASE_COLOR)
    g.to(g.custom("return C * 0.55;", OUT.CMOT_FLOAT3, C=(picture, "RGB")), "", MP.MP_EMISSIVE_COLOR)
    g.to(g.node("MaterialExpressionConstant", r=0.7), "", MP.MP_ROUGHNESS)
    g.to(g.node("MaterialExpressionConstant", r=0.0), "", MP.MP_AMBIENT_OCCLUSION)
    g.done()


def sun():
    """Función de luz. Unreal la corta en 1: se divide aquí y ARCEnvironment lo devuelve en la fuerza del sol."""
    g = Cave("M_RC_Cueva_Sol", material_domain=unreal.MaterialDomain.MD_LIGHT_FUNCTION)
    made = g.custom(shaders.sun_mask(), OUT.CMOT_FLOAT1, Ruido=(g.picture("T_Cueva_Ruido"), ""), W=(g.world(), ""))
    g.to(g.custom("return S / 1.12;", OUT.CMOT_FLOAT1, S=(made, "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def fog():
    """Niebla sobre la imagen ya iluminada, antes de lo transparente."""
    g = Cave("M_RC_Cueva_Niebla", material_domain=unreal.MaterialDomain.MD_POST_PROCESS)
    g.mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)
    scene = g.node("MaterialExpressionSceneTexture", scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    color = g.custom("return max(C.rgb, 0.0);", OUT.CMOT_FLOAT3, C=(scene, "Color"))
    place = g.world()
    g.to(g.custom(shaders.fog(), OUT.CMOT_FLOAT3, C=(color, ""), W=(place, ""), O=(g.camera(), ""), D=(g.distance(place), "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def sky():
    g = Cave("M_RC_Cielo_cueva", two_sided=True, is_sky=True)
    view = g.custom("return -float3(V.y, V.z, -V.x);", OUT.CMOT_FLOAT3, V=(g.node("MaterialExpressionCameraVectorWS"), ""))
    g.to(g.custom(shaders.ambient_sky(), OUT.CMOT_FLOAT3, V=(view, "")), "", MP.MP_EMISSIVE_COLOR)
    g.done()


def lake():
    g = Cave("M_RC_Cueva_Lago", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, use_translucency_vertex_fog=False)
    made = g.custom(shaders.lake(), OUT.CMOT_FLOAT3, Ruido=(g.picture("T_Cueva_Ruido"), ""), Relieve=(g.picture("T_Cueva_Relieve"), ""), Reflejo=(g.picture("T_Cueva_Reflejo"), ""),
                    W=(g.world(), ""), O=(g.camera(), ""), T=(g.time(), ""))
    g.to(made, "", MP.MP_EMISSIVE_COLOR)
    g.to(g.node("MaterialExpressionConstant", r=1.0), "", MP.MP_OPACITY)
    g.done()


def adds(name, strength, code, pins, **options):
    """Luz que se suma a la imagen. pins recibe el grafo y devuelve las entradas del texto."""
    g = Cave("M_RC_Cueva_" + name, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, use_translucency_vertex_fog=False, **options)
    g.to(g.custom(code, OUT.CMOT_FLOAT3, F=(g.scalar("Fuerza", strength), ""), **pins(g)), "", MP.MP_EMISSIVE_COLOR)
    if name == "Motas":
        still = g.metres(g.node("MaterialExpressionWorldPosition", world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS))
        move = g.custom(shaders.motes_offset(), OUT.CMOT_FLOAT3, U0=(g.uv(0), ""), N=(g.normal(), ""), D=(g.distance(still), ""), T=(g.time(), ""))
        g.to(g.custom("return float3(-P.z, P.x, P.y) * 100.0;", OUT.CMOT_FLOAT3, P=(move, "")), "", MP.MP_WORLD_POSITION_OFFSET)
    g.done()


def check_uvs():
    """Los datos de cada vértice viajan en cuatro juegos de UV: si el importador pierde alguno, la cueva sale con colores al azar."""
    sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for name in MESHES:
        mesh = EAL.load_asset("/Game/Meshes/" + name) if EAL.does_asset_exist("/Game/Meshes/" + name) else None
        if mesh is None:
            errors.append(name + ": no está importada (ejecutar antes import_assets.py)")
        elif sub.get_num_uv_channels(mesh, 0) < 4:
            errors.append("%s: llegó con %d juegos de UV y hacen falta 4" % (name, sub.get_num_uv_channels(mesh, 0)))


def main():
    EAL.make_directory(TEXTURES)
    f = shaders.STRENGTH
    jobs = [(name, lambda n=name: texture(n)) for name in DATA + ("T_Cueva_Carteles",)]
    jobs += [("piedra", lambda: surface("M_cuPiedra")), ("piezas", lambda: surface("M_cuPieza")), ("techo", lambda: surface("M_cuTecho", True)),
             ("carteles", signs), ("sol", sun), ("niebla", fog), ("cielo", sky), ("lago", lake)]
    noise = lambda g: (g.picture("T_Cueva_Ruido"), "")  # noqa: E731
    jobs += [
        ("haces", lambda: adds("Haces", f["haces"], shaders.beams(), lambda g: dict(Ruido=noise(g), W=(g.world(), ""), O=(g.camera(), ""), N=(g.normal(), ""), U0=(g.uv(0), ""), U1=(g.uv(1), ""), T=(g.time(), "")), two_sided=True)),
        ("halo", lambda: adds("Halo", f["halo"], shaders.halo(), lambda g: dict(U0=(g.uv(0), ""), U1=(g.uv(1), ""), W=(g.world(), ""), O=(g.camera(), "")), two_sided=True)),
        ("cascada", lambda: adds("Cascada", f["cascada"], shaders.fall(), lambda g: dict(Ruido=noise(g), U0=(g.uv(0), ""), T=(g.time(), "")), two_sided=True)),
        ("llamas", lambda: adds("Llama", f["llama"], shaders.glow(), lambda g: dict(S=(g.facing(), ""), D=(g.distance(g.world()), ""), R=(g.node("MaterialExpressionPerInstanceRandom"), ""), T=(g.time(), "")), used_with_instanced_static_meshes=True)),
        ("motas", lambda: adds("Motas", f["motas"], shaders.motes(), lambda g: dict(U0=(g.uv(0), ""), S=(g.facing(), ""), D=(g.distance(g.world()), ""), T=(g.time(), "")))),
    ]
    for name, job in jobs:
        try:
            job()
        except Exception as e:  # noqa: BLE001 - seguir y contarlo todo al final
            errors.append("%s: %s" % (name, e))
            unreal.log_error("[RC] " + errors[-1])
    attempt("UV de las mallas", check_uvs)
    if errors:
        raise RuntimeError("Materiales de la cueva con %d errores:\n  %s" % (len(errors), "\n  ".join(errors)))
    unreal.log("[RC] cueva: %d texturas y materiales listos" % len(jobs))


if __name__ == "__main__":
    main()
