# HS of Death II | migration checkpoint
Work is on migration/ue59, based on 6f369a38ad579a96dea3ec5c7fed5d85b4b0bdd3. The GitHub connector returned public visibility and pull-only access. No visibility changes or merge.

Verified sibling backup HSII-backup-20261213 contains SHA-256 lists and complete RenPy and Godot checkouts including hidden files. The original game remains separate. The Git base only tracks the character exports, README and ignore file. LocalSources holds supplementary files outside version control. Keep those private.

Unreal/HSII.uproject targets 5.9. The project uses the engine Entry map with runtime geometry. Archive.uproject is a content-only import probe sharing Content. Asset import does not establish in-game use.

## Non-canonical prototype
The shop, first line and 4:06 draw on local material. All mechanics, keeper choices and outcomes here are temporary. No new route is canonical.

Enter starts. Walk left to the counter, inspect the card with E, then speak to the keeper opposite. HIDE with Enter conceals the evidence. Other text shares it. Ring the three rear chimes in card order, pass the door, rotate the dial with Q to 6 and press E. Reach the far exit and press E before the countdown ends. Allow expiry to test retry. F toggles light. F5 and F9 use a separate manual slot outside the encounter. C continues the automatic slot. S opens settings at the menu.

## Tools
UE 5.9.0 CL 61469031 at D:/UE_5.9. Launcher under C:/Program Files/Epic Games/Launcher/Portal/Binaries/Win64. Visual Studio Community 18, MSVC 14.52.37025, Windows SDK headers 26100 and 28000. Git 2.56.0 and Git LFS 3.8.1. VRoid Studio 2.16.0 under the user LocalAppData Programs folder. No HSII-UE5.zip found in the checked Downloads folder.

## 2026-12-13 resume
UE 5.9 project generation and editor compilation passed. Runtime now looks up six sound waves, spatializes chimes, door, dial and heartbeat, and varies the interval between knocks and whispers. V or gamepad Y adjusts volume in settings. Playback is unverified. RESUME_PROMPT.md contains the next-agent instructions.
