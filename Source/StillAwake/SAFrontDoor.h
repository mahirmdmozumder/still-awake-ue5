#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SAFrontDoor.generated.h"

class UBoxComponent;
class URectLightComponent;

// double front door. locked until you have all 3 things, then it swings open a crack and light comes in.
// local X = across the door, +Y = outside
UCLASS()
class STILLAWAKE_API ASAFrontDoor : public AActor
{
	GENERATED_BODY()

public:
	ASAFrontDoor();
	virtual void OnConstruction(const FTransform& Xf) override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable) void Open();

	UPROPERTY(EditAnywhere, Category = "Door") float Width = 400.f;
	UPROPERTY(EditAnywhere, Category = "Door") float Height = 250.f;
	UPROPERTY(EditAnywhere, Category = "Door") float OpenAngle = 22.f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) bool bOpen = false;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> HingeL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> HingeR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LeafL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LeafR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Outside;  // bright "morning" behind the door
	UPROPERTY(VisibleAnywhere) TObjectPtr<URectLightComponent> Light;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Trigger;

private:
	float OpenT = 0.f;
	float LockedCd = 0.f;
	bool bPlayerInside = false;
};
