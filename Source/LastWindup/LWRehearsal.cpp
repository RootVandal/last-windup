#include "LWGameMode.h"

#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "LWLoc.h"
#include "LWPlayer.h"
#include "LWProps.h"
#include "LWSnowman.h"

using namespace LW;

namespace
{
	const float HalfWidth = 7.f;
	const float RoomStart = -3.f;
	const float RoomEnd = 44.f;
	const float WallHeight = 6.f;
	const float TrapStart = 18.3f;
	const float TrapEnd = 21.7f;
	const float LaneStart = 23.f;
	const float LaneEnd = 29.f;
	const float LaneHalfWidth = 2.6f;
	const float ArenaLine = 29.6f;

	const FVector WalkMark = M(6.f, 0.f, 0.f);
	const FVector DummySpot = M(12.5f, 0.f, 0.f);

	const int32 DrummerDrift = 1;
	const int32 UsherDrift = 2;
}

void ALWGameMode::BuildRehearsal()
{
	HeroStart = M(0.f, 0.f, 0.92f);
	HeroLook = FRotator::ZeroRotator;
	StageArea = FBox2D(FVector2D(LaneEnd, -HalfWidth) * 100.f, FVector2D(RoomEnd, HalfWidth) * 100.f);

	BuildRehearsalRoom();
	BuildRehearsalProps();
	BuildRehearsalLights();
}

void ALWGameMode::BuildRehearsalRoom()
{
	Boards(RoomStart, TrapStart, -7, 6);
	Boards(TrapEnd, RoomEnd, -7, 6);
	Boards(TrapStart, TrapEnd, -7, -3);
	Boards(TrapStart, TrapEnd, 2, 6);
	Trap(TrapStart, TrapEnd, -2.f, 2.f);

	Box(RoomStart - 0.3f, RoomEnd + 0.3f, -HalfWidth - 0.3f, -HalfWidth, 0.f, WallHeight, LWCol::Wall, ELWMat::Wood);
	Box(RoomStart - 0.3f, RoomEnd + 0.3f, HalfWidth, HalfWidth + 0.3f, 0.f, WallHeight, LWCol::Wall, ELWMat::Wood);
	Box(RoomStart - 0.3f, RoomStart, -HalfWidth, HalfWidth, 0.f, WallHeight, LWCol::Wall, ELWMat::Wood);
	Box(RoomEnd, RoomEnd + 0.3f, -HalfWidth, HalfWidth, 0.f, WallHeight, LWCol::Wall, ELWMat::Wood);
	for (const float Y : { -HalfWidth, HalfWidth - 0.04f })
	{
		Box(RoomStart, RoomEnd, Y, Y + 0.04f, 1.1f, 1.2f, LWCol::RawLight, ELWMat::Raw, false);
	}

	const float Wall0 = TrapStart - 0.3f;
	Box(Wall0, TrapStart, -HalfWidth, -2.f, 0.f, 5.f, LWCol::Fir, ELWMat::Wood);
	Box(Wall0, TrapStart, 2.f, HalfWidth, 0.f, 5.f, LWCol::Fir, ELWMat::Wood);
	Box(Wall0, TrapStart, -2.f, 2.f, 3.6f, 5.f, LWCol::Fir, ELWMat::Wood);
	Box(Wall0 - 0.06f, Wall0, -2.12f, -2.f, 0.f, 3.72f, LWCol::Brass, ELWMat::Brass, false);
	Box(Wall0 - 0.06f, Wall0, 2.f, 2.12f, 0.f, 3.72f, LWCol::Brass, ELWMat::Brass, false);
	Box(Wall0 - 0.06f, Wall0, -2.12f, 2.12f, 3.6f, 3.72f, LWCol::Brass, ELWMat::Brass, false);
	SpawnLatch(ELWLatch::Bridge, M(Wall0 - 0.14f, 3.f, 2.3f), NoRot, true);
	BuildDrawbridge(M(TrapStart, 0.f, 0.f));

	for (const float X : { LaneStart, LaneEnd })
	{
		Box(X, X + 0.2f, -HalfWidth, -LaneHalfWidth, 0.f, 5.f, LWCol::Fir, ELWMat::Wood);
		Box(X, X + 0.2f, LaneHalfWidth, HalfWidth, 0.f, 5.f, LWCol::Fir, ELWMat::Wood);
	}
	Flat(LaneStart + 0.2f, LaneEnd, -LaneHalfWidth - 0.05f, 1.f, 5.f, LWCol::Fir);
	Flat(LaneStart + 0.2f, LaneEnd, LaneHalfWidth + 0.05f, -1.f, 5.f, LWCol::Fir);
	Stitches(26.f, -LaneHalfWidth - 0.05f, 1.f, 5.f);
	Stitches(26.f, LaneHalfWidth + 0.05f, -1.f, 5.f);

	AddPatch(M(26.f, 0.f, 0.f), 290.f, 0.75f, false, false, false);
	AddPatch(M(37.5f, -3.2f, 0.f), 200.f, 1.f, true, false, false);
	AddPatch(M(39.f, 3.4f, 0.f), 200.f, 1.f, true, false, false);
}

