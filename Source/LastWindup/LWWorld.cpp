#include "LWGameMode.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "LWProps.h"
#include "LWSnowman.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace LW;

UMaterialInterface* ALWGameMode::GetMat(const FLinearColor& Color, ELWMat Mat, float GlowOverride, bool bGrain)
{
	auto Quant = [](float Value) { return uint64(FMath::Clamp(FMath::RoundToInt(Value * 1023.f), 0, 1023)); };
	const uint64 GlowKey = uint64(FMath::Clamp(FMath::RoundToInt(GlowOverride * 20.f) + 21, 0, 255));
	const uint64 Key = Quant(Color.R) | (Quant(Color.G) << 10) | (Quant(Color.B) << 20) | (uint64(Mat) << 30) | (GlowKey << 34) | (uint64(bGrain ? 1 : 0) << 42);
	if (const TObjectPtr<UMaterialInstanceDynamic>* Found = Materials.Find(Key))
	{
		return Found->Get();
	}

	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(StageMaterial ? StageMaterial.Get() : FallbackMaterial.Get(), this);
	if (!Material)
	{
		return FallbackMaterial;
	}

	float Rough = 0.6f, Metal = 0.f, Glow = 0.f, Grain = 0.f;
	switch (Mat)
	{
	case ELWMat::Wood:  Rough = 0.46f; Grain = 0.55f; break;
	case ELWMat::Brass: Rough = 0.36f; Metal = 0.45f; Grain = 0.50f; break;
	case ELWMat::Snow:  Rough = 0.96f; Grain = 0.25f; break;
	case ELWMat::Raw:   Rough = 0.88f; Grain = 0.95f; break;
	case ELWMat::Cloth: Rough = 0.98f; Grain = 0.40f; break;
	case ELWMat::Glow:  Rough = 0.50f; Glow = 5.f; break;
	}
	if (GlowOverride >= 0.f)
	{
		Glow = GlowOverride;
	}
	Material->SetVectorParameterValue(TEXT("Color"), Color);
	Material->SetScalarParameterValue(TEXT("Rough"), Rough);
	Material->SetScalarParameterValue(TEXT("Metal"), Metal);
	Material->SetScalarParameterValue(TEXT("Glow"), Glow);
	Material->SetScalarParameterValue(TEXT("Grain"), bGrain ? Grain : 0.f);
	Materials.Add(Key, Material);
	return Material;
}

UStaticMeshComponent* ALWGameMode::AddPart(AActor* Into, USceneComponent* Parent, ELWShape Shape, const FVector& Loc, const FRotator& Rot,
	const FVector& SizeCm, const FLinearColor& Color, ELWMat Mat, bool bCollide, bool bStatic, bool bShadow)
{
	if (!Into)
	{
		return nullptr;
	}
	UStaticMesh* Mesh = CubeMesh;
	switch (Shape)
	{
	case ELWShape::Cylinder: Mesh = CylinderMesh; break;
	case ELWShape::Sphere: Mesh = SphereMesh; break;
	case ELWShape::Cone: Mesh = ConeMesh; break;
	default: break;
	}

	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Into);
	Part->SetMobility(bStatic ? EComponentMobility::Static : EComponentMobility::Movable);
	Part->SetStaticMesh(Mesh);
	Part->SetMaterial(0, GetMat(Color, Mat, -1.f, bStatic || bGrainOnMovers));
	if (bCollide)
	{
		Part->SetCollisionProfileName(TEXT("BlockAll"));
	}
	else
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	Part->SetCastShadow(bShadow);
	Part->SetupAttachment(Parent ? Parent : Into->GetRootComponent());
	Part->SetRelativeLocationAndRotation(Loc, Rot);
	Part->SetRelativeScale3D(SizeCm / 100.f);
	Part->RegisterComponent();
	return Part;
}

USceneComponent* ALWGameMode::AddPivot(AActor* Into, USceneComponent* Parent, const FVector& Loc, const FRotator& Rot)
{
	if (!Into)
	{
		return nullptr;
	}
	USceneComponent* Pivot = NewObject<USceneComponent>(Into);
	Pivot->SetMobility(EComponentMobility::Movable);
	Pivot->SetupAttachment(Parent ? Parent : Into->GetRootComponent());
	Pivot->SetRelativeLocationAndRotation(Loc, Rot);
	Pivot->RegisterComponent();
	return Pivot;
}

void ALWGameMode::Box(float X0, float X1, float Y0, float Y1, float Z0, float Z1, const FLinearColor& Color, ELWMat Mat, bool bCollide)
{
	const FVector Center((X0 + X1) * 50.f, (Y0 + Y1) * 50.f, (Z0 + Z1) * 50.f);
	const FVector Size(FMath::Abs(X1 - X0) * 100.f, FMath::Abs(Y1 - Y0) * 100.f, FMath::Abs(Z1 - Z0) * 100.f);
	AddPart(Level, nullptr, ELWShape::Cube, Center, NoRot, Size, Color, Mat, bCollide, true);
}

void ALWGameMode::Boards(float X0, float X1, int32 FirstRow, int32 LastRow)
{
	for (int32 Row = FirstRow; Row <= LastRow; ++Row)
	{
		Box(X0, X1, float(Row), float(Row + 1), -0.5f, 0.f, (Row & 1) ? LWCol::BoardA : LWCol::BoardB, ELWMat::Wood);
	}
}

void ALWGameMode::Trap(float X0, float X1, float Y0, float Y1)
{
	const float Lip = 0.2f;
	Box(X0 - Lip, X1 + Lip, Y0 - Lip, Y1 + Lip, -2.5f, -2.3f, LWCol::Soot, ELWMat::Wood);
	Box(X0 - Lip, X0, Y0, Y1, -2.3f, -0.5f, LWCol::Soot, ELWMat::Wood);
	Box(X1, X1 + Lip, Y0, Y1, -2.3f, -0.5f, LWCol::Soot, ELWMat::Wood);
	Box(X0, X1, Y0 - Lip, Y0, -2.3f, -0.5f, LWCol::Soot, ELWMat::Wood);
	Box(X0, X1, Y1, Y1 + Lip, -2.3f, -0.5f, LWCol::Soot, ELWMat::Wood);
}

void ALWGameMode::Flat(float X0, float X1, float Y, float FaceSign, float Height, const FLinearColor& Paint)
{
	const float Front = Y + FaceSign * 0.05f;
	const float Back = Y - FaceSign * 0.05f;
	Box(X0, X1, FMath::Min(Y, Front), FMath::Max(Y, Front), 0.f, Height, Paint, ELWMat::Wood);
	Box(X0, X1, FMath::Min(Y, Back), FMath::Max(Y, Back), 0.f, Height, LWCol::Raw, ELWMat::Raw);

	const float Proud = Front + FaceSign * 0.006f;
	for (float X = X0 + 0.5f; X < X1 - 0.5f; X += 1.3f)
	{
		Box(X, X + 0.32f, FMath::Min(Front, Proud), FMath::Max(Front, Proud), 0.f, Height, LWCol::FirLight, ELWMat::Wood, false);
	}

	const float Batten = Back - FaceSign * 0.05f;
	const float B0 = FMath::Min(Back, Batten), B1 = FMath::Max(Back, Batten);
	for (const float Z : { 0.12f, Height * 0.5f, Height - 0.22f })
	{
		Box(X0, X1, B0, B1, Z, Z + 0.09f, LWCol::RawLight, ELWMat::Raw, false);
	}
	Box(X0 + 0.03f, X0 + 0.12f, B0, B1, 0.f, Height, LWCol::RawLight, ELWMat::Raw, false);
	Box(X1 - 0.12f, X1 - 0.03f, B0, B1, 0.f, Height, LWCol::RawLight, ELWMat::Raw, false);
}

void ALWGameMode::Stitches(float X, float Y, float FaceSign, float Height)
{
	const float Face = Y + FaceSign * 0.065f;
	int32 Index = 0;
	for (float Z = 0.35f; Z < Height - 0.2f; Z += 0.5f, ++Index)
	{
		AddPart(Level, nullptr, ELWShape::Cube, M(X, Face, Z), FRotator(Index % 2 ? 32.f : -32.f, 0.f, 0.f), FVector(34.f, 2.5f, 4.5f),
			LWCol::Ivory, ELWMat::Cloth, false, true, false);
	}
}

