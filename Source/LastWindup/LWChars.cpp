#include "LWGameMode.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
	struct FPaint
	{
		const TCHAR* Name;
		FLinearColor Color;
		ELWMat Mat;
		bool bShadow;
	};

	const FPaint Paints[] = {
		{ TEXT("ToyLacquer"),  FLinearColor(0.624f, 0.034f, 0.068f), ELWMat::Wood,  true },
		{ TEXT("InkBlue"),     FLinearColor(0.010f, 0.018f, 0.056f), ELWMat::Wood,  true },
		{ TEXT("Brass"),       FLinearColor(0.930f, 0.503f, 0.095f), ELWMat::Brass, false },
		{ TEXT("PaintedWood"), FLinearColor(0.922f, 0.413f, 0.191f), ELWMat::Wood,  false },
		{ TEXT("Ivory"),       FLinearColor(1.000f, 0.880f, 0.604f), ELWMat::Wood,  true },
		{ TEXT("Coal"),        FLinearColor(0.014f, 0.017f, 0.037f), ELWMat::Wood,  false },
		{ TEXT("GlacierBlue"), FLinearColor(0.254f, 0.624f, 0.823f), ELWMat::Snow,  true },
		{ TEXT("IceWhite"),    FLinearColor(0.644f, 0.913f, 0.991f), ELWMat::Snow,  true },
		{ TEXT("SpruceMint"),  FLinearColor(0.037f, 0.515f, 0.371f), ELWMat::Cloth, false },
		{ TEXT("Carrot"),      FLinearColor(1.000f, 0.220f, 0.058f), ELWMat::Wood,  false },
		{ TEXT("RoyalViolet"), FLinearColor(0.175f, 0.065f, 0.376f), ELWMat::Cloth, true },
		{ TEXT("SlateFur"),    FLinearColor(0.205f, 0.223f, 0.332f), ELWMat::Cloth, true },
		{ TEXT("PlumFur"),     FLinearColor(0.100f, 0.082f, 0.168f), ELWMat::Cloth, true },
		{ TEXT("RoseEars"),    FLinearColor(0.799f, 0.270f, 0.386f), ELWMat::Cloth, false },
		{ TEXT("WinterCream"), FLinearColor(0.658f, 0.597f, 0.716f), ELWMat::Cloth, false },
	};

	struct FBone
	{
		ELWChar Char;
		const TCHAR* Name;
		const TCHAR* Parent;
		FVector Head;
		const TCHAR* Paints;
	};

	const FBone Bones[] = {
		{ ELWChar::Nutcracker, TEXT("Body"), nullptr,      FVector(0.f, 0.f, 91.f),     TEXT("Brass InkBlue ToyLacquer") },
		{ ELWChar::Nutcracker, TEXT("Head"), TEXT("Body"), FVector(0.f, 0.f, 189.f),    TEXT("Brass Coal InkBlue Ivory PaintedWood ToyLacquer") },
		{ ELWChar::Nutcracker, TEXT("ArmL"), TEXT("Body"), FVector(0.f, -49.f, 163.f),  TEXT("Brass InkBlue Ivory ToyLacquer") },
		{ ELWChar::Nutcracker, TEXT("ArmR"), TEXT("Body"), FVector(0.f, 49.f, 163.f),   TEXT("Brass InkBlue Ivory ToyLacquer") },
		{ ELWChar::Nutcracker, TEXT("LegL"), nullptr,      FVector(0.f, -21.6f, 91.f),  TEXT("Brass InkBlue Ivory") },
		{ ELWChar::Nutcracker, TEXT("LegR"), nullptr,      FVector(0.f, 21.6f, 91.f),   TEXT("Brass InkBlue Ivory") },

		{ ELWChar::Snowman, TEXT("Body"), nullptr,      FVector(0.f, 0.f, 70.f),    TEXT("Coal GlacierBlue IceWhite Ivory SpruceMint") },
		{ ELWChar::Snowman, TEXT("Head"), TEXT("Body"), FVector(0.f, 0.f, 161.f),   TEXT("Carrot Coal GlacierBlue IceWhite InkBlue SpruceMint") },
		{ ELWChar::Snowman, TEXT("ArmL"), TEXT("Body"), FVector(0.f, -43.f, 135.f), TEXT("PaintedWood") },
		{ ELWChar::Snowman, TEXT("ArmR"), TEXT("Body"), FVector(0.f, 43.f, 135.f),  TEXT("PaintedWood") },

		{ ELWChar::King, TEXT("Body"), nullptr,      FVector(0.f, 0.f, 78.f),     TEXT("Brass RoyalViolet ToyLacquer WinterCream") },
		{ ELWChar::King, TEXT("Head"), TEXT("Body"), FVector(0.f, 0.f, 158.f),    TEXT("Brass Coal Ivory PlumFur RoseEars ToyLacquer WinterCream") },
		{ ELWChar::King, TEXT("ArmL"), TEXT("Body"), FVector(0.f, -49.f, 138.f),  TEXT("PlumFur RoyalViolet") },
		{ ELWChar::King, TEXT("ArmR"), TEXT("Body"), FVector(0.f, 49.f, 138.f),   TEXT("PlumFur RoyalViolet") },
		{ ELWChar::King, TEXT("Tail"), TEXT("Body"), FVector(-27.f, 0.f, 55.f),   TEXT("RoseEars") },
		{ ELWChar::King, TEXT("LegL"), nullptr,      FVector(0.f, -21.6f, 78.f),  TEXT("PlumFur") },
		{ ELWChar::King, TEXT("LegR"), nullptr,      FVector(0.f, 21.6f, 78.f),   TEXT("PlumFur") },

		{ ELWChar::Mouse, TEXT("Body"), nullptr,      FVector(0.f, 0.f, 47.6f),     TEXT("SlateFur WinterCream") },
		{ ELWChar::Mouse, TEXT("Head"), TEXT("Body"), FVector(0.f, 0.f, 96.4f),     TEXT("Carrot Coal Ivory RoseEars SlateFur WinterCream") },
		{ ELWChar::Mouse, TEXT("ArmL"), TEXT("Body"), FVector(0.f, -29.9f, 84.2f),  TEXT("SlateFur") },
		{ ELWChar::Mouse, TEXT("ArmR"), TEXT("Body"), FVector(0.f, 29.9f, 84.2f),   TEXT("SlateFur") },
		{ ELWChar::Mouse, TEXT("Tail"), TEXT("Body"), FVector(-16.5f, 0.f, 33.6f),  TEXT("RoseEars") },
		{ ELWChar::Mouse, TEXT("LegL"), nullptr,      FVector(0.f, -13.2f, 47.6f),  TEXT("SlateFur") },
		{ ELWChar::Mouse, TEXT("LegR"), nullptr,      FVector(0.f, 13.2f, 47.6f),   TEXT("SlateFur") },
	};

	const TCHAR* CharNames[] = { TEXT("Nutcracker"), TEXT("Snowman"), TEXT("King"), TEXT("Mouse") };

	const FPaint* FindPaint(const FString& Name)
	{
		for (const FPaint& Paint : Paints)
		{
			if (Name == Paint.Name)
			{
				return &Paint;
			}
		}
		return nullptr;
	}
}

