#include "LWGameMode.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "LWPlayer.h"
#include "LWProps.h"
#include "LWSettings.h"
#include "LWSnowman.h"
#include "Sound/SoundBase.h"

using namespace LW;

void ALWGameMode::Sfx(ELWSfx Sound, const FVector& At, float Volume, float Pitch)
{
	float Fade = 1.f;
	if (Hero)
	{
		Fade = FMath::Clamp(1.f - FVector::Dist(At, Hero->GetActorLocation()) / 5000.f, 0.25f, 1.f);
	}
	Sfx2D(Sound, Volume * Fade, Pitch);
}

void ALWGameMode::Sfx2D(ELWSfx Sound, float Volume, float Pitch)
{
	const int32 Index = int32(Sound);
	const float Loudness = Volume * LWSettings::GetSound();
	if (Sounds.IsValidIndex(Index) && Sounds[Index] && Loudness > 0.001f)
	{
		UGameplayStatics::PlaySound2D(this, Sounds[Index], Loudness, Pitch);
	}
}

void ALWGameMode::Puff(const FVector& At, const FVector& Dir, const FLinearColor& Color, int32 Count, float Size, float Speed)
{
	for (int32 i = 0; i < Count && Chips.Num() < 70; ++i)
	{
		FLWChip Chip;
		Chip.Size = Size * FMath::FRandRange(0.6f, 1.3f);
		Chip.Life = FMath::FRandRange(0.3f, 0.55f);
		Chip.Velocity = (Dir.GetSafeNormal() * 0.8f + FMath::VRand() * 0.75f) * Speed * FMath::FRandRange(0.5f, 1.1f);
		Chip.Mesh = AddPart(Dressing, nullptr, ELWShape::Cube, At, FRotator(FMath::FRandRange(0.f, 90.f), FMath::FRandRange(0.f, 90.f), 0.f), FVector(Chip.Size),
			Color, ELWMat::Snow, false, false, false);
		Chips.Add(Chip);
	}
}

void ALWGameMode::OnShot(const FVector& From, const FVector& Dir, const FHitResult& Hit, bool bHit)
{
	++Shots;
	Sfx2D(ELWSfx::Shot, 1.f, FMath::FRandRange(0.97f, 1.03f));

	const FVector End = bHit ? FVector(Hit.ImpactPoint) : From + Dir * 4000.f;
	if (ALWProp* Tracer = SpawnProp((From + End) * 0.5f, (End - From).Rotation()))
	{
		AddPart(Tracer, nullptr, ELWShape::Cube, FVector::ZeroVector, NoRot, FVector(FVector::Dist(From, End) * 0.9f, 1.4f, 1.4f), LWCol::Lamp, ELWMat::Glow, false, false, false);
		Tracer->SetLifeSpan(0.05f);
	}
	Puff(From, Dir, LWCol::Ivory, 2, 3.f, 260.f);

	if (!bHit)
	{
		return;
	}
	AActor* Target = Hit.GetActor();
	if (ALWSnowman* Snowman = Cast<ALWSnowman>(Target))
	{
		++Hits;
		HitMarker = 1.f;
		Snowman->TakeShot(Hit.ImpactPoint, Dir);
	}
	else if (ALWLatch* Latch = Cast<ALWLatch>(Target))
	{
		if (Latch->IsArmed())
		{
			++Hits;
			HitMarker = 1.f;
			OnLatch(Latch);
		}
		else
		{
			Sfx(ELWSfx::Chip, Hit.ImpactPoint, 0.8f, 1.4f);
		}
	}
	else
	{
		Sfx(ELWSfx::Chip, Hit.ImpactPoint, 0.6f, FMath::FRandRange(0.9f, 1.15f));
		Puff(Hit.ImpactPoint, Hit.ImpactNormal, LWCol::RawLight, 3, 5.f, 230.f);
	}
}

void ALWGameMode::OnLatch(ALWLatch* Latch)
{
	const FVector At = Latch->GetActorLocation();
	switch (Latch->Mechanism)
	{
	case ELWLatch::Bridge:
		Latch->SetArmed(false);
		bBridgeDown = true;
		Sfx(ELWSfx::Latch, At);
		Sfx(ELWSfx::Mech, At, 0.8f);
		break;
	case ELWLatch::Tree:
		Latch->SetArmed(false);
		TreeTarget += 90.f;
		Sfx(ELWSfx::Latch, At);
		Sfx(ELWSfx::Mech, At, 0.9f);
		break;
	case ELWLatch::Footlights:
		Latch->SetArmed(false);
		FootCooldown = 16.f;
		Sfx(ELWSfx::Latch, At);
		MeltStage();
		break;
	case ELWLatch::Clock:
		if (Phase == ELWPhase::Finale && WindLeft <= 0.f)
		{
			Latch->SetArmed(false);
			WindLeft = bRehearsal ? 2.2f : 5.5f;
			TickTimer = 0.f;
			Sfx(ELWSfx::Latch, At);
			Sfx(ELWSfx::Mech, At, 0.9f);
		}
		break;
	}
}

