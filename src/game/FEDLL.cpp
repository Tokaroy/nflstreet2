#include "game/Module.h"
#include "game/MemPoolDesc.h"

extern "C" {
void MemCardAllocateIOBuffer(void);

int MemInitHeap(MemPoolDesc_t *pObject);
int ChallengeGoalCheckMargin(int side, int limit, int flag);
int MemShutdownHeap(int id);
void MemSnapshotRestore(char *pStart, char *pEnd);
void MemSnapshotSave(char *pStart, char *pEnd);
}

static ModuleDependency sDependencies[] = { GetSys(), 0 };
FEDLL gFEDLL;
static unsigned char sShutdown = 0;

ModuleDependency *FEDLL::GetDependencies() { return sDependencies; }
ModuleDependency *FEDLL::GetLinks() { return 0; }
const char *FEDLL::GetName() { return "FEDLL"; }

/* After a Shutdown: withdraws record 0x40 and restores the code range from ARAM. */
int FEDLL::Init()
{
    if (sShutdown) {
        MemShutdownHeap(0x40);
        MemSnapshotRestore((char *)MemCardAllocateIOBuffer, (char *)ChallengeGoalCheckMargin);
        sShutdown = 0;
    }
    return 1;
}

/* Copies the code range MemCardAllocateIOBuffer-ChallengeGoalCheckMargin to ARAM, then passes
   record 0x40 to MemInitHeap. */
int FEDLL::Shutdown()
{
    MemPoolDesc_t *pObject = MemPoolGetDesc(0x40);
    pObject->mUnknown10 = (char *)ChallengeGoalCheckMargin - (char *)MemCardAllocateIOBuffer;
    MemSnapshotSave((char *)MemCardAllocateIOBuffer, (char *)ChallengeGoalCheckMargin);
    pObject->mUnknown10 = 0x209C0;
    MemInitHeap(pObject);
    sShutdown = 1;
    return 1;
}
