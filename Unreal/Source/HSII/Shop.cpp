#include "Shop.h"
#include "ShopRules.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Misc/PackageName.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetRegistry/AssetData.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/CollisionProfile.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "Engine/LocalPlayer.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"

// The zombie mesh faces its own +Y after the glTF import; the game's figures face +X.
static constexpr float ZombieYaw=-90.f;
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,HSII,"HSII");
AShopMode::AShopMode(){ DefaultPawnClass=AShopPawn::StaticClass(); HUDClass=AShopHUD::StaticClass(); }
AShopPawn::AShopPawn(){
 PrimaryActorTick.bCanEverTick=true;
 auto Arm=CreateDefaultSubobject<USpringArmComponent>("Arm");
 // First person: the arm is only a pivot at eye height (about 160 cm above the floor).
 Arm->SetupAttachment(GetRootComponent()); Arm->TargetArmLength=0; Arm->bUsePawnControlRotation=true;
 Arm->bDoCollisionTest=false; Arm->SetRelativeLocation(FVector(0,0,64));
 auto Cam=CreateDefaultSubobject<UCameraComponent>("View"); Cam->SetupAttachment(Arm); View=Cam;
 Cam->PostProcessSettings.bOverride_AutoExposureBias=true;
 Cam->PostProcessSettings.AutoExposureBias=-1.6f;
 Torch=CreateDefaultSubobject<USpotLightComponent>("Torch"); Torch->SetupAttachment(Cam);
 // A phone torch, held low and to the right.
 Torch->SetRelativeLocation(FVector(12,14,-16)); Torch->Intensity=4500; Torch->AttenuationRadius=1450;
 Torch->SetOuterConeAngle(26);
 // Shadows and a visible beam in the fog: the torch is the main light most of the time.
 Torch->SetCastShadows(true); Torch->SetVolumetricScatteringIntensity(2.5f);
 // Film look: grain, vignette, a little fringe and bloom. The house adds more as sanity drops.
 auto& PP=Cam->PostProcessSettings;
 PP.bOverride_FilmGrainIntensity=true; PP.FilmGrainIntensity=.22f;
 PP.bOverride_VignetteIntensity=true; PP.VignetteIntensity=.55f;
 PP.bOverride_SceneFringeIntensity=true; PP.SceneFringeIntensity=.35f;
 PP.bOverride_BloomIntensity=true; PP.BloomIntensity=.7f;
 GetCharacterMovement()->MaxWalkSpeed=250;
}
void AShopPawn::Cue(FName Name,FVector Where,float Pitch){
 if(Name==TEXT("knock_three"))Caption=TEXT("[Three knocks at the door]");
 else if(Name==TEXT("whisper_behind"))Caption=TEXT("[Whisper behind you]");
 else if(Name==TEXT("door_open_creaky"))Caption=TEXT("[The door creaks open]");
 else if(Name==TEXT("heartbeat_fast"))Caption=TEXT("[Heartbeat quickens]");
 else if(Name==TEXT("clock_chime"))Caption=TEXT("[Chime]");
 else if(Name==TEXT("cellphone_ring"))Caption=TEXT("[Phone ringing]");
 else if(Name==TEXT("static_burst"))Caption=TEXT("[Television static]");
 else if(Name==TEXT("door_close"))Caption=TEXT("[A door slams somewhere in the apartment]");
 else if(Name==TEXT("chair_squeaky"))Caption=TEXT("[A chair scrapes]");
 else if(Name==TEXT("breathing"))Caption=TEXT("[Breathing, not yours]");
 else if(Name==TEXT("stinger_slam"))Caption=TEXT("[Bang]");
 else if(Name==TEXT("whisper_found"))Caption=TEXT("[Whisper: found you]");
 else if(Name==TEXT("footsteps_slow"))Caption=TEXT("[Slow footsteps]");
 else if(Name==TEXT("heartbeat_slow"))Caption=TEXT("[Your heartbeat]");
 else if(Name==TEXT("thud_01"))Caption=TEXT("[Thud]");
 else if(Name==TEXT("glass_break_01"))Caption=TEXT("[Glass breaks]");
 else if(Name==TEXT("stinger_braam"))Caption=TEXT("[A low blare]");
 else Caption=TEXT("[Click]");
 CaptionTime=1.5f;
 if(auto Sound=Sounds.Find(Name); Sound && Volume>0)
  UGameplayStatics::PlaySoundAtLocation(this,Sound->Get(),Where,Volume,Pitch,0.f,Spatial);
}
void AShopPawn::BuildControls(){
 Controls=NewObject<UInputMappingContext>(this,TEXT("IMC_Shop"));
 auto Make=[&](const TCHAR* Name){
  auto A=NewObject<UInputAction>(this,Name);A->ValueType=EInputActionValueType::Axis2D;return A;
 };
 MoveAction=Make(TEXT("IA_Move"));LookAction=Make(TEXT("IA_Look"));StickLookAction=Make(TEXT("IA_StickLook"));
 // Move: X is strafe (right positive), Y is forward.
 auto Map=[&](UInputAction* A,FKey K,bool Swizzle,bool Negate){
  auto& M=Controls->MapKey(A,K);
  if(Swizzle)M.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Controls));
  if(Negate)M.Modifiers.Add(NewObject<UInputModifierNegate>(Controls));
 };
 Map(MoveAction,EKeys::W,true,false);Map(MoveAction,EKeys::S,true,true);
 Map(MoveAction,EKeys::D,false,false);Map(MoveAction,EKeys::A,false,true);
 Controls->MapKey(MoveAction,EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Controls));
 Controls->MapKey(LookAction,EKeys::Mouse2D);
 Controls->MapKey(StickLookAction,EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Controls));
}
void AShopPawn::BeginPlay(){
 Super::BeginPlay();
 BuildControls();
 Spatial=NewObject<USoundAttenuation>(this);
 Spatial->Attenuation.bSpatialize=true;
 Spatial->Attenuation.bAttenuate=true;
 Spatial->Attenuation.AttenuationShapeExtents=FVector(200,0,0);
 Spatial->Attenuation.FalloffDistance=1500;
 for(const TCHAR* Key:{TEXT("footsteps_normal"),TEXT("clock_chime"),TEXT("knock_three"),TEXT("door_open_creaky"),TEXT("heartbeat_fast"),TEXT("whisper_behind"),TEXT("clock_tick_tock_01"),
  TEXT("cellphone_ring"),TEXT("static_burst"),TEXT("door_close"),TEXT("chair_squeaky"),TEXT("breathing"),TEXT("stinger_slam"),TEXT("whisper_found"),
  TEXT("footsteps_slow"),TEXT("heartbeat_slow"),TEXT("thud_01"),TEXT("glass_break_01"),TEXT("stinger_braam")}){
  const FString Path=FString(TEXT("/Game/Archive/game/audio/sfx/"))+Key;
  if(FPackageName::DoesPackageExist(Path)){
   if(auto Sound=LoadObject<USoundBase>(nullptr,*(Path+TEXT(".")+Key))) Sounds.Add(FName(Key),Sound);
  }
 }
 // Load all the remaining sound effects and every music track now. Loading them the first time they play
 // stalled the game thread for 70-235 ms (floor changes, story scenes).
 {
  TArray<FAssetData> Found;
  IAssetRegistry::GetChecked().GetAssetsByPath(TEXT("/Game/Archive/game/audio"),Found,true);
  for(const FAssetData& A:Found){
   const bool IsMusic=A.PackagePath.ToString().EndsWith(TEXT("/music"));
   TMap<FName,TObjectPtr<USoundBase>>& Into=IsMusic?MusicTracks:Sounds;
   if(Into.Contains(A.AssetName))continue;
   if(auto S=Cast<USoundBase>(A.GetAsset()))Into.Add(A.AssetName,S);
  }
  UE_LOG(LogTemp,Log,TEXT("HSII: preloaded %d sounds, %d music tracks"),Sounds.Num(),MusicTracks.Num());
 }
 LoadSettings();
 Footsteps=NewObject<UAudioComponent>(this);
 Footsteps->SetupAttachment(GetRootComponent());
 Footsteps->bAutoActivate=false;
 Footsteps->RegisterComponent();
 Footsteps->SetSound(Sounds.FindRef(TEXT("footsteps_normal")));
 Cover=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Archive/game/images/bg/LibraryStudyArea_Night1.LibraryStudyArea_Night1"));
 auto Art=[](const TCHAR* Name){return LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Archive/game/images/bg/%s.%s"),Name,Name));};
 HomeArt=Art(TEXT("PlayerHomeM_Morning3"));
 StreetArt=Art(TEXT("2colorSepia_Residentialarea_Morning"));
 KitchenArt=Art(TEXT("2colorSepia_KitchenMessy_Morning2"));
 FlatArt=Art(TEXT("Apartment2Inside_Night"));
 State=NewObject<UShopSave>(this);
 SetActorLocation(State->Position,false,nullptr,ETeleportType::TeleportPhysics);
 auto Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 auto Drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shop/M_Shop.M_Shop"));
 if(!Base||!Cube||!Ball||!Drum){UE_LOG(LogTemp,Error,TEXT("Shop geometry missing"));return;}
 auto Paint=[&](FLinearColor Color,float Rough=.6f,float Glow=0.f){
  auto Mat=UMaterialInstanceDynamic::Create(Base,this);
  Mat->SetVectorParameterValue(TEXT("Tint"),Color);
  Mat->SetVectorParameterValue(TEXT("Glow"),Color*Glow);
  Mat->SetScalarParameterValue(TEXT("Rough"),Rough);
  return Mat;
 };
 // Textured surfaces: Blender-baked colour, roughness and normal maps (Tools/blender/textures.py), projected
 // in world space by M_Surface (Unreal/make_surfaces.py), so boxes and props need no UVs. Size is cm per tile.
 auto SurfBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Env/M_Surface.M_Surface"));
 auto Surface=[&](const TCHAR* Tex,FLinearColor Tint,float Size,float Rough=1.f)->UMaterialInstanceDynamic*{
  if(!SurfBase)return Paint(Tint*.3f,.7f);
  auto T=[&](const TCHAR* Suffix){return LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Env/Textures/T_%s_%s.T_%s_%s"),Tex,Suffix,Tex,Suffix));};
  auto Mat=UMaterialInstanceDynamic::Create(SurfBase,this);
  Mat->SetTextureParameterValue(TEXT("Color"),T(TEXT("C")));
  Mat->SetTextureParameterValue(TEXT("Rough"),T(TEXT("R")));
  Mat->SetTextureParameterValue(TEXT("Normal"),T(TEXT("N")));
  Mat->SetVectorParameterValue(TEXT("Tint"),Tint);
  Mat->SetScalarParameterValue(TEXT("Size"),Size);
  Mat->SetScalarParameterValue(TEXT("RoughScale"),Rough);
  return Mat;
 };
 auto Wall=Surface(TEXT("Wallpaper"),{.55,.7,.65},170), Floor=Surface(TEXT("Tiles"),{.45,.47,.47},160,.6f);
 auto Steel=Paint({.045,.055,.06},.35f),Wood=Surface(TEXT("Wood"),{1,1,1},120);
 auto Ivory=Paint({.68,.61,.42}),Rust=Paint({.33,.06,.024},.43f);
 auto Gold=Paint({.91,.47,.12},.4f,.18f),Ink=Paint({.012,.018,.026});
 auto Blue=Paint({.04,.38,.9},.4f,1.2f),Ice=Paint({.6,.95,1},.4f,4);
 auto Red=Paint({1,.048,.01},.4f,4), Coat=Paint({.065,.09,.135});
 auto Box=[&](FVector Pos,FVector Size,UMaterialInterface* Mat,UStaticMesh* Shape=nullptr,bool Solid=true,AActor* Parent=nullptr){
  auto A=Parent?Parent:GetWorld()->SpawnActor<AActor>();
  auto M=NewObject<UStaticMeshComponent>(A);
  if(Parent){M->SetupAttachment(A->GetRootComponent());Parts.Add(M);Rest.Add(Pos);} else A->SetRootComponent(M);
  if(!Solid){M->SetCollisionEnabled(ECollisionEnabled::NoCollision);if(Parent)M->SetCastShadow(false);}
  M->SetStaticMesh(Shape?Shape:Cube);M->SetMaterial(0,Mat);
  M->SetRelativeLocation(Pos);M->SetRelativeScale3D(Size);M->RegisterComponent();
  return A;
 };
 TMap<TPair<UStaticMesh*,UMaterialInterface*>,UInstancedStaticMeshComponent*> Groups;
 auto Detail=[&](FVector Pos,FVector Size,UMaterialInterface* Mat,UStaticMesh* Shape=nullptr){
  // Static set dressing shares draw calls by mesh and finish. Only solid scenery casts shadows.
  UStaticMesh* MeshAsset=Shape?Shape:Cube;
  auto& Batch=Groups.FindOrAdd(TPair<UStaticMesh*,UMaterialInterface*>(MeshAsset,Mat));
  if(!Batch){
   auto OwnerActor=GetWorld()->SpawnActor<AActor>();
   Batch=NewObject<UInstancedStaticMeshComponent>(OwnerActor);
   OwnerActor->SetRootComponent(Batch);
   Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Batch->SetCanEverAffectNavigation(false);
   Batch->SetCastShadow(false);
   Batch->SetStaticMesh(MeshAsset);
   Batch->SetMaterial(0,Mat);
   Batch->RegisterComponent();
  }
  Batch->AddInstance(FTransform(FQuat::Identity,Pos,Size));
 };
 Box({400,0,-10},{20,14,.2},Floor);
 Box({400,0,410},{20,14,.2},Steel);
 // Machine-room risers: the Industrial Pipes pack's straight pipe (CREDITS.md), stretched floor to ceiling,
 // with its own materials. Like the Detail set dressing they have no collision. False if the asset is missing.
 // Plain components, not instances: the imported glTF materials are not flagged for instancing.
 UStaticMesh* PipeMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Env/Props/RH_PipeStraight.RH_PipeStraight"));
 auto ShopPipe=[&](FVector Pos)->bool{
  if(!PipeMesh)return false;
  auto OwnerActor=GetWorld()->SpawnActor<AActor>();
  auto Pipe=NewObject<UStaticMeshComponent>(OwnerActor);
  OwnerActor->SetRootComponent(Pipe);
  Pipe->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Pipe->SetCanEverAffectNavigation(false);
  Pipe->SetStaticMesh(PipeMesh);
  Pipe->SetRelativeLocation(Pos);Pipe->SetRelativeScale3D(FVector(1,1,334./278.9));
  Pipe->RegisterComponent();
  // An invisible solid post, so the player and the pursuer's steering both treat the riser as an obstacle.
  auto Post=NewObject<UCapsuleComponent>(OwnerActor);
  Post->SetupAttachment(Pipe);Post->SetAbsolute(false,false,true);
  Post->InitCapsuleSize(20,167);Post->SetRelativeLocation({0,0,167});
  Post->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
  Post->RegisterComponent();
  return true;
 };
 for(int i=-5;i<14;++i) Detail({i*100.,0,.1},{.009,14,.002},Ink);
 for(int i=-6;i<=6;++i) Detail({400,i*100.,.1},{20,.009,.002},Ink);
 for(int i:{-1,1}){
  Box({400,i*700.,200},{20,.2,4},Wall);
  Box({950,i*220.,85},{.7,2.7,1.7},Steel);
  Box({400,i*390.,200},{.2,6.2,4},Wall);
  Detail({387,i*390.,100},{.07,6.2,.08},Gold);
  Detail({387,i*390.,15},{.07,6.2,.3},Steel);
  Detail({382,i*90.,135},{.32,.18,2.7},Steel);
  Detail({378,i*90.,158},{.4,.08,.18},Red);
  for(int j=0;j<3;++j){
   const double X=880+j*70.;
   if(!ShopPipe({X,i*245.,0})){
    Detail({X,i*245.,167},{.32,.32,3.34},j==1?Rust:Steel,Drum);
    for(int k=0;k<4;++k)Detail({X,i*245.,60.+80*k},{.36,.36,.09},Gold,Drum);
   }
  }
  for(int j=0;j<4;++j)Detail({908,i*220.,40.+j*35},{.16,2.5,.05},Rust);
  // Shop shelving and rows of tins along both outer walls.
  for(int j=0;j<4;++j){
   const double X=-365.+j*194;
   Box({X,i*664.,110},{1.88,.36,2.2},Wood);
   for(int k=0;k<5;++k){
    double Z=20.+k*43;
    Detail({X,i*628.,Z},{1.88,.44,.05},Steel);
    for(int b=0;b<8;++b){
     if((j*7+k*3+b)%5==0)continue;
     const double H=16.+((b+k+j)%4)*4;
     Detail({X-76.+b*21,i*627.,Z+H/2+3},{.15,.15,H/100.},b%3==0?Rust:b%3==1?Ivory:Gold,Drum);
    }
   }
  }
 }
 Box({-600,0,200},{.2,14,4},Wall);Box({1400,0,200},{.2,14,4},Wall);
 Door=Box({400,0,135},{.18,1.6,2.7},Rust);
 Box({400,0,335},{.25,1.6,1.3},Wall);
 Detail({378,0,265},{.36,2,.18},Steel);
 Detail({358,0,265},{.05,1.5,.055},Red);
 for(int i=-2;i<=5;++i){
  Detail({i*220.,0,377},{.14,13.8,.21},Ink);
  if(i%2==0)Detail({i*220.,0,358},{.12,2.2,.08},i>1?Red:Ice);
 }
 // Temporary stylized figures, independent of the unconverted VRoid models.
 auto Person=[&](AActor* Parent,FVector Root,UMaterialInterface* Jacket){
  auto Part=[&](FVector Offset,FVector Size,UMaterialInterface* Mat,UStaticMesh* Shape){
   return Box(Root+Offset,Size,Mat,Shape,false,Parent);
  };
  Part({0,0,109},{.39,.56,.78},Jacket,Ball);
  Part({0,0,143},{.24,.26,.18},Rust,Drum);
  Part({0,0,161},{.3,.29,.35},Ivory,Ball);
  Part({-4,0,169},{.32,.33,.3},Ink,Ball);
  for(int i:{-1,1}){
   Part({0,i*12.,46},{.18,.18,.82},Ink,Drum);
   Part({4,i*12.,6},{.3,.19,.14},Steel,Ball);
   Part({0,i*26.,110},{.16,.16,.62},Jacket,Ball);
   Part({0,i*26.,80},{.11,.11,.17},Ivory,Ball);
  }
 };
 Person(this,{0,0,-88},Coat);
 // First person: the player's own placeholder body is not drawn for the player.
 for(auto& Part:Parts)Part->SetOwnerNoSee(true);
 // The phone in the right hand, its screen lit, under the torch.
 if(View){
  auto Hold=[&](FVector Pos,FVector Size,UMaterialInterface* Mat){
   auto M=NewObject<UStaticMeshComponent>(this);
   M->SetupAttachment(View);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);
   M->SetStaticMesh(Cube);M->SetMaterial(0,Mat);M->SetRelativeLocation(Pos);M->SetRelativeRotation(FRotator(-20,-12,8));
   M->SetRelativeScale3D(Size);M->RegisterComponent();
  };
  Hold({30,13,-15},{.012,.075,.15},Ink);
  Hold({29.3,13,-15},{.004,.066,.13},Paint({.25,.35,.5},.2f,.6f));
 }
 Box({100,460,48},{.42,.42,.96},Ink,Drum);
 Person(nullptr,{100,460,0},Wood);
 Box({100,-460,50},{3,.8,1},Wood);
 Box({100,-460,101},{3.1,.88,.06},Steel);
 Detail({100,-440,105},{.36,.24,.02},Blue);
 Detail({-5,-465,120},{.46,.45,.35},Ivory);
 Detail({-5,-441,126},{.36,.04,.12},Ink);
 for(int i=-1;i<=1;++i){
  Box({-520,i*360.,75},{.6,.7,1.5},Wood);
  Detail({-520,i*360.,154},{.68,.78,.08},Steel);
  Detail({-520,i*360.,159},{.48,.48,.08},Gold,Drum);
  Detail({-520,i*360.,165},{.43,.43,.27},Gold,Ball);
  Detail({-520,i*360.,181},{.09,.09,.08},Ivory,Drum);
 }
 Box({820,0,60},{.8,1.5,1.2},Steel);
 Detail({820,0,126},{.58,.58,.12},Gold,Drum);
 Detail({820,0,135},{.43,.43,.08},Ink,Drum);
 for(int i=0;i<10;++i){
  double Angle=i*UE_DOUBLE_PI/5.;
  Detail({820+32*FMath::Cos(Angle),32*FMath::Sin(Angle),122},{.045,.045,.04},Ice,Drum);
 }
 for(int i=-3;i<=3;++i)Detail({778,i*15.,88},{.04,.06,.32},Rust);
 Box({1350,0,120},{.2,1.6,2.4},Wood);
 Detail({1335,0,245},{.12,1.4,.12},Ice);
 Detail({1336,53,110},{.1,.09,.46},Gold);

 // Optional evidence: a receipt on the floor by the left shelves.
 ReceiptProp=Box({-250,-560,2},{.16,.1,.01},Ivory,nullptr,false);
 Detail({-250,-560,3},{.12,.012,.005},Ink);
 // The figures. Kind 1: the pale boy, a still posed mesh (NoEdge, CREDITS.md), for things glimpsed and gone.
 // Kind 3: the same boy leaning in, arms reaching, black eyes: every jump scare.
 // Kind 2: the walking dead man (Tony Flanagan, CC BY, CREDITS.md), animated: the hunter, everything that moves.
 // Kind 0, or a missing asset: the original tall faceless figure with two red eyes. All face +X.
 UStaticMesh* ChildMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Env/Props/RH_GhostChild.RH_GhostChild"));
 UStaticMesh* LungeMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Env/Props/RH_GhostChildLunge.RH_GhostChildLunge"));
 USkeletalMesh* ZombieMesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Env/Creatures/Zombie/SK_Zombie.SK_Zombie"));
 auto Figure=[&](FVector Where,int32 Kind=0,const TCHAR* Clip=TEXT("Walk")){
  auto F=GetWorld()->SpawnActor<AActor>();
  auto Root=NewObject<USceneComponent>(F);
  F->SetRootComponent(Root);
  Root->RegisterComponent();
  F->SetActorLocation(Where);
  F->SetActorHiddenInGame(true);
  if(UStaticMesh* Still=Kind==1?ChildMesh:Kind==3?LungeMesh:nullptr){
   auto M=NewObject<UStaticMeshComponent>(F);
   M->SetupAttachment(Root);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   M->SetStaticMesh(Still);M->RegisterComponent();
   return F;
  }
  if(Kind==2&&ZombieMesh){
   auto S=NewObject<USkeletalMeshComponent>(F);
   S->SetupAttachment(Root);S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   S->SetSkeletalMesh(ZombieMesh);
   S->SetRelativeRotation(FRotator(0,ZombieYaw,0));S->SetRelativeScale3D(FVector(1.12)); // about 1.85 m
   // Hidden figures are parked most of the time: do not pay for their animation until they are seen.
   S->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
   S->RegisterComponent();
   const FString Path=FString::Printf(TEXT("/Game/Env/Creatures/Zombie/A_Zombie_%s.A_Zombie_%s"),Clip,Clip);
   if(auto A=LoadObject<UAnimSequence>(nullptr,*Path))S->PlayAnimation(A,true);
   else UE_LOG(LogTemp,Warning,TEXT("HSII: zombie clip %s missing"),Clip);
   return F;
  }
  auto Limb=[&](FVector Pos,FVector Size,UMaterialInterface* Mat,UStaticMesh* Shape){
   auto M=NewObject<UStaticMeshComponent>(F);
   M->SetupAttachment(Root);
   M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   M->SetCastShadow(false);
   M->SetStaticMesh(Shape);M->SetMaterial(0,Mat);
   M->SetRelativeLocation(Pos);M->SetRelativeScale3D(Size);M->RegisterComponent();
  };
  Limb({0,0,105},{.42,.42,2.1},Ink,Drum);
  Limb({0,0,222},{.34,.3,.42},Ink,Ball);
  for(int s:{-1,1}){
   Limb({0,s*30.,120},{.12,.12,1.5},Ink,Drum);
   Limb({18,s*7.,226},{.05,.05,.05},Red,Ball);
  }
  F->SetActorHiddenInGame(true);
  return F;
 };
 // The presence that follows the player through the machine room. Hidden until the escape.
 Stalker=Figure({420,0,0},2,TEXT("Run"));
 // The figure used by every jump scare. Parked out of the world until it is needed.
 Lunger=Figure({0,0,-5000},LungeMesh?3:2,TEXT("Scream"));
 LungeEye=LungeMesh?140.f:ZombieMesh?190.f:226.f; // the figure's eye height, lined up with the player's
 // The thing that walks the library once the lights are down.
 Hunter=Figure({600,12300,-5000},2);

 auto Lamp=[&](FVector Pos,FLinearColor Color,float Intensity,float Radius){
  auto A=GetWorld()->SpawnActor<AActor>();
  auto L=NewObject<UPointLightComponent>(A); A->SetRootComponent(L);
  L->SetWorldLocation(Pos);L->SetLightColor(Color);L->SetIntensity(Intensity);L->SetAttenuationRadius(Radius);
 L->SetCastShadows(true);L->SetVolumetricScatteringIntensity(.6f);L->RegisterComponent();
  return L;
 };
 // Axis-aligned wall from its centre and footprint (x length, y length), 300 high.
 auto WallAt=[&](double X,double Y,double LX,double LY,UMaterialInterface* Mat){Box({X,Y,150},{LX/100.,LY/100.,3},Mat);};
 auto PictureBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shop/M_Picture.M_Picture"));
 auto Picture=[&](UTexture2D* Tex,float Dim)->UMaterialInterface*{
  if(!PictureBase||!Tex)return Ivory;
  auto Mat=UMaterialInstanceDynamic::Create(PictureBase,this);
  Mat->SetTextureParameterValue(TEXT("Art"),Tex);Mat->SetScalarParameterValue(TEXT("Dim"),Dim);
  return Mat;
 };
 auto Plaster=Surface(TEXT("Plaster"),{.8,.77,.72},300),Carpet=Surface(TEXT("Carpet"),{1,1,1},180),Tile=Surface(TEXT("Tiles"),{.8,.82,.8},120,.7f);
 auto Sheet=Paint({.12,.3,.18}),Purple=Paint({.16,.07,.12}),Screen=Paint({.05,.1,.16},.2f,.8f);
 auto Navy=Paint({.03,.07,.2},.55f),Asphalt=Surface(TEXT("Concrete"),{.3,.3,.32},400),Brick=Surface(TEXT("Brick"),{.9,.85,.8},110);

 // HOME: bedroom, hallway, kitchen and living room around y=6000. Front door at the east end of the hall.
 Box({500,6000,-10},{20,14,.2},Carpet);
 Box({500,6000,310},{20,14,.2},Plaster);
 WallAt(-100,6300,600,20,Plaster);WallAt(-100,5700,600,20,Plaster);WallAt(-400,6000,20,600,Plaster);
 WallAt(200,5800,20,200,Plaster);WallAt(200,6200,20,200,Plaster);
 WallAt(525,5900,650,20,Plaster);WallAt(1225,5900,350,20,Plaster);
 WallAt(450,6100,500,20,Plaster);WallAt(1150,6100,500,20,Plaster);
 Box({1410,6000,135},{.2,2,2.7},Wood);
 WallAt(950,5400,500,20,Plaster);WallAt(700,5650,20,500,Plaster);WallAt(1200,5650,20,500,Plaster);
 WallAt(900,6600,600,20,Plaster);WallAt(600,6350,20,500,Plaster);WallAt(1200,6350,20,500,Plaster);
 Box({950,5650,-9},{5,5,.2},Tile);
 // Furniture modelled in Blender (Tools/blender/flat_props.py, imported to /Game/Env/Flat). Origins sit on the
 // floor, facing +X. Material slots are named for a finish and mapped to the game's own paints here.
 auto Slate=Paint({.035,.04,.05},.6f),Fabric=Surface(TEXT("Fabric"),{.3,.36,.5},60),Linen=Surface(TEXT("Fabric"),{1.7,1.65,1.5},60),DarkWood=Surface(TEXT("Wood"),{.45,.4,.38},120);
 auto Finish=[&](const FString& Slot)->UMaterialInterface*{
  if(Slot.StartsWith(TEXT("DarkWood")))return DarkWood; if(Slot.StartsWith(TEXT("Wood")))return Wood;
  if(Slot.StartsWith(TEXT("Fabric")))return Fabric; if(Slot.StartsWith(TEXT("Linen")))return Linen;
  if(Slot.StartsWith(TEXT("Metal")))return Steel; if(Slot.StartsWith(TEXT("Glass")))return Ink;
  if(Slot.StartsWith(TEXT("Screen")))return Screen; if(Slot.StartsWith(TEXT("Ceramic")))return Ivory;
  if(Slot.StartsWith(TEXT("Door")))return Rust; if(Slot.StartsWith(TEXT("Lamp")))return Gold;
  if(Slot.StartsWith(TEXT("Roof")))return Slate; if(Slot.StartsWith(TEXT("Wall")))return Brick;
  return Plaster;
 };
 auto Prop=[&](const TCHAR* Name,FVector Pos,float Yaw,FVector Scale=FVector(1),bool Solid=true,const TMap<FString,UMaterialInterface*>& Over={})->AActor*{
  // PH_<id> is a Poly Haven model (CC0, CREDITS.md) imported under /Game/Env/PolyHaven/<id>.
  const FString PhId=FString(Name).StartsWith(TEXT("PH_"))?FString(Name).RightChop(3):FString();
  FString PhDir=PhId,PhMesh=PhId;PhId.Split(TEXT("/"),&PhDir,&PhMesh); // "PH_<id>/<mesh>" picks one part of a multi-mesh model
  const bool PhPart=PhId.Split(TEXT("+"),&PhDir,&PhMesh); // "PH_<id>+<mesh>" adds a part (drawer, clock hand) where it belongs on the main mesh
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,PhId.IsEmpty()?*FString::Printf(TEXT("/Game/Env/Props/%s.%s"),Name,Name):*FString::Printf(TEXT("/Game/Env/PolyHaven/%s/%s/StaticMeshes/%s.%s"),*PhDir,*PhDir,*PhMesh,*PhMesh));
  if(!Mesh){UE_LOG(LogTemp,Warning,TEXT("HSII: prop %s missing"),Name);return nullptr;}
  // Poly Haven pivots vary, so stand the model on the floor with its footprint centred on Pos.
  if(!PhId.IsEmpty()){const UStaticMesh* Ref=PhPart?LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Env/PolyHaven/%s/%s/StaticMeshes/%s.%s"),*PhDir,*PhDir,*PhDir,*PhDir)):Mesh;
   const FBox B=(Ref?Ref:Mesh)->GetBoundingBox();const FVector C=B.GetCenter();Pos+=FRotator(0,Yaw,0).RotateVector(-FVector(C.X*Scale.X,C.Y*Scale.Y,B.Min.Z*Scale.Z));}
  auto A=GetWorld()->SpawnActor<AActor>();
  auto M=NewObject<UStaticMeshComponent>(A);A->SetRootComponent(M);
  M->SetStaticMesh(Mesh);
  // RH_ meshes are downloaded models (CREDITS.md) that keep their own textured materials, except
  // slots named Game<Finish> (GameWood...), which take the game's finish like the Blender props.
  const bool Own=FString(Name).StartsWith(TEXT("RH_"))||!PhId.IsEmpty();
  const auto& Slots=Mesh->GetStaticMaterials();
  for(int32 i=0;i<Slots.Num();++i){
   const FString Slot=Slots[i].MaterialSlotName.ToString();
   UMaterialInterface* Mat=nullptr;
   for(const auto& O:Over)if(Slot.StartsWith(O.Key))Mat=O.Value;
   if(Own&&!Mat&&!Slot.StartsWith(TEXT("Game")))continue;
   M->SetMaterial(i,Mat?Mat:Finish(Own?Slot.RightChop(4):Slot));
  }
  if(!Solid){M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);}
  M->SetRelativeLocationAndRotation(Pos,FRotator(0,Yaw,0));M->SetRelativeScale3D(Scale);M->RegisterComponent();
  return A;
 };
 Prop(TEXT("SM_Door"),{1395,6000,0},180);
 // Bedroom
 if(!Prop(TEXT("SM_Bed"),{-290,6180,0},0))Box({-300,6190,25},{2,1.3,.5},Sheet);
 if(!Prop(TEXT("SM_Desk"),{100,5760,0},90))Box({100,5760,37},{1.4,.55,.75},Wood);
 Detail({60,5790,77},{.08,.16,.02},Ice);
 if(!Prop(TEXT("SM_Bookshelf"),{-380,5830,0},0))Box({-375,5830,100},{.4,1.2,2},Wood);
 Prop(TEXT("SM_Wardrobe"),{110,6250,0},-90);
 // The window: the street below at night (the morning street art, almost blacked out), inside a sash frame.
 Detail({-100,6290,170},{1.6,.02,1.1},Picture(StreetArt,.06f));
 if(!Prop(TEXT("SM_Window"),{-100,6292,38},-90,{1,1.35f,.85f})){
  Detail({-100,6284,170},{1.66,.02,.04},Ink);Detail({-100,6284,170},{.04,.02,1.12},Ink);
  Detail({-100,6284,226},{1.7,.03,.06},Ink);Detail({-100,6284,114},{1.7,.03,.06},Ink);
 }
 Lamp({-100,6200,200},FLinearColor(.45,.55,.9),120,260);
 Detail({-160,5712,170},{1.1,.02,.62},Picture(HomeArt,.25f));
 // Hallway print of the street, and a coat rack by the door
 Detail({700,5912,170},{1.2,.02,.68},Picture(StreetArt,.3f));
 Detail({1360,5930,120},{.1,.1,2.4},Wood,Drum);
 // Kitchen
 if(!Prop(TEXT("SM_Kitchen"),{870,5435,0},90))Box({950,5440,45},{4.6,.45,.9},Steel);
 if(!Prop(TEXT("SM_Fridge"),{1150,5440,0},90))Box({1150,5460,95},{.7,.7,1.9},Ivory);
 if(!Prop(TEXT("SM_Table"),{920,5650,0},90))Box({920,5650,38},{1.2,.8,.76},Wood);
 KitchenChair=Prop(TEXT("RH_KitchenChair"),{1030,5720,0},0);
 if(!KitchenChair)KitchenChair=Prop(TEXT("SM_Chair"),{1030,5720,0},0);
 if(!KitchenChair)KitchenChair=Box({1030,5720,25},{.45,.45,.5},Wood);
 // Living room
 if(!Prop(TEXT("SM_Sofa"),{900,6540,0},-90))Box({900,6510,35},{2.2,.8,.7},Purple);
 if(!Prop(TEXT("RH_TV"),{630,6350,0},0)&&!Prop(TEXT("SM_TV"),{630,6350,0},0)){Box({640,6350,40},{.4,1.6,.8},Wood);Detail({660,6350,110},{.04,1.1,.62},Screen);}
 for(const FVector& At:{FVector(800,6000,310),FVector(-100,6000,310),FVector(950,5650,310)})Prop(TEXT("SM_Pendant"),At,0,FVector(1),false);
 Box({900,6350,20},{1,.6,.4},Wood);
 HallLight=Lamp({800,6000,280},FLinearColor(1,.78,.5),900,700);
 Lamp({-100,6000,280},FLinearColor(1,.7,.45),500,600);
 Lamp({950,5650,280},FLinearColor(.8,.95,1),700,550);
 TvLight=Lamp({700,6350,110},FLinearColor(.4,.6,1),0,500);
 Apparition=Figure({1300,6055,0},1);
 Apparition->SetActorRotation(FRotator(0,180,0)); // faces back down the hall, toward the bedroom
 // Something standing in the far corner of the living room, facing the wall.
 Glimpse=Figure({680,6520,0},1);
 Glimpse->SetActorRotation(FRotator(0,110,0));

 // STREET: forty-one doors between the flat and the corner shop, around y=-6000.
 Box({1750,-6000,-10},{50,9,.2},Asphalt);
 Detail({1750,-5640,1},{50,.7,.02},Steel);Detail({1750,-6360,1},{50,.7,.02},Steel);
 for(int i=0;i<23;++i)Detail({-500.+i*200,-6000,1},{.9,.06,.01},Ivory);
 WallAt(1750,-5560,4800,20,Brick);WallAt(1750,-6440,4800,20,Brick);
 WallAt(-650,-6000,20,880,Brick);WallAt(4150,-6000,20,880,Brick);
 int DoorNo=0;
 for(int i=0;i<22;++i)for(int s:{-1,1}){
  const double X=-500.+i*210;
  if(s>0&&i==9)continue; // the school gate replaces one house
  if(++DoorNo>41)continue;
  // Terraced house fronts from Blender (street_props.py), facing the road; a few windows lit.
  UMaterialInterface* Front=(i+s)%3==0?Wall:(i+s)%3==1?Brick:Plaster;
  if(!Prop(TEXT("SM_House"),{X,-6000+s*385.,0},s>0?-90.f:90.f,FVector(1),true,{{TEXT("Wall"),Front},{TEXT("Glass"),(i*7+s)%4==0?Gold:Ink}})){
   Detail({X,-6000+s*400.,150},{1.9,.3,3},Front);
   Detail({X-40,-6000+s*383.,100},{.5,.05,2},Rust);
   Detail({X+45,-6000+s*383.,190},{.5,.04,.5},(i*7+s)%4==0?Gold:Ink);
  }
 }
 Detail({1390,-5600,200},{2.2,.4,4},Ivory);
 Detail({1390,-5618,330},{1.4,.04,.3},Blue);
 Detail({1390,-5618,110},{1,.04,2.1},Steel);
 for(int i=0;i<6;++i){
  const double X=-300.+i*800;
  const bool Modelled=Prop(TEXT("SM_StreetLamp"),{X,-6330,0},90)!=nullptr;
  if(!Modelled){Detail({X,-6330,180},{.08,.08,3.6},Steel,Drum);Detail({X,-6300,355},{.25,.6,.1},Gold);}
  StreetLights.Add(Lamp({X,-6258,Modelled?400.:330.},FLinearColor(1,.75,.45),1400,650));
 }
 Box({4140,-6000,135},{.2,1.6,2.7},Rust);
 Detail({4128,-6000,280},{.04,2.2,.35},Blue);

 // SCHOOL LIBRARY: shelves, study tables and the folding chair by the door, around y=12000.
 Box({0,12000,-10},{14,9,.2},Wood);
 Box({0,12000,330},{14,9,.2},Plaster);
 WallAt(0,12450,1400,20,Wall);WallAt(0,11550,1400,20,Wall);WallAt(700,12000,20,900,Wall);
 WallAt(-700,11700,20,300,Wall);WallAt(-700,12300,20,300,Wall);
 Box({-712,12000,135},{.2,3,2.7},Wood);
 for(int r=0;r<3;++r){
  const double X=-150.+r*280;
  // A thin back panel with shelves and books on both faces.
  Box({X,12200,110},{.12,3,2.2},Wood);
  for(int k=0;k<5;++k){
   Detail({X,12200,6.+k*44},{.44,3,.04},Wood);
   for(int f:{-1,1})for(int b=0;b<14;++b){
    if((r*5+k*3+b+f)%7==0)continue;
    Detail({X+f*14.,12070.+b*20,26.+k*44},{.16,.13,.3+((b+k)%3)*.03},b%3==0?Navy:b%3==1?Rust:Ivory);
   }
  }
 }
 for(int t=0;t<2;++t){
  // A tabletop on legs: room underneath to hide.
  Box({-250.+t*500,11750,73},{1.6,.9,.06},Wood);
  for(int lx:{-1,1})for(int ly:{-1,1})Detail({-250.+t*500+lx*72,11750.+ly*38,35},{.05,.05,.7},Wood,Drum);
  for(int c:{-1,1})Box({-250.+t*500+c*45,11680,25},{.45,.45,.5},Navy);
 }
 // The folding chair by the door, with a photograph on the seat.
 Box({-560,12260,25},{.45,.45,.06},Steel);
 for(int lx:{-1,1})for(int ly:{-1,1})Detail({-560.+lx*18,12260.+ly*18,12},{.03,.03,.24},Steel,Drum);
 Detail({-560,12290,60},{.45,.04,.7},Steel);
 Detail({-560,12260,29},{.18,.12,.01},Picture(KitchenArt,.4f));
 LibraryLights.Add(Lamp({-300,12000,300},FLinearColor(.75,.85,1),1300,800));
 LibraryLights.Add(Lamp({350,12000,300},FLinearColor(.75,.85,1),1300,800));
 for(int i=0;i<2;i++){
 auto A=GetWorld()->SpawnActor<AActor>();
 auto L=NewObject<UPointLightComponent>(A); A->SetRootComponent(L);
 L->SetWorldLocation({i*900.,0,320}); L->SetLightColor(i?FLinearColor(1,.12,.04):FLinearColor(.35,.58,1));
 L->SetIntensity(i?1600:3400); L->SetAttenuationRadius(950); L->RegisterComponent(); Light=L;
 }
 // First person: the hidden body must not shadow the torch held at eye level.
 for(UStaticMeshComponent* M:Parts)if(M)M->SetCastShadow(false);
 // Fog everywhere, with volumetric scattering so torch and lamp beams show.
 if(auto FogActor=GetWorld()->SpawnActor<AExponentialHeightFog>(FVector(0,0,-600),FRotator::ZeroRotator)){
  auto Fog=FogActor->GetComponent();
  Fog->SetFogDensity(.03f);Fog->SetFogHeightFalloff(.05f);
  Fog->SetFogInscatteringColor(FLinearColor(.012f,.015f,.02f));
  Fog->SetVolumetricFog(true);Fog->SetVolumetricFogScatteringDistribution(.5f);
  Fog->SetVolumetricFogAlbedo(FColor(200,205,215));Fog->SetVolumetricFogExtinctionScale(1.2f);
 }

 // THE HOUSE (y about 20000). Ground floor z 0, upper floor z 340, basement z -340.
 // Local x runs -850..850 (front door at +x), local y -600..600 (corridor -100..100, north rooms above).
 {
 const double HY=HouseY;
 auto V=[HY](double X,double Y,double Z){return FVector(X,HY+Y,Z);};
 auto PaperG=Surface(TEXT("Wallpaper"),{.95,.85,.7},170),PaperU=Surface(TEXT("WornPlaster"),{.82,.8,.76},240);
 auto HPlaster=Surface(TEXT("Plaster"),{.85,.83,.79},300),Boards=Surface(TEXT("FloorBoards"),{1,1,1},260);
 auto BedFloor=Surface(TEXT("DarkPlanks"),{.85,.8,.75},200,.9f);
 auto Rug=Surface(TEXT("Carpet"),{1.3,.75,.6},200),HTiles=Surface(TEXT("Tiles"),{.9,.95,.95},110,.7f);
 auto Cellar=Surface(TEXT("Concrete"),{.39,.45,.46},300,.38f),CellarWall=Surface(TEXT("Brick"),{.44,.42,.36},110,.72f);
 // A wall from (X0,Y0) to (X1,Y1) in local coordinates, 20 thick, H tall from Z.
 auto Seg=[&](double X0,double Y0,double X1,double Y1,double Z,UMaterialInterface* M,double H=320.){
  const double LX=FMath::Abs(X1-X0),LY=FMath::Abs(Y1-Y0);
  if(LX<1&&LY<1)return;
  if(H==320 && Z>=0){
   for(double Side:{-11.,11.}){
    const bool AlongX=LX>LY;
    const FVector At=V((X0+X1)/2+(AlongX?0:Side),(Y0+Y1)/2+(AlongX?Side:0),Z);
    if(auto* Trim=Prop(TEXT("SM_Skirting"),At,AlongX?90:0,{1,FMath::Max(LX,LY)/100,1},false))HouseActors.Add(Trim);
   }
  }
  HouseActors.Add(Box(V((X0+X1)/2,(Y0+Y1)/2,Z+H/2),{FMath::Max(LX,20.)/100,FMath::Max(LY,20.)/100,H/100},M));
 };
 // Walls along x (at local y) and along y (at local x) with 100 cm doorways, lintel above 215 cm.
 auto WallX=[&](double Y,double X0,double X1,double Z,UMaterialInterface* M,TArray<double> Doors){
  double At=X0;for(double D:Doors){Seg(At,Y,D-50,Y,Z,M);Seg(D-50,Y,D+50,Y,Z+215,M,105);At=D+50;}Seg(At,Y,X1,Y,Z,M);
 };
 auto WallY=[&](double X,double Y0,double Y1,double Z,UMaterialInterface* M,TArray<double> Doors){
  double At=Y0;for(double D:Doors){Seg(X,At,X,D-50,Z,M);Seg(X,D-50,X,D+50,Z+215,M,105);At=D+50;}Seg(X,At,X,Y1,Z,M);
 };
 auto Slab=[&](double X0,double X1,double Y0,double Y1,double Top,double T,UMaterialInterface* M){
  HouseActors.Add(Box(V((X0+X1)/2,(Y0+Y1)/2,Top-T/2),{(X1-X0)/100,(Y1-Y0)/100,T/100},M));
 };
 auto Put=[&](const TCHAR* Name,FVector At,float Yaw,FVector Scale=FVector(1),bool Solid=true)->AActor*{
  AActor* A=Prop(Name,At,Yaw,Scale,Solid);if(A)HouseActors.Add(A);return A;
 };
 // Floors and ceilings. Holes: basement stairs (x 100..640, y -580..-420), stairwell (x 290..850, y -300..-100).
 Slab(-850,850,-600,600,-340,20,Cellar);
 Slab(-850,100,-600,600,0,20,Boards);Slab(640,850,-600,600,0,20,Boards);
 Slab(100,640,-420,600,0,20,Boards);Slab(100,640,-600,-580,0,20,Boards);
 Slab(-850,-300,100,600,.6,.6,HTiles); // kitchen tiles
 for(double Top:{330.,340.}){
  UMaterialInterface* M=Top<335?static_cast<UMaterialInterface*>(HPlaster):Boards;
  Slab(-850,290,-600,600,Top,10,M);Slab(290,850,-100,600,Top,10,M);Slab(290,850,-600,-300,Top,10,M);
 }
 Slab(-850,850,-600,600,680,20,HPlaster);
 Slab(200,850,100,600,340.6,.6,BedFloor);Slab(-300,200,100,600,340.6,.6,Rug);Slab(-850,-300,100,600,340.6,.6,HTiles);
 // Ground floor walls.
 WallX(-600,-850,850,0,PaperG,{});WallX(600,-850,850,0,PaperG,{});WallY(-850,-600,600,0,PaperG,{});WallY(850,-600,600,0,PaperG,{});
 WallX(100,-850,850,0,PaperG,{-575,-50,525});WallX(-100,-850,0,0,PaperG,{-625,-200});
 WallY(-300,100,600,0,PaperG,{});WallY(200,100,600,0,PaperG,{});WallY(-400,-600,-100,0,PaperG,{});WallY(0,-600,-100,0,PaperG,{});
 // Upper floor walls.
 WallX(-600,-850,850,340,PaperU,{});WallX(600,-850,850,340,PaperU,{});WallY(-850,-600,600,340,PaperU,{});WallY(850,-600,600,340,PaperU,{});
 WallX(100,-850,850,340,PaperU,{-575,-50,525});WallX(-100,-850,0,340,PaperU,{-400});
 WallY(-300,100,600,340,PaperU,{});WallY(200,100,600,340,PaperU,{});WallY(0,-600,-100,340,PaperU,{});
 WallX(-300,290,850,340,PaperU,{});WallY(290,-600,-300,340,PaperU,{-450});
 // Basement walls and pillars.
 WallX(-600,-850,850,-340,CellarWall,{});WallX(600,-850,850,-340,CellarWall,{});WallY(-850,-600,600,-340,CellarWall,{});WallY(850,-600,600,-340,CellarWall,{});
 for(double X:{-300.,300.})HouseActors.Add(Box(V(X,0,-180),{.3,.3,3.2},Cellar));
 // Stairs (17 steps, 3.4 m over 5.1 m) and banisters.
 Put(TEXT("SM_Stairs"),V(800,-210,0),180);
 Put(TEXT("SM_Stairs"),V(610,-500,-340),180);
 for(int i=0;i<6;++i)Put(TEXT("SM_Railing"),V(150+i*100,-420,0),90);
 Put(TEXT("SM_Railing"),V(645,-500,0),0);
 for(int i=0;i<6;++i)Put(TEXT("SM_Railing"),V(340+i*100,-100,340),90);
 // Rooms, lights and switches. Order is the save bitmask order.
 auto Room=[&](const TCHAR* Name,FBox B,FVector LampAt,FVector Switch,bool Pendant=true,FBox B2=FBox(ForceInit),const TCHAR* Fixture=nullptr){
  FHouseRoom R;R.Name=Name;R.Box=B;R.Box2=B2;R.Switch=Switch;
  R.Lamp=Lamp(LampAt,FLinearColor(1,.72,.42),2200,950);R.Lamp->SetVisibility(false);
  // A hanging fixture from CREDITS.md replaces the drum shade. It hangs from the ceiling (320) and casts
  // no shadow, or its cage would black out the lamp inside it.
  if(Pendant&&Fixture)if(AActor* F=Put(Fixture,FVector(LampAt.X,LampAt.Y,LampAt.Z+20),0,FVector(1),false)){
   TArray<UStaticMeshComponent*> Parts;F->GetComponents(Parts);for(auto* P:Parts)P->SetCastShadow(false);
   Pendant=false;
  }
  if(Pendant){
   HouseActors.Add(Box(LampAt+FVector(0,0,19),{.48,.48,.022},Ivory,Drum,false));
   HouseActors.Add(Box(LampAt+FVector(0,0,17),{.32,.32,.022},HPlaster,Drum,false));
   Put(TEXT("SM_Pendant"),LampAt+FVector(0,0,20),0,FVector(1),false);
  }
  Rooms.Add(R);
 };
 auto RB=[&](double X0,double X1,double Y0,double Y1,double Z0,double Z1){return FBox(V(X0,Y0,Z0),V(X1,Y1,Z1));};
 const double G0=-20,G1=330,U0=330,U1=690,B0=-360,B1=-20;
 Room(TEXT("hall"),RB(-850,850,-100,100,G0,G1),V(300,0,300),V(780,88,130),true,FBox(ForceInit),TEXT("RH_Chandelier"));
 Room(TEXT("kitchen"),RB(-850,-300,100,600,G0,G1),V(-575,350,300),V(-505,112,130));
 Room(TEXT("dining room"),RB(-300,200,100,600,G0,G1),V(-50,350,300),V(20,112,130),true,FBox(ForceInit),TEXT("RH_Chandelier"));
 Room(TEXT("living room"),RB(200,850,100,600,G0,G1),V(525,350,300),V(595,112,130));
 Room(TEXT("utility room"),RB(-850,-400,-600,-100,G0,G1),V(-625,-350,300),V(-555,-112,130));
 Room(TEXT("study"),RB(-400,0,-600,-100,G0,G1),V(-200,-350,300),V(-130,-112,130));
 Room(TEXT("stairwell"),RB(0,850,-600,-100,G0,G1),V(450,-350,300),V(12,-150,130));
 Room(TEXT("landing"),RB(-850,850,-100,100,U0,U1),V(150,0,640),V(250,88,470),true,RB(0,290,-600,-100,U0,U1));
 Room(TEXT("bathroom"),RB(-850,-300,100,600,U0,U1),V(-575,350,640),V(-505,112,470));
 Room(TEXT("child's room"),RB(-300,200,100,600,U0,U1),V(-50,350,640),V(20,112,470));
 Room(TEXT("bedroom"),RB(200,850,100,600,U0,U1),V(525,350,640),V(595,112,470));
 Room(TEXT("office"),RB(-850,0,-600,-100,U0,U1),V(-425,-350,640),V(-330,-112,470));
 Room(TEXT("box room"),RB(290,850,-600,-300,U0,U1),V(570,-450,640),V(302,-380,470));
 Room(TEXT("basement"),RB(-850,850,-600,600,B0,B1),V(0,0,-60),V(700,-588,-210),false);
 Rooms.Last().Lamp->SetAttenuationRadius(1600);Rooms.Last().Lamp->SetLightColor(FLinearColor(.85,.9,1));
 for(const auto& R:Rooms){
  const bool EndWall=R.Switch.X==12||R.Switch.X==302;
  HouseActors.Add(Box(R.Switch,EndWall?FVector(.028,.12,.17):FVector(.12,.028,.17),Ivory,nullptr,false));
  HouseActors.Add(Box(R.Switch,{.055,.055,.08},Coat,nullptr,false));
 }
 // Doors: hinged leaves that open, close and slam. X-wall doors swing into the room (north +, south -).
 auto DoorX=[&](double X,double Y,double Z,double Side,bool Open){
  FHouseDoor D;D.Hinge=V(X-43,Y,Z);D.Closed=-90;D.Swing=90*Side;D.Open=D.Target=Open?1.f:0.f;
  D.Leaf=Put(TEXT("SM_DoorLeaf"),D.Hinge,D.Closed+D.Swing*D.Open);
  if(D.Leaf)HDoors.Add(D);
 };
 DoorX(-575,100,0,1,true);DoorX(-50,100,0,1,true);DoorX(525,100,0,1,true);DoorX(-625,-100,0,-1,false);DoorX(-200,-100,0,-1,false);
 DoorX(-575,100,340,1,false);DoorX(-50,100,340,1,false);DoorX(525,100,340,1,true);DoorX(-400,-100,340,-1,false);
 {FHouseDoor D;D.Hinge=V(290,-493,340);D.Closed=0;D.Swing=-90;D.Leaf=Put(TEXT("SM_DoorLeaf"),D.Hinge,0);if(D.Leaf)HDoors.Add(D);}
 for(const auto& D:HDoors){
  const bool Side=D.Closed==0;
  auto Trim=[&](double Along,double Height,double Width,double Tall){
   const FVector Axis=Side?FVector::RightVector:FVector::ForwardVector;
   HouseActors.Add(Box(D.Hinge+Axis*(43+Along)+FVector(0,0,Height),
    Side?FVector(.27,Width,Tall):FVector(Width,.27,Tall),Ivory,nullptr,false));
  };
  Trim(-53,107.5,.08,2.15);Trim(53,107.5,.08,2.15);Trim(0,219,1.14,.08);
 }
 // A half-cleared breakfast table and a pile of worn hardbacks.
 for(double X:{-595.,-547.}){
  HouseActors.Add(Box(V(X,322,76.5),{.23,.23,.012},Ivory,Drum,false));
  HouseActors.Add(Box(V(X,322,82),{.092,.092,.105},HPlaster,Drum,false));
  HouseActors.Add(Box(V(X,322,87.3),{.078,.078,.003},Ink,Drum,false));
 }
 for(int k=0;k<4;++k){
  auto* Book=Box(V(-64+k*1.4,344,77.5+k*3.6),{.25,.17,.035},k%2?Rust:Coat,nullptr,false);
  Book->SetActorRotation(FRotator(0,k*7-12,0));HouseActors.Add(Book);
 }
 for(int k=0;k<3;++k){
  auto* Page=Box(V(-18+k*2,360,76+k*.18),{.21,.295,.0015},Ivory,nullptr,false);
  Page->SetActorRotation(FRotator(0,k*11,0));HouseActors.Add(Page);
 }
 Put(TEXT("SM_Door"),V(838,0,0),180);
 // Windows onto the night street: the sash frame stands proud of the wall face, the pane shows the street.
 UMaterialInterface* NightPane=Picture(StreetArt,.05f);
 UMaterialInterface* NightPaneUp=Paint({.004,.006,.012},.12f); // upstairs panes sit next to the moonlight, so they start darker
 auto Window=[&](double X,double Y,double Z,float Yaw){
  const FVector In=FRotator(0,Yaw,0).Vector();
  if(AActor* A=Prop(TEXT("SM_Window"),V(X,Y,Z)+In*6,Yaw,{1,1.35f,.85f},true,{{TEXT("Glass"),Z>300?NightPaneUp:NightPane}}))HouseActors.Add(A);
 };
 Window(700,590,38,-90);Window(-80,-590,38,90);Window(700,590,378,-90);Window(-575,590,378,-90);Window(-425,-590,378,90);Window(-840,350,38,0);
 // Furniture, ground floor.
 Put(TEXT("SM_Kitchen"),V(-575,561,0),-90);Put(TEXT("SM_Fridge"),V(-345,560,0),-90);
 Put(TEXT("SM_Table"),V(-575,320,0),0);
 if(!Put(TEXT("RH_KitchenChair"),V(-660,320,0),0))Put(TEXT("SM_Chair"),V(-660,320,0),0);
 if(!Put(TEXT("RH_KitchenChair"),V(-490,320,0),180))Put(TEXT("SM_Chair"),V(-490,320,0),180);
 // Dining room: the Old Furniture Pack table and chairs (CREDITS.md). The table runs along y, so its
 // chairs sit past its ends; the placeholder set stays as the fallback.
 if(Put(TEXT("RH_DiningTable"),V(-50,350,0),90)){
  if(!Put(TEXT("RH_DiningChair"),V(-50,240,0),90))Put(TEXT("SM_Chair"),V(-50,240,0),90);
  if(!Put(TEXT("RH_DiningChair"),V(-50,460,0),-90))Put(TEXT("SM_Chair"),V(-50,460,0),-90);
 }else{Put(TEXT("SM_Table"),V(-50,350,0),90);Put(TEXT("SM_Chair"),V(-50,265,0),90);Put(TEXT("SM_Chair"),V(-50,435,0),-90);}
 HouseActors.Add(Box(V(-50,588,170),{.9,.02,.6},Picture(HomeArt,.35f),nullptr,false));
 // Living room: the pack's worn couch, back to the north wall (its loose cushions spill toward the room),
 // and its rug under the coffee table.
 if(!Put(TEXT("RH_Couch"),V(525,508,0),-90))Put(TEXT("SM_Sofa"),V(525,540,0),-90);
 Put(TEXT("RH_Rug"),V(525,330,0),0,FVector(1),false);
 // The family dog (German Shepherd, RetroStyle Games; CREDITS.md): it stands by the living-room wall, breathing,
 // watching the door. No collision, so it can never block the route. Skipped if the asset is missing.
 if(USkeletalMesh* DogMesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Env/Creatures/Dog/SK_GermanShepherd.SK_GermanShepherd"))){
  AActor* Dog=GetWorld()->SpawnActor<AActor>();
  auto* S=NewObject<USkeletalMeshComponent>(Dog);Dog->SetRootComponent(S);
  S->SetSkeletalMesh(DogMesh);S->SetCollisionEnabled(ECollisionEnabled::NoCollision);S->RegisterComponent();
  // Slot 0 is the body, slot 1 the fur cards (masked by the texture's alpha); see Unreal/import_dog.py.
  if(auto* Body=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Env/Creatures/Dog/M_Dog.M_Dog")))S->SetMaterial(0,Body);
  if(auto* Fur=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Env/Creatures/Dog/M_DogFur.M_DogFur")))S->SetMaterial(1,Fur);
  // The mesh looks down -X, so yaw 38 turns its head to the hall door.
  Dog->SetActorLocationAndRotation(V(690,230,0),FRotator(0,38,0));
  if(auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Env/Creatures/Dog/A_Dog_IdleBreathing.A_Dog_IdleBreathing")))S->PlayAnimation(Idle,true);
  HouseActors.Add(Dog);
 }else UE_LOG(LogTemp,Warning,TEXT("HSII: dog asset missing"));
 // Hall: a Victorian chair from the Mansion Hotel pack beside the phone table.
 Put(TEXT("RH_Armchair"),V(545,60,0),-90);
 if(!Put(TEXT("RH_TV"),V(820,330,0),180))Put(TEXT("SM_TV"),V(820,330,0),180);Put(TEXT("SM_Table"),V(525,330,0),0,{.7f,.6f,.55f});
 if(!Put(TEXT("RH_PhoneTable"),V(650,80,0),-90))Put(TEXT("SM_Landline"),V(650,80,0),-90);
 HouseActors.Add(Box(V(-300,88,170),{.8,.02,.5},Picture(FlatArt,.3f),nullptr,false));
 Put(TEXT("SM_Boiler"),V(-840,-350,0),0);Put(TEXT("SM_Crate"),V(-500,-520,0),12);Put(TEXT("SM_Crate"),V(-780,-200,0),-8);
 Put(TEXT("SM_Wardrobe"),V(-700,-570,0),90);
 // Bookcases from the Old Furniture Pack: 56 cm deep, so they stand 30 cm off the wall face, not 5.
 auto Shelf=[&](FVector At,float Yaw,FVector Old){if(!Put(TEXT("RH_Bookcase"),At,Yaw))Put(TEXT("SM_Bookshelf"),Old,Yaw);};
 Put(TEXT("SM_Desk"),V(-200,-560,0),90);Shelf(V(-360,-350,0),0,V(-385,-350,0));Put(TEXT("SM_Chair"),V(-200,-480,0),-90);
 // Upper floor.
 // Main bedroom: Poly Haven furniture (CC0), a moonlit window and a low bedside lamp.
 Put(TEXT("PH_GothicBed_01"),V(715,380,340),90);Put(TEXT("PH_painted_wooden_nightstand"),V(800,500,340),180);Put(TEXT("PH_alarm_clock_01"),V(786,486,401.6),135);
 Put(TEXT("PH_Rockingchair_01"),V(300,560,340),-120);Put(TEXT("PH_ornate_mirror_01"),V(838,250,440),90);Put(TEXT("PH_vintage_oil_lamp"),V(812,510,401.6),0);
 Lamp(V(690,540,560),FLinearColor(.45,.6,1.f),1800,900);Lamp(V(780,490,455),FLinearColor(1,.62,.3),260,420);
 Lamp(V(480,330,480),FLinearColor(.5,.6,.85),220,700)->SetCastShadows(false); // a faint cool fill so the far corners are not pure black
 // Clutter on the floor, so the room feels lived in and left.
 Put(TEXT("PH_wooden_bookshelf_worn"),V(241,240,340),-90);Put(TEXT("PH_GothicCommode_01"),V(720,141,340),0);
 for(const TCHAR* Part:{TEXT("PH_GothicCommode_01+GothicCommode_01_door01"),TEXT("PH_GothicCommode_01+GothicCommode_01_door02"),TEXT("PH_GothicCommode_01+GothicCommode_01_door03")})Put(Part,V(720,141,340),0);
 Put(TEXT("PH_vintage_radio_transceiver"),V(720,141,461.3),10);
 Put(TEXT("PH_hanging_picture_frame_03"),V(480,588,470),180);Put(TEXT("PH_desk_lamp_arm_01"),V(450,560,417),-60);Put(TEXT("PH_antique_ceramic_vase_01"),V(240,330,340),0);
 Put(TEXT("PH_wooden_bowl_01"),V(560,300,340),30);Put(TEXT("PH_can_rusted"),V(380,200,340),0);Put(TEXT("PH_jug_01"),V(300,330,340),0);
 Put(TEXT("PH_book_encyclopedia_set_01/book_encyclopedia_set_01_book03"),V(800,215,340),25);Put(TEXT("PH_book_encyclopedia_set_01/book_encyclopedia_set_01_book04"),V(790,250,340),-40);
 Put(TEXT("PH_throw_pillows_01/throw_pillows_01_pillow01"),V(700,330,372),-30);
 Put(TEXT("SM_Wardrobe"),V(240,450,340),0);Put(TEXT("SM_Desk"),V(450,560,340),-90);
 Put(TEXT("SM_Bed"),V(-180,480,340),0,{.85f,.9f,1});Put(TEXT("SM_Wardrobe"),V(170,250,340),180);Shelf(V(-50,560,340),-90,V(-50,585,340));
 Put(TEXT("SM_Bath"),V(-575,560,340),0);Put(TEXT("SM_Basin"),V(-840,300,340),0);
 Put(TEXT("SM_Desk"),V(-425,-560,340),90);Shelf(V(-810,-350,340),0,V(-835,-350,340));Put(TEXT("SM_Crate"),V(-150,-500,340),20);
 Put(TEXT("SM_Crate"),V(500,-500,340),0);Put(TEXT("SM_Crate"),V(700,-450,340),25);
 // Basement.
 Put(TEXT("SM_FuseBox"),V(-840,-100,-340),0);Put(TEXT("SM_Boiler"),V(-840,300,-340),0);
 // Pipework from the Industrial Pipes pack (CREDITS.md): risers either side of the boiler, a valve run
 // above it and a pressure gauge by the fuse box. Wall runs stand off the wall by the handwheel's reach.
 Put(TEXT("RH_PipeStraight"),V(-824,170,-340),0);Put(TEXT("RH_PipeStraight"),V(-824,430,-340),0);
 Put(TEXT("RH_PipeValve"),V(-806,300,-100),90,FVector(1),false);
 Put(TEXT("RH_PipeGauge"),V(-815,-330,-190),90,FVector(1),false);
 Put(TEXT("SM_Crate"),V(-780,120,-340),0);Put(TEXT("SM_Crate"),V(300,400,-340),10);Put(TEXT("SM_Crate"),V(450,450,-340),35);
 Put(TEXT("SM_Crate"),V(-300,-450,-340),-15);Put(TEXT("SM_Crate"),V(-500,500,-340),5);Shelf(V(810,200,-340),180,V(835,200,-340));
 PhoneAt=V(650,60,0);FuseAt=V(-790,-100,-340);DrawerAt=V(450,510,340);
 // Hiding places: three wardrobes. You look out through the gap in the doors.
 HideSpots.Add({V(-700,-460,92),V(-700,-565,92),90});
 HideSpots.Add({V(340,450,432),V(245,450,432),0});
 HideSpots.Add({V(70,250,432),V(165,250,432),180});
 // Candles: the only places to save. Each throws a small warm light.
 for(const FVector& At:{V(525,330,42),V(400,555,417),V(450,450,-258)}){
  Candles.Add(At);Put(TEXT("SM_Candle"),At,0,FVector(1),false);
  auto L=Lamp(At+FVector(0,0,24),FLinearColor(1,.55,.25),160,380);L->SetCastShadows(false);
 }
 // Things to find. Pills steady you, batteries charge the phone, three things belong in the drawer.
 auto Item=[&](const TCHAR* Id,const TCHAR* Name,FVector At,int32 Kind,AActor* Look){FHouseItem I;I.Id=Id;I.Name=Name;I.Pos=At;I.Kind=Kind;I.Actor=Look;Items.Add(I);if(Look)HouseActors.Add(Look);};
 Item(TEXT("pills_0"),TEXT("pills"),V(-830,300,430),0,Prop(TEXT("SM_Pills"),V(-830,300,430),0,FVector(1),false));
 Item(TEXT("pills_1"),TEXT("pills"),V(-60,380,342),0,Prop(TEXT("SM_Pills"),V(-60,380,342),0,FVector(1),false));
 Item(TEXT("pills_2"),TEXT("pills"),V(-300,-450,-260),0,Prop(TEXT("SM_Pills"),V(-300,-450,-260),0,FVector(1),false));
 Item(TEXT("battery_0"),TEXT("battery pack"),V(-500,-520,82),1,Box(V(-500,-520,84),{.1,.06,.03},Gold,nullptr,false));
 Item(TEXT("battery_1"),TEXT("battery pack"),V(-150,-500,422),1,Box(V(-150,-500,424),{.1,.06,.03},Gold,nullptr,false));
 Item(TEXT("photo"),TEXT("photograph"),V(-575,330,77),2,Box(V(-575,330,77),{.18,.12,.01},Picture(KitchenArt,.5f),nullptr,false));
 Item(TEXT("card"),TEXT("blue card"),V(-200,-545,77),2,Box(V(-200,-545,77),{.1,.06,.005},Blue,nullptr,false));
 Item(TEXT("key"),TEXT("meter key"),V(-780,120,-258),2,Box(V(-780,120,-258),{.08,.03,.012},Gold,nullptr,false));
 // The thing in the house, and the figure that is only there when you are not looking straight at it.
 Ghost=Figure(V(0,0,-5000),2);Peeker=Figure(V(0,0,-5000),1);
 }
}
void AShopPawn::Save(const FString& Slot){
 State->Position=GetActorLocation();
 Message=UGameplayStatics::SaveGameToSlot(State,SlotPrefix+Slot,0)?TEXT("Saved"):TEXT("Save failed"); Notice=2;
 if(State->House)LogTimes(*Slot);
}
void AShopPawn::Load(const FString& Slot){
 auto S=Cast<UShopSave>(UGameplayStatics::LoadGameFromSlot(SlotPrefix+Slot,0));
 if(!S){Message=TEXT("Slot unavailable"); Notice=2;return;}
 // A retry after a death keeps the play clock running: the time spent dying counts as play.
 const bool Retry=Panel==5&&State&&State->House;
 const float KeepTotal=Retry?State->PlayTime:0.f;
 const TArray<float> KeepChapters=Retry?State->ChapterTimes:TArray<float>();
 State=S; Panel=Dial=0; Timer=0; DeathReason.Empty(); DeathDelay=0;
 if(Retry&&S->House){
  S->PlayTime=FMath::Max(S->PlayTime,KeepTotal);
  while(S->ChapterTimes.Num()<KeepChapters.Num())S->ChapterTimes.Add(0.f);
  for(int32 i=0;i<KeepChapters.Num();++i)S->ChapterTimes[i]=FMath::Max(S->ChapterTimes[i],KeepChapters[i]);
 }
 // A retry replays the library hunt from the photograph.
 if(Hunt||Hidden){SetActorEnableCollision(true);GetCharacterMovement()->SetMovementMode(MOVE_Walking);}
 EndHunt(false);LibScareDone=false;
 SetActorLocation(S->Position,false,nullptr,ETeleportType::TeleportPhysics);
 if(S->House)ApplyHouse();
 if(Stalker){Stalker->SetActorHiddenInGame(true);Stalker->SetActorLocation({420,0,0});}
}
void AShopPawn::SaveSettings(){
 auto S=NewObject<UShopSettings>(this);
 S->Volume=Volume;S->Subtitles=Subtitles;S->Steady=Steady;
 S->Sensitivity=Sensitivity;S->InvertY=InvertY;S->CaptionScale=CaptionScale;
 UGameplayStatics::SaveGameToSlot(S,SlotPrefix+TEXT("HSII_settings"),0);
}
void AShopPawn::LoadSettings(){
 auto S=Cast<UShopSettings>(UGameplayStatics::LoadGameFromSlot(SlotPrefix+TEXT("HSII_settings"),0));
 if(!S)return;
 Volume=FMath::Clamp(S->Volume,0.f,1.f);Subtitles=S->Subtitles;Steady=S->Steady;
 Sensitivity=FMath::Clamp(S->Sensitivity,.25f,2.f);InvertY=S->InvertY;CaptionScale=FMath::Clamp(S->CaptionScale,1.f,1.8f);
}
void AShopPawn::Die(const FString& Reason){
 // It is in your face first. The death screen follows a moment later (Panel 10 holds the game still).
 DeathReason=Reason;Panel=10;DeathDelay=.8f;
 if(Footsteps&&Footsteps->IsPlaying())Footsteps->Stop();
 Scare();
}
bool AShopPawn::Seen(const FString& Scene) const{ return State&&State->Story.Contains(TEXT("seen:")+Scene); }
bool AShopPawn::PlayScene(const FString& Scene){
 if(!State||Seen(Scene)||!Story.Start(Scene))return false;
 State->Story.AddUnique(TEXT("seen:")+Scene);
 Panel=11;Choice=0;
 if(Footsteps&&Footsteps->IsPlaying())Footsteps->Stop();
 PumpStoryAudio();
 return true;
}
USoundBase* AShopPawn::MusicTrack(const FString& Name){
 // Preloaded at start; the disk is only a fallback for a track added after the asset scan.
 if(auto Found=MusicTracks.Find(FName(*Name)))return *Found;
 const FString Path=TEXT("/Game/Archive/game/audio/music/")+Name;
 USoundBase* S=FPackageName::DoesPackageExist(Path)?LoadObject<USoundBase>(nullptr,*(Path+TEXT(".")+Name)):nullptr;
 if(S)MusicTracks.Add(FName(*Name),S);
 return S;
}
void AShopPawn::PumpStoryAudio(){
 for(const FString& Name:Story.Sounds){
  USoundBase* S=Sounds.FindRef(FName(*Name));
  const FString Path=TEXT("/Game/Archive/game/audio/sfx/")+Name;
  if(!S&&FPackageName::DoesPackageExist(Path)&&(S=LoadObject<USoundBase>(nullptr,*(Path+TEXT(".")+Name))))Sounds.Add(FName(*Name),S);
  if(S&&Volume>0)UGameplayStatics::PlaySound2D(this,S,Volume*.8f);
 }
 Story.Sounds.Reset();
 if(Story.StopMusic&&Music)Music->FadeOut(3.f,0.f);
 Story.StopMusic=false;
 for(const FString& Name:Story.Music){
  if(auto S=MusicTrack(Name)){
   if(Music)Music->Stop();
   if(Volume>0)Music=UGameplayStatics::SpawnSound2D(this,S,Volume*.35f);
  }
 }
 Story.Music.Reset();
}
FVector AShopPawn::Steer(const AActor* Mover,const FVector& Dir) const{
 // Local steering: if a solid prop or wall is in the way, take the nearest open heading instead.
 FCollisionQueryParams Q(TEXT("Pursuer"),false);Q.AddIgnoredActor(Mover);Q.AddIgnoredActor(this);
 const FVector A=Mover->GetActorLocation()+FVector(0,0,100);
 auto Open=[&](const FVector& D){FHitResult H;
  return !GetWorld()->SweepSingleByChannel(H,A,A+D*110,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(32),Q);};
 if(Open(Dir))return Dir;
 for(float Turn:{35.f,-35.f,70.f,-70.f,105.f,-105.f}){
  const FVector Heading=Dir.RotateAngleAxis(Turn,FVector::UpVector);
  if(Open(Heading))return Heading;
 }
 return Dir;
}
void AShopPawn::StartHunt(){
 if(!Hunter)return;
 Hunt=true;HuntClock=25.f;Chasing=false;StunClock=-1;HeardClock=0;PatrolIndex=0;BreathHeld=0;Gasping=false;
 Hunter->SetActorLocation({600,12300,0});Hunter->SetActorHiddenInGame(false);
 Message=TEXT("The door will not open. Something is walking between the shelves. Hide. Hold your breath. Last until the lights come back.");Notice=6;
}
void AShopPawn::EndHunt(bool Survived){
 Hunt=Hidden=Chasing=Gasping=false;BreathHeld=0;
 if(Hunter){Hunter->SetActorHiddenInGame(true);Hunter->SetActorLocation({600,12300,-5000});}
 if(Survived){Message=TEXT("The lights come back up. The shelves are only shelves. The door gives.");Notice=4;Cue(TEXT("door_open_creaky"),FVector(-700,12000,120));}
}
void AShopPawn::Scare(){
 if(!Lunger)return;
 ScareTime=.9f;ScareFlash=1.f;++ScareCount;
 Lunger->SetActorHiddenInGame(false);
 if(auto S=Sounds.FindRef(TEXT("stinger_slam"));S&&Volume>0)UGameplayStatics::PlaySound2D(this,S,FMath::Min(1.f,Volume*1.5f));
 Caption=TEXT("[BANG]");CaptionTime=1.2f;
}
void AShopPawn::TickScare(float Dt){
 ScareFlash=FMath::Max(0.f,ScareFlash-Dt*1.6f);
 if(DeathDelay>0){DeathDelay-=Dt;if(DeathDelay<=0&&Panel==10){Panel=5;Cue(TEXT("heartbeat_fast"),GetActorLocation(),.7f);}}
 // The street lamps come back on. If the player is still on the street, it is standing right there.
 if(StreetDark>0){
  StreetDark-=Dt;
  if(StreetDark<=0){
   for(auto& L:StreetLights)if(L)L->SetVisibility(true);
   StreetScareDone=true;
   if(AreaOf(GetActorLocation())==1&&Panel==0)Scare();
  }
 }
 if(!View)return;
 const FVector Eye=View->GetComponentLocation();
 const FVector Fwd=GetControlRotation().Vector().GetSafeNormal2D();
 if(ScareTime>0&&Lunger){
  const float Before=ScareTime;ScareTime-=Dt;
  const float T=.9f-ScareTime;
  // A 0.22 s rush from 2.6 m to 55 cm, then it holds in your face.
  const float Dist=T<.22f?FMath::Lerp(260.f,55.f,T/.22f):55.f;
  FVector P=Eye+Fwd*Dist;P.Z=Eye.Z-LungeEye;
  Lunger->SetActorLocationAndRotation(P,(-Fwd).Rotation());
  if(ScareTime<=.2f&&!Lunger->IsHidden()){Lunger->SetActorHiddenInGame(true);Lunger->SetActorLocation({0,0,-5000});}
  if(Before>0&&ScareTime<=0&&Panel==0)Cue(TEXT("heartbeat_fast"),Eye);
 }
 // Camera: head bob while walking, plus the jolt and FOV punch of a scare.
 const float Jolt=Steady?0.f:FMath::Clamp((ScareTime-.3f)/.6f,0.f,1.f);
 const float Stride=FMath::Clamp(GetVelocity().Size2D()/240.f,0.f,1.35f);
 FVector Offset(0,0,(Steady?0.f:-FMath::Abs(FMath::Sin(Phase))*Stride*2.2f)+(Hidden?-102.f:0.f));
 FRotator Tilt(0,0,Steady?0.f:FMath::Sin(Phase*.5f)*Stride*.6f);
 if(Jolt>0){Offset+=FMath::VRand()*4.f*Jolt;Tilt.Roll+=FMath::FRandRange(-3.f,3.f)*Jolt;}
 View->SetRelativeLocationAndRotation(Offset,Tilt);
 View->SetFieldOfView(90.f-18.f*Jolt);
}
void AShopPawn::Tick(float Dt){
 Super::Tick(Dt);
 auto C=Cast<APlayerController>(GetController()); if(!C||!State||!Door||!Light)return;
 TickScare(Dt);
 MixHouse();
 if(Panel==10)return; // dying: the scare plays, then the death screen
 if(State->House&&ShopRules::CountsAsPlay(Panel))TrackTime(Dt); // play timer: real play only
 auto Hit=[C](FKey K){return C->WasInputKeyJustPressed(K);};
 bool Use=Hit(EKeys::E)||Hit(EKeys::Gamepad_FaceButton_Bottom)||Hit(EKeys::Enter);
 bool Back=Hit(EKeys::Escape)||Hit(EKeys::Gamepad_FaceButton_Right);
 bool Alt=Hit(EKeys::Gamepad_FaceButton_Left);
 const bool Up=Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up);
 const bool Down=Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down);
 const int32 Side=(Hit(EKeys::Right)||Hit(EKeys::Gamepad_DPad_Right))?1:(Hit(EKeys::Left)||Hit(EKeys::Gamepad_DPad_Left))?-1:0;
 Notice-=Dt;
 CaptionTime-=Dt;
 const float Speed=GetVelocity().Size2D();
 const bool Running=C->IsInputKeyDown(EKeys::LeftShift)||C->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick);
 GetCharacterMovement()->MaxWalkSpeed=Running?445.f:240.f;
 const float Stride=FMath::Clamp(Speed/240.f,0.f,1.35f);
 Phase+=Dt*(Speed/21.f);
 const double Swing=FMath::Sin(Phase)*Stride;
 const double Breath=FMath::Sin(GetWorld()->GetTimeSeconds()*(State->Stage==3?5.:1.8));
 if(Parts.Num()==12){
  for(int i=0;i<4;i++){
   FVector Location=Rest[i];Location.Z+=Breath*1.1+FMath::Abs(Swing)*1.6;
   Parts[i]->SetRelativeLocation(Location);
  }
  for(int side=0;side<2;side++){
   const int first=4+4*side;
   for(int j=0;j<4;j++){
    const int index=first+j;
    const bool Leg=j<2;
    const double Angle=Swing*(side?1.:-1.)*(Leg?.41:-.38);
    FVector Location=Rest[index];
    const double Radius=(Leg?0.:51.)-Location.Z;
    Location.X+=Radius*FMath::Sin(Angle);
    Location.Z+=Radius*(1.-FMath::Cos(Angle));
    Parts[index]->SetRelativeLocationAndRotation(Location,FRotator(j==1?0:FMath::RadiansToDegrees(Angle),0,0));
   }
  }
 }

 if(Panel==0&&Speed>30&&GetCharacterMovement()->IsMovingOnGround()&&Volume>0){
  Footsteps->SetVolumeMultiplier(Volume*.26f);
  Footsteps->SetPitchMultiplier(Running?1.55f:1.f);
  if(!Footsteps->IsPlaying())Footsteps->Play();
 }else if(Footsteps->IsPlaying())Footsteps->Stop();
 const double DoorHeight=(State->Stage==2||State->Stage==3)?650.:135.;
 if(Door->GetActorLocation().Z!=DoorHeight)Door->SetActorLocation({400,0,DoorHeight});
 if(Panel==1){
 // Enter / A: the house (new game). P: the original corner-shop prototype route.
 if(Use||Hit(EKeys::P)){
  const bool HouseGame=!Hit(EKeys::P);
  State=NewObject<UShopSave>(this);SetActorLocation(State->Position,false,nullptr,ETeleportType::TeleportPhysics);
  Panel=2;Dial=0;Timer=0;DeathReason.Empty();C->SetControlRotation(FRotator::ZeroRotator);
  ApparitionDone=TvDone=ChairDone=BreathDone=GlimpseDone=false;HallFlicker=TvTime=CardTime=0;PhoneRing=1.5f;
  BedScareDone=StreetScareDone=LibScareDone=false;ScareTime=DeathDelay=BreathClock=StreetDark=0;EndHunt(false);
  TorchDead=TorchBurst=TorchCharge=0;Overloaded=false;Torch->SetIntensity(4500);Torch->SetVisibility(true);
  for(auto& L:StreetLights)if(L)L->SetVisibility(true);
  if(KitchenChair)KitchenChair->SetActorLocationAndRotation({1030,5720,0},FRotator::ZeroRotator);
  View->PostProcessSettings.bOverride_ColorSaturation=false;View->PostProcessSettings.VignetteIntensity=.55f;View->PostProcessSettings.FilmGrainIntensity=.22f;View->PostProcessSettings.SceneFringeIntensity=.35f;
  if(HouseGame)StartHouse();
 }
 else if(Hit(EKeys::C)||Alt)Load(TEXT("HSII_auto"));
 else if(Hit(EKeys::S)||Hit(EKeys::Gamepad_FaceButton_Top)){Panel=3;Row=0;SettingsReturn=1;}
 return;}
 if(Panel==7){if(Back||Use||Hit(EKeys::I)||Hit(EKeys::Gamepad_Special_Left))Panel=0;return;}
 if(Panel==9){if(Back||Use){Panel=0;if(Inspecting==1)PlayScene(TEXT("s_kitchen"));}return;}
 if(Panel==11){
  // Story scene: Enter / A continues, numbers or Up/Down + Enter choose, Esc / B skips to the next choice.
  if(Story.Options.Num()){
   const int32 Count=Story.Options.Num();
   Choice=FMath::Clamp(Choice,0,Count-1);
   if(Up||Hit(EKeys::W))Choice=(Choice+Count-1)%Count;
   if(Down||Hit(EKeys::S))Choice=(Choice+1)%Count;
   int32 Pick=-1;
   const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
   for(int32 i=0;i<FMath::Min(Count,4);++i)if(Hit(Numbers[i]))Pick=i;
   if(Pick<0&&Use)Pick=Choice;
   if(Pick>=0){State->Story.Add(FString::Printf(TEXT("%s:%d"),*Story.Scene,Pick));Choice=0;if(!Story.Pick(Pick))Panel=0;}
  }
  else if(Use){if(!Story.Step())Panel=0;}
  else if(Back){while(Story.Step()&&!Story.Options.Num()){} if(!Story.Active())Panel=0;}
  PumpStoryAudio();
  if(!Panel&&State->Stage!=3&&!State->House)Save(TEXT("HSII_auto"));
  return;}
 if(Panel==8){
  if(Use)Panel=0;
  else if(Hit(EKeys::S)||Hit(EKeys::Gamepad_FaceButton_Top)){Panel=3;Row=0;SettingsReturn=8;}
  else if(Hit(EKeys::M)||Alt){if(State->Stage!=3&&!State->House)Save(TEXT("HSII_auto"));Panel=1;}
  else if(Back)Panel=0;
  return;}
 if(Panel==3){
 // Rows: quality, steady lights, sound, captions, caption size, look sensitivity, invert look.
 constexpr int32 Rows=7;
 if(Up||Hit(EKeys::W))Row=(Row+Rows-1)%Rows;
 if(Down||Hit(EKeys::S))Row=(Row+1)%Rows;
 int32 Dir=Side;
 if(!Dir&&(Use||Hit(EKeys::D)))Dir=1;
 if(!Dir&&Hit(EKeys::A))Dir=-1;
 // Direct shortcuts kept from the first prototype.
 if(Hit(EKeys::T)||Hit(EKeys::Gamepad_RightShoulder))Subtitles=!Subtitles;
 if(Alt||Hit(EKeys::F))Steady=!Steady;
 if(Hit(EKeys::V)||Hit(EKeys::Gamepad_FaceButton_Top))Volume=Volume>=1.f?0.f:Volume+0.25f;
 if(Dir){
  auto G=UGameUserSettings::GetGameUserSettings();
  switch(Row){
   case 0: G->SetOverallScalabilityLevel((G->GetOverallScalabilityLevel()+4+Dir)%4);G->ApplySettings(false);break;
   case 1: Steady=!Steady;break;
   case 2: Volume=FMath::Clamp(Volume+.25f*Dir,0.f,1.f);break;
   case 3: Subtitles=!Subtitles;break;
   case 4: CaptionScale=FMath::Clamp(CaptionScale+.4f*Dir,1.f,1.8f);break;
   case 5: Sensitivity=FMath::Clamp(Sensitivity+.25f*Dir,.25f,2.f);break;
   case 6: InvertY=!InvertY;break;
  }
 }
 if(Back){SaveSettings();Panel=SettingsReturn;}
 return;}
 if(Panel==6&&State->House&&State->Chapter==1&&(Hit(EKeys::N)||Hit(EKeys::Gamepad_FaceButton_Top))){
  State->Chapter=2;State->MemoryStep=0;Panel=0;State->Power=true;
  State->LightsOn=7;State->DeadBulbs=0;State->Battery=100;
  State->Position=FVector(-740,HouseY+175,92);State->Yaw=45;
  ApplyHouse();PlayScene(TEXT("s_kitchen"));return;
 }
 if(Panel==2||Panel==6){if(Use){Panel=Panel==2?0:1;if(!Panel)Save(TEXT("HSII_auto"));}return;}
 if(Panel==5){if(Use){Load(TEXT("HSII_auto"));} if(Back){Panel=1;} return;}
 if(Panel==4){
 if(Back){Panel=0;return;}
 const int32 Count=ShopRules::Choices(State->Asked);
 Choice=FMath::Clamp(Choice,0,Count-1);
 if(Up||Hit(EKeys::W))Choice=(Choice+Count-1)%Count;
 if(Down||Hit(EKeys::S))Choice=(Choice+1)%Count;
 int32 Pick=-1;
 if(Hit(EKeys::One))Pick=0;
 else if(Hit(EKeys::Two))Pick=1;
 else if(Hit(EKeys::Three)&&Count==3)Pick=2;
 else if(Use)Pick=Choice;
 if(Pick==2){
  State->Asked=true;Choice=0;
  Message=TEXT("Keeper: They ring for whoever reads the card. Read it aloud, in order.");Notice=6;
  Cue(TEXT("clock_chime"),FVector(-520,0,145),.7f);
 }else if(Pick>=0){
  State->Trust=ShopRules::Reply(Pick);
  State->Stage=4;Panel=0;Choice=0;Save(TEXT("HSII_auto"));
  Message=State->Trust>0?TEXT("Keeper: Show me. ... I can hold it back for longer."):TEXT("Keeper: Keep your secrets, then. You go alone.");Notice=4;
 }
 return;}
 if(Back){Panel=8;return;}
 if(Hit(EKeys::I)||Hit(EKeys::Gamepad_Special_Left)){Panel=7;return;}
 // Quick save and load belong to the prototype. In the house only candles save.
 if(!State->House&&Hit(EKeys::F5)&&State->Stage!=3)Save(TEXT("HSII_manual"));
 if(!State->House&&Hit(EKeys::F9)){Load(TEXT("HSII_manual"));return;}
 // Torch: tap to toggle (on release). Hold to overload it: a blinding burst, then the torch is dead for 8 s.
 TorchDead=FMath::Max(0.f,TorchDead-Dt);
 if(TorchBurst>0){TorchBurst-=Dt;Torch->SetIntensity(TorchBurst>0?30000.f:4500.f);if(TorchBurst<=0)Torch->SetVisibility(false);}
 if(TorchDead<=0&&!Torch->IsVisible()&&Overloaded){Overloaded=false;Torch->SetVisibility(true);}
 if(C->IsInputKeyDown(EKeys::F)||C->IsInputKeyDown(EKeys::Gamepad_FaceButton_Top)){
  TorchCharge+=Dt;
  if(TorchCharge>=.8f&&!Overloaded&&TorchDead<=0&&Torch->IsVisible()&&(!State->House||ShopRules::CanOverload(State->Battery))){
   Overloaded=true;TorchBurst=.15f;TorchDead=8.f;
   if(State->House)State->Battery=ShopRules::Overload(State->Battery);
   Cue(TEXT("static_burst"),GetActorLocation(),1.6f);
   AActor* Threat=Hunt?Hunter.Get():Haunting?Ghost.Get():nullptr;
   if(Threat){
    const FVector To=Threat->GetActorLocation()+FVector(0,0,150)-GetActorLocation();
    if(To.Size2D()<700&&FVector::DotProduct(C->GetControlRotation().Vector().GetSafeNormal2D(),To.GetSafeNormal2D())>.85f){
     StunClock=0;Chasing=false;Cue(TEXT("stinger_slam"),Threat->GetActorLocation()+FVector(0,0,150),.6f);
     Message=TEXT("It reels back from the light.");Notice=2;
    }
   }
  }
 }else{
  if(TorchCharge>0&&TorchCharge<.4f&&State->House&&State->Battery<=0){Message=TEXT("The phone is dead. Find a battery pack.");Notice=2;}
  else if(TorchCharge>0&&TorchCharge<.4f&&TorchDead<=0)Torch->ToggleVisibility();
  else if(TorchCharge>0&&TorchCharge<.4f){Message=TEXT("The flashlight is dead. Give it a moment.");Notice=1.5f;}
  TorchCharge=0;
 }
 if(!ControlsAdded&&Controls)if(auto Sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(C->GetLocalPlayer())){Sub->AddMappingContext(Controls,0);ControlsAdded=true;}
 auto Value=[C](UInputAction* A){auto In=Cast<UEnhancedPlayerInput>(C->PlayerInput);return In&&A?In->GetActionValue(A).Get<FVector2D>():FVector2D::ZeroVector;};
 const FVector2D Move=Value(MoveAction),Look=Value(LookAction),Stick=Value(StickLookAction);
 AddControllerYawInput(Sensitivity*(Look.X+Dt*100*Stick.X));
 AddControllerPitchInput((InvertY?1.f:-1.f)*Sensitivity*(Look.Y+Dt*75*Stick.Y));
 if(!Hidden){
  AddMovementInput(GetActorForwardVector(),Move.Y);
  AddMovementInput(GetActorRightVector(),Move.X);
 }
 if(State->House){TickHouse(Dt,C,Use);return;}
 auto Near=[this](double X,double Y){return FVector::Dist2D(GetActorLocation(),FVector(X,Y,0))<190;};
 CardTime-=Dt;
 const int32 Zone=AreaOf(GetActorLocation());
 auto Go=[&](FVector To,float Yaw,UTexture2D* Card,const TCHAR* Title){
  SetActorLocation(To,false,nullptr,ETeleportType::TeleportPhysics);
  C->SetControlRotation(FRotator(0,Yaw,0));
  Cue(TEXT("door_open_creaky"),To,1.1f);
  CardTex=Card;CardTitle=Title?Title:TEXT("");CardTime=Card?3.5f:0.f;
  if(State->Stage!=3)Save(TEXT("HSII_auto"));
 };
 if(Zone!=3){
  if(Stalker&&!Stalker->IsHidden())Stalker->SetActorHiddenInGame(true);
  const FVector Me=GetActorLocation();
  const FVector Gaze=C->GetControlRotation().Vector();
  auto Facing=[&](FVector At){return FVector::DotProduct(Gaze.GetSafeNormal2D(),(At-Me).GetSafeNormal2D());};
  if(Zone==0){
   // The flat: the phone, the failing hall light, the figure at the door and the television.
   Prompt=State->Phone?TEXT("Go out through the front door at the end of the hall"):TEXT("Your phone is ringing on the desk");
   if(!State->Phone){
    PhoneRing-=Dt;
    if(PhoneRing<=0){Cue(TEXT("cellphone_ring"),FVector(60,5790,80));PhoneRing=3.f;}
    if(Near(60,5800)){
     Prompt=TEXT("E / A   Answer the phone");
     if(Use){
      State->Phone=true;HallFlicker=2.5f;
      // The phone call is the opening frame scene from the script, when it is available.
      if(!PlayScene(TEXT("hs2_frame"))){Message=TEXT("4:06. Four rings, then a voice you almost know: \"The school library. The chair by the door.\" The line goes dead.");Notice=7;}
      Cue(TEXT("door_close"),FVector(1300,6000,150));
      Save(TEXT("HSII_auto"));
     }
    }
   }
   if(HallLight){
    if(HallFlicker>0){HallFlicker-=Dt;HallLight->SetIntensity(Steady?300.f:(FMath::Frac(HallFlicker*7.3f)>.5f?900.f:0.f));if(HallFlicker<=0)HallLight->SetIntensity(State->Phone?120.f:900.f);}
    else if(!State->Phone&&HallLight->Intensity!=900.f)HallLight->SetIntensity(900);
    else if(State->Phone&&HallLight->Intensity!=120.f)HallLight->SetIntensity(120);
   }
   // Apparition: stands by the front door after the call and is gone when lit or approached.
   if(Apparition){
    const bool Show=State->Phone&&!ApparitionDone&&HallFlicker<=0;
    if(Apparition->IsHidden()==Show)Apparition->SetActorHiddenInGame(!Show);
    if(Show){
     const FVector To=Apparition->GetActorLocation()+FVector(0,0,150)-Me;
     const bool Lit=Torch->IsVisible()&&FVector::DotProduct(C->GetControlRotation().Vector(),To.GetSafeNormal())>.96f&&To.Size()<1300;
     if(Lit||To.Size2D()<450){ApparitionDone=true;Apparition->SetActorHiddenInGame(true);Cue(TEXT("stinger_slam"),Apparition->GetActorLocation()+FVector(0,0,150));}
    }
   }
   // The television switches itself on the first time you pass the living room after the call.
   if(State->Phone&&!TvDone&&Near(800,6050)){TvDone=true;TvTime=4.f;Cue(TEXT("static_burst"),FVector(660,6350,110));}
   if(TvLight){TvTime-=Dt;TvLight->SetIntensity(TvTime>0?(Steady?500.f:250.f+FMath::FRand()*700.f):0.f);}
   // The kitchen chair is pulled out from the table the moment you turn your back on it.
   if(State->Phone&&!ChairDone&&KitchenChair&&Me.X>700&&Me.X<1200&&Me.Y>5400&&Me.Y<5890&&Facing(KitchenChair->GetActorLocation())<0.f){
    ChairDone=true;
    KitchenChair->SetActorLocationAndRotation({1075,5800,0},FRotator(0,35,0));
    Cue(TEXT("chair_squeaky"),KitchenChair->GetActorLocation());
   }
   // While the television is on, something stands in the corner. It is gone when you look straight at it.
   if(Glimpse){
    const bool Show=TvDone&&!GlimpseDone;
    if(Glimpse->IsHidden()==Show)Glimpse->SetActorHiddenInGame(!Show);
    if(Show&&FVector::Dist2D(Me,Glimpse->GetActorLocation())<1600&&Facing(Glimpse->GetActorLocation())>.94f){
     GlimpseDone=true;Glimpse->SetActorHiddenInGame(true);
     Cue(TEXT("whisper_found"),Glimpse->GetActorLocation()+FVector(0,0,150));
    }
   }
   // Back in the bedroom after the call: breathing that is not yours, from just behind you.
   if(State->Phone&&ApparitionDone&&!BreathDone&&FVector::Dist2D(Me,FVector(-150,6000,0))<230){
    BreathDone=true;
    BreathAt=Me-Gaze.GetSafeNormal2D()*120+FVector(0,0,60);BreathClock=8.f;
    Cue(TEXT("breathing"),BreathAt);
   }
   // Turn round to face the breathing and it is right there.
   if(BreathClock>0){
    BreathClock-=Dt;
    if(!BedScareDone&&Facing(BreathAt)>.8f){BedScareDone=true;BreathClock=0;Scare();}
   }
   if(Near(1340,6000)){
    if(State->Phone){Prompt=TEXT("E / A   Go out");if(Use){Go({-330,-6000,100},0,StreetArt,TEXT("THE STREET  /  forty-one doors"));return;}}
    else Prompt=TEXT("Not yet. The phone is still ringing.");
   }
  }
  else if(Zone==1){
   const int32 Doors=FMath::Clamp(int32((Me.X+550)/105.),0,41);
   Prompt=FString::Printf(TEXT("Count the doors.   %d / 41"),Doors);
   // Halfway down the street every lamp goes out. When they come back, it is in front of you.
   if(!StreetScareDone&&StreetDark<=0&&Me.X>1800){
    StreetDark=1.5f;
    for(auto& L:StreetLights)if(L)L->SetVisibility(false);
    Cue(TEXT("door_close"),Me+Gaze*600);
   }
   if(Near(1390,-5700)){Prompt=TEXT("E / A   Enter the school library");if(Use){Go({-450,12000,100},0,Cover,TEXT("THE SCHOOL LIBRARY"));return;}}
   else if(Near(4000,-6000)){
    if(State->Photo){Prompt=TEXT("E / A   Enter the corner store");if(Use){Go({0,0,100},0,nullptr,nullptr);if(!PlayScene(TEXT("s_corner_shop"))){Message=TEXT("There is a corner store forty-one doors from my apartment.");Notice=4;}return;}}
    else{Prompt=TEXT("The corner store is locked. Something is waiting at the school first.");if(Use){Message=TEXT("The door won't give. Through the glass, a blue card on the counter.");Notice=3;}}
   }
   else if(Near(-560,-6000)){Prompt=TEXT("E / A   Go home");if(Use){Go({1100,6000,100},180,nullptr,nullptr);return;}}
  }
  else{
   Prompt=State->Photo?TEXT("Leave by the door you came in"):TEXT("The chair by the door");
   // The lights go down once the photograph has been taken, and stay down on reload.
   const float Target=State->Photo?(Steady?700.f:220.f):1300.f;
   for(auto& L:LibraryLights)if(L&&L->Intensity!=Target)L->SetIntensity(Target);
   // With the photograph taken and the lights down, turning toward the exit brings it out of the doorway.
   if(State->Photo&&!LibScareDone&&Panel==0&&FVector::Dist2D(Me,FVector(-700,12000,0))<500&&Facing(FVector(-700,12000,0))>.9f){
    LibScareDone=true;Scare();StartHunt();
   }
   if(Hunt&&Hunter){
    HuntClock-=Dt;
    if(HuntClock<=0)EndHunt(true);
    else{
     // Hiding places: under the two study tables. Collision and movement are off while hidden.
     auto Hide=[&](bool On,double X){
      Hidden=On;BreathHeld=0;Gasping=false;
      SetActorEnableCollision(!On);
      if(On){GetCharacterMovement()->DisableMovement();SetActorLocation({X,11750,88},false,nullptr,ETeleportType::TeleportPhysics);}
      else{GetCharacterMovement()->SetMovementMode(MOVE_Walking);SetActorLocation({X,11850,100},false,nullptr,ETeleportType::TeleportPhysics);}
     };
     if(Hidden){Prompt=TEXT("Hidden under the table.   Hold RMB / LT   hold your breath     E / A   come out");if(Use)Hide(false,Me.X);}
     else if(FVector::Dist2D(Me,FVector(-250,11840,0))<120||FVector::Dist2D(Me,FVector(250,11840,0))<120){
      Prompt=TEXT("E / A   Hide under the table");
      if(Use)Hide(true,Me.X<0?-250.:250.);
     }
     else Prompt=FString::Printf(TEXT("Stay out of its sight. Hide.   The lights come back in %d"),FMath::CeilToInt(HuntClock));
     // Breath: six seconds, then a gasp it can hear across the room.
     const bool Holding=Hidden&&!Gasping&&(C->IsInputKeyDown(EKeys::RightMouseButton)||C->IsInputKeyDown(EKeys::Gamepad_LeftTrigger));
     BreathHeld=Holding?BreathHeld+Dt:FMath::Max(0.f,BreathHeld-Dt*1.5f);
     float Burst=0.f;
     if(Holding&&ShopRules::BreathLeft(BreathHeld)<=0){Gasping=true;Burst=800.f;Cue(TEXT("breathing"),Me,1.3f);Message=TEXT("You gasp for air.");Notice=2;}
     if(Gasping&&BreathHeld<1.f)Gasping=false;
     const FVector HP=Hunter->GetActorLocation();
     const float Gap=FVector::Dist2D(HP,Me);
     if(StunClock>=0){StunClock+=Dt;if(!ShopRules::Stunned(StunClock))StunClock=-1;}
     if(ShopRules::Heard(FMath::Max(Burst,ShopRules::Noise(Hidden,Holding,Running,Speed>30)),Gap)){LastHeard=Me;HeardClock=2.f;}
     HeardClock-=Dt;
     // Sight: in the open, within 9 m, in front of it, nothing in between.
     bool Sees=false;
     if(!Hidden&&Gap<900&&FVector::DotProduct(Hunter->GetActorForwardVector(),(Me-HP).GetSafeNormal2D())>.3f){
      FHitResult H;FCollisionQueryParams Q(TEXT("Sight"),false);Q.AddIgnoredActor(Hunter);Q.AddIgnoredActor(this);
      Sees=!GetWorld()->LineTraceSingleByChannel(H,HP+FVector(0,0,200),Me+FVector(0,0,60),ECC_Visibility,Q);
     }
     if(Sees){Chasing=true;LastHeard=Me;HeardClock=2.f;}
     else if(HeardClock<=0)Chasing=false;
     static const FVector Patrol[]={{550,12000,0},{-10,12250,0},{-450,11650,0},{500,11620,0}};
     const bool Alert=Chasing||HeardClock>0;
     const FVector Goal=Alert?LastHeard:Patrol[PatrolIndex];
     if(!Alert&&FVector::Dist2D(HP,Goal)<80)PatrolIndex=(PatrolIndex+1)%4;
     if(StunClock<0){
      const FVector Dir=Steer(Hunter,(Goal-HP).GetSafeNormal2D());
      FVector Next=HP+Dir*ShopRules::HunterSpeed(Alert)*Dt;Next.Z=0;
      Hunter->SetActorLocationAndRotation(Next,Dir.Rotation());
     }
     StalkerCue-=Dt;
     if(Gap<450&&StalkerCue<=0){Cue(Alert?TEXT("heartbeat_fast"):TEXT("breathing"),HP+FVector(0,0,150));StalkerCue=1.3f;}
     if(StunClock<0&&ShopRules::Caught(Gap)&&(!Hidden||Alert)){
      if(Hidden){SetActorEnableCollision(true);GetCharacterMovement()->SetMovementMode(MOVE_Walking);}
      EndHunt(false);Die(TEXT("It found you between the shelves."));return;
     }
    }
   }
   if(!State->Photo&&Near(-560,12260)){
    Prompt=TEXT("E / A   Pick up the photograph");
    if(Use){
     State->Photo=true;Inspecting=1;Panel=9;
     Cue(TEXT("chair_squeaky"),FVector(300,12300,60));
     Save(TEXT("HSII_auto"));return;
    }
   }
   if(Hunt&&Near(-660,12000)){Prompt=TEXT("The door will not open.");}
   else if(Near(-660,12000)){Prompt=TEXT("E / A   Back to the street");if(Use){Go({1390,-5950,100},-90,nullptr,nullptr);return;}}
  }
  return;
 }
 NextNoise-=Dt;
 if(NextNoise<=0){
  const bool Close=State->Stage==3||FMath::RandBool();
  Cue(Close?TEXT("whisper_behind"):TEXT("knock_three"),Close?GetActorLocation()-GetActorForwardVector()*230:FVector(400,0,140));
  NextNoise=FMath::FRandRange(16.f,34.f);
 }
 Prompt=TEXT("Look left for the blue card");
 int32& Step=State->Stage;
 if(ReceiptProp)ReceiptProp->SetActorHiddenInGame(State->Receipt);
 if(Step!=3&&Stalker&&!Stalker->IsHidden())Stalker->SetActorHiddenInGame(true);
 if(!State->Receipt&&Step!=3&&Near(-250,-560)){
  Prompt=TEXT("E / A   Pick up crumpled receipt");
  if(Use){State->Receipt=true;Inspecting=0;Panel=9;Cue(TEXT("click"),GetActorLocation());if(Step!=3)Save(TEXT("HSII_auto"));return;}
 }
 if(Step==0&&Near(100,-460)){Prompt=TEXT("E / A   Inspect handwritten price card");if(Use){Step=1;Save(TEXT("HSII_auto"));}}
 else if(Step==1){
 Prompt=TEXT("Find the keeper opposite the counter");
 if(Near(100,460)){Prompt=TEXT("E / A   Talk to keeper");if(Use){Typed.Empty();Panel=4;}}}
 else if(Step==4){
 Prompt=FString::Printf(TEXT("Three chimes behind the entrance. Repeat the card time.   %d / 3"),State->Chimes);
 for(int i=-1;i<=1;++i){
 if(!Near(-520,i*360.))continue;
 int Bell=i<0?0:i==0?6:4;
 Prompt=FString::Printf(TEXT("E / A   Ring chime %d     %d / 3"),Bell,State->Chimes);
 if(Use){
 Cue(TEXT("clock_chime"),FVector(-520,i*360.,145),0.8f+Bell*0.06f);
 State->Chimes=ShopRules::Chime(State->Chimes,Bell);
 if(State->Chimes==3){Cue(TEXT("door_open_creaky"),FVector(400,0,120));Step=2;Save(TEXT("HSII_auto"));}
 else {Notice=2;Message=State->Chimes?TEXT("A second tone answers."):TEXT("Silence. Start again.");}
 break;
 }
 }
 }
 else if(Step==2){
 Prompt=TEXT("Past the door, tune the echo dial to the card's last digit");
 if(Near(820,0)){
 Prompt=FString::Printf(TEXT("Dial %d    Q / X rotate    E / A confirm"),Dial);
 if(Hit(EKeys::Q)||Alt){Dial=ShopRules::Rotate(Dial);Cue(TEXT("clock_tick_tock_01"),FVector(820,0,120));}
 if(Use){if(ShopRules::Unlock(Step,Dial)){Step=3;Notice=0;Cue(TEXT("heartbeat_fast"),GetActorLocation());Timer=ShopRules::Seconds(State->Trust);
  // Facing into the room (+X) from the first frame, not left turned from an earlier attempt.
  Stalker->SetActorLocationAndRotation({420,0,0},FRotator::ZeroRotator);Stalker->SetActorHiddenInGame(false);StalkerCue=0;}
 else {Message=TEXT("The room echoes the wrong number.");Notice=2;}}}}
 else if(Step==3){
 Timer-=Dt;Prompt=FString::Printf(TEXT("Reach the far exit!  %.1f"),Timer);
 if(ShopRules::Outcome(Timer,false,State->Trust)<0){Die(TEXT("The room closes around you."));return;}
 // Adaptive pursuit: speed depends on the keeper's trust and on the torch.
 Stalker->SetActorHiddenInGame(false);
 FVector From=Stalker->GetActorLocation(), To=GetActorLocation();To.Z=0;
 const FVector Dir=Steer(Stalker,(To-From).GetSafeNormal2D());
 // It stands in the doorway for a moment before it moves, giving the player a head start.
 const bool Emerging=ShopRules::Seconds(State->Trust)-Timer<1.5f;
 Stalker->SetActorLocationAndRotation(From+Dir*(Emerging?0.f:ShopRules::StalkerSpeed(State->Trust,Torch->IsVisible()))*Dt,Dir.Rotation());
 const float Gap=FVector::Dist2D(Stalker->GetActorLocation(),GetActorLocation());
 StalkerCue-=Dt;
 if(StalkerCue<=0){Cue(Gap<350?TEXT("heartbeat_fast"):TEXT("whisper_behind"),Stalker->GetActorLocation()+FVector(0,0,150));StalkerCue=Gap<350?1.2f:2.6f;}
 if(ShopRules::Caught(Gap)){Die(TEXT("It was right behind you."));return;}
 if(Near(1350,0)){Prompt=TEXT("E / A   Leave");if(Use)Panel=6;}}
 Light->SetIntensity(Step==3&&!Steady?800+650*FMath::Sin(GetWorld()->GetTimeSeconds()*3):1600);
}
void AShopHUD::DrawHUD(){
 Super::DrawHUD();
 auto P=Cast<AShopPawn>(GetOwningPawn());if(!P||!P->State||!Canvas)return;
 const float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1280.f,H/720.f);
 const FLinearColor Paper(.93f,.84f,.68f),Accent(.94f,.19f,.095f);
 // Scare flash: white for an instant, then a red wash that fades. Dimmed with Steady lights.
 auto Flash=[&]{
  const float A=P->ScareFlash,Calm=P->Steady?.35f:1.f;
  if(A>.8f)DrawRect(FLinearColor(1,1,1,(A-.8f)*3.5f*Calm),0,0,W,H);
  else if(A>0)DrawRect(FLinearColor(.55f,0,0,A*.6f*Calm),0,0,W,H);
 };
 if(P->Panel==10){Flash();return;}
 if(P->Panel==11){
  // A story scene over the dimmed 3D view: speaker, word-wrapped line, choices.
  const FStoryPlayer& St=P->Story;
  UFont* Font=GEngine->GetMediumFont();
  auto Wrap=[&](const FString& In,float MaxW,float Sc){
   TArray<FString> Out,Words;FString Line;In.ParseIntoArray(Words,TEXT(" "));
   for(const FString& Wd:Words){
    const FString Try=Line.IsEmpty()?Wd:Line+TEXT(" ")+Wd;float TW=0,TH=0;GetTextSize(Try,TW,TH,Font,Sc);
    if(TW>MaxW&&!Line.IsEmpty()){Out.Add(Line);Line=Wd;}else Line=Try;
   }
   if(!Line.IsEmpty())Out.Add(Line);
   return Out;
  };
  DrawRect(FLinearColor(0,0,0,St.Center?.82f:.45f),0,0,W,H);
  const float Sc=1.3f*S,LineH=26*S;
  if(St.Center){
   const auto Lines=Wrap(St.Text,W*.6f,1.6f*S);
   float Y=H*.42f-Lines.Num()*15*S;
   for(const FString& L:Lines){float TW=0,TH=0;GetTextSize(L,TW,TH,Font,1.6f*S);DrawText(L,Paper,(W-TW)*.5f,Y,Font,1.6f*S);Y+=32*S;}
  }else{
   const auto Lines=Wrap(St.Text,W*.8f,Sc);
   const float Top=H-(70+Lines.Num()*26)*S-(St.Options.Num()?St.Options.Num()*30*S+12*S:0);
   DrawRect(FLinearColor(.005f,.009f,.012f,.9f),W*.06f,Top,W*.88f,H-Top-24*S);
   DrawRect(Accent,W*.06f,Top,3*S,H-Top-24*S);
   float Y=Top+14*S;
   if(!St.Who.IsEmpty()){DrawText(St.Who.ToUpper(),Accent,W*.08f,Y,Font,1.1f*S);Y+=24*S;}
   for(const FString& L:Lines){DrawText(L,FLinearColor(.93f,.85f,.7f),W*.08f,Y,Font,Sc);Y+=LineH;}
   Y+=10*S;
   for(int32 i=0;i<St.Options.Num();++i){
    DrawText(FString::Printf(TEXT("%s %d.  %s"),i==P->Choice?TEXT(">"):TEXT("  "),i+1,*St.Options[i]),i==P->Choice?Paper:FLinearColor(.6f,.58f,.52f),W*.08f,Y,Font,Sc);Y+=30*S;
   }
  }
  DrawText(St.Options.Num()?TEXT("1-4 / Up Down + Enter   choose"):TEXT("Enter / A   continue      Esc / B   skip"),FLinearColor(.6f,.58f,.52f),W*.08f,H-20*S,GEngine->GetSmallFont(),1.f*S);
  if(St.Placeholder)DrawText(TEXT("PLACEHOLDER SCRIPT"),Accent,W*.8f,20*S,GEngine->GetSmallFont(),1.f*S);
  Flash();
  return;
 }
 if(P->Panel==1){
  DrawRect(FLinearColor::Black,0,0,W,H);
  if(P->Cover){
   const float Scale=FMath::Max(W/16.f,H/9.f);
   DrawTexture(P->Cover,(W-16*Scale)*.5f,(H-9*Scale)*.5f,16*Scale,9*Scale,0,0,1,1,FLinearColor(.63,.66,.75));
  }
  for(int i=0;i<128;++i)DrawRect(FLinearColor(0,0,0,.94f*FMath::Square(1-i/128.f)),i*W/128,0,W/128,H);
  auto Label=[&](const FString& Text,float X,float Y,float Size,FLinearColor Color){
   DrawText(Text,Color,W*.075f+X*S,H*.5f+Y*S,GEngine->GetLargeFont(),Size*S);
  };
  Label(TEXT("P E N D L E Y    I N T E R A C T I V E"),0,-235,.75f,Paper);
  Label(TEXT("HS OF DEATH"),0,-175,3.2f,Paper);
  Label(TEXT("II"),274,-175,3.2f,Accent);
  DrawRect(Accent,W*.075f,H*.5f-72*S,64*S,3*S);
  Label(TEXT("NEW GAME"),0,-18,1.2f,Paper);Label(TEXT("ENTER   /   A"),242,-13,.75f,Accent);
  Label(TEXT("PROTOTYPE ROUTE  (the corner store)     P"),0,150,.7f,Paper);
  Label(TEXT("CONTINUE"),0,38,1.2f,Paper);Label(TEXT("C   /   X"),242,43,.75f,Accent);
  Label(TEXT("SETTINGS"),0,94,1.2f,Paper);Label(TEXT("S   /   Y"),242,99,.75f,Accent);
  Label(TEXT("THE HOUSE     /     NON-CANONICAL PROTOTYPE"),0,248,.68f,Paper);
  // Third-party model credits. Keep in step with CREDITS.md.
  Label(TEXT("3D models via RenderHub:   Old TV Set Type 1 by MMr3dLab     Old Telephone X1 by chhatrashal"),0,292,.5f,Paper);
  Label(TEXT("Props Old Dirty Chair by MC3D57     Industrial Pipes Asset Pack by MagicCGIStudios"),0,316,.5f,Paper);
  Label(TEXT("Via Fab:   Old Furniture Pack by BB Arts (CC BY 4.0)     Abandoned Old Horror Mansion Hotel by karaman     Props and textures: Poly Haven artists (CC0)"),0,340,.5f,Paper);
  Label(TEXT("German Shepherd 3D Dog Model by RetroStyle Games     Realistic 3D Child Character by NoEdge     Zombie Number 10 by Tony Flanagan (CC BY 4.0)"),0,364,.5f,Paper);
  if(P->Notice>0)Label(P->Message,0,175,.85f,Accent);
  return;
 }
 // Full-screen original art: 16:9, cropped to cover, tinted.
 auto Backdrop=[&](UTexture2D* Tex,FLinearColor Tint){
  if(!Tex)return;
  const float Scale=FMath::Max(W/16.f,H/9.f);
  DrawTexture(Tex,(W-16*Scale)*.5f,(H-9*Scale)*.5f,16*Scale,9*Scale,0,0,1,1,Tint);
 };
 if(P->Panel==2){DrawRect(FLinearColor::Black,0,0,W,H);Backdrop(P->HomeArt,FLinearColor(.35f,.38f,.5f));}
 if(P->Panel==6){DrawRect(FLinearColor::Black,0,0,W,H);Backdrop(P->FlatArt,FLinearColor(.55f,.55f,.65f));}
 if(P->Panel==9&&P->Inspecting==1&&P->KitchenArt){
  // The photograph, held up to the light: a framed print in the centre of the screen.
  DrawRect(FLinearColor(0,0,0,.8f),0,0,W,H);
  const float PW=560*S,PH=315*S,X=(W-PW)*.5f,Y=H*.08f;
  DrawRect(FLinearColor(.85f,.82f,.74f),X-14*S,Y-14*S,PW+28*S,PH+28*S);
  DrawTexture(P->KitchenArt,X,Y,PW,PH,0,0,1,1,FLinearColor(.9f,.85f,.78f));
 }
 if(!P->Panel&&P->CardTime>0&&P->CardTex){
  // Location card on arrival: the original background, fading out over the live scene.
  const float A=FMath::Clamp(P->CardTime/1.2f,0.f,1.f);
  Backdrop(P->CardTex,FLinearColor(.8f,.8f,.85f,A));
  DrawRect(FLinearColor(0,0,0,.55f*A),0,H*.42f,W,72*S);
  DrawText(P->CardTitle,FLinearColor(.93f,.84f,.68f,A),W*.075f,H*.42f+16*S,GEngine->GetLargeFont(),1.6f*S);
 }
 // The house: almost no HUD. A short prompt, messages, captions, the phone battery while the torch is on.
 if(P->State->House&&(P->Panel==0||P->Panel==2||P->Panel==6||P->Panel==7)){
  UFont* Font=GEngine->GetMediumFont();
  auto Center=[&](const FString& Text,float Y,float Size,FLinearColor Color){
   TArray<FString> Lines;Text.ParseIntoArray(Lines,TEXT("\n"),false);
   for(const FString& L:Lines){float TW=0,TH=0;GetTextSize(L,TW,TH,Font,Size*S);DrawText(L,Color,(W-TW)*.5f,Y,Font,Size*S);Y+=TH+4*S;}
  };
  if(P->Panel==2){
   DrawRect(FLinearColor::Black,0,0,W,H);
   Center(TEXT("4:06\n\nYou wake in the dark. Somewhere downstairs, the phone is ringing.\nNobody else lives here."),H*.36f,1.4f,Paper);
   Center(TEXT("Stay in the light. Rest by candles. Hide when it comes.\n\nEnter / A   Begin"),H*.68f,1.f,FLinearColor(.6f,.58f,.52f));
   return;
  }
  if(P->Panel==6){
   DrawRect(FLinearColor::Black,0,0,W,H);
   if(P->State->Chapter==3){
    Center(TEXT("END OF CHAPTER THREE"),H*.4f,1.4f,Paper);
   }else Center(TEXT("The drawer is shut. The phone rings four times, and stops.\n\nEND OF CHAPTER ONE"),H*.4f,1.4f,Paper);
   Center(P->TimeLine(),H*.5f,1.f,FLinearColor(.75f,.72f,.65f));
   if(P->State->Chapter==1)Center(TEXT("N / Y   Continue into chapter two"),H*.57f,1.f,Paper);
   Center(TEXT("NON-CANONICAL PROTOTYPE        Enter / A   Menu"),H*.7f,1.f,FLinearColor(.6f,.58f,.52f));
   return;
  }
  if(P->Hidden){
   // Inside the wardrobe: dark, with a crack of light between the doors.
   DrawRect(FLinearColor(0,0,0,.93f),0,0,W*.47f,H);DrawRect(FLinearColor(0,0,0,.93f),W*.53f,0,W*.47f,H);
   DrawRect(FLinearColor(0,0,0,.6f),W*.47f,0,W*.06f,H);
   const float Left=ShopRules::BreathLeft(P->BreathHeld)/6.f;
   if(P->BreathHeld>0)DrawRect(P->Gasping?Accent:FLinearColor(.6f,.7f,.8f,.5f),W*.5f-60*S,H*.9f,120*S*Left,3*S);
  }
  if(P->Panel==7){
   DrawRect(FLinearColor(0,0,0,.82f),0,0,W,H);
   DrawText(P->Journal()+TEXT("\n\nI / Enter   close"),Paper,W*.12f,H*.18f,Font,1.25f*S);
   Flash();return;
  }
  if(P->CaptionTime>0&&P->Subtitles)Center(P->Caption,H*.12f,1.1f*P->CaptionScale,FLinearColor(.85f,.8f,.7f,.9f));
  if(P->State->Chapter>1)Center(FString::Printf(TEXT("NIGHTMARE   /   %d     NON-CANONICAL"),P->State->Chapter),H*.06f,.88f,Paper);
  if(!P->HousePrompt.IsEmpty())Center(P->HousePrompt,H*.62f,1.f,FLinearColor(.85f,.8f,.7f,.75f));
  if(P->Notice>0)Center(P->Message,H*.82f,1.15f,FLinearColor(.93f,.85f,.7f,FMath::Clamp(P->Notice,0.f,1.f)));
  if(P->Torch&&P->Torch->IsVisible())DrawText(FString::Printf(TEXT("%d%%"),FMath::RoundToInt(P->State->Battery)),FLinearColor(.7f,.75f,.8f,.5f),W-70*S,H-34*S,GEngine->GetSmallFont(),1.f*S);
  if(!P->Hidden)DrawRect(FLinearColor(.93f,.85f,.7f,.35f),W*.5f-1.5f*S,H*.5f-1.5f*S,3*S,3*S);
  Flash();
  return;
 }
 FString T=P->Prompt;
 switch(P->Panel){
 case 1:T=TEXT("HS OF DEATH II    /    NON-CANON TEST\n\nEnter / A   New game     C / X   Continue     S / Y   Settings");break;
 case 2:T=TEXT("4:06     /     Your room\nThere is a corner store forty-one doors from my apartment. Tonight the phone rings first.\n\nEnter / A   Begin");break;
 case 7:{
  T=TEXT("INVENTORY  /  EVIDENCE");
  if(P->State->Stage)T+=TEXT("\n-  Blue price card. Handwritten in blue marker. The figures read 4:06.");
  if(P->State->Photo)T+=TEXT("\n-  Photograph from the library chair. A kitchen, washed out to sepia. On the back: forty-one.");
  if(P->State->Receipt)T+=TEXT("\n-  Crumpled receipt. One bottle of milk. Dated tomorrow.");
  if(!P->State->Stage&&!P->State->Receipt&&!P->State->Photo)T+=TEXT("\n(empty)");
  T+=P->State->Trust>0?TEXT("\nYou showed the keeper the card."):P->State->Trust<0?TEXT("\nYou kept the card hidden."):TEXT("");
  T+=TEXT("\nI   /   Enter     Close");break;}
 case 3:{
  const auto G=UGameUserSettings::GetGameUserSettings();
  static const TCHAR* Quality[]={TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Epic")};
  const FString Rows[]={
   FString::Printf(TEXT("Graphics quality     %s"),Quality[FMath::Clamp(G->GetOverallScalabilityLevel(),0,3)]),
   FString::Printf(TEXT("Steady lights (no flicker)     %s"),P->Steady?TEXT("ON"):TEXT("OFF")),
   FString::Printf(TEXT("Sound     %d%%"),FMath::RoundToInt(P->Volume*100)),
   FString::Printf(TEXT("Captions     %s"),P->Subtitles?TEXT("ON"):TEXT("OFF")),
   FString::Printf(TEXT("Caption size     %d%%"),FMath::RoundToInt(P->CaptionScale*100)),
   FString::Printf(TEXT("Look sensitivity     %.2f"),P->Sensitivity),
   FString::Printf(TEXT("Invert look     %s"),P->InvertY?TEXT("ON"):TEXT("OFF"))};
  T=TEXT("SETTINGS     Up/Down select     Left/Right or Enter / A change     Esc / B save and back");
  for(int i=0;i<7;++i)T+=FString::Printf(TEXT("\n%s %s"),i==P->Row?TEXT(">"):TEXT("  "),*Rows[i]);
  break;}
 case 4:{
  T=TEXT("Keeper: You found something. What is it?");
  const TCHAR* Lines[]={TEXT("Show the blue card."),TEXT("\"It's nothing.\" Keep it hidden."),TEXT("\"What are the chimes for?\"")};
  for(int i=0;i<ShopRules::Choices(P->State->Asked);++i)T+=FString::Printf(TEXT("\n%s %d.  %s"),i==P->Choice?TEXT(">"):TEXT("  "),i+1,Lines[i]);
  break;}
 case 5:T=(P->DeathReason.IsEmpty()?FString(TEXT("The room closes.")):P->DeathReason)+TEXT("\n\nEnter / A   Retry from checkpoint     Esc / B   Menu");break;
 case 6:
  T=ShopRules::Outcome(P->Timer,true,P->State->Trust)==2?TEXT("Two sets of footsteps outside. The keeper kept their word."):TEXT("Only your footsteps. The store door locks behind you.");
  if(P->State->Receipt)T+=TEXT("\nIn your pocket, the receipt. Tomorrow's date. Your handwriting.");
  T+=TEXT("\nHome again. The apartment is exactly as you left it, except the photograph is on your pillow.");
  T+=TEXT("\n\nENDING  /  NON-CANONICAL PROTOTYPE      Enter / A   Menu");break;
 case 8:T=TEXT("PAUSED\n\nEnter / A   Resume     S / Y   Settings     M / X   Save and quit to menu");if(P->State->House)T+=TEXT("\n\n")+P->TimeLine();break;
 case 9:T=P->Inspecting==1
  ?TEXT("PHOTOGRAPH\nA kitchen you have never stood in. Pans in the sink, a towel on the oven door.\nOn the back, in blue marker: 41.\n\nE / Enter   Put it away")
  :TEXT("CRUMPLED RECEIPT\nOne bottle of milk, 4:06. The date is tomorrow's.\nThe signature is yours.\n\nE / Enter   Put it away");break;
 default:T+=TEXT("\nWASD / sticks   Move & look    F / Y   Light    F5 / F9   Save / load    Shift   Run    I   Inventory    Esc   Pause");
 if(P->State->Stage)T+=TEXT("\nEvidence    Blue card   4:06");
 }
 if(P->CaptionTime>0&&P->Subtitles&&!P->Panel)DrawText(P->Caption,Paper,W*.38f,H*.1f,GEngine->GetMediumFont(),S*1.4f*P->CaptionScale);
 if(P->Notice>0)T+=TEXT("\n")+P->Message;
 int32 Lines=1;for(TCHAR Ch:T)if(Ch=='\n')++Lines;
 float Y=H-FMath::Max(P->Panel?212.f:148.f,40.f+Lines*24.f)*S;
 if(P->Panel==5)DrawRect(FLinearColor(.25f,0,0,.45f),0,0,W,H);
 DrawRect(FLinearColor(.005f,.009f,.012f,.88f),W*.045f,Y,W*.91f,H-Y-20*S);
 DrawRect(Accent,W*.045f,Y,3*S,H-Y-20*S);
 DrawText(T,FLinearColor(.93f,.85f,.7f),W*.07f,Y+17*S,GEngine->GetMediumFont(),1.32f*S);
 // Held breath: a bar that drains over six seconds.
 if(!P->Panel&&P->Hidden){
  const float Left=ShopRules::BreathLeft(P->BreathHeld)/6.f;
  DrawRect(FLinearColor(0,0,0,.6f),W*.5f-120*S,H*.7f,240*S,10*S);
  DrawRect(P->Gasping?Accent:FLinearColor(.6f,.75f,.9f,.9f),W*.5f-120*S,H*.7f,240*S*Left,10*S);
 }
 // A small aiming dot for first-person interaction.
 if(!P->Panel&&P->CardTime<=0)DrawRect(FLinearColor(.93f,.85f,.7f,.55f),W*.5f-2*S,H*.5f-2*S,4*S,4*S);
 Flash();
}