void ALWGameMode::MeltStage()
{
	const float Time = GetWorld()->GetTimeSeconds();
	HeatLeft = 6.f;
	Sfx2D(ELWSfx::Melt, 0.9f);
	for (FLWPatch& Patch : Patches)
	{
		if (Patch.bGrows && !Patch.bUpper)
		{
			Patch.HotUntil = Time + 9.f;
		}
	}
	TArray<TObjectPtr<ALWSnowman>> Company = Snowmen;
	for (ALWSnowman* Snowman : Company)
	{
		if (Snowman && Snowman->IsAlive() && !Snowman->IsUpper())
		{
			const FVector At = Snowman->GetActorLocation();
			if (StageArea.IsInside(FVector2D(At.X, At.Y)))
			{
				Puff(At, FVector::UpVector, LWCol::Snow, 4, 10.f, 260.f);
				Snowman->Scorch();
			}
		}
	}
}

void ALWGameMode::CrumbleAll()
{
	TArray<TObjectPtr<ALWSnowman>> Company = Snowmen;
	for (ALWSnowman* Snowman : Company)
	{
		if (Snowman)
		{
			Snowman->Crumble();
		}
	}
}

void ALWGameMode::ArmLatches(ELWLatch Mechanism, bool bArmed)
{
	for (ALWLatch* Latch : Latches)
	{
		if (Latch && Latch->Mechanism == Mechanism)
		{
			Latch->SetArmed(bArmed);
		}
	}
}

FVector ALWGameMode::LatchLocation(ELWLatch Mechanism) const
{
	for (const ALWLatch* Latch : Latches)
	{
		if (Latch && Latch->Mechanism == Mechanism)
		{
			return Latch->GetActorLocation();
		}
	}
	return FVector::ZeroVector;
}

void ALWGameMode::OnPlayerHurt(float Damage)
{
	DamageTaken += Damage;
	HurtFlash = 1.f;
	Sfx2D(ELWSfx::Hurt, 1.f);
}

ALWSnowman* ALWGameMode::SpawnSnowman(ELWKind Kind, const FVector& FloorLoc, float Yaw, bool bRise, bool bStationary, bool bDormant)
{
	const float HalfHeight = Kind == ELWKind::Drummer ? 100.f : 135.f;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Loc = FloorLoc + FVector(0.f, 0.f, HalfHeight + 3.f);
	ALWSnowman* Snowman = GetWorld()->SpawnActor<ALWSnowman>(Loc, FRotator(0.f, Yaw, 0.f), Params);
	if (Snowman)
	{
		Snowman->Setup(this, Kind, bRise, bStationary, bDormant);
		Snowmen.Add(Snowman);
		if (bRise)
		{
			Sfx(ELWSfx::Build, Loc, 0.9f);
		}
	}
	return Snowman;
}

void ALWGameMode::SnowmanDied(ALWSnowman* Snowman, const FVector& Dir)
{
	if (!Snowman)
	{
		return;
	}
	const FVector At = Snowman->GetActorLocation();
	Snowmen.Remove(Snowman);
	if (State == ELWState::Playing)
	{
		++Kills;
	}
	Sfx(ELWSfx::Kill, At, 1.f, Snowman->GetKind() == ELWKind::Usher ? 0.8f : 1.f);
	SpawnDebris(Snowman->GetKind(), At, Dir);

	const float Time = GetWorld()->GetTimeSeconds();
	for (FLWPatch& Patch : Patches)
	{
		if (Patch.bGrows && Time >= Patch.HotUntil && FVector::Dist2D(Patch.Loc, At) < 520.f)
		{
			Patch.Amount = FMath::Min(1.f, Patch.Amount + 0.2f);
			break;
		}
	}
}

