import unreal as u
# M_Invisible: a masked material that draws nothing. Shop.cpp's Hang puts it on scanned picture frames' glass,
# whose translucent glTF glass rendered as a black sheet over the painting.
api, lib = u.MaterialEditingLibrary, u.EditorAssetLibrary
path = "/Game/Env/M_Invisible"
if not lib.does_asset_exist(path):
    m = u.AssetToolsHelpers.get_asset_tools().create_asset("M_Invisible", "/Game/Env", u.Material, u.MaterialFactoryNew())
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    m.set_editor_property("used_with_nanite", True)
    zero = api.create_material_expression(m, u.MaterialExpressionConstant, -300, 0)
    zero.set_editor_property("r", 0.0)
    if not api.connect_material_property(zero, "", u.MaterialProperty.MP_OPACITY_MASK):
        raise RuntimeError("mask")
    api.recompile_material(m)
    if not lib.save_loaded_asset(m, only_if_is_dirty=False):
        raise RuntimeError("save")
open(u.Paths.project_saved_dir() + "invisible.txt", "w").write(str(lib.does_asset_exist(path)))
