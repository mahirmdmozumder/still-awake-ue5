#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SAGameMode.generated.h"

class ASACharacter;
class ASAStalker;
class ASAPickup;
class ASAFrontDoor;
class UAudioComponent;

UENUM(BlueprintType)
enum class ESAState : uint8
{
	Title,
	Play,
	Caught,
	Dead,
	Win
};

struct FSAMsg
{
	FText Text;
	float T = 0.f; // negative = still waiting
	float Dur = 3.f;
	FLinearColor Col = FLinearColor::White;
};

UCLASS()
class STILLAWAKE_API ASAGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASAGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) ESAState State = ESAState::Title;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) int32 ItemsGot = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) bool bDoorOpen = false;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) float PlayTime = 0.f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) float StateTime = 0.f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) float Fear = 0.f; // 0..1, how close it is
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) float Nerve = 1.f;  // drains while you stare at it
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) bool bGod = false;
	float BestTime = 0.f;
	float PickupFlash = 0.f;

	TArray<FSAMsg> Msgs;
	void Say(const FString& S, float Delay, float Dur, FLinearColor Col = FLinearColor(0.88f, 0.85f, 0.8f));

	// called by the player
	void Confirm(); // enter / click
	void TogglePause();
	void QuitToTitle();
	void ItemTaken(ASAPickup* Item);
	void Caught();
	void Escaped();

	UFUNCTION(BlueprintCallable) void DebugStart() { StartGame(); }
	UFUNCTION(BlueprintCallable) void DebugGod(bool b) { bGod = b; }

	ASACharacter* Player() const;
	UPROPERTY() TObjectPtr<ASAStalker> Stalker;
	UPROPERTY() TObjectPtr<ASAFrontDoor> Door;

private:
	void StartGame();
	void SetState(ESAState S);
	void SaveBest();

	bool bSkipTitle = false;
	float HeartT = 2.f, ScareT = 14.f;
	bool bWinSting = false, bWinLull = false;

	UPROPERTY() TObjectPtr<UAudioComponent> Drone;
	UPROPERTY() TObjectPtr<UAudioComponent> Lullaby;
	UPROPERTY() TObjectPtr<UAudioComponent> Buzz;
};