void ALWGameMode::BuildRehearsalProps()
{
	Decal(Level, nullptr, TEXT("T_ChalkArrow"), M(2.6f, 0.f, 0.012f), AlongX, 110.f, 110.f);
	Decal(Level, nullptr, TEXT("T_ChalkCross"), WalkMark + FVector(0.f, 0.f, 1.2f), AlongX, 170.f, 170.f);
	Decal(Level, nullptr, TEXT("T_ChalkArrow"), M(15.2f, 0.f, 0.012f), AlongX, 110.f, 110.f);
	Decal(Level, nullptr, TEXT("T_ChalkArrow"), M(31.2f, 0.f, 0.012f), AlongX, 110.f, 110.f);

	if (ALWSnowman* Dummy = SpawnSnowman(ELWKind::Drummer, DummySpot, 180.f, false, true, true))
	{
		Dummy->SetPassive(true);
		LessonTarget = Dummy;
	}

	Crate(3.f, 4.6f, 5.2f, 6.8f, 1.6f, LWCol::Raw);
	Crate(4.9f, 5.9f, 5.7f, 6.7f, 1.f, LWCol::RawLight);
	Decal(Level, nullptr, TEXT("T_Stamp"), M(3.8f, 5.19f, 0.82f), FacingY, 130.f, 65.f);
	Decal(Level, nullptr, TEXT("T_Tour"), M(9.f, -HalfWidth + 0.01f, 2.1f), FacingY, 120.f, 160.f);
	for (int32 Spare = 0; Spare < 2; ++Spare)
	{
		AddPart(Level, nullptr, ELWShape::Cube, M(11.5f + Spare * 3.2f, 6.35f, 1.75f), FRotator(0.f, 0.f, -13.f), FVector(240.f, 6.f, 350.f),
			Spare ? LWCol::Carmine : LWCol::Raw, Spare ? ELWMat::Wood : ELWMat::Raw, false, true);
	}

	Flat(32.5f, 35.5f, 6.55f, -1.f, 4.f, LWCol::Fir);
	Crate(41.4f, 42.6f, 4.9f, 6.1f, 1.2f, LWCol::Raw);

	Box(32.f, 42.f, -6.9f, -6.5f, 0.f, 0.7f, LWCol::Fir, ELWMat::Wood);
	Box(32.f, 42.f, -6.94f, -6.46f, 0.7f, 0.76f, LWCol::Brass, ELWMat::Brass, false);
	for (int32 Lamp = 0; Lamp < 5; ++Lamp)
	{
		AddFootLamp(M(33.f + Lamp * 2.f, -6.32f, 0.4f), FacingY);
	}
	Box(36.95f, 37.05f, -5.5f, -5.4f, 0.f, 1.6f, LWCol::Brass, ELWMat::Brass, false);
	SpawnLatch(ELWLatch::Footlights, M(37.f, -5.45f, 1.95f), FacingY, false);

	BuildClockFace(M(RoomEnd - 0.06f, 0.f, 3.7f));
	AddGear(FVector(-2.f, -176.f, -30.f), 84.f);
	AddGear(FVector(-2.f, 168.f, 42.f), 54.f);
	Box(RoomEnd - 0.1f, RoomEnd, -0.22f, 0.22f, 1.4f, 2.1f, LWCol::Brass, ELWMat::Brass, false);
	SpawnLatch(ELWLatch::Clock, M(RoomEnd - 0.14f, 0.f, 1.75f), NoRot, false);
}

