# Test results
- PASS | SHA-256 comparisons on 459 RenPy checkout files and 45 Godot checkout files.
- PASS | MSVC x64 with /W4 /WX built and executed Unreal/Tests/Rules.cpp. Checks 1,000 chime sequences, 40 dial/stage combinations, rotation wrap, relative time allowances, timeout and both exit outcomes. This runs only the shared rule functions.
- FAIL | Project generation and HSIIEditor Win64 Development. Build.bat checks for Engine/Source before invoking UBT. Missing directory confirmed. No game translation unit compiled.
- UNVERIFIED | UnrealEditor-Cmd Python import probe. No verified imported objects.
- NOT RUN | Unreal automation, Blueprint compilation, map and asset validation, PIE, standalone, character, input, collision, interaction, save persistence, transition and packaging checks.
- Evidence on this PC is in Evidence and Unreal/Saved. No rendered screenshots.
- PASS | 180 staged supplementary files compared to backup using SHA-256.
- PASS | Both import scripts parsed with bundled Python 3.13. No Unreal API execution confirmed.

## 2026-12-13 resume 08:07 local
- PASS | UE 5.9 project generation, Evidence/Generate2.txt. Both HSII solution formats exist.
- PASS | Native rule regression, Evidence/Rules2.txt.
- FAIL then PASS | Builds 2 and 3 were denied the default ProgramData UBA cache. Setting UBA_ROOT to Unreal/Saved/UBA resolved the failure. Evidence/Build4.txt confirms HSIIEditor Win64 Development compiled and linked in nine actions. Module at Unreal/Binaries/Win64/UnrealEditor-HSII.dll.
- In progress at this checkpoint | Evidence/BuildGame.txt, Import2.log, Automation.log. Compiling an automation test does not demonstrate that it ran.

## 2026-12-13 08:45 local
- PASS | Win64 Development target compiled twice. Evidence/BuildGame2.txt includes ShopRoute.cpp. Unreal/Binaries/Win64/HSII.exe needs cooked content before use.
- PASS | Unreal loaded 187 assets. Unreal/Saved/AssetImport.json records individual object paths. See ASSET_INVENTORY.md.
- FAIL then PASS | First editor automation startup failed with TNotNull. On retry without -NoShaderCompile, Evidence/Automation/index.json reports Checkpoint and Progression succeeded. No route test in that run.
- PASS | Editor Entry map check found zero warnings and errors. Runtime collision still requires testing.
- PASS | CompileAllBlueprints reported 0 errors and 6 warnings. Zen startup and certificate-store warnings occurred. Project gameplay is native C++.
- FAIL | UAT first cook could not write the shader transfer file under the user profile. In-process compilation retry logged separately to Evidence/Cook2.log.
