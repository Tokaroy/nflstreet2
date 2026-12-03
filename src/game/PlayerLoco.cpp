/* Player locomotion animation: the handler for the momentum animation states
   and the helpers of the locomotion animation state (key 74). The helpers
   pick the animation sub-states from two category bytes, choose the speed
   blend set, set the two pose elements and scale the cycle duration with the
   player's speed. */
#include <string.h>
#include "game/AnimStStateData.h"
#include "game/PlyrInfo.h"
#include "game/AnimMomentumActor.h"
#include "game/LocoBlendSet.h"
#include "game/AnimFileStateData.h"
#include "game/AnimFileStateAnimList.h"
#include "game/Ball.h"
#include "game/AnimChanStartAnim.h"
#include "game/AnimStCalls.h"
#include "game/GamePlayGetMode.h"
#include "game/Vec3Magnitude.h"

extern "C" {
int PlayerAnimTablePickBest(AnimFileStateAnimList_t *pTable, const unsigned char *pValues);
int PlayerAnimTablePickRandomBest(AnimFileStateAnimList_t *pTable, PlyrAnimKey_t *pKey);
int AnimChanIsMirrored(AnimChannel_t *pEntry);
void AnimChanSetMirrored(AnimChannel_t *pEntry, int value);
void AnimMomentumInit(AnimMomentum_t *p, AnimMomentumActor_t *pOther, int entry);
void AnimMomentumUpdate(AnimMomentum_t *p, AnimMomentumActor_t *pOther);
void PlyrHandSetPoseByKey(PlyrInfo_t *p, int a, int b, int c);
int PreSnapIsReady(void *p);
int PlayerLocoFindSampleIndex(AnimFileStateData_t *pObject, float value);
float PlayerLocoUpdateBlendWeights(int index, AnimStStateData_t *pBlock, LocoBlendSet_t *pObject, AnimChannel_t *pEntries,
                  float value);
int PlayerActionAnimIsPassReady(PlyrInfo_t *p);
AnimFileStateData_t *AnimFileGetStateData(unsigned short a, unsigned short b);
void AnimSeqSetDuration(AnimSeq_t *p, float value);
int MathArcTan2(float y, float x);
int MathAngleDiff(int a, int b);
void Vec2Sub(void *pOut, void *pA, void *pB);

extern void *gPreSnapPhase;

int PlayerMoveGetKind(PlyrInfo_t *p);
int PlayerMoveIsVariantPending(PlyrInfo_t *p);
}

/* Payload that AnimStGetStateData returns for this handler's key: the channel index
   that AnimChanStartAnim returns and the state AnimMomentumInit and AnimMomentumUpdate update. */
struct PlayerLocoMomentumPayload_t {
    int mEntry;
    AnimMomentum_t mState;
};

extern "C" int PlayerLocoHandleMomentumState(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord,
                                             AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int phase)
{
    PlayerLocoMomentumPayload_t *pPayload = (PlayerLocoMomentumPayload_t *)AnimStGetStateData(p->mpUnknown792, key);

    switch (phase) {
    case 0: {
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        unsigned char side = p == BallGetCurrentHolder() ? 1 : 2;
        int i = PlayerAnimTablePickBest(pTable, &side);
        AnimFileGetStateAnimList(p->mpUnknown796->mUnknown2, pTable->mEntries[i].mUnknown2 & 0x7FFF, pTable);
        int index = PlayerAnimTablePickRandomBest(pTable, &p->mUnknown1008);
        if (index >= 0) {
            pPayload->mEntry = AnimChanStartAnim(pRecord, pEntries, pTable->mEntries[index].mUnknown0,
                                           pTable->mEntries[index].mUnknown2, key, p, 1.0f);
            if (BallFindHeldBy(p) && p->mUnknown776 == 1) {
                AnimChannel_t *pEntry = &pEntries[pPayload->mEntry];
                AnimChanSetMirrored(pEntry, AnimChanIsMirrored(pEntry) == 0);
            }
            AnimMomentumInit(&pPayload->mState, (AnimMomentumActor_t *)p, pPayload->mEntry);
        }
        break;
    }
    case 1:
        break;
    case 2:
        AnimMomentumUpdate(&pPayload->mState, (AnimMomentumActor_t *)p);
        break;
    }
    return 0;
}

