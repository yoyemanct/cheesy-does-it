"""Cheesy Does It: imports SourceAssets/*.glb as /Game/Meshes/SM_* static meshes. Unreal 5.9.

Needs plugins: Python Editor Script Plugin, Editor Scripting Utilities, Interchange Editor + Interchange Framework.
Run it from the open editor:  Tools > Execute Python Script...   or in the Output Log (Cmd):  py import_assets.py
Unattended:  UnrealEditor CheesyDoesIt.uproject -ExecutePythonScript="import_assets.py"
Options (environment): RC_FORCE=1 reimports everything, RC_ONLY=SM_Bit,SM_Cup limits it (the final check still covers all).
Idempotent: an asset is skipped when its source hash, stored as asset metadata, is unchanged and it still verifies.

THIS SCRIPT HAS NEVER RUN INSIDE UNREAL. Its logic was tested against a stand-in `unreal` module only. API names were
checked against the 5.8 Python reference; every remaining assumption is marked UNVERIFIED and has a fallback.

Axes: Interchange turns glTF (x,y,z) into Unreal (x,z,y)*100. The contract wants (-z,x,y)*100, a quarter turn about Z away.
We rotate the vertices of a temporary copy of each .glb, import that, and check the imported bounds against
manifest.json. If Interchange behaves differently the check finds the real quarter turn and imports again.
"""
import array
import hashlib
import json
import os
import struct
import sys

import unreal

VERSION = "1"
DEST = "/Game/Meshes"
TAG, TURNS_TAG = "RC_SourceHash", "RC_QuarterTurns"
CALIBRATOR = "SM_Nubes_Static"  # its bounds have no symmetry, so they reveal the real axis conversion
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SRC = os.path.join(PROJECT, "SourceAssets")
TMP = os.path.join(PROJECT, "Saved", "RCImport")
EAL = unreal.EditorAssetLibrary
RIND_TEX, RIND_MAT = "/Game/Textures/T_CheeseRind_BC", "/Game/Materials/M_CheeseRind_Tex"
BAND_SLOT, BAND_TEX, BAND_MAT = "M_ffffffP_72cef", "/Game/Textures/T_CheeseBand_BC", "/Game/Materials/M_CheeseBand_Tex"
errors, warned = [], set()


def log(m):
    unreal.log("[RC] " + m)


def warn(m):
    if m not in warned:
        warned.add(m)
        unreal.log_warning("[RC] " + m)


def fail(m):
    errors.append(m)
    unreal.log_error("[RC] " + m)


def attempt(what, fn, default=None):
    """Runs an optional step; an API mismatch becomes one warning instead of aborting the import."""
    try:
        return fn()
    except Exception as e:  # noqa: BLE001 - unreal raises plain Exception / AttributeError / TypeError
        warn("%s: %s: %s" % (what, type(e).__name__, e))
        return default


# ---------------------------------------------------------------- glb rotation (plain Python, tested outside Unreal)
def rotated_glb(data, turns):
    """Rotates POSITION/NORMAL about glTF +Y; each turn is +90 deg about Unreal Z after Interchange's axis swap."""
    turns %= 4
    magic, _, _ = struct.unpack_from("<III", data, 0)
    if magic != 0x46546C67:
        raise ValueError("not a .glb file")
    jlen = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20:20 + jlen].decode("utf-8"))
    head = 20 + jlen + 8
    blob = bytearray(data[head:])
    done = set()
    for mesh in doc["meshes"]:
        for prim in mesh["primitives"]:
            for key in ("POSITION", "NORMAL"):
                i = prim["attributes"].get(key)
                if i is None or i in done:
                    continue
                done.add(i)
                acc = doc["accessors"][i]
                view = doc["bufferViews"][acc["bufferView"]]
                if acc["componentType"] != 5126 or acc["type"] != "VEC3" or view.get("byteStride", 12) != 12:
                    raise ValueError("unexpected vertex layout")
                at, n = view.get("byteOffset", 0) + acc.get("byteOffset", 0), acc["count"] * 12
                v = array.array("f")
                v.frombytes(bytes(blob[at:at + n]))
                for _ in range(turns):
                    x, z = v[0::3], v[2::3]
                    v[0::3] = array.array("f", [-q for q in z])
                    v[2::3] = x
                blob[at:at + n] = v.tobytes()
                if key == "POSITION":
                    acc["min"] = [min(v[k::3]) for k in range(3)]
                    acc["max"] = [max(v[k::3]) for k in range(3)]
    whiten(doc, blob)
    js = json.dumps(doc, separators=(",", ":")).encode("utf-8")
    js += b" " * (-len(js) % 4)
    return (struct.pack("<IIIII", magic, 2, 20 + len(js) + 8 + len(blob), len(js), 0x4E4F534A) + js
            + struct.pack("<II", len(blob), 0x004E4942) + bytes(blob))


