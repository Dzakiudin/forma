#include "LiftPawn.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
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
	const FBody Bodies[] = {{TEXT("average build"), {1, 1, 1}}, {TEXT("short thighs, long back"), {0.92, 1.04, 1.06}}, {TEXT("long thighs, short back"), {1.08, 0.97, 0.95}}};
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
	Chalk = NewObject<UTextRenderComponent>(this);
	Chalk->SetupAttachment(Root); Chalk->RegisterComponent();
	Chalk->SetHorizontalAlignment(EHTA_Left); Chalk->SetVerticalAlignment(EVRTA_TextTop);
	Chalk->SetTextRenderColor(FColor(214, 218, 210)); Chalk->SetWorldSize(11);
	Chalk->SetRelativeLocation(FVector(-294.f, 58, 220));

	for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag(TEXT("Fan"))) Fan = *It;

	Session = forma::begin_session(forma::trained_lifter(P));
	FString Name;
	const TCHAR* Cmd = FCommandLine::Get();
	if (FParse::Value(Cmd, TEXT("FormaDemo="), Name))
	{
		DemoName = Name; DemoReps = 1;
		FParse::Value(Cmd, TEXT("FormaReps="), DemoReps);
		FParse::Value(Cmd, TEXT("FormaLoad="), Kg);
		FParse::Value(Cmd, TEXT("FormaBody="), Body);
		Body = FMath::Clamp(Body, 0, 2);
		bHelpBrace = true;
	}
	Prepare(Kg, false);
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

void ALiftPawn::Prepare(double NewKg, bool bCovered)
{
	Kg = NewKg;
	forma::LiftSetup U = forma::lift_setup(Session, Bodies[Body].Shape, Kg, Session.any_set ? RestSeconds : 0, forma::Seed(SetSeed), P);
	U.help_balance = bHelpBalance;
	U.help_brace = bHelpBrace;
	const auto Made = forma::begin_lift(U, P);
	if (!Made.ok()) { UE_LOG(LogForma, Error, TEXT("begin_lift refused the setup")); return; }
	Now = Before = Made.value;
	Bar.Load(Kg, bCovered);
	Stage = EStage::Ready; StageTime = 0; bRackAsked = false; Behind = 0;
	// The safeties sit a hand's width below the lowest point of this body.
	const forma::Posture Low = forma::posture(Now.setup.frame, Kg, 1, 0, P);
	Bottom = 0.045;
	for (int32 I = 0; I < 2; ++I) Safety[I]->SetRelativeLocation(FVector(0, I ? 60 : -60, (Low.bar_y + 0.0814 - Bottom - 0.014) * 100));
	Labels();
}

