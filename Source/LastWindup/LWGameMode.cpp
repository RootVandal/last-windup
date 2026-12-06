#include "LWGameMode.h"

#include "Components/AudioComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "LWHud.h"
#include "LWLoc.h"
#include "LWPlayer.h"
#include "LWProps.h"
#include "LWSettings.h"
#include "LWSnowman.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

using namespace LW;

namespace
{
	bool GSkipMenu = false;
	bool GRehearsal = false;

	FString BestFile()
	{
		return FPaths::ProjectSavedDir() / TEXT("best.txt");
	}

	bool HasSwitch(const TCHAR* Name)
	{
		return FParse::Param(FCommandLine::Get(), Name);
	}

	void SetConsoleValue(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByCode);
		}
	}

	void CaptureMouse(APlayerController* PC, bool bCapture)
	{
		if (!PC)
		{
			return;
		}
		if (bCapture)
		{
			PC->SetInputMode(FInputModeGameOnly());
		}
		else
		{
			FInputModeGameAndUI Mode;
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			Mode.SetHideCursorDuringCapture(false);
			PC->SetInputMode(Mode);
		}
		PC->bShowMouseCursor = !bCapture;
	}
}

ALWGameMode::ALWGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	DefaultPawnClass = ALWPlayer::StaticClass();
	HUDClass = nullptr;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	CubeMesh = CubeFinder.Object;
	SphereMesh = SphereFinder.Object;
	CylinderMesh = CylinderFinder.Object;
	ConeMesh = ConeFinder.Object;
	FallbackMaterial = MaterialFinder.Object;
}

void ALWGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (HasSwitch(TEXT("LWShots")))
	{
		AutoMode = ELWAuto::Shots;
	}
	else if (HasSwitch(TEXT("LWBench")))
	{
		AutoMode = ELWAuto::Bench;
	}
	else if (HasSwitch(TEXT("LWRestart")))
	{
		AutoMode = ELWAuto::Restart;
	}
	else if (HasSwitch(TEXT("LWRehearsal")))
	{
		AutoMode = ELWAuto::Rehearsal;
	}
	else if (HasSwitch(TEXT("LWTour")))
	{
		AutoMode = ELWAuto::Tour;
	}
	bRehearsal = GRehearsal || AutoMode == ELWAuto::Rehearsal;

	StageMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_Stage.M_Stage"));
	PaintMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Mat/M_Paint.M_Paint"));
	GearIcon = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Tex/T_Gear.T_Gear"));
	LWSettings::Load();

	FString BestText;
	if (FFileHelper::LoadFileToString(BestText, *BestFile()))
	{
		Best = FCString::Atoi(*BestText);
	}

	SetupGraphics();

	Level = GetWorld()->SpawnActor<ALWStaticProp>(FVector::ZeroVector, NoRot);
	Dressing = SpawnProp(FVector::ZeroVector);
	if (bRehearsal)
	{
		BuildRehearsal();
	}
	else
	{
		BuildWorld();
	}
	Checkpoint = HeroStart;
	PlaceHero();
	LoadSounds();

	if (GEngine && GEngine->GameViewport)
	{
		TSharedRef<SLWHud> Hud = SNew(SLWHud).Game(TWeakObjectPtr<ALWGameMode>(this));
		HudWidget = Hud;
		GEngine->GameViewport->AddViewportWidgetContent(Hud, 10);
	}

	if (GSkipMenu || AutoMode == ELWAuto::Bench || AutoMode == ELWAuto::Rehearsal)
	{
		StartGame();
	}
	else
	{
		SetState(ELWState::Menu);
	}
}

void ALWGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
	}
	HudWidget.Reset();
	Super::EndPlay(EndPlayReason);
}