def whiten(doc, blob):
    """When only some materials of a mesh carry vertex colours, Interchange fills the others with red. Give them white."""
    prims = [p for m in doc["meshes"] for p in m["primitives"]]
    if not any("COLOR_0" in p["attributes"] for p in prims):
        return
    for p in prims:
        if "COLOR_0" in p["attributes"]:
            continue
        n = doc["accessors"][p["attributes"]["POSITION"]]["count"]
        blob += b"\0" * (-len(blob) % 4)
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(blob), "byteLength": n * 12, "target": 34962})
        blob += struct.pack("<3f", 1, 1, 1) * n
        doc["accessors"].append({"bufferView": len(doc["bufferViews"]) - 1, "componentType": 5126, "count": n, "type": "VEC3"})
        p["attributes"]["COLOR_0"] = len(doc["accessors"]) - 1
    doc["buffers"][0]["byteLength"] = len(blob)


def expected_bounds(info):
    """manifest bounds (original axes, metres) -> contract Unreal axes, cm."""
    a, b = info["min"], info["max"]
    return ([-b[2] * 100, a[0] * 100, a[1] * 100], [-a[2] * 100, b[0] * 100, b[1] * 100])


def turn_bounds(b, turns):
    lo, hi = b
    for _ in range(turns % 4):  # +90 deg about Z: (X,Y) -> (-Y,X)
        lo, hi = [-hi[1], lo[0], lo[2]], [-lo[1], hi[0], hi[2]]
    return lo, hi


def same_bounds(a, b):
    tol = 0.2 + 0.002 * max(b[1][i] - b[0][i] for i in range(3))
    return all(abs(a[s][i] - b[s][i]) <= tol for s in (0, 1) for i in range(3))


# ---------------------------------------------------------------- Unreal helpers
def mesh_bounds(mesh):
    box = mesh.get_bounding_box()
    lo, hi = box.min, box.max
    return [lo.x, lo.y, lo.z], [hi.x, hi.y, hi.z]


def load_mesh(path):
    a = EAL.load_asset(path) if EAL.does_asset_exist(path) else None
    return a if isinstance(a, unreal.StaticMesh) else None


def enum_value(cls_name, *names):
    cls = getattr(unreal, cls_name)
    for n in names:
        if hasattr(cls, n):
            return getattr(cls, n)
    raise AttributeError("%s has none of %s" % (cls_name, ", ".join(names)))


def make_pipelines(name):
    p = unreal.InterchangeGenericAssetsPipeline()
    meshes = p.get_editor_property("mesh_pipeline")
    common = p.get_editor_property("common_meshes_properties")

    def put(obj, key, value):
        attempt("pipeline option %s" % key, lambda: obj.set_editor_property(key, value() if callable(value) else value))

    put(p, "use_source_name_for_asset", True)
    put(p, "asset_name", name)
    put(p, "asset_type_sub_folders", False)
    put(p, "scene_name_sub_folder", False)
    if hasattr(unreal, "InterchangeCombineStaticMeshesBehavior"):  # 5.8+
        put(meshes, "combine_static_meshes_behavior", lambda: unreal.InterchangeCombineStaticMeshesBehavior.ALL)
    else:
        put(meshes, "combine_static_meshes", True)
    put(meshes, "import_static_meshes", True)
    put(meshes, "import_skeletal_meshes", False)
    # `collision` replaced `import_collision` in 5.8; collision is removed again in finish_mesh anyway
    attempt("pipeline option collision", lambda: meshes.set_editor_property("collision", False))
    put(meshes, "generate_lightmap_u_vs", False)
    put(meshes, "build_nanite", False)  # decided per mesh in finish_mesh
    put(common, "bake_meshes", True)
    put(common, "recompute_normals", False)
    put(common, "use_full_precision_u_vs", name.endswith("_Static") or "_Cueva_" in name)  # plank UVs run far outside 0..1; the cave keeps material data in its UVs
    # UNVERIFIED: Python spelling of the enum value
    put(common, "vertex_color_import_option",
        lambda: enum_value("InterchangeVertexColorImportOption", "IVCIO_REPLACE", "REPLACE"))
    out = [p]
    # UNVERIFIED: path of the shipped glTF material pipeline. Without it Interchange may pick other parent materials.
    gltf = attempt("glTF pipeline asset", lambda: unreal.load_asset("/Interchange/Pipelines/DefaultGLTFPipeline"))
    if gltf is None:
        gltf = attempt("glTF pipeline object", lambda: unreal.InterchangeGLTFPipeline())
    if gltf is not None:
        out.append(gltf)
    return out


