# HS of Death II | persistent migration checklist

## Complete in local development
- [x] Verify backup manifests for both local sequel checkouts and isolate migration/ue59.
- [x] Compare base to GitHub, inventory all known sequel sources and stage local-only files.
- [x] Restore engine detection and generate UE 5.9 project files. Build the initial editor module and run both native and Unreal tests.
- [x] Import and load 82 sprites, 64 other images and 41 sounds. Validate the imported assets and compile Blueprints.
- [x] Build non-canonical shop, keeper, evidence, two puzzles, branching timer, retry and exit. Add movement, footsteps, sound captions and evidence inspection.
- [x] Start PIE in the original module. Package and run the later Development executable with synthetic controller and keyboard tests at three resolutions.
- [x] Capture Insights traces, images and hardware counters. Compare the shadow optimization against the earlier build.

## Resume next
- [ ] Keep the user's live editor session intact. When closed, run Open_Editor.bat and Run_Tests.bat. Verify the new editor module including the PIE route. Repeat editor content validation for the new material. Check the runtime world visually.
- [ ] Use Lite for the pinned VRM4U release if still missing. Run Install_VRM4U.ps1 on the archive. Verify the plugin inside UE 5.9 before importing. Do not assume an engine version label ensures compatibility.
- [ ] VRoid Studio 2.16.0 must open each original from vroid_export and use Export as VRM. Save Ace.vrm, Daniel.vrm, Emma.vrm, Jeremy.vrm, John.vrm, Sam.vrm, Sandra.vrm, Victor.vrm and Willow.vrm into LocalSources/VRM without saving changes to the originals. Preserve author and licensing metadata. Select the VRM version supported by the verified importer.
- [ ] Test one copy first. Compare materials, hair, eyes, clothing, face morphs and proportions with the source. Then repeat for all nine. Set up blinking, speech and licensed retargeted locomotion and interaction clips.
- [ ] Review the opening and Act 2 drafts with the RenPy sources. Port the cold open and canonical scene logic before replacing any prototype outcomes. Restore the adult variants only from approved source art.
- [ ] Build the final shop as an authored level, complete machinery animation, reactive danger and sound, enhanced input mappings, UMG, persistent accessibility options and expanded inventory. Review content rights before any distribution.
- [ ] Run full traversal, physical controller and mouse/keyboard, manual settings, audio listening, interrupted-save, repeated transitions, and extended memory and asset-streaming tests.
- [ ] Repeat profiling without competing editor memory use. Address native 4K and startup PSO hitches before release. Produce Shipping only after the validation gates pass.
- [ ] Review branch for private assets and credentials. Push only when authenticated write access is available. Never merge into main automatically.