void ALWGameMode::SpawnDebris(ELWKind Kind, const FVector& Loc, const FVector& Dir)
{
	ALWProp* Debris = SpawnProp(Loc);
	if (!Debris)
	{
		return;
	}
	Debris->SetLifeSpan(2.3f);

	auto Chunk = [&](ELWShape Shape, const FVector& Size, const FLinearColor& Color, ELWMat Mat, const FVector& Offset, float Speed, const FRotator& Rot)
	{
		UStaticMeshComponent* Part = AddPart(Debris, nullptr, Shape, Offset, Rot, Size, Color, Mat, false, false, false);
		if (!Part)
		{
			return Part;
		}
		Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Part->SetCollisionObjectType(ECC_PhysicsBody);
		Part->SetCollisionResponseToAllChannels(ECR_Ignore);
		Part->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Part->SetSimulatePhysics(true);
		const FVector Velocity = (Dir * 0.7f + FMath::VRand() * 0.7f + FVector(0.f, 0.f, 0.9f)).GetSafeNormal() * Speed * FMath::FRandRange(0.6f, 1.f);
		Part->SetPhysicsLinearVelocity(Velocity);
		Part->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 420.f);
		return Part;
	};

	const bool bUsher = Kind == ELWKind::Usher;
	const int32 Chunks = bUsher ? 10 : 6;
	const float Tall = bUsher ? 230.f : 160.f;
	for (int32 i = 0; i < Chunks; ++i)
	{
		const float Size = FMath::FRandRange(bUsher ? 16.f : 11.f, bUsher ? 34.f : 24.f);
		Chunk(ELWShape::Cube, FVector(Size), LWCol::Snow, ELWMat::Snow, FVector(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-25.f, 25.f), Tall * (float(i) / Chunks - 0.4f)),
			420.f, FRotator(FMath::FRandRange(0.f, 90.f), FMath::FRandRange(0.f, 90.f), 0.f));
	}
	for (int32 i = 0; i < 3; ++i)
	{
		Chunk(ELWShape::Sphere, FVector(9.f), LWCol::Brass, ELWMat::Brass, FVector(30.f, 0.f, 20.f - i * 18.f), 520.f, NoRot);
	}

	const FVector HatSize = bUsher ? FVector(58.f, 58.f, 58.f) : FVector(38.f, 38.f, 42.f);
	const float Side = FMath::RandBool() ? 1.f : -1.f;
	if (UStaticMeshComponent* Hat = Chunk(ELWShape::Cylinder, HatSize, LWCol::Fir, ELWMat::Wood, FVector(0.f, 0.f, Tall * 0.5f), 0.f, FRotator(0.f, Dir.Rotation().Yaw, 90.f)))
	{
		const FVector Roll = FVector::CrossProduct(FVector::UpVector, Dir).GetSafeNormal() * Side;
		Hat->SetPhysicsLinearVelocity(Roll * 260.f + Dir * 120.f + FVector(0.f, 0.f, 160.f));
		Hat->SetPhysicsAngularVelocityInDegrees(Dir.GetSafeNormal2D() * Side * 520.f);
	}
	if (!bUsher)
	{
		Chunk(ELWShape::Cylinder, FVector(56.f, 56.f, 30.f), LWCol::Carmine, ELWMat::Wood, FVector(30.f, 0.f, 0.f), 300.f, FRotator(0.f, 0.f, 70.f));
	}
}

void ALWGameMode::ThrowSnowball(ALWSnowman* From, const FVector& Start, const FVector& Target)
{
	const float Speed = 1500.f;
	const float Flight = FMath::Max(0.1f, FVector::Dist(Start, Target) / Speed);
	FVector Velocity = (Target - Start) / Flight;
	Velocity.Z += 0.5f * 240.f * Flight;

	ALWSnowball* Ball = GetWorld()->SpawnActor<ALWSnowball>(Start, NoRot);
	if (Ball)
	{
		Ball->Launch(this, Velocity);
		Sfx(ELWSfx::Throw, Start, 0.9f);
	}
}

bool ALWGameMode::SnowballStep(ALWSnowball* Ball, const FVector& From, const FVector& To)
{
	if (Hero && State == ELWState::Playing)
	{
		const FVector HeroLoc = Hero->GetActorLocation();
		const FVector Near = FMath::ClosestPointOnSegment(HeroLoc, From, To);
		if (FVector::Dist2D(Near, HeroLoc) < 54.f && FMath::Abs(Near.Z - HeroLoc.Z) < 100.f)
		{
			Hero->Hurt(12.f, From, TEXT("cause_drummer"));
			Puff(Near, From - To, LWCol::Snow, 5, 9.f, 260.f);
			return true;
		}
	}

	FHitResult Hit;
	FCollisionQueryParams Params(FName(TEXT("LWBall")), false, Ball);
	for (ALWSnowman* Snowman : Snowmen)
	{
		Params.AddIgnoredActor(Snowman);
	}
	if (Hero)
	{
		Params.AddIgnoredActor(Hero);
	}
	if (GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params))
	{
		Puff(Hit.ImpactPoint, Hit.ImpactNormal, LWCol::Snow, 4, 8.f, 220.f);
		Sfx(ELWSfx::Hit, Hit.ImpactPoint, 0.35f, 1.3f);
		return true;
	}
	return false;
}

