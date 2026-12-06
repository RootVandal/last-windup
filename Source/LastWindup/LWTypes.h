#pragma once

#include "CoreMinimal.h"

enum class ELWShape : uint8 { Cube, Cylinder, Sphere, Cone };

enum class ELWMat : uint8 { Wood, Brass, Snow, Raw, Cloth, Glow };

enum class ELWState : uint8 { Menu, Playing, Bow, Won, Lost };

enum class ELWKind : uint8 { Drummer, Usher };

enum class ELWChar : uint8 { Nutcracker, Snowman, King, Mouse };

enum class ELWSfx : uint8
{
	Shot, Hit, Kill, Throw, Drum, Creak, Charge, Latch, Mech, Thud, Hurt, Melt, Build, Tick, Chime, Win, Lose, Curtain, Chip, Slide,
	Count
};

enum class ELWLatch : uint8 { Bridge, Tree, Footlights, Clock };

namespace LWCol
{
	inline const FLinearColor Carmine(0.340f, 0.024f, 0.030f);
	inline const FLinearColor CarmineDark(0.150f, 0.012f, 0.016f);
	inline const FLinearColor Fir(0.012f, 0.040f, 0.026f);
	inline const FLinearColor FirLight(0.030f, 0.095f, 0.060f);
	inline const FLinearColor Ivory(0.830f, 0.745f, 0.550f);
	inline const FLinearColor Brass(0.460f, 0.300f, 0.075f);
	inline const FLinearColor Snow(0.660f, 0.730f, 0.780f);
	inline const FLinearColor SnowShade(0.400f, 0.480f, 0.560f);
	inline const FLinearColor Raw(0.400f, 0.255f, 0.125f);
	inline const FLinearColor RawLight(0.520f, 0.350f, 0.180f);
	inline const FLinearColor BoardA(0.030f, 0.026f, 0.022f);
	inline const FLinearColor BoardB(0.042f, 0.035f, 0.028f);
	inline const FLinearColor Soot(0.010f, 0.012f, 0.012f);
	inline const FLinearColor Wall(0.020f, 0.027f, 0.025f);
	inline const FLinearColor LatchRed(0.600f, 0.020f, 0.028f);
	inline const FLinearColor Lamp(1.000f, 0.780f, 0.450f);
	inline const FLinearColor WarmLight(1.000f, 0.800f, 0.520f);
	inline const FLinearColor CoolLight(0.550f, 0.680f, 0.950f);
}

namespace LW
{
	inline const FRotator NoRot = FRotator::ZeroRotator;
	inline const FRotator AlongX(-90.f, 0.f, 0.f);
	inline const FRotator AlongY(0.f, 0.f, 90.f);
	inline const FRotator FacingY(0.f, 90.f, 0.f);

	inline FVector M(float X, float Y, float Z)
	{
		return FVector(X, Y, Z) * 100.f;
	}
}
