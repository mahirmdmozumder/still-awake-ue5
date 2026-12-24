#include "SAStalker.h"
#include "SACharacter.h"
#include "SAGameMode.h"
#include "SAShared.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

// meshes made by Scripts/build_creature.py
static UStaticMeshComponent* CreaturePart(AActor* Owner, USceneComponent* Parent, const TCHAR* Mesh, const TCHAR* Name)
{
	UStaticMeshComponent* C = SA::AddPart(Owner, Parent, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.f), Name);
	const FString Path = FString::Printf(TEXT("/Game/Creature/SM_Creature_%s.SM_Creature_%s"), Mesh, Mesh);
	if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path)) C->SetStaticMesh(M);
	else UE_LOG(LogTemp, Warning, TEXT("creature mesh missing: %s (run build_creature.py)"), *Path);
	return C;
}

ASAStalker::ASAStalker()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(28.f, 125.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	UCharacterMovementComponent* CM = GetCharacterMovement();
	CM->bOrientRotationToMovement = false;
	CM->MaxAcceleration = 4000.f;
	CM->BrakingDecelerationWalking = 8000.f;
	bUseControllerRotationYaw = false;

	// ~2.5m, starved, hunched, arms down to its knees. origin is capsule center so feet are at -125
	USceneComponent* Root = GetCapsuleComponent();
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetRelativeLocation(FVector(0.f, 0.f, -125.f)); // feet at 0 from here on
	CreaturePart(this, Body, TEXT("Body"), TEXT("Flesh"));

	Head = CreateDefaultSubobject<USceneComponent>(TEXT("Head"));
	Head->SetupAttachment(Body);
	Head->SetRelativeLocation(FVector(25.f, 0.f, 221.f)); // top of the neck
	CreaturePart(this, Head, TEXT("Head"), TEXT("Skull"));
	CreaturePart(this, Head, TEXT("TeethUp"), TEXT("TeethUp"));
	// tiny, right at the back of the sockets. you mostly see them when the torch catches them
	SA::AddPart(this, Head, TEXT("Sphere"), FVector(12.4f, -3.9f, 10.2f), FRotator::ZeroRotator, FVector(0.011f), TEXT("EyeL"));
	SA::AddPart(this, Head, TEXT("Sphere"), FVector(12.4f, 3.9f, 10.2f), FRotator::ZeroRotator, FVector(0.011f), TEXT("EyeR"));

	Jaw = CreateDefaultSubobject<USceneComponent>(TEXT("Jaw"));
	Jaw->SetupAttachment(Head);
	Jaw->SetRelativeLocation(FVector(3.f, 0.f, 3.f)); // hinge
	CreaturePart(this, Jaw, TEXT("Jaw"), TEXT("JawBone"));
	CreaturePart(this, Jaw, TEXT("TeethLow"), TEXT("TeethLow"));

	ArmL = CreateDefaultSubobject<USceneComponent>(TEXT("ArmL"));
	ArmL->SetupAttachment(Body);
	ArmL->SetRelativeLocation(FVector(6.f, -24.f, 199.f));
	CreaturePart(this, ArmL, TEXT("ArmL"), TEXT("ArmLMesh"));

	ArmR = CreateDefaultSubobject<USceneComponent>(TEXT("ArmR"));
	ArmR->SetupAttachment(Body);
	ArmR->SetRelativeLocation(FVector(6.f, 24.f, 199.f));
	CreaturePart(this, ArmR, TEXT("ArmR"), TEXT("ArmRMesh"));

	Breath = CreateDefaultSubobject<UAudioComponent>(TEXT("Breath"));
	Breath->SetupAttachment(Head);
	Breath->bAutoActivate = false;
	Breath->bOverrideAttenuation = true;
	Breath->AttenuationOverrides.bAttenuate = true;
	Breath->AttenuationOverrides.bSpatialize = true;
	Breath->AttenuationOverrides.FalloffDistance = 2200.f;
	Breath->AttenuationOverrides.AttenuationShapeExtents = FVector(150.f, 0.f, 0.f);
}

void ASAStalker::OnConstruction(const FTransform& Xf)
{
	Super::OnConstruction(Xf);
	// skin: dark, a little bit of sheen so the torch picks out the ribs
	UMaterialInstanceDynamic* Skin = SA::Mat(this, FLinearColor(0.05f, 0.045f, 0.045f), 0.55f);
	UMaterialInstanceDynamic* Teeth = SA::Mat(this, FLinearColor(0.55f, 0.5f, 0.4f), 0.35f);
	EyeMat = SA::Mat(this, FLinearColor(0.9f, 0.88f, 0.84f), 0.2f, FLinearColor(0.3f, 0.28f, 0.26f));
	TArray<UStaticMeshComponent*> Parts;
	GetComponents<UStaticMeshComponent>(Parts);
	for (UStaticMeshComponent* C : Parts)
	{
		const FString N = C->GetName();
		C->SetMaterial(0, N.StartsWith(TEXT("Eye")) ? EyeMat.Get() : (N.StartsWith(TEXT("Teeth")) ? Teeth : Skin));
		C->SetCastShadow(!N.StartsWith(TEXT("Eye")));
	}
}

