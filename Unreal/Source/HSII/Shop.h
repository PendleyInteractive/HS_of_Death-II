#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "Shop.generated.h"

UCLASS()
class UShopSave : public USaveGame {
 GENERATED_BODY()
public:
 UPROPERTY(BlueprintReadOnly) int32 Stage=0;
 UPROPERTY(BlueprintReadOnly) int32 Trust=0;
 UPROPERTY() int32 Chimes=0;
 UPROPERTY() FVector Position=FVector(0,0,100);
};
UCLASS()
class AShopPawn : public ACharacter {
 GENERATED_BODY()
public:
 AShopPawn();
 virtual void Tick(float Dt) override;
 virtual void BeginPlay() override;
 UPROPERTY() TObjectPtr<UShopSave> State;
 UPROPERTY() TObjectPtr<class USpotLightComponent> Torch;
 UPROPERTY() TObjectPtr<class UPointLightComponent> Light;
 UPROPERTY() TObjectPtr<AActor> Door;
 UPROPERTY() TObjectPtr<class UTexture2D> Cover;
 FString Prompt,Message,Typed,SlotPrefix;
 int32 Panel=1, Dial=0;
 float Timer=0,Notice=0;
 bool Steady=false;
 float Phase=0, FootTime=0;
 UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Parts;
 UPROPERTY() TObjectPtr<class UAudioComponent> Footsteps;
 TArray<FVector> Rest;
 bool Subtitles=true;
 FString Caption;
 float CaptionTime=0;
 float Volume=0.75f, NextNoise=12.f;
 UPROPERTY() TObjectPtr<class USoundAttenuation> Spatial;
 UPROPERTY() TMap<FName,TObjectPtr<class USoundBase>> Sounds;
 void Cue(FName Name, FVector Where, float Pitch=1.f);
 void Save(const FString& Slot);
 void Load(const FString& Slot);
};
UCLASS()
class AShopHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
UCLASS()
class AShopMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AShopMode();
};
