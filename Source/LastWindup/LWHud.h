#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Styling/SlateTypes.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class ALWGameMode;

class SLWHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLWHud) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ALWGameMode>, Game)
	SLATE_END_ARGS()

	SLWHud();
	void Construct(const FArguments& InArgs);

private:
	float GetDpiScale() const;
	TSharedRef<SWidget> MakeText(const TCHAR* Key, int32 Size, const FLinearColor& Color, const TCHAR* Typeface, int32 Spacing = 0, float WrapAt = 0.f);
	TSharedRef<SWidget> MakeValue(TFunction<FString()> Getter, int32 Size, const FLinearColor& Color, const TCHAR* Typeface);
	TSharedRef<SWidget> MakeButton(const TCHAR* Key, int32 Size, const FButtonStyle* Style, const FLinearColor& TextColor, TFunction<void()> OnClick);
	TSharedRef<SWidget> MakeRule(const FSlateBrush* Brush, float Height);
	TSharedRef<SWidget> MakeSheet(TSharedRef<SWidget> Content, float Width);
	TSharedRef<SWidget> MakeRow(const TCHAR* LabelKey, TFunction<FString()> Getter);
	TSharedRef<SWidget> MakeVolumeRow(const TCHAR* LabelKey, TFunction<float()> Getter, TFunction<void(float)> Setter, bool bPreview);
	TSharedRef<SWidget> MakeVolumeRows();
	TSharedRef<SWidget> BuildGear();
	TSharedRef<SWidget> BuildSettings();
	TSharedRef<SWidget> BuildPoster();
	TSharedRef<SWidget> BuildPause();
	TSharedRef<SWidget> BuildLost();
	TSharedRef<SWidget> BuildWon();
	TSharedRef<SWidget> BuildRehearsed();

	TWeakObjectPtr<ALWGameMode> Game;

	FSlateColorBrush PaperBrush;
	FSlateColorBrush FirBrush;
	FSlateColorBrush CarmineBrush;
	FSlateColorBrush DimBrush;
	FButtonStyle PlayButton;
	FButtonStyle PlainButton;
	FButtonStyle GearButton;
	FSliderStyle VolumeSlider;
	FSlateBrush GearBrush;
};
