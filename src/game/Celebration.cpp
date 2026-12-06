#include "game/GameState.h"
#include "game/GameModules.h"
#include "game/InGameModules.h"

extern "C" {
void CelebrationBlocksInit(void *);
void CelebrationBlocksShutdown(void);
}

static ModuleDependency sDependencies[] = { GetGameState(), GetAnimData(), GetAnimScriptMan(), 0 };
static ModuleDependency sLinks[] = { GetAnmsCelebration(), 0 };
Celebration gCelebration;

ModuleDependency *Celebration::GetDependencies() { return sDependencies; }
ModuleDependency *Celebration::GetLinks() { return sLinks; }
const char *Celebration::GetName() { return "Celebration"; }

int Celebration::Init()
{
    CelebrationBlocksInit(gAnimData.GetArchive());
    return 1;
}

int Celebration::Shutdown()
{
    CelebrationBlocksShutdown();
    return 1;
}
