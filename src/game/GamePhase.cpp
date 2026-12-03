// GamePhase.cpp: the game's phase machinery (the phase objects its static initializer 0x800CF100
// creates and the phase table's enter, update and exit hooks at the end) and the one compiled
// object of the game's on-field code, split here into 54 source files by subsystem: player
// animation, catching, defensive AI, the game phases, Gamebreaker, contact and the turbo meters.
// The files are #included below in address order. This file keeps what they share: the
// declarations, the data defined before the first of them, the static initializer's objects and
// the phase-table wrappers at the end.
#include "engine/EvMonDesc.h"
#include "game/StyleTracker.h"
#include "game/StepSeq.h"
#include "game/StadiumState.h"
#include "game/PlayResultState.h"
#include "game/PlyrContactCommand.h"
#include "game/LevelWallInfo.h"
#include "game/LevelData.h"
#include "game/PlyrCollide.h"
#include "game/Object_800EA284.h"
#include "game/ScrmPlayResult.h"
#include "game/Vec2Distance.h"
#include "game/TurboState.h"
#include "game/AnimStStateData.h"
#include "game/GamePlayState.h"
#include "game/GamebreakerTeamState.h"
#include "game/GamebreakerSceneState.h"
#include "game/AnmsSceneParams.h"
#include "game/Frame_800DF7CC.h"
#include "game/StoryEvents.h"
#include <string.h>
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/GameClockGetTimerValue.h"
#include "game/bitstream.h"
#include "engine/vptmanager.h"
#include "engine/animchan.h"
#include "game/GameCamera.h"
#include "game/CamInterp.h"
#include "game/MiniGameC.h"
#include "game/PenaltyEvent.h"
#include "game/PenaltyState.h"
#include "game/Entry_80219044.h"
#include "game/QuarterEndPhase.h"
#include "game/FELoop.h"
#include "game/InGame.h"
#include "game/PlyrCtrlInput.h"
#include "game/GameModules.h"
#include "game/PlyrStateMsg.h"
#include "game/PlyrInfo.h"
#include "game/PlyrObj.h"
#include "game/BigObj.h"
#include "game/PlayerCursor.h"
#include "game/PlyrContactQuery.h"
#include "game/ReplayShotList.h"
#include "game/GameEventRecord.h"
#include "game/PlyrDbRatings.h"
#include "game/PlayCallState.h"
#include "game/PlayMotionState.h"
#include "game/AnimFileStateAnimList.h"
#include "game/PlayBookTeam.h"
#include "game/Replay.h"
#include "game/BigObjInst.h"
#include "game/ReplayEvent.h"
#include "game/FeatAwards.h"
#include "game/StevTable.h"
#include "game/StoryTournament.h"
#include "game/GameModeType.h"
#include "game/PauseMenu.h"
#include "game/AudmonEvent.h"
#include "game/AssignPassRecord.h"
#include "game/Ball.h"
#include "game/GamePhase.h"
#include "game/PreSnapPhase.h"
#include "game/PostPlayPhase.h"
#include "game/PreGamePhase.h"
#include "game/GameEndPhase.h"
#include "game/PlayCallPhase.h"
#include "game/DefPred.h"
#include "game/LivePlayPhase.h"
#include "game/GameOptions.h"
#include "game/PlayBookDb.h"
#include "game/AnimPlayback.h"
#include "game/GamePlayGetMode.h"
#include "game/AssignBallRelease.h"
#include "game/PlyrLineUpState.h"
#include "game/AnimFileSlotData.h"
#include "game/Challenge.h"
#include "game/PlayBookGetPlay.h"
#include "game/ScrmGetBallSpot.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/ScreenTransition.h"
#include "game/PlyrStateQueueFind.h"
#include "game/PlaySet.h"
#include "engine/dslist.h"
#include "engine/MemAlloc.h"
#include "engine/llquat.h"
#include "game/Item_80097440.h"
#include "game/ResOpenDevice.h"
#include "game/ResLoad.h"
#include "game/LevelSurface.h"
#include "game/UISProcessHint.h"
#include "game/SyncRandGetRange.h"
#include "game/UISLoadScreen.h"
#include "game/Vec3Magnitude.h"
#include "game/TDbCompilePerformOp.h"
#include "game/SyncStateRegister.h"
#include "game/PadInput.h"
#include "game/AnmsOutline.h"
#include "game/PlayAlign.h"
#include "game/EnvFogSettings.h"
#include "game/PreSnapState.h"
#include "game/DbCursor.h"
#include "game/PlyrOverlayAnim.h"
#include "game/PlyrSlot.h"
#include "engine/viewport.h"
#include "game/PlyrContactRecord.h"
#include "game/AnimStCalls.h"
#include "game/AnimFileFormat.h"
#include "engine/animfileconfig.h"
#include "game/ParticleSys.h"
#include "engine/AnimSeqCamSample.h"
#include "engine/llmatrix.h"
#include "engine/AnimChannel.h"
#include "engine/vec.h"
#include <math.h>
#include "game/AnimChanStartAnim.h"
#include "game/AssignIsPathClear.h"
#include "game/AssignPursueTable.h"
#include "game/AnimFrameHeader.h"
#include "game/PenaltySituation.h"
#include "game/Vec2Add.h"
#include "game/PlyrNameTag.h"
#include "game/fn_801F40F4.h"
#include "game/GameInfo.h"
#include "game/Block_800DE3B0.h"

/* Two 8-byte records whose word +4 AnimPlaybackStop decrements. */
struct AnimPlaybackSlot_t {
    int mUnknown0;
    int mUnknown4;
};

struct TimedSlot_t;
/* The record array and its count, set by TimedSlotsInit. */
struct TimedSlotPool_t {
    TimedSlot_t *mpRecords;
    unsigned char mCount;
};

/* .sbss words at 0x803EC94C: a player pointer followed by two bytes. */
struct HandoffCamState_t {
    PlyrInfo_t *mpUnknown0;
    unsigned char mUnknown4;
    unsigned char mUnknown5;
};

struct AnimFrameKeys_t;
struct PlyrIKPool_t;
struct PreGameState_t;

/* The unit's uninitialized objects after the static-init ones, declared here first and in address
   order: ProDG emits uninitialized globals in the order of their first declaration, and the target
   holds them in this order (.sbss 0x803EC91C-0x803EC99C, .bss 0x8030C0B4-0x803192BC; evidence.tsv
   data rows). Defined after _Turbo_fCooldownFrames at the end of the file. */
extern void *_PlayerAnim_pFrameCache;
extern void *_PlayerAnim_pBigObjFrameCache;
extern AnmsState_t *_Anms_pState;
extern ScrmPlayResult_t *_Anms_pPlayResult;
extern Block_80099630 *_Catch_pState;
extern TimedSlotPool_t gTimedSlots;
extern void *_PlyrOverlayAnim_pFile;
extern int _PlyrOverlayAnim_iAnimSlot;
extern int _PlyrOverlayAnim_iAnimIndex;
extern AnimFrameKeys_t *_PlyrOverlayAnim_pKeys;
extern int _PlyrOverlayAnim_bActive;
extern HandoffCamState_t _HandoffCam_sState;
extern GamebreakerTeamState_t *_Gamebreaker_apTeamState[2];
extern int _Gamebreaker_iCinemaScene;
extern char *_GameEnd_pSceneBuffer;
extern char *_GameEnd_apSceneBuffers[2];
extern int _GameTip_iCheckCount;
extern int _GameTip_iHumanSnapRun;
extern int _ResHold_iHeap;
extern PlyrIKPool_t *_PlyrIK_pPool;
extern PlyrIKLimit_t *_PlyrIK_pLimits;
extern int _PlyrIK_iLimitsPerSet;
extern int _PlyrIK_aiUnused[2];
extern PreGameState_t *_PreGame_pState;
extern int _PreGame_apSceneBuffers[2];
extern int _PreGame_iUnused;

extern Vec3_t _Anms_avOutline[10];
extern float _Anms_afSavedScales[14];
extern AnimSeqDynSlot_t _AnimSeq_aDynSlots[2];
extern AnmsSceneParams_t _Anms_sPreviewParams;
extern int _Anms_aiPinnedPlayers[14];
extern AnimPlaybackSlot_t _AnimPlayback_aSlots[2];
extern Record_80097518 _CatchAnim_aStateLists[3];
extern Entry_80219044 _Celebration_sReplayArg;
extern StadiumCallbacks_t _Stadium_sCallbacks;
extern StadiumState_t _Stadium_sState;

struct SortListItem_t;

typedef int (*PlyrAnimHandler_t)(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord,
                                AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int phase);

/* 8-byte records of the three 50-entry lists at 0x8030FF40. */
struct SortListEntry_t {
    SortListItem_t *mpUnknown0;
    short mUnknown4;
    short mUnknown6;
};

/* 3044-byte records of the array at 0x803103F0. */
struct StateAnimList_t {
    AnimFileStateAnimList_t mTable;
    unsigned char mUnknown12[3032];
};

extern PlyrOverlayAnimStateFn_t _PlyrOverlayAnim_apHandlers[11];
extern int _PlyrOverlayAnim_aUnusedBlend[265];
extern PlyrInfo_t *_Gamebreaker_apTintedPlayers[2][2];
extern int _Gamebreaker_aUnusedBss[6];
extern GamebreakerSceneState_t _GamebreakerScene_sState;
extern FeatAward_t _GameEnd_sFeatAward;
extern Entry_80219044 _GameEnd_sFeatNameArg;
extern Entry_80219044 _GameEnd_sFeatTextArg;
extern int (*_PlyrHand_apHandlers[6])(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord,
                              AnimChannel_t *pEntries, PlyrSlot_t *p, unsigned int phase);
extern AnimBlendList _PlyrHand_sBlendList;
extern void *_PlyrHand_apFrames[11];
extern int _PlyrHand_aUnusedBss[22];
extern unsigned char _GameTip_abShown[15];
extern unsigned char _GameTip_abTriggered[15];
extern PlyrIKJointSource_t _PlyrIK_aJoints[32];
extern PenaltyState_t _PenaltyCall_sSaved;
extern PlyrAnimHandler_t _PlyrAnim_apHandlers[248];
extern SortListEntry_t _SortList_aEntries[3][50];
extern StateAnimList_t _PlyrAnim_aContactLists[10];
extern PlyrInfo_t *_PlyrContact_apTacklers[7];
extern StateAnimList_t _PlyrTurnAnim_sState143List;
extern StateAnimList_t _PlyrTurnAnim_sState144List;



/* 16-byte records of the .data tables used by AnmsCelebGetScriptId, AnmsBankGetEntryParam,
   AnmsBankFindEntryParam and AnmsCelebSetEnabled. */
struct AnmsScript_t {
    int mUnknown0;
    int mUnknown4;
    unsigned int mUnknown8;
    unsigned char mUnknownC;
    unsigned char mUnknownD[3];
};

/* 12-byte records of the .data table searched by AnmsFindPoidPair. */
struct AnmsPoidPair_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
};

/* 14-byte block cleared by AnmsResetContext. */
struct AnmsContext_t {
    unsigned char mUnknown0[2];
    short mUnknown2;
    unsigned char mUnknown4[10];
};

/* Row table searched by CondTableFindRows (laid out as in CondTable.cpp):
   mUnknown8 rows of mUnknownC + mUnknown10 halfwords from +mUnknown4. */
struct CondTable_t {
    char mUnknown0[4];
    int mUnknown4;
    unsigned int mUnknown8;
    int mUnknownC;
    unsigned int mUnknown10;
};

/* The four halfwords at mUnknownC of a CondTable_t row that
   AnmsCondRowGetId tests. */
struct AnmsCondCell_t {
    unsigned short mUnknown0[3];
    unsigned short mUnknown6 : 3;
    signed short mValue : 13;
};

/* Block allocated by AnimPlaybackSysInit with MemAllocMem (112 bytes). */
struct AnimPlaybackSys_t {
    AnmsScriptTable_t *mpUnknown0[2];
    void *mpUnknown8;
    unsigned char mUnknownC[4];
    AnimPlayback_t mUnknown10[2];
};

typedef Item_80097440 Item_8009A63C;

extern "C" {
int Crc32Update(const void *p, int size, int seed);
}

extern "C" {
void PassIconObjSetEnabled(int value);
}

extern "C" {
void RouteArrowSetEnabled(int a);
}

extern "C" {
unsigned char AnimFileGetDynamicLoadStatus(unsigned short index);
}

extern "C" {
unsigned char AnimFileGetVirtualLoadStatus(unsigned short index);
}

extern "C" {
PlyrInfo_t *PlyrFindByPoid(int id);
}

extern "C" {
int MiniGameIsEnabled(void);
}

extern "C" {
int ScrmGetWinner(void);
}

extern "C" {
int ChallengeIsActive(void);
}

extern "C" {
int ScrmGetPlayDown(void);
}

extern "C" {
void *SyncStateGetData(void *pHandle);
}

extern "C" {
void BannerClear(int index);
}



extern "C" {
void Vec2FromAngle(void *pOut, int angle, float length);
}

extern "C" {
void Vec2Sub(void *pOut, void *pA, void *pB);
}

extern "C" {
void PlyrStateQueuePush(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
}

extern "C" {
unsigned char ParticleTrailSetEnabled(unsigned char a);
}

extern "C" {
void PlyrObjsSetDrawFlag(int a);
}

extern "C" {
int ScrmGetOffenseTeam(void);
}

extern "C" {
unsigned char ScrmGetSnapOffense(void);
}

extern "C" {
int ScrmGetSnapDefense(void);
}

extern "C" {
int ScreenTransCanCapture(int id);
}

extern "C" {
void BannerShow(unsigned short a, unsigned short b, int c, int d);
}

extern "C" {
PlyrInfo_t *PlyrFindByRole(int team, int a, unsigned char n);
}

extern "C" {
int AnimSeqCamGetFileFlag(AnmsSeqBank_t *pActor);
}

extern "C" {
extern unsigned char _Anms_bSavedTrails;
}

extern "C" {
extern unsigned char _Anms_bOverlayBusy;
}

extern "C" {
extern unsigned char _Anms_bPauseBlocked;
}

extern "C" {
extern unsigned char _Anms_bHudIconsHidden;
}

extern "C" {
extern unsigned char _Anms_bPlayersPushed;
}

extern "C" {
extern int _Anms_iOutlineCount;
}

extern "C" {
extern unsigned char _Anms_bEndRequested;
}

extern "C" {
extern int _Anms_iCastFacingFlip;
}

extern "C" {
extern unsigned char _Anms_bForceNoCollision;
}

extern "C" {
extern unsigned char _Anms_bCastScaled;
}

/* 12-byte .data block at 0x802D72BC: AnmsLoad clears the byte at +0
   and the halfword at +2; AnmsIsCastOverride returns the byte. */
extern "C" {
struct AnmsCastOverride_t {
    unsigned char mUnknown0;
    unsigned char mUnknown1;
    short mUnknown2;
    unsigned char mUnknown4[8];
};
}

extern "C" {
extern AnmsCastOverride_t _Anms_sCastOverride;
}

extern "C" {
extern CelebrationBlockFns_t _Anms_sCelebBlockEntry;
}

extern "C" {
extern AnmsScript_t _Anms_aPreGameScripts[];
}

extern "C" {
extern AnmsScript_t _Anms_aPostPlayScripts[];
}

extern "C" {
extern AnmsScript_t _Anms_aPostGameScripts[];
}

extern "C" {
extern AnmsScript_t _Anms_aStoryScripts[];
}

extern "C" {
extern int _Anms_aiLineupIds[5][5];
}

extern "C" {
extern Vec3_t _Anms_avOutline[];
}

extern "C" {
extern AnmsSceneParams_t _Anms_sPreviewParams;
}

extern "C" {
extern float gFrameTimeScale;
}

/* -1-terminated roster slot lists AnmsGetPlayersByRole picks by position code. */
extern "C" {
extern int _Anms_aQbSlots[2];
}

extern "C" {
extern int _Anms_aHbSlots[2];
}

extern "C" {
extern int _Anms_aFbSlots[2];
}

extern "C" {
extern int _Anms_aTeSlots[2];
}

extern "C" {
extern int _Anms_aWrSlots[2];
}

extern "C" {
extern int _Anms_aKSlots[2];
}

extern "C" {
extern int _Anms_aPSlots[2];
}

extern "C" {
extern int _Anms_aSsSlots[2];
}

extern "C" {
extern int _Anms_aiOLineSlots[6];
}

extern "C" {
extern int _Anms_aiDLineSlots[4];
}

extern "C" {
extern int _Anms_aiLinebackerSlots[4];
}

extern "C" {
extern int _Anms_aiDBackSlots[3];
}

extern "C" {
extern AnmsPoidPair_t _Anms_aPoidPairs[];
}

extern "C" {
extern unsigned int _Anms_aiCelebChance[];
}

extern "C" {
extern ScrmPlayResult_t *_Anms_pPlayResult;
}

extern "C" {
extern AnmsQueueEntry_t *_Anms_pQueue;
}

extern "C" {
extern int _Anms_aiPinnedPlayers[14];
}

extern "C" {
extern AnimPlaybackSys_t *_AnimPlayback_pSys;
}

extern "C" {
extern AnimPlaybackSlot_t _AnimPlayback_aSlots[2];
}

extern "C" {
extern Record_80097518 _CatchAnim_aStateLists[];
}

extern "C" {
int ReplayHandleCommand(Replay_t *p, int msg, int value);
}

extern "C" {
int ReplayHandleControl(Replay_t *p, int msg, int value);
}

extern "C" {
void ReplayUpdate(Replay_t *p);
}

extern "C" {
unsigned char ReplayIsShowing(Replay_t *p);
}

extern "C" {
void ReplayShotListClear(ReplayShotList_t *pList);
}

extern "C" {
int ConGetChannelInfo(int a, int b);
}

extern "C" {
int PerPollSingleDevice(int a);
}

extern "C" {
int PerGetDeviceStatus(int a);
}

extern "C" {
int SyncStateCompareBytes(const void *pA, const void *pB, unsigned int size);
}

extern "C" {
extern unsigned char _Catch_bEvenParity;
}

extern "C" {
extern CatchUpState_t *_CatchUp_pState;
}

extern "C" {
extern CelebrationBlock_t *_Celebration_apBlocks[2];
}

extern "C" {
extern unsigned char _Celebration_bUnusedFlag;
}

extern "C" {
extern int _Celebration_iReplayChannel;
}

extern "C" {
extern char _Celebration_szReplay[7];
}

extern "C" {
extern unsigned char _Celebration_bReplayPrompt;
}

extern "C" {
extern void *gUISMainInfo;
}

extern "C" {
extern CelebrationBlockFns_t _Celebration_sReplayBlockEntry;
}

extern "C" {
extern Entry_80219044 _Celebration_sReplayArg;
}

extern "C" {
extern Block_80099630 *_Catch_pState;
}

extern "C" {
extern float _PlyrReach_fBlendFrames;
}

extern "C" {
extern unsigned char _PlyrReach_bEnabled;
}

extern "C" {
int InGameOverlayOpen(int value);
}

extern "C" {
void InGameOverlayReset(void);
}

extern "C" {
int InGameOverlayGetState(void);
}

extern "C" {
void InGameOverlayShow(void);
}

extern "C" {
void ReplayStartAutoPlayback(Replay_t *p);
}

extern "C" {
void HudHide(void);
}

extern "C" {
void HudUnhide(void);
}

extern "C" {
void CamGameProcess(void);
}

extern "C" {
void CamGameSetModeAll(int a);
}

extern "C" {
GameCamera_t *CamGameGetCamera(int index);
}

extern "C" {
void CamMainWarpToDest(GameCamera_t *pCamera);
}

extern "C" {
void PlyrPoseSetFromModel(PlyrInfo_t *p);
}

extern "C" {
int PlyrMgrExists(void);
}

extern "C" {
extern int _PlyrTrack_aiLookTargets[14];
}

extern "C" {
void PlyrPoseStartBlink(PlyrObj_t *pObject);
}

extern "C" {
int AnimMotCreateWeightList(void *a, void *b, void *c);
}

extern "C" {
void PlyrPoseBlendEntries(PlyrObj_t *pObject, int a);
}

extern "C" {
void PlyrPoseBlendRootAngles(PlyrObj_t *pObject, void *a, unsigned short b, void *c);
}

extern "C" {
void PlyrPoseUpdate(PlyrObj_t *pObject);
}

extern "C" {
extern int _PlyrTrack_aiHeadIKParamsSide1[3];
}

extern "C" {
extern int _PlyrTrack_aiHeadIKParamsSide2[3];
}

extern "C" {
extern Vec3_t _PlyrTrack_vHeadOffset;
}

extern "C" {
extern int _PlyrTrack_iLookLimit;
}

extern "C" {
extern int _PlyrTrack_iMinTurnYaw;
}

extern "C" {
extern int _PlyrTrack_iMaxTurnYaw;
}

/* The callback data of the 'anms' entry 0x802D72C8 (PlayResultSeqStart fills it):
   the slot handle, then the request the character was started from.
   PlayResultSeqStart clears 0xFF bytes of it, so the record is at least 255 bytes;
   only these first 240 are known. */
struct PlayResultSeqRequest_t {
    int mHandle;
    AnmsSceneParams_t mRequest;
};

extern "C" int AnimFileLoadSeqDynamicAsync(unsigned short slot, int id, AnmsSeqBank_t *pActor);

extern "C" void AnimFileCopyBigFileInfo(AnmsSeqBank_t *pActor, AnmsSeqBank_t *pSource);

extern "C" unsigned short AnimFileLoadSeqVirtualAsync(int id, void *pData, int size, AnmsSeqBank_t *pActor, int flag);

extern "C" void PlyrStateQueueClear(int a, PlyrStateQueueEntry_t *pQueue);

extern "C" void PlyrStarSetShown(int a, int b);

extern "C" void CamGameSelectCamera(int a);

extern "C" void CamGameResumeAll(void);

extern "C" void CamGameSetFocusAll(int a, int b);

extern "C" void CamMainMsg(GameCamera_t *pCamera, int msg, int arg);

extern "C" void CamShotGetPlayer(void);

extern "C" void CamShotRequestStop(void);

extern "C" int ScrmIsFieldFlipped(void);

extern "C" BigObjInst *BallModelGetLinkedObj(ObjModel_t *pBlock);

extern "C" int BigObjAnimRestart(BigObjInst *pBall, int a, int b, int c, unsigned char index);

extern "C" void BallStateChange(Ball_t *pBall, int a, int b);

extern "C" int PlyrStateQueueCallHandler(int a, PlyrStateQueueEntry_t *pQueue, int which, int value, PlyrInfo_t *p);

extern "C" void PlyrStateQueueRemove(int a, PlyrStateQueueEntry_t *pQueue, int id);

/* 32-byte records of the .data table read by AnmsLoadBank ("Gamebreaker",
   "Post Game", ...). */
struct AnmsBankFile_t {
    char mName[20];
    int mUnknown14;
    int mUnknown18;
    int mUnknown1C;
};

extern "C" AnmsBankFile_t _Anms_aBankFiles[];

extern "C" void AnimSeqncrRelocateSeqFile(struct AnimSeqncrFile_t *file);

extern "C" void AnimSeqncrRelocateTable(struct AnimSeqncrTable_t *table);

extern "C" int AnimFileGetResFile(void);

extern "C" unsigned int CondTableFindRows(CondTable_t *pTable, short *pValues, unsigned short **ppOut, unsigned int max,
                                    int (*pCallback)(unsigned int index, int operand, int value, unsigned short *pRow));

extern "C" FieldPoint_t ScrmGetPlayStartSpot(void);

extern "C" int ScrmGetOffenseTeam(void);

extern "C" float ScrmGetGoalLineY(void);

extern "C" int _AnimPlayback_aiSlotBase[2];

/* Halfword pair of the array returned by AssignPlayInfoGetDefReactCounts; DefReactCanReact passes one
   to the callbacks of the .data table 0x802D7E4C. */
struct DefReactCounts_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
};

extern "C" {
void GlowShutdown(void);
}

extern "C" {
void LevelUnload(void);
}

extern "C" {
int MiniGameGetType(void);
}

extern "C" {
void GlowUpdateFlickers(void);
}

extern "C" {
void LevelUpdate(void);
}

extern "C" {
extern unsigned char _Stadium_bCamPastEndLine;
}

extern "C" {
extern unsigned char _Stadium_bResOpen;
}

extern "C" {
extern void *_Stadium_pResDevice;
}

extern "C" {
extern int _PlyrOverlayAnim_bActive;
}

extern "C" {
extern StadiumCallbacks_t _Stadium_sCallbacks;
}

extern "C" {
extern StadiumState_t _Stadium_sState;
}

extern "C" {
int ResFindIndexByName(void *pArchive, char *pName);
}

extern "C" {
void ParticleSysSetEffectFile(int type, int index);
}

extern "C" {
extern LevelData_t *gLevelData;
}

extern "C" int MathAngleDiff(int a, int b);

extern "C" {
void Vec2Rotate(void *pOut, void *pIn, int angle);
}

extern "C" {
int AssignGetPursuitHeading(Motion_t *pA, Motion_t *pB, float *pVelocity, float speedA, float speedB,
                int angle, float distance);
}

extern "C" {
DefReactCounts_t *AssignPlayInfoGetDefReactCounts(void);
}

extern "C" {
extern PlyrOverlayAnimStateFn_t _PlyrOverlayAnim_apHandlers[11];
}

extern "C" {
extern int (*_DefReact_apTestFuncs[11])(PlyrInfo_t *p, PlyrInfo_t *pTarget,
                                PlyrInfo_t *pOther, DefReactCounts_t *pPair);
}

extern "C" {
void PlayTrackGetOffenseTendency(unsigned char *pOut);
}

extern "C" {
int ScrmGetDefenseTeam(void);
}

extern "C" {
extern float gPlyrMoveFwdSpeed;
}

extern "C" {
extern int (*_DefReact_apSteerFuncs[11])(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState);
}

extern "C" {
int PlyrObjsGetCount(void);
}