void ASAStalker::BeginPlay()
{
	Super::BeginPlay();
	SetActorHiddenInGame(true); // shows up after ActivateAfter seconds
	if (USoundBase* S = SA::Snd(TEXT("Presence")))
	{
		Breath->SetSound(S);
		Breath->SetVolumeMultiplier(0.f);
		Breath->Play();
	}
	NewPose();
}

FVector ASAStalker::FaceLocation() const
{
	return Head->GetComponentLocation() + Head->GetForwardVector() * 14.f + Head->GetUpVector() * 7.f;
}

void ASAStalker::NewPose(float Close)
{
	// new pose every time you look back. closer = leaning in + reaching
	if (Close < 0.f) Close = FMath::Clamp(1.f - (PathDist - 150.f) / 900.f, 0.f, 1.f);

	Body->SetRelativeRotation(FRotator(-Close * SA::Rand(6.f, 14.f), 0.f, SA::Rand(-3.f, 3.f)));

	float Roll = SA::Rand(-35.f, 35.f);
	if (FMath::FRand() < 0.15f) Roll = SA::Rand(100.f, 150.f) * (FMath::RandBool() ? 1.f : -1.f); // head nearly upside down. worst one
	Head->SetRelativeRotation(FRotator(SA::Rand(-25.f, 5.f) - Close * 12.f, SA::Rand(-12.f, 12.f), Roll));
	Jaw->SetRelativeRotation(FRotator(-SA::Rand(4.f, 18.f) - Close * 18.f, 0.f, SA::Rand(-4.f, 4.f)));

	// far off the arms just hang. close up they come up at you (+pitch swings them forward)
	const float Reach = Close * Close;
	ArmL->SetRelativeRotation(FRotator(SA::Rand(-6.f, 10.f) + Reach * SA::Rand(30.f, 75.f), SA::Rand(-8.f, 8.f), SA::Rand(-12.f, 2.f)));
	ArmR->SetRelativeRotation(FRotator(SA::Rand(-6.f, 10.f) + Reach * SA::Rand(30.f, 75.f), SA::Rand(-8.f, 8.f), SA::Rand(-2.f, 12.f)));
}

void ASAStalker::UpdateEyes(ASACharacter* P, float dt)
{
	// eyeshine, only when the torch is on them. two dots at the end of a dark hall
	float Want = 0.02f;
	float D = 600.f;
	if (bJumpscare) Want = 1.f;
	else if (P && !IsHidden() && P->FlashFactor > 0.3f)
	{
		const FVector Face = FaceLocation();
		const FVector To = Face - P->EyeLocation();
		D = To.Size();
		const float Ang = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(To / D, P->EyeForward())));
		if (D < 3500.f && Ang < 24.f && VisibleFrom(P, Face))
			Want = P->FlashFactor * FMath::GetMappedRangeValueClamped(FVector2D(10.f, 24.f), FVector2D(1.f, 0.3f), Ang);
	}
	EyeGlow = FMath::FInterpTo(EyeGlow, Want, dt, 14.f);
	if (EyeMat) EyeMat->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(7.f, 6.2f, 5.f) * EyeGlow);

	// cheat, eyes grow far away otherwise theyre under a pixel
	const float S = 0.011f * FMath::Max(1.f, D / 700.f);
	TArray<UStaticMeshComponent*> Parts;
	GetComponents<UStaticMeshComponent>(Parts);
	for (UStaticMeshComponent* C : Parts)
		if (C->GetName().StartsWith(TEXT("Eye"))) C->SetRelativeScale3D(FVector(S));
}

void ASAStalker::Lurch(ASACharacter* P, float Dist)
{
	const FVector From = GetActorLocation();
	const FVector Goal = P->GetActorLocation();
	FVector To = From + (Goal - From).GetSafeNormal2D() * Dist;

	// follow the nav path so it doesnt go through walls
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	UNavigationPath* Path = Nav ? Nav->FindPathToLocationSynchronously(GetWorld(), From, Goal, this) : nullptr;
	if (Path && Path->PathPoints.Num() > 1)
	{
		float Left = Dist;
		FVector Prev = From;
		for (int32 i = 1; i < Path->PathPoints.Num(); i++)
		{
			const FVector Pt(Path->PathPoints[i].X, Path->PathPoints[i].Y, From.Z);
			const float Seg = FVector::Dist2D(Prev, Pt);
			To = Pt;
			if (Seg >= Left)
			{
				To = Prev + (Pt - Prev).GetSafeNormal2D() * Left;
				break;
			}
			Left -= Seg;
			Prev = Pt;
		}
	}
	// dont land inside the player
	if (FVector::Dist2D(To, Goal) < 60.f) To = Goal + (From - Goal).GetSafeNormal2D() * 60.f;
	To.Z = From.Z;

	SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorRotation(FRotator(0.f, (Goal - To).Rotation().Yaw, 0.f));
	NewPose();
	P->StartFlicker(SA::Rand(0.06f, 0.14f)); // light stutters every time it jumps
	UGameplayStatics::PlaySoundAtLocation(this, SA::Snd(TEXT("Step")), To, 0.9f, SA::Rand(0.5f, 0.65f));
}

