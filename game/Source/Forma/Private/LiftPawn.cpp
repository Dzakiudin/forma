#include "LiftPawn.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/PlayerController.h"
#include "GymSynth.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#pragma warning(disable : 4686)      // a remark about calling conventions from before Visual Studio 2005
#include "../Core/lifter.hpp"

DEFINE_LOG_CATEGORY_STATIC(LogForma, Log, All);

namespace
{
	constexpr double RestSeconds = 180;
	constexpr int32 TestRepetitions = 3;
	struct FBody { const TCHAR* Name; forma::Proportions Shape; };
	// Same height and strength, different segment lengths; each stays inside the range the core accepts.
	const FBody Bodies[] = {{TEXT("average build"), {1, 1, 1}}, {TEXT("short thighs, long back"), {0.92, 1.04, 1.06}}, {TEXT("long thighs, short back"), {1.08, 0.97, 0.95}}, {TEXT("long arms"), {1, 1, 1, 1.06}}};
	// Words for each movement. Every number comes from the core.
	struct FWords { const TCHAR *Cue, *Down, *Up, *End, *Above, *Failed; };
	const FWords& Words(forma::Move Move)
	{
		static const FWords All[] = {
			{TEXT("Brace.\nDown until the hips\nare below the knees.\nStand up."), TEXT("hold to go down"), TEXT("hold to stand up"), TEXT("rack"), TEXT("above the bottom"), TEXT("The safeties took the bar.")},
			{TEXT("Brace.\nPush the floor away.\nStand tall.\nLower it to the floor."), TEXT("hold to lower"), TEXT("hold to pull"), TEXT("finish"), TEXT("off the floor"), TEXT("The bar went back to the floor.")},
			{TEXT("Down to the chest.\nPress until the arms\nare straight."), TEXT("hold to lower"), TEXT("hold to press"), TEXT("rack"), TEXT("above the chest"), TEXT("The safeties took the bar.")},
			{TEXT("Brace.\nPress overhead until\nthe arms are straight.\nBack to the shoulders."), TEXT("hold to lower"), TEXT("hold to press"), TEXT("finish"), TEXT("above the shoulders"), TEXT("The bar came back to the shoulders.")},
			{TEXT("Brace.\nPull to the belly.\nThe back stays still.\nLower under control."), TEXT("hold to lower"), TEXT("hold to pull"), TEXT("finish"), TEXT("from the bottom"), TEXT("The bar went back down.")},
			{TEXT("Hang.\nPull until the chin\nis over the bar.\nBack to straight arms."), TEXT("hold to go down"), TEXT("hold to pull up"), TEXT("let go"), TEXT("above the hang"), TEXT("You came back down to a hang.")},
			{TEXT("Body in one line.\nDown to the floor.\nPush until the arms\nare straight."), TEXT("hold to go down"), TEXT("hold to push up"), TEXT("finish"), TEXT("above the bottom"), TEXT("You came down to the floor.")},
			{TEXT("Straight arms.\nDown until the elbows\nare well bent.\nPush up."), TEXT("hold to go down"), TEXT("hold to push up"), TEXT("step off"), TEXT("above the bottom"), TEXT("You stepped off the bars.")}};
		static_assert(UE_ARRAY_COUNT(All) == forma::kMoveCount);
		return All[int32(Move)];
	}
	/// Where the camera looks (centimetres), from how far, and from which side.
	struct FView { FVector Target; float Far, Yaw; };
	FView ViewOf(forma::Move Move)
	{
		switch (Move)
		{
		case forma::Move::bench_press: return {FVector(12, 0, 70), 450, 50};
		case forma::Move::overhead_press: return {FVector(-8, 0, 112), 590, 41};
		case forma::Move::row: return {FVector(8, 0, 72), 470, 50};
		case forma::Move::pull_up: return {FVector(-20, 0, 126), 620, 41};
		case forma::Move::push_up: return {FVector(0, 0, 42), 400, 58};
		case forma::Move::dip: return {FVector(0, 0, 110), 560, 48};
		case forma::Move::deadlift: return {FVector(-8, 0, 80), 490, 41};
		default: return {FVector(-14, 0, 91), 480, 41};
		}
	}
	double Rounded(double Kg) { return FMath::Max(20.0, FMath::RoundToDouble(Kg / 2.5) * 2.5); }
	FString Weight(double Kg) { return FMath::IsNearlyEqual(Kg, FMath::RoundToDouble(Kg)) ? FString::Printf(TEXT("%.0f kg"), Kg) : FString::Printf(TEXT("%.1f kg"), Kg); }
}

ALiftPawn::ALiftPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessPlayer = EAutoReceiveInput::Player0;
	RootComponent = Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Skin = CreateDefaultSubobject<UDynamicMeshComponent>(TEXT("Skin"));
	Shaft = CreateDefaultSubobject<UDynamicMeshComponent>(TEXT("Shaft"));
	for (UDynamicMeshComponent* M : {Skin.Get(), Shaft.Get()}) { M->SetupAttachment(Root); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Synth = CreateDefaultSubobject<UGymSynth>(TEXT("Synth"));
	Synth->SetupAttachment(Root);
}

void ALiftPawn::BeginPlay()
{
	Super::BeginPlay();
	SetActorLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
	Hud = MakeShared<FHudState>();
	if (!Figure.Load()) { UE_LOG(LogForma, Error, TEXT("Content/Data/figure.bin is missing or damaged")); SetActorTickEnabled(false); return; }
	Figure.SetHands(Move);
	Figure.Attach(Skin);
	Bar.Attach(this, Root, Shaft);
	Skin->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gym/M_Skin.M_Skin")));
	Shaft->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gym/MI_Steel.MI_Steel")));
	for (int32 I = 0; I < 2; ++I)
	{
		auto* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gym/SM_Safety.SM_Safety")));
		Part->SetupAttachment(Root); Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); Part->RegisterComponent();
		Safety.Add(Part);
	}
	const auto Equipment = [this](const TCHAR* Name) {
		auto* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Gym/%s.%s"), Name, Name)));
		Part->SetupAttachment(Root); Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); Part->RegisterComponent();
		return Part; };
	Chain = Equipment(TEXT("SM_BeltChain"));
	FindPlaces();

	Session = forma::begin_session(forma::trained_lifter(P));
	FString Name;
	const TCHAR* Cmd = FCommandLine::Get();
	if (FParse::Value(Cmd, TEXT("FormaDemo="), Name))
	{
		DemoName = Name; DemoReps = 1;
		FParse::Value(Cmd, TEXT("FormaReps="), DemoReps);
		FParse::Value(Cmd, TEXT("FormaLoad="), Kg);
		FParse::Value(Cmd, TEXT("FormaBody="), Body);
		Body = FMath::Clamp(Body, 0, 3);
		bHelpBrace = true;
		FString Wanted;
		if (FParse::Value(Cmd, TEXT("FormaMove="), Wanted) && Wanted == TEXT("tour")) TourStop = 1;
		else if (!Wanted.IsEmpty()) for (int32 I = 0; I < forma::kMoveCount; ++I) if (Wanted == UTF8_TO_TCHAR(forma::kMove[I].id)) { LoadFor.Add(I, Kg); Choose(forma::Move(I)); }
	}
	GoTo(false);
	if (DemoName.IsEmpty() || TourStop > 0) { Leave(); Feet = {5560, 0}; Facing = 180; Tilt = -2; Glide = 1; }
	if (GEngine && GEngine->GameViewport) { SAssignNew(Widget, SLiftHud).State(Hud); GEngine->GameViewport->AddViewportWidgetContent(Widget.ToSharedRef()); }
	if (auto* Player = Cast<APlayerController>(GetController())) { Player->SetInputMode(FInputModeGameOnly()); Player->SetShowMouseCursor(false); }
	Synth->Start();
	if (DemoName == TEXT("test")) StartTest();
}

