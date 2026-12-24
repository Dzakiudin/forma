// The person on screen: a surface with 13 bones, posed from the side-view posture of the core. No animation files.
#pragma once
#include "CoreMinimal.h"
#include "forma/lift.hpp"

class UDynamicMeshComponent;

/// A bone frame in the figure's own space: metres, x to the figure's left, y up, z forward.
struct FBoneFrame { FVector3f X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1}, P{0, 0, 0}; };

/// What the screen adds to the posture. None of this feeds back into the simulation.
struct FFigureLook
{
	float Breath = 0;        // 0 empty, 1 full
	float Tremor = 0;        // 0..1, from the effort of the core
	float Time = 0;
	float Twist = 0;         // radians, bar slightly rotated while struggling
};

class FFigure
{
public:
	bool Load();
	void Attach(UDynamicMeshComponent* InMesh);
	void Pose(const forma::Posture& Side, const forma::Frame& Frame, const forma::Params& P, const FFigureLook& Look);
	/// Every movement except the squat. Offset moves the posture from its own origin (ankle or hands) into the room.
	void PoseMove(forma::Move Move, const forma::Posture& Side, const forma::Frame& Frame, const forma::Params& P, const FFigureLook& Look, const FVector3f& Offset);
	/// Fingers around a bar, or the hand flat on the floor.
	void SetHands(forma::Move Move);
	FVector3f Bar() const { return BarAt; }              // centre of the bar, figure space
	/// Where extra weight sits: hanging from a belt, or flat on the upper back. Out: which way the plate faces.
	FVector3f Extra(forma::Move Move, FVector3f& Axis) const;
	double Height = 0, Weight = 0, OneRm = 0;             // of the exported person
	static FVector ToWorld(const FVector3f& P) { return FVector(P.Z * 100.f, -P.X * 100.f, P.Y * 100.f); }

private:
	void Skin();
	void SetArm(int32 K, const FVector3f& Shoulder, const FVector3f& Hand, const FVector3f& Pole, const FVector3f& Thumb, bool bFlat);
	UDynamicMeshComponent* Mesh = nullptr;
	float Scale = 1;
	TArray<FBoneFrame> Bind, Bone;
	TArray<FVector3f> Rest, Modelled, Paint, Now, Normal;
	TArray<FVector4f> Weights;
	TArray<uint8> Index4;
	TArray<uint32> Triangle;
	FVector3f BarAt = FVector3f::ZeroVector;
};