void ALWGameMode::SetupGraphics()
{
	const bool bWeakAdapter = GRHIDeviceIsIntegrated || GRHIAdapterName.Contains(TEXT("Intel"));
	bLowSpec = HasSwitch(TEXT("LWLow")) || (!HasSwitch(TEXT("LWHigh")) && bWeakAdapter);
	ShadowBudget = bLowSpec ? 1 : 99;
	ScreenPct = bLowSpec ? 66.f : 100.f;

	if (!GEngine || GIsEditor)
	{
		return;
	}
	if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
	{
		Settings->SetOverallScalabilityLevel(bLowSpec ? 1 : 2);
		Settings->SetGlobalIlluminationQuality(0);
		Settings->SetReflectionQuality(0);
		Settings->SetPostProcessingQuality(bLowSpec ? 0 : 1);
		if (bLowSpec)
		{
			Settings->SetShadowQuality(1);
			Settings->SetVisualEffectQuality(0);
			Settings->SetAntiAliasingQuality(0);
		}
		Settings->SetVSyncEnabled(!IsAuto());
		if (!IsAuto())
		{
			Settings->SetFullscreenMode(EWindowMode::WindowedFullscreen);
			Settings->SetScreenResolution(Settings->GetDesktopResolution());
		}
		Settings->ApplySettings(false);
	}
	SetScreenPercentage(ScreenPct);
	SetConsoleValue(TEXT("r.AntiAliasingMethod"), bLowSpec ? 1.f : 2.f);
}

void ALWGameMode::SetScreenPercentage(float Percent)
{
	ScreenPct = FMath::Clamp(Percent, 50.f, 100.f);
	SetConsoleValue(TEXT("r.ScreenPercentage"), ScreenPct);
}

