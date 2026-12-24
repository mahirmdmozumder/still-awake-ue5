#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SAHUD.generated.h"

// all the text/overlays, drawn on the canvas. good enough for now, can move to UMG later
UCLASS()
class STILLAWAKE_API ASAHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

private:
	void Txt(const FString& S, float X, float Y, float SizePx, FLinearColor C, float A, FName Face = NAME_None, int32 Spacing = 0);
	void Fill(FLinearColor C);
	static FString Time(float S);

	UPROPERTY() TObjectPtr<UObject> Font;
	float W = 0, H = 0;
};
