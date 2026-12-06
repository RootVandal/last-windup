#include "LWSnowman.h"

#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "LWGameMode.h"
#include "LWPlayer.h"

using namespace LW;

ALWSnowman::ALWSnowman()
{
	PrimaryActorTick.bCanEverTick = true;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(48.f, 100.f);
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Capsule->SetCollisionObjectType(ECC_Pawn);
	Capsule->SetCollisionResponseToAllChannels(ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Capsule->SetCanEverAffectNavigation(false);
	RootComponent = Capsule;
}

void ALWSnowman::Setup(ALWGameMode* InGame, ELWKind InKind, bool bRise, bool bInStationary, bool bDormant)
{
	Game = InGame;
	Kind = InKind;
	bStationary = bInStationary;
	if (!Game)
	{
		return;
	}

	if (Kind == ELWKind::Drummer)
	{
		Radius = 48.f;
		HalfHeight = 100.f;
		MaxHealth = Health = 2.f;
	}
	else
	{
		Radius = 78.f;
		HalfHeight = 135.f;
		MaxHealth = Health = 6.f;
	}
	Capsule->SetCapsuleSize(Radius, HalfHeight);

	Spin = Game->AddPivot(this, Capsule, FVector::ZeroVector);
	Fig = Game->AddPivot(this, Spin, FVector(0.f, 0.f, -HalfHeight));
	if (Kind == ELWKind::Drummer)
	{
		BuildDrummer();
	}
	else
	{
		BuildUsher();
	}

	StrafeSign = FMath::RandBool() ? 1.f : -1.f;
	Cooldown = FMath::FRandRange(1.0f, 1.8f);
	StepTarget = GetActorLocation();
	Mode = bDormant ? EMode::Dormant : (bRise ? EMode::Rise : EMode::Move);
	ModeTime = 0.f;
	UpdatePose(0.f);
}

void ALWSnowman::BuildDrummer()
{
	const FLinearColor Snow = LWCol::Snow;
	Game->AddPart(this, Fig, ELWShape::Sphere, FVector(0, 0, 48), NoRot, FVector(96), Snow, ELWMat::Snow);
	Game->AddPart(this, Fig, ELWShape::Sphere, FVector(0, 0, 112), NoRot, FVector(72), Snow, ELWMat::Snow);
	Game->AddPart(this, Fig, ELWShape::Cylinder, FVector(0, 0, 139), NoRot, FVector(52, 52, 10), LWCol::Carmine, ELWMat::Wood, false, false, false);
	Game->AddPart(this, Fig, ELWShape::Sphere, FVector(34, 0, 122), NoRot, FVector(8), LWCol::Brass, ELWMat::Brass, false, false, false);

	HeadPivot = Game->AddPivot(this, Fig, FVector(0, 0, 145));
	Game->AddPart(this, HeadPivot, ELWShape::Sphere, FVector(0, 0, 18), NoRot, FVector(50), Snow, ELWMat::Snow);
	Game->AddPart(this, HeadPivot, ELWShape::Sphere, FVector(22, -9, 24), NoRot, FVector(7), LWCol::Soot, ELWMat::Wood, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Sphere, FVector(22, 9, 24), NoRot, FVector(7), LWCol::Soot, ELWMat::Wood, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Cone, FVector(34, 0, 15), AlongX, FVector(8, 8, 24), LWCol::Carmine, ELWMat::Wood, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Cylinder, FVector(0, 0, 60), NoRot, FVector(38, 38, 42), LWCol::Fir, ELWMat::Wood);
	Game->AddPart(this, HeadPivot, ELWShape::Cylinder, FVector(0, 0, 43), NoRot, FVector(40, 40, 7), LWCol::Brass, ELWMat::Brass, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Cube, FVector(21, 0, 40), NoRot, FVector(16, 34, 3), LWCol::Soot, ELWMat::Wood, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Cone, FVector(0, 0, 94), NoRot, FVector(12, 12, 28), LWCol::Carmine, ELWMat::Wood, false, false, false);

	USceneComponent* Drum = Game->AddPivot(this, Fig, FVector(42, 0, 94), FRotator(-62.f, 0.f, 0.f));
	Game->AddPart(this, Drum, ELWShape::Cylinder, FVector(0, 0, 0), NoRot, FVector(56, 56, 30), LWCol::Carmine, ELWMat::Wood);
	Game->AddPart(this, Drum, ELWShape::Cylinder, FVector(0, 0, 16), NoRot, FVector(50, 50, 2), LWCol::Ivory, ELWMat::Wood, false, false, false);
	Game->AddPart(this, Drum, ELWShape::Cylinder, FVector(0, 0, 14), NoRot, FVector(59, 59, 4), LWCol::Brass, ELWMat::Brass, false, false, false);
	Game->AddPart(this, Drum, ELWShape::Cylinder, FVector(0, 0, -14), NoRot, FVector(59, 59, 4), LWCol::Brass, ELWMat::Brass, false, false, false);

	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		USceneComponent* Arm = Game->AddPivot(this, Fig, FVector(4, Side * 38.f, 124));
		Game->AddPart(this, Arm, ELWShape::Cube, FVector(47, 0, 0), NoRot, FVector(94, 5, 5), LWCol::Soot, ELWMat::Wood);
		Game->AddPart(this, Arm, ELWShape::Sphere, FVector(96, 0, 0), NoRot, FVector(13), LWCol::Ivory, ELWMat::Wood, false, false, false);
		(Side < 0 ? ArmL : ArmR) = Arm;
	}
}

