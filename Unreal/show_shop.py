import unreal
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not level.is_in_play_in_editor():
    unreal.log("HSII: requesting live Play In Editor")
    level.editor_request_begin_play()

# Capture only the game viewport, never the desktop.
def capture_after_start():
    import unreal
    ticks = [0]
    handle = []
    def capture(dt):
        ticks[0] += 1
        if ticks[0] > 1800:
            unreal.unregister_slate_post_tick_callback(handle[0])
            return
        if ticks[0] < 100:
            return
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        if world and unreal.GameplayStatics.get_player_pawn(world, 0):
            unreal.unregister_slate_post_tick_callback(handle[0])
            unreal.SystemLibrary.execute_console_command(world, "Shot")
            unreal.log("HSII: requested PIE viewport screenshot")
    handle.append(unreal.register_slate_post_tick_callback(capture))
    unreal._hsii_viewport_capture = capture
capture_after_start()
