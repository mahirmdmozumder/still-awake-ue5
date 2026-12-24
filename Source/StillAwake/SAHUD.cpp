#include "SAHUD.h"
#include "SAGameMode.h"
#include "SACharacter.h"
#include "SAStalker.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Fonts/SlateFontInfo.h"
#include "Kismet/GameplayStatics.h"

void ASAHUD::BeginPlay()
{
	Super::BeginPlay();
	Font = LoadObject<UObject>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	// TODO: import a proper serif font, roboto is too clean for this
}

FString ASAHUD::Time(float S)
{
	const int32 T = (int32)S;
	return FString::Printf(TEXT("%d:%02d"), T / 60, T % 60);
}

void ASAHUD::Txt(const FString& S, float X, float Y, float SizePx, FLinearColor C, float A, FName Face, int32 Spacing)
{
	if (A <= 0.01f || !Font) return;
	FSlateFontInfo F(Font, FMath::Max(1.f, SizePx * 0.75f), Face);
	F.LetterSpacing = Spacing;
	FCanvasTextItem T(FVector2D(X, Y), FText::FromString(S), F, C.CopyWithNewOpacity(A));
	T.bCentreX = true;
	T.bCentreY = true;
	T.EnableShadow(FLinearColor(0.f, 0.f, 0.f, A * 0.7f), FVector2D(2.f, 2.f));
	Canvas->DrawItem(T);
}

