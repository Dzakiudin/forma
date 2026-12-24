// A 20 kg bar that bends under its load, with plates that follow the bend.
#pragma once
#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UDynamicMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

class FBarbell
{
public:
	void Attach(AActor* Owner, USceneComponent* Root, UDynamicMeshComponent* InShaft);
	/// Hidden: every load looks the same, for the blind test.
	void Load(double Kg, bool bHidden, bool bOnBody = false);
	/// Extra weight on the body: the same plates, stacked face to face.
	void PlaceOnBody(const FVector3f& At, const FVector3f& Axis);
	/// One simulation step: the ends lag behind when the middle changes speed.
	void Step(double Seconds, double Acceleration);
	void Place(const FVector3f& Centre, float Twist, float Tilt);
	float Bend() const { return Deflection; }           // metres at the plates
	static TArray<double> PlatesFor(double Kg, bool bOnBody = false);         // one side, heaviest first

private:
	float Curve(float X, float* Slope) const;
	struct FPlate { UStaticMeshComponent* Part = nullptr; float X = 0; };
	TArray<FPlate> Plates;
	TArray<FVector3f> Shape;
	TMap<int32, UStaticMesh*> Mesh;
	AActor* Actor = nullptr;
	USceneComponent* Base = nullptr;
	UDynamicMeshComponent* Shaft = nullptr;
	double EndMass = 5, LoadAt = 0.85, Deflection = 0, Speed = 0;
};
