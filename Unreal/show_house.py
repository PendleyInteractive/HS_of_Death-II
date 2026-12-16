"""Photograph a few spots inside the house (Play In Editor, GalleryLook console command)."""
import unreal
Y = 20000.0
VIEWS = [("up_start", 650, Y + 250, 432, -5, -120), ("hall", 0, Y - 80, 110, -3, 90), ("hall_back", 0, Y + 80, 110, -3, -90),
         ("dining", -50, Y + 150, 110, -5, 90), ("up_hall", 300, Y, 432, -3, 180), ("lounge", 500, Y + 330, 110, -5, 0)]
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
