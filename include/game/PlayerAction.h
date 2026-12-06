/* Declarations shared by src/game/PlayerActionAnim.cpp and src/game/PlayerActionStates.cpp: the player,
   animation-table and state-block views and the callees of both files. */
#ifndef GAME_PLAYERACTION_H
#define GAME_PLAYERACTION_H

#include "engine/animseqncr.h"
#include "engine/animchan.h"
#include "game/AnimChanStartAnim.h"
#include "game/AnimMomentumActor.h"
#include "game/AnimStCalls.h"
#include "game/PlyrInfo.h"
#include "game/ScrmPlayResult.h"
#include "game/PlayerActionArmState.h"
#include "game/GameEventRecord.h"
#include "game/AssignBallRelease.h"
#include "game/AssignPassRecord.h"
#include "game/Ball.h"
#include "game/SyncRandGetRange.h"
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/AnimFileStateAnimList.h"

extern "C" {
extern float gPlyrMoveFwdSpeed;
extern float _PlayerActionAnim_fPitchMaxTargetCost;
extern unsigned char _PlayerActionAnim_uMaxFailedPitches;
extern unsigned char _PlayerActionAnim_uFailedPitchFlipChance;
int PlayerLocoGetLowerAnkle(PlyrInfo_t *p);
int PlayerLocoFindTableEntry(AnimFileStateAnimList_t *pTable, int value, int a, unsigned char b);
float AssignDirGetTotalCost(PlyrInfo_t *p, int value);
int GameSkillGetPitchThreshold(PlyrInfo_t *p);
PlyrInfo_t *PitchFindTarget(PlyrInfo_t *p, int value, FieldPoint_t *pOut);
int OptionRunCanPitchTo(PlyrInfo_t *p, FieldPoint_t *pPoint, PlyrInfo_t *pOther);
int PitchIsLaneClear(PlyrInfo_t *p, PlyrInfo_t *pOther, int value);
int ScrmGetOffenseTeam(void);
unsigned int GameSkillGetTeamLevel(int team);
unsigned char AssignPlayInfoGetPitchCount(int index);
void AssignPlayInfoAddPitch(int index);

int MathAngleDiff(int a, int b);
int MathArcTan2(float y, float x);
void Vec2Sub(void *pOut, void *pA, void *pB);
void PitchReleaseBall(PlyrInfo_t *p, Ball_t *pBall);
int PitchStartFromAction(PlyrInfo_t *p, int a);
int AssignIsBallHandActive(PlyrInfo_t *p);
int PitchIsReadyToRelease(PlyrInfo_t *p, Ball_t *pBall, float value);
int PlyrBallReleasePerform(PlyrInfo_t *p);
void PlyrRefSetPlayer(PlyrInfo_t *p, int *pRef);

float AnimSeqGetKeyTime(void *p, int flags);
float AnimSeqGetTime(AnimSeq_t *p);
int ScrmIsNotReplay(void);
int SyncTimeGetGameTime(void);
void PlayerActionAnimArmPitch(PlayerActionArmState_t *pRecord, PlyrInfo_t *p, Ball_t *pBall);
}

#include "game/AnimStStateData.h"
#include "game/Ball.h"
#include "game/PlayBookDb.h"
#include "game/GamePlayGetMode.h"

#include "game/PlyrInfo.h"
#include "game/PlaySet.h"

struct AnimFacingInfo_t {
    char mUnknown0[36];
    unsigned short mUnknown36;
    char mUnknown38[2];
    int mUnknown40;
};

struct AnimFacingEntry_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    AnimFacingInfo_t *mpUnknown4;
};

struct AnimFacingList_t {
    unsigned short mCount;
    char mUnknown2[2];
    AnimFacingEntry_t mEntries[1];
};