void ALWSnowman::BuildUsher()
{
	const FLinearColor Snow = LWCol::Snow;
	Game->AddPart(this, Fig, ELWShape::Sphere, FVector(0, 0, 78), NoRot, FVector(156), Snow, ELWMat::Snow);
	Game->AddPart(this, Fig, ELWShape::Sphere, FVector(0, 0, 178), NoRot, FVector(118), Snow, ELWMat::Snow);
	Game->AddPart(this, Fig, ELWShape::Cylinder, FVector(0, 0, 172), NoRot, FVector(126, 126, 58), LWCol::Fir, ELWMat::Wood);
	Game->AddPart(this, Fig, ELWShape::Cube, FVector(61, 0, 174), NoRot, FVector(6, 30, 46), LWCol::Ivory, ELWMat::Wood, false, false, false);
	for (int32 i = 0; i < 3; ++i)
	{
		Game->AddPart(this, Fig, ELWShape::Sphere, FVector(65, 0, 190 - i * 16.f), NoRot, FVector(9), LWCol::Brass, ELWMat::Brass, false, false, false);
	}
	Game->AddPart(this, Fig, ELWShape::Cube, FVector(0, -58, 208), NoRot, FVector(32, 28, 8), LWCol::Brass, ELWMat::Brass, false, false, false);
	Game->AddPart(this, Fig, ELWShape::Cube, FVector(0, 58, 208), NoRot, FVector(32, 28, 8), LWCol::Brass, ELWMat::Brass, false, false, false);

	HeadPivot = Game->AddPivot(this, Fig, FVector(0, 0, 228));
	Game->AddPart(this, HeadPivot, ELWShape::Sphere, FVector(0, 0, 30), NoRot, FVector(78), Snow, ELWMat::Snow);
	Game->AddPart(this, HeadPivot, ELWShape::Sphere, FVector(35, -14, 38), NoRot, FVector(10), LWCol::Soot, ELWMat::Wood, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Sphere, FVector(35, 14, 38), NoRot, FVector(10), LWCol::Soot, ELWMat::Wood, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Cone, FVector(50, 0, 26), AlongX, FVector(12, 12, 32), LWCol::Carmine, ELWMat::Wood, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Cylinder, FVector(0, 0, 62), NoRot, FVector(92, 92, 5), LWCol::Fir, ELWMat::Wood);
	Game->AddPart(this, HeadPivot, ELWShape::Cylinder, FVector(0, 0, 92), NoRot, FVector(58, 58, 58), LWCol::Fir, ELWMat::Wood);
	Game->AddPart(this, HeadPivot, ELWShape::Cylinder, FVector(0, 0, 70), NoRot, FVector(60, 60, 12), LWCol::Carmine, ELWMat::Wood, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Cylinder, FVector(0, 0, 121.3f), NoRot, FVector(50, 50, 1), LWCol::Brass, ELWMat::Brass, false, false, false);
	Game->AddPart(this, HeadPivot, ELWShape::Cylinder, FVector(0, 0, 121.8f), NoRot, FVector(40, 40, 1), LWCol::Carmine, ELWMat::Wood, false, false, false);

	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		USceneComponent* Arm = Game->AddPivot(this, Fig, FVector(0, Side * 68.f, 200));
		Game->AddPart(this, Arm, ELWShape::Cube, FVector(0, 0, -36), NoRot, FVector(18, 18, 72), LWCol::Fir, ELWMat::Wood);
		Game->AddPart(this, Arm, ELWShape::Sphere, FVector(0, 0, -78), NoRot, FVector(24), Snow, ELWMat::Snow, false, false, false);
		(Side < 0 ? ArmL : ArmR) = Arm;
	}
}

