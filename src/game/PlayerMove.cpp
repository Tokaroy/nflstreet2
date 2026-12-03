/* Player move record. Every player keeps a small record of the special move
   he is doing: which kind of move, the player state it belongs to, the
   variant chosen with the stick (or at random for computer players) and the
   result reported when the move resolves, which is passed to the
   move-event classifiers. This file also starts the button-held running move of the
   ball carrier and resets the records each frame when a player changes state. */

#include <math.h>
#include "game/StyleTracker.h"
#include "game/PlyrCtrlInput.h"
#include "game/PlyrInfo.h"
#include "game/AudmonEvent.h"
#include "game/Ball.h"
#include "game/ScrmGetBallSpot.h"
#include "game/SyncRandGetRange.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/PlyrCtrlGetTeamPad.h"

extern "C" {
void PlyrOverlayAnimNotify(PlyrInfo_t *p, int a, int b);
int GameSkillGetTeamLevel(int team);
int TurboTrySpend(PlyrInfo_t *p, int a, int b);
PlyrInfo_t *AssignFindNearestInCone(PlyrInfo_t *p, int team, unsigned char a, unsigned char count, int angle, float *pOut, int b);
float AssignDirGetLowestCost(PlyrInfo_t *p, int kind);
int MiniGameGetType(void);
void TutorialSetMoveDone(int a, int b);
int ScrmTestPlayFlag(int bit);
int MathAngleDiff(int a, int b);

static unsigned char _PlayerMove_cVariantDelayTicks = 8;
static unsigned char _PlayerMove_acRandomVariants[4] = {7, 9, 10, 23};
static float _PlayerMove_fStickThreshold = 0.05f;
static float _PlayerMove_fRunLimit = 9.0f;
static float _PlayerMove_fActiveRunScale = 1.25f;
static unsigned char _PlayerMove_cSkillZeroRunThreshold = 50;

void PlayerMoveGetRunMode(PlyrInfo_t *p, unsigned char *pOut);
int PlayerMoveGetKind(PlyrInfo_t *p);
int PlayerMoveIsVariantPending(PlyrInfo_t *p);
}

extern "C" unsigned char PlayerMoveStickVariant(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;

    PlyrCtrlReadInput(p, &input);
    unsigned char result = p->mUnknown1228.mUnknown4;
    float x = input.mUnknown12;
    if (x != 0.0f || input.mUnknown16 != 0.0f) {
        float y = input.mUnknown16;
        float ax = fabsf(x);
        float ay = fabsf(y);
        if (ax > ay) {
            if (ax > _PlayerMove_fStickThreshold) {
                result = p->mUnknown2923[x > 0.0f ? 1 : 3];
                TutorialSetMoveDone(20, 1);
            }
        } else if (ay > _PlayerMove_fStickThreshold) {
            result = p->mUnknown2923[y > 0.0f ? 0 : 2];
            TutorialSetMoveDone(20, 1);
        }
    }
    return result;
}

extern "C" unsigned char PlayerMoveRandomVariant(void)
{
    unsigned int i = SyncRandGetRange(0, 4);

    if (i > 3) {
        i = 3;
    }
    return _PlayerMove_acRandomVariants[i];
}

extern "C" void PlayerMoveUpdateRun(PlyrInfo_t *p)
{
    PlayerMove_t *pBlock = &p->mUnknown1228;

    if (pBlock->mUnknown0 == 2) {
        if (pBlock->mUnknown5 == 0) {
            if (TurboTrySpend(p, 6, 1)) {
                pBlock->mUnknown5 = 1;
            }
        } else if (!TurboTrySpend(p, 6, 1)) {
            pBlock->mUnknown5 = 0;
        }
    }
    if (p == BallGetCurrentHolder()) {
        int active = pBlock->mUnknown0 == 2;
        unsigned char mode;

        PlayerMoveGetRunMode(p, &mode);
        if (pBlock->mUnknown0 == 2) {
            StyleTrackerUpdateRun(active, 2, pBlock->mUnknown4);
        }
    }
    PlyrOverlayAnimNotify(p, 6, 0);
}

