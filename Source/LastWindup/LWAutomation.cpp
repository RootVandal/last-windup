#include "LWGameMode.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "LWPlayer.h"
#include "LWSettings.h"
#include "LWSnowman.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "UnrealClient.h"

using namespace LW;

namespace
{
	int32 GAutoRuns = 0;
	FString GAutoLog;
	int32 GProbeFrame = 0;
	FString GProbeLine;
	FString GProbeRaw;

	const TCHAR* LessonNames[] = { TEXT("walk"), TEXT("shoot"), TEXT("latch"), TEXT("slide"), TEXT("drummer"), TEXT("usher"), TEXT("footlights"), TEXT("clock") };

	void SaveReport(const TCHAR* File, const FString& Text)
	{
		FFileHelper::SaveStringToFile(Text, *(FPaths::ProjectSavedDir() / File));
	}

	void Quit()
	{
		FPlatformMisc::RequestExit(false);
	}
}

void ALWGameMode::Shot(const TCHAR* Name)
{
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Shots") / (FString(Name) + TEXT(".png"));
	FScreenshotRequest::RequestScreenshot(Path, true, false);
}

void ALWGameMode::AutoMove(const FVector& Loc, float Yaw, float Pitch)
{
	Hero->SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
	Hero->GetCharacterMovement()->StopMovementImmediately();
	GetWorld()->GetFirstPlayerController()->SetControlRotation(FRotator(Pitch, Yaw, 0.f));
}

bool ALWGameMode::AutoStepAt(float Time)
{
	if (AutoT < Time)
	{
		return false;
	}
	++AutoStep;
	return true;
}

bool ALWGameMode::AutoAim(const FVector& Target, float Dt)
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Hero->GetActorLocation() + FVector(0.f, 0.f, 64.f);
	const FRotator Want = (Target - Eye).Rotation();
	const FRotator Now = FMath::RInterpTo(PC->GetControlRotation(), Want, Dt, 9.f);
	PC->SetControlRotation(Now);
	return FMath::Abs(FRotator::NormalizeAxis(Want.Yaw - Now.Yaw)) < 1.5f && FMath::Abs(FRotator::NormalizeAxis(Want.Pitch - Now.Pitch)) < 1.5f;
}

void ALWGameMode::AutoWalk(const FVector& Target)
{
	const FVector Ahead = (Target - Hero->GetActorLocation()).GetSafeNormal2D();
	Hero->AddMovementInput(Ahead, 1.f);
	if (Hero->GetVelocity().Size2D() < 60.f)
	{
		Hero->AddMovementInput(FVector(-Ahead.Y, Ahead.X, 0.f), FMath::Sin(AutoT * 0.9f) > 0.f ? 1.f : -1.f);
	}
}

void ALWGameMode::AutoFight(float Dt)
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Hero->GetActorLocation() + FVector(0.f, 0.f, 64.f);
	ALWSnowman* Target = nullptr;
	float Nearest = 1e9f;
	for (ALWSnowman* Snowman : Snowmen)
	{
		if (!Snowman || !Snowman->IsAlive())
		{
			continue;
		}
		const float Dist = FVector::Dist(Eye, Snowman->GetActorLocation());
		if (Dist < Nearest && ClearSight(Eye, Snowman->GetActorLocation()))
		{
			Nearest = Dist;
			Target = Snowman;
		}
	}

	const FRotator Facing(0.f, PC->GetControlRotation().Yaw, 0.f);
	Hero->AddMovementInput(FRotationMatrix(Facing).GetUnitAxis(EAxis::Y), FMath::Sin(AutoT * 1.3f) > 0.f ? 1.f : -1.f);
	if (!Target)
	{
		return;
	}
	if (Nearest < 650.f)
	{
		Hero->AddMovementInput(Facing.Vector(), -1.f);
	}
	if (AutoAim(Target->GetActorLocation() + FVector(0.f, 0.f, 20.f), Dt) && AutoFireTimer <= 0.f)
	{
		AutoFireTimer = 0.85f;
		Hero->AutoFire(this);
	}
}

