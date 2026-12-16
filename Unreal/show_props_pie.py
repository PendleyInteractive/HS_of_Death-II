"""Photograph the imported Poly Haven props in Play In Editor, using the game's AShopPawn Gallery* console commands.
(The editor viewport and scene captures render black in this project; the game's own renderer works.)
Run through Show_Props.bat. Shots land in Saved/Screenshots/WindowsEditor and are copied by the batch."""
import math
import unreal

ROWS = [
    ("1_bedroom", ["GothicBed_01", "old_bed_frame", "vintage_day_bed", "painted_wooden_nightstand", "ClassicNightstand_01", "alarm_clock_01"]),
    ("2_seating", ["WoodenChair_01", "GreenChair_01", "gallinera_chair", "Rockingchair_01", "dining_chair_02", "ArmChair_01", "Sofa_01"]),
    ("3_tables_storage", ["dining_table", "WoodenTable_01", "CoffeeTable_01", "side_table_01", "wooden_bookshelf_worn", "painted_wooden_cabinet_02", "GothicCommode_01"]),
    ("4_small", ["tea_set_01", "brass_goblets", "jug_01", "antique_ceramic_vase_01", "wooden_bowl_01", "vintage_electric_kettle", "book_encyclopedia_set_01", "can_rusted"]),
    ("5_decor_electric", ["vintage_oil_lamp", "desk_lamp_arm_01", "mantel_clock_01", "vintage_radio_transceiver", "cassette_player", "vintage_telephone_wall_clock", "ornate_mirror_01", "hanging_picture_frame_03", "throw_pillows_01", "electric_stove"]),
]
BASE = "/Game/Env/PolyHaven/"
OX = 60000.0   # far from the house and the shop, so nothing else is in frame
BAND = 3000.0
lib = unreal.EditorAssetLibrary
S = {"rows": [], "tick": 0, "built": False, "shots": [], "handle": None, "t0": None}


def main_mesh(pid):
    out = []
    for p in lib.list_assets(BASE + pid, recursive=True):
        a = lib.load_asset(p)
        if isinstance(a, unreal.StaticMesh):
            out.append(a)
    main = [m for m in out if m.get_name().lower() == pid.lower()]
    return (main or out[:1])


def cmd(world, text):
    unreal.SystemLibrary.execute_console_command(world, text)


def gather():
    # EditorAssetLibrary is unavailable once Play In Editor runs, so find the meshes first.
    for row, ids in ROWS:
        items = []
        for pid in ids:
            for mesh in main_mesh(pid):
                bb = mesh.get_bounding_box()
                items.append((mesh.get_path_name(), max(bb.max.x - bb.min.x, bb.max.y - bb.min.y), bb))
        S["rows"].append((row, items))


def build(world):
    cmd(world, "GalleryAdd /Engine/BasicShapes/Plane.Plane %f %f 0 0 400" % (OX, BAND * 2))
    for r, (row, items) in enumerate(S["rows"]):
        y = r * BAND
        unreal.log("HSII props: row %s has %d meshes" % (row, len(items)))
        gap = 35.0
        total = sum(w + gap for _, w, _ in items)
        x = -total / 2
        tall = max([bb.max.z for _, _, bb in items] + [100.0])
        for path, w, bb in items:
            cx = (bb.max.x + bb.min.x) / 2
            cy = (bb.max.y + bb.min.y) / 2
            cmd(world, "GalleryAdd %s %f %f %f 0" % (path, OX + x + w / 2 - cx, y - cy, -bb.min.z))
            x += w + gap
        dist = max(total / 2 / math.tan(math.radians(45)), tall * 1.3) * 1.15
        for lx in (-total / 3, total / 3):
            cmd(world, "GalleryLight %f %f %f 400000 4500" % (OX + lx, y - dist * 0.6, tall + 250))
        S["shots"].append((row, OX, y - dist, tall * 0.45, -3.0, 90.0))
    unreal.log("HSII props: gallery built, %d rows" % len(S["shots"]))


def on_tick(dt):
    S["tick"] += 1
    ue = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = ue.get_game_world()
    if not world or not unreal.GameplayStatics.get_player_pawn(world, 0):
        return
    if S["t0"] is None:
        S["t0"] = S["tick"]
    k = S["tick"] - S["t0"]
    if k == 40 and not S["built"]:
        S["built"] = True
        build(world)
        return
    if k < 160:
        return
    i = (k - 160) // 120
    ph = (k - 160) % 120
    if i >= len(S["shots"]):
        if ph == 30:
            unreal.unregister_slate_post_tick_callback(S["handle"])
            unreal.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")
        return
    row, x, y, z, pitch, yaw = S["shots"][i]
    if ph < 70:
        cmd(world, "GalleryLook %f %f %f %f %f" % (x, y, z, pitch, yaw))
    elif ph == 90:
        cmd(world, "HighResShot 1920x1080")
        unreal.log("HSII props: shot %s" % row)


gather()
lv = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not lv.is_in_play_in_editor():
    lv.editor_request_begin_play()
S["handle"] = unreal.register_slate_post_tick_callback(on_tick)