extern "C" {
extern float gPlyrMoveFwdSpeed;

void PlyrResetAnimKeys(PlyrInfo_t *p);
int GamebreakerGetSpeedFlag(unsigned char a);
void PlyrHandSetPoseFor(PlyrInfo_t *p, int a, int b, int c);
float PlyrSurfaceScaleSpeed(PlyrInfo_t *p, float value);
void PlyrTurnSetTarget(PlyrInfo_t *p, int a, int b, int c, float value);
void TurboFindPlayer(PlyrInfo_t *p, unsigned char *pOut, int a);
int PlayerMoveGetKind(PlyrInfo_t *p);
int PlayerActionAnimIsPassReady(PlyrInfo_t *p);
int AssignPlayHasSlots(void);
int AssignIsPlayType14(void);
int AssignIsPlayType2(void);
int PassIconsAreShown(void);
int PassIconsWereShown(void);
int MiniGameGetType(void);
void TutorialSetMoveDone(int index, int value);
PlayBookFormation_t *PlayBookGetFormation(int team);
float PlyrMoveGetRatedSpeed(PlyrInfo_t *p, float a, float b);
int ScrmTestPlayFlag(int bit);
void AnimSeqSetSpeed(void *p, float value);
int AnimStStartState(void *a, void *b, void *c, unsigned short d, float value, void *p);

void AnimStSetStateFlags(void *p, unsigned short key, unsigned short flags);
float MathInverse(float value);
int MathAngleDiff(int a, int b);
}

#include "game/PlyrInfo.h"
#include "game/PlayerActionAnimShiftPartner.h"
#include "game/PlyrCollideObject.h"
#include "game/AnimFileStateData.h"
#include "game/AnimStStateData.h"
#include "game/InGame.h"
#include "game/PlyrStateMsg.h"
#include "game/AnimFileStateAnimList.h"
#include "game/Ball.h"
#include "game/GamePlayGetMode.h"
#include "game/PlaySet.h"
#include "game/PlayBookGetPlay.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include <string.h>
#include "game/Vec3Magnitude.h"
#include "game/Vec2Add.h"
#include "game/Vec2Distance.h"
#include "game/SyncRandGetRange.h"
#include "game/AnimStCalls.h"
#include "engine/llquat.h"
#include "game/AnmsOutline.h"
#include <math.h>

struct AnimStTurnChannel_t {
    int mUnknown0;
};

/* Views of the AnimStGetStateData record, whose layout depends on the key. */
struct AnimStVariantClaim_t {
    unsigned int mUnknown0;
    char mUnknown4[12];
    unsigned char mUnknown16;
};

struct AnimStVariantData_t {
    int mUnknown0;
    int mUnknown4;
    unsigned char mUnknown8;
    unsigned char mUnknown9;
    unsigned short mUnknown10;
    unsigned char mUnknown12;
    unsigned char mUnknown13;
    short mUnknown14;
};

struct PlayerActionRollAlignRecord_t {
    unsigned char mUnknown0;
};

/* Views of the player block at +336, whose layout depends on the state. */
struct PlayerActionCharAnimTime_t {
    float mUnknown0;
    float mUnknown4;
};

struct PlayerActionDropBallState_t {
    float mUnknown0;
    int mUnknown4;
    unsigned char mUnknown8;
    unsigned char mUnknown9;
};

struct PlayerActionCatchExitState_t {
    char mUnknown0[2];
    unsigned short mUnknown2;
};

struct PlayerActionUserCatchState_t {
    unsigned char mUnknown0;
    char mUnknown1[6];
    unsigned char mUnknown7;
    char mUnknown8[8];
    unsigned char mUnknown16;
    char mUnknown17[11];
    unsigned char mUnknown28;
};

struct PlayerActionDiveUpdateState_t {
    char mUnknown0[6];
    unsigned char mUnknown6;
    char mUnknown7[1];
    unsigned char mUnknown8;
    char mUnknown9[3];
    int mUnknown12;
};

