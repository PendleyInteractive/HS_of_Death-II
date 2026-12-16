// THE HOUSE: the Visage-style mode. One house on three floors that turns against the player.
// Sanity drains in the dark; light, candles and pills hold it. A director picks the next event from the
// player's sanity and where they are; below 20 sanity the thing in the house hunts. Saves only at candles.
#include "Shop.h"
#include "ShopRules.h"
#include "Sound/SoundBase.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

int32 AShopPawn::RoomAt(const FVector& P) const{
 for(int32 i=0;i<Rooms.Num();++i)
  if(Rooms[i].Box.IsInsideOrOn(P)||(Rooms[i].Box2.IsValid&&Rooms[i].Box2.IsInsideOrOn(P)))return i;
 return -1;
}
bool AShopPawn::RoomLit(int32 i) const{
 return State&&Rooms.IsValidIndex(i)&&State->Power&&!Haunting&&(State->LightsOn>>i&1)&&!(State->DeadBulbs>>i&1);
}
bool AShopPawn::Lit(const FVector& P) const{
 if(RoomLit(RoomAt(P)))return true;
 for(const FVector& C:Candles)if(FVector::Dist(C,P)<260)return true;
 return false;
}

void AShopPawn::StartHouse(){
 State->Chapter=1;State->MemoryStep=0;
 State->House=true;State->Sanity=100;State->Battery=100;State->Pills=0;State->Power=true;
 State->Answered=State->FuseReset=State->Ended=false;State->Taken.Reset();State->LightsOn=0;State->DeadBulbs=0;
 State->Locks=State->FirstHunt=0;State->DrawerOpen=false;State->PlayTime=0;State->ChapterTimes.Reset();RingsHeard=0;
 // 4:06. You wake in the bedroom upstairs. The phone is ringing in the hall below.
 State->Position=FVector(650,HouseY+250,432);State->Yaw=-120;
 DirectorClock=35;SinceHunt=999;LungeCooldown=60;RingClock=1;FuseClock=EndClock=0;Events=0;LastEvent=-1;
 Dice.Initialize(406);
 for(auto& D:HDoors){D.Target=D.Open=(D.Hinge.Z>200?(D.Hinge.X>0&&D.Hinge.Y>HouseY):D.Hinge.Y>HouseY)?1.f:0.f;}
 ApplyHouse();
}

void AShopPawn::ApplyHouse(){
 // Bring the world in line with the save: lights, items, no hunt in progress, the player out of hiding.
 LockDigits=LockCount=Wheel=0;
 // A hunt cut short by a death or a reload is not survived: the first one comes again, a little sooner.
 if(State->FirstHunt==1)State->FirstHunt=0;
 FirstHuntClock=(State->Chapter==1&&State->FuseReset&&State->FirstHunt==0)?12.f:-1.f;
 if(Haunting)EndHaunt(false);
 if(HideIndex>=0)Hide(-1);
 for(int32 i=0;i<Rooms.Num();++i)if(Rooms[i].Lamp)Rooms[i].Lamp->SetVisibility(RoomLit(i));
 for(auto& I:Items)if(I.Actor)I.Actor->SetActorHiddenInGame(State->Taken.Contains(I.Id));
 if(Peeker)Peeker->SetActorHiddenInGame(true);
 SetActorLocation(State->Position,false,nullptr,ETeleportType::TeleportPhysics);
 if(auto C=Cast<APlayerController>(GetController()))C->SetControlRotation(FRotator(0,State->Yaw,0));
 Torch->SetVisibility(State->Battery>0&&Torch->IsVisible());
}

