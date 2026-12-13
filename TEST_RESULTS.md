# Test results
- PASS | SHA-256 comparisons on 459 RenPy checkout files and 45 Godot checkout files.
- PASS | MSVC x64 with /W4 /WX built and executed Unreal/Tests/Rules.cpp. Checks 1,000 chime sequences, 40 dial/stage combinations, rotation wrap, relative time allowances, timeout and both exit outcomes. This runs only the shared rule functions.
- FAIL | Project generation and HSIIEditor Win64 Development. Build.bat checks for Engine/Source before invoking UBT. Missing directory confirmed. No game translation unit compiled.
- UNVERIFIED | UnrealEditor-Cmd Python import probe. No verified imported objects.
- NOT RUN | Unreal automation, Blueprint compilation, map and asset validation, PIE, standalone, character, input, collision, interaction, save persistence, transition and packaging checks.
- Evidence on this PC is in Evidence and Unreal/Saved. No rendered screenshots.
- PASS | 180 staged supplementary files compared to backup using SHA-256.
- PASS | Both import scripts parsed with bundled Python 3.13. No Unreal API execution confirmed.
