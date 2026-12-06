/* Player animation helpers: the "Animations" replay channel that records each
   player's anim state and anim, the hand a player carries the ball in for the
   current anim state, and the turning anim state that steps a player's facing
   toward the commanded direction or the ball carrier over the anim's frames. */
#include "game/PlyrPursuitState.h"
#include "game/AnimStStateData.h"
#include "game/PlyrInfo.h"
#include "game/AnimMomentumActor.h"
#include "game/AnimFileSlotData.h"
#include "game/Ball.h"
#include "game/bitstream.h"
#include "game/AnimStCalls.h"
#include "game/AnimChanStartAnim.h"
#include "game/AnimFileStateAnimList.h"
#include "engine/animchan.h"


extern "C" {
void ReplayRegisterChannel(void (*pWrite)(BitStream_t *),
                 void (*pRead)(BitStream_t *, BitStream_t *, BitStream_t *, BitStream_t *, float),
                 unsigned int size, const char *pName);
void PlyrAnimReplayWrite(BitStream_t *pStream);
void PlyrAnimReplayRead(BitStream_t *pStream0, BitStream_t *pStream1, BitStream_t *pStream2,
                 BitStream_t *pStream3, float t);
int MathAngleDiff(int a, int b);
float AnimSeqGetOpcodeTime(void *p, int key);
void OSReport(const char *pMsg, ...);
unsigned char PlyrBallHandFromAnim(PlyrInfo_t *p, unsigned short id);
void PlyrAnimTurnComputeStep(PlyrInfo_t *p, AnimStStateData_t *pBlock);
void PlyrTackleAimAtCarrier(PlyrInfo_t *p, PlyrPursuitState_t *pState);
int PlayerAnimTablePickRandomBest(AnimFileStateAnimList_t *pTable, PlyrAnimKey_t *pKey);
int TurboTrySpend(PlyrInfo_t *p, int kind, int apply);
float PlayerGetActionScale(int kind, PlyrInfo_t *p);
void AnimMomentumInit(AnimMomentum_t *p, AnimMomentumActor_t *pOther, int entry);
void AnimMomentumUpdate(AnimMomentum_t *p, AnimMomentumActor_t *pOther);
void GameTipTrigger(int index, int team, PlyrInfo_t *p);
int ScrmGetDefenseTeam(void);

unsigned short gPlyrAnimReplayStates[2][7];
unsigned short gPlyrAnimReplayAnims[2][7];
/* Two per-octant direction tables (-1 none, 9 special) and two four-entry kind tables. No code of
   this build reads them; the Xbox prototype's turn code 0x90730 indexes the first two by the
   heading octant and picks one of the last two by a float compare on the player, and keeps all
   four in this order just before its copy of _PlyrAnim_acLevelCaps. */
static signed char _PlyrAnim_acOctantDirsA[8] = {1, -1, -1, 9, 9, 9, -1, -1};
static signed char _PlyrAnim_acOctantDirsB[8] = {1, -1, -1, 4, 9, 5, -1, -1};
static short _PlyrAnim_asKindsA[4] = {1, 1, 1, 4};
static short _PlyrAnim_asKindsB[4] = {8, 8, 8, 4};
static signed char _PlyrAnim_acLevelCaps[11] = {75, 20, 15, 20, 15, 10, 5, 10, 5, 10, 10};
static float _PlyrAnim_fTurnLimitNear = 5.0f;
static float _PlyrAnim_fTurnLimitFar = 10.0f;
static float _PlyrAnim_fTurnSpeedScale = 1.25f;
static float _PlyrAnim_fPursuitSideSpeedScale = 1.1f;
static float _PlyrAnim_fPursuitSpeedScale = 1.2f;
}

// FAKEMATCH: invented unused static; its body exists only for its int-to-float double and 1.0f in .rodata
extern "C" {
static float _StrippedFramesToTime(int frames)
{
    return (float)frames + 1.0f;
}
}

// FAKEMATCH: invented unused static; its body exists only for its two blank-name strings in .rodata
extern "C" {
static void _StrippedPrintBlankName(int wide)
{
    if (!wide) {
        OSReport("???                 ");
    } else {
        OSReport("???                           ");
    }
}
}

