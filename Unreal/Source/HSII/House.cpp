// THE HOUSE: the Visage-style mode. One house on three floors that turns against the player.
// Sanity drains in the dark; light, candles and pills hold it. A director picks the next event from the
// player's sanity and where they are; below 20 sanity the thing in the house hunts. Saves only at candles.
#include "Shop.h"
#include "RoomAging.h"
#include "ShopRules.h"
#include "Sound/SoundBase.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SpotLightComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Components/TextRenderComponent.h"

int32 AShopPawn::RoomAt(const FVector& P) const{
 for(int32 i=0;i<Rooms.Num();++i)
  if(Rooms[i].Box.IsInsideOrOn(P)||(Rooms[i].Box2.IsValid&&Rooms[i].Box2.IsInsideOrOn(P)))return i;
 return -1;
}
void FHouseRoom::SetOn(bool On){
 if(Lamp)Lamp->SetVisibility(On);
 for(auto* L:Extra)if(L)L->SetVisibility(On);
 for(auto* M:Shades)if(M)M->SetVectorParameterValue(TEXT("Glow"),On?FLinearColor(1.6f,1.1f,.6f):FLinearColor::Black);
}
bool AShopPawn::RoomLit(int32 i) const{
 return State&&Rooms.IsValidIndex(i)&&State->Power&&!Haunting&&(State->LightsOn>>i&1)&&!(State->DeadBulbs>>i&1);
}
bool AShopPawn::Lit(const FVector& P) const{
 if(RoomLit(RoomAt(P)))return true;
 for(const FVector& C:Candles)if(FVector::Dist(C,P)<260)return true;
 return false;
}

float AShopPawn::HeartPulse() const{
 if(!State||!State->House||State->Sanity>=35)return 0.f;
 return FMath::Exp(-FMath::Max(0.f,.6f+State->Sanity/20.f-HeartClock)*9.f);
}

static const TCHAR* const HistEndings[]={TEXT("Free"),TEXT("Justice"),TEXT("Framed"),TEXT("Fin"),TEXT("Dream"),TEXT("Execution")};
static const TCHAR* const HistSchool[]={TEXT("Jeremy"),TEXT("John"),TEXT("Sam"),TEXT("Willow")};
static const TCHAR* const HistFestival[]={TEXT("Emma"),TEXT("Sandra")};

static void HistoryLost(UShopSave* S,bool RandomCauses){
 S->Lost.Reset();S->LostCause.Reset();
 for(const TCHAR* N:HistSchool)if(S->School!=N)S->Lost.Add(N);
 for(const TCHAR* N:HistFestival)if(S->Festival!=N)S->Lost.Add(N);
 for(int32 i=0;i<S->Lost.Num();++i)S->LostCause.Add(RandomCauses?FMath::RandRange(0,2):i%3);
}

// The phones Ace can carry. None of these brands exist.
struct FPhoneModel{const TCHAR* Name;const TCHAR* Line;float Light,Cone,Drain;};
static const FPhoneModel Phones[]={
 {TEXT("Corvid 7"),TEXT("a bright, narrow beam; an ordinary battery"),1.f,38.f,1.f},
 {TEXT("Ostrel S"),TEXT("a wide beam that fills a room; drinks its battery"),.8f,54.f,1.4f},
 {TEXT("Halden Mini"),TEXT("a dim beam; the battery lasts"),.62f,36.f,.6f},
 {TEXT("Bramble Flip"),TEXT("an old flip phone: a weak little light, a battery for days"),.42f,30.f,.35f},
};

void AShopPawn::ApplyPhone(){
 if(!State)return;
 const FPhoneModel& M=Phones[FMath::Clamp(State->Handset,0,int32(UE_ARRAY_COUNT(Phones))-1)];
 PhoneLight=M.Light;PhoneDrain=M.Drain;
 Torch->SetOuterConeAngle(M.Cone);Torch->SetInnerConeAngle(M.Cone*.45f);
 if(Handheld&&HandBody>=0&&PhoneBodies.IsValidIndex(State->Handset))Handheld->SetMaterial(HandBody,PhoneBodies[State->Handset]);
}

// ---- Guilt: the house changes while Ace isn't looking ------------------------------------------------------
// The rooms the lost are written into, in the order of State->Lost, and what each failure says.
static const int32 GuiltRooms[]={3,2,10,9,1,11};
// Where on each room's far wall: clear of the windows (x 700) and the kitchen clock; in the dining room, over the painting.
static const double GuiltX[]={430,-50,390,-60,-640,-200};
// What the dead write, over and over, by how Ace failed them; and the line that is there when he looks again.
static const TCHAR* GuiltLines[4][2]={
 {TEXT("I WAITED"),TEXT("WHERE WERE YOU")},
 {TEXT("YOU CHOSE THEM"),TEXT("WHY NOT ME")},
 {TEXT("YOU WERE WRONG"),TEXT("YOU SAID IT WAS SAFE")},
 {TEXT("SAY MY NAME"),TEXT("DO YOU REMEMBER ME")},
};
static const TCHAR* GuiltLate[4]={TEXT("YOU ARE STILL DECIDING"),TEXT("STAY WITH US"),TEXT("WRONG AGAIN"),TEXT("WE REMEMBER YOU")};
static const TCHAR* GuiltRead[]={
 TEXT("{0} waited for you. You were still deciding."),
 TEXT("{0} heard you run to someone else."),
 TEXT("{0} trusted your answer."),
 TEXT("You can't remember how {0} died. The house can."),
};

AActor* AShopPawn::ScrawlActor(const FVector& At,const FRotator& Rot){
 AActor* A=GetWorld()->SpawnActor<AActor>();
 auto* Root=NewObject<USceneComponent>(A);A->SetRootComponent(Root);
 Root->SetWorldLocationAndRotation(At,Rot);Root->RegisterComponent();
 A->SetActorHiddenInGame(true);HouseActors.Add(A);
 return A;
}

UTextRenderComponent* AShopPawn::ScrawlText(AActor* A,const FString& Text,const FVector& Local,float Roll,float Size,FColor Color){
 // TextRender faces the actor's +X (into the room); local Y runs along the wall, Z up it.
 auto* T=NewObject<UTextRenderComponent>(A);T->SetupAttachment(A->GetRootComponent());
 T->SetText(FText::FromString(Text));T->SetTextRenderColor(Color);T->SetWorldSize(Size);
 T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
 T->SetRelativeLocationAndRotation(Local,FRotator(0,0,Roll));T->SetCastShadow(false);T->RegisterComponent();
 return T;
}