void ALiftPawn::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Widget && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
	Super::EndPlay(Reason);
}

bool ALiftPawn::Pressed(std::initializer_list<FKey> Keys) const
{
	const auto* Player = Cast<APlayerController>(GetController());
	for (const FKey& K : Keys) if (Player && Player->WasInputKeyJustPressed(K)) return true;
	return false;
}

float ALiftPawn::Held(std::initializer_list<FKey> Keys) const
{
	const auto* Player = Cast<APlayerController>(GetController());
	float Most = 0;
	for (const FKey& K : Keys) if (Player) Most = FMath::Max(Most, K.IsAnalog() ? Player->GetInputAnalogKeyState(K) : (Player->IsInputKeyDown(K) ? 1.f : 0.f));
	return Most;
}

void ALiftPawn::FindPlaces()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* A = *It;
		const auto MoveOf = [A] { for (int32 I = 0; I < forma::kMoveCount; ++I) if (A->ActorHasTag(UTF8_TO_TCHAR(forma::kMove[I].id))) return I; return -1; };
		if (A->ActorHasTag(TEXT("Station"))) Places.Add({MoveOf(), A->GetActorTransform(), A->Tags[1]});
		if (A->ActorHasTag(TEXT("Zone"))) Zones.Add({A->Tags.Last().ToString(), A->GetActorTransform()});
		if (A->ActorHasTag(TEXT("Room"))) { const FBox All = A->GetComponentsBoundingBox(true); Room = FBox2D(FVector2D(All.Min) + 50, FVector2D(All.Max) - 50); }
		if (A->ActorHasTag(TEXT("Fan"))) Fans.Add(A);
		if (A->ActorHasTag(TEXT("Rest"))) Rest.Add(A);
		if (A->ActorHasTag(TEXT("Easel"))) Easels.Add(A);
		if (A->ActorHasTag(TEXT("Follow"))) { Follow.Add(A); FollowAt.Add(A->GetActorTransform()); }
		if (A->ActorHasTag(TEXT("Board")))
		{
			auto* Text = NewObject<UTextRenderComponent>(this);
			Text->SetupAttachment(Root); Text->SetAbsolute(true, true, true); Text->RegisterComponent();
			Text->SetHorizontalAlignment(EHTA_Left); Text->SetVerticalAlignment(EVRTA_TextTop);
			Text->SetTextRenderColor(FColor(214, 218, 210)); Text->SetWorldSize(11);
			Text->SetWorldLocationAndRotation(A->GetActorTransform().TransformPosition(FVector(4, 60, 44)), A->GetActorRotation());
			Text->SetText(FText::FromString(FString(UTF8_TO_TCHAR(forma::kMove[MoveOf()].name)).ToUpper() + TEXT("\n\n") + Words(forma::Move(MoveOf())).Cue));
			Chalk.Add(A->Tags[1], Text);
		}
		const bool bSolid = A->ActorHasTag(TEXT("Solid")), bPost = A->ActorHasTag(TEXT("Post"));
		if (bSolid || bPost || A->ActorHasTag(TEXT("Rest")) || A->ActorHasTag(TEXT("Later")))
		{
			const FBox Whole = A->GetComponentsBoundingBox(true);
			const FVector2D At(A->GetActorLocation());
			if (bPost) Solid.Add(FBox2D(At - 24, At + 24));
			else if (bSolid || A->ActorHasTag(TEXT("Rest"))) Solid.Add(FBox2D(FVector2D(Whole.Min) - 20, FVector2D(Whole.Max) + 20));
			if (A->ActorHasTag(TEXT("Later"))) 
			{
				FString Name = A->Tags.Last().ToString(), Trains;
				if (FString Left, Right; Name.Split(TEXT("|"), &Left, &Right)) { Name = Left; Trains = Right; }
				Later.Add({Name, Trains, FVector2D(Whole.GetCenter())});
			}
		}
	}
	Zones.Sort([](const FZone& A, const FZone& B) { return A.Name < B.Name; });
	for (int32 I = 0; I < forma::kMoveCount; ++I)
		if (!Places.ContainsByPredicate([I](const FPlace& Place) { return Place.Move == I; })) { UE_LOG(LogForma, Error, TEXT("the level has no station for %s"), UTF8_TO_TCHAR(forma::kMove[I].id)); Places.Add({I, FTransform::Identity, NAME_None}); }
	Hud->Areas = TEXT("Go to an area");
	for (const FZone& Z : Zones) Hud->Areas += TEXT("\n") + Z.Name;
}

/// Picks the closest station of a movement, seen from the last one.
void ALiftPawn::Nearest(forma::Move Wanted)
{
	const FVector From = Places[Here].At.GetLocation();
	double Best = Places[Here].Move == int32(Wanted) ? -1 : 1e12;
	for (int32 I = 0; I < Places.Num(); ++I)
		if (const double Far = FVector::DistSquared(From, Places[I].At.GetLocation()); Places[I].Move == int32(Wanted) && Far < Best) { Best = Far; Here = I; }
}

void ALiftPawn::Visit(int32 Zone)
{
	const FTransform& T = Zones[Zone].At;
	Feet = FVector2D(T.GetLocation()); Facing = T.Rotator().Yaw; Tilt = -3; Glide = 1;
}

