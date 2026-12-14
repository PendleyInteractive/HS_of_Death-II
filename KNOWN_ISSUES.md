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

- Packaged rendering logged a virtual shadow map non-Nanite marking queue overflow. Profile the timed encounter before release. Room views show a bright landing door and sparse props.
- Sound assets are loaded by name. The automated runs are muted. Listen manually before judging audio direction, volume and looping.
- The Epic launcher may still select the D: installation. Use Open_Editor.bat from the active SSD directory. The copied installation was not registered globally.
- GitHub connector has pull-only permissions and the SSH host alias github-games failed to resolve. Keep the migration commits local until authenticated write access is restored.
