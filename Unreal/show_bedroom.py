"""Photograph a few spots inside the house (Play In Editor, GalleryLook console command)."""
import unreal
Y = 20000.0
VIEWS = [("door", 525, Y + 150, 425, -8, 60), ("corner_w", 260, Y + 560, 425, -8, -35), ("bed_side", 420, Y + 200, 425, -10, 20), ("east_wall", 350, Y + 330, 400, -4, 0), ("south_wall", 560, Y + 560, 400, -4, -100), ("west_wall", 760, Y + 330, 400, -4, 180)]
S = {"tick": 0, "t0": None, "handle": None}


def on_tick(dt):
    S["tick"] += 1
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if not world or not unreal.GameplayStatics.get_player_pawn(world, 0):
        return
    if S["t0"] is None:
        S["t0"] = S["tick"]
    k = S["tick"] - S["t0"] - 60
    if k < 0:
        return
    i, ph = k // 100, k % 100
    if i >= len(VIEWS):
        unreal.unregister_slate_post_tick_callback(S["handle"])
        unreal.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")
        return
    n, x, y, z, p, yaw = VIEWS[i]
    if ph < 60:
        unreal.SystemLibrary.execute_console_command(world, "GalleryLook %f %f %f %f %f" % (x, y, z, p, yaw))
    elif ph == 80:
        unreal.SystemLibrary.execute_console_command(world, "HighResShot 1920x1080")
        unreal.log("HSII house: shot %s" % n)


lv = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not lv.is_in_play_in_editor():
    lv.editor_request_begin_play()
S["handle"] = unreal.register_slate_post_tick_callback(on_tick)