/// To the station of the current movement.
void ALiftPawn::GoTo(bool bGlide)
{
	GlideFrom = WalkView(); Glide = bGlide ? 0 : 1;
	Nearest(Move);
	const FTransform& T = Places[Here].At;
	SetActorTransform(T);
	for (int32 I = 0; I < Follow.Num(); ++I) Follow[I]->SetActorTransform(FollowAt[I] * T);
	for (AActor* A : Rest) A->SetActorHiddenInGame(A->ActorHasTag(Places[Here].Id));
	Root->SetVisibility(true, true);
	Hud->bWalk = false; Hud->bHints = true; Hud->bCard = false;
	Orbit = OrbitGoal = 0;
	Prepare(Kg, false);
	ClearView();
}

/// Boards of other stations that stand between the camera and the lifter disappear while someone trains.
void ALiftPawn::ClearView()
{
	const FVector Eye = LiftView().GetLocation(), Lifter = Places[Here].At.GetLocation();
	for (AActor* A : Easels)
	{
		const FVector At = A->GetActorLocation();
		const bool bInTheWay = Stage != EStage::Walk && !A->ActorHasTag(Places[Here].Id) && FMath::PointDistToSegment(FVector(At.X, At.Y, 0), FVector(Eye.X, Eye.Y, 0), FVector(Lifter.X, Lifter.Y, 0)) < 190;
		A->SetActorHiddenInGame(bInTheWay);
		if (const auto* Text = Chalk.Find(A->Tags[1])) if (A->ActorHasTag(TEXT("Board"))) (*Text)->SetVisibility(!bInTheWay);
	}
}

/// Away from the station, on foot.
void ALiftPawn::Leave()
{
	GlideFrom = LiftView(); Glide = 0;
	const FTransform& T = Places[Here].At;
	Feet = FVector2D(T.TransformPosition(FVector(190, 40, 0))); Facing = FRotator::ClampAxis(T.Rotator().Yaw + 190); Tilt = -6;
	Stage = EStage::Walk; StageTime = 0; Near = -1; Tremor = 0; Behind = 0; bTestDone = false;
	for (AActor* A : Rest) A->SetActorHiddenInGame(false);
	// The player is the person, so the body and what it held make place for the resting equipment.
	Root->SetVisibility(false, true);
	Camera->SetVisibility(true);
	for (auto& Text : Chalk) Text.Value->SetVisibility(true);
	ClearView();
	Hud->bWalk = true; Hud->bHints = Hud->bCard = Hud->bFeet = false; Hud->Prompt.Empty();
}

FTransform ALiftPawn::WalkView() const
{
	const float Bob = bCalm ? 0.f : 1.1f * FMath::Sin(Steps * 2 * PI / 75);
	return FTransform(FRotator(Tilt, Facing, 0), FVector(Feet, 0.935 * Figure.Height + Bob));
}

FTransform ALiftPawn::LiftView() const
{
	// Hip height, almost still. It only breathes, and closes in slightly when the bar gets stuck.
	const FView From = ViewOf(Move);
	const float Quiet = bCalm ? 0.f : 1.f, Yaw = FMath::DegreesToRadians(From.Yaw + Orbit), Far = From.Far - 26 * Tremor * Quiet;
	const FVector Target = From.Target + FVector(0, 0, 0.5f * Breath * Quiet), Eye = Target + FVector(FMath::Cos(Yaw) * Far, FMath::Sin(Yaw) * Far, 6 + 0.35f * Tremor * Quiet * FMath::PerlinNoise1D(Clock * 11));
	return FTransform((Target - Eye).Rotation(), Eye) * Places[Here].At;
}

/// Moves on the floor and slides along whatever is in the way.
void ALiftPawn::StepWalk(FVector2D Wish, float Seconds)
{
	const auto Free = [this](const FVector2D& To) {
		if (!Room.IsInside(To)) return false;
		for (const FBox2D& B : Solid) if (B.IsInside(To) && !B.IsInside(Feet)) return false;
		return true; };
	const FVector2D Way = Wish * Seconds, Old = Feet;
	for (const FVector2D& Part : {FVector2D(Way.X, 0), FVector2D(0, Way.Y)}) if (Free(Feet + Part)) Feet += Part;
	Steps += (Feet - Old).Size();
}

