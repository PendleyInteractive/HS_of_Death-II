"""Import the German Shepherd (RetroStyle Games, Fab Standard License; see CREDITS.md) into /Game/Env/Creatures/Dog.

Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
Source: LocalSources/Fab/GermanShepherd/extracted/{Mesh,Animations,Textures}.
Makes SK_GermanShepherd (+ its skeleton), one AnimSequence per animation FBX named A_Dog_<Action>,
and M_Dog built from the pack's three textures (base colour, normal, roughness).
"""
import glob
import os
import re

import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SRC = os.path.join(ROOT, "LocalSources", "Fab", "GermanShepherd", "extracted")
DEST = "/Game/Env/Creatures/Dog"
lib = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary


def log(msg):
    unreal.log("HSII dog: " + msg)


def run(path, dest, pipeline=None):
    """Import one file with Interchange; return the asset paths now in dest."""
    params = unreal.ImportAssetParameters()
    params.is_automated = True
    if pipeline is not None:
        params.override_pipelines.append(unreal.SoftObjectPath(pipeline.get_path_name()))
    src = unreal.InterchangeManager.create_source_data(path)
    unreal.InterchangeManager.get_interchange_manager_scripted().import_asset(dest, src, params)
    return lib.list_assets(dest, recursive=True)


def assets_of(folder, cls):
    return [p.split(".")[0] for p in lib.list_assets(folder, recursive=True) if isinstance(lib.load_asset(p), cls)]


if lib.does_directory_exist(DEST):
    lib.delete_directory(DEST)

# 1. The mesh (with its skeleton and physics asset).
run(os.path.join(SRC, "Mesh", "SK_GermanShepherd_01.fbx"), DEST + "/Mesh")
meshes = assets_of(DEST + "/Mesh", unreal.SkeletalMesh)
skels = assets_of(DEST + "/Mesh", unreal.Skeleton)
log("mesh %s skeleton %s" % (meshes, skels))
if len(meshes) != 1 or len(skels) != 1:
    raise RuntimeError("expected one skeletal mesh and one skeleton")
mesh = lib.load_asset(meshes[0])
skel = lib.load_asset(skels[0])
lib.rename_asset(meshes[0], DEST + "/SK_GermanShepherd")
mesh = lib.load_asset(DEST + "/SK_GermanShepherd")

# 2. Animations, bound to that skeleton (no extra meshes).
pipe = unreal.InterchangeGenericAssetsPipeline()
common = pipe.get_editor_property("common_skeletal_meshes_and_animations_properties")
common.set_editor_property("skeleton", skel)
common.set_editor_property("import_only_animations", True)
anims = {}
for path in sorted(glob.glob(os.path.join(SRC, "Animations", "*.fbx"))):
    base = os.path.splitext(os.path.basename(path))[0]
    if "test" in base:
        continue  # "Run Loop_v01 test" duplicates "Run Loop_v01"
    action = re.sub(r"^1 type_|_v01$", "", base).replace(" ", "").replace("_", "")
    work = DEST + "/Anim/" + action
    run(path, work, pipe)
    seqs = assets_of(work, unreal.AnimSequence)
    stray = assets_of(work, unreal.SkeletalMesh) + assets_of(work, unreal.Skeleton)
    for s in stray:
        lib.delete_asset(s)
    if len(seqs) != 1:
        unreal.log_error("HSII dog: %s gave %s" % (base, seqs))
        continue
    target = DEST + "/A_Dog_" + action
    lib.rename_asset(seqs[0], target)
    seq = lib.load_asset(target)
    ok = seq.get_editor_property("skeleton") == skel
    anims[action] = target
    log("anim %s length=%.2fs skeleton_ok=%s stray=%d" % (target, seq.get_play_length(), ok, len(stray)))

# 3. Material from the pack's textures (the FBX does not carry them).
tex = {}
for key, suffix in (("base", "B"), ("normal", "N"), ("rough", "R")):
    task = unreal.AssetImportTask()
    task.filename = os.path.join(SRC, "Textures", "T_GermanShepherd_%s.png" % suffix)
    task.destination_path = DEST + "/Textures"
    task.automated = True
    task.replace_existing = True
    task.save = True
    tools.import_asset_tasks([task])
    t = lib.load_asset(DEST + "/Textures/T_GermanShepherd_" + suffix)
    if key == "normal":
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        t.set_editor_property("srgb", False)
    if key == "rough":
        t.set_editor_property("srgb", False)
    t.set_editor_property("max_texture_size", 1024)
    tex[key] = t
def make_material(name, masked):
    """Body (opaque) or fur cards (masked by the base colour's alpha). The game assigns them to slots 0 and 1."""
    mat = tools.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    base = None
    for i, (key, prop, stype) in enumerate((("base", unreal.MaterialProperty.MP_BASE_COLOR, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR),
                                            ("normal", unreal.MaterialProperty.MP_NORMAL, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL),
                                            ("rough", unreal.MaterialProperty.MP_ROUGHNESS, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))):
        node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, i * 250)
        node.set_editor_property("texture", tex[key])
        node.set_editor_property("sampler_type", stype)
        mel.connect_material_property(node, "R" if key == "rough" else "RGB", prop)
        if key == "base":
            base = node
    if masked:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        mat.set_editor_property("two_sided", True)
        mel.connect_material_property(base, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    mat.set_editor_property("used_with_skeletal_mesh", True)
    mel.recompile_material(mat)
    return mat


body = make_material("M_Dog", False)
fur = make_material("M_DogFur", True)
mesh.modify()
mats = mesh.get_editor_property("materials")
for i, m in enumerate(mats):
    m.set_editor_property("material_interface", fur if "Transparent" in str(m.get_editor_property("material_slot_name")) else body)
mesh.set_editor_property("materials", mats)

bb = mesh.get_bounds().box_extent
log("SK_GermanShepherd extent=(%.1f %.1f %.1f) cm slots=%d anims=%s" % (bb.x * 2, bb.y * 2, bb.z * 2, len(mats), sorted(anims)))
lib.save_directory(DEST, only_if_is_dirty=False, recursive=True)
log("done")