extern "C" void PlyrAnimReplayWrite(BitStream_t *pStream)
{
    unsigned short anim = 0;

    for (unsigned char team = 0; team <= 1; team++) {
        for (unsigned char i = 0; i <= 6; i++) {
            PlyrInfo_t *pPlayer = PlyrGet(team, i);
            unsigned int id = AnimStGetCurrentState(pPlayer->mpUnknown792);
            for (unsigned char k = 0; k < pPlayer->mpUnknown796->mUnknown4; k++) {
                if (pPlayer->mpUnknown800[k].mUnknown8 == id) {
                    AnimFileSlotData_t *pInfo = AnimFileGetPtrFromSlot(pPlayer->mpUnknown800[k].mUnknown6);
                    anim = pPlayer->mpUnknown800[k].mUnknown2 + pInfo->mUnknown3 * 1000;
                    break;
                }
            }
            WriteBitStream(pStream, id, 16);
            WriteBitStream(pStream, anim, 16);
        }
    }
}

extern "C" void PlyrAnimReplayRead(BitStream_t *pStream0, BitStream_t *pStream1, BitStream_t *pStream2,
                            BitStream_t *pStream3, float t)
{
    for (unsigned char team = 0; team <= 1; team++) {
        for (unsigned char i = 0; i <= 6; i++) {
            unsigned short id = ReadBitStream(pStream1, 16);
            unsigned short anim = ReadBitStream(pStream1, 16);
            gPlyrAnimReplayStates[team][i] = id;
            gPlyrAnimReplayAnims[team][i] = anim;
            if (pStream2) {
                ReadBitStream(pStream2, 32);
            }
            if (pStream3) {
                ReadBitStream(pStream3, 32);
            }
            if (pStream0) {
                ReadBitStream(pStream0, 32);
            }
        }
    }
}

extern "C" void PlyrAnimReplayRegister(void)
{
    ReplayRegisterChannel(PlyrAnimReplayWrite, PlyrAnimReplayRead, 448, "Animations");
}

// FAKEMATCH: invented unused static around the two target strings; its body exists only for them in .rodata
extern "C" {
static void _StrippedCheckDownOpcodes(int anim, int hasPosition, int hasDown, int hasUp)
{
    if (hasPosition && !hasDown && !hasUp) {
        OSReport("Anim %d has a POSITION opcode with no PLAYERDOWN or PLAYERUP opcode.", anim);
    }
    if (hasDown && !hasUp && !hasPosition) {
        OSReport("Anim %d has a PLAYERDOWN opcode with no PLAYERUP or POSITION opcode.", anim);
    }
}
}

extern "C" void PlyrBallHandUpdate(PlyrInfo_t *p)
{
    Ball_t *pBall = BallFindHeldBy(p);
    unsigned short id = AnimStGetCurrentState(p->mpUnknown792);

    if (pBall) {
        if (p->mUnknown776) {
            if (id != p->mUnknown778Unsigned) {
                unsigned char value = PlyrBallHandFromAnim(p, id);
                p->mUnknown777 = value;
                p->mUnknown776 = value;
            }
        } else {
            unsigned char value = PlyrBallHandFromAnim(p, id);
            p->mUnknown776 = value;
            p->mUnknown777 = value;
        }
    } else {
        p->mUnknown776 = 0;
        p->mUnknown777 = 0;
    }
    p->mUnknown778Unsigned = id;
}

extern "C" unsigned char PlyrBallHandFromAnim(PlyrInfo_t *p, unsigned short id)
{
    float best = -1.0f;
    int search = 1;
    unsigned char result = 0;
    unsigned int count = AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, id);

    switch (id) {
    case 30:
    case 31:
    case 74:
    case 77:
    case 164:
    case 181:
    case 186:
    case 247:
        if (p->mUnknown776) {
            search = 0;
        }
        break;
    }
    if (!search) {
        result = p->mUnknown776;
    } else {
        for (unsigned short i = 0; i < count; i++) {
            int index = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, id, i);
            if (p->mpUnknown800[index].mUnknown30.mUnknown0 > best) {
                best = p->mpUnknown800[index].mUnknown30.mUnknown0;
                if (p->mpUnknown800[index].mUnknown7 & 0x10) {
                    result = 1;
                } else if (p->mpUnknown800[index].mUnknown7 & 0x20) {
                    result = 2;
                } else if (p->mpUnknown800[index].mUnknown7 & 1) {
                    result = 1;
                } else {
                    result = 2;
                }
            }
        }
    }
    return result;
}

