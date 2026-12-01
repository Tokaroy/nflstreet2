/* Front-end player models: the 3D players shown on the menu screens
   (create-a-player, gear, shops, player pick-up). Places, turns, scales and
   animates up to 14 models, moves them smoothly between positions, lets the player
   spin them and, in pair mode, keeps a second model ready so that an appearance
   change swaps in without a pop. */

#include "engine/viewport.h"
#include "game/Object_8003DEC4.h"
#include "game/FEPlyrModel.h"
#include "game/Object_8008044C.h"
#include "game/FEPlyrLoad.h"
#include "game/GameOptions.h"
#include "game/UISProcessHint.h"
#include "game/AnimStCalls.h"
#include <string.h>

/* Object returned by ObjNew. */
struct FEPlyrScene_t {
    char mUnknown0[4];
    char mUnknown4[16];
    int mUnknown20;
    char mUnknown24[84];
    char mUnknown108[4];
};

/* Third argument of ObjNew. */
struct FEPlyrSceneDesc_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknown12;
};

/* Element of _FEPlyr_aPlacement, _FEPlyr_aMoveFrom and _FEPlyr_aMoveTo. */
struct FEPlyrPlacement_t {
    float mUnknown0;
    float mUnknown4;
    float mUnknown8;
    int mUnknown12;
    float mUnknown16;
    float mUnknown20;
    unsigned int mUnknown24;
    unsigned char mUnknown28;
    unsigned char mUnknown29;
};

extern "C" {
extern float gFrameTimeScale;
extern void *gUISMainInfo;

void PlyrInitAnimChannels(FEPlyrModel_t *pRecord);
int PlyrObjsCreate(unsigned short count, int a, int b);
int PlyrObjsDestroy(int a);
void PlyrObjsSetDrawFlag(int a);
void BallModelRegisterType(int a);
void BallModelUnregisterType(void);
int BallModelDraw(FEPlyrScene_t *pObject, int a);
void PlyrPoseSetFromModel(FEPlyrModel_t *pRecord);
void PlyrPoseGetAttachTransform(Object_8003DEC4 *pObject, void *a, void *b);
void PlyrPoseBlendEntries(Object_8003DEC4 *pObject, int a);
void PlyrPoseBlendRootAngles(Object_8003DEC4 *pObject, void *a, unsigned short b, void *c);
void PlyrPoseBlendRawEntries(Object_8003DEC4 *pObject, int a, unsigned int b);
void PlyrPoseSetBlend(Object_8003DEC4 *pObject, int a);
void PlyrPoseUpdate(Object_8003DEC4 *pObject);
void PlayerLookSetGear(int index, int a, int b);
void FEPlyrQueuePoseTransition(FEPlyrModel_t *pRecord, unsigned int a);
void FEPlyrResetPoseTransitions(void);
void PlayerAnimSysInit(int a);
void PlayerAnimSysShutdown(int a);
void PlayerAnimLoadFrontEndFiles(void);
void PlayerAnimUnloadFrontEndFiles(void);
void PlyrRefSet(int *pRef, int a, int b, int c);
void PlyrTrackUpdateAll(FEPlyrModel_t *pRecord);
int PlyrHandUpdateBlend(void *pObject, unsigned int a);
int PlyrHandGetBlend(void *pObject, unsigned int a);
void MotionClear(Object_800B267C *pObject);
void MotionIntegrate(Object_800B267C *pObject);
void MotionApplyInput(Object_800B267C *pObject, unsigned char *a);
int FieldGetStaticsArchive(void);
void fn_800D7A0C(FEPlyrModel_t *pRecord, int a);
void PlyrStateQueueInit(int a);
void PlyrStateQueueShutdown(void);
struct State_80039F5C;
void PlyrStateQueueUpdate(int a, State_80039F5C *pQueue, FEPlyrModel_t *pRecord, int c);
void PlaTexCacheUpdate(void);
void PlyrMoveCmdClear(void *pObject);
void UISGameSetDrawMode(int a);
void UISViewObjSetDrawFunc(void (*pCallback)(int, float, float, float, float));
void AnimChanProcess(AnimHeader_t *pObject, void *a, float b, FEPlyrModel_t *pRecord);
int AnimMotCreateWeightList(AnimHeader_t *pObject, void *a, void *b);
int AnimMotBlendRootAngle(AnimHeader_t *pObject, void *a, int b, void *c, int d, int e);
int AnimMotBlendRootOffset(AnimHeader_t *pObject, void *a, int b, void *c, int d, int e);
void AnimStProcess(void *a, AnimHeader_t *pObject, void *b, FEPlyrModel_t *pRecord, float c);
void GlibSetZBufferEnable(int a);
float MathTan(int a);
int MathRLerp(int a, int b, float c);
void MatSetStack(int);
void MatPush(void);
void MatPushUnit(void);
void MatPop(void);
void MatRotX(int a);
void MatRotZ(int a);
void MatTranslate(void *a);
void MatStore(void *a);
void MatSetSlot(int which, float (*pMatrix)[4]);
void MatGetSlot(int which, float (*pMatrix)[4]);
void MatLoadSlot(int a);
void MatStoreSlot(int a);
void MatCatSlot(int a);
FEPlyrScene_t *ObjNew(int a, int b, FEPlyrSceneDesc_t *pDesc);
void Vec3RotateZYX(float *pOut, float *pIn, int a, int b, int c);
void ModelLodBalance(int a);
}

