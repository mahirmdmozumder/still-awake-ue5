#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SAStalker.generated.h"

class UAudioComponent;
class UMaterialInstanceDynamic;
class ASACharacter;

// the thing in the house. only moves when its not lit + not looked at.
// meshes come from Scripts/build_creature.py (/Game/Creature), posed by rotating the scene comps
UCLASS()
class STILLAWAKE_API ASAStalker : public ACharacter
{
	GENERATED_BODY()

public:
	ASAStalker();

	virtual void OnConstruction(const FTransform& Xf) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Tuning") float ActivateAfter = 8.f; // seconds into the game
	UPROPERTY(EditAnywhere, Category = "Tuning") float SeeDistance = 2000.f;
	UPROPERTY(EditAnywhere, Category = "Tuning") float SeeAngle = 30.f; // degrees from where you're looking
	UPROPERTY(EditAnywhere, Category = "Tuning") float CatchDistance = 85.f;
	UPROPERTY(EditAnywhere, Category = "Tuning") TArray<float> SpeedPerItem = { 230.f, 270.f, 310.f, 360.f };

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) bool bActive = false;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) bool bSeen = false;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) float PathDist = 99999.f;

	UFUNCTION(BlueprintCallable) bool TeleportNear(float MinPath, float MaxPath);
	void OnCaughtPlayer(ASACharacter* P);
	FVector FaceLocation() const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Head;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Jaw;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> ArmL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> ArmR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UAudioComponent> Breath;

	// for checking poses from python
	UFUNCTION(BlueprintCallable) void DebugPose(float Close) { NewPose(Close); }

private:
	bool CanSee(const ASACharacter* P) const;
	bool VisibleFrom(const ASACharacter* P, const FVector& Point) const;
	void NewPose(float Close = -1.f);
	void UpdateEyes(ASACharacter* P, float dt);
	void Twitch();
	void Lurch(ASACharacter* P, float Dist);

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> EyeMat;

	float EyeGlow = 0.f;
	float TwitchT = 0.f;
	float StareT = 0.f, StepT = 0.f; // stare lurch
	bool bEverLurched = false;
	FRotator JumpHead = FRotator::ZeroRotator;
	float Hesitate = 0.f;
	float SinceSeen = 0.f;
	float RepathT = 0.f, PathT = 0.f;
	bool bWasSeen = false;
	bool bEverSeen = false;
	bool bJumpscare = false;
};
