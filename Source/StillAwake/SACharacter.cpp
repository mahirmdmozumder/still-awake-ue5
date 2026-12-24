#include "SACharacter.h"
#include "SAGameMode.h"
#include "SAPickup.h"
#include "SAStalker.h"
#include "SAShared.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

ASACharacter::ASACharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(32.f, 90.f);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(CamBase);
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(80.f);

	// flashlight isnt attached to the camera on purpose, it follows with a bit of lag (see UpdateFlashlight)
	FlashPivot = CreateDefaultSubobject<USceneComponent>(TEXT("FlashPivot"));
	FlashPivot->SetupAttachment(GetCapsuleComponent());
	FlashPivot->SetUsingAbsoluteRotation(true);
	FlashPivot->SetUsingAbsoluteLocation(true);

	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(FlashPivot);
	Flashlight->SetIntensityUnits(ELightUnits::Lumens);
	Flashlight->SetIntensity(FlashLumens);
	Flashlight->SetInnerConeAngle(11.f);
	Flashlight->SetOuterConeAngle(27.f);
	Flashlight->SetAttenuationRadius(2600.f);
	Flashlight->SetLightColor(FLinearColor(1.f, 0.9f, 0.76f));
	Flashlight->SetCastShadows(true);
	Flashlight->SetVolumetricScatteringIntensity(0.8f);
	Flashlight->SetSourceRadius(2.f);

	UCharacterMovementComponent* CM = GetCharacterMovement();
	CM->MaxWalkSpeed = WalkSpeed;
	CM->MaxAcceleration = 1400.f;
	CM->BrakingDecelerationWalking = 1600.f;
	CM->GroundFriction = 7.f;
	CM->bCanWalkOffLedges = true;
	CM->NavAgentProps.bCanCrouch = false;

	bUseControllerRotationYaw = true;
	AutoPossessPlayer = EAutoReceiveInput::Player0;
}

ASAGameMode* ASACharacter::GM() const
{
	return GetWorld() ? GetWorld()->GetAuthGameMode<ASAGameMode>() : nullptr;
}

void ASACharacter::BeginPlay()
{
	Super::BeginPlay();
	FlashRot = GetControlRotation();
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
		// clamp looking up/down a bit, real necks dont do 90
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->ViewPitchMin = -75.f;
			PC->PlayerCameraManager->ViewPitchMax = 70.f;
		}
	}
}

// -----------------------------------------------------------------------------
// input. built in code so there are no input assets to keep track of

static void Negate(FEnhancedActionKeyMapping& M, bool X, bool Y)
{
	UInputModifierNegate* N = NewObject<UInputModifierNegate>();
	N->bX = X; N->bY = Y; N->bZ = false;
	M.Modifiers.Add(N);
}

static void Swizzle(FEnhancedActionKeyMapping& M)
{
	UInputModifierSwizzleAxis* S = NewObject<UInputModifierSwizzleAxis>();
	S->Order = EInputAxisSwizzle::YXZ;
	M.Modifiers.Add(S);
}

