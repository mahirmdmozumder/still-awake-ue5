#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SAWallEye.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

// eye in the wall. follows you, blinks, squints in the torch, shuts if you get too close
// actor scale = radius in cm, +X out of the wall. meshes from build_gore.py
UCLASS()
class STILLAWAKE_API ASAWallEye : public AActor
{
	GENERATED_BODY()

public:
	ASAWallEye();

	virtual void OnConstruction(const FTransform& Xf) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Tuning") float MaxTurn = 60.f; // degrees
	UPROPERTY(EditAnywhere, Category = "Tuning") float WakeDistance = 2500.f; // further = just drifts around

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Socket;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Pivot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Ball;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LidUp;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LidLow;

private:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> EyeMat;

	FRotator Look = FRotator::ZeroRotator;
	FRotator Jitter = FRotator::ZeroRotator;
	FRotator Drift = FRotator::ZeroRotator;
	float JitterT = 0.f, DriftT = 0.f;
	float BlinkT = 3.f, BlinkPhase = -1.f;
	float LitAmt = 0.f;
};
