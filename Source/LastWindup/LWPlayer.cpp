#include "LWPlayer.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "LWGameMode.h"

using namespace LW;

namespace
{
	const float MouseSens = 2.5f;
	const float FireCycle = 0.42f;
}

ALWPlayer::ALWPlayer()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;

	Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
	Eye->SetupAttachment(GetCapsuleComponent());
	Eye->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	Eye->bUsePawnControlRotation = true;
	Eye->SetFieldOfView(100.f);

	FPostProcessSettings& PP = Eye->PostProcessSettings;
	PP.bOverride_AutoExposureMethod = true;
	PP.AutoExposureMethod = AEM_Manual;
	PP.bOverride_AutoExposureBias = true;
	PP.AutoExposureBias = 0.9f;
	PP.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PP.AutoExposureApplyPhysicalCameraExposure = false;
	PP.bOverride_ExpandGamut = true;
	PP.ExpandGamut = 0.f;
	PP.bOverride_BloomIntensity = true;
	PP.BloomIntensity = 0.f;
	PP.bOverride_VignetteIntensity = true;
	PP.VignetteIntensity = 0.55f;
	PP.bOverride_MotionBlurAmount = true;
	PP.MotionBlurAmount = 0.f;

	ViewRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ViewRoot"));
	ViewRoot->SetupAttachment(Eye);

	MuzzleFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
	MuzzleFlash->SetupAttachment(ViewRoot);
	MuzzleFlash->SetRelativeLocation(FVector(95.f, 16.f, -10.f));
	MuzzleFlash->bUseInverseSquaredFalloff = false;
	MuzzleFlash->LightFalloffExponent = 2.f;
	MuzzleFlash->SetIntensity(0.f);
	MuzzleFlash->SetAttenuationRadius(900.f);
	MuzzleFlash->SetLightColor(FLinearColor(1.f, 0.72f, 0.38f));
	MuzzleFlash->SetCastShadows(false);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 880.f;
	Move->MaxAcceleration = 5200.f;
	Move->BrakingDecelerationWalking = 2400.f;
	Move->GroundFriction = 8.f;
	Move->AirControl = 0.6f;
	Move->JumpZVelocity = 520.f;
	Move->GravityScale = 1.5f;
	Move->SetWalkableFloorAngle(50.f);
	Move->MaxStepHeight = 30.f;
}

void ALWPlayer::BeginPlay()
{
	Super::BeginPlay();
	BuildViewModel(GetWorld()->GetAuthGameMode<ALWGameMode>());
}