void ALiftPawn::Walk(float Seconds)
{
	float Fast = 1;
	FVector2D Go = FVector2D::ZeroVector;
	if (auto* Player = Cast<APlayerController>(GetController()); Player && DemoName.IsEmpty())
	{
		float X = 0, Y = 0;
		Player->GetInputMouseDelta(X, Y);
		const auto Stick = [Player](const FKey& K) { const float V = Player->GetInputAnalogKeyState(K); return FMath::Abs(V) < 0.18f ? 0.f : V; };
		Facing += X * 1.6f + Stick(EKeys::Gamepad_RightX) * 130 * Seconds;
		Tilt = FMath::Clamp(Tilt + Y * 1.6f + Stick(EKeys::Gamepad_RightY) * 90 * Seconds, -70.f, 70.f);
		Go = {Held({EKeys::W, EKeys::Up}) - Held({EKeys::S, EKeys::Down}) + Stick(EKeys::Gamepad_LeftY), Held({EKeys::D, EKeys::Right}) - Held({EKeys::A, EKeys::Left}) + Stick(EKeys::Gamepad_LeftX)};
		Fast = Held({EKeys::LeftShift, EKeys::Gamepad_LeftTriggerAxis}) > 0.3f ? 2.8f : 1.f;
		const FKey Digits[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
		for (int32 I = 0; I < FMath::Min(Zones.Num(), int32(UE_ARRAY_COUNT(Digits))); ++I) if (Pressed({Digits[I]})) Visit(I);
		if (Stick(EKeys::Gamepad_LeftY) != 0 || Stick(EKeys::Gamepad_RightX) != 0) Hud->bPad = true;
		if (X != 0 || Held({EKeys::W, EKeys::A, EKeys::S, EKeys::D}) > 0) Hud->bPad = false;
		if (Pressed({EKeys::M})) bCalm = !bCalm;
	}
	StepWalk((Go.Size() > 1 ? Go.GetSafeNormal() : Go).GetRotated(Facing) * 165 * Fast, Seconds);

	// What is in front of the player, and close.
	const FVector2D Ahead = FVector2D(1, 0).GetRotated(Facing);
	double Best = 1e9;
	Near = -1; Hud->Prompt.Empty(); Hud->Trains.Empty();
	const auto Reach = [&](const FVector2D& At, double Limit) {
		const FVector2D To = At - Feet;
		const double Far = To.Size();
		if (Far > Limit || Far >= Best || (Far > 60 && FVector2D::DotProduct(To / Far, Ahead) < 0.55)) return false;
		Best = Far; return true; };
	for (const FLater& L : Later) if (Reach(L.At, 230)) { Hud->Prompt = L.Name + TEXT(": planned, not playable yet"); Hud->Trains = L.Trains.IsEmpty() ? FString() : TEXT("Trains: ") + L.Trains; }
	for (int32 I = 0; I < Places.Num(); ++I) if (Reach(FVector2D(Places[I].At.GetLocation()), 260)) { Near = I; Hud->Prompt = UTF8_TO_TCHAR(forma::kMove[Places[I].Move].name); Hud->Trains.Empty(); }
	Hud->bCanUse = Near >= 0;
	if (Near >= 0 && Pressed({EKeys::E, EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom})) { const int32 Station = Near; Choose(forma::Move(Places[Station].Move)); Here = Station; GoTo(true); }
}

/// The automatic check of the room: a picture at every stop, then a walk into a station.
void ALiftPawn::Tour(float Seconds)
{
	const int32 Count = Zones.Num() + 1;      // the door, then every area
	if (Stage != EStage::Walk) { if (StageTime > 1.5f) Shot(TEXT("arrived")); if (StageTime > 2.2f) { UE_LOG(LogForma, Display, TEXT("FORMA_TOUR stations=%d solid=%d later=%d move=%s mean_ms=%.2f worst_ms=%.1f"), Places.Num(), Solid.Num(), Later.Num(), UTF8_TO_TCHAR(Info().id), 1000 * DemoTime / FMath::Max(1.f, DemoFrames), 1000 * DemoWorst); FPlatformMisc::RequestExit(false); } return; }
	if (TourStop <= Count)
	{
		if (TourStop == 1) { Feet = {5560, 0}; Facing = 180; Tilt = -2; Glide = 1; } else Visit(TourStop - 2);
		if (StageTime > 1.8f) Shot(*FString::Printf(TEXT("stop%d"), TourStop));
		if (StageTime > 2.1f) { StageTime = 0; if (++TourStop > Count) { const FPlace* Bench = Places.FindByPredicate([](const FPlace& Place) { return Place.Move == int32(forma::Move::bench_press); }); Feet = FVector2D(Bench->At.GetLocation()) + FVector2D(0, 480); Facing = -90; } }
		return;
	}
	StepWalk(FVector2D(0, -330), Seconds);
	if (StageTime < 2.5f) return;
	Shot(TEXT("bench"));
	if (StageTime < 2.8f) return;
	UE_LOG(LogForma, Display, TEXT("FORMA_TOUR stopped at %.0f %.0f near=%d prompt=%s"), Feet.X, Feet.Y, Near, *Hud->Prompt);
	if (Near >= 0) { const int32 Station = Near; Choose(forma::Move(Places[Station].Move)); Here = Station; GoTo(true); } else { UE_LOG(LogForma, Error, TEXT("no station in reach")); FPlatformMisc::RequestExit(false); }
}

double ALiftPawn::Lightest() const { return Info().moves_body ? 0 : Move == forma::Move::deadlift ? 60 : 20; }
double ALiftPawn::Step() const { return Info().moves_body ? 5 : Now.setup.one_rm_kg < 90 ? 5 : 10; }

void ALiftPawn::Choose(forma::Move NewMove)
{
	LoadFor.FindOrAdd(int32(Move), Kg);
	Move = NewMove;
	Figure.SetHands(Move);
	if (const double* Last = LoadFor.Find(int32(Move))) { Kg = *Last; return; }
	// First time: about 70% of today's best single, or just the body.
	const forma::LiftSetup U = forma::lift_setup(Session, Bodies[Body].Shape, 0, 0, 0, P, Move);
	Kg = Info().moves_body ? 0 : FMath::Max(Lightest(), FMath::RoundToDouble(0.7 * U.one_rm_kg / 5) * 5);
}

void ALiftPawn::Prepare(double NewKg, bool bCovered)
{
	Kg = NewKg;
	LoadFor.Add(int32(Move), Kg);
	forma::LiftSetup U = forma::lift_setup(Session, Bodies[Body].Shape, Kg, Session.any_set ? RestSeconds : 0, forma::Seed(SetSeed), P, Move);
	U.help_balance = bHelpBalance;
	U.help_brace = bHelpBrace;
	const auto Made = forma::begin_lift(U, P);
	if (!Made.ok()) { UE_LOG(LogForma, Error, TEXT("begin_lift refused the setup")); return; }
	Now = Before = Made.value;
	Bar.Load(Kg, bCovered, Info().moves_body);
	Stage = EStage::Ready; StageTime = 0; bRackAsked = false; Behind = 0;
	// The safeties sit a hand's width below the lowest point of this body.
	const forma::Posture Low = forma::move_posture(Move, Now.setup.frame, Kg, 1, 0, P);
	const bool bSquat = Move == forma::Move::squat, bBench = Info().support == forma::Support::bench;
	Bottom = bSquat ? 0.045 : 0;
	Offset = FVector3f(0, 0.0814f, 0);
	if (bBench) Offset.Z = -Low.shoulder_x;
	if (Info().support == forma::Support::floor) Offset.Z = -0.55f * Low.shoulder_x;
	if (Move == forma::Move::pull_up) Offset = FVector3f(0, 2.22f, -0.26f);
	if (Move == forma::Move::dip) Offset = FVector3f(0, 1.25f, 0);
	Chain->SetVisibility(Info().support == forma::Support::hands && Kg > 0);
	for (UStaticMeshComponent* Part : Safety) Part->SetVisibility(bSquat || bBench);
	for (int32 I = 0; I < 2; ++I) Safety[I]->SetRelativeLocation(FVector(0, I ? 60 : -60, (Low.bar_y + 0.0814 - Bottom - 0.014) * 100));
	Labels();
}

void ALiftPawn::Labels()
{
	const TCHAR* On = TEXT("on"), *Off = TEXT("off");
	const bool bTest = Trial >= 0;
	const FWords& W = Words(Move);
	const FString Name = UTF8_TO_TCHAR(Info().name);
	Hud->Down = W.Down; Hud->Up = W.Up; Hud->End = W.End; Hud->bStanding = Info().support == forma::Support::feet;
	Hud->Load = bTest ? TEXT("Hidden weight") : Info().moves_body ? (Kg > 0 ? Name + TEXT(" + ") + Weight(Kg) : Name) : Name + TEXT(", ") + Weight(Kg);
	Hud->Person = FString::Printf(TEXT("%.0f cm, %.0f kg, two years of training, %s"), Figure.Height, Figure.Weight, bTest ? TEXT("body not shown") : Bodies[Body].Name);
	Hud->Options = bTest ? FString::Printf(TEXT("Do up to %d repetitions, then answer.\nEsc: leave the test"), TestRepetitions)
		: FString::Printf(TEXT("Q, E: movement     Left, Right: weight     1 2 3 4: body\nB: balance help %s     V: brace help %s     M: camera movement %s\nN: fresh start     T: blind test     F: walk around"), bHelpBalance ? On : Off, bHelpBrace ? On : Off, bCalm ? Off : On);
	Hud->Footer = TEXT("A model of an average trained adult with known limits. Not training or medical advice.");
	Hud->Progress = bTest ? FString::Printf(TEXT("Blind test, set %d of %d"), Trial + 1, Test.Num()) : FString();
	const TArray<FString>& Log = Lines[int32(Move)];
	FString Board = Name.ToUpper() + TEXT("\n");
	for (int32 I = FMath::Max(0, Log.Num() - 5); I < Log.Num(); ++I) Board += Log[I] + TEXT("\n");
	if (const auto* Text = Chalk.Find(Places[Here].Id)) (*Text)->SetText(FText::FromString(Log.Num() ? Board : Name.ToUpper() + TEXT("\n\n") + W.Cue));
}

void ALiftPawn::StepBreath(float Seconds, bool bBrace)
{
	const bool bRising = Now.phase == forma::LiftPhase::rising && Stage == EStage::Lifting;
	Exertion += ((Stage == EStage::Lifting ? FMath::Min(1.2f, float(Now.effort)) : 0.f) - Exertion) * (1 - FMath::Exp(-Seconds / (Stage == EStage::Lifting ? 6.f : 14.f)));
	const float Rate = 0.24f + 0.55f * Exertion, Deep = 0.35f + 0.5f * Exertion;
	float In = 0, Out = 0;
	if (bBrace)
	{
		if (Breath < 0.97f) In = 1;
		Breath += (1 - Breath) * (1 - FMath::Exp(-Seconds * 7));
		BreathPhase = 0.5f;
	}
	else
	{
		if (bWasBraced) BreathPhase = 0.5f;
		BreathPhase = FMath::Frac(BreathPhase + Seconds * Rate);
		const float Goal = 0.5f - 0.5f * FMath::Cos(2 * PI * BreathPhase), Old = Breath;
		Breath += (Goal * Deep - Breath) * (1 - FMath::Exp(-Seconds * 6));
		const float Flow = (Breath - Old) / FMath::Max(Seconds, 1e-3f);
		In = FMath::Clamp(Flow * 0.9f, 0.f, 1.f); Out = FMath::Clamp(-Flow * 0.9f, 0.f, 1.2f);
	}
	bWasBraced = bBrace;
	Synth->Inhale = In * (0.4f + Deep); Synth->Exhale = Out * (0.4f + Deep);
	Synth->Strain = bRising ? FMath::Clamp((float(Now.effort) - 0.75f) / 0.35f, 0.f, 1.f) : 0.f;
}

void ALiftPawn::Read(forma::LiftInput& In, float Seconds)
{
	In.push = FMath::Clamp(Held({EKeys::W, EKeys::Up, EKeys::Gamepad_RightTriggerAxis}), 0.f, 1.f);
	In.lower = FMath::Clamp(Held({EKeys::S, EKeys::Down, EKeys::Gamepad_LeftTriggerAxis}), 0.f, 1.f);
	float Stick = 0;
	if (const auto* Player = Cast<APlayerController>(GetController()))
	{
		Stick = Player->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
		if (FMath::Abs(Stick) < 0.15f) Stick = 0;
		if (Player->IsInputKeyDown(EKeys::RightMouseButton)) { float X = 0, Y = 0; Player->GetInputMouseDelta(X, Y); OrbitGoal += X * 1.4f; }
		const float Look = Player->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
		if (FMath::Abs(Look) > 0.2f) OrbitGoal += Look * 60 * Seconds;
		OrbitGoal = FMath::Clamp(OrbitGoal, -38.f, 40.f);
		if (Pressed({EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_FaceButton_Bottom})) Hud->bPad = true;
		if (Pressed({EKeys::S, EKeys::W, EKeys::SpaceBar, EKeys::Left, EKeys::Right})) Hud->bPad = false;
	}
	In.steer = FMath::Clamp(Stick + Held({EKeys::D}) - Held({EKeys::A}), -1.f, 1.f);
	In.brace = bHelpBrace || Held({EKeys::SpaceBar, EKeys::Gamepad_LeftShoulder}) > 0;
}

/// A scripted player for automatic checks and screenshots: straight down, straight up, then rack.
void ALiftPawn::Demo(forma::LiftInput& In)
{
	using forma::LiftPhase;
	const float Down = Now.range_m > 0 ? 1 - Now.height_m / Now.range_m : 0;
	In = {};
	const bool bLow = Info().starts_low;
	In.brace = StageTime > 0.4f || Now.phase != LiftPhase::standing;
	In.steer = FMath::Clamp(-60 * (Now.sway_m + Now.sway_speed / 3), -1.0, 1.0);
	if (Stage == EStage::Ready || Stage == EStage::Lifting)
	{
		if (Now.phase == LiftPhase::standing && Now.repetitions >= DemoReps) bRackAsked = true;
		else if (Now.phase == LiftPhase::standing) (bLow ? In.push : In.lower) = Clock > 2.5f && Now.brace > 0.95 ? 1 : 0;
		else if (Now.phase == LiftPhase::lowering && Now.height_m > 0) In.lower = 1;
		else if (!(bLow && Now.repetitions >= DemoReps && Now.height_m <= 0)) In.push = 1;
	}
	if (Clock > 2.2f && Now.phase == LiftPhase::standing && Now.repetitions == 0 && Stage == EStage::Ready) Shot(TEXT("1_ready"));
	if (Now.phase == LiftPhase::lowering && Down > 0.5f && !bLow) Shot(TEXT("2_down"));
	if (Now.phase == LiftPhase::rising && Now.height_m > 0.02 && !bLow) Shot(TEXT("3_bottom"));
	if (Now.phase == LiftPhase::rising && Down < 0.52f) Shot(TEXT("4_hard_part"));
	if (Now.phase == LiftPhase::lowering && Down < 0.06f && bLow) Shot(TEXT("4_top"));
	if (Stage == EStage::Falling && StageTime > 0.8f) Shot(TEXT("5_safeties"));
	if (Stage == EStage::Card && StageTime > 1.2f) Shot(TEXT("6_card"));
	if ((Stage == EStage::Card && StageTime > 2.2f) || Clock > 45)
	{
		UE_LOG(LogForma, Display, TEXT("FORMA_DEMO %s move=%s load=%.1f one_rm=%.1f reps=%d limit=%d mean_ms=%.2f worst_ms=%.1f bend_mm=%.1f"), *DemoName, UTF8_TO_TCHAR(Info().id), Kg, Now.setup.one_rm_kg, Now.repetitions, int32(Now.limit), 1000 * DemoTime / FMath::Max(1.f, DemoFrames), 1000 * DemoWorst, 1000 * Bar.Bend());
		FPlatformMisc::RequestExit(false);
	}
}

void ALiftPawn::Shot(const TCHAR* Name)
{
	if (Taken.Contains(Name)) return;
	Taken.Add(Name);
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Demo") / (DemoName + TEXT("_") + Name + TEXT(".png")), true, false);
}

void ALiftPawn::Tick(float Seconds)
{
	Super::Tick(Seconds);
	Seconds = FMath::Min(Seconds, 0.1f);
	Clock += Seconds; StageTime += Seconds;
	if (Clock > 3) { DemoFrames += 1; DemoTime += Seconds; DemoWorst = FMath::Max(DemoWorst, Seconds); }

	forma::LiftInput In;
	if (TourStop > 0) Tour(Seconds);
	else if (Stage == EStage::Walk) {}
	else if (DemoName.IsEmpty() || Stage == EStage::Question) Read(In, Seconds); else Demo(In);
	// Inside the editor, Escape already stops the game.
	if (Trial < 0 && (Stage == EStage::Walk || Stage == EStage::Ready || Stage == EStage::Card) && Pressed({EKeys::Escape}) && GetWorld()->WorldType == EWorldType::Game) { FPlatformMisc::RequestExit(false); return; }
	const bool bRack = Pressed({EKeys::R, EKeys::Gamepad_FaceButton_Right}) || bRackAsked;

	if (Stage == EStage::Walk) Walk(Seconds);
	else if (Stage == EStage::Ready || Stage == EStage::Lifting)
	{
		if (Stage == EStage::Ready && Trial < 0)
		{
			const double Most = FMath::Max(Lightest(), FMath::CeilToDouble((Now.setup.one_rm_kg * 1.15 - Now.setup.body_kg) / 10) * 10);
			double Want = Kg;
			if (Pressed({EKeys::Right, EKeys::Gamepad_DPad_Right})) Want = FMath::Min(Kg + Step(), Most);
			if (Pressed({EKeys::Left, EKeys::Gamepad_DPad_Left})) Want = FMath::Max(Lightest(), Kg - Step());
			int32 NewBody = Body;
			if (Pressed({EKeys::One})) NewBody = 0;
			if (Pressed({EKeys::Two})) NewBody = 1;
			if (Pressed({EKeys::Three})) NewBody = 2;
			if (Pressed({EKeys::Four})) NewBody = 3;
			if (Pressed({EKeys::Gamepad_DPad_Up})) NewBody = (Body + 1) % 4;
			const int32 Turn = (Pressed({EKeys::E, EKeys::Gamepad_RightShoulder}) ? 1 : 0) - (Pressed({EKeys::Q, EKeys::Gamepad_DPad_Down}) ? 1 : 0);
			if (Turn != 0) { Choose(forma::Move((int32(Move) + Turn + forma::kMoveCount) % forma::kMoveCount)); GoTo(false); return; }
			if (Pressed({EKeys::F, EKeys::Gamepad_Special_Left})) { Leave(); return; }
			const bool bBalance = Pressed({EKeys::B, EKeys::Gamepad_FaceButton_Top}), bBraceHelp = Pressed({EKeys::V, EKeys::Gamepad_FaceButton_Left}), bFresh = Pressed({EKeys::N});
			if (Pressed({EKeys::M})) { bCalm = !bCalm; Labels(); }
			if (bBalance) bHelpBalance = !bHelpBalance;
			if (bBraceHelp) bHelpBrace = !bHelpBrace;
			if (bFresh) { Session = forma::begin_session(Session.character); for (TArray<FString>& L : Lines) L.Reset(); }
			if (Want != Kg) Synth->Metal(Info().moves_body ? 0.4f : 0.8f, 1);
			if (Want != Kg || NewBody != Body || bBalance || bBraceHelp || bFresh) { Body = NewBody; Prepare(Want, false); }
			if (Pressed({EKeys::T, EKeys::Gamepad_Special_Right})) { StartTest(); return; }
		}
		if (Trial >= 0 && Pressed({EKeys::Escape})) { Trial = -1; Test.Reset(); Session = forma::begin_session(Session.character); Prepare(100, false); return; }
		if (Stage == EStage::Ready && (Info().starts_low ? In.push : In.lower) > 0) { Stage = EStage::Lifting; StageTime = 0; Hud->bHints = false; }

		Behind += Seconds;
		while (Behind >= forma::kLiftStep && Stage != EStage::Falling)
		{
			Before = Now;
			if (bRack && Now.phase != forma::LiftPhase::standing) In.stop = true;
			forma::step_lift(Now, In, P);
			const double Change = Now.speed - Before.speed;
			Bar.Step(forma::kLiftStep, FMath::Clamp(Change / forma::kLiftStep, -30.0, 30.0));
			// Plates on the floor after each deadlift; bodyweight movements stay quiet.
			if (Move == forma::Move::deadlift && Before.phase == forma::LiftPhase::lowering && Now.phase == forma::LiftPhase::standing) Synth->Thud(0.35f + 0.3f * float(Kg) / 140);
			if (Info().moves_body) {}
			else if (Before.phase == forma::LiftPhase::lowering && Now.phase == forma::LiftPhase::rising) Synth->Metal(0.25f + 0.5f * Kg / 140, 0.96f);
			if (!Info().moves_body && Now.repetitions + Now.shallow > Before.repetitions + Before.shallow) Synth->Metal(0.35f + float(Before.speed) * 0.7f, 1.02f);
			Behind -= forma::kLiftStep;
			if (Now.phase == forma::LiftPhase::failed) { Stage = EStage::Falling; StageTime = 0; FallHeight = Before.height_m; FallSpeed = 0; }
		}
		const bool bDone = Trial >= 0 && Now.repetitions >= TestRepetitions && Now.phase == forma::LiftPhase::standing;
		if ((bRack || bDone) && Now.phase == forma::LiftPhase::standing && Stage == EStage::Lifting) Finish();
	}
	else if (Stage == EStage::Falling)
	{
		// The lifter follows the bar down to the safeties; nothing in this scene hurts anyone.
		if (FallHeight > -Bottom)
		{
			FallSpeed = FMath::Min(FallSpeed + 3.2 * Seconds, 1.1);
			FallHeight -= FallSpeed * Seconds;
			if (FallHeight <= -Bottom) { FallHeight = -Bottom; if (!Info().moves_body) Synth->Thud(FMath::Clamp(0.4f + float(FallSpeed) * 0.6f * float(Kg) / 120, 0.3f, 1.2f)); Bar.Step(forma::kLiftStep, 30); StageTime = 0; }
			Bar.Step(FMath::Min(Seconds, 1.f / 60), 0);
		}
		else { Bar.Step(FMath::Min(Seconds, 1.f / 60), 0); if (StageTime > 1.4f) Finish(); }
	}
	else if (Stage == EStage::Card && StageTime > 0.6f)
	{
		if (Trial < 0 && Pressed({EKeys::F, EKeys::Gamepad_Special_Left})) { Leave(); return; }
		if (bTestDone && Pressed({EKeys::O})) FPlatformProcess::ExploreFolder(*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("BlindTest")));
		if (Pressed({EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom})) { bTestDone = false; Hud->bCard = false; Hud->bHints = true; Prepare(Kg, false); }
	}
	else if (Stage == EStage::Question && StageTime > 0.4f)
	{
		if (Pressed({EKeys::One, EKeys::Gamepad_FaceButton_Left})) Answer(0);
		else if (Pressed({EKeys::Two, EKeys::Gamepad_FaceButton_Right})) Answer(1);
	}
	for (AActor* Fan : Fans) Fan->AddActorLocalRotation(FRotator(0, 0, (bCalm ? 20 : 75) * Seconds));
	StepBreath(Seconds, In.brace && (Stage == EStage::Ready || Stage == EStage::Lifting));
	if (Stage != EStage::Walk) Show(Seconds);
	// Going to a station or leaving it is one short camera move.
	Glide = FMath::Min(1.f, Glide + Seconds / 0.9f);
	const float Way = FMath::SmoothStep(0.f, 1.f, Glide), Wide = Stage == EStage::Walk ? Way : 1 - Way;
	FTransform See;
	See.Blend(GlideFrom, Stage == EStage::Walk ? WalkView() : LiftView(), bCalm ? 1.f : Way);
	Camera->SetWorldLocationAndRotation(See.GetLocation(), See.GetRotation());
	Camera->SetFieldOfView(43 + 29 * (bCalm ? float(Stage == EStage::Walk) : Wide));
}