void ALWGameMode::Crate(float X0, float X1, float Y0, float Y1, float Height, const FLinearColor& Color)
{
	const float Band = 0.12f, Proud = 0.04f;
	Box(X0, X1, Y0, Y1, 0.f, Height, Color, ELWMat::Raw);
	for (const float Z : { 0.f, Height - Band })
	{
		Box(X0 - Proud, X1 + Proud, Y0 - Proud, Y1 + Proud, Z, Z + Band, LWCol::RawLight, ELWMat::Raw, false);
	}
}

UStaticMeshComponent* ALWGameMode::Decal(AActor* Into, USceneComponent* Parent, const TCHAR* Texture, const FVector& Loc, const FRotator& Rot,
	float Width, float Height, const FLinearColor& Tint, float Glow, bool bStatic)
{
	UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Tex/%s.%s"), Texture, Texture));
	if (!PaintMaterial || !Tex || !Into)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(PaintMaterial, this);
	Material->SetTextureParameterValue(TEXT("Tex"), Tex);
	Material->SetVectorParameterValue(TEXT("Tint"), Tint);
	Material->SetScalarParameterValue(TEXT("Glow"), Glow);
	DecalMaterials.Add(Material);

	UStaticMeshComponent* Part = AddPart(Into, Parent, ELWShape::Cube, Loc, Rot, FVector(0.6f, Width, Height), FLinearColor::White, ELWMat::Wood, false, bStatic, false);
	if (Part)
	{
		Part->SetMaterial(0, Material);
	}
	return Part;
}

ALWLatch* ALWGameMode::SpawnLatch(ELWLatch Mechanism, const FVector& Loc, const FRotator& Rot, bool bArmed)
{
	ALWLatch* Latch = GetWorld()->SpawnActor<ALWLatch>(Loc, Rot);
	if (Latch)
	{
		Latch->Mechanism = Mechanism;
		Latch->Build(this);
		Latch->SetArmed(bArmed);
		Latches.Add(Latch);
	}
	return Latch;
}

ALWProp* ALWGameMode::SpawnProp(const FVector& Loc, const FRotator& Rot)
{
	return GetWorld()->SpawnActor<ALWProp>(Loc, Rot);
}

USpotLightComponent* ALWGameMode::AddSpot(const FVector& Loc, const FRotator& Rot, const FLinearColor& Color, float Lux, float Radius, float Cone, bool bShadows, float Falloff)
{
	USpotLightComponent* Light = NewObject<USpotLightComponent>(Dressing);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Dressing->GetRootComponent());
	Light->SetRelativeLocationAndRotation(Loc, Rot);
	Light->bUseInverseSquaredFalloff = false;
	Light->LightFalloffExponent = Falloff;
	Light->SetIntensity(Lux);
	Light->SetAttenuationRadius(Radius);
	Light->SetOuterConeAngle(Cone);
	Light->SetInnerConeAngle(Cone * 0.55f);
	Light->SetLightColor(Color);
	Light->SetCastShadows(bShadows && ShadowBudget-- > 0);
	Light->RegisterComponent();
	return Light;
}

void ALWGameMode::AddPoint(const FVector& Loc, const FLinearColor& Color, float Lux, float Radius, float Falloff)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(Dressing);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Dressing->GetRootComponent());
	Light->SetRelativeLocation(Loc);
	Light->bUseInverseSquaredFalloff = false;
	Light->LightFalloffExponent = Falloff;
	Light->SetIntensity(Lux);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
}

void ALWGameMode::AddFill(const FRotator& Rot, float Lux, const FLinearColor& Color)
{
	UDirectionalLightComponent* Light = NewObject<UDirectionalLightComponent>(Dressing);
	Light->ForwardShadingPriority = FillPriority--;
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Dressing->GetRootComponent());
	Light->SetRelativeRotation(Rot);
	Light->SetIntensity(Lux);
	Light->SetLightColor(Color);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
}

void ALWGameMode::AddPatch(const FVector& Loc, float Radius, float Amount, bool bGrows, bool bBuilds, bool bUpper)
{
	FLWPatch Patch;
	Patch.Loc = Loc;
	Patch.Radius = Radius;
	Patch.Amount = Amount;
	Patch.bGrows = bGrows;
	Patch.bBuilds = bBuilds;
	Patch.bUpper = bUpper;
	Patch.Disc = AddPart(Dressing, nullptr, ELWShape::Cylinder, Loc + FVector(0.f, 0.f, 3.f), NoRot, FVector(Radius * 2.f, Radius * 2.f, 6.f), LWCol::Snow, ELWMat::Snow, false, false, false);
	Patch.Mound = AddPart(Dressing, nullptr, ELWShape::Sphere, Loc, NoRot, FVector(Radius, Radius, 50.f), LWCol::Snow, ELWMat::Snow, false, false, false);
	Patches.Add(Patch);
}

void ALWGameMode::AddFootLamp(const FVector& Loc, const FRotator& Rot)
{
	if (!FootLampMaterial)
	{
		FootLampMaterial = UMaterialInstanceDynamic::Create(StageMaterial ? StageMaterial.Get() : FallbackMaterial.Get(), this);
		FootLampMaterial->SetVectorParameterValue(TEXT("Color"), LWCol::Lamp);
		FootLampMaterial->SetScalarParameterValue(TEXT("Glow"), 3.f);
	}
	AddPart(Level, nullptr, ELWShape::Cube, Loc, Rot, FVector(26.f, 64.f, 44.f), LWCol::Brass, ELWMat::Brass, false, true);
	const FVector Glass = Loc + Rot.RotateVector(FVector(14.5f, 0.f, 0.f));
	if (UStaticMeshComponent* Lamp = AddPart(Level, nullptr, ELWShape::Cube, Glass, Rot, FVector(4.f, 50.f, 30.f), LWCol::Lamp, ELWMat::Glow, false, true, false))
	{
		Lamp->SetMaterial(0, FootLampMaterial);
	}
}

void ALWGameMode::AddBulb(AActor* Into, const FVector& Loc, float Size)
{
	AddPart(Into, nullptr, ELWShape::Sphere, Loc, NoRot, FVector(Size), LWCol::Lamp, ELWMat::Glow, false, Into == Level, false);
}

void ALWGameMode::AddGear(const FVector& Loc, float Diameter)
{
	USceneComponent* Pivot = AddPivot(ClockWorks, nullptr, Loc);
	AddPart(ClockWorks, Pivot, ELWShape::Cylinder, FVector::ZeroVector, AlongX, FVector(Diameter, Diameter, 7.f), LWCol::Brass, ELWMat::Brass, false, false, false);
	for (int32 Spoke = 0; Spoke < 3; ++Spoke)
	{
		AddPart(ClockWorks, Pivot, ELWShape::Cube, FVector(1.f, 0.f, 0.f), FRotator(0.f, 0.f, Spoke * 60.f), FVector(9.f, Diameter * 1.13f, 9.f), LWCol::Soot, ELWMat::Wood, false, false, false);
	}
	Gears.Add(Pivot);
}

void ALWGameMode::BuildDrawbridge(const FVector& Hinge)
{
	Bridge = SpawnProp(Hinge, FRotator(86.f, 0.f, 0.f));
	TGuardValue<bool> Grain(bGrainOnMovers, true);
	for (int32 Plank = -2; Plank <= 2; ++Plank)
	{
		AddPart(Bridge, nullptr, ELWShape::Cube, FVector(170.f, Plank * 82.f, -6.f), NoRot, FVector(340.f, 66.f, 12.f), (Plank & 1) ? LWCol::Raw : LWCol::RawLight, ELWMat::Raw, true);
	}
	AddPart(Bridge, nullptr, ELWShape::Cube, FVector(45.f, 0.f, -16.f), NoRot, FVector(10.f, 400.f, 8.f), LWCol::Raw, ELWMat::Raw, false);
	AddPart(Bridge, nullptr, ELWShape::Cube, FVector(295.f, 0.f, -16.f), NoRot, FVector(10.f, 400.f, 8.f), LWCol::Raw, ELWMat::Raw, false);
	AddPart(Bridge, nullptr, ELWShape::Cylinder, FVector(0.f, 0.f, -6.f), AlongY, FVector(14.f, 14.f, 410.f), LWCol::Brass, ELWMat::Brass, false);
}