FString AShopPawn::Journal() const{
 if(State->Chapter==2)return FString(TEXT("II   /   THE TABLES\nCount cups in the kitchen, books and loose sheets on the dining table.\nEnter those counts in order at the front door. Find the school on the street."))+TEXT("\n\n")+TimeLine();
 if(State->Chapter==3)return FString(TEXT("III   /   THE ECHO\nRead the photograph at the back of the library.\nReverse the order of the three sounds. Repeat them in the store."))+TEXT("\n\n")+TimeLine();
 FString T=TEXT("JOURNAL");
 if(!State->Answered&&!ShopRules::LocksDone(State->Locks)){
  T+=TEXT("\n-  4:06. The phone rang four times and stopped. Nothing since. Nobody else is home.");
  T+=TEXT("\n-  I will not sleep until I have checked the locks:");
  T+=FString::Printf(TEXT("\n     %s  the front door"),State->Locks&1?TEXT("[x]"):TEXT("[  ]"));
  T+=FString::Printf(TEXT("\n     %s  the kitchen window"),State->Locks&2?TEXT("[x]"):TEXT("[  ]"));
  T+=FString::Printf(TEXT("\n     %s  the cellar hatch, in the basement"),State->Locks&4?TEXT("[x]"):TEXT("[  ]"));
 }
 else if(!State->Answered)T+=TEXT("\n-  Three locks, three checks. Now the phone is ringing again.");
 else if(!State->FuseReset)T+=TEXT("\n-  The power went the moment I put the phone down. The fuse box is in the basement.");
 else if(!State->Ended){
  if(State->FirstHunt<2)T+=TEXT("\n-  The power is back, and something in the house noticed. If it comes: hide, and hold my breath.");
  T+=TEXT("\n-  The voice wants three things in the bedroom drawer:");
  int32 Got=0;
  for(const TCHAR* Id:{TEXT("photo"),TEXT("card"),TEXT("key")}){
   const FHouseItem* I=Items.FindByPredicate([Id](const FHouseItem& X){return X.Id==Id;});
   const bool Has=State->Taken.Contains(Id);Got+=Has;
   if(I)T+=FString::Printf(TEXT("\n     %s  the %s"),Has?TEXT("[x]"):TEXT("[  ]"),*I->Name);
  }
  if(Got==3)T+=TEXT("\n-  Each of them carries one digit. The drawer has a three-digit lock. The phone said 4:06; the digits go in that order.");
 }
 T+=FString::Printf(TEXT("\n\nPills  %d        Phone  %d%%"),State->Pills,FMath::RoundToInt(State->Battery));
 T+=TEXT("\n")+TimeLine();
 T+=TEXT("\nQ / LB   take pills        F / Y   flashlight (hold: overload)        E / A   use");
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
   Cue(TEXT("whisper_behind"),Me+Back*70+FVector(0,0,60));Hurt(6);break;
  case 5: // The bulb here blows, for good.
   if(RoomLit(Here)){State->DeadBulbs|=1<<Here;Cue(TEXT("glass_break_01"),Rooms[Here].Lamp->GetComponentLocation());Caption=TEXT("[The bulb bursts]");Hurt(8);}
   else{Cue(TEXT("whisper_behind"),Me+Back*120);Hurt(5);}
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
   Cue(TEXT("static_burst"),FVector(-575,HouseY+545,110),1.25f);
   Caption=TEXT("[A radio crackles in the kitchen]");Rooms[1].Flicker=2;Hurt(3);break;
  case 10:
   Cue(TEXT("chair_squeaky"),Me+Back*125+FVector(0,0,130),.7f);
   Cue(TEXT("footsteps_slow"),Me+Back*125+FVector(0,0,60),.45f);
   Caption=TEXT("[Something scrabbles inside the wall]");Hurt(4);break;
  case 8: // It is in your face.
   LungeCooldown=90;Scare();Hurt(15);break;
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
  const int32 Door=R>=1&&R<=5?R-1:R>=8&&R<=11?R-3:-1;
  if(HDoors.IsValidIndex(Door)){
   const auto& H=HDoors[Door].Hinge;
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
 Haunting=true;HauntClock=0;Chasing=false;HeardClock=0;StunClock=-1;
 for(auto& R:Rooms)if(R.Lamp)R.Lamp->SetVisibility(false);
 Cue(TEXT("whisper_found"),GetActorLocation()-GetActorForwardVector()*100);
 Message=TEXT("Every light in the house goes out at once.");Notice=3;
}
void AShopPawn::EndHaunt(bool Survived){
 Haunting=false;Chasing=false;SinceHunt=0;
 if(Ghost){Ghost->SetActorHiddenInGame(true);Ghost->SetActorLocation(FVector(0,HouseY,-5000));}
 if(Survived&&State){
  State->Sanity=FMath::Min(100.f,State->Sanity+15);Message=TEXT("It's gone. For now.");Notice=3;
  if(State->FirstHunt==1){State->FirstHunt=2;Message=TEXT("It's gone. For now. Whatever it was, it knows the house better than you do.");Notice=5;}
 }
}

// Play timer: real play only (see ShopRules::CountsAsPlay). Per chapter and in total, saved with the game.
void AShopPawn::TrackTime(float Dt){
 if(!State)return;
 State->PlayTime+=Dt;
 const int32 Index=FMath::Max(0,State->Chapter-1);
 while(State->ChapterTimes.Num()<=Index)State->ChapterTimes.Add(0.f);
 State->ChapterTimes[Index]+=Dt;
}
FString AShopPawn::Clock(float Seconds){
 const int32 T=FMath::Max(0,FMath::FloorToInt(Seconds));
 return FString::Printf(TEXT("%d:%02d:%02d"),T/3600,T/60%60,T%60);
}
FString AShopPawn::TimeLine() const{
 const int32 Index=FMath::Max(0,State->Chapter-1);
 const float Here=State->ChapterTimes.IsValidIndex(Index)?State->ChapterTimes[Index]:0.f;
 return FString::Printf(TEXT("Play time  %s     this chapter  %s"),*Clock(State->PlayTime),*Clock(Here));
}
// One line per save and chapter end, so a playtester's times are on disk without anyone writing them down.
// Skipped for the automated tests, which use a slot prefix.
void AShopPawn::LogTimes(const TCHAR* Why) const{
 if(!State||!SlotPrefix.IsEmpty())return;
 FString Chapters;
 for(int32 i=0;i<State->ChapterTimes.Num();++i)Chapters+=FString::Printf(TEXT("  ch%d %s"),i+1,*Clock(State->ChapterTimes[i]));
 const FString Line=FString::Printf(TEXT("%s  %-12s total %s%s\n"),*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),Why,*Clock(State->PlayTime),*Chapters);
 FFileHelper::SaveStringToFile(Line,*(FPaths::ProjectSavedDir()/TEXT("PlayTimes.log")),FFileHelper::EEncodingOptions::AutoDetect,&IFileManager::Get(),FILEWRITE_Append);
}

