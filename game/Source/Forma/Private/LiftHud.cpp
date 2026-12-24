#include "LiftHud.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// Chalk on dark steel, with the orange of a safety strap for the one thing that needs attention.
	const FLinearColor Chalk = FLinearColor(0.86f, 0.87f, 0.84f), Quiet = FLinearColor(0.50f, 0.54f, 0.55f), Strap = FLinearColor(0.93f, 0.33f, 0.06f), Steel = FLinearColor(0.012f, 0.016f, 0.019f, 0.84f);
	FSlateFontInfo Font(const char* Face, int32 Size) { return FCoreStyle::GetDefaultFontStyle(Face, Size); }
	const FSlateBrush* Panel() { static const FSlateRoundedBoxBrush Brush(FLinearColor::White, 4.f); return &Brush; }
	const FSlateBrush* Disc() { static const FSlateRoundedBoxBrush Brush(FLinearColor::White, 7.f); return &Brush; }

	/// The sole of one foot from the side: where the weight presses, and where the body is.
	class SFeet : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SFeet) {}
			SLATE_ARGUMENT(TSharedPtr<FHudState>, State)
		SLATE_END_ARGS()
		void Construct(const FArguments& Args) { State = Args._State; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(260, 46); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2D Size = G.GetLocalSize();
			const float Y = Size.Y * 0.62f, Mid = Size.X / 2, Half = Size.X / 2 - 12;
			const auto Line = [&](TArray<FVector2D> P, const FLinearColor& C, float W, int32 L) { FSlateDrawElement::MakeLines(Out, L, G.ToPaintGeometry(), P, ESlateDrawEffect::None, C, true, W); };
			Line({{Mid - Half, Y}, {Mid + Half, Y}}, Quiet, 3, Layer);
			for (float E : {-1.f, 1.f}) Line({{Mid + E * Half, Y - 7}, {Mid + E * Half, Y + 7}}, Quiet, 3, Layer);
			Line({{Mid, Y - 4}, {Mid, Y + 4}}, Quiet, 2, Layer);
			const float At = FMath::Clamp(State->Centre, -1.f, 1.f), Danger = FMath::Clamp((FMath::Abs(At) - 0.45f) / 0.4f, 0.f, 1.f);
			FSlateDrawElement::MakeBox(Out, Layer + 1, G.ToPaintGeometry(FVector2f(14, 14), FSlateLayoutTransform(FVector2f(Mid + At * Half - 7, Y - 7))), Disc(), ESlateDrawEffect::None, FMath::Lerp(Chalk, Strap, Danger));
			return Layer + 1;
		}
	private:
		TSharedPtr<FHudState> State;
	};

	/// Mean bar speed of every repetition. One hue, first and last bar labelled.
	class SSpeeds : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SSpeeds) {}
			SLATE_ARGUMENT(TSharedPtr<FHudState>, State)
		SLATE_END_ARGS()
		void Construct(const FArguments& Args) { State = Args._State; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(430, 96); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const int32 N = State->Speeds.Num();
			if (N == 0) return Layer;
			const FVector2D Size = G.GetLocalSize();
			const float Slot = FMath::Min(46.f, Size.X / N), Wide = FMath::Max(3.f, Slot - 6), Tall = Size.Y - 24;
			for (int32 I = 0; I < N; ++I)
			{
				const float H = FMath::Max(2.f, Tall * State->Speeds[I] / 1.3f), X = I * Slot;
				FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(Wide, H), FSlateLayoutTransform(FVector2f(X, Size.Y - H))), Panel(), ESlateDrawEffect::None, Chalk * FLinearColor(1, 1, 1, .8f));
				if (I == 0 || I == N - 1) FSlateDrawElement::MakeText(Out, Layer + 1, G.ToPaintGeometry(FVector2f(60, 18), FSlateLayoutTransform(FVector2f(X, Size.Y - H - 20))), FString::Printf(TEXT("%.2f"), State->Speeds[I]), Font("Regular", 11), ESlateDrawEffect::None, Chalk);
			}
			return Layer + 1;
		}
	private:
		TSharedPtr<FHudState> State;
	};
}

