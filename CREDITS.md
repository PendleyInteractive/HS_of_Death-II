# HS of Death II - Third-party asset credits

Third-party 3D models used in HS of Death II, with each creator's name.
The first table lists models downloaded free from RenderHub under its
**Extended Use License**, which allows use in commercial games. The license does
not require credit, but Pendley Interactive credits each creator anyway. The Fab table
below has its own licenses; CC BY ones require the credit.
Raw model files are kept in `LocalSources/` (not committed) and are
never redistributed outside the packaged game.

| Model | Creator | Source page | Used for | Downloaded |
|---|---|---|---|---|
| Old TV Set Type 1 | MMr3dLab | https://www.renderhub.com/mmr3dlab/tv-rubin-714-old | Flat: the TV that switches on by itself; house living room | 2026-12-14 |
| Old Telephone X1 | chhatrashal | https://www.renderhub.com/chhatrashal/old-telephone-x1 | House hall: the telephone you answer | 2026-12-14 |
| Props Old Dirty Chair | MC3D57 | https://www.renderhub.com/mc3d57/props-old-dirty-chair | Flat: the kitchen chair scare; house kitchen chairs | 2026-12-14 |
| Industrial Pipes Asset Pack | MagicCGIStudios | https://www.renderhub.com/magiccgistudios/industrial-pipes-asset-pack | Corner shop machine-room risers; house basement pipes, valve and gauge | 2026-12-14 |

### From Fab (free)

| Model | Creator | Source page | License | Used for | Downloaded |
|---|---|---|---|---|---|
| Old Furniture Pack | BB Arts | https://www.fab.com/listings/2e77512a-87a4-4992-8d80-02f0e8d07b7f | Creative Commons Attribution (CC BY 4.0) - credit required | House: couch and rug (living room), dining table and chairs, bookcases (study, child's room, office, basement) | 2026-12-14 |
| Abandoned Old Horror Mansion Hotel | karaman | https://www.fab.com/listings/37f8557e-9579-4322-ab5b-7aa5a2cf3cf4 | Fab Standard License, Personal tier (free; for creators under $100k a year in revenue or funding - buy the Professional tier, $9.99, if that changes) | House: Victorian chair in the hall, lantern chandeliers in the hall and dining room | 2026-12-14 |
| German Shepherd 3D Dog Model (rigged, 8 animations) | RetroStyle Games | https://www.fab.com/listings/5ffcabde-3356-4d75-b98e-580825f15e47 | Fab Standard License (free) | House living room: the family dog, idle breathing (`/Game/Env/Creatures/Dog`, imported by `Unreal/import_dog.py`) | 2026-12-14 |
| Realistic 3D Child Character Free Ready for Animation | NoEdge | https://www.fab.com/listings/fb5d19ef-48ac-450c-ae3e-1bd2a5ee5d7d | Fab Standard License, Personal tier (free; Professional tier is paid if revenue or funding passes $100k a year). Not AI-generated | House and flat: the pale boy, posed still and seen briefly (the peeker, the figure at the door, the figure in the corner). `RH_GhostChild`, made by `Tools/blender/ghost_child.py` | 2026-12-15 |
| Zombie Number 10 - Animated (rigged, 12 animations) | Tony Flanagan | https://www.fab.com/listings/a9d3d190-893e-4e08-a17d-e7a656eb02c5 | Creative Commons Attribution (CC BY 4.0) - credit required. Not AI-generated | Everything that moves: the house hunt, the library hunter, the shop pursuer, the jump scares (`/Game/Env/Creatures/Zombie`, `Tools/blender/zombie_prep.py` + `Unreal/import_zombie.py`) | 2026-12-15 |

CC BY 4.0 attribution for the Old Furniture Pack: "Old Furniture Pack" by BB Arts, https://www.fab.com/listings/2e77512a-87a4-4992-8d80-02f0e8d07b7f,
licensed under CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/). Changes: pieces separated, rescaled, textures reduced to 1024 px.
The mansion pack's chandelier is named `lantern_chandelier_01`, which matches Poly Haven's CC0 "Lantern Chandelier 01"; no credit is
required for CC0, but it is noted here.