void AShopPawn::TickHouse(float Dt,APlayerController* C,bool Use){
 auto Hit=[C](FKey K){return C->WasInputKeyJustPressed(K);};
 const FVector Me=GetActorLocation();
 const FVector Eye=Me+FVector(0,0,64);
 const FVector Gaze=C->GetControlRotation().Vector();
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
  State->Battery=ShopRules::Battery(State->Battery,true,Dt);
  Torch->SetIntensity(State->Battery<15&&!Steady&&FMath::Sin(GetWorld()->GetTimeSeconds()*23)>.6f?900.f:4500.f);
  if(State->Battery<=0){Torch->SetVisibility(false);Message=TEXT("The phone dies in your hand.");Notice=2.5f;}
 }
 if(Torch->IsVisible()&&State->Battery<=0)Torch->SetVisibility(false);

 // Sanity.
 const bool Bright=Lit(Me);
 State->Sanity=ShopRules::SanityStep(State->Sanity,Bright,Torch->IsVisible()||Hidden,Dt);
 const float Fear=1.f-State->Sanity/100.f, Calm=Steady?.4f:1.f;
 auto& PP=View->PostProcessSettings;
 PP.AutoExposureBias=Torch->IsVisible()?-1.15f:-1.6f;
 PP.VignetteIntensity=.48f+Fear*.48f*Calm;
 PP.FilmGrainIntensity=.22f+Fear*.6f*Calm;
 PP.SceneFringeIntensity=.35f+(Fear>.55f?(Fear-.55f)*9.f*Calm:0.f);
 PP.bOverride_ColorSaturation=true;
 const float Sat=1.f-Fear*.65f;PP.ColorSaturation=FVector4(Sat,Sat,Sat,1);
 HeartClock-=Dt;
 if(State->Sanity<35&&HeartClock<=0){
  Cue(State->Sanity<15?TEXT("heartbeat_fast"):TEXT("heartbeat_slow"),Eye);
  HeartClock=.6f+State->Sanity/20.f;
 }

 // Room lights: on, powered, bulb alive, no hunt; a stutter when the director flickers them.
 for(int32 i=0;i<Rooms.Num();++i){
  auto& R=Rooms[i];R.Flicker=FMath::Max(0.f,R.Flicker-Dt);
  const bool On=RoomLit(i)&&(R.Flicker<=0||Steady||FMath::Sin(GetWorld()->GetTimeSeconds()*37+i)>.2f);
  if(R.Lamp&&R.Lamp->IsVisible()!=On)R.Lamp->SetVisibility(On);
 }

 if(State->Chapter>1){
  for(int32 i=0;i<2&&HDoors.IsValidIndex(i);++i)HDoors[i].Target=1;
  TickMemory(C,Use);return;
 }

 // The landline rings until it is answered.
 // 4:06: four rings, then silence. It rings again only after the three locks have been checked.
 if(!State->Answered&&(ShopRules::LocksDone(State->Locks)||RingsHeard<ShopRules::FirstRings)){
  RingClock-=Dt;
  if(RingClock<=0){
   Cue(TEXT("cellphone_ring"),PhoneAt+FVector(0,0,90));RingClock=4.f;
   if(++RingsHeard==ShopRules::FirstRings&&!ShopRules::LocksDone(State->Locks)){
    Message=TEXT("It stops. Four rings, and then nothing. Check the locks.");Notice=5;
   }
  }
 }
 // The first hunt: scripted, a short while after the lights come back.
 if(FirstHuntClock>0&&!Haunting&&!Hidden&&State->FuseReset&&State->FirstHunt==0){
  FirstHuntClock-=Dt;
  if(FirstHuntClock<=0){State->FirstHunt=1;StartHaunt();}
 }
 if(FuseClock>0){FuseClock-=Dt;if(FuseClock<=0){DirectorEvent(6);Message=TEXT("Everything goes dark. The fuse box is in the basement.");Notice=5;}}
 if(EndClock>0){EndClock-=Dt;if(EndClock<=0){Scare();Panel=6;LogTimes(TEXT("chapter end"));return;}}

 // Pills.
 if(Hit(EKeys::Q)||Hit(EKeys::Gamepad_LeftShoulder)){
  if(State->Pills>0){--State->Pills;State->Sanity=ShopRules::Pills(State->Sanity);Message=TEXT("You dry-swallow two pills. Your hands steady.");Notice=2.5f;}
  else{Message=TEXT("No pills left.");Notice=1.5f;}
 }

 // Interactions, nearest purpose first.
 bool Done=false;
 auto Offer=[&](const FString& Text)->bool{if(Done)return false;HousePrompt=Text;Done=true;return Use;};
 if(Hidden){
  if(Offer(TEXT("E  leave the closet        hold RMB  hold your breath")))Hide(-1);
 }else{
  for(int32 i=0;i<HideSpots.Num()&&!Done;++i)
   if(Near(HideSpots[i].Enter,85)&&Facing(HideSpots[i].Inside+FVector(0,0,40))>.5f&&Offer(TEXT("E  hide in the closet"))){Hide(i);return;}
  for(auto& I:Items){
   if(Done||State->Taken.Contains(I.Id)||!Near(I.Pos,120)||Facing(I.Pos)<.6f)continue;
   if(Offer(TEXT("E  take the ")+I.Name)){
    State->Taken.Add(I.Id);if(I.Actor)I.Actor->SetActorHiddenInGame(true);
    if(I.Kind==0){++State->Pills;Message=TEXT("Pills. Q to take them.");}
    else if(I.Kind==1){State->Battery=FMath::Min(100.f,State->Battery+40.f);Message=TEXT("You clip the battery pack to the phone.");}
    else{
     const int32 N=I.Id==TEXT("photo")?0:I.Id==TEXT("card")?1:2;
     static const TCHAR* Where[]={TEXT("a pencil digit in the white border"),TEXT("a digit stamped in the corner"),TEXT("a digit punched into the tag")};
     Message=FString::Printf(TEXT("The %s. It is warm, as if someone has been holding it. There is %s: %d."),*I.Name,Where[N],ShopRules::ItemDigit(N));
    }
    Notice=2.5f;Cue(TEXT("click"),I.Pos);
   }
  }
  // The three locks, before the phone will ring again. Each check costs a little nerve and the house answers.
  struct FLock{int32 Bit;FVector At;const TCHAR* Name;const TCHAR* Result;int32 Event;};
  static const FLock Locks[]={
   {1,FVector(820,HouseY,0),TEXT("front door"),TEXT("The front door. Bolted, chain on, exactly as I left it. Somewhere above me, a floorboard."),1},
   {2,FVector(-820,HouseY+350,100),TEXT("kitchen window"),TEXT("The kitchen window latch is down. The glass is cold. Something knocks on the other side, once."),0},
   {4,FVector(820,HouseY-300,-250),TEXT("cellar hatch"),TEXT("The cellar hatch is padlocked from the inside. Upstairs, the phone starts to ring again."),4}};
  if(!ShopRules::LocksDone(State->Locks)&&!State->Answered)
   for(const FLock& L:Locks){
    if(Done||State->Locks&L.Bit||!Near(L.At,125)||Facing(L.At)<.35f)continue;
    if(Offer(FString::Printf(TEXT("E  check the %s"),L.Name))){
     State->Locks|=L.Bit;Cue(TEXT("click"),L.At);
     DirectorEvent(L.Event);Message=L.Result;Notice=5;
     if(ShopRules::LocksDone(State->Locks)){RingClock=2.5f;RingsHeard=ShopRules::FirstRings;}
    }
   }
  if(!State->Answered&&Near(PhoneAt,150)&&!ShopRules::LocksDone(State->Locks))Offer(TEXT("The phone has been silent since 4:06. Check the locks first."));
  if(!State->Answered&&Near(PhoneAt,150)&&ShopRules::LocksDone(State->Locks)&&Offer(TEXT("E  answer the phone"))){
   State->Answered=true;FuseClock=1.2f;
   if(!PlayScene(TEXT("hs2_frame"))){Message=TEXT("4:06. Four rings, then a voice you almost know: \"Three things, in the drawer upstairs.\"");Notice=6;}
   return;
  }
  if(!State->Power&&Near(FuseAt,150)&&Offer(TEXT("E  reset the fuse"))){
   State->Power=true;Cue(TEXT("thud_01"),FuseAt+FVector(0,0,180),1.2f);
   if(!State->FuseReset){
    State->FuseReset=true;FirstHuntClock=ShopRules::FirstHuntDelay;
    Message=TEXT("The house hums back to life. The photograph, the blue card, the meter key. The drawer upstairs. Something heard the fuse.");Notice=6;
   }
   else{Message=TEXT("The lights come back.");Notice=2;}
  }
  if(State->FuseReset&&!State->Ended&&Near(DrawerAt,140)){
   const bool All=State->Taken.Contains(TEXT("photo"))&&State->Taken.Contains(TEXT("card"))&&State->Taken.Contains(TEXT("key"));
   if(!All)Offer(TEXT("The drawer is empty. It is waiting for three things."));
   else{
    // A three-digit lock. Up / Down turns the wheel, E sets a digit. The digits are on the things themselves.
    if(Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up))Wheel=(Wheel+1)%10;
    if(Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down))Wheel=(Wheel+9)%10;
    const FString Set=LockCount?FString::FromInt(LockDigits):FString();
    if(Offer(FString::Printf(TEXT("The drawer is locked.   %s[%d]\nUp / Down   turn the wheel        E  set the digit"),*Set,Wheel))){
     LockDigits=LockDigits*10+Wheel;Wheel=0;LockCount++;Cue(TEXT("clock_tick_tock_01"),DrawerAt);
     if(LockCount>=3){
      const int32 Code=LockDigits;LockDigits=LockCount=0;
      if(ShopRules::DrawerOpens(Code)){
       State->DrawerOpen=State->Ended=true;EndClock=2.5f;Cue(TEXT("cellphone_ring"),PhoneAt+FVector(0,0,90));
       Message=TEXT("The lock opens. You put them in the drawer and close it. Downstairs, the phone starts to ring again.");Notice=4;
       PlayScene(TEXT("s_drawer"));
       return;
      }
      Message=TEXT("The lock snaps shut. Wrong order. The phone said 4:06.");Notice=3;Cue(TEXT("door_close"),DrawerAt);
      State->Sanity=FMath::Max(0.f,State->Sanity-8);
     }
    }
   }
  }
  if(!Near(DrawerAt,200)&&(LockCount||Wheel)&&State->Chapter==1)LockDigits=LockCount=Wheel=0;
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
   static const TArray<int32> Pool[]={{0,1,3,9,1},{0,1,2,3,4,9,10},{2,3,4,5,6,7,10},{4,5,7,8,2,10}};
   int32 Kind=Pool[Tier][Dice.RandRange(0,Pool[Tier].Num()-1)];
   if(Kind==8&&LungeCooldown>0)Kind=7;
   if(Kind==6&&!State->FuseReset)Kind=3;
   if(Kind==LastEvent)Kind=LastEvent==10?1:10;
   DirectorEvent(Kind);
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
  if(HauntClock<3.f){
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
  }else{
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
   const int32 Target=RoomAt((Alert?LastHeard:Feet)+FVector(0,0,92));
   // Finish the current passage before retargeting, even when the player changes floors.
   if(HuntPath.IsEmpty()&&Rooms.IsValidIndex(Target)&&Here!=Target)PlanHunt(Here,Target);
   while(!HuntPath.IsEmpty()&&FVector::Dist(GP,HuntPath[0])<3)HuntPath.RemoveAt(0);
   const bool Routed=!HuntPath.IsEmpty();
   FVector Goal=Routed?HuntPath[0]:(Alert?LastHeard:Feet);
   if(!Routed&&!Alert&&Rooms.IsValidIndex(Target)){
    const FBox& B=Rooms[Target].Box;
    Goal.X=FMath::Clamp(Feet.X+FMath::Sin(HauntClock*.7f)*250,B.Min.X+45,B.Max.X-45);
    Goal.Y=FMath::Clamp(Feet.Y+FMath::Cos(HauntClock*.5f)*250,B.Min.Y+45,B.Max.Y-45);
   }
   bool Waiting=false;
   if(StunClock<0){
    for(auto& Leaf:HDoors){
     const FVector Mid=Leaf.Hinge+(Leaf.Closed==0?FVector(0,43,0):FVector(43,0,0));
     if(FVector::Dist(GP,Mid)>105||FVector::Dist(Goal,Mid)>FVector::Dist(GP,Goal)+20)continue;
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
   StalkerCue-=Dt;
   if(Gap<600&&StalkerCue<=0){Cue(Alert?TEXT("heartbeat_fast"):TEXT("breathing"),GP+FVector(0,0,150));StalkerCue=1.3f;}
   if(StunClock<0&&ShopRules::Caught(Gap)&&(Sees||(Hidden&&Alert&&Here==RoomAt(Me)))){
    if(Hidden)Hide(-1);
    EndHaunt(false);Die(TEXT("It found you."));return;
   }
   if(HauntClock>=3.f+ShopRules::HuntLength())EndHaunt(true);
  }
 }
 if(!Done&&Haunting)HousePrompt=Hidden?TEXT("hold RMB  hold your breath"):TEXT("Hide.");
}