void ASAStalker::Twitch()
{
	Head->SetRelativeRotation(JumpHead + FRotator(SA::Rand(-7.f, 7.f), SA::Rand(-6.f, 6.f), SA::Rand(-14.f, 14.f)));
	Jaw->SetRelativeRotation(FRotator(-SA::Rand(40.f, 58.f), 0.f, SA::Rand(-5.f, 5.f)));
}

bool ASAStalker::VisibleFrom(const ASACharacter* P, const FVector& Point) const
{
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(StalkerSee), false, this);
	Q.AddIgnoredActor(P);
	return !GetWorld()->LineTraceSingleByChannel(Hit, P->EyeLocation(), Point, ECC_Visibility, Q);
}

bool ASAStalker::CanSee(const ASACharacter* P) const
{
	// "seen" = inside the flashlight cone, light is on, nothing in between
	if (P->FlashFactor < 0.45f) return false;
	const FVector Eye = P->EyeLocation();
	const FVector Chest = GetActorLocation() + FVector(0.f, 0.f, 40.f);
	const FVector To = Chest - Eye;
	const float D = To.Size();
	if (D > SeeDistance) return false;
	const float Ang = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(To / D, P->EyeForward())));
	if (Ang > SeeAngle && D > 120.f) return false;
	return VisibleFrom(P, Chest) || VisibleFrom(P, FaceLocation()) || VisibleFrom(P, GetActorLocation() - FVector(0.f, 0.f, 80.f));
}

bool ASAStalker::TeleportNear(float MinPath, float MaxPath)
{
	ASACharacter* P = Cast<ASACharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!P || !Nav) return false;

	const FVector Origin = P->GetActorLocation();
	const FVector Fwd = P->EyeForward().GetSafeNormal2D();
	FVector Behind = FVector::ZeroVector, Other = FVector::ZeroVector;
	bool bBehind = false, bOther = false;

	// try a bunch of random spots, want one behind you that you cant see
	for (int i = 0; i < 80 && !bBehind; i++)
	{
		FNavLocation L;
		if (!Nav->GetRandomReachablePointInRadius(Origin, MaxPath, L)) continue;
		FVector::FReal Len = 0;
		if (Nav->GetPathLength(Origin, L.Location, Len) != ENavigationQueryResult::Success) continue;
		if (Len < MinPath || Len > MaxPath) continue;
		const FVector Spot = L.Location + FVector(0.f, 0.f, 125.f);
		if (VisibleFrom(P, Spot)) continue;
		const float Dot = FVector::DotProduct((Spot - Origin).GetSafeNormal2D(), Fwd);
		if (Dot < -0.35f) { Behind = Spot; bBehind = true; }
		else if (!bOther && Dot < 0.5f) { Other = Spot; bOther = true; }
	}
	if (!bBehind && !bOther) return false;
	SetActorLocation(bBehind ? Behind : Other, false, nullptr, ETeleportType::TeleportPhysics);
	if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
	NewPose();
	return true;
}

void ASAStalker::OnCaughtPlayer(ASACharacter* P)
{
	if (!P) return;
	bJumpscare = true;
	if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
	SetActorHiddenInGame(false);
	const FVector Eye = P->EyeLocation();
	FVector Dir = (GetActorLocation() - Eye).GetSafeNormal2D();
	if (Dir.IsNearlyZero()) Dir = P->EyeForward().GetSafeNormal2D();
	SetActorRotation(FRotator(0.f, (-Dir).Rotation().Yaw, 0.f));
	// bent over you, mouth open, arms round both sides
	Body->SetRelativeRotation(FRotator(-16.f, 0.f, 0.f));
	JumpHead = FRotator(-22.f, 0.f, SA::Rand(-25.f, 25.f));
	Head->SetRelativeRotation(JumpHead);
	Jaw->SetRelativeRotation(FRotator(-50.f, 0.f, 0.f));
	ArmL->SetRelativeRotation(FRotator(80.f, 0.f, -25.f));
	ArmR->SetRelativeRotation(FRotator(80.f, 0.f, 25.f));
	// move it so the face is right in your face
	const FVector Want = Eye + Dir * 42.f - FVector(0.f, 0.f, 4.f);
	SetActorLocation(GetActorLocation() + (Want - FaceLocation()), false, nullptr, ETeleportType::TeleportPhysics);
	Breath->SetVolumeMultiplier(1.f);
}

