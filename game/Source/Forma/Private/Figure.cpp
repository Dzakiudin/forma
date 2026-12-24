#include "Figure.h"
#include "Async/ParallelFor.h"
#include "Components/DynamicMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using UE::Geometry::FDynamicMesh3;
using UE::Geometry::FIndex3i;

namespace
{
	enum EBone { Pelvis, Chest, Head, ArmL, ForearmL, ArmR, ForearmR, ThighL, CalfL, FootL, ThighR, CalfR, FootR };
	// Points of the figure as modelled in lab/src/three/body.ts, metres at 175 cm.
	constexpr float HipHeight = 0.93f, AnkleHeight = 0.08f, BarHeight = 1.46f, BarBehind = 0.105f, NeckHeight = 1.53f;
	constexpr float StanceHalf = 0.185f, ToesOut = 0.384f, GripHalf = 0.43f;

	FBoneFrame Between(const FVector3f& From, const FVector3f& To, const FVector3f& Front, float Stretch = 1)
	{
		FBoneFrame F;
		const FVector3f Y = (To - From).GetSafeNormal();
		F.X = FVector3f::CrossProduct(Y, Front).GetSafeNormal();
		F.Z = FVector3f::CrossProduct(F.X, Y);
		F.Y = Y * Stretch;
		F.P = From;
		return F;
	}
	/// The joint between two segments of fixed length; Pole says which way it bends.
	FVector3f Bend(const FVector3f& A, const FVector3f& C, float L1, float L2, const FVector3f& Pole)
	{
		FVector3f Along = C - A;
		const float D = FMath::Min(Along.Size(), (L1 + L2) * 0.9995f);
		Along.Normalize();
		const float X = (L1 * L1 - L2 * L2 + D * D) / (2 * D), H = FMath::Sqrt(FMath::Max(0.f, L1 * L1 - X * X));
		const FVector3f Side = (Pole - Along * FVector3f::DotProduct(Pole, Along)).GetSafeNormal();
		return A + Along * X + Side * H;
	}
	// The hand along the forearm, measured on the figure in metres at 178 cm: knuckles, wrist, and the middle of a gripped bar in front of the palm.
	constexpr float Knuckle = 0.32f, Wrist = 0.235f, GripDepth = 0.032f, WristTurn = 0.024f, FlatHand = 0.247f, ShoulderHeight = 1.43f;
	/// How the screen fills in what a side view leaves open: feet, knees and elbows sideways, and the head.
	struct FStyle { float Feet, Knees, Out, HeadShare; FVector3f Elbow; };
	FStyle StyleOf(forma::Move Move)
	{
		switch (Move)
		{
		case forma::Move::deadlift: return {.115f, .125f, .2f, .55f, {.3f, 0, -1}};
		case forma::Move::bench_press: return {.27f, .24f, .35f, 1.f, {.95f, -1, .45f}};
		case forma::Move::overhead_press: return {.13f, .12f, .2f, .3f, {.35f, -1, .3f}};
		case forma::Move::row: return {.13f, .14f, .2f, .6f, {.4f, 1, -.7f}};
		case forma::Move::pull_up: return {.05f, .1f, 0, .2f, {.8f, -1, .1f}};
		case forma::Move::push_up: return {.1f, .1f, 0, .88f, {.7f, .35f, -1}};
		case forma::Move::dip: return {.05f, .1f, 0, .4f, {.2f, .2f, -1}};
		default: return {.185f, .2f, .384f, .35f, {.25f, -1, -.45f}};
		}
	}
	float Shake(float Time, float Seed) { return FMath::PerlinNoise1D(Time * 9.f + Seed * 17.3f) + 0.5f * FMath::PerlinNoise1D(Time * 19.f + Seed * 5.1f); }
}

