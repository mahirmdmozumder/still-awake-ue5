#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SAPickup.generated.h"

class UPointLightComponent;

// one of the three lost things. 0 = bear, 1 = music box, 2 = photo
// all three placeholder models are built in the constructor, OnConstruction hides the ones you dont need
UCLASS()
class STILLAWAKE_API ASAPickup : public AActor
{
	GENERATED_BODY()

public:
	ASAPickup();
	virtual void OnConstruction(const FTransform& Xf) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = 0, ClampMax = 2)) int32 ItemIndex = 0;
	UPROPERTY(EditAnywhere, Category = "Item") float GlowLumens = 60.f;

	FString FoundText;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Bear;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Box;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Photo;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Glow;

private:
	float T = 0.f;
};