void ASACharacter::BuildInput()
{
	if (IMC) return;
	auto Make = [this](EInputActionValueType Type, bool bWhenPaused)
	{
		UInputAction* A = NewObject<UInputAction>(this);
		A->ValueType = Type;
		A->bTriggerWhenPaused = bWhenPaused;
		return A;
	};
	IA_Move = Make(EInputActionValueType::Axis2D, false);
	IA_Look = Make(EInputActionValueType::Axis2D, false);
	IA_Run = Make(EInputActionValueType::Boolean, false);
	IA_Use = Make(EInputActionValueType::Boolean, false);
	IA_Confirm = Make(EInputActionValueType::Boolean, true);
	IA_Pause = Make(EInputActionValueType::Boolean, true);
	IA_Quit = Make(EInputActionValueType::Boolean, true);
	IA_God = Make(EInputActionValueType::Boolean, false);

	IMC = NewObject<UInputMappingContext>(this);
	// W = +Y, S = -Y, D = +X, A = -X
	Swizzle(IMC->MapKey(IA_Move, EKeys::W));
	{ FEnhancedActionKeyMapping& M = IMC->MapKey(IA_Move, EKeys::S); Swizzle(M); Negate(M, true, true); }
	IMC->MapKey(IA_Move, EKeys::D);
	Negate(IMC->MapKey(IA_Move, EKeys::A), true, true);
	Swizzle(IMC->MapKey(IA_Move, EKeys::Up));
	{ FEnhancedActionKeyMapping& M = IMC->MapKey(IA_Move, EKeys::Down); Swizzle(M); Negate(M, true, true); }
	Negate(IMC->MapKey(IA_Look, EKeys::Mouse2D), false, true);
	IMC->MapKey(IA_Run, EKeys::LeftShift);
	IMC->MapKey(IA_Use, EKeys::E);
	IMC->MapKey(IA_Use, EKeys::LeftMouseButton);
	IMC->MapKey(IA_Confirm, EKeys::Enter);
	IMC->MapKey(IA_Confirm, EKeys::SpaceBar);
	IMC->MapKey(IA_Confirm, EKeys::LeftMouseButton);
	IMC->MapKey(IA_Pause, EKeys::Escape);
	IMC->MapKey(IA_Quit, EKeys::Q);
	IMC->MapKey(IA_God, EKeys::F9);
}

void ASACharacter::SetupPlayerInputComponent(UInputComponent* PIC)
{
	Super::SetupPlayerInputComponent(PIC);
	BuildInput();

	if (APlayerController* PC = Cast<APlayerController>(Controller))
		if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Sub->ClearAllMappings();
			Sub->AddMappingContext(IMC, 0);
		}

	UEnhancedInputComponent* EI = CastChecked<UEnhancedInputComponent>(PIC);
	EI->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ASACharacter::Move);
	EI->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ASACharacter::Look);
	EI->BindAction(IA_Run, ETriggerEvent::Started, this, &ASACharacter::RunOn);
	EI->BindAction(IA_Run, ETriggerEvent::Completed, this, &ASACharacter::RunOff);
	EI->BindAction(IA_Use, ETriggerEvent::Started, this, &ASACharacter::Use);
	EI->BindAction(IA_Confirm, ETriggerEvent::Started, this, &ASACharacter::Confirm);
	EI->BindAction(IA_Pause, ETriggerEvent::Started, this, &ASACharacter::PauseKey);
	EI->BindAction(IA_Quit, ETriggerEvent::Started, this, &ASACharacter::QuitKey);
	EI->BindAction(IA_God, ETriggerEvent::Started, this, &ASACharacter::GodKey);
}

void ASACharacter::Move(const FInputActionValue& V)
{
	if (bFrozen) return;
	const FVector2D In = V.Get<FVector2D>();
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), In.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), In.X);
	MoveFwd = In.Y;
}

void ASACharacter::Look(const FInputActionValue& V)
{
	if (bFrozen) return;
	const FVector2D In = V.Get<FVector2D>();
	AddControllerYawInput(In.X * MouseSens);
	AddControllerPitchInput(In.Y * MouseSens);
}

void ASACharacter::Use()
{
	if (bFrozen || !FocusItem) return;
	if (ASAGameMode* G = GM()) G->ItemTaken(FocusItem);
	FocusItem = nullptr;
}

void ASACharacter::Confirm()
{
	if (ASAGameMode* G = GM()) G->Confirm();
}

void ASACharacter::PauseKey()
{
	if (ASAGameMode* G = GM()) G->TogglePause();
}

void ASACharacter::QuitKey()
{
	if (UGameplayStatics::IsGamePaused(this))
		if (ASAGameMode* G = GM()) G->QuitToTitle();
}

void ASACharacter::GodKey()
{
#if !UE_BUILD_SHIPPING
	if (ASAGameMode* G = GM())
	{
		G->bGod = !G->bGod;
		G->Say(G->bGod ? TEXT("god mode on") : TEXT("god mode off"), 0.f, 1.5f, FLinearColor::Yellow);
	}
#endif
}

// -----------------------------------------------------------------------------

FVector ASACharacter::EyeLocation() const { return Camera->GetComponentLocation(); }
FVector ASACharacter::EyeForward() const { return Camera->GetForwardVector(); }