bool FFigure::Load()
{
	TArray<uint8> File;
	if (!FFileHelper::LoadFileToArray(File, *(FPaths::ProjectContentDir() / TEXT("Data/figure.bin"))) || File.Num() < 48 || FMemory::Memcmp(File.GetData(), "FRM1", 4) != 0) return false;
	int32 Head[3];
	double Person[4];
	FMemory::Memcpy(Head, File.GetData() + 4, sizeof(Head));
	FMemory::Memcpy(Person, File.GetData() + 16, sizeof(Person));
	const int64 N = Head[0], T = Head[1], B = Head[2];
	if (N <= 0 || T <= 0 || B != FootR + 1 || File.Num() != 48 + B * 48 + N * (12 + 12 + 16 + 4) + T * 4) return false;
	Scale = Person[0]; Height = Person[1]; Weight = Person[2]; OneRm = Person[3];
	const uint8* At = File.GetData() + 48;
	const auto Read = [&At](auto& Array, int64 Count) { Array.SetNumUninitialized(Count); FMemory::Memcpy(Array.GetData(), At, Count * Array.GetTypeSize()); At += Count * Array.GetTypeSize(); };
	Read(Bind, B); Read(Rest, N); Read(Paint, N); Read(Weights, N); Read(Index4, N * 4); Read(Triangle, T);
	for (uint32 I : Triangle) if (I >= uint32(N)) return false;
	for (uint8 I : Index4) if (I >= B) return false;
	Bone = Bind; Now = Rest; Modelled = Rest; Normal.SetNumZeroed(N);
	return true;
}

void FFigure::Attach(UDynamicMeshComponent* InMesh)
{
	Mesh = InMesh;
	FDynamicMesh3 M;
	M.EnableAttributes();
	M.Attributes()->SetNumUVLayers(2);
	auto* Normals = M.Attributes()->PrimaryNormals();
	auto* A = M.Attributes()->GetUVLayer(0);
	auto* B = M.Attributes()->GetUVLayer(1);
	for (int32 I = 0; I < Rest.Num(); ++I)
	{
		M.AppendVertex(ToWorld(Rest[I]));
		Normals->AppendElement(FVector3f::UpVector);
		A->AppendElement(FVector2f(Paint[I].X, Paint[I].Y));      // where on the body, for painting clothes
		B->AppendElement(FVector2f(Paint[I].Z, 0));
	}
	for (int32 I = 0; I < Triangle.Num(); I += 3)
	{
		const FIndex3i Tri(Triangle[I], Triangle[I + 1], Triangle[I + 2]);
		const int32 Id = M.AppendTriangle(Tri);
		if (Id < 0) continue;
		Normals->SetTriangle(Id, Tri); A->SetTriangle(Id, Tri); B->SetTriangle(Id, Tri);
	}
	Mesh->SetTangentsType(EDynamicMeshComponentTangentsMode::NoTangents);
	Mesh->SetMesh(MoveTemp(M));
}

void FFigure::Pose(const forma::Posture& Side, const forma::Frame& Frame, const forma::Params& P, const FFigureLook& Look)
{
	const float S = Scale, H = Frame.height_cm / 100, Jitter = 0.0045f * Look.Tremor;
	const float BackLength = H * P.lift_back_share * Frame.shape.back;
	// Stretch the trunk so that hip and bar are exactly as far apart as in the simulation.
	const float Behind = BarBehind * S, Up = FMath::Sqrt(FMath::Max(0.01f, BackLength * BackLength - Behind * Behind)), Trunk = Up / ((BarHeight - HipHeight) * S);
	const float Lean = FMath::Atan2(float(Side.trunk_sin), float(Side.trunk_cos)) + FMath::Atan2(Behind, Up) + 0.02f * Look.Tremor * Shake(Look.Time, 3);
	const float Yaw = Look.Twist, SinL = FMath::Sin(Lean), CosL = FMath::Cos(Lean);
	const FVector3f Hip(Jitter * Shake(Look.Time, 1), Side.hip_y + AnkleHeight * S + Jitter * 0.6f * Shake(Look.Time, 2), Side.hip_x);
	const FVector3f Across(FMath::Cos(Yaw), 0, FMath::Sin(Yaw)), Upward(0, CosL, SinL), Forward = FVector3f::CrossProduct(Across, Upward).GetSafeNormal();
	const auto Torso = [&](float X, float Y, float Z) { return Hip + Across * (X * S) + Upward * ((Y - HipHeight) * S * Trunk) + Forward * (Z * S); };
	const float Air = 1 + 0.02f * Look.Breath;

	Bone[Pelvis] = Between(Torso(0, HipHeight, 0), Torso(0, 1.15f, 0), Forward, Trunk);
	Bone[Chest] = Between(Torso(0, 1.12f, 0), Torso(0, 1.45f, 0), Forward, Trunk);
	Bone[Chest].X *= Air; Bone[Chest].Z *= 1 + 0.045f * Look.Breath;
	const float Nod = Lean * 0.35f;
	const FVector3f Neck = Torso(0, NeckHeight, -0.01f), Skull(0, FMath::Cos(Nod), FMath::Sin(Nod));
	Bone[Head] = Between(Neck, Neck + Skull, FVector3f(0, -Skull.Z, Skull.Y));
	BarAt = Torso(0, BarHeight, -BarBehind);

	const float Shank = H * P.lift_shank_share * Frame.shape.shank, Thigh = H * P.lift_thigh_share * Frame.shape.thigh;
	for (int32 K = 0; K < 2; ++K)
	{
		const float C = K == 0 ? 1.f : -1.f;
		const int32 Leg = K == 0 ? ThighL : ThighR, Arm = K == 0 ? ArmL : ArmR;
		const float HipHalf = FMath::Abs(Bind[Leg].P.X), ShoulderHalf = FMath::Abs(Bind[Arm].P.X) / S;
		const FVector3f Socket = Hip + Across * (HipHalf * C), Ankle(((StanceHalf - 0.095f) * S + HipHalf) * C, AnkleHeight * S, 0), Toe(FMath::Sin(ToesOut) * C, 0, FMath::Cos(ToesOut));
		// The simulation is flat; with the feet apart the legs reach a little further.
		const float Reach = FMath::Max(1.f, (Socket - Ankle).Size() / ((Shank + Thigh) * 0.999f));
		const FVector3f Knee = Bend(Ankle, Socket, Shank * Reach, Thigh * Reach, Toe) + FVector3f(Jitter * Shake(Look.Time, 5 + C), 0, 0);
		const float ThighRest = (Bind[Leg].P - Bind[Leg + 1].P).Size(), ShankRest = (Bind[Leg + 1].P - Bind[Leg + 2].P).Size();
		Bone[Leg] = Between(Socket, Knee, Toe, (Socket - Knee).Size() / ThighRest);
		Bone[Leg + 1] = Between(Knee, Ankle, Toe, (Knee - Ankle).Size() / ShankRest);
		Bone[Leg + 2] = Between(Ankle, FVector3f(Ankle.X, 0, Ankle.Z), Toe);

		SetArm(K, Torso(ShoulderHalf * C, 1.43f, -0.01f), BarAt + Across * (GripHalf * S * C), FVector3f(0.25f * C, -1, -0.45f), Across * -C, false);
	}
	Skin();
}