void ALWSnowman::SetMode(EMode NewMode)
{
	Mode = NewMode;
	ModeTime = 0.f;
}

void ALWSnowman::Wake()
{
	if (Mode == EMode::Dormant && !bPassive)
	{
		Cooldown = 1.4f;
		SetMode(EMode::Move);
	}
}

void ALWSnowman::Walk(const FVector& Dir, float Speed, float Dt, FHitResult* OutHit)
{
	const FVector Delta = Dir.GetSafeNormal2D() * Speed * Dt;
	if (Delta.IsNearlyZero())
	{
		return;
	}
	FHitResult Hit;
	AddActorWorldOffset(Delta, true, &Hit);
	if (Hit.bBlockingHit)
	{
		if (OutHit)
		{
			*OutHit = Hit;
			return;
		}
		FVector Slide = FVector::VectorPlaneProject(Delta * (1.f - Hit.Time), Hit.Normal);
		Slide.Z = 0.f;
		AddActorWorldOffset(Slide, true);
	}
}

void ALWSnowman::FaceTowards(const FVector& Target, float Dt, float Rate)
{
	FRotator Want = (Target - GetActorLocation()).Rotation();
	Want.Pitch = 0.f;
	Want.Roll = 0.f;
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Want, Dt, Rate));
}

void ALWSnowman::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Game || Mode == EMode::Dead)
	{
		return;
	}
	if (Game->GetState() != ELWState::Playing)
	{
		UpdatePose(DeltaSeconds);
		return;
	}

	ModeTime += DeltaSeconds;
	Punch = FMath::Max(0.f, Punch - DeltaSeconds * 6.f);

	ALWPlayer* Hero = Game->GetHero();
	if (!Hero)
	{
		return;
	}
	const FVector Me = GetActorLocation();
	const FVector HeroLoc = Hero->GetActorLocation();
	const float Dist = FVector::Dist2D(Me, HeroLoc);
	const bool bSight = Game->ClearSight(Me + FVector(0.f, 0.f, HalfHeight * 0.7f), HeroLoc + FVector(0.f, 0.f, 45.f));

	if (Mode == EMode::Rise)
	{
		FaceTowards(HeroLoc, DeltaSeconds, 4.f);
		if (ModeTime >= 1.1f)
		{
			SetMode(EMode::Move);
		}
	}
	else if (Mode == EMode::Dormant)
	{
		if (Dist < 1500.f && bSight)
		{
			Wake();
		}
	}
	else if (Kind == ELWKind::Drummer)
	{
		TickDrummer(DeltaSeconds, HeroLoc, Dist, bSight);
	}
	else
	{
		TickUsher(DeltaSeconds, HeroLoc, Dist, bSight);
	}

	if (!bStationary && Mode != EMode::Attack && Mode != EMode::Dead)
	{
		for (ALWSnowman* Other : Game->GetSnowmen())
		{
			if (Other && Other != this && Other->IsAlive())
			{
				FVector Away = GetActorLocation() - Other->GetActorLocation();
				Away.Z = 0.f;
				const float Min = Radius + Other->GetRadius() + 20.f;
				const float Len = Away.Size();
				if (Len < Min && Len > 1.f)
				{
					AddActorWorldOffset(Away / Len * (Min - Len) * FMath::Min(1.f, DeltaSeconds * 6.f), true);
				}
			}
		}
	}

	if (Mode != EMode::Dead)
	{
		UpdatePose(DeltaSeconds);
	}
}

