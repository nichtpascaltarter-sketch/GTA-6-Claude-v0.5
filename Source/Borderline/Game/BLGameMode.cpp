#include "Game/BLGameMode.h"
#include "Game/BLPlayerController.h"
#include "Game/BLWalker.h"

ABLGameMode::ABLGameMode()
{
    DefaultPawnClass = ABLWalker::StaticClass();
    PlayerControllerClass = ABLPlayerController::StaticClass();
}
