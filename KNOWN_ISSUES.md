# Known issues

- Nine editable VRoid originals and 82 imported images exist. No verified VRM export, importer installation, skeletal mesh, facial rig, retargeting or final animation is present. The procedural figures and movement are temporary.
- VRM4U is installed and loads in the editor. VRoid Studio is not installed on this PC, and vroid.com refuses automated download. The nine .vrm exports still need a manual VRoid Studio session (see DEVELOPMENT_ROADMAP.md). On load, VRM4U logs a harmless Python test-runner error ("Creating AI.Toolsets.VRM4U failed") and a warning that rim light needs r.CustomDepth=3.
- The repository connector was read-only. No push was confirmed.
- The pursuer in the timed escape moves in a straight line through the pipes, with no navmesh pathing.
- The flat, street and library (added 2026-12-13) are code-built greybox rooms dressed with primitives. They are not authored levels. The five original backgrounds appear as arrival cards, framed prints and the photograph, not as 3D environments. Locations are separate areas of one world, joined by doors that teleport the player.
- Fixed 2026-12-13: M_Shop lacked the instanced-static-mesh usage flag, so every instanced prop in earlier builds, CornerShopOptimized included, rendered with the default material. Unreal/material_usage.py sets the flag on M_Shop and M_Picture. Typed dialogue was replaced by a numbered choice menu.
- Do not stage the current generated DefaultEngine.ini wholesale. Unreal added a local Android file server token. LocalSources, imported game assets, traces and binaries remain outside Git.
- The 3D shop loads from native code in Entry. It is not an authored level. The menu, captions and controls use the HUD. Enhanced Input is enabled but there are no dedicated mapping assets or UMG screens. Typed dialogue recognizes HIDE. Other replies share the evidence. Two prototype outcomes do not implement the full story.
- The prototype does not implement the complete opening film, later scenes, all settings persistence, full accessibility, first-class inventory UI, a full adaptive audio mix, final visual effects or a complete survival campaign. Escape during PIE can stop the session. The packaged launcher is preferable for controls.
- Frame timing depends on background editor load. Initial PSO compilation can hitch. Long-term memory behavior and streaming remain unverified. The warm route is not a production benchmark.
- Local audio and imagery are development sources. Review rights before any distribution. The Development build is for local testing only.

## SSD build | 2026-12-13

- Fixed 2026-12-14: the virtual shadow map non-Nanite marking queue overflow. Basic shapes and Blender props are now Nanite, and the warning count is 0 in the editor and packaged runs (TEST_RESULTS.md). Room views still show a bright landing door and sparse props.
- Sound assets are loaded by name. The automated runs are muted. Listen manually before judging audio direction, volume and looping.
- The Epic launcher may still select the D: installation. Use Open_Editor.bat from the active SSD directory. The copied installation was not registered globally.
- GitHub connector has pull-only permissions and the SSH host alias github-games failed to resolve. Keep the migration commits local until authenticated write access is restored.

## 2026-12-14

- The television screen (event 11) reads almost white when the torch is pointed straight at it. The mirror figure (event 13) is small in the glass. Narrowing the capture FOV would enlarge it.
- The mirror is a scene capture with Lumen, rendered every frame only while the player is in the bathroom. Its cost is not yet profiled on its own.
- Fab: the Claude in Chrome extension reported no connected browser for the whole session. No Fab or MetaHuman asset was browsed, downloaded or added to the cart. MetaHumans from Fab also need the Epic launcher or Fab plugin, signed in as the user, to download into the project.
- LocalSources/VRM is still empty. The nine VRoid exports are needed before any character conversion.

## Upscalers, assets and graphics | 2026-12-14

- DLSS Frame Generation and Reflex (Streamline) and FSR Frame Interpolation crash UE 5.9 at D3D12 viewport creation, in editor and standalone. They are disabled in HSII.uproject (Streamline) and removed from the ported FSR plugin. NVIDIA's package targets UE 5.9 Preview 2 and FSR officially supports up to 5.8: a vendor blocker until 5.9 builds ship. DLSS and FSR upscaling work.
- The DLSS plugin is a beta ("should not be used in shipping titles") and no NGX application ID is set. The plugins are not in Git (EULA); Tools/install_upscalers.py reinstalls them from the downloads.
- The NGX SDK adjusted the access list of C:\ProgramData\NVIDIA\NGX\models on first run. That is NVIDIA's own behaviour.
- Git LFS: Content/Env/PropsPH is about 1.2 GB (embedded 2K textures). That exceeds GitHub's free LFS storage; pushing needs more LFS quota, or the prop textures re-imported at 1K.
- The 4K House17 profiles ran while another process held about 9 GB of VRAM (baseline 10.9 GB). Their hitch counts are not representative. Rerun with the GPU otherwise idle.
- Synthesized whispers and effects were never listened to. SAPI text-to-speech voices need a licensing review before distribution.
