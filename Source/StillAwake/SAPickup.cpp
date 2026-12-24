#include "SAPickup.h"
#include "SAShared.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ASAPickup::ASAPickup()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// teddy bear, sitting. ~28cm tall
	Bear = CreateDefaultSubobject<USceneComponent>(TEXT("Bear"));
	Bear->SetupAttachment(Root);
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(0, 0, 9), FRotator::ZeroRotator, FVector(0.17f, 0.15f, 0.19f), TEXT("B_Body"));
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(1, 0, 22), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.12f), TEXT("B_Head"));
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(6, 0, 20.5f), FRotator::ZeroRotator, FVector(0.06f, 0.06f, 0.045f), TEXT("B_Snout"));
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(0, -5, 28), FRotator::ZeroRotator, FVector(0.045f, 0.02f, 0.045f), TEXT("B_EarL"));
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(0, 5, 28), FRotator::ZeroRotator, FVector(0.045f, 0.02f, 0.045f), TEXT("B_EarR"));
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(3, -8, 11), FRotator(0, 0, 30), FVector(0.05f, 0.05f, 0.1f), TEXT("B_ArmL"));
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(3, 8, 11), FRotator(0, 0, -30), FVector(0.05f, 0.05f, 0.1f), TEXT("B_ArmR"));
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(7, -5, 2), FRotator(80, 0, 0), FVector(0.055f, 0.055f, 0.09f), TEXT("B_LegL"));
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(7, 5, 2), FRotator(80, 0, 0), FVector(0.055f, 0.055f, 0.09f), TEXT("B_LegR"));
	SA::AddPart(this, Bear, TEXT("Sphere"), FVector(6.2f, -2.5f, 24), FRotator::ZeroRotator, FVector(0.012f, 0.012f, 0.012f), TEXT("B_Eye")); // one eye is missing

	// music box with the lid open
	Box = CreateDefaultSubobject<USceneComponent>(TEXT("Box"));
	Box->SetupAttachment(Root);
	SA::AddPart(this, Box, TEXT("Cube"), FVector(0, 0, 4.5f), FRotator::ZeroRotator, FVector(0.18f, 0.13f, 0.09f), TEXT("M_Case"));
	SA::AddPart(this, Box, TEXT("Cube"), FVector(-7, 0, 15), FRotator(-70, 0, 0), FVector(0.18f, 0.13f, 0.012f), TEXT("M_Lid"));
	SA::AddPart(this, Box, TEXT("Cube"), FVector(0, 0, 9.1f), FRotator::ZeroRotator, FVector(0.15f, 0.1f, 0.003f), TEXT("M_Inside"));
	SA::AddPart(this, Box, TEXT("Cylinder"), FVector(0, 0, 11.5f), FRotator::ZeroRotator, FVector(0.012f, 0.012f, 0.05f), TEXT("M_Pin"));
	SA::AddPart(this, Box, TEXT("Cone"), FVector(0, 0, 15.5f), FRotator::ZeroRotator, FVector(0.03f, 0.03f, 0.05f), TEXT("M_Dancer"));

	// framed photo on a little stand
	Photo = CreateDefaultSubobject<USceneComponent>(TEXT("Photo"));
	Photo->SetupAttachment(Root);
	SA::AddPart(this, Photo, TEXT("Cube"), FVector(0, 0, 12), FRotator(-12, 0, 0), FVector(0.015f, 0.2f, 0.25f), TEXT("P_Frame"));
	SA::AddPart(this, Photo, TEXT("Cube"), FVector(1, 0, 12), FRotator(-12, 0, 0), FVector(0.004f, 0.17f, 0.22f), TEXT("P_Picture"));
	SA::AddPart(this, Photo, TEXT("Sphere"), FVector(1.8f, -4.5f, 15), FRotator::ZeroRotator, FVector(0.01f, 0.03f, 0.035f), TEXT("P_FaceA"));
	SA::AddPart(this, Photo, TEXT("Sphere"), FVector(1.8f, 0, 16), FRotator::ZeroRotator, FVector(0.01f, 0.03f, 0.035f), TEXT("P_FaceScratched"));
	SA::AddPart(this, Photo, TEXT("Sphere"), FVector(1.8f, 4.5f, 14.5f), FRotator::ZeroRotator, FVector(0.01f, 0.03f, 0.035f), TEXT("P_FaceC"));

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(18.f, 0.f, 30.f));
	Glow->SetIntensityUnits(ELightUnits::Lumens);
	Glow->SetIntensity(GlowLumens);
	Glow->SetAttenuationRadius(260.f);
	Glow->SetLightColor(FLinearColor(1.f, 0.72f, 0.42f));
	Glow->SetCastShadows(false);
}

