/* Player state handlers: the state in which a player is engaged with an opponent (its enter,
   exit, update and input handlers), two update handlers shared by many player states, and the
   registration of the player handler table descriptors. */

#include <math.h>
#include <string.h>

#include "engine/animchan.h"
#include "game/PlyrStateQueueInfo.h"
#include "game/AssignDirCosts.h"
#include "game/ScrmGetBallSpot.h"
#include "game/PlyrInfo.h"
#include "game/PlyrStateMsg.h"
#include "game/PlayBookTeam.h"
#include <string.h>
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/Vec3Magnitude.h"
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/GameEventRecord.h"
#include "game/PlyrCtrlInput.h"
#include "game/PlyrStateQueueFind.h"
#include "game/AnimStCalls.h"
#include "game/PlyrCollide.h"
#include "game/Ball.h"

#include "game/PlyrModeState.h"

/* One record of the player state handler tables: the enter, exit, update, input,
   notify and message-mirror slots, called through blrl. */
struct PlyrStateHandlers_t {
    void *mpSlots[6];
};

struct PlyrEngageKey_t { unsigned short mUnknown0, mKey; };
static PlyrEngageKey_t _PlyrEngage_aAnimKeys[43] = {
    {0, 55},
    {0, 61},
    {0, 49},
    {0, 56},
    {0, 50},
    {0, 66},
    {0, 59},
    {0, 107},
    {0, 106},
    {0, 63},
    {0, 62},
    {0, 52},
    {0, 51},
    {0, 60},
    {0, 54},
    {0, 53},
    {0, 25},
    {0, 79},
    {0, 150},
    {0, 149},
    {0, 151},
    {0, 148},
    {0, 147},
    {0, 146},
    {0, 123},
    {0, 120},
    {0, 121},
    {0, 119},
    {0, 125},
    {0, 118},
    {0, 131},
    {0, 130},
    {0, 124},
    {0, 122},
    {0, 241},
    {0, 242},
    {0, 183},
    {0, 182},
    {0, 184},
    {0, 161},
    {0, 231},
    {0, 233},
    {0, 243}
};
extern "C" {
extern PlyrStateHandlers_t _PlyrStates_aHandlers[98], _PlyrStates_aAltHandlers[2];
PlyrStateQueueInfo_t _PlyrStates_qDefault = {98, 10, (PlyrStateHandlerSet_t *)_PlyrStates_aHandlers};
PlyrStateQueueInfo_t _PlyrStates_qAlternate = {2, 10, (PlyrStateHandlerSet_t *)_PlyrStates_aAltHandlers};
}

