# HS of Death II | persistent migration checklist

## Complete in local development
- [x] Verify backup manifests for both local sequel checkouts and isolate migration/ue59.
- [x] Compare base to GitHub, inventory all known sequel sources and stage local-only files.
- [x] Restore engine detection and generate UE 5.9 project files. Build the initial editor module and run both native and Unreal tests.
- [x] Import and load 82 sprites, 64 other images and 41 sounds. Validate the imported assets and compile Blueprints.
- [x] Build non-canonical shop, keeper, evidence, two puzzles, branching timer, retry and exit. Add movement, footsteps, sound captions and evidence inspection.
- [x] Start PIE in the original module. Package and run the later Development executable with synthetic controller and keyboard tests at three resolutions.
- [x] Capture Insights traces, images and hardware counters. Compare the shadow optimization against the earlier build.

- [x] 2026-12-13 (Claude Code): VRM4U v1.2026.12.11 downloaded (SHA256 verified) and installed via Install_VRM4U.ps1. BuildId 61469031 matches the engine. Compiled from source with HSIIEditor (Evidence/Build5.txt) and loaded in UE 5.9 (Evidence/Automation2/Editor.log).
- [x] 2026-12-13: Added branching keeper dialogue (show / hide / ask), an optional receipt item with an inspection panel and a consequence in the ending, a pause menu, a persistent settings menu (quality, steady lights, sound, captions, caption size, look sensitivity, invert look), and an adaptive pursuer in the timed escape that can kill the player (death screen, then retry from checkpoint). Native rules and the editor Route, Progression and Checkpoint tests pass.
- [x] 2026-12-13: Reran Run_Tests.bat with VRM4U mounted. Passes. Packaged CornerShopV2 passed the route three times, and the screenshots were reviewed (see TEST_RESULTS.md).
- [x] 2026-12-13: Added a playable flat (bedroom, hall, kitchen, living room) with a phone call, failing hall light, an apparition that vanishes in torchlight and a television that switches on by itself. Added the street of forty-one doors, the school library with the photograph, and a locked shop door until the photograph is found. All five original backgrounds are used: opening, street card, library card and menu, photograph, ending. Fixed the instanced-mesh material flag.

## Resume next
- [x] 2026-12-14: Audio2 redesign, FSR 4.1 / DLSS 4.5 upscaling with in-game selection, mouse in every menu, photographed and lived-in house (two Poly Haven CC0 sets, table lamps, moonlight, filmic grade). See TEST_RESULTS.md.
- [x] AA pass 2 (2026-12-14): plain velvet drapes on every house window (they cast shadows in the moonlight), coved cornice on every wall above ground.
- [x] AA pass 3 (2026-12-14): grime decals: hand smudges at every switch, ceiling water stains, damp runs under sills and from cold corners, scuffed hall skirting, rising damp in the basement.
- [ ] AA graphics pass continued: grime tuning (switch smudges barely read in dark rooms), door and window depth, dust motes; then re-profile 4K on an idle GPU and reduce PropsPH texture size.
- [ ] Re-enable DLSS Frame Generation / FSR Frame Interpolation when 5.9-compatible vendor builds exist.
- [x] Capture the street and library geometry after the arrival card fades (packaged screenshots). The bedroom window now frames the street art. House scares added and route-checked: a figure in the living-room corner while the TV is on (gone when looked at), the kitchen chair pulled out behind your back, and breathing in the bedroom after the apparition. The library shelves now show their books.
- [ ] MANUAL (user): VRoid Studio 2.16.0 is installed at %LOCALAPPDATA%\Programs\VRoidStudio. It has no command-line export, and this session has no desktop control. VRoid Studio must open each original from vroid_export and use Export as VRM. Save Ace.vrm, Daniel.vrm, Emma.vrm, Jeremy.vrm, John.vrm, Sam.vrm, Sandra.vrm, Victor.vrm and Willow.vrm into LocalSources/VRM without saving changes to the originals. Preserve author and licensing metadata. Select the VRM version supported by the verified importer. Then run Unreal/import_vrm.py through UnrealEditor-Cmd (-run=pythonscript). It imports each file into /Game/Characters/<Name> with lit MToon materials. The script is written but untested, because no .vrm exists yet.
- [ ] Test one copy first. Compare materials, hair, eyes, clothing, face morphs and proportions with the source. Then repeat for all nine. Set up blinking, speech and licensed retargeted locomotion and interaction clips.
- [ ] Review the opening and Act 2 drafts with the RenPy sources. Port the cold open and canonical scene logic before replacing any prototype outcomes. Restore the adult variants only from approved source art.
- [ ] Build the final shop as an authored level, complete machinery animation, pathfinding for the pursuer (it currently moves straight through the pipes), Enhanced Input mapping assets, UMG screens in place of the Canvas HUD, and more inventory items. Settings persistence and the basic inventory exist as of 2026-12-13. Review content rights before any distribution.
- [ ] Run full traversal, physical controller and mouse/keyboard, manual settings, audio listening, interrupted-save, repeated transitions, and extended memory and asset-streaming tests.
- [ ] Repeat profiling without competing editor memory use. Address native 4K and startup PSO hitches before release. Produce Shipping only after the validation gates pass.
- [ ] Review branch for private assets and credentials. Push only when authenticated write access is available. Never merge into main automatically.

## SSD migration and House changes | 2026-12-13

- [x] Verify the active project and UE 5.9 installation copies on C:. Preserve D:.
- [x] Rebuild HSIIEditor with local compiler processes. Export the radio with Blender and load it into Unreal with five slots.
- [x] Both editor automation runs passed the new nightmare chapters and hunter crossing.
- [x] Inspect all 28 room views and verify both packaged routes. See TEST_RESULTS.md.
- [x] 2026-12-14: Mirror, television, falling picture and changing-door events built, route-tested and screenshot-reviewed. Director avoids its last three events. Blender figure replaces the primitive ghost. VSM overflow fixed with Nanite shapes and props.
- [ ] Validate pathing around furniture and stairs through continuous movement. Check audio by listening.
- [ ] Fab/MetaHuman: browse the free channels once the Chrome extension connects. Add only licensed free assets. Put any required paid asset in the cart for review, never purchase.
- [ ] Verify nine VRM 1.0 exports, skin and animation in editor. No model exports were present during migration. The updated importer prefers SSSProfile, falling back to glTF.
- [ ] Profile the updated house, finish graphics and accessibility checks and validate Shipping before distribution.

## Acts in the game | 2026-12-16 (Amp)
- [x] Play the act scenes in story order across the chapters, with the end of Act Two and a drafted Act Three, and two endings. See TEST_RESULTS.md.
- [x] Keep the guilt line: every lost friend speaks at home in the first game' + "'" + 's order and is let go at the door ending.
- [x] Keep the stalker unnamed until Act Three, where his name is first said.
- [ ] Rerun the packaged build and the packaged survey with the act chapters. Listen to the new scenes by ear.
- [ ] Owner review of Act Three and the two endings; make them canonical or change them.
- [ ] Character animation: Emma' + "'" + 's model imports (Unreal/import_vrm.py now runs inside a full editor session; the commandlet form crashed). Skeletal animation has not been started, and eight models still need exporting from VRoid Studio.
- [x] Packaged build and packaged survey rerun with the act chapters (2026-12-16). House.Route and Shop.Route pass; see TEST_RESULTS.md.
