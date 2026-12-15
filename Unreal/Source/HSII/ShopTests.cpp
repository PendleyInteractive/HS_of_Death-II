#include "ShopRules.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Shop.h"
#include "Kismet/GameplayStatics.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopRulesTest,"HSII.Shop.Progression",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FShopRulesTest::RunTest(const FString&){
 TestFalse(TEXT("Card alone"),ShopRules::Unlock(1,6));
 TestTrue(TEXT("Keeper then dial"),ShopRules::Unlock(2,6));
 TestEqual(TEXT("Expired"),ShopRules::Outcome(0,true,1),-1);
 TestEqual(TEXT("Together"),ShopRules::Outcome(1,true,1),2);
 TestEqual(TEXT("Alone"),ShopRules::Outcome(1,true,-1),1);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopSaveTest,"HSII.Shop.Checkpoint",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FShopSaveTest::RunTest(const FString&){
 for(int32 Relationship:{-1,1}){
  auto Original=NewObject<UShopSave>();
  Original->Stage=4;
  Original->Chimes=2;
  Original->Trust=Relationship;
  Original->Position=FVector(-370,360,96);
  TArray<uint8> Buffer;
  if(!TestTrue(TEXT("Serialize checkpoint"),UGameplayStatics::SaveGameToMemory(Original,Buffer)))return false;
  auto Restored=Cast<UShopSave>(UGameplayStatics::LoadGameFromMemory(Buffer));
  if(!TestNotNull(TEXT("Restore store state"),Restored))return false;
  TestEqual(TEXT("Evidence stage"),Restored->Stage,4);
  TestEqual(TEXT("Keeper trust"),Restored->Trust,Relationship);
  TestEqual(TEXT("Chime continuation"),ShopRules::Chime(Restored->Chimes,6),3);
  TestTrue(TEXT("Position"),Original->Position.Equals(Restored->Position));
 }
 return true;
}
#endif
