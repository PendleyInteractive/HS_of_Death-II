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

## Gameplay pass and VRM4U on 2026-12-13 (Claude Code, after the editor was closed)

| Check | Result and evidence |
|---|---|
| VRM4U archive | Direct download. SHA256 48F6A29C...8BE matches the pin. Installed by Install_VRM4U.ps1. Plugin BuildId 61469031 equals the engine's. |
| Editor build | HSIIEditor plus all VRM4U modules compiled. Deprecation warnings only. Evidence/Build5.txt |
| Plugin load | All eight VRM4U modules load in UnrealEditor-Cmd. Evidence/Automation2/Editor.log |
| Native rules | Pass, including new pursuer-speed, catch-range and dialogue-choice checks. Evidence/RunTests4.txt |
| Blueprint compiler | 0 errors, 156 warnings. All new warnings are VRM4U API deprecations. A local patch removed VRM4U's self-test runner registration, which had logged the only error. |
| Data validation | 699 assets. One error and 94 warnings, all in VRM4U's bundled /VRM4U/ sample content (RIG_VRoidSimple soft-references the missing /Engine/EngineMeshes/Humanoid). Run_Tests.bat now fails only on errors outside /VRM4U/. Evidence/DataValidation2.log |
| Editor automation | Checkpoint, Progression and Route (33 s, PIE) succeeded. Evidence/Automation2/index.json |
| Packaged Development | New archive Unreal/Builds/CornerShopV2 with a full cook. Evidence/Package8.txt. Two C++-only restages: Package9.txt and Package10.txt. |
| Packaged route | HSII.Shop.Route succeeded at 1280x720 rendered offscreen, three times: Evidence/RenderedV2, RenderedV2b, RenderedV2c. |

The route now also covers the numbered keeper dialogue (show, and ask then hide via D-pad), receipt pickup and inspection, pause, settings navigation from pause, the pursuer appearing, death by the pursuer and retry from checkpoint, and both endings.

Reviewed screenshots: dialogue menu (RenderedV2/ScreenShot00006), death screen "It was right behind you" (RenderedV2b/ScreenShot00018), and the trusted ending with the receipt consequence line (RenderedV2b/ScreenShot00013). The pursuer is very dark. In RenderedV2c/ScreenShot00028 only its red eyes are visible beyond the player at the door.

Limits: synthetic input, as before. Settings persistence across a full restart was not separately tested. The route saves the settings slot and then deletes it. The 1.5 s emergence delay was added after a capture showed the hide-branch pursuer reaching a player standing at the dial in under a second. Not yet profiled at 1080p, 1440p or 4K.

## Flat, street, school library and background art on 2026-12-13 (Claude Code)

| Check | Result and evidence |
|---|---|
| Material fix | M_Shop and the new M_Picture lacked the instanced-static-mesh usage flag. Earlier cooked builds drew every instanced prop with the default material. Unreal/material_usage.py set the flag (Evidence/MaterialUsage.log). The warning is gone, and RenderedV3/ScreenShot00037 shows coloured pipes and fixtures. |
| Run_Tests.bat | Exit 0. Blueprints have 0 errors. Project content validation passes (the only error is the known VRM4U sample). Checkpoint, Progression and Route all succeed. Route takes 46.6 s in PIE. Evidence/RunTests7.txt and Evidence/Automation3.json |
| Packaged CornerShopV2 | Full re-cook (Evidence/Package11.txt), then C++-only restages (Package12 and 13). The route succeeded in RenderedV3, V3b and V3c. |

The route now also checks the following: start in the bedroom, answer the phone, the apparition appears at the front door after the hall light fails and vanishes when the torch finds it, the front door leads to the street with its art card, the corner shop is locked before the photograph, the school gate leads to the library, the photograph is inspected, and the player returns to the street and enters the shop.