// Optional nightmare chapters. Only scene identifiers enter source control.
void AShopPawn::TickMemory(APlayerController* C,bool Use){
 const FVector Me=GetActorLocation();
 const int32 Zone=AreaOf(Me);
 auto Near=[&](double X,double Y){return FVector::Dist2D(Me,FVector(X,Y,0))<185;};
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
 if(Zone==4){
  HousePrompt=TEXT("Count cups, books and loose sheets. Take the numbers to the front door.");
  if(Near(-575,HouseY+320))HousePrompt=TEXT("Two cups. The dining room is next door.");
  if(Near(-50,HouseY+350))HousePrompt=TEXT("Four books, three loose sheets. The cups come first.");
  if(Near(820,HouseY)&&FMath::Abs(Me.Z-92)<100&&EnterCode(243,TEXT("CUPS   /   BOOKS   /   SHEETS"))){
   Travel({-330,-6000,100},0);Scare();
  }
 }else if(Zone==1){
  HousePrompt=State->Chapter==2?TEXT("Find the school on the left."):TEXT("Walk to the last door on the street.");
  if(State->Chapter==2&&Near(1390,-5700)){
   HousePrompt=TEXT("E / A   Cross into chapter three");
   if(Use){State->Chapter=3;Travel({-450,12000,100},0);PlayScene(TEXT("s_sandra"));}
  }else if(State->Chapter==3&&Near(4000,-6000)){
   HousePrompt=TEXT("E / A   Enter the store");
   if(Use){Travel({0,0,100},90);PlayScene(TEXT("s_corner_shop"));}
  }
 }else if(Zone==2){
  HousePrompt=TEXT("Find the photograph by the library entrance.");
  if(Near(-560,12260)&&!State->MemoryStep){
   HousePrompt=TEXT("E / A   Turn over the photograph");
   if(Use){State->MemoryStep=1;Cue(TEXT("knock_three"),Me);PlayScene(TEXT("s_rings"));}
  }else if(State->MemoryStep){
   HousePrompt=TEXT("Three knocks. One voice. Four rings. The store remembers backwards.");
   if(Near(-660,12000)){
    HousePrompt+=TEXT("\nE / A   Return to the street");
    if(Use)Travel({1390,-5950,100},0);
   }
  }
 }else if(Zone==3){
  HousePrompt=TEXT("Find the keeper. Remember the photograph in reverse.");
  if(Near(100,460)&&EnterCode(413,TEXT("Reverse the photograph's sequence"))){
   Cue(TEXT("clock_chime"),Me);Panel=6;LogTimes(TEXT("chapter end"));
  }
 }
}