void ALiftPawn::Show(float Seconds)
{
	using forma::LiftPhase;
	forma::LiftState View = Now;
	const double Mix = Behind / forma::kLiftStep;
	if (Stage == EStage::Lifting || Stage == EStage::Ready)
	{
		View.height_m = FMath::Lerp(Before.height_m, Now.height_m, Mix);
		View.sway_m = FMath::Lerp(Before.sway_m, Now.sway_m, Mix);
	}
	float Sink = 0;
	if (Stage == EStage::Falling) { View.height_m = FMath::Max(0.0, FallHeight); Sink = FMath::Max(0.0, -FallHeight); View.sway_m = FMath::Clamp(Now.sway_m, -0.05, 0.06); }
	if (Stage == EStage::Card || Stage == EStage::Question) { View.height_m = Info().starts_low ? 0 : View.range_m; View.sway_m = 0; }
	forma::Posture Side = forma::lift_posture(View, P);
	Side.hip_y -= Sink;

	const bool bRising = Stage == EStage::Lifting && Now.phase == LiftPhase::rising;
	const float Hard = bRising ? FMath::SmoothStep(0.86f, 1.12f, float(Now.effort)) : 0.f;
	Tremor += (Hard - Tremor) * (1 - FMath::Exp(-Seconds * 9));
	FFigureLook Look;
	Look.Breath = Breath; Look.Tremor = Tremor; Look.Time = Clock;
	Look.Twist = Info().moves_body ? 0.f : 0.022f * Tremor * FMath::PerlinNoise1D(Clock * 1.9f);
	if (Move == forma::Move::squat) Figure.Pose(Side, Now.setup.frame, P, Look); else Figure.PoseMove(Move, Side, Now.setup.frame, P, Look, Offset);
	if (Info().moves_body)
	{
		FVector3f Axis; const FVector3f At = Figure.Extra(Move, Axis);
		Bar.PlaceOnBody(At, Axis);
		Chain->SetRelativeLocation(FFigure::ToWorld(At + FVector3f(0, 0.34f, 0)));
	}
	else Bar.Place(Figure.Bar(), Look.Twist, 0.012f * Tremor * FMath::PerlinNoise1D(Clock * 2.3f + 40));

	Orbit += (OrbitGoal - Orbit) * (1 - FMath::Exp(-Seconds * 8));
	FPostProcessSettings& Post = Camera->PostProcessSettings;
	Post.bOverride_VignetteIntensity = true; Post.VignetteIntensity = 0.35f + 0.45f * Tremor;

	Hud->bFeet = (Stage == EStage::Lifting || Stage == EStage::Ready) && !bHelpBalance && Info().support == forma::Support::feet;
	const auto Foot = [this](double X) { return float(X > 0 ? X / P.lift_toe_m : X / P.lift_heel_m); };
	Hud->Pressure = Foot(Now.pressure_m); Hud->Centre = Foot(Now.sway_m);
	if (auto* Player = Cast<APlayerController>(GetController()); Player && Tremor > 0.05f && Hud->bPad)
		Player->PlayDynamicForceFeedback(0.55f * Tremor, 0.06f, true, true, true, true, EDynamicForceFeedbackAction::Start, 0);
}