struct PlayerActionRollAlignState_t {
    char mUnknown0[24];
    unsigned char mUnknown24;
    char mUnknown25[5];
    unsigned short mUnknown30;
};

struct PlayerActionDiveState_t {
    int mUnknown0;
    unsigned char mUnknown4;
    unsigned char mUnknown5;
    unsigned char mUnknown6;
    unsigned char mUnknown7;
    unsigned char mUnknown8;
    char mUnknown9[3];
    int mUnknown12;
};

extern "C" {
void PlayerActionAnimStartVariant(AnimFileStateAnimList_t *pTable, PlyrInfo_t *p, unsigned short key, void *pA, void *pB,
                 PlyrInfo_t *pOther, AnimStVariantData_t *pRecord, int mask);
int PlayerLocoFindSampleIndex(AnimFileStateData_t *pObject, float value);
float PlayerLocoUpdateBlendWeights(int index, void *pA, AnimFileStateData_t *pObject, int b, float value);
void CatchResetHeightBoost(PlyrInfo_t *p);
int CelebrationBlockIsActive(int a);
float CelebrationBlockGetTimeLeft(int a);
void PlyrResetAnimKeys(PlyrInfo_t *p);
void PlyrGetBallHoldTransform(PlyrInfo_t *p, Vec3_t *pPos, float *pRot);
void PlyrTrackRelease(PlyrInfo_t *p, int *pRecord, int a);
void PlyrTrackStopLook(PlyrInfo_t *p);
int PlyrTrackUpdateLook(PlyrInfo_t *p);
void GamebreakerOnEvent(int event, int team, PlyrInfo_t *p);
void GameTipTrigger(int event, int team, PlyrInfo_t *p);
void PlayerActionDropBallRelease(PlyrInfo_t *p, PlayerActionDropBallState_t *pBlock, int a);
void PlayerActionDropBallStart(PlyrInfo_t *p, PlayerActionDropBallState_t *pBlock);
void PlayerActionDropBallLetGo(PlyrInfo_t *p, PlayerActionDropBallState_t *pBlock);
void PlayerActionDropBallWait(PlyrInfo_t *p, PlayerActionDropBallState_t *pBlock);
int PlyrTackleContest(PlyrInfo_t *p, int *pValue);
void PlyrStateQueuePush(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
void PlyrStateQueueReplaceHead(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
unsigned int AssignEngageSysGetFrames(void);
int AssignGetPursuitHeading(Motion_t *pA, float e, Motion_t *pB, float *pC, float f, int d, float g);
int MiniGameGetType(void);
PlayBookFormation_t *PlayBookGetFormation(int team);
void PossReleaseBall(PlyrInfo_t *p);
int ScrmGetOffenseTeam(void);
int MathArcTan(float value);
int MathAngleDiff(int a, int b);
void Vec2Normalize(Vec3_t *pOut, Vec3_t *p);
void Vec2Scale(void *pOut, void *p, float scale);
void Vec2Sub(void *pOut, void *pA, void *pB);
float Vec3DistanceSqrToSegment(Vec3_t *pA, Vec3_t *pB, Vec3_t *pC);
}

extern float gPlyrMoveFwdSpeed;

#include "game/ScrmGetBallSpot.h"
#include "game/PostPlayPhase.h"
#include "game/GamePhase.h"

struct PlayerActionCharAnimState_t {
    float mUnknown0, mUnknown4;
    unsigned char mUnknown8, mUnknown9, mUnknown10, mUnknown11, mUnknown12, mUnknown13;
};
extern "C" {
float ScrmGetGoalLineY(void);
FieldPoint_t ScrmGetTeamSetupSpot(int team);
int MathArcTan2(float y, float x);
void PlyrClearPendingMsg(PlyrInfo_t *p, int a);
void PlyrObjsSetDrawFlag(int a);
int FELoopIsMainFEActive(void);
int PlyrTryQueueMsg62(PlyrInfo_t *p, int a, short b);
void AnimStCutToCurrentState(void *pA, void *pB, void *pC, PlyrInfo_t *p);
void BallLaunchWithVelocity(Ball_t *pBall, Vec3_t *pVelocity, int mode, float spin, float rate);
PlyrInfo_t *AssignFindNearestAhead(PlyrInfo_t *p, float *pOut, int angle, float a, float b, int facing);
void GameSkillAdjustDiveChance(PlyrInfo_t *p, float *pChance, float *pAngle);
int ScrmGetSnapOffense(void);
float SyncRandGetFloat(int a);
int PlayerActionCharAnimLoad(PlyrInfo_t *p, float *pValue);
int PostPlayIsReplayAllowed(PostPlayPhase *p);
}

struct AnimStTurnInPlaceData_t { int mUnknown0, mUnknown4; };
struct AnimTurnInfo_t {
    char mUnknown0[4];
    unsigned char mUnknown4[4];
    int mUnknown8, mUnknown12, mUnknown16, mUnknown20;
    float mUnknown24;
};
struct AnimAlignState_t {
    float mUnknown0;
    Vec2_t mUnknown4, mUnknownC;
    int mUnknown14;
    int mUnknown18;
    unsigned char mUnknown1C, mUnknown1D, mUnknown1E, mUnknown1F;
    AnimMomentum_t mUnknown20;
    int mUnknown38;
    unsigned char mUnknown3C, mUnknown3D;
    signed char mUnknown3E, mUnknown3F;
};
struct AnimAlignCommand_t {
    Vec2_t mUnknown0;
    char mUnknown8[4];
    Vec2_t mUnknownC;
    char mUnknown14[4];
    float mUnknown18;
};
struct PlyrAlignAnchor_t {
    int mUnknown0;
    Vec2_t mUnknown4;
    char mUnknownC[6];
    unsigned char mUnknown12;
    char mUnknown13[1];
    Vec2_t mUnknown14;
    int mUnknown1C;
};
extern "C" {
void AnimSeqSetSpeed(void *p, float value);
float MathInverse(float value);
void Vec2Rotate(void *pOut, void *p, int angle);
}
extern float _PlayerActionAnim_fAlignStepScale;

#include "game/LocoBlendSet.h"
#include "game/FEPlyrModel.h"
struct AnimStTurnData_t {
    int mUnknown0, mUnknown4;
    unsigned char mUnknown8, mUnknown9, mUnknown10;
};
struct AnimStSpeedBlendData_t {
    char mUnknown0[4];
    float mUnknown4;
    char mUnknown8[4];
    int mUnknown12;
    signed char mUnknown16;
};
extern "C" {
AnimFileStateData_t *AnimFileGetStateData(unsigned short key, unsigned short id);
int AnimChanStartCopy(void *pA, AnimChannel_t *pEntries, AnimChannel_t *pEntry);
void AnimChanSwitchAnim(void *pA, AnimChannel_t *pEntries, int index, unsigned short a, int b, unsigned short key, PlyrInfo_t *p);
void PlayerLocoStartBlendPair(LocoBlendSet_t *pObject, AnimStStateData_t *pBlock, PlyrInfo_t *p, int a, int index, int key, FEPlyrModel_t *pA, AnimChannel_t *pEntries);
void PlayerLocoSwitchBlendPair(LocoBlendSet_t *pObject, AnimStStateData_t *pBlock, PlyrInfo_t *p, int a, int index, unsigned short key, void *pA, AnimChannel_t *pEntries, unsigned char flag);
void PlayerLocoSetFadeFraction(AnimStStateData_t *p, float a, float b);
void PlayerLocoFadeOldPair(AnimStStateData_t *p, void *pA, AnimChannel_t *pEntries);
}

extern "C" {
int ScrmGetDown(void);
int ScrmIsNotReplay(void);
int ScrmGetDefenseTeam(void);
}
struct AnimStReactionData_t {
    unsigned short mUnknown0, mUnknown2, mUnknown4;
    unsigned char mUnknown6;
};

#include "game/PlyrCtrlInput.h"
#include "game/AudmonEvent.h"
struct Item_800E0694 {
    char mUnknown0[4];
    unsigned char mUnknown4;
};
struct PlayerActionCatchState_t {
    unsigned short mUnknown0, mUnknown2;
    Vec3_t mUnknown4;
    unsigned int mUnknown16;
    int mUnknown20, mUnknown24;
    unsigned char mUnknown28, mUnknown29;
};
extern "C" {
Item_800E0694 *CatchAnimGetRecord(int handle);
void CatchStartAnim(PlyrInfo_t *p, int handle, int index);
void PlayResultSetEventBit(int a);
void CatchAnimUnpackHandle(unsigned char a, unsigned char b, void *pKind, int *pHandle);
float CatchAnimGetTime(int handle);
int CatchAnimGetType(int handle);
void PlyrOverlayAnimNotify(PlyrInfo_t *p, int a, int b);
void PlayerMoveBegin(PlyrInfo_t *p, int a, int b);
void PlyrCtrlFlagCarrierInput(PlyrInfo_t *p);
int CatchIsInCatchAnim(PlyrInfo_t *p);
unsigned char *PlyrTrackStartHead(PlyrInfo_t *p, void (*callback)(int, Vec3_t *, unsigned char *), int a, int b);
void PlyrPoseDelayBlink(ObjModel_t *p);
int PlyrSurfaceTrySlip(PlyrInfo_t *p);
}
extern unsigned char _PlayerAction_uCatchSureRating;
extern unsigned int _PlayerAction_uCatchRatingScale;
extern int _PlayerAction_iCatchDropRange;
extern float _PlayerAction_fCatchDropSplit;

#include "game/AssignPlayInfo.h"
struct PlayerActionAlignDefState_t {
    unsigned char mUnknown0, mUnknown1;
    char mUnknown2[2];
    FieldPoint_t mUnknown4, mUnknown12;
    unsigned short mUnknown20;
    unsigned char mGoalFound[2];
    unsigned char mUnknown24;
    char mUnknown25[11];
    PlyrInfo_t *mpUnknown36;
    FieldPoint_t mUnknown40;
    char mUnknown48[1];
    unsigned char mUnknown49;
    char mUnknown50[28];
    unsigned char mUnknown78;
};
struct PlayerActionLaneRecord_t { char mUnknown0[4]; unsigned char mUnknown4, mUnknown5, mUnknown6; };
struct Record_80168EBC { char mUnknown0[48]; unsigned char mUnknown48; };
extern "C" {
AssignPlayCover_t *AssignPlayInfoGetCover(void);
Record_80168EBC *PlayBookGetTeam(int team);
float ScrmGetSidelineX(void);
float ScrmGetEndLineY(void);
int DefCoverIsMatchupMan(PlyrInfo_t *p);
int PlayMotionGetSelectedRef(void);
int PlayMotionIsActive(void);
void AssignGetLineUpSpot(PlyrInfo_t *p, FieldPoint_t *pOut);
int DefCoverIsAlignHeld(void);
int ScrmOffenseAnyPlaced(void);
void PlyrAlignGetCallTarget(PlyrInfo_t *p, FieldPoint_t *pOut);
void Vec2FromAngle(FieldPoint_t *pOut, int angle, float magnitude);
void PlyrAlignAvoidTeammates(PlyrInfo_t *p, FieldPoint_t *pPoint);
int PlayerPathIsLaneClear(PlyrInfo_t *p, FieldPoint_t *pPoint);
}

#include "game/PlyrContactCommand.h"
struct AnimAlignNode_t { unsigned short mUnknown0; unsigned char mUnknown2; char mUnknown3[17]; };
#include "game/AnmsSeqPlayer.h"
struct AnmsSceneAttachment_t { Vec3_t mPos; QuatEulerAngles_t mAngles; int mFrame; };
struct PlayerActionCharView_t {
    int mUnknown0, mUnknown4; unsigned int mFlags;
    char mUnknown12[8]; struct Flags { char mUnknown0[12]; unsigned int mUnknown12; } *mpUnknown20;
    char mUnknown24[92]; Ball_t *mpBall[1];
};
extern "C" {
float AnimSequencerGetTicksPerSecond(void);
AnmsSceneAttachment_t *AnmsGetSceneAttachments(unsigned short);
int AnmsIsScenePaused(unsigned short);
void AnmsStopCamShot(unsigned short);
int AnimFileGetSlotFromFileNum(int objectType, int fileNum);
void *AnimFileGetPtrFromSlot(unsigned int);
AnimScript_t *AnimFileGetAnimation(void *, int);
int AnimSeqHasOpcode(AnimSeq_t *, AnimScript_t *, unsigned short);
int AnimChanIsMirrored(AnimChannel_t *);
void AnimChanSetMirrored(AnimChannel_t *, int);
void PlyrBallHandSet(PlyrInfo_t *, int);
unsigned int AnimFileGetSiblingSlot(unsigned int, int);
int AnimFileGetStateQueryIndex(int state, unsigned int slot);
}
extern "C" int BallStateGet(Ball_t *, int);
extern "C" void PlyrHandSetPoseByKey(PlyrInfo_t *, int, int, int);
extern "C" void ScrmPlayerToHuddle(PlyrInfo_t *);
extern float gFrameTimeScale;

struct AnimAlignNodeTable_t { char mUnknown0[4]; unsigned short mCount; char mUnknown6[2]; AnimAlignNode_t mEntries[1]; };
extern "C" {
AnimFileStateAnimList_t *AnimStGetStateAnimList(unsigned short, unsigned short);
void PlyrContactNodeToWorld(AnimAlignNode_t *, Vec2_t *, int *, PlyrInfo_t *, int);
void AnimMomentumInit(AnimMomentum_t *, PlyrInfo_t *, int);
void AnimMomentumUpdate(AnimMomentum_t *, PlyrInfo_t *);
void AnimMomentumUpdateLinked(AnimMomentum_t *, PlyrInfo_t *);
float PlyrHitGetPowerRatio(PlyrInfo_t *, PlyrInfo_t *);
int PlyrContactStartEngage(PlyrInfo_t *, unsigned short, unsigned char);
void PlayerActionAnimUpdatePairAlign(PlyrInfo_t *, AnimAlignState_t *);
}

extern "C" int ScrmIsFieldFlipped(void);

extern "C" int ScrmIsFieldFlipped(void);
extern "C" void *BigObjFindNearestOfType(Vec3_t *, int, float *);
extern "C" void HotspotFrameTouch(void *, PlyrInfo_t *);

extern "C" int DefCoverIsLinebackerMatchup(PlyrInfo_t *);
extern "C" int DefCoverGetLinebackerSet(void);
extern "C" void PlayAlignGetSetName(int);
extern "C" float Vec2Magnitude(void *);

extern "C" int PlayerActionAnimSetTurnAngle(PlyrInfo_t *p, AnimStTurnChannel_t *pRecord);
extern "C" float PlayerActionAnimGetSignedSpeed(AnimFileStateData_t *pObject, PlyrInfo_t *p);
extern "C" int PlayerActionAnimFindSpeedSample(AnimFileStateData_t *pObject, PlyrInfo_t *p);
extern "C" float PlayerActionAnimUpdateSpeedBlend(AnimFileStateData_t *pObject, PlyrInfo_t *p, int index, void *pA, int b);
extern "C" int PlayerActionAnimTurnPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode);
extern "C" int PlayerActionAnimSpeedBlendPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode);
extern "C" int PlayerActionAnimScoreReaction(PlyrInfo_t *p, unsigned char *pInfo);
extern "C" int PlayerActionAnimReactionPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode);
extern "C" int PlayerActionAnimIsReactionAlt(PlyrInfo_t *p);
extern "C" int PlayerActionAnimGetReactionKind(PlyrInfo_t *p);
extern "C" int PlayerActionAnimDepthPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, void *pB, PlyrInfo_t *p, unsigned int mode);
extern "C" int PlayerActionAnimIsVariantFree(PlyrInfo_t *p, int value, unsigned short key);
extern "C" int PlayerActionAnimVariantAllowed(void *p, int value);
extern "C" int PlayerActionAnimGetIdleMask(PlyrInfo_t *p);
extern "C" void PlayerActionAnimLoadVariantList(AnimFileStateAnimList_t *pTable, unsigned short a, unsigned char value);
extern "C" void PlayerActionAnimStartVariant(AnimFileStateAnimList_t *pTable, PlyrInfo_t *p, unsigned short key, void *pA, void *pB,
                            PlyrInfo_t *pOther, AnimStVariantData_t *pRecord, int mask);
