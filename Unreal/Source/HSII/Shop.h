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
 // How many of the lost people have spoken at home in the act chapters, in the first game's order.
 UPROPERTY() int32 GuiltSaid=0;
 UPROPERTY() float Sanity=100.f;
 UPROPERTY() float Battery=100.f;
 UPROPERTY() int32 Pills=0;
 // Spare battery packs carried (up to three), and whether the basement lockbox has been opened.
 UPROPERTY() int32 Spares=0;
 UPROPERTY() bool BoxOpen=false;
 // The player's history from HS of Death: the ending, who survived the school and the festival, and how each of the others died
 // (0 too slow, 1 went to someone else, 2 a mistake). Set on the opening card; the dead are the ones who come back.
 UPROPERTY() FString Ending=TEXT("Free");
 UPROPERTY() FString School=TEXT("Willow");
 UPROPERTY() FString Festival=TEXT("Emma");
 UPROPERTY() TArray<FString> Lost;
 UPROPERTY() TArray<int32> LostCause;
 UPROPERTY() bool HistoryHidden=false;
 // Which phone Ace carries (AShopPawn::Phones): its flashlight and battery.
 UPROPERTY() int32 Handset=0;
 // The house rearranges itself around Ace's guilt: Loops counts how often he has left the hall,
 // Noticed which of the lost people's walls he has stood and read.
 UPROPERTY() int32 Loops=0;
 UPROPERTY() int32 Noticed=0;
 // How far the house has rotted, 0..1: it creeps up while Ace stays, and failures push it on (walls darken, grime spreads).
 UPROPERTY() float Rot=0.f;
 UPROPERTY() bool Power=true;
 UPROPERTY() bool Answered=false;
 UPROPERTY() bool FuseReset=false;
 UPROPERTY() bool Ended=false;
 // Ids of items picked up: pills_n, battery_n, photo, card, key. Lights switched on and bulbs blown, by room index.
 UPROPERTY() TArray<FString> Taken;
 UPROPERTY() int32 LightsOn=0;
 UPROPERTY() int32 DeadBulbs=0;
 UPROPERTY() float Yaw=0.f;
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
 // 0 Auto, 1 TSR, 2 DLSS, 3 FSR. FrameGen: 0 off, else generated frames per rendered frame (1..3).
 UPROPERTY() int32 Upscaler=0;
 UPROPERTY() int32 FrameGen=0;
};
// THE HOUSE: plain data for rooms, doors, items and hiding places (owned by AShopPawn).
struct FHouseRoom {
 FString Name; FBox Box, Box2=FBox(ForceInit); class UPointLightComponent* Lamp=nullptr; FVector Switch; float Flicker=0;
 // Table and desk lamps on the same switch: their bulbs, and shades that glow while lit.
 TArray<class UPointLightComponent*> Extra; TArray<class UMaterialInstanceDynamic*> Shades;
 void SetOn(bool On);
};
struct FHouseDoor { AActor* Leaf=nullptr; FVector Hinge; float Closed=0, Swing=90, Open=0, Target=0, Speed=4; };
struct FHouseItem { FString Id, Name; FVector Pos; AActor* Actor=nullptr; int32 Kind=0; }; // 0 pills, 1 battery, 2 key item
struct FHideSpot { FVector Enter, Inside; float Yaw=0; };
// One lost person's wall. Actor (kept alive by GuiltActors) holds the writing; Late is the line that appears after Ace looks away.
struct FGuiltWall { int32 Room=0, Cause=0; FString Name; FVector At=FVector::ZeroVector; AActor* Actor=nullptr; class UTextRenderComponent* Late=nullptr; bool Written=false, Away=false, LateShown=false; };
// A clickable menu area drawn by the HUD last frame: a click acts as Key; Row (if set) is the row or choice it selects.
struct FMenuHit { FBox2D Box; FKey Key; int32 Row=-1; };
UCLASS()
class AShopPawn : public ACharacter {
 GENERATED_BODY()
public:
 AShopPawn();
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
 FString NextGuilt();
 void PlayAtHome(const TCHAR* Main);
 void StoryDone();
 TArray<FString> SceneQueue;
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
 // Every variant of every cue, kept alive here; Variants indexes them by cue.
 UPROPERTY() TArray<TObjectPtr<class USoundBase>> AllSounds;
 TMap<FName,TArray<class USoundBase*>> Variants;
 // The thing speaks. Moods: ambient, haunt, spot, approach, hidden, survived, death. Never the same line twice running.
 void Whisper(const TCHAR* Mood,FVector Where);
 TMap<FString,int32> LastLine;
 float WhisperClock=0;
 bool WasChasing=false;
 int32 ViewportY=0;
 // Mouse in menus (HUD fills MenuHits each frame for MenuHitsPanel).
 // Lamp shade materials switched with their rooms (FHouseRoom::Shades): held here so they are not collected.
 UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> LampShades;
 TArray<FMenuHit> MenuHits; int32 MenuHitsPanel=-1; bool MenuCursor=false; FVector2D LastMouse=FVector2D(-1,-1);
 // Automation: a mouse position (and optional click) used for one frame instead of the real cursor.
 FVector2D TestMouse; bool TestMouseSet=false, TestClick=false;
 const FMenuHit* FindMenuHit(FKey Key,int32 HitRow=-1) const {
  for(const FMenuHit& M:MenuHits)if(M.Key==Key&&M.Row==HitRow)return &M;
  return nullptr;
 }
 // Upscaling and frame generation (Settings rows 7 and 8). The vendor plugins are optional: what the
 // machine supports is probed at run time through reflection and console variables.
 int32 Upscaler=0, FrameGen=0;
 FString UpscalerActive, FrameGenActive;
 bool UpscalerDirty=true;
 void ApplyUpscaler();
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
 // The basement lockbox that keeps the meter key. Its code is the hour the phone rang.
 FVector LockboxAt=FVector::ZeroVector; UPROPERTY() TObjectPtr<AActor> LockLid; FString BoxEntry; int32 BoxWheel=0;
 // The hunter: rooms left to search after it loses you, time spent in the current one, listening outside a closet,
 // and the rooms it has passed through (their lights stay off after the hunt).
 TArray<int32> SearchRooms; float SearchLinger=0.f, ListenClock=-1.f, ListenCooldown=0.f; int32 HuntedRooms=0; bool WasAlert=false;
 // 1 on each heartbeat at low sanity, decaying to 0 (drives the screen pulse).
 float HeartPulse() const;
 // The history questions on the opening card. 0: the first question, 1 ending, 2 school, 3 festival, 4+ how each one died,
 // PhoneStep: which phone Ace carries.
 int32 HistStep=0;
 static constexpr int32 PhoneStep=100;
 // The handset in view, its body slot, a body finish per phone, and the chosen phone's light and drain.
 UPROPERTY() TObjectPtr<class UStaticMeshComponent> Handheld;
 int32 HandBody=-1;
 UPROPERTY() TArray<TObjectPtr<class UMaterialInterface>> PhoneBodies;
 float PhoneLight=1.f, PhoneDrain=1.f;
 void ApplyPhone();
 // Guilt shifts (House.cpp): each lost person's name and failure appears on a wall of a room while Ace is
 // elsewhere, one more each time he leaves the hall; the hall itself changes on every loop.
 TArray<FGuiltWall> GuiltWalls; UPROPERTY() TArray<TObjectPtr<AActor>> GuiltActors; bool HallLampKept=false; FString GuiltFor; int32 GuiltHere=-1; bool HallRang=false, GuiltPaused=false; // paused: the route tests hold it still
 UPROPERTY() TArray<TObjectPtr<AActor>> HallFrames; TArray<FRotator> HallFrameRot;
 UPROPERTY() TObjectPtr<AActor> HallScrawl; FLinearColor HallLampColor=FLinearColor::White;
 void BuildGuilt();
 void ApplyGuilt(bool Force=false);
 void TickGuilt(const FVector& Me,const FVector& Eye,const FVector& Gaze);
 AActor* ScrawlActor(const FVector& At,const FRotator& Rot);
 class UTextRenderComponent* ScrawlText(AActor* A,const FString& Text,const FVector& Local,float Roll,float Size,FColor Color);
 UPROPERTY() TObjectPtr<class UStaticMesh> GuiltCube; UPROPERTY() TObjectPtr<class UMaterialInterface> GuiltPaint;
 void HistoryDefault(bool Random);
 TArray<FString> HistoryOptions(FString& Question) const;
 bool HistoryPick(int32 Index);
 void FillStoryVars();
 // The decay: wall materials and grime decals with their clean values, re-tinted as State->Rot changes.
 UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> RotWalls;
 TArray<FLinearColor> RotWallTint;
 UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> RotDecals;
 TArray<float> RotDecalOpacity;
 TArray<float> RotStart;
 float RotApplied=-1.f;
 void ApplyRot();
 void TickMemory(APlayerController* C,bool Use);
 UPROPERTY() TObjectPtr<class UAudioComponent> FloorTone;
 UPROPERTY() TObjectPtr<class UAudioComponent> Dread;
 int32 ToneIndex=-1;
 void MixHouse();
 void StartHouse();
 void ApplyHouse();
 void TickHouse(float Dt,class APlayerController* C,bool Use);
 // Director events: 0 knock, 1 footsteps, 2 slam, 3 flicker, 4 whisper, 5 bulb, 6 fuse, 7 peek, 8 lunge,
 // 9 kitchen radio, 10 wall crawl, 11 television, 12 falling picture, 13 mirror figure, 14 the study door becomes wall.
 void DirectorEvent(int32 Kind);
 // Picks the next event from the tier pool without repeating any of the last three.
 int32 PickEvent(int32 Tier);
 TArray<int32> Recent;
 // 11: the living-room television switches itself on.
 UPROPERTY() TObjectPtr<AActor> HouseTvScreen;
 UPROPERTY() TObjectPtr<class UPointLightComponent> HouseTvLight;
 float HouseTvClock=0;
 // 12: framed pictures that come off the wall. FrameFall: <0 hanging, 0..1 falling, >=1 on the floor.
 UPROPERTY() TArray<TObjectPtr<AActor>> Frames;
 TArray<FTransform> FrameRest;
 TArray<float> FrameFall;
 TArray<double> FrameFloor;
 // 13: the bathroom mirror is a live scene capture. A figure stands behind you only in the reflection.
 UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> MirrorCam;
 UPROPERTY() TObjectPtr<AActor> MirrorFigure;
 UPROPERTY() TObjectPtr<class UPointLightComponent> MirrorGlow;
 FVector MirrorAt=FVector::ZeroVector;
 UPROPERTY() TObjectPtr<AActor> Reflection;
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ReflectionEyes;
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ReflectionBrows;
 UPROPERTY() TObjectPtr<UStaticMeshComponent> ReflectionMouth;
 float ReflectionFear=0;
 float MirrorClock=0;
 bool MirrorSeen=false;
 // 14: the study doorway is plastered over while you are not looking, and comes back later.
 UPROPERTY() TObjectPtr<AActor> DoorPlug;
 float DoorGone=0;
 void ResetEvents();
 void TickEvents(float Dt,const FVector& Eye,const FVector& Gaze);
 TArray<FVector> HuntPath;
 int32 HuntDestination=-1;
 float HuntStep=0;
 void PlanHunt(int32 From,int32 To);
 void StartHaunt();
 void EndHaunt(bool Survived);
 void Hide(int32 Index);
 FString Journal() const;
 FString HousePrompt;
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
