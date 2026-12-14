import unreal as u
# Shadow cost: the house is built from hundreds of scaled engine cubes and Blender props. As non-Nanite
# meshes they overflowed the virtual shadow map's non-Nanite marking queue during the house route.
# This makes Nanite copies of the three basic shapes in /Game/Env/Shapes, enables Nanite on the
# Blender props, and sets the Nanite usage flag on the game's materials so cooked builds keep them.
# Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
lib = u.EditorAssetLibrary
DEST = "/Game/Env/Shapes"


def nanite(mesh, path):
    settings = mesh.get_editor_property("nanite_settings")
    before = settings.get_editor_property("enabled")
    settings.set_editor_property("enabled", True)
    mesh.set_editor_property("nanite_settings", settings)
    if not lib.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + path)
    u.log("HSII_NANITE %s %s -> True" % (path, before))


for name in ["Cube", "Sphere", "Cylinder"]:
    src = "/Engine/BasicShapes/%s" % name
    dst = "%s/SM_%s" % (DEST, name)
    if not lib.does_asset_exist(dst):
        if not lib.duplicate_asset(src, dst):
            raise RuntimeError("Could not duplicate " + src)
    nanite(lib.load_asset(dst), dst)

for path in lib.list_assets("/Game/Env/Props", recursive=False, include_folder=False):
    asset = lib.load_asset(path)
    if isinstance(asset, u.StaticMesh):
        nanite(asset, path)

for path in ["/Game/Shop/M_Shop", "/Game/Shop/M_Picture", "/Game/Env/M_Surface"]:
    m = lib.load_asset(path)
    if not m:
        raise RuntimeError("Missing " + path)
    u.log("HSII_BLEND %s %s" % (path, m.get_editor_property("blend_mode")))
    m.set_editor_property("used_with_nanite", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    u.MaterialEditingLibrary.recompile_material(m)
    if not lib.save_loaded_asset(m, only_if_is_dirty=False):
        raise RuntimeError("Could not save " + path)
    u.log("HSII_USAGE %s nanite %s" % (path, m.get_editor_property("used_with_nanite")))
u.log("HSII_NANITE done")