void FFigure::SetHands(forma::Move Move)
{
	Rest = Modelled;
	for (int32 V = 0; V < Rest.Num(); ++V) for (int32 K = 0; K < 4; ++K)
	{
		const int32 B = Index4[4 * V + K];
		if (Weights[V][K] < 0.9f || (B != ForearmL && B != ForearmR)) continue;
		const FBoneFrame& F = Bind[B];
		const FVector3f D = Modelled[V] - F.P;
		const float Side = B == ForearmL ? 1.f : -1.f;
		float X = FVector3f::DotProduct(D, F.X) * Side, Y = FVector3f::DotProduct(D, F.Y), Z = FVector3f::DotProduct(D, F.Z);      // X: out of the palm, Z: towards the thumb
		if (Move == forma::Move::push_up)
		{
			if (Y <= Wrist) continue;
			const float Turn = FMath::Min((Y - Wrist) / WristTurn, PI / 2), Far = WristTurn + X, Past = Y - Wrist - Turn * WristTurn;
			Y = Wrist + Far * FMath::Sin(Turn) + Past * FMath::Cos(Turn); X = -(WristTurn - Far * FMath::Cos(Turn) + Past * FMath::Sin(Turn));
		}
		else
		{
			if (Z > 0.034f && Y > 0.25f) { const float Turn = (Z - 0.034f) / 0.02f, Far = 0.026f - X; Z = 0.034f + Far * FMath::Sin(Turn); X = 0.026f - Far * FMath::Cos(Turn); }
			else if (Y > Knuckle) { const float Turn = (Y - Knuckle) / GripDepth, Far = GripDepth - X; Y = Knuckle + Far * FMath::Sin(Turn); X = GripDepth - Far * FMath::Cos(Turn); }
		}
		Rest[V] = F.P + F.X * (X * Side) + F.Y * Y + F.Z * Z;
	}
}

FVector3f FFigure::Extra(forma::Move Move, FVector3f& Axis) const
{
	const FBoneFrame &Hips = Bone[Pelvis], &Back = Bone[Chest];
	if (Move == forma::Move::push_up) { Axis = Back.Z.GetSafeNormal(); return Back.P + Back.Y * 0.16f - Axis * 0.135f; }
	Axis = FVector3f(0, 0, 1);
	return Hips.P + FVector3f(0, -0.42f, 0.2f);
}