void ALWSnowman::TickDrummer(float Dt, const FVector& HeroLoc, float Dist, bool bSight)
{
	const FVector Me = GetActorLocation();
	Cooldown -= Dt;

	switch (Mode)
	{
	case EMode::Move:
	{
		FaceTowards(HeroLoc, Dt, 6.f);
		if (!bStationary)
		{
			PathTimer -= Dt;
			if (PathTimer <= 0.f)
			{
				PathTimer = FMath::FRandRange(0.3f, 0.5f);
				StepTarget = Game->NextStep(Me, HeroLoc);
			}
			StrafeTimer -= Dt;
			if (StrafeTimer <= 0.f)
			{
				StrafeTimer = FMath::FRandRange(1.4f, 2.8f);
				StrafeSign = -StrafeSign;
			}
			const FVector To = (HeroLoc - Me).GetSafeNormal2D();
			const FVector Side(-To.Y, To.X, 0.f);
			FVector Dir;
			if (!bSight || Dist > 1500.f)
			{
				Dir = StepTarget - Me;
			}
			else if (Dist < 650.f)
			{
				Dir = -To + Side * StrafeSign * 0.5f;
			}
			else
			{
				Dir = Side * StrafeSign;
			}
			Walk(Dir, Game->SnowAt(Me) > 0.15f ? 380.f : 300.f, Dt);
		}
		if (Cooldown <= 0.f && bSight && Dist < 2800.f)
		{
			SetMode(EMode::Windup);
			Game->Sfx(ELWSfx::Drum, Me, 1.f, FMath::FRandRange(0.96f, 1.04f));
		}
		break;
	}
	case EMode::Windup:
		FaceTowards(HeroLoc, Dt, 10.f);
		if (ModeTime >= 0.78f)
		{
			ALWPlayer* Hero = Game->GetHero();
			const FVector Start = Me + FVector(0.f, 0.f, HalfHeight + 25.f) + GetActorForwardVector() * 35.f;
			const FVector Lead = Hero ? Hero->GetVelocity() * (Dist / 1500.f) * 0.45f : FVector::ZeroVector;
			Game->ThrowSnowball(this, Start, HeroLoc + FVector(Lead.X, Lead.Y, 30.f));
			SetMode(EMode::Recover);
		}
		break;
	case EMode::Recover:
		if (ModeTime >= 0.4f)
		{
			Cooldown = FMath::FRandRange(1.5f, 2.6f);
			SetMode(EMode::Move);
		}
		break;
	default:
		SetMode(EMode::Move);
		break;
	}
}

void ALWSnowman::TickUsher(float Dt, const FVector& HeroLoc, float Dist, bool bSight)
{
	const FVector Me = GetActorLocation();
	const bool bOnSnow = Game->SnowAt(Me) > 0.15f;
	Cooldown -= Dt;

	switch (Mode)
	{
	case EMode::Move:
	{
		FaceTowards(HeroLoc, Dt, 5.f);
		PathTimer -= Dt;
		if (PathTimer <= 0.f)
		{
			PathTimer = FMath::FRandRange(0.3f, 0.5f);
			StepTarget = Game->NextStep(Me, HeroLoc);
		}
		if (Dist > 280.f)
		{
			Walk(bSight ? HeroLoc - Me : StepTarget - Me, bOnSnow ? 430.f : 310.f, Dt);
		}
		if (Cooldown <= 0.f && bSight && Dist < 1400.f)
		{
			SetMode(EMode::Windup);
			Game->Sfx(ELWSfx::Creak, Me);
		}
		break;
	}
	case EMode::Windup:
		FaceTowards(HeroLoc, Dt, 8.f);
		if (ModeTime >= 0.9f)
		{
			ChargeDir = (HeroLoc - Me).GetSafeNormal2D();
			bChargeHit = false;
			RollAngle = 0.f;
			SetMode(EMode::Attack);
			Game->Sfx(ELWSfx::Charge, Me);
		}
		break;
	case EMode::Attack:
	{
		const float Speed = bOnSnow ? 1900.f : 1450.f;
		SetActorRotation(ChargeDir.Rotation());
		FHitResult Hit;
		Walk(ChargeDir, Speed, Dt, &Hit);
		RollAngle += Speed * Dt / HalfHeight * 57.3f;

		ALWPlayer* Hero = Game->GetHero();
		const bool bTouch = Hero && (Hit.GetActor() == Hero || FVector::Dist2D(GetActorLocation(), HeroLoc) < Radius + 62.f);
		if (bTouch && !bChargeHit && FMath::Abs(HeroLoc.Z - Me.Z) < 220.f)
		{
			bChargeHit = true;
			Hero->Hurt(30.f, Me, TEXT("cause_usher"));
			Hero->Knock(ChargeDir * 950.f + FVector(0.f, 0.f, 330.f));
			SetMode(EMode::Recover);
		}
		else if (Hit.bBlockingHit && Hit.GetActor() != Hero && FVector::DotProduct(Hit.Normal, -ChargeDir) > 0.45f)
		{
			Game->Sfx(ELWSfx::Thud, Me);
			Game->Puff(Me + ChargeDir * Radius, -ChargeDir, LWCol::Snow, 7, 14.f, 380.f);
			SetMode(EMode::Stunned);
		}
		else if (ModeTime >= 1.0f)
		{
			SetMode(EMode::Recover);
		}
		break;
	}
	case EMode::Recover:
		if (ModeTime >= 0.7f)
		{
			Cooldown = 1.3f;
			SetMode(EMode::Move);
		}
		break;
	case EMode::Stunned:
		if (ModeTime >= 1.7f)
		{
			Cooldown = 0.6f;
			SetMode(EMode::Move);
		}
		break;
	default:
		SetMode(EMode::Move);
		break;
	}
}

