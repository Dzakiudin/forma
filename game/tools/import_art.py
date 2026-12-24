"""Brings the models of game/art into Unreal. Run it after build_gym.py, with the project closed:
  UnrealEditor-Cmd.exe game/Forma.uproject -AllowCommandletRendering -run=pythonscript -script=game/tools/import_art.py
"""
import os
import unreal

LIB, EDIT, TOOLS = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.AssetToolsHelpers.get_asset_tools()
ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "art")
if LIB.does_directory_exist("/Game/Art"):
    LIB.delete_directory("/Game/Art")


def bring(file, folder):
    task = unreal.AssetImportTask()
    task.filename, task.destination_path = os.path.join(ART, file), folder
    task.automated = task.replace_existing = True
    task.save = False
    TOOLS.import_asset_tasks([task])
    found = [unreal.load_asset(p) for p in LIB.list_assets(folder, True)]
    if not found:
        raise RuntimeError("could not import " + file)
    return found


def texture(file, colour):
    t = [a for a in bring(file, "/Game/Art") if isinstance(a, unreal.Texture2D) and a.get_name() == file[:-4]][0]
    t.set_editor_property("srgb", colour)
    if not colour:
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    LIB.save_loaded_asset(t)
    return t


bike = TOOLS.create_asset("M_SpinBike", "/Game/Art", unreal.Material, unreal.MaterialFactoryNew())
a = EDIT.create_material_expression(bike, unreal.MaterialExpressionTextureSample, -400, 0)
a.texture = texture("SpinBike_colour.png", True)
b = EDIT.create_material_expression(bike, unreal.MaterialExpressionTextureSample, -400, 300)
b.texture = texture("SpinBike_rough_metal.png", False); b.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
EDIT.connect_material_property(a, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
EDIT.connect_material_property(b, "G", unreal.MaterialProperty.MP_ROUGHNESS)
EDIT.connect_material_property(b, "B", unreal.MaterialProperty.MP_METALLIC)
EDIT.recompile_material(bike); LIB.save_loaded_asset(bike)

for name in ("TrainingRig", "MultiGym", "SpinBike"):
    found = bring(name + ".glb", "/Game/Art/Raw")
    mesh = [x for x in found if isinstance(x, unreal.StaticMesh)][0]
    slots = [str(s.material_slot_name) for s in mesh.static_materials]
    for n, slot in enumerate(slots):
        paint = bike if name == "SpinBike" else unreal.load_asset(f"/Game/Gym/MI_{slot}.MI_{slot}")
        if not paint:
            raise RuntimeError(f"{name}: no material for {slot}")
        mesh.set_material(n, paint)
    LIB.rename_loaded_asset(mesh, f"/Game/Art/SM_{name}")
    LIB.save_loaded_asset(mesh)
    size = mesh.get_bounding_box()
    unreal.log(f"FORMA_ART {name} {slots} {size.min} {size.max}")
    LIB.delete_directory("/Game/Art/Raw")
unreal.log("FORMA_ART_DONE")
