#include "ShopRules.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopRulesTest,"HSII.Shop.Progression",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FShopRulesTest::RunTest(const FString&){
 TestFalse(TEXT("Card alone"),ShopRules::Unlock(1,6));
 TestTrue(TEXT("Keeper then dial"),ShopRules::Unlock(2,6));
 TestEqual(TEXT("Expired"),ShopRules::Outcome(0,true,1),-1);
 TestEqual(TEXT("Together"),ShopRules::Outcome(1,true,1),2);
 TestEqual(TEXT("Alone"),ShopRules::Outcome(1,true,-1),1);
 return true;
}
#endif
