#include "Shop.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "GameFramework/PlayerController.h"
#include "Components/SpotLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#if WITH_EDITOR
#include "Tests/AutomationEditorCommon.h"
#endif

// Dispatch real controller events on separate ticks. Warp only between stations.
class FShopRoute final : public IAutomationLatentCommand {
 FAutomationTestBase* Test;
 double Deadline=FPlatformTime::Seconds()+300;
 float Next=0;
 int32 Step=0, Route=0, Base=0;
 double StartX=0;
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("HSIICapture"));
 FKey Held;
 double ReleaseAt=0;
 TSet<FString> Pictured;
 FString Prefix=FGuid::NewGuid().ToString()+TEXT("_");
public:
 explicit FShopRoute(FAutomationTestBase* InTest):Test(InTest){}
 bool Update() override {
  if(FPlatformTime::Seconds()>Deadline){
   Test->AddError(FString::Printf(TEXT("Route timed out at step %d"),Step));return true;
  }
  UWorld* World=nullptr;
  for(const auto& Context:GEngine->GetWorldContexts()){
   if(Context.WorldType==EWorldType::PIE||Context.WorldType==EWorldType::Game){ World=Context.World(); break; }
  }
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
  // Story scenes: capture the second line of each, then read through, taking the first option at menus.
  if(P->Panel==11){
   if(Capture&&P->Story.Lines>=2&&!Pictured.Contains(P->Story.Scene)){Pictured.Add(P->Story.Scene);PC->ConsoleCommand(TEXT("Shot"));Next+=0.2f;return false;}
   Tap(P->Story.Options.Num()?EKeys::One:EKeys::Enter);return false;
  }
  auto At=[P](double X,double Y){P->SetActorLocation(FVector(X,Y,100),false,nullptr,ETeleportType::TeleportPhysics);};
  auto Check=[&](bool Ok,const TCHAR* Label){
   if(!Ok)Test->AddError(FString::Printf(TEXT("Branch %d step %d: %s"),Route,Step,Label));
  };
  switch(Step){
   case 0: Check(P->Panel==1,TEXT("Main menu")); Tap(EKeys::P);break; // P: the prototype route
   case 1: Check(P->Panel==2,TEXT("Opening")); Tap(EKeys::Gamepad_FaceButton_Bottom);break;
   case 2: Check(P->Panel==0,TEXT("Exploration"));StartX=P->GetActorLocation().X;Tap(EKeys::W);Next+=0.5f;break;
   case 3: if(Capture)PC->ConsoleCommand(TEXT("Shot"));Check(P->GetActorLocation().X>StartX+20,TEXT("Forward movement"));Tap(EKeys::F);break;
   case 4: Check(!P->Torch->IsVisible(),TEXT("Torch off"));Tap(EKeys::F);Step=50;return false;
   // Prelude: the flat, the street, the school library, then into the shop.
   case 50: Check(P->Torch->IsVisible()&&AShopPawn::AreaOf(P->GetActorLocation())==0&&!P->State->Phone,TEXT("Home start"));At(60,5880);Tap(EKeys::E);break;
   case 51: Check(P->State->Phone&&P->Seen(TEXT("hs2_frame")),TEXT("Phone answered, call scene played"));At(400,6000);PC->SetControlRotation(FRotator::ZeroRotator);Tap(EKeys::F);Step=96;return false;
   // Wait for the hall light to fail only after the torch key is released (a long hold would overload it).
   case 96: Next+=2.8f;Step=52;return false;
   case 52: Check(!P->Apparition->IsHidden(),TEXT("Apparition at the door"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=53;return false;
   case 53: Tap(EKeys::F);break;
   case 54: Check(P->ApparitionDone&&P->Apparition->IsHidden(),TEXT("Apparition gone when lit"));Step=70;return false;
   // House scares: the corner figure while the television is on, the kitchen chair, the breathing.
   case 70: At(800,5980);PC->SetControlRotation(FRotator(-5,80,0));Next+=0.3f;Step=71;return false;
   case 71: Check(P->TvDone&&!P->Glimpse->IsHidden(),TEXT("Figure in the corner"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=72;return false;
   case 72: PC->SetControlRotation(FRotator(-5,102,0));Next+=0.2f;Step=73;return false;
   case 73: Check(P->GlimpseDone&&P->Glimpse->IsHidden(),TEXT("Corner figure gone when looked at"));At(950,5550);PC->SetControlRotation(FRotator::ZeroRotator);Next+=0.2f;Step=74;return false;
   case 74: Check(!P->ChairDone,TEXT("Chair still while watched"));PC->SetControlRotation(FRotator(0,180,0));Next+=0.2f;Step=75;return false;
   case 75: Check(P->ChairDone&&P->KitchenChair->GetActorLocation().Y>5780,TEXT("Chair moved behind your back"));PC->SetControlRotation(FRotator(-12,63,0));Next+=0.3f;Step=76;return false;
   case 76: if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=77;return false;
   case 77: At(-150,6000);PC->SetControlRotation(FRotator(-5,85,0));Next+=0.3f;Step=82;return false;
   case 82: Check(P->BreathDone,TEXT("Breathing in the bedroom"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Base=P->ScareCount;Next+=0.3f;Step=83;return false;
   // Jump scares: turn round to the breathing, the street lamps cutting out, the library exit.
   case 83: PC->SetControlRotation(FRotator(-5,265,0));Next+=0.15f;Step=84;return false;
   case 84: Check(P->ScareCount>Base&&P->BedScareDone,TEXT("Scare behind you in the bedroom"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=1.0f;Step=78;return false;
   case 78: At(1250,6000);Tap(EKeys::E);Step=55;return false;
   case 55: Check(AShopPawn::AreaOf(P->GetActorLocation())==1&&P->CardTime>0,TEXT("Street with card"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=3.8f;Step=56;return false;
   case 56: Check(P->CardTime<=0,TEXT("Street card faded"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=85;return false;
   case 85: Base=P->ScareCount;At(2000,-6000);PC->SetControlRotation(FRotator::ZeroRotator);Next+=1.65f;Step=86;return false;
   case 86: Check(P->ScareCount>Base&&P->StreetScareDone,TEXT("Street lamps out, then the scare"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=1.0f;Step=79;return false;
   case 79: At(3950,-6000);Tap(EKeys::E);Step=57;return false;
   case 57: Check(AShopPawn::AreaOf(P->GetActorLocation())==1,TEXT("Shop locked before photograph"));At(1390,-5760);Tap(EKeys::E);break;
   case 58: Check(AShopPawn::AreaOf(P->GetActorLocation())==2,TEXT("School library"));Next+=3.8f;Step=80;return false;
   case 80: if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=81;return false;
   case 81: At(-560,12200);Tap(EKeys::E);Step=59;return false;
   case 59: Check(P->State->Photo&&P->Panel==9&&P->Inspecting==1,TEXT("Photograph inspected"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=60;return false;
   case 60: Tap(EKeys::E);break;
   case 61: Check(P->Panel==0&&P->Seen(TEXT("s_kitchen")),TEXT("Photograph put away, kitchen scene played"));Base=P->ScareCount;At(-400,12000);PC->SetControlRotation(FRotator(0,180,0));Next+=0.15f;Step=87;return false;
   case 87: Check(P->ScareCount>Base&&P->LibScareDone,TEXT("Scare at the library exit"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=1.0f;Step=88;return false;
   // The hunt: the door is locked, hide under a table, hold your breath, come out, stun it with the torch.
   case 88: Check(P->Hunt&&!P->Hunter->IsHidden(),TEXT("Hunt begins"));At(-600,12000);Tap(EKeys::E);Step=89;return false;
   case 89: Check(AShopPawn::AreaOf(P->GetActorLocation())==2,TEXT("Door locked during the hunt"));At(-250,11850);Tap(EKeys::E);Step=90;return false;
   case 90: Check(P->Hidden,TEXT("Hiding under the table"));PC->SetControlRotation(FRotator(0,90,0));Hold(EKeys::RightMouseButton,1.0);Step=91;return false;
   case 91: Check(P->BreathHeld>.5f&&!P->Gasping,TEXT("Holding breath"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=92;return false;
   case 92: Tap(EKeys::E);Step=93;return false;
   case 93: Check(!P->Hidden,TEXT("Out of hiding"));PC->SetControlRotation(FRotator::ZeroRotator);P->Hunter->SetActorLocation(P->GetActorLocation()+FVector(500,0,-100));Hold(EKeys::F,1.0);Step=94;return false;
   case 94: Check(P->StunClock>=0,TEXT("Torch overload stuns it"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));P->HuntClock=0.05f;Next+=0.3f;Step=95;return false;
   case 95: Check(!P->Hunt,TEXT("The lights return"));At(-600,12000);Tap(EKeys::E);Step=62;return false;
   case 62: Check(AShopPawn::AreaOf(P->GetActorLocation())==1,TEXT("Back on the street"));At(3950,-6000);Tap(EKeys::E);break;
   case 63: Check(AShopPawn::AreaOf(P->GetActorLocation())==3&&P->Seen(TEXT("s_corner_shop")),TEXT("Into the corner shop, shop scene played"));Step=5;return false;
   case 5: {FHitResult Hit;World->LineTraceSingleByChannel(Hit,FVector(260,0,100),FVector(530,0,100),ECC_Visibility);Check(Hit.GetActor()==P->Door,TEXT("Locked door collision"));} At(100,-320);Tap(EKeys::E);break;
   case 6: Check(P->State->Stage==1,TEXT("Evidence"));Tap(EKeys::I);Step=31;return false;
   case 31: Check(P->Panel==7,TEXT("Evidence viewed"));Tap(EKeys::I);break;
   case 32: Check(P->Panel==0,TEXT("Evidence closed"));At(-250,-470);Tap(EKeys::E);Step=33;return false;
   case 33: Check(P->State->Receipt&&P->Panel==9,TEXT("Receipt inspected"));Tap(EKeys::E);break;
   case 34: Check(P->Panel==0,TEXT("Inspection closed"));Tap(EKeys::Gamepad_FaceButton_Right);break;
   // Mouse: click the pause menu's Settings button, then hover the second settings row (the HUD's own areas).
   case 35: Check(P->Panel==8,TEXT("Pause menu"));
    if(const FMenuHit* B=P->FindMenuHit(EKeys::S)){P->TestMouse=B->Box.GetCenter();P->TestMouseSet=P->TestClick=true;}
    else{Check(false,TEXT("Pause menu has a clickable Settings button"));Tap(EKeys::S);}
    break;
   case 36: Check(P->Panel==3,TEXT("Settings from pause (mouse click)"));
    if(const FMenuHit* R=P->FindMenuHit(EKeys::Enter,1)){P->TestMouse=R->Box.GetCenter();P->TestMouseSet=true;}
    else{Check(false,TEXT("Settings rows are clickable"));Tap(EKeys::Down);}
    break;
   case 37: Check(P->Row==1,TEXT("Settings row"));Tap(EKeys::Gamepad_FaceButton_Right);break;
   case 38: Check(P->Panel==8,TEXT("Back to pause"));Tap(EKeys::Enter);break;
   case 39: Check(P->Panel==0,TEXT("Resumed"));Tap(EKeys::F5);Step=7;return false;
   case 7: At(100,320);Tap(EKeys::F9);break;
   case 8: Check(P->GetActorLocation().Y<0,TEXT("Manual load"));At(100,320);Tap(EKeys::E);break;
   case 9: if(FParse::Param(FCommandLine::Get(),TEXT("HSIICapture"))){PC->ConsoleCommand(TEXT("Shot"));}Check(P->Panel==4,TEXT("Talk"));Tap(Route?EKeys::Three:EKeys::One);break;
   case 10: if(Route){Check(P->State->Asked&&P->Panel==4,TEXT("Asked about chimes"));Tap(EKeys::Gamepad_DPad_Down);}break;
   case 11: if(Route){Check(P->Choice==1,TEXT("Dialogue cursor"));Tap(EKeys::Gamepad_FaceButton_Bottom);}break;
   case 12: case 13: break;
   case 14: Check(P->State->Trust==(Route?-1:1)&&P->Panel==0,TEXT("Dialogue branch"));At(-400,0);Tap(EKeys::E);break;
   case 15: Check(P->State->Chimes==0,TEXT("Wrong order"));At(-400,360);Tap(EKeys::E);break;
   case 16: At(-400,-360);Tap(EKeys::E);break;
   case 17: At(-400,0);Tap(EKeys::E);break;
   case 18: Check(P->State->Stage==2&&P->Door->GetActorLocation().Z>500,TEXT("Door open"));At(690,0);Tap(EKeys::E);break;
   case 19: Check(P->State->Stage==2,TEXT("Reject incorrect dial"));Tap(EKeys::Q);break;
   case 20: case 21: case 22: case 23: case 24: Tap(EKeys::Gamepad_FaceButton_Left);break;
   case 25: Check(P->Dial==6,TEXT("Dial"));Tap(EKeys::E);break;
   case 26: if(FParse::Param(FCommandLine::Get(),TEXT("HSIICapture"))){PC->ConsoleCommand(TEXT("Shot"));}Check(P->State->Stage==3,TEXT("Timed encounter"));if(Route==1){Next+=0.1f;Step=40;return false;} Step=28;return false;
   case 40: PC->SetControlRotation(FRotator(-8,180,0));Next+=0.3f;Step=41;return false;
   case 41: if(FParse::Param(FCommandLine::Get(),TEXT("HSIICapture"))){PC->ConsoleCommand(TEXT("Shot"));}Next+=9.5f;Step=27;return false;
   case 27: Check(P->Panel==5&&!P->DeathReason.IsEmpty(),TEXT("Death"));if(FParse::Param(FCommandLine::Get(),TEXT("HSIICapture"))){PC->ConsoleCommand(TEXT("Shot"));}Next+=0.3f;Step=43;return false;
   case 43: Tap(EKeys::Enter);Step=18;Route=2;return false;
   case 28: Check(!P->Stalker->IsHidden(),TEXT("Pursuer visible"));At(1210,0);Tap(EKeys::E);break;
   case 29: Check(P->Panel==6,TEXT("Exit"));if(FParse::Param(FCommandLine::Get(),TEXT("HSIICapture"))){PC->ConsoleCommand(TEXT("Shot"));}Next+=0.3f;Step=42;return false;
   case 42: Tap(EKeys::Enter);Step=29;break;
   case 30:
    if(!Route){Route=1;Step=0;return false;}
    P->SlotPrefix.Empty();
    for(const TCHAR* Slot:{TEXT("HSII_auto"),TEXT("HSII_manual"),TEXT("HSII_settings")})
     UGameplayStatics::DeleteGameInSlot(Prefix+Slot,0);
    return true;
  }
  ++Step;return false;
 }
};
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopPlayTest,"HSII.Shop.Route",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::EngineFilter)
bool FShopPlayTest::RunTest(const FString&){
#if WITH_EDITOR
 if(GIsEditor){ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));}
#endif
 ADD_LATENT_AUTOMATION_COMMAND(FShopRoute(this));
#if WITH_EDITOR
 if(GIsEditor){ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());}
#endif
 return true;
}
#endif