void ALWGameMode::TickAutomation(float Dt)
{
	if (!Hero || !GetWorld()->GetFirstPlayerController())
	{
		return;
	}
	AutoT += Dt;
	AutoFireTimer -= Dt;

	switch (AutoMode)
	{
	case ELWAuto::Shots: AutoShots(Dt); break;
	case ELWAuto::Bench: AutoBench(Dt); break;
	case ELWAuto::Restart: AutoRestart(Dt); break;
	case ELWAuto::Rehearsal: AutoRehearsal(Dt); break;
	case ELWAuto::Tour: AutoTour(Dt); break;
	default: break;
	}
}

void ALWGameMode::AutoShots(float Dt)
{
	auto FillDrifts = [this]()
	{
		for (FLWPatch& Patch : Patches)
		{
			if (Patch.bGrows)
			{
				Patch.Amount = 0.97f;
			}
		}
	};

	switch (AutoStep)
	{
	case 0: if (AutoStepAt(3.0f)) { Shot(TEXT("00_poster")); } break;
	case 1: if (AutoStepAt(3.15f)) { ToggleSettings(); } break;
	case 2: if (AutoStepAt(3.4f)) { Shot(TEXT("00b_settings")); } break;
	case 3: if (AutoStepAt(3.5f)) { ToggleSettings(); } break;
	case 4: if (AutoStepAt(3.6f)) { StartGame(); Hero->bGod = true; } break;
	case 5: if (AutoStepAt(5.2f)) { Shot(TEXT("01_first_view")); } break;
	case 6: if (AutoStepAt(5.3f)) { TogglePause(); } break;
	case 7: if (AutoStepAt(5.55f)) { Shot(TEXT("01b_pause")); } break;
	case 8: if (AutoStepAt(5.7f)) { TogglePause(); } break;
	case 9: if (AutoStepAt(5.8f)) { AutoMove(M(-3.f, -14.f, 0.92f), 0.f, 2.f); } break;
	case 10: if (AutoStepAt(7.4f)) { Shot(TEXT("02_corridor")); } break;
	case 11: if (AutoStepAt(7.8f)) { AutoMove(M(3.6f, -14.6f, 0.92f), -60.f, 6.f); } break;
	case 12: if (AutoStepAt(8.8f)) { Shot(TEXT("02b_tour_poster")); } break;
	case 13: if (AutoStepAt(9.2f)) { AutoMove(M(21.5f, -11.f, 0.92f), 150.f, 16.f); } break;
	case 14: if (AutoStepAt(10.2f)) { Shot(TEXT("03_backstage")); } break;
	case 15: if (AutoStepAt(10.6f)) { AutoMove(M(20.4f, -12.6f, 0.92f), -38.f, 6.f); } break;
	case 16: if (AutoStepAt(11.6f)) { Shot(TEXT("03b_crates")); } break;
	case 17:
		if (AutoStepAt(12.0f))
		{
			AutoMove(M(3.2f, -3.f, 0.92f), 12.f, 4.f);
			StartArena();
			FillDrifts();
		}
		break;
	case 18: AutoFight(Dt); if (AutoStepAt(15.8f)) { FillDrifts(); } break;
	case 19: AutoFight(Dt); if (AutoStepAt(16.8f)) { Shot(TEXT("04_fight")); } break;
	case 20: AutoFight(Dt); if (AutoStepAt(19.6f)) { Shot(TEXT("04b_fight")); } break;
	case 21: if (AutoStepAt(20.2f)) { CrumbleAll(); BuildQueue.Reset(); } break;
	case 22: if (AutoStepAt(22.6f)) { AutoMove(M(5.f, 5.f, 0.92f), 60.f, 8.f); } break;
	case 23: if (AutoStepAt(23.2f)) { Shot(TEXT("05_pocket_open")); } break;
	case 24: if (AutoStepAt(24.0f)) { AutoMove(M(2.9f, 1.2f, 6.52f), 209.2f, -2.7f); StartFinale(); } break;
	case 25: if (AutoStepAt(25.8f)) { Shot(TEXT("06_clock")); } break;
	case 26: if (AutoStepAt(26.2f)) { AutoMove(M(2.7f, 2.4f, 6.52f), 180.f, 5.f); } break;
	case 27: if (AutoStepAt(27.0f)) { Shot(TEXT("06b_key_note")); } break;
	case 28: if (AutoStepAt(27.4f)) { Winds = 3; Win(); } break;
	case 29: if (AutoStepAt(28.1f)) { Shot(TEXT("07a_wide")); } break;
	case 30: if (AutoStepAt(30.45f)) { Shot(TEXT("07_bow")); } break;
	case 31: if (AutoStepAt(32.95f)) { Shot(TEXT("07b_curtain")); } break;
	case 32: if (AutoStepAt(34.2f)) { Shot(TEXT("08_result")); } break;
	case 33: if (AutoStepAt(35.4f)) { Quit(); } break;
	default: break;
	}
}