static Object_8008044C _FEPlyr_PlayerCursor;
/* Matrix built by VptPerspective and passed to MatSetSlot. */
static float _FEPlyr_Projection[4][4];
static FEPlyrModel_t _FEPlyr_aModels[14];
/* Current values; FEPlyrUpdateMoves interpolates them from _FEPlyr_aMoveFrom towards
   _FEPlyr_aMoveTo by the factor in _FEPlyr_afMoveTime. */
static FEPlyrPlacement_t _FEPlyr_aPlacement[14];
static FEPlyrPlacement_t _FEPlyr_aMoveFrom[14];
static FEPlyrPlacement_t _FEPlyr_aMoveTo[14];
static float _FEPlyr_afMoveTime[14];

static unsigned char _FEPlyr_aPriority[14] = { 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100 };

/* Number of records set up by FEPlyrInit. */
static int _FEPlyr_iCount = 0;
static unsigned char _FEPlyr_bActive = 0;
/* Set by FEPlyrSetPairMode together with the indices _FEPlyr_iFrontIndex and _FEPlyr_iBackIndex. */
static unsigned char _FEPlyr_bPairMode = 0;
static unsigned char _FEPlyr_bSwapPending = 0;
static FEPlyrScene_t *_FEPlyr_pScene = 0;
static int _FEPlyr_iSpinSpeed = 4;

static int _FEPlyr_iFrontIndex;
static int _FEPlyr_iBackIndex;

