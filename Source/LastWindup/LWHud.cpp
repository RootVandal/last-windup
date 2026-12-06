#include "LWHud.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "LWGameMode.h"
#include "LWLoc.h"
#include "LWSettings.h"
#include "LWTypes.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Engine/Texture2D.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor Paper = LWCol::Ivory;
	const FLinearColor InkFir(0.012f, 0.040f, 0.026f);
	const FLinearColor InkCarmine(0.340f, 0.024f, 0.030f);

	FSlateFontInfo Font(const TCHAR* Typeface, int32 Size, int32 Spacing = 0)
	{
		FSlateFontInfo Info = FCoreStyle::GetDefaultFontStyle(Typeface, Size);
		Info.LetterSpacing = Spacing;
		return Info;
	}

	FButtonStyle FlatButton(const FLinearColor& Normal, const FLinearColor& Hovered, const FLinearColor& Pressed)
	{
		FButtonStyle Style;
		Style.SetNormal(FSlateColorBrush(Normal));
		Style.SetHovered(FSlateColorBrush(Hovered));
		Style.SetPressed(FSlateColorBrush(Pressed));
		Style.SetDisabled(FSlateColorBrush(Normal));
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f, 2.f, 0.f, -2.f));
		return Style;
	}
}

class SLWPlayLayer : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLWPlayLayer) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ALWGameMode>, Game)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Game = InArgs._Game;
		SetVisibility(EVisibility::HitTestInvisible);
	}

	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D::ZeroVector;
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& MyCullingRect, FSlateWindowElementList& Out, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		const ALWGameMode* Mode = Game.Get();
		if (!Mode)
		{
			return LayerId;
		}
		const ELWState State = Mode->GetState();
		if (State != ELWState::Playing)
		{
			return LayerId;
		}

		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		const FVector2D Size = Geo.GetLocalSize();
		const FVector2D Mid = Size * 0.5;
		const int32 Layer = LayerId + 1;

		auto Rect = [&](const FVector2D& Pos, const FVector2D& Extent, const FLinearColor& Color)
		{
			FSlateDrawElement::MakeBox(Out, Layer, Geo.ToPaintGeometry(Extent, FSlateLayoutTransform(Pos)), White, ESlateDrawEffect::None, Color);
		};
		auto TextCentered = [&](const FString& Text, const FSlateFontInfo& Info, float Y, const FLinearColor& Color)
		{
			const FVector2D Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Info);
			FSlateDrawElement::MakeText(Out, Layer + 1, Geo.ToPaintGeometry(Measure, FSlateLayoutTransform(FVector2D(Mid.X - Measure.X * 0.5, Y))), Text, Info,
				ESlateDrawEffect::None, Color);
		};

		const float Hurt = Mode->GetHurtFlash();
		if (Hurt > 0.01f)
		{
			const FLinearColor Flash(InkCarmine.R * 1.6f, InkCarmine.G, InkCarmine.B, 0.55f * Hurt);
			const float Bar = 46.f + 30.f * Hurt;
			Rect(FVector2D(0, 0), FVector2D(Size.X, Bar), Flash);
			Rect(FVector2D(0, Size.Y - Bar), FVector2D(Size.X, Bar), Flash);
			Rect(FVector2D(0, Bar), FVector2D(Bar, Size.Y - Bar * 2), Flash);
			Rect(FVector2D(Size.X - Bar, Bar), FVector2D(Bar, Size.Y - Bar * 2), Flash);
		}

		if (State != ELWState::Playing || Mode->IsPaused())
		{
			return Layer + 1;
		}

		const float Hit = Mode->GetHitMarker();
		const float Gap = 7.f + 6.f * Hit;
		const FLinearColor Tick = FMath::Lerp(FLinearColor(Paper.R, Paper.G, Paper.B, 0.95f), FLinearColor(0.9f, 0.08f, 0.08f, 1.f), Hit);
		const FLinearColor Edge(0.f, 0.f, 0.f, 0.6f);
		const FVector2D Ticks[4][2] = {
			{ FVector2D(Mid.X - 1.5, Mid.Y - Gap - 10), FVector2D(3, 10) },
			{ FVector2D(Mid.X - 1.5, Mid.Y + Gap), FVector2D(3, 10) },
			{ FVector2D(Mid.X - Gap - 10, Mid.Y - 1.5), FVector2D(10, 3) },
			{ FVector2D(Mid.X + Gap, Mid.Y - 1.5), FVector2D(10, 3) },
		};
		for (const auto& T : Ticks)
		{
			Rect(T[0] - FVector2D(1, 1), T[1] + FVector2D(2, 2), Edge);
			Rect(T[0], T[1], Tick);
		}
		Rect(FVector2D(Mid.X - 2.5, Mid.Y - 2.5), FVector2D(5, 5), Edge);
		Rect(FVector2D(Mid.X - 1.5, Mid.Y - 1.5), FVector2D(3, 3), Tick);

		const float Health = Mode->GetHeroHealth();
		const FVector2D PipAt(44.f, Size.Y - 70.f);
		for (int32 i = 0; i < 10; ++i)
		{
			const FVector2D Pos = PipAt + FVector2D(i * 21.f, 0);
			const bool bFull = Health > i * 10.f + 0.5f;
			Rect(Pos - FVector2D(2, 2), FVector2D(19, 30), FLinearColor(0, 0, 0, 0.55f));
			if (bFull)
			{
				Rect(Pos, FVector2D(15, 26), Health <= 30.f ? FLinearColor(0.75f, 0.06f, 0.07f, 1.f) : Paper);
			}
		}

		if (Mode->IsFinale())
		{
			for (int32 i = 0; i < 3; ++i)
			{
				const FVector2D Pos(Mid.X - 39.f + i * 30.f, Mid.Y + 46.f);
				Rect(Pos - FVector2D(2, 2), FVector2D(22, 14), FLinearColor(0, 0, 0, 0.55f));
				if (i < Mode->GetWinds())
				{
					Rect(Pos, FVector2D(18, 10), FLinearColor(0.80f, 0.56f, 0.16f, 1.f));
				}
				else if (i == Mode->GetWinds() && Mode->IsWinding())
				{
					Rect(Pos, FVector2D(18, 10), FLinearColor(0.80f, 0.56f, 0.16f, 0.35f + 0.3f * FMath::Sin(Mode->GetPlayTime() * 12.f)));
				}
			}
		}

		const float Age = Mode->GetObjectiveAge();
		const FString Objective = Mode->GetObjective();
		if (Mode->IsRehearsal())
		{
			const FString Step = FString::Format(*LWLoc::Str(TEXT("lesson_step")), { Mode->GetLessonNumber(), Mode->GetLessonCount() });
			const FString Title = Mode->GetLessonTitle();
			const FString Text = Mode->GetLessonText();
			const FSlateFontInfo StepFont = Font(TEXT("Bold"), 14, 160);
			const FSlateFontInfo TitleFont = Font(TEXT("Bold"), 28, 20);
			const FSlateFontInfo TextFont = Font(TEXT("Regular"), 19, 10);
			const TSharedRef<FSlateFontMeasure> Ruler = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			const float Widest = FMath::Max3(Ruler->Measure(Step, StepFont).X, Ruler->Measure(Title, TitleFont).X, Ruler->Measure(Text, TextFont).X);
			const FVector2D Panel(Widest + 72.f, 124.f);
			const FVector2D At(Mid.X - Panel.X * 0.5, 36.f);
			const float Fresh = FMath::Clamp(1.f - Mode->GetLessonAge() / 0.6f, 0.f, 1.f);
			Rect(At, Panel, FLinearColor(0.f, 0.008f, 0.006f, 0.72f));
			Rect(At, FVector2D(Panel.X, 3.f), FLinearColor(0.80f, 0.56f, 0.16f, 0.9f));
			Rect(At + FVector2D(0, Panel.Y - 3.f), FVector2D(Panel.X, 3.f), FLinearColor(0.80f, 0.56f, 0.16f, 0.35f + 0.65f * Fresh));
			TextCentered(Step, StepFont, At.Y + 14.f, FLinearColor(0.86f, 0.62f, 0.22f, 1.f));
			TextCentered(Title, TitleFont, At.Y + 38.f, FMath::Lerp(FLinearColor(Paper.R, Paper.G, Paper.B, 1.f), FLinearColor(1.f, 0.80f, 0.35f, 1.f), Fresh));
			TextCentered(Text, TextFont, At.Y + 84.f, FLinearColor(Paper.R, Paper.G, Paper.B, 0.86f));
		}
		else if (!Objective.IsEmpty() && Age < 7.f)
		{
			const float Alpha = FMath::Clamp(Age * 3.f, 0.f, 1.f) * FMath::Clamp(7.f - Age, 0.f, 1.f);
			FSlateFontInfo Info = Font(TEXT("Bold"), 26, 40);
			Info.OutlineSettings.OutlineSize = 2;
			Info.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.8f * Alpha);
			TextCentered(Objective, Info, 64.f, FLinearColor(Paper.R, Paper.G, Paper.B, Alpha));
		}

		const FString Hint = Mode->GetHint();
		if (!Hint.IsEmpty())
		{
			FSlateFontInfo Info = Font(TEXT("Bold"), 22, 30);
			Info.OutlineSettings.OutlineSize = 2;
			Info.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.8f);
			TextCentered(Hint, Info, Mid.Y + 110.f, FLinearColor(Paper.R, Paper.G, Paper.B, 0.75f + 0.25f * FMath::Sin(Mode->GetPlayTime() * 5.f)));
		}

		return Layer + 1;
	}