void ASACharacter::DebugLookAt(FVector Target)
{
	if (Controller)
		Controller->SetControlRotation((Target - EyeLocation()).Rotation());
}

void ASACharacter::OnCaught(ASAStalker* By)
{
	bFrozen = true;
	CaughtBy = By;
	CaughtT = 0.f;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
}

void ASACharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float dt = DeltaSeconds;
	ASAGameMode* G = GM();
	if (!G) return;

	const bool bPlay = G->State == ESAState::Play;
	if (bPlay && bFrozen && !CaughtBy) bFrozen = false;
	if (!bPlay && G->State != ESAState::Caught) bFrozen = true;

	// run + stamina
	const bool bWantRun = bRunHeld && MoveFwd > 0.1f && !bExhausted && bPlay;
	GetCharacterMovement()->MaxWalkSpeed = bWantRun ? RunSpeed : (MoveFwd < -0.1f ? WalkSpeed * 0.65f : WalkSpeed);
	const float Speed = GetVelocity().Size2D();
	bRunning = bWantRun && Speed > 260.f;
	if (bRunning)
	{
		Stamina -= dt / 4.5f;
		if (Stamina <= 0.f)
		{
			Stamina = 0.f;
			bExhausted = true;
			SA::Play2D(this, TEXT("Breath"), 0.45f);
		}
	}
	else Stamina = FMath::Min(1.f, Stamina + dt * 0.14f);
	if (bExhausted && Stamina > 0.5f) bExhausted = false;
	MoveFwd = 0.f;

	// head bob + footsteps. one full sin cycle = 2 steps (~140cm)
	FVector CamOff = CamBase;
	if (Speed > 20.f && GetCharacterMovement()->IsMovingOnGround())
	{
		BobPhase += Speed * dt * (PI / 70.f);
		const float s = FMath::Sin(BobPhase);
		const float amp = bRunning ? 1.7f : 1.f;
		CamOff.Z -= FMath::Abs(s) * 2.4f * amp;
		CamOff.Y += s * 1.2f * amp;
		if ((s > 0.f) != (LastStepSin > 0.f))
		{
			const FVector Foot = GetActorLocation() - FVector(0.f, 0.f, 88.f);
			UGameplayStatics::PlaySoundAtLocation(this, SA::Snd(TEXT("Step")), Foot, bRunning ? 0.5f : 0.3f, SA::Rand(0.88f, 1.08f));
			if (FMath::FRand() < 0.05f)
				UGameplayStatics::PlaySoundAtLocation(this, SA::Snd(TEXT("Creak")), Foot, 0.25f, SA::Rand(0.9f, 1.1f));
		}
		LastStepSin = s;
	}

	// jumpscare: stare at its face, shake, zoom in
	if (G->State == ESAState::Caught && CaughtBy)
	{
		CaughtT += dt;
		const float Shake = 4.f * FMath::Max(0.f, 1.f - CaughtT / 1.4f);
		CamOff += FVector(0.f, SA::Rand(-Shake, Shake), SA::Rand(-Shake, Shake));
		if (Controller) Controller->SetControlRotation((CaughtBy->FaceLocation() - EyeLocation()).Rotation());
		Camera->SetFieldOfView(FMath::Lerp(80.f, 55.f, FMath::Min(1.f, CaughtT * 2.f)));
	}
	Camera->SetRelativeLocation(CamOff);

	UpdateFlashlight(dt, G->Fear);
	FindFocus();
	UpdatePost(dt);
}