extern "C" {
PlyrInfo_t *BallGetCurrentHolder(void);
int ScrmGetDefenseTeam(void);

int PlyrTryQueueMsg62(PlyrInfo_t *, int, short);

int ScrmGetOffenseTeam(void);
void AssignEngageSetMode(PlyrInfo_t *, int);
void AssignEngageEnd(PlyrInfo_t *);
void PlyrRefSetPlayer(PlyrInfo_t *, int *);
int AnimSeqHasOpcode(AnimSeq_t *, AnimScript_t *, unsigned short);
float AnimSeqGetOpcodeTime(AnimScript_t *, int);

float AnimSeqGetTime(AnimSeq_t *);
int PlyrEngageTryShed(PlyrInfo_t *, int);
int AssignEngageTryBlindBlock(PlyrInfo_t *, PlyrInfo_t *);
float Vec2Distance(void *, void *);
int PlyrTackleStart(PlyrInfo_t *, int, int);
int PlyrStateQueueRemove(int, PlyrStateQueueEntry_t *, int);
void PlyrStateQueueReplaceHead(int, PlyrStateQueueEntry_t *, PlyrStateMsg_t *, PlyrInfo_t *);
int MathArcTan2(float, float);
int PlyrCtrlTryShedBlock(PlyrCtrlInput_t *, Ball_t *, PlyrInfo_t *, PlyrInfo_t *);
int PlyrCtrlSwitchInput(PlyrInfo_t *);
void PlyrClearPendingMsg(PlyrInfo_t *, int);
void PlyrEngageReleaseControl(PlyrInfo_t *);
void PlyrEngageShortenMessages(PlyrInfo_t *, unsigned int);

void PlyrEngageReleaseControl(PlyrInfo_t *p)
{
    AssignEngageSetMode(p, 0);
    if (p->mIdBytes[2] == ScrmGetOffenseTeam())
        AssignEngageEnd(p);
    else {
        PlyrInfo_t *other = PlyrRefGetPlayer(&p->mUnknown1036);
        if (other)
            AssignEngageEnd(other);
    }
}

void PlyrEngageShortenMessages(PlyrInfo_t *p, unsigned int count)
{
    int index = PlyrStateQueueFind(0, p->mpState, 31, 0xFFFF);
    if (index != 0xFFFF) {
        unsigned char n = p->mpState[index].mUnknown1;
        if (n) {
            if (n <= count)
                count = n - 1;
            p->mpState[index].mUnknown1 -= count;
        }
    }
    index = PlyrStateQueueFind(0, p->mpState, 33, 0xFFFF);
    if (index != 0xFFFF) {
        unsigned char n = p->mpState[index].mUnknown1;
        if (n) {
            if (n <= count)
                count = n - 1;
            p->mpState[index].mUnknown1 -= count;
        }
    }
}

int PlyrEngageEnter(PlyrInfo_t *p)
{
    p->mUnknown9[0] = 1;
    PlyrStateQueueEntry_t *m = p->mpState;
    PlyrModeState_t *s = (PlyrModeState_t *)&p->mUnknown336;
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800,
               (m->mUnknown1 << 8) | m->mUnknown2, 1.0f, p);
    p->mUnknown512.mUnknown14 = 0;
    p->mFlags &= ~4;
    m = p->mpState;
    PlyrInfo_t *other = PlyrGet(p->mIdBytes[2] ^ 1, m->mUnknown3[0]);
    PlyrRefSetPlayer(other, &s->mUnknown0Word);
    PlyrCollideAddExempt(p, other);
    unsigned short n = 0;
    unsigned short index;
    do {
        PlyrEngageKey_t *key = &_PlyrEngage_aAnimKeys[n];
        index = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, key->mKey, 0);
        ++n;
    } while (n <= 42 && index == 0xFFFF);
    s->mUnknown6 = index;
    if (index == 0xFFFF)
        s->mUnknown4 = 0;
    else {
        AnimSeq_t seq;
        if (AnimSeqHasOpcode(&seq, p->mpUnknown800[index].mUnknown4C.mpUnknown0, 0xC004))
            s->mUnknown4 = (short)AnimSeqGetOpcodeTime(p->mpUnknown800[index].mUnknown4C.mpUnknown0, 0xC004);
        else
            s->mUnknown4 = (short)AnimSeqGetLife(p->mpUnknown800[index].mUnknown4C.mpUnknown0);

    }
    s->mUnknown8Bytes[0] = 0;
    s->mUnknown8Bytes[1] = 0;
    s->mUnknown8Bytes[2] = 0;
    s->mUnknown8Bytes[3] = 0;
    s->mUnknownCByte = 0;
    s->mUnknown10 = 0;
    return 0;
}

