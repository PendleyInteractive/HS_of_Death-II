# Codex prompt: finish HS of Death II, "The House"

Paste everything below the line into Codex.

---

Resume development of HS of Death II in D:\UnrealProjects\HS_of_Death_II, on branch migration/ue59. Start from the latest commit on origin/migration/ue59.

Before you change anything, read these files: RESUME_PROMPT.md, DEVELOPMENT_ROADMAP.md, TEST_RESULTS.md and this file.

## Hard rules (unchanged from RESUME_PROMPT.md)

**Safety and story:**
- Make no purchases, security changes, credential disclosure or repository visibility changes.
- Never merge into main.
- Make no permanent story changes.
- All test content stays explicitly non-canonical.

**Files and git:**
- Use D: for development.
- LocalSources/ is git-ignored and holds unpublished Ren'Py scripts, drafts, audio and images. Never commit anything from it, or any raw log.
- Unreal/Content/Story/story.json holds unpublished story text and is git-ignored. Never commit it. Before every commit, check that `git diff --cached` contains no story text.
- Never stage the editor-generated Unreal/Config/DefaultEngine.ini change.
- Run every git command as `git -c safe.directory=D:/UnrealProjects/HS_of_Death_II ...`. The remote is github-games:PendleyInteractive/HS_of_Death-II.git.

**Builds and reporting:**
- Before any direct build, set UBA_ROOT=D:\UnrealProjects\HS_of_Death_II\Unreal\Saved\UBA.
- Never present an untested feature as working. Report only verified results, with the evidence path.

## What the game is now

It is a Visage-style first-person psychological horror game. Main menu → Enter starts "The House". Main menu → P starts the old corner-shop prototype route. The prototype is kept for its tests.

All gameplay is C++ in Unreal/Source/HSII:
- **Shop.cpp / Shop.h**
  - AShopPawn, AShopHUD and AShopMode.
  - The world is built procedurally in BeginPlay on /Engine/Maps/Entry.
  - The HUD is drawn on Canvas.
  - Panels: 0 play, 1 menu, 2 opening, 3 settings, 4 keeper, 5 death, 6 ending, 7 journal/inventory, 8 pause, 9 inspect, 10 dying, 11 story scene.
- **House.cpp** contains the house systems:
  - RoomAt, RoomLit and Lit.
  - StartHouse and ApplyHouse.
  - TickHouse: sanity, battery, post-process fear effects, doors, interactions, the director, the hunt and hiding.
  - DirectorEvent: 0 knock, 1 footsteps, 2 slam, 3 flicker, 4 whisper, 5 bulb blows, 6 fuse trips, 7 peeking figure, 8 lunge scare.
  - StartHaunt/EndHaunt, Hide and Journal.
- **The house layout:**
  - It is built at the end of BeginPlay around y=20000: ground floor z 0, upper floor z 340, basement z -340.
  - It has 14 rooms with switchable lights, 10 hinged doors, 8 items (3 pills, 2 batteries, photograph, blue card, meter key), 3 candles (the only save points) and 3 wardrobes to hide in.
  - Chapter one runs: answer the landline, the fuse trips, reset it in the basement, then put the three items in the bedroom drawer to end the chapter.
- **ShopRules.h** holds the pure rules (SanityStep, Pills, Tier, DirectorGap, Battery, Overload, HuntStarts, HuntLength, GhostSpeed and the rest). Their unit checks are in Unreal/Tests/Rules.cpp (run Rules.bat).
- **Story.h/.cpp** plays scenes converted from the Ren'Py scripts by Tools/rpy_to_story.py. Scenes in use: hs2_frame on the phone, s_drawer at the end.
- **Art pipeline (headless Blender 5.3.1 at D:\blender.exe):**
  - Tools/blender/flat_props.py, street_props.py and house_props.py export FBX meshes. Unreal/import_props.py imports them into /Game/Env/Props.
  - Tools/blender/textures.py bakes seamless colour, roughness and normal maps. Unreal/make_surfaces.py imports them and builds M_Surface, a world-aligned material. Run that script with -AllowCommandletRendering, not -nullrhi.
  - In code, Surface(name, tint, cm-per-tile) makes a textured material and Prop(name, pos, yaw, scale, solid, overrides) places a mesh.