// FAKEMATCH: invented unused static; its body exists only for its eight-float table in .rodata
extern "C" {
static float _StrippedGetHoldWeight(int index)
{
    static const float weights[8] = {0.14f, 0.4f, 0.4f, 0.14f, 1.0f, 0.0f, 1.6f, 1.0f};
    return weights[index];
}
}

extern "C" void PlyrBallHandSet(PlyrInfo_t *p, int value)
{
    p->mUnknown776 = value;
    p->mUnknown777 = value;
}

extern "C" void PlyrBallHandKeepState(PlyrInfo_t *p)
{
    p->mUnknown778Unsigned = AnimStGetCurrentState(p->mpUnknown792);
}

extern "C" void PlyrAnimTurnComputeStep(PlyrInfo_t *p, AnimStStateData_t *pBlock)
{
    pBlock->mUnknownCHalf = pBlock->mUnknown0Word = 0;
    PlyrMoveCmd_t *pMove = &p->mUnknown512;
    PlyrPursuitState_t *pState = (PlyrPursuitState_t *)&p->mUnknown336;
    if (pMove->mUnknown14 == 6 && pState->mUnknown11) {
        int facing = p->mMotion.mFacing;
        if (pBlock->mUnknown24Float > 0.0f) {
            facing += (int)(pBlock->mUnknown1CWord * (pBlock->mUnknown24Float / pBlock->mUnknown20Float));
        }
        int turn = MathAngleDiff(facing, pMove->mUnknown8);
        if (((pMove->mUnknown8 - facing) & 0xFFFFFF) > 0x800000) {
            turn = -turn;
        }
        float frames = AnimSeqGetOpcodeTime(p->mpUnknown800[pBlock->mUnknown4Word].mUnknown4C.mpUnknown0, 0xC006);
        pBlock->mUnknown24Float -= 1.0f;
        turn = (int)(turn / frames);
        pBlock->mUnknown0Word = turn;
        pBlock->mUnknownCHalf = (int)frames;
    }
}

extern "C" void PlyrAnimTurnTowardCarrier(PlyrInfo_t *p, AnimStStateData_t *pBlock)
{
    PlyrPursuitState_t *pState = (PlyrPursuitState_t *)&p->mUnknown336;

    if (pState->mUnknown5 == 3 && BallGetCurrentHolder() && pState->mUnknown11) {
        float count = pBlock->mUnknownCHalf;
        unsigned char saved = p->mUnknown512.mUnknown14;
        p->mUnknown512.mUnknown14 = 6;
        PlyrTackleAimAtCarrier(p, pState);
        PlyrAnimTurnComputeStep(p, pBlock);
        int n = (int)count;
        int value = pBlock->mUnknown0Word * pBlock->mUnknownCHalf / n;
        pBlock->mUnknownCHalf = n;
        pBlock->mUnknown0Word = value;
        if (value < 0) {
            if (pBlock->mUnknownCHalf <= 5) {
                int limit = (int)(-_PlyrAnim_fTurnLimitNear * 46603.38f);
                pBlock->mUnknown0Word = value < limit ? limit : value;
            } else {
                int limit = (int)(-_PlyrAnim_fTurnLimitFar * 46603.38f);
                pBlock->mUnknown0Word = value < limit ? limit : value;
            }
        } else {
            if (pBlock->mUnknownCHalf <= 5) {
                int limit = (int)(_PlyrAnim_fTurnLimitNear * 46603.38f);
                pBlock->mUnknown0Word = value < limit ? limit : value;
            } else {
                int limit = (int)(_PlyrAnim_fTurnLimitFar * 46603.38f);
                pBlock->mUnknown0Word = value > limit ? limit : value;
            }
        }
        p->mUnknown512.mUnknown14 = saved;
    }
}