CC BY 4.0 attribution for the zombie: "Zombie Number 10 - Animated" by Tony Flanagan,
https://www.fab.com/listings/a9d3d190-893e-4e08-a17d-e7a656eb02c5, licensed under CC BY 4.0
(https://creativecommons.org/licenses/by/4.0/). Changes: meshes joined, rig rescaled to metres, walk/run/crawl
clips made to play in place, T-pose clip removed, textures reduced to 1024 px.
The child (NoEdge) was posed and baked to a still mesh, recoloured pale, with teeth, tongue and tear lines removed.

Where each model is used in the game: Unreal assets `/Game/Env/Props/RH_*`, normalized by
`Tools/blender/rh_props.py` and imported by `Unreal/import_rh.py`. The TV is used in the flat and the house
living room; the telephone (on a plain hall table) in the house hall.

**AI disclosure:** the source files of "Props Old Dirty Chair" are named `Meshy_AI_...`, which indicates it was
generated with the Meshy AI tool, although the RenderHub listing did not mark it as AI-made. Declare it in
Steam's AI content disclosure, or replace it before release.

## Downloaded, not yet in the game

Move a row up into the table above (and into the in-game text) when the asset is placed in the game.

| Model | Creator | Source page | License | Planned for | Downloaded |
|---|---|---|---|---|---|
| Gas & Dash Free - Modular Gas Station Convenience Store | RetroStyle-Games | https://www.turbosquid.com/3d-models/gas-and-dash-free-modular-gas-station-convenience-store-3d-model-2643197 | TurboSquid Standard License (free) | Corner shop interior: shelves, counter, register, freezers | 2026-12-14 |
| Modular Interior Wall (Victorian panel and wallpaper, 4 m) | Quixel Megascans | https://www.fab.com/listings/fecd3e6a-7afd-4a1f-87a1-14793086a249 | Fab Standard License (free) | House walls, once the house is rebuilt from wall pieces | 2026-12-14 |
| Modular Wooden Staircase | Quixel Megascans | https://www.fab.com/listings/738e3632-d178-428b-a591-108d4e9f3851 | Fab Standard License (free) | House stairs | 2026-12-14 |
| Modular Wooden Wall Kit | Quixel Megascans | https://www.fab.com/listings/6f7b244d-a497-427b-8cc2-e98524579346 | Fab Standard License (free) | House wall panelling | 2026-12-14 |
| Abandoned Room Interior | Jimbogies | https://www.fab.com/listings/f64db0d5-d098-412b-9a93-92114d915af2 | CC BY 4.0 | Probably unused: a plain, low-detail room | 2026-12-14 |
| Customizable House Interior Kit - Clean & Post-Apocalyptic Props | Anjo | https://www.fab.com/listings/937d6d86-b6f7-4964-baea-b432b679f3c5 | Fab Standard License (free). **Marked "Generated with AI"** | Clean / ruined versions of the same rooms (P.T.-style changes). In the Fab library only: Unreal format, so it must be added to the project from the Epic Games Launcher | 2026-12-14 (library) |

Raw files are in `LocalSources/Fab/` (not committed).

Not downloaded yet: "Cozy Library - Unreal Engine" by karamanserhat
(https://www.turbosquid.com/3d-models/3d-cozy-library-unreal-engine-2261661, Standard License, free). It is in
the TurboSquid account's downloads list, but its file links did not start a download from the browser session.

## In-game credits text

    3D models via RenderHub:
      Old TV Set Type 1 - MMr3dLab
      Old Telephone X1 - chhatrashal
      Props Old Dirty Chair - MC3D57
      Industrial Pipes Asset Pack - MagicCGIStudios
    Via Fab:
      Old Furniture Pack - BB Arts (CC BY 4.0)
      Abandoned Old Horror Mansion Hotel - karaman
      German Shepherd 3D Dog Model - RetroStyle Games
      Realistic 3D Child Character - NoEdge
      Zombie Number 10 - Tony Flanagan (CC BY 4.0)

The same lines are drawn at the bottom of the title screen (Shop.cpp, title menu).

When adding a model, add a row here and a line to the in-game credits text.
Check the license tag on the model's page first; skip anything marked
"Personal Use Only" or "Editorial Use Only".

Furniture and props from Poly Haven (polyhaven.com), all CC0 (public domain). Credited anyway:
  Gothic Bed 01 - Kirill Sannikov
  Old Bed Frame - Luca B
  Vintage Day Bed - Aron Łyczek
  Painted Wooden Nightstand - Kirill Sannikov
  Classic Nightstand 01 - Kirill Sannikov
  Alarm Clock 01 - Yann Kervran, James Ray Cock
  Wooden Chair 01 - Jake Mobley
  Green Chair 01 - Kirill Sannikov
  Gallinera Chair - Ulan Cabanilla
  Rockingchair 01 - Jorge Camacho
  Dining Chair 02 - James Ray Cock
  Dining Table - Aron Łyczek
  Wooden Table 01 - Ethan Place
  Coffee Table 01 - Fernando Quinn
  Side Table 01 - James Ray Cock
  Sofa 01 - Kirill Sannikov
  Arm Chair 01 - Kirill Sannikov
  Tea Set 01 - James Ray Cock, Rico Cilliers, Jurita Burger
  Brass Goblets - Tina
  Jug 01 - Kuutti Siitonen
  Vintage Oil Lamp - Monsta3D
  Desk Lamp Arm 01 - Yann Kervran, Kuutti Siitonen
  Mantel Clock 01 - Yann Kervran, Rico Cilliers
  Book Encyclopedia Set 01 - John Malcolm
  Wooden Bookshelf Worn - Ulan Cabanilla
  Painted Wooden Cabinet 02 - Kirill Sannikov
  Gothic Commode 01 - Kirill Sannikov
  Ornate Mirror 01 - James Ray Cock
  Hanging Picture Frame 03 - James Ray Cock
  Vintage Radio Transceiver - Mateusz Sadek
  Cassette Player - Oday Abuzaeed
  Vintage Electric Kettle - SV Garip
  Electric Stove - Kuutti Siitonen
  Antique Ceramic Vase 01 - James Ray Cock
  Wooden Bowl 01 - Oliver Harries
  Vintage Telephone Wall Clock - Adrian C
  Throw Pillows 01 - Serhii Khromov
  Can Rusted - Rahul Chaudhary
Note: a desk telephone is not on Poly Haven; the telephone stays Old Telephone X1 (RenderHub).

Textures from Poly Haven (CC0):
  Worn Plaster Wall - Dimitrios Savva
  Dark Planks - Rob Tuytel