void ALWGameMode::BuildClockFace(const FVector& Centre)
{
	AddPart(Level, nullptr, ELWShape::Cylinder, Centre + FVector(5.f, 0.f, 0.f), AlongX, FVector(262.f, 262.f, 8.f), LWCol::Brass, ELWMat::Brass, false, true);
	Decal(Level, nullptr, TEXT("T_Clock"), Centre, NoRot, 236.f, 236.f);

	ClockWorks = SpawnProp(Centre);
	HourHand = AddPivot(ClockWorks, nullptr, FVector(-5.f, 0.f, 0.f), FRotator(0.f, 0.f, -3.f));
	AddPart(ClockWorks, HourHand, ELWShape::Cube, FVector(0.f, 0.f, 27.f), NoRot, FVector(2.5f, 11.f, 64.f), LWCol::Fir, ELWMat::Wood, false, false, false);
	MinuteHand = AddPivot(ClockWorks, nullptr, FVector(-8.f, 0.f, 0.f), FRotator(0.f, 0.f, -30.f));
	AddPart(ClockWorks, MinuteHand, ELWShape::Cube, FVector(0.f, 0.f, 42.f), NoRot, FVector(2.5f, 7.f, 98.f), LWCol::Carmine, ELWMat::Wood, false, false, false);
	AddPart(ClockWorks, nullptr, ELWShape::Cylinder, FVector(-10.f, 0.f, 0.f), AlongX, FVector(18.f, 18.f, 8.f), LWCol::Brass, ELWMat::Brass, false, false, false);
}

void ALWGameMode::BuildWorld()
{
	HeroStart = M(-10.6f, 0.f, 0.92f);
	HeroLook = FRotator(11.f, -8.f, 0.f);
	StageArea = FBox2D(FVector2D(0.f, -1000.f), FVector2D(1700.f, 1000.f));

	BuildFloor();
	BuildHall();
	BuildSeats();
	BuildProscenium();
	BuildStage();
	BuildCorridor();
	BuildBackstage();
	BuildPocketAndBridge();
	BuildLoft();
	BuildLights();
	BuildPatches();
	BuildPathNodes();

	SpawnSnowman(ELWKind::Drummer, M(5.f, -14.f, 0.f), 180.f, false, false, true);
}

void ALWGameMode::BuildFloor()
{
	Boards(-14.f, 32.f, -20, -17);
	Boards(-14.f, 9.3f, -16, -13);
	Boards(12.7f, 32.f, -16, -13);
	Boards(-14.f, 32.f, -12, 19);
	Trap(9.3f, 12.7f, -16.f, -12.f);

	Box(-8.3f, 30.3f, -18.3f, -18.f, 0.f, 10.f, LWCol::Wall, ELWMat::Wood);
	Box(0.2f, 30.3f, 18.f, 18.3f, 0.f, 10.f, LWCol::Wall, ELWMat::Wood);
	Box(30.f, 30.3f, -18.f, 18.f, 0.f, 14.f, LWCol::Wall, ELWMat::Wood);
	Box(-8.3f, -8.f, -18.f, -10.3f, 0.f, 10.f, LWCol::Wall, ELWMat::Wood);
	Box(0.2f, 0.5f, 10.3f, 18.f, 0.f, 10.f, LWCol::Wall, ELWMat::Wood);
}

void ALWGameMode::BuildHall()
{
	const FLinearColor Velvet = LWCol::CarmineDark;

	Box(-12.3f, -12.f, -10.3f, 10.3f, 0.f, 7.f, Velvet, ELWMat::Cloth);
	Box(-12.f, -4.f, -10.3f, -10.f, 0.f, 7.f, Velvet, ELWMat::Cloth);
	Box(-1.f, -0.5f, -10.3f, -10.f, 0.f, 7.f, Velvet, ELWMat::Cloth);
	Box(-4.f, -1.f, -10.3f, -10.f, 3.2f, 7.f, Velvet, ELWMat::Cloth);
	Box(-12.f, -0.5f, 10.f, 10.3f, 0.f, 7.f, Velvet, ELWMat::Cloth);

	Box(-4.14f, -4.f, -10.34f, -9.95f, 0.f, 3.34f, LWCol::Brass, ELWMat::Brass, false);
	Box(-1.f, -0.86f, -10.34f, -9.95f, 0.f, 3.34f, LWCol::Brass, ELWMat::Brass, false);
	Box(-4.14f, -0.86f, -10.34f, -9.95f, 3.2f, 3.34f, LWCol::Brass, ELWMat::Brass, false);

	Box(-12.f, -4.14f, -10.f, -9.96f, 1.1f, 1.2f, LWCol::Ivory, ELWMat::Wood, false);
	Box(-0.86f, -0.5f, -10.f, -9.96f, 1.1f, 1.2f, LWCol::Ivory, ELWMat::Wood, false);
	Box(-12.f, -0.5f, 9.96f, 10.f, 1.1f, 1.2f, LWCol::Ivory, ELWMat::Wood, false);
	Box(-12.f, -11.96f, -10.f, 10.f, 1.1f, 1.2f, LWCol::Ivory, ELWMat::Wood, false);

	Box(-11.9f, -1.3f, -1.f, 1.f, 0.f, 0.012f, LWCol::Carmine, ELWMat::Cloth, false);
	Box(-3.6f, -1.4f, -9.9f, -1.f, 0.f, 0.012f, LWCol::Carmine, ELWMat::Cloth, false);
	for (const float Y : { -1.f, 0.94f })
	{
		Box(-11.9f, -1.3f, Y, Y + 0.06f, 0.f, 0.016f, LWCol::Brass, ELWMat::Brass, false);
	}

	auto Sconce = [this](float X, float Y, const FVector& Out)
	{
		const FVector Base = M(X, Y, 2.7f);
		AddPart(Level, nullptr, ELWShape::Cube, Base + Out * 3.f, NoRot, FVector(12.f, 12.f, 34.f), LWCol::Brass, ELWMat::Brass, false, true, false);
		AddPart(Level, nullptr, ELWShape::Sphere, Base + Out * 12.f - FVector(0.f, 0.f, 6.f), NoRot, FVector(11.f), LWCol::Brass, ELWMat::Brass, false, true, false);
		AddPart(Level, nullptr, ELWShape::Cylinder, Base + Out * 18.f, NoRot, FVector(17.f, 17.f, 6.f), LWCol::Brass, ELWMat::Brass, false, true, false);
		AddBulb(Level, Base + Out * 18.f + FVector(0.f, 0.f, 11.f), 15.f);
	};
	for (const float X : { -10.8f, -8.f, -5.2f })
	{
		Sconce(X, -10.f, FVector(0.f, 1.f, 0.f));
	}
	for (const float X : { -10.8f, -8.f, -5.2f, -2.4f })
	{
		Sconce(X, 10.f, FVector(0.f, -1.f, 0.f));
	}
	Sconce(-12.f, -6.f, FVector(1.f, 0.f, 0.f));
	Sconce(-12.f, 6.f, FVector(1.f, 0.f, 0.f));

	const FVector Hub = M(-6.2f, 0.f, 6.4f);
	AddPart(Level, nullptr, ELWShape::Cylinder, Hub, NoRot, FVector(230.f, 230.f, 7.f), LWCol::Brass, ELWMat::Brass, false, true, false);
	AddPart(Level, nullptr, ELWShape::Cylinder, Hub + FVector(0.f, 0.f, 46.f), NoRot, FVector(120.f, 120.f, 6.f), LWCol::Brass, ELWMat::Brass, false, true, false);
	AddPart(Level, nullptr, ELWShape::Sphere, Hub - FVector(0.f, 0.f, 12.f), NoRot, FVector(26.f), LWCol::Brass, ELWMat::Brass, false, true, false);
	AddPart(Level, nullptr, ELWShape::Cylinder, Hub + FVector(0.f, 0.f, 330.f), NoRot, FVector(4.f, 4.f, 600.f), LWCol::Soot, ELWMat::Wood, false, true, false);
	for (int32 Lamp = 0; Lamp < 10; ++Lamp)
	{
		const float Angle = Lamp * 2.f * PI / 10.f;
		AddBulb(Level, Hub + FVector(FMath::Cos(Angle) * 108.f, FMath::Sin(Angle) * 108.f, 12.f), 13.f);
		if (Lamp & 1)
		{
			AddBulb(Level, Hub + FVector(FMath::Cos(Angle) * 55.f, FMath::Sin(Angle) * 55.f, 57.f), 11.f);
		}
	}
}

