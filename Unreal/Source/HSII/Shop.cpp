#include "Shop.h"
#include "RoomAging.h"
#include "ShopRules.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Misc/PackageName.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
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
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/GameViewportClient.h"
#include "Sound/SoundWave.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "UObject/UnrealType.h"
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
 Torch->SetRelativeLocation(FVector(36,10,-8)); Torch->Intensity=4500; Torch->AttenuationRadius=1450;
 Torch->SetRelativeRotation(FRotator(-7,-2,0)); Torch->SetInnerConeAngle(17); Torch->SetOuterConeAngle(38);
 // Shadows and a visible beam in the fog: the torch is the main light most of the time.
 Torch->SetCastShadows(true); Torch->SetVolumetricScatteringIntensity(1.25f);
 // Film look: grain, vignette, a little fringe and bloom. The house adds more as sanity drops.
 auto& PP=Cam->PostProcessSettings;
 PP.bOverride_FilmGrainIntensity=true; PP.FilmGrainIntensity=.22f;
 PP.bOverride_VignetteIntensity=true; PP.VignetteIntensity=.55f;
 PP.bOverride_SceneFringeIntensity=true; PP.SceneFringeIntensity=.35f;
 PP.bOverride_BloomIntensity=true; PP.BloomIntensity=.7f;
 // Photographic finish for the scanned surfaces: firmer contact shadows, a touch of contrast, and higher
 // Lumen gather and reflection quality so worn wood and tile pick up the lamps.
 PP.bOverride_AmbientOcclusionIntensity=true; PP.AmbientOcclusionIntensity=.75f;
 PP.bOverride_AmbientOcclusionRadius=true; PP.AmbientOcclusionRadius=120.f;
 PP.bOverride_ColorContrast=true; PP.ColorContrast=FVector4(1.08,1.08,1.08,1);
 // Filmic split: cool, slightly desaturated shadows, warm highlights.
 PP.bOverride_ColorGainShadows=true; PP.ColorGainShadows=FVector4(.9,.96,1.1,1);
 PP.bOverride_ColorSaturationShadows=true; PP.ColorSaturationShadows=FVector4(.85,.85,.85,1);
 PP.bOverride_ColorGainHighlights=true; PP.ColorGainHighlights=FVector4(1.06,1.,.9,1);
 PP.bOverride_LumenFinalGatherQuality=true; PP.LumenFinalGatherQuality=2.f;
 PP.bOverride_LumenReflectionQuality=true; PP.LumenReflectionQuality=2.f;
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
 const auto* Set=Variants.Find(Name);
 if(Set&&Set->Num()&&Volume>0)
  UGameplayStatics::PlaySoundAtLocation(this,(*Set)[FMath::RandRange(0,Set->Num()-1)],Where,Volume,Pitch,0.f,Spatial);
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
  // HS of Death II uses only its own sounds (Tools/audio/make_sounds.py -> /Game/Audio2), never the first game's.
  // Each cue may have variants h2_<cue>_0.._5; Cue picks one at random.
  for(int32 V=0;V<6;++V){
   const FString Name=FString::Printf(TEXT("h2_%s_%d"),Key,V),Path=TEXT("/Game/Audio2/")+Name;
   if(!FPackageName::DoesPackageExist(Path))break;
   if(auto Sound=LoadObject<USoundBase>(nullptr,*(Path+TEXT(".")+Name))){
    if(!Sounds.Contains(FName(Key)))Sounds.Add(FName(Key),Sound);
    Variants.FindOrAdd(FName(Key)).Add(Sound);AllSounds.Add(Sound);
   }
  }
 }
 LoadSettings();
 // Test overrides: -Upscaler=Auto|TSR|DLSS|FSR and -FrameGen=0..3 (not saved).
 if(FString U;FParse::Value(FCommandLine::Get(),TEXT("Upscaler="),U)){
  const TCHAR* Names[]={TEXT("Auto"),TEXT("TSR"),TEXT("DLSS"),TEXT("FSR")};
  for(int32 i=0;i<4;++i)if(U.Equals(Names[i],ESearchCase::IgnoreCase))Upscaler=i;
 }
 if(int32 F=0;FParse::Value(FCommandLine::Get(),TEXT("FrameGen="),F))FrameGen=FMath::Clamp(F,0,3);
 // Uncapped, the CPU races a saturated GPU and blocks on its queue in 0.1-0.7 s stalls (Evidence/House14Q*).
 // A 120 fps limit with VSync removed every frame over 50 ms (Evidence/House14Cap1080). Packaged builds only.
 if(!GIsEditor){
  if(auto G=UGameUserSettings::GetGameUserSettings();G&&G->GetFrameRateLimit()<=0.f){
   G->SetFrameRateLimit(120.f);G->SetVSyncEnabled(true);G->ApplyNonResolutionSettings();G->SaveSettings();
  }
 }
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
 // Nanite copies of the basic shapes (Unreal/nanite_shapes.py) keep hundreds of scaled boxes out of the
 // virtual shadow map's non-Nanite marking queue. The engine shapes remain the fallback.
 auto Shape=[](const TCHAR* Name){
  UStaticMesh* M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Env/Shapes/SM_%s.SM_%s"),Name,Name));
  return M?M:LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Name,Name));
 };
 auto Cube=Shape(TEXT("Cube")),Ball=Shape(TEXT("Sphere")),Drum=Shape(TEXT("Cylinder"));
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
 auto Steel=Paint({.045,.055,.06},.35f),Wood=Surface(TEXT("PHPlanks"),{.95,.82,.7},90); // scanned worn wood (Poly Haven, CC0)
 auto Ivory=Paint({.68,.61,.42}),Rust=Paint({.33,.06,.024},.43f);
 auto Gold=Paint({.91,.47,.12},.4f,.18f),Ink=Paint({.012,.018,.026});
 auto Blue=Paint({.04,.38,.9},.4f,1.2f),Ice=Paint({.6,.95,1},.4f,4);
 auto Red=Paint({1,.048,.01},.4f,4), Coat=Paint({.065,.09,.135});
 auto Box=[&](FVector Pos,FVector Size,UMaterialInterface* Mat,UStaticMesh* Shape=nullptr,bool Solid=true,AActor* Parent=nullptr){
  auto A=Parent?Parent:GetWorld()->SpawnActor<AActor>();
  auto M=NewObject<UStaticMeshComponent>(A);
  if(Parent){M->SetupAttachment(A->GetRootComponent());Parts.Add(M);Rest.Add(Pos);} else A->SetRootComponent(M);
  if(!Solid){M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);}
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
   Detail({X,i*245.,167},{.32,.32,3.34},j==1?Rust:Steel,Drum);
   for(int k=0;k<4;++k)Detail({X,i*245.,60.+80*k},{.36,.36,.09},Gold,Drum);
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
  // The modelled handset (Tools/blender/house_detail.py) when imported; two boxes otherwise.
  if(UStaticMesh* Handset=FPackageName::DoesPackageExist(TEXT("/Game/Env/PropsPH/SM_Phone"))?LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Env/PropsPH/SM_Phone.SM_Phone")):nullptr){
   auto Held=NewObject<UStaticMeshComponent>(this);
   Held->SetupAttachment(View);Held->SetCollisionEnabled(ECollisionEnabled::NoCollision);Held->SetCastShadow(false);
   Held->SetStaticMesh(Handset);Held->SetRelativeLocation({30,14,-17});Held->SetRelativeRotation(FRotator(-20,-12,8));
   const auto& HeldSlots=Handset->GetStaticMaterials();
   for(int32 i=0;i<HeldSlots.Num();++i){
    const FString Slot=HeldSlots[i].MaterialSlotName.ToString();
    if(Slot.StartsWith(TEXT("Screen")))Held->SetMaterial(i,Paint({.012f,.014f,.02f},.05f));
    if(Slot.StartsWith(TEXT("Body")))HandBody=i;
   }
   // Body finishes for the phones (House.cpp, Phones): graphite, slate blue, cream, oxblood.
   PhoneBodies={Paint({.03f,.03f,.032f},.35f),Paint({.05f,.07f,.1f},.3f),Paint({.55f,.5f,.42f},.45f),Paint({.22f,.035f,.03f},.4f)};
   Held->RegisterComponent();Handheld=Held;
  }else{
   Hold({30,13,-15},{.012,.075,.15},Ink);
   Hold({29.3,13,-15},{.004,.066,.13},Paint({.055,.11,.14},.65f,.045f));
  }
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
 // A tall faceless figure with two red eyes. Used for the shop pursuer and the apparition at home.
 UStaticMesh* Wraith=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Env/Figures/SM_Wraith.SM_Wraith"));
 // Grey-black, slightly wet skin that catches the torch.
 UMaterialInterface* Gaunt=Paint({.045,.042,.04},.32f);
 auto Figure=[&](FVector Where){
  auto F=GetWorld()->SpawnActor<AActor>();
  auto Root=NewObject<USceneComponent>(F);
  F->SetRootComponent(Root);
  Root->RegisterComponent();
  auto Limb=[&](FVector Pos,FVector Size,UMaterialInterface* Mat,UStaticMesh* Shape){
   auto M=NewObject<UStaticMeshComponent>(F);
   M->SetupAttachment(Root);
   M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   M->SetCastShadow(false);
   M->SetStaticMesh(Shape);M->SetMaterial(0,Mat);
   M->SetRelativeLocation(Pos);M->SetRelativeScale3D(Size);M->RegisterComponent();
  };
  // The Blender-modelled figure (Tools/blender/wraith.py), or the primitive stand-in if it is missing.
  if(Wraith){
   auto M=NewObject<UStaticMeshComponent>(F);
   M->SetupAttachment(Root);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);
   M->SetStaticMesh(Wraith);
   const auto& Slots=Wraith->GetStaticMaterials();
   for(int32 i=0;i<Slots.Num();++i)M->SetMaterial(i,Slots[i].MaterialSlotName.ToString().StartsWith(TEXT("Eye"))?Red:Gaunt);
   M->RegisterComponent();
  }else{
   Limb({0,0,105},{.42,.42,2.1},Ink,Drum);
   Limb({0,0,222},{.34,.3,.42},Ink,Ball);
   for(int s:{-1,1}){
    Limb({0,s*30.,120},{.12,.12,1.5},Ink,Drum);
    Limb({18,s*7.,226},{.05,.05,.05},Red,Ball);
   }
  }
  F->SetActorLocation(Where);
  F->SetActorHiddenInGame(true);
  return F;
 };
 // The presence that follows the player through the machine room. Hidden until the escape.
 Stalker=Figure({420,0,0});
 // The figure used by every jump scare. Parked out of the world until it is needed.
 Lunger=Figure({0,0,-5000});
 // The thing that walks the library once the lights are down.
 Hunter=Figure({600,12300,-5000});

 auto Lamp=[&](FVector Pos,FLinearColor Color,float Intensity,float Radius){
  auto A=GetWorld()->SpawnActor<AActor>();
  auto L=NewObject<UPointLightComponent>(A); A->SetRootComponent(L);
  L->SetWorldLocation(Pos);L->SetLightColor(Color);L->SetIntensity(Intensity);L->SetAttenuationRadius(Radius);
 L->SetCastShadows(true);L->SetVolumetricScatteringIntensity(.6f);
  L->ContactShadowLength=.04f; // small things sit on their tables
  L->RegisterComponent();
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
 auto Plaster=Surface(TEXT("PHPlaster"),{.86,.84,.8},260),Carpet=Surface(TEXT("PHCarpet"),{1,1,1},200),Tile=Surface(TEXT("PHWallTile"),{1,1,1},150);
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
 auto Slate=Paint({.035,.04,.05},.6f),Fabric=Surface(TEXT("PHFabric"),{.55,.6,.75},70),Linen=Surface(TEXT("PHFabric"),{1.3,1.27,1.2},70),DarkWood=Surface(TEXT("PHPlanks"),{.42,.34,.3},90);
 // Stained enamel for the bath, basin and mugs: scanned plaster grime under a glossy white.
 auto Enamel=Surface(TEXT("PHPlaster"),{1.15,1.12,1.05},110,.35f);
 auto Finish=[&](const FString& Slot)->UMaterialInterface*{
  if(Slot.StartsWith(TEXT("DarkWood")))return DarkWood; if(Slot.StartsWith(TEXT("Wood")))return Wood;
  if(Slot.StartsWith(TEXT("Fabric")))return Fabric; if(Slot.StartsWith(TEXT("Linen")))return Linen;
  if(Slot.StartsWith(TEXT("Metal")))return Steel; if(Slot.StartsWith(TEXT("Glass")))return Ink;
  if(Slot.StartsWith(TEXT("Screen")))return Screen; if(Slot.StartsWith(TEXT("Ceramic")))return Enamel;
  if(Slot.StartsWith(TEXT("Door")))return Rust; if(Slot.StartsWith(TEXT("Lamp")))return Gold;
  if(Slot.StartsWith(TEXT("Roof")))return Slate; if(Slot.StartsWith(TEXT("Wall")))return Brick;
  return Plaster;
 };
 auto Prop=[&](const TCHAR* Name,FVector Pos,float Yaw,FVector Scale=FVector(1),bool Solid=true,const TMap<FString,UMaterialInterface*>& Over={})->AActor*{
  // Photographed Poly Haven furniture (Unreal/import_polyhaven.py) replaces the modelled prop of the same name
  // and keeps its own scanned materials; Over still applies by slot name.
  const FString PH=FString::Printf(TEXT("/Game/Env/PropsPH/%s"),Name);
  UStaticMesh* Mesh=FPackageName::DoesPackageExist(PH)?LoadObject<UStaticMesh>(nullptr,*(PH+TEXT(".")+Name)):nullptr;
  const bool Scanned=Mesh!=nullptr;
  if(!Mesh)Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Env/Props/%s.%s"),Name,Name));
  if(!Mesh){UE_LOG(LogTemp,Warning,TEXT("HSII: prop %s missing"),Name);return nullptr;}
  auto A=GetWorld()->SpawnActor<AActor>();
  auto M=NewObject<UStaticMeshComponent>(A);A->SetRootComponent(M);
  M->SetStaticMesh(Mesh);M->SetReceivesDecals(false);
  const auto& Slots=Mesh->GetStaticMaterials();
  for(int32 i=0;i<Slots.Num();++i){
   // Nanite cannot draw glass or other blended materials: such a mesh renders through the regular path.
   if(Slots[i].MaterialInterface&&IsTranslucentBlendMode(Slots[i].MaterialInterface->GetBlendMode()))M->bDisallowNanite=true;
   const FString Slot=Slots[i].MaterialSlotName.ToString();
   UMaterialInterface* Mat=nullptr;
   for(const auto& O:Over)if(Slot.StartsWith(O.Key))Mat=O.Value;
   if(Mat||!Scanned)M->SetMaterial(i,Mat?Mat:Finish(Slot));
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
 KitchenChair=Prop(TEXT("SM_Chair"),{1030,5720,0},0);
 if(!KitchenChair)KitchenChair=Box({1030,5720,25},{.45,.45,.5},Wood);
 // Living room
 if(!Prop(TEXT("SM_Sofa"),{900,6540,0},-90))Box({900,6510,35},{2.2,.8,.7},Purple);
 if(!Prop(TEXT("SM_TV"),{630,6350,0},0)){Box({640,6350,40},{.4,1.6,.8},Wood);Detail({660,6350,110},{.04,1.1,.62},Screen);}
 for(const FVector& At:{FVector(800,6000,310),FVector(-100,6000,310),FVector(950,5650,310)})Prop(TEXT("SM_Pendant"),At,0,FVector(1),false);
 Box({900,6350,20},{1,.6,.4},Wood);
 HallLight=Lamp({800,6000,280},FLinearColor(1,.78,.5),900,700);
 Lamp({-100,6000,280},FLinearColor(1,.7,.45),500,600);
 Lamp({950,5650,280},FLinearColor(.8,.95,1),700,550);
 TvLight=Lamp({700,6350,110},FLinearColor(.4,.6,1),0,500);
 Apparition=Figure({1300,6055,0});
 Apparition->SetActorRotation(FRotator(0,180,0)); // faces back down the hall, toward the bedroom
 // Something standing in the far corner of the living room, facing the wall.
 Glimpse=Figure({680,6520,0});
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
 // The second Poly Haven set (Unreal/import_polyhaven.py) dresses the house as lived in; without it the modelled props stay.
 const bool Lived=FPackageName::DoesPackageExist(TEXT("/Game/Env/PropsPH/SM_CRT"));
 // Photographed 2K surfaces (Poly Haven, CC0): warm taupe paint downstairs, faded beige upstairs.
 // Old wallpaper on every wall above ground (Poly Haven decrepit_wallpaper, CC0): warm downstairs, colder upstairs.
 // Both are re-tinted as the house rots (ApplyRot).
 const FLinearColor PaperGTint(1.05f,.95f,.82f),PaperUTint(.82f,.86f,.84f);
 auto PaperG=Surface(TEXT("PHWallpaper"),PaperGTint,190),PaperU=Surface(TEXT("PHWallpaper"),PaperUTint,170);
 RotWalls.Reset();RotWallTint.Reset();RotDecals.Reset();RotDecalOpacity.Reset();RotStart.Reset();RotApplied=-1;
 for(auto [Mat,Tint]:{TPair<UMaterialInstanceDynamic*,FLinearColor>{PaperG,PaperGTint},{PaperU,PaperUTint}})if(Mat){RotWalls.Add(Mat);RotWallTint.Add(Tint);}
 auto Parquet=Surface(TEXT("PHParquet"),{.8,.72,.66},180),Laminate=Surface(TEXT("PHLaminate"),{.85,.8,.74},200);
 auto WhiteTile=Surface(TEXT("PHWhiteTile"),{.92,.92,.9},120,.6f),KitchenTile=Surface(TEXT("PHKitchenTile"),{.9,.88,.84},150);
 auto RugRed=Surface(TEXT("PHCarpet"),{.75,.25,.2},120),RugBlue=Surface(TEXT("PHCarpet"),{.3,.36,.55},120);
 auto HPlaster=Surface(TEXT("PHPlaster"),{.88,.87,.84},260),Boards=Surface(TEXT("PHFloor"),{1,1,1},220);
 auto Rug=Surface(TEXT("PHCarpet"),{1,1,1},200),HTiles=Surface(TEXT("PHTile"),{1,1,1},170);
 auto Cellar=Surface(TEXT("PHConcrete"),{.85,.85,.85},300),CellarWall=Surface(TEXT("PHCellarWall"),{.8,.8,.78},260);
 // A wall from (X0,Y0) to (X1,Y1) in local coordinates, 20 thick, H tall from Z.
 struct FWallRun{FVector A,B;};
 TArray<FWallRun> Runs;
 auto Seg=[&](double X0,double Y0,double X1,double Y1,double Z,UMaterialInterface* M,double H=320.){
  Runs.Add({V(X0,Y0,Z),V(X1,Y1,Z+H)});
  const double LX=FMath::Abs(X1-X0),LY=FMath::Abs(Y1-Y0);
  if(LX<1&&LY<1)return;
  if(H==320 && Z>=0){
   for(double Side:{-11.,11.}){
    const bool AlongX=LX>LY;
    const FVector At=V((X0+X1)/2+(AlongX?0:Side),(Y0+Y1)/2+(AlongX?Side:0),Z);
    if(auto* Trim=Prop(TEXT("SM_Skirting"),At,AlongX?90:0,{1,FMath::Max(LX,LY)/100,1},false))HouseActors.Add(Trim);
   }
  }
  // Coved plaster cornice where every wall above ground meets its ceiling (full walls and the lintels over doorways).
  if((H==320||H==105)&&Z>=0)
   if(auto* Crown=Prop(TEXT("SM_Cornice"),V((X0+X1)/2,(Y0+Y1)/2,Z+H),LX>LY?90:0,{1,FMath::Max(LX,LY)/100,1},false))HouseActors.Add(Crown);
  // A moulded dado rail at 92 cm on every full wall above ground (it stops at the doorways, as rails do).
  if(H==320&&Z>=0)
   if(auto* Rail=Prop(TEXT("SM_DadoRail"),V((X0+X1)/2,(Y0+Y1)/2,Z+92),LX>LY?90:0,{1,FMath::Max(LX,LY)/100,1},false)){
    Rail->FindComponentByClass<UStaticMeshComponent>()->SetCastShadow(true);HouseActors.Add(Rail);
   }
  HouseActors.Add(Box(V((X0+X1)/2,(Y0+Y1)/2,Z+H/2),{FMath::Max(LX,20.)/100,FMath::Max(LY,20.)/100,H/100},M));
 };
 // Moulded architraves, linings, plinth and corner blocks round a doorway (Tools/blender/house_detail.py).
 bool Cased=false;
 auto Casing=[&](FVector At,float Yaw,double Z){
  if(Z<0)return;
  if(AActor* A=Prop(TEXT("SM_DoorCasing"),At,Yaw,FVector(1),false)){
   A->FindComponentByClass<UStaticMeshComponent>()->SetCastShadow(true);HouseActors.Add(A);Cased=true;
  }
 };
 // Walls along x (at local y) and along y (at local x) with 100 cm doorways, lintel above 215 cm.
 auto WallX=[&](double Y,double X0,double X1,double Z,UMaterialInterface* M,TArray<double> Doors){
  double At=X0;for(double D:Doors){Seg(At,Y,D-50,Y,Z,M);Seg(D-50,Y,D+50,Y,Z+215,M,105);Casing(V(D,Y,Z),90,Z);At=D+50;}Seg(At,Y,X1,Y,Z,M);
 };
 auto WallY=[&](double X,double Y0,double Y1,double Z,UMaterialInterface* M,TArray<double> Doors){
  double At=Y0;for(double D:Doors){Seg(X,At,X,D-50,Z,M);Seg(X,D-50,X,D+50,Z+215,M,105);Casing(V(X,D,Z),0,Z);At=D+50;}Seg(X,At,X,Y1,Z,M);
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
 Slab(-850,-300,100,600,.6,.6,KitchenTile); // kitchen tiles
 Slab(-300,850,100,600,.6,.6,Parquet); // dining and living room parquet
 for(double Top:{330.,340.}){
  UMaterialInterface* M=Top<335?static_cast<UMaterialInterface*>(HPlaster):Boards;
  Slab(-850,290,-600,600,Top,10,M);Slab(290,850,-100,600,Top,10,M);Slab(290,850,-600,-300,Top,10,M);
 }
 Slab(-850,850,-600,600,680,20,HPlaster);
 // Painted ceilings: a flat-colour skin under each (the triplanar scan's normal reads upward on a downward face, so
 // the plaster stayed black however it was lit).
 {
  UMaterialInterface* Ceiling=Paint({.8f,.78f,.73f},.85f);
  Slab(-850,290,-600,600,320,.5,Ceiling);Slab(290,850,-100,600,320,.5,Ceiling);Slab(290,850,-600,-300,320,.5,Ceiling);
  Slab(-850,850,-600,600,660,.5,Ceiling);
 }
 Slab(200,850,100,600,340.6,.6,Rug);Slab(-300,200,100,600,340.6,.6,Rug);Slab(-850,-300,100,600,340.6,.6,KitchenTile);
 Slab(-850,0,-600,-100,340.6,.6,Laminate); // office
 // Tiled to shoulder height in the bathroom (lower under its window), a splashback over the kitchen counter.
 auto Tiles=[&](double X0,double Y0,double X1,double Y1,double Z,double H){
  HouseActors.Add(Box(V((X0+X1)/2,(Y0+Y1)/2,Z+H/2),{FMath::Max(FMath::Abs(X1-X0),1.)/100,FMath::Max(FMath::Abs(Y1-Y0),1.)/100,H/100},WhiteTile,nullptr,false));
 };
 Tiles(-840,110,-839,590,340,150);Tiles(-840,589,-660,590,340,150);Tiles(-490,589,-310,590,340,150);Tiles(-660,589,-490,590,340,36);
 Tiles(-311,110,-310,590,340,150);Tiles(-840,111,-625,110,340,150);Tiles(-525,111,-310,110,340,150);
 Tiles(-840,589,-310,590,90,60);
 // Ground floor walls.
 WallX(-600,-850,850,0,PaperG,{});WallX(600,-850,850,0,PaperG,{});WallY(-850,-600,600,0,PaperG,{});WallY(850,-600,600,0,PaperG,{});
 WallX(100,-850,850,0,PaperG,{-575,-50,525});WallX(-100,-850,0,0,PaperG,{-625,-200});
 WallY(-300,100,600,0,PaperG,{});WallY(200,100,600,0,PaperG,{});WallY(-400,-600,-100,0,PaperG,{});WallY(0,-600,-100,0,PaperG,{});
 // Upper floor walls.
 WallX(-600,-850,850,340,PaperU,{});WallX(600,-850,850,340,PaperU,{});WallY(-850,-600,600,340,PaperU,{});WallY(850,-600,600,340,PaperU,{});
 WallX(100,-850,850,340,PaperU,{-575,-50,525});WallX(-100,-850,0,340,PaperU,{-400});
 WallY(-300,100,600,340,PaperU,{});WallY(200,100,600,340,PaperU,{});WallY(0,-600,-100,340,PaperU,{});
 WallX(-300,290,850,340,PaperU,{});WallY(290,-600,-300,340,PaperU,{-450});
 // The cellar service lines pass above head height, clear of the stair opening.
 auto PipeFinish=Paint({.27f,.105f,.052f},.55f);
 auto JointFinish=Paint({.32f,.34f,.31f},.42f);
 auto Pipe=[&](double X,double Y,double Z,double Radius,double Length,bool Across){
  auto* A=Box(V(X,Y,Z),{Radius*.02,Radius*.02,Length*.01},Across?PipeFinish:JointFinish,Drum,false);
  if(Across)A->SetActorRotation(FRotator(90,0,0));
  HouseActors.Add(A);
 };
 for(double Y:{-58.,-88.}){
  Pipe(0,Y,-66,9,1678,true);
  for(double X:{-800.,-500.,-200.,100.,400.,700.}){
   Pipe(X,Y,-49,3,43,false);
   HouseActors.Add(Box(V(X,Y,-66),{.055,.22,.22},JointFinish,nullptr,false));
  }
 }
 for(double X:{-300.,300.}){
  Pipe(X+26,0,-181,8,314,false);
  for(double Z:{-280.,-176.,-72.})Pipe(X+26,0,Z,10,7,false);
 }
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
 auto Room=[&](const TCHAR* Name,FBox B,FVector LampAt,FVector Switch,bool Pendant=true,FBox B2=FBox(ForceInit)){
  FHouseRoom R;R.Name=Name;R.Box=B;R.Box2=B2;R.Switch=Switch;
  R.Lamp=Lamp(LampAt,FLinearColor(1,.72,.42),2200,950);R.Lamp->SetVisibility(false);
  if(Pendant&&!Put(TEXT("SM_CeilingRose"),LampAt+FVector(0,0,19.5),0,FVector(1),false)){
   HouseActors.Add(Box(LampAt+FVector(0,0,19),{.48,.48,.022},Ivory,Drum,false));
   HouseActors.Add(Box(LampAt+FVector(0,0,17),{.32,.32,.022},HPlaster,Drum,false));
  }
  if(Pendant)Put(TEXT("SM_Pendant"),LampAt+FVector(0,0,20),0,FVector(1),false);
  Rooms.Add(R);
 };
 auto RB=[&](double X0,double X1,double Y0,double Y1,double Z0,double Z1){return FBox(V(X0,Y0,Z0),V(X1,Y1,Z1));};
 const double G0=-20,G1=330,U0=330,U1=690,B0=-360,B1=-20;
 Room(TEXT("hallway"),RB(-850,850,-100,100,G0,G1),V(300,0,300),V(780,88,130));
 Room(TEXT("kitchen"),RB(-850,-300,100,600,G0,G1),V(-575,350,300),V(-505,112,130));
 Room(TEXT("dining room"),RB(-300,200,100,600,G0,G1),V(-50,350,300),V(20,112,130));
 Room(TEXT("living room"),RB(200,850,100,600,G0,G1),V(525,350,300),V(595,112,130));
 Room(TEXT("laundry room"),RB(-850,-400,-600,-100,G0,G1),V(-625,-350,300),V(-555,-112,130));
 Room(TEXT("study"),RB(-400,0,-600,-100,G0,G1),V(-200,-350,300),V(-130,-112,130));
 Room(TEXT("stairwell"),RB(0,850,-600,-100,G0,G1),V(450,-350,300),V(12,-150,130));
 Room(TEXT("upstairs hall"),RB(-850,850,-100,100,U0,U1),V(150,0,640),V(250,88,470),true,RB(0,290,-600,-100,U0,U1));
 Room(TEXT("bathroom"),RB(-850,-300,100,600,U0,U1),V(-575,350,640),V(-505,112,470));
 Room(TEXT("child's room"),RB(-300,200,100,600,U0,U1),V(-50,350,640),V(20,112,470));
 Room(TEXT("bedroom"),RB(200,850,100,600,U0,U1),V(525,350,640),V(595,112,470));
 Room(TEXT("office"),RB(-850,0,-600,-100,U0,U1),V(-425,-350,640),V(-330,-112,470));
 Room(TEXT("storage room"),RB(290,850,-600,-300,U0,U1),V(570,-450,640),V(302,-380,470));
 Room(TEXT("basement"),RB(-850,850,-600,600,B0,B1),V(0,0,-60),V(700,-588,-210),false);
 Rooms.Last().Lamp->SetAttenuationRadius(1600);Rooms.Last().Lamp->SetIntensity(7000);Rooms.Last().Lamp->SetLightColor(FLinearColor(.85,.9,1));
 for(const auto& R:Rooms){
  const bool EndWall=R.Switch.X==12||R.Switch.X==302;
  HouseActors.Add(Box(R.Switch,EndWall?FVector(.028,.12,.17):FVector(.12,.028,.17),Ivory,nullptr,false));
  HouseActors.Add(Box(R.Switch,{.055,.055,.08},Coat,nullptr,false));
 }
 // Grime (Unreal/import_grime.py): procedural decals projected a few centimetres deep onto the surface facing Normal.
 // W and H are the decal's width and height on that surface; textures are authored upright on walls.
 UMaterialInterface* GrimeMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Env/Decals/M_Grime.M_Grime"));
 auto Grime=[&](const TCHAR* Tex,FVector At,FVector Normal,double W,double H,float Opacity,FLinearColor Tint=FLinearColor::White){
  if(!GrimeMat)return;
  UTexture* T=LoadObject<UTexture>(nullptr,*FString::Printf(TEXT("/Game/Env/Decals/%s.%s"),Tex,Tex));
  if(!T)return;
  auto Holder=GetWorld()->SpawnActor<AActor>();
  auto D=NewObject<UDecalComponent>(Holder);Holder->SetRootComponent(D);
  auto M=UMaterialInstanceDynamic::Create(GrimeMat,D);
  M->SetTextureParameterValue(TEXT("Grime"),T);M->SetVectorParameterValue(TEXT("Tint"),Tint);
  // The masks are painted faint so one texture serves light and heavy marks; the strength per kind is set here.
  const float Strength=FCString::Strcmp(Tex,TEXT("T_GrimeSmudge"))==0?3.f:FCString::Strcmp(Tex,TEXT("T_GrimeStain"))==0?1.7f:1.6f;
  M->SetScalarParameterValue(TEXT("Opacity"),Opacity*Strength);
  RotDecals.Add(M);RotDecalOpacity.Add(Opacity*Strength);RotStart.Add(-1.f);
  D->SetDecalMaterial(M);D->DecalSize=FVector(6,W/2,H/2);D->SetFadeScreenSize(0.f);
  D->SetWorldLocationAndRotation(At,(-Normal).Rotation());D->RegisterComponent();
  HouseActors.Add(Holder);
 };
 // Clip finish sheets to actual wall runs so opposite sides can age independently.
 check(Rooms.Num()==UE_ARRAY_COUNT(RoomFinishes));
 for(int32 I=0;I<Rooms.Num();++I){
  const auto& F=RoomFinishes[I];
  Rooms[I].Lamp->SetLightColor(F.Bulb);
  auto* RoomSkin=Surface(F.Surface,F.Fresh,F.Scale);
  RotWalls.Add(RoomSkin);RotWallTint.Add(F.Fresh);
  auto Dress=[&](const FBox& Bounds){
   if(!Bounds.IsValid)return;
   for(const auto& Run:Runs){
    const int32 Axis=Run.A.X==Run.B.X?0:1,Along=1-Axis;
    const double Wall=Run.A[Axis];
    if(Wall!=Bounds.Min[Axis]&&Wall!=Bounds.Max[Axis])continue;
    const double Lo=FMath::Max(Run.A[Along],Bounds.Min[Along]);
    const double Hi=FMath::Min(Run.B[Along],Bounds.Max[Along]);
    if(Hi<=Lo||
       (Run.A.Z+Run.B.Z)*.5<=Bounds.Min.Z)continue;
    if((Run.A.Z+Run.B.Z)*.5>=Bounds.Max.Z)continue;
    FVector Center=(Run.A+Run.B)*.5,Size(.24,.24,Run.B.Z-Run.A.Z);
    Center[Axis]+=Wall==Bounds.Min[Axis]?10.16:-10.16;
    Center[Along]=(Lo+Hi)*.5;Size[Along]=Hi-Lo;
    // Keep the original bath tiles and kitchen backsplash exposed.
    if(I==8||(I==1&&Axis==1&&Wall==Bounds.Max.Y)){
     const double Bottom=FMath::Max(Run.A.Z,I==8?490.:150.);
     Center.Z=(Bottom+Run.B.Z)*.5;Size.Z=Run.B.Z-Bottom;
    }
    if(Size.Z>0)HouseActors.Add(Box(Center,Size/100.,RoomSkin,nullptr,false));
   }
  };
  Dress(Rooms[I].Box);Dress(Rooms[I].Box2);
  for(int32 J=0;J<3;++J){
   const FVector At=F.Origin+F.Step*J;
   const int32 Before=RotDecals.Num();
   Grime(F.Mask,V(At.X,At.Y,At.Z),F.Normal,F.Width,F.Height,.74f,F.Old*.46f);
   if(RotDecals.Num()>Before)RotStart.Last()=F.Onset+J*.19f;
  }
 }
 // Years of hands around every light switch.
 for(const auto& R:Rooms){
  const double LY=R.Switch.Y-HouseY;
  const bool EndWall=R.Switch.X==12||R.Switch.X==302;
  const FVector N=EndWall?FVector(1,0,0):FVector(0,(FMath::Abs(LY)>100&&FMath::Abs(LY)<300)?FMath::Sign(LY):-FMath::Sign(LY),0);
  Grime(TEXT("T_GrimeSmudge"),R.Switch-N*2,N,55,60,1.f);
 }
 // Damp: rings on the ceilings under the bathroom and in the box room and kitchen, runs from the cold corners.
 const FVector Down(0,0,-1);
 Grime(TEXT("T_GrimeStain"),V(-690,470,660),Down,150,150,.9f);
 Grime(TEXT("T_GrimeStain"),V(-760,180,320),Down,110,110,.7f);
 Grime(TEXT("T_GrimeStain"),V(720,-520,660),Down,130,130,.85f);
 Grime(TEXT("T_GrimeStain"),V(110,520,660),Down,90,90,.6f);
 Grime(TEXT("T_GrimeStreak"),V(-840,-545,270),{1,0,0},80,100,.8f);
 Grime(TEXT("T_GrimeStreak"),V(840,-545,610),{-1,0,0},80,100,.8f);
 Grime(TEXT("T_GrimeStreak"),V(-840,545,610),{1,0,0},90,110,.9f);
 Grime(TEXT("T_GrimeStain"),V(-770,590,560),{0,-1,0},100,100,.6f);
 // Scuffed skirting where people come and go: the hall by the front door and the foot of the stairs.
 for(double Side:{-1.,1.})Grime(TEXT("T_GrimeDirt"),V(660,Side*90,30),{0,-Side,0},260,60,.7f);
 Grime(TEXT("T_GrimeDirt"),V(-240,90,370),{0,-1,0},300,60,.55f);
 // The basement: damp rising up every wall, and stains spreading from the joists.
 for(double X:{-600.,-150.,350.,700.})for(double Side:{-1.,1.})
  Grime(TEXT("T_GrimeDirt"),V(X+Side*40,Side*590,-260),{0,-Side,0},380,160,.85f,FLinearColor(.8f,.85f,.75f));
 for(double Y:{-300.,250.})for(double Side:{-1.,1.})Grime(TEXT("T_GrimeDirt"),V(Side*840,Y,-260),{-Side,0,0},380,160,.85f,FLinearColor(.8f,.85f,.75f));
 Grime(TEXT("T_GrimeStain"),V(-400,590,-130),{0,-1,0},160,160,.9f);Grime(TEXT("T_GrimeStain"),V(450,-590,-110),{0,1,0},140,140,.8f);
 Grime(TEXT("T_GrimeStreak"),V(-840,-200,-80),{1,0,0},140,120,.9f);Grime(TEXT("T_GrimeStreak"),V(840,400,-80),{-1,0,0},140,120,.9f);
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
  if(!Cased){Trim(-53,107.5,.08,2.15);Trim(53,107.5,.08,2.15);Trim(0,219,1.14,.08);}
 }
 // A half-cleared breakfast table and a pile of worn hardbacks.
 for(double X:{-595.,-547.}){
  HouseActors.Add(Box(V(X,322,76.5),{.23,.23,.012},Ivory,Drum,false));
  HouseActors.Add(Box(V(X,322,82),{.092,.092,.105},HPlaster,Drum,false));
  HouseActors.Add(Box(V(X,322,87.3),{.078,.078,.003},Ink,Drum,false));
 }
 // Cloth hardbacks in old binding colours: oxblood, bottle green, navy, faded tan.
 auto PagesAged=Paint({.4f,.34f,.24f},.9f);
 static const FLinearColor Bindings[]={{.2f,.035f,.03f},{.04f,.11f,.06f},{.035f,.05f,.12f},{.32f,.22f,.12f}};
 for(int k=0;k<4;++k){
  AActor* Book=Prop(TEXT("SM_Hardback"),V(-64+k*1.4,344,75.9+k*3.6),k*7-12+180,FVector(1),false,{{TEXT("Cover"),Paint(Bindings[k],.8f)},{TEXT("Pages"),PagesAged}});
  if(Book)Book->FindComponentByClass<UStaticMeshComponent>()->SetCastShadow(true);
  else{Book=Box(V(-64+k*1.4,344,77.5+k*3.6),{.25,.17,.035},k%2?Rust:Coat,nullptr,false);Book->SetActorRotation(FRotator(0,k*7-12,0));}
  HouseActors.Add(Book);
 }
 for(int k=0;k<3;++k){
  auto* Page=Box(V(-18+k*2,360,76+k*.18),{.21,.295,.0015},Ivory,nullptr,false);
  Page->SetActorRotation(FRotator(0,k*11,0));HouseActors.Add(Page);
 }
 Put(TEXT("SM_Door"),V(838,0,0),180);
 // Windows onto the night street: the sash frame stands proud of the wall face, the pane shows the street.
 // Dark night glass: the street is unlit, so the panes show reflections and the moon's cold light, not a picture.
 UMaterialInterface* NightPane=Paint({.012f,.015f,.024f},.04f,.15f);
 auto Window=[&](double X,double Y,double Z,float Yaw,bool Radiator=false){
  const FVector In=FRotator(0,Yaw,0).Vector();
  if(AActor* A=Prop(TEXT("SM_Window"),V(X,Y,Z)+In*6,Yaw,{1,1.35f,.85f},true,{{TEXT("Glass"),NightPane}}))HouseActors.Add(A);
  // A column radiator under the sill, on its pipe.
  if(Radiator)
   if(AActor* Rad=Put(TEXT("SM_Radiator"),V(X,Y,Z-38)+In*9,Yaw,FVector(1),false))Rad->FindComponentByClass<UStaticMeshComponent>()->SetCastShadow(true);
  // Condensation has run from the sill for years.
  Grime(TEXT("T_GrimeStreak"),V(X,Y,Z)+FVector(0,0,48),In,130,62,.75f);
  // Heavy drapes on a pole, stopping just under the sill.
  if(AActor* C=Put(TEXT("SM_Curtains"),V(X,Y,Z)+In*6,Yaw,FVector(1),false))
   if(auto* CM=C->FindComponentByClass<UStaticMeshComponent>())CM->SetCastShadow(true); // folds shade the moonlight
  // Moonlight: a cold, dim spot just inside the glass, angled down into the room so the haze shows its beam.
  auto Holder=GetWorld()->SpawnActor<AActor>();
  auto Moon=NewObject<USpotLightComponent>(Holder);Holder->SetRootComponent(Moon);
  Moon->SetWorldLocationAndRotation(V(X,Y,Z)+In*25+FVector(0,0,185),FRotator(-38,Yaw,0));
  Moon->SetLightColor(FLinearColor(.5f,.62f,1.f));Moon->SetIntensity(380);Moon->SetAttenuationRadius(900);
  Moon->SetInnerConeAngle(18);Moon->SetOuterConeAngle(44);Moon->SetSourceRadius(40);
  Moon->SetCastShadows(true);Moon->SetVolumetricScatteringIntensity(3.f);Moon->RegisterComponent();
  HouseActors.Add(Holder);
 };
 // Radiators where nothing stands under the sill (the living-room lamp table, the bath and the office desk do).
 Window(700,590,38,-90);Window(-80,-590,38,90,true);Window(700,590,378,-90,true);Window(-575,590,378,-90);Window(-425,-590,378,90);Window(-840,350,38,0,true);
 // Furniture, ground floor.
 if(FPackageName::DoesPackageExist(TEXT("/Game/Env/Props/SM_ValveRadio")))
  Put(TEXT("SM_ValveRadio"),V(-575,556,90),-90,FVector(1),false);
 Put(TEXT("SM_Kitchen"),V(-575,561,0),-90);Put(TEXT("SM_Fridge"),V(-345,560,0),-90);
 Put(TEXT("SM_Table"),V(-575,320,0),0);Put(TEXT("SM_Chair"),V(-660,320,0),0);Put(TEXT("SM_Chair"),V(-490,320,0),180);
 Put(TEXT("SM_Table"),V(-50,350,0),90);Put(TEXT("SM_Chair"),V(-50,265,0),90);Put(TEXT("SM_Chair"),V(-50,435,0),-90);
 // Framed pictures that can come off the wall (director event 12). Each faces into the room (-y).
 auto Gilt=Paint({.16f,.1f,.04f},.38f);
 auto Frame=[&](FVector At,FVector Size,UMaterialInterface* Mat,double FloorZ){
  AActor* A=Box(At,Size,Mat,nullptr,false);
  // Dark moulding behind the print, carried with it when it falls.
  Box(At+FVector(0,2.5,0),Size+FVector(.12,.03,.12),Gilt,nullptr,false)->AttachToActor(A,FAttachmentTransformRules::KeepWorldTransform);
  HouseActors.Add(A);Frames.Add(A);FrameRest.Add(A->GetActorTransform());FrameFall.Add(-1);FrameFloor.Add(FloorZ);
 };
 // Original oil paintings (Tools/textures/paintings.py); the old story art only if they are missing.
 auto Painting=[&](const TCHAR* N,UTexture2D* Else){UTexture2D* T=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Env/Paintings/%s.%s"),N,N));return T?T:Else;};
 Frame(V(-50,588,170),{.9,.02,.68},Picture(Painting(TEXT("T_Painting_Dusk"),HomeArt),.035f),0);
 Put(TEXT("SM_Sofa"),V(525,540,0),-90);
 if(Lived){
  Put(TEXT("SM_TVConsole"),V(815,330,0),180);Put(TEXT("SM_CRT"),V(812,330,80),180);
  Put(TEXT("SM_CoffeeTable"),V(525,330,0),90);
  HouseActors.Add(Box(V(525,330,1.2),{2.6,1.8,.012},RugRed,nullptr,false));
 }else{Put(TEXT("SM_TV"),V(820,330,0),180);Put(TEXT("SM_Table"),V(525,330,0),0,{.7f,.6f,.55f});}
 Put(TEXT("SM_Landline"),V(650,80,0),-90);
 // Photographed decor (only when imported; Put skips a missing prop).
 if(FPackageName::DoesPackageExist(TEXT("/Game/Env/PropsPH/SM_GrandfatherClock"))){
  Put(TEXT("SM_GrandfatherClock"),V(245,572,0),-90);
  Put(TEXT("SM_SideTable"),V(680,560,0),-90);
  Put(TEXT("SM_WallClock"),V(-450,592,200),-90,FVector(1),false);
  Put(TEXT("SM_RockingChair"),V(-560,-390,0),40);
  Put(TEXT("SM_Nightstand"),V(790,488,340),180);
  Put(TEXT("SM_Nightstand"),V(-245,385,340),0);
  Put(TEXT("SM_Cabinet"),V(-650,-572,340),90);
  if(!Lived)for(const FVector& At:{V(680,560,55),V(790,488,402),V(-245,385,402)})Put(TEXT("SM_OilLamp"),At,0,FVector(1),false);
 }
 Frame(V(-300,88,170),{.8,.02,.6},Picture(Painting(TEXT("T_Painting_Lighthouse"),FlatArt),.035f),0);
 Frame(V(-230,88,510),{.6,.02,.45},Picture(Painting(TEXT("T_Painting_Path"),KitchenArt),.035f),340);
 // A lived-in house (second Poly Haven set): lamps on the rooms' switches, and the clutter of people living here.
 if(Lived){
  // A lamp lit with room Room: a warm, shadowed pool around it, and a shade that glows while it is on.
  auto TableLamp=[&](int32 Room,FVector At,const TCHAR* LampMesh=TEXT("SM_TableLamp"),FVector Bulb=FVector(0,0,46),float Yaw=0){
   // Only the modelled table lamp has a "Shade" slot; desk lamps light without one.
   const bool HasShade=FCString::Strcmp(LampMesh,TEXT("SM_TableLamp"))==0;
   UMaterialInstanceDynamic* Shade=HasShade?Paint({.85f,.72f,.52f},.9f,0.f):nullptr;
   if(Shade)LampShades.Add(Shade);
   if(AActor* A=Prop(LampMesh,At,Yaw,FVector(1),false,Shade?TMap<FString,UMaterialInterface*>{{TEXT("Shade"),Shade}}:TMap<FString,UMaterialInterface*>{}))HouseActors.Add(A);
   auto L=Lamp(At+Bulb,FLinearColor(1,.62,.34),260,520);L->SetVolumetricScatteringIntensity(1.6f);L->SetSourceRadius(6);
   L->SetVisibility(false);
   if(Rooms.IsValidIndex(Room)){Rooms[Room].Extra.Add(L);if(Shade)Rooms[Room].Shades.Add(Shade);}
  };
  auto Bit=[&](const TCHAR* Name,FVector At,float Yaw)->AActor*{return Put(Name,At,Yaw,FVector(1),false);};
  // Paint for the guilt writing's drips (House.cpp, BuildGuilt).
  GuiltCube=Cube;GuiltPaint=Paint({.022f,.002f,.0015f},1.f);
  // A scanned picture frame with one of the house's paintings in it (its own artwork renders black).
  auto Hang=[&](const TCHAR* Name,FVector At,float Yaw,const TCHAR* Art)->AActor*{
   AActor* A=Bit(Name,At,Yaw);if(!A)return nullptr;
   UTexture2D* T=Painting(Art,nullptr);if(!T)return A;
   auto* M=A->FindComponentByClass<UStaticMeshComponent>();
   const auto& Slots=M->GetStaticMesh()->GetStaticMaterials();
   static UMaterialInterface* Clear=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Env/M_Invisible.M_Invisible"));
   for(int32 i=0;i<Slots.Num();++i){
    const FString Slot=Slots[i].MaterialSlotName.ToString();
    if(Slot.EndsWith(TEXT("_artwork")))M->SetMaterial(i,Picture(T,.035f));
    // The scanned glass drew as a black sheet over the painting.
    else if(Slot.EndsWith(TEXT("_glass"))&&Clear)M->SetMaterial(i,Clear);
   }
   return A;
  };
  // Room indices: 0 hall, 1 kitchen, 2 dining, 3 living, 4 utility, 5 study, 6 stairwell,
  // 7 landing, 8 bathroom, 9 child's room, 10 bedroom, 11 office, 12 box room, 13 basement.
  // Living room: the set on its console under three pictures, a lamp by the sofa, an armchair turned to the screen.
  TableLamp(3,V(680,560,55));
  Bit(TEXT("SM_Vase"),V(815,282,80),180);Bit(TEXT("SM_PhotoStand1"),V(818,385,80),200);
  Bit(TEXT("SM_FrameFancy"),V(838,330,150),180);Bit(TEXT("SM_Frame3"),V(838,190,140),180);Bit(TEXT("SM_Frame3"),V(838,470,140),180);
  Put(TEXT("SM_ArmChair"),V(300,250,0),25);Put(TEXT("SM_Plant1"),V(805,560,0),0);
  // Dining room: a sideboard with the good china, a plant in the corner.
  Put(TEXT("SM_Dresser"),V(-259,480,0),0);Bit(TEXT("SM_TeaSet"),V(-259,480,118),0);
  Put(TEXT("SM_Plant2"),V(150,555,0),0);Bit(TEXT("SM_PhotoStand2"),V(-60,365,76),-70);
  // Kitchen: kettle, chopping board and microwave on the counter, fruit on the table, rubbish by the door.
  Bit(TEXT("SM_Kettle"),V(-690,560,90),-90);Bit(TEXT("SM_Board"),V(-635,560,90),-80);Bit(TEXT("SM_Microwave"),V(-480,562,90),-90);
  Bit(TEXT("SM_Bananas"),V(-575,290,76),90);Bit(TEXT("SM_Apple"),V(-553,358,76),0);Bit(TEXT("SM_Jug"),V(-595,355,76),30);
  Bit(TEXT("SM_Pot"),V(-760,560,90),0);Put(TEXT("SM_TrashBag"),V(-815,140,0),20);
  HouseActors.Add(Box(V(-575,320,1.2),{1.6,1.1,.012},RugBlue,nullptr,false));
  // Hall: a mirror and pictures, a runner down the middle.
  // The hall's pictures: they hang crooked once Ace starts looping (House.cpp, ApplyGuilt).
  HallFrames={Hang(TEXT("SM_Frame2"),V(-420,-88,140),90,TEXT("T_Painting_Lighthouse")),Hang(TEXT("SM_Frame2"),V(250,89,140),-90,TEXT("T_Painting_Path")),Bit(TEXT("SM_Frame3"),V(-100,-88,140),90)};
  HallFrameRot.Reset();for(AActor* F:HallFrames)HallFrameRot.Add(F?F->GetActorRotation():FRotator::ZeroRotator);
  HouseActors.Add(Box(V(-200,0,1.2),{4.2,.9,.012},RugRed,nullptr,false));
  // Utility room: cleaning things on the crate, a stepladder, a basket.
  Bit(TEXT("SM_Cleaner"),V(-790,-200,63),0);Bit(TEXT("SM_Bleach"),V(-770,-190,63),30);Put(TEXT("SM_Ladder"),V(-460,-170,0),0);
  Bit(TEXT("SM_Basket"),V(-760,-300,0),15);
  // Study: a desk lamp over the books.
  TableLamp(5,V(-185,-572,76),TEXT("SM_DeskLamp"),FVector(-20,0,60),180);
  // Landing: a picture, a plant at the far end, a runner.
  Hang(TEXT("SM_Frame1"),V(100,89,450),-90,TEXT("T_Painting_Dusk"));Put(TEXT("SM_Plant2"),V(-790,50,340),0);
  HouseActors.Add(Box(V(-250,0,341.2),{5,.9,.012},RugBlue,nullptr,false));
  // Bathroom: bottles by the bath, a plunger in the corner.
  Bit(TEXT("SM_Bleach"),V(-460,578,340),0);Bit(TEXT("SM_Cleaner"),V(-440,585,340),20);Bit(TEXT("SM_Plunger"),V(-330,140,340),0);
  // Child's room: a lamp by the bed, toys left out.
  TableLamp(9,V(-245,385,402));
  Bit(TEXT("SM_Duck"),V(100,500,340),-120);Bit(TEXT("SM_Football"),V(60,440,340),30);Bit(TEXT("SM_Ukulele"),V(110,584,340),-90);
  // Bedroom: a lamp and alarm clock on the nightstand, a dresser and mirror.
  TableLamp(10,V(790,472,402));Bit(TEXT("SM_AlarmClock"),V(790,512,402),200);
  Put(TEXT("SM_Dresser"),V(809,200,340),180);Bit(TEXT("SM_Mirror"),V(838,200,470),180);
  Bit(TEXT("SM_PhotoStand1"),V(812,150,458),160);Bit(TEXT("SM_Plant4"),V(812,250,458),0);
  // Office: a desk lamp, a binder, a chair.
  TableLamp(11,V(-395,-572,416),TEXT("SM_DeskLamp"),FVector(-20,0,60),180);Bit(TEXT("SM_Binder"),V(-455,-560,416),90);Bit(TEXT("SM_Books"),V(-827,-350,535),0);
  Put(TEXT("SM_Chair"),V(-425,-480,340),-90);
  // Box room: what was never unpacked.
  Put(TEXT("SM_Suitcase"),V(820,-420,340),0);Put(TEXT("SM_Box"),V(400,-560,340),10);Put(TEXT("SM_CrateWood"),V(560,-340,340),0);
  Bit(TEXT("SM_Basket"),V(620,-565,340),-20);
  // Basement: shelving, wine, paint, tools, a tyre, rubbish.
  Put(TEXT("SM_SteelShelf"),V(-200,575,-340),-90);Put(TEXT("SM_CrateWood"),V(-600,-500,-340),10);
  Bit(TEXT("SM_Wine"),V(-600,-500,-294),100);Bit(TEXT("SM_Toolbox"),V(-500,500,-277),20);Bit(TEXT("SM_SprayPaint"),V(300,400,-277),0);
  Put(TEXT("SM_Tyre"),V(800,-200,-340),90);Put(TEXT("SM_TrashBag"),V(700,550,-340),0);Put(TEXT("SM_TrashBag"),V(640,520,-340),70);
 }
 // The living-room television: a screen that can light itself (event 11).
 // On the CRT the glass is left of the knobs: 23.5 cm in front of the set's centre, 6 cm off it.
 HouseTvScreen=Lived?Box(V(788,336,103),{.005,.38,.29},Paint({.16,.2,.27},.3f,.9f),nullptr,false)
                    :Box(V(821,330,88),{.005,1.04,.58},Paint({.16,.2,.27},.3f,.9f),nullptr,false);
 HouseTvScreen->SetActorHiddenInGame(true);HouseActors.Add(HouseTvScreen);
 HouseTvLight=Lamp(Lived?V(730,336,105):V(760,330,100),FLinearColor(.55,.7,1),0,700);HouseTvLight->SetCastShadows(false);
 // The bathroom mirror over the basin: a live capture shown on the glass (event 13).
 if(PictureBase){
  MirrorAt=V(-838,300,500);
  auto Target=NewObject<UTextureRenderTarget2D>(this);
  Target->InitCustomFormat(512,640,PF_B8G8R8A8,false);
  auto CamActor=GetWorld()->SpawnActor<AActor>();
  MirrorCam=NewObject<USceneCaptureComponent2D>(CamActor);CamActor->SetRootComponent(MirrorCam);
  MirrorCam->SetWorldLocationAndRotation(MirrorAt+FVector(4,0,0),FRotator::ZeroRotator);
  MirrorCam->FOVAngle=45;MirrorCam->TextureTarget=Target;MirrorCam->CaptureSource=SCS_FinalColorLDR;
  MirrorCam->bCaptureEveryFrame=false;MirrorCam->bCaptureOnMovement=false;MirrorCam->HiddenActors.Add(this);
  MirrorCam->PostProcessSettings.bOverride_AutoExposureBias=true;
  MirrorCam->PostProcessSettings.AutoExposureBias=-1.6f;
  MirrorCam->RegisterComponent();
  auto Glass=UMaterialInstanceDynamic::Create(PictureBase,this);
  Glass->SetTextureParameterValue(TEXT("Art"),Target);Glass->SetScalarParameterValue(TEXT("Dim"),.55f);
  // Negative width mirrors the image left to right.
  // The capture already includes scene light. Avoid lighting the image again with the phone.
  auto* MirrorPanel=Box(MirrorAt,{.01,-.62,.82},Glass,nullptr,false);
  MirrorPanel->FindComponentByClass<UStaticMeshComponent>()->SetLightingChannels(false,true,false);
  HouseActors.Add(MirrorPanel);
  HouseActors.Add(Box(MirrorAt-FVector(2,0,0),{.02,.7,.9},Steel,nullptr,false));
  // Temporary anonymous portrait, separate from the first-person pawn and its phone.
  Reflection=GetWorld()->SpawnActor<AActor>();
  auto* PortraitRoot=NewObject<USceneComponent>(Reflection);
  Reflection->SetRootComponent(PortraitRoot);PortraitRoot->RegisterComponent();
  Reflection->SetActorHiddenInGame(true);
  auto PortraitPart=[&](FVector At,FVector Dimensions,UMaterialInterface* Material){
   auto* Piece=NewObject<UStaticMeshComponent>(Reflection);
   Piece->SetupAttachment(PortraitRoot);Piece->SetStaticMesh(Ball);Piece->SetMaterial(0,Material);
   Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);Piece->SetCastShadow(false);
   Piece->SetVisibleInSceneCaptureOnly(true);Piece->SetRelativeLocation(At);
   Piece->SetRelativeScale3D(Dimensions/100.);Piece->RegisterComponent();return Piece;
  };
  auto* SkinTone=Paint({.53f,.31f,.23f},.72f,.24f);
  auto* Fringe=Paint({.025f,.017f,.023f},.8f,.2f);
  auto* Sclera=Paint({.85f,.79f,.68f},.6f,.54f);
  auto* Pupil=Paint({.013f,.009f,.014f},.55f,.1f);
  auto* Collar=Paint({.038f,.067f,.094f},.8f,.22f);
  PortraitPart({2,0,-34},{25,48,34},Collar);
  PortraitPart({1,0,-15},{10,10,18},SkinTone);
  PortraitPart({1,0,-18},{17,19,9},Collar);
  PortraitPart({0,0,1},{19,17,23},SkinTone);
  PortraitPart({-2,0,-4},{14,14,15},SkinTone);
  PortraitPart({2,0,5},{20,19,20},Fringe);
  PortraitPart({-7,3,8},{5,14,8},Fringe)->SetRelativeRotation(FRotator(0,0,-22));
  PortraitPart({-9.4,0,-2},{2.7,2.2,4.5},SkinTone);
  for(int Side:{-1,1}){
   PortraitPart({0,Side*8.,-1},{3,2,5},SkinTone);
   PortraitPart({-4,Side*7.,5},{6,4,13},Fringe)->SetRelativeRotation(FRotator(0,0,Side*12));
   ReflectionEyes.Add(PortraitPart({-8.6,Side*3.65,0},{1.65,4.3,2.1},Sclera));
   ReflectionEyes.Add(PortraitPart({-9.3,Side*3.48,0},{1.1,1.94,2.1},Pupil));
   ReflectionEyes.Add(PortraitPart({-9.85,Side*3.48+.28,.35},{.3,.43,.43},Sclera));
   ReflectionBrows.Add(PortraitPart({-9,Side*3.7,2.7},{.85,4.95,.77},Fringe));
  }
  ReflectionMouth=PortraitPart({-8.87,0,-5.5},{1,4,.45},Pupil);
  MirrorFigure=Figure(V(0,0,-5000));
  TArray<UPrimitiveComponent*> Prims;MirrorFigure->GetComponents(Prims);
  // Pale, so it shows in the glass, with a faint cold light of its own: the torch is pointed at the mirror.
  UMaterialInterface* Pale=Paint({.32,.31,.3},.5f);
  for(auto* Prim:Prims){
   Prim->SetVisibleInSceneCaptureOnly(true);
   if(auto* SM=Cast<UStaticMeshComponent>(Prim))
    for(int32 i=0;i<SM->GetNumMaterials();++i)if(SM->GetMaterial(i)!=Red)SM->SetMaterial(i,Pale);
  }
  MirrorGlow=NewObject<UPointLightComponent>(MirrorFigure);
  MirrorGlow->SetupAttachment(MirrorFigure->GetRootComponent());MirrorGlow->SetRelativeLocation(FVector(60,0,170));
  MirrorGlow->SetLightColor(FLinearColor(.6,.7,1));MirrorGlow->SetIntensity(0);MirrorGlow->SetAttenuationRadius(260);
  MirrorGlow->SetCastShadows(false);MirrorGlow->RegisterComponent();
 }
 // The study doorway, plastered over while nobody is looking (event 14). Off until then.
 DoorPlug=Box(V(-200,-100,107.5),{1.0,.2,2.15},PaperG);
 DoorPlug->SetActorHiddenInGame(true);DoorPlug->SetActorEnableCollision(false);HouseActors.Add(DoorPlug);
 Put(TEXT("SM_Boiler"),V(-840,-350,0),0);Put(TEXT("SM_Crate"),V(-500,-520,0),12);Put(TEXT("SM_Crate"),V(-780,-200,0),-8);
 Put(TEXT("SM_Wardrobe"),V(-700,-570,0),90);
 Put(TEXT("SM_Desk"),V(-200,-560,0),90);Put(TEXT("SM_Bookshelf"),V(-376,-350,0),0);Put(TEXT("SM_Chair"),V(-200,-480,0),-90);
 // Upper floor.
 Put(TEXT("SM_Bed"),V(720,400,340),180);Put(TEXT("SM_Wardrobe"),V(240,450,340),0);Put(TEXT("SM_Desk"),V(450,560,340),-90);
 Put(TEXT("SM_Bed"),V(-180,480,340),0,{.85f,.9f,1});Put(TEXT("SM_Wardrobe"),V(170,250,340),180);Put(TEXT("SM_Bookshelf"),V(150,577,340),-90);
 Put(TEXT("SM_Bath"),V(-575,560,340),0);Put(TEXT("SM_Basin"),V(-840,300,340),0);
 Put(TEXT("SM_Desk"),V(-425,-560,340),90);Put(TEXT("SM_Bookshelf"),V(-827,-350,340),0);Put(TEXT("SM_Crate"),V(-150,-500,340),20);
 Put(TEXT("SM_Crate"),V(500,-500,340),0);Put(TEXT("SM_Crate"),V(700,-450,340),25);
 // Basement.
 Put(TEXT("SM_FuseBox"),V(-840,-100,-340),0);Put(TEXT("SM_Boiler"),V(-840,300,-340),0);
 Put(TEXT("SM_Crate"),V(-780,120,-340),0);Put(TEXT("SM_Crate"),V(300,400,-340),10);Put(TEXT("SM_Crate"),V(450,450,-340),35);
 Put(TEXT("SM_Crate"),V(-300,-450,-340),-15);Put(TEXT("SM_Crate"),V(-500,500,-340),5);Put(TEXT("SM_Bookshelf"),V(827,200,-340),180);
 PhoneAt=V(650,60,0);FuseAt=V(-790,-100,-340);DrawerAt=V(450,510,340);
 // Hiding places: three wardrobes. You look out through the gap in the doors.
 HideSpots.Add({V(-700,-460,92),V(-700,-565,92),90});
 HideSpots.Add({V(340,450,432),V(245,450,432),0});
 HideSpots.Add({V(70,250,432),V(165,250,432),180});
 // Candles: the only places to save. Each throws a small warm light.
 for(const FVector& At:{V(525,330,Lived?43.:42.),V(400,555,417),V(450,450,Lived?-277.:-258.)}){
  Candles.Add(At);Put(TEXT("SM_Candle"),At,0,FVector(1),false);
  auto L=Lamp(At+FVector(0,0,24),FLinearColor(1,.55,.25),160,380);L->SetCastShadows(false);
 }
 // Things to find. Pills steady you, batteries charge the phone, three things belong in the drawer.
 auto Item=[&](const TCHAR* Id,const TCHAR* Name,FVector At,int32 Kind,AActor* Look){FHouseItem I;I.Id=Id;I.Name=Name;I.Pos=At;I.Kind=Kind;I.Actor=Look;Items.Add(I);if(Look)HouseActors.Add(Look);};
 Item(TEXT("pills_0"),TEXT("pills"),V(-830,300,430),0,Prop(TEXT("SM_Pills"),V(-830,300,430),0,FVector(1),false));
 Item(TEXT("pills_1"),TEXT("pills"),V(-60,380,342),0,Prop(TEXT("SM_Pills"),V(-60,380,342),0,FVector(1),false));
 Item(TEXT("pills_2"),TEXT("pills"),V(-300,-450,Lived?-277.:-260.),0,Prop(TEXT("SM_Pills"),V(-300,-450,Lived?-277.:-260.),0,FVector(1),false));
 // Modelled pickups (Tools/blender/house_detail.py), with the old blocks as a fallback. They cast shadows.
 auto Pickup=[&](const TCHAR* PickMesh,FVector At,float Yaw,TFunctionRef<AActor*()> Else)->AActor*{
  if(AActor* A=Prop(PickMesh,At,Yaw,FVector(1),false)){A->FindComponentByClass<UStaticMeshComponent>()->SetCastShadow(true);return A;}
  return Else();
 };
 Item(TEXT("battery_0"),TEXT("battery pack"),V(-500,-520,Lived?64.:82.),1,Pickup(TEXT("SM_BatteryPack"),V(-500,-520,Lived?64.5:82.5),25,[&]{return Box(V(-500,-520,Lived?66.:84.),{.1,.06,.03},Gold,nullptr,false);}));
 Item(TEXT("battery_1"),TEXT("battery pack"),V(-150,-500,Lived?404.:422.),1,Pickup(TEXT("SM_BatteryPack"),V(-150,-500,Lived?404.5:422.5),-40,[&]{return Box(V(-150,-500,Lived?406.:424.),{.1,.06,.03},Gold,nullptr,false);}));
 Item(TEXT("photo"),TEXT("photograph"),V(-575,330,77),2,Box(V(-575,330,77),{.18,.12,.01},Picture(KitchenArt,.5f),nullptr,false));
 Item(TEXT("card"),TEXT("blue card"),V(-200,-545,77),2,Box(V(-200,-545,77),{.1,.06,.005},Blue,nullptr,false));
 Item(TEXT("key"),TEXT("meter key"),V(-780,120,Lived?-276.:-258.),2,Pickup(TEXT("SM_MeterKey"),V(-780,120,(Lived?-277.:-259.)+.7),20,[&]{return Box(V(-780,120,Lived?-276.:-258.),{.08,.03,.012},Gold,nullptr,false);}));
 // The key sits in a steel cash box with four combination wheels on its front (the code is the hour the phone rang).
 {
  const double BoxBase=Lived?-277.:-259.;
  LockboxAt=V(-780,120,BoxBase+6);
  if(AActor* Body=Prop(TEXT("SM_CashBox"),V(-780,120,BoxBase),0,FVector(1),false)){
   Body->FindComponentByClass<UStaticMeshComponent>()->SetCastShadow(true);HouseActors.Add(Body);
   LockLid=Prop(TEXT("SM_CashBoxLid"),V(-780,120,BoxBase),0,FVector(1),false);
   if(LockLid){LockLid->FindComponentByClass<UStaticMeshComponent>()->SetCastShadow(true);HouseActors.Add(LockLid);}
  }else{
  HouseActors.Add(Box(V(-780,120,BoxBase+.5),{.34,.24,.01},Steel,nullptr,false));
  for(double S:{-1.,1.}){
   HouseActors.Add(Box(V(-780+S*16.5,120,BoxBase+6),{.01,.24,.12},Steel,nullptr,false));
   HouseActors.Add(Box(V(-780,120+S*11.5,BoxBase+6),{.34,.01,.12},Steel,nullptr,false));
  }
  for(int k=0;k<4;++k)HouseActors.Add(Box(V(-780+17.3,120-6+k*4,BoxBase+6),{.006,.028,.035},k%2?Ink:Gold,Drum,false));
  LockLid=Box(V(-780,120,BoxBase+12.6),{.35,.25,.012},Steel,nullptr,false);HouseActors.Add(LockLid);
  }
 }
 // The thing in the house, and the figure that is only there when you are not looking straight at it.
 Ghost=Figure(V(0,0,-5000));Peeker=Figure(V(0,0,-5000));
 }
}
void AShopPawn::Save(const FString& Slot){
 State->Position=GetActorLocation();
 Message=UGameplayStatics::SaveGameToSlot(State,SlotPrefix+Slot,0)?TEXT("Saved"):TEXT("Save failed"); Notice=2;
}
void AShopPawn::Load(const FString& Slot){
 auto S=Cast<UShopSave>(UGameplayStatics::LoadGameFromSlot(SlotPrefix+Slot,0));
 if(!S){Message=TEXT("Slot unavailable"); Notice=2;return;}
 State=S; Panel=Dial=0; Timer=0; DeathReason.Empty(); DeathDelay=0;
 // A retry replays the library hunt from the photograph.
 if(Hunt||Hidden){SetActorEnableCollision(true);GetCharacterMovement()->SetMovementMode(MOVE_Walking);}
 EndHunt(false);LibScareDone=false;
 SetActorLocation(S->Position,false,nullptr,ETeleportType::TeleportPhysics);
 if(S->House)ApplyHouse();
 if(Stalker){Stalker->SetActorHiddenInGame(true);Stalker->SetActorLocation({420,0,0});}
}
namespace {
// Calls a static bool UFUNCTION of an optional plugin's blueprint library, with at most one integer or enum
// argument. False when the plugin is not installed, so the game builds and runs without the vendor SDKs.
bool PluginQuery(const TCHAR* ClassPath,const TCHAR* Function,int64 Arg=0){
 UClass* Class=FindObject<UClass>(nullptr,ClassPath);
 UFunction* F=Class?Class->FindFunctionByName(Function):nullptr;
 if(!F)return false;
 uint8* Parms=(uint8*)FMemory_Alloca(FMath::Max<int32>(F->ParmsSize,1));
 FMemory::Memzero(Parms,F->ParmsSize);
 for(TFieldIterator<FProperty> It(F);It&&It->HasAnyPropertyFlags(CPF_Parm);++It){
  if(It->HasAnyPropertyFlags(CPF_ReturnParm))continue;
  if(auto* E=CastField<FEnumProperty>(*It))E->GetUnderlyingProperty()->SetIntPropertyValue(E->ContainerPtrToValuePtr<void>(Parms),Arg);
  else if(auto* N=CastField<FNumericProperty>(*It))N->SetIntPropertyValue(N->ContainerPtrToValuePtr<void>(Parms),Arg);
 }
 Class->GetDefaultObject()->ProcessEvent(F,Parms);
 const auto* R=CastField<FBoolProperty>(F->GetReturnProperty());
 return R&&R->GetPropertyValue_InContainer(Parms);
}
void SetCVar(const TCHAR* Name,const FString& Value){
 if(auto* CV=IConsoleManager::Get().FindConsoleVariable(Name))CV->Set(*Value,ECVF_SetByGameSetting);
}
}
void AShopPawn::ApplyUpscaler(){
 UpscalerDirty=false;
 const bool DLSS=FModuleManager::Get().IsModuleLoaded(TEXT("DLSS")) &&
  PluginQuery(TEXT("/Script/DLSSBlueprint.DLSSLibrary"),TEXT("IsDLSSSupported"));
 const bool FSR=IConsoleManager::Get().FindConsoleVariable(TEXT("r.FidelityFX.FSR.Enabled"))!=nullptr;
 // DLSS Frame Generation: 2x needs an RTX 40, 3x and 4x (Multi Frame Generation) an RTX 50 (EStreamlineDLSSGMode).
 int32 DLSSG=0;
 const TCHAR* Lib=TEXT("/Script/StreamlineDLSSGBlueprint.StreamlineLibraryDLSSG");
 if(PluginQuery(Lib,TEXT("IsDLSSGSupported"))){
  const int64 Modes[]={17,23,31};
  for(int32 i=0;i<3;++i)if(PluginQuery(Lib,TEXT("IsDLSSGModeSupported"),Modes[i]))DLSSG=i+1;
 }
 // FSR Frame Generation lives in its own module (left out on UE 5.9, see Tools/install_upscalers.py).
 const bool FSRFG=FModuleManager::Get().IsModuleLoaded(TEXT("FFXFrameInterpolation"));
 // Auto: DLSS on supported NVIDIA cards, FSR (ML FSR 4 on supported Radeon cards) on AMD, otherwise TSR.
 int32 Use=Upscaler;
 if(Use==0)Use=DLSS?2:(FSR&&IsRHIDeviceAMD())?3:1;
 if((Use==2&&!DLSS)||(Use==3&&!FSR))Use=1;
 SetCVar(TEXT("r.NGX.DLSS.Enable"),Use==2?TEXT("1"):TEXT("0"));
 SetCVar(TEXT("r.FidelityFX.FSR.Enabled"),Use==3?TEXT("1"):TEXT("0"));
 // Explicit DLSS uses Quality. Auto preserves native AA through 1440p.
 const double Percent=Use==2&&Upscaler==2?100.0*2/3:
  ViewportY>1600?FMath::Clamp(1440.0/ViewportY*100.0,50.0,100.0):100.0;
 SetCVar(TEXT("r.ScreenPercentage"),FString::SanitizeFloat(Percent));
 UpscalerActive=Use==2?(Percent==100.0?TEXT("DLAA"):TEXT("DLSS")):Use==3?TEXT("FSR"):TEXT("TSR");
 // Frame generation: DLSS FG where supported (clamped to the card's maximum), else FSR FG (2x).
 int32 Gen=0;
 if(FrameGen>0&&DLSSG>0){
  Gen=FMath::Min(FrameGen,DLSSG);
  SetCVar(TEXT("r.Streamline.DLSSG.FramesToGenerate"),FString::FromInt(Gen));
  FrameGenActive=FString::Printf(TEXT("DLSS FG %dx"),Gen+1);
 }else if(FrameGen>0&&FSRFG){Gen=1;FrameGenActive=TEXT("FSR FG 2x");}
 else FrameGenActive=FrameGen>0?TEXT("unavailable"):TEXT("off");
 SetCVar(TEXT("r.Streamline.DLSSG.Enable"),Gen&&DLSSG?TEXT("1"):TEXT("0"));
 SetCVar(TEXT("r.FidelityFX.FI.Enabled"),Gen&&!DLSSG?TEXT("1"):TEXT("0"));
 // Generated frames are paced by the frame-generation swap chain, not by VSync.
 if(auto G=UGameUserSettings::GetGameUserSettings();G&&!GIsEditor){
  if(G->IsVSyncEnabled()==(Gen>0)){G->SetVSyncEnabled(Gen==0);G->ApplyNonResolutionSettings();}
 }
 UE_LOG(LogTemp,Display,TEXT("HSII upscaler: setting %d -> %s (DLSS %d, FSR %d, %d lines); frame generation setting %d -> %s (DLSS FG max %dx, FSR FG %d)"),
  Upscaler,*UpscalerActive,DLSS,FSR,ViewportY,FrameGen,*FrameGenActive,DLSSG?DLSSG+1:0,FSRFG);
}
void AShopPawn::SaveSettings(){
 auto S=NewObject<UShopSettings>(this);
 S->Volume=Volume;S->Subtitles=Subtitles;S->Steady=Steady;
 S->Sensitivity=Sensitivity;S->InvertY=InvertY;S->CaptionScale=CaptionScale;
 S->Upscaler=Upscaler;S->FrameGen=FrameGen;
 UGameplayStatics::SaveGameToSlot(S,SlotPrefix+TEXT("HSII_settings"),0);
}
void AShopPawn::LoadSettings(){
 auto S=Cast<UShopSettings>(UGameplayStatics::LoadGameFromSlot(SlotPrefix+TEXT("HSII_settings"),0));
 if(!S)return;
 Volume=FMath::Clamp(S->Volume,0.f,1.f);Subtitles=S->Subtitles;Steady=S->Steady;
 Sensitivity=FMath::Clamp(S->Sensitivity,.25f,2.f);InvertY=S->InvertY;CaptionScale=FMath::Clamp(S->CaptionScale,1.f,1.8f);
 Upscaler=FMath::Clamp(S->Upscaler,0,3);FrameGen=FMath::Clamp(S->FrameGen,0,3);UpscalerDirty=true;
}
void AShopPawn::Die(const FString& Reason){
 // It is in your face first. The death screen follows a moment later (Panel 10 holds the game still).
 DeathReason=Reason;Panel=10;DeathDelay=.8f;
 if(Footsteps&&Footsteps->IsPlaying())Footsteps->Stop();
 Scare();
}
bool AShopPawn::Seen(const FString& Scene) const{ return State&&State->Story.Contains(TEXT("seen:")+Scene); }
bool AShopPawn::PlayScene(const FString& Scene){
 FillStoryVars();
 if(!State||Seen(Scene)||!Story.Start(Scene))return false;
 State->Story.AddUnique(TEXT("seen:")+Scene);
 Panel=11;Choice=0;
 if(Footsteps&&Footsteps->IsPlaying())Footsteps->Stop();
 PumpStoryAudio();
 return true;
}
// The next person Ace failed to save, in the order the first game set them.
FString AShopPawn::NextGuilt(){
 if(!State||State->GuiltSaid>=State->Lost.Num())return FString();
 const FString Name=TEXT("s_lost_")+State->Lost[State->GuiltSaid];
 ++State->GuiltSaid;
 return Name;
}
// Coming home in a later chapter: the next lost person speaks first, then the story scene.
void AShopPawn::PlayAtHome(const TCHAR* Main){
 const FString Guilt=NextGuilt();
 if(!Guilt.IsEmpty()&&PlayScene(Guilt)){SceneQueue.Add(Main);return;}
 PlayScene(Main);
}
// A scene has ended. Play on through the queue, or close the story panel.
void AShopPawn::StoryDone(){
 while(SceneQueue.Num()){
  const FString Next=SceneQueue[0];SceneQueue.RemoveAt(0);
  if(PlayScene(Next))return;
 }
 // The door ending: each lost person goes, in the first game's order.
 if(State->House&&State->Chapter==4&&Story.Scene==TEXT("s_letter__lock")){
  for(const FString& Name:State->Lost)if(!Seen(TEXT("s_freed_")+Name))SceneQueue.Add(TEXT("s_freed_")+Name);
  if(SceneQueue.Num()){StoryDone();return;}
 }
 Panel=0;
}

void AShopPawn::PumpStoryAudio(){
 // The sequel's scenes play without the first game's music. Sound effects named by a scene play only if
 // the new set has them.
 for(const FString& Name:Story.Sounds){
  // The walk loop belongs to the footstep component; a scene gets the one-shot steps instead, so a
  // looping wave is never fired and forgotten.
  const auto* Set=Variants.Find(FName(Name==TEXT("footsteps_normal")?TEXT("footsteps_slow"):*Name));
  if(!Set||!Set->Num()||Volume<=0)continue;
  USoundBase* S=(*Set)[FMath::RandHelper(Set->Num())];
  if(const auto* W=Cast<USoundWave>(S);W&&W->bLooping)continue;
  UGameplayStatics::PlaySound2D(this,S,Volume*.8f);
 }
 Story.Sounds.Reset();
 if(Story.StopMusic&&Music)Music->FadeOut(3.f,0.f);
 Story.StopMusic=false;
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
  FVector P=Eye+Fwd*Dist;P.Z=Eye.Z-226.;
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
 // Low sanity: the view drifts and rolls as if you can't stand straight, and tightens on each heartbeat.
 float Unease=0.f,Pulse=0.f;
 if(State&&State->House&&Panel==0&&!Steady){Unease=FMath::Square(FMath::Clamp((60.f-State->Sanity)/60.f,0.f,1.f));Pulse=HeartPulse();}
 const float Now=GetWorld()->GetTimeSeconds();
 Tilt.Roll+=FMath::Sin(Now*.43f)*2.4f*Unease;Tilt.Pitch+=FMath::Sin(Now*.29f)*.7f*Unease;
 View->SetRelativeLocationAndRotation(Offset,Tilt);
 View->SetFieldOfView(90.f-18.f*Jolt-2.5f*Pulse);
}
void AShopPawn::Tick(float Dt){
 Super::Tick(Dt);
 // Packaged builds load the level before PostEngineInit, when the DLSS library still reports "unsupported"
 // (Evidence/HouseSurvey-20261213-225317); the upscaler is chosen once the engine is running.
 if(!GIsEditor&&GIsRunning&&GEngine&&GEngine->GameViewport){
  FVector2D Size;GEngine->GameViewport->GetViewportSize(Size);
  if((FMath::RoundToInt(Size.Y)!=ViewportY||UpscalerDirty)&&Size.Y>0){
   ViewportY=FMath::RoundToInt(Size.Y);
   ApplyUpscaler();
  }
 }
 auto C=Cast<APlayerController>(GetController()); if(!C||!State||!Door||!Light)return;
 TickScare(Dt);
 MixHouse();
 if(Panel==10)return; // dying: the scare plays, then the death screen
 // Menus take the mouse: the cursor shows on every panel but play, and a click on an area the HUD drew acts as
 // that area's key (hover picks rows and choices, the wheel steps a settings row).
 const bool Menu=Panel!=0;
 if(Menu!=MenuCursor){
  MenuCursor=Menu;C->bShowMouseCursor=Menu;
  if(Menu){FInputModeGameAndUI Mode;Mode.SetHideCursorDuringCapture(false);Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);C->SetInputMode(Mode);}
  else C->SetInputMode(FInputModeGameOnly());
 }
 FKey Clicked;
 if(float MX=0,MY=0;Menu&&MenuHitsPanel==Panel&&(TestMouseSet||C->GetMousePosition(MX,MY))){
  const FVector2D Mouse=TestMouseSet?TestMouse:FVector2D(MX,MY);
  const bool Moved=TestMouseSet||(LastMouse.X>=0&&!Mouse.Equals(LastMouse,1.f));LastMouse=Mouse;
  const bool Click=TestClick||C->WasInputKeyJustPressed(EKeys::LeftMouseButton);
  TestMouseSet=TestClick=false;
  const int32 Scroll=C->WasInputKeyJustPressed(EKeys::MouseScrollUp)?1:C->WasInputKeyJustPressed(EKeys::MouseScrollDown)?-1:0;
  for(const FMenuHit& M:MenuHits){
   if(!M.Box.IsInside(Mouse))continue;
   if(M.Row>=0&&(Moved||Click||Scroll)){if(Panel==3)Row=M.Row;else Choice=M.Row;}
   if(Click)Clicked=M.Key;
   else if(Scroll&&Panel==3&&M.Row>=0)Clicked=Scroll>0?EKeys::Right:EKeys::Left;
   break;
  }
 }else LastMouse=FVector2D(-1,-1);
 auto Hit=[C,Clicked](FKey K){return C->WasInputKeyJustPressed(K)||(Clicked.IsValid()&&K==Clicked);};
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
  View->PostProcessSettings.bOverride_ColorSaturation=false;View->PostProcessSettings.VignetteIntensity=.55f;View->PostProcessSettings.FilmGrainIntensity=.22f;View->PostProcessSettings.SceneFringeIntensity=.35f;View->PostProcessSettings.bOverride_SceneColorTint=false;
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
   if(Pick>=0){State->Story.Add(FString::Printf(TEXT("%s:%d"),*Story.Scene,Pick));Choice=0;if(!Story.Pick(Pick))StoryDone();}
  }
  else if(Use){if(!Story.Step())StoryDone();}
  else if(Back){while(Story.Step()&&!Story.Options.Num()){} if(!Story.Active())StoryDone();}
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
 // Rows: quality, steady lights, sound, captions, caption size, look sensitivity, invert look, upscaler,
 // frame generation.
 constexpr int32 Rows=9;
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
   case 7: Upscaler=(Upscaler+4+Dir)%4;UpscalerDirty=true;break;
   case 8: FrameGen=(FrameGen+4+Dir)%4;UpscalerDirty=true;break;
  }
 }
 if(Back){SaveSettings();Panel=SettingsReturn;}
 return;}
 // The end card of chapter one opens Act Two; the end of Act Two opens Act Three.
 if(Panel==6&&State->House&&(State->Chapter==1||State->Chapter==3)&&(Hit(EKeys::N)||Hit(EKeys::Gamepad_FaceButton_Top))){
  Panel=0;State->Power=true;
  State->LightsOn=7;State->DeadBulbs=0;State->Battery=100;State->MemoryStep=0;
  if(State->Chapter==1){
   State->Chapter=2;
   State->Position=FVector(-740,HouseY+175,92);State->Yaw=45;
   ApplyHouse();PlayAtHome(TEXT("s_registry"));
  }else{
   State->Chapter=4;
   State->Position=FVector(100,350,92);State->Yaw=90;
   ApplyHouse();PlayScene(TEXT("s_keeper"));
  }
  return;
 }
 if(Panel==2&&State->House){
  // The opening card asks about HS of Death. Enter: never played (a fixed history). 1: set it yourself. 2: surprise me.
  // Every path ends with the phone choice, then the house.
  auto Begin=[&]{HistStep=PhoneStep;Choice=State->Handset;};
  auto Start=[&]{Panel=0;HistStep=0;Save(TEXT("HSII_auto"));};
  if(HistStep==0){
   if(Use){HistoryDefault(false);Begin();}
   else if(Hit(EKeys::One)||Hit(EKeys::Gamepad_FaceButton_Left)){HistoryDefault(false);HistStep=1;Choice=0;}
   else if(Hit(EKeys::Two)||Hit(EKeys::Gamepad_FaceButton_Top)){HistoryDefault(true);Begin();}
   return;
  }
  FString Question;const TArray<FString> Options=HistoryOptions(Question);
  const int32 Count=FMath::Max(1,Options.Num());
  Choice=FMath::Clamp(Choice,0,Count-1);
  if(Up)Choice=(Choice+Count-1)%Count;
  if(Down)Choice=(Choice+1)%Count;
  int32 Pick=-1;
  const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
  for(int32 i=0;i<FMath::Min(Count,6);++i)if(Hit(Numbers[i]))Pick=i;
  if(Pick<0&&Use)Pick=Choice;
  if(Back){HistStep=HistStep==PhoneStep||HistStep<=1?0:HistStep-1;Choice=0;return;}
  if(Pick>=0&&HistStep==PhoneStep){Choice=0;HistoryPick(Pick);Start();return;}
  if(Pick>=0){Choice=0;if(HistoryPick(Pick))Begin();}
  return;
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
    if(State->Photo){Prompt=TEXT("E / A   Enter the corner shop");if(Use){Go({0,0,100},0,nullptr,nullptr);if(!PlayScene(TEXT("s_corner_shop"))){Message=TEXT("There is a corner shop forty-one doors from my flat.");Notice=4;}return;}}
    else{Prompt=TEXT("The corner shop is locked. Something is waiting at the school first.");if(Use){Message=TEXT("The door won't give. Through the glass, a blue card on the counter.");Notice=3;}}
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
  Stalker->SetActorLocation({420,0,0});Stalker->SetActorHiddenInGame(false);StalkerCue=0;}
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
 // Mouse: every clickable area is recorded for the pawn, which reads them next frame.
 P->MenuHits.Reset();P->MenuHitsPanel=P->Panel;
 float MX=-1,MY=-1;if(PlayerOwner)PlayerOwner->GetMousePosition(MX,MY);
 auto Over=[&](float X,float Y,float Wd,float Ht){return MX>=X&&MX<=X+Wd&&MY>=Y&&MY<=Y+Ht;};
 auto AddHit=[&](float X,float Y,float Wd,float Ht,FKey Key,int32 Row=-1){
  P->MenuHits.Add({FBox2D(FVector2D(X,Y),FVector2D(X+Wd,Y+Ht)),Key,Row});
  if(Over(X,Y,Wd,Ht))DrawRect(FLinearColor(.94f,.19f,.095f,.16f),X-6*S,Y,Wd+12*S,Ht);
 };
 // A row of buttons in the top-right corner for the panel's keys.
 auto Buttons=[&](std::initializer_list<TPair<const TCHAR*,FKey>> List){
  UFont* BF=GEngine->GetMediumFont();const float Sc=1.05f*S,Pad=12*S,Ht=34*S;
  float X=W-24*S;
  for(auto It=std::rbegin(List);It!=std::rend(List);++It){
   float TW=0,TH=0;GetTextSize(It->Key,TW,TH,BF,Sc);
   const float BW=TW+2*Pad;X-=BW;
   const bool Hot=Over(X,24*S,BW,Ht);
   DrawRect(Hot?FLinearColor(.94f,.19f,.095f,.85f):FLinearColor(.01f,.012f,.016f,.82f),X,24*S,BW,Ht);
   DrawRect(Accent,X,24*S+Ht-2*S,BW,2*S);
   DrawText(It->Key,Paper,X+Pad,24*S+(Ht-TH)*.5f,BF,Sc);
   P->MenuHits.Add({FBox2D(FVector2D(X,24*S),FVector2D(X+BW,24*S+Ht)),It->Value,-1});
   X-=10*S;
  }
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
    AddHit(W*.08f,Y,W*.84f,30*S,EKeys::Enter,i);
    DrawText(FString::Printf(TEXT("%s %d.  %s"),i==P->Choice?TEXT(">"):TEXT("  "),i+1,*St.Options[i]),i==P->Choice?Paper:FLinearColor(.6f,.58f,.52f),W*.08f,Y,Font,Sc);Y+=30*S;
   }
  }
  DrawText(St.Options.Num()?TEXT("1-4 / Up Down + Enter   choose"):TEXT("Enter / A   continue      Esc / B   skip"),FLinearColor(.6f,.58f,.52f),W*.08f,H-20*S,GEngine->GetSmallFont(),1.f*S);
  if(St.Options.Num())Buttons({{TEXT("Skip"),EKeys::Escape}});
  else Buttons({{TEXT("Continue"),EKeys::Enter},{TEXT("Skip"),EKeys::Escape}});
  if(St.Placeholder)DrawText(TEXT("PLACEHOLDER SCRIPT"),Accent,W*.8f,70*S,GEngine->GetSmallFont(),1.f*S);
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
  Label(TEXT("PROTOTYPE ROUTE  (the corner shop)     P"),0,150,.7f,Paper);
  Label(TEXT("CONTINUE"),0,38,1.2f,Paper);Label(TEXT("C   /   X"),242,43,.75f,Accent);
  Label(TEXT("SETTINGS"),0,94,1.2f,Paper);Label(TEXT("S   /   Y"),242,99,.75f,Accent);
  Label(TEXT("THE HOUSE     /     NON-CANONICAL PROTOTYPE"),0,248,.68f,Paper);
  if(P->Notice>0)Label(P->Message,0,175,.85f,Accent);
  AddHit(W*.075f,H*.5f-22*S,440*S,48*S,EKeys::Enter);
  AddHit(W*.075f,H*.5f+34*S,440*S,48*S,EKeys::C);
  AddHit(W*.075f,H*.5f+90*S,440*S,48*S,EKeys::S);
  AddHit(W*.075f,H*.5f+146*S,440*S,30*S,EKeys::P);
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
   const FLinearColor Dim(.6f,.58f,.52f);
   if(P->HistStep==0){
    Center(TEXT("4:06\n\nYou wake in the dark. Somewhere downstairs, the phone is ringing.\nNobody else lives here."),H*.3f,1.4f,Paper);
    Center(TEXT("Stay in the light. Rest by candles. Hide when it comes."),H*.55f,1.f,Dim);
    Center(TEXT("Enter / A    Begin  (new to HS of Death)\n1 / X    I played HS of Death: set my history\n2 / Y    Surprise me: the house decides who you lost"),H*.66f,1.f,Paper);
    Buttons({{TEXT("Begin"),EKeys::Enter},{TEXT("My history"),EKeys::One},{TEXT("Surprise me"),EKeys::Two}});
    return;
   }
   FString Question;const TArray<FString> Options=P->HistoryOptions(Question);
   Center(Question,H*.26f,1.4f,Paper);
   float Y=H*.4f;
   for(int32 i=0;i<Options.Num();++i){
    AddHit(W*.25f,Y,W*.5f,34*S,EKeys::Enter,i);
    DrawText(FString::Printf(TEXT("%s %d.  %s"),i==P->Choice?TEXT(">"):TEXT("  "),i+1,*Options[i]),i==P->Choice?Paper:Dim,W*.25f,Y,Font,1.15f*S);Y+=34*S;
   }
   Center(TEXT("Number keys or Up / Down and Enter     Esc / B   back"),H*.9f,1.f,Dim);
   return;
  }
  if(P->Panel==6){
   DrawRect(FLinearColor::Black,0,0,W,H);
   const bool More=P->State->Chapter==1||P->State->Chapter==3;
   if(P->State->Chapter==3)Center(TEXT("You do not go in.\n\nEND OF ACT TWO"),H*.4f,1.4f,Paper);
   else if(P->State->Chapter==4)Center(TEXT("HS OF DEATH II\n\nTHE END"),H*.4f,1.4f,Paper);
   else Center(TEXT("The drawer is shut. The phone rings four times, and stops.\n\nEND OF ACT ONE"),H*.4f,1.4f,Paper);
   if(More)Center(FString::Printf(TEXT("N / Y   Continue into %s"),P->State->Chapter==1?TEXT("Act Two"):TEXT("Act Three")),H*.57f,1.f,Paper);
   Center(TEXT("ACTS   /   DRAFT PORT   NON-CANONICAL        Enter / A   Menu"),H*.7f,1.f,FLinearColor(.6f,.58f,.52f));
   if(More)Buttons({{P->State->Chapter==1?TEXT("Act Two"):TEXT("Act Three"),EKeys::N},{TEXT("Menu"),EKeys::Enter}});
   else Buttons({{TEXT("Menu"),EKeys::Enter}});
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
   Buttons({{TEXT("Close"),EKeys::Enter}});
   Flash();return;
  }
  if(P->CaptionTime>0&&P->Subtitles)Center(P->Caption,H*.12f,1.1f*P->CaptionScale,FLinearColor(.85f,.8f,.7f,.9f));
   if(P->State->Chapter>1)Center(FString::Printf(TEXT("ACT %s   /   DRAFT PORT   NON-CANONICAL"),P->State->Chapter==4?TEXT("THREE"):TEXT("TWO")),H*.06f,.88f,Paper);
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
 case 2:T=TEXT("4:06     /     Your room\nThere is a corner shop forty-one doors from my flat. Tonight the phone rings first.\n\nEnter / A   Begin");break;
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
  static const TCHAR* Upscalers[]={TEXT("Auto"),TEXT("TSR"),TEXT("DLSS"),TEXT("FSR")};
  static const TCHAR* FrameGens[]={TEXT("Off"),TEXT("2x"),TEXT("3x"),TEXT("4x")};
  const FString Rows[]={
   FString::Printf(TEXT("Graphics quality     %s"),Quality[FMath::Clamp(G->GetOverallScalabilityLevel(),0,3)]),
   FString::Printf(TEXT("Steady lights (no flicker)     %s"),P->Steady?TEXT("ON"):TEXT("OFF")),
   FString::Printf(TEXT("Sound     %d%%"),FMath::RoundToInt(P->Volume*100)),
   FString::Printf(TEXT("Captions     %s"),P->Subtitles?TEXT("ON"):TEXT("OFF")),
   FString::Printf(TEXT("Caption size     %d%%"),FMath::RoundToInt(P->CaptionScale*100)),
   FString::Printf(TEXT("Look sensitivity     %.2f"),P->Sensitivity),
   FString::Printf(TEXT("Invert look     %s"),P->InvertY?TEXT("ON"):TEXT("OFF")),
   FString::Printf(TEXT("Upscaler     %s%s"),Upscalers[P->Upscaler],P->UpscalerActive.IsEmpty()?TEXT(""):*FString::Printf(TEXT("  (using %s)"),*P->UpscalerActive)),
   FString::Printf(TEXT("Frame generation     %s%s"),FrameGens[P->FrameGen],P->FrameGen&&!P->FrameGenActive.IsEmpty()?*FString::Printf(TEXT("  (%s)"),*P->FrameGenActive):TEXT(""))};
  T=TEXT("SETTINGS     Up/Down select     Left/Right or Enter / A change     Esc / B save and back");
  for(int i=0;i<UE_ARRAY_COUNT(Rows);++i)T+=FString::Printf(TEXT("\n%s %s"),i==P->Row?TEXT(">"):TEXT("  "),*Rows[i]);
  break;}
 case 4:{
  T=TEXT("Keeper: You found something. What is it?");
  const TCHAR* Lines[]={TEXT("Show the blue card."),TEXT("\"It's nothing.\" Keep it hidden."),TEXT("\"What are the chimes for?\"")};
  for(int i=0;i<ShopRules::Choices(P->State->Asked);++i)T+=FString::Printf(TEXT("\n%s %d.  %s"),i==P->Choice?TEXT(">"):TEXT("  "),i+1,Lines[i]);
  break;}
 case 5:T=(P->DeathReason.IsEmpty()?FString(TEXT("The room closes.")):P->DeathReason)+TEXT("\n\nEnter / A   Retry from checkpoint     Esc / B   Menu");break;
 case 6:
  T=ShopRules::Outcome(P->Timer,true,P->State->Trust)==2?TEXT("Two sets of footsteps outside. The keeper kept their word."):TEXT("Only your footsteps. The shop door locks behind you.");
  if(P->State->Receipt)T+=TEXT("\nIn your pocket, the receipt. Tomorrow's date. Your handwriting.");
  T+=TEXT("\nHome again. The flat is exactly as you left it, except the photograph is on your pillow.");
  T+=TEXT("\n\nENDING  /  NON-CANONICAL PROTOTYPE      Enter / A   Menu");break;
 case 8:T=TEXT("PAUSED\n\nEnter / A   Resume     S / Y   Settings     M / X   Save and quit to menu");break;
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
 {
  // Clickable lines (settings rows, keeper's answers) and the panel's buttons.
  float LW=0,LH=0;GetTextSize(TEXT("Ag"),LW,LH,GEngine->GetMediumFont(),1.32f*S);
  const int32 Clickable=P->Panel==3?9:P->Panel==4?ShopRules::Choices(P->State->Asked):0;
  for(int32 i=0;i<Clickable;++i)AddHit(W*.07f,Y+17*S+(i+1)*LH,W*.86f,LH,EKeys::Enter,i);
  switch(P->Panel){
   case 3:Buttons({{TEXT("Back"),EKeys::Escape}});break;
   case 4:Buttons({{TEXT("Leave"),EKeys::Escape}});break;
   case 5:Buttons({{TEXT("Retry"),EKeys::Enter},{TEXT("Menu"),EKeys::Escape}});break;
   case 6:Buttons({{TEXT("Menu"),EKeys::Enter}});break;
   case 8:Buttons({{TEXT("Resume"),EKeys::Enter},{TEXT("Settings"),EKeys::S},{TEXT("Save and quit"),EKeys::M}});break;
   case 9:Buttons({{TEXT("Put away"),EKeys::Enter}});break;
   case 2:Buttons({{TEXT("Begin"),EKeys::Enter}});break;
  }
 }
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
