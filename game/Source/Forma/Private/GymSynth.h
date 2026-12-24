// All sound of the prototype is computed here: breath, steel, rubber and a quiet room. No recordings.
#pragma once
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include <atomic>
#include "GymSynth.generated.h"

UCLASS()
class UGymSynth : public USynthComponent
{
	GENERATED_BODY()
public:
	std::atomic<float> Inhale{0}, Exhale{0}, Strain{0}, Loudness{1};
	void Metal(float Strength, float Pitch = 1);     // plates touching
	void Thud(float Strength);                        // the bar landing on the safeties

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* Out, int32 Count) override;

private:
	struct FMode { float Phase = 0, Step = 0, Level = 0, Fall = 1, Pan = 0; };
	void Ring(float Hz, float Level, float Seconds, float Pan);
	TArray<FMode> Modes;
	float Rate = 48000, In = 0, Ex = 0, Tight = 0, Low = 0, Band = 0, Low2 = 0, Band2 = 0, Room = 0, Noise = 0, Hum = 0, Gate = 0;
	uint32 Seed = 22222;
	float Random() { Seed = Seed * 1664525u + 1013904223u; return float(Seed >> 8) / 8388608.f - 1.f; }
};