void FFigure::SetArm(int32 K, const FVector3f& Shoulder, const FVector3f& Hand, const FVector3f& Pole, const FVector3f& Thumb, bool bFlat)
{
	const int32 Arm = K == 0 ? ArmL : ArmR;
	const float C = K == 0 ? 1.f : -1.f, Upper = (Bind[Arm].P - Bind[Arm + 1].P).Size(), Lower = bFlat ? FlatHand : FMath::Sqrt(Knuckle * Knuckle + GripDepth * GripDepth);
	const float Reach = FMath::Max(1.f, (Hand - Shoulder).Size() / ((Upper + Lower) * 0.999f));
	const FVector3f Elbow = Bend(Shoulder, Hand, Upper * Reach, Lower * Reach, Pole), Along = (Hand - Elbow).GetSafeNormal();
	const FVector3f Palm = FVector3f::CrossProduct(Along, Thumb).GetSafeNormal() * C;
	const float Aside = bFlat ? 0.f : FMath::Atan(GripDepth / Knuckle);      // the bar lies in front of the palm, not inside the hand
	Bone[Arm] = Between(Shoulder, Elbow, Thumb, Reach);
	Bone[Arm + 1] = Between(Elbow, Elbow + Along * FMath::Cos(Aside) - Palm * FMath::Sin(Aside), Thumb, Reach);
}

void FFigure::PoseMove(forma::Move Move, const forma::Posture& Side, const forma::Frame& Frame, const forma::Params& P, const FFigureLook& Look, const FVector3f& Offset)
{
	const FStyle Style = StyleOf(Move);
	const forma::MoveInfo& Info = forma::kMove[int32(Move)];
	const float S = Scale, H = Frame.height_cm / 100, Jitter = 0.0045f * Look.Tremor, Air = 1 + 0.02f * Look.Breath;
	const auto Flat = [&Offset](double X, double Y) { return Offset + FVector3f(0, float(Y), float(X)); };
	const FVector3f Quiver(Jitter * Shake(Look.Time, 1), Jitter * 0.6f * Shake(Look.Time, 2), 0);
	const FVector3f Hip = Flat(Side.hip_x, Side.hip_y) + Quiver, Neckline = Flat(Side.shoulder_x, Side.shoulder_y) + Quiver, Across(1, 0, 0);
	const FVector3f Upward = (Neckline - Hip).GetSafeNormal(), Forward = FVector3f::CrossProduct(Across, Upward);
	const float Trunk = (Neckline - Hip).Size() / ((ShoulderHeight - HipHeight) * S);
	const auto Torso = [&](float X, float Y, float Z) { return Hip + Across * (X * S) + Upward * ((Y - HipHeight) * S * Trunk) + Forward * (Z * S); };
	Bone[Pelvis] = Between(Torso(0, HipHeight, 0), Torso(0, 1.15f, 0), Forward, Trunk);
	Bone[Chest] = Between(Torso(0, 1.12f, 0), Torso(0, 1.45f, 0), Forward, Trunk);
	Bone[Chest].X *= Air; Bone[Chest].Z *= 1 + 0.045f * Look.Breath;
	const float Nod = FMath::Atan2(Upward.Z, Upward.Y) * Style.HeadShare;
	const FVector3f Neck = Torso(0, NeckHeight, -0.01f), Skull(0, FMath::Cos(Nod), FMath::Sin(Nod));
	Bone[Head] = Between(Neck, Neck + Skull, FVector3f(0, -Skull.Z, Skull.Y));

	const FVector3f Turned(FMath::Cos(Look.Twist), 0, FMath::Sin(Look.Twist));
	BarAt = Flat(Side.bar_x, Side.bar_y);
	const bool bFlat = Move == forma::Move::push_up, bInward = Move == forma::Move::dip;
	for (int32 K = 0; K < 2; ++K)
	{
		const float C = K == 0 ? 1.f : -1.f;
		const int32 Leg = K == 0 ? ThighL : ThighR, Arm = K == 0 ? ArmL : ArmR;
		const FVector3f Socket = Hip + Across * (FMath::Abs(Bind[Leg].P.X) * C);
		FVector3f Knee = Flat(Side.knee_x, Side.knee_y), Ankle = Flat(Side.ankle_x, Side.ankle_y);
		Knee.X += (Style.Knees * S + Jitter * Shake(Look.Time, 5 + C)) * C; Ankle.X += Style.Feet * S * C;
		const FVector3f Down = (Ankle - Knee).GetSafeNormal(), Shin(0, Down.Z, -Down.Y);
		FVector3f Toe(FMath::Sin(Style.Out) * C, 0, FMath::Cos(Style.Out)), Sole(0, -1, 0);
		if (Info.support == forma::Support::floor) { Toe = FVector3f(0, -0.94f, 0.34f); Sole = FVector3f(0, -0.34f, -0.94f); }
		if (Info.support == forma::Support::hands) { Toe = (Shin * 0.75f + Down * 0.66f).GetSafeNormal(); Sole = (Down * 0.75f - Shin * 0.66f).GetSafeNormal(); }
		const FVector3f KneeFront = Info.support == forma::Support::feet || Info.support == forma::Support::bench ? Toe : Shin;
		const float ThighRest = (Bind[Leg].P - Bind[Leg + 1].P).Size(), ShankRest = (Bind[Leg + 1].P - Bind[Leg + 2].P).Size();
		// Thigh and shin share one front, or the knee would twist.
		const FVector3f Thigh = (Knee - Socket).GetSafeNormal(), Front = Info.support == forma::Support::bench ? FVector3f(0.2f * C, 1, 0.6f) : KneeFront;
		Bone[Leg] = Between(Socket, Knee, FMath::Abs(FVector3f::DotProduct(Thigh, Front.GetSafeNormal())) > 0.97f ? Forward : Front, (Socket - Knee).Size() / ThighRest);
		Bone[Leg + 1] = Between(Knee, Ankle, KneeFront, (Knee - Ankle).Size() / ShankRest);
		Bone[Leg + 2] = Between(Ankle, Ankle + Sole, Toe);

		const FVector3f Shoulder = Torso(FMath::Abs(Bind[Arm].P.X) / S * C, ShoulderHeight, 0);
		const FVector3f Hand = BarAt + Turned * (float(Info.grip) * H * C);
		// The thumb lies along the bar: towards the other hand, or forward on parallel bars.
		SetArm(K, Shoulder, Hand, FVector3f(Style.Elbow.X * C, Style.Elbow.Y, Style.Elbow.Z), bInward ? FVector3f(0, 0, 1) : Turned * -C, bFlat);
	}
	Skin();
}