void ALWSnowman::UpdatePose(float Dt)
{
	if (!Fig || !Spin || !HeadPivot || !ArmL || !ArmR)
	{
		return;
	}
	const float Time = GetWorld()->GetTimeSeconds();
	PoseAlpha = FMath::FInterpTo(PoseAlpha, Mode == EMode::Windup ? 1.f : 0.f, Dt, Mode == EMode::Windup ? 9.f : 12.f);
	const float Rise = Mode == EMode::Rise ? FMath::Clamp(ModeTime / 1.1f, 0.05f, 1.f) : 1.f;
	const float Worn = 1.f - 0.035f * (MaxHealth - Health);
	const float Stretch = 1.f + Punch * 0.14f;

	if (Kind == ELWKind::Drummer)
	{
		float PitchL = FMath::Lerp(-40.f, 76.f, PoseAlpha);
		float PitchR = PitchL;
		if (Mode == EMode::Move || Mode == EMode::Dormant)
		{
			PitchL += 9.f * FMath::Sin(Time * 15.f);
			PitchR += 9.f * FMath::Sin(Time * 15.f + PI);
		}
		ArmL->SetRelativeRotation(FRotator(PitchL, -20.f * PoseAlpha, 0.f));
		ArmR->SetRelativeRotation(FRotator(PitchR, 20.f * PoseAlpha, 0.f));
		const float Thin = 1.f - 0.06f * PoseAlpha;
		Fig->SetRelativeScale3D(FVector(Worn * Thin, Worn * Thin, Worn * Rise * Stretch * (1.f + 0.10f * PoseAlpha)));
	}
	else
	{
		HeadPivot->SetRelativeRotation(FRotator(-64.f * PoseAlpha, 0.f, 0.f));
		ArmL->SetRelativeRotation(FRotator(55.f * PoseAlpha, 0.f, 0.f));
		ArmR->SetRelativeRotation(FRotator(55.f * PoseAlpha, 0.f, 0.f));
		if (Mode == EMode::Attack)
		{
			Spin->SetRelativeRotation(FRotator(-RollAngle, 0.f, 0.f));
		}
		else
		{
			const float Daze = Mode == EMode::Stunned ? 9.f * FMath::Sin(Time * 18.f) * FMath::Max(0.f, 1.f - ModeTime * 0.7f) : 0.f;
			Spin->SetRelativeRotation(FRotator(-17.f * PoseAlpha, 0.f, Daze));
		}
		Fig->SetRelativeScale3D(FVector(Worn, Worn, Worn * Rise * Stretch));
	}
}

void ALWSnowman::TakeShot(const FVector& HitPoint, const FVector& Dir)
{
	if (Mode == EMode::Dead || !Game)
	{
		return;
	}
	Wake();
	Health -= 1.f;
	Punch = 1.f;
	Game->Puff(HitPoint, -Dir, LWCol::Snow, 4, 10.f, 300.f);
	if (Health <= 0.f)
	{
		Die(Dir);
		return;
	}
	Game->Sfx(ELWSfx::Hit, GetActorLocation());
	if (Kind == ELWKind::Drummer && Mode == EMode::Windup)
	{
		Cooldown = 0.9f;
		SetMode(EMode::Recover);
	}
}

void ALWSnowman::Scorch()
{
	if (Mode == EMode::Dead || !Game)
	{
		return;
	}
	Wake();
	Health -= 1.f;
	Punch = 1.f;
	if (Health <= 0.f)
	{
		Die(FVector::UpVector);
	}
}

void ALWSnowman::Crumble()
{
	if (Mode != EMode::Dead)
	{
		Die(FVector::UpVector);
	}
}

void ALWSnowman::Die(const FVector& Dir)
{
	Mode = EMode::Dead;
	SetActorEnableCollision(false);
	if (Game)
	{
		Game->SnowmanDied(this, Dir);
	}
	Destroy();
}
