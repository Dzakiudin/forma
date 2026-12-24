#include "Barbell.h"
#include "Algo/Find.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Engine/StaticMesh.h"
#include "Figure.h"

using UE::Geometry::FDynamicMesh3;
using UE::Geometry::FIndex3i;

namespace
{
	int32 Key(double Kg) { return int32(FMath::RoundToInt(Kg * 100)); }
	// A solid steel shaft of 28 mm: E = 200 GPa, I = pi d^4 / 64. Textbook beam bending, clamped where the back holds it.
	constexpr double Stiffness = 200e9 * 3.0172e-8, Held = 0.18, Gravity = 9.80665, Damping = 0.07;
	constexpr double SleeveStart = 0.674, BarKg = 20, SleeveKg = 5;
	constexpr int32 Sides = 28;
	struct FKind { double Kg; float Thick; };
	constexpr FKind Kinds[] = {{25, .056f}, {20, .048f}, {15, .04f}, {10, .032f}, {5, .025f}, {2.5, .018f}, {1.25, .014f}};
}

TArray<double> FBarbell::PlatesFor(double Kg, bool bOnBody)
{
	TArray<double> Result;
	double Side = bOnBody ? Kg : (Kg - BarKg) / 2;
	for (const FKind& K : Kinds) while (Side >= K.Kg - 1e-6) { Result.Add(K.Kg); Side -= K.Kg; }
	return Result;
}