void ALWGameMode::BuildSeats()
{
	const float SeatWidth = 0.76f;
	const int32 SeatsInRow = 10;
	for (const float X : { -9.2f, -7.4f, -5.6f })
	{
		for (const float Y0 : { -8.9f, 1.3f })
		{
			const float Y1 = Y0 + SeatsInRow * SeatWidth;
			Box(X, X + 0.55f, Y0, Y1, 0.f, 0.42f, LWCol::Fir, ELWMat::Wood);
			Box(X + 0.04f, X + 0.57f, Y0 + 0.02f, Y1 - 0.02f, 0.42f, 0.5f, LWCol::Carmine, ELWMat::Cloth, false);
			Box(X - 0.14f, X, Y0, Y1, 0.f, 0.34f, LWCol::Fir, ELWMat::Wood);
			for (int32 Seat = 0; Seat < SeatsInRow; ++Seat)
			{
				const float Y = Y0 + Seat * SeatWidth;
				Box(X - 0.12f, X, Y + 0.04f, Y + SeatWidth - 0.04f, 0.34f, 1.f, LWCol::Carmine, ELWMat::Cloth);
			}
			Box(X - 0.15f, X + 0.01f, Y0, Y1, 1.f, 1.04f, LWCol::Brass, ELWMat::Brass, false);
			for (const float End : { Y0 - 0.06f, Y1 })
			{
				Box(X - 0.15f, X + 0.6f, End, End + 0.06f, 0.f, 0.72f, LWCol::Fir, ELWMat::Wood, false);
			}
		}
	}
}

void ALWGameMode::BuildProscenium()
{
	Box(-0.25f, 0.25f, -10.f, 10.f, 0.f, 1.35f, LWCol::Fir, ELWMat::Wood);
	Box(-0.31f, 0.31f, -10.f, 10.f, 1.35f, 1.42f, LWCol::Brass, ELWMat::Brass, false);
	for (int32 Lamp = -4; Lamp <= 4; ++Lamp)
	{
		AddFootLamp(M(0.40f, Lamp * 2.2f, 1.02f), NoRot);
	}

	for (const float Y0 : { -11.f, 10.f })
	{
		Box(-0.5f, 0.5f, Y0, Y0 + 1.f, 0.f, 9.f, LWCol::Ivory, ELWMat::Wood);
		for (const float Z : { 0.f, 2.9f, 6.25f })
		{
			Box(-0.56f, 0.56f, Y0 - 0.06f, Y0 + 1.06f, Z, Z + 0.25f, LWCol::Carmine, ELWMat::Wood, false);
		}
	}
	Box(-0.4f, 0.4f, -11.f, 11.f, 6.5f, 9.f, LWCol::Ivory, ELWMat::Wood);
	Box(-0.48f, 0.48f, -11.f, 11.f, 6.5f, 6.68f, LWCol::Carmine, ELWMat::Wood, false);
	Box(-0.48f, 0.48f, -11.f, 11.f, 8.82f, 9.f, LWCol::Carmine, ELWMat::Wood, false);

	const float Rod = 6.44f;
	Box(-0.58f, -0.4f, -10.f, 10.f, Rod, 6.5f, LWCol::Brass, ELWMat::Brass, false);
	for (int32 Swag = 0; Swag < 20; ++Swag)
	{
		const float Y = -10.f + Swag;
		const bool bLong = (Swag & 1) == 0;
		const float Hem = Rod - (bLong ? 0.85f : 0.55f);
		Box(-0.55f, -0.43f, Y + 0.02f, Y + 0.98f, Hem, Rod, bLong ? LWCol::Carmine : LWCol::CarmineDark, ELWMat::Cloth, false);
		Box(-0.56f, -0.42f, Y + 0.02f, Y + 0.98f, Hem, Hem + 0.05f, LWCol::Brass, ELWMat::Brass, false);
		AddBulb(Level, M(-0.5f, Y + 0.5f, Hem - 0.09f), 10.f);
	}
	for (const float Side : { -1.f, 1.f })
	{
		for (int32 Fold = 0; Fold < 5; ++Fold)
		{
			AddPart(Level, nullptr, ELWShape::Cylinder, M(-0.52f, Side * (8.72f + Fold * 0.3f), 3.22f), NoRot, FVector(34.f, 34.f, 644.f),
				(Fold & 1) ? LWCol::CarmineDark : LWCol::Carmine, ELWMat::Cloth, false, true);
		}
		const float Y0 = Side < 0.f ? -10.1f : 8.5f;
		Box(-0.72f, -0.32f, Y0, Y0 + 1.6f, 2.3f, 2.44f, LWCol::Brass, ELWMat::Brass, false);
	}

	BuildClockFace(M(-0.49f, 0.f, 7.75f));
	Box(0.4f, 0.46f, -1.7f, 1.7f, 6.75f, 8.8f, LWCol::Raw, ELWMat::Raw, false);
	AddGear(FVector(105.f, -62.f, 5.f), 128.f);
	AddGear(FVector(109.f, 44.f, 38.f), 84.f);
	AddGear(FVector(109.f, 82.f, -38.f), 54.f);
	AddPart(ClockWorks, nullptr, ELWShape::Cylinder, FVector(111.f, -128.f, 62.f), AlongX, FVector(46.f, 46.f, 26.f), LWCol::Carmine, ELWMat::Wood, false, false, false);
	SpawnLatch(ELWLatch::Clock, M(0.86f, 0.06f, 7.05f), NoRot, false);
	Decal(Level, nullptr, TEXT("T_PencilKey"), M(0.405f, 2.38f, 7.7f), NoRot, 150.f, 75.f);

	Box(-0.3f, 0.3f, -11.f, 11.f, 9.f, 16.f, LWCol::Wall, ELWMat::Wood, false);
	Curtain = SpawnProp(M(1.0f, 0.f, 12.4f));
	TGuardValue<bool> Grain(bGrainOnMovers, true);
	AddPart(Curtain, nullptr, ELWShape::Cube, FVector::ZeroVector, NoRot, FVector(8.f, 2000.f, 660.f), LWCol::CarmineDark, ELWMat::Cloth, false, false, true);
	for (int32 Fold = -20; Fold <= 20; ++Fold)
	{
		AddPart(Curtain, nullptr, ELWShape::Cylinder, FVector(6.f, Fold * 49.f, 0.f), NoRot, FVector(30.f, 30.f, 660.f), LWCol::Carmine, ELWMat::Cloth, false, false, false);
	}
	AddPart(Curtain, nullptr, ELWShape::Cube, FVector(0.f, 0.f, -322.f), NoRot, FVector(40.f, 2000.f, 16.f), LWCol::Brass, ELWMat::Brass, false, false, false);
}

