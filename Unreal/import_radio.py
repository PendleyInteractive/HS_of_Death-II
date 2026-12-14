"""Import the single Blender radio without replacing any existing assets."""
from pathlib import Path
import unreal

source = Path(__file__).resolve().parent / "Saved" / "Radio" / "SM_ValveRadio.fbx"
destination = "/Game/Env/Props"
asset = destination + "/" + source.stem
if unreal.EditorAssetLibrary.does_asset_exist(asset):
    raise RuntimeError("An existing radio must be reviewed before replacing it")
if not source.is_file():
    raise FileNotFoundError(source)

options = unreal.FbxImportUI()
options.import_mesh = True
options.import_materials = False
options.import_textures = False
options.import_as_skeletal = False
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.generate_lightmap_u_vs = False
options.static_mesh_import_data.auto_generate_collision = False
task = unreal.AssetImportTask()
task.filename = str(source)
task.destination_path = destination
task.automated = True
task.replace_existing = False
task.save = True
task.options = options
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh = unreal.EditorAssetLibrary.load_asset(asset)
if not isinstance(mesh, unreal.StaticMesh):
    raise RuntimeError("Missing radio static mesh")
slots = mesh.get_editor_property("static_materials")
unreal.log("HSII radio imported with %s material slots" % len(slots))
if len(slots) < 5:
    raise RuntimeError("Radio lost its material assignments")
