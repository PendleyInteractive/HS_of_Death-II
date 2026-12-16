import unreal as u
# Scanned props (/Game/Env/PropsPH) are Nanite meshes whose glTF material instances inherit from the engine's
# /InterchangeAssets/gltf materials, which lack the Nanite usage flag, so the packaged game drew them with the
# default material. This copies the opaque and masked chain (MI_*_DS -> M_*) into /Game/Env/PropsPH/Base with
# the flag set on the base materials, and reparents the props' instances to the copies. Blend and transmission
# (glass) instances stay as they are: Nanite cannot draw translucency, so Shop.cpp's Prop turns Nanite off for
# meshes that use them. Run with -AllowCommandletRendering.
lib, tools = u.EditorAssetLibrary, u.AssetToolsHelpers.get_asset_tools()
DIR = "/Game/Env/PropsPH/Base"

def copy(path):
    name = path.rsplit("/", 1)[1]
    dst = f"{DIR}/{name}"
    if lib.does_asset_exist(dst):
        return lib.load_asset(dst)
    original = u.load_object(None, f"{path}.{name}")
    if not original or not tools.duplicate_asset(name, DIR, original):
        raise RuntimeError("Could not copy " + path)
    return lib.load_asset(dst)

bases = {}
for name in ["M_Default", "M_ClearCoat", "M_Sheen"]:
    m = copy(f"/InterchangeAssets/gltf/{name}")
    m.set_editor_property("used_with_nanite", True)
    u.MaterialEditingLibrary.recompile_material(m)
    if not lib.save_loaded_asset(m, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + name)
    bases[name] = m
middles = {}
for name, base in [("MI_Default_Opaque_DS", "M_Default"), ("MI_Default_Mask_DS", "M_Default"),
                   ("MI_Sheen_Opaque_DS", "M_Sheen"), ("MI_ClearCoat_Opaque_DS", "M_ClearCoat")]:
    src = f"/InterchangeAssets/gltf/MaterialInstances/{name}"
    mi = copy(src)
    u.MaterialEditingLibrary.set_material_instance_parent(mi, bases[base])
    if not lib.save_loaded_asset(mi, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + name)
    middles[f"{src}.{name}"] = mi
moved = kept = 0
for p in lib.list_assets("/Game/Env/PropsPH", recursive=True, include_folder=False):
    if p.startswith(DIR):
        continue
    mi = lib.load_asset(p)
    if not isinstance(mi, u.MaterialInstanceConstant):
        continue
    parent = mi.get_editor_property("parent")
    new = middles.get(parent.get_path_name()) if parent else None
    if not new:
        kept += 1
        continue
    u.MaterialEditingLibrary.set_material_instance_parent(mi, new)
    if not lib.save_loaded_asset(mi, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + p)
    moved += 1
open(u.Paths.project_saved_dir() + "props_nanite.txt", "w").write(f"reparented {moved} kept {kept}\n")
