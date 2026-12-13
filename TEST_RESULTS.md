# Validation record | December 13, 2026

Paths below are relative to the project root. Evidence stays local. Read the performance report for resolution-specific results.

## Passed

| Check | Result and evidence |
|---|---|
| Backups | All 459 RenPy and 45 Godot files matched their copied SHA-256 hashes. Verified 180 additional staged sources. |
| Project generation | UE 5.9 generated both solution formats. Evidence/Generate2.txt |
| Editor C++ | Initial HSIIEditor Win64 Development build succeeded. Evidence/Build4.txt |
| Native tests | Unreal/Tests/Rules.cpp passed under MSVC. Includes 1,000 chime sequences and 40 dial/stage combinations. Evidence/Rules2.txt |
| Editor automation | Both Checkpoint and Progression passed after the startup retry. Evidence/Automation/index.json |
| Entry map | Zero errors and warnings on startup map check. No authored project map. Runtime geometry is outside this check. |
| Play In Editor | The user started PIE with ShopMode, confirmed in Unreal/Saved/Logs/HSII.log at 08:48:55 local. Earlier module only. No assertion that the entire route passed in PIE. |
| Asset import | 187 successful object loads. Evidence/Import187.json |
| Blueprint compiler | Exit 0, zero errors and six warnings. Includes engine Blueprints. The shop itself is C++. Evidence/CompileAllBlueprints.log |
| Asset validation | Exit 0, zero errors and one warning. Two validators each checked 187 packages. This ran before M_Shop was added. Evidence/DataValidation.log |
| Win64 Development | UnrealBuildTool compiled the updated route and game. Evidence/BuildGame4.txt and BuildGame5.txt |
| Cook and archive | Evidence/Package6.txt records the full cook. The geometry optimization only changed C++, so Package7.txt reused that cook and restaged the updated binary. Both archives succeeded. |

## Playable sequence

The test sends keyboard and gamepad events to a real player controller. It enters the menu and opening, walks forward, toggles the light, checks the door blocks a visibility trace, collects the card, opens the evidence panel, saves, moves and reloads. Both keeper replies, incorrect and correct chimes and dial settings, the door opening, a real countdown expiry, automatic retry and both exits are exercised. Separate temporary save slots isolate each run.

Station changes use scripted positioning. The route does not establish unobstructed traversal of every path. These are synthetic controller events, not a physical gamepad check. The test does not assess the quality of movement animation, narrative or audio. Benchmark runs mute the game. The HTML template is missing from packaged automation, so use Report/index.json and Game.log for individual results.

## Failures and repairs

- Missing Engine/Source stopped initial generation. Restored before the resumed run.
- The default Accelerator directory was unwritable. UBA_ROOT now points to Unreal/Saved/UBA.
- First NullRHI automation attempt failed at TNotNull during startup. Retrying without NoShaderCompile and without restoring editor tabs worked.
- The first cook failed writing a shader transfer file. Compiling shaders in process worked. The Zen server switched cache directories when the user's editor opened. Later runs used the live localhost:8558 service without restarting it.
- F5 originally enabled Shader Complexity and F9 made debug screenshots. Removed those inherited shortcuts from the project input settings. Subsequent game logs no longer showed that view mode.
- Light and title spacing were adjusted after visual review. A shadow job queue overflow in the earlier 1440p run led to instancing decorative geometry and reducing shadow casters.

## Still open

Current editor rebuild, final PIE automation, full physical controls, interactive settings, transition soak, audio listening, VRM conversion and visual character checks, long-run memory and streaming validation, and Shipping sign-off remain outstanding.

## Final launcher check on 2026-12-13

CornerShopOptimized/Windows/HSII.exe completed HSII.Shop.Route with Success and exit 0. Evidence/Rendered/Game.log and Evidence/Rendered/Report/index.json survived the missing HTML template error. Reviewed ScreenShot00005.png (placeholder player at the door) and ScreenShot00007.png (timed escape and heartbeat caption) in Evidence/Rendered. All four profiled runs passed the route. See PERFORMANCE_REPORT.md for limits.
