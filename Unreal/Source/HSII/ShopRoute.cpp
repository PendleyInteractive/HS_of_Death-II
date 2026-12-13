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
 double Deadline=FPlatformTime::Seconds()+90;
 float Next=0;
 int32 Step=0, Route=0;
 double StartX=0;
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("HSIICapture"));
 FKey Held;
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
  if(Held.IsValid()){Send(Held,IE_Released);Held=FKey();return false;}
  auto Tap=[&](FKey Key){Send(Key,IE_Pressed);Held=Key;};
  auto At=[P](double X,double Y){P->SetActorLocation(FVector(X,Y,100),false,nullptr,ETeleportType::TeleportPhysics);};
  auto Check=[&](bool Ok,const TCHAR* Label){
   if(!Ok)Test->AddError(FString::Printf(TEXT("Branch %d step %d: %s"),Route,Step,Label));
  };
  switch(Step){
   case 0: Check(P->Panel==1,TEXT("Main menu")); Tap(EKeys::Enter);break;
   case 1: Check(P->Panel==2,TEXT("Opening")); Tap(EKeys::Gamepad_FaceButton_Bottom);break;
   case 2: Check(P->Panel==0,TEXT("Exploration"));StartX=P->GetActorLocation().X;Tap(EKeys::W);Next+=0.5f;break;
   case 3: if(Capture)PC->ConsoleCommand(TEXT("Shot"));Check(P->GetActorLocation().X>StartX+20,TEXT("Forward movement"));Tap(EKeys::F);break;
   case 4: Check(!P->Torch->IsVisible(),TEXT("Torch off"));Tap(EKeys::F);Step=50;return false;
   // Prelude: the flat, the street, the school library, then into the shop.
   case 50: Check(P->Torch->IsVisible()&&AShopPawn::AreaOf(P->GetActorLocation())==0&&!P->State->Phone,TEXT("Home start"));At(60,5880);Tap(EKeys::E);break;
   case 51: Check(P->State->Phone,TEXT("Phone answered"));At(400,6000);PC->SetControlRotation(FRotator::ZeroRotator);Tap(EKeys::F);Next+=2.8f;break;
   case 52: Check(!P->Apparition->IsHidden(),TEXT("Apparition at the door"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=53;return false;
   case 53: Tap(EKeys::F);break;
   case 54: Check(P->ApparitionDone&&P->Apparition->IsHidden(),TEXT("Apparition gone when lit"));At(1250,6000);Tap(EKeys::E);break;
   case 55: Check(AShopPawn::AreaOf(P->GetActorLocation())==1&&P->CardTime>0,TEXT("Street with card"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=56;return false;
   case 56: At(3950,-6000);Tap(EKeys::E);break;
   case 57: Check(AShopPawn::AreaOf(P->GetActorLocation())==1,TEXT("Shop locked before photograph"));At(1390,-5760);Tap(EKeys::E);break;
   case 58: Check(AShopPawn::AreaOf(P->GetActorLocation())==2,TEXT("School library"));At(-560,12200);Tap(EKeys::E);break;
   case 59: Check(P->State->Photo&&P->Panel==9&&P->Inspecting==1,TEXT("Photograph inspected"));if(Capture)PC->ConsoleCommand(TEXT("Shot"));Next+=0.3f;Step=60;return false;
   case 60: Tap(EKeys::E);break;
   case 61: Check(P->Panel==0,TEXT("Photograph put away"));At(-600,12000);Tap(EKeys::E);break;
   case 62: Check(AShopPawn::AreaOf(P->GetActorLocation())==1,TEXT("Back on the street"));At(3950,-6000);Tap(EKeys::E);break;
   case 63: Check(AShopPawn::AreaOf(P->GetActorLocation())==3,TEXT("Into the corner shop"));Step=5;return false;
   case 5: {FHitResult Hit;World->LineTraceSingleByChannel(Hit,FVector(260,0,100),FVector(530,0,100),ECC_Visibility);Check(Hit.GetActor()==P->Door,TEXT("Locked door collision"));} At(100,-320);Tap(EKeys::E);break;
   case 6: Check(P->State->Stage==1,TEXT("Evidence"));Tap(EKeys::I);Step=31;return false;
   case 31: Check(P->Panel==7,TEXT("Evidence viewed"));Tap(EKeys::I);break;
   case 32: Check(P->Panel==0,TEXT("Evidence closed"));At(-250,-470);Tap(EKeys::E);Step=33;return false;
   case 33: Check(P->State->Receipt&&P->Panel==9,TEXT("Receipt inspected"));Tap(EKeys::E);break;
   case 34: Check(P->Panel==0,TEXT("Inspection closed"));Tap(EKeys::Gamepad_FaceButton_Right);break;
   case 35: Check(P->Panel==8,TEXT("Pause menu"));Tap(EKeys::S);break;
   case 36: Check(P->Panel==3,TEXT("Settings from pause"));Tap(EKeys::Down);break;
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
