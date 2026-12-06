#include "LWProps.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "LWGameMode.h"

ALWProp::ALWProp()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

ALWStaticProp::ALWStaticProp()
{
	Root->SetMobility(EComponentMobility::Static);
}

ALWLatch::ALWLatch()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Target = CreateDefaultSubobject<UBoxComponent>(TEXT("Target"));
	Target->SetupAttachment(Root);
	Target->SetBoxExtent(FVector(24.f, 44.f, 44.f));
	Target->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Target->SetCollisionResponseToAllChannels(ECR_Ignore);
	Target->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	Handle = CreateDefaultSubobject<USceneComponent>(TEXT("Handle"));
	Handle->SetupAttachment(Root);
}

void ALWLatch::Build(ALWGameMode* Game)
{
	if (!Game)
	{
		return;
	}

	Game->AddPart(this, Root, ELWShape::Cube, FVector::ZeroVector, FRotator::ZeroRotator, FVector(8.f, 64.f, 64.f), LWCol::Brass, ELWMat::Brass);
	for (int32 Y = -1; Y <= 1; Y += 2)
	{
		for (int32 Z = -1; Z <= 1; Z += 2)
		{
			Game->AddPart(this, Root, ELWShape::Cylinder, FVector(0.f, Y * 25.f, Z * 25.f), FRotator(90.f, 0.f, 0.f), FVector(7.f, 7.f, 11.f),
				LWCol::Soot, ELWMat::Wood, false, false, false);
		}
	}
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		HandleParts.Add(Game->AddPart(this, Handle, ELWShape::Cube, FVector(Side * 10.f, 0.f, 12.f), FRotator::ZeroRotator, FVector(10.f, 50.f, 13.f),
			LWCol::LatchRed, ELWMat::Wood));
		HandleParts.Add(Game->AddPart(this, Handle, ELWShape::Cube, FVector(Side * 10.f, 0.f, -8.f), FRotator::ZeroRotator, FVector(10.f, 13.f, 30.f),
			LWCol::LatchRed, ELWMat::Wood));
	}
	SetArmed(bArmed);
}

void ALWLatch::SetArmed(bool bInArmed)
{
	bArmed = bInArmed;
	ALWGameMode* Game = GetWorld() ? GetWorld()->GetAuthGameMode<ALWGameMode>() : nullptr;
	if (!Game)
	{
		return;
	}
	UMaterialInterface* Material = bArmed ? Game->GetMat(LWCol::LatchRed, ELWMat::Wood, 0.35f) : Game->GetMat(LWCol::CarmineDark, ELWMat::Wood);
	for (UStaticMeshComponent* Part : HandleParts)
	{
		if (Part)
		{
			Part->SetMaterial(0, Material);
		}
	}
}

void ALWLatch::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Time = GetWorld()->GetTimeSeconds();
	const float Goal = bArmed ? 7.f * FMath::Sin(Time * 3.1f + GetActorLocation().X * 0.01f) : 90.f;
	HandleAngle = FMath::FInterpTo(HandleAngle, Goal, DeltaSeconds, bArmed ? 6.f : 14.f);
	Handle->SetRelativeRotation(FRotator(0.f, 0.f, HandleAngle));
}

ALWSnowball::ALWSnowball()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

void ALWSnowball::Launch(ALWGameMode* Game, const FVector& InVelocity)
{
	Velocity = InVelocity;
	if (Game)
	{
		Game->AddPart(this, Root, ELWShape::Sphere, FVector::ZeroVector, FRotator::ZeroRotator, FVector(30.f), LWCol::Snow, ELWMat::Snow, false, false, false);
		Game->AddPart(this, Root, ELWShape::Sphere, -InVelocity.GetSafeNormal() * 16.f, FRotator::ZeroRotator, FVector(20.f), LWCol::Fir, ELWMat::Wood, false, false, false);
	}
}

void ALWSnowball::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	const FVector From = GetActorLocation();
	Velocity.Z -= 240.f * DeltaSeconds;
	const FVector To = From + Velocity * DeltaSeconds;

	ALWGameMode* Game = GetWorld()->GetAuthGameMode<ALWGameMode>();
	if (!Game || Age > 5.f || Game->SnowballStep(this, From, To))
	{
		Destroy();
		return;
	}
	SetActorLocation(To);
}