void FBarbell::Attach(AActor* Owner, USceneComponent* Root, UDynamicMeshComponent* InShaft)
{
	Actor = Owner; Base = Root; Shaft = InShaft;
	for (const FKind& K : Kinds)
	{
		const FString Name = FString::Printf(TEXT("SM_Plate_%d"), Key(K.Kg));
		Mesh.Add(Key(K.Kg), LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Gym/%s.%s"), *Name, *Name)));
	}
	Mesh.Add(0, LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gym/SM_Plate_Hidden.SM_Plate_Hidden")));
	// Outline along the bar: position, radius. Repeated positions give hard edges.
	TArray<FVector2f> Line;
	const auto Half = [&Line](float X, float R) { Line.Add({X, R}); };
	for (int32 I = 0; I <= 24; ++I) Half(I * 0.647f / 24, 0.014f);
	for (const FVector2f& P : {FVector2f(.647f, .014f), FVector2f(.647f, .036f), FVector2f(.65f, .04f), FVector2f(.65f, .04f), FVector2f(.67f, .04f), FVector2f(.67f, .04f), FVector2f(.673f, .036f), FVector2f(.673f, .025f), FVector2f(.673f, .025f)}) Line.Add(P);
	for (int32 I = 1; I <= 8; ++I) Half(.673f + I * .4f / 8, .025f);
	for (const FVector2f& P : {FVector2f(1.073f, .025f), FVector2f(1.08f, .02f), FVector2f(1.08f, .02f), FVector2f(1.08f, .0005f)}) Line.Add(P);
	TArray<FVector2f> Whole;
	for (int32 I = Line.Num() - 1; I > 0; --I) Whole.Add({-Line[I].X, Line[I].Y});
	Whole.Append(Line);
	FDynamicMesh3 M;
	M.EnableAttributes();
	auto* N = M.Attributes()->PrimaryNormals();
	auto* UV = M.Attributes()->PrimaryUV();
	for (int32 I = 0; I < Whole.Num(); ++I)
	{
		// Slope of the outline; at a repeated point each copy takes the side it belongs to.
		const int32 Prev = I > 0 && !Whole[I - 1].Equals(Whole[I], 1e-6f) ? I - 1 : I, Next = I + 1 < Whole.Num() && !Whole[I + 1].Equals(Whole[I], 1e-6f) ? I + 1 : I;
		const FVector2f D = (Whole[Next] - Whole[Prev]).GetSafeNormal();
		for (int32 K = 0; K <= Sides; ++K)
		{
			const float A = 2 * PI * K / Sides, C = FMath::Cos(A), S = FMath::Sin(A);
			Shape.Add({Whole[I].X, Whole[I].Y * C, Whole[I].Y * S});
			M.AppendVertex(FFigure::ToWorld(Shape.Last()));
			const FVector Dir = FFigure::ToWorld({-D.Y, D.X * C, D.X * S}) / 100;
			N->AppendElement(FVector3f(Dir));
			UV->AppendElement(FVector2f(Whole[I].X * 8, float(K) / Sides));
		}
	}
	for (int32 I = 0; I + 1 < Whole.Num(); ++I)
	{
		if (Whole[I].Equals(Whole[I + 1], 1e-6f)) continue;
		for (int32 K = 0; K < Sides; ++K)
		{
			const int32 A = I * (Sides + 1) + K, B = A + Sides + 1;
			for (const FIndex3i& T : {FIndex3i(A, A + 1, B), FIndex3i(A + 1, B + 1, B)}) { const int32 Id = M.AppendTriangle(T); if (Id >= 0) { N->SetTriangle(Id, T); UV->SetTriangle(Id, T); } }
		}
	}
	Shaft->SetTangentsType(EDynamicMeshComponentTangentsMode::NoTangents);
	Shaft->SetMesh(MoveTemp(M));
}

void FBarbell::Load(double Kg, bool bHidden, bool bOnBody)
{
	Shaft->SetVisibility(!bOnBody);
	for (FPlate& P : Plates) P.Part->DestroyComponent();
	Plates.Reset();
	const TArray<double> Real = PlatesFor(Kg, bOnBody);
	EndMass = SleeveKg;
	double Moment = SleeveKg * 0.87, X = SleeveStart;
	for (double K : Real)
	{
		const FKind* Kind = Algo::FindByPredicate(Kinds, [K](const FKind& Q) { return Q.Kg == K; });
		Moment += K * (X + Kind->Thick / 2); X += Kind->Thick + 0.0015; EndMass += K;
	}
	LoadAt = Moment / EndMass;
	const TArray<double> Shown = bHidden ? TArray<double>{0, 0, 0} : Real;
	X = bOnBody ? 0 : SleeveStart;
	for (double K : Shown)
	{
		const FKind* Kind = Algo::FindByPredicate(Kinds, [K](const FKind& Q) { return Q.Kg == K; });
		const float Thick = Kind ? Kind->Thick : 0.06f;
		for (float Side : {1.f, -1.f})
		{
			if (bOnBody && Side < 0) continue;
			auto* Part = NewObject<UStaticMeshComponent>(Actor);
			Part->SetStaticMesh(Mesh.FindRef(Key(K)));
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetupAttachment(Base);
			Part->RegisterComponent();
			Plates.Add({Part, Side * float(X + Thick / 2)});
		}
		X += Thick + 0.0015;
	}
	const double L = LoadAt - Held;
	Deflection = EndMass * Gravity * L * L * L / (3 * Stiffness);
	Speed = 0;
}

void FBarbell::Step(double Seconds, double Acceleration)
{
	const double L = LoadAt - Held, Spring = 3 * Stiffness / (L * L * L) / EndMass, Rest = Gravity / Spring;
	Speed += (Spring * (Rest - Deflection) - 2 * Damping * FMath::Sqrt(Spring) * Speed + Acceleration) * Seconds;
	Deflection += Speed * Seconds;
}

float FBarbell::Curve(float X, float* Slope) const
{
	const double L = LoadAt - Held, U = FMath::Max(0.0, FMath::Abs(X) - Held), K = Deflection / (2 * L * L * L), Sign = X < 0 ? -1 : 1;
	const double End = FMath::Min(U, L);
	if (Slope) *Slope = Sign * K * (6 * L * End - 3 * End * End);
	return K * End * End * (3 * L - End) + (U - End) * K * 3 * L * L;
}

void FBarbell::Place(const FVector3f& Centre, float Twist, float Tilt)
{
	const FVector3f Across(FMath::Cos(Twist), Tilt, FMath::Sin(Twist)), Front(-FMath::Sin(Twist), 0, FMath::Cos(Twist));
	const auto At = [&](const FVector3f& P) { return Centre + Across * P.X + FVector3f(0, P.Y - Curve(P.X, nullptr), 0) + Front * P.Z; };
	FDynamicMesh3& M = *Shaft->GetMesh();
	for (int32 I = 0; I < Shape.Num(); ++I) M.SetVertex(I, FFigure::ToWorld(At(Shape[I])), false);
	Shaft->FastNotifyPositionsUpdated(false, false, false);
	for (const FPlate& P : Plates)
	{
		float Slope = 0;
		Curve(P.X, &Slope);
		// The plate's own axis runs along the bar.
		const FVector Axis = FFigure::ToWorld((Across - FVector3f(0, Slope, 0)).GetSafeNormal()) / 100 * (P.X < 0 ? -1 : 1);
		P.Part->SetRelativeLocationAndRotation(FFigure::ToWorld(At({P.X, 0, 0})), FRotationMatrix::MakeFromZX(Axis, FVector::UpVector).Rotator());
	}
}

void FBarbell::PlaceOnBody(const FVector3f& At, const FVector3f& Axis)
{
	const FVector Way = FFigure::ToWorld(Axis) / 100;
	for (const FPlate& P : Plates) P.Part->SetRelativeLocationAndRotation(FFigure::ToWorld(At - Axis * P.X), FRotationMatrix::MakeFromZX(Way, FMath::Abs(Way.Z) > 0.9 ? FVector::ForwardVector : FVector::UpVector).Rotator());
}