extern "C" void PlayerActionAnimApplyVariantFlag(PlyrInfo_t *p, AnimStVariantData_t *pRecord);
extern "C" int PlayerActionAnimIdlePhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, void *pB, PlyrInfo_t *p, unsigned int mode);
extern "C" void PlayerActionAnimSetTurnKeys(PlyrInfo_t *p);
extern "C" int PlayerActionAnimKeysMatch(unsigned char *pA, unsigned char *pB);
extern "C" unsigned short PlayerActionAnimFindTurnEntry(AnimFileStateAnimList_t *pTable, PlyrInfo_t *p, unsigned short key, int *pAngle, float *pTime, float *pRate);
extern "C" int PlayerActionAnimTurnInPlacePhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode);
extern "C" int PlayerActionAnimIsFlaggedKey(unsigned int id);
extern "C" void PlayerActionAnimSetupAlign(AnimAlignState_t *pBlock, PlyrInfo_t *p, AnimAlignCommand_t *pCommand);
extern "C" void PlayerActionAnimFindAlignTarget(PlyrInfo_t *p, AnimAlignState_t *pBlock, int id);
extern "C" void PlayerActionAnimBlendAlign(PlyrInfo_t *p, AnimAlignState_t *pBlock);
extern "C" void PlayerActionAnimBuildAlignCommand(PlyrInfo_t *p, AnimAlignState_t *pBlock, int key, void *pData, int angle, AnimAlignNode_t *pRecord);
extern "C" void PlayerActionAnimUpdatePairAlign(PlyrInfo_t *p, AnimAlignState_t *pBlock);
extern "C" void PlayerActionAnimShiftPartner(PlyrInfo_t *p, FieldPoint_t offset, int angle, int key);
extern "C" int PlayerActionAnimGenericPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pData, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode);
extern "C" void PlayerActionAnimMirrorAlign(PlyrInfo_t *p, AnimStStateData_t *pRecord);
extern "C" int PlayerActionTakeFlag1000(PlyrInfo_t *p);
extern "C" void PlayerActionGetJointPose(PlyrInfo_t *p, int joint, Vec3_t *pPos, QuatEulerAngles_t *pAngles);
extern "C" void PlayerActionMoveBall(Ball_t *pBall, Vec3_t *pPos, int *pAngles);
extern "C" void PlayerActionCharAnimUpdateAttachments(PlyrInfo_t *p, AnmsCharacter_t *pCharacter, AnmsSceneAttachment_t *pAttachments, AnmsSeqPlayer_t *pFrame, int index, unsigned int frame);
extern "C" void PlayerActionCharAnimNotify(PlyrInfo_t *p, void *pRecord, unsigned int value);
extern "C" int PlayerActionCharAnimLoad(PlyrInfo_t *p, float *pValue);
extern "C" void PlayerActionCharAnimEnter(PlyrInfo_t *p);
extern "C" int PlayerActionCharAnimExit(PlyrInfo_t *p);
extern "C" int PlayerActionCharAnimUpdate(PlyrInfo_t *p);
extern "C" int PlayerActionCharAnimGetTime(PlyrInfo_t *p, float *pA, float *pB);
extern "C" void PlayerActionDropBallRelease(PlyrInfo_t *p, PlayerActionDropBallState_t *pBlock, int a);
extern "C" void PlayerActionDropBallPickVariant(PlyrInfo_t *p, PlayerActionDropBallState_t *pBlock);
extern "C" float PlayerActionDropBallGetSpeed(PlyrInfo_t *p);
extern "C" void PlayerActionDropBallStart(PlyrInfo_t *p, PlayerActionDropBallState_t *pBlock);
extern "C" void PlayerActionDropBallLetGo(PlyrInfo_t *p, PlayerActionDropBallState_t *pBlock);
extern "C" void PlayerActionDropBallWait(PlyrInfo_t *p, PlayerActionDropBallState_t *pBlock);
extern "C" int PlayerActionDropBallEnter(PlyrInfo_t *p);
extern "C" int PlayerActionDropBallUpdate(PlyrInfo_t *p);
extern "C" int PlayerActionDropBallExit(PlyrInfo_t *p);
extern "C" void PlayerActionCatchResolve(PlyrInfo_t *p, int handle, int index);
extern "C" void PlayerActionCatchGetBallPos(int a, Vec3_t *pOut, unsigned char *pIndex);
extern "C" int PlayerActionCatchEnter(PlyrInfo_t *p);
extern "C" int PlayerActionCatchUpdate(PlyrInfo_t *p);
extern "C" int PlayerActionCatchExit(PlyrInfo_t *p);
extern "C" int PlayerActionIsUserCatch(PlyrInfo_t *p);
extern "C" int PlayerActionIsCatchBlocked(PlyrInfo_t *p);
extern "C" int PlayerActionSegmentsCross(Vec3_t *p, Vec3_t *pA, Vec3_t *pB, Vec3_t *pC);
extern "C" int PlayerActionRunCrossesLine(PlyrInfo_t *p, Vec3_t *pTarget);
extern "C" int PlayerActionIsShallowPath(PlyrInfo_t *p);
extern "C" int PlayerActionGetInterceptHeading(PlyrInfo_t *p, PlyrInfo_t *pOther);
extern "C" int PlayerActionCanDive(PlyrInfo_t *p);
extern "C" int PlayerActionTryDive(PlyrInfo_t *p);
extern "C" int PlayerActionDiveEnter(PlyrInfo_t *p);
extern "C" int PlayerActionDiveUpdate(PlyrInfo_t *p);
extern "C" int PlayerActionDiveExit(PlyrInfo_t *p);
extern "C" int PlayerActionDiveIsActive(PlyrInfo_t *p);
extern "C" int PlayerActionAiConsiderDive(PlyrInfo_t *p);
extern "C" int PlayerActionRollAlignChange(PlyrInfo_t *p);
extern "C" int PlayerActionIsNearLine(PlyrInfo_t *p);
extern "C" void PlayerActionAlignDefender(PlyrInfo_t *p);
extern "C" void PlayerActionGetAlignSpot(PlyrInfo_t *p, FieldPoint_t *pOut, int *pAngle);
extern "C" int PlayerActionFindGap(PlyrInfo_t *p, int count, float *pValues, float direction, float target, float *pOut);
extern "C" void PlayerActionPickLaneTarget(PlyrInfo_t *p);
extern "C" int PlayerActionIsFacingPoint(PlyrInfo_t *p, FieldPoint_t *pPoint);

#endif