void ALWGameMode::AutoBench(float Dt)
{
	switch (AutoStep)
	{
	case 0:
		if (AutoStepAt(1.0f))
		{
			Hero->bGod = true;
			AutoMove(M(3.2f, -3.f, 0.92f), 12.f, 4.f);
			StartArena();
			SpawnSnowman(ELWKind::Usher, M(13.f, 0.f, 0.f), 180.f, true);
			SpawnSnowman(ELWKind::Usher, M(14.f, 6.f, 0.f), 180.f, true);
			SpawnSnowman(ELWKind::Drummer, M(6.f, 6.f, 0.f), 180.f, true);
			SpawnSnowman(ELWKind::Drummer, M(14.f, -6.f, 0.f), 180.f, true);
			MeltStage();
		}
		break;
	case 1:
		AutoFight(Dt);
		if (AutoStepAt(6.0f))
		{
			BenchFrames.Reset();
		}
		break;
	case 2:
		AutoFight(Dt);
		BenchFrames.Add(Dt);
		if (AutoStepAt(26.0f))
		{
			BenchFrames.Sort();
			double Sum = 0.0;
			for (const float Frame : BenchFrames)
			{
				Sum += Frame;
			}
			const int32 Count = FMath::Max(1, BenchFrames.Num());
			const float Avg = float(Count / FMath::Max(1e-6, Sum));
			const float Low1 = 1.f / FMath::Max(1e-6f, BenchFrames[FMath::Clamp(int32(Count * 0.99f), 0, Count - 1)]);
			const float Worst = 1.f / FMath::Max(1e-6f, BenchFrames.Last());
			FVector2D View(0.f, 0.f);
			if (GEngine && GEngine->GameViewport)
			{
				GEngine->GameViewport->GetViewportSize(View);
			}
			FString Report;
			Report += FString::Printf(TEXT("adapter: %s\n"), *GRHIAdapterName);
			Report += FString::Printf(TEXT("mode: %s\n"), bLowSpec ? TEXT("light (integrated graphics)") : TEXT("full"));
			Report += FString::Printf(TEXT("resolution: %dx%d\n"), int32(View.X), int32(View.Y));
			Report += FString::Printf(TEXT("screen_percentage_at_end: %d\n"), FMath::RoundToInt(ScreenPct));
			Report += FString::Printf(TEXT("frames: %d\n"), Count);
			Report += FString::Printf(TEXT("avg_fps: %.1f\nlow1_fps: %.1f\nmin_fps: %.1f\n"), Avg, Low1, Worst);
			Report += FString::Printf(TEXT("snowmen: %d\n"), AliveCount());
			SaveReport(TEXT("bench.txt"), Report);
		}
		break;
	case 3: if (AutoStepAt(26.5f)) { Quit(); } break;
	default: break;
	}
}

