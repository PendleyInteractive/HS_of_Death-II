# HS of Death II | Unreal 5.9 local development

## Current build
Run Play_Game.bat. It launches Unreal/Builds/CornerShopV2/Windows/HSII.exe and falls back to CornerShopOptimized. Keep the Windows directory intact. This is a Development build. Saved games are under the corresponding Windows/HSII/Saved directory. Keep your prior save directories when switching builds.

The Unreal source is Unreal/HSII.uproject. The application uses /Engine/Maps/Entry and creates the shop at runtime. Choose Play to see it. The editor module and VRM4U were rebuilt on 2026-12-13 after the editor was closed. Open_Editor.bat opens the current source. Archive.uproject.template is an inactive historical import probe. Never use it to launch the game.

## The corner shop
This is a non-canonical gameplay experiment. The existing opening line, counting motif, library artwork, audio and corner-shop setting anchor the prototype. The chimes, machinery, keeper dialogue, two outcomes and placeholder figures are temporary. Nothing replaces the RenPy scenes.

Press Enter twice. You start in your bedroom at night, with the phone ringing on the desk. Answer it with E. The hall light fails, and a figure stands by the front door until your torch finds it or you get close. The television in the living room switches itself on as you pass. Go out the front door onto the street and count the forty-one doors. The corner shop at the far end stays locked until you have visited the school library through the gate halfway along. On the folding chair by the library door is a photograph of a kitchen. Picking it up dims the lights. Return to the street and enter the shop. Every location shows its original background art as a title card on arrival: the bedroom for the opening, the sepia street, the library, the sepia kitchen as the photograph and the night apartment behind the ending. Inside the shop, inspect the blue card on the left counter with E. A crumpled receipt on the floor by the left shelves is optional and changes the ending text. Speak to the keeper opposite and choose 1 (show the card, longer escape and a slower pursuer), 2 (hide it) or 3 (ask about the chimes, once). Ring the chimes behind the starting position in the order 4, 0, 6. Enter the machine room, rotate the dial to 6 with Q and confirm with E. A figure follows you from the door. It moves faster if you hid the card or turned your torch off. Reach the exit and press E before it or the timer catches you. Death returns you to the last checkpoint. Escape pauses.

| Action | Keyboard | Controller |
|---|---|---|
| Move and look | WASD and mouse | Sticks |
| Run | Hold Shift | Hold left stick button |
| Interact | E or Enter | A |
| Rotate dial | Q | X |
| Dialogue choice | 1 / 2 / 3, or Up/Down and Enter | D-pad and A |
| Light | F | Y |
| Inventory | I | View |
| Manual save and load | F5 and F9 | Keyboard only |
| Pause or back | Escape | B |
| Settings | S from menu or pause | Y |
| In settings | Up/Down select, Left/Right or Enter change, Esc saves | D-pad, A, B |

## Provenance and safety
Git base 6f369a3 contains the nine VRoid sources and 82 PNGs. The two original sequel checkouts were copied and compared with SHA-256 before migration. The backups and manifests are in D:/UnrealProjects/HSII-backup-20261213. The first game is separate. The local migration branch is migration/ue59. The GitHub connector reported public visibility and pull-only access. No merge or visibility change was made.

All 180 supplementary files in LocalSources were checked against the backup. That folder, raw evidence, unpublished converted game assets and binaries stay local. A Git checkout alone cannot reproduce the playable package without the local assets. Run Import_Assets.bat after restoring LocalSources. The game depends on the library cover and sound effects. The 82 exported textures and the original shop material use Git LFS.

The engine is at D:/UE_5.9. Use the project-local UBA_ROOT set in the batch files. Avoid staging DefaultEngine.ini from an editor session without reviewing generated AndroidFileServer credentials. Never commit that generated token.

## SSD workspace | 2026-12-13

Active development moved to C:\Users\young\Documents\UnrealDev\HS_of_Death_II with its sibling UE_5.9. Launch through Open_Editor.bat so the project selects the SSD engine. The Epic installation and older build evidence remain on D:. The project-scoped batch environment redirects DDC, Zen and UBA storage. No global cache preferences were edited.

The directory copy compared 3,645 project files, the Blender export and 216,914 engine files by size and timestamp. Selected source files, local story JSON, the radio FBX, engine version and both editor executables passed separate SHA-256 checks. See the parent directory's 20261213-183541-* logs. Excluded historical builds, caches, project intermediates, old evidence and Launcher metadata. Preserve both drives. The C: working copy now contains newer edits.

New controls for the optional non-canonical prototype chapters are N or gamepad Y after chapter one, then Up/Down or D-pad and E/A to operate the lock. Read the journal for clues. Enter/A still exits the end card to the menu.