void ALWGameMode::LoadSounds()
{
	static const TCHAR* Names[] = { TEXT("Shot"), TEXT("Hit"), TEXT("Kill"), TEXT("Throw"), TEXT("Drum"), TEXT("Creak"), TEXT("Charge"), TEXT("Latch"),
		TEXT("Mech"), TEXT("Thud"), TEXT("Hurt"), TEXT("Melt"), TEXT("Build"), TEXT("Tick"), TEXT("Chime"), TEXT("Win"), TEXT("Lose"), TEXT("Curtain"),
		TEXT("Chip"), TEXT("Slide") };
	static_assert(UE_ARRAY_COUNT(Names) == int32(ELWSfx::Count), "one file per ELWSfx value");
	for (const TCHAR* Name : Names)
	{
		Sounds.Add(LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/S_%s.S_%s"), Name, Name)));
	}

	auto StartTrack = [this](const TCHAR* Path, float Volume) -> UAudioComponent*
	{
		USoundBase* Track = LoadObject<USoundBase>(nullptr, Path);
		if (!Track)
		{
			return nullptr;
		}
		UAudioComponent* Player = NewObject<UAudioComponent>(this);
		Player->bIsUISound = true;
		Player->bAllowSpatialization = false;
		Player->SetSound(Track);
		Player->SetVolumeMultiplier(Volume);
		Player->RegisterComponent();
		Player->Play();
		return Player;
	};
	MusicCalm = StartTrack(TEXT("/Game/Audio/M_Calm.M_Calm"), 0.45f);
	MusicFight = StartTrack(TEXT("/Game/Audio/M_Fight.M_Fight"), 0.01f);
}

void ALWGameMode::PlaceHero()
{
	if (bHeroPlaced)
	{
		return;
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	Hero = PC ? Cast<ALWPlayer>(PC->GetPawn()) : nullptr;
	if (!Hero)
	{
		return;
	}
	Hero->SetActorLocation(HeroStart, false, nullptr, ETeleportType::TeleportPhysics);
	Hero->SetRichPicture(!bLowSpec);
	PC->SetControlRotation(HeroLook);
	bHeroPlaced = true;
}

void ALWGameMode::SetState(ELWState NewState)
{
	State = NewState;
	CaptureMouse(GetWorld()->GetFirstPlayerController(), State == ELWState::Playing || State == ELWState::Bow);
}

void ALWGameMode::StartGame()
{
	bSettingsOpen = false;
	PlaceHero();
	PlayTime = 0.f;
	Phase = ELWPhase::Corridor;
	SetState(ELWState::Playing);
	if (bRehearsal)
	{
		StartLesson(ELWLesson::Walk);
	}
	else
	{
		SetObjective(TEXT("obj_clock"));
	}
}

void ALWGameMode::Reload(bool bSkipMenu, bool bAsRehearsal)
{
	GSkipMenu = bSkipMenu;
	GRehearsal = bAsRehearsal;
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Entry")));
}

void ALWGameMode::Restart(bool bToMenu)
{
	Reload(!bToMenu, bRehearsal && !bToMenu);
}

void ALWGameMode::OpenRehearsal()
{
	Reload(true, true);
}

void ALWGameMode::OpenStage()
{
	Reload(true, false);
}

void ALWGameMode::TogglePause()
{
	if (State != ELWState::Playing)
	{
		return;
	}
	bPausedByMenu = !bPausedByMenu;
	UGameplayStatics::SetGamePaused(this, bPausedByMenu);
	CaptureMouse(GetWorld()->GetFirstPlayerController(), !bPausedByMenu);
	if (!bPausedByMenu)
	{
		LWSettings::Save();
	}
}

void ALWGameMode::ToggleSettings()
{
	if (State != ELWState::Menu)
	{
		return;
	}
	bSettingsOpen = !bSettingsOpen;
	if (!bSettingsOpen)
	{
		LWSettings::Save();
	}
}

void ALWGameMode::PreviewSound()
{
	LWSettings::Save();
	USoundBase* Sample = Sounds.IsValidIndex(int32(ELWSfx::Latch)) ? Sounds[int32(ELWSfx::Latch)] : nullptr;
	if (UAudioComponent* Preview = UGameplayStatics::CreateSound2D(this, Sample, FMath::Max(0.001f, LWSettings::GetSound())))
	{
		Preview->bIsUISound = true;
		Preview->Play();
	}
}

void ALWGameMode::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
}

void ALWGameMode::SetObjective(const TCHAR* Key)
{
	ObjectiveKey = Key;
	ObjectiveTime = PlayTime;
}

void ALWGameMode::PlayerDied(const TCHAR* CauseKey)
{
	if (State != ELWState::Playing)
	{
		return;
	}
	LoseCause = CauseKey;
	SetState(ELWState::Lost);
	Sfx2D(ELWSfx::Lose, 0.9f);
	if (Hero)
	{
		Hero->GetCharacterMovement()->StopMovementImmediately();
	}
}

void ALWGameMode::Win()
{
	if (State != ELWState::Playing)
	{
		return;
	}
	Phase = ELWPhase::Done;
	bSnowing = false;
	BowT = 0.f;

	BuildDoll();
	if (Hero)
	{
		Hero->LeaveForTheStalls();
		Hero->SetActorLocation(M(-8.5f, 0.f, 3.56f), false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetControlRotation(FRotator::ZeroRotator);
	}

	CrumbleAll();
	bKingFalling = true;

	Score = FMath::Max(0, 6000 - FMath::RoundToInt(PlayTime * 12.f) - FMath::RoundToInt(DamageTaken * 10.f) + Kills * 150 + GetAccuracy() * 10);
	if (Score > Best)
	{
		Best = Score;
		FFileHelper::SaveStringToFile(FString::FromInt(Best), *BestFile());
	}

	AddSpot(M(-9.5f, -1.f, 7.5f), FRotator(-24.4f, -2.5f, 0.f), FLinearColor(1.f, 0.86f, 0.66f), 1.6f, 2800.f, 15.f, false, 1.0f);

	Sfx2D(ELWSfx::Chime, 1.f);
	Sfx2D(ELWSfx::Win, 0.9f);
	SetState(ELWState::Bow);
}

void ALWGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	PlaceHero();
	TickInput();
	if (IsAuto())
	{
		TickAutomation(DeltaSeconds);
	}
	if (bPausedByMenu)
	{
		TickMusic(DeltaSeconds);
		return;
	}

	HurtFlash = FMath::Max(0.f, HurtFlash - DeltaSeconds * 1.8f);
	HitMarker = FMath::Max(0.f, HitMarker - DeltaSeconds * 5.f);

	if (State == ELWState::Playing)
	{
		PlayTime += DeltaSeconds;
		if (bRehearsal)
		{
			TickRehearsal(DeltaSeconds);
		}
		else
		{
			TickDirector(DeltaSeconds);
		}
		TickGovernor(DeltaSeconds);
	}
	else if (State == ELWState::Bow)
	{
		TickBow(DeltaSeconds);
	}

	TickMechanisms(DeltaSeconds);
	TickSnow(DeltaSeconds);
	TickChips(DeltaSeconds);
	TickMusic(DeltaSeconds);
}

void ALWGameMode::TickGovernor(float Dt)
{
	if (GIsEditor || PlayTime < 3.f)
	{
		return;
	}
	GovernorTime += Dt;
	++GovernorFrames;
	if (GovernorTime < 1.5f)
	{
		return;
	}
	if (GovernorFrames / GovernorTime < 31.f && ScreenPct > 50.f)
	{
		SetScreenPercentage(ScreenPct - 8.f);
	}
	GovernorTime = 0.f;
	GovernorFrames = 0;
}

void ALWGameMode::TickInput()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}
	auto Tapped = [this, PC](const FKey& Key)
	{
		const bool bDown = PC->IsInputKeyDown(Key);
		const bool bWasDown = HeldKeys.Contains(Key);
		if (bDown)
		{
			HeldKeys.Add(Key);
		}
		else
		{
			HeldKeys.Remove(Key);
		}
		return bDown && !bWasDown && PC->WasInputKeyJustPressed(Key);
	};
	const bool bEnter = Tapped(EKeys::Enter);
	const bool bSpace = Tapped(EKeys::SpaceBar);
	const bool bConfirm = bEnter || bSpace;
	const bool bEscape = Tapped(EKeys::Escape);
	const bool bAgain = Tapped(EKeys::R);
	const bool bPauseKey = Tapped(EKeys::P);
	const bool bNext = Tapped(EKeys::Right);
	const bool bBack = Tapped(EKeys::Left);
	const bool bGodKey = Tapped(EKeys::G);

	switch (State)
	{
	case ELWState::Menu:
		if (bEscape || (bSettingsOpen && bConfirm))
		{
			ToggleSettings();
		}
		else if (bConfirm)
		{
			StartGame();
		}
		break;
	case ELWState::Playing:
		if (bEscape || bPauseKey)
		{
			TogglePause();
		}
		else if (bPausedByMenu && bAgain)
		{
			Restart(false);
		}
		else if (!bPausedByMenu && bNext)
		{
			bRehearsal ? SkipLesson(1) : TourStep(1);
		}
		else if (!bPausedByMenu && bBack)
		{
			bRehearsal ? SkipLesson(-1) : TourStep(-1);
		}
		else if (bGodKey)
		{
			LWSettings::bInvincible = !LWSettings::bInvincible;
			Sfx2D(ELWSfx::Tick, 0.8f, LWSettings::bInvincible ? 1.3f : 0.8f);
		}
		break;
	case ELWState::Won:
	case ELWState::Lost:
		if (bEscape)
		{
			Restart(true);
		}
		else if (bRehearsal && bConfirm)
		{
			OpenStage();
		}
		else if (bConfirm || bAgain)
		{
			Restart(false);
		}
		break;
	default:
		break;
	}
}