extern "C" void PlayerLocoSetupBlendSets(AnimFileStateAnimList_t *pTable, AnimStStateData_t *pBlock, PlyrInfo_t *p)
{
    pBlock->mpUnknown18 = 0;
    pBlock->mpUnknown14 = 0;
    pBlock->mUnknown39 = 0;
    pBlock->mUnknown38 = 0;
    for (unsigned int i = 0; i < pTable->mCount; i++) {
        unsigned char type = pTable->mEntries[i].mpInfo->mValue;
        unsigned short key = pTable->mEntries[i].mUnknown2 & 0x7FFF;
        unsigned short id = pTable->mEntries[i].mUnknown0;
        switch (type) {
        case 1:
            pBlock->mpUnknown10 = AnimFileGetStateData(key, p->mpUnknown796->mUnknown2);
            pBlock->mUnknown20.mUnknown17 = id;
            break;
        case 3:
            pBlock->mpUnknown14 = AnimFileGetStateData(key, p->mpUnknown796->mUnknown2);
            pBlock->mUnknown38 = id;
            break;
        case 2:
            pBlock->mpUnknown18 = AnimFileGetStateData(key, p->mpUnknown796->mUnknown2);
            pBlock->mUnknown39 = id;
            break;
        }
    }
    if (pBlock->mpUnknown14 == 0) {
        pBlock->mpUnknown14 = pBlock->mpUnknown10;
        pBlock->mUnknown38 = pBlock->mUnknown20.mUnknown17;
    }
    if (pBlock->mpUnknown18 == 0) {
        pBlock->mpUnknown18 = pBlock->mpUnknown10;
        pBlock->mUnknown39 = pBlock->mUnknown20.mUnknown17;
    }
    pBlock->mpUnknownC = pBlock->mpUnknown10;
    pBlock->mUnknown20.mUnknown16 = pBlock->mUnknown20.mUnknown17;
}

extern "C" void PlayerLocoSetPoseElements(AnimFileStateAnimList_t *pTable, PlyrInfo_t *p, int index, int swap)
{
    AnimFileStateAnimInfo_t *pInfo = pTable->mEntries[index].mpInfo;
    unsigned char a = pInfo->mType;
    unsigned char b = pInfo->mUnknown6;

    if (swap) {
        unsigned char t = a;
        a = b;
        b = t;
    }
    if (p->mIdBytes[3] == 1) {
        PlyrHandSetPoseByKey(p, a, 8, 0);
        PlyrHandSetPoseByKey(p, b, 8, 1);
    }
}

extern "C" void PlayerLocoSelectSecondaryState(AnimFileStateAnimList_t *pTable, AnimStStateData_t *pBlock, PlyrInfo_t *p, int swap)
{
    unsigned char values[4];

    memset(values, 255, sizeof(values));
    values[0] = pBlock->mUnknown3D;
    int index = PlayerAnimTablePickBest(pTable, values);
    unsigned short id = pTable->mEntries[index].mUnknown2 & 0x7FFF;
    PlayerLocoSetPoseElements(pTable, p, index, swap);
    AnimFileGetStateAnimList(p->mpUnknown796->mUnknown2, id, pTable);
    PlayerLocoSetupBlendSets(pTable, pBlock, p);
}

extern "C" void PlayerLocoSelectStates(AnimFileStateAnimList_t *pTable, AnimStStateData_t *pBlock, PlyrInfo_t *p, int swap)
{
    unsigned char values[4];

    memset(values, 255, sizeof(values));
    values[0] = pBlock->mUnknown3C;
    int index = PlayerAnimTablePickBest(pTable, values);
    AnimFileGetStateAnimList(p->mpUnknown796->mUnknown2, pTable->mEntries[index].mUnknown2 & 0x7FFF, pTable);
    PlayerLocoSelectSecondaryState(pTable, pBlock, p, swap);
}

extern "C" int PlayerLocoSelectBlendSet(PlyrInfo_t *p, AnimStStateData_t *pBlock, unsigned char *pKind)
{
    unsigned char id = 0;
    int changed = 0;
    AnimFileStateData_t *pObject = 0;
    float t = p->mMotion.mUnknown28;

    if (t == 0.0f) {
        pObject = pBlock->mpUnknown10;
        id = pBlock->mUnknown20.mUnknown17;
        *pKind = 6;
    } else if (p->mMotion.mUnknown52 < 0.0f) {
        AnimFileStateData_t *pCandidate = pBlock->mpUnknown14;
        if (t >= pCandidate->mUnknown12 && t <= pCandidate->mUnknown16) {
            pObject = pCandidate;
            id = pBlock->mUnknown38;
            *pKind = 6;
        }
    } else if (p->mMotion.mUnknown52 == 0.0f && p->mUnknown528.mUnknown14 == 10) {
        AnimFileStateData_t *pCandidate = pBlock->mpUnknown18;
        if (t >= pCandidate->mUnknown12 && t <= pCandidate->mUnknown16) {
            pObject = pCandidate;
            id = pBlock->mUnknown39;
            *pKind = 6;
        }
    } else if (p->mUnknown492 > p->mUnknown488) {
        pObject = pBlock->mpUnknown10;
        id = pBlock->mUnknown20.mUnknown17;
        *pKind = 6;
    } else if (p->mMotion.mUnknown28 > p->mUnknown492) {
        pObject = pBlock->mpUnknown10;
        id = pBlock->mUnknown20.mUnknown17;
        *pKind = 8;
    }
    if (pObject && pObject != pBlock->mpUnknownC) {
        if (pBlock->mpUnknownC == pBlock->mpUnknown18) {
            *pKind += *pKind;
        }
        pBlock->mpUnknownC = pObject;
        pBlock->mUnknown20.mUnknown16 = id;
        changed = 1;
    }
    return changed;
}