void AShopPawn::BuildGuilt(){
 for(AActor* A:GuiltActors)if(A){HouseActors.Remove(A);A->Destroy();}
 GuiltActors.Reset();GuiltWalls.Reset();
 if(!HallLampKept&&Rooms.IsValidIndex(0)&&Rooms[0].Lamp){HallLampColor=Rooms[0].Lamp->GetLightColor();HallLampKept=true;}
 GuiltFor=FString::Join(State->Lost,TEXT("|"))+FString::FromInt(State->LostCause.Num());
 for(int32 k=0;k<State->Lost.Num()&&k<int32(UE_ARRAY_COUNT(GuiltRooms));++k){
  FGuiltWall G;G.Room=GuiltRooms[k];G.Name=State->Lost[k];
  G.Cause=State->LostCause.IsValidIndex(k)?FMath::Clamp(State->LostCause[k],0,3):3;
  if(!Rooms.IsValidIndex(G.Room))continue;
  const FBox& B=Rooms[G.Room].Box;
  // The far wall of the room: +Y rooms face -Y, the office faces +Y.
  const bool North=B.GetCenter().Y>HouseY;
  G.At=FVector(GuiltX[k],North?B.Max.Y-13:B.Min.Y+13,B.Min.Z+215);
  AActor* A=ScrawlActor(G.At,FRotator(0,North?-90.f:90.f,0));
  FRandomStream R(406+k*31+G.Cause);
  auto Ink=[&](int32 Lo,int32 Hi){const int32 V=R.RandRange(Lo,Hi);return FColor(V,V/7,V/9);};
  // The same words, dozens of times, in every size and slant, crowding the wall.
  const float NameW=G.Name.Len()*24.f;
  for(int32 i=0;i<30;++i){
   FVector P(0,R.FRandRange(-115,115),R.FRandRange(-105,95));
   if(FMath::Abs(P.Z-25)<30&&FMath::Abs(P.Y)<NameW*.6f)P.Z+=P.Z>25?32:-32;
   ScrawlText(A,GuiltLines[G.Cause][i%2],P,R.FRandRange(-14,14),R.FRandRange(6.5f,14.f),Ink(9,22));
  }
  // The name, gone over twice, and running.
  ScrawlText(A,G.Name.ToUpper(),FVector(.3,0,25),-3,44,Ink(24,28));
  ScrawlText(A,G.Name.ToUpper(),FVector(.5,2,23),-1.5f,44,Ink(14,18));
  if(GuiltCube&&GuiltPaint)for(int32 d=0;d<11;++d){
   auto* M=NewObject<UStaticMeshComponent>(A);M->SetupAttachment(A->GetRootComponent());
   M->SetStaticMesh(GuiltCube);M->SetMaterial(0,GuiltPaint);M->SetCastShadow(false);M->bVisibleInRayTracing=false;M->SetReceivesDecals(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   const float Len=R.FRandRange(6,48),W=R.FRandRange(.5f,1.4f);
   M->SetRelativeLocation(FVector(.2,R.FRandRange(-NameW*.45f,NameW*.45f),6-Len*.5f));M->SetRelativeScale3D(FVector(.003,W/100,Len/100));
   M->RegisterComponent();
  }
  G.Late=ScrawlText(A,GuiltLate[G.Cause],FVector(.6,0,-62),5,30,FColor(64,6,4));G.Late->SetVisibility(false);
  G.Actor=A;GuiltActors.Add(A);GuiltWalls.Add(G);
 }
 if(!HallScrawl){
  // STAY, across the hall floor, read by anyone walking toward the front door.
  HallScrawl=ScrawlActor(FVector(-150,HouseY,3),FRotator(90,0,0));
  ScrawlText(HallScrawl,TEXT("STAY"),FVector(0,0,0),-4,95,FColor(46,6,5));
  ScrawlText(HallScrawl,TEXT("STAY"),FVector(.4,3,-2),-2,95,FColor(32,4,3));
 }
}

void AShopPawn::ApplyGuilt(bool Force){
 // Bring the house in line with State->Loops. Force writes every wall due at once (loading a save, tests).
 if(!State)return;
 if(GuiltFor!=FString::Join(State->Lost,TEXT("|"))+FString::FromInt(State->LostCause.Num()))BuildGuilt();
 for(int32 k=0;k<GuiltWalls.Num();++k)if(GuiltWalls[k].Actor){
  FGuiltWall& G=GuiltWalls[k];
  const bool Due=State->Loops>k;
  if(!Due){G.Written=G.Away=G.LateShown=false;if(G.Late)G.Late->SetVisibility(false);}
  else if(Force)G.Written=true;
  G.Actor->SetActorHiddenInGame(!G.Written||RoomLit(G.Room));
 }
 // The hall: pictures hang crooked after one loop, the lamp turns the color of a wound after three, then STAY.
 for(int32 i=0;i<HallFrames.Num();++i)if(HallFrames[i]&&HallFrameRot.IsValidIndex(i))
  HallFrames[i]->SetActorRotation(HallFrameRot[i]+FRotator(0,0,State->Loops>=1?(i%2?7.f:-5.f):0.f));
 if(Rooms.IsValidIndex(0)&&Rooms[0].Lamp)Rooms[0].Lamp->SetLightColor(State->Loops>=3?FLinearColor(1.f,.32f,.24f):HallLampColor);
 if(HallScrawl)HallScrawl->SetActorHiddenInGame(State->Loops<4);
}

void AShopPawn::TickGuilt(const FVector& Me,const FVector& Eye,const FVector& Gaze){
 if(!State)return;
 if(GuiltFor!=FString::Join(State->Lost,TEXT("|"))+FString::FromInt(State->LostCause.Num()))ApplyGuilt(true);
 // The writing is only there in the dark: switch the light on and the wall is clean.
 for(const FGuiltWall& G:GuiltWalls)if(G.Actor){const bool Hide=!G.Written||RoomLit(G.Room);if(G.Actor->IsHidden()!=Hide)G.Actor->SetActorHiddenInGame(Hide);}
 if(GuiltPaused)return;
 const int32 Here=RoomAt(Me);
 // Leaving the hall is a loop. The next wall is written while Ace's back is turned.
 if(GuiltHere==0&&Here>=0&&Here!=0&&Here!=7){++State->Loops;HallRang=false;ApplyGuilt();}
 if(Here>=0)GuiltHere=Here;
 for(int32 k=0;k<GuiltWalls.Num();++k){
  FGuiltWall& G=GuiltWalls[k];
  if(!G.Actor||State->Loops<=k)continue;
  if(!G.Written){if(Here!=G.Room)G.Written=true;continue;}
  if(Here!=G.Room||RoomLit(G.Room))continue;
  const float Look=FVector::DotProduct(Gaze,(G.At-Eye).GetSafeNormal());
  const bool Reading=Look>.93f&&FVector::Dist(Eye,G.At)<700;
  // Reading it: once per person.
  if(!(State->Noticed&(1<<k))){
   if(!Reading)continue;
   State->Noticed|=1<<k;
   Caption=FString::Format(GuiltRead[G.Cause],{G.Name});CaptionTime=4.f;
   Cue(G.Cause==0?TEXT("clock_tick_tock_01"):TEXT("whisper_found"),G.At,.8f);
   State->Sanity=FMath::Max(0.f,State->Sanity-4.f);State->Rot=FMath::Min(1.f,State->Rot+.01f);
   continue;
  }
  // Looking away, then back: there is a line that was not there before, and someone behind him.
  if(Look<.2f)G.Away=true;
  if(G.Away&&!G.LateShown&&Reading){
   G.LateShown=true;if(G.Late)G.Late->SetVisibility(true);
   Cue(TEXT("whisper_found"),Eye-Gaze*140.f,1.f);Caption=TEXT("[Something whispers your name, right behind you]");CaptionTime=3.f;
   State->Sanity=FMath::Max(0.f,State->Sanity-6.f);
  }
 }
 // Two loops in, a phone rings in the hall. Ace's own is silent.
 if(Here==0&&State->Loops>=2&&!HallRang){HallRang=true;Cue(TEXT("cellphone_ring"),FVector(600,HouseY,120),.7f);Caption=TEXT("[A phone rings in the hall. Yours is silent.]");CaptionTime=3.f;}
}

void AShopPawn::HistoryDefault(bool Random){
 if(!State)return;
 // Never played: a fixed history (the Free ending; Willow and Emma lived). Surprise me: all of it at random, kept from the player.
 State->Ending=Random?HistEndings[FMath::RandRange(0,4)]:TEXT("Free");
 State->School=Random?HistSchool[FMath::RandRange(0,3)]:TEXT("Willow");
 State->Festival=Random?HistFestival[FMath::RandRange(0,1)]:TEXT("Emma");
 State->HistoryHidden=Random;
 HistoryLost(State,Random);
 FillStoryVars();
}

TArray<FString> AShopPawn::HistoryOptions(FString& Question) const{
 TArray<FString> O;
 switch(HistStep){
  case 1: Question=TEXT("Which ending did you reach in HS of Death?");
   O={TEXT("Free  -  Ace is outside; the man is still out there."),TEXT("Justice  -  a partial print gives the investigation a foothold."),
      TEXT("Framed  -  Ace's invented evidence damaged the case."),TEXT("Fin  -  Ace finishes another telling, one room still left out."),
      TEXT("What a Dream  -  Ace doubts parts of his memory, not the deaths."),TEXT("Execution  -  Ace is serving life without parole.")};break;
  case 2: Question=TEXT("Who survived the school?");for(const TCHAR* N:HistSchool)O.Add(N);break;
  case 3: Question=TEXT("Who survived the festival?");for(const TCHAR* N:HistFestival)O.Add(N);break;
  case PhoneStep: Question=TEXT("Which phone is in your hand?");
   for(const FPhoneModel& M:Phones)O.Add(FString::Printf(TEXT("%s  -  %s."),M.Name,M.Line));break;
  default:
   if(State&&State->Lost.IsValidIndex(HistStep-4)){
    Question=FString::Printf(TEXT("How did %s die?"),*State->Lost[HistStep-4]);
    O={TEXT("I took too long."),TEXT("I went to someone else."),TEXT("I made a mistake."),TEXT("I don't remember.")};
   }
 }
 return O;
}

bool AShopPawn::HistoryPick(int32 Index){
 if(!State)return true;
 if(HistStep==PhoneStep){State->Handset=FMath::Clamp(Index,0,int32(UE_ARRAY_COUNT(Phones))-1);ApplyPhone();return true;}
 if(HistStep==1)State->Ending=HistEndings[FMath::Clamp(Index,0,5)];
 else if(HistStep==2)State->School=HistSchool[FMath::Clamp(Index,0,3)];
 else if(HistStep==3){State->Festival=HistFestival[FMath::Clamp(Index,0,1)];HistoryLost(State,true);}
 else if(State->LostCause.IsValidIndex(HistStep-4)&&Index<3)State->LostCause[HistStep-4]=Index;
 State->HistoryHidden=false;
 ++HistStep;
 const bool Done=HistStep>=4+State->Lost.Num();
 if(Done)FillStoryVars();
 return Done;
}

void AShopPawn::FillStoryVars(){
 if(!State)return;
 Story.Vars.Add(TEXT("prior_ending"),State->Ending);
 Story.Vars.Add(TEXT("survivor"),State->School);
 Story.Vars.Add(TEXT("festival_survivor"),State->Festival);
 Story.Vars.Add(TEXT("festival_full"),State->Festival==TEXT("Sandra")?TEXT("Sandra Whitcombe"):State->Festival);
 Story.Vars.Add(TEXT("listener"),TEXT("Ryan"));
 Story.Vars.Add(TEXT("lead_name"),State->Ending==TEXT("Execution")?TEXT("Ryan"):TEXT("Ace"));
 Story.Vars.Add(TEXT("corrected"),State->Ending!=TEXT("Framed")?TEXT("True"):TEXT("False"));
 Story.Vars.Add(TEXT("corroborated"),State->Ending!=TEXT("Dream")?TEXT("True"):TEXT("False"));
 if(!Story.Vars.Contains(TEXT("composure")))Story.Vars.Add(TEXT("composure"),TEXT("100"));
 // Who was lost and how: "lost" is |Jeremy|Sam|..., and cause_<Name> is slow / other / mistake.
 FString Lost=TEXT("|");
 static const TCHAR* const Causes[]={TEXT("slow"),TEXT("other"),TEXT("mistake")};
 for(int32 i=0;i<State->Lost.Num();++i){
  Lost+=State->Lost[i]+TEXT("|");
  Story.Vars.Add(TEXT("cause_")+State->Lost[i],Causes[FMath::Clamp(State->LostCause.IsValidIndex(i)?State->LostCause[i]:0,0,2)]);
 }
 Story.Vars.Add(TEXT("lost"),Lost);
}

void AShopPawn::ApplyRot(){
 if(!State)return;
 const float R=FMath::Clamp(State->Rot,0.f,1.f);
 // Clean wallpaper at first; by the end it is brown, sooty and the damp has spread everywhere.
 const FLinearColor Aged(1.f-.38f*R,1.f-.4f*R,1.f-.5f*R);
 for(int32 i=0;i<RotWalls.Num();++i)if(RotWalls[i])RotWalls[i]->SetVectorParameterValue(TEXT("Tint"),i<2?RotWallTint[i]*Aged:FMath::Lerp(RoomFinishes[i-2].Fresh,RoomFinishes[i-2].Old,FMath::SmoothStep(RoomFinishes[i-2].Onset,1.f,R)));
 for(int32 i=0;i<RotDecals.Num();++i)if(RotDecals[i])RotDecals[i]->SetScalarParameterValue(TEXT("Opacity"),RotDecalOpacity[i]*(RotStart[i]<0?.45f+1.6f*R:1.55f*FMath::SmoothStep(RotStart[i],RotStart[i]+.2f,R)));
 RotApplied=R;
}

void AShopPawn::StartHouse(){
 State->Chapter=1;State->MemoryStep=0;
 State->House=true;State->Sanity=100;State->Battery=100;State->Pills=0;State->Spares=0;State->BoxOpen=false;State->Rot=0;State->Loops=0;State->Noticed=0;State->Power=true;
 State->Answered=State->FuseReset=State->Ended=false;State->Taken.Reset();State->LightsOn=0;State->DeadBulbs=0;
 // 4:06. You wake in the bedroom upstairs. The phone is ringing in the hall below.
 State->Position=FVector(650,HouseY+250,432);State->Yaw=-120;
 DirectorClock=35;SinceHunt=999;LungeCooldown=60;RingClock=1;FuseClock=EndClock=0;Events=0;LastEvent=-1;
 Dice.Initialize(406);
 for(auto& D:HDoors){D.Target=D.Open=(D.Hinge.Z>200?(D.Hinge.X>0&&D.Hinge.Y>HouseY):D.Hinge.Y>HouseY)?1.f:0.f;}
 ApplyHouse();
}

void AShopPawn::ApplyHouse(){
 // Bring the world in line with the save: lights, items, no hunt in progress, the player out of hiding.
 LockDigits=LockCount=Wheel=0;BoxEntry.Empty();BoxWheel=0;
 ApplyPhone();
 GuiltHere=-1;HallRang=false;ApplyGuilt(true);
 SearchRooms.Reset();ListenClock=-1;ListenCooldown=0;HuntedRooms=0;WasAlert=false;
 if(Haunting)EndHaunt(false);
 if(HideIndex>=0)Hide(-1);
 for(int32 i=0;i<Rooms.Num();++i)Rooms[i].SetOn(RoomLit(i));
 for(auto& I:Items)if(I.Actor)I.Actor->SetActorHiddenInGame(State->Taken.Contains(I.Id)||(I.Id==TEXT("key")&&!State->BoxOpen));
 if(LockLid)LockLid->SetActorHiddenInGame(State->BoxOpen);
 ApplyRot();
 if(Peeker)Peeker->SetActorHiddenInGame(true);
 ResetEvents();
 SetActorLocation(State->Position,false,nullptr,ETeleportType::TeleportPhysics);
 if(auto C=Cast<APlayerController>(GetController()))C->SetControlRotation(FRotator(0,State->Yaw,0));
 Torch->SetVisibility(State->Battery>0&&Torch->IsVisible());
}

FString AShopPawn::Journal() const{
 if(State->Chapter==2)return TEXT("ACT TWO   /   THE PAPERWORK\nA number on the back of a returned letter has an address. On the street: the door with the drying board, twice, and the door with the returned letter. Then the school.");
 if(State->Chapter==3){
  FString T3=TEXT("ACT TWO   /   THE PAPERWORK\nRead the photograph at the back of the library. Reverse the order of the three sounds in the corner shop.");
  if(State->MemoryStep>=6)T3+=TEXT("\nThe envelope is still sealed. At night, go back to the last door on the street.");
  return T3;
 }
 if(State->Chapter==4)return TEXT("ACT THREE   /   THE KEEPING\nThe keeper. The tape. The grant.\nThe front door: when it was kept. Quarter, then year.");
 FString T=TEXT("JOURNAL");
 if(!State->Answered)T+=TEXT("\n-  4:06. The phone is ringing downstairs. Nobody else is home.");
 else if(!State->FuseReset)T+=TEXT("\n-  The power went the moment I put the phone down. The fuse box is in the basement.");
 else if(!State->Ended){
  T+=TEXT("\n-  The voice wants three things in the bedroom drawer:");
  for(const TCHAR* Id:{TEXT("photo"),TEXT("card"),TEXT("key")}){
   const FHouseItem* I=Items.FindByPredicate([Id](const FHouseItem& X){return X.Id==Id;});
   if(I)T+=FString::Printf(TEXT("\n     %s  the %s"),State->Taken.Contains(Id)?TEXT("[x]"):TEXT("[  ]"),*I->Name);
  }
 }
 // What you carry.
 T+=TEXT("\n\nCARRYING");
 T+=FString::Printf(TEXT("\n-  %s phone, %d%% charged"),Phones[FMath::Clamp(State->Handset,0,int32(UE_ARRAY_COUNT(Phones))-1)].Name,FMath::RoundToInt(State->Battery));
 T+=FString::Printf(TEXT("\n-  pills  x%d"),State->Pills);
 T+=FString::Printf(TEXT("\n-  battery packs  x%d  (of 3)"),State->Spares);
 for(const TCHAR* Id:{TEXT("photo"),TEXT("card"),TEXT("key")}){
  const FHouseItem* I=Items.FindByPredicate([Id](const FHouseItem& X){return X.Id==Id;});
  if(I&&State->Taken.Contains(Id))T+=TEXT("\n-  the ")+I->Name;
 }
 T+=TEXT("\n\nQ / LB   take pills     R / RB   swap in a battery     F / Y   flashlight (hold: overload)     E / A   use");
 T+=TEXT("\nCandles are the only safe places. Rest by one to save.");
 return T;
}

void AShopPawn::Hide(int32 Index){
 if(Index<0){
  if(HideIndex>=0){
   const FHideSpot& H=HideSpots[HideIndex];
   SetActorLocation(H.Enter,false,nullptr,ETeleportType::TeleportPhysics);
   Cue(TEXT("door_open_creaky"),H.Inside,1.4f);
  }
  HideIndex=-1;Hidden=false;SetActorEnableCollision(true);GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  return;
 }
 const FHideSpot& H=HideSpots[Index];
 HideIndex=Index;Hidden=true;BreathHeld=0;Gasping=false;
 SetActorEnableCollision(false);GetCharacterMovement()->DisableMovement();
 SetActorLocation(H.Inside-FVector(0,0,0),false,nullptr,ETeleportType::TeleportPhysics);
 if(auto C=Cast<APlayerController>(GetController()))C->SetControlRotation(FRotator(0,H.Yaw,0));
 Cue(TEXT("door_close"),H.Inside,1.5f);
}

void AShopPawn::DirectorEvent(int32 Kind){
 const FVector Me=GetActorLocation();
 const FVector Back=-GetActorForwardVector();
 const int32 Here=RoomAt(Me);
 ++Events;LastEvent=Kind;
 auto Hurt=[this](float N){State->Sanity=FMath::Max(0.f,State->Sanity-N);};
 switch(Kind){
  case 0:{ // A knock from another floor.
   const double Z=Me.Z>200?0.:340.;
   Cue(TEXT("knock_three"),FVector(Me.X+Dice.FRandRange(-500,500),HouseY,Z+150));Hurt(2);break;}
  case 1:{ // Footsteps overhead, or below.
   Cue(TEXT("footsteps_slow"),FVector(Me.X,Me.Y,Me.Z+(Me.Z>200?-300:300)));Caption=TEXT("[Footsteps above you]");Hurt(3);break;}
  case 2:{ // The nearest open door slams.
   FHouseDoor* Best=nullptr;double D=1400;
   for(auto& Leaf:HDoors)if(Leaf.Target>.5f&&FVector::Dist(Leaf.Hinge,Me)<D){D=FVector::Dist(Leaf.Hinge,Me);Best=&Leaf;}
   if(Best){Best->Target=0;Best->Speed=22;Cue(TEXT("door_close"),Best->Hinge+FVector(0,0,120),.8f);Caption=TEXT("[A door slams]");Hurt(5);}
   else{Cue(TEXT("thud_01"),Me+Back*400);Caption=TEXT("[Something heavy falls]");Hurt(4);}
   break;}
  case 3: // The light in this room stutters.
   if(Rooms.IsValidIndex(Here)){Rooms[Here].Flicker=2.2f;Cue(TEXT("static_burst"),Rooms[Here].Lamp->GetComponentLocation(),.6f);Caption=TEXT("[The light buzzes]");}
   Hurt(3);break;
  case 4: // Something whispers right behind you.
   Whisper(TEXT("ambient"),Me+Back*70+FVector(0,0,60));Hurt(6);break;
  case 5: // The bulb here blows, for good.
   if(RoomLit(Here)){State->DeadBulbs|=1<<Here;Cue(TEXT("glass_break_01"),Rooms[Here].Lamp->GetComponentLocation());Caption=TEXT("[The bulb bursts]");Hurt(8);}
   else{Whisper(TEXT("ambient"),Me+Back*120);Hurt(5);}
   break;
  case 6: // The fuse trips. Every light in the house dies until someone goes down to the basement.
   if(State->Power){State->Power=false;Cue(TEXT("thud_01"),FuseAt+FVector(0,0,180),.7f);Caption=TEXT("[A clunk under the floor. The power is out]");Hurt(6);}
   break;
  case 7:{ // A figure at the edge of the light. It is gone when you look straight at it.
   const FVector Ahead=GetActorForwardVector().RotateAngleAxis(Dice.FRandRange(25.f,40.f)*(Dice.FRand()<.5f?-1:1),FVector::UpVector);
   FHitResult H;FCollisionQueryParams Q(TEXT("Peek"),false);Q.AddIgnoredActor(this);
   const FVector From=Me+FVector(0,0,40);
   const bool Blocked=GetWorld()->LineTraceSingleByChannel(H,From,From+Ahead*900,ECC_Visibility,Q);
   const double Dist=Blocked?H.Distance-60:840;
   if(Dist>250&&Peeker){
    FVector At=Me+Ahead*Dist;At.Z=Me.Z-92;
    Peeker->SetActorLocationAndRotation(At,(Me-At).GetSafeNormal2D().Rotation());Peeker->SetActorHiddenInGame(false);PeekClock=3.f;
   }else{Cue(TEXT("breathing"),Me+Back*90);Hurt(4);}
   break;}
  case 9:
   Cue(TEXT("static_burst"),FVector(-575,HouseY+556,102),1.25f);
   Caption=TEXT("[A radio crackles in the kitchen]");Rooms[1].Flicker=2;Hurt(3);break;
  case 10:
   Cue(TEXT("chair_squeaky"),Me+Back*125+FVector(0,0,130),.7f);
   Cue(TEXT("footsteps_slow"),Me+Back*125+FVector(0,0,60),.45f);
   Caption=TEXT("[Something scrabbles inside the wall]");Hurt(4);break;
  case 8: // It is in your face.
   LungeCooldown=90;Scare();Hurt(15);break;
  case 11: // The television in the living room switches itself on to a blank channel.
   if(HouseTvScreen&&HouseTvClock<=0){
    HouseTvScreen->SetActorHiddenInGame(false);HouseTvLight->SetIntensity(900);HouseTvClock=7;
    Cue(TEXT("static_burst"),HouseTvScreen->GetActorLocation(),.85f);Caption=TEXT("[The television switches itself on]");Hurt(5);
   }else{Cue(TEXT("knock_three"),Me+Back*300);Hurt(2);}
   break;
  case 12:{ // A picture comes off the wall, on your floor if one is still hanging there.
   int32 Pick=-1;
   for(int32 i=0;i<Frames.Num();++i)if(FrameFall[i]<0&&(Pick<0||FMath::Abs(FrameFloor[i]-(Me.Z-92))<100))Pick=i;
   if(Pick>=0){FrameFall[Pick]=0;Hurt(5);}
   else{Cue(TEXT("thud_01"),Me+Back*400);Caption=TEXT("[Something heavy falls]");Hurt(4);}
   break;}
  case 13: // Behind you, in the mirror only. Elsewhere, water drips upstairs and a whisper follows.
   if(MirrorFigure&&Here==8){
    FVector At=Me+(Me-MirrorAt).GetSafeNormal2D()*110;At.Z=Me.Z-92;
    At.Y+=43; // Keep the apparition visible over the reflected shoulder.
    MirrorFigure->SetActorLocationAndRotation(At,FRotator(0,180,0));MirrorFigure->SetActorHiddenInGame(false);
    if(MirrorGlow)MirrorGlow->SetIntensity(140);
    MirrorClock=6;MirrorSeen=false;Hurt(3);
   }else{Whisper(TEXT("ambient"),Me+Back*90);Hurt(5);}
   break;
  case 14:{ // The study doorway is gone. Only while you are not looking at it, and never with you inside.
   const FVector Doorway=FVector(-200,HouseY-100,110);
   const bool Looking=FVector::DotProduct(GetControlRotation().Vector(),(Doorway-Me).GetSafeNormal())>.35f;
   if(DoorPlug&&DoorGone<=0&&Here!=5&&!Looking&&HDoors.IsValidIndex(4)){
    HDoors[4].Leaf->SetActorHiddenInGame(true);HDoors[4].Leaf->SetActorEnableCollision(false);
    DoorPlug->SetActorHiddenInGame(false);DoorPlug->SetActorEnableCollision(true);DoorGone=45;
    Cue(TEXT("chair_squeaky"),Doorway,.45f);Caption=TEXT("[Wood groans somewhere downstairs]");Hurt(3);
   }else{Cue(TEXT("footsteps_slow"),Me+Back*200,.8f);Hurt(3);}
   break;}
 }
}

int32 AShopPawn::PickEvent(int32 Tier){
 static const TArray<int32> Pool[]={{0,1,3,9,1,11,12},{0,1,2,3,4,9,10,11,12,13},{2,3,4,5,6,7,10,12,13,14},{4,5,7,8,2,10,13,14}};
 const auto& P=Pool[FMath::Clamp(Tier,0,3)];
 int32 Kind=P[0];
 for(int32 Try=0;Try<8;++Try){
  Kind=P[Dice.RandRange(0,P.Num()-1)];
  if(Kind==8&&LungeCooldown>0)Kind=7;
  if(Kind==6&&!State->FuseReset)Kind=3;
  if(!Recent.Contains(Kind))break;
 }
 Recent.Add(Kind);if(Recent.Num()>3)Recent.RemoveAt(0);
 return Kind;
}

void AShopPawn::ResetEvents(){
 HouseTvClock=0;MirrorClock=0;DoorGone=0;Recent.Reset();
 if(HouseTvScreen)HouseTvScreen->SetActorHiddenInGame(true);
 if(HouseTvLight)HouseTvLight->SetIntensity(0);
 for(int32 i=0;i<Frames.Num();++i){FrameFall[i]=-1;if(Frames[i])Frames[i]->SetActorTransform(FrameRest[i]);}
 if(MirrorFigure)MirrorFigure->SetActorHiddenInGame(true);
 if(MirrorGlow)MirrorGlow->SetIntensity(0);
 if(DoorPlug){DoorPlug->SetActorHiddenInGame(true);DoorPlug->SetActorEnableCollision(false);}
 if(HDoors.IsValidIndex(4)&&HDoors[4].Leaf){HDoors[4].Leaf->SetActorHiddenInGame(false);HDoors[4].Leaf->SetActorEnableCollision(true);}
}

void AShopPawn::TickEvents(float Dt,const FVector& Eye,const FVector& Gaze){
 auto Facing=[&](const FVector& At){return FVector::DotProduct(Gaze,(At-Eye).GetSafeNormal());};
 if(HouseTvClock>0){
  HouseTvClock-=Dt;
  if(HouseTvLight)HouseTvLight->SetIntensity(HouseTvClock<=0?0.f:Steady?700.f:500.f+400.f*FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds()*17)));
  if(HouseTvClock<=0&&HouseTvScreen)HouseTvScreen->SetActorHiddenInGame(true);
 }
 for(int32 i=0;i<Frames.Num();++i){
  if(FrameFall[i]<0||FrameFall[i]>=1||!Frames[i])continue;
  const float Before=FrameFall[i];
  FrameFall[i]=FMath::Min(1.f,FrameFall[i]+Dt/.55f);
  const float T=FrameFall[i]*FrameFall[i];
  const FTransform& R=FrameRest[i];
  const FVector Hang=R.GetLocation();
  // Slide down the wall, kick out at the base and settle leaning back against it, face down at an angle.
  const FVector End(Hang.X,Hang.Y-22,FrameFloor[i]+R.GetScale3D().Z*50*.82);
  Frames[i]->SetActorLocationAndRotation(FMath::Lerp(Hang,End,T),FRotator(0,0,-35*T));
  if(Before<.05f&&FrameFall[i]>=.05f){Cue(TEXT("chair_squeaky"),Hang,1.6f);Caption=TEXT("[A nail gives]");}
  if(FrameFall[i]>=1){Cue(TEXT("glass_break_01"),End);Caption=TEXT("[A picture smashes on the floor]");}
 }
 const bool InBathroom=RoomAt(Eye-FVector(0,0,64))==8&&Panel==0;
 if(MirrorCam&&MirrorCam->bCaptureEveryFrame!=InBathroom)MirrorCam->bCaptureEveryFrame=InBathroom;
 if(Reflection&&MirrorCam){
  Reflection->SetActorHiddenInGame(!InBathroom);
  if(InBathroom){
   const float Time=GetWorld()->GetTimeSeconds();
   const float Dist=FMath::Max(55.f,float(Eye.X-MirrorAt.X));
   MirrorCam->FOVAngle=FMath::Clamp(float(2.*FMath::RadiansToDegrees(FMath::Atan(35./Dist))),12.f,65.f);
   const float Alarm=MirrorSeen&&MirrorClock>0?1.f:Haunting?.82f:.46f*(1.f-State->Sanity/100.f);
   ReflectionFear=FMath::FInterpTo(ReflectionFear,Alarm,Dt,Alarm>ReflectionFear?10.f:2.f);
   const float Blink=FMath::Clamp(FMath::Abs(FMath::Fmod(Time,3.81f)-.12f)/.095f,.04f,1.f);
   const float Aperture=Blink*(.8f+.55f*ReflectionFear);
   const FRotator Look=Gaze.Rotation();
   Reflection->SetActorLocationAndRotation(Eye,FRotator(-Look.Pitch,Look.Yaw-180.,0));
   for(int32 K=0;K<ReflectionEyes.Num();++K){
    FVector S=ReflectionEyes[K]->GetRelativeScale3D();
    S.Z=(K%3==2?.0043:.021)*Aperture;
    ReflectionEyes[K]->SetRelativeScale3D(S);
    if(K%3==2)ReflectionEyes[K]->SetVisibility(Blink>.45f);
   }
   for(int32 K=0;K<2;++K){
    const int Sign=K?1:-1;
    ReflectionBrows[K]->SetRelativeLocationAndRotation({-9,Sign*3.7,2.65+ReflectionFear*1.7},
      FRotator(0,0,Sign*(3.+ReflectionFear*22.)));
   }
   ReflectionMouth->SetRelativeScale3D({.01,.04-.009*ReflectionFear,
    .0045+ReflectionFear*(.028+.004*FMath::Sin(Time*6.f))});
  }else ReflectionFear=0;
 }
 if(MirrorClock>0&&MirrorFigure){
  MirrorClock-=Dt;
  if(!MirrorSeen&&Facing(MirrorAt)>.85f){
   MirrorSeen=true;MirrorClock=FMath::Min(MirrorClock,1.1f);
   Cue(TEXT("stinger_braam"),MirrorAt);State->Sanity=FMath::Max(0.f,State->Sanity-10);
  }
  // Turning round finds nothing.
  if(MirrorClock<=0||(MirrorSeen&&Facing(MirrorFigure->GetActorLocation()+FVector(0,0,150))>.7f)){
   MirrorFigure->SetActorHiddenInGame(true);MirrorClock=0;if(MirrorGlow)MirrorGlow->SetIntensity(0);
  }
 }
 if(DoorGone>0){
  DoorGone-=Dt;
  const FVector Doorway=FVector(-200,HouseY-100,110);
  if(DoorGone<=0&&Facing(Doorway)>.35f&&FVector::Dist(Eye,Doorway)<1200)DoorGone=1; // never in sight
  else if(DoorGone<=0){
   DoorPlug->SetActorHiddenInGame(true);DoorPlug->SetActorEnableCollision(false);
   HDoors[4].Leaf->SetActorHiddenInGame(false);HDoors[4].Leaf->SetActorEnableCollision(true);
  }
 }
}

