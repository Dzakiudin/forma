#include "LiftGameMode.h"
#include "LiftPawn.h"

ALiftGameMode::ALiftGameMode() { DefaultPawnClass = ALiftPawn::StaticClass(); HUDClass = nullptr; }