bool ALWGameMode::ClearSight(const FVector& A, const FVector& B) const
{
	FCollisionQueryParams Params(FName(TEXT("LWSight")), false);
	for (ALWSnowman* Snowman : Snowmen)
	{
		Params.AddIgnoredActor(Snowman);
	}
	if (Hero)
	{
		Params.AddIgnoredActor(Hero);
	}
	for (ALWLatch* Latch : Latches)
	{
		Params.AddIgnoredActor(Latch);
	}
	return !GetWorld()->LineTraceTestByChannel(A, B, ECC_Visibility, Params);
}

bool ALWGameMode::ClearWalk(const FVector& A, const FVector& B) const
{
	FCollisionQueryParams Params(FName(TEXT("LWWalk")), false);
	const FVector Start(A.X, A.Y, 80.f), End(B.X, B.Y, 80.f);
	return !GetWorld()->SweepTestByObjectType(Start, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(55.f), Params);
}

void ALWGameMode::RebuildLinks()
{
	bLinksDirty = false;
	Links.Init(0u, Nodes.Num());
	for (int32 i = 0; i < Nodes.Num(); ++i)
	{
		for (int32 j = i + 1; j < Nodes.Num(); ++j)
		{
			if (ClearWalk(Nodes[i], Nodes[j]))
			{
				Links[i] |= 1u << j;
				Links[j] |= 1u << i;
			}
		}
	}
}

FVector ALWGameMode::NextStep(const FVector& From, const FVector& To)
{
	if (ClearWalk(From, To))
	{
		return To;
	}
	if (bLinksDirty)
	{
		RebuildLinks();
	}

	const int32 Count = Nodes.Num();
	TArray<float> Cost;
	TArray<int32> First;
	TArray<bool> Done;
	Cost.Init(BIG_NUMBER, Count);
	First.Init(-1, Count);
	Done.Init(false, Count);
	for (int32 i = 0; i < Count; ++i)
	{
		if (ClearWalk(From, Nodes[i]))
		{
			Cost[i] = FVector::Dist2D(From, Nodes[i]);
			First[i] = i;
		}
	}
	for (int32 Pass = 0; Pass < Count; ++Pass)
	{
		int32 Best_ = -1;
		for (int32 i = 0; i < Count; ++i)
		{
			if (!Done[i] && Cost[i] < BIG_NUMBER && (Best_ < 0 || Cost[i] < Cost[Best_]))
			{
				Best_ = i;
			}
		}
		if (Best_ < 0)
		{
			break;
		}
		Done[Best_] = true;
		for (int32 j = 0; j < Count; ++j)
		{
			if ((Links[Best_] & (1u << j)) && !Done[j])
			{
				const float Through = Cost[Best_] + FVector::Dist2D(Nodes[Best_], Nodes[j]);
				if (Through < Cost[j])
				{
					Cost[j] = Through;
					First[j] = First[Best_];
				}
			}
		}
	}

	int32 Exit = -1;
	float ExitCost = BIG_NUMBER;
	for (int32 i = 0; i < Count; ++i)
	{
		if (Cost[i] < BIG_NUMBER)
		{
			const float Total = Cost[i] + FVector::Dist2D(Nodes[i], To);
			if (Total < ExitCost && ClearWalk(Nodes[i], To))
			{
				ExitCost = Total;
				Exit = i;
			}
		}
	}
	if (Exit >= 0 && First[Exit] >= 0)
	{
		const FVector& Step = Nodes[First[Exit]];
		return FVector(Step.X, Step.Y, From.Z);
	}
	return To;
}

float ALWGameMode::SnowAt(const FVector& Loc) const
{
	for (const FLWPatch& Patch : Patches)
	{
		if (Patch.Amount > 0.12f && FMath::Abs(Loc.Z - Patch.Loc.Z) < 160.f
			&& FVector::Dist2D(Loc, Patch.Loc) < Patch.Radius * (0.35f + 0.65f * Patch.Amount))
		{
			return Patch.Amount;
		}
	}
	return 0.f;
}
