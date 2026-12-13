# Resume checklist
- [x] Verify both local sequel backups and isolate migration branch.
- [x] Compare source commit to GitHub main and inventory cast and local sources.
- [x] Verify 180 supplementary source files and keep them outside Git.
- [x] Write prototype and run standalone rule regression tests.
- [ ] Finish drive search and reconcile any other checkouts or archives.
- [ ] Restore UE 5.9 via Epic. Confirm Engine/Source/Runtime/Core/Public/CoreMinimal.h. Generate project files with Build.bat -ProjectFiles -Project="D:\UnrealProjects\HS_of_Death_II\Unreal\HSII.uproject" -Game -Engine.
- [ ] Run Open_Editor.bat and repair compiler diagnostics. Review Archive commandlet log and imported paths. Run Import_Assets.bat after configuring compatible importers. Audit Saved/AssetImport.json, format errors and existing assets.
- [ ] Export copies of each vroid_export model from VRoid Studio via Export as VRM into LocalSources/VRM using the character name. Match VRM version to a verified UE 5.9 importer. Check identity, skin, hair, expressions, eyes, clothing, physics and licensed animation retargeting on all nine inside the editor.
- [ ] Replace test geometry with reviewed environments. Port approved scenes from LocalSources/game and reconcile the two design drafts. Implement audio, UMG, accessibility and remaining gameplay systems.
- [ ] Run Run_Tests.bat and inspect reports. Validate maps, test PIE and standalone through both outcomes, retry, reload, transitions, controls and settings. Capture rendered evidence.
- [ ] Run Build_Game.bat, test Play_Game.bat and profile at each requested resolution. Gate Shipping on passing validation. Review branch before push. Never merge automatically.

## 2026-12-13 resume 08:07 local
- [x] Confirm restored UE headers, generate Visual Studio solutions, build HSIIEditor and repeat native rules.
- [x] Implement spatial sound cue hooks, randomized cues, volume control and checkpoint automation.
- [ ] Verify asset imports and listen to effects. Check the automation report and game build before packaging.