void ASAPickup::OnConstruction(const FTransform& Xf)
{
	Super::OnConstruction(Xf);
	static const TCHAR* Texts[] = {
		TEXT("The old bear. It used to keep the dark away."),
		TEXT("The music box. It still remembers the song."),
		TEXT("The family photo. One face has been scratched out.") };
	ItemIndex = FMath::Clamp(ItemIndex, 0, 2);
	FoundText = Texts[ItemIndex];

	Bear->SetVisibility(ItemIndex == 0, true);
	Box->SetVisibility(ItemIndex == 1, true);
	Photo->SetVisibility(ItemIndex == 2, true);

	// placeholder colours, real models replace all of this
	UMaterialInstanceDynamic* Fur = SA::Mat(this, FLinearColor(0.2f, 0.11f, 0.05f), 0.95f);
	UMaterialInstanceDynamic* Snout = SA::Mat(this, FLinearColor(0.35f, 0.25f, 0.15f), 0.9f);
	UMaterialInstanceDynamic* Black = SA::Mat(this, FLinearColor(0.01f, 0.01f, 0.01f), 0.2f);
	UMaterialInstanceDynamic* Wood = SA::Mat(this, FLinearColor(0.14f, 0.04f, 0.025f), 0.4f);
	UMaterialInstanceDynamic* Gold = SA::Mat(this, FLinearColor(0.6f, 0.45f, 0.15f), 0.3f);
	UMaterialInstanceDynamic* Velvet = SA::Mat(this, FLinearColor(0.3f, 0.02f, 0.04f), 0.9f, FLinearColor(0.4f, 0.25f, 0.1f));
	UMaterialInstanceDynamic* Paper = SA::Mat(this, FLinearColor(0.25f, 0.2f, 0.14f), 0.8f);
	UMaterialInstanceDynamic* Face = SA::Mat(this, FLinearColor(0.55f, 0.45f, 0.35f), 0.8f);
	UMaterialInstanceDynamic* Scratch = SA::Mat(this, FLinearColor(0.85f, 0.85f, 0.82f), 0.9f, FLinearColor(0.1f, 0.1f, 0.1f));

	TArray<UStaticMeshComponent*> Parts;
	GetComponents<UStaticMeshComponent>(Parts);
	for (UStaticMeshComponent* C : Parts)
	{
		const FString N = C->GetName();
		UMaterialInstanceDynamic* M = Fur;
		if (N == TEXT("B_Snout")) M = Snout;
		else if (N == TEXT("B_Eye") || N == TEXT("M_Pin")) M = Black;
		else if (N == TEXT("M_Case") || N == TEXT("M_Lid") || N == TEXT("P_Frame")) M = Wood;
		else if (N == TEXT("M_Inside")) M = Velvet;
		else if (N == TEXT("M_Dancer")) M = Gold;
		else if (N == TEXT("P_Picture")) M = Paper;
		else if (N == TEXT("P_FaceScratched")) M = Scratch;
		else if (N.StartsWith(TEXT("P_Face"))) M = Face;
		C->SetMaterial(0, M);
	}
	Glow->SetIntensity(GlowLumens);
}

void ASAPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	T += DeltaSeconds;
	// slow warm pulse so you can find it in the dark
	Glow->SetIntensity(GlowLumens * (0.65f + 0.35f * FMath::Sin(T * 2.6f)));
}
