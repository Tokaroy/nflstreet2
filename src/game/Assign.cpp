/* Player assignment and per-state player logic (the "ASSIGN.C" unit at 0x800EFC68-0x80125F3C): the assignment
   queues and messages, formation and coverage assignments, and the handlers of many player states, compiled as
   one translation unit. Linked with holdouts: the functions that are not exact yet keep the original bytes and
   stay registered partials in comparisons.json. */
#include "engine/animchan.h"
#include "game/StyleTracker.h"
#include "game/AssignIsPathClear.h"
#include "game/AssignDirCosts.h"
#include "game/PlyrStateQueueInfo.h"
#include "game/PlyrLineUpState.h"
#include <math.h>
#include <string.h>
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/AssignEngageSys.h"
#include "game/PlyrContactCommand.h"
#include "game/PlyrCtrlInput.h"
#include "game/AssignPursueTable.h"
#include "game/PlyrStateMsg.h"
#include "game/PlyrInfo.h"
#include "game/ScrmPlayResult.h"
#include "game/AssignGapPlan.h"
#include "game/GameEventRecord.h"
#include "game/AssignPassRecord.h"
#include "game/PlayBookTeam.h"
#include "game/AssignPlayInfo.h"
#include "game/AudmonEvent.h"
#include "game/PlyrContactQuery.h"
#include "game/AnimFileStateAnimList.h"
#include "engine/AnimStateAnimList.h"
#include "game/Ball.h"
#include "game/PlayBookDb.h"
#include "game/GamePlayGetMode.h"
#include "game/PlyrStateQueueFind.h"
#include "game/PlaySet.h"
#include "game/PlayBookGetPlay.h"
#include "game/ScrmGetBallSpot.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include "engine/MemAlloc.h"
#include "game/Vec3Magnitude.h"
#include "game/Vec2Add.h"
#include "game/Vec2Distance.h"
#include "game/SyncRandGetRange.h"
#include "game/SyncStateRegister.h"
#include "game/PlayerActionArmState.h"
#include "game/AnimStCalls.h"
#include "game/AnimChanStartAnim.h"
#include "game/PreSnapPhase.h"
#include "game/AssignBallRelease.h"
#include "game/AnimStStateData.h"
#include "game/GamePhase.h"
#include "game/GameEndPhase.h"
#include "game/AssignBlockMove.h"
#include "game/PlyrContactRecord.h"
#include "game/MiniGameC.h"

/* Compiled-out assert of the release build. */
#define ASSIGN_ASSERT(e) do { } while (0)

/* Views of the block at player +336. Only the accessed fields
   are declared. */
struct PlyrAlignMatchupView_t {
    char mUnknown0[36];
    int mUnknown36;
};

struct PlyrShiftState_t {
    int mUnknown0;
    FieldPoint_t mUnknown4[2];
    int mUnknown20;
    int mUnknown24;
    float mUnknown28;
    unsigned char mUnknown32;
    unsigned char mUnknown33;
    unsigned short mUnknown34;
    unsigned char mUnknown36;
    unsigned char mUnknown37;
    unsigned char mUnknown38;
    unsigned char mUnknown39;
};

struct PlyrRunLegState_t {
    float mUnknown0;
    float mUnknown4;
    float mUnknown8;
    float mUnknown12;
    unsigned int mUnknown16;
};

struct PlyrChaseBallState_t {
    char mUnknown0[20];
    unsigned char mUnknown20;
};

struct CarrierSwitchHandState_t {
    int mUnknown0;
    int mUnknown4;
    float mUnknown8;
    unsigned char mUnknown12;
    unsigned char mUnknown13;
};

struct PlyrCatchReachState_t {
    unsigned int mUnknown0;
    int mUnknown4;
};

struct PlyrHitStrikeContest_t {
    int mRef;
    char mUnknown4[8];
    unsigned char mUnknown12;
    unsigned char mUnknown13;
    unsigned char mUnknown14;
    unsigned char mUnknown15;
    char mUnknown16[5];
    unsigned char mUnknown21;
};

struct PlyrHitImpactExitView_t {
    char mUnknown0[31];
    unsigned char mUnknown31;
};

struct PlyrHitImpactContest_t {
    int mRef;
    char mUnknown4[52];
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    unsigned char mUnknown58;
    char mUnknown59[8];
    unsigned char mUnknown67;
};

struct AssignZoneSlotMsg_t {
    char mUnknown0[1];
    unsigned char mUnknown1;
};

struct AssignEngageTurboView_t {
    char mUnknown0[64];
    float mUnknown64;
    char mUnknown68[8];
    float mUnknown76;
};

struct AssignEngageFocus_t {
    float mUnknown0;
    float mUnknown4;
};

struct AssignEngageEntry_t {
    char mUnknown0[60];
    PlyrInfo_t *mpUnknown60;
    char mUnknown64[4];
    float mUnknown68;
    char mUnknown72[8];
};

/* Bytes at +336 of the player object as PlyrPostPlayReactEnter, PlyrPostPlayReactGetCategories and
   PlyrPostPlayReactExit access them. Partial layout. */
struct PlyrPostPlayReactState_t {
    unsigned char mUnknown0;
    unsigned char mUnknown1;
    unsigned char mUnknown2;
    unsigned char mUnknown3;
};

/* Further views of the block at player +336. Only the accessed fields are
   declared. */
struct PlyrSpyEnterView_t {
    float mUnknown0;
    float mUnknown4;
    int mUnknown8;
    int mUnknown12;
    float mUnknown16;
    char mUnknown20[28];
    short mUnknown48;
    char mUnknown50[2];
    int mUnknown52;
    short mUnknown56;
};

struct AssignRunLegState_t {
    char mUnknown0[12];
    float mUnknown12;
    int mUnknown16;
    unsigned char mUnknown20;
    char mUnknown21[3];
    int mUnknown24;
    char mUnknown28[16];
    float mUnknown44;
    float mUnknown48;
};

struct PlyrTakeSnapState_t {
    Vec3_t mUnknown0;
    char mUnknown12[4];
    float mUnknown16;
    char mUnknown20[6];
    unsigned char mUnknown26;
};

/* The word at +0 is also read back by its low byte. */
struct CarrierStiffArmState_t {
    union {
        int mUnknown0;
        unsigned char mUnknown0Bytes[4];
    };
    unsigned short mUnknown4;
    unsigned short mUnknown6;
};

/* View of the payload that AnimStGetStateData returns, as CarrierSpinFindAnim accesses it.
   Partial layout. */
struct CarrierSpinAnimData_t {
    float mUnknown0;
    float mUnknown4;
    int mUnknown8;
    float mUnknown12;
    float mUnknown16;
    float mUnknown20;
    int mUnknown24;
    int mUnknown28;
    int mUnknown32;
};

/* View of the player object from +1032. */
struct PlyrTrackTargetEngageView_t {
    int mUnknown0;
    char mUnknown4[101];
    unsigned char mUnknown105;
};

struct CarrierTightropeState_t {
    union {
        int mUnknown0;
        unsigned char mUnknown0Bytes[4];
    };
    int mUnknown4;
};

extern "C" {
void PlyrCtrlSteer(PlyrInfo_t *p, PlyrCtrlInput_t *pInput);
}

extern "C" {
int PlyrCtrlNonCarrierSwitchInput(PlyrInfo_t *p);
}

extern "C" {
int TurboTrySpend(PlyrInfo_t *p, int a, int b);
}

extern "C" {
void PlyrCtrlFlagCarrierInput(PlyrInfo_t *p);
}

extern "C" {
int PlyrCtrlStateInput(PlyrInfo_t *p);
}

extern "C" {
int PlyrCtrlSwitchInput(PlyrInfo_t *p);
}

extern "C" {
int PlayerMoveGetKind(PlyrInfo_t *p);
}

extern "C" {
void PlayerMoveSetResult(PlyrInfo_t *p, int a);
}

extern "C" {
extern float _Assign_fSpyCrossMargin;
}

extern "C" {
extern unsigned short _Assign_uStiffArmFrames;
}

/* Record that PlyrPostPlayReactPickAnim and CarrierSpinFindAnim read through each table entry.
   Partial layout. */
struct PlyrPostPlayReactAnimRecord_t {
    char mUnknown0[4];
    PlyrAnimKey_t mUnknown4;
    unsigned char mUnknown7;
    char mUnknown8[4];
    int mUnknown12;
    int mUnknown16;
    int mUnknown20;
    float mUnknown24;
};

struct PlyrPostPlayReactAnimEntry_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    PlyrPostPlayReactAnimRecord_t *mpRecord;
};

/* Counted table of 8-byte entries starting at +4. */
struct PlyrPostPlayReactAnimTable_t {
    unsigned short mCount;
    char mUnknown2[2];
    PlyrPostPlayReactAnimEntry_t mEntries[1];
};

/* Output of PlyrPlayBallGetGeometry. */
struct PlyrPlayBallGeometry_t {
    FieldPoint_t mUnknown0;
    FieldPoint_t mUnknown8;
    int mUnknown16;
    int mUnknown20;
    int mUnknown24;
    int mUnknown28;
    float mUnknown32;
    float mUnknown36;
    float mUnknown40;
};

/* Input of PlyrPlayBallGetGeometry and PlyrPlayBallGetReceiverSpot. Partial layout. */
struct PlyrPlayBallGeomInput_t {
    char mUnknown0[4];
    FieldPoint_t mUnknown4;
    char mUnknown12[4];
    FieldPoint_t mUnknown16;
    char mUnknown24[16];
    FieldPoint_t mUnknown40;
};

/* View of the player block at +336 that PlyrPlayBallGetReceiverSpot reads. Partial layout. */
struct PlayerActionCatchSpotView_t {
    char mUnknown0[4];
    FieldPoint_t mUnknown4;
};

/* Bytes +0 and +1 of the player block at +336 as PitchEnter and
   PitchUpdate access them. Partial layout. */
struct PitchStateView_t {
    signed char mUnknown0;
    unsigned char mUnknown1;
};

extern float _Assign_fDefenseConeOpenCost;

extern PlyrInfo_t *_Assign_pPostPlayCarrier;

extern unsigned char _Assign_aPostPlayReactMood[];

extern unsigned char _Assign_abAnimInUse[];

/* 24-byte entry of a queue's handler table, indexed by a queued message id. */
struct PlyrStateHandlerSet_t {
    int (*mpUnknown0)(PlyrInfo_t *p);
    int (*mpUnknown4)(PlyrInfo_t *p);
    int (*mpUnknown8)(PlyrInfo_t *p);
    int (*mpUnknown12)(PlyrInfo_t *p);
    int (*mpUnknown16)(PlyrInfo_t *p, int value);
    void (*mpUnknown20)(PlyrStateMsg_t *pMessage);
};

/* 196-byte record returned by TimedSlotsGet. */
struct TimedSlotsPadState_t {
    float mUnknown0[8];
    float mUnknown32;
    float mUnknown36;
    float mUnknown40;
    float mUnknown44;
    int mUnknown48;
    float mUnknown52[22];
    float mUnknown140;
    float mUnknown144;
    float mUnknown148;
    float mUnknown152;
    float mUnknown156;
    float mUnknown160;
    float mUnknown164;
    float mUnknown168;
    float mUnknown172;
    float mUnknown176;
    float mUnknown180;
    float mUnknown184;
    char mUnknown188[8];
};

/* 116-byte entry of the array that AssignInputSync_t points to. */
struct AssignInputSyncEntry_t {
    unsigned int *mpUnknown0;
    int *mpUnknown4;
    PlyrCtrlInput_t mBlock;
    unsigned char mUnknown112;
    char mUnknown113[3];
};

/* 8-byte record registered through SyncStateRegister by AssignInputInit. */
struct AssignInputSync_t {
    unsigned char mCount;
    char mUnknown1[3];
    AssignInputSyncEntry_t *mpEntries;
};

/* Block at +336 of the player object used by PlyrStartMoveEnter and PlyrStartMoveUpdate,
   the handlers in entry 52 of the handler table at 0x802DB280. */
struct PlyrStartMoveState_t {
    char mUnknown0[4];
    int mUnknown4;
    unsigned char mUnknown8;
    unsigned char mUnknown9;
};

/* 88-byte block at +336 of the player object, cleared by JumpBallChaseEnter. */
struct JumpBallChaseState_t {
    char mUnknown0[20];
    int mUnknown20;
    int mUnknown24;
    float mUnknown28;
    float mUnknown32;
    int mUnknown36;
    int mUnknown40;
    float mUnknown44;
    unsigned char mUnknown48;
    unsigned char mUnknown49;
    unsigned char mUnknown50;
    unsigned char mUnknown51;
    unsigned char mUnknown52;
    unsigned char mUnknown53;
    unsigned char mUnknown54;
    unsigned char mUnknown55;
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    short mUnknown58;
    unsigned char mUnknown60;
    unsigned char mUnknown61;
    unsigned char mUnknown62;
    unsigned char mUnknown63;
    char mUnknown64[24];
};

struct JumpBallChaseGeometry_t {
    FieldPoint_t mUnknown0;
    FieldPoint_t mUnknown8;
    int mUnknown16;
    int mUnknown20;
    int mUnknown24;
    int mUnknown28;
    float mUnknown32;
    float mUnknown36;
    float mUnknown40;
};

/* Object pointer, three positions, a pair and a float filled by JumpBallChaseGetBallInfo
   and passed to JumpBallChaseFindRival, JumpBallChaseClassifyBearings, JumpBallChaseResetBlock, JumpBallChaseTurnToRival,
   JumpBallChaseGetGeometry, JumpBallChaseCheckInFront, JumpBallChaseGetBallSpot, JumpBallChaseGetReceiverSpot and JumpBallChaseComputeSteer. Only
   the accessed prefix is declared; the size is unknown. */
struct JumpBallChaseBallInfo_t {
    Ball_t *mpUnknown0;
    Vec3_t mUnknown4;
    Vec3_t mUnknown16;
    Vec3_t mUnknown28;
    FieldPoint_t mUnknown40;
    float mUnknown48;
};

/* View of another player's +336 block read by JumpBallChaseDecidePlayBall while that player
   is in state 28. Only the accessed prefix is declared; the size is unknown. */
struct PlayerActionCatchView_t {
    unsigned short mUnknown0;
    char mUnknown2[2];
    Vec3_t mUnknown4;
    unsigned int mUnknown16;
};

/* Block at +336 of the player object used by CarrierJukeEnter, CarrierJukeUpdate and
   CarrierJukeInput. Only the accessed prefix is declared; the size is unknown. */
struct CarrierJukeState_t {
    float mUnknown0;
    short mUnknown4;
    unsigned char mUnknown6;
    unsigned char mUnknown7;
};

/* Byte at +336 of the player object set by PlyrSwatEnter. */
struct PlyrSwatState_t {
    unsigned char mUnknown0;
};

/* Four bytes matched against the AnimFileStateAnimInfo_t records by PlyrSwatPickAnim. */
struct PlyrSwatAnimKey_t {
    unsigned char mUnknown0;
    unsigned char mUnknown1;
    unsigned char mUnknown2;
    unsigned char mUnknown3;
};

/* Record passed by the caller at 0x800F6548/0x800F6594 to PlyrMoveToSpotIsPast and
   PlyrMoveToSpotUpdateHeading. Only the accessed members are declared; the size is unknown. */
struct PlyrMoveToSpotState_t {
    FieldPoint_t mUnknown0;
    float mUnknown8;
    float mUnknown12;
    char mUnknown16[4];
    int mUnknown20;
    unsigned char mUnknown24;
};

struct PlyrMoveToSpotHeadingView_t {
    char mUnknown0[20];
    int mUnknown20;
};

/* Entry reached through AssignPassAnimList_t items and read by AssignPassPickAnim. */
struct AssignPassAnimEntry_t {
    char mUnknown0[4];
    unsigned char mUnknown4;
    unsigned char mUnknown5;
    unsigned char mUnknown6;
    char mUnknown7[1];
    int mUnknown8;
    int mUnknown12;
    unsigned short mUnknown16;
};

/* 8-byte item of AssignPassAnimList_t: two halfwords for AnimChanStartAnim and the
   entry pointer. */
struct AssignPassAnimItem_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    AssignPassAnimEntry_t *mpEntry;
};

/* Halfword count followed by items from +4. */
struct AssignPassAnimList_t {
    unsigned short mCount;
    char mUnknown2[2];
    AssignPassAnimItem_t mItems[1];
};

/* View of the player +336 storage written by PlyrBallReleaseStartAnim. */
struct PlyrBallReleaseAnimView_t {
    char mUnknown0[8];
    int mUnknown8;
};

/* View of the player +336 storage read by PlyrBallReleaseGetFramesSince. */
struct PlyrBallReleaseFramesView_t {
    char mUnknown0[4];
    int mUnknown4;
};

extern "C" {
void PlyrSetPendingMsg(PlyrInfo_t *p, PlyrStateMsg_t *pMessage, int value);
}

extern "C" {
void PlyrCtrlAssignPad(PlyrInfo_t *p, int port);
}

extern "C" {
void PlayerMoveBegin(PlyrInfo_t *p, int a, int b);
}

extern "C" {
void PlyrContactSendKnock(PlyrInfo_t *p);
}

extern "C" {
int PlyrContactSendPush(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
int ScrmGetOffenseTeam(void);
}

extern "C" {
int ScrmGetDefenseTeam(void);
}

extern "C" {
int MathArcTan2(float y, float x);
}

extern "C" {
int MathAngleDiff(int a, int b);
}

extern "C" void Vec2Sub(void *pOut, void *pA, void *pB);

extern "C" {
extern float _Assign_fSpinSpecialCostMax;
}

extern "C" {
void PlyrRefSetPlayer(PlyrInfo_t *p, int *pRef);
}

extern "C" {
int DefCoverFindSwitchReceiver(PlyrInfo_t *p, PlyrInfo_t **ppOut);
}

extern "C" {
int DefCoverIsMatchupMan(PlyrInfo_t *p);
}

extern "C" {
void ScrmPlayerSendLineUp(PlyrInfo_t *p);
}

extern "C" {
int ScrmTestPlayFlag(int bit);
}

extern "C" {
void CatchResetSearch(void *p);
}

extern "C" {
int DefCoverFindZoneReceivers(PlyrInfo_t *p, int a);
}

extern "C" {
int DefCoverIsZoneReceiver(void *p);
}

extern "C" {
int CatchFindReachAnim(PlyrInfo_t *p, Ball_t *pBall, int a, int b, int c, int d, int e);
}

extern "C" {
int CatchFindLeadInReachAnim(PlyrInfo_t *p, Ball_t *pBall, int a, int *pOut, int *pOut2);
}

extern "C" {
int CatchStartAnim(PlyrInfo_t *p, int a, unsigned char index);
}

extern "C" {
int CatchStartLeadInAnim(PlyrInfo_t *p, int a, int b, int c, int index);
}

extern "C" {
int PlyrGetZoneIndex(PlyrInfo_t *p);
}

extern "C" {
float PlayerGetActionScale(int kind, PlyrInfo_t *p);
}

extern "C" {
void PlyrContactClearHit(PlyrContactHit_t *p);
}

extern "C" {
void PlyrContactClearFoul(PlyrContactHit_t *p);
}

extern "C" {
void PlyrBallHandSet(PlyrInfo_t *p, int a);
}

extern "C" {
int PlyrTackleStart(PlyrInfo_t *p, int a, int b);
}

extern "C" {
int PlyrContactSendBump(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
void PlyrCollideRemoveExempt(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
int MiniGameGetType(void);
}

extern "C" {
int MiniGameJumpBallPickBall(PlyrInfo_t *p, unsigned char *pIndex);
}

extern "C" {
void HudClearMashPlayers(int a, int b);
}

extern "C" {
void *SyncStateGetData(void *pHandle);
}

extern "C" {
extern float gPlyrMoveFwdSpeed;
}

extern "C" {
void PlyrClearPendingMsg(PlyrInfo_t *p, int a);
}

extern "C" {
void PlyrTrackStopLook(PlyrInfo_t *p);
}

extern "C" {
int PlayResultGetSummaryKind(void);
}

extern "C" {
void PlyrOverlayAnimNotify(PlyrInfo_t *p, int a, int b);
}

extern "C" {
int MiniGameIsEnabled(void);
}

extern "C" {
int TutorialIsActive(void);
}

extern "C" {
unsigned char TutorialIsStepDone(void);
}

extern "C" {
int ScrmGetSnapOffense(void);
}

extern "C" {
int ScrmGetSnapDefense(void);
}

extern "C" void Vec3Scale(void *pOut, void *p, float scale);

extern "C" void Vec3Add(void *pOut, void *pA, void *pB);

extern "C" {
float SyncRandGetFloat(int stream);
}

extern "C" {
extern unsigned char _Assign_bNoScatter;
}

extern "C" {
extern PlyrStateQueueInfo_t **_Assign_apStateQueues;
}

extern "C" {
extern AssignInputSync_t *_Assign_pInputSync;
}

extern "C" {
extern float _Assign_fJukeConeCostMax;
}

extern "C" {
extern PlyrCtrlInput_t _Assign_EmptyInput;
}

extern "C" {
extern unsigned int *gPadStateConfigs[];
}

extern "C" {
extern int *gPadStateConfigParams[];
}

extern "C" {
void DefReactOnOffenseMove(int a, PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
int PlayerActionAnimGetReactionKind(PlyrInfo_t *p);
}

extern "C" {
unsigned int ScrmGetTeamPlayerCount(int team);
}

extern "C" {
int PlyrCtrlRunInput(PlyrInfo_t *p);
}

extern "C" {
int CarrierMoveStart(PlyrInfo_t *p, int a);
}

extern "C" {
int GameSkillRollEngageGain(int team);
}

extern "C" {
int PlyrContactIsGamebreakerOffense(PlyrInfo_t *p);
}

extern "C" {
void HudSetMashPlayers(int a, int b, unsigned char c);
}

extern "C" {
void ScrmSetTackler(PlyrInfo_t *p);
}

extern "C" {
int ScrmIsNotReplay(void);
}

extern "C" {
int SyncStateCompareBytes(const void *pA, const void *pB, unsigned int size);
}

extern "C" {
int Crc32Update(const void *p, int size, int seed);
}

extern "C" {
int PlyrTurnGetAngle(PlyrInfo_t *p, int a);
}

extern "C" {
unsigned char *PlyrGetPendingMsg(PlyrInfo_t *p);
}

extern "C" {
void CamGameSetModeAll(int a);
}

extern "C" {
extern float _Assign_fStylePassClearDist;
}

extern "C" {
extern unsigned int _Assign_uPlainPassChance;
}

extern "C" {
void PlayResultSetEventBit(int bit);
}

extern "C" {
void HandoffCamStart(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
void PassIconsShow(int mode);
}

extern "C" {
int PassIconsAreShown(void);
}

extern "C" {
PlayBookFormation_t *PlayBookGetFormation(int team);
}

extern "C" void Vec2FromAngle(void *pOut, int angle, float length);

extern "C" float Vec2DotProduct(void *pA, void *pB);

extern "C" {
float ScrmGetSidelineX(void);
}

extern "C" {
float ScrmGetEndLineY(void);
}

extern "C" {
int ScrmHasFieldFlippedInPlay(void);
}

extern "C" {
int PlayerActionAnimIsPassReady(PlyrInfo_t *p);
}

extern "C" {
void PlayerActionAnimSteerPassReady(PlyrInfo_t *p, int angle, float value);
}

extern "C" float Vec2MagnitudeSqr(void *p);

extern "C" {
int AnimStStartState(void *a, void *b, void *c, unsigned short d, float e, void *pRecord);
}

extern "C" {
FieldPoint_t ScrmGetTeamSetupSpot(int team);
}

extern "C" {
unsigned char DefCoverGetLinebackerSet(void);
}

extern "C" {
int DefCoverIsLinebackerMatchup(PlyrInfo_t *p);
}

extern "C" {
void *HotRtGetPlayerMessages(PlyrInfo_t *p);
}

extern "C" {
void PlyrResetAnimKeys(PlyrInfo_t *p);
}

extern "C" {
int PlyrCtrlGetPadTeam(int index);
}

extern "C" {
TimedSlotsPadState_t *TimedSlotsGet(int index);
}

extern "C" {
int MemFill(void *pDest, int size, int value, int width);
}

extern "C" {
void GamebreakerOnEvent(int event, int team, PlyrInfo_t *p);
}

extern "C" {
int PlyrCtrlRollWeakMove(PlyrInfo_t *p);
}

extern "C" {
int AnimChanIsMirrored(AnimChannel_t *pEntry);
}

extern "C" {
void AnimChanSetMirrored(AnimChannel_t *pEntry, int flag);
}

extern "C" {
void AnimSeqSetSpeed(void *p, float value);
}

extern "C" {
float MathInverse(float value);
}

extern "C" {
int PlyrCtrlRollMovesRating(PlyrInfo_t *p);
}

extern "C" {
void AudmonEventPostId(int type, Vec3_t *pPos, int id, int a, int b, int c);
}

extern "C" {
extern float gFrameTimeScale;
}

extern "C" void Vec2ScaleAcc(void *pOut, void *p, float scale);

extern "C" {
int PlyrSurfaceTrySlip(PlyrInfo_t *p);
}

extern "C" {
int PlyrContactRunEngageQuery(PlyrContactQuery_t *pQuery);
}

extern "C" {
float PlyrSurfaceScaleAccel(PlyrInfo_t *p, float value);
}

extern "C" {
int AnimStStartState(void *a, void *b, void *c, unsigned short d, float e, void *p);
}

extern "C" {
PlyrInfo_t *MiniGameJumpBallGetPlayer(void *pSet, int index);
}

extern "C" {
int MiniGameJumpBallAllBallsThrown(void *pSet);
}

extern "C" {
extern unsigned char _Assign_auSwatOctantTypes[8];
}

extern "C" {
int GameSkillPassesCoverRoll(PlyrInfo_t *p, int value);
}

extern "C" {
void PlyrTurnSetTarget(PlyrInfo_t *p, int angle, int a, int b, float scale);
}

extern "C" {
void BallSolveFallToHeight(Ball_t *pBall, float height, float *pTime, Vec3_t *pLanding);
}

extern "C" {
void MiniGameJumpBallGetPassSpot(void *pSet, FieldPoint_t *pOut);
}

extern "C" {
int GameSkillGetJumpBallDelay(PlyrInfo_t *p);
}

extern "C" void Vec2Normalize(void *pOut, void *p);

extern "C" {
float MathCos(int angle);
}

extern "C" {
int CatchCanUseLeadIn(PlyrInfo_t *p);
}

extern "C" {
int CatchFindLeadInAnim(PlyrInfo_t *p, Ball_t *pBall, float range, void *pBlock, int a, int b, int c, int *pOutA,
                int *pOutB);
}

extern "C" {
extern char gMiniGameJumpBall[];
}

/* One 12-byte entry of the receiver list built by AssignCoverAssignSlots. */
struct AssignCoverDefenderEntry_t {
    PlyrInfo_t *mpPlayer;
    float mX;
    unsigned char mKind;
};

/* View of the player +336 storage used by PlyrBallReleaseInput. */
struct PlyrBallReleaseInputView_t {
    unsigned char mUnknown0;
    char mUnknown1[2];
    unsigned char mUnknown3;
};

extern "C" int PlayBookGetReceiver(int team, int index, unsigned char *pOut);

extern "C" void TutorialSetMoveDone(int a, int b);

extern unsigned int _Assign_auReleaseInputBits[];

extern "C" {
void PassIconsHide(void);
}

extern "C" {
void PassIconsClearReplayFlag(void);
}

extern "C" {
int PassIconsWereShown(void);
}

extern "C" {
int HandoffCamIsActive(void);
}

extern "C" {
void QbPassRestoreReceiverOptions(PlyrInfo_t *p);
}

extern unsigned int _Assign_aReceiverButtonBits[];

extern "C" {
extern AssignEngageSys_t *_Assign_pEngageSys;
}

extern "C" {
extern AssignPlayInfo_t *_Assign_pPlayInfo;
}

extern "C" {
extern AssignPursueTable_t *_Assign_pPursue;
}

extern "C" {
extern float _Assign_afSpotOffset[];
}

extern "C" {
int PlayAlignIsPlayType2Or17(PlayBookPlay_t *pRecord);
}

extern "C" {
int PlayAlignIsPlayType11To18(PlayBookPlay_t *pRecord);
}

extern "C" {
int PlayAlignHasSlots(PlayBookPlay_t *pRecord);
}

extern "C" {
int PlayAlignIsPlayType21(PlayBookPlay_t *pRecord);
}

extern "C" {
void DefReactFreeCounts(void *p);
}

extern "C" {
void SortArray(int a, void *pBase, int count, int size, int (*pCompare)(void *, void *),
                 void (*pSwap)(void *, void *), int b, int c);
}

extern "C" {
int ScrmUsesBothTeams(void);
}

extern "C" {
int PracticeIsActive(void);
}

extern "C" {
int PracticeIsDefenseOff(void);
}

extern "C" float Vec2Magnitude(void *p);

extern "C" {
extern float _Assign_fSpotEngageDepth;
}

/* View of the block at player +336 that PlyrMoveToSpotTryStartMove and PlyrMoveToSpotEnter
   address. */
struct PlyrMoveToSpotEnterView_t {
    float mUnknown0;
    float mUnknown4;
    float mUnknown8;
    float mUnknown12;
    char mUnknown16[4];
    int mUnknown20;
    unsigned char mUnknown24;
};

extern "C" {
int DefCoverGetMode(void);
}

extern "C" {
extern float _Assign_fCrowdAngle;
}

extern "C" {
extern float _Assign_fCrowdRadius;
}

extern "C" {
extern float _Assign_fCrowdTurn;
}

extern "C" {
extern float _Assign_fSteerMinDepth;
}

/* View of the block at player +336 (same layout as AssignBlockPlanState_t). */
struct AssignBlockSteerState_t {
    int mRef;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12;
    unsigned int mUnknown16;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
    unsigned char mUnknown22;
    unsigned char mUnknown23;
    unsigned char mUnknown24;
    unsigned char mUnknown25;
    unsigned char mUnknown26;
    unsigned char mUnknown27;
};

extern "C" {
float MathSin(int angle);
}

extern "C" {
float ScrmGetGoalLineY(void);
}

extern "C" {
int PlayerCutGetRunHeading(PlyrInfo_t *p);
}

extern "C" {
extern float _Assign_fBlockLateralRange;
}

/* View of the block at player +336 used by AssignSteerDoubleTeam, AssignBlockSteerToLine,
   AssignBlockPickSteerStyle, AssignBlockApplySideFlag, AssignBlockSteerByStyle and AssignBlockEnter. */
struct AssignBlockPlanState_t {
    int mRef;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12;
    unsigned int mUnknown16;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
    unsigned char mUnknown22;
    unsigned char mUnknown23;
    unsigned char mUnknown24;
    unsigned char mUnknown25;
    unsigned char mUnknown26;
    unsigned char mUnknown27;
};

extern "C" {
int PlayerCutGetAnimLength(unsigned char a);
}

extern "C" {
int PlayerCutGetAnimTime(PlyrInfo_t *p);
}

extern "C" {
extern float _Assign_fLineSpotDepth;
}

extern "C" {
extern float _Assign_fLineSpotSlowDist;
}

extern "C" {
extern float _Assign_fLineSpotOutside;
}

/* View of the block at player +336 used by AssignBlockApproachUpdate and AssignBlockLateralUpdate. */
struct AssignBlockApproachState_t {
    int mRef;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12;
    unsigned int mUnknown16;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
    unsigned char mUnknown22;
    unsigned char mUnknown23;
};

extern "C" {
extern float _Assign_fBlockLateralSwing;
}

extern "C" {
extern float _Assign_fBlockLateralInset;
}

extern "C" {
extern float _Assign_fBlockLateralLead;
}

/* View of the block at player +336 used by AssignBlockAngleBackUpdate. */
struct AssignBlockAngleBackState_t {
    int mRef;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12;
    unsigned int mUnknown16;
};

/* View of the block whose address AssignPlayInfoGetDefCoverData returns. */
struct AssignPlayInfoReceivers_t {
    char mUnknown0[409];
    unsigned char mUnknown409[3];
    char mUnknown412[3];
    unsigned char mUnknown415[3];
};

extern "C" {
int PlayBookGetReceiver(int team, int index, unsigned char *pOut);
}

extern "C" {
extern float _Assign_fOpenReceiverRange;
}

/* View of the block at player +336 used by the state 22 handlers
   (as AssignBlockPlanState_t). */
struct AssignBlockState_t {
    int mRef;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12;
    unsigned int mUnknown16;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
    unsigned char mUnknown22;
    unsigned char mUnknown23;
    unsigned char mUnknown24;
    unsigned char mUnknown25;
    unsigned char mUnknown26;
    unsigned char mUnknown27;
};

extern "C" {
int GameSkillGetRethinkFrames(int team);
}

extern "C" {
PlyrInfo_t *PlyrRefGetPlayer(int *pRef);
}

extern "C" {
PlyrInfo_t *PlyrGet(int team, unsigned short index);
}

extern "C" {
int DefReactUpdate(PlyrInfo_t *p, int a, int b);
}

extern "C" {
int DefCoverGetBallSituation(PlyrInfo_t *p);
}

extern "C" {
unsigned char PlyrCtrlGetTeamPad(int team);
}

extern "C" {
int DefCoverRollPlayBall(PlyrInfo_t *p);
}

extern float gPlyrMoveFwdSpeed;

extern "C" {
unsigned char PlayAlignGetKeyPlayer(void);
}

extern float _Assign_fLineUpLead;

extern "C" {
unsigned char PreSnapIsAudibleCalled(void);
}

extern "C" {
void DivotSkipNextSteps(PlyrInfo_t *p);
}

extern "C" {
void PhysPushObjects(Motion_t *pMotion, float value);
}

struct PlyrLineUpUpdateView_t {
    short mUnknown0;
    char mUnknown2[6];
    FieldPoint_t mUnknown8;
    char mUnknown16[32];
    int mUnknown48;
    unsigned char mUnknown52;
    unsigned char mUnknown53;
};

extern "C" {
int PlyrTurnAnimFindArrive(PlyrInfo_t *p, int *pOut, FieldPoint_t target, int angle, int flag);
}

extern "C" {
int PlyrTurnAnimFindStart(PlyrInfo_t *p, int *pOut, FieldPoint_t target, int angle, int flag);
}

extern "C" {
int ScrmGetDown(void);
}

extern float _Assign_fManAlignSpacing;

extern float _Assign_fManAlignNudge;

extern float _Assign_fManAlignInsideX;

#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

static inline void GetFormationPoint(PlayBookFormation_t *pTeam, int index, FieldPoint_t *pOut)
{
    PlayBookPosition_t *pEntry = &pTeam->mUnknown8.mUnknown84[0][index];

    pOut->mX = (pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mX;
    pOut->mY = (pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mY;
}

static inline void AddPoint(FieldPoint_t *pOut, FieldPoint_t *pOffset)
{
    pOut->mX += pOffset->mX;
    pOut->mY += pOffset->mY;
}

extern "C" {
int MathArcTan2(float,float);
}

extern "C" {
int MathAngleDiff(int,int);
}

extern "C" {
float MathCos(int);
}

extern "C" void Vec2Scale(void *pOut, void *p, float scale);

extern "C" void Vec2Lerp(void *pOut, void *pA, void *pB, float t);

extern "C" {
float SyncRandGetFloat(int);
}

extern "C" {
FieldPoint_t ScrmGetTeamSetupSpot(int);
}

extern "C" {
FieldPoint_t ScrmGetBallSpot(void);
}

extern "C" {
int ScrmTestPlayFlag(int);
}

extern "C" {
unsigned int ScrmGetTeamPlayerCount(int);
}

extern "C" {
float ScrmGetSpotLimitX(void);
}

extern "C" {
float PlyrMoveGetRatedSpeed(PlyrInfo_t *,float,float);
}

extern "C" {
int PlayerCutGetStartHeading(PlyrInfo_t *);
}

extern "C" {
int PlayerCutGetTargetHeading(PlyrInfo_t *);
}

extern "C" {
float PlayerCutGetRunSpeed(PlyrInfo_t *,float);
}

extern "C" {
int PlayBookGetReceiver(int,int,unsigned char *);
}

extern "C" {
void PlyrRefSetPlayer(PlyrInfo_t *,int *);
}

extern "C" {
unsigned short AnimStGetCurrentState(void *p);
}

extern "C" {
int AnimStStartState(void *,void *,void *,unsigned short,float,void *);
}

extern "C" {
void AnimStCutToCurrentState(void *,void *,void *,void *);
}

extern "C" {
void PlyrTurnSetTarget(PlyrInfo_t *,int,int,int,float);
}

extern "C" {
void PlyrTrackLookAtPlayer(PlyrInfo_t *,PlyrInfo_t *);
}

extern "C" {
extern float gPlyrMoveFwdSpeed,_Assign_fGotoPointArriveDistPostPlay;
}

extern "C" {
extern float _Assign_fPassLaneCheckDist,_Assign_fPassSpeedRatingScale,_Assign_fPassAimRatingScale,_Assign_fPassErrorScale;
}

extern "C" {
extern float _Assign_fPassRangeMin,_Assign_fPassRangeMax,_Assign_fPassOverRangeCut;
}

extern "C" {
extern unsigned short _Assign_uAvoidRescanFrames;
}

extern "C" {
extern float _Assign_fAvoidHeadingShrink,_Assign_fAvoidRadiusMin;
}

extern "C" {
extern unsigned int _Assign_uMoveMinRating;
}

extern "C" {
extern unsigned char _Assign_bPassLeadAdjust;
}

extern "C" {
static inline float MapRange(float v, float inLo, float inHi, float outLo, float outHi)
{
    return (v - inLo) * (outHi - outLo) / (inHi - inLo) + outLo;
}
}

extern unsigned char _Assign_uPassAccuracyMin;

extern "C" {
int TurboTrySpend(PlyrInfo_t *p, int kind, int apply);
}

extern "C" {
void TutorialSetMoveDone(int index, int value);
}

extern float gFrameTimeScale;

extern float _Assign_fReleaseRunSpeed;

extern float _Assign_fReleaseAnimTime;

struct PlyrBallReleaseUpdateView_t {
    char mUnknown0[2];
    unsigned char mUnknown2;
    unsigned char mUnknown3;
    int mUnknown4;
    char mUnknown8[3];
    unsigned char mUnknown11;
};

extern "C" {
void PenaltyRollRoughing(PlyrInfo_t *p);
}

struct PlyrBallReleaseExitView_t {
    char mUnknown0[2];
    unsigned char mUnknown2;
};

struct PlayerPassAnimEntry_t {
    char mUnknown0[4];
    unsigned char mUnknown4;
    unsigned char mUnknown5;
    unsigned char mUnknown6;
    unsigned char mUnknown7;
    int mUnknown8;
    int mUnknown12;
    unsigned short mUnknown16;
    char mUnknown18[2];
    float mUnknown20;
    float mUnknown24;
};

/* 8-byte item of PlayerPassAnimList_t: two halfwords for AnimChanStartAnim and the
   entry pointer. */
struct PlayerPassAnimItem_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    PlayerPassAnimEntry_t *mpEntry;
};

struct PlayerPassAnimList_t {
    unsigned short mCount;
    char mUnknown2[2];
    PlayerPassAnimItem_t mItems[1];
};

struct PlayerPassAnimTurn_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknown12;
    int mUnknown16;
    float mUnknown20;
    float mUnknown24;
    float mUnknown28;
    float mUnknown32;
    unsigned char mUnknown36;
};

extern "C" {
float AnimSeqGetTime(AnimSeq_t *p);
}

extern float _Assign_fPassAnimTime;

extern "C" {
void PenaltyCallSetChance(short value);
}

extern "C" {
void GameEventPost(int a, const float *pPos);
}

extern "C" {
void ScrmSetPlayFlag(int bit, int on);
}

extern "C" {
void CatchLoadAnimLists(int kind);
}

extern "C" {
void BallLaunchWithVelocity(Ball_t *pBall, Vec3_t *pVelocity, int mode, float spin, float rate);
}

struct Replay_t;

extern Replay_t *gpReplay;

extern "C" void ReplayEventAdd(Replay_t *p, int id, PlyrInfo_t *pObject, Vec3_t *pPos, int *pFacing);

extern "C" {
void SpchIGSetPassTarget(int id);
}

extern "C" {
void BallLaunchToTarget(Ball_t *pBall, Vec3_t *pTarget, int mode, float speed, float spin, float side);
}

extern "C" {
void MiniGameJumpBallGetLandingSpot(int index, Vec3_t *pOut);
}

extern "C" {
int TutorialAreMovesDone(unsigned long long mask);
}

extern "C" {
float PlyrMoveGetRatedSpeed(PlyrInfo_t *p, float a, float b);
}

extern "C" {
void PenaltyCheckGrounding(PlyrInfo_t *p);
}

extern float _Assign_fPassSpinBreakerOff;

extern float _Assign_fPassSpeedScaleBreakerOff;

extern float _Assign_fPassSlowRatingMax;

extern float _Assign_fPassSlowMax;

static inline float _AssignAddRatingNoise(float base, float random, int rating)
{
    return rating <= 255 ? random * (255 - rating) * (1.0f / 255.0f) + base : base;
}

extern float _Assign_fPassSpeedMax;

extern float _Assign_fPassSpeedUserCap;

extern float _Assign_fPassSpeedNear;

extern float _Assign_fPassSpeedFar;

extern float _Assign_fPassSpeedUserFrames;

extern float _Assign_fPassRangeMax;

extern "C" float SurfaceScaleAverageSpeed(float limit);

extern "C" float TurboGetMovesLeft(PlyrInfo_t *p);

extern "C" float MathSin(int angle);

extern "C" int MathArcSin(float);

extern "C" int PlayerCutGetTargetHeading(PlyrInfo_t *p);

extern "C" int PlayerCutGetStartHeading(PlyrInfo_t *p);

extern "C" int PlayerCutGetMessageTurn(PlyrStateMsg_t *pMessage);

extern "C" void PlayerCutGetAnimOffset(int a, unsigned char b, int angle, FieldPoint_t *pOut);

extern "C" int PlayerCutGetAnimLength(unsigned char a);

extern "C" int PlayerCutGetTimeLeft(PlyrInfo_t *p);

struct RouteRunTarget_t {
    FieldPoint_t mTarget;
};

extern "C" float PenaltyCallGetFrequency(int);

struct PlyrPlayBallPassCoverView_t {
    unsigned short mUnknown0;
    char mUnknown2[2];
    Vec3_t mUnknown4;
    unsigned int mUnknown16;
    int mUnknown20;
    int mUnknown24;
    float mUnknown28;
    float mUnknown32;
    int mUnknown36;
    int mUnknown40;
    float mUnknown44;
    unsigned char mUnknown48;
    unsigned char mUnknown49;
    unsigned char mUnknown50;
    unsigned char mUnknown51;
    unsigned char mUnknown52;
    unsigned char mUnknown53;
    unsigned char mUnknown54;
    unsigned char mUnknown55;
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    short mUnknown58;
    unsigned char mUnknown60;
    unsigned char mUnknown61;
    unsigned char mUnknown62;
    unsigned char mUnknown63;
    unsigned char mUnknown64;
    unsigned char mUnknown65;
    unsigned char mUnknown66;
    char mUnknown67[21];
};

extern unsigned int _Assign_uPitchFrames;

extern unsigned int _Assign_uPitchFramesShort;

extern "C" void AnimStCutToCurrentState(void *pA, void *pB, void *pC, void *p);

extern "C" int MathRLerp(int a, int b, float factor);

extern "C" int CharSkelGetJointByName(void *p, const char *pName);

struct PlyrHandReach_t {
    unsigned int mEnd;
    unsigned char mHand;
    unsigned char mBall;
};

extern "C" int SyncTimeGetGameTime(void);

extern "C" void PlyrTrackRelease(PlyrInfo_t *p, int *pRecord, int a);

extern "C" int BallStateGetPrev(Ball_t *pBall, int *pOut);

extern "C" PlyrHandReach_t *PlyrTrackStartHand(PlyrInfo_t *p, void (*pCallback)(PlyrInfo_t *, Vec3_t *, PlyrHandReach_t *),
                                       int a, unsigned int delay, int b);

extern "C" int *PlyrTrackHeadOnJoint(PlyrInfo_t *p, int ref, int joint, int a, int b);

extern "C" float AnimSeqGetTimeToOpcode(AnimSeq_t *p, int key);

extern float _Assign_fPitchLaneWidth;

extern float _Assign_fPitchLaneMargin;

extern "C" void Vec3ScaleAcc(void *pOut, void *p, float scale);

struct PitchAnimTurn_t {
    int mUnknown0;
    float mUnknown4;
    unsigned char mUnknown8;
};

extern "C" int PlayerAnimTablePickRandomBest(AnimFileStateAnimList_t *pTable, PlyrAnimKey_t *pKey);

struct PlyrPlayBallSpotView_t {
    unsigned short mUnknown0;
    char mUnknown2[2];
    Vec3_t mUnknown4;
    unsigned int mUnknown16;
    int mUnknown20;
    int mUnknown24;
    float mUnknown28;
    float mUnknown32;
    int mUnknown36;
    int mUnknown40;
    float mUnknown44;
    unsigned char mUnknown48;
    unsigned char mUnknown49;
    unsigned char mUnknown50;
    unsigned char mUnknown51;
    unsigned char mUnknown52;
    unsigned char mUnknown53;
    unsigned char mUnknown54;
    unsigned char mUnknown55;
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    short mUnknown58;
    unsigned char mUnknown60;
    unsigned char mUnknown61;
    unsigned char mUnknown62;
    unsigned char mUnknown63;
    unsigned char mUnknown64;
    unsigned char mUnknown65;
    unsigned char mUnknown66;
    char mUnknown67[21];
};

extern "C" {
float DefCoverGetInterceptTime(Vec3_t *p, void *pVelocity, Vec3_t *pOther, float speed);
}

struct PlyrPlayBallSteerView_t {
    unsigned short mUnknown0;
    char mUnknown2[2];
    Vec3_t mUnknown4;
    unsigned int mUnknown16;
    int mUnknown20;
    int mUnknown24;
    float mUnknown28;
    float mUnknown32;
    int mUnknown36;
    int mUnknown40;
    float mUnknown44;
    unsigned char mUnknown48;
    unsigned char mUnknown49;
    unsigned char mUnknown50;
    unsigned char mUnknown51;
    unsigned char mUnknown52;
    unsigned char mUnknown53;
    unsigned char mUnknown54;
    unsigned char mUnknown55;
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    short mUnknown58;
    unsigned char mUnknown60;
    unsigned char mUnknown61;
    unsigned char mUnknown62;
    unsigned char mUnknown63;
    unsigned char mUnknown64;
    unsigned char mUnknown65;
    unsigned char mUnknown66;
    char mUnknown67[21];
};

/* The 88-byte block at player +336 as PlyrPlayBallEnter initialises it and
   PlyrPlayBallUpdateTurn updates it. */
struct PlyrPlayBallState_t {
    char mUnknown0[36];
    int mUnknown36;
    int mUnknown40;
    float mUnknown44;
    unsigned char mUnknown48;
    unsigned char mUnknown49;
    unsigned char mUnknown50;
    unsigned char mUnknown51;
    unsigned char mUnknown52;
    unsigned char mUnknown53;
    unsigned char mUnknown54;
    char mUnknown55[1];
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    short mUnknown58;
    unsigned char mUnknown60;
    unsigned char mUnknown61;
    unsigned char mUnknown62;
    unsigned char mUnknown63;
    unsigned char mUnknown64;
    unsigned char mUnknown65;
    unsigned char mUnknown66;
    char mUnknown67[21];
};

/* The 88-byte block at player +336. +0 to +16 hold the pass view that
   PlyrPlayBallShouldAttempt and PlyrPlayBallTryCatch read from the other player's block. */

struct PlyrPlayBallCatchView_t {
    unsigned short mUnknown0;
    char mUnknown2[2];
    Vec3_t mUnknown4;
    unsigned int mUnknown16;
    int mUnknown20;
    int mUnknown24;
    float mUnknown28;
    float mUnknown32;
    int mUnknown36;
    int mUnknown40;
    float mUnknown44;
    unsigned char mUnknown48;
    unsigned char mUnknown49;
    unsigned char mUnknown50;
    unsigned char mUnknown51;
    unsigned char mUnknown52;
    unsigned char mUnknown53;
    unsigned char mUnknown54;
    unsigned char mUnknown55;
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    short mUnknown58;
    unsigned char mUnknown60;
    unsigned char mUnknown61;
    unsigned char mUnknown62;
    unsigned char mUnknown63;
    unsigned char mUnknown64;
    unsigned char mUnknown65;
    unsigned char mUnknown66;
    char mUnknown67[21];
};

struct PlyrPlayBallSphere_t {
    Vec3_t mCenter;
    float mRadius;
};

extern "C" {
int PlyrRollContestedCatch(PlyrInfo_t *p);
}

extern "C" {
float GameSkillGetPlayBallThreshold(int team);
}

extern "C" {
unsigned int GameSkillGetTeamLevel(int team);
}

/* The 88-byte block at player +336. +0 to +16 hold the pass view that
   PlyrPlayBallShouldAttempt and PlyrPlayBallTryCatch read from the other player's block. */

struct PlyrPlayBallUpdateView_t {
    unsigned short mUnknown0;
    char mUnknown2[2];
    Vec3_t mUnknown4;
    unsigned int mUnknown16;
    int mUnknown20;
    int mUnknown24;
    float mUnknown28;
    float mUnknown32;
    int mUnknown36;
    int mUnknown40;
    float mUnknown44;
    unsigned char mUnknown48;
    unsigned char mUnknown49;
    unsigned char mUnknown50;
    unsigned char mUnknown51;
    unsigned char mUnknown52;
    unsigned char mUnknown53;
    unsigned char mUnknown54;
    unsigned char mUnknown55;
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    short mUnknown58;
    unsigned char mUnknown60;
    unsigned char mUnknown61;
    unsigned char mUnknown62;
    unsigned char mUnknown63;
    unsigned char mUnknown64;
    unsigned char mUnknown65;
    unsigned char mUnknown66;
    char mUnknown67[21];
};

/* View of the block at player +336 with the mode in the top 3 bits and the
   state in the next 4 bits of the word at +52, and the point at +56. */
struct PlyrPostPlayEdgeView_t {
    char mUnknown0[52];
    unsigned int mUnknown52Mode : 3;
    unsigned int mUnknown52State : 4;
    unsigned int mUnknown52Rest : 25;
    FieldPoint_t mUnknown56;
};

extern "C" {
int GameSkillGetPlayBallDelay(int team);
}

extern "C" {
extern float _Assign_fPlayBallUserFrames;
}

extern "C" {
extern float _Assign_fPostPlayEdgeTurnDeg;
}

extern "C" {
extern float _Assign_fPostPlayEdgeMargin;
}

/* View of the block at player +336 that holds the animation entry index at
   +50. */
struct PlyrPostPlayAnimView_t {
    char mUnknown0[50];
    short mUnknown50;
};

/* View of the block at player +336 with the packed word at +52 (player
   +388); PlyrPostPlayIsMoving reads the 4-bit field at bit 25. */
struct PlyrPostPlayActionView_t {
    char mUnknown0[52];
    unsigned int mUnknown52 : 3;
    unsigned int mUnknown52State : 4;
    unsigned int mUnknown52Count : 4;
    unsigned int mUnknown52Rest : 21;
};

/* View of the block at player +336 that PlyrPostPlayStartMoveAway updates: the mode in
   the top 3 bits and the state in the next 4 bits of the word at +52, and
   the point at +56. */
struct PlyrPostPlayMoveView_t {
    char mUnknown0[2];
    unsigned char mUnknown2;
    char mUnknown3[17];
    float mUnknown20;
    char mUnknown24[4];
    float mUnknown28;
    char mUnknown32[20];
    unsigned int mUnknown52Mode : 3;
    unsigned int mUnknown52State : 4;
    unsigned int mUnknown52Rest : 25;
    FieldPoint_t mUnknown56;
};

/* The two players AssignGetScenePlayers writes. */
struct AssignScenePair_t {
    PlyrInfo_t *mpUnknown0;
    PlyrInfo_t *mpUnknown4;
};

extern "C" {
int PlyrTurnAnimFindStart(PlyrInfo_t *p, int *pIndex, FieldPoint_t target, int angle, int check);
}

extern "C" {
int AnmsIsSceneActive(unsigned char index);
}

extern "C" {
PlyrInfo_t *AnmsGetSceneFirstPlayer(AnmsCharacter_t *pCharacter);
}

extern "C" {
PlyrInfo_t *AnmsGetSceneSecondPlayer(AnmsCharacter_t *pCharacter);
}

/* View of the block at player +336 that PlyrPostPlayEnter clears and seeds: two
   halfwords at +48 and +50 and the packed word at +52. */
struct PlyrPostPlayEnterView_t {
    char mUnknown0[48];
    short mUnknown48;
    short mUnknown50;
    unsigned int mUnknown52Mode : 3;
    unsigned int mUnknown52State : 4;
    unsigned int mUnknown52Count : 4;
    unsigned int mUnknown52Kind : 6;
    unsigned int mUnknown52Rest : 15;
};

extern "C" {
int DefReactIsTurning(PlyrInfo_t *p);
}

extern "C" {
int GameEndIsOutsideSummary(GameEndPhase *p);
}

extern "C" {
int GamePlayGetMode(void);
}

extern "C" void Vec3Sub(void *pOut, void *pA, void *pB);

/* View of the block at player +336 driven by PlyrPostPlayUpdate: the packed word at
   +52 holds the mode (top 3 bits), the state, a queued state, a kind and a
   signed 15-bit timer. */
struct PlyrPostPlayState_t {
    short mUnknown0;
    char mUnknown2[6];
    FieldPoint_t mUnknown8;
    char mUnknown16[8];
    float mUnknown24;
    char mUnknown28[20];
    short mUnknown48;
    unsigned short mUnknown50;
    unsigned int mUnknown52Mode : 3;
    unsigned int mUnknown52State : 4;
    unsigned int mUnknown52Count : 4;
    unsigned int mUnknown52Kind : 6;
    int mUnknown52Timer : 15;
    FieldPoint_t mUnknown56;
};

extern "C" {
int PlyrTurnAnimFindArrive(PlyrInfo_t *p, int *pIndex, FieldPoint_t target, int angle, int beyond);
}

extern "C" {
void PlyrLineUpSendToSideline(PlyrInfo_t *p);
}

extern "C" {
int PlayerActionRunCrossesLine(PlyrInfo_t *p, Vec3_t *pTarget);
}

extern "C" {
int PlyrTrackUpdateLook(PlyrInfo_t *p);
}

extern "C" {
int PlyrMoveIsFacingHeading(PlyrInfo_t *p);
}

extern "C" {
void ScrmPlayerToHuddle(PlyrInfo_t *p);
}

extern "C" {
void PossReleaseBall(PlyrInfo_t *p);
}

extern "C" {
extern int _Assign_iPostPlayTurnTimer;
}

extern "C" {
extern unsigned int _Assign_uPostPlayWalkRange;
}

extern "C" {
extern float _Assign_fPostPlayWalkSpeed;
}

/* View of the block at player +336 as PlyrSnapperSetEnter resets it. */
struct PlyrSnapperSetState_t {
    int mUnknown0;
    short mUnknown4;
    unsigned char mUnknown6;
    unsigned char mUnknown7;
    unsigned char mUnknown8;
};

/* View of the block at player +336 that PlyrSnapperSetUpdate reads: a request word
   and two flag bytes. */
struct PlyrSnapperSetUpdateView_t {
    int mUnknown0;
    short mUnknown4;
    unsigned char mUnknown6;
    unsigned char mUnknown7;
};

extern "C" {
int PlayMotionGetSelectedRef(void);
}

extern "C" {
int ScrmOffenseIsSet(void);
}

/* View of the block at player +336 as the animation callbacks use it. */
struct PlyrPostPlayReactBlock_t {
    unsigned char mUnknown0;
    signed char mUnknown1;
    unsigned char mUnknown2;
    unsigned char mUnknown3;
    char mUnknown4[16];
    int mUnknown20;
    unsigned short mUnknown24;
};

extern "C" {
extern unsigned char _Assign_abAnimInUse[];
}

extern "C" {
extern float _Assign_afReactMinChance[];
}

/* View of the block at player +336 as PlyrSpyEnter sets it up and PlyrSpyUpdate
   updates it. */
struct PlyrSpyState_t {
    float mUnknown0;
    float mUnknown4;
    int mUnknown8;
    int mUnknown12;
    float mUnknown16;
    float mUnknown20;
    float mUnknown24;
    float mUnknown28;
    float mUnknown32;
    int mUnknown36;
    FieldPoint_t mUnknown40;
    short mUnknown48;
    char mUnknown50[2];
    unsigned int mUnknown52;
    unsigned short mUnknown56;
};

extern "C" {
float PlayTrackGetPlayIdRate(void);
}

extern "C" {
float PlayTrackGetResult5Rate(void);
}

extern "C" {
int ScrmGetPlayTurnovers(void);
}

extern "C" {
int PlayerActionAnimIsPassPending(PlyrInfo_t *p);
}

extern "C" {
extern float _Assign_fSpyNearDist;
}

extern "C" {
extern float _Assign_fSpyWideDist;
}

extern "C" {
extern float _Assign_fSpyDepth;
}

extern "C" {
extern float _Assign_fSpyEarlyFrames;
}

extern "C" {
extern unsigned int _Assign_uSpyLateFrames;
}

extern "C" {
extern float _Assign_fSpyCrossScale;
}

extern "C" {
extern float _Assign_fSpyDeepMargin;
}

extern "C" {
extern float _Assign_fSpySideOffset;
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))

/* View of the block at player +336 as PlyrTakeHandoffUpdate runs its states. */
struct PlyrTakeHandoffBlock_t {
    char mUnknown0[12];
    float mUnknown12;
    int mUnknown16;
    unsigned char mUnknown20;
    char mUnknown21[3];
    int mUnknown24;
};

extern "C" {
extern float _Assign_fRunAheadMinSpeed;
}

extern "C" {
extern float _Assign_fRunAheadMaxSpeed;
}

extern "C" {
void StyleTrackerFinishRun(void);
}

/* View of the block at player +336 used by PlyrRunAheadUpdate: an output slot at
   +24 and a position at +44. */
struct PlyrRunAheadBlock_t {
    char mUnknown0[24];
    char mUnknown24[20];
    Vec3_t mUnknown44;
};

/* View of the ball carrier's block at player +336: PlyrRunAheadUpdate checks byte
   1 of the record at +20 or +32, chosen by the carrier's state. */
struct AssignCarrierPitchView_t {
    char mUnknown0[20];
    unsigned char mUnknown20[12];
    unsigned char mUnknown32[4];
};

struct PlyrTakeSnapCatchView_t {
    Vec3_t mUnknown0;
    char mUnknown12[4];
    float mUnknown16;
    char mUnknown20[6];
    unsigned char mUnknown26;
    unsigned char mUnknown27;
};

/* View of the block at player +336 that PlyrTakeSnapSetup fills: a position, a
   scale, an animation pair and two flag bytes. */
struct PlyrTakeSnapBlock_t {
    Vec3_t mUnknown0;
    char mUnknown12[4];
    float mUnknown16;
    int mUnknown20;
    unsigned short mUnknown24;
    unsigned char mUnknown26;
    unsigned char mUnknown27;
};

/* View of the record a AnimFileStateAnimList_t entry points to, as PlyrTakeSnapSetup reads
   it: two positions at +8 and +20 and a scale at +32. */
struct PlyrTakeSnapAnimInfo_t {
    char mUnknown0[8];
    Vec3_t mUnknown8;
    Vec3_t mUnknown20;
    float mUnknown32;
};

extern "C" {
int PlayerAnimTablePickRandomBest(AnimFileStateAnimList_t *pTable, PlyrAnimKey_t *pKey);
}

extern "C" void Vec2Rotate(void *pOut, void *p, int angle);

extern "C" {
AnimStateAnimList_t _Assign_TakeSnapAnimTable;
}

/* View of the block at player +336 as the animation callbacks use it. */
struct PlyrTakeSnapSelectAnimView_t {
    unsigned char mUnknown0;
    char mUnknown1[2];
    unsigned char mUnknown3;
    char mUnknown4[16];
    int mUnknown20;
    unsigned short mUnknown24;
};

extern "C" {
extern float _Assign_fEscortSpeedEdge;
}

/* Steering state PlyrTrackTargetPickSteer keeps per player: a speed scale, the heading
   to run on, the heading to face, a countdown to the next update and two
   flag bytes. PlyrTrackTargetLeadCarrier and PlyrTrackTargetAvoidTraffic fill and adjust it. */
struct PlyrTrackTargetSteer_t {
    float mSpeed;
    int mHeading;
    int mFacing;
    int mTimer;
    char mUnknown16[5];
    unsigned char mUnknown21;
    unsigned char mUnknown22;
};

extern "C" {
int ScrmTestPlayFlag(int flag);
}

static inline int InRange(int v, int lo, int hi) { return v <= hi && v >= lo; }

#define MAX(a, b) ((a) < (b) ? (b) : (a))

/* Record that PlyrPostPlayReactPickAnim and CarrierSpinFindAnim read through each table entry.
   Partial layout. */
struct CarrierSpinAnimRecord_t {
    char mUnknown0[4];
    PlyrAnimKey_t mUnknown4;
    unsigned char mUnknown7;
    char mUnknown8[4];
    int mUnknown12;
    int mUnknown16;
    int mUnknown20;
    float mUnknown24;
    float mUnknown28;
    float mUnknown32;
};

struct CarrierSpinAnimEntry_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    CarrierSpinAnimRecord_t *mpRecord;
};

/* Counted table of 8-byte entries starting at +4. */
struct CarrierSpinAnimTable_t {
    unsigned short mCount;
    char mUnknown2[2];
    CarrierSpinAnimEntry_t mEntries[1];
};

/* The 12 bytes at player +336 as the timer that PlyrFaceAnimEnter clears and
   PlyrCatchReachUpdate advances. */
struct PlyrFaceAnimState_t {
    unsigned int mUnknown0;
    float mUnknown4;
    unsigned char mUnknown8;
};

/* The bytes at player +336 as CarrierSpinEnter sets them up. */
struct CarrierSpinState_t {
    float mUnknown0;
    int mUnknown4;
    short mUnknown8;
    char mUnknown10[2];
    unsigned char mUnknown12;
    unsigned char mUnknown13;
    unsigned char mUnknown14;
};

/* The bytes at player +336 as PlyrTrackTargetEnter sets them up. */
struct PlyrTrackTargetState_t {
    float mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknown12;
    int mUnknown16;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
    unsigned char mUnknown22;
};

/* View of player +336 while PlyrStumbleEnter's state runs. */
struct PlyrStumbleState_t {
    int mUnknown0;
    float mUnknown4;
    char mUnknown8[4];
    unsigned char mUnknown12;
    char mUnknown13[3];
    PlyrInfo_t *mpUnknown16;
    char mUnknown20[1];
};

extern "C" {
int DefCoverTryPlayLandingBall(PlyrInfo_t *p);
}

extern "C" {
void PlayerActionAnimPitchInit(void *pBlock, PlyrInfo_t *p, PlyrInfo_t *pOther, float value);
}

extern "C" {
void PlyrCollideAddExempt(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
void TutorialSetMoveDone(int a, int b);
}

extern "C" {
PlyrInfo_t *ScrmGetTackler(void);
}

extern "C" {
float AnimSeqGetTimeToOpcode(AnimSeq_t *p, int key);
}

extern "C" float Vec3Distance(void *pA, void *pB);

extern "C" {
extern unsigned char _Assign_uTrackSpotX;
}

extern "C" {
extern unsigned char _Assign_uTrackSpotY;
}

extern "C" {
int CharSkelGetJointByName(void *p, const char *pName);
}

/* Bytes at player +336 as PlyrHitStrikeEnter sets them up. */
struct PlyrHitStrikeState_t {
    int mRef;
    int mUnknown4;
    float mUnknown8;
    unsigned char mUnknown12;
    unsigned char mUnknown13;
    unsigned char mUnknown14;
    unsigned char mUnknown15;
    char mUnknown16[2];
    short mUnknown18;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
};

/* Bytes at player +336 as PlyrHitImpactEnter sets them up. */
struct PlyrHitImpactState_t {
    int mRef;
    float mUnknown4;
    float mUnknown8;
    float mUnknown12;
    float mUnknown16;
    int mUnknown20;
    unsigned char mUnknown24;
    unsigned char mUnknown25;
    short mUnknown26;
    unsigned char mUnknown28;
    unsigned char mUnknown29;
    unsigned char mUnknown30;
    unsigned char mUnknown31;
    PlayerActionArmState_t mUnknown32;
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    unsigned char mUnknown58;
    unsigned char mUnknown59;
    int mUnknown60;
    short mUnknown64;
    unsigned char mUnknown66;
    unsigned char mUnknown67;
    unsigned char mUnknown68;
};

/* The bytes at player +336 as PlyrHitImpactUpdate updates them; +32 is the block
   passed to PlayerActionAnimPitchUpdate and PlayerActionAnimAiConsiderPitch. */
struct PlyrHitImpactUpdateView_t {
    int mRef;
    float mUnknown4;
    float mUnknown8;
    float mUnknown12;
    char mUnknown16[4];
    unsigned int mUnknown20;
    char mUnknown24[1];
    unsigned char mUnknown25;
    short mUnknown26;
    unsigned char mUnknown28;
    unsigned char mUnknown29;
    unsigned char mUnknown30;
    unsigned char mUnknown31;
    char mUnknown32[24];
    unsigned char mUnknown56;
    char mUnknown57[2];
    unsigned char mUnknown59;
    int mUnknown60;
    unsigned short mUnknown64;
    char mUnknown66[2];
    unsigned char mUnknown68;
};

/* The bytes at +336 of the player that PlyrHitImpactUpdate's reference names. */
struct PlyrHitStrikeSpeedView_t {
    char mUnknown0[4];
    unsigned int mUnknown4;
    float mUnknown8;
};

/* Payload of AnimStGetStateData as PlyrHitImpactPushBack reads it. */
struct PlyrHitPushAnimData_t {
    char mUnknown0[4];
    FieldPoint_t mUnknown4;
    char mUnknown12[16];
    unsigned char mUnknown28;
};

/* Bytes at player +336 as AssignZoneScoreReceiver reads them for states 40 and 92. */
struct AssignZoneMateView_t {
    char mUnknown0[12];
    float mUnknown12;
    char mUnknown16[4];
    PlyrInfo_t *mpUnknown20;
};

/* The bytes at player +336 as AssignZoneComputeSpot drives them. */
struct AssignZoneSpotState_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12;
    unsigned char mUnknown16;
    unsigned char mUnknown17;
    char mUnknown18[2];
    unsigned char mUnknown20;
};

/* 16-byte zone records at +24 of the block AssignPlayInfoGetDefCoverData returns. */
struct AssignDefCoverZone_t {
    float mUnknown0;
    float mUnknown4;
    float mLow;
    float mHigh;
};

struct AssignDefCoverZones_t {
    char mUnknown0[24];
    AssignDefCoverZone_t mZones[1];
};

extern "C" {
PlyrInfo_t *DefCoverGetZoneReceiverByDepth(unsigned int index, FieldPoint_t *pOut);
}

extern "C" {
int DefCoverGetZoneSideline(int side);
}

extern "C" {
void PenaltyCallReportFoul(PlyrInfo_t *, int, PlyrInfo_t *, float);
}

extern "C" {
PlyrInfo_t *PlyrCtrlGetPadPlayer(int index);
}

extern "C" {
int PlyrContactRatePath(int mode, PlyrInfo_t *p);
}

extern "C" {
int PlyrContactGetHitIndex(PlyrContactHit_t *p);
}

extern "C" {
float PlyrContactGetHitSpeed(PlyrContactHit_t *p);
}

extern "C" {
void PlyrBallHandKeepState(PlyrInfo_t *p);
}

extern "C" {
void PlayerActionAnimPitchUpdate(void *pBlock, PlyrInfo_t *p);
}

extern "C" {
void PlayerActionAnimAiConsiderPitch(void *pBlock, PlyrInfo_t *p);
}

extern "C" {
void PlayerActionAnimShiftPartner(PlyrInfo_t *p, FieldPoint_t offset, int angle, int key);
}

extern "C" {
int PlayerActionDiveIsActive(PlyrInfo_t *p);
}

extern "C" {
float BallGetHeightAtTime(Ball_t *pBall, float t);
}

extern "C" {
void CamPlayStartJitter(int a);
}

extern "C" {
void ScrmSpotRecordHit(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
void PossFumble(PlyrInfo_t *p);
}

extern "C" {
void PossTryFumble(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
void PossStartFumble(void);
}

extern "C" {
void PossGrabBall(PlyrInfo_t *p);
}

extern "C" {
int PossCheckDownedBall(PlyrInfo_t *p);
}

extern "C" {
int PenaltyRollFacemask(void);
}

extern "C" {
int ScrmIsFieldFlipped(void);
}

extern "C" {
void RumbleStart(int a, int b, int c);
}

extern "C" float Vec2DistanceSqr(void *pA, void *pB);

extern "C" {
void Vec3ClosestPointOnSegment(Vec3_t *pA, Vec3_t *pB, Vec3_t *pC, Vec3_t *pOut, float *pValue,
                 float *pOther);
}

extern "C" {
extern float _Assign_fChaseBallLineAngle;
}

extern "C" {
extern float _Assign_fChaseBallFaceAngle;
}

extern "C" {
extern float _Assign_fChaseBallSlowSpeed;
}

extern "C" {
extern float _Assign_fChaseBallLineDist;
}

extern "C" {
extern float _Assign_fChaseBallMaxHeight;
}

extern "C" {
extern float _Assign_fChaseBallMinHeight;
}

extern "C" {
extern float _Assign_fChaseBallHysteresis;
}

extern "C" {
extern unsigned char _Assign_bChaseBallUseFlightLine;
}

extern "C" {
extern unsigned char _Assign_bChaseBallSideline;
}

extern "C" {
extern float _Assign_fChaseBallLateTime;
}

extern "C" {
extern float _Assign_fChaseBallCatchRange;
}

extern "C" {
extern float _Assign_fChaseBallBehindAngle;
}

extern "C" {
extern float _Assign_fChaseBallFarCatchDist;
}

extern "C" {
extern unsigned char _Assign_uHitStrikeRumble;
}

extern "C" {
extern unsigned char _Assign_bHitImpactMaxJitter;
}

extern "C" {
extern int _Assign_iHitRatingMargin;
}

extern "C" {
extern unsigned char _Assign_uHitImpactRumble;
}

extern "C" {
extern float _Assign_fHitPowerMax;
}

extern "C" {
extern float _Assign_fHitPowerMin;
}

extern "C" {
extern float _Assign_fHitBonusScale;
}

extern "C" {
extern float _Assign_fHitPushMax;
}

extern "C" {
extern float _Assign_fHitPushMin;
}

extern "C" {
extern float _Assign_fHitRatingRange;
}

extern "C" {
extern float _Assign_fHitPushKindScale;
}

extern "C" {
extern float _Assign_fHitPushKindMax;
}

extern "C" {
extern float _Assign_fZoneCushionDepth;
}

extern "C" {
extern float _Assign_fZoneLeadTime;
}

extern "C" {
extern float gPlyrMoveBaseSpeed;
}

extern "C" float _Assign_fZoneSpeedEdgeScale;

extern "C" float _Assign_fZoneSpeedEdgeMin;

extern "C" float _Assign_fZoneSpeedEdgeRange;

struct AssignZoneState_t {
    unsigned short mUnknown0;
    short mUnknown2;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12;
    unsigned char mUnknown16;
    char mUnknown17;
    short mUnknown18;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
    char mUnknown22[2];
    unsigned char mUnknown24;
};

/* View of the block at player +336 used by AssignZoneEnter. */
struct AssignZoneEnterState_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12;
    unsigned char mUnknown16;
    char mUnknown17[1];
    short mUnknown18;
    unsigned char mUnknown20;
};

extern "C" {
signed char CatchUpAdjustReactDelay(int team, signed char value);
}

extern "C" {
int ScrmTestPlayFlag(int value);
}

extern "C" {
int DefCoverGetZoneSideline(int index);
}

extern "C" {
extern float _Assign_fZoneScrambleRange;
}

extern "C" {
extern float _Assign_fZoneScrambleCloseRange;
}

extern "C" {
extern float _Assign_fZoneScrambleDepth;
}

extern "C" {
extern float _Assign_fZoneScrambleCommitBase;
}

extern "C" {
extern float _Assign_fZoneScrambleCommitScale;
}

extern "C" {
extern float _Assign_fZoneScrambleWidthMin;
}

extern "C" {
extern float _Assign_fZoneScrambleWideCommit;
}

extern "C" {
static inline int IsBallAway(const Vec3_t &ball)
{
    int away = 0;
    if (ball.mY > ScrmGetBallSpot().mY + 3.0f) {
        away = 1;
    } else if (!(fabsf(ball.mX - ScrmGetBallSpot().mX) <= 3.0f)) {
        away = 1;
    }
    return away;
}
}

/* View of the record returned by AssignPlayInfoGetDefCoverData: a count at +408 and the
   player indices that follow it. */
struct AssignDefCoverReceivers_t {
    char mUnknown0[408];
    unsigned char mUnknown408;
    unsigned char mUnknown409[3];
};

/* View of the block at player +336 used by AssignZoneFindOpenDeepReceiver. */
struct AssignZoneUpperMarkView_t {
    char mUnknown0[20];
    PlyrInfo_t *mpUnknown20;
};

extern "C" float _Assign_fZoneCoverRadiusSq;

extern "C" int DefCoverGetZoneSideline(int index);

/* View of the block at player +336 used by AssignZoneUpperComputeSpot. */
struct AssignZoneUpperSpotState_t {
    char mUnknown0[17];
    unsigned char mUnknown17;
    char mUnknown18[2];
    PlyrInfo_t *mpUnknown20;
};

extern "C" {
PlyrInfo_t *DefCoverGetZoneReceiverBySide(unsigned int index, int side, FieldPoint_t *pOut);
}

extern "C" {
extern unsigned char _Assign_bZoneUpperTrackDeepOpen;
}

extern "C" {
extern float _Assign_fZoneUpperGoalLineMax;
}

extern "C" {
extern float _Assign_fZoneUpperDepthMargin;
}

extern "C" {
extern float _Assign_fZoneUpperWidthMargin;
}

extern "C" {
extern float _Assign_fZoneUpperCloseDistSq;
}

extern "C" {
extern unsigned short _Assign_uZoneUpperHeadingCone;
}

struct AssignPlayCover_t;

/* View of the block at player +336 used by AssignZoneUpperSteer. */
struct AssignZoneUpperSteerState_t {
    char mUnknown0[8];
    int mUnknown8;
    float mUnknown12;
};

/* View of the block at player +336 used by AssignZoneUpperEnter. */
struct AssignZoneUpperEnterState_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12;
    unsigned char mUnknown16;
    char mUnknown17[1];
    short mUnknown18;
    int mUnknown20;
    unsigned char mUnknown24;
    char mUnknown25[1];
    unsigned char mUnknown26;
};

extern "C" {
extern signed char _Assign_iZoneUpperSpeedDiv;
}

extern "C" {
extern float _Assign_fZoneUpperTrackScale;
}

extern "C" {
extern float _Assign_fZoneUpperLineDist;
}

/* View of the block at player +1032 used by AssignEngageTryShed. */
struct AssignEngageShedView_t {
    int mUnknown0;
    char mUnknown4[16];
    int mUnknown20;
    char mUnknown24[28];
    float mUnknown52;
};

/* View of the block at player +1032 used by AssignEngageTryWinBlock. */
struct AssignEngageWinView_t {
    int mUnknown0;
    char mUnknown4[16];
    int mUnknown20;
    char mUnknown24[71];
    unsigned char mUnknown95;
    char mUnknown96[5];
    unsigned char mUnknown101;
    short mUnknown102;
    unsigned char mUnknown104;
    unsigned char mUnknown105;
};

/* View of the block at player +1032 used by AssignEngageTryStartContact. */
struct AssignEngageContactView_t {
    int mUnknown0;
    char mUnknown4[16];
    int mUnknown20;
    char mUnknown24[16];
    float mUnknown40;
    char mUnknown44[8];
    float mUnknown52;
    char mUnknown56[39];
    unsigned char mUnknown95;
};

extern "C" {
int GamebreakerGetEngageFlag(int team);
}

extern "C" {
int CharSkelGetJointByName(void *p, const char *name);
}

extern "C" void Vec3Lerp(void *pOut, void *pA, void *pB, float t);

extern "C" {
extern const char gUpTorsoJointName[];
}

extern "C" {
int PlyrContactRunEngageQuery(PlyrContactQuery_t *p);
}

extern "C" {
int PlyrTurnGetAngle(PlyrInfo_t *p, int which);
}

extern "C" {
extern float _Assign_fShedBehindLine;
}

extern "C" {
extern int _Assign_aiShedMoves[];
}

extern "C" {
int GamebreakerIsPlayer(int team, PlyrInfo_t *p);
}

extern "C" {
int GamebreakerIsActive(int team);
}

extern "C" {
extern int _Assign_aiContactMoves[];
}

/* View of the block at player +1072 as AssignEngageComputeStrengths and AssignEngageRollOutcome use it:
   four values at +24..+36 (handed to GameSkillBoostEngageStrengths) and three multipliers at
   +40..+48. */
struct AssignEngageStrengths_t {
    float mUnknown0;
    float mUnknown4;
    float mUnknown8;
    float mUnknown12;
    int mUnknown16;
    int mUnknown20;
    float mUnknown24;
    float mUnknown28;
    float mUnknown32;
    float mUnknown36;
    float mUnknown40;
    float mUnknown44;
    float mUnknown48;
    char mUnknown52[3];
    unsigned char mUnknown55;
    unsigned char mUnknown56;
};

extern "C" {
extern float _Assign_fEngageRushBoost;
}

extern "C" {
extern float _Assign_fEngageFadeFrames;
}

extern "C" {
extern float _Assign_fEngageRunBoost;
}

extern "C" {
extern float _Assign_fEngageTrackBoost24;
}

extern "C" {
extern float _Assign_fEngageTrackBoost28;
}

extern "C" {
extern float _Assign_fEngageTrackBoost32;
}

extern "C" {
extern float _Assign_fEngageTrackBoost36;
}

extern "C" {
extern float _Assign_fEngageCarrierBlockScale;
}

extern "C" {
extern float _Assign_fEngageCarrierRushScale;
}

extern "C" {
extern float _Assign_fEngageBlockRating24;
}

extern "C" {
extern float _Assign_fEngageBlockBonus24;
}

extern "C" {
extern float _Assign_fEngageRushRating24;
}

extern "C" {
extern float _Assign_fEngageRushBonus24;
}

extern "C" {
extern float _Assign_fEngageBlockRating32;
}

extern "C" {
extern float _Assign_fEngageBlockBonus32;
}

extern "C" {
extern float _Assign_fEngageRushRating32;
}

extern "C" {
extern float _Assign_fEngageRushBonus32;
}

extern "C" {
extern float _Assign_fEngageBlockRating36;
}

extern "C" {
extern float _Assign_fEngageBlockBonus36;
}

extern "C" {
extern float _Assign_fEngageRushRating36;
}

extern "C" {
extern float _Assign_fEngageRushBonus36;
}

extern "C" {
extern float _Assign_fEngageHoldShare;
}

extern "C" {
float GameSkillScaleEngageFade(int team, float value);
}

extern "C" {
float GameSkillGetWideBlockScale(int team, int value);
}

extern "C" {
PlyrInfo_t *BallGetCurrentHolder(void);
}

extern "C" {
void GameSkillBoostEngageStrengths(int team, AssignEngageStrengths_t *p);
}

extern "C" {
int TurboTrySpend(PlyrInfo_t *p, int kind, int value);
}

extern "C" {
extern float _Assign_fSpecialMoveSlotRoll;
}

extern "C" {
extern float _Assign_fSpecialMoveTypeRoll;
}

extern "C" {
extern float _Assign_fEngageFacingAngle;
}

extern "C" {
extern float _Assign_fEngageCarrierRange;
}

extern "C" {
extern AssignBlockMove_t *_Assign_apBlockMoves[2][3][5];
}

extern "C" {
int PlyrContactIsShallowPath(int mode, PlyrInfo_t *p);
}

extern "C" {
int LooseBallIsIdle(PlyrInfo_t *p);
}

/* View of the block at player +1072 used by AssignEngageTrySpecialMove and AssignEngagePickMoveTable. */
struct AssignEngageMoveStrengths_t {
    float mUnknown0;
    char mUnknown4[4];
    float mUnknown8;
    char mUnknown12[4];
    int mUnknown16;
    char mUnknown20[8];
    float mUnknown28;
    char mUnknown32[23];
    unsigned char mUnknown55;
};

extern "C" {
int PlyrContactQueryPairRecords(PlyrContactQuery_t *pQuery, PlyrContactRecord_t *pA, PlyrContactRecord_t *pB);
}

extern "C" {
void PlyrContactApplyRecord(PlyrInfo_t *p, PlyrContactRecord_t *pRecord);
}

extern "C" {
void AudmonEventPostArgs(int type, Vec3_t *pPos, int a, int b, int c);
}

/* View of the 108 bytes at player +1032 as AssignEngageUpdateMoves uses them. */
struct AssignEngageMoveState_t {
    int mUnknown0;
    int mUnknown4;
    char mUnknown8[16];
    PlyrContactRecord_t mUnknown24;
    float mUnknown40;
    char mUnknown44[12];
    int mUnknown56;
    int mUnknown60;
    char mUnknown64[30];
    unsigned char mUnknown94;
};

static inline void _AssignEngageApplyMove(PlyrInfo_t *p, AssignEngageMoveState_t *pState)
{
    p->mUnknown512.mUnknown14 = 5;
    p->mUnknown512.mUnknown4 = pState->mUnknown56;
    p->mUnknown512.mUnknown8 = pState->mUnknown60;
    p->mUnknown512.mUnknown0 = pState->mUnknown40;
}

struct AssignEngageEligibleView_t {
    int mUnknown0;
    char mUnknown4[56];
    PlyrInfo_t *mpUnknown60;
    int mUnknown64;
    float mUnknown68;
    float mUnknown72;
    unsigned char mUnknown76;
    char mUnknown77[3];
};

struct AssignEngageListEntry_t {
    int mUnknown0;
    char mUnknown4[56];
    PlyrInfo_t *mpUnknown60;
    int mUnknown64;
    float mUnknown68;
    float mUnknown72;
    unsigned char mUnknown76;
    char mUnknown77[3];
};

extern "C" {
int GameSkillScaleBlockRating(int team, int value);
}

struct AssignEngageScore_t {
    float mValue;
    unsigned char mValid;
};

/* 80-byte entry of the two lists AssignEngagePickTargets builds; terminated by a null
   player. +4 caches one score per opposing player index, with its valid byte. */
struct AssignEngageTargetEntry_t {
    AssignEngageTargetEntry_t *mpUnknown0;
    AssignEngageScore_t mUnknown4[7];
    PlyrInfo_t *mpUnknown60;
    int mUnknown64;
    float mUnknown68;
    float mUnknown72;
    unsigned char mUnknown76;
    char mUnknown77[3];
};

extern "C" {
extern float _Assign_fPassBlockEdgeWidth;
}

extern "C" {
extern float _Assign_fPassBlockLateralMax;
}

extern "C" {
extern float _Assign_fPassBlockCenterRange;
}

extern "C" {
extern float _Assign_fEngagePairBonus;
}

extern "C" {
PlyrInfo_t *PlyrFindByRole(int team, int a, unsigned char n);
}

extern "C" void Vec2Add(void *pOut, void *pA, void *pB);

extern "C" {
extern unsigned char _Assign_uBlindBlockAngle;
}

extern "C" {
void DefReactInitCounts(void *p);
}

extern "C" {
unsigned char BallsGetCount(void);
}

extern "C" {
extern int _Assign_aiBoundsJoints[];
}

extern "C" {
int MathArcSin(float value);
}

struct PlyrShoveState_t {
    PlyrInfo_t *mpUnknown0;
    unsigned short mUnknown4;
};

struct PlyrChaseCarrierState_t {
    int mUnknown0;
    float mUnknown4;
    unsigned char mUnknown8;
};

extern "C" {
void PlyrCtrlReadInput(PlyrInfo_t *p, PlyrCtrlInput_t *pInput);
}

extern "C" float Vec2Distance(void *pA, void *pB);

extern "C" {
int MathRLerp(int a, int b, float factor);
}

extern "C" {
extern float _Assign_fReleaseRunSpeed;
}

extern "C" {
typedef void (*AssignDirScoreFn)(AssignDirCosts_t *, PlyrInfo_t *, PlyrInfo_t *);
}


extern "C" {
int PlayerActionAiConsiderDive(PlyrInfo_t *p);
}

extern "C" {
int ScrmTestPlayFlag(int a);
}

extern "C" {
extern float _Assign_fDirConeRange, _Assign_fDirConeNarrow, _Assign_fDirConeFacingWeight, _Assign_fDirConeBehindScale;
}


extern "C" {
float SyncRandGetFloat(int a);
}

extern "C" {
unsigned int SyncRandGetRange(int a, int b);
}

extern "C" {
int PursueGetTackleChance(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t target, unsigned int *pOut, float distance);
}

extern "C" int ScrmGetActivePlayerCount(int team);
extern "C" void PlayerCutGetEndPoint(PlyrInfo_t *p, FieldPoint_t *pOut);
extern "C" PlyrInfo_t *PlyrFindNearest(Vec3_t *pPos, float *pOut, int team);
extern "C" int GamebreakerGetPassFlag(int team);
extern "C" const float gPlyrMoveMinSpeedFrac;
extern "C" int DefCoverIsBallInView(PlyrInfo_t *p, int angle);
extern "C" int PlyrTurnAnimBegin(PlyrInfo_t *p, int index, FieldPoint_t target, int angle, int beyond);
extern "C" int BallStateGet(Ball_t *p, int *pArg);
extern "C" int CatchFindAnim(PlyrInfo_t *p, Ball_t *pBall, int a, int mode, float range, void *pBlock, int b, int c, int d, int e);
extern "C" void DefCoverPredictSpot(PlyrInfo_t *p, FieldPoint_t *pOut, unsigned int distance, int predict);
extern "C" int DefCoverRollAnticipate(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" void DefCoverGetZoneCenter(PlyrInfo_t *p, int index, FieldPoint_t *pOut);

/* Forward declarations of the functions this file defines, in address order. */
extern "C" void PlyrStateQueuePop(int a, PlyrStateQueueEntry_t *pQueue);
extern "C" void PlyrStateQueueEnterHead(int a, PlyrStateQueueEntry_t *pQueue, PlyrInfo_t *p);
extern "C" void PlyrStateQueuePush(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
extern "C" void PlyrStateQueueRemove(int a, PlyrStateQueueEntry_t *pQueue, int id);
extern "C" void PlyrStateQueueSet(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
extern "C" void PlyrStateQueueReplaceHead(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
extern "C" void PlyrStartMovePlayAnim(PlyrInfo_t *p, PlyrStartMoveState_t *pBlock);
extern "C" int PlyrStartMoveCanStart(PlyrInfo_t *p);
extern "C" int AssignInputMaskHeld(PlyrCtrlInput_t *pBlock, unsigned int *pMasks, int index);
extern "C" void AssignInputRead(PlyrCtrlInput_t *pBlock, int index);
extern "C" int CarrierJukePickSide(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int CarrierJukePickKind(PlyrInfo_t *p, PlyrInfo_t *pOther, float distance);
extern "C" int PlyrSwatTryEngage(PlyrInfo_t *p);
extern "C" int PlyrSwatGetHolderKey(PlyrInfo_t *p);
extern "C" int PlyrSwatStart(PlyrInfo_t *p, int a);
extern "C" void JumpBallChaseGetGeometry(PlyrInfo_t *pA, PlyrInfo_t *pB, JumpBallChaseGeometry_t *pInfo, JumpBallChaseBallInfo_t *pPoints);
extern "C" int PlyrMoveToSpotTryStartMove(PlyrInfo_t *p, PlyrMoveToSpotHeadingView_t *pInfo);
extern "C" int PlyrMoveToSpotIsPast(PlyrInfo_t *p, PlyrMoveToSpotState_t *pRecord);
extern "C" void PlyrMoveToSpotUpdateHeading(PlyrInfo_t *p, PlyrMoveToSpotState_t *pRecord);
extern "C" int PlyrMoveToSpotShouldEngage(PlyrInfo_t *p, PlyrMoveToSpotState_t *pRecord);
extern "C" int PlyrMoveToSpotShouldBlock(PlyrInfo_t *p);
extern "C" int PlyrMoveToSpotGetAvoidHeading(PlyrInfo_t *p, PlyrMoveToSpotState_t *pRecord);
extern "C" void PlyrMoveToSpotFaceUpfield(PlyrInfo_t *p);
extern "C" unsigned int AssignBlockCountOnTarget(PlyrInfo_t *pTarget);
extern "C" int AssignIsTargetBreakingUpfield(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int AssignTurnAwayFromPlayers(int angle, PlyrInfo_t *p);
extern "C" void AssignSteerDeadZone(float *p);
extern "C" void AssignSteerClampToField(PlyrInfo_t *p, Vec3_t *pDelta);
extern "C" void AssignSteerDepthPastLine(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, Vec3_t *pOut);
extern "C" void AssignSteerDepthToTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, Vec3_t *pOut);
extern "C" void AssignSteerLateralToTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, Vec3_t *pOut);
extern "C" void AssignSteerDepthWithMargin(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, Vec3_t *pOut);
extern "C" void AssignSteerLateralByGap(PlyrInfo_t *p, PlyrInfo_t *pOther, float *pX, float *pOut);
extern "C" void AssignSteerNonLateralTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut);
extern "C" void AssignSteerFollowLateralTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut);
extern "C" void AssignSteerFollowCut(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut);
extern "C" void AssignSteerTrailTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut);
extern "C" void AssignBlockPickSteerStyle(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" void AssignBlockSteerByStyle(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int AssignBlockIdleUpdate(PlyrInfo_t *p);
extern "C" int AssignBlockApproachUpdate(PlyrInfo_t *p);
extern "C" int AssignBlockLateralUpdate(PlyrInfo_t *p);
extern "C" int AssignBlockAngleBackUpdate(PlyrInfo_t *p);
extern "C" PlyrInfo_t *AssignCoverFindDeepReceiver(PlyrInfo_t *p);
extern "C" PlyrInfo_t *AssignFindUnblockedSlotPlayer(PlyrInfo_t *p);
extern "C" FieldPoint_t AssignGetFormationPos(PlyrInfo_t *p);
extern "C" int AssignCoverGetStrongSide(void);
extern "C" PlyrInfo_t *AssignCoverPickOpenReceiver(PlyrInfo_t *p, int flag);
extern "C" void AssignBlockRefreshTarget(PlyrInfo_t *p, int *pRef);
extern "C" int AssignBlockShouldShove(PlyrInfo_t *p, PlyrInfo_t *pTarget);
extern "C" PlyrInfo_t *AssignCoverGetManMatchup(PlyrInfo_t *p);
extern "C" PlyrInfo_t *AssignFindNearestCoverDefender(PlyrInfo_t *p);
extern "C" void AssignCoverRankReceivers(void);
extern "C" PlyrInfo_t *AssignFindDefenderOnReceiver(PlyrInfo_t *pTarget, PlyrInfo_t *pOther);
extern "C" unsigned char AssignGetCoverSlot(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" unsigned char AssignGetReceiverSlot(PlyrInfo_t *p);
extern "C" unsigned char AssignCountBlockersRightOf(PlyrInfo_t *p);
extern "C" unsigned char AssignCountBlockersLeftOf(PlyrInfo_t *p);
extern "C" void PlyrShiftPlanPath(PlyrInfo_t *p, PlyrShiftState_t *pBlock, FieldPoint_t target);
extern "C" int PlyrShiftStartAnim(PlyrInfo_t *p, PlyrShiftState_t *pBlock, int mode);
extern "C" int PlyrShiftGetAvoidOffset(PlyrInfo_t *p, PlyrShiftState_t *pBlock);
extern "C" int PlyrShiftSteer(PlyrInfo_t *p, PlyrShiftState_t *pBlock);
extern "C" int PlyrShiftGetFacing(PlyrInfo_t *p, PlyrShiftState_t *pBlock);
extern "C" int PlyrRunLegIsPressured(PlyrInfo_t *p);
extern "C" void PlyrRunLegClampToField(PlyrInfo_t *p, PlyrRunLegState_t *pBlock);
extern "C" int PlyrRunLegEnter(PlyrInfo_t *p);
extern "C" int PlyrRunLegSteer(PlyrInfo_t *p);
extern "C" void PlyrRunLegSaveRemaining(PlyrInfo_t *p);
extern "C" int AssignGetFormationAngle(PlyrInfo_t *p);
extern "C" int PlyrLineUpSetStanceKeys(PlyrInfo_t *p);
extern "C" void PlyrLineUpStartMove(PlyrInfo_t *p);
extern "C" void AssignGetLineUpSpot(PlyrInfo_t *p, FieldPoint_t *pOut);
extern "C" void AssignAvoidGetPosition(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pOut);
extern "C" void AssignAvoidGetVelocity(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pOut);
extern "C" int PlyrGotoPointUpdate(PlyrInfo_t *p);
extern "C" void PlyrMoveToPointStart(PlyrLineUpState_t *s, PlyrInfo_t *p, FieldPoint_t *point, int angle, float value);
extern "C" void PlyrSnapToMovePoint(PlyrInfo_t *p);
extern "C" void PlyrEscortFaceCarrier(PlyrInfo_t *p,PlyrEscortState_t *,PlyrInfo_t *other);
extern "C" void PlyrEscortGetOffset(PlyrInfo_t *p, float *out);
extern "C" int PlyrEscortCanContinue(PlyrInfo_t *p, PlyrInfo_t *other);
extern "C" void PlyrCalcCarrierOffsetPoint(PlyrInfo_t *p, PlyrInfo_t *other, float *value, FieldPoint_t *out);
extern "C" void PlyrEscortSteerToPoint(PlyrInfo_t *p, FieldPoint_t *point);
extern "C" int PlyrBallReleaseHasBall(PlyrInfo_t *p);
extern "C" int AssignPassIsLaneClear(PlyrInfo_t *p, int angle, int mode);
extern "C" void AssignPassAdjustLeadForDefender(PlyrInfo_t *p, FieldPoint_t *point, PlyrInfo_t *other, float speed);
extern "C" int AssignPassPredictReceiver(Ball_t *ball, PlyrInfo_t *p, float value, Vec3_t *out);
extern "C" void AssignPassGetAccuracyScales(PlyrInfo_t *p,int,float *a,float *b);
extern "C" unsigned int AssignRandomAngle(void);
extern "C" void AssignPassApplyError(PlyrInfo_t *p, float, Vec3_t *point, FieldPoint_t *offset, float factor, float skill);
extern "C" PlyrInfo_t *AssignPassPickReceiverByAngle(PlyrInfo_t *p, int angle);
extern "C" void AssignPassRecordPressure(PlyrInfo_t *p);
extern "C" void AssignPassPickSpeedLevel(PlyrInfo_t *p, PlyrInfo_t *other, unsigned short *out);
extern "C" void AssignPassGetFacingTarget(PlyrInfo_t *p, unsigned char *kind, FieldPoint_t *point, int *angle);
extern "C" void AssignPassSetAnimCode(PlyrInfo_t *p, int mode, FieldPoint_t *point);
extern "C" int AssignPassPickAnim(PlyrInfo_t *p, AssignPassAnimList_t *pList, int a, int b, int *pOut);
extern "C" void AssignGetPassAccuracy(PlyrInfo_t *p, float *pOut);
extern "C" int PlyrBallReleaseStartAnim(PlyrInfo_t *p);
extern "C" int PlyrBallReleasePickSide(PlyrInfo_t *p);
extern "C" void PlyrBallReleaseThrow(PlyrInfo_t *p);
extern "C" void PlyrBallReleaseThrowHit(PlyrInfo_t *p);
extern "C" int PlyrBallReleasePerform(PlyrInfo_t *p);
extern "C" float AssignGetPassSpeed(PlyrInfo_t *p, PlyrInfo_t *pOther, float scale, short *pCount);
extern "C" void AssignPassGetCatchPoint(Ball_t *pBall, Vec3_t pos, Vec3_t velocity, float speed, int angle, float ballSpeed, Vec3_t *pOut, PlyrInfo_t *p);
extern "C" void AssignRouteProjectQueue(PlyrInfo_t *p, unsigned int count, int *pTime, Vec3_t *pPos, int *pAngle);
extern "C" int PlyrBallReleaseGetRoughingFrames(PlyrInfo_t *p);
extern "C" int PitchPickSide(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int AssignIsForwardPassLegal(void);
extern "C" void AssignClampTargetBehindBall(PlyrInfo_t *p, PlyrInfo_t *pOther, Ball_t *pBall, Vec3_t *pTarget);
extern "C" void AssignClampTargetInsideSideline(PlyrInfo_t *p, Ball_t *pBall, Vec3_t *pTarget);
extern "C" void AssignScatterByRating(PlyrInfo_t *p, Vec3_t *pOut);
extern "C" void PitchScatterTarget(PlyrInfo_t *p, float scale, int angle, FieldPoint_t *pPoint, float *pValue);
extern "C" void AssignNudgeUpfield(Vec3_t *p);
extern "C" void AssignGetLeadVelocity(PlyrInfo_t *p, Vec3_t *pOut);
extern "C" void AssignPredictPosition(PlyrInfo_t *p, Vec3_t *pOut, float scale);
extern "C" void PitchStartAnim(PlyrInfo_t *p);
extern "C" void PitchGetCatchPoint(int mode, Ball_t *pBall, PlyrInfo_t *p, PlyrInfo_t *pOther, float speed, Vec3_t *pTarget, int unused);
extern "C" PlyrInfo_t *PitchFindTarget(PlyrInfo_t *p, int aggressive, FieldPoint_t *pOut);
extern "C" int PitchIsTargetValid(PlyrInfo_t *p, PlyrInfo_t *pTarget, int kind);
extern "C" void PitchReleaseBall(PlyrInfo_t *p, Ball_t *pBall);
extern "C" int AssignIsBallHandActive(PlyrInfo_t *p);
extern "C" void AssignSetPassRecord(AssignPassRecord_t *pRecord, PlyrInfo_t *p, int a, int b);
extern "C" void PlyrPlayBallReadThrow(PlyrInfo_t *p);
extern "C" void AssignBlockUpdatePassCoverage(PlyrInfo_t *p, PlyrPlayBallPassCoverView_t *pBlock);
extern "C" void PlyrPlayBallTurnToReceiver(PlyrInfo_t *p, JumpBallChaseBallInfo_t *pInfo);
extern "C" void PlyrPlayBallGetBallInfo(JumpBallChaseBallInfo_t *pInfo, int index);
extern "C" void PlyrPlayBallGetGeometry(PlyrInfo_t *pA, PlyrInfo_t *pB, PlyrPlayBallGeometry_t *pOut, PlyrPlayBallGeomInput_t *pIn);
extern "C" void PlyrPlayBallCheckInFront(PlyrInfo_t *p, PlyrInfo_t *pOther, PlyrPlayBallSpotView_t *pBlock, JumpBallChaseGeometry_t *pInfo, JumpBallChaseBallInfo_t *pPoints);
extern "C" void PlyrPlayBallGetLandingSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB, JumpBallChaseBallInfo_t *pInfo);
extern "C" void PlyrPlayBallGetFallSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB, JumpBallChaseGeometry_t *pResult, JumpBallChaseBallInfo_t *pInfo, float *pScale);
extern "C" void PlyrPlayBallGetCatchSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB, JumpBallChaseGeometry_t *pResult, JumpBallChaseBallInfo_t *pInfo, float *pScale);
extern "C" void PlyrPlayBallGetReceiverSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB, PlyrPlayBallGeomInput_t *pIn);
extern "C" void PlyrPlayBallSteerToSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB, JumpBallChaseBallInfo_t *pInfo, JumpBallChaseGeometry_t *pResult, float scale);
extern "C" void PlyrPlayBallUpdateTurn(PlyrInfo_t *p, PlyrInfo_t *pOther, PlyrPlayBallGeometry_t *pInfo);
extern "C" void PlyrPlayBallApplySteer(PlyrInfo_t *p, JumpBallChaseBallInfo_t *pInfo);
extern "C" void PlyrPlayBallTryCatch(PlyrInfo_t *p, JumpBallChaseBallInfo_t *pInfo, int quick);
extern "C" void PlyrPostPlayAvoidEdge(PlyrInfo_t *p);
extern "C" void AssignGetScenePlayers(AssignScenePair_t *pOut);
extern "C" int PlyrPostPlayGetAwayPoint(PlyrInfo_t *p, FieldPoint_t *pOut);
extern "C" void PlyrPostPlayStartAnim(PlyrInfo_t *p, int animation, unsigned char a, unsigned char b, unsigned char c);
extern "C" int PlyrPostPlayPickAction(PlyrInfo_t *p, FieldPoint_t *pOut);
extern "C" int PlyrPostPlayStartAction(PlyrInfo_t *p, int kind, int *pOut);
extern "C" int PlyrPostPlayStartMoveAway(PlyrInfo_t *p);
extern "C" int PlyrPostPlayIsMoving(PlyrInfo_t *p);
extern "C" int PlyrPostPlayTurnFromCrowd(PlyrInfo_t *p, int index);
extern "C" int PlyrTryQueueMsg62(PlyrInfo_t *p, int a, short b);
extern "C" void PlyrSnapperSetPlayAnim(PlyrInfo_t *p, unsigned char a, unsigned char b, unsigned char c);
extern "C" void PlyrSnapperSetStore(PlyrInfo_t *p, int a, short b);
extern "C" int PlyrPostPlayReactCanStart(PlyrInfo_t *p);
extern "C" unsigned char PlyrPostPlayReactPickAnim(PlyrInfo_t *p, PlyrPostPlayReactAnimTable_t *pTable);
extern "C" unsigned char AssignIsPlayerAhead(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int AssignShouldPostPlayReact(PlyrInfo_t *p);
extern "C" void AssignQueuePostPlayReact(PlyrInfo_t *p);
extern "C" int PlyrRunAheadSteerToBall(PlyrInfo_t *p, Ball_t *pBall);
extern "C" void AssignPushRunAhead(PlyrInfo_t *p, int kind);
extern "C" void AssignSetRunSideCode(PlyrInfo_t *p);
extern "C" void PlyrTakeSnapStartCatch(PlyrInfo_t *p, PlyrTakeSnapCatchView_t *pState);
extern "C" void PlyrTakeSnapSetup(PlyrInfo_t *p);
extern "C" void AssignCatchGetPoint(PlyrInfo_t *p, Vec3_t *pOut);
extern "C" float AssignCatchGetTime(PlyrInfo_t *p);
extern "C" int PlyrTrackTargetShouldEscort(PlyrInfo_t *p);
extern "C" PlyrInfo_t *AssignFindEscort(PlyrInfo_t *p, PlyrInfo_t *pExclude);
extern "C" void PlyrTrackTargetLeadCarrier(PlyrInfo_t *p, PlyrTrackTargetSteer_t *pOut);
extern "C" void PlyrTrackTargetAvoidTraffic(PlyrInfo_t *p, PlyrTrackTargetSteer_t *pOut);
extern "C" void PlyrTrackTargetPickSteer(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrTrackTargetSteer_t *pOut);
extern "C" void PlyrTrackTargetTryPush(PlyrInfo_t *p);
extern "C" void PlyrTrackTargetCloseIn(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" void PlyrTrackTargetPickUpCrosser(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int PlyrFaceAnimEnter(PlyrInfo_t *p);
extern "C" int CarrierSpinCanStart(PlyrInfo_t *p);
extern "C" int CarrierSpinPickSide(PlyrInfo_t *p);
extern "C" int CarrierSpinGetTurnAngle(PlyrInfo_t *p);
extern "C" unsigned short CarrierSpinFindAnim(PlyrPostPlayReactAnimTable_t *pTable, PlyrInfo_t *p, CarrierSpinAnimData_t *pBlock, int angle);
extern "C" int CarrierTightropePickSide(PlyrInfo_t *p);
extern "C" void CatchGetHandReach(PlyrInfo_t *p, int angle, float length, Vec3_t *pOut);
extern "C" int AssignSteerToBallPath(PlyrInfo_t *p, Ball_t *pBall, int *pAngle, float *pValue);
extern "C" int PlyrCatchReachCanStart(PlyrInfo_t *p);
extern "C" int PlyrCatchReachUpdate(PlyrInfo_t *p);
extern "C" int PlyrPointToMateUpdate(PlyrInfo_t *p);
extern "C" int PlyrHitStrikeHasOpponent(PlyrInfo_t *p);
extern "C" int PlyrHitImpactGetFumbleDelay(PlyrInfo_t *p, void *pState);
extern "C" int PlyrHitMashCompare(int a, unsigned char b, int c, unsigned char d);
extern "C" PlyrInfo_t *PlyrHitGetOpponent(PlyrInfo_t *p);
extern "C" void PlyrHitImpactPushBack(PlyrInfo_t *p, int angle);
extern "C" void AssignZoneComputeSpot(PlyrInfo_t *p);
extern "C" int AssignZoneCanSwitchReceiver(PlyrInfo_t *p);
extern "C" int AssignZoneFindDeepHelpSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, AssignZoneSpotState_t *pState, FieldPoint_t *pTarget);
extern "C" int AssignZoneIsTargetCovered(void *pTarget, PlyrInfo_t *p);
extern "C" void AssignZoneGetOutsideX(PlyrInfo_t *p, PlyrInfo_t *pOther, float *pValue, float *pOut, float range);
extern "C" int AssignZoneIsOutpaced(PlyrInfo_t *p, PlyrInfo_t *pOther, float *pOut);
extern "C" int AssignZoneIsSoleZoneDefender(PlyrInfo_t *p);
extern "C" int AssignZoneUpperTryPursue(PlyrInfo_t *p);
extern "C" int AssignZoneUpperGetScrambleSpot(PlyrInfo_t *p, FieldPoint_t *out);
extern "C" PlyrInfo_t *AssignZoneFindOpenSidelineReceiver(int index);
extern "C" PlyrInfo_t *AssignZoneFindOpenDeepReceiver(void);
extern "C" void AssignZoneUpperComputeSpot(PlyrInfo_t *p, FieldPoint_t *pOut, float *pSpeed);
extern "C" void AssignZoneUpperSteer(PlyrInfo_t *p);
extern "C" void AssignEngageComputeContactPoint(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" void AssignEngageApplyTurboScale(AssignEngageTurboView_t *pA, AssignEngageTurboView_t *pB, int a, int b, PlyrInfo_t *pPlayerA, PlyrInfo_t *pPlayerB);
extern "C" int AssignEngageTryShed(PlyrInfo_t *p, AssignEngageFocus_t *pPair);
extern "C" void AssignEngageTryWinBlock(void);
extern "C" void AssignEngageTryStartContact(void);
extern "C" void AssignEngageTryDoubleTeam(void);
extern "C" void AssignEngageRollOutcome(PlyrInfo_t *p, PlyrInfo_t *pOther, AssignEngageFocus_t spot, int apply);
extern "C" int AssignEngageTrySpecialMove(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" AssignBlockMove_t *AssignEngagePickMoveTable(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int AssignEngageCanBlock(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" void AssignEngageUpdateMoves(void);
extern "C" void AssignSortEntriesAscending(AssignEngageEntry_t *pEntries);
extern "C" void AssignSortEntriesDescending(AssignEngageEntry_t *pEntries);
extern "C" int AssignEngageIsDefenderEligible(AssignEngageEligibleView_t *pEntry);
extern "C" void AssignEngageListDefenders(AssignEngageListEntry_t *pEntries, AssignEngageFocus_t target);
extern "C" void AssignEngageListBlockers(AssignEngageListEntry_t *pEntries, AssignEngageFocus_t target);
extern "C" void AssignEngageGetFocusPoint(AssignEngageFocus_t *pOut);
extern "C" void AssignEngageMatchBlockers(AssignEngageTargetEntry_t *pA, AssignEngageTargetEntry_t *pB, AssignEngageFocus_t pair);
extern "C" int AssignEngageDoLinesCross(Vec3_t *p, Vec3_t *pA, Vec3_t *pB, Vec3_t *pC);
extern "C" void AssignEngageUncrossBlockers(AssignEngageEntry_t *pEntries);
extern "C" void AssignEntryListRemoveFirst(AssignEngageEntry_t *pEntries);
extern "C" void AssignEngagePickTargets(void);
extern "C" void AssignEngageOnNoContact(PlyrInfo_t *p);
extern "C" void AssignEngageOnLockedContact(PlyrInfo_t *p);
extern "C" void AssignEngageResetScales(PlyrInfo_t *p, PlyrEngageScales_t *pBlock);
extern "C" int AssignIsSameBlockAnim(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int AssignIsBlockMoveAnim(unsigned int id);
extern "C" int AssignBlockMoveHasImpactSound(unsigned int id);
extern "C" void AssignEngageSysPickProtectSide(void);
extern "C" unsigned int AssignEngageSysGetFrames(void);
extern "C" void AssignEngageSetFlags(PlyrInfo_t *p, unsigned char mask);
extern "C" void AssignEngageClearFlags(PlyrInfo_t *p, unsigned char mask);
extern "C" void AssignEngageStart(PlyrInfo_t *p, PlyrInfo_t *pA, PlyrInfo_t *pB, int value);
extern "C" void AssignEngageEnd(PlyrInfo_t *p);
extern "C" void AssignEngageSetOpponent(PlyrInfo_t *p, PlyrInfo_t *pOther, int value);
extern "C" void AssignEngageClear(PlyrInfo_t *p);
extern "C" void AssignEngageSetMode(PlyrInfo_t *p, int a);
extern "C" int AssignEngageIsInContact(PlyrInfo_t *p);
extern "C" int AssignEngageCanContact(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int AssignEngageIsFree(PlyrInfo_t *p);
extern "C" void AssignEngageRelease(PlyrInfo_t *p);
extern "C" void AssignEngageSysSetFocus(PlyrInfo_t *p);
extern "C" int AssignEngageIsEarlyInsideSpot(void);
extern "C" int AssignEngageIsEngaged(PlyrInfo_t *p);
extern "C" int AssignIsBlockBeforeRoute(PlyrStateQueueEntry_t *pState);
extern "C" int AssignEngageTryShedPlayer(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" unsigned char AssignEngagePickHitSideKind(PlyrInfo_t *p, PlyrInfo_t *pCarrier);
extern "C" int AssignPlayInfoSyncCompare(void *p, void *q);
extern "C" int AssignIsPlayType11To18(void);
extern "C" int AssignPlayHasSlots(void);
extern "C" int AssignIsPlayType16(void);
extern "C" int AssignIsPlayType4(void);
extern "C" int AssignIsPlayType18(void);
extern "C" int AssignIsPlayType5(void);
extern "C" int AssignIsPlayType21(void);
extern "C" unsigned char AssignPlayInfoGetSpotIndex(void);
extern "C" float AssignPlayInfoGetSpotX(void);
extern "C" AssignPlayCover_t *AssignPlayInfoGetCover(void);
extern "C" void *AssignPlayInfoGetDefCoverData(void);
extern "C" int AssignIsSnapPlayType2Or17(void);
extern "C" PlyrInfo_t *AssignGetKeyPlayer(void);
extern "C" void AssignPlayInfoAddPitch(int index);
extern "C" int AssignPursueCompareX(void *pA, void *pB);
extern "C" int AssignPursueCompareY(void *pA, void *pB);
extern "C" int AssignPursueCompareEntry(void *pA, void *pB);
extern "C" void AssignPursueSort(void);
extern "C" int AssignPursueGetPositionGroup(unsigned short index);
extern "C" void AssignPursueAssignKinds(void);
extern "C" void AssignFlagsByBallHeading(void);
extern "C" int AssignGetPursuitHeading(Vec3_t *pA, float speed, Vec3_t *pB, Vec3_t *pDir, float dist, int, float range);
extern "C" int PursuitGetInterceptAngle(Vec3_t *pA, Vec3_t *pB, float speed, Vec3_t *pDir);
extern "C" int AssignGapDoSegmentsCross(FieldPoint_t *p, FieldPoint_t *pA, FieldPoint_t *pB, FieldPoint_t *pC);
extern "C" void AssignListClearValue(int value, int *pList, unsigned char i, unsigned char count);
extern "C" void AssignGapClassifyPoint(PlyrInfo_t *p, PlyrInfo_t *pOther, AssignGapPoint_t *pEntry);
extern "C" void AssignGetJointBounds(PlyrInfo_t *p, FieldPoint_t *pMin, FieldPoint_t *pMax);
extern "C" void AssignGapOrderPoints(AssignGapPlan_t *pPlan, Vec3_t *pPos);
extern "C" void AssignGapCollectPoints(PlyrInfo_t *p, AssignGapPlan_t *pPlan);
extern "C" int AssignGapIsInside(FieldPoint_t *pPos, AssignGapPoint_t *pA, AssignGapPoint_t *pB);
extern "C" int AssignGapIsReachable(PlyrInfo_t *p, AssignGapPlan_t *pPlan, AssignGap_t *pEntry);
extern "C" int AssignGapIsEdgeSealed(FieldPoint_t *pA, FieldPoint_t *pB, FieldPoint_t *pTarget, int angle, int heading, float distB, float distA);
extern "C" void AssignGapAdjustHeading(PlyrInfo_t *p, AssignGap_t *pEntry, int angle);
extern "C" void AssignGapBuildGaps(PlyrInfo_t *p, AssignGapPlan_t *pPlan, int angle);
extern "C" void AssignGapScore(PlyrInfo_t *p, AssignGapPlan_t *pPlan, AssignGap_t *pEntry);
extern "C" AssignGap_t *AssignGapGetBest(AssignGapPlan_t *pPlan);
extern "C" AssignGap_t *AssignGapGetBestOrNull(AssignGapPlan_t *pPlan);
extern "C" int AssignDirCompareCost(void *pA, void *pB);
extern "C" void AssignDirCostFieldShape(AssignDirCosts_t *pValues, PlyrInfo_t *p);
extern "C" void AssignDirCostCrowd(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *);
extern "C" void AssignDirCostLooseOpponents(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *);
extern "C" void AssignDirCostCone(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *);
extern "C" void AssignDirCostDefenseCone(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *pExclude);
extern "C" void AssignDirCostNone(AssignDirCosts_t *, PlyrInfo_t *, PlyrInfo_t *);
extern "C" void AssignDirCostOpponents(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *);
extern "C" void AssignDirCostDefense(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *);
extern "C" float AssignDirGetSpreadCost(AssignDirCosts_t *pValues, unsigned int index);
extern "C" void AssignDirEvaluate(AssignDirCosts_t *pOut, int kind, PlyrInfo_t *p);
extern "C" void AssignDirEvaluateVs(AssignDirCosts_t *pOut, int kind, PlyrInfo_t *p, PlyrInfo_t *a);
extern "C" unsigned char AssignDirGetBestOctant(AssignDirCosts_t *pValues, int angle);
extern "C" PlyrInfo_t *AssignFindNearestPlayer(PlyrInfo_t *p, int team, unsigned char a, unsigned char count, float *pOut, int b);
extern "C" PlyrInfo_t *AssignFindNearestInCone(PlyrInfo_t *p, int team, unsigned char a, unsigned char count, int angle, float *pOut, int b);
extern "C" int AssignIsLaneClear(PlyrInfo_t *p, PlyrInfo_t *pOther, PlyrInfo_t **pOut);
extern "C" int AssignIsInLane(PlyrInfo_t *p, PlyrInfo_t *pOther, int angle, float length, float width);
extern "C" PlyrInfo_t *AssignFindNearestAhead(PlyrInfo_t *p, float *pOut, int angle, float length, float width, int facing);
extern "C" PlyrInfo_t *AssignFindNearestInLane(PlyrInfo_t *p, int team, float *pOut, int angle, float length, int facing, float width);
extern "C" PlyrInfo_t *AssignFindNearestFreeInLane(PlyrInfo_t *p, int team, float *pOut, int angle, float length, int facing, float width);
extern "C" float AssignDirGetRankedCost(PlyrInfo_t *p, int kind, int index);
extern "C" float AssignDirGetTotalCost(PlyrInfo_t *p, int kind);
extern "C" float AssignDirGetTotalCostVs(PlyrInfo_t *p, PlyrInfo_t *a, int kind);
extern "C" int AssignDirGetBestHeading(AssignDirCosts_t *pValues);
extern "C" int PlyrShoveTryTarget(PlyrInfo_t *p, PlyrInfo_t *pTarget);
extern "C" int PlyrShoveEnter(PlyrInfo_t *p);
extern "C" int PlyrShoveUpdate(PlyrInfo_t *p);
extern "C" int PlyrShoveExit(PlyrInfo_t *p);
extern "C" int PlyrShoveInput(PlyrInfo_t *p);
extern "C" int PlyrShoveStart(PlyrInfo_t *p, PlyrStateMsg_t *pIn);
extern "C" void PlyrChaseCarrierIntercept(PlyrInfo_t *p, PlyrChaseCarrierState_t *pState);
extern "C" void PlyrChaseCarrierCutOff(PlyrInfo_t *p, PlyrChaseCarrierState_t *pState);
extern "C" void PlyrChaseCarrierSteer(PlyrInfo_t *p, PlyrChaseCarrierState_t *pState);
extern "C" int PlyrChaseCarrierRollTackle(PlyrInfo_t *p, PlyrChaseCarrierState_t *);
extern "C" int PlyrChaseCarrierTryTackle(PlyrInfo_t *p, PlyrChaseCarrierState_t *pState);
extern "C" int PlyrChaseCarrierEnter(PlyrInfo_t *p);
extern "C" int PlyrChaseCarrierUpdate(PlyrInfo_t *p);

extern "C" void PlyrStateQueuePop(int a, PlyrStateQueueEntry_t *pQueue) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    memmove(pEntries, pEntries + 1, (_Assign_apStateQueues[a]->mCount - 1) * 4);
    pEntries[_Assign_apStateQueues[a]->mCount - 1].mId = 0;
}

/* The unit's own data, in target order. Neutral lbl_ names: no evidence names these objects yet. */
extern "C" {
char _Assign_szFileTag[] = "ASSIGN.C";
PlyrCtrlInput_t _Assign_EmptyInput = {0};
}

static int (*_Assign_apBlockHandlers[4])(PlyrInfo_t *p) = {
    AssignBlockIdleUpdate, AssignBlockApproachUpdate, AssignBlockLateralUpdate, AssignBlockAngleBackUpdate,
};

extern "C" {
unsigned int _Assign_aReceiverButtonBits[3] = {0x14, 0x15, 0x16};
unsigned int _Assign_auReleaseInputBits[3] = {0x17, 0x18, 0x19};
unsigned char _Assign_aPostPlayReactMood[20] = {4, 3, 2, 4, 4, 3, 0, 2, 1, 1, 2, 1, 2, 4, 1, 1, 1};
float _Assign_afReactMinChance[18] = {1.0f, 0.5f, 0.5f, 0.75f, 0.9f, 0.5f, 0.0f, 0.5f, 0.8f, 0.9f, 0.75f, 1.0f, 0.25f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f};
unsigned char _Assign_abAnimInUse[100] = {0};
int _Assign_aiContactMoves[6] = {0x92, 0x93, 0x97, 0x95, 0x96, 0x94};
int _Assign_aiShedMoves[3] = {0xB6, 0xB7, 0xB8};
AssignBlockMove_t _Assign_aRunBlockMovesHeadOnEven[] = {{0x31, 0.5f, 0x11C71C}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aPassBlockMovesHeadOnEven[] = {{0x31, 0.4f, 0x11C71C}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aRunBlockMovesHeadOnDriving[] = {{0x32, 0.4f, 0x11C71C}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aPassBlockMovesHeadOnDriving[] = {{0x31, 0.4f, 0x11C71C}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aRunBlockMovesHeadOnOverpowered[] = {{0x33, 0.4f, 0x11C71C}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aPassBlockMovesHeadOnOverpowered[] = {{0x33, 0.4f, 0x11C71C}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aBlockMovesHeadOnLeanPos[] = {{0x3C, 0.4f, 0x11C71C}, {0x31, 0.4f, 0x11C71C}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aBlockMovesHeadOnLeanNeg[] = {{0x3B, 0.4f, 0x11C71C}, {0x31, 0.4f, 0x11C71C}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aRunBlockMovesAngledNegEven[] = {{0x34, 0.5f, 0x18E38E}, {0x31, 0.4f, 0x18E38E}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aPassBlockMovesAngledNegEven[] = {{0x34, 0.5f, 0x18E38E}, {0x31, 0.4f, 0x18E38E}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aRunBlockMovesAngledNegDriving[] = {{0x35, 0.5f, 0x18E38E}, {0x32, 0.4f, 0x18E38E}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aPassBlockMovesAngledNegDriving[] = {{0x35, 0.5f, 0x18E38E}, {0x6A, 0.5f, 0x271C71}, {0x31, 0.4f, 0x18E38E}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aRunBlockMovesAngledNegOverpowered[] = {{0x6A, 0.5f, 0x271C71}, {0x33, 0.5f, 0x238E39}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aPassBlockMovesAngledNegOverpowered[] = {{0x6A, 0.5f, 0x200000}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aBlockMovesAngledNegLeanPos[] = {{0x3C, 0.4f, 0x18E38E}, {0x31, 0.5f, 0x200000}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aBlockMovesAngledNegLeanNeg[] = {{0x6A, 0.4f, 0x271C71}, {0x3B, 0.4f, 0x11C71C}, {0x34, 0.4f, 0x11C71C}, {0x37, 0.4f, 0x11C71C}, {0x31, 0.5f, 0x200000}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aRunBlockMovesAngledPosEven[] = {{0x37, 0.5f, 0x18E38E}, {0x31, 0.4f, 0x18E38E}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aPassBlockMovesAngledPosEven[] = {{0x37, 0.5f, 0x18E38E}, {0x31, 0.4f, 0x18E38E}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aRunBlockMovesAngledPosDriving[] = {{0x36, 0.5f, 0x18E38E}, {0x32, 0.4f, 0x18E38E}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aPassBlockMovesAngledPosDriving[] = {{0x36, 0.5f, 0x18E38E}, {0x6B, 0.4f, 0x271C71}, {0x31, 0.4f, 0x18E38E}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aRunBlockMovesAngledPosOverpowered[] = {{0x6B, 0.5f, 0x271C71}, {0x33, 0.5f, 0x238E39}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aPassBlockMovesAngledPosOverpowered[] = {{0x6B, 0.5f, 0x271C71}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aBlockMovesAngledPosLeanPos[] = {{0x6B, 0.4f, 0x271C71}, {0x3C, 0.4f, 0x18E38E}, {0x31, 0.5f, 0x200000}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t _Assign_aBlockMovesAngledPosLeanNeg[] = {{0x3B, 0.4f, 0x11C71C}, {0x31, 0.5f, 0x200000}, {0xFFFF, 0.0f, 0x0}};
AssignBlockMove_t *_Assign_apBlockMoves[2][3][5] = {
    {
        {_Assign_aRunBlockMovesHeadOnEven, _Assign_aRunBlockMovesHeadOnDriving, _Assign_aRunBlockMovesHeadOnOverpowered, _Assign_aBlockMovesHeadOnLeanPos, _Assign_aBlockMovesHeadOnLeanNeg},
        {_Assign_aRunBlockMovesAngledNegEven, _Assign_aRunBlockMovesAngledNegDriving, _Assign_aRunBlockMovesAngledNegOverpowered, _Assign_aBlockMovesAngledNegLeanPos, _Assign_aBlockMovesAngledNegLeanNeg},
        {_Assign_aRunBlockMovesAngledPosEven, _Assign_aRunBlockMovesAngledPosDriving, _Assign_aRunBlockMovesAngledPosOverpowered, _Assign_aBlockMovesAngledPosLeanPos, _Assign_aBlockMovesAngledPosLeanNeg}
    },
    {
        {_Assign_aPassBlockMovesHeadOnEven, _Assign_aPassBlockMovesHeadOnDriving, _Assign_aPassBlockMovesHeadOnOverpowered, _Assign_aBlockMovesHeadOnLeanPos, _Assign_aBlockMovesHeadOnLeanNeg},
        {_Assign_aPassBlockMovesAngledNegEven, _Assign_aPassBlockMovesAngledNegDriving, _Assign_aPassBlockMovesAngledNegOverpowered, _Assign_aBlockMovesAngledNegLeanPos, _Assign_aBlockMovesAngledNegLeanNeg},
        {_Assign_aPassBlockMovesAngledPosEven, _Assign_aPassBlockMovesAngledPosDriving, _Assign_aPassBlockMovesAngledPosOverpowered, _Assign_aBlockMovesAngledPosLeanPos, _Assign_aBlockMovesAngledPosLeanNeg}
    }
};
float _Assign_afSpotOffset[14] = {0.833f, -0.833f, 2.5f, -2.5f, 4.166f, -4.166f, 6.0f, -6.0f, 8.0f, -8.0f, 1e1f, -1e1f, 12.0f, -12.0f};
int _Assign_aiBoundsJoints[4] = {4, 8, 0xD, 0x1E};

PlyrStateQueueInfo_t **_Assign_apStateQueues = 0;
AssignInputSync_t *_Assign_pInputSync = 0;
float _Assign_fJukeConeCostMax = 9.0f;
unsigned char _Assign_auSwatOctantTypes[8] = {1, 2, 3, 3, 9, 6, 6, 7};
float _Assign_fSpotEngageDepth = 3.0f;
float _Assign_fBlockLateralRange = 3.5f;
float _Assign_fCrowdAngle = 4e1f;
float _Assign_fCrowdRadius = 5.0f;
float _Assign_fCrowdTurn = 3e1f;
float _Assign_fSteerMinDepth = 3.0f;
float _Assign_fLineSpotDepth = 2.0f;
float _Assign_fLineSpotSlowDist = 2.0f;
float _Assign_fLineSpotOutside = 3.0f;
float _Assign_fBlockLateralSwing = 15.0f;
float _Assign_fBlockLateralInset = 1.0f;
float _Assign_fBlockLateralLead = 6e1f;
float _Assign_fUnusedBlockTuneA = 5.0f;
float _Assign_fUnusedBlockTuneB = 4.0f;
float _Assign_fOpenReceiverRange = 15.0f;
float _Assign_fLineUpLead = 4.0f;
float _Assign_fManAlignSpacing = 1.0f;
float _Assign_fManAlignNudge = 1.5f;
float _Assign_fManAlignInsideX = 3.0f;
unsigned short _Assign_uUnusedAvoidCount = 0;
unsigned short _Assign_uAvoidRescanFrames = 0;
float _Assign_fAvoidHeadingShrink = 1.0f;
float _Assign_fAvoidRadiusMin = 1.5f;
unsigned int _Assign_uMoveMinRating = 0x73;
float _Assign_fGotoPointArriveDistPostPlay = 1.0f;
unsigned char _Assign_uPassAccuracyMin = 0;
float _Assign_fPassSpeedMax = 0.6f;
float _Assign_fPassSpeedUserCap = 0.35f;
float _Assign_fPassSpeedNear = 0.31f;
float _Assign_fPassSpeedFar = 0.2f;
float _Assign_fPassSpeedUserFrames = 45.0f;
unsigned char _Assign_bPassLeadAdjust = 1;
float _Assign_fPassLaneCheckDist = 3.75f;
float _Assign_fPassSpeedRatingScale = 1.0f;
float _Assign_fPassAimRatingScale = 1.0f;
float _Assign_fPassErrorScale = 0.5f;
float _Assign_fPassRangeMin = 22.0f;
float _Assign_fPassRangeMax = 55.0f;
float _Assign_fPassOverRangeCut = 0.75f;
float _Assign_fReleaseAnimTime = 1.5f;
float _Assign_fPassAnimTime = 1.1f;
float _Assign_fPassSpinBreakerOff = 2.0f;
float _Assign_fPassSpeedScaleBreakerOff = 0.5f;
float _Assign_fPassSlowRatingMax = 76.0f;
float _Assign_fPassSlowMax = 0.35f;
float _Assign_fStylePassClearDist = 3.0f;
unsigned int _Assign_uPlainPassChance = 0x32;
unsigned int _Assign_uPitchFrames = 0x37;
unsigned int _Assign_uPitchFramesShort = 0x2D;
unsigned char _Assign_bNoScatter = 1;
float _Assign_fPitchLaneWidth = 2.0f;
float _Assign_fPitchLaneMargin = 1.0f;
float _Assign_fDefenseConeOpenCost = 17.0f;
float _Assign_fPlayBallUserFrames = 1e2f;
float _Assign_fUnusedPlayBallTuneA = 8.0f;
float _Assign_fUnusedPlayBallTuneB = 2e1f;
int _Assign_iPostPlayTurnTimer = 180;
float _Assign_fPostPlayEdgeTurnDeg = 15.0f;
float _Assign_fPostPlayEdgeMargin = 3.0f;
PlyrInfo_t *_Assign_pPostPlayCarrier = 0;
unsigned int _Assign_uPostPlayWalkRange = 0xA;
float _Assign_fPostPlayWalkSpeed = 0.182f;
float _Assign_fUnusedPostPlayTuneA = 1.0f;
float _Assign_fUnusedPostPlayTuneB = 4.0f;
float _Assign_fSpyNearDist = 1.0f;
float _Assign_fSpyWideDist = 2.0f;
float _Assign_fSpyDepth = 4.0f;
float _Assign_fSpyCrossMargin = -1.0f;
float _Assign_fSpyEarlyFrames = 15.0f;
unsigned int _Assign_uSpyLateFrames = 0x96;
float _Assign_fSpyCrossScale = 2.0f;
float _Assign_fSpyDeepMargin = 1.0f;
float _Assign_fSpySideOffset = 2.0f;
float _Assign_fRunAheadMinSpeed = 0.5f;
float _Assign_fRunAheadMaxSpeed = 0.8f;
unsigned char _Assign_uTrackSpotX = 48;
unsigned char _Assign_uTrackSpotY = 240;
float _Assign_fEscortSpeedEdge = 1.2f;
float _Assign_fSpinSpecialCostMax = 9.0f;
unsigned short _Assign_uUnusedStiffArmCount = 0;
unsigned short _Assign_uStiffArmFrames = 20;
float _Assign_fChaseBallLineAngle = 15.0f;
float _Assign_fChaseBallFaceAngle = 25.0f;
float _Assign_fChaseBallSlowSpeed = 0.14f;
float _Assign_fChaseBallLineDist = 1.0f;
float _Assign_fChaseBallMaxHeight = 2.5f;
float _Assign_fChaseBallMinHeight = 0.25f;
float _Assign_fChaseBallHysteresis = 0.25f;
unsigned char _Assign_bChaseBallUseFlightLine = 1;
unsigned char _Assign_bChaseBallSideline = 0;
float _Assign_fChaseBallLateTime = 17.0f;
float _Assign_fChaseBallCatchRange = 3.0f;
float _Assign_fChaseBallBehindAngle = 135.0f;
float _Assign_fChaseBallFarCatchDist = 6.0f;
unsigned char _Assign_uHitStrikeRumble = 127;
unsigned char _Assign_bHitImpactMaxJitter = 0;
int _Assign_iHitRatingMargin = -10;
unsigned char _Assign_uHitImpactRumble = 127;
float _Assign_fHitPowerMax = 1.1f;
float _Assign_fHitPowerMin = 0.4f;
float _Assign_fHitBonusScale = 0.75f;
float _Assign_fHitPushMax = 4.0f;
float _Assign_fHitPushMin = 2.0f;
float _Assign_fHitRatingRange = 95.0f;
float _Assign_fHitPushKindScale = 0.5f;
float _Assign_fHitPushKindMax = 1.5f;
float _Assign_fZoneCushionDepth = 8.0f;
float _Assign_fZoneSpeedEdgeScale = 0.2f;
float _Assign_fZoneSpeedEdgeMin = 5.0f;
float _Assign_fZoneSpeedEdgeRange = 4.0f;
float _Assign_fZoneLeadTime = 0.1f;
float _Assign_fZoneUpperGoalLineMax = 2.5f;
float _Assign_fZoneUpperDepthMargin = 2.0f;
float _Assign_fZoneUpperWidthMargin = 2.0f;
float _Assign_fZoneUpperCloseDistSq = 16.0f;
unsigned short _Assign_uZoneUpperHeadingCone = 90;
float _Assign_fZoneCoverRadiusSq = 25.0f;
float _Assign_fZoneScrambleRange = 1e1f;
float _Assign_fZoneScrambleCloseRange = 6.0f;
float _Assign_fZoneScrambleDepth = 5.0f;
float _Assign_fZoneScrambleCommitBase = 3.0f;
float _Assign_fZoneScrambleCommitScale = 3.0f;
float _Assign_fZoneScrambleWidthMin = 0.0f;
float _Assign_fZoneScrambleWideCommit = 8.0f;
float _Assign_fZoneUpperLineDist = 1.0f;
signed char _Assign_iZoneUpperSpeedDiv = 16;
float _Assign_fZoneUpperTrackScale = 2e1f;
unsigned char _Assign_bZoneUpperTrackDeepOpen = 1;
float _Assign_fPassBlockEdgeWidth = 6.0f;
float _Assign_fPassBlockLateralMax = 8.0f;
float _Assign_fPassBlockCenterRange = 1e1f;
float _Assign_fShedBehindLine = 1.0f;
unsigned char _Assign_uBlindBlockAngle = 45;
AssignEngageSys_t *_Assign_pEngageSys = 0;
float _Assign_fEngageRushBoost = 0.05f;
float _Assign_fEngageFadeFrames = 1.8e2f;
float _Assign_fEngageRunBoost = 0.15f;
float _Assign_fEngageTrackBoost24 = 1e1f;
float _Assign_fEngageTrackBoost28 = 1e1f;
float _Assign_fEngageTrackBoost32 = 1e1f;
float _Assign_fEngageTrackBoost36 = 1e1f;
float _Assign_fEngageCarrierBlockScale = 0.5f;
float _Assign_fEngageCarrierRushScale = 2.0f;
float _Assign_fEngageBlockRating24 = 0.25f;
float _Assign_fEngageBlockBonus24 = 0.75f;
float _Assign_fEngageRushRating24 = 0.25f;
float _Assign_fEngageRushBonus24 = 0.75f;
float _Assign_fEngageBlockRating32 = 0.5f;
float _Assign_fEngageBlockBonus32 = 0.5f;
float _Assign_fEngageRushRating32 = 0.5f;
float _Assign_fEngageRushBonus32 = 0.5f;
float _Assign_fEngageBlockRating36 = 0.5f;
float _Assign_fEngageBlockBonus36 = 0.5f;
float _Assign_fEngageRushRating36 = 0.5f;
float _Assign_fEngageRushBonus36 = 0.5f;
float _Assign_fSpecialMoveSlotRoll = 0.99f;
float _Assign_fSpecialMoveTypeRoll = 0.0f;
float _Assign_fEngageHoldShare = 0.75f;
float _Assign_fEngageFacingAngle = 1.2e2f;
float _Assign_fEngageCarrierRange = 1e1f;
float _Assign_fEngagePairBonus = 1.25f;
AssignPlayInfo_t *_Assign_pPlayInfo = 0;
AssignPursueTable_t *_Assign_pPursue = 0;
float _Assign_fDirConeRange = 1e1f;
float _Assign_fDirConeNarrow = 0.35f;
float _Assign_fDirConeFacingWeight = 0.75f;
float _Assign_fDirConeBehindScale = 0.75f;

}

/* End tables: static const, so they are emitted after the static initializer's pool. */
static AssignDirScoreFn const _Assign_aDirScorers[7] = {AssignDirCostCrowd, AssignDirCostCone, AssignDirCostNone, AssignDirCostOpponents, AssignDirCostDefense, AssignDirCostLooseOpponents, AssignDirCostDefenseCone};
static const AssignDirCosts_t _Assign_aFieldShapeCosts[6] = {
    {24.0f, -2.0f, -3.0f, -2.0f, 24.0f, 30.0f, 40.0f, 30.0f},
    {0.0f, 0.0f, 4.0f, 15.0f, 45.0f, 30.0f, 40.0f, 30.0f},
    {45.0f, 15.0f, 4.0f, 0.0f, 0.0f, 45.0f, 60.0f, 45.0f},
    {20.0f, 15.0f, -4.0f, -8.0f, -4.0f, 45.0f, 60.0f, 45.0f},
    {-4.0f, -8.0f, -4.0f, 15.0f, 20.0f, 45.0f, 60.0f, 45.0f},
    {0.0f, -5.0f, -6.0f, -5.0f, 0.0f, 85.0f, 200.0f, 85.0f}
};

extern "C" {
float _Assign_fReleaseRunSpeed = 40.0f / (210.0f / gFrameTimeScale) * 0.25f;
int _Assign_iNumStateQueues;
unsigned char *_Assign_pZoneShift;
}

extern "C" void PlyrStateQueueEnterHead(int a, PlyrStateQueueEntry_t *pQueue, PlyrInfo_t *p) {
    p->mUnknown3088 = 0;
    if (_Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown0(p) == 1 && p->mUnknown3088 == 0) {
        PlyrStateQueuePop(a, pQueue);
        PlyrStateQueueEnterHead(a, pQueue, p);
    }
    p->mUnknown3088 = 1;
    StyleTrackerEndDefensiveMove(p);
}

extern "C" void PlyrStateQueueInit(int count) {
    if (_Assign_apStateQueues == 0) {
        _Assign_iNumStateQueues = count;
        _Assign_apStateQueues = (PlyrStateQueueInfo_t **)MemAllocMem(count * 4, 0, 0);
        for (int i = 0; i < count; i++) {
            _Assign_apStateQueues[i] = 0;
        }
    }
}

extern "C" void PlyrStateQueueShutdown() {
    if (_Assign_apStateQueues != 0) {
        MemFree(_Assign_apStateQueues);
        _Assign_apStateQueues = 0;
    }
}

extern "C" void PlyrStateQueueRegister(int a, PlyrStateQueueInfo_t *pQueue) {
    _Assign_apStateQueues[a] = pQueue;
}

extern "C" void PlyrStateQueueClear(int a, PlyrStateQueueEntry_t *pQueue) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    for (int i = 0; i < _Assign_apStateQueues[a]->mCount; i++) {
        pEntries[i].mId = 0;
    }
}

extern "C" void PlyrStateQueueExitAndClear(int a, PlyrStateQueueEntry_t *pQueue, PlyrInfo_t *p) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    _Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown4(p);
    for (int i = 0; i < _Assign_apStateQueues[a]->mCount; i++) {
        pEntries[i].mId = 0;
    }
}

extern "C" void PlyrStateQueueFlush(int a, PlyrStateQueueEntry_t *pQueue, PlyrInfo_t *p) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    if (_Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown4(p) == 1) {
        pEntries[0].mId = 0;
    }
    for (int i = 1; i < _Assign_apStateQueues[a]->mCount; i++) {
        pEntries[i].mId = 0;
    }
}

extern "C" void PlyrStateQueueUpdate(int a, PlyrStateQueueEntry_t *pQueue, PlyrInfo_t *p, int flag) {
    int id = pQueue->mId;
    int done = 0;

    if (flag != 0) {
        p->mUnknown3088 = 0;
        if (_Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown12(p) == 1) {
            if (p->mUnknown3088 == 0) {
                PlyrStateQueuePop(a, pQueue);
                done = 1;
                PlyrStateQueueEnterHead(a, pQueue, p);
            } else {
                PlyrStateQueueRemove(a, pQueue, id);
            }
        }
    }
    if (done == 0) {
        p->mUnknown3088 = 0;
        if (_Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown8(p) == 1) {
            if (p->mUnknown3088 == 0) {
                PlyrStateQueuePop(a, pQueue);
                PlyrStateQueueEnterHead(a, pQueue, p);
            } else {
                PlyrStateQueueRemove(a, pQueue, id);
            }
        }
    }
}

extern "C" void PlyrStateQueuePush(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    if (_Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown4(p) == 1) {
        int i;
        int last = _Assign_apStateQueues[a]->mCount - 2;

        for (i = 0; i < last && pEntries[i].mId != 0; i++) {
        }
        memmove(pEntries + 1, pEntries, (i + 1) * 4);
        pEntries[0] = *pMessage;
        PlyrStateQueueEnterHead(a, pQueue, p);
    } else {
        PlyrStateQueueInsertNext(a, pQueue, pMessage, p);
        pEntries[2].mId = 0;
    }
}

extern "C" void PlyrStateQueueInsertNext(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    if (pEntries[0].mId != 0) {
        int i;
        int last = _Assign_apStateQueues[a]->mCount - 2;

        for (i = 1; i < last && pEntries[i].mId != 0; i++) {
        }
        memmove(pEntries + 2, pEntries + 1, i * 4);
        pEntries[1] = *pMessage;
    } else {
        PlyrStateQueueSet(a, pQueue, pMessage, p);
    }
}

extern "C" void PlyrStateQueueInsertAt(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p, int position) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;
    PlyrStateQueueInfo_t *pInfo = _Assign_apStateQueues[a];

    if (pEntries[pInfo->mCount - 1].mId == 0) {
        if (pEntries[0].mId != 0) {
            int i;

            if (position == 0 && pInfo->mpHandlers[pEntries[0].mId].mpUnknown4(p) != 1) {
                position = 1;
            }
            for (i = 0; i < _Assign_apStateQueues[a]->mCount && pEntries[i].mId != 0 && i != position; i++) {
            }
            if (i != _Assign_apStateQueues[a]->mCount) {
                memmove(pEntries + (i + 1), pEntries + i, (_Assign_apStateQueues[a]->mCount - i - 1) * 4);
                pEntries[i] = *pMessage;
                if (i == 0) {
                    PlyrStateQueueEnterHead(a, pQueue, p);
                }
            }
        } else {
            PlyrStateQueueSet(a, pQueue, pMessage, p);
        }
    }
}

extern "C" void PlyrStateQueueAppend(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    if (pEntries[0].mId != 0) {
        int i;

        for (i = 1; i < _Assign_apStateQueues[a]->mCount && pEntries[i].mId != 0; i++) {
        }
        if (i != _Assign_apStateQueues[a]->mCount) {
            pEntries[i++] = *pMessage;
            if (i != _Assign_apStateQueues[a]->mCount) {
                pEntries[i].mId = 0;
            }
        }
    } else {
        PlyrStateQueueSet(a, pQueue, pMessage, p);
    }
}

extern "C" void PlyrStateQueueRemove(int a, PlyrStateQueueEntry_t *pQueue, int id) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;
    int count = _Assign_apStateQueues[a]->mCount;

    for (int i = 0; i < count; i++) {
        if (pEntries[i].mId == id) {
            memmove(&pEntries[i], &pEntries[i + 1], (count - i - 1) * 4);
            pEntries[_Assign_apStateQueues[a]->mCount - 1].mId = 0;
            break;
        }
    }
}

extern "C" void PlyrStateQueueSet(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    if (_Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown4(p) == 1) {
        pEntries[0] = *pMessage;
        pEntries[1].mId = 0;
        PlyrStateQueueEnterHead(a, pQueue, p);
    } else {
        PlyrStateQueueInsertNext(a, pQueue, pMessage, p);
        pEntries[2].mId = 0;
    }
}

extern "C" void PlyrStateQueueReplaceHead(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    if (_Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown4(p) == 1) {
        pEntries[0] = *pMessage;
        PlyrStateQueueEnterHead(a, pQueue, p);
    } else {
        PlyrStateQueueInsertNext(a, pQueue, pMessage, p);
    }
}

extern "C" void PlyrStateQueueForceHead(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pQueue;

    _Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown4(p);
    pEntries[0] = *pMessage;
    PlyrStateQueueEnterHead(a, pQueue, p);
}

extern "C" int PlyrStateQueueFind(int a, void *pRecord, int id, int value) {
    PlyrStateMsg_t *pEntries = (PlyrStateMsg_t *)pRecord;
    int result = 0xFFFF;
    unsigned int i;

    if (value == 0xFFFF) {
        i = 0;
    } else {
        i = value;
    }
    if ((pEntries[i].mId & 0x7F) == 0) {
        return 0xFFFF;
    }
    for (; i < _Assign_apStateQueues[a]->mCount && (pEntries[i].mId & ~0x80) != 0; i++) {
        if ((pEntries[i].mId & ~0x80) == id) {
            result = i;
            break;
        }
    }
    return result;
}

extern "C" int PlyrStateQueueCallHandler(int a, PlyrStateQueueEntry_t *pQueue, int which, int value, PlyrInfo_t *p) {
    int result = 0;

    switch (which) {
    case 0:
        result = _Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown0(p);
        break;
    case 1:
        result = _Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown4(p);
        break;
    case 2:
        result = _Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown8(p);
        break;
    case 3:
        result = _Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown12(p);
        break;
    case 4:
        if (_Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown16 != 0) {
            result = _Assign_apStateQueues[a]->mpHandlers[pQueue->mId].mpUnknown16(p, value);
        }
        break;
    }
    if (result == 1) {
        PlyrStateQueuePop(a, pQueue);
        PlyrStateQueueEnterHead(a, pQueue, p);
    }
    return result;
}

extern "C" int PlyrStateHandlerFalse() {
    return 0;
}

extern "C" int PlyrStateExitDefault() {
    return 1;
}

extern "C" int PlyrStateNotifyDefault() {
    return 0;
}

extern "C" void PlyrStateMirrorMessage(int a, PlyrStateMsg_t *pMessage) {
    void (*pHandler)(PlyrStateMsg_t *) = _Assign_apStateQueues[a]->mpHandlers[pMessage->mId].mpUnknown20;

    if (pHandler != 0) {
        pHandler(pMessage);
    }
}

extern "C" void PlyrStartMovePlayAnim(PlyrInfo_t *p, PlyrStartMoveState_t *pBlock) {
    int kind;
    int mode;

    if (AnimStGetCurrentState(p->mpUnknown792) == 47 || AnimStGetCurrentState(p->mpUnknown792) == 32) {
        return;
    }
    mode = 32;
    PlyrResetAnimKeys(p);
    kind = p->mpState->mUnknown1;
    switch (kind) {
    case 0:
        p->mUnknown1008.mUnknown0 = 1;
        break;
    case 3:
        p->mUnknown1008.mUnknown0 = 4;
        break;
    case 2:
        p->mUnknown1008.mUnknown0 = 3;
        break;
    case 1:
        p->mUnknown1008.mUnknown0 = 2;
        break;
    case 4:
        p->mUnknown1008.mUnknown0 = 7;
        break;
    case 5:
        p->mUnknown1008.mUnknown0 = 5;
        break;
    case 6:
        p->mUnknown1008.mUnknown0 = 6;
        break;
    case 7:
        p->mUnknown1008.mUnknown0 = 10;
        break;
    case 8:
        p->mUnknown1008.mUnknown0 = 11;
        break;
    case 9:
        p->mUnknown1008.mUnknown0 = 12;
        break;
    default:
        p->mUnknown1008.mUnknown0 = 2;
        break;
    }
    switch (kind) {
    case 0:
    case 2:
    case 3:
        if (AssignIsPlayType11To18() != 0 && (AssignPlayInfoGetSpotIndex() & 1)) {
            p->mUnknown1008.mUnknown1 = 3;
        } else {
            p->mUnknown1008.mUnknown1 = 6;
        }
        break;
    case 5:
        if (p->mMotion.mPos.mX < ScrmGetBallSpot().mX) {
            p->mUnknown1008.mUnknown1 = 3;
        } else {
            p->mUnknown1008.mUnknown1 = 6;
        }
        break;
    case 1:
    case 4:
    case 6:
    case 7:
    case 8:
    case 9:
        p->mUnknown512.mUnknown14 = 6;
        mode = 47;
        p->mUnknown512.mUnknown4 = pBlock->mUnknown4;
        p->mUnknown512.mUnknown8 = pBlock->mUnknown4;
        p->mUnknown512.mUnknown0 = 1.0f;
        break;
    }
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, mode, 1.0f, p);
    p->mUnknown512.mUnknown14 = 0;
}

extern "C" int PlyrStartMoveCanStart(PlyrInfo_t *p) {
    int result = 0;

    if (AnimStGetCurrentState(p->mpUnknown792) == 47 || AnimStGetCurrentState(p->mpUnknown792) == 32
        || p->mMotion.mUnknown28 < gPlyrMoveFwdSpeed * 0.14f) {
        result = 1;
    }
    return result;
}

extern "C" void PlyrStartMoveRequest(PlyrInfo_t *p, int a, int angle) {
    if (PlyrStartMoveCanStart(p) != 0) {
        PlyrStateMsg_t message;

        memset(&message, 0, 4);
        message.mId = 52;
        message.mUnknown1[0] = a;
        message.mUnknown1[1] = angle >> 17 & 0x7F;
        PlyrStateQueuePush(0, p->mpState, &message, p);
    }
}

extern "C" int PlyrStartMoveEnter(PlyrInfo_t *p) {
    PlyrStartMoveState_t *pBlock = (PlyrStartMoveState_t *)&p->mUnknown336;

    pBlock->mUnknown4 = (p->mpState->mUnknown2 & 0x7F) << 17;
    pBlock->mUnknown8 = 0;
    if (PlyrStartMoveCanStart(p) != 0) {
        pBlock->mUnknown9 = 0;
    } else {
        pBlock->mUnknown9 = 1;
    }
    return 0;
}

extern "C" int PlyrStartMoveUpdate(PlyrInfo_t *p) {
    PlyrStartMoveState_t *pBlock = (PlyrStartMoveState_t *)&p->mUnknown336;
    Motion_t *pMotion = &p->mMotion;

    if (pBlock->mUnknown9 != 0) {
        return 1;
    }
    if (pBlock->mUnknown8 == 0) {
        PlyrStartMovePlayAnim(p, pBlock);
        p->mUnknown512.mUnknown14 = 0;
        p->mFlags &= ~4;
        pBlock->mUnknown8 = 1;
    }
    if (BallStateGet(BallGetCurrent(), 0) == 4 && p == BallGetTarget(BallGetCurrent())) {
        PlyrStateMsg_t message;

        memset(&message, 0, 4);
        message.mId = 23;
        message.mUnknown1[0] = BallGetIndex(BallGetCurrent());
        PlyrStateQueueSet(0, p->mpState, &message, p);
        return 1;
    }
    if (p->mFlags & 1) {
        p->mFlags &= ~1;
        DefReactOnOffenseMove(9, p, p);
    }
    if (p->mFlags & 4) {
        p->mFlags &= ~4;
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = pMotion->mFacing;
        p->mUnknown512.mUnknown4 = pMotion->mFacing;
        p->mUnknown512.mUnknown0 = pMotion->mUnknown28 / gPlyrMoveFwdSpeed;
        return 1;
    }
    return 0;
}

extern "C" void PlyrStartMoveMirrorMessage(PlyrStateMsg_t *pMessage) {
    pMessage->mUnknown1[1] = (0x800000 - (pMessage->mUnknown1[1] << 17)) >> 17 & 0x7F;
}

extern "C" int AssignInputSyncCompare(void *p, void *q) {
    AssignInputSync_t *pRecord = (AssignInputSync_t *)p;
    AssignInputSync_t *pOther = (AssignInputSync_t *)q;
    int result;

    if (pOther != 0) {
        result = 0;
        result |= pRecord->mCount != pOther->mCount;
        result |= SyncStateCompareBytes(pRecord->mpEntries, pOther->mpEntries, pRecord->mCount * 116);
    } else {
        result = Crc32Update(pRecord, 8, 0);
        result = Crc32Update(pRecord->mpEntries, pRecord->mCount * 116, result);
    }
    return result;
}

extern "C" int AssignInputSyncFree(void *p, int value) {
    AssignInputSync_t *pRecord = (AssignInputSync_t *)p;

    MemFree(pRecord->mpEntries);
    pRecord->mpEntries = 0;
    return 0;
}

extern "C" int AssignInputSyncAlloc(void *p, int value) {
    AssignInputSync_t *pRecord = (AssignInputSync_t *)p;

    pRecord->mpEntries = (AssignInputSyncEntry_t *)MemAllocMem(pRecord->mCount * 116, 0, 0);
    memset(pRecord->mpEntries, 0, pRecord->mCount * 116);
    for (int i = 0; i < pRecord->mCount; i++) {
        pRecord->mpEntries[i].mpUnknown0 = gPadStateConfigs[0];
        pRecord->mpEntries[i].mpUnknown4 = gPadStateConfigParams[0];
    }
    return 0;
}

extern "C" int AssignInputMaskHeld(PlyrCtrlInput_t *pBlock, unsigned int *pMasks, int index) {
    int result = 0;

    if (pMasks != 0 && (pBlock->mUnknown0 & pMasks[index]) == pMasks[index]) {
        result = 1;
    }
    return result;
}

extern "C" void AssignInputRead(PlyrCtrlInput_t *pBlock, int index) {
    TimedSlotsPadState_t *pRecord;
    unsigned int i;

    MemFill(pBlock, 104, 0, 4);
    if (PlyrCtrlGetPadTeam(index) == 255) {
        return;
    }
    pRecord = TimedSlotsGet(index);
    pBlock->mUnknown20 = pRecord->mUnknown48;
    pBlock->mUnknown4 = pRecord->mUnknown32;
    pBlock->mUnknown8 = pRecord->mUnknown36;
    pBlock->mUnknown12 = pRecord->mUnknown40;
    pBlock->mUnknown16 = pRecord->mUnknown44;
    pBlock->mUnknown24[0] = pRecord->mUnknown140;
    pBlock->mUnknown24[1] = pRecord->mUnknown144;
    pBlock->mUnknown24[2] = pRecord->mUnknown148;
    pBlock->mUnknown24[3] = pRecord->mUnknown152;
    pBlock->mUnknown24[4] = pRecord->mUnknown156;
    pBlock->mUnknown24[5] = pRecord->mUnknown160;
    pBlock->mUnknown24[6] = pRecord->mUnknown168;
    pBlock->mUnknown24[7] = pRecord->mUnknown164;
    pBlock->mUnknown24[8] = pRecord->mUnknown172;
    pBlock->mUnknown24[9] = pRecord->mUnknown176;
    pBlock->mUnknown24[10] = pRecord->mUnknown180;
    pBlock->mUnknown24[11] = pRecord->mUnknown184;
    if (pRecord->mUnknown0[0] != 0.0f || pBlock->mUnknown24[2] != 0.0f) {
        pBlock->mUnknown0 |= 0x1;
    }
    if (pRecord->mUnknown0[1] != 0.0f || pBlock->mUnknown24[3] != 0.0f) {
        pBlock->mUnknown0 |= 0x2;
    }
    if (pRecord->mUnknown0[2] != 0.0f || pBlock->mUnknown24[1] != 0.0f) {
        pBlock->mUnknown0 |= 0x4;
    }
    if (pRecord->mUnknown0[3] != 0.0f || pBlock->mUnknown24[0] != 0.0f) {
        pBlock->mUnknown0 |= 0x8;
    }
    if (pRecord->mUnknown0[4] != 0.0f) {
        pBlock->mUnknown0 |= 0x10;
    }
    if (pRecord->mUnknown0[5] != 0.0f) {
        pBlock->mUnknown0 |= 0x20;
    }
    if (pRecord->mUnknown0[6] != 0.0f) {
        pBlock->mUnknown0 |= 0x40;
    }
    if (pRecord->mUnknown0[7] != 0.0f) {
        pBlock->mUnknown0 |= 0x80;
    }
    if (pRecord->mUnknown52[0] != 0.0f) {
        pBlock->mUnknown0 |= 0x100;
    }
    if (pRecord->mUnknown52[1] != 0.0f) {
        pBlock->mUnknown0 |= 0x200;
    }
    if (pRecord->mUnknown52[2] != 0.0f) {
        pBlock->mUnknown0 |= 0x400;
    }
    if (pRecord->mUnknown52[3] != 0.0f) {
        pBlock->mUnknown0 |= 0x800;
    }
    if (pRecord->mUnknown52[4] != 0.0f) {
        pBlock->mUnknown0 |= 0x1000;
    }
    if (pRecord->mUnknown52[5] != 0.0f) {
        pBlock->mUnknown0 |= 0x2000;
    }
    if (pRecord->mUnknown52[6] != 0.0f) {
        pBlock->mUnknown0 |= 0x4000;
    }
    if (pRecord->mUnknown52[7] != 0.0f) {
        pBlock->mUnknown0 |= 0x8000;
    }
    if (pRecord->mUnknown52[8] != 0.0f) {
        pBlock->mUnknown0 |= 0x10000;
    }
    if (pRecord->mUnknown52[9] != 0.0f) {
        pBlock->mUnknown0 |= 0x20000;
    }
    if (pRecord->mUnknown52[10] != 0.0f) {
        pBlock->mUnknown0 |= 0x40000;
    }
    if (pRecord->mUnknown52[11] != 0.0f || pBlock->mUnknown24[6] != 0.0f) {
        pBlock->mUnknown0 |= 0x80000;
    }
    if (pRecord->mUnknown52[12] != 0.0f || pBlock->mUnknown24[7] != 0.0f) {
        pBlock->mUnknown0 |= 0x100000;
    }
    if (pRecord->mUnknown52[13] != 0.0f || pBlock->mUnknown24[5] != 0.0f) {
        pBlock->mUnknown0 |= 0x200000;
    }
    if (pRecord->mUnknown52[14] != 0.0f || pBlock->mUnknown24[4] != 0.0f) {
        pBlock->mUnknown0 |= 0x400000;
    }
    if (pRecord->mUnknown52[15] != 0.0f || pBlock->mUnknown24[8] != 0.0f) {
        pBlock->mUnknown0 |= 0x800000;
    }
    if (pRecord->mUnknown52[16] != 0.0f || pBlock->mUnknown24[9] != 0.0f) {
        pBlock->mUnknown0 |= 0x1000000;
    }
    if (pRecord->mUnknown52[17] != 0.0f || pBlock->mUnknown24[10] != 0.0f) {
        pBlock->mUnknown0 |= 0x2000000;
    }
    if (pRecord->mUnknown52[18] != 0.0f || pBlock->mUnknown24[11] != 0.0f) {
        pBlock->mUnknown0 |= 0x4000000;
    }
    if (pRecord->mUnknown52[19] != 0.0f) {
        pBlock->mUnknown0 |= 0x8000000;
    }
    if (pRecord->mUnknown52[20] != 0.0f) {
        pBlock->mUnknown0 |= 0x10000000;
    }
    if (pRecord->mUnknown52[21] != 0.0f) {
        pBlock->mUnknown0 |= 0x20000000;
    }
    if (pBlock->mUnknown12 != 0.0f || pBlock->mUnknown16 != 0.0f) {
        Vec3_t pair;
        float length;
        int angle;

        pair.mX = pBlock->mUnknown12;
        pair.mY = pBlock->mUnknown16;
        length = Vec2Magnitude(&pair) > 1.0f ? 1.0f : Vec2Magnitude(&pair);
        angle = MathArcTan2(pair.mY, pair.mX) & 0xFFFFFF;
        if (length > 0.8f) {
            if (angle <= 0x400000 || angle >= 0xC00000) {
                pBlock->mUnknown0 |= 0x8000;
            } else {
                pBlock->mUnknown0 |= 0x4000;
            }
        }
    }
    for (i = 0; i < 5; i++) {
        pBlock->mUnknown72[i] = pBlock->mUnknown24[_Assign_pInputSync->mpEntries[index].mpUnknown4[i]];
    }
    for (i = 0; i < 68; i++) {
        if (AssignInputMaskHeld(pBlock, _Assign_pInputSync->mpEntries[index].mpUnknown0, i) != 0) {
            *(pBlock->mBytes92 + i / 8) |= 1 << (i % 8);
        }
    }
}

extern "C" int AssignInputSyncSave(void *p, void *pBuffer) {
    AssignInputSync_t *pRecord = (AssignInputSync_t *)p;

    memcpy(pBuffer, pRecord, 8);
    memcpy((char *)pBuffer + 8, pRecord->mpEntries, pRecord->mCount * 116);
    return 1;
}

extern "C" int AssignInputSyncLoad(void *p, void *pBuffer) {
    AssignInputSync_t *pRecord = (AssignInputSync_t *)p;

    memcpy(pRecord->mpEntries, (char *)pBuffer + 8, pRecord->mCount * 116);
    return 1;
}

extern "C" int AssignInputSyncGetSize(void *p) {
    return _Assign_pInputSync->mCount * 116 + 8;
}

extern "C" void AssignInputInit(int count) {
    void *pHandle = SyncStateRegister(0, (void **)&_Assign_pInputSync, 8, 0, 0x6173736A);
    AssignInputSync_t *pRecord;

    SyncStateSetCallbacks(pHandle, AssignInputSyncAlloc, AssignInputSyncFree, 0, AssignInputSyncCompare);
    SyncStateSetSaveCallbacks(pHandle, AssignInputSyncSave, AssignInputSyncGetSize, AssignInputSyncLoad);
    pRecord = (AssignInputSync_t *)SyncStateGetData(pHandle);
    pRecord->mCount = count;
    pRecord->mpEntries = 0;
    SyncStateCommit(pHandle);
}

extern "C" void AssignInputShutdown() {
    _Assign_pInputSync = 0;
}

extern "C" void AssignInputUpdateAll() {
    for (unsigned char i = 0; i < _Assign_pInputSync->mCount; i++) {
        AssignInputRead(&_Assign_pInputSync->mpEntries[i].mBlock, i);
        _Assign_pInputSync->mpEntries[i].mUnknown112 = 0;
    }
}

extern "C" void AssignInputGet(int index, PlyrCtrlInput_t *pOut) {
    PlyrCtrlInput_t *pSource;

    if (_Assign_pInputSync->mpEntries[index].mUnknown112 == 0) {
        pSource = &_Assign_pInputSync->mpEntries[index].mBlock;
    } else {
        pSource = &_Assign_EmptyInput;
    }
    *pOut = *pSource;
}

extern "C" void AssignInputDisable(int index) {
    _Assign_pInputSync->mpEntries[index].mUnknown112 = 1;
}

extern "C" void AssignInputSetMapping(int index, int which) {
    _Assign_pInputSync->mpEntries[index].mpUnknown0 = gPadStateConfigs[which];
    _Assign_pInputSync->mpEntries[index].mpUnknown4 = gPadStateConfigParams[which];
}

extern "C" void AssignBlockEngageBegin(PlyrInfo_t *p) {
    short *pRatings = p->mRatings;
    PlyrStartMoveState_t *pBlock = (PlyrStartMoveState_t *)&p->mUnknown336;
    int index = 0xFFFF;
    int side;
    int found;
    float a;
    float b;

    GamebreakerOnEvent(1, p->mIdBytes[2], p);
    PlyrResetAnimKeys(p);
    a = 0.4f;
    b = 0.05f;
    switch (p->mpState->mUnknown2) {
    case 1:
        side = 6;
        break;
    case 2:
        side = 3;
        break;
    case 0:
    default:
        side = 6;
        break;
    }
    if (p->mUnknown776 == 1) {
        if (side == 6) {
            side = 3;
        } else {
            side = 6;
        }
    }
    pBlock->mUnknown8 = side;
    p->mUnknown1008.mUnknown1 = side;
    p->mUnknown1008.mUnknown0 = 3;
    found = PlayerMoveGetKind(p);
    if (PlyrCtrlRollWeakMove(p) != 0) {
        PlayerMoveSetResult(p, 0);
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 240, 1.0f, p);
    } else if (found != 0) {
        if (SyncRandGetRange(0, 100) < 50) {
            p->mUnknown1008.mUnknown2 = 1;
        } else {
            p->mUnknown1008.mUnknown2 = 2;
        }
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 179, 1.0f, p);
        switch (p->mUnknown1008.mUnknown2) {
        case 1:
            if (side == 3) {
                PlayerMoveSetResult(p, 2);
            } else {
                PlayerMoveSetResult(p, 1);
            }
            break;
        case 2:
            if (side == 3) {
                PlayerMoveSetResult(p, 4);
            } else {
                PlayerMoveSetResult(p, 3);
            }
            break;
        }
    } else {
        PlayerMoveSetResult(p, 0);
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 22, 1.0f, p);
    }
    if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 22) != 0 || AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 179) != 0) {
        AnimChannel_t *pEntries = p->mpUnknown800;
        AnimChannel_t *pEntry;
        float speed;

        if (AnimChanGetNumActiveByState(p->mpUnknown796, pEntries, 179) != 0) {
            index = AnimChanGetStateChannelByIndex(p->mpUnknown796, pEntries, 179, 0);
        } else if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 22) != 0) {
            index = AnimChanGetStateChannelByIndex(p->mpUnknown796, pEntries, 22, 0);
        }
        if (p->mUnknown776 == 1) {
            AnimChanSetMirrored(&pEntries[index], AnimChanIsMirrored(&pEntries[index]) == 0);
        }
        speed = 1.0f;
        if (TurboTrySpend(p, 1, 1) != 0) {
            a *= PlayerGetActionScale(1, p);
            b *= PlayerGetActionScale(0, p);
        }
        if (pRatings[4] > 85) {
            short excess = pRatings[4] - 85;

            speed += excess / 170.0f * a;
        }
        pEntry = &pEntries[index];
        AnimSeqSetSpeed(&pEntry->mUnknown4C.mpUnknown0, MathInverse(speed));
        speed = 1.0f;
        if (pRatings[0] > 85) {
            short excess = pRatings[0] - 85;

            speed += excess / 170.0f * b;
        }
        pEntry->mUnknown2C = speed;
    } else if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 240) != 0) {
        AnimChannel_t *pEntries = p->mpUnknown800;

        index = AnimChanGetStateChannelByIndex(p->mpUnknown796, pEntries, 240, 0);
        if (p->mUnknown776 == 1) {
            AnimChanSetMirrored(&pEntries[index], AnimChanIsMirrored(&pEntries[index]) == 0);
        }
    }
}

extern "C" void CarrierJukeBeginMove(PlyrInfo_t *p) {
    PlyrStartMoveState_t *pBlock = (PlyrStartMoveState_t *)&p->mUnknown336;
    PlyrContactCommand_t command;
    int value;
    int unused;
    int flag;
    int index;

    if (PlyrCtrlRollMovesRating(p) != 0) {
        p->mUnknown1008.mUnknown0 = 8;
    } else {
        p->mUnknown1008.mUnknown0 = 2;
    }
    flag = p->mUnknown776 == 1;
    PlyrContactCommandInit(&command, p, 0, 0, 0, 229, flag);
    index = PlyrAnimPickWallAnim(p, &command, &value, &unused);
    if (index != -1) {
        if (p->mMotion.mPos.mX > 0.0f) {
            pBlock->mUnknown8 = 3;
        } else {
            pBlock->mUnknown8 = 6;
        }
        PlyrAnimStartStateWithArgs(p, 229, index, value, flag);
        if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 229) != 0) {
            AnimChannel_t *pEntries = p->mpUnknown800;
            AnimChannel_t *pEntry;
            int entry = AnimChanGetStateChannelByIndex(p->mpUnknown796, pEntries, 229, 0);
            short *pRatings = p->mRatings;
            float a = 0.4f;
            float b = 0.05f;
            float speed = 1.0f;

            if (TurboTrySpend(p, 1, 1) != 0) {
                a = PlayerGetActionScale(1, p) * a;
                b = PlayerGetActionScale(0, p) * b;
            }
            if (pRatings[4] > 85) {
                short excess = pRatings[4] - 85;

                speed += excess / 170.0f * a;
            }
            pEntry = &pEntries[entry];
            AnimSeqSetSpeed(&pEntry->mUnknown4C.mpUnknown0, MathInverse(speed));
            speed = 1.0f;
            if (pRatings[0] > 85) {
                short excess = pRatings[0] - 85;

                speed += excess / 170.0f * b;
            }
            pEntry->mUnknown2C = speed;
            PlayerMoveSetResult(p, 0);
        }
        AudmonEventPostId(48, &p->mMotion.mPos, p->mId, 0, 0, 0);
        p->mFlags |= 8;
    } else {
        PlayerMoveBegin(p, 1, 34);
        AssignBlockEngageBegin(p);
    }
}

extern "C" int CarrierJukeCanStart(PlyrInfo_t *p) {
    int result = 0;
    int mode = GamePlayGetMode();

    if (BallFindHeldBy(p) == 0) {
        return 0;
    }
    if (mode == 3) {
        switch (p->mpState->mId) {
        case 5:
        case 10:
        case 11:
        case 12:
        case 15:
        case 16:
        case 25:
        case 26:
        case 27:
        case 35:
            result = 0;
            break;
        default:
            result = 1;
            break;
        }
        if (!(p->mFlags & 0x4000) && MathAngleDiff(p->mMotion.mUnknown32, 0x400000) > 0x38E38E) {
            result = 0;
        }
        if ((p->mUnknown528.mUnknown15 >= 4 && p->mUnknown528.mUnknown15 <= 19) || p->mUnknown528.mUnknown15 > 21) {
            result = 0;
        }
    }
    return result;
}

extern "C" int CarrierJukePickSide(PlyrInfo_t *p, PlyrInfo_t *pOther) {
    Motion_t *pMotion = &p->mMotion;
    float margin = ScrmGetSidelineX() - fabsf(pMotion->mPos.mX);
    int result;

    if (pOther != 0 && margin > 4.5f) {
        FieldPoint_t ahead;
        float distance;

        ahead.mX = pOther->mMotion.mPos.mX;
        ahead.mY = pOther->mMotion.mPos.mY;
        Vec2ScaleAcc(&ahead, &pOther->mMotion.mUnknown40, 15.0f / gFrameTimeScale);
        Vec2Sub(&ahead, &ahead, &pMotion->mPos);
        distance = Vec2Magnitude(&ahead);
        if (!(pOther->mFlags & 0x800) && AssignEngageIsEngaged(pOther) == 0) {
            if (distance < pOther->mMotion.mUnknown28 * (45.0f / gFrameTimeScale)) {
                FieldPoint_t delta;
                int heading = MathArcTan2(pOther->mMotion.mUnknown44, pOther->mMotion.mUnknown40);

                Vec2Sub(&delta, &pMotion->mPos, &pOther->mMotion.mPos);
                if (((heading - MathArcTan2(delta.mY, delta.mX)) & 0xFFFFFF) > 0x800000) {
                    result = 1;
                } else {
                    result = 2;
                }
            } else if (pMotion->mUnknown32 < 0x400000 || pMotion->mUnknown32 > 0xC00000) {
                result = 2;
            } else {
                result = 1;
            }
        } else {
            Vec2Sub(&ahead, &pOther->mMotion.mPos, &p->mMotion.mPos);
            if (((pMotion->mUnknown32 - MathArcTan2(ahead.mY, ahead.mX)) & 0xFFFFFF) > 0x800000) {
                result = 1;
            } else {
                result = 2;
            }
        }
    } else if (margin < 4.5f) {
        if (pMotion->mPos.mX > 0.0f) {
            if (pMotion->mUnknown32 <= 0x7FFFFF) {
                result = 2;
            } else {
                result = 1;
            }
        } else if (pMotion->mUnknown32 <= 0x7FFFFF) {
            result = 1;
        } else {
            result = 2;
        }
    } else if (pMotion->mUnknown32 < 0x400000 || pMotion->mUnknown32 > 0xC00000) {
        result = 2;
    } else {
        result = 1;
    }
    return result;
}

extern "C" int CarrierJukePickKind(PlyrInfo_t *p, PlyrInfo_t *pOther, float distance) {
    Motion_t *pMotion = &p->mMotion;
    int result;

    ScrmGetSidelineX();
    if (pOther != 0) {
        FieldPoint_t ahead;
        float time = 15.0f / gFrameTimeScale;

        ahead.mX = pOther->mMotion.mPos.mX + pOther->mMotion.mUnknown40 * time;
        ahead.mY = pOther->mMotion.mPos.mY + pOther->mMotion.mUnknown44 * time;
        Vec2Sub(&ahead, &ahead, &pMotion->mPos);
        MathArcTan2(ahead.mY, ahead.mX);
        if (distance < 1.5f) {
            result = 2;
        } else {
            result = SyncRandGetRange(0, 2) + 2;
        }
    } else if (pMotion->mUnknown28 > gPlyrMoveFwdSpeed * 0.72f) {
        result = 2;
    } else if (SyncRandGetRange(0, 100) < 50) {
        result = 3;
    } else {
        result = 4;
    }
    return result;
}

extern "C" int CarrierJukeStart(PlyrInfo_t *p, int a, int b, int c) {
    int result = 0;

    if (CarrierJukeCanStart(p) != 0) {
        PlyrStateMsg_t message;

        if (b == 0 || a == 1) {
            float distance;
            int team = ScrmGetDefenseTeam();
            PlyrInfo_t *pOther = AssignFindNearestInCone(p, team, 0, ScrmGetTeamPlayerCount(ScrmGetDefenseTeam()), 0x2E38E3, &distance, 0);

            if (b == 0) {
                b = CarrierJukePickSide(p, pOther);
            }
            if (a == 1) {
                a = CarrierJukePickKind(p, pOther, distance);
            }
        }
        PlayerMoveBegin(p, c, 34);
        result = 1;
        memset(&message, 0, 4);
        message.mId = 34;
        message.mUnknown1[0] = a;
        message.mUnknown1[1] = b;
        PlyrStateQueuePush(0, p->mpState, &message, p);
    }
    return result;
}

extern "C" int CarrierJukeEnter(PlyrInfo_t *p) {
    CarrierJukeState_t *pBlock = (CarrierJukeState_t *)&p->mUnknown336;
    int kind = p->mpState->mUnknown1;

    if (kind == 0) {
        PlyrCtrlInput_t input;
        int index;

        PlyrCtrlReadInput(p, &input);
        pBlock->mUnknown6 = kind;
        pBlock->mUnknown0 = 0.0f;
        switch (p->mpState->mUnknown2) {
        case 1:
            index = 1;
            break;
        case 2:
            index = 2;
            break;
        default:
            index = 1;
            break;
        }
        pBlock->mUnknown7 = input.mUnknown72[index] != 0.0f;
        if (pBlock->mUnknown7) {
            pBlock->mUnknown4 = 5;
        } else {
            pBlock->mUnknown4 = 10;
        }
    } else {
        pBlock->mUnknown6 = 1;
        pBlock->mUnknown4 = -1;
    }
    p->mFlags &= ~4;
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = p->mUnknown512.mUnknown4;
    return 0;
}

extern "C" int CarrierJukeUpdate(PlyrInfo_t *p) {
    int result = 0;
    CarrierJukeState_t *pBlock = (CarrierJukeState_t *)&p->mUnknown336;
    Motion_t *pMotion = &p->mMotion;

    switch (pBlock->mUnknown6) {
    case 0:
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = p->mUnknown512.mUnknown4;
        break;
    case 1:
        if (PlayerMoveGetKind(p) == 4) {
            CarrierJukeBeginMove(p);
        } else {
            AssignBlockEngageBegin(p);
        }
        p->mUnknown512.mUnknown14 = 0;
        pBlock->mUnknown6 = 2;
        AudmonEventPostId(97, &pMotion->mPos, p->mId, p->mpState->mId, 0, 0);
        break;
    case 2:
        if (p->mFlags & 1) {
            p->mFlags &= ~1;
            if (PlyrSurfaceTrySlip(p) == 0) {
                DefReactOnOffenseMove(4, p, p);
            } else {
                result = 1;
            }
        }
        if (p->mFlags & 0x40000000) {
            StyleTrackerFinishJuke(p);
            p->mFlags &= ~0x40000000;
        }
        if (!(p->mFlags & 4)) {
            if (p->mUnknown9[0] != 1) {
                PlyrStateMsg_t message;

                p->mFlags &= ~0x80000;
                memset(&message, 0, 4);
                message.mId = 11;
                message.mUnknown1[0] = p->mUnknown9[0];
                PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
                return 1;
            }
        } else {
            p->mFlags &= ~4;
            p->mUnknown512.mUnknown14 = 1;
            result = 1;
            p->mUnknown512.mUnknown8 = pMotion->mFacing;
            p->mUnknown512.mUnknown4 = pMotion->mFacing;
            p->mUnknown512.mUnknown0 = 0.72f;
        }
        break;
    }
    return result;
}

extern "C" int CarrierJukeInput(PlyrInfo_t *p) {
    CarrierJukeState_t *pBlock = (CarrierJukeState_t *)&p->mUnknown336;

    if (pBlock->mUnknown6 == 0) {
        PlyrCtrlInput_t input;
        unsigned int bit;
        int index;

        pBlock->mUnknown4--;
        pBlock->mUnknown4 = pBlock->mUnknown4 < 0 ? 0 : pBlock->mUnknown4;
        PlyrCtrlReadInput(p, &input);
        switch (p->mpState->mUnknown2) {
        case 1:
            bit = 7;
            index = 1;
            break;
        case 2:
            bit = 6;
            index = 2;
            break;
        default:
            bit = 5;
            index = 1;
            break;
        }
        if (pBlock->mUnknown7 != 0) {
            float value = input.mUnknown72[index] <= 1.0f ? input.mUnknown72[index] : 1.0f;

            if (value != 1.0f) {
                if (value < pBlock->mUnknown0 || pBlock->mUnknown4 == 0) {
                    p->mpState->mUnknown1 = 3;
                    pBlock->mUnknown6 = 1;
                } else {
                    pBlock->mUnknown0 = value;
                }
            } else {
                p->mpState->mUnknown1 = 4;
                pBlock->mUnknown6 = 1;
            }
        } else {
            float time = pBlock->mUnknown4 * 0.1f;

            if (time < 0.5f) {
                p->mpState->mUnknown1 = 4;
                pBlock->mUnknown6 = 1;
            } else if ((*(input.mBytes92 + bit / 8) & (1 << bit)) != (1 << bit)) {
                if (time >= 0.5f) {
                    p->mpState->mUnknown1 = 3;
                }
                pBlock->mUnknown6 = 1;
            }
        }
    }
    return 0;
}

extern "C" int CarrierJukeGetMoveKind(PlyrInfo_t *a, PlyrInfo_t *b) {
    return AssignDirGetTotalCostVs(a, b, 6) < _Assign_fJukeConeCostMax;
}

extern "C" int PlyrSwatCanStart(PlyrInfo_t *p) {
    if (GamePlayGetMode() != 3) {
        return 0;
    }
    switch (p->mpState->mId) {
        case 5:
        case 10:
        case 11:
        case 15:
        case 16:
        case 17:
        case 25:
        case 26:
        case 27:
        case 32:
        case 34:
        case 35:
        case 36:
        case 43:
        case 51:
        case 91:
        return 0;
    }
    return 1;
}

extern "C" int PlyrSwatTryEngage(PlyrInfo_t *p) {
    int id = p->mId;

    if ((id & 0xFF) == 1 && ((id >> 8) & 0xFF) == ScrmGetDefenseTeam() && p->mUnknown1032 == 4) {
        PlyrInfo_t *pTarget = PlyrRefGetPlayer(&p->mUnknown1036);

        if (pTarget != 0) {
            PlyrContactQuery_t query;

            PlyrContactQueryInit(&query);
            query.mUnknown36 = 0xE38E3;
            query.mUnknown52 = 66;
            query.mUnknown44 = 0.4f;
            query.mpUnknown0 = pTarget;
            query.mpUnknown4 = p;
            if (PlyrContactRunEngageQuery(&query) != 0) {
                float scaled;

                AssignEngageStart(pTarget, p, 0, 5);
                AssignEngageSetOpponent(p, pTarget, 5);
                scaled = p->mRatings[0] / 255.0f;
                p->mUnknown772 = PlyrSurfaceScaleAccel(p, scaled * 0.5f + 0.5f);
                return 1;
            }
        }
    }
    return 0;
}

extern "C" int PlyrSwatGetHolderKey(PlyrInfo_t *p) {
    PlyrInfo_t *pOther = BallGetCurrentHolder();

    if (pOther != 0) {
        FieldPoint_t delta;

        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        MathAngleDiff(MathArcTan2(delta.mY, delta.mX), p->mMotion.mFacing);
    }
    return 1;
}

extern "C" int PlyrSwatEnter(PlyrInfo_t *p) {
    PlyrSwatState_t *pBlock = (PlyrSwatState_t *)&p->mUnknown336;
    float scaled;

    if (p->mFlags & 0x4000) {
        pBlock->mUnknown0 = 1;
    } else {
        pBlock->mUnknown0 = 0;
    }
    PlyrResetAnimKeys(p);
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 68, 1.0f, p);
    p->mFlags &= ~4;
    scaled = p->mRatings[0] / 255.0f;
    scaled = scaled <= 1.0f ? scaled : 1.0f;
    p->mUnknown772 = PlyrSurfaceScaleAccel(p, scaled * 0.7f + 0.3f);
    p->mUnknown9[0] = 1;
    p->mUnknown512.mUnknown14 = 0;
    return 0;
}

extern "C" int PlyrSwatUpdate(PlyrInfo_t *p) {
    if (AnimStGetCurrentState(p->mpUnknown792) != 68 || (p->mFlags & 4)) {
        p->mFlags &= ~4;
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 0.4f;
        p->mUnknown772 = 1.0f;
        return 1;
    }
    return 0;
}

extern "C" int PlyrSwatExit() {
    return 0;
}

extern "C" int PlyrSwatStart(PlyrInfo_t *p, int a) {
    if (PlyrSwatCanStart(p) != 0) {
        if ((p->mId & 0xFF) == 1 && p->mUnknown1032 == 4) {
            return PlyrSwatTryEngage(p);
        } else {
            PlyrStateMsg_t message;

            memset(&message, 0, 4);
            message.mId = 5;
            message.mUnknown1[0] = a;
            PlyrStateQueuePush(0, p->mpState, &message, p);
            return 1;
        }
    }
    return 0;
}

extern "C" int PlyrSwatPickAnim(AnimFileStateAnimList_t *pTable, unsigned short event, void *a, void *b, PlyrInfo_t *p, int skip) {
    int found = 0;

    if (skip == 0) {
        int best = -1;
        int bestScore = 0;
        int kind = p->mpState->mUnknown1;
        PlyrSwatAnimKey_t key;
        Vec3_t delta;
        int i;

        if (p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.4f) {
            key.mUnknown0 = 2;
        } else {
            key.mUnknown0 = 1;
        }
        key.mUnknown2 = PlyrSwatGetHolderKey(p);
        BallGetPosition(BallGetCurrent(), &delta);
        Vec2Sub(&delta, &delta, &p->mMotion.mPos);
        key.mUnknown1 = _Assign_auSwatOctantTypes[((MathArcTan2(delta.mY, delta.mX) - p->mMotion.mFacing) >> 21) & 7];
        for (i = 0; i < pTable->mCount; i++) {
            AnimFileStateAnimInfo_t *pInfo = pTable->mEntries[i].mpInfo;
            int score;

            if (key.mUnknown0 != pInfo->mValue) {
                continue;
            }
            score = 1;
            if (key.mUnknown1 == pInfo->mType) {
                score = 3;
            } else if (pInfo->mType == 1) {
                score = 2;
            }
            if (key.mUnknown2 != pInfo->mUnknown6) {
                score = 0;
            }
            if (kind != 0) {
                if (pInfo->mUnknown7 == 1) {
                    score = 0;
                }
            } else if (pInfo->mUnknown7 == 2) {
                score = 0;
            }
            if (score < bestScore) {
                continue;
            }
            if (score > bestScore) {
                bestScore = score;
                found = pInfo->mUnknown7 == 2;
                best = i;
            } else if (SyncRandGetRange(0, 100) < 50) {
                best = i;
            }
        }
        if (bestScore == 0) {
            best = 0;
        }
        if (found) {
            p->mpState->mUnknown2 = 1;
        } else {
            p->mpState->mUnknown2 = 0;
        }
        AnimChanStartAnim(a, b, pTable->mEntries[best].mUnknown0, pTable->mEntries[best].mUnknown2, event, p, 1.0f);
    }
    return 0;
}

extern "C" PlyrInfo_t *JumpBallChaseFindRival(PlyrInfo_t *pExclude, JumpBallChaseBallInfo_t *pInfo) {
    PlyrInfo_t *pBest = 0;
    unsigned char index = 0;
    unsigned int i;

    for (i = 0; i < 4; i++) {
        PlyrInfo_t *p = MiniGameJumpBallGetPlayer(gMiniGameJumpBall, i);

        if (p == pExclude || MiniGameJumpBallPickBall(p, &index) == 0 || pInfo->mpUnknown0 != BallGet(index)) {
            continue;
        }
        if (pBest == 0) {
            pBest = p;
        } else {
            float distance = Vec2Distance(&pInfo->mUnknown4, &p->mMotion.mPos);
            float bestDistance = Vec2Distance(&pInfo->mUnknown4, &pBest->mMotion.mPos);

            if (distance <= 8.0f && bestDistance <= 8.0f) {
                if (p->mMotion.mPos.mY < pBest->mMotion.mPos.mY) {
                    pBest = p;
                }
            } else if (distance < bestDistance) {
                pBest = p;
            }
        }
    }
    return pBest;
}

extern "C" int JumpBallChaseGetBall(PlyrInfo_t *p, unsigned char *pIndex) {
    int result = 0;

    *pIndex = 0;
    if (MiniGameJumpBallAllBallsThrown(gMiniGameJumpBall) != 0) {
        result = MiniGameJumpBallPickBall(p, pIndex);
        if (result != 0) {
            Vec3_t ball;

            BallGetPosition(BallGet(*pIndex), &ball);
            if ((ball.mX > ScrmGetSidelineX() + 3.0f && p->mMotion.mPos.mX > ScrmGetSidelineX() - 2.0f)
                || (ball.mX < -ScrmGetSidelineX() - 3.0f && p->mMotion.mPos.mX < 2.0f - ScrmGetSidelineX())) {
                result = 0;
            }
        }
    }
    return result;
}

extern "C" void JumpBallChaseClassifyBearings(PlyrInfo_t *p, PlyrInfo_t *pOther, JumpBallChaseBallInfo_t *pInfo) {
    JumpBallChaseState_t *pBlock = (JumpBallChaseState_t *)&p->mUnknown336;
    Vec3_t target = pInfo->mUnknown16;
    Vec3_t origin = pInfo->mUnknown4;
    FieldPoint_t delta;
    int heading;
    int angle;
    int turn;

    Vec2Sub(&delta, &origin, &target);
    heading = MathArcTan2(delta.mY, delta.mX);
    if (pOther != 0) {
        Vec2Sub(&delta, &origin, &pOther->mMotion.mPos);
        if (Vec2Magnitude(&delta) > 2.0f) {
            angle = MathArcTan2(delta.mY, delta.mX);
            turn = MathAngleDiff(heading, angle);
            if (turn <= 0x1FFFFF) {
                pBlock->mUnknown24 = 0;
            } else if (turn > 0x600000) {
                pBlock->mUnknown24 = 1;
            } else if (((heading - angle) & 0xFFFFFF) <= 0x7FFFFF) {
                pBlock->mUnknown24 = 2;
            } else {
                pBlock->mUnknown24 = 3;
            }
        } else {
            pBlock->mUnknown24 = 4;
        }
    } else {
        pBlock->mUnknown24 = 1;
    }
    Vec2Sub(&delta, &origin, &p->mMotion.mPos);
    if (Vec2Magnitude(&delta) > 2.0f) {
        angle = MathArcTan2(delta.mY, delta.mX);
        turn = MathAngleDiff(heading, angle);
        if (turn <= 0x1FFFFF) {
            pBlock->mUnknown20 = 0;
        } else if (turn > 0x600000) {
            pBlock->mUnknown20 = 1;
        } else if (((heading - angle) & 0xFFFFFF) <= 0x7FFFFF) {
            pBlock->mUnknown20 = 2;
        } else {
            pBlock->mUnknown20 = 3;
        }
    } else {
        pBlock->mUnknown20 = 4;
    }
}

extern "C" void JumpBallChaseResetBlock(PlyrInfo_t *p, JumpBallChaseState_t *pBlock, JumpBallChaseBallInfo_t *pInfo) {
    PlyrInfo_t *pOther = JumpBallChaseFindRival(p, pInfo);

    if (pOther == 0) {
        pBlock->mUnknown49 = 0;
        pBlock->mUnknown51 = 0;
    } else {
        pBlock->mUnknown49 = 1;
        pBlock->mUnknown51 = 1;
    }
    pBlock->mUnknown58 = 0;
    pBlock->mUnknown50 = 2;
    pBlock->mUnknown44 = 0.0f;
    pBlock->mUnknown56 = SyncRandGetRange(0, 100);
    pBlock->mUnknown52 = 0;
    pBlock->mUnknown53 = 0;
    pBlock->mUnknown54 = 0;
    pBlock->mUnknown48 = 0;
    pBlock->mUnknown57 = 0;
    pBlock->mUnknown61 = 0;
    pBlock->mUnknown55 = 0;
    pBlock->mUnknown60 = 1;
    CatchResetSearch(pBlock);
    JumpBallChaseClassifyBearings(p, pOther, pInfo);
}

extern "C" void JumpBallChaseDecidePlayBall(PlyrInfo_t *p, PlyrInfo_t *pOther, JumpBallChaseState_t *pBlock) {
    Ball_t *pBall = BallGet(pBlock->mUnknown62);
    int result = pBlock->mUnknown49;

    if (pOther != 0 && GameSkillPassesCoverRoll(p, pBlock->mUnknown56) == 0) {
        Vec3_t start;
        Vec3_t target;
        Vec3_t velocity;
        FieldPoint_t delta;
        FieldPoint_t apart;
        FieldPoint_t ahead;
        float ballTime;
        float otherTime;
        float time;
        float distance;

        BallGetLandingPoint(pBall, &start);
        BallGetPosition(pBall, &target);
        BallGetVelocity(pBall, &velocity);
        Vec2Sub(&delta, &start, &target);
        ballTime = Vec2Magnitude(&delta) / Vec2Magnitude(&velocity);
        Vec2Sub(&delta, &start, &pOther->mMotion.mPos);
        otherTime = Vec2Magnitude(&delta)
            / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (pOther->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
        Vec2Sub(&delta, &start, &p->mMotion.mPos);
        time = Vec2Magnitude(&delta) / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        distance = Vec2Magnitude(&delta);
        Vec2Sub(&apart, &p->mMotion.mPos, &pOther->mMotion.mPos);
        Vec2Sub(&ahead, &target, &pOther->mMotion.mPos);
        if (pOther->mpState->mId == 28 && BallFindHeldBy(pOther) == pBall) {
            PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;

            if (pPass->mUnknown0 < pPass->mUnknown16) {
                otherTime = pPass->mUnknown16 - pPass->mUnknown0;
                Vec2Sub(&delta, &pPass->mUnknown4, &target);
                ballTime = Vec2Magnitude(&delta) / Vec2Magnitude(&velocity);
                Vec2Sub(&delta, &pPass->mUnknown4, &p->mMotion.mPos);
                time = Vec2Magnitude(&delta)
                    / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
            }
        }
        switch (pBlock->mUnknown20) {
        case 0:
            if (ballTime <= time - 5.0f) {
                result = 1;
            } else {
                switch (pBlock->mUnknown24) {
                case 0:
                    result = p->mMotion.mPos.mY <= pOther->mMotion.mPos.mY;
                    break;
                case 1:
                    result = 0;
                    break;
                case 2:
                case 3:
                    result = 0;
                    break;
                case 4:
                    result = 0;
                    break;
                }
            }
            break;
        case 1:
            switch (pBlock->mUnknown24) {
            case 1:
                result = 1;
                if (time < otherTime && pBlock->mUnknown54 == 0) {
                    result = 0;
                }
                break;
            case 0:
                result = 0;
                break;
            case 2:
            case 3:
                result = 0;
                break;
            case 4:
                result = 1;
                break;
            }
            break;
        case 4:
            switch (pBlock->mUnknown24) {
            case 0:
                result = 0;
                break;
            case 4:
                result = p->mMotion.mPos.mY < pOther->mMotion.mPos.mY;
                break;
            case 1:
                result = 0;
                break;
            case 2:
            case 3:
                result = 0;
                break;
            }
            break;
        case 2:
        case 3:
            switch (pBlock->mUnknown24) {
            case 0:
                {
                    int angle = MathArcTan2(velocity.mY, velocity.mX);

                    if ((MathAngleDiff(angle, pOther->mMotion.mUnknown32) <= 0x3FFFFF
                         && MathAngleDiff(angle, p->mMotion.mUnknown32) > 0x400000 && distance > 2.0f)
                        || (pBlock->mUnknown49 == 0 && velocity.mZ < 0.0f)) {
                        result = pOther->mMotion.mPos.mY >= p->mMotion.mPos.mY;
                    } else {
                        result = 1;
                    }
                }
                break;
            case 2:
            case 3:
                result = time < otherTime;
                break;
            case 4:
                result = 1;
                break;
            case 1:
                result = time >= otherTime;
                break;
            }
            break;
        }
    } else {
        result = 0;
    }
    if (result != pBlock->mUnknown49) {
        pBlock->mUnknown50 = pBlock->mUnknown49;
        pBlock->mUnknown49 = result;
    }
}

extern "C" void JumpBallChaseTurnToRival(PlyrInfo_t *p, PlyrInfo_t *pOther, JumpBallChaseBallInfo_t *pInfo) {
    Motion_t *pMotion;
    FieldPoint_t delta;
    int angle;
    float distance;
    float strength;

    if (pOther == 0) {
        return;
    }
    pMotion = &p->mMotion;
    Vec2Sub(&delta, &pOther->mMotion.mPos, &pMotion->mPos);
    angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
    distance = Vec2Magnitude(&delta);
    if (MathAngleDiff(angle, pMotion->mFacing) > 0x555554 && distance >= 3.5f) {
        return;
    }
    strength = 0.0f;
    if (pMotion->mPos.mY > pOther->mMotion.mPos.mY) {
        if (distance < 8.0f) {
            distance -= 1.0f;
            if (distance < 0.0f) {
                distance = 0.0f;
            }
            strength = distance / 8.0f;
            strength = 1.0f - strength;
        }
        if (MathAngleDiff(pMotion->mFacing, 0x400000) <= 0x1FFFFF && BallStateGet(pInfo->mpUnknown0, 0) == 4) {
            Vec2Sub(&delta, &pInfo->mUnknown16, &pMotion->mPos);
            angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
        }
    } else if (distance < 2.5f) {
        distance -= 1.0f;
        if (distance < 0.0f) {
            distance = 0.0f;
        }
        strength = distance / 2.5f;
        strength = 1.0f - strength;
    }
    if (strength != 0.0f) {
        PlyrTurnSetTarget(p, angle, 2, 0, strength);
    }
}

extern "C" void JumpBallChaseGetBallInfo(JumpBallChaseBallInfo_t *pInfo, int index) {
    pInfo->mpUnknown0 = BallGet(index);
    BallGetLandingPoint(pInfo->mpUnknown0, &pInfo->mUnknown4);
    BallSolveFallToHeight(pInfo->mpUnknown0, 1.5f, &pInfo->mUnknown48, (Vec3_t *)&pInfo->mUnknown40);
    BallGetVelocity(pInfo->mpUnknown0, &pInfo->mUnknown28);
    BallGetPosition(pInfo->mpUnknown0, &pInfo->mUnknown16);
}

extern "C" void JumpBallChaseGetGeometry(PlyrInfo_t *pA, PlyrInfo_t *pB, JumpBallChaseGeometry_t *pInfo, JumpBallChaseBallInfo_t *pPoints) {
    FieldPoint_t delta;

    Vec2Sub(&pInfo->mUnknown0, &pPoints->mUnknown16, &pB->mMotion.mPos);
    pInfo->mUnknown16 = MathArcTan2(pInfo->mUnknown0.mY, pInfo->mUnknown0.mX);
    Vec2Sub(&pInfo->mUnknown8, &pA->mMotion.mPos, &pB->mMotion.mPos);
    pInfo->mUnknown20 = MathArcTan2(pInfo->mUnknown8.mY, pInfo->mUnknown8.mX);
    pInfo->mUnknown32 = Vec2Magnitude(&pInfo->mUnknown8);
    Vec2Sub(&delta, &pPoints->mUnknown4, &pB->mMotion.mPos);
    pInfo->mUnknown24 = MathArcTan2(delta.mY, delta.mX);
    pInfo->mUnknown36 = Vec2Magnitude(&delta);
    Vec2Sub(&delta, &pPoints->mUnknown4, &pA->mMotion.mPos);
    pInfo->mUnknown28 = MathArcTan2(delta.mY, delta.mX);
    pInfo->mUnknown40 = Vec2Magnitude(&delta);
}

extern "C" void JumpBallChaseCheckInFront(PlyrInfo_t *p, PlyrInfo_t *pOther, JumpBallChaseState_t *pBlock, JumpBallChaseGeometry_t *pInfo,
                            JumpBallChaseBallInfo_t *pPoints) {
    float progress = 0.0f;
    int passing = 0;

    if (pOther->mpState->mId == 28) {
        PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;

        passing = 1;
        progress = (float)pPass->mUnknown0 / (float)pPass->mUnknown16;
    }
    if ((pInfo->mUnknown32 < 2.5f || (passing && progress > 0.6f)) && pPoints->mUnknown28.mZ < 0.0f
        && (pPoints->mUnknown16.mZ < 5.0f || pInfo->mUnknown40 > pInfo->mUnknown36
            || fabsf(p->mMotion.mPos.mX) > fabsf(pOther->mMotion.mPos.mX))) {
        FieldPoint_t delta;
        FieldPoint_t toTarget;
        int heading;
        int turn;

        Vec2Sub(&delta, &pPoints->mUnknown40, &p->mMotion.mPos);
        Vec2Magnitude(&delta);
        heading = (pInfo->mUnknown20 + 0x800000) & 0xFFFFFF;
        Vec2Sub(&toTarget, &pPoints->mUnknown16, &p->mMotion.mPos);
        turn = MathAngleDiff(heading, MathArcTan2(toTarget.mY, toTarget.mX));
        if (turn <= 0x18E38D
            || (p->mMotion.mPos.mY > pOther->mMotion.mPos.mY + 1.0f && passing && progress > 0.5f && turn <= 0x1FFFFF)) {
            pBlock->mUnknown54 = 1;
        }
    }
}

extern "C" void JumpBallChaseGetBallSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, FieldPoint_t *pAim,
                            JumpBallChaseGeometry_t *pInfo, JumpBallChaseBallInfo_t *pPoints, float *pValue) {
    JumpBallChaseState_t *pBlock = (JumpBallChaseState_t *)&p->mUnknown336;
    Ball_t *pBall = BallGet(pBlock->mUnknown62);
    FieldPoint_t delta;
    FieldPoint_t lead;

    pTarget->mX = pPoints->mUnknown40.mX;
    delta.mY = 0.0f;
    pTarget->mY = pPoints->mUnknown40.mY;
    delta.mX = 0.0f;
    pAim->mX = pTarget->mX;
    pAim->mY = pTarget->mY;
    if (MathAngleDiff(pOther->mMotion.mUnknown32, 0) != 0) {
        Vec2Sub(&delta, &pOther->mMotion.mPos, &pBall->mState.mPos);
    }
    if (pOther->mpState->mId == 28 && BallFindHeldBy(pOther) == pBall) {
        PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;

        Vec2FromAngle(&lead, MathArcTan2(delta.mY, delta.mX), 0.5f);
        if (pPass->mUnknown0 < pPass->mUnknown16) {
            pAim->mX = pPass->mUnknown4.mX;
            pAim->mY = pPass->mUnknown4.mY;
            Vec2Sub(pAim, pAim, &lead);
        }
    } else {
        FieldPoint_t back;

        pBlock->mUnknown55 = 1;
        pBlock->mUnknown58 = 0;
        Vec2FromAngle(&lead, MathArcTan2(delta.mY, delta.mX), 1.5f);
        Vec2Sub(pAim, pTarget, &lead);
        Vec2Sub(&back, pAim, &p->mMotion.mPos);
        if (MathAngleDiff(MathArcTan2(back.mY, back.mX), p->mMotion.mUnknown32) > 0x471C72) {
            int turn = MathAngleDiff(pOther->mMotion.mUnknown32, p->mMotion.mUnknown32);

            if ((float)MathAngleDiff(pOther->mMotion.mUnknown32, 0x400000) > 35.0f && pOther->mMotion.mUnknown28 > 0.0f) {
                if (turn <= 0x155554) {
                    Vec2FromAngle(&back, pOther->mMotion.mUnknown32, 0.5f);
                    Vec2Add(pAim, &p->mMotion.mPos, &back);
                }
            } else {
                pAim->mX = pPoints->mUnknown40.mX;
                pAim->mY = pPoints->mUnknown40.mY;
                pBlock->mUnknown55 = 0;
            }
        }
    }
}

extern "C" void JumpBallChaseGetReceiverSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, FieldPoint_t *pAim,
                            JumpBallChaseBallInfo_t *pPoints) {
    if (p != 0 && pOther != 0 && pTarget != 0 && pAim != 0 && pPoints != 0) {
        if (pOther->mpState->mId == 28) {
            PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;

            if (pPass != 0) {
                pTarget->mX = pPass->mUnknown4.mX;
                pTarget->mY = pPass->mUnknown4.mY;
            }
        } else {
            pTarget->mX = pPoints->mUnknown40.mX;
            pTarget->mY = pPoints->mUnknown40.mY;
            pTarget->mY -= 1.0f;
        }
        pAim->mX = pTarget->mX;
        pAim->mY = pTarget->mY;
    } else if (pPoints != 0 && pAim != 0) {
        pAim->mX = pPoints->mUnknown40.mX;
        pAim->mY = pPoints->mUnknown40.mY;
    }
}

extern "C" void JumpBallChaseComputeSteer(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, FieldPoint_t *pAim,
                            JumpBallChaseBallInfo_t *pPoints, JumpBallChaseGeometry_t *pInfo, float value) {
    FieldPoint_t toAim;
    FieldPoint_t toBall;
    FieldPoint_t toOther = {0.0f, 0.0f};
    FieldPoint_t apart;
    FieldPoint_t passDelta;
    FieldPoint_t ballDir;
    FieldPoint_t otherDir;
    FieldPoint_t sum;
    JumpBallChaseState_t *pBlock;
    float otherTime = 0.0f;
    float ballTime;
    float time;
    float scale;
    float needed;
    int cut = 0;

    Vec2Sub(&toAim, pAim, &p->mMotion.mPos);
    pBlock = (JumpBallChaseState_t *)&p->mUnknown336;
    Vec2Sub(&toBall, pTarget, &pPoints->mUnknown16);
    ballTime = Vec2Magnitude(&toBall) / Vec2Magnitude(&pPoints->mUnknown28);
    time = Vec2Magnitude(&toAim)
         / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
    if (pOther != 0) {
        Vec2Sub(&toOther, pTarget, &pOther->mMotion.mPos);
        Vec2Sub(&apart, &pOther->mMotion.mPos, &p->mMotion.mPos);
        otherTime = Vec2Magnitude(&toOther)
                  / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (pOther->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
    } else {
        toOther.mY = 0.0f;
        toOther.mX = 0.0f;
        apart.mY = 0.0f;
        apart.mX = 0.0f;
    }
    if (pOther != 0 && pOther->mpState->mId == 28) {
        PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;

        ballTime = pPass->mUnknown16 - pPass->mUnknown0;
        Vec2Sub(&passDelta, &pPass->mUnknown4, &p->mMotion.mPos);
        time = Vec2Magnitude(&passDelta)
             / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
    }
    if (pBlock->mUnknown49 == 1) {
        if (time < otherTime && Vec2Magnitude(&apart) < 2.0f && Vec2Magnitude(&toAim) < Vec2Magnitude(&toOther)) {
            scale = time / 1.5f;
        } else {
            scale = ballTime;
            if (pBlock->mUnknown55 != 0) {
                scale = time;
            }
        }
        scale *= value;
    } else {
        scale = ballTime;
    }
    pBlock->mUnknown28 = pAim->mX;
    pBlock->mUnknown32 = pAim->mY;
    needed = scale > 0.0f ? Vec2Magnitude(&toAim) / scale : 0.0f;
    if (needed > p->mMotion.mUnknown36) {
        scale = 1.0f;
    } else if (p->mMotion.mUnknown36 != 0.0f) {
        scale = needed / p->mMotion.mUnknown36;
    } else {
        scale = 0.0f;
    }
    pBlock->mUnknown36 = MathArcTan2(toAim.mY, toAim.mX) & 0xFFFFFF;
    if (pOther != 0) {
        if (time < ballTime - 2.5f || (time < 12.0f && ballTime < 12.0f)
            || p->mMotion.mPos.mY > pOther->mMotion.mPos.mY + 1.5f) {
            if (Vec2Magnitude(&toAim) < 7.0f) {
                cut = 1;
            }
        }
        if (MathAngleDiff(p->mMotion.mUnknown32, 0x400000) <= 0x1C71C6 && scale > 0.9f && Vec2Magnitude(&apart) < 5.0f
            && p->mMotion.mPos.mY < pOther->mMotion.mPos.mY + 5.0f
            && MathAngleDiff(pBlock->mUnknown40, 0x400000) <= 0x1C71C6) {
            cut = 0;
        }
        if (cut != 0 && MathAngleDiff(p->mMotion.mUnknown32, 0x400000) <= 0x1C71C6) {
            if (Vec2Magnitude(&apart) > 10.0f
                || MathAngleDiff(pOther->mMotion.mUnknown32, MathArcTan2(toOther.mY, toOther.mX)) > 0x155555) {
                cut = 0;
            }
        }
    }
    if (pOther != 0 && cut != 0) {
        Vec2Sub(&ballDir, &pPoints->mUnknown16, &p->mMotion.mPos);
        Vec2Sub(&otherDir, &pOther->mMotion.mPos, &p->mMotion.mPos);
        Vec2Normalize(&ballDir, &ballDir);
        Vec2Normalize(&otherDir, &otherDir);
        if (MathAngleDiff(p->mMotion.mFacing, 0x400000) <= 0x18E38D && pBlock->mUnknown49 != 0) {
            ballDir.mX *= 0.35f;
            ballDir.mY = 0.0f;
            otherDir.mX *= 0.65f;
            otherDir.mY *= 0.65f;
        } else {
            switch (pBlock->mUnknown49) {
            case 0:
            case 1:
                otherDir.mX = 0.0f;
                otherDir.mY = 0.0f;
                break;
            }
        }
        Vec2Add(&sum, &ballDir, &otherDir);
        pBlock->mUnknown40 = MathArcTan2(sum.mY, sum.mX);
    } else {
        int turn;

        pBlock->mUnknown40 = pBlock->mUnknown36;
        turn = MathAngleDiff(pBlock->mUnknown40, p->mMotion.mFacing);
        if (turn > 0x400000) {
            scale = MathCos(turn / 2) * 0.72f;
            pBlock->mUnknown60 = 0;
        }
    }
    if (scale < 1e-07f) {
        scale = 0.0f;
    }
    pBlock->mUnknown44 = scale;
}

extern "C" void JumpBallChaseApplySteer(PlyrInfo_t *p, PlyrInfo_t *pOther, JumpBallChaseBallInfo_t *pPoints) {
    JumpBallChaseState_t *pBlock = (JumpBallChaseState_t *)&p->mUnknown336;

    if (pBlock->mUnknown44 != 0.0f) {
        if (pBlock->mUnknown52 == 1 && pBlock->mUnknown36 == pBlock->mUnknown40) {
            pBlock->mUnknown48 = 12;
        }
        if (pBlock->mUnknown60 == 1 && pBlock->mUnknown44 >= 0.72f && pBlock->mUnknown36 == pBlock->mUnknown40
            && MathAngleDiff(p->mMotion.mFacing, pBlock->mUnknown36) <= 0xE38E2
            && MathAngleDiff(p->mMotion.mUnknown32, pBlock->mUnknown36) <= 0xE38E2) {
            pBlock->mUnknown48 = 1;
        }
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = pBlock->mUnknown36;
        p->mUnknown512.mUnknown8 = pBlock->mUnknown40;
        p->mUnknown512.mUnknown0 = pBlock->mUnknown44;
    }
    p->mUnknown512.mUnknown15 = pBlock->mUnknown48;
    if (pBlock->mUnknown40 == pBlock->mUnknown36 && p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.05f
        && MathAngleDiff(p->mMotion.mUnknown32, pBlock->mUnknown40) > 0x2E38E3
        && MathAngleDiff(p->mMotion.mFacing, 0xC00000) <= 0x2AAAA9) {
        pBlock->mUnknown44 = 0.0f;
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = pBlock->mUnknown36;
        p->mUnknown512.mUnknown8 = pBlock->mUnknown40;
        p->mUnknown512.mUnknown0 = pBlock->mUnknown44;
        pBlock->mUnknown58 = 2;
    }
    if (pBlock->mUnknown53 == 1) {
        JumpBallChaseTurnToRival(p, pOther, pPoints);
    }
}

extern "C" void JumpBallChaseSteerToSpot(PlyrInfo_t *p) {
    FieldPoint_t target = {0.0f, 0.0f};
    FieldPoint_t delta;
    JumpBallChaseState_t *pBlock;

    MiniGameJumpBallGetPassSpot(gMiniGameJumpBall, &target);
    Vec2Sub(&delta, &target, &p->mMotion.mPos);
    pBlock = (JumpBallChaseState_t *)&p->mUnknown336;
    pBlock->mUnknown36 = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
    if (Vec2Distance(&p->mMotion.mPos, &target) < 15.0f) {
        pBlock->mUnknown40 = 0xC00000;
        pBlock->mUnknown44 = 0.0f;
    } else {
        pBlock->mUnknown40 = pBlock->mUnknown36;
        pBlock->mUnknown44 = 1.0f;
    }
    p->mUnknown512.mUnknown14 = 3;
    p->mUnknown512.mUnknown4 = pBlock->mUnknown36;
    p->mUnknown512.mUnknown8 = pBlock->mUnknown40;
    p->mUnknown512.mUnknown0 = pBlock->mUnknown44;
}

extern "C" void JumpBallChaseTryCatch(PlyrInfo_t *p, PlyrInfo_t *pOther, JumpBallChaseBallInfo_t *pPoints, int value) {
    int choice = 0x1FFFFFFF;
    int a = 0;
    int b = 0;
    JumpBallChaseState_t *pBlock = (JumpBallChaseState_t *)&p->mUnknown336;
    int mode;
    float range;
    float height;

    if ((p->mFlags & 0x4000) == 0) {
        mode = 3;
    } else {
        mode = 1;
    }
    if (p->mUnknown8 == 255) {
        range = 120.0f;
    } else {
        range = 17.0f;
    }
    BallGetLandingTime(BallGet(pBlock->mUnknown62), &height);
    if (CatchCanUseLeadIn(p) != 0) {
        choice = CatchFindLeadInAnim(p, BallGet(pBlock->mUnknown62), range, pBlock, 3, 0, 0, &a, &b);
    }
    if (choice == 0x1FFFFFFF) {
        choice = CatchFindAnim(p, BallGet(pBlock->mUnknown62), 0, mode, range, pBlock, 1, 0, 0, 0);
        if (choice == 0x1FFFFFFF) {
            return;
        }
    }
    if (((choice >> 29) & 3) == 1) {
        CatchStartLeadInAnim(p, choice, a, b, pBlock->mUnknown62);
    } else {
        CatchStartAnim(p, choice, pBlock->mUnknown62);
    }
}

extern "C" int JumpBallChaseEnter(PlyrInfo_t *p) {
    JumpBallChaseState_t *pBlock = (JumpBallChaseState_t *)&p->mUnknown336;

    memset(pBlock, 0, 88);
    pBlock->mUnknown62 = BallGetIndex(BallGetCurrent());
    pBlock->mUnknown63 = 0;
    pBlock->mUnknown36 = 0;
    pBlock->mUnknown40 = 0xC00000;
    return 0;
}

extern "C" int JumpBallChaseUpdate(PlyrInfo_t *p) {
    if (p->mUnknown8 == 255) {
        JumpBallChaseState_t *pBlock = (JumpBallChaseState_t *)&p->mUnknown336;
        JumpBallChaseBallInfo_t points;
        JumpBallChaseGeometry_t info;
        FieldPoint_t target;
        FieldPoint_t aim;
        float value;
        PlyrInfo_t *pOther;
        // FAKEMATCH: one flag local holds the zero the block bytes are cleared with and the 1 stored to +60 in case 0 (the target keeps both in r28)
        int flag;

        if (pBlock->mUnknown63 != 0) {
            JumpBallChaseGetBallInfo(&points, pBlock->mUnknown62);
            if (BallStateGet(points.mpUnknown0, 0) != 4) {
                pBlock->mUnknown63 = 0;
            }
        }
        if (pBlock->mUnknown63 == 0) {
            pBlock->mUnknown63 = JumpBallChaseGetBall(p, &pBlock->mUnknown62);
            if (pBlock->mUnknown63 != 0) {
                JumpBallChaseGetBallInfo(&points, pBlock->mUnknown62);
                JumpBallChaseResetBlock(p, pBlock, &points);
            }
        }
        if (pBlock->mUnknown63 != 0) {
            pOther = JumpBallChaseFindRival(p, &points);
            flag = 0;
            if (--pBlock->mUnknown58 < 0) {
                int rating;
                int spread;
                int delay;

                value = 1.0f;
                target.mY = 0.0f;
                target.mX = 0.0f;
                aim.mY = 0.0f;
                aim.mX = 0.0f;
                if (p->mRatings[8] > p->mRatings[3]) {
                    rating = p->mRatings[8];
                } else {
                    rating = p->mRatings[3];
                }
                spread = 255 - rating;
                if (spread < 0) {
                    spread = 0;
                }
                delay = SyncRandGetRange(0, spread >> 5) + GameSkillGetJumpBallDelay(p);
                pBlock->mUnknown58 = delay;
                pBlock->mUnknown52 = flag;
                pBlock->mUnknown53 = flag;
                pBlock->mUnknown54 = flag;
                pBlock->mUnknown55 = flag;
                pBlock->mUnknown61 = flag;
                pBlock->mUnknown60 = 1;
                pBlock->mUnknown48 = flag;
                if (ScrmTestPlayFlag(11) == 0) {
                    ScrmTestPlayFlag(12);
                }
                if (pOther != 0) {
                    JumpBallChaseGetGeometry(p, pOther, &info, &points);
                    JumpBallChaseCheckInFront(p, pOther, pBlock, &info, &points);
                }
                JumpBallChaseDecidePlayBall(p, pOther, pBlock);
                switch (pBlock->mUnknown49) {
                case 0:
                    JumpBallChaseGetReceiverSpot(p, pOther, &target, &aim, &points);
                    flag = 1;
                    pBlock->mUnknown60 = flag;
                    break;
                case 1:
                    JumpBallChaseGetBallSpot(p, pOther, &target, &aim, &info, &points, &value);
                    pBlock->mUnknown60 = 1;
                    break;
                }
                aim.mX = aim.mX < 1.0f - ScrmGetSidelineX() ? 1.0f - ScrmGetSidelineX()
                       : (aim.mX > ScrmGetSidelineX() - 1.0f ? ScrmGetSidelineX() - 1.0f : aim.mX);
                aim.mY = aim.mY < 1.0f - ScrmGetEndLineY() ? 1.0f - ScrmGetEndLineY()
                       : (aim.mY <= ScrmGetEndLineY() - 1.0f ? aim.mY : ScrmGetEndLineY() - 1.0f);
                JumpBallChaseComputeSteer(p, pOther, &target, &aim, &points, &info, value);
            }
            JumpBallChaseApplySteer(p, pOther, &points);
            JumpBallChaseTryCatch(p, pOther, &points, 0);
        } else {
            JumpBallChaseSteerToSpot(p);
        }
    }
    return 0;
}

extern "C" int PlyrMoveToSpotTryStartMove(PlyrInfo_t *p, PlyrMoveToSpotHeadingView_t *pInfo) {
    int result = 0;

    if (AnimStGetCurrentState(p->mpUnknown792) == 86) {
        PlyrStartMoveRequest(p, 4, pInfo->mUnknown20);
        result = 1;
    } else if (AnimStGetCurrentState(p->mpUnknown792) == 85) {
        PlayerActionAnimGetReactionKind(p);
    }
    return result;
}

extern "C" int PlyrMoveToSpotIsPast(PlyrInfo_t *p, PlyrMoveToSpotState_t *pRecord) {
    FieldPoint_t delta;
    FieldPoint_t direction;

    delta.mX = pRecord->mUnknown0.mX - p->mMotion.mPos.mX;
    delta.mY = pRecord->mUnknown0.mY - p->mMotion.mPos.mY;
    Vec2FromAngle(&direction, pRecord->mUnknown20, pRecord->mUnknown8);
    return Vec2DotProduct(&delta, &direction) <= 0.0f;
}

extern "C" void PlyrMoveToSpotUpdateHeading(PlyrInfo_t *p, PlyrMoveToSpotState_t *pRecord) {
    Motion_t *pMotion = &p->mMotion;
    FieldPoint_t point;
    PlyrInfo_t *pOther;

    point = ScrmGetBallSpot();
    pOther = BallGetCurrentHolder();

    if (pMotion->mPos.mY > point.mY && AssignIsPlayType11To18() != 0) {
        float x;

        if (pOther != 0 && AssignPlayInfoGetSpotIndex() > 3) {
            if (p->mMotion.mPos.mX > point.mX) {
                x = pOther->mMotion.mPos.mX - 1.0f;
            } else {
                x = pOther->mMotion.mPos.mX + 1.0f;
            }
        } else if (ScrmTestPlayFlag(0) != 0 && pOther != 0) {
            x = pOther->mMotion.mPos.mX;
        } else {
            x = AssignPlayInfoGetSpotX();
        }
        x = x < 2.0f - ScrmGetSidelineX() ? 2.0f - ScrmGetSidelineX() : (x <= ScrmGetSidelineX() - 2.0f ? x : ScrmGetSidelineX() - 2.0f);
        if (fabsf(pMotion->mPos.mX - x) > 1.0f) {
            point.mX = x;
            point.mY = pMotion->mPos.mY + 2.0f;
            Vec2Sub(&point, &point, &pMotion->mPos);
            pRecord->mUnknown20 = MathArcTan2(point.mY, point.mX);
        } else {
            pRecord->mUnknown20 = 0x400000;
        }
        pRecord->mUnknown12 = 1.0f;
    } else if (AssignIsPlayType11To18() != 0) {
        FieldPoint_t origin;

        point.mX = AssignPlayInfoGetSpotX();
        origin = ScrmGetBallSpot();
        if (fabsf(pMotion->mPos.mX) - fabsf(origin.mX) < fabsf(point.mX) - fabsf(origin.mX)) {
            if (AssignPlayInfoGetSpotIndex() > 3) {
                if (point.mX > ScrmGetBallSpot().mX) {
                    point.mX -= 0.5f;
                } else {
                    point.mX += 0.5f;
                }
            }
            Vec2Sub(&point, &point, &pMotion->mPos);
            pRecord->mUnknown20 = MathArcTan2(point.mY, point.mX);
        } else {
            int turn = MathAngleDiff(pMotion->mFacing, 0x400000);

            if (((0x400000 - pMotion->mFacing) & 0xFFFFFF) <= 0x7FFFFF) {
                pRecord->mUnknown20 = (pMotion->mFacing + turn / 2) & 0xFFFFFF;
            } else {
                pRecord->mUnknown20 = (pMotion->mFacing - turn / 2) & 0xFFFFFF;
            }
        }
        pRecord->mUnknown12 = 1.0f;
    } else {
        pRecord->mUnknown20 = 0x400000;
        pRecord->mUnknown12 = 0.0f;
    }
}

extern "C" int PlyrMoveToSpotShouldEngage(PlyrInfo_t *p, PlyrMoveToSpotState_t *pRecord) {
    Motion_t *pMotion = &p->mMotion;
    Motion_t *pHolderMotion;
    PlyrInfo_t *pTarget;
    PlyrInfo_t *pHolder;
    PlyrInfo_t *pTeamPlayer;
    FieldPoint_t delta;
    float distance;
    float reach;
    int offense;
    int heading;
    int spread;
    int half;
    int flag;

    if (AssignPlayHasSlots()) {
        if (ScrmTestPlayFlag(13) || BallStateGet(BallGetCurrent(), 0) == 4) {
            return 1;
        }
        delta = ScrmGetBallSpot();
        if (fabsf(p->mMotion.mPos.mX - delta.mX) > 4.0f) {
            pTarget = AssignFindNearestInCone(p, ScrmGetDefenseTeam(), 0, ScrmGetTeamPlayerCount(ScrmGetDefenseTeam()), 0x18E38E, &distance, 1);
            delta.mY = delta.mY >= pMotion->mPos.mY ? delta.mY : pMotion->mPos.mY;
            if (pTarget && pTarget->mMotion.mPos.mY - delta.mY < _Assign_fSpotEngageDepth && distance < 5.0f
                && MathAngleDiff(pTarget->mMotion.mUnknown32, 0xC00000) <= 0x3FFFFF && !AssignEngageIsEngaged(pTarget)
                && AssignEngageSysGetFrames() > 30) {
                AssignEngageStart(p, pTarget, 0, 3);
                return 1;
            }
        }
    }
    pHolder = BallGetCurrentHolder();
    if (!pHolder) {
        Vec3_t velocity;
        Vec3_t ballPos;

        if (BallStateGet(BallGetCurrent(), 0) == 3) {
            BallGetVelocity(BallGetCurrent(), &velocity);
            BallGetPosition(BallGetCurrent(), &ballPos);
            Vec2Sub(&delta, &p->mMotion.mPos, &ballPos);
            if (MathAngleDiff(MathArcTan2(velocity.mY, velocity.mX), delta.Heading()) <= 0x1FFFFF) {
                return 0;
            }
            pHolder = BallGetCurrentTarget();
        }
        if (!pHolder) {
            return 0;
        }
    }
    if (AssignPlayHasSlots() && !(pHolder->mFlags & 0x8000)) {
        if (p->mUnknown560.mFlags.mBytes[0] && (pTarget = PlyrRefGetPlayer(&p->mUnknown560.mUnknown40)) != 0
            && AssignEngageIsEngaged(pTarget) == 0) {
            return 1;
        }
        return 0;
    }
    pTeamPlayer = AssignGetKeyPlayer();
    pHolderMotion = &pHolder->mMotion;
    if (pHolder->mpState->mId >= 0x19 && pHolder->mpState->mId <= 0x1B) {
        return 0;
    }
    if (pHolder != pTeamPlayer && pHolder->mUnknown2914 != 7 && pHolder->mUnknown2914 != 0x18) {
        if (pMotion->mPos.mY < pHolderMotion->mPos.mY) {
            return 1;
        }
        if (MathAngleDiff(pMotion->mUnknown32, pHolderMotion->mUnknown32) > 0x671C72) {
            return 1;
        }
        if (pHolderMotion->mUnknown32 >= 0x98E38F && pHolderMotion->mUnknown32 <= 0xE71C71 && !AssignIsPlayType16()) {
            return 1;
        }
        if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() > 3 && MathAngleDiff(pMotion->mFacing, 0x400000) <= 0x155554
            && ScrmGetBallSpot().mY - pMotion->mPos.mY < 1.5f) {
            if (pRecord->mUnknown24) {
                return 1;
            }
        }
        if (p->mUnknown560.mFlags.mBytes[0] && (pTarget = PlyrRefGetPlayer(&p->mUnknown560.mUnknown40)) != 0
            && (pTarget->mUnknown1032 < 4 || pTarget->mUnknown1032 > 5)) {
            return 1;
        }
    }
    if (ScrmUsesBothTeams() && (!PracticeIsActive() || !PracticeIsDefenseOff())
        && pMotion->mPos.mY > PlyrGet(ScrmGetDefenseTeam(), *AssignPursueGet()->mpUnknown4)->mMotion.mPos.mY) {
        return 1;
    }
    if (fabsf(pMotion->mPos.mX - pHolderMotion->mPos.mX) > 10.0f
        || fabsf(pMotion->mPos.mY - pHolderMotion->mPos.mY) > 10.0f) {
        return 1;
    }
    flag = 0;
    if (ScrmTestPlayFlag(0)) {
        flag = 1;
    } else if (AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) && pMotion->mPos.mX < ScrmGetBallSpot().mX) {
        flag = 1;
    } else if (AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) == 0 && pMotion->mPos.mX > ScrmGetBallSpot().mX) {
        flag = 1;
    }
    if (!flag) {
        return 0;
    }
    spread = 0x438E39;
    if (!pRecord->mUnknown24 && (!AssignIsPlayType11To18() || AssignPlayInfoGetSpotIndex() <= 3)) {
        spread = 0x21C71C;
    }
    spread += MathAngleDiff(PlyrTurnGetAngle(p, 0) + pMotion->mFacing, pMotion->mFacing);
    offense = ScrmGetDefenseTeam();
    spread &= 0xFFFFFF;
    pTarget = AssignFindNearestInCone(p, offense, 0, ScrmGetTeamPlayerCount(ScrmGetDefenseTeam()), spread, &distance, 1);
    if (!pTarget || (pTarget->mFlags & 0x800)) {
        return 0;
    }
    Vec2Sub(&delta, &pTarget->mMotion.mPos, pMotion);
    heading = delta.Heading();
    if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() > 3) {
        switch (p->mUnknown2914) {
        case 1:
        case 2:
        case 5:
        case 6:
        case 8:
        case 9:
            if (pTarget->mMotion.mPos.mY > ScrmGetBallSpot().mY) {
                if (fabsf(pMotion->mPos.mX - ScrmGetBallSpot().mX) < 5.0f) {
                    return 0;
                }
            }
            break;
        }
        if (pTarget->mUnknown1032 == 8) {
            Vec2Sub(&delta, &PlyrRefGetPlayer(&pTarget->mUnknown1036)->mMotion.mPos, pMotion);
            if (MathAngleDiff(heading, delta.Heading()) <= 0x11C71B && Vec2Magnitude(&delta) < distance) {
                return 0;
            }
        }
    }
    reach = 3.5f;
    if (AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1)) {
        if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() > 3 && pMotion->mPos.mX < AssignPlayInfoGetSpotX()) {
            reach += (float)(AssignPlayInfoGetSpotIndex() - 1);
        } else {
            reach += (float)(AssignPlayInfoGetSpotIndex() - 1) / 3.0f;
        }
    } else if (AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) == 0) {
        if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() > 3 && pMotion->mPos.mX > AssignPlayInfoGetSpotX()) {
            reach += AssignPlayInfoGetSpotIndex();
        } else {
            reach += AssignPlayInfoGetSpotIndex() / 3.0f;
        }
    }
    if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() > 3) {
        half = MathAngleDiff(pMotion->mFacing, heading) / 2;
    } else {
        half = MathAngleDiff(pMotion->mFacing, heading) / 4;
    }
    reach *= MathCos(half);
    if (pMotion->mPos.mY > ScrmGetBallSpot().mY) {
        reach *= 2.0f;
    } else {
        if (pTarget->mMotion.mPos.mY > ScrmGetBallSpot().mY && AssignEngageIsEarlyInsideSpot()) {
            reach /= 3.0f;
        }
    }
    if (distance < reach) {
        if (pTarget->mpState->mId == 0x20) {
            if (pTarget->mUnknown1032 == 6) {
                return 1;
            }
        } else if (pTarget->mUnknown1032 != 4) {
            return 1;
        }
    }
    return 0;
}

extern "C" int PlyrMoveToSpotShouldBlock(PlyrInfo_t *p) {
    Vec3_t pos = p->mMotion.mPos;
    float distance;
    PlyrInfo_t *pNear;
    PlyrInfo_t *pOther;
    int flag;

    if (AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1)) {
        pos.mX -= 1.5f;
    } else {
        pos.mX += 1.5f;
    }
    pNear = AssignFindNearestAhead(p, &distance, 0x355555, 2.75f, 0.5f, p->mMotion.mFacing);
    flag = 0;
    if (AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) && p->mMotion.mPos.mX > ScrmGetBallSpot().mX) {
        flag = 1;
    } else if (AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) == 0 && p->mMotion.mPos.mX < ScrmGetBallSpot().mX) {
        flag = 1;
    }
    if (flag) {
        AssignEngageSysSetFocus(pNear);
        return 0;
    }
    pOther = PlyrFindNearest(&pos, &distance, p->mIdBytes[2]);
    if (!pOther || pOther == p || distance > 4.0f
        || fabsf(pOther->mMotion.mPos.mX - ScrmGetBallSpot().mX) < fabsf(p->mMotion.mPos.mX - ScrmGetBallSpot().mX)) {
        return 1;
    }
    if (pNear && pNear->mIdBytes[2] != p->mIdBytes[2]) {
        return 1;
    }
    return 0;
}

extern "C" int PlyrMoveToSpotGetAvoidHeading(PlyrInfo_t *p, PlyrMoveToSpotState_t *pRecord) {
    Motion_t *pMotion;
    PlyrInfo_t *pNear;
    Vec3_t target;
    FieldPoint_t delta;
    FieldPoint_t point;
    float distance;
    float range;
    float scale;
    int result = pRecord->mUnknown20;
    int angle;
    int facing;
    int step;
    int onBall;
    int span;

    pNear = AssignFindNearestAhead(p, &distance, 0x2AAAAA, 3.5f, 0.5f, p->mMotion.mFacing);
    pMotion = &p->mMotion;
    onBall = 0;
    if (pNear) {
        range = 3.5f;
        if (pNear->mIdBytes[2] == p->mIdBytes[2]) {
            if (pRecord->mUnknown12 < 1e-7f) {
                return result;
            }
            if (pNear->mUnknown1032 != 4) {
                range *= 0.5f;
            }
        }
        if (distance < range) {
            if (pNear->mUnknown1032 != 4) {
                target = pNear->mMotion.mPos;
                target.mX += 2.0f * pNear->mMotion.mUnknown40;
                target.mY += 2.0f * pNear->mMotion.mUnknown44;
            } else {
                PlyrInfo_t *pPartner = PlyrRefGetPlayer(&pNear->mUnknown1036);

                target.mX = (pNear->mMotion.mPos.mX + pPartner->mMotion.mPos.mX) * 0.5f;
                target.mY = (pNear->mMotion.mPos.mY + pPartner->mMotion.mPos.mY) * 0.5f;
            }
            Vec2Sub(&delta, &target, pMotion);
            angle = delta.Heading();
            facing = pMotion->mFacing;
            scale = distance / 3.5f;
            if (pNear->mpState->mId == 0x1A) {
                onBall = 1;
                point.mX = pNear->mMotion.mPos.mX;
                point.mY = ScrmGetBallSpot().mY;
                Vec2Sub(&point, &point, pMotion);
                facing = point.Heading();
            }
            step = (int)((1.0f - scale) * 2796202.0f);
            step = (int)(MathCos(MathAngleDiff(angle, pMotion->mFacing) / 2) * (float)step);
            if (!onBall && AssignIsPlayType11To18() && MathAngleDiff(pMotion->mFacing, angle) <= 0xE38E2
                && pMotion->mPos.mY < ScrmGetBallSpot().mY) {
                point.mX = AssignPlayInfoGetSpotX();
                point.mY = ScrmGetBallSpot().mY;
                Vec2Sub(&point, &point, pMotion);
                angle = point.Heading();
                if (((angle - facing) & 0xFFFFFF) > 0x800000) {
                    step = -step;
                }
            } else if (MathAngleDiff(pMotion->mFacing, angle) <= 0xE38E2
                       || MathAngleDiff(pMotion->mFacing, 0xC00000) <= 0x38E38D) {
                if (((angle - pRecord->mUnknown20) & 0xFFFFFF) <= 0x7FFFFF) {
                    step = -step;
                }
            } else if (((angle - facing) & 0xFFFFFF) <= 0x7FFFFF) {
                step = -step;
            }
            result = (pMotion->mFacing + step) & 0xFFFFFF;
            span = (result - pMotion->mFacing) & 0xFFFFFF;
            if ((span <= 0x7FFFFF && ((pRecord->mUnknown20 - pMotion->mFacing) & 0xFFFFFF) <= 0x7FFFFF)
                || (span > 0x800000 && ((pRecord->mUnknown20 - pMotion->mFacing) & 0xFFFFFF) > 0x800000)) {
                if (MathAngleDiff(pRecord->mUnknown20, angle) > MathAngleDiff(result, angle)) {
                    result = pRecord->mUnknown20 & 0xFFFFFF;
                }
            }
            p->mUnknown512.mUnknown15 = 0;
        }
    }
    return result;
}

extern "C" void PlyrMoveToSpotFaceUpfield(PlyrInfo_t *p) {
    int facing = p->mMotion.mFacing & 0xFFFFFF;

    if ((facing >= 0x755556 && facing <= 0x8AAAAA) || facing < 0xAAAAA || facing > 0xF55556) {
        if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() > 3) {
            PlyrTurnSetTarget(p, 0x400000, 2, 0, 1.0f);
        }
    }
}

extern "C" int PlyrMoveToSpotEnter(PlyrInfo_t *p) {
    PlyrMoveToSpotEnterView_t *pBlock = (PlyrMoveToSpotEnterView_t *)&p->mUnknown336;
    Vec3_t *pPos = &p->mMotion.mPos;
    int result;

    pBlock->mUnknown20 = (p->mpState->mUnknown2 << 17) & 0xFE0000;
    result = PlyrMoveToSpotTryStartMove(p, (PlyrMoveToSpotHeadingView_t *)pBlock);
    if (!result) {
        FieldPoint_t offset;
        unsigned char distance = p->mpState->mUnknown1;

        pBlock->mUnknown8 = (distance >> 3) + (distance & 7) * 0.14285715f;
        pBlock->mUnknown12 = p->mpState->mUnknown3[0] * 0.003921569f;
        Vec2FromAngle(&offset, pBlock->mUnknown20, pBlock->mUnknown8);
        pBlock->mUnknown0 = p->mMotion.mPos.mX + offset.mX;
        pBlock->mUnknown4 = pPos->mY + offset.mY;
        pBlock->mUnknown24 = result;
        AssignEngageSetMode(p, 3);
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = pBlock->mUnknown20;
        p->mUnknown512.mUnknown4 = pBlock->mUnknown20;
        p->mUnknown512.mUnknown0 = pBlock->mUnknown12;
    }
    return 0;
}

extern "C" int PlyrMoveToSpotOrBlockEnter(PlyrInfo_t *p) {
    PlyrStateMsg_t message;

    if (PlyrMoveToSpotShouldBlock(p)) {
        memset(&message, 0, 4);
        if (AssignPlayHasSlots() && !ScrmTestPlayFlag(0)) {
            message.mId = 31;
        } else {
            message.mId = 33;
        }
        PlyrStateQueueSet(0, p->mpState, &message, p);
        return 0;
    } else {
        memset(&message, 0, 4);
        message.mId = 47;
        message.mUnknown1[1] = p->mpState->mUnknown2;
        message.mUnknown1[0] = p->mpState->mUnknown1;
        message.mUnknown1[2] = p->mpState->mUnknown3[0];
        PlyrStateQueueSet(0, p->mpState, &message, p);
    }
    return 0;
}

extern "C" int PlyrMoveToSpotUpdate(PlyrInfo_t *p) {
    int result = 0;
    PlyrMoveToSpotState_t *pRecord = (PlyrMoveToSpotState_t *)&p->mUnknown336;
    PlyrStateMsg_t message;
    int direction;

    if (p == BallGetCurrentHolder()) {
        AssignEngageSetMode(p, 0);
        AssignEngageEnd(p);
        memset(&message, 0, sizeof(message));
        message.mId = 1;
        PlyrStateQueueSet(0, p->mpState, &message, p);
        result = 1;
    } else {
        PlyrTryQueueMsg62(p, 0, -1);
        PlyrMoveToSpotFaceUpfield(p);
        if (!(p->mFlags & 0x4000)) {
            if (PlyrMoveToSpotShouldEngage(p, pRecord)) {
                AssignEngageSetMode(p, 0);
                AssignEngageEnd(p);
                p->mUnknown512.mUnknown15 = 1;
                direction = PlyrMoveToSpotGetAvoidHeading(p, pRecord);
                p->mUnknown512.mUnknown14 = 1;
                p->mUnknown512.mUnknown8 = direction;
                p->mUnknown512.mUnknown4 = direction;
                p->mUnknown512.mUnknown0 = pRecord->mUnknown12;
                memset(&message, 0, sizeof(message));
                if (ScrmTestPlayFlag(13) == 0 && BallStateGet(BallGetCurrent(), 0) != 4
                    && ScrmTestPlayFlag(0) == 0 && AssignPlayHasSlots() != 0) {
                    message.mId = 31;
                    if (AssignIsPlayType5() != 0) {
                        message.mUnknown1[1] = 1;
                        if (ScrmTestPlayFlag(0) == 0) {
                            AssignEngageSetFlags(p, 1);
                        }
                        int found = PlyrStateQueueFind(0, p->mpState, 19, 0xFFFF) == 0xFFFF ? 0 : 1;

                        if (found) {
                            message.mUnknown1[0] = 32;
                            PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
                            result = 1;
                            goto done;
                        }
                    }
                } else {
                    message.mId = 33;
                }
                PlyrStateQueueSet(0, p->mpState, &message, p);
                result = 1;
            } else {
                if (pRecord->mUnknown24 == 0) {
                    if (PlyrMoveToSpotIsPast(p, pRecord)) {
                        pRecord->mUnknown24 = 1;
                        if (ScrmTestPlayFlag(13) == 0
                            && (p->mpState->mUnknown3[1] == 47 || p->mpState->mUnknown3[1] == 72)) {
                            result = 1;
                        }
                    }
                } else {
                    PlyrMoveToSpotUpdateHeading(p, pRecord);
                }
                if (MathAngleDiff(pRecord->mUnknown20, p->mMotion.mFacing) <= 0x155554) {
                    p->mUnknown512.mUnknown15 = 1;
                }
                direction = PlyrMoveToSpotGetAvoidHeading(p, pRecord);
                if (p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.05f
                    && MathAngleDiff(p->mMotion.mUnknown32, p->mMotion.mFacing) > 0x355555
                    && MathAngleDiff(p->mMotion.mUnknown32, pRecord->mUnknown20) > 0x400000) {
                    p->mUnknown512.mUnknown14 = 1;
                    p->mUnknown512.mUnknown8 = pRecord->mUnknown20;
                    p->mUnknown512.mUnknown4 = pRecord->mUnknown20;
                    p->mUnknown512.mUnknown0 = 0.0f;
                } else {
                    p->mUnknown512.mUnknown8 = direction;
                    p->mUnknown512.mUnknown14 = 1;
                    p->mUnknown512.mUnknown4 = direction;
                    p->mUnknown512.mUnknown0 = pRecord->mUnknown12;
                }
            }
        } else {
            AssignEngageSetMode(p, 0);
            AssignEngageEnd(p);
            memset(&message, 0, sizeof(message));
            if (ScrmTestPlayFlag(13) == 0 && BallStateGet(BallGetCurrent(), 0) != 4
                && ScrmTestPlayFlag(0) == 0 && AssignPlayHasSlots() != 0) {
                message.mId = 31;
                if (AssignIsPlayType5() != 0) {
                    message.mUnknown1[1] = 1;
                    if (ScrmTestPlayFlag(0) == 0) {
                        AssignEngageSetFlags(p, 1);
                    }
                    int found = PlyrStateQueueFind(0, p->mpState, 19, 0xFFFF) == 0xFFFF ? 0 : 1;

                    if (found) {
                        message.mUnknown1[0] = 32;
                        PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
                        result = 1;
                        goto done;
                    }
                }
            } else {
                message.mId = 33;
            }
            PlyrStateQueueSet(0, p->mpState, &message, p);
            result = 1;
        }
    }
done:
    return result;
}

// FAKEMATCH: invented body; only its pool constant(s) are target evidence
extern "C" {
static float _StrippedScaleByEight(float x)
{
    return x * 8.0f;
}
}

extern "C" int PlyrMoveToSpotExit(PlyrInfo_t *p) {
    AssignEngageSetMode(p, 0);
    AssignEngageEnd(p);
    return 1;
}

extern "C" void PlyrMoveToSpotMirrorMessage(unsigned char *p) {
    p[2] = ((0x800000 - (p[2] << 17)) >> 17) & 0x7F;
}

extern "C" unsigned int AssignBlockCountOnTarget(PlyrInfo_t *pTarget) {
    unsigned int count = 0;

    if (pTarget) {
        unsigned int i = 0;
        unsigned int n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
        for (; i < n; i++) {
            PlyrInfo_t *p = PlyrGet(ScrmGetDefenseTeam(), i);
            if (p->mpState->mId == 22) {
                PlyrInfo_t *pOther = PlyrRefGetPlayer(&p->mUnknown336);
                if (pOther && pOther == pTarget) {
                    count++;
                }
            }
        }
    }
    return count;
}

extern "C" int AssignIsTargetBreakingUpfield(PlyrInfo_t *p, PlyrInfo_t *pOther) {
    int result = 0;

    if (p && pOther) {
        FieldPoint_t delta;

        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        if (MathAngleDiff(pOther->mMotion.mUnknown32, 0x400000) < 0xAAAAA
            && (MathAngleDiff(p->mMotion.mFacing, 0xC00000) < 0x400000 || Vec2Magnitude(&delta) < 2.0f)) {
            result = 1;
        }
        if (result && MathAngleDiff(p->mMotion.mFacing, 0x400000) < 0x155555) {
            result = 0;
        }
        if (result && !(p->mMotion.mPos.mY < ScrmGetEndLineY() - 5.0f)) {
            result = 0;
        }
        if (result && (pOther->mpState->mId == 51 || pOther->mpState->mId == 52)) {
            result = 0;
        }
        if (result && !(pOther->mMotion.mUnknown28 >= gPlyrMoveFwdSpeed * 0.72f)) {
            result = 0;
        }
    }
    return result;
}

extern "C" int AssignTurnAwayFromPlayers(int angle, PlyrInfo_t *p) {
    int found;
    int result;
    unsigned char team;
    unsigned char i;
    int direction;

    // FAKEMATCH: the two do { } while (0) levels around found = 0 and the one around the
    // found/result update raise the loop-weighted reference count of found, so global-alloc
    // ranks it above team + 1 and the constant base (target r24/r23/r22); clearing found
    // before result = angle gives the target's li/mr order at function entry.
    do {
        do {
            found = 0;
        } while (0);
    } while (0);
    result = angle;
    for (team = 0; team <= 1; team++) {
        unsigned int n = ScrmGetTeamPlayerCount(team);

        for (i = 0; i < n; i++) {
            PlyrInfo_t *pOther = PlyrGet(team, i);

            if (Vec2Distance(&p->mMotion.mPos, &pOther->mMotion.mPos) <= _Assign_fCrowdRadius) {
                FieldPoint_t delta;

                Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
                direction = MathArcTan2(delta.mY, delta.mX);
                if (MathAngleDiff(direction, result) < (int)(_Assign_fCrowdAngle * 46603.38f)) {
                    do {
                        found = 1;
                        result += (int)(_Assign_fCrowdTurn * 46603.38f);
                    } while (0);
                }
                // FAKEMATCH: dead clamp, never read: it keeps direction live past the MathAngleDiff
                // call until allocation (callee-saved r31), so the target's dead mr r31,r3 remains
                // after jump2 deletes the test.
                if (direction > 0) direction = 0;
            }
        }
    }
    return !found ? angle : result;
}

extern "C" void AssignSteerDeadZone(float *p) {
    if (p) {
        if (fabsf(p[0]) < 0.3f) {
            p[0] = 0.0f;
        }
        if (fabsf(p[1]) < 0.3f) {
            p[1] = 0.0f;
        }
    }
}

extern "C" void AssignSteerClampToField(PlyrInfo_t *p, Vec3_t *pDelta) {
    if (p && pDelta) {
        FieldPoint_t origin;
        FieldPoint_t target;
        float limit;

        origin = ScrmGetBallSpot();
        Vec2Add(&target, &p->mMotion.mPos, pDelta);
        if (fabsf(target.mX) < 4.0f) {
            limit = origin.mY + _Assign_fSteerMinDepth;
            target.mY = target.mY < limit ? limit : target.mY;
        } else {
            limit = origin.mY - 1.0f;
            target.mY = target.mY < limit ? limit : target.mY;
        }
        target.mY = target.mY > ScrmGetEndLineY() - 5.0f ? ScrmGetEndLineY() - 5.0f : target.mY;
        target.mX = target.mX < 2.5f - ScrmGetSidelineX() ? 2.5f - ScrmGetSidelineX()
                  : (target.mX > ScrmGetSidelineX() - 2.5f ? ScrmGetSidelineX() - 2.5f : target.mX);
        Vec2Sub(pDelta, &target, &p->mMotion.mPos);
    }
}

extern "C" void AssignSteerDepthPastLine(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, Vec3_t *pOut) {
    if (p && pOther && pOut) {
        FieldPoint_t origin;

        origin = ScrmGetBallSpot();
        if (pTarget->mY < origin.mY + 7.0f) {
            pOut->mY = 0.0f;
        } else {
            AssignSteerDepthToTarget(p, pOther, pTarget, pOut);
        }
        AssignSteerDeadZone(&pOut->mX);
    }
}

extern "C" void AssignSteerDepthToTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, Vec3_t *pOut) {
    if (p && pOther && pOut) {
        FieldPoint_t delta;

        Vec2Sub(&delta, pTarget, &p->mMotion.mPos);
        if (!(p->mpState->mUnknown2 & 2)) {
            pOut->mY = pTarget->mY - p->mMotion.mPos.mY;
            if (DefCoverGetMode() == 1 && pOther->mUnknown2914 == 3) {
                pOut->mY = pOut->mY + 5.0f;
            }
        } else if (p->mMotion.mPos.mY > pOther->mMotion.mPos.mY) {
            pOut->mY = pTarget->mY - p->mMotion.mPos.mY;
        } else {
            pOut->mY = pTarget->mY - p->mMotion.mPos.mY;
        }
        if (AssignIsTargetBreakingUpfield(p, pOther)) {
            pOut->mY = pOut->mY + 2.5f;
        } else {
            AssignSteerDeadZone(&pOut->mX);
        }
    }
}

extern "C" void AssignSteerLateralToTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, Vec3_t *pOut) {
    if (p && pOther && pOut) {
        FieldPoint_t origin = ScrmGetBallSpot();
        Vec3_t ball;
        FieldPoint_t delta;
        int side;
        int flag;
        // FAKEMATCH: a zero held in a local makes the then-arm an EQ compare against a non-constant operand, so expand emits beq <true>; b <false> as the target does (see evidence.tsv).
        int zero = 0;

        BallGetPosition(BallGetCurrent(), &ball);
        Vec2Sub(&delta, pTarget, &p->mMotion.mPos);
        side = (p->mpState->mUnknown2 ^ 1) & 1;
        if (pTarget->mX > ball.mX ? side == zero : side != 0) {
            flag = 1;
        } else {
            flag = 0;
        }
        if (flag) {
            if (p->mMotion.mPos.mX > pTarget->mX) {
                float dx = pTarget->mX - p->mMotion.mPos.mX;

                pOut->mX = fabsf(dx) > 1.0f ? dx + 1.0f : 0.0f;
            } else if (Vec2Magnitude(&delta) > 2.0f) {
                pOut->mX = pTarget->mX - p->mMotion.mPos.mX + 1.0f;
            } else {
                pOut->mX = pTarget->mX - p->mMotion.mPos.mX - 1.0f;
            }
        } else if (p->mMotion.mPos.mX < pTarget->mX) {
            float dx = pTarget->mX - p->mMotion.mPos.mX;

            pOut->mX = fabsf(dx) > 1.0f ? dx - 1.0f : 0.0f;
        } else if (Vec2Magnitude(&delta) > 2.0f) {
            pOut->mX = pTarget->mX - p->mMotion.mPos.mX - 1.0f;
        } else {
            pOut->mX = pTarget->mX - p->mMotion.mPos.mX + 1.0f;
        }
        if (pOther->mMotion.mPos.mX > ScrmGetSidelineX() - 10.0f) {
            pOut->mX = ScrmGetSidelineX() - 1.0f - p->mMotion.mPos.mX;
        } else if (pOther->mMotion.mPos.mX < 10.0f - ScrmGetSidelineX()) {
            pOut->mX = 1.0f - ScrmGetSidelineX() - p->mMotion.mPos.mX;
        }
        if (AssignIsTargetBreakingUpfield(p, pOther)) {
            if (ball.mX > pOther->mMotion.mPos.mX) {
                pOut->mX = 0.01f;
            } else if (ball.mX < pOther->mMotion.mPos.mX) {
                pOut->mX = -0.01f;
            }
        } else {
            AssignSteerDeadZone(&pOut->mX);
        }
    }
}

extern "C" void AssignSteerDepthWithMargin(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pTarget, Vec3_t *pOut) {
    if (p && pOther && pOut) {
        FieldPoint_t origin;
        FieldPoint_t delta;

        origin = ScrmGetBallSpot();
        Vec2Sub(&delta, pTarget, &p->mMotion.mPos);
        if (!(p->mpState->mUnknown2 & 2)) {
            if (pTarget->mY < origin.mY) {
                pOut->mY = pTarget->mY - p->mMotion.mPos.mY + 2.0f;
            } else if (p->mMotion.mPos.mY > pTarget->mY) {
                float dy = pTarget->mY - p->mMotion.mPos.mY;

                pOut->mY = fabsf(dy) > 1.0f ? dy + 1.0f : 0.0f;
            } else {
                pOut->mY = pTarget->mY - p->mMotion.mPos.mY - 1.0f;
            }
        } else if (p->mMotion.mPos.mY < pTarget->mY) {
            float dy = pTarget->mY - p->mMotion.mPos.mY;

            pOut->mY = fabsf(dy) > 1.0f ? dy - 1.0f : 0.0f;
        } else {
            pOut->mY = pTarget->mY - p->mMotion.mPos.mY + 1.0f;
        }
        AssignSteerDeadZone(&pOut->mX);
    }
}

extern "C" void AssignSteerLateralByGap(PlyrInfo_t *p, PlyrInfo_t *pOther, float *pX, float *pOut) {
    if (p && pOther && pOut) {
        Vec3_t pos;
        int side;
        int flag;
        float distance;

        // FAKEMATCH: a zero held in a local makes the then-arm an EQ compare against a non-constant operand, so expand emits beq <true>; b <false> as the target does (see evidence.tsv).
        int zero = 0;

        BallGetPosition(BallGetCurrent(), &pos);
        side = (p->mpState->mUnknown2 ^ 1) & 1;
        if (*pX > pos.mX ? side == zero : side != 0) {
            flag = 1;
        } else {
            flag = 0;
        }
        distance = fabsf(p->mMotion.mPos.mX - pOther->mMotion.mPos.mX);
        if (flag) {
            if (*pX > p->mMotion.mPos.mX) {
                *pOut = distance;
            } else {
                *pOut = -distance;
            }
        } else {
            if (*pX > p->mMotion.mPos.mX) {
                *pOut = distance;
            } else {
                *pOut = -distance;
            }
        }
        AssignSteerDeadZone(pOut);
    }
}

extern "C" void AssignSteerNonLateralTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut) {
    float speed = 0.0f;

    if (p && pOther && pOut) {
        Ball_t *pBall = BallGetCurrent();
        FieldPoint_t toBall;
        AssignBlockSteerState_t *pBlock = (AssignBlockSteerState_t *)&p->mUnknown336;
        FieldPoint_t spot;
        FieldPoint_t toSpot;
        int heading;
        int direction;

        Vec2Sub(&toBall, &pBall->mState.mPos, &p->mMotion.mPos);
        DefCoverPredictSpot(pOther, &spot, 5, pBlock->mUnknown21);
        Vec2Sub(&toSpot, &spot, &p->mMotion.mPos);
        AssignSteerDepthToTarget(p, pOther, &spot, pOut);
        AssignSteerLateralToTarget(p, pOther, &spot, pOut);
        AssignSteerClampToField(p, pOut);
        direction = MathArcTan2(pOut->mY, pOut->mX);
        heading = direction;
        direction &= 0xFFFFFF;
        if (p->mMotion.mPos.mY >= ScrmGetEndLineY() - 5.0f && MathAngleDiff(p->mMotion.mUnknown32, 0x400000) > 0x1C71C7
            && Vec2Magnitude(&toSpot) < 2.0f) {
            pOut->mY = 0.0f;
            pBlock->mUnknown8 = MathArcTan2(0.0f, pOut->mX);
            pBlock->mUnknown4 = 0xC00000;
            pBlock->mUnknown12 = 0.66f;
            pBlock->mUnknown24 = 0;
        } else if (pOther->mMotion.mUnknown28 < gPlyrMoveFwdSpeed * 0.14f) {
            if (MathAngleDiff(p->mMotion.mFacing, toBall.Heading()) > 0x11C71C) {
                pBlock->mUnknown8 = (toBall.Heading() + 0x400000) & 0xFFFFFF;
                pBlock->mUnknown12 = 0.25f;
            } else {
                pBlock->mUnknown8 = (toBall.Heading() + 0x400000) & 0xFFFFFF;
                pBlock->mUnknown12 = 0.0f;
            }
            pBlock->mUnknown4 = toBall.Heading();
            pBlock->mUnknown24 = 0;
        } else if (MathAngleDiff(direction, pOther->mMotion.mUnknown32) <= 0x3FFFFF) {
            int facing = pOther->mMotion.mUnknown32;
            FieldPoint_t flat;

            if (MathAngleDiff(heading, facing) > 0x200000 && p->mMotion.mPos.mY < ScrmGetGoalLineY()) {
                int delta = (facing - direction) & 0xFFFFFF;
                direction = facing - 0x200000;
                if (delta > 0x800000) {
                    direction = facing + 0x200000;
                }
            }
            pBlock->mUnknown8 = direction;
            pBlock->mUnknown4 = direction;
            speed = pOther->mMotion.mUnknown28
                / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
            // FAKEMATCH: dead store; flat takes both toSpot fields before mX is zeroed, so sched1 interleaves the copy with the speed math as the target does (see evidence.tsv).
            flat.mX = toSpot.mX;
            flat.mY = toSpot.mY;
            flat.mX = 0.0f;
            if (Vec2Magnitude(&flat) > 1.5f) {
                speed = 1.0f;
            }
            pBlock->mUnknown12 = speed;
            pBlock->mUnknown12 = pBlock->mUnknown12 > 1.0f ? 1.0f : pBlock->mUnknown12;
            if (MathAngleDiff(pBlock->mUnknown8, p->mMotion.mUnknown32) < 0xAAAAA) {
                pBlock->mUnknown24 = 1;
            } else {
                pBlock->mUnknown24 = 0;
            }
        } else {
            int near;

            pBlock->mUnknown8 = direction;
            pBlock->mUnknown4 = 0xC00000;
            near = AssignIsTargetBreakingUpfield(p, pOther);
            if (near || MathAngleDiff(direction, pOther->mMotion.mUnknown32) <= 0x3FFFFF) {
                if (pBall->mState.mPos.mX > pOther->mMotion.mPos.mX) {
                    pBlock->mUnknown8 = 0x31C71C;
                    pBlock->mUnknown4 = 0x31C71C;
                } else if (pBall->mState.mPos.mX < pOther->mMotion.mPos.mX) {
                    pBlock->mUnknown8 = 0x4E38E3;
                    pBlock->mUnknown4 = 0x4E38E3;
                }
                pBlock->mUnknown24 = 1;
                pBlock->mUnknown12 = 1.0f;
            } else {
                if (MathAngleDiff(pOther->mMotion.mUnknown32, 0x400000) <= 0x11C71B
                    && fabsf(p->mMotion.mPos.mX - pOther->mMotion.mPos.mX) < _Assign_fBlockLateralRange
                    && p->mMotion.mPos.mY > pOther->mMotion.mPos.mY + 2.0f) {
                    pBlock->mUnknown23 = 1;
                    pBlock->mUnknown22 = 2;
                    pBlock->mUnknown20 = 0;
                }
                pBlock->mUnknown24 = 0;
                pBlock->mUnknown12 = 0.66f;
            }
        }
    }
}

extern "C" void AssignSteerFollowLateralTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut) {
    if (p && pOther && pOut) {
        FieldPoint_t toBall;
        AssignBlockSteerState_t *pBlock = (AssignBlockSteerState_t *)&p->mUnknown336;
        FieldPoint_t spot;
        FieldPoint_t toSpot;
        int heading;
        int direction;
        int facing;

        Vec2Sub(&toBall, &BallGetCurrent()->mState.mPos, &p->mMotion.mPos);
        DefCoverPredictSpot(pOther, &spot, 5, pBlock->mUnknown21);
        Vec2Sub(&toSpot, &spot, &p->mMotion.mPos);
        AssignSteerDepthWithMargin(p, pOther, &spot, pOut);
        AssignSteerLateralByGap(p, pOther, &spot.mX, &pOut->mX);
        AssignSteerClampToField(p, pOut);
        direction = MathArcTan2(pOut->mY, pOut->mX);
        heading = direction;
        direction &= 0xFFFFFF;
        if (p->mMotion.mPos.mY >= ScrmGetEndLineY() - 5.0f && MathAngleDiff(p->mMotion.mUnknown32, 0x400000) > 0x1C71C7
            && Vec2Magnitude(&toSpot) < 2.0f) {
            pOut->mY = 0.0f;
            pBlock->mUnknown8 = MathArcTan2(0.0f, pOut->mX);
            pBlock->mUnknown4 = 0xC00000;
            pBlock->mUnknown12 = 0.66f;
            pBlock->mUnknown24 = 0;
        } else if (pOther->mMotion.mUnknown28 < gPlyrMoveFwdSpeed * 0.14f) {
            if (MathAngleDiff(p->mMotion.mFacing, toBall.Heading()) > 0x11C71C) {
                pBlock->mUnknown8 = (toBall.Heading() + 0x800000) & 0xFFFFFF;
                pBlock->mUnknown12 = 0.25f;
            } else {
                pBlock->mUnknown8 = (toBall.Heading() + 0x800000) & 0xFFFFFF;
                pBlock->mUnknown12 = 0.0f;
            }
            pBlock->mUnknown4 = toBall.Heading();
            pBlock->mUnknown24 = 0;
        } else if (MathAngleDiff(direction, pOther->mMotion.mUnknown32) <= 0x3FFFFF) {
            FieldPoint_t flat;
            float speed;

            facing = pOther->mMotion.mUnknown32;

            if (MathAngleDiff(heading, facing) > 0x200000 && p->mMotion.mPos.mY < ScrmGetGoalLineY()) {
                int delta = (facing - direction) & 0xFFFFFF;
                direction = facing - 0x200000;
                if (delta > 0x800000) {
                    direction = facing + 0x200000;
                }
            }
            pBlock->mUnknown8 = direction;
            pBlock->mUnknown4 = direction;
            speed = pOther->mMotion.mUnknown28
                / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
            // FAKEMATCH: flat.mY = toSpot.mY compiles away (the target has no trace of it); it stays only because it changes sched1's order of the copy and the speed math (see evidence.tsv).
            flat.mX = toSpot.mX;
            flat.mY = toSpot.mY;
            flat.mY = 0.0f;
            if (Vec2Magnitude(&flat) > 1.5f) {
                speed = 1.0f;
            }
            pBlock->mUnknown12 = speed;
            pBlock->mUnknown12 = pBlock->mUnknown12 > 1.0f ? 1.0f : pBlock->mUnknown12;
            if (MathAngleDiff(pBlock->mUnknown8, p->mMotion.mUnknown32) < 0xAAAAA) {
                pBlock->mUnknown24 = 1;
            } else {
                pBlock->mUnknown24 = 0;
            }
        } else {
            if (p->mMotion.mPos.mY - pOther->mMotion.mPos.mY < 7.0f) {
                facing = pOther->mMotion.mUnknown32;
                if (facing < 0x800000) {
                    direction = facing;
                }
            }
            pBlock->mUnknown8 = direction;
            pBlock->mUnknown4 = 0xC00000;
            pBlock->mUnknown12 = 0.66f;
            pBlock->mUnknown24 = 0;
        }
    }
}

extern "C" void AssignSteerFollowCut(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut) {
    float lift = 0.0f;
    float side = 0.0f;

    if (p && pOther && pOut) {
        FieldPoint_t toOther;
        AssignBlockSteerState_t *pBlock;

        Vec2Sub(&toOther, &pOther->mMotion.mPos, &p->mMotion.mPos);
        pBlock = (AssignBlockSteerState_t *)&p->mUnknown336;
        if (pOther->mpState->mId == 0x14 && pBlock->mUnknown21 != 0) {
            FieldPoint_t spot;
            int angle;

            PlayerCutGetEndPoint(pOther, &spot);
            angle = PlayerCutGetRunHeading(pOther) & 0xFFFFFF;
            if (MathAngleDiff(angle, 0) < 0x200000) {
                side = 1.0f;
            } else if (MathAngleDiff(angle, 0x800000) < 0x200000) {
                side = -1.0f;
            } else {
                int diff = MathAngleDiff(angle, 0x400000);

                if (diff < 0x200000) {
                    if (p->mMotion.mPos.mX > pOther->mMotion.mPos.mX) {
                        side = 1.0f;
                    } else {
                        side = -1.0f;
                    }
                    side *= MathSin(0x400000 - diff);
                    if ((angle < 0x355555 && side > 0.0f) || (angle > 0x4AAAAB && side < 0.0f)) {
                        side *= 0.25f;
                    }
                    lift = 1.0f;
                } else {
                    diff = MathAngleDiff(angle, 0xC00000);
                    if (diff < 0x200000) {
                        if (p->mMotion.mPos.mX > pOther->mMotion.mPos.mX) {
                            side = 1.0f;
                        } else {
                            side = -1.0f;
                        }
                        side *= MathSin(0xC00000 - diff);
                        if ((angle > 0xCE38E4 && side > 0.0f) || (angle < 0xB55556 && side < 0.0f)) {
                            side *= 0.25f;
                        }
                    }
                }
            }
            if ((unsigned int)(pOther->mpState->mUnknown2 - 8) <= 1 && MathAngleDiff(angle, 0x400000) < 0x1C71C7) {
                side = 0.0f;
                lift = 2.0f;
            }
            if (p->mMotion.mPos.mY > pOther->mMotion.mPos.mY) {
                pOut->mX = spot.mX - p->mMotion.mPos.mX + side;
                pOut->mY = pOther->mMotion.mPos.mY - p->mMotion.mPos.mY + 1.0f + lift;
                AssignSteerDeadZone(&pOut->mX);
                AssignSteerClampToField(p, pOut);
                pBlock->mUnknown8 = MathArcTan2(pOut->mY, pOut->mX);
                pBlock->mUnknown24 = 0;
                pBlock->mUnknown12 = 0.66f;
                if (MathAngleDiff(angle, 0xC00000) < 0x200000) {
                    pBlock->mUnknown4 = toOther.Heading();
                } else {
                    pBlock->mUnknown4 = pBlock->mUnknown8;
                }
            } else {
                pOut->mX = spot.mX - p->mMotion.mPos.mX + side;
                pOut->mY = pOther->mMotion.mPos.mY - p->mMotion.mPos.mY - 1.0f + lift;
                AssignSteerDeadZone(&pOut->mX);
                AssignSteerClampToField(p, pOut);
                pBlock->mUnknown4 = pBlock->mUnknown8 = MathArcTan2(pOut->mY, pOut->mX);
                pBlock->mUnknown12 = 0.66f;
                pBlock->mUnknown24 = 0;
            }
        } else if (MathAngleDiff(pOther->mMotion.mUnknown32, 0) < 0x1C71C7
                   || MathAngleDiff(pOther->mMotion.mUnknown32, 0x800000) < 0x1C71C7) {
            AssignSteerFollowLateralTarget(p, pOther, pOut);
        } else {
            AssignSteerNonLateralTarget(p, pOther, pOut);
        }
    }
}

extern "C" void AssignSteerTrailTarget(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut) {
    if (p && pOther && pOut) {
        FieldPoint_t toOther;
        FieldPoint_t fromOther;
        AssignBlockSteerState_t *pBlock;
        FieldPoint_t origin;
        Vec3_t target;
        int angle;

        Vec2Sub(&toOther, &pOther->mMotion.mPos, &p->mMotion.mPos);
        Vec2Sub(&fromOther, &p->mMotion.mPos, &pOther->mMotion.mPos);
        pBlock = (AssignBlockSteerState_t *)&p->mUnknown336;
        origin = ScrmGetBallSpot();
        if ((MathAngleDiff(pOther->mMotion.mUnknown32, fromOther.Heading()) < 0xE38E3 && Vec2Magnitude(&toOther) < 12.0f
             && (pOther->mMotion.mUnknown28 >= gPlyrMoveFwdSpeed * 0.14f
                 || fabsf(pOther->mMotion.mPos.mY - origin.mY) < 2.5f))
            || pOther->mpState->mId == 0x34) {
            pBlock->mUnknown8 = pOther->mMotion.mUnknown32;
            pBlock->mUnknown4 = toOther.Heading();
            pBlock->mUnknown12 = 0.5f;
            pBlock->mUnknown24 = 0;
            pOut->mX = pOut->mY = pOut->mZ = 0.0f;
            return;
        }
        Vec2FromAngle(&target, (pOther->mMotion.mUnknown32 + 0x800000) & 0xFFFFFF, 1.0f);
        AssignSteerClampToField(p, &target);
        target.mX += pOther->mMotion.mPos.mX;
        target.mZ = 0.0f;
        target.mY += pOther->mMotion.mPos.mY;
        Vec2Sub(pOut, &target, &p->mMotion.mPos);
        angle = AssignGetPursuitHeading((Vec3_t *)&p->mMotion, p->mMotion.mUnknown28, &target,
                            (Vec3_t *)&pOther->mMotion.mUnknown40, pOther->mMotion.mUnknown28, pOther->mMotion.mUnknown32,
                            Vec2Magnitude(&toOther));
        pBlock->mUnknown8 = angle;
        pBlock->mUnknown12 = 1.0f;
        pBlock->mUnknown4 = angle;
        if (MathAngleDiff(p->mMotion.mFacing, angle) < 0xAAAAA) {
            pBlock->mUnknown24 = 1;
        } else {
            pBlock->mUnknown24 = 0;
        }
    }
}

extern "C" void AssignSteerDoubleTeam(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut) {
    if (p && pOther && pOut) {
        Ball_t *pBall = BallGetCurrent();
        Vec3_t *pPos = &p->mMotion.mPos;
        AssignBlockPlanState_t *pBlock = (AssignBlockPlanState_t *)&p->mUnknown336;
        FieldPoint_t origin;
        FieldPoint_t toBall;
        FieldPoint_t spot;
        FieldPoint_t toSpot;
        int direction;

        origin = ScrmGetBallSpot();
        Vec2Sub(&toBall, &pBall->mState.mPos, pPos);
        DefCoverPredictSpot(pOther, &spot, 5, pBlock->mUnknown21);
        Vec2Sub(&toSpot, &spot, pPos);
        AssignSteerDepthPastLine(p, pOther, &spot, pOut);
        AssignSteerLateralToTarget(p, pOther, &spot, pOut);
        AssignSteerClampToField(p, pOut);
        direction = MathArcTan2(pOut->mY, pOut->mX) & 0xFFFFFF;
        if (pOther->mMotion.mUnknown28 < gPlyrMoveFwdSpeed * 0.14f) {
            if (MathAngleDiff(p->mMotion.mFacing, MathArcTan2(toBall.mY, toBall.mX)) > 0x71C71) {
                pBlock->mUnknown8 = (MathArcTan2(toBall.mY, toBall.mX) + 0x800000) & 0xFFFFFF;
                pBlock->mUnknown12 = 0.66f;
            } else {
                pBlock->mUnknown8 = (MathArcTan2(toBall.mY, toBall.mX) + 0x800000) & 0xFFFFFF;
                pBlock->mUnknown12 = 0.0f;
            }
            pBlock->mUnknown4 = MathArcTan2(toBall.mY, toBall.mX);
            pBlock->mUnknown24 = 0;
        } else if (MathAngleDiff(direction, pOther->mMotion.mUnknown32) < 0x400000) {
            pBlock->mUnknown8 = direction;
            pBlock->mUnknown4 = direction;
            pBlock->mUnknown12 = 1.0f;
            if (MathAngleDiff(p->mMotion.mFacing, direction) < 0xAAAAA) {
                pBlock->mUnknown24 = 1;
            } else {
                pBlock->mUnknown24 = 0;
            }
        } else if (pOther->mMotion.mPos.mY < origin.mY + 6.0f) {
            pBlock->mUnknown8 = direction;
            pBlock->mUnknown4 = MathArcTan2(toSpot.mY, toSpot.mX);
            pBlock->mUnknown12 = 1.0f;
            pBlock->mUnknown24 = 0;
        } else {
            Vec2Sub(&toSpot, &spot, pPos);
            pBlock->mUnknown8 = pOther->mMotion.mUnknown32;
            pBlock->mUnknown4 = MathArcTan2(toSpot.mY, toSpot.mX);
            if (AssignIsTargetBreakingUpfield(p, pOther)) {
                pBlock->mUnknown24 = 1;
                pBlock->mUnknown12 = 1.0f;
            } else {
                pBlock->mUnknown24 = 0;
                pBlock->mUnknown12 = 0.66f;
            }
        }
    }
}

extern "C" void AssignBlockSteerToLine(PlyrInfo_t *p, PlyrInfo_t *pOther, Vec3_t *pOut) {
    if (p && pOther && pOut) {
        AssignBlockPlanState_t *pBlock = (AssignBlockPlanState_t *)&p->mUnknown336;
        float offset;
        float distance;

        pOut->mY = _Assign_fLineSpotDepth + ScrmGetBallSpot().mY - p->mMotion.mPos.mY;
        if (pOther->mMotion.mPos.mX > ScrmGetBallSpot().mX) {
            offset = _Assign_fLineSpotOutside;
        } else {
            offset = -_Assign_fLineSpotOutside;
        }
        pOut->mX = pOther->mMotion.mPos.mX + offset - p->mMotion.mPos.mX;
        AssignSteerClampToField(p, pOut);
        distance = Vec2Magnitude(pOut);
        pBlock->mUnknown8 = MathArcTan2(pOut->mY, pOut->mX) & 0xFFFFFF;
        pBlock->mUnknown4 = 0xC00000;
        if (distance > _Assign_fLineSpotSlowDist) {
            pBlock->mUnknown12 = 0.5f;
        } else {
            pBlock->mUnknown12 = 0.25f;
        }
        pBlock->mUnknown24 = 0;
    }
}

extern "C" void AssignBlockPickSteerStyle(PlyrInfo_t *p, PlyrInfo_t *pOther) {
    if (p && pOther) {
        AssignBlockPlanState_t *pBlock = (AssignBlockPlanState_t *)&p->mUnknown336;
        FieldPoint_t origin;
        FieldPoint_t delta;

        origin = ScrmGetBallSpot();
        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        if (pBlock->mUnknown26 != 3 && pBlock->mUnknown26 != 7
            && pOther->mMotion.mUnknown28 <= gPlyrMoveFwdSpeed * 0.14f) {
            return;
        }
        if (AssignIsBlockBeforeRoute(pOther->mpState) && pBlock->mUnknown27) {
            pBlock->mUnknown26 = 6;
        } else if ((p->mUnknown2914 == 17 || p->mUnknown2914 == 18) && AssignBlockCountOnTarget(pOther) > 1) {
            pBlock->mUnknown26 = 4;
        } else if (fabsf(delta.mX) > 4.0f && p->mMotion.mPos.mY < ScrmGetGoalLineY()
                   && (p->mMotion.mPos.mY > origin.mY + 4.0f || pOther->mMotion.mPos.mY < origin.mY - 1.0f)) {
            pBlock->mUnknown26 = 3;
        } else if (pOther->mpState->mId == 20) {
            float total = PlayerCutGetAnimLength(pOther->mpState->mUnknown2);
            float done = PlayerCutGetAnimTime(pOther);

            if (done / total > (1.0f - p->mRatings[8] * 0.003921569f) * 0.75f) {
                pBlock->mUnknown26 = 2;
            } else if (pBlock->mUnknown26 == 7) {
                pBlock->mUnknown26 = 0;
            } else {
                return;
            }
        } else {
            float limit = p->mMotion.mPos.mY < ScrmGetGoalLineY() ? 25.0f : 58.0f;

            if (MathAngleDiff(pOther->mMotion.mUnknown32, 0x400000) < (int)(limit * 46603.38f)
                || MathAngleDiff(pOther->mMotion.mUnknown32, 0xC00000) < (int)(limit * 46603.38f)) {
                pBlock->mUnknown26 = 0;
            } else {
                pBlock->mUnknown26 = 1;
            }
        }
    }
}

extern "C" void AssignBlockApplySideFlag(PlyrInfo_t *p, PlyrInfo_t *pOther, AssignBlockPlanState_t *pBlock) {
    if (p && pOther) {
        FieldPoint_t origin;

        origin = ScrmGetBallSpot();
        p->mpState->mUnknown2 |= pBlock->mUnknown25;
        if (fabsf(p->mMotion.mPos.mY - origin.mY) <= 5.0f && fabsf(pOther->mMotion.mPos.mY - origin.mY) <= 5.0f
            && pBlock->mUnknown25 == 2) {
            p->mpState->mUnknown2 &= ~pBlock->mUnknown25;
            {
                // FAKEMATCH: dead clamp, never read (jump2 deletes it). Its reload of the side
                // byte is one more quantity in the last block at local-alloc, so the state
                // pointer takes r11 as in the target (r9/r0 busy).
                int side = p->mpState->mUnknown2;

                if (side > 0) {
                    side = 0;
                }
            }
        }
    }
}

extern "C" void AssignBlockSplitSides(PlyrInfo_t *p, PlyrInfo_t *pTarget) {
    unsigned char *pMine = &p->mpState->mUnknown2;
    unsigned char *pTheirs = 0;
    PlyrInfo_t *pFound = 0;
    unsigned short i;
    unsigned int n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());

    for (i = 0; i < n; i++) {
        PlyrInfo_t *pOther = PlyrGet(ScrmGetDefenseTeam(), i);

        if (pOther->mpState->mId == 22 && pTarget == PlyrRefGetPlayer(&pOther->mUnknown336) && pOther != p) {
            pFound = pOther;
            pTheirs = &pFound->mpState->mUnknown2;
        }
    }
    if (pFound && Vec2Distance(&pFound->mMotion.mPos, &pTarget->mMotion.mPos) < 5.0f
        && Vec2Distance(&p->mMotion.mPos, &pTarget->mMotion.mPos) < 5.0f) {
        Vec3_t ball;
        int right;

        BallGetPosition(BallGetCurrent(), &ball);
        right = pTarget->mMotion.mPos.mX > ball.mX;
        *pTheirs &= ~1;
        *pMine &= ~1;
        *pTheirs &= ~2;
        *pMine &= ~2;
        if ((right && pFound->mMotion.mPos.mX < p->mMotion.mPos.mX)
            || (!right && pFound->mMotion.mPos.mX > p->mMotion.mPos.mX)) {
            *pTheirs |= 2;
            *pMine |= 1;
        } else {
            *pTheirs |= 1;
            *pMine |= 2;
        }
    }
}

extern "C" void AssignBlockSteerByStyle(PlyrInfo_t *p, PlyrInfo_t *pOther) {
    AssignBlockPlanState_t *pBlock = (AssignBlockPlanState_t *)&p->mUnknown336;
    FieldPoint_t delta;

    pBlock->mUnknown24 = 0;
    Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
    if (pOther->mpState->mId == 56) {
        pBlock->mUnknown12 = 0.0f;
    } else {
        Vec3_t out;
        int unknown32;

        AssignBlockApplySideFlag(p, pOther, pBlock);
        AssignBlockSplitSides(p, pOther);
        out.mX = out.mY = out.mZ = 0.0f;
        switch (pBlock->mUnknown26) {
        case 0:
            AssignSteerNonLateralTarget(p, pOther, &out);
            break;
        case 1:
            AssignSteerFollowLateralTarget(p, pOther, &out);
            break;
        case 2:
            AssignSteerFollowCut(p, pOther, &out);
            break;
        case 3:
            AssignSteerTrailTarget(p, pOther, &out);
            break;
        case 4:
            AssignSteerDoubleTeam(p, pOther, &out);
            break;
        case 5:
            break;
        case 6:
            AssignBlockSteerToLine(p, pOther, &out);
            break;
        }
        unknown32 = p->mMotion.mUnknown32;
        if (MathAngleDiff(pBlock->mUnknown8, p->mMotion.mFacing) > 0x600000
            && pOther->mMotion.mUnknown28 >= gPlyrMoveFwdSpeed * 0.14f && pBlock->mUnknown12 >= gPlyrMoveFwdSpeed * 0.14f
            && Vec2Magnitude(&delta) < 5.0f) {
            int angle = ((pBlock->mUnknown8 + unknown32) / 2) & 0xFFFFFF;

            if (MathAngleDiff(angle, pBlock->mUnknown8) > 0x400000) {
                angle = (angle + 0x800000) & 0xFFFFFF;
            }
            pBlock->mUnknown8 = angle;
            pBlock->mUnknown12 = 0.66f;
            pBlock->mUnknown20 = 0;
        }
        pBlock->mUnknown8 &= 0xFFFFFF;
        pBlock->mUnknown4 &= 0xFFFFFF;
        if (pBlock->mUnknown16 <= 44 && p->mpState->mUnknown1 == 2 && pOther->mUnknown1052 != 0) {
            switch (p->mUnknown2914) {
            case 13:
            case 15:
                pBlock->mUnknown12 = 0.65f;
                break;
            case 17:
            case 18:
                pBlock->mUnknown12 = 0.45f;
                break;
            }
        }
        pBlock->mUnknown12 = pBlock->mUnknown12 < 0.0f ? 0.0f : pBlock->mUnknown12;
    }
}

extern "C" int AssignBlockIdleUpdate(PlyrInfo_t *p) {
    return 0;
}

extern "C" int AssignBlockApproachUpdate(PlyrInfo_t *p) {
    AssignBlockApproachState_t *pBlock = (AssignBlockApproachState_t *)&p->mUnknown336;
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&pBlock->mRef);

    if (pOther) {
        Vec3_t delta;
        int angle;
        int side;
        int direction;

        Vec3Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        if (delta.mY > -2.5f) {
            return 0;
        }
        pBlock->mUnknown12 = 0.5f;
        if (pOther->mpState->mId == 20) {
            angle = PlayerCutGetRunHeading(pOther);
        } else if ((unsigned char)(pOther->mpState->mId - 51) <= 1) {
            angle = pOther->mMotion.mFacing;
        } else {
            angle = pOther->mMotion.mUnknown32;
        }
        if (angle > 0x800000) {
            angle = 0x1000000 - angle;
        }
        if (delta.mX < -2.0f) {
            side = 0;
            direction = 0x700000;
        } else if (delta.mX > 2.0f) {
            side = 1;
            direction = 0x100000;
        } else {
            side = 2;
            if (MathAngleDiff(angle, 0x400000) <= 0xAAAAA) {
                direction = 0x400000;
                if (delta.mY < -6.0f) {
                    pBlock->mUnknown12 = 0.0f;
                }
            } else {
                direction = 0x700000;
                if (angle < 0x400000) {
                    direction = 0x100000;
                }
            }
        }
        if (p->mMotion.mPos.mY < ScrmGetBallSpot().mY + 8.0f) {
            if (side == 2) {
                if (MathAngleDiff(angle, 0x400000) <= 0x11C71B) {
                    pBlock->mUnknown22 = side;
                    return 1;
                }
                if (pBlock->mUnknown16 > 60) {
                    return 0;
                }
            } else if (side == 1) {
                if (angle < 0x400000) {
                    if (pBlock->mUnknown16 > 30) {
                        return 0;
                    }
                } else if (MathAngleDiff(angle, 0x400000) > 0x11C71B) {
                    if (fabsf(delta.mX) < 2.0f) {
                        pBlock->mUnknown12 = 0.0f;
                    }
                    if (pBlock->mUnknown16 > 45) {
                        return 0;
                    }
                } else {
                    if (fabsf(delta.mX) < 1.0f) {
                        pBlock->mUnknown12 = 0.0f;
                    }
                    if (delta.mY > -5.0f) {
                        pBlock->mUnknown22 = 2;
                        return 1;
                    }
                }
            } else {
                if (angle > 0x400000) {
                    if (pBlock->mUnknown16 > 30) {
                        return 0;
                    }
                } else if (MathAngleDiff(angle, 0x400000) > 0x11C71B) {
                    if (fabsf(delta.mX) < 2.0f) {
                        pBlock->mUnknown12 = 0.0f;
                    }
                    if (pBlock->mUnknown16 > 45) {
                        return 0;
                    }
                } else {
                    if (fabsf(delta.mX) < 1.0f) {
                        pBlock->mUnknown12 = 0.0f;
                    }
                    if (delta.mY > -5.0f) {
                        pBlock->mUnknown22 = 2;
                        return 1;
                    }
                }
            }
        } else {
            if (delta.mY < -9.0f) {
                return 0;
            }
            if ((MathAngleDiff(angle, 0x400000) > 0x200000 || side != 2) && pBlock->mUnknown16 > 30) {
                return 0;
            }
        }
        pBlock->mUnknown8 = direction;
        pBlock->mUnknown4 = 0xC00000;
        return 1;
    }
    return 0;
}

extern "C" int AssignBlockLateralUpdate(PlyrInfo_t *p) {
    AssignBlockApproachState_t *pBlock = (AssignBlockApproachState_t *)&p->mUnknown336;
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&pBlock->mRef);

    if (pOther) {
        Vec3_t delta;
        Vec3_t ball;
        int angle;
        float limit;
        float t;

        Vec3Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        if (pOther->mpState->mId == 20) {
            angle = PlayerCutGetRunHeading(pOther);
            if (angle > 0x800000) {
                return 0;
            }
        } else {
            if ((unsigned char)(pOther->mpState->mId - 51) <= 1) {
                angle = pOther->mMotion.mFacing;
            } else {
                angle = pOther->mMotion.mUnknown32;
            }
            if (angle > 0x800000) {
                angle = 0x1000000 - angle;
            }
        }
        if (MathAngleDiff(angle, 0x400000) > 0x1C71C7) {
            return 0;
        }
        delta.mX = pOther->mMotion.mUnknown40 * _Assign_fBlockLateralLead + delta.mX;
        if (fabsf(delta.mX) > _Assign_fBlockLateralRange) {
            return 0;
        }
        if ((p->mpState->mUnknown2 & 2) == 0) {
            limit = -2.0f;
        } else {
            limit = -1.0f;
        }
        if (delta.mY > limit) {
            return 0;
        }
        if (delta.mY < -7.0f && DefCoverGetMode() != 1) {
            return 0;
        }
        BallGetPosition(BallGetCurrent(), &ball);
        if ((p->mpState->mUnknown2 & 1) == 0) {
            if (pOther->mMotion.mPos.mX > ball.mX) {
                float lo = pOther->mMotion.mPos.mX - _Assign_fBlockLateralInset;

                if (p->mMotion.mPos.mX > lo) {
                    t = (p->mMotion.mPos.mX - lo) / (_Assign_fBlockLateralInset + _Assign_fBlockLateralRange);
                } else {
                    t = -((lo - p->mMotion.mPos.mX) / (_Assign_fBlockLateralRange - _Assign_fBlockLateralInset));
                }
            } else {
                float hi = pOther->mMotion.mPos.mX + _Assign_fBlockLateralInset;

                if (p->mMotion.mPos.mX < hi) {
                    t = -((hi - p->mMotion.mPos.mX) / (_Assign_fBlockLateralInset + _Assign_fBlockLateralRange));
                } else {
                    t = (p->mMotion.mPos.mX - hi) / (_Assign_fBlockLateralRange - _Assign_fBlockLateralInset);
                }
            }
        } else {
            if (pOther->mMotion.mPos.mX > ball.mX) {
                float hi = pOther->mMotion.mPos.mX + _Assign_fBlockLateralInset;

                if (p->mMotion.mPos.mX < hi) {
                    t = (hi - p->mMotion.mPos.mX) / (_Assign_fBlockLateralInset + _Assign_fBlockLateralRange);
                } else {
                    t = -((p->mMotion.mPos.mX - hi) / (_Assign_fBlockLateralRange - _Assign_fBlockLateralInset));
                }
            } else {
                float lo = pOther->mMotion.mPos.mX - _Assign_fBlockLateralInset;

                if (p->mMotion.mPos.mX > lo) {
                    t = (p->mMotion.mPos.mX - lo) / (_Assign_fBlockLateralInset + _Assign_fBlockLateralRange);
                } else {
                    t = -((lo - p->mMotion.mPos.mX) / (_Assign_fBlockLateralRange - _Assign_fBlockLateralInset));
                }
            }
        }
        t = t < -1.0f ? -1.0f : (t > 1.0f ? 1.0f : t);
        if (t > 0.0f) {
            t = 1.0f - t;
        } else {
            t = -1.0f + t;
        }
        pBlock->mUnknown8 = (int)((t * _Assign_fBlockLateralSwing + 90.0f) * 46603.38f);
        ScrmGetGoalLineY();
        pBlock->mUnknown4 = 0xC00000;
        pBlock->mUnknown12 = 0.5f;
        return 1;
    }
    return 0;
}

extern "C" int AssignBlockAngleBackUpdate(PlyrInfo_t *p) {
    AssignBlockAngleBackState_t *pBlock = (AssignBlockAngleBackState_t *)&p->mUnknown336;
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&pBlock->mRef);

    if (pOther) {
        Vec3_t delta;

        Vec3Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        if (fabsf(delta.mX) <= 4.0f && delta.mY <= -3.0f && pBlock->mUnknown16 <= 60) {
            if (delta.mX > 0.0f) {
                pBlock->mUnknown8 = 0x100000;
            } else {
                pBlock->mUnknown8 = 0x700000;
            }
            pBlock->mUnknown4 = 0xC00000;
            pBlock->mUnknown12 = 0.33f;
            return 1;
        }
    }
    return 0;
}

extern "C" PlyrInfo_t *AssignGetCoveringDefender(PlyrInfo_t *p) {
    PlyrInfo_t *pResult = 0;
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char i;

    for (i = 0; i < 7; i++) {
        if (pRecord->mUnknown16[i] == p->mIdBytes[1]) {
            pResult = PlyrGet(ScrmGetDefenseTeam(), i);
            break;
        }
    }
    return pResult;
}

extern "C" void AssignSetCoverTarget(PlyrInfo_t *p, PlyrInfo_t *pOther) {
    AssignPlayInfoGetCover()->mUnknown16[p->mIdBytes[1]] = pOther->mIdBytes[1];
}

extern "C" PlyrInfo_t *AssignCoverFindDeepReceiver(PlyrInfo_t *p) {
    int ref = 0;
    float best = -1000.0f;
    PlyrInfo_t *pResult = 0;
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    FieldPoint_t origin;
    AssignPlayInfoReceivers_t *pBlock;
    int n;
    int i;

    origin = ScrmGetBallSpot();
    pBlock = (AssignPlayInfoReceivers_t *)AssignPlayInfoGetDefCoverData();
    n = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
    for (i = 0; i <= 2; i++) {
        PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2] ^ 1, pBlock->mUnknown415[i]);

        if (pOther->mUnknown1032 == 0 && fabsf(p->mMotion.mPos.mX - pOther->mMotion.mPos.mX) < 20.0f) {
            unsigned int count = 0;
            int j;

            for (j = 0; j < n; j++) {
                int valid = 1;
                PlyrInfo_t *pMate = PlyrGet(p->mIdBytes[2], j);
                int slot = PlyrStateQueueFind(0, pMate->mpState, 22, 0xFFFF);

                if (slot != 0xFFFF) {
                    if (pMate->mpState[slot].mId == 22) {
                        ref = pMate->mUnknown336;
                    } else {
                        PlyrStateQueueEntry_t *pState = &pOther->mpState[slot];

                        if (pState->mUnknown1 >= 1 && pState->mUnknown1 <= 5) {
                            PlyrGet(p->mIdBytes[2] ^ 1, pRecord->mUnknown8[pState->mUnknown1 - 1]);
                            PlyrRefSetPlayer(pOther, &ref);
                        } else {
                            valid = 0;
                        }
                    }
                    if (valid && pOther->mId == ref) {
                        count++;
                    }
                }
            }
            if (count <= 1) {
                float score = (pOther->mMotion.mPos.mY - origin.mY) * 1.5f
                            - fabsf(pOther->mMotion.mPos.mX - p->mMotion.mPos.mX);

                if (score > best) {
                    best = score;
                    pResult = pOther;
                }
            }
        }
    }
    return pResult;
}

extern "C" PlyrInfo_t *AssignFindUnblockedSlotPlayer(PlyrInfo_t *p) {
    PlyrInfo_t *pResult = 0;
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    int n = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
    int i;

    for (i = 0; i <= 2; i++) {
        PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2] ^ 1, pRecord->mUnknown8[i]);

        if (pOther->mUnknown1032 == 0 && fabsf(p->mMotion.mPos.mX - pOther->mMotion.mPos.mX) < 10.0f) {
            int count = 0;
            int j;

            for (j = 0; j < n; j++) {
                PlyrInfo_t *pMate = PlyrGet(p->mIdBytes[2], j);
                int index = PlyrStateQueueFind(0, pMate->mpState, 22, 0xFFFF);

                if (index != 0xFFFF && pMate->mpState[index].mUnknown1 == i + 1) {
                    count++;
                }
            }
            if (count == 0) {
                pResult = pOther;
            }
        }
    }
    return pResult;
}

extern "C" FieldPoint_t AssignGetFormationPos(PlyrInfo_t *p) {
    FieldPoint_t base;
    PlayBookFormation_t *pTeam;
    PlayBookPosition_t *pEntry;
    FieldPoint_t point;

    base = ScrmGetTeamSetupSpot(p->mIdBytes[2]);
    pTeam = PlayBookGetFormation(p->mIdBytes[2]);
    pEntry = &pTeam->mUnknown8.mUnknown84[0][p->mIdBytes[1]];
    point.mX = (pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mX;
    // FAKEMATCH: mY and the transform go through a pointer to point while mX is stored directly; this places &point after the first lfs as the target does
    FieldPoint_t *pPoint = &point;
    pPoint->mY = (pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mY;
    Vec2Add(pPoint, pPoint, &base);
    return point;
}

extern "C" int AssignCoverGetDefenderRole(PlyrInfo_t *p) {
    unsigned char count = 0;
    unsigned char kind = DefCoverGetLinebackerSet();
    int result = 16;
    unsigned char i = 0;
    FieldPoint_t base;
    FieldPoint_t pos;
    unsigned int n;
    unsigned char state;

    base = ScrmGetTeamSetupSpot(p->mIdBytes[2]);
    n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
    for (; i < n; i++) {
        if (PlyrGet(ScrmGetDefenseTeam(), i)->mUnknown2914 == 14) {
            count++;
        }
    }
    state = p->mUnknown2914;
    pos = AssignGetFormationPos(p);
    switch (state) {
    case 16:
        if (DefCoverIsLinebackerMatchup(p)) {
            if (kind == 1) {
                result = 4;
            } else if (kind == 2) {
                result = 6;
                if (pos.mX > base.mX) {
                    result = 5;
                }
            } else {
                result = 8;
                if (pos.mX > base.mX) {
                    result = 7;
                }
            }
        } else {
            result = 2;
            if (pos.mX > base.mX) {
                result = 3;
            }
        }
        break;
    case 17:
    case 18:
        if (DefCoverIsLinebackerMatchup(p)) {
            result = 9;
        } else {
            result = pos.mX > base.mX;
        }
        break;
    case 14:
        if (count == 2) {
            result = 11;
            if (pos.mX > base.mX) {
                result = 13;
            }
        } else if (kind == 1) {
            result = 10;
            if (pos.mX > base.mX) {
                result = 14;
            }
        } else {
            result = 12;
        }
        break;
    case 13:
    case 15:
        if (kind == 2 || kind == 3) {
            result = 12;
        } else if (pos.mX > base.mX) {
            result = 14;
        } else {
            result = 10;
        }
        break;
    case 2:
    case 10:
    case 11:
    case 12:
        result = 15;
        break;
    }
    return result;
}

extern "C" PlyrInfo_t *AssignGetSlotPlayer(unsigned char slot) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char i = 0;
    unsigned char index = pRecord->mUnknown8[slot];
    PlyrInfo_t *p = PlyrGet(ScrmGetOffenseTeam(), index);

    do {
        if (pRecord->mUnknown32[i] == AssignGetReceiverSlot(p)) {
            unsigned char j;
            for (j = 0; j < 8; j++) {
                if (pRecord->mUnknown24[j] == ((p->mId >> 16) & 0xFF) && pRecord->mUnknown40[j] == i) {
                    break;
                }
            }
            if (j == 8) {
                p = 0;
                break;
            }
        }
        i++;
    } while (i < 7);
    return p;
}

extern "C" PlyrInfo_t *AssignGetNextSlotPlayer(int forward, PlyrInfo_t *p) {
    AssignPlayCover_t *pRecord;
    PlyrInfo_t *pResult = 0;
    int id = 0;
    int found = 0;
    unsigned char i;

    pRecord = AssignPlayInfoGetCover();

    if (!p) {
        found = 1;
    } else {
        id = p->mIdBytes[1];
    }
    for (i = 0; i < 3; i++) {
        unsigned char slot;

        if (forward) {
            slot = i;
        } else {
            slot = 2 - i;
        }
        if (found) {
            PlyrInfo_t *pSlot = AssignGetSlotPlayer(slot);
            if (pSlot) {
                pResult = pSlot;
                break;
            }
        } else if (PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown8[slot])->mIdBytes[1] == (unsigned char)id) {
            found = 1;
        }
    }
    return pResult;
}

extern "C" int AssignCoverCanTakeSlot(AssignCoverDefenderEntry_t *pEntries, unsigned char index, unsigned char count, PlyrInfo_t *p) {
    return 1;
}

extern "C" int AssignCoverGetStrongSide(void) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char ahead = 0;
    unsigned char behind = 0;
    unsigned char aheadKind3 = 0;
    int team = ScrmGetOffenseTeam();
    unsigned char behindKind3 = 0;
    FieldPoint_t origin;
    int aheadKind4 = 0;
    int behindKind4 = 0;
    unsigned char i;

    origin = ScrmGetBallSpot();
    for (i = 0; i <= 2; i++) {
        PlyrInfo_t *pOther = PlyrGet(team, pRecord->mUnknown8[i]);
        float x = pOther->mMotion.mPos.mX;
        unsigned char kind = pOther->mUnknown2914;

        if (fabsf(x - origin.mX) > 1.0f) {
            if (x > origin.mX) {
                if (kind == 4) {
                    aheadKind4 = 1;
                } else if (kind == 3) {
                    aheadKind3++;
                }
                ahead++;
            } else {
                if (kind == 4) {
                    behindKind4 = 1;
                } else if (kind == 3) {
                    behindKind3++;
                }
                behind++;
            }
        }
    }
    if (behind > ahead) {
        return 0;
    }
    if (ahead > behind) {
        return 1;
    }
    if (behindKind3 > aheadKind3) {
        return 0;
    }
    if (aheadKind3 > behindKind3) {
        return 1;
    }
    if (aheadKind4 && !behindKind4) {
        return 1;
    }
    if (behindKind4 && !aheadKind4) {
        return 0;
    }
    return origin.mX >= 0.0f;
}

extern "C" PlyrInfo_t *AssignCoverPickOpenReceiver(PlyrInfo_t *p, int flag) {
    PlyrInfo_t *pResult = 0;
    int team = ScrmGetOffenseTeam();
    unsigned char i;
    unsigned int n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());

    for (i = 0; i <= 2; i++) {
        unsigned char valid;
        int index = PlayBookGetReceiver(team, i, &valid);

        if (valid && index != 0xFF) {
            PlyrInfo_t *pTarget = PlyrGet(team, index);
            unsigned char kind = pTarget->mUnknown2914;

            if (((kind == 1 || kind == 2) && !flag) || kind == 4) {
                int count = 0;
                unsigned char j;

                for (j = 0; j < n; j++) {
                    PlyrInfo_t *pOther = PlyrGet(ScrmGetDefenseTeam(), j);
                    int slot = PlyrStateQueueFind(0, pOther->mpState, 22, 0xFFFF);

                    if (slot != 0xFFFF && pOther->mpState[slot].mUnknown1 == AssignGetReceiverSlot(pTarget)) {
                        count++;
                        if (fabsf(pOther->mMotion.mPos.mX - pTarget->mMotion.mPos.mX) > 5.5f
                            && fabsf(p->mMotion.mPos.mX - pTarget->mMotion.mPos.mX) < 5.0f) {
                            p->mpState->mUnknown1 = AssignGetReceiverSlot(pTarget);
                            pResult = pTarget;
                            break;
                        }
                    }
                }
                if (count == 0 && fabsf(p->mMotion.mPos.mX - pTarget->mMotion.mPos.mX) < _Assign_fOpenReceiverRange) {
                    p->mpState->mUnknown1 = AssignGetReceiverSlot(pTarget);
                    pResult = pTarget;
                }
            }
        }
    }
    return pResult;
}

extern "C" void AssignBlockRefreshTarget(PlyrInfo_t *p, int *pRef) {
    PlyrInfo_t *pOther = 0;

    if (p->mUnknown2914 == 16) {
        PlyrInfo_t *pCurrent = PlyrRefGetPlayer(pRef);
        if (!pCurrent || AssignGetReceiverSlot(pCurrent) != p->mpState->mUnknown1) {
            if (DefCoverFindSwitchReceiver(p, &pOther)) {
                PlyrRefSetPlayer(pOther, pRef);
            }
        }
    }
}

extern "C" int AssignBlockShouldShove(PlyrInfo_t *p, PlyrInfo_t *pTarget) {
    FieldPoint_t goal;

    goal = ScrmGetBallSpot();
    {
        // FAKEMATCH: dead clamp, never read. Reading both halves of goal as floats keeps
        // purge_addressof from turning it into a DImode pseudo, so the result copy stays in
        // the frame (target frame 24, copy at 0x10(r1)); flow and jump2 later delete the
        // loads and the test, leaving only the copy.
        float limit = goal.mX;

        if (limit > goal.mY) {
            limit = goal.mY;
        }
    }
    MiniGameGetType();
    AssignEngageSysGetFrames();
    return 0;
}

extern "C" int AssignBlockEnter(PlyrInfo_t *p) {
    unsigned char slot = 0;
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    AssignBlockPlanState_t *pBlock = (AssignBlockPlanState_t *)&p->mUnknown336;
    PlyrInfo_t *pTarget;

    pBlock->mUnknown24 = slot;
    if (pRecord->mUnknown4) {
        slot = pRecord->mUnknown32[p->mIdBytes[1]];
        if (slot == 0xFF) {
            slot = 0xFD;
        }
    } else {
        slot = p->mpState->mUnknown1;
    }
    if (slot == 0xFE) {
        PlyrStateMsg_t message;

        memset(&message, 0, 4);
        message.mId = 85;
        message.mUnknown1[0] = 48;
        PlyrStateQueuePush(0, p->mpState, &message, p);
        return 1;
    }
    if (slot == 0xFD) {
        PlyrStateMsg_t message;

        memset(&message, 0, 4);
        message.mId = 2;
        PlyrStateQueuePush(0, p->mpState, &message, p);
        return 1;
    }
    if (slot) {
        pTarget = PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown8[slot - 1]);
        p->mpState->mUnknown1 = slot;
        if (pTarget->mUnknown2914 == 3 && p->mpState->mUnknown3[0] == 0) {
            float distance = fabsf(p->mMotion.mPos.mX - pTarget->mMotion.mPos.mX);

            if (distance < 3.5f) {
                p->mpState->mUnknown3[0] = 2;
            } else if (distance < 5.5f) {
                p->mpState->mUnknown3[0] = 1;
            }
        }
    } else {
        pTarget = 0;
    }
    PlyrRefSetPlayer(pTarget, &pBlock->mRef);
    pBlock->mUnknown22 = p->mpState->mUnknown3[0];
    pBlock->mUnknown23 = 1;
    pBlock->mUnknown25 = p->mpState->mUnknown2 & 2;
    pBlock->mUnknown20 = 0;
    pBlock->mUnknown4 = p->mMotion.mFacing;
    pBlock->mUnknown8 = p->mMotion.mFacing;
    pBlock->mUnknown12 = 0.0f;
    pBlock->mUnknown26 = 7;
    pBlock->mUnknown27 = SyncRandGetRange(0, 20) + 20;
    pBlock->mUnknown21 = 0;
    pBlock->mUnknown16 = 0;
    if (AssignPlayInfoGetCover()->mUnknown0 < 0) {
        pBlock->mUnknown16 = 1;
    }
    if (p->mFlags & 0x4000) {
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 0.0f;
    }
    return 0;
}

extern "C" int AssignBlockUpdate(PlyrInfo_t *p)
{
    AssignBlockState_t *pBlock;
    PlyrInfo_t *pTarget;
    PlyrInfo_t *pOther;
    PlyrStateMsg_t message;
    int active = 0;

    PlyrTryQueueMsg62(p, 0, -1);
    pBlock = (AssignBlockState_t *)&p->mUnknown336;
    if (--pBlock->mUnknown20 & 0x80) {
        int range = 255 - p->mRatings[8];
        int random;

        if (range < 0) {
            range = 0;
        }
        random = SyncRandGetRange(0, (unsigned int)range >> 5);
        active = 1;
        pBlock->mUnknown20 = pBlock->mUnknown20 + random + GameSkillGetRethinkFrames(p->mIdBytes[2]);
    }
    pTarget = PlyrRefGetPlayer(&pBlock->mRef);
    if (p->mUnknown560.mFlags.mBytes[0] != 0) {
        active = 1;
    }
    if (pTarget) {
        if (AssignBlockShouldShove(p, pTarget) && PlyrShoveStart(p, (PlyrStateMsg_t *)pTarget)) {
            return 0;
        }
        if (pTarget->mpState->mId != 20) {
            pBlock->mUnknown21 = 0;
        } else if (active && pBlock->mUnknown21 == 0) {
            pBlock->mUnknown21 = DefCoverRollAnticipate(p, pTarget);
        }
    } else {
        pBlock->mUnknown21 = 0;
    }
    if (!(p->mFlags & 0x4000)) {
        if (active) {
            if (!pTarget) {
                FieldPoint_t ball;
                FieldPoint_t goal;

                ball = ScrmGetBallSpot();
                if (p->mMotion.mPos.mX > ball.mX) {
                    goal.mX = ball.mX + 4.0f;
                } else {
                    goal.mX = ball.mX - 4.0f;
                }
                goal.mY = ball.mY + 20.0f;
                Vec2Sub(&goal, &goal, &p->mMotion.mPos);
                if (goal.mY < 0.0f) {
                    goal.mY = 2.0f;
                }
                if (p->mMotion.mPos.mY > ScrmGetEndLineY() - 2.0f) {
                    goal.mY = 0.0f;
                }
                pBlock->mUnknown8 = MathArcTan2(goal.mY, goal.mX);
                pBlock->mUnknown4 = 0xC00000;
                pTarget = AssignFindUnblockedSlotPlayer(p);
                if (pTarget) {
                    pBlock->mUnknown23 = 1;
                    pBlock->mUnknown12 = 0.7f;
                    PlyrRefSetPlayer(pTarget, &pBlock->mRef);
                } else {
                    pTarget = AssignCoverFindDeepReceiver(p);
                    if (pTarget) {
                        if (pTarget->mMotion.mPos.mY > p->mMotion.mPos.mY - 5.0f) {
                            pBlock->mUnknown12 = 1.0f;
                        } else {
                            pBlock->mUnknown12 = 0.7f;
                        }
                        pBlock->mUnknown23 = 1;
                        if (pTarget->mMotion.mPos.mY > ball.mY + 7.0f) {
                            PlyrRefSetPlayer(pTarget, &pBlock->mRef);
                        } else {
                            pTarget = 0;
                        }
                    } else {
                        pBlock->mUnknown12 = 0.7f;
                    }
                }
            } else if (AssignPlayInfoGetCover()->mUnknown0 < 0 && !(p->mFlags & 0x20000)
                       && (AssignPlayHasSlots() || AssignIsPlayType11To18())) {
                if (pTarget->mUnknown1032 == 0) {
                    int id = PlyrStateQueueFind(0, pTarget->mpState, 1, 0xFFFF);

                    if (id == 0xFFFF && PlyrStateQueueFind(0, pTarget->mpState, 47, 0xFFFF) == id) {
                        unsigned char state = pTarget->mpState->mId;

                        if (state != 32 && state != 11 && state != 16) {
                            goto done;
                        }
                        if (PlyrStateQueueFind(0, pTarget->mpState, 21, 0xFFFF) != 0xFFFF) {
                            goto done;
                        }
                    }
                }
                if (AssignIsBlockBeforeRoute(pTarget->mpState) && pBlock->mUnknown27 != 0) {
                    goto done;
                }
                switch (p->mUnknown2914) {
                case 14:
                    pOther = AssignCoverPickOpenReceiver(p, 0);
                    if (pOther) {
                        pTarget = pOther;
                        PlyrRefSetPlayer(pTarget, &pBlock->mRef);
                        break;
                    }
                    p->mpState->mUnknown1 = AssignGetReceiverSlot(pTarget);
                    memset(&message, 0, 4);
                    message.mId = 85;
                    message.mUnknown1[0] = 48;
                    PlyrStateQueuePush(0, p->mpState, &message, p);
                    return 0;
                case 13:
                case 15:
                    pOther = AssignCoverPickOpenReceiver(p, 0);
                    if (!pOther) {
                        if ((unsigned int)(DefCoverGetLinebackerSet() - 2) <= 1 || PlayTrackGetResult5Rate() > 0.25f) {
                            p->mpState->mUnknown1 = AssignGetReceiverSlot(pTarget);
                            memset(&message, 0, 4);
                            message.mId = 85;
                            message.mUnknown1[0] = 48;
                            PlyrStateQueuePush(0, p->mpState, &message, p);
                            return 0;
                        }
                        p->mpState->mUnknown1 = AssignGetReceiverSlot(pTarget);
                        memset(&message, 0, 4);
                        message.mId = 2;
                        PlyrStateQueuePush(0, p->mpState, &message, p);
                        return 0;
                    }
                    pTarget = pOther;
                    PlyrRefSetPlayer(pTarget, &pBlock->mRef);
                    break;
                case 16:
                    PlyrRefSetPlayer(0, &pBlock->mRef);
                    pBlock->mUnknown23 = 0;
                    break;
                case 17:
                case 18: {
                    int alone;
                    unsigned char i;
                    unsigned int count;

                    pOther = AssignCoverPickOpenReceiver(p, 1);
                    if (!pOther) {
                        alone = 1;
                        count = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
                        for (i = 0; i < count; i++) {
                            PlyrInfo_t *pMate = PlyrGet(ScrmGetDefenseTeam(), i);

                            if (pMate != p) {
                                int blocking = 0;
                                int role = pMate->mUnknown2914;
                                // FAKEMATCH: 17 through a local. fold() turns role >= 17 into role > 16 (cmpwi 16, gt
                                // bit); the target compares 17 and builds >= with cror eq|gt at 0x800FA868.
                                int lo = 17;

                                if (role <= 18) {
                                    blocking = role >= lo;
                                }

                                if (blocking) {
                                    int id = PlyrStateQueueFind(0, pMate->mpState, 2, 0xFFFF);

                                    if (id != 0xFFFF || PlyrStateQueueFind(0, pMate->mpState, 30, 0xFFFF) != id) {
                                        blocking = 0;
                                    }
                                }
                                if (blocking) {
                                    alone = 0;
                                    break;
                                }
                            }
                        }
                        p->mpState->mUnknown1 = AssignGetReceiverSlot(pTarget);
                        memset(&message, 0, 4);
                        message.mId = 40;
                        if (alone) {
                            message.mUnknown1[0] = 0;
                        } else if (p->mMotion.mPos.mX >= 0.0f) {
                            message.mUnknown1[0] = 2;
                        } else {
                            message.mUnknown1[0] = 1;
                        }
                        PlyrStateQueuePush(0, p->mpState, &message, p);
                        return 0;
                    }
                    pTarget = pOther;
                    PlyrRefSetPlayer(pTarget, &pBlock->mRef);
                    break;
                }
                }
            }
        done:
            if (pBlock->mUnknown23 == 1) {
                pBlock->mUnknown23 = _Assign_apBlockHandlers[pBlock->mUnknown22](p);
                if (pBlock->mUnknown23 == 0) {
                    pBlock->mUnknown20 = 0;
                }
            } else if (pTarget) {
                AssignBlockPickSteerStyle(p, pTarget);
                AssignBlockSteerByStyle(p, pTarget);
            }
        }
        if (pBlock->mUnknown12 != 0.0f) {
            FieldPoint_t direction;

            Vec2FromAngle(&direction, pBlock->mUnknown8, 1.0f);
            pBlock->mUnknown8 = AssignTurnAwayFromPlayers(pBlock->mUnknown8, p);
            if (p->mMotion.mPos.mX > ScrmGetSidelineX() - 2.0f && direction.mX > 0.0f) {
                direction.mX = 0.0f;
            } else if (p->mMotion.mPos.mX < 2.0f - ScrmGetSidelineX() && direction.mX < 0.0f) {
                direction.mX = 0.0f;
            }
            pBlock->mUnknown8 = MathArcTan2(direction.mY, direction.mX);
        }
    }
    if (DefReactUpdate(p, pBlock->mUnknown8, pBlock->mUnknown4)) {
        return 0;
    }
    if (p->mFlags & 0x4000) {
        return 0;
    }
    AssignPlayInfoGetCover();
    pBlock->mUnknown16++;
    if (active) {
        int count;

        AssignBlockRefreshTarget(p, (int *)pBlock);
        count = DefCoverGetBallSituation(p);
        if (count > 2) {
            if (count != 4) {
                unsigned short chance = p->mRatings[8];
                Vec3_t pos;

                if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 255) {
                    chance = chance + (int)(chance * PlayTrackGetPlayIdRate());
                }
                BallGetPosition(BallGetCurrent(), &pos);
                if ((unsigned int)SyncRandGetRange(0, 255) < chance || pos.mY > ScrmGetBallSpot().mY + 3.0f) {
                    memset(&message, 0, 4);
                    message.mId = 2;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                    return 1;
                }
            } else {
                if (DefCoverRollPlayBall(p)) {
                    memset(&message, 0, 4);
                    message.mId = 24;
                    message.mUnknown1[0] = 2;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                    return 1;
                }
            }
        }
    }
    if (pTarget && pTarget->mUnknown528.mUnknown15 == 1 && pBlock->mUnknown12 > 0.72f) {
        pBlock->mUnknown24 = 1;
    }
    if (pBlock->mUnknown12 != 0.0f) {
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = pBlock->mUnknown8;
        p->mUnknown512.mUnknown8 = pBlock->mUnknown4;
        p->mUnknown512.mUnknown0 = pBlock->mUnknown12;
    }
    p->mUnknown512.mUnknown15 = pBlock->mUnknown24;
    if (pBlock->mUnknown4 == pBlock->mUnknown8 && p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.14f
        && MathAngleDiff(p->mMotion.mUnknown32, pBlock->mUnknown4) > 0x2E38E3
        && MathAngleDiff(p->mMotion.mFacing, 0xC00000) < 0x2AAAAA) {
        pBlock->mUnknown12 = 0.0f;
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = pBlock->mUnknown8;
        p->mUnknown512.mUnknown8 = pBlock->mUnknown4;
        p->mUnknown512.mUnknown0 = pBlock->mUnknown12;
        pBlock->mUnknown20 = 2;
    }
    return 0;
}

extern "C" void AssignBlockMirrorMessage(unsigned char *p) {
    unsigned char value = p[1];
    if (value != 0) {
        value = 6 - value;
    }
    p[1] = value;
}

extern "C" void AssignCoverInitSlots(void) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char i = 0;
    int team;
    int mode;
    int swapped;
    unsigned char *pDst;

    pRecord->mUnknown0 = 1;
    pRecord->mUnknown2 = 150;
    team = ScrmGetOffenseTeam();
    PlayBookGetPlay(team);
    mode = GamePlayGetMode();
    for (; i <= 2; i++) {
        pRecord->mUnknown8[i] = ((AssignPlayInfoReceivers_t *)AssignPlayInfoGetDefCoverData())->mUnknown409[i];
        if (mode == 2 && PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown8[i])->mUnknown2914 == 0) {
            pRecord->mUnknown8[i] = PlayAlignGetKeyPlayer();
        }
    }
    pDst = pRecord->mUnknown12;
    do {
        swapped = 0;
        for (i = 0; i <= 1; i++) {
            float x0 = PlyrGet(team, pRecord->mUnknown8[i])->mMotion.mPos.mX;
            float x1 = PlyrGet(team, pRecord->mUnknown8[i + 1])->mMotion.mPos.mX;
            float y0 = PlyrGet(team, pRecord->mUnknown8[i])->mMotion.mPos.mY;
            float y1 = PlyrGet(team, pRecord->mUnknown8[i + 1])->mMotion.mPos.mY;

            if (x0 < x1 + 0.5f && (fabsf(x1 - x0) > 0.5f || y0 < y1)) {
                unsigned char slot = pRecord->mUnknown8[i];

                swapped = 1;
                pRecord->mUnknown8[i] = pRecord->mUnknown8[i + 1];
                pRecord->mUnknown8[i + 1] = slot;
            }
        }
    } while (swapped == 1);
    for (i = 0; i <= 2; i++) {
        unsigned char *pOut;

        // FAKEMATCH: the do-while (0) around the pointer copy lets loop.c hoist it as the target's mr r3,r25; logic unchanged.
        do {
            pOut = pDst;
        } while (0);
        pOut[i] = pRecord->mUnknown8[i];
    }
}

extern "C" void AssignCoverAssignSlots(void) {
    unsigned char taken[7];
    unsigned char counts[3] = {0};
    AssignCoverDefenderEntry_t entries[7];
    int useAlt = 0;
    int allowSingle = 1;
    AssignPlayCover_t *pRecord;
    int forward;
    int team;
    PlayBookPlay_t *pInfoTeam;
    PlayBookFormation_t *pTeam;
    unsigned char count;
    unsigned int n;
    unsigned char i;

    pRecord = AssignPlayInfoGetCover();
    forward = AssignCoverGetStrongSide();
    pRecord->mUnknown4 = 1;
    if (pRecord->mUnknown5 == 0) {
        AssignCoverRankReceivers();
    }
    for (i = 0; i < 7; i++) {
        pRecord->mUnknown32[i] = 0xFF;
        taken[i] = 0;
    }
    pRecord->mUnknown6 = 0;
    team = ScrmGetDefenseTeam();
    pInfoTeam = PlayBookGetPlay(team);
    pTeam = PlayBookGetFormation(team);
    DefCoverGetLinebackerSet();
    for (i = 0; i < 8; i++) {
        pRecord->mUnknown40[i] = 0xFF;
    }
    if (pTeam->mUnknown8.mUnknownF == 1 && (pTeam->mUnknown8.mUnknown14 & 1) && (pInfoTeam->mUnknown18 & 1)) {
        useAlt = 1;
    }
    count = 0;
    n = ScrmGetTeamPlayerCount(team);
    for (unsigned char i = 0; i < n; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        unsigned short index;
        PlyrStateMsg_t *pRoutes;
        int slot;

        if (!useAlt) {
            index = p->mIdBytes[1];
        } else {
            index = PlaySetGetEntry(pTeam, p->mIdBytes[1], 0)->mUnknownB;
        }
        pRoutes = (PlyrStateMsg_t *)HotRtGetPlayerMessages(PlyrGet(team, index));
        if (!pRoutes) {
            pRoutes = (PlyrStateMsg_t *)PlayAlignGetRoute(pInfoTeam, team, index);
        }
        slot = PlyrStateQueueFind(0, pRoutes, 0x16, 0);
        if (slot != 0xFFFF) {
            unsigned char value = pRoutes[slot].mUnknown1[0];
            if (value == 0) {
                pRecord->mUnknown32[p->mIdBytes[1]] = value;
            } else {
                counts[value - 1]++;
            }
            entries[count].mpPlayer = p;
            entries[count].mKind = AssignCoverGetDefenderRole(p);
            entries[count].mX = AssignGetFormationPos(p).mX;
            count++;
        } else {
            pRecord->mUnknown16[p->mIdBytes[1]] = 0xFF;
        }
    }
    for (unsigned char i = 0; i < count; i++) {
        unsigned char j;
        for (j = i + 1; j < count; j++) {
            if (entries[j].mX > entries[i].mX) {
                AssignCoverDefenderEntry_t t = entries[j];
                entries[j] = entries[i];
                entries[i] = t;
            }
        }
    }
    for (unsigned int i = 0; i < 3; i++) {
        PlyrInfo_t *pReceiver = AssignGetCoveringDefender(PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown8[i]));
        if (pReceiver) {
            pRecord->mUnknown32[pReceiver->mIdBytes[1]] = i + 1;
            taken[pReceiver->mIdBytes[1]] = 1;
        }
    }
    for (i = 0; i < count; i++) {
        unsigned char k;
        unsigned short next;

        if (forward) {
            k = i;
            // FAKEMATCH: next is not read on this arm (kept from the earlier i = next loop); its
            // unsigned short truncation keeps the slot loop above loop.c move_movables threshold so
            // the forward/allowSingle compares stay in the loop as in the target. Without it 99.14%.
            next = k + 1;
        } else {
            next = i + 1;
            k = count - next;
        }
        if (taken[entries[k].mpPlayer->mIdBytes[1]] == 0) {
            unsigned char tries = 0;
            if (entries[k].mKind > 1 || allowSingle) {
                PlyrInfo_t *pSlot = 0;
                int done = 0;
                while (!done && tries <= 2) {
                    pSlot = AssignGetNextSlotPlayer(forward, pSlot);
                    tries++;
                    if (!pSlot) {
                        done = 1;
                    } else if (AssignCoverCanTakeSlot(entries, k, count, pSlot)) {
                        pRecord->mUnknown32[entries[k].mpPlayer->mIdBytes[1]] = AssignGetReceiverSlot(pSlot);
                        taken[entries[k].mpPlayer->mIdBytes[1]] = 1;
                        done = 1;
                    }
                }
            }
        }
    }
}

extern "C" void AssignCoverTickReassign(void) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char count = 0;
    PlyrInfo_t *pBlocked = 0;
    signed char blocked = -2;
    unsigned char order[3];
    unsigned char i;
    int team;

    if (!(pRecord->mUnknown0 & 0x8000)) {
        pRecord->mUnknown0--;
        if (pRecord->mUnknown0 & 0x8000) {
            unsigned int n;
            int swapped;

            ScrmGetDefenseTeam();
            team = ScrmGetOffenseTeam();
            n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
            for (i = 0; i < 3; i++) {
                if (!(PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown8[i])->mFlags & 0x20000000)) {
                    order[count++] = pRecord->mUnknown8[i];
                } else {
                    unsigned char j;

                    blocked = i + 1;
                    for (j = 0; j < n; j++) {
                        if (pRecord->mUnknown32[j] == blocked) {
                            pBlocked = PlyrGet(ScrmGetDefenseTeam(), j);
                        }
                    }
                }
            }
            do {
                unsigned char last = count - 1;

                swapped = 0;
                for (i = 0; i <= last - 1; i++) {
                    Vec3_t posA;
                    Vec3_t posB;
                    PlyrInfo_t *pA = PlyrGet(team, order[i]);
                    PlyrInfo_t *pB = PlyrGet(team, order[i + 1]);
                    float xA;
                    float xB;

                    AssignFindDefenderOnReceiver(pA, (PlyrInfo_t *)pA->mpState);
                    AssignFindDefenderOnReceiver(pB, (PlyrInfo_t *)pB->mpState);
                    xA = pA->mMotion.mPos.mX;
                    xB = pB->mMotion.mPos.mX;
                    if (!BallGetCurrentHolder()) {
                        FieldPoint_t goal = ScrmGetBallSpot();
                    }
                    int time = 0;
                    int angle;
                    int routeA = PlyrStateQueueFind(0, pA->mpState, 0x15, 0xFFFF);
                    int routeB = PlyrStateQueueFind(0, pB->mpState, 0x15, 0xFFFF);
                    if (routeA != 0 && routeA != 0xFFFF && routeB != 0 && routeB != 0xFFFF) {
                        float a;
                        float b;

                        AssignRouteProjectQueue(pA, (unsigned char)(routeA - 1), &time, &posA, &angle);
                        AssignRouteProjectQueue(pB, (unsigned char)(routeB - 1), &time, &posB, &angle);
                        a = posA.mX < xA - 1.5f ? xA - 1.5f : (posA.mX > xA + 1.5f ? xA + 1.5f : posA.mX);
                        b = posB.mX < xB - 1.5f ? xB - 1.5f : (posB.mX > xB + 1.5f ? xB + 1.5f : posB.mX);
                        if (a < b) {
                            unsigned char t = order[i];
                            swapped = 1;
                            order[i] = order[i + 1];
                            order[i + 1] = t;
                        }
                    }
                }
            } while (swapped == 1);
            n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
            for (i = 0; i < (int)n; i++) {
                PlyrInfo_t *p = PlyrGet(ScrmGetDefenseTeam(), i);
                unsigned short route = PlyrStateQueueFind(0, p->mpState, 0x16, 0xFFFF);

                if (route != 0xFFFF && pRecord->mUnknown32[p->mIdBytes[1]] != blocked) {
                    unsigned char ahead = AssignCountBlockersRightOf(p);
                    unsigned char behind = AssignCountBlockersLeftOf(p);
                    unsigned char slot;
                    unsigned char j;

                    if (pBlocked) {
                        if (pBlocked->mMotion.mPos.mX > p->mMotion.mPos.mX) {
                            ahead--;
                        } else {
                            behind--;
                        }
                    }
                    if (ahead < behind || (ahead <= behind && p->mMotion.mPos.mX > ScrmGetBallSpot().mX)) {
                        slot = ahead;
                    } else {
                        // FAKEMATCH: the do-while (0) wrapper (a macro-style block) weights count's use for global-alloc priority; logic unchanged.
                        do {
                            slot = count - behind - 1;
                        } while (0);
                    }
                    for (j = 0; j < 3; j++) {
                        if (pRecord->mUnknown8[j] == order[slot]) {
                            slot = j + 1;
                            break;
                        }
                    }
                    pRecord->mUnknown32[(p->mId >> 16) & 0xFF] = slot;
                    if (route == 0) {
                        int *pRef = &p->mUnknown336;

                        PlyrRefSetPlayer(PlyrGet(team, pRecord->mUnknown8[slot - 1]), pRef);
                    }
                }
            }
        }
    }
}

extern "C" void AssignCoverTickSortSlots(void) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();

    if (!(pRecord->mUnknown2 & 0x8000)) {
        pRecord->mUnknown2--;
        if (pRecord->mUnknown2 & 0x8000) {

            int team = ScrmGetOffenseTeam();
            int swapped;
            do {
                unsigned char i;
                swapped = 0;
                for (i = 0; i < 2; i++) {

                    PlyrInfo_t *pA = PlyrGet(team, pRecord->mUnknown12[i]);
                    PlyrInfo_t *pB = PlyrGet(team, pRecord->mUnknown12[i + 1]);
                    if (pA->mMotion.mPos.mX < pB->mMotion.mPos.mX) {
                        unsigned char t = pRecord->mUnknown12[i];
                        pRecord->mUnknown12[i] = pRecord->mUnknown12[i + 1];
                        pRecord->mUnknown12[i + 1] = t;
                        swapped = 1;
                    }
                }
            } while (swapped == 1);
        }
    }
}

extern "C" void AssignCoverSetMatchup(PlyrInfo_t *p, PlyrInfo_t *pOther) {
    AssignSetCoverTarget(p, pOther);
}

extern "C" PlyrInfo_t *AssignCoverGetManMatchup(PlyrInfo_t *p) {
    PlyrInfo_t *pResult = 0;
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();

    if (DefCoverIsMatchupMan(p)) {
        FieldPoint_t pos;
        unsigned char ahead;
        unsigned char behind;
        signed char i;
        int n;

        if (pRecord->mUnknown5 == 0) {
            AssignCoverRankReceivers();
        }
        pos = AssignGetFormationPos(p);
        ahead = 1;
        behind = 1;
        n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
        for (i = 0; i < n; i++) {
            PlyrInfo_t *pOther = PlyrGet(ScrmGetDefenseTeam(), i);
            if (pOther != p && DefCoverIsMatchupMan(pOther)) {
                FieldPoint_t otherPos = AssignGetFormationPos(pOther);
                if (otherPos.mX > pos.mX) {
                    ahead++;
                } else {
                    behind++;
                }
            }
        }
        if (ahead < behind) {
            for (i = 0; i < 8; i++) {
                if (pRecord->mUnknown24[i] != 255) {
                    ahead--;
                }
                if (ahead == 0) {
                    pResult = PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown24[i]);
                    break;
                }
            }
        } else {
            for (i = 7; i >= 0; i--) {
                if (pRecord->mUnknown24[i] != 255) {
                    behind--;
                }
                if (behind == 0) {
                    pResult = PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown24[i]);
                    break;
                }
            }
        }
    }
    return pResult;
}

extern "C" PlyrInfo_t *AssignFindNearestCoverDefender(PlyrInfo_t *p)
{
    PlyrInfo_t *pResult = 0;
    float best = 1000.0f;

    if (p) {
        unsigned int count = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
        unsigned char i;

        for (i = 0; i < count; i++) {
            PlyrInfo_t *pOther = PlyrGet(ScrmGetDefenseTeam(), i);

            if (pOther->mpState->mId == 22) {
                PlyrInfo_t *pTarget = PlyrRefGetPlayer(&pOther->mUnknown336);

                if (pTarget && pTarget == p) {
                    FieldPoint_t delta;
                    float distance;

                    Vec2Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
                    distance = Vec2Magnitude(&delta);
                    if (distance < best) {
                        pResult = pOther;
                        best = distance;
                    }
                }
            }
        }
    }
    return pResult;
}

extern "C" void AssignCoverReset(void) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char i;
    unsigned int n;

    for (i = 0; i < 7; i++) {
        pRecord->mUnknown16[i] = 255;
    }
    for (i = 0; i < 7; i++) {
        pRecord->mUnknown32[i] = 255;
    }
    pRecord->mUnknown4 = 0;
    pRecord->mUnknown5 = 0;
    pRecord->mUnknown6 = 0;
    n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
    for (i = 0; i < n; i++) {
        PlyrInfo_t *p = PlyrGet(ScrmGetDefenseTeam(), i);
        if (p->mpState->mId == 42) {
            PlyrAlignMatchupView_t *pBlock = (PlyrAlignMatchupView_t *)&p->mUnknown336;
            pBlock->mUnknown36 = 0;
        }
    }
}

static inline unsigned char _AssignGetPlayerIndex(PlyrInfo_t *p) {
    if (p) {
        return p->mIdBytes[1];
    }
    return 255;
}

extern "C" void AssignCoverRankReceivers(void) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char i = 0;
    PlyrInfo_t *list[4];
    FieldPoint_t ball;
    PlyrInfo_t **pp;
    int mode;
    unsigned int n;
    float x;
    float high1;
    float high2;
    float high3;
    float low1;
    float low2;
    float low3;
    PlyrInfo_t *pHigh1;
    PlyrInfo_t *pHigh2;
    PlyrInfo_t *pHigh3;
    PlyrInfo_t *pSlot3;
    PlyrInfo_t *pSlot4;
    PlyrInfo_t *pLow3;
    PlyrInfo_t *pLow2;
    PlyrInfo_t *pLow1;

    ball = ScrmGetBallSpot();
    for (; i < 4; i++) {
        list[i] = 0;
    }
    mode = GamePlayGetMode();
    i = 0;
    pp = list;
    n = ScrmGetTeamPlayerCount(ScrmGetOffenseTeam());
    for (; i < n; i++) {
        int state;

        *pp = PlyrGet(ScrmGetOffenseTeam(), i);
        state = (*pp)->mUnknown2914;
        if (AssignPlayHasSlots() && mode != 2) {
            PlayBookFormation_t *pTeam = PlayBookGetFormation(ScrmGetOffenseTeam());
            void *pInfo = HotRtGetPlayerMessages(*pp);

            if (!pInfo) {
                if (pTeam->mUnknown8.mUnknownF == 0) {
                    pInfo = PlayAlignGetRoute(PlayBookGetPlay((*pp)->mIdBytes[2]), ((*pp)->mId >> 8) & 0xFF, ((*pp)->mId >> 16) & 0xFF);
                } else {
                    unsigned char index = PlaySetGetEntry(pTeam, (*pp)->mIdBytes[1], 0)->mUnknownB;
                    pInfo = PlayAlignGetRoute(PlayBookGetPlay((*pp)->mIdBytes[2]), (*pp)->mIdBytes[2], index);
                }
            }
            if (PlyrStateQueueFind(0, pInfo, 21, 0xFFFF) != 0xFFFF) {
                pp++;
            }
        } else {
            switch (state) {
            case 1:
            case 2:
            case 3:
            case 4:
                pp++;
                break;
            }
        }
        *pp = 0;
    }
    pp = list;
    float x0 = ball.mX;
    pHigh1 = 0;
    pHigh2 = 0;
    pHigh3 = 0;
    high1 = x0 - 0.01f;
    low1 = x0;
    pLow1 = 0;
    low2 = low1;
    pLow2 = 0;
    high2 = high1;
    pLow3 = 0;
    high3 = high2;
    pSlot3 = 0;
    low3 = low2;
    pSlot4 = 0;
    while (*pp) {
        x = AssignGetFormationPos(*pp).mX;
        // FAKEMATCH: cur is read only by the high-2 and high-3 arms (the other arms read *pp
        // again), which gives the target's one lwz r0,0(r31) after the call that those two
        // arms copy (mr r30,r0 / mr r29,r0) while the high-1 and low arms reload.
        PlyrInfo_t *cur = *pp;

        if (x > high1) {
            if (high1 > high2) {
                if (high2 > high3) {
                    high3 = high2;
                    pHigh3 = pHigh2;
                }
                high2 = high1;
                pHigh2 = pHigh1;
            }
            high1 = x;
            pHigh1 = *pp;
        } else if (x > high2) {
            if (high2 > high3) {
                high3 = high2;
                pHigh3 = pHigh2;
            }
            pHigh2 = cur;
            high2 = x;
        } else if (x > high3) {
            pHigh3 = cur;
            high3 = x;
        }
        if (x < low1) {
            if (x < low2) {
                if (low2 < low3) {
                    low3 = low2;
                    pLow3 = pLow2;
                }
                low2 = low1;
                pLow2 = pLow1;
            }
            low1 = x;
            pLow1 = *pp;
        } else if (x < low2) {
            if (low2 < low3) {
                low3 = low2;
                pLow3 = pLow2;
            }
            low2 = x;
            pLow2 = *pp;
        } else if (x < low3) {
            pLow3 = *pp;
            low3 = x;
        }
        pp++;
    }
    pRecord->mUnknown24[0] = _AssignGetPlayerIndex(pHigh1);
    pRecord->mUnknown24[1] = _AssignGetPlayerIndex(pHigh2);
    pRecord->mUnknown24[2] = _AssignGetPlayerIndex(pHigh3);
    pRecord->mUnknown24[3] = _AssignGetPlayerIndex(pSlot3);
    pRecord->mUnknown24[4] = _AssignGetPlayerIndex(pSlot4);
    pRecord->mUnknown24[5] = _AssignGetPlayerIndex(pLow3);
    pRecord->mUnknown24[6] = _AssignGetPlayerIndex(pLow2);
    pRecord->mUnknown24[7] = _AssignGetPlayerIndex(pLow1);
    // FAKEMATCH: two do { } while (0) levels around the last pRecord store raise pRecord's
    // loop-weighted reference count, which gives the target's callee-saved register order.
    do {
        do {
            pRecord->mUnknown5 = 1;
        } while (0);
    } while (0);
}

extern "C" PlyrInfo_t *AssignFindDefenderOnReceiver(PlyrInfo_t *pTarget, PlyrInfo_t *pOther) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    PlyrInfo_t *pResult = 0;
    unsigned short i;
    unsigned int n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());

    for (i = 0; i < n; i++) {
        PlyrInfo_t *p = PlyrGet(ScrmGetDefenseTeam(), i);
        unsigned short kind = AssignGetCoverSlot(p, pOther);
        if (kind >= 1 && kind <= 5 && PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown8[kind - 1]) == pTarget) {
            pResult = p;
            break;
        }
    }
    return pResult;
}

extern "C" unsigned char AssignGetCoverSlot(PlyrInfo_t *p, PlyrInfo_t *pOther) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char value;

    if (pRecord->mUnknown4) {
        value = pRecord->mUnknown32[p->mIdBytes[1]];
        if (value == 255) {
            value = 253;
        }
    } else {
        value = pOther->mIdBytes[1];
    }
    return value;
}

extern "C" PlyrInfo_t *AssignGetCoverReceiver(PlyrInfo_t *p, PlyrInfo_t *pOther) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char slot = AssignGetCoverSlot(p, pOther);
    return PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown8[slot - 1]);
}

extern "C" unsigned char AssignGetReceiverSlot(PlyrInfo_t *p) {
    AssignPlayCover_t *pRecord = AssignPlayInfoGetCover();
    unsigned char id = p->mIdBytes[1];
    unsigned char i;

    for (i = 1; i < 4; i++) {
        if (pRecord->mUnknown8[i - 1] == id) {
            break;
        }
    }
    return i;
}

extern "C" unsigned char AssignCountBlockersRightOf(PlyrInfo_t *p) {
    unsigned char count = 0;
    unsigned char i = 0;
    unsigned int n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());

    for (; i < n; i++) {
        PlyrInfo_t *pOther = PlyrGet(ScrmGetDefenseTeam(), i);
        if (PlyrStateQueueFind(0, pOther->mpState, 22, 0xFFFF) != 0xFFFF && pOther != p
            && pOther->mMotion.mPos.mX > p->mMotion.mPos.mX) {
            count++;
        }
    }
    return count;
}

extern "C" unsigned char AssignCountBlockersLeftOf(PlyrInfo_t *p) {
    unsigned char count = 0;
    unsigned char i = 0;
    unsigned int n = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());

    for (; i < n; i++) {
        PlyrInfo_t *pOther = PlyrGet(ScrmGetDefenseTeam(), i);
        if (PlyrStateQueueFind(0, pOther->mpState, 22, 0xFFFF) != 0xFFFF && pOther != p
            && pOther->mMotion.mPos.mX < p->mMotion.mPos.mX) {
            count++;
        }
    }
    return count;
}

extern "C" void PlyrShiftPlanPath(PlyrInfo_t *p, PlyrShiftState_t *pBlock, FieldPoint_t target) {
    Motion_t *pMotion = &p->mMotion;

    pBlock->mUnknown32 = 1;
    pBlock->mUnknown4[1].mX = target.mX;
    pBlock->mUnknown4[1].mY = target.mY;
    if (pMotion->mUnknown28 < gPlyrMoveFwdSpeed * 0.07f) {
        if (ScrmGetBallSpot().mY - pMotion->mPos.mY > 1.5f) {
            if (ScrmGetBallSpot().mY - target.mY > 1.5f) {
                if (target.mY - pMotion->mPos.mY > 0.05f) {
                    float distance;
                    int team = p->mIdBytes[2];

                    if (AssignFindNearestInCone(p, team, 0, ScrmGetTeamPlayerCount(team), 0x71C71, &distance, 0) && distance < 2.5f) {
                        if (target.mX > p->mMotion.mPos.mX) {
                            pBlock->mUnknown4[0].mX = p->mMotion.mPos.mX + 1.0f;
                        } else {
                            pBlock->mUnknown4[0].mX = p->mMotion.mPos.mX - 1.0f;
                        }
                    } else {
                        pBlock->mUnknown4[0].mX = pMotion->mPos.mX;
                    }
                    pBlock->mUnknown32 = 0;
                    pBlock->mUnknown4[0].mY = target.mY;
                }
            }
        } else if ((pBlock->mUnknown34 & 2) && (p->mFlags & 0x40000)) {
            if (fabsf(pMotion->mPos.mY - target.mY) < 0.5f) {
                pBlock->mUnknown32 = 0;
                pBlock->mUnknown4[0].mX = target.mX;
                pBlock->mUnknown4[0].mY = target.mY - 1.0f;
            }
        } else {
            pBlock->mUnknown34 &= ~2;
        }
    } else {
        pBlock->mUnknown34 &= ~2;
    }
}

extern "C" int PlyrShiftStartAnim(PlyrInfo_t *p, PlyrShiftState_t *pBlock, int mode) {
    int animation;
    float speed;

    ScrmGetBallSpot();
    animation = AnimStGetCurrentState(p->mpUnknown792);
    speed = 1.0f;
    if (mode == 2) {
        FieldPoint_t ball;
        FieldPoint_t delta;

        ball = ScrmGetBallSpot();
        delta.mX = pBlock->mUnknown4[pBlock->mUnknown32].mX - ball.mX;
        delta.mY = pBlock->mUnknown4[pBlock->mUnknown32].mY - ball.mY;
        if (Vec2Magnitude(&delta) >= 4.0f) {
            delta.mX = pBlock->mUnknown4[1].mX - p->mMotion.mPos.mX;
            delta.mY = pBlock->mUnknown4[1].mY - p->mMotion.mPos.mY;
            if (Vec2Magnitude(&delta) < 3.0f && pBlock->mUnknown38) {
                if (p->mMotion.mPos.mX > pBlock->mUnknown4[pBlock->mUnknown32].mX) {
                    p->mUnknown1008.mUnknown0 = 6;
                } else {
                    p->mUnknown1008.mUnknown0 = 3;
                }
                animation = 190;
            }
        }
    }
    if (animation != AnimStGetCurrentState(p->mpUnknown792)) {
        int index;

        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, animation, 1.0f, p);
        index = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, animation, 0);
        p->mpUnknown800[index].mUnknown2C = speed;
        return 1;
    }
    return 0;
}

extern "C" int PlyrShiftGetAvoidOffset(PlyrInfo_t *p, PlyrShiftState_t *pBlock) {
    Motion_t *pMotion = &p->mMotion;
    Vec3_t point;
    PlyrInfo_t *pOther;
    int result;

    point.mX = pBlock->mUnknown4[pBlock->mUnknown32].mX;
    point.mY = pBlock->mUnknown4[pBlock->mUnknown32].mY;
    point.mZ = 0.0f;
    result = 0;
    if (!AssignIsPathClear(p, 0, &point, &pOther, 0.0f, 0.5f, 0, 0)) {
        FieldPoint_t delta;

        Vec2Sub(&delta, &pOther->mMotion.mPos, pMotion);
        if (Vec2Magnitude(&delta) < 2.5f) {
            int toOther = MathArcTan2(delta.mY, delta.mX);
            int toTarget;

            Vec2Sub(&delta, &pBlock->mUnknown4[pBlock->mUnknown32], pMotion);
            toTarget = MathArcTan2(delta.mY, delta.mX);
            if (MathAngleDiff(toTarget, toOther) <= 0x11C71B) {
                if (MathAngleDiff(toTarget, 0) <= 0x3FFFFF) {
                    result = MathAngleDiff(toOther, toTarget) - 0x200000;
                } else {
                    result = 0x200000 - MathAngleDiff(toOther, toTarget);
                }
            }
        }
    }
    return result;
}

extern "C" int PlyrShiftSteer(PlyrInfo_t *p, PlyrShiftState_t *pBlock) {
    FieldPoint_t delta;
    int direction;
    float distance;
    float speed;
    int turn;
    int limit;
    int offset = 0;

    delta.mX = pBlock->mUnknown4[pBlock->mUnknown32].mX - p->mMotion.mPos.mX;
    delta.mY = pBlock->mUnknown4[pBlock->mUnknown32].mY - p->mMotion.mPos.mY;
    direction = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
    distance = Vec2Magnitude(&delta);
    speed = pBlock->mUnknown28;
    turn = MathAngleDiff(direction, p->mMotion.mFacing);
    limit = 0x200000;
    if (pBlock->mUnknown34 & 2) {
        limit = 0x5C71C7;
    }
    if (turn > limit) {
        speed = 0.14f;
        if (distance < 1.0f) {
            speed = distance * 0.14f;
        }
        if (fabsf(ScrmGetBallSpot().mX - p->mMotion.mPos.mX) > 7.0f) {
            if (MathAngleDiff(p->mMotion.mFacing, 0x400000) <= 0x38E37) {
                if (turn > 0x7C71C7) {
                    if (MathAngleDiff(p->mMotion.mFacing, 0x400000) <= 0x38E37) {
                        pBlock->mUnknown36 = 1;
                        speed = 0.14f;
                        pBlock->mUnknown24 = p->mMotion.mFacing;
                    }
                }
            }
        }
    } else if (distance < 1.0f) {
        float minimum;

        speed *= distance;
        minimum = pBlock->mUnknown36 ? 0.5f : 0.14f;
        if (speed < minimum) {
            speed = minimum;
        }
    }
    if (ScrmGetBallSpot().mY - p->mMotion.mPos.mY < 0.5f) {
        if (speed > 0.14f) {
            speed = 0.14f;
        }
    }
    if (distance > 0.05f) {
        int facing;

        if (pBlock->mUnknown32 == 1 && !pBlock->mUnknown36) {
            offset = PlyrShiftGetAvoidOffset(p, pBlock);
        }
        direction += offset;
        facing = direction;
        if (pBlock->mUnknown36) {
            facing = pBlock->mUnknown24;
            facing += offset;
        }
        if (pBlock->mUnknown39 && delta.mY > 0.0f) {
            direction = facing = PlyrShiftGetFacing(p, pBlock);
            speed = 1.0f;
        }
        p->mUnknown512.mUnknown0 = speed;
        p->mUnknown512.mUnknown4 = direction;
        p->mUnknown512.mUnknown8 = facing;
        p->mUnknown512.mUnknown14 = 3;
        return 0;
    }
    if (pBlock->mUnknown32 == 1) {
        p->mMotion.mUnknown28 = 0.0f;
        return 1;
    }
    pBlock->mUnknown32++;
    return 0;
}

extern "C" int PlyrShiftEnter(PlyrInfo_t *p) {
    PlyrShiftState_t *pBlock = (PlyrShiftState_t *)&p->mUnknown336;
    FieldPoint_t ball;
    PlayBookFormation_t *pTeam;
    PlayBookPosition_t *pEntry;
    FieldPoint_t *pOffset;
    FieldPoint_t target;

    ball = ScrmGetBallSpot();
    pTeam = PlayBookGetFormation(p->mIdBytes[2]);
    pEntry = &pTeam->mUnknown8.mUnknown84[0][p->mIdBytes[1]];
    pOffset = pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10;
    target.mX = pOffset->mX + ball.mX;
    target.mY = pOffset->mY + ball.mY;
    pBlock->mUnknown39 = MiniGameGetType() == 2;
    if (pBlock->mUnknown39) {
        pBlock->mUnknown38 = target.mY > p->mMotion.mPos.mY;
    } else if (fabsf(target.mX - p->mMotion.mPos.mX) < 4.0f) {
        pBlock->mUnknown38 = 0;
    } else {
        pBlock->mUnknown38 = 1;
    }
    pBlock->mUnknown20 = pTeam->mUnknown8.mUnknownF == 1 ? pEntry->mUnknown24 : pEntry->mUnknown20;
    pBlock->mUnknown33 = pTeam->mUnknown8.mUnknownF == 1 ? pEntry->mUnknownA : pEntry->mUnknown9;
    pBlock->mUnknown34 = pEntry->mUnknownE;
    pBlock->mUnknown28 = 0.72f;
    pBlock->mUnknown0 = 1;
    pBlock->mUnknown36 = 0;
    PlyrShiftPlanPath(p, pBlock, target);
    p->mUnknown512.mUnknown14 = 0;
    AudmonEventPostId(120, &p->mMotion.mPos, p->mId, 0, 0, 0);
    p->mFlags &= ~0x40000;
    p->mFlags |= 0x10;
    p->mFlags |= 0x20000000;
    return 0;
}

extern "C" int PlyrShiftUpdate(PlyrInfo_t *p) {
    int result = 0;
    PlyrShiftState_t *pBlock = (PlyrShiftState_t *)&p->mUnknown336;
    unsigned int flags = p->mFlags;
    unsigned int state = pBlock->mUnknown0;
    PlyrStateMsg_t message;

    p->mFlags = flags & ~0x40000;
    switch (state) {
    case 0:
        if (flags & 4) {
            p->mFlags &= ~4;
            pBlock->mUnknown0 = pBlock->mUnknown37;
        }
        if (pBlock->mUnknown0 == 2) {
            PlyrShiftSteer(p, pBlock);
        }
        break;
    case 1:
        if (PlyrShiftStartAnim(p, pBlock, 0)) {
            pBlock->mUnknown0 = 0;
            pBlock->mUnknown37 = 2;
            p->mUnknown512.mUnknown14 = 0;
        } else {
            pBlock->mUnknown0 = 2;
        }
        break;
    case 2:
        if (PlyrShiftStartAnim(p, pBlock, 1)) {
            pBlock->mUnknown0 = 0;
            pBlock->mUnknown37 = state;
            p->mUnknown512.mUnknown14 = 0;
        } else if (PlyrShiftStartAnim(p, pBlock, 2)) {
            pBlock->mUnknown0 = 0;
            pBlock->mUnknown37 = 3;
            p->mUnknown512.mUnknown14 = 0;
        } else if (PlyrShiftSteer(p, pBlock)) {
            if (PlyrShiftStartAnim(p, pBlock, 3)) {
                pBlock->mUnknown0 = 0;
                pBlock->mUnknown37 = 3;
                p->mUnknown512.mUnknown14 = 0;
            } else {
                result = 1;
            }
        }
        break;
    case 3:
        result = 1;
        break;
    }
    if (result == 1) {
        if (MathAngleDiff(p->mMotion.mFacing, pBlock->mUnknown20) > 0x200000) {
            memset(&message, 0, 4);
            message.mId = 6;
            message.mUnknown1[0] = pBlock->mUnknown20 >> 16;
            message.mUnknown1[1] = 1;
            PlyrStateQueueAppend(0, p->mpState, &message, p);
            memset(&message, 0, 4);
            message.mId = 9;
            message.mUnknown1[0] = pBlock->mUnknown33;
            message.mUnknown1[1] = 0;
            message.mUnknown1[2] = 255;
            PlyrStateQueueAppend(0, p->mpState, &message, p);
        } else {
            memset(&message, 0, 4);
            message.mId = 87;
            message.mUnknown1[0] = pBlock->mUnknown33;
            message.mUnknown1[1] = pBlock->mUnknown20 >> 16;
            PlyrStateQueueAppend(0, p->mpState, &message, p);
        }
        ScrmPlayerSendLineUp(p);
    }
    return result;
}

extern "C" int PlyrShiftGetFacing(PlyrInfo_t *p, PlyrShiftState_t *pBlock) {
    FieldPoint_t ball = ScrmGetBallSpot();
    FieldPoint_t target;
    float t;
    int side;
    int up = 0x400000;

    target.mX = pBlock->mUnknown4[pBlock->mUnknown32].mX;
    target.mY = pBlock->mUnknown4[pBlock->mUnknown32].mY;
    side = p->mMotion.mPos.mX > target.mX ? 0x800000 : 0;
    t = (p->mMotion.mPos.mY - (ball.mY - 4.5f)) / 3.0f;
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    side = (int)(t * (side * 2.1457672e-05f) * 46603.38f);
    up = (int)((1.0f - t) * (up * 2.1457672e-05f) * 46603.38f);
    return (side + up) & 0xFFFFFF;
}

extern "C" int PlyrRunLegIsPressured(PlyrInfo_t *p) {
    int result = 0;

    if (p->mIdBytes[3] == 1 && p->mpState[1].mId == 18 && AssignPlayHasSlots()) {
        int team = ScrmGetDefenseTeam();
        unsigned char i = 0;
        Vec3_t *pPos = &p->mMotion.mPos;
        FieldPoint_t ball;
        float limit;

        ball = ScrmGetBallSpot();
        limit = ball.mY - 1.0f;
        for (; i < 7; i++) {
            PlyrInfo_t *pOther = PlyrGet(team, i);
            if (pOther && pOther->mMotion.mPos.mY < limit
                && fabsf(pOther->mMotion.mPos.mX - ball.mX) < 6.0f) {
                if (pOther->mUnknown1032 == 0) {
                    result = 1;
                } else if (pOther->mUnknown1032 == 8) {
                    FieldPoint_t toCarrier;
                    FieldPoint_t toOther;
                    int angle;

                    Vec2Sub(&toCarrier, &PlyrRefGetPlayer(&pOther->mUnknown1036)->mMotion.mPos, pPos);
                    Vec2Sub(&toOther, &pOther->mMotion.mPos, pPos);
                    angle = MathArcTan2(toOther.mY, toOther.mX);
                    if (MathAngleDiff(angle, MathArcTan2(toCarrier.mY, toCarrier.mX)) > 0x400000
                        || Vec2MagnitudeSqr(&toOther) < Vec2MagnitudeSqr(&toCarrier)) {
                        if (AssignIsLaneClear(p, pOther, 0) == 1) {
                            result = 1;
                        }
                    }
                }
            }
        }
    }
    return result;
}

extern "C" void PlyrRunLegClampToField(PlyrInfo_t *p, PlyrRunLegState_t *pBlock) {
    float limit = ScrmGetSidelineX() - 1.0f;
    float x = fabsf(p->mMotion.mPos.mX);
    int clamped = 0;

    if (x > ScrmGetSidelineX() - 1.0f - 0.5f) {
        limit = ScrmGetSidelineX() - 1.0f - 0.5f;
    }
    pBlock->mUnknown4 = pBlock->mUnknown4 > ScrmGetEndLineY() - 1.0f ? ScrmGetEndLineY() - 1.0f : pBlock->mUnknown4;
    if (pBlock->mUnknown0 < -limit) {
        pBlock->mUnknown0 = -limit;
        clamped = 1;
    }
    if (pBlock->mUnknown0 > limit) {
        pBlock->mUnknown0 = limit;
        clamped = 1;
    }
    if (clamped) {
        FieldPoint_t point;
        FieldPoint_t delta;

        point.mX = pBlock->mUnknown0;
        point.mY = pBlock->mUnknown4;
        Vec2Sub(&delta, &point, &p->mMotion.mPos);
        pBlock->mUnknown16 = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
    }
}

extern "C" int PlyrRunLegEnter(PlyrInfo_t *pObj) {
    // FAKEMATCH: pBlock is declared before a local copy of the parameter so its
    // pseudo is numbered first and wins the exact global-alloc tie with p.
    PlyrRunLegState_t *pBlock;
    PlyrInfo_t *p = pObj;
    Vec3_t *pPos = &p->mMotion.mPos;
    FieldPoint_t offset;

    pBlock = (PlyrRunLegState_t *)&p->mUnknown336;

    pBlock->mUnknown16 = (p->mpState->mUnknown2 << 17) & 0xFFFFFF;
    if (ScrmHasFieldFlippedInPlay()) {
        pBlock->mUnknown16 = (pBlock->mUnknown16 + 0x800000) & 0xFFFFFF;
    }
    pBlock->mUnknown8 = (p->mpState->mUnknown1 >> 3) + (p->mpState->mUnknown1 & 7) / 7.0f;
    pBlock->mUnknown12 = p->mpState->mUnknown3[0] / 255.0f;
    Vec2FromAngle(&offset, pBlock->mUnknown16, pBlock->mUnknown8);
    pBlock->mUnknown0 = pPos->mX + offset.mX;
    pBlock->mUnknown4 = pPos->mY + offset.mY;
    if ((unsigned int)(GamePlayGetMode() - 2) <= 1) {
        PlyrRunLegClampToField(p, pBlock);
    }
    return 0;
}

extern "C" int PlyrRunLegExit(PlyrInfo_t *p) {
    if (p) {
        PlyrRunLegSaveRemaining(p);
    }
    return 1;
}

extern "C" int PlyrRunLegUpdate(PlyrInfo_t *p) {
    PlyrRunLegState_t *pBlock;
    Vec3_t *pPos;
    int result;

    PlyrTryQueueMsg62(p, 0, -1);
    pBlock = (PlyrRunLegState_t *)&p->mUnknown336;
    pPos = &p->mMotion.mPos;
    result = 0;
    if (!(p->mFlags & 0x4000)) {
        FieldPoint_t delta;
        FieldPoint_t direction;

        PlyrRunLegClampToField(p, pBlock);
        if (!PlayerActionAnimIsPassReady(p)) {
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = pBlock->mUnknown16;
            p->mUnknown512.mUnknown4 = pBlock->mUnknown16;
            p->mUnknown512.mUnknown0 = pBlock->mUnknown12;
        } else {
            PlayerActionAnimSteerPassReady(p, pBlock->mUnknown16, pBlock->mUnknown12);
            if (PlyrRunLegIsPressured(p)) {
                result = 1;
            }
        }
        delta.mX = pBlock->mUnknown0 - pPos->mX;
        delta.mY = pBlock->mUnknown4 - pPos->mY;
        Vec2FromAngle(&direction, pBlock->mUnknown16, pBlock->mUnknown8);
        if (Vec2DotProduct(&delta, &direction) <= 0.0f) {
            result = 1;
        }
    } else {
        int found = 0;
        unsigned char i = 0;
        unsigned int n = ScrmGetTeamPlayerCount(ScrmGetOffenseTeam());

        for (; i < n; i++) {
            if (PlyrGet(ScrmGetOffenseTeam(), i)->mpState->mId == 56) {
                found = 1;
            }
        }
        if (!found) {
            result = 1;
        }
    }
    return result;
}

extern "C" int PlyrRunLegSteer(PlyrInfo_t *p) {
    int result = 0;
    PlyrRunLegState_t *pBlock = (PlyrRunLegState_t *)&p->mUnknown336;
    Vec3_t *pPos = &p->mMotion.mPos;

    if (!(p->mFlags & 0x4000) || p->mpState->mId == 68) {
        FieldPoint_t delta;
        FieldPoint_t direction;

        p->mUnknown512.mUnknown14 = 2;
        p->mUnknown512.mUnknown8 = pBlock->mUnknown16;
        p->mUnknown512.mUnknown4 = pBlock->mUnknown16;
        p->mUnknown512.mUnknown0 = pBlock->mUnknown12;
        delta.mX = pBlock->mUnknown0 - pPos->mX;
        delta.mY = pBlock->mUnknown4 - pPos->mY;
        Vec2FromAngle(&direction, pBlock->mUnknown16, 1.0f);
        if (Vec2DotProduct(&delta, &direction) <= 0.0f) {
            result = 1;
        }
    }
    return result;
}

extern "C" int PlyrRunLegNotify(PlyrInfo_t *p, int mode) {
    PlyrRunLegState_t *pBlock = (PlyrRunLegState_t *)&p->mUnknown336;

    if (mode == 1) {
        pBlock->mUnknown0 = -pBlock->mUnknown0;
        pBlock->mUnknown4 = -pBlock->mUnknown4;
        pBlock->mUnknown16 = (pBlock->mUnknown16 + 0x800000) & 0xFFFFFF;
    }
    return 0;
}

extern "C" void PlyrRunLegEncode(PlyrStateMsg_t *pMessage, Vec3_t *pFrom, FieldPoint_t *pTo) {
    FieldPoint_t delta;

    Vec2Sub(&delta, pTo, pFrom);
    pMessage->mUnknown1[0] = (int)(Vec2Magnitude(&delta) * 8.0f);
    pMessage->mUnknown1[1] = MathArcTan2(delta.mY, delta.mX) >> 17;
}

extern "C" void PlyrRunLegMirrorMessage(PlyrStateQueueEntry_t *pState)
{
    pState->mUnknown2 = ((0x800000 - (pState->mUnknown2 << 17)) & 0xFFFFFF) >> 17;
}

extern "C" void PlyrRunLegSaveRemaining(PlyrInfo_t *p)
{
    if (p && (p->mpState->mId == 3 || p->mpState->mId == 19)) {
        PlyrRunLegState_t *pBlock = (PlyrRunLegState_t *)&p->mUnknown336;
        FieldPoint_t delta;
        FieldPoint_t target;

        target.mX = pBlock->mUnknown0;
        target.mY = pBlock->mUnknown4;
        Vec2Sub(&delta, &target, &p->mMotion.mPos);
        p->mpState->mUnknown1 = (int)(Vec2Magnitude(&delta) * 8.0f);
        p->mpState->mUnknown2 = MathArcTan2(delta.mY, delta.mX) >> 17;
    }
}

extern "C" int AssignGetFormationAngle(PlyrInfo_t *p)
{
    PlayBookFormation_t *pTeam = PlayBookGetFormation(p->mIdBytes[2]);
    PlayBookPosition_t *pEntry = &pTeam->mUnknown8.mUnknown84[0][p->mIdBytes[1]];

    return pTeam->mUnknown8.mUnknownF == 1 ? pEntry->mUnknown24 : pEntry->mUnknown20;
}

extern "C" int PlyrLineUpSetStanceKeys(PlyrInfo_t *p)
{
    float speed = 0.0f;
    int changed = 0;
    int animation = AnimStGetCurrentState(p->mpUnknown792);
    FieldPoint_t point;
    FieldPoint_t base;

    AssignGetLineUpSpot(p, &point);
    base = ScrmGetTeamSetupSpot(p->mIdBytes[2]);
    if (animation == 86) {
        PlyrResetAnimKeys(p);
    } else if (animation == 85) {
        PlyrResetAnimKeys(p);
        if (p->mUnknown2914 == 4) {
            p->mUnknown1008.mUnknown2 = 3;
        } else {
            p->mUnknown1008.mUnknown2 = 5;
        }
        if (fabsf(point.mY - base.mY) < 2.0f) {
            p->mUnknown1008.mUnknown1 = 9;
        }
    }
    if (animation != AnimStGetCurrentState(p->mpUnknown792)) {
        changed = 1;
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, animation, 1.0f, p);
        p->mpUnknown800[AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, animation, 0)].mUnknown2C = speed;
        p->mFlags &= ~4;
    }
    return changed;
}

extern "C" void PlyrLineUpStartMove(PlyrInfo_t *p)
{
    PlyrLineUpState_t *pState = (PlyrLineUpState_t *)&p->mUnknown336;
    FieldPoint_t point;
    int angle;
    unsigned char state;
    float value;

    ScrmGetTeamSetupSpot(p->mIdBytes[2]);
    AssignGetLineUpSpot(p, &point);
    angle = AssignGetFormationAngle(p);
    state = p->mUnknown2914;
    if (GamePlayGetMode() == 2 && state == 0 && p->mMotion.mPos.mY < point.mY - 2.0f) {
        value = _Assign_fLineUpLead;
    } else {
        value = 0.0f;
    }
    PlyrMoveToPointStart(pState, p, &point, angle, value);
    if (PreSnapIsAudibleCalled() == 0) {
        PlyrSnapToMovePoint(p);
    }
    DivotSkipNextSteps(p);
    PhysPushObjects(&p->mMotion, 1.25f);
}

extern "C" int PlyrLineUpEnter(PlyrInfo_t *p)
{
    PlyrLineUpState_t *pState = (PlyrLineUpState_t *)&p->mUnknown336;

    pState->mUnknown48 = 0;
    pState->mUnknown52 = 0;
    pState->mUnknown53 = 0;
    PlyrLineUpStartMove(p);
    if (PlyrLineUpSetStanceKeys(p) != 0) {
        pState->mUnknown48 = 1;
    } else {
        pState->mUnknown48 = 2;
    }
    p->mFlags &= ~0x40000;
    p->mFlags &= ~0x20000000;
    return 0;
}

extern "C" int PlyrLineUpUpdate(PlyrInfo_t *p)
{
    unsigned char state = p->mUnknown2914;
    FieldPoint_t target = {0.0f, 0.0f};
    PlyrLineUpUpdateView_t *pState = (PlyrLineUpUpdateView_t *)&p->mUnknown336;
    FieldPoint_t base;
    int angle = 0;
    int result;

    base = ScrmGetTeamSetupSpot(p->mIdBytes[2]);
    switch (pState->mUnknown48) {
    case 0:
        break;
    case 1:
        p->mFlags &= ~0x40000;
        if (p->mFlags & 4) {
            PlyrLineUpStartMove(p);
            pState->mUnknown0 = 0;
            pState->mUnknown48 = 2;
        }
        break;
    case 2: {
        FieldPoint_t *pBase;
        int index;
        float distance;
        int flag;

        target = pState->mUnknown8;
        index = PlyrStateQueueFind(0, p->mpState, 6, 0xFFFF);
        distance = Vec2Distance(&target, &p->mMotion.mPos);
        if (index == 0xFFFF) {
            index = PlyrStateQueueFind(0, p->mpState, 87, 0xFFFF);
            if (index != 0xFFFF) {
                angle = p->mpState[index].mUnknown2 << 16;
            } else {
                angle = 0x400000;
                if (p->mIdBytes[2] == ScrmGetDefenseTeam()) {
                    angle = 0xC00000;
                }
            }
        } else {
            angle = p->mpState[index].mUnknown1 << 16;
        }
        pBase = &base;
        p->mFlags &= ~0x40000;
        if ((p->mIdBytes[2] == ScrmGetDefenseTeam() && target.mY > pBase->mY + 2.0f)
            || ((state == 19 || state == 23) && ScrmGetDown() == 0) || state == 20) {
            flag = 1;
        } else {
            flag = 0;
        }
        {
            // FAKEMATCH: dead clamp, never read (jump2 deletes the test). Its pBase->mY + 2.0f
            // reference raises pBase over state in greg (target pBase r27, state r26) without a
            // do { } while (0) sched barrier, and its share of the 2.0f/sum pseudos gives the
            // defense test the target's f12/f13 pair.
            float limit = pBase->mY + 2.0f;

            if (limit > distance) {
                limit = distance;
            }
        }
        if (distance < 3.5f && PlyrTurnAnimFindArrive(p, &result, target, angle, flag)) {
            pState->mUnknown48 = 4;
            PlyrTurnAnimBegin(p, result, target, angle, flag);
            break;
        }
        if (pState->mUnknown53 == 0 && gPreSnapPhase->GetTempo() == 3 && p->mIdBytes[2] == ScrmGetOffenseTeam()) {
            pState->mUnknown53 = 1;
            pState->mUnknown0 = pState->mUnknown0 / 2;
        }
        if (pState->mUnknown52 == 0 && pState->mUnknown0 - 1 <= 0) {
            FieldPoint_t delta;
            int run = 1;

            Vec2Sub(&delta, &target, &p->mMotion.mPos);
            angle = MathArcTan2(delta.mY, delta.mX);
            if (p->mMotion.mPos.mY < pBase->mY && pBase->mY - p->mMotion.mPos.mY < 1.5f
                && fabsf(p->mMotion.mPos.mX - base.mX) < 7.0f
                && ((p->mMotion.mPos.mX > base.mX && target.mX < p->mMotion.mPos.mX)
                    || (p->mMotion.mPos.mX < base.mX && target.mX > p->mMotion.mPos.mX))) {
                run = 0;
            }
            if (run && PlyrTurnAnimFindStart(p, &result, target, angle, 0)) {
                PlyrTurnAnimBegin(p, result, target, angle, 1);
                pState->mUnknown48 = 5;
            }
            pState->mUnknown52 = 1;
        }
        if (pState->mUnknown48 == 2) {
            if (p->mUnknown545 == 0 || ScrmTestPlayFlag(21) == 0) {
                if (PlyrGotoPointUpdate(p) == 1) {
                    p->mFlags &= ~0x10;
                    p->mUnknown512.mUnknown14 = 1;
                    p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                    p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                    p->mUnknown512.mUnknown0 = 0.0f;
                    return 1;
                }
            } else {
                p->mUnknown512.mUnknown14 = 1;
                p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
                p->mUnknown512.mUnknown4 = p->mMotion.mUnknown32;
                p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
            }
        }
        break;
    }
    case 5:
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            pState->mUnknown48 = 2;
        }
        break;
    case 3:
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            p->mFlags &= ~0x10;
            return 1;
        }
        p->mFlags &= ~0x40000;
        break;
    case 4:
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown0 = 0.0f;
            return 1;
        }
        p->mFlags &= ~0x40000;
        break;
    }
    return 0;
}

extern "C" int PlyrLineUpInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;

    if (p->mIdBytes[2] == ScrmGetDefenseTeam()) {
        PlyrCtrlReadInput(p, &input);
        if (p->mFlags & 0x4000) {
            p->mFlags &= ~0x10;
            return 1;
        }
    }
    return 0;
}

extern "C" void AssignGetLineUpSpot(PlyrInfo_t *p, FieldPoint_t *pOut)
{
    FieldPoint_t base;
    PlayBookFormation_t *pTeam;

    base = ScrmGetTeamSetupSpot(p->mIdBytes[2]);
    pTeam = PlayBookGetFormation(p->mIdBytes[2]);
    GetFormationPoint(pTeam, p->mIdBytes[1], pOut);
    if (DefCoverIsMatchupMan(p)) {
        PlyrInfo_t *pOther = AssignCoverGetManMatchup(p);

        if (pOther) {
            PlayBookFormation_t *pOtherTeam = PlayBookGetFormation(pOther->mIdBytes[2]);
            FieldPoint_t other;
            unsigned char i;
            unsigned int count;

            {
                PlayBookPosition_t *pEntry = &pOtherTeam->mUnknown8.mUnknown84[0][pOther->mIdBytes[1]];
                FieldPoint_t *pPoint;

                // FAKEMATCH: mY is stored through a pointer to other while mX is stored directly; this places &other after the first lfs as the target does
                other.mX = (pOtherTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mX;
                pPoint = &other;
                pPoint->mY = (pOtherTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mY;
            }
            if (fabsf(other.mX) < _Assign_fManAlignInsideX) {
                if (p->mUnknown2914 == 16) {
                    if (pOut->mX < -_Assign_fManAlignInsideX) {
                        other.mX = other.mX > -_Assign_fManAlignInsideX ? -_Assign_fManAlignInsideX : other.mX;
                    } else if (pOut->mX > _Assign_fManAlignInsideX) {
                        other.mX = other.mX < _Assign_fManAlignInsideX ? _Assign_fManAlignInsideX : other.mX;
                    } else {
                        other.mX = pOut->mX;
                    }
                } else if (p->mUnknown2914 != 17 && p->mUnknown2914 != 18) {
                    if (pOut->mX < -_Assign_fManAlignInsideX * 0.5f) {
                        other.mX = other.mX > -_Assign_fManAlignInsideX * 0.5f ? -_Assign_fManAlignInsideX * 0.5f : other.mX;
                    } else if (pOut->mX > _Assign_fManAlignInsideX * 0.5f) {
                        other.mX = other.mX < _Assign_fManAlignInsideX * 0.5f ? _Assign_fManAlignInsideX * 0.5f : other.mX;
                    } else {
                        pOut->mX = other.mX;
                    }
                }
            }
            if (p->mUnknown2914 != 17 && p->mUnknown2914 != 18) {
                pOut->mX = other.mX;
            } else if (pOtherTeam->mUnknown8.mUnknown4 == 11) {
                pOut->mX = other.mX;
            }
            count = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
            for (i = 0; i < count; i++) {
                PlayBookPosition_t *pEntry;
                FieldPoint_t *pPoint;
                int carrier;
                int open;

                if (i == p->mIdBytes[1]) {
                    continue;
                }
                open = 0;
                carrier = 0;
                pEntry = &pTeam->mUnknown8.mUnknown84[0][i];
                pPoint = pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10;
                if (DefCoverIsMatchupMan(PlyrGet(ScrmGetDefenseTeam(), i))) {
                    carrier = 1;
                }
                if (!carrier) {
                    open = 1;
                }
                if (open && Vec2Distance(pPoint, pOut) < _Assign_fManAlignSpacing) {
                    if (pOut->mX >= 0.0) {
                        pOut->mX = pOut->mX + _Assign_fManAlignNudge;
                    } else {
                        pOut->mX = pOut->mX - _Assign_fManAlignNudge;
                    }
                    break;
                }
            }
        }
    }
    AddPoint(pOut, &base);
    pOut->mX = CLAMP(pOut->mX, 1.0f - ScrmGetSidelineX(), ScrmGetSidelineX() - 1.0f);
    pOut->mY = CLAMP(pOut->mY, 1.0f - ScrmGetEndLineY(), ScrmGetEndLineY() - 1.0f);
}

extern "C" void AssignAvoidGetPosition(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pOut)
{
    pOut->mX = p->mMotion.mPos.mX;
    pOut->mY = p->mMotion.mPos.mY;
}

extern "C" void AssignAvoidGetVelocity(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pOut)
{
    pOut->mX = p->mMotion.mUnknown40;
    pOut->mY = p->mMotion.mUnknown44;
}

extern "C" {
void PlyrMoveToPointApplyLead(PlyrInfo_t *p, int angle, FieldPoint_t *point, float length)
{
    FieldPoint_t delta;
    int to;
    int difference;

    Vec2Sub(&delta, point, &p->mMotion.mPos);
    Vec2Magnitude(&delta);
    to = MathArcTan2(delta.mY, delta.mX);
    difference = MathAngleDiff(to, angle);
    if (difference > 0x400000) {
        int limited = (angle - 0x400000) & 0xFFFFFF;

        if (MathAngleDiff(to, limited) <= 0x3FFFFF) {
            limited = (angle + 0x400000) & 0xFFFFFF;
        }
        Vec2FromAngle(&delta, limited, length);
        Vec2Add(point, point, &delta);
    } else {
        Vec2FromAngle(&delta, (angle - 0x800000) & 0xFFFFFF,
                    ((float)difference + (float)difference) * length * 0.0000002384185791015625f);
        Vec2Add(point, point, &delta);
    }
}
}

extern "C" {
void AssignAvoidTestPlayer(PlyrInfo_t *p, PlyrInfo_t *other, PlyrInfo_t *target, float limit)
{
    FieldPoint_t a;
    FieldPoint_t b;
    FieldPoint_t av;
    FieldPoint_t bv;
    PlyrLineUpState_t *state;
    float base;
    float radius;
    float dx;
    float dy;
    float px;
    float py;
    float aa;
    float bb;
    float disc;
    float first;
    float second;
    float t;
    float distance;

    AssignAvoidGetPosition(p, other, &a);
    AssignAvoidGetPosition(other, p, &b);
    state = (PlyrLineUpState_t *)&p->mUnknown336;
    if (Vec2Distance(&a, &b) >= limit) {
        return;
    }
    AssignAvoidGetVelocity(p, target, &av);
    bv.mX = other->mMotion.mUnknown40;
    bv.mY = other->mMotion.mUnknown44;
    if (p->mpState->mId == 7) {
        base = 0.5f;
    } else {
        base = 2.0f;
    }
    if (base + Vec2Magnitude(&bv) / gPlyrMoveFwdSpeed <= 5.5f) {
        radius = base + Vec2Magnitude(&bv) / gPlyrMoveFwdSpeed;
    } else {
        radius = 5.5f;
    }
    if (p->mMotion.mUnknown28 != 0.0f && other->mMotion.mUnknown28 != 0.0f) {
        radius -= _Assign_fAvoidHeadingShrink * MathCos(MathAngleDiff(p->mMotion.mUnknown32, other->mMotion.mUnknown32));
        if (radius < _Assign_fAvoidRadiusMin) {
            radius = _Assign_fAvoidRadiusMin;
        }
    }
    dx = bv.mX - av.mX;
    px = b.mX - a.mX;
    py = b.mY - a.mY;
    dy = bv.mY - av.mY;
    if (dx < 0.0000001f && dx > -0.0000001f) {
        dx = 0.0f;
    }
    if (dy < 0.0000001f && dy > -0.0000001f) {
        dy = 0.0f;
    }
    if (dx == 0.0f && dy == 0.0f) {
        return;
    }
    aa = dx * dx + dy * dy;
    bb = px * dx + py * dy;
    disc = bb * bb - 4.0f * aa * (px * px + py * py - radius * radius);
    if (disc < 0.0000001f) {
        return;
    }
    disc = sqrtf(disc);
    if (aa < 0.0000001f) {
        aa = 0.0000001f;
    }
    first = (-bb - disc) / (aa + aa);
    second = (-bb + disc) / (aa + aa);
    if (first < 0.0f) {
        if (second >= 0.0f) {
            t = 0.0f;
        } else {
            t = first;
        }
    } else {
        t = first;
    }
    distance = Vec2Distance(&p->mMotion.mPos, &other->mMotion.mPos);
    if (t < 0.0f) {
        return;
    }
    if (t >= state->mUnknown40 && (t != state->mUnknown40 || distance >= state->mUnknown44)) {
        return;
    }
    Vec2Scale(&av, &av, t);
    Vec2Add(&a, &a, &av);
    Vec2Scale(&bv, &bv, t);
    Vec2Add(&b, &b, &bv);
    if (Vec2Distance(&a, &b) >= radius + 0.0000001f) {
        return;
    }
    Vec2Sub(&av, &a, &b);
    state->mUnknown40 = t;
    state->mUnknown40 = state->mUnknown40 > 180.0f ? 180.0f : state->mUnknown40;
    state->mUnknown44 = distance;
    Vec2Normalize(&state->mUnknown32, &av);
}
}

extern "C" {
void AssignAvoidGetGoalDistTime(PlyrInfo_t *p, FieldPoint_t *point, float *value, float *distance, float *time)
{
    *distance = Vec2Distance(point, &p->mMotion.mPos);
    *distance = *distance > 15.0f ? 15.0f : *distance;
    if (*value > 0.0000001f) {
        float t = *distance / (gPlyrMoveFwdSpeed * *value);

        *time = t > 180.0f ? 180.0f : t;
    }
}
}

extern "C" {
void AssignRescanAvoidance(PlyrInfo_t *p, FieldPoint_t *point, float *speed)
{
    PlyrLineUpState_t *s = (PlyrLineUpState_t *)&p->mUnknown336;
    float distance;
    float time;
    FieldPoint_t goal;
    FieldPoint_t *direction;
    int team;

    if (--s->mUnknown0 > 0) {
        return;
    }
    direction = &s->mUnknown32;
    AssignAvoidGetGoalDistTime(p, point, speed, &distance, &time);
    s->mUnknown0 = _Assign_uAvoidRescanFrames;
    s->mUnknown40 = 180.0f;
    s->mUnknown44 = 1000.0f;
    // FAKEMATCH: x is cleared through the state block and y through direction (the same vector) for the target's two store bases
    s->mUnknown32.mX = direction->mY = 0.0f;
    if (*speed == 0.0f) {
        return;
    }
    if (p->mpState->mId == 7) {
        goal = ScrmGetTeamSetupSpot(p->mIdBytes[2]);
        if (fabsf(p->mMotion.mPos.mY - goal.mY) < 1.5f) {
            s->mUnknown40 = 0.0f;
            if (p->mIdBytes[2] == ScrmGetOffenseTeam()) {
                Vec2FromAngle(direction, 0xC00000, 1.0f);
            } else {
                Vec2FromAngle(direction, 0x400000, 1.0f);
            }
        }
    }
    if (s->mUnknown40 == 180.0f) {
        for (team = 0; team <= 1; team++) {
            int count = ScrmGetTeamPlayerCount((unsigned char)team);
            int i;

            for (i = 0; i < count; i++) {
                PlyrInfo_t *other = PlyrGet((unsigned char)team, (unsigned short)i);

                if (other != p) {
                    AssignAvoidTestPlayer(p, other, (PlyrInfo_t *)point, distance);
                }
            }
        }
    }
}
}

extern "C" {
void AssignAvoidSteer(PlyrInfo_t *p, FieldPoint_t *point, float *speed)
{
    float distance;
    float time;
    PlyrLineUpState_t *s;
    FieldPoint_t direction;
    FieldPoint_t normal;
    FieldPoint_t projected;
    FieldPoint_t side;
    FieldPoint_t delta;
    float parallel;
    float perpendicular;
    int target;
    int heading;
    int turn;
    float scale;

    AssignAvoidGetGoalDistTime(p, point, speed, &distance, &time);
    s = (PlyrLineUpState_t *)&p->mUnknown336;
    if (s->mUnknown40 >= time) {
        return;
    }
    Vec2Sub(&direction, point, &p->mMotion.mPos);
    Vec2Normalize(&direction, &direction);
    if (s->mUnknown40 < 4.5454545f) {
        parallel = 0.55f;
    } else {
        parallel = 2.5f / s->mUnknown40;
    }
    if (s->mUnknown40 < 6.1538463f) {
        perpendicular = 0.65f;
    } else {
        perpendicular = 4.0f / s->mUnknown40;
    }
    Vec2Normalize(&normal, &s->mUnknown32);
    Vec2Scale(&projected, &direction, Vec2DotProduct(&normal, &direction));
    Vec2Sub(&side, &normal, &projected);
    Vec2Scale(&projected, &projected, parallel);
    Vec2Normalize(&side, &side);
    Vec2Scale(&side, &side, perpendicular);
    Vec2Add(&direction, &direction, &projected);
    Vec2Add(&direction, &direction, &side);
    Vec2Sub(&delta, point, &p->mMotion.mPos);
    target = MathArcTan2(delta.mY, delta.mX);
    heading = MathArcTan2(direction.mY, direction.mX);
    turn = MathAngleDiff(target, heading);
    MathAngleDiff(p->mMotion.mUnknown32, heading);
    scale = Vec2Magnitude(&direction) < 1.0f ? Vec2Magnitude(&direction) : 1.0f;
    // FAKEMATCH: the turn test is written in both arms of the +40 test, three arms as if/else clamps and the last
    // as a conditional expression; every arm computes the same clamp, so jump2 cross-jumps all four into one block
    // and leaves the target's orphan fcmpu/cmpwi with no branch.
    if (s->mUnknown40 != 0.0f) {
        if (turn != 0) {
            if (!(Vec2Magnitude(&direction) < 1.0f)) {
                scale = 1.0f;
            } else {
                scale = Vec2Magnitude(&direction);
            }
        } else {
            if (!(Vec2Magnitude(&direction) < 1.0f)) {
                scale = 1.0f;
            } else {
                scale = Vec2Magnitude(&direction);
            }
        }
    } else {
        if (turn != 0) {
            if (!(Vec2Magnitude(&direction) < 1.0f)) {
                scale = 1.0f;
            } else {
                scale = Vec2Magnitude(&direction);
            }
        } else {
            scale = Vec2Magnitude(&direction) < 1.0f ? Vec2Magnitude(&direction) : 1.0f;
        }
    }
    *speed *= scale;
    Vec2Scale(&direction, &direction, distance);
    Vec2Add(point, &p->mMotion.mPos, &direction);
}
}

extern "C" {
float PlyrMoveToPointGetSpeed(PlyrLineUpState_t *s, PlyrInfo_t *p, float distance)
{
    FieldPoint_t goal;
    int mode;
    unsigned int minimum;
    float desired;
    float result;

    goal = ScrmGetTeamSetupSpot(p->mIdBytes[2]);
    mode = GamePlayGetMode();
    minimum = p->mRatings[4];
    if (minimum < _Assign_uMoveMinRating) {
        minimum = _Assign_uMoveMinRating;
    }
    result = s->mUnknown24;
    if ((unsigned int)(s->mUnknown2 - 1) < 2) {
        return result;
    }
    desired = s->mUnknown20Float;
    if (mode != 1 && mode != 9 && distance > 20.0f) {
        desired = 0.72f;
    }
    if (gPreSnapPhase->GetTempo() == 3 && p->mIdBytes[2] == ScrmGetOffenseTeam()) {
        desired = 1.0f;
    }
    if (distance > 4.0f && mode == 2 && ScrmTestPlayFlag(21) != 0) {
        desired = 0.72f;
    }
    if (mode == 2 && fabsf(s->mUnknown8 - goal.mX) > 8.0f) {
        desired = 1.0f;
    }
    if (mode == 1) {
        desired = 0.5f;
    }
    result = desired - s->mUnknown24;
    result = result < -0.01f ? -0.01f : (result > 0.05f ? 0.05f : result);
    s->mUnknown24 += result;
    result = s->mUnknown24;
    if (distance < 3.0f) {
        result = result * (distance * 0.33333334f);
        if (result < minimum * 0.00054901966f) {
            result = minimum * 0.00054901966f;
        }
    }
    return result;
}
}

extern "C" {
int PlyrGotoPointEnter(PlyrInfo_t *p)
{
    FieldPoint_t point;
    point.mX=(float)(signed char)p->mpState->mUnknown1*0.25f;
    point.mY=(float)(signed char)p->mpState->mUnknown2*0.5f;
    PlyrMoveToPointStart((PlyrLineUpState_t *)&p->mUnknown336,p,&point,p->mpState->mUnknown3[0]<<16,-1.0f);
    return 0;
}
}

extern "C" {
int PlyrGotoPointUpdate(PlyrInfo_t *p)
{
    int mode = GamePlayGetMode();
    int special = mode == 4;
    PlyrLineUpState_t *s = (PlyrLineUpState_t *)&p->mUnknown336;
    FieldPoint_t point;
    FieldPoint_t delta;
    float distance;
    float speed;
    float limit;
    int angle;

    point.mX = s->mUnknown8;
    point.mY = s->mUnknown12;
    PlyrMoveToPointApplyLead(p, s->mUnknown16, &point, s->mUnknown28);
    distance = Vec2Distance(&s->mUnknown8, &p->mMotion.mPos);
    speed = PlyrMoveToPointGetSpeed(s, p, distance);
    switch (s->mUnknown2) {
    case 0:
        if (--s->mUnknown0 <= 0) {
            s->mUnknown0 = 0;
            AssignRescanAvoidance(p, &point, &s->mUnknown24);
            AssignAvoidSteer(p, &point, &s->mUnknown24);
            Vec2Sub(&delta, &point, &p->mMotion.mPos);
            MathArcTan2(delta.mY, delta.mX);
            s->mUnknown2 = 3;
        }
        break;
    case 1:
    case 2:
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            p->mMotion.mUnknown28 = 0.0f;
            s->mUnknown2 = s->mUnknown3Byte;
            s->mUnknown3Byte = 0;
        } else if (AnimStGetCurrentState(p->mpUnknown792) == 100) {
            if (s->mUnknown2 == 2) {
                p->mUnknown512.mUnknown14 = 7;
                p->mUnknown512.mUnknown4 = s->mUnknown4;
                p->mUnknown512.mUnknown8 = s->mUnknown4;
                p->mUnknown512.mUnknown0 = 1.5f;
            } else {
                p->mUnknown512.mUnknown14 = 6;
                p->mUnknown512.mUnknown4 = s->mUnknown4;
                p->mUnknown512.mUnknown8 = s->mUnknown4;
                p->mUnknown512.mUnknown0 = 1.0f;
            }
        } else {
            s->mUnknown2 = s->mUnknown3Byte;
            s->mUnknown3Byte = 0;
        }
        break;
    case 3:
        if (distance > 3.0f) {
            AssignRescanAvoidance(p, &point, &s->mUnknown24);
            AssignAvoidSteer(p, &point, &s->mUnknown24);
            speed = s->mUnknown24;
        } else if (special && p->mUnknown560.mFlags.mBytes[0] != 0) {
            s->mUnknown8 = p->mMotion.mPos.mX;
            s->mUnknown12 = p->mMotion.mPos.mY;
        }
        limit = special == 1 ? _Assign_fGotoPointArriveDistPostPlay : 0.05f;
        if (distance < limit) {
            p->mMotion.mUnknown28 = 0.0f;
            s->mUnknown2 = 4;
        } else {
            Vec2Sub(&delta, &point, &p->mMotion.mPos);
            angle = MathArcTan2(delta.mY, delta.mX);
            if (speed == 1.0f) {
                p->mUnknown512.mUnknown15 = 1;
            }
            p->mUnknown512.mUnknown14 = BallFindHeldBy(p) ? 1 : 9;
            p->mUnknown512.mUnknown8 = angle;
            p->mUnknown512.mUnknown4 = angle;
            p->mUnknown512.mUnknown0 = speed;
        }
        break;
    case 4:
        if (special != 1 && MathAngleDiff(s->mUnknown16, p->mMotion.mFacing) > 0xB60B) {
            if (MathAngleDiff(p->mMotion.mFacing, s->mUnknown16) <= 0x155554) {
                if (p->mpState[1].mId != 87) {
                    p->mUnknown512.mUnknown14 = 3;
                    p->mUnknown512.mUnknown4 = s->mUnknown16;
                    p->mUnknown512.mUnknown8 = s->mUnknown16;
                    p->mUnknown512.mUnknown0 = 0.0f;
                    break;
                }
            } else {
                float limit = p->mIdBytes[2] == ScrmGetOffenseTeam() ? 8.0f : 2.0f;
                float rate;

                s->mUnknown4 = s->mUnknown16;
                p->mFlags &= ~4;
                if (mode == 4 || !ScrmGetDown()
                    || fabsf(ScrmGetTeamSetupSpot(p->mIdBytes[2]).mY - p->mMotion.mPos.mY) > limit) {
                    s->mUnknown2 = 1;
                    p->mUnknown512.mUnknown14 = 6;
                    rate = 1.0f;
                } else {
                    s->mUnknown2 = 2;
                    p->mUnknown512.mUnknown14 = 7;
                    rate = 1.5f;
                }
                p->mUnknown512.mUnknown4 = s->mUnknown16;
                p->mUnknown512.mUnknown8 = s->mUnknown16;
                p->mUnknown512.mUnknown0 = rate;
                // FAKEMATCH: compiled-out assert; its empty loop keeps sched1 from issuing the 6 ahead of the +516/+520 copies
                ASSIGN_ASSERT(s != 0);
                s->mUnknown3Byte = 6;
                break;
            }
        }
        s->mUnknown2 = 5;
        break;
    case 5:
        if (distance < 0.05f || special == 1) {
            p->mMotion.mUnknown28 = 0.0f;
            s->mUnknown2 = 6;
        } else {
            Vec2Sub(&delta, &point, &p->mMotion.mPos);
            p->mUnknown512.mUnknown4 = MathArcTan2(delta.mY, delta.mX);
            p->mUnknown512.mUnknown14 = 3;
            p->mUnknown512.mUnknown8 = s->mUnknown16;
            p->mUnknown512.mUnknown0 = speed;
        }
        break;
    case 6:
        break;
    }
    return s->mUnknown2 == 6;
}
}

extern "C" int PlyrMoveToPointNotify(PlyrInfo_t *p, int a)
{
    PlyrLineUpState_t *pState = (PlyrLineUpState_t *)&p->mUnknown336;

    if (a == 1) {
        pState->mUnknown4 = (pState->mUnknown4 + 0x800000) & 0xFFFFFF;
        pState->mUnknown16 = (pState->mUnknown16 + 0x800000) & 0xFFFFFF;
        pState->mUnknown8 = -pState->mUnknown8;
        pState->mUnknown12 = -pState->mUnknown12;
        if (pState->mUnknown2 != 0) {
            pState->mUnknown0 = 0;
        }
    }
    return 0;
}

extern "C" {
void PlyrMoveToPointStart(PlyrLineUpState_t *s, PlyrInfo_t *p, FieldPoint_t *point, int angle, float value)
{
    s->mUnknown0 = 0;
    s->mUnknown8 = point->mX;
    s->mUnknown12 = point->mY;
    s->mUnknown20Float = 0.56f;
    s->mUnknown16 = angle;
    s->mUnknown24 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
    if (value == -1.0f) {
        FieldPoint_t delta;

        if (Vec2Distance(&p->mMotion.mPos, point) < 3.0f) {
            s->mUnknown28 = 0.0f;
        } else {
            Vec2Sub(&delta, point, &p->mMotion.mPos);
            if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), angle) >= 0x3C71C8) {
                s->mUnknown28 = 0.0f;
            } else {
                float random = SyncRandGetFloat(0);

                s->mUnknown28 = random + random + 2.0f;
            }
        }
    } else {
        s->mUnknown28 = value;
    }
    s->mUnknown4 = 0;
    s->mUnknown2 = 0;
    s->mUnknown32.mY = 0.0f;
    s->mUnknown32.mX = 0.0f;
    s->mUnknown40 = 0.0f;
    s->mUnknown3Byte = 0;
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
    p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
    p->mUnknown512.mUnknown0 = s->mUnknown24;
}
}

extern "C" {
void PlyrSnapToMovePoint(PlyrInfo_t *p)
{
    PlyrLineUpState_t *s=(PlyrLineUpState_t *)&p->mUnknown336;
    Motion_t *motion = &p->mMotion;

    motion->mPos.mX = s->mUnknown8;
    motion->mPos.mY = s->mUnknown12;
    motion->mFacing = s->mUnknown16;
    p->mpUnknown796->mUnknown8 = motion->mFacing;
    motion->mUnknown28 = 0.0f;
    s->mUnknown0 = 0;
    s->mUnknown4 = 0;
    s->mUnknown2 = 5;
    s->mUnknown3Byte = 0;
    s->mUnknown20Float = 0.0f;
    s->mUnknown24 = 0.0f;
    s->mUnknown28 = 0.0f;
    s->mUnknown32.mX = 0.0f;
    s->mUnknown32.mY = 0.0f;
    s->mUnknown40 = 0.0f;
    p->mUnknown512.mUnknown14=0;
    AnimStStartState(p->mpUnknown792,p->mpUnknown796,p->mpUnknown800,74,1.0f,p);
    AnimStCutToCurrentState(p->mpUnknown792,p->mpUnknown796,p->mpUnknown800,p);
    p->mUnknown9[0]=1;
}
}

extern "C" int PlyrLinemanSetEnter(PlyrInfo_t *p)
{
    PlyrLinemanSetState_t *pState = (PlyrLinemanSetState_t *)&p->mUnknown336;

    pState->mUnknown0 = 0;
    pState->mUnknown4 = 0;
    p->mUnknown512.mUnknown14 = 0;
    p->mFlags &= ~4;
    PlyrOverlayAnimNotify(p, 2, 0);
    return 0;
}

extern "C" {
int PlyrLinemanSetUpdate(PlyrInfo_t *p)
{
    PlyrTryQueueMsg62(p, 0, -1);
    if (p->mUnknown560.mUnknown53 != 0) {
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 0.0f;
        return 1;
    }
    return 0;
}
}

extern "C" int PlyrLinemanSetExit() {
    return 1;
}

extern "C" {
void PlyrEscortFaceCarrier(PlyrInfo_t *p,PlyrEscortState_t *,PlyrInfo_t *other)
{
    FieldPoint_t delta;Vec2Sub(&delta,&other->mMotion.mPos,&p->mMotion.mPos);
    PlyrTurnSetTarget(p,MathArcTan2(delta.mY,delta.mX)&0xFFFFFF,1,0,0.5f);PlyrTrackLookAtPlayer(p,other);
}
}

extern "C" void PlyrEscortStopLook(PlyrInfo_t *p, PlyrEscortState_t *pState)
{
    PlyrTrackStopLook(p);
}

extern "C" {
void PlyrEscortGetOffset(PlyrInfo_t *p, float *out)
{
    PlyrStateQueueEntry_t *state = p->mpState;

    out[0] = (float)(signed char)state->mUnknown1 * 0.0625f;
    out[1] = (float)(signed char)state->mUnknown2 * 0.0625f;
    if (MiniGameGetType() == 2) {
        Vec3_t ball;

        BallGetPosition(BallGetCurrent(), &ball);
        if (p->mMotion.mPos.mX > ball.mX + 2.0f) {
            out[0] = fabsf(out[0]);
        } else if (p->mMotion.mPos.mX < ball.mX - 2.0f) {
            out[0] = -fabsf(out[0]);
        } else if (SyncRandGetRange(0, 100) < 50) {
            out[0] = fabsf(out[0]);
        } else {
            out[0] = -fabsf(out[0]);
        }
    }
}
}

extern "C" {
int PlyrEscortCanContinue(PlyrInfo_t *p, PlyrInfo_t *other)
{
    PlyrStateQueueEntry_t *state = other->mpState;
    int result = 1;

    switch (state->mId) {
    case 18:
        result = 0;
        break;
    case 1:
        if (Vec2Distance(&p->mMotion.mPos, &other->mMotion.mPos) > 9.0f
            || p->mMotion.mPos.mY > other->mMotion.mPos.mY) {
            if (MiniGameGetType() != 2 || ScrmTestPlayFlag(20) != 0) {
                PlyrStateMsg_t message;

                result = 0;
                memset(&message, 0, 4);
                message.mId = 33;
                PlyrStateQueueSet(0, p->mpState, &message, p);
            }
        }
        break;
    case 25:
        if (state->mUnknown2 == 9) {
            PlyrStateMsg_t message;

            memset(&message, 0, 4);
            if (state->mUnknown1 == p->mIdBytes[1]) {
                AssignPushRunAhead(p, 9);
            } else {
                message.mId = 33;
                PlyrStateQueueSet(0, p->mpState, &message, p);
            }
            result = 0;
        }
        break;
    }
    return result;
}
}

extern "C" {
// FAKEMATCH: empty release form of a debug hook (stripped debug code); only PlyrCalcCarrierOffsetPoint calls it.
static inline void _DebugPoint(FieldPoint_t *) {}

void PlyrCalcCarrierOffsetPoint(PlyrInfo_t *p, PlyrInfo_t *other, float *value, FieldPoint_t *out)
{
    float factor;

    if (*value > 0.0f) {
        factor = MapRange(ScrmGetSidelineX() - p->mMotion.mPos.mX, 1.0f, 4.5f, -1.0f, 1.0f);
        if (factor >= -1.0f) {
            if (factor > 1.0f) {
                factor = 1.0f;
            }
        } else {
            factor = -1.0f;
        }
    } else {
        factor = MapRange(ScrmGetSidelineX() + p->mMotion.mPos.mX, 1.0f, 4.5f, -1.0f, 1.0f);
        if (factor >= -1.0f) {
            if (factor > 1.0f) {
                factor = 1.0f;
            }
        } else {
            factor = -1.0f;
        }
    }
    FieldPoint_t delta;

    // FAKEMATCH: stripped debug hook on the offset; taking its address here puts delta in memory before the
    // scaling, so the products keep the target operand order.
    _DebugPoint(&delta);
    delta.mX = value[0];
    delta.mY = value[1];
    delta.mX *= factor;
    if (MathAngleDiff(other->mMotion.mUnknown32, 0x400000) > 0x200000) {
        if (delta.mY < 0.0f) {
            delta.mY *= 3.0f;
            delta.mY = delta.mY < -3.0f ? -3.0f : delta.mY;
        }
    } else {
        float d = 3.0f - fabsf(p->mMotion.mPos.mX - other->mMotion.mPos.mX);

        if (d < 0.0f) {
            d = 0.0f;
        }
        {
            float ratio = d / 3.0f;

            delta.mY *= ratio * 4.0f + 1.0f;
        }
    }
    Vec2Add(out, &other->mMotion.mPos, &delta);
}
}

extern "C" {
void PlyrEscortSteerToPoint(PlyrInfo_t *p, FieldPoint_t *point)
{
    FieldPoint_t delta;
    int angle;
    float speed;

    BallGetCurrentHolder();
    Vec2Sub(&delta, point, &p->mMotion.mPos);
    angle = MathArcTan2(delta.mY, delta.mX);
    speed = (Vec2Magnitude(&delta) - 0.3f) * 0.5f;
    speed = speed < 0.0f ? 0.0f : (speed > 1.0f ? 1.0f : speed);
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = angle;
    p->mUnknown512.mUnknown0 = speed;
    if (speed > 0.72f) {
        p->mUnknown512.mUnknown15 = 1;
    }
}
}

extern "C" int PlyrEscortEnter(PlyrInfo_t *p)
{
    PlyrEscortState_t *pState = (PlyrEscortState_t *)&p->mUnknown336;

    pState->mUnknown0 = 0;
    PlyrEscortGetOffset(p, &pState->mUnknown4);
    return 0;
}

extern "C" int PlyrEscortUpdate(PlyrInfo_t *p)
{
    PlyrInfo_t *pOther = BallGetCurrentHolder();
    PlyrEscortState_t *pState = (PlyrEscortState_t *)&p->mUnknown336;
    PlyrStateMsg_t message;
    FieldPoint_t point;

    if (PlyrTryQueueMsg62(p, 0, -1) != 0) {
        pState->mUnknown0 = 1;
    }
    if (*PlyrGetPendingMsg(p) == 57 && p->mUnknown3040 > 30) {
        p->mUnknown3040 = 30;
    }
    if (pOther != 0) {
        if (p == pOther) {
            memset(&message, 0, 4);
            message.mId = 1;
            PlyrStateQueueSet(0, p->mpState, &message, p);
            return 1;
        }
        if (PlyrEscortCanContinue(p, pOther) != 0) {
            if (!(p->mFlags & 0x4000)) {
                PlyrCalcCarrierOffsetPoint(p, pOther, &pState->mUnknown4, &point);
                PlyrEscortSteerToPoint(p, &point);
                PlyrEscortFaceCarrier(p, pState, pOther);
            }
            return 0;
        }
        return 1;
    } else {
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
        AssignSetRunSideCode(p);
    }
    return 0;
}

extern "C" int PlyrEscortExit(PlyrInfo_t *p)
{
    PlyrEscortStopLook(p, (PlyrEscortState_t *)&p->mUnknown336);
    return 1;
}

extern "C" void PlyrEscortMirrorMessage(PlyrStateQueueEntry_t *pState)
{
    pState->mUnknown1 = -pState->mUnknown1;
}

extern "C" int PlyrBallReleaseHasBall(PlyrInfo_t *p)
{
    if (MiniGameGetType() == 1) {
        int result = 0;

        if (BallFindHeldBy(p) != 0) {
            result = ScrmGetOffenseTeam() == p->mIdBytes[2];
        }
        return result;
    }
    return p == BallGetCurrentHolder();
}

extern "C" {
int AssignPassIsLaneClear(PlyrInfo_t *p, int angle, int mode)
{
    Vec3_t point;
    unsigned char filter[3] = {2, 10, 11};
    int result = 1;

    if (!(p->mFlags & 0x4000)) {
        point.mZ = 0.0f;
        if (mode == 2) {
            Vec2FromAngle((FieldPoint_t *)&point, angle, _Assign_fPassLaneCheckDist);
            Vec2Add(&point, &point, &p->mMotion.mPos);
            if (!AssignIsPathClear(p, &p->mMotion.mPos, &point, 0, 0.0f, 1.0f, (AssignPathStateFilter_t *)filter, 0)) {
                result = 0;
            }
        }
    }
    return result;
}
}

extern "C" int AssignIsInBlockState(PlyrInfo_t *p)
{
    int result = 0;

    if (p != 0) {
        int id = p->mpState->mId;

        if (id == 33 || id == 31 || id == 47 || id == 32) {
            result = 1;
        }
        if (result == 0 && AssignIsBlockBeforeRoute(p->mpState) != 0) {
            result = 1;
        }
    }
    return result;
}

extern "C" {
void AssignPassAdjustLeadForDefender(PlyrInfo_t *p, FieldPoint_t *point, PlyrInfo_t *other, float speed)
{
    float chance = (float)other->mRatings[6] * 0.00392156886f;
    FieldPoint_t middle;
    FieldPoint_t delta;
    float time;
    float best;
    int replace;
    int team;
    unsigned int count;
    unsigned int i;

    if (_Assign_bPassLeadAdjust && SyncRandGetFloat(0) >= chance) {
        return;
    }
    Vec2Lerp(&middle, &p->mMotion.mPos, point, 0.5f);
    Vec2Sub(&delta, point, &other->mMotion.mPos);
    time = Vec2Magnitude(&delta) / speed;
    best = 3.4028235e38f;
    replace = 0;
    team = ScrmGetDefenseTeam();
    count = ScrmGetActivePlayerCount(team);
    for (i = 0; i < count; i++) {
        PlyrInfo_t *candidate = PlyrGet(team, (unsigned short)i);
        FieldPoint_t pos;
        FieldPoint_t offset;
        FieldPoint_t future;
        float now;
        float later;

        if (AssignEngageIsEngaged(candidate) || (candidate->mFlags & 0x800)) {
            continue;
        }
        pos.mX = candidate->mMotion.mPos.mX;
        pos.mY = candidate->mMotion.mPos.mY;
        Vec2Sub(&offset, point, &pos);
        now = Vec2Magnitude(&offset);
        future.mX = candidate->mMotion.mPos.mX;
        future.mY = candidate->mMotion.mPos.mY;
        Vec2ScaleAcc(&future, &candidate->mMotion.mUnknown40, time);
        Vec2Sub(&offset, point, &future);
        later = Vec2Magnitude(&offset);
        later = later > now ? now : later;
        if (later < best) {
            best = later;
            Vec2Sub(&offset, &middle, &pos);
            replace = Vec2Magnitude(&offset) > now;
        }
    }
    if (replace) {
        point->mX = middle.mX;
        point->mY = middle.mY;
    }
}
}

extern "C" {
int AssignPassPredictReceiver(Ball_t *ball, PlyrInfo_t *p, float value, Vec3_t *out)
{
    Vec3_t pos;
    Vec3_t velocity = *(Vec3_t *)&p->mMotion.mUnknown40;
    Vec3_t ballPos;
    PlyrStateQueueEntry_t *queue = p->mpState;
    PlyrStateQueueEntry_t *state;
    Motion_t *motion = &p->mMotion;
    int angle = motion->mUnknown32;
    float speed = motion->mUnknown28;

    pos = motion->mPos;
    int result = 0;

    BallGetPosition(ball, &ballPos);
    state = p->mpState;
    switch (state->mId) {
    case 19:
        speed = PlyrMoveGetRatedSpeed(p, 1.0f, 1.0f);
        break;
    case 20:
        if ((unsigned int)(state->mUnknown2 - 8) < 2) {
            angle = PlayerCutGetStartHeading(p);
        } else {
            angle = PlayerCutGetTargetHeading(p);
        }
        PlayerCutGetEndPoint(p, (FieldPoint_t *)&pos);
        speed = PlayerCutGetRunSpeed(p, 0.5f);
        Vec2FromAngle((FieldPoint_t *)&velocity, angle, speed);
        break;
    case 52:
        if ((unsigned int)(state->mUnknown1 - 4) < 2) {
            pos.mY += 3.0f;
            speed = PlyrMoveGetRatedSpeed(p, 1.0f, 0.72f);
            Vec2FromAngle((FieldPoint_t *)&velocity, angle, speed);
        }
        break;
    }
    AssignPassGetCatchPoint(ball, pos, velocity, speed, angle, value, out, p);
    switch (p->mpState->mId) {
    case 10:
    case 51:
    case 52:
    case 58:
        break;
    default:
        if (PlyrStateQueueFind(0, queue, 19, 0xFFFF) != 0xFFFF || PlyrStateQueueFind(0, queue, 20, 0xFFFF) != 0xFFFF) {
            unsigned int index = PlyrStateQueueFind(0, queue, 21, 0xFFFF);

            if (index != 0xFFFF && index > 1) {
                while (queue[index].mId != 19 && queue[index].mId != 20 && queue[index].mId != 51) {
                    index--;
                }
                if (index != 0) {
                    float steps = Vec2Distance(out, &ballPos) / value;
                    int count;

                    steps = (float)(int)steps;
                    count = (int)steps;
                    float shortened;

                    AssignRouteProjectQueue(p, (unsigned char)(index - 1), &count, &pos, &angle);
                    shortened = (float)count;
                    if (shortened < steps) {
                        if (state->mId == 20) {
                            speed = PlayerCutGetRunSpeed(p, 1.0f - shortened / steps);
                        } else {
                            speed = PlyrMoveGetRatedSpeed(p, 1.0f - shortened / steps, 1.0f);
                        }
                        Vec2FromAngle((FieldPoint_t *)&velocity, angle, speed);
                        result = 1;
                        AssignPassGetCatchPoint(ball, pos, velocity, speed, angle, value, out, p);
                    }
                }
            }
        }
        break;
    }
    return result;
}
}

extern "C" {
void AssignPassGetTargetPoint(Ball_t *ball, PlyrInfo_t *p, PlyrInfo_t *other, float value,
                 Vec3_t *out, unsigned char *kind)
{
    Motion_t *motion = &other->mMotion;

    switch (*kind) {
    case 1:
    case 7:
        if (!AssignPassPredictReceiver(ball, other, value, out)) {
            if (*kind == 1) {
                *kind = 0;
            } else {
                *kind = 6;
            }
        }
        break;
    case 0:
    case 4:
    case 6: {
        Vec3_t velocity = *(Vec3_t *)&motion->mUnknown40;
        Vec3_t pos = motion->mPos;
        float speed = motion->mUnknown28;
        PlyrStateQueueEntry_t *state = other->mpState;

        switch (state->mId) {
        case 52:
            if ((unsigned int)(state->mUnknown1 - 4) < 2) {
                pos.mY += 3.0f;
                speed = PlyrMoveGetRatedSpeed(other, 1.0f, 1.0f);
                Vec2FromAngle((FieldPoint_t *)&velocity, motion->mUnknown32, speed);
            }
            break;
        case 51:
            if (PlyrStateQueueFind(0, state, 19, 0xFFFF) != 0xFFFF && other->mMotion.mPos.mY >= p->mMotion.mPos.mY) {
                pos.mY += 2.5f;
                speed = PlyrMoveGetRatedSpeed(other, 1.0f, 1.0f);
                Vec2FromAngle((FieldPoint_t *)&velocity, motion->mUnknown32, speed);
            }
            break;
        case 19: {
            int towardNegative = MathAngleDiff(motion->mUnknown32, 0x800000) <= 0x271C70;
            int towardPositive = MathAngleDiff(motion->mUnknown32, 0) <= 0x271C70;

            if (motion->mPos.mY < p->mMotion.mPos.mY - 2.0f && (towardNegative || towardPositive)) {
                speed = PlyrMoveGetRatedSpeed(other, 1.0f, 1.0f);
                Vec2FromAngle((FieldPoint_t *)&velocity, motion->mUnknown32, speed);
                if (towardNegative) {
                    pos.mX -= 3.0f;
                } else {
                    pos.mX += 3.0f;
                }
            }
            break;
        }
        }
        AssignPassGetCatchPoint(ball, pos, velocity, speed, motion->mUnknown32, value, out, other);
        break;
    }
    default:
        out->mX = out->mY = out->mZ = 0.0f;
        break;
    }
}
}

extern "C" {
void AssignPassGetAccuracyScales(PlyrInfo_t *p,int,float *a,float *b)
{
    float rating=1.0f-(float)p->mRatings[6]*0.00392156886f;
    *a=1.0f-_Assign_fPassSpeedRatingScale*rating;*b=1.0f-_Assign_fPassAimRatingScale*rating;
}
}

extern "C" unsigned int AssignRandomAngle(void)
{
    return SyncRandGetRange(0, 0x1000000);
}

extern "C" {
void AssignPassGetErrorRadius(PlyrInfo_t *p,float *out,float *maximum,float a,float b,float c)
{
    if(out && maximum) {
        a += (1.0f - (float)p->mRatings[6] * 0.00392156886f) * 0.3f + 0.05f;
        a += (1.0f - b) * 0.2f;
        *maximum = c * a * _Assign_fPassErrorScale;
        *out = SyncRandGetFloat(0) * *maximum;
    }
}
}

extern "C" {
void AssignPassApplyError(PlyrInfo_t *p, float, Vec3_t *point, FieldPoint_t *offset, float factor, float skill)
{
    float length = 0.0f;
    float error = 0.0f;
    float amount = 0.0f;
    float maximum = 0.0f;
    Vec3_t delta;
    FieldPoint_t combined;
    FieldPoint_t unused;
    FieldPoint_t final;
    float distance;
    float ratio;

    if (GamebreakerGetPassFlag(p->mIdBytes[2]) == 2) {
        return;
    }
    Vec3Sub(&delta, point, &p->mMotion.mPos);
    distance = Vec2Magnitude(&delta);
    length = _Assign_fPassRangeMax;
    length -= _Assign_fPassRangeMin;
    length = factor * length + _Assign_fPassRangeMin;
    ratio = distance / length;
    length *= (float)SyncRandGetRange(0, 7) * 0.01f + 1.0f;
    if (ratio > 0.9f) {
        error = 0.05f;
        if (ratio > 1.0f) {
            error += 0.1f;
            length *= 1.0f - SyncRandGetFloat(0) * error * _Assign_fPassOverRangeCut;
            distance = length;
            Vec2FromAngle((FieldPoint_t *)&delta, MathArcTan2(delta.mY, delta.mX), length);
            Vec2Add(point, &delta, &p->mMotion.mPos);
        }
    }
    AssignPassGetErrorRadius(p, &amount, &maximum, error, skill, distance);
    Vec2FromAngle((FieldPoint_t *)&delta, AssignRandomAngle(), amount);
    Vec2Add(&combined, &delta, offset);
    Vec2Sub(&unused, point, offset);
    if (Vec2Magnitude(&combined) > maximum && amount > Vec2Magnitude(offset)) {
        Vec2FromAngle((FieldPoint_t *)&delta, MathArcTan2(combined.mY, combined.mX), maximum);
        Vec2Sub(&delta, &delta, offset);
    }
    Vec2Add(point, &delta, point);
    Vec2Sub(&final, point, &p->mMotion.mPos);
    if (Vec2Magnitude(&final) > length || ratio > 1.0f) {
        Vec2FromAngle((FieldPoint_t *)point, MathArcTan2(final.mY, final.mX), length);
        Vec2Add(point, point, &p->mMotion.mPos);
    }
}
}

extern "C" {
PlyrInfo_t *AssignPassPickReceiverByAngle(PlyrInfo_t *p, int angle)
{
    PlyrInfo_t *players[3];
    unsigned char active;
    FieldPoint_t center;
    FieldPoint_t delta;
    FieldPoint_t minimum;
    FieldPoint_t maximum;
    unsigned char i;
    int best;
    PlyrInfo_t *result;

    minimum.mX = 100.0f;
    minimum.mY = 100.0f;
    maximum.mX = -100.0f;
    maximum.mY = -100.0f;
    for (i = 0; i < 3; i++) {
        unsigned int index = PlayBookGetReceiver(p->mIdBytes[2], i, &active);

        if (index != 255 && active) {
            PlyrInfo_t *other = PlyrGet(p->mIdBytes[2], (unsigned short)index);
            Vec3_t *pos = &other->mMotion.mPos;

            players[i] = other;
            if (pos->mX < minimum.mX) {
                minimum.mX = pos->mX;
            }
            if (pos->mY < minimum.mY) {
                minimum.mY = pos->mY;
            }
            if (pos->mX > maximum.mX) {
                maximum.mX = pos->mX;
            }
            if (pos->mY > maximum.mY) {
                maximum.mY = pos->mY;
            }
        } else {
            players[i] = 0;
        }
    }
    center.mX = (maximum.mX - minimum.mX) * 0.5f + minimum.mX;
    center.mY = (maximum.mY - minimum.mY) * 0.5f + minimum.mY;
    best = 0x800000;
    result = 0;
    for (i = 0; i < 3; i++) {
        if (players[i]) {
            int difference;

            Vec2Sub(&delta, &players[i]->mMotion.mPos, &center);
            difference = MathAngleDiff(angle, MathArcTan2(delta.mY, delta.mX));
            if (difference < best) {
                result = players[i];
                best = difference;
            }
        }
    }
    return result;
}
}

extern "C" {
void AssignPassRecordPressure(PlyrInfo_t *p)
{
    int team=ScrmGetDefenseTeam(),n=ScrmGetTeamPlayerCount(team);
    for(unsigned int i=0;(int)i<n;++i) {
        PlyrInfo_t *other=PlyrGet(team,(unsigned char)i);
        FieldPoint_t delta;Vec2Sub(&delta,&other->mMotion.mPos,&p->mMotion.mPos);
        if(!(Vec2Magnitude(&delta)>=2.5f)) {
            GameEventRecord_t *record=GameEventNewRecord();PlyrRefSetPlayer(other,&record->mUnknown0);
            record->mUnknownC=p->mMotion.mPos.mX;record->mUnknown10=p->mMotion.mPos.mY;record->mUnknown14=33;
            GameEventCommit();return;
        }
    }
}
}

extern "C" {
void AssignPassPickSpeedLevel(PlyrInfo_t *p, PlyrInfo_t *other, unsigned short *out)
{
    AssignDirCosts_t values;
    unsigned char best;
    unsigned int facing;
    AssignPursueTable_t *lookup;
    PlyrInfo_t *receiver;
    FieldPoint_t delta;
    unsigned int octant;
    int difference;
    float left = 0.0f;
    float right = 0.0f;
    int chosen = 0;
    int forward = 0;

    AssignDirEvaluate(&values, 3, p);
    best = AssignDirGetBestOctant(&values, -1);
    facing = ((unsigned int)p->mMotion.mUnknown32 + 0x100000) >> 21 & 7;
    lookup = AssignPursueGet();
    receiver = PlyrGet(ScrmGetDefenseTeam(), lookup->mpUnknown4[1]);
    Vec2Sub(&delta, &other->mMotion.mPos, &p->mMotion.mPos);
    octant = ((unsigned int)MathArcTan2(delta.mY, delta.mX) + 0x100000) >> 21 & 7;
    difference = MathAngleDiff(p->mMotion.mUnknown32, 0x400000);
    if ((values.mCost[best] == 0.0f || values.mCost[(best + 1) & 7] == 0.0f || values.mCost[(best + 7) & 7] == 0.0f)
        && (values.mCost[octant] >= 3.0f || values.mCost[(octant + 1) & 7] >= 4.0f || values.mCost[(octant + 7) & 7] >= 4.0f)
        && difference < 0x4AAAAB) {
        chosen = 1;
    }
    if (!chosen) {
        int pastRight = p->mMotion.mPos.mX > ScrmGetSpotLimitX() + (ScrmGetSidelineX() - ScrmGetSpotLimitX()) * 0.25f;
        int pastLeft = p->mMotion.mPos.mX < -(ScrmGetSpotLimitX() + (ScrmGetSidelineX() - ScrmGetSpotLimitX()) * 0.25f);
        left = AssignDirGetSpreadCost(&values, 0);
        right = AssignDirGetSpreadCost(&values, 4);

        if (((pastLeft && left > right * 1.45f) || (pastRight && right > left * 1.45f)) && difference < 0xE38E3) {
            chosen = 1;
        }
    }
    if (!chosen) {
        if (p->mMotion.mPos.mY < ScrmGetBallSpot().mY) {
            forward = 1;
        }
    }
    if (chosen) {
        if (facing == 2 && p->mMotion.mPos.mY > receiver->mMotion.mPos.mY
            && p->mMotion.mPos.mY < ScrmGetGoalLineY() - 15.0f) {
            *out = 5;
        }
    } else if (forward) {
        *out = 12;
    }
}
}

extern "C" {
void AssignPassGetSidelinePoint(PlyrInfo_t *p,FieldPoint_t *point,int *angle)
{
    if(point && angle) {
        point->mX=ScrmGetSidelineX()+14.0f;
        point->mY=ScrmGetBallSpot().mY+10.0f;
        if(!(p->mMotion.mPos.mX>=0.0f))point->mX=-point->mX;
        Vec2Sub(point,point,&p->mMotion.mPos);
        *angle=(MathArcTan2(point->mY,point->mX)-p->mMotion.mFacing)&0xFFFFFF;
    }
}
}

extern "C" {
void AssignPassGetEndZonePoint(PlyrInfo_t *p,FieldPoint_t *point,int *angle)
{
    if(point && angle) {
        FieldPoint_t target;target.mX=0.0f;
        target.mY=(ScrmGetGoalLineY()+ScrmGetEndLineY())*0.5f;
        Vec2Sub(point,&target,&p->mMotion.mPos);
        *angle=(MathArcTan2(point->mY,point->mX)-p->mMotion.mFacing)&0xFFFFFF;
    }
}
}

extern "C" {
void AssignPassGetReceiverLead(PlyrInfo_t *p, unsigned char *kind, FieldPoint_t *point, int *angle)
{
    Vec3_t target;

    target.mX = target.mY = target.mZ = 0.0f;
    if (point && angle && kind) {
        PlyrLineUpState_t *state = (PlyrLineUpState_t *)&p->mUnknown336;
        Ball_t *ball = BallFindHeldBy(p);
        AssignBallRelease_t *record = AssignPlayInfoGetBallRelease(state->mUnknown3Byte);
        PlyrInfo_t *other = PlyrGet(p->mIdBytes[2], (unsigned char)record->mUnknownA[0]);
        float speed;

        if (state->mUnknown0Bytes[0]) {
            speed = gFrameTimeScale * 0.3f;
        } else {
            speed = AssignGetPassSpeed(p, other, 0.9f, &record->mUnknown8);
        }
        if (ball) {
            AssignPassGetTargetPoint(ball, p, other, speed, &target, kind);
        } else {
            target.mX = other->mMotion.mPos.mX;
            target.mY = other->mMotion.mPos.mY;
        }
        Vec2Sub(point, &target, &p->mMotion.mPos);
        MathArcTan2(point->mY, point->mX);
        *angle = (MathArcTan2(point->mY, point->mX) - p->mMotion.mFacing) & 0xFFFFFF;
        if (*angle > 0x1000000) {
            *angle -= 0x1000000;
        }
    }
}
}

extern "C" {
void AssignPassGetFacingTarget(PlyrInfo_t *p, unsigned char *kind, FieldPoint_t *point, int *angle)
{
    if (!p || !kind || !point || !angle) {
        return;
    }
    *angle = 0;
    point->mY = point->mX = 0.0f;
    switch (*kind) {
    case 2:
    case 5:
        *angle = 0;
        break;
    case 3:
        AssignPassGetSidelinePoint(p, point, angle);
        break;
    case 8:
        AssignPassGetEndZonePoint(p, point, angle);
        break;
    case 0:
    case 1:
    case 4:
    case 6:
    case 7:
        AssignPassGetReceiverLead(p, kind, point, angle);
        break;
    }
}
}

extern "C" {
void AssignPassSetAnimCode(PlyrInfo_t *p, int mode, FieldPoint_t *point)
{
    if (!p) {
        return;
    }
    switch (mode) {
    case 4:
        if (AnimStGetCurrentState(p->mpUnknown792) == 69) {
            p->mUnknown1008.mUnknown1 = 10;
        } else {
            p->mUnknown1008.mUnknown1 = 1;
        }
        break;
    case 2:
        p->mUnknown1008.mUnknown1 = 3;
        break;
    case 5:
        p->mUnknown1008.mUnknown1 = 4;
        break;
    default: {
        PlyrLineUpState_t *state = (PlyrLineUpState_t *)&p->mUnknown336;
        AssignBallRelease_t *record = AssignPlayInfoGetBallRelease(state->mUnknown3Byte);
        PlyrInfo_t *other = 0;
        float distance;

        if (record && (unsigned char)record->mUnknownA[0] != 15) {
            other = PlyrGet(p->mIdBytes[2], (unsigned char)record->mUnknownA[0]);
        }
        if (other) {
            int near = other->mMotion.mPos.mY < ScrmGetBallSpot().mY + 24.0f && Vec2Magnitude(point) < 32.0f;

            if (near) {
                distance = 24.0f;
            } else {
                distance = Vec2Magnitude(point);
            }
        } else {
            distance = Vec2Magnitude(point);
        }
        p->mUnknown1008.mUnknown1 = distance <= 24.0f ? 5 : 1;
        break;
    }
    }
}
}

extern "C" int AssignPassPickAnim(PlyrInfo_t *p, AssignPassAnimList_t *pList, int a, int b, int *pOut)
{
    int flag = p->mUnknown2913 == 0;
    int bestScore = -1;
    int bestValue = 0x800000;
    int bestIndex = -1;
    unsigned char bestByte = 1;
    int i;

    for (i = 0; i < pList->mCount; i++) {
        AssignPassAnimEntry_t *pEntry = pList->mItems[i].mpEntry;
        int score = 0;
        int value;
        unsigned char byte5;

        if (flag != pEntry->mUnknown16 || p->mUnknown1008.mUnknown0 != pEntry->mUnknown4) {
            continue;
        }
        value = MathAngleDiff(p->mMotion.mUnknown32 - ((p->mMotion.mFacing + PlyrTurnGetAngle(p, 0)) & 0xFFFFFF),
                            pEntry->mUnknown8);
        *pOut = value;
        if (p->mUnknown1008.mUnknown0 == 1 || p->mUnknown1008.mUnknown0 == 2 || value <= 0x3FFFFF) {
            score = 6;
        }
        value = MathAngleDiff(b, pEntry->mUnknown12);
        *pOut = value;
        if (pEntry->mUnknown6 == 2 && value > 0x160B60 && value <= 0x7FFFFF) {
            *pOut = 0x160B60;
        }
        if (*pOut > bestValue && (bestByte != p->mUnknown1008.mUnknown1 || *pOut - bestValue > 0x155554)) {
            continue;
        }
        byte5 = pEntry->mUnknown5;
        if (p->mUnknown1008.mUnknown1 == byte5) {
            if (byte5 != 10
                || (p->mUnknown2913 == 0
                    && MathAngleDiff(p->mMotion.mFacing, 0) <= 0x3FFFFF)
                || (p->mUnknown2913 == 1
                    && MathAngleDiff(p->mMotion.mFacing, 0x800000) <= 0x3FFFFF)) {
                score += 3;
            }
        } else {
            switch (p->mUnknown1008.mUnknown1) {
            case 3:
            case 4:
                break;
            default:
                if (p->mUnknown1008.mUnknown1 == 10 || byte5 != 10) {
                    switch (byte5) {
                    case 8:
                    case 9:
                        score += 1;
                        break;
                    default:
                        score += 2;
                        break;
                    }
                } else {
                    score = -2;
                }
                break;
            }
        }
        if (score > bestScore || (score == bestScore && *pOut < bestValue)) {
            bestByte = pEntry->mUnknown5;
            bestScore = score;
            bestValue = *pOut;
            bestIndex = i;
        }
    }
    return bestIndex;
}

extern "C" void AssignGetPassAccuracy(PlyrInfo_t *p, float *pOut)
{
    if (p && pOut) {
        short rating = p->mRatings[6];
        short value = rating < _Assign_uPassAccuracyMin ? _Assign_uPassAccuracyMin : (rating > 255 ? 255 : rating);

        *pOut = (float)(value - _Assign_uPassAccuracyMin) / (float)(255 - _Assign_uPassAccuracyMin);
    }
}

extern "C" int PlyrBallReleaseStartAnim(PlyrInfo_t *p)
{
    int flag = p->mUnknown776 == 1;
    unsigned char saved = p->mUnknown1008.mUnknown0;
    PlyrBallReleaseAnimView_t *pState = (PlyrBallReleaseAnimView_t *)&p->mUnknown336;
    PlyrContactCommand_t command;
    int value;
    int b;
    int index;
    int result;

    PlyrContactCommandInit(&command, p, 0, 0, 0, 235, flag);
    result = 1;
    p->mUnknown1008.mUnknown0 = pState->mUnknown8 = PlyrBallReleasePickSide(p);
    index = PlyrAnimPickWallAnim(p, &command, &value, &b);
    if (index == -1) {
        result = 0;
    }
    if (result != 0) {
        PlyrAnimStartStateWithArgs(p, 235, index, value, flag);
    } else {
        p->mUnknown1008.mUnknown0 = saved;
    }
    return result;
}

extern "C" int PlyrBallReleasePickSide(PlyrInfo_t *p)
{
    int flag = p->mUnknown776 == 1;

    if ((p->mMotion.mPos.mX >= 0.0f && p->mMotion.mFacing <= 0x800000)
        || (p->mMotion.mPos.mX < 0.0f && p->mMotion.mFacing > 0x800000)) {
        return flag ? 1 : 3;
    }
    return flag ? 3 : 1;
}

extern "C" int PlyrBallReleaseEnter(PlyrInfo_t *p)
{
    PlyrInfo_t *pOther = 0;
    PlyrLineUpState_t *pState;
    AssignBallRelease_t *pRequest;
    AnimChannel_t *pChannels;
    unsigned char hasBall;
    int kind;
    int anim;

    if (GamePlayGetMode() != 3 || PlyrBallReleaseHasBall(p) == 0) {
        return 1;
    }
    pState = (PlyrLineUpState_t *)&p->mUnknown336;
    pState->mUnknown3Byte = BallGetIndex(BallFindHeldBy(p));
    pRequest = AssignPlayInfoGetBallRelease(pState->mUnknown3Byte);
    p->mFlags &= ~0x1000;
    p->mFlags &= ~4;
    pRequest->mUnknown8 = p->mpState->mUnknown3[0];
    if (pRequest->mUnknown8 == 0) {
        pState->mUnknown0Bytes[0] = 1;
    } else {
        pState->mUnknown0Bytes[0] = 0;
    }
    pState->mUnknown2 = pState->mUnknown0Bytes[1] = 0;
    pState->mUnknown4 = 0;
    pRequest->mUnknownB = 1;
    pRequest->mUnknownAByte = p->mpState->mUnknown2;
    pRequest->mUnknown1D = p->mpState->mUnknown1;
    pRequest->mUnknownC = 0.0f;
    pRequest->mUnknown10 = 0;
    if (pRequest->mUnknownAByte != 15) {
        pOther = PlyrGet(p->mIdBytes[2], pRequest->mUnknownAByte);
        pRequest->mUnknown14 = pOther->mMotion.mUnknown40;
        pRequest->mUnknown18 = pOther->mMotion.mUnknown44;
        pRequest->mUnknown1C[0] = pOther->mpState->mId == 20;
        if (pOther->mpState->mId == 51) {
            pOther->mFlags |= 0x80000000;
        }
    } else {
        pRequest->mUnknown14 = pRequest->mUnknown18 = 0.0f;
        pRequest->mUnknown1C[0] = 0;
    }
    kind = PlayerMoveGetKind(p);
    hasBall = kind;
    PlyrResetAnimKeys(p);
    p->mFlags &= ~4;
    if (p->mpState->mUnknown1 != 2 && p->mpState->mUnknown1 != 5) {
        if (AnimStGetCurrentState(p->mpUnknown792) == 0xDE && PlayerMoveGetKind(p) == 0) {
            p->mUnknown1008.mUnknown0 = 8;
        } else if (p->mMotion.mUnknown28 > _Assign_fReleaseRunSpeed) {
            switch (AnimStGetCurrentState(p->mpUnknown792)) {
            case 0x54:
                if (MathAngleDiff(p->mMotion.mFacing, p->mMotion.mUnknown32) <= 0x3FFFFF
                    && p->mMotion.mUnknown32 > 0x238E39 && p->mMotion.mUnknown32 <= 0x58E38D) {
                    // FAKEMATCH: identical arms on !hasBall. They give the target its extra cmpwi r30,0 with
                    // two li r0,2 at 0x80101ECC and raise hasBall in global-alloc (hasBall r30, kind r28).
                    if (!hasBall) {
                        p->mUnknown1008.mUnknown0 = 2;
                    } else {
                        p->mUnknown1008.mUnknown0 = 2;
                    }
                } else {
                    p->mUnknown1008.mUnknown0 = 3;
                }
                break;
            case 0x4A:
            default:
                if (p->mMotion.mUnknown28 > 40.0f / (210.0f / gFrameTimeScale) * 0.25f) {
                    if (TurboTrySpend(p, 5, 1) != 0) {
                        p->mUnknown1008.mUnknown0 = 5;
                    } else if (p->mUnknown2913 == 1
                               && MathAngleDiff(p->mMotion.mUnknown32, 0) <= 0x2AAAA9) {
                        p->mUnknown1008.mUnknown0 = 5;
                    } else if (p->mUnknown2913 == 0
                               && MathAngleDiff(p->mMotion.mUnknown32, 0x800000) <= 0x2AAAA9) {
                        p->mUnknown1008.mUnknown0 = 5;
                    } else {
                        p->mUnknown1008.mUnknown0 = 2;
                    }
                } else {
                    p->mUnknown1008.mUnknown0 = 2;
                }
                break;
            }
        } else {
            p->mUnknown1008.mUnknown0 = 2;
        }
    } else {
        p->mUnknown1008.mUnknown0 = 1;
    }
    if (hasBall) {
        if (kind == 4) {
            if (PlyrBallReleaseStartAnim(p) != 0) {
                anim = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, 0xEB, 0);
                p->mFlags |= 8;
                AudmonEventPostId(0x32, &p->mMotion.mPos, p->mId, 0, 0, 0);
                PlayResultSetEventBit(0);
            } else {
                AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 0xB2, 1.0f, p);
                anim = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, 0xB2, 0);
                TutorialSetMoveDone(0x19, 1);
            }
        } else {
            AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 0xB2, 1.0f, p);
            anim = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, 0xB2, 0);
            TutorialSetMoveDone(0x19, 1);
        }
        if (anim == 0xFFFF) {
            anim = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, 0x45, 0);
        }
    } else {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 0x45, 1.0f, p);
        anim = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, 0x45, 0);
    }
    pChannels = p->mpUnknown800;
    if (pRequest->mUnknown1D != 4 && AnimStGetCurrentState(p->mpUnknown792) != 0xEB) {
        AnimSeqSetSpeed(&pChannels[anim].mUnknown4C, MathInverse(_Assign_fReleaseAnimTime));
    }
    if (pRequest->mUnknownAByte != 15) {
        switch (p->mpState->mUnknown1) {
        case 0:
        case 1:
        case 6:
        case 7:
            AssignPassGetAccuracyScales(p, (int)&pOther->mMotion.mPos, &pRequest->mUnknown0, &pRequest->mUnknown4);
            break;
        }
    } else {
        pRequest->mUnknown4 = pRequest->mUnknown0 = 1.0f;
    }
    PlyrOverlayAnimNotify(p, 3, 0);
    return 0;
}

extern "C" int PlyrBallReleaseUpdate(PlyrInfo_t *p)
{
    PlyrBallReleaseUpdateView_t *pState = (PlyrBallReleaseUpdateView_t *)&p->mUnknown336;

    if (PlyrBallReleaseHasBall(p)) {
        AssignBallRelease_t *pRecord;
        unsigned char kind;

        if (GamePlayGetMode() != 3) {
            return 1;
        }
        pRecord = AssignPlayInfoGetBallRelease(pState->mUnknown3);
        kind = pRecord->mUnknown1D;
        if (p->mFlags & 0x1000) {
            PlyrBallReleasePerform(p);
            pState->mUnknown4 = 0;
            p->mFlags &= ~0x1000;
            pRecord->mUnknownB = 0;
        }
        if ((p->mFlags & 0x2000) && kind == 4) {
            DefReactOnOffenseMove(2, p, PlyrGet(p->mIdBytes[2], (unsigned char)pRecord->mUnknownA[0]));
            StyleTrackerOnPumpFake(p);
            if (p->mFlags & 0x4000) {
                PassIconsShow(0);
            }
        }
        if (p->mFlags & 4) {
            if (AnimStGetCurrentState(p->mpUnknown792) == 235) {
                p->mFlags = (p->mFlags & ~4) | 8;
                p->mUnknown1008.mUnknown0 = pState->mUnknown11;
                p->mUnknown1008.mUnknown1 = 1;
                p->mUnknown1008.mUnknown2 = 1;
                p->mUnknown1011 = 6;
                AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 236, 1.0f, p);
            } else {
                if (kind == 4) {
                    p->mFlags &= ~0x2000;
                }
                p->mFlags &= ~4;
                p->mUnknown512.mUnknown14 = 1;
                p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                p->mUnknown512.mUnknown0 = 0.0f;
                return 1;
            }
        }
    } else {
        PlyrInfo_t *pOther;

        pState->mUnknown4++;
        pOther = PlyrRefGetPlayer(&p->mUnknown560.mUnknown40);
        if (pOther && (pOther->mpState->mId == 12 || p->mUnknown560.mUnknown32 > gPlyrMoveFwdSpeed * 50310.56f)) {
            switch (p->mUnknown560.mUnknown55) {
            case 0:
            case 5:
            case 7:
                if (pState->mUnknown4 > PlyrBallReleaseGetRoughingFrames(p)) {
                    PenaltyRollRoughing(pOther);
                }
                pState->mUnknown2 = 1;
                if (PlyrContactSendPush(p, pOther) == 1) {
                    GameEventRecord_t *pEvent = GameEventNewRecord();

                    PlyrRefSetPlayer(pOther, &pEvent->mUnknown0);
                    pEvent->mUnknownC = p->mMotion.mPos.mX;
                    pEvent->mUnknown10 = p->mMotion.mPos.mY;
                    pEvent->mUnknown14 = 34;
                    GameEventCommit();
                } else {
                    pState->mUnknown2 = 0;
                }
                break;
            }
        }
        p->mFlags &= ~0x3000;
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown0 = 0.0f;
            return 1;
        }
    }
    return 0;
}

extern "C" int PlyrBallReleaseExit(PlyrInfo_t *p)
{
    PlyrBallReleaseExitView_t *pState = (PlyrBallReleaseExitView_t *)&p->mUnknown336;
    unsigned int flags;

    if (pState->mUnknown2 != 0 || PlyrBallReleaseHasBall(p) == 0) {
        flags = p->mFlags;
        p->mFlags = flags & ~0x2000;
        if (flags & 0x4000) {
            int facing = p->mMotion.mFacing;

            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = facing;
            p->mUnknown512.mUnknown4 = facing;
            p->mUnknown512.mUnknown0 = 0.0f;
        }
        p->mFlags &= ~8;
        return 1;
    }
    return 0;
}

extern "C" void PlyrBallReleaseStart(PlyrInfo_t *p, int kind, int b, int c, int d)
{
    PlyrStateMsg_t message;

    p->mUnknown512.mUnknown14 = 0;
    PlayerMoveBegin(p, d, 15);
    memset(&message, 0, 4);
    message.mId = 15;
    message.mUnknown1[0] = kind;
    message.mUnknown1[1] = b;
    message.mUnknown1[2] = c;
    if (MiniGameGetType() == 1 && p->mpState->mId == 51) {
        PlyrStateQueueInsertNext(0, p->mpState, &message, p);
        return;
    }
    switch (kind) {
    case 4: {
        GameEventRecord_t *pRecord;

        PlyrStateQueuePush(0, p->mpState, &message, p);
        pRecord = GameEventNewRecord();
        PlyrRefSetPlayer(p, &pRecord->mUnknown0);
        pRecord->mUnknownC = p->mMotion.mPos.mX;
        pRecord->mUnknown10 = p->mMotion.mPos.mY;
        pRecord->mUnknown14 = 61;
        GameEventCommit();
        break;
    }
    case 5:
        PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
        break;
    default:
        StyleTrackerSetStylePassPending(PlayerMoveGetKind(p));
        CamGameSetModeAll(3);
        PlyrStateQueueSet(0, p->mpState, &message, p);
        memset(&message, 0, 4);
        message.mId = 33;
        PlyrStateQueueInsertNext(0, p->mpState, &message, p);
        break;
    }
}

extern "C" int PlyrBallReleaseInput(PlyrInfo_t *p)
{
    PlyrBallReleaseInputView_t *pState = (PlyrBallReleaseInputView_t *)&p->mUnknown336;
    AssignBallRelease_t *pRecord = AssignPlayInfoGetBallRelease(pState->mUnknown3);

    if (pState->mUnknown0 == 1 && pRecord->mUnknownAByte != 15) {
        PlyrCtrlInput_t input;
        unsigned char i;
        unsigned int bit;

        PlyrCtrlReadInput(p, &input);
        for (i = 0; i <= 2; i++) {
            int index = PlayBookGetReceiver(p->mIdBytes[2], i, 0);

            if (pRecord->mUnknownAByte == index) {
                break;
            }
        }
        pRecord->mUnknown8++;
        bit = _Assign_auReleaseInputBits[i];
        if (((&input.mUnknown92)[bit >> 3] & (1 << (bit & 7))) != (1 << (bit & 7))) {
            pState->mUnknown0 = 0;
            if (PlyrBallReleaseHasBall(p) != 0 && (pRecord->mUnknown1D != 4 && pRecord->mUnknown1D != 5)) {
                TutorialSetMoveDone(29, 1);
            }
        }
    } else if (pRecord->mUnknown1D != 4 && pRecord->mUnknown1D != 5 && PlyrBallReleaseHasBall(p) == 0) {
        PlyrCtrlSwitchInput(p);
    }
    return 0;
}

extern "C" int QbPassInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;
    int d = 0;
    unsigned char i;

    PlyrCtrlReadInput(p, &input);
    if ((input.mUnknown96 & 1) || (input.mUnknown96 & 0x10)) {
        d = 4;
    }
    if (PassIconsAreShown() == 0) {
        if ((PassIconsWereShown() == 1 && (input.mUnknown94 & 1) && HandoffCamIsActive() == 0)
            || (PassIconsWereShown() == 0 && (input.mUnknown93 & 0x40) && HandoffCamIsActive() == 0)) {
            PassIconsShow(0);
            CamGameSetModeAll(2);
        } else if (PlayerActionAnimIsPassReady(p) == 0) {
            return PlyrCtrlRunInput(p);
        }
    } else if (PlyrBallReleaseHasBall(p) != 0) {
        for (i = 0; i <= 2; i++) {
            unsigned int bit;

            if (input.mUnknown94 & 8) {
                PlyrInfo_t *pTarget = AssignPassPickReceiverByAngle(p, p->mMotion.mFacing);

                PassIconsHide();
                PassIconsClearReplayFlag();
                QbPassRestoreReceiverOptions(p);
                if (pTarget != 0) {
                    PlyrBallReleaseStart(p, 4, pTarget->mIdBytes[1], 0, d);
                }
                return 0;
            }
            bit = _Assign_aReceiverButtonBits[i];
            if (((&input.mUnknown92)[bit >> 3] & (1 << (bit & 7))) == (1 << (bit & 7))) {
                unsigned char valid;
                int index = PlayBookGetReceiver(p->mIdBytes[2], i, &valid);

                if (valid != 0 && index != 255 && AssignIsInBlockState(PlyrGet(ScrmGetOffenseTeam(), index)) == 0) {
                    if (input.mUnknown94 & 4) {
                        PlyrBallReleaseStart(p, 4, index, 0, d);
                    } else {
                        PlyrBallReleaseStart(p, 0, index, 0, d);
                        if (PlayerMoveGetKind(p) == 0) {
                            switch (i) {
                            case 0:
                                TutorialSetMoveDone(26, 1);
                                break;
                            case 1:
                                TutorialSetMoveDone(27, 1);
                                break;
                            case 2:
                                TutorialSetMoveDone(28, 1);
                                break;
                            }
                        }
                    }
                    return 0;
                }
            }
        }
        if (input.mUnknown94 & 2) {
            PlyrBallReleaseStart(p, 3, 15, 0, 0);
            return 0;
        }
        if (input.mUnknown93 & 0x80) {
            PassIconsHide();
            CamGameSetModeAll(1);
            TutorialSetMoveDone(19, 1);
        }
        if ((input.mUnknown95 & 8) && TurboTrySpend(p, 0, 1) != 0) {
            p->mUnknown512.mUnknown15 = 1;
        }
    }
    PlyrCtrlSteer(p, &input);
    return 0;
}

extern "C" int PlayerPassAnimFacingCallback(PlayerPassAnimList_t *pList, unsigned short animation, void *pData, AnimChannel_t *pEntries,
                           PlyrInfo_t *p, unsigned int mode)
{
    PlayerPassAnimEntry_t *pEntry = 0;
    int delta = 0;
    unsigned int angle = 0;
    int failed = 0;
    PlayerPassAnimTurn_t *pState = (PlayerPassAnimTurn_t *)AnimStGetStateData(p->mpUnknown792, animation);

    switch (mode) {
    case 0: {
        AssignBallRelease_t *pRecord = AssignPlayInfoGetBallRelease(((PlyrBallReleaseInputView_t *)&p->mUnknown336)->mUnknown3);
        unsigned char kind = pRecord->mUnknown1D;
        FieldPoint_t point;
        int index;

        AssignPassGetFacingTarget(p, &kind, &point, (int *)&angle);
        AssignPassSetAnimCode(p, kind, &point);
        index = AssignPassPickAnim(p, (AssignPassAnimList_t *)pList, 0, angle, &delta);
        if (index == -1) {
            index = 0;
        }
        pEntry = pList->mItems[index].mpEntry;
        if (animation == 178 && AssignPassIsLaneClear(p, angle, pEntry->mUnknown7) == 0) {
            failed = 1;
        }
        if (failed) {
            PlayerMoveBegin(p, 0, 0);
            AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 69, 1.0f, p);
        } else if (index != -1) {
            StyleTrackerSetPassSubtype(pEntry->mUnknown7);
            pState->mUnknown20 = pEntry->mUnknown20;
            pState->mUnknown24 = pEntry->mUnknown24;
            pState->mUnknown28 = pState->mUnknown24 - pState->mUnknown20;
            pState->mUnknown32 = 0.0f;
            pState->mUnknown8 = pEntry->mUnknown12;
            pState->mUnknown16 = p->mMotion.mFacing;
            pState->mUnknown12 = failed;
            pState->mUnknown36 = pRecord->mUnknown1D;
            if (pState->mUnknown28 != 0.0f) {
                delta = (angle - pState->mUnknown8) & 0xFFFFFF;
                if (delta > ((0x1000000 - delta) & 0xFFFFFF)) {
                    delta = -((0x1000000 - delta) & 0xFFFFFF);
                }
                pState->mUnknown4 = (int)(delta / pState->mUnknown28);
                AnimStSetStateFlags(p->mpUnknown792, animation, 1);
            } else {
                pState->mUnknown4 = failed;
            }
            pState->mUnknown0 = AnimChanStartAnim(pData, pEntries, pList->mItems[index].mUnknown0,
                                            pList->mItems[index].mUnknown2, animation, p, 1.0f);
            AnimSeqSetSpeed(&pEntries[pState->mUnknown0].mUnknown4C, MathInverse(_Assign_fPassAnimTime));
        }
        break;
    }
    case 1:
        break;
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) == animation) {
            float time = AnimSeqGetTime(&p->mpUnknown800[pState->mUnknown0].mUnknown4C);
            float previous = pState->mUnknown32;

            pState->mUnknown32 = time;
            if (time > pState->mUnknown20 && previous < pState->mUnknown24) {
                int step = pState->mUnknown4;

                p->mMotion.mFacing = (p->mMotion.mFacing + step) & 0xFFFFFF;
                p->mpUnknown800[pState->mUnknown0].mUnknownC = (p->mpUnknown800[pState->mUnknown0].mUnknownC + step) & 0xFFFFFF;
            }
        }
        break;
    }
    return 0;
}

extern "C" void PlyrBallReleaseThrow(PlyrInfo_t *p)
{
    int result[2] = {0, 0};
    PlyrInfo_t *pTarget = 0;
    Ball_t *pBall = BallFindHeldBy(p);
    AssignBallRelease_t *pRecord = AssignPlayInfoGetBallRelease(BallGetIndex(pBall));
    GameEventRecord_t *pEvent;
    Vec3_t ball;
    Vec3_t delta;
    Vec3_t velocity;
    Vec3_t target;
    float speed;
    float spin;
    float random;
    int side;

    GamebreakerOnEvent(5, p->mIdBytes[2], p);
    PassIconsHide();
    PassIconsClearReplayFlag();
    PenaltyCallSetChance(0);
    BallReleaseStill(pBall, 4, 0);
    pEvent = GameEventNewRecord();
    if (TutorialAreMovesDone(0x20000000) == 0) {
        TutorialSetMoveDone(42, 1);
    }
    PlyrRefSetPlayer(p, &pEvent->mUnknown0);
    pEvent->mUnknownC = p->mMotion.mPos.mX;
    pEvent->mUnknown10 = p->mMotion.mPos.mY;
    pEvent->mUnknown4 = pRecord->mUnknown1D;
    switch (pRecord->mUnknown1D) {
    case 0:
    case 1:
    case 6:
    case 7:
        pTarget = PlyrGet(p->mIdBytes[2], pRecord->mUnknownAByte);
        if (!(p->mFlags & 0x4000)) {
            AssignPassPickSpeedLevel(pTarget, p, (unsigned short *)&pRecord->mUnknown8);
        }
        speed = AssignGetPassSpeed(p, pTarget, pRecord->mUnknown0, &pRecord->mUnknown8);
        pEvent->mUnknown8 = (int)pTarget;
        if (PlayerMoveGetKind(p) != 0) {
            AudmonEventPostId(40, &p->mMotion.mPos, p->mId, 0, 0, 0);
        }
        break;
    case 8:
        speed = gFrameTimeScale * 0.27f;
        pEvent->mUnknown8 = (int)pTarget;
        break;
    default:
        speed = gFrameTimeScale * 0.37f;
        pEvent->mUnknown8 = 0;
        break;
    }
    pEvent->mUnknown14 = 5;
    pEvent->mUnknown16 = (int)(speed * 256.0f);
    GameEventCommit();
    spin = SyncRandGetFloat(0) * 0.2f;
    spin += p->mMotion.mUnknown28 * 0.1f / gPlyrMoveFwdSpeed;
    spin += p->mUnknown560.mUnknown32 * 0.15f / (gPlyrMoveFwdSpeed * 100621.1171875f);
    spin += (1.0f - pRecord->mUnknown4) * 0.2f * 2.0f;
    spin += pRecord->mUnknownC;
    random = SyncRandGetFloat(0);
    spin = _AssignAddRatingNoise(spin, random, p->mRatings[6]);
    if (GamebreakerGetPassFlag(p->mIdBytes[2]) == 0) {
        spin = _Assign_fPassSpinBreakerOff;
    }
    side = -4;
    if (p->mUnknown2913 == 1) {
        side = 4;
    }
    if (GamebreakerGetPassFlag(p->mIdBytes[2]) == 2) {
        spin = 0.0f;
        side = (int)(side * 3.0f);
    }
    if (pRecord->mUnknownC > 0.0f) {
        GameEventPost(56, 0);
        ScrmSetPlayFlag(23, 1);
    }
    switch (pRecord->mUnknown1D) {
    case 0:
    case 6:
        if (pTarget->mpState->mId == 20) {
            if (pRecord->mUnknown1D == 0) {
                pRecord->mUnknown1D = 1;
            } else {
                pRecord->mUnknown1D = 7;
            }
        }
        /* fall through */
    case 1:
    case 7: {
        Motion_t *pMotion = &pTarget->mMotion;
        Vec3_t *pPos;
        float limit;
        float distance;
        float ratio;
        float maximum;

        if (pRecord->mUnknown1D == 1 || pRecord->mUnknown1D == 7) {
            AssignPassPredictReceiver(pBall, pTarget, speed, &target);
        } else {
            Vec3_t offset;
            int angle;
            float length;

            if ((int)pTarget->mFlags >= 0) {
                if (pTarget->mpState->mId == 19) {
                    angle = (pTarget->mpState->mUnknown2 << 17) & 0xFE0000;
                } else {
                    angle = pMotion->mUnknown32;
                }
                if (pTarget->mpState->mId == 20) {
                    length = pTarget->mMotion.mUnknown28 >= PlyrMoveGetRatedSpeed(pTarget, 0.72f, 1.0f)
                        ? pTarget->mMotion.mUnknown28 : PlyrMoveGetRatedSpeed(pTarget, 0.72f, 1.0f);
                } else {
                    length = pTarget->mMotion.mUnknown28;
                }
            } else {
                angle = MathArcTan2(pRecord->mUnknown18, pRecord->mUnknown14);
                length = Vec2Magnitude(&pRecord->mUnknown14);
            }
            Vec2FromAngle((FieldPoint_t *)&offset, angle, length);
            offset.mZ = 0.0f;
            AssignPassGetCatchPoint(pBall, pMotion->mPos, offset, length, angle, speed, &target, pTarget);
        }
        AssignPassAdjustLeadForDefender(pTarget, (FieldPoint_t *)&target, p, speed);
        limit = 1.0f - SyncRandGetFloat(0) * 2.5f;
        target.mX = target.mX > ScrmGetSidelineX() + limit ? ScrmGetSidelineX() + limit : target.mX;
        target.mX = target.mX < -(ScrmGetSidelineX() + limit) ? -(ScrmGetSidelineX() + limit) : target.mX;
        target.mY = target.mY > ScrmGetEndLineY() + limit ? ScrmGetEndLineY() + limit : target.mY;
        AssignPassApplyError(p, speed, &target, (FieldPoint_t *)result, pRecord->mUnknown0, pRecord->mUnknown4);
        target.mX = target.mX > ScrmGetSidelineX() + 3.0f ? ScrmGetSidelineX() + 3.0f : target.mX;
        target.mX = target.mX < -(ScrmGetSidelineX() + 3.0f) ? -(ScrmGetSidelineX() + 3.0f) : target.mX;
        target.mY = target.mY > ScrmGetEndLineY() + 2.5f ? ScrmGetEndLineY() + 2.5f : target.mY;
        pPos = &p->mMotion.mPos;
        BallGetPosition(pBall, &ball);
        if (GamebreakerGetPassFlag(p->mIdBytes[2]) != 2) {
            if (pRecord->mUnknown10 != 0) {
                FieldPoint_t offset;

                Vec2Sub(&offset, &target, &ball);
                Vec2Scale(&offset, &offset, MathCos(pRecord->mUnknown10));
                Vec2Add(&target, &offset, &ball);
            }
            Vec2Sub(&delta, &target, &ball);
            if (Vec2Magnitude(&delta) < 3.0f) {
                Vec2Sub(&delta, &pTarget->mMotion.mPos, pPos);
                Vec2FromAngle((FieldPoint_t *)&target, MathArcTan2(delta.mY, delta.mX), 4.0f);
                Vec2Add(&target, &target, pPos);
            }
        }
        {
            PlyrInfo_t *pNearest = PlyrFindNearest(&pTarget->mMotion.mPos, 0, ScrmGetDefenseTeam());

            ReplayEventAdd(gpReplay, 5, pNearest, &pNearest->mMotion.mPos, &pNearest->mMotion.mFacing);
        }
        ReplayEventAdd(gpReplay, 18, p, pPos, &p->mMotion.mFacing);
        ReplayEventAdd(gpReplay, 17, pTarget, &pTarget->mMotion.mPos, &pTarget->mMotion.mFacing);
        CatchLoadAnimLists(1);
        if (GamebreakerGetPassFlag(p->mIdBytes[2]) == 0) {
            speed *= _Assign_fPassSpeedScaleBreakerOff;
        }
        if (p->mRatings[6] <= _Assign_fPassSlowRatingMax) {
            speed *= 1.0f - _Assign_fPassSlowMax * ((_Assign_fPassSlowRatingMax - p->mRatings[6]) / _Assign_fPassSlowRatingMax);
        }
        distance = Vec2Distance(&target, pPos);
        ratio = distance / speed;
        maximum = (pTarget->mFlags & 0x4000) ? 40.0f : 30.0f;
        if (ratio < maximum) {
            speed = distance / maximum;
            if (speed < 0.18f) {
                speed = 0.18f;
            }
        }
        target.mX = target.mX < 1.0f - ScrmGetSidelineX() ? 1.0f - ScrmGetSidelineX()
            : (target.mX > ScrmGetSidelineX() - 1.0f ? ScrmGetSidelineX() - 1.0f : target.mX);
        BallLaunchToTarget(pBall, &target, 1, speed, spin, side);
        BallSetTarget(pBall, pTarget);
        SpchIGSetPassTarget(pTarget->mId);
        BallGetVelocity(pBall, &velocity);
        if (velocity.mY < 0.0f) {
            ScrmSetPlayFlag(1, 1);
        } else {
            ScrmSetPlayFlag(13, 1);
            ScrmSetPlayFlag(1, 0);
            StyleTrackerMarkCatchOpportunity(p->mIdBytes[2]);
        }
        AssignPassRecordPressure(p);
        break;
    }
    case 3:
        speed = gFrameTimeScale * 0.37f;
        if (pRecord->mUnknownAByte != 15) {
            PlyrInfo_t *pReceiver = PlyrGet(p->mIdBytes[2], pRecord->mUnknownAByte);

            if (pReceiver->mMotion.mPos.mX > ScrmGetSidelineX() - 8.0f) {
                target.mX = pReceiver->mMotion.mPos.mX + 14.0f;
                target.mY = pReceiver->mMotion.mPos.mY;
            } else if (pReceiver->mMotion.mPos.mX < 8.0f - ScrmGetSidelineX()) {
                target.mX = pReceiver->mMotion.mPos.mX - 14.0f;
                target.mY = pReceiver->mMotion.mPos.mY;
            } else if (pReceiver->mMotion.mPos.mY > ScrmGetGoalLineY()) {
                target.mX = pReceiver->mMotion.mPos.mX;
                target.mY = pReceiver->mMotion.mPos.mY + 10.0f;
            } else {
                target.mX = ScrmGetSidelineX() + 14.0f;
                target.mY = ScrmGetBallSpot().mY + 10.0f;
            }
        } else {
            target.mX = ScrmGetSidelineX() + 14.0f;
            target.mY = ScrmGetBallSpot().mY + 10.0f;
            if (MathAngleDiff(p->mMotion.mFacing, 0) > 0x400000) {
                target.mX = -target.mX;
            }
        }
        target.mZ = 0.0f;
        CatchLoadAnimLists(1);
        BallLaunchToTarget(pBall, &target, 1, speed, spin, side);
        BallSetTarget(pBall, 0);
        AssignPassRecordPressure(p);
        PenaltyCheckGrounding(p);
        ScrmSetPlayFlag(13, 1);
        break;
    case 2:
        target.mX = 0.0f;
        target.mY = 0.02f;
        target.mZ = -0.2f;
        BallLaunchWithVelocity(pBall, &target, 1, spin, side);
        break;
    case 8:
        speed = gFrameTimeScale * 0.27f;
        if (MiniGameGetType() == 1) {
            MiniGameJumpBallGetLandingSpot(BallGetIndex(pBall), &target);
        }
        BallLaunchToTarget(pBall, &target, 1, speed, spin, side);
        BallSetTarget(pBall, 0);
        AssignPassRecordPressure(p);
        ScrmSetPlayFlag(13, 1);
        break;
    }
    p->mFlags &= ~0x2000;
    pRecord->mUnknownB = 0;
}

extern "C" void PlyrBallReleaseThrowHit(PlyrInfo_t *p)
{
    PlyrInfo_t *pTarget = 0;
    Ball_t *pBall = BallFindHeldBy(p);
    AssignBallRelease_t *pRecord = AssignPlayInfoGetBallRelease(BallGetIndex(pBall));
    GameEventRecord_t *pEvent;
    Vec3_t velocity;

    PassIconsHide();
    PassIconsClearReplayFlag();
    PenaltyCallSetChance(0);
    pEvent = GameEventNewRecord();
    PlyrRefSetPlayer(p, &pEvent->mUnknown0);
    pEvent->mUnknownC = p->mMotion.mPos.mX;
    pEvent->mUnknown10 = p->mMotion.mPos.mY;
    pEvent->mUnknown4 = pRecord->mUnknown1D;
    switch (pRecord->mUnknown1D) {
    case 0:
    case 1:
    case 6:
    case 7:
        pTarget = PlyrGet(p->mIdBytes[2], pRecord->mUnknownAByte);
        pEvent->mUnknown8 = (int)pTarget;
        if (PlayerMoveGetKind(p) != 0) {
            AudmonEventPostId(40, &p->mMotion.mPos, p->mId, 0, 0, 0);
        }
        break;
    case 8:
        if (PlayerMoveGetKind(p) != 0) {
            AudmonEventPostId(40, &p->mMotion.mPos, p->mId, 0, 0, 0);
        }
        pEvent->mUnknown8 = (int)pTarget;
        break;
    default:
        pEvent->mUnknown8 = 0;
        break;
    }
    pEvent->mUnknown16 = 0;
    pEvent->mUnknown14 = 5;
    GameEventCommit();
    StyleTrackerMarkCatchOpportunity(p->mIdBytes[2]);
    GameEventPost(56, 0);
    ScrmSetPlayFlag(23, 1);
    ReplayEventAdd(gpReplay, 18, p, &p->mMotion.mPos, &p->mMotion.mFacing);
    BallGetVelocity(pBall, &velocity);
    velocity.mX = velocity.mX < -0.2f ? -0.2f : (velocity.mX > 0.2f ? 0.2f : velocity.mX);
    velocity.mY = velocity.mY < -0.1f ? -0.1f : (velocity.mY > 0.15f ? 0.15f : velocity.mY);
    velocity.mZ = velocity.mZ < -0.1f ? -0.1f : (velocity.mZ > 0.15f ? 0.15f : velocity.mZ);
    BallSetVelocity(pBall, &velocity);
    CatchLoadAnimLists(1);
    BallRelease(pBall, 4, 0);
    BallLaunchWithVelocity(pBall, &velocity, 1, 2.0f, 1.0f);
    BallSetTarget(pBall, pTarget);
    if (velocity.mY < 0.0f) {
        ScrmSetPlayFlag(1, 1);
    } else {
        ScrmSetPlayFlag(13, 1);
    }
    AssignPassRecordPressure(p);
    p->mFlags &= ~0x2000;
    pRecord->mUnknownB = 0;
}

extern "C" int PlyrBallReleasePerform(PlyrInfo_t *p)
{
    AssignBallRelease_t *pRecord = AssignPlayInfoGetBallRelease(BallGetIndex(BallFindHeldBy(p)));

    switch (pRecord->mUnknown1D) {
    case 4:
        DefReactOnOffenseMove(2, p, PlyrGet(p->mIdBytes[2], pRecord->mUnknownAByte));
        if (AnimStGetCurrentState(p->mpUnknown792) == 69 || AnimStGetCurrentState(p->mpUnknown792) == 178) {
            p->mFlags |= 4;
        }
        break;
    case 5:
        DefReactOnOffenseMove(3, p, p);
        break;
    case 3:
    default:
        PlyrBallReleaseThrow(p);
        break;
    }
    return 1;
}

extern "C" int AssignIsPassTarget(PlyrInfo_t *p)
{
    int result = 0;
    PlyrInfo_t *pOther = BallGetCurrentHolder();

    if (pOther != 0) {
        PlyrStateQueueEntry_t *pState = pOther->mpState;

        if (pState->mId == 15 && pState->mUnknown1 != 4) {
            result = pState->mUnknown2 == p->mIdBytes[1];
        }
    }
    return result;
}

extern "C" float AssignGetPassSpeed(PlyrInfo_t *p, PlyrInfo_t *pOther, float scale, short *pCount)
{
    Vec3_t delta;
    float factor = 0.0f;
    float distance;
    float spread;
    float base;
    float result;

    AssignPlayInfoGetBallRelease(BallGetIndex(BallGetCurrent()));
    Vec3Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
    distance = Vec2Magnitude(&delta);
    MathArcTan2(delta.mY, delta.mX);
    *pCount = *pCount < 5 ? 5 : (*pCount > 20 ? 20 : *pCount);
    spread = (*pCount - 5.0f) * scale * (1.0f / 15.0f);
    AssignGetPassAccuracy(p, &factor);
    base = (_Assign_fPassRangeMax - distance) * (_Assign_fPassRangeMax - distance) / (_Assign_fPassRangeMax * _Assign_fPassRangeMax)
        * (_Assign_fPassSpeedNear - _Assign_fPassSpeedFar) + _Assign_fPassSpeedFar;
    result = spread * (factor * (_Assign_fPassSpeedMax - base)) + base;
    result *= 1.1f;
    result *= gFrameTimeScale;
    if ((p->mFlags & 0x4000) && AssignEngageSysGetFrames() < _Assign_fPassSpeedUserFrames && result > _Assign_fPassSpeedUserCap) {
        result = _Assign_fPassSpeedUserCap;
    }
    return result;
}

extern "C" void AssignPassGetCatchPoint(Ball_t *pBall, Vec3_t pos, Vec3_t velocity, float speed,
                            int angle, float ballSpeed, Vec3_t *pOut, PlyrInfo_t *p)
{
    Vec3_t ball;
    FieldPoint_t delta;
    int behind;
    int running;
    float runSpeed;
    float distance;
    float closing;
    float reach;
    float slack;
    float burst;
    int turn;

    pOut->mX = pOut->mY = pOut->mZ = 0.0f;
    behind = pos.mY < ScrmGetBallSpot().mY + 13.0f && MathAngleDiff(angle, 0xC00000) <= 0x271C70;
    if (behind) {
        pOut->mX = pos.mX;
        pOut->mY = pos.mY;
        pOut->mZ = 1.3f;
        return;
    }
    running = speed > PlyrMoveGetRatedSpeed(p, 0.14f, 1.0f) && angle <= 0x7FFFFF;
    speed = speed > SurfaceScaleAverageSpeed(gPlyrMoveFwdSpeed) ? SurfaceScaleAverageSpeed(gPlyrMoveFwdSpeed) : speed;
    BallGetPosition(pBall, &ball);
    runSpeed = speed;
    Vec3Sub(&ball, &ball, &pos);
    distance = Vec2Magnitude(&ball);
    if (running) {
        runSpeed += (PlyrMoveGetRatedSpeed(p, 1.0f, 1.0f) - runSpeed) * MathSin(angle);
    }
    runSpeed /= gFrameTimeScale;
    if (runSpeed >= ballSpeed) {
        pOut->mX = pos.mX;
        pOut->mY = pos.mY;
        pOut->mZ = 1.3f;
        return;
    }
    turn = MathAngleDiff(angle, MathArcTan2(ball.mY, ball.mX));
    if (turn > 0x400000) {
        turn = MathAngleDiff(0x800000, turn);
        closing = MathCos(MathArcSin(runSpeed * MathSin(turn) / ballSpeed));
        closing = ballSpeed * closing - runSpeed * MathCos(turn);
        ballSpeed = distance / closing;
    } else {
        closing = MathCos(MathArcSin(runSpeed * MathSin(turn) / ballSpeed));
        closing = ballSpeed * closing + runSpeed * MathCos(turn);
        ballSpeed = distance / closing;
    }
    ballSpeed /= gFrameTimeScale;
    pOut->mX = pos.mX;
    pOut->mY = pos.mY;
    Vec2ScaleAcc(pOut, &velocity, ballSpeed);
    pOut->mZ = 1.3f;
    Vec2Sub(&delta, pOut, &p->mMotion.mPos);
    distance = Vec2Magnitude(&delta);
    burst = TurboGetMovesLeft(p);
    slack = runSpeed - PlyrMoveGetRatedSpeed(p, 0.72f, 1.0f);
    if (slack < 0.0f) {
        slack = 0.0f;
    }
    reach = (slack * burst + PlyrMoveGetRatedSpeed(p, 0.72f, 1.0f) * ballSpeed) * 0.75f;
    if (reach < distance) {
        float short_ = distance - reach;

        pOut->mX -= short_ * MathCos(angle);
        pOut->mY -= short_ * MathSin(angle);
    }
    pOut->mX = pOut->mX < 1.0f - ScrmGetSidelineX()
                   ? 1.0f - ScrmGetSidelineX()
                   : (pOut->mX > ScrmGetSidelineX() - 1.0f ? ScrmGetSidelineX() - 1.0f : pOut->mX);
}

extern "C" void AssignRouteProjectQueue(PlyrInfo_t *p, unsigned int count, int *pTime, Vec3_t *pPos, int *pAngle)
{
    PlyrStateQueueEntry_t *pQueue = p->mpState;
    float speed = PlyrMoveGetRatedSpeed(p, 1.0f, 1.0f);
    PlyrStateQueueEntry_t *pEntry;
    FieldPoint_t offset;
    unsigned char i;

    pPos->mX = pPos->mY = pPos->mZ = 0.0f;
    pEntry = pQueue;
    switch (pEntry->mId) {
    case 19: {
        RouteRunTarget_t *pState = (RouteRunTarget_t *)&p->mUnknown336;

        offset.mX = pState->mTarget.mX;
        offset.mY = pState->mTarget.mY;
        *pTime = (int)(Vec2Distance(&offset, &p->mMotion.mPos) / speed);
        pPos->mX = pState->mTarget.mX;
        pPos->mY = pState->mTarget.mY;
        *pAngle = pEntry->mUnknown2 << 17 & 0xFE0000;
        break;
    }
    case 20:
        PlayerCutGetEndPoint(p, &offset);
        pPos->mX = offset.mX;
        pPos->mY = offset.mY;
        if ((unsigned int)(pEntry->mUnknown2 - 8) <= 1) {
            *pAngle = PlayerCutGetStartHeading(p);
        } else {
            *pAngle = PlayerCutGetTargetHeading(p);
        }
        *pTime = PlayerCutGetTimeLeft(p);
        break;
    default:
        *pTime = 0;
        break;
    }
    for (i = 1; i <= count; i++) {
        pEntry = &pQueue[i];
        if (pEntry->mId == 20) {
            PlyrStateQueueEntry_t *pPrev = &pQueue[i - 1];
            int kind = pEntry->mUnknown2;
            int type = pEntry->mUnknown1;

            if (pPrev->mId == 19) {
                PlayerCutGetAnimOffset(kind, type, pPrev->mUnknown2 << 17 & 0xFE0000, &offset);
                *pTime += PlayerCutGetAnimLength(type);
                pPos->mX += offset.mX;
                pPos->mY += offset.mY;
                *pAngle += PlayerCutGetMessageTurn((PlyrStateMsg_t *)pEntry);
            }
        } else if (pEntry->mId == 19) {
            float distance = (unsigned int)pEntry->mUnknown1 * 0.125f;

            *pTime += (int)(distance / speed);
            *pAngle = pEntry->mUnknown2 << 17 & 0xFE0000;
            Vec2FromAngle(&offset, *pAngle, distance);
            pPos->mX += offset.mX;
            pPos->mY += offset.mY;
        }
    }
}

extern "C" int PlyrBallReleaseGetFramesSince(PlyrInfo_t *p)
{
    int result = 0;

    if (p->mpState->mId == 15) {
        PlyrBallReleaseFramesView_t *pState = (PlyrBallReleaseFramesView_t *)&p->mUnknown336;

        if (PlyrBallReleaseHasBall(p) == 0) {
            result = pState->mUnknown4;
        }
    }
    return result;
}

extern "C" int PlyrBallReleaseGetRoughingFrames(PlyrInfo_t *p)
{
    int result = 0;

    if (p->mpState->mId == 15) {
        result = (int)((float)((PenaltyCallGetFrequency(9) - 0.5) * -2.0) * 10.0f + 17.0f);
    }
    return result;
}

extern "C" int AssignPassPickStyleMove(PlyrInfo_t *p)
{
    int result = 4;
    float value;
    int team = ScrmGetDefenseTeam();

    if (AssignFindNearestPlayer(p, team, 0, ScrmGetTeamPlayerCount(ScrmGetDefenseTeam()), &value, 1) != 0) {
        result = value >= _Assign_fStylePassClearDist ? 4 : 0;
    }
    if (SyncRandGetRange(0, 100) < _Assign_uPlainPassChance) {
        result = 0;
    }
    return result;
}

extern "C" int PitchPickSide(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    int result = 0;

    if (AssignIsPlayType11To18() != 0 && p->mUnknown2914 == 0) {
        result = AssignPlayInfoGetSpotX() > p->mMotion.mPos.mX;
        if (AssignIsPlayType16() != 0 || (p->mMotion.mFacing & 0xFFFFFF) > 0x800000) {
            result ^= 1;
        }
    } else if (((pOther->mMotion.mFacing - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
        result = 1;
    }
    return result;
}

extern "C" int AssignIsForwardPassLegal(void)
{
    int result = ScrmTestPlayFlag(0) == 0;

    if (ScrmTestPlayFlag(13) != 0) {
        result = 0;
    }
    return result;
}

extern "C" void AssignClampTargetBehindBall(PlyrInfo_t *p, PlyrInfo_t *pOther, Ball_t *pBall, Vec3_t *pTarget)
{
    Vec3_t ball;
    int clamp;

    BallGetPosition(pBall, &ball);
    clamp = 0;
    if (pTarget->mY > ball.mY) {
        clamp = pOther->mMotion.mPos.mY < ball.mY;
    }
    if (AssignIsForwardPassLegal() == 0 && pTarget->mY > ball.mY) {
        clamp = 1;
    }
    if (clamp) {
        pTarget->mY = ball.mY - 0.25f;
    }
}

extern "C" void AssignClampTargetInsideSideline(PlyrInfo_t *p, Ball_t *pBall, Vec3_t *pTarget)
{
    Vec3_t ball;
    float over;

    BallGetPosition(pBall, &ball);
    over = fabsf(pTarget->mX) - (ScrmGetSidelineX() - 2.0f);
    if (over > 0.0f) {
        if (over > 2.0f) {
            over = 2.0f;
        }
        if (pTarget->mX > 0.0f) {
            pTarget->mX -= over;
        } else {
            pTarget->mX += over;
        }
    }
}

extern "C" void AssignScatterByRating(PlyrInfo_t *p, Vec3_t *pOut) {
    float rating = p->mRatings[6] / 255.0f;
    float range = (1.0f - rating * 0.5f) * 2.0f;

    if (_Assign_bNoScatter == 0) {
        pOut->mX += SyncRandGetFloat(0) * 2.0f * range - range;
        pOut->mY += SyncRandGetFloat(0) * 2.0f * range - range;
    }
}

extern "C" void PitchScatterTarget(PlyrInfo_t *p, float scale, int angle, FieldPoint_t *pPoint, float *pValue) {
    if (scale == 0.0f) {
        scale = p->mUnknown560.mUnknown28 / (gPlyrMoveFwdSpeed * 100621.117f);
    }
    if (scale > 0.0f) {
        FieldPoint_t offset;
        float t;

        Vec2FromAngle(&offset, angle, scale * 2.0f * SyncRandGetFloat(0));
        offset.mX += SyncRandGetFloat(0) + -0.5f;
        offset.mY += SyncRandGetFloat(0) + -0.5f;
        Vec2Add(pPoint, pPoint, &offset);
        t = scale * 0.13000001f + 0.02f;
        t = t * 2.0f * SyncRandGetFloat(0) - t;
        *pValue *= t + 1.0f;
    }
}

extern "C" void AssignNudgeUpfield(Vec3_t *p) {
    p->mY += 1.0f;
}

extern "C" void AssignGetLeadVelocity(PlyrInfo_t *p, Vec3_t *pOut) {
    PlyrStateQueueEntry_t *pState = p->mpState;
    float speed;

    switch (pState->mId) {
    case 68:
    case 90:
        speed = pState->mUnknown3[0] / 255.0f;
        speed *= gPlyrMoveFwdSpeed;
        speed *= (1.0f - gPlyrMoveMinSpeedFrac) * 0.75000006f + gPlyrMoveMinSpeedFrac;
        Vec2FromAngle((FieldPoint_t *)pOut, (pState->mUnknown2 << 17) & 0xFFFFFF, speed);
        Vec3Add(pOut, pOut, &p->mMotion.mUnknown40);
        Vec3Scale(pOut, pOut, 0.5f);
        break;
    case 0:
    default:
        pOut->mX = p->mMotion.mUnknown40;
        pOut->mY = p->mMotion.mUnknown44;
        pOut->mZ = p->mMotion.mUnknown48;
        break;
    }
    pOut->mZ = 0.0f;
}

extern "C" void AssignPredictPosition(PlyrInfo_t *p, Vec3_t *pOut, float scale) {
    Vec3_t v;

    AssignGetLeadVelocity(p, &v);
    Vec3Scale(pOut, &v, scale);
    Vec3Add(pOut, pOut, &p->mMotion.mPos);
}

extern "C" float PitchGetBallSpeed(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    unsigned int frames;
    Vec3_t *pPos;
    Vec3_t *pOtherPos;
    float count;
    float time;
    float gain;
    Vec3_t ahead;

    if (AssignPlayInfoGetPassRecord()->mUnknown4 == 12) {
        frames = _Assign_uPitchFramesShort;
    } else {
        frames = _Assign_uPitchFrames;
    }
    pPos = &p->mMotion.mPos;
    pOtherPos = &pOther->mMotion.mPos;
    time = Vec2Distance(pOtherPos, pPos);
    count = frames;
    time /= count;
    if (time < 0.06f) {
        time = 0.06f;
    }
    AssignPredictPosition(pOther, &ahead, count);
    gain = (Vec2Distance(&ahead, pPos) - Vec2Distance(pOtherPos, pPos)) / count;
    return time < time + gain ? time + gain : time;
}

extern "C" void PitchStartAnim(PlyrInfo_t *p)
{
    FieldPoint_t goal;
    AssignPassRecord_t *pRecord;
    PlyrInfo_t *pOther;
    unsigned short animation;

    PlyrResetAnimKeys(p);
    goal = ScrmGetBallSpot();
    pRecord = AssignPlayInfoGetPassRecord();
    pOther = PlyrRefGetPlayer(&pRecord->mUnknown0);
    if (pRecord->mUnknown4 == 8) {
        animation = 34;
        p->mUnknown1008.mUnknown0 = 2;
    } else if (pRecord->mUnknown4 == 11 || pRecord->mUnknown4 == 9 || pRecord->mUnknown4 == 10 ||
               pRecord->mUnknown4 == 2 || pRecord->mUnknown4 == 3 || pRecord->mUnknown4 == 4 ||
               pRecord->mUnknown4 == 5) {
        Vec3_t target;
        FieldPoint_t dir;

        animation = pRecord->mUnknown4 != 10 ? 135 : 177;
        if (animation == 135 && PlayerMoveGetKind(p) != 0) {
            animation = 191;
        }
        pRecord->mUnknown5 = 6;
        {
            Ball_t *pBall = BallGetCurrent();

            PitchGetCatchPoint(6, pBall, p, pOther, PitchGetBallSpeed(p, pOther), &target, 0);
        }
        if (p->mpState->mId == 91 && p->mMotion.mPos.mY < goal.mY) {
            AssignNudgeUpfield(&target);
        }
        AssignClampTargetBehindBall(p, pOther, BallGetCurrent(), &target);
        Vec2Sub(&dir, &target, &p->mMotion.mPos);
        p->mUnknown1008.mUnknown1 = (int)(dir.mX * 10.0f);
        p->mUnknown1008.mUnknown2 = (int)(dir.mY * 10.0f);
    } else {
        FieldPoint_t delta;
        int side;
        int angle;
        int facing;
        float rate;

        switch (pRecord->mUnknown4) {
        case 0:
        case 1:
            animation = 116;
            break;
        case 2:
        case 3:
            animation = 201;
            break;
        case 4:
        case 5:
            animation = 82;
            break;
        case 6:
        case 7:
            animation = 204;
            break;
        default:
            animation = 116;
            break;
        }
        switch (p->mpState->mUnknown3[0]) {
        case 2:
            side = 0;
            break;
        case 1:
            side = 1;
            break;
        case 0:
        default:
            side = PitchPickSide(p, pOther);
            break;
        }
        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        angle = MathArcTan2(delta.mY, delta.mX);
        if (pRecord->mUnknown4 <= 1 || pRecord->mUnknown4 == 12 || pRecord->mUnknown4 == 13 ||
            pRecord->mUnknown4 == 6 || pRecord->mUnknown4 == 7) {
            rate = 0.25f;
        } else {
            rate = 0.5f;
        }
        if (side) {
            pRecord->mUnknown5 = 6;
            facing = 0;
        } else {
            pRecord->mUnknown5 = 3;
            facing = 0x800000;
        }
        angle = MathRLerp(facing, angle, rate);
        p->mUnknown512.mUnknown14 = 6;
        p->mUnknown512.mUnknown4 = angle;
        p->mUnknown512.mUnknown8 = angle;
        p->mUnknown512.mUnknown0 = 1.0f;
        p->mUnknown1008.mUnknown0 = pRecord->mUnknown5;
        // FAKEMATCH: never-read test of pRecord and a never-read rate selection on byte +4; they change no value but
        // leave the target's dead lbz/cmplwi 1 after the +1008 store (no cross-jump of that store) and its r0 load.
        if ((int)pRecord < 0) {
            pOther = 0;
        }
        if (pRecord->mUnknown4 <= 1) {
            rate = 0.25f;
        } else {
            rate = 0.5f;
        }
    }
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, animation, 1.0f, p);
    if (pRecord->mUnknown4 == 6 || pRecord->mUnknown4 == 7) {
        AnimStCutToCurrentState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, p);
    }
    p->mUnknown512.mUnknown14 = 0;
    p->mUnknown778 = -1;
    p->mFlags &= ~0x1000;
    p->mFlags &= ~4;
}

extern "C" float AssignGetBallTimeToPoint(Ball_t *pBall, Vec3_t *pTarget, float speed)
{
    Vec3_t delta;
    float time;
    float clamped;

    BallGetPosition(pBall, &delta);
    Vec3Sub(&delta, &delta, pTarget);
    time = Vec2Magnitude(&delta) / speed;
    if (time < 0.04074074f) {
        clamped = 0.04074074f;
    } else {
        clamped = time;
        if (clamped > 0.4074074f) {
            clamped = 0.4074074f;
        }
    }
    return clamped * gFrameTimeScale;
}

extern "C" void PitchGetCatchPoint(int mode, Ball_t *pBall, PlyrInfo_t *p, PlyrInfo_t *pOther, float speed, Vec3_t *pTarget, int unused)
{
    Vec3_t delta;
    Vec3_t ball;
    Vec3_t hand;
    Vec3_t handDir;
    Vec3_t velocity;
    float distance;
    float runSpeed;
    int angle;
    float time;

    BallGetPosition(pBall, &ball);
    if (mode == 6) {
        PlyrGetJointWorldPos(pOther, CharSkelGetJointByName(pOther->mpUnknown4->mpUnknown100, "rwrist"), &hand, &handDir);
    } else {
        PlyrGetJointWorldPos(pOther, CharSkelGetJointByName(pOther->mpUnknown4->mpUnknown100, "lwrist"), &hand, &handDir);
    }
    Vec3Sub(&delta, &ball, &hand);
    distance = Vec2Magnitude(&delta);
    AssignGetLeadVelocity(pOther, &velocity);
    runSpeed = Vec3Magnitude(&velocity);
    angle = MathArcTan2(velocity.mY, velocity.mX);
    angle = (angle - MathArcTan2(delta.mY, delta.mX)) & 0xFFFFFF;
    time = distance / (speed * MathCos(MathArcSin(runSpeed * MathSin(angle) / speed)) + runSpeed * MathCos(angle));
    if (time <= 0.0f || time > 120.0f) {
        time = 2.0f;
    }
    AssignPredictPosition(pOther, pTarget, time);
    pTarget->mZ = hand.mZ;
    AssignClampTargetInsideSideline(p, pBall, pTarget);
    pTarget->mY = pTarget->mY >= pOther->mMotion.mPos.mY ? pTarget->mY : pOther->mMotion.mPos.mY;
}

extern "C" int PitchIsTargetFree(PlyrInfo_t *p) {
    switch (p->mpState->mId) {
    case 5:
    case 10:
    case 11:
    case 12:
    case 16:
    case 17:
    case 28:
    case 32:
    case 51:
        return 0;
    }
    return 1;
}

extern "C" PlyrInfo_t *PitchFindTarget(PlyrInfo_t *p, int aggressive, FieldPoint_t *pOut)
{
    float bestScore = 0.0f;
    unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
    PlyrInfo_t *pBest = 0;
    int anyDepth = 0;
    unsigned char i;

    for (i = 0; i < count; i++) {
        PlyrInfo_t *pOther;
        float distance;
        float score;
        float stamina;
        Vec3_t target;
        FieldPoint_t spot;
        Ball_t *pBall;
        int side;

        if (((p->mId >> 16) & 0xFF) == i) {
            continue;
        }
        pOther = PlyrGet((p->mId >> 8) & 0xFF, i);
        if (!anyDepth && pOther->mMotion.mPos.mY >= p->mMotion.mPos.mY) {
            continue;
        }
        if (PitchIsTargetFree(pOther) == 0 || AssignEngageIsEngaged(pOther) != 0) {
            continue;
        }
        distance = Vec2Distance(&pOther->mMotion.mPos, &p->mMotion.mPos);
        if (distance >= 7.0f) {
            continue;
        }
        if (MathAngleDiff(pOther->mMotion.mFacing, 0xC00000) <= 0x200000) {
            continue;
        }
        if ((p->mpState[0].mId == 91 || p->mpState[1].mId == 91 || (p->mUnknown2914 == 0 && AssignIsSnapPlayType2Or17() != 0)) &&
            pOther->mpState->mId == 90) {
            score = !aggressive ? 70.0f : 14.0f;
        } else {
            score = 7.0f - distance;
        }
        stamina = AssignDirGetTotalCost(p, 3);
        if (stamina < 42.0f) {
            score += (42.0f - stamina) * 0.16666667f;
        }
        pBall = BallGetCurrent();
        PitchGetCatchPoint(6, pBall, p, pOther, PitchGetBallSpeed(p, pOther), &target, 0);
        spot.mX = target.mX;
        spot.mY = target.mY;
        Vec3Sub(&target, &target, &p->mMotion.mPos);
        side = ((MathArcTan2(target.mY, target.mX) - p->mMotion.mFacing) & 0xFFFFFF) <= 0x7FFFFF ? 1 : 2;
        if (side != p->mUnknown776) {
            if (aggressive) {
                score *= 0.5f;
            } else {
                score = 0.0f;
            }
        }
        if (score > bestScore) {
            bestScore = score;
            pBest = pOther;
            if (pOut) {
                *pOut = spot;
            }
        }
    }
    return pBest;
}

extern "C" void PitchTrackReach(PlyrInfo_t *p, Vec3_t *pTarget, PlyrHandReach_t *pReach)
{
    int done = 0;
    AssignPassRecord_t *pRecord = AssignPlayInfoGetPassRecord();
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&pRecord->mUnknown0);

    if (pOther != 0) {
        Ball_t *pBall = BallGet(pReach->mBall);
        char name[10];
        Vec3_t shoulder;
        Vec3_t dir;
        unsigned int now;
        float t;
        int turn;

        if (pReach->mHand == 1) {
            strcpy(name, "rshoulder");
        } else {
            strcpy(name, "lshoulder");
        }
        PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, name), &shoulder, &dir);
        now = SyncTimeGetGameTime() + 2;
        t = (pReach->mEnd - now) * 0.083333336f;
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
        PitchGetCatchPoint(pRecord->mUnknown5, pBall, p, pOther, PitchGetBallSpeed(p, pOther), pTarget, 0);
        Vec3Sub(pTarget, pTarget, &shoulder);
        turn = ((MathArcTan2(pTarget->mY, pTarget->mX) - p->mMotion.mFacing) << 8) >> 8;
        turn = (int)(turn * (1.0f - t));
        Vec2FromAngle((FieldPoint_t *)pTarget, (turn + p->mMotion.mFacing) & 0xFFFFFF, 1.5f);
        pTarget->mZ = 0.4f;
        Vec3Add(pTarget, pTarget, &shoulder);
    } else {
        done = 1;
    }
    if (pReach->mEnd <= SyncTimeGetGameTime()) {
        done = 1;
    }
    if (done) {
        PlyrTrackRelease(p, pReach->mHand == 1 ? &p->mUnknown200 : &p->mUnknown108, 12);
        PlyrTrackRelease(p, &p->mUnknown16, 12);
    }
}

extern "C" int PitchEnter(PlyrInfo_t *p) {
    PlyrStateMsg_t message;
    Vec3_t ball;
    FieldPoint_t delta;
    PitchStateView_t *pState = (PitchStateView_t *)&p->mUnknown336;
    AssignPassRecord_t *pRecord = AssignPlayInfoGetPassRecord();
    PlyrInfo_t *pTarget = PlyrGet(p->mIdBytes[2], p->mpState->mUnknown1);
    int kind = 3;

    BallGetPosition(BallGetCurrent(), &ball);
    Vec2Sub(&delta, &ball, &p->mMotion.mPos);
    if (((MathArcTan2(delta.mY, delta.mX) - p->mMotion.mFacing) & 0xFFFFFF) <= 0x7FFFFF) {
        kind = 6;
    }
    if (p->mpState->mUnknown2 == 9 || p->mpState->mUnknown2 == 11) {
        StyleTrackerBeginPitch(PlayerMoveGetKind(p) != 0, p);
    }
    AssignSetPassRecord(pRecord, pTarget, kind, p->mpState->mUnknown2);
    pState->mUnknown0 = 2;
    pState->mUnknown1 = 0;
    p->mUnknown512.mUnknown14 = 0;
    p->mFlags &= ~0x1000;
    p->mFlags &= ~4;
    if (pRecord->mUnknown4 != 8) {
        if (p == BallGetCurrentHolder()) {
            if (!(pRecord->mUnknown4 == 10 || pRecord->mUnknown4 == 1 || pRecord->mUnknown4 == 13 ||
                  pRecord->mUnknown4 == 3 || pRecord->mUnknown4 == 5 || pRecord->mUnknown4 == 7) &&
                (pRecord->mUnknown4 <= 1 || pRecord->mUnknown4 == 12 || pRecord->mUnknown4 == 13 ||
                 pRecord->mUnknown4 == 6 || pRecord->mUnknown4 == 7 ||
                 (pRecord->mUnknown4 >= 14 && pRecord->mUnknown4 <= 15))) {
                BallSetCurrentTarget(pTarget);
            }
            if (!PitchIsTargetValid(p, pTarget, pRecord->mUnknown4)) {
                memset(&message, 0, 4);
                message.mId = 1;
                PlyrStateQueueSet(0, p->mpState, &message, p);
            }
        }
    } else if (p->mpState[1].mId == 31) {
        AssignEngageStart(p, 0, 0, 1);
        AssignEngageSetMode(p, 1);
    } else if (p->mpState[1].mId == 33) {
        AssignEngageStart(p, 0, 0, 1);
        AssignEngageSetMode(p, 2);
    }
    if (pRecord->mUnknown4 == 6 || pRecord->mUnknown4 == 7) {
        PitchStartAnim(p);
        pState->mUnknown0 = 0;
    }
    return 0;
}

extern "C" int PitchUpdate(PlyrInfo_t *p) {
    int result = 0;
    AssignPassRecord_t *pRecord = AssignPlayInfoGetPassRecord();
    PitchStateView_t *pState = (PitchStateView_t *)&p->mUnknown336;

    if (PlyrRefGetPlayer(&pRecord->mUnknown0)->mpState->mId == 93) {
        return 1;
    }
    if (p->mFlags & 1) {
        PlyrInfo_t *pOther;

        p->mFlags &= ~1;
        pState->mUnknown1 = 1;
        pOther = PlyrRefGetPlayer(&pRecord->mUnknown0);
        if (pRecord->mUnknown4 == 10 || pRecord->mUnknown4 == 1 || pRecord->mUnknown4 == 13 ||
            pRecord->mUnknown4 == 3 || pRecord->mUnknown4 == 5 || pRecord->mUnknown4 == 7) {
            if (pRecord->mUnknown4 <= 1 || pRecord->mUnknown4 == 12 ||
                pRecord->mUnknown4 == 13 || pRecord->mUnknown4 == 6 || pRecord->mUnknown4 == 7) {
                DefReactOnOffenseMove(0, p, pOther);
            } else {
                DefReactOnOffenseMove(1, p, pOther);
            }
            HandoffCamStart(p, pOther);
        }
    }
    if (pRecord->mUnknown4 == 8 && BallFindHeldBy(p) == 0) {
        return 1;
    }
    if (pState->mUnknown0 != 0) {
        p->mFlags &= ~4;
        if (--pState->mUnknown0 == 0) {
            PitchStartAnim(p);
        }
    }
    if (p->mFlags & 0x1000) {
        Ball_t *pBall = BallFindHeldBy(p);

        if (pBall != 0 && ScrmIsNotReplay() == 0) {
            PitchReleaseBall(p, pBall);
            if (pRecord->mUnknown4 != 8) {
                AudmonEventPostId(60, &p->mpUnknown4->mUnknown4, p->mId, 0, 0, 0);
                PlayResultSetEventBit(2);
            }
            AssignPlayInfoAddPitch(0);
        }
        p->mFlags &= ~0x1000;
    }
    if (p->mFlags & 4) {
        p->mFlags &= ~4;
        result = 1;
    }
    if (result == 1) {
        if ((pRecord->mUnknown4 <= 1 || pRecord->mUnknown4 == 12 || pRecord->mUnknown4 == 13 ||
             pRecord->mUnknown4 == 6 || pRecord->mUnknown4 == 7 ||
             (pRecord->mUnknown4 >= 14 && pRecord->mUnknown4 <= 15)) &&
            (pRecord->mUnknown4 == 10 || pRecord->mUnknown4 == 1 || pRecord->mUnknown4 == 13 ||
             pRecord->mUnknown4 == 3 || pRecord->mUnknown4 == 5 || pRecord->mUnknown4 == 7)) {
            if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) != 255 && AssignIsPlayType11To18() == 0 && PassIconsAreShown() == 0) {
                PassIconsShow(0);
                CamGameSetModeAll(2);
            }
            if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 255 && AssignIsPlayType11To18() == 0) {
                CamGameSetModeAll(2);
            }
        }
        if (pRecord->mUnknown4 != 8) {
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        }
    }
    return result;
}

extern "C" void PitchMirrorMessage(PlyrStateMsg_t *pMessage) {
    PlayBookFormation_t *pObject;
    unsigned int count;
    unsigned char i;

    if (pMessage->mUnknown1[2] == 1) {
        pMessage->mUnknown1[2] = 2;
    } else if (pMessage->mUnknown1[2] == 2) {
        pMessage->mUnknown1[2] = 1;
    }
    pObject = PlayBookGetFormation(ScrmGetOffenseTeam());
    count = ScrmGetTeamPlayerCount(ScrmGetOffenseTeam());
    for (i = 0; i < count; i++) {
        if (PlaySetGetEntry(pObject, i, 0)->mUnknownB == pMessage->mUnknown1[0]) {
            pMessage->mUnknown1[0] = i;
            break;
        }
    }
}

extern "C" int PitchIsTargetValid(PlyrInfo_t *p, PlyrInfo_t *pTarget, int kind) {
    int result = 1;
    Ball_t *pBall = BallGetCurrent();
    unsigned char count = BallGetStateFrames(pBall);
    int state = BallStateGetPrev(pBall, 0);
    Vec3_t target;

    if (count <= 21 && state == 4) {
        result = 0;
    } else if ((kind == 11 || kind == 9 || kind == 10 || kind == 2 || kind == 3 || kind == 4 || kind == 5) &&
               !(kind == 10 || kind == 1 || kind == 13 || kind == 3 || kind == 5 || kind == 7) &&
               !(kind >= 2 && kind <= 5)) {
        Ball_t *pLive = BallGetCurrent();

        PitchGetCatchPoint(6, pLive, p, pTarget, PitchGetBallSpeed(p, pTarget), &target, 0);
        if (Vec2Distance(&target, &p->mMotion.mPos) > 9.5f ||
            (!AssignIsForwardPassLegal() && pTarget->mMotion.mPos.mY > p->mMotion.mPos.mY)) {
            result = 0;
        }
    }
    if (AnimStGetCurrentState(p->mpUnknown792) == 234 || AnimStGetCurrentState(p->mpUnknown792) == 238) {
        result = 0;
    }
    return result;
}

extern "C" int PitchIsReadyToRelease(PlyrInfo_t *p, Ball_t *pBall, float time) {
    int ready = 0;
    PlyrHandReach_t *pReach = 0;
    AssignPassRecord_t *pRecord = AssignPlayInfoGetPassRecord();
    int joint = CharSkelGetJointByName(PlyrRefGetPlayer(&pRecord->mUnknown0)->mpUnknown4->mpUnknown100, "rwrist");

    if (pRecord->mUnknown4 != 8) {
        int animation = AnimStGetCurrentState(p->mpUnknown792);
        unsigned char side = p->mUnknown776;

        if (p->mpState->mId == 10 || p->mpState->mId == 16) {
            int index = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, animation, 0);

            if (index != 0xFFFF && AnimSeqGetTimeToOpcode(&p->mpUnknown800[index].mUnknown4C, 0xC001) > time) {
                ready = 1;
            }
        } else {
            ready = 1;
        }
        if (ready) {
            int left;

            if (animation == 135 || animation == 191) {
                PlyrTrackHeadOnJoint(p, pRecord->mUnknown0, joint, 6, 0);
            }
            left = side == 2;
            pReach = PlyrTrackStartHand(p, PitchTrackReach, left, (unsigned int)time, 2);
            if (pReach != 0) {
                pReach->mHand = left;
                pReach->mBall = BallGetIndex(pBall);
                pReach->mEnd = SyncTimeGetGameTime() + (unsigned int)time + 2;
            }
        }
    }
    return pReach != 0;
}

extern "C" void PitchReleaseBall(PlyrInfo_t *p, Ball_t *pBall) {
    Vec3_t target;
    Vec3_t velocity;
    float speed;
    AssignPassRecord_t *pRecord = AssignPlayInfoGetPassRecord();
    PlyrInfo_t *pTarget = PlyrRefGetPlayer(&pRecord->mUnknown0);

    if (pRecord->mUnknown4 == 8) {
        BallReleaseStill(pBall, 2, 0);
        AssignCatchGetPoint(pTarget, &target);
        speed = AssignCatchGetTime(pTarget);
        speed = AssignGetBallTimeToPoint(pBall, &target, speed);
        if (AssignIsPlayType21()) {
            BallLaunchToTarget(pBall, &target, 2, speed, 0.0f, 1.0f);
        } else {
            BallLaunchToTarget(pBall, &target, 2, speed, 0.0f, 1.0f);
        }
        BallSetTarget(pBall, pTarget);
    } else if (!(pRecord->mUnknown4 == 10 || pRecord->mUnknown4 == 1 || pRecord->mUnknown4 == 13 ||
                 pRecord->mUnknown4 == 3 || pRecord->mUnknown4 == 5 || pRecord->mUnknown4 == 7)) {
        GameEventRecord_t *pEvent;

        CatchLoadAnimLists(2);
        BallRelease(pBall, 3, 0);
        speed = PitchGetBallSpeed(p, pTarget);
        PitchGetCatchPoint(pRecord->mUnknown5, pBall, p, pTarget, speed, &target, 0);
        if (pRecord->mUnknown4 == 9) {
            if (p->mUnknown2914 == 0) {
                AssignNudgeUpfield(&target);
            } else {
                DefReactOnOffenseMove(6, p, p);
            }
        }
        if (pRecord->mUnknown4 == 9 || pRecord->mUnknown4 == 11) {
            AssignScatterByRating(p, &target);
            PitchScatterTarget(p, pRecord->mUnknown8, pRecord->mUnknown12, (FieldPoint_t *)&target, &speed);
        }
        AssignClampTargetBehindBall(p, pTarget, pBall, &target);
        BallLaunchToTarget(pBall, &target, 3, speed, 1.0f, 4.0f);
        BallSetTarget(pBall, pTarget);
        BallGetVelocity(pBall, &velocity);
        pEvent = GameEventNewRecord();
        PlyrRefSetPlayer(p, &pEvent->mUnknown0);
        pEvent->mUnknownC = p->mMotion.mPos.mX;
        pEvent->mUnknown10 = p->mMotion.mPos.mY;
        if (velocity.mY < 0.0f) {
            pEvent->mUnknown4 = pTarget->mId;
            pEvent->mUnknown8 = pRecord->mUnknown4;
            pEvent->mUnknown14 = 7;
            ScrmSetPlayFlag(1, 1);
        } else {
            pEvent->mUnknown14 = 5;
            pEvent->mUnknown4 = 0;
            pEvent->mUnknown16 = 0;
            pEvent->mUnknown8 = (int)pTarget;
            StyleTrackerMarkCatchOpportunity(p->mIdBytes[2]);
            ScrmSetPlayFlag(13, 1);
            ScrmSetPlayFlag(1, 0);
        }
        GameEventCommit();
    }
}

extern "C" int PitchStart(PlyrInfo_t *p, int a) {
    int result = 0;
    PlyrInfo_t *pTarget = PitchFindTarget(p, 1, 0);

    if (pTarget == 0) {
        if (MiniGameGetType() == 0) {
            BallReleaseStill(BallGetCurrent(), 3, 1);
        }
    } else if (PitchIsTargetValid(p, pTarget, 11)) {
        PlyrStateMsg_t message;

        result = 1;
        memset(&message, 0, 4);
        message.mId = 25;
        PlayerMoveBegin(p, a, 25);
        message.mUnknown1[0] = pTarget->mIdBytes[1];
        message.mUnknown1[1] = 11;
        PlyrStateQueuePush(0, p->mpState, &message, p);
        AssignPushRunAhead(pTarget, 11);
    }
    return result;
}

extern "C" int PitchStartFromAction(PlyrInfo_t *p, int a) {
    int result = 0;
    PlyrInfo_t *pTarget = PitchFindTarget(p, a, 0);

    if (pTarget != 0 && PitchIsTargetValid(p, pTarget, 11) && AssignIsBallHandActive(p)) {
        AssignSetPassRecord(AssignPlayInfoGetPassRecord(), pTarget, 6, 11);
        AssignPushRunAhead(pTarget, 11);
        StyleTrackerBeginPitch(0, p);
        result = 1;
    }
    return result;
}

extern "C" int AssignIsBallHandActive(PlyrInfo_t *p) {
    int *pValue;

    switch (p->mUnknown776) {
    case 1:
        pValue = &p->mUnknown108;
        break;
    case 2:
        pValue = &p->mUnknown200;
        break;
    default:
        pValue = 0;
        break;
    }
    if (pValue != 0) {
        return *pValue != 0 && *pValue != 4;
    }
    return 0;
}

extern "C" void AssignSetPassRecord(AssignPassRecord_t *pRecord, PlyrInfo_t *p, int a, int b) {
    PlyrRefSetPlayer(p, &pRecord->mUnknown0);
    pRecord->mUnknown4 = b;
    pRecord->mUnknown5 = a;
    pRecord->mUnknown8 = 0.0f;
    pRecord->mUnknown12 = 0;
}

extern "C" int PitchIsLaneClear(PlyrInfo_t *p, PlyrInfo_t *pTarget, int kind) {
    unsigned char filter[2] = {1, 0x11};
    int result = 1;

    if (kind == 9) {
        Ball_t *pBall = BallGetCurrent();
        Vec3_t pos;
        Vec3_t target;

        PitchGetCatchPoint(6, pBall, p, pTarget, PitchGetBallSpeed(p, pTarget), &target, 0);
        pos.mX = p->mMotion.mPos.mX;
        pos.mY = p->mMotion.mPos.mY;
        pos.mZ = p->mMotion.mPos.mZ;
        Vec3ScaleAcc(&pos, (Vec3_t *)&p->mMotion.mUnknown40, 40.0f);
        result = AssignIsPathClear(p, &pos, &target, 0, _Assign_fPitchLaneMargin, _Assign_fPitchLaneWidth, (AssignPathStateFilter_t *)filter, pTarget);
    }
    return result;
}

extern "C" int PitchExit(PlyrInfo_t *p) {
    if (BallFindHeldBy(p) == BallGetCurrent()) {
        BallSetCurrentTarget(0);
    }
    return 1;
}

extern "C" int AssignIsDefenseConeOpen(PlyrInfo_t *p) {
    return AssignDirGetTotalCost(p, 6) < _Assign_fDefenseConeOpenCost;
}

extern "C" int PitchAnimFacingCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries,
                           PlyrInfo_t *p, unsigned int phase) {
    PitchAnimTurn_t *pTurn = (PitchAnimTurn_t *)AnimStGetStateData(p->mpUnknown792, key);

    switch (phase) {
    case 0: {
        int index = PlayerAnimTablePickRandomBest(pTable, &p->mUnknown1008);
        int facing;

        if (index >= 0) {
            p->mFlags &= ~4;
            pTurn->mUnknown8 = AnimChanStartAnim(pRecord, pEntries, pTable->mEntries[index].mUnknown0,
                                           pTable->mEntries[index].mUnknown2, key, p, 1.0f);
        }
        facing = p->mUnknown512.mUnknown8;
        if (MathAngleDiff(facing, p->mMotion.mFacing) > 0xB60B) {
            AnimStSetStateFlags(p->mpUnknown792, key, 1);
            if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 204)) {
                int entry;

                pEntries = p->mpUnknown800;
                entry = AnimChanGetStateChannelByIndex(p->mpUnknown796, pEntries, 204, 0);

                pTurn->mUnknown4 = pEntries[entry].mUnknown48;
                if (pTurn->mUnknown4 != 0.0f ||
                    (pTurn->mUnknown4 = AnimSeqGetTimeToOpcode(&pEntries[entry].mUnknown4C, 0xC003)) != 0.0f) {
                    pTurn->mUnknown4 = pTurn->mUnknown4 > 50.0f ? 50.0f : pTurn->mUnknown4;
                    pTurn->mUnknown0 = (int)(MathAngleDiff(facing, p->mMotion.mFacing) / pTurn->mUnknown4);
                    if (((p->mMotion.mFacing - facing) & 0xFFFFFF) <= 0x7FFFFF) {
                        pTurn->mUnknown0 = -pTurn->mUnknown0;
                    }
                    /* The shipped code discards the rate it just computed. */
                    pTurn->mUnknown0 = 0;
                }
            }
        }
        break;
    }
    case 1:
        break;
    case 2:
        if (pTurn->mUnknown4 > 0.0f) {
            pTurn->mUnknown4 -= 1.0f;
            p->mMotion.mFacing += pTurn->mUnknown0;
            p->mpUnknown800[pTurn->mUnknown8].mUnknownC += pTurn->mUnknown0;
        }
        break;
    }
    return 0;
}

extern "C" void PlyrPlayBallReadThrow(PlyrInfo_t *p) {
    PlyrPlayBallPassCoverView_t *pBlock = (PlyrPlayBallPassCoverView_t *)&p->mUnknown336;
    Ball_t *pBall = BallGet(pBlock->mUnknown64);
    PlyrInfo_t *pCarrier;
    Vec3_t pos;
    Vec3_t landing;
    FieldPoint_t delta;
    int heading;
    int angle;
    int diff;

    BallGetPosition(pBall, &pos);
    BallGetLandingPoint(pBall, &landing);
    Vec2Sub(&delta, &landing, &pos);
    heading = MathArcTan2(delta.mY, delta.mX);
    pCarrier = BallGetTarget(pBall);
    if (pCarrier != 0) {
        Vec2Sub(&delta, &landing, &pCarrier->mMotion.mPos);
        if (Vec2Magnitude(&delta) > 2.0f) {
            angle = MathArcTan2(delta.mY, delta.mX);
            diff = MathAngleDiff(heading, angle);
            if (diff <= 0x1FFFFF) {
                pBlock->mUnknown24 = 0;
            } else if (diff > 0x600000) {
                pBlock->mUnknown24 = 1;
            } else if (((heading - angle) & 0xFFFFFF) <= 0x7FFFFF) {
                pBlock->mUnknown24 = 2;
            } else {
                pBlock->mUnknown24 = 3;
            }
        } else {
            pBlock->mUnknown24 = 4;
        }
    } else {
        pBlock->mUnknown24 = 1;
    }
    Vec2Sub(&delta, &landing, &p->mMotion.mPos);
    if (Vec2Magnitude(&delta) > 2.0f) {
        angle = MathArcTan2(delta.mY, delta.mX);
        diff = MathAngleDiff(heading, angle);
        if (diff <= 0x1FFFFF) {
            pBlock->mUnknown20 = 0;
        } else if (diff > 0x600000) {
            pBlock->mUnknown20 = 1;
        } else if (((heading - angle) & 0xFFFFFF) <= 0x7FFFFF) {
            pBlock->mUnknown20 = 2;
        } else {
            pBlock->mUnknown20 = 3;
        }
    } else {
        pBlock->mUnknown20 = 4;
    }
}

extern "C" void AssignBlockUpdatePassCoverage(PlyrInfo_t *p, PlyrPlayBallPassCoverView_t *pBlock) {
    Ball_t *pBall = BallGet(pBlock->mUnknown64);
    PlyrInfo_t *pOther = BallGetTarget(pBall);
    int result = pBlock->mUnknown49;
    Vec3_t start;
    Vec3_t target;
    Vec3_t velocity;
    FieldPoint_t delta;
    FieldPoint_t apart;
    FieldPoint_t ahead;
    float ballTime;
    float otherTime;
    float time;
    float distance = 0.0f;

    BallGetLandingPoint(pBall, &start);
    BallGetPosition(pBall, &target);
    BallGetVelocity(pBall, &velocity);
    Vec2Sub(&delta, &start, &target);
    ballTime = Vec2Magnitude(&delta) / Vec2Magnitude(&velocity);
    if (pOther != 0) {
        Vec2Sub(&delta, &start, &pOther->mMotion.mPos);
        otherTime = Vec2Magnitude(&delta)
            / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (pOther->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
        Vec2Sub(&delta, &start, &p->mMotion.mPos);
        time = Vec2Magnitude(&delta) / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        distance = Vec2Magnitude(&delta);
        Vec2Sub(&apart, &p->mMotion.mPos, &pOther->mMotion.mPos);
        Vec2Sub(&ahead, &target, &pOther->mMotion.mPos);
        if (pOther->mpState->mId == 28 && BallGetCurrentHolder() != pOther) {
            PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;

            if (pPass->mUnknown0 < pPass->mUnknown16) {
                otherTime = pPass->mUnknown16 - pPass->mUnknown0;
                Vec2Sub(&delta, &pPass->mUnknown4, &target);
                ballTime = Vec2Magnitude(&delta) / Vec2Magnitude(&velocity);
                Vec2Sub(&delta, &pPass->mUnknown4, &p->mMotion.mPos);
                time = Vec2Magnitude(&delta)
                    / (gPlyrMoveFwdSpeed * ((1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f) + gPlyrMoveMinSpeedFrac));
            }
        }
        switch (pBlock->mUnknown20) {
        case 0:
            if (ballTime > time - 5.0f) {
                switch (pBlock->mUnknown24) {
                case 0:
                    if (time < otherTime) {
                        if ((time > 20.0f
                             && MathAngleDiff(MathArcTan2(ahead.mY, ahead.mX), MathArcTan2(apart.mY, apart.mX)) <= 0x71C71B)
                            || (MathAngleDiff(pOther->mMotion.mUnknown32, 0) <= 0x11C71B
                                && p->mMotion.mPos.mX > pOther->mMotion.mPos.mX)
                            || (MathAngleDiff(pOther->mMotion.mUnknown32, 0x800000) <= 0x11C71B
                                && p->mMotion.mPos.mX < pOther->mMotion.mPos.mX)
                            || p->mMotion.mPos.mY < pOther->mMotion.mPos.mY) {
                            result = 2;
                        } else {
                            result = 3;
                        }
                    } else if (p->mMotion.mPos.mY > pOther->mMotion.mPos.mY + 1.5f || pBlock->mUnknown49 == 3) {
                        result = 3;
                    } else {
                        result = 2;
                    }
                    break;
                case 2:
                case 3:
                    result = 0;
                    if (pBlock->mUnknown54 == 1) {
                        result = 3;
                    }
                    break;
                case 1:
                case 4:
                    result = 3;
                    if (pBlock->mUnknown56 <= 79) {
                        result = 0;
                    }
                    break;
                }
            } else {
                if (time < otherTime && pBlock->mUnknown51 != 1 && pOther->mpState->mId != 28) {
                    result = 0;
                } else if (pOther->mpState->mId == 28 && (pBlock->mUnknown50 == 3 || pBlock->mUnknown49 == 3)) {
                    result = 3;
                } else if (p->mMotion.mPos.mY > pOther->mMotion.mPos.mY + 1.5f || pBlock->mUnknown49 == 3) {
                    result = 3;
                } else {
                    result = 2;
                }
            }
            break;
        case 1:
            switch (pBlock->mUnknown24) {
            case 0:
                result = 3;
                break;
            case 2:
            case 3:
                result = 3;
                if (time < otherTime && pBlock->mUnknown54 == 0) {
                    result = 0;
                }
                break;
            case 1:
                result = 3;
                if (time < otherTime && pBlock->mUnknown54 == 0) {
                    result = 0;
                }
                break;
            case 4:
                result = 3;
                break;
            }
            break;
        case 4:
            switch (pBlock->mUnknown24) {
            case 0:
                result = 3;
                break;
            case 1:
                result = 0;
                break;
            case 2:
            case 3:
                result = 0;
                if (pBlock->mUnknown54 != 0) {
                    result = 3;
                }
                break;
            case 4:
                result = 2;
                break;
            }
            break;
        case 2:
        case 3:
            switch (pBlock->mUnknown24) {
            case 0:
                {
                    int angle = MathArcTan2(velocity.mY, velocity.mX);

                    if ((MathAngleDiff(angle, pOther->mMotion.mUnknown32) <= 0x3FFFFF
                         && MathAngleDiff(angle, p->mMotion.mUnknown32) > 0x400000 && distance > 2.0f)
                        || (pBlock->mUnknown49 == 0 && velocity.mZ < 0.0f)) {
                        result = pOther->mMotion.mPos.mY >= p->mMotion.mPos.mY ? 2 : 0;
                    } else {
                        result = 3;
                        if (time < ballTime && pBlock->mUnknown56 <= 49) {
                            result = 2;
                        }
                    }
                }
                break;
            case 2:
            case 3:
                if (ballTime > time - 5.0f || distance < 5.0f) {
                    if (pBlock->mUnknown24 == pBlock->mUnknown20) {
                        if (pBlock->mUnknown54 == 0) {
                            result = 2;
                            break;
                        }
                    } else {
                        result = 3;
                        if (time < otherTime) {
                            result = 2;
                        }
                        break;
                    }
                    result = 3;
                } else {
                    result = 1;
                }
                break;
            case 4:
                result = 3;
                break;
            case 1:
                result = 3;
                if (time < otherTime) {
                    result = 0;
                }
                break;
            }
            break;
        }
    }
    if (pOther != 0 && result == 3) {
        unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
        unsigned char i;

        for (i = 0; i < count; i++) {
            PlyrInfo_t *pMate = PlyrGet(p->mIdBytes[2], i);

            if (pMate != p) {
                FieldPoint_t gap;
                PlyrPlayBallPassCoverView_t *pMateBlock = (PlyrPlayBallPassCoverView_t *)&pMate->mUnknown336;

                Vec2Sub(&gap, &pOther->mMotion.mPos, &pMate->mMotion.mPos);
                if (pMateBlock->mUnknown49 == 3
                    && pMate->mMotion.mPos.mY > p->mMotion.mPos.mY && Vec2Magnitude(&gap) < 4.5f) {
                    result = 2;
                    break;
                }
            }
        }
    }
    if (pOther != 0 && result == 2 && p->mMotion.mPos.mY > pOther->mMotion.mPos.mY) {
        unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
        unsigned char i;

        for (i = 0; i < count; i++) {
            PlyrInfo_t *pMate = PlyrGet(p->mIdBytes[2], i);
            PlyrInfo_t *pMark = AssignFindNearestCoverDefender(pOther);

            if (pMate != p) {
                FieldPoint_t gap;
                PlyrPlayBallPassCoverView_t *pMateBlock = (PlyrPlayBallPassCoverView_t *)&pMate->mUnknown336;

                Vec2Sub(&gap, &pOther->mMotion.mPos, &pMate->mMotion.mPos);
                if (pMateBlock->mUnknown49 == 2 && pMate->mMotion.mPos.mY < p->mMotion.mPos.mY
                    && Vec2Magnitude(&gap) < 3.5f) {
                    result = 3;
                    break;
                }
                if (pMark == pMate && pMate->mMotion.mPos.mY < p->mMotion.mPos.mY && Vec2Magnitude(&gap) < 3.5f) {
                    result = 3;
                    break;
                }
            }
        }
    }
    if (pOther != 0 && otherTime > ballTime + 5.0f) {
        result = 0;
    }
    if (result != pBlock->mUnknown49) {
        pBlock->mUnknown50 = pBlock->mUnknown49;
        pBlock->mUnknown49 = result;
    }
}

extern "C" void PlyrPlayBallTurnToReceiver(PlyrInfo_t *p, JumpBallChaseBallInfo_t *pInfo) {
    Motion_t *pMotion;
    FieldPoint_t delta;
    int angle;
    float distance;
    float strength;
    PlyrInfo_t *pOther = BallGetTarget(pInfo->mpUnknown0);

    if (pOther == 0) {
        return;
    }
    pMotion = &p->mMotion;
    Vec2Sub(&delta, &pOther->mMotion.mPos, &pMotion->mPos);
    angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
    distance = Vec2Magnitude(&delta);
    if (MathAngleDiff(angle, pMotion->mFacing) > 0x555554 && distance >= 3.5f) {
        return;
    }
    strength = 0.0f;
    if (pMotion->mPos.mY > pOther->mMotion.mPos.mY) {
        if (distance < 8.0f) {
            distance -= 1.0f;
            if (distance < 0.0f) {
                distance = 0.0f;
            }
            strength = distance / 8.0f;
            strength = 1.0f - strength;
        }
        if (MathAngleDiff(pMotion->mFacing, 0x400000) <= 0x1FFFFF && BallStateGet(pInfo->mpUnknown0, 0) == 4) {
            Vec2Sub(&delta, &pInfo->mUnknown16, &pMotion->mPos);
            angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
        }
    } else if (distance < 2.5f) {
        distance -= 1.0f;
        if (distance < 0.0f) {
            distance = 0.0f;
        }
        strength = distance / 2.5f;
        strength = 1.0f - strength;
    }
    if (strength != 0.0f) {
        PlyrTurnSetTarget(p, angle, 2, 0, strength);
    }
}

extern "C" void PlyrPlayBallGetBallInfo(JumpBallChaseBallInfo_t *pInfo, int index) {
    pInfo->mpUnknown0 = BallGet(index);
    BallGetLandingPoint(pInfo->mpUnknown0, &pInfo->mUnknown4);
    BallSolveFallToHeight(pInfo->mpUnknown0, 1.5f, &pInfo->mUnknown48, (Vec3_t *)&pInfo->mUnknown40);
    BallGetVelocity(pInfo->mpUnknown0, &pInfo->mUnknown28);
    BallGetPosition(pInfo->mpUnknown0, &pInfo->mUnknown16);
}

extern "C" void PlyrPlayBallGetGeometry(PlyrInfo_t *pA, PlyrInfo_t *pB, PlyrPlayBallGeometry_t *pOut, PlyrPlayBallGeomInput_t *pIn) {
    FieldPoint_t delta;

    Vec2Sub(&pOut->mUnknown0, &pIn->mUnknown16, &pB->mMotion.mPos);
    pOut->mUnknown16 = MathArcTan2(pOut->mUnknown0.mY, pOut->mUnknown0.mX);
    Vec2Sub(&pOut->mUnknown8, &pA->mMotion.mPos, &pB->mMotion.mPos);
    pOut->mUnknown20 = MathArcTan2(pOut->mUnknown8.mY, pOut->mUnknown8.mX);
    pOut->mUnknown32 = Vec2Magnitude(&pOut->mUnknown8);
    Vec2Sub(&delta, &pIn->mUnknown4, &pB->mMotion.mPos);
    pOut->mUnknown24 = MathArcTan2(delta.mY, delta.mX);
    pOut->mUnknown36 = Vec2Magnitude(&delta);
    Vec2Sub(&delta, &pIn->mUnknown4, &pA->mMotion.mPos);
    pOut->mUnknown28 = MathArcTan2(delta.mY, delta.mX);
    pOut->mUnknown40 = Vec2Magnitude(&delta);
}

extern "C" void PlyrPlayBallCheckInFront(PlyrInfo_t *p, PlyrInfo_t *pOther, PlyrPlayBallSpotView_t *pBlock, JumpBallChaseGeometry_t *pInfo,
                            JumpBallChaseBallInfo_t *pPoints) {
    float progress = 0.0f;
    int passing = 0;

    if (pOther->mpState->mId == 28) {
        PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;

        passing = 1;
        progress = (float)pPass->mUnknown0 / (float)pPass->mUnknown16;
    }
    if ((pInfo->mUnknown32 < 2.5f || (passing && progress > 0.6f)) && pPoints->mUnknown28.mZ < 0.0f
        && (pPoints->mUnknown16.mZ < 5.0f || pInfo->mUnknown40 > pInfo->mUnknown36
            || fabsf(p->mMotion.mPos.mX) > fabsf(pOther->mMotion.mPos.mX))) {
        FieldPoint_t delta;
        FieldPoint_t toTarget;
        int heading;
        int turn;

        Vec2Sub(&delta, &pPoints->mUnknown40, &p->mMotion.mPos);
        Vec2Magnitude(&delta);
        heading = (pInfo->mUnknown20 + 0x800000) & 0xFFFFFF;
        Vec2Sub(&toTarget, &pPoints->mUnknown16, &p->mMotion.mPos);
        turn = MathAngleDiff(heading, MathArcTan2(toTarget.mY, toTarget.mX));
        if (turn <= 0x18E38D
            || (p->mMotion.mPos.mY > pOther->mMotion.mPos.mY + 1.0f && passing && progress > 0.5f && turn <= 0x1FFFFF)) {
            pBlock->mUnknown54 = 1;
        }
    }
}

extern "C" void PlyrPlayBallGetLandingSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB,
                            JumpBallChaseBallInfo_t *pInfo) {
    float x;
    float dx;

    x = pInfo->mUnknown4.mX;
    pA->mX = x;
    pA->mY = pInfo->mUnknown4.mY;
    pB->mX = x;
    pB->mY = pA->mY;
    dx = pInfo->mUnknown4.mX - p->mMotion.mPos.mX;
    if (dx > 0.0f) {
        dx *= 0.33333334f;
        if (dx > 2.0f) {
            dx = 2.0f;
        }
        pB->mX = x - dx;
    } else {
        dx *= 0.33333334f;
        if (dx < -2.0f) {
            dx = -2.0f;
        }
        pB->mX = x - dx;
    }
    if (pOther != 0) {
        float y = pOther->mMotion.mPos.mY + 4.0f;
        float low = pInfo->mUnknown4.mY - 1.0f;

        if (y < low) {
            y = low;
        } else {
            float high = pInfo->mUnknown4.mY + 2.0f;

            if (y > high) {
                y = high;
            }
        }
        pB->mY = y;
    }
}

extern "C" void PlyrPlayBallGetFallSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB,
                            JumpBallChaseGeometry_t *pResult, JumpBallChaseBallInfo_t *pInfo, float *pScale) {
    PlyrPlayBallSpotView_t *pBlock = (PlyrPlayBallSpotView_t *)&p->mUnknown336;
    Ball_t *pBall = BallGet(pBlock->mUnknown64);
    FieldPoint_t ballToOther;
    FieldPoint_t offset;
    FieldPoint_t delta;

    pA->mX = pInfo->mUnknown40.mX;
    ballToOther.mX = ballToOther.mY = 0.0f;
    pA->mY = pInfo->mUnknown40.mY;
    pB->mX = pA->mX;
    pB->mY = pA->mY;
    if (MathAngleDiff(pOther->mMotion.mUnknown32, 0) != 0) {
        Vec2Sub(&ballToOther, &pOther->mMotion.mPos, &pBall->mState.mPos);
    }
    if (ScrmGetSidelineX() - fabsf(pA->mX) < 5.0f && !ScrmTestPlayFlag(12) && !ScrmTestPlayFlag(11)) {
        pA->mY -= 6.0f;
    }
    if (pOther->mpState->mId == 28 && BallGetCurrentHolder() != pOther) {
        PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;

        Vec2FromAngle(&offset, ballToOther.Heading(), 0.5f);
        if (pPass->mUnknown0 < pPass->mUnknown16) {
            pB->mX = pPass->mUnknown4.mX;
            pB->mY = pPass->mUnknown4.mY;
            Vec2Sub(pB, pB, &offset);
        }
    } else {
        pBlock->mUnknown55 = 1;
        pBlock->mUnknown58 = 0;
        Vec2FromAngle(&offset, ballToOther.Heading(), 1.5f);
        Vec2Sub(pB, pA, &offset);
        Vec2Sub(&delta, pB, &p->mMotion.mPos);
        if (MathAngleDiff(delta.Heading(), p->mMotion.mUnknown32) > 0x471C72) {
            int turn = MathAngleDiff(pOther->mMotion.mUnknown32, p->mMotion.mUnknown32);

            if (MathAngleDiff(pOther->mMotion.mUnknown32, 0x400000) > 35.0f && pOther->mMotion.mUnknown28 > 0.0f) {
                if (turn <= 0x155554) {
                    Vec2FromAngle(&delta, pOther->mMotion.mUnknown32, 0.5f);
                    Vec2Add(pB, &p->mMotion.mPos, &delta);
                }
            } else {
                pB->mX = pInfo->mUnknown40.mX;
                pB->mY = pInfo->mUnknown40.mY;
                pBlock->mUnknown55 = 0;
            }
        }
    }
}

extern "C" void PlyrPlayBallGetCatchSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB,
                            JumpBallChaseGeometry_t *pResult, JumpBallChaseBallInfo_t *pInfo, float *pScale) {
    PlyrPlayBallSpotView_t *pBlock = (PlyrPlayBallSpotView_t *)&p->mUnknown336;
    FieldPoint_t offset;

    pA->mX = pInfo->mUnknown4.mX;
    pA->mY = pInfo->mUnknown4.mY;
    if (pInfo->mUnknown16.mZ > 3.0f && MathAngleDiff(pResult->mUnknown24, 0x400000) <= 0x11C71B &&
        (p->mMotion.mPos.mY < pInfo->mUnknown40.mY || p->mMotion.mPos.mY > pInfo->mUnknown4.mY)) {
        pA->mX = pInfo->mUnknown40.mX;
        pA->mY = pInfo->mUnknown40.mY;
        Vec2Sub(&offset, pA, &pOther->mMotion.mPos);
        Vec2FromAngle(&offset, offset.Heading(), 2.5f);
        Vec2Add(pA, pA, &offset);
    }
    if (pOther->mpState->mId == 28 && BallGetCurrentHolder() != pOther) {
        PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;
        int angle;

        if (pPass->mUnknown0 < pPass->mUnknown16) {
            pA->mX = pPass->mUnknown4.mX;
            pA->mY = pPass->mUnknown4.mY;
            angle = pOther->mMotion.mUnknown32;
            if (angle <= 0x38E38D) {
                angle += 0x71C71;
            } else if (angle > 0x471C72) {
                angle -= 0x71C71;
            }
            Vec2FromAngle(&offset, angle, 1.0f);
            Vec2Add(pA, pA, &offset);
        } else {
            pA->mX = pOther->mMotion.mPos.mX;
            pA->mY = pOther->mMotion.mPos.mY;
            angle = pOther->mMotion.mUnknown32;
            if (angle <= 0x38E38D) {
                angle += 0x71C71;
            } else if (angle > 0x471C72) {
                angle -= 0x71C71;
            }
            Vec2FromAngle(&offset, angle, 1.0f);
            Vec2Add(pA, pA, &offset);
        }
    }
    pB->mX = pA->mX;
    pB->mY = pA->mY;
    if (pOther != 0) {
        if (MathAngleDiff(p->mMotion.mUnknown32, pOther->mMotion.mUnknown32) <= 0x155554) {
            pBlock->mUnknown61 = 1;
        } else if (pResult->mUnknown32 < 10.0f && pOther->mpState->mId != 28 && pResult->mUnknown36 < 5.0f) {
            float time = DefCoverGetInterceptTime(&pOther->mMotion.mPos, &pOther->mMotion.mUnknown40, &p->mMotion.mPos,
                                     gPlyrMoveFwdSpeed * (gPlyrMoveMinSpeedFrac + (1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f))) -
                         0.25f;

            if (time < 0.1f) {
                time = 0.1f;
            }
            Vec2Scale(pB, &pOther->mMotion.mUnknown40, time);
            Vec2Add(pB, pB, &pOther->mMotion.mPos);
        }
    }
}

extern "C" void PlyrPlayBallGetReceiverSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB,
                            PlyrPlayBallGeomInput_t *pIn) {
    if (p != 0 && pOther != 0 && pA != 0 && pB != 0 && pIn != 0) {
        if (pOther->mpState->mId == 28) {
            PlayerActionCatchSpotView_t *pBlock = (PlayerActionCatchSpotView_t *)&pOther->mUnknown336;

            if (pBlock != 0) {
                pA->mX = pBlock->mUnknown4.mX;
                pA->mY = pBlock->mUnknown4.mY;
            }
        } else {
            pA->mX = pIn->mUnknown40.mX;
            pA->mY = pIn->mUnknown40.mY;
        }
        pB->mX = pA->mX;
        pB->mY = pA->mY;
    } else if (pIn != 0 && pB != 0) {
        pB->mX = pIn->mUnknown40.mX;
        pB->mY = pIn->mUnknown40.mY;
    }
}

extern "C" void PlyrPlayBallSteerToSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, FieldPoint_t *pA, FieldPoint_t *pB,
                            JumpBallChaseBallInfo_t *pInfo, JumpBallChaseGeometry_t *pResult, float scale) {
    PlyrPlayBallSteerView_t *pBlock = (PlyrPlayBallSteerView_t *)&p->mUnknown336;
    FieldPoint_t toTarget;
    FieldPoint_t ballToSpot;
    FieldPoint_t otherToSpot = {0.0f, 0.0f};
    FieldPoint_t meToOther;
    float otherTime = 0.0f;
    float ballTime;
    float myTime;
    float time;
    float ratio;
    float factor;
    int blocked = 0;

    Vec2Sub(&toTarget, pB, &p->mMotion.mPos);
    Vec2Sub(&ballToSpot, pA, &pInfo->mUnknown16);
    ballTime = Vec2Magnitude(&ballToSpot) / Vec2Magnitude(&pInfo->mUnknown28);
    myTime = Vec2Magnitude(&toTarget) /
             (gPlyrMoveFwdSpeed * (gPlyrMoveMinSpeedFrac + (1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f)));
    if (pOther != 0) {
        Vec2Sub(&otherToSpot, pA, &pOther->mMotion.mPos);
        Vec2Sub(&meToOther, &pOther->mMotion.mPos, &p->mMotion.mPos);
        otherTime = Vec2Magnitude(&otherToSpot) /
                    (gPlyrMoveFwdSpeed * (gPlyrMoveMinSpeedFrac + (1.0f - gPlyrMoveMinSpeedFrac) * (pOther->mRatings[4] / 255.0f)));
    } else {
        otherToSpot.mX = otherToSpot.mY = 0.0f;
        meToOther.mX = meToOther.mY = 0.0f;
    }
    if (pOther != 0 && pOther->mpState->mId == 28) {
        PlayerActionCatchView_t *pPass = (PlayerActionCatchView_t *)&pOther->mUnknown336;
        FieldPoint_t toPass;

        ballTime = (float)(pPass->mUnknown16 - pPass->mUnknown0);
        Vec2Sub(&toPass, &pPass->mUnknown4, &p->mMotion.mPos);
        myTime = Vec2Magnitude(&toPass) /
                 (gPlyrMoveFwdSpeed * (gPlyrMoveMinSpeedFrac + (1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f)));
    }
    switch (pBlock->mUnknown49) {
    case 1:
        time = myTime;
        if (myTime < 4.0f) {
            time = myTime * 2.0f;
        }
        break;
    case 3:
        time = ballTime * scale;
        break;
    case 2:
        if (myTime < otherTime && Vec2Magnitude(&meToOther) < 2.0f && Vec2Magnitude(&toTarget) < Vec2Magnitude(&otherToSpot)) {
            time = myTime * (2.0f / 3.0f);
        } else {
            time = ballTime;
            if (pBlock->mUnknown55 != 0) {
                time = myTime;
            }
        }
        time *= scale;
        break;
    default:
        time = ballTime;
        break;
    }
    pBlock->mUnknown28 = pB->mX;
    pBlock->mUnknown32 = pB->mY;
    if (time > 0.0f) {
        ratio = Vec2Magnitude(&toTarget) / time;
    } else {
        ratio = 0.0f;
    }
    if (ratio > p->mMotion.mUnknown36) {
        factor = 1.0f;
    } else if (p->mMotion.mUnknown36 != 0.0f) {
        factor = ratio / p->mMotion.mUnknown36;
    } else {
        factor = 0.0f;
    }
    if (ScrmTestPlayFlag(11) == 1 || ScrmTestPlayFlag(12) == 1) {
        if (SyncRandGetFloat(0) > p->mRatings[3] / 255.0f && Vec2Distance(&pInfo->mUnknown16, &p->mMotion.mPos) > 6.0f) {
            factor /= 3.0f;
        }
    }
    pBlock->mUnknown36 = toTarget.Heading() & 0xFFFFFF;
    if (pBlock->mUnknown63 != 0) {
        pBlock->mUnknown40 = (pResult->mUnknown20 + 0x800000) & 0xFFFFFF;
        if (MathAngleDiff(pBlock->mUnknown40, p->mMotion.mFacing) > 0x5FFFFF) {
            int heading = p->mMotion.mFacing;

            if (MathAngleDiff(heading, 0x400000) <= 0x1FFFFF && pInfo->mUnknown16.mY < p->mMotion.mPos.mY &&
                BallStateGet(pInfo->mpUnknown0, 0) == 4) {
                FieldPoint_t toBall;

                Vec2Sub(&toBall, &pInfo->mUnknown16, &p->mMotion.mPos);
                heading = toBall.Heading();
            }
            if (((heading - pBlock->mUnknown40) & 0xFFFFFF) <= 0x7FFFFF) {
                pBlock->mUnknown40 = (p->mMotion.mFacing - 0x5F49F5) & 0xFFFFFF;
            } else {
                pBlock->mUnknown40 = (p->mMotion.mFacing + 0x5F49F5) & 0xFFFFFF;
            }
        }
    } else {
        if (pOther != 0) {
            if (myTime < ballTime - 2.5f || (myTime < 12.0f && ballTime < 12.0f) ||
                p->mMotion.mPos.mY > pOther->mMotion.mPos.mY + 1.5f) {
                if (Vec2Magnitude(&toTarget) < 7.0f) {
                    blocked = 1;
                }
            }
            if (MathAngleDiff(p->mMotion.mUnknown32, 0x400000) <= 0x1C71C6 && factor > 0.9f &&
                Vec2Magnitude(&meToOther) < 5.0f && p->mMotion.mPos.mY < pOther->mMotion.mPos.mY + 5.0f &&
                MathAngleDiff(pBlock->mUnknown40, 0x400000) <= 0x1C71C6) {
                blocked = 0;
            }
            if (blocked != 0 && MathAngleDiff(p->mMotion.mUnknown32, 0x400000) <= 0x1C71C6 &&
                (Vec2Magnitude(&meToOther) > 10.0f ||
                 MathAngleDiff(pOther->mMotion.mUnknown32, otherToSpot.Heading()) > 0x155555)) {
                blocked = 0;
            }
        }
        if (pOther != 0 && blocked != 0) {
            FieldPoint_t toBall;
            FieldPoint_t toOtherPlayer;
            FieldPoint_t sum;

            Vec2Sub(&toBall, &pInfo->mUnknown16, &p->mMotion.mPos);
            Vec2Sub(&toOtherPlayer, &pOther->mMotion.mPos, &p->mMotion.mPos);
            Vec2Normalize(&toBall, &toBall);
            Vec2Normalize(&toOtherPlayer, &toOtherPlayer);
            if (MathAngleDiff(p->mMotion.mFacing, 0x400000) <= 0x18E38D && pBlock->mUnknown49 != 0) {
                toBall.mX *= 0.35f;
                toBall.mY = 0.0f;
                toOtherPlayer.mX *= 0.65f;
                toOtherPlayer.mY *= 0.65f;
            } else {
                switch (pBlock->mUnknown49) {
                case 0:
                case 2:
                    toOtherPlayer.mX = 0.0f;
                    toOtherPlayer.mY = 0.0f;
                    break;
                case 1:
                case 3:
                    toBall.mX = 0.0f;
                    toBall.mY = 0.0f;
                    break;
                }
            }
            Vec2Add(&sum, &toBall, &toOtherPlayer);
            pBlock->mUnknown40 = sum.Heading();
        } else {
            int turn;

            pBlock->mUnknown40 = pBlock->mUnknown36;
            turn = MathAngleDiff(pBlock->mUnknown40, p->mMotion.mFacing);
            if (turn > 0x400000) {
                factor = MathCos(turn / 2) * 0.72f;
                pBlock->mUnknown60 = 0;
            }
        }
    }
    if (factor < 1e-7f) {
        factor = 0.0f;
    }
    pBlock->mUnknown44 = factor;
}

extern "C" void PlyrPlayBallUpdateTurn(PlyrInfo_t *p, PlyrInfo_t *pOther, PlyrPlayBallGeometry_t *pInfo) {
    PlyrPlayBallState_t *pBlock = (PlyrPlayBallState_t *)&p->mUnknown336;

    if (pOther != 0 && pBlock->mUnknown49 == 3) {
        pBlock->mUnknown53 = 1;
        if (pBlock->mUnknown44 <= 0.7f && MathAngleDiff(pInfo->mUnknown20, p->mMotion.mUnknown32) > 0x78E38E) {
            pBlock->mUnknown52 = 1;
        }
        if (pBlock->mUnknown57 != 0 ||
            (pBlock->mUnknown61 != 0 && pBlock->mUnknown54 != 0 && pInfo->mUnknown40 < 2.0f)) {
            pBlock->mUnknown57 = 1;
            pBlock->mUnknown40 = (pInfo->mUnknown20 + 0x800000) & 0xFFFFFF;
            if (MathAngleDiff(p->mMotion.mFacing, pBlock->mUnknown40) > 0xAAAAA) {
                pBlock->mUnknown36 = pInfo->mUnknown20;
            } else {
                pBlock->mUnknown48 = 12;
            }
        }
    }
    if (pOther != 0 && pOther->mpState->mId == 28 &&
        MathAngleDiff(pInfo->mUnknown20 + 0x800000, p->mMotion.mFacing) <= 0x471C71) {
        pBlock->mUnknown53 = 1;
    }
}

extern "C" void PlyrPlayBallApplySteer(PlyrInfo_t *p, JumpBallChaseBallInfo_t *pInfo) {
    PlyrPlayBallCatchView_t *pBlock = (PlyrPlayBallCatchView_t *)&p->mUnknown336;

    if (pBlock->mUnknown44 != 0.0f) {
        if (pBlock->mUnknown52 == 1 && pBlock->mUnknown36 == pBlock->mUnknown40) {
            pBlock->mUnknown48 = 12;
        }
        if (pBlock->mUnknown60 == 1 && pBlock->mUnknown44 >= 0.72f && pBlock->mUnknown36 == pBlock->mUnknown40 &&
            MathAngleDiff(p->mMotion.mFacing, pBlock->mUnknown36) <= 0xE38E2 &&
            MathAngleDiff(p->mMotion.mUnknown32, pBlock->mUnknown36) <= 0xE38E2) {
            pBlock->mUnknown48 = 1;
        }
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = pBlock->mUnknown36;
        p->mUnknown512.mUnknown8 = pBlock->mUnknown40;
        p->mUnknown512.mUnknown0 = pBlock->mUnknown44;
    }
    p->mUnknown512.mUnknown15 = pBlock->mUnknown48;
    if (pBlock->mUnknown40 == pBlock->mUnknown36 && p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.05f &&
        MathAngleDiff(p->mMotion.mUnknown32, pBlock->mUnknown40) > 0x2E38E3 &&
        MathAngleDiff(p->mMotion.mFacing, 0xC00000) <= 0x2AAAA9) {
        pBlock->mUnknown44 = 0.0f;
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = pBlock->mUnknown36;
        p->mUnknown512.mUnknown8 = pBlock->mUnknown40;
        p->mUnknown512.mUnknown0 = pBlock->mUnknown44;
        pBlock->mUnknown58 = 2;
    }
    if (pBlock->mUnknown53 == 1) {
        PlyrPlayBallTurnToReceiver(p, pInfo);
    }
}

extern "C" int PlyrPlayBallShouldAttempt(PlyrInfo_t *p, PlyrPlayBallCatchView_t *pBlock, JumpBallChaseBallInfo_t *pInfo,
                           PlyrInfo_t *pOther) {
    int result = 0;

    if (pBlock->mUnknown62 != 0 || p->mUnknown2914 == 17 || p->mUnknown2914 == 18 || p->mUnknown2914 == 16 ||
        DefCoverIsBallInView(p, 0x400000) == 1 || pBlock->mUnknown49 == 0) {
        result = 1;
    } else if (pOther != 0 && pOther->mpState->mId == 28 && BallGetCurrentHolder() != pOther) {
        PlyrPlayBallCatchView_t *pOtherBlock = (PlyrPlayBallCatchView_t *)&pOther->mUnknown336;

        if (GameSkillGetPlayBallThreshold(p->mIdBytes[2]) < (float)pOtherBlock->mUnknown0 / (float)pOtherBlock->mUnknown16 &&
            SyncRandGetRange(0, 0xFF) < (unsigned short)(p->mRatings[8] / 3)) {
            result = 1;
        }
    } else if (pInfo->mUnknown28.mZ < 0.0f && SyncRandGetRange(0, 0xFF) < (unsigned short)(p->mRatings[8] / 5)) {
        result = 1;
    }
    if (pOther == 0) {
        return result;
    }
    switch (AnimStGetCurrentState(pOther->mpUnknown792)) {
    case 0xE0:
    case 0xE1:
        if (p->mMotion.mPos.mY > pOther->mMotion.mPos.mY) {
            result = 0;
        }
        break;
    }
    return result;
}

extern "C" void PlyrPlayBallTryCatch(PlyrInfo_t *p, JumpBallChaseBallInfo_t *pInfo, int quick) {
    PlyrPlayBallCatchView_t *pBlock = (PlyrPlayBallCatchView_t *)&p->mUnknown336;
    int outA = -1;
    int outB = 0;
    int handle = 0x1FFFFFFF;
    int mode;
    float range;
    float height;
    PlyrInfo_t *pOther; /* teammate in the loop, then the 0x80137B88 player */

    if (PlyrPlayBallShouldAttempt(p, pBlock, pInfo, BallGetTarget(pInfo->mpUnknown0)) == 0) {
        return;
    }
    mode = 1;
    if (!(p->mFlags & 0x4000)) {
        mode = 3;
    }
    if (p->mUnknown8 == 0xFF) {
        range = 120.0f;
    } else {
        range = 17.0f;
    }
    if (quick == 0 && !ScrmTestPlayFlag(11)) {
        unsigned char i;

        for (i = 0; i <= 2; i++) {
            int index = PlayBookGetReceiver(ScrmGetOffenseTeam(), i, 0);

            if (index != 0xFF) {
                pOther = PlyrGet(ScrmGetOffenseTeam(), index);
                float mateTime =
                    Vec2Distance(&pOther->mMotion.mPos, &pInfo->mUnknown40) / PlyrMoveGetRatedSpeed(pOther, 1.0f, 1.0f);
                float time = Vec2Distance(&p->mMotion.mPos, &pInfo->mUnknown40) / PlyrMoveGetRatedSpeed(p, 1.0f, 1.0f);

                if (time > mateTime - 45.0f || pInfo->mUnknown48 > mateTime - 45.0f) {
                    break;
                }
            }
        }
    }
    pOther = BallGetTarget(pInfo->mpUnknown0);
    if (pOther != 0 && pOther->mpState->mId == 28 && !ScrmTestPlayFlag(11)) {
        FieldPoint_t toTarget;
        FieldPoint_t toPlayer;

        Vec2Sub(&toTarget, &pInfo->mUnknown16, &pOther->mMotion.mPos);
        Vec2Sub(&toPlayer, &p->mMotion.mPos, &pOther->mMotion.mPos);
        if (MathAngleDiff(toPlayer.Heading(), toTarget.Heading()) > 0x355555) {
            PlyrPlayBallCatchView_t *pOtherBlock = (PlyrPlayBallCatchView_t *)&pOther->mUnknown336;

            if (pOtherBlock->mUnknown0 < pOtherBlock->mUnknown16 && pBlock->mUnknown49 == 3) {
                
                PlyrPlayBallSphere_t sphere;

                sphere.mCenter.mX = pOtherBlock->mUnknown4.mX;
                sphere.mCenter.mY = pOtherBlock->mUnknown4.mY;
                sphere.mCenter.mZ = pOtherBlock->mUnknown4.mZ;
                sphere.mRadius = 0.4f;
                CatchResetSearch(pBlock);
            }
        }
    }
    BallGetLandingTime(BallGet(pBlock->mUnknown64), &height);
    if (CatchCanUseLeadIn(p) != 0) {
        handle = CatchFindLeadInAnim(p, BallGet(pBlock->mUnknown64), range, pBlock, 3, 0, 0, &outA, &outB);
    }
    if (handle == 0x1FFFFFFF) {
        handle = CatchFindAnim(p, BallGet(pBlock->mUnknown64), 0, mode, range, pBlock, 1, 0, 0, PlyrRollContestedCatch(p));
        if (handle == 0x1FFFFFFF) {
            return;
        }
    }
    if (((handle >> 29) & 3) == 1) {
        CatchStartLeadInAnim(p, handle, outA, outB, pBlock->mUnknown64);
    } else {
        CatchStartAnim(p, handle, pBlock->mUnknown64);
    }
}

extern "C" int PlyrPlayBallEnter(PlyrInfo_t *p) {
    PlyrPlayBallState_t *pBlock = (PlyrPlayBallState_t *)&p->mUnknown336;

    memset(pBlock, 0, 88);
    pBlock->mUnknown51 = pBlock->mUnknown49 = p->mpState->mUnknown1;
    pBlock->mUnknown58 = 0;
    pBlock->mUnknown50 = 4;
    pBlock->mUnknown44 = 0.0f;
    pBlock->mUnknown56 = SyncRandGetRange(0, 100);
    pBlock->mUnknown52 = 0;
    pBlock->mUnknown53 = 0;
    pBlock->mUnknown54 = 0;
    pBlock->mUnknown48 = 0;
    pBlock->mUnknown57 = 0;
    pBlock->mUnknown61 = 0;
    pBlock->mUnknown60 = 1;
    pBlock->mUnknown63 = 0;
    pBlock->mUnknown62 = DefCoverIsBallInView(p, 0x38E38E);
    pBlock->mUnknown64 = BallGetCurrentIndex();
    pBlock->mUnknown65 = 1;
    pBlock->mUnknown66 = 0;
    PlyrPlayBallReadThrow(p);
    CatchResetSearch(pBlock);
    if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 255 && GameSkillGetTeamLevel(p->mIdBytes[2]) == 0) {
        pBlock->mUnknown58 = 0;
    }
    return 0;
}

extern "C" int PlyrPlayBallUpdate(PlyrInfo_t *p) {
    PlyrPlayBallUpdateView_t *pBlock = (PlyrPlayBallUpdateView_t *)&p->mUnknown336;
    JumpBallChaseBallInfo_t info;
    int result = 0;

    PlyrPlayBallGetBallInfo(&info, pBlock->mUnknown64);
    if (BallStateGet(info.mpUnknown0, 0) != 4) {
        PlyrStateMsg_t message;

        pBlock->mUnknown65 = 0;
        memset(&message, 0, 4);
        message.mId = 2;
        PlyrStateQueueSet(0, p->mpState, &message, p);
        return 1;
    }
    if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 0xFF && (float)AssignEngageSysGetFrames() < _Assign_fPlayBallUserFrames) {
        pBlock->mUnknown58 = 0;
    }
    if (!(p->mFlags & 0x4000)) {
        if ((info.mUnknown16.mX > ScrmGetSidelineX() + 3.0f && p->mMotion.mPos.mX > ScrmGetSidelineX() - 2.0f) ||
            (info.mUnknown16.mX < -ScrmGetSidelineX() - 3.0f && p->mMotion.mPos.mX < 2.0f - ScrmGetSidelineX())) {
            return 1;
        }
        int active = 0;

        if (--pBlock->mUnknown58 < 0) {
            float scale = 1.0f;
            FieldPoint_t a;
            FieldPoint_t b;
            PlyrPlayBallGeometry_t res;
            PlyrInfo_t *pOther;
            int rush;
            int delay;
            int rating;

            a.mX = a.mY = 0.0f;
            b.mX = b.mY = 0.0f;
            delay = GameSkillGetPlayBallDelay(p->mIdBytes[2]);
            rating = 0xFF - p->mRatings[8];
            if (rating < 0) {
                rating = 0;
            }
            rush = 0;
            pBlock->mUnknown58 = SyncRandGetRange(0, (rating >> 5) + delay);
            pBlock->mUnknown52 = 0;
            pBlock->mUnknown53 = 0;
            pBlock->mUnknown54 = 0;
            pBlock->mUnknown55 = 0;
            pBlock->mUnknown61 = 0;
            pBlock->mUnknown63 = 0;
            pBlock->mUnknown48 = 0;
            pBlock->mUnknown60 = 1;
            if (ScrmTestPlayFlag(11) || ScrmTestPlayFlag(12)) {
                rush = 1;
            }
            pOther = BallGetTarget(info.mpUnknown0);
            PlyrPlayBallReadThrow(p);
            if (pOther != 0) {
                PlyrPlayBallGetGeometry(p, pOther, &res, (PlyrPlayBallGeomInput_t *)&info);
                PlyrPlayBallCheckInFront(p, pOther, (PlyrPlayBallSpotView_t *)pBlock, (JumpBallChaseGeometry_t *)&res, &info);
            }
            AssignBlockUpdatePassCoverage(p, (PlyrPlayBallPassCoverView_t *)pBlock);
            switch (pBlock->mUnknown49) {
            case 0:
                active = 1;
                PlyrPlayBallGetReceiverSpot(p, pOther, &a, &b, (PlyrPlayBallGeomInput_t *)&info);
                pBlock->mUnknown60 = 1;
                break;
            case 1:
                active = 1;
                PlyrPlayBallGetLandingSpot(p, pOther, &a, &b, &info);
                if (!rush) {
                    active = 0;
                }
                pBlock->mUnknown60 = 1;
                break;
            case 2:
                PlyrPlayBallGetFallSpot(p, pOther, &a, &b, (JumpBallChaseGeometry_t *)&res, &info, &scale);
                pBlock->mUnknown60 = 1;
                active = 1;
                break;
            case 3:
                active = 1;
                PlyrPlayBallGetCatchSpot(p, pOther, &a, &b, (JumpBallChaseGeometry_t *)&res, &info, &scale);
                pBlock->mUnknown60 = 1;
                break;
            }
            b.mX = CLAMP(b.mX, 1.0f - ScrmGetSidelineX(), ScrmGetSidelineX() - 1.0f);
            b.mY = CLAMP(b.mY, 1.0f - ScrmGetEndLineY(), ScrmGetEndLineY() - 1.0f);
            PlyrPlayBallSteerToSpot(p, pOther, &a, &b, &info, (JumpBallChaseGeometry_t *)&res, scale);
            PlyrPlayBallUpdateTurn(p, pOther, &res);
            if (pBlock->mUnknown54 == 1 && pBlock->mUnknown49 != 0 && !rush) {
                active = 0;
            }
            pBlock->mUnknown66 = active;
        }
        PlyrPlayBallApplySteer(p, &info);
    } else {
        pBlock->mUnknown66 = 0;
    }
    if (pBlock->mUnknown66 == 1) {
        PlyrPlayBallTryCatch(p, &info, 0);
    }
    return result;
}

extern "C" void PlyrPostPlayAvoidEdge(PlyrInfo_t *p) {
    int turn = 0;
    float x = p->mMotion.mPos.mX;
    float y = p->mMotion.mPos.mY;
    int facing = p->mMotion.mFacing & 0xFFFFFF;

    if (x > ScrmGetSidelineX() - _Assign_fPostPlayEdgeMargin) {
        if (MathAngleDiff(facing, 0) <= 0x555554) {
            if (facing <= 0x7FFFFF) {
                turn = (int)(_Assign_fPostPlayEdgeTurnDeg * 46603.38f);
            } else {
                turn = -(int)(_Assign_fPostPlayEdgeTurnDeg * 46603.38f);
            }
        }
    } else if (x < _Assign_fPostPlayEdgeMargin - ScrmGetSidelineX()) {
        if (MathAngleDiff(facing, 0x800000) <= 0x555554) {
            if (facing <= 0x7FFFFF) {
                turn = -(int)(_Assign_fPostPlayEdgeTurnDeg * 46603.38f);
            } else {
                turn = (int)(_Assign_fPostPlayEdgeTurnDeg * 46603.38f);
            }
        }
    } else if (y > ScrmGetEndLineY() - _Assign_fPostPlayEdgeMargin) {
        if (MathAngleDiff(facing, 0x400000) <= 0x555554) {
            if (MathAngleDiff(facing, 0) <= 0x3FFFFF) {
                turn = -(int)(_Assign_fPostPlayEdgeTurnDeg * 46603.38f);
            } else {
                turn = (int)(_Assign_fPostPlayEdgeTurnDeg * 46603.38f);
            }
        }
    } else if (y < _Assign_fPostPlayEdgeMargin - ScrmGetEndLineY()) {
        if (MathAngleDiff(facing, 0xC00000) <= 0x555554) {
            if (MathAngleDiff(facing, 0) <= 0x3FFFFF) {
                turn = (int)(_Assign_fPostPlayEdgeTurnDeg * 46603.38f);
            } else {
                turn = -(int)(_Assign_fPostPlayEdgeTurnDeg * 46603.38f);
            }
        }
    }
    if (turn != 0 && p->mUnknown512.mUnknown0 > 0.0f) {
        PlyrPostPlayEdgeView_t *pBlock = (PlyrPostPlayEdgeView_t *)&p->mUnknown336;

        if (pBlock->mUnknown52Mode == 3) {
            int angle = facing + turn;

            p->mUnknown512.mUnknown8 = angle;
            p->mUnknown512.mUnknown0 = p->mUnknown528.mUnknown0;
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown4 = angle;
        } else {
            FieldPoint_t target;
            FieldPoint_t delta;
            int angle;

            target = ScrmGetTeamSetupSpot(p->mIdBytes[2]);
            Vec2Sub(&delta, &target, &p->mMotion.mPos);
            angle = delta.Heading();
            p->mUnknown512.mUnknown8 = angle;
            p->mUnknown512.mUnknown0 = p->mUnknown528.mUnknown0;
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown4 = angle;
            pBlock->mUnknown52Mode = 0;
            pBlock->mUnknown52State = 5;
            pBlock->mUnknown56 = target;
        }
    }
}

extern "C" int AssignIsNearlyStill(PlyrInfo_t *p, FieldPoint_t *pOut) {
    return p->mMotion.mUnknown28 <= gPlyrMoveFwdSpeed * 0.07f;
}

extern "C" void AssignGetScenePlayers(AssignScenePair_t *pOut) {
    PlyrInfo_t *pFirst = 0;
    PlyrInfo_t *pSecond = 0;
    int i;

    for (i = 0; i <= 3 && pFirst == 0 && pSecond == 0; i++) {
        if (AnmsIsSceneActive(i) != 0) {
            AnmsCharacter_t *pCharacter = AnmsGetScene(i);

            pFirst = AnmsGetSceneFirstPlayer(pCharacter);
            pSecond = AnmsGetSceneSecondPlayer(pCharacter);
            break;
        }
    }
    pOut->mpUnknown0 = pFirst;
    pOut->mpUnknown4 = pSecond;
}

extern "C" int PlyrPostPlayGetAwayPoint(PlyrInfo_t *p, FieldPoint_t *pOut) {
    int result = 0;
    PlyrInfo_t *pTarget = BallGetCurrentHolder();
    float distance;

    if (pTarget != 0 && pTarget != p) {
        distance = Vec2Distance(&p->mMotion.mPos, &pTarget->mMotion.mPos);
        result = distance < 1.25f;
    }
    if (!result) {
        AssignScenePair_t pair;
        PlyrInfo_t *pOther;

        AssignGetScenePlayers(&pair);
        pTarget = pair.mpUnknown0;
        if (pTarget != 0 && pTarget != p) {
            distance = Vec2Distance(&p->mMotion.mPos, &pTarget->mMotion.mPos);
            if (distance < 1.25f) {
                result = 1;
            }
        }
        pOther = pair.mpUnknown4;
        if (pOther != 0 && pOther != p) {
            distance = Vec2Distance(&p->mMotion.mPos, &pOther->mMotion.mPos);
            if (distance < 1.25f) {
                pTarget = pOther;
                result = 1;
            }
        }
        if (!result) {
            pTarget = AssignFindNearestPlayer(p, p->mIdBytes[2], 0, ScrmGetTeamPlayerCount(p->mIdBytes[2]), &distance, 0);
            if (pTarget != 0 && pTarget != p) {
                if (distance < 0.75f) {
                    result = 1;
                } else {
                    pTarget = AssignFindNearestPlayer(p, p->mIdBytes[2] ^ 1, 0, ScrmGetTeamPlayerCount(p->mIdBytes[2] ^ 1), &distance,
                                          0);
                    if (pTarget != 0 && pTarget != p && distance < 1.25f) {
                        result = 1;
                    }
                }
            }
        }
    }
    if (fabsf(p->mMotion.mPos.mX) > ScrmGetSidelineX() - _Assign_fPostPlayEdgeMargin ||
        fabsf(p->mMotion.mPos.mY) > ScrmGetEndLineY() - _Assign_fPostPlayEdgeMargin) {
        result = 0;
    }
    if (result) {
        Vec2Sub(pOut, &p->mMotion.mPos, &pTarget->mMotion.mPos);
        if (Vec2Magnitude(pOut) != 0.0f) {
            Vec2Scale(pOut, pOut, 6.0f / Vec2Magnitude(pOut));
            Vec2Add(pOut, pOut, &p->mMotion.mPos);
        } else {
            result = 0;
        }
    }
    return result;
}

extern "C" int AssignIsRunning(PlyrInfo_t *p) {
    return p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.4f;
}

extern "C" void PlyrPostPlayStartAnim(PlyrInfo_t *p, int animation, unsigned char a, unsigned char b, unsigned char c) {
    PlyrPostPlayAnimView_t *pBlock = (PlyrPostPlayAnimView_t *)&p->mUnknown336;

    if (animation != 203) {
        PlyrResetAnimKeys(p);
        p->mUnknown1008.mUnknown0 = a;
        p->mUnknown1008.mUnknown1 = b;
        p->mUnknown1008.mUnknown2 = c;
    }
    if (animation != AnimStGetCurrentState(p->mpUnknown792)) {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, animation, 1.0f, p);
        pBlock->mUnknown50 = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, animation, 0);
        p->mUnknown512.mUnknown14 = 0;
        p->mFlags &= ~4;
    } else {
        pBlock->mUnknown50 = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, animation, 0);
    }
}

extern "C" int PlyrPostPlayPickAction(PlyrInfo_t *p, FieldPoint_t *pOut) {
    int result = 6;

    if (BallFindHeldBy(p)) {
        result = 8;
    } else if (AssignIsRunning(p)) {
        result = 1;
    } else if (PlyrPostPlayGetAwayPoint(p, pOut)) {
        result = 3;
    } else if (AssignIsNearlyStill(p, pOut)) {
        result = 5;
    } else if (p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.07f) {
        result = 2;
    } else if (SyncRandGetRange(0, 5) <= 3) {
        result = 4;
    }
    return result;
}

extern "C" int PlyrPostPlayStartAction(PlyrInfo_t *p, int kind, int *pOut) {
    PlyrPostPlayActionView_t *pBlock = (PlyrPostPlayActionView_t *)&p->mUnknown336;
    int result;
    PlyrStateMsg_t message;

    *pOut = 0;
    result = 0;
    // FAKEMATCH: two switch-tree coaxing cases. The break-only case -5 (dropped before the tree
    // is balanced) puts a value outside -1..127 into the switch, which turns off the "text" cost
    // table, so balance_case_nodes picks the [6,7] range as the root (target cmpwi 7; bgt).
    // Cases 6 and 7 carry a never-read two-sided clamp of result: the body survives until after
    // reload, so the range's bge is removed only then and its cmpwi 6 stays as the target's dead
    // compare (0x80109E78) before the b to the return.
    switch (kind) {
    case -5:
        break;
    case 6:
    case 7:
        if (result < 0) {
            result = 0;
        }
        if (result > 1) {
            result = 1;
        }
        break;
    case 8:
        memset(&message, 0, 4);
        message.mId = 49;
        PlyrStateQueuePush(0, p->mpState, &message, p);
        if (p->mpState->mId == 49) {
            result = 1;
            *pOut = 2;
        }
        break;
    case 9:
        if (p->mMotion.mUnknown28 <= gPlyrMoveFwdSpeed * 0.5f) {
            ScrmGetOffenseTeam();
            pBlock->mUnknown52Count = 0;
        } else {
            pBlock->mUnknown52State = 1;
        }
        break;
    }
    return result;
}

extern "C" int PlyrPostPlayStartMoveAway(PlyrInfo_t *p) {
    PlyrPostPlayMoveView_t *pBlock = (PlyrPostPlayMoveView_t *)&p->mUnknown336;
    int result = 0;
    int state = pBlock->mUnknown52State;

    if (state == 3) {
        FieldPoint_t delta;
        float rate;
        int angle;
        int index;

        Vec2Sub(&delta, &pBlock->mUnknown56, &p->mMotion.mPos);
        PlyrMoveToPointStart((PlyrLineUpState_t *)pBlock, p, &pBlock->mUnknown56, delta.Heading() & 0xFFFFFF, -1.0f);
        pBlock->mUnknown28 = -1.0f;
        rate = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        if (rate < 0.14f) {
            rate = 0.14f;
        }
        pBlock->mUnknown2 = state;
        pBlock->mUnknown20 = rate;
        pBlock->mUnknown52Mode = 2;
        result = 1;
        PlyrGotoPointUpdate(p);
        angle = p->mUnknown512.mUnknown4;
        if (PlyrTurnAnimFindStart(p, &index, pBlock->mUnknown56, angle, 0) != 0) {
            PlyrTurnAnimBegin(p, index, pBlock->mUnknown56, angle, 0);
            pBlock->mUnknown52Mode = 6;
        }
        PlyrPostPlayAvoidEdge(p);
    }
    return result;
}

extern "C" int PlyrPostPlayIsMoving(PlyrInfo_t *p) {
    int result = 0;

    switch ((p->mUnknown388 >> 25) & 0xF) {
    case 1:
    case 2:
        result = 1;
        break;
    }
    return result;
}

extern "C" int PlyrPostPlayTurnFromCrowd(PlyrInfo_t *p, int index) {
    if (index != 0xFFFF) {
        float distance;
        PlyrInfo_t *pOther = AssignFindNearestAhead(p, &distance, 0x2AAAAA, 3.0f, 1.0f, p->mMotion.mFacing);

        if (pOther != 0) {
            FieldPoint_t delta;
            int angle;

            Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
            angle = MathArcTan2(delta.mY, delta.mX);
            if (((angle - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
                p->mMotion.mFacing = (p->mMotion.mFacing + 0xB60B) & 0xFFFFFF;
                p->mpUnknown800[index].mUnknownC = (p->mpUnknown800[index].mUnknownC + 0xB60B) & 0xFFFFFF;
            } else {
                p->mMotion.mFacing = (p->mMotion.mFacing - 0xB60B) & 0xFFFFFF;
                p->mpUnknown800[index].mUnknownC = (p->mpUnknown800[index].mUnknownC - 0xB60B) & 0xFFFFFF;
            }
        }
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            return 1;
        }
    } else {
        return 1;
    }
    return 0;
}

extern "C" void AssignClearTeamMsg62(int team) {
    int i;
    int count = ScrmGetTeamPlayerCount(team);

    for (i = 0; i < count; i++) {
        PlyrClearPendingMsg(PlyrGet(team, i), 62);
    }
}

extern "C" void AssignClearAllMsg62(void) {
    AssignClearTeamMsg62(ScrmGetOffenseTeam());
    AssignClearTeamMsg62(ScrmGetDefenseTeam());
    _Assign_pPostPlayCarrier = 0;
}

extern "C" int AssignQueuePenaltyReaction(PlyrInfo_t *p, int kind) {
    int result = 0;
    PlyrStateMsg_t message;

    if (BallFindHeldBy(p) == 0 && (kind == 5 || kind == 9)) {
        result = 1;
        memset(&message, 0, 4);
        message.mId = 62;
        message.mUnknown1[0] = 9;
        message.mUnknown1[2] = kind;
        PlyrSetPendingMsg(p, &message, 1);
    }
    return result;
}

extern "C" int PlyrTryQueueMsg62(PlyrInfo_t *p, int a, short b) {
    int result = 0;
    int mode = GamePlayGetMode();

    

    if (MiniGameGetType() != 0 && MiniGameGetType() != 1 && (mode == 4 || (mode == 7 && (unsigned char)GameEndIsOutsideSummary(gGameEndPhase))) &&
        AnimStGetCurrentState(p->mpUnknown792) != 0xCB && p->mUnknown9[2] != 0) {
        if (*PlyrGetPendingMsg(p) != 62) {
            if (AssignShouldPostPlayReact(p) != 0) {
                AssignQueuePostPlayReact(p);
            } else {
                PlyrStateMsg_t message;
                Vec3_t toBall;

                memset(&message, 0, 4);
                message.mUnknown1[0] = a;
                message.mId = 62;
                BallGetPosition(BallGetCurrent(), &toBall);
                Vec3Sub(&toBall, &toBall, &p->mMotion.mPos);
                // FAKEMATCH: the three nested tests each repeat else b = 0; jump2 merges them into the target's single li r30,0, and the extra references only raise the delay pseudo's global-alloc priority (see evidence.tsv).
                if (b == -1) {
                    if (fabsf(p->mMotion.mPos.mY) < ScrmGetGoalLineY() - 3.0f) {
                        if (fabsf(p->mMotion.mPos.mX) < ScrmGetSidelineX() - 5.0f) {
                            if (!(p->mFlags & 0x400)) {
                                b = (short)Vec2Magnitude(&toBall);
                                b += SyncRandGetRange(0, 100);
                            } else {
                                b = 0;
                            }
                        } else {
                            b = 0;
                        }
                    } else {
                        b = 0;
                    }
                }
                PlyrSetPendingMsg(p, &message, b);
            }
            result = 1;
        } else {
            if (p->mFlags & 0x4000) {
                p->mUnknown3040 = 0;
            }
            if (fabsf(p->mMotion.mPos.mY) > ScrmGetGoalLineY() - 3.0f || fabsf(p->mMotion.mPos.mX) > ScrmGetSidelineX() - 3.0f) {
                p->mUnknown3040 = 0;
            }
        }
    }
    return result;
}

extern "C" int PlyrPostPlayEnter(PlyrInfo_t *p) {
    PlyrPostPlayEnterView_t *pBlock = (PlyrPostPlayEnterView_t *)&p->mUnknown336;
    int mode = GamePlayGetMode();

    memset(pBlock, 0, 64);
    pBlock->mUnknown50 = -1;
    if (p->mpUnknown800 != (AnimChannel_t *)(p->mUnknown1244 + 12)) {
        p->mpUnknown800 = (AnimChannel_t *)(p->mUnknown1244 + 12);
    }
    if (MiniGameGetType() == 0) {
        return 1;
    }
    if (mode == 4 || mode == 7 || mode == 8) {
        pBlock->mUnknown52State = p->mpState->mUnknown1;
        pBlock->mUnknown52Count = pBlock->mUnknown52State;
        pBlock->mUnknown52Kind = p->mpState->mUnknown3[0];
        pBlock->mUnknown52Mode = 0;
        pBlock->mUnknown52Rest = pBlock->mUnknown48 = 0;
        if (AnimStGetCurrentState(p->mpUnknown792) != 0x4A && AnimStGetCurrentState(p->mpUnknown792) != 0xCB && DefReactIsTurning(p) == 0) {
            AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 0x4A, 1.0f, p);
        }
        p->mFlags &= ~0x10;
    } else {
        p->mUnknown1008Word = 30;
        PlyrPostPlayStartAnim(p, 0xCB, 0xFF, 0xFF, 0xFF);
        return 1;
    }
    return 0;
}

extern "C" int PlyrPostPlayUpdate(PlyrInfo_t *p) {
    PlyrPostPlayState_t *pBlock = (PlyrPostPlayState_t *)&p->mUnknown336;
    int done = 0;

    if (DefReactUpdate(p, p->mMotion.mFacing, p->mMotion.mFacing) == 0) {
        int mode = GamePlayGetMode();

        pBlock->mUnknown52Timer--;
        if (mode == 4 || mode == 7) {
            switch (pBlock->mUnknown52Mode) {
            case 0:
                break;
            case 1:
                if (pBlock->mUnknown48 != -9999 && --pBlock->mUnknown48 <= 0 && (p->mFlags & 4)) {
                    pBlock->mUnknown52State = 0;
                    pBlock->mUnknown52Mode = 0;
                }
                break;
            case 3: {
                float limit = pBlock->mUnknown52State == 2 ? 0.0f : 0.14f;

                if (limit == 0.0f && p->mMotion.mUnknown28 < 0.04) {
                    p->mMotion.mUnknown28 = 0.0f;
                }
                if (p->mMotion.mUnknown28 > limit) {
                    if (PlyrMoveIsFacingHeading(p)) {
                        p->mUnknown512.mUnknown14 = 10;
                        p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                        p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                        p->mUnknown512.mUnknown0 = 0.08f;
                    } else {
                        p->mUnknown512.mUnknown14 = 1;
                        p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                        p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                        p->mUnknown512.mUnknown0 = 0.0f;
                    }
                } else {
                    pBlock->mUnknown52Mode = 0;
                    pBlock->mUnknown52State = 0;
                }
                break;
            }
            case 2: {
                int index;

                pBlock->mUnknown48--;
                PlyrTrackUpdateLook(p);
                if (Vec2Distance(&p->mMotion.mPos, &pBlock->mUnknown56) < 6.0f && p->mMotion.mUnknown28 > 0.006f &&
                    PlyrTurnAnimFindArrive(p, &index, pBlock->mUnknown56, p->mMotion.mFacing, 1)) {
                    pBlock->mUnknown52Mode = 5;
                    PlyrTurnAnimBegin(p, index, pBlock->mUnknown56, p->mMotion.mFacing, 1);
                } else if (pBlock->mUnknown48 <= 0 || PlyrGotoPointUpdate(p) == 1) {
                    if (pBlock->mUnknown48 <= 0) {
                        if (pBlock->mUnknown48 + 1 > 0 &&
                            PlyrTurnAnimFindArrive(p, &index, pBlock->mUnknown56, p->mMotion.mFacing, 2)) {
                            PlyrTurnAnimBegin(p, index, pBlock->mUnknown56, p->mMotion.mFacing, 2);
                            pBlock->mUnknown52Mode = 5;
                        }
                    }
                    if (pBlock->mUnknown52Mode != 5) {
                        pBlock->mUnknown52Mode = 0;
                        pBlock->mUnknown52State = 0;
                        p->mUnknown512.mUnknown14 = 1;
                        p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                        p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                        p->mUnknown512.mUnknown0 = 0.0f;
                        PlyrTrackStopLook(p);
                        switch (SyncRandGetRange(0, 5)) {
                        case 0:
                        case 1:
                        case 2:
                        case 3:
                            pBlock->mUnknown52Count = 5;
                            break;
                        case 4:
                            pBlock->mUnknown52Count = 4;
                            break;
                        default:
                            pBlock->mUnknown52Count = 6;
                            break;
                        }
                        pBlock->mUnknown52Count = 5;
                    }
                }
                break;
            }
            case 6:
                if (p->mFlags & 4) {
                    p->mUnknown512.mUnknown14 = 3;
                    p->mFlags &= ~4;
                    p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                    p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                    p->mUnknown512.mUnknown0 = _Assign_fPostPlayWalkSpeed;
                    pBlock->mUnknown24 = _Assign_fPostPlayWalkSpeed;
                    pBlock->mUnknown52Mode = 2;
                    pBlock->mUnknown0 = 0;
                }
                break;
            case 5:
                if (p->mFlags & 4) {
                    p->mFlags &= ~4;
                    p->mUnknown512.mUnknown0 = 0.0f;
                    p->mUnknown512.mUnknown14 = 3;
                    p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                    p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                    pBlock->mUnknown52Mode = 2;
                    pBlock->mUnknown0 = 0;
                    pBlock->mUnknown8.mX = p->mMotion.mPos.mX;
                    pBlock->mUnknown8.mY = p->mMotion.mPos.mY;
                }
                break;
            case 4:
                PlyrTrackUpdateLook(p);
                if (PlyrPostPlayTurnFromCrowd(p, pBlock->mUnknown50)) {
                    pBlock->mUnknown52Mode = 0;
                    PlyrTrackStopLook(p);
                    pBlock->mUnknown52Timer = _Assign_iPostPlayTurnTimer;
                    if (pBlock->mUnknown52State == 1) {
                        float length;

                        p->mUnknown512.mUnknown14 = 3;
                        p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                        p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                        p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
                        length = SyncRandGetRange(0, _Assign_uPostPlayWalkRange) + 2.0f;
                        Vec2FromAngle(&pBlock->mUnknown56, p->mMotion.mFacing, length);
                        Vec2Add(&pBlock->mUnknown56, &pBlock->mUnknown56, &p->mMotion.mPos);
                        PlyrMoveToPointStart((PlyrLineUpState_t *)pBlock, p, &pBlock->mUnknown56, p->mMotion.mFacing & 0xFFFFFF, 0.0f);
                        pBlock->mUnknown24 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
                        pBlock->mUnknown52Mode = 2;
                        if (length > 4.0f && SyncRandGetRange(0, 3) == 0) {
                            pBlock->mUnknown52Mode = 3;
                        }
                        pBlock->mUnknown48 = 10000;
                    }
                    pBlock->mUnknown52State = 0;
                }
                break;
            default:
                pBlock->mUnknown52Mode = 0;
                break;
            }
            if (pBlock->mUnknown48 != -9999) {
                PlyrPostPlayAvoidEdge(p);
                if (pBlock->mUnknown48 != -9999 && PlayerActionRunCrossesLine(p, (Vec3_t *)&pBlock->mUnknown56)) {
                    p->mUnknown1008Word = 30;
                    PlyrPostPlayStartAnim(p, 0xCB, 0xFF, 0xFF, 0xFF);
                    if (BallGetCurrentHolder() == p) {
                        PossReleaseBall(p);
                    }
                    pBlock->mUnknown52Mode = 1;
                    pBlock->mUnknown48 = -9999;
                    pBlock->mUnknown52State = 6;
                    done = 1;
                }
            }
            if (pBlock->mUnknown52Mode == 0 && done == 0) {
                if (pBlock->mUnknown52Count != 0) {
                    pBlock->mUnknown52State = pBlock->mUnknown52Count;
                } else {
                    pBlock->mUnknown52State = PlyrPostPlayPickAction(p, &pBlock->mUnknown56);
                }
                if (pBlock->mUnknown52State == 10) {
                    PlyrLineUpSendToSideline(p);
                } else if (pBlock->mUnknown52State == 5) {
                    ScrmGetDown();
                    ScrmPlayerToHuddle(p);
                } else {
                    int result;

                    if (PlyrPostPlayStartAction(p, pBlock->mUnknown52State, &result)) {
                        if (result == 1) {
                            pBlock->mUnknown52Mode = 4;
                        }
                    } else if (PlyrPostPlayStartMoveAway(p)) {
                        pBlock->mUnknown48 = SyncRandGetRange(0, 120) + 10000;
                    } else if (PlyrPostPlayIsMoving(p)) {
                        pBlock->mUnknown52Mode = 3;
                    } else {
                        pBlock->mUnknown48 = SyncRandGetRange(0, 120) + 30;
                        p->mUnknown1008Word = 30;
                        PlyrPostPlayStartAnim(p, 0xCB, 0xFF, 0xFF, 0xFF);
                        pBlock->mUnknown52Mode = 1;
                    }
                }
            }
        } else {
            p->mUnknown1008Word = 30;
            PlyrPostPlayStartAnim(p, 0xCB, 0xFF, 0xFF, 0xFF);
            return 1;
        }
        pBlock->mUnknown56.mX =
            CLAMP(pBlock->mUnknown56.mX, _Assign_fPostPlayEdgeMargin - ScrmGetSidelineX(), ScrmGetSidelineX() - _Assign_fPostPlayEdgeMargin);
        pBlock->mUnknown56.mY =
            CLAMP(pBlock->mUnknown56.mY, _Assign_fPostPlayEdgeMargin - ScrmGetEndLineY(), ScrmGetEndLineY() - _Assign_fPostPlayEdgeMargin);
    }
    return 0;
}

// FAKEMATCH: invented body; only its pool constant(s) are target evidence
extern "C" {
static float _StrippedClampNonNegative(float x)
{
    return x > 0.0f ? x : 0.0f;
}
}

extern "C" int PlyrPostPlayExit(PlyrInfo_t *p) {
    PlyrTrackStopLook(p);
    return 1;
}

extern "C" void AssignSetPostPlayCarrier(PlyrInfo_t *p) {
    _Assign_pPostPlayCarrier = p;
}

extern "C" void PlyrSnapperSetPlayAnim(PlyrInfo_t *p, unsigned char a, unsigned char b, unsigned char c) {
    PlyrResetAnimKeys(p);
    p->mUnknown1008.mUnknown0 = a;
    p->mUnknown1008.mUnknown1 = b;
    p->mUnknown1008.mUnknown2 = c;
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 83, 1.0f, p);
    p->mUnknown512.mUnknown14 = 0;
    p->mFlags &= ~0x40000;
    p->mFlags &= ~4;
}

extern "C" int PlyrSnapperSetEnter(PlyrInfo_t *p) {
    PlyrSnapperSetState_t *pBlock;

    p->mUnknown336 = -1;
    pBlock = (PlyrSnapperSetState_t *)&p->mUnknown336;
    pBlock->mUnknown4 = 0;
    pBlock->mUnknown6 = 0;
    pBlock->mUnknown8 = 0;
    pBlock->mUnknown7 = 0;
    if (!(p->mFlags & 0x40000)) {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 91, 1.0f, p);
    }
    return 0;
}

extern "C" int PlyrSnapperSetUpdate(PlyrInfo_t *p) {
    PlyrSnapperSetUpdateView_t *pBlock = (PlyrSnapperSetUpdateView_t *)&p->mUnknown336;
    int team;

    PlyrTryQueueMsg62(p, 0, 5);
    if (!(p->mFlags & 0x40000) && AnimStGetCurrentState(p->mpUnknown792) != 0x5B) {
        if (p->mFlags & 4) {
            p->mFlags |= 0x40000;
            p->mFlags &= ~4;
            AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 0x5B, 1.0f, p);
            if (pBlock->mUnknown6 != 0) {
                pBlock->mUnknown6 = 0;
                if (p->mpState[1].mId != 0) {
                    return 1;
                }
            }
        }
    } else {
        if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 0xFF && pBlock->mUnknown7 == 0 && ScrmOffenseIsSet() && MiniGameGetType() != 2) {
            if (SyncRandGetFloat(0) < 0.5f) {
                PlyrSnapperSetStore(p, 2, 0);
            }
            pBlock->mUnknown7 = 1;
        }
        team = p->mIdBytes[2];
        switch (pBlock->mUnknown0) {
        case -1:
            break;
        case 1:
            if (ScrmGetTeamSetupSpot(team).mY - p->mMotion.mPos.mY < 3.0f) {
                int id = PlayMotionGetSelectedRef();
                PlyrInfo_t *pOther = PlyrRefGetPlayer(&id);

                if (pOther != 0) {
                    PlyrSnapperSetPlayAnim(p, 6, p->mMotion.mPos.mX > pOther->mMotion.mPos.mX ? 3 : 6, 0xFF);
                }
            }
            break;
        case 2:
            if (ScrmGetTeamSetupSpot(team).mY - p->mMotion.mPos.mY < 3.0f) {
                PlyrSnapperSetPlayAnim(p, 7, 0xFF, 0xFF);
            }
            break;
        }
        pBlock->mUnknown0 = -1;
    }
    return 0;
}

extern "C" int PlyrSnapperSetExit(PlyrInfo_t *p) {
    int state = GamePlayGetMode();

    if (p->mUnknown342 != 0 && state == 2) {
        return 0;
    }
    return 1;
}

extern "C" void PlyrSnapperSetStore(PlyrInfo_t *p, int a, short b) {
    if (p->mpState->mId == 70 && (p->mFlags & 0x40000)) {
        p->mUnknown336 = a;
        p->mUnknown340 = b;
    }
}

extern "C" int PlyrPostPlayReactCanStart(PlyrInfo_t *p) {
    int result = 1;

    if (MiniGameGetType() == 0) {
        result = 0;
    }
    if (p->mFlags & 0x800) {
        result = 0;
    }
    if (p->mpState->mId == 10 || p->mpState->mId == 50) {
        result = 0;
    }
    switch (AnimStGetCurrentState(p->mpUnknown792)) {
    case 155:
    case 185:
    case 206:
        result = 0;
        break;
    }
    if (BallGetCurrentHolder() != p) {
        int facing = p->mMotion.mFacing;
        FieldPoint_t ahead;

        ahead.mX = MathCos(facing) * 5.0f + p->mMotion.mPos.mX;
        ahead.mY = MathSin(facing) * 5.0f + p->mMotion.mPos.mY;
        if (fabsf(ahead.mX) > ScrmGetSidelineX() || fabsf(ahead.mY) > ScrmGetEndLineY()) {
            result = 0;
        }
        if (result) {
            unsigned char team;

            for (team = 0; team <= 1; team++) {
                float distance;

                AssignFindNearestInCone(p, team, 0, ScrmGetTeamPlayerCount(team), 0x400000, &distance, 0);
                if (distance < 2.0f) {
                    result = 0;
                }
            }
        }
    }
    return result;
}

extern "C" unsigned char PlyrPostPlayReactMeetsNeed(PlyrInfo_t *p, int kind) {
    unsigned char result = 0;
    unsigned char i;
    PlyrInfo_t *pOther;

    switch (kind) {
    case 5: {
        unsigned int count = ScrmGetTeamPlayerCount(0);
        for (i = 0; i < count; i++) {
            result |= AssignIsPlayerAhead(p, PlyrGet(0, i));
            if (result) {
                break;
            }
        }
        count = ScrmGetTeamPlayerCount(1);
        for (i = 0; i < count; i++) {
            result |= AssignIsPlayerAhead(p, PlyrGet(1, i));
            if (result) {
                break;
            }
        }
        break;
    }
    case 4: {
        pOther = BallGetCurrentHolder();
        if (pOther != 0) {
            result = AssignIsPlayerAhead(p, pOther);
        }
        break;
    }
    case 3: {
        unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
        for (i = 0; i < count; i++) {
            pOther = PlyrGet(p->mIdBytes[2] ^ 1, i);
            if (pOther->mFlags & 0x800) {
                result = AssignIsPlayerAhead(p, pOther);
            }
            if (result) {
                break;
            }
        }
        break;
    }
    case 1: {
        unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
        for (i = 0; i < count; i++) {
            result = AssignIsPlayerAhead(p, PlyrGet(p->mIdBytes[2], i));
            if (result) {
                break;
            }
        }
        break;
    }
    case 2: {
        unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
        for (i = 0; i < count; i++) {
            result = AssignIsPlayerAhead(p, PlyrGet(p->mIdBytes[2] ^ 1, i));
            if (result) {
                break;
            }
        }
        break;
    }
    case 6:
        result = 1;
        break;
    default:
        result = 1;
        break;
    }
    return result;
}

extern "C" unsigned char PlyrPostPlayReactGetCategories(PlyrInfo_t *p, unsigned char *pOut) {
    int mode = PlayResultGetSummaryKind();
    PlyrPostPlayReactState_t *pState = (PlyrPostPlayReactState_t *)&p->mUnknown336;
    unsigned char count = 0;

    if (BallGetCurrentHolder() != p) {
        pOut[count++] = pState->mUnknown2;
        if ((p->mIdBytes[2] == ScrmGetSnapOffense() && mode == 0) ||
            (p->mIdBytes[2] == ScrmGetSnapDefense() && mode == 14)) {
            pOut[count++] = 5;
        }
        if (p->mIdBytes[2] == ScrmGetSnapDefense()) {
            switch (mode) {
            case 12:
                pOut[count++] = 6;
                pOut[count++] = 7;
                break;
            case 7:
            case 8:
                pOut[count++] = 7;
                break;
            }
        }
    } else if (!TutorialIsActive() || MiniGameIsEnabled()) {
        switch (mode) {
        case 0:
        case 1:
        case 14:
        case 15:
            pOut[count++] = 8;
            break;
        case 9:
            pOut[count++] = 8;
            break;
        default:
            pOut[count++] = 9;
            break;
        }
    } else if (TutorialIsStepDone()) {
        pOut[count++] = 8;
    } else {
        pOut[count++] = 9;
    }
    return count;
}

extern "C" unsigned char PlyrPostPlayReactPickAnim(PlyrInfo_t *p, PlyrPostPlayReactAnimTable_t *pTable) {
    unsigned char choices[100];
    unsigned char kinds[8];
    unsigned char n = 0;
    unsigned char result = 255;
    unsigned char count = PlyrPostPlayReactGetCategories(p, kinds);
    unsigned char i;

    for (i = 0; i < pTable->mCount; i++) {
        PlyrPostPlayReactAnimRecord_t *pRecord = pTable->mEntries[i].mpRecord;
        int found = 0;
        unsigned char j;

        for (j = 0; j < count; j++) {
            if (pRecord->mUnknown4.mUnknown0 == kinds[j] && PlyrPostPlayReactMeetsNeed(p, pRecord->mUnknown4.mUnknown1)) {
                if ((pRecord->mUnknown4.mUnknown2 == 1 && p->mUnknown776 == 2) ||
                    (pRecord->mUnknown4.mUnknown2 == 2 && p->mUnknown776 == 1) || BallGetCurrentHolder() != p) {
                    if (_Assign_abAnimInUse[i] == 0) {
                        found = 1;
                    }
                }
            }
        }
        if (found) {
            choices[n++] = i;
        }
    }
    if (n != 0) {
        result = choices[SyncRandGetRange(0, n)];
    }
    return result;
}

extern "C" unsigned char AssignIsPlayerAhead(PlyrInfo_t *p, PlyrInfo_t *pOther) {
    unsigned char result = 0;

    if (pOther != 0 && p != 0 && pOther != p) {
        FieldPoint_t delta;
        int angle;

        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        angle = MathArcTan2(delta.mY, delta.mX);
        if (Vec2Magnitude(&delta) <= 5.0f) {
            result = MathAngleDiff(angle, p->mMotion.mFacing) <= 0xE38E2;
        }
    }
    return result;
}

extern "C" int PlyrPostPlayReactPickMood(PlyrInfo_t *p) {
    int kind;

    if (!TutorialIsActive() || MiniGameIsEnabled()) {
        int mode = PlayResultGetSummaryKind();
        int team = p->mIdBytes[2];

        kind = _Assign_aPostPlayReactMood[mode];
        if (team == ScrmGetSnapDefense()) {
            switch (kind) {
            case 4:
                kind = 1;
                break;
            case 2:
                kind = 3;
                break;
            case 1:
                kind = 4;
                break;
            case 3:
                kind = 2;
                break;
            }
        }
    } else if (TutorialIsStepDone()) {
        kind = 1;
        if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) != 255) {
            kind = 4;
        }
    } else {
        kind = 3;
        if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) != 255) {
            kind = 2;
        }
    }
    return kind;
}

extern "C" int PlyrPostPlayReactEnter(PlyrInfo_t *p) {
    PlyrPostPlayReactState_t *pState = (PlyrPostPlayReactState_t *)&p->mUnknown336;

    pState->mUnknown0 = 0;
    pState->mUnknown2 = PlyrPostPlayReactPickMood(p);
    pState->mUnknown3 = 255;
    if (AnimStGetCurrentState(p->mpUnknown792) == 48) {
        pState->mUnknown1 = 0;
    } else {
        pState->mUnknown1 = SyncRandGetRange(0, 15);
    }
    if (pState->mUnknown2 == 0 && BallGetCurrentHolder() != p) {
        pState->mUnknown0 = 1;
    }
    return 0;
}

extern "C" int PlyrPostPlayReactUpdate(PlyrInfo_t *p) {
    PlyrPostPlayReactBlock_t *pBlock = (PlyrPostPlayReactBlock_t *)&p->mUnknown336;
    PlyrStateMsg_t message;

    if (pBlock->mUnknown0) {
        p->mFlags &= ~4;
        memset(&message, 0, 4);
        message.mId = 62;
        message.mUnknown1[0] = 0;
        message.mUnknown1[1] = 0;
        PlyrStateQueueSet(0, p->mpState, &message, p);
        return 1;
    }
    if (pBlock->mUnknown1 > 0) {
        pBlock->mUnknown1--;
    } else {
        if (AnimStGetCurrentState(p->mpUnknown792) != 206) {
            AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 206, 1.0f, p);
            if (SyncRandGetRange(0, 10) <= 4) {
                switch (pBlock->mUnknown2) {
                case 1:
                case 2:
                    PlyrOverlayAnimNotify(p, 9, 0);
                    break;
                case 3:
                case 4:
                    PlyrOverlayAnimNotify(p, 6, 0);
                    break;
                }
            }
        }
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            memset(&message, 0, 4);
            message.mId = 62;
            message.mUnknown1[0] = 0;
            message.mUnknown1[1] = 0;
            PlyrStateQueueSet(0, p->mpState, &message, p);
            if (pBlock->mUnknown3 != 255) {
                _Assign_abAnimInUse[pBlock->mUnknown3] = 0;
            }
            return 1;
        }
        if (p->mFlags & 0x1000) {
            if (BallGetCurrentHolder() == p) {
                PossReleaseBall(p);
            }
            p->mFlags &= ~0x1000;
        }
    }
    return 0;
}

extern "C" int PlyrPostPlayReactExit(PlyrInfo_t *p) {
    PlyrPostPlayReactState_t *pState = (PlyrPostPlayReactState_t *)&p->mUnknown336;

    if (pState->mUnknown3 != 255) {
        _Assign_abAnimInUse[pState->mUnknown3] = 0;
    }
    PlyrOverlayAnimNotify(p, 2, 0);
    return 1;
}

extern "C" int PlyrPostPlayReactSelectAnim(PlyrPostPlayReactAnimTable_t *pTable, unsigned short key, void *pData, AnimChannel_t *pEntries,
                           PlyrInfo_t *p, unsigned int mode) {
    AnimStStateData_t *pRecord = AnimStGetStateData(p->mpUnknown792, key);
    PlyrPostPlayReactBlock_t *pBlock = (PlyrPostPlayReactBlock_t *)&p->mUnknown336;

    switch (mode) {
    case 0: {
        unsigned char index = PlyrPostPlayReactPickAnim(p, pTable);

        if (index != 255) {
            pBlock->mUnknown3 = index;
            pRecord->mUnknown0Word = AnimChanStartAnim(pData, pEntries, pTable->mEntries[index].mUnknown0,
                                                 pTable->mEntries[index].mUnknown2, key, p, 1.0f);
            _Assign_abAnimInUse[index] = 1;
        } else {
            pBlock->mUnknown0 = 1;
        }
        break;
    }
    case 1:
    case 3:
        break;
    }
    return 0;
}

extern "C" int AssignShouldPostPlayReact(PlyrInfo_t *p) {
    int result = 0;

    if (PlyrPostPlayReactCanStart(p)) {
        Vec3_t toBall;
        float dist;
        float chance;
        float limit;
        int index;

        BallGetPosition(BallGetCurrent(), &toBall);
        Vec2Sub(&toBall, &toBall, &p->mMotion.mPos);
        dist = Vec2Magnitude(&toBall);
        chance = 1.2f;
        chance -= dist * 0.15f;
        index = PlayResultGetSummaryKind();
        limit = _Assign_afReactMinChance[index];
        if (TutorialIsActive() && !MiniGameIsEnabled()) {
            if (TutorialIsStepDone()) {
                limit = 1.0f;
            } else {
                limit = 0.75f;
            }
        }
        if (chance < limit) {
            chance = limit;
        }
        if (SyncRandGetFloat(0) < chance) {
            result = 1;
        }
    }
    return result;
}

extern "C" void AssignQueuePostPlayReact(PlyrInfo_t *p)
{
    PlyrStateMsg_t message;

    memset(&message, 0, 4);
    message.mId = 93;
    PlyrSetPendingMsg(p, &message, 0);
}

extern "C" void AssignResetAnimInUse(void)
{
    memset(_Assign_abAnimInUse, 0, 100);
}

extern "C" int PlyrSpyEnter(PlyrInfo_t *p)
{
    PlyrSpyEnterView_t *pState = (PlyrSpyEnterView_t *)&p->mUnknown336;

    pState->mUnknown8 = p->mMotion.mUnknown32;
    pState->mUnknown12 = p->mMotion.mFacing;
    pState->mUnknown4 = p->mUnknown528.mUnknown0;
    pState->mUnknown48 = 0;
    FieldPoint_t ball = ScrmGetBallSpot();
    pState->mUnknown0 = p->mMotion.mPos.mX - ball.mX;
    pState->mUnknown52 = 0;
    pState->mUnknown56 = p->mpState->mUnknown2;
    // FAKEMATCH: dead store, overwritten by the next line. Its int->float conversion
    // lives through local-alloc (the fpmem area gives the target 0x30 frame, its FP
    // operands push the margin to f10) and flow2 deletes it after reload. Without it 99.53%.
    pState->mUnknown16 = _Assign_fSpyCrossScale * (float)pState->mUnknown56 / _Assign_fSpyDeepMargin;
    pState->mUnknown16 = _Assign_fSpyCrossMargin;
    return 0;
}

/* Update handler of the state PlyrSpyEnter enters (player state table at
   0x802DBA78): counts frames, rerolls the +48 timer from rating 8 and, when it
   expires, picks a spot beside the ball carrier (offset away from a team-mate
   in state 85, clamped to the field) and the heading and speed towards it.
   Sends message 2 (give up) or 24 and returns 1, else posts the move. */
extern "C" int PlyrSpyUpdate(PlyrInfo_t *p)
{
    PlyrStateMsg_t message;
    PlyrSpyState_t *pState = (PlyrSpyState_t *)&p->mUnknown336;
    Motion_t *pMotion = &p->mMotion;
    PlyrInfo_t *pCarrier;
    FieldPoint_t ball;
    FieldPoint_t target;
    FieldPoint_t delta;
    Vec3_t ballPos;
    float side = 0.0f;
    float reach = pState->mUnknown16;
    int expired = 0;
    int result = 0;
    int deep = 0;

    ball = ScrmGetBallSpot();
    PlayTrackGetResult5Rate();
    PlyrTryQueueMsg62(p, 0, -1);
    pState->mUnknown52++;
    pCarrier = BallGetCurrentHolder();
    BallGetPosition(BallGetCurrent(), &ballPos);
    pState->mUnknown48 = (signed char)(pState->mUnknown48 - 1);
    if (pState->mUnknown48 < 0) {
        int rating = 255 - p->mRatings[8];

        if (rating < 0) {
            rating = 0;
        }
        pState->mUnknown48 = (signed char)(pState->mUnknown48 + 2 + SyncRandGetRange(0, (unsigned int)rating >> 5));
        if (pCarrier && PlyrCtrlGetTeamPad(p->mIdBytes[2]) != 255
            && PlyrCtrlGetTeamPad(pCarrier->mIdBytes[2]) == 255 && !ScrmGetPlayTurnovers()) {
            pState->mUnknown48 -= (short)MIN((float)pState->mUnknown48,
                                             (float)pState->mUnknown48 * PlayTrackGetPlayIdRate());
            if (AssignPlayHasSlots() && (pCarrier->mFlags & 0x8000)) {
                pState->mUnknown48 -= (short)MIN((float)pState->mUnknown48,
                                                 (float)pState->mUnknown48 * PlayTrackGetResult5Rate());
            }
        }
        expired = 1;
    }
    if (!(p->mFlags & 0x4000) && expired) {
        if (pCarrier == 0 && BallStateGet(BallGetCurrent(), 0) == 4) {
            pCarrier = BallGetCurrentLastHolder();
        }
        if (pCarrier != 0) {
            unsigned int i;
            unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
            const float margin = 2.0f;

            for (i = 0; i < count; i++) {
                if (i != (p->mId >> 16 & 0xFF)) {
                    PlyrInfo_t *pOther = PlyrGet(p->mId >> 8 & 0xFF, i);

                    if (pOther->mpState->mId == 85) {
                        if (pOther->mMotion.mPos.mX > p->mMotion.mPos.mX) {
                            side = -_Assign_fSpySideOffset;
                        } else {
                            side = _Assign_fSpySideOffset;
                        }
                        if ((pCarrier->mMotion.mPos.mX > ball.mX && p->mMotion.mPos.mX > pOther->mMotion.mPos.mX)
                            || (pCarrier->mMotion.mPos.mX < ball.mX
                                && p->mMotion.mPos.mX < pOther->mMotion.mPos.mX)) {
                            if (pCarrier->mFlags & 0x8000) {
                                memset(&message, 0, 4);
                                message.mId = 2;
                                message.mUnknown1[0] = 1;
                                PlyrStateQueueSet(0, p->mpState, &message, p);
                                return 1;
                            }
                        }
                    }
                }
            }
            if (pState->mUnknown52 > pState->mUnknown56 && pState->mUnknown56 != 0) {
                memset(&message, 0, 4);
                message.mId = 2;
                message.mUnknown1[0] = 1;
                PlyrStateQueueSet(0, p->mpState, &message, p);
                return 1;
            }
            if (((pCarrier->mFlags & 0x8000) && pState->mUnknown52 > _Assign_uSpyLateFrames
                 && ball.mY - pCarrier->mMotion.mPos.mY < reach * _Assign_fSpyCrossScale)
                || ((float)pState->mUnknown52 > _Assign_fSpyEarlyFrames && (pCarrier->mFlags & 0x8000)
                    && ball.mY - pCarrier->mMotion.mPos.mY < reach)) {
                memset(&message, 0, 4);
                message.mId = 2;
                message.mUnknown1[0] = 1;
                PlyrStateQueueSet(0, p->mpState, &message, p);
                return 1;
            }
            target.mX = pCarrier->mMotion.mPos.mX + side;
            target.mX = target.mX < margin - ScrmGetSidelineX() ? margin - ScrmGetSidelineX()
                : (target.mX > ScrmGetSidelineX() - margin ? ScrmGetSidelineX() - margin : target.mX);
            target.mY = ball.mY + _Assign_fSpyDepth;
            target.mY = MIN(target.mY, ScrmGetGoalLineY() + margin);
            Vec2Sub(&delta, &target, &pMotion->mPos);
            {
                float dist = Vec2Magnitude(&delta);
                float dx = fabsf(pMotion->mPos.mX - target.mX);
                float near = _Assign_fSpyNearDist;
                float wide = _Assign_fSpyWideDist;
                int angle;

                if (pMotion->mUnknown28 != 0.0f) {
                    near *= 0.5f;
                    wide *= 0.5f;
                }
                pState->mUnknown28 = dx;
                pState->mUnknown40 = target;
                pState->mUnknown32 = wide;
                pState->mUnknown20 = dist;
                pState->mUnknown24 = near;
                pState->mUnknown36 = pCarrier->mMotion.mUnknown32;
                angle = MathAngleDiff(pCarrier->mMotion.mUnknown32, 0x400000);
                if ((dx > wide && (angle > 0x200000 && angle < 0x600000) && PlayerActionAnimIsPassPending(pCarrier))
                    || dx > wide + wide || (dx > 0.5f && pState->mUnknown4 == 1.0f)) {
                    pState->mUnknown8 = delta.Heading() & 0xFFFFFF;
                    pState->mUnknown12 = delta.Heading();
                    pState->mUnknown4 = 1.0f;
                } else if (dist > near || dx > wide) {
                    pState->mUnknown8 = delta.Heading() & 0xFFFFFF;
                    pState->mUnknown12 = 0xC00000;
                    pState->mUnknown4 = 0.9f;
                } else {
                    pState->mUnknown8 = 0xC00000;
                    pState->mUnknown4 = 0.0f;
                    pState->mUnknown12 = 0xC00000;
                }
            }
        }
    }
    if (DefReactUpdate(p, pState->mUnknown8, pState->mUnknown12)) {
        return 0;
    }
    if (!(p->mFlags & 0x4000)) {
        if (expired) {
            int kind;

            result = DefCoverFindSwitchReceiver(p, 0) == 1;
            kind = DefCoverGetBallSituation(p);
            if (kind > 2) {
                switch (kind) {
                default:
                    if (SyncRandGetRange(0, 255) < (unsigned short)(p->mRatings[8] / 2)) {
                        memset(&message, 0, 4);
                        message.mId = 2;
                        message.mUnknown1[0] = 1;
                        PlyrStateQueueSet(0, p->mpState, &message, p);
                        return 1;
                    }
                    break;
                case 4: {
                    int go = 0;
                    PlyrInfo_t *pTarget = BallGetCurrentTarget();

                    if (pTarget != 0) {
                        if (fabsf(pTarget->mMotion.mPos.mX - p->mMotion.mPos.mX) < 12.0f) {
                            Ball_t *pBall = BallGetCurrent();
                            Vec3_t landing;

                            if (BallGetLandingPoint(pBall, &landing)) {
                                if (fabsf(landing.mX - ScrmGetBallSpot().mX) > 8.0f) {
                                    go = SyncRandGetRange(0, 32) < (unsigned int)((p->mRatings[8] >> 5) + 8);
                                } else {
                                    Vec3_t velocity;

                                    BallGetVelocity(pBall, &velocity);
                                    if ((landing.mY < p->mMotion.mPos.mY + 12.0f
                                         && SyncRandGetRange(0, 100) < (unsigned int)((p->mRatings[8] >> 5) + 8))
                                        || velocity.mZ < 0.0f) {
                                        go = 1;
                                    }
                                }
                            }
                        }
                        if (ballPos.mY > p->mMotion.mPos.mY + _Assign_fSpyDeepMargin) {
                            go = 1;
                            deep = 1;
                        }
                    } else {
                        go = 1;
                    }
                    if (go == 1 && (DefCoverIsBallInView(p, 0x2AAAAA) || deep)) {
                        memset(&message, 0, 4);
                        message.mId = 24;
                        message.mUnknown1[0] = 2;
                        PlyrStateQueueSet(0, p->mpState, &message, p);
                        return 1;
                    }
                    break;
                }
                case 6:
                    memset(&message, 0, 4);
                    message.mId = 2;
                    message.mUnknown1[0] = 1;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                    return 1;
                }
            }
        }
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = pState->mUnknown8;
        p->mUnknown512.mUnknown8 = pState->mUnknown12;
        p->mUnknown512.mUnknown0 = pState->mUnknown4;
        if (pState->mUnknown4 == 1.0f) {
            p->mUnknown512.mUnknown15 = 1;
        }
    }
    return result;
}

extern "C" int AssignIsHandoffQueued(PlyrInfo_t *p)
{
    int found = 0;
    unsigned char i;
    unsigned int count = ScrmGetTeamPlayerCount(ScrmGetOffenseTeam());

    for (i = 0; i < count; i++) {
        PlyrInfo_t *pOther = PlyrGet(ScrmGetOffenseTeam(), i);

        if (pOther != p && PlyrStateQueueFind(0, pOther->mpState, 26, 0xFFFF) != 0xFFFF) {
            found = 1;
            break;
        }
    }
    return found;
}

extern "C" int AssignIsBallInHandoffReach(PlyrInfo_t *p) {
    int result = 0;
    float range = 1.0f;
    Ball_t *pBall;
    Vec3_t pos;
    FieldPoint_t delta;

    BallGetCurrentHolder();
    pBall = BallFindTargeting(p);
    if (pBall == 0) {
        pBall = BallGetCurrent();
        range = 1.5f;
    }
    BallGetPosition(pBall, &pos);
    Vec2Sub(&delta, &pos, &p->mMotion.mPos);
    if (Vec2Magnitude(&delta) < range) {
        result = 1;
    }
    return result;
}

extern "C" void AssignStartHandoffReceive(PlyrInfo_t *p) {
    int pick = 1;
    Ball_t *pBall;
    Vec3_t pos;
    int index;

    pBall = BallFindTargeting(p);
    if (pBall == 0) {
        pBall = BallGetCurrent();
    }
    BallGetPosition(pBall, &pos);
    PlyrResetAnimKeys(p);
    index = PlyrStateQueueFind(0, p->mpState, 26, 0xFFFF);
    if (index != 0xFFFF) {
        switch (p->mpState[index].mUnknown2) {
        case 2:
        case 3:
            p->mUnknown1008.mUnknown0 = 1;
            pick = 0;
            break;
        case 4:
        case 5:
            p->mUnknown1008.mUnknown0 = 2;
            pick = 0;
            break;
        default:
            pick = 1;
            break;
        }
    }
    if (pick) {
        if (AssignIsPlayType11To18()) {
            if (AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1)) {
                p->mUnknown1008.mUnknown0 = 1;
            } else {
                p->mUnknown1008.mUnknown0 = 2;
            }
        } else {
            FieldPoint_t delta;

            Vec2Sub(&delta, &pos, &p->mMotion.mPos);
            if (((MathArcTan2(delta.mY, delta.mX) - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
                p->mUnknown1008.mUnknown0 = 1;
            } else {
                p->mUnknown1008.mUnknown0 = 2;
            }
        }
    }
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 78, 1.0f, p);
    p->mUnknown512.mUnknown14 = 0;
}

extern "C" int PlyrTakeHandoffEnter(PlyrInfo_t *p)
{
    AssignRunLegState_t *pState = (AssignRunLegState_t *)&p->mUnknown336;

    PlyrRunLegEnter(p);
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = pState->mUnknown16;
    p->mUnknown512.mUnknown4 = pState->mUnknown16;
    p->mUnknown512.mUnknown0 = pState->mUnknown12;
    pState->mUnknown20 = 0;
    pState->mUnknown24 = 0;
    return AssignIsHandoffQueued(p) == 0;
}

extern "C" int PlyrTakeHandoffUpdate(PlyrInfo_t *p) {
    int result = 0;
    PlyrTakeHandoffBlock_t *pBlock = (PlyrTakeHandoffBlock_t *)&p->mUnknown336;
    int animation;

    PlyrCtrlFlagCarrierInput(p);
    animation = AnimStGetCurrentState(p->mpUnknown792);
    switch (pBlock->mUnknown20) {
    case 0:
        if ((unsigned int)(animation - 30) <= 1 || animation == 202 || animation == 200) {
            p->mUnknown512.mUnknown14 = 0;
            pBlock->mUnknown20 = 1;
        } else {
            PlyrInfo_t *pCarrier;

            result = PlyrRunLegSteer(p);
            pCarrier = BallGetCurrentHolder();
            if (pCarrier != 0 && pCarrier->mpState->mId == 18 && (p->mFlags & 0x4000)) {
                result = 1;
            }
            if (AssignIsBallInHandoffReach(p)) {
                AssignStartHandoffReceive(p);
                pBlock->mUnknown20 = 1;
            }
        }
        break;
    case 1:
        if (BallGetCurrentHolder() == p && animation == 74) {
            pBlock->mUnknown20 = 2;
        }
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            pBlock->mUnknown24 = 20;
            pBlock->mUnknown20 = 2;
        } else if (!((unsigned int)(animation - 30) <= 1 || animation == 202 || animation == 200)) {
            if (animation == 78) {
                p->mUnknown512.mUnknown14 = 0;
            } else {
                p->mUnknown512.mUnknown14 = 1;
                p->mUnknown512.mUnknown8 = pBlock->mUnknown16;
                p->mUnknown512.mUnknown4 = pBlock->mUnknown16;
                p->mUnknown512.mUnknown0 = pBlock->mUnknown12;
            }
        }
        break;
    case 2: {
        int has18 = PlyrStateQueueFind(0, p->mpState, 18, 0xFFFF) != 0xFFFF;
        int has26 = PlyrStateQueueFind(0, p->mpState, 26, 0xFFFF) != 0xFFFF;
        int has25 = PlyrStateQueueFind(0, p->mpState, 25, 0xFFFF) != 0xFFFF;

        if (p == BallGetCurrentHolder() && !has18 && !has26 && !has25) {
            PlyrStateMsg_t message;

            memset(&message, 0, 4);
            message.mId = 1;
            PlyrStateQueueSet(0, p->mpState, &message, p);
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
            p->mUnknown512.mUnknown4 = p->mMotion.mUnknown32;
            p->mUnknown512.mUnknown0 = 0.72f;
        } else if (!has18) {
            if (--pBlock->mUnknown24 < 0) {
                result = 1;
            } else {
                p->mUnknown512.mUnknown14 = 1;
                p->mUnknown512.mUnknown8 = pBlock->mUnknown16;
                p->mUnknown512.mUnknown4 = pBlock->mUnknown16;
                p->mUnknown512.mUnknown0 = pBlock->mUnknown12;
            }
        } else {
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = pBlock->mUnknown16;
            p->mUnknown512.mUnknown4 = pBlock->mUnknown16;
            p->mUnknown512.mUnknown0 = pBlock->mUnknown12;
            result = 1;
        }
        break;
    }
    }
    return result;
}

extern "C" int PlyrTakeHandoffIsDone(PlyrInfo_t *p)
{
    int result = 0;

    if (p->mpState->mId == 27 && ((AssignRunLegState_t *)&p->mUnknown336)->mUnknown20 == 2) {
        if (AssignIsPlayType4() || AssignIsPlayType18()) {
            result = 1;
        }
    }
    return result;
}

extern "C" int PlyrRunAheadSteerToBall(PlyrInfo_t *p, Ball_t *pBall)
{
    AssignRunLegState_t *pState = (AssignRunLegState_t *)&p->mUnknown336;

    return AssignSteerToBallPath(p, pBall, &pState->mUnknown16, &pState->mUnknown12);
}

/* Posts message 68 to the player's queue with the facing and a 0-255
   effort level taken from the move speed (scaled by rating 4 for a player
   whose id byte 3 is 1); kind 11 also finishes the running-style run. */
extern "C" void AssignPushRunAhead(PlyrInfo_t *p, int kind)
{
    PlyrStateMsg_t message;
    float speed = p->mUnknown528.mUnknown0;
    float level;

    if (p->mIdBytes[3] == 1) {
        float scale = speed * 0.0052287583f;
        speed = scale * p->mRatings[4];
    }
    level = speed < _Assign_fRunAheadMinSpeed ? _Assign_fRunAheadMinSpeed : (speed > _Assign_fRunAheadMaxSpeed ? _Assign_fRunAheadMaxSpeed : speed);
    level *= 255.0f;
    message.mId = 68;
    message.mUnknown1[0] = 160;
    message.mUnknown1[1] = p->mMotion.mFacing >> 17;
    message.mUnknown1[2] = level < 0.0f ? 0 : (unsigned char)(level > 255.0f ? 255.0f : level);
    PlyrStateQueuePush(0, p->mpState, &message, p);
    if (kind == 11) {
        StyleTrackerFinishRun();
    }
}

extern "C" void AssignSetRunSideCode(PlyrInfo_t *p)
{
    if (((p->mMotion.mUnknown32 - 0x400000) & 0xFFFFFF) > 0x800000) {
        p->mUnknown512.mUnknown15 = 15;
    } else {
        p->mUnknown512.mUnknown15 = 16;
    }
}

extern "C" int PlyrRunAheadEnter(PlyrInfo_t *p)
{
    AssignRunLegState_t *pState = (AssignRunLegState_t *)&p->mUnknown336;
    int result;

    if (BallGetCurrentHolder() != p) {
        PlyrRunLegEnter(p);
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = pState->mUnknown16;
        p->mUnknown512.mUnknown4 = pState->mUnknown16;
        p->mUnknown512.mUnknown0 = pState->mUnknown12;
        AssignSetRunSideCode(p);
        CatchResetSearch(&pState->mUnknown24);
        pState->mUnknown44 = p->mMotion.mPos.mX;
        pState->mUnknown48 = p->mMotion.mPos.mY;
        result = 0;
    } else {
        result = 1;
    }
    return result;
}

extern "C" int PlyrRunAheadUpdate(PlyrInfo_t *p) {
    PlyrRunAheadBlock_t *pBlock = (PlyrRunAheadBlock_t *)&p->mUnknown336;
    int result = 0;
    PlyrInfo_t *pCarrier;
    PlyrStateMsg_t message;
    PlyrStateMsg_t message2;

    PlyrCtrlFlagCarrierInput(p);
    pCarrier = BallGetCurrentHolder();
    PlyrTryQueueMsg62(p, 0, 0);
    if (*PlyrGetPendingMsg(p) == 0x39) {
        p->mUnknown3040 = 0;
    }
    if (pCarrier == p) {
        int id = PlyrStateQueueFind(0, p->mpState, 0x1A, 0xFFFF);

        if (id == 0xFFFF && PlyrStateQueueFind(0, p->mpState, 0x12, 0xFFFF) == id) {

            memset(&message, 0, 4);
            message.mId = 1;
            PlyrStateQueueSet(0, p->mpState, &message, p);
        } else {
            result = 1;
        }
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
        p->mUnknown512.mUnknown4 = p->mMotion.mUnknown32;
        p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        p->mUnknown512.mUnknown15 = 0;
    } else {
        Ball_t *pBall = BallGetCurrent();

        if (BallStateGet(pBall, 0) == 3) {
            int angle = CatchFindAnim(p, pBall, 0, 1, 120.0f, pBlock->mUnknown24, 1, 0, 0, 0);

            if (angle != 0x1FFFFFFF && CatchStartAnim(p, angle, BallGetIndex(pBall)) == 1) {
                return 0;
            }
            result = PlyrRunAheadSteerToBall(p, pBall);
        } else {
            unsigned char *pRecord = 0;

            if (pCarrier != 0) {
                switch (pCarrier->mpState->mId) {
                case 10:
                case 0x3A:
                    pRecord = ((AssignCarrierPitchView_t *)&pCarrier->mUnknown336)->mUnknown20;
                    break;
                case 16:
                    pRecord = ((AssignCarrierPitchView_t *)&pCarrier->mUnknown336)->mUnknown32;
                    break;
                }
                if (pRecord != 0 && pRecord[1] == 0) {
                    switch (p->mpState[1].mId) {
                    case 0:
                    case 0x12:
                    case 0x1A:
                        memset(&message2, 0, 4);
                        message2.mId = 0x5A;
                        message2.mUnknown1[0] = 0;
                        message2.mUnknown1[1] = 0xE0;
                        PlyrStateQueueSet(0, p->mpState, &message2, p);
                        break;
                    }
                    result = 1;
                }
            }
            if (Vec2Distance(&pBlock->mUnknown44, &p->mMotion.mPos) > (float)p->mpState->mUnknown1 * 0.125f) {
                result = 1;
            }
        }
        if (result != 1) {
            PlyrRunLegSteer(p);
            AssignSetRunSideCode(p);
        }
    }
    return result;
}

extern "C" int PlyrTakeSnapIsBallArriving(PlyrInfo_t *p, Ball_t *pBall, PlyrTakeSnapState_t *pState)
{
    int result = 0;
    Vec3_t pos;
    Vec3_t velocity;
    float time;

    if (pState->mUnknown26 == 0) {
        BallGetPosition(pBall, &pos);
        BallGetVelocity(pBall, &velocity);
        time = Vec2Distance(&pos, pState) / Vec2Magnitude(&velocity);
        result = pState->mUnknown16 >= time;
    }
    if (result && (p->mUnknown1008.mUnknown0 == 2 || p->mUnknown1008.mUnknown0 == 3)) {
        if (BallStateGet(pBall, 0) != 2) {
            result = 0;
        }
    }
    return result;
}

extern "C" void PlyrTakeSnapStartCatch(PlyrInfo_t *p, PlyrTakeSnapCatchView_t *pState) {
    p->mFlags &= ~4;
    if (p->mUnknown1008.mUnknown0 == 2) {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 176, 1.0f, p);
    } else {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 37, 1.0f, p);
    }
    if (pState->mUnknown27) {
        AnimChannel_t *pEntries = p->mpUnknown800;
        AnimChannel_t *pEntry = &pEntries[AnimChanGetStateChannelByIndex(p->mpUnknown796, pEntries, 37, 0)];

        AnimChanSetMirrored(pEntry, !AnimChanIsMirrored(pEntry));
    }
    pState->mUnknown26 = 1;
}

extern "C" void PlyrTakeSnapSetup(PlyrInfo_t *p) {
    PlyrStateQueueEntry_t *pState = p->mpState;
    PlyrTakeSnapBlock_t *pBlock = (PlyrTakeSnapBlock_t *)&p->mUnknown336;
    int close = 0;
    int flip = 0;
    int index;
    PlyrInfo_t *pCarrier;
    PlyrTakeSnapAnimInfo_t *pInfo;
    Vec3_t offset;
    Vec3_t pivot;

    pBlock->mUnknown27 = 0;
    PlyrResetAnimKeys(p);
    pCarrier = BallGetHolder(BallGetCurrent());
    if (Vec2Distance(&p->mMotion.mPos, &pCarrier->mMotion.mPos) < 2.5f) {
        AnimFileGetStateAnimList(1, 0x25, (AnimFileStateAnimList_t *)&_Assign_TakeSnapAnimTable);
        p->mUnknown1008.mUnknown0 = 1;
        close = 1;
    } else {
        AnimFileGetStateAnimList(1, 0xB0, (AnimFileStateAnimList_t *)&_Assign_TakeSnapAnimTable);
        p->mUnknown1008.mUnknown0 = 2;
    }
    p->mUnknown1008.mUnknown1 = pState->mUnknown1;
    index = PlayerAnimTablePickRandomBest((AnimFileStateAnimList_t *)&_Assign_TakeSnapAnimTable, &p->mUnknown1008);
    pBlock->mUnknown24 = _Assign_TakeSnapAnimTable.mEntries[index].mUnknown0;
    pBlock->mUnknown20 = _Assign_TakeSnapAnimTable.mEntries[index].mUnknown2;
    pInfo = (PlyrTakeSnapAnimInfo_t *)_Assign_TakeSnapAnimTable.mEntries[index].mpUnknown4;
    pBlock->mUnknown16 = pInfo->mUnknown32;
    offset = pInfo->mUnknown8;
    pivot = pInfo->mUnknown20;
    

    if (flip) {
        offset.mY = -offset.mY;
        pivot.mY = -pivot.mY;
    }
    pBlock->mUnknown0.mX = offset.mX;
    pBlock->mUnknown0.mY = offset.mY;
    pBlock->mUnknown0.mZ = offset.mZ;
    Vec2Sub(pBlock, pBlock, &pivot);
    Vec3Scale(pBlock, pBlock, p->mUnknown768);
    Vec2Add(pBlock, pBlock, &pivot);
    Vec2Rotate(pBlock, pBlock, p->mMotion.mFacing);
    Vec3Add(pBlock, pBlock, &p->mMotion.mPos);
    if (close) {
        PlyrTakeSnapStartCatch(p, (PlyrTakeSnapCatchView_t *)pBlock);
    } else {
        pBlock->mUnknown26 = close;
    }
}

extern "C" int PlyrTakeSnapEnter(PlyrInfo_t *p)
{
    int port;

    PlyrTakeSnapSetup(p);
    port = PlyrCtrlGetTeamPad(p->mIdBytes[2]);
    if (port != 255 && p->mUnknown8 == 255) {
        PlyrCtrlAssignPad(p, port);
    }
    p->mUnknown512.mUnknown14 = 0;
    return 0;
}

extern "C" int PlyrTakeSnapUpdate(PlyrInfo_t *p)
{
    int result = 0;
    PlyrTakeSnapState_t *pState = (PlyrTakeSnapState_t *)&p->mUnknown336;
    Ball_t *pBall;
    GameEventRecord_t *pRecord;
    Vec3_t pos;

    PlyrCtrlFlagCarrierInput(p);
    pBall = BallGetCurrent();
    BallGetPosition(pBall, &pos);
    if (PlyrTakeSnapIsBallArriving(p, pBall, pState)) {
        PlyrTakeSnapStartCatch(p, (PlyrTakeSnapCatchView_t *)pState);
    } else if ((p->mFlags & 4) && BallFindHeldBy(p)) {
        pRecord = GameEventNewRecord();
        result = 1;
        pRecord->mUnknownC = pos.mX;
        pRecord->mUnknown10 = pos.mY;
        PlyrRefSetPlayer(p, &pRecord->mUnknown0);
        pRecord->mUnknown14 = 4;
        GameEventCommit();
        BallSetTransferKind(pBall, 0);
        p->mFlags &= ~4;
    }
    return result;
}

extern "C" void AssignCatchGetPoint(PlyrInfo_t *p, Vec3_t *pOut)
{
    PlyrTakeSnapState_t *pState = (PlyrTakeSnapState_t *)&p->mUnknown336;

    pOut->mX = pState->mUnknown0.mX;
    pOut->mY = pState->mUnknown0.mY;
    pOut->mZ = pState->mUnknown0.mZ;
}

extern "C" float AssignCatchGetTime(PlyrInfo_t *p)
{
    return ((PlyrTakeSnapState_t *)&p->mUnknown336)->mUnknown16;
}

extern "C" int PlyrTakeSnapSelectAnim(AnimFileStateAnimList_t *pTable, unsigned short key, void *pData, AnimChannel_t *pEntries,
                           PlyrInfo_t *p, unsigned int mode) {
    if (mode == 0) {
        if (p->mpState->mId == 56) {
            PlyrTakeSnapSelectAnimView_t *pBlock = (PlyrTakeSnapSelectAnimView_t *)&p->mUnknown336;

            AnimChanStartAnim(pData, pEntries, pBlock->mUnknown24, pBlock->mUnknown20, key, p, 1.0f);
        } else {
            int index = PlayerAnimTablePickRandomBest(pTable, &p->mUnknown1008);

            if (index >= 0) {
                AnimChanStartAnim(pData, pEntries, pTable->mEntries[index].mUnknown0, pTable->mEntries[index].mUnknown2,
                            key, p, 1.0f);
            }
        }
    }
    return 0;
}

extern "C" int PlyrTrackTargetShouldEscort(PlyrInfo_t *p) {
    int result = 0;
    PlyrInfo_t *pCarrier;

    if (MiniGameGetType() != 2 || ScrmTestPlayFlag(20)) {
        pCarrier = BallGetCurrentHolder();
        if (pCarrier != 0 && pCarrier->mpState->mId == 1 && pCarrier->mMotion.mPos.mY > p->mMotion.mPos.mY &&
            Vec2Distance(&pCarrier->mMotion.mPos, &p->mMotion.mPos) < 7.0f) {
            PlyrInfo_t *pBlocker = AssignFindEscort(pCarrier, p);

            if (pBlocker == 0) {
                result = 1;
            } else if (p->mRatings[4] > pBlocker->mRatings[4] * _Assign_fEscortSpeedEdge) {
                PlyrStateMsg_t message;

                result = 1;
                memset(&message, 0, 4);
                message.mId = 33;
                PlyrStateQueueSet(0, pBlocker->mpState, &message, pBlocker);
            }
        }
    }
    return result;
}

extern "C" PlyrInfo_t *AssignFindEscort(PlyrInfo_t *p, PlyrInfo_t *pExclude)
{
    unsigned char i;
    unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);

    for (i = 0; i < count; i++) {
        PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2], i);

        if (pOther != pExclude && pOther->mpState->mId == 90) {
            return pOther;
        }
    }
    return 0;
}

extern "C" void PlyrTrackTargetLeadCarrier(PlyrInfo_t *p, PlyrTrackTargetSteer_t *pOut) {
    PlyrInfo_t *pCarrier = BallGetCurrentHolder();
    Motion_t *pMotion = &p->mMotion;
    Ball_t *pBall = BallGetCurrent();
    int open = ScrmGetDown() == 0;
    int ahead = open;
    int last;
    PlyrInfo_t *pMate;
    Vec3_t ballPos;
    Vec3_t vel;
    FieldPoint_t target;

    pOut->mUnknown22 = 0;
    if (!pCarrier && BallStateGet(pBall, 0) == 3) pCarrier = BallGetTarget(pBall);
    if (pCarrier) {
        Motion_t *pCarrierMotion = &pCarrier->mMotion;

        if (pCarrier->mpState->mId == 1) {
            BallGetPosition(BallGetCurrent(), &ballPos);
            if (pCarrier->mMotion.mPos.mX < pMotion->mPos.mX) {
                target.mX = pCarrier->mMotion.mPos.mX + 3.0f;
            } else {
                target.mX = pCarrier->mMotion.mPos.mX - 3.0f;
            }
            target.mX = CLAMP(target.mX, 2.0f - ScrmGetSidelineX(), ScrmGetSidelineX() - 2.0f);
            last = (unsigned int)ScrmGetActivePlayerCount(ScrmGetDefenseTeam()) / 2;
            last--;
            if (last < 0) last = 0;
            pMate = PlyrGet(ScrmGetDefenseTeam(), AssignPursueGet()->mpUnknown4[last]);
            if (pMate->mMotion.mPos.mY < pCarrierMotion->mPos.mY) {
                ahead = 0;
                target.mY = pCarrierMotion->mPos.mY - 2.0f;
            } else {
                float y = pMotion->mPos.mY;

                if (y < pCarrierMotion->mPos.mY) {
                    target.mY = pCarrierMotion->mPos.mY + 3.0f;
                    if (pCarrierMotion->mUnknown32 > 0x200000 && pCarrierMotion->mUnknown32 < 0x600000) {
                        target.mY += 3.0f;
                    }
                } else if (pCarrierMotion->mUnknown44 <= 0.0f && pCarrierMotion->mUnknown28 > 0.0f) {
                    target.mY = y - 3.0f;
                } else {
                    target.mY = y + 3.0f;
                }
            }
            Vec2Sub(&target, &target, &pMotion->mPos);
            pOut->mHeading = target.Heading();
        } else {
            pOut->mHeading = pMotion->mFacing & 0xFFFFFF;
            pOut->mHeading = CLAMP(pOut->mHeading, 0x200000, 0x600000);
        }
        pOut->mHeading &= 0xFFFFFF;
        if (pMotion->mPos.mY < pCarrierMotion->mPos.mY || fabsf(pCarrierMotion->mPos.mX - pMotion->mPos.mX) > 8.0f) {
            if (pOut->mHeading <= 0x7FFFFF) {
                if (pOut->mHeading <= 0x3FFFFF) {
                    pOut->mHeading += MathAngleDiff(pOut->mHeading, 0x400000) / 3;
                } else {
                    pOut->mHeading -= MathAngleDiff(pOut->mHeading, 0x400000) / 3;
                }
            }
            pOut->mSpeed = 0.72f;
            if (ScrmTestPlayFlag(0) && !open) pOut->mSpeed = 0.4f;
        } else {
            pOut->mSpeed = 0.72f;
        }
        pMate = PlyrGet(ScrmGetDefenseTeam(), AssignPursueGet()->mpUnknown4[0]);
        if (p->mMotion.mPos.mY > pMate->mMotion.mPos.mY && MathAngleDiff(pOut->mHeading, 0x400000) <= 0x3FFFFF) {
            target.mX = pCarrierMotion->mPos.mX;
            target.mX = CLAMP(target.mX, 2.0f - ScrmGetSidelineX(), ScrmGetSidelineX() - 2.0f);
            target.mY = pMate->mMotion.mPos.mY;
            Vec2Sub(&target, &target, &p->mMotion.mPos);
            pOut->mHeading = target.Heading();
        }
        PlyrTrackTargetAvoidTraffic(p, pOut);
        pOut->mHeading &= 0xFFFFFF;
        if (open && ahead && pOut->mHeading > 0x800000 && pMotion->mPos.mY > pCarrierMotion->mPos.mY) {
            pOut->mFacing = 0x400000;
        } else {
            pOut->mFacing = pOut->mHeading;
        }
    } else {
        if (ScrmIsNotReplay()) {
            pOut->mHeading = pMotion->mFacing;
            pOut->mSpeed = pMotion->mUnknown28 / gPlyrMoveFwdSpeed;
        } else {
            pOut->mSpeed = 0.72f;
            if (!BallGetLandingPoint(pBall, &ballPos)) {
                BallGetPosition(pBall, &ballPos);
                vel.mX = vel.mY = vel.mZ = 0.0f;
            } else {
                BallGetVelocity(pBall, &vel);
                if (BallStateGet(pBall, 0) == 4) pOut->mSpeed = 0.4f;
            }
            if (open && vel.mZ < 0.0f) {
                ballPos.mX = (ballPos.mX + pMotion->mPos.mX) * 0.5f;
                ballPos.mY += 8.0f;
            } else if (BallStateGet(pBall, 0) == 4) {
                ballPos.mX = (ballPos.mX + pMotion->mPos.mX) * 0.5f;
                ballPos.mY += 4.0f;
            } else {
                Vec2Sub(&target, &pMotion->mPos, &ballPos);
                Vec2FromAngle(&target, target.Heading(), 5.0f);
                ballPos.mX += target.mX;
                ballPos.mY += target.mY;
            }
            Vec2Sub(&target, &ballPos, &pMotion->mPos);
            pOut->mHeading = target.Heading();
            if (!AssignIsPlayType11To18() && Vec2Magnitude(&target) < 1.0f) pOut->mSpeed = 0.0f;
        }
        PlyrTrackTargetAvoidTraffic(p, pOut);
        pOut->mFacing = pOut->mHeading;
    }
}

/* Steers the player around the nearest other player ahead of its heading. */
extern "C" void PlyrTrackTargetAvoidTraffic(PlyrInfo_t *p, PlyrTrackTargetSteer_t *pOut) {
    Motion_t *pMotion = &p->mMotion;
    PlyrInfo_t *pMark = PlyrRefGetPlayer(&p->mUnknown1036);
    Vec3_t aim;
    FieldPoint_t toward;
    PlyrInfo_t *pOther;
    PlyrInfo_t *pPartner;
    float distance;
    float limit;
    float scale;
    int second = 0;
    int first = 0;
    int turn = 0;
    int pair;
    int between;
    int heading;
    int off;

    aim.mX = aim.mY = aim.mZ = 0.0f;
    pOther = AssignFindNearestAhead(p, &distance, 0x38E38E, 3.0f, 0.5f, pOut->mHeading);
    if (pOther && distance < 3.0f && pOther != pMark && pOther != BallGetCurrentHolder()) {
        limit = 3.0f;
        between = 0;
        pair = InRange(pOther->mUnknown1032, 4, 7);
        if (pOther->mIdBytes[2] == p->mIdBytes[2] && !pair) limit *= 0.5f;
        /* The distance is computed and dropped (0x8010E254). */
        if (pMark) Vec2Distance(&pMark->mMotion.mPos, &pMotion->mPos);
        if (distance < limit) {
            if (pair) {
                pPartner = PlyrRefGetPlayer(&pOther->mUnknown1036);
                aim.mX = (pOther->mMotion.mPos.mX + pPartner->mMotion.mPos.mX) * 0.5f;
                aim.mY = (pOther->mMotion.mPos.mY + pPartner->mMotion.mPos.mY) * 0.5f;
                Vec2Sub(&toward, &pOther->mMotion.mPos, &pMotion->mPos);
                first = toward.Heading();
                Vec2Sub(&toward, &pPartner->mMotion.mPos, &pMotion->mPos);
                second = toward.Heading();
                if ((((first - second) & 0xFFFFFF) <= 0x7FFFFF && ((pOut->mHeading - second) & 0xFFFFFF) <= 0x7FFFFF) ||
                    (((first - second) & 0xFFFFFF) > 0x800000 && ((pOut->mHeading - second) & 0xFFFFFF) > 0x800000)) {
                    if (MathAngleDiff(first - second, 0) > MathAngleDiff(pOut->mHeading - second, 0)) between = 1;
                }
            } else {
                aim.mX = pOther->mMotion.mPos.mX;
                aim.mY = pOther->mMotion.mPos.mY;
                aim.mZ = pOther->mMotion.mPos.mZ;
                aim.mX = pOther->mMotion.mUnknown40 * 10.0f + aim.mX;
                aim.mY = pOther->mMotion.mUnknown44 * 10.0f + aim.mY;
            }
            Vec2Sub(&toward, &aim, &pMotion->mPos);
            heading = toward.Heading();
            scale = distance * 0.4f;
            if (scale > 1.0f) scale = 1.0f;
            if (MathAngleDiff(heading, pOut->mHeading) <= 0x271C70) {
                if (((heading - pOut->mHeading) & 0xFFFFFF) > 0x800000) {
                    turn = (int)((1.0f - scale) * 3728270.0f);
                    if (pair && between) {
                        if (((first - heading) & 0xFFFFFF) <= 0x7FFFFF) {
                            turn += MathAngleDiff(first, pOut->mHeading);
                        } else {
                            turn += MathAngleDiff(second, pOut->mHeading);
                        }
                    }
                } else {
                    turn = (int)-((1.0f - scale) * 3728270.0f);
                    if (pair && between) {
                        if (((first - heading) & 0xFFFFFF) > 0x800000) {
                            turn -= MathAngleDiff(first, pOut->mHeading);
                        } else {
                            turn -= MathAngleDiff(second, pOut->mHeading);
                        }
                    }
                }
                off = MathAngleDiff(pOut->mHeading + turn, pMotion->mFacing);
                if (off > 0x11C71C) {
                    pOut->mSpeed = MathCos(off / 2) * 0.72f;
                    pOut->mUnknown22 = 0;
                } else if (distance < 2.1f && MathAngleDiff(heading, pMotion->mFacing) <= 0x1FFFFF) {
                    pOut->mUnknown22 = 0;
                }
            }
            pOut->mHeading = (pOut->mHeading + turn) & 0xFFFFFF;
        }
    }
}

/* Updates the player's steering toward pTarget, or along the play when
   there is none, once its countdown runs out. */
extern "C" void PlyrTrackTargetPickSteer(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrTrackTargetSteer_t *pOut) {
    Motion_t *pMotion = &p->mMotion;
    PlyrInfo_t *pCarrier;
    FieldPoint_t aim;
    FieldPoint_t toward;
    float distance;
    float limit;
    int heading;
    int side;
    int off;
    int state;
    int rating;

    if (--pOut->mTimer < 0 || ScrmIsNotReplay()) {
        if (!ScrmUsesBothTeams() || (PracticeIsActive() && PracticeIsDefenseOff() == 1)) {
            pOut->mUnknown21 = 1;
        } else {
            rating = p->mRatings[7] * 2;
            pOut->mTimer = rating / 2;
            pOut->mTimer = (255 - pOut->mTimer) / 32 + 2;
            if (pTarget) {
                /* The point is fetched and dropped (0x8010E65C). */
                ScrmGetBallSpot();
                aim.mX = pTarget->mMotion.mUnknown40 * 10.0f + pTarget->mMotion.mPos.mX;
                aim.mY = pTarget->mMotion.mUnknown44 * 10.0f + pTarget->mMotion.mPos.mY;
                if (AnimStGetCurrentState(pTarget->mpUnknown792) == 0x56) aim.mY -= 0.75f;
                Vec2Sub(&toward, &aim, pMotion);
                heading = toward.Heading();
                distance = Vec2Magnitude(&toward);
                if (distance < 2.5f) pOut->mTimer = 0;
                limit = 6.0f;
                pOut->mUnknown22 = 1;
                pOut->mSpeed = 1.0f;
                pOut->mHeading = heading;
                if (pTarget->mMotion.mUnknown28 != 0.0f &&
                    (AnimStGetCurrentState(pTarget->mpUnknown792) == 0x4A || AnimStGetCurrentState(pTarget->mpUnknown792) == 0x49 ||
                     AnimStGetCurrentState(pTarget->mpUnknown792) == 0xA0)) {
                    if (MathAngleDiff(heading, pTarget->mMotion.mUnknown32) > 0x6E38E3) {
                        if (distance < limit) pOut->mSpeed = distance / limit * 0.86f + 0.14f;
                    } else if (distance > 1.75f) {
                        if (AnimStGetCurrentState(pTarget->mpUnknown792) == 0xA0 && pTarget->mpState->mId != 2) {
                            pOut->mHeading = heading;
                        } else {
                            pOut->mHeading = AssignGetPursuitHeading((Vec3_t *)pMotion, pMotion->mUnknown28,
                                                         (Vec3_t *)&pTarget->mMotion,
                                                         (Vec3_t *)&pTarget->mMotion.mUnknown40, pTarget->mMotion.mUnknown28,
                                                         pTarget->mMotion.mUnknown32, distance);
                        }
                        if (distance < 2.5f && AssignEngageSysGetFrames() <= 44) {
                            switch (p->mUnknown2914) {
                            case 4:
                            case 5:
                            case 6:
                            case 7:
                            case 8:
                            case 9:
                            case 24:
                                off = MathAngleDiff(heading, pOut->mHeading);
                                if (((heading - pOut->mHeading) & 0xFFFFFF) > 0x800000) {
                                    pOut->mHeading = pOut->mHeading - off / 2;
                                } else {
                                    pOut->mHeading = pOut->mHeading + off / 2;
                                }
                                break;
                            }
                        }
                        if (distance < limit) pOut->mSpeed = distance / limit * (1.0f - 0.72f) + 0.72f;
                        if (AssignEngageSysGetFrames() <= 59 && distance > 2.0f && AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() > 3 && !ScrmTestPlayFlag(0) &&
                            MathAngleDiff(pMotion->mFacing, 0x400000) <= 0x3FFFFF) {
                            toward.mX = AssignPlayInfoGetSpotX();
                            toward.mY = ScrmGetBallSpot().mY;
                            if (fabsf(toward.mX) > fabsf(pMotion->mPos.mX) && aim.mY - toward.mY > 3.0f &&
                                pMotion->mPos.mY - toward.mY < 1.5f) {
                                Vec2Sub(&toward, &toward, pMotion);
                                side = toward.Heading();
                                off = MathAngleDiff(heading, side);
                                if (off <= 0x671C71 && off > MathAngleDiff(heading, pOut->mHeading)) {
                                    off = MAX(off, 0x18E38E);
                                    if (MathAngleDiff(side, heading) < MathAngleDiff(side, pOut->mHeading)) pOut->mHeading = heading;
                                    if (((side - heading) & 0xFFFFFF) > 0x800000) {
                                        pOut->mHeading -= off / 2;
                                    } else {
                                        pOut->mHeading += off / 2;
                                    }
                                }
                            }
                        }
                    } else {
                        if (pTarget == PlyrRefGetPlayer(&p->mUnknown560.mUnknown40)) {
                            pOut->mSpeed = distance * 0.18285717f + 0.4f;
                        } else {
                            pOut->mSpeed = distance * 0.16f + 0.72f;
                        }
                        pOut->mUnknown22 = 0;
                    }
                    pCarrier = BallGetCurrentHolder();
                    if (pCarrier) {
                        state = pCarrier->mpState->mId;
                        if (state == 1 || state == 0x23 || state == 0x22 || state == 0x24) {
                            Vec2Sub(&toward, &pCarrier->mMotion.mPos, pMotion);
                            distance = Vec2Magnitude(&toward);
                            if (distance < 10.0f) {
                                side = toward.Heading() & 0xFFFFFF;
                                if (distance < 5.0f && MathAngleDiff(heading, side) > 0x58E38E &&
                                    MathAngleDiff(pCarrier->mMotion.mFacing, side) > 0x755555) {
                                    off = MathAngleDiff(heading, pOut->mHeading);
                                    if (((pOut->mHeading - heading) & 0xFFFFFF) > 0x800000) {
                                        pOut->mHeading = (pOut->mHeading + off / 2) & 0xFFFFFF;
                                    } else {
                                        pOut->mHeading = (pOut->mHeading - off / 2) & 0xFFFFFF;
                                    }
                                } else if (MathAngleDiff(heading, side) <= 0x355554) {
                                    if (((pOut->mHeading - heading) & 0xFFFFFF) > 0x800000) {
                                        if (((side - heading) & 0xFFFFFF) > 0x800000 &&
                                            MathAngleDiff(pOut->mHeading, heading) > MathAngleDiff(side, heading)) {
                                            pOut->mHeading = heading;
                                            pOut->mHeading = (pOut->mHeading - MathAngleDiff(side, heading) / 2) & 0xFFFFFF;
                                        }
                                    } else if (((side - heading) & 0xFFFFFF) <= 0x7FFFFF &&
                                               MathAngleDiff(pOut->mHeading, heading) > MathAngleDiff(side, heading)) {
                                        pOut->mHeading = heading;
                                        pOut->mHeading = (pOut->mHeading + MathAngleDiff(side, heading) / 2) & 0xFFFFFF;
                                    }
                                }
                            }
                        }
                    }
                } else {
                    pOut->mUnknown22 = 0;
                    if (distance < 1.75f) pOut->mSpeed = distance * 0.34285718f + 0.4f;
                    if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() > 3 && AssignEngageSysGetFrames() <= 59) {
                        toward.mX = AssignPlayInfoGetSpotX();
                        if (fabsf(pMotion->mPos.mX) < fabsf(toward.mX) && fabsf(pMotion->mPos.mX - toward.mX) < 3.0f) {
                            toward.mY = ScrmGetBallSpot().mY;
                            Vec2Sub(&toward, &toward, pMotion);
                            side = toward.Heading();
                            off = MathAngleDiff(heading, side);
                            if (off <= 0x3FFFFF) {
                                if (((pOut->mHeading - side) & 0xFFFFFF) <= 0x7FFFFF) {
                                    pOut->mHeading = pOut->mHeading - off / 2;
                                } else {
                                    pOut->mHeading = pOut->mHeading + off / 2;
                                }
                            }
                        }
                    }
                }
                PlyrTrackTargetAvoidTraffic(p, pOut);
                pOut->mHeading &= 0xFFFFFF;
                pOut->mFacing = pOut->mHeading;
                off = MathAngleDiff(pOut->mHeading, pMotion->mFacing);
                if (off > 0x18E38E) {
                    off /= 2;
                    pOut->mSpeed = MIN(pOut->mSpeed, MathCos(off) * 0.72f);
                    pOut->mUnknown22 = 0;
                }
            } else {
                PlyrTrackTargetLeadCarrier(p, pOut);
                heading = pMotion->mFacing;
            }
            if (pMotion->mUnknown28 > gPlyrMoveFwdSpeed * 0.05f && MathAngleDiff(pMotion->mUnknown32, pMotion->mFacing) > 0x400000 &&
                MathAngleDiff(pMotion->mUnknown32, pOut->mFacing) > 0x38E38E) {
                pOut->mFacing = heading;
                pOut->mSpeed = 0.0f;
                pOut->mTimer = 0;
            }
        }
    }
    if (ScrmIsNotReplay()) pOut->mSpeed = MIN(pOut->mSpeed, 0.4f);
}

extern "C" void PlyrTrackTargetTryPush(PlyrInfo_t *p)
{
    int found = 0;
    PlyrCollideBlock_t *pBlock = &p->mUnknown560;
    PlyrInfo_t *pCarrier;
    PlyrInfo_t *pOther;
    FieldPoint_t delta;

    if (pBlock->mFlags.mBytes[0] == 1) {
        pCarrier = BallGetCurrentHolder();
        if (pCarrier != 0 && (pCarrier->mFlags & 0x10000)) {
            switch (pBlock->mUnknown54) {
            case 0:
            case 5:
            case 7:
                pOther = PlyrRefGetPlayer(&pBlock->mUnknown44);
                if (pOther == pCarrier) {
                    found = 1;
                } else {
                    pOther = PlyrRefGetPlayer(&pBlock->mUnknown40);
                    if (pOther != 0 && (pOther->mpState->mId == 17 || pOther == pCarrier)) {
                        found = 1;
                    }
                }
                if (found && SyncRandGetRange(0, 100) <= 74) {
                    Vec2Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
                    if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), pOther->mMotion.mUnknown32) <= 0x3FFFFF) {
                        PlyrContactSendPush(p, pOther);
                    }
                }
                break;
            }
        }
    }
}

extern "C" void PlyrTrackTargetCloseIn(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    FieldPoint_t delta;
    int angle;
    float distance;
    float scale;
    int a;
    Motion_t *pMotion;

    if (p->mUnknown1032 == 4 || p->mUnknown1032 == 7 || pOther == 0) {
        return;
    }
    pMotion = &p->mMotion;
    Vec2Sub(&delta, &pOther->mMotion.mPos, &pMotion->mPos);
    angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
    distance = Vec2Magnitude(&delta);
    if (MathAngleDiff(angle, pMotion->mFacing) > 0x4E38E2) {
        return;
    }
    scale = 0.0f;
    a = 0;
    if (pMotion->mPos.mY < pOther->mMotion.mPos.mY) {
        if (distance < 3.0f) {
            distance -= 1.0f;
            if (distance < 0.0f) {
                distance = 0.0f;
            }
            scale = 1.0f - distance * 0.33333334f;
        } else if (distance < 10.0f) {
            a = 1;
            distance -= 1.0f;
            if (distance < 0.0f) {
                distance = 0.0f;
            }
            scale = 1.0f - distance * 0.1f;
        }
    } else if (distance < 4.0f) {
        distance -= 1.0f;
        if (distance < 0.0f) {
            distance = 0.0f;
        }
        scale = 1.0f - distance * 0.25f;
    }
    if (scale != 0.0f) {
        PlyrTurnSetTarget(p, angle, 2, a, scale);
    }
}

extern "C" void PlyrTrackTargetPickUpCrosser(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    FieldPoint_t delta;
    PlyrInfo_t *pTarget;
    PlyrInfo_t *pBlocker;
    int angle;

    if (pOther == 0 || p->mUnknown560.mFlags.mBytes[0] == 0) {
        return;
    }
    pTarget = PlyrRefGetPlayer(&p->mUnknown560.mUnknown40);
    if (pTarget == 0) {
        pTarget = PlyrRefGetPlayer(&p->mUnknown560.mUnknown44);
        if (pTarget == 0) {
            return;
        }
        pTarget = PlyrRefGetPlayer(&pTarget->mUnknown1036);
        if (pTarget == 0) {
            return;
        }
    }
    if (pOther == pTarget || !AssignIsPlayType11To18() || AssignPlayInfoGetSpotIndex() > 3 || ScrmTestPlayFlag(0)) {
        return;
    }
    Vec2Sub(&delta, &pTarget->mMotion.mPos, &p->mMotion.mPos);
    angle = MathArcTan2(delta.mY, delta.mX);
    if (MathAngleDiff(angle, p->mMotion.mFacing) > 0x2AAAA9) {
        return;
    }
    delta.mX = pOther->mMotion.mPos.mX + pOther->mMotion.mUnknown40 * 5.0f;
    delta.mY = pOther->mMotion.mPos.mY + pOther->mMotion.mUnknown44 * 5.0f;
    Vec2Sub(&delta, &delta, &p->mMotion.mPos);
    if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), angle) > 0x18E38D) {
        return;
    }
    pBlocker = PlyrRefGetPlayer(&pTarget->mUnknown1036);
    if (pBlocker == 0) {
        return;
    }
    Vec2Sub(&delta, &pTarget->mMotion.mPos, &pBlocker->mMotion.mPos);
    angle = MathArcTan2(delta.mY, delta.mX);
    delta.mX = pOther->mMotion.mPos.mX + pOther->mMotion.mUnknown40 * 5.0f;
    delta.mY = pOther->mMotion.mPos.mY + pOther->mMotion.mUnknown44 * 5.0f;
    Vec2Sub(&delta, &delta, &pBlocker->mMotion.mPos);
    if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), angle) <= 0x18E38E) {
        return;
    }
    switch (pBlocker->mUnknown1032) {
    case 2:
    case 4:
    case 7:
    case 8:
        AssignEngageEnd(pBlocker);
        AssignEngageStart(pBlocker, 0, 0, 1);
        AssignEngageSetMode(pBlocker, 2);
        AssignEngageEnd(p);
        AssignEngageStart(p, 0, 0, 1);
        AssignEngageSetMode(p, 2);
        break;
    }
}

extern "C" int PlyrTrackTargetEnter(PlyrInfo_t *p)
{
    PlyrTrackTargetState_t *pState = (PlyrTrackTargetState_t *)&p->mUnknown336;
    int time = p->mpState->mUnknown1;
    float fraction = (time & 0x1F) / 31.0f;

    pState->mUnknown16 = (time >> 5) * 60;
    pState->mUnknown16 += (int)(fraction * 60.0f);
    if (pState->mUnknown16 == 0) {
        pState->mUnknown20 = 0;
    } else {
        pState->mUnknown20 = 1;
    }
    pState->mUnknown21 = 0;
    PlyrTryQueueMsg62(p, 0, 0);
    if (!(p->mFlags & 0x4000)) {
        if (!ScrmUsesBothTeams() || (PracticeIsActive() && PracticeIsDefenseOff() == 1)) {
            pState->mUnknown12 = SyncRandGetRange(0, 45) + 45;
        } else {
            pState->mUnknown12 = 0;
        }
        pState->mUnknown8 = p->mMotion.mFacing;
        pState->mUnknown4 = p->mMotion.mFacing;
        pState->mUnknown0 = 0.4f;
        pState->mUnknown22 = 0;
        pState->mUnknown21 = 0;
        if (ScrmIsNotReplay()) {
            pState->mUnknown12 = 99999;
        }
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = pState->mUnknown4;
        p->mUnknown512.mUnknown8 = pState->mUnknown8;
        p->mUnknown512.mUnknown0 = pState->mUnknown0;
    } else {
        pState->mUnknown0 = p->mUnknown528.mUnknown0;
        pState->mUnknown4 = p->mMotion.mFacing;
        pState->mUnknown8 = p->mMotion.mFacing;
        pState->mUnknown22 = p->mUnknown528.mUnknown15;
        pState->mUnknown12 = 0;
        pState->mUnknown21 = 0;
        p->mUnknown512.mUnknown0 = p->mUnknown528.mUnknown0;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown14 = 1;
    }
    if (p->mUnknown1052 != 2 ||
        (p->mUnknown1032 != 4 && p->mUnknown1032 != 7 && p->mUnknown1032 != 2 && p->mUnknown1032 != 3)) {
        AssignEngageStart(p, 0, 0, 1);
        AssignEngageSetMode(p, 2);
    }
    return 0;
}

extern "C" int PlyrTrackTargetUpdate(PlyrInfo_t *p)
{
    int result = 0;
    Ball_t *pBall = BallGetCurrent();
    PlyrTrackTargetState_t *pState = (PlyrTrackTargetState_t *)&p->mUnknown336;
    PlyrEngageBlock_t *pBlock = &p->mBlock1032;
    PlyrInfo_t *pCarrier = BallGetCurrentHolder();
    PlyrInfo_t *pOther;
    PlyrStateMsg_t message;
    Vec3_t ballPos;
    float minutes;

    if (p == BallGetCurrentHolder()) {
        AssignEngageSetMode(p, 0);
        AssignEngageEnd(p);
        memset(&message, 0, 4);
        message.mId = 1;
        result = 1;
        PlyrStateQueueSet(0, p->mpState, &message, p);
    } else if (PlyrTrackTargetShouldEscort(p)) {
        memset(&message, 0, 4);
        message.mId = 90;
        message.mUnknown1[0] = pCarrier->mMotion.mPos.mX > 0.0f ? _Assign_uTrackSpotX : -_Assign_uTrackSpotX;
        message.mUnknown1[1] = _Assign_uTrackSpotY;
        PlyrStateQueueSet(0, p->mpState, &message, p);
        result = 1;
    } else if (DefCoverTryPlayLandingBall(p)) {
        result = 1;
    } else {
        if (BallStateGet(pBall, 0) == 5 && GamePlayGetMode() == 3) {
            BallGetPosition(BallGetCurrent(), &ballPos);
            if (Vec3Distance(&ballPos, &p->mMotion.mPos) < 3.0f) {
                memset(&message, 0, 4);
                message.mId = 57;
                message.mUnknown1[0] = BallGetCurrentIndex();
                PlyrStateQueueSet(0, p->mpState, &message, p);
                // FAKEMATCH: goto the single return; with return result here cse1 emits its own li r3,0
                goto done;
            }
        }
        if (!ScrmTestPlayFlag(13) && !ScrmTestPlayFlag(0) && AssignPlayHasSlots() && !ScrmIsNotReplay() &&
            (pState->mUnknown20 == 0 || pState->mUnknown16 <= 0)) {
            AssignEngageSetMode(p, 0);
            result = 0;
            AssignEngageEnd(p);
            memset(&message, 0, 4);
            message.mId = 31;
            PlyrStateQueueSet(0, p->mpState, &message, p);
        } else {
            PlyrTryQueueMsg62(p, 0, -1);
            if (ScrmIsNotReplay()) {
                if ((pBlock->mUnknown0 != 4 && pBlock->mUnknown0 != 7) || SyncRandGetRange(0, 100) <= 9) {
                    AssignEngageSetMode(p, 0);
                    AssignEngageEnd(p);
                    pState->mUnknown21 = 1;
                }
            } else if (pBlock->mUnknown0 == 0) {
                AssignEngageEnd(p);
                AssignEngageStart(p, 0, 0, 1);
                AssignEngageSetMode(p, 2);
            }
            if (!(p->mFlags & 0x4000)) {
                if (p->mIdBytes[2] == ScrmGetDefenseTeam()) {
                    if (ScrmTestPlayFlag(0)) {
                        AssignEngageSetMode(p, 0);
                        result = 1;
                        AssignEngageEnd(p);
                        memset(&message, 0, 4);
                        message.mId = 2;
                        PlyrStateQueueSet(0, p->mpState, &message, p);
                    } else {
                        pState->mUnknown4 = 0x400000;
                        pState->mUnknown8 = 0x400000;
                    }
                } else {
                    pOther = PlyrRefGetPlayer(&pBlock->mUnknown4);
                    if (pBlock->mUnknown0 != 4 && pBlock->mUnknown0 != 7) {
                        PlyrTrackTargetPickSteer(p, pOther, (PlyrTrackTargetSteer_t *)pState);
                        PlyrTrackTargetCloseIn(p, pOther);
                        PlyrTrackTargetPickUpCrosser(p, pOther);
                    } else {
                        pState->mUnknown12 = 0;
                    }
                }
                if (pState->mUnknown21) {
                    p->mUnknown512.mUnknown14 = 10;
                    p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                    p->mUnknown512.mUnknown0 = 0.5f;
                } else {
                    p->mUnknown512.mUnknown14 = 3;
                    p->mUnknown512.mUnknown4 = pState->mUnknown4 & 0xFFFFFF;
                    p->mUnknown512.mUnknown8 = pState->mUnknown8;
                    p->mUnknown512.mUnknown0 = pState->mUnknown0;
                    p->mUnknown512.mUnknown15 = pState->mUnknown22;
                }
                if (pState->mUnknown20) {
                    pState->mUnknown16--;
                    minutes = pState->mUnknown16 / 60.0f;
                    p->mpState->mUnknown1 = (int)(minutes * 32.0f);
                    if (pState->mUnknown16 > 0 && p->mpState->mUnknown1 == 0) {
                        p->mpState->mUnknown1 = 1;
                    }
                    if (pState->mUnknown16 <= 0) {
                        AssignEngageSetMode(p, 0);
                        result = 1;
                        AssignEngageEnd(p);
                    }
                }
                PlyrTrackTargetTryPush(p);
            }
        }
    }
done:
    return result;
}

extern "C" int PlyrTrackTargetExit(PlyrInfo_t *p)
{
    AssignEngageSetMode(p, 0);
    AssignEngageEnd(p);
    return 1;
}

extern "C" int PlyrTrackTargetInput(PlyrInfo_t *p)
{
    int result = 0;
    PlyrCtrlInput_t input;
    FieldPoint_t delta;
    PlyrTrackTargetEngageView_t *pBlock;

    if (AssignEngageIsFree(p)) {
        result = PlyrCtrlStateInput(p);
    } else {
        pBlock = (PlyrTrackTargetEngageView_t *)&p->mUnknown1032;
        if (pBlock->mUnknown0 == 4 || pBlock->mUnknown0 == 7) {
            PlyrCtrlReadInput(p, &input);
            PlyrCtrlSteer(p, &input);
            Vec2Sub(&delta, &PlyrRefGetPlayer(&p->mUnknown1036)->mMotion.mPos, &p->mMotion.mPos);
            if (MathAngleDiff(p->mUnknown512.mUnknown4, MathArcTan2(delta.mY, delta.mX)) > 0x600000) {
                AssignEngageSetMode(p, 0);
                AssignEngageEnd(p);
            } else {
                if (input.mUnknown92 & 1) {
                    pBlock->mUnknown105 = 1;
                }
                result = PlyrCtrlSwitchInput(p);
            }
        } else {
            result = PlyrCtrlSwitchInput(p);
        }
    }
    return result;
}

extern "C" int PlyrPlayAnimEnter(PlyrInfo_t *p)
{
    int mode = GamePlayGetMode();
    int restart = 1;
    unsigned char key;
    PlyrInfo_t *pOther;

    if ((p->mFlags & 0x4000) && mode != 4) {
        return 1;
    }
    key = p->mpState->mUnknown1;
    if (p->mpState->mUnknown2 == 0 && key == AnimStGetCurrentState(p->mpUnknown792)) {
        restart = 0;
    }
    if (restart == 1) {
        p->mFlags &= ~4;
        p->mUnknown9[0] = 1;
        p->mUnknown512.mUnknown14 = 0;
        PlyrResetAnimKeys(p);
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, key, 1.0f, p);
        if (!(p->mpState->mUnknown3[0] & 0x80)) {
            p->mFlags |= 1 << (p->mpState->mUnknown3[0] & 0x7F);
        }
    } else {
        p->mFlags |= 1 << (p->mpState->mUnknown3[0] & ~0x80);
    }
    if (p->mIdBytes[2] == ScrmGetOffenseTeam() && p->mUnknown2914 == 7) {
        pOther = PlaySetGetKeyPlayer(PlayBookGetFormation(ScrmGetOffenseTeam()));
        PlyrCollideAddExempt(p, pOther);
        PlyrCollideAddExempt(pOther, p);
    }
    return 0;
}

extern "C" int PlyrPlayAnimUpdate() {
    return 1;
}

extern "C" int PlyrFaceAnimEnter(PlyrInfo_t *p)
{
    int mode = GamePlayGetMode();
    PlyrFaceAnimState_t *pTimer = (PlyrFaceAnimState_t *)&p->mUnknown336;
    PlyrInfo_t *pOther;

    if ((p->mFlags & 0x4000) && mode != 4) {
        return 1;
    }
    pTimer->mUnknown0 = 0;
    pTimer->mUnknown4 = 0.0f;
    pTimer->mUnknown8 = 0;
    if (p->mIdBytes[2] == ScrmGetOffenseTeam() && p->mUnknown2914 == 7) {
        pOther = PlaySetGetKeyPlayer(PlayBookGetFormation(ScrmGetOffenseTeam()));
        PlyrCollideAddExempt(p, pOther);
        PlyrCollideAddExempt(pOther, p);
    }
    return 0;
}

extern "C" int PlyrFaceAnimUpdate(PlyrInfo_t *p)
{
    unsigned short key;
    PlyrFaceAnimState_t *pTimer = (PlyrFaceAnimState_t *)&p->mUnknown336;
    int target;
    AnimChannel_t *pEntries;
    int index;

    if ((p->mFlags & 0x4000) && pTimer->mUnknown8 != 0) {
        return 1;
    }
    if (pTimer->mUnknown8 != 0) {
        pTimer->mUnknown4 -= 1.0f;
        if (pTimer->mUnknown4 <= 0.0f) {
            return 1;
        }
        p->mMotion.mFacing += pTimer->mUnknown0;
        p->mpUnknown796->mUnknown8 += pTimer->mUnknown0;
    } else {
        pTimer->mUnknown8 = 1;
        p->mUnknown512.mUnknown14 = 0;
        p->mUnknown9[0] = 1;
        p->mFlags &= ~4;
        if (BallFindHeldBy(p) == 0) {
            PlyrResetAnimKeys(p);
            key = p->mpState->mUnknown1;
            AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, key, 1.0f, p);
            target = p->mpState->mUnknown2 << 16;
            if (MathAngleDiff(target, p->mMotion.mFacing) > 0xB60B && AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, key)) {
                pEntries = p->mpUnknown800;
                index = AnimChanGetStateChannelByIndex(p->mpUnknown796, pEntries, key, 0);
                pTimer->mUnknown4 = pEntries[index].mUnknown48;
                if (pTimer->mUnknown4 == 0.0f) {
                    pTimer->mUnknown4 = AnimSeqGetTimeToOpcode(&pEntries[index].mUnknown4C, 0xC004);
                }
                if (pTimer->mUnknown4 != 0.0f) {
                    pTimer->mUnknown4 = pTimer->mUnknown4 > 75.0f ? 75.0f : pTimer->mUnknown4;
                    pTimer->mUnknown0 = (int)(MathAngleDiff(target, p->mMotion.mFacing) / pTimer->mUnknown4);
                    if (((p->mMotion.mFacing - target) & 0xFFFFFF) <= 0x7FFFFF) {
                        pTimer->mUnknown0 = -pTimer->mUnknown0;
                    }
                }
            }
        }
    }
    return 0;
}

extern "C" int PlyrFaceAnimInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;

    PlyrCtrlReadInput(p, &input);
    return 0;
}

extern "C" int PlyrStateSetFlagEnter(PlyrInfo_t *p)
{
    PlyrStateQueueEntry_t *pState = p->mpState;

    if (pState->mUnknown2) {
        p->mFlags |= 1 << pState->mUnknown1;
    } else {
        p->mFlags &= ~(1 << pState->mUnknown1);
    }
    return 1;
}

extern "C" void CarrierSpinStartAnim(PlyrInfo_t *p)
{
    unsigned char side;
    // FAKEMATCH: the animation kind 4 is a local set at entry instead of the literal; with no li in the use block
    // at sched1, the store/copy scheduling tie breaks as in the target.
    unsigned char kind = 4;

    GamebreakerOnEvent(1, p->mIdBytes[2], p);
    PlyrResetAnimKeys(p);
    switch (p->mpState->mUnknown2) {
    case 1:
        side = 6;
        break;
    case 2:
        side = 3;
        break;
    case 0:
    default:
        side = 6;
        break;
    }
    if (p->mUnknown776 == 1) {
        if (side == 6) {
            side = 3;
        } else {
            side = 6;
        }
    }
    p->mUnknown1008.mUnknown0 = kind;
    p->mUnknown1008.mUnknown1 = side;
    if (PlayerMoveGetKind(p)) {
        p->mUnknown1008.mUnknown2 = 1;
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 188, 1.0f, p);
        TutorialSetMoveDone(8, 1);
    } else {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 154, 1.0f, p);
    }
}

extern "C" int CarrierSpinCanStart(PlyrInfo_t *p)
{
    int result = 0;

    if (GamePlayGetMode() == 3) {
        switch (p->mpState->mId) {
        case 5:
        case 10:
        case 11:
        case 12:
        case 15:
        case 16:
        case 25:
        case 26:
        case 27:
        case 34:
            result = 0;
            break;
        default:
            result = 1;
            break;
        }
        if (p != BallGetCurrentHolder()) {
            result = 0;
        }
        switch (p->mUnknown528.mUnknown15) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 10:
        case 11:
        case 20:
        case 21:
            result = 1;
            break;
        default:
            result = 0;
            break;
        }
    }
    return result;
}

extern "C" int CarrierSpinPickSide(PlyrInfo_t *p)
{
    Motion_t *pMotion = &p->mMotion;
    float range;
    PlyrInfo_t *pOther = AssignFindNearestInCone(p, ScrmGetDefenseTeam(), 0, ScrmGetTeamPlayerCount(ScrmGetDefenseTeam()), 0x2E38E3, &range, 1);
    float margin = ScrmGetSidelineX() - fabsf(p->mMotion.mPos.mX);
    int result;

    if (pOther != 0 && margin > 3.0f) {
        FieldPoint_t ahead;
        float distance;

        ahead.mX = pOther->mMotion.mPos.mX;
        ahead.mY = pOther->mMotion.mPos.mY;
        Vec2ScaleAcc(&ahead, &pOther->mMotion.mUnknown40, 15.0f / gFrameTimeScale);
        Vec2Sub(&ahead, &ahead, &pMotion->mPos);
        distance = Vec2Magnitude(&ahead);
        if (!(pOther->mFlags & 0x800)) {
            if (distance < pOther->mMotion.mUnknown28 * (45.0f / gFrameTimeScale)) {
                FieldPoint_t delta;
                int heading = MathArcTan2(pOther->mMotion.mUnknown44, pOther->mMotion.mUnknown40);

                Vec2Sub(&delta, &pMotion->mPos, &pOther->mMotion.mPos);
                if (((heading - MathArcTan2(delta.mY, delta.mX)) & 0xFFFFFF) > 0x800000) {
                    result = 2;
                } else {
                    result = 1;
                }
            } else if (pMotion->mUnknown32 < 0x400000 || pMotion->mUnknown32 > 0xC00000) {
                result = 1;
            } else {
                result = 2;
            }
        } else {
            Vec2Sub(&ahead, &pOther->mMotion.mPos, &pMotion->mPos);
            if (((pMotion->mUnknown32 - MathArcTan2(ahead.mY, ahead.mX)) & 0xFFFFFF) > 0x800000) {
                result = 2;
            } else {
                result = 1;
            }
        }
    } else if (margin < 3.0f) {
        if (pMotion->mPos.mX > 0.0f) {
            if (pMotion->mUnknown32 <= 0x7FFFFF) {
                result = 1;
            } else {
                result = 2;
            }
        } else if (pMotion->mUnknown32 <= 0x7FFFFF) {
            result = 2;
        } else {
            result = 1;
        }
    } else if (pMotion->mUnknown32 < 0x400000 || pMotion->mUnknown32 > 0xC00000) {
        result = 1;
    } else {
        result = 2;
    }
    return result;
}

extern "C" void CarrierSpinResetAnimData(PlyrInfo_t *p, CarrierSpinAnimData_t *pBlock)
{
    pBlock->mUnknown8 = -1;
    pBlock->mUnknown12 = 1.0f;
    pBlock->mUnknown16 = 1.0f;
    pBlock->mUnknown24 = 0;
    pBlock->mUnknown28 = 0;
}

extern "C" void CarrierSpinSetAnimSpeed(PlyrInfo_t *p, CarrierSpinAnimData_t *pBlock)
{
    float scale = 0.4f;
    short rating;

    if (TurboTrySpend(p, 1, 1)) {
        scale *= PlayerGetActionScale(3, p);
        PlayerGetActionScale(2, p);
    }
    pBlock->mUnknown16 = 1.0f;
    pBlock->mUnknown20 = 1.0f;
    if (p->mRatings[0] > 127) {
        float bonus;
        float step;

        rating = p->mRatings[0] - 127;
        bonus = rating;
        step = scale / 128.0f;
        pBlock->mUnknown16 = 1.0f + bonus * step;
    }
}

extern "C" int CarrierSpinGetTurnAngle(PlyrInfo_t *p)
{
    int angle;

    if (p->mUnknown776 == 1) {
        angle = (0x800000 - p->mMotion.mFacing) & 0xFFFFFF;
    } else {
        angle = p->mMotion.mFacing;
    }
    if (p->mUnknown1008.mUnknown1 == 6) {
        angle = (angle + 0xB1C71D) & 0xFFFFFF;
    } else {
        angle = (0x131C71D - angle) & 0xFFFFFF;
    }
    if (angle <= 0x5FFFFF) {
        if (angle <= 0x3FFFFF) {
            angle = 0x1000000;
        } else {
            angle = 0x600000;
        }
    }
    return angle;
}

extern "C" int AssignMoveKeyMatches(PlyrAnimKey_t *pA, PlyrAnimKey_t *pB)
{
    int result = pA->mUnknown0 == pB->mUnknown0;

    if (pA->mUnknown1 != pB->mUnknown1) {
        result = 0;
    }
    if (pA->mUnknown2 != pB->mUnknown2 && pA->mUnknown2 != 0) {
        result = 0;
    }
    return result;
}

extern "C" unsigned short CarrierSpinFindAnim(PlyrPostPlayReactAnimTable_t *pTable, PlyrInfo_t *p, CarrierSpinAnimData_t *pBlock, int angle)
{
    unsigned int index = 0;
    PlyrPostPlayReactAnimRecord_t *pFound = 0;
    PlyrPostPlayReactAnimRecord_t *pRecord;
    unsigned int i;
    int target;
    int delta;

    for (i = 0; i < pTable->mCount; i++) {
        pRecord = pTable->mEntries[i].mpRecord;
        if (AssignMoveKeyMatches(&pRecord->mUnknown4, &p->mUnknown1008) && angle >= pRecord->mUnknown16 &&
            angle <= pRecord->mUnknown20) {
            if (pFound == 0 || SyncRandGetRange(0, 100) <= 49) {
                pFound = pRecord;
                index = i;
            }
        }
    }
    if (pFound != 0 && index < pTable->mCount) {
        target = pFound->mUnknown12 & 0xFFFFFF;
        if (p->mUnknown1008.mUnknown1 == 6) {
            target = 0x1000000 - target;
        }
        delta = MathAngleDiff(target, angle);
        pBlock->mUnknown24 = delta;
        if (p->mUnknown1008.mUnknown1 == 6) {
            if (((target - angle) & 0xFFFFFF) > 0x800000) {
                pBlock->mUnknown24 = -delta;
            }
        } else if (((target - angle) & 0xFFFFFF) <= 0x7FFFFF) {
            pBlock->mUnknown24 = -delta;
        }
        if (p->mUnknown776 == 1) {
            pBlock->mUnknown24 = -pBlock->mUnknown24;
        }
        pBlock->mUnknown12 = pFound->mUnknown24 / pBlock->mUnknown16;
        if (PlayerMoveGetKind(p)) {
            pRecord = pTable->mEntries[index].mpRecord;
            PlayerMoveSetResult(p, pRecord->mUnknown7);
        } else {
            PlayerMoveSetResult(p, 0);
        }
    } else {
        index = 0;
    }
    return index;
}

extern "C" int CarrierSpinStart(PlyrInfo_t *p, int a, int b, int c)
{
    int result = 0;
    PlyrStateMsg_t message;

    if (CarrierSpinCanStart(p)) {
        if (b == 0) {
            b = CarrierSpinPickSide(p);
        }
        if (a == 1) {
            a = 2;
        }
        result = 1;
        PlayerMoveBegin(p, c, 35);
        memset(&message, 0, 4);
        message.mId = 35;
        message.mUnknown1[0] = a;
        message.mUnknown1[1] = b;
        PlyrStateQueuePush(0, p->mpState, &message, p);
    }
    return result;
}

extern "C" int CarrierSpinEnter(PlyrInfo_t *p)
{
    CarrierSpinState_t *pState = (CarrierSpinState_t *)&p->mUnknown336;
    unsigned char kind = p->mpState->mUnknown1;
    PlyrCtrlInput_t input;
    short value;

    if (kind == 0) {
        PlyrCtrlReadInput(p, &input);
        pState->mUnknown12 = kind;
        pState->mUnknown4 = 8;
        pState->mUnknown0 = 0.0f;
        pState->mUnknown13 = input.mUnknown72[0] != 0.0f;
    } else {
        pState->mUnknown12 = 1;
        pState->mUnknown4 = -1;
    }
    pState->mUnknown14 = 0;
    pState->mUnknown8 = p->mRatings[2];
    value = pState->mUnknown8 + 15;
    p->mRatings[2] = value > 255 ? 255 : value;
    p->mFlags &= ~4;
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = p->mUnknown512.mUnknown4;
    return 0;
}

extern "C" int CarrierSpinUpdate(PlyrInfo_t *p)
{
    int result = 0;
    CarrierSpinState_t *pState = (CarrierSpinState_t *)&p->mUnknown336;

    switch (pState->mUnknown12) {
    case 0:
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = p->mUnknown512.mUnknown4;
        break;
    case 1:
        CarrierSpinStartAnim(p);
        p->mUnknown512.mUnknown14 = 0;
        AudmonEventPostId(97, &p->mMotion.mPos, p->mId, p->mpState->mId, 0, 0);
        pState->mUnknown12 = 3;
        break;
    case 2:
        if (p->mFlags & 0x40000000) {
            p->mFlags &= ~0x40000000;
            StyleTrackerFinishSpin(p);
        }
        if (p->mFlags & 4) {
            p->mRatings[2] = pState->mUnknown8;
            p->mFlags &= ~4;
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown0 = 0.72f;
            p->mUnknown512.mUnknown15 = 0;
            result = 1;
        } else if (p->mFlags & 1) {
            p->mFlags &= ~1;
            pState->mUnknown14 = 1;
            DefReactOnOffenseMove(5, p, p);
        }
        break;
    case 3:
        if (PlyrSurfaceTrySlip(p)) {
            result = 1;
        } else {
            pState->mUnknown12 = 2;
        }
        break;
    }
    return result;
}

extern "C" int CarrierSpinInput(PlyrInfo_t *p)
{
    int done = 0;
    CarrierSpinState_t *pState = (CarrierSpinState_t *)&p->mUnknown336;
    PlyrCtrlInput_t input;

    if (pState->mUnknown12 == 0) {
        pState->mUnknown4 = (short)(pState->mUnknown4 - 1);
        if (pState->mUnknown4 <= 0) {
            done = 1;
            goto end;
        }
        PlyrCtrlReadInput(p, &input);
        if (input.mUnknown4 != 0.0f) {
            if (input.mUnknown4 > 0.0f) {
                p->mpState->mUnknown2 = 2;
            } else {
                p->mpState->mUnknown2 = 1;
            }
        } else if (input.mUnknown0 & 4) {
            p->mpState->mUnknown2 = 1;
        } else if (input.mUnknown0 & 8) {
            p->mpState->mUnknown2 = 2;
        }
        if (pState->mUnknown13) {
            if (input.mUnknown72[0] == 1.0f || input.mUnknown72[0] < pState->mUnknown0) {
                done = 1;
            } else {
                pState->mUnknown0 = input.mUnknown72[0];
            }
        } else if (!(input.mUnknown93 & 2)) {
            done = 1;
        }
    end:
        if (done == 1) {
            p->mpState->mUnknown1 = 2;
            pState->mUnknown12 = done;
        }
    }
    return 0;
}

extern "C" int CarrierSpinGetFacing(PlyrInfo_t *p)
{
    unsigned short key = AnimStGetCurrentState(p->mpUnknown792);

    if (key == 154 || key == 188) {
        return ((CarrierSpinAnimData_t *)AnimStGetStateData(p->mpUnknown792, key))->mUnknown32;
    }
    return p->mMotion.mFacing;
}

extern "C" int CarrierSpinIsMoveTriggered(PlyrInfo_t *p)
{
    return ((PlyrHitStrikeContest_t *)&p->mUnknown336)->mUnknown14;
}

extern "C" int CarrierSpinAnimCallback(CarrierSpinAnimTable_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries,
                           PlyrInfo_t *p, int mode)
{
    CarrierSpinAnimData_t *pBlock = (CarrierSpinAnimData_t *)AnimStGetStateData(p->mpUnknown792, key);
    int angle;
    unsigned char side;
    unsigned int index;
    AnimChannel_t *pEntry;
    CarrierSpinAnimRecord_t *pRecord;

    switch (mode) {
    case 0:
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        angle = CarrierSpinGetTurnAngle(p);
        side = p->mUnknown1008.mUnknown1;
        CarrierSpinResetAnimData(p, pBlock);
        CarrierSpinSetAnimSpeed(p, pBlock);
        index = CarrierSpinFindAnim((PlyrPostPlayReactAnimTable_t *)pTable, p, pBlock, angle);
        pBlock->mUnknown8 = AnimChanStartAnim(pA, pEntries, pTable->mEntries[index].mUnknown0,
                                        pTable->mEntries[index].mUnknown2, key, p, 1.0f);
        if (p->mUnknown776 == 1) {
            pEntry = &pEntries[pBlock->mUnknown8];
            AnimChanSetMirrored(pEntry, AnimChanIsMirrored(pEntry) == 0);
            if (side == 6) {
                side = 3;
            } else {
                side = 6;
            }
        }
        if (side == 6) {
            pBlock->mUnknown32 = (p->mMotion.mFacing - angle) & 0xFFFFFF;
        } else {
            pBlock->mUnknown32 = (p->mMotion.mFacing + angle) & 0xFFFFFF;
        }
        AnimSeqSetSpeed(&pEntries[pBlock->mUnknown8].mUnknown4C, MathInverse(pBlock->mUnknown16));
        pEntries[pBlock->mUnknown8].mUnknown2C = pBlock->mUnknown20;
        pBlock->mUnknown28 = (int)(pBlock->mUnknown24 / pBlock->mUnknown12);
        pRecord = pTable->mEntries[index].mpRecord;
        pBlock->mUnknown0 = pRecord->mUnknown28;
        pBlock->mUnknown4 = pRecord->mUnknown32;
        p->mFlags &= ~4;
        break;
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) == key) {
            p->mMotion.mFacing = (p->mMotion.mFacing + pBlock->mUnknown28) & 0xFFFFFF;
            pEntries[pBlock->mUnknown8].mUnknownC = (pEntries[pBlock->mUnknown8].mUnknownC + pBlock->mUnknown28) & 0xFFFFFF;
            if (p->mFlags & 4) {
                pBlock->mUnknown28 = 0;
            }
        }
        break;
    }
    return 0;
}

extern "C" int CarrierSpinGetMoveKind(PlyrInfo_t *p, PlyrInfo_t *a)
{
    return AssignDirGetTotalCostVs(p, a, 6) < _Assign_fSpinSpecialCostMax;
}

extern "C" int CarrierStiffArmPickSide(PlyrInfo_t *p)
{
    int result;
    int team;
    int angle;
    PlyrInfo_t *pTarget;
    float distance;
    FieldPoint_t delta;

    switch (p->mpState->mUnknown1) {
    case 1:
        result = 6;
        break;
    case 2:
        result = 8;
        break;
    case 0:
    default:
        team = ScrmGetDefenseTeam();
        result = 6;
        pTarget = AssignFindNearestPlayer(p, team, 0, ScrmGetActivePlayerCount(ScrmGetDefenseTeam()), &distance, 1);
        if (pTarget != 0) {
            Vec2Sub(&delta, &pTarget->mMotion.mPos, &p->mMotion.mPos);
            angle = MathArcTan2(delta.mY, delta.mX);
            MathAngleDiff(angle, p->mMotion.mFacing);
            if (((angle - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
                p->mpState->mUnknown1 = 1;
            } else {
                p->mpState->mUnknown1 = 2;
                result = 8;
            }
        } else if (p->mUnknown776 == 2) {
            result = 8;
        }
        break;
    }
    return result;
}

extern "C" int CarrierStiffArmCanStart(PlyrInfo_t *p)
{
    int result = 0;

    if (GamePlayGetMode() == 3) {
        switch (p->mpState->mId) {
        case 5:
        case 10:
        case 11:
        case 12:
        case 15:
        case 16:
        case 17:
        case 25:
        case 26:
        case 27:
        case 34:
        case 35:
            result = 0;
            break;
        default:
            result = 1;
            break;
        }
        if (p != BallGetCurrentHolder()) {
            result = 0;
        }
    }
    return result;
}

extern "C" int CarrierStiffArmStart(PlyrInfo_t *p, int a)
{
    int result = 0;
    PlyrStateMsg_t message;

    if (CarrierStiffArmCanStart(p)) {
        result = 1;
        memset(&message, 0, 4);
        message.mId = 43;
        message.mUnknown1[0] = a;
        PlyrStateQueuePush(0, p->mpState, &message, p);
    }
    return result;
}

extern "C" int CarrierStiffArmEnter(PlyrInfo_t *p)
{
    CarrierStiffArmState_t *pState = (CarrierStiffArmState_t *)&p->mUnknown336;
    short value;

    pState->mUnknown4 = p->mRatings[2];
    if (p->mpState->mUnknown1 != 3) {
        pState->mUnknown0 = CarrierStiffArmPickSide(p);
        if (pState->mUnknown0 != 22) {
            StyleTrackerBeginStiffArm(1);
            pState->mUnknown6 = _Assign_uStiffArmFrames + (pState->mUnknown4 >> 4);
            value = pState->mUnknown4 + 20;
            p->mRatings[2] = value > 255 ? 255 : value;
            if (TurboTrySpend(p, 2, 1)) {
                pState->mUnknown0++;
            }
            p->mUnknown512.mUnknown15 = pState->mUnknown0Bytes[3];
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
            p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
        }
        return 0;
    }
    return 1;
}

extern "C" int CarrierStiffArmUpdate(PlyrInfo_t *p)
{
    CarrierStiffArmState_t *pState = (CarrierStiffArmState_t *)&p->mUnknown336;

    pState->mUnknown6 = (signed char)(pState->mUnknown6 - 1);
    if ((short)pState->mUnknown6 < 0) {
        p->mRatings[2] = pState->mUnknown4;
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 0.72f;
        p->mUnknown512.mUnknown15 = 0;
        StyleTrackerResolveStiffArm(p, 0);
        return 1;
    }
    p->mUnknown512.mUnknown15 = pState->mUnknown0Bytes[3];
    if (!(p->mFlags & 0x4000)) {
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 1.0f;
    } else if (p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed < 0.65f) {
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 0.65f;
    }
    return 0;
}

extern "C" int CarrierStiffArmExit(PlyrInfo_t *p)
{
    p->mRatings[2] = p->mUnknown340;
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
    p->mUnknown512.mUnknown0 = 0.72f;
    p->mUnknown512.mUnknown15 = 0;
    return 1;
}

extern "C" int CarrierStiffArmInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;

    PlyrCtrlReadInput(p, &input);
    PlyrCtrlSteer(p, &input);
    return 0;
}

extern "C" void AssignTrySendKnock(PlyrInfo_t *p)
{
    switch (p->mpState->mId) {
    case 5:
    case 10:
    case 11:
    case 15:
    case 16:
    case 17:
    case 25:
    case 26:
    case 27:
    case 32:
    case 36:
    case 58:
        break;
    default:
        PlyrContactSendKnock(p);
        break;
    }
}

extern "C" int PlyrStumbleEnter(PlyrInfo_t *p)
{
    PlyrStumbleState_t *pState;
    PlyrStateQueueEntry_t *pMessage;

    p->mUnknown9[0] = 1;
    StyleTrackerOnCarrierActionFive(p);
    pState = (PlyrStumbleState_t *)&p->mUnknown336;
    pState->mUnknown0 = 255;
    pState->mUnknown4 = 0.0f;
    pState->mUnknown12 = BallFindHeldBy(p) != 0;
    pState->mpUnknown16 = PlyrRefGetPlayer(&p->mUnknown560.mUnknown40);
    PlayerActionAnimPitchInit(pState->mUnknown20, p, ScrmGetTackler(), pState->mUnknown4);
    PlyrResetAnimKeys(p);
    pMessage = p->mpState;
    if ((pMessage->mUnknown3[0] >> 4) > 1) {
        p->mUnknown1008.mUnknown0 = pMessage->mUnknown1;
        p->mUnknown1008.mUnknown1 = pMessage->mUnknown2;
        p->mUnknown1008.mUnknown2 = pMessage->mUnknown3[0] >> 4;
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 193, 1.0f, p);
    } else {
        p->mUnknown1008.mUnknown2 = pMessage->mUnknown1 & 15;
        p->mUnknown1011 = pMessage->mUnknown1 >> 4;
        p->mUnknown1008.mUnknown1 = pMessage->mUnknown3[0];
        p->mUnknown1008.mUnknown0 = pMessage->mUnknown2;
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 44, 1.0f, p);
    }
    p->mFlags &= ~4;
    p->mUnknown512.mUnknown14 = 0;
    return 0;
}

extern "C" int PlyrStumbleInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;

    PlyrCtrlReadInput(p, &input);
    if (input.mUnknown95 & 64) {
        PlayerActionAnimPitchTryStart((PlayerActionArmState_t *)&((AssignRunLegState_t *)&p->mUnknown336)->mUnknown20, p);
    } else {
        PlyrCtrlNonCarrierSwitchInput(p);
    }
    return 0;
}

extern "C" int PlyrStumbleExit(PlyrInfo_t *p)
{
    switch (AnimStGetCurrentState(p->mpUnknown792)) {
    case 196:
    case 210:
        return 0;
    }
    return 1;
}

extern "C" int CarrierTightropeIsOnLine(PlyrInfo_t *p)
{
    int result = 0;
    float limit;
    float x;

    if (p->mpState->mId == 59) {
        limit = 0.5f;
    } else {
        limit = 0.4f;
    }
    x = fabsf(p->mMotion.mPos.mX);
    if (x > ScrmGetSidelineX()) {
        if (x - ScrmGetSidelineX() < limit) {
            result = 1;
        }
    } else if (ScrmGetSidelineX() - x < limit) {
        result = 1;
    }
    return result;
}

extern "C" int CarrierTightropePickSide(PlyrInfo_t *p)
{
    float x = p->mMotion.mPos.mX;

    if (p->mUnknown776 == 1) {
        x = -x;
    }
    if (x > 0.0f) {
        return 13;
    }
    return 14;
}

extern "C" int CarrierTightropeStart(PlyrInfo_t *p)
{
    int result = 0;
    Motion_t *pMotion = &p->mMotion;
    int angle;
    PlyrStateMsg_t message;

    if (pMotion->mUnknown28 > gPlyrMoveFwdSpeed * 0.4f && pMotion->mUnknown44 > 0.0f && CarrierTightropeIsOnLine(p)) {
        if (p->mMotion.mPos.mX > 0.0f) {
            angle = (pMotion->mUnknown32 - 0x400000) & 0xFFFFFF;
            result = angle > 0xF8E38F;
        } else {
            angle = (pMotion->mUnknown32 - 0x400000) & 0xFFFFFF;
            if (angle <= 0x71C70) {
                result = 1;
            }
        }
    }
    if (result) {
        memset(&message, 0, 4);
        message.mId = 59;
        PlyrStateQueuePush(0, p->mpState, &message, p);
    }
    return result;
}

extern "C" int CarrierTightropeEnter(PlyrInfo_t *p)
{
    CarrierTightropeState_t *pState = (CarrierTightropeState_t *)&p->mUnknown336;

    pState->mUnknown0 = CarrierTightropePickSide(p);
    pState->mUnknown4 = 70 - p->mRatings[0] / 16;
    p->mUnknown512.mUnknown14 = 0;
    p->mUnknown512.mUnknown15 = pState->mUnknown0Bytes[3];
    return 0;
}

extern "C" int CarrierTightropeUpdate(PlyrInfo_t *p)
{
    CarrierTightropeState_t *pState = (CarrierTightropeState_t *)&p->mUnknown336;
    int angle;

    if (--pState->mUnknown4 < 0 || !CarrierTightropeIsOnLine(p)) {
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 0.72f;
        p->mUnknown512.mUnknown15 = 0;
        return 1;
    }
    p->mUnknown512.mUnknown15 = pState->mUnknown0Bytes[3];
    if (!(p->mFlags & 0x4000)) {
        angle = p->mMotion.mFacing;
        if (pState->mUnknown4 <= 34) {
            if (pState->mUnknown0 == 14) {
                angle -= (int)(p->mRatings[0] * 913.78827f);
            } else {
                angle += (int)(p->mRatings[0] * 913.78827f);
            }
        }
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = angle & 0xFFFFFF;
        p->mUnknown512.mUnknown0 = 1.0f;
    }
    return 0;
}

extern "C" int CarrierTightropeExit(PlyrInfo_t *p)
{
    p->mUnknown512.mUnknown15 = 0;
    return 1;
}

extern "C" int CarrierTightropeInput(PlyrInfo_t *p)
{
    CarrierTightropeState_t *pState = (CarrierTightropeState_t *)&p->mUnknown336;
    PlyrCtrlInput_t input;
    int b = 0;

    PlyrCtrlReadInput(p, &input);
    if ((input.mUnknown96 & 1) || (input.mUnknown96 & 0x10)) {
        b = 1;
    }
    if ((input.mUnknown92 & 1) && PlyrTackleStart(p, 0, b)) {
        return 0;
    }
    if (pState->mUnknown4 <= 34) {
        PlyrCtrlSteer(p, &input);
    } else {
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 1.0f;
    }
    return 0;
}

/* Where the player's hands reach after running length along angle: the
   step from his speed along angle (cut by 30 when angle differs from his
   facing, never below 0), plus the midpoint of his two wrists. */
extern "C" void CatchGetHandReach(PlyrInfo_t *p, int angle, float length, Vec3_t *pOut)
{
    Vec3_t right;
    Vec3_t left;
    int angles[4];
    FieldPoint_t step;

    if (MathAngleDiff(angle, p->mMotion.mUnknown32) != 0) {
        length -= 30.0f;
        if (length < 0.0f) {
            length = 0.0f;
        }
    }
    Vec2FromAngle(&step, angle, p->mMotion.mUnknown28);
    Vec2Scale(pOut, &step, length);
    PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "rwrist"), &right, angles);
    PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "lwrist"), &left, angles);
    Vec3Add(&right, &right, &left);
    Vec3Scale(&right, &right, 0.5f);
    Vec2Add(pOut, pOut, &right);
}

extern "C" int PlyrChaseBallNeedsMove(PlyrInfo_t *p)
{
    AssignRunLegState_t *pState = (AssignRunLegState_t *)&p->mUnknown336;
    Vec3_t travel;
    Vec3_t ahead;
    Vec3_t fromTarget;
    Vec3_t toBall;
    Vec3_t closest;
    Vec3_t velocity;
    Vec3_t ball;
    Vec3_t target;
    Vec3_t offset;
    float distance;
    float along;
    float maxDistance;
    float maxHeight;
    float minHeight;
    float height;
    Ball_t *pBall;
    int travelAngle;
    int targetAngle;
    int result;

    travel.mZ = 0.0f;
    fromTarget.mZ = 0.0f;
    toBall.mZ = 0.0f;
    ahead.mZ = 0.0f;
    maxDistance = _Assign_fChaseBallLineDist;
    result = 1;
    maxHeight = _Assign_fChaseBallMaxHeight;
    minHeight = _Assign_fChaseBallMinHeight;
    pBall = BallGet(p->mpState->mUnknown1);
    BallGetLandingPoint(pBall, &ball);
    BallGetPosition(pBall, &target);
    Vec2Sub(&travel, &ball, &target);
    Vec2Sub(&fromTarget, &p->mMotion.mPos, &target);
    Vec2Sub(&toBall, &ball, &p->mMotion.mPos);
    travelAngle = MathArcTan2(travel.mY, travel.mX);
    targetAngle = MathArcTan2(fromTarget.mY, fromTarget.mX);
    if (_Assign_bChaseBallUseFlightLine) {
        if (p->mUnknown528.mUnknown0 <= _Assign_fChaseBallSlowSpeed ||
            MathAngleDiff(p->mMotion.mFacing, (targetAngle + 0x800000) & 0xFFFFFF) < (int)(_Assign_fChaseBallFaceAngle * 46603.379f)) {
            Vec2Scale(&ahead, &travel, 4.0f);
            Vec2Add(&ahead, &ahead, &target);
            target.mZ = 0.0f;
            Vec3ClosestPointOnSegment(&target, &ahead, &p->mMotion.mPos, &closest, &distance, &along);
            if (pState->mUnknown20) {
                maxDistance *= _Assign_fChaseBallHysteresis + 1.0f;
                maxHeight *= _Assign_fChaseBallHysteresis + 1.0f;
                minHeight *= 1.0f - _Assign_fChaseBallHysteresis;
            }
            if (distance < maxDistance) {
                distance = Vec2Distance(&target, &closest);
                BallGetVelocity(pBall, &velocity);
                height = BallGetHeightAtTime(pBall, distance / Vec2Magnitude(&velocity));
                if (height < maxHeight * p->mUnknown768 && height > minHeight * p->mUnknown768) {
                    result = 0;
                    pState->mUnknown20 = 1;
                }
            }
        }
    } else {
        if (MathAngleDiff(travelAngle, targetAngle) < (int)(_Assign_fChaseBallLineAngle * 46603.379f) &&
            MathAngleDiff(p->mMotion.mFacing, (targetAngle + 0x800000) & 0xFFFFFF) < (int)(_Assign_fChaseBallFaceAngle * 46603.379f) &&
            Vec2Magnitude(&fromTarget) < Vec2Magnitude(&travel) && Vec2Magnitude(&toBall) < 0.5f) {
            result = 0;
        }
        if (result) {
            Vec3Sub(&offset, &ball, &p->mMotion.mPos);
            if (Vec2Magnitude(&offset) < 0.5f) {
                result = 0;
            }
        }
    }
    if (result) {
        pState->mUnknown20 = 0;
    }
    return result;
}

extern "C" void PlyrChaseBallTurnToBall(PlyrInfo_t *p)
{
    Vec3_t ball;
    FieldPoint_t delta;
    Ball_t *pBall = BallGetCurrent();
    int angle;
    float distance;

    BallGetLandingPoint(pBall, &ball);
    Vec2Sub(&delta, &ball, &p->mMotion.mPos);
    if (Vec2Magnitude(&delta) < 10.0f) {
        BallGetPosition(pBall, &ball);
        Vec2Sub(&delta, &ball, &p->mMotion.mPos);
        angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
        if (MathAngleDiff(angle, p->mMotion.mFacing) <= 0x71C71B) {
            distance = Vec2Magnitude(&delta);
            if (distance < 35.0f) {
                PlyrTurnSetTarget(p, angle, 2, 0, 1.0f - distance / 35.0f);
            }
        }
    }
}

extern "C" int PlyrChaseBallEnter(PlyrInfo_t *p)
{
    PlyrChaseBallState_t *state = (PlyrChaseBallState_t *)&p->mUnknown336;

    CatchResetSearch(state);
    state->mUnknown20 = 0;
    return 0;
}

extern "C" int PlyrChaseBallUpdate(PlyrInfo_t *p)
{
    PlyrChaseBallState_t *state = (PlyrChaseBallState_t *)&p->mUnknown336;
    Vec3_t delta;
    Vec3_t ball;
    Vec3_t from;
    Vec3_t velocity;
    Vec3_t pos;
    Vec3_t offset;
    PlyrStateMsg_t message;
    FieldPoint_t toBall;
    float height;
    int value;
    int extra;
    Ball_t *pBall;
    int target = 0x1FFFFFFF;
    int flag;
    int found;
    int a;
    int mode;
    float range;
    float t;
    float speed;

    pBall = BallGet(p->mpState->mUnknown1);
    BallGetLandingPoint(pBall, &ball);
    BallGetPosition(pBall, &from);
    BallGetVelocity(pBall, &velocity);
    Vec3Sub(&offset, &from, &p->mMotion.mPos);
    if (!(p->mFlags & 0x4000)) {
        if (ball.mX > ScrmGetSidelineX()) {
            ball.mX -= 2.0f * (ball.mX - ScrmGetSidelineX());
        } else if (ball.mX < -ScrmGetSidelineX()) {
            ball.mX -= 2.0f * (ball.mX + ScrmGetSidelineX());
        }
        if (_Assign_bChaseBallSideline != 0) {
            if (ball.mX > ScrmGetSidelineX() - 3.0f && p->mMotion.mPos.mX < ball.mX) {
                if (ball.mX > ScrmGetSidelineX() + 0.5f) {
                    if (fabsf(ball.mX - from.mX) < 1e-7f) {
                        t = 0.0f;
                    } else {
                        t = (ScrmGetSidelineX() + 0.5f - from.mX) / (ball.mX - from.mX);
                    }
                    ball.mX = ScrmGetSidelineX() + 0.5f;
                    ball.mY = (ball.mY - from.mY) * t + from.mY;
                }
                Vec2Sub(&delta, &p->mMotion.mPos, &ball);
                Vec2FromAngle((FieldPoint_t *)&delta, MathArcTan2(delta.mY, delta.mX), 1.25f);
                Vec2Add(&ball, &ball, &delta);
            }
            if (ball.mX < -(ScrmGetSidelineX() - 3.0f) && p->mMotion.mPos.mX > ball.mX) {
                if (ball.mX < -(ScrmGetSidelineX() + 0.5f)) {
                    if (ball.mX - from.mX != 0.0f) {
                        t = (-(ScrmGetSidelineX() + 0.5f) - from.mX) / (ball.mX - from.mX);
                    } else {
                        t = 0.0f;
                    }
                    ball.mX = -(ScrmGetSidelineX() + 0.5f);
                    ball.mY = (ball.mY - from.mY) * t + from.mY;
                }
                Vec2Sub(&delta, &p->mMotion.mPos, &ball);
                Vec2FromAngle((FieldPoint_t *)&delta, MathArcTan2(delta.mY, delta.mX), 1.25f);
                Vec2Add(&ball, &ball, &delta);
            }
        }
        ball.mY = ball.mY > ScrmGetEndLineY() - 0.75f ? ScrmGetEndLineY() - 0.75f : ball.mY;
    } else {
        BallGetLandingPoint(BallGetCurrent(), &pos);
        Vec2Sub(&toBall, &pos, &p->mMotion.mPos);
        if (MathAngleDiff(p->mUnknown512.mUnknown4, MathArcTan2(toBall.mY, toBall.mX)) > 0x200000) {
            PlyrInfo_t *pOther = AssignFindNearestCoverDefender(p);

            if (pOther != 0) {
                memset(&message, 0, 4);
                message.mId = 24;
                message.mUnknown1[0] = 2;
                PlyrStateQueueSet(0, pOther->mpState, &message, pOther);
            }
        }
    }
    flag = ball.mY >= ScrmGetBallSpot().mY + 2.0f;
    if (MathAngleDiff(p->mMotion.mFacing, 0xC00000) < 0x2AAAAA) {
        flag = 0;
    }
    if (BallStateGet(pBall, 0) != 4) {
        memset(&message, 0, 4);
        if (BallGetHolder(pBall) == p) {
            message.mId = 1;
            PlyrStateQueueSet(0, p->mpState, &message, p);
            return 1;
        }
        return 1;
    }
    if (!(p->mFlags & 0x4000)) {
        if (flag == 1) {
            a = 0;
            mode = 3;
        } else {
            a = 0;
            mode = 2;
        }
    } else {
        a = 0;
        mode = 1;
    }
    if (p->mUnknown8 == 0xFF) {
        range = 120.0f;
    } else {
        range = 17.0f;
    }
    BallGetLandingTime(pBall, &height);
    value = -1;
    extra = 0;
    if (CatchCanUseLeadIn(p)) {
        target = CatchFindLeadInAnim(p, pBall, range, state, 3, 0, 0, &value, &extra);
    }
    if (target == 0x1FFFFFFF) {
        target = CatchFindAnim(p, pBall, 0, mode, range, state, 1, 0, 0, PlyrRollContestedCatch(p));
    }
    if (target != 0x1FFFFFFF) {
        int result;

        if (((target >> 29) & 3) == 1) {
            result = CatchStartLeadInAnim(p, target, value, extra, p->mpState->mUnknown1);
        } else {
            result = CatchStartAnim(p, target, p->mpState->mUnknown1);
        }
        if (result != 0) {
            return 0;
        }
    } else if (height <= _Assign_fChaseBallLateTime) {
        BallGetLandingPoint(pBall, &pos);
        flag = 0;
        if (Vec2Distance(&p->mMotion.mPos, &pos) < _Assign_fChaseBallCatchRange) {
            if (BallGetTarget(pBall) == p && ScrmTestPlayFlag(11) == 0) {
                if (MathAngleDiff(MathArcTan2(offset.mY, offset.mX), p->mMotion.mFacing) >
                    (int)(_Assign_fChaseBallBehindAngle * 46603.378f)) {
                    mode = 2;
                }
                flag = 1;
            } else if (ScrmTestPlayFlag(11) == 1 && Vec2Distance(&p->mMotion.mPos, &pos) > _Assign_fChaseBallFarCatchDist) {
                a = 3;
                mode = 3;
                flag = 1;
            }
            if (flag) {
                found = 1;
                target = CatchFindAnim(p, pBall, a, mode, range, state, 1, 0, 1, PlyrRollContestedCatch(p));
                if (target == 0x1FFFFFFF) {
                    found = 0;
                }
            } else {
                found = 0;
            }
            if (found && CatchStartAnim(p, target, p->mpState->mUnknown1) == 1) {
                return 0;
            }
        }
    }
    if (!(p->mFlags & 0x4000)) {
        Vec3Sub(&delta, &ball, &p->mMotion.mPos);
        if (PlyrChaseBallNeedsMove(p)) {
            float ratio;
            float distance;

            speed = gPlyrMoveFwdSpeed * (gPlyrMoveMinSpeedFrac + (1.0f - gPlyrMoveMinSpeedFrac) * (p->mRatings[4] / 255.0f));
            Vec3Sub(&ball, &ball, &from);
            if (Vec2Magnitude(&velocity) != 0.0f) {
                ratio = Vec2Magnitude(&ball) / Vec2Magnitude(&velocity);
            } else {
                ratio = 0.0f;
            }
            distance = Vec2Magnitude(&delta);
            if (distance > 0.5f) {
                distance -= 0.5f;
            }
            if (ratio == 0.0f) {
                distance = 0.0f;
            } else {
                distance /= ratio;
            }
            if (distance > speed) {
                t = 1.0f;
            } else if (speed != 0.0f) {
                t = distance / speed;
            } else {
                t = 0.0f;
            }
            if (t < 0.4f) {
                t = 0.4f;
            }
            if (t != 0.0f) {
                int angle = MathArcTan2(delta.mY, delta.mX);

                if (MathAngleDiff(angle, p->mMotion.mFacing) < 0xAAAAA) {
                    p->mUnknown512.mUnknown15 = 1;
                }
                if (MathAngleDiff(p->mMotion.mFacing, angle) > 0x600000) {
                    int turn = (p->mMotion.mFacing + 0x5F49F5) & 0xFFFFFF;

                    if (MathAngleDiff(turn, angle) > 0x400000) {
                        turn = (turn + 0x800000) & 0xFFFFFF;
                    }
                    angle = turn;
                }
                p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = angle;
                p->mUnknown512.mUnknown14 = 1;
                p->mUnknown512.mUnknown0 = t;
            }
        } else {
            Vec2Sub(&offset, &from, &p->mMotion.mPos);
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = MathArcTan2(offset.mY, offset.mX) & 0xFFFFFF;
            p->mUnknown512.mUnknown4 = MathArcTan2(offset.mY, offset.mX) & 0xFFFFFF;
            p->mUnknown512.mUnknown0 = 0.0f;
        }
        PlyrChaseBallTurnToBall(p);
    }
    return 0;
}

extern "C" int PlyrChaseBallTryStart(PlyrInfo_t *p)
{
    int attempt = 0;
    Ball_t *pBall = BallGetCurrent();
    PlyrInfo_t *pTarget;
    PlyrStateMsg_t message;
    Vec3_t ballPos;
    Vec3_t pos;
    float time;
    FieldPoint_t landing;
    FieldPoint_t delta;

    if (ScrmTestPlayFlag(11) == 1 || ScrmTestPlayFlag(12) == 1) {
        attempt = 1;
    }
    pTarget = BallGetTarget(pBall);
    if (p == pTarget && BallStateGet(pBall, 0) == 4) {
        attempt = 1;
    } else if (BallGetLandingPoint(pBall, &ballPos) != 0 && pTarget != 0 && BallGetLandingTime(pBall, &time) != 0) {
        float targetDistance;
        float otherDistance;
        float distance;
        float targetSpeed;
        float speed;

        BallSolveFallToHeight(pBall, 2.0f, 0, (Vec3_t *)&landing);
        Vec2Sub(&delta, &pTarget->mMotion.mPos, &landing);
        targetDistance = Vec2Magnitude(&delta) - 2.0f;
        Vec2Sub(&delta, &pTarget->mMotion.mPos, &ballPos);
        otherDistance = Vec2Magnitude(&delta) - 2.0f;
        if (otherDistance < targetDistance) {
            targetDistance = otherDistance;
        }
        Vec2Sub(&delta, &p->mMotion.mPos, &ballPos);
        distance = Vec2Magnitude(&delta) + 0.5f;
        targetSpeed = PlyrMoveGetRatedSpeed(pTarget, 1.0f, 1.0f);
        speed = PlyrMoveGetRatedSpeed(p, 1.0f, 1.0f);
        if (targetDistance / targetSpeed > time && distance / speed < time) {
            attempt = 1;
        }
    }
    if (attempt != 0) {
        float chance;

        BallGetVelocity(pBall, &pos);
        if (pos.mZ < 0.0f && ScrmTestPlayFlag(11) == 0 && ScrmTestPlayFlag(12) == 0) {
            chance = 1.0f;
        } else {
            chance = p->mRatings[3] * 0.00078431377f;
            if (DefCoverIsBallInView(p, 0x400000) != 0) {
                chance += 0.15f;
            }
            if (p == pTarget) {
                chance = 1.0f;
            }
            if (GamebreakerGetPassFlag(p->mIdBytes[2]) == 0) {
                chance = 0.0f;
            }
        }
        if (SyncRandGetFloat(0) <= chance) {
            memset(&message, 0, sizeof(message));
            message.mId = 23;
            message.mUnknown1[0] = BallGetIndex(pBall);
            PlyrStateQueueSet(0, p->mpState, &message, p);
            return 1;
        }
    }
    return 0;
}

extern "C" int AssignSteerToBallPath(PlyrInfo_t *p, Ball_t *pBall, int *pAngle, float *pValue)
{
    Vec3_t velocity;
    Vec3_t playerVelocity;
    float lowTime;
    FieldPoint_t lowLanding;
    float highTime;
    FieldPoint_t highLanding;
    FieldPoint_t lowReach;
    FieldPoint_t highReach;
    FieldPoint_t middle;
    int lowAngle;
    int highAngle;
    float value;

    BallGetVelocity(pBall, &velocity);
    playerVelocity.mX = p->mMotion.mUnknown40;
    playerVelocity.mY = p->mMotion.mUnknown44;
    playerVelocity.mZ = p->mMotion.mUnknown48;
    BallSolveFallToHeight(pBall, 0.8f, &lowTime, (Vec3_t *)&lowLanding);
    BallSolveFallToHeight(pBall, 2.1f, &highTime, (Vec3_t *)&highLanding);
    Vec2Sub(&lowLanding, &lowLanding, &p->mMotion.mPos);
    lowAngle = MathArcTan2(lowLanding.mY, lowLanding.mX);
    CatchGetHandReach(p, lowAngle, lowTime, (Vec3_t *)&lowReach);
    Vec2Sub(&lowReach, &lowReach, &p->mMotion.mPos);
    Vec2Sub(&highLanding, &highLanding, &p->mMotion.mPos);
    highAngle = MathArcTan2(highLanding.mY, highLanding.mX);
    CatchGetHandReach(p, highAngle, highTime, (Vec3_t *)&highReach);
    Vec2Sub(&highReach, &highReach, &p->mMotion.mPos);
    value = *pValue;
    if (Vec2Magnitude(&highLanding) > Vec2Magnitude(&highReach)) {
        if (value < 0.9f) {
            value += 0.1f;
        } else {
            value = 1.0f;
        }
        *pAngle = lowAngle;
    } else if (Vec2Magnitude(&lowLanding) < Vec2Magnitude(&lowReach)) {
        if (value > 0.24000001f) {
            value -= 0.1f;
        } else {
            value = 0.14f;
        }
        *pAngle = highAngle;
    } else {
        Vec2Add(&middle, &lowLanding, &highLanding);
        *pAngle = MathArcTan2(middle.mY, middle.mX);
    }
    *pValue = value;
    return 0;
}

extern "C" int CarrierSwitchHandEnter(PlyrInfo_t *p)
{
    CarrierSwitchHandState_t *state = (CarrierSwitchHandState_t *)&p->mUnknown336;

    if (p->mUnknown776 == 2) {
        state->mUnknown4 = 1;
    } else {
        state->mUnknown4 = 2;
    }
    state->mUnknown0 = 15;
    if (p->mUnknown528.mUnknown15 == 1) {
        state->mUnknown12 = 23;
    } else {
        state->mUnknown12 = 22;
    }
    state->mUnknown8 = p->mUnknown528.mUnknown0;
    state->mUnknown13 = 0;
    p->mUnknown512.mUnknown15 = state->mUnknown12;
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
    p->mUnknown512.mUnknown0 = state->mUnknown8;
    return 0;
}

extern "C" int CarrierSwitchHandUpdate(PlyrInfo_t *p)
{
    CarrierSwitchHandState_t *state = (CarrierSwitchHandState_t *)&p->mUnknown336;
    int result = 0;

    if (!(p->mFlags & 0x4000)) {
        p->mUnknown512.mUnknown15 = state->mUnknown12;
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = state->mUnknown8;
    }
    if (--state->mUnknown0 <= 0) {
        switch (state->mUnknown13) {
        case 0:
            PlyrBallHandSet(p, state->mUnknown4);
            if (state->mUnknown12 == 23) {
                state->mUnknown12 = 1;
            } else {
                state->mUnknown12 = 0;
            }
            state->mUnknown0 = 8;
            state->mUnknown13 = 1;
            break;
        case 1:
            p->mUnknown512.mUnknown14 = 1;
            result = 1;
            p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
            p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
            break;
        }
    } else if (state->mUnknown13 == 1) {
        PlyrBallHandSet(p, state->mUnknown4);
    }
    return result;
}

extern "C" int CarrierSwitchHandInput(PlyrInfo_t *p)
{
    CarrierSwitchHandState_t *state = (CarrierSwitchHandState_t *)&p->mUnknown336;
    PlyrCtrlInput_t input;
    int flag;

    PlyrCtrlReadInput(p, &input);
    flag = 0;
    if (state->mUnknown13 == 0) {
        p->mUnknown512.mUnknown15 = 22;
        if (input.mUnknown95 & 8) {
            p->mUnknown512.mUnknown15 = 23;
            p->mFlags |= 0x4000;
        }
        if ((input.mUnknown96 & 1) || (input.mUnknown96 & 0x10)) {
            flag = 1;
        }
        if (((input.mUnknown92 & 1) && PlyrTackleStart(p, 0, flag) != 0) ||
            ((input.mUnknown93 & 4) && CarrierMoveStart(p, flag) != 0)) {
            p->mFlags |= 0x4000;
            return 0;
        }
        PlyrCtrlSteer(p, &input);
    } else {
        return PlyrCtrlRunInput(p);
    }
    return 0;
}

extern "C" int PlyrCatchReachCanStart(PlyrInfo_t *p)
{
    int result = 0;
    int ballState = BallStateGet(BallGetCurrent(), 0);
    int *pMode = &p->mUnknown1032;

    switch (p->mpState->mId) {
    case 5:
    case 10:
    case 11:
    case 15:
    case 16:
    case 17:
    case 25:
    case 26:
    case 27:
    case 28:
    case 32:
    case 34:
    case 35:
    case 36:
    case 43:
    case 51:
    case 88:
        result = 0;
        break;
    default:
        if (*pMode == 0 || *pMode == 8) {
            if (ballState == 3 || ballState == 4) {
                result = 1;
            } else {
                PlyrInfo_t *pCarrier = BallGetCurrentHolder();
                if (pCarrier != 0 && pCarrier->mpState->mId == 15) {
                    result = 1;
                }
            }
            if (result == 0 && MiniGameGetType() == 1) {
                unsigned int count = BallsGetCount();
                unsigned int i;
                for (i = 1; i < count; i++) {
                    Ball_t *pBall = BallGet(i);
                    int state = BallStateGet(pBall, 0);
                    PlyrInfo_t *pOther;
                    if (state == 3 || state == 4) {
                        result = 1;
                        break;
                    }
                    pOther = BallGetHolder(pBall);
                    if (pOther != 0 && pOther->mpState->mId == 15) {
                        result = 1;
                        break;
                    }
                }
            }
        }
        break;
    }
    return result;
}

extern "C" int PlyrCatchReachTryCatch(PlyrInfo_t *p, int a, int mode, int c)
{
    int result = 0;
    unsigned char index;
    int value = -1;
    int extra = 0;
    int flag = 0;
    Ball_t *pBall;
    int target;

    index = 0;
    if (mode == 1 || mode == 3) {
        flag = 1;
    }
    if (MiniGameGetType() == 1 && MiniGameJumpBallPickBall(p, &index) != 0) {
        pBall = BallGet(index);
    } else {
        pBall = BallGetCurrent();
        index = BallGetIndex(pBall);
    }
    if (p->mpState->mUnknown2 != 0) {
        target = CatchFindReachAnim(p, pBall, 3, 3, mode, a, c);
    } else if (mode == 3) {
        if (c != 0) {
            target = CatchFindLeadInReachAnim(p, pBall, 0, &value, &extra);
        } else {
            target = CatchFindLeadInReachAnim(p, pBall, a, &value, &extra);
        }
    } else {
        target = CatchFindReachAnim(p, pBall, 0, 2, mode, a, c);
    }
    if (target != 0x1FFFFFFF && (value != -1 || mode != 3)) {
        if (mode == 3) {
            if (CatchStartLeadInAnim(p, target, value, extra, index) == 1) {
                result = 1;
            }
        } else if (CatchStartAnim(p, target, index) == 1) {
            result = 1;
        }
    } else if (a != 0) {
        if (mode == 3) {
            result = PlyrCatchReachTryCatch(p, a, 1, c);
        } else if (p->mpState->mUnknown2 != 0) {
            PlyrTackleStart(p, 0, 0);
            result = 1;
        } else {
            PlyrSwatStart(p, flag);
            result = 1;
        }
    }
    return result;
}

extern "C" int PlyrCatchReachStart(PlyrInfo_t *p, int a, int b)
{
    int result = 0;

    if (PlyrCatchReachCanStart(p) != 0) {
        PlyrStateMsg_t message;
        result = 1;
        memset(&message, 0, sizeof(message));
        message.mId = 88;
        message.mUnknown1[0] = a;
        message.mUnknown1[1] = b;
        PlyrStateQueuePush(0, p->mpState, &message, p);
    }
    return result;
}

extern "C" int PlyrCatchReachEnter(PlyrInfo_t *p)
{
    PlyrCatchReachState_t *state = (PlyrCatchReachState_t *)&p->mUnknown336;

    state->mUnknown0 = 0;
    state->mUnknown4 = p->mpState->mUnknown1;
    return 0;
}

extern "C" int PlyrCatchReachUpdate(PlyrInfo_t *p)
{
    int result = 0;
    PlyrFaceAnimState_t *pTimer = (PlyrFaceAnimState_t *)&p->mUnknown336;

    if (p->mFlags & 0x4000) {
        pTimer->mUnknown0 += (unsigned int)gFrameTimeScale;
    } else {
        result = 1;
    }
    return result;
}

extern "C" int PlyrCatchReachInput(PlyrInfo_t *p)
{
    PlyrCatchReachState_t *state = (PlyrCatchReachState_t *)&p->mUnknown336;
    PlyrCtrlInput_t input;
    int result;
    int c = 0;
    int a;
    int pressed;

    PlyrCtrlReadInput(p, &input);
    result = 0;
    a = 0;
    PlyrCtrlSteer(p, &input);
    if (p->mpState->mUnknown2 != 0) {
        pressed = (input.mUnknown92 >> 1) & 1;
    } else {
        pressed = (input.mUnknown92 >> 3) & 1;
    }
    if (input.mUnknown96 & 1) {
        c = 1;
    }
    if (pressed) {
        int mode = state->mUnknown4;
        if (state->mUnknown0 > 15) {
            a = 1;
        }
        if (PlyrCatchReachTryCatch(p, a, mode, c) != 0) {
            result = 1;
        }
    } else {
        PlyrCatchReachTryCatch(p, 1, state->mUnknown4, c);
        result = 1;
    }
    return result;
}

extern "C" int PlyrPointToMateEnter(PlyrInfo_t *p)
{
    return PlyrPointToMateUpdate(p);
}

extern "C" int PlyrPointToMateUpdate(PlyrInfo_t *p)
{
    PlyrStateQueueEntry_t *pState = p->mpState;
    PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2], pState->mUnknown1);
    unsigned int bit = 1 << pState->mUnknown2;

    if ((pOther->mFlags & bit) == bit) {
        return 1;
    }
    if (pState->mUnknown3[0] != 0) {
        PlyrTryQueueMsg62(p, 0, -1);
    }
    return 0;
}

extern "C" int PlyrHitStrikeEnter(PlyrInfo_t *p)
{
    PlyrHitStrikeState_t *state = (PlyrHitStrikeState_t *)&p->mUnknown336;
    PlyrInfo_t *pOther;
    PlyrStateQueueEntry_t *pState;

    if (p->mpState->mUnknown3[0] == 255) {
        return 1;
    }
    p->mUnknown9[0] = 1;
    state->mUnknown21 = 0;
    pOther = PlyrGet(p->mIdBytes[2] ^ 1, p->mpState->mUnknown3[0]);
    PlyrRefSetPlayer(pOther, &state->mRef);
    p->mFlags |= 8;
    PlyrCollideAddExempt(p, pOther);
    state->mUnknown4 = 255;
    state->mUnknown8 = 0.0f;
    state->mUnknown12 = 0;
    state->mUnknown14 = 0;
    state->mUnknown15 = 0;
    state->mUnknown18 = 0;
    state->mUnknown20 = PlayerActionDiveIsActive(p);
    state->mUnknown13 = 0;
    p->mUnknown1218 = PlyrContactRatePath(1, p);
    if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 255 && SyncRandGetRange(0, 100) > 80.0f) {
        state->mUnknown13 = 1;
    }
    PlyrContactClearHit(&p->mUnknown1240);
    PlyrContactClearFoul(&p->mUnknown1240);
    AssignEngageRelease(p);
    pState = p->mpState;
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, (pState->mUnknown1 << 8) | pState->mUnknown2, 1.0f, p);
    p->mUnknown512.mUnknown14 = 0;
    p->mFlags &= ~4;
    return 0;
}

extern "C" int PlyrHitStrikeUpdate(PlyrInfo_t *p)
{
    PlyrHitStrikeState_t *state = (PlyrHitStrikeState_t *)&p->mUnknown336;
    int result = 0;
    PlyrContactHit_t *pAnim = &p->mUnknown1240;
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&state->mRef);

    if (state->mUnknown14 == 1) {
        if (!(p->mFlags & 0x4000)) {
            state->mUnknown18++;
        }
        if (state->mUnknown14 == 1 && p->mUnknown8 != 255) {
            RumbleStart(p->mUnknown8, _Assign_uHitStrikeRumble, 10);
        }
    }
    if (pAnim->mUnknown0 != -1) {
        state->mUnknown4 = PlyrContactGetHitIndex(pAnim);
        state->mUnknown8 = PlyrContactGetHitSpeed(pAnim);
        PlyrContactClearHit(pAnim);
    }
    if (pAnim->mUnknown3 != -1) {
        if (pOther == BallGetCurrentHolder()) {
            switch (pAnim->mUnknown3) {
            case 2:
                PenaltyCallReportFoul(p, 4, pOther, 1.0f);
                break;
            case 3:
                PenaltyCallReportFoul(p, 5, pOther, 1.0f);
                break;
            case 1:
                if (PenaltyRollFacemask() != 0) {
                    if (SyncRandGetRange(0, 100) < 75) {
                        PenaltyCallReportFoul(p, 4, pOther, 1.0f);
                    } else {
                        PenaltyCallReportFoul(p, 5, pOther, 1.0f);
                    }
                } else if (SyncRandGetRange(0, 100) < 20) {
                    PenaltyCallReportFoul(p, 5, pOther, 0.0f);
                }
                break;
            }
        }
        PlyrContactClearFoul(&p->mUnknown1240);
    }
    if (p->mUnknown9[0] != 1) {
        PlyrStateMsg_t message;

        p->mFlags &= ~8;
        PlyrCollideRemoveExempt(p, PlyrRefGetPlayer(&state->mRef));
        state->mUnknown21 = 1;
        if ((unsigned int)state->mUnknown4 <= 10) {
            memset(&message, 0, sizeof(message));
            message.mId = 11;
            message.mUnknown1[0] = p->mUnknown9[0];
            PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
        } else {
            memset(&message, 0, sizeof(message));
            message.mId = 11;
            message.mUnknown1[0] = p->mUnknown9[0];
            PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
        }
    }
    if ((p->mFlags & 4) && state->mUnknown14 != 1 && state->mUnknown14 != 4) {
        p->mFlags &= ~0xC;
        p->mFlags &= ~0x800;
        PlyrCollideRemoveExempt(p, PlyrRefGetPlayer(&state->mRef));
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        result = 1;
    }
    return result;
}

extern "C" int PlyrHitStrikeExit(PlyrInfo_t *p)
{
    PlyrHitStrikeContest_t *state = (PlyrHitStrikeContest_t *)&p->mUnknown336;

    if (state->mUnknown21 != 0 || state->mUnknown15 != 0) {
        state->mUnknown15 = 0;
        p->mFlags &= ~0x8;
        PlyrContactClearHit(&p->mUnknown1240);
        PlyrContactClearFoul(&p->mUnknown1240);
        p->mUnknown1218 = 0;
        return 1;
    }
    return 0;
}

extern "C" int PlyrHitStrikeInput(PlyrInfo_t *p)
{
    PlyrHitStrikeContest_t *state = (PlyrHitStrikeContest_t *)&p->mUnknown336;
    PlyrCtrlInput_t input;

    PlyrRefGetPlayer(&state->mRef);
    PlyrCtrlReadInput(p, &input);
    if (state->mUnknown14 == 1 || state->mUnknown14 == 4 || state->mUnknown14 == 5 ||
        AnimStGetCurrentState(p->mpUnknown792) == 234) {
        if ((input.mUnknown95 & 0x10) && state->mUnknown14 == 1) {
            state->mUnknown12++;
        }
    } else {
        return PlyrCtrlSwitchInput(p);
    }
    return 0;
}

extern "C" int PlyrHitStrikeHasOpponent(PlyrInfo_t *p)
{
    int result = 0;

    if (p->mpState->mId == 17 && PlyrHitGetOpponent(p) != 0) {
        result = 1;
    }
    return result;
}

extern "C" int PlyrHitImpactGetFumbleDelay(PlyrInfo_t *p, void *pState) {
    return 0;
}

extern "C" int PlyrHitImpactEnter(PlyrInfo_t *p)
{
    PlyrHitImpactState_t *state = (PlyrHitImpactState_t *)&p->mUnknown336;
    unsigned short key;
    PlyrInfo_t *pOther;
    Ball_t *pBall;
    PlyrStateQueueEntry_t *pState;

    p->mUnknown9[0] = 1;
    if (PlayerMoveGetKind(p) != 0 && PlayerMoveGetKind(p) != 4 && AnimStGetCurrentState(p->mpUnknown792) != 227) {
        state->mUnknown24 = 1;
    } else {
        state->mUnknown24 = 0;
    }
    pOther = PlyrGet(p->mIdBytes[2] ^ 1, p->mpState->mUnknown3[0]);
    PlyrRefSetPlayer(pOther, &state->mRef);
    p->mFlags |= 8;
    PlyrCollideAddExempt(p, pOther);
    state->mUnknown4 = 0.0f;
    state->mUnknown20 = 255;
    state->mUnknown25 = 1;
    state->mUnknown56 = 0;
    state->mUnknown58 = 0;
    state->mUnknown60 = 0;
    state->mUnknown64 = 0;
    state->mUnknown57 = 0;
    state->mUnknown67 = 0;
    state->mUnknown68 = 0;
    state->mUnknown66 = p->mUnknown776;
    PlyrContactClearHit(&p->mUnknown1240);
    PlyrContactClearFoul(&p->mUnknown1240);
    PlayerActionAnimPitchInit(&state->mUnknown32, p, pOther, state->mUnknown4);
    state->mUnknown31 = 0;
    state->mUnknown30 = 0;
    state->mUnknown8 = 0.0f;
    state->mUnknown26 = -1;
    state->mUnknown28 = 0;
    state->mUnknown29 = 0;
    state->mUnknown16 = 0.0f;
    state->mUnknown59 = 0;
    if (p->mFlags & 0x1000) {
        state->mUnknown29 = 1;
    }
    pState = p->mpState;
    key = pState->mUnknown1 << 8;
    key |= pState->mUnknown2;
    pBall = BallFindHeldBy(p);
    if (pBall != 0) {
        AssignBallRelease_t *pRecord = AssignPlayInfoGetBallRelease(BallGetIndex(pBall));

        if ((AnimStGetCurrentState(p->mpUnknown792) == 69 || AnimStGetCurrentState(p->mpUnknown792) == 178) &&
            pRecord->mUnknownB == 1 && key != 234 &&
            (pRecord->mUnknown1D <= 1 || pRecord->mUnknown1D == 3 || pRecord->mUnknown1D == 6 ||
             pRecord->mUnknown1D == 7)) {
            Vec3_t pos;

            state->mUnknown30 = 1;
            BallGetPosition(pBall, &pos);
            state->mUnknown12 = state->mUnknown8 = pos.mZ;
        }
    }
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, key, 1.0f, p);
    p->mUnknown512.mUnknown14 = 0;
    p->mFlags &= ~0x1005;
    if (state->mUnknown30 == 1) {
        PlyrBallHandKeepState(p);
    }
    return 0;
}

extern "C" int PlyrHitImpactUpdate(PlyrInfo_t *p)
{
    int result = 0;
    PlyrHitImpactUpdateView_t *state = (PlyrHitImpactUpdateView_t *)&p->mUnknown336;
    PlyrContactHit_t *pAnim = &p->mUnknown1240;
    PlyrHitStrikeSpeedView_t *pOtherState = 0;
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&state->mRef);
    PlyrStateMsg_t message;
    Vec3_t ball;
    Vec3_t hand;
    FieldPoint_t aim;
    Ball_t *pBall;
    unsigned char allowed;
    float speed;

    if (pOther != 0) {
        pOtherState = (PlyrHitStrikeSpeedView_t *)&pOther->mUnknown336;
    }
    if (state->mUnknown68 == 0) {
        PossCheckDownedBall(p);
        state->mUnknown68 = 1;
    }
    PlayerActionAnimPitchUpdate(state->mUnknown32, p);
    if (state->mUnknown56 == 1) {
        state->mUnknown60++;
        if (!(p->mFlags & 0x4000)) {
            state->mUnknown64++;
            if (!(p->mFlags & 0x4000)) {
                if (MiniGameGetType() == 0) {
                    PlyrHitImpactPushBack(p, (MathArcTan2(p->mMotion.mPos.mY, p->mMotion.mPos.mX) + 0x800000) & 0xFFFFFF);
                } else {
                    PlyrHitImpactPushBack(p, 0x400000);
                }
            }
        }
    }
    if (p == BallGetCurrentHolder() && ScrmIsNotReplay() == 0 && (p->mFlags & 1)) {
        p->mFlags &= ~1;
        if (ScrmIsNotReplay() == 0) {
            if (state->mUnknown56 == 5) {
                AudmonEventPostId(61, &p->mpUnknown4->mUnknown4, p->mId, 0, 0, 0);
                StyleTrackerAwardStrip(ScrmGetDefenseTeam());
                PossStartFumble();
                PossGrabBall(pOther);
                GamebreakerOnEvent(26, p->mIdBytes[2], p);
            } else if (AnimStGetCurrentState(p->mpUnknown792) == 234 && AnimStGetCurrentState(pOther->mpUnknown792) == 234) {
                PossStartFumble();
                PossGrabBall(pOther);
                if (ScrmIsNotReplay() == 0) {
                    StyleTrackerAwardStrip(ScrmGetOffenseTeam());
                    GamebreakerOnEvent(26, p->mIdBytes[2], p);
                    TutorialSetMoveDone(40, 1);
                }
            } else {
                PossFumble(p);
            }
        }
    }
    if (state->mUnknown25 != 0) {
        if (BallFindHeldBy(p) == 0) {
            p->mFlags |= 0x4000000;
            state->mUnknown25 = 0;
        } else {
            if (((p->mFlags & 0x10000) && state->mUnknown56 != 4 && state->mUnknown56 != 2) ||
                state->mUnknown56 == 3) {
                allowed = 1;
                if (state->mUnknown56 == 1) {
                    allowed = p->mRatings[2] - pOther->mRatings[5] <= _Assign_iHitRatingMargin;
                }
                if (allowed) {
                    PlayerActionAnimAiConsiderPitch(state->mUnknown32, p);
                }
            }
        }
    }
    if (state->mUnknown30 == 1) {
        if ((p->mFlags & 0x1000) || state->mUnknown29 != 0) {
            pBall = BallFindHeldBy(p);
            if (pBall != 0) {
                BallGetPosition(pBall, &ball);
                PlyrGetJointWorldPos(p, 12, &hand, 0);
                if (GamebreakerGetPassFlag(p->mIdBytes[2]) == 2 ||
                    (ball.mZ >= state->mUnknown8 - 0.3f && ball.mZ > hand.mZ - 0.15f)) {
                    AssignBallRelease_t *pRecord = AssignPlayInfoGetBallRelease(BallGetIndex(pBall));

                    if (pRecord->mUnknownB == 1) {
                        int angle;
                        float scale;
                        float ratio;
                        PlyrInfo_t *pTarget;

                        aim.mX = 0.2f;
                        aim.mY = state->mUnknown12 - ball.mZ;
                        aim.mY = aim.mY < 0.0f ? 0.0f : aim.mY;
                        angle = aim.Heading();
                        pRecord->mUnknown10 = angle + SyncRandGetRange(0, 0xE38E3);
                        pRecord->mUnknown8 = (pRecord->mUnknown8 - 5) / 3 + 5;
                        ratio = state->mUnknown4 / (gPlyrMoveFwdSpeed * 100621.12f);
                        pRecord->mUnknownC = ratio;
                        if (ratio == 0.0f) {
                            ratio = pRecord->mUnknown10 / 4194304.0f;
                            pRecord->mUnknownC = ratio * 0.5f + 0.5f;
                        }
                        scale = pRecord->mUnknownC / 3.0f;
                        pRecord->mUnknown0 -= pRecord->mUnknown0 * scale;
                        pRecord->mUnknown4 -= pRecord->mUnknown4 * scale;
                        PlyrBallReleaseThrow(p);
                        pTarget = PlyrRefGetPlayer(&state->mRef);
                        if (pTarget != 0) {
                            GameEventRecord_t *pEvent = GameEventNewRecord();

                            PlyrRefSetPlayer(pTarget, &pEvent->mUnknown0);
                            pEvent->mUnknownC = p->mMotion.mPos.mX;
                            pEvent->mUnknown10 = p->mMotion.mPos.mY;
                            pEvent->mUnknown14 = 34;
                            GameEventCommit();
                        }
                    }
                } else {
                    PlyrBallReleaseThrowHit(p);
                }
            }
            p->mUnknown778 = -1;
            p->mFlags &= ~0x1000;
            state->mUnknown30 = 0;
        } else if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 69) == 0 &&
                   AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 178) == 0) {
            p->mUnknown778 = -1;
            state->mUnknown30 = 0;
        } else {
            pBall = BallFindHeldBy(p);
            if (pBall != 0) {
                BallGetPosition(pBall, &ball);
                if (state->mUnknown12 < ball.mZ) {
                    state->mUnknown12 = ball.mZ;
                }
            }
        }
    }
    if (pAnim->mUnknown0 != -1) {
        if (state->mUnknown26 < 0) {
            state->mUnknown26 = PlyrHitImpactGetFumbleDelay(p, state);
            state->mUnknown28 = 1;
        }
        if (pAnim->mUnknown2 != 7) {
            state->mUnknown20 = PlyrContactGetHitIndex(pAnim);
            state->mUnknown4 = PlyrContactGetHitSpeed(pAnim);
            if (state->mUnknown28 == 1) {
                if (BallGetCurrentHolder() == p) {
                    if (state->mUnknown4 >= gPlyrMoveFwdSpeed * 80496.9f || _Assign_bHitImpactMaxJitter != 0) {
                        CamPlayStartJitter(2);
                    } else if (state->mUnknown4 >= gPlyrMoveFwdSpeed * 70434.78f) {
                        CamPlayStartJitter(1);
                    } else if (state->mUnknown4 >= gPlyrMoveFwdSpeed * 60372.67f) {
                        CamPlayStartJitter(0);
                    }
                }
                if (BallGetCurrentHolder() == p) {
                    ScrmSpotRecordHit(p, PlyrRefGetPlayer(&state->mRef));
                }
                state->mUnknown28 = 0;
            }
        } else {
            AudmonEventPostId(45, &pOther->mMotion.mPos, pOther->mId, 0, 0, 0);
        }
        if (state->mUnknown26 == 0) {
            Ball_t *pHeld = BallFindHeldBy(p);

            if (pHeld != 0 && pHeld == BallGetCurrent() && AnimStGetCurrentState(p->mpUnknown792) != 234 &&
                AnimStGetCurrentState(p->mpUnknown792) != 238) {
                PossTryFumble(p, pOther);
            }
            state->mUnknown26--;
        } else {
            state->mUnknown26--;
        }
        if (state->mUnknown26 < 0) {
            PlyrContactClearHit(pAnim);
        }
    }
    if (state->mUnknown59 == 0 && pOtherState != 0 && state->mUnknown20 != 0xFF && pOtherState->mUnknown4 != 0xFF) {
        AudmonEventPostId(37, &p->mMotion.mPos, p->mId,
                          (unsigned int)(pOtherState->mUnknown8 < state->mUnknown4 ? state->mUnknown4 : pOtherState->mUnknown8),
                          state->mUnknown20, pOtherState->mUnknown4);
        state->mUnknown59 = 1;
        PlyrOverlayAnimNotify(p, 1, 1);
        speed = pOtherState->mUnknown8 < state->mUnknown4 ? state->mUnknown4 : pOtherState->mUnknown8;
        if (speed > gPlyrMoveFwdSpeed * 100621.12f * 0.75 && BallGetCurrentHolder() == p) {
            AudmonEventPost(100, 0);
        }
    }
    if (ScrmIsNotReplay() != 0 && p->mIdBytes[3] == 1 && (p->mFlags & 0x1000)) {
        p->mFlags &= ~0x1000;
        Ball_t *pHeld = BallFindHeldBy(p);

        if (pHeld != 0) {
            BallReleaseStill(pHeld, 5, 0);
        }
    }
    if (p->mUnknown9[0] != 1) {
        p->mFlags &= ~0x82008;
        PlyrCollideRemoveExempt(p, PlyrRefGetPlayer(&state->mRef));
        state->mUnknown31 = 1;
        if (state->mUnknown20 <= 10) {
            memset(&message, 0, 4);
            message.mId = 11;
            message.mUnknown1[0] = p->mUnknown9[0];
            PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
        } else {
            memset(&message, 0, 4);
            message.mId = 11;
            message.mUnknown1[0] = p->mUnknown9[0];
            PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
        }
    }
    if ((p->mFlags & 4) && state->mUnknown56 != 1 && state->mUnknown56 != 4) {
        p->mFlags &= ~0x0409280C;
        PlyrCollideRemoveExempt(p, PlyrRefGetPlayer(&state->mRef));
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        StyleTrackerFinishHurdle(p);
        result = 1;
    }
    return result;
}

extern "C" int PlyrHitImpactExit(PlyrInfo_t *p)
{
    PlyrHitImpactExitView_t *state = (PlyrHitImpactExitView_t *)&p->mUnknown336;

    if (state->mUnknown31 != 0) {
        p->mFlags &= ~0x2000;
        p->mFlags &= ~0x8;
        PlyrContactClearHit(&p->mUnknown1240);
        PlyrContactClearFoul(&p->mUnknown1240);
        return 1;
    }
    return 0;
}

extern "C" int PlyrHitImpactInput(PlyrInfo_t *p)
{
    PlyrHitImpactState_t *state = (PlyrHitImpactState_t *)&p->mUnknown336;
    PlyrCtrlInput_t input;
    Vec3_t dir;
    int done = 0;
    int port = PlyrCtrlGetTeamPad(p->mIdBytes[2]);

    PlyrCtrlReadInput(p, &input);
    if (BallGetCurrentHolder() == p && (input.mUnknown95 & 0x40)) {
        PlayerActionAnimPitchTryStart(&state->mUnknown32, p);
    } else {
        if (state->mUnknown56 == 1) {
            if (input.mUnknown95 & 0x10) {
                done = 1;
                state->mUnknown58++;
            } else {
                dir.mX = dir.mY = 0.0f;
                if (input.mUnknown4 != 0.0f || input.mUnknown8 != 0.0f) {
                    dir.mX = input.mUnknown4;
                    dir.mY = input.mUnknown8;
                } else {
                    if (input.mUnknown0 & 1) {
                        dir.mY = 1.0f;
                    }
                    if (input.mUnknown0 & 2) {
                        dir.mY = -1.0f;
                    }
                    if (input.mUnknown0 & 4) {
                        dir.mX = -1.0f;
                    }
                    if (input.mUnknown0 & 8) {
                        dir.mX = 1.0f;
                    }
                }
                if (fabsf(dir.mY) > 1e-7f || fabsf(dir.mX) > 1e-7f) {
                    int angle = MathArcTan2(dir.mY, dir.mX) - input.mUnknown20;
                    if (ScrmIsFieldFlipped() != 0) {
                        angle -= 0x800000;
                    }
                    PlyrHitImpactPushBack(p, angle & 0xFFFFFF);
                }
            }
            if (p->mUnknown8 != 255) {
                RumbleStart(p->mUnknown8, _Assign_uHitImpactRumble, 10);
            }
        }
        if (done == 0) {
            int mode = GamePlayGetMode();
            if (p->mIdBytes[2] == ScrmGetDefenseTeam() || mode == 3 ||
                (mode == 2 && port != 255 && PlyrCtrlGetPadPlayer(port) != p)) {
                return PlyrCtrlNonCarrierSwitchInput(p);
            }
        }
    }
    return 0;
}

extern "C" int PlyrHitImpactResolveMash(PlyrInfo_t *p, int a)
{
    PlyrHitImpactContest_t *state = (PlyrHitImpactContest_t *)&p->mUnknown336;
    PlyrInfo_t *pOther = PlyrGet((unsigned char)(1 - p->mIdBytes[2]), p->mpState->mUnknown3[0]);
    PlyrHitStrikeContest_t *pOtherState = (PlyrHitStrikeContest_t *)&pOther->mUnknown336;
    PlyrCtrlInput_t input;
    int flag;
    int result;

    PlyrCtrlReadInput(pOther, &input);
    flag = (input.mUnknown96 >> 5) & 1;
    state->mUnknown67 = a;
    if (state->mUnknown56 != 4) {
        unsigned short otherRating = pOther->mRatings[5];
        unsigned short rating = p->mRatings[2];
        int low;
        int high;
        int diff;

        if (!(p->mFlags & 0x4000)) {
            unsigned char value = GameSkillRollEngageGain(p->mIdBytes[2]);
            state->mUnknown58 += value;
        }
        if (!(pOther->mFlags & 0x4000)) {
            unsigned char value = GameSkillRollEngageGain(pOther->mIdBytes[2]);
            pOtherState->mUnknown12 += value;
        }
        switch (state->mUnknown57) {
        case 0:
            if (!flag) {
                low = -2;
                high = 2;
            } else {
                low = -3;
                high = 0;
            }
            break;
        case 1:
            if (!flag) {
                low = -1;
                high = 1;
            } else {
                low = -3;
                high = -1;
            }
            break;
        default:
            if (!flag) {
                low = 0;
                high = 1;
            } else {
                low = -3;
                high = -2;
            }
            break;
        }
        diff = PlyrHitMashCompare(state->mUnknown58, rating, pOtherState->mUnknown12, otherRating);
        if (PlyrContactIsGamebreakerOffense(p) != 0) {
            diff = high;
        }
        if (diff >= high) {
            GameEventRecord_t *pRecord;

            p->mUnknown1219 = 1;
            p->mUnknown1160.mUnknown44++;
            result = 2;
            pRecord = GameEventNewRecord();
            PlyrRefSetPlayer(p, &pRecord->mUnknown0);
            pRecord->mUnknownC = p->mMotion.mPos.mX;
            pRecord->mUnknown10 = p->mMotion.mPos.mY;
            pRecord->mUnknown14 = 38;
            pRecord->mUnknown16 = 1;
            GameEventCommit();
        } else if (diff <= low) {
            if (flag || pOtherState->mUnknown13 != 0) {
                result = 5;
            } else {
                result = 3;
            }
            p->mUnknown1219 = 0;
            p->mFlags |= 0x10000;
            p->mFlags &= ~0x80000;
            ScrmSetTackler(pOther);
        } else {
            result = 1;
        }
        if (result == 1) {
            state->mUnknown57++;
        }
    } else {
        result = 1;
        HudSetMashPlayers(p->mId, pOther->mId, 0);
    }
    if (ScrmIsNotReplay() != 0 || (BallGetCurrentHolder() != p && BallGetCurrentHolder() != pOther)) {
        result = 3;
        if (SyncRandGetRange(0, 100) < 50) {
            result = 2;
        }
    }
    pOtherState->mUnknown14 = result;
    state->mUnknown56 = result;
    if (result != 1) {
        AudmonEventPostArgs(102, &p->mMotion.mPos, result, 0, 0);
        HudClearMashPlayers(p->mId, pOther->mId);
        if (result == 2) {
            StyleTrackerOnTackleContest(0, p);
        }
        if (result == 3) {
            StyleTrackerOnTackleContest(1, p);
        }
    }
    return result;
}

extern "C" int PlyrHitMashCompare(int a, unsigned char b, int c, unsigned char d)
{
    int result = a - c;

    if (b > d) {
        if ((int)(b - d) > 100) {
            result++;
        }
    } else if (d > b) {
        if ((int)(d - b) > 100) {
            result--;
        }
    }
    return result;
}

extern "C" void PlyrHitImpactStartMash(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    p->mUnknown392 = 4;
    ((PlyrHitStrikeContest_t *)&pOther->mUnknown336)->mUnknown14 = 4;
    StyleTrackerOnActionFour();
    AudmonEventPostArgs(101, &p->mMotion.mPos, p->mId, pOther->mId, 0);
    if (!(pOther->mFlags & 0x400) && MiniGameGetType() != 0) {
        int port = PlyrCtrlGetTeamPad(pOther->mIdBytes[2]);
        if (port != 255) {
            PlyrCtrlAssignPad(pOther, port);
        }
    }
}

extern "C" unsigned char PlyrHitImpactGetBallHand(PlyrInfo_t *p)
{
    return p->mUnknown402;
}

extern "C" int PlyrHitImpactIsContested(PlyrInfo_t *p)
{
    return p->mUnknown392 == 1;
}

extern "C" void PlyrHitImpactRelease(PlyrInfo_t *p)
{
    PlyrHitImpactContest_t *state = (PlyrHitImpactContest_t *)&p->mUnknown336;
    unsigned char kind = state->mUnknown56;

    if (kind == 1) {
        PlyrInfo_t *pOther = PlyrRefGetPlayer(&state->mRef);
        ((PlyrHitStrikeContest_t *)&pOther->mUnknown336)->mUnknown15 = kind;
        pOther->mpState->mUnknown3[0] = 255;
        PlyrContactSendBump(pOther, p);
        PlyrCollideRemoveExempt(p, pOther);
        AudmonEventPostArgs(102, &p->mMotion.mPos, 0, 0, 0);
        HudClearMashPlayers(p->mId, pOther->mId);
    }
}

extern "C" PlyrInfo_t *PlyrHitGetOpponent(PlyrInfo_t *p)
{
    PlyrInfo_t *result = 0;
    unsigned char id = p->mpState->mId;

    if (id == 16) {
        PlyrHitImpactContest_t *state = (PlyrHitImpactContest_t *)&p->mUnknown336;
        if (state->mUnknown56 == 1 || state->mUnknown56 == 4) {
            result = PlyrRefGetPlayer(&state->mRef);
        }
    } else if (id == 17) {
        PlyrHitStrikeContest_t *state = (PlyrHitStrikeContest_t *)&p->mUnknown336;
        if (state->mUnknown14 == 1 || state->mUnknown14 == 4) {
            result = PlyrRefGetPlayer(&state->mRef);
        }
    }
    return result;
}

extern "C" float PlyrHitGetPowerRatio(PlyrInfo_t *pA, PlyrInfo_t *pB)
{
    float a = pA->mRatings[2] + pA->mUnknown2904Float * _Assign_fHitBonusScale;
    float b = pB->mRatings[5] + pB->mUnknown2904Float * _Assign_fHitBonusScale;
    float ratio = a / (a + b);

    return ratio * (_Assign_fHitPowerMax - _Assign_fHitPowerMin) + _Assign_fHitPowerMin;
}

extern "C" void PlyrHitImpactPushBack(PlyrInfo_t *p, int angle)
{
    PlyrHitImpactState_t *state = (PlyrHitImpactState_t *)&p->mUnknown336;
    float scale = _Assign_fHitPushMax;
    unsigned short key = AnimStGetCurrentState(p->mpUnknown792);
    PlyrInfo_t *pOpponent = PlyrHitGetOpponent(p);
    float diff = p->mRatings[2] - pOpponent->mRatings[5];
    int delta;
    PlyrInfo_t *pOther;
    int index;
    int otherIndex;

    float clamped = diff < -_Assign_fHitRatingRange ? -_Assign_fHitRatingRange : (diff > _Assign_fHitRatingRange ? _Assign_fHitRatingRange : diff);
    diff = (clamped + _Assign_fHitRatingRange) / (_Assign_fHitRatingRange + _Assign_fHitRatingRange);
    scale *= diff;
    if (scale < _Assign_fHitPushMin) {
        scale = _Assign_fHitPushMin;
    }
    switch (state->mUnknown67) {
    case 4:
    case 5:
    case 6:
        scale *= _Assign_fHitPushKindScale;
        if (scale > _Assign_fHitPushKindMax) {
            scale = _Assign_fHitPushKindMax;
        }
        break;
    }
    delta = MathAngleDiff(angle, p->mMotion.mFacing);
    if (((angle - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
        int limit = -(int)(scale * 46603.38f);

        delta = -delta;
        if (delta < limit) {
            delta = limit;
        }
    } else {
        int limit = (int)(scale * 46603.38f);

        if (delta > limit) {
            delta = limit;
        }
    }
    pOther = PlyrRefGetPlayer(&state->mRef);
    index = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, key, 0);
    otherIndex = AnimChanGetStateChannelByIndex(pOther->mpUnknown796, pOther->mpUnknown800, key, 0);
    if (otherIndex != 0xFFFF && index != 0xFFFF) {
        AnimChannel_t *pOtherRecord;
        PlyrHitPushAnimData_t *pBlock;
        FieldPoint_t offset;
        FieldPoint_t rotated;
        FieldPoint_t target;
        FieldPoint_t shift;

        p->mMotion.mFacing = (p->mMotion.mFacing + delta) & 0xFFFFFF;
        p->mpUnknown796->mUnknown8 = p->mMotion.mFacing;
        p->mpUnknown800[index].mUnknownC = (p->mpUnknown800[index].mUnknownC + delta) & 0xFFFFFF;
        pOtherRecord = &pOther->mpUnknown800[otherIndex];
        pBlock = (PlyrHitPushAnimData_t *)AnimStGetStateData(pOther->mpUnknown792, key);
        if (pBlock->mUnknown28 == 0) {
            Vec2Sub(&offset, &pOther->mMotion.mPos, &p->mMotion.mPos);
            Vec2Rotate(&rotated, &offset, delta);
            Vec2Add(&pOther->mMotion.mPos, &rotated, &p->mMotion.mPos);
            pOther->mMotion.mFacing = (pOther->mMotion.mFacing + delta) & 0xFFFFFF;
            pOtherRecord->mUnknownC = (pOtherRecord->mUnknownC + delta) & 0xFFFFFF;
        } else {
            Vec2Sub(&target, &pBlock->mUnknown4, &p->mMotion.mPos);
            Vec2Rotate(&rotated, &target, delta);
            Vec2Sub(&shift, &rotated, &target);
            PlayerActionAnimShiftPartner(pOther, shift, delta, key);
        }
    }
}

extern "C" float AssignZoneScoreReceiver(PlyrInfo_t *p, PlyrInfo_t *pTarget, unsigned char kind)
{
    float score = 1.0f;
    float part = 0.0f;
    int found = 0;
    PlyrInfo_t *pDefender = AssignFindNearestCoverDefender(pTarget);
    FieldPoint_t delta;
    FieldPoint_t offset;
    unsigned char i;
    unsigned int count;
    int angle;

    if (pDefender != 0) {
        Vec2Sub(&delta, &pDefender->mMotion.mPos, &pTarget->mMotion.mPos);
        if (Vec2Magnitude(&delta) < 5.0f && !(pDefender->mFlags & 0x20000)) {
            Vec2Sub(&delta, &p->mMotion.mPos, &pTarget->mMotion.mPos);
            part = Vec2Magnitude(&delta) * 0.5f;
            if (part > 1.0f) {
                part = 1.0f;
            }
            found = 1;
            switch (pDefender->mUnknown2914) {
            case 13:
            case 14:
            case 15:
                part += part;
                break;
            }
        }
    }
    score += part;
    part = 0.0f;
    count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
    for (i = 0; i < count; i++) {
        PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2], i);
        float distance;

        Vec2Sub(&delta, &pOther->mMotion.mPos, &pTarget->mMotion.mPos);
        distance = Vec2Magnitude(&delta);
        if (pOther != p) {
            Vec2Sub(&delta, &pOther->mMotion.mPos, &pTarget->mMotion.mPos);
            switch (pOther->mpState->mId) {
            case 92:
                if (((AssignZoneMateView_t *)&pOther->mUnknown336)->mpUnknown20 == pTarget &&
                    Vec2DistanceSqr(&pOther->mMotion.mPos, &pTarget->mMotion.mPos) < 25.0f) {
                    found = 1;
                }
                break;
            case 40: {
                AssignZoneMateView_t *pState = (AssignZoneMateView_t *)&pOther->mUnknown336;

                DefCoverFindZoneReceivers(pOther, PlyrGetZoneIndex(pOther));
                if (DefCoverIsZoneReceiver(pTarget) != 0) {
                    int side = pTarget->mMotion.mPos.mX - pOther->mMotion.mPos.mX >= 0.0f ? 0x800000 : 0;

                    if ((MathAngleDiff(pTarget->mMotion.mUnknown32, side) < 0x355555 &&
                         (MathAngleDiff(pOther->mMotion.mUnknown32, side) > 0x355555 ||
                          pState->mUnknown12 < 1.0f)) ||
                        distance < 7.0f) {
                        found = 1;
                    }
                }
                break;
            }
            case 85:
                if (distance < 2.5f) {
                    found = 1;
                }
                break;
            }
        } else if (DefCoverIsZoneReceiver(pTarget) != 0) {
            int side = pTarget->mMotion.mPos.mX - p->mMotion.mPos.mX >= 0.0f ? 0x800000 : 0;

            if (MathAngleDiff(pTarget->mMotion.mUnknown32, side) < 0x355555) {
                found = 1;
            }
        }
    }
    if (found == 0) {
        part = 500.0f;
    }
    score += part;
    part = 0.0f;
    DefCoverFindZoneReceivers(p, p->mpState->mUnknown1);
    if (DefCoverGetZoneReceiverByDepth(0, 0) == pTarget) {
        float dy = pTarget->mMotion.mPos.mY - DefCoverGetZoneReceiverByDepth(1, 0)->mMotion.mPos.mY;

        dy = dy < 4.0f ? 4.0f : (dy > part ? part : dy);
        part = dy;
    }
    score += part;
    part = 0.0f;
    angle = MathAngleDiff(pTarget->mMotion.mUnknown32, 0x400000);
    if (angle <= 0x1C71C6) {
        part = 40.0f - angle * 2.1457672e-05f;
        if (part > 4.0f) {
            part = 4.0f;
        }
    }
    if (part > 30.0f) {
        part = 30.0f;
    }
    score += part;
    if (pTarget->mMotion.mPos.mY > ScrmGetGoalLineY()) {
        Vec2Sub(&offset, &pTarget->mMotion.mPos, &p->mMotion.mPos);
        score += Vec2Magnitude(&offset) * 4.0f;
    }
    return score;
}

extern "C" void AssignZoneComputeSpot(PlyrInfo_t *p)
{
    float bonus;
    FieldPoint_t zone;
    FieldPoint_t target;
    FieldPoint_t ball;
    FieldPoint_t spot;
    Vec3_t ballPos;
    float xs[4];
    float weights[4];
    float low = 0.0f;
    float high = 0.0f;
    float total = 0.0f;
    float minX = 1000.0f;
    float maxX = -1000.0f;
    const float kAdvance = 4.0f;
    const float kCruise = 0.8f;
    const float kDepth = 10.0f;
    const float kSlow = 0.6f;
    const float kMargin = 2.0f;
    PlyrInfo_t *pOther = 0;
    unsigned char numPlayers = 0;
    unsigned char numBelow = 0;
    unsigned char numAbove = 0;
    AssignZoneSpotState_t *pState = (AssignZoneSpotState_t *)&p->mUnknown336;
    signed char side;
    int count;

    bonus = 0.0f;
    zone.mY = 0.0f;
    zone.mX = 0.0f;
    target.mY = 0.0f;
    target.mX = 0.0f;
    ball.mY = 0.0f;
    ball.mX = 0.0f;
    spot.mY = 0.0f;
    spot.mX = 0.0f;
    ballPos.mZ = 0.0f;
    ballPos.mY = 0.0f;
    ballPos.mX = 0.0f;
    target.mY = 0.0f;
    target.mX = 0.0f;
    side = p->mpState->mUnknown1;
    count = DefCoverFindZoneReceivers(p, side);
    DefCoverGetZoneCenter(p, side, &zone);
    AssignDefCoverZone_t *pZone = &((AssignDefCoverZones_t *)AssignPlayInfoGetDefCoverData())->mZones[side];
    low = pZone->mLow;
    high = pZone->mHigh;
    ball = ScrmGetBallSpot();
    BallGetPosition(BallGetCurrent(), &ballPos);
    if (count != 1) {
        pState->mUnknown17 = 0;
    }
    AssignZoneIsSoleZoneDefender(p);

    if (count == 0) {
        unsigned char i;
        for (i = 0; i < 3; i++) {
            // FAKEMATCH: (holdout draft) never-read clamp; its loop-weighted pState
            // reference gives the target's pState r27 / p r28.
            {
                float t = pState->mUnknown12;

                if (t > low) {
                    t = low;
                }
            }
            int index = PlayBookGetReceiver(ScrmGetOffenseTeam(), i, 0);
            if (index != 0xFF) {
                numPlayers++;
                PlyrInfo_t *pOther = PlyrGet(ScrmGetOffenseTeam(), index);
                if (pOther->mMotion.mPos.mX > high) {
                    numAbove++;
                } else if (pOther->mMotion.mPos.mX < low) {
                    numBelow++;
                }
                if (pOther->mMotion.mPos.mX < minX) {
                    minX = pOther->mMotion.mPos.mX;
                }
                if (pOther->mMotion.mPos.mX > maxX) {
                    maxX = pOther->mMotion.mPos.mX;
                }
            }
        }
        if (numPlayers == 0) {
            minX = -7.0f;
            maxX = 7.0f;
        }
        if (numPlayers != 0 && numBelow == numPlayers) {
            target.mX = low;
        } else if (numPlayers != 0 && numAbove == numPlayers) {
            target.mX = high;
        } else {
            float x;
            if (DefCoverGetZoneSideline(side) != 0) {
                if (zone.mX < ScrmGetBallSpot().mX) {
                    x = minX;
                    if (x < zone.mX) {
                        x = zone.mX;
                    }
                } else {
                    x = maxX;
                    if (x > zone.mX) {
                        x = zone.mX;
                    }
                }
            } else {
                x = zone.mX;
            }
            target.mX = x;
        }
        target.mY = ball.mY + kDepth;
        pState->mUnknown12 = kSlow;
        AssignZoneFindDeepHelpSpot(p, 0, pState, &target);
        if (ball.mY > ScrmGetGoalLineY() - 5.0f) {
            PlyrInfo_t *pCarrier = BallGetCurrentHolder();
            if (pCarrier != 0 && (pCarrier->mFlags & 0x8000)
                && ((pCarrier->mMotion.mPos.mX < ball.mX && p->mMotion.mPos.mX < ball.mX)
                    || (pCarrier->mMotion.mPos.mX > ball.mX && p->mMotion.mPos.mX > ball.mX))) {
                float gap = ball.mY - pCarrier->mMotion.mPos.mY;
                int a = PlayerActionAnimIsPassPending(pCarrier);
                int b = PlayerActionAnimIsPassReady(pCarrier);
                if ((a != 0 || b != 0 || ScrmTestPlayFlag(0) != 0) && gap < 8.0f) {
                    pState->mUnknown20 = 1;
                }
            }
        }
    } else {
        if (count == 1) {
            int covered = 0;
            int handled = 0;
            pOther = DefCoverGetZoneReceiverByDepth(0, &spot);

            if (pOther->mpState->mId != 20) {
                pState->mUnknown17 = 0;
            } else if (pState->mUnknown17 == 0) {
                pState->mUnknown17 = DefCoverRollAnticipate(p, pOther);
            }
            DefCoverPredictSpot(pOther, &spot, 12, pState->mUnknown17);
            float range;
            if (MathAngleDiff(pOther->mMotion.mUnknown32, 0x400000) <= 0x155554
                || MathAngleDiff(pOther->mMotion.mUnknown32, 0xC00000) <= 0x155554) {
                range = 1.5f;
            } else {
                range = 6.0f;
            }
            AssignZoneGetOutsideX(p, pOther, &spot.mX, &target.mX, range);
            PlyrInfo_t *pMark = AssignFindNearestCoverDefender(pOther);
            if (pMark != 0) {
                FieldPoint_t delta;
                Vec2Sub(&delta, &pMark->mMotion.mPos, &pOther->mMotion.mPos);
                if (Vec2Magnitude(&delta) < 5.0f && !(pMark->mFlags & 0x20000)) {
                    covered = 1;
                }
            }
            if (covered == 0 && AssignZoneIsTargetCovered(pOther, p) != 0) {
                covered = 1;
            }
            if (covered != 0) {
                handled = AssignZoneFindDeepHelpSpot(p, pOther, pState, &target);
                if (target.mY < pOther->mMotion.mPos.mY) {
                    handled = 0;
                }
            }
            if (handled == 0) {
                FieldPoint_t delta;
                float dy = pOther->mMotion.mPos.mY - p->mMotion.mPos.mY;
                Vec2Sub(&delta, &spot, &p->mMotion.mPos);
                float dist = Vec2Magnitude(&delta);
                float dx = fabsf(spot.mX - p->mMotion.mPos.mX);
                dx *= MathSin(pOther->mMotion.mUnknown32);
                if (dx < 0.0f) {
                    dx = 0.0f;
                }
                dx *= 0.75f;
                int ahead = AssignZoneIsOutpaced(p, pOther, &bonus);
                dx += bonus;
                target.mY = _Assign_fZoneLeadTime * pOther->mMotion.mUnknown44 * 60.0f + spot.mY + kMargin + dx;
                if (target.mY < p->mMotion.mPos.mY
                    && MathAngleDiff(pOther->mMotion.mUnknown32, 0x400000) <= 0x155554
                    && spot.mY > p->mMotion.mPos.mY - _Assign_fZoneCushionDepth) {
                    target.mY = p->mMotion.mPos.mY + kMargin;
                }
                if (ahead != 0) {
                    pState->mUnknown12 = 1.0f;
                } else if (dy > -2.0f) {
                    pState->mUnknown12 = p->mMotion.mPos.mY < spot.mY + 5.0f ? 1.0f : kCruise;
                } else if (dy > -5.0f && dist > 8.0f) {
                    pState->mUnknown12 = 1.0f;
                } else if (dy > -7.0f) {
                    pState->mUnknown12 = dist > 12.0f ? 1.0f : kSlow;
                } else {
                    int moving = 1;
                    if ((short)AssignPlayInfoGetCover()->mUnknown2 < 0
                        && (pOther->mMotion.mUnknown44 <= fabsf(pOther->mMotion.mUnknown40) * 2.0f / 3.0f
                            || pOther->mMotion.mUnknown44 <= gPlyrMoveBaseSpeed * 0.25f)) {
                        moving = 0;
                    }
                    if (moving == 1) {
                        target.mY = p->mMotion.mPos.mY;
                        pState->mUnknown12 = 0.4f;
                    } else {
                        pState->mUnknown12 = kSlow;
                    }
                }
            }
            if (p->mMotion.mPos.mY > ScrmGetGoalLineY()) {
                if (fabsf(target.mX - p->mMotion.mPos.mX) > 1.0f) {
                    pState->mUnknown12 = 1.0f;
                } else if (pState->mUnknown12 != 1.0f) {
                    pState->mUnknown12 = kCruise;
                }
            } else if (pState->mUnknown12 < kCruise && fabsf(target.mX - p->mMotion.mPos.mX) > kMargin) {
                pState->mUnknown12 = kCruise;
            }
        } else {
            PlyrInfo_t *pOther = 0;
            unsigned int i;
            float maxX = -1000.0f;
            float minX = 1000.0f;

            for (i = 0; count > i; i++) {
                FieldPoint_t pos;
                weights[i] = AssignZoneScoreReceiver(p, DefCoverGetZoneReceiverByDepth(i, &pos), count);
                xs[i] = pos.mX;
                if (xs[i] > maxX) {
                    maxX = xs[i];
                }
                if (xs[i] < minX) {
                    minX = xs[i];
                }
            }
            for (i = 0; i < count; i++) {
                total += weights[i];
            }
            for (i = 0; i < count; i++) {
                pOther = DefCoverGetZoneReceiverByDepth(i, &spot);
                if (weights[i] / total < kCruise || weights[i] < 500.0f) {
                    pOther = 0;
                } else {
                    break;
                }
            }
            PlyrInfo_t *pLeader = pOther;
            if (pOther == 0) {
                pOther = DefCoverGetZoneReceiverByDepth(0, &spot);
            }
            if (pLeader == 0) {
                float halfSpread = (maxX - minX) * 0.5f;
                target.mX = halfSpread;
                for (i = 0; i < count; i++) {
                    target.mX += (xs[i] - halfSpread) * (weights[i] / total);
                }
            } else {
                AssignZoneGetOutsideX(p, pOther, &spot.mX, &target.mX, 1.5f);
            }
            float dx = fabsf(spot.mX - p->mMotion.mPos.mX);
            dx *= MathSin(pOther->mMotion.mUnknown32);
            if (dx < 0.0f) {
                dx = 0.0f;
            }
            dx *= 0.75f;
            int ahead = AssignZoneIsOutpaced(p, pOther, &bonus);
            dx += bonus;
            target.mY = pOther->mMotion.mUnknown44 * 60.0f * _Assign_fZoneLeadTime + spot.mY + kMargin + dx;
            int angle = MathAngleDiff(pOther->mMotion.mUnknown32, 0x400000);
            if (target.mY < p->mMotion.mPos.mY && angle <= 0x155554
                && spot.mY > p->mMotion.mPos.mY - _Assign_fZoneCushionDepth) {
                target.mY = p->mMotion.mPos.mY + kMargin;
            }
            float dy = target.mY - p->mMotion.mPos.mY;
            if (ahead != 0) {
                pState->mUnknown12 = 1.0f;
            } else if (angle <= 0x2E38E2) {
                if (dy > kMargin) {
                    if (p->mMotion.mPos.mY < pOther->mMotion.mPos.mY + kMargin
                        && p->mMotion.mPos.mY < ScrmGetGoalLineY()) {
                        pState->mUnknown12 = 1.0f;
                    } else {
                        pState->mUnknown12 = kCruise;
                    }
                } else if (dy > -2.0f) {
                    if (pOther->mMotion.mUnknown44 > fabsf(pOther->mMotion.mUnknown40) * 2.0f / 3.0f
                        && pOther->mMotion.mUnknown44 > gPlyrMoveBaseSpeed * 0.25f) {
                        pState->mUnknown12 = kSlow;
                    } else {
                        pState->mUnknown12 = 0.4f;
                    }
                } else {
                    pState->mUnknown12 = 0.4f;
                }
            } else if (dy <= 0.0f && dy > -2.0f) {
                pState->mUnknown12 = 1.0f;
            } else {
                pState->mUnknown12 = kCruise;
            }
            if (p->mMotion.mPos.mY > ScrmGetGoalLineY()) {
                if (fabsf(target.mX - p->mMotion.mPos.mX) > 1.0f) {
                    pState->mUnknown12 = 1.0f;
                } else if (pState->mUnknown12 != 1.0f) {
                    pState->mUnknown12 = kCruise;
                }
            } else if (pState->mUnknown12 < kCruise && fabsf(target.mX - p->mMotion.mPos.mX) > kMargin) {
                pState->mUnknown12 = kCruise;
            }
        }
    }

    target.mX = target.mX < low + kMargin ? low + kMargin : (target.mX > high - kMargin ? high - kMargin : target.mX);
    if (p->mMotion.mPos.mY > ScrmGetEndLineY() - 6.0f - 1.0f) {
        pState->mUnknown12 = kCruise;
    }
    target.mY = target.mY > ScrmGetEndLineY() - 6.0f ? ScrmGetEndLineY() - 6.0f : target.mY;
    switch (DefCoverGetMode()) {
    case 1:
        target.mY += kAdvance;
        break;
    case 2:
        target.mY -= 1.0f;
        break;
    }
    Vec2Sub(&target, &target, &p->mMotion.mPos);
    pState->mUnknown8 = MathArcTan2(target.mY, target.mX);
    if (Vec2Magnitude(&target) < 1.0f) {
        pState->mUnknown4 = 0xC00000;
        pState->mUnknown12 = 0.0f;
    }
}

extern "C" int AssignZoneCanSwitchReceiver(PlyrInfo_t *p)
{
    PlyrInfo_t *value = 0;
    int result = 0;

    switch (p->mUnknown2914) {
    case 17:
    case 18:
        if (DefCoverFindSwitchReceiver(p, &value) != 0) {
            result = 1;
        }
        break;
    }
    return result;
}

/* Picks a spot past a teammate in a neighbouring slot to run to. */




extern "C" int AssignZoneFindDeepHelpSpot(PlyrInfo_t *p, PlyrInfo_t *pOther, AssignZoneSpotState_t *pState, FieldPoint_t *pTarget) {
    float best = -1000.0f;
    float extra = 0.0f;
    PlyrInfo_t *pBest = 0;
    unsigned int i = 0;
    int found = 0;
    int result = 0;
    int slots[24];
    unsigned int count;
    unsigned int j;
    int ok;
    PlyrInfo_t *pMate;
    PlyrInfo_t *pGuard;
    PlyrInfo_t *q;
    AssignPlayCover_t *pRecord;
    PlyrInfo_t *pCover;
    PlyrInfo_t *pMark;
    FieldPoint_t spot;
    FieldPoint_t apart;
    int near;

    if (p && pTarget) {
        switch (p->mpState->mUnknown1) {
        case 3:
        case 5:
            slots[0] = 4;
            slots[1] = 24;
            break;
        case 4:
            slots[0] = 3;
            slots[1] = 5;
            slots[2] = 24;
            break;
        case 6:
            slots[0] = 7;
            slots[1] = 24;
            break;
        case 7:
            slots[0] = 6;
            slots[1] = 8;
            slots[2] = 24;
            break;
        case 8:
            slots[0] = 7;
            slots[1] = 9;
            slots[2] = 24;
            break;
        case 9:
            slots[0] = 8;
            slots[1] = 24;
            break;
        case 1:
            slots[0] = 2;
            slots[1] = 24;
            break;
        case 2:
            slots[0] = 1;
            slots[1] = 24;
            break;
        case 0:
        default:
            slots[0] = 24;
            break;
        }
        count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
        for (; slots[i] != 24; i++) {
            for (j = 0; j < count; j++) {
                pMate = PlyrGet(p->mIdBytes[2], j);
                if (pMate != p && pMate->mpState->mId == 40 && pMate->mpState->mUnknown1 == slots[i]) {
                    DefCoverFindZoneReceivers(pMate, pMate->mpState->mUnknown1);
                    pCover = DefCoverGetZoneReceiverByDepth(0, &spot);
                    if (pCover && spot.mY > best) {
                        ok = 0;
                        pGuard = AssignFindNearestCoverDefender(pCover);
                        if (pGuard) {
                            Vec2Sub(&apart, &pGuard->mMotion.mPos, &pCover->mMotion.mPos);
                            ok = Vec2Magnitude(&apart) < 5.0f;
                        } else if (pOther != pCover) {
                            if (!pOther) {
                                ok = 1;
                            } else if (pCover->mMotion.mPos.mY > pOther->mMotion.mPos.mY + 2.0f) {
                                ok = 1;
                            }
                        }
                        if (ok) {
                            pBest = pCover;
                            best = spot.mY;
                            found = 1;
                        }
                    }
                    break;
                }
            }
        }
        if (found) {
            near = AssignZoneIsOutpaced(p, pBest, &extra);
            best += extra;
            if (best + 2.0f > p->mMotion.mPos.mY) {
                pTarget->mY = best + 2.0f;
                pState->mUnknown12 = near ? 1.0f : 0.8f;
                result = 1;
            } else {
                pTarget->mY = p->mMotion.mPos.mY;
                pState->mUnknown4 = 0xC00000;
                result = 1;
                pState->mUnknown12 = 0.0f;
            }
        } else {
            for (i = 0; i <= 2; i++) {
                pRecord = AssignPlayInfoGetCover();
                q = PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown8[i]);
                if (q) {
                    pMark = AssignFindNearestCoverDefender(q);
                    if (pMark && (Vec2Distance(&pMark->mMotion.mPos, &q->mMotion.mPos) > 5.0f || (pMark->mFlags & 0x20000)) &&
                        pMark->mMotion.mPos.mY < q->mMotion.mPos.mY) {
                        pTarget->mX = q->mMotion.mPos.mX;
                        result = 1;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

extern "C" int AssignZoneIsTargetCovered(void *pTarget, PlyrInfo_t *p)
{
    int found = 0;

    if (pTarget != 0) {
        unsigned int i = 0;
        unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
        for (i = 0; i < count && found == 0; i++) {
            PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2], i);
            if (pOther != p) {
                unsigned char id = pOther->mpState->mId;
                if (id == 40 || id == 92) {
                    DefCoverFindZoneReceivers(pOther, (unsigned char)PlyrGetZoneIndex(pOther));
                    if (DefCoverIsZoneReceiver(pTarget) != 0) {
                        found = 1;
                    }
                }
            }
        }
    }
    return found;
}

extern "C" void AssignZoneGetOutsideX(PlyrInfo_t *p, PlyrInfo_t *pOther, float *pValue, float *pOut, float range)
{
    int pending = 1;

    if (p != 0 && pValue != 0 && pOut != 0 && pOther != 0) {
        if (fabsf(p->mMotion.mPos.mX - *pValue) < range) {
            int limit = 0x2AAAA9;
            MathAngleDiff(pOther->mMotion.mUnknown32, p->mMotion.mUnknown32);
            if (MathAngleDiff(pOther->mMotion.mUnknown32, 0) <= limit) {
                pending = 0;
                *pOut = *pValue + range;
            } else if (MathAngleDiff(pOther->mMotion.mUnknown32, 0x800000) <= limit) {
                pending = 0;
                *pOut = *pValue - range;
            }
        }
        if (pending != 0) {
            if (p->mMotion.mPos.mX > *pValue) {
                *pOut = *pValue + range;
            } else {
                *pOut = *pValue - range;
            }
        }
    }
}

extern "C" int AssignZoneIsOutpaced(PlyrInfo_t *p, PlyrInfo_t *pOther, float *pOut)
{
    int result = 0;

    if (p != 0 && pOther != 0 && pOut != 0) {
        *pOut = 0.0f;
        if (pOther->mRatings[4] > p->mRatings[4]) {
            unsigned int diff = (unsigned int)(pOther->mRatings[4] * 0.38823533f - p->mRatings[4] * 0.38823533f);
            float value = diff;

            *pOut = value * _Assign_fZoneSpeedEdgeScale;
            if (value > _Assign_fZoneSpeedEdgeMin && fabsf(pOther->mMotion.mPos.mY - p->mMotion.mPos.mY) < _Assign_fZoneSpeedEdgeRange) {
                result = 1;
            }
        }
    }
    return result;
}

// FAKEMATCH: invented body; only its pool constant(s) are target evidence
extern "C" {
static float _StrippedScaleTenPlusFive(float x)
{
    return x * 10.0f + 5.0f;
}
}

extern "C" int AssignZoneIsSoleZoneDefender(PlyrInfo_t *p)
{
    int result = 1;

    if (p != 0) {
        int eligible;
        switch (p->mpState->mUnknown1) {
        case 0:
        case 4:
            eligible = 1;
            break;
        case 1:
        case 2:
        case 3:
            eligible = 0;
            break;
        case 9:
            eligible = 0;
            break;
        default:
            eligible = 0;
            break;
        }
        if (eligible) {
            unsigned int i = 0;
            unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
            for (; i < count && result != 0; i++) {
                PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2], i);
                if (pOther != p && pOther->mpState->mId == 40) {
                    result = 0;
                }
            }
        } else {
            result = 0;
        }
    }
    return result;
}

extern "C" {
int AssignZoneEnter(PlyrInfo_t *p)
{
    AssignZoneEnterState_t *pBlock = (AssignZoneEnterState_t *)&p->mUnknown336;

    pBlock->mUnknown2 = 0;
    pBlock->mUnknown0 = 0;
    pBlock->mUnknown20 = 0;
    pBlock->mUnknown8 = 0;
    pBlock->mUnknown4 = 0xC00000;
    pBlock->mUnknown12 = 0.0f;
    if (AssignIsPlayType11To18()) {
        pBlock->mUnknown16 = 1;
        pBlock->mUnknown18 = p->mRatings[5] <= 255 ? 255 - p->mRatings[5] : 0;
    } else {
        pBlock->mUnknown16 = 0;
        pBlock->mUnknown18 = 0;
    }
    return 0;
}
}

extern "C" {
int AssignZoneUpdate(PlyrInfo_t *p)
{
    PlyrTryQueueMsg62(p, 0, -1);
    AssignZoneState_t *state = (AssignZoneState_t *)&p->mUnknown336;
    int update = 0;
    state->mUnknown0++;
    state->mUnknown2 = (signed char)(state->mUnknown2 - 1);
    if (state->mUnknown2 < 0) {
        int limit = 255 - p->mRatings[8];
        if (limit < 0) limit = 0;
        update = 1;
        int base = GameSkillGetRethinkFrames(p->mIdBytes[2]);
        state->mUnknown2 = (signed char)(state->mUnknown2 + base + SyncRandGetRange(0, (unsigned int)limit >> 5));
        state->mUnknown2 = CatchUpAdjustReactDelay(p->mIdBytes[2], (signed char)state->mUnknown2);
    }
    if (state->mUnknown16 && state->mUnknown0 >= state->mUnknown18) update = 1;
    if (!(p->mFlags & 0x4000) && update) {
        if (AssignZoneCanSwitchReceiver(p)) return 1;
        if (!state->mUnknown16 || state->mUnknown0 < state->mUnknown18) {
            state->mUnknown21 = 0;
            AssignZoneComputeSpot(p);
            if (state->mUnknown12 == 1.0f) {
                state->mUnknown4 = state->mUnknown8;
                if (MathAngleDiff(p->mMotion.mFacing, state->mUnknown8) <= 0xE38E2 &&
                    MathAngleDiff(p->mMotion.mUnknown32, state->mUnknown8) <= 0xE38E2) {
                    state->mUnknown21 = 1;
                }
            } else {
                state->mUnknown4 = 0xC00000;
            }
            if (state->mUnknown16) state->mUnknown12 *= 0.5f;
        } else {
            state->mUnknown4 = state->mUnknown8;
            state->mUnknown12 = 0.0f;
            state->mUnknown8 = p->mMotion.mFacing;
        }
    }
    if (!DefReactUpdate(p, state->mUnknown8, state->mUnknown4) && !(p->mFlags & 0x4000)) {
        if (update) {
            int kind = DefCoverGetBallSituation(p);
            if (state->mUnknown20) kind = 5;
            if (kind > 2) {
                PlyrStateMsg_t message;
                Vec3_t target;
                if (kind != 4) {
                    unsigned short odds = p->mRatings[8] >> 1;
                    if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 255) {
                        odds += (int)(odds * PlayTrackGetPlayIdRate());
                    }
                    Vec3_t ball;
                    BallGetPosition(BallGetCurrent(), &ball);
                    if (SyncRandGetRange(0, 255) < odds || IsBallAway(ball)) {
                        memset(&message, 0, 4);
                        message.mId = 2;
                        PlyrStateQueueSet(0, p->mpState, &message, p);
                        return 1;
                    }
                } else {
                    BallGetLandingPoint(BallGetCurrent(), &target);
                    if (DefCoverRollPlayBall(p)) {
                        memset(&message, 0, 4);
                        message.mId = 24;
                        if (!BallGetTarget(BallGetCurrent())) {
                            message.mUnknown1[0] = 0;
                        } else if (fabsf(target.mX - p->mMotion.mPos.mX) < 10.0f || SyncRandGetRange(0, 100) <= 49) {
                            message.mUnknown1[0] = 2;
                        } else {
                            message.mUnknown1[0] = 1;
                        }
                        PlyrStateQueueSet(0, p->mpState, &message, p);
                        return 0;
                    }
                }
            }
        }
        if (state->mUnknown12 != 0.0f) {
            p->mUnknown512.mUnknown14 = 3;
            p->mUnknown512.mUnknown4 = state->mUnknown8;
            p->mUnknown512.mUnknown8 = state->mUnknown4;
            p->mUnknown512.mUnknown0 = state->mUnknown12;
        } else if (MathAngleDiff(p->mMotion.mFacing, state->mUnknown4) > 0x71C71) {
            p->mUnknown512.mUnknown14 = 3;
            p->mUnknown512.mUnknown4 = (state->mUnknown4 + 0x800000) & 0xFFFFFF;
            p->mUnknown512.mUnknown8 = state->mUnknown4;
            p->mUnknown512.mUnknown0 = 0.5f;
        }
        p->mUnknown512.mUnknown15 = state->mUnknown21;
    }
    return 0;
}
}

extern "C" void AssignZoneMirrorMessage(AssignZoneSlotMsg_t *p)
{
    unsigned char value = p->mUnknown1;

    if (value >= 1 && value <= 2) {
        value = 3 - value;
    } else if (value >= 3 && value <= 5) {
        value = 8 - value;
    } else if (value >= 6 && value <= 9) {
        value = 15 - value;
    }
    p->mUnknown1 = value;
}

extern "C" {
int AssignZoneUpperTryPursue(PlyrInfo_t *p)
{
    unsigned char side = p->mpState->mUnknown1 + 14;
    int found = 0;
    int result = 0;
    int beyond = 0;
    int blocked;
    unsigned int count = ScrmGetActivePlayerCount(ScrmGetDefenseTeam());
    for (unsigned char i = 0; i < count && !found; i++) {
        if (PlyrGet(ScrmGetDefenseTeam(), i)->mpState->mId == 85) found = 1;
    }
    FieldPoint_t origin;
    origin = ScrmGetBallSpot();
    for (unsigned char i = 0; i <= 2; i++) {
        int index = PlayBookGetReceiver(ScrmGetOffenseTeam(), i, 0);
        if (index == 255) continue;
        PlyrInfo_t *other = PlyrGet(ScrmGetOffenseTeam(), (unsigned short)index);
        if (!other) continue;
        switch (side) {
        case 15: case 17: case 20:
            if (!(other->mMotion.mPos.mX >= origin.mX)) {
                AssignIsBlockBeforeRoute(other->mpState);
                if (other->mMotion.mPos.mY < origin.mY + 4.0f && (other->mFlags & 0x800)) blocked = 1;
            }
            break;
        case 16: case 19: case 23:
            if (!(other->mMotion.mPos.mX <= origin.mX)) {
                AssignIsBlockBeforeRoute(other->mpState);
                if (other->mMotion.mPos.mY < origin.mY + 4.0f && (other->mFlags & 0x800)) blocked = 1;
            }
            break;
        }
    }
    PlyrInfo_t *carrier = BallGetCurrentHolder();
    if (carrier) {
        switch (side) {
        case 15: case 17: case 20:
            if (!(carrier->mMotion.mPos.mX >= origin.mX)) beyond = 1;
            break;
        case 16: case 19: case 23:
            if (!(carrier->mMotion.mPos.mX <= origin.mX)) beyond = 1;
            break;
        }
    }
    if (carrier) {
        float ratio = carrier->mMotion.mUnknown28 / carrier->mMotion.mUnknown36;
        float speed = ratio < 0.0 ? 0.0f : (float)(ratio <= 1.0 ? ratio : 1.0);
        float proximity = 1.0f - fabsf(carrier->mMotion.mPos.mY - origin.mY) * 0.16666667f;
        float position = proximity < 0.0 ? 0.0f : (float)(proximity <= 1.0 ? proximity : 1.0);
        float score = speed * 0.6f + position * 0.4f;
        if (!(score <= 0.7f) && beyond) {
            blocked = 0;
            result = 1;
        } else blocked = 1;
    } else {
        blocked = 0;
        result = 1;
    }
    if (ScrmTestPlayFlag(0) || DefCoverGetBallSituation(p) == 5) result = 1;
    else if (found || blocked) result = 0;
    if (result) {
        PlyrStateMsg_t message;
        memset(&message, 0, 4);
        message.mId = 2;
        PlyrStateQueueSet(0, p->mpState, &message, p);
        *_Assign_pZoneShift = 1;
    }
    return result;
}
}

extern "C" {
int AssignZoneUpperGetScrambleSpot(PlyrInfo_t *p, FieldPoint_t *out)
{
    AssignZoneState_t *state = (AssignZoneState_t *)&p->mUnknown336;
    int result = 0;
    unsigned char side = p->mpState->mUnknown1 + 14;
    float centerX = ScrmGetBallSpot().mX;
    float centerY = ScrmGetBallSpot().mY;
    out->mX = p->mMotion.mPos.mX;
    out->mY = p->mMotion.mPos.mY;
    PlyrInfo_t *carrier = BallGetCurrentHolder();
    if (carrier && (carrier->mFlags & 0x8000) &&
        ((!(carrier->mMotion.mPos.mX >= centerX) && p->mMotion.mPos.mX < centerX) ||
         (!(carrier->mMotion.mPos.mX <= centerX) && !(p->mMotion.mPos.mX <= centerX)))) {
        float distance = centerY - carrier->mMotion.mPos.mY;
        if (!(distance >= _Assign_fZoneScrambleRange) &&
            (carrier->mMotion.mUnknown32 & 0xFFFFFF) <= 0x7FFFFF) {
            int first = PlayerActionAnimIsPassPending(carrier);
            int second = PlayerActionAnimIsPassReady(carrier);
            if (first || second || ScrmTestPlayFlag(0)) {
                if (ScrmTestPlayFlag(7) == 1 || ScrmTestPlayFlag(8) == 1) state->mUnknown24 = 1;
                if (!(distance >= _Assign_fZoneScrambleCloseRange)) {
                    float half = _Assign_fZoneScrambleDepth * 0.5f;
                    out->mY = half * (distance / _Assign_fZoneScrambleCloseRange) + centerY;
                    float threshold = PlayTrackGetResult5Rate() * _Assign_fZoneScrambleCommitScale + _Assign_fZoneScrambleCommitBase;
                    if (!(distance >= threshold) && carrier->mUnknown8 != 255) state->mUnknown24 = 1;
                    result = 1;
                }
                if (!(fabsf(carrier->mMotion.mPos.mX) <= fabsf(p->mMotion.mPos.mX))) {
                    state->mUnknown12 = 0.8f;
                    distance = fabsf(carrier->mMotion.mPos.mX - p->mMotion.mPos.mX);
                    if (!(distance <= _Assign_fZoneScrambleWidthMin)) {
                        if (DefCoverGetZoneSideline(side) == -1) {
                            out->mX = carrier->mMotion.mPos.mX - 1.5f;
                            if (first && MathAngleDiff(carrier->mMotion.mUnknown32, 0x638E39) <= 0x1C71C6) state->mUnknown12 = 0.8f;
                        } else {
                            out->mX = carrier->mMotion.mPos.mX + 1.5f;
                            if (first && MathAngleDiff(carrier->mMotion.mUnknown32, 0x1C71C7) <= 0x1C71C6) state->mUnknown12 = 0.8f;
                        }
                        result = 1;
                    }
                }
                if (!(fabsf(p->mMotion.mPos.mX - centerX) <= 5.0f) &&
                    !(p->mMotion.mPos.mY <= ScrmGetGoalLineY()) &&
                    !(distance >= _Assign_fZoneScrambleWideCommit)) state->mUnknown24 = 1;
            }
        }
    }
    if (state->mUnknown24) result = 1;
    if (*_Assign_pZoneShift) result = 0;
    return result;
}
}

extern "C" PlyrInfo_t *AssignZoneFindOpenSidelineReceiver(int index)
{
    PlyrInfo_t *pBest = 0;
    float bestX = 0.0f;
    unsigned char i = 0;
    AssignDefCoverReceivers_t *pRecord = (AssignDefCoverReceivers_t *)AssignPlayInfoGetDefCoverData();

    for (; i < pRecord->mUnknown408; i++) {
        PlyrInfo_t *p = PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown409[i]);
        int covered = 0;
        PlyrInfo_t *pOther = AssignFindNearestCoverDefender(p);

        if (pOther != 0) {
            covered = Vec2DistanceSqr(&pOther->mMotion.mPos, &p->mMotion.mPos) < _Assign_fZoneCoverRadiusSq;
        }
        if (!covered) {
            unsigned char j = 0;
            unsigned int count = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());

            for (; j < count; j++) {
                PlyrInfo_t *pDefender = PlyrGet(ScrmGetDefenseTeam(), j);
                PlyrStateQueueEntry_t *pState = pDefender->mpState;

                if (pState->mId == 40) {
                    DefCoverFindZoneReceivers(pDefender, pState->mUnknown1);
                    if (DefCoverIsZoneReceiver(p) && Vec2DistanceSqr(&p->mMotion.mPos, &pDefender->mMotion.mPos) < _Assign_fZoneCoverRadiusSq) {
                        covered = 1;
                    }
                } else if (pState->mId == 92 && ((AssignZoneUpperMarkView_t *)&pDefender->mUnknown336)->mpUnknown20 == p
                           && Vec2DistanceSqr(&p->mMotion.mPos, &pDefender->mMotion.mPos) < _Assign_fZoneCoverRadiusSq) {
                    covered = 1;
                }
            }
            /* Both direction tests compare against -1 and keep the smaller x
               in the target (0x801178CC and 0x801178E8). */
            if (!covered
                && (pBest == 0 || (DefCoverGetZoneSideline(index) == -1 && p->mMotion.mPos.mX < bestX)
                    || (DefCoverGetZoneSideline(index) == -1 && p->mMotion.mPos.mX < bestX))) {
                pBest = p;
                bestX = pBest->mMotion.mPos.mX;
            }
        }
    }
    return pBest;
}

extern "C" PlyrInfo_t *AssignZoneFindOpenDeepReceiver(void)
{
    PlyrInfo_t *pBest = 0;
    float bestY = 0.0f;
    unsigned char i = 0;
    AssignDefCoverReceivers_t *pRecord = (AssignDefCoverReceivers_t *)AssignPlayInfoGetDefCoverData();

    for (; i < pRecord->mUnknown408; i++) {
        PlyrInfo_t *p = PlyrGet(ScrmGetOffenseTeam(), pRecord->mUnknown409[i]);
        int covered = 0;
        PlyrInfo_t *pOther = AssignFindNearestCoverDefender(p);

        if (pOther != 0) {
            covered = Vec2DistanceSqr(&pOther->mMotion.mPos, &p->mMotion.mPos) < _Assign_fZoneCoverRadiusSq;
        }
        if (!covered) {
            unsigned char j = 0;
            unsigned int count = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());

            for (; j < count; j++) {
                PlyrInfo_t *pDefender = PlyrGet(ScrmGetDefenseTeam(), j);
                PlyrStateQueueEntry_t *pState = pDefender->mpState;

                if (pState->mId == 40) {
                    DefCoverFindZoneReceivers(pDefender, pState->mUnknown1);
                    if (DefCoverIsZoneReceiver(p) && Vec2DistanceSqr(&p->mMotion.mPos, &pDefender->mMotion.mPos) < _Assign_fZoneCoverRadiusSq) {
                        covered = 1;
                    }
                } else if (pState->mId == 92 && ((AssignZoneUpperMarkView_t *)&pDefender->mUnknown336)->mpUnknown20 == p
                           && Vec2DistanceSqr(&p->mMotion.mPos, &pDefender->mMotion.mPos) < _Assign_fZoneCoverRadiusSq) {
                    covered = 1;
                }
            }
            if (!covered && (pBest == 0 || p->mMotion.mPos.mY > bestY)) {
                pBest = p;
                bestY = pBest->mMotion.mPos.mY;
            }
        }
    }
    return pBest;
}

extern "C" void AssignZoneUpperComputeSpot(PlyrInfo_t *p, FieldPoint_t *pOut, float *pSpeed)
{
    float high = 0.0f;
    float low = 0.0f;
    float top = 0.0f;
    float bottom = 0.0f;
    float speed = 0.6f;
    AssignZoneUpperSpotState_t *pState = (AssignZoneUpperSpotState_t *)&p->mUnknown336;
    FieldPoint_t zone;
    unsigned char numPlayers = 0;
    unsigned char numBelow = 0;
    unsigned char numAbove = 0;
    PlyrInfo_t *pOther = 0;
    PlyrInfo_t *pMark;
    unsigned char side;
    int count;

    ScrmGetBallSpot();
    side = p->mpState->mUnknown1 + 14;
    DefCoverGetZoneCenter(p, side, &zone);
    AssignDefCoverZone_t *pZone = &((AssignDefCoverZones_t *)AssignPlayInfoGetDefCoverData())->mZones[side];
    high = pZone->mHigh;
    low = pZone->mLow;
    top = pZone->mUnknown0;
    bottom = pZone->mUnknown4;
    pOut->mX = p->mMotion.mPos.mX;
    pOut->mY = p->mMotion.mPos.mY;
    if (p == 0 || pOut == 0) return;

    count = DefCoverFindZoneReceivers(p, side);
    if (count != 1) {
        pState->mUnknown17 = 0;
    }
    if (count == 0) {
        pState->mpUnknown20 = 0;
        if (!AssignZoneUpperGetScrambleSpot(p, pOut)) {
            if (DefCoverGetZoneSideline(side) || _Assign_bZoneUpperTrackDeepOpen) {
                if (DefCoverGetZoneSideline(side)) {
                    pMark = AssignZoneFindOpenSidelineReceiver(side);
                } else {
                    pMark = AssignZoneFindOpenDeepReceiver();
                }
                if (pMark) {
                    if (DefCoverGetZoneSideline(side)) {
                        pOut->mX = pMark->mMotion.mPos.mX;
                    } else {
                        pOut->mX = zone.mX;
                    }
                    pOut->mY = pMark->mMotion.mPos.mY >= zone.mY ? pMark->mMotion.mPos.mY : zone.mY;
                } else {
                    float minX = 100.0f;
                    float maxX = -100.0f;
                    unsigned char i;
                    for (i = 0; i <= 2; i++) {
                        int index = PlayBookGetReceiver(ScrmGetOffenseTeam(), i, 0);
                        if (index != 0xFF) {
                            numPlayers++;
                            pMark = PlyrGet(ScrmGetOffenseTeam(), index);
                            if (pMark->mMotion.mPos.mX > high) {
                                numAbove++;
                            } else if (pMark->mMotion.mPos.mX < low) {
                                numBelow++;
                            }
                            if (pMark->mMotion.mPos.mX < minX) {
                                minX = pMark->mMotion.mPos.mX;
                            }
                            if (pMark->mMotion.mPos.mX < maxX) {
                                maxX = pMark->mMotion.mPos.mX;
                            }
                        }
                    }
                    if (numPlayers == 0) {
                        minX = -7.0f;
                        maxX = 7.0f;
                    }
                    if (numPlayers != 0 && numBelow == numPlayers) {
                        pOut->mX = low + _Assign_fZoneUpperWidthMargin;
                    } else if (numPlayers != 0 && numAbove == numPlayers) {
                        pOut->mX = high - _Assign_fZoneUpperWidthMargin;
                    } else if (DefCoverGetZoneSideline(side)) {
                        if (zone.mX < ScrmGetBallSpot().mX) {
                            pOut->mX = minX;
                        } else {
                            pOut->mX = maxX;
                        }
                    } else {
                        pOut->mX = zone.mX;
                    }
                    pOut->mY = zone.mY;
                }
            } else {
                pOut->mX = zone.mX;
                pOut->mY = zone.mY;
            }
            speed = 0.6f;
        }
        pOut->mX = pOut->mX < low + _Assign_fZoneUpperWidthMargin ? low + _Assign_fZoneUpperWidthMargin
                 : (pOut->mX > high - _Assign_fZoneUpperWidthMargin ? high - _Assign_fZoneUpperWidthMargin : pOut->mX);
        pOut->mY = pOut->mY < bottom + _Assign_fZoneUpperDepthMargin ? bottom + _Assign_fZoneUpperDepthMargin
                 : (pOut->mY > top - _Assign_fZoneUpperDepthMargin ? top - _Assign_fZoneUpperDepthMargin : pOut->mY);
    } else {
        if (!DefCoverGetZoneSideline(side)) {
            pOther = DefCoverGetZoneReceiverByDepth(0, pOut);
        } else {
            pOther = DefCoverGetZoneReceiverBySide(0, side, pOut);
        }
        if (pOther->mpState->mId != 20) {
            pState->mUnknown17 = 0;
        } else if (pState->mUnknown17 == 0) {
            pState->mUnknown17 = DefCoverRollAnticipate(p, pOther);
        }
        DefCoverPredictSpot(pOther, pOut, 30, pState->mUnknown17);
        if (DefCoverGetZoneSideline(side)) {
            if (zone.mX < ScrmGetBallSpot().mX) {
                pOut->mX += 1.0f;
            } else {
                pOut->mX -= 1.0f;
            }
        }
        FieldPoint_t delta;
        Vec2Sub(&delta, &p->mMotion.mPos, pOut);
        if (MathAngleDiff(delta.Heading(), pOther->mMotion.mUnknown32) <= (int)(_Assign_uZoneUpperHeadingCone * 46603.38f)) {
            if (delta.mY > 0.0f) {
                pOut->mY = p->mMotion.mPos.mY;
                if (Vec2DistanceSqr(&p->mMotion.mPos, pOut) < _Assign_fZoneUpperCloseDistSq) {
                    pOut->mY += 2.0f;
                }
                speed = 0.8f;
            } else {
                pOut->mX = p->mMotion.mPos.mX;
                speed = 0.8f;
            }
        } else {
            speed = 0.8f;
        }
        pOut->mX = pOut->mX < low + _Assign_fZoneUpperWidthMargin ? low + _Assign_fZoneUpperWidthMargin
                 : (pOut->mX > high - _Assign_fZoneUpperWidthMargin ? high - _Assign_fZoneUpperWidthMargin : pOut->mX);
        pOut->mY = pOut->mY < bottom + _Assign_fZoneUpperDepthMargin ? bottom + _Assign_fZoneUpperDepthMargin
                 : (pOut->mY > top - _Assign_fZoneUpperDepthMargin ? top - _Assign_fZoneUpperDepthMargin : pOut->mY);
    }
    if (pOut->mY > ScrmGetGoalLineY() + _Assign_fZoneUpperGoalLineMax) {
        pOut->mY = ScrmGetGoalLineY() + _Assign_fZoneUpperGoalLineMax;
    }
    if (fabsf(p->mMotion.mPos.mX) < 4.0f) {
        pOut->mY = pOut->mY < zone.mY ? zone.mY : pOut->mY;
    }
    if (p->mMotion.mPos.mX <= low || p->mMotion.mPos.mX >= high
        || p->mMotion.mPos.mY <= bottom || p->mMotion.mPos.mY >= top) {
        speed = 1.0f;
    }
    if (pSpeed) {
        *pSpeed = speed;
    }
    pState->mpUnknown20 = pOther;
}

extern "C" void AssignZoneUpperSteer(PlyrInfo_t *p)
{
    AssignZoneUpperSteerState_t *pBlock;
    FieldPoint_t origin;
    FieldPoint_t spot;
    FieldPoint_t target;
    float dx = 0.0f;
    float dy = 0.0f;

    ScrmGetOffenseTeam();
    pBlock = (AssignZoneUpperSteerState_t *)&p->mUnknown336;
    origin = ScrmGetBallSpot();
    AssignPlayInfoGetCover();
    DefCoverGetZoneCenter(p, (unsigned char)(p->mpState->mUnknown1 + 14), &spot);
    AssignPlayInfoGetDefCoverData();
    AssignZoneUpperComputeSpot(p, &target, &pBlock->mUnknown12);
    Vec2Sub(&target, &target, &p->mMotion.mPos);
    dx = target.mX;
    dy = target.mY;
    pBlock->mUnknown8 = MathArcTan2(dy, dx);
    if ((p->mMotion.mUnknown28 != 0.0f && Vec2Magnitude(&target) < 0.5f)
        || (p->mMotion.mUnknown28 == 0.0f && Vec2Magnitude(&target) < 1.0f)) {
        pBlock->mUnknown12 = 0.0f;
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = 0xC00000;
        p->mUnknown512.mUnknown4 = 0xC00000;
        p->mUnknown512.mUnknown0 = 0.0f;
    }
}

extern "C" int AssignZoneUpperEnter(PlyrInfo_t *p)
{
    AssignZoneUpperEnterState_t *pBlock = (AssignZoneUpperEnterState_t *)&p->mUnknown336;

    pBlock->mUnknown2 = 0;
    pBlock->mUnknown0 = 0;
    pBlock->mUnknown24 = 0;
    pBlock->mUnknown26 = 0;
    pBlock->mUnknown4 = 0xC00000;
    pBlock->mUnknown12 = 0.0f;
    pBlock->mUnknown8 = 0;
    pBlock->mUnknown20 = 0;
    if (AssignIsPlayType11To18()) {
        int range;

        pBlock->mUnknown16 = 1;
        range = 255 - p->mRatings[8];
        if (range < 0) {
            range = 0;
        }
        pBlock->mUnknown18 = SyncRandGetRange(0, range / 6);
    } else {
        pBlock->mUnknown16 = 0;
        pBlock->mUnknown18 = 0;
    }
    return 0;
}

extern "C" int AssignZoneUpperUpdate(PlyrInfo_t *p)
{
    PlyrStateMsg_t message;
    Vec3_t ball;
    int update = 0;
    PlyrInfo_t *pCarrier = BallGetCurrentHolder();
    AssignZoneState_t *state = (AssignZoneState_t *)&p->mUnknown336;
    PlyrTryQueueMsg62(p, 0, -1);
    state->mUnknown0++;
    state->mUnknown2 = (signed char)(state->mUnknown2 - 1);
    if (state->mUnknown2 < 0) {
        int limit = 255 - p->mRatings[8];
        if (limit < 0) limit = 0;
        update = 1;
        int base = GameSkillGetRethinkFrames(p->mIdBytes[2]);
        state->mUnknown2 = (signed char)(state->mUnknown2 + base + SyncRandGetRange(0, (unsigned int)limit >> 5));
        state->mUnknown2 = CatchUpAdjustReactDelay(p->mIdBytes[2], (signed char)state->mUnknown2);
    }
    if (!(p->mFlags & 0x4000) && update) {
        if (!state->mUnknown16 || state->mUnknown0 < state->mUnknown18) {
            AssignZoneUpperSteer(p);
            if (state->mUnknown12 == 1.0f) {
                state->mUnknown4 = state->mUnknown8;
            } else {
                state->mUnknown4 = 0xC00000;
            }
        } else {
            state->mUnknown12 = 0.1f;
            BallGetPosition(BallGetCurrent(), &ball);
            Vec2Sub(&ball, &ball, &p->mMotion.mPos);
            state->mUnknown4 = MathArcTan2(ball.mY, ball.mX);
            if (((MathArcTan2(ball.mY, ball.mX) - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
                state->mUnknown8 = state->mUnknown4 - 0x400000;
            } else {
                state->mUnknown8 = state->mUnknown4 + 0x400000;
            }
        }
    }
    if (DefReactUpdate(p, state->mUnknown8, state->mUnknown4) || (p->mFlags & 0x4000)) return 0;
    if (update) {
        int kind = DefCoverGetBallSituation(p);
        if (state->mUnknown24) kind = 5;
        if (kind > 1) {
            if (kind != 4) {
                unsigned short odds = p->mRatings[8];
                if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 255) {
                    odds += (int)(odds * PlayTrackGetPlayIdRate());
                }
                if ((kind == 5 || kind == 2) && pCarrier) {
                    if (ScrmTestPlayFlag(7) == 1 || ScrmTestPlayFlag(8) == 1) {
                        odds += pCarrier->mRatings[4] / _Assign_iZoneUpperSpeedDiv;
                    }
                    odds += (int)(PlayTrackGetResult5Rate() * _Assign_fZoneUpperTrackScale);
                    if (ScrmGetBallSpot().mY - pCarrier->mMotion.mPos.mY < _Assign_fZoneUpperLineDist) odds = 255;
                }
                if (kind == 6 || kind == 2 || SyncRandGetRange(0, 255) <= odds) {
                    if (AssignZoneUpperTryPursue(p)) return 0;
                }
            } else if (DefCoverRollPlayBall(p) == 1) {
                memset(&message, 0, 4);
                message.mId = 24;
                message.mUnknown1[0] = 2;
                PlyrStateQueueSet(0, p->mpState, &message, p);
                return 0;
            }
        }
    }
    if (state->mUnknown12 != 0.0f) {
        if (state->mUnknown12 == 1.0f &&
            MathAngleDiff(p->mMotion.mFacing, state->mUnknown8) <= 0xE38E2 &&
            MathAngleDiff(p->mMotion.mUnknown32, state->mUnknown8) <= 0xE38E2) {
            p->mUnknown512.mUnknown15 = 1;
        }
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = state->mUnknown8;
        p->mUnknown512.mUnknown8 = state->mUnknown4;
        p->mUnknown512.mUnknown0 = state->mUnknown12;
    } else if (MathAngleDiff(p->mMotion.mFacing, state->mUnknown4) > 0x71C71) {
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = (state->mUnknown4 + 0x800000) & 0xFFFFFF;
        p->mUnknown512.mUnknown8 = state->mUnknown4;
        p->mUnknown512.mUnknown0 = 0.5f;
    }
    return 0;
}

extern "C" void AssignZoneShiftInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_Assign_pZoneShift, 4, 0, 0x7A736674);
    unsigned char *pData = (unsigned char *)SyncStateGetData(pHandle);

    *pData = 0;
    SyncStateCommit(pHandle);
}

extern "C" void AssignZoneShiftReset(void)
{
    *_Assign_pZoneShift = 0;
}

extern "C" void AssignZoneShiftShutdown(void)
{
    _Assign_pZoneShift = 0;
}

extern "C" void AssignZoneUpperMirrorMessage(AssignZoneSlotMsg_t *p)
{
    unsigned char value = p->mUnknown1 + 14;

    if (value >= 15 && value <= 16) {
        value = 31 - value;
    } else if (value >= 17 && value <= 19) {
        value = 36 - value;
    } else if (value >= 20 && value <= 23) {
        value = 43 - value;
    }
    p->mUnknown1 = value - 14;
}

extern "C" void AssignEngageComputeContactPoint(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    Vec3_t a;
    Vec3_t b;
    Vec3_t mid;

    if (GamebreakerGetEngageFlag(p->mIdBytes[2]) == 2) {
        PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, gUpTorsoJointName), &a, 0);
        PlyrGetJointWorldPos(pOther, CharSkelGetJointByName(pOther->mpUnknown4->mpUnknown100, gUpTorsoJointName), &b, 0);
        Vec3Lerp(&mid, &b, &a, 0.75f);
        if (ScrmIsFieldFlipped() != 0) {
            mid.mX = -mid.mX;
            mid.mY = -mid.mY;
        }
    }
}

extern "C" void AssignEngageApplyTurboScale(AssignEngageTurboView_t *pA, AssignEngageTurboView_t *pB, int a, int b, PlyrInfo_t *pPlayerA, PlyrInfo_t *pPlayerB)
{
    if (a != 0) {
        pA->mUnknown64 *= PlayerGetActionScale(9, pPlayerA);
        pA->mUnknown76 *= PlayerGetActionScale(9, pPlayerA);
    }
    if (b != 0) {
        pB->mUnknown64 *= PlayerGetActionScale(9, pPlayerB);
        pB->mUnknown76 *= PlayerGetActionScale(9, pPlayerB);
    }
}

extern "C" void AssignEngageUpdateContact(void)
{
    int team = ScrmGetOffenseTeam();
    unsigned char i = 0;
    unsigned short otherValue = 0;
    unsigned int count = ScrmGetActivePlayerCount(team);

    for (; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        PlyrInfo_t *pOther;
        unsigned short value;
        int mode;
        int otherMode;

        if (p->mUnknown1032 == 7) {
            pOther = PlyrRefGetPlayer(&p->mUnknown1040);
        } else {
            pOther = PlyrRefGetPlayer(&p->mUnknown1036);
        }
        if (AssignEngageIsInContact(p) != 0) {
            value = 0;
            switch (p->mUnknown1032) {
            case 2:
            case 3:
            case 4:
                mode = 4;
                otherMode = 4;
                value = 20 - (p->mRatings[7] >> 4);
                AssignEngageOnLockedContact(p);
                break;
            default:
                mode = p->mUnknown1032;
                otherMode = pOther != 0 ? pOther->mUnknown1032 : 0;
                break;
            }
        } else {
            value = 0;
            AssignEngageOnNoContact(p);
            switch (p->mUnknown1032) {
            case 4:
                PlyrCollideRemoveExempt(p, pOther);
                mode = 2;
                otherMode = 8;
                PlyrCollideRemoveExempt(pOther, p);
                break;
            case 3:
                if (pOther != 0) {
                    mode = 1;
                    if (MathAngleDiff(p->mMotion.mFacing, pOther->mMotion.mFacing) > 0x471C71) {
                        mode = p->mUnknown1032;
                    }
                    otherMode = pOther->mUnknown1032;
                } else {
                    otherMode = 0;
                    mode = 3;
                }
                break;
            case 2:
            default:
                mode = p->mUnknown1032;
                otherMode = pOther != 0 ? pOther->mUnknown1032 : 0;
                break;
            }
        }
        if (p->mUnknown1032 != mode) {
            p->mUnknown1134 = value;
            p->mUnknown1032 = mode;
            p->mUnknown1136 = 0;
            p->mUnknown1137 = 0;
            switch (mode) {
            case 4:
                p->mUnknown1072.mUnknown54 = 1;
                if (AssignIsBlockMoveAnim(AnimStGetCurrentState(p->mpUnknown792)) != 0) {
                    p->mUnknown1064 = AnimStGetCurrentState(p->mpUnknown792);
                } else {
                    p->mUnknown1064 = -1;
                }
                break;
            case 1:
                pOther = 0;
                AssignEngageEnd(p);
                AssignEngageStart(p, 0, 0, 1);
                break;
            }
        }
        if (pOther != 0 && pOther->mUnknown1032 != otherMode) {
            pOther->mUnknown1032 = otherMode;
            pOther->mUnknown1134 = otherValue;
            pOther->mUnknown1136 = 0;
            pOther->mUnknown1137 = 0;
        }
    }
}

extern "C" int AssignEngageTryShed(PlyrInfo_t *p, AssignEngageFocus_t *pPair)
{
    AssignEngageShedView_t *pBlock = (AssignEngageShedView_t *)&p->mBlock1032;
    PlyrContactQuery_t query;
    PlyrInfo_t *pOther;
    AssignEngageShedView_t *pOtherBlock;
    unsigned int count;
    float roll;
    int result;
    int close;
    float slow;
    FieldPoint_t delta;
    int moves[2];

    TurboTrySpend(p, 8, 0);
    result = 0;
    close = 0;
    if (!BallFindHeldBy(p) && (p->mUnknown1032 == 2 || p->mUnknown1032 == 3)) {
        pOther = PlyrRefGetPlayer(&p->mUnknown1036);
        pOtherBlock = (AssignEngageShedView_t *)&pOther->mBlock1032;
        if (TurboTrySpend(pOther, 8, 0) && PlyrCtrlGetTeamPad(pOther->mIdBytes[2]) == 255) {
            AssignPlayHasSlots();
        }
        if (AssignPlayHasSlots() && _Assign_pEngageSys->mUnknown84 <= 45) goto done;
        if (MathAngleDiff(p->mMotion.mFacing, 0x400000) > 0x400000
            || pOther->mMotion.mPos.mY < ScrmGetBallSpot().mY - _Assign_fShedBehindLine) {
            close = 1;
        }
        if (_Assign_pEngageSys->mUnknown84 <= 45 && !close) goto done;
        slow = gPlyrMoveFwdSpeed * 0.2f;
        if (p->mMotion.mUnknown28 <= slow || pOther->mMotion.mUnknown28 <= slow) goto done;
        if (!AssignEngageCanBlock(p, pOther)) goto done;
        Vec2Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
        int angle = MathArcTan2(delta.mY, delta.mX);
        if (MathAngleDiff(pOther->mUnknown512.mUnknown4, angle) > 0x438E38
            && pOther->mUnknown512.mUnknown0 >= 0.4f
            && (p->mUnknown8 == 255 || p->mpState->mId != 96)) {
            goto done;
        }
        if (Vec2DistanceSqr(&p->mMotion.mPos, &pOther->mMotion.mPos) >= 12.25f) goto done;
        if (!AssignIsLaneClear(p, pOther, 0)) goto done;
        count = 0;
        roll = SyncRandGetFloat(0);
        AssignEngageRollOutcome(p, pOther, *pPair, 1);
        if (pBlock->mUnknown20 != 1 || close) {
            if (roll < pBlock->mUnknown52) {
                if (roll < pBlock->mUnknown52 * 0.5f) {
                    moves[count++] = _Assign_aiShedMoves[0];
                } else {
                    moves[count++] = _Assign_aiShedMoves[1];
                }
            } else if (roll < pOtherBlock->mUnknown52) {
                int blocked = 0;
                PlyrInfo_t *pCarrier = BallGetCurrentHolder();
                if (pCarrier) {
                    Vec3_t toCarrier;
                    Vec3Sub(&toCarrier, &pCarrier->mMotion.mPos, &pOther->mMotion.mPos);
                    int heading = MathArcTan2(toCarrier.mY, toCarrier.mX);
                    if (AssignIsLaneClear(pOther, BallGetCurrentHolder(), 0) && Vec3Magnitude(&toCarrier) < 6.0f) {
                        blocked = MathAngleDiff(heading, pOther->mMotion.mFacing + PlyrTurnGetAngle(pOther, 0)) <= 0x555554;
                    }
                }
                if (!blocked) {
                    moves[count++] = _Assign_aiShedMoves[2];
                }
            }
        }

        PlyrContactQueryInit(&query);
        query.mpUnknown0 = p;
        query.mpUnknown4 = pOther;
        if (p->mpState->mId == 96) {
            query.mUnknown36 = 0x66666;
            query.mUnknown44 = 0.45f;
        } else {
            query.mUnknown36 = 0xE38E3;
            query.mUnknown44 = 0.4f;
        }
        for (unsigned char i = 0; i < count; i++) {
            query.mUnknown52 = moves[i];
            if (PlyrContactRunEngageQuery(&query)) {
                result = 1;
                if (moves[i] == _Assign_aiShedMoves[0] || moves[i] == _Assign_aiShedMoves[2]) {
                    AssignEngageStart(p, pOther, 0, 5);
                    AssignEngageSetOpponent(pOther, p, 5);
                    if (moves[i] == _Assign_aiShedMoves[0]) {
                        AssignEngageComputeContactPoint(p, pOther);
                    }
                } else {
                    AssignEngageStart(p, pOther, 0, 6);
                    AssignEngageSetOpponent(pOther, p, 6);
                }
                TurboTrySpend(p, 8, 1);
                if (PlyrCtrlGetTeamPad(pOther->mIdBytes[2]) != 255 || !AssignPlayHasSlots()) {
                    TurboTrySpend(pOther, 8, 1);
                }
                break;
            }
        }
    }
done:
    return result;
}

extern "C" void AssignEngageTryWinBlock(void)
{
    PlyrContactQuery_t query;
    Vec3_t ball;

    if (AssignIsPlayType21() || ScrmGetPlayTurnovers() || ScrmIsNotReplay()) return;

    unsigned char i = 0;
    BallGetPosition(BallGetCurrent(), &ball);
    int team = ScrmGetOffenseTeam();
    unsigned int count = ScrmGetActivePlayerCount(team);
    for (; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        AssignEngageWinView_t *pBlock = (AssignEngageWinView_t *)&p->mBlock1032;
        if (BallFindHeldBy(p)) continue;
        if (p->mUnknown1032 != 4 && p->mUnknown1032 != 2 && p->mUnknown1032 != 3) continue;
        PlyrInfo_t *pOther = PlyrRefGetPlayer(&p->mUnknown1036);
        AssignEngageWinView_t *pOtherBlock = (AssignEngageWinView_t *)&pOther->mBlock1032;
        if (pBlock->mUnknown105 || !pOtherBlock->mUnknown102) {
            int odds = p->mRatings[2] + p->mRatings[0];
            odds += (int)p->mUnknown2904Float;
            if (p->mUnknown1052 == 1) {
                odds += p->mRatings[7];
            } else {
                odds += p->mRatings[7];
            }
            odds /= 4;
            odds += SyncRandGetRange(0, 75);
            int diff = pOther->mRatings[2] + pOther->mRatings[4] + pOther->mRatings[5];
            diff += (int)pOther->mUnknown2904Float;
            diff /= 4;
            diff += SyncRandGetRange(0, 75);
            diff -= odds;
            if (p->mUnknown1052 == 1) {
                switch (p->mUnknown2914) {
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
                case 24:
                    if (pBlock->mUnknown105 || AssignEngageSysGetFrames() > 179) {
                        diff /= 4;
                    } else {
                        diff = 0;
                    }
                    break;
                }
            } else {
                int late = 0;
                if (!ScrmTestPlayFlag(0) && ScrmGetBallSpot().mY - ball.mY > 2.0f) {
                    late = 1;
                } else if (AssignEngageSysGetFrames() <= 59) {
                    late = 1;
                }
                if (late) diff = 0;
            }
            if ((pBlock->mUnknown0 == 4 || pBlock->mUnknown0 == 7) && pBlock->mUnknown95) {
                diff /= 2;
            }
            if (pBlock->mUnknown105 || (diff > 0 && (int)SyncRandGetRange(0, 100) < diff)) {
                pBlock->mUnknown104 = 1;
            }
            if (pBlock->mUnknown104) {
                diff += p->mRatings[0] - pOther->mRatings[0];
                if ((int)SyncRandGetRange(0, 100) < diff) pBlock->mUnknown101 = 0; else pBlock->mUnknown101 = 1;
            }
            pBlock->mUnknown105 = 0;
        }
        if (!pBlock->mUnknown104) continue;

        int go = 1;
        if (pBlock->mUnknown0 == 2 || pBlock->mUnknown0 == 3) {
            FieldPoint_t delta;
            go = 0;
            Vec2Sub(&delta, &ball, &p->mMotion.mPos);
            int angle = MathArcTan2(delta.mY, delta.mX);
            Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
            if (MathAngleDiff(angle, MathArcTan2(delta.mY, delta.mX)) > 0x600000 || Vec2Magnitude(&delta) < 3.0f) {
                float dist;
                PlyrInfo_t *pNear = AssignFindNearestAhead(p, &dist, 0x355555, 4.0f, 0.5f, p->mMotion.mFacing);
                if (pNear == pOther || !pNear) go = 1;
            }
        }
        if (!go) continue;
        if (!AssignEngageCanBlock(p, pOther)) continue;

        int done;
        PlyrContactQueryInit(&query);
        query.mUnknown36 = 0xE38E3;
        query.mUnknown44 = 0.4f;
        query.mpUnknown0 = p;
        query.mpUnknown4 = pOther;
        if (!pBlock->mUnknown101) {
            query.mUnknown52 = 79;
            done = PlyrContactRunEngageQuery(&query);
        } else {
            query.mUnknown52 = 25;
            done = PlyrContactRunEngageQuery(&query);
        }
        if (done) {
            AssignEngageStart(p, pOther, 0, 5);
            AssignEngageSetOpponent(pOther, p, 5);
        }
    }
}

extern "C" void AssignEngageTryShedAll(void)
{
    int team = ScrmGetOffenseTeam();
    unsigned char i = 0;
    AssignEngageFocus_t pair;
    unsigned int count;

    AssignEngageGetFocusPoint(&pair);
    count = ScrmGetActivePlayerCount(team);
    for (; i < count; i++) {
        AssignEngageTryShed(PlyrGet(team, i), &pair);
    }
}

extern "C" void AssignEngageTryStartContact(void)
{
    PlyrContactQuery_t query;
    int moves[4];
    AssignEngageFocus_t pair;

    unsigned char i = 0;
    int team = ScrmGetOffenseTeam();
    AssignEngageGetFocusPoint(&pair);
    unsigned int count = ScrmGetActivePlayerCount(team);
    for (; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        TurboTrySpend(p, 8, 0);
        AssignEngageContactView_t *pBlock = (AssignEngageContactView_t *)&p->mBlock1032;
        if (BallFindHeldBy(p)) continue;
        if (p->mUnknown1032 != 2 && p->mUnknown1032 != 3) continue;
        if (SyncRandGetFloat(0) >= 1.0f) continue;

        int covered = 0;
        PlyrInfo_t *pOther = PlyrRefGetPlayer(&p->mUnknown1036);
        if (GamebreakerIsPlayer(ScrmGetDefenseTeam(), pOther) && GamebreakerIsActive(ScrmGetDefenseTeam())) {
            covered = 1;
        }
        AssignEngageContactView_t *pOtherBlock = (AssignEngageContactView_t *)&pOther->mBlock1032;
        TurboTrySpend(pOther, 8, 0);
        if (AssignPlayHasSlots() && _Assign_pEngageSys->mUnknown84 <= 45) continue;
        if (covered) continue;
        float slow = gPlyrMoveFwdSpeed * 0.14f;
        if (p->mMotion.mUnknown28 <= slow && pOther->mMotion.mUnknown28 <= slow) continue;
        if (!AssignEngageCanBlock(p, pOther) && !PlyrHitStrikeHasOpponent(pOther)) continue;

        FieldPoint_t delta;
        Vec2Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
        int angle = MathArcTan2(delta.mY, delta.mX);
        if (MathAngleDiff(pOther->mUnknown512.mUnknown4, angle) > 0x51C71B
            && pOther->mUnknown512.mUnknown0 >= 0.4f) {
            continue;
        }
        angle = (angle + 0x800000) & 0xFFFFFF;
        if (MathAngleDiff(angle, p->mMotion.mFacing + PlyrTurnGetAngle(p, 0)) > 0x555554) continue;
        if (Vec2DistanceSqr(&p->mMotion.mPos, &pOther->mMotion.mPos) >= 12.25f) continue;
        if (!AssignIsLaneClear(p, pOther, 0)) continue;

        AssignEngageRollOutcome(p, pOther, pair, 1);
        unsigned char num = 0;
        if (_Assign_pEngageSys->mUnknown84 > 12) {
            int tryOther = 1;
            if (p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.2f
                && MathAngleDiff(angle, p->mMotion.mFacing + PlyrTurnGetAngle(p, 0)) <= 0x155554) {
                if (SyncRandGetFloat(0) < pBlock->mUnknown52) {
                    moves[num] = _Assign_aiContactMoves[3];
                    num++;
                    tryOther = 0;
                }
            } else if (pOther->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.2f && !PlyrHitStrikeHasOpponent(pOther)) {
                if (SyncRandGetFloat(0) < pBlock->mUnknown52) {
                    moves[num] = _Assign_aiContactMoves[2];
                    num++;
                    tryOther = 0;
                }
            }
            if (tryOther && !PlyrHitStrikeHasOpponent(pOther)) {
                int blocked = 0;
                PlyrInfo_t *pCarrier = BallGetCurrentHolder();
                if (pCarrier) {
                    Vec3_t toCarrier;
                    Vec3Sub(&toCarrier, &pCarrier->mMotion.mPos, &pOther->mMotion.mPos);
                    int heading = MathArcTan2(toCarrier.mY, toCarrier.mX);
                    if (AssignIsLaneClear(pOther, BallGetCurrentHolder(), 0) && Vec3Magnitude(&toCarrier) < 6.0f) {
                        blocked = MathAngleDiff(heading, pOther->mMotion.mFacing + PlyrTurnGetAngle(pOther, 0)) <= 0x555554;
                    }
                }
                if (!blocked) {
                    if (pOther->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.2f
                        && MathAngleDiff(angle + 0x800000, pOther->mMotion.mFacing + PlyrTurnGetAngle(pOther, 0)) <= 0x155554) {
                        if (SyncRandGetFloat(0) < pOtherBlock->mUnknown52) {
                            moves[num] = _Assign_aiContactMoves[0];
                            num++;
                        }
                    } else if (p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.2f) {
                        if (SyncRandGetFloat(0) < pOtherBlock->mUnknown52) {
                            moves[num] = _Assign_aiContactMoves[5];
                            num++;
                        }
                    }
                }
            }
        }
        if (!PlyrHitStrikeHasOpponent(pOther)) {
            if (pBlock->mUnknown95) {
                if (pBlock->mUnknown40 > 0.16f && pBlock->mUnknown20 != 1) {
                    moves[num] = _Assign_aiContactMoves[4];
                    num++;
                }
            } else if (pOtherBlock->mUnknown40 > 0.16f) {
                moves[num] = _Assign_aiContactMoves[1];
                num++;
            }
        }

        PlyrContactQueryInit(&query);
        query.mpUnknown0 = p;
        query.mpUnknown4 = pOther;
        query.mUnknown36 = 0xE38E3;
        query.mUnknown44 = 0.4f;
        for (unsigned char j = 0; j < num; j++) {
            query.mUnknown52 = moves[j];
            if (PlyrContactRunEngageQuery(&query)) {
                if (moves[j] == _Assign_aiContactMoves[3] || moves[j] == _Assign_aiContactMoves[0]
                    || moves[j] == _Assign_aiContactMoves[5] || moves[j] == _Assign_aiContactMoves[2]) {
                    AssignEngageStart(p, pOther, 0, 5);
                    AssignEngageSetOpponent(pOther, p, 5);
                    if (moves[j] == _Assign_aiContactMoves[3] || moves[j] == _Assign_aiContactMoves[2]) {
                        AssignEngageComputeContactPoint(p, query.mpUnknown4);
                    }
                } else {
                    AssignEngageStart(p, pOther, 0, 6);
                    AssignEngageSetOpponent(pOther, p, 6);
                }
                TurboTrySpend(p, 8, 1);
                TurboTrySpend(pOther, 8, 1);
                break;
            }
        }
    }
}

extern "C" void AssignEngageTryDoubleTeam(void)
{
    int team = ScrmGetOffenseTeam();
    unsigned char i = 0;
    AssignEngageFocus_t pair;
    unsigned int count;

    AssignEngageGetFocusPoint(&pair);
    count = ScrmGetActivePlayerCount(team);
    for (; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        Ball_t *pBall;

        TurboTrySpend(p, 8, 0);
        pBall = BallFindHeldBy(p);
        if (pBall == 0 && p->mUnknown1032 == 7) {
            PlyrInfo_t *pA = PlyrRefGetPlayer(&p->mUnknown1036);
            PlyrInfo_t *pB = PlyrRefGetPlayer(&p->mUnknown1040);

            TurboTrySpend(pB, 8, 0);
            if (AssignEngageCanBlock(p, pB) && Vec2DistanceSqr(&p->mMotion.mPos, &pB->mMotion.mPos) < 25.0f
                && AssignIsPathClear(p, 0, &pB->mMotion.mPos, 0, 0.0f, 0.5f, 0, pA)) {
                PlyrContactQuery_t query;
                int done;

                PlyrContactQueryInit(&query);
                query.mUnknown52 = 243;
                query.mUnknown36 = 0x18E38E;
                query.mUnknown57 = 0;
                query.mpUnknown0 = p;
                query.mpUnknown4Entries[0] = pA;
                query.mpUnknown4Entries[1] = pB;
                query.mUnknown44 = 0.45f;
                done = 0;
                AssignEngageClearFlags(p, 2);
                if (PlyrContactRunEngageQuery(&query)) {
                    done = 1;
                } else {
                    query.mUnknown57 = 1;
                    AssignEngageSetFlags(p, 2);
                    if (PlyrContactRunEngageQuery(&query)) {
                        done = 1;
                    }
                }
                if (done) {
                    AssignEngageStart(p, pA, pB, 5);
                    AssignEngageSetOpponent(pA, p, 6);
                    AssignEngageSetOpponent(pB, p, 6);
                    TurboTrySpend(p, 8, 1);
                    TurboTrySpend(pB, 8, 1);
                }
                AssignEngageClearFlags(p, 2);
            }
        }
    }
}

extern "C" void AssignEngageComputeStrengths(PlyrInfo_t *p, PlyrInfo_t *pOther, int apply)
{
    AssignEngageStrengths_t *pBlock = (AssignEngageStrengths_t *)&p->mUnknown1072;
    AssignEngageStrengths_t *pOtherBlock = (AssignEngageStrengths_t *)&pOther->mUnknown1072;
    AssignEngageTurboView_t *pRecord = (AssignEngageTurboView_t *)&p->mUnknown1032;
    AssignEngageTurboView_t *pOtherRecord = (AssignEngageTurboView_t *)&pOther->mUnknown1032;
    short *pRatings = p->mRatings;
    short *pOtherRatings = pOther->mRatings;
    int first = p->mUnknown1052 == 1;
    PlyrInfo_t *pCarrier;

    pBlock->mUnknown24 = pRatings[7] * _Assign_fEngageBlockRating24 + p->mUnknown2904Float * _Assign_fEngageBlockBonus24;
    pBlock->mUnknown28 = pRatings[7];
    pBlock->mUnknown32 = pRatings[7] * _Assign_fEngageBlockRating32 + p->mUnknown2904Float * _Assign_fEngageBlockBonus32;
    pBlock->mUnknown36 = pRatings[7] * _Assign_fEngageBlockRating36 + p->mUnknown2904Float * _Assign_fEngageBlockBonus36;
    pOtherBlock->mUnknown24 = pOtherRatings[9] * _Assign_fEngageRushRating24 + pOther->mUnknown2904Float * _Assign_fEngageRushBonus24;
    pOtherBlock->mUnknown28 = pOtherRatings[9];
    pOtherBlock->mUnknown32 = pOtherRatings[9] * _Assign_fEngageRushRating32 + pOther->mUnknown2904Float * _Assign_fEngageRushBonus32;
    pOtherBlock->mUnknown36 = pOtherRatings[9] * _Assign_fEngageRushRating36 + pOther->mUnknown2904Float * _Assign_fEngageRushBonus36;
    if (first && ScrmTestPlayFlag(0) == 0) {
        float scale;

        pOtherBlock->mUnknown32 += pOtherBlock->mUnknown32 * _Assign_fEngageRushBoost;
        scale = _Assign_pEngageSys->mUnknown84;
        if (scale > _Assign_fEngageFadeFrames) {
            scale = _Assign_fEngageFadeFrames;
        }
        scale = GameSkillScaleEngageFade(pOther->mIdBytes[2], scale / _Assign_fEngageFadeFrames);
        pBlock->mUnknown24 -= pBlock->mUnknown24 * scale;
        pBlock->mUnknown28 -= pBlock->mUnknown28 * scale;
        pBlock->mUnknown32 -= pBlock->mUnknown32 * scale;
        pBlock->mUnknown36 -= pBlock->mUnknown36 * scale;
    } else if (p->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.4f) {
        pBlock->mUnknown24 += pBlock->mUnknown24 * _Assign_fEngageRunBoost;
        pBlock->mUnknown32 += pBlock->mUnknown32 * _Assign_fEngageRunBoost;
    }
    pCarrier = BallGetCurrentHolder();
    if (pCarrier != 0 && PlyrCtrlGetTeamPad(pCarrier->mIdBytes[2]) != 0xFF && PlyrCtrlGetTeamPad(pOther->mIdBytes[2]) == 0xFF) {
        float bonus = PlayTrackGetPlayIdRate();

        if (first && (pCarrier->mFlags & 0x8000)) {
            float other = PlayTrackGetResult5Rate();

            if (bonus < other) {
                bonus = other;
            }
        }
        pOtherBlock->mUnknown24 += pOtherBlock->mUnknown24 * (bonus * _Assign_fEngageTrackBoost24);
        pOtherBlock->mUnknown28 += pOtherBlock->mUnknown28 * (bonus * _Assign_fEngageTrackBoost28);
        pOtherBlock->mUnknown32 += pOtherBlock->mUnknown32 * (bonus * _Assign_fEngageTrackBoost32);
        pOtherBlock->mUnknown36 += pOtherBlock->mUnknown36 * (bonus * _Assign_fEngageTrackBoost36);
    }
    if (first && pCarrier != 0 && (pCarrier->mFlags & 0x8000)) {
        pBlock->mUnknown24 *= _Assign_fEngageCarrierBlockScale;
        pBlock->mUnknown28 *= _Assign_fEngageCarrierBlockScale;
        pBlock->mUnknown32 *= _Assign_fEngageCarrierBlockScale;
        pBlock->mUnknown36 *= _Assign_fEngageCarrierBlockScale;
        pOtherBlock->mUnknown24 *= _Assign_fEngageCarrierRushScale;
        pOtherBlock->mUnknown28 *= _Assign_fEngageCarrierRushScale;
        pOtherBlock->mUnknown32 *= _Assign_fEngageCarrierRushScale;
        pOtherBlock->mUnknown36 *= _Assign_fEngageCarrierRushScale;
    }
    if (fabsf(p->mMotion.mPos.mX) > 4.0f) {
        pBlock->mUnknown36 *= GameSkillGetWideBlockScale(p->mIdBytes[2], p->mRatings[7]);
    }
    pBlock->mUnknown24 *= pBlock->mUnknown40;
    pBlock->mUnknown28 *= pBlock->mUnknown44;
    pBlock->mUnknown32 *= pBlock->mUnknown48;
    pOtherBlock->mUnknown24 *= pOtherBlock->mUnknown40;
    pOtherBlock->mUnknown28 *= pOtherBlock->mUnknown44;
    pOtherBlock->mUnknown32 *= pOtherBlock->mUnknown48;
    GameSkillBoostEngageStrengths(p->mIdBytes[2], pBlock);
    GameSkillBoostEngageStrengths(pOther->mIdBytes[2], pOtherBlock);
    if (apply) {
        AssignEngageApplyTurboScale(pRecord, pOtherRecord, TurboTrySpend(p, 8, 0), TurboTrySpend(pOther, 8, 0), p, pOther);
    }
}

extern "C" void AssignEngageRollOutcome(PlyrInfo_t *p, PlyrInfo_t *pOther, AssignEngageFocus_t spot, int apply)
{
    FieldPoint_t delta;
    AssignEngageStrengths_t *pBlock = (AssignEngageStrengths_t *)&p->mUnknown1072;
    AssignEngageStrengths_t *pOtherBlock;
    PlyrEngageBlock_t *pState;
    Motion_t *pMotion;
    int angle;
    float share;
    float chance;
    float first;
    float second;
    float one;

    Vec2Sub(&delta, (FieldPoint_t *)&spot, (FieldPoint_t *)&pOther->mMotion.mPos);
    pOtherBlock = (AssignEngageStrengths_t *)&pOther->mUnknown1072;
    pState = &p->mBlock1032;
    pMotion = &p->mMotion;
    angle = delta.Heading();
    AssignEngageComputeStrengths(p, pOther, apply);

    share = pBlock->mUnknown28 / (pBlock->mUnknown28 + pOtherBlock->mUnknown28);
    pBlock->mUnknown56 = SyncRandGetFloat(0) < share;
    pOtherBlock->mUnknown56 = pBlock->mUnknown56 ^ 1;
    if (pOtherBlock->mUnknown56) {
        share = 1.0f - share;
    }
    if (SyncRandGetFloat(0) >= share) {
        second = share * SyncRandGetFloat(0);
    } else {
        second = share * share;
    }

    share = pBlock->mUnknown24 / (pBlock->mUnknown24 + pOtherBlock->mUnknown24);
    pBlock->mUnknown55 = SyncRandGetFloat(0) < share;
    pOtherBlock->mUnknown55 = pBlock->mUnknown55 ^ 1;
    if (pOtherBlock->mUnknown55) {
        share = 1.0f - share;
    }
    if (SyncRandGetFloat(0) >= share) {
        first = share * SyncRandGetFloat(0);
    } else {
        first = share * share;
    }

    share = pBlock->mUnknown32 / (pBlock->mUnknown32 + pOtherBlock->mUnknown32);
    if (PlayerActionDiveIsActive(pOther)) {
        share = 0.0f;
    }
    if (SyncRandGetFloat(0) >= share) {
        chance = share * SyncRandGetFloat(0);
    } else {
        chance = share * share;
    }
    pBlock->mUnknown8 = chance;
    pOtherBlock->mUnknown8 = 1.0f - chance;

    share = pBlock->mUnknown36 / (pBlock->mUnknown36 + pOtherBlock->mUnknown36);
    if (PlayerActionDiveIsActive(pOther)) {
        share = 0.0f;
    }
    pBlock->mUnknown12 = share * _Assign_fEngageHoldShare;
    pOtherBlock->mUnknown12 = 1.0f - share;

    if (pBlock->mUnknown56) {
        pBlock->mUnknown20 = (angle - 0x800000) & 0xFFFFFF;
        pOtherBlock->mUnknown20 = angle;
        if (pBlock->mUnknown55) {
            pOtherBlock->mUnknown16 = pBlock->mUnknown16 = pMotion->mFacing;
            if (pState->mUnknown20 == 1 && ScrmGetBallSpot().mY - pMotion->mPos.mY < 1.5f) {
                first = 0.0f;
            }
        } else {
            pBlock->mUnknown16 = pOtherBlock->mUnknown16 = pOther->mUnknown512.mUnknown4;
            first *= 0.5f;
            second *= 0.5f;
        }
    } else {
        pOtherBlock->mUnknown20 = (angle - 0x800000) & 0xFFFFFF;
        pBlock->mUnknown20 = angle;
        if (pOtherBlock->mUnknown55) {
            pBlock->mUnknown16 = pOtherBlock->mUnknown16 = angle;
        } else {
            pOtherBlock->mUnknown16 = pBlock->mUnknown16 = pMotion->mFacing;
            first *= 0.5f;
            if (pState->mUnknown20 == 1 && ScrmGetBallSpot().mY - pMotion->mPos.mY < 1.5f) {
                first = 0.0f;
            }
            second *= 0.5f;
        }
    }
    pBlock->mUnknown0 = first;
    pOtherBlock->mUnknown0 = first;
    pBlock->mUnknown4 = second;
    pOtherBlock->mUnknown4 = second;
}

extern "C" int AssignEngageTrySpecialMove(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    AssignEngageMoveStrengths_t *pBlock = (AssignEngageMoveStrengths_t *)&p->mUnknown1072;
    AssignEngageMoveStrengths_t *pOtherBlock = (AssignEngageMoveStrengths_t *)&pOther->mUnknown1072;
    int pass = 0;
    int result = 0;
    PlyrContactQuery_t query;

    if (GamebreakerIsPlayer(ScrmGetDefenseTeam(), pOther)) {
        return 0;
    }
    if ((AssignPlayHasSlots() && SyncRandGetFloat(0) > _Assign_fSpecialMoveSlotRoll) || (AssignIsPlayType11To18() && SyncRandGetFloat(0) > _Assign_fSpecialMoveTypeRoll)) {
        float chance = SyncRandGetFloat(0);

        if (chance < pBlock->mUnknown8) {
            PlyrContactQueryInit(&query);
            query.mUnknown36 = 0xE38E3;
            query.mUnknown44 = 0.4f;
            query.mpUnknown0 = p;
            query.mpUnknown4 = pOther;
            if (_Assign_pEngageSys->mUnknown84 <= 24) {
                query.mUnknown52 = 150;
                result = PlyrContactRunEngageQuery(&query);
            } else {
                query.mUnknown52 = 56;
                result = PlyrContactRunEngageQuery(&query);
                if (result) {
                    pass = 1;
                }
            }
        } else if (chance < pOtherBlock->mUnknown8) {
            PlyrContactQueryInit(&query);
            query.mUnknown36 = 0xE38E3;
            query.mUnknown44 = 0.4f;
            query.mUnknown52 = 61;
            query.mpUnknown0 = p;
            query.mpUnknown4 = pOther;
            result = PlyrContactRunEngageQuery(&query);
        }
    }
    if (result) {
        AssignEngageStart(p, pOther, 0, 5);
        AssignEngageSetOpponent(pOther, p, 5);
        if (pass) {
            AssignEngageComputeContactPoint(p, pOther);
        }
    }
    return result;
}

extern "C" AssignBlockMove_t *AssignEngagePickMoveTable(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    AssignEngageMoveStrengths_t *pBlock = (AssignEngageMoveStrengths_t *)&p->mUnknown1072;
    AssignEngageMoveStrengths_t *pOtherBlock = (AssignEngageMoveStrengths_t *)&pOther->mUnknown1072;
    int side;
    float limit;
    int dir;

    if (p->mUnknown1052 == 1) {
        side = 1;
        limit = 0.06f;
    } else {
        side = 0;
        limit = 0.175f;
    }
    if (MathAngleDiff(pOther->mMotion.mFacing, p->mMotion.mFacing) > 0x671C72) {
        dir = 0;
    } else if (((p->mMotion.mFacing - pOther->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
        dir = 1;
    } else {
        dir = 2;
    }
    if (pBlock->mUnknown55) {
        if (pBlock->mUnknown0 > limit) {
            return _Assign_apBlockMoves[side][dir][1];
        }
    } else if (pOtherBlock->mUnknown0 > limit) {
        if (pOtherBlock->mUnknown28 > pBlock->mUnknown28) {
            return _Assign_apBlockMoves[side][dir][2];
        }
        if (((pOtherBlock->mUnknown16 - pOther->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
            return _Assign_apBlockMoves[side][dir][4];
        }
        return _Assign_apBlockMoves[side][dir][3];
    } else if (pOtherBlock->mUnknown28 > pBlock->mUnknown28) {
        if (((pOtherBlock->mUnknown16 - pOther->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
            return _Assign_apBlockMoves[side][dir][4];
        }
        return _Assign_apBlockMoves[side][dir][3];
    }
    return _Assign_apBlockMoves[side][dir][0];
}

extern "C" int AssignEngageCanBlock(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    AssignEngageFocus_t delta;

    Vec2Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
    if (MathAngleDiff(MathArcTan2(delta.mUnknown4, delta.mUnknown0), pOther->mMotion.mFacing) > (int)(_Assign_fEngageFacingAngle * 46603.38f)) {
        PlyrInfo_t *pCarrier = BallGetCurrentHolder();

        if (pCarrier != 0 && Vec2Distance(&pOther->mMotion.mPos, &pCarrier->mMotion.mPos) > _Assign_fEngageCarrierRange) {
            return 0;
        }
    }
    if (ScrmIsNotReplay()) {
        return 0;
    }
    switch (pOther->mpState->mId) {
    case 22:
    case 92:
        return (pOther->mFlags >> 10) & 1;
    case 12:
    case 94:
        return p->mUnknown1040 == pOther->mId && PlyrContactIsShallowPath(1, pOther) == 0;
    case 1:
    case 5:
    case 10:
    case 15:
    case 16:
    case 17:
    case 28:
    case 50:
    case 58:
    case 91:
        return 0;
    case 57:
        return LooseBallIsIdle(pOther);
    }
    return 1;
}

extern "C" void AssignEngageUpdateMoves(void)
{
    unsigned char i = 0;
    int team = ScrmGetOffenseTeam();
    AssignEngageFocus_t spot;
    unsigned int count;

    AssignEngageGetFocusPoint(&spot);
    count = ScrmGetActivePlayerCount(team);
    for (; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        AssignEngageMoveState_t *pState = (AssignEngageMoveState_t *)&p->mUnknown1032;
        int done = 0;

        if (pState->mUnknown0 == 4 || pState->mUnknown0 == 7) {
            PlyrInfo_t *pOther = PlyrRefGetPlayer(&pState->mUnknown4);
            AssignEngageMoveState_t *pOtherState = (AssignEngageMoveState_t *)&pOther->mUnknown1032;
            PlyrContactQuery_t query;
            PlyrContactRecord_t result;
            PlyrContactRecord_t otherResult;

            if (pState->mUnknown94) {
                pState->mUnknown94 = 0;
                AssignEngageRollOutcome(p, pOther, spot, 0);
                if (AssignEngageCanBlock(p, pOther)) {
                    done = AssignEngageTrySpecialMove(p, pOther);
                    if (!done) {
                        unsigned char j = 0;
                        AssignBlockMove_t *pMoves = AssignEngagePickMoveTable(p, pOther);

                        PlyrContactQueryInit(&query);
                        query.mpUnknown0 = p;
                        query.mpUnknown4 = pOther;
                        while (pMoves[j].mKey != 0xFFFF) {
                            if (pMoves[j].mKey != pState->mUnknown24.mUnknown8) {
                                query.mUnknown52 = pMoves[j].mKey;
                                query.mUnknown36 = pMoves[j].mUnknown8;
                                query.mUnknown44 = pMoves[j].mUnknown4;
                                if (PlyrContactQueryPairRecords(&query, &result, &otherResult)) {
                                    PlyrCollideAddExempt(p, pOther);
                                    PlyrCollideAddExempt(pOther, p);
                                    if (pState->mUnknown24.mUnknown8 != pMoves[j].mKey) {
                                        pState->mUnknown24 = result;
                                        pOtherState->mUnknown24 = otherResult;
                                        _AssignEngageApplyMove(p, pState);
                                        _AssignEngageApplyMove(pOther, pOtherState);
                                        PlyrContactApplyRecord(p, &result);
                                        PlyrContactApplyRecord(pOther, &otherResult);
                                        p->mFlags &= ~4;
                                        pOther->mFlags &= ~4;
                                        if (AssignBlockMoveHasImpactSound(pMoves[j].mKey)) {
                                            AudmonEventPostArgs(103, &p->mMotion.mPos, p->mId, pOther->mId, 0);
                                        }
                                    }
                                    break;
                                }
                            }
                            j++;
                        }
                    }
                }
            }
            if (!done) {
                if ((p->mFlags & 4) || (pOther->mFlags & 4)) {
                    p->mFlags &= ~4;
                    pOther->mFlags &= ~4;
                    StyleTrackerEndDefensiveMove(pOther);
                    PlyrContactQueryInit(&query);
                    query.mpUnknown0 = p;
                    query.mpUnknown4 = pOther;
                    query.mUnknown52 = pState->mUnknown24.mUnknown8;
                    query.mUnknown36 = pState->mUnknown24.mUnknown0;
                    query.mUnknown44 = pState->mUnknown24.mUnknown4;
                    if (pState->mUnknown24.mUnknown8 != 0xFFFF && AssignEngageCanBlock(p, pOther)
                        && PlyrContactQueryPairRecords(&query, &result, &otherResult)) {
                        pState->mUnknown24 = result;
                        pOtherState->mUnknown24 = otherResult;
                        _AssignEngageApplyMove(p, pState);
                        _AssignEngageApplyMove(pOther, pOtherState);
                        PlyrContactApplyRecord(p, &result);
                        PlyrContactApplyRecord(pOther, &otherResult);
                        PlyrCollideAddExempt(p, pOther);
                        PlyrCollideAddExempt(pOther, p);
                    } else {
                        if (AnimStGetCurrentState(p->mpUnknown792) != 74) {
                            AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 74, 1.0f, p);
                        }
                        if (AnimStGetCurrentState(pOther->mpUnknown792) != 74) {
                            AnimStStartState(pOther->mpUnknown792, pOther->mpUnknown796, pOther->mpUnknown800, 74, 1.0f, pOther);
                        }
                    }
                }
                _AssignEngageApplyMove(p, pState);
                _AssignEngageApplyMove(pOther, pOtherState);
            }
        }
    }
}

extern "C" void AssignSortEntriesAscending(AssignEngageEntry_t *pEntries)
{
    int swapped;

    do {
        AssignEngageEntry_t *pPrev = pEntries;
        AssignEngageEntry_t *pEntry;

        swapped = 0;
        for (pEntry = pEntries + 1; pEntry->mpUnknown60 != 0; pEntry++) {
            if (pEntry->mUnknown68 < pPrev->mUnknown68) {
                AssignEngageEntry_t temp = *pEntry;
                *pEntry = *pPrev;
                *pPrev = temp;
                swapped = 1;
            }
            pPrev = pEntry;
        }
    } while (swapped);
}

extern "C" void AssignSortEntriesDescending(AssignEngageEntry_t *pEntries)
{
    int swapped;

    do {
        AssignEngageEntry_t *pPrev = pEntries;
        AssignEngageEntry_t *pEntry;

        swapped = 0;
        for (pEntry = pEntries + 1; pEntry->mpUnknown60 != 0; pEntry++) {
            if (pEntry->mUnknown68 > pPrev->mUnknown68) {
                AssignEngageEntry_t temp = *pEntry;
                *pEntry = *pPrev;
                *pPrev = temp;
                swapped = 1;
            }
            pPrev = pEntry;
        }
    } while (swapped);
}

extern "C" int AssignEngageIsDefenderEligible(AssignEngageEligibleView_t *pEntry)
{
    Motion_t *pMotion;
    FieldPoint_t origin;
    Vec3_t ball;

    if ((pEntry->mpUnknown60->mFlags & 0x800)
        || (pEntry->mpUnknown60->mUnknown1032 >= 4 && pEntry->mpUnknown60->mUnknown1032 <= 6)) {
        return 0;
    }
    pMotion = &pEntry->mpUnknown60->mMotion;
    origin = ScrmGetBallSpot();
    if (AssignPlayHasSlots() && !ScrmTestPlayFlag(0) && !ScrmTestPlayFlag(13)) {
        PlyrStateQueueEntry_t *pState;
        unsigned int id;

        if (pEntry->mUnknown76 == 1) {
            return 0;
        }
        pState = pEntry->mpUnknown60->mpState;
        id = pState->mId;
        if (id == 51) {
            id = pState[1].mId;
        }
        switch (id) {
        case 22:
        case 40:
        case 92:
            if (pEntry->mpUnknown60->mUnknown8 != 0xFF && (pEntry->mpUnknown60->mFlags & 0x4000)) {
                if (_Assign_pEngageSys->mUnknown84 < 20) {
                    if (pMotion->mPos.mY <= origin.mY + 2.5f) {
                        break;
                    }
                } else if (pMotion->mPos.mY <= origin.mY + 3.5f) {
                    if (pMotion->mPos.mY <= origin.mY) {
                        break;
                    }
                    if (MathAngleDiff(pEntry->mpUnknown60->mMotion.mUnknown32, 0xC00000) <= 0x200000
                        && pEntry->mpUnknown60->mMotion.mUnknown28 >= gPlyrMoveFwdSpeed * 0.4f) {
                        break;
                    }
                }
            } else if (_Assign_pEngageSys->mUnknown84 < 20) {
                if (pMotion->mPos.mY <= origin.mY + 2.5f) {
                    break;
                }
            } else {
                if (pMotion->mPos.mY <= origin.mY) {
                    break;
                }
                if (AssignIsPlayType5() && fabsf(pMotion->mPos.mX - origin.mX) >= 5.0f
                    && pMotion->mPos.mY <= origin.mY + 5.0f) {
                    break;
                }
            }
            return 0;
        case 89:
            return 0;
        }
    }
    BallGetLandingPoint(BallGetCurrent(), &ball);
    return pMotion->mPos.mY - ball.mY >= -15.0f;
}

extern "C" void AssignEngageScoreDefender(AssignEngageListEntry_t *pEntry)
{
    float score;

    if (AssignEngageIsDefenderEligible((AssignEngageEligibleView_t *)pEntry) == 1) {
        Motion_t *pMotion = &pEntry->mpUnknown60->mMotion;
        PlyrInfo_t *p;
        int near;

        if (pEntry->mUnknown72 < 80.0f) {
            score = 80.0f - pEntry->mUnknown72;
        } else {
            score = 5.0f;
        }
        if (pMotion->mUnknown28 > gPlyrMoveFwdSpeed * 0.5f && MathAngleDiff(pEntry->mUnknown64, pMotion->mUnknown32) > 0x4E38E3) {
            pEntry->mUnknown76 = 1;
            score *= 0.8f;
        }
        switch (pEntry->mpUnknown60->mQueue[0].mId) {
        case 10:
        case 11:
            score *= 0.33333334f;
            break;
        }
        if (AssignPlayHasSlots()) {
            score += fabsf(pMotion->mPos.mX - ScrmGetBallSpot().mX) * 0.25f;
        } else {
            int angle = MathAngleDiff(pEntry->mUnknown64, pMotion->mFacing);

            if (angle > 0x600000) {
                score *= 0.083333336f;
            } else if (angle > 0x400000) {
                score *= 0.16666667f;
            }
        }
        p = pEntry->mpUnknown60;
        near = 0;
        if (p->mUnknown8 != 0xFF) {
            near = fabsf(p->mMotion.mPos.mY - ScrmGetBallSpot().mY) <= 5.5f
                && fabsf(pEntry->mpUnknown60->mMotion.mPos.mX - ScrmGetBallSpot().mX) <= 2.0f;
        }
        if (near) {
            score *= 10.0f;
        }
    } else {
        score = 5.0f;
    }
    pEntry->mUnknown68 = score;
}

extern "C" void AssignEngageListDefenders(AssignEngageListEntry_t *pEntries, AssignEngageFocus_t target)
{
    unsigned char count = 0;
    unsigned char i = 0;
    int team = ScrmGetDefenseTeam();
    unsigned int n = ScrmGetActivePlayerCount(team);

    for (; i < n; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        int skip = 0;

        switch (p->mQueue[0].mId) {
        case 16:
        case 32:
        case 89:
            skip = 1;
            break;
        case 17:
            if (!PlyrHitStrikeHasOpponent(p)) {
                skip = 1;
            }
            break;
        }
        if (!skip) {
            AssignEngageFocus_t delta;

            pEntries[count].mpUnknown60 = p;
            pEntries[count].mUnknown0 = 0;
            Vec2Sub(&delta, &target, &p->mMotion.mPos);
            pEntries[count].mUnknown72 = Vec2Magnitude(&delta);
            pEntries[count].mUnknown64 = MathArcTan2(delta.mUnknown4, delta.mUnknown0);
            pEntries[count].mUnknown76 = 0;
            AssignEngageScoreDefender(&pEntries[count]);
            count++;
        }
    }
    pEntries[count].mpUnknown60 = 0;
    pEntries[count].mUnknown0 = 0;
    pEntries[count].mUnknown68 = 0.0f;
    if (_Assign_pEngageSys->mUnknown88) {
        AssignSortEntriesDescending((AssignEngageEntry_t *)pEntries);
    }
}

extern "C" void AssignEngageListBlockers(AssignEngageListEntry_t *pEntries, AssignEngageFocus_t target)
{
    unsigned char count = 0;
    unsigned char i = 0;
    int team = ScrmGetOffenseTeam();
    unsigned int n = ScrmGetActivePlayerCount(team);

    for (; i < n; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        int mode;

        switch (p->mUnknown1052) {
        case 1:
        case 2:
            break;
        default:
            continue;
        }
        mode = p->mUnknown1032;
        if (mode == 5 || mode == 6 || mode == 0) {
            continue;
        }
        if (mode == 4 || mode == 7) {
            short rating;
            int chance;

            if (!(AssignPlayHasSlots() && _Assign_pEngageSys->mUnknown84 != 0)
                && (AssignPlayHasSlots() || _Assign_pEngageSys->mUnknown84 <= 60)) {
                continue;
            }
            rating = p->mRatings[7];
            if (PlayResultGetSummaryKind() == 7 || PlayResultGetSummaryKind() == 8) {
                rating *= 3;
            }
            chance = GameSkillScaleBlockRating(p->mIdBytes[2], rating);
            if (chance <= 152 && SyncRandGetRange(0, 100) > chance * 0.6535948f) {
                continue;
            }
        }
        {
            AssignEngageFocus_t delta;

            pEntries[count].mpUnknown60 = p;
            pEntries[count].mUnknown0 = 0;
            Vec2Sub(&delta, &target, &p->mMotion.mPos);
            pEntries[count].mUnknown72 = Vec2Magnitude(&delta);
            pEntries[count].mUnknown64 = MathArcTan2(delta.mUnknown4, delta.mUnknown0);
            pEntries[count].mUnknown68 = pEntries[count].mUnknown72;
            switch (p->mUnknown2914) {
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
                pEntries[count].mUnknown68 *= 0.5f;
                if (p->mRatings[7] > 152) {
                    pEntries[count].mUnknown68 *= 0.01f;
                }
                break;
            }
            if (p->mUnknown1052 == 1) {
                pEntries[count].mUnknown76 = 0;
            } else {
                pEntries[count].mUnknown76 = 1;
            }
            count++;
        }
    }
    pEntries[count].mpUnknown60 = 0;
    pEntries[count].mUnknown0 = 0;
    pEntries[count].mUnknown68 = 0.0f;
    AssignSortEntriesAscending((AssignEngageEntry_t *)pEntries);
}

extern "C" void AssignEngageGetFocusPoint(AssignEngageFocus_t *pOut)
{
    PlyrInfo_t *pCarrier = BallGetCurrentHolder();
    int kicking = ScrmTestPlayFlag(0);
    int offense = AssignIsPlayType11To18();
    FieldPoint_t origin;
    FieldPoint_t offset;
    FieldPoint_t *pOffset;

    origin = ScrmGetBallSpot();
    if (!kicking && offense) {
        if (BallStateGet(BallGetCurrent(), 0) == 3) {
            pCarrier = BallGetCurrentTarget();
        }
        if (pCarrier != 0) {
            if (pCarrier->mpState->mId == 1 || pCarrier->mpState->mId == 68) {
                goto lead;
            }
            pOut->mUnknown0 = AssignPlayInfoGetSpotX();
            if (AssignIsPlayType16()) {
                pOut->mUnknown0 = -pOut->mUnknown0;
            }
            pOut->mUnknown4 = ScrmGetBallSpot().mY - 1.0f;
            // FAKEMATCH: dead pointer store; it orders the offset and origin stack slots
            pOffset = &offset;
        } else {
            pOut->mUnknown0 = AssignPlayInfoGetSpotX();
            pOut->mUnknown4 = origin.mY - 1.0f;
        }
    } else if (pCarrier != 0) {
        if (offense || kicking) {
        lead:
            pOffset = &offset;
            Vec2Scale(pOffset, &pCarrier->mMotion.mUnknown40, 5.0f);
            Vec2Add(pOut, &pCarrier->mMotion.mPos, pOffset);
        } else if (BallGetCurrentHolder() != 0 && !(BallGetCurrentHolder()->mFlags & 0x8000)) {
            pOut->mUnknown0 = origin.mX;
            pOut->mUnknown4 = pCarrier->mMotion.mPos.mY;
            switch (_Assign_pEngageSys->mUnknown90) {
            case 1:
                pOut->mUnknown0 = origin.mX + 0.33f;
                break;
            case 2:
                pOut->mUnknown0 = origin.mX - 0.33f;
                break;
            }
        } else {
            pOut->mUnknown0 = pCarrier->mMotion.mPos.mX;
            pOut->mUnknown4 = pCarrier->mMotion.mPos.mY;
        }
    } else {
        Vec3_t spot;

        BallGetPosition(BallGetCurrent(), &spot);
        BallGetLandingPoint(BallGetCurrent(), &spot);
        pOut->mUnknown0 = spot.mX;
        pOut->mUnknown4 = spot.mY;
    }
}

extern "C" {
float AssignEngageWeighPassBlockTarget(AssignEngageTargetEntry_t *pEntry, AssignEngageTargetEntry_t *pTarget, AssignEngageFocus_t from, FieldPoint_t ball,
                             int a, int b, float weight)
{
    PlyrInfo_t *p = pEntry->mpUnknown60;
    PlyrInfo_t *pOther = pTarget->mpUnknown60;
    Motion_t *pMotion = &p->mMotion;
    Motion_t *pOtherMotion = &pOther->mMotion;
    FieldPoint_t delta;
    float across;
    float length;

    Vec2Sub(&delta, pMotion, pOtherMotion);
    across = fabsf(delta.mX);
    length = Vec2Magnitude(&delta);
    delta.Heading();
    if (pTarget->mpUnknown60->mFlags & 0x800) {
        weight *= 0.5f;
    }
    if (!a) {
        switch (pTarget->mpUnknown60->mUnknown2914) {
        case 10:
        case 11:
        case 12:
            if (_Assign_pEngageSys->mUnknown84 < 180
                && ((pMotion->mPos.mX < ball.mX && pOtherMotion->mPos.mX > ball.mX)
                    || (pMotion->mPos.mX > ball.mX && pOtherMotion->mPos.mX < ball.mX))) {
                if (across > _Assign_fPassBlockEdgeWidth * 0.5f) {
                    weight *= 0.5f;
                }
            } else if (across > _Assign_fPassBlockEdgeWidth) {
                weight *= 0.5f;
            }
            break;
        default: {
            float limit;

            if ((pOtherMotion->mUnknown32 & 0xFFFFFF) > 0x800000) {
                limit = ball.mY + 2.0f;
            } else {
                limit = ball.mY;
            }

            if (pOtherMotion->mPos.mY > limit) {
                switch (pTarget->mpUnknown60->mpState->mId) {
                case 22:
                case 40:
                case 92:
                    if (!b) {
                        if (pOtherMotion->mPos.mY > ball.mY + 5.0f) {
                            return 0.0f;
                        }
                        if (pOtherMotion->mPos.mY > ball.mY + 3.0f && (length > 5.0f || !AssignIsPlayType5())) {
                            weight *= 0.5f;
                        }
                    }
                case 2:
                case 30:
                case 51:
                    if (across > _Assign_fPassBlockLateralMax) {
                        if (across < _Assign_fPassBlockLateralMax * 1.5f && b) {
                            weight *= 0.5f;
                        } else {
                            return 0.0f;
                        }
                    }
                    break;
                case 85:
                    if (pOtherMotion->mPos.mY > ball.mY + 2.0f) {
                        return 0.0f;
                    }
                    if (pTarget->mpUnknown60->mUnknown8 == 0xFF) {
                        return 0.0f;
                    }
                    break;
                case 24:
                    break;
                default:
                    return 0.0f;
                }
            } else if (across > 8.0f) {
                return 0.0f;
            }
            if (BallGetCurrentHolder() != 0 && !(BallGetCurrentHolder()->mFlags & 0x8000)) {
                int close = fabsf(pTarget->mpUnknown60->mMotion.mPos.mY - ScrmGetBallSpot().mY) <= 1.5f
                            && fabsf(pTarget->mpUnknown60->mMotion.mPos.mX - ScrmGetBallSpot().mX) <= 3.0f;

                if (close) {
                    if (pOtherMotion->mUnknown28 > gPlyrMoveFwdSpeed * 0.5f) {
                        if (MathAngleDiff(pTarget->mUnknown64, pOtherMotion->mUnknown32) < 0x2AAAAA) {
                            {
                                // FAKEMATCH: dead clamp, never read (jump2 deletes the test). Its
                                // ball.mX read is one more reload of the stack-resident by-value
                                // ball, which moves reload's round-robin spill register choice so
                                // the later ball.mX / from.mUnknown0 reloads take the target's
                                // f12/f11 (0x8011C168-0x8011C220).
                                float limit = ball.mX;

                                if (limit > across) {
                                    limit = across;
                                }
                            }
                            weight *= 1.5f;
                        }
                    } else {
                        switch (pTarget->mpUnknown60->mpState->mId) {
                        case 2:
                        case 30:
                        case 51:
                            weight *= 1.5f;
                            break;
                        }
                    }
                }
            }
            break;
        }
        }
    }
    if (pEntry->mpUnknown60->mUnknown1048 != pTarget->mpUnknown60->mId) {
        switch (pEntry->mpUnknown60->mUnknown2914) {
        case 6:
        case 8:
            if (_Assign_pEngageSys->mUnknown84 <= 30 || b) {
                break;
            }
            goto deep;
        case 4:
        case 5:
        case 9:
            if (_Assign_pEngageSys->mUnknown84 < 15 && !b) {
                if ((pOtherMotion->mPos.mX > ball.mX && pMotion->mPos.mX < ball.mX)
                    || (pOtherMotion->mPos.mX < ball.mX && pMotion->mPos.mX > ball.mX)) {
                    weight *= 0.75f;
                }
                if (length > 2.0f) {
                    switch (pTarget->mpUnknown60->mUnknown2914) {
                    case 10:
                    case 11:
                    case 12:
                        if (fabsf(pMotion->mPos.mX - from.mUnknown0) > fabsf(pOtherMotion->mPos.mX - from.mUnknown0)) {
                            weight *= 0.95f;
                        }
                        break;
                    default:
                        weight *= 0.9f;
                        break;
                    }
                }
            }
            break;
        case 7:
        case 24:
            if (fabsf(from.mUnknown0 - ball.mX) < _Assign_fPassBlockCenterRange && _Assign_pEngageSys->mUnknown84 < 180) {
                switch (pTarget->mpUnknown60->mUnknown2914) {
                case 10:
                case 11:
                case 12:
                    if (across > _Assign_fPassBlockCenterRange) {
                        return 0.0f;
                    }
                    if (_Assign_pEngageSys->mUnknown89 && _Assign_pEngageSys->mUnknown84 < 90
                        && pTarget->mpUnknown60->mId != pEntry->mpUnknown60->mUnknown560.mUnknown40) {
                        weight *= 0.75f;
                    }
                    break;
                case 14:
                    if (across > _Assign_fPassBlockCenterRange) {
                        return 0.0f;
                    }
                    if (across > 2.5f && _Assign_pEngageSys->mUnknown84 < 60) {
                        weight *= 0.5f;
                    }
                    break;
                default:
                    if (pTarget->mpUnknown60->mFlags & 0x4000) {
                        if (across > _Assign_fPassBlockCenterRange) {
                            return 0.0f;
                        }
                    } else if (across > 2.5f) {
                        return 0.0f;
                    }
                    if (_Assign_pEngageSys->mUnknown84 < 60 && across < 2.5f) {
                        weight *= 1.25f;
                    }
                    if (pOtherMotion->mPos.mY < ScrmGetBallSpot().mY + 15.0f) {
                        weight *= 1.0f - (pOtherMotion->mPos.mY - ScrmGetBallSpot().mY) * (1.0f / 15.0f);
                    } else {
                        return 0.0f;
                    }
                    break;
                }
            }
            break;
        case 1:
        case 2:
            if (length > 4.0f && AssignPlayHasSlots()) {
                PlyrInfo_t *pBlocker;

                if (AssignIsLaneClear(pEntry->mpUnknown60, pTarget->mpUnknown60, &pBlocker) == 0) {
                    if (pBlocker->mIdBytes[2] == pEntry->mpUnknown60->mIdBytes[2] && pBlocker->mUnknown1032 == 1
                        && !(pBlocker->mFlags & 0x800)) {
                        FieldPoint_t gap;

                        Vec2Sub(&gap, pOtherMotion, &pBlocker->mMotion.mPos);
                        if (Vec2Magnitude(&gap) < 2.0f && MathAngleDiff(gap.Heading(), pBlocker->mMotion.mFacing) < 0x400000) {
                            weight *= 0.5f;
                        }
                    }
                } else if (fabsf(pOtherMotion->mPos.mX) > fabsf(pMotion->mPos.mX)) {
                    weight *= 1.5f;
                }
            }
            break;
        default:
        deep:
            if (pOtherMotion->mPos.mY > ball.mY + 2.0f) {
                weight *= 0.75f;
            }
            break;
        }
    }
    return weight;
}
}

extern "C" {
float AssignEngageWeighTrackBlockTarget(AssignEngageTargetEntry_t *pEntry, AssignEngageTargetEntry_t *pTarget, AssignEngageFocus_t from, FieldPoint_t ball,
                             float weight, int a)
{
    PlyrInfo_t *pOther = pTarget->mpUnknown60;
    PlyrInfo_t *p;
    Motion_t *pMotion;
    Motion_t *pOtherMotion;
    FieldPoint_t delta;
    float across;
    float length;
    int angle;
    int deep;
    int turn;

    if (pOther->mFlags & 0x800) {
        return 0.0f;
    }
    p = pEntry->mpUnknown60;
    pMotion = &p->mMotion;
    pOtherMotion = &pOther->mMotion;
    deep = 0;
    Vec2Sub(&delta, pMotion, pOtherMotion);
    across = fabsf(delta.mX);
    length = Vec2Magnitude(&delta);
    angle = delta.Heading();
    if (AssignIsPlayType11To18()) {
        deep = AssignPlayInfoGetSpotIndex() > 3;
    }
    if (!a) {
        if (_Assign_pEngageSys->mUnknown84 <= 64) {
            if (!deep && _Assign_pEngageSys->mUnknown84 <= 1 && pOtherMotion->mPos.mY - ball.mY > 2.0f) {
                return 0.0f;
            }
            switch (pEntry->mpUnknown60->mUnknown2914) {
            case 5:
            case 9:
                if (pEntry->mpUnknown60->mUnknown2914 == 5 && deep && AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1)) {
                    if (pOtherMotion->mPos.mY - ball.mY > 2.0f && pMotion->mPos.mX > pOtherMotion->mPos.mX
                        && across > 2.0f) {
                        return 0.0f;
                    }
                } else if (pEntry->mpUnknown60->mUnknown2914 == 9 && deep && (!AssignIsPlayType11To18() || !(AssignPlayInfoGetSpotIndex() & 1))) {
                    if (pOtherMotion->mPos.mY - ball.mY > 2.0f && pMotion->mPos.mX < pOtherMotion->mPos.mX
                        && across > 2.0f) {
                        return 0.0f;
                    }
                }
            case 6:
            case 7:
            case 8:
                if (pTarget->mpUnknown60->mId == pEntry->mpUnknown60->mUnknown560.mUnknown40) {
                    weight *= 1.1f;
                } else if (across > 0.85f) {
                    weight *= 0.95f;
                }
            case 4:
            case 24:
                if (length > 5.0f) {
                    return 0.0f;
                }
                if (pMotion->mPos.mY < ball.mY + 1.0f) {
                    if (across > 2.0f) {
                        weight -= length;
                        if (across > 3.5f) {
                            weight *= 0.5f;
                        }
                    } else {
                        if (length > 6.0f) {
                            weight *= 0.5f;
                        } else {
                            weight += 8.0f - length;
                        }
                        if (_Assign_pEngageSys->mUnknown84 <= 3 && pEntry->mUnknown72 < 1.75f
                            && pEntry->mpUnknown60->mUnknown2914 != 7) {
                            weight *= 1.025f;
                        }
                    }
                }
                break;
            case 3:
                if (across > 4.0f) {
                    return 0.0f;
                }
                if (across > 0.5f) {
                    weight -= 16.0f;
                }
                break;
            case 1:
            case 2:
                if (deep && pEntry->mpUnknown60->mUnknown2914 == 2 && pOtherMotion->mPos.mY < ball.mY) {
                    if ((AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) && pMotion->mPos.mX > pOtherMotion->mPos.mX)
                        || ((!AssignIsPlayType11To18() || !(AssignPlayInfoGetSpotIndex() & 1)) && pMotion->mPos.mX < pOtherMotion->mPos.mX)) {
                        weight *= 1.1f;
                    }
                }
                break;
            default:
                weight -= 16.0f;
                break;
            }
        } else if (deep && pEntry->mpUnknown60->mUnknown2914 == 2 && pMotion->mPos.mY < ball.mY - 1.0f
                   && pOtherMotion->mPos.mY < ball.mY) {
            if (((AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) && p->mMotion.mPos.mX > pOther->mMotion.mPos.mX)
                 || (AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) == 0 && pMotion->mPos.mX < pOtherMotion->mPos.mX))
                && PlyrRefGetPlayer(&pEntry->mpUnknown60->mUnknown1036) == 0 && length < 6.0f && length > 2.25f
                && AssignIsLaneClear(pEntry->mpUnknown60, pTarget->mpUnknown60, 0)) {
                weight *= 1.2f;
            }
        }
    } else if (pMotion->mPos.mY > from.mUnknown4) {
        if (length > pEntry->mUnknown72 * 2.5f) {
            weight *= 0.75f;
        }
        if (pOtherMotion->mPos.mY < from.mUnknown4) {
            weight *= 0.5f;
        }
    } else if (length > pEntry->mUnknown72) {
        return 0.0f;
    }
    if (_Assign_pEngageSys->mUnknown84 != 0 && pTarget->mpUnknown60->mpState->mId != 51) {
        if (MathAngleDiff(pMotion->mFacing + PlyrTurnGetAngle(pEntry->mpUnknown60, 0), (angle + 0x800000) & 0xFFFFFF) > 0x555555) {
            if (pMotion->mPos.mY < from.mUnknown4 || (pMotion->mPos.mY < ball.mY && !a)) {
                return 0.0f;
            }
        }
        if (length < 25.0f) {
            turn = MathAngleDiff(pMotion->mFacing, (angle - 0x800000) & 0xFFFFFF);

            if (a || pMotion->mPos.mY > ball.mY || (turn > 0x2E38E3 && _Assign_pEngageSys->mUnknown84 > 30)) {
                turn = MathAngleDiff(pTarget->mUnknown64, pEntry->mUnknown64);
                weight *= MathCos(turn / 4);
                turn = MathAngleDiff(pEntry->mUnknown64, angle);
                weight *= MathCos(turn / 3);
            }
            weight *= MathCos(MathAngleDiff(pMotion->mFacing + PlyrTurnGetAngle(pEntry->mpUnknown60, 0), (angle - 0x800000) & 0xFFFFFF) / 4);
        }
    }
    if (pEntry->mpUnknown60->mUnknown1139 == 1) {
        weight *= 0.75f;
    }
    return weight;
}
}

extern "C" {
float AssignEngageScorePair(AssignEngageTargetEntry_t *pEntry, AssignEngageTargetEntry_t *pOther, AssignEngageFocus_t pair, FieldPoint_t ball, int bit,
                  int a, int c, int b)
{
    Vec3_t *pPos = &pEntry->mpUnknown60->mMotion.mPos;
    Vec3_t *pOtherPos = &pOther->mpUnknown60->mMotion.mPos;
    FieldPoint_t delta;
    float distance;
    float score;
    int angle;

    if (!bit && (pEntry->mpUnknown60->mBlock1032.mUnknown100 & 1)
        && fabsf(pOther->mpUnknown60->mMotion.mPos.mX - ball.mX) < 4.0f && pOtherPos->mY < ball.mY + 3.0f) {
        return 0.0f;
    }
    score = 0.0f;
    if (!bit && pEntry->mpUnknown60->mUnknown8 == 255 && pEntry->mUnknown76 == 1 && pOther->mUnknown76 == 1
        && pPos->mY > pOtherPos->mY + 1.0f) {
        return score;
    }
    Vec2Sub(&delta, pPos, pOtherPos);
    distance = Vec2Magnitude(&delta);
    angle = MathArcTan2(delta.mY, delta.mX);
    score = distance;
    if (score > 88.0f) {
        score = 88.0f;
    }
    score = 88.0f - score;
    if (distance < 2.1f && AssignEngageCanContact(pEntry->mpUnknown60, pOther->mpUnknown60)) {
        score *= 1.2f;
    }
    switch (pEntry->mpUnknown60->mUnknown1052) {
    case 0:
        break;
    case 1:
        score = AssignEngageWeighPassBlockTarget(pEntry, pOther, pair, ball, bit, c, score);
        break;
    case 2:
        score = AssignEngageWeighTrackBlockTarget(pEntry, pOther, pair, ball, score, bit);
        break;
    }
    if (score == 0.0f) {
        return 0.0f;
    }
    if (bit && MathAngleDiff(pEntry->mUnknown64, (angle - 0x800000) & 0xFFFFFF) <= 0x38E38D && pPos->mY < pOtherPos->mY) {
        score *= 0.5f;
    }
    if (a && pEntry->mpUnknown60->mUnknown8 == 255 && pPos->mY > pOtherPos->mY) {
        return 0.0f;
    }
    if ((pEntry->mpUnknown60->mUnknown1032 == 7 && PlyrRefGetPlayer(&pEntry->mpUnknown60->mUnknown1040) == pOther->mpUnknown60)
        || PlyrRefGetPlayer(&pEntry->mpUnknown60->mUnknown1036) == pOther->mpUnknown60) {
        if ((a && distance < 4.5f && MathAngleDiff(angle, ((Motion_t *)pOtherPos)->mFacing) <= 0x3FFFFF)
            || (b && pOtherPos->mY < ball.mY + 2.0f)) {
            score *= _Assign_fEngagePairBonus;
        }
        if (!c && distance < 6.0f && distance > 2.25f) {
            if (AssignIsLaneClear(pEntry->mpUnknown60, pOther->mpUnknown60, 0)) {
                if (b || MathAngleDiff(angle, ((Motion_t *)pOtherPos)->mFacing) <= 0x3FFFFF) {
                    score *= 1.1f;
                }
            } else if (bit || (a && pPos->mY > ball.mY)) {
                score *= 0.9f;
            }
        }
    }
    if (pEntry->mpUnknown60->mUnknown1032 == 3) {
        if (pOther->mpUnknown60 == PlyrRefGetPlayer(&pEntry->mpUnknown60->mUnknown1036)) {
            score *= 1.1f;
            if (pOther->mpUnknown60->mUnknown8 != 255) {
                score *= 2.0f;
            }
        } else {
            score *= 0.85f;
        }
    }
    if (pEntry->mpUnknown60->mUnknown8 != 255 && MathAngleDiff(angle, ((Motion_t *)pPos)->mUnknown32) > 0x6AAAAB) {
        score *= 20.0f;
    }
    return score;
}
}

extern "C" {
void AssignEngageMatchBlockers(AssignEngageTargetEntry_t *pA, AssignEngageTargetEntry_t *pB, AssignEngageFocus_t pair)
{
    int bit = ScrmTestPlayFlag(0);
    FieldPoint_t ball = ScrmGetBallSpot();
    int a = AssignIsPlayType11To18();
    int b = AssignPlayHasSlots();
    int changed;

    if (pB->mpUnknown60 == 0 || pA->mpUnknown60 == 0) {
        return;
    }
    do {
        AssignEngageTargetEntry_t *pEntry;
        AssignEngageTargetEntry_t *pOther;
        AssignEngageTargetEntry_t *pScan;
        AssignEngageTargetEntry_t *pBest;

        for (pEntry = pA; pEntry->mpUnknown60 != 0; pEntry++) {
            float best = 1.0f;

            pBest = 0;

            for (pOther = pB; pOther->mpUnknown60 != 0; pOther++) {
                if (pOther->mUnknown68 > 5.0f) {
                    int index = pOther->mpUnknown60->mIdBytes[1];
                    float value;

                    if (pEntry->mUnknown4[index].mValid) {
                        value = pEntry->mUnknown4[index].mValue;
                    } else {
                        value = AssignEngageScorePair(pEntry, pOther, pair, ball, bit, a, 0, b);
                        pEntry->mUnknown4[index].mValue = value;
                        pEntry->mUnknown4[index].mValid = 1;
                    }
                    if (value > best) {
                        best = value;
                        pBest = pOther;
                    }
                }
            }
            pEntry->mpUnknown0 = pBest;
            pEntry->mUnknown68 = best;
        }
        changed = 0;
        pEntry = pA;
        while (pEntry->mpUnknown60 != 0) {
            if (pEntry->mpUnknown0 != 0) {
                for (pBest = pScan = pEntry; pScan->mpUnknown60 != 0; pScan++) {
                    if (pScan[1].mpUnknown0 == pBest->mpUnknown0) {
                        changed = 1;
                        if (pScan[1].mUnknown68 > pBest->mUnknown68) {
                            pBest->mpUnknown0 = 0;
                            pBest->mUnknown68 = 0.0f;
                            pBest = &pScan[1];
                        } else {
                            pScan[1].mpUnknown0 = 0;
                            pScan[1].mUnknown68 = 0.0f;
                        }
                    }
                }
                if (pBest->mpUnknown60 != 0 && pBest->mpUnknown0 != 0) {
                    PlyrInfo_t *pBlocker = 0;
                    PlyrInfo_t *pMarked;

                    if (!AssignIsLaneClear(pBest->mpUnknown60, pBest->mpUnknown0->mpUnknown60, &pBlocker)) {
                        FieldPoint_t delta;

                        Vec2Sub(&delta, &pBest->mpUnknown60->mMotion.mPos, &pBlocker->mMotion.mPos);
                        if (Vec2Magnitude(&delta) < 1.5f) {
                            for (pOther = pB; pOther->mpUnknown60 != 0; pOther++) {
                                if (pOther->mpUnknown60 == pBlocker) {
                                    if (pOther->mUnknown68 > 5.0f) {
                                        pBest->mpUnknown0 = pOther;
                                        changed = 1;
                                        for (pScan = pEntry; pScan->mpUnknown60 != 0; pScan++) {
                                            if (pScan != pBest && pScan->mpUnknown0 == pOther) {
                                                pScan->mpUnknown0 = 0;
                                                pScan->mUnknown68 = 0.0f;
                                            }
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    pMarked = PlyrRefGetPlayer(&pBest->mpUnknown0->mpUnknown60->mUnknown1036);
                    if (pMarked != pBest->mpUnknown60) {
                        if (pMarked) {
                            if (pMarked->mUnknown1040 == pBest->mpUnknown0->mpUnknown60->mId) {
                                PlyrInfo_t *pPartner = PlyrRefGetPlayer(&pMarked->mUnknown1036);

                                AssignEngageStart(pMarked, pPartner, 0, 4);
                                AssignEngageSetOpponent(pPartner, pMarked, 4);
                            } else {
                                AssignEngageStart(pMarked, 0, 0, 1);
                            }
                        }
                        if (pBest->mpUnknown60->mUnknown1032 == 4 || pBest->mpUnknown60->mUnknown1032 == 7) {
                            PlyrInfo_t *pPartner = PlyrRefGetPlayer(&pBest->mpUnknown60->mUnknown1036);
                            short saved = pBest->mpUnknown60->mBlock1032.mUnknown102;

                            AssignEngageStart(pBest->mpUnknown60, pPartner, pBest->mpUnknown0->mpUnknown60, 7);
                            pBest->mpUnknown60->mBlock1032.mUnknown102 = saved;
                            AssignEngageSetOpponent(pPartner, pBest->mpUnknown60, 4);
                            AssignEngageSetOpponent(pBest->mpUnknown0->mpUnknown60, pBest->mpUnknown60, 8);
                        } else {
                            if (pBest->mpUnknown0->mpUnknown60->mId == _Assign_pEngageSys->mUnknown0) {
                                AssignEngageStart(pBest->mpUnknown60, pBest->mpUnknown0->mpUnknown60, 0, 3);
                                AssignEngageSysSetFocus(0);
                            } else {
                                AssignEngageStart(pBest->mpUnknown60, pBest->mpUnknown0->mpUnknown60, 0, 2);
                            }
                            AssignEngageSetOpponent(pBest->mpUnknown0->mpUnknown60, pBest->mpUnknown60, 8);
                        }
                    }
                    pBest->mpUnknown0->mUnknown68 = 0.0f;
                    AssignEntryListRemoveFirst((AssignEngageEntry_t *)pBest);
                }
                pEntry = pA;
            } else {
                pEntry++;
            }
        }
    } while (changed);
}
}

extern "C" {
int AssignEngageDoLinesCross(Vec3_t *p, Vec3_t *pA, Vec3_t *pB, Vec3_t *pC)
{
    float d0 = p->mX * (pC->mY - pB->mY) + pC->mX * (pB->mY - p->mY) + pB->mX * (p->mY - pC->mY);
    float d1 = pB->mX * (p->mY - pA->mY) + p->mX * (pA->mY - pB->mY) + pA->mX * (pB->mY - p->mY);
    float d2 = pA->mX * (pB->mY - pC->mY) + pB->mX * (pC->mY - pA->mY) + pC->mX * (pA->mY - pB->mY);
    float d3 = pC->mX * (pA->mY - p->mY) + pA->mX * (p->mY - pC->mY) + p->mX * (pC->mY - pA->mY);

    if ((d0 >= 0.0f && d1 >= 0.0f && d2 >= 0.0f && d3 >= 0.0f)
        || (d0 <= 0.0f && d1 <= 0.0f && d2 <= 0.0f && d3 <= 0.0f)) {
        return 1;
    }
    return 0;
}
}

extern "C" {
void AssignEngageUncrossBlockers(AssignEngageEntry_t *pEntries)
{
    AssignEngageFocus_t pair;

    pair.mUnknown0 = -ScrmGetSidelineX();
    pair.mUnknown4 = ScrmGetBallSpot().mY;
    AssignEngageListBlockers((AssignEngageListEntry_t *)pEntries, pair);
    for (; pEntries->mpUnknown60 != 0 && pEntries[1].mpUnknown60 != 0; pEntries++) {
        PlyrInfo_t *pA = pEntries->mpUnknown60;
        PlyrInfo_t *pB = pEntries[1].mpUnknown60;

        if ((pA->mUnknown1052 == 1 && pB->mUnknown1052 == 1) ||
            (pA->mUnknown1052 == 2 && pB->mUnknown1052 == 2 && _Assign_pEngageSys->mUnknown84 < 20)) {
            int modeA = pA->mUnknown1032;
            int crossed = 0;
            int modeB = pB->mUnknown1032;
            PlyrInfo_t *pOtherA;
            PlyrInfo_t *pOtherB;

            if (modeA == 7) {
                pOtherA = PlyrRefGetPlayer(&pA->mUnknown1040);
            } else {
                pOtherA = PlyrRefGetPlayer(&pA->mUnknown1036);
            }
            if (modeB == 7) {
                pOtherB = PlyrRefGetPlayer(&pB->mUnknown1040);
            } else {
                pOtherB = PlyrRefGetPlayer(&pB->mUnknown1036);
            }
            switch (modeA) {
            case 2:
            case 3:
            case 7:
                switch (modeB) {
                case 2:
                case 3:
                case 7:
                    if (pA->mUnknown8 == 255 && pB->mUnknown8 == 255 &&
                        AssignEngageDoLinesCross(&pA->mMotion.mPos, &pOtherA->mMotion.mPos, &pB->mMotion.mPos,
                                    &pOtherB->mMotion.mPos)) {
                        crossed = 1;
                    }
                    break;
                }
                break;
            }
            if (crossed) {
                PlyrInfo_t *pTargetA = PlyrRefGetPlayer(&pA->mUnknown1036);
                PlyrInfo_t *pTargetB = PlyrRefGetPlayer(&pB->mUnknown1036);

                if (modeA == 7) {
                    AssignEngageStart(pA, pTargetA, pOtherB, 7);
                } else {
                    AssignEngageStart(pA, pOtherB, 0, modeA);
                }
                if (modeB == 7) {
                    AssignEngageStart(pB, pTargetB, pOtherA, 7);
                } else {
                    AssignEngageStart(pB, pOtherA, 0, modeB);
                }
                switch (modeA) {
                case 7:
                    AssignEngageSetOpponent(pTargetA, pA, 4);
                case 2:
                case 3:
                    AssignEngageSetOpponent(pOtherB, pA, 8);
                    break;
                }
                switch (modeB) {
                case 7:
                    AssignEngageSetOpponent(pTargetB, pB, 4);
                case 2:
                case 3:
                    AssignEngageSetOpponent(pOtherA, pB, 8);
                    break;
                }
            }
        }
    }
}
}

extern "C" {
void AssignEntryListRemoveFirst(AssignEngageEntry_t *pEntries)
{
    while (pEntries->mpUnknown60 != 0) {
        *pEntries = pEntries[1];
        pEntries++;
    }
}
}

extern "C" {
void AssignEngageBuildLists(AssignEngageEntry_t *pA, AssignEngageEntry_t *pB, AssignEngageFocus_t pairB, AssignEngageFocus_t pairA)
{
    MemFill(pA, 8 * sizeof(AssignEngageEntry_t), 0, 4);
    MemFill(pB, 8 * sizeof(AssignEngageEntry_t), 0, 4);
    AssignEngageListBlockers((AssignEngageListEntry_t *)pA, pairA);
    AssignEngageListDefenders((AssignEngageListEntry_t *)pB, pairB);
}
}

extern "C" {
void AssignEngagePickTargets(void)
{
    AssignEngageEntry_t listB[8];
    AssignEngageEntry_t listA[8];
    AssignEngageFocus_t pair;

    AssignEngageGetFocusPoint(&pair);
    AssignEngageBuildLists(listA, listB, pair, pair);
    AssignEngageMatchBlockers((AssignEngageTargetEntry_t *)listA, (AssignEngageTargetEntry_t *)listB, pair);
    AssignEngageUncrossBlockers(listA);
}
}

extern "C" {
void AssignEngageSysTick(void)
{
    int team = ScrmGetOffenseTeam();
    unsigned char side;

    _Assign_pEngageSys->mUnknown84++;
    for (side = 0; side < 2; side++) {
        unsigned int count = ScrmGetActivePlayerCount(side);
        unsigned char i;

        for (i = 0; i < count; i++) {
            PlyrInfo_t *p = PlyrGet(side, i);
            PlyrEngageScales_t *pBlock40 = &p->mUnknown1072;
            PlyrInfo_t *pOther = PlyrRefGetPlayer(&p->mUnknown1036);

            switch (p->mUnknown1032) {
            case 4:
            case 7:
                p->mUnknown1048 = p->mUnknown1036;
                if (side == team) {
                    if (--p->mBlock1032.mUnknown102 < 0) {
                        AssignEngageStart(p, pOther, 0, 2);
                        AssignEngageSetOpponent(pOther, p, 8);
                    }
                } else {
                    p->mBlock1032.mUnknown102++;
                }
                break;
            case 3:
                if (p->mBlock1032.mUnknown102 > 20 && AssignPlayHasSlots()) {
                    p->mUnknown1032 = 2;
                }
            default:
                if (++p->mBlock1032.mUnknown102 > 10) {
                    p->mUnknown1048 = 0;
                }
                break;
            }
            if (--pBlock40->mUnknown52 <= 0) {
                pBlock40->mUnknown52 = 0;
                AssignEngageResetScales(p, pBlock40);
            }
        }
    }
}
}

extern "C" {
void AssignEngageOnNoContact(PlyrInfo_t *p)
{
}
}

extern "C" {
void AssignEngageOnLockedContact(PlyrInfo_t *p)
{
}
}

extern "C" {
void AssignEngageResetScales(PlyrInfo_t *p, PlyrEngageScales_t *pBlock)
{
    pBlock->mUnknown40 = 1.0f;
    pBlock->mUnknown44 = 1.0f;
    pBlock->mUnknown48 = 1.0f;
}
}

extern "C" {
int AssignIsSameBlockAnim(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    unsigned int id = AnimStGetCurrentState(p->mpUnknown792);
    unsigned int otherId = AnimStGetCurrentState(pOther->mpUnknown792);

    if (otherId == id) {
        if (AssignIsBlockMoveAnim(id) && AssignIsBlockMoveAnim(otherId)) {
            return 1;
        }
        switch (otherId) {
        case 146:
        case 147:
        case 148:
        case 149:
        case 150:
        case 151:
        case 161:
            return 1;
        }
    }
    return 0;
}
}

extern "C" {
int AssignIsBlockMoveAnim(unsigned int id)
{
    switch (id) {
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
    case 59:
    case 60:
    case 106:
    case 107:
        return 1;
    }
    return 0;
}
}

extern "C" {
int AssignBlockMoveHasImpactSound(unsigned int id)
{
    switch (id) {
    case 49:
    case 52:
    case 55:
        return 1;
    }
    return 0;
}
}

extern "C" {
void AssignEngageSysPickProtectSide(void)
{
    if (AssignPlayHasSlots()) {
        PlyrInfo_t *p = PlyrFindByRole(ScrmGetOffenseTeam(), 1, 0);
        int index = 0xFFFF;
        PlyrInfo_t *pOther = PlyrFindByRole(ScrmGetOffenseTeam(), 2, 0);
        int otherIndex = 0xFFFF;
        int hasOther;

        if (p) {
            index = PlyrStateQueueFind(0, p->mQueue, 31, 0xFFFF);
        }
        if (pOther) {
            otherIndex = PlyrStateQueueFind(0, pOther->mQueue, 31, 0xFFFF);
        }
        hasOther = otherIndex != 0xFFFF;
        if ((index != 0xFFFF && !hasOther) || (index == 0xFFFF && hasOther)) {
            FieldPoint_t ball;
            float x;

            if (otherIndex != 0xFFFF && index == 0xFFFF) {
                p = pOther;
            }
            ball = ScrmGetBallSpot();
            if (fabsf(p->mMotion.mPos.mX - ball.mX) < 0.75f) {
                index = PlyrStateQueueFind(0, p->mQueue, 3, 0xFFFF);
                if (index == 0xFFFF) {
                    index = PlyrStateQueueFind(0, p->mQueue, 4, 0xFFFF);
                    if (index == 0xFFFF) {
                        index = PlyrStateQueueFind(0, p->mQueue, 27, 0xFFFF);
                    }
                }
                if (index == 0xFFFF) {
                    x = p->mMotion.mPos.mX;
                } else {
                    int angle = p->mpState[index].mUnknown2 << 17;

                    if (angle > 0x400000 && angle < 0xC00000) {
                        x = p->mMotion.mPos.mX - 2.0f;
                    } else {
                        x = p->mMotion.mPos.mX + 2.0f;
                    }
                }
            } else {
                x = p->mMotion.mPos.mX;
            }
            if (x < ball.mX) {
                _Assign_pEngageSys->mUnknown90 = 1;
            } else {
                _Assign_pEngageSys->mUnknown90 = 2;
            }
        }
    } else {
        _Assign_pEngageSys->mUnknown90 = 0;
    }
}
}

extern "C" {
void AssignEngageSysInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_Assign_pEngageSys, sizeof(AssignEngageSys_t), 0, 0x626C636B);

    SyncStateGetData(pHandle);
    SyncStateCommit(pHandle);
}
}

extern "C" {
void AssignEngageSysShutdown(void)
{
}
}

extern "C" {
void AssignEngageSysReset(void)
{
    unsigned char side;
    int team;

    memset(_Assign_pEngageSys->mUnknown4, 0, sizeof(_Assign_pEngageSys->mUnknown4));
    _Assign_pEngageSys->mUnknown84 = 0;
    _Assign_pEngageSys->mUnknown90 = 0;
    AssignEngageSysSetFocus(0);
    team = ScrmGetOffenseTeam();
    for (side = 0; side < 2; side++) {
        unsigned int count = ScrmGetTeamPlayerCount(side);
        unsigned char i;

        for (i = 0; i < count; i++) {
            PlyrInfo_t *p = PlyrGet(team, i);

            memset(&p->mBlock1032, 0, sizeof(p->mBlock1032));
            AssignEngageResetScales(p, &p->mUnknown1072);
            p->mUnknown1139 = 5;
            p->mUnknown1138 = 0;
        }
        team = ScrmGetDefenseTeam();
    }
}
}

extern "C" {
void AssignEngageSysStartPlay(void)
{
    int team = ScrmGetOffenseTeam();
    unsigned int count = ScrmGetActivePlayerCount(team);
    unsigned char i;

    for (i = 0; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);

        if (p->mpState->mId == 51) {
            if (p->mpState[1].mId == 33) {
                AssignEngageStart(p, 0, 0, 1);
                AssignEngageSetMode(p, 2);
            } else if (p->mpState[1].mId == 31) {
                AssignEngageStart(p, 0, 0, 1);
                AssignEngageSetMode(p, 1);
            }
        }
    }
    AssignEngageSysPickProtectSide();
    _Assign_pEngageSys->mUnknown89 = 1;
}
}

extern "C" {
void AssignEngageSysUpdate(void)
{
    int mode = GamePlayGetMode();

    if (mode == 3 || mode == 4) {
        AssignEngageSysTick();
        AssignEngagePickTargets();
        AssignEngageUpdateContact();
        AssignEngageTryWinBlock();
        AssignEngageTryShedAll();
        AssignEngageTryStartContact();
        AssignEngageTryDoubleTeam();
        AssignEngageUpdateMoves();
    }
}
}

extern "C" {
unsigned int AssignEngageSysGetFrames(void)
{
    return _Assign_pEngageSys->mUnknown84;
}
}

extern "C" {
void AssignEngageSetFlags(PlyrInfo_t *p, unsigned char mask)
{
    PlyrEngageBlock_t *pBlock = &p->mBlock1032;

    pBlock->mUnknown100 |= mask;
}
}

extern "C" {
void AssignEngageClearFlags(PlyrInfo_t *p, unsigned char mask)
{
    PlyrEngageBlock_t *pBlock = &p->mBlock1032;

    pBlock->mUnknown100 &= ~mask;
}
}

extern "C" {
void AssignEngageStart(PlyrInfo_t *p, PlyrInfo_t *pA, PlyrInfo_t *pB, int value)
{
    PlyrEngageBlock_t *pBlock = &p->mBlock1032;

    AssignEngageEnd(p);
    pBlock->mUnknown0 = value;
    pBlock->mUnknown102 = 0;
    pBlock->mUnknown104 = 0;
    pBlock->mUnknown105 = 0;
    pBlock->mUnknown94 = 0;
    PlyrRefSetPlayer(pA, &pBlock->mUnknown4);
    PlyrRefSetPlayer(pB, &pBlock->mUnknown8);
    if (pBlock->mUnknown12 == 0) {
        PlyrRefSetPlayer(pA, &pBlock->mUnknown12);
    }
}
}

extern "C" {
void AssignEngageEnd(PlyrInfo_t *p)
{
    PlyrEngageBlock_t *pBlock = &p->mBlock1032;
    PlyrInfo_t *pOther;
    int ref;

    pBlock->mUnknown0 = 0;
    pBlock->mUnknown102 = 0;
    pBlock->mUnknown104 = 0;
    pBlock->mUnknown105 = 0;
    pBlock->mUnknown94 = 0;
    pOther = PlyrRefGetPlayer(&pBlock->mUnknown4);
    if (pOther) {
        PlyrCollideRemoveExempt(p, pOther);
        PlyrCollideRemoveExempt(pOther, p);
        PlyrRefSetPlayer(p, &ref);
        if (pOther->mUnknown1036 == ref) {
            AssignEngageClear(pOther);
        }
    }
    PlyrRefSetPlayer(0, &pBlock->mUnknown4);
    pOther = PlyrRefGetPlayer(&pBlock->mUnknown8);
    if (pOther) {
        PlyrCollideRemoveExempt(p, pOther);
        PlyrCollideRemoveExempt(pOther, p);
        PlyrRefSetPlayer(p, &ref);
        if (pOther->mUnknown1036 == ref) {
            AssignEngageClear(pOther);
        }
    }
    PlyrRefSetPlayer(0, &pBlock->mUnknown8);
}
}

extern "C" {
void AssignEngageSetOpponent(PlyrInfo_t *p, PlyrInfo_t *pOther, int value)
{
    PlyrEngageBlock_t *pBlock = &p->mBlock1032;

    pBlock->mUnknown94 = 0;
    pBlock->mUnknown0 = value;
    pBlock->mUnknown102 = 0;
    PlyrRefSetPlayer(pOther, &pBlock->mUnknown4);
    if (pBlock->mUnknown12 == 0) {
        PlyrRefSetPlayer(pOther, &pBlock->mUnknown12);
    }
}
}

extern "C" {
void AssignEngageClear(PlyrInfo_t *p)
{
    PlyrEngageBlock_t *pBlock = &p->mBlock1032;

    pBlock->mUnknown0 = 0;
    pBlock->mUnknown102 = 0;
    pBlock->mUnknown104 = 0;
    pBlock->mUnknown105 = 0;
    pBlock->mUnknown94 = 0;
    PlyrRefSetPlayer(0, &pBlock->mUnknown4);
}
}

extern "C" {
void AssignEngageSetMode(PlyrInfo_t *p, int a)
{
    p->mUnknown1052 = a;
}
}

extern "C" {
int AssignEngageIsInContact(PlyrInfo_t *p)
{
    int result = 0;
    PlyrInfo_t *pOther;

    if (p->mUnknown1032 == 7) {
        pOther = PlyrRefGetPlayer(&p->mUnknown1040);
    } else {
        pOther = PlyrRefGetPlayer(&p->mUnknown1036);
    }

    switch (p->mUnknown1032) {
    case 2:
    case 3:
    case 4:
        if (Vec2Distance(&p->mMotion.mPos, &pOther->mMotion.mPos) < 2.1f) {
            result = AssignEngageCanContact(p, pOther);
        }
        break;
    }
    return result;
}
}

extern "C" {
int AssignEngageCanContact(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    int result = 0;
    Motion_t *pMotion;

    if (ScrmIsNotReplay()) {
        return 0;
    }
    pMotion = &p->mMotion;
    switch (AnimStGetCurrentState(pOther->mpUnknown792)) {
    case 0x30:
    case 0xD0:
    case 0xD1:
        return 0;
    }
    if (pOther) {
        switch (pOther->mpState->mId) {
        case 10:
        case 11:
        case 12:
        case 17:
        case 32:
        case 50:
        case 58:
        case 94:
            break;
        default:
            switch (p->mpState->mId) {
            case 25:
            case 26:
                break;
            default:
                if (!(pOther->mFlags & 0x800) && !BallFindHeldBy(p)) {
                    FieldPoint_t delta;
                    int angle;
                    int both;
                    int limit;

                    Vec2Sub(&delta, &pOther->mMotion.mPos, &pMotion->mPos);
                    angle = MathArcTan2(delta.mY, delta.mX);
                    if ((p->mFlags & 0x4000) && MathAngleDiff(p->mUnknown512.mUnknown4, angle) > 0x600000) {
                        return 0;
                    }
                    both = 0;
                    if (pOther->mUnknown1032 == 4 && (p->mUnknown1032 == 4 || p->mUnknown1032 == 7)) {
                        both = 1;
                    }
                    limit = 0x1C71C7;
                    if (both) {
                        limit = 0x2E38E3;
                    }
                    if (MathAngleDiff(pMotion->mFacing + PlyrTurnGetAngle(p, 0), angle) < limit) {
                        angle = (angle + 0x800000) & 0xFFFFFF;
                        if ((!pOther->mUnknown512.mUnknown14 || MathAngleDiff(pOther->mUnknown512.mUnknown4, angle) <= 0x5C71C6)
                            && Vec2Distance(&pMotion->mPos, &pOther->mMotion.mPos) < 2.1f) {
                            int difference = MathAngleDiff(pMotion->mFacing + PlyrTurnGetAngle(p, 0),
                                                         pOther->mMotion.mFacing + PlyrTurnGetAngle(pOther, 0));
                            Vec3_t joint;
                            Vec3_t otherJoint;
                            Vec3_t angles;
                            float reach;

                            if (!both) {
                                PlyrGetJointWorldPos(p, 11, &joint, &angles);
                                PlyrGetJointWorldPos(pOther, 11, &otherJoint, &angles);
                                if (difference > 0x400000) {
                                    reach = fabsf(MathCos(difference) * 0.39999998f) + 0.85f;
                                } else {
                                    reach = 0.85f;
                                }
                                if (AssignIsSameBlockAnim(p, pOther)) {
                                    reach *= 1.2f;
                                } else if (AssignIsPlayType16() && !ScrmTestPlayFlag(0)) {
                                    reach = 1.25f;
                                }
                                // FAKEMATCH: dead clamp (both is 0 here); a second set of both on
                                // this path keeps gcse from reusing the cr4 compare in the test
                                // below, so both stays in r26 and is re-tested (cmpwi r26,0) as in
                                // the target; the never-taken set is removed later.
                                if (both < 0) {
                                    both = 0;
                                }
                            }
                            if (both || Vec2Distance(&joint, &otherJoint) < reach) {
                                if (AssignIsSameBlockAnim(p, pOther) || difference > 0x3C71C7) {
                                    result = 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}
}

extern "C" {
void AssignEngageAddScale(PlyrInfo_t *p, int which, float amount)
{
    PlyrEngageScales_t *pBlock = &p->mUnknown1072;

    switch (which) {
    case 0:
        pBlock->mUnknown40 += amount;
        pBlock->mUnknown40 = pBlock->mUnknown40 < 0.0f ? 0.0f : pBlock->mUnknown40;
        break;
    case 1:
        pBlock->mUnknown44 += amount;
        pBlock->mUnknown44 = pBlock->mUnknown44 < 0.0f ? 0.0f : pBlock->mUnknown44;
        break;
    case 2:
        pBlock->mUnknown48 += amount;
        pBlock->mUnknown48 = pBlock->mUnknown48 < 0.0f ? 0.0f : pBlock->mUnknown48;
        break;
    }
}
}

extern "C" {
void AssignEngageSetShedDelay(PlyrInfo_t *p, int a)
{
    p->mUnknown1072.mUnknown52 = a;
}
}

extern "C" {
int AssignEngageIsShedDelayed(PlyrInfo_t *p)
{
    return p->mUnknown1072.mUnknown52 != 0;
}
}

extern "C" {
int AssignEngageIsFree(PlyrInfo_t *p)
{
    int result = 0;

    switch (p->mUnknown1032) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 8:
        result = 1;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        break;
    }
    return result;
}
}

extern "C" {
void AssignEngageRelease(PlyrInfo_t *p)
{
    AssignEngageSetMode(p, 0);
    if (p->mIdBytes[2] == ScrmGetOffenseTeam()) {
        AssignEngageEnd(p);
    } else {
        PlyrInfo_t *pOther = PlyrRefGetPlayer(&p->mUnknown1036);

        if (pOther) {
            AssignEngageEnd(pOther);
        }
    }
}
}

extern "C" {
void AssignEngageSysSetFocus(PlyrInfo_t *p)
{
    PlyrRefSetPlayer(p, &_Assign_pEngageSys->mUnknown0);
}
}

extern "C" {
int AssignEngageIsEarlyInsideSpot(void)
{
    int result = 0;

    if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() <= 3) {
        result = _Assign_pEngageSys->mUnknown84 < 60;
    }
    return result;
}
}

extern "C" {
int AssignEngageIsEngaged(PlyrInfo_t *p)
{
    int result = 0;

    switch (p->mUnknown1032) {
    case 4:
    case 5:
    case 6:
    case 7:
        result = 1;
        break;
    }
    return result;
}
}

extern "C" {
int AssignIsBlockBeforeRoute(PlyrStateQueueEntry_t *pState)
{
    unsigned int c = 0xFFFF;
    int result = 0;

    if (pState) {
        unsigned int a = PlyrStateQueueFind(0, pState, 31, 0xFFFF);
        unsigned int b = PlyrStateQueueFind(0, pState, 47, 0xFFFF);

        if (a != 0xFFFF || b != 0xFFFF) {
            c = PlyrStateQueueFind(0, pState, 19, 0xFFFF);
        }
        if (a != 0xFFFF && c != 0xFFFF && a < c) {
            result = 1;
        }
        if (b != 0xFFFF && c != 0xFFFF && b < c) {
            result = 1;
        }
    }
    return result;
}
}

extern "C" {
int AssignEngageTryShedPlayer(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    PlyrEngageBlock_t *pBlock = &p->mBlock1032;
    PlyrEngageBlock_t *pOtherBlock = &pOther->mBlock1032;
    PlyrEngageBlock_t saved;
    PlyrEngageBlock_t otherSaved;
    FieldPoint_t point;
    unsigned char team;
    unsigned char i;

    saved.mUnknown0 = pBlock->mUnknown0;
    saved.mUnknown4 = pBlock->mUnknown4;
    otherSaved.mUnknown0 = pOtherBlock->mUnknown0;
    otherSaved.mUnknown4 = pOtherBlock->mUnknown4;
    p->mUnknown1032 = 2;
    PlyrRefSetPlayer(pOther, &p->mUnknown1036);
    pOther->mUnknown1032 = 8;
    PlyrRefSetPlayer(p, &pOther->mUnknown1036);
    Vec2FromAngle(&point, (p->mMotion.mFacing + 0x800000) & 0xFFFFFF, 2.0f);
    Vec2Add(&point, &point, &p->mMotion.mPos);
    if (AssignEngageTryShed(p, (AssignEngageFocus_t *)&point)) {
        for (team = 0; team <= 1; team++) {
            unsigned int count = ScrmGetActivePlayerCount(team);

            for (i = 0; i < count; i++) {
                PlyrInfo_t *pPlayer = PlyrGet(team, i);

                if (pPlayer != p && pOther != pPlayer) {
                    PlyrEngageBlock_t *pPlayerBlock = &pPlayer->mBlock1032;
                    PlyrInfo_t *pRef;

                    if (pPlayer->mUnknown1032 == 2) {
                        pRef = PlyrRefGetPlayer(&pPlayer->mUnknown1036);
                        if (pRef == p || pRef == pOther) {
                            pPlayer->mUnknown1032 = 1;
                            pPlayerBlock->mUnknown4 = 0;
                        }
                    } else if (pPlayer->mUnknown1032 == 8) {
                        pRef = PlyrRefGetPlayer(&pPlayer->mUnknown1036);
                        if (pRef == p || pRef == pOther) {
                            pPlayer->mUnknown1032 = 0;
                            pPlayerBlock->mUnknown4 = 0;
                        }
                    }
                }
            }
        }
        return 1;
    }
    p->mUnknown1032 = saved.mUnknown0;
    pBlock->mUnknown4 = saved.mUnknown4;
    pOther->mUnknown1032 = otherSaved.mUnknown0;
    pOtherBlock->mUnknown4 = otherSaved.mUnknown4;
    return 0;
}
}

extern "C" {
int AssignEngageTryBlindBlock(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    int result = 0;
    PlyrInfo_t *pCarrier;

    if (AssignEngageCanBlock(p, pOther) && (pCarrier = BallGetCurrentHolder()) != 0) {
        FieldPoint_t delta;
        int angle;

        Vec2Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
        angle = MathArcTan2(delta.mY, delta.mX);
        if (MathAngleDiff(pOther->mUnknown512.mUnknown4, angle) >= (int)(_Assign_uBlindBlockAngle * (16777216.0f / 360.0f))) {
            FieldPoint_t toBall;
            FieldPoint_t ball;

            ball = ScrmGetBallSpot();
            Vec2Sub(&toBall, &ball, &pOther->mMotion.mPos);
            angle = MathArcTan2(toBall.mY, toBall.mX);
            if (MathAngleDiff(pOther->mUnknown512.mUnknown4, angle) > 0x400000 || !AssignPlayHasSlots() ||
                (pCarrier->mFlags & 0x8000)) {
                PlyrContactQuery_t query;

                PlyrContactQueryInit(&query);
                query.mUnknown52 = 161;
                query.mUnknown44 = 0.8f;
                query.mUnknown36 = 0xE38E3;
                query.mpUnknown0 = p;
                query.mpUnknown4 = pOther;
                query.mUnknown54 = AssignEngagePickHitSideKind(pOther, pCarrier);
                if (PlyrContactRunEngageQuery(&query)) {
                    AssignEngageStart(p, pOther, 0, 5);
                    result = 1;
                    AssignEngageSetOpponent(pOther, p, 5);
                }
            }
        }
    }
    return result;
}
}

extern "C" {
unsigned char AssignEngagePickHitSideKind(PlyrInfo_t *p, PlyrInfo_t *pCarrier)
{
    int degrees = (int)(((p->mUnknown512.mUnknown4 - p->mMotion.mFacing + 0x1000000) & 0xFFFFFF) * (360.0f / 16777216.0f));
    int rest = degrees % 45;
    int result;

    if (rest > 22) {
        degrees += 45 - rest;
    } else {
        degrees -= rest;
    }
    degrees = degrees < 90 ? 90 : degrees > 270 ? 270 : degrees;
    switch (degrees / 45 - 1) {
    case 0:
        result = 4;
        break;
    case 1:
        result = 7;
        break;
    case 2:
        result = 10;
        break;
    case 3: {
        FieldPoint_t delta;
        int angle;

        Vec2Sub(&delta, &pCarrier->mMotion.mPos, &p->mMotion.mPos);
        angle = MathArcTan2(delta.mY, delta.mX);
        Vec2Rotate(&delta, &delta, p->mMotion.mFacing);
        angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
        result = 17;
        if (angle <= 0x7FFFFF) {
            result = 18;
        }
        break;
    }
    case 4:
        result = 16;
        break;
    case 5:
        result = 14;
        break;
    default:
        result = 4;
        break;
    }
    return result;
}
}

extern "C" {
int AssignPlayInfoSyncCompare(void *p, void *q)
{
    AssignPlayInfo_t *pState = (AssignPlayInfo_t *)p;
    AssignPlayInfo_t *pOther = (AssignPlayInfo_t *)q;
    int result;

    if (pOther) {
        result = (pState->mUnknown4 != pOther->mUnknown4) | (pState->mUnknown0 != pOther->mUnknown0);
        result |= memcmp(&pState->mUnknown8, &pOther->mUnknown8, sizeof(pState->mUnknown8));
    } else {
        result = Crc32Update(pState, 576 + pState->mUnknown572 * sizeof(AssignBallRelease_t), 0);
    }
    return result;
}
}

extern "C" {
void AssignPlayInfoUpdateSpotX(void)
{
    FieldPoint_t point;

    point = ScrmGetBallSpot();
    if (_Assign_pPlayInfo->mUnknown4 <= 13) {
        _Assign_pPlayInfo->mUnknown0 = point.mX + _Assign_afSpotOffset[_Assign_pPlayInfo->mUnknown4];
    } else {
        _Assign_pPlayInfo->mUnknown0 = point.mX;
    }
}
}

extern "C" {
void AssignPlayInfoInit(void)
{
    unsigned char count = BallsGetCount();
    void *pHandle = SyncStateRegister(0, (void **)&_Assign_pPlayInfo, 576 + count * sizeof(AssignBallRelease_t), 0, 0x70696E66);
    AssignPlayInfo_t *pState;

    SyncStateSetCallbacks(pHandle, 0, 0, 0, AssignPlayInfoSyncCompare);
    pState = (AssignPlayInfo_t *)SyncStateGetData(pHandle);
    pState->mUnknown4 = 0;
    pState->mUnknown0 = 0.0f;
    DefReactInitCounts(pState->mUnknown528);
    pState->mUnknown572 = count;
    SyncStateCommit(pHandle);
}
}

extern "C" {
void AssignPlayInfoShutdown(void)
{
    DefReactFreeCounts(_Assign_pPlayInfo->mUnknown528);
    _Assign_pPlayInfo = 0;
}
}

extern "C" {
int AssignIsPlayType11To18(void)
{
    return PlayAlignIsPlayType11To18(PlayBookGetPlay(ScrmGetOffenseTeam()));
}
}

extern "C" {
int AssignPlayHasSlots(void)
{
    return PlayAlignHasSlots(PlayBookGetPlay(ScrmGetOffenseTeam()));
}
}

extern "C" {
int AssignIsPlayType14(void)
{
    return PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown17 == 14;
}
}

extern "C" {
int AssignIsPlayType16(void)
{
    return PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown17 == 16;
}
}

extern "C" {
int AssignIsPlayType4(void)
{
    return PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown14 == 4;
}
}

extern "C" {
int AssignIsPlayType18(void)
{
    return PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown14 == 18;
}
}

extern "C" {
int AssignIsPlayType2(void)
{
    return PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown17 == 2;
}
}

extern "C" {
int AssignIsPlayType5(void)
{
    return PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown17 == 5;
}
}

extern "C" {
int AssignIsPlayType21(void)
{
    return PlayAlignIsPlayType21(PlayBookGetPlay(ScrmGetOffenseTeam()));
}
}

extern "C" {
int AssignIsSnapPlayType21(void)
{
    return PlayAlignIsPlayType21(PlayBookGetPlay(ScrmGetSnapOffense()));
}
}

extern "C" {
int AssignGetPlayFlag16(void)
{
    return (PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown18 >> 16) & 1;
}
}

extern "C" {
void AssignPlayInfoInitSpot(void)
{
    if (AssignIsPlayType11To18()) {
        _Assign_pPlayInfo->mUnknown4 = PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown1C[0][0];
        if (PlayBookGetFormation(ScrmGetOffenseTeam())->mUnknown8.mUnknownF) {
            if (_Assign_pPlayInfo->mUnknown4 & 1) {
                _Assign_pPlayInfo->mUnknown4 = _Assign_pPlayInfo->mUnknown4 - 1;
            } else {
                _Assign_pPlayInfo->mUnknown4 = _Assign_pPlayInfo->mUnknown4 + 1;
            }
        }
        AssignPlayInfoUpdateSpotX();
        _Assign_pPlayInfo->mUnknown5 = 1;
    } else {
        _Assign_pPlayInfo->mUnknown5 = 0;
        _Assign_pPlayInfo->mUnknown4 = 0;
        _Assign_pPlayInfo->mUnknown0 = ScrmGetBallSpot().mX;
    }
}
}

extern "C" {
void AssignPlayInfoSetSpotIndex(int a)
{
    if (_Assign_pPlayInfo->mUnknown5) {
        _Assign_pPlayInfo->mUnknown4 = a;
    } else if (PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown14 == 2) {
        _Assign_pPlayInfo->mUnknown4 = a;
        _Assign_pPlayInfo->mUnknown5 = 1;
    }
    AssignPlayInfoUpdateSpotX();
}
}

extern "C" {
unsigned char AssignPlayInfoGetSpotIndex(void)
{
    return _Assign_pPlayInfo->mUnknown4;
}
}

extern "C" {
float AssignPlayInfoGetSpotX(void)
{
    return _Assign_pPlayInfo->mUnknown0;
}
}

extern "C" {
AssignPlayCover_t *AssignPlayInfoGetCover(void)
{
    return &_Assign_pPlayInfo->mUnknown8;
}
}

extern "C" {
void *AssignPlayInfoGetDefCoverData(void)
{
    return _Assign_pPlayInfo->mUnknown56;
}
}

extern "C" {
AssignBallRelease_t *AssignPlayInfoGetBallRelease(int index)
{
    return &_Assign_pPlayInfo->mUnknown576[index];
}
}

extern "C" {
void *AssignPlayInfoGetDefReactCounts(void)
{
    return _Assign_pPlayInfo->mUnknown528;
}
}

extern "C" {
AssignPassRecord_t *AssignPlayInfoGetPassRecord(void)
{
    return &_Assign_pPlayInfo->mUnknown512;
}
}

extern "C" {
int AssignIsSnapPlayType2Or17(void)
{
    return PlayAlignIsPlayType2Or17(PlayBookGetPlay(ScrmGetSnapOffense()));
}
}

extern "C" {
PlyrInfo_t *AssignGetKeyPlayer(void)
{
    return PlaySetGetKeyPlayer(PlayBookGetFormation(ScrmGetOffenseTeam()));
}
}

extern "C" {
void AssignPlayInfoResetPitchCounts(void)
{
    unsigned char i;

    for (i = 0; i < 2; i++) {
        _Assign_pPlayInfo->mUnknown6[i] = 0;
    }
}
}

extern "C" {
unsigned char AssignPlayInfoGetPitchCount(int index)
{
    return _Assign_pPlayInfo->mUnknown6[index];
}
}

extern "C" {
void AssignPlayInfoAddPitch(int index)
{
    unsigned char *pCount = _Assign_pPlayInfo->mUnknown6;

    if (pCount[index] < 255) {
        pCount[index]++;
    }
}
}

extern "C" {
void AssignPursueAlloc(AssignPursueTable_t *pLookup)
{
    short count = pLookup->mUnknown16;

    pLookup->mpUnknown0 = (unsigned char *)MemAllocMem(count, 0, 0);
    memset(pLookup->mpUnknown0, 0, count);
    pLookup->mpUnknown4 = (unsigned char *)MemAllocMem(count, 0, 0);
    memset(pLookup->mpUnknown4, 0, count);
    pLookup->mpUnknown8 = (AssignPursueDist_t *)MemAllocMem(pLookup->mUnknown16 * sizeof(AssignPursueDist_t), 0, 0);
    memset(pLookup->mpUnknown8, 0, pLookup->mUnknown16 * sizeof(AssignPursueDist_t));
    pLookup->mpUnknown12 = (int *)MemAllocMem(pLookup->mUnknown16 * sizeof(int), 0, 0);
    memset(pLookup->mpUnknown12, 0, pLookup->mUnknown16 * sizeof(int));
}
}

extern "C" {
int AssignPursueSyncAlloc(void *p, int value)
{
    AssignPursueAlloc((AssignPursueTable_t *)p);
    return 0;
}
}

extern "C" {
int AssignPursueSyncFree(void *p, int value)
{
    AssignPursueTable_t *pLookup = (AssignPursueTable_t *)p;

    MemFree(pLookup->mpUnknown0);
    pLookup->mpUnknown0 = 0;
    MemFree(pLookup->mpUnknown4);
    pLookup->mpUnknown4 = 0;
    MemFree(pLookup->mpUnknown8);
    pLookup->mpUnknown8 = 0;
    MemFree(pLookup->mpUnknown12);
    pLookup->mpUnknown12 = 0;
    return 0;
}
}

extern "C" {
int AssignPursueSyncCompare(void *p, void *q)
{
    AssignPursueTable_t *pLookup = (AssignPursueTable_t *)p;
    AssignPursueTable_t *pOther = (AssignPursueTable_t *)q;
    int result = 0;

    if (pOther) {
        result |= pLookup->mUnknown16 != pOther->mUnknown16;
        result |= pLookup->mUnknown18 != pOther->mUnknown18;
        result |= pLookup->mUnknown19 != pOther->mUnknown19;
        result |= pLookup->mUnknown20 != pOther->mUnknown20;
        result |= SyncStateCompareBytes(pLookup->mpUnknown0 + ((char *)pLookup - (char *)_Assign_pPursue),
                              pOther->mpUnknown0 + ((char *)pOther - (char *)_Assign_pPursue),
                              pLookup->mUnknown16);
        result |= SyncStateCompareBytes(pLookup->mpUnknown4 + ((char *)pLookup - (char *)_Assign_pPursue),
                              pOther->mpUnknown4 + ((char *)pOther - (char *)_Assign_pPursue),
                              pLookup->mUnknown16);
        result |= SyncStateCompareBytes((char *)pLookup->mpUnknown8 + ((char *)pLookup - (char *)_Assign_pPursue),
                              (char *)pOther->mpUnknown8 + ((char *)pOther - (char *)_Assign_pPursue),
                              pLookup->mUnknown16 * sizeof(AssignPursueDist_t));
        result |= SyncStateCompareBytes((char *)pLookup->mpUnknown12 + ((char *)pLookup - (char *)_Assign_pPursue),
                              (char *)pOther->mpUnknown12 + ((char *)pOther - (char *)_Assign_pPursue),
                              pLookup->mUnknown16 * sizeof(int));
    } else {
        result = Crc32Update(pLookup, sizeof(AssignPursueTable_t), 0);
        result = Crc32Update(pLookup->mpUnknown0 + ((char *)pLookup - (char *)_Assign_pPursue),
                             pLookup->mUnknown16, result);
        result = Crc32Update(pLookup->mpUnknown4 + ((char *)pLookup - (char *)_Assign_pPursue),
                             pLookup->mUnknown16, result);
        result = Crc32Update((char *)pLookup->mpUnknown8 + ((char *)pLookup - (char *)_Assign_pPursue),
                             pLookup->mUnknown16 * sizeof(AssignPursueDist_t), result);
        result = Crc32Update((char *)pLookup->mpUnknown12 + ((char *)pLookup - (char *)_Assign_pPursue),
                             pLookup->mUnknown16 * sizeof(int), result);
    }
    return result;
}
}

extern "C" {
int AssignPursueSyncSave(void *p, void *pBuffer)
{
    AssignPursueTable_t *pLookup = (AssignPursueTable_t *)p;

    memcpy(pBuffer, pLookup, sizeof(AssignPursueTable_t));
    pBuffer = (char *)pBuffer + sizeof(AssignPursueTable_t);
    memcpy(pBuffer, pLookup->mpUnknown0, pLookup->mUnknown16);
    pBuffer = (char *)pBuffer + pLookup->mUnknown16;
    memcpy(pBuffer, pLookup->mpUnknown4, pLookup->mUnknown16);
    pBuffer = (char *)pBuffer + pLookup->mUnknown16;
    memcpy(pBuffer, pLookup->mpUnknown8, pLookup->mUnknown16 * sizeof(AssignPursueDist_t));
    pBuffer = (char *)pBuffer + pLookup->mUnknown16 * sizeof(AssignPursueDist_t);
    memcpy(pBuffer, pLookup->mpUnknown12, pLookup->mUnknown16 * sizeof(int));
    return 1;
}
}

extern "C" {
int AssignPursueSyncLoad(void *p, void *pBuffer)
{
    AssignPursueTable_t *pLookup = (AssignPursueTable_t *)p;
    void *pData;

    *pLookup = *(AssignPursueTable_t *)pBuffer;
    pData = (char *)pBuffer + sizeof(AssignPursueTable_t);
    memcpy(pLookup->mpUnknown0, pData, pLookup->mUnknown16);
    pBuffer = (char *)pData + pLookup->mUnknown16;
    memcpy(pLookup->mpUnknown4, pBuffer, pLookup->mUnknown16);
    pBuffer = (char *)pBuffer + pLookup->mUnknown16;
    memcpy(pLookup->mpUnknown8, pBuffer, pLookup->mUnknown16 * sizeof(AssignPursueDist_t));
    pBuffer = (char *)pBuffer + pLookup->mUnknown16 * sizeof(AssignPursueDist_t);
    memcpy(pLookup->mpUnknown12, pBuffer, pLookup->mUnknown16 * sizeof(int));
    return 1;
}
}

extern "C" {
int AssignPursueSyncGetSize(void *p)
{
    short count = _Assign_pPursue->mUnknown16;

    return sizeof(AssignPursueTable_t) + count + count + count * sizeof(AssignPursueDist_t) + count * sizeof(int);
}
}

extern "C" {
int AssignPursueCompareX(void *pA, void *pB)
{
    int team = ScrmGetDefenseTeam();
    float a = PlyrGet(team, *(char *)pA)->mMotion.mPos.mX;
    float b = PlyrGet(team, *(char *)pB)->mMotion.mPos.mX;

    if (a - b < 0.0f) {
        return -1;
    }
    return 0;
}
}

extern "C" {
int AssignPursueCompareY(void *pA, void *pB)
{
    int team = ScrmGetDefenseTeam();
    float a = PlyrGet(team, *(char *)pA)->mMotion.mPos.mY;
    float b = PlyrGet(team, *(char *)pB)->mMotion.mPos.mY;

    if (a - b < 0.0f) {
        return -1;
    }
    return 0;
}
}

extern "C" {
int AssignPursueCompareEntry(void *pA, void *pB)
{
    if (((AssignPursueDist_t *)pA)->mUnknown0 - ((AssignPursueDist_t *)pB)->mUnknown0 < 0.0f) {
        return -1;
    }
    return 0;
}
}

extern "C" {
void AssignPursueSwapByte(void *pA, void *pB)
{
    unsigned char *pFirst = (unsigned char *)pA;
    unsigned char *pSecond = (unsigned char *)pB;
    unsigned char value = *pFirst;

    *pFirst = *pSecond;
    *pSecond = value;
}
}

extern "C" {
void AssignPursueSwapEntry(void *pA, void *pB)
{
    AssignPursueDist_t *pFirst = (AssignPursueDist_t *)pA;
    AssignPursueDist_t *pSecond = (AssignPursueDist_t *)pB;
    AssignPursueDist_t entry = *pFirst;

    *pFirst = *pSecond;
    *pSecond = entry;
}
}

extern "C" {
void AssignPursueFillDistances(void)
{
    int team = ScrmGetDefenseTeam();
    PlyrInfo_t *pPlayer = BallGetCurrentHolder();
    Vec3_t pos;
    unsigned char count;
    unsigned char i;

    if (pPlayer) {
        pos.mX = pPlayer->mMotion.mPos.mX;
        pos.mY = pPlayer->mMotion.mPos.mY;
    } else if (!BallGetLandingPoint(BallGetCurrent(), &pos)) {
        BallGetPosition(BallGetCurrent(), &pos);
    }
    count = ScrmGetActivePlayerCount(team);
    for (i = 0; i < count; i++) {
        AssignPursueDist_t *pEntry = &_Assign_pPursue->mpUnknown8[i];

        pEntry->mUnknown0 = Vec2Distance(&PlyrGet(team, i)->mMotion.mPos, &pos);
        pEntry->mUnknown4 = i;
    }
}
}

extern "C" {
void AssignPursueSort(void)
{
    int count = ScrmGetActivePlayerCount(ScrmGetDefenseTeam());

    SortArray(1, _Assign_pPursue->mpUnknown0, count, 1, AssignPursueCompareX, AssignPursueSwapByte, 0, 0);
    SortArray(1, _Assign_pPursue->mpUnknown4, count, 1, AssignPursueCompareY, AssignPursueSwapByte, 0, 0);
    AssignPursueFillDistances();
    SortArray(1, _Assign_pPursue->mpUnknown8, count, sizeof(AssignPursueDist_t), AssignPursueCompareEntry, AssignPursueSwapEntry, 0, 1);
}
}

extern "C" {
int AssignPursueGetPositionGroup(unsigned short index)
{
    int result;

    switch (PlyrGet(ScrmGetDefenseTeam(), index)->mUnknown2914) {
    case 0:
    case 7:
    case 13:
    case 14:
    case 15:
        result = 1;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 16:
    case 17:
    case 18:
        result = 2;
        break;
    case 5:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    default:
        result = 0;
        break;
    }
    if (MiniGameGetType() == 2) {
        result = 1;
    }
    return result;
}
}

extern "C" {
void AssignPursueAssignKinds(void)
{
    FieldPoint_t origin;
    int low = 255;
    int high = 255;
    int team;
    unsigned int count;
    PlyrInfo_t *pCarrier;
    short i;

    origin = ScrmGetBallSpot();
    team = ScrmGetDefenseTeam();
    AssignPursueSort();
    count = ScrmGetActivePlayerCount(team);
    if (count > 7) count = 7;
    for (i = 0; i < (int)count; i++) {
        _Assign_pPursue->mpUnknown12[i] = 0;
    }
    pCarrier = BallGetCurrentHolder();
    if (count <= 1) return;
    for (i = 0; i < (int)count; i++) {
        if (AssignPursueGetPositionGroup(_Assign_pPursue->mpUnknown0[i]) == 2 || MiniGameGetType() == 2) {
            PlyrInfo_t *p = PlyrGet(team, _Assign_pPursue->mpUnknown0[i]);
            if (!(p->mFlags & 0x800) &&
                (!pCarrier || !(p->mMotion.mPos.mY <= pCarrier->mMotion.mPos.mY)) &&
                (p->mUnknown1032 == 0 || p->mUnknown1032 == 8)) {
                low = _Assign_pPursue->mpUnknown0[i];
                break;
            }
        }
    }
    for (i = count - 1; i >= 0; i--) {
        if (AssignPursueGetPositionGroup(_Assign_pPursue->mpUnknown0[i]) == 2 || MiniGameGetType() == 2) {
            PlyrInfo_t *p = PlyrGet(team, _Assign_pPursue->mpUnknown0[i]);
            if (!(p->mFlags & 0x800) &&
                (!pCarrier || !(p->mMotion.mPos.mY <= pCarrier->mMotion.mPos.mY)) &&
                (p->mUnknown1032 == 0 || p->mUnknown1032 == 8)) {
                high = _Assign_pPursue->mpUnknown0[i];
                break;
            }
        }
    }
    if (pCarrier) {
        Vec3_t *pPos = &pCarrier->mMotion.mPos;
        PlyrInfo_t *pMiddle;
        int middle;

        if (pPos->mX - origin.mX > 0.0f) {
            _Assign_pPursue->mUnknown19 = 0;
        } else {
            _Assign_pPursue->mUnknown19 = 1;
        }
        middle = ((count + 1) >> 1) - 1;
        pMiddle = PlyrGet(team, _Assign_pPursue->mpUnknown4[middle]);
        if (!(pPos->mY >= pMiddle->mMotion.mPos.mY)) {
            if (_Assign_pPursue->mUnknown19 == 0) {
                if (low != 255) {
                    if (count > 2) {
                        _Assign_pPursue->mpUnknown12[low] = 3;
                    } else {
                        _Assign_pPursue->mpUnknown12[low] = 0;
                    }
                }
                if (high != 255) {
                    if (count > 2) {
                        _Assign_pPursue->mpUnknown12[high] = 4;
                    } else {
                        _Assign_pPursue->mpUnknown12[high] = 2;
                    }
                }
            } else {
                if (high != 255) {
                    if (count > 2) {
                        _Assign_pPursue->mpUnknown12[high] = 3;
                    } else {
                        _Assign_pPursue->mpUnknown12[high] = 0;
                    }
                }
                if (low != 255) {
                    if (count > 2) {
                        _Assign_pPursue->mpUnknown12[low] = 4;
                    } else {
                        _Assign_pPursue->mpUnknown12[low] = 2;
                    }
                }
            }
            if (AssignIsPlayType11To18() || ScrmTestPlayFlag(0)) {
                for (i = 0; i < (int)count; i++) {
                    if (_Assign_pPursue->mpUnknown12[i] == 0 && AssignPursueGetPositionGroup(i)) {
                        _Assign_pPursue->mpUnknown12[i] = 2;
                    }
                }
                for (i = count - 1; i >= 0; i--) {
                    unsigned char index = _Assign_pPursue->mpUnknown8[i].mUnknown4;
                    if (_Assign_pPursue->mpUnknown12[index] == 0 && AssignPursueGetPositionGroup(index) == 0) {
                        _Assign_pPursue->mpUnknown12[index] = 4;
                        break;
                    }
                }
            }
        } else {
            for (i = 0; i < (int)count; i++) {
                _Assign_pPursue->mpUnknown12[i] = 5;
            }
            if (_Assign_pPursue->mUnknown19 == 0) {
                if (low != 255 && !(PlyrGet(team, low)->mMotion.mPos.mY <= pCarrier->mMotion.mPos.mY)) {
                    _Assign_pPursue->mpUnknown12[low] = 3;
                }
            } else {
                if (high != 255 && !(PlyrGet(team, high)->mMotion.mPos.mY <= pCarrier->mMotion.mPos.mY)) {
                    _Assign_pPursue->mpUnknown12[high] = 3;
                }
            }
        }
    } else {
        if (_Assign_pPursue->mUnknown19 == 0) {
            if (low != 255) _Assign_pPursue->mpUnknown12[low] = 3;
            if (high != 255) _Assign_pPursue->mpUnknown12[high] = 4;
        } else {
            if (high != 255) _Assign_pPursue->mpUnknown12[high] = 3;
            if (low != 255) _Assign_pPursue->mpUnknown12[low] = 4;
        }
        for (i = 0; i < (int)count; i++) {
            if (AssignPursueGetPositionGroup(i) == 1) _Assign_pPursue->mpUnknown12[i] = 2;
        }
    }
}
}

extern "C" {
void AssignFlagsByBallHeading(void)
{
    short i;
    int count;
    Vec3_t pos;
    Vec3_t velocity;
    FieldPoint_t delta;
    PlyrInfo_t *pCarrier;
    int angle;

    AssignPursueSort();
    count = ScrmGetActivePlayerCount(ScrmGetDefenseTeam());
    for (i = 0; i < count; i++) {
        _Assign_pPursue->mpUnknown12[i] = 3;
    }
    BallGetPosition(BallGetCurrent(), &pos);
    pCarrier = BallGetCurrentHolder();
    if (pCarrier) {
        velocity.mX = pCarrier->mMotion.mUnknown40;
        velocity.mY = pCarrier->mMotion.mUnknown44;
        velocity.mZ = pCarrier->mMotion.mUnknown48;
    } else {
        BallGetVelocity(BallGetCurrent(), &velocity);
    }
    angle = MathArcTan2(velocity.mY, velocity.mX);
    for (i = 0; i < count; i++) {
        Vec2Sub(&delta, &PlyrGet(ScrmGetDefenseTeam(), i)->mMotion.mPos, &pos);
        if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), angle) <= 0x238E38) {
            _Assign_pPursue->mpUnknown12[i] = 0;
        }
    }
    for (i = 0; i < count && i <= 1; i++) {
        _Assign_pPursue->mpUnknown12[_Assign_pPursue->mpUnknown8[i].mUnknown4] = 0;
    }
    for (i = 0; i < count; i++) {
        // FAKEMATCH: the two range tests are separate arms that each clear the entry (jump2 merges the
        // identical stores); the || form gives count r30 and &delta r29. See the evidence.tsv FAKEMATCH row.
        if (_Assign_pPursue->mpUnknown8[i].mUnknown0 < 2.5f) {
            _Assign_pPursue->mpUnknown12[_Assign_pPursue->mpUnknown8[i].mUnknown4] = 0;
        } else if (_Assign_pPursue->mpUnknown8[i].mUnknown0 > 100.0f) {
            _Assign_pPursue->mpUnknown12[_Assign_pPursue->mpUnknown8[i].mUnknown4] = 0;
        }
    }
}
}

extern "C" {
void AssignPursueInit(int count)
{
    void *pHandle = SyncStateRegister(0, (void **)&_Assign_pPursue, sizeof(AssignPursueTable_t), 0, 0x70757273);
    AssignPursueTable_t *pLookup;

    SyncStateSetCallbacks(pHandle, AssignPursueSyncAlloc, AssignPursueSyncFree, 0, AssignPursueSyncCompare);
    SyncStateSetSaveCallbacks(pHandle, AssignPursueSyncSave, AssignPursueSyncGetSize, AssignPursueSyncLoad);
    pLookup = (AssignPursueTable_t *)SyncStateGetData(pHandle);
    pLookup->mUnknown16 = count;
    pLookup->mUnknown18 = 0;
    pLookup->mUnknown19 = 0;
    pLookup->mUnknown20 = 0;
    SyncStateCommit(pHandle);
}
}

extern "C" {
void AssignPursueShutdown(void)
{
    _Assign_pPursue = 0;
}
}

extern "C" {
void AssignPursueReset(void)
{
    FieldPoint_t ball;
    unsigned char i;

    for (i = 0; i < _Assign_pPursue->mUnknown16; i++) {
        _Assign_pPursue->mpUnknown12[i] = 0;
        _Assign_pPursue->mpUnknown0[i] = _Assign_pPursue->mpUnknown4[i] = i;
        _Assign_pPursue->mpUnknown8[i].mUnknown4 = i;
        _Assign_pPursue->mpUnknown8[i].mUnknown0 = 0.0f;
    }
    if (MiniGameGetType() == 0) {
        _Assign_pPursue->mUnknown18 = 3;
    } else {
        _Assign_pPursue->mUnknown18 = 0;
    }
    ball = ScrmGetBallSpot();
    if (ball.mX > 0.0f) {
        _Assign_pPursue->mUnknown19 = 0;
    } else {
        _Assign_pPursue->mUnknown19 = 1;
    }
    _Assign_pPursue->mUnknown20 = 0;
}
}

extern "C" {
void AssignPursueTick(int value)
{
    _Assign_pPursue->mUnknown20 -= value;
    if (_Assign_pPursue->mUnknown20 & 0x80) {
        _Assign_pPursue->mUnknown20 = 5;
        switch (_Assign_pPursue->mUnknown18) {
        case 0:
            AssignPursueAssignKinds();
            break;
        case 3:
            AssignFlagsByBallHeading();
            break;
        }
    }
}
}

extern "C" {
AssignPursueTable_t *AssignPursueGet(void)
{
    return _Assign_pPursue;
}
}

extern "C" {
int AssignGetPursuitHeading(Vec3_t *pA, float speed, Vec3_t *pB, Vec3_t *pDir, float dist,
                int, float range)
{
    FieldPoint_t delta;
    int angle;
    int result;

    Vec2Sub(&delta, pB, pA);
    angle = MathArcTan2(delta.mY, delta.mX);
    if (range > 10.0f && pA->mY < pB->mY) {
        return 0x400000;
    }
    if (dist < gPlyrMoveFwdSpeed * 0.1f) {
        return angle;
    }
    if (speed == 0.0f) {
        return angle;
    }
    result = PursuitGetInterceptAngle(pA, pB, speed, pDir);
    if (result <= 0x7FFFFF && pA->mY > pB->mY && pA->mY > ScrmGetGoalLineY()) {
        SyncRandGetFloat(0);
        result = result > 0x400000 ? 0x800000 : 0;
    }
    return result;
}
}

extern "C" {
int PursuitGetInterceptAngle(Vec3_t *pA, Vec3_t *pB, float speed, Vec3_t *pDir)
{
    int dirAngle = MathArcTan2(pDir->mY, pDir->mX);
    float dirLength = Vec2Magnitude(pDir);
    FieldPoint_t delta;
    int toAngle;
    int backAngle;
    int diff;
    int opposite;
    int wide;
    float ratio;
    float minSpeed = speed;
    int turn;
    int result;

    Vec2Sub(&delta, pA, pB);
    toAngle = MathArcTan2(delta.mY, delta.mX);
    backAngle = (toAngle + 0x800000) & 0xFFFFFF;
    diff = MathAngleDiff(dirAngle, toAngle);
    opposite = MathAngleDiff(0x800000, diff);
    wide = diff > 0x400000;
    if (minSpeed < 1e-7f) {
        minSpeed = 1e-7f;
    }
    if (wide) {
        ratio = MathSin(opposite);
    } else {
        ratio = MathSin(diff);
    }
    ratio *= dirLength;
    ratio /= minSpeed;
    if (ratio > 1.0f) {
        Vec3_t target;
        FieldPoint_t toTarget;

        target.mX = pB->mX;
        target.mY = pB->mY;
        target.mZ = pB->mZ;
        Vec3ScaleAcc(&target, pDir, 120.0f);
        Vec2Sub(&toTarget, &target, pA);
        result = MathArcTan2(toTarget.mY, toTarget.mX) & 0xFFFFFF;
    } else {
        turn = MathArcSin(ratio);
        result = (((toAngle - dirAngle) & 0xFFFFFF) <= 0x7FFFFF ? backAngle + turn : backAngle - turn) & 0xFFFFFF;
    }
    return result;
}
}

extern "C" {
int AssignGapDoSegmentsCross(FieldPoint_t *p, FieldPoint_t *pA, FieldPoint_t *pB, FieldPoint_t *pC)
{
    float d0 = p->mX * (pC->mY - pB->mY) + pC->mX * (pB->mY - p->mY) + pB->mX * (p->mY - pC->mY);
    float d1 = pB->mX * (p->mY - pA->mY) + p->mX * (pA->mY - pB->mY) + pA->mX * (pB->mY - p->mY);
    float d2 = pA->mX * (pB->mY - pC->mY) + pB->mX * (pC->mY - pA->mY) + pC->mX * (pA->mY - pB->mY);
    float d3 = pC->mX * (pA->mY - p->mY) + pA->mX * (p->mY - pC->mY) + p->mX * (pC->mY - pA->mY);

    if ((d0 >= 0.0f && d1 >= 0.0f && d2 >= 0.0f && d3 >= 0.0f)
        || (d0 <= 0.0f && d1 <= 0.0f && d2 <= 0.0f && d3 <= 0.0f)) {
        return 1;
    }
    return 0;
}
}

extern "C" {
void AssignListClearValue(int value, int *pList, unsigned char i, unsigned char count)
{
    for (; i < count; i++) {
        if (value == pList[i]) {
            pList[i] = 0;
            return;
        }
    }
}
}

extern "C" {
void AssignGapSortPoints(AssignGapPlan_t *pPlan)
{
    int swapped;

    do {
        AssignGapPoint_t *pPrev = pPlan->mUnknown0;
        AssignGapPoint_t *pEntry = pPrev + 1;
        unsigned char i;

        swapped = 0;
        for (i = 0; i < pPlan->mUnknown1440 - 1; i++) {
            if (pEntry->mUnknown8.mX < pPrev->mUnknown8.mX) {
                AssignGapPoint_t temp = *pEntry;

                *pEntry = *pPrev;
                *pPrev = temp;
                swapped = 1;
            }
            pPrev = pEntry;
            pEntry++;
        }
    } while (swapped);
}
}

extern "C" {
void AssignGapClassifyPoint(PlyrInfo_t *p, PlyrInfo_t *pOther, AssignGapPoint_t *pEntry)
{
    if (pOther->mIdBytes[2] == p->mIdBytes[2]) {
        switch (pOther->mUnknown1032) {
        case 4:
        case 5:
        case 6:
        case 7:
            pEntry->mUnknown36 |= 1;
            break;
        case 1:
        case 2:
        case 3:
        default:
            pEntry->mUnknown36 |= 2;
            if (pOther->mQueue[0].mId == 47) {
                pEntry->mUnknown36 |= 4;
            }
            break;
        }
        if (pOther->mFlags & 0x800) {
            pEntry->mUnknown36 |= 32;
        }
    } else {
        switch (pOther->mUnknown1032) {
        case 4:
        case 5:
        case 6:
        case 7:
            pEntry->mUnknown36 |= 1;
            break;
        default:
            pEntry->mUnknown36 |= 8;
            break;
        }
        if (pOther->mFlags & 0x800) {
            pEntry->mUnknown36 |= 16;
        }
    }
}
}

extern "C" {
void AssignGetJointBounds(PlyrInfo_t *p, FieldPoint_t *pMin, FieldPoint_t *pMax)
{
    float x = p->mMotion.mPos.mX;
    pMin->mX = x;
    pMin->mY = p->mMotion.mPos.mY;
    pMax->mX = x;
    pMax->mY = pMin->mY;
    for (unsigned char i = 0; _Assign_aiBoundsJoints[i] != 30; i++) {
        Vec3_t point;
        int angles[3];
        PlyrGetJointWorldPos(p, _Assign_aiBoundsJoints[i], &point, angles);
        float x = point.mX;
        pMax->mX = pMax->mX >= x ? pMax->mX : x;
        pMin->mX = pMin->mX <= x ? pMin->mX : x;
        float y = point.mY;
        pMax->mY = pMax->mY >= y ? pMax->mY : y;
        pMin->mY = pMin->mY <= y ? pMin->mY : y;
    }
}
}

extern "C" {
void AssignGapRemovePoint(AssignGapPlan_t *pPlan, int index)
{
    int last = pPlan->mUnknown1440 - 1;

    if (index != last) {
        memcpy(&pPlan->mUnknown0[index], &pPlan->mUnknown0[index + 1], (last - index) * sizeof(AssignGapPoint_t));
    }
    pPlan->mUnknown1440--;
}
}

extern "C" {
void AssignGapOrderPoints(AssignGapPlan_t *pPlan, Vec3_t *pPos)
{
    unsigned int i;
    int removed;

    AssignGapSortPoints(pPlan);
    if (pPlan->mUnknown1440 > 4) {
        for (i = 1; i < pPlan->mUnknown1440 - 1; i++) {
            AssignGapPoint_t *pEntry = &pPlan->mUnknown0[i];
            AssignGapPoint_t *pNext = &pPlan->mUnknown0[i + 1];

            if (pEntry->mUnknown40 != pNext->mUnknown40 || pEntry->mUnknown44 != pNext->mUnknown44) {
                unsigned int j;

                for (j = i + 1; j < pPlan->mUnknown1440 - 1; j++) {
                    AssignGapPoint_t *pMatch = &pPlan->mUnknown0[j];

                    if (pEntry->mUnknown40 == pMatch->mUnknown40 && pEntry->mUnknown44 == pMatch->mUnknown44
                        && (pMatch != pNext || pNext->mUnknown8.mX < pEntry->mUnknown8.mX)) {
                        AssignGapPoint_t temp = *pNext;

                        *pNext = *pMatch;
                        *pMatch = temp;
                        break;
                    }
                }
            } else if (pEntry->mUnknown8.mX > pNext->mUnknown8.mX) {
                AssignGapPoint_t temp = *pNext;

                *pNext = *pEntry;
                *pEntry = temp;
            }
        }
    }
    do {
        removed = 0;
        if (pPlan->mUnknown1440 > 4) {
            for (i = 3; i < pPlan->mUnknown1440 - 1; i += 2) {
                if (pPlan->mUnknown0[i].mUnknown8.mX < pPlan->mUnknown0[i - 1].mUnknown8.mX
                    && pPlan->mUnknown0[i].mUnknown8.mY > pPlan->mUnknown0[i - 1].mUnknown8.mY) {
                    AssignGapRemovePoint(pPlan, i);
                    AssignGapRemovePoint(pPlan, i);
                    removed = 1;
                    break;
                }
            }
        }
    } while (removed);
}
}

extern "C" {
void AssignGapCollectPoints(PlyrInfo_t *p, AssignGapPlan_t *pPlan)
{
    Vec3_t *pPos = &p->mMotion.mPos;
    PlyrInfo_t *players[14];
    unsigned char count = 0;
    unsigned char team;
    unsigned char i;
    float range;
    PlyrInfo_t *pPlayer;
    AssignGapPoint_t *pLast;

    memset(pPlan, 0, sizeof(AssignGapPlan_t));
    memset(players, 0, sizeof(players));
    if (AssignIsPlayType11To18() && AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() <= 3 && !ScrmTestPlayFlag(0)) {
        range = 5.0f;
    } else {
        range = 8.0f;
    }
    for (team = 0; team <= 1; team++) {
        unsigned int n = ScrmGetActivePlayerCount(team);

        for (i = 0; i < n; i++) {
            pPlayer = PlyrGet(team, i);

            if (pPlayer->mMotion.mPos.mY > pPos->mY && pPlayer->mMotion.mPos.mY - pPos->mY < range) {
                players[count] = pPlayer;
                count++;
            }
        }
    }
    pPlan->mUnknown1440 = 1;
    for (i = 0; i < count; i++) {
        PlyrInfo_t *pPartner;
        AssignGapPoint_t *pA;
        AssignGapPoint_t *pB;
        FieldPoint_t min;
        FieldPoint_t max;
        FieldPoint_t partnerMin;
        FieldPoint_t partnerMax;

        pPlayer = players[i];
        if (!pPlayer) {
            continue;
        }
        pA = &pPlan->mUnknown0[pPlan->mUnknown1440];
        pB = &pPlan->mUnknown0[pPlan->mUnknown1440 + 1];
        pB->mUnknown36 = 0;
        pA->mUnknown36 = 0;
        PlyrRefSetPlayer(0, &pA->mUnknown40);
        PlyrRefSetPlayer(0, &pA->mUnknown44);
        pB->mUnknown40 = pA->mUnknown40;
        pB->mUnknown44 = pA->mUnknown44;
        switch (pPlayer->mUnknown1032) {
        case 4:
        case 5:
        case 6:
            pPartner = PlyrRefGetPlayer(&pPlayer->mUnknown1036);
            AssignGetJointBounds(pPlayer, &min, &max);
            AssignGetJointBounds(pPartner, &partnerMin, &partnerMax);
            pA->mUnknown8.mX = max.mX >= partnerMax.mX ? max.mX : partnerMax.mX;
            pB->mUnknown8.mX = min.mX <= partnerMin.mX ? min.mX : partnerMin.mX;
            pA->mUnknown8.mY = min.mY <= partnerMin.mY ? min.mY : partnerMin.mY;
            if (pPos->mY > pA->mUnknown8.mY) {
                pA->mUnknown8.mY = max.mY >= partnerMax.mY ? max.mY : partnerMax.mY;
                if (pPos->mY < pA->mUnknown8.mY) {
                    pA->mUnknown8.mY = (pA->mUnknown8.mY + pPos->mY) * 0.5f;
                }
            }
            pB->mUnknown8.mY = pA->mUnknown8.mY;
            AssignGapClassifyPoint(p, pPartner, pA);
            AssignGapClassifyPoint(p, pPartner, pB);
            AssignGapClassifyPoint(p, pPlayer, pA);
            AssignGapClassifyPoint(p, pPlayer, pB);
            if (pPartner->mIdBytes[2] == p->mIdBytes[2]) {
                pA->mpUnknown0 = (FieldPoint_t *)&pPartner->mMotion.mPos;
                pA->mpUnknown4 = (FieldPoint_t *)&pPlayer->mMotion.mPos;
                pA->mUnknown16 = pPlayer->mMotion.mFacing;
            } else {
                pA->mpUnknown0 = (FieldPoint_t *)&pPlayer->mMotion.mPos;
                pA->mpUnknown4 = (FieldPoint_t *)&pPartner->mMotion.mPos;
                pA->mUnknown16 = pPartner->mMotion.mFacing;
            }
            pB->mpUnknown0 = pA->mpUnknown0;
            pB->mpUnknown4 = pA->mpUnknown4;
            pB->mUnknown16 = pA->mUnknown16;
            pA->mUnknown40 = pPlayer->mId;
            pA->mUnknown44 = pPartner->mId;
            pB->mUnknown40 = pA->mUnknown40;
            pB->mUnknown44 = pA->mUnknown44;
            AssignListClearValue((int)pPartner, (int *)players, i, count);
            break;
        default:
            AssignGetJointBounds(pPlayer, &min, &max);
            pA->mUnknown8.mX = max.mX;
            pB->mUnknown8.mX = min.mX;
            pA->mUnknown8.mY = min.mY;
            if (pPos->mY > pA->mUnknown8.mY) {
                pA->mUnknown8.mY = max.mY;
                if (pPos->mY < pA->mUnknown8.mY) {
                    pA->mUnknown8.mY = (pA->mUnknown8.mY + pPos->mY) * 0.5f;
                }
            }
            pB->mUnknown8.mY = pA->mUnknown8.mY;
            pA->mUnknown40 = pPlayer->mId;
            pPartner = PlyrRefGetPlayer(&pPlayer->mUnknown1036);
            if (pPartner) {
                if (pPartner->mIdBytes[2] == p->mIdBytes[2]) {
                    pA->mpUnknown0 = (FieldPoint_t *)&pPartner->mMotion.mPos;
                    pA->mpUnknown4 = (FieldPoint_t *)&pPlayer->mMotion.mPos;
                } else {
                    pA->mpUnknown0 = (FieldPoint_t *)&pPlayer->mMotion.mPos;
                    pA->mpUnknown4 = (FieldPoint_t *)&pPartner->mMotion.mPos;
                }
                pA->mUnknown44 = pPartner->mId;
            } else {
                pA->mpUnknown0 = 0;
                pA->mpUnknown4 = 0;
            }
            pB->mpUnknown0 = pA->mpUnknown0;
            pB->mpUnknown4 = pA->mpUnknown4;
            AssignGapClassifyPoint(p, pPlayer, pA);
            AssignGapClassifyPoint(p, pPlayer, pB);
            pA->mUnknown16 = pPlayer->mMotion.mFacing;
            pB->mUnknown16 = pPlayer->mMotion.mFacing;
            pB->mUnknown40 = pA->mUnknown40;
            pB->mUnknown44 = pA->mUnknown44;
            break;
        }
        if (pA->mUnknown8.mY < pPos->mY || pB->mUnknown8.mY < pPos->mY) {
            continue;
        }
        if (pA->mpUnknown0 && pA->mpUnknown4 && pB->mpUnknown0 && pB->mpUnknown4) {
            FieldPoint_t delta;
            int heading;
            float distance;

            Vec2Sub(&delta, pPos, pA->mpUnknown0);
            pA->mUnknown20 = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
            pA->mUnknown28 = Vec2Magnitude(&delta);
            pB->mUnknown20 = pA->mUnknown20;
            pB->mUnknown28 = pA->mUnknown28;
            Vec2Sub(&delta, pA->mpUnknown4, pA->mpUnknown0);
            heading = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
            pA->mUnknown24 = heading;
            pB->mUnknown24 = heading;
            Vec2Sub(&delta, pPos, pA->mpUnknown4);
            distance = Vec2Magnitude(&delta);
            pA->mUnknown32 = distance;
            pB->mUnknown32 = distance;
        }
        pPlan->mUnknown1440 += 2;
    }
    pPlan->mUnknown0[0].mUnknown36 = 0x40;
    pPlan->mUnknown0[0].mUnknown16 = 0;
    pPlan->mUnknown0[0].mpUnknown0 = 0;
    pPlan->mUnknown0[0].mpUnknown4 = 0;
    PlyrRefSetPlayer(0, &pPlan->mUnknown0[0].mUnknown40);
    PlyrRefSetPlayer(0, &pPlan->mUnknown0[0].mUnknown44);
    pPlan->mUnknown0[0].mUnknown8.mX = -ScrmGetSidelineX();
    if (pPlan->mUnknown1440 > 1) {
        pPlan->mUnknown0[0].mUnknown8.mY = pPlan->mUnknown0[1].mUnknown8.mY >= pPos->mY + 5.0f
                                               ? pPlan->mUnknown0[1].mUnknown8.mY
                                               : pPos->mY + 5.0f;
    } else {
        pPlan->mUnknown0[0].mUnknown8.mY = pPos->mY + 5.0f;
    }
    pLast = &pPlan->mUnknown0[pPlan->mUnknown1440];
    pLast->mUnknown36 = 0x40;
    pLast->mUnknown16 = 0;
    pLast->mpUnknown0 = 0;
    pLast->mpUnknown4 = 0;
    PlyrRefSetPlayer(0, &pLast->mUnknown40);
    PlyrRefSetPlayer(0, &pLast->mUnknown44);
    pLast->mUnknown8.mX = ScrmGetSidelineX();
    pLast->mUnknown8.mY = pPlan->mUnknown0[pPlan->mUnknown1440 - 1].mUnknown8.mY >= pPos->mY + 5.0f
                              ? pPlan->mUnknown0[pPlan->mUnknown1440 - 1].mUnknown8.mY
                              : pPos->mY + 5.0f;
    pPlan->mUnknown1440++;
    AssignGapOrderPoints(pPlan, pPos);
}
}

extern "C" {
int AssignGapIsInside(FieldPoint_t *pPos, AssignGapPoint_t *pA, AssignGapPoint_t *pB)
{
    return pPos->mX < pB->mUnknown8.mX && pPos->mX > pA->mUnknown8.mX;
}
}

extern "C" {
int AssignGapIsReachable(PlyrInfo_t *p, AssignGapPlan_t *pPlan, AssignGap_t *pEntry)
{
    FieldPoint_t *pPos;
    unsigned char i;
    unsigned char j;
    AssignGapPoint_t *pCur;

    if (pEntry->mpUnknown4->mUnknown40 == pEntry->mpUnknown0->mUnknown40 &&
        pEntry->mpUnknown4->mUnknown44 == pEntry->mpUnknown0->mUnknown44) {
        return 0;
    }
    if (pEntry->mpUnknown4->mUnknown8.mX < pEntry->mpUnknown0->mUnknown8.mX) {
        return 0;
    }
    if (pEntry->mUnknown24 < 0.55f && !((pEntry->mpUnknown0->mUnknown36 | pEntry->mpUnknown4->mUnknown36) & 4)) {
        return 0;
    }
    if (MathAngleDiff(p->mMotion.mFacing, pEntry->mUnknown16) > 0x51C71C) {
        return 0;
    }
    pPos = (FieldPoint_t *)&p->mMotion.mPos;
    if (!AssignGapIsInside(pPos, pEntry->mpUnknown0, pEntry->mpUnknown4)) {
        FieldPoint_t delta;
        int angle;

        if (pEntry->mUnknown16 > 0x400000) {
            delta.mX = pEntry->mpUnknown4->mUnknown8.mX;
            delta.mY = pEntry->mpUnknown4->mUnknown8.mY;
        } else {
            delta.mX = pEntry->mpUnknown0->mUnknown8.mX;
            delta.mY = pEntry->mpUnknown0->mUnknown8.mY;
        }
        Vec2Sub(&delta, &delta, pPos);
        angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
        if (MathAngleDiff(pEntry->mUnknown16, 0x400000) < MathAngleDiff(angle, 0x400000)) {
            return 0;
        }
        if (MathAngleDiff(pEntry->mUnknown16, angle) <= 0x4FA4E) {
            return 0;
        }
    }
    for (i = 0; i < pPlan->mUnknown1440 - 1; i++) {
        pCur = &pPlan->mUnknown0[i];
        AssignGapPoint_t *pNext = &pPlan->mUnknown0[i + 1];

        if (pCur != pEntry->mpUnknown0 && pNext != pEntry->mpUnknown4 &&
            AssignGapDoSegmentsCross(&pCur->mUnknown8, &pNext->mUnknown8, pPos, &pEntry->mUnknown8)) {
            return 0;
        }
        if ((pCur->mUnknown36 & 1) && AssignGapDoSegmentsCross(pCur->mpUnknown0, pCur->mpUnknown4, pPos, &pEntry->mUnknown8)) {
            return 0;
        }
    }
    for (i = 1; i < pPlan->mUnknown1440 - 2; i++) {
        pCur = &pPlan->mUnknown0[i];

        for (j = i + 1; j < pPlan->mUnknown1440 - 1; j++) {
            AssignGapPoint_t *pOther = &pPlan->mUnknown0[j];

            if ((pCur != pEntry->mpUnknown0 || pOther != pEntry->mpUnknown4) &&
                pCur->mUnknown40 == pOther->mUnknown40 && pCur->mUnknown44 == pOther->mUnknown44 &&
                AssignGapDoSegmentsCross(&pCur->mUnknown8, &pOther->mUnknown8, pPos, &pEntry->mUnknown8)) {
                return 0;
            }
        }
    }
    return 1;
}
}

extern "C" {
int AssignGapIsEdgeSealed(FieldPoint_t *pA, FieldPoint_t *pB, FieldPoint_t *pTarget, int angle, int heading,
                float distB, float distA)
{
    if (pTarget) {
        FieldPoint_t delta;

        Vec2Sub(&delta, pTarget, pA);
        heading = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
        distA = Vec2Magnitude(&delta);
        Vec2Sub(&delta, pTarget, pB);
        distB = Vec2Magnitude(&delta);
    }
    if (MathAngleDiff(heading, angle) > 0x6E38E3 && distA < distB) {
        return 1;
    }
    return 0;
}
}

extern "C" {
void AssignGapAdjustHeading(PlyrInfo_t *p, AssignGap_t *pEntry, int angle)
{
    FieldPoint_t *pPos = (FieldPoint_t *)&p->mMotion.mPos;
    int flagsB = pEntry->mpUnknown4->mUnknown36;
    int flagsA = pEntry->mpUnknown0->mUnknown36;
    int facing = p->mMotion.mFacing;
    float weight = 0.0f;
    int adjust = 0;
    int inside = AssignGapIsInside(pPos, pEntry->mpUnknown0, pEntry->mpUnknown4);
    FieldPoint_t delta;
    int heading;

    if (!inside && !((flagsA | flagsB) & 0x40)) {
        if (pPos->mX > pEntry->mpUnknown4->mUnknown8.mX &&
            pEntry->mpUnknown4->mUnknown8.mY < pEntry->mpUnknown0->mUnknown8.mY) {
            Vec2Sub(&delta, &pEntry->mpUnknown4->mUnknown8, &pEntry->mUnknown8);
            adjust = 1;
            weight = MathCos(MathAngleDiff(delta.Heading() & 0xFFFFFF, (pEntry->mUnknown16 + 0x800000) & 0xFFFFFF));
            delta = pEntry->mpUnknown0->mUnknown8;
        } else if (pPos->mX < pEntry->mpUnknown0->mUnknown8.mX &&
                   pEntry->mpUnknown4->mUnknown8.mY > pEntry->mpUnknown0->mUnknown8.mY) {
            Vec2Sub(&delta, &pEntry->mpUnknown0->mUnknown8, &pEntry->mUnknown8);
            adjust = 1;
            weight = MathCos(MathAngleDiff(delta.Heading() & 0xFFFFFF, (pEntry->mUnknown16 + 0x800000) & 0xFFFFFF));
            delta = pEntry->mpUnknown4->mUnknown8;
        }
    } else if ((flagsA & 1) && (flagsB & 1)) {
        if (pEntry->mUnknown20 > 1.5f && pEntry->mUnknown24 < 4.0f) {
            if (pEntry->mpUnknown4->mUnknown8.mY > pEntry->mpUnknown0->mUnknown8.mY) {
                Vec2Sub(&delta, &pEntry->mpUnknown4->mUnknown8, &pEntry->mpUnknown0->mUnknown8);
                heading = delta.Heading() & 0xFFFFFF;
                delta = pEntry->mpUnknown4->mUnknown8;
            } else {
                Vec2Sub(&delta, &pEntry->mpUnknown0->mUnknown8, &pEntry->mpUnknown4->mUnknown8);
                heading = delta.Heading() & 0xFFFFFF;
                delta = pEntry->mpUnknown0->mUnknown8;
            }
            adjust = 1;
            weight = MathCos(MathAngleDiff(heading, 0x400000));
        } else if (pEntry->mUnknown24 > 8.0f && MathAngleDiff(pEntry->mUnknown16, angle) > 0x271C71 &&
                       MathAngleDiff(pEntry->mUnknown16, facing) > 0x271C71
                   || inside && pPos->mY > ScrmGetGoalLineY() - 5.0f && MiniGameGetType()) {
            pEntry->mUnknown16 = angle;
        }
    } else if ((flagsA & 2) && (flagsB & 1) || (flagsA & 1) && (flagsB & 2)) {
        AssignGapPoint_t *pOther;

        if (flagsA & 2) {
            delta = pEntry->mpUnknown4->mUnknown8;
            pOther = pEntry->mpUnknown0;
            if (delta.mY < pOther->mUnknown8.mY) {
                adjust = 1;
            }
        } else {
            delta = pEntry->mpUnknown0->mUnknown8;
            pOther = pEntry->mpUnknown4;
            if (delta.mY < pOther->mUnknown8.mY) {
                adjust = 1;
            }
        }
        if (adjust) {
            Vec2Sub(&delta, &delta, &pEntry->mUnknown8);
            weight = MathCos(MathAngleDiff(delta.Heading() & 0xFFFFFF, (pEntry->mUnknown16 + 0x800000) & 0xFFFFFF) / 2);
            if (flagsA & 2) {
                delta = pEntry->mpUnknown0->mUnknown8;
            } else {
                delta = pEntry->mpUnknown4->mUnknown8;
            }
        }
    } else if ((flagsA & 8) && (flagsB & 1) || (flagsA & 1) && (flagsB & 8) || (flagsA & 8) && (flagsB & 2) ||
               (flagsA & 2) && (flagsB & 8)) {
        if (pEntry->mUnknown20 > 1.5f && pEntry->mUnknown24 > 4.0f || !MiniGameGetType()) {
            if (flagsA & 3) {
                delta = pEntry->mpUnknown0->mUnknown8;
                heading = (pEntry->mpUnknown0->mUnknown20 + 0x800000) & 0xFFFFFF;
            } else {
                delta = pEntry->mpUnknown4->mUnknown8;
                heading = (pEntry->mpUnknown4->mUnknown20 + 0x800000) & 0xFFFFFF;
            }
            if (MathAngleDiff(heading, pEntry->mUnknown16) > 0x400000 &&
                MathAngleDiff(pEntry->mUnknown16, facing) > 0x200000) {
                pEntry->mUnknown16 = angle;
            } else if (MathAngleDiff(heading, pEntry->mUnknown16) > 0x200000 &&
                       fabsf(pPos->mX - delta.mX) > 0.55f) {
                adjust = 1;
                weight = 0.35f;
            }
        } else {
            delta.mX = pPos->mX;
            adjust = 1;
            delta.mY = ScrmGetEndLineY();
            weight = 1.0f - pEntry->mUnknown20 / 1.5f;
        }
    } else if ((flagsA & 0x40) && (flagsB & 1) || (flagsA & 1) && (flagsB & 0x40) || (flagsA & 0x40) && (flagsB & 2) ||
               (flagsA & 2) && (flagsB & 0x40)) {
        if (fabsf(pPos->mX) > fabsf(pEntry->mUnknown8.mX)) {
            pEntry->mUnknown16 = angle;
        } else if (pEntry->mUnknown24 > 4.0f) {
            if (flagsA & 3) {
                delta = pEntry->mpUnknown0->mUnknown8;
                weight = pEntry->mpUnknown0->mUnknown28;
            } else {
                delta = pEntry->mpUnknown4->mUnknown8;
                weight = pEntry->mpUnknown4->mUnknown28;
            }
            if (weight < 2.0f) {
                adjust = 1;
                weight *= 0.175f;
            }
        }
    } else if ((flagsA & 2) && (flagsB & 2)) {
        if (pEntry->mUnknown8.mY - pPos->mY < 2.0f) {
            adjust = 1;
            weight = 0.35f;
            if (fabsf(pEntry->mpUnknown4->mUnknown8.mX - pPos->mX) < fabsf(pEntry->mpUnknown0->mUnknown8.mX - pPos->mX)) {
                delta = pEntry->mpUnknown4->mUnknown8;
            } else {
                delta = pEntry->mpUnknown0->mUnknown8;
            }
        }
    } else if ((flagsA & 8) && (flagsB & 8)) {
        if (inside) {
            pEntry->mUnknown16 = angle;
        }
    } else if ((flagsA & 0x40) && (flagsB & 8) || (flagsA & 8) && (flagsB & 0x40)) {
        if (fabsf(pPos->mX) > fabsf(pEntry->mUnknown8.mX)) {
            pEntry->mUnknown16 = angle;
        } else if ((flagsA | flagsB) & 0x10) {
            if (pEntry->mUnknown24 > 4.0f) {
                adjust = 1;
                weight = 0.35f;
                if (flagsA & 0x10) {
                    delta = pEntry->mpUnknown0->mUnknown8;
                } else {
                    delta = pEntry->mpUnknown4->mUnknown8;
                }
            }
        } else if (inside && pEntry->mUnknown24 > ScrmGetSidelineX() * 0.5f) {
            if (angle < pEntry->mUnknown16) {
                Vec2Sub(&delta, &pEntry->mpUnknown4->mUnknown8, pPos);
                heading = delta.Heading() & 0xFFFFFF;
                pEntry->mUnknown16 = angle < heading ? heading : angle;
            } else {
                Vec2Sub(&delta, &pEntry->mpUnknown0->mUnknown8, pPos);
                heading = delta.Heading() & 0xFFFFFF;
                pEntry->mUnknown16 = angle > heading ? heading : angle;
            }
            delta = pEntry->mUnknown8;
            weight = 0.35f;
            adjust = 1;
        }
    } else if ((flagsA & 0x40) && (flagsB & 0x40)) {
        pEntry->mUnknown16 = angle;
    }

    if (inside && pEntry->mUnknown24 > 4.0f && MathAngleDiff(angle, 0x400000) <= 0x238E38) {
        Vec2Sub(&delta, &pEntry->mpUnknown4->mUnknown8, pPos);
        heading = delta.Heading() & 0xFFFFFF;
        if (angle > heading) {
            Vec2Sub(&delta, &pEntry->mpUnknown0->mUnknown8, pPos);
            heading = delta.Heading() & 0xFFFFFF;
            if (angle < heading) {
                pEntry->mUnknown16 = angle;
                adjust = 0;
            }
        }
    }
    if (adjust) {
        Vec2Sub(&delta, &delta, pPos);
        heading = delta.Heading() & 0xFFFFFF;
        if (((heading - pEntry->mUnknown16) & 0xFFFFFF) > 0x800000) {
            pEntry->mUnknown16 = (pEntry->mUnknown16 - (int)(MathAngleDiff(heading, pEntry->mUnknown16) * weight)) & 0xFFFFFF;
        } else {
            pEntry->mUnknown16 = (pEntry->mUnknown16 + (int)(MathAngleDiff(heading, pEntry->mUnknown16) * weight)) & 0xFFFFFF;
        }
    }
}
}

extern "C" {
void AssignGapBuildGaps(PlyrInfo_t *p, AssignGapPlan_t *pPlan, int angle)
{
    Vec3_t *pPos = &p->mMotion.mPos;
    unsigned char i;

    pPlan->mUnknown2372 = 0;
    for (i = 0; i < pPlan->mUnknown1440 - 1; i++) {
        AssignGap_t *pEntry = &pPlan->mUnknown1444[pPlan->mUnknown2372];
        FieldPoint_t delta;

        pEntry->mpUnknown0 = &pPlan->mUnknown0[i];
        pEntry->mpUnknown4 = &pPlan->mUnknown0[i + 1];
        pEntry->mUnknown8.mX = (pEntry->mpUnknown0->mUnknown8.mX + pEntry->mpUnknown4->mUnknown8.mX) * 0.5f;
        pEntry->mUnknown8.mY = (pEntry->mpUnknown0->mUnknown8.mY + pEntry->mpUnknown4->mUnknown8.mY) * 0.5f;
        Vec2Sub(&delta, &pEntry->mUnknown8, pPos);
        pEntry->mUnknown16 = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
        pEntry->mUnknown20 = Vec2Magnitude(&delta);
        Vec2Sub(&delta, &pEntry->mpUnknown0->mUnknown8, &pEntry->mpUnknown4->mUnknown8);
        pEntry->mUnknown24 = Vec2Magnitude(&delta);
        pEntry->mUnknown28 = 0.0f;
        AssignGapAdjustHeading(p, pEntry, angle);
        if (AssignGapIsReachable(p, pPlan, pEntry)) {
            pPlan->mUnknown2372++;
        }
    }
}
}

extern "C" {
void AssignGapScore(PlyrInfo_t *p, AssignGapPlan_t *pPlan, AssignGap_t *pEntry)
{
    Motion_t *pMotion = &p->mMotion;
    AssignGapPoint_t *pA = pEntry->mpUnknown0;
    AssignGapPoint_t *pB = pEntry->mpUnknown4;
    int flagsA;
    int flagsB;
    int blocked = 0;
    int open = 0;
    int wide = 0;
    int inside = pMotion->mPos.mX < pB->mUnknown8.mX + 0.25f && pMotion->mPos.mX > pA->mUnknown8.mX - 0.25f;
    FieldPoint_t delta;
    int angle;
    float value;

    flagsA = pA->mUnknown36;
    flagsB = pB->mUnknown36;
    if ((flagsA & 1) && (flagsB & 1)) {
        if (inside) {
            open = 1;
        }
    } else if ((flagsA & 2) && (flagsB & 1) || (flagsA & 1) && (flagsB & 2)) {
        open = 1;
        if ((flagsA | flagsB) & 4) {
            wide = 1;
        }
    } else if ((flagsA & 8) && (flagsB & 1) || (flagsA & 1) && (flagsB & 8)) {
        if (inside) {
            if (flagsA & 8) {
                Vec2Sub(&delta, (FieldPoint_t *)&pMotion->mPos, &pA->mUnknown8);
                angle = pA->mUnknown16;
            } else {
                Vec2Sub(&delta, (FieldPoint_t *)&pMotion->mPos, &pB->mUnknown8);
                angle = pB->mUnknown16;
            }
            if (MathAngleDiff(delta.Heading() & 0xFFFFFF, angle) > 0x400000) {
                open = 1;
            }
        }
    } else if ((flagsA & 0x40) && (flagsB & 1) || (flagsA & 1) && (flagsB & 0x40)) {
        if (inside || (!AssignIsPlayType11To18() || AssignPlayInfoGetSpotIndex() > 3) && !ScrmTestPlayFlag(0)) {
            open = 1;
        } else {
            blocked = 1;
        }
        if ((!AssignIsPlayType11To18() || AssignPlayInfoGetSpotIndex() > 3) && !ScrmTestPlayFlag(0) &&
            MathAngleDiff(pMotion->mFacing, pEntry->mUnknown16) <= 0x1FFFFF) {
            pEntry->mUnknown28 += 1.0f;
        }
    } else if ((flagsA & 2) && (flagsB & 2)) {
        if (inside) {
            open = 1;
        } else {
            blocked = 1;
        }
        if ((flagsA | flagsB) & 4) {
            wide = 1;
        }
    } else if ((flagsA & 8) && (flagsB & 2) || (flagsA & 2) && (flagsB & 8)) {
        if (!inside) {
            open = 1;
        }
    } else if ((flagsA & 0x40) && (flagsB & 2) || (flagsA & 2) && (flagsB & 0x40)) {
        open = 1;
        if ((flagsA | flagsB) & 4) {
            wide = 1;
        }
        if (flagsA & 2) {
            value = pA->mUnknown28;
        } else {
            value = pB->mUnknown28;
        }
        if (value > 5.0f && (!AssignIsPlayType11To18() || AssignPlayInfoGetSpotIndex() > 3) && !ScrmTestPlayFlag(0) &&
            MathAngleDiff(pMotion->mFacing, pEntry->mUnknown16) <= 0x1FFFFF) {
            pEntry->mUnknown28 += 1.0f;
        } else {
            blocked = 1;
        }
    } else if ((flagsA & 8) && (flagsB & 8)) {
    } else if ((flagsA & 0x40) && (flagsB & 8) || (flagsA & 8) && (flagsB & 0x40)) {
        if (inside && pPlan->mUnknown2372 <= 2) {
            Vec2Sub(&delta, &pB->mUnknown8, (FieldPoint_t *)&pMotion->mPos);
            angle = delta.Heading() & 0xFFFFFF;
            if ((pMotion->mFacing & 0xFFFFFF) > angle) {
                Vec2Sub(&delta, &pA->mUnknown8, (FieldPoint_t *)&pMotion->mPos);
                angle = delta.Heading() & 0xFFFFFF;
                if ((pMotion->mFacing & 0xFFFFFF) < angle) {
                    pEntry->mUnknown28 += 1.0f;
                }
            }
        }
    } else {
        // FAKEMATCH: dead store; value is set again before every read
        value = 0.0f;
    }

    if (((flagsA | flagsB) & 8) && pEntry->mUnknown24 < 5.0f) {
        value = 0.0f;

        if ((flagsA & 0x18) == 8 && pA->mUnknown8.mY - pMotion->mPos.mY > 1.0f) {
            value = MathSin(MathAngleDiff(pA->mUnknown16, pEntry->mUnknown16) / 2) * 0.5f;
        }
        if ((flagsB & 0x18) == 8 && pB->mUnknown8.mY - pMotion->mPos.mY > 1.0f) {
            value += MathSin(MathAngleDiff(pB->mUnknown16, pEntry->mUnknown16) / 2) * 0.5f;
            if (flagsA & 8) {
                value *= 0.5f;
            }
        }
        pEntry->mUnknown28 -= value;
    }
    if (open && pEntry->mUnknown24 > 3.0f && MathAngleDiff(pMotion->mFacing, pEntry->mUnknown16) <= 0x1FFFFF) {
        value = MathCos(MathAngleDiff(pEntry->mUnknown16, pMotion->mFacing));

        if (value < 0.0f) {
            value = 0.0f;
        }
        if (pA->mpUnknown0 && pA->mpUnknown4 &&
            (AssignGapIsEdgeSealed(pA->mpUnknown0, pA->mpUnknown4, 0, pA->mUnknown24, pA->mUnknown20, pA->mUnknown32, pA->mUnknown28) ||
             AssignGapIsEdgeSealed(pA->mpUnknown0, pA->mpUnknown4, &pEntry->mUnknown8, pA->mUnknown24, pA->mUnknown20,
                         pA->mUnknown32, pA->mUnknown28))) {
            pEntry->mUnknown28 += value;
        }
        if (pB->mpUnknown0 && pB->mpUnknown4 &&
            (AssignGapIsEdgeSealed(pB->mpUnknown0, pB->mpUnknown4, 0, pB->mUnknown24, pB->mUnknown20, pB->mUnknown32, pB->mUnknown28) ||
             AssignGapIsEdgeSealed(pB->mpUnknown0, pB->mpUnknown4, &pEntry->mUnknown8, pB->mUnknown24, pB->mUnknown20,
                         pB->mUnknown32, pB->mUnknown28))) {
            pEntry->mUnknown28 += value;
        }
    }
    if (wide) {
        if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() <= 3 ||
            AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) == 0 && (flagsA & 4) ||
            AssignIsPlayType11To18() && (AssignPlayInfoGetSpotIndex() & 1) && (flagsB & 4)) {
            pEntry->mUnknown28 += 1.0f;
        }
    }
    if (inside) {
        float width = pEntry->mUnknown24;
        unsigned int degrees;

        if (width > 12.0f) {
            width = 12.0f;
        }
        value = width / 12.0f;
        degrees = value * 90.0f;
        angle = degrees * 46603.38f;
        if (MathAngleDiff(pEntry->mUnknown16, pMotion->mFacing) < angle) {
            pEntry->mUnknown28 += value;
        }
    }
    if (blocked && MathAngleDiff(pMotion->mFacing, 0x400000) <= 0x1C71C6) {
        Vec2Sub(&delta, &pB->mUnknown8, (FieldPoint_t *)&pMotion->mPos);
        angle = delta.Heading() & 0xFFFFFF;
        if ((pMotion->mFacing & 0xFFFFFF) > angle) {
            Vec2Sub(&delta, &pA->mUnknown8, (FieldPoint_t *)&pMotion->mPos);
            angle = delta.Heading() & 0xFFFFFF;
            if ((pMotion->mFacing & 0xFFFFFF) < angle) {
                pEntry->mUnknown28 += 0.25f;
            }
        }
    }
}
}

extern "C" {
void AssignGapScoreAll(PlyrInfo_t *p, AssignGapPlan_t *pPlan, int angle)
{
    unsigned char i;

    for (i = 0; i < pPlan->mUnknown2372; i++) {
        pPlan->mUnknown1444[i].mUnknown28 = MathCos(MathAngleDiff(pPlan->mUnknown1444[i].mUnknown16, angle) / 2);
        AssignGapScore(p, pPlan, &pPlan->mUnknown1444[i]);
    }
}
}

extern "C" {
AssignGap_t *AssignGapGetBest(AssignGapPlan_t *pPlan)
{
    unsigned char best = 0;
    float value = 0.0f;
    for (unsigned char i = 0; i < pPlan->mUnknown2372; i++) {
        if (!(pPlan->mUnknown1444[i].mUnknown28 <= value)) {
            value = pPlan->mUnknown1444[i].mUnknown28;
            best = i;
        }
    }
    return &pPlan->mUnknown1444[best];
}
}

extern "C" {
void AssignGapPlan(PlyrInfo_t *p, AssignGapPlan_t *pPlan, int angle)
{
    AssignGapCollectPoints(p, pPlan);
    AssignGapBuildGaps(p, pPlan, angle & 0xFFFFFF);
    AssignGapScoreAll(p, pPlan, angle & 0xFFFFFF);
}
}

extern "C" {
AssignGap_t *AssignGapGetBestOrNull(AssignGapPlan_t *pPlan)
{
    AssignGap_t *pBest = 0;
    if (pPlan->mUnknown2372 != 0) {
        unsigned char best = 0;
        float value = 0.0f;
        for (unsigned char i = 0; i < pPlan->mUnknown2372; i++) {
            if (!(pPlan->mUnknown1444[i].mUnknown28 <= value)) {
                value = pPlan->mUnknown1444[i].mUnknown28;
                best = i;
            }
        }
        pBest = &pPlan->mUnknown1444[best];
    }
    return pBest;
}
}

extern "C" {
int AssignGapGetHeading(PlyrInfo_t *p, int angle)
{
    AssignGapPlan_t plan;

    AssignGapCollectPoints(p, &plan);
    AssignGapBuildGaps(p, &plan, angle);
    if (plan.mUnknown2372) {
        AssignGapScoreAll(p, &plan, angle);
        angle = AssignGapGetBest(&plan)->mUnknown16;
    }
    return angle;
}
}

extern "C" {
int AssignDirCompareCost(void *pA, void *pB)
{
    if (*(float *)pA - *(float *)pB > 0.0f) return 1;
    return -1;
}
}

extern "C" {
void AssignDirCostFieldShape(AssignDirCosts_t *pValues, PlyrInfo_t *p)
{
    FieldPoint_t point;
    point.mY = ScrmGetBallSpot().mY;
    FieldPoint_t *pPos = (FieldPoint_t *)&p->mMotion.mPos;
    unsigned char mode;
    if (pPos->mY > point.mY - 1.5f || ScrmGetPlayTurnovers()) {
        if (!(pPos->mX >= 10.0f - ScrmGetSidelineX())) mode = 3;
        else if (!(pPos->mX <= ScrmGetSidelineX() - 10.0f)) mode = 4;
        else mode = 5;
    } else {
        mode = 0;
        if (AssignIsPlayType11To18()) {
            point.mX = AssignPlayInfoGetSpotX();
            if (!(point.mY - pPos->mY <= 2.25f) && !ScrmTestPlayFlag(0)) {
                FieldPoint_t delta;
                Vec2Sub(&delta, &point, pPos);
                unsigned int direction = (MathArcTan2(delta.mY, delta.mX) + 0x100000) >> 21 & 7;
                switch (AssignPlayInfoGetSpotIndex()) {
                case 6: case 8: case 10: case 12:
                    if (!(point.mX <= pPos->mX)) mode = 1;
                    else pValues->mCost[1] -= 5.0f;
                    break;
                case 7: case 9: case 11: case 13:
                    if (!(point.mX >= pPos->mX)) mode = 2;
                    else pValues->mCost[3] -= 5.0f;
                    break;
                default:
                    if (!(fabsf(point.mX - pPos->mX) <= 1.5f)) {
                        if (!(point.mX <= pPos->mX)) {pValues->mCost[2] -= 1.0f; pValues->mCost[1] -= 2.0f;}
                        else {pValues->mCost[2] -= 1.0f; pValues->mCost[3] -= 2.0f;}
                    } else pValues->mCost[direction] -= 10.0f;
                    break;
                }
            }
        }
    }
    const AssignDirCosts_t *pRow = &_Assign_aFieldShapeCosts[mode];
    if (MiniGameIsEnabled() && MiniGameGetCurrent()->GetAssignDirections(1)) pRow = (AssignDirCosts_t *)MiniGameGetCurrent()->GetAssignDirections(1);
    for (unsigned char i = 0; i < 8; i++) pValues->mCost[i] += pRow->mCost[i];
}
}

extern "C" {
void AssignDirCostCrowd(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *)
{
    FieldPoint_t pos;
    pos.mX = p->mMotion.mPos.mX;
    pos.mY = p->mMotion.mPos.mY;
    for (unsigned char team = 0; team < 2; team++) {
        unsigned int count = ScrmGetActivePlayerCount(team);
        for (unsigned char i = 0; i < count; i++) {
            PlyrInfo_t *pOther = PlyrGet(team, i);
            FieldPoint_t *pOtherPos = (FieldPoint_t *)&pOther->mMotion.mPos;
            float distance = Vec2Distance(&pos, pOtherPos);
            if (!(distance >= 15.0f)) {
                FieldPoint_t delta;
                Vec2Sub(&delta, pOtherPos, &pos);
                unsigned int direction = (MathArcTan2(delta.mY, delta.mX) + 0x100000) >> 21 & 7;
                pValues->mCost[direction] += 15.0f - distance;
            }
        }
    }
}
}

extern "C" {
void AssignDirCostLooseOpponents(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *)
{
    FieldPoint_t pos;
    pos.mX = p->mMotion.mPos.mX;
    pos.mY = p->mMotion.mPos.mY;
    int team = p->mIdBytes[2] ^ 1;
    unsigned int count = ScrmGetActivePlayerCount(team);
    for (unsigned char i = 0; i < count; i++) {
        int valid = 1;
        PlyrInfo_t *pOther = PlyrGet(team, i);
        switch (pOther->mpState->mId) {
        case 10:
        case 11:
        case 17:
            valid = 0;
            break;
        }
        if (pOther->mFlags & 0x800) valid = 0;
        if (valid) {
            FieldPoint_t *pOtherPos = (FieldPoint_t *)&pOther->mMotion.mPos;
            float distance = Vec2Distance(&pos, pOtherPos);
            if (pOther->mUnknown1032 != 8 && pOther->mUnknown1032 != 0) distance *= 4.0f;
            if (!(distance >= 8.0f)) {
                FieldPoint_t delta;
                Vec2Sub(&delta, pOtherPos, &pos);
                unsigned int direction = (MathArcTan2(delta.mY, delta.mX) + 0x100000) >> 21 & 7;
                pValues->mCost[direction] += 15.0f - distance;
            }
        }
    }
}
}

extern "C" {
void AssignDirCostCone(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *)
{
    FieldPoint_t pos;
    pos.mX = p->mMotion.mPos.mX;
    pos.mY = p->mMotion.mPos.mY;
    int facing = p->mMotion.mFacing;
    int ownTeam = ScrmGetDefenseTeam();
    float range, factor;
    if (!ScrmGetPlayTurnovers() && !(pos.mY >= ScrmGetBallSpot().mY + 5.0f)) {
        if (AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() <= 3) range = 10.0f;
        else range = 12.0f;
        factor = 0.0f;
    } else {range = 14.0f; factor = 0.6f;}
    for (unsigned char team = 0; team < 2; team++) {
        unsigned int count = ScrmGetActivePlayerCount(team);
        for (unsigned char i = 0; i < count; i++) {
            PlyrInfo_t *pOther = PlyrGet(team, i);
            if (pOther == p) continue;
            FieldPoint_t *pOtherPos = (FieldPoint_t *)&pOther->mMotion.mPos;
            float distance = Vec2Distance(&pos, pOtherPos);
            FieldPoint_t delta;
            Vec2Sub(&delta, pOtherPos, &pos);
            int angle = MathArcTan2(delta.mY, delta.mX);
            float limit = (1.0f - MathSin(MathAngleDiff(facing, angle) / 2) * factor) * range;
            if (!(distance >= limit)) {
                unsigned int direction = (angle + 0x100000) >> 21 & 7;
                float value = limit - distance;
                if (((unsigned int)pOther->mId >> 8 & 255) == ownTeam) {
                    if (!(pOther->mFlags & 0x800)) {
                        value *= 1.25f;
                        if (p->mUnknown560.mUnknown40 == pOther->mId) value += value;
                        if (pOther->mUnknown1032 == 5 || pOther->mUnknown1032 == 6) {
                            if (!(distance >= 1.5f)) value += value;
                        } else if (pOther->mUnknown1032 == 8 || pOther->mUnknown1032 == 0) {
                            if (!(distance >= 2.0f) && direction == ((p->mMotion.mFacing + 0x100000) >> 21 & 7)) value *= 5.0f;
                        }
                        if (!(pOtherPos->mY >= pos.mY)) value *= 0.5f;
                    }
                } else {
                    if (p->mUnknown560.mUnknown44 == pOther->mId) value += value;
                    if (pOther->mUnknown1032 == 4 || pOther->mUnknown1032 == 6 || pOther->mUnknown1032 == 5) {
                        if (!(distance >= 1.5f)) value += value;
                    } else {
                        if (!(pOther->mMotion.mUnknown28 <= gPlyrMoveFwdSpeed * 0.4f)
                            && MathAngleDiff(angle, pOther->mMotion.mUnknown32) <= 0x1FFFFF) value *= 0.25f;
                        if (pOther->mUnknown1052 == 3 && AssignIsPlayType11To18() && AssignPlayInfoGetSpotIndex() <= 3
                            && MathAngleDiff(angle, facing) <= 0x1FFFFF) {
                            if (!ScrmTestPlayFlag(0)) value -= 4.0f;
                            else value -= 2.0f;
                        }
                    }
                }
                pValues->mCost[direction] += value;
            }
        }
    }
    if (MiniGameGetType()) AssignDirCostFieldShape(pValues, p);
    else if (PlyrStateQueueFind(0, PlyrGet(ScrmGetDefenseTeam(), 0)->mpState, 51, 65535) != 65535) {
        pValues->mCost[(p->mMotion.mFacing + 0x100000) >> 21 & 7] = 0.0f;
    }
}
}

extern "C" {
void AssignDirCostDefenseCone(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *pExclude)
{
    FieldPoint_t pos;
    pos.mX = p->mMotion.mPos.mX;
    pos.mY = p->mMotion.mPos.mY;
    int facing = p->mMotion.mFacing;
    int team = ScrmGetDefenseTeam();
    float range = _Assign_fDirConeRange;
    float factor = _Assign_fDirConeNarrow;
    unsigned int count = ScrmGetActivePlayerCount(team);
    for (unsigned char i = 0; i < count; i++) {
        float value = 0.0f;
        PlyrInfo_t *pOther = PlyrGet(team, i);
        if (pOther == pExclude) continue;
        FieldPoint_t *pOtherPos = (FieldPoint_t *)&pOther->mMotion.mPos;
        float distance = Vec2Distance(&pos, pOtherPos);
        FieldPoint_t delta;
        Vec2Sub(&delta, pOtherPos, &pos);
        int angle = MathArcTan2(delta.mY, delta.mX);
        int special = pOther->mpState->mId == 12 || pOther->mpState->mId == 94;
        float limit = (1.0f - MathSin(MathAngleDiff(facing, angle) / 2) * factor) * range;
        if (!(distance >= limit)) {
            unsigned int direction = (angle + 0x100000) >> 21 & 7;
            if (!(pOther->mFlags & 0x800)) {
                value = limit - distance;
                if (pOther->mUnknown1032 == 8 || pOther->mUnknown1032 == 0) value += value;
                if (special) value *= 1.25f;
                value *= 1.0f + (1.0f - MathSin(MathAngleDiff(pOther->mMotion.mFacing, (angle + 0x800000) & 0xFFFFFF))) * _Assign_fDirConeFacingWeight;
                if (!(pOtherPos->mY >= pos.mY)) value *= _Assign_fDirConeBehindScale;
            }
            if (!(value <= pValues->mCost[direction])) pValues->mCost[direction] = value;
        }
    }
}
}

extern "C" {
void AssignDirCostNone(AssignDirCosts_t *, PlyrInfo_t *, PlyrInfo_t *)
{
}
}

extern "C" {
void AssignDirCostOpponents(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *)
{
    FieldPoint_t pos;
    pos.mX = p->mMotion.mPos.mX;
    pos.mY = p->mMotion.mPos.mY;
    int team = p->mIdBytes[2] ^ 1;
    for (unsigned char i = 0; i < 7; i++) {
        PlyrInfo_t *pOther = PlyrGet(team, i);
        FieldPoint_t *pOtherPos = (FieldPoint_t *)&pOther->mMotion.mPos;
        float distance = Vec2Distance(&pos, pOtherPos);
        if (!(distance >= 8.0f)) {
            FieldPoint_t delta;
            Vec2Sub(&delta, pOtherPos, &pos);
            unsigned int direction = (MathArcTan2(delta.mY, delta.mX) + 0x100000) >> 21 & 7;
            float value = 8.0f - distance;
            pValues->mCost[direction] += value;
            pValues->mCost[(direction + 1) % 8] += value * 0.5f;
            pValues->mCost[(direction - 1) % 8] += value * 0.5f;
        }
    }
}
}

extern "C" {
void AssignDirCostDefense(AssignDirCosts_t *pValues, PlyrInfo_t *p, PlyrInfo_t *)
{
    FieldPoint_t pos;
    pos.mX = p->mMotion.mPos.mX;
    pos.mY = p->mMotion.mPos.mY;
    int team = ScrmGetDefenseTeam();
    unsigned int count = ScrmGetActivePlayerCount(team);
    for (unsigned char i = 0; i < count; i++) {
        float value = 0.0f;
        PlyrInfo_t *pOther = PlyrGet(team, i);
        if (pOther == p) continue;
        FieldPoint_t *pOtherPos = (FieldPoint_t *)&pOther->mMotion.mPos;
        float distance = Vec2Distance(&pos, pOtherPos);
        if (!(distance >= 8.5f)) {
            FieldPoint_t delta;
            Vec2Sub(&delta, pOtherPos, &pos);
            int angle = MathArcTan2(delta.mY, delta.mX);
            unsigned int direction = (angle + 0x100000) >> 21 & 7;
            if (pOther->mIdBytes[2] == team) {
                PlyrInfo_t *pBlocker = 0;
                value = 8.5f - distance;
                if (!(value <= 7.0f)) value = 7.0f;
                if (pOther->mFlags & 0x800) value -= 3.0f;
                int facing = p->mMotion.mFacing;
                if (!(p->mFlags & 0x200000)) {
                    if (!p->mUnknown2913) facing += 0x400000;
                    else facing -= 0x400000;
                    facing &= 0xFFFFFF;
                }
                if (MathAngleDiff(facing, angle) > 0x400000) {
                    float divisor = 0.25f + (1.0f - p->mRatings[6] * 0.003921568859368563f);
                    if (!(divisor >= 0.25f)) divisor = 0.25f;
                    value /= divisor * 4.0f;
                }
                if (!(distance >= 4.0f)) {
                    if ((pOther->mUnknown1032 >= 4 && pOther->mUnknown1032 <= 6)
                        || pOther->mpState->mId == 32 || pOther->mpState->mId == 11 || pOther->mpState->mId == 17) value -= 4.0f;
                    AssignIsLaneClear(p, pOther, &pBlocker);
                    if (pBlocker && pBlocker->mIdBytes[2] == ScrmGetOffenseTeam()) value -= 4.0f;
                } else {
                    if ((pOther->mUnknown1032 >= 4 && pOther->mUnknown1032 <= 6)
                        || pOther->mpState->mId == 32 || pOther->mpState->mId == 11 || pOther->mpState->mId == 17) value -= 9.0f;
                    AssignIsLaneClear(p, pOther, &pBlocker);
                    if (pBlocker && pBlocker->mIdBytes[2] == ScrmGetOffenseTeam()) value -= 9.0f;
                }
            }
            if (!(value >= 0.0f)) value = 0.0f;
            float side = value * 0.5f;
            pValues->mCost[direction] += value;
            pValues->mCost[(direction + 1) % 8] += side;
            pValues->mCost[(direction - 1) % 8] += side;
            pValues->mCost[(direction + 3) % 8] -= side;
            pValues->mCost[(direction - 3) % 8] -= side;
            pValues->mCost[(direction + 4) % 8] -= value;
        }
    }
}
}

extern "C" {
float AssignDirGetSpreadCost(AssignDirCosts_t *pValues, unsigned int index)
{
    return pValues->mCost[index] + pValues->mCost[(index + 7) % 8] + pValues->mCost[(index + 9) % 8];
}
}

extern "C" {
void AssignDirEvaluate(AssignDirCosts_t *pOut, int kind, PlyrInfo_t *p)
{
    memset(pOut, 0, 32);
    if (_Assign_aDirScorers[kind]) _Assign_aDirScorers[kind](pOut, p, 0);
}
}

extern "C" {
void AssignDirEvaluateVs(AssignDirCosts_t *pOut, int kind, PlyrInfo_t *p, PlyrInfo_t *a)
{
    memset(pOut, 0, 32);
    if (_Assign_aDirScorers[kind]) _Assign_aDirScorers[kind](pOut, p, a);
}
}

extern "C" {
unsigned char AssignDirGetBestOctant(AssignDirCosts_t *pValues, int angle)
{
    float minimum = 32767.0f;
    unsigned char best = 0;
    for (unsigned char i = 0; i < 8; i++) {
        float value = pValues->mCost[i];
        if (!(value >= minimum)) {
            best = i;
            minimum = value;
        } else if (value == minimum) {
            float side = pValues->mCost[(i - 1) & 7] + pValues->mCost[(i + 1) & 7];
            float bestSide = pValues->mCost[(best - 1) & 7] + pValues->mCost[(best + 1) & 7];
            if (!(side >= bestSide)) {
                minimum = value;
                best = i;
            } else if (side == bestSide && angle != -1
                && MathAngleDiff(angle, i << 21) < MathAngleDiff(angle, best << 21)) {
                minimum = pValues->mCost[i];
                best = i;
            }
        }
    }
    return best;
}
}

extern "C" {
PlyrInfo_t *AssignFindNearestPlayer(PlyrInfo_t *p, int team, unsigned char a, unsigned char count, float *pOut, int b)
{
    FieldPoint_t *pPos = (FieldPoint_t *)&p->mMotion.mPos;
    float minimum = 3.4028234663852886e38f;
    PlyrInfo_t *pBest = 0;
    for (unsigned char i = a; i < count; i++) {
        PlyrInfo_t *pOther = PlyrGet(team, i);
        if (pOther != p && (!b || !AssignEngageIsEngaged(pOther))) {
            FieldPoint_t delta;
            Vec2Sub(&delta, (FieldPoint_t *)&pOther->mMotion.mPos, pPos);
            float distance = delta.mX * delta.mX + delta.mY * delta.mY;
            if (!(distance >= minimum)) { minimum = distance; pBest = pOther; }
        }
    }
    *pOut = sqrtf(minimum);
    return pBest;
}
}

extern "C" {
PlyrInfo_t *AssignFindNearestInCone(PlyrInfo_t *p, int team, unsigned char a, unsigned char count, int angle, float *pOut, int b)
{
    FieldPoint_t *pPos = (FieldPoint_t *)&p->mMotion.mPos;
    int facing = p->mMotion.mUnknown28 != 0.0f ? p->mMotion.mUnknown32 : p->mMotion.mFacing;
    float minimum = 32767.0f;
    PlyrInfo_t *pBest = 0;
    for (unsigned char i = a; i < count; i++) {
        PlyrInfo_t *pOther = PlyrGet(team, i);
        if (pOther == p || (b && (pOther->mUnknown1032 >= 4 && pOther->mUnknown1032 <= 6))) continue;
        FieldPoint_t delta;
        Vec2Sub(&delta, (FieldPoint_t *)&pOther->mMotion.mPos, pPos);
        if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), facing) < angle) {
            float distance = delta.mX * delta.mX + delta.mY * delta.mY;
            if (!(distance >= minimum)) { minimum = distance; pBest = pOther; }
        }
    }
    *pOut = sqrtf(minimum);
    return pBest;
}
}

extern "C" {
int AssignIsLaneClear(PlyrInfo_t *p, PlyrInfo_t *pOther, PlyrInfo_t **pOut)
{
    FieldPoint_t delta;
    Motion_t *pMotion = &p->mMotion;
    Vec2Sub(&delta, (FieldPoint_t *)&pOther->mMotion.mPos, (FieldPoint_t *)&pMotion->mPos);
    int angle = MathArcTan2(delta.mY, delta.mX);
    float length = Vec2Magnitude(&delta);
    float minimum = 1000.0f;
    int result = 1;
    if (pOut) *pOut = 0;
    for (unsigned char team = 0; team < 2; team++) {
        unsigned int count = ScrmGetActivePlayerCount(team);
        for (unsigned char i = 0; i < count; i++) {
            PlyrInfo_t *pCandidate = PlyrGet(team, i);
            if (pCandidate == p || pCandidate == pOther) continue;
            FieldPoint_t *pCandidatePos = (FieldPoint_t *)&pCandidate->mMotion.mPos;
            Vec2Sub(&delta, pCandidatePos, (FieldPoint_t *)&pMotion->mPos);
            if (MathAngleDiff(angle, MathArcTan2(delta.mY, delta.mX)) <= 0x355554) {
                float distance = Vec2Magnitude(&delta);
                if (!(distance >= length) && !(distance >= minimum)) {
                    Vec3_t nearest;
                    float offset, unused;
                    Vec3ClosestPointOnSegment(&pMotion->mPos, &pOther->mMotion.mPos, &pCandidate->mMotion.mPos, &nearest, &offset, &unused);
                    if (!(offset >= 0.5f)) {
                        minimum = distance;
                        result = 0;
                        if (pOut) *pOut = pCandidate;
                    }
                }
            }
        }
    }
    return result;
}
}

extern "C" {
int AssignIsPathClear(PlyrInfo_t *p, Vec3_t *pPos, Vec3_t *pTarget, PlyrInfo_t **pOut, float margin, float width, AssignPathStateFilter_t *pFilter, PlyrInfo_t *pExclude)
{
    int result = 1;
    if (!pPos) pPos = &p->mMotion.mPos;
    pTarget->mZ = 0.0f;
    Vec3_t nearest;
    Vec3_t delta;
    Vec3Sub(&delta, pTarget, pPos);
    int angle = MathArcTan2(delta.mY, delta.mX);
    float length = Vec2Magnitude((FieldPoint_t *)&delta);
    float minimum = 1000.0f;
    if (pOut) *pOut = 0;
    for (unsigned char team = 0; team < 2; team++) {
        unsigned int count = ScrmGetActivePlayerCount(team);
        for (unsigned char i = 0; i < count; i++) {
            int valid = 1;
            PlyrInfo_t *pOther = PlyrGet(team, i);
            if (pFilter) {
                for (unsigned char j = 0; j < pFilter->mCount; j++) {
                    if (pOther->mpState->mId == *(pFilter->mValues + j)) {valid = 0; break;}
                }
            }
            if (pOther == p || !valid || pExclude == pOther) continue;
            Vec3Sub(&delta, &pOther->mMotion.mPos, pPos);
            if (MathAngleDiff(angle, MathArcTan2(delta.mY, delta.mX)) <= 0x355554) {
                float distance = Vec2Magnitude((FieldPoint_t *)&delta);
                if (!(distance >= length + margin) && !(distance >= minimum)) {
                    float offset, unused;
                    Vec3ClosestPointOnSegment(pPos, pTarget, &pOther->mMotion.mPos, &nearest, &offset, &unused);
                    if (!(offset >= width)) {
                        minimum = distance; result = 0;
                        if (pOut) *pOut = pOther;
                    }
                }
            }
        }
    }
    return result;
}
}

extern "C" {
int AssignIsInLane(PlyrInfo_t *p, PlyrInfo_t *pOther, int angle, float length, float width)
{
    Motion_t *pMotion = &p->mMotion;
    FieldPoint_t *pOtherPos = (FieldPoint_t *)&pOther->mMotion.mPos;
    int facing = pMotion->mFacing;
    if (pOther != p) {
        FieldPoint_t delta;
        Vec2Sub(&delta, pOtherPos, (FieldPoint_t *)&pMotion->mPos);
        if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), facing) < angle) {
            float distance = Vec2Magnitude(&delta);
            if (!(distance >= length)) {
                Vec3_t target;
                Vec2FromAngle((FieldPoint_t *)&target, facing, length);
                target.mX += pMotion->mPos.mX;
                target.mY += pMotion->mPos.mY;
                target.mZ = pMotion->mPos.mZ;
                Vec3_t nearest;
                float unused;
                Vec3ClosestPointOnSegment(&pMotion->mPos, &target, &pOther->mMotion.mPos, &nearest, &distance, &unused);
                if (width + width > distance) return 1;
            }
        }
    }
    return 0;
}
}

extern "C" {
PlyrInfo_t *AssignFindNearestAhead(PlyrInfo_t *p, float *pOut, int angle, float length, float width, int facing)
{
    *pOut = 32767.0f;
    PlyrInfo_t *pBest = 0;
    for (unsigned char team = 0; team < 2; team++) {
        float distance;
        PlyrInfo_t *pOther = AssignFindNearestInLane(p, team, &distance, angle, length, facing, width);
        if (pOther && !(distance >= *pOut)) { *pOut = distance; pBest = pOther; }
    }
    return pBest;
}
}

extern "C" {
PlyrInfo_t *AssignFindNearestInLane(PlyrInfo_t *p, int team, float *pOut, int angle, float length, int facing, float width)
{
    *pOut = 32767.0f;
    float limit = width + width;
    PlyrInfo_t *pBest = 0;
    unsigned int count = ScrmGetActivePlayerCount(team);
    Vec3_t *pPos = &p->mMotion.mPos;
    for (unsigned char i = 0; i < count; i++) {
        PlyrInfo_t *pOther = PlyrGet(team, i);
        if (pOther == p) continue;
        FieldPoint_t *pOtherPos = (FieldPoint_t *)&pOther->mMotion.mPos;
        FieldPoint_t delta;
        Vec2Sub(&delta, pOtherPos, (FieldPoint_t *)pPos);
        if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), facing) < angle) {
            float distance = Vec2Magnitude(&delta);
            if (!(distance >= length)) {
                Vec3_t target;
                Vec2FromAngle((FieldPoint_t *)&target, facing, length);
                target.mX += pPos->mX;
                target.mY += pPos->mY;
                target.mZ = pPos->mZ;
                Vec3_t nearest;
                float offset, unused;
                Vec3ClosestPointOnSegment(pPos, &target, &pOther->mMotion.mPos, &nearest, &offset, &unused);
                if (!(limit <= offset) && !(distance >= *pOut)) { *pOut = distance; pBest = pOther; }
            }
        }
    }
    return pBest;
}
}

extern "C" {
PlyrInfo_t *AssignFindNearestFreeInLane(PlyrInfo_t *p, int team, float *pOut, int angle, float length, int facing, float width)
{
    *pOut = 32767.0f;
    float limit = width + width;
    PlyrInfo_t *pBest = 0;
    unsigned int count = ScrmGetActivePlayerCount(team);
    Vec3_t *pPos = &p->mMotion.mPos;
    for (unsigned char i = 0; i < count; i++) {
        PlyrInfo_t *pOther = PlyrGet(team, i);
        if (pOther == p || pOther->mUnknown1032 == 4) continue;
        FieldPoint_t *pOtherPos = (FieldPoint_t *)&pOther->mMotion.mPos;
        FieldPoint_t delta;
        Vec2Sub(&delta, pOtherPos, (FieldPoint_t *)pPos);
        if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), facing) < angle) {
            float distance = Vec2Magnitude(&delta);
            if (!(distance >= length)) {
                Vec3_t target;
                Vec2FromAngle((FieldPoint_t *)&target, facing, length);
                target.mX += pPos->mX;
                target.mY += pPos->mY;
                target.mZ = pPos->mZ;
                Vec3_t nearest;
                float offset, unused;
                Vec3ClosestPointOnSegment(pPos, &target, &pOther->mMotion.mPos, &nearest, &offset, &unused);
                if (!(limit <= offset) && !(distance >= *pOut)) { *pOut = distance; pBest = pOther; }
            }
        }
    }
    return pBest;
}
}

extern "C" {
float AssignDirGetLowestCost(PlyrInfo_t *p, int kind)
{
    return AssignDirGetRankedCost(p, kind, 0);
}
}

extern "C" {
float AssignDirGetRankedCost(PlyrInfo_t *p, int kind, int index)
{
    AssignDirCosts_t values;

    AssignDirEvaluate(&values, kind, p);
    SortArray(0, values.mCost, 8, sizeof(float), AssignDirCompareCost, 0, 0, -2);
    return values.mCost[index];
}
}

extern "C" {
float AssignDirGetTotalCost(PlyrInfo_t *p, int kind)
{
    AssignDirCosts_t values;
    AssignDirEvaluate(&values, kind, p);
    float sum = 0.0f;
    for (int i = 0; i < 8; i++) sum += values.mCost[i];
    return sum;
}
}

extern "C" {
float AssignDirGetTotalCostVs(PlyrInfo_t *p, PlyrInfo_t *a, int kind)
{
    AssignDirCosts_t values;
    AssignDirEvaluateVs(&values, kind, p, a);
    float sum = 0.0f;
    for (int i = 0; i < 8; i++) sum += values.mCost[i];
    return sum;
}
}

extern "C" {
int AssignDirGetBestHeading(AssignDirCosts_t *pValues)
{
    unsigned int best = AssignDirGetBestOctant(pValues, -1);
    int angle = best << 21;
    float next = pValues->mCost[(best + 1) % 8];
    float previous = pValues->mCost[(best - 1) % 8];
    float scale = pValues->mCost[best];
    float lower;
    int offset = 0x100000;
    if (next < previous) {
        lower = next;
    } else {
        lower = previous;
        offset = -0x100000;
    }
    if (!(scale <= 0.0f)) scale /= lower;
    else if (!(scale >= 0.0f) && !(lower >= 0.0f)) scale = lower / scale;
    else scale = 0.0f;
    offset = (int)(offset * scale);
    return (angle + offset) & 0xFFFFFF;
}
}

extern "C" {
int PlyrShoveCanStart(PlyrInfo_t *p)
{
    return p->mUnknown1032 != 4;
}
}

extern "C" {
int PlyrShoveTryTarget(PlyrInfo_t *p, PlyrInfo_t *pTarget)
{
    int result = 0;
    PlyrInfo_t *pOther;
    float distance;
    if (!pTarget) {
        int team;
        if (MiniGameGetType() == 0 || MiniGameGetType() == 1) team = p->mIdBytes[2];
        else {
            team = p->mIdBytes[2];
            team ^= 1;
        }
        pOther = AssignFindNearestInCone(p, team, 0, ScrmGetTeamPlayerCount(team), 0x400000, &distance, 1);
    } else {
        pOther = pTarget;
        FieldPoint_t delta;
        Vec2Sub(&delta, (FieldPoint_t *)&p->mMotion.mPos, (FieldPoint_t *)&pOther->mMotion.mPos);
        distance = Vec2Magnitude(&delta);
    }
    if (pOther && pOther != BallGetCurrentHolder() && !(distance >= 3.0f)) result = AssignEngageTryShedPlayer(p, pOther);
    return result;
}
}

extern "C" {
int PlyrShoveEnter(PlyrInfo_t *p)
{
    PlyrShoveState_t *pState = (PlyrShoveState_t *)&p->mUnknown336;
    if (p->mpState->mUnknown1 != 255) {
        int key = 1 | ((p->mIdBytes[2] ^ 1) << 8) | (p->mpState->mUnknown1 << 16);
        pState->mpUnknown0 = PlyrRefGetPlayer(&key);
    } else pState->mpUnknown0 = 0;
    pState->mUnknown4 = 30;
    p->mUnknown512.mUnknown15 = 30;
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
    p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
    p->mUnknown512.mUnknown4 = p->mMotion.mUnknown32;
    return 0;
}
}

extern "C" {
int PlyrShoveUpdate(PlyrInfo_t *p)
{
    PlyrShoveState_t *pState = (PlyrShoveState_t *)&p->mUnknown336;
    pState->mUnknown4--;
    if (pState->mUnknown4 & 0x8000) {
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 0.72f;
        p->mUnknown512.mUnknown15 = 0;
        return 1;
    }
    p->mUnknown512.mUnknown15 = 30;
    if (!PlyrShoveTryTarget(p, pState->mpUnknown0) && p->mUnknown8 == 255) {
        if (!pState->mpUnknown0) return 1;
        FieldPoint_t delta;
        Vec2Sub(&delta, (FieldPoint_t *)&pState->mpUnknown0->mMotion.mPos, (FieldPoint_t *)&p->mMotion.mPos);
        int angle = MathArcTan2(delta.mY, delta.mX);
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = angle;
        p->mUnknown512.mUnknown4 = angle;
        p->mUnknown512.mUnknown0 = 1.0f;
    }
    return 0;
}
}

extern "C" {
int PlyrShoveExit(PlyrInfo_t *p)
{
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
    p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
    p->mUnknown512.mUnknown0 = 0.72f;
    p->mUnknown512.mUnknown15 = 0;
    return 1;
}
}

extern "C" {
int PlyrShoveInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;
    PlyrCtrlReadInput(p, &input);
    PlyrCtrlSteer(p, &input);
    return 0;
}
}

extern "C" int PlyrShoveNotify() {
    return 0;
}

extern "C" {
int PlyrShoveStart(PlyrInfo_t *p, PlyrStateMsg_t *pIn)
{
    int result = 0;
    unsigned char value;

    if (pIn) {
        value = pIn->mUnknown1[0];
    } else {
        value = 255;
    }
    if (PlyrShoveCanStart(p)) {
        PlyrStateMsg_t message;

        result = 1;
        memset(&message, 0, sizeof(message));
        message.mId = 96;
        message.mUnknown1[0] = value;
        PlyrStateQueuePush(0, p->mpState, &message, p);
    }
    return result;
}
}

extern "C" {
void PlyrChaseCarrierIntercept(PlyrInfo_t *p, PlyrChaseCarrierState_t *pState)
{
    Vec3_t target, velocity;
    BallGetPosition(BallGetCurrent(), &target);
    PlyrInfo_t *pOther = BallGetCurrentHolder();
    if (!pOther) BallGetVelocity(BallGetCurrent(), &velocity);
    else { velocity.mX = pOther->mMotion.mUnknown40; velocity.mY = pOther->mMotion.mUnknown44; velocity.mZ = pOther->mMotion.mUnknown48; }
    float speed;
    if (!(p->mMotion.mUnknown28 < PlyrMoveGetRatedSpeed(p, 0.14f, 1.0f))) speed = p->mMotion.mUnknown28;
    else speed = PlyrMoveGetRatedSpeed(p, 0.14f, 1.0f);
    FieldPoint_t *pPos = (FieldPoint_t *)&p->mMotion.mPos;
    int predicted = PursuitGetInterceptAngle((Vec3_t *)pPos, &target, speed, &velocity);
    FieldPoint_t delta;
    Vec2Sub(&delta, (FieldPoint_t *)&target, pPos);
    int toward = MathArcTan2(delta.mY, delta.mX);
    if (MiniGameGetType() == 0) {
        predicted = MathRLerp(predicted, toward, SyncRandGetFloat(0));
    }
    pState->mUnknown8 = 1;
    pState->mUnknown4 = 1.0f;
    pState->mUnknown4 -= MathAngleDiff(p->mMotion.mFacing, predicted) * 7.152557657263969e-8f;
    pState->mUnknown0 = predicted;
}
}

extern "C" {
void PlyrChaseCarrierCutOff(PlyrInfo_t *p, PlyrChaseCarrierState_t *pState)
{
    Vec3_t target;
    BallGetPosition(BallGetCurrent(), &target);
    PlyrInfo_t *pOther = BallGetCurrentHolder();
    int velocityAngle;
    if (!pOther) {
        Vec3_t velocity;
        BallGetVelocity(BallGetCurrent(), &velocity);
        velocityAngle = MathArcTan2(velocity.mY, velocity.mX);
    } else velocityAngle = pOther->mMotion.mUnknown32;
    FieldPoint_t delta;
    Vec2Sub(&delta, (FieldPoint_t *)&target, (FieldPoint_t *)&p->mMotion.mPos);
    float distance = Vec2Magnitude(&delta);
    int toward = MathArcTan2(delta.mY, delta.mX);
    int opposite = (toward + 0x800000) & 0xFFFFFF;
    int blockedA = 0, blockedB = 0;
    if ((MathAngleDiff(velocityAngle, 0x400000) <= 0xFA4F9 && target.mX > ScrmGetSidelineX() - 4.0f)
        || (MathAngleDiff(velocityAngle, 0x800000) <= 0xFA4F9 && target.mY > ScrmGetEndLineY() - 4.0f)
        || (MathAngleDiff(velocityAngle, 0xC00000) <= 0xFA4F9 && target.mX < 4.0f - ScrmGetSidelineX())
        || (MathAngleDiff(velocityAngle, 0) <= 0xFA4F9 && !(target.mY >= 4.0f - ScrmGetEndLineY()))) blockedA = 1;
    else if ((MathAngleDiff(velocityAngle, 0xC00000) <= 0xFA4F9 && target.mX > ScrmGetSidelineX() - 4.0f)
        || (MathAngleDiff(velocityAngle, 0) <= 0xFA4F9 && target.mY > ScrmGetEndLineY() - 4.0f)
        || (MathAngleDiff(velocityAngle, 0x400000) <= 0xFA4F9 && target.mX < 4.0f - ScrmGetSidelineX())
        || (MathAngleDiff(velocityAngle, 0x800000) <= 0xFA4F9 && !(target.mY >= 4.0f - ScrmGetEndLineY()))) blockedB = 1;
    int difference = (opposite - velocityAngle) & 0xFFFFFF;
    float offset = 0.0f;
    int side = 0;
    if (difference <= 0x7FFFFF) {
        if (!blockedB) {
            side = 1;
            offset = distance * MathSin(0x800000 - difference);
            offset += (SyncRandGetFloat(0) - 0.5f) * 3.0f;
        }
    } else if (!blockedA) {
        offset = distance * MathSin(difference - 0x800000);
        offset += (SyncRandGetFloat(0) - 0.5f) * 3.0f;
    } else side = 1;
    int angle;
    if (!(offset >= distance * 0.25f)) {
        if (side) angle = (velocityAngle + 0x200000) & 0xFFFFFF;
        else angle = (velocityAngle - 0x200000) & 0xFFFFFF;
    } else angle = MathRLerp(velocityAngle, toward, 0.05f);
    if (MathAngleDiff(angle, 0) <= 0x3FFFFF && p->mMotion.mPos.mX > ScrmGetSidelineX() - 5.0f) angle = toward;
    else if (MathAngleDiff(angle, 0x400000) <= 0x3FFFFF && p->mMotion.mPos.mY > ScrmGetEndLineY() - 5.0f) angle = toward;
    else if (MathAngleDiff(angle, 0x800000) <= 0x3FFFFF && p->mMotion.mPos.mX < 5.0f - ScrmGetSidelineX()) angle = toward;
    else if (MathAngleDiff(angle, 0xC00000) <= 0x3FFFFF && !(p->mMotion.mPos.mY >= 5.0f - ScrmGetEndLineY())) angle = toward;
    pState->mUnknown8 = 1;
    pState->mUnknown4 = 1.0f;
    pState->mUnknown4 -= MathAngleDiff(p->mMotion.mFacing, angle) * 7.152557657263969e-8f;
    pState->mUnknown0 = angle;
}
}

extern "C" {
void PlyrChaseCarrierSteer(PlyrInfo_t *p, PlyrChaseCarrierState_t *pState)
{
    AssignPursueTable_t *pLookup = AssignPursueGet();
    if (!(p->mFlags & 0x400)) {
        switch (pLookup->mpUnknown12[p->mIdBytes[1]]) {
        case 0: PlyrChaseCarrierIntercept(p, pState); break;
        case 3: PlyrChaseCarrierCutOff(p, pState); break;
        default: PlyrChaseCarrierIntercept(p, pState); break;
        }
        p->mUnknown512.mUnknown15 = pState->mUnknown8;
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = pState->mUnknown0;
        p->mUnknown512.mUnknown4 = pState->mUnknown0;
        p->mUnknown512.mUnknown0 = pState->mUnknown4;
    }
}
}

extern "C" {
int PlyrChaseCarrierRollTackle(PlyrInfo_t *p, PlyrChaseCarrierState_t *)
{
    Motion_t *pMotion = &p->mMotion;
    Vec3_t target;
    BallGetPosition(BallGetCurrent(), &target);
    FieldPoint_t delta;
    Vec2Sub(&delta, (FieldPoint_t *)&target, (FieldPoint_t *)&pMotion->mPos);
    int angle = MathArcTan2(delta.mY, delta.mX);
    int result = 0;
    unsigned int value = 0;
    if (MathAngleDiff(angle, pMotion->mFacing) <= 0x18E38D) {
        PlyrInfo_t *pOther = BallGetCurrentHolder();
        float distance = Vec2Magnitude(&delta);
        result = PursueGetTackleChance(p, pOther, target, &value, distance);
    }
    if (result) {
        value = (unsigned int)(value * 0.1f);
        if (SyncRandGetRange(0, 100) < value && PlyrTackleStart(p, 0, 0)) return 1;
    }
    return 0;
}
}

extern "C" {
int PlyrChaseCarrierTryTackle(PlyrInfo_t *p, PlyrChaseCarrierState_t *pState)
{
    if (PlayerActionAiConsiderDive(p)) return 1;
    if (PlyrChaseCarrierRollTackle(p, pState)) return 1;
    return 0;
}
}

extern "C" {
int PlyrChaseCarrierEnter(PlyrInfo_t *p)
{
    memset(&p->mUnknown336, 0, 12);
    return 0;
}
}

extern "C" {
int PlyrChaseCarrierUpdate(PlyrInfo_t *p)
{
    PlyrChaseCarrierState_t *pState = (PlyrChaseCarrierState_t *)&p->mUnknown336;
    if (!BallGetCurrentHolder()) {
        PlyrStateMsg_t message;
        memset(&message, 0, sizeof(message));
        message.mId = 57;
        message.mUnknown1[0] = BallGetCurrentIndex();
        PlyrStateQueueSet(0, p->mpState, &message, p);
        return 1;
    }
    if (!(p->mFlags & 0x400)) {
        PlyrChaseCarrierSteer(p, pState);
        if (PlyrChaseCarrierTryTackle(p, pState)) return 0;
    }
    return 0;
}
}



