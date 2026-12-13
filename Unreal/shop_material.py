import unreal as u
api = u.MaterialEditingLibrary
asset = "/Game/Shop/M_Shop"
if not u.EditorAssetLibrary.does_asset_exist(asset):
    material = u.AssetToolsHelpers.get_asset_tools().create_asset("M_Shop","/Game/Shop",u.Material,u.MaterialFactoryNew())
    def param(name, value, y, pin):
        cls = u.MaterialExpressionVectorParameter if type(value) is u.LinearColor else u.MaterialExpressionScalarParameter
        node = api.create_material_expression(material, cls, -420,y)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value",value)
        if not api.connect_material_property(node,"",pin):
            raise RuntimeError(name)
    param("Tint",u.LinearColor(0.2,0.2,0.2,1),-240,u.MaterialProperty.MP_BASE_COLOR)
    param("Glow",u.LinearColor(0,0,0,1),180,u.MaterialProperty.MP_EMISSIVE_COLOR)
    param("Rough",0.6,0,u.MaterialProperty.MP_ROUGHNESS)
    if not u.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError("Material could not be saved")
u.log("Shop material loaded: "+str(u.EditorAssetLibrary.load_asset(asset)))
