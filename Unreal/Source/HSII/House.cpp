// THE HOUSE: the Visage-style mode. One house on three floors that turns against the player.
// Sanity drains in the dark; light, candles and pills hold it. A director picks the next event from the
// player's sanity and where they are; below 20 sanity the thing in the house hunts. Saves only at candles.
#include "Shop.h"
#include "ShopRules.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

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
 State->House=true;State->Sanity=100;State->Battery=100;State->Pills=0;State->Power=true;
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
 T+=FString::Printf(TEXT("\n\nPills  %d        Phone  %d%%"),State->Pills,FMath::RoundToInt(State->Battery));
 T+=TEXT("\nQ / LB   take pills        F / Y   torch (hold: overload)        E / A   use");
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
  case 8: // It is in your face.
   LungeCooldown=90;Scare();Hurt(15);break;
 }
}

void AShopPawn::StartHaunt(){
 Haunting=true;HauntClock=0;Chasing=false;HeardClock=0;StunClock=-1;
 for(auto& R:Rooms)if(R.Lamp)R.Lamp->SetVisibility(false);
 Cue(TEXT("whisper_found"),GetActorLocation()-GetActorForwardVector()*100);
 Message=TEXT("Every light in the house goes out at once.");Notice=3;
}
void AShopPawn::EndHaunt(bool Survived){
 Haunting=false;Chasing=false;SinceHunt=0;
 if(Ghost){Ghost->SetActorHiddenInGame(true);Ghost->SetActorLocation(FVector(0,HouseY,-5000));}
 if(Survived&&State){State->Sanity=FMath::Min(100.f,State->Sanity+15);Message=TEXT("It's gone. For now.");Notice=3;}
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
 PP.VignetteIntensity=.55f+Fear*1.2f*Calm;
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

 // The landline rings until it is answered.
 if(!State->Answered){RingClock-=Dt;if(RingClock<=0){Cue(TEXT("cellphone_ring"),PhoneAt+FVector(0,0,90));RingClock=4.f;}}
 if(FuseClock>0){FuseClock-=Dt;if(FuseClock<=0){DirectorEvent(6);Message=TEXT("Everything goes dark. The fuse box is in the basement.");Notice=5;}}
 if(EndClock>0){EndClock-=Dt;if(EndClock<=0){Scare();Panel=6;return;}}

 // Pills.
 if(Hit(EKeys::Q)||Hit(EKeys::Gamepad_LeftShoulder)){
  if(State->Pills>0){--State->Pills;State->Sanity=ShopRules::Pills(State->Sanity);Message=TEXT("You dry-swallow two pills. Your hands steady.");Notice=2.5f;}
  else{Message=TEXT("No pills left.");Notice=1.5f;}
 }

 // Interactions, nearest purpose first.
 bool Done=false;
 auto Offer=[&](const FString& Text)->bool{if(Done)return false;HousePrompt=Text;Done=true;return Use;};
 if(Hidden){
  if(Offer(TEXT("E  leave the wardrobe        hold RMB  hold your breath")))Hide(-1);
 }else{
  for(int32 i=0;i<HideSpots.Num()&&!Done;++i)
   if(Near(HideSpots[i].Enter,85)&&Facing(HideSpots[i].Inside+FVector(0,0,40))>.5f&&Offer(TEXT("E  hide in the wardrobe"))){Hide(i);return;}
  for(auto& I:Items){
   if(Done||State->Taken.Contains(I.Id)||!Near(I.Pos,120)||Facing(I.Pos)<.6f)continue;
   if(Offer(TEXT("E  take the ")+I.Name)){
    State->Taken.Add(I.Id);if(I.Actor)I.Actor->SetActorHiddenInGame(true);
    if(I.Kind==0){++State->Pills;Message=TEXT("Pills. Q to take them.");}
    else if(I.Kind==1){State->Battery=FMath::Min(100.f,State->Battery+40.f);Message=TEXT("You clip the battery pack to the phone.");}
    else Message=FString::Printf(TEXT("The %s. It is warm, as if someone has been holding it."),*I.Name);
    Notice=2.5f;Cue(TEXT("click"),I.Pos);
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
   static const TArray<int32> Pool[]={{0,1,3,0,1},{0,1,2,3,4,2},{2,3,4,5,6,7,7},{4,5,7,8,2,7}};
   int32 Kind=Pool[Tier][Dice.RandRange(0,Pool[Tier].Num()-1)];
   if(Kind==8&&LungeCooldown>0)Kind=7;
   if(Kind==6&&!State->FuseReset)Kind=3;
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

 // The hunt. Three seconds of dark, then it comes for you. It drifts through walls; it cannot see through them.
 if(Haunting&&Ghost){
  HauntClock+=Dt;
  if(HauntClock<3.f){
   if(HauntClock+Dt>=3.f){
    FVector Spawn=Me;double Far=0;
    for(const auto& R:Rooms){
     const FVector P=R.Box.GetCenter();
     if(FMath::Abs(P.Z-Me.Z)>250)continue;
     const double D=FVector::Dist2D(P,Me);
     if(D>Far&&D<1300){Far=D;Spawn=P;}
    }
    Spawn.Z=Me.Z-92;if(Far<300)Spawn=Me-GetActorForwardVector()*700-FVector(0,0,92);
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
   FVector Goal=Alert?LastHeard:Feet+FVector(FMath::Sin(HauntClock*.7f)*400,FMath::Cos(HauntClock*.5f)*400,0);
   if(StunClock<0){
    const FVector Dir=(Goal-GP).GetSafeNormal();
    Ghost->SetActorLocationAndRotation(GP+Dir*ShopRules::GhostSpeed(Alert)*Dt,FRotator(0,Dir.Rotation().Yaw,0));
   }
   StalkerCue-=Dt;
   if(Gap<600&&StalkerCue<=0){Cue(Alert?TEXT("heartbeat_fast"):TEXT("breathing"),GP+FVector(0,0,150));StalkerCue=1.3f;}
   if(StunClock<0&&ShopRules::Caught(Gap)&&(!Hidden||Alert)){
    if(Hidden)Hide(-1);
    EndHaunt(false);Die(TEXT("It found you."));return;
   }
   if(HauntClock>=3.f+ShopRules::HuntLength())EndHaunt(true);
  }
 }
 if(!Done&&Haunting)HousePrompt=Hidden?TEXT("hold RMB  hold your breath"):TEXT("Hide.");
}
