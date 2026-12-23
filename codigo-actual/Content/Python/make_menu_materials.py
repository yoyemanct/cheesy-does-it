"""Crea los materiales de la escena del menú que Interchange dejó vacíos al importar SM_Menu_* y los pone en su sitio.
Copia un material hermano ya importado y le pone el color, la rugosidad y el metal del .glb. Se puede repetir.
Uso: UnrealEditor-Cmd CheesyDoesIt.uproject -ExecutePythonScript=<este archivo> -unattended"""
import json
import os
import struct

import unreal

EAL, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
SRC = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceAssets")
DEST = "/Game/Meshes/"
LIKE = {"M_menuVentana": "M_tjBulb", "M_tjBulb2": "M_tjBulb", "M_1a1514": "M_tjBird", "M_menuPaloma": "M_tjBird"}

for mesh_name in ("SM_Menu_Tejados", "SM_Menu_Paloma", "SM_Menu_Ala"):
    with open(os.path.join(SRC, mesh_name + ".glb"), "rb") as f:
        data = f.read()
    source = {m["name"]: m["pbrMetallicRoughness"] for m in json.loads(data[20:20 + struct.unpack_from("<I", data, 12)[0]])["materials"]}
    mesh = unreal.load_asset(DEST + mesh_name)
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        if slot.get_editor_property("material_interface"):
            continue
        name = str(slot.get_editor_property("material_slot_name"))
        if name not in LIKE:
            unreal.log_error("[RC] %s: el material %s está vacío y no tiene hermano" % (mesh_name, name))
            continue
        path = DEST + name
        mat = unreal.load_asset(path) if EAL.does_asset_exist(path) else EAL.duplicate_asset(DEST + LIKE[name], path)
        vectors = [str(n) for n in MEL.get_vector_parameter_names(mat)]
        scalars = [str(n) for n in MEL.get_scalar_parameter_names(mat)]
        look = source[name]
        r, g, b, a = look["baseColorFactor"]
        unreal.log("[RC] %s <- %s" % (name, LIKE[name]))
        if "BaseColorFactor" not in vectors:
            unreal.log_error("[RC] %s: su hermano no tiene BaseColorFactor" % name)
            continue
        MEL.set_material_instance_vector_parameter_value(mat, "BaseColorFactor", unreal.LinearColor(r, g, b, a))
        for key, value in (("roughnessfactor", look["roughnessFactor"]), ("metallicfactor", look["metallicFactor"])):
            for n in scalars:
                if n.lower().replace(" ", "") == key:
                    MEL.set_material_instance_scalar_parameter_value(mat, n, value)
        MEL.update_material_instance(mat)
        EAL.save_loaded_asset(mat)
        mesh.set_material(index, mat)
    empty = sum(1 for s in mesh.get_editor_property("static_materials") if s.get_editor_property("material_interface") is None)
    EAL.save_loaded_asset(mesh)
    (unreal.log_error if empty else unreal.log)("[RC] %s: %d materiales vacíos" % (mesh_name, empty))