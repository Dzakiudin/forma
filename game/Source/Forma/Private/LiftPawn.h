// The player: input, one set after another of eight movements, camera, and the blind test. Every number about strength comes from the core.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Barbell.h"
#include "Figure.h"
#include "LiftHud.h"
#include "forma/lift.hpp"
#include "forma/session.hpp"
#include "LiftPawn.generated.h"

class UCameraComponent;
class UDynamicMeshComponent;
class UGymSynth;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class ALiftPawn : public APawn
{
	GENERATED_BODY()
public:
	ALiftPawn();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float Seconds) override;

private:
	enum class EStage { Walk, Ready, Lifting, Falling, Card, Question };
	/// One set of the blind test. Body differences are asked after the second set of a pair.
	struct FTrial { double Fraction = 0; int32 Body = 0, Pair = 0; bool bHeavy = false, bDifferent = false; };

	void Prepare(double NewKg, bool bCovered);
	void Choose(forma::Move NewMove);
	/// The gym: where each movement lives, what stands in the way, and what is close enough to use. All of it is read from the level.
	void FindPlaces();
	void GoTo(bool bGlide);
	void Leave();
	void Walk(float Seconds);
	void StepWalk(FVector2D Wish, float Seconds);
	void Tour(float Seconds);
	FTransform WalkView() const;
	FTransform LiftView() const;
	double Lightest() const;
	double Step() const;
	const forma::MoveInfo& Info() const { return forma::kMove[int32(Move)]; }
	void Finish();
	void Read(forma::LiftInput& In, float Seconds);
	void Demo(forma::LiftInput& In);
	void StepBreath(float Seconds, bool bBrace);
	void Show(float Seconds);
	void Labels();
	void StartTest();
	void Answer(int32 Choice);
	void SaveTest();
	void Shot(const TCHAR* Name);
	bool Pressed(std::initializer_list<FKey> Keys) const;
	float Held(std::initializer_list<FKey> Keys) const;

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UDynamicMeshComponent> Skin;
	UPROPERTY() TObjectPtr<UDynamicMeshComponent> Shaft;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<UGymSynth> Synth;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Safety;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Chain;
	UPROPERTY() TMap<int32, TObjectPtr<UTextRenderComponent>> Chalk;
	UPROPERTY() TArray<TObjectPtr<AActor>> Fans;
	UPROPERTY() TArray<TObjectPtr<AActor>> Rest;            // equipment at stations nobody uses
	UPROPERTY() TArray<TObjectPtr<AActor>> Follow;          // two lights that go with the player

	forma::Params P{};
	forma::SessionState Session{};
	forma::LiftState Now{}, Before{};
	FFigure Figure;
	FBarbell Bar;
	TSharedPtr<FHudState> Hud;
	TSharedPtr<SLiftHud> Widget;
	EStage Stage = EStage::Ready;
	double Kg = 100, Behind = 0, FallHeight = 0, FallSpeed = 0, Bottom = 0;
	forma::Move Move = forma::Move::squat;
	TMap<int32, double> LoadFor;               // the last weight of each movement
	FVector3f Offset = FVector3f::ZeroVector;   // from the origin of the posture to the room
	int32 Body = 0, Sets = 0, SetSeed = 1;
	bool bHelpBalance = true, bHelpBrace = false, bCalm = false, bSeenHeavy = false, bRackAsked = false, bWasBraced = false, bTestDone = false;
	float Breath = 0.3f, BreathPhase = 0, Exertion = 0, Tremor = 0, Clock = 0, StageTime = 0, Orbit = 0, OrbitGoal = 0, LastSpeed = 0;
	TArray<FString> Lines[forma::kMoveCount];   // what the board of each station says

	struct FLater { FString Name; FVector2D At; };
	TMap<int32, FTransform> Places;
	TArray<FTransform> FollowAt;
	TArray<FBox2D> Solid;
	TArray<FLater> Later;
	FBox2D Room{FVector2D(-260, -660), FVector2D(1660, 660)};
	FVector2D Feet{1560, -60};
	float Facing = 178, Tilt = -2, Steps = 0, Glide = 1;
	int32 Near = -1, TourStop = 0;
	FTransform GlideFrom;

	TArray<FTrial> Test;
	int32 Trial = -1;
	TArray<TPair<FString, bool>> Answers;

	FString DemoName;
	int32 DemoReps = 0;
	float DemoFrames = 0, DemoTime = 0, DemoWorst = 0;
	TSet<FString> Taken;
};