void ALWGameMode::AutoRestart(float Dt)
{
	auto StateName = [this]() -> const TCHAR*
	{
		switch (State)
		{
		case ELWState::Menu: return TEXT("poster");
		case ELWState::Playing: return TEXT("playing");
		case ELWState::Lost: return TEXT("defeat screen");
		case ELWState::Won: return TEXT("result screen");
		default: return TEXT("bow");
		}
	};

	switch (AutoStep)
	{
	case 0:
		if (AutoStepAt(1.5f))
		{
			GAutoLog += FString::Printf(TEXT("run %d starts in: %s\n"), GAutoRuns, StateName());
			if (State == ELWState::Menu)
			{
				StartGame();
			}
		}
		break;
	case 1:
		if (AutoStepAt(3.0f))
		{
			if (GAutoRuns >= 2)
			{
				GAutoLog += FString::Printf(TEXT("after two restarts: state=%s health=%d play_time=%.1f winds=%d\n"),
					StateName(), FMath::RoundToInt(GetHeroHealth()), PlayTime, Winds);
				SaveReport(TEXT("restart.txt"), GAutoLog);
				Quit();
			}
			else if (GAutoRuns == 0)
			{
				Hero->Hurt(999.f, Hero->GetActorLocation() + FVector(100.f, 0.f, 0.f), TEXT("cause_drummer"));
			}
			else
			{
				Winds = 3;
				Win();
			}
		}
		break;
	case 2:
		if (AutoStepAt(GAutoRuns == 0 ? 4.5f : 10.5f))
		{
			GAutoLog += FString::Printf(TEXT("run %d ended in: %s\n"), GAutoRuns, StateName());
			++GAutoRuns;
			Restart(false);
		}
		break;
	default:
		break;
	}
}

void ALWGameMode::AutoRehearsal(float Dt)
{
	if (State == ELWState::Won || AutoT > 150.f)
	{
		if (AutoStep < 100)
		{
			AutoStep = 100;
			AutoShotAt = AutoT + 1.f;
			AutoNotes += FString::Printf(TEXT("finished: %s\n"), State == ELWState::Won ? TEXT("yes") : TEXT("NO, timed out"));
			AutoNotes += FString::Printf(TEXT("total_time: %.1f s\nshots: %d\nhits: %d\nlowest_health: %d\n"), PlayTime, Shots, Hits, FMath::RoundToInt(AutoLowHealth));
			SaveReport(TEXT("rehearsal.txt"), AutoNotes);
		}
		else if (AutoStep == 100 && AutoT >= AutoShotAt)
		{
			AutoStep = 101;
			Shot(TEXT("r9_done"));
		}
		else if (AutoStep == 101 && AutoT >= AutoShotAt + 1.2f)
		{
			Quit();
		}
		return;
	}
	if (State != ELWState::Playing)
	{
		return;
	}

	const int32 Number = GetLessonNumber();
	if (AutoStep != Number)
	{
		AutoStep = Number;
		AutoShotAt = AutoT + 0.8f;
		AutoNotes += FString::Printf(TEXT("lesson %d (%s) started at %.1f s\n"), Number, LessonNames[Number - 1], PlayTime);
	}
	if (AutoShotAt > 0.f && AutoT >= AutoShotAt)
	{
		AutoShotAt = 0.f;
		Shot(*FString::Printf(TEXT("r%d_%s"), Number, LessonNames[Number - 1]));
	}
	AutoLowHealth = FMath::Min(AutoLowHealth, GetHeroHealth());

	auto ShootAt = [this, Dt](const FVector& Target)
	{
		if (AutoAim(Target, Dt) && AutoFireTimer <= 0.f)
		{
			AutoFireTimer = 0.6f;
			Hero->AutoFire(this);
		}
	};
	auto ShootFrom = [this, &ShootAt](const FVector& Stand, const FVector& Target)
	{
		if (FVector::Dist2D(Hero->GetActorLocation(), Stand) > 150.f)
		{
			AutoAim(Stand + FVector(0.f, 0.f, 150.f), GetWorld()->GetDeltaSeconds());
			AutoWalk(Stand);
		}
		else
		{
			ShootAt(Target);
		}
	};
	const FVector ArenaSpot = M(33.5f, 0.f, 0.f);

	switch (Lesson)
	{
	case ELWLesson::Walk:
		AutoAim(M(6.f, 0.f, 1.f), Dt);
		if (LessonTime > 1.2f)
		{
			AutoWalk(M(6.f, 0.f, 0.f));
		}
		break;
	case ELWLesson::Shoot:
		if (LessonTarget.IsValid())
		{
			ShootAt(LessonTarget->GetActorLocation() + FVector(0.f, 0.f, 20.f));
		}
		break;
	case ELWLesson::Latch:
		if (!bBridgeDown)
		{
			ShootAt(LatchLocation(ELWLatch::Bridge));
		}
		break;
	case ELWLesson::Slide:
		AutoAim(M(34.f, 0.f, 1.5f), Dt);
		AutoWalk(M(34.f, 0.f, 0.f));
		break;
	case ELWLesson::Drummer:
	case ELWLesson::Usher:
		AutoFight(Dt);
		break;
	case ELWLesson::Footlights:
		if (HeatLeft <= 0.f)
		{
			ShootFrom(ArenaSpot, LatchLocation(ELWLatch::Footlights));
		}
		break;
	case ELWLesson::Clock:
		if (WindLeft <= 0.f)
		{
			ShootFrom(ArenaSpot, LatchLocation(ELWLatch::Clock));
		}
		break;
	default:
		break;
	}
}