extern "C" {
void PlyrHitImpactStartMash(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
int DbFnigGetHomeTeam(void);
}

extern "C" {
int DbFnigGetAwayTeam(void);
}

extern "C" {
void DivotScatterRandom(void);
}

extern "C" {
void PlyrStarInit(void *arg);
}

extern "C" {
void BallMarkerCreate(int handle);
}

extern "C" {
void ReplayCursorCreate(int handle);
}

extern "C" {
void PassIconsCreate(void *pOwner);
}

extern "C" {
void FieldLinesCreate(int handle);
}

extern "C" {
void EffectDrawObjCreate(int handle);
}

extern "C" {
void DivotShutdown(void);
}

extern "C" {
void FldObjRemoveObjType(int handle);
}

extern "C" {
void EnvObjRemoveObjType(int handle);
}

extern "C" {
void FieldLinesDestroy(void);
}

extern "C" {
void EffectDrawObjDestroy(int handle);
}

extern "C" {
void PlyrStarShutdown(void *arg);
}

extern "C" {
void BallMarkerDestroy(int handle);
}

extern "C" {
void ReplayCursorDestroy(int handle);
}

extern "C" {
void PassIconsDestroy(void *pOwner);
}

extern "C" {
void LightDirUpdate(void);
}

extern "C" {
void EnvObjUpdateFades(void);
}

extern "C" {
void EnvFogRefresh(void);
}

extern "C" {
void FieldLinesUpdate(void);
}

extern "C" {
void PlyrStarUpdate(void);
}

extern "C" {
void BallMarkerUpdate(void);
}

extern "C" {
void RouteArrowUpdateHighlights(void);
}

extern "C" {
int PossTestCarrierBall(PlyrInfo_t *p);
}

extern "C" {
void PlyrContactSendCarrierHit(PlyrInfo_t *p);
}

extern "C" {
void ScrmSetTackler(PlyrInfo_t *p);
}

extern "C" {
void AssignTrySendKnock(PlyrInfo_t *p);
}

extern "C" {
int ScrmTestPlayFlag(int bit);
}

extern "C" {
int AssignPlayHasSlots(void);
}

extern "C" {
PlyrInfo_t *PlyrHitGetOpponent(PlyrInfo_t *p);
}

extern "C" {
int PlayerMoveGetKind(PlyrInfo_t *p);
}

extern "C" {
int PlayerActionDiveIsActive(PlyrInfo_t *p);
}

extern "C" {
int HandoffIsStarting(PlyrInfo_t *p);
}

extern "C" {
unsigned int AssignEngageSysGetFrames(void);
}

extern "C" {
int MathAngleDiff(int a, int b);
}

extern "C" {
DefCoverData_t *AssignPlayInfoGetDefCoverData(void);
}

extern "C" {
PlyrInfo_t *AssignFindNearestCoverDefender(PlyrInfo_t *p);
}

extern "C" {
int ScrmUsesBothTeams(void);
}

extern "C" {
int PlayBookGetReceiver(int team, int index, unsigned char *pOut);
}

extern "C" {
extern float _Surface_afTurnScale[14];
}

extern "C" {
extern float _Surface_afSpeedScale[14];
}

extern "C" {
extern float _Surface_afAccelScale[14];
}

extern "C" {
extern float _PlyrSurface_afSpinSlip[14][2];
}

extern "C" {
extern float _PlyrSurface_afJukeSlip[14][2];
}

extern "C" {
extern float _PlyrSurface_afMoveSlip[14][2];
}

extern "C" {
extern float _PlyrSurface_afCutSlip[14][2];
}

extern "C" {
extern float _PlyrSurface_afCatchSlip[14][2];
}

extern "C" {
extern float _PlyrSurface_afDefaultSlip[14][2];
}

extern "C" {
extern TurboState_t *_Turbo_pState;
}

extern "C" {
extern unsigned int _Turbo_auMoveCost[];
}

/* Nearby eligible tacklers that PlyrContactCollectTacklers rebuilds; PlyrContactQueryPutFirst copies the
   list into a query and moves the preferred target to the front. */
extern PlyrInfo_t *_PlyrContact_apTacklers[7];

extern "C" {
void TutorialSetMoveDone(int id, int value);
}

/* Rows of three 16-bit joint angles. */
struct PlyrModelRig_t {
    char mUnknown0[56];
    unsigned short mJoints[4][3];
};

extern "C" {
extern int _PlyrModel_aiTwistWeights[4];
}

extern "C" {
extern int _PlyrTurn_aiRateMax[3];
}

extern "C" {
extern int _PlyrTurn_aiRateAccel[3];
}

extern "C" {
int CamRLerp(int *pValue, int *pVel, int target, int a, int b);
}

extern "C" {
int BallStateGet(Ball_t *pBall, int *pOut);
}

extern "C" {
PlyrInfo_t *MiniGameJumpBallGetPlayer(void *pSet, int index);
}

extern "C" {
extern char gMiniGameJumpBall[];
}

extern "C" {
unsigned char CheatFlagsIsSet(int index);
}

extern "C" {
void ParticleTrailStart(void *pObject, int bit, unsigned int slot, unsigned char flag);
}

extern "C" {
void RumbleStartPulse(int channel, int onTime, int offTime, int duration, int force);
}

extern "C" {
extern unsigned char _Turbo_uRumbleOnTime;
}

extern "C" {
extern unsigned char _Turbo_uRumbleOffTime;
}

extern "C" {
extern float _Turbo_fCooldownFrames;
}

extern "C" {
void CamMainFollowBall(GameCamera_t *pCamera);
}

extern "C" {
void CamMainFollow(void *pCamera, int a, int b, int c);
}

extern "C" {
void CamGameSelectCamera(int a);
}

extern "C" {
void PassIconsShow(int mode);
}

extern "C" {
void PlyrStarLinkPlayer(int index, int ref);
}

extern "C" {
void PlyrStarClearLinks(void);
}

extern "C" {
int TutorialIsActive(void);
}

extern "C" {
void TutorialSetHudVisible(int value);
}

extern "C" {
void PlyrNameTagEnable(unsigned char enable);
}

extern "C" {
extern HandoffCamState_t _HandoffCam_sState;
}

extern "C" {
extern GamebreakerTeamState_t *_Gamebreaker_apTeamState[2];
}

extern "C" {
extern int _Gamebreaker_iCinemaScene;
}

extern "C" {
extern unsigned char _Gamebreaker_uOffenseLevel11;
}

extern "C" {
extern void (*_Gamebreaker_apUpdateFns[2])(int team);
}

extern "C" {
extern int _Gamebreaker_aiSavedState[2];
}

extern "C" {
extern unsigned char _Gamebreaker_uActiveTeam;
}

extern "C" {
extern unsigned char _Gamebreaker_bCutscenePlaying;
}

extern "C" {
extern unsigned char _Gamebreaker_bCinemaStarted;
}

extern "C" {
extern unsigned char _Gamebreaker_uCinemaSide;
}

extern "C" {
extern unsigned char _Gamebreaker_bForceDisabled;
}

extern "C" {
extern unsigned char _GamebreakerScene_bQueued;
}

extern "C" {
extern unsigned char _GamebreakerScene_bStarted;
}

extern "C" {
extern unsigned int _GameEnd_uBufferIndex;
}

extern "C" {
extern unsigned char _GameEnd_bSingleBuffer;
}

extern "C" {
extern PlyrInfo_t *_Gamebreaker_apTintedPlayers[2][2];
}

extern "C" {
extern GamebreakerSceneState_t _GamebreakerScene_sState;
}

struct PlyrRatings_t;

extern "C" {
void ParticleTrailClearTint(ParticleTrailSet_t *p);
}

extern "C" {
void ParticleTrailStopAfterimage(PlyrObj_t *p);
}

extern "C" {
void HudSetGameBreakerLevel(int a, int b);
}

extern "C" {
void HudSetGameBreakerHalf(int a, int b);
}

extern "C" {
void HudResetGameBreaker(int a);
}

extern "C" {
extern void (*_Gamebreaker_apRemoveFns[2])(int team);
}

extern "C" {
extern int _Gamebreaker_aCinematics[][3];
}

extern "C" {
extern unsigned char _Gamebreaker_bSavedTrails;
}

extern "C" unsigned int TutorialGetLesson(void);

extern "C" {
void ParticleTrailStopAfterimage(PlyrObj_t *pObject);
}

extern "C" {
int SpchIGGetSceneSpeaker(void);
}

extern "C" {
PlayBookTeam_t *PlayBookGetTeam(int team);
}

extern "C" {
int *FormationLineupFetchUser(int formation, int team);
}

extern "C" {
int FormationLineupFindSlot(int value, int firstHalf);
}

extern "C" {
extern unsigned int _Gamebreaker_aPinTags[14];
}

extern "C" {
extern unsigned int _Gamebreaker_aPinTagsMiniGame[14];
}

extern "C" {
extern unsigned int _Gamebreaker_aPinTagsScene7[14];
}

extern "C" {
extern unsigned int _Gamebreaker_aPinTagsScene4[14];
}

extern "C" {
extern unsigned int _Gamebreaker_aPinTagsScene4Late[14];
}

extern "C" {
PlyrInfo_t *PlyrObjsFindPlayer(ObjModel_t *object);
}

extern "C" {
void PlyrStateQueueExitAndClear(int a, PlyrStateQueueEntry_t *pQueue, PlyrInfo_t *pObject);
}

extern "C" unsigned int _Gamebreaker_aSceneIds[][7];

extern "C" {
void HudPost3AOff(void);
}

extern "C" {
void MiniGameBenchPlayer(PlyrInfo_t *p);
}

extern "C" {
void PlyrStarSetShown(int a, int b);
}

extern "C" {
void ScrmSetPlayFlag(int bit, int on);
}

extern "C" {
void ScrmChangePossession(int a);
}

/* 20-byte records copied whole by PlyrRestoreRatings. */
struct PlyrRatings_t {
    int mUnknown0[5];
};

extern "C" {
void EvMonDestroy(int handle);
}

extern "C" {
void EvMonClear(int handle);
}

extern "C" {
unsigned int EvMonGetCount(int handle);
}

extern "C" {
void *EvMonGetRecord(int handle, int index);
}

extern "C" {
void *EvMonGetCurrentRecord(int handle);
}

extern "C" {
void EvMonFire(int handle, int unknown);
}

extern "C" {
void CallbackListAdd(void (*pCallback)(int, unsigned int, float));
}

extern "C" {
void CallbackListRemove(void (*pCallback)(int, unsigned int, float));
}

extern "C" {
void ScrmQuarterEnd(void);
}

extern "C" {
unsigned char ClockRuleIsOvertime(void);
}

extern "C" {
void ScrmSetDown(int value);
}

extern "C" {
void CoinTossStart(void);
}

extern "C" {
int CoinTossUpdate(void);
}

extern "C" {
void CoinTossApplyResult(void);
}

extern "C" {
void CoinTossFinish(void);
}

extern "C" {
void BallResetToSpot(void);
}

extern "C" {
unsigned char GameEventFlagsSetFlag1(unsigned char value);
}

extern "C" {
int AssignQueuePenaltyReaction(PlyrInfo_t *p, int kind);
}

extern "C" {
int ScrmGetPlayTurnovers(void);
}

extern "C" {
int ScrmGetDown(void);
}

extern "C" {
void ScrmTeamPlaceInHuddle(int team);
}

extern "C" {
int PlayCallScriptRunDefense(int mode);
}

extern "C" {
void PlayBookLoadCurrentPlay(int team);
}

extern "C" {
void PlayBookSetFormationType(int team, int kind);
}

extern "C" {
void EvMonAddListener(int handle, int value);
}

extern "C" {
void PlayArtStop(void);
}

extern "C" {
unsigned int PenaltyGetKindFlags(int type);
}

extern "C" {
void TeamPromptSetResult(int value);
}

extern "C" {
void TeamPromptStart(int a, int b, int c);
}

extern "C" {
void PlayArtStart(int mode);
}

extern "C" {
int PlayBookLoadPlayById(int team, int a, int b);
}

extern "C" {
void PlayBookSaveSelection(int team);
}

extern "C" {
void UISActivateScreen(void *p, unsigned short a, unsigned short b);
}

extern "C" {
void UISUnloadScreen(void *p, int a, int b, int c);
}

extern "C" {
int PlayCallScriptRunOffense(int mode);
}

extern "C" {
void PlayArtResetAll(void);
}

extern "C" {
void PlayBookSetLoadFlags(int mode);
}

extern "C" {
void PlayBookClearLoadFlags(int mode);
}

extern "C" {
void PlayAlignSwapOuterSlots(PlayBookPlay_t *pRecord, int a);
}

extern "C" {
PlayBookFormation_t *PlayBookGetFormation(int team);
}

extern "C" {
void ReplayRegisterChannel(void (*pSave)(BitStream_t *pStream),
                 void (*pLoad)(BitStream_t *pStream0, BitStream_t *pStream1, BitStream_t *pStream2,
                               BitStream_t *pStream3, float t),
                 int size, const char *pName);
}

extern "C" {
extern int _GameEvent_iMonitor;
}

extern "C" {
extern int *_Overtime_pState;
}

extern "C" {
extern PenaltyState_t *_PenaltyCall_pState;
}

extern "C" {
extern int _PenaltyCall_iFoulSerial;
}

extern "C" {
extern unsigned char _PlayCall_bResumeClockPending;
}

extern "C" {
extern unsigned char _PlayCall_bClockHeld;
}

extern "C" {
extern PlayCallPhase _PlayCall_sPhase;
}

extern "C" {
extern PenaltyState_t _PenaltyCall_sSaved;
}

extern "C" {
int PenaltyResolveEvents(PenaltyEvent_t *events, int count, unsigned char *result);
}

extern "C" {
float SyncRandGetFloat(int stream);
}

extern "C" {
void ScrmEndPlay(void);
}

extern "C" {
void PlayBookSetIndices(unsigned char team, unsigned char a, unsigned char b, unsigned char c);
}

extern "C" {
void PlayBookLoadAudibles(int team);
}

extern "C" {
int ScrmIsHuddleFormed(void);
}

extern "C" {
void HudSetDown(void);
}

extern "C" {
void PassIconsHide(void);
}

extern "C" {
void PlayBookPickPage(int team, int a, int b, int c);
}

extern "C" {
extern int _PlayCall_iShownClock;
}

extern "C" {
unsigned int PlayBookGetSetIndex(int team);
}

extern "C" {
unsigned int PlayBookGetFormationIndex(int team);
}

extern "C" {
unsigned int PlayBookGetPlayIndex(int team);
}

extern "C" {
void ScrmResetPlay(void);
}

extern "C" {
void ScrmTeamToHuddle(int team);
}

extern "C" {
void AssignClearAllMsg62(void);
}

extern "C" {
int InGamePlayCallStreamSlots(void);
}

extern "C" {
void SndgNullHook(void);
}

extern "C" const char *_PlyrRatings_aAttrNames[];

extern "C" {
int PlayerActionAnimIdlePhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerLocoCyclePhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int FEPlyrPoseTransitionCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlyrAnimTurnPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerLocoHandleMomentumState(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries,
                                  PlyrInfo_t *p, unsigned int phase);
}

extern "C" {
int PlayerLocoMoveCmdPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerActionAnimDirectionPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerActionAnimFacingCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerActionAnimTurnPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerActionAnimSpeedBlendPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerActionAnimReactionPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerActionAnimDepthPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerActionAnimTurnInPlacePhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerActionAnimGenericPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlyrAlignTurnPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int LooseBallAnimEvent(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlyrSwatPickAnim(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlayerPassAnimFacingCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PitchAnimFacingCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlyrPostPlayReactSelectAnim(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int PlyrTakeSnapSelectAnim(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
int CarrierSpinAnimCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p,
              unsigned int phase);
}

extern "C" {
extern PlyrAnimHandler_t _PlyrAnim_apHandlers[248];
}

/* Four-byte entry of the stream read by PracticeUpdateVoiceEvents. */
struct PracticeVoiceEvent_t {
    unsigned char mType;
    unsigned char mIndex;
    unsigned short mTime;
};

/* Block allocated by PracticeStateInit through SyncStateRegister under the id 'prac'
   (392 bytes); only the accessed fields are declared. */
struct PracticeState_t {
    PlayBookFormation_t *mpUnknown0;
    PlayBookFormation_t *mpUnknown4;
    PlayBookPlay_t *mpUnknown8;
    PlayBookPlay_t *mpUnknownC;
    int mUnknown10;
    unsigned char mUnknown14;
    unsigned char mUnknown15[3];
    FieldPoint_t mUnknown18;
    int mUnknown20;
    unsigned char mUnknown24[0x9C];
    int mUnknownC0;
    unsigned char mUnknownC4[0x1C];
    unsigned char mUnknownE0;
    unsigned char mUnknownE1[3];
    int mUnknownE4[37];
    PracticeVoiceEvent_t *mpUnknown178;
    int mUnknown17C;
    unsigned char mUnknown180;
    unsigned char mUnknown181[1];
    unsigned char mUnknown182;
    unsigned char mUnknown183;
    unsigned char mUnknown184;
    unsigned char mUnknown185;
    unsigned char mUnknown186[2];
};

extern "C" {
int SndgChannelIsStreamBusy(int idx);
}

extern "C" {
void ScrmSetBallSpot(FieldPoint_t pos);
}

extern "C" {
void ScrmSetOffenseTeam(int value);
}

extern "C" {
extern PracticeState_t *_Practice_pState;
}

extern "C" {
void PlyrStateQueueClear(int a, PlyrStateQueueEntry_t *pQueue);
}

/* Effect slot returned by PlyrStarGetPulse (laid out as in src/game/PlyrStars.cpp). */
struct PlyrStar_t {
    unsigned char mUnknown0[4];
    Vec3_t mUnknown4;
    unsigned char mUnknown10[4];
    int mUnknown14;
    float mUnknown18, mUnknown1C;
    unsigned int mUnknown20;
    void *mUnknown24;
    unsigned int mUnknown28;
    int mUnknown2C, mUnknown30, mUnknown34;
    float mUnknown38;
    unsigned char mUnknown3C[192];
    int mUnknownFC;
    PlyrInfo_t *mUnknown100;
    int mUnknown104;
};

extern "C" {
void PlyrRouteShowTeam(int a, int team);
}

extern "C" {
PlyrStar_t *PlyrStarGetPulse(int index);
}

extern "C" PracticeVoiceEvent_t *_Practice_apVoiceEvents[];

/* One of the 80-byte records that the word +16 of PreGameState_t points
   to; only the accessed fields are declared. */
struct PreGameIntroSlot_t {
    int mUnknown0;
    /* Written as a word by PreGameIntroFillScenePlayers, read by its low byte. */
    union {
        int mTeamWord;
        struct {
            unsigned char mUnknown4[3];
            unsigned char mTeam;
        };
    };
    PlyrInfo_t *mpObject;
};

struct PreGameIntroScene_t {
    int mUnknown0;
    PreGameIntroSlot_t mSlots[4];
    unsigned char mUnknown34[12];
    int mUnknown40;
    int mUnknown44;
    float mUnknown48;
    unsigned char mUnknown4C;
    unsigned char mUnknown4D[3];
};

/* Block allocated by 0x800BC538 (entry 1 of the PreGamePhase vtable)
   through SyncStateRegister under the id 'preg' (52 bytes); only the fields
   accessed here are declared. */
struct PreGameState_t {
    int mUnknown0;
    unsigned int mUnknown4;
    int mUnknown8;
    int mUnknownC;
    PreGameIntroScene_t *mpUnknown10;
    int mUnknown14;
    int mUnknown18;
    int mUnknown1C;
    int mUnknown20;
    int mUnknown24;
    unsigned char mUnknown28;
    unsigned char mUnknown29;
    signed char mUnknown2A;
    unsigned char mUnknown2B;
    int mUnknown2C;
    unsigned char mUnknown30;
    unsigned char mUnknown31;
    unsigned char mUnknown32;
    unsigned char mUnknown33;
};

extern "C" {
void PlayerObjSetDrawReady(unsigned char value);
}

extern "C" {
unsigned char SpchIGIsEnabled(void);
}

extern "C" {
int SndEnabled(void);
}

extern "C" {
extern PreGameState_t *_PreGame_pState;
}

extern "C" {
extern int _PreGame_apSceneBuffers[2];
}

extern "C" {
extern unsigned char _PreGame_bIntroDone;
}

extern "C" {
extern unsigned char _PreGame_uSceneIndex;
}

extern "C" {
extern unsigned char _PreGame_uTeamToggle;
}

extern "C" {
extern PreGamePhase _PreGame_sPhase;
}

extern "C" {
extern unsigned short _PreGameIntro_auSceneStadiums[];
}

extern "C" {
int ResSync(int a);
}

extern "C" {
extern unsigned char _PreGame_uLoadParity;
}

extern "C" {
PlyrInfo_t *StoryEventsFindLineupPlayer(int type, int position);
}

extern "C" {
extern unsigned int _PreGame_uUsedPlayersTeam0;
}

extern "C" {
extern unsigned int _PreGame_uUsedPlayersTeam1;
}

extern "C" unsigned char _PreGame_bNextAudioPosted;

extern "C" {
int BigObjGetCount(void);
}

extern "C" {
void HotspotFramePlayEffect(BigObj_t *pObject, int index, int apply);
}

extern "C" {
int StoryTournamentCountRows(void);
}

extern "C" {
StevRow_t *StoryEventsGetCurrentEvent(void);
}

extern "C" {
extern PreGameIntroScene_t _PreGameIntro_aScenes[];
}

extern "C" int PlayerDbGetSkinTone(PlayerCursor *pObject);

/* 8-byte block allocated under the id 'gskl' by GameSkillInit. */
struct GameSkillState_t {
    unsigned int mUnknown0;
    unsigned int mUnknown4;
};

extern "C" {
void PlyrClearPendingMsg(PlyrInfo_t *p, int a);
}

extern "C" {
void CamGameResumeAll(void);
}

extern "C" {
int InGamePauseIsRestart(void);
}

extern "C" {
void InGamePauseClearRestart(void);
}

extern "C" {
void InGameRewardOpen(int a);
}

extern "C" {
void FeatAwardAfterGame(void);
}

extern "C" {
unsigned char InGameEndGameIsOpen(void);
}

extern "C" {
PlyrInfo_t *InGameLeaderGetPlayer(int index);
}

extern "C" {
int GameModeTypeIsSpecial(void);
}

extern "C" {
int ConUpdateChannel(int a);
}

extern "C" {
int ConProcessChannel(int a);
}

extern "C" {
void PlyrMgrUpdate(void);
}

extern "C" {
void PlyrMgrUpdateMotion(float dt);
}

extern "C" {
void PlyrMgrUpdateSkeletons(float dt);
}

extern "C" {
CollideSet_t *PlyrMgrGetCollideSet(void);
}

extern "C" {
CollideSet_t *StatcollGetSet(void);
}

extern "C" {
void PlyrMgrTestCollisions(void);
}

extern "C" {
void PhysUpdate(float dt);
}

extern "C" {
void PlyrMgrRunBrains(float dt);
}

extern "C" {
void PlyrMgrUpdatePoses(float dt);
}

extern "C" {
void AnimCacheUpdate(void);
}

extern "C" {
extern GameEndState_t *_GameEnd_pState;
}

extern "C" {
extern int _GameEnd_iSceneIndex;
}

extern "C" {
extern unsigned char _GameEnd_bStoryScene;
}

extern "C" {
extern unsigned int _GameEnd_uFeatIndex;
}

extern "C" {
extern GameSkillState_t *_GameSkill_pState;
}

extern "C" {
extern GamePlayState_t *_GamePlay_pState;
}

extern "C" {
extern char *_GameEnd_pSceneBuffer;
}

extern "C" {
extern char *_GameEnd_apSceneBuffers[2];
}

extern "C" {
extern GameEndScene_t _GameEnd_sStoryScene;
}

extern "C" int ResSync(int a);

extern "C" {
int MiniGameCrushCarrierGetLeader(MiniGameC *p);
}

extern "C" {
int MiniGameJumpBallGetLeader(void *p);
}

extern "C" {
int ScrmGetTeamScore(int team);
}

extern "C" {
int ScrmGetConversionKind(void);
}

extern "C" {
void ScoringLogAddScore(int a, short b, int c, int d);
}

extern "C" {
void ClockRuleApplyPlayEvents(void);
}

extern "C" {
extern GameEndScene_t *_GameEnd_pDefaultScenes;
}

extern "C" {
void SndgMusicPumpFrame(int a);
}

extern "C" {
int SndgSfxPlay(int index, Vec3_t *pPos);
}

extern "C" {
extern GameEndPhase _GameEnd_sPhase;
}

extern "C" {
int ScreenTransIsActive(void);
}

extern "C" {
extern FeatAward_t _GameEnd_sFeatAward;
}

extern "C" {
extern Entry_80219044 _GameEnd_sFeatNameArg;
}

extern "C" {
extern Entry_80219044 _GameEnd_sFeatTextArg;
}

extern "C" {
extern unsigned char _GameEnd_bFeatAwardsShowing;
}

extern "C" {
void FieldLinesEnable(unsigned char enabled);
}

extern "C" {
void SndgMusicFadeOut(unsigned int delay, int wait);
}

extern "C" {
void ScrmMirrorField(int a, int flip);
}

extern "C" {
int TutorialFinishCategory(void);
}

extern "C" {
int StoryTournamentOnGameEnd(void);
}

extern "C" {
void GlibSetUpRender(void);
}

extern "C" {
void GlibFinishRender(void);
}

extern "C" {
void HudReset(void);
}

extern "C" {
void HudStop(void);
}

extern "C" {
void ScrmUpdate(float value);
}

extern "C" {
void PenaltyCheckAllPlayers(void);
}

extern "C" void PlyrMgrUpdateModels(void);

/* Indexed by the current value of an element (0..10), two columns. */
extern "C" unsigned char _PlyrHand_aPartIndex[11][2];

/* Element value for each key; entry 0 is 0xFF, which PlyrHandSetPose rejects. */
extern "C" unsigned char _PlyrHand_aPoseByKey[12];

extern "C" int AnimSeqGetOpcodeParameter(void);

extern "C" unsigned char _PlyrHand_auPoseIndex[4];

/* Clip returned by AnimFileGetAnimation: the bank at +2 and eleven keys from +4. */
struct PlyrHandClip_t {
    unsigned char mUnknown0[2];
    unsigned char mUnknown2;
    unsigned char mUnknown3;
    unsigned short mKeys[11];
};

/* Table filled by AnimFileGetStateAnimList with the room the largest listing needs. */
struct AnimStateListing_t {
    AnimFileStateAnimList_t mTable;
    unsigned char mUnknown12[3032];
};

extern "C" {
void *AnimFileGetAnimation(void *p, int key);
}

extern "C" {
void *AnimFileGetFrame(AnimFileSlotData_t *pRecord, int b, int handle, unsigned int c);
}

extern "C" {
extern void *_PlyrHand_apFrames[11];
}

/* Key list returned by AnimFileGetFrame: a count followed by the keys. */
struct AnimFrameKeys_t {
    unsigned short mCount;
    unsigned short mKeys[1];
};

extern "C" {
extern void *_PlyrOverlayAnim_pFile;
}

extern "C" {
extern int _PlyrOverlayAnim_iAnimSlot;
}

extern "C" {
extern int _PlyrOverlayAnim_iAnimIndex;
}

extern "C" {
extern AnimFrameKeys_t *_PlyrOverlayAnim_pKeys;
}

extern "C" {
extern unsigned char _PlyrHand_auAnimIndex[4];
}

/* 20-byte records of the .data table at 0x802D82E0. */
struct GameTip_t {
    unsigned char mUnknown0;
    unsigned char mUnknown1;
    unsigned char mUnknown2[2];
    unsigned int mUnknown4;
    unsigned char mUnknown8;
    unsigned char mUnknown9;
    unsigned char mUnknownA[2];
    unsigned int mUnknownC;
    int mUnknown10;
};

/* 620-byte block allocated under the id 'hrte' (HotRtInit). */
struct HotRouteState_t {
    PlyrStateMsg_t mMessages[2][7][10];
    PlyrInfo_t *mpObjects[2][7];
    unsigned char mUnknown268[2];
    unsigned char mUnknown26A[2];
};

extern "C" {
unsigned char RumbleIsEnabled(void);
}

extern "C" {
void RumbleEnable(unsigned char enabled);
}

extern "C" {
void RumbleStart(int a, int b, int c);
}

extern "C" {
void HudHideEvent31(int index);
}

extern "C" {
void AssignEngageSetMode(PlyrInfo_t *p, int a);
}

extern "C" {
void AssignEngageEnd(PlyrInfo_t *p);
}

extern "C" {
extern int (*_PlyrHand_apHandlers[6])(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord,
                              AnimChannel_t *pEntries, PlyrSlot_t *p, unsigned int phase);
}

extern "C" {
extern unsigned char _GameTip_abShown[15];
}

extern "C" {
extern unsigned char _GameTip_abTriggered[15];
}

extern "C" {
extern GameTip_t _GameTip_aTips[15];
}

extern "C" {
extern unsigned char _GameTip_bPending;
}

extern "C" {
extern unsigned char _GameTip_bOpen;
}

extern "C" {
extern int _GameTip_iPendingIndex;
}

extern "C" {
extern unsigned char _GameTip_bSuppressed;
}

extern "C" {
extern unsigned char _GameTip_bResetHistory;
}

extern "C" {
extern HotRouteState_t *_HotRt_pState;
}

extern "C" {
extern int _HotRt_aiRouteCmds[2];
}

extern "C" {
extern int _GameTip_iCheckCount;
}

extern "C" {
extern int _GameTip_iHumanSnapRun;
}

/* 16-byte items of the pool at _ResHold_pList (ResHoldInit). */
struct ResHoldItem_t {
    void *mpUnknown0;
    int mUnknown4;
    int mUnknown8;
    unsigned char mUnknownC[4];
};

/* 24-byte block allocated by PlyrIKInit at _PlyrIK_pPool. */
struct PlyrIKPool_t {
    unsigned int mCount;
    void *mpUnknown4[5];
};

/* 8-byte block allocated under the id 'jmsg' (CallbackListInit). */
struct CallbackListState_t {
    int mUnknown0;
    void *mpUnknown4;
};

typedef void (*CallbackListFn_t)(int a, unsigned int b, float c);

/* Items of the pool at CallbackListState_t +4. */
struct CallbackListItem_t {
    CallbackListFn_t mpCallback0;
};

/* Arguments that CallbackListDispatch passes to each item callback. */
struct CallbackListArgs_t {
    int mUnknown0;
    int mUnknown4;
    float mUnknown8;
};

extern "C" {
int MemGetDefaultHeap(void);
}

extern "C" {
int DSGetListMemSize(int a, int b, int c);
}

extern "C" {
void *DSNewListNode(void *pool);
}

extern "C" {
void *DSGetListNode(void *pool, void *item);
}

extern "C" {
void DSDelListNode(void *pool, void *item);
}

extern "C" {
void *DSNextListNode(void *pool, void *item);
}

extern "C" {
int DSTraverseList(void *pool, void *pItem, void *pContext, void *pResult, int (*pMatch)(void *pItem, void *pContext, void *pResult), int d);
}

extern "C" {
int DSSearchList(void *pool, void *pItem, void *pContext, void *pResult, int (*pMatch)(void *pItem, void *pContext, void *pResult));
}

extern "C" {
int CharSkelGetJointByName(void *p, const char *pName);
}

extern "C" {
void *CharIKCreateChain(void *p, int a, int b, int c);
}

extern "C" {
void Orient3Lerp(unsigned int *pOut, unsigned int *pA, unsigned int *pB, float t);
}

extern "C" {
void CharIKEnableLimits(unsigned char enable);
}

extern "C" {
unsigned int ResGetSize(void *pRes, unsigned int index);
}

extern "C" {
int PlayAlignRouteHasCommand(PlayBookPlay_t *pRecord, PlayBookFormation_t *pObject, PlyrInfo_t *p, int value);
}

extern "C" {
void PlaySetSwapRow(PlayBookFormation_t *pObject, int row, int index);
}

extern "C" {
void PlyrSnapperSetStore(PlyrInfo_t *p, int a, short b);
}

extern "C" {
extern void *_ResHold_pList;
}

extern "C" {
extern unsigned char _PlyrIK_bInitialized;
}

extern "C" {
extern CallbackListState_t *_CallbackList_pState;
}

extern "C" {
extern unsigned char _PlayMotion_auBlockingCmds[4];
}

extern "C" {
extern int _ResHold_iHeap;
}

extern "C" {
extern PlyrIKPool_t *_PlyrIK_pPool;
}

extern "C" {
extern PlyrIKLimit_t *_PlyrIK_pLimits;
}

extern "C" {
extern PlyrIKLimit_t _PlyrIK_aDefaultLimits[];
}

extern "C" {
extern int _PlyrIK_iLimitsPerSet;
}

extern "C" void PlyrStateQueueReplaceHead(int, PlyrStateQueueEntry_t *, PlyrStateMsg_t *, PlyrInfo_t *);

extern "C" {
unsigned int ClockRuleTestFlags(unsigned int mask);
}

extern "C" {
void ScrmStatAddPossessionTime(int value);
}

extern "C" {
int ScrmIsTimed(void);
}

extern "C" {
int ChallengeIsDecided(int *pResult);
}

extern "C" {
int ChallengeIsPairingGame(void);
}

extern "C" {
int InGamePauseIsForfeit(void);
}

extern "C" {
void ChallengeRecordResult(int a, int b);
}

extern "C" {
void AssignCoverReset(void);
}

extern "C" {
void AssignCoverInitSlots(void);
}

extern "C" {
void AssignCoverAssignSlots(int a);
}

extern "C" {
int MemFill(void *pDest, int size, int value, int width);
}

extern "C" {
void ScrmSetTeamScore(int team, short value);
}

extern "C" {
void HudSetScore(int a, int b);
}

extern "C" {
unsigned char GameEventFlagsSetFlag5(unsigned char value);
}

extern "C" {
extern GameClockState_t *_GameClock_pState;
}

extern "C" {
extern int _DefPred_iReactRollRange;
}

extern "C" {
extern int _DefPred_iReactMinChance;
}

extern "C" {
extern int _DefPred_iReactMaxChance;
}

extern "C" {
extern LivePlayPhase *_LivePlay_pPhase;
extern PlayCallPhase *_PlayCall_pPhase;
}

extern "C" {
extern LivePlayPhase _LivePlay_sPhase;
}

extern "C" {
extern PlayResultSummary_t _PlayResult_aSummary[];
}

extern "C" {
extern unsigned int _PlayResult_uEventBits;
}

extern "C" {
float ScrmGetSidelineX(void);
}

extern "C" {
unsigned char AssignGetReceiverSlot(PlyrInfo_t *p);
}

extern "C" {
int PlyrMgrGetPerTeam(void);
}

void *operator new(unsigned int size, int unknown);

extern "C" int _DefPred_aDependencies;

extern "C" {
extern void **_LivePlay_pPadHandlers;
}

/* Halfword-counted set whose 20-byte entries start at +8. */
struct PlyrContactEntry_t {
    unsigned short mUnknown0;
    unsigned char mUnknown2;
    unsigned char mUnknown3;
    int mUnknown4;
    FieldPoint_t mUnknown8;
    unsigned char mUnknown16;
    unsigned char mUnknown17[3];
};

struct PlyrContactSet_t {
    unsigned char mUnknown0[4];
    unsigned short mCount;
    unsigned char mUnknown6[2];
    PlyrContactEntry_t mEntries[1];
};

struct PlyrContactPlay_t {
    union {
        struct {
    union {
        unsigned char mUnknown0[16];
        struct { FieldPoint_t mPoint0; FieldPoint_t mPoint8; };
    };
    PlyrContactEntry_t *mpUnknown16;
    PlyrContactEntry_t *mpUnknown20;
    int mUnknown24;
    int mUnknown28;
    int mUnknown32;
    int mUnknown36;
    unsigned char mUnknown40;
    unsigned char mUnknown41;
        };
        PlyrContactSet_t mSet;
    };
};

extern "C" {
void PlyrSnapToMovePoint(PlyrInfo_t *p);
}

extern "C" {
int PlyrHitStrikeHasOpponent(PlyrInfo_t *p);
}

extern "C" {
int PlyrHitImpactIsContested(PlyrInfo_t *p);
}

extern "C" {
int LooseBallIsIdle(PlyrInfo_t *p);
}

extern "C" {
int AssignEngageIsEngaged(PlyrInfo_t *p);
}

extern "C" {
extern int _PlyrTurnAnim_iState;
}


extern "C" {
void Vec2Scale(void *pOut, void *pIn, float scale);
}

extern "C" {
extern unsigned char _PlyrTurnAnim_bMirror;
}

extern "C" {
extern float _PlyrLineUp_afSidelineY[];
}

/* One of the 196-byte records of the array TimedSlotsInit allocates. */
struct TimedSlot_t {
    unsigned char mUnknown0[188];
    unsigned int mUnknownBC;
    unsigned char mUnknownC0;
    unsigned char mUnknownC1[3];
};

/* Allocated through SyncStateRegister under the id 'pstp' (fn_800B95B4, 360
   bytes). Only the accessed fields are named. */
struct PostPlayState_t {
    StepSeq_t mSequence;
    ScrmPlayResult_t mUnknown104;
    ScrmPlayResult_t mUnknown124;
    unsigned int mUnknown144;
    unsigned char mUnknown148;
    unsigned char mUnknown149[3];
    int mUnknown14C;
    unsigned char mUnknown150;
    unsigned char mUnknown151;
    unsigned char mUnknown152[2];
    int mUnknown154;
    unsigned char mUnknown158;
    unsigned char mUnknown159[3];
    int mUnknown15C;
    unsigned char mUnknown160;
    unsigned char mUnknown161[3];
    int mUnknown164;
};

extern "C" {
int SyncTimeGetGameTime(void);
}

extern "C" {
void PlyrAttachModel(PlyrInfo_t *p);
}

extern "C" {
void PlayerActionAnimResetSteerFrames(void);
}

extern "C" {
int PlyrStateQueueCallHandler(int a, PlyrStateQueueEntry_t *pQueue, int which, int value, PlyrInfo_t *p);
}

extern "C" {
void AssignInputDisable(int index);
}

extern "C" {
int PitchStart(PlyrInfo_t *p, int a);
}

extern "C" {
unsigned int PerGetNumDevices(void);
}

extern "C" {
extern unsigned char _PlyrCtrl_uLeadFrames;
}

extern "C" {
extern PlyrCtrlState_t *_PlyrCtrl_pState;
}

extern "C" {
extern unsigned char _FieldFx_bActive;
}

extern "C" {
extern PostPlayState_t *_PostPlay_pState;
}

extern "C" {
extern PostPlayPhase _PostPlay_sPhase;
}

extern "C" {
extern TimedSlotPool_t gTimedSlots;
}

extern "C" int PlyrEngageTryShed(PlyrInfo_t *p, int a);

extern "C" {
int PlyrTackleStart(PlyrInfo_t *p, int a, int b);
}

extern "C" {
int PlyrSwatStart(PlyrInfo_t *p, int a);
}

extern "C" {
int QbPassInput(PlyrInfo_t *p);
}

extern "C" {
int PlyrCatchReachStart(PlyrInfo_t *p, int a, int b);
}

extern "C" {
int PlyrShoveStart(PlyrInfo_t *p, int a);
}

extern "C" {
int BallStateGet(Ball_t *p, int *pOut);
}

extern "C" {
float Vec2MagnitudeSqr(void *pV);
}

extern "C" {
int PlyrTackleAiTry(PlyrInfo_t *p, int a);
}

extern "C" {
int CarrierStiffArmStart(PlyrInfo_t *p, int a);
}

extern "C" {
void PlyrMoveClearHold(PlyrInfo_t *p);
}

extern "C" {
int ReplayIsHalted(Replay_t *p);
}

extern "C" {
int BannerIsActive(int a);
}

extern "C" {
void PlyrMgrClearStates(void);
}

extern "C" {
void SndgSituationSetFlags(int flags);
}

extern "C" {
int CamGameGetCurrentSlot(void);
}

extern "C" {
void ClockRuleEndPeriod(void);
}

extern "C" {
int ReplayPickScript(int mode);
}

extern "C" {
extern unsigned char _PostPlay_bAutoReplayStarted;
}

extern "C" {
extern unsigned char _PostPlay_bAutoReplayEnabled;
}

extern "C" {
extern unsigned char _PostPlay_bReplayPrompted;
}

extern "C" {
extern int _PostPlay_iReplayChannel;
}

extern "C" {
void SpchIGFlushPlayResult(void);
}

extern "C" {
void ScrmClearConversion(void);
}

extern "C" {
void HudPost3AOn(void);
}

extern "C" {
void SpchIGUpdatePlayResult(void);
}

extern "C" {
void HudCycleMashPrompt(void);
}

/* Object whose first word _SortListCompare dereferences. */
struct SortListItem_t {
    unsigned char mUnknown0[8];
    float mUnknown8;
};

extern "C" {
void CamGamePushCurrentCamera(void);
}

extern "C" {
void CamGameSetFocusAll(int a, int b);
}

extern "C" {
int ScrmCanSnap(void);
}

extern "C" {
int PassIconsAreShown(void);
}

extern "C" {
int SpchIGAreChannelsIdle(void);
}

extern "C" {
int AssignIsPlayType21(void);
}

extern "C" {
int AssignIsPlayType16(void);
}

extern "C" {
void PlyrRouteShowTeam(int a, int index);
}

extern "C" {
int ChallengeHasRecordFlag(void);
}

extern "C" {
void SubDepthSetTeam(int a);
}

extern "C" {
short SubDepthGetEntry(unsigned char index);
}

extern "C" {
void SubDepthRelease(void);
}

extern "C" {
int ScrmIsNotReplay(void);
}

extern "C" {
void SortArray(int a, void *pBase, int count, int size,
                 int (*pCompare)(SortListEntry_t *, SortListEntry_t *),
                 void (*pSwap)(SortListEntry_t *, SortListEntry_t *), int b, int c);
}

extern "C" {
extern PreSnapState_t *_PreSnap_pState;
}

extern "C" {
extern unsigned char _PreSnap_bPlayButtonPressed;
}

extern "C" {
extern unsigned char _GameRestart_bRestarted;
}

extern "C" {
extern unsigned char _GameRestart_bInProgress;
}

extern "C" {
extern unsigned char _GameBreak_bPauseRequested;
}

extern "C" {
extern unsigned char _GameBreak_bFullReset;
}

extern "C" {
extern int _FieldFx_iIndex;
}

extern "C" {
extern unsigned char _FieldFx_bIndexSet;
}

extern "C" {
extern PreSnapPhase _PreSnap_sPhase;
}

extern "C" {
extern int _SortList_aiCounts[3];
}

extern "C" {
extern SortListEntry_t _SortList_aEntries[3][50];
}

extern "C" {
extern StateAnimList_t _PlyrAnim_aContactLists[10];
}

extern "C" {
int SpchIGIsNarratorIdle(void);
}

extern "C" {
void PlayBookRestoreSelection(int team);
}

extern "C" {
int ScrmAllowsPrediction(void);
}

extern "C" {
void HudShowEvent3D(int index);
}

extern "C" {
void PlayBookSelectAudible(int team, unsigned int index);
}

extern "C" {
void PlayRealignTeam(int team);
}

extern "C" {
void AssignPlayInfoInitSpot(void);
}

extern "C" {
int ConSetChannelInfo(int a, int b, void *p);
}

extern "C" {
extern char gPreSnapPredictConEntries[];
}

extern "C" {
extern char gPreSnapConEntries[];
}

extern "C" void ScrmStartPlay(void);

extern "C" void HudHidePressPrompt(int team);

extern "C" char gPreSnapLookConEntries[];

extern "C" void HudShowPressPrompt(int team);

extern "C" void SpchIGPurgeChannel(int index);

extern "C" int ScrmOffenseAllPlaced(void);

extern "C" void ScrmTeamSendLineUp(int team);

extern "C" void HudPost3AOn(void);

extern "C" void ScrmAlignTeam(int team);

extern "C" void HudShowEvent31(int index);

extern "C" void HudHideEvent3D(int index);

extern "C" char gPreSnapAudibleConEntries[];

extern "C" void Vec3ClosestPointOnSegment(void *, void *, void *, void *, float *, float *);

extern "C" {
void ScrmTeamSendLineUp(int team);
}

extern "C" {
void PlayAlignPostStartDelays(int team);
}

extern "C" {
int ScrmOffenseIsSet(void);
}

extern "C" {
extern unsigned char _PreGame_bNextAudioPosted;
}

extern "C" {
extern unsigned char _PreGame_bIntroTipShown;
}

extern "C" {
int CamMainGetMode(GameCamera_t *pCamera);
}

extern "C" {
void CamMainStop(GameCamera_t *pCamera);
}

extern "C" {
unsigned char PlyrHitImpactGetBallHand(PlyrInfo_t *p);
}

extern "C" {
extern float _PlyrMove_afSpeedSteps[];
}

extern "C" {
extern float _PlyrContact_fSpanMargin;
}

extern "C" int MathArcTan(float value);

extern "C" {
void Vec2Rotate(void *,void *,int);
}

extern "C" {
float Vec2MagnitudeSqr(void *);
}

extern "C" {
extern float _PlyrContactCmd_fPlayAngle;
}

extern "C" {
void PlyrHitImpactRelease(PlyrInfo_t *);
}

extern "C" {
void HudClearMashPlayers(int,int);
}

extern "C" {
extern int _PlyrContact_aiPendingMsgs[4];
}

extern "C" {
void PlyrStateQueueForceHead(int,PlyrStateQueueEntry_t *,PlyrStateMsg_t *,PlyrInfo_t *);
}

extern "C" {
void PlyrStateQueueReplaceHead(int,PlyrStateQueueEntry_t *,PlyrStateMsg_t *,PlyrInfo_t *);
}

extern "C" {
void PlyrContactSendKnock(void);
}

struct PlyrContactPlayers_t { PlyrInfo_t *mPlayers[7]; };

struct PlyrContactCandidate_t {
    PlyrContactPlayers_t mPlayers;
    PlyrContactPlay_t *mpPlay;
    unsigned short mKey;
    Snapshot_801718E8 mSnapshot;
};

extern "C" {
AnimFileStateAnimList_t *AnimStGetStateAnimList(unsigned short,unsigned short);
}

extern "C" {
AnimFileStateData_t *AnimFileGetStateData(unsigned short,unsigned short);
}

extern "C" {
extern float _PlyrContactCmd_fAnchorPush;
}

extern "C" {
extern float _PlyrContactCmd_fAnchorPushKind2;
}

extern "C" {
void Vec3ClosestPointOnSegment(void *,void *,void *,void *,float *,float *);
}

extern "C" {
float Vec2DistanceSqr(void *,void *);
}

extern "C" {
extern float _PlyrContactCmd_fWallAngle;
}

extern "C" {
extern float _PlyrContactCmd_fWallReach;
}

extern "C" {
extern unsigned char _PlyrContactCmd_bWallDetourCheck;
}

extern "C" {
extern float _PlyrContactCmd_fWallDetourRatio;
}

extern "C" {
int PlayerActionSegmentsCross(void *,void *,void *,void *);
}

struct PlyrSyncPoseEntry_t {
    char mUnknown0[20];
    Vec3_t *mpUnknown20;
    char mUnknown24[40];
};

extern "C" {
void DriveLogEndDrive(void);
}

extern "C" {
void SndgSpchClearPlayFlags(int value);
}

extern "C" {
void SpchIGSetWallTacklePlayer(int value);
}

extern "C" {
void SpchIGSetReceiverOpenPlayer(int value);
}

extern "C" {
void SpchIGSetStylingPlayer(int value);
}

extern "C" {
void SpchIGSetTackler(int value);
}

extern "C" {
void SpchIGSetPassTarget(int value);
}

extern "C" {
void SpchIGSetPassCatcher(int value);
}

extern "C" {
void SpchIGSetBallCarrier(int value);
}

extern "C" {
void SpchIGSetTurnoverPlayer(int value);
}

extern "C" {
void SpchIGSetScorer(int value);
}

extern "C" {
void SpchIGSetMissedCatchPlayer(int value);
}

extern "C" {
void SpchIGSetStruggleCarrier(int value);
}

extern "C" {
void SpchIGSetStruggleTackler(int value);
}

extern "C" {
void SpchIGSetDownedCarrier(int value);
}

extern "C" {
extern char lbl_802EC880[];
}

extern float gFrameTimeScale;

struct PlayerAnimResidentFile_t {
    int mId;
    union {
        int mUnknown4;
        struct {unsigned char mUnknown4Bytes[3];unsigned char mUnknown7;};
    };
    void *mHandle;
};

struct Record_8008FF28 {
    char mUnknown0[4];
    unsigned short mUnknown4;
};

struct Object_8008FF28 {
    char mUnknown0[20];
    int mUnknown20;
};


extern "C" {
extern PlayerAnimResidentFile_t _PlayerAnim_aResidentFiles[];
}

extern "C" {
extern AnimFileConfig_t _PlayerAnim_sInGameFileConfig;
}

extern "C" {
extern AnimFileConfig_t _PlayerAnim_sFrontEndFileConfig;
}

extern "C" {
extern void *_PlayerAnim_pPreloadBuffer;
}

extern "C" {
extern void *_PlayerAnim_pFrameCache;
}

extern "C" {
extern void *_PlayerAnim_pBigObjFrameCache;
}

extern "C" {
extern const char File_AnimdataStr[];
}

extern "C" {
extern float gPlyrMoveSideSpeed;
}

extern "C" {
extern float gPlyrMoveBackSpeed;
}

extern "C" {
int PlayerMoveAnimCheckReverse(PlyrInfo_t *, unsigned short);
}

extern "C" {
int MathAngleDiff(int, int);
}

extern "C" {
int AnimFileLoadResidentData(void *, void *);
}

extern "C" {
int AnimFileLoadResident(int, void *);
}

extern "C" {
int AnimFileLoadResidentAsync(int, void *);
}

extern "C" {
int AnimSeqGetOpcodeParameter(void);
}

extern "C" {
int AnimFileUnloadFile(int id);
}

extern "C" {
void AnimCacheInit(int, int);
}

extern "C" {
void AnimCacheSetUpObjectType(int, int, int);
}

extern "C" {
void AnimFrameCacheSetCustomFunc(void (*)(AnimFileFormat_t *,int,unsigned char *,unsigned int,unsigned int,int));
}

extern "C" {
void AnimFrameCacheClearCustomFunc(void);
}

extern "C" {
void *AnimFrameCacheCreate(int, int);
}

extern "C" {
void AnimFrameCacheDestroy(void *);
}

extern "C" {
void AnimExtnReadMotion(AnimFileFormat_t *,int,unsigned char *,unsigned int,unsigned int,int);
}

extern "C" {
void AnimExtnFreeFile(AnimFileFormat_t *);
}

extern "C" {
int AnimInit(unsigned int mode);
}

extern "C" {
int AnimSequencerInit(float rate);
}

extern "C" {
void FlowModulePreStart(void *);
}

extern "C" {
void FlowModuleStart(void *, int);
}

extern "C" {
void FlowModuleStop(void *, int);
}

extern "C" {
void AnimSetUserOpcodeCallbacks(int (*)(void *,int,unsigned int), int (*)(void *,int,unsigned int));
}

extern "C" {
void AnimFileSetCustomRelocateFunc(void (*)(AnimFileFormat_t *));
}

extern "C" {
void AnimFileSetFreeFunc(void (*)(AnimFileFormat_t *));
}

extern "C" {
void *AnimFileLoadAllocated(int, int, int, int);
}

extern "C" {
void AnimFileStop(void);
}

extern "C" {
int AnimSequencerShutdown(void);
}

extern "C" {
int AnimShutdown(void);
}

extern "C" {
void AnimWgtInit(int);
}

extern "C" {
int AnimStInit(int count);
}

extern "C" {
int AnimStShutdown(void);
}

extern "C" {
void AnimCacheShutdown(void);
}

extern "C" {
int AnimWgtShutdown(void);
}

extern "C" {
void BigObjAnimLoadResident(void *);
}

extern "C" {
extern int _PlayerAnim_aiEffectBones[];
}

extern "C" {
extern int _PlayerAnim_aiParticleEffects[];
}

extern "C" {
extern float _PlayerAnim_fC018MinValue,_PlayerAnim_fC003MinValue;
}

extern "C" {
BigObjInst *BallModelGetLinkedObj(ObjModel_t *);
}

extern "C" {
int AnimChanIsMirrored(AnimChannel_t *);
}

extern "C" {
void PhysPlayerHitObject(PlyrInfo_t *);
}

extern "C" {
int PlayerActionAnimIsPitchArmed(PlyrInfo_t *);
}

extern "C" {
void PlyrBallHandSet(PlyrInfo_t *,int);
}

extern "C" {
void PlyrPoseGetBoneTransform(PlyrObj_t *,int,float *,int *);
}

extern "C" {
void QuatFromEuler(Quat_t *,int,int,int);
}

extern "C" {
void ParticleTrailStopAfterimage(PlyrObj_t *);
}

extern "C" {
void PlayerMoveClear(PlyrInfo_t *);
}

#include "game/TimeScale.h"

/* View of the 20-byte sequencer item that AnimSeqncrGetItemPtr returns:
   a ground position (+4, +12) and a pointer whose first word is zero for
   the items that mark the play area. */
struct AnimSeqItem_t {
    char mUnknown0[4];
    float mUnknown4;
    char mUnknown8[4];
    float mUnknownC;
    int *mpUnknown10;
};

extern "C" {
float AnimSeqncrGetLength(AnmsSeqBank_t *pActor);
}

extern "C" {
AnimSeqItem_t *AnimSeqncrGetItemPtr(AnmsSeqBank_t *pActor, int index);
}

extern "C" {
float ScrmGetEndLineY(void);
}

extern unsigned char _Anms_bPlayersPushed;

extern int _Anms_iOutlineCount;

extern Vec3_t _Anms_avOutline[];

extern Vec3_t _AnimSeq_vAreaMin;

extern Vec3_t _AnimSeq_vAreaMax;

extern "C" {
int ScrmIsFieldFlipped(void);
}

extern "C" {
void PhysSetObjectPosition(BigObj_t *pOwner, float *pPos);
}

extern int _Anms_iCastFacingFlip;

extern "C" {
AnimSeqCamSample_t *AnimSeqCamFindFirstCamera(AnmsSeqBank_t *);
}

extern "C" {
AnimSeqCamSample_t *AnimSeqCamFindCamera(AnmsSeqBank_t *bank, unsigned short id, unsigned short subId, unsigned short index);
}

extern "C" {
float CurveListEvaluate(float, CurveList_t *, int);
}

extern "C" {
void PlyrBallHandSet(PlyrInfo_t *p, int a);
}

extern "C" {
extern float _Anms_fMinBallSpeed;
}

extern "C" {
int PlayerActionCharAnimGetTime(PlyrInfo_t *p, float *pA, float *pB);
}

extern "C" {
Frame_80141210 *AnimSeqncrGetFirstPlayerPtr(AnmsSeqBank_t *pActor);
}

extern "C" {
int AnimSeqCamGetFileNum(void);
}

extern unsigned char _Anms_bCastScaled;

/* Saved player scales, seven per team. */
extern float _Anms_afSavedScales[14];

extern "C" {
void MemPushGroupLabel(int a);
}

extern "C" {
void MemSetGroupLabel(int a, const char *pName);
}

extern "C" {
void MemPopGroupLabel(int a);
}

struct PostPlayPhase;

struct AnimSeqCamSample_t;



extern "C" {
void InGameOverlayHide(void);
}

extern unsigned char _Anms_bOverlayBusy;

extern unsigned char _Anms_bPauseBlocked;

extern unsigned char _Anms_bHudIconsHidden;

extern unsigned char _Anms_bEndRequested;

extern unsigned int _Anms_uSceneFrames;

extern unsigned char _Anms_bForceNoCollision;

extern PostPlayPhase *gPostPlayPhase;

extern Replay_t *gpReplay;

extern "C" {
int AnimFileGetSlotFromFileNum(int objectType, int fileNum);
}

extern "C" {
unsigned int AnimFileGetSiblingSlot(unsigned int id, int flags);
}

extern "C" {
void AnimFileUnloadSlotVirtual(unsigned short id);
}

extern "C" {
void AnimChanSetMirrored(AnimChannel_t *pChannel, int enable);
}

/* Per-state scratch at player +336 while handler 10 runs: +11 keeps the
   channel AnimChanStartAnim returned. */
struct AnmsCastClipState_t {
    unsigned char mUnknown0[11];
    unsigned char mChannel;
};

extern "C" {
Entry_8009C684 *PlyrTrackStart(PlyrIKEntry_t *pEntries, PlyrTrack_t *pBlock,
                            void (*pCallback)(PlyrInfo_t *, Vec3_t *, void *),
                            Vec3_t *pVec, int c, int b, int d);
}

extern float _PlyrReach_fBlendFrames;

extern float _PlyrReach_fWristRaise;

extern "C" {
unsigned char *PlyrTrackStartHand(PlyrInfo_t *p, void (*pCallback)(PlyrInfo_t *, Vec3_t *, void *),
                           int right, int a, int b);
}

extern "C" {
void Vec2Rotate(void *, void *, int);
}

extern "C" {
float SyncRandGetFloat(int a);
}

extern "C" {
void Vec3ScaleAcc(void *pOut, void *pIn, float scale);
}

extern "C" {
float MathSin(int angle);
}

extern "C" {
int MathArcSin(float value);
}

extern "C" {
float MathCos(int angle);
}

extern "C" {
float ScrmGetGoalLineY(void);
}

extern "C" {
float ScrmGetDistanceToBounds(Vec3_t *pPoint);
}

extern "C" {
void Vec2InvMagnitude(void *pVec);
}

extern "C" {
extern float _CatchAnim_fPassScoreBonus;
}

extern "C" {
extern unsigned char _CatchAnim_bFilterOffensePass;
}

extern "C" {
extern float _CatchAnim_fPassReachScale;
}

extern unsigned char _CatchAnim_uExtraDelay;

extern "C" int AnimChanIsMirrored(AnimChannel_t *entry);

extern "C" void AnimChanSetMirrored(AnimChannel_t *entry, int value);

extern "C" void AnimSeqSetSpeed(void *p, float value);

extern "C" {
extern float _CatchUp_afBoostScale[];
}

extern "C" {
extern float _CatchUp_afPenaltyScale[];
}

extern "C" {
void AnimMomentumInit(AnimMomentum_t *pState, PlyrInfo_t *p, int value);
}

extern "C" {
void AnimMomentumUpdate(AnimMomentum_t *pState, PlyrInfo_t *p);
}

extern "C" {
PlyrInfo_t *AssignFindNearestPlayer(PlyrInfo_t *p, int team, unsigned char a, unsigned char count, float *pOut, int b);
}

extern "C" {
extern float _CatchUp_fFumbleOtherScale;
}

extern "C" {
extern float _CatchUp_fFumbleOwnScale;
}

extern "C" {
extern float _CatchUp_fDefendBallOtherScale;
}

extern "C" {
extern float _CatchUp_fDefendBallOwnScale;
}

extern "C" {
extern float _CatchUp_fDelayOtherScale;
}

extern "C" {
extern float _CatchUp_fDelayOwnScale;
}

extern "C" {
extern float _CatchUp_fTargetRollOtherScale;
}

extern "C" {
extern float _CatchUp_fTargetRollOwnScale;
}

extern "C" {
extern float _CatchUp_fContactOtherScale;
}

extern "C" {
extern float _CatchUp_fContactOwnScale;
}

extern "C" {
void QuatFromEuler(Quat_t *pOut, int a, int b, int c);
}

extern "C" {
void QuatIdentity(Quat_t *pRot);
}

struct PlayerAnimSlot_t {
    char mUnknown0[4];
    unsigned short mUnknown4;
    char mUnknown6[74];
    float mUnknown80;
    char mUnknown84[16];
};

/* The four animation records the player's +792 collection holds. */
struct PlayerAnimSlots_t {
    PlayerAnimSlot_t mEntries[4];
};

extern "C" {
int AssignIsPlayType2(void);
}

extern "C" {
int AssignIsPlayType11To18(void);
}

extern "C" {
extern float _DefCover_fDeepZoneNear;
}

extern "C" {
extern float _DefCover_fShortZoneGoalMargin;
}

extern "C" {
extern float _DefCover_fShortZoneDepth;
}

extern "C" {
extern float _DefCover_fShortZoneNear;
}

extern "C" {
extern FieldPoint_t _DefCover_aShortZoneSpans[10];
}

extern "C" {
extern FieldPoint_t _DefCover_aDeepZoneSpans[10];
}

extern "C" DefCoverData_t *AssignPlayInfoGetDefCoverData(void);

extern float _DefPred_fEarlyEngageFrames;

extern float _DefPred_fEarlyBallChanceScale;

extern "C" {
unsigned char PlayTrackMatchesGainFlags(FieldPoint_t *pTo);
}

extern "C" {
float PlayTrackGetPlayIdRate(void);
}

extern "C" {
int PlayerCutGetRunHeading(PlyrInfo_t *p);
}

extern "C" {
float PlayerCutGetRunSpeed(PlyrInfo_t *p, float scale);
}

extern float gPlyrMoveMinSpeedFrac;

extern float gPlyrMoveFwdSpeed;

extern float _DefPred_fLooseBallRange;

extern float _DefPred_fLooseBallDefChance;

extern float _DefPred_fLooseBallOffWeight;

extern "C" {
int AssignGetPlayFlag16(void);
}

extern "C" {
void HudShowAlert(const char *pText);
}

extern unsigned char _DefPred_bShowAlerts;

extern "C" {
void AssignPursueTick(unsigned int);
}

extern "C" {
void AssignCoverTickReassign(void);
}

extern "C" {
void AssignCoverTickSortSlots(void);
}

extern "C" {
void SndgEventUpdateDelayed(void);
}

extern "C" {
void ScrmUpdateBallCarrier(void);
}

extern "C" {
void PlyrRouteShowTeam(int,int);
}







extern "C" {
int AssignIsSnapPlayType21(void);
}

extern "C" {
int AssignIsSnapPlayType2Or17(void);
}

extern "C" {
float AssignPlayInfoGetSpotX(void);
}

extern "C" {
PlayBookPlay_t *PlayBookGetSavedPlay(int);
}

extern "C" {
void PlayTrackPushPlay(int,int);
}

extern "C" {
void PlayTrackSetEntryWord4(int,int);
}

extern "C" {
void PlayTrackSetEntryByteC(int,unsigned char);
}

extern "C" {
void PlayTrackSetDirection(int,FieldPoint_t,FieldPoint_t,int);
}

extern "C" {
void PlayTrackSetGain(int,float);
}

extern "C" {
void PlayTrackSetResult(int,unsigned char);
}

extern "C" {
void PlayTrackSetKind(int,unsigned char);
}

extern "C" {
void PlayTrackSetFlag10(int,int);
}

extern "C" {
void PlayTrackSetFlag11(int,unsigned char);
}

extern "C" {
void SpchIGSetTackler(int);
}

extern "C" {
void SpchIGSetPassCatcher(int);
}

extern "C" {
void SpchIGSetTurnoverPlayer(int);
}

extern "C" {
void ScrmStatAddTeamGiveaway(unsigned short,int);
}

extern "C" {
float ScrmGetLineToGain(void);
}

extern "C" {
int ScrmTestPlayFlag(int);
}

extern "C" {
int ScrmGetScoreGoal(int *);
}

extern "C" {
int ScrmGetTeamScore(int);
}

extern "C" {
void ScrmSetPlayResult(const ScrmPlayResult_t *);
}

extern "C" {
void ScrmResetPlaySpot(void);
}

extern "C" {
void ScrmStatEndPlay(ScrmPlayResult_t *);
}

extern "C" {
void ScrmPlaceBallForDrive(int);
}

extern "C" {
void ScrmSaveFieldFlip(void);
}

extern "C" {
void ScrmChangePossession(int);
}

extern "C" {
void ScrmSetPlayTurnovers(int);
}

extern "C" {
void ScrmSetDown(int);
}

extern "C" {
void ScrmSetFirstDownLine(void);
}

extern "C" {
void ScrmSetLineToGain(float);
}

extern "C" {
void ClockRuleStopGameClock(ScrmPlayResult_t *);
}

extern "C" {
void PlayTrackRegister(void);
}

extern "C" {
int HotspotPollCaptured(void);
}

extern "C" {
void ScrmSetMarkerSpot(FieldPoint_t);
}

extern "C" {
unsigned char ReplayCamIsActive(void);
}

extern "C" {
unsigned char CamPlayWasOrbitToggled(void);
}

extern "C" {
int EnvGetEVTL(void);
}

extern "C" {
float EnvGetEVPL(void);
}

extern "C" {
float EnvGetEVPF(void);
}

extern "C" {
float EnvGetEVWD(void);
}

extern "C" {
float EnvGetEVWL(void);
}

extern "C" {
int EnvGetEVDS(void);
}

extern "C" {
float EnvGetEVED(void);
}

extern "C" {
int EnvIsENVFSet(void);
}

extern "C" {
void ScreenTintSetActive(int index, unsigned char value);
}

extern "C" {
void ScreenTintSetMode(int index, int value);
}

extern "C" {
void ScreenTintFadeTo(int index, unsigned int color, float value, unsigned int count);
}

extern "C" {
extern unsigned char _Stadium_aScreenTints[][4];
}

extern "C" {
extern int _Stadium_aiScreenTintModes[];
}

extern "C" {
void EnvSelect(int id);
}

extern "C" {
void EnvRelease(void);
}

extern "C" {
void LevelLoad(void);
}

extern "C" {
void GlowInit(void *owner);
}

extern "C" {
void GlowSetScale(float value);
}

extern "C" {
extern char File_EnvrnmtStr[];
}

extern "C" {
extern Vec3_t _Stadium_avLightDirs[];
}

extern "C" {
extern Vec3_t _Stadium_avSunPositions[];
}

extern "C" {
extern unsigned char _Stadium_aGamebreakerTints[][4];
}

extern "C" {
void AnimStSetStateWeight(void *p, float from, float to, unsigned short key, int type, void *pSource);
}

extern "C" {
float AnimSeqGetOpcodeTime(void *pScript, int key);
}

extern "C" {
float AnimSeqGetTime(AnimSeq_t *p);
}

extern "C" {
void PlyrPoseClearBlend(PlyrObj_t *pObject);
}

extern "C" {
void AnimStProcess(void *p, AnimHeader_t *pObject, AnimChannel_t *pRecords, void *pOwner, float step);
}

extern "C" {
int MathAngleDiff(int from, int to);
}

extern "C" {
extern float _DefReact_afFastTurnThreshold[];
}

extern "C" {
extern float _DefReact_afTurnThreshold[];
}

extern "C" {
extern float _DefReact_fTurnMinDist;
}

extern "C" {
extern float _DefReact_fTurnMaxDist;
}

extern "C" {
extern float _DefReact_fTurnMaxAngle;
}

struct AnimFrameKeys_t;

struct StrippedKeyRecord_t {
    short mUnknown0;
    char pad2[6];
    float mUnknown8;
    unsigned char mUnknownC;
    char padD[0x1F];
    AnimFrameKeys_t *mpKeys2C;
    char pad30[4];
    float mUnknown34;
    unsigned char mUnknown38;
    char pad39[0x1F];
    void *mpUnknown58;
};


extern "C" {
int CarrierSpinGetFacing(PlyrInfo_t *p);
}

extern "C" {
extern float _DefReact_fFacingTargetAngle;
}

extern "C" {
float MathInverse(float value);
}

extern "C" float PlayTrackGetFlag10Rate(void);

extern "C" {
float PlayTrackGetResult5Rate(void);
}

extern "C" {
extern void (*_DefReact_apParamFuncs[11])(PlyrInfo_t *p, PlyrInfo_t *pOther, int index,
                                 DefReactParams_t *pParams);
}

extern "C" {
float PlayTrackGetFlag11Rate(void);
}

extern "C" {
float Vec2DistanceSqr(void *pA, void *pB);
}

extern "C" {
unsigned char AssignPlayInfoGetSpotIndex(void);
}

extern "C" {
float PlyrMoveGetRatedSpeed(PlyrInfo_t *p, float a, float b);
}

extern "C" {
extern unsigned int _DefReact_uInRangeDistSqr;
}

extern "C" {
void ParticleTrailSetTeamColor(PlyrInfo_t *p);
}

extern "C" {
void ParticleTrailSetTint(ParticleTrailSet_t *p, float a, float b, float c);
}

extern "C" {
int GamebreakerFind(DbCursor *pCursor, int key, int *pResult);
}

extern "C" {
void GamebreakerRead(DbCursor *pCursor, GamebreakerTeamState_t *pOut);
}

extern "C" {
void HudSetGameBreakerMeter(int a, float t, int b, int direct);
}

extern "C" {
void HudHidePressPrompt(int team);
}

extern "C" {
void SndgMusicWaitForStart(int frames);
}

extern "C" {
extern void (*_Gamebreaker_apApplyFns[2])(int team);
}

extern "C" {
extern float _Gamebreaker_fOffBoostRating4;
}

extern "C" {
extern float _Gamebreaker_fOffBoostRating3;
}

extern "C" {
extern float _Gamebreaker_fOffBoostRating0;
}

extern "C" {
extern float _Gamebreaker_fOffBoostRating6;
}

extern "C" {
extern float _Gamebreaker_fOffBoostRating1;
}

extern "C" {
extern float _Gamebreaker_fOffBoostRating2;
}

extern "C" {
extern float _Gamebreaker_fOffBoostRating7;
}

extern "C" {
extern float _Gamebreaker_fDefBoostRating4;
}

extern "C" {
extern float _Gamebreaker_fDefBoostRating8;
}

extern "C" {
extern float _Gamebreaker_fDefBoostRating0;
}

extern "C" {
extern float _Gamebreaker_fDefBoostRating5;
}

extern "C" {
extern float _Gamebreaker_fDefBoostRating9;
}

extern "C" {
extern int _Gamebreaker_aiLeadLevels[2];
}

struct GamebreakerRecord_t;

extern "C" {
int ScrmIsNearWin(int team);
}

extern "C" {
int ScrmIsOpponentNearWin(int team);
}

/* 12-byte per-event records of the table at 0x80297E84. */
struct GamebreakerAward_t {
    unsigned int mUnknown0;
    unsigned int mUnknown4;
    unsigned char mUnknown8;
    unsigned char mUnknown9;
};

extern "C" {
void SndgEventSetMusicHold(int a);
}


extern "C" {
int ScrmClassifyPosition(FieldPoint_t *pPos, float *pOut, int skipFlags);
}

extern "C" void PlayerObjSetDrawReady(unsigned char value);

extern "C" {
void SndgAmbPostCue(int type);
}

extern "C" {
void SndgMusicResume(void);
}

extern "C" {
int SndgCrowdTriggerEvent(int index, int unknown);
}

extern "C" {
extern float _GameSkill_afLevel2Blend[][2];
}

extern "C" {
extern float _GameSkill_afLevel1Blend[][2];
}

/* Block whose four floats at +0x18 GameSkillBoostEngageStrengths scales by the skill level. */
struct GameSkillParams_t {
    unsigned char mUnknown0[0x18];
    float mUnknown18;
    float mUnknown1C;
    float mUnknown20;
    float mUnknown24;
};

extern float _GameSkill_fLevel0Scale18;

extern float _GameSkill_fLevel0Scale1C;

extern float _GameSkill_fLevel0Scale20;

extern float _GameSkill_fLevel0Scale24;

extern float _GameSkill_fLevel0Factor;

extern float _GameSkill_fMoveDelayScale;

extern unsigned short _GameSkill_auTackleTurnLimit[3];

extern "C" float SyncRandGetFloat(int stream);

extern "C" {
extern AnimBlendList _PlyrHand_sBlendList;
}

struct Ball_t;

extern "C" {
PlyrInfo_t *PlyrFindNearest(Vec3_t *pPos, float *pOut, int team);
}

extern "C" {
int HotRtIsRouteEligible(unsigned char (*pEntries)[4]);
}

extern "C" {
void CharIKSolveCCD(PlyrIKChain_t *pChain, void *pResult, AnimPose_t *pPose, PlyrIKLimit_t *pLimits,
                 float *pTarget, int count);
}

extern "C" {
void CharIKSolveLookAt(PlyrIKChain_t *pChain, void *pResult, AnimPose_t *pPose, PlyrIKLimit_t *pLimits,
                 float *pTarget, int *pValue);
}

extern "C" {
extern int _PlyrIK_iSolveIterations;
}

extern "C" {
int CamLerp(float *pValue, float *pSpeed, float dest, float maxSpeed, float accel);
}

extern "C" {
extern PlyrIKJointSource_t _PlyrIK_aJoints[];
}

extern "C" {
extern Vec3_t _PlyrIK_avLerpAccel[];
}

extern "C" {
extern Vec3_t _PlyrIK_avLerpMax[];
}

extern "C" {
int PlaySetFindRow(PlayBookFormation_t *pObject, int index, const char **ppNames);
}

extern "C" {
extern const char *_PlayMotion_aSlotNames[2][5];
}

extern "C" {
int AssignIsPlayType14(void);
}



extern "C" {
float ScrmSpotGetLine(void);
}

extern "C" {
unsigned char ScrmGetTacklerInfo(void);
}

extern "C" {
int TeamPromptGetResult(void);
}

extern "C" {
unsigned char TeamPromptIsActive(void);
}

extern "C" {
void TeamPromptEnd(void);
}

extern "C" {
int ScrmHasFieldFlippedInPlay(void);
}

extern "C" {
void ScrmStatAddPenalty(unsigned short team, short yards, int handle);
}

extern "C" {
FieldPoint_t ScrmGetMarkerSpot(void);
}

extern "C" {
int PenaltyNextDown(int value);
}

extern "C" {
float PenaltyCalcLineToGain(float value);
}

/* The steering input at +544 of the player object: two enable flags, a
   facing change and a movement vector. */
struct PlyrSteerInput_t {
    unsigned char mTurn;
    unsigned char mMove;
    char mUnknown2[2];
    int mTurnAngle;
    Vec2_t mMove8;
};

extern "C" {
extern int _PlayCall_iLastHuddleScene;
}

extern "C" {
void PlayerLookGetBonuses(int unused, int id, unsigned short *pValues);
}

extern "C" {
short TutorialScaleCpuRating(int team, int unused, short value);
}

extern "C" {
short MiniGameAdjustRating(int team, int index, short value);
}

struct PlyrDbRecord_t {
    float mUnknown0;
    float mUnknown4;
    unsigned short mUnknown8;
    char mUnknown10[2];
    unsigned char mUnknown12;
    unsigned char mUnknown13;
    char mUnknown14[2];
    unsigned char mUnknown16;
    unsigned char mUnknown17;
    unsigned char mUnknown18;
    unsigned char mUnknown19;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
    unsigned char mUnknown22;
    unsigned char mUnknown23;
    unsigned char mUnknown24;
    unsigned char mUnknown25;
    unsigned char mUnknown26;
    char mUnknown27[21];
    char mUnknown48[21];
    char mUnknown69[1];
};

extern "C" {
void PlyrNameTagSetText(PlyrNameTag_t *p, const char *name);
}

extern "C" {
void BallSolveFallToHeight(Ball_t *pBall, float height, float *pTime, Vec3_t *pLanding);
}

extern "C" {
PlyrInfo_t *AssignFindNearestInCone(PlyrInfo_t *p, int team, int a, unsigned char count, int angle, float *pOut, int b);
}

extern "C" {
int CarrierMoveStart(PlyrInfo_t *p, int a);
}

extern "C" {
void TutorialSetMoveDone(int index, int value);
}

extern "C" {
void Vec3ScaleAcc(void *pOut, void *pV, float scale);
}

extern "C" {
void PlyrSetPendingMsg(PlyrInfo_t *p, PlyrStateMsg_t *pMessage, int value);
}

extern "C" {
int CarrierJukeStart(PlyrInfo_t *p, int a, int b, int c);
}

extern "C" {
int CarrierSpinStart(PlyrInfo_t *p, int a, int b, int c);
}

extern "C" {
void Vec2ScaleAcc(void *pPoint, void *pVelocity, float scale);
}

extern "C" {
int MathRLerp(int a, int b, float t);
}

extern "C" {
extern float _PlyrCtrl_fSwitchFarScale;
}

extern "C" {
extern float _PlyrCtrl_fSwitchNearScale;
}

extern "C" {
extern float _PlyrCtrl_fSwitchAheadWeight;
}

extern "C" {
extern float _PlyrCtrl_fSwitchDirBlend;
}

extern "C" {
extern unsigned char _PlyrCtrl_uHoldFrames;
}

extern "C" {
extern unsigned char _PlyrCtrl_bFirstSideMove;
}

extern "C" {
extern unsigned char _PlyrCtrl_bSecondSideMove;
}

extern "C" {
extern float _PlyrCtrl_fSideMoveAngle;
}

extern "C" {
void PlayerActionAnimSteerPassReady(PlyrInfo_t *p, int angle, float value);
}

extern "C" {
int PlayerActionAnimIsPassReady(PlyrInfo_t *p);
}

extern "C" {
int PlayerActionAnimIsPassPending(PlyrInfo_t *p);
}

extern "C" {
void AssignInputGet(int index, PlyrCtrlInput_t *pOut);
}

extern "C" {
void PlyrMoveStartHold(PlyrInfo_t *p);
}

struct EngineParamWords {
    int mUnknown0;
    int mUnknown4;
};

extern "C" {
int ReplayIsRecording(Replay_t *p);
}

extern "C" {
void ReplaySetHoldFlag(Replay_t *p, unsigned char value);
}

extern "C" {
int PauseRequestIsPending(void);
}

extern "C" {
void SpchIGResetPlayResult(void);
}

extern "C" {
int PlayerActionTryDive(PlyrInfo_t *p);
}

extern "C" {
void AssignInputSetMapping(int index, int value);
}

extern "C" {
void CamShotRequestStop(void);
}

extern "C" {
void PassIconsClearReplayFlag(void);
}

extern "C" {
int MiniGameJumpBallPickBall(PlyrInfo_t *p, unsigned char *pIndex);
}

extern "C" {
void GameEventFlagsReset(void);
}

extern "C" {
unsigned char GameEventFlagsSetFlag0(unsigned char value);
}

extern "C" {
unsigned char GameEventFlagsSetFlag3(unsigned char value);
}

extern "C" {
unsigned char GameEventFlagsPollFlag2Hold(void);
}

extern "C" {
void ModelLodSetBudgets(EngineParamWords *pDesc, int count);
}

extern "C" {
extern unsigned char _PlyrCtrl_uPursuitMinAngle;
}

extern "C" {
extern unsigned char _PlyrCtrl_uPursuitMaxAngle;
}

extern "C" {
extern short _PlyrCtrl_iPursuitMinDist;
}

extern "C" {
extern short _PlyrCtrl_iPursuitMaxDist;
}

extern "C" {
extern short _PlyrCtrl_iPursuitAngleSlack;
}

extern "C" {
extern short _PlyrCtrl_iPursuitRangeSlack;
}

extern "C" {
void BallRestAtAngles(Ball_t *pBall, int *pAngles);
}

/* Request status that SndStreamGetPosition has SNDSTRM_requeststatus write (the 16-byte
   SndStreamRequestStatus_t of include/engine/sndstrm.h). */
struct SndStreamRequestStatus_t {
    int mUnknown0;
    int mUnknown4;
    char mUnknown8[8];
};

extern "C" {
void PlyrRouteShow(int on, int team, int index);
}

extern "C" {
void PlyrRouteShowHighlighted(int a, int team, int index);
}

extern "C" {
int SndgChannelGetStream(int idx);
}

extern "C" {
void PlyrStarPlace(PlyrStar_t *item, Vec3_t *point);
}

extern "C" {
void SndStreamGetPosition(int a, SndStreamRequestStatus_t *pPosition);
}

extern "C" {
void AssignEngageSysReset(void);
}

extern "C" {
void BallPrimeKickUp(Ball_t *pBall);
}

extern "C" {
void BallSetSpinMode(Ball_t *pBall, int a);
}

extern "C" {
void ScoringLogReset(void);
}

extern "C" {
void ScrmSetPlayTurnovers(int value);
}

struct PreGameIntroScene_t;

extern "C" {
void AnimStCutToCurrentState(void *pA, void *pB, void *pC, PlyrInfo_t *p);
}

extern "C" {
void SpchIGPurgeChannel(int index);
}

extern "C" {
void ParticleTrailResetAll(void);
}

extern "C" {
void PauseRequestCancel(void);
}

extern "C" {
unsigned int TutorialGetLesson(void);
}

extern "C" {
void ClockRuleNextPeriod(void);
}

extern "C" {
void ScrmSetSetupDepth(int team, float a, float b);
}

extern "C" {
void HudStart(void);
}

extern "C" {
int SpchIGGetTeamSceneSpeaker(int index);
}

extern "C" {
void CamMainMsg(GameCamera_t *pCamera, int msg, int arg);
}

extern "C" {
void ScrmStartPlay(void);
}

extern "C" {
void ScrmPlaceBallForDrive(int a);
}

extern "C" {
int ScrmAllowsAudibles(void);
}

extern "C" {
void HudShowEvent31(int index);
}

extern "C" {
extern unsigned char _PreGame_bOutroFadeStarted;
}

extern "C" {
extern float _PreSnap_afMenuTimer[2];
}

extern "C" {
void SpchIGUpdatePreSnap(void);
}

extern "C" {
int ScrmOffenseAllPlaced(void);
}

extern "C" {
void SpchIGPickTeamPlayer(int side);
}

extern "C" {
void SpchIGResetPreSnap(void);
}

extern "C" {
unsigned char GameEventFlagsSetFlag4(unsigned char value);
}

extern "C" {
void RouteArrowSetEnabled(int value);
}

extern "C" {
void ParticlesResetEvents(void);
}

extern "C" {
void ScrmAlignTeam(int team);
}

extern "C" {
void ScrmSpotReset(void);
}

extern "C" {
void HudShowPressPrompt(int team);
}

extern "C" {
void ScrmClearDriveBallPlaced(void);
}

extern "C" {
void SpchIGEndPreSnap(void);
}

extern "C" {
unsigned char InGameStateSetActive(unsigned char value);
}

extern "C" {
void ChallengeSendGoalList(int flag);
}

extern "C" {
void HudHideEvent3D(int index);
}

extern "C" {
extern unsigned char _PreSnap_uRumbleOnTime;
}

extern "C" {
extern unsigned char _PreSnap_uRumbleOffTime;
}

extern "C" {
extern unsigned char _PreSnap_uRumbleDuration;
}

extern "C" {
float Vec3DistanceSqrToSegment(Vec3_t *pA, Vec3_t *pB, Vec3_t *pC);
}

extern "C" {
int PlayerCutGetAnimTime(PlyrInfo_t *p);
}

extern "C" {
int PlayerCutGetTimeLeft(PlyrInfo_t *p);
}

extern "C" {
int PlayerCutGetAnimLength(unsigned char cut);
}

extern "C" {
void PlayerCutGetAnimOffset(int cut, unsigned char kind, int angle, FieldPoint_t *pOut);
}

extern "C" {
void GetOpenGetRunOnPoint(PlyrInfo_t *p, FieldPoint_t *pOut);
}

extern "C" {
float AssignGetPassSpeed(PlyrInfo_t *p, PlyrInfo_t *pOther, float scale, short *pCount);
}

extern "C" {
void AssignPassGetCatchPoint(Ball_t *pBall, Vec3_t pos, Vec3_t velocity, float speed, int angle, float time,
                 Vec3_t *pOut, PlyrInfo_t *p);
}

extern "C" {
float ScrmGetSpotLimitX(void);
}

extern "C" {
void GameSetupInit(void);
}

extern "C" {
void ReplayStopAndClear(Replay_t *p);
}

extern "C" {
void PlyrMgrResetAll(void);
}

extern "C" {
void BigObjNotifyTypes(unsigned int flags);
}

extern "C" {
void InGamePlayCallClearSaved(void);
}

extern "C" {
void SndgEventSetMusicHold(int value);
}

extern "C" {
void SndgMusicExitMode(int pauseAfter);
}

extern "C" {
void SpchIGEndSceneLine(void);
}

extern "C" {
unsigned char SpchIGIsSceneLineActive(void);
}

extern "C" {
void SpchIGResumeChannel(int index);
}

extern "C" {
void PlayTrackReset(void);
}

extern "C" {
void ClockRuleClearFlags(unsigned int mask);
}

extern "C" {
void ClockRuleResetFlags(void);
}

extern "C" {
void DriveLogInit(void);
}

extern "C" {
void ScoringLogInit(void);
}

extern "C" {
void ScrmResetGame(int a);
}

extern "C" {
void ScrmSetSnapOffense(int value);
}

extern "C" {
int DbMttsClearGameTables(void);
}

extern "C" {
int DbFnigSetCshg(int value);
}

extern "C" {
int DbFnigSetCsag(int value);
}

/* 8-byte records of the three 50-entry lists at 0x8030FF40 (one per side
   plus a shared list), as SortListAdd fills them. */


extern "C" {
void InGameStateReset(void);
}

extern "C" {
void InGameStateClearActive(void);
}

extern "C" {
void BallPlaceAtSpot(void);
}

extern "C" {
void ClockRuleSetTwoMinuteFlags(void);
}

extern "C" {
void ClockRuleSetTwoMinuteFlag(void);
}

extern "C" {
void GameEventFlagsInit(void);
}

extern "C" {
void GameEventFlagsShutdown(void);
}

extern "C" {
void PlayerActionAnimBuildAlignCommand(PlyrInfo_t *p, Block_800DE3B0 *pBlock, int key, void *pData, int angle,
                 Entry_800DE51C *pRecord);
}

extern "C" {
extern int _PlyrSwing9_aiJointLimits[10][3][2];
}

extern "C" {
extern int _PlyrSwing5_aiJointLimits[6][3][2];
}

extern "C" {
extern float _PlyrSwing_fSwing9SwayScale;
}

extern "C" {
extern float _PlyrSwing_fSwing9TiltScale;
}

extern "C" {
extern float _PlyrSwing_fSwing9Damping;
}

extern "C" {
extern float _PlyrSwing_fSwing5SwayScale;
}

extern "C" {
extern float _PlyrSwing_fSwing5TiltScale;
}

extern "C" {
extern float _PlyrSwing_fSwing5Damping;
}

extern "C" {
void PlayerActionAnimUpdatePairAlign(PlyrInfo_t *p, Block_800DE3B0 *pBlock);
}

extern "C" {
void PlayerActionAnimMirrorAlign(PlyrInfo_t *p, AnimStStateData_t *pRecord);
}

extern "C" {
int AnimChanIsMirrored(AnimChannel_t *pChannel);
}

extern "C" {
extern float _PlyrContact_fWallFacingAngle;
}

extern "C" {
extern float _PlyrContact_fWallReach;
}

extern "C" {
extern float _PlyrContact_fWallReachLong;
}

extern "C" {
void PlyrContactSendStumble(PlyrInfo_t *p, int kind);
}

extern "C" {
int PlyrContactSendCarrierAction(PlyrInfo_t *p, int kind);
}

extern "C" {
extern float _PlyrSurface_afMomentum[14];
}

extern "C" {
extern float _Surface_afCoverage[14];
}

extern "C" {
extern short _PlyrContact_iSlipRatingMax;
}

extern "C" {
extern float _PlyrContact_fSlipFallChance;
}

extern "C" {
extern float _PlyrContact_fSlipStumbleChance;
}

extern "C" {
extern float _PlyrContact_fEvenHitMaxAngle;
}

extern "C" {
extern float _PlyrContact_fEvenHitSideMinAngle;
}

extern "C" {
extern float _PlyrContact_fEvenHitSideMaxAngle;
}

extern "C" {
extern float _PlyrContact_fEvenHitSidelineMargin;
}

extern "C" {
void SndgSpchSetPlayFlags(int kind);
}

extern "C" {
int PlyrContactSendPush(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

extern "C" {
int LooseBallIsIdleOrKind2(PlyrInfo_t *p);
}

extern "C" {
int PlyrBallReleaseGetFramesSince(PlyrInfo_t *p);
}

extern "C" {
int PlyrBallReleaseGetRoughingFrames(PlyrInfo_t *p);
}

extern "C" {
int PlyrTakeHandoffIsDone(PlyrInfo_t *p);
}

extern "C" {
int PlyrHitImpactResolveMash(PlyrInfo_t *p, int a);
}

extern "C" {
int AssignIsLaneClear(PlyrInfo_t *p, PlyrInfo_t *pOther, PlyrInfo_t **ppBlocker);
}

extern "C" {
void ScrmSpotRecordHit(PlyrInfo_t *p, int *pValue);
}

extern "C" {
void PossTryFumble(PlyrInfo_t *p, PlyrInfo_t *pTackler);
}

extern "C" {
float Vec2DistanceSqr(void *, void *);
}

extern "C" {
extern PlyrInfo_t *_PlyrContact_apTacklers[7];
}

extern "C" {
extern float _PlyrContact_fBallNearRange;
}

extern "C" {
extern unsigned int _PlyrContact_uTackleChanceDivisor;
}

extern "C" {
extern float _PlyrContact_fStripChance;
}

extern "C" {
extern float _PlyrContact_fWallQueryAngle;
}

extern "C" {
extern float _PlyrContact_fWallQueryValue;
}

extern "C" {
extern float _PlyrContact_fWallSidelineMargin;
}

extern "C" {
extern float _PlyrContact_fBallApproachAngle;
}

extern "C" {
extern float _PlyrContact_fTackleRangeScale;
}

extern "C" {
extern float _PlyrContact_fDiveSpeedScale;
}

extern "C" {
extern float _PlyrContact_fDiveReachScale;
}

extern "C" {
extern float lbl_803ED6B4;
}

extern "C" {
extern float lbl_803ED6BC;
}

extern "C" {
FieldPoint_t ScrmGetTeamSetupSpot(int team);
}

extern "C" {
int AnimChanIsMirrored(AnimChannel_t *pRecord);
}

extern "C" {
void AnimChanSetMirrored(AnimChannel_t *pRecord, int value);
}

extern "C" {
float AnimSeqGetOpcodeTime(void *p, int key);
}

extern "C" {
void AnimSeqSetSpeed(void *p, float value);
}

extern "C" {
extern float _Player_afActionScale[];
}

extern "C" {
extern StateAnimList_t _PlyrTurnAnim_sState143List;
}

extern "C" {
extern StateAnimList_t _PlyrTurnAnim_sState144List;
}

extern "C" {
extern float _Turbo_fAheadBonus;
}

extern "C" {
extern float _Turbo_fSlottedBonus;
}

extern "C" {
extern float _Turbo_fFlaggedPenalty;
}

extern "C" {
extern float _Turbo_fStatePenalty;
}

extern "C" {
extern AnimFileStateAnimList_t *_PlyrTurnAnim_pTable;
}

extern "C" {
extern FieldPoint_t _PlyrTurnAnim_sTarget;
}

extern "C" {
extern int _PlyrTurnAnim_iTargetAngle;
}

extern "C" {
extern int _PlyrTurnAnim_iTurnDelta;
}

extern "C" {
extern float _PlyrTurnAnim_fSpeedRatio;
}

extern "C" {
extern unsigned char _PlyrTurnAnim_bBeyond;
}

extern "C" {
extern unsigned char _PlyrTurnAnim_bNoDrift;
}

extern "C" {
extern float _PlyrTurnAnim_fInPlaceTime;
}

extern "C" {
extern float _PlyrTurnAnim_fToTargetTime;
}

extern "C" {
extern float _PlyrTurnAnim_fFramesPerStep;
}

/* Turn in place towards a move direction; payload that AnimStGetStateData returns
   for the turn animations 143 and 144. */
struct PlyrTurnAnimData_t {
    unsigned char mBeyond;
    int mRate;
    short mFrames;
    short mSteps;
    int mRecord;
    int mUnknown10;
    int mUnknown14;
    int mUnknown18;
    float mStepX;
    float mStepY;
    FieldPoint_t mTarget;
    float mScale;
    AnimFileStateAnimInfo_t *mpInfo;
    int mTotal;
};

/* forward declarations (merge) */

extern "C" void PlayerMoveAnimUpdateState(PlyrInfo_t *p);

extern "C" void PlayerMoveAnimUpdateTurn(PlyrInfo_t *p);

extern "C" void PlayerAnimLoadResident(int id,int flag,void *data);

extern "C" int PlayerAnimUserOpcodeCallback(void *object,int event,unsigned int key);

extern "C" int PlayerAnimSkipOpcodeCallback(void *,int event,unsigned int);

extern "C" void PlayerAnimCacheInit(void);

extern "C" void PlayerAnimFrameCacheCreate(void);

extern "C" void PlayerAnimFrameCacheDestroy(void);

extern "C" void PlayerAnimLoadCoreFiles(int flag);

extern "C" void PlayerAnimPreloadAlloc(void);

extern "C" void PlayerAnimPreloadFiles(void);

extern "C" void PlayerAnimSysInit(int flag);

extern "C" void PlayerAnimSysShutdown(void);

extern "C" void PlayerAnimLoadInGameFiles(void);

extern "C" void PlayerAnimInGameHook(void);

extern "C" void PlayerAnimLoadFrontEndFiles(void);

extern "C" void PlayerAnimUnloadFrontEndFiles(void);

extern "C" int AnmsGetLeadPlayer(Object_8008FF28 *p,Record_8008FF28 *record);

extern "C" int PlayResultSeqStart(int value, int *pData);

extern "C" int AnmsCelebUpdate(int *p);

extern "C" void AnmsCelebStop(int *pData);

extern "C" void AnmsCelebGetTime(int *p);

extern "C" int AnimSeqDynSlotAcquire(AnmsSceneParams_t *pRequest, int *pSlot);

extern "C" int AnimSeqVirtualLoad(AnmsSceneParams_t *pRequest, void *pData, int size);

extern "C" void AnimSeqPushPlayersFromArea(AnmsCharacter_t *pCharacter, AnmsSeqBank_t *pActor, PlyrInfo_t *p);

extern "C" void AnmsClearObjectsFromArea(void);

extern "C" int AnmsPlaceCast(int index);

extern "C" void AnmsCastStartState(int index);

extern "C" AnmsSeqBank_t *AnmsGetSceneScript(int index);

extern "C" void AnmsStartSceneCamera(int index);

extern "C" void AnmsStopCamShot(int index);

extern "C" int AnmsGetCameraSpot(Vec3_t *pOut, AnmsCharacter_t *pCharacter, AnmsSeqBank_t *pActor, PlyrInfo_t *p, float time);

extern "C" void AnmsPlaceBall(AnmsCharacter_t *pCharacter, AnmsActorProp_t *pEntry, BigObjInst *pBall);

extern "C" void AnmsPlaceBallObjects(int index);

extern "C" int AnmsStartBallAnims(int index);

extern "C" void AnmsStopBallAnims(int index);

extern "C" int AnmsBindCastProps(int index);

extern "C" void AnimSeqReleaseTaggedBalls(int index);

extern "C" int AnmsSetupCastBalls(AnmsCharacter_t *pCharacter, AnmsSeqBank_t *pActor);

extern "C" int AnmsGetRemainingTime(int index, float *pOut);

extern "C" int AnmsShouldEndEarly(void);

extern "C" void AnmsCastDisableCollision(int index, int force);

extern "C" void AnmsCastEnableCollision(int index);

extern "C" void AnmsGetStartSpot(AnmsCharacter_t *pCharacter, AnmsSeqBank_t *pActor, PlyrInfo_t *p, Vec3_t *pOut, int *pAngle);

extern "C" int AnmsSyncSave(void *p, void *pBuffer);

extern "C" int AnmsSyncRestore(void *p, void *pBuffer);

extern "C" int AnmsSyncGetSize(void *p);

extern "C" int AnmsSyncCompare(void *p, void *q);

extern "C" float AnmsGetCameraDistance(PlyrInfo_t *p, GameCamera_t *pCamera);

extern "C" void AnmsHideOccluders(int index, int active);

extern "C" void AnmsSetCastScale(AnmsCharacter_t *pCharacter, int enable);

extern "C" void AnmsLoadBanks(void);

extern "C" void AnmsUnloadBanks(void);

extern "C" void AnmsInit(void);

extern "C" void AnmsReset(void);

extern "C" int AnmsFindFreeScene(void);

extern "C" int AnmsIsSceneActive(unsigned char index);

extern "C" int AnmsIsScenePlaying(unsigned char index);

extern "C" int AnmsIsSceneLoaded(unsigned char index);

extern "C" int AnmsUpdateScene(int index);

extern "C" int AnmsStartScene(AnmsSceneParams_t *pParams, void *pBuffer, int size);

extern "C" void AnmsCastStartedScene(int handle);

extern "C" int AnmsRequestScene(AnmsSceneParams_t *pRequest);

extern "C" void AnmsReleaseCastStates(int team);

extern "C" void AnmsEndScene(int handle);

extern "C" void AnmsLoad(void *p);

extern "C" void AnmsUnload(void);

extern "C" int AnmsGetCastSpot(AnmsCharacter_t *pCharacter, PlyrInfo_t *p, PlyrInfo_t *pRef, unsigned short frameIndex, Vec3_t *pOut, int *pAngle);

extern "C" int AnmsGetPlayerFacing(PlyrInfo_t *p);

extern "C" AnmsSeqBank_t *AnmsGetScript(int a, int b);

extern "C" AnmsCharacter_t *AnmsGetScene(unsigned int index);

extern "C" void *AnmsGetSceneAttachments(unsigned int index);

extern "C" void AnmsSetContextValue(int index, short value, PlyrInfo_t *p);

extern "C" int AnmsGetContextValue(int index);

extern "C" int AnmsGetBallMode(void);

extern "C" Ball_t *AnmsFindCastTag(AnmsSceneParams_t *pRequest, int id, Frame_800DF7CC **ppFrame, unsigned char *pFound);

extern "C" int AnmsCastClipHandler(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, void *pB, PlyrInfo_t *pC, unsigned int mode);

extern "C" int AnmsCelebGetScriptId(int index);

extern "C" int AnmsBankGetEntryParam(int kind, int index);

extern "C" int AnmsBankFindEntryParam(int kind, int value);

extern "C" int AnmsFindPoidPair(int key, int *pA, int *pB);

extern "C" int AnmsFindPlayerPair(int key, PlyrInfo_t **ppA, PlyrInfo_t **ppB);

extern "C" void AnmsCelebSetEnabled(unsigned short index, unsigned char value);

extern "C" void AnmsStopCastAnims(int handle);

extern "C" void AnimSeqDynSlotsReset(void);

extern "C" void AnmsPauseUnblock(void);

extern "C" void AnmsRestoreHudIcons(void);

extern "C" int AnmsIsCastOverride(void);

extern "C" void AnmsLoadBank(int index);

extern "C" void AnmsUnloadBank(int index);

extern "C" int AnmsGetBankScriptCount(int index);

extern "C" int AnmsGetBankFileBase(int index);

extern "C" int AnmsIsScenePaused(int index);

extern "C" int AnmsIsOverlayBusy(void);

extern "C" void AnmsPostOpcodeAudio(void);

extern "C" float AnmsGetSceneRemaining(int index);

extern "C" unsigned int AnmsGetOutlineCount(void);

extern "C" Vec3_t *AnmsGetOutlinePoint(int index);

extern "C" int AnmsCelebRollChance(int kind);

extern "C" int AnmsGetLineupId(unsigned int a, unsigned int b);

extern "C" void AnmsWaitSceneLoad(int index);

extern "C" void AnmsSetForceNoCollision(unsigned char value);

extern "C" PlyrInfo_t *AnmsPreviewCastLead(unsigned short id);

extern "C" int AnmsCelebCondCallback(unsigned int index, int operand, int value, unsigned short *pRow);

extern "C" int AnmsGetPlayKind(ScrmPlayResult_t *p);

extern "C" int AnmsGetPlayYards(ScrmPlayResult_t *p);

extern "C" int AnmsGetPlayOutcome(ScrmPlayResult_t *p);

extern "C" void AnmsBuildCondKeys(short *pValues, ScrmPlayResult_t *p);

extern "C" unsigned int AnmsFindCelebRows(short *pValues, ScrmPlayResult_t *p, CondTable_t *pTable, unsigned short **ppOut, unsigned int max);

extern "C" int AnmsCondRowGetId(CondTable_t *pTable, int index);

extern "C" void AnmsResetContext(AnmsContext_t *p);

extern "C" void AnmsSetPlayResult(ScrmPlayResult_t *value);

extern "C" void AnmsQueueEntryReset(AnmsQueueEntry_t *p);

extern "C" void AnmsQueueResetEntries(AnmsQueueEntry_t *p, int count);

extern "C" int AnimSeqQueueEntryStart(AnmsQueueEntry_t *p);

extern "C" int AnmsQueueEntryUpdate(AnmsQueueEntry_t *p);

extern "C" void AnmsQueueEntryEnd(AnmsQueueEntry_t *p);

extern "C" void AnmsQueueFlush(void);

extern "C" void AnmsSysInit(void);

extern "C" void AnmsQueueUpdate(void);

extern "C" void AnmsSysShutdown(void);

extern "C" int AnmsIsFixedCastTag(unsigned int id);

extern "C" int AnmsCastPickNearest(int key, AnmsSceneParams_t *pRequest, AnmsSeqBank_t *pActor, PlyrInfo_t *pObject, float range);

extern "C" int AnmsIsPlayerTaken(PlyrInfo_t *p, AnmsSceneParams_t *pRequest, unsigned int count);

extern "C" void AnmsGetReplayEventPlayer(int id, PlyrInfo_t **ppObject, unsigned short *pFound);

extern "C" void AnmsGetPlayersByRole(unsigned int position, PlyrInfo_t **ppOut, unsigned short *pCount);

extern "C" int AnimSeqListRoleCandidates(AnmsSeqBank_t *pActor, unsigned short index, PlyrInfo_t *pObject, PlyrInfo_t **ppOut, unsigned short *pCount);

extern "C" int AnmsIsPlayerReady(PlyrInfo_t *p);

extern "C" void AnmsClearPinnedPlayers(void);

extern "C" void AnmsSetPinnedPlayer(int index, int value);

extern "C" int AnmsGetPinnedPlayer(int index);

extern "C" int AnmsCastScene(AnmsSceneParams_t *pRequest, int flag);

extern "C" int AnmsIsCastReady(int index);

extern "C" int AnmsIsCameraReady(int index);

extern "C" PlyrInfo_t *AnmsGetSceneFirstPlayer(AnmsCharacter_t *pCharacter);

extern "C" PlyrInfo_t *AnmsGetSceneSecondPlayer(AnmsCharacter_t *pCharacter);

extern "C" int AnmsGetPinnedTagIndex(unsigned int id);

extern "C" int AnimPlaybackFindFree(void);

extern "C" int AnimPlaybackSlotAcquire(AnimPlayback_t *pPlayback, int *pSlot);

extern "C" AnmsScriptTable_t *AnimPlaybackGetTable(int index);

extern "C" void AnimPlaybackStartCamera(int index);

extern "C" int AnimPlaybackIsSkipped(void);

extern "C" int AnimPlaybackIsRunning(unsigned int index);

extern "C" void AnimPlaybackGetCameraSpot(int index, FieldPoint_t *pOut, int *pFlag);

extern "C" void AnimPlaybackSysInit(void *pData);

extern "C" void AnimPlaybackSysShutdown(void);

extern "C" int AnimPlaybackStart(AnimPlaybackParams_t *pParams);

extern "C" int AnimPlaybackUpdate(int index);

extern "C" void AnimPlaybackStop(int index);

extern "C" AnimPlayback_t *AnimPlaybackGet(unsigned int index);

extern "C" AnmsSeqBank_t *AnimPlaybackGetScript(unsigned int a, int b);

extern "C" void AnimPlaybackStopAll(void);

extern "C" void PlyrReachTrackWrist(PlyrInfo_t *p, Vec3_t *pOut, Data_80096E74 *pData);

extern "C" void PlyrReachHoldWrists(PlyrInfo_t *p);

extern "C" unsigned char PlyrReachIsActive(PlyrInfo_t *p);

extern "C" int PlyrReachSetWristTargets(PlyrInfo_t *p, float duration);

extern "C" void CatchAnimMirrorVector(Vec3_t *pOut, Vec3_t *pIn);

extern "C" int CatchAnimMirrorSide(int value);

extern "C" int CatchAnimMirrorAngle(int angle);

extern "C" void CatchAnimBuildMirrorTable(unsigned short count, int index);

extern "C" void CatchAnimFreeMirrorTable(int index);

extern "C" void CatchAnimFreeAllMirrorTables(void);

extern "C" void CatchAnimPackHandle(unsigned char kind, int handle, unsigned char *pHigh, unsigned char *pLow);

extern "C" void StateAnimListSetState(unsigned short id, int flag, int index);

extern "C" int CatchIsBallNotFreeFlight(PlyrInfo_t *p, Ball_t *pBall);

extern "C" int CatchIsNearSidelineFacingOut(PlyrInfo_t *p);

extern "C" void CatchAnimSetupSlide(PlyrInfo_t *p, Item_80097440 *pItem, Vec2_t *pTarget, Vec3_t *pPos, float time, int *pTurn, Ball_t *pBall);

extern "C" float CatchAnimComputeTiming(PlyrInfo_t *p, int handle, Ball_t *pBall, float *pScale, int *pTurn);

extern "C" int CatchAnimSearch(PlyrInfo_t *p, Vec3_t *pPos, int facing, unsigned char delay, Ball_t *pBall, int first, int last, float range, Block_800997F4 *pBlock, int filter, float *pZone, unsigned char loose, int kind, int side);

extern "C" int CatchAnimSearchReach(PlyrInfo_t *p, Vec3_t *pPos, int facing, unsigned char delay, Ball_t *pBall, int first, int last, int filter, unsigned char loose, int kind, int side);

extern "C" int CatchSyncOnRestore(void *p, int value);

extern "C" int CatchIsPlayerEligible(PlyrInfo_t *p);

extern "C" void CatchLoadAnimLists(int kind);

extern "C" void CatchSysInit(void);

extern "C" void CatchSysShutdown(void);

extern "C" void CatchLoadAnimsForPlayType(int value);

extern "C" int CatchFindAnim(PlyrInfo_t *p, Ball_t *pBall, int a, int mode, float range, Block_800997F4 *pBlock, int b, float *c, unsigned char d, unsigned char e);

extern "C" int CatchFindLeadInAnim(PlyrInfo_t *p, Ball_t *pBall, float range, Block_800997F4 *pBlock, int a, float *b, unsigned char c, int *pOutA, int *pOutB);

extern "C" void CatchFindReachAnim(PlyrInfo_t *p, Ball_t *pBall, int a, int mode, int b, unsigned char d, unsigned char e);

extern "C" int CatchFindLeadInReachAnim(PlyrInfo_t *p, Ball_t *pBall, unsigned char b, int *pOutA, int *pOutB);

extern "C" int CatchStartAnim(PlyrInfo_t *p, int handle, int kind);

extern "C" int CatchStartLeadInAnim(PlyrInfo_t *p, int handle, int b, int c, int kind);

extern "C" void CatchResetHeightBoost(PlyrInfo_t *p);

extern "C" float CatchAnimGetTime(int handle);

extern "C" int CatchAnimGetSide(int handle);

extern "C" int CatchAnimGetAngle(int handle);

extern "C" int CatchAnimStateUpdate(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int phase);

extern "C" int CatchAnimGetType(int handle);

extern "C" int CatchAnimIsSidelineRecord(int handle);

extern "C" int CatchAnimIsSpecialRecord(int handle);

extern "C" void CatchAnimUnpackHandle(int high, int low, void *pKind, int *pHandle);

extern "C" Item_8009A63C *CatchAnimGetRecord(int ref);

extern "C" int CatchIsInCatchAnim(PlyrInfo_t *p);

extern "C" void CatchToggleParity(void);

extern "C" int CatchCanUseLeadIn(PlyrInfo_t *p);

extern "C" int PlyrRollContestedCatch(PlyrInfo_t *p);

extern "C" void CatchResetSearch(void *p);

extern "C" void CatchUpComputeHandicap(void);

extern "C" void CatchUpInit(void);

extern "C" void CatchUpShutdown(void);

extern "C" void CatchUpRefresh(void);

extern "C" short CatchUpAdjustRating(int team, int index, short value);

extern "C" int CatchUpAdjustMoveTimer(PlyrInfo_t *p, int value);

extern "C" int CatchUpAdjustFumbleChance(int team, int value);

extern "C" int CatchUpAdjustDefendBallChance(int team, int value);

extern "C" signed char CatchUpAdjustReactDelay(int team, signed char value);

extern "C" int CatchUpAdjustTargetRoll(int team, int value);

extern "C" int CatchUpAdjustContactChance(int team, int value);

extern "C" void CelebrationBlockReset(CelebrationBlock_t *p);

extern "C" int CelebrationReplayStart(int value, int *pState);

extern "C" int CelebrationReplayUpdate(unsigned int *pState);

extern "C" void CelebrationReplayStop(int *pState);

extern "C" void CelebrationBlocksInstallReplay(CelebrationBlock_t *p);

extern "C" void CelebrationBlocksRemoveReplay(CelebrationBlock_t *p);

extern "C" int CelebrationBlocksTryStart(int value, int index);

extern "C" int CelebrationBlocksUpdate(int);

extern "C" int CelebrationBlockCompare(void *p, void *q);

extern "C" int CelebrationBlockSave(void *p, void *pBuffer);

extern "C" int CelebrationBlockLoad(void *p, void *pBuffer);

extern "C" int CelebrationBlockGetSaveSize(void *p);

extern "C" void CelebrationBlocksInit(void *pData);

extern "C" void CelebrationBlocksShutdown(void);

extern "C" void CelebrationBlocksSetEntry(int index, CelebrationBlockFns_t *pEntry);

extern "C" void CelebrationBlocksClearEntry(int index);

extern "C" unsigned int CelebrationBlockGetFrames(int index);

extern "C" void CelebrationBlocksStopAll(void);

extern "C" int CelebrationBlockIsActive(int index);

extern "C" int CelebrationBlocksIsReplayRunning(void);

extern "C" int CelebrationBlockExists(int index);

extern "C" void CelebrationSetReplayPrompt(int value);

extern "C" unsigned char CelebrationGetReplayPrompt(void);

extern "C" void CelebrationBlocksStartForPlay(int value);

extern "C" void CelebrationReplayScriptHook(int a, int b);

extern "C" float CelebrationBlockGetTimeLeft(int index);

extern "C" void CelebrationBlocksStartReplay(int value);

extern "C" void CelebrationSetReplayChannel(int value);

extern "C" void PlyrObjectInit(PlyrInfo_t *p, ObjModel_t *pBlock);

extern "C" PlyrInfo_t *PlyrRefGetPlayer(int *pRef);

extern "C" void PlyrRefSetPlayer(PlyrInfo_t *p, int *pRef);

extern "C" void PlyrRefSet(int *pRef, int a, int b, int c);

extern "C" void PlyrResetAnimKeys(PlyrInfo_t *p);

extern "C" void PlyrSetScale(PlyrInfo_t *p, float scale);

extern "C" void PlyrBuildWorldMatrix(float m[4][4], Vec3_t *pPos, int angle, float scale);

extern "C" void PlyrBuildInverseMatrix(float m[4][4], Vec3_t *pPos, int angle, float scale);

extern "C" void PlyrUpdateMatrices(PlyrInfo_t *p);

extern "C" void PlyrGetJointLocal(PlyrInfo_t *p, int joint, Vec3_t *pOut, void *pAngles);

extern "C" void PlyrGetJointWorldPos(PlyrInfo_t *p, int joint, Vec3_t *pOut, void *pAngles);

extern "C" void PlyrGetBallHoldTransform(PlyrInfo_t *p, Vec3_t *pOut, Quat_t *pRot);

extern "C" void PlyrGetJointBallTransform(PlyrInfo_t *p, Vec3_t *pOut, Quat_t *pRot, int joint);

extern "C" void PlyrCopyState(PlyrInfo_t *p, const PlyrInfo_t *pOther);

extern "C" void PlyrResetPose(PlyrInfo_t *p, int reset);

extern "C" int PlyrSyncComparePoseEntries(void *pA, void *pB);

extern "C" int PlyrSyncCompare(PlyrInfo_t *pA, PlyrInfo_t *pB);

extern "C" void PlyrApplyPose(PlyrInfo_t *p);

extern "C" int PlayerAnimStateStartBest(AnimFileStateAnimList_t *pTable, void *a, void *b, PlyrInfo_t *pRecord, unsigned short c);

extern "C" int PlayerAnimStateDefault(AnimFileStateAnimList_t *pTable, unsigned short c, void *a, void *b, PlyrInfo_t *pRecord, unsigned int count);

extern "C" signed char PlayerAnimTablePickRandomBest(AnimFileStateAnimList_t *pTable, const unsigned char *pValues);

extern "C" int PlayerAnimTablePickBest(AnimFileStateAnimList_t *pTable, const unsigned char *pValues);

extern "C" void PlayerAnimStateFillDefaults(int (**pCallbacks)(AnimFileStateAnimList_t *, unsigned short, void *, void *, PlyrInfo_t *, unsigned int), unsigned int count);

extern "C" float PlayerAnimSlotFindValue(PlyrInfo_t *p, int id);

extern "C" int PlyrTrackSetEntry(Entry_8009C684 *pEntry, PlyrIKEntry_t *pEntries, void (*pCallback)(PlyrInfo_t *, Vec3_t *, void *), int b, int c);

extern "C" int PlyrTrackIsOutsideLimit(Vec3_t *pVec);

extern "C" unsigned char PlyrTrackCheckHeadLimit(PlyrInfo_t *p, PlyrTrack_t *pBlock);

extern "C" unsigned char PlyrTrackUpdate(PlyrInfo_t *p, PlyrTrack_t *pBlock);

extern "C" void PlyrTrackTargetJoint(void *p, Vec3_t *pOut, int *pRef);

extern "C" void PlyrTrackTurnBone(PlyrInfo_t *p, Vec3_t *pTarget, int bone);

extern "C" void PlyrTrackApplyHeadTurn(PlyrInfo_t *p);

extern "C" void PlyrTrackGetHeadPos(PlyrInfo_t *p, Vec3_t *pOut);

extern "C" void PlyrTrackApplyHands(PlyrInfo_t *p);

extern "C" unsigned char *PlyrTrackStartHead(PlyrInfo_t *p, void (*pCallback)(PlyrInfo_t *, Vec3_t *, void *), int a, int b);

extern "C" void PlyrTrackUpdateAll(PlyrInfo_t *p);

extern "C" void PlyrTrackRelease(PlyrInfo_t *p, PlyrTrack_t *pBlock, int a);

extern "C" void PlyrTrackHeadOnJoint(PlyrInfo_t *p, int ref, int joint, int a, int b);

extern "C" void PlyrTrackInit(PlyrTrack_t *pBlock, AnimPose_t *pPose);

extern "C" void PlyrTrackDisable(PlyrInfo_t *p, PlyrTrack_t *pBlock, int a);

extern "C" void PlyrTrackEnable(void *p, int *pState);

extern "C" int PlyrTrackIsInView(PlyrInfo_t *p, PlyrInfo_t *pOther, int limit);

extern "C" void PlyrTrackPickLookTarget(PlyrInfo_t *p);

extern "C" void PlyrTrackStopLook(PlyrInfo_t *p);

extern "C" int PlyrTrackUpdateLook(PlyrInfo_t *p);

extern "C" int PlyrTrackLookAtPlayer(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" int GameClockTimerIsExpired(GameClockTimer_t *p);

extern "C" void GameClockTimerDecrement(GameClockTimer_t *p);

extern "C" void GameClockTimerCountDown(GameClockTimer_t *p, unsigned int time);

extern "C" void GameClockTimerIncrement(GameClockTimer_t *p);

extern "C" void GameClockTimerCountUp(GameClockTimer_t *p, unsigned int time);

extern "C" void GameClockInit(int a, int b);

extern "C" int GameClockUpdate(unsigned int time);

extern "C" void GameClockSetPeriod(int state);

extern "C" int GameClockGetPeriod(void);

extern "C" void GameClockStartTimer(int index, int value);

extern "C" void GameClockStopTimer(int index);

extern "C" void GameClockPauseTimer(int index);

extern "C" void GameClockResumeTimer(int index);

extern "C" void GameClockSetTimer(int index, int value);

extern "C" void GameClockSetGameLength(int value);

extern "C" unsigned int GameClockGetTimerValue(int index);

extern "C" int GameClockGetTimerStart(int index);

extern "C" int GameClockGetTimerRate(int index);

extern "C" int GameClockIsTimerRunning(int index);

extern "C" int GameClockGetTimerTicks(int index);

extern "C" void DefCoverInterruptPlayer(PlyrInfo_t *p);

extern "C" void DefCoverInitReceivers(void);

extern "C" void DefCoverFlipFormation(int flag);

extern "C" int DefCoverComputeStrongSide(DefCoverData_t *p);

extern "C" void DefCoverClearState(DefCoverData_t *p);

extern "C" int DefCoverShouldSwitchMark(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" void DefCoverPreSnapInit(void);

extern "C" void DefCoverSetupFormation(int flag);

extern "C" void DefCoverRefreshStrongSide(void);

extern "C" void DefCoverStartPlay(void);

extern "C" void DefCoverUpdate(void);

extern "C" int DefCoverGetBallSituation(PlyrInfo_t *p);

extern "C" void DefCoverResetDefenders(void);

extern "C" void DefCoverSortReceivers(void);

extern "C" void DefCoverBuildZones(void);

extern "C" int DefCoverGetMode(void);

extern "C" int DefCoverGetStrongSide(void);

extern "C" void DefCoverGetZoneCenter(PlyrInfo_t *p, int index, FieldPoint_t *pOut);

extern "C" unsigned char DefCoverFindZoneReceivers(PlyrInfo_t *p, unsigned int index);

extern "C" PlyrInfo_t *DefCoverGetZoneReceiverByDepth(unsigned int index, FieldPoint_t *pOut);

extern "C" PlyrInfo_t *DefCoverGetZoneReceiverBySide(unsigned int index, int side, FieldPoint_t *pOut);

extern "C" int DefCoverIsZoneReceiver(PlyrInfo_t *p);

extern "C" int DefCoverGetZoneSideline(int index);

extern "C" int DefCoverIsFacingPlayer(PlyrInfo_t *p, PlyrInfo_t *pOther, int angle);

extern "C" int DefCoverIsBallInView(PlyrInfo_t *p, int angle);

extern "C" int DefCoverIsPlayingBall(PlyrInfo_t *p);

extern "C" float DefCoverGetInterceptTime(Vec3_t *p, Vec2_t *pVelocity, Vec3_t *pOther, float speed);

extern "C" int DefCoverRollPlayBall(PlyrInfo_t *p);

extern "C" void DefCoverScaleBallChance(unsigned int *pValue);

extern "C" int DefCoverGetLinebackerSet(void);

extern "C" int DefCoverIsLinebackerMatchup(void);

extern "C" int DefCoverIsAlignHeld(void);

extern "C" int DefCoverFindSwitchReceiver(PlyrInfo_t *p, PlyrInfo_t **ppOut);

extern "C" void DefCoverPredictSpot(PlyrInfo_t *p, FieldPoint_t *pOut, unsigned int distance, int predict);

extern "C" int DefCoverTryPlayLandingBall(PlyrInfo_t *p);

extern "C" int DefCoverRollAnticipate(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" int DefCoverIsMatchupMan(PlyrInfo_t *p);

extern "C" void DefPredSetResult(unsigned int value);

extern "C" unsigned int DefPredGetResult(void);

extern "C" void DefPredSetGuess(unsigned int value);

extern "C" unsigned int DefPredGetGuess(void);

extern "C" void DefPredScoreGuess(void);

extern "C" float DefPredGetRatingScale(int team,int unused,int index);

extern "C" void DefPredPostAudio(void);

extern "C" void DefPredApplyQbRunMod(void);

extern "C" void DefPredRefreshRatings(void);

extern "C" void LivePlayPhaseSetActive(LivePlayPhase *pObject);

extern "C" void PlayResultSetRef(int a, int *p, int value);

extern "C" void PlayResultInitState(PlayResultState_t *p);

extern "C" void PlayResultInit(PlayResultInfo_t *p);

extern "C" void PlayResultApplyEvents(PlayResultState_t *state,ScrmPlayResult_t *out);

extern "C" void PlayResultApplyDowns(PlayResultState_t *state,ScrmPlayResult_t *out);

extern "C" int PlayResultStepCanStart(void *unused);

extern "C" int PlayResultStepIsBusy(void *unused);

extern "C" void PlayResultStepFinish(void *context);

extern "C" void PlayResultAwardScore(ScrmPlayResult_t *pResult, unsigned char update);

extern "C" void PlayResultComputeGain(ScrmPlayResult_t *out);

extern "C" ScrmPlayResult_t *PlayResultSelect(ScrmPlayResult_t *pResult, ScrmPlayResult_t *pOther, unsigned char *pUpdate);

extern "C" void PlayResultSetSummaryKind(ScrmPlayResult_t *out);

extern "C" void PlayResultSysInit(void);

extern "C" void PlayResultSysShutdown(void);

extern "C" void PlayResultBuild(ScrmPlayResult_t *pResult, ScrmPlayResult_t *pSaved);

extern "C" int PlayResultStepPoll(void);

extern "C" void PlayResultCommit(ScrmPlayResult_t *result,ScrmPlayResult_t *input);

extern "C" void PlayResultBeginPostPlay(ScrmPlayResult_t *result,ScrmPlayResult_t *value);

extern "C" void PlayResultAddScore(int team, int delta);

extern "C" int PlayResultIsDone(void);

extern "C" void PlayResultSetSummaryFlag(int value);

extern "C" int PlayResultGetSummaryKind(void);

extern "C" void PlayResultClearEventBits(void);

extern "C" void PlayResultSetEventBit(int bit);

extern "C" unsigned char PlayResultTestEventBit(int bit);

extern "C" void StadiumSetupVenue4(void);

extern "C" void StadiumSetupVenue0(void);

extern "C" void StadiumSetupVenue3(void);

extern "C" void StadiumSetupVenue1(void);

extern "C" void StadiumSetupVenue9(void);

extern "C" void StadiumSetupVenue7(void);

extern "C" void StadiumSetupVenue2(void);

extern "C" void StadiumSetupVenue5(void);

extern "C" void StadiumSetupVenue6(void);

extern "C" void StadiumSetupVenue10(void);

extern "C" void StadiumSetupVenue11(void);

extern "C" void StadiumSetupVenue8(void);

extern "C" int StadiumIsCamPastEndLine(void);

extern "C" int StadiumCheckCamPastNearEnd(void);

extern "C" int StadiumCheckCamPastFarEnd(void);

extern "C" int StadiumGetResBase(void);

extern "C" void StadiumLoadConditions(void);

extern "C" void StadiumPollMiniGame(void);

extern "C" void StadiumSelectSetup(int mode);

extern "C" void StadiumUpdateWind(void);

extern "C" void StadiumInitEffects(void);

extern "C" void StadiumApplyScreenTint(int index, int count);

extern "C" void StadiumSetVenue(int value);

extern "C" void StadiumInit(void);

extern "C" void StadiumShutdown(void);

extern "C" void StadiumUpdate(float value);

extern "C" void StadiumSpawnEmitters(void);

extern "C" float StadiumGetSidelineX(void);

extern "C" float StadiumGetGoalLineY(void);

extern "C" float StadiumGetEndLineY(void);

extern "C" float StadiumGetSpotLimitX(void);

extern "C" float StadiumGetFirstDownInterval(void);

extern "C" void *StadiumGetGamebreakerTint(void);

extern "C" void *StadiumGetResDevice(void);

extern "C" int StadiumGetEnvObjResIndex(void);

extern "C" int StadiumGetLevelResIndex(void);

extern "C" int StadiumGetSkyResIndex(void);

extern "C" int StadiumGetFldObjResIndex(void);

extern "C" int StadiumGetDivotResIndex(void);

extern "C" int StadiumIsWindEnabled(void);

extern "C" int StadiumGetWeatherMode(void);

extern "C" float StadiumGetPrecipLevel(void);

extern "C" float StadiumGetPrecipFactor(void);

extern "C" int StadiumGetTempLevel(void);

extern "C" int StadiumGetWindDir(void);

extern "C" float StadiumGetWindLevel(void);

extern "C" float StadiumGetFogDensity(void);

extern "C" int StadiumGetFogColor(void);

extern "C" int StadiumGetSkyState(void);

extern "C" void *StadiumGetLightDir(void);

extern "C" Vec3_t *StadiumGetSunPos(void);

extern "C" int StadiumGetVenue(void);

extern "C" void StadiumReleaseEmitters(void);

extern "C" int StadiumShowsMarkerBeams(void);

extern "C" int StadiumShowsMarkerArrows(void);

extern "C" int StadiumGetEffectCount(int index);

extern "C" int StadiumGetCameraPreset(void);

extern "C" EnvFogSettings *StadiumGetFogSettings(void);

extern "C" int StadiumIsAnimTexGroupOn(int index);

extern "C" int StadiumHasCrowd(void);

extern "C" int PlyrOverlayAnimTableCallback(AnimFileStateAnimList_t *table, unsigned short key, void *record, AnimChannel_t *entries, PlyrInfo_t *p, unsigned int phase);

extern "C" int PlyrOverlayAnimPoseCallback(AnimFileStateAnimList_t *table, unsigned short key, void *record, AnimChannel_t *entries, PlyrInfo_t *p, unsigned int phase);

extern "C" int PlyrOverlayAnimIndexCallback(AnimFileStateAnimList_t *table, unsigned short key, void *record, AnimChannel_t *entries, PlyrInfo_t *p, unsigned int phase);

extern "C" int PlyrOverlayAnimCountActive(PlyrInfo_t *p);

extern "C" void PlyrOverlayAnimNotify(PlyrInfo_t *p, int a, int b);

extern "C" void PlyrOverlayAnimStopAll(PlyrInfo_t *p);

extern "C" void PlyrOverlayAnimLoad(void);

extern "C" void PlyrOverlayAnimSetActive(int value);

extern "C" void PlyrOverlayAnimRegisterCallbacks(void);

extern "C" int DefReactIsTurnKind(int value);

extern "C" int DefReactIsStateAllowed(PlyrInfo_t *p);

extern "C" int DefReactTryTurn(PlyrInfo_t *p, int angle, int unused);

extern "C" unsigned short PlyrTurnAnimSelectReact(AnimFileStateAnimList_t *table, PlyrInfo_t *p, AnimStStateData_t *block);

extern "C" void PlyrTurnAnimResetBlock(PlyrInfo_t *p, AnimStStateData_t *pBlock);

extern "C" void PlyrTurnAnimSetRateFromSpeed(PlyrInfo_t *p, AnimStStateData_t *pBlock);

extern "C" int PlyrTurnAnimKeyMatches(PlyrAnimKey_t *pA, PlyrAnimKey_t *pB);

extern "C" unsigned short PlyrTurnAnimSelectByAngle(AnimFileStateAnimList_t *pTable, PlyrInfo_t *p, AnimStStateData_t *pBlock);

extern "C" int PlyrTurnAnimCallback(AnimFileStateAnimList_t *table, unsigned short key, void *record, AnimChannel_t *entries, PlyrInfo_t *p, unsigned int phase);

extern "C" int DefReactGetInterceptAngle(PlyrInfo_t *p, PlyrInfo_t *pTarget, int reverse);

extern "C" int DefReactGetFlankAngle(PlyrInfo_t *p, PlyrInfo_t *pTarget);

extern "C" void DefReactParamsBoost(PlyrInfo_t *p, PlyrInfo_t *pOther, int index, DefReactParams_t *pParams);

extern "C" void DefReactParamsByState(PlyrInfo_t *p, PlyrInfo_t *pOther, int index, DefReactParams_t *pParams);

extern "C" void DefReactParamsByDistance(PlyrInfo_t *p, PlyrInfo_t *pOther, int index, DefReactParams_t *pParams);

extern "C" void DefReactParamsAlways(PlyrInfo_t *p, PlyrInfo_t *pOther, int index, DefReactParams_t *pParams);

extern "C" int DefReactTryStart(PlyrInfo_t *p, PlyrInfo_t *pOther, int kind, int level);

extern "C" int DefReactTestFirstInView(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther, DefReactCounts_t *pPair);

extern "C" int DefReactTestDecayChance(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther, DefReactCounts_t *pPair);

extern "C" int DefReactTestBothInView(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther, DefReactCounts_t *pPair);

extern "C" int DefReactTestByRole(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther, DefReactCounts_t *pPair);

extern "C" int DefReactTestNearFacing(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther, DefReactCounts_t *pPair);

extern "C" int DefReactTestEngaged(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther, DefReactCounts_t *pPair);

extern "C" int DefReactTestInRange(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther, DefReactCounts_t *pPair);

extern "C" int DefReactCanReact(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther, int index);

extern "C" int DefReactSteerStop(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther, DefReactCounts_t *pPair);

extern "C" int DefReactSteerToTarget(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState);

extern "C" int DefReactSteerIntercept(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState);

extern "C" int DefReactSteerFlank(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState);

extern "C" int DefReactSteerInterceptOnce(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState);

extern "C" int DefReactSteerFixedHeading(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState);

extern "C" int DefReactSteerLead(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState);

extern "C" int DefReactSteerMatchHeading(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState);

extern "C" int DefReactSteerNone(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState);

extern "C" void DefReactInitCounts(DefReactCounts_t *pPairs);

extern "C" void DefReactFreeCounts(DefReactCounts_t *pPairs);

extern "C" void DefReactOnOffenseMove(int kind, PlyrInfo_t *pTarget, PlyrInfo_t *pOther);

extern "C" int DefReactUpdate(PlyrInfo_t *p, int a, int b);

extern "C" void DefReactResetCounts(void);

extern "C" int DefReactIsTurning(PlyrInfo_t *p);

extern "C" void DefReactSelectInput(PlyrInfo_t *p);

extern "C" void DefReactSelectPursueInput(PlyrInfo_t *p);

extern "C" void DefReactValidate(PlyrInfo_t *p);

extern "C" int HandoffCamIsExchange(PlyrInfo_t *a, PlyrInfo_t *b);

extern "C" unsigned char HandoffCamGetDuration(PlyrInfo_t *p);

extern "C" int HandoffCamShouldEnd(void);

extern "C" void HandoffCamEnd(void);

extern "C" void HandoffCamStart(PlyrInfo_t *a, PlyrInfo_t *b);

extern "C" void HandoffCamUpdate(void);

extern "C" void HandoffCamReset(void);

extern "C" int HandoffCamIsActive(void);

extern "C" void GamebreakerSetTutorialHud(int value);

extern "C" PlyrInfo_t *GamebreakerPickCinemaPlayer(int team);

extern "C" void GamebreakerGetPlayers(int team, PlyrInfo_t **ppOut);

extern "C" int GamebreakerTypeToEffectMask(int value);

extern "C" void GamebreakerRefreshRatings(void);

extern "C" unsigned char GamebreakerRollStrength(int team);

extern "C" void GamebreakerApplyOffense(int team);

extern "C" void GamebreakerApplyDefense(int team);

extern "C" void GamebreakerUpdateOffense(int team);

extern "C" void GamebreakerUpdateDefense(int team);

extern "C" void GamebreakerRemoveOffense(int team);

extern "C" void GamebreakerRemoveDefense(int team);

extern "C" void GamebreakerStartCinematic(int team);

extern "C" void GamebreakerBeginActivation(int team);

extern "C" void GamebreakerPickCinemaSide(void);

extern "C" int GamebreakerSelectCinemaType(int team);

extern "C" void GamebreakerBoostRatings(int team);

extern "C" void GamebreakerInit(void);

extern "C" void GamebreakerShutdown(void);

extern "C" void GamebreakerUpdateActive(void);

extern "C" void GamebreakerActivate(int team);

extern "C" void GamebreakerDeactivate(int team);

extern "C" void GamebreakerCheckEarned(void);

extern "C" int GamebreakerGetLevelOneCount(int team);

extern "C" int GamebreakerGetLevelTwoCount(int team);

extern "C" void GamebreakerResetCounts(void);

extern "C" int GamebreakerGetTimerFlag(int team);

extern "C" int GamebreakerGetFumbleFlag(int team);

extern "C" int GamebreakerGetReactFlag(int team);

extern "C" int GamebreakerGetCatchFlag(int team);

extern "C" int GamebreakerGetSpeedFlag(int team);

extern "C" int GamebreakerGetEngageFlag(int team);

extern "C" int GamebreakerGetPassFlag(int team);

extern "C" int GamebreakerGetPursueFlag(int team);

extern "C" int GamebreakerGetPickFlag(int team);

extern "C" int GamebreakerGetShedFlag(int team);

extern "C" void GamebreakerUpdateEffects(void);

extern "C" int GamebreakerIsCutscenePlaying(void);

extern "C" int GamebreakerUpdateCutscene(void);

extern "C" short GamebreakerAdjustRating(int team, int unused, int index, short value);

extern "C" unsigned char GamebreakerUpdateAiTrigger(int team);

extern "C" int GamebreakerGetReadyId(int team);

extern "C" int GamebreakerGetReadyType(int team);

extern "C" int GamebreakerGetPlayMode(int team);

extern "C" int GamebreakerIsActive(int team);

extern "C" int GamebreakerIsLevelTwoActive(int team);

extern "C" int GamebreakerIsEarned(int team);

extern "C" int GamebreakerGetAiTrigger(int team);

extern "C" int GamebreakerIsAllowed(int team);

extern "C" int GamebreakerAnyFlagCleared(void);

extern "C" int GamebreakerIsPlayer(int team, PlyrInfo_t *p);

extern "C" void GamebreakerFadeScreenTint(void);

extern "C" void GamebreakerRestoreScreenTint(void);

extern "C" void GamebreakerOnReplayEnter(void);

extern "C" void GamebreakerOnReplayExit(void);

extern "C" void GamebreakerSetDisabled(int value);

extern "C" int GamebreakerIsDisabled(void);

extern "C" void GamebreakerEndCutscene(void);

extern "C" void GamebreakerOnEvent(int event, int team, PlyrInfo_t *p);

extern "C" int GamebreakerGetLevel(int team);

extern "C" void GamebreakerDeactivateAll(void);

extern "C" void GamebreakerSaveStates(void);

extern "C" void GamebreakerClearSavedStates(void);

extern "C" int GamebreakerGetSavedState(int team);

extern "C" int GamebreakerGetActivatingTeam(void);

extern "C" void GamebreakerSceneNullHook(void);

extern "C" int GamebreakerSceneRequestLoad(int a, int b, char *pBuffer, int size);

extern "C" void GamebreakerSceneAssignCast(unsigned int step);

extern "C" int GamebreakerSceneStartStep(void);

extern "C" void GamebreakerSceneResetPlayerStates(void);

extern "C" void GamebreakerSceneAllocBuffers(void);

extern "C" void GamebreakerSceneFreeBuffers(void);

extern "C" int GamebreakerSceneIsQueued(void);

extern "C" void GamebreakerSceneQueue(int mode);

extern "C" void GamebreakerSceneEnd(int skipPlayerReset);

extern "C" int GamebreakerSceneIsStepReady(void);

extern "C" int GamebreakerSceneIsRunning(void);

extern "C" void GamebreakerSceneStart(void);

extern "C" int GamebreakerSceneUpdate(void);

extern "C" void GamebreakerSceneResetCamera(void);

extern "C" void GamebreakerSceneHandOffBall(void);

extern "C" void GamebreakerScenePostEvent(int event, PlyrInfo_t *p);

extern "C" void GamebreakerSceneAdjustSpot(FieldPoint_t *pOut);

extern "C" char *GamebreakerSceneGetBuffer(int index);

extern "C" void GameEndStopScenes(void);

extern "C" void GameEndSetSingleBuffer(int value);

extern "C" void GameEndHideTeams(void);

extern "C" void GameEndShowTeams(void);

extern "C" void GameEndLoadScene(int a, int b);

extern "C" void GameEndLoadNextScene(void);

extern "C" void GameEndPlayLoadedScene(void);

extern "C" void GameEndCastScene(GameEndSlot_t *pEntries, int index);

extern "C" void GameEndPostSceneSpeech(GameEndSlot_t *pEntries, int index);

extern "C" void GameEndSceneOnBegin(GameEndSlot_t *pEntries, int index);

extern "C" void GameEndSceneOnEnd(GameEndSlot_t *pEntries, int index);

extern "C" void GameEndSelectScene(GameEndPhase *p);

extern "C" int GameEndSetupStoryScene(void *p);

extern "C" void GameEndClearPlayerMessages(void);

extern "C" void GameEndOnSkipEvent(int a, unsigned int value, float unused);

extern "C" void GameEndAdvanceScene(void);

extern "C" int GameEndIsScenePlaying(void);

extern "C" int GameEndIsNextSceneLoaded(void);

extern "C" void GameEndInitBuffers(void);

extern "C" void GameEndSetPhase(GameEndPhase *pObject);

extern "C" int GameEndStartSceneTable(void *p, float dt);

extern "C" int GameEndWaitSceneLoad(void *p, float dt);

extern "C" int GameEndUpdateScenes(void *p, float dt);

extern "C" int GameEndHandleChallenge(void *p, float dt);

extern "C" void GameEndStartExit(GameEndPhase *p, float dt);

extern "C" void GameEndOpenSummary(GameEndPhase *p);

extern "C" int GameEndWaitSummary(GameEndPhase *p, float dt);

extern "C" void GameEndStartFeatAwards(void *p);

extern "C" int GameEndShowFeatAwards(void *p, float dt);

extern "C" void GameEndStartLeaderScene(void *p);

extern "C" int GameEndUpdateLeaderScene(void *p, float dt);

extern "C" void GameEndCleanupPhase(void *p);

extern "C" float GameEndGetNearClip(GameEndPhase *p);

extern "C" void GameEndResetPlayerStates(void);

extern "C" void GameEndLoadLeaderScene(void);

extern "C" void GameEndSetupLeaderScene(void);

extern "C" int GameEndAllowsSimulation(GameEndPhase *p);

extern "C" int GameEndIsOutsideSummary(GameEndPhase *p);

extern "C" int GameEndGetSceneParity(void);

extern "C" void GameSkillReadOption(GameSkillState_t *p);

extern "C" void GameSkillInit(void);

extern "C" void GameSkillShutdown(void);

extern "C" void GameSkillRefresh(void);

extern "C" unsigned int GameSkillGetTeamLevel(int team);

extern "C" void GameSkillResetUserLevel(void);

extern "C" short GameSkillAdjustRating(int team, int index, short value);

extern "C" void GameSkillBoostEngageStrengths(int team, GameSkillParams_t *p);

extern "C" float GameSkillScaleEngageFade(int team, float value);

extern "C" unsigned int GameSkillScaleEngageOffense(int team, unsigned int value);

extern "C" int GameSkillGetBallReactFrames(int team);

extern "C" int GameSkillGetTargetReactFrames(int team);

extern "C" int GameSkillGetRethinkFrames(int team);

extern "C" int GameSkillGetPlayBallDelay(int team);

extern "C" int GameSkillGetJumpBallDelay(void);

extern "C" int GameSkillPassesCoverRoll(int a, unsigned int value);

extern "C" float GameSkillScaleCatchChance(PlyrInfo_t *p, float value);

extern "C" float GameSkillScaleJarChance(int team, float value);

extern "C" int GameSkillScaleContactChance(int team, int value);

extern "C" float GameSkillBoostCatchChance(int team, float value);

extern "C" float GameSkillOffsetCatchChance(PlyrInfo_t *p, float value);

extern "C" float GameSkillAdjustJarChance(int team, float value);

extern "C" int GameSkillScaleHitValue(PlyrInfo_t *p, int value);

extern "C" int GameSkillScalePursueDelay(PlyrInfo_t *p, int value);

extern "C" int GameSkillScaleHitReduction(int team, int value);

extern "C" void GameSkillScaleDefendChance(int team, unsigned int *pValue);

extern "C" float GameSkillGetPlayBallThreshold(int team);

extern "C" unsigned int GameSkillGetMoveBudget(int team);

extern "C" short GameSkillScaleMoveDelay(PlyrInfo_t *p, short value);

extern "C" int GameSkillGetTackleTurnLimit(PlyrInfo_t *p);

extern "C" void GameSkillAdjustDiveChance(PlyrInfo_t *p, float *pA, float *pB);

extern "C" void GameSkillScaleFumbleChance(PlyrInfo_t *p, int *pValue);

extern "C" int GameSkillAdjustContestedCatch(PlyrInfo_t *p, signed char value);

extern "C" int GameSkillGetPitchThreshold(PlyrInfo_t *p);

extern "C" short GameSkillScaleBlockRating(int team, short value);

extern "C" int GameSkillRollEngageGain(int team);

extern "C" float GameSkillJitterObstacleDistance(int team, float value);

extern "C" float GameSkillGetWideBlockScale(int team, int value);

extern "C" int GameSkillGetVisionAngle(int team, int flag);

extern "C" void GamePlayUpdateFreeze(float dt);

extern "C" void GamePlayUpdateControllers(float dt);

extern "C" void GamePlayUpdateSimulation(float dt);

extern "C" void GamePlayTickObjects(float dt);

extern "C" void GamePlayUpdateMotion(float dt);

extern "C" void GamePlayUpdateCollision(float dt);

extern "C" void GamePlayRunBrains(float dt);

extern "C" void GamePlayUpdateModels(float dt);

extern "C" void GamePlayInit(float dt);

extern "C" void GamePlayShutdown(void);

extern "C" void GamePlayUpdate(float dt);

extern "C" void GamePlaySetMode(int mode, float dt);

extern "C" int GamePlayGetMode(void);

extern "C" void GamePlayStartFreeze(float value);

extern "C" int PlyrHandAnimChannelCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pRecords, PlyrSlot_t *p, unsigned int phase);

extern "C" void PlyrHandSetPose(PlyrPosePart_t *pElements, int value, unsigned int duration, int index);

extern "C" void PlyrHandSetPoseFor(PlyrInfo_t *p, int value, unsigned int duration, int index);

extern "C" void PlyrHandSetPoseByKey(PlyrInfo_t *p, int key, unsigned int duration, int index);

extern "C" void PlyrHandOpcodeSetPose(PlyrInfo_t *p, int mirror);

extern "C" void PlyrHandOpcodeNull(PlyrInfo_t *p);

extern "C" void PlyrHandOpcodeSetBothPoses(PlyrInfo_t *p);

extern "C" int PlyrHandUpdateBlend(PlyrPosePart_t *pElements, unsigned int index);

extern "C" int PlyrHandGetPartIndex(PlyrPosePart_t *pElements, unsigned int index);

extern "C" void PlyrHandInitPose(PlyrObj_t *pObject, PlyrPosePart_t *pElement, int a);

extern "C" void PlyrHandLoadFrames(void);

extern "C" AnimBlendList *PlyrHandGetBlend(PlyrPosePart_t *pElements, unsigned int index);

extern "C" void PlyrHandAnimStart(PlyrSlot_t *p, int side, unsigned short key);

extern "C" void PlyrHandOpcodeStartAnim(PlyrInfo_t *p);

extern "C" void PlyrHandInitCallbacks(void);

extern "C" void GameTipOpen(unsigned int index);

extern "C" void GameTipSelectPending(void);

extern "C" void GameTipRumblePads(void);

extern "C" void GameTipShowPending(void);

extern "C" void GameTipMarkShown(int index, int team);

extern "C" void GameTipClearTriggered(int index, int team);

extern "C" void GameTipTrigger(int index, int team, PlyrInfo_t *p);

extern "C" void GameTipReset(void);

extern "C" void GameTipForceShow(int index);

extern "C" int GameTipWasShown(int index);

extern "C" int GameTipIsPending(void);

extern "C" int GameTipIsOpen(void);

extern "C" void GameTipClose(void);

extern "C" float GameTipGetMoveThreshold(void);

extern "C" void GameTipSetSuppressed(void);

extern "C" void GameTipClearSuppressed(void);

extern "C" void HotRtBuildMessages(PlyrInfo_t *p, PlyrStateMsg_t *pMessages);

extern "C" void HotRtInit(void);

extern "C" void HotRtShutdown(void);

extern "C" PlyrInfo_t *HotRtFindReceiver(void);

extern "C" int HotRtAssignReceiver(int unused);

extern "C" PlyrStateMsg_t *HotRtGetPlayerMessages(PlyrInfo_t *p);

extern "C" void HotRtClearTeam(int team);

extern "C" void HotRtCancel(int team);

extern "C" void HotRtApplyMessages(PlyrInfo_t *p, PlyrStateMsg_t *pMessages);

extern "C" int HotRtIsCalled(int team);

extern "C" void HotRouteClearOffenseCmd31(void);

extern "C" ResHoldItem_t *ResHoldFind(int key);

extern "C" int _ResHoldMatchKey(void *pItem, void *pContext, void *pResult);

extern "C" void ResHoldInit(int a, int count);

extern "C" void ResHoldShutdown(void);

extern "C" void ResHoldRelease(int key);

extern "C" void PlyrIKCopyJoints(PlyrIKChain_t *pChain, AnimPose_t *pPose, PlyrIKJointSource_t *pSource);

extern "C" void PlyrIKBlendJoints(PlyrIKChain_t *pChain, AnimPose_t *pPose, PlyrIKJointSource_t *pSource, float t);

extern "C" void PlyrIKSolveChain(PlyrIKEntry_t *p, void *pResult, float *pTarget);

extern "C" void PlyrIKUpdateEntry(PlyrIKEntry_t *p);

extern "C" void PlyrIKInit(void *pRes, unsigned int index, unsigned int count);

extern "C" void PlyrIKShutdown(void);

extern "C" void PlyrIKCreateChain(int index, void *p, const char *pNameA, const char *pNameB, int value);

extern "C" void PlyrIKClearEntries(PlyrIKEntry_t *p);

extern "C" void PlyrIKSetupEntry(PlyrIKEntry_t *p, int index, AnimPose_t *pPose, int b, int c);

extern "C" void PlyrIKSetTarget(PlyrIKEntry_t *pEntries, int index, Vec3_t *pTarget, unsigned int count);

extern "C" void PlyrIKReleaseTarget(PlyrIKEntry_t *p, int index, unsigned int count);

extern "C" void PlyrIKSetParams(PlyrIKEntry_t *p, int index, int *pValue);

extern "C" int PlyrIKIsActive(PlyrIKEntry_t *p, int index);

extern "C" void PlyrIKUpdate(PlyrIKEntry_t *p);

extern "C" int _CallbackListCreate(void *p, int value);

extern "C" int _CallbackListDestroy(void *p, int value);

extern "C" int _CallbackListCompare(void *p, void *q);

extern "C" int _CallbackListSave(void *p, void *pBuffer);

extern "C" int _CallbackListLoad(void *p, void *pBuffer);

extern "C" int _CallbackListGetSize(void *p);

extern "C" int _CallbackListCallNode(void *pItem, void *pContext, void *pResult);

extern "C" int _CallbackListMatchNode(void *pItem, void *pContext, void *pResult);

extern "C" void CallbackListInit(int value);

extern "C" void CallbackListShutdown(void);

extern "C" void CallbackListDispatch(int a, int b, float c);

extern "C" int _PlayMotionIsOffMotionSpot(int group, int index, int ref);

extern "C" int _PlayMotionIsSlotPlayer(int group, int index, int ref);

extern "C" int _PlayMotionIsRouteFree(PlyrInfo_t *p);

extern "C" void PlayMotionPruneEntries(void);

extern "C" void PlayMotionBuildEntries(void);

extern "C" void PlayMotionSelectFirst(void);

extern "C" void PlayMotionCycleSelection(int direction);

extern "C" int PlayMotionIsAtSpot(PlyrInfo_t *p, FieldPoint_t *pPoint);

extern "C" void PlayMotionStartRandom(int index, unsigned char chance);

extern "C" void PlayMotionMovePlayers(PlyrInfo_t *p, int group);

extern "C" void PlayMotionUpdateNothing(void);

extern "C" int PlayMotionCanSend(PlyrInfo_t *p, int value);

extern "C" void PlayMotionUpdateActive(void);

extern "C" int _PlayMotionCompare(void *p, void *q);

extern "C" void PlayMotionInit(void);

extern "C" void PlayMotionShutdown(void);

extern "C" void PlayMotionReset(void);

extern "C" void PlayMotionUpdate(void);

extern "C" void PlayMotionBegin(void);

extern "C" void PlayMotionSendRight(void);

extern "C" void PlayMotionSendLeft(void);

extern "C" int PlayMotionGetSelectedRef(void);

extern "C" void PlayPickWeightedPlayer(void);

extern "C" int PlayMotionPlayHasCounts(void);

extern "C" int PlayMotionCheckSnap(void);

extern "C" int PlayMotionIsActive(void);

extern "C" void GameEventInit(void);

extern "C" void GameEventShutdown(void);

extern "C" void GameEventClear(void);

extern "C" void GameEventCommit(void);

extern "C" void GameEventPost(int a, const float *pPos);

extern "C" unsigned short GameEventGetCount(void);

extern "C" GameEventRecord_t *GameEventNewRecord(void);

extern "C" GameEventRecord_t *GameEventGetRecord(unsigned short index);

extern "C" void GameEventAddListener(int value);

extern "C" void GameEventPostTackle(PlyrInfo_t *pA, PlyrInfo_t *pB);

extern "C" void GameEventPostNothing(int a, unsigned int b, float c);

extern "C" void OvertimeInit(void);

extern "C" void OvertimeEnter(void);

extern "C" void OvertimeUpdate(float value);

extern "C" void OvertimeExit(void);

extern "C" void PenaltyCallLoadOdds(PenaltyState_t *p);

extern "C" int _PenaltyCallCompare(void *p, void *q);

extern "C" int _PenaltyCallPromptStart(void *p);

extern "C" int _PenaltyCallPromptUpdate(void *p);

extern "C" void _PenaltyCallPromptEnd(void *p);

extern "C" int PenaltyCallEnforce(PenaltySyncData_t *pState, unsigned int count, ScrmPlayResult_t *pPlay);

extern "C" int PenaltyCallTryFlag(PenaltyState_t *p, float value);

extern "C" void _PenaltyCallFillFoul(PenaltyEvent_t *p, PlyrInfo_t *pA, int kind, PlyrInfo_t *pB);

extern "C" void PenaltyCallAddFoul(PenaltyState_t *p, PlyrInfo_t *pA, int kind, PlyrInfo_t *pB);

extern "C" void PenaltyCallAddPending(PenaltyState_t *p, PlyrInfo_t *pA, int kind, PlyrInfo_t *pB);

extern "C" void PenaltyCallNothing(PenaltyState_t *p, int index);

extern "C" void PenaltyCallInit(void);

extern "C" void PenaltyCallShutdown(void);

extern "C" void PenaltyCallInitOdds(void);

extern "C" void PenaltyCallClearFlags(void);

extern "C" int PenaltyCallGetFlags(void);

extern "C" int PenaltyCallGetCount(void);

extern "C" int PenaltyCallGetKind(int index);

extern "C" PlyrInfo_t *PenaltyCallGetPlayer(int index);

extern "C" void PenaltyCallReportFoul(PlyrInfo_t *pA, int kind, PlyrInfo_t *pB, float value);

extern "C" void PenaltyCallCheckPending(void);

extern "C" void PenaltyCallQueuePrompt(ScrmPlayResult_t *pFirst, ScrmPlayResult_t *pSecond);

extern "C" int PenaltyCallGetChance(void);

extern "C" void PenaltyCallSetChance(short value);

extern "C" float PenaltyCallGetFrequency(int type);

extern "C" int PenaltyCallHasDefenseFoul(void);

extern "C" void PenaltyCallClearDefenseFoul(void);

extern "C" void PenaltyCallSetFlags(int mask, int set);

extern "C" void PenaltyCallSetAllowFlag(unsigned char value);

extern "C" void MotionClear(Motion_t *pMotion);

extern "C" void MotionResetDecay(Motion_t *pMotion);

extern "C" void MotionSetTurn(Motion_t *pMotion, int a, int b, float c);

extern "C" void MotionIntegrate(Motion_t *pMotion);

extern "C" void MotionApplyInput(Motion_t *pMotion, PlyrSteerInput_t *pInput);

extern "C" void MotionClampToGround(Motion_t *pMotion);

extern "C" void MotionMirror(Motion_t *pMotion);

extern "C" int MotionTestApproach(Motion_t *pA, Motion_t *pB, int arc, unsigned char *pHitA, unsigned char *pHitB);

extern "C" void MotionSetFriction(Motion_t *pMotion, float speed);

extern "C" void MotionAlignToFacing(Motion_t *pMotion);

extern "C" void PlayCallPlaceHuddle(void);

extern "C" void PlayCallPickCpuPlays(void);

extern "C" int PlayCallIsDone(void);

extern "C" void PlayCallEnterHook(void);

extern "C" void PlayCallBegin(void);

extern "C" unsigned short _PlayCallGetMenuScreen(void);

extern "C" unsigned short _PlayCallGetMenuGroup(void);

extern "C" void PlayCallOpenMenu(void);

extern "C" void PlayCallCloseMenu(int a);

extern "C" void PlayCallUpdateHuddle(float dt);

extern "C" void PlayCallPickDefense(void);

extern "C" void PlayCallCloseHook(void);

extern "C" void PlayCallSetupOffense(void);

extern "C" void PlayCallSetupDefense(void);

extern "C" void PlayCallStartHuddleScene(void);

extern "C" int PlayCallUpdateHuddleScene(void);

extern "C" void PlayCallSetPhase(PlayCallPhase *p);

extern "C" void PlayCallResume(void);

extern "C" void PlayCallRequestClockStart(void);

extern "C" void PlayCallSetFormationTypes(int a, int b);

extern "C" void PlayCallSetupTeam(int team);

extern "C" void PlayCallSetMenuByte(unsigned char value);

extern "C" void PlayCallSuspend(void);

extern "C" void PlayCallRequestClose(int a);

extern "C" void PlayCallSetTeamPicked(int team);

extern "C" void PlayCallLoadPlay(int enable, int own);

extern "C" void PlayCallSetTimer(int mode);

extern "C" int PlayCallGetDefaultByte(void);

extern "C" void PlayCallSetSelectMode(int value);

extern "C" void PlayCallClearDownFlag(void);

extern "C" void PlayCallStopHuddleScene(void);

extern "C" void PlayCallRestartHuddleScene(void);

extern "C" void PlayCallClearTeamPicked(void);

extern "C" void CheatApplySettings(PlyrDbRatings_t *p);

extern "C" void PlyrWriteRatings(BitStream_t *pStream);

extern "C" void PlyrReadRatings(BitStream_t *pStream0, BitStream_t *pStream1, BitStream_t *pStream2, BitStream_t *pStream3, float t);

extern "C" void PlyrAdjustRatings(short *pRatings, int team, int index, float *pOut);

extern "C" void PlyrFetchDbRatings(QueryCursor cursor, int index, short *pRatings, void *pOut);

extern "C" void PlyrRestoreRatings(PlyrRatings_t *pDst, const PlyrRatings_t *pSrc);

extern "C" void PlyrGetAbilityName(int index, char *pDest, int size);

extern "C" void PlyrRegisterRatingsChannel(void);

extern "C" void PlyrAnimInstallGameHandlers(void);

extern "C" void PlyrAnimInstallFrontEndHandlers(void);

extern "C" void PlyrLoadDbRecord(QueryCursor cursor, int index, void *pData);

extern "C" void PlyrAttachTeamModels(unsigned char team);

extern "C" void PlyrAttachTeamModelsAndTags(int team);

extern "C" void PlyrSetNameTagAndScale(PlyrInfo_t *p);

extern "C" int PlyrCtrlAllowsBallAction(PlyrInfo_t *p);

extern "C" short PlyrCtrlStepOrder(PlayBookFormation_t *p, int index, int mode);

extern "C" int _PlyrCtrlCreate(void *p, int value);

extern "C" int _PlyrCtrlDestroy(void *p, int value);

extern "C" int _PlyrCtrlCompare(void *p, void *q);

extern "C" int _PlyrCtrlSave(void *p, void *pBuffer);

extern "C" int _PlyrCtrlLoad(void *p, void *pBuffer);

extern "C" int _PlyrCtrlGetSize(void *p);

extern "C" int CarrierTryMoveOrDive(PlyrInfo_t *p, int mode);

extern "C" int PlyrCtrlTryCarrierAction(PlyrInfo_t *p, PlyrCtrlInput_t *pInput, int a);

extern "C" void PlyrCtrlGetBallCatchPoint(Vec3_t *pOut);

extern "C" PlyrInfo_t *PlyrCtrlFindSwitchTarget(unsigned char team, Vec3_t *pPos, Vec3_t *pVel, int carried);

extern "C" void PlyrCtrlGetSideMoves(PlyrInfo_t *p, PlyrCtrlInput_t *pInput, int *pA, int *pB);

extern "C" int PlyrCtrlGetSideMoveFirst(PlyrInfo_t *p, PlyrCtrlInput_t *pInput);

extern "C" int PlyrCtrlGetSideMoveSecond(PlyrInfo_t *p, PlyrCtrlInput_t *pInput);

extern "C" int PlyrCtrlIsStateFree(PlyrInfo_t *p);

extern "C" int PlyrCtrlHandleHoldButton(PlyrInfo_t *p, PlyrCtrlInput_t *pInput, int mode);

extern "C" void PlyrCtrlInit(int count);

extern "C" void PlyrCtrlShutdown(void);

extern "C" void PlyrCtrlReleaseAll(void);

extern "C" void PlyrCtrlClearActionFlags(void);

extern "C" void PlyrCtrlSetPadTeam(int index, unsigned char value);

extern "C" void PlyrCtrlFindTeamControllers(void);

extern "C" PlyrInfo_t *PlyrCtrlGetPadPlayer(int index);

extern "C" unsigned char PlyrCtrlGetTeamPad(int team);

extern "C" void PlyrCtrlSetTeamPad(int team, unsigned char index);

extern "C" unsigned char PlyrCtrlFindOtherTeamPad(int team);

extern "C" int PlyrCtrlGetPadTeam(int index);

extern "C" void PlyrCtrlReleasePlayer(PlyrInfo_t *p);

extern "C" void PlyrCtrlAssignPad(PlyrInfo_t *p, int index);

extern "C" void PlyrCtrlSwapTo(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" void PlyrCtrlCycle(int team, int index, int slot, int mode);

extern "C" void PlyrCtrlSwitchToBall(int index);

extern "C" void PlyrCtrlRestoreForPlay(void);

extern "C" void PlyrCtrlSaveForPlay(void);

extern "C" void PlyrCtrlReadInput(PlyrInfo_t *p, PlyrCtrlInput_t *pInput);

extern "C" void PlyrCtrlSteer(PlyrInfo_t *p, PlyrCtrlInput_t *pInput);

extern "C" int PlyrCtrlTryShedBlock(PlyrCtrlInput_t *pInput, Ball_t *pBall, PlyrInfo_t *p, PlyrInfo_t *pTarget);

extern "C" int PlyrCtrlOffenseExtraMove(PlyrInfo_t *p, PlyrCtrlInput_t *pInput);

extern "C" int PlyrCtrlDefenseExtraMove(PlyrInfo_t *p, PlyrCtrlInput_t *pInput);

extern "C" int PlyrCtrlIsInPursuitWindow(PlyrInfo_t *p);

extern "C" int PlyrCtrlRunInput(PlyrInfo_t *p);

extern "C" int PlyrCtrlDefenseInput(PlyrInfo_t *p);

extern "C" int PlyrCtrlOffenseInput(PlyrInfo_t *p);

extern "C" int PlyrCtrlStateInput(PlyrInfo_t *p);

extern "C" int PlyrCtrlSwitchInput(PlyrInfo_t *p);

extern "C" int PlyrCtrlDefenseSwitchInput(PlyrInfo_t *p);

extern "C" int PlyrCtrlNonCarrierSwitchInput(PlyrInfo_t *p);

extern "C" void PlyrCtrlLoadPadTeams(void);

extern "C" int PlyrCtrlFindUnpluggedPad(void);

extern "C" unsigned int PlyrCtrlCountTeamPads(int team);

extern "C" void PlyrCtrlHoldTeamInput(int team);

extern "C" void PlyrCtrlFlagCarrierInput(PlyrInfo_t *p);

extern "C" int PlyrCtrlRollMovesRating(PlyrInfo_t *p);

extern "C" int PlyrCtrlRollWeakMove(PlyrInfo_t *p);

extern "C" void PlyrCtrlSetSavedDefender(int index, unsigned char value);

extern "C" void _PostPlayShotDone(int value);

extern "C" void FieldFxSetActive(void);

extern "C" void FieldFxClearActive(void);

extern "C" void TimedSlotsInit(unsigned char count);

extern "C" void TimedSlotsShutdown(void);

extern "C" void TimedSlotsUpdate(void);

extern "C" TimedSlot_t *TimedSlotsGet(int index);

extern "C" void PostPlayRequestSkip(int index);

extern "C" void PostPlayHandleButton(int index, unsigned int event, float value);

extern "C" void PostPlayClearReplayWaitFlag(void);

extern "C" int _PostPlayCompare(void *p, void *q);

extern "C" int _PostPlayDelayStepUpdate(void *pData);

extern "C" void PostPlayTryShowReplayPrompt(void);

extern "C" void PostPlayAnnounceResult(void *p, char *pText);

extern "C" void PostPlaySetPhase(PostPlayPhase *p);

extern "C" void *PostPlayNewStep(PostPlayPhase *p);

extern "C" void PostPlayQueueStep(PostPlayPhase *p, void *q);

extern "C" int PostPlayIsReplayAllowed(PostPlayPhase *p);

extern "C" void PostPlayQueueDelay(PostPlayPhase *);

extern "C" int PostPlayGetSkipState(void *p);

extern "C" void PostPlaySetSkipAllowed(PostPlayPhase *p, int enable, int value);

extern "C" void PostPlaySetShortDelay(PostPlayPhase *p);

extern "C" void PostPlaySetReplayAllowed(PostPlayPhase *p);

extern "C" int GameInfoGetModeType(void);

extern "C" unsigned char GameInfoGetFlagBSPG(void);

extern "C" void GameInfoClearFlagBSPG(void);

extern "C" unsigned char GameInfoGetFlagPNPG(void);

extern "C" void GameInfoClearFlagPNPG(void);

extern "C" int GameInfoGetFlagYTPG(void);

extern "C" void PracticeRemoveDefense(void);

extern "C" void PracticeRestoreDefense(void);

extern "C" void PracticeStartHook(void);

extern "C" int PracticeUpdateVoiceEvents(void);

extern "C" void PracticeStateInit(void);

extern "C" void PracticeStateShutdown(void);

extern "C" void PracticeApplyDefenseOff(void);

extern "C" void PracticeApplyOptions(void);

extern "C" void PracticeResetPlay(void);

extern "C" void PracticeRefreshHook(void);

extern "C" int PracticeIsActive(void);

extern "C" int PracticeGetModeType(void);

extern "C" void PracticeEndHook(void);

extern "C" void PracticeSavePlays(void);

extern "C" FieldPoint_t PracticeGetSpot(void);

extern "C" void PracticeSetSpot(float x, float y);

extern "C" void PracticeSetMenuRequest(int value);

extern "C" int PracticeGetMenuRequest(void);

extern "C" int PracticeCanOpenMenu(void);

extern "C" void PracticeRequestReset(int value);

extern "C" int PracticeIsResetPending(void);

extern "C" int PracticeCanReset(void);

extern "C" void PracticeCountPlay(void);

extern "C" void PracticeSetDefenseOff(int value);

extern "C" int PracticeIsDefenseOff(void);

extern "C" void PracticeSetDown(int value);

extern "C" int PracticeGetDown(void);

extern "C" void PracticeOnPlayEnd(void);

extern "C" void PracticeResetField(void);

extern "C" void PracticeShutdownHook(void);

extern "C" int PracticeIsVoiceBusy(void);

extern "C" void PracticeStartVoiceEvents(void);

extern "C" void PracticeUpdateVoice(void);

extern "C" void PracticeEndVoiceEvents(void);

extern "C" int PracticeIsLessonVoiceBusy(void);

extern "C" int PracticeGetLessonValue(void);

extern "C" void PreGameIntroStartScene(PreGameIntroScene_t *p, int index);

extern "C" int PreGameIntroIsScenePlaying(void);

extern "C" void PreGameIntroNextScene(void);

extern "C" void PreGameIntroSetupTeams(void);

extern "C" int PreGameIntroIsSpeechIdle(int value);

extern "C" unsigned char PreGameIntroToggleTeam(void);

extern "C" unsigned int PreGameIntroPickRandomScene(void);

extern "C" int PreGameIntroIsSoloScene(int value);

extern "C" void PreGameIntroBuildScenes(void);

extern "C" void PreGameIntroResetPlayerAnims(void);

extern "C" void PreGameIntroStopScenes(void);

extern "C" void PreGameIntroShowPlayers(void);

extern "C" void PreGameIntroHandleButton(int index, unsigned int kind, float value);

extern "C" void PreGameIntroClearHandles(void);

extern "C" void PreGameIntroLoadScene(int a, int b, int c);

extern "C" void PreGameIntroPlayLoaded(void);

extern "C" void PreGameIntroSwapToLoaded(void);

extern "C" void PreGameIntroUpdateHook(int, float);

extern "C" void PlyrObjsSetTeamVisible(int team, int value);

extern "C" void PreGameIntroHidePlayers(void);

extern "C" void PreGameIntroFinish(PreGamePhase *pThis);

extern "C" PlyrInfo_t *PreGameIntroPickPlayer(int position, PreGameIntroScene_t *pRecords, int index, int slot);

extern "C" void PreGameIntroPostSceneAudio(PreGameIntroScene_t *p);

extern "C" void PreGameIntroBindActors(void);

extern "C" void PreGameIntroEnd(void);

extern "C" void PreGameIntroUpdatePlayback(void);

extern "C" void PreGameIntroFillScenePlayers(int index, int value);

extern "C" void PreGameIntroInit(void);

extern "C" void PreGameSetPhase(PreGamePhase *pObject);

extern "C" void PreGamePlaybacksStart(void);

extern "C" void PreGameSetIntroDone(PreGamePhase *p, int value);

extern "C" float PreGameIntroGetSceneValue(void);

extern "C" int PreGameIntroGetSide(void *p);

extern "C" void PreGameIntroPostNextAudio(PreGameIntroScene_t *pRecords);

extern "C" void PlyrTeamClearFlag10(int team);

extern "C" void PreSnapResetHumanControls(void);

extern "C" int PreSnapStartPassIconView(int team);

extern "C" void PreSnapBeginStickView(int team, int force);

extern "C" void PreSnapEndPassIconView(void);

extern "C" void PreSnapEndStickView(int team);

extern "C" int PreSnapHandleStick(PreSnapStick_t *pStick, int team);

extern "C" void PreSnapUpdateSlot(int index, int kind);

extern "C" void PreSnapUpdateCpuCamera(void);

extern "C" void PreSnapLineUpDefense(void);

extern "C" void PreSnapLineUpOnce(void);

extern "C" void PreSnapRunCpuScript(int team);

extern "C" void PreSnapCheckAutoMotion(void);

extern "C" void PreSnapUpdateCadence(void);

extern "C" void PreSnapHandleButton(int index, unsigned int msg, float value);

extern "C" void PreSnapHandlePlayButton(int index, unsigned int msg, float value);

extern "C" void PreSnapHandleSwitchButton(int a, int kind, float value);

extern "C" void PreSnapHandleInput(int a, unsigned int msg, float value);

extern "C" void PreSnapUpdateCpuOffense(PreSnapPhase *p);

extern "C" void PreSnapUpdateHook(void);

extern "C" void PreSnapUpdateCpu(PreSnapPhase *p);

extern "C" void PreSnapEnterLookMode(int a, int index);

extern "C" void PreSnapShowTeamPassIcons(int team);

extern "C" void PreSnapHandleLookButton(int index, int a, unsigned int msg, float value);

extern "C" void PreSnapExitLookMode(int a, int index);

extern "C" void PreSnapUpdateLesson(unsigned char index);

extern "C" void PreSnapUpdateLessonWait(int index);

extern "C" void PreSnapInitPickTime(void);

extern "C" void PreSnapPickSnapCount(void);

extern "C" void PlyrTeamClearBodyFlag400(int team);

extern "C" int _PreSnapCompare(void *p, void *q);

extern "C" void PreSnapStartKickoffScene(void);

extern "C" int PreSnapGetCameraMode(void);

extern "C" int PreSnapHandleSkipButton(int a, unsigned int kind);

extern "C" void PreSnapResumeLookMode(int index);

extern "C" void PreSnapCancelLookMode(int index);

extern "C" int PreSnapIsSlotLooking(int index);

extern "C" void PreSnapUpdateSlots(PreSnapPhase *p, float dt);

extern "C" int PreSnapUpdateRecordTimer(void);

extern "C" int PreSnapUpdateSpecialPlay(PreSnapPhase *p);

extern "C" void PreSnapTriggerCpuSpecials(PreSnapPhase *p);

extern "C" void PreSnapSetPhase(PreSnapPhase *p);

extern "C" void PreSnapCloseMenus(void *p);

extern "C" int PreSnapIsReady(void);

extern "C" void PreSnapHandlePredictButton(int a, unsigned int kind, float value);

extern "C" int PreSnapIsPredictCooling(void);

extern "C" unsigned char PreSnapIsAudibleCalled(void);

extern "C" unsigned short PlyrFindIdIndex(unsigned short *p, int value);

extern "C" QueryCursor PlyrDbOpenTeamQuery(int index, unsigned short *pValues);

extern "C" QueryCursor PlyrDbOpenDepthQuery(int index, unsigned short *pValues);

extern "C" void PlyrDbCloseQuery(QueryCursor cursor);

extern "C" void PlyrDbLoadTeamRecords(QueryCursor cursor, int team, unsigned short *pValues);

extern "C" int PassLaneRateReceiver(PlyrInfo_t *p, int kind, unsigned char *pLevel);

extern "C" int PlyrGetZoneIndex(PlyrInfo_t *p);

extern "C" void PassLaneUpdateReceivers(void);

extern "C" unsigned char PassLaneGetReceiverRating(PlyrStateQueueEntry_t *pState, unsigned char *pA, unsigned char *pB);

extern "C" float PassLaneSolveTarget(FieldPoint_t *pOut, PlyrInfo_t *pPasser, PlyrInfo_t *pReceiver, int ticks, FieldPoint_t *pLead, float *pSpeed, int *pAngle, FieldPoint_t *pAim);

extern "C" void PassLaneResetReceivers(void);

extern "C" void GameRestart(void);

extern "C" int GameRestartGetFlag(void);

extern "C" unsigned char GameRestartIsInProgress(void);

extern "C" void GameRestartClearFlag(void);

extern "C" void PracticeSpotHandleButton(int a, unsigned int b, float c);

extern "C" void PracticeSpotEditEnter(void);

extern "C" void PracticeSpotEditUpdate(void);

extern "C" void PracticeSpotEditExit(void);

extern "C" int MathClampOffsetRange(int *p, int offset, int *pValue);

extern "C" void PlyrSwing9Update(PlyrObj_t *pPlayer, PlyrSwing9_t *pBlock, int a);

extern "C" void PlyrSwing9Init(PlyrObj_t *pObject, PlyrSwing9_t *pBlock, int a);

extern "C" void PlyrSwing5Update(PlyrObj_t *pPlayer, PlyrSwing5_t *pBlock, int a);

extern "C" void PlyrSwing5Init(PlyrObj_t *pObject, PlyrSwing5_t *pBlock, int a);

extern "C" int _SortListCompare(SortListEntry_t *pA, SortListEntry_t *pB);

extern "C" void _SortListSwap(SortListEntry_t *pA, SortListEntry_t *pB);

extern "C" int _SortListTestBody(ObjModel_t *p, ObjModel_t *pOther, float *pBest, int maxAngle, float range, float radiusSq);

extern "C" void SortListReset(void);

extern "C" void SortListAdd(SortListItem_t *pItem, short a, unsigned short b, int index);

extern "C" void SortListSortAll(void);

extern "C" SortListEntry_t *SortListFindClosest(PlyrInfo_t *p, float *pDistance, int maxAngle, float range, float radius);

extern "C" void PlyrCheckSidelineNeighbor(PlyrInfo_t *p);

extern "C" void GameStartSetupClock(void);

extern "C" void GameBreakUpdate(float value);

extern "C" void GameBreakExit(void);

extern "C" int PlyrAnimPathHitsWall(PlyrInfo_t *p, int skip, unsigned short key, int index, PlyrContactCommand_t *pRecord, Vec3_t *pPoint, int angle);

extern "C" void PlayerActionAnimStartStateAlign(PlyrInfo_t *p, Block_800DE3B0 *pBlock, int key);

extern "C" void PlyrAnimStartStateWithArgs(PlyrInfo_t *p, int a, int index, int value, int flag);

extern "C" int PlyrAnimPairAlignHandler(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode);

extern "C" int PlyrAnimPickWallAnim(PlyrInfo_t *p, PlyrContactCommand_t *pCommand, int *pValue, int *pB);

extern "C" int PlyrIsIdleForCpu(PlyrInfo_t *p);

extern "C" void PlyrAnimLoadContactLists(void);

extern "C" void FieldFxSetIndex(int value);

extern "C" void FieldFxClearIndex(void);

extern "C" void StepSeqClear(StepSeq_t *p);

extern "C" void StepSeqStart(StepSeq_t *p);

extern "C" void StepSeqUpdateStep(StepSeq_t *p);

extern "C" void StepSeqEndStep(StepSeq_t *p);

extern "C" void StepSeqUpdate(StepSeq_t *p, float dt);

extern "C" StepSeqStep_t *StepSeqNewStep(StepSeq_t *p);

extern "C" void StepSeqCommitStep(StepSeq_t *p);

extern "C" void FieldCreateObjects(int handle);

extern "C" void FieldDestroyObjects(int handle);

extern "C" void FieldUpdateEffects(float dt);

extern "C" void *FieldGetStaticsArchive(void);

extern "C" void SurfaceComputeFractions(LevelData_t *pLevel);

extern "C" float SurfaceScaleTurn(int index, float value);

extern "C" float SurfaceScaleSpeed(int index, float value);

extern "C" float SurfaceScaleAccel(int index, float value);

extern "C" float PlyrSurfaceScaleTurn(PlyrInfo_t *p, float value);

extern "C" float PlyrSurfaceScaleSpeed(PlyrInfo_t *p, float value);

extern "C" float PlyrSurfaceScaleAccel(PlyrInfo_t *p, float value);

extern "C" float SurfaceScaleAverageSpeed(float value);

extern "C" float PlyrSurfaceGetMomentum(PlyrInfo_t *p);

extern "C" float PlyrSurfaceGetSlipChance(PlyrInfo_t *p, int index);

extern "C" int PlyrSurfaceTrySlip(PlyrInfo_t *p);

extern "C" int PlyrSurfaceRollSlip(PlyrInfo_t *p);

extern "C" int PlyrGetSurface(PlyrInfo_t *p);

extern "C" int PlyrContactCanSpecialHit(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" int PlyrContactTestEvenHit(PlyrInfo_t *p, PlyrInfo_t *pOther, int roll, int chance);

extern "C" void PlyrContactSetEngaged(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" void PlyrContactQueryPutFirst(PlyrContactQuery_t *pQuery, PlyrInfo_t *pTarget);

extern "C" int PlyrContactScaleByRating(PlyrInfo_t *p, PlyrInfo_t *pOther, int value, int useModifier);

extern "C" int PlyrContactIsGamebreakerOffense(PlyrInfo_t *p);

extern "C" int PlyrContactAdjustHitPower(PlyrInfo_t *p, PlyrInfo_t *pOther, int value);

extern "C" void PlyrContactApplyTackle(PlyrInfo_t *p, int value);

extern "C" void PlyrContactApplyHit(PlyrInfo_t *p, int value, int chance);

extern "C" void PlyrContactApplyKnockdown(PlyrInfo_t *p, int value);

extern "C" int PlyrContactIsKnockable(PlyrInfo_t *p, int value);

extern "C" int PlyrContactCanHit(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" void PlyrContactGetAnimIds(PlyrInfo_t *p, int value, int *pA, int *pB, int *pC);

extern "C" int PlyrContactGetTackleChance(PlyrInfo_t *p, PlyrContactDodgeInfo_t *pSource, PlyrInfo_t *pOther, int value);

extern "C" int PlyrContactGetDodgeChance(PlyrInfo_t *p, PlyrContactDodgeInfo_t *pSource, PlyrInfo_t *pOther, int value, int chance);

extern "C" int PlyrContactCanTackle(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" void PlyrContactNothing(PlyrInfo_t *p, PlyrInfo_t *pOther, int value);

extern "C" int PlyrContactIsCompatible(PlyrContactDodgeInfo_t *pSource, int value);

extern "C" int PlyrContactTryReaction(PlyrInfo_t *p, PlyrInfo_t *pOther, int type);

extern "C" int PlyrContactTryWallHit(PlyrInfo_t *p, PlyrInfo_t *pOther, int);

extern "C" int PlyrContactTryWallBreak(PlyrInfo_t *p, PlyrInfo_t *pOther, int);

extern "C" int PlyrContactTryTackleAnim(PlyrInfo_t *p, PlyrInfo_t *pOther, int type, float distance, int angle, unsigned int chance);

extern "C" int PlyrContactTryAnim(PlyrInfo_t *p, PlyrInfo_t *pOther, int a, float value, int b);

extern "C" int PlyrContactTryBreakTackle(PlyrInfo_t *p, PlyrInfo_t *pOther, int a, float value, int b, unsigned int c);

extern "C" int PlyrContactIsTargetEngaged(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" PlyrInfo_t *PlyrContactFindNearestTarget(PlyrInfo_t *p);

extern "C" int PlyrContactHasPending(PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" int PlyrContactIsPending(PlyrInfo_t *p);

extern "C" void PlyrContactSetPending(PlyrInfo_t *p, PlyrInfo_t *pOther, int a, int b);

extern "C" void PlyrContactClearPending(PlyrInfo_t *p);

extern "C" int PlyrContactIsFacingBack(PlyrInfo_t *pOther, PlyrInfo_t *p);

extern "C" void PlyrContactUpdateDefender(PlyrInfo_t *p);

extern "C" void PlyrContactUpdateCarrier(PlyrInfo_t *p);

extern "C" void PlyrContactReset(PlyrInfo_t *p);

extern "C" void PlyrContactResetTarget(PlyrInfo_t *p);

extern "C" void PlyrContactUpdate(PlyrInfo_t *p);

extern "C" int PlyrContactRaisePower(PlyrInfo_t *p, float value);

extern "C" void PlyrContactCollectTacklers(void);

extern "C" int PlyrContactStartEngage(PlyrInfo_t *p, unsigned short key, unsigned char a);

extern "C" void PlyrContactFinish(PlyrInfo_t *p, PlyrInfo_t *pOther, int a, int b);

extern "C" int PlyrIsTackleAnim(PlyrInfo_t *p);

extern "C" int GameInfoGetTeamIds(int *pA, int *pB);

extern "C" int GameInfoGetTeamId(int team);

extern "C" int GameInfoGetTeamScore(int team);

extern "C" void GameInfoSetTeamScore(int team, int value);

extern "C" int GameInfoGetTeamToid(int team);

extern "C" void PlyrModelAddTwist(Model_800C8860 *pModel, int angle, int which);

extern "C" void PlyrTurnCheckReset(PlyrInfo_t *p);

extern "C" void PlyrTurnReset(PlyrInfo_t *p);

extern "C" void PlyrTurnSetTarget(PlyrInfo_t *p, int angle, int rate, int which, float scale);

extern "C" void PlyrTurnApply(PlyrInfo_t *p);

extern "C" void PlyrTurnUpdateTwist(PlyrInfo_t *p);

extern "C" int PlyrTurnGetAngle(PlyrInfo_t *p, int which);

extern "C" int TurboTestPlayFlag(PlyrInfo_t *p);

extern "C" int TurboIsNearSlotted(PlyrInfo_t *p);

extern "C" PlyrInfo_t *TurboFindReceiverTarget(void);

extern "C" PlyrInfo_t *TurboFindClosest(int team, Vec3_t *pPos, PlyrInfo_t *pExclude, int mode);

extern "C" PlyrInfo_t *TurboFindClosestToPlayer(int team, PlyrInfo_t *p, PlyrInfo_t *pOther, int mode);

extern "C" PlyrInfo_t *TurboFindClosestFlagged(int team, PlyrInfo_t *p, PlyrInfo_t *pOther);

extern "C" PlyrInfo_t *TurboFindClosestToBall(int team, PlyrInfo_t *pOther);

extern "C" int TurboFindIndex(PlyrInfo_t *p, unsigned char *pTeam);

extern "C" int TurboGetFlag(PlyrInfo_t *p);

extern "C" int TurboFind(PlyrInfo_t *p, unsigned char *pOut, int second);

extern "C" int _TurboCompare(void *p, void *q);

extern "C" int _TurboSave(void *p, void *pBuffer);

extern "C" int _TurboLoad(void *p, void *pBuffer);

extern "C" int _TurboGetSize(void *p);

extern "C" unsigned int TurboGetKindValue(PlyrInfo_t *p, int kind);

extern "C" PlyrInfo_t *TurboFindStatePlayer(int team);

extern "C" int TurboPickPlayer(int team, unsigned char index, int *pRef);

extern "C" void TurboFillTeam(int team);

extern "C" void TurboFill(void);

extern "C" void TurboAssignControllers(void);

extern "C" float TurboGetMeterFraction(int team, int index);

extern "C" void TurboInit(unsigned char a, unsigned char b);

extern "C" void TurboShutdown(void);

extern "C" void TurboResetMeters(unsigned char count0, unsigned char count1);

extern "C" void TurboResetForPlay(void);

extern "C" void TurboReset(void);

extern "C" void TurboUpdateHook(void);

extern "C" PlyrInfo_t *TurboNextReceiver(void);

extern "C" int TurboIsPlayerCharging(PlyrInfo_t *p);

extern "C" void TurboPickReceivers(void);

extern "C" void TurboUpdateMeters(void);

extern "C" int TurboTrySpend(PlyrInfo_t *p, int kind, int apply);

extern "C" TurboState_t *TurboGetBlock(void);

extern "C" void TurboUpdatePlayerState(PlyrInfo_t *p);

extern "C" float PlayerGetActionScale(int kind, PlyrInfo_t *p);

extern "C" int TurboIsStateSevenOrNine(int value);

extern "C" int TurboGetRef(int index, unsigned int item);

extern "C" int TurboGetSlotPad(int index, unsigned int item);

extern "C" float TurboGetMovesLeft(PlyrInfo_t *p);

extern "C" int TurboFindPlayer(PlyrInfo_t *p, unsigned char *pOut, int which);

extern "C" int PlyrTurnAnimGetFoot(AnimFileStateAnimInfo_t *p, int swap);

extern "C" int PlyrTurnAnimGetPlantFoot(PlyrInfo_t *p);

extern "C" int PlyrTurnAnimCheckSide(PlyrInfo_t *p, AnimFileStateAnimInfo_t *pInfo, int angle, int check);

extern "C" int PlyrTurnAnimCheckFoot(PlyrInfo_t *p, AnimFileStateAnimInfo_t *pInfo, int angle);

extern "C" void PlyrTurnAnimStartInPlace(PlyrInfo_t *p, int key, AnimChannel_t *pRecords, PlyrTurnAnimData_t *pTurn, AnimFileStateAnimInfo_t *pInfo);

extern "C" void PlyrTurnAnimStartToTarget(PlyrInfo_t *p, int key, AnimChannel_t *pRecords, PlyrTurnAnimData_t *pTurn, AnimFileStateAnimInfo_t *pInfo);

extern "C" int PlyrTurnAnimTestTarget(PlyrInfo_t *p, AnimFileStateAnimInfo_t *pInfo, int angle, FieldPoint_t target, float limit);

extern "C" void PlyrTurnAnimGetStep(FieldPoint_t *pOut, FieldPoint_t *pFrom, FieldPoint_t *pTo, int flip, int angle, float scale);

extern "C" void PlyrTurnAnimInit(void);

extern "C" int PlyrTurnAnimFindStart(PlyrInfo_t *p, int *pIndex, FieldPoint_t target, int angle, int check);

extern "C" int PlyrTurnAnimFindArrive(PlyrInfo_t *p, int *pIndex, FieldPoint_t target, int angle, int beyond);

extern "C" int PlyrTurnAnimBegin(PlyrInfo_t *p, int index, FieldPoint_t target, int angle, int beyond);

extern "C" int PlyrTurnAnimHandler(AnimFileStateAnimList_t *pTable, unsigned short key, void *pOwner, AnimChannel_t *pRecords, PlyrInfo_t *p, unsigned int event);

extern "C" void PlyrSendStandAt(PlyrInfo_t *p, Vec3_t *pPos, int angle);

extern "C" void PlyrLineUpTeamAtSideline(int team);

extern "C" void PlyrLineUpCommitTeam(int team);

extern "C" void PlyrLineUpResetPlayer(PlyrInfo_t *p);

extern "C" void PlyrLineUpSendIdle(void);

extern "C" void PlyrLineUpSendToSideline(PlyrInfo_t *p);

extern "C" void PlyrLineUpStart(void);

extern "C" void PlyrLineUpClearFlag(void);

extern "C" void PlyrLineUpCommit(void);

extern "C" int PlyrLineUpIsKickoff(PlyrInfo_t *p);

extern "C" void PlyrLineUpReset(int mode);

extern "C" int _PlyrContactFilterKind0(PlyrInfo_t *p);

extern "C" int _PlyrContactFilterKind1(PlyrInfo_t *p);

extern "C" int _PlyrContactFilterKind2(PlyrInfo_t *p);

extern "C" int _PlyrContactFilterKind3(PlyrInfo_t *p);

extern "C" int PlyrContactQueryFilter(PlyrContactQuery_t *pGroup, int index);

extern "C" void PlyrContactPlayGetEntry(PlyrContactSet_t *pSet, PlyrContactEntry_t **pOut, int kind, int index);

extern "C" void PlyrContactPlayFindEntry(PlyrContactSet_t *pSet, PlyrContactEntry_t **pOut, int kind, int key);

extern "C" int PlyrContactPlayCountEntries(PlyrContactSet_t *pSet, int kind);

extern "C" int PlyrContactPlayTestAngle(PlyrContactQuery_t *pGroup, PlyrContactPlay_t *pPlay);

extern "C" int PlyrContactPlayTestDistance(PlyrContactQuery_t *p, PlyrContactPlay_t *pPlay);

extern "C" int PlyrContactPlayTestNodes(PlyrContactQuery_t *pGroup, PlyrContactPlay_t *pPlay);

extern "C" int PlyrContactPlayHitsWall(PlyrContactQuery_t *p, PlyrContactCommand_t *pRecord, Vec3_t *pPoint, int angle);

extern "C" int PlyrContactPlayPlaceAtWall(PlyrContactQuery_t *p, PlyrContactPlay_t *pPlay, int key);

extern "C" int PlyrContactIsOutsideSpan(FieldPoint_t *pA, FieldPoint_t *pB, FieldPoint_t *pC);

extern "C" int PlyrContactPlayIsValid(PlyrContactQuery_t *pGroup, PlyrContactPlay_t *pPlay, int a);

extern "C" int PlyrContactIsShallowPath(int mode, PlyrInfo_t *p);

extern "C" int PlyrContactRatePath(int mode, PlyrInfo_t *p);

extern "C" PlyrContactPlay_t *PlyrContactFindPlay(PlyrContactQuery_t *p, PlyrContactPlay_t *pOut, unsigned short *pKey);

extern "C" PlyrContactPlay_t *PlyrContactFindPlayInRange(PlyrContactQuery_t *p, PlyrContactPlay_t *pOut, unsigned short *pIndex);

extern "C" void PlyrContactStartAttacker(PlyrContactQuery_t *p, PlyrContactPlay_t *pPlay, unsigned int index);

extern "C" void PlyrContactStartTargets(PlyrContactQuery_t *p, PlyrContactPlay_t *pPlay, unsigned int index);

extern "C" void PlyrContactStartPlay(PlyrContactQuery_t *p, PlyrContactPlay_t *pPlay, int index);

extern "C" void PlyrContactStartPair(PlyrContactQuery_t *p, PlyrContactPlay_t *pPlay, int index);

extern "C" void PlyrContactStartTriple(PlyrContactQuery_t *p, PlyrContactPlay_t *pPlay, unsigned int index);

extern "C" void PlyrContactBuildPairRecords(PlyrContactQuery_t *p, PlyrContactPlay_t *pPlay, PlyrContactRecord_t *pA, PlyrContactRecord_t *pB, int index);

extern "C" void PlyrContactSetGroupMirror(PlyrContactQuery_t *p);

extern "C" int PlyrContactRunQuery(PlyrContactQuery_t *p);

extern "C" int PlyrContactRunPairQuery(PlyrContactQuery_t *p);

extern "C" int PlyrContactRunEngageQuery(PlyrContactQuery_t *p);

extern "C" int PlyrContactRunTripleQuery(PlyrContactQuery_t *p);

extern "C" int PlyrContactQueryPairRecords(PlyrContactQuery_t *p, PlyrContactRecord_t *pA, PlyrContactRecord_t *pB);

extern "C" void PlyrContactApplyRecord(PlyrInfo_t *p, PlyrContactRecord_t *pRecord);

extern "C" void PlyrContactClearHit(Object_800CE674 *p);

extern "C" void PlyrContactClearFoul(Object_800CE674 *p);

extern "C" int PlyrContactGetHitIndex(Object_800CE674 *p);

extern "C" float PlyrContactGetHitSpeed(Object_800CE674 *p);

extern "C" void PlyrContactQueryInit(PlyrContactQuery_t *p);

extern "C" void PlyrContactCommandSetAnchor(PlyrContactCommand_t *p, AnimFileStateAnimList_t *pTable, int index);

extern "C" int PlyrContactCommandHitWall(PlyrContactQuery_t *p, PlyrContactCommand_t *pRecord, Vec3_t *pOut, int *pAngle);

extern "C" void PlyrContactNodeToWorld(PlyrContactEntry_t *p, FieldPoint_t *pPoint, int *pAngle, PlyrInfo_t *pPlayer, int mirror);

extern "C" void PlyrContactCommandInit(PlyrContactCommand_t *pOut, PlyrInfo_t *pA, PlyrInfo_t *pB, void *pData, int angle, int key, int mirror);

extern "C" void PlyrContactGetAnimEnd(unsigned short key, int index, PlyrContactCommand_t *pRecord, PlyrInfo_t *pPlayer, Vec3_t *pPoint, int angle, Vec3_t *pOut, int *pAngle, unsigned char *pValue);

extern "C" int PlyrContactGetWallKind(PlyrInfo_t *p);























/* Enter, update and exit wrappers of the game-mode table _GamePlay_aModeHandlers; only the table takes their
   addresses, so they are emitted as out-of-line inlines at the end of the unit. */
extern "C" {
static inline void _PreSnapPhaseEnter(float dt);
static inline void _PreSnapPhaseUpdate(float dt);
static inline void _PreSnapPhaseExit(float dt);
static inline void _PostPlayPhaseEnter(float dt);
static inline void _PostPlayPhaseUpdate(float dt);
static inline void _PostPlayPhaseExit(float dt);
static inline void _PreGamePhaseEnter(float dt);
static inline void _PreGamePhaseUpdate(float dt);
static inline void _PreGamePhaseExit(float dt);
static inline void _GamePhase7Enter(float dt);
static inline void _GamePhase7Update(float dt);
static inline void _GamePhase7Exit(float dt);
static inline void _PlayCallPhaseEnter(float dt);
static inline void _PlayCallPhaseUpdate(float dt);
static inline void _PlayCallPhaseExit(float dt);
static inline void _LivePlayPhaseEnter(float dt);
static inline void _LivePlayPhaseUpdate(float dt);
static inline void _LivePlayPhaseExit(float dt);
static inline void _QuarterEndPhaseEnter(float dt);
static inline void _QuarterEndPhaseUpdate(float dt);
static inline void _QuarterEndPhaseExit(float dt);
}


extern "C" {
void PlayerMoveAnimUpdateDefault(PlyrInfo_t *p);
void PlayerMoveAnimUpdateHold(PlyrInfo_t *p);
void PlayerMoveAnimUpdateKeep(PlyrInfo_t *p);
void PlayerMoveAnimUpdateLimited(PlyrInfo_t *p);
void PlayerMoveAnimUpdateMove(PlyrInfo_t *p);
void PlayerMoveAnimUpdateSpecial(PlyrInfo_t *p);
void PlayerMoveAnimUpdateStand(PlyrInfo_t *p);
}

/* Movement-state handlers indexed by the player's movement state (PlayerMoveAnimUpdateState). */
static void (*const _PlayerMoveAnim_apStateFuncs[11])(PlyrInfo_t *) = {
    PlayerMoveAnimUpdateStand,
    PlayerMoveAnimUpdateMove,
    PlayerMoveAnimUpdateMove,
    PlayerMoveAnimUpdateMove,
    PlayerMoveAnimUpdateKeep,
    PlayerMoveAnimUpdateLimited,
    PlayerMoveAnimUpdateSpecial,
    PlayerMoveAnimUpdateSpecial,
    PlayerMoveAnimUpdateTurn,
    PlayerMoveAnimUpdateDefault,
    PlayerMoveAnimUpdateHold,
};
#include "PlayerMoveState.cpp"
#include "PlayerAnim.cpp"
#include "AnimScript.cpp"
#include "AnimPlayback.cpp"
#include "CatchAnim.cpp"
#include "CatchUp.cpp"
#include "CelebrationBlocks.cpp"
#include "PlyrObject.cpp"
#include "PlyrTrack.cpp"
#include "GameClock.cpp"
#include "DefPred.cpp"
#include "LivePlayPhase.cpp"
#include "PlayResult.cpp"
#include "Stadium.cpp"
#include "PlyrOverlayAnim.cpp"
#include "DefReact.cpp"
#include "HandoffCam.cpp"
#include "Gamebreaker.cpp"
#include "GameEnd.cpp"
#include "GameSkill.cpp"
#include "GamePlay.cpp"
#include "PlyrHand.cpp"
#include "GameTip.cpp"
#include "HotRoute.cpp"
#include "ResHold.cpp"
#include "PlyrIK.cpp"
#include "CallbackList.cpp"
#include "PlayMotion.cpp"
#include "GameEvent.cpp"
#include "Overtime.cpp"
#include "PenaltyCall.cpp"
#include "Motion.cpp"
#include "PlayCallPhase.cpp"
#include "PlyrSetup.cpp"
#include "PlyrCtrl.cpp"
#include "PostPlayPhase.cpp"
#include "Practice.cpp"
#include "PreGamePhase.cpp"
#include "PreSnapPhase.cpp"
#include "PlyrDbQuery.cpp"
#include "PassLane.cpp"
#include "GameRestart.cpp"
#include "PlyrSwing.cpp"
#include "SortList.cpp"
#include "GameBreak.cpp"
#include "PlyrAnimWall.cpp"
#include "FieldFx.cpp"
#include "Surface.cpp"
#include "PlyrContact.cpp"
#include "PlyrTurn.cpp"
#include "Turbo.cpp"
#include "PlyrTurnAnim.cpp"
#include "PlyrLineUp.cpp"
#include "PlyrContactQuery.cpp"

extern "C" {
static inline void _PreSnapPhaseEnter(float dt)
{
    gPreSnapPhase->OnEnter(dt);
}

static inline void _PreSnapPhaseUpdate(float dt)
{
    gPreSnapPhase->OnUpdate(dt);
}

static inline void _PreSnapPhaseExit(float dt)
{
    gPreSnapPhase->OnExit(dt);
}

static inline void _PostPlayPhaseEnter(float dt)
{
    gPostPlayPhase->OnEnter(dt);
}

static inline void _PostPlayPhaseUpdate(float dt)
{
    gPostPlayPhase->OnUpdate(dt);
}

static inline void _PostPlayPhaseExit(float dt)
{
    gPostPlayPhase->OnExit();
}

static inline void _PreGamePhaseEnter(float dt)
{
    gPreGamePhase->OnEnter(dt);
}

static inline void _PreGamePhaseUpdate(float dt)
{
    gPreGamePhase->OnUpdate(dt);
}

static inline void _PreGamePhaseExit(float dt)
{
    gPreGamePhase->OnExit();
}

static inline void _GamePhase7Enter(float dt)
{
    gGameEndPhase->OnEnter(dt);
}

static inline void _GamePhase7Update(float dt)
{
    gGameEndPhase->OnUpdate(dt);
}

static inline void _GamePhase7Exit(float dt)
{
    gGameEndPhase->OnExit();
}

static inline void _PlayCallPhaseEnter(float dt)
{
    _PlayCall_pPhase->OnEnter(dt);
}

static inline void _PlayCallPhaseUpdate(float dt)
{
    _PlayCall_pPhase->OnUpdate(dt);
}

static inline void _PlayCallPhaseExit(float dt)
{
    _PlayCall_pPhase->OnExit(dt);
}

static inline void _LivePlayPhaseEnter(float dt)
{
    _LivePlay_pPhase->OnEnter(dt);
}

static inline void _LivePlayPhaseUpdate(float dt)
{
    _LivePlay_pPhase->OnUpdate(dt);
}

static inline void _LivePlayPhaseExit(float dt)
{
    _LivePlay_pPhase->OnExit();
}

static inline void _QuarterEndPhaseEnter(float dt)
{
    gQuarterEndPhase->OnEnter();
}

static inline void _QuarterEndPhaseUpdate(float dt)
{
    gQuarterEndPhase->OnUpdate(dt);
}

static inline void _QuarterEndPhaseExit(float dt)
{
    gQuarterEndPhase->OnExit();
}
}

DefPred gDefPred;

LivePlayPhase _LivePlay_sPhase;

GameEndPhase _GameEnd_sPhase;

PlayCallPhase _PlayCall_sPhase;

PostPlayPhase _PostPlay_sPhase;

PreGamePhase _PreGame_sPhase;

PreSnapPhase _PreSnap_sPhase;

float _Turbo_fCooldownFrames = 100.0f / gFrameTimeScale;

/* .sbss 0x803EC91C-0x803EC99C and .bss 0x8030C0B4-0x803192BC (declared in address order after the
   includes). */
void *_PlayerAnim_pFrameCache;
void *_PlayerAnim_pBigObjFrameCache;
AnmsState_t *_Anms_pState;
ScrmPlayResult_t *_Anms_pPlayResult;
Block_80099630 *_Catch_pState;
TimedSlotPool_t gTimedSlots;
void *_PlyrOverlayAnim_pFile;
int _PlyrOverlayAnim_iAnimSlot;
int _PlyrOverlayAnim_iAnimIndex;
AnimFrameKeys_t *_PlyrOverlayAnim_pKeys;
int _PlyrOverlayAnim_bActive;
HandoffCamState_t _HandoffCam_sState;
GamebreakerTeamState_t *_Gamebreaker_apTeamState[2];
int _Gamebreaker_iCinemaScene;
char *_GameEnd_pSceneBuffer;
char *_GameEnd_apSceneBuffers[2];
int _GameTip_iCheckCount;
int _GameTip_iHumanSnapRun;
int _ResHold_iHeap;
PlyrIKPool_t *_PlyrIK_pPool;
PlyrIKLimit_t *_PlyrIK_pLimits;
int _PlyrIK_iLimitsPerSet;
int _PlyrIK_aiUnused[2];
PreGameState_t *_PreGame_pState;
int _PreGame_apSceneBuffers[2];
int _PreGame_iUnused;

Vec3_t _Anms_avOutline[10];
float _Anms_afSavedScales[14];
AnimSeqDynSlot_t _AnimSeq_aDynSlots[2];
AnmsSceneParams_t _Anms_sPreviewParams;
int _Anms_aiPinnedPlayers[14];
AnimPlaybackSlot_t _AnimPlayback_aSlots[2];
Record_80097518 _CatchAnim_aStateLists[3];
Entry_80219044 _Celebration_sReplayArg;
StadiumCallbacks_t _Stadium_sCallbacks;
StadiumState_t _Stadium_sState;
PlyrOverlayAnimStateFn_t _PlyrOverlayAnim_apHandlers[11];
int _PlyrOverlayAnim_aUnusedBlend[265];
PlyrInfo_t *_Gamebreaker_apTintedPlayers[2][2];
int _Gamebreaker_aUnusedBss[6];
GamebreakerSceneState_t _GamebreakerScene_sState;
FeatAward_t _GameEnd_sFeatAward;
Entry_80219044 _GameEnd_sFeatNameArg;
Entry_80219044 _GameEnd_sFeatTextArg;
int (*_PlyrHand_apHandlers[6])(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord,
                       AnimChannel_t *pEntries, PlyrSlot_t *p, unsigned int phase);
AnimBlendList _PlyrHand_sBlendList;
void *_PlyrHand_apFrames[11];
int _PlyrHand_aUnusedBss[22];
unsigned char _GameTip_abShown[15];
unsigned char _GameTip_abTriggered[15];
PlyrIKJointSource_t _PlyrIK_aJoints[32];
PenaltyState_t _PenaltyCall_sSaved;
PlyrAnimHandler_t _PlyrAnim_apHandlers[248];
SortListEntry_t _SortList_aEntries[3][50];
StateAnimList_t _PlyrAnim_aContactLists[10];
PlyrInfo_t *_PlyrContact_apTacklers[7];
StateAnimList_t _PlyrTurnAnim_sState143List;
StateAnimList_t _PlyrTurnAnim_sState144List;

unsigned int _Turbo_auMoveCost[12] = {
    (unsigned int)(gFrameTimeScale * 5416666.5f),
    200000000,
    150000000,
    150000000,
    100000000,
    100000000,
    (unsigned int)(gFrameTimeScale * 5416666.5f),
    0,
    100000000,
    200000000,
    200000000,
    75000000,
};

/* An anim-state handler table as AnimStSetUpObjectType registers it: handler count and table. */
struct AnimStateHandlers_t {
    unsigned short mCount;
    void *mpHandlers;
};

extern GameEndScene_t _GameEnd_sDefaultScene;

/* .sdata 0x803EA8AC-0x803EAC98, defined in address order. */
int _PlayerAnim_iUnused = 0;
void *_PlayerAnim_pPreloadBuffer = 0;
float _PlayerAnim_fC018MinValue = 0.49f;
float _PlayerAnim_fC003MinValue = 0.39f;
unsigned char _Anms_bSavedTrails = 0;
unsigned char _Anms_bOverlayBusy = 0;
unsigned char _Anms_bPauseBlocked = 0;
unsigned char _Anms_bHudIconsHidden = 0;
unsigned char _Anms_bPlayersPushed = 0;
int _Anms_iOutlineCount = 0;
unsigned char _Anms_bEndRequested = 0;
int _Anms_iCastFacingFlip = 0;
unsigned int _Anms_uSceneFrames = 0;
unsigned char _Anms_bForceNoCollision = 0;
unsigned char _Anms_bCastScaled = 0;
float _Anms_fMinBallSpeed = 0.0095f;
AnmsQueueEntry_t *_Anms_pQueue = 0;
int _Anms_aQbSlots[2] = {0, -1};
int _Anms_aHbSlots[2] = {1, -1};
int _Anms_aFbSlots[2] = {2, -1};
int _Anms_aTeSlots[2] = {4, -1};
int _Anms_aWrSlots[2] = {3, -1};
int _Anms_aKSlots[2] = {19, -1};
int _Anms_aPSlots[2] = {20, -1};
int _Anms_aSsSlots[2] = {18, -1};
AnimPlaybackSys_t *_AnimPlayback_pSys = 0;
int _AnimPlayback_aiSlotBase[2] = {19, 56};
float _CatchAnim_fPassScoreBonus = 0.5f;
unsigned char _Catch_bEvenParity = 1;
float _PlyrReach_fBlendFrames = 6.0f;
float _PlyrReach_fWristRaise = 1.0f;
unsigned char _PlyrReach_bEnabled = 0;
unsigned char _CatchAnim_bFilterOffensePass = 1;
float _CatchAnim_fPassReachScale = 0.75f;
unsigned char _CatchAnim_uExtraDelay = 0;
CatchUpState_t *_CatchUp_pState = 0;
float _CatchUp_fUnusedOtherScale1 = 2.0f;
float _CatchUp_fUnusedOwnScale1 = 0.5f;
float _CatchUp_fFumbleOtherScale = 4.0f;
float _CatchUp_fFumbleOwnScale = 1.0f;
float _CatchUp_fDefendBallOtherScale = 4.0f;
float _CatchUp_fDefendBallOwnScale = 1.0f;
float _CatchUp_fDelayOtherScale = 4.0f;
float _CatchUp_fDelayOwnScale = 1.0f;
float _CatchUp_fTargetRollOtherScale = 2.0f;
float _CatchUp_fTargetRollOwnScale = 1.0f;
float _CatchUp_fContactOtherScale = 2.0f;
float _CatchUp_fContactOwnScale = 0.75f;
float _CatchUp_fUnusedOtherScale2 = 4.0f;
float _CatchUp_fUnusedOwnScale2 = 1.0f;
CelebrationBlock_t *_Celebration_apBlocks[2] = {0, 0};
unsigned char _Celebration_bUnusedFlag = 0;
int _Celebration_iReplayChannel = -1;
char _Celebration_szReplay[7] = "Replay";
unsigned char _Celebration_bReplayPrompt = 0;
int _PlyrTrack_iMinTurnYaw = -1398101;
int _PlyrTrack_iMaxTurnYaw = 1398101;
int _PlyrTrack_iLookLimit = 5126371;
GameClockState_t *_GameClock_pState = 0;
float _DefCover_fDeepZoneNear = 9.5f;
float _DefCover_fShortZoneGoalMargin = 5.0f;
float _DefCover_fShortZoneDepth = 10.0f;
float _DefCover_fShortZoneNear = -6.0f;
float _DefPred_fEarlyEngageFrames = 90.0f;
float _DefPred_fEarlyBallChanceScale = 0.5f;
float _DefPred_fLooseBallRange = 15.0f;
float _DefPred_fLooseBallDefChance = 2.0f;
float _DefPred_fLooseBallOffWeight = 2.0f;
int _DefPred_iReactRollRange = 392;
int _DefPred_iReactMinChance = 12;
int _DefPred_iReactMaxChance = 255;
int _DefPred_aDependencies = 0;
unsigned char _DefPred_bShowAlerts = 0;
LivePlayPhase *_LivePlay_pPhase = &_LivePlay_sPhase;
void **_LivePlay_pPadHandlers = 0;
unsigned int _PlayResult_uEventBits = 0;
unsigned char _Stadium_bResOpen = 0;
void *_Stadium_pResDevice = 0;
unsigned char _Stadium_bCamPastEndLine = 0;
AnimStateHandlers_t gPlyrOverlayAnimHandlers = {11, _PlyrOverlayAnim_apHandlers};
float _DefReact_fTurnMinDist = 2.0f;
float _DefReact_fTurnMaxDist = 7.0f;
float _DefReact_fTurnMaxAngle = 80.0f;
float _DefReact_fFacingTargetAngle = 30.0f;
unsigned int _DefReact_uInRangeDistSqr = 0x40;
unsigned char _Gamebreaker_uOffenseLevel11 = 4;
void (*_Gamebreaker_apApplyFns[2])(int team) = {GamebreakerApplyOffense, GamebreakerApplyDefense};
void (*_Gamebreaker_apUpdateFns[2])(int team) = {GamebreakerUpdateOffense, GamebreakerUpdateDefense};
void (*_Gamebreaker_apRemoveFns[2])(int team) = {GamebreakerRemoveOffense, GamebreakerRemoveDefense};
int _Gamebreaker_aiUnusedPair[2] = {0, 0};
int _Gamebreaker_aiLeadLevels[2] = {8, -8};
int _Gamebreaker_aiSavedState[2] = {0, 0};
unsigned char _Gamebreaker_uActiveTeam = 0;
unsigned char _Gamebreaker_bCutscenePlaying = 0;
unsigned char _Gamebreaker_bSavedTrails = 0;
unsigned char _Gamebreaker_bCinemaStarted = 0;
unsigned char _Gamebreaker_uCinemaSide = 0;
unsigned char _Gamebreaker_bForceDisabled = 0;
float _Gamebreaker_fOffBoostRating4 = 1.15f;
float _Gamebreaker_fOffBoostRating3 = 1.0f;
float _Gamebreaker_fOffBoostRating0 = 1.0f;
float _Gamebreaker_fOffBoostRating6 = 1.0f;
float _Gamebreaker_fOffBoostRating1 = 1.0f;
float _Gamebreaker_fOffBoostRating2 = 1.0f;
float _Gamebreaker_fOffBoostRating7 = 1.0f;
float _Gamebreaker_fDefBoostRating4 = 1.15f;
float _Gamebreaker_fDefBoostRating8 = 1.0f;
float _Gamebreaker_fDefBoostRating0 = 1.0f;
float _Gamebreaker_fDefBoostRating5 = 1.0f;
float _Gamebreaker_fDefBoostRating9 = 1.0f;
unsigned char _GamebreakerScene_bQueued = 0;
unsigned char _GamebreakerScene_bStarted = 0;
GameEndState_t *_GameEnd_pState = 0;
GameEndPhase *gGameEndPhase = &_GameEnd_sPhase;
int _GameEnd_iSceneIndex = 0;
unsigned int _GameEnd_uBufferIndex = 0;
unsigned char _GameEnd_bSingleBuffer = 0;
unsigned char _GameEnd_bStoryScene = 0;
unsigned char _GameEnd_bFeatAwardsShowing = 0;
unsigned int _GameEnd_uFeatIndex = 0;
GameEndScene_t *_GameEnd_pDefaultScenes = &_GameEnd_sDefaultScene;
int _GameEnd_iUnused = 0;
float _GameSkill_fLevel0Scale18 = -0.25f;
float _GameSkill_fLevel0Scale1C = -0.25f;
float _GameSkill_fLevel0Scale20 = -0.25f;
float _GameSkill_fLevel0Scale24 = -0.25f;
GameSkillState_t *_GameSkill_pState = 0;
float _GameSkill_fLevel0Factor = 1.5f;
float _GameSkill_fUnusedScaleA = 0.8f;
float _GameSkill_fUnusedScaleB = 1.1f;
float _GameSkill_fMoveDelayScale = 2.0f;
unsigned short _GameSkill_auTackleTurnLimit[3] = {0x3C, 0x19, 0xA};
GamePlayState_t *_GamePlay_pState = 0;
unsigned char _PlyrHand_auPoseIndex[4] = {0, 0, 1, 0};
unsigned char _PlyrHand_auAnimIndex[4] = {0, 1, 0, 0};
AnimStateHandlers_t gPlyrHandAnimHandlers = {6, _PlyrHand_apHandlers};
unsigned char _GameTip_bPending = 0;
unsigned char _GameTip_bOpen = 0;
int _GameTip_iPendingIndex = 0;
unsigned char _GameTip_bSuppressed = 0;
unsigned char _GameTip_bResetHistory = 0;
HotRouteState_t *_HotRt_pState = 0;
int _HotRt_aiRouteCmds[2] = {31, 33};
void *_ResHold_pList = 0;
unsigned char _PlyrIK_bInitialized = 0;
int _PlyrIK_iSolveIterations = 4;
CallbackListState_t *_CallbackList_pState = 0;
unsigned char _PlayMotion_auBlockingCmds[4] = {0x1B, 0x44, 1, 0x1F};
PlayMotionState_t *_PlayMotion_pState = 0;
int _GameEvent_iMonitor = 255;
int *_Overtime_pState = 0;
PenaltyState_t *_PenaltyCall_pState = 0;
int _PenaltyCall_iFoulSerial = 0;
int _PlayCall_iShownClock = 25;
unsigned char _PlayCall_bResumeClockPending = 0;
unsigned char _PlayCall_bClockHeld = 0;
int _PlayCall_iLastHuddleScene = 0;
PlayCallState_t *_PlayCall_pState = 0;
PlayCallPhase *_PlayCall_pPhase = &_PlayCall_sPhase;
AnimStateHandlers_t gPlyrAnimHandlers = {248, _PlyrAnim_apHandlers};
unsigned char _PlyrCtrl_uLeadFrames = 0xA;
float _PlyrCtrl_fSwitchFarScale = 2.0f;
float _PlyrCtrl_fSwitchNearScale = 0.75f;
float _PlyrCtrl_fSwitchAheadWeight = 0.2f;
float _PlyrCtrl_fSwitchDirBlend = 0.5f;
unsigned char _PlyrCtrl_uHoldFrames = 8;
unsigned char _PlyrCtrl_bFirstSideMove = 1;
unsigned char _PlyrCtrl_bSecondSideMove = 1;
float _PlyrCtrl_fSideMoveAngle = 80.0f;
PlyrCtrlState_t *_PlyrCtrl_pState = 0;
unsigned char _PlyrCtrl_uPursuitMinAngle = 0x3C;
unsigned char _PlyrCtrl_uPursuitMaxAngle = 0x78;
short _PlyrCtrl_iPursuitMinDist = 4;
short _PlyrCtrl_iPursuitMaxDist = 100;
short _PlyrCtrl_iPursuitAngleSlack = 10;
short _PlyrCtrl_iPursuitRangeSlack = 0;
float _PlyrCtrl_fUnused = 6.0f;
unsigned char _FieldFx_bActive = 0;
PostPlayState_t *_PostPlay_pState = 0;
unsigned char _PostPlay_bAutoReplayStarted = 0;
unsigned char _PostPlay_bAutoReplayEnabled = 0;
unsigned char _PostPlay_bReplayPrompted = 0;
int _PostPlay_iReplayChannel = -1;
PostPlayPhase *gPostPlayPhase = &_PostPlay_sPhase;
PracticeState_t *_Practice_pState = 0;
int _Practice_iUnused = 15;
PreGamePhase *gPreGamePhase = &_PreGame_sPhase;
unsigned char _PreGame_bIntroDone = 0;
unsigned char _PreGame_uSceneIndex = 0;
unsigned char _PreGame_uLoadParity = 1;
unsigned int _PreGame_uUsedPlayersTeam0 = 0;
unsigned int _PreGame_uUsedPlayersTeam1 = 0;
unsigned char _PreGame_bNextAudioPosted = 0;
unsigned char _PreGame_uTeamToggle = 0;
unsigned char _PreGame_bOutroFadeStarted = 0;
unsigned char _PreGame_bIntroTipShown = 0;
PreSnapPhase *gPreSnapPhase = &_PreSnap_sPhase;
PreSnapState_t *_PreSnap_pState = 0;
float _PreSnap_afMenuTimer[2] = {0.0f, 0.0f};
unsigned char _PreSnap_bPlayButtonPressed = 0;
unsigned char _PreSnap_uRumbleOnTime = 0xA;
unsigned char _PreSnap_uRumbleOffTime = 0xA;
unsigned char _PreSnap_uRumbleDuration = 0x3C;
unsigned char _GameRestart_bRestarted = 0;
unsigned char _GameRestart_bInProgress = 0;
float _PlyrSwing_fSwing9SwayScale = 70000.0f;
float _PlyrSwing_fSwing9TiltScale = 0.9f;
float _PlyrSwing_fSwing9Damping = 0.9f;
float _PlyrSwing_fSwing5SwayScale = 50000.0f;
float _PlyrSwing_fSwing5TiltScale = 0.9f;
float _PlyrSwing_fSwing5Damping = 0.9f;
unsigned char _GameBreak_bPauseRequested = 0;
unsigned char _GameBreak_bFullReset = 0;
float _PlyrContact_fWallFacingAngle = 35.0f;
float _PlyrContact_fWallReach = 2.0f;
float _PlyrContact_fWallReachLong = 9.0f;
int _FieldFx_iIndex = 0;
unsigned char _FieldFx_bIndexSet = 0;
short _PlyrContact_iSlipRatingMax = 100;
float _PlyrContact_fSlipFallChance = 0.5f;
float _PlyrContact_fSlipStumbleChance = 0.9f;
float _PlyrContact_fBallNearRange = 5.0f;
unsigned int _PlyrContact_uTackleChanceDivisor = 0x50;
float _PlyrContact_fEvenHitMaxAngle = 100.0f;
float _PlyrContact_fEvenHitSideMinAngle = 70.0f;
float _PlyrContact_fEvenHitSideMaxAngle = 110.0f;
float _PlyrContact_fEvenHitSidelineMargin = 3.0f;
float _PlyrContact_fStripChance = 1.0f;
float _PlyrContact_fWallQueryAngle = 15.0f;
float _PlyrContact_fWallQueryValue = 0.6f;
float _PlyrContact_fWallSidelineMargin = 5.0f;
float _PlyrContact_fBallApproachAngle = 45.0f;
float _PlyrContact_fTackleRangeScale = 1.0f;
float _PlyrContact_fDiveSpeedScale = 1.0f;
float _PlyrContact_fDiveReachScale = 1.0f;
float _Turbo_fAheadBonus = 4.0f;
float _Turbo_fSlottedBonus = 25.0f;
float _Turbo_fFlaggedPenalty = 900.0f;
float _Turbo_fStatePenalty = 16.0f;
TurboState_t *_Turbo_pState = 0;
unsigned char _Turbo_uRumbleOnTime = 0xA;
unsigned char _Turbo_uRumbleOffTime = 0xA;
AnimFileStateAnimList_t *_PlyrTurnAnim_pTable = 0;
int _PlyrTurnAnim_iState = 0;
unsigned char _PlyrTurnAnim_bMirror = 0;
FieldPoint_t _PlyrTurnAnim_sTarget = {0.0f, 0.0f};
int _PlyrTurnAnim_iTargetAngle = 0;
int _PlyrTurnAnim_iTurnDelta = 0;
float _PlyrTurnAnim_fSpeedRatio = 1.0f;
unsigned char _PlyrTurnAnim_bBeyond = 0;
unsigned char _PlyrTurnAnim_bNoDrift = 0;
float _PlyrTurnAnim_fInPlaceTime = 1.8f;
float _PlyrTurnAnim_fToTargetTime = 1.4f;
float _PlyrTurnAnim_fFramesPerStep = 2.0f;
float _PlyrContactCmd_fWallAngle = 45.0f;
float _PlyrContact_fSpanMargin = 1.75f;
float _PlyrContactCmd_fWallReach = 3.0625f;
float _PlyrContactCmd_fPlayAngle = 115.0f;
float _PlyrContactCmd_fAnchorPush = 0.0f;
float _PlyrContactCmd_fAnchorPushKind2 = 0.0f;
unsigned char _PlyrContactCmd_bWallDetourCheck = 1;
float _PlyrContactCmd_fWallDetourRatio = 0.7f;
int _PlyrContactCmd_iUnused = 0;

/* .data 0x802D7094-0x802DA864, defined in address order. */
extern "C" {
void CamInterpUpdateEaseInOut(CamInterp_t *pInterp, int steps);
void CamInterpUpdateSine(CamInterp_t *pInterp, int steps);
void CamInterpUpdateLinear(CamInterp_t *pInterp, int steps);
void CamInterpUpdateSnap(CamInterp_t *pInterp, int steps);
}

struct PostPlayCamShot_t {
    float mValues[14];
    CamInterpFunc_t mpInterp[4];
    unsigned int mWords[4];
    void (*mpCallback)(int value);
    int mTail[2];
};

struct PostPlayCamShotB_t {
    float mValues[14];
    CamInterpFunc_t mpInterp[4];
    int mTail[5];
};

struct PostPlayCamShotEntry_t {
    int mKind;
    void *mpShot;
};

struct CamPath_t {
    float mValues[29];
    CamInterpFunc_t mpInterp[3];
    int mTail[5];
};

struct Record_802DA7C8 {
    float mValues[5];
    unsigned char mBytes[4];
    int mTail[6];
};

AnimFileBufferDef_t _PlayerAnim_aFrontEndBuffers[5] = {{0xA000, 0, {0, 0}, 0}, {0xA000, 0, {0, 0}, 0}, {0x3000, 0, {0, 0}, 0}, {0x1800, 0, {0, 0}, 0}, {0x1800, 0, {0, 0}, 0}};
AnimFileConfig_t _PlayerAnim_sFrontEndFileConfig = {0, 1, 0xF, 5, 8, 0, 0, 2, _PlayerAnim_aFrontEndBuffers};
AnimFileBufferDef_t _PlayerAnim_aInGameBuffers[7] = {{0xF000, 0, {0, 0}, 0}, {0xF000, 0, {0, 0}, 0}, {0x1800, 0, {0, 0}, 0}, {0x1800, 0, {0, 0}, 0}, {0x1800, 0, {0, 0}, 0}, {0x3C00, 0, {0, 0}, 0}, {0x3C00, 0, {0, 0}, 0}};
AnimFileConfig_t _PlayerAnim_sInGameFileConfig = {0, 1, 0x1E, 7, 0x36, 0, 0, 2, _PlayerAnim_aInGameBuffers};
int _PlayerAnim_aiEffectBones[30] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29};
int _PlayerAnim_aiParticleEffects[3] = {21, 5, 1};
PlayerAnimResidentFile_t _PlayerAnim_aResidentFiles[17] = {81, 0, 0, 64, 1, 0, 72, 1, 0, 73, 1, 0, 78, 0, 0, 79, 0, 0, 80, 0, 0, 65, 1, 0, 66, 1, 0, 67, 1, 0, 68, 1, 0, 69, 1, 0, 70, 1, 0, 74, 1, 0, 82, 1, 0, 75, 1, 0, -1, 0, 0};
Vec3_t _AnimSeq_vAreaMin = {0.0f, 0.0f, 0.0f};
Vec3_t _AnimSeq_vAreaMax = {0.0f, 0.0f, 0.0f};
AnmsCastOverride_t _Anms_sCastOverride = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
CelebrationBlockFns_t _Anms_sCelebBlockEntry = {PlayResultSeqStart, AnmsCelebUpdate, AnmsCelebStop, (float (*)(int *))AnmsCelebGetTime};
AnmsScript_t _Anms_aPreGameScripts[14] = {0, 105, 0, 0, 0, 0, 0, 1, 103, 0, 0, 0, 0, 0, 2, 111, 0, 0, 0, 0, 0, 3, 122, 0, 0, 0, 0, 0, 4, 102, 0, 0, 0, 0, 0, 5, 106, 0, 0, 0, 0, 0, 6, 100, 0, 0, 0, 0, 0, 7, 121, 0, 0, 0, 0, 0, 8, 109, 0, 0, 0, 0, 0, 9, 104, 0, 0, 0, 0, 0, 10, 108, 0, 0, 0, 0, 0, 11, 101, 0, 0, 0, 0, 0, 12, 110, 0, 0, 0, 0, 0, 13, 107, 0, 0, 0, 0, 0};
AnmsScript_t _Anms_aPostPlayScripts[66] = {0, 7, 0, 0, 0, 0, 0, 1, 8, 0, 0, 0, 0, 0, 2, 13, 0, 0, 0, 0, 0, 3, 14, 0, 0, 0, 0, 0, 4, 9, 0, 0, 0, 0, 0, 5, 10, 0, 0, 0, 0, 0, 6, 11, 0, 0, 0, 0, 0, 7, 12, 0, 0, 0, 0, 0, 8, 31, 0, 0, 0, 0, 0, 9, 59, 0, 0, 0, 0, 0, 10, 34, 0, 0, 0, 0, 0, 11, 33, 0, 0, 0, 0, 0, 12, 19, 0, 0, 0, 0, 0, 13, 32, 0, 0, 0, 0, 0, 14, 15, 0, 0, 0, 0, 0, 15, 16, 0, 0, 0, 0, 0, 16, 30, 0, 0, 0, 0, 0, 17, 21, 0, 0, 0, 0, 0, 18, 27, 0, 0, 0, 0, 0, 19, 28, 0, 0, 0, 0, 0, 20, 26, 0, 0, 0, 0, 0, 21, 23, 0, 0, 0, 0, 0, 22, 22, 0, 0, 0, 0, 0, 23, 24, 0, 0, 0, 0, 0, 24, 25, 0, 0, 0, 0, 0, 25, 18, 0, 0, 0, 0, 0, 26, 29, 0, 0, 0, 0, 0, 27, 117, 0, 0, 0, 0, 0, 28, 41, 0, 0, 0, 0, 0, 29, 50, 0, 0, 0, 0, 0, 30, 58, 0, 0, 0, 0, 0, 31, 54, 0, 0, 0, 0, 0, 32, 61, 0, 0, 0, 0, 0, 34, 43, 0, 0, 0, 0, 0, 34, 43, 0, 0, 0, 0, 0, 35, 44, 0, 0, 0, 0, 0, 36, 48, 0, 0, 0, 0, 0, 37, 35, 0, 0, 0, 0, 0, 38, 36, 0, 0, 0, 0, 0, 39, 60, 0, 0, 0, 0, 0, 40, 42, 0, 0, 0, 0, 0, 41, 47, 0, 0, 0, 0, 0, 42, 49, 0, 0, 0, 0, 0, 43, 63, 0, 0, 0, 0, 0, 44, 64, 0, 0, 0, 0, 0, 45, 45, 0, 0, 0, 0, 0, 46, 37, 0, 0, 0, 0, 0, 47, 38, 0, 0, 0, 0, 0, 48, 39, 0, 0, 0, 0, 0, 49, 40, 0, 0, 0, 0, 0, 50, 55, 0, 0, 0, 0, 0, 51, 56, 0, 0, 0, 0, 0, 52, 57, 0, 0, 0, 0, 0, 53, 52, 0, 0, 0, 0, 0, 54, 46, 0, 0, 0, 0, 0, 55, 116, 0, 0, 0, 0, 0, 56, 51, 0, 0, 0, 0, 0, 57, 1, 0, 0, 0, 0, 0, 58, 2, 0, 0, 0, 0, 0, 59, 120, 0, 0, 0, 0, 0, 60, 119, 0, 0, 0, 0, 0, 61, 3, 0, 0, 0, 0, 0, 62, 4, 0, 0, 0, 0, 0, 63, 5, 0, 0, 0, 0, 0, 64, 6, 0, 0, 0, 0, 0, 65, 118, 0, 0, 0, 0, 0};
AnmsScript_t _Anms_aPostGameScripts[3] = {0, 124, 0, 0, 0, 0, 0, 1, 999, 0, 0, 0, 0, 0, 2, 123, 0, 0, 0, 0, 0};
AnmsScript_t _Anms_aStoryScripts[13] = {0, 125, 0, 0, 0, 0, 0, 1, 126, 0, 0, 0, 0, 0, 2, 127, 0, 0, 0, 0, 0, 3, 128, 0, 0, 0, 0, 0, 4, 129, 0, 0, 0, 0, 0, 5, 130, 0, 0, 0, 0, 0, 6, 131, 0, 0, 0, 0, 0, 7, 132, 0, 0, 0, 0, 0, 8, 133, 0, 0, 0, 0, 0, 9, 134, 0, 0, 0, 0, 0, 10, 135, 0, 0, 0, 0, 0, 11, 136, 0, 0, 0, 0, 0, 12, 137, 0, 0, 0, 0, 0};
AnmsPoidPair_t _Anms_aPoidPairs[13] = {125, 511, 32767, 126, 511, 32767, 127, 511, 32767, 128, 511, 32767, 129, 511, 32767, 130, 511, 32767, 131, 511, 32767, 132, 511, 32767, 133, 511, 32767, 134, 511, 507, 135, 511, 507, 136, 511, 507, 137, 504, 32767};
int _Anms_aiLineupIds[5][5] = {0, 1, 2, -1, -1, 3, 4, 5, 6, 7, 8, -1, -1, -1, -1, 9, 10, 11, -1, -1, 12, -1, -1, -1, -1};
unsigned int _Anms_aiCelebChance[14] = {0, 0x21, 0x21, 0x21, 0, 0x21, 0, 0, 0x21, 0, 0, 0, 0, 0};
AnmsBankFile_t _Anms_aBankFiles[6] = {
    {"Gamebreaker", 7, 8, 134},
    {"Gamebreaker", 9, 10, 136},
    {"Post Game", 11, 12, 164},
    {"Post Play", 13, 14, 167},
    {"Pre Game", 15, 16, 233},
    {"Story Mode", 17, 18, 247}
};
CamPath_t _Anms_sCamPath = {{0.0f, 0.0f, 0.5f, 70.5f, 0.0f, 40.0f, 90.5f, 0.0f, -20.0f, 4.0f, 6.0f, 0.0f, 0.0f, 1.1f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 30.0f, 20.0f, 0.0f, 0.0f, 0.0f}, {CamInterpUpdateSine, CamInterpUpdateSine, CamInterpUpdateEaseInOut}, {0, 0, 0, 8, 0}};
int _Anms_aiOLineSlots[6] = {5, 6, 7, 8, 9, -1};
int _Anms_aiDLineSlots[4] = {10, 11, 12, -1};
int _Anms_aiLinebackerSlots[4] = {13, 14, 15, -1};
int _Anms_aiDBackSlots[3] = {16, 17, -1};
float _CatchUp_afBoostScale[10] = {0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f};
float _CatchUp_afPenaltyScale[10] = {0.2f, 0.2f, 0.2f, 0.2f, 0.1f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f};
CelebrationBlockFns_t _Celebration_sReplayBlockEntry = {CelebrationReplayStart, (int (*)(int *))CelebrationReplayUpdate, CelebrationReplayStop, 0};
int _PlyrTrack_aiHeadIKParamsSide1[3] = {2318413, 0, 0};
int _PlyrTrack_aiHeadIKParamsSide2[3] = {2097152, 0, 0};
Vec3_t _PlyrTrack_vHeadOffset = {0.0f, 0.0f, 2.0f};
int _PlyrTrack_aiLookTargets[14] = {1, 65537, 131073, 196609, 262145, 327681, 393217, 257, 65793, 131329, 196865, 262401, 327937, 393473};
PlayResultSummary_t _PlayResult_aSummary[1] = {18, 0, 1, 0};
Vec3_t _Stadium_avLightDirs[12] = {-50.0f, -25.0f, 50.0f, -260.0f, -70.0f, 40.0f, 70.0f, -120.0f, 120.0f, -40.0f, 50.0f, 10.0f, 100.0f, -80.0f, 50.0f, 0.1f, 0.1f, 1.0f, 50.0f, 5.0f, 20.0f, -45.0f, 0.0f, 40.0f, -1.0f, -1.0f, 0.4f, -7.0f, 1.0f, 4.0f, -10.0f, 3.0f, 9.0f, 0.05f, 0.1f, 0.4f};
Vec3_t _Stadium_avSunPositions[12] = {-700.0f, -2000.0f, 400.0f, -700.0f, -2000.0f, 400.0f, -700.0f, -2000.0f, 400.0f, -700.0f, -2000.0f, 400.0f, -700.0f, -2000.0f, 400.0f, -700.0f, -2000.0f, 400.0f, -700.0f, -2000.0f, 400.0f, -700.0f, -2000.0f, 400.0f, -700.0f, -2000.0f, 400.0f, -700.0f, 100.0f, 400.0f, -700.0f, -2000.0f, 400.0f, -700.0f, -2000.0f, 400.0f};
unsigned char _Stadium_aScreenTints[12][4] = {0xC8, 0x82, 0x50, 0x26, 0xB9, 0xE1, 0x41, 0x14, 0, 0, 0, 0, 0xC8, 0x82, 0x50, 0xD, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xAE, 0xBB, 0x7D, 0x1A, 0, 0, 0, 0, 0x7D, 0xC8, 0x7D, 0x33, 0xB4, 0xC8, 0xC8, 0x33, 0, 0, 0, 0};
int _Stadium_aiScreenTintModes[12] = {1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0};
unsigned char _Stadium_aGamebreakerTints[12][4] = {{0x64, 0x64, 0x64, 0x66}, {0x64, 0x64, 0x64, 0x40}, {0x64, 0x64, 0x64, 0x15}, {0xDC, 0xDC, 0xDC, 0x5A}, {0x64, 0x64, 0x64, 0x5A}, {0xC8, 0xC8, 0xC8, 0x73}, {0xC8, 0xC8, 0xC8, 0x8C}, {0xB9, 0xB9, 0xB9, 0x8C}, {0xC8, 0xC8, 0xC8, 0x73}, {0xDC, 0xDC, 0xDC, 0x5A}, {0x64, 0x64, 0x64, 0x8C}, {0xDC, 0xDC, 0xDC, 0x73}};
void (*_DefReact_apParamFuncs[11])(PlyrInfo_t *p, PlyrInfo_t *pOther, int index,
                                 DefReactParams_t *pParams) = {DefReactParamsBoost, 0, DefReactParamsByState, 0, DefReactParamsByDistance, DefReactParamsByDistance, DefReactParamsBoost, DefReactParamsBoost, DefReactParamsBoost, DefReactParamsBoost, DefReactParamsAlways};
int (*_DefReact_apTestFuncs[11])(PlyrInfo_t *p, PlyrInfo_t *pTarget,
                               PlyrInfo_t *pOther, DefReactCounts_t *pPair) = {DefReactTestFirstInView, DefReactTestDecayChance, DefReactTestByRole, DefReactTestFirstInView, DefReactTestNearFacing, DefReactTestNearFacing, DefReactTestFirstInView, DefReactTestFirstInView, DefReactTestFirstInView, DefReactTestBothInView, DefReactTestEngaged};
int (*_DefReact_apSteerFuncs[11])(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState) = {DefReactSteerIntercept, DefReactSteerToTarget, DefReactSteerLead, (int (*)(PlyrInfo_t *, PlyrInfo_t *, int *))DefReactSteerStop, DefReactSteerFlank, DefReactSteerInterceptOnce, DefReactSteerIntercept, DefReactSteerIntercept, DefReactSteerIntercept, DefReactSteerFixedHeading, DefReactSteerMatchHeading};
float _DefReact_afFastTurnThreshold[11] = {28.0f, 12.0f, 12.0f, 12.0f, 12.0f, 12.0f, 28.0f, 28.0f, 28.0f, 12.0f, 25.0f};
float _DefReact_afTurnThreshold[11] = {20.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 20.0f, 20.0f, 20.0f, 4.0f, 20.0f};
int _Gamebreaker_aCinematics[2][3] = {0, 114, 115, 1, 112, 113};
unsigned int _Gamebreaker_aSceneIds[8][7] = {0xC, 0xD, 0xE, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x50503034, 9, 0xA, 0xB, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x50503034, 0x14, 0x15, 0x16, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x50503032, 0x12, 0x13, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x50503034, 0xF, 0x10, 0x11, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x50503034, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0xFFFFFFFF, 0x50503032, 6, 7, 8, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x50503132, 0, 1, 2, 3, 4, 5, 0x50503131};
unsigned int _Gamebreaker_aPinTags[14] = {0x50503031, 0x50503034, 0x50503035, 0x50503033, 0x50503036, 0x50503032, 0x50503037, 0x50503134, 0x50503038, 0x50503130, 0x50503039, 0x50503131, 0x50503132, 0x50503133};
unsigned int _Gamebreaker_aPinTagsMiniGame[14] = {0x50503031, 0x50503034, 0x50503032, 0x50503033, 0x50503036, 0x50503035, 0x50503037, 0x50503134, 0x50503039, 0x50503130, 0x50503038, 0x50503131, 0x50503133, 0x50503132};
unsigned int _Gamebreaker_aPinTagsScene7[14] = {0x50503031, 0x50503037, 0x50503032, 0x50503033, 0x50503036, 0x50503034, 0x50503035, 0x50503134, 0x50503039, 0x50503130, 0x50503038, 0x50503131, 0x50503133, 0x50503132};
unsigned int _Gamebreaker_aPinTagsScene4[14] = {0x50503031, 0x50503035, 0x50503032, 0x50503033, 0x50503036, 0x50503034, 0x50503037, 0x50503134, 0x50503039, 0x50503130, 0x50503038, 0x50503131, 0x50503133, 0x50503132};
unsigned int _Gamebreaker_aPinTagsScene4Late[14] = {0x50503031, 0x50503035, 0x50503034, 0x50503033, 0x50503036, 0x50503032, 0x50503037, 0x50503134, 0x50503039, 0x50503130, 0x50503038, 0x50503131, 0x50503133, 0x50503132};
GameEndScene_t _GameEnd_sDefaultScene = {0, GameEndSceneOnBegin, GameEndSceneOnEnd, 0, 1, 0, 0, 0, 9999, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.1f};
GameEndScene_t _GameEnd_sStoryScene = {0, GameEndSceneOnBegin, GameEndSceneOnEnd, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 9999, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.1f};
float _GameSkill_afLevel2Blend[10][2] = {0.3f, 0.7f, 0.3f, 0.7f, 0.3f, 0.7f, 0.3f, 0.7f, 0.0f, 1.0f, 0.3f, 0.7f, 0.3f, 0.7f, 0.3f, 0.7f, 0.0f, 1.0f, 0.3f, 0.7f};
float _GameSkill_afLevel1Blend[10][2] = {0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f};
unsigned char _PlyrHand_aPartIndex[11][2] = {1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 0xA, 0xA, 0xB, 0xB};
unsigned char _PlyrHand_aPoseByKey[12] = {0xFF, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xA};
GameTip_t _GameTip_aTips[15] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 3, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 6, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 3, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 3, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 3, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 3, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 3, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 3, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 3, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 3, 2, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0};
PlyrIKLimit_t _PlyrIK_aDefaultLimits[32] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x1D, 0xFF, 0xFF, 0xFF, 0x1C, 1, 0, 0, 0x1D, 0xFF, 0xFF, 0xFF, 0xE3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x83, 0xFF, 0xFF, 0xFF, 0x1C, 1, 0, 0, 0x34, 0xFF, 0xFF, 0xFF, 0xCC, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x83, 0xFF, 0xFF, 0xFF, 0xE3, 0, 0, 0, 0x83, 0xFF, 0xFF, 0xFF, 0x7D, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFB, 0, 0, 0, 0x10, 0, 0, 0xFF, 0xFF, 0x40, 0, 0, 8, 0, 0, 0xFF, 0xF8, 0, 0, 0, 8, 0, 0, 0xFF, 0xE0, 0, 0, 0, 0x40, 0, 0, 0xFF, 0xE0, 0, 0, 0, 0x30, 0, 0, 0xFF, 0xE8, 0, 0, 0, 0x40, 0, 0, 0xFF, 0xF4, 0, 0, 0, 0x48, 0, 0, 0xFF, 0xF4, 0, 0, 0, 0xC, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE8, 0, 0, 0, 0x1C, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xEC, 0, 0, 0, 0x18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE8, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFB, 0, 0, 0, 0x10, 0, 0, 0xFF, 0xF8, 0, 0, 0, 0, 0xC0, 0, 0xFF, 0xF8, 0, 0, 0, 8, 0, 0, 0xFF, 0xE0, 0, 0, 0, 0x40, 0, 0, 0xFF, 0xD0, 0, 0, 0, 0x20, 0, 0, 0xFF, 0xC0, 0, 0, 0, 0x18, 0, 0, 0xFF, 0xF4, 0, 0, 0, 0x48, 0, 0, 0xFF, 0xF4, 0, 0, 0, 0xC, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE4, 0, 0, 0, 0x18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xEC, 0, 0, 0, 0x18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFC, 0, 0, 0, 0x18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFB, 0xFE, 0xFF, 0xFF, 0xB, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x5C, 0xFE, 0xFF, 0xFF, 0x16, 2, 0, 0, 0, 0, 0, 0, 0x71, 4, 0, 0, 0x8F, 0xFB, 0xFF, 0xFF, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
Vec3_t _PlyrIK_avLerpAccel[3] = {0.02f, 0.02f, 0.02f, 0.2f, 0.2f, 0.2f, 0.5f, 0.5f, 0.5f};
Vec3_t _PlyrIK_avLerpMax[3] = {0.05f, 0.05f, 0.05f, 0.3f, 0.3f, 0.3f, 0.5f, 0.5f, 0.5f};
const char *_PlayMotion_aSlotNames[2][5] = {"M1ri", "M2ri", "M3ri", "M4ri", "M5ri", "M1le", "M2le", "M3le", "M4le", "M5le"};
unsigned int _PlyrRatings_aAttrCodes[10] = {0x49474150, 0x4D554A50, 0x4B544250, 0x48544350, 0x44505350, 0x4B415450, 0x53535050, 0x4B4C4250, 0x564F4350, 0x54464450};
const char *_PlyrRatings_aAttrNames[10] = {"O-Moves", "Jumping", "Run Power", "Catching", "Speed", "Tackling", "Passing", "Blocking", "Coverage", "D-Moves"};
PostPlayCamShot_t _PostPlay_sCamShot = {{-29.5f, 62.0f, 3.0f, -29.5f, 62.0f, 3.0f, 0.0f, 0.0f, 15.0f, 55.0f, 55.0f, 0.0f, 225.0f, 225.0f}, {CamInterpUpdateSine, CamInterpUpdateSine, CamInterpUpdateSine, CamInterpUpdateEaseInOut}, {0xF0000, 0xFFFFFFF, 0x6, 0x100}, _PostPlayShotDone, {1, 0}};
PostPlayCamShotEntry_t _PostPlay_aCamShots[2] = {{0, &_PostPlay_sCamShot}, {1, 0}};
PostPlayCamShotB_t _PostPlay_sCamShotB = {{2.0f, -18.0f, 2.0f, 6.0f, -16.0f, 0.6f, 0.0f, -10.0f, 0.1f, 60.0f, 60.0f, 0.0f, 200.0f, -1.0f}, {CamInterpUpdateSine, CamInterpUpdateSine, CamInterpUpdateSine, CamInterpUpdateEaseInOut}, {0, 0, 0, 1, 0}};
PostPlayCamShotEntry_t _PostPlay_aCamShotsB[2] = {{0, &_PostPlay_sCamShotB}, {0, 0}};
const char *_PostPlay_aDefensePlayNames[216] = {
    "4-3", "Strong Zone", "4-3", "Lightning", "Nickel", "Cover 2", "4-3", "CB Blitz",
    "4-3", "Man Lock", "Nickel", "NB Blitz", "3-4", "Drop Zone", "4-3", "Lightning",
    "Nickel", "Cover 2", "4-3", "Strong Zone", "4-3", "Lightning", "Nickel", "Cover 2",
    "4-3", "CB Blitz", "4-3", "Man Lock", "Nickel", "NB Blitz", "3-4", "Drop Zone",
    "4-3", "Lightning", "Nickel", "Cover 2", "3-4", "Safe", "4-3", "Lightning",
    "Nickel", "Safe", "3-4", "Weak Blitz", "4-3", "CB Blitz", "Nickel", "NB Blitz",
    "3-4", "Drop Zone", "4-3", "Cover 2", "4-3", "Under 4", "3-4", "Safe",
    "4-3", "Lightning", "Nickel", "Safe", "3-4", "Weak Blitz", "4-3", "CB Blitz",
    "Nickel", "NB Blitz", "3-4", "Drop Zone", "4-3", "Cover 2", "4-3", "Under 4",
    "4-3", "Cover 2", "Nickel", "Cover 2", "Nickel", "SS Blitz", "3-4", "Safe",
    "4-3", "Strong Zone", "Nickel", "Safe", "Nickel", "Cover 2", "Nickel", "Robber",
    "Nickel", "Double Slot", "4-3", "Cover 2", "Nickel", "Cover 2", "Nickel", "SS Blitz",
    "3-4", "Safe", "4-3", "Strong Zone", "Nickel", "Safe", "Nickel", "Cover 2",
    "Nickel", "Robber", "Nickel", "Double Slot", "Nickel", "Double Z", "Nickel", "Cover 2",
    "Dime", "Double Wide", "4-3", "Lightning", "Nickel", "Cover 4", "Nickel", "Double Slot",
    "Nickel", "Double X", "Nickel", "NB Blitz", "Dime", "Double Wide", "Nickel", "Double Z",
    "Nickel", "Cover 2", "Dime", "Double Wide", "4-3", "Lightning", "Nickel", "Cover 4",
    "Nickel", "Double Slot", "Nickel", "Double X", "Nickel", "NB Blitz", "Dime", "Double Wide",
    "3-4", "Safe", "4-3", "Lightning", "Nickel", "Cover 4", "4-3", "Double TE",
    "4-3", "Safe", "Nickel", "Cover 4", "3-4", "Drop Zone", "4-3", "Lightning",
    "4-3", "Lightning", "3-4", "Safe", "4-3", "Lightning", "Nickel", "Cover 4",
    "4-3", "Double TE", "4-3", "Safe", "Nickel", "Cover 4", "3-4", "Drop Zone",
    "4-3", "Lightning", "4-3", "Lightning", "3-4", "Safe", "4-3", "Safe",
    "Nickel", "Cover 4", "4-3", "Safe", "4-3", "Lightning", "Nickel", "Cover 4",
    "3-4", "Safe", "4-3", "Lightning", "Nickel", "Cover 4", "3-4", "Safe",
    "4-3", "Safe", "Nickel", "Cover 4", "4-3", "Safe", "4-3", "Lightning",
    "Nickel", "Cover 4", "3-4", "Safe", "4-3", "Lightning", "Nickel", "Cover 4"
};
PracticeVoiceEvent_t _Practice_aVoiceEvents00[21] = {{128, 3, 7370}, {129, 4, 7370}, {135, 3, 8530}, {135, 4, 8530}, {130, 3, 12290}, {136, 3, 12290}, {130, 4, 12290}, {136, 4, 12290}, {128, 5, 12290}, {135, 5, 13590}, {130, 5, 15940}, {136, 5, 15940}, {128, 2, 15940}, {135, 2, 16740}, {130, 2, 19860}, {136, 2, 19860}, {129, 4, 19860}, {135, 4, 19860}, {130, 4, 32000}, {136, 4, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents01[37] = {{128, 2, 6850}, {135, 2, 7270}, {130, 2, 9170}, {136, 2, 9170}, {128, 7, 9500}, {135, 7, 10440}, {0, 3, 11500}, {2, 3, 12790}, {130, 7, 12790}, {136, 7, 12790}, {128, 8, 12790}, {135, 8, 13500}, {0, 1, 13500}, {2, 1, 15050}, {130, 8, 15050}, {136, 8, 15050}, {128, 3, 15050}, {128, 4, 15050}, {135, 3, 16910}, {135, 4, 16910}, {0, 7, 17390}, {0, 10, 17390}, {2, 7, 20920}, {2, 10, 20920}, {136, 3, 20920}, {136, 4, 20920}, {130, 3, 20920}, {130, 4, 20920}, {129, 1, 20920}, {135, 1, 22270}, {128, 7, 22740}, {135, 7, 23420}, {130, 7, 32000}, {136, 7, 32000}, {130, 1, 32000}, {136, 1, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents02[25] = {{128, 0, 7000}, {135, 0, 7600}, {130, 0, 8100}, {136, 0, 8100}, {128, 3, 8100}, {129, 4, 8100}, {135, 3, 8100}, {135, 4, 8100}, {130, 3, 11870}, {130, 4, 11870}, {136, 3, 11870}, {136, 4, 11870}, {129, 4, 11870}, {135, 4, 15940}, {130, 4, 20110}, {136, 4, 20110}, {128, 5, 20000}, {135, 5, 20000}, {130, 5, 21830}, {136, 5, 21830}, {129, 4, 21830}, {135, 4, 21830}, {130, 4, 32000}, {136, 4, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents03[27] = {{129, 5, 9450}, {135, 5, 11950}, {130, 5, 12950}, {136, 5, 12950}, {128, 3, 14850}, {128, 4, 14850}, {135, 3, 16950}, {135, 4, 16950}, {130, 3, 19950}, {130, 4, 19950}, {136, 3, 19950}, {136, 4, 19950}, {128, 1, 21450}, {128, 2, 21450}, {135, 1, 24250}, {135, 2, 24250}, {130, 1, 25550}, {130, 2, 25450}, {136, 1, 25450}, {136, 2, 25450}, {128, 0, 25950}, {130, 0, 27850}, {129, 5, 29850}, {135, 5, 30850}, {130, 5, 34850}, {136, 5, 34850}, {10, 0, 37000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents04[31] = {{128, 0, 6300}, {130, 0, 9700}, {129, 1, 9700}, {130, 1, 11700}, {3, 0, 13200}, {4, 0, 14800}, {128, 6, 15200}, {128, 7, 15200}, {128, 8, 15200}, {128, 9, 15200}, {128, 10, 15200}, {135, 6, 18700}, {135, 7, 18700}, {135, 8, 18700}, {135, 9, 18700}, {135, 10, 18700}, {130, 6, 19700}, {130, 7, 19700}, {130, 8, 19700}, {130, 9, 19700}, {130, 10, 19700}, {136, 6, 19700}, {136, 7, 19700}, {136, 8, 19700}, {136, 9, 19700}, {136, 10, 19700}, {129, 1, 20500}, {135, 1, 23000}, {130, 1, 24500}, {136, 1, 24500}, {10, 0, 27000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents05[31] = {{129, 5, 3100}, {0, 6, 4900}, {0, 9, 5800}, {130, 5, 7300}, {2, 6, 7300}, {2, 9, 7300}, {129, 5, 8000}, {135, 5, 8600}, {130, 5, 11500}, {136, 5, 11500}, {128, 3, 14100}, {128, 4, 14100}, {135, 3, 15700}, {135, 4, 15700}, {130, 3, 18500}, {130, 4, 18500}, {136, 3, 18500}, {136, 4, 18500}, {128, 1, 20500}, {128, 2, 20500}, {135, 1, 22000}, {135, 2, 22000}, {130, 1, 23500}, {130, 2, 23500}, {136, 1, 23500}, {136, 2, 23500}, {129, 5, 24700}, {135, 5, 26000}, {136, 5, 27800}, {130, 5, 27800}, {10, 0, 30000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents06[29] = {{128, 7, 2200}, {128, 8, 2200}, {135, 7, 6520}, {135, 8, 6520}, {130, 7, 15460}, {130, 8, 15460}, {136, 7, 15460}, {136, 8, 15460}, {129, 1, 15460}, {135, 1, 16180}, {128, 7, 18070}, {128, 8, 18070}, {135, 7, 18070}, {135, 8, 18070}, {128, 0, 19870}, {129, 1, 21930}, {135, 1, 21930}, {128, 7, 23170}, {128, 8, 23170}, {135, 7, 23170}, {135, 8, 23170}, {130, 1, 32000}, {136, 1, 32000}, {130, 7, 32000}, {130, 8, 32000}, {136, 7, 32000}, {136, 8, 32000}, {130, 0, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents07[25] = {{128, 5, 8100}, {135, 5, 9300}, {130, 5, 10500}, {136, 5, 10500}, {128, 10, 11550}, {128, 9, 12000}, {135, 10, 13000}, {135, 9, 13000}, {128, 2, 15300}, {135, 2, 15600}, {130, 2, 17500}, {136, 2, 17500}, {130, 10, 17500}, {130, 9, 17500}, {136, 10, 17500}, {136, 9, 17500}, {129, 1, 18000}, {135, 1, 19000}, {128, 2, 20500}, {135, 2, 20500}, {130, 1, 23500}, {136, 1, 23500}, {130, 2, 23500}, {136, 2, 23500}, {10, 0, 25000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents08[17] = {{128, 0, 5100}, {128, 1, 6790}, {135, 1, 6790}, {0, 1, 8530}, {0, 2, 8530}, {2, 1, 10000}, {130, 0, 10000}, {2, 2, 10000}, {5, 0, 10000}, {6, 0, 12890}, {130, 1, 12890}, {136, 1, 12890}, {129, 5, 12890}, {135, 5, 14670}, {130, 5, 32000}, {136, 5, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents09[29] = {{128, 4, 3600}, {128, 3, 4400}, {128, 5, 4400}, {130, 4, 6500}, {130, 3, 6500}, {130, 5, 6500}, {128, 6, 9750}, {128, 7, 10450}, {135, 6, 12150}, {135, 7, 12150}, {130, 6, 13500}, {130, 7, 13500}, {136, 6, 13500}, {136, 7, 13500}, {128, 2, 13500}, {135, 2, 13800}, {0, 5, 15900}, {130, 2, 17500}, {136, 2, 17500}, {2, 5, 17500}, {129, 1, 18500}, {135, 1, 19900}, {128, 2, 20300}, {135, 2, 20300}, {130, 1, 22500}, {136, 1, 22500}, {130, 2, 22500}, {136, 2, 22500}, {10, 0, 24000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents10[21] = {{128, 5, 8500}, {128, 3, 8500}, {135, 5, 9800}, {135, 3, 9800}, {130, 5, 13000}, {130, 3, 13000}, {136, 5, 13000}, {136, 3, 13000}, {128, 4, 14400}, {135, 4, 15600}, {130, 4, 19000}, {136, 4, 19000}, {128, 1, 20100}, {135, 1, 21100}, {130, 1, 23400}, {136, 1, 23400}, {129, 5, 23600}, {135, 5, 24100}, {130, 5, 28400}, {136, 5, 28400}, {10, 0, 29000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents11[33] = {{128, 9, 3230}, {128, 2, 4580}, {128, 9, 6700}, {128, 2, 7300}, {135, 9, 8290}, {135, 2, 8290}, {130, 9, 11330}, {130, 2, 11330}, {136, 9, 11330}, {136, 2, 11330}, {128, 8, 11330}, {135, 8, 12170}, {0, 2, 13070}, {2, 2, 14540}, {130, 8, 14540}, {136, 8, 14540}, {128, 10, 14540}, {128, 5, 15440}, {135, 10, 16750}, {135, 5, 16750}, {130, 10, 18170}, {130, 5, 18170}, {136, 10, 18170}, {136, 5, 18170}, {129, 1, 18170}, {135, 1, 18170}, {128, 10, 21480}, {128, 5, 21480}, {130, 10, 32000}, {130, 5, 32000}, {130, 1, 32000}, {136, 1, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents12[29] = {{129, 3, 10}, {129, 4, 10}, {135, 3, 3370}, {135, 4, 3370}, {130, 3, 5850}, {136, 3, 5850}, {130, 4, 5850}, {136, 4, 5850}, {128, 1, 5850}, {135, 1, 5850}, {130, 1, 9290}, {136, 1, 9290}, {129, 3, 9290}, {129, 4, 9290}, {135, 3, 11510}, {135, 4, 11510}, {129, 3, 14300}, {129, 4, 14300}, {135, 3, 14300}, {135, 4, 14300}, {130, 3, 19810}, {130, 4, 19810}, {129, 3, 19810}, {129, 4, 19810}, {130, 3, 32000}, {136, 3, 32000}, {130, 4, 32000}, {136, 4, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents13[29] = {{128, 0, 4570}, {135, 0, 6530}, {130, 0, 10860}, {136, 0, 10860}, {128, 6, 10860}, {128, 7, 10860}, {128, 8, 10860}, {128, 9, 10860}, {128, 10, 10860}, {130, 6, 13940}, {130, 7, 13940}, {130, 8, 13940}, {130, 9, 13940}, {130, 10, 13940}, {3, 0, 13940}, {4, 0, 18950}, {129, 1, 18950}, {135, 1, 21040}, {128, 9, 23400}, {128, 10, 23400}, {0, 2, 25240}, {0, 3, 25240}, {2, 2, 32000}, {2, 3, 32000}, {130, 9, 32000}, {130, 10, 32000}, {130, 1, 32000}, {136, 1, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents14[12] = {{129, 4, 1}, {135, 4, 5880}, {135, 4, 9060}, {136, 4, 11000}, {130, 4, 11000}, {128, 5, 11000}, {135, 5, 13650}, {136, 5, 17750}, {130, 5, 17750}, {135, 4, 17750}, {136, 4, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents15[33] = {{129, 1, 3750}, {130, 1, 5000}, {128, 2, 7750}, {128, 6, 8100}, {135, 2, 8600}, {135, 6, 8700}, {130, 2, 11000}, {130, 6, 11000}, {136, 2, 11000}, {136, 6, 11000}, {128, 7, 12500}, {135, 7, 13000}, {0, 4, 16500}, {2, 4, 19000}, {130, 7, 19000}, {136, 7, 19000}, {128, 0, 19540}, {129, 1, 21440}, {135, 1, 22000}, {130, 0, 23000}, {130, 1, 23000}, {136, 1, 23000}, {129, 1, 24000}, {128, 2, 26500}, {128, 6, 27000}, {128, 7, 27500}, {135, 1, 28000}, {130, 1, 29000}, {136, 1, 29000}, {130, 2, 29000}, {130, 6, 29000}, {130, 7, 29000}, {10, 0, 29000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents16[29] = {{129, 5, 3900}, {135, 5, 5000}, {130, 5, 6000}, {136, 5, 6000}, {128, 3, 8570}, {135, 3, 9300}, {0, 8, 11000}, {2, 8, 13500}, {130, 3, 13500}, {136, 3, 13500}, {128, 2, 15500}, {135, 2, 17100}, {0, 4, 19200}, {130, 2, 22000}, {136, 2, 22000}, {2, 4, 22000}, {128, 1, 22300}, {135, 1, 22900}, {130, 1, 26500}, {136, 1, 26500}, {129, 5, 28700}, {135, 5, 29300}, {0, 5, 30200}, {130, 5, 32000}, {136, 5, 32000}, {2, 5, 32000}, {0, 6, 34000}, {2, 6, 35500}, {10, 0, 36000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents17[25] = {{128, 4, 6000}, {128, 3, 6000}, {128, 5, 7000}, {128, 2, 7000}, {130, 4, 8500}, {130, 3, 8500}, {130, 5, 8500}, {130, 2, 8500}, {128, 6, 11550}, {128, 7, 12050}, {135, 6, 13750}, {135, 7, 13750}, {130, 6, 15000}, {130, 7, 15000}, {136, 6, 15000}, {136, 7, 15000}, {129, 1, 14500}, {130, 1, 15000}, {128, 5, 17850}, {130, 5, 20000}, {129, 1, 24000}, {135, 1, 24500}, {130, 1, 27500}, {136, 1, 27500}, {10, 0, 29000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents18[23] = {{129, 1, 9170}, {135, 1, 10680}, {130, 1, 13050}, {136, 1, 13050}, {128, 5, 13050}, {135, 5, 13590}, {130, 5, 18200}, {136, 5, 18200}, {128, 6, 18200}, {128, 7, 18200}, {128, 8, 18200}, {128, 9, 18200}, {128, 10, 18200}, {130, 6, 21670}, {130, 7, 21670}, {130, 8, 21670}, {130, 9, 21670}, {130, 10, 21670}, {129, 1, 21670}, {135, 1, 21670}, {130, 1, 32000}, {136, 1, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents19[49] = {{128, 1, 5940}, {0, 6, 10780}, {2, 6, 12620}, {130, 1, 12620}, {128, 6, 12620}, {128, 7, 12620}, {128, 8, 12620}, {128, 9, 12620}, {128, 10, 12620}, {130, 6, 14730}, {130, 7, 14730}, {130, 8, 14730}, {130, 9, 14730}, {130, 10, 14730}, {3, 0, 14730}, {4, 0, 19650}, {128, 3, 19650}, {128, 4, 19650}, {128, 2, 19650}, {135, 3, 20850}, {135, 4, 20850}, {135, 2, 20850}, {136, 2, 22800}, {136, 3, 22800}, {136, 4, 22800}, {130, 2, 22800}, {130, 3, 22800}, {130, 4, 22800}, {0, 7, 22800}, {0, 10, 22800}, {0, 4, 22800}, {2, 7, 24780}, {2, 10, 24780}, {2, 4, 24780}, {129, 0, 24780}, {130, 0, 29370}, {128, 6, 29370}, {128, 7, 29370}, {128, 8, 29370}, {128, 9, 29370}, {128, 10, 29370}, {135, 0, 30620}, {130, 6, 42000}, {130, 7, 42000}, {130, 8, 42000}, {130, 9, 42000}, {130, 10, 42000}, {136, 0, 42000}, {10, 0, 42000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents20[14] = {{129, 2, 4190}, {135, 2, 7730}, {128, 3, 8990}, {135, 3, 10170}, {130, 3, 15320}, {136, 3, 15320}, {128, 1, 15320}, {135, 1, 15320}, {130, 1, 19000}, {136, 1, 19000}, {135, 2, 22010}, {130, 2, 32000}, {136, 2, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents21[29] = {{128, 4, 6500}, {128, 5, 6700}, {128, 1, 6900}, {128, 2, 8300}, {128, 3, 8500}, {130, 4, 9500}, {130, 5, 9500}, {130, 1, 9500}, {130, 2, 9500}, {130, 3, 9500}, {129, 3, 14200}, {135, 3, 15900}, {130, 3, 24000}, {136, 3, 24000}, {128, 2, 24500}, {135, 2, 26400}, {0, 4, 28850}, {0, 8, 29850}, {2, 4, 30700}, {2, 8, 30700}, {130, 2, 30700}, {136, 2, 30700}, {0, 5, 34000}, {2, 5, 36000}, {128, 2, 37200}, {135, 2, 37200}, {130, 2, 39000}, {136, 2, 39000}, {10, 0, 40000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents22[35] = {{129, 0, 9940}, {130, 0, 12940}, {129, 0, 15140}, {130, 0, 18940}, {128, 6, 19940}, {128, 7, 19940}, {128, 8, 19940}, {128, 9, 19940}, {128, 10, 19940}, {130, 6, 22930}, {130, 7, 22930}, {130, 8, 22930}, {130, 9, 22930}, {130, 10, 22930}, {0, 3, 22940}, {0, 0, 22940}, {2, 3, 25940}, {2, 0, 25940}, {128, 7, 26040}, {128, 8, 26040}, {128, 9, 26040}, {135, 7, 26040}, {135, 8, 26040}, {135, 9, 26040}, {130, 7, 27940}, {130, 8, 27940}, {130, 9, 27940}, {136, 7, 27940}, {136, 8, 27940}, {136, 9, 27940}, {129, 0, 28940}, {135, 0, 29540}, {130, 0, 31940}, {136, 0, 31940}, {10, 0, 33000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents23[39] = {{129, 2, 6690}, {135, 2, 7990}, {130, 2, 12990}, {136, 2, 12990}, {128, 3, 13890}, {135, 3, 14890}, {130, 3, 16190}, {136, 3, 16190}, {0, 8, 16690}, {2, 8, 17690}, {128, 2, 18190}, {130, 2, 19790}, {128, 0, 21590}, {130, 0, 27590}, {128, 6, 27740}, {128, 7, 27740}, {128, 8, 27740}, {128, 9, 27740}, {128, 10, 27740}, {135, 6, 29040}, {135, 7, 29040}, {135, 8, 29040}, {135, 9, 29040}, {135, 10, 29040}, {136, 6, 31930}, {136, 7, 31930}, {136, 8, 31930}, {136, 9, 31930}, {136, 10, 31930}, {130, 6, 31930}, {130, 7, 31930}, {130, 8, 31930}, {130, 9, 31930}, {130, 10, 31930}, {128, 5, 34190}, {135, 5, 34890}, {130, 5, 36190}, {136, 5, 36190}, {10, 0, 37000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents24[15] = {{128, 2, 6690}, {135, 2, 9000}, {130, 2, 11720}, {136, 2, 11720}, {128, 9, 11720}, {135, 9, 12990}, {0, 4, 14770}, {2, 4, 16490}, {130, 9, 16490}, {136, 9, 16490}, {129, 1, 16490}, {135, 1, 16780}, {130, 1, 32000}, {136, 1, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents25[21] = {{129, 3, 3110}, {135, 3, 4090}, {130, 3, 6170}, {136, 3, 6170}, {128, 5, 6170}, {135, 5, 6870}, {130, 5, 9010}, {136, 5, 9010}, {128, 4, 9010}, {135, 4, 9750}, {130, 4, 13720}, {136, 4, 13720}, {129, 3, 13720}, {135, 3, 13720}, {130, 3, 16670}, {136, 3, 16670}, {128, 1, 16670}, {135, 1, 17530}, {130, 1, 32000}, {136, 1, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents26[25] = {{128, 8, 5990}, {128, 7, 6360}, {135, 8, 7350}, {135, 7, 7350}, {0, 2, 7350}, {2, 2, 9000}, {130, 8, 9000}, {136, 8, 9000}, {130, 7, 9000}, {136, 7, 9000}, {128, 2, 9000}, {135, 2, 9850}, {0, 5, 12180}, {2, 5, 13570}, {130, 2, 13570}, {136, 2, 13570}, {129, 1, 13570}, {135, 1, 15310}, {128, 2, 15310}, {135, 2, 17140}, {130, 2, 32000}, {136, 2, 32000}, {130, 1, 32000}, {136, 1, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents27[29] = {{128, 3, 4690}, {128, 4, 4690}, {128, 5, 4690}, {130, 3, 6290}, {130, 4, 6290}, {130, 5, 6290}, {129, 3, 6990}, {135, 3, 8890}, {0, 8, 10890}, {130, 3, 15690}, {136, 3, 15690}, {2, 8, 15690}, {128, 5, 16690}, {128, 4, 17190}, {135, 5, 19190}, {135, 4, 19190}, {130, 5, 20290}, {130, 4, 20290}, {136, 5, 20290}, {136, 4, 20290}, {128, 1, 21690}, {135, 1, 22790}, {130, 1, 24690}, {136, 1, 24690}, {129, 3, 25690}, {135, 3, 26190}, {130, 3, 29190}, {136, 3, 29190}, {10, 0, 30000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents28[17] = {{129, 2, 7710}, {130, 2, 8710}, {128, 3, 9190}, {128, 4, 9190}, {128, 5, 9190}, {130, 3, 12190}, {130, 4, 12190}, {130, 5, 12190}, {128, 1, 13090}, {135, 1, 13890}, {130, 1, 15390}, {136, 1, 15390}, {129, 2, 16610}, {135, 2, 19310}, {130, 2, 21410}, {136, 2, 21410}, {10, 0, 22000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents29[23] = {{129, 5, 7410}, {135, 5, 8710}, {130, 5, 14390}, {136, 5, 14390}, {128, 1, 15210}, {128, 2, 15710}, {135, 1, 18410}, {135, 2, 18410}, {130, 1, 20210}, {130, 2, 20210}, {136, 1, 20210}, {136, 2, 20210}, {128, 4, 20410}, {135, 4, 22310}, {0, 10, 23710}, {130, 4, 25390}, {136, 4, 25390}, {2, 10, 25390}, {129, 5, 26710}, {135, 5, 27210}, {130, 5, 29500}, {136, 5, 29500}, {10, 0, 30000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents30[15] = {{128, 2, 5210}, {135, 2, 6300}, {0, 4, 7930}, {2, 4, 9590}, {130, 2, 9590}, {136, 2, 9590}, {128, 9, 9590}, {135, 9, 10400}, {130, 9, 14120}, {136, 9, 14120}, {129, 1, 14120}, {135, 1, 15010}, {130, 1, 32000}, {136, 1, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents31[27] = {{129, 3, 1790}, {129, 4, 1790}, {135, 3, 3200}, {135, 4, 3200}, {130, 3, 8410}, {136, 3, 8410}, {130, 4, 8410}, {136, 4, 8410}, {128, 1, 8410}, {135, 1, 9530}, {130, 1, 10860}, {136, 1, 10860}, {128, 5, 10860}, {135, 5, 11690}, {130, 5, 17030}, {136, 5, 17030}, {128, 0, 17030}, {129, 3, 17940}, {129, 4, 17940}, {135, 3, 19380}, {135, 4, 19380}, {130, 4, 32000}, {136, 4, 32000}, {130, 3, 32000}, {136, 3, 32000}, {130, 0, 32000}, {10, 0, 32000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents32[31] = {{128, 2, 7920}, {135, 2, 12050}, {130, 2, 14270}, {136, 2, 14270}, {128, 10, 14270}, {135, 10, 15250}, {130, 10, 18330}, {136, 10, 18330}, {128, 4, 18330}, {135, 4, 20630}, {0, 10, 21070}, {2, 10, 23190}, {136, 4, 23190}, {130, 4, 23190}, {128, 10, 23190}, {128, 5, 23650}, {128, 2, 24000}, {135, 10, 24910}, {135, 5, 24910}, {135, 2, 24910}, {129, 1, 26390}, {135, 1, 26390}, {130, 1, 34000}, {136, 1, 34000}, {130, 10, 34000}, {130, 5, 34000}, {130, 2, 34000}, {136, 10, 34000}, {136, 5, 34000}, {136, 2, 34000}, {10, 0, 34000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents33[23] = {{129, 4, 6510}, {135, 4, 9510}, {130, 4, 11210}, {136, 4, 11210}, {128, 3, 12210}, {135, 3, 14010}, {130, 3, 17210}, {136, 3, 17210}, {128, 1, 18610}, {128, 2, 18610}, {135, 1, 20710}, {135, 2, 20710}, {130, 1, 22210}, {130, 2, 22210}, {136, 1, 22210}, {136, 2, 22210}, {129, 4, 23510}, {135, 4, 23510}, {130, 4, 25810}, {136, 4, 25810}, {128, 0, 26510}, {130, 0, 28510}, {10, 0, 30000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents34[13] = {{128, 2, 3310}, {135, 2, 5210}, {130, 2, 7210}, {136, 2, 7210}, {128, 7, 10610}, {135, 7, 11610}, {130, 7, 15210}, {136, 7, 15210}, {129, 1, 15710}, {135, 1, 20510}, {130, 1, 21210}, {136, 1, 21210}, {10, 0, 23000}};
PracticeVoiceEvent_t _Practice_aVoiceEvents35[15] = {{128, 0, 3210}, {130, 0, 5510}, {129, 5, 6010}, {135, 5, 8110}, {130, 5, 10010}, {136, 5, 10010}, {128, 4, 10910}, {135, 4, 12210}, {130, 4, 14810}, {136, 4, 14810}, {129, 5, 15810}, {135, 5, 16910}, {130, 5, 22210}, {136, 5, 22210}, {10, 0, 26000}};
PracticeVoiceEvent_t *_Practice_apVoiceEvents[36] = {_Practice_aVoiceEvents00, _Practice_aVoiceEvents01, _Practice_aVoiceEvents02, _Practice_aVoiceEvents03, _Practice_aVoiceEvents04, _Practice_aVoiceEvents05, _Practice_aVoiceEvents06, _Practice_aVoiceEvents07, _Practice_aVoiceEvents08, _Practice_aVoiceEvents09, _Practice_aVoiceEvents10, _Practice_aVoiceEvents11, _Practice_aVoiceEvents12, _Practice_aVoiceEvents13, _Practice_aVoiceEvents14, _Practice_aVoiceEvents15, _Practice_aVoiceEvents16, _Practice_aVoiceEvents17, _Practice_aVoiceEvents18, _Practice_aVoiceEvents19, _Practice_aVoiceEvents20, _Practice_aVoiceEvents21, _Practice_aVoiceEvents22, _Practice_aVoiceEvents23, _Practice_aVoiceEvents24, _Practice_aVoiceEvents25, _Practice_aVoiceEvents26, _Practice_aVoiceEvents27, _Practice_aVoiceEvents28, _Practice_aVoiceEvents29, _Practice_aVoiceEvents30, _Practice_aVoiceEvents31, _Practice_aVoiceEvents32, _Practice_aVoiceEvents33, _Practice_aVoiceEvents34, _Practice_aVoiceEvents35};
unsigned short _PreGameIntro_auSceneStadiums[14] = {0xFFFF, 0x32, 0, 0xFFFF, 0xFFFF, 0xFFD8, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0, 0};
PreGameIntroScene_t _PreGameIntro_aScenes[6] = {0, 31, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.1f, 1, 0, 0, 0, 1, 31, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.1f, 1, 0, 0, 0, 0, 31, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.1f, 1, 0, 0, 0, 1, 31, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.1f, 1, 0, 0, 0, 0, 31, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.1f, 1, 0, 0, 0, 9999, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0, 0, 0, 0};
int _PlyrSwing9_aiJointLimits[10][3][2] = {-1864135, 1864135, 0, 0, -1864135, 1864135, -1864135, 1864135, 0, 0, -1864135, 1864135, -932067, 2656392, 0, 0, -1864135, 1864135, -932067, 2656392, 0, 0, -1864135, 1864135, -932067, 2656392, 0, 0, -1864135, 1864135, -233016, 2796202, 0, 0, -1398101, 1398101, -233016, 2796202, 0, 0, -1398101, 1398101, -233016, 2796202, 0, 0, -1398101, 1398101, -233016, 2796202, 0, 0, -1398101, 1398101, -2097152, 2097152, 0, 0, -2097152, 2097152};
int _PlyrSwing5_aiJointLimits[6][3][2] = {-2283565, -2283565, 0, 0, -1864135, -1864135, -289873, -289873, -139344, -139344, 4684105, 4684105, -289873, -289873, 139344, 139344, -4684105, -4684105, -1127801, 1598495, -71303, -71303, -31224, -31224, 1514609, 1514609, 3262, 3262, 22369, 22369, -2097152, 2097152, 0, 0, -2097152, 2097152};
int _SortList_aiCounts[3] = {0, 0, 0};
CamPath_t _CamPaths_sPath0 = {{0.0f, 0.0f, 0.5f, 70.0f, 0.0f, 20.0f, 70.0f, 0.0f, 20.0f, 110.0f, 60.0f, 0.0f, 0.0f, 1.4f, 85.0f, 0.0f, 270.0f, 70.0f, 0.0f, 270.0f, 20.0f, 40.0f, 0.0f, 0.0f, 60.0f, 60.0f, 0.0f, 280.0f, 280.0f}, {CamInterpUpdateLinear, CamInterpUpdateLinear, CamInterpUpdateSnap}, {0, 0, 0, 0, 0}};
CamPath_t _CamPaths_sPath28 = {{0.0f, 0.0f, 0.5f, 70.0f, 0.0f, 20.0f, 70.0f, 0.0f, 20.0f, 90.0f, 60.0f, 0.0f, 0.0f, 1.4f, 85.0f, 0.0f, 270.0f, 70.0f, 0.0f, 270.0f, 20.0f, 40.0f, 0.0f, 0.0f, 60.0f, 60.0f, 0.0f, 280.0f, 280.0f}, {CamInterpUpdateLinear, CamInterpUpdateLinear, CamInterpUpdateSnap}, {0, 0, 0, 0, 0}};
CamPath_t _CamPaths_sPath31 = {{0.0f, 50.0f, 0.5f, 70.0f, 0.0f, 180.0f, 85.0f, 0.0f, 180.0f, 130.0f, 120.0f, 10.0f, 0.0f, 1.4f, 85.0f, 0.0f, 270.0f, 70.0f, 0.0f, 270.0f, 30.0f, 0.0f, 0.0f, 0.0f, 60.0f, 60.0f, 0.0f, 280.0f, 280.0f}, {CamInterpUpdateLinear, CamInterpUpdateLinear, CamInterpUpdateSnap}, {0, 0, 0, 0, 0}};
CamPath_t _CamPaths_sPath27 = {{0.0f, 0.0f, 0.5f, 70.0f, 0.0f, 50.0f, 75.0f, 0.0f, 50.0f, 110.0f, 60.0f, 0.0f, 0.0f, 1.4f, 60.0f, 0.0f, 290.0f, 60.0f, 0.0f, 230.0f, 60.0f, 60.0f, 0.0f, 0.0f, 60.0f, 60.0f, 0.0f, 280.0f, 280.0f}, {CamInterpUpdateLinear, CamInterpUpdateLinear, CamInterpUpdateSnap}, {0, 0, 0, 0, 0}};
CamPath_t _CamPaths_sPath35 = {{0.0f, -60.0f, 0.5f, 85.0f, 0.0f, 20.0f, 87.0f, 0.0f, 5.0f, 130.0f, 125.0f, -25.0f, -60.0f, 3.0f, 90.0f, 0.0f, 270.0f, 90.0f, 0.0f, 270.0f, 8.0f, 8.0f, 0.0f, 0.0f, 50.0f, 60.0f, 0.0f, 280.0f, 280.0f}, {CamInterpUpdateLinear, CamInterpUpdateLinear, CamInterpUpdateSine}, {0, 0, 0, 0, 0}};
CamPath_t _CamPaths_sPath33 = {{0.0f, -50.0f, 0.5f, 86.0f, 0.0f, 10.0f, 88.0f, 0.0f, -10.0f, 110.0f, 110.0f, 0.0f, 0.0f, 14.0f, 85.0f, 0.0f, 270.0f, 85.0f, 0.0f, 270.0f, 0.0f, 0.0f, 0.0f, 0.0f, 60.0f, 60.0f, 0.0f, 280.0f, 280.0f}, {CamInterpUpdateLinear, CamInterpUpdateLinear, CamInterpUpdateSine}, {0, 0, 0, 0, 0}};
CamPath_t *_CamPaths_apPaths[42] = {
    &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0,
    &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0,
    &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0,
    &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0,
    &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath27, &_CamPaths_sPath28, &_CamPaths_sPath0,
    &_CamPaths_sPath0, &_CamPaths_sPath31, &_CamPaths_sPath0, &_CamPaths_sPath33, &_CamPaths_sPath33, &_CamPaths_sPath35,
    &_CamPaths_sPath33, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath0, &_CamPaths_sPath33
};
float _Surface_afTurnScale[14] = {1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 0.95f, 0.9f, 0.9f, 0.95f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
float _Surface_afSpeedScale[14] = {1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 0.95f, 0.9f, 0.9f, 0.95f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
float _Surface_afAccelScale[14] = {1.0f, 1.0f, 1.0f, 1.0f, 0.95f, 0.85f, 0.95f, 0.95f, 0.95f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
float _PlyrSurface_afMomentum[14] = {0.0f, 0.0f, 0.0f, 0.0f, 0.8f, 0.0f, 0.5f, 0.8f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
float _PlyrSurface_afSpinSlip[14][2] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.04f, 0.09f, 0.01f, 0.04f, 0.06f, 0.07f, 0.1f, 0.15f, 0.15f, 0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.02f, 0.05f, 0.0f, 0.0f};
float _PlyrSurface_afJukeSlip[14][2] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.01f, 0.01f, 0.05f, 0.08f, 0.02f, 0.03f, 0.08f, 0.09f, 0.2f, 0.3f, 0.65f, 0.85f, 0.0f, 0.0f, 0.02f, 0.03f, 0.01f, 0.01f, 0.03f, 0.06f, 0.0f, 0.0f};
float _PlyrSurface_afMoveSlip[14][2] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.03f, 0.07f, 0.02f, 0.03f, 0.08f, 0.11f, 0.2f, 0.3f, 0.65f, 0.85f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.04f, 0.07f, 0.0f, 0.0f};
float _PlyrSurface_afCutSlip[14][2] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.01f, 0.03f, 0.0f, 0.0f, 0.04f, 0.06f, 0.2f, 0.3f, 0.55f, 0.85f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
float _PlyrSurface_afCatchSlip[14][2] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.04f, 0.08f, 0.0f, 0.0f, 0.05f, 0.08f, 0.2f, 0.3f, 0.45f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
float _PlyrSurface_afDefaultSlip[14][2] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
float _Surface_afCoverage[14] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
int _PlyrModel_aiTwistWeights[4] = {12582915, 6291457, 3145728, 19573420};
int _PlyrTurn_aiRateMax[3] = {393216, 1310720, 2228224};
int _PlyrTurn_aiRateAccel[3] = {262144, 262144, 262144};
float _Player_afActionScale[13] = {2.5f, 2.5f, 1.2f, 2.5f, 1.2f, 1.2f, 1.5f, 1.2f, 1.2f, 1.5f, 1.2f, 1.5f, 1.2f};
float _PlyrLineUp_afSidelineY[11] = {-10.0f, 7.0f, 6.0f, -4.0f, -2.0f, 0.0f, 2.0f, 4.0f, 11.0f, 8.0f, 10.0f};
float _PlyrMove_afSpeedSteps[7] = {0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 1.0f, 0.0f};
int _PlyrContact_aiPendingMsgs[4] = {22, 40, 92, 85};
FieldPoint_t _DefCover_aShortZoneSpans[10] = {-1000.0f, 1000.0f, -1000.0f, 0.0f, 0.0f, 1000.0f, -1000.0f, -3.0f, -4.0f, 4.0f, 3.0f, 1000.0f, -1000.0f, -7.0f, -7.0f, 0.0f, 0.0f, 7.0f, 7.0f, 1000.0f};
FieldPoint_t _DefCover_aDeepZoneSpans[10] = {-1.0f, 1.0f, -1.0f, 0.1f, -0.1f, 1.0f, -1.0f, -0.23f, -0.43f, 0.43f, 0.23f, 1.0f, -1.0f, -0.4f, -0.6f, 0.1f, -0.1f, 0.6f, 0.4f, 1.0f};
Record_802DA7C8 _DefCover_sUnusedRecord0 = {{0.0f, 0.1f, 0.0f, 0.0f, 0.0f}, {1, 0, 0, 0}, {66, 0, 0, 0, 0, 0}};
Record_802DA7C8 _DefCover_sUnusedRecord1 = {{0.0f, 0.1f, 0.0f, 0.0f, 0.0f}, {1, 0, 0, 0}, {66, 0, 0, 0, 0, 0}};
Record_802DA7C8 _DefCover_sUnusedRecord2 = {{0.0f, 0.1f, 0.0f, 0.0f, 0.0f}, {1, 0, 0, 0}, {66, 0, 0, 0, 0, 0}};
Record_802DA7C8 *_DefCover_apUnusedRecords[3] = {&_DefCover_sUnusedRecord0, &_DefCover_sUnusedRecord1, &_DefCover_sUnusedRecord2};