int32 ALWGameMode::AliveCount(bool bUpperOnly) const
{
	int32 Count = 0;
	for (const ALWSnowman* Snowman : Snowmen)
	{
		if (Snowman && Snowman->IsAlive() && (!bUpperOnly || Snowman->IsUpper()))
		{
			++Count;
		}
	}
	return Count;
}

void ALWGameMode::StartArena()
{
	if (Phase != ELWPhase::Corridor)
	{
		return;
	}
	Phase = ELWPhase::Arena;
	bSnowing = true;
	SetObjective(TEXT("obj_stage"));
	SpawnSnowman(ELWKind::Drummer, M(12.f, -3.f, 0.f), 180.f, true);
	SpawnSnowman(ELWKind::Drummer, M(11.f, 4.5f, 0.f), 180.f, true);
	BuildQueue = { ELWKind::Drummer, ELWKind::Usher, ELWKind::Drummer, ELWKind::Drummer, ELWKind::Usher };
	for (FLWPatch& Patch : Patches)
	{
		if (Patch.bGrows)
		{
			Patch.Amount = FMath::Max(Patch.Amount, 0.35f);
		}
	}
}

void ALWGameMode::StartFinale()
{
	if (Phase == ELWPhase::Finale || Phase == ELWPhase::Done)
	{
		return;
	}
	Phase = ELWPhase::Finale;
	bSnowing = true;
	Winds = 0;
	WindLeft = 0.f;
	FinaleSpawnTimer = 3.f;
	SetObjective(TEXT("obj_wind"));
	ArmLatches(ELWLatch::Clock, true);
	Sfx2D(ELWSfx::Latch, 0.7f);
}