def via_manager(name, filename):
    # UNVERIFIED: override_pipelines accepting transient pipeline objects by path
    pipes = make_pipelines(name)
    params = unreal.ImportAssetParameters()
    params.set_editor_property("is_automated", True)
    params.set_editor_property("replace_existing", True)
    params.set_editor_property("override_pipelines", [unreal.SoftObjectPath(p.get_path_name()) for p in pipes])
    data = unreal.InterchangeManager.create_source_data(filename)
    return unreal.InterchangeManager.get_interchange_manager_scripted().import_asset(DEST, data, params)


def import_task(filename, dest, options=None):
    t = unreal.AssetImportTask()
    for k, v in (("filename", filename), ("destination_path", dest), ("replace_existing", True),
                 ("automated", True), ("save", False)):
        t.set_editor_property(k, v)
    if options is not None:
        t.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    return list(t.get_objects() or [])


def via_task(name, filename):
    stack = unreal.InterchangePipelineStackOverride()
    for p in make_pipelines(name):
        stack.add_pipeline(p)
    return import_task(filename, DEST, stack)


def via_default(name, filename):
    return import_task(filename, DEST)  # project default stack; names and folders are fixed up afterwards


def package(obj):
    return obj.get_path_name().split(".")[0]


def import_one(name, data, turns):
    """Imports one glb and guarantees a StaticMesh at DEST/name, or raises."""
    os.makedirs(TMP, exist_ok=True)
    filename = os.path.join(TMP, name + ".glb")
    with open(filename, "wb") as f:
        f.write(rotated_glb(data, turns))
    target, problems = DEST + "/" + name, []
    for way in (via_manager, via_task, via_default):
        try:
            made = [o for o in (way(name, filename) or []) if isinstance(o, unreal.StaticMesh)]
        except Exception as e:  # noqa: BLE001
            problems.append("%s: %s" % (way.__name__, e))
            continue
        if not made:
            problems.append("%s: produced no StaticMesh" % way.__name__)
            continue
        if len(made) > 1:
            problems.append("%s: produced %d meshes, expected one combined mesh" % (way.__name__, len(made)))
            for o in made:
                if package(o) != target:
                    EAL.delete_asset(package(o))
            continue
        got = package(made[0])
        if got != target:
            if EAL.does_asset_exist(target):
                EAL.delete_asset(target)
            if not EAL.rename_asset(got, target):
                problems.append("%s: could not rename %s" % (way.__name__, got))
                continue
        mesh = load_mesh(target)
        if mesh:
            for p in problems:
                warn("%s, used %s instead" % (p, way.__name__))
            return mesh
        problems.append("%s: %s did not load" % (way.__name__, target))
    raise RuntimeError("; ".join(problems))


def finish_mesh(mesh, info):
    name = info["name"]
    sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)

    def nanite():
        s = sub.get_nanite_settings(mesh)
        if s.get_editor_property("enabled") != info["nanite"]:
            s.set_editor_property("enabled", info["nanite"])
            sub.set_nanite_settings(mesh, s, True)

    def trace_flag():
        # with no simple shapes, "simple as complex" also leaves complex traces nothing to hit
        body = mesh.get_editor_property("body_setup")
        if body:
            body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)

    attempt(name + " Nanite", nanite)
    if sub.get_simple_collision_count(mesh) > 0:
        sub.remove_collisions(mesh)
    # UNVERIFIED: body_setup being editable from Python. The C++ side disables collision on its components too.
    attempt("collision trace flag", trace_flag)


def slots(mesh):
    return list(mesh.get_editor_property("static_materials"))


def rind_material():
    """Cheese colour. Whether Interchange's glTF materials read vertex colours, and in which colour space, is
    UNVERIFIED, so the rind uses a texture holding the same colours."""
    return textured_material(RIND_TEX, RIND_MAT, 0.42, 0.35, 0.40)


