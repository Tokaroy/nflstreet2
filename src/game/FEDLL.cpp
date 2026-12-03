#include "game/Module.h"
#include "game/MemPoolDesc.h"

extern "C" {
extern char lbl_800034A0[];

int MemInitHeap(MemPoolDesc_t *pObject);
int ChallengeGoalCheckMargin(int side, int limit, int flag);
int MemShutdownHeap(int id);
void MemSnapshotRestore(char *pStart, char *pEnd);
void MemSnapshotSave(char *pStart, char *pEnd);
}

static ModuleDependency sDependencies[] = { &gSys, 0 };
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
        MemSnapshotRestore(lbl_800034A0, (char *)ChallengeGoalCheckMargin);
        sShutdown = 0;
    }
    return 1;
}

/* Copies the code range lbl_800034A0-ChallengeGoalCheckMargin to ARAM, then passes record
   0x40 to MemInitHeap. */
int FEDLL::Shutdown()
{
    MemPoolDesc_t *pObject = MemPoolGetDesc(0x40);
    pObject->mUnknown10 = (char *)ChallengeGoalCheckMargin - lbl_800034A0;
    MemSnapshotSave(lbl_800034A0, (char *)ChallengeGoalCheckMargin);
    pObject->mUnknown10 = 0x209C0;
    MemInitHeap(pObject);
    sShutdown = 1;
    return 1;
}