void ALWPlayer::BuildViewModel(ALWGameMode* Game)
{
	if (!Game || bBuilt)
	{
		return;
	}
	bBuilt = true;

	auto Part = [&](USceneComponent* Parent, ELWShape Shape, const FVector& Loc, const FRotator& Rot, const FVector& Size, const FLinearColor& Color, ELWMat Mat)
	{
		return Game->AddPart(this, Parent, Shape, Loc, Rot, Size, Color, Mat, false, false, false);
	};

	Gun = Game->AddPivot(this, ViewRoot, FVector(30.f, 15.f, -15.f));

	Part(Gun, ELWShape::Cylinder, FVector(30, 0, 2.5f), AlongX, FVector(4.4f, 4.4f, 50), LWCol::Brass, ELWMat::Brass);
	Part(Gun, ELWShape::Cone, FVector(57, 0, 2.5f), FRotator(90.f, 0.f, 0.f), FVector(9.5f, 9.5f, 10), LWCol::Brass, ELWMat::Brass);
	Part(Gun, ELWShape::Cylinder, FVector(13, 0, 2.5f), AlongX, FVector(5.4f, 5.4f, 2.4f), LWCol::Carmine, ELWMat::Wood);
	Part(Gun, ELWShape::Cylinder, FVector(42, 0, 2.5f), AlongX, FVector(5.4f, 5.4f, 2.4f), LWCol::Carmine, ELWMat::Wood);
	Part(Gun, ELWShape::Cube, FVector(52, 0, 5.8f), NoRot, FVector(1.2f, 1.2f, 2.6f), LWCol::Brass, ELWMat::Brass);
	Part(Gun, ELWShape::Cube, FVector(8, 0, -2.2f), NoRot, FVector(40, 5.4f, 6.5f), LWCol::Fir, ELWMat::Wood);
	Part(Gun, ELWShape::Cube, FVector(14, 0, -5.0f), NoRot, FVector(22, 5.7f, 1.2f), LWCol::Ivory, ELWMat::Wood);
	Part(Gun, ELWShape::Cube, FVector(-19, 0, -6), FRotator(12.f, 0.f, 0.f), FVector(18, 5, 12), LWCol::Fir, ELWMat::Wood);
	Part(Gun, ELWShape::Cube, FVector(-4, 0, 3.6f), NoRot, FVector(9, 6, 5), LWCol::Brass, ELWMat::Brass);
	Hammer = Game->AddPivot(this, Gun, FVector(-7.f, 0.f, 6.f));
	Part(Hammer, ELWShape::Cube, FVector(0, 0, 3.5f), NoRot, FVector(2.2f, 2.2f, 7), LWCol::Brass, ELWMat::Brass);

	Part(Gun, ELWShape::Cube, FVector(-19, -1, -13), FRotator(14.f, 0.f, 0.f), FVector(30, 9.5f, 9), LWCol::Carmine, ELWMat::Wood);
	Part(Gun, ELWShape::Cube, FVector(-3, -1, -8.5f), NoRot, FVector(9, 10.6f, 10), LWCol::Carmine, ELWMat::Wood);
	Part(Gun, ELWShape::Cube, FVector(2.0f, -1, -8.5f), NoRot, FVector(1.5f, 11.0f, 10.4f), LWCol::Ivory, ELWMat::Wood);
	Part(Gun, ELWShape::Sphere, FVector(-3, -6.7f, -6.5f), NoRot, FVector(2.8f), LWCol::Brass, ELWMat::Brass);

	Wrist = Game->AddPivot(this, Gun, FVector(4.f, -1.f, -9.f));
	Part(Wrist, ELWShape::Cylinder, FVector(0, 0, 1.5f), FRotator(0.f, 0.f, 90.f), FVector(2.6f, 2.6f, 9.6f), LWCol::Brass, ELWMat::Brass);
	Part(Wrist, ELWShape::Cube, FVector(6.5f, 0, 2.0f), NoRot, FVector(10, 8, 6), LWCol::Ivory, ELWMat::Wood);
	Part(Wrist, ELWShape::Cube, FVector(12.5f, 0, 5.5f), NoRot, FVector(5, 8.4f, 8), LWCol::Ivory, ELWMat::Wood);
	Part(Wrist, ELWShape::Cube, FVector(5.5f, -5.3f, 6.0f), NoRot, FVector(6, 2.6f, 5), LWCol::Ivory, ELWMat::Wood);
	Part(Wrist, ELWShape::Cube, FVector(12.6f, 0, 9.7f), NoRot, FVector(5.2f, 8.6f, 0.6f), LWCol::Carmine, ELWMat::Wood);

	UPointLightComponent* HandLight = NewObject<UPointLightComponent>(this);
	HandLight->SetupAttachment(ViewRoot);
	HandLight->SetRelativeLocation(FVector(8.f, -6.f, 12.f));
	HandLight->bUseInverseSquaredFalloff = false;
	HandLight->LightFalloffExponent = 2.f;
	HandLight->SetIntensity(1.1f);
	HandLight->SetAttenuationRadius(110.f);
	HandLight->SetLightColor(FLinearColor(1.f, 0.86f, 0.66f));
	HandLight->SetCastShadows(false);
	HandLight->RegisterComponent();
}

