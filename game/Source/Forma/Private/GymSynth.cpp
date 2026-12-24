#include "GymSynth.h"

bool UGymSynth::Init(int32& SampleRate)
{
	NumChannels = 2;
	Rate = SampleRate > 0 ? SampleRate : 48000;
	return true;
}

void UGymSynth::Ring(float Hz, float Level, float Seconds, float Pan)
{
	if (Modes.Num() > 160) Modes.RemoveAt(0, Modes.Num() - 160);
	Modes.Add({0, 2 * PI * Hz / Rate, Level, FMath::Exp(-6.9f / (Seconds * Rate)), Pan});
}

void UGymSynth::Metal(float Strength, float Pitch)
{
	SynthCommand([this, Strength, Pitch]
	{
		// Uneven partials of a thick steel disc, slightly different every time.
		constexpr float Partial[] = {412, 893, 1387, 2130, 3016, 4275}, Share[] = {.5f, .9f, .7f, .5f, .3f, .16f};
		const float Pan = Random() * 0.5f;
		for (int32 I = 0; I < 6; ++I) Ring(Partial[I] * Pitch * (1 + 0.03f * Random()), 0.05f * Strength * Share[I], 0.34f / (1 + I * 0.55f), Pan);
		Noise = FMath::Max(Noise, 0.05f * Strength);
	});
}

void UGymSynth::Thud(float Strength)
{
	SynthCommand([this, Strength]
	{
		for (float Hz : {46.f, 71.f, 108.f}) Ring(Hz, 0.3f * Strength, 0.35f, 0);
		for (float Hz : {233.f, 517.f, 941.f, 1493.f, 2310.f}) Ring(Hz * (1 + 0.02f * Random()), 0.06f * Strength, 0.7f, Random() * 0.4f);
		Noise = FMath::Max(Noise, 0.4f * Strength);
	});
}

int32 UGymSynth::OnGenerateAudio(float* Out, int32 Count)
{
	const float Follow = 1 - FMath::Exp(-1 / (0.05f * Rate)), Fade = FMath::Exp(-1 / (0.018f * Rate)), Master = Loudness.load();
	const float WantIn = Inhale.load(), WantEx = Exhale.load(), WantTight = Strain.load();
	for (int32 I = 0; I + 1 < Count; I += 2)
	{
		In += (WantIn - In) * Follow; Ex += (WantEx - Ex) * Follow; Tight += (WantTight - Tight) * Follow;
		const float White = Random();
		// Breath: noise through two resonances, higher when breathing in.
		const float F1 = 2 * FMath::Sin(PI * (In > Ex ? 1500 : 820) / Rate), F2 = 2 * FMath::Sin(PI * (In > Ex ? 2900 : 1750) / Rate);
		Low += F1 * Band; Band += F1 * (White - Low - 0.55f * Band);
		Low2 += F2 * Band2; Band2 += F2 * (White - Low2 - 0.6f * Band2);
		Gate += 11.f / Rate; if (Gate > 1) Gate -= 1;
		const float Flutter = 1 - 0.55f * FMath::Clamp(Tight, 0.f, 1.f) * FMath::Abs(FMath::Sin(PI * Gate));
		const float Breath = (Band * 0.55f + Band2 * 0.3f) * (0.05f * In + 0.075f * Ex + 0.02f * Tight * Flutter);
		// The room: distant air and an exhaust fan.
		Room += (White - Room) * 0.012f; Hum += 2 * PI * 49 / Rate; if (Hum > 2 * PI) Hum -= 2 * PI;
		Noise *= Fade;
		float L = Breath + Room * 0.035f + FMath::Sin(Hum) * 0.0016f + White * Noise * 0.35f, R = L;
		for (FMode& M : Modes)
		{
			const float V = FMath::Sin(M.Phase) * M.Level;
			M.Phase += M.Step; if (M.Phase > 2 * PI) M.Phase -= 2 * PI;
			M.Level *= M.Fall;
			L += V * (1 - M.Pan); R += V * (1 + M.Pan);
		}
		Out[I] = FMath::Tanh(L * Master); Out[I + 1] = FMath::Tanh(R * Master);
	}
	Modes.RemoveAll([](const FMode& M) { return M.Level < 1e-5f; });
	return Count;
}
