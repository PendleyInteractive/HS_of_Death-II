# HS of Death II | Unreal 5.9 local development

## Current build
Run Play_Game.bat or Unreal/Builds/CornerShopOptimized/Windows/HSII.exe. Keep the Windows directory intact. This is a Development build. Saved games are under the corresponding Windows/HSII/Saved directory. Keep your prior save directories when switching builds.

The Unreal source is Unreal/HSII.uproject. The application uses /Engine/Maps/Entry and creates the shop at runtime. Choose Play to see it. The active editor on this PC still has an older module loaded. Close and save that session before running Open_Editor.bat to build the latest module. Archive.uproject.template is an inactive historical import probe. Never use it to launch the game.

## The corner shop
This is a non-canonical gameplay experiment. The existing opening line, counting motif, library artwork, audio and corner-shop setting anchor the prototype. The chimes, machinery, keeper dialogue, two outcomes and placeholder figures are temporary. Nothing replaces the RenPy scenes.

Press Enter twice. Inspect the blue card on the left counter with E and speak to the keeper opposite. Type HIDE and press Enter to withhold the evidence, or share it for a longer escape window. Ring the chimes behind the starting position in the order 4, 0, 6. Enter the machine room, rotate the dial to 6 with Q and confirm with E. Go around the outer end of either bank of pipes to reach the exit and press E. Let the timer expire to try the checkpoint.

| Action | Keyboard | Controller |
|---|---|---|
| Move and look | WASD and mouse | Sticks |
| Run | Hold Shift | Hold left stick button |
| Interact | E or Enter | A |
| Rotate or conceal | Q for dial, type HIDE for keeper | X |
| Light | F | Y |
| Evidence | I | View |
| Manual save and load | F5 and F9 | Keyboard only |
| Menu or back | Escape | B |
| Menu settings | S | Y |
| In settings | Enter quality, F steady lights, V volume, T captions | A, X, Y, RB |

## Provenance and safety
Git base 6f369a3 contains the nine VRoid sources and 82 PNGs. The two original sequel checkouts were copied and compared with SHA-256 before migration. The backups and manifests are in D:/UnrealProjects/HSII-backup-20261213. The first game is separate. The local migration branch is migration/ue59. The GitHub connector reported public visibility and pull-only access. No merge or visibility change was made.

All 180 supplementary files in LocalSources were checked against the backup. That folder, raw evidence, unpublished converted game assets and binaries stay local. A Git checkout alone cannot reproduce the playable package without the local assets. Run Import_Assets.bat after restoring LocalSources. The game depends on the library cover and sound effects. The 82 exported textures and the original shop material use Git LFS.

The engine is at D:/UE_5.9. Use the project-local UBA_ROOT set in the batch files. Avoid staging DefaultEngine.ini from an editor session without reviewing generated AndroidFileServer credentials. Never commit that generated token.