void ALiftPawn::Finish()
{
	const auto Made = forma::finish_lift(Session, Now, Session.any_set ? RestSeconds : 0, P);
	if (!Made.ok()) UE_LOG(LogForma, Error, TEXT("finish_lift refused the set"));
	++SetSeed; ++Sets; bRackAsked = false;
	const int32 N = Now.repetitions, Total = FMath::Min(N + Now.shallow, forma::kRepetitionLog);
	Hud->Speeds.Reset();
	for (int32 I = 0; I < Total; ++I) Hud->Speeds.Add(Now.log[I].mean_speed);
	Hud->Title = N == 1 ? TEXT("1 repetition") : FString::Printf(TEXT("%d repetitions"), N);
	const double At = FMath::Max(0.0, Now.highest_m) * 100;
	const FWords& W = Words(Move);
	const auto GaveOut = [&](const TCHAR* What) { return At < 1 ? FString::Printf(TEXT("%s could not start the bar moving. %s"), What, W.Failed) : FString::Printf(TEXT("%s gave out %.0f cm %s. %s"), What, At, W.Above, W.Failed); };
	FString Why;
	switch (Now.limit)
	{
	case forma::LiftLimit::hips: Why = GaveOut(Move == forma::Move::deadlift ? TEXT("The hips and back") : TEXT("The hips")); break;
	case forma::LiftLimit::thighs: Why = GaveOut(TEXT("The thighs")); break;
	case forma::LiftLimit::arms: Why = GaveOut(Move == forma::Move::row || Move == forma::Move::pull_up ? TEXT("The back and arms") : Move == forma::Move::overhead_press ? TEXT("The shoulders and arms") : TEXT("The chest and arms")); break;
	case forma::LiftLimit::balance: Why = FString(Now.sway_m > 0 ? TEXT("The weight went past the toes. ") : TEXT("The weight went past the heels. ")) + W.Failed; break;
	case forma::LiftLimit::stopped: Why = Move == forma::Move::squat ? TEXT("You left the bar on the safeties. That is what they are for.") : FString(TEXT("You ended the set early. ")) + W.Failed; break;
	default: Why = Made.ok() ? (Made.value.reserve >= 0.75 ? FString::Printf(TEXT("Set finished. The model estimates about %.0f more were possible."), Made.value.reserve) : TEXT("Set finished. The model estimates that was close to the last one possible.")) : TEXT("Set finished.");
	}
	if (Now.shallow > 0) Why += Now.shallow == 1 ? TEXT(" One more was too shallow to count.") : FString::Printf(TEXT(" %d more were too shallow to count."), Now.shallow);
	Hud->Detail = Why;
	if (Trial < 0) Lines[int32(Move)].Add(FString::Printf(TEXT("%s x %d"), Info().moves_body ? (Kg > 0 ? *(TEXT("+") + Weight(Kg)) : TEXT("body")) : *Weight(Kg), N));
	Stage = EStage::Card; StageTime = 0; Hud->bCard = true; Hud->bHints = false;
	Hud->Question = Hud->bPad ? TEXT("A: next set, after three minutes of rest\nView: walk around") : TEXT("Enter: next set, after three minutes of rest\nF: walk around");
	if (auto* Player = Cast<APlayerController>(GetController()); Player && Player->PlayerCameraManager && !bCalm && Now.phase == forma::LiftPhase::failed) Player->PlayerCameraManager->StartCameraFade(1, 0, 0.7f, FLinearColor::Black);
	Labels();
	if (Trial >= 0)
	{
		// No numbers until the end, or the answer would come from reading instead of feeling.
		Hud->Speeds.Reset(); Hud->Detail.Empty(); Hud->Title = TEXT("Set done");
		const FTrial& T = Test[Trial];
		Stage = EStage::Question;
		if (T.Pair == 0) Hud->Question = TEXT("Was that weight light or heavy?\n1: light     2: heavy");
		else if (T.Pair == 2) Hud->Question = TEXT("Compare the last two sets. Did the body move differently?\n1: the same     2: different");
		else { Hud->Question = TEXT("Remember how that felt. The next set is the comparison.\n1 or 2: continue"); }
	}
}

