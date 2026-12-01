/* The three pass icons shown above the players the ball can be passed to. */

#include "game/PassIconObj.h"
#include "game/PlayBookGetPlay.h"
#include "game/PlyrStateQueueFind.h"
#include "game/Object_80039F5C.h"
#include "game/GamePlayGetMode.h"

extern "C" {
void *PassIconStateGetFlags(int value);
int AssignIsBlockBeforeRoute(State_80039F5C *pState);
int AssignIsPlayType14(void);
int PlayBookGetReceiver(int team, int index, unsigned char *pOut);
int ScrmGetOffenseTeam(void);
int ScrmIsFieldFlipped(void);
int FieldGetStaticsArchive(void);
}

static float _PassIcon_fHeight = 2.5f;
static unsigned char _PassIcon_DefaultSlots[3] = { 2, 1, 3 };
static PassIconObj_t *_PassIcon_pIcons[3];

extern "C" {

static int _PassIconIsEligible(Object_80039F5C *pPlayer)
{
    int result = 1;
    unsigned char i;

    if (pPlayer != 0) {
        switch (pPlayer->mpState->mId) {
        case 10:
        case 11:
        case 31:
        case 32:
        case 33:
        case 47:
            result = 0;
            break;
        default:
            result = AssignIsBlockBeforeRoute(pPlayer->mpState) == 0;
            break;
        }
        if (result) {
            for (i = 0; i < 7 && result; i++) {
                Object_80039F5C *pOther = PlyrGet(1, i);
                if (pOther != 0) {
                    PlayBookPlay_t *pRecord = PlayBookGetPlay(ScrmGetOffenseTeam());
                    void *pResult = PlayAlignGetRoute(pRecord, ScrmGetOffenseTeam(), i);
                    if (PlyrStateQueueFind(0, pResult, 0x12, 0xFFFF) != 0xFFFF && pPlayer == pOther
                        && pPlayer->mUnknown2914 == 0) {
                        result = 0;
                    }
                }
            }
        }
    }
    return result;
}

void PassIconsCreate(void *pOwner)
{
    unsigned char i;

    PassIconObjRegister(pOwner);
    for (i = 0; i < 3; i++) {
        _PassIcon_pIcons[i] = PassIconObjNew(pOwner, i, FieldGetStaticsArchive(), i + 1);
    }
}

void PassIconsDestroy(void *pOwner)
{
    unsigned char i;

    for (i = 0; i < 3; i++) {
        PassIconObjDelete(pOwner, _PassIcon_pIcons[i]);
    }
    PassIconObjUnregister();
}

void PassIconsShow(int mode)
{
    unsigned char *pFlags = (unsigned char *)PassIconStateGetFlags(0);

    *pFlags |= 1;
    if (mode == 1) {
        *pFlags |= 4;
    }
}

void PassIconsHide(void)
{
    int mode = GamePlayGetMode();
    unsigned char *pFlags = (unsigned char *)PassIconStateGetFlags(0);

    if (mode == 3 && (*pFlags & 1)) {
        *pFlags |= 2;
    }
    *pFlags &= ~0xD;
}

int PassIconsAreShown(void)
{
    return *(unsigned char *)PassIconStateGetFlags(0) & 1;
}

int PassIconsAreLocked(void)
{
    return (*(unsigned char *)PassIconStateGetFlags(0) >> 2) & 1;
}

int PassIconGetSlot(int index, int force)
{
    Object_80039F5C *pPlayer = 0;
    unsigned char *pFlags = (unsigned char *)PassIconStateGetFlags(0);
    int team = ScrmGetOffenseTeam();
    unsigned char found;
    int slot = PlayBookGetReceiver(team, index, &found);

    ScrmGetOffenseTeam();
    if (slot != 0xFF) {
        pPlayer = PlyrGet(team, slot);
    }
    if (slot == 0xFF || found == 0) {
        int mode = GamePlayGetMode();
        if (mode == 2 || (mode == 3 && AssignIsPlayType14() != 0)) {
            if (slot == 0xFF) {
                slot = _PassIcon_DefaultSlots[index];
            }
        } else {
            slot = 0xFF;
        }
    }
    if ((*pFlags & 4) && force == 0) {
        slot = 0xFF;
    }
    if (AssignIsPlayType14() == 0 && pPlayer != 0 && _PassIconIsEligible(pPlayer) == 0) {
        slot = 0xFF;
    }
    return slot;
}

int PassIconGetPosition(int index, Vector_80039F5C *pOut)
{
    int result = 0;
    int slot = PassIconGetSlot(index, 0);

    if (slot != 0xFF) {
        Object_80039F5C *pPlayer = PlyrGet(ScrmGetOffenseTeam(), slot);
        pOut->mX = pPlayer->mMotion.mPos.mX;
        pOut->mY = pPlayer->mMotion.mPos.mY;
        pOut->mZ = pPlayer->mMotion.mPos.mZ;
        if (ScrmIsFieldFlipped() != 0) {
            pOut->mX = -pOut->mX;
            pOut->mY = -pOut->mY;
        }
        pOut->mZ += _PassIcon_fHeight;
        PassIconObjSetPalette(_PassIcon_pIcons[index], 2);
        result = 1;
    }
    return result;
}

void PassIconsClearReplayFlag(void)
{
    *(unsigned char *)PassIconStateGetFlags(0) &= ~2;
}

int PassIconsWereShown(void)
{
    return (*(unsigned char *)PassIconStateGetFlags(0) >> 1) & 1;
}
}