FVector ALWPlayer::GetMuzzle() const
{
	return Gun ? Gun->GetComponentTransform().TransformPosition(FVector(62.f, 0.f, 2.5f)) : GetActorLocation();
}

void ALWPlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ALWGameMode* Game = GetWorld()->GetAuthGameMode<ALWGameMode>();
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!Game || !PC)
	{
		return;
	}
	if (!bBuilt)
	{
		BuildViewModel(Game);
	}

	UCharacterMovementComponent* Move = GetCharacterMovement();
	const bool bPlaying = Game->GetState() == ELWState::Playing && !Game->IsPaused();
	FireCooldown = FMath::Max(0.f, FireCooldown - DeltaSeconds);
	bool bMoving = false;

	PlayingFor = bPlaying ? PlayingFor + DeltaSeconds : 0.f;
	if (bPlaying && !Game->IsAuto())
	{
		double MouseX = 0.0, MouseY = 0.0;
		PC->GetInputMouseDelta(MouseX, MouseY);
		if (PlayingFor < 0.2f)
		{
			MouseX = MouseY = 0.0;
		}
		FRotator Look = PC->GetControlRotation();
		Look.Yaw += MouseX * MouseSens;
		Look.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch) + MouseY * MouseSens, -85.0, 85.0);
		Look.Roll = 0.f;
		PC->SetControlRotation(Look);
		Sway = FMath::FInterpTo(Sway, FMath::Clamp(float(MouseX) * 0.5f, -4.f, 4.f), DeltaSeconds, 10.f);

		const float Forward = (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up) ? 1.f : 0.f)
			- (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down) ? 1.f : 0.f);
		const float Right = (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right) ? 1.f : 0.f)
			- (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left) ? 1.f : 0.f);
		const FRotator Yaw(0.f, Look.Yaw, 0.f);
		AddMovementInput(Yaw.Vector(), Forward);
		AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Right);
		bMoving = (Forward != 0.f || Right != 0.f) && Move->IsMovingOnGround();

		if (PC->WasInputKeyJustPressed(EKeys::SpaceBar))
		{
			Jump();
		}
		if (PC->IsInputKeyDown(EKeys::LeftMouseButton) && FireCooldown <= 0.f)
		{
			Fire(Game);
		}
	}

	const float Speed = GetVelocity().Size2D();
	bOnSnow = Move->IsMovingOnGround() && Game->SnowAt(GetActorLocation() - FVector(0.f, 0.f, 88.f)) > 0.12f;
	Move->MaxWalkSpeed = bOnSnow ? 1320.f : 880.f;
	Move->GroundFriction = bOnSnow ? 0.55f : 8.f;
	Move->BrakingDecelerationWalking = bOnSnow ? 160.f : 2400.f;
	Move->MaxAcceleration = bOnSnow ? 2500.f : 5200.f;
	SlideSoundTimer -= DeltaSeconds;
	if (bPlaying && bOnSnow && Speed > 500.f && SlideSoundTimer <= 0.f)
	{
		SlideSoundTimer = 0.5f;
		Game->Sfx2D(ELWSfx::Slide, 0.5f, FMath::FRandRange(0.9f, 1.1f));
	}
	const float WantFov = 100.f + (bOnSnow ? 8.f * FMath::Clamp(Speed / 1300.f, 0.f, 1.f) : 0.f);
	Eye->SetFieldOfView(StallsFov > 0.f ? StallsFov : FMath::FInterpTo(Eye->FieldOfView, WantFov, DeltaSeconds, 5.f));

	const bool bFalling = Move->IsFalling();
	if (bWasFalling && !bFalling)
	{
		LandDip = 1.f;
	}
	bWasFalling = bFalling;

	UpdateViewModel(DeltaSeconds, bMoving);
}

