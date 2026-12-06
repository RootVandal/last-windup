#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "LWPlayer.generated.h"

class ALWGameMode;
class UCameraComponent;
class UPointLightComponent;

UCLASS()
class ALWPlayer : public ACharacter
{
	GENERATED_BODY()

public:
	ALWPlayer();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void Hurt(float Damage, const FVector& From, const TCHAR* CauseKey);
	void Knock(const FVector& Velocity);
	void Heal(float Amount);

	float GetHealth() const { return Health; }
	bool IsOnSnow() const { return bOnSnow; }
	UCameraComponent* GetEye() const { return Eye; }
	FVector GetMuzzle() const;
	void AutoFire(ALWGameMode* Game);
	void LeaveForTheStalls();
	void SetStallsFov(float Fov) { StallsFov = Fov; }
	void SetRichPicture(bool bRich);

	bool bGod = false;

private:
	void BuildViewModel(ALWGameMode* Game);
	void Fire(ALWGameMode* Game);
	void UpdateViewModel(float Dt, bool bMoving);

	UPROPERTY() TObjectPtr<UCameraComponent> Eye;
	UPROPERTY() TObjectPtr<USceneComponent> ViewRoot;
	UPROPERTY() TObjectPtr<USceneComponent> Gun;
	UPROPERTY() TObjectPtr<USceneComponent> Wrist;
	UPROPERTY() TObjectPtr<USceneComponent> Hammer;
	UPROPERTY() TObjectPtr<UPointLightComponent> MuzzleFlash;

	float Health = 100.f;
	float FireCooldown = 0.f;
	float Recoil = 0.f;
	float FlashTime = 0.f;
	float BobTime = 0.f;
	float Sway = 0.f;
	float LandDip = 0.f;
	float SlideSoundTimer = 0.f;
	float PlayingFor = 0.f;
	float StallsFov = 0.f;
	bool bOnSnow = false;
	bool bWasFalling = false;
	bool bBuilt = false;
};
