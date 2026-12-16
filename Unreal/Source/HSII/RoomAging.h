#pragma once
#include "CoreMinimal.h"

// Save order. The wall origin is the first patch, Step follows the path of damage.
struct FRoomFinish {
 const TCHAR* Surface;
 float Scale;
 FLinearColor Fresh,Old,Bulb;
 const TCHAR* Mask;
 FVector Origin,Normal,Step;
 float Width,Height,Onset;
};
inline const FRoomFinish RoomFinishes[]={
 // Hall: tobacco paper, hand marks trailing towards the stairs.
 {TEXT("PHWallpaper"),185,{1.2f,.91f,.56f},{.63f,.37f,.15f},{1,.72f,.4f},TEXT("T_GrimeSmudge"),{110,90,126},{0,-1,0},{100,0,-20},105,78,.10f},
 // Kitchen: sage plaster, grease creeping towards the cupboards.
 {TEXT("PHPlaster"),140,{.55f,.95f,.65f},{.23f,.54f,.24f},{.89f,1,.8f},TEXT("T_GrimeStain"),{-310,286,143},{-1,0,0},{0,83,41},126,113,.16f},
 // Dining: claret damask, dark runs down the head wall.
 {TEXT("PHWallpaper"),245,{1.14f,.45f,.42f},{.59f,.14f,.17f},{1,.65f,.38f},TEXT("T_GrimeStreak"),{-182,590,251},{0,-1,0},{97,0,-47},92,138,.28f},
 // Living: petrol blue paper, smoke collecting under the cornice.
 {TEXT("PHWallpaper"),160,{.39f,.8f,.98f},{.13f,.39f,.49f},{1,.83f,.64f},TEXT("T_GrimeStreak"),{210,229,259},{1,0,0},{0,127,-16},169,136,.32f},
 // Laundry: cold tile, rising tide.
 {TEXT("PHWhiteTile"),105,{.67f,.87f,1.14f},{.32f,.53f,.66f},{.72f,.91f,1},TEXT("T_GrimeStain"),{-840,-271,58},{1,0,0},{0,-91,53},175,138,.06f},
 // Study: dark wood, tarnish at desk height.
 {TEXT("PHFloor"),172,{.83f,.59f,.39f},{.39f,.21f,.09f},{1,.59f,.29f},TEXT("T_GrimeSmudge"),{-334,-590,122},{0,1,0},{61,0,21},115,119,.21f},
 // Stairwell: ochre plaster, descending rain.
 {TEXT("PHPlaster"),220,{1.22f,.72f,.32f},{.67f,.31f,.1f},{1,.76f,.51f},TEXT("T_GrimeStreak"),{688,-590,228},{0,1,0},{-156,0,-65},161,165,.19f},
 // Landing: lilac paper, leak spreading from the ceiling.
 {TEXT("PHWallpaper"),135,{.81f,.65f,1.1f},{.42f,.25f,.58f},{.94f,.81f,1},TEXT("T_GrimeStain"),{417,90,598},{0,-1,0},{-79,0,-41},147,99,.34f},
 // Bath: sea glass, mildew down the tiled corner.
 {TEXT("PHPlaster"),105,{.43f,1,.94f},{.12f,.5f,.42f},{.78f,1,.97f},TEXT("T_GrimeStreak"),{-840,498,590},{1,0,0},{0,-52,-73},94,146,.08f},
 // Child's room: faded butter yellow, low fingerprints.
 {TEXT("PHWallpaper"),95,{1.31f,1.14f,.56f},{.81f,.59f,.19f},{1,.89f,.59f},TEXT("T_GrimeSmudge"),{-290,242,418},{1,0,0},{0,77,9},65,53,.42f},
 // Bedroom: dusty rose, spreading damp over the bed wall.
 {TEXT("PHWallpaper"),215,{1.15f,.7f,.81f},{.56f,.27f,.38f},{1,.69f,.55f},TEXT("T_GrimeStain"),{351,590,579},{0,-1,0},{88,0,-52},175,134,.26f},
 // Office: slate, vertical soot behind the shelves.
 {TEXT("PHPlaster"),165,{.52f,.63f,.83f},{.21f,.29f,.46f},{.8f,.86f,1},TEXT("T_GrimeStreak"),{-840,-220,562},{1,0,0},{0,-112,14},74,187,.23f},
 // Storage: bare concrete, rust seeping along a seam.
 {TEXT("PHConcrete"),190,{1.05f,.68f,.49f},{.57f,.25f,.13f},{1,.54f,.32f},TEXT("T_GrimeStain"),{392,-590,523},{0,1,0},{151,0,5},187,76,.12f},
 // Cellar: mineral bloom climbing the masonry.
 {TEXT("PHCellarWall"),285,{.64f,.78f,.56f},{.24f,.41f,.22f},{.77f,1,.7f},TEXT("T_GrimeStain"),{-840,-280,-266},{1,0,0},{0,237,62},346,157,.02f}
};