void ALWGameMode::AutoTour(float Dt)
{
	if (GProbeFrame > 0)
	{
		APlayerController* PC = GetWorld()->GetFirstPlayerController();
		GProbeLine += bPausedByMenu ? TEXT("P") : TEXT("-");
		GProbeRaw += PC->WasInputKeyJustPressed(EKeys::Escape) ? TEXT("j") : (PC->IsInputKeyDown(EKeys::Escape) ? TEXT("d") : TEXT("."));
		FSlateApplication& Slate = FSlateApplication::Get();
		if (GProbeFrame >= 10 && GProbeFrame <= 30)
		{
			Slate.ProcessKeyDownEvent(FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, true, 0, 0));
		}
		if (GProbeFrame == 32 || GProbeFrame == 48)
		{
			Slate.ProcessKeyUpEvent(FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0));
		}
		if (GProbeFrame == 45)
		{
			Slate.ProcessKeyDownEvent(FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0));
		}
		if (++GProbeFrame > 70)
		{
			GAutoLog += FString::Printf(TEXT("Esc held 32 frames, then tapped at 45. pause per frame:\n%s\n%s\n"), *GProbeLine, *GProbeRaw);
			SaveReport(TEXT("tour.txt"), GAutoLog);
			Quit();
		}
		return;
	}
	if (GAutoRuns == 0)
	{
		if (AutoStepAt(1.5f))
		{
			++GAutoRuns;
			OpenRehearsal();
		}
		return;
	}
	if (!AutoStepAt(1.5f + AutoStep * 1.3f))
	{
		return;
	}

	if (GAutoRuns == 1)
	{
		static const int32 Moves[] = { 1, 1, 1, -1, -1, -1, 1, 1, 1, 1, 1, 1, 1, 1 };
		const int32 Index = AutoStep - 1;
		if (State == ELWState::Won || Index >= int32(UE_ARRAY_COUNT(Moves)))
		{
			GAutoLog += FString::Printf(TEXT("rehearsal ended in: %s\n"), State == ELWState::Won ? TEXT("won") : TEXT("NOT won"));
			++GAutoRuns;
			OpenStage();
			return;
		}
		SkipLesson(Moves[Index]);
		GAutoLog += FString::Printf(TEXT("arrow %+d -> lesson %d at x=%.0f\n"), Moves[Index], GetLessonNumber(), Hero->GetActorLocation().X);
		Shot(*FString::Printf(TEXT("t_lesson_%02d"), AutoStep));
		return;
	}

	static const int32 Moves[] = { 1, 1, 1, -1, 1, 1, 1, -1, 1, 1 };
	const int32 Index = AutoStep - 1;
	if (Index < int32(UE_ARRAY_COUNT(Moves)))
	{
		TourStep(Moves[Index]);
		const FVector At = Hero->GetActorLocation();
		GAutoLog += FString::Printf(TEXT("arrow %+d -> stop %d at (%.0f, %.0f, %.0f), snowmen %d\n"), Moves[Index], TourStop + 1, At.X, At.Y, At.Z, AliveCount());
		Shot(*FString::Printf(TEXT("t_stop_%02d"), AutoStep));
		return;
	}
	LWSettings::bInvincible = true;
	Hero->Hurt(999.f, Hero->GetActorLocation() + FVector(100.f, 0.f, 0.f), TEXT("cause_drummer"));
	GAutoLog += FString::Printf(TEXT("G on, hit for 999: health %d, state %s\n"), FMath::RoundToInt(GetHeroHealth()), State == ELWState::Playing ? TEXT("playing") : TEXT("NOT playing"));
	LWSettings::bInvincible = false;
	GProbeFrame = 1;
	FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0));
}