// Each branch runs from a room through its threshold to the centre of its hall.
// Join the two branches on the same floor, or via the common stair junction.
void AShopPawn::PlanHunt(int32 From,int32 To){
 HuntPath.Reset();HuntDestination=To;
 if(From==To||!Rooms.IsValidIndex(From)||!Rooms.IsValidIndex(To))return;
 auto Floor=[](int32 R){return R==13?-1:R>=7?1:0;};
 auto Branch=[&](int32 R,bool CrossFloor){
  TArray<FVector> Points;
  auto Add=[&](double X,double Y,double Z){Points.Add(FVector(X,HouseY+Y,Z));};
  const int32 F=Floor(R);
  const int32 DoorIndex=R>=1&&R<=5?R-1:R>=8&&R<=11?R-3:-1;
  if(HDoors.IsValidIndex(DoorIndex)){
   const auto& H=HDoors[DoorIndex].Hinge;
   const double X=H.X+43;
   Add(X,H.Y>HouseY?180:-180,H.Z);Add(X,0,H.Z);
  }
  if(R==12){Add(380,-450,340);Add(150,-450,340);}
  if(R==12||R==7)Add(150,0,340);
  if(R==6)Add(150,-130,0);
  if(CrossFloor){
   if(F==1){Add(150,-210,340);Add(290,-210,340);Add(800,-210,0);Add(800,0,0);}
   if(F==-1){Add(690,-500,-340);Add(610,-500,-340);Add(100,-500,0);Add(60,-500,0);Add(60,0,0);}
   if(F==0&&R==6)Add(150,0,0);
  }else if(R==6)Add(150,0,0);
  return Points;
 };
 const bool Cross=Floor(From)!=Floor(To);
 HuntPath=Branch(From,Cross);
 const auto In=Branch(To,Cross);
 for(int32 i=In.Num()-1;i>=0;--i)HuntPath.Add(In[i]);
}
void AShopPawn::StartHaunt(){
 HuntDestination=-1;HuntPath.Reset();HuntStep=0;
 if(Ghost)Ghost->SetActorHiddenInGame(true);
 Haunting=true;HauntClock=0;Chasing=false;HeardClock=0;StunClock=-1;
 SearchRooms.Reset();SearchLinger=0;ListenClock=-1;ListenCooldown=0;HuntedRooms=0;WasAlert=false;
 // The hunter routes through the study doorway: a plastered-over door comes back first.
 if(DoorGone>0&&DoorPlug&&HDoors.IsValidIndex(4)){DoorGone=0;DoorPlug->SetActorHiddenInGame(true);DoorPlug->SetActorEnableCollision(false);HDoors[4].Leaf->SetActorHiddenInGame(false);HDoors[4].Leaf->SetActorEnableCollision(true);}
 for(auto& R:Rooms)R.SetOn(false);
 Whisper(TEXT("haunt"),GetActorLocation()-GetActorForwardVector()*100);WasChasing=false;
 Message=TEXT("Every light in the house goes out at once.");Notice=3;
}
void AShopPawn::EndHaunt(bool Survived){
 Haunting=false;Chasing=false;SinceHunt=0;
 if(Ghost){Ghost->SetActorHiddenInGame(true);Ghost->SetActorLocation(FVector(0,HouseY,-5000));}
 ListenClock=-1;SearchRooms.Reset();
 if(Survived&&State){
  State->Sanity=FMath::Min(100.f,State->Sanity+15);Whisper(TEXT("survived"),GetActorLocation()+FVector(0,0,300));
  // The rooms it walked through stay dark until you switch them back on.
  const bool Darkened=(State->LightsOn&HuntedRooms)!=0;
  State->LightsOn&=~HuntedRooms;
  Message=Darkened?TEXT("It's gone. Every room it walked through is dark."):TEXT("It's gone. For now.");Notice=3;
 }
 HuntedRooms=0;
}

