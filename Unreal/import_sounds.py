"""Import the original HS of Death II sound set (Tools/audio/make_sounds.py -> Unreal/Saved/Sounds2) into /Game/Audio2.
Run: UnrealEditor-Cmd.exe HSII.uproject -run=pythonscript -script=<this file> -unattended -nullrhi"""
from pathlib import Path
import unreal

SRC = Path(__file__).resolve().parent / "Saved" / "Sounds2"
DEST = "/Game/Audio2"
files = sorted(SRC.glob("h2_*.wav"))
if not files:
    raise FileNotFoundError(SRC)
tasks = []
for wav in files:
    task = unreal.AssetImportTask()
    task.filename = str(wav)
    task.destination_path = DEST
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
count = 0
for task in tasks:
    for path in task.imported_object_paths:
        sound = unreal.EditorAssetLibrary.load_asset(path)
        if not isinstance(sound, unreal.SoundWave):
            raise RuntimeError("Not a sound wave: " + path)
        # The player's own footsteps loop while walking.
        if "footsteps_normal" in path:
            sound.set_editor_property("looping", True)
            unreal.EditorAssetLibrary.save_loaded_asset(sound)
        count += 1
unreal.log("HSII_SOUNDS imported %d of %d" % (count, len(files)))
if count != len(files):
    raise RuntimeError("Sound import incomplete")