void ALWGameMode::TourStep(int32 Dir)
{
	struct FStop
	{
		FVector Loc;
		float Yaw;
		float Pitch;
		int32 Act;
	};
	static const FStop Stops[] = {
		{ M(-3.f, -14.f, 0.92f), 0.f, 2.f, 0 },
		{ M(3.6f, -14.6f, 0.92f), -60.f, 6.f, 0 },
		{ M(20.4f, -12.6f, 0.92f), -38.f, 6.f, 1 },
		{ M(3.2f, -3.f, 0.92f), 12.f, 4.f, 2 },
		{ M(2.7f, 2.4f, 6.52f), 180.f, 5.f, 3 },
		{ M(2.9f, 1.2f, 6.52f), 209.2f, -2.7f, 3 },
	};
	if (!Hero)
	{
		return;
	}
	TourStop = FMath::Clamp(TourStop + Dir, 0, int32(UE_ARRAY_COUNT(Stops)) - 1);
	const FStop& Stop = Stops[TourStop];

	if (Stop.Act >= 1)
	{
		bBridgeDown = true;
	}
	if (Stop.Act >= 2)
	{
		StartArena();
	}
	if (Stop.Act >= 3 && Phase != ELWPhase::Finale)
	{
		CrumbleAll();
		BuildQueue.Reset();
		bGateOpen = true;
		if (PocketLight)
		{
			PocketLight->SetIntensity(6.5f);
		}
		StartFinale();
	}
	AutoMove(Stop.Loc, Stop.Yaw, Stop.Pitch);
	Checkpoint = Stop.Loc;
	Sfx2D(ELWSfx::Tick, 0.6f, 1.2f);
}

bool ALWGameMode::TickWinding(float Dt)
{
	if (WindLeft <= 0.f)
	{
		return false;
	}
	WindLeft -= Dt;
	TickTimer -= Dt;
	if (TickTimer <= 0.f)
	{
		TickTimer = 0.22f;
		Sfx(ELWSfx::Tick, LatchLocation(ELWLatch::Clock), 0.8f, 1.f + 0.12f * Winds);
	}
	if (WindLeft > 0.f)
	{
		return false;
	}
	++Winds;
	return true;
}