extern "C" void PlayerMoveGetRunMode(PlyrInfo_t *p, unsigned char *pOut)
{
    PlayerMove_t *pBlock = &p->mUnknown1228;

    if (pBlock->mUnknown0 != 2) {
        return;
    }
    if (pBlock->mUnknown5) {
        *pOut = 21;
    } else {
        *pOut = 20;
    }
}

extern "C" int PlayerMoveTryStartRun(PlyrInfo_t *p)
{
    int result = 0;
    Motion_t *pMotion = &p->mMotion;
    ScrmGetBallSpot();
    PlayerMove_t *pBlock = &p->mUnknown1228;
    unsigned char enable = 0;
    int held = 0;
    unsigned char id = p->mpState->mId;

    if ((id == 1 || id == 91) && p == BallGetCurrentHolder()) {
        int c = p->mUnknown528.mUnknown15;
        int special = 0;
        if (c <= 21) {
            if (c >= 20) special = 1;
        }
        if (p->mFlags & 0x4000) {
            PlyrCtrlInput_t input;
            PlyrCtrlReadInput(p, &input);
            if (input.mUnknown96 & 1) {
                enable = 2;
            }
            if (enable) {
                result = 1;
                if (enable == 2) {
                    if (special) {
                        unsigned char value = PlayerMoveStickVariant(p);
                        if (value != pBlock->mUnknown4) {
                            if (!PlayerMoveIsVariantPending(p)) {
                                pBlock->mUnknown11 = _PlayerMove_cVariantDelayTicks;
                            }
                            pBlock->mUnknown10 = value;
                        } else if (!PlayerMoveIsVariantPending(p)) {
                            pBlock->mUnknown4 = value;
                        }
                    } else {
                        pBlock->mUnknown4 = PlayerMoveRandomVariant();
                        pBlock->mUnknown4 = PlayerMoveStickVariant(p);
                    }
                    pBlock->mUnknown0 = 2;
                    pBlock->mUnknown8 = p->mpState->mId;
                }
                pBlock->mUnknown5 = 0;
                p->mFlags |= 0x4000;
                if (!special) {
                    AudmonEventPostId(39, &p->mMotion.mPos, p->mId, 0, 0, 0);
                }
            } else {
                pBlock->mUnknown0 = 0;
                pBlock->mUnknown9 = 255;
                pBlock->mUnknown8 = 0;
                pBlock->mUnknown11 = 0;
            }
        } else {
            float distance;
            if (MiniGameGetType() == 2 && AssignFindNearestInCone(p, p->mIdBytes[2] ^ 1, 0, 7, 0x471C72, &distance, 0)) {
                return 0;
            }
            if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 255) {
                int ok = 0;
                if (special || (pMotion->mUnknown28 != 0.0f && MathAngleDiff(pMotion->mUnknown32, 0x400000) <= 0x3FFFFF)) {
                    ok = 1;
                }
                enable = ok & ScrmTestPlayFlag(0);
                if (MiniGameGetType() == 0) {
                    enable = 1;
                }
                if (enable) {
                    int state;
                    unsigned char value;
                    float range = AssignDirGetLowestCost(p, 6);
                    switch (p->mUnknown528.mUnknown15) {
                    case 21:
                        p->mUnknown528.mUnknown15--;
                        held = 1;
                    case 20:
                        state = pBlock->mUnknown0;
                        special = 1;
                        value = pBlock->mUnknown4;
                        break;
                    default:
                        if (p->mUnknown528.mUnknown15 == 1) {
                            held = 1;
                        }
                        state = 2;
                        value = PlayerMoveRandomVariant();
                        break;
                    }
                    if (special) {
                        if (!(range < _PlayerMove_fRunLimit * _PlayerMove_fActiveRunScale)) {
                            enable = 0;
                            if (GameSkillGetTeamLevel(p->mIdBytes[2]) == 0) {
                                enable = SyncRandGetRange(0, 100) < _PlayerMove_cSkillZeroRunThreshold;
                            }
                        }
                    } else if (!(range < _PlayerMove_fRunLimit)) {
                        enable = 0;
                    }
                    if (enable) {
                        if (state == 2) {
                            pBlock->mUnknown4 = value;
                        }
                        if (held) {
                            pBlock->mUnknown5 = 1;
                        } else {
                            pBlock->mUnknown5 = 0;
                        }
                        pBlock->mUnknown0 = state;
                        pBlock->mUnknown8 = p->mpState->mId;
                        if (!special) {
                            AudmonEventPostId(39, &p->mMotion.mPos, p->mId, 0, 0, 0);
                        }
                    }
                }
                if (!enable) {
                    pBlock->mUnknown0 = 0;
                    pBlock->mUnknown8 = 0;
                    pBlock->mUnknown9 = 255;
                }
            }
        }
    }
    return result;
}

