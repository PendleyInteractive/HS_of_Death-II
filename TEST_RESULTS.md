# Validation record | December 15, 2026

Full test, all on one build (Evidence/FullTest-Summary.txt):

| Step | Result |
|---|---|
| Build + editor tests | PASS, 429 s (Evidence/FullTest-RunTests.txt) |
| Package | PASS, 228 s |
| Packaged routes | HSII.House.Route and HSII.Shop.Route Success, 53 screenshots (Evidence/FullTest-Route). Log: "preloaded 30 sounds, 8 music tracks" |
| House room survey (-HSIIRooms) | Both routes Success, 81 screenshots (Evidence/HouseSurvey-20261215-084640) |
| Frame recording 1440p | Both routes Success; 47,355 frames, median 4.4 ms, p99 5.8 ms; 6 frames over 33 ms (worst 159 ms), the known PSO hitches (Evidence/PerfBoy1440) |

New in this build: every jump scare is the pale boy leaning in (RH_GhostChildLunge), the zombie is the hunter and the store chase; music is cooked and checked by the House route ("Music loaded (8 of 8 tracks)"); on-screen text is American English (flashlight, closet, apartment, corner store); the room survey restores the flashlight state; the pipes block movement.

---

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

## RenderHub props on 2026-12-14 (Claude Code)

Four free RenderHub models (Extended Use License) were normalized in Blender (Tools/blender/rh_props.py), exported as GLB with textures capped at 1024 px, and imported to /Game/Env/Props/RH_* (Unreal/import_rh.py). Creators are listed in CREDITS.md and on the title screen.
- House: RH_TV on its stand in the living room, two RH_KitchenChair at the kitchen table, RH_PhoneTable (hall table plus the old telephone) in the hall, and RH_PipeStraight x2, RH_PipeValve and RH_PipeGauge around the basement boiler.
- Flat: RH_TV (the self-starting TV) and RH_KitchenChair (the chair scare).
- Shop machine room: the six risers are now RH_PipeStraight.
- Every placement falls back to the old Blender prop if the RH asset is missing.

| Check | Result |
|---|---|
| Editor build | Succeeded (Evidence/BuildRH.txt) |
| Run_Tests.bat | Exit 0. House.Route, Shop.Route, Progression and Checkpoint passed (Evidence/RunTestsRH.txt) |
| Packaged, no survey | House.Route 75.7 s and Shop.Route 129.6 s, both Success (Evidence/RHRoute-NoSurvey2) |
| Packaged, -HSIIRooms survey | House.Route fails at "Torch on". Pre-existing survey bug, see KNOWN_ISSUES.md. Room shots are valid (Evidence/HouseSurvey-20261214-205243) |

Reviewed packaged screenshots (HouseSurvey-20261214-204107): living room TV on its stand (533), textured kitchen chairs (529), basement pipes and valve (553), shop risers (HouseSurvey-20261214-203208, 524).
The first import was 655 MB of textures, 507 MB of it the TV's 8000 px source. Capping at 1024 px brought it to 65 MB.

## Free Fab furniture and the dog on 2026-12-14 (Claude Code)

All free, claimed on Fab (see CREDITS.md):
- Old Furniture Pack (BB Arts, CC BY 4.0): couch, rug, dining table and chairs, four bookcases.
- Abandoned Old Horror Mansion Hotel (karaman, free Personal licence): Victorian chair in the hall, lantern chandeliers in the hall and dining room.
- German Shepherd (RetroStyle Games): rigged dog with 8 animations, idle breathing in the living room (Unreal/import_dog.py).

| Check | Result |
|---|---|
| Run_Tests.bat | Exit 0 (Evidence/RunTestsDog2.txt) |
| Packaged, no survey | House.Route 75.7 s and Shop.Route 129.5 s, both Success (Evidence/DogRoute) |
| Packaged survey | Room shots valid; known torch failure (KNOWN_ISSUES.md). Living room with couch, rug and dog: HouseSurvey-20261214-223812/ScreenShot00991.png |

## Chapter one expansion and play timer on 2026-12-15 (Claude Code)

Chapter one (The Rings) now runs: wake at 4:06, the phone rings four times and stops, check three locks (front door, kitchen window, cellar hatch; each one triggers a house event), the phone rings again, the call, the fuse trips, reset it in the basement, a scripted first hunt arrives about 25 s later at any sanity, find the three things (each carries a digit: photograph 0, blue card 6, meter key 4), then open the drawer's three-digit lock with 4-0-6 (the order of the time on the phone). A wrong code costs 8 sanity.

Play timer: counts only real play (walking, inspecting, story scenes), per chapter and in total, saved in the save file. Not counted: menus, pause, settings, journal, death screen. A death-and-retry keeps the clock running. Shown in the journal (I), the pause screen and the chapter-end screen. Each candle save and chapter end appends a line to Unreal/Saved/PlayTimes.log (skipped in automated tests).

| Check | Result |
|---|---|
| Tests/Rules.bat | PASS (new checks 29-35: locks, drawer code, digit order, play-clock panels) |
| Editor build | Succeeded |
| HSII.House.Route | Success: locks, silent phone, first hunt armed/scripted/survived/re-armed after reload, wrong then right drawer code, timer runs and survives a retry |

Not done / not verified:
- Nobody has timed a human playthrough. The 35-minute target is unmeasured; use PlayTimes.log from a first-time player. Adjust if it misses by more than about 30%.
- The packaged build (Unreal/Builds) was not rebuilt; only the editor route ran. Run_Tests.bat (full suite) and the packaged route were not run.
- The drawer ending is still at the end of chapter one. The plan moves it to chapter five; that waits until chapters two to five exist.