void ALWGameMode::BuildRehearsalLights()
{
	const FLinearColor Warm = LWCol::WarmLight;

	AddFill(FRotator(-60.f, 35.f, 0.f), 1.0f, LWCol::CoolLight);
	AddFill(FRotator(-18.f, 205.f, 0.f), 0.6f, FLinearColor(0.66f, 0.62f, 0.92f));

	AddSpot(M(-2.6f, 0.f, 4.8f), FRotator(-12.f, 0.f, 0.f), Warm, 5.5f, 3000.f, 42.f, true, 1.0f);
	AddSpot(M(29.6f, 0.f, 5.6f), FRotator(-22.f, 0.f, 0.f), Warm, 5.f, 2600.f, 52.f, true, 1.0f);
	FootLight = AddSpot(M(37.f, -6.1f, 0.6f), FRotator(14.f, 90.f, 0.f), Warm, 6.5f, 2200.f, 72.f, false, 1.0f);
	AddSpot(M(38.f, 0.f, 1.4f), FRotator(24.f, 0.f, 0.f), Warm, 4.5f, 1400.f, 22.f, false, 1.0f);

	AddPoint(M(8.f, 0.f, 4.6f), Warm, 2.6f, 1700.f);
	AddPoint(M(20.f, 0.f, -0.9f), FLinearColor(0.5f, 0.9f, 0.75f), 1.5f, 420.f);
	AddPoint(M(26.f, 0.f, 4.2f), LWCol::CoolLight, 2.4f, 1100.f);
	AddPoint(M(37.f, 0.f, 5.f), Warm, 2.2f, 1900.f);
}

void ALWGameMode::StartLesson(ELWLesson NewLesson)
{
	Lesson = NewLesson;
	LessonTime = 0.f;
	if (Hero)
	{
		Hero->Heal(100.f);
		Checkpoint = Hero->GetActorLocation();
	}

	switch (Lesson)
	{
	case ELWLesson::Drummer:
		Patches[DrummerDrift].Amount = 0.2f;
		LessonTarget = SpawnSnowman(ELWKind::Drummer, Patches[DrummerDrift].Loc, 180.f, true);
		break;
	case ELWLesson::Usher:
		Patches[UsherDrift].Amount = 0.2f;
		LessonTarget = SpawnSnowman(ELWKind::Usher, Patches[UsherDrift].Loc, 180.f, true);
		break;
	case ELWLesson::Footlights:
		for (FLWPatch& Patch : Patches)
		{
			if (Patch.bGrows)
			{
				Patch.Amount = 1.f;
			}
		}
		FootCooldown = 0.f;
		ArmLatches(ELWLatch::Footlights, true);
		Sfx(ELWSfx::Latch, LatchLocation(ELWLatch::Footlights), 0.7f);
		break;
	case ELWLesson::Clock:
		Phase = ELWPhase::Finale;
		Winds = 0;
		WindLeft = 0.f;
		ArmLatches(ELWLatch::Clock, true);
		Sfx(ELWSfx::Latch, LatchLocation(ELWLatch::Clock), 0.7f);
		break;
	default:
		break;
	}
}

