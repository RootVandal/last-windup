#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "InputCoreTypes.h"
#include "LWTypes.h"
#include "LWGameMode.generated.h"

class ALWLatch;
class ALWPlayer;
class ALWProp;
class ALWSnowball;
class ALWSnowman;
class SWidget;
class UAudioComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USoundBase;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;

enum class ELWPhase : uint8 { Corridor, Arena, ToBridge, Finale, Done };

enum class ELWLesson : uint8 { Walk, Shoot, Latch, Slide, Drummer, Usher, Footlights, Clock, Count };

enum class ELWAuto : uint8 { Off, Shots, Bench, Restart, Rehearsal, Tour };

struct FLWChip
{
	TWeakObjectPtr<UStaticMeshComponent> Mesh;
	FVector Velocity = FVector::ZeroVector;
	float Life = 0.f;
	float Size = 1.f;
};

struct FLWPatch
{
	FVector Loc = FVector::ZeroVector;
	float Radius = 240.f;
	float Amount = 0.f;
	float HotUntil = 0.f;
	bool bGrows = false;
	bool bBuilds = false;
	bool bUpper = false;
	TWeakObjectPtr<UStaticMeshComponent> Disc;
	TWeakObjectPtr<UStaticMeshComponent> Mound;
};

struct FLWRig
{
	USceneComponent* Root = nullptr;
	TMap<FName, USceneComponent*> Bones;

	USceneComponent* Bone(const TCHAR* Name) const { return Bones.FindRef(Name); }
};

UCLASS()
class ALWGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALWGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	UStaticMeshComponent* AddPart(AActor* Into, USceneComponent* Parent, ELWShape Shape, const FVector& Loc, const FRotator& Rot,
		const FVector& SizeCm, const FLinearColor& Color, ELWMat Mat, bool bCollide = false, bool bStatic = false, bool bShadow = true);
	USceneComponent* AddPivot(AActor* Into, USceneComponent* Parent, const FVector& Loc, const FRotator& Rot = FRotator::ZeroRotator);
	UMaterialInterface* GetMat(const FLinearColor& Color, ELWMat Mat, float GlowOverride = -1.f, bool bGrain = false);
	FLWRig AddChar(AActor* Into, USceneComponent* Parent, ELWChar Char, const FVector& Loc, const FRotator& Rot, float Scale,
		const TCHAR* Repaint = nullptr, const FLinearColor& RepaintTo = FLinearColor::White);

	ELWState GetState() const { return State; }
	bool IsPaused() const { return bPausedByMenu; }
	bool IsAuto() const { return AutoMode != ELWAuto::Off; }
	bool IsRehearsal() const { return bRehearsal; }
	bool IsSettingsOpen() const { return bSettingsOpen; }
	UTexture2D* GetGearIcon() const { return GearIcon; }
	void StartGame();
	void Restart(bool bToMenu);
	void OpenRehearsal();
	void OpenStage();
	void TogglePause();
	void ToggleSettings();
	void PreviewSound();
	void QuitGame();
	void PlayerDied(const TCHAR* CauseKey);

	void OnShot(const FVector& From, const FVector& Dir, const FHitResult& Hit, bool bHit);
	void OnPlayerHurt(float Damage);
	void SnowmanDied(ALWSnowman* Snowman, const FVector& Dir);
	void ThrowSnowball(ALWSnowman* From, const FVector& Start, const FVector& Target);
	bool SnowballStep(ALWSnowball* Ball, const FVector& From, const FVector& To);
	void Puff(const FVector& At, const FVector& Dir, const FLinearColor& Color, int32 Count, float Size, float Speed);

	ALWPlayer* GetHero() const { return Hero; }
	bool ClearSight(const FVector& A, const FVector& B) const;
	bool ClearWalk(const FVector& A, const FVector& B) const;
	FVector NextStep(const FVector& From, const FVector& To);
	float SnowAt(const FVector& Loc) const;
	const TArray<TObjectPtr<ALWSnowman>>& GetSnowmen() const { return Snowmen; }

	void Sfx(ELWSfx Sound, const FVector& At, float Volume = 1.f, float Pitch = 1.f);
	void Sfx2D(ELWSfx Sound, float Volume = 1.f, float Pitch = 1.f);

	float GetHeroHealth() const;
	FString GetObjective() const;
	float GetObjectiveAge() const;
	FString GetHint() const;
	float GetHurtFlash() const { return HurtFlash; }
	float GetHitMarker() const { return HitMarker; }
	int32 GetWinds() const { return Winds; }
	bool IsWinding() const { return WindLeft > 0.f; }
	bool IsFinale() const { return Phase == ELWPhase::Finale; }
	float GetPlayTime() const { return PlayTime; }
	int32 GetScore() const { return Score; }
	int32 GetBest() const { return Best; }
	int32 GetKills() const { return Kills; }
	int32 GetAccuracy() const { return Shots > 0 ? FMath::RoundToInt(100.f * Hits / Shots) : 0; }
	int32 GetDamageTaken() const { return FMath::RoundToInt(DamageTaken); }
	FString GetLoseCause() const { return LoseCause; }

	int32 GetLessonNumber() const { return int32(Lesson) + 1; }
	int32 GetLessonCount() const { return int32(ELWLesson::Count); }
	float GetLessonAge() const { return LessonTime; }
	FString GetLessonTitle() const;
	FString GetLessonText() const;

