// The game must compute exactly what the tested core computes.
#include "lift_fingerprint.hpp"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFormaCoreFingerprint, "Forma.Core.Fingerprint", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FFormaCoreFingerprint::RunTest(const FString&)
{
	const uint64 Now = forma::lift_fingerprint(forma::Params{});
	return TestTrue(FString::Printf(TEXT("Fixed squat gives %016llx, expected %016llx"), Now, uint64(forma::kLiftFingerprint)), Now == forma::kLiftFingerprint);
}
#endif
