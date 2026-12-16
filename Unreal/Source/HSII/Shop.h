#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "Story.h"
#include "Shop.generated.h"

UCLASS()
class UShopSave : public USaveGame {
 GENERATED_BODY()
public:
 UPROPERTY(BlueprintReadOnly) int32 Stage=0;
 UPROPERTY(BlueprintReadOnly) int32 Trust=0;
 UPROPERTY() int32 Chimes=0;
 // New games start in the player's bedroom (home area, y around 6000).
 UPROPERTY() FVector Position=FVector(-250,6000,100);
 UPROPERTY() bool Receipt=false;
 UPROPERTY() bool Asked=false;
 UPROPERTY() bool Phone=false;
 UPROPERTY() bool Photo=false;
 // Story scenes seen ("seen:<scene>") and choices made ("<scene>:<option index>").
 UPROPERTY() TArray<FString> Story;
 // THE HOUSE (Visage-style mode). Saved only at candles.
 UPROPERTY() bool House=false;
 UPROPERTY() int32 Chapter=1;
 UPROPERTY() int32 MemoryStep=0;
 UPROPERTY() float Sanity=100.f;
 UPROPERTY() float Battery=100.f;
 UPROPERTY() int32 Pills=0;
 UPROPERTY() bool Power=true;
 UPROPERTY() bool Answered=false;
 UPROPERTY() bool FuseReset=false;
 UPROPERTY() bool Ended=false;
 // Ids of items picked up: pills_n, battery_n, photo, card, key. Lights switched on and bulbs blown, by room index.
 UPROPERTY() TArray<FString> Taken;
 UPROPERTY() int32 LightsOn=0;
 UPROPERTY() int32 DeadBulbs=0;
 UPROPERTY() float Yaw=0.f;
 // Chapter one: locks checked (bitmask), the first hunt (0 not yet, 1 coming, 2 survived), the drawer lock.
 UPROPERTY() int32 Locks=0;
 UPROPERTY() int32 FirstHunt=0;
 UPROPERTY() bool DrawerOpen=false;
 // Play timer for playtests: seconds of real play, in total and per chapter (index = chapter - 1). Saved with the game.
 UPROPERTY() float PlayTime=0.f;
 UPROPERTY() TArray<float> ChapterTimes;
};
// Player options persist separately from story checkpoints.
UCLASS()
class UShopSettings : public USaveGame {
 GENERATED_BODY()
public:
 UPROPERTY() float Volume=0.75f;
 UPROPERTY() bool Subtitles=true;
 UPROPERTY() bool Steady=false;
 UPROPERTY() float Sensitivity=1.f;
 UPROPERTY() bool InvertY=false;
 UPROPERTY() float CaptionScale=1.f;
};
// THE HOUSE: plain data for rooms, doors, items and hiding places (owned by AShopPawn).
struct FHouseRoom { FString Name; FBox Box, Box2=FBox(ForceInit); class UPointLightComponent* Lamp=nullptr; FVector Switch; float Flicker=0; };
struct FHouseDoor { AActor* Leaf=nullptr; FVector Hinge; float Closed=0, Swing=90, Open=0, Target=0, Speed=4; };
struct FHouseItem { FString Id, Name; FVector Pos; AActor* Actor=nullptr; int32 Kind=0; }; // 0 pills, 1 battery, 2 key item
struct FHideSpot { FVector Enter, Inside; float Yaw=0; };
UCLASS()
class AShopPawn : public ACharacter {
 GENERATED_BODY()
public:
 AShopPawn();
 // Developer prop gallery (console): Gallery<Add|Light|Look>, used by Show_Props to photograph imported furniture in the real renderer.
 UFUNCTION(Exec) void GalleryAdd(const FString& MeshPath,float X,float Y,float Z,float Yaw,float Scale=1.f);
 UFUNCTION(Exec) void GalleryLight(float X,float Y,float Z,float Intensity,float Radius);
 UFUNCTION(Exec) void GalleryLook(float X,float Y,float Z,float Pitch,float Yaw);
 virtual void Tick(float Dt) override;
 virtual void BeginPlay() override;
 UPROPERTY() TObjectPtr<UShopSave> State;
 UPROPERTY() TObjectPtr<class USpotLightComponent> Torch;
 UPROPERTY() TObjectPtr<class UPointLightComponent> Light;
 UPROPERTY() TObjectPtr<AActor> Door;
 UPROPERTY() TObjectPtr<AActor> Stalker;
 UPROPERTY() TObjectPtr<AActor> ReceiptProp;
 UPROPERTY() TObjectPtr<class UTexture2D> Cover;
 // Original background art, used for location cards, the photograph and the ending.
 UPROPERTY() TObjectPtr<class UTexture2D> HomeArt;
 UPROPERTY() TObjectPtr<class UTexture2D> StreetArt;
 UPROPERTY() TObjectPtr<class UTexture2D> KitchenArt;
 UPROPERTY() TObjectPtr<class UTexture2D> FlatArt;
 UPROPERTY() TObjectPtr<class UTexture2D> CardTex;
 UPROPERTY() TObjectPtr<AActor> Apparition;
 UPROPERTY() TObjectPtr<class UPointLightComponent> HallLight;
 UPROPERTY() TObjectPtr<class UPointLightComponent> TvLight;
 UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> LibraryLights;
 FString CardTitle;
 float CardTime=0, PhoneRing=0, HallFlicker=0, TvTime=0;
 int32 Inspecting=0; // 0 receipt, 1 photograph
 bool ApparitionDone=false, TvDone=false;
 // Scares in the flat after the call. Not saved: a reload replays them.
 UPROPERTY() TObjectPtr<AActor> KitchenChair;
 UPROPERTY() TObjectPtr<AActor> Glimpse;
 bool ChairDone=false, BreathDone=false, GlimpseDone=false;
 // Enhanced Input: movement and look actions with keyboard, mouse and gamepad mappings, built at startup.
 UPROPERTY() TObjectPtr<class UInputAction> MoveAction;
 UPROPERTY() TObjectPtr<class UInputAction> LookAction;
 UPROPERTY() TObjectPtr<class UInputAction> StickLookAction;
 UPROPERTY() TObjectPtr<class UInputMappingContext> Controls;
 bool ControlsAdded=false;
 void BuildControls();
 // First-person view: the camera at eye height, with head bob.
 UPROPERTY() TObjectPtr<class UCameraComponent> View;
 // Jump scares: a figure rushes the camera with a stinger, a jolt and a flash.
 UPROPERTY() TObjectPtr<AActor> Lunger;
 UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> StreetLights;
 float ScareTime=0, ScareFlash=0, DeathDelay=0, BreathClock=0, StreetDark=0;
 int32 ScareCount=0;
 bool BedScareDone=false, StreetScareDone=false, LibScareDone=false;
 FVector BreathAt=FVector::ZeroVector;
 void Scare();
 void TickScare(float Dt);
 // The library hunt: hide, hold your breath, overload the torch to stun it, last until the lights return.
 UPROPERTY() TObjectPtr<AActor> Hunter;
 bool Hunt=false, Hidden=false, Chasing=false, Gasping=false, Overloaded=false;
 float HuntClock=0, BreathHeld=0, StunClock=-1, TorchCharge=0, TorchDead=0, TorchBurst=0, HeardClock=0;
 FVector LastHeard=FVector::ZeroVector;
 int32 PatrolIndex=0;
 // Steering shared by the pursuers: the nearest open heading around solid props.
 FVector Steer(const AActor* Mover,const FVector& Dir) const;
 void StartHunt();
 void EndHunt(bool Survived);
 // Story scenes from the Ren'Py scripts, played in Panel 11 over the frozen 3D view.
 FStoryPlayer Story;
 UPROPERTY() TObjectPtr<class UAudioComponent> Music;
 bool Seen(const FString& Scene) const;
 bool PlayScene(const FString& Scene);
 void PumpStoryAudio();
 // 0 home, 1 street, 2 school library, 3 corner shop, 4 the house. Derived from position so saves and warps stay consistent.
 static int32 AreaOf(const FVector& P){return P.Y>18000.?4:P.Y>10000.?2:P.Y>4000.?0:P.Y<-4000.?1:3;}
 FString Prompt,Message,Typed,SlotPrefix,DeathReason;
 // 0 play, 1 menu, 2 opening, 3 settings, 4 keeper, 5 death, 6 ending, 7 evidence, 8 pause, 9 inspect, 10 dying (scare before the death screen), 11 story scene
 int32 Panel=1, Dial=0, Row=0, Choice=0, SettingsReturn=1;
 float Timer=0,Notice=0,StalkerCue=0;
 bool Steady=false;
 float Phase=0, FootTime=0;
 UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Parts;
 UPROPERTY() TObjectPtr<class UAudioComponent> Footsteps;
 TArray<FVector> Rest;
 bool Subtitles=true, InvertY=false;
 FString Caption;
 float CaptionTime=0, CaptionScale=1.f, Sensitivity=1.f;
 float Volume=0.75f, NextNoise=12.f;
 UPROPERTY() TObjectPtr<class USoundAttenuation> Spatial;
 UPROPERTY() TMap<FName,TObjectPtr<class USoundBase>> Sounds;
 // Every music track, loaded once at start so changing floor or starting a scene never waits on the disk.
 UPROPERTY() TMap<FName,TObjectPtr<class USoundBase>> MusicTracks;
 class USoundBase* MusicTrack(const FString& Name);
 float LungeEye=226.f; // eye height of the jump-scare figure, so its face meets the player's
 void Cue(FName Name, FVector Where, float Pitch=1.f);
 void Save(const FString& Slot);
 void Load(const FString& Slot);
 void SaveSettings();
 void LoadSettings();
 void Die(const FString& Reason);

