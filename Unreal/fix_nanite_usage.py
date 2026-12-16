# Makes Nanite meshes under /Game/Env safe to package. Our own materials get the Nanite usage flag. Meshes using the
# engine glTF base materials (read-only, not flagged) have Nanite turned off, or a packaged game draws them default grey.
import unreal

lib = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
done, fixed, skipped = set(), 0, 0
for path in lib.list_assets("/Game/Env", recursive=True):
    data = lib.find_asset_data(path)
    if str(data.asset_class_path.asset_name) != "StaticMesh":
        continue
    mesh = data.get_asset()
    if not mesh.get_editor_property("nanite_settings").enabled:
        continue
    slots = [s.material_interface for s in mesh.get_editor_property("static_materials") if s.material_interface]
    if any(not m.get_base_material().get_path_name().startswith("/Game/") for m in slots):
        settings = mesh.get_editor_property("nanite_settings")
        settings.enabled = False
        mesh.set_editor_property("nanite_settings", settings)
        lib.save_loaded_asset(mesh, only_if_is_dirty=False)
        skipped += 1
        continue
    for slot in mesh.get_editor_property("static_materials"):
        mat = slot.material_interface
        base = mat.get_base_material() if mat else None
        if not base or base.get_path_name() in done:
            continue
        done.add(base.get_path_name())
        if not base.get_path_name().startswith("/Game/"):
            continue
        mel.set_material_usage(base, unreal.MaterialUsage.MATUSAGE_NANITE)
        base.set_editor_property("used_with_nanite", True)
        if lib.save_loaded_asset(base, only_if_is_dirty=False):
            fixed += 1
        else:
            unreal.log_error("HSII nanite: could not save %s" % base.get_path_name())
surface = lib.load_asset("/Game/Env/M_Surface")
surface.set_editor_property("used_with_nanite", True)
lib.save_loaded_asset(surface, only_if_is_dirty=False)
unreal.log("HSII nanite: %d flagged and saved, %d meshes set to non-Nanite" % (fixed, skipped))
