# Imports Poly Haven PBR texture sets from LocalSources/PolyHavenTex as T_<Name>_C/R/N under /Game/Env/Textures.
import os
import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "LocalSources", "PolyHavenTex"))
SETS = {"worn_plaster_wall": "WornPlaster", "dark_planks": "DarkPlanks"}
KINDS = {"Diffuse": ("C", True), "Rough": ("R", False), "nor_gl": ("N", False)}
tasks = []
for pid, name in SETS.items():
    for src, (suffix, srgb) in KINDS.items():
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(ROOT, pid, src + ".jpg"))
        t.set_editor_property("destination_path", "/Game/Env/Textures")
        t.set_editor_property("destination_name", "T_%s_%s" % (name, suffix))
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("automated", True)
        t.set_editor_property("save", False)
        tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    for p in t.get_editor_property("imported_object_paths"):
        tex = unreal.load_asset(p)
        n = tex.get_name()
        if n.endswith("_N"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
        elif n.endswith("_R"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
            tex.set_editor_property("srgb", False)
        unreal.EditorAssetLibrary.save_loaded_asset(tex)
        unreal.log("HSII tex: imported %s" % p)