void ALWGameMode::BuildStage()
{
	Flat(0.5f, 6.f, -10.f, 1.f, 7.f, LWCol::Fir);
	Flat(6.f, 11.5f, -10.12f, 1.f, 7.f, LWCol::Fir);
	Flat(11.5f, 17.f, -10.f, 1.f, 7.f, LWCol::Fir);
	Stitches(6.f, -10.f, 1.f, 7.f);
	Stitches(11.5f, -10.f, 1.f, 7.f);

	Flat(0.5f, 6.f, 10.f, -1.f, 5.3f, LWCol::Fir);
	Flat(11.5f, 17.f, 10.f, -1.f, 7.f, LWCol::Fir);
	Stitches(11.5f, 10.f, -1.f, 7.f);
	Box(17.f, 20.3f, 10.f, 10.3f, 0.f, 8.f, LWCol::Wall, ELWMat::Wood);
	Box(20.f, 20.3f, 10.3f, 18.f, 0.f, 8.f, LWCol::Wall, ELWMat::Wood);

	Box(0.5f, 17.f, 10.16f, 10.2f, 0.f, 0.015f, LWCol::Brass, ELWMat::Brass, false);
	Box(0.5f, 17.f, -10.2f, -10.16f, 0.f, 0.015f, LWCol::Brass, ELWMat::Brass, false);

	const float PX0 = 16.92f, PX1 = 17.f, PX2 = 17.08f;
	Box(PX0, PX1, -7.5f, 7.5f, 0.f, 7.2f, LWCol::Ivory, ELWMat::Wood);
	Box(PX1, PX2, -7.5f, 7.5f, 0.f, 7.2f, LWCol::Raw, ELWMat::Raw);
	Box(PX0, PX1, -1.6f, 1.6f, 7.2f, 8.2f, LWCol::Ivory, ELWMat::Wood);
	Box(PX1, PX2, -1.6f, 1.6f, 7.2f, 8.2f, LWCol::Raw, ELWMat::Raw);
	AddPart(Level, nullptr, ELWShape::Cone, M(16.96f, 0.f, 8.95f), NoRot, FVector(9.f, 390.f, 150.f), LWCol::Carmine, ELWMat::Wood, false, true);
	for (const float Y : { -6.2f, 6.2f })
	{
		Box(PX0, PX1, Y - 1.2f, Y + 1.2f, 7.2f, 7.8f, LWCol::Ivory, ELWMat::Wood);
		Box(PX1, PX2, Y - 1.2f, Y + 1.2f, 7.2f, 7.8f, LWCol::Raw, ELWMat::Raw);
		AddPart(Level, nullptr, ELWShape::Cone, M(16.96f, Y, 8.4f), NoRot, FVector(9.f, 300.f, 120.f), LWCol::Carmine, ELWMat::Wood, false, true);
	}

	const float R0 = 16.885f;
	Box(R0, PX0, -7.5f, 7.5f, 6.9f, 7.2f, LWCol::Carmine, ELWMat::Wood, false);
	Box(R0, PX0, -7.5f, 7.5f, 3.3f, 3.48f, LWCol::Carmine, ELWMat::Wood, false);
	Box(R0, PX0, -7.5f, 7.5f, 0.f, 0.5f, LWCol::Fir, ELWMat::Wood, false);
	Box(R0 - 0.02f, PX0, -1.15f, 1.15f, 0.f, 2.6f, LWCol::Fir, ELWMat::Wood, false);
	AddPart(Level, nullptr, ELWShape::Cylinder, M(16.88f, 0.f, 2.6f), AlongX, FVector(230.f, 230.f, 5.f), LWCol::Fir, ELWMat::Wood, false, true, false);
	Box(R0 - 0.035f, PX0, -0.04f, 0.04f, 0.f, 3.6f, LWCol::Brass, ELWMat::Brass, false);
	int32 WindowIndex = 0;
	for (const float Z : { 1.25f, 4.2f })
	{
		for (const float Y : { -6.2f, -4.4f, -2.6f, 2.6f, 4.4f, 6.2f })
		{
			const bool bLit = WindowIndex == 3 || WindowIndex == 8;
			Box(R0, PX0, Y - 0.46f, Y + 0.46f, Z, Z + 1.5f, LWCol::Carmine, ELWMat::Wood, false);
			Box(R0 - 0.012f, PX0, Y - 0.33f, Y + 0.33f, Z + 0.13f, Z + 1.37f, bLit ? LWCol::Lamp : LWCol::Fir, bLit ? ELWMat::Glow : ELWMat::Wood, false);
			Box(R0 - 0.02f, PX0, Y - 0.025f, Y + 0.025f, Z + 0.13f, Z + 1.37f, LWCol::Carmine, ELWMat::Wood, false);
			++WindowIndex;
		}
	}

	AddPart(Level, nullptr, ELWShape::Cylinder, M(8.5f, 0.f, 0.02f), NoRot, FVector(580.f, 580.f, 4.f), LWCol::Brass, ELWMat::Brass, false, true, false);
	Tree = SpawnProp(M(8.5f, 0.f, 0.f));
	{
		TGuardValue<bool> Grain(bGrainOnMovers, true);
		struct FTier { float Width, Height, Z0; };
		const FTier Tiers[] = { { 520.f, 190.f, 50.f }, { 380.f, 170.f, 240.f }, { 240.f, 150.f, 410.f } };
		for (const FTier& Tier : Tiers)
		{
			const float Z = Tier.Z0 + Tier.Height * 0.5f;
			AddPart(Tree, nullptr, ELWShape::Cube, FVector(-3.f, 0.f, Z), NoRot, FVector(6.f, Tier.Width, Tier.Height), LWCol::FirLight, ELWMat::Wood, true);
			AddPart(Tree, nullptr, ELWShape::Cube, FVector(3.f, 0.f, Z), NoRot, FVector(6.f, Tier.Width, Tier.Height), LWCol::Raw, ELWMat::Raw, false);
			AddPart(Tree, nullptr, ELWShape::Cube, FVector(-7.f, 0.f, Tier.Z0 + Tier.Height - 7.f), NoRot, FVector(2.f, Tier.Width * 0.92f, 14.f), LWCol::Ivory, ELWMat::Wood, false, false, false);
			AddPart(Tree, nullptr, ELWShape::Cube, FVector(8.f, 0.f, Tier.Z0 + 10.f), NoRot, FVector(5.f, Tier.Width, 9.f), LWCol::RawLight, ELWMat::Raw, false, false, false);
			for (int32 Side = -1; Side <= 1; ++Side)
			{
				AddPart(Tree, nullptr, ELWShape::Sphere, FVector(-8.f, Side * Tier.Width * 0.3f, Tier.Z0 + Tier.Height * (Side == 0 ? 0.35f : 0.55f)), NoRot,
					FVector(4.f, 30.f, 30.f), Side == 0 ? LWCol::Brass : LWCol::Carmine, Side == 0 ? ELWMat::Brass : ELWMat::Wood, false, false, false);
			}
			for (int32 Bulb = -2; Bulb <= 2; ++Bulb)
			{
				AddBulb(Tree, FVector(-9.f, Bulb * Tier.Width * 0.19f, Tier.Z0 + Tier.Height * ((Bulb & 1) ? 0.78f : 0.12f)), 8.f);
			}
		}
		AddPart(Tree, nullptr, ELWShape::Cube, FVector(0.f, 0.f, 25.f), NoRot, FVector(12.f, 70.f, 50.f), LWCol::Raw, ELWMat::Raw, true);
		AddPart(Tree, nullptr, ELWShape::Cube, FVector(0.f, 0.f, 5.f), NoRot, FVector(150.f, 540.f, 10.f), LWCol::Raw, ELWMat::Raw, false);
		AddPart(Tree, nullptr, ELWShape::Cube, FVector(72.f, 0.f, 150.f), FRotator(-64.f, 0.f, 0.f), FVector(330.f, 9.f, 9.f), LWCol::RawLight, ELWMat::Raw, false, false, false);
		AddPart(Tree, nullptr, ELWShape::Cube, FVector(0.f, 0.f, 575.f), NoRot, FVector(8.f, 8.f, 40.f), LWCol::Brass, ELWMat::Brass, false, false, false);
	}
	if (ALWLatch* TreeLatch = SpawnLatch(ELWLatch::Tree, M(8.5f, 0.f, 6.25f), NoRot, true))
	{
		TreeLatch->AttachToActor(Tree, FAttachmentTransformRules::KeepWorldTransform);
	}

	Box(0.7f, 0.8f, -0.05f, 0.05f, 0.f, 1.6f, LWCol::Brass, ELWMat::Brass, false);
	SpawnLatch(ELWLatch::Footlights, M(0.75f, 0.f, 1.95f), NoRot, true);
}

