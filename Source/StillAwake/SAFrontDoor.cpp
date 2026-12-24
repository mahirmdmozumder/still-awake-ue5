#include "SAFrontDoor.h"
#include "SAGameMode.h"
#include "SACharacter.h"
#include "SAShared.h"
#include "Components/BoxComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

ASAFrontDoor::ASAFrontDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	HingeL = CreateDefaultSubobject<USceneComponent>(TEXT("HingeL"));
	HingeL->SetupAttachment(Root);
	HingeR = CreateDefaultSubobject<USceneComponent>(TEXT("HingeR"));
	HingeR->SetupAttachment(Root);

	LeafL = SA::AddPart(this, HingeL, TEXT("Cube"), FVector::ZeroVector, FRotator::ZeroRotator, FVector::OneVector, TEXT("LeafL"));
	LeafR = SA::AddPart(this, HingeR, TEXT("Cube"), FVector::ZeroVector, FRotator::ZeroRotator, FVector::OneVector, TEXT("LeafR"));
	LeafL->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	LeafR->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	LeafL->SetCollisionProfileName(TEXT("BlockAll"));
	LeafR->SetCollisionProfileName(TEXT("BlockAll"));
	LeafL->SetCanEverAffectNavigation(true);
	LeafR->SetCanEverAffectNavigation(true);

	Outside = SA::AddPart(this, Root, TEXT("Cube"), FVector::ZeroVector, FRotator::ZeroRotator, FVector::OneVector, TEXT("Outside"));
	Outside->SetCastShadow(false);

	Light = CreateDefaultSubobject<URectLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetIntensityUnits(ELightUnits::Lumens);
	Light->SetIntensity(0.f);
	Light->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
	Light->SetAttenuationRadius(1600.f);
	Light->SetVolumetricScatteringIntensity(2.f);
	Light->SetVisibility(false);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Root);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetCanEverAffectNavigation(false);
}

void ASAFrontDoor::OnConstruction(const FTransform& Xf)
{
	Super::OnConstruction(Xf);
	const float Half = Width * 0.5f;
	// hinges at the outer edges, leaves hang inward from them (cube mesh is 100cm centered)
	HingeL->SetRelativeLocation(FVector(-Half, 0.f, 0.f));
	HingeR->SetRelativeLocation(FVector(Half, 0.f, 0.f));
	LeafL->SetRelativeLocation(FVector(Half * 0.5f, 0.f, Height * 0.5f));
	LeafR->SetRelativeLocation(FVector(-Half * 0.5f, 0.f, Height * 0.5f));
	LeafL->SetRelativeScale3D(FVector((Half - 2.f) / 100.f, 0.07f, Height / 100.f));
	LeafR->SetRelativeScale3D(FVector((Half - 2.f) / 100.f, 0.07f, Height / 100.f));

	Outside->SetRelativeLocation(FVector(0.f, 160.f, Height * 0.5f));
	Outside->SetRelativeScale3D(FVector(Width / 100.f + 1.f, 0.05f, Height / 100.f + 0.5f));
	Light->SetRelativeLocation(FVector(0.f, 120.f, Height * 0.6f));
	Light->SetRelativeRotation(FRotator(-12.f, -90.f, 0.f)); // shine into the house
	Light->SetSourceWidth(Width * 0.8f);
	Light->SetSourceHeight(Height * 0.8f);

	Trigger->SetRelativeLocation(FVector(0.f, -70.f, 110.f));
	Trigger->SetBoxExtent(FVector(Half, 70.f, 110.f));

	LeafL->SetMaterial(0, SA::Mat(this, FLinearColor(0.16f, 0.035f, 0.02f), 0.45f));
	LeafR->SetMaterial(0, SA::Mat(this, FLinearColor(0.16f, 0.035f, 0.02f), 0.45f));
	Outside->SetMaterial(0, SA::Mat(this, FLinearColor::Black, 1.f, FLinearColor(0.f, 0.f, 0.f)));
}

void ASAFrontDoor::Open()
{
	if (bOpen) return;
	bOpen = true;
	OpenT = 0.f;
	UGameplayStatics::PlaySoundAtLocation(this, SA::Snd(TEXT("Door")), GetActorLocation() + FVector(0, 0, 120), 1.f);
	Light->SetVisibility(true);
	Outside->SetMaterial(0, SA::Mat(this, FLinearColor::White, 1.f, FLinearColor(14.f, 13.f, 11.f)));
}

void ASAFrontDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float dt = DeltaSeconds;
	LockedCd -= dt;

	if (bOpen && OpenT < 3.f)
	{
		OpenT += dt;
		// creaks open slowly, just a crack
		const float A = OpenAngle * FMath::SmoothStep(0.f, 3.f, OpenT);
		HingeL->SetRelativeRotation(FRotator(0.f, A, 0.f));
		HingeR->SetRelativeRotation(FRotator(0.f, -A, 0.f));
		Light->SetIntensity(FMath::Lerp(0.f, 1500.f, FMath::Min(1.f, OpenT / 3.f)));
	}

	// polling the trigger instead of overlap events, simpler with the restart/reload stuff
	ASACharacter* P = Cast<ASACharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	ASAGameMode* G = GetWorld()->GetAuthGameMode<ASAGameMode>();
	if (!P || !G || G->State != ESAState::Play) return;
	const bool bIn = Trigger->IsOverlappingActor(P);
	if (bIn && !bPlayerInside)
	{
		if (bOpen) G->Escaped();
		else if (LockedCd <= 0.f)
		{
			LockedCd = 4.f;
			G->Say(TEXT("It won't open. Not yet."), 0.f, 2.5f, FLinearColor(0.67f, 0.63f, 0.59f));
			UGameplayStatics::PlaySoundAtLocation(this, SA::Snd(TEXT("Thud")), GetActorLocation() + FVector(0, 0, 120), 0.5f, 1.3f);
		}
	}
	bPlayerInside = bIn;
}
