#include "SAWallEye.h"
#include "SACharacter.h"
#include "SAShared.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"

static UStaticMesh* GoreMesh(const TCHAR* Name)
{
	const FString Path = FString::Printf(TEXT("/Game/Gore/%s.%s"), Name, Name);
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path);
	if (!M) UE_LOG(LogTemp, Warning, TEXT("missing %s, run build_gore.py"), *Path);
	return M;
}

ASAWallEye::ASAWallEye()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	auto Part = [this](const TCHAR* Name, const TCHAR* Mesh, USceneComponent* Parent)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Parent);
		C->SetStaticMesh(GoreMesh(Mesh));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	Socket = Part(TEXT("Socket"), TEXT("SM_WallEye_Socket"), Root);
	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(Root);
	Pivot->SetRelativeLocation(FVector(0.15f, 0.f, 0.f)); // sticks out a bit
	Ball = Part(TEXT("Ball"), TEXT("SM_WallEye_Ball"), Pivot);
	LidUp = Part(TEXT("LidUp"), TEXT("SM_WallEye_LidUp"), Pivot);
	LidLow = Part(TEXT("LidLow"), TEXT("SM_WallEye_LidLow"), Pivot);
	Ball->SetCastShadow(false);
}

void ASAWallEye::OnConstruction(const FTransform& Xf)
{
	Super::OnConstruction(Xf);
	UMaterialInterface* Flesh = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/MI_Flesh.MI_Flesh"));
	Socket->SetMaterial(0, Flesh);
	LidUp->SetMaterial(0, Flesh);
	LidLow->SetMaterial(0, Flesh);
	if (UMaterialInterface* EyeBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SA_EyeBall.M_SA_EyeBall")))
	{
		EyeMat = UMaterialInstanceDynamic::Create(EyeBase, this);
		Ball->SetMaterial(0, EyeMat);
	}
	// open in editor so i can see them
	LidUp->SetRelativeRotation(FRotator(85.f, 0.f, 0.f));
	LidLow->SetRelativeRotation(FRotator(-85.f, 0.f, 0.f));
}

void ASAWallEye::BeginPlay()
{
	Super::BeginPlay();
	BlinkT = SA::Rand(0.5f, 6.f);
	Look = FRotator(SA::Rand(-30.f, 30.f), SA::Rand(-40.f, 40.f), 0.f);
}

void ASAWallEye::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float dt = DeltaSeconds;
	APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam) return;
	ASACharacter* P = Cast<ASACharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));

	const FVector CamLoc = Cam->GetCameraLocation();
	const FVector EyeLoc = Pivot->GetComponentLocation();
	const float Dist = FVector::Dist(CamLoc, EyeLoc);
	const FVector Local = GetActorTransform().InverseTransformVectorNoScale(CamLoc - EyeLoc);

	//UE_LOG(LogTemp, Log, TEXT("%s d=%.0f x=%.0f"), *GetName(), Dist, Local.X);
	FRotator Want;
	if (Dist < WakeDistance && Local.X > 0.f)
	{
		Want = Local.Rotation();
		Want.Pitch = FMath::Clamp(Want.Pitch, -MaxTurn, MaxTurn);
		Want.Yaw = FMath::Clamp(Want.Yaw, -MaxTurn, MaxTurn);
		Want.Roll = 0.f;
	}
	else
	{
		// nobody around, rolls about
		DriftT -= dt;
		if (DriftT <= 0.f)
		{
			Drift = FRotator(SA::Rand(-35.f, 35.f), SA::Rand(-50.f, 50.f), 0.f);
			DriftT = SA::Rand(1.f, 4.f);
		}
		Want = Drift;
	}
	// little darts, looked dead without it
	JitterT -= dt;
	if (JitterT <= 0.f)
	{
		Jitter = FRotator(SA::Rand(-4.f, 4.f), SA::Rand(-5.f, 5.f), 0.f);
		JitterT = SA::Rand(0.3f, 1.6f);
	}
	Look = FMath::RInterpTo(Look, Want + Jitter, dt, 12.f);
	Ball->SetRelativeRotation(Look);

	// torch right in it -> squint
	float LitWant = 0.f;
	if (P && P->FlashFactor > 0.3f && Dist < 900.f)
	{
		const FVector To = (EyeLoc - P->EyeLocation()).GetSafeNormal();
		if (FVector::DotProduct(To, P->EyeForward()) > 0.97f)
		{
			FHitResult Hit;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(WallEye), false, P);
			const FVector Front = EyeLoc + GetActorForwardVector() * GetActorScale3D().X * 1.3f;
			if (!GetWorld()->LineTraceSingleByChannel(Hit, P->EyeLocation(), Front, ECC_Visibility, Q)) LitWant = 1.f;
		}
	}
	LitAmt = FMath::FInterpTo(LitAmt, LitWant, dt, 6.f);
	if (EyeMat) EyeMat->SetScalarParameterValue(TEXT("Glow"), 0.015f + LitAmt * 0.12f);

	float Open = FMath::Lerp(1.f, 0.35f, LitAmt);
	Open *= FMath::Clamp((Dist - 70.f) / 90.f, 0.f, 1.f); // right up close it squeezes shut

	BlinkT -= dt;
	if (BlinkT <= 0.f)
	{
		BlinkPhase = 0.f;
		BlinkT = FMath::FRand() < 0.2f ? 0.3f : SA::Rand(2.5f, 8.f); // sometimes a double blink
	}
	if (BlinkPhase >= 0.f)
	{
		BlinkPhase += dt;
		const float B = BlinkPhase < 0.07f ? BlinkPhase / 0.07f : 1.f - (BlinkPhase - 0.07f) / 0.12f;
		Open *= 1.f - FMath::Clamp(B, 0.f, 1.f);
		if (BlinkPhase > 0.19f) BlinkPhase = -1.f;
	}
	LidUp->SetRelativeRotation(FRotator(Open * 85.f, 0.f, 0.f));
	LidLow->SetRelativeRotation(FRotator(-Open * 85.f, 0.f, 0.f));
}