void AShopPawn::TickHouse(float Dt,APlayerController* C,bool Use){
 auto Hit=[C](FKey K){return C->WasInputKeyJustPressed(K);};
 const FVector Me=GetActorLocation();
 const FVector Eye=Me+FVector(0,0,64);
 const FVector Gaze=C->GetControlRotation().Vector();
 // The house rots while Ace stays in it: fully, in about twenty-five minutes of play.
 if(Panel==0){State->Rot=FMath::Min(1.f,State->Rot+Dt/1500.f);if(FMath::Abs(State->Rot-RotApplied)>.01f)ApplyRot();}
 if(Panel==0)TickGuilt(Me,Eye,Gaze);
 auto Facing=[&](const FVector& At){return FVector::DotProduct(Gaze,(At-Eye).GetSafeNormal());};
 auto Near=[&](const FVector& At,double R){return FVector::Dist2D(Me,At)<R&&FMath::Abs(Me.Z-At.Z)<200;};
 const float Speed=GetVelocity().Size2D();
 const bool Running=C->IsInputKeyDown(EKeys::LeftShift)||C->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick);
 HousePrompt.Empty();
 Prompt.Empty();

 // Doors swing toward their target; a slam is fast.
 for(auto& D:HDoors){
  if(FMath::IsNearlyEqual(D.Open,D.Target,.001f)){D.Speed=4;continue;}
  D.Open=FMath::FInterpConstantTo(D.Open,D.Target,Dt,D.Speed*.35f);
  if(D.Leaf)D.Leaf->SetActorRotation(FRotator(0,D.Closed+D.Swing*D.Open,0));
 }

 // The phone torch runs on battery. It stutters when nearly flat.
 if(Torch->IsVisible()&&TorchBurst<=0){
  State->Battery=ShopRules::Battery(State->Battery,true,Dt*PhoneDrain);
  Torch->SetIntensity((State->Battery<15&&!Steady&&FMath::Sin(GetWorld()->GetTimeSeconds()*23)>.6f?1300.f:7800.f)*PhoneLight);
  if(State->Battery<=0){Torch->SetVisibility(false);Message=TEXT("The phone dies in your hand.");Notice=2.5f;}
 }
 if(Torch->IsVisible()&&State->Battery<=0)Torch->SetVisibility(false);

 // Sanity.
 const bool Bright=Lit(Me);
 State->Sanity=ShopRules::SanityStep(State->Sanity,Bright,Torch->IsVisible()||Hidden,Dt);
 const float Fear=1.f-State->Sanity/100.f, Calm=Steady?.4f:1.f;
 auto& PP=View->PostProcessSettings;
 PP.AutoExposureBias=Torch->IsVisible()?-.7f:-1.6f;
 PP.VignetteIntensity=.48f+Fear*.48f*Calm;
 PP.FilmGrainIntensity=.22f+Fear*.6f*Calm;
 PP.SceneFringeIntensity=.35f+(Fear>.55f?(Fear-.55f)*9.f*Calm:0.f);
 PP.bOverride_ColorSaturation=true;
 const float Sat=1.f-Fear*.65f;PP.ColorSaturation=FVector4(Sat,Sat,Sat,1);
 // At low sanity the edges of the view close in with each heartbeat and the colour drains toward a sick, cold cast.
 PP.VignetteIntensity+=(Steady?0.f:HeartPulse())*.35f;
 const float Cold=FMath::Pow(Fear,1.5f)*Calm;
 PP.bOverride_SceneColorTint=true;PP.SceneColorTint=FLinearColor(1.f-.17f*Cold,1.f-.03f*Cold,1.f-.09f*Cold);
 HeartClock-=Dt;
 if(State->Sanity<35&&HeartClock<=0){
  Cue(State->Sanity<15?TEXT("heartbeat_fast"):TEXT("heartbeat_slow"),Eye);
  HeartClock=.6f+State->Sanity/20.f;
 }

 // Room lights: on, powered, bulb alive, no hunt; a stutter when the director flickers them.
 for(int32 i=0;i<Rooms.Num();++i){
  auto& R=Rooms[i];R.Flicker=FMath::Max(0.f,R.Flicker-Dt);
  const bool On=RoomLit(i)&&(R.Flicker<=0||Steady||FMath::Sin(GetWorld()->GetTimeSeconds()*37+i)>.2f);
  if(R.Lamp&&R.Lamp->IsVisible()!=On)R.SetOn(On);
 }

 TickEvents(Dt,Eye,Gaze);
 if(State->Chapter>1){
  for(int32 i=0;i<2&&HDoors.IsValidIndex(i);++i)HDoors[i].Target=1;
  TickMemory(C,Use);return;
 }

 // The landline rings until it is answered.
 if(!State->Answered){RingClock-=Dt;if(RingClock<=0){Cue(TEXT("cellphone_ring"),PhoneAt+FVector(0,0,90));RingClock=4.f;}}
 if(FuseClock>0){FuseClock-=Dt;if(FuseClock<=0){DirectorEvent(6);Message=TEXT("Everything goes dark. The fuse box is in the basement.");Notice=5;}}
 if(EndClock>0){EndClock-=Dt;if(EndClock<=0){Scare();Panel=6;return;}}

 // Pills.
 if(Hit(EKeys::Q)||Hit(EKeys::Gamepad_LeftShoulder)){
  if(State->Pills>0){--State->Pills;State->Sanity=ShopRules::Pills(State->Sanity);Message=TEXT("You dry-swallow two pills. Your hands steady.");Notice=2.5f;}
  else{Message=TEXT("No pills left.");Notice=1.5f;}
 }

 // A spare battery pack, swapped in by hand.
 if(Hit(EKeys::R)||Hit(EKeys::Gamepad_RightShoulder)){
  if(State->Spares<=0){Message=TEXT("No battery packs.");Notice=1.5f;}
  else if(State->Battery>=95){Message=TEXT("The phone is nearly full.");Notice=1.5f;}
  else{--State->Spares;State->Battery=FMath::Min(100.f,State->Battery+50.f);Message=FString::Printf(TEXT("You swap in a battery pack. %d left."),State->Spares);Notice=2;Cue(TEXT("click"),Eye);}
 }

 // Interactions, nearest purpose first.
 bool Done=false;
 auto Offer=[&](const FString& Text)->bool{if(Done)return false;HousePrompt=Text;Done=true;return Use;};
 if(Hidden){
  if(Offer(TEXT("E  leave the closet        hold RMB  hold your breath")))Hide(-1);
 }else{
  for(int32 i=0;i<HideSpots.Num()&&!Done;++i)
   if(Near(HideSpots[i].Enter,85)&&Facing(HideSpots[i].Inside+FVector(0,0,40))>.5f&&Offer(TEXT("E  hide in the closet"))){Hide(i);return;}
  // The lockbox: four wheels. Type the digits, or turn a wheel with Up / Down and confirm with E.
  if(!State->BoxOpen&&!Done&&Near(LockboxAt,130)&&Facing(LockboxAt)>.5f){
   Done=true;
   static const FKey DigitKeys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
   int32 Entered=-1;
   for(int32 d=0;d<10;++d)if(Hit(DigitKeys[d]))Entered=d;
   if(Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up))BoxWheel=(BoxWheel+1)%10;
   if(Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down))BoxWheel=(BoxWheel+9)%10;
   if(Use)Entered=BoxWheel;
   if(Entered>=0){
    BoxEntry.AppendInt(Entered);BoxWheel=0;Cue(TEXT("clock_tick_tock_01"),LockboxAt);
    if(BoxEntry.Len()==4){
     if(BoxEntry==TEXT("0406")){
      State->BoxOpen=true;if(LockLid)LockLid->SetActorHiddenInGame(true);
      for(auto& K:Items)if(K.Id==TEXT("key")&&K.Actor)K.Actor->SetActorHiddenInGame(false);
      Cue(TEXT("thud_01"),LockboxAt,1.3f);Message=TEXT("The wheels catch and the lid springs. The meter key is inside.");Notice=3;
     }else{
      State->Sanity=FMath::Max(0.f,State->Sanity-2);State->Rot=FMath::Min(1.f,State->Rot+.02f);Cue(TEXT("door_close"),LockboxAt,1.6f);
      Message=TEXT("The wheels spin back to zero.");Notice=2;
     }
     BoxEntry.Empty();
    }
   }
   if(!State->BoxOpen)HousePrompt=FString::Printf(TEXT("A steel cash box. Scratched into the lid:  WHEN IT CALLS\n%s[%d]%s     0-9, or Up / Down and E"),
    *BoxEntry,BoxWheel,*FString::ChrN(3-BoxEntry.Len(),TEXT('_')));
  }
  for(auto& I:Items){
   if(Done||State->Taken.Contains(I.Id)||!Near(I.Pos,120)||Facing(I.Pos)<.6f)continue;
   if(I.Id==TEXT("key")&&!State->BoxOpen)continue;
   if(I.Kind==1&&State->Spares>=3){Offer(TEXT("Your pockets are full of battery packs."));continue;}
   if(Offer(TEXT("E  take the ")+I.Name)){
    State->Taken.Add(I.Id);if(I.Actor)I.Actor->SetActorHiddenInGame(true);
    if(I.Kind==0){++State->Pills;Message=TEXT("Pills. Q to take them.");}
    else if(I.Kind==1){++State->Spares;Message=TEXT("A battery pack. R to swap it into the phone.");}
    else Message=FString::Printf(TEXT("The %s. It is warm, as if someone has been holding it."),*I.Name);
    Notice=2.5f;Cue(TEXT("click"),I.Pos);
    // Story order: the photograph opens the account (Act 1), the blue card is the corner shop.
    if(I.Id==TEXT("photo")&&PlayScene(TEXT("s_kitchen")))return;
    if(I.Id==TEXT("card")&&PlayScene(TEXT("s_corner_shop")))return;
   }
  }
  if(!State->Answered&&Near(PhoneAt,150)&&Offer(TEXT("E  answer the phone"))){
   State->Answered=true;FuseClock=1.2f;
   if(!PlayScene(TEXT("hs2_frame"))){Message=TEXT("4:06. Four rings, then a voice you almost know: \"Three things, in the drawer upstairs.\"");Notice=6;}
   return;
  }
  if(!State->Power&&Near(FuseAt,150)&&Offer(TEXT("E  reset the fuse"))){
   State->Power=true;Cue(TEXT("thud_01"),FuseAt+FVector(0,0,180),1.2f);
   if(!State->FuseReset){State->FuseReset=true;Message=TEXT("The house hums back to life. The photograph, the blue card, the meter key. The drawer upstairs.");Notice=6;}
   else{Message=TEXT("The lights come back.");Notice=2;}
  }
  if(State->FuseReset&&!State->Ended&&Near(DrawerAt,140)){
   const bool All=State->Taken.Contains(TEXT("photo"))&&State->Taken.Contains(TEXT("card"))&&State->Taken.Contains(TEXT("key"));
   if(!All)Offer(TEXT("The drawer is empty. It is waiting for three things."));
   else if(Offer(TEXT("E  put them in the drawer"))){
    State->Ended=true;EndClock=2.5f;Cue(TEXT("cellphone_ring"),PhoneAt+FVector(0,0,90));
    Message=TEXT("You close the drawer. Downstairs, the phone starts to ring again.");Notice=4;
    PlayScene(TEXT("s_drawer"));
    return;
   }
  }
  for(const FVector& Candle:Candles)if(Near(Candle,150)&&Offer(TEXT("E  rest by the candle (save)"))){
   State->Yaw=C->GetControlRotation().Yaw;Save(TEXT("HSII_auto"));Message=TEXT("Saved. The flame steadies your breathing.");Notice=2.5f;
  }
  for(int32 i=0;i<Rooms.Num()&&!Done;++i){
   if(!Near(Rooms[i].Switch,110)||Facing(Rooms[i].Switch)<.3f)continue;
   if(Offer(FString::Printf(TEXT("E  light switch (%s)"),*Rooms[i].Name))){
    State->LightsOn^=1<<i;Cue(TEXT("click"),Rooms[i].Switch);
    if(State->LightsOn>>i&1){
     if(!State->Power){Message=TEXT("Nothing. The power is out.");Notice=2;}
     else if(State->DeadBulbs>>i&1){Message=TEXT("Click. The bulb is dead.");Notice=2;}
    }
   }
  }
  // Doors: the one you are looking at, within reach.
  FHouseDoor* Best=nullptr;double BestDot=.55;
  for(auto& D:HDoors){
   const FVector Mid=D.Hinge+FRotator(0,D.Closed+D.Swing*D.Open,0).RotateVector(FVector(0,43,110));
   if(!Near(Mid,170))continue;
   const double Dot=Facing(Mid);if(Dot>BestDot){BestDot=Dot;Best=&D;}
  }
  if(Best&&Offer(Best->Target>.5f?TEXT("E  close the door"):TEXT("E  open the door"))){
   Best->Target=Best->Target>.5f?0.f:1.f;Best->Speed=4;
   Cue(Best->Target>.5f?TEXT("door_open_creaky"):TEXT("door_close"),Best->Hinge+FVector(0,0,110),Best->Target>.5f?1.f:1.4f);
  }
  if(Near(FVector(820,HouseY,0),130)&&Offer(TEXT("The front door will not open.")))Cue(TEXT("knock_three"),FVector(860,HouseY,150),.6f);
 }

 // The figure at the edge of your sight.
 if(Peeker&&!Peeker->IsHidden()){
  PeekClock-=Dt;
  if(Facing(Peeker->GetActorLocation()+FVector(0,0,180))>.96f){
   Peeker->SetActorHiddenInGame(true);State->Sanity=FMath::Max(0.f,State->Sanity-10);
   Cue(TEXT("stinger_braam"),Peeker->GetActorLocation()+FVector(0,0,150));
  }else if(PeekClock<=0)Peeker->SetActorHiddenInGame(true);
 }

 // The director: what happens next depends on how frightened you are.
 SinceHunt+=Dt;LungeCooldown-=Dt;
 const int32 Tier=ShopRules::Tier(State->Sanity);
 if(DirectorOn&&!Haunting&&!State->Ended&&State->Answered){
  DirectorClock-=Dt;
  if(State->FuseReset&&ShopRules::HuntStarts(State->Sanity,SinceHunt)){StartHaunt();}
  else if(DirectorClock<=0){
   DirectorEvent(PickEvent(Tier));
   DirectorClock=ShopRules::DirectorGap(Tier)*Dice.FRandRange(.7f,1.3f);
  }
 }

 // Holding your breath in hiding: six seconds, then a gasp that carries.
 const bool Holding=Hidden&&!Gasping&&(C->IsInputKeyDown(EKeys::RightMouseButton)||C->IsInputKeyDown(EKeys::Gamepad_LeftTrigger));
 BreathHeld=Holding?BreathHeld+Dt:FMath::Max(0.f,BreathHeld-Dt*1.5f);
 float Burst=0.f;
 if(Holding&&ShopRules::BreathLeft(BreathHeld)<=0){Gasping=true;Burst=800.f;Cue(TEXT("breathing"),Me,1.3f);Message=TEXT("You gasp for air.");Notice=2;}
 if(Gasping&&BreathHeld<1.f)Gasping=false;

 // The hunt. Three seconds of dark, then it comes for you. Follow the hall and open doors before passing through.
 if(Haunting&&Ghost){
  HauntClock+=Dt;
  if(HauntClock>=3.f){
   if(Ghost->IsHidden()){
    FVector Spawn=Me;double Far=0;
    for(const auto& R:Rooms){
     const FVector P=R.Box.GetCenter();
     if(FMath::Abs(P.Z-Me.Z)>250)continue;
     const double D=FVector::Dist2D(P,Me);
     if(D>Far&&D<1300){Far=D;Spawn=P;}
    }
    Spawn.Z=Me.Z-92;if(Far<300)Spawn=FVector(Me.X>0?-640:640,HouseY+280,-340);
    Ghost->SetActorLocation(Spawn);Ghost->SetActorHiddenInGame(false);
   }
   const FVector GP=Ghost->GetActorLocation();
   const FVector Feet=Me-FVector(0,0,92);
   const float Gap=FVector::Dist(GP,Feet);
   if(StunClock>=0){StunClock+=Dt;if(!ShopRules::Stunned(StunClock))StunClock=-1;}
   if(ShopRules::Heard(FMath::Max(Burst,ShopRules::Noise(Hidden,Holding,Running,Speed>30)),Gap)){LastHeard=Feet;HeardClock=2.f;}
   HeardClock-=Dt;
   bool Sees=false;
   if(!Hidden&&Gap<1100){
    FHitResult H;FCollisionQueryParams Q(TEXT("Sight"),false);Q.AddIgnoredActor(Ghost);Q.AddIgnoredActor(this);
    Sees=!GetWorld()->LineTraceSingleByChannel(H,GP+FVector(0,0,200),Eye,ECC_Visibility,Q);
   }
   if(Sees){Chasing=true;LastHeard=Feet;HeardClock=2.f;}else if(HeardClock<=0)Chasing=false;
   const bool Alert=Chasing||HeardClock>0;
   const int32 Here=RoomAt(GP+FVector(0,0,92));
   if(Rooms.IsValidIndex(Here))HuntedRooms|=1<<Here;
   // Lost you: search the three rooms nearest where it last heard you, lingering in each, before it drifts back.
   if(WasAlert&&!Alert){
    SearchRooms.Reset();SearchLinger=0;
    TArray<TPair<double,int32>> ByDistance;
    for(int32 i=0;i<Rooms.Num();++i){
     const FVector Centre=Rooms[i].Box.GetCenter();
     if(FMath::Abs(Centre.Z-LastHeard.Z-92)<250)ByDistance.Add({FVector::Dist2D(Centre,LastHeard),i});
    }
    ByDistance.Sort([](const TPair<double,int32>& First,const TPair<double,int32>& Second){return First.Key<Second.Key;});
    for(int32 i=0;i<ByDistance.Num()&&SearchRooms.Num()<3;++i)SearchRooms.Add(ByDistance[i].Value);
   }
   WasAlert=Alert;
   if(Alert)SearchRooms.Reset();
   if(!Alert&&SearchRooms.Num()&&Here==SearchRooms[0]&&(SearchLinger+=Dt)>2.5f){SearchRooms.RemoveAt(0);SearchLinger=0;}
   const bool Searching=!Alert&&SearchRooms.Num()>0;
   const int32 Target=Searching?SearchRooms[0]:RoomAt((Alert?LastHeard:Feet)+FVector(0,0,92));
   // Finish the current passage before retargeting, even when the player changes floors.
   while(!HuntPath.IsEmpty()&&FVector::Dist(GP,HuntPath[0])<3)HuntPath.RemoveAt(0);
   if(HuntPath.IsEmpty()&&Rooms.IsValidIndex(Target)&&Here!=Target)PlanHunt(Here,Target);
   const bool Routed=!HuntPath.IsEmpty();
   FVector Goal=Routed?HuntPath[0]:(Alert?LastHeard:Feet);
   if(!Routed&&!Alert&&Rooms.IsValidIndex(Target)){
    const FBox& B=Rooms[Target].Box;
    const FVector Around=Searching?B.GetCenter():Feet;
    Goal.X=FMath::Clamp(Around.X+FMath::Sin(HauntClock*.7f)*250,B.Min.X+45,B.Max.X-45);
    Goal.Y=FMath::Clamp(Around.Y+FMath::Cos(HauntClock*.5f)*250,B.Min.Y+45,B.Max.Y-45);
   }
   // It heard you in here: it stops outside your hiding place and listens. Hold your breath until it moves on.
   ListenCooldown-=Dt;
   if(Hidden&&Alert&&Here==RoomAt(Me)&&Gap<320&&ListenClock<0&&ListenCooldown<=0&&StunClock<0){
    ListenClock=0;Message=TEXT("It stops right outside. Hold your breath.");Notice=2.5f;Whisper(TEXT("hidden"),GP+FVector(0,0,190));WhisperClock=0;
   }
   if(ListenClock>=0){
    ListenClock+=Dt;
    if(!Hidden){ListenClock=-1;}
    else if(Gasping||(ListenClock>1.2f&&!Holding)){
     Hide(-1);EndHaunt(false);Whisper(TEXT("death"),Eye);Die(TEXT("It heard you breathing."));return;
    }else if(ListenClock>=3.5f){
     ListenClock=-1;ListenCooldown=10;HeardClock=0;Chasing=false;WasAlert=false;
     SearchRooms.Reset();
     for(int32 i=0;i<Rooms.Num()&&SearchRooms.Num()<2;++i)
      if(i!=Here&&FMath::Abs(Rooms[i].Box.GetCenter().Z-GP.Z-92)<250)SearchRooms.Add(i);
     Message=TEXT("Its steps move away.");Notice=2;
    }
   }
   bool Waiting=false;
   if(StunClock<0&&ListenClock<0){
    for(auto& Leaf:HDoors){
     const FVector Mid=Leaf.Hinge+(Leaf.Closed==0?FVector(0,43,0):FVector(43,0,0));
     if(FVector::Dist(GP,Mid)>105)continue;
     const FVector Normal=Leaf.Closed==0?FVector::ForwardVector:FVector::RightVector;
     if(FVector::DotProduct(GP-Mid,Normal)*FVector::DotProduct(Goal-Mid,Normal)>0)continue;
     if(FMath::PointDistToSegment(Mid,GP,Goal)>42)continue;
     if(Leaf.Target<.5f){
      Leaf.Target=1;Leaf.Speed=6;Cue(TEXT("door_open_creaky"),Mid+FVector(0,0,110));
     }
     Waiting|=Leaf.Open<.85f&&FVector::Dist(GP,Mid)<65;
    }
    const FVector Dir=(Goal-GP).GetSafeNormal();
    const double Move=FMath::Min<double>(FVector::Dist(Goal,GP),ShopRules::GhostSpeed(Alert)*Dt);
    if(!Waiting&&Move>0){
     Ghost->SetActorLocationAndRotation(GP+Dir*Move,FRotator(0,Dir.Rotation().Yaw,0));
     HuntStep-=Dt;
     if(HuntStep<=0){Cue(TEXT("footsteps_slow"),GP,.7f);HuntStep=Alert?1.05f:1.9f;}
    }
   }
   double Remaining=FVector::Dist(GP,Goal);
   for(int32 i=1;i<HuntPath.Num();++i)Remaining+=FVector::Dist(HuntPath[i-1],HuntPath[i]);
   if(Routed)Remaining+=FVector::Dist(HuntPath.Last(),Feet);
   if(Alert&&Remaining<=2*ShopRules::GhostSpeed(true)&&!Hidden){
    Message=TEXT("Footsteps closing in!");Notice=.25f;
   }
   // It talks as it hunts: the moment it sees you, while it closes in, and outside your hiding place.
   WhisperClock+=Dt;
   if(Chasing&&!WasChasing)Whisper(TEXT("spot"),GP+FVector(0,0,200));
   else if(Hidden&&Gap<450&&WhisperClock>7)Whisper(TEXT("hidden"),GP+FVector(0,0,190));
   else if(Alert&&!Hidden&&Gap<900&&WhisperClock>6)Whisper(TEXT("approach"),GP+FVector(0,0,200));
   WasChasing=Chasing;
   StalkerCue-=Dt;
   if(Gap<600&&StalkerCue<=0){Cue(Alert?TEXT("heartbeat_fast"):TEXT("breathing"),Alert?Eye:GP+FVector(0,0,150));StalkerCue=1.3f;}
   if(StunClock<0&&ListenClock<0&&ShopRules::Caught(Gap)&&(Sees||(Hidden&&Gasping&&Here==RoomAt(Me)))){
    if(Hidden)Hide(-1);
    EndHaunt(false);Whisper(TEXT("death"),Eye);Die(TEXT("It found you."));return;
   }
   if(HauntClock>=3.f+ShopRules::HuntLength())EndHaunt(true);
  }
 }
 if(!Done&&Haunting)HousePrompt=Hidden?TEXT("hold RMB  hold your breath"):TEXT("Hide.");
}

