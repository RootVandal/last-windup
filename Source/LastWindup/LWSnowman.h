#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LWTypes.h"
#include "LWSnowman.generated.h"

class ALWGameMode;
class UCapsuleComponent;

UCLASS()
class ALWSnowman : public AActor
{
	GENERATED_BODY()

public:
	ALWSnowman();

	void Setup(ALWGameMode* InGame, ELWKind InKind, bool bRise, bool bInStationary, bool bDormant);
	virtual void Tick(float DeltaSeconds) override;

	void TakeShot(const FVector& HitPoint, const FVector& Dir);
	void Scorch();
	void Crumble();
	void Wake();
	void SetPassive(bool bInPassive) { bPassive = bInPassive; }

	ELWKind GetKind() const { return Kind; }
	bool IsAlive() const { return Mode != EMode::Dead; }
	bool IsRoused() const { return Mode != EMode::Dead && Mode != EMode::Dormant; }
	bool IsWindingUp() const { return Mode == EMode::Windup; }
	bool IsUpper() const { return bStationary; }
	float GetRadius() const { return Radius; }

private:
	enum class EMode : uint8 { Rise, Dormant, Move, Windup, Attack, Recover, Stunned, Dead };

	void BuildDrummer();
	void BuildUsher();
	void SetMode(EMode NewMode);
	void Die(const FVector& Dir);
	void Walk(const FVector& Dir, float Speed, float Dt, FHitResult* OutHit = nullptr);
	void FaceTowards(const FVector& Target, float Dt, float Rate);
	void TickDrummer(float Dt, const FVector& HeroLoc, float Dist, bool bSight);
	void TickUsher(float Dt, const FVector& HeroLoc, float Dist, bool bSight);
	void UpdatePose(float Dt);

	UPROPERTY() TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY() TObjectPtr<USceneComponent> Spin;
	UPROPERTY() TObjectPtr<USceneComponent> Fig;
	UPROPERTY() TObjectPtr<USceneComponent> HeadPivot;
	UPROPERTY() TObjectPtr<USceneComponent> ArmL;
	UPROPERTY() TObjectPtr<USceneComponent> ArmR;
	UPROPERTY() TObjectPtr<ALWGameMode> Game;

	ELWKind Kind = ELWKind::Drummer;
	EMode Mode = EMode::Rise;
	float ModeTime = 0.f;
	float Health = 2.f;
	float MaxHealth = 2.f;
	float Radius = 48.f;
	float HalfHeight = 100.f;
	bool bStationary = false;
	bool bPassive = false;

	float Cooldown = 1.5f;
	float PathTimer = 0.f;
	FVector StepTarget = FVector::ZeroVector;
	float StrafeSign = 1.f;
	float StrafeTimer = 0.f;
	FVector ChargeDir = FVector::ForwardVector;
	bool bChargeHit = false;
	float RollAngle = 0.f;
	float Punch = 0.f;
	float PoseAlpha = 0.f;
};
