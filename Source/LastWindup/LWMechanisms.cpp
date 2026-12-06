#include "LWGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "LWPlayer.h"
#include "LWProps.h"
#include "LWSettings.h"
#include "LWSnowman.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace LW;

void ALWGameMode::TickMechanisms(float Dt)
{
	const float Time = GetWorld()->GetTimeSeconds();
	bool bMachineryMoving = false;

	if (Bridge && bBridgeDown && BridgeT < 1.3f)
	{
		BridgeT += Dt / 0.75f;
		float Pitch;
		if (BridgeT < 1.f)
		{
			Pitch = 86.f * (1.f - BridgeT * BridgeT);
		}
		else
		{
			if (!bBridgeLanded)
			{
				bBridgeLanded = true;
				bLinksDirty = true;
				const FVector Hinge = Bridge->GetActorLocation();
				Sfx(ELWSfx::Thud, Hinge + FVector(170.f, 0.f, 0.f), 1.f);
				Puff(Hinge + FVector(330.f, 0.f, 10.f), FVector::UpVector, LWCol::RawLight, 6, 6.f, 240.f);
			}
			const float After = FMath::Clamp((BridgeT - 1.f) / 0.3f, 0.f, 1.f);
			Pitch = 5.f * FMath::Sin(After * PI) * (1.f - After);
		}
		Bridge->SetActorRotation(FRotator(Pitch, 0.f, 0.f));
		bMachineryMoving = true;
	}

	if (Tree && !FMath::IsNearlyEqual(TreeYaw, TreeTarget, 0.05f))
	{
		TreeYaw = FMath::FInterpConstantTo(TreeYaw, TreeTarget, Dt, 75.f);
		Tree->SetActorRotation(FRotator(0.f, TreeYaw, 0.f));
		bMachineryMoving = true;
		if (FMath::IsNearlyEqual(TreeYaw, TreeTarget, 0.05f))
		{
			bLinksDirty = true;
			TreeRearm = 0.8f;
			Sfx(ELWSfx::Thud, Tree->GetActorLocation(), 0.6f);
		}
	}
	if (TreeRearm > 0.f)
	{
		TreeRearm -= Dt;
		if (TreeRearm <= 0.f)
		{
			ArmLatches(ELWLatch::Tree, true);
		}
	}

	if (Gate && bGateOpen && GateT < 1.f)
	{
		GateT = FMath::Min(1.f, GateT + Dt / 1.6f);
		Gate->SetActorLocation(M(8.75f + 5.45f * FMath::SmoothStep(0.f, 1.f, GateT), 10.2f, 0.f));
		bMachineryMoving = true;
		if (GateT >= 1.f)
		{
			bLinksDirty = true;
		}
	}

	if (Curtain && bCurtainFalling && CurtainT < 1.f)
	{
		CurtainT = FMath::Min(1.f, CurtainT + Dt / 1.3f);
		const float Fall = CurtainT * CurtainT;
		Curtain->SetActorLocation(M(1.0f, 0.f, FMath::Lerp(12.4f, 3.3f, Fall)));
		if (CurtainT >= 1.f && !bCurtainLanded)
		{
			bCurtainLanded = true;
			Sfx2D(ELWSfx::Thud, 0.8f);
		}
	}

	if (King && bKingFalling && KingFall < 1.f)
	{
		KingFall = FMath::Min(1.f, KingFall + Dt / 0.9f);
		const float Fall = KingFall * KingFall;
		King->SetActorLocation(M(9.75f + 1.2f * Fall, 0.f, FMath::Lerp(10.4f, 1.3f, Fall)));
		King->SetActorRotation(FRotator(-78.f * Fall, 0.f, 12.f * Fall));
		if (KingFall >= 1.f)
		{
			const FVector Landed = King->GetActorLocation() - FVector(0.f, 0.f, 100.f);
			Sfx(ELWSfx::Thud, Landed, 1.f);
			Puff(Landed, FVector::UpVector, LWCol::Snow, 8, 12.f, 320.f);
		}
	}

	if (HeatLeft > 0.f)
	{
		HeatLeft -= Dt;
	}
	if (FootCooldown > 0.f)
	{
		FootCooldown -= Dt;
		if (FootCooldown <= 0.f)
		{
			ArmLatches(ELWLatch::Footlights, true);
			Sfx(ELWSfx::Latch, LatchLocation(ELWLatch::Footlights), 0.5f);
		}
	}
	const float Heat = FMath::Clamp(HeatLeft / 1.5f, 0.f, 1.f);
	if (FootLight)
	{
		FootLight->SetIntensity(FMath::Lerp(6.5f, 12.f, Heat) * (State == ELWState::Bow || State == ELWState::Won ? 0.6f : 1.f));
		FootLight->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.80f, 0.52f), FLinearColor(1.f, 0.5f, 0.3f), Heat));
	}
	if (FootLampMaterial)
	{
		FootLampMaterial->SetScalarParameterValue(TEXT("Glow"), FMath::Lerp(3.f, 14.f, Heat));
	}

	for (USceneComponent* Roller : RollerPivots)
	{
		if (Roller)
		{
			Roller->SetRelativeRotation(FRotator(Time * 70.f + Roller->GetRelativeLocation().X, 0.f, 0.f));
		}
	}
	if (WindLeft > 0.f || State == ELWState::Bow)
	{
		ClockSpin += Dt * 140.f;
	}
	for (int32 i = 0; i < Gears.Num(); ++i)
	{
		if (Gears[i])
		{
			Gears[i]->SetRelativeRotation(FRotator(0.f, 0.f, ClockSpin * (i == 0 ? 1.f : (i == 1 ? -1.52f : 2.37f))));
		}
	}
	if (bMachineryMoving)
	{
		PulleySpin += Dt * 160.f;
	}
	for (int32 i = 0; i < Pulleys.Num(); ++i)
	{
		if (Pulleys[i])
		{
			Pulleys[i]->SetRelativeRotation(FRotator(PulleySpin * (i & 1 ? -1.f : 1.f), 0.f, 0.f));
		}
	}
	if (SnowDrum && bSnowing)
	{
		SnowDrum->SetRelativeRotation(FRotator(Time * 55.f, 0.f, 0.f));
	}
}