def band_material():
    """The printed band has no vertex colours but is merged with the rind, which does. Interchange then multiplies
    the band by the filled-in colours and the gold letters turn red, so it needs a material without them.
    Its texture is SourceAssets/Textures/T_CheeseBand_BC.png (upside down, as the UVs expect); the one inside the
    .glb has overlapping letters and is not used."""
    return textured_material(BAND_TEX, BAND_MAT, 0.35, 0.60, 0.0)


def textured_material(tex_path, mat_path, roughness, coat_amount, coat_roughness):
    folder, name = tex_path.rsplit("/", 1)
    import_task(os.path.join(SRC, "Textures", name + ".png"), folder)  # always, so a changed .png gets in
    tex = EAL.load_asset(tex_path) if EAL.does_asset_exist(tex_path) else None
    if tex is None:
        raise RuntimeError("missing texture " + tex_path)
    folder, name = mat_path.rsplit("/", 1)
    mat = EAL.load_asset(mat_path) if EAL.does_asset_exist(mat_path) else None
    if mat is None:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    mel, mp = unreal.MaterialEditingLibrary, unreal.MaterialProperty
    mel.delete_all_material_expressions(mat)
    s = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, 0)
    s.set_editor_property("texture", tex)
    mel.connect_material_property(s, "RGB", mp.MP_BASE_COLOR)

    def scalar(value, prop, y):
        c = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, y)
        c.set_editor_property("r", value)
        mel.connect_material_property(c, "", prop)

    scalar(roughness, mp.MP_ROUGHNESS, 250)

    def coat():
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
        scalar(coat_amount, mp.MP_CUSTOM_DATA0, 350)
        scalar(coat_roughness, mp.MP_CUSTOM_DATA1, 450)

    attempt("cheese clear coat", coat)
    attempt("cheese Nanite usage", lambda: mat.set_editor_property("used_with_nanite", True))
    mel.recompile_material(mat)
    EAL.save_loaded_asset(tex)
    EAL.save_loaded_asset(mat)
    return mat


def apply_rind(mesh):
    left = {"CheeseRind": rind_material(), BAND_SLOT: band_material()}
    for i, s in enumerate(slots(mesh)):
        m = s.get_editor_property("material_interface")
        label = str(s.get_editor_property("material_slot_name")) + " " + (m.get_name() if m else "")
        for key in list(left):
            if key in label:
                mesh.set_material(i, left.pop(key))
    if left:
        raise RuntimeError("no material slot for " + ", ".join(left))


def check_mesh(info):
    """Problems with the asset in the project, as text; empty when it is right."""
    mesh = load_mesh(DEST + "/" + info["name"])
    if mesh is None:
        return ["missing " + DEST + "/" + info["name"]]
    out = []
    want, got = expected_bounds(info), mesh_bounds(mesh)
    if not same_bounds(got, want):
        out.append("%s: wrong bounds %s, expected %s" % (info["name"], fmt(got), fmt(want)))
    s = slots(mesh)
    if len(s) != len(info["materials"]):
        out.append("%s: %d material slots, expected %d" % (info["name"], len(s), len(info["materials"])))
    if any(m.get_editor_property("material_interface") is None for m in s):
        out.append("%s: a material slot is empty" % info["name"])
    # al reimportar sobre una malla vieja, Unreal deja en gris los materiales que antes no tenía: hay que borrar el .uasset y repetir
    elif info["name"] != "SM_Wheel_queso":
        out += ["%s: slot %s uses %s; delete the mesh asset and import again" % (info["name"], m.get_editor_property("material_slot_name"), m.get_editor_property("material_interface").get_name())
                for m in s if m.get_editor_property("material_interface").get_name() != str(m.get_editor_property("material_slot_name"))]
    return out


def fmt(b):
    return "[%s]..[%s]" % tuple(", ".join("%.1f" % v for v in e) for e in b)


def check_normal_maps(assets):
    for name in sorted({t for a in assets for t in a.get("textures", []) if t.endswith("_N")}):
        path = DEST + "/" + name
        t = EAL.load_asset(path) if EAL.does_asset_exist(path) else None
        if t is None:
            warn("normal map %s not found at %s (the default pipeline may use subfolders)" % (name, DEST))
            continue

        def fix(t=t, name=name):
            want = unreal.TextureCompressionSettings.TC_NORMALMAP
            if t.get_editor_property("compression_settings") != want or t.get_editor_property("srgb"):
                t.set_editor_property("srgb", False)
                t.set_editor_property("compression_settings", want)
                EAL.save_loaded_asset(t)
                log("fixed normal map settings of " + name)
            # maps are glTF/OpenGL style (+Y up). UNVERIFIED that Interchange flips green: if planks look
            # embossed the wrong way round, toggle "Flip Green Channel" on the T_*_N textures.
            log("%s flip_green_channel=%s" % (name, t.get_editor_property("flip_green_channel")))

        attempt(name + " settings", fix)