private:
	TWeakObjectPtr<ALWGameMode> Game;
};

SLWHud::SLWHud()
	: PaperBrush(Paper)
	, FirBrush(InkFir)
	, CarmineBrush(InkCarmine)
	, DimBrush(FLinearColor(0.f, 0.004f, 0.003f, 0.62f))
{
}

void SLWHud::Construct(const FArguments& InArgs)
{
	Game = InArgs._Game;
	SetVisibility(EVisibility::SelfHitTestInvisible);

	PlayButton = FlatButton(InkCarmine, FLinearColor(0.50f, 0.04f, 0.05f), FLinearColor(0.22f, 0.015f, 0.02f));
	PlainButton = FlatButton(FLinearColor(InkFir.R, InkFir.G, InkFir.B, 0.f), FLinearColor(InkFir.R, InkFir.G, InkFir.B, 0.14f), FLinearColor(InkFir.R, InkFir.G, InkFir.B, 0.28f));
	GearButton = FlatButton(FLinearColor(Paper.R, Paper.G, Paper.B, 0.f), FLinearColor(Paper.R, Paper.G, Paper.B, 0.16f), FLinearColor(Paper.R, Paper.G, Paper.B, 0.3f));

	FSlateColorBrush Groove(FLinearColor(InkFir.R, InkFir.G, InkFir.B, 0.35f));
	FSlateColorBrush Knob(InkCarmine);
	FSlateColorBrush KnobHot(FLinearColor(0.50f, 0.04f, 0.05f));
	Knob.SetImageSize(FVector2D(14.f, 28.f));
	KnobHot.SetImageSize(FVector2D(14.f, 28.f));
	VolumeSlider.SetNormalBarImage(Groove).SetHoveredBarImage(Groove).SetDisabledBarImage(Groove);
	VolumeSlider.SetNormalThumbImage(Knob).SetHoveredThumbImage(KnobHot).SetDisabledThumbImage(Knob);
	VolumeSlider.SetBarThickness(4.f);

	const ALWGameMode* Owner = Game.Get();
	GearBrush.SetResourceObject(Owner ? Owner->GetGearIcon() : nullptr);
	GearBrush.SetImageSize(FVector2D(54.f, 54.f));

	auto VisibleWhen = [this](TFunction<bool(const ALWGameMode&)> Test)
	{
		return TAttribute<EVisibility>::CreateLambda([this, Test]()
		{
			const ALWGameMode* Mode = Game.Get();
			return (Mode && Test(*Mode)) ? EVisibility::Visible : EVisibility::Collapsed;
		});
	};

	ChildSlot
	[
		SNew(SDPIScaler)
		.Visibility(EVisibility::SelfHitTestInvisible)
		.DPIScale(this, &SLWHud::GetDpiScale)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SLWPlayLayer).Game(Game)
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility(VisibleWhen([](const ALWGameMode& Mode) { return Mode.GetState() == ELWState::Menu && !Mode.IsSettingsOpen(); }))
				[
					BuildPoster()
				]
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility(VisibleWhen([](const ALWGameMode& Mode) { return Mode.GetState() == ELWState::Menu && Mode.IsSettingsOpen(); }))
				[
					BuildSettings()
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 26.f, 30.f, 0.f)
			[
				BuildGear()
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility(VisibleWhen([](const ALWGameMode& Mode) { return Mode.GetState() == ELWState::Playing && Mode.IsPaused(); }))
				[
					BuildPause()
				]
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility(VisibleWhen([](const ALWGameMode& Mode) { return Mode.GetState() == ELWState::Lost; }))
				[
					BuildLost()
				]
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility(VisibleWhen([](const ALWGameMode& Mode) { return Mode.GetState() == ELWState::Won && !Mode.IsRehearsal(); }))
				[
					BuildWon()
				]
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility(VisibleWhen([](const ALWGameMode& Mode) { return Mode.GetState() == ELWState::Won && Mode.IsRehearsal(); }))
				[
					BuildRehearsed()
				]
			]
		]
	];
}