void ALWPlayer::Fire(ALWGameMode* Game)
{
	FireCooldown = FireCycle;
	Recoil = 1.f;
	FlashTime = 0.06f;

	const FVector Start = Eye->GetComponentLocation();
	const FVector Dir = Eye->GetForwardVector();
	FHitResult Hit;
	FCollisionQueryParams Params(FName(TEXT("LWShot")), false, this);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Dir * 30000.f, ECC_Visibility, Params);
	Game->OnShot(GetMuzzle(), Dir, Hit, bHit);
}

void ALWPlayer::AutoFire(ALWGameMode* Game)
{
	if (Game && FireCooldown <= 0.f)
	{
		Fire(Game);
	}
}

void ALWPlayer::SetRichPicture(bool bRich)
{
	FPostProcessSettings& PP = Eye->PostProcessSettings;
	PP.bOverride_BloomIntensity = true;
	PP.BloomIntensity = bRich ? 0.4f : 0.f;
	PP.bOverride_BloomThreshold = true;
	PP.BloomThreshold = 0.9f;
}

void ALWPlayer::LeaveForTheStalls()
{
	bGod = true;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	if (ViewRoot)
	{
		ViewRoot->SetVisibility(false, true);
	}
	StallsFov = 100.f;
}

void ALWPlayer::UpdateViewModel(float Dt, bool bMoving)
{
	if (!Gun || !Wrist || !Hammer)
	{
		return;
	}

	Recoil = FMath::Max(0.f, Recoil - Dt / 0.30f);
	const float Kick = FMath::Pow(Recoil, 1.6f);
	const float Open = FMath::Sin(FMath::Clamp(1.f - Recoil, 0.f, 1.f) * PI) * (Recoil > 0.f ? 1.f : 0.f);
	LandDip = FMath::Max(0.f, LandDip - Dt * 5.f);

	if (bMoving)
	{
		BobTime += Dt * (bOnSnow ? 5.f : 11.f);
	}
	const float BobY = bMoving ? FMath::Sin(BobTime) * (bOnSnow ? 0.3f : 0.9f) : 0.f;
	const float BobZ = bMoving ? -FMath::Abs(FMath::Cos(BobTime)) * (bOnSnow ? 0.2f : 0.8f) : 0.f;
	const float Lean = bOnSnow ? 4.f : 0.f;

	Gun->SetRelativeLocation(FVector(30.f - 6.5f * Kick, 15.f + BobY - Sway * 0.25f, -15.f + BobZ + 1.6f * Kick - 3.f * LandDip));
	Gun->SetRelativeRotation(FRotator(9.f * Kick - 3.f * LandDip, -Sway * 0.7f, Lean - Sway * 0.6f));
	Wrist->SetRelativeRotation(FRotator(-42.f * Open, 0.f, 0.f));
	Hammer->SetRelativeRotation(FRotator(Recoil > 0.f ? -38.f : 22.f, 0.f, 0.f));

	FlashTime = FMath::Max(0.f, FlashTime - Dt);
	MuzzleFlash->SetIntensity(FlashTime > 0.f ? 7.f : 0.f);
}

void ALWPlayer::Hurt(float Damage, const FVector& From, const TCHAR* CauseKey)
{
	ALWGameMode* Game = GetWorld()->GetAuthGameMode<ALWGameMode>();
	if (!Game || bGod || Health <= 0.f || Game->GetState() != ELWState::Playing)
	{
		return;
	}
	const float Floor = Game->IsRehearsal() ? 20.f : 0.f;
	Health = FMath::Max(Floor, Health - Damage);
	Game->OnPlayerHurt(Damage);
	if (Health <= 0.f)
	{
		Game->PlayerDied(CauseKey);
	}
}

void ALWPlayer::Knock(const FVector& Velocity)
{
	LaunchCharacter(Velocity, true, true);
}

void ALWPlayer::Heal(float Amount)
{
	Health = FMath::Min(100.f, Health + Amount);
}