void ASAStalker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float dt = DeltaSeconds;
	ASAGameMode* G = GetWorld()->GetAuthGameMode<ASAGameMode>();
	ASACharacter* P = Cast<ASACharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!G || !P) return;
	if (bJumpscare)
	{
		// twitching while it's in your face
		UpdateEyes(P, dt);
		TwitchT -= dt;
		if (TwitchT <= 0.f)
		{
			Twitch();
			TwitchT = SA::Rand(0.04f, 0.13f);
		}
		return;
	}
	if (G->State != ESAState::Play)
	{
		if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
		return;
	}

	if (!bActive)
	{
		if (G->PlayTime < ActivateAfter) return;
		bActive = true;
		SetActorHiddenInGame(false);
	}

	// how far by walking, not straight line (walls)
	PathT -= dt;
	if (PathT <= 0.f)
	{
		PathT = 0.25f;
		FVector::FReal Len = 0;
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (Nav && Nav->GetPathLength(GetActorLocation(), P->GetActorLocation(), Len) == ENavigationQueryResult::Success)
			PathDist = (float)Len;
		else
			PathDist = FVector::Dist(GetActorLocation(), P->GetActorLocation());
	}

	bSeen = CanSee(P);
	UpdateEyes(P, dt);
	const float D = FVector::Dist2D(GetActorLocation(), P->GetActorLocation());

	if (bSeen && !bEverSeen)
	{
		bEverSeen = true;
		SA::Play2D(this, TEXT("Sting"), 0.8f);
		G->Say(TEXT("It moves when you look away."), 0.3f, 4.5f, FLinearColor(0.82f, 0.47f, 0.43f));
		P->StartFlicker(0.25f);
	}
	if (!bSeen && bWasSeen) NewPose();
	bWasSeen = bSeen;

	AAIController* AI = Cast<AAIController>(GetController());
	if (bSeen) Hesitate = 1.3f; // stays frozen a bit after you look away, felt unfair without it
	else Hesitate -= dt;

	if (bSeen || Hesitate > 0.f)
	{
		if (bSeen) SinceSeen = 0.f;
		if (AI) AI->StopMovement();
		GetCharacterMovement()->StopMovementImmediately();
		if (bSeen)
		{
			G->Nerve -= dt * (0.085f + (D < 600.f ? 0.15f : 0.f));
			// staring doesnt save you either, it jerks closer. longer you stare = bigger/faster jumps
			StareT += dt;
			StepT -= dt;
			if (StepT <= 0.f && StareT > 0.6f)
			{
				const float K = FMath::Clamp((StareT - 0.6f) / 3.5f, 0.f, 1.f);
				Lurch(P, FMath::Lerp(30.f, 110.f, K) * SA::Rand(0.8f, 1.2f));
				StepT = FMath::Lerp(1.f, 0.22f, K) * SA::Rand(0.75f, 1.25f);
				if (!bEverLurched)
				{
					bEverLurched = true;
					G->Say(TEXT("Don't stare at it."), 0.2f, 3.5f, FLinearColor(0.82f, 0.47f, 0.43f));
				}
			}
		}
	}
	else
	{
		StareT = FMath::Max(0.f, StareT - dt * 1.5f);
		SinceSeen += dt;
		G->Nerve = FMath::Min(1.f, G->Nerve + dt * 0.1f);
		const int32 I = FMath::Clamp(G->ItemsGot, 0, SpeedPerItem.Num() - 1);
		GetCharacterMovement()->MaxWalkSpeed = SpeedPerItem[I];
		RepathT -= dt;
		if (AI && RepathT <= 0.f)
		{
			RepathT = 0.3f;
			AI->MoveToActor(P, 5.f, false, true, false);
		}
		// always facing you when you turn around
		SetActorRotation(FRotator(0.f, (P->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.f));
	}

	if (G->Nerve <= 0.f || D < CatchDistance)
	{
		G->Nerve = FMath::Max(G->Nerve, 0.f);
		G->Caught();
		return;
	}

	// lost track of it for a while -> bring it back, somewhere behind you
	if (!bSeen && SinceSeen > 3.5f && PathDist > 2000.f)
	{
		TeleportNear(1200.f, 1600.f);
		SinceSeen = 0.f;
	}

	G->Fear = FMath::FInterpTo(G->Fear, FMath::Clamp(1.f - PathDist / 2200.f, 0.f, 1.f), dt, 2.f);
	Breath->SetVolumeMultiplier(FMath::Pow(G->Fear, 1.5f) * (bSeen ? 0.6f : 1.f));
}