void ALWGameMode::BuildCorridor()
{
	Box(9.f, 9.3f, -18.f, -16.f, 0.f, 5.f, LWCol::Fir, ELWMat::Wood);
	Box(9.f, 9.3f, -12.f, -10.05f, 0.f, 5.f, LWCol::Fir, ELWMat::Wood);
	Box(9.f, 9.3f, -16.f, -12.f, 3.6f, 5.f, LWCol::Fir, ELWMat::Wood);
	Box(8.94f, 9.f, -16.12f, -16.f, 0.f, 3.72f, LWCol::Brass, ELWMat::Brass, false);
	Box(8.94f, 9.f, -12.f, -11.88f, 0.f, 3.72f, LWCol::Brass, ELWMat::Brass, false);
	Box(8.94f, 9.f, -16.12f, -11.88f, 3.6f, 3.72f, LWCol::Brass, ELWMat::Brass, false);
	SpawnLatch(ELWLatch::Bridge, M(8.86f, -11.f, 2.3f), NoRot, true);
	BuildDrawbridge(M(9.3f, -14.f, 0.f));

	Rollers = SpawnProp(M(11.f, -14.f, -1.05f));
	for (int32 Roller = -1; Roller <= 1; ++Roller)
	{
		USceneComponent* Pivot = AddPivot(Rollers, nullptr, FVector(Roller * 112.f, 0.f, 0.f));
		AddPart(Rollers, Pivot, ELWShape::Cylinder, FVector::ZeroVector, AlongY, FVector(96.f, 96.f, 380.f), LWCol::FirLight, ELWMat::Wood, false, false, false);
		for (int32 Crest = 0; Crest < 6; ++Crest)
		{
			const float Angle = Crest * 60.f * PI / 180.f;
			AddPart(Rollers, Pivot, ELWShape::Cube, FVector(FMath::Cos(Angle) * 48.f, -160.f + Crest * 64.f, FMath::Sin(Angle) * 48.f), FRotator(-Crest * 60.f, 0.f, 0.f),
				FVector(7.f, 70.f, 16.f), LWCol::Ivory, ELWMat::Wood, false, false, false);
		}
		RollerPivots.Add(Pivot);
	}

	for (int32 Spare = 0; Spare < 3; ++Spare)
	{
		const bool bPainted = Spare == 1;
		AddPart(Level, nullptr, ELWShape::Cube, M(-5.5f + Spare * 3.4f, -17.35f, 1.75f), FRotator(0.f, 0.f, 13.f), FVector(240.f, 6.f, 350.f),
			bPainted ? LWCol::Carmine : LWCol::Raw, bPainted ? ELWMat::Wood : ELWMat::Raw, false, true);
	}
	Decal(Level, nullptr, TEXT("T_Tour"), M(5.6f, -17.99f, 2.1f), FacingY, 120.f, 160.f);
}

void ALWGameMode::BuildBackstage()
{
	const float B0 = 17.08f, B1 = 17.14f;
	for (const float Z : { 0.15f, 3.55f, 6.95f })
	{
		Box(B0, B1, -7.5f, 7.5f, Z, Z + 0.1f, LWCol::RawLight, ELWMat::Raw, false);
	}
	for (float Y = -7.45f; Y <= 7.5f; Y += 2.48f)
	{
		Box(B0, B1, Y - 0.05f, Y + 0.05f, 0.f, 7.2f, LWCol::RawLight, ELWMat::Raw, false);
	}
	for (const float Y : { -5.f, 0.f, 5.f })
	{
		AddPart(Level, nullptr, ELWShape::Cube, M(18.6f, Y, 2.5f), FRotator(-59.f, 0.f, 0.f), FVector(583.f, 12.f, 12.f), LWCol::RawLight, ELWMat::Raw, true, true);
		AddPart(Level, nullptr, ELWShape::Sphere, M(20.15f, Y, 0.16f), NoRot, FVector(78.f, 56.f, 36.f), LWCol::SnowShade, ELWMat::Cloth, false, true);
	}
	Decal(Level, nullptr, TEXT("T_PencilPalace"), M(17.15f, -2.3f, 1.75f), NoRot, 150.f, 75.f);

	UStaticMeshComponent* Moon = AddPart(Level, nullptr, ELWShape::Cylinder, M(17.66f, 3.6f, 7.6f), AlongX, FVector(215.f, 215.f, 5.f), LWCol::Ivory, ELWMat::Wood, false, true, false);
	if (Moon)
	{
		Moon->SetMaterial(0, GetMat(LWCol::Ivory, ELWMat::Wood, 1.1f, true));
	}
	AddPart(Level, nullptr, ELWShape::Cylinder, M(17.72f, 3.6f, 7.6f), AlongX, FVector(215.f, 215.f, 5.f), LWCol::Raw, ELWMat::Raw, false, true);
	Box(17.76f, 17.86f, 3.55f, 3.65f, 0.f, 8.4f, LWCol::RawLight, ELWMat::Raw, false);
	Box(17.76f, 17.84f, 2.7f, 4.5f, 7.9f, 7.98f, LWCol::RawLight, ELWMat::Raw, false);
	AddPart(Level, nullptr, ELWShape::Cube, M(18.5f, 3.6f, 2.2f), FRotator(-71.f, 0.f, 0.f), FVector(465.f, 9.f, 9.f), LWCol::RawLight, ELWMat::Raw, false, true);
	Decal(Level, nullptr, TEXT("T_PencilMoon"), M(17.755f, 3.3f, 7.25f), NoRot, 150.f, 75.f);

	Decal(Level, nullptr, TEXT("T_Sky"), M(29.97f, 0.f, 7.f), NoRot, 3600.f, 1400.f, FLinearColor::White, 0.6f);

	Crate(23.2f, 24.8f, -15.7f, -14.1f, 1.6f, LWCol::Raw);
	Crate(23.5f, 24.5f, -13.8f, -12.8f, 1.f, LWCol::RawLight);
	Crate(25.2f, 26.4f, -15.4f, -14.2f, 1.2f, LWCol::Raw);
	Decal(Level, nullptr, TEXT("T_Stamp"), M(23.19f, -14.9f, 0.82f), NoRot, 130.f, 65.f);

	Box(23.96f, 24.04f, -3.04f, -2.96f, 0.f, 2.5f, LWCol::Soot, ELWMat::Wood, false);
	AddPart(Level, nullptr, ELWShape::Cylinder, M(24.f, -3.f, 0.03f), NoRot, FVector(60.f, 60.f, 6.f), LWCol::Soot, ELWMat::Wood, false, true);
	AddBulb(Level, M(24.f, -3.f, 2.6f), 22.f);
}

