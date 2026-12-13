import unreal as u
# The shop builds most set dressing with InstancedStaticMeshComponents. Materials need the
# instanced-mesh usage flag saved on the asset, or cooked builds fall back to the default material.
for path in ["/Game/Shop/M_Shop", "/Game/Shop/M_Picture"]:
    m = u.EditorAssetLibrary.load_asset(path)
    if not m:
        raise RuntimeError("Missing " + path)
    before = m.get_editor_property("used_with_instanced_static_meshes")
    m.set_editor_property("used_with_instanced_static_meshes", True)
    u.MaterialEditingLibrary.recompile_material(m)
    if not u.EditorAssetLibrary.save_loaded_asset(m, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + path)
    u.log("HSII_USAGE %s instanced %s -> %s" % (path, before, m.get_editor_property("used_with_instanced_static_meshes")))
