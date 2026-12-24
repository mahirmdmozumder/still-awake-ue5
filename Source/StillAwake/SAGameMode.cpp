#include "SAGameMode.h"
#include "SACharacter.h"
#include "SAStalker.h"
#include "SAPickup.h"
#include "SAFrontDoor.h"
#include "SAHUD.h"
#include "SAShared.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Components/AudioComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

ASAGameMode::ASAGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = false;
	DefaultPawnClass = ASACharacter::StaticClass();
	HUDClass = ASAHUD::StaticClass();
}

void ASAGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	// "try again" reloads the map with ?skiptitle
	bSkipTitle = UGameplayStatics::HasOption(Options, TEXT("skiptitle"));
}

void ASAGameMode::BeginPlay()
{
	Super::BeginPlay();

	for (TActorIterator<ASAStalker> It(GetWorld()); It; ++It) { Stalker = *It; break; }
	for (TActorIterator<ASAFrontDoor> It(GetWorld()); It; ++It) { Door = *It; break; }

	// had the navmesh just not exist once (level rebuilt from the script) and the thing stood still all game.
	// house is tiny so just build it if it's missing
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (Nav && Stalker)
	{
		FNavLocation L;
		if (!Nav->ProjectPointToNavigation(Stalker->GetActorLocation(), L, FVector(100.f, 100.f, 300.f)))
		{
			UE_LOG(LogTemp, Warning, TEXT("no navmesh, building it"));
			Nav->Build();
		}
	}

	FString Best;
	if (FFileHelper::LoadFileToString(Best, *(FPaths::ProjectSavedDir() / TEXT("best.txt"))))
		BestTime = FCString::Atof(*Best);

	Drone = UGameplayStatics::SpawnSound2D(this, SA::Snd(TEXT("Drone")), 0.3f);
	Buzz = UGameplayStatics::SpawnSound2D(this, SA::Snd(TEXT("Buzz")), 0.f);

	if (bSkipTitle) StartGame();
	else
	{
		SetState(ESAState::Title);
		Lullaby = UGameplayStatics::SpawnSound2D(this, SA::Snd(TEXT("Lullaby")), 0.5f);
	}
}

ASACharacter* ASAGameMode::Player() const
{
	return Cast<ASACharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
}

void ASAGameMode::SetState(ESAState S)
{
	State = S;
	StateTime = 0.f;
}

void ASAGameMode::Say(const FString& S, float Delay, float Dur, FLinearColor Col)
{
	FSAMsg M;
	M.Text = FText::FromString(S);
	M.T = -Delay;
	M.Dur = Dur;
	M.Col = Col;
	Msgs.Add(M);
}

void ASAGameMode::StartGame()
{
	if (Lullaby) { Lullaby->FadeOut(1.5f, 0.f); Lullaby = nullptr; }
	SetState(ESAState::Play);
	PlayTime = 0.f;
	Msgs.Reset();
	Say(TEXT("3:07 AM."), 0.8f, 3.f);
	Say(TEXT("You can't wake up. Not yet."), 3.8f, 3.4f);
	Say(TEXT("Find the three things you lost."), 7.4f, 4.2f);
	// TODO make the intro a proper sequence (wake up in bed, camera gets up)
}

void ASAGameMode::Confirm()
{
	if (State == ESAState::Title && StateTime > 0.6f) StartGame();
	else if (State == ESAState::Dead && StateTime > 1.6f) UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, TEXT("skiptitle"));
	else if (State == ESAState::Win && StateTime > 9.5f) QuitToTitle();
}

void ASAGameMode::TogglePause()
{
	if (State == ESAState::Title)
	{
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		return;
	}
	if (State != ESAState::Play) return;
	UGameplayStatics::SetGamePaused(this, !UGameplayStatics::IsGamePaused(this));
}