Reviewed screenshots:
- Bedroom with the hallway beyond (V3c/ScreenShot00066).
- Red eyes of the apparition at the end of the dark hall (V3c/ScreenShot00067).
- Sepia street card "THE STREET / forty-one doors" (V3/ScreenShot00034).
- Photograph inspection showing the sepia kitchen (V3/ScreenShot00035).
- Ending over the night apartment (V3/ScreenShot00038).
- Shop interior with the material fix (V3b/ScreenShot00053).

A capture showed the library card persisting into the shop. That was fixed, and V3b/ScreenShot00053 confirms it.

Not verified: the street and library 3D geometry is hidden behind the arrival cards in every capture. Profiling has not been repeated since these areas were added.

## House scares, window, library shelves and geometry captures on 2026-12-13 (Claude Code)

| Check | Result and evidence |
|---|---|
| Run_Tests.bat | Exit 0. Checkpoint, Progression and Route succeed. Route takes 70.5 s in PIE. Evidence/RunTests9.txt and Evidence/Automation4.json |
| Packaged CornerShopV2 | C++-only restages (Package14 to 17). The route succeeded in RenderedV4, V4c and V4d. |
| Failure found and fixed | RenderedV4b failed at "Chair still while watched". The chair trigger radius reached into the hallway. The trigger is now bounded to the kitchen room. |

New route checks:
- With the TV on, a figure stands in the living-room corner. It is gone when looked at directly.
- The kitchen chair stays put while watched and is pulled out once the player turns away.
- Breathing plays in the bedroom after the apparition.
- The street and library arrival cards fade (CardTime reaches 0).

Reviewed packaged screenshots:
- Corner figure in the doorway beside the TV (V4c/ScreenShot00137).
- Bedroom window framing the street art, with the breathing caption (V4c/ScreenShot00139).
- Street geometry after the card fades: houses, red doors, streetlamps and road markings (V4/ScreenShot00088).
- Library with shelves and books in navy, rust and ivory (V4d/ScreenShot00169).
- Kitchen with the chair-scrape caption (V4/ScreenShot00086). The moved chair is hidden behind the table in this capture.

Limits: synthetic input. The kitchen chair's new position was checked by coordinates, not seen in a capture. No profiling since these changes.

## First person and jump scares on 2026-12-13 (Claude Code)

| Check | Result and evidence |
|---|---|
| Run_Tests.bat | Exit 0. Checkpoint, Progression and Route succeed. Route takes 81.8 s in PIE. Evidence/RunTests11.txt and Evidence/Automation5.json |
| Packaged CornerShopV2 | C++-only restage (Package20). The route succeeded in RenderedV6 in 80.9 s. |

The camera is now first person: eye height about 160 cm, head bob, a phone torch with a phone prop, and a centre dot. The player's placeholder body is hidden from the player's own view.

Jump-scare system: a figure rushes from 2.6 m to 55 cm in 0.22 s and holds. It plays a 2D stinger, a camera jolt, an FOV punch and a white-then-red flash. With Steady on, the jolt is off and the flash is dimmed.

The route checks four placements: turning to the breathing in the bedroom, the street lamps cutting out at X>1800, the library exit after the photograph, and death (the scare, then the death screen 0.8 s later).

Reviewed packaged screenshots:
- First-person hallway with the phone torch (ScreenShot00219).
- Bedroom scare (00224).
- Street scare (00227).
- Library scare (00230).

Not verified: the death scare itself was not captured. Only the death screen afterwards was. Audio was disabled in the automated runs (-nosound), so the stinger was not heard.
## Library hunt: hide, hold breath, torch stun on 2026-12-13 (Claude Code)

| Check | Result and evidence |
|---|---|
| Rules.bat | PASS. New checks 13 to 19 cover noise, hearing, breath (6 s), stun (3 s), and hunter speed between walking and running. |
| Run_Tests.bat | Exit 0. Route takes 89.7 s in PIE. Evidence/RunTests13.txt and Evidence/Automation6.json |
| Packaged CornerShopV2 | Package21. The route succeeded in RenderedV7 in 88.9 s. |
| Failure found and fixed | RunTests12 failed. The torch now toggles on release and overloads on a 0.8 s hold. A route wait after a torch tap counted as a hold and overloaded the torch, so the apparition could not be lit. The route was fixed, and New Game now also resets the torch. |