int PlyrEngageUpdate(PlyrInfo_t *p)
{
    PlyrModeState_t *s = (PlyrModeState_t *)&p->mUnknown336;
    PlyrInfo_t *other = PlyrRefGetPlayer(&s->mUnknown0Word);
    s->mUnknown8Bytes[3] = 1;
    ++s->mUnknown10;
    int result = 0;
    if ((unsigned int)(p->mUnknown1032 - 6) <= 1)
        s->mUnknown8Bytes[0] = 1;
    if (p->mFlags & 0x800) {
        s->mUnknown8Bytes[0] = 0;
        PlyrEngageReleaseControl(p);
        if (!s->mUnknown8Bytes[1] && p->mIdBytes[2] == ScrmGetOffenseTeam() && AnimStGetCurrentState(p->mpUnknown792) == 56) {
            GameEventRecord_t *record = GameEventNewRecord();
            PlyrRefSetPlayer(p, &record->mUnknown0);
            record->mUnknownC = p->mMotion.mPos.mX;
            record->mUnknown10 = p->mMotion.mPos.mY;
            record->mUnknown14 = 37;
            GameEventCommit();
            s->mUnknown8Bytes[1] = 1;
        }
        if (!s->mUnknown8Bytes[2] && p->mIdBytes[2] == ScrmGetOffenseTeam() && AnimStGetCurrentState(p->mpUnknown792) != 56)
            s->mUnknown8Bytes[2] = 1;
    }
    if (other && other->mpState->mId == 32 && PlyrRefGetPlayer(&other->mUnknown336) == p) {
        PlyrCollideAddExempt(p, other);
        PlyrCollideAddExempt(other, p);
    }
    if (p->mUnknown9[0] != 1) {
        p->mUnknown772 = 1.0f;
        PlyrEngageReleaseControl(p);
        PlyrCollideRemoveExempt(p, other);
        s->mUnknown8Bytes[0] = 1;
        PlyrStateMsg_t m;
        memset(&m, 0, 4);
        m.mId = 11;
        m.mUnknown1[0] = p->mUnknown9[0];
        PlyrStateQueueReplaceHead(0, p->mpState, &m, p);
    }
    if ((unsigned int)s->mUnknown10 % 5 == 0 && (unsigned int)s->mUnknown10 > 4 &&
        p->mIdBytes[2] == ScrmGetDefenseTeam() && !(p->mFlags & 0x400) && !s->mUnknownCByte &&
        (AnimStGetCurrentState(p->mpUnknown792) == 55 || AnimStGetCurrentState(p->mpUnknown792) == 49 ||
         AnimStGetCurrentState(p->mpUnknown792) == 52 || AnimStGetCurrentState(p->mpUnknown792) == 150 ||
         AnimStGetCurrentState(p->mpUnknown792) == 147) && (p->mUnknown1032 == 4 || p->mUnknown1032 == 6)) {
        PlyrInfo_t *ball = BallGetCurrentHolder();
        if (ball) {
            int lower = ball->mMotion.mPos.mY + 2.0f > p->mMotion.mPos.mY;
            if (!ball->mUnknown2914 && !(ball->mFlags & 0x8000)) {
                if (PlyrEngageTryShed(p, 8)) {
                    s->mUnknownCByte = 1;
                    return 0;
                }
            } else if (!ball->mUnknown2914 || !lower) {
                if (PlyrEngageTryShed(p, 4)) {
                    s->mUnknownCByte = 1;
                    return 0;
                }
            } else if (!(Vec2Distance(&p->mMotion.mPos, &ball->mMotion.mPos) > 5.0f)) {
                PlyrInfo_t *linked = PlyrRefGetPlayer(&p->mUnknown1036);
                if (linked) {
                    p->mUnknown344 = 1;
                    linked->mUnknown344 = 1;
                    if (PlyrEngageTryShed(p, 5)) {
                        s->mUnknownCByte = 1;
                        return 0;
                    }
                }
            } else {
                PlyrInfo_t *linked = PlyrRefGetPlayer(&p->mUnknown1036);
                if (linked && AssignEngageTryBlindBlock(linked, p)) {
                    s->mUnknownCByte = 1;
                    return 0;
                }
            }
        }
    }
    if (p->mFlags & 4) {
        if (AnimStGetCurrentState(p->mpUnknown792) == 242 && p->mIdBytes[2] == ScrmGetDefenseTeam()) {
            p->mUnknown772 = 1.0f;
            PlyrEngageReleaseControl(p);
            PlyrCollideRemoveExempt(p, other);
            s->mUnknown8Bytes[0] = 1;
            if (PlyrTackleStart(p, 2, 0))
                PlyrStateQueueRemove(0, p->mpState, 32);
            p->mFlags &= ~4;
        }
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            p->mUnknown772 = 1.0f;
            PlyrEngageShortenMessages(p, (unsigned short)s->mUnknown4);
            p->mFlags &= ~0x800;
            PlyrCollideRemoveExempt(p, other);
            if (p->mUnknown1032 == 5) {
                p->mUnknown1032 = 6;
                s->mUnknown8Bytes[0] = 1;
            }
            PlyrEngageReleaseControl(p);
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown0 = 0.4f;
            result = 1;
        }
    }
    return result;
}

int PlyrEngageExit(PlyrInfo_t *p)
{
    PlyrModeState_t *s = (PlyrModeState_t *)&p->mUnknown336;
    int result = 0;
    if (s->mUnknown8Bytes[0] || p->mUnknown1032 == 6) {
        unsigned short index = s->mUnknown6;
        if (index != 0xFFFF)
            PlyrEngageShortenMessages(p, (unsigned int)AnimSeqGetTime(&p->mpUnknown800[index].mUnknown4C));
        p->mUnknown772 = 1.0f;
        PlyrEngageReleaseControl(p);
        PlyrInfo_t *other = PlyrRefGetPlayer(&s->mUnknown0Word);
        if (other)
            PlyrCollideRemoveExempt(p, other);
        result = 1;
    }
    return result;
}

int PlyrEngageInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;
    Vec3_t dir;
    dir.mY = 0.0f;
    dir.mX = 0.0f;
    PlyrModeState_t *s = (PlyrModeState_t *)&p->mUnknown336;
    if (p->mIdBytes[2] == ScrmGetDefenseTeam() &&
        (AnimStGetCurrentState(p->mpUnknown792) == 55 || AnimStGetCurrentState(p->mpUnknown792) == 49 || AnimStGetCurrentState(p->mpUnknown792) == 52)) {
        PlyrCtrlReadInput(p, &input);
        if (input.mUnknown4 != 0.0f || input.mUnknown8 != 0.0f) {
            dir.mX = input.mUnknown4;
            dir.mY = input.mUnknown8;
        } else {
            if (input.mUnknown0 & 1) dir.mY = 1.0f;
            if (input.mUnknown0 & 2) dir.mY = -1.0f;
            if (input.mUnknown0 & 4) dir.mX = -1.0f;
            if (input.mUnknown0 & 8) dir.mX = 1.0f;
        }
        if (dir.mX != 0.0f || dir.mY != 0.0f)
            p->mUnknown512.mUnknown4 = MathArcTan2(dir.mY, dir.mX);
        if (s->mUnknown8Bytes[3]) {
            int result = PlyrCtrlTryShedBlock(&input, BallGetCurrent(), p, p);
            if (result == 1)
                return 0;
        }
    }
    return PlyrCtrlSwitchInput(p);
}

int PlyrStateUpdateDefault(PlyrInfo_t *p)
{
    PlyrTryQueueMsg62(p, 0, -1);
    return 0;
}

int PlyrStateUpdateClear(PlyrInfo_t *p)
{
    PlyrClearPendingMsg(p, 0);
    p->mpState[1].mId = 0;
    return 0;
}

void PlyrStatesRegister(int kind, int enabled)
{
    if (enabled)
        PlyrStateQueueRegister(kind, &_PlyrStates_qAlternate);
    else
        PlyrStateQueueRegister(kind, &_PlyrStates_qDefault);
}

}