// Act Two and Act Three, in story order. The chapters revisit the same places: the house, the
// street, the school library and the corner shop. Each station plays one scene once and moves on;
// a branch inside a scene (label__part) plays on, a jump to another scene ends the station.
// Only scene identifiers enter source control. Draft port: non-canonical until the owner approves.
void AShopPawn::TickMemory(APlayerController* C,bool Use){
  const FVector Me=GetActorLocation();
  const int32 Zone=AreaOf(Me);
  const int32 Chapter=State->Chapter;
  int32& Step=State->MemoryStep;
  auto Near=[&](double X,double Y){return FVector::Dist2D(Me,FVector(X,Y,0))<185;};
  auto Ground=[&](double Z){return FMath::Abs(Me.Z-Z)<100;};
  auto Travel=[&](FVector At,float Yaw){
   GetCharacterMovement()->StopMovementImmediately();
   SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
   C->SetControlRotation(FRotator(0,Yaw,0));Cue(TEXT("door_open_creaky"),At);
   LockDigits=LockCount=Wheel=0;
  };
  auto Hit=[C](FKey K){return C->WasInputKeyJustPressed(K);};
  auto EnterCode=[&](int32 Code,const TCHAR* Clue){
   if(Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up))Wheel=(Wheel+1)%10;
   if(Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down))Wheel=(Wheel+9)%10;
   HousePrompt=FString::Printf(TEXT("%s\n%s [%d]    Up / Down   E / A  confirm"),Clue,
    LockCount?*FString::FromInt(LockDigits):TEXT(""),Wheel);
   if(!Use)return false;
   LockDigits=LockDigits*10+Wheel;Wheel=0;
   Cue(TEXT("clock_tick_tock_01"),Me);
   if(++LockCount<3)return false;
   const bool Correct=LockDigits==Code;
   LockDigits=LockCount=0;
   if(!Correct){Message=TEXT("The lock snaps back.");Notice=2;Cue(TEXT("door_close"),Me);}
   return Correct;
  };
  if(Chapter==4){
   // Act Three: the corner shop, the library, home, the kitchen under the laminate, the letter.
   if(Zone==3){
    if(Step==0){HousePrompt=TEXT("E / A   Leave the shop");if(Use){Step=1;Travel({-450,12000,100},0);PlayScene(TEXT("s_tape"));}}
    else HousePrompt=TEXT("The keeper watches you go.");
   }else if(Zone==2&&Step==1){
    HousePrompt=TEXT("E / A   Take the tape home");
    if(Near(-660,12000)&&Use){Step=2;Travel({650,HouseY+250,432},-120);PlayAtHome(TEXT("s_grant"));}
   }else if(Zone==4){
    if(Step==2&&Near(820,HouseY)&&Ground(92)&&EnterCode(212,TEXT("WHEN IT WAS KEPT   QUARTER / YEAR"))){
     Step=3;Travel({-575,HouseY+320,92},0);PlayScene(TEXT("s_under"));
    }else if(Step==3&&Near(-575,HouseY+320)&&Ground(92)){
     HousePrompt=TEXT("E / A   Put the floor back. Go home.");
     if(Use){Step=4;Travel({650,HouseY+250,432},-120);PlayAtHome(TEXT("s_letter"));}
    }else if(Step==4&&Panel!=11){Panel=6;
    }else if(Step==2)HousePrompt=TEXT("The front door. When it was kept: quarter, then year.");
   }
   return;
  }
  if(Chapter==2){
   if(Zone==4){
    HousePrompt=TEXT("Count cups, books and loose sheets. Take the numbers to the front door.");
    if(Ground(92)&&Near(-575,HouseY+320))HousePrompt=TEXT("Two cups. The dining room is next door.");
    if(Ground(92)&&Near(-50,HouseY+350))HousePrompt=TEXT("Four books, three loose sheets. The cups come first.");
    if(Ground(92)&&Near(820,HouseY)&&EnterCode(243,TEXT("CUPS   /   BOOKS   /   SHEETS"))){Step=0;Travel({-330,-6000,100},0);}
   }else if(Zone==1){
    if(Step<=1&&Near(620,-6000)){
     HousePrompt=Step==0?TEXT("E / A   Knock at the door with the drying board"):TEXT("E / A   Knock again. It is the wrong day for a visit.");
     if(Use){PlayScene(Step==0?TEXT("s_sandra"):TEXT("s_sandra2"));Step=Step==0?1:2;}
    }else if(Step==2&&Near(2350,-6000)){
     HousePrompt=TEXT("E / A   A returned letter on the mat");
     if(Use){PlayScene(TEXT("s_framed_man"));Step=3;}
    }else if(Step>=3&&Near(1390,-5700)){
     HousePrompt=TEXT("E / A   Cross into the library");
     if(Use){State->Chapter=3;Step=4;Travel({-450,12000,100},0);PlayScene(TEXT("s_telling"));}
    }else HousePrompt=Step<2?TEXT("Sandra's door is the third on the left. Then the door with the letter."):TEXT("The school is on the left.");
   }
  }else if(Chapter==3){
   if(Zone==2){
    if(Step==4&&Near(-560,12260)){
     HousePrompt=TEXT("E / A   Turn over the photograph");
     if(Use){Step=5;Cue(TEXT("knock_three"),Me);PlayScene(TEXT("s_rings"));}
    }else if(Step>=5&&Near(-660,12000)){
     HousePrompt=TEXT("Three knocks. One voice. Four rings.\nE / A   Back to the street");
     if(Use){Travel({1390,-5950,100},0);PlayScene(TEXT("s_walk"));}
    }else HousePrompt=TEXT("The photograph is by the entrance.");
   }else if(Zone==1&&Step>=5&&Near(3920,-6000)){
    HousePrompt=Step==7?TEXT("E / A   Leave number nine"):TEXT("E / A   The corner shop");
    if(Step==7&&Use)Panel=6;
    else if(Step<6&&Use)Travel({0,0,100},90);
   }else if(Zone==3&&Step<6&&Near(100,460)&&EnterCode(413,TEXT("Reverse the photograph's sequence"))){
    Step=6;Travel({650,HouseY+250,432},-120);PlayAtHome(TEXT("s_envelope"));
   }else if(Zone==4&&Step==6&&Near(820,HouseY)&&Ground(92)){
    HousePrompt=TEXT("E / A   Night. Go back to the last door");
    if(Use){Step=7;Travel({3920,-6000,92},0);PlayScene(TEXT("s_threshold"));}
   }
  }
}