void ALiftPawn::Labels()
{
	const TCHAR* On = TEXT("on"), *Off = TEXT("off");
	const bool bTest = Trial >= 0;
	Hud->Load = bTest ? TEXT("Hidden weight") : Weight(Kg);
	Hud->Person = FString::Printf(TEXT("%.0f cm, %.0f kg, two years of training, %s"), Figure.Height, Figure.Weight, bTest ? TEXT("body not shown") : Bodies[Body].Name);
	Hud->Options = bTest ? FString::Printf(TEXT("Do up to %d repetitions, then answer.\nEsc: leave the test"), TestRepetitions)
		: FString::Printf(TEXT("Left, Right: weight     1 2 3: body\nB: balance help %s     V: brace help %s     M: camera movement %s\nN: fresh start     T: blind test     Esc: quit"), bHelpBalance ? On : Off, bHelpBrace ? On : Off, bCalm ? Off : On);
	Hud->Footer = TEXT("A model of an average trained adult with known limits. Not training or medical advice.");
	Hud->Progress = bTest ? FString::Printf(TEXT("Blind test, set %d of %d"), Trial + 1, Test.Num()) : FString();
	FString Board = TEXT("SQUAT\n");
	for (int32 I = FMath::Max(0, Lines.Num() - 5); I < Lines.Num(); ++I) Board += Lines[I] + TEXT("\n");
	Chalk->SetText(FText::FromString(Lines.Num() ? Board : TEXT("SQUAT\n\nBrace.\nDown until the hips\nare below the knees.\nStand up.")));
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
	In.brace = StageTime > 0.4f || Now.phase != LiftPhase::standing;
	In.steer = FMath::Clamp(-60 * (Now.sway_m + Now.sway_speed / 3), -1.0, 1.0);
	if (Stage == EStage::Ready || Stage == EStage::Lifting)
	{
		if (Now.phase == LiftPhase::standing && Now.repetitions >= DemoReps) bRackAsked = true;
		else if (Now.phase == LiftPhase::standing) In.lower = Clock > 2.5f && Now.brace > 0.95 ? 1 : 0;
		else if (Now.phase == LiftPhase::lowering && Now.height_m > 0) In.lower = 1;
		else In.push = 1;
	}
	if (Clock > 2.2f && Now.phase == LiftPhase::standing && Now.repetitions == 0 && Stage == EStage::Ready) Shot(TEXT("1_ready"));
	if (Now.phase == LiftPhase::lowering && Down > 0.5f) Shot(TEXT("2_down"));
	if (Now.phase == LiftPhase::rising && Now.height_m > 0.02) Shot(TEXT("3_bottom"));
	if (Now.phase == LiftPhase::rising && Now.height_m > 0.24) Shot(TEXT("4_hard_part"));
	if (Stage == EStage::Falling && StageTime > 0.8f) Shot(TEXT("5_safeties"));
	if (Stage == EStage::Card && StageTime > 1.2f) Shot(TEXT("6_card"));
	if ((Stage == EStage::Card && StageTime > 2.2f) || Clock > 45)
	{
		UE_LOG(LogForma, Display, TEXT("FORMA_DEMO %s load=%.1f one_rm=%.1f reps=%d limit=%d mean_ms=%.2f worst_ms=%.1f bend_mm=%.1f"), *DemoName, Kg, Now.setup.one_rm_kg, Now.repetitions, int32(Now.limit), 1000 * DemoTime / FMath::Max(1.f, DemoFrames), 1000 * DemoWorst, 1000 * Bar.Bend());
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
	if (DemoName.IsEmpty() || Stage == EStage::Question) Read(In, Seconds); else Demo(In);
	// Inside the editor, Escape already stops the game.
	if (Trial < 0 && (Stage == EStage::Ready || Stage == EStage::Card) && Pressed({EKeys::Escape}) && GetWorld()->WorldType == EWorldType::Game) { FPlatformMisc::RequestExit(false); return; }
	const bool bRack = Pressed({EKeys::R, EKeys::Gamepad_FaceButton_Right}) || bRackAsked;

	if (Stage == EStage::Ready || Stage == EStage::Lifting)
	{
		if (Stage == EStage::Ready && Trial < 0)
		{
			const double Most = Rounded(Now.setup.one_rm_kg * 1.15 / 10) * 10;
			double Want = Kg;
			if (Pressed({EKeys::Right, EKeys::Gamepad_DPad_Right})) Want = FMath::Min(Kg + 10, Most);
			if (Pressed({EKeys::Left, EKeys::Gamepad_DPad_Left})) Want = FMath::Max(20.0, Kg - 10);
			int32 NewBody = Body;
			if (Pressed({EKeys::One})) NewBody = 0;
			if (Pressed({EKeys::Two})) NewBody = 1;
			if (Pressed({EKeys::Three})) NewBody = 2;
			if (Pressed({EKeys::Gamepad_DPad_Up})) NewBody = (Body + 1) % 3;
			const bool bBalance = Pressed({EKeys::B, EKeys::Gamepad_FaceButton_Top}), bBraceHelp = Pressed({EKeys::V, EKeys::Gamepad_FaceButton_Left}), bFresh = Pressed({EKeys::N});
			if (Pressed({EKeys::M})) { bCalm = !bCalm; Labels(); }
			if (bBalance) bHelpBalance = !bHelpBalance;
			if (bBraceHelp) bHelpBrace = !bHelpBrace;
			if (bFresh) { Session = forma::begin_session(Session.character); Lines.Reset(); }
			if (Want != Kg) Synth->Metal(0.8f, 1);
			if (Want != Kg || NewBody != Body || bBalance || bBraceHelp || bFresh) { Body = NewBody; Prepare(Want, false); }
			if (Pressed({EKeys::T, EKeys::Gamepad_Special_Right})) { StartTest(); return; }
		}
		if (Trial >= 0 && Pressed({EKeys::Escape})) { Trial = -1; Test.Reset(); Session = forma::begin_session(Session.character); Prepare(100, false); return; }
		if (Stage == EStage::Ready && In.lower > 0) { Stage = EStage::Lifting; StageTime = 0; Hud->bHints = false; }

		Behind += Seconds;
		while (Behind >= forma::kLiftStep && Stage != EStage::Falling)
		{
			Before = Now;
			if (bRack && Now.phase != forma::LiftPhase::standing) In.stop = true;
			forma::step_lift(Now, In, P);
			const double Change = Now.speed - Before.speed;
			Bar.Step(forma::kLiftStep, FMath::Clamp(Change / forma::kLiftStep, -30.0, 30.0));
			if (Before.phase == forma::LiftPhase::lowering && Now.phase == forma::LiftPhase::rising) Synth->Metal(0.25f + 0.5f * Kg / 140, 0.96f);
			if (Now.repetitions + Now.shallow > Before.repetitions + Before.shallow) Synth->Metal(0.35f + float(Before.speed) * 0.7f, 1.02f);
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
			if (FallHeight <= -Bottom) { FallHeight = -Bottom; Synth->Thud(FMath::Clamp(0.4f + float(FallSpeed) * 0.6f * float(Kg) / 120, 0.3f, 1.2f)); Bar.Step(forma::kLiftStep, 30); StageTime = 0; }
			Bar.Step(FMath::Min(Seconds, 1.f / 60), 0);
		}
		else { Bar.Step(FMath::Min(Seconds, 1.f / 60), 0); if (StageTime > 1.4f) Finish(); }
	}
	else if (Stage == EStage::Card && StageTime > 0.6f)
	{
		if (bTestDone && Pressed({EKeys::O})) FPlatformProcess::ExploreFolder(*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("BlindTest")));
		if (Pressed({EKeys::Enter, EKeys::SpaceBar, EKeys::S, EKeys::Gamepad_FaceButton_Bottom})) { bTestDone = false; Hud->bCard = false; Hud->bHints = true; Prepare(Kg, false); }
	}
	else if (Stage == EStage::Question && StageTime > 0.4f)
	{
		if (Pressed({EKeys::One, EKeys::Gamepad_FaceButton_Left})) Answer(0);
		else if (Pressed({EKeys::Two, EKeys::Gamepad_FaceButton_Right})) Answer(1);
	}
	if (Fan) Fan->AddActorLocalRotation(FRotator(0, 0, (bCalm ? 20 : 75) * Seconds));
	StepBreath(Seconds, In.brace && (Stage == EStage::Ready || Stage == EStage::Lifting));
	Show(Seconds);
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
	if (Stage == EStage::Card || Stage == EStage::Question) { View.height_m = View.range_m; View.sway_m = 0; }
	forma::Posture Side = forma::lift_posture(View, P);
	Side.hip_y -= Sink;

	const bool bRising = Stage == EStage::Lifting && Now.phase == LiftPhase::rising;
	const float Hard = bRising ? FMath::SmoothStep(0.86f, 1.12f, float(Now.effort)) : 0.f;
	Tremor += (Hard - Tremor) * (1 - FMath::Exp(-Seconds * 9));
	FFigureLook Look;
	Look.Breath = Breath; Look.Tremor = Tremor; Look.Time = Clock;
	Look.Twist = 0.022f * Tremor * FMath::PerlinNoise1D(Clock * 1.9f);
	Figure.Pose(Side, Now.setup.frame, P, Look);
	Bar.Place(Figure.Bar(), Look.Twist, 0.012f * Tremor * FMath::PerlinNoise1D(Clock * 2.3f + 40));

	// Hip height, almost still. It only breathes, and closes in slightly when the bar gets stuck.
	Orbit += (OrbitGoal - Orbit) * (1 - FMath::Exp(-Seconds * 8));
	const float Quiet = bCalm ? 0.f : 1.f, Yaw = FMath::DegreesToRadians(41 + Orbit), Far = 480 - 26 * Tremor * Quiet;
	const FVector Target(-14, 0, 91 + 0.5f * Breath * Quiet), Eye = Target + FVector(FMath::Cos(Yaw) * Far, FMath::Sin(Yaw) * Far, 6 + 0.35f * Tremor * Quiet * FMath::PerlinNoise1D(Clock * 11));
	Camera->SetWorldLocationAndRotation(Eye, (Target - Eye).Rotation());
	Camera->SetFieldOfView(43);
	FPostProcessSettings& Post = Camera->PostProcessSettings;
	Post.bOverride_VignetteIntensity = true; Post.VignetteIntensity = 0.35f + 0.45f * Tremor;

	Hud->bFeet = (Stage == EStage::Lifting || Stage == EStage::Ready) && !bHelpBalance;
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
	FString Why;
	switch (Now.limit)
	{
	case forma::LiftLimit::hips: Why = FString::Printf(TEXT("The hips gave out %.0f cm above the bottom. The safeties took the bar."), At); break;
	case forma::LiftLimit::thighs: Why = FString::Printf(TEXT("The thighs gave out %.0f cm above the bottom. The safeties took the bar."), At); break;
	case forma::LiftLimit::balance: Why = Now.sway_m > 0 ? TEXT("The weight went past the toes. The safeties took the bar.") : TEXT("The weight went past the heels. The safeties took the bar."); break;
	case forma::LiftLimit::stopped: Why = TEXT("You left the bar on the safeties. That is what they are for."); break;
	default: Why = Made.ok() ? (Made.value.reserve >= 0.75 ? FString::Printf(TEXT("Racked. The model estimates about %.0f more were possible."), Made.value.reserve) : TEXT("Racked. The model estimates that was close to the last one possible.")) : TEXT("Racked.");
	}
	if (Now.shallow > 0) Why += Now.shallow == 1 ? TEXT(" One more was too shallow to count.") : FString::Printf(TEXT(" %d more were too shallow to count."), Now.shallow);
	Hud->Detail = Why;
	if (Trial < 0) Lines.Add(FString::Printf(TEXT("%s x %d"), *Weight(Kg), N));
	Stage = EStage::Card; StageTime = 0; Hud->bCard = true; Hud->bHints = false;
	Hud->Question = Hud->bPad ? TEXT("A: next set, after three minutes of rest") : TEXT("Enter: next set, after three minutes of rest");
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