extern "C" {
/* Function declarations for the handler tables (register use of the slots only). */
void CarrierMoveEnter(void);
void CarrierMoveExit(void);
void CarrierMoveInput(void);
void CarrierMoveUpdate(void);
void DirectedRunEnter(void);
void DirectedRunUpdate(void);
void HandoffEnter(void);
void HandoffExit(void);
void HandoffMirrorMessage(void);
void HandoffUpdate(void);
void HuddleHoldExit(void);
void HuddleHoldUpdate(void);
void HuddleMoveAltEnter(void);
void HuddleMoveAltUpdate(void);
void HuddleMoveEnter(void);
void HuddleMoveUpdate(void);
void OptionRunEnter(void);
void OptionRunExit(void);
void OptionRunInput(void);
void OptionRunMirror(void);
void OptionRunUpdate(void);
void PursueEnter(void);
void PursueExit(void);
void PursueNotify(void);
void PursueUpdate(void);
void QbPassEnter(void);
void QbPassUpdate(void);
void RouteRunEnter(void);
void RouteRunExit(void);
void RouteRunUpdate(void);
void TurnToPlayEnter(void);
void TurnToPlayExit(void);
void TurnToPlayInput(void);
void TurnToPlayNotify(void);
void TurnToPlayUpdate(void);
void DefReactSelectInput(void);
void DefReactSelectPursueInput(void);
void PlyrCtrlRunInput(void);
void PlyrCtrlDefenseInput(void);
void PlyrCtrlStateInput(void);
void PlyrCtrlDefenseSwitchInput(void);
void PlayerActionCharAnimEnter(void);
void PlayerActionCharAnimExit(void);
void PlayerActionCharAnimUpdate(void);
void PlayerActionDropBallEnter(void);
void PlayerActionDropBallUpdate(void);
void PlayerActionDropBallExit(void);
void PlayerActionCatchEnter(void);
void PlayerActionCatchUpdate(void);
void PlayerActionCatchExit(void);
void PlayerActionDiveEnter(void);
void PlayerActionDiveUpdate(void);
void PlayerActionDiveExit(void);
void PlyrAlignEnter(void);
void PlyrAlignUpdate(void);
void PlyrAlignExit(void);
void PlyrAlignInput(void);
void PlyrWaitEnter(void);
void PlyrWaitUpdate(void);
void PlyrWaitInput(void);
void PlyrTackleEnter(void);
void PlyrTackleUpdate(void);
void PlyrTackleExit(void);
void PlyrTackleNotify(void);
void PlyrTackleInput(void);
void PlyrTurnEnter(void);
void PlyrTurnUpdate(void);
void CarrierMomentumEnter(void);
void CarrierMomentumExit(void);
void CarrierMomentumUpdate(void);
void CarrierMomentumNotify(void);
void CarrierMomentumInput(void);
void LooseBallEnter(void);
void LooseBallExit(void);
void LooseBallUpdate(void);
void LooseBallInput(void);
void PlyrStateHandlerFalse(void);
void PlyrStateExitDefault(void);
void PlyrStateNotifyDefault(void);
void PlyrStartMoveEnter(void);
void PlyrStartMoveUpdate(void);
void PlyrStartMoveMirrorMessage(void);
void CarrierJukeEnter(void);
void CarrierJukeUpdate(void);
void CarrierJukeInput(void);
void PlyrSwatEnter(void);
void PlyrSwatUpdate(void);
void PlyrSwatExit(void);
void JumpBallChaseEnter(void);
void JumpBallChaseUpdate(void);
void PlyrMoveToSpotEnter(void);
void PlyrMoveToSpotOrBlockEnter(void);
void PlyrMoveToSpotUpdate(void);
void PlyrMoveToSpotExit(void);
void PlyrMoveToSpotMirrorMessage(void);
void AssignBlockEnter(void);
void AssignBlockUpdate(void);
void AssignBlockMirrorMessage(void);
void PlyrShiftEnter(void);
void PlyrShiftUpdate(void);
void PlyrRunLegEnter(void);
void PlyrRunLegExit(void);
void PlyrRunLegUpdate(void);
void PlyrRunLegSteer(void);
void PlyrRunLegNotify(void);
void PlyrRunLegMirrorMessage(void);
void PlyrLineUpEnter(void);
void PlyrLineUpUpdate(void);
void PlyrLineUpInput(void);
void PlyrGotoPointEnter(void);
void PlyrGotoPointUpdate(void);
void PlyrMoveToPointNotify(void);
void PlyrLinemanSetEnter(void);
void PlyrLinemanSetUpdate(void);
void PlyrLinemanSetExit(void);
void PlyrEscortEnter(void);
void PlyrEscortUpdate(void);
void PlyrEscortExit(void);
void PlyrEscortMirrorMessage(void);
void PlyrBallReleaseEnter(void);
void PlyrBallReleaseUpdate(void);
void PlyrBallReleaseExit(void);
void PlyrBallReleaseInput(void);
void QbPassInput(void);
void PitchEnter(void);
void PitchUpdate(void);
void PitchMirrorMessage(void);
void PitchExit(void);
void PlyrPlayBallEnter(void);
void PlyrPlayBallUpdate(void);
void PlyrPostPlayEnter(void);
void PlyrPostPlayUpdate(void);
void PlyrPostPlayExit(void);
void PlyrSnapperSetEnter(void);
void PlyrSnapperSetUpdate(void);
void PlyrSnapperSetExit(void);
void PlyrPostPlayReactEnter(void);
void PlyrPostPlayReactUpdate(void);
void PlyrPostPlayReactExit(void);
void PlyrSpyEnter(void);
void PlyrSpyUpdate(void);
void PlyrTakeHandoffEnter(void);
void PlyrTakeHandoffUpdate(void);
void PlyrRunAheadEnter(void);
void PlyrRunAheadUpdate(void);
void PlyrTakeSnapEnter(void);
void PlyrTakeSnapUpdate(void);
void PlyrTrackTargetEnter(void);
void PlyrTrackTargetUpdate(void);
void PlyrTrackTargetExit(void);
void PlyrTrackTargetInput(void);
void PlyrPlayAnimEnter(void);
void PlyrPlayAnimUpdate(void);
void PlyrFaceAnimEnter(void);
void PlyrFaceAnimUpdate(void);
void PlyrFaceAnimInput(void);
void PlyrStateSetFlagEnter(void);
void CarrierSpinEnter(void);
void CarrierSpinUpdate(void);
void CarrierSpinInput(void);
void CarrierStiffArmEnter(void);
void CarrierStiffArmUpdate(void);
void CarrierStiffArmExit(void);
void CarrierStiffArmInput(void);
void PlyrStumbleEnter(void);
void PlyrStumbleInput(void);
void PlyrStumbleExit(void);
void CarrierTightropeEnter(void);
void CarrierTightropeUpdate(void);
void CarrierTightropeExit(void);
void CarrierTightropeInput(void);
void PlyrChaseBallEnter(void);
void PlyrChaseBallUpdate(void);
void CarrierSwitchHandEnter(void);
void CarrierSwitchHandUpdate(void);
void CarrierSwitchHandInput(void);
void PlyrCatchReachEnter(void);
void PlyrCatchReachUpdate(void);
void PlyrCatchReachInput(void);
void PlyrPointToMateEnter(void);
void PlyrPointToMateUpdate(void);
void PlyrHitStrikeEnter(void);
void PlyrHitStrikeUpdate(void);
void PlyrHitStrikeExit(void);
void PlyrHitStrikeInput(void);
void PlyrHitImpactEnter(void);
void PlyrHitImpactUpdate(void);
void PlyrHitImpactExit(void);
void PlyrHitImpactInput(void);
void AssignZoneEnter(void);
void AssignZoneUpdate(void);
void AssignZoneMirrorMessage(void);
void AssignZoneUpperEnter(void);
void AssignZoneUpperUpdate(void);
void AssignZoneUpperMirrorMessage(void);
void PlyrShoveEnter(void);
void PlyrShoveUpdate(void);
void PlyrShoveExit(void);
void PlyrShoveInput(void);
void PlyrShoveNotify(void);
void PlyrChaseCarrierEnter(void);
void PlyrChaseCarrierUpdate(void);
void GetOpenEnter(void);
void GetOpenUpdate(void);
void PlayerCutEnter(void);
void PlayerCutUpdate(void);
void PlayerCutExit(void);
void PlayerCutMirrorMessage(void);
void CarrierRunEnter(void);
void CarrierRunExit(void);
void CarrierRunUpdate(void);
void CarrierRunNotify(void);
void CarrierRunInput(void);
void PassBlockEnter(void);
void PassBlockUpdate(void);
void PassBlockExit(void);
void PassBlockInput(void);

PlyrStateHandlers_t _PlyrStates_aHandlers[98] = {
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)CarrierRunEnter, (void *)CarrierRunExit, (void *)CarrierRunUpdate, (void *)CarrierRunInput, (void *)CarrierRunNotify, 0}},
    {{(void *)PursueEnter, (void *)PursueExit, (void *)PursueUpdate, (void *)DefReactSelectPursueInput, (void *)PursueNotify, 0}},
    {{(void *)PlyrRunLegEnter, (void *)PlyrRunLegExit, (void *)PlyrRunLegUpdate, (void *)PlyrCtrlStateInput, (void *)PlyrRunLegNotify, (void *)PlyrRunLegMirrorMessage}},
    {{(void *)PlyrRunLegEnter, (void *)PlyrRunLegExit, (void *)PlyrRunLegSteer, (void *)PlyrCtrlRunInput, (void *)PlyrRunLegNotify, (void *)PlyrRunLegMirrorMessage}},
    {{(void *)PlyrSwatEnter, (void *)PlyrSwatExit, (void *)PlyrSwatUpdate, (void *)PlyrCtrlSwitchInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrTurnEnter, (void *)PlyrStateExitDefault, (void *)PlyrTurnUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrLineUpEnter, (void *)PlyrStateExitDefault, (void *)PlyrLineUpUpdate, (void *)PlyrLineUpInput, (void *)PlyrMoveToPointNotify, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrPlayAnimEnter, (void *)PlyrStateExitDefault, (void *)PlyrPlayAnimUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)CarrierMomentumEnter, (void *)CarrierMomentumExit, (void *)CarrierMomentumUpdate, (void *)CarrierMomentumInput, (void *)CarrierMomentumNotify, 0}},
    {{(void *)TurnToPlayEnter, (void *)TurnToPlayExit, (void *)TurnToPlayUpdate, (void *)TurnToPlayInput, (void *)TurnToPlayNotify, 0}},
    {{(void *)PlyrTackleEnter, (void *)PlyrTackleExit, (void *)PlyrTackleUpdate, (void *)PlyrTackleInput, (void *)PlyrTackleNotify, 0}},
    {{(void *)HuddleMoveEnter, (void *)PlyrStateExitDefault, (void *)HuddleMoveUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrMoveToPointNotify, 0}},
    {{(void *)HuddleMoveAltEnter, (void *)PlyrStateExitDefault, (void *)HuddleMoveAltUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrMoveToPointNotify, 0}},
    {{(void *)PlyrBallReleaseEnter, (void *)PlyrBallReleaseExit, (void *)PlyrBallReleaseUpdate, (void *)PlyrBallReleaseInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrHitImpactEnter, (void *)PlyrHitImpactExit, (void *)PlyrHitImpactUpdate, (void *)PlyrHitImpactInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrHitStrikeEnter, (void *)PlyrHitStrikeExit, (void *)PlyrHitStrikeUpdate, (void *)PlyrHitStrikeInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)QbPassEnter, (void *)PlyrStateExitDefault, (void *)QbPassUpdate, (void *)QbPassInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)RouteRunEnter, (void *)RouteRunExit, (void *)RouteRunUpdate, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, (void *)PlyrRunLegMirrorMessage}},
    {{(void *)PlayerCutEnter, (void *)PlayerCutExit, (void *)PlayerCutUpdate, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, (void *)PlayerCutMirrorMessage}},
    {{(void *)GetOpenEnter, (void *)PlyrStateExitDefault, (void *)GetOpenUpdate, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)AssignBlockEnter, (void *)PlyrStateExitDefault, (void *)AssignBlockUpdate, (void *)DefReactSelectInput, (void *)PlyrStateNotifyDefault, (void *)AssignBlockMirrorMessage}},
    {{(void *)PlyrChaseBallEnter, (void *)PlyrStateExitDefault, (void *)PlyrChaseBallUpdate, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrPlayBallEnter, (void *)PlyrStateExitDefault, (void *)PlyrPlayBallUpdate, (void *)PlyrCtrlDefenseInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PitchEnter, (void *)PitchExit, (void *)PitchUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, (void *)PitchMirrorMessage}},
    {{(void *)HandoffEnter, (void *)HandoffExit, (void *)HandoffUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, (void *)HandoffMirrorMessage}},
    {{(void *)PlyrTakeHandoffEnter, (void *)PlyrStateExitDefault, (void *)PlyrTakeHandoffUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, (void *)PlyrRunLegMirrorMessage}},
    {{(void *)PlayerActionCatchEnter, (void *)PlayerActionCatchExit, (void *)PlayerActionCatchUpdate, (void *)PlyrCtrlDefenseSwitchInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)DirectedRunEnter, (void *)PlyrStateExitDefault, (void *)DirectedRunUpdate, (void *)DefReactSelectInput, (void *)PlyrStateNotifyDefault, (void *)PlyrRunLegMirrorMessage}},
    {{(void *)PassBlockEnter, (void *)PassBlockExit, (void *)PassBlockUpdate, (void *)PassBlockInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrEngageEnter, (void *)PlyrEngageExit, (void *)PlyrEngageUpdate, (void *)PlyrEngageInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrTrackTargetEnter, (void *)PlyrTrackTargetExit, (void *)PlyrTrackTargetUpdate, (void *)PlyrTrackTargetInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)CarrierJukeEnter, (void *)PlyrStateExitDefault, (void *)CarrierJukeUpdate, (void *)CarrierJukeInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)CarrierSpinEnter, (void *)PlyrStateExitDefault, (void *)CarrierSpinUpdate, (void *)CarrierSpinInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)CarrierMoveEnter, (void *)CarrierMoveExit, (void *)CarrierMoveUpdate, (void *)CarrierMoveInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)AssignZoneEnter, (void *)PlyrStateExitDefault, (void *)AssignZoneUpdate, (void *)DefReactSelectInput, (void *)PlyrStateNotifyDefault, (void *)AssignZoneMirrorMessage}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrAlignEnter, (void *)PlyrAlignExit, (void *)PlyrAlignUpdate, (void *)PlyrAlignInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)CarrierStiffArmEnter, (void *)CarrierStiffArmExit, (void *)CarrierStiffArmUpdate, (void *)CarrierStiffArmInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrMoveToSpotEnter, (void *)PlyrMoveToSpotExit, (void *)PlyrMoveToSpotUpdate, (void *)PlyrTrackTargetInput, (void *)PlyrStateNotifyDefault, (void *)PlyrMoveToSpotMirrorMessage}},
    {{(void *)PlyrStateExitDefault, (void *)PlyrStateExitDefault, (void *)PlyrStateExitDefault, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlayerActionDropBallEnter, (void *)PlayerActionDropBallExit, (void *)PlayerActionDropBallUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlayerActionCharAnimEnter, (void *)PlayerActionCharAnimExit, (void *)PlayerActionCharAnimUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrWaitEnter, (void *)PlyrStateExitDefault, (void *)PlyrWaitUpdate, (void *)PlyrWaitInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStartMoveEnter, (void *)PlyrStateExitDefault, (void *)PlyrStartMoveUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, (void *)PlyrStartMoveMirrorMessage}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrTakeSnapEnter, (void *)PlyrStateExitDefault, (void *)PlyrTakeSnapUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)LooseBallEnter, (void *)LooseBallExit, (void *)LooseBallUpdate, (void *)LooseBallInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStumbleEnter, (void *)PlyrStumbleExit, (void *)CarrierMomentumUpdate, (void *)PlyrStumbleInput, (void *)CarrierMomentumNotify, 0}},
    {{(void *)CarrierTightropeEnter, (void *)CarrierTightropeExit, (void *)CarrierTightropeUpdate, (void *)CarrierTightropeInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrShiftEnter, (void *)PlyrStateExitDefault, (void *)PlyrShiftUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrPostPlayEnter, (void *)PlyrPostPlayExit, (void *)PlyrPostPlayUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrGotoPointEnter, (void *)PlyrStateExitDefault, (void *)PlyrGotoPointUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrMoveToPointNotify, 0}},
    {{(void *)PlyrStateSetFlagEnter, (void *)PlyrStateExitDefault, (void *)PlyrStateHandlerFalse, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrRunAheadEnter, (void *)PlyrRunLegExit, (void *)PlyrRunAheadUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, (void *)PlyrRunLegMirrorMessage}},
    {{(void *)PlyrLinemanSetEnter, (void *)PlyrLinemanSetExit, (void *)PlyrLinemanSetUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrSnapperSetEnter, (void *)PlyrSnapperSetExit, (void *)PlyrSnapperSetUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)HuddleHoldExit, (void *)HuddleHoldUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrMoveToSpotOrBlockEnter, (void *)PlyrMoveToSpotExit, (void *)PlyrMoveToSpotUpdate, (void *)PlyrTrackTargetInput, (void *)PlyrStateNotifyDefault, (void *)PlyrMoveToSpotMirrorMessage}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateUpdateDefault, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrPointToMateEnter, (void *)PlyrStateExitDefault, (void *)PlyrPointToMateUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrSpyEnter, (void *)PlyrStateExitDefault, (void *)PlyrSpyUpdate, (void *)DefReactSelectInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)CarrierSwitchHandEnter, (void *)PlyrStateExitDefault, (void *)CarrierSwitchHandUpdate, (void *)CarrierSwitchHandInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrFaceAnimEnter, (void *)PlyrStateExitDefault, (void *)PlyrFaceAnimUpdate, (void *)PlyrFaceAnimInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrCatchReachEnter, (void *)PlyrStateExitDefault, (void *)PlyrCatchReachUpdate, (void *)PlyrCatchReachInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateHandlerFalse, (void *)PlyrStateUpdateClear, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrEscortEnter, (void *)PlyrEscortExit, (void *)PlyrEscortUpdate, (void *)PlyrCtrlStateInput, (void *)PlyrStateNotifyDefault, (void *)PlyrEscortMirrorMessage}},
    {{(void *)OptionRunEnter, (void *)OptionRunExit, (void *)OptionRunUpdate, (void *)OptionRunInput, (void *)PlyrStateNotifyDefault, (void *)OptionRunMirror}},
    {{(void *)AssignZoneUpperEnter, (void *)PlyrStateExitDefault, (void *)AssignZoneUpperUpdate, (void *)DefReactSelectInput, (void *)PlyrStateNotifyDefault, (void *)AssignZoneUpperMirrorMessage}},
    {{(void *)PlyrPostPlayReactEnter, (void *)PlyrPostPlayReactExit, (void *)PlyrPostPlayReactUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlayerActionDiveEnter, (void *)PlayerActionDiveExit, (void *)PlayerActionDiveUpdate, (void *)PlyrCtrlSwitchInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)JumpBallChaseEnter, (void *)PlyrStateExitDefault, (void *)JumpBallChaseUpdate, (void *)DefReactSelectInput, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlyrShoveEnter, (void *)PlyrShoveExit, (void *)PlyrShoveUpdate, (void *)PlyrShoveInput, (void *)PlyrShoveNotify, 0}},
    {{(void *)PlyrChaseCarrierEnter, (void *)PlyrStateExitDefault, (void *)PlyrChaseCarrierUpdate, (void *)PlyrCtrlDefenseInput, (void *)PlyrStateNotifyDefault, 0}},
};
PlyrStateHandlers_t _PlyrStates_aAltHandlers[2] = {
    {{(void *)PlyrStateHandlerFalse, (void *)PlyrStateExitDefault, (void *)PlyrStateHandlerFalse, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
    {{(void *)PlayerActionCharAnimEnter, (void *)PlayerActionCharAnimExit, (void *)PlayerActionCharAnimUpdate, (void *)PlyrStateHandlerFalse, (void *)PlyrStateNotifyDefault, 0}},
};
}