void FFigure::Skin()
{
	struct FMove { FVector3f X, Y, Z, P; };
	TArray<FMove, TInlineAllocator<16>> Move;
	for (int32 B = 0; B < Bone.Num(); ++B)
	{
		// Bone frame times the inverse of the rest frame; rest axes are orthonormal.
		const FBoneFrame &R = Bind[B], &F = Bone[B];
		const auto Column = [&](int32 I) { return F.X * R.X[I] + F.Y * R.Y[I] + F.Z * R.Z[I]; };
		FMove M{Column(0), Column(1), Column(2), F.P};
		M.P -= M.X * R.P.X + M.Y * R.P.Y + M.Z * R.P.Z;
		Move.Add(M);
	}
	ParallelFor(TEXT("FormaSkin"), Rest.Num(), 1024, [&](int32 V)
	{
		FVector3f Sum = FVector3f::ZeroVector;
		for (int32 K = 0; K < 4; ++K)
		{
			const float W = Weights[V][K];
			if (W <= 0) continue;
			const FMove& M = Move[Index4[4 * V + K]];
			Sum += (M.X * Rest[V].X + M.Y * Rest[V].Y + M.Z * Rest[V].Z + M.P) * W;
		}
		Sum.Y = FMath::Max(0.f, Sum.Y);
		Now[V] = Sum;
	});
	FMemory::Memzero(Normal.GetData(), Normal.Num() * sizeof(FVector3f));
	for (int32 I = 0; I < Triangle.Num(); I += 3)
	{
		const uint32 A = Triangle[I], B = Triangle[I + 1], C = Triangle[I + 2];
		const FVector3f N = FVector3f::CrossProduct(Now[B] - Now[A], Now[C] - Now[A]);
		Normal[A] += N; Normal[B] += N; Normal[C] += N;
	}
	if (!Mesh) return;
	FDynamicMesh3& M = *Mesh->GetMesh();
	auto* Normals = M.Attributes()->PrimaryNormals();
	for (int32 V = 0; V < Now.Num(); ++V)
	{
		const FVector3f N = Normal[V].GetSafeNormal();
		M.SetVertex(V, ToWorld(Now[V]), false);
		Normals->SetElement(V, FVector3f(N.Z, -N.X, N.Y));
	}
	Mesh->FastNotifyPositionsUpdated(true, false, false);
}