Route checks:
- The hunt begins after the library exit scare, and the exit is locked.
- The player can hide under a table and hold breath (BreathHeld > 0.5 with no gasp).
- The player can come out of hiding.
- Overloading the torch while facing the hunter within 7 m stuns it.
- The hunt ends and the door opens.

Reviewed packaged screenshots: hidden with the breath bar (RenderedV7 ScreenShot00264), and the hunter's eyes after the stun (00265). Both are very dark, and the breath bar overlaps the prompt line.

Not verified: being caught while hidden after a gasp, and a full 25 s survival without the test shortcut (the route sets HuntClock to 0.05 s after the stun). Hunter sight was not tested on its own.
## Story scenes from the Ren'Py scripts on 2026-12-13 (Claude Code)

Tools/rpy_to_story.py converts LocalSources/game/*.rpy into Unreal/Content/Story/story.json: 43 scenes, 748 ops. That file is git-ignored because it holds unpublished text. story.example.json is a committed placeholder. The Story folder is staged as non-UFS, so packaged builds read it.

| Check | Result and evidence |
|---|---|
| Run_Tests.bat | Exit 0. Route takes 131.3 s in PIE. Evidence/RunTests14.txt and Evidence/Automation7.json |
| Packaged CornerShopV2 | Package22. The log shows "Story: loaded 43 scenes". The route succeeded in RenderedV8 in 130.3 s. |

The route plays three scenes through to the end, taking the first option at menus, and checks that each is recorded as seen:
- hs2_frame, on answering the phone.
- s_kitchen, after putting the photograph away.
- s_corner_shop, on entering the shop.

Reviewed packaged screenshot: the frame scene, with its narrator line over the dimmed bedroom (RenderedV8 ScreenShot00290).

Not verified:
- Scene audio, because automated runs use -nosound.
- Choices other than the first option.
- The placeholder file path, because every test run had the local story.json.
## Blender-modelled flat and street on 2026-12-13 (Claude Code)

Tools/blender/flat_props.py and street_props.py run in headless Blender 5.3.1 and export 16 meshes (furniture, a sash window, a door, a terraced house front and a street lamp). Unreal/import_props.py imports them into /Game/Env/Props, and that folder is always cooked. The game maps each material slot name to its own paints. If a prop is missing, the old box is used instead.

| Check | Result |
|---|---|
| Import | 16 imported, 0 errors (Saved/Logs/ImportProps2.log) |
| Run_Tests.bat | Exit 0. Route 131.2 s. Evidence/RunTests15.txt |
| Packaged full cook | Package23 exit 0. The route succeeded in RenderedV9 in 130.3 s, with no "prop missing" warnings. |

Reviewed packaged screenshots:
- The hallway with the pendant and the front door (329).
- The kitchen chair scare with the modelled chair (333).
- The street of houses with lit windows and lamp posts (337).
## The House: Visage-style mode, on 2026-12-13 (Claude Code)

New game now starts "The House", a three-floor house at y≈20000. The old route is under P on the menu.

Systems:
- Sanity drains in the dark, light holds it, and pills restore it. Low sanity adds vignette, grain, fringe and desaturation, and brings in a heartbeat.
- The phone torch runs on a battery and can be overloaded.
- 14 rooms with switchable bulbs that can blow, and a fuse that can trip.
- 10 hinged doors.
- A scare director with 9 event types, weighted by sanity tier.
- Hunts start below 20 sanity. You hide in one of 3 wardrobes and hold your breath. A torch overload stuns the hunter.
- Saving happens only at the 3 candles.

Chapter one runs: answer the phone, the fuse trips, reset it in the basement, then put the photograph, the card and the key in the drawer.

Graphics:
- Textures are baked in Blender and applied with the world-aligned M_Surface material, across all areas.
- Lamps and the torch cast shadows. The player's hidden body no longer shadows the torch.
- Volumetric fog and a film look.
- Torch intensity raised from 1100 to 4500.

| Check | Result |
|---|---|
| Rules.bat | PASS (checks 20-28 added) |
| Run_Tests.bat | Exit 0. House.Route 38.8 s, Shop.Route 131.3 s. Evidence/RunTests18.txt and Automation8.json |
| Packaged, full cook | Package25 and RenderedV11: all routes succeeded, with no material-usage fallback. Package26 (torch) and RenderedV12: House.Route succeeded in 38.0 s. |

Reviewed packaged screenshots:
- The lit bedroom with wallpaper, carpet, shadows and window (V11 371).
- The torch on the bedroom wall (V12 434).
- The peeking figure's eyes in the dark (V11 387).
- The death scare (V12 442).

Not verified:
- Audio.
- Real play-feel and difficulty balance.
- The hunter routing around walls (it drifts through them).

Realism is still limited by the procedural assets. Scanned Fab or Megascans assets need to be added from the user's account.
## Final launcher check on 2026-12-13

CornerShopOptimized/Windows/HSII.exe completed HSII.Shop.Route with Success and exit 0. Evidence/Rendered/Game.log and Evidence/Rendered/Report/index.json survived the missing HTML template error. Reviewed ScreenShot00005.png (placeholder player at the door) and ScreenShot00007.png (timed escape and heartbeat caption) in Evidence/Rendered. All four profiled runs passed the route. See PERFORMANCE_REPORT.md for limits.

## SSD verification | 2026-12-13

C:\Users\young\Documents\UnrealDev\HS_of_Death_II is the active project. Evidence below resides in Evidence/House13 there. The older D: editor compile was cancelled after the SSD migration. The D: copy contains the earlier source.

- Project generation succeeded (SSDGenerate.txt). Native rules passed (SSDRules.txt). Initial UBA resource and response file errors were resolved with local compilation in the project launchers. Editor target and Blender radio import passed (SSDImport2.txt and RadioImport.log, five material slots).
- Blueprint compilation reported zero errors and 157 warnings. Data validation flagged the existing missing Humanoid reference in VRM4U's sample RIG_VRoidSimple. No other asset check errors were reported (SSDTests.txt, DataValidation.log).
- The initial graphics launch could not write to the shader worker folder (ShaderFailure.log). Retried with in-process compilation. Both automation runs exited 0. All four tests passed with NullRHI (LogicReport/index.json), then with graphics (EditorAutomation.json, EditorAutomation.log). The graphics run logged a concurrent editor MCP listener port conflict and EOS networking errors. No visual or audio conclusions follow from automation success.
- House.Route took 80.14 seconds headless and 87.60 with graphics. It exercises the closed kitchen threshold, checks two cross-floor waypoint lists, tests chapter one, rejects 000, enters the correct table count, goes to the library and shop, and solves the reversed sequence. Shop.Route took 131.82 and 131.40 seconds. Shop.Checkpoint and Shop.Progression passed in both runs. The gameplay tests inject input events and teleport between stations. They do not establish unrestricted traversal, hardware controls or final character appearance.
- First Windows cook reported Zen commit errors when a concurrent editor exited. The build script now lets UAT manage Zen rather than depending on a separate editor's server.

## Lighting and Windows regression | 2026-12-13

The first room sweep (Evidence/HouseSurvey-20261213-195257) found an overbright phone and very dark hall and stairwell. The torch automation started from inconsistent visibility and held F for about 520 ms, exceeding the 400 ms limit. The test now explicitly starts with the light off and releases on the next 120 ms update. The beam starts ahead of the phone, aims down, spreads wider and lights the floor more strongly. The screen is dimmer. Non-colliding decorative boxes do not cast shadows.

I inspected the paired lit and torch views of all fourteen rooms in both surveys. The side-by-side sheets in Evidence/House13/Survey0.png and Survey1.png show the original pass. FinalRooms0.png and FinalRooms1.png show the lighting revision (Evidence/HouseSurvey-20261213-200228). The kitchen radio, cups and dining table clutter are visible. The revised torch reveals the hallway floor and stairs. The landing door catches strong light, and the basement remains deliberately dark. There are still bare rooms and placeholder furnishings.

Run_Tests.bat exited 0 with the corrected test. All four editor tests passed (Evidence/House13/VerifiedEditor.json, VerifiedEditor.log, VerifiedTests.txt). The second Windows run passed House.Route and Shop.Route, but warnings identified four missing runtime music assets. Added the music directory to the cook and rebuilt 656 packages, with zero cook errors and one warning (Evidence/House13/PackageMusic.txt). Packaged tests use offscreen rendering at 1280x720 with audio disabled. HTML report template unavailable, JSON and logs are retained.

Final Windows Development check, Evidence/HouseSurvey-20261213-201010. The outer HSII.exe exited 0. Report/index.json records success for House.Route (118.84 s) and Shop.Route (130.34 s). 81 screenshots recorded. Game.log has zero skipped game packages and zero missing music object warnings. The VSM warning and missing HTML template remain. No audio listening was performed. Use CONTINUE_HSII.md for the current handoff.

## Shadow fix, new director events and the Blender figure | 2026-12-14 (Claude Code)

Evidence is in Evidence/House14 plus the packaged surveys Evidence/HouseSurvey-20261213-205359 (first pass) and Evidence/HouseSurvey-20261213-210610 (final).

Shadow overflow (VSM non-Nanite marking queue):
- Cause: the house, street and shop are built from hundreds of scaled non-Nanite engine cubes and Blender props under many shadow-casting point lights. The packaged warning fired about 92 s into HSII.House.Route. The route now logs `HSII route step N.M` so later renderer warnings can be placed on it.
- Fix: Unreal/nanite_shapes.py makes Nanite copies of Cube, Sphere and Cylinder in /Game/Env/Shapes, enables Nanite on all 28 Blender props, and sets the Nanite usage flag on M_Shop, M_Picture and M_Surface (all opaque). Shop.cpp loads the Nanite shapes and falls back to the engine shapes (Saved/Logs/Nanite.log).
- Result: the VSM warning appeared 4 times in the previous editor run (House13/VerifiedEditor.log) and once in the previous packaged run (HouseSurvey-20261213-201010). It appeared 0 times in the new editor run (House14/EditorAutomation.log, EditorAutomation3.log) and 0 times in both new packaged runs.

New director events (House.cpp), fired and checked by HSII.House.Route step 18:
- 11: the living-room television switches itself on for 7 s (screen and flickering light).
- 12: a picture slides off the wall and smashes. There are three frames, two downstairs and one on the landing, and the director picks one on the player's floor.
- 13: a figure behind you, visible only in the bathroom mirror. The mirror is a live scene capture, rendered only while the player is in the bathroom. Looking at the mirror sets off a stinger. Turning round finds nothing.
- 14: the study doorway is plastered over while you are not looking at it and never with you inside. It comes back after 45 s, out of sight. A hunt restores it at once.
- The director no longer repeats any of its last three events (PickEvent).

Blender figure: Tools/blender/wraith.py models a gaunt 2.29 m figure (skin-modifier body, two lit eyes). Unreal/import_figures.py imports it to /Game/Env/Figures/SM_Wraith (Figures.log, slots Flesh and Eye). Every figure (the hunter, the peeker, the lunge, the apparitions and the mirror figure) now uses it, with the primitive figure as fallback.

Chapter two now plays s_walk on reaching the street (falls back to the old scare without the local story file). Scene order is prototype-only and non-canonical.

| Check | Result |
|---|---|
| Rules.bat | PASS (House14/RunTests3.txt) |
| Editor build, Blueprint compile, data validation | Passed. Only the known VRM4U RIG_VRoidSimple error |
| Editor automation | House.Route 88.6 s, Shop.Route 131.3 s, Checkpoint and Progression all Success (House14/EditorAutomation3.json) |
| Package, full cook | 660 packages, 0 errors, 0 warnings (House14/Package2.txt) |
| Packaged survey | House.Route 130.3 s, Shop.Route 131.3 s, both Success, 84 screenshots, exit 0 (HouseSurvey-20261213-210610) |

Screenshots reviewed (HouseSurvey-20261213-210610 unless noted):
- 363: the television on, with the caption. The screen still reads almost white when the torch is pointed straight at it.
- 365: the mirror shows the pale figure standing behind the player. In the first pass (205359/281) it was invisible, because the figure stood outside the torch beam. It now has a pale skin and a faint cold light, and the capture is 512x640.
- 205359/280: the hall picture face down on the floor.
- 205359/283: the death scare with the Blender figure. 205359/277: its eyes in the dark during the peek.

Not verified: audio (all runs used -nosound), real traversal, controller hardware, any VRM character (LocalSources/VRM is still empty). Fab: the Chrome extension never connected during this session, so no Fab asset was browsed, downloaded or carted.

## Audio redesign, upscalers, mouse menus and the lived-in house | 2026-12-14 (Claude Code)

What changed: no first-game sounds (Audio2 only; the atmosphere is silent; whispers about anxiety and guilt vary by situation). AMD FSR 4.1.2 and NVIDIA DLSS 4.5 upscaling are selectable in Settings (Auto/TSR/DLSS/FSR, plus frame generation where it works). Every menu takes the mouse: hover, click, wheel on settings rows, and a button bar on each panel. The house uses 12 + 6 scanned Poly Haven surfaces and 52 scanned furniture and clutter models, with table lamps on the room switches, moonlight through the windows and a filmic grade.

| Check | Result (Evidence/House17 unless noted) |
|---|---|
| Editor build, Blueprint compile, data validation | Passed. Only the known VRM4U sample error |
| Editor automation | House.Route, Shop.Route, Checkpoint, Progression all Success. Shop.Route clicks the pause menu's Settings button and hovers a settings row through the HUD's own hit areas |
| Package, full cook | 0 errors, 0 warnings; DLSS (nvngx_dlss.dll) and FSR runtime DLLs staged |
| Packaged survey | House.Route 129.3 s and Shop.Route 131.5 s, Success, 84 screenshots (HouseSurvey-20261214-000403) |
| Packaged run with sound on | Both routes Success; 0 "orphaned" looping-sound warnings (House17/SoundOn) |
| Upscaler selection in the packaged game | Auto picks DLSS on the RTX 5070 Ti; -Upscaler=TSR/DLSS/FSR each logged as active |

Failures found and fixed on the way: a lamp-shade material collected by the garbage collector crashed the packaged game when a hunt put every light out (House.cpp SetOn; HouseSurvey-20261213-232829). The shades are now held in a UPROPERTY. The DLSS helper library always answered "unsupported" in packaged builds (called before its PostEngineInit); detection now falls back to the NVIDIA RHI plus the plugin's console variable.

Screenshots reviewed (HouseSurvey-20261214-000403): 830 living room (CRT on a carved console under three pictures, lit table lamp, rug, parquet), 834 study (scanned bookshelf filled with book sets, desk lamp pool), 842 child's room (lamp, toys, bookshelf).

Not verified: audio by ear, DLSS/FSR image quality by eye, frame generation (blocked, KNOWN_ISSUES.md), real mouse hardware, full traversal.

## 2026-12-14 (AA passes 2-3: curtains, cornice, grime)
- House18 (curtains first version, cornice): TESTS 0, PACKAGE 0, PACKAGED 0 (HouseSurvey-20261214-070725, 84 shots, House.Route and Shop.Route Success).
- House19 (plain velvet, grime decals): TESTS 0, PACKAGE 0, PACKAGED 0 (HouseSurvey-20261214-073404). Grime rendered too faint; velvet read salmon under the living-room lamp.
- House20 (grime strength x1.6-3, darker velvet, less sheen): editor House.Route, Shop.Route, Checkpoint, Progression all Success; validation only the known VRM4U sample error; PACKAGE 0; PACKAGED 0 (HouseSurvey-20261214-074620, 84 shots, House.Route 129.3 s, Shop.Route 131.6 s). Reviewed shots 01164 (hall), 01170 (living room), 01180 (bathroom). Evidence/House18..20.
- Not run this pass: sound-on run and profiles (performance not re-measured; ~40 decals and 6 curtain meshes added).

## Acts in story order, with the guilt line (2026-12-16, Amp)

The chapters now play the RenPy act scenes in story order and carry the story to an ending. The scene text itself is local (LocalSources/game, story.json) and is not committed. Act Three and the last two scenes of Act Two are drafts, non-canonical until the owner approves them.

- Chapter 1 (the house, night): the phone call (hs2_frame), then the photograph plays s_kitchen and the blue card plays s_corner_shop. The drawer still ends the chapter with s_drawer.
- Act Two: the end card opens at home with s_registry, and the next lost person speaks first. The front-door count leads to the street: Sandra' + "'" + 's door plays s_sandra and then s_sandra2, the returned letter plays s_framed_man, and the school gate opens the library with s_telling. The photograph plays s_rings, the street exit plays s_walk, and the corner shop takes the 4-1-3 sequence. Then the envelope plays at home (s_envelope) and the threshold at the last door (s_threshold), which ends Act Two.
- Act Three: the shop (s_keeper), the library (s_tape), home (s_grant), the front door takes 2-1-2 (the grant' + "'" + 's quarter and year), the kitchen under the floor (s_under) and the letter (s_letter), with two endings. The door ending lets each lost person go, in order.
- The stalker is not named in Act One or Act Two. His name is first said in Act Three, in the tape scene. The opening history card and its menu option no longer name him either.
- The story player now follows a scene' + "'" + 's own branches (labels with a __ part), so choice branches play instead of ending the scene.
- Every time Ace comes home in a later chapter, the next person he failed to save speaks first (s_lost_<name>), in the order the first game set (UShopSave::GuiltSaid). The guilt walls of the house are unchanged.

| Check | Result and evidence |
|---|---|
| Editor build, Blueprint compile, data validation | Passed. Only the known VRM4U sample error. Evidence/Acts1/RunTests.txt |
| Editor automation, first full run | HSII.House.Route, HSII.Shop.Route, HSII.Shop.Checkpoint and HSII.Shop.Progression all Success. Zero "House step" errors. Evidence/Acts1/EditorAutomation.log |
| House route with the guilt checks | Success. The route now has 64 steps and checks that every lost person spoke at home in first-game order and that each was let go at the door ending. Evidence/Acts1/HouseRouteGuiltCheck.log |

Not yet done: the packaged build and the packaged survey have not been rerun with these changes. Audio was not heard. The acts were driven by synthetic input, not by hand.

| Packaged build, 2026-12-16 | Build_Game.bat exit 0, 1259 packages cooked (Evidence/Acts1/Package.txt). |
| Packaged survey, 1920x1080 offscreen | HSII.House.Route Success in 263 s and HSII.Shop.Route in 132 s, both with 0 errors. 107 screenshots, zero "House step" errors, story loaded with 71 scenes. Evidence/HouseSurvey-20261216-141651. |

Reviewed packaged screenshots: story panels for the new acts render and read correctly (for example 03047, the corner shop scene in Act Three), and the game returns to the main menu after the ending (03051). The end-of-act and THE END cards were not captured: the test presses on in the same frame it takes the shot. Audio was muted.

| Ending cards, 2026-12-16 15:24 | The route test now photographs each ending card (end of chapter one, end of Act Two, THE END) and waits before it continues. A forced hold on the cards was tried and removed: it stopped the Act Two card from taking its button. The cards wait for a fresh button press, as before. Cards inspected: Evidence/Acts1/Card_ScreenShot00118-00120.png. |
| Packaged rerun after the card change | Build exit 0. HSII.House.Route Success (268 s) and HSII.Shop.Route Success (132 s), 0 errors. Evidence/Acts1/PackagedTest.txt and the latest HouseSurvey folder. |

| Rebuild and packaged rerun, 2026-12-16 18:15 | Build exit 0. Packaged survey passed: see Evidence/Acts1/PackagedTest.txt. |