void ASAHUD::Fill(FLinearColor C)
{
	if (C.A <= 0.002f) return;
	FCanvasTileItem Tile(FVector2D::ZeroVector, FVector2D(W, H), C);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void ASAHUD::DrawHUD()
{
	Super::DrawHUD();
	ASAGameMode* G = GetWorld()->GetAuthGameMode<ASAGameMode>();
	if (!G || !Canvas) return;
	W = Canvas->ClipX;
	H = Canvas->ClipY;
	const float U = H / 1080.f; // sizes are written for 1080p
	const float RT = GetWorld()->GetRealTimeSeconds();
	const FLinearColor Pale(0.88f, 0.85f, 0.8f), Dim(0.55f, 0.53f, 0.5f), Blood(0.78f, 0.1f, 0.1f);
	ASACharacter* P = Cast<ASACharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	const float ST = G->StateTime;

	switch (G->State)
	{
	case ESAState::Title:
	{
		Fill(FLinearColor(0.f, 0.f, 0.f, 0.45f));
		const float A = FMath::Clamp(ST / 2.5f, 0.f, 1.f);
		Txt(TEXT("STILL AWAKE"), W * 0.5f, H * 0.32f, 120 * U, Pale, A, TEXT("Light"), (int32)(40 * U));
		Txt(TEXT("a very short nightmare"), W * 0.5f, H * 0.43f, 36 * U, Dim, A, TEXT("Italic"));
		// credits, come in a bit after the title
		const float CA = FMath::Clamp(ST / 2.5f - 0.2f, 0.f, 1.f);
		Txt(TEXT("coded & developed by Mahir Mozumder"), W * 0.5f, H * 0.505f, 30 * U, Pale, CA * 0.9f, TEXT("Light"), (int32)(3 * U));
		Txt(TEXT("Unreal Engine 5.9    \u00B7    C++"), W * 0.5f, H * 0.555f, 22 * U, Dim, CA * 0.8f);
		const float Pulse = 0.55f + 0.45f * FMath::Sin(RT * 2.5f);
		Txt(TEXT("click or press ENTER"), W * 0.5f, H * 0.66f, 34 * U, Pale, FMath::Clamp(ST / 2.5f - 0.4f, 0.f, 1.f) * Pulse, TEXT("Italic"));
		Txt(TEXT("WASD  move      MOUSE  look      SHIFT  run      E  take      ESC  pause"), W * 0.5f, H * 0.84f, 22 * U, Dim, A);
		Txt(TEXT("Headphones recommended.  Contains jump scares and flashing lights."), W * 0.5f, H * 0.9f, 22 * U, FLinearColor(0.5f, 0.24f, 0.24f), A);
		if (G->BestTime > 0.f) Txt(TEXT("best escape  ") + Time(G->BestTime), W * 0.5f, H * 0.95f, 22 * U, Dim, A * 0.8f);
		break;
	}
	case ESAState::Play:
	{
		// white blink when you pick something up
		if (G->PickupFlash > 1.2f) Fill(FLinearColor(1.f, 0.98f, 0.95f, (G->PickupFlash - 1.2f) * 0.8f));

		int32 Line = 0;
		for (int32 i = G->Msgs.Num() - 1; i >= 0 && Line < 2; i--)
		{
			const FSAMsg& M = G->Msgs[i];
			if (M.T < 0.f) continue;
			const float A = FMath::Min(FMath::Clamp(M.T / 0.6f, 0.f, 1.f), FMath::Clamp((M.Dur - M.T) / 0.8f, 0.f, 1.f));
			Txt(M.Text.ToString(), W * 0.5f, H * (0.82f - Line * 0.06f), 38 * U, M.Col, A, TEXT("Italic"));
			Line++;
		}
		if (G->ItemsGot > 0 || G->PlayTime > 12.f)
		{
			FString S;
			for (int32 i = 0; i < 3; i++) S += i < G->ItemsGot ? TEXT("\u25C6 ") : TEXT("\u25C7 ");
			Txt(S, W * 0.06f, H * 0.06f, 26 * U, FLinearColor(0.67f, 0.59f, 0.43f), 0.5f + 0.5f * FMath::Clamp(G->PickupFlash, 0.f, 1.f));
		}
		if (P && P->FocusItem) Txt(TEXT("E   take"), W * 0.5f, H * 0.58f, 24 * U, Pale, 0.75f);
		if (G->Nerve < 0.4f && G->Stalker && G->Stalker->bSeen && !UGameplayStatics::IsGamePaused(this))
		{
			const float Pulse = 0.5f + 0.5f * FMath::Sin(RT * 10.f);
			Txt(TEXT("LOOK AWAY"), W * 0.5f, H * 0.5f, 72 * U, Blood, (0.4f - G->Nerve) / 0.4f * Pulse, NAME_None, (int32)(14 * U));
		}
		if (UGameplayStatics::IsGamePaused(this))
		{
			Fill(FLinearColor(0.f, 0.f, 0.f, 0.7f));
			Txt(TEXT("PAUSED"), W * 0.5f, H * 0.4f, 80 * U, Pale, 1.f, TEXT("Light"), (int32)(16 * U));
			Txt(TEXT("ESC  resume        Q  quit to title"), W * 0.5f, H * 0.53f, 32 * U, Dim, 1.f, TEXT("Italic"));
		}
		break;
	}
	case ESAState::Caught:
	{
		// red strobe over its face
		const bool bStrobe = ((int32)(ST * 24.f)) % 5 == 0;
		if (bStrobe) Fill(FLinearColor(0.8f, 0.f, 0.f, 0.55f));
		Fill(FLinearColor(0.3f, 0.f, 0.f, FMath::Min(0.35f, ST * 0.3f)));
		if (ST > 1.3f) Fill(FLinearColor(0.f, 0.f, 0.f, (ST - 1.3f) / 0.3f));
		break;
	}
	case ESAState::Dead:
	{
		Fill(FLinearColor(0.02f, 0.f, 0.f, 1.f));
		const float A = FMath::Clamp(ST / 1.5f, 0.f, 1.f);
		Txt(TEXT("YOU DIDN'T WAKE UP."), W * 0.5f, H * 0.4f, 80 * U, Blood, A, TEXT("Light"), (int32)(12 * U));
		Txt(FString::Printf(TEXT("memories found  %d / 3          time  %s"), G->ItemsGot, *Time(G->PlayTime)), W * 0.5f, H * 0.52f, 24 * U, Dim, FMath::Clamp(ST - 1.f, 0.f, 1.f));
		Txt(TEXT("ENTER  try again        ESC  quit"), W * 0.5f, H * 0.66f, 32 * U, Pale, FMath::Clamp(ST - 1.6f, 0.f, 1.f) * (0.6f + 0.4f * FMath::Sin(RT * 2.5f)), TEXT("Italic"));
		break;
	}
	case ESAState::Win:
	{
		const FLinearColor White(1.f, 0.99f, 0.96f), Ink(0.16f, 0.14f, 0.13f);
		if (ST < 2.3f) Fill(White.CopyWithNewOpacity(FMath::Clamp(ST / 2.f, 0.f, 1.f)));
		else if (ST < 6.5f)
		{
			Fill(White);
			const float A1 = FMath::Min(FMath::Clamp((ST - 2.5f) / 0.8f, 0.f, 1.f), FMath::Clamp((6.4f - ST) / 0.4f, 0.f, 1.f));
			const float A2 = FMath::Min(FMath::Clamp((ST - 4.f) / 0.8f, 0.f, 1.f), FMath::Clamp((6.4f - ST) / 0.4f, 0.f, 1.f));
			Txt(TEXT("You wake up."), W * 0.5f, H * 0.45f, 80 * U, Ink, A1, TEXT("Light"));
			Txt(TEXT("3:08 AM.  Morning light through the curtains."), W * 0.5f, H * 0.56f, 36 * U, FLinearColor(0.35f, 0.33f, 0.3f), A2, TEXT("Italic"));
		}
		else
		{
			Fill(FLinearColor::Black);
			if (ST < 6.9f)
			{
				// ...still there
				for (int32 s = -1; s <= 1; s += 2)
				{
					FCanvasTileItem Eye(FVector2D(W * 0.5f + s * 70.f * U - 14.f * U, H * 0.44f), FVector2D(28.f * U, 9.f * U), FLinearColor(1.f, 0.98f, 0.94f));
					Canvas->DrawItem(Eye);
				}
			}
			if (ST > 7.6f)
			{
				const float A = FMath::Clamp((ST - 7.6f) / 1.5f, 0.f, 1.f);
				Txt(TEXT("STILL AWAKE"), W * 0.5f, H * 0.33f, 120 * U, Pale, A, TEXT("Light"), (int32)(40 * U));
				Txt(TEXT("you escaped in ") + Time(G->PlayTime), W * 0.5f, H * 0.47f, 36 * U, Dim, A, TEXT("Italic"));
				Txt(TEXT("thank you for playing"), W * 0.5f, H * 0.55f, 36 * U, Dim, FMath::Clamp((ST - 8.4f) / 1.5f, 0.f, 1.f), TEXT("Italic"));
				Txt(TEXT("ENTER  return to title"), W * 0.5f, H * 0.72f, 24 * U, Pale, FMath::Clamp(ST - 9.4f, 0.f, 1.f) * (0.6f + 0.4f * FMath::Sin(RT * 2.5f)));
			}
		}
		break;
	}
	}
}