void AShopPawn::MixHouse(){
 if(!State->House||Panel!=0||Volume<=0){
  if(FloorTone&&FloorTone->IsPlaying())FloorTone->Stop();
  if(Dread&&Dread->IsPlaying())Dread->Stop();
  return;
 }
 const double Height=GetActorLocation().Z;
 const int32 Index=Height<0?0:Height>330?2:1;
 const TCHAR* Beds[]={TEXT("jorisvermeer_intense_horror_game_ambience_418842"),
  TEXT("thellywellyn_horror_ambience_7_312752"),TEXT("universfield_horror_background_atmosphere_022_440853")};
 auto Layer=[&](TObjectPtr<UAudioComponent>& Channel,const TCHAR* Key,float Gain,bool Changed){
  if(!Channel){
   Channel=NewObject<UAudioComponent>(this);Channel->bAutoActivate=false;
   Channel->bAllowSpatialization=false;Channel->RegisterComponent();Changed=true;
  }
  if(Changed){
   Channel->Stop();
   Channel->SetSound(MusicTrack(Key));
  }
  Channel->SetVolumeMultiplier(Volume*Gain);
  if(!Channel->IsPlaying()&&GetWorld()->GetAudioDeviceRaw())Channel->Play();
 };
 Layer(FloorTone,Beds[Index],.12f,Index!=ToneIndex);ToneIndex=Index;
 Layer(Dread,TEXT("drone_dread"),.015f+.24f*(1-State->Sanity*.01f),false);
}