void ALWGameMode::BuildPocketAndBridge()
{
	Gate = SpawnProp(M(8.75f, 10.2f, 0.f));
	{
		TGuardValue<bool> Grain(bGrainOnMovers, true);
		AddPart(Gate, nullptr, ELWShape::Cube, FVector(0.f, -2.5f, 350.f), NoRot, FVector(550.f, 5.f, 700.f), LWCol::Fir, ELWMat::Wood, true);
		AddPart(Gate, nullptr, ELWShape::Cube, FVector(0.f, 2.5f, 350.f), NoRot, FVector(550.f, 5.f, 700.f), LWCol::Raw, ELWMat::Raw, true);
		AddPart(Gate, nullptr, ELWShape::Cube, FVector(0.f, -5.5f, 150.f), NoRot, FVector(170.f, 1.f, 300.f), LWCol::Ivory, ELWMat::Wood, false, false, false);
		AddPart(Gate, nullptr, ELWShape::Cylinder, FVector(0.f, -5.5f, 300.f), AlongY, FVector(170.f, 170.f, 1.f), LWCol::Ivory, ELWMat::Wood, false, false, false);
		AddPart(Gate, nullptr, ELWShape::Cube, FVector(0.f, -6.2f, 150.f), NoRot, FVector(140.f, 1.f, 285.f), LWCol::Carmine, ELWMat::Wood, false, false, false);
		AddPart(Gate, nullptr, ELWShape::Sphere, FVector(50.f, -7.5f, 140.f), NoRot, FVector(12.f), LWCol::Brass, ELWMat::Brass, false, false, false);
		AddPart(Gate, nullptr, ELWShape::Cube, FVector(0.f, 0.f, 7.f), NoRot, FVector(560.f, 34.f, 14.f), LWCol::Brass, ELWMat::Brass, false);
		for (const float Z : { 12.f, 350.f, 680.f })
		{
			AddPart(Gate, nullptr, ELWShape::Cube, FVector(0.f, 7.f, Z), NoRot, FVector(550.f, 5.f, 9.f), LWCol::RawLight, ELWMat::Raw, false, false, false);
		}
	}

	const float Run = 11.f, RiseH = 5.6f;
	const float Length = FMath::Sqrt(Run * Run + RiseH * RiseH);
	const float Angle = FMath::RadiansToDegrees(FMath::Atan2(RiseH, Run));
	const float Drop = 0.1f / FMath::Cos(FMath::DegreesToRadians(Angle));
	AddPart(Level, nullptr, ELWShape::Cube, M(10.f, 15.5f, RiseH * 0.5f - Drop), FRotator(-Angle, 0.f, 0.f), FVector(Length * 100.f, 400.f, 20.f), LWCol::Raw, ELWMat::Raw, true, true);
	for (int32 Tread = 1; Tread < 14; ++Tread)
	{
		const float T = Tread / 14.f;
		AddPart(Level, nullptr, ELWShape::Cube, M(15.5f - Run * T, 15.5f, RiseH * T + 0.02f), FRotator(-Angle, 0.f, 0.f), FVector(10.f, 400.f, 5.f), LWCol::RawLight, ELWMat::Raw, false, true, false);
	}
	Box(0.5f, 4.5f, 13.5f, 17.5f, 5.4f, 5.6f, LWCol::Raw, ELWMat::Raw);

	for (int32 Plank = 0; Plank < 4; ++Plank)
	{
		Box(1.4f + Plank * 0.55f, 1.4f + (Plank + 1) * 0.55f, -3.f, 13.5f, 5.4f, 5.6f, (Plank & 1) ? LWCol::Raw : LWCol::RawLight, ELWMat::Raw);
	}
	Box(1.1f, 1.4f, -3.f, 3.f, 5.4f, 5.6f, LWCol::Raw, ELWMat::Raw);
	Box(3.6f, 4.2f, -3.f, 3.f, 5.4f, 5.6f, LWCol::Raw, ELWMat::Raw);

	Box(3.56f, 3.6f, 3.f, 10.4f, 6.5f, 6.56f, LWCol::Brass, ELWMat::Brass);
	Box(1.4f, 1.44f, 3.f, 13.5f, 6.5f, 6.56f, LWCol::Brass, ELWMat::Brass);
	Box(4.16f, 4.2f, -3.f, 3.f, 6.5f, 6.56f, LWCol::Brass, ELWMat::Brass);
	Box(1.1f, 4.2f, -3.04f, -3.f, 6.5f, 6.56f, LWCol::Brass, ELWMat::Brass);
	Box(3.6f, 4.2f, 3.f, 3.04f, 6.5f, 6.56f, LWCol::Brass, ELWMat::Brass);
	for (const float Y : { 3.f, 5.5f, 8.f, 10.4f })
	{
		Box(3.55f, 3.61f, Y - 0.03f, Y + 0.03f, 5.6f, 6.5f, LWCol::Brass, ELWMat::Brass, false);
	}
	for (const float Y : { 3.f, 5.5f, 8.f, 10.5f, 13.4f })
	{
		Box(1.39f, 1.45f, Y - 0.03f, Y + 0.03f, 5.6f, 6.5f, LWCol::Brass, ELWMat::Brass, false);
	}
	for (const float Y : { -3.f, 0.f, 3.f })
	{
		Box(4.15f, 4.21f, Y - 0.03f, Y + 0.03f, 5.6f, 6.5f, LWCol::Brass, ELWMat::Brass, false);
	}
	for (const float Y : { -3.f, 3.f, 8.f, 13.f })
	{
		for (const float X : { 1.42f, 3.58f })
		{
			const float RopeX = (Y < 3.5f && X > 3.f) ? 4.18f : X;
			AddPart(Level, nullptr, ELWShape::Cylinder, M(RopeX, Y, 10.f), NoRot, FVector(4.f, 4.f, 800.f), LWCol::Ivory, ELWMat::Cloth, false, true, false);
		}
	}
}

void ALWGameMode::BuildLoft()
{
	for (const float Y : { -6.f, 0.f, 6.f })
	{
		Box(0.5f, 30.f, Y - 0.12f, Y + 0.12f, 13.f, 13.25f, LWCol::Soot, ELWMat::Wood, false);
	}

	const FVector2D PulleyAt[] = { FVector2D(8.5f, -6.f), FVector2D(8.5f, 6.f), FVector2D(15.f, 0.f), FVector2D(4.f, -6.f), FVector2D(4.f, 6.f) };
	for (const FVector2D& At : PulleyAt)
	{
		USceneComponent* Pivot = AddPivot(Dressing, nullptr, M(At.X, At.Y, 12.f));
		AddPart(Dressing, Pivot, ELWShape::Cylinder, FVector::ZeroVector, AlongY, FVector(190.f, 190.f, 16.f), LWCol::Brass, ELWMat::Brass, false, false, false);
		AddPart(Dressing, Pivot, ELWShape::Cylinder, FVector::ZeroVector, AlongY, FVector(150.f, 150.f, 20.f), LWCol::Fir, ELWMat::Wood, false, false, false);
		for (int32 Spoke = 0; Spoke < 2; ++Spoke)
		{
			AddPart(Dressing, Pivot, ELWShape::Cube, FVector::ZeroVector, FRotator(Spoke * 90.f, 0.f, 0.f), FVector(180.f, 22.f, 12.f), LWCol::Brass, ELWMat::Brass, false, false, false);
		}
		Pulleys.Add(Pivot);
		AddPart(Level, nullptr, ELWShape::Cylinder, M(At.X + 0.95f, At.Y, 9.6f), NoRot, FVector(3.5f, 3.5f, 480.f), LWCol::Ivory, ELWMat::Cloth, false, true, false);
		Box(At.X - 0.06f, At.X + 0.06f, At.Y - 0.3f, At.Y + 0.3f, 12.f, 13.f, LWCol::Soot, ELWMat::Wood, false);
	}

	SnowDrum = AddPivot(Dressing, nullptr, M(8.5f, 0.f, 10.5f));
	AddPart(Dressing, SnowDrum, ELWShape::Cylinder, FVector::ZeroVector, AlongY, FVector(150.f, 150.f, 430.f), LWCol::Fir, ELWMat::Wood, false, false, true);
	for (const float Y : { -190.f, 0.f, 190.f })
	{
		AddPart(Dressing, SnowDrum, ELWShape::Cylinder, FVector(0.f, Y, 0.f), AlongY, FVector(158.f, 158.f, 12.f), LWCol::Brass, ELWMat::Brass, false, false, false);
	}
	for (int32 Blade = 0; Blade < 8; ++Blade)
	{
		const float Angle = Blade * 45.f * PI / 180.f;
		AddPart(Dressing, SnowDrum, ELWShape::Cube, FVector(FMath::Cos(Angle) * 76.f, 0.f, FMath::Sin(Angle) * 76.f), FRotator(-Blade * 45.f, 0.f, 0.f),
			FVector(3.f, 400.f, 14.f), LWCol::Snow, ELWMat::Snow, false, false, false);
	}
	AddPart(Dressing, SnowDrum, ELWShape::Cube, FVector(0.f, 240.f, 30.f), NoRot, FVector(8.f, 8.f, 80.f), LWCol::Brass, ELWMat::Brass, false, false, false);

	King = SpawnProp(M(9.75f, 0.f, 10.4f));
	Decal(King, nullptr, TEXT("T_King"), FVector::ZeroVector, NoRot, 330.f, 330.f, FLinearColor::White, 0.f, false);
	AddPart(King, nullptr, ELWShape::Cube, FVector(6.f, 0.f, 0.f), NoRot, FVector(8.f, 9.f, 300.f), LWCol::Raw, ELWMat::Raw, false, false, false);
	AddPart(King, nullptr, ELWShape::Cube, FVector(6.f, 0.f, 60.f), NoRot, FVector(8.f, 220.f, 9.f), LWCol::Raw, ELWMat::Raw, false, false, false);

	for (int32 Index = 0; Index < 44; ++Index)
	{
		FlakeSeeds.Add(FVector(FMath::FRandRange(1.5f, 16.f), FMath::FRandRange(-9.f, 9.f), FMath::FRand()));
		UStaticMeshComponent* Flake = AddPart(Dressing, nullptr, ELWShape::Cube, FVector(0.f, 0.f, -1000.f), FRotator(FMath::FRandRange(0.f, 90.f), FMath::FRandRange(0.f, 90.f), 0.f),
			FVector(6.f, 6.f, 1.5f), LWCol::Snow, ELWMat::Snow, false, false, false);
		Flake->SetVisibility(false);
		Flakes.Add(Flake);
	}
}