void ALWGameMode::TickRehearsal(float Dt)
{
	if (!Hero)
	{
		return;
	}
	const FVector At = Hero->GetActorLocation();
	LessonTime += Dt;
	if (At.Z < -600.f)
	{
		Hero->SetActorLocation(Checkpoint, false, nullptr, ETeleportType::TeleportPhysics);
	}

	bool bDone = false;
	switch (Lesson)
	{
	case ELWLesson::Walk:
		bDone = FVector::Dist2D(At, WalkMark) < 170.f;
		break;
	case ELWLesson::Shoot:
	case ELWLesson::Drummer:
	case ELWLesson::Usher:
		bDone = !LessonTarget.IsValid() || !LessonTarget->IsAlive();
		break;
	case ELWLesson::Latch:
		bDone = bBridgeLanded;
		break;
	case ELWLesson::Slide:
		bDone = At.X > ArenaLine * 100.f;
		break;
	case ELWLesson::Footlights:
		bDone = HeatLeft > 0.f && HeatLeft < 4.f;
		break;
	case ELWLesson::Clock:
		if (TickWinding(Dt))
		{
			if (Winds >= 3)
			{
				FinishRehearsal();
				return;
			}
			ArmLatches(ELWLatch::Clock, true);
			Sfx(ELWSfx::Latch, LatchLocation(ELWLatch::Clock), 0.9f);
		}
		break;
	default:
		break;
	}

	if (bDone)
	{
		Sfx2D(ELWSfx::Chime, 0.3f, 1.8f);
		StartLesson(ELWLesson(int32(Lesson) + 1));
	}
}

void ALWGameMode::SkipLesson(int32 Dir)
{
	static const FVector Marks[] = {
		M(0.f, 0.f, 0.92f), M(6.f, 0.f, 0.92f), M(13.5f, 0.f, 0.92f), M(22.3f, 0.f, 0.92f),
		M(30.6f, 0.f, 0.92f), M(30.6f, 0.f, 0.92f), M(33.f, 0.f, 0.92f), M(36.f, 0.f, 0.92f),
	};
	static const float Yaws[] = { 0.f, 0.f, 35.f, 0.f, 0.f, 0.f, -54.f, 0.f };

	if (!Hero || State != ELWState::Playing)
	{
		return;
	}
	if (Dir > 0 && Lesson == ELWLesson::Clock)
	{
		FinishRehearsal();
		return;
	}
	const ELWLesson Next = ELWLesson(FMath::Max(0, int32(Lesson) + Dir));
	const bool bTargetAlive = LessonTarget.IsValid() && LessonTarget->IsAlive();
	const bool bKeepDummy = bTargetAlive && Lesson <= ELWLesson::Shoot && Next <= ELWLesson::Shoot;
	if (bTargetAlive && !bKeepDummy)
	{
		LessonTarget->Crumble();
	}
	if (Next <= ELWLesson::Shoot && !bKeepDummy)
	{
		if (ALWSnowman* Dummy = SpawnSnowman(ELWKind::Drummer, DummySpot, 180.f, false, true, true))
		{
			Dummy->SetPassive(true);
			LessonTarget = Dummy;
		}
	}
	if (Next <= ELWLesson::Latch)
	{
		bBridgeDown = false;
		bBridgeLanded = false;
		bLinksDirty = true;
		BridgeT = 0.f;
		if (Bridge)
		{
			Bridge->SetActorRotation(FRotator(86.f, 0.f, 0.f));
		}
		ArmLatches(ELWLatch::Bridge, true);
	}
	else if (!bBridgeDown)
	{
		bBridgeDown = true;
		ArmLatches(ELWLatch::Bridge, false);
	}
	HeatLeft = 0.f;

	AutoMove(Marks[int32(Next)], Yaws[int32(Next)], 0.f);
	StartLesson(Next);
	Sfx2D(ELWSfx::Tick, 0.6f, 1.2f);
}

void ALWGameMode::FinishRehearsal()
{
	Phase = ELWPhase::Done;
	if (MinuteHand && HourHand)
	{
		MinuteHand->SetRelativeRotation(FRotator::ZeroRotator);
		HourHand->SetRelativeRotation(FRotator::ZeroRotator);
	}
	Sfx2D(ELWSfx::Chime, 1.f);
	Sfx2D(ELWSfx::Win, 0.9f);
	SetState(ELWState::Won);
}

FString ALWGameMode::GetLessonTitle() const
{
	return LWLoc::Str(*FString::Printf(TEXT("lesson%d_title"), GetLessonNumber()));
}

FString ALWGameMode::GetLessonText() const
{
	return LWLoc::Str(*FString::Printf(TEXT("lesson%d_text"), GetLessonNumber()));
}