void ASACharacter::UpdateFlashlight(float dt, float Fear)
{
	// lags behind where you look, like holding it in your hand
	// aimed a few deg low, otherwise the ceiling always gets the hotspot
	const FRotator Want = Camera->GetComponentRotation() + FRotator(-4.f, 0.f, 0.f);
	FlashRot = FMath::RInterpTo(FlashRot, Want, dt, 9.f);
	const FVector Hand = Camera->GetComponentLocation() + Want.RotateVector(FVector(12.f, 16.f, -18.f));
	FlashPivot->SetWorldLocationAndRotation(Hand, FlashRot);

	// up close the beam blows everything out to white (inverse square...)
	// so fake your eyes adjusting: dim it when it's pointed at something near
	float Near = 400.f;
	if (CaughtBy) Near = 55.f;
	else
	{
		// middle + both edges of the cone, hugging a wall still blew out with just one
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(FlashNear), false, this);
		const FVector From = Flashlight->GetComponentLocation();
		for (float Yaw : { 0.f, -20.f, 20.f })
		{
			const FVector Dir = (FlashRot + FRotator(0.f, Yaw, 0.f)).Vector();
			if (GetWorld()->LineTraceSingleByChannel(Hit, From, From + Dir * 400.f, ECC_Visibility, Q))
				Near = FMath::Min(Near, Hit.Distance * (Yaw == 0.f ? 1.f : 1.6f)); // edges count less
		}
	}
	const float WantDim = FMath::Clamp(FMath::Square(Near / 260.f), 0.06f, 1.f);
	NearDim = CaughtBy ? WantDim : FMath::FInterpTo(NearDim, WantDim, dt, 5.f);

	// flicker. more scared = more flicker
	NextFlicker -= dt * (1.f + Fear * 2.5f);
	if (NextFlicker <= 0.f)
	{
		StartFlicker(SA::Rand(0.35f, 1.f) + Fear * 0.6f);
		NextFlicker = SA::Rand(7.f, 15.f);
	}
	if (FlickerT > 0.f)
	{
		FlickerT -= dt;
		FlickSub -= dt;
		if (FlickSub <= 0.f)
		{
			static const float Vals[] = { 0.f, 0.f, 0.05f, 0.3f, 1.f, 0.6f };
			FlashFactor = Vals[FMath::RandRange(0, 5)];
			FlickSub = SA::Rand(0.03f, 0.13f);
		}
		if (FlickerT <= 0.f) FlashFactor = 1.f;
	}
	else FlashFactor = 0.96f + 0.04f * FMath::FRand();

	Flashlight->SetIntensity(FlashLumens * FlashFactor * NearDim);
}

void ASACharacter::FindFocus()
{
	FocusItem = nullptr;
	if (bFrozen) return;
	const FVector Eye = EyeLocation(), Fwd = EyeForward();
	float Best = 0.86f;
	for (TActorIterator<ASAPickup> It(GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - Eye;
		const float D = To.Size();
		if (D > UseDistance) continue;
		const float Dot = FVector::DotProduct(To / D, Fwd);
		if (Dot > Best) { Best = Dot; FocusItem = *It; }
	}
}

void ASACharacter::UpdatePost(float dt)
{
	ASAGameMode* G = GM();
	FPostProcessSettings& PP = Camera->PostProcessSettings;
	Camera->PostProcessBlendWeight = 1.f;

	// manual exposure so the dark actually stays dark
	PP.bOverride_AutoExposureMethod = true;
	PP.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	PP.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PP.AutoExposureApplyPhysicalCameraExposure = false;
	PP.bOverride_AutoExposureBias = true;
	PP.AutoExposureBias = ExposureBias;

	const float Fear = G->Fear;
	const float Lost = 1.f - G->Nerve;
	PP.bOverride_FilmGrainIntensity = true;
	PP.FilmGrainIntensity = 0.25f + Fear * 0.25f + Lost * 0.4f;
	PP.bOverride_VignetteIntensity = true;
	PP.VignetteIntensity = 0.55f + Fear * 0.35f;
	PP.bOverride_SceneFringeIntensity = true;
	PP.SceneFringeIntensity = 0.4f + Lost * 4.f + (Fear > 0.6f ? 1.f : 0.f);
	PP.bOverride_ColorSaturation = true;
	PP.ColorSaturation = FVector4(1.f, 1.f, 1.f, 0.85f - Lost * 0.4f);
	PP.bOverride_SceneColorTint = true;
	const float Red = FMath::Max(Fear * 0.25f, Lost * 0.6f);
	PP.SceneColorTint = FLinearColor(1.f, 1.f - Red * 0.45f, 1.f - Red * 0.5f);
	PP.bOverride_MotionBlurAmount = true;
	PP.MotionBlurAmount = 0.f;
}