def main():
    with open(os.path.join(SRC, "manifest.json"), encoding="utf-8") as f:
        assets = json.load(f)["assets"]
    only = set(filter(None, os.environ.get("RC_ONLY", "").split(",")))
    force = os.environ.get("RC_FORCE") == "1"
    unknown = only - {a["name"] for a in assets}
    if unknown:
        fail("RC_ONLY names unknown assets: " + ", ".join(sorted(unknown)))
    assets.sort(key=lambda a: a["name"] != CALIBRATOR)
    turns, done, skipped = 1, 0, 0
    ref = load_mesh(DEST + "/" + CALIBRATOR)
    if ref and str(EAL.get_metadata_tag(ref, TURNS_TAG)).isdigit():
        turns = int(str(EAL.get_metadata_tag(ref, TURNS_TAG)))
    EAL.make_directory(DEST)
    with unreal.ScopedSlowTask(len(assets), "Importing Cheesy Does It meshes") as task:
        task.make_dialog(True)
        for info in assets:
            if task.should_cancel():
                fail("cancelled by the user")
                break
            name = info["name"]
            task.enter_progress_frame(1, name)
            if only and name not in only:
                continue
            path = os.path.join(SRC, name + ".glb")
            if not os.path.isfile(path):
                fail("source file missing: " + path)
                continue
            with open(path, "rb") as f:
                data = f.read()
            digest = VERSION + ":" + hashlib.sha1(data).hexdigest()
            old = load_mesh(DEST + "/" + name)
            if old and not force and str(EAL.get_metadata_tag(old, TAG)) == digest and not check_mesh(info):
                skipped += 1
                continue
            try:
                mesh = import_one(name, data, turns)
                want = expected_bounds(info)
                if not same_bounds(mesh_bounds(mesh), want):
                    if name != CALIBRATOR:
                        raise RuntimeError("bounds %s, expected %s" % (fmt(mesh_bounds(mesh)), fmt(want)))
                    fits = [d for d in range(1, 4) if same_bounds(mesh_bounds(mesh), turn_bounds(want, d))]
                    if len(fits) != 1:
                        raise RuntimeError("bounds %s match no quarter turn of %s: scale or axis conversion differs"
                                           % (fmt(mesh_bounds(mesh)), fmt(want)))
                    turns = (turns - fits[0]) % 4
                    warn("axes: Interchange was %d deg off, corrected for all meshes" % (fits[0] * 90))
                    mesh = import_one(name, data, turns)
                    if not same_bounds(mesh_bounds(mesh), want):
                        raise RuntimeError("bounds still wrong after correcting axes: " + fmt(mesh_bounds(mesh)))
                finish_mesh(mesh, info)
                if name == "SM_Wheel_queso":
                    apply_rind(mesh)
                EAL.set_metadata_tag(mesh, TAG, digest)
                if name == CALIBRATOR:
                    EAL.set_metadata_tag(mesh, TURNS_TAG, str(turns))
                if not EAL.save_loaded_asset(mesh):
                    raise RuntimeError("could not save the asset (read-only file?)")
                done += 1
                log("imported %s (%d triangles, Nanite %s)" % (name, info["triangles"], info["nanite"]))
            except Exception as e:  # noqa: BLE001 - keep going, report everything at the end
                fail("%s: %s" % (name, e))
                if name == CALIBRATOR:
                    fail("stopped: without %s the axes of the other meshes cannot be trusted" % CALIBRATOR)
                    break
    check_normal_maps(assets)
    attempt("saving materials and textures", lambda: EAL.save_directory(DEST, True, True))
    for info in assets:
        for p in check_mesh(info):
            fail("check: " + p)
    for n in ("nubes", "cocina", "mouse"):
        if not os.path.isfile(os.path.join(PROJECT, "Content", "Data", n + ".json")):
            fail("check: missing Content/Data/%s.json" % n)
    log("%d imported, %d already up to date, %d expected, %d errors" % (done, skipped, len(assets), len(errors)))
    if errors:
        raise RuntimeError("Cheesy Does It import finished with %d errors:\n  %s" % (len(errors), "\n  ".join(errors)))
    log("all assets present and verified")


if __name__ == "__main__":
    main()