float SLWHud::GetDpiScale() const
{
	FVector2D Size(1920.f, 1080.f);
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(Size);
	}
	return FMath::Clamp(FMath::Min(Size.X / 1920.f, Size.Y / 1080.f), 0.4f, 3.f);
}

TSharedRef<SWidget> SLWHud::MakeText(const TCHAR* Key, int32 Size, const FLinearColor& Color, const TCHAR* Typeface, int32 Spacing, float WrapAt)
{
	const FString KeyCopy(Key);
	return SNew(STextBlock)
		.Font(Font(Typeface, Size, Spacing))
		.ColorAndOpacity(Color)
		.Justification(ETextJustify::Center)
		.WrapTextAt(WrapAt)
		.Text_Lambda([KeyCopy]() { return FText::FromString(LWLoc::Str(*KeyCopy)); });
}

TSharedRef<SWidget> SLWHud::MakeValue(TFunction<FString()> Getter, int32 Size, const FLinearColor& Color, const TCHAR* Typeface)
{
	return SNew(STextBlock)
		.Font(Font(Typeface, Size))
		.ColorAndOpacity(Color)
		.Text_Lambda([Getter]() { return FText::FromString(Getter()); });
}

TSharedRef<SWidget> SLWHud::MakeButton(const TCHAR* Key, int32 Size, const FButtonStyle* Style, const FLinearColor& TextColor, TFunction<void()> OnClick)
{
	return SNew(SButton)
		.ButtonStyle(Style)
		.IsFocusable(false)
		.ContentPadding(FMargin(Size * 1.6f, Size * 0.45f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.OnClicked_Lambda([OnClick]()
		{
			OnClick();
			return FReply::Handled();
		})
		[
			MakeText(Key, Size, TextColor, TEXT("Bold"), 120)
		];
}

TSharedRef<SWidget> SLWHud::MakeRule(const FSlateBrush* Brush, float Height)
{
	return SNew(SBox).HeightOverride(Height)
		[
			SNew(SBorder).BorderImage(Brush).Padding(0.f)
		];
}

TSharedRef<SWidget> SLWHud::MakeSheet(TSharedRef<SWidget> Content, float Width)
{
	return SNew(SBorder).BorderImage(&DimBrush).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f)
		[
			SNew(SBorder).BorderImage(&PaperBrush).Padding(14.f)
			[
				SNew(SBorder).BorderImage(&FirBrush).Padding(3.f)
				[
					SNew(SBorder).BorderImage(&PaperBrush).Padding(5.f)
					[
						SNew(SBorder).BorderImage(&FirBrush).Padding(1.5f)
						[
							SNew(SBorder).BorderImage(&PaperBrush).Padding(FMargin(44.f, 34.f))
							[
								SNew(SBox).WidthOverride(Width)
								[
									Content
								]
							]
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SLWHud::MakeRow(const TCHAR* LabelKey, TFunction<FString()> Getter)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			MakeText(LabelKey, 20, InkFir, TEXT("Regular"), 40)
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom).Padding(10.f, 0.f, 10.f, 7.f)
		[
			MakeRule(&FirBrush, 1.f)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			MakeValue(Getter, 24, InkFir, TEXT("Bold"))
		];
}

TSharedRef<SWidget> SLWHud::BuildPoster()
{
	TWeakObjectPtr<ALWGameMode> WeakGame = Game;
	auto LangButton = [this](const TCHAR* Label, int32 Lang)
	{
		const FString LabelCopy(Label);
		return SNew(SButton)
			.ButtonStyle(&PlainButton)
			.IsFocusable(false)
			.ContentPadding(FMargin(12.f, 4.f))
			.OnClicked_Lambda([Lang]()
			{
				LWLoc::SetLang(Lang);
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Font(Font(TEXT("Bold"), 15, 80))
				.Text(FText::FromString(LabelCopy))
				.ColorAndOpacity_Lambda([Lang]() { return FSlateColor(LWLoc::GetLang() == Lang ? InkCarmine : InkFir); })
			];
	};

	TSharedRef<SWidget> Content = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeText(TEXT("poster_top"), 15, InkFir, TEXT("Bold"), 220)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
		[
			MakeRule(&FirBrush, 4.f)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
		[
			MakeRule(&FirBrush, 1.f)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 16.f, 0.f, 0.f)
		[
			MakeText(TEXT("title1"), 74, InkCarmine, TEXT("Black"), -10)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, -4.f, 0.f, 0.f)
		[
			MakeText(TEXT("title2"), 36, InkFir, TEXT("Black"), 260)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)
		[
			MakeRule(&CarmineBrush, 2.f)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
		[
			MakeText(TEXT("poster_sub"), 19, InkFir, TEXT("Italic"), 20)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 26.f, 0.f, 0.f)
		[
			MakeText(TEXT("cast1"), 18, InkFir, TEXT("Bold"), 30)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 5.f, 0.f, 0.f)
		[
			MakeText(TEXT("cast2"), 16, InkFir, TEXT("Regular"), 20, 620.f)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 5.f, 0.f, 0.f)
		[
			MakeText(TEXT("cast3"), 16, InkFir, TEXT("Regular"), 20)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 30.f, 0.f, 0.f)
		[
			MakeButton(TEXT("play"), 34, &PlayButton, Paper, [WeakGame]()
			{
				if (ALWGameMode* Mode = WeakGame.Get())
				{
					Mode->StartGame();
				}
			})
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)
		[
			MakeButton(TEXT("rehearsal"), 17, &PlainButton, InkFir, [WeakGame]()
			{
				if (ALWGameMode* Mode = WeakGame.Get())
				{
					Mode->OpenRehearsal();
				}
			})
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)
		[
			MakeText(TEXT("rehearsal_sub"), 13, InkFir, TEXT("Italic"), 10)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 20.f, 0.f, 0.f)
		[
			MakeText(TEXT("controls"), 13, InkFir, TEXT("Regular"), 10, 620.f)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)
		[
			MakeRule(&FirBrush, 1.f)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ LangButton(TEXT("ҚАЗ"), 1) ]
			+ SHorizontalBox::Slot().AutoWidth()[ LangButton(TEXT("РУС"), 0) ]
			+ SHorizontalBox::Slot().AutoWidth()[ LangButton(TEXT("ENG"), 2) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeButton(TEXT("quit"), 15, &PlainButton, InkFir, [WeakGame]()
				{
					if (ALWGameMode* Mode = WeakGame.Get())
					{
						Mode->QuitGame();
					}
				})
			]
		];

	return MakeSheet(Content, 620.f);
}

TSharedRef<SWidget> SLWHud::BuildPause()
{
	TWeakObjectPtr<ALWGameMode> WeakGame = Game;
	TSharedRef<SWidget> Content = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeText(TEXT("paused"), 46, InkCarmine, TEXT("Black"), 200)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 0.f)
		[
			MakeRule(&FirBrush, 2.f)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)
		[
			MakeVolumeRows()
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 22.f, 0.f, 0.f)
		[
			MakeButton(TEXT("resume"), 26, &PlayButton, Paper, [WeakGame]() { if (ALWGameMode* Mode = WeakGame.Get()) { Mode->TogglePause(); } })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 16.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeButton(TEXT("restart"), 15, &PlainButton, InkFir, [WeakGame]() { if (ALWGameMode* Mode = WeakGame.Get()) { Mode->Restart(false); } })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeButton(TEXT("to_poster"), 15, &PlainButton, InkFir, [WeakGame]() { if (ALWGameMode* Mode = WeakGame.Get()) { Mode->Restart(true); } })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 18.f, 0.f, 0.f)
		[
			MakeText(TEXT("controls"), 13, InkFir, TEXT("Regular"), 10, 460.f)
		];
	return MakeSheet(Content, 460.f);
}

TSharedRef<SWidget> SLWHud::BuildLost()
{
	TWeakObjectPtr<ALWGameMode> WeakGame = Game;
	TSharedRef<SWidget> Content = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeText(TEXT("lose_title"), 44, InkCarmine, TEXT("Black"), 60)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 0.f)
		[
			MakeRule(&FirBrush, 2.f)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 20.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Font(Font(TEXT("Regular"), 20, 10))
			.ColorAndOpacity(InkFir)
			.Justification(ETextJustify::Center)
			.WrapTextAt(560.f)
			.Text_Lambda([WeakGame]()
			{
				const ALWGameMode* Mode = WeakGame.Get();
				return FText::FromString(Mode && !Mode->GetLoseCause().IsEmpty() ? LWLoc::Str(*Mode->GetLoseCause()) : FString());
			})
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 26.f, 0.f, 0.f)
		[
			MakeButton(TEXT("retry"), 30, &PlayButton, Paper, [WeakGame]() { if (ALWGameMode* Mode = WeakGame.Get()) { Mode->Restart(false); } })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 16.f, 0.f, 0.f)
		[
			MakeText(TEXT("retry_key"), 13, InkFir, TEXT("Regular"), 10)
		];
	return MakeSheet(Content, 560.f);
}

TSharedRef<SWidget> SLWHud::BuildWon()
{
	TWeakObjectPtr<ALWGameMode> WeakGame = Game;
	auto Stat = [WeakGame](TFunction<FString(const ALWGameMode&)> Format)
	{
		return TFunction<FString()>([WeakGame, Format]()
		{
			const ALWGameMode* Mode = WeakGame.Get();
			return Mode ? Format(*Mode) : FString();
		});
	};

	TSharedRef<SWidget> Content = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeText(TEXT("win_title"), 60, InkCarmine, TEXT("Black"), 200)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
		[
			MakeText(TEXT("win_sub"), 18, InkFir, TEXT("Italic"), 20)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 12.f)
		[
			MakeRule(&FirBrush, 2.f)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeRow(TEXT("res_time"), Stat([](const ALWGameMode& Mode)
			{
				const int32 Seconds = FMath::RoundToInt(Mode.GetPlayTime());
				return FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60);
			}))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeRow(TEXT("res_kills"), Stat([](const ALWGameMode& Mode) { return FString::FromInt(Mode.GetKills()); }))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeRow(TEXT("res_acc"), Stat([](const ALWGameMode& Mode) { return FString::Printf(TEXT("%d%%"), Mode.GetAccuracy()); }))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeRow(TEXT("res_dmg"), Stat([](const ALWGameMode& Mode) { return FString::FromInt(Mode.GetDamageTaken()); }))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 4.f)
		[
			MakeRule(&CarmineBrush, 2.f)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeRow(TEXT("res_score"), Stat([](const ALWGameMode& Mode) { return FString::FromInt(Mode.GetScore()); }))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeRow(TEXT("res_best"), Stat([](const ALWGameMode& Mode) { return FString::FromInt(Mode.GetBest()); }))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 26.f, 0.f, 0.f)
		[
			MakeButton(TEXT("again"), 30, &PlayButton, Paper, [WeakGame]() { if (ALWGameMode* Mode = WeakGame.Get()) { Mode->Restart(false); } })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
		[
			MakeText(TEXT("retry_key"), 13, InkFir, TEXT("Regular"), 10)
		];
	return MakeSheet(Content, 480.f);
}

TSharedRef<SWidget> SLWHud::BuildRehearsed()
{
	TWeakObjectPtr<ALWGameMode> WeakGame = Game;
	TSharedRef<SWidget> Content = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeText(TEXT("reh_done"), 40, InkCarmine, TEXT("Black"), 80, 560.f)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 0.f)
		[
			MakeRule(&FirBrush, 2.f)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 18.f, 0.f, 0.f)
		[
			MakeText(TEXT("reh_sub"), 18, InkFir, TEXT("Italic"), 0, 560.f)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 26.f, 0.f, 0.f)
		[
			MakeButton(TEXT("to_stage"), 30, &PlayButton, Paper, [WeakGame]() { if (ALWGameMode* Mode = WeakGame.Get()) { Mode->OpenStage(); } })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeButton(TEXT("reh_repeat"), 15, &PlainButton, InkFir, [WeakGame]() { if (ALWGameMode* Mode = WeakGame.Get()) { Mode->Restart(false); } })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeButton(TEXT("to_poster"), 15, &PlainButton, InkFir, [WeakGame]() { if (ALWGameMode* Mode = WeakGame.Get()) { Mode->Restart(true); } })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 16.f, 0.f, 0.f)
		[
			MakeText(TEXT("reh_keys"), 13, InkFir, TEXT("Regular"), 10)
		];
	return MakeSheet(Content, 560.f);
}

TSharedRef<SWidget> SLWHud::MakeVolumeRow(const TCHAR* LabelKey, TFunction<float()> Getter, TFunction<void(float)> Setter, bool bPreview)
{
	TWeakObjectPtr<ALWGameMode> WeakGame = Game;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(120.f)
			[
				SNew(STextBlock)
				.Font(Font(TEXT("Regular"), 20, 40))
				.ColorAndOpacity(InkFir)
				.Text_Lambda([Key = FString(LabelKey)]() { return FText::FromString(LWLoc::Str(*Key)); })
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(8.f, 0.f, 14.f, 0.f)
		[
			SNew(SSlider)
			.Style(&VolumeSlider)
			.IsFocusable(false)
			.StepSize(0.05f)
			.Value_Lambda([Getter]() { return Getter(); })
			.OnValueChanged_Lambda([Setter](float Value) { Setter(Value); })
			.OnMouseCaptureEnd_Lambda([WeakGame, bPreview]()
			{
				ALWGameMode* Mode = WeakGame.Get();
				if (Mode && bPreview)
				{
					Mode->PreviewSound();
				}
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(78.f).HAlign(HAlign_Right)
			[
				MakeValue([Getter]() { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Getter() * 100.f)); }, 22, InkFir, TEXT("Bold"))
			]
		];
}

TSharedRef<SWidget> SLWHud::MakeVolumeRows()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeVolumeRow(TEXT("vol_sound"), &LWSettings::GetSound, &LWSettings::SetSound, true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeVolumeRow(TEXT("vol_music"), &LWSettings::GetMusic, &LWSettings::SetMusic, false)
		];
}

TSharedRef<SWidget> SLWHud::BuildGear()
{
	TWeakObjectPtr<ALWGameMode> WeakGame = Game;
	const FSlateFontInfo KeyFont = Font(TEXT("Bold"), 14, 80);
	return SNew(SVerticalBox)
		.Visibility_Lambda([WeakGame]()
		{
			const ALWGameMode* Mode = WeakGame.Get();
			if (!Mode)
			{
				return EVisibility::Collapsed;
			}
			if (Mode->GetState() == ELWState::Menu)
			{
				return EVisibility::Visible;
			}
			return (Mode->GetState() == ELWState::Playing && !Mode->IsPaused()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SButton)
			.ButtonStyle(&GearButton)
			.IsFocusable(false)
			.ContentPadding(FMargin(8.f))
			.OnClicked_Lambda([WeakGame]()
			{
				if (ALWGameMode* Mode = WeakGame.Get())
				{
					Mode->ToggleSettings();
				}
				return FReply::Handled();
			})
			[
				SNew(SImage)
				.Image(&GearBrush)
				.ColorAndOpacity(FLinearColor(Paper.R, Paper.G, Paper.B, 0.9f))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Font(KeyFont)
			.ColorAndOpacity(FLinearColor(Paper.R, Paper.G, Paper.B, 0.75f))
			.ShadowOffset(FVector2D(1.f, 1.f))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.7f))
			.Text(FText::FromString(TEXT("Esc")))
		];
}

TSharedRef<SWidget> SLWHud::BuildSettings()
{
	TWeakObjectPtr<ALWGameMode> WeakGame = Game;
	TSharedRef<SWidget> Content = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeText(TEXT("settings"), 40, InkCarmine, TEXT("Black"), 160)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f, 0.f, 0.f)
		[
			MakeRule(&FirBrush, 2.f)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 20.f, 0.f, 0.f)
		[
			MakeVolumeRows()
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 24.f, 0.f, 0.f)
		[
			MakeButton(TEXT("done"), 24, &PlayButton, Paper, [WeakGame]() { if (ALWGameMode* Mode = WeakGame.Get()) { Mode->ToggleSettings(); } })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
		[
			MakeText(TEXT("settings_keys"), 13, InkFir, TEXT("Regular"), 10)
		];
	return MakeSheet(Content, 460.f);
}
