import unreal as u
# M_Picture: an unlit-looking textured surface for in-world photographs and posters.
# Parameters: Art (texture), Dim (scalar brightness of the emissive copy).
api = u.MaterialEditingLibrary
asset = "/Game/Shop/M_Picture"
if not u.EditorAssetLibrary.does_asset_exist(asset):
    material = u.AssetToolsHelpers.get_asset_tools().create_asset("M_Picture", "/Game/Shop", u.Material, u.MaterialFactoryNew())
    tex = api.create_material_expression(material, u.MaterialExpressionTextureSampleParameter2D, -600, 0)
    tex.set_editor_property("parameter_name", "Art")
    tex.set_editor_property("texture", u.load_asset("/Game/Archive/game/images/bg/LibraryStudyArea_Night1"))
    dim = api.create_material_expression(material, u.MaterialExpressionScalarParameter, -600, 260)
    dim.set_editor_property("parameter_name", "Dim")
    dim.set_editor_property("default_value", 0.35)
    mul = api.create_material_expression(material, u.MaterialExpressionMultiply, -300, 200)
    if not api.connect_material_expressions(tex, "RGB", mul, "A"): raise RuntimeError("mul A")
    if not api.connect_material_expressions(dim, "", mul, "B"): raise RuntimeError("mul B")
    if not api.connect_material_property(tex, "RGB", u.MaterialProperty.MP_BASE_COLOR): raise RuntimeError("base")
    if not api.connect_material_property(mul, "", u.MaterialProperty.MP_EMISSIVE_COLOR): raise RuntimeError("emissive")
    rough = api.create_material_expression(material, u.MaterialExpressionConstant, -300, 420)
    rough.set_editor_property("r", 0.85)
    if not api.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS): raise RuntimeError("rough")
    api.recompile_material(material)
    if not u.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError("Material could not be saved")
u.log("Picture material loaded: " + str(u.EditorAssetLibrary.load_asset(asset)))
