#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LWTypes.h"
#include "LWProps.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class ALWProp : public AActor
{
	GENERATED_BODY()

public:
	ALWProp();

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;
};

UCLASS()
class ALWStaticProp : public ALWProp
{
	GENERATED_BODY()

public:
	ALWStaticProp();
};

UCLASS()
class ALWLatch : public AActor
{
	GENERATED_BODY()

public:
	ALWLatch();

	void Build(class ALWGameMode* Game);
	void SetArmed(bool bInArmed);
	bool IsArmed() const { return bArmed; }
	virtual void Tick(float DeltaSeconds) override;

	ELWLatch Mechanism = ELWLatch::Bridge;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<UBoxComponent> Target;

	UPROPERTY()
	TObjectPtr<USceneComponent> Handle;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> HandleParts;

	bool bArmed = true;
	float HandleAngle = 0.f;
};

UCLASS()
class ALWSnowball : public AActor
{
	GENERATED_BODY()

public:
	ALWSnowball();

	void Launch(class ALWGameMode* Game, const FVector& InVelocity);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	FVector Velocity = FVector::ZeroVector;
	float Age = 0.f;
};
