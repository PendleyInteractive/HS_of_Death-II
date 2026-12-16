#include "Shop.h"
#include "Sound/SoundBase.h"
#include "ShopRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "GameFramework/PlayerController.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#if WITH_EDITOR
#include "Tests/AutomationEditorCommon.h"
#endif

// Plays the house through real input events: dark and light, the battery, doors, the phone, the fuse, items,
// pills, every director event, a hunt survived in a wardrobe, a death, a candle save and reload, the ending.
// The director is switched off for determinism; its events are fired directly.
class FHouseRoute final : public IAutomationLatentCommand {
 FAutomationTestBase* Test;
 double Deadline=FPlatformTime::Seconds()+480;
 float Next=0, Mark=0, SaveSanity=0;
 int32 Survey=0,Passage=0,PortraitStep=0,Card=0;
 int32 Step=0, Sub=0, Count=0, LoggedStep=-1, LoggedSub=-1, Dial=0, Intro=0, Jour=0, Guilt=0;
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("HSIICapture"));
 FKey Held;
 double ReleaseAt=0;
 FString Prefix=FGuid::NewGuid().ToString()+TEXT("_");
public:
 explicit FHouseRoute(FAutomationTestBase* InTest):Test(InTest){}
 bool Update() override {
  if(FPlatformTime::Seconds()>Deadline){Test->AddError(FString::Printf(TEXT("House route timed out at step %d"),Step));return true;}
  UWorld* World=nullptr;
  for(const auto& Context:GEngine->GetWorldContexts())
   if(Context.WorldType==EWorldType::PIE||Context.WorldType==EWorldType::Game){World=Context.World();break;}
  if(!World||World->GetTimeSeconds()<Next)return false;
  auto PC=World->GetFirstPlayerController();
  auto P=PC?Cast<AShopPawn>(PC->GetPawn()):nullptr;
  if(!P||!P->State)return false;
  P->SlotPrefix=Prefix;
  auto Send=[PC](FKey Key,EInputEvent Event){
   PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Event,FPlatformTime::Cycles64()));
  };
  Next=World->GetTimeSeconds()+0.12f;
  if(Held.IsValid()){if(World->GetTimeSeconds()<ReleaseAt)return false;Send(Held,IE_Released);Held=FKey();return false;}
  auto Tap=[&](FKey Key){Send(Key,IE_Pressed);Held=Key;ReleaseAt=0;};
  auto Hold=[&](FKey Key,double Secs){Send(Key,IE_Pressed);Held=Key;ReleaseAt=World->GetTimeSeconds()+Secs;};
  auto Shot=[&]{if(Capture)PC->ConsoleCommand(TEXT("Shot"));};
  if(P->Panel==11){Tap(P->Story.Options.Num()?EKeys::One:EKeys::Enter);return false;}
  auto Check=[&](bool Ok,const FString& Label){if(!Ok)Test->AddError(FString::Printf(TEXT("House step %d: %s"),Step,*Label));};
  const double HY=AShopPawn::HouseY;
  auto Floor=[](double Z){return Z<-100?-340.:Z<300?0.:340.;};
  // Stand at local (X,Y) on the floor of Target and look at Target.
  auto StandLook=[&](double X,double Y,const FVector& Target){
   const FVector At(X,HY+Y,Floor(Target.Z)+92);
   P->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
   PC->SetControlRotation((Target-(At+FVector(0,0,64))).Rotation());
  };
  auto Item=[&](const TCHAR* Id)->const FHouseItem*{return P->Items.FindByPredicate([Id](const FHouseItem& I){return I.Id==Id;});};
  if(Step!=LoggedStep||Sub!=LoggedSub){UE_LOG(LogTemp,Display,TEXT("HSII route step %d.%d"),Step,Sub);LoggedStep=Step;LoggedSub=Sub;}
  switch(Step){
   case 0: Check(P->Panel==1,TEXT("Main menu"));P->GuiltPaused=true;Tap(EKeys::Enter);break;
   case 1:
    // The opening card, then the history questions (1), back out (Esc), and begin as a new player (Enter).
    if(Intro==0){Check(P->Panel==2&&P->State->House&&P->HistStep==0,TEXT("House opening card"));Shot();Next+=0.5f;Intro=1;return false;}
    if(Intro==1){Tap(EKeys::One);Intro=2;return false;}
    if(Intro==2){Check(P->Panel==2&&P->HistStep==1,TEXT("History questions open"));Shot();Next+=0.5f;Intro=3;return false;}
    if(Intro==3){Tap(EKeys::Escape);Intro=4;return false;}
    if(Intro==4){Check(P->Panel==2&&P->HistStep==0,TEXT("Back to the opening card"));Tap(EKeys::Enter);Intro=5;return false;}
    if(Intro==5){Check(P->Panel==2&&P->HistStep==AShopPawn::PhoneStep,TEXT("Phone choice"));Shot();Next+=0.5f;Intro=6;return false;}
    Tap(EKeys::One);break;
   case 2:
    Check(P->Panel==0&&P->State->Handset==0&&FMath::IsNearlyEqual(P->Torch->OuterConeAngle,38.f)&&P->PhoneDrain==1.f,TEXT("The Corvid 7 is in hand"));
    Check(P->State->Ending==TEXT("Free")&&P->State->School==TEXT("Willow")&&P->State->Festival==TEXT("Emma")&&P->State->Lost.Num()==4&&!P->State->HistoryHidden,TEXT("Default history for a new player"));
    Check(P->Story.Fill(TEXT("[festival_survivor] and [survivor]"))==TEXT("Emma and Willow")&&P->Story.Fill(TEXT("festival_survivor"))==TEXT("Emma"),TEXT("Story fills in the survivors"));
    {
     const FStoryPlayer& St=P->Story;
     Check(St.Test(TEXT("prior_ending == \"Free\" or prior_ending == \"Fin\""))&&!St.Test(TEXT("prior_ending == \"Execution\""))
      &&St.Test(TEXT("\"Sam\" in lost"))&&!St.Test(TEXT("\"Willow\" in lost"))&&St.Test(TEXT("not \"Emma\" in lost"))
      &&St.Test(TEXT("corrected and corroborated"))&&!St.Test(TEXT("composure < 45"))&&!St.Test(TEXT("hs_test"))
      &&St.Test(TEXT("(radio_ready or shared) or survivor in (\"Willow\", \"Sam\")"))&&St.Test(TEXT("cause_Sam != \"\"")),
      TEXT("Story conditions read the history"));
    }
    if(Capture&&FParse::Param(FCommandLine::Get(),TEXT("HSIIRooms"))&&Survey<=84){
     static const FVector2D Positions[]={{450,-35},{-735,175},{110,175},{310,180},{-480,-180},{-85,-185},{140,-155},
       {730,0},{-400,175},{95,180},{355,185},{-130,-180},{365,-360},{470,310}};
     const int32 Index=Survey/6;
     // The tour shows the house as it is after four loops: every lost person's wall, the crooked hall, STAY.
     if(Survey==0){P->State->Loops=4;P->ApplyGuilt(true);}
     if(Survey==84){
      P->Torch->SetVisibility(false);P->StartHouse();Next+=.5f;
     }else if(Survey%2==0){
      const bool Dark=Survey%6==4;
      P->State->Rot=Survey%6==0?0.f:1.f;P->ApplyRot();
      P->State->LightsOn=Dark?0:1<<Index;P->Torch->SetVisibility(Dark);
      FVector Focus=P->Rooms[Index].Box.GetCenter();
      Focus.Z=Index==13?-230:Index>=7?450:110;
      if(Index==0||Index==7)Focus.X=-600;
      if(Index==6)Focus=FVector(650,HY-210,100);
      // In the dark, the flashlight finds the words.
      if(Dark)for(const FGuiltWall& G:P->GuiltWalls)if(G.Room==Index)Focus=G.At;
      if(Dark&&Index==0&&P->HallScrawl)Focus=P->HallScrawl->GetActorLocation();
      StandLook(Positions[Index].X,Positions[Index].Y,Focus);
      Next+=1.2f;
     }else{
      Check(P->RoomAt(P->GetActorLocation())==Index,TEXT("Survey camera in room"));
      Check(P->Rooms[Index].Lamp->IsVisible()==(Survey%6!=5),TEXT("Survey lighting"));
      Shot();
     }
     ++Survey;return false;
    }
    if(Passage==0&&P->Ghost&&P->HDoors.Num()==10){
     P->DirectorOn=false;StandLook(40,0,FVector(-575,HY+100,120));
     P->HDoors[0].Open=P->HDoors[0].Target=0;
     P->StartHaunt();P->HauntClock=3.1f;
     P->Ghost->SetActorHiddenInGame(false);
     P->Ghost->SetActorLocation(FVector(-575,HY+240,0));
     Mark=World->GetTimeSeconds();Passage=1;return false;
    }
    if(Passage==1){
     const FVector At=P->Ghost->GetActorLocation();
     if(At.Y>HY+45&&World->GetTimeSeconds()-Mark<5)return false;
     Check(At.Y<=HY+45&&FMath::Abs(At.X+575)<45,TEXT("Hunter crosses kitchen threshold"));
     Check(P->HDoors[0].Target==1&&P->HDoors[0].Open>.8f,TEXT("Hunter opens closed kitchen door"));
     Check(P->HDoors[1].Target==1,TEXT("Dining door unchanged"));
     P->EndHaunt(false);P->StartHouse();Passage=2;Next+=.5f;return false;
    }
    P->PlanHunt(1,10);
    Check(P->HuntPath.Num()>=8&&P->HuntPath[0].X==-575&&P->HuntPath.Last().X==525,TEXT("Kitchen to bedroom via stairs"));
    P->PlanHunt(12,13);
    Check(P->HuntPath.Num()>=10&&P->HuntPath[0].Y==HY-450&&P->HuntPath.Last().Z==-340,TEXT("Box room to basement"));
    P->HuntPath.Reset();
    Check(P->Panel==0,TEXT("Playing"));Check(P->Rooms.Num()==14&&P->HDoors.Num()==10&&P->Items.Num()==8&&P->Candles.Num()==3,TEXT("House built"));
    Check(P->RoomAt(P->GetActorLocation())==10,TEXT("Wakes in the bedroom"));
    // Only the sequel's own sounds: every cue resolved from /Game/Audio2, with variants for the common ones.
    Check(P->Variants.Num()>=18&&P->Variants.FindRef(TEXT("footsteps_slow")).Num()>=3,TEXT("New sound set loaded"));
    for(const TObjectPtr<USoundBase>& S:P->AllSounds)Check(S&&S->GetPathName().StartsWith(TEXT("/Game/Audio2/")),TEXT("No first-game sound"));
    P->Torch->SetVisibility(false);
    P->DirectorOn=false;Mark=P->State->Sanity;Next+=2.f;break;
   case 3:
    Check(P->State->Sanity<Mark,TEXT("Sanity drains in the dark"));Shot();
    // Tap releases on the next update (120 ms). A 520 ms hold exceeds the tap threshold.
    Check(!P->Torch->IsVisible(),TEXT("Torch initially off for input test"));Tap(EKeys::F);break;
   case 4: Check(P->Torch->IsVisible(),TEXT("Torch on"));Mark=P->State->Battery;Next+=2.f;break;
   case 5:
    Check(P->State->Battery<Mark,TEXT("Battery drains with the torch on"));
    StandLook(560,180,P->Rooms[10].Switch);Tap(EKeys::E);break;
   case 6:
    Check(P->RoomLit(10)&&P->Rooms[10].Lamp->IsVisible(),TEXT("Bedroom light on"));
    Mark=P->State->Sanity;Next+=1.5f;break;
   case 7:
    Check(P->State->Sanity>=Mark,TEXT("Light holds sanity"));Shot();
    StandLook(500,20,P->HDoors[7].Hinge+FVector(0,43,110));Tap(EKeys::E);break;
   case 8: Check(P->HDoors[7].Target==0.f,TEXT("Door closing"));Next+=1.5f;break;
   case 9:
    Check(P->HDoors[7].Open<.05f,TEXT("Door closed"));Shot();
    StandLook(650,-20,P->PhoneAt+FVector(0,0,90));Tap(EKeys::E);break;
   case 10: Check(P->State->Answered,TEXT("Phone answered"));Next+=1.6f;break;
   case 11:
    if(P->Panel!=0)return false;
    Check(!P->State->Power,TEXT("Fuse trips after the call"));Check(!P->Rooms[10].Lamp->IsVisible(),TEXT("Lights out"));
    StandLook(300,0,FVector(800,HY,150));Shot();break;
   case 12: StandLook(-700,-100,P->FuseAt+FVector(0,0,180));Tap(EKeys::E);break;
   case 13: Check(P->State->Power&&P->State->FuseReset,TEXT("Fuse reset"));Check(P->RoomLit(10),TEXT("Bedroom light back"));Sub=0;break;
   case 14:{
    // Five items, each picked up from where a player would stand.
    struct FPick{const TCHAR* Id;double X,Y;};
    static const FPick Picks[]={{TEXT("photo"),-575,220},{TEXT("card"),-140,-470},{TEXT("key"),-700,120},{TEXT("pills_0"),-740,300},{TEXT("battery_0"),-500,-420}};
    if(Sub>0)Check(P->State->Taken.Contains(Picks[Sub-1].Id),FString(TEXT("Took "))+Picks[Sub-1].Id);
    if(Sub==1&&Capture)Shot();
    // The key is locked in the basement cash box: a wrong code first, then the hour the phone rang.
    if(Sub==2&&Dial<8){
     static const FKey Codes[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Zero,EKeys::Four,EKeys::Zero,EKeys::Six};
     if(Dial==0){Check(!P->State->BoxOpen&&Item(TEXT("key"))->Actor->IsHidden(),TEXT("Key hidden in the shut lockbox"));StandLook(-700,120,P->LockboxAt);}
     if(Dial==4)Check(!P->State->BoxOpen,TEXT("Wrong code keeps the lockbox shut"));
     if(Dial==7&&Capture){Shot();Next+=0.5f;}
     Tap(Codes[Dial++]);return false;
    }
    if(Sub==2&&Dial==8){Check(P->State->BoxOpen&&!Item(TEXT("key"))->Actor->IsHidden(),TEXT("Lockbox opens at 0406"));Shot();Dial=9;}
    if(Sub<5){const auto* I=Item(Picks[Sub].Id);if(I){StandLook(Picks[Sub].X,Picks[Sub].Y,I->Pos);Tap(EKeys::E);}++Sub;return false;}
    Check(P->State->Pills==1,TEXT("Pills in pocket"));
    Check(P->State->Spares==1,TEXT("Battery pack carried as a spare"));
    // The journal's CARRYING list, then the screen at low sanity.
    if(Jour==0){Tap(EKeys::I);Jour=1;return false;}
    if(Jour==1){Check(P->Panel==7,TEXT("Journal open"));Shot();Next+=0.5f;Jour=2;return false;}
    if(Jour==2){Tap(EKeys::I);Jour=3;return false;}
    if(Jour==3){P->State->Sanity=15;Next+=1.5f;Jour=4;return false;}
    if(Jour==4){Shot();Next+=0.5f;Jour=5;return false;}
    P->State->Sanity=30;Tap(EKeys::Q);break;}
   case 15:
    if(Guilt==0){
     Check(P->State->Pills==0&&FMath::IsNearlyEqual(P->State->Sanity,60.f,.5f),TEXT("Pills restore 30 sanity"));
     Check(P->State->Rot>0.f&&P->State->Rot<1.f&&P->RotWalls.Num()==16&&P->RotStart.Num()==P->RotDecals.Num()&&P->RotDecals.Num()>42,TEXT("The house is rotting (walls and grime tracked)"));
     // Four loops: every lost person's wall is written, and the hall says STAY.
     P->State->Loops=4;P->ApplyGuilt(true);
     int32 Shown=0,LitWrong=0;
     for(const FGuiltWall& G:P->GuiltWalls){if(G.Actor&&G.Written)++Shown;if(G.Actor&&G.Actor->IsHidden()!=P->RoomLit(G.Room))++LitWrong;}
     Check(P->GuiltWalls.Num()==P->State->Lost.Num()&&Shown==P->GuiltWalls.Num()&&P->HallScrawl&&!P->HallScrawl->IsHidden(),TEXT("Guilt walls and the hall's STAY after four loops"));
     Check(LitWrong==0,TEXT("Guilt writing shows only in the dark"));
     if(P->GuiltWalls.Num())StandLook(525,240,P->GuiltWalls[0].At);
     Next+=.6f;Guilt=1;return false;
    }
    if(Guilt==1){Shot();Next+=.5f;Guilt=2;return false;}
    if(Guilt==2){
     // Back to none, then a real loop: from the hall into the kitchen.
     P->State->Loops=0;P->ApplyGuilt(true);
     int32 Shown=0;for(const FGuiltWall& G:P->GuiltWalls)if(G.Actor&&(G.Written||!G.Actor->IsHidden()))++Shown;
     Check(Shown==0&&P->HallScrawl->IsHidden(),TEXT("No guilt walls before any loop"));
     P->GuiltPaused=false;P->GuiltHere=0;StandLook(-575,300,P->Rooms[1].Switch);Next+=.4f;Guilt=3;return false;
    }
    Check(P->State->Loops==1,TEXT("Leaving the hall counts one loop"));
    P->GuiltPaused=true;P->State->Loops=0;P->ApplyGuilt(true);
    StandLook(610,190,P->Rooms[3].Switch);Tap(EKeys::E);break;
   case 16:
    Check(P->RoomLit(3),TEXT("Living room light on"));
    StandLook(525,230,P->Candles[0]);Tap(EKeys::E);break;
   case 17:
    Check(UGameplayStatics::DoesSaveGameExist(Prefix+TEXT("HSII_auto"),0),TEXT("Saved at the candle"));
    SaveSanity=P->State->Sanity;Sub=0;Count=P->ScareCount;
    StandLook(420,250,FVector(420,HY-200,120));break;
   case 18:{
    // Every director event, in the lit living room facing the open hall, then the mirror upstairs.
    if(Sub==18&&Capture&&PortraitStep<2){
     if(PortraitStep==0){P->MirrorClock=0;P->MirrorFigure->SetActorHiddenInGame(true);Next+=1.7f;}
     else{Check(P->ReflectionFear<.6f,TEXT("Expression settles after scare"));Shot();Next+=.25f;}
     ++PortraitStep;return false;
    }
    if(Sub==18){
     Check(P->Events>=16,TEXT("Director events fired"));
     Check(P->State->DeadBulbs>>3&1,TEXT("Bulb blew"));
     Check(P->ScareCount>Count,TEXT("Lunge scare"));
     P->ResetEvents();P->State->Power=true;break;
    }
    const float Before=P->State->Sanity;
    const bool Fire=Sub<=15;
    if(Sub==6)P->State->Power=true;
    if(Sub==11)StandLook(520,330,FVector(821,HY+330,100));
    if(Sub==12){Check(P->HouseTvScreen&&!P->HouseTvScreen->IsHidden()&&P->HouseTvLight->Intensity>0,TEXT("Television switched on"));Shot();}
    if(Sub==13){Check(P->FrameFall.Num()==3&&P->FrameFall[1]>=0,TEXT("Hall picture falling"));StandLook(-300,-60,P->FrameRest[1].GetLocation()-FVector(0,0,120));}
    if(Sub==14){Check(P->FrameFall[1]>=1&&P->Frames[1]->GetActorLocation().Z<100,TEXT("Hall picture on the floor"));Shot();}
    if(Sub==15){Check(P->DoorPlug&&!P->DoorPlug->IsHidden()&&P->HDoors[4].Leaf->IsHidden(),TEXT("Study doorway gone"));
     StandLook(-450,300,FVector(-300,HY+300,450));}
    if(Sub==16){Check(P->MirrorFigure&&!P->MirrorFigure->IsHidden(),TEXT("Figure behind you in the mirror"));
     StandLook(-705,300,P->MirrorAt);Next+=.2f;}
    if(Sub==17){Check(P->MirrorSeen&&P->MirrorCam->bCaptureEveryFrame,TEXT("Mirror seen and capturing"));
     Check(P->Reflection&&!P->Reflection->IsHidden()&&P->ReflectionFear>.65f,TEXT("Reflection reacts to the apparition"));
     Shot();}
    if(Fire){
     P->DirectorEvent(Sub==15?13:Sub);
     if(Sub==2)Check(P->HDoors[2].Target==0.f||P->LastEvent==2,TEXT("Slam"));
     if(Sub==4)Check(P->Caption.StartsWith(TEXT("[Whisper: \"")),TEXT("The whisper speaks a line"));
     if(Sub==6)Check(!P->State->Power,TEXT("Fuse event cuts power"));
     if(Sub==7){Check(!P->Peeker->IsHidden()||P->State->Sanity<Before,TEXT("Peek"));Shot();}
     if(Sub==8){Next+=.15f;Shot();}
     Check(P->State->Sanity<=Before,FString::Printf(TEXT("Event %d unsettles"),Sub));
    }
    ++Sub;Next+=.5f;return false;}
   case 19:
    // A hunt: sanity low, the director on. Hide in the bedroom wardrobe before it arrives.
    P->Rooms[3].Flicker=0;P->State->Sanity=10;P->SinceHunt=999;P->DirectorOn=true;
    StandLook(340,450,P->HideSpots[1].Inside+FVector(0,0,40));break;
   case 20: Check(P->Haunting,TEXT("Hunt starts below 20 sanity"));Tap(EKeys::E);break;
   case 21: Check(P->Hidden&&P->HideIndex==1,TEXT("Hidden in the wardrobe"));Hold(EKeys::RightMouseButton,1.0);break;
   case 22: Check(P->BreathHeld>.5f,TEXT("Holding breath"));Shot();Mark=P->State->Sanity;P->HauntClock=3.f+ShopRules::HuntLength()-.05f;break;
   case 23: Check(!P->Haunting,TEXT("Hunt ends"));Check(P->State->Sanity>Mark,TEXT("Relief after surviving"));Tap(EKeys::E);break;
   case 24:
    Check(!P->Hidden,TEXT("Out of the wardrobe"));
    // Caught in the open: the scare, then the death screen.
    P->State->Sanity=10;P->SinceHunt=999;break;
   case 25: Check(P->Haunting,TEXT("Second hunt"));P->HauntClock=3.5f;P->Ghost->SetActorHiddenInGame(false);
    P->Ghost->SetActorLocation(P->GetActorLocation()-FVector(0,0,92)+P->GetActorForwardVector()*40);break;
   case 26: Check(P->Panel==10,TEXT("Caught: scare plays"));Shot();P->DirectorOn=false;break;
   case 27: if(P->Panel!=5)return false;Shot();Tap(EKeys::Enter);break;
   case 28:
    Check(P->Panel==0&&P->State->House,TEXT("Reloaded from the candle"));
    Check(FMath::IsNearlyEqual(P->State->Sanity,SaveSanity,.5f),TEXT("Sanity restored from the save"));
    Check(FVector::Dist2D(P->GetActorLocation(),P->Candles[0])<200,TEXT("Back at the candle"));
    P->DirectorOn=false;
    StandLook(450,430,P->DrawerAt+FVector(0,0,80));Tap(EKeys::E);break;
   case 29: Check(P->State->Ended,TEXT("Items in the drawer"));Next+=2.8f;break;
   case 30:
    // The ending card holds for a moment before it takes a button. Photograph it, wait, then leave it.
    if(!Card){if(P->Panel!=6)return false;Card=1;Shot();Next+=1.7f;return false;}
    Card=0;Tap(EKeys::N);break;

   // Act Two, in story order: the registry, Sandra's door twice, the returned letter, the telling,
   // the photograph, the walk, the corner shop, the envelope and the threshold. Then Act Three to the letter.
   case 31:
    Check(P->State->Chapter==2&&P->AreaOf(P->GetActorLocation())==4&&P->State->Story.Contains(TEXT("seen:s_registry")),TEXT("Act Two opens at home with the registry"));
    StandLook(730,0,FVector(810,HY,120));Sub=0;Next+=.6f;break;
   case 32:{
    // Reject 000, then exercise the dial through input events.
    const FString Sequence=TEXT("EEE++E++++E+++E");
    if(Sub==3)Check(P->LockCount==0&&P->AreaOf(P->GetActorLocation())==4,TEXT("Rejected incorrect count"));
    if(Sub<Sequence.Len()){Tap(Sequence[Sub++]==TEXT('+')?EKeys::Up:EKeys::E);return false;
    }break;}
   case 33: Check(P->AreaOf(P->GetActorLocation())==1,TEXT("Cup, book and sheet count opens street"));P->SetActorLocation({620,-6000,92});Next+=.4f;break;
   case 34: Tap(EKeys::E);break;
   case 35: Check(P->State->Story.Contains(TEXT("seen:s_sandra")),TEXT("Sandra's account plays at her door"));P->SetActorLocation({620,-6000,92});Next+=.4f;break;
   case 36: Tap(EKeys::E);break;
   case 37: Check(P->State->Story.Contains(TEXT("seen:s_sandra2"))&&P->State->MemoryStep==2,TEXT("The second visit to Sandra plays"));P->SetActorLocation({2350,-6000,92});Next+=.4f;break;
   case 38: Tap(EKeys::E);break;
   case 39: Check(P->State->Story.Contains(TEXT("seen:s_framed_man")),TEXT("The framed man plays at the returned letter"));P->SetActorLocation({1390,-5750,92});Next+=.4f;break;
   case 40: Tap(EKeys::E);break;
   case 41: Check(P->State->Chapter==3&&P->AreaOf(P->GetActorLocation())==2&&P->State->Story.Contains(TEXT("seen:s_telling")),TEXT("The telling plays in the library"));P->SetActorLocation({-510,12200,92});Next+=.4f;break;
   case 42: Tap(EKeys::E);break;
   case 43: Check(P->State->Story.Contains(TEXT("seen:s_rings")),TEXT("The rings play at the photograph"));P->SetActorLocation({-560,12000,92});Next+=.4f;break;
   case 44: Tap(EKeys::E);break;
   case 45: Check(P->AreaOf(P->GetActorLocation())==1&&P->State->Story.Contains(TEXT("seen:s_walk")),TEXT("The walk plays on the street"));P->SetActorLocation({3920,-6000,92});Next+=.4f;break;
   case 46: Tap(EKeys::E);break;
   case 47: Check(P->AreaOf(P->GetActorLocation())==3,TEXT("Shop threshold"));P->SetActorLocation({100,350,92});Sub=0;break;
   case 48:{const FString Sequence=TEXT("++++E+E+++E");if(Sub<Sequence.Len()){Tap(Sequence[Sub++]==TEXT('+')?EKeys::Up:EKeys::E);return false;}break;}
   case 49: Check(P->AreaOf(P->GetActorLocation())==4&&P->State->Story.Contains(TEXT("seen:s_envelope")),TEXT("The envelope plays at home"));P->SetActorLocation({760,HY,92});Next+=.4f;break;
   case 50: Tap(EKeys::E);break;
   case 51: Check(P->AreaOf(P->GetActorLocation())==1&&P->State->Story.Contains(TEXT("seen:s_threshold")),TEXT("The threshold plays at the last door"));Next+=.4f;break;
   case 52: if(P->Panel==11)return false;Tap(EKeys::E);break;
   case 53:
    if(P->Panel==0)return false;
    Check(P->Panel==6&&P->State->Chapter==3,TEXT("End of Act Two"));
    if(!Card){Card=1;Shot();Next+=1.7f;return false;}
    Card=0;Tap(EKeys::N);break;

   case 54: Check(P->State->Chapter==4&&P->AreaOf(P->GetActorLocation())==3&&P->State->Story.Contains(TEXT("seen:s_keeper")),TEXT("Act Three opens in the corner shop"));P->SetActorLocation({100,460,92});Next+=.4f;break;
   case 55: Tap(EKeys::E);break;
   case 56: Check(P->State->Story.Contains(TEXT("seen:s_tape"))&&P->AreaOf(P->GetActorLocation())==2,TEXT("The tape plays in the library"));P->SetActorLocation({-600,12000,92});Next+=.4f;break;
   case 57: Tap(EKeys::E);break;
   case 58: Check(P->State->Story.Contains(TEXT("seen:s_grant"))&&P->AreaOf(P->GetActorLocation())==4,TEXT("The grant plays at home"));P->SetActorLocation({760,HY,92});Sub=0;break;
   case 59:{const FString Sequence=TEXT("++E+E++E");if(Sub<Sequence.Len()){Tap(Sequence[Sub++]==TEXT('+')?EKeys::Up:EKeys::E);return false;}break;}
   case 60: Check(P->State->Story.Contains(TEXT("seen:s_under"))&&P->AreaOf(P->GetActorLocation())==4,TEXT("The kitchen under the laminate plays"));P->SetActorLocation({-575,HY+320,92});Next+=.4f;break;
   case 61: Tap(EKeys::E);break;
   case 62:{
    if(P->Panel!=6)return false;
    Check(P->State->Chapter==4&&P->State->Story.Contains(TEXT("seen:s_letter")),TEXT("The letter ends the story"));
    // The guilt runs through the acts: every lost person spoke at home, in the order the first game set them.
    Check(P->State->GuiltSaid==P->State->Lost.Num(),TEXT("Each lost person spoke at home"));
    int32 Prev=-1;
    for(const FString& Name:P->State->Lost){
     const int32 At=P->State->Story.Find(TEXT("seen:s_lost_")+Name);
     Check(At>Prev,FString(TEXT("The lost spoke in order: "))+Name);Prev=At;
     Check(P->State->Story.Contains(TEXT("seen:s_freed_")+Name),FString(TEXT("The freed went: "))+Name);
    }
    if(!Card){Card=1;Shot();Next+=1.7f;return false;}
    Card=0;Tap(EKeys::Enter);break;}
   case 63:
    Check(P->Panel==1,TEXT("Back to menu"));
    P->DirectorOn=true;P->SlotPrefix.Empty();
    for(const TCHAR* Slot:{TEXT("HSII_auto"),TEXT("HSII_manual"),TEXT("HSII_settings")})UGameplayStatics::DeleteGameInSlot(Prefix+Slot,0);
    return true;
  }
  ++Step;return false;
 }
};
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHousePlayTest,"HSII.House.Route",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::EngineFilter)
bool FHousePlayTest::RunTest(const FString&){
#if WITH_EDITOR
 if(GIsEditor){ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));}
#endif
 ADD_LATENT_AUTOMATION_COMMAND(FHouseRoute(this));
#if WITH_EDITOR
 if(GIsEditor){ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());}
#endif
 return true;
}
#endif