private:
	void BuildWorld();
	void BuildFloor();
	void BuildHall();
	void BuildSeats();
	void BuildProscenium();
	void BuildStage();
	void BuildCorridor();
	void BuildBackstage();
	void BuildPocketAndBridge();
	void BuildLoft();
	void BuildLights();
	void BuildPatches();
	void BuildPathNodes();
	void BuildDoll();

	void BuildRehearsal();
	void BuildRehearsalRoom();
	void BuildRehearsalProps();
	void BuildRehearsalLights();

	void Box(float X0, float X1, float Y0, float Y1, float Z0, float Z1, const FLinearColor& Color, ELWMat Mat, bool bCollide = true);
	void Boards(float X0, float X1, int32 FirstRow, int32 LastRow);
	void Trap(float X0, float X1, float Y0, float Y1);
	void Flat(float X0, float X1, float Y, float FaceSign, float Height, const FLinearColor& Paint);
	void Stitches(float X, float Y, float FaceSign, float Height);
	void Crate(float X0, float X1, float Y0, float Y1, float Height, const FLinearColor& Color);
	UStaticMeshComponent* Decal(AActor* Into, USceneComponent* Parent, const TCHAR* Texture, const FVector& Loc, const FRotator& Rot,
		float Width, float Height, const FLinearColor& Tint = FLinearColor::White, float Glow = 0.f, bool bStatic = true);
	ALWLatch* SpawnLatch(ELWLatch Mechanism, const FVector& Loc, const FRotator& Rot, bool bArmed);
	ALWProp* SpawnProp(const FVector& Loc, const FRotator& Rot = FRotator::ZeroRotator);
	USpotLightComponent* AddSpot(const FVector& Loc, const FRotator& Rot, const FLinearColor& Color, float Lux, float Radius, float Cone, bool bShadows, float Falloff = 1.5f);
	void AddPoint(const FVector& Loc, const FLinearColor& Color, float Lux, float Radius, float Falloff = 1.5f);
	void AddFill(const FRotator& Rot, float Lux, const FLinearColor& Color);
	void AddPatch(const FVector& Loc, float Radius, float Amount, bool bGrows, bool bBuilds, bool bUpper);
	void AddFootLamp(const FVector& Loc, const FRotator& Rot);
	void AddBulb(AActor* Into, const FVector& Loc, float Size);
	void AddGear(const FVector& Loc, float Diameter);
	void BuildDrawbridge(const FVector& Hinge);
	void BuildClockFace(const FVector& Centre);
	UStaticMesh* CharMesh(const FString& Name);

	void TickInput();
	void TickDirector(float Dt);
	void TickRehearsal(float Dt);
	void TickGovernor(float Dt);
	void TickMechanisms(float Dt);
	void TickSnow(float Dt);
	void TickMusic(float Dt);
	void TickBow(float Dt);
	void TickChips(float Dt);
	bool TickWinding(float Dt);

	void TickAutomation(float Dt);
	void AutoShots(float Dt);
	void AutoBench(float Dt);
	void AutoRestart(float Dt);
	void AutoRehearsal(float Dt);
	void AutoTour(float Dt);
	void AutoMove(const FVector& Loc, float Yaw, float Pitch);
	bool AutoStepAt(float Time);
	void AutoFight(float Dt);
	bool AutoAim(const FVector& Target, float Dt);
	void AutoWalk(const FVector& Target);
	void Shot(const TCHAR* Name);

	void SetupGraphics();
	void SetScreenPercentage(float Percent);
	void LoadSounds();
	void PlaceHero();
	void Reload(bool bSkipMenu, bool bAsRehearsal);
	void SetState(ELWState NewState);
	void SetObjective(const TCHAR* Key);
	void StartArena();
	void StartFinale();
	void StartLesson(ELWLesson NewLesson);
	void FinishRehearsal();
	void SkipLesson(int32 Dir);
	void TourStep(int32 Dir);
	void OnLatch(ALWLatch* Latch);
	void ArmLatches(ELWLatch Mechanism, bool bArmed);
	FVector LatchLocation(ELWLatch Mechanism) const;
	ALWSnowman* SpawnSnowman(ELWKind Kind, const FVector& FloorLoc, float Yaw, bool bRise, bool bStationary = false, bool bDormant = false);
	void SpawnDebris(ELWKind Kind, const FVector& Loc, const FVector& Dir);
	void CrumbleAll();
	void MeltStage();
	void Win();
	void RebuildLinks();
	int32 AliveCount(bool bUpperOnly = false) const;

	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> ConeMesh;
	UPROPERTY() TMap<FName, TObjectPtr<UStaticMesh>> CharMeshes;
	UPROPERTY() TObjectPtr<UMaterialInterface> StageMaterial;
	UPROPERTY() TObjectPtr<UMaterialInterface> PaintMaterial;
	UPROPERTY() TObjectPtr<UMaterialInterface> FallbackMaterial;
	UPROPERTY() TMap<uint64, TObjectPtr<UMaterialInstanceDynamic>> Materials;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> DecalMaterials;
	UPROPERTY() TObjectPtr<UTexture2D> GearIcon;
	UPROPERTY() TArray<TObjectPtr<USoundBase>> Sounds;
	UPROPERTY() TObjectPtr<UAudioComponent> MusicCalm;
	UPROPERTY() TObjectPtr<UAudioComponent> MusicFight;

	UPROPERTY() TObjectPtr<ALWProp> Level;
	UPROPERTY() TObjectPtr<ALWProp> Dressing;
	UPROPERTY() TObjectPtr<ALWPlayer> Hero;
	UPROPERTY() TObjectPtr<ALWProp> Bridge;
	UPROPERTY() TObjectPtr<ALWProp> Tree;
	UPROPERTY() TObjectPtr<ALWProp> Gate;
	UPROPERTY() TObjectPtr<ALWProp> Curtain;
	UPROPERTY() TObjectPtr<ALWProp> King;
	UPROPERTY() TObjectPtr<ALWProp> Doll;
	UPROPERTY() TObjectPtr<USceneComponent> DollWaist;
	UPROPERTY() TObjectPtr<ALWProp> Rollers;
	UPROPERTY() TObjectPtr<ALWProp> ClockWorks;
	UPROPERTY() TObjectPtr<USceneComponent> MinuteHand;
	UPROPERTY() TObjectPtr<USceneComponent> HourHand;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Gears;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Pulleys;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> RollerPivots;
	UPROPERTY() TObjectPtr<USceneComponent> SnowDrum;
	UPROPERTY() TArray<TObjectPtr<ALWLatch>> Latches;
	UPROPERTY() TArray<TObjectPtr<ALWSnowman>> Snowmen;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flakes;
	UPROPERTY() TObjectPtr<USpotLightComponent> FootLight;
	UPROPERTY() TObjectPtr<USpotLightComponent> PocketLight;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FootLampMaterial;

	TArray<FLWPatch> Patches;
	TArray<FLWChip> Chips;
	TArray<FVector> FlakeSeeds;
	TArray<FVector> Nodes;
	TArray<uint32> Links;
	bool bLinksDirty = true;
	bool bGrainOnMovers = false;
	bool bHeroPlaced = false;
	FVector HeroStart = FVector::ZeroVector;
	FRotator HeroLook = FRotator::ZeroRotator;
	FVector Checkpoint = FVector::ZeroVector;
	FBox2D StageArea = FBox2D(ForceInit);
	int32 FillPriority = 2;

	float BridgeT = 0.f;
	bool bBridgeDown = false;
	bool bBridgeLanded = false;
	float TreeYaw = 0.f;
	float TreeTarget = 0.f;
	float TreeRearm = 0.f;
	float GateT = 0.f;
	bool bGateOpen = false;
	float CurtainT = 0.f;
	bool bCurtainFalling = false;
	bool bCurtainLanded = false;
	float KingFall = 0.f;
	bool bKingFalling = false;
	float HeatLeft = 0.f;
	float FootCooldown = 0.f;
	float ClockSpin = 0.f;
	float PulleySpin = 0.f;
	float TickTimer = 0.f;

	ELWState State = ELWState::Menu;
	ELWPhase Phase = ELWPhase::Corridor;
	TArray<ELWKind> BuildQueue;
	bool bSnowing = false;
	int32 Winds = 0;
	float WindLeft = 0.f;
	float FinaleSpawnTimer = 0.f;
	float BowT = 0.f;
	bool bPausedByMenu = false;
	bool bSettingsOpen = false;
	float BridgeHintTimer = 0.f;
	int32 TourStop = -1;
	TSet<FKey> HeldKeys;

	bool bRehearsal = false;
	ELWLesson Lesson = ELWLesson::Walk;
	float LessonTime = 0.f;
	TWeakObjectPtr<ALWSnowman> LessonTarget;

	float PlayTime = 0.f;
	int32 Shots = 0;
	int32 Hits = 0;
	int32 Kills = 0;
	float DamageTaken = 0.f;
	int32 Score = 0;
	int32 Best = 0;
	float HurtFlash = 0.f;
	float HitMarker = 0.f;
	float FightMix = 0.f;
	FString ObjectiveKey;
	float ObjectiveTime = 0.f;
	FString HintKey;
	FString LoseCause;

	bool bLowSpec = false;
	int32 ShadowBudget = 99;
	float ScreenPct = 100.f;
	float GovernorTime = 0.f;
	int32 GovernorFrames = 0;

	ELWAuto AutoMode = ELWAuto::Off;
	float AutoT = 0.f;
	float AutoFireTimer = 0.f;
	int32 AutoStep = 0;
	TArray<float> BenchFrames;
	FString AutoNotes;
	float AutoShotAt = 0.f;
	float AutoLowHealth = 100.f;

	TSharedPtr<SWidget> HudWidget;
};