UStaticMesh* ALWGameMode::CharMesh(const FString& Name)
{
	const FName Key(*Name);
	if (const TObjectPtr<UStaticMesh>* Found = CharMeshes.Find(Key))
	{
		return Found->Get();
	}
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Chars/%s.%s"), *Name, *Name));
	CharMeshes.Add(Key, Mesh);
	return Mesh;
}

FLWRig ALWGameMode::AddChar(AActor* Into, USceneComponent* Parent, ELWChar Char, const FVector& Loc, const FRotator& Rot, float Scale,
	const TCHAR* Repaint, const FLinearColor& RepaintTo)
{
	FLWRig Rig;
	Rig.Root = AddPivot(Into, Parent, Loc, Rot);
	if (!Rig.Root)
	{
		return Rig;
	}
	Rig.Root->SetRelativeScale3D(FVector(Scale));

	TMap<FName, FVector> Heads;
	for (const FBone& Bone : Bones)
	{
		if (Bone.Char != Char)
		{
			continue;
		}
		USceneComponent* Above = Bone.Parent ? Rig.Bones.FindRef(Bone.Parent) : Rig.Root;
		const FVector AboveHead = Bone.Parent ? Heads.FindRef(Bone.Parent) : FVector::ZeroVector;
		USceneComponent* Pivot = AddPivot(Into, Above, Bone.Head - AboveHead);
		Rig.Bones.Add(Bone.Name, Pivot);
		Heads.Add(Bone.Name, Bone.Head);

		TArray<FString> Names;
		FString(Bone.Paints).ParseIntoArray(Names, TEXT(" "));
		for (const FString& Name : Names)
		{
			const FPaint* Paint = FindPaint(Name);
			UStaticMesh* Mesh = CharMesh(FString::Printf(TEXT("SM_%s_%s_%s"), CharNames[int32(Char)], Bone.Name, *Name));
			if (!Paint || !Mesh)
			{
				continue;
			}
			const FLinearColor Color = Repaint && Name == Repaint ? RepaintTo : Paint->Color;
			UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Into);
			Part->SetMobility(EComponentMobility::Movable);
			Part->SetStaticMesh(Mesh);
			Part->SetMaterial(0, GetMat(Color, Paint->Mat, -1.f, bGrainOnMovers));
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetGenerateOverlapEvents(false);
			Part->SetCanEverAffectNavigation(false);
			Part->SetCastShadow(Paint->bShadow);
			Part->SetupAttachment(Pivot);
			Part->RegisterComponent();
		}
	}
	return Rig;
}