extern "C" int PlayerLocoGetBlendIndex(PlyrInfo_t *p, AnimFileStateData_t *pObject)
{
    float value = p->mMotion.mUnknown28;

    if (value != 0.0f && MathAngleDiff(p->mMotion.mFacing, p->mMotion.mUnknown32) > 0x3C71C7) {
        value = -value;
    }
    return PlayerLocoFindSampleIndex(pObject, value);
}

extern "C" void PlayerLocoSetCycleDuration(float value, AnimStStateData_t *pBlock, LocoBlendSet_t *pObject,
                                           AnimChannel_t *pRecords)
{
    pBlock->mUnknown20.mUnknown10 = PlayerLocoUpdateBlendWeights(pBlock->mUnknown20.mUnknown14Half, pBlock, pObject, pRecords, value);
    for (unsigned char i = 0; i <= 1; i++) {
        unsigned char index = pBlock->mUnknown20.mUnknown8Bytes[i];
        if (index != 255) {
            AnimSeqSetDuration(&pRecords[index].mUnknown4C, pBlock->mUnknown20.mUnknown10);
        }
    }
}

extern "C" int PlayerLocoIsEngaged(PlyrInfo_t *p, int a)
{
    PlyrEngageBlock_t *pBlock = &p->mBlock1032;
    int result = 0;

    if (pBlock->mUnknown20 != 0) {
        switch (p->mUnknown1032) {
        case 4:
        case 7:
            result = 1;
            break;
        case 1:
        case 2:
        case 3:
            if (a == 0) {
                if (pBlock->mUnknown20 == 1) {
                    result = 1;
                } else {
                    PlyrInfo_t *pOther = PlyrRefGetPlayer(&pBlock->mUnknown4);
                    if (pOther) {
                        Vec2_t delta;
                        Vec2Sub(&delta, &pOther->mMotion, &p->mMotion);
                        if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), p->mMotion.mFacing) <= 0x1FFFFF
                            && Vec2Magnitude(&delta) < 4.5f) {
                            result = 1;
                        }
                    }
                }
            }
            break;
        }
    }
    if (pBlock->mUnknown20 == 3 && !result && p->mMotion.mUnknown28 < 1e-7f) {
        result = 1;
    }
    return result;
}

extern "C" int PlayerLocoUseAltCategory(PlyrInfo_t *, PlyrInfo_t *, int, int)
{
    int mode = GamePlayGetMode();

    if (mode == 3 || (mode == 2 && (unsigned char)PreSnapIsReady(gPreSnapPhase))) {
        return 1;
    }
    return 0;
}

extern "C" int PlayerLocoUseSpecialCategory(PlyrInfo_t *)
{
    return 0;
}

extern "C" int PlayerLocoGetPrimaryCategory(PlyrInfo_t *p, int team, int a, unsigned char *pOut)
{
    int result;

    if (p->mIdBytes[3] != 1) {
        result = 2;
    } else {
        unsigned char kind = p->mUnknown528.mUnknown15;
        if (kind <= 1 || kind == 4 || kind == 5 || kind == 29 || kind == 20 || kind == 21) {
            if (p->mIdBytes[2] == team) {
                *pOut = PlayerLocoIsEngaged(p, a);
                if (*pOut) {
                    *pOut = 1;
                    result = 7;
                } else if (p->mpState->mId == 18 || PlayerActionAnimIsPassReady(p)) {
                    *pOut = 0;
                    result = 3;
                } else {
                    switch (p->mUnknown2921) {
                    case 10: result = 10; break;
                    case 8: result = 12; break;
                    case 1: result = 18; break;
                    case 2: result = 19; break;
                    case 3: result = 20; break;
                    case 9: result = 11; break;
                    case 4: result = 14; break;
                    case 5: result = 15; break;
                    case 6: result = 16; break;
                    case 7: result = 17; break;
                    case 0:
                    default: result = 13; break;
                    }
                }
                if ((unsigned char)(p->mUnknown528.mUnknown15 - 20) <= 1 && PlayerMoveGetKind(p) == 2 && !PlayerMoveIsVariantPending(p)) {
                    result = 1;
                }
            } else if (p->mUnknown1032 == 4) {
                result = 8;
            } else {
                switch (p->mUnknown2921) {
                case 10: result = 10; break;
                case 8: result = 12; break;
                case 1: result = 18; break;
                case 2: result = 19; break;
                case 3: result = 20; break;
                case 9: result = 11; break;
                case 4: result = 14; break;
                case 5: result = 15; break;
                case 6: result = 16; break;
                case 7: result = 17; break;
                case 0:
                default: result = 13; break;
                }
            }
        } else {
            result = 1;
        }
    }
    return result;
}