void ASAGameMode::QuitToTitle()
{
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

void ASAGameMode::ItemTaken(ASAPickup* Item)
{
	if (State != ESAState::Play || !Item) return;
	ItemsGot++;
	PickupFlash = 1.5f;
	SA::Play2D(this, TEXT("Chime"), 0.8f);
	if (ASACharacter* P = Player()) P->StartFlicker(0.9f);

	Msgs.Reset();
	Say(Item->FoundText, 0.1f, 4.5f);
	if (ItemsGot < 3)
	{
		Say(ItemsGot == 1 ? TEXT("Two more.") : TEXT("One more."), 4.8f, 2.6f, FLinearColor(0.67f, 0.63f, 0.59f));
		if (Stalker && !Stalker->bSeen) Stalker->TeleportNear(1400.f, 2000.f);
	}
	else
	{
		bDoorOpen = true;
		if (Door) Door->Open();
		SA::Play2D(this, TEXT("Sting"), 0.6f, 0.7f);
		Say(TEXT("The front door is open.  RUN."), 4.6f, 5.f, FLinearColor(0.86f, 0.27f, 0.23f));
		if (Stalker && !Stalker->bSeen) Stalker->TeleportNear(1000.f, 1400.f);
	}
	Item->Destroy();
}

void ASAGameMode::Caught()
{
	if (bGod || State != ESAState::Play) return;
	SetState(ESAState::Caught);
	if (Buzz) Buzz->SetVolumeMultiplier(0.f);
	if (Drone) Drone->SetVolumeMultiplier(0.f);
	SA::Play2D(this, TEXT("Scream"), 1.f);
	SA::Play2D(this, TEXT("Sting"), 0.7f, 0.8f);
	if (ASACharacter* P = Player()) P->OnCaught(Stalker);
	if (Stalker) Stalker->OnCaughtPlayer(Player());
}

void ASAGameMode::Escaped()
{
	if (State != ESAState::Play) return;
	SetState(ESAState::Win);
	bWinSting = bWinLull = false;
	if (Buzz) Buzz->SetVolumeMultiplier(0.f);
	if (Drone) Drone->FadeOut(2.f, 0.f);
	SA::Play2D(this, TEXT("Wake"), 0.8f);
	if (ASACharacter* P = Player()) P->SetFrozen(true);
	if (Stalker) Stalker->SetActorHiddenInGame(true);
	if (!bGod && (BestTime <= 0.f || PlayTime < BestTime))
	{
		BestTime = PlayTime;
		SaveBest();
	}
}

void ASAGameMode::SaveBest()
{
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("%.2f"), BestTime), *(FPaths::ProjectSavedDir() / TEXT("best.txt")));
}

void ASAGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float dt = DeltaSeconds;
	StateTime += dt;
	PickupFlash = FMath::Max(0.f, PickupFlash - dt);

	for (FSAMsg& M : Msgs) M.T += dt;
	Msgs.RemoveAll([](const FSAMsg& M) { return M.T > M.Dur; });

	ASACharacter* P = Player();

	if (State == ESAState::Play)
	{
		PlayTime += dt;
		if (Drone) Drone->SetVolumeMultiplier(0.45f + Fear * 0.25f);
		if (Buzz) Buzz->SetVolumeMultiplier(P && P->IsFlickering() ? 0.2f : 0.f);

		// heartbeat speeds up when its close
		HeartT -= dt;
		if (HeartT <= 0.f && Stalker && Stalker->bActive)
		{
			SA::Play2D(this, TEXT("Heart"), 0.15f + 0.7f * Fear);
			HeartT = 1.15f - 0.72f * Fear;
		}
		// random house noises, somewhere around you
		ScareT -= dt;
		if (ScareT <= 0.f && P)
		{
			ScareT = SA::Rand(11.f, 20.f);
			const float r = FMath::FRand();
			const TCHAR* Name = r < 0.4f ? TEXT("Whisper") : (r < 0.7f ? TEXT("Thud") : TEXT("Creak"));
			const FVector Where = P->GetActorLocation() + FRotator(0.f, SA::Rand(0.f, 360.f), 0.f).Vector() * SA::Rand(300.f, 700.f);
			UGameplayStatics::PlaySoundAtLocation(this, SA::Snd(Name), Where, SA::Rand(0.3f, 0.55f), SA::Rand(0.85f, 1.1f));
		}
	}
	else if (State == ESAState::Caught)
	{
		if (StateTime > 1.6f)
		{
			SetState(ESAState::Dead);
			if (Drone) Drone->SetVolumeMultiplier(0.2f);
		}
	}
	else if (State == ESAState::Win)
	{
		if (!bWinSting && StateTime > 6.5f)
		{
			bWinSting = true;
			SA::Play2D(this, TEXT("Sting"), 0.9f, 0.9f);
			SA::Play2D(this, TEXT("Whisper"), 0.6f, 0.8f);
		}
		if (!bWinLull && StateTime > 8.f)
		{
			bWinLull = true;
			Lullaby = UGameplayStatics::SpawnSound2D(this, SA::Snd(TEXT("Lullaby")), 0.5f);
		}
	}
}