 // THE HOUSE: one house on three floors (y about 20000). Sanity, light as a resource, a scare director
 // that reads the player, hunts at low sanity, hiding, and saving only at candles. Built in BeginPlay,
 // run by TickHouse (House.cpp).
 TArray<FHouseRoom> Rooms;
 TArray<FHouseDoor> HDoors;
 TArray<FHouseItem> Items;
 TArray<FHideSpot> HideSpots;
 TArray<FVector> Candles;
 UPROPERTY() TArray<TObjectPtr<AActor>> HouseActors;
 UPROPERTY() TObjectPtr<AActor> Ghost;
 UPROPERTY() TObjectPtr<AActor> Peeker;
 FVector PhoneAt, FuseAt, DrawerAt;
 bool Haunting=false, DirectorOn=true;
 float DirectorClock=25.f, SinceHunt=999.f, HauntClock=0.f, PeekClock=0.f, HeartClock=0.f, LungeCooldown=0.f, RingClock=0.f;
 int32 HideIndex=-1, LastEvent=-1, Events=0;
 FRandomStream Dice;
 static constexpr double HouseY=20000.;
 int32 RoomAt(const FVector& P) const;
 bool Lit(const FVector& P) const;
 bool RoomLit(int32 Index) const;
 float FuseClock=0.f, EndClock=0.f;
 int32 LockDigits=0,LockCount=0,Wheel=0;
 void TickMemory(APlayerController* C,bool Use);
 UPROPERTY() TObjectPtr<class UAudioComponent> FloorTone;
 UPROPERTY() TObjectPtr<class UAudioComponent> Dread;
 int32 ToneIndex=-1;
 void MixHouse();
 void StartHouse();
 void ApplyHouse();
 void TickHouse(float Dt,class APlayerController* C,bool Use);
 // Director events: 0 knock, 1 footsteps, 2 slam, 3 flicker, 4 whisper, 5 bulb, 6 fuse, 7 peek, 8 lunge.
 void DirectorEvent(int32 Kind);
 TArray<FVector> HuntPath;
 int32 HuntDestination=-1;
 float HuntStep=0;
 void PlanHunt(int32 From,int32 To);
 void StartHaunt();
 void EndHaunt(bool Survived);
 void Hide(int32 Index);
 FString Journal() const;
 FString HousePrompt;
 // Chapter one stages (not saved: a reload replays the rings and re-arms the first hunt).
 int32 RingsHeard=0;
 float FirstHuntClock=-1.f;
 // Play timer.
 void TrackTime(float Dt);
 void LogTimes(const TCHAR* Why) const;
 static FString Clock(float Seconds);
 FString TimeLine() const;
};
UCLASS()
class AShopHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
UCLASS()
class AShopMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AShopMode();
};