void ALiftPawn::StartTest()
{
	Test.Reset(); Answers.Reset();
	Choose(forma::Move::squat);
	GoTo(false);
	FRandomStream Random(FPlatformTime::Cycles());
	TArray<FTrial> Loads;
	for (bool bHeavy : {false, false, true, true}) { FTrial T; T.Fraction = bHeavy ? 0.88 : 0.5; T.bHeavy = bHeavy; Loads.Add(T); }
	for (int32 I = 3; I > 0; --I) Loads.Swap(I, Random.RandRange(0, I));
	Test.Append(Loads);
	// One pair with two bodies and one pair with the same body twice, as a control.
	const bool bRealFirst = Random.RandRange(0, 1) == 1;
	for (int32 K = 0; K < 2; ++K)
	{
		const bool bReal = (K == 0) == bRealFirst;
		const int32 First = Random.RandRange(1, 2), Second = bReal ? 3 - First : First;
		FTrial A, B; A.Fraction = B.Fraction = 0.75; A.Body = First; B.Body = Second; A.Pair = 1; B.Pair = 2; B.bDifferent = bReal;
		Test.Add(A); Test.Add(B);
	}
	Trial = 0;
	Session = forma::begin_session(Session.character);
	Body = Test[0].Body;
	const double Most = forma::capacity_now_kg(Session, forma::Lift::squat, P);
	Hud->bCard = false; Hud->bHints = true;
	Prepare(Rounded(Most * Test[0].Fraction), true);
}

