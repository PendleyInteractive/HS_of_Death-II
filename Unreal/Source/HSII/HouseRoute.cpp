#include "Shop.h"
#include "ShopRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "GameFramework/PlayerController.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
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
 int32 Survey=0;
 bool TorchBefore=false; // the torch state before the room survey, restored afterwards
 int32 Step=0, Sub=0, Count=0;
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
  switch(Step){
   case 0: Check(P->Panel==1,TEXT("Main menu"));Tap(EKeys::Enter);break;
   case 1: Check(P->Panel==2&&P->State->House,TEXT("House opening card"));Shot();Tap(EKeys::Enter);break;
   case 2:
    if(Capture&&FParse::Param(FCommandLine::Get(),TEXT("HSIIRooms"))&&Survey<=56){
     static const FVector2D Positions[]={{730,0},{-735,175},{110,175},{310,180},{-480,-180},{-85,-185},{80,-140},
       {730,0},{-400,175},{95,180},{355,185},{-130,-180},{365,-360},{470,310}};
     const int32 Index=Survey/4;
     if(Survey==0)TorchBefore=P->Torch->IsVisible();
     if(Survey==56){
      // Leave the torch exactly as the survey found it, so the route's F tap does what it does in play.
      P->Torch->SetVisibility(TorchBefore);P->StartHouse();Next+=.5f;
     }else if(Survey%2==0){
      const bool Dark=Survey%4==2;
      P->State->LightsOn=Dark?0:1<<Index;P->Torch->SetVisibility(Dark);
      FVector Focus=P->Rooms[Index].Box.GetCenter();
      Focus.Z=Index==13?-230:Index>=7?450:110;
      if(Index==0||Index==7)Focus.X=-600;
      StandLook(Positions[Index].X,Positions[Index].Y,Focus);
      Next+=1.2f;
     }else{
      Check(P->RoomAt(P->GetActorLocation())==Index,TEXT("Survey camera in room"));
      Check(P->Rooms[Index].Lamp->IsVisible()==(Survey%4==1),TEXT("Survey lighting"));
      Shot();
     }
     ++Survey;return false;
    }
    P->PlanHunt(1,10);
    Check(P->HuntPath.Num()>=8&&P->HuntPath[0].X==-575&&P->HuntPath.Last().X==525,TEXT("Kitchen to bedroom via stairs"));
    P->PlanHunt(12,13);
    Check(P->HuntPath.Num()>=10&&P->HuntPath[0].Y==HY-450&&P->HuntPath.Last().Z==-340,TEXT("Box room to basement"));
    P->HuntPath.Reset();
    Check(P->Panel==0,TEXT("Playing"));Check(P->Rooms.Num()==14&&P->HDoors.Num()==10&&P->Items.Num()==8&&P->Candles.Num()==3,TEXT("House built"));
    // The music folder was once left out of the packaged build, silently: every track must be loaded.
    Check(P->MusicTracks.Num()>=8,FString::Printf(TEXT("Music loaded (%d of 8 tracks)"),P->MusicTracks.Num()));
    Check(P->RoomAt(P->GetActorLocation())==10,TEXT("Wakes in the bedroom"));
    P->DirectorOn=false;Mark=P->State->Sanity;Next+=2.f;break;
   case 3:
    Check(P->State->Sanity<Mark,TEXT("Sanity drains in the dark"));
    Check(P->State->PlayTime>0.f&&P->State->ChapterTimes.Num()==1&&P->State->ChapterTimes[0]>0.f,TEXT("Play timer runs while playing"));Shot();
    Tap(EKeys::F);Next+=.4f;break;
   case 4: Check(P->Torch->IsVisible(),TEXT("Flashlight on"));Mark=P->State->Battery;Next+=2.f;break;
   case 5:
    Check(P->State->Battery<Mark,TEXT("Battery drains with the flashlight on"));
    StandLook(560,180,P->Rooms[10].Switch);Tap(EKeys::E);break;
   case 6:
    Check(P->RoomLit(10)&&P->Rooms[10].Lamp->IsVisible(),TEXT("Bedroom light on"));
    Mark=P->State->Sanity;Next+=1.5f;break;
   case 7:
    Check(P->State->Sanity>=Mark,TEXT("Light holds sanity"));Shot();
    StandLook(500,20,P->HDoors[7].Hinge+FVector(0,43,110));Tap(EKeys::E);break;
   case 8: Check(P->HDoors[7].Target==0.f,TEXT("Door closing"));Next+=1.5f;break;
   case 9:{
    // The phone is silent until the three locks are checked: front door, kitchen window, cellar hatch.
    struct FL{double X,Y;FVector At;};
    const FL L[]={{700,0,FVector(820,HY,0)},{-720,350,FVector(-820,HY+350,100)},{720,-300,FVector(820,HY-300,-250)}};
    if(Sub==0){
     Check(P->HDoors[7].Open<.05f,TEXT("Door closed"));Shot();
     StandLook(650,-20,P->PhoneAt+FVector(0,0,90));Tap(EKeys::E);Sub=1;return false;
    }
    if(Sub==1){Check(!P->State->Answered&&P->State->Locks==0,TEXT("Phone stays silent until the locks are checked"));Sub=2;return false;}
    if(Sub<=4){
     if(Sub>2)Check(P->State->Locks&(1<<(Sub-3)),FString::Printf(TEXT("Lock %d checked"),Sub-3));
     const FL& K=L[Sub-2];StandLook(K.X,K.Y,K.At);Tap(EKeys::E);++Sub;return false;
    }
    Check(P->State->Locks==ShopRules::AllLocks&&!P->State->Answered,TEXT("All three locks checked, phone not yet answered"));
    Check(P->RingsHeard>=ShopRules::FirstRings,TEXT("Phone rings again"));
    StandLook(650,-20,P->PhoneAt+FVector(0,0,90));Tap(EKeys::E);Sub=0;break;}
   case 10: Check(P->State->Answered,TEXT("Phone answered"));Next+=1.6f;break;
   case 11:
    if(P->Panel!=0)return false;
    Check(!P->State->Power,TEXT("Fuse trips after the call"));Check(!P->Rooms[10].Lamp->IsVisible(),TEXT("Lights out"));
    StandLook(300,0,FVector(800,HY,150));Shot();break;
   case 12: StandLook(-700,-100,P->FuseAt+FVector(0,0,180));Tap(EKeys::E);break;
   case 13: Check(P->State->Power&&P->State->FuseReset,TEXT("Fuse reset"));
    Check(P->FirstHuntClock>0.f&&P->State->FirstHunt==0,TEXT("First hunt armed by the fuse"));P->FirstHuntClock=-1.f;Check(P->RoomLit(10),TEXT("Bedroom light back"));Sub=0;break;
   case 14:{
    // Five items, each picked up from where a player would stand.
    struct FPick{const TCHAR* Id;double X,Y;};
    static const FPick Picks[]={{TEXT("photo"),-575,220},{TEXT("card"),-140,-470},{TEXT("key"),-700,120},{TEXT("pills_0"),-740,300},{TEXT("battery_0"),-500,-420}};
    if(Sub>0)Check(P->State->Taken.Contains(Picks[Sub-1].Id),FString(TEXT("Took "))+Picks[Sub-1].Id);
    if(Sub==1&&Capture)Shot();
    if(Sub<5){const auto* I=Item(Picks[Sub].Id);if(I){StandLook(Picks[Sub].X,Picks[Sub].Y,I->Pos);Tap(EKeys::E);}++Sub;return false;}
    Check(P->State->Pills==1,TEXT("Pills in pocket"));
    P->State->Sanity=30;Tap(EKeys::Q);break;}
   case 15:
    Check(P->State->Pills==0&&FMath::IsNearlyEqual(P->State->Sanity,60.f,.5f),TEXT("Pills restore 30 sanity"));
    StandLook(610,190,P->Rooms[3].Switch);Tap(EKeys::E);break;
   case 16:
    Check(P->RoomLit(3),TEXT("Living room light on"));
    StandLook(525,230,P->Candles[0]);Tap(EKeys::E);break;
   case 17:
    Check(UGameplayStatics::DoesSaveGameExist(Prefix+TEXT("HSII_auto"),0),TEXT("Saved at the candle"));
    SaveSanity=P->State->Sanity;Sub=0;Count=P->ScareCount;
    StandLook(420,250,FVector(420,HY-200,120));break;
   case 18:{
    // Every director event, in the lit living room facing the open hall.
    if(Sub==11){
     Check(P->Events>=11,TEXT("Director events fired"));
     Check(P->State->DeadBulbs>>3&1,TEXT("Bulb blew"));
     Check(P->ScareCount>Count,TEXT("Lunge scare"));
     P->State->Power=true;break;
    }
    const float Before=P->State->Sanity;
    if(Sub==6)P->State->Power=true;
    P->DirectorEvent(Sub);
    if(Sub==2)Check(P->HDoors[2].Target==0.f||P->LastEvent==2,TEXT("Slam"));
    if(Sub==6)Check(!P->State->Power,TEXT("Fuse event cuts power"));
    if(Sub==7){Check(!P->Peeker->IsHidden()||P->State->Sanity<Before,TEXT("Peek"));Shot();}
    if(Sub==8){Next+=.15f;Shot();}
    Check(P->State->Sanity<=Before,FString::Printf(TEXT("Event %d unsettles"),Sub));
    ++Sub;Next+=.5f;return false;}
   case 19:
    // A hunt: sanity low, the director on. Hide in the bedroom wardrobe before it arrives.
    P->Rooms[3].Flicker=0;P->State->Sanity=90;P->SinceHunt=0;P->DirectorOn=false;P->FirstHuntClock=.02f;
    StandLook(340,450,P->HideSpots[1].Inside+FVector(0,0,40));break;
   case 20: Check(P->Haunting&&P->State->FirstHunt==1,TEXT("First hunt is scripted, at any sanity"));Tap(EKeys::E);break;
   case 21: Check(P->Hidden&&P->HideIndex==1,TEXT("Hidden in the closet"));Hold(EKeys::RightMouseButton,1.0);break;
   case 22: Check(P->BreathHeld>.5f,TEXT("Holding breath"));Shot();Mark=P->State->Sanity;P->HauntClock=3.f+ShopRules::HuntLength()-.05f;break;
   case 23: Check(!P->Haunting,TEXT("Hunt ends"));Check(P->State->FirstHunt==2,TEXT("First hunt survived"));Check(P->State->Sanity>Mark,TEXT("Relief after surviving"));Tap(EKeys::E);break;
   case 24:
    Check(!P->Hidden,TEXT("Out of the closet"));
    // Caught in the open: the scare, then the death screen.
    P->State->Sanity=10;P->SinceHunt=999;P->DirectorOn=true;break;
   case 25: Check(P->Haunting,TEXT("Second hunt"));P->HauntClock=3.5f;P->Ghost->SetActorHiddenInGame(false);
    P->Ghost->SetActorLocation(P->GetActorLocation()-FVector(0,0,92)+P->GetActorForwardVector()*40);break;
   case 26: Check(P->Panel==10,TEXT("Caught: scare plays"));Shot();P->DirectorOn=false;break;
   case 27: if(P->Panel!=5)return false;Mark=P->State->PlayTime;Shot();Tap(EKeys::Enter);break;
   case 28:
    Check(P->Panel==0&&P->State->House,TEXT("Reloaded from the candle"));
    Check(FMath::IsNearlyEqual(P->State->Sanity,SaveSanity,.5f),TEXT("Sanity restored from the save"));
    Check(FVector::Dist2D(P->GetActorLocation(),P->Candles[0])<200,TEXT("Back at the candle"));
    Check(P->State->PlayTime>=Mark,TEXT("Retry does not rewind the play clock"));
    Check(P->State->FirstHunt==0&&P->FirstHuntClock>0.f,TEXT("First hunt re-armed after a reload"));P->FirstHuntClock=-1.f;
    P->DirectorOn=false;Sub=0;
    StandLook(450,430,P->DrawerAt+FVector(0,0,80));break;
   case 29:{
    // Wrong code first (000), then 4-0-6: the digits on the key, the photograph and the card.
    static const FString Seq=TEXT("EEE++++EE++++++E");
    if(Sub==3)Check(P->LockCount==0&&!P->State->Ended,TEXT("Wrong drawer code rejected"));
    if(Sub<Seq.Len()){Tap(Seq[Sub++]==TEXT('+')?EKeys::Up:EKeys::E);return false;}
    Check(P->State->Ended&&P->State->DrawerOpen,TEXT("Items in the drawer: 4-0-6 opens the lock"));Next+=2.8f;break;}
   case 30: if(P->Panel==0)return false;Check(P->Panel==6,TEXT("End of chapter"));Shot();Tap(EKeys::N);break;
   case 31:
    Check(P->State->Chapter==2&&P->AreaOf(P->GetActorLocation())==4,TEXT("Second chapter in house"));
    StandLook(730,0,FVector(810,HY,120));Sub=0;Next+=.6f;break;
   case 32:
   case 38:{
    if(Step==38&&Sub==0){
     Check(P->AreaOf(P->GetActorLocation())==3,TEXT("Store threshold"));
     P->SetActorLocation({100,350,92});
    }
    // Reject 000, then exercise the dial through input events.
    const FString Sequence=Step==32?TEXT("EEE++E++++E+++E"):TEXT("++++E+E+++E");
    if(Sub==3&&Step==32)Check(P->LockCount==0&&P->AreaOf(P->GetActorLocation())==4,TEXT("Rejected incorrect count"));
    if(Sub<Sequence.Len()){Tap(Sequence[Sub++]==TEXT('+')?EKeys::Up:EKeys::E);return false;}
    break;}
   case 33:
    Check(P->AreaOf(P->GetActorLocation())==1,TEXT("Cup, book and sheet count opens street"));
    P->SetActorLocation({1390,-5800,92});Next+=1.f;break;
   case 34: Tap(EKeys::E);break;
   case 35:
    Check(P->State->Chapter==3&&P->AreaOf(P->GetActorLocation())==2,TEXT("Library threshold"));
    P->SetActorLocation({-510,12200,92});Tap(EKeys::E);break;
   case 36:
    Check(P->State->MemoryStep==1,TEXT("Photograph examined"));
    P->SetActorLocation({-560,12000,92});Tap(EKeys::E);break;
   case 37:
    Check(P->AreaOf(P->GetActorLocation())==1,TEXT("Library return"));
    P->SetActorLocation({3920,-6000,92});Tap(EKeys::E);Sub=0;break;
   case 39:
    Check(P->Panel==6&&P->State->Chapter==3,TEXT("Reversed sequence ends third chapter"));Shot();Tap(EKeys::Enter);break;
   case 40:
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
