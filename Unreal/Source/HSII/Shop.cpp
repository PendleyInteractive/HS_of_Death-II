#include "Shop.h"
#include "ShopRules.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Misc/PackageName.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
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
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,HSII,"HSII");
AShopMode::AShopMode(){ DefaultPawnClass=AShopPawn::StaticClass(); HUDClass=AShopHUD::StaticClass(); }
AShopPawn::AShopPawn(){
 PrimaryActorTick.bCanEverTick=true;
 auto Arm=CreateDefaultSubobject<USpringArmComponent>("Arm");
 Arm->SetupAttachment(GetRootComponent()); Arm->TargetArmLength=235; Arm->bUsePawnControlRotation=true;
 Arm->SocketOffset=FVector(0,45,65);
 auto Cam=CreateDefaultSubobject<UCameraComponent>("View"); Cam->SetupAttachment(Arm);
 Torch=CreateDefaultSubobject<USpotLightComponent>("Torch"); Torch->SetupAttachment(Cam);
 Torch->SetRelativeLocation(FVector(30,0,0)); Torch->Intensity=18000; Torch->AttenuationRadius=1450;
 Torch->SetOuterConeAngle(26);
 GetCharacterMovement()->MaxWalkSpeed=250;
}
void AShopPawn::Cue(FName Name,FVector Where,float Pitch){
 if(auto Sound=Sounds.Find(Name); Sound && Volume>0)
  UGameplayStatics::PlaySoundAtLocation(this,Sound->Get(),Where,Volume,Pitch,0.f,Spatial);
}
void AShopPawn::BeginPlay(){
 Super::BeginPlay();
 Spatial=NewObject<USoundAttenuation>(this);
 Spatial->Attenuation.bSpatialize=true;
 Spatial->Attenuation.bAttenuate=true;
 Spatial->Attenuation.AttenuationShapeExtents=FVector(200,0,0);
 Spatial->Attenuation.FalloffDistance=1500;
 for(const TCHAR* Key:{TEXT("clock_chime"),TEXT("knock_three"),TEXT("door_open_creaky"),TEXT("heartbeat_fast"),TEXT("whisper_behind"),TEXT("clock_tick_tock_01")}){
  const FString Path=FString(TEXT("/Game/Archive/game/audio/sfx/"))+Key;
  if(FPackageName::DoesPackageExist(Path)){
   if(auto Sound=LoadObject<USoundBase>(nullptr,*(Path+TEXT(".")+Key))) Sounds.Add(FName(Key),Sound);
  }
 }
 State=NewObject<UShopSave>(this);
 SetActorLocation(State->Position,false,nullptr,ETeleportType::TeleportPhysics);
 auto Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto Box=[&](FVector P,FVector S,bool Body=false){
 auto A=Body?static_cast<AActor*>(this):GetWorld()->SpawnActor<AActor>();
 auto M=NewObject<UStaticMeshComponent>(A);
 if(Body){M->SetupAttachment(GetRootComponent());M->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
 else A->SetRootComponent(M);
 M->SetStaticMesh(Cube); M->SetRelativeLocation(P); M->SetRelativeScale3D(S); M->RegisterComponent();
 return A;
 };
 Box({400,0,-10},{20,14,0.2});
 Box({400,0,410},{20,14,0.2});
 for(int i:{-1,1}){
 Box({400,i*700.,200},{20,.2,4});
 Box({950,i*220.,85},{.7,2.7,1.7});
 Box({400,i*390.,200},{.2,6.2,4});
 }
 Box({-600,0,200},{.2,14,4}); Box({1400,0,200},{.2,14,4});
 Door=Box({400,0,195},{.18,1.6,3.9});
 Box({0,0,10},{.44,.32,.78},true); Box({0,0,65},{.31,.3,.33},true);
 for(int i:{-1,1}) Box({0,i*12.,-53},{.18,.2,.7},true);
 Box({100,-460,50},{3,.8,1}); Box({100,-460,104},{.45,.3,.08});
 Box({100,460,72},{.5,.4,1.44}); Box({100,460,163},{.34,.34,.34});
 for(int i=-1;i<=1;++i) Box({-520,i*360.,75},{.6,.7,1.5});
 Box({820,0,60},{.8,1.5,1.2});
 Box({1350,0,120},{.2,1.6,2.4});
 for(int i=0;i<2;i++){
 auto A=GetWorld()->SpawnActor<AActor>();
 auto L=NewObject<UPointLightComponent>(A); A->SetRootComponent(L);
 L->SetWorldLocation({i*900.,0,320}); L->SetLightColor(i?FLinearColor(1,.12,.04):FLinearColor(.35,.58,1));
 L->SetIntensity(1600); L->SetAttenuationRadius(950); L->RegisterComponent(); Light=L;
 }
}
void AShopPawn::Save(const FString& Slot){
 State->Position=GetActorLocation();
 Message=UGameplayStatics::SaveGameToSlot(State,SlotPrefix+Slot,0)?TEXT("Saved"):TEXT("Save failed"); Notice=2;
}
void AShopPawn::Load(const FString& Slot){
 auto S=Cast<UShopSave>(UGameplayStatics::LoadGameFromSlot(SlotPrefix+Slot,0));
 if(!S){Message=TEXT("Slot unavailable"); Notice=2;return;}
 State=S; Panel=Dial=0; Timer=0;
 SetActorLocation(S->Position,false,nullptr,ETeleportType::TeleportPhysics);
}
void AShopPawn::Tick(float Dt){
 Super::Tick(Dt);
 auto C=Cast<APlayerController>(GetController()); if(!C||!State)return;
 auto Hit=[C](FKey K){return C->WasInputKeyJustPressed(K);};
 auto Axis=[C](FKey K){return C->GetInputAnalogKeyState(K);};
 bool Use=Hit(EKeys::E)||Hit(EKeys::Gamepad_FaceButton_Bottom)||Hit(EKeys::Enter);
 bool Back=Hit(EKeys::Escape)||Hit(EKeys::Gamepad_FaceButton_Right);
 bool Alt=Hit(EKeys::Gamepad_FaceButton_Left);
 Notice-=Dt;
 Door->SetActorLocation({400,0,(State->Stage==2||State->Stage==3)?650.:195.});
 if(Panel==1){
 if(Use){State=NewObject<UShopSave>(this);SetActorLocation(State->Position);Panel=2;Dial=0;Timer=0;C->SetControlRotation(FRotator::ZeroRotator);}
 else if(Hit(EKeys::C)||Alt)Load(TEXT("HSII_auto"));
 else if(Hit(EKeys::S)||Hit(EKeys::Gamepad_FaceButton_Top))Panel=3;
 return;}
 if(Panel==3){
 auto G=UGameUserSettings::GetGameUserSettings();
 if(Use){G->SetOverallScalabilityLevel((G->GetOverallScalabilityLevel()+1)%4);G->ApplySettings(false);}
 if(Alt||Hit(EKeys::F))Steady=!Steady;
 if(Hit(EKeys::V)||Hit(EKeys::Gamepad_FaceButton_Top))Volume=Volume>=1.f?0.f:Volume+0.25f;
 if(Back){Panel=1;}
 return;}
 if(Panel==2||Panel==6){if(Use){Panel=Panel==2?0:1;if(!Panel)Save(TEXT("HSII_auto"));}return;}
 if(Panel==5){if(Use){Load(TEXT("HSII_auto"));} if(Back){Panel=1;} return;}
 if(Panel==4){
 if(Back){Panel=0;return;}
 for(int i=0;i<26;i++){FString Letter=FString::Chr(TCHAR('A'+i));if(Hit(FKey(FName(*Letter)))&&Typed.Len()<32)Typed+=Letter;}
 if(Hit(EKeys::BackSpace)&&Typed.Len())Typed.LeftChopInline(1);
 if(Hit(EKeys::Enter)||Hit(EKeys::Gamepad_FaceButton_Bottom)||Alt){
 State->Trust=(Alt||Typed.Contains(TEXT("HIDE")))?-1:1;
 State->Stage=4;Panel=0;Save(TEXT("HSII_auto"));
 Message=State->Trust>0?TEXT("Keeper: I can hold it back for longer."):TEXT("Keeper: Then you go alone.");Notice=4;}
 return;}
 if(Back){Panel=1;return;}
 NextNoise-=Dt;
 if(NextNoise<=0){
  const bool Close=State->Stage==3||FMath::RandBool();
  Cue(Close?TEXT("whisper_behind"):TEXT("knock_three"),Close?GetActorLocation()-GetActorForwardVector()*230:FVector(400,0,140));
  NextNoise=FMath::FRandRange(16.f,34.f);
 }
 if(Hit(EKeys::F5)&&State->Stage!=3)Save(TEXT("HSII_manual"));
 if(Hit(EKeys::F9)){Load(TEXT("HSII_manual"));return;}
 if(Hit(EKeys::F)||Hit(EKeys::Gamepad_FaceButton_Top))Torch->ToggleVisibility();
 AddControllerYawInput(Axis(EKeys::MouseX)+Dt*100*Axis(EKeys::Gamepad_RightX));
 AddControllerPitchInput(-Axis(EKeys::MouseY)-Dt*75*Axis(EKeys::Gamepad_RightY));
 AddMovementInput(GetActorForwardVector(),C->IsInputKeyDown(EKeys::W)-C->IsInputKeyDown(EKeys::S)+Axis(EKeys::Gamepad_LeftY));
 AddMovementInput(GetActorRightVector(),C->IsInputKeyDown(EKeys::D)-C->IsInputKeyDown(EKeys::A)+Axis(EKeys::Gamepad_LeftX));
 auto Near=[this](double X,double Y){return FVector::Dist2D(GetActorLocation(),FVector(X,Y,0))<190;};
 Prompt=TEXT("Look left for the blue card");
 int32& Step=State->Stage;
 if(Step==0&&Near(100,-460)){Prompt=TEXT("E   Inspect handwritten price card");if(Use){Step=1;Save(TEXT("HSII_auto"));}}
 else if(Step==1){
 Prompt=TEXT("Find the keeper opposite the counter");
 if(Near(100,460)){Prompt=TEXT("E   Talk to keeper");if(Use){Typed.Empty();Panel=4;}}}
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
 if(Use){if(ShopRules::Unlock(Step,Dial)){Step=3;Cue(TEXT("heartbeat_fast"),GetActorLocation());Timer=ShopRules::Seconds(State->Trust);}
 else {Message=TEXT("The room echoes the wrong number.");Notice=2;}}}}
 else if(Step==3){
 Timer-=Dt;Prompt=FString::Printf(TEXT("Reach the far exit!  %.1f"),Timer);
 if(ShopRules::Outcome(Timer,false,State->Trust)<0){Panel=5;return;}
 if(Near(1350,0)){Prompt=TEXT("E   Leave");if(Use)Panel=6;}}
 Light->SetIntensity(Step==3&&!Steady?800+650*FMath::Sin(GetWorld()->GetTimeSeconds()*3):1600);
}
void AShopHUD::DrawHUD(){
 Super::DrawHUD();
 auto P=Cast<AShopPawn>(GetOwningPawn());if(!P||!P->State||!Canvas)return;
 FString T=P->Prompt;
 switch(P->Panel){
 case 1:T=TEXT("HS OF DEATH II    /    NON-CANON TEST\n\nEnter / A   New game     C / X   Continue     S / Y   Settings");break;
 case 2:T=TEXT("4:06     /     The corner shop\nThere is a corner shop forty-one doors from my flat.\n\nEnter / A   Enter shop");break;
 case 3:T=FString::Printf(TEXT("Enter / A   Quality %d     F / X   Steady lights %s     Esc / B   Back\nV / Y   Sound %d%%"),UGameUserSettings::GetGameUserSettings()->GetOverallScalabilityLevel(),P->Steady?TEXT("ON"):TEXT("OFF"),FMath::RoundToInt(P->Volume*100));break;
 case 4:T=TEXT("Keeper: What did you find?\nType HIDE to conceal the card or describe it to share.\nEnter / A   Submit     X   Hide\n> ")+P->Typed;break;
 case 5:T=TEXT("The room closes.    Enter / A   Retry     Esc / B   Menu");break;
 case 6:T=ShopRules::Outcome(P->Timer,true,P->State->Trust)==2?TEXT("Two sets of footsteps outside.    Enter / A   Menu"):TEXT("Only your footsteps.    Enter / A   Menu");break;
 default:T+=TEXT("\nWASD / sticks   Move & look    F / Y   Light    F5 / F9   Save / load");
 if(P->State->Stage)T+=TEXT("\nEvidence    Blue card   4:06");
 }
 if(P->Notice>0)T+=TEXT("\n")+P->Message;
 float Y=Canvas->SizeY*(P->Panel?.32f:.70f);
 DrawRect(FLinearColor(0,0,0,.85f),0,Y,Canvas->SizeX,Canvas->SizeY-Y);
 DrawText(T,FLinearColor(.93f,.85f,.7f),35,Y+20,GEngine->GetMediumFont(),FMath::Clamp(Canvas->SizeX/1100.f,.75f,2.f));
}
