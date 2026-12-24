#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "SACharacter.generated.h"

class UCameraComponent;
class USpotLightComponent;
class UInputAction;
class UInputMappingContext;
class ASAPickup;
class ASAStalker;
class ASAGameMode;

UCLASS()
class STILLAWAKE_API ASACharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASACharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PIC) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> FlashPivot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpotLightComponent> Flashlight;

	// tweak these in the editor (select the player pawn class defaults) or here
	UPROPERTY(EditAnywhere, Category = "Tuning") float WalkSpeed = 230.f;
	UPROPERTY(EditAnywhere, Category = "Tuning") float RunSpeed = 430.f;
	UPROPERTY(EditAnywhere, Category = "Tuning") float MouseSens = 0.08f;
	UPROPERTY(EditAnywhere, Category = "Tuning") float FlashLumens = 900.f;
	UPROPERTY(EditAnywhere, Category = "Tuning") float ExposureBias = -2.5f; // 0 was way too bright with the torch
	UPROPERTY(EditAnywhere, Category = "Tuning") float UseDistance = 190.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) float Stamina = 1.f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) float FlashFactor = 1.f; // drops during flicker
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) bool bRunning = false;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) TObjectPtr<ASAPickup> FocusItem;

	void StartFlicker(float Dur) { FlickerT = Dur; FlickSub = 0.f; }
	bool IsFlickering() const { return FlickerT > 0.f; }
	void SetFrozen(bool b) { bFrozen = b; }
	void OnCaught(ASAStalker* By);
	FVector EyeLocation() const;
	FVector EyeForward() const;

	// for poking at it from python while testing
	UFUNCTION(BlueprintCallable) void DebugLookAt(FVector Target);
	UFUNCTION(BlueprintCallable) void DebugUse() { Use(); }

private:
	void BuildInput();
	void Move(const FInputActionValue& V);
	void Look(const FInputActionValue& V);
	void RunOn() { bRunHeld = true; }
	void RunOff() { bRunHeld = false; }
	void Use();
	void Confirm();
	void PauseKey();
	void QuitKey();
	void GodKey();

	void UpdateFlashlight(float dt, float Fear);
	void UpdatePost(float dt);
	void FindFocus();
	ASAGameMode* GM() const;

	UPROPERTY() TObjectPtr<UInputMappingContext> IMC;
	UPROPERTY() TObjectPtr<UInputAction> IA_Move;
	UPROPERTY() TObjectPtr<UInputAction> IA_Look;
	UPROPERTY() TObjectPtr<UInputAction> IA_Run;
	UPROPERTY() TObjectPtr<UInputAction> IA_Use;
	UPROPERTY() TObjectPtr<UInputAction> IA_Confirm;
	UPROPERTY() TObjectPtr<UInputAction> IA_Pause;
	UPROPERTY() TObjectPtr<UInputAction> IA_Quit;
	UPROPERTY() TObjectPtr<UInputAction> IA_God;

	UPROPERTY() TObjectPtr<ASAStalker> CaughtBy;

	bool bFrozen = true;
	bool bRunHeld = false;
	bool bExhausted = false;
	float MoveFwd = 0.f;
	float BobPhase = 0.f, LastStepSin = 0.f;
	float FlickerT = 0.f, FlickSub = 0.f, NextFlicker = 10.f;
	FRotator FlashRot = FRotator::ZeroRotator;
	float NearDim = 1.f;
	FVector CamBase = FVector(0.f, 0.f, 64.f);
	float CaughtT = 0.f;
};