void ALWGameMode::TickSnow(float Dt)
{
	const float Time = GetWorld()->GetTimeSeconds();

	for (FLWPatch& Patch : Patches)
	{
		if (Time < Patch.HotUntil)
		{
			Patch.Amount = FMath::Max(0.f, Patch.Amount - Dt * 0.9f);
		}
		else if (Patch.bGrows && bSnowing && State == ELWState::Playing)
		{
			Patch.Amount = FMath::Min(1.f, Patch.Amount + Dt * 0.075f);
		}

		const float Spread = 0.35f + 0.65f * Patch.Amount;
		if (UStaticMeshComponent* Disc = Patch.Disc.Get())
		{
			const bool bShow = Patch.Amount > 0.03f;
			Disc->SetVisibility(bShow);
			if (bShow)
			{
				Disc->SetRelativeScale3D(FVector(Patch.Radius * 2.f * Spread / 100.f, Patch.Radius * 2.f * Spread / 100.f, (3.f + 9.f * Patch.Amount) / 100.f));
			}
		}
		if (UStaticMeshComponent* Mound = Patch.Mound.Get())
		{
			const float Bulge = FMath::Clamp((Patch.Amount - 0.45f) / 0.55f, 0.f, 1.f);
			Mound->SetVisibility(Bulge > 0.02f);
			Mound->SetRelativeScale3D(FVector(Patch.Radius * 0.9f * Bulge / 100.f, Patch.Radius * 0.9f * Bulge / 100.f, 0.9f * Bulge));
		}
	}

	for (int32 i = 0; i < Flakes.Num(); ++i)
	{
		UStaticMeshComponent* Flake = Flakes[i];
		if (!Flake)
		{
			continue;
		}
		Flake->SetVisibility(bSnowing);
		if (bSnowing)
		{
			const FVector& Seed = FlakeSeeds[i];
			const float Fall = FMath::Frac(Seed.Z + Time * 0.2f);
			const float Drift = FMath::Sin(Time * 1.3f + i) * 0.25f;
			Flake->SetRelativeLocation(M(Seed.X + Drift, Seed.Y + FMath::Cos(Time + i * 2.f) * 0.2f, 10.f * (1.f - Fall)));
		}
	}
}

void ALWGameMode::TickChips(float Dt)
{
	for (int32 i = Chips.Num() - 1; i >= 0; --i)
	{
		FLWChip& Chip = Chips[i];
		UStaticMeshComponent* Mesh = Chip.Mesh.Get();
		Chip.Life -= Dt;
		if (!Mesh || Chip.Life <= 0.f)
		{
			if (Mesh)
			{
				Mesh->DestroyComponent();
			}
			Chips.RemoveAtSwap(i);
			continue;
		}
		Chip.Velocity.Z -= 980.f * Dt;
		FVector Loc = Mesh->GetRelativeLocation() + Chip.Velocity * Dt;
		Mesh->SetRelativeLocation(Loc);
		Mesh->SetRelativeScale3D(FVector(Chip.Size * FMath::Clamp(Chip.Life / 0.15f, 0.f, 1.f) / 100.f));
	}
}

void ALWGameMode::TickMusic(float Dt)
{
	bool bFight = false;
	if (State == ELWState::Playing)
	{
		for (const ALWSnowman* Snowman : Snowmen)
		{
			bFight |= Snowman && Snowman->IsRoused();
		}
	}
	FightMix = FMath::FInterpTo(FightMix, bFight ? 1.f : 0.f, Dt, 1.5f);

	float Loudness = 0.45f;
	if (State == ELWState::Lost)
	{
		Loudness = 0.15f;
	}
	else if (State == ELWState::Bow || State == ELWState::Won)
	{
		Loudness = 0.3f;
	}
	Loudness *= LWSettings::GetMusic() * 1.25f;
	if (MusicCalm)
	{
		MusicCalm->SetVolumeMultiplier(FMath::Max(0.001f, Loudness * (1.f - FightMix)));
	}
	if (MusicFight)
	{
		MusicFight->SetVolumeMultiplier(FMath::Max(0.001f, Loudness * FightMix));
	}
}