- **Lighting:** Lumen and virtual shadow maps. Room lamps and the torch cast shadows. There is volumetric height fog, plus film grain, vignette and fringe. Fear raises vignette, grain and fringe, and lowers saturation.

## Tests (all must pass before every push)

1. Run `Run_Tests.bat`. It runs the Rules checks, the editor build, Blueprint compile, data validation (the known VRM4U RIG_VRoidSimple error is excluded) and the HSII automation tests:
   - HSII.House.Route: about 39 s, the full chapter including a hunt survived in a wardrobe, a death, a candle reload and the ending.
   - HSII.Shop.Route: about 131 s, the prototype.
   - HSII.Shop.Checkpoint and HSII.Shop.Progression.
2. Package with a full cook: RunUAT BuildCookRun, Development, Win64, map /Engine/Maps/Entry, archive to Unreal/Builds/CornerShopV2.
3. Run the packaged route: `HSII.exe -unattended -RenderOffscreen -ForceRes -HSIICapture -nosound -NoSplash -windowed -ResX=1280 -ResY=720 "-ExecCmds=Automation RunTests HSII;Quit" "-TestExit=Automation Test Queue Empty" -ReportExportPath=<dir>`.
4. Look at the screenshots in Builds/CornerShopV2/Windows/HSII/Saved/Screenshots/Windows. Filter them by time: deleting that folder is blocked.
5. Python is not on PATH. Use D:\UE_5.9\Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe -I.

## Remaining work, in priority order

1. **Graphics pass on the house:**
   - Check every room in packaged screenshots, both lit and by torch only.
   - Tune exposure so torch-only play is dark but readable.
   - Add skirting boards (SM_Skirting exists), door frames around every doorway, ceiling roses, light-switch plates and clutter (books, cups, papers, picture frames).
   - Add a damp and grime decal pass.
   - Make the basement darker and wetter.
   - Keep everything procedural or Blender-made, unless the user has added Fab or Megascans packs, in which case prefer those.
2. **Hunt quality:**
   - The ghost drifts through walls in straight lines. Give it room-to-room routing through doorways (a simple waypoint graph per floor), with door opening as it passes.
   - Add an audible approach: footsteps, and the door it opens.
   - Add a visible tell 2 s before it reaches you.
   - Keep the death scare.
3. **Director polish:**
   - Add more events: radio static in the kitchen, a TV turning on, a picture falling, a figure behind you in a mirror (bathroom), a crawling sound in the walls, the house "rearranging" (a door that was a wall).
   - Stop the same event repeating twice in a row.
4. **Chapters 2 and 3:**
   - Build them in the same house from the Act 1 Ren'Py scenes in story.json (s_corner_shop, s_kitchen, s_sandra, s_rings). The street, school library and corner shop come back as nightmare versions reached through doors in the house.
   - Each chapter needs a 999-style puzzle. Example: a combination lock whose code comes from counting objects in the house.
5. **Characters:**
   - The user is exporting VRoid VRM 1.0 files to LocalSources/VRM.
   - Switch Unreal/import_vrm.py to VRMIMT_SSSProfile (realistic skin), with glTF as a fallback.
   - Import the characters and use them for the voices and figures. Victor is never shown in person.
6. **Audio:**
   - Every automated run uses -nosound, so verify audio by hand. Write down what you checked.
   - Add room tone per floor and a low drone that rises as sanity falls.
7. **Reports:**
   - Keep TEST_RESULTS.md, DEVELOPMENT_ROADMAP.md, PERFORMANCE_REPORT.md and RESUME_PROMPT.md current.
   - After each verified stage, commit and push to migration/ue59 only.

Report actual verified results at the end: what passed, the evidence paths, and what is still unverified.