void AShopPawn::MixHouse(){
 // The house has no ambience: silence, so every real sound lands. Anything left playing is stopped.
 if(FloorTone&&FloorTone->IsPlaying())FloorTone->Stop();
 if(Dread&&Dread->IsPlaying())Dread->Stop();
}

// Lines match Tools/audio/whisper_lines.json; sounds are /Game/Audio2/h2_w_<mood>_<n>.
void AShopPawn::Whisper(const TCHAR* Mood,FVector Where){
 struct FMood{const TCHAR* Name;TArray<const TCHAR*> Lines;};
 static const FMood Moods[]={
  {TEXT("ambient"),{TEXT("You could have saved them."),TEXT("Count them again."),TEXT("Nobody is coming."),TEXT("Still awake?"),TEXT("You let go of them."),TEXT("Say their names.")}},
  {TEXT("haunt"),{TEXT("It's your fault."),TEXT("You were too late."),TEXT("They waited for you."),TEXT("Lights out.")}},
  {TEXT("spot"),{TEXT("I see you."),TEXT("There you are."),TEXT("Found you.")}},
  {TEXT("approach"),{TEXT("Closer."),TEXT("I'm coming."),TEXT("Don't run. You always run.")}},
  {TEXT("hidden"),{TEXT("I can hear you breathing."),TEXT("You can't hide from this."),TEXT("I know you're in here.")}},
  {TEXT("survived"),{TEXT("Next time."),TEXT("Tomorrow, then.")}},
  {TEXT("death"),{TEXT("Too late. Again.")}}};
 const FMood* M=nullptr;
 for(const FMood& X:Moods)if(FCString::Strcmp(X.Name,Mood)==0)M=&X;
 if(!M)return;
 int32& Last=LastLine.FindOrAdd(Mood,-1);
 int32 Pick=Dice.RandRange(0,M->Lines.Num()-1);
 if(M->Lines.Num()>1&&Pick==Last)Pick=(Pick+1)%M->Lines.Num();
 Last=Pick;WhisperClock=0;
 Caption=FString::Printf(TEXT("[Whisper: \"%s\"]"),M->Lines[Pick]);CaptionTime=2.5f;
 const FString Name=FString::Printf(TEXT("h2_w_%s_%d"),Mood,Pick);
 if(Volume>0)
  if(auto S=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Audio2/%s.%s"),*Name,*Name)))
   UGameplayStatics::PlaySoundAtLocation(this,S,Where,Volume,1.f,0.f,Spatial);
}