// ---- Developer prop gallery (console commands) ------------------------------------------------------------------
// Show_Props.bat drives these in Play In Editor to photograph the imported Poly Haven furniture lit by the real game renderer.
void AShopPawn::GalleryAdd(const FString& MeshPath,float X,float Y,float Z,float Yaw,float Scale){
 UStaticMesh* PropMesh=LoadObject<UStaticMesh>(nullptr,*MeshPath);
 if(!PropMesh){UE_LOG(LogTemp,Warning,TEXT("HSII gallery: %s missing"),*MeshPath);return;}
 auto A=GetWorld()->SpawnActor<AActor>();
 auto M=NewObject<UStaticMeshComponent>(A);A->SetRootComponent(M);
 M->SetStaticMesh(PropMesh);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 M->SetRelativeLocationAndRotation(FVector(X,Y,Z),FRotator(0,Yaw,0));M->SetRelativeScale3D(FVector(Scale));M->RegisterComponent();
}
void AShopPawn::GalleryLight(float X,float Y,float Z,float Intensity,float Radius){
 auto A=GetWorld()->SpawnActor<AActor>();
 auto L=NewObject<UPointLightComponent>(A);A->SetRootComponent(L);
 L->SetWorldLocation(FVector(X,Y,Z));L->SetLightColor(FLinearColor(1.f,.93f,.82f));L->SetIntensity(Intensity);L->SetAttenuationRadius(Radius);
 L->SetCastShadows(false);L->RegisterComponent();
}
void AShopPawn::GalleryLook(float X,float Y,float Z,float Pitch,float Yaw){
 Panel=0;
 GetCharacterMovement()->SetMovementMode(MOVE_Flying);GetCharacterMovement()->Velocity=FVector::ZeroVector;
 SetActorLocation(FVector(X,Y,Z),false,nullptr,ETeleportType::TeleportPhysics);
 if(auto PC=Cast<APlayerController>(GetController()))PC->SetControlRotation(FRotator(Pitch,Yaw,0));
}