extern "C" void PlyrAnimRampLevels(PlyrInfo_t *p, AnimStStateData_t *pBlock)
{
    if (p->mUnknown560.mFlags.mBytes[0] != 0) {
        unsigned char k = p->mUnknown560.mUnknown54;
        if (k <= 10 && pBlock->mUnknown8 > 0.0f) {
            signed char *pLevels = pBlock->mUnknownE;
            if (pLevels[k] < _PlyrAnim_acLevelCaps[k]) {
                float step = _PlyrAnim_acLevelCaps[k] * 0.2f;
                signed char level = (int)(pLevels[k] + step);
                pLevels[k] = level > _PlyrAnim_acLevelCaps[k] ? _PlyrAnim_acLevelCaps[k] : level;
                pBlock->mUnknown8 -= step * 0.01f;
                float rest = pBlock->mUnknown8;
                if (!(rest >= 0.0f)) {
                    rest = 0.0f;
                }
                pBlock->mUnknown8 = rest;
                p->mpUnknown800[pBlock->mUnknown4Word].mUnknown2C = rest;
            }
        }
    }
}

extern "C" int PlyrAnimTurnPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries,
                           PlyrInfo_t *p, unsigned int phase)
{
    AnimStStateData_t *pBlock = AnimStGetStateData(p->mpUnknown792, key);
    PlyrPursuitState_t *pState = (PlyrPursuitState_t *)&p->mUnknown336;

    switch (phase) {
    case 0: {
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        int index = PlayerAnimTablePickRandomBest(pTable, &p->mUnknown1008);
        float scale;
        pBlock->mUnknown4Word = AnimChanStartAnim(pRecord, pEntries, pTable->mEntries[index].mUnknown0,
                                       pTable->mEntries[index].mUnknown2, key, p, 1.0f);
        pBlock->mUnknown24Float = 0.0f;
        if (pState->mUnknown5 == 3) {
            AnimFileStateAnimInfo_t *pInfo = pTable->mEntries[index].mpInfo;
            pBlock->mUnknown1CWord = pInfo->mUnknown12;
            pBlock->mUnknown24Float = pInfo->mUnknown24;
            pBlock->mUnknown20Float = pInfo->mUnknown24;
            if (pState->mUnknown9 == 1) {
                scale = _PlyrAnim_fPursuitSideSpeedScale;
            } else {
                scale = _PlyrAnim_fPursuitSpeedScale;
            }
        } else {
            scale = _PlyrAnim_fTurnSpeedScale;
        }
        if (TurboTrySpend(p, 3, 1)) {
            unsigned char st = pState->mUnknown5;
            if (st != 0) phase++; // FAKEMATCH: dead increment (phase is not read after the switch) keeps a block boundary after the state load, so the selection's li 10 stays after the compare and phase wins r31
            scale *= PlayerGetActionScale(st == 3 ? 11 : 10, p);
        }
        pBlock->mUnknown8 = scale;
        for (int i = 0; i != 11; i++) {
            pBlock->mUnknownE[i] = 0;
        }
        p->mpUnknown800[pBlock->mUnknown4Word].mUnknown2C = scale;
        AnimMomentumInit(&pBlock->mUnknown28, (AnimMomentumActor_t *)p, pBlock->mUnknown4Word);
        PlyrAnimTurnComputeStep(p, pBlock);
        if (((PlyrPursuitState_t *)&p->mUnknown336)->mUnknown5 == 3) {
            GameTipTrigger(6, ScrmGetDefenseTeam(), p);
            if (((PlyrPursuitState_t *)&p->mUnknown336)->mUnknown5 == 3 && pBlock->mUnknownCHalf != 0) {
                pBlock->mUnknownCHalf += 6;
            }
        }
        pBlock->mUnknown19 = 0;
        break;
    }
    case 1:
        break;
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) == key) {
            PlyrAnimRampLevels(p, pBlock);
            if (pBlock->mUnknown0Word != 0) {
                if (--pBlock->mUnknownCHalf > 0) {
                    PlyrAnimTurnTowardCarrier(p, pBlock);
                    p->mMotion.mFacing = (p->mMotion.mFacing + pBlock->mUnknown0Word) & 0xFFFFFF;
                    p->mpUnknown800[pBlock->mUnknown4Word].mUnknownC =
                        (p->mpUnknown800[pBlock->mUnknown4Word].mUnknownC + pBlock->mUnknown0Word) & 0xFFFFFF;
                } else {
                    pBlock->mUnknown0Word = 0;
                    pBlock->mUnknownCHalf = 0;
                }
            }
            AnimMomentumUpdate(&pBlock->mUnknown28, (AnimMomentumActor_t *)p);
            if (p->mFlags & 1) {
                p->mFlags &= ~1;
            }
        }
        break;
    }
    return 0;
}