extern "C" void PlayerMoveTickAll(void)
{
    for (unsigned char team = 0; team <= 1; team++) {
        unsigned int count = ScrmGetTeamPlayerCount(team);
        for (unsigned char i = 0; i < count; i++) {
            PlyrInfo_t *pPlayer = PlyrGet(team, i);
            PlayerMove_t *pBlock = &pPlayer->mUnknown1228;
            if (pBlock->mUnknown11 != 0) {
                if (--pBlock->mUnknown11 == 0 && pBlock->mUnknown0 == 2) {
                    pBlock->mUnknown4 = pBlock->mUnknown10;
                }
            }
            if (pPlayer->mpState->mId != pBlock->mUnknown8) {
                pBlock->mUnknown0 = 0;
                pBlock->mUnknown8 = 0;
                pBlock->mUnknown9 = 255;
                pBlock->mUnknown11 = 0;
            }
        }
    }
}

extern "C" void PlayerMoveResetAll(void)
{
    for (unsigned char team = 0; team <= 1; team++) {
        unsigned int count = ScrmGetTeamPlayerCount(team);
        for (unsigned char i = 0; i < count; i++) {
            PlyrInfo_t *pPlayer = PlyrGet(team, i);
            PlayerMove_t *pBlock = &pPlayer->mUnknown1228;
            pBlock->mUnknown0 = 0;
            pBlock->mUnknown8 = 0;
            pBlock->mUnknown9 = 255;
            pBlock->mUnknown11 = 0;
        }
    }
}

extern "C" int PlayerMoveGetKind(PlyrInfo_t *p)
{
    return p->mUnknown1228.mUnknown0;
}

extern "C" int PlayerMoveGetRunVariant(PlyrInfo_t *p)
{
    PlayerMove_t *pBlock = &p->mUnknown1228;

    if (!PlayerMoveIsVariantPending(p)) {
        unsigned char id = p->mpState->mId;
        if (id == 1 || id == 91) {
            return pBlock->mUnknown4;
        }
    }
    return 32;
}

extern "C" void PlayerMoveBegin(PlyrInfo_t *p, int a, int b)
{
    PlayerMove_t *pBlock = &p->mUnknown1228;

    pBlock->mUnknown0 = a;
    pBlock->mUnknown8 = b;
    pBlock->mUnknown9 = 255;
}

extern "C" void PlayerMoveSetResult(PlyrInfo_t *p, int a)
{
    unsigned char value = 255;

    if (p) {
        PlayerMove_t *pBlock = &p->mUnknown1228;
        if (a != 0) {
            value = a - 1;
        }
        switch (p->mpState->mId) {
        case 12:
            if (PlayerMoveGetKind(p) != 4) {
                StyleTrackerAwardDive(p, PlayerMoveGetKind(p), value);
            }
            break;
        case 36:
            StyleTrackerBeginHurdle(p, PlayerMoveGetKind(p), value);
            break;
        case 34:
            StyleTrackerBeginJuke(p, PlayerMoveGetKind(p));
            break;
        case 35:
            StyleTrackerBeginSpin(p, PlayerMoveGetKind(p), value);
            break;
        }
        pBlock->mUnknown9 = value;
    }
}

extern "C" void PlayerMoveClear(PlyrInfo_t *p)
{
    PlayerMove_t *pBlock = &p->mUnknown1228;

    pBlock->mUnknown0 = 0;
    pBlock->mUnknown8 = 0;
    pBlock->mUnknown9 = 255;
}

extern "C" int PlayerMoveIsVariantPending(PlyrInfo_t *p)
{
    PlayerMove_t *pBlock = &p->mUnknown1228;
    int result = 0;

    if (pBlock->mUnknown0 == 2 && pBlock->mUnknown11 != 0) {
        result = 1;
    }
    return result;
}
