#include "SAShared.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace SA
{
	USoundBase* Snd(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Audio/S_%s.S_%s"), Name, Name);
		USoundBase* S = LoadObject<USoundBase>(nullptr, *Path);
		if (!S) UE_LOG(LogTemp, Warning, TEXT("missing sound %s"), *Path);
		return S;
	}

	void Play2D(const UObject* Ctx, const TCHAR* Name, float Vol, float Pitch)
	{
		if (USoundBase* S = Snd(Name)) UGameplayStatics::PlaySound2D(Ctx, S, Vol, Pitch);
	}

	UStaticMesh* Shape(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name);
		return LoadObject<UStaticMesh>(nullptr, *Path);
	}

	UMaterialInstanceDynamic* Mat(UObject* Outer, FLinearColor Color, float Rough, FLinearColor Emissive)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SA_Base.M_SA_Base"));
		if (!Base) return nullptr;
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, Outer);
		M->SetVectorParameterValue(TEXT("Color"), Color);
		M->SetScalarParameterValue(TEXT("Roughness"), Rough);
		M->SetVectorParameterValue(TEXT("Emissive"), Emissive);
		return M;
	}

	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, const TCHAR* ShapeName, FVector Loc, FRotator Rot, FVector Scale, const TCHAR* PartName)
	{
		UStaticMeshComponent* C = Owner->CreateDefaultSubobject<UStaticMeshComponent>(PartName);
		C->SetupAttachment(Parent);
		C->SetStaticMesh(Shape(ShapeName));
		C->SetRelativeLocation(Loc);
		C->SetRelativeRotation(Rot);
		C->SetRelativeScale3D(Scale);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		return C;
	}
}
