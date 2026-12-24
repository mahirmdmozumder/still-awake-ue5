#pragma once

#include "CoreMinimal.h"

class USoundBase;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UStaticMesh;

// small helpers used everywhere. sounds live in /Game/Audio, made by Scripts/import_audio.py
namespace SA
{
	USoundBase* Snd(const TCHAR* Name);
	void Play2D(const UObject* Ctx, const TCHAR* Name, float Vol = 1.f, float Pitch = 1.f);

	// basic shapes from the engine, for greybox stuff until real meshes are in
	UStaticMesh* Shape(const TCHAR* Name); // "Cube", "Sphere", "Cylinder", "Plane", "Cone"

	// M_SA_Base has Color / Roughness / Emissive params
	UMaterialInstanceDynamic* Mat(UObject* Outer, FLinearColor Color, float Rough = 0.7f, FLinearColor Emissive = FLinearColor::Black);

	// adds a shape part to an actor (used for the monster + items placeholders)
	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, const TCHAR* ShapeName, FVector Loc, FRotator Rot, FVector Scale, const TCHAR* PartName);

	inline float Rand(float a, float b) { return FMath::FRandRange(a, b); }
}