void ALWGameMode::TickDirector(float Dt)
{
	if (!Hero)
	{
		return;
	}
	const FVector At = Hero->GetActorLocation();
	HintKey.Reset();

	switch (Phase)
	{
	case ELWPhase::Corridor:
	{
		if (!bBridgeDown && At.Y < -1000.f && At.X > 100.f)
		{
			BridgeHintTimer += Dt;
			if (BridgeHintTimer > 10.f)
			{
				HintKey = TEXT("hint_latch");
			}
		}
		const bool bPastBridge = At.Y < -1000.f && At.X > 1330.f;
		const bool bOnStage = At.X > 60.f && FMath::Abs(At.Y) < 980.f;
		if (bPastBridge || bOnStage || At.X > 1700.f)
		{
			StartArena();
		}
		break;
	}
	case ELWPhase::Arena:
		if (BuildQueue.Num() == 0 && AliveCount() == 0)
		{
			Phase = ELWPhase::ToBridge;
			bSnowing = false;
			bGateOpen = true;
			if (Gate)
			{
				Sfx(ELWSfx::Mech, Gate->GetActorLocation() + FVector(0.f, 0.f, 200.f), 1.f);
			}
			if (PocketLight)
			{
				PocketLight->SetIntensity(6.5f);
			}
			SetObjective(TEXT("obj_bridge"));
		}
		break;
	case ELWPhase::ToBridge:
		if (At.Z > 560.f && At.Y < 420.f && At.X < 480.f)
		{
			StartFinale();
		}
		break;
	case ELWPhase::Finale:
	{
		if (TickWinding(Dt))
		{
			if (Winds >= 3)
			{
				Win();
				return;
			}
			ArmLatches(ELWLatch::Clock, true);
			Sfx(ELWSfx::Latch, LatchLocation(ELWLatch::Clock), 0.9f);
			if (Winds == 1)
			{
				for (FLWPatch& Patch : Patches)
				{
					if (Patch.bUpper)
					{
						Patch.Amount = 1.f;
						SpawnSnowman(ELWKind::Drummer, Patch.Loc, -90.f, true, true);
					}
				}
			}
		}
		else if (WindLeft <= 0.f && Winds == 0 && PlayTime - ObjectiveTime > 9.f)
		{
			HintKey = TEXT("hint_latch");
		}

		FinaleSpawnTimer -= Dt;
		if (FinaleSpawnTimer <= 0.f && AliveCount() - AliveCount(true) < 3)
		{
			FinaleSpawnTimer = 4.5f;
			for (FLWPatch& Patch : Patches)
			{
				if (Patch.bBuilds && !Patch.bUpper && Patch.Amount >= 0.6f)
				{
					SpawnSnowman(ELWKind::Drummer, Patch.Loc, 180.f, true);
					Patch.Amount = 0.15f;
					break;
				}
			}
		}
		break;
	}
	default:
		break;
	}

	if (Phase == ELWPhase::Arena && BuildQueue.Num() > 0 && AliveCount() < 4)
	{
		for (FLWPatch& Patch : Patches)
		{
			if (Patch.bBuilds && !Patch.bUpper && Patch.Amount >= 1.f && FVector::Dist2D(Patch.Loc, At) > 420.f)
			{
				SpawnSnowman(BuildQueue[0], Patch.Loc, 180.f, true);
				BuildQueue.RemoveAt(0);
				Patch.Amount = 0.2f;
				break;
			}
		}
	}

	if (At.Z < -600.f)
	{
		Hero->SetActorLocation(Checkpoint, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void ALWGameMode::TickBow(float Dt)
{
	BowT += Dt;
	const float Dolly = FMath::SmoothStep(1.0f, 2.3f, BowT);
	if (Hero)
	{
		Hero->SetActorLocation(FMath::Lerp(M(-8.5f, 0.f, 3.56f), M(-1.6f, -1.6f, 1.86f), Dolly), false, nullptr, ETeleportType::TeleportPhysics);
		Hero->SetStallsFov(FMath::Lerp(100.f, 55.f, Dolly));
	}
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetControlRotation(FRotator(FMath::Lerp(0.f, -9.f, Dolly), 0.f, 0.f));
	}
	if (DollWaist)
	{
		const float Bend = FMath::Sin(FMath::Clamp((BowT - 2.1f) / 1.9f, 0.f, 1.f) * PI);
		DollWaist->SetRelativeRotation(FRotator(-46.f * FMath::SmoothStep(0.f, 1.f, Bend), 0.f, 0.f));
	}
	if (BowT > 4.1f && !bCurtainFalling)
	{
		bCurtainFalling = true;
		Sfx2D(ELWSfx::Curtain, 1.f);
	}
	if (BowT > 6.0f)
	{
		SetState(ELWState::Won);
	}

	const float Run = FMath::SmoothStep(0.f, 1.1f, BowT);
	if (MinuteHand && HourHand)
	{
		MinuteHand->SetRelativeRotation(FRotator(0.f, 0.f, FMath::Lerp(-30.f, 0.f, Run)));
		HourHand->SetRelativeRotation(FRotator(0.f, 0.f, FMath::Lerp(-3.f, 0.f, Run)));
	}
}

float ALWGameMode::GetHeroHealth() const
{
	return Hero ? Hero->GetHealth() : 0.f;
}

FString ALWGameMode::GetObjective() const
{
	return ObjectiveKey.IsEmpty() ? FString() : LWLoc::Str(*ObjectiveKey);
}

float ALWGameMode::GetObjectiveAge() const
{
	return PlayTime - ObjectiveTime;
}

FString ALWGameMode::GetHint() const
{
	return HintKey.IsEmpty() ? FString() : LWLoc::Str(*HintKey);
}