void ALWGameMode::BuildLights()
{
	const FLinearColor Warm = LWCol::WarmLight;
	const FLinearColor Cool = LWCol::CoolLight;

	AddFill(FRotator(-60.f, 35.f, 0.f), 1.0f, Cool);
	AddFill(FRotator(-18.f, 205.f, 0.f), 0.6f, FLinearColor(0.66f, 0.62f, 0.92f));

	FootLight = AddSpot(M(0.7f, 0.f, 0.75f), FRotator(17.f, 0.f, 0.f), Warm, 6.5f, 3400.f, 72.f, true, 1.0f);
	AddSpot(M(8.5f, -9.4f, 6.6f), FRotator(-38.f, 78.f, 0.f), FLinearColor(0.9f, 0.9f, 1.f), 3.4f, 2600.f, 46.f, true);
	AddSpot(M(8.5f, 9.4f, 6.6f), FRotator(-38.f, -78.f, 0.f), FLinearColor(1.f, 0.9f, 0.8f), 2.6f, 2600.f, 46.f, false);
	AddSpot(M(-7.4f, -14.f, 4.6f), FRotator(-11.f, 0.f, 0.f), Warm, 5.5f, 3000.f, 40.f, true, 1.0f);
	PocketLight = AddSpot(M(16.5f, 15.5f, 7.5f), FRotator(-24.f, 180.f, 0.f), Warm, 0.f, 2600.f, 44.f, false);
	AddSpot(M(-6.f, 0.f, 2.f), FRotator(46.f, 0.f, 0.f), Warm, 5.0f, 2000.f, 16.f, false, 1.0f);

	AddPoint(M(-6.f, -6.5f, 4.6f), Warm, 2.6f, 1500.f);
	AddPoint(M(-6.f, 6.5f, 4.6f), Warm, 2.6f, 1500.f);
	AddPoint(M(-8.f, 0.f, 5.f), Cool, 1.2f, 1700.f);
	AddPoint(M(24.f, -3.f, 2.75f), Warm, 5.0f, 1700.f);
	AddPoint(M(22.f, 7.f, 4.f), Warm, 2.2f, 1500.f);
	AddPoint(M(8.f, 2.f, 11.6f), Cool, 2.4f, 1300.f);
	AddPoint(M(2.3f, 0.f, 8.3f), Warm, 3.0f, 600.f);
	AddPoint(M(11.f, -14.f, -0.9f), FLinearColor(0.5f, 0.9f, 0.75f), 1.5f, 420.f);
	AddPoint(M(21.6f, -14.6f, 1.9f), Warm, 1.8f, 520.f);
}

void ALWGameMode::BuildPatches()
{
	AddPatch(M(4.5f, -5.5f, 0.f), 240.f, 0.f, true, true, false);
	AddPatch(M(4.5f, 5.5f, 0.f), 240.f, 0.f, true, true, false);
	AddPatch(M(13.f, -5.f, 0.f), 240.f, 0.f, true, true, false);
	AddPatch(M(13.f, 5.f, 0.f), 240.f, 0.f, true, true, false);
	AddPatch(M(-1.5f, -14.f, 0.f), 270.f, 0.75f, false, false, false);
	AddPatch(M(2.5f, 9.2f, 5.6f), 105.f, 0.f, false, true, true);
}

void ALWGameMode::BuildPathNodes()
{
	const FVector2D Points[] = {
		FVector2D(3.f, -7.f), FVector2D(3.f, 0.f), FVector2D(3.f, 7.f),
		FVector2D(8.5f, -6.5f), FVector2D(8.5f, 6.5f), FVector2D(5.5f, 0.f), FVector2D(11.5f, 0.f),
		FVector2D(14.5f, -7.f), FVector2D(14.5f, 0.f), FVector2D(14.5f, 7.f),
		FVector2D(17.f, -8.75f), FVector2D(17.f, 8.75f),
		FVector2D(21.5f, -9.f), FVector2D(21.5f, 9.f), FVector2D(24.f, 2.f),
		FVector2D(19.f, -14.f), FVector2D(15.f, -14.f)
	};
	for (const FVector2D& Point : Points)
	{
		Nodes.Add(FVector(Point.X * 100.f, Point.Y * 100.f, 80.f));
	}
	bLinksDirty = true;
}

void ALWGameMode::BuildDoll()
{
	if (Doll)
	{
		return;
	}
	Doll = SpawnProp(M(4.4f, -1.6f, 0.f), FRotator(0.f, 180.f, 0.f));
	if (!Doll)
	{
		return;
	}
	TGuardValue<bool> Grain(bGrainOnMovers, true);
	auto Part = [this](USceneComponent* Parent, ELWShape Shape, const FVector& Loc, const FVector& Size, const FLinearColor& Color, ELWMat Mat)
	{
		AddPart(Doll, Parent, Shape, Loc, NoRot, Size, Color, Mat, false, false, true);
	};
	for (const float Side : { -1.f, 1.f })
	{
		Part(nullptr, ELWShape::Cube, FVector(0.f, Side * 11.f, 52.f), FVector(16.f, 16.f, 68.f), LWCol::Ivory, ELWMat::Wood);
		Part(nullptr, ELWShape::Cube, FVector(3.f, Side * 11.f, 11.f), FVector(24.f, 18.f, 22.f), LWCol::Soot, ELWMat::Wood);
	}
	DollWaist = AddPivot(Doll, nullptr, FVector(0.f, 0.f, 86.f));
	Part(DollWaist, ELWShape::Cube, FVector(0.f, 0.f, 30.f), FVector(30.f, 44.f, 60.f), LWCol::Carmine, ELWMat::Wood);
	Part(DollWaist, ELWShape::Cube, FVector(0.f, 0.f, 3.f), FVector(32.f, 46.f, 7.f), LWCol::Soot, ELWMat::Wood);
	Part(DollWaist, ELWShape::Cube, FVector(15.5f, 0.f, 32.f), FVector(1.5f, 9.f, 50.f), LWCol::Ivory, ELWMat::Wood);
	for (int32 Button = 0; Button < 3; ++Button)
	{
		Part(DollWaist, ELWShape::Sphere, FVector(16.5f, 0.f, 16.f + Button * 16.f), FVector(5.5f), LWCol::Brass, ELWMat::Brass);
	}
	for (const float Side : { -1.f, 1.f })
	{
		Part(DollWaist, ELWShape::Cube, FVector(0.f, Side * 29.f, 32.f), FVector(13.f, 13.f, 50.f), LWCol::Carmine, ELWMat::Wood);
		Part(DollWaist, ELWShape::Cube, FVector(0.f, Side * 29.f, 2.f), FVector(12.f, 12.f, 12.f), LWCol::Ivory, ELWMat::Wood);
		Part(DollWaist, ELWShape::Cube, FVector(0.f, Side * 29.f, 61.f), FVector(16.f, 18.f, 5.f), LWCol::Brass, ELWMat::Brass);
	}
	Part(DollWaist, ELWShape::Cube, FVector(0.f, 0.f, 78.f), FVector(30.f, 30.f, 34.f), LWCol::Ivory, ELWMat::Wood);
	Part(DollWaist, ELWShape::Cube, FVector(13.f, 0.f, 66.f), FVector(10.f, 22.f, 9.f), LWCol::Ivory, ELWMat::Wood);
	Part(DollWaist, ELWShape::Cube, FVector(16.f, 0.f, 73.f), FVector(3.f, 24.f, 4.f), LWCol::Soot, ELWMat::Wood);
	for (const float Side : { -1.f, 1.f })
	{
		Part(DollWaist, ELWShape::Cube, FVector(15.5f, Side * 7.f, 83.f), FVector(2.f, 5.f, 6.f), LWCol::Soot, ELWMat::Wood);
	}
	Part(DollWaist, ELWShape::Cylinder, FVector(0.f, 0.f, 97.f), FVector(34.f, 34.f, 5.f), LWCol::Brass, ELWMat::Brass);
	Part(DollWaist, ELWShape::Cylinder, FVector(0.f, 0.f, 112.f), FVector(31.f, 31.f, 26.f), LWCol::Fir, ELWMat::Wood);
	Part(DollWaist, ELWShape::Sphere, FVector(0.f, 0.f, 129.f), FVector(10.f), LWCol::Carmine, ELWMat::Wood);
}