void ALiftPawn::Answer(int32 Choice)
{
	const FTrial& T = Test[Trial];
	if (T.Pair == 0) Answers.Add({T.bHeavy ? TEXT("heavy") : TEXT("light"), (Choice == 1) == T.bHeavy});
	if (T.Pair == 2) Answers.Add({T.bDifferent ? TEXT("two bodies") : TEXT("same body"), (Choice == 1) == T.bDifferent});
	Hud->bCard = false;
	if (++Trial < Test.Num())
	{
		// Every set of the test starts equally fresh.
		Session = forma::begin_session(Session.character);
		Body = Test[Trial].Body;
		Hud->bHints = true;
		Prepare(Rounded(forma::capacity_now_kg(Session, forma::Lift::squat, P) * Test[Trial].Fraction), true);
		return;
	}
	SaveTest();
	int32 Weights = 0, Shapes = 0;
	for (int32 I = 0; I < Answers.Num(); ++I) (I < 4 ? Weights : Shapes) += Answers[I].Value ? 1 : 0;
	Trial = -1; Test.Reset(); Body = 0;
	Session = forma::begin_session(Session.character);
	Prepare(100, false);
	Stage = EStage::Card; StageTime = 0; Hud->bCard = true; Hud->bHints = false; Hud->Speeds.Reset();
	Hud->Title = FString::Printf(TEXT("%d of 4 weights, %d of 2 bodies"), Weights, Shapes);
	Hud->Detail = TEXT("Light sets used 50% of this person's maximum, heavy sets 88%. In one body pair the thighs and back had different lengths; the other pair was the same body twice.\n\nThe answers are saved only on this computer. Press O to open the folder.");
	bTestDone = true;
	Hud->Question = TEXT("Enter: back to the gym");
}

void ALiftPawn::SaveTest()
{
	FString Text = TEXT("{\"version\":1,\"answers\":[");
	for (int32 I = 0; I < Answers.Num(); ++I) Text += FString::Printf(TEXT("%s{\"was\":\"%s\",\"right\":%s}"), I ? TEXT(",") : TEXT(""), *Answers[I].Key, Answers[I].Value ? TEXT("true") : TEXT("false"));
	Text += TEXT("]}\n");
	const FString File = FPaths::ProjectSavedDir() / TEXT("BlindTest") / FString::Printf(TEXT("%s.json"), *FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")));
	if (!FFileHelper::SaveStringToFile(Text, *File)) UE_LOG(LogForma, Error, TEXT("Could not save %s"), *File);
}