extern "C" {
void FEPlyrPlayAnim(int index, int a, int b);
static void _FEPlyrStopMove(int index);

static void _FEPlyrSetupModel(int index, Object_8003DEC4 *pObject)
{
    FEPlyrPlacement_t *pState = &_FEPlyr_aPlacement[index];
    FEPlyrModel_t *pRecord;

    memset(pState, 0, sizeof(FEPlyrPlacement_t));
    pState->mUnknown16 = 1.0f;
    pState->mUnknown24 = 72;
    pRecord = &_FEPlyr_aModels[index];
    memset(pRecord, 0, sizeof(FEPlyrModel_t));
    pRecord->mUnknown4 = pObject;
    PlyrInitAnimChannels(pRecord);
    MotionClear(&pRecord->mUnknown424);
    PlyrMoveCmdClear(pRecord->mUnknown512);
    PlyrMoveCmdClear(pRecord->mUnknown528);
    PlyrRefSet((int *)pRecord, 3, 0, (unsigned char)index);
    pRecord->mUnknown8 = 0;
    pRecord->mUnknown12 = 0;
    pRecord->mUnknown9 = 0;
    pRecord->mUnknown784 = pRecord->mUnknown3048;
    pRecord->mUnknown792 = pRecord->mUnknown2496;
    pRecord->mUnknown796 = &pRecord->mUnknown1244;
    pRecord->mUnknown800 = pRecord->mUnknown1256;
    pRecord->mUnknown804 = pRecord->mUnknown3604;
    pRecord->mUnknown808 = &pRecord->mUnknown3096;
    pRecord->mUnknown812 = pRecord->mUnknown3108;
    pRecord->mUnknown508 = 170.0f;
    FEPlyrPlayAnim(index, 82, 0);
}

static void _FEPlyrUpdatePartAnims(FEPlyrModel_t *pRecord, Object_8003DEC4 *pObject, float step)
{
    unsigned int i;

    if (pRecord == 0 || pObject == 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (pObject->mUnknown20 & 0x20) {
            AnimStProcess(pRecord->mUnknown4528[i], &pRecord->mUnknown4008[i], pRecord->mUnknown4032[i], pRecord, step);
            AnimChanProcess(&pRecord->mUnknown4008[i], pRecord->mUnknown4032[i], step, pRecord);
            PlyrPoseBlendRawEntries(pObject, AnimMotCreateWeightList(&pRecord->mUnknown4008[i], pRecord->mUnknown4032[i], pRecord->mUnknown4528[i]), i);
        } else if (PlyrHandUpdateBlend(pObject->mUnknown116, i)) {
            PlyrPoseBlendRawEntries(pObject, PlyrHandGetBlend(pObject->mUnknown116, i), i);
        }
    }
}

static void _FEPlyrUpdateAnims(FEPlyrModel_t *pRecord, float step)
{
    Object_8003DEC4 *pObject = pRecord->mUnknown4;
    int result;

    PlyrStateQueueUpdate(0, (State_80039F5C *)pRecord->mUnknown3048, pRecord, 0);
    if (pObject->mUnknown20 & 0x10) {
        AnimStProcess(pRecord->mUnknown3604, &pRecord->mUnknown3096, pRecord->mUnknown3108, pRecord, step);
        AnimChanProcess(&pRecord->mUnknown3096, pRecord->mUnknown3108, step, pRecord);
        result = AnimMotCreateWeightList(&pRecord->mUnknown3096, pRecord->mUnknown3108, pRecord->mUnknown3604);
        PlyrPoseSetBlend(pObject, result);
    }
    _FEPlyrUpdatePartAnims(pRecord, pObject, step);
    AnimStProcess(pRecord->mUnknown2496, &pRecord->mUnknown1244, pRecord->mUnknown1256, pRecord, step);
    AnimChanProcess(&pRecord->mUnknown1244, pRecord->mUnknown1256, step, pRecord);
    result = AnimMotCreateWeightList(&pRecord->mUnknown1244, pRecord->mUnknown1256, pRecord->mUnknown2496);
    PlyrPoseBlendEntries(pObject, result);
    pRecord->mUnknown544 = AnimMotBlendRootAngle(&pRecord->mUnknown1244, pRecord->mUnknown1256, result, pRecord->mUnknown548, 0xFFFF, 1);
    pRecord->mUnknown545 = AnimMotBlendRootOffset(&pRecord->mUnknown1244, pRecord->mUnknown1256, result, pRecord->mUnknown552,
                                       AnimStGetCurrentState(pRecord->mUnknown792), (pRecord->mUnknown12 & 0x200) == 0);
    PlyrPoseBlendRootAngles(pObject, pRecord->mUnknown1256, pRecord->mUnknown1244.mUnknown4, pRecord->mUnknown2496);
}

static void _FEPlyrScreenToWorld(float x, float y, float z, float *pOut)
{
    float limit = -(240.0f / MathTan(0x100000));
    float offset = 240.0f / MathTan(0x100000);
    float scale;

    pOut[2] = 1.0f - offset + 1.0f + 10.0f - z;
    scale = (limit - pOut[2]) / limit;
    pOut[0] = (x - 427.0f) * scale + 427.0f;
    pOut[1] = (y - 240.0f) * scale + 240.0f;
    Vec3RotateZYX(pOut, pOut, 0x400000, 0, -0x400000);
}

static void _FEPlyrBuildTransform(Object_8003DEC4 *pObject);

static void _FEPlyrUpdateModel(int index, unsigned int step)
{
    FEPlyrPlacement_t *pState = &_FEPlyr_aPlacement[index];
    FEPlyrModel_t *pRecord = &_FEPlyr_aModels[index];
    Object_8003DEC4 *pObject = pRecord->mUnknown4;

    pObject->mUnknown24 = pState->mUnknown16 * (float)pState->mUnknown24 * (1.0f / 72.0f);
    pObject->mUnknown24 = (pObject->mUnknown24 - pState->mUnknown16) * pState->mUnknown20 + pState->mUnknown16;
    pObject->mUnknown20 |= 9;
    _FEPlyrUpdateAnims(pRecord, step);
    if (pRecord->mUnknown545 == 0) {
        pRecord->mUnknown424.mUnknown36 = pRecord->mUnknown424.mUnknown28;
        MotionIntegrate(&pRecord->mUnknown424);
    } else {
        MotionApplyInput(&pRecord->mUnknown424, &pRecord->mUnknown544);
    }
    if (pState->mUnknown29) {
        pRecord->mUnknown424.mUnknown24 = pState->mUnknown12;
    }
    if (pState->mUnknown28) {
        pRecord->mUnknown424.mUnknown0 = pRecord->mUnknown424.mUnknown12;
        pRecord->mUnknown424.mUnknown4 = pRecord->mUnknown424.mUnknown16;
        pRecord->mUnknown424.mUnknown8 = pRecord->mUnknown424.mUnknown20;
    }
    PlyrPoseSetFromModel(pRecord);
    PlyrTrackUpdateAll(pRecord);
    PlyrPoseUpdate(pObject);
    _FEPlyrBuildTransform(pObject);
    if (_FEPlyr_bPairMode ? index == _FEPlyr_iFrontIndex : index == 0) {
        FEPlyrScene_t *pView = _FEPlyr_pScene;

        pObject->mUnknown32 = pRecord->mUnknown776;
        PlyrPoseGetAttachTransform(pObject, pView->mUnknown4, pView->mUnknown108);
    }
}

static void _FEPlyrBuildTransform(Object_8003DEC4 *pObject)
{
    MatPushUnit();
    MatRotX(0x400000);
    MatRotZ(-0x400000);
    MatTranslate(pObject->mUnknown4);
    MatRotZ(pObject->mUnknown36 + 0x400000);
    MatRotX(0x400000);
    MatStore(pObject->mUnknown908);
    MatPop();
}

static void _FEPlyrDrawModel(int index, float a, float b, float c, float d)
{
    FEPlyrModel_t *pRecord = &_FEPlyr_aModels[index];
    Object_8003DEC4 *pObject = pRecord->mUnknown4;
    float projection[4][4];
    float view[4][4];

    UISGameSetDrawMode(3);
    GlibSetZBufferEnable(1);
    MatSetStack(VptGetMatrixStack());
    MatGetSlot(2, projection);
    MatGetSlot(6, view);
    MatPush();
    MatSetSlot(2, _FEPlyr_Projection);
    MatLoadSlot(1);
    MatCatSlot(2);
    MatStoreSlot(6);
    MatPop();
    ModelLodBalance(0);
    PlayerObjDraw(pObject, 1);
    if (_FEPlyr_bPairMode ? index == _FEPlyr_iFrontIndex : index == 0) {
        if (FEPlyrLoadIsShown(pObject)) {
            BallModelDraw(_FEPlyr_pScene, 1);
        }
    }
    MatSetSlot(2, projection);
    MatSetSlot(6, view);
    GlibSetZBufferEnable(0);
}

static void _FEPlyrRender(int index, float a, float b, float c, float d)
{
    unsigned int step = (unsigned int)gFrameTimeScale;
    int i = index;

    if (_FEPlyr_bPairMode) {
        i = _FEPlyr_iBackIndex;
        if (i >= 0 && i < _FEPlyr_iCount) {
            _FEPlyrUpdateModel(i, step);
        }
        i = _FEPlyr_iFrontIndex;
    }
    if (i >= 0 && i < _FEPlyr_iCount) {
        _FEPlyrUpdateModel(i, step);
        _FEPlyrDrawModel(i, a, b, c, d);
    }
}

static void _FEPlyrSetHoldFlag(int index, int enable)
{
    FEPlyrModel_t *pRecord;
    Object_8003DEC4 *pObject;

    if (index < 0 || index >= _FEPlyr_iCount) {
        return;
    }
    pRecord = &_FEPlyr_aModels[index];
    pObject = pRecord->mUnknown4;
    if (enable) {
        pObject->mUnknown20 |= 0x400;
    } else {
        pObject->mUnknown20 &= ~0x400;
    }
}

void FEPlyrSetPosition(int index, float x, float y, float z);
void FEPlyrSetAngle(int index, float angle);
void FEPlyrSetScale(int index, float scale);

void FEPlyrInit(int count)
{
    int i;
    FEPlyrSceneDesc_t desc;
    FEPlyrScene_t *pView;

    PlayerCursorOpen(&_FEPlyr_PlayerCursor, 0, 0x54415453);
    _FEPlyr_iCount = count;
    VptPerspective(_FEPlyr_Projection, 45.0f, 4.0f / 3.0f, 1.0f, 200.0f);
    PlayerAnimSysInit(0);
    PlayerAnimLoadFrontEndFiles();
    PlyrStateQueueInit(0x21);
    PlyrObjsCreate(_FEPlyr_iCount, 0, 1);
    PlyrObjsSetDrawFlag(0);
    for (i = 0; i < _FEPlyr_iCount; i++) {
        _FEPlyrSetupModel(i, PlyrObjsGet(i));
        FEPlyrSetPosition(i, 427.0f, 440.0f, 5.0f);
        FEPlyrSetScale(i, 1.0f);
        FEPlyrSetAngle(i, 0.0f);
    }
    FEPlyrLoadInit();
    BallModelRegisterType(0);
    desc.mUnknown0 = FieldGetStaticsArchive();
    desc.mUnknown8 = 0;
    desc.mUnknown12 = 0;
    pView = ObjNew(3, 0, &desc);
    _FEPlyr_pScene = pView;
    pView->mUnknown20 = (pView->mUnknown20 | 2) & ~1;
    _FEPlyr_bActive = 1;
}

void FEPlyrShutdown(void)
{
    _FEPlyr_bActive = 0;
    FEPlyrLoadShutdown();
    PlyrObjsDestroy(0);
    PlyrStateQueueShutdown();
    PlayerAnimUnloadFrontEndFiles();
    PlayerAnimSysShutdown(1);
    PlayerCursorClose(&_FEPlyr_PlayerCursor);
    _FEPlyr_pScene->mUnknown20 &= ~2;
    VptTrashObject((int)_FEPlyr_pScene);
    _FEPlyr_pScene = 0;
    BallModelUnregisterType();
}

void FEPlyrShow(void)
{
    UISViewObjSetDrawFunc(_FEPlyrRender);
}

void FEPlyrHide(void)
{
    UISViewObjSetDrawFunc(0);
}

void FEPlyrSetPosition(int index, float x, float y, float z)
{
    _FEPlyrStopMove(index);
    _FEPlyr_aPlacement[index].mUnknown0 = x;
    _FEPlyr_aPlacement[index].mUnknown4 = y;
    _FEPlyr_aPlacement[index].mUnknown8 = z;
    _FEPlyrScreenToWorld(x, y, z, &_FEPlyr_aModels[index].mUnknown424.mUnknown0);
    _FEPlyrScreenToWorld(x, y, z, &_FEPlyr_aModels[index].mUnknown424.mUnknown12);
}

void FEPlyrSetHoldPosition(int index, unsigned char value)
{
    _FEPlyr_aPlacement[index].mUnknown28 = value;
}

void FEPlyrSetAngle(int index, float angle)
{
    int value;

    _FEPlyrStopMove(index);
    value = (int)(angle * 46603.38f);
    _FEPlyr_aPlacement[index].mUnknown12 = value;
    _FEPlyr_aModels[index].mUnknown424.mUnknown24 = value;
}

void FEPlyrSetHoldAngle(int index, unsigned char value)
{
    _FEPlyr_aPlacement[index].mUnknown29 = value;
}

void FEPlyrSetScale(int index, float scale)
{
    _FEPlyrStopMove(index);
    _FEPlyr_aPlacement[index].mUnknown16 = scale;
}

void FEPlyrPlayAnim(int index, int a, int b)
{
    FEPlyrModel_t *pRecord;

    _FEPlyrSetHoldFlag(index, 0);
    pRecord = &_FEPlyr_aModels[index];
    if (a == 82) {
        pRecord->mUnknown1008 = 6;
    }
    AnimStStartState(pRecord->mUnknown792, pRecord->mUnknown796, pRecord->mUnknown800, a, 1.0f, pRecord);
}

void FEPlyrSetPose(int index, unsigned int value)
{
    FEPlyrModel_t *pRecord = &_FEPlyr_aModels[index];

    if (value > 30) {
        _FEPlyr_pScene->mUnknown20 |= 1;
        fn_800D7A0C(pRecord, 2);
    } else {
        _FEPlyr_pScene->mUnknown20 &= ~1;
    }
    FEPlyrQueuePoseTransition(pRecord, value);
    _FEPlyrSetHoldFlag(index, 1);
}

void FEPlyrSetHeight(int index, unsigned int value);

void FEPlyrSetPlayer(int index, int a, int b)
{
    Object_8003DEC4 *pObject = PlyrObjsGet(index);
    char buffer[28];

    PlayerDbSeekId(&_FEPlyr_PlayerCursor, a, 0);
    pObject->mUnknown4956 = a;
    pObject->mUnknown4968 = PlayerDbGetTeamId(&_FEPlyr_PlayerCursor);
    PlayerDbGetNameKey(&_FEPlyr_PlayerCursor, buffer, 27);
    PlayerDbGetPybt(&_FEPlyr_PlayerCursor);
    FEPlyrSetHeight(index, PlayerDbGetHeight(&_FEPlyr_PlayerCursor));
    if (FEPlyrLoadIsActive()) {
        FEPlyrLoadRequest(index, buffer, _FEPlyr_aPriority[index], b);
    }
}

void FEPlyrSetPriority(int index, int value)
{
    _FEPlyr_aPriority[index] = value;
    FEPlyrLoadSetPriority(index, value);
}

void FEPlyrSetHeight(int index, unsigned int value)
{
    _FEPlyr_aPlacement[index].mUnknown24 = value;
}

void FEPlyrUpdate(void)
{
    if (_FEPlyr_bActive) {
        if (GameOptionsGet(6) == 2) {
            VptPerspective(_FEPlyr_Projection, 45.0f, 16.0f / 9.0f, 1.0f, 200.0f);
        } else {
            VptPerspective(_FEPlyr_Projection, 45.0f, 4.0f / 3.0f, 1.0f, 200.0f);
        }
        PlaTexCacheUpdate();
        if (_FEPlyr_bPairMode && _FEPlyr_bSwapPending) {
            Object_8003DEC4 *pObject = PlyrObjsGet(_FEPlyr_iBackIndex);

            if (FEPlyrLoadIsQueued(_FEPlyr_iBackIndex) == 0 && FEPlyrLoadIsShown(pObject)) {
                int index = _FEPlyr_iFrontIndex;

                _FEPlyr_iFrontIndex = _FEPlyr_iBackIndex;
                _FEPlyr_iBackIndex = index;
                _FEPlyr_bSwapPending = 0;
            }
        }
    }
}

void FEPlyrMoveTo(int index, float x, float y, float z, float angle, float scale, int flag)
{
    int value;

    _FEPlyr_afMoveTime[index] = 0.0f;
    _FEPlyr_aMoveFrom[index].mUnknown0 = _FEPlyr_aPlacement[index].mUnknown0;
    _FEPlyr_aMoveFrom[index].mUnknown4 = _FEPlyr_aPlacement[index].mUnknown4;
    _FEPlyr_aMoveFrom[index].mUnknown8 = _FEPlyr_aPlacement[index].mUnknown8;
    _FEPlyr_aMoveFrom[index].mUnknown12 = _FEPlyr_aPlacement[index].mUnknown12;
    _FEPlyr_aMoveFrom[index].mUnknown16 = _FEPlyr_aPlacement[index].mUnknown16;
    _FEPlyr_aMoveFrom[index].mUnknown20 = _FEPlyr_aPlacement[index].mUnknown20;
    _FEPlyr_aMoveTo[index].mUnknown0 = x;
    _FEPlyr_aMoveTo[index].mUnknown4 = y;
    _FEPlyr_aMoveTo[index].mUnknown8 = z;
    _FEPlyr_aMoveTo[index].mUnknown16 = scale;
    _FEPlyr_aMoveTo[index].mUnknown12 = (int)(angle * 46603.38f);
    if (flag) {
        _FEPlyr_aMoveTo[index].mUnknown20 = 1.0f;
    } else {
        _FEPlyr_aMoveTo[index].mUnknown20 = 0.0f;
    }
    value = 16;
    UISProcessHint(gUISMainInfo, 0x8000002B, 1, &value);
}

static void _FEPlyrStopMove(int index)
{
    _FEPlyr_afMoveTime[index] = 1.1f;
    _FEPlyr_aPlacement[index].mUnknown20 = 1.0f;
}

int FEPlyrUpdateMoves(void)
{
    int moving = 0;
    int i;

    for (i = 0; i < _FEPlyr_iCount; i++) {
        float t = _FEPlyr_afMoveTime[i];

        if (t <= 1.0f) {
            moving = 1;
            _FEPlyr_aPlacement[i].mUnknown0 = _FEPlyr_aMoveFrom[i].mUnknown0 + (_FEPlyr_aMoveTo[i].mUnknown0 - _FEPlyr_aMoveFrom[i].mUnknown0) * t;
            _FEPlyr_aPlacement[i].mUnknown4 = _FEPlyr_aMoveFrom[i].mUnknown4 + (_FEPlyr_aMoveTo[i].mUnknown4 - _FEPlyr_aMoveFrom[i].mUnknown4) * t;
            _FEPlyr_aPlacement[i].mUnknown8 = _FEPlyr_aMoveFrom[i].mUnknown8 + (_FEPlyr_aMoveTo[i].mUnknown8 - _FEPlyr_aMoveFrom[i].mUnknown8) * t;
            _FEPlyr_aPlacement[i].mUnknown16 = _FEPlyr_aMoveFrom[i].mUnknown16 + (_FEPlyr_aMoveTo[i].mUnknown16 - _FEPlyr_aMoveFrom[i].mUnknown16) * t;
            _FEPlyr_aPlacement[i].mUnknown20 = _FEPlyr_aMoveFrom[i].mUnknown20 + (_FEPlyr_aMoveTo[i].mUnknown20 - _FEPlyr_aMoveFrom[i].mUnknown20) * t;
            _FEPlyr_aPlacement[i].mUnknown12 = MathRLerp(_FEPlyr_aMoveFrom[i].mUnknown12, _FEPlyr_aMoveTo[i].mUnknown12, t);
            _FEPlyr_afMoveTime[i] += 0.05f;
        } else {
            _FEPlyr_aPlacement[i].mUnknown0 = _FEPlyr_aMoveTo[i].mUnknown0;
            _FEPlyr_aPlacement[i].mUnknown4 = _FEPlyr_aMoveTo[i].mUnknown4;
            _FEPlyr_aPlacement[i].mUnknown8 = _FEPlyr_aMoveTo[i].mUnknown8;
            _FEPlyr_aPlacement[i].mUnknown16 = _FEPlyr_aMoveTo[i].mUnknown16;
            _FEPlyr_aPlacement[i].mUnknown20 = _FEPlyr_aMoveTo[i].mUnknown20;
            _FEPlyr_aPlacement[i].mUnknown12 = _FEPlyr_aMoveTo[i].mUnknown12;
        }
        _FEPlyrScreenToWorld(_FEPlyr_aPlacement[i].mUnknown0, _FEPlyr_aPlacement[i].mUnknown4, _FEPlyr_aPlacement[i].mUnknown8,
                    &_FEPlyr_aModels[i].mUnknown424.mUnknown0);
        _FEPlyr_aModels[i].mUnknown424.mUnknown24 = _FEPlyr_aPlacement[i].mUnknown12;
    }
    return moving;
}

float FEPlyrSpin(float turn)
{
    if (_FEPlyr_afMoveTime[0] > 1.0f) {
        if ((turn < 0.0f ? -turn : turn) > 0.01) {
            int delta = (int)((float)_FEPlyr_iSpinSpeed * turn * 46603.38f);
            int angle = _FEPlyr_aModels[0].mUnknown424.mUnknown24 + delta;

            _FEPlyr_aModels[0].mUnknown424.mUnknown24 = angle;
            _FEPlyr_aPlacement[0].mUnknown12 = angle;
            if (_FEPlyr_bPairMode) {
                _FEPlyr_aModels[_FEPlyr_iFrontIndex].mUnknown424.mUnknown24 = angle;
                _FEPlyr_aModels[_FEPlyr_iBackIndex].mUnknown424.mUnknown24 = _FEPlyr_aModels[0].mUnknown424.mUnknown24;
                _FEPlyr_aPlacement[_FEPlyr_iFrontIndex].mUnknown12 = _FEPlyr_aModels[0].mUnknown424.mUnknown24;
                _FEPlyr_aPlacement[_FEPlyr_iBackIndex].mUnknown12 = _FEPlyr_aModels[0].mUnknown424.mUnknown24;
            }
        }
        if (turn > 0.01) {
            turn -= 0.05;
            if (turn < 0.0f) {
                turn = 0.0f;
            }
        } else if (turn < -0.01) {
            turn += 0.05;
            if (turn > 0.0f) {
                turn = 0.0f;
            }
        }
    }
    return turn;
}

void FEPlyrResetPose(int index)
{
    MotionClear(&_FEPlyr_aModels[index].mUnknown424);
}

unsigned char FEPlyrSetPairMode(unsigned char enable, int a, int b)
{
    unsigned char previous = _FEPlyr_bPairMode;

    if (previous != enable) {
        _FEPlyr_bPairMode = enable;
        if (enable) {
            _FEPlyr_iFrontIndex = a;
            _FEPlyr_bSwapPending = 0;
            _FEPlyr_iBackIndex = b;
        }
    }
    return previous;
}

void FEPlyrRequestSwap(void)
{
    _FEPlyr_bSwapPending = 1;
}

int FEPlyrGetBackIndex(void)
{
    return _FEPlyr_iBackIndex;
}

int FEPlyrGetFrontIndex(void)
{
    return _FEPlyr_iFrontIndex;
}

void FEPlyrPlayPairAnim(void)
{
    FEPlyrModel_t *pFirst = &_FEPlyr_aModels[_FEPlyr_iFrontIndex];
    FEPlyrModel_t *pSecond = &_FEPlyr_aModels[_FEPlyr_iBackIndex];

    FEPlyrPlayAnim(_FEPlyr_iFrontIndex, 214, 0);
    FEPlyrPlayAnim(_FEPlyr_iBackIndex, 214, 0);
    FEPlyrSetPose(_FEPlyr_iFrontIndex, 2);
    FEPlyrSetPose(_FEPlyr_iBackIndex, 2);
    FEPlyrResetPoseTransitions();
    AnimStStartState(pFirst->mUnknown792, pFirst->mUnknown796, pFirst->mUnknown800, 214, 1.0f, pFirst);
    AnimStStartState(pSecond->mUnknown792, pSecond->mUnknown796, pSecond->mUnknown800, 214, 1.0f, pSecond);
}

void FEPlyrSetPairSlot(int a, int b)
{
    PlayerLookSetGear(_FEPlyr_iFrontIndex, a, b);
    PlayerLookSetGear(_FEPlyr_iBackIndex, a, b);
}
}