void SLiftHud::Construct(const FArguments& Args)
{
	const TSharedPtr<FHudState> S = Args._State;
	const auto Show = [S](bool FHudState::* Flag) { return TAttribute<EVisibility>::CreateLambda([S, Flag] { return S.Get()->*Flag ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }); };
	const auto Text = [S](FString FHudState::* Field, const FSlateFontInfo& F, const FLinearColor& C, float Wrap = 0) {
		return SNew(STextBlock).Text_Lambda([S, Field] { return FText::FromString(S.Get()->*Field); }).Font(F).ColorAndOpacity(C).WrapTextAt(Wrap)
			.Visibility_Lambda([S, Field] { return (S.Get()->*Field).IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; }); };
	const auto Key = [S](const TCHAR* Board, const TCHAR* Pad, const TAttribute<FText>& Does) {
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBorder).BorderImage(Panel()).BorderBackgroundColor(Chalk).Padding(FMargin(9, 3))[SNew(STextBlock).Font(Font("Bold", 13)).ColorAndOpacity(FLinearColor(0.02f, 0.025f, 0.03f)).Text_Lambda([S, Board, Pad] { return FText::FromString(S->bPad ? Pad : Board); })]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(9, 0, 26, 0)[SNew(STextBlock).Font(Font("Regular", 14)).ColorAndOpacity(Chalk).Text(Does)]; };
	const auto Fixed = [](const TCHAR* Word) { return TAttribute<FText>(FText::FromString(Word)); };
	const auto Word = [S](FString FHudState::* Field) { return TAttribute<FText>::CreateLambda([S, Field] { return FText::FromString(S.Get()->*Field); }); };

	ChildSlot[SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(44, 36)[SNew(SBorder).BorderImage(Panel()).BorderBackgroundColor(Steel).Padding(FMargin(20, 14)).Visibility(Show(&FHudState::bHints))[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Text(&FHudState::Progress, Font("Bold", 14), Strap)]
			+ SVerticalBox::Slot().AutoHeight()[Text(&FHudState::Load, Font("Bold", 30), Chalk)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)[Text(&FHudState::Person, Font("Regular", 14), Chalk)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[Text(&FHudState::Options, Font("Regular", 12), Quiet)]]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 34)[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)[SNew(SBox).Visibility(Show(&FHudState::bFeet))[SNew(SFeet).State(S)]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SBorder).BorderImage(Panel()).BorderBackgroundColor(Steel).Padding(FMargin(22, 12, 0, 12)).Visibility(Show(&FHudState::bHints))[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility(Show(&FHudState::bStanding))[Key(TEXT("Space"), TEXT("LB"), Fixed(TEXT("hold to brace")))]]
				+ SHorizontalBox::Slot().AutoWidth()[Key(TEXT("S"), TEXT("LT"), Word(&FHudState::Down))]
				+ SHorizontalBox::Slot().AutoWidth()[Key(TEXT("W"), TEXT("RT"), Word(&FHudState::Up))]
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility(Show(&FHudState::bStanding))[Key(TEXT("A  D"), TEXT("Stick"), Fixed(TEXT("heels, toes")))]]
				+ SHorizontalBox::Slot().AutoWidth()[Key(TEXT("R"), TEXT("B"), Word(&FHudState::End))]]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 10, 0, 0)[SNew(SBox).Visibility(Show(&FHudState::bHints))[Text(&FHudState::Footer, Font("Regular", 11), Quiet)]]]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(36, 32)[SNew(SBorder).BorderImage(Panel()).BorderBackgroundColor(Steel).Padding(FMargin(18, 12)).Visibility(Show(&FHudState::bWalk))[Text(&FHudState::Areas, Font("Regular", 13), Chalk)]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 44)[SNew(SVerticalBox).Visibility(Show(&FHudState::bWalk))
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 12)[SNew(SBorder).BorderImage(Panel()).BorderBackgroundColor(Steel).Padding(FMargin(22, 12)).Visibility_Lambda([S] { return S->Prompt.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Text(&FHudState::Prompt, Font("Bold", 20), Chalk)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 3, 0, 0)[Text(&FHudState::Trains, Font("Regular", 14), Chalk)]]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SBorder).BorderImage(Panel()).BorderBackgroundColor(Steel).Padding(FMargin(22, 12, 0, 12))[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Key(TEXT("W A S D"), TEXT("Left stick"), Fixed(TEXT("walk")))]
				+ SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Mouse"), TEXT("Right stick"), Fixed(TEXT("look")))]
				+ SHorizontalBox::Slot().AutoWidth()[Key(TEXT("Shift"), TEXT("LT"), Fixed(TEXT("faster")))]
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility(Show(&FHudState::bCanUse))[Key(TEXT("E"), TEXT("A"), Fixed(TEXT("train here")))]]]]]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 70, 0)[SNew(SBorder).BorderImage(Panel()).BorderBackgroundColor(Steel).Padding(FMargin(30, 26)).Visibility(Show(&FHudState::bCard))[
			SNew(SBox).WidthOverride(440)[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Text(&FHudState::Title, Font("Bold", 30), Chalk, 440)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[Text(&FHudState::Detail, Font("Regular", 15), Chalk, 440)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 20, 0, 0)[SNew(SBox).Visibility_Lambda([S] { return S->Speeds.Num() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Font("Regular", 12)).ColorAndOpacity(Quiet).Text(FText::FromString(TEXT("Average bar speed of each repetition, metres per second")))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[SNew(SSpeeds).State(S)]]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 22, 0, 0)[Text(&FHudState::Question, Font("Bold", 16), Strap, 440)]]]]
	];
}
