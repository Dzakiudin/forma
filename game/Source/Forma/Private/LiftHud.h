// Few words on screen: keys while they are new, the feet while lifting, and one card after a set.
#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

struct FHudState
{
	bool bHints = true, bFeet = false, bCard = false, bQuestion = false, bPad = false, bStanding = true, bWalk = false, bCanUse = false;
	float Pressure = 0, Centre = 0;             // -1 heel, 1 toe
	FString Load, Person, Options, Title, Detail, Footer, Question, Progress, Down, Up, End, Prompt, Trains, Areas;
	TArray<float> Speeds;                        // mean bar speed of each repetition
	float Dim = 0;                               // darker edges near the limit
};

class SLiftHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLiftHud) {}
		SLATE_ARGUMENT(TSharedPtr<FHudState>, State)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
};
