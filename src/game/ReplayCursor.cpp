/* Replay camera cursor: the marker drawn at the point the free replay
   camera looks at. The replay code moves it and shows or hides it, and
   the sound code reads its position while it is shown. */
#include "engine/viewport.h"
#include "game/ResLoad.h"

/* 228-byte object allocated through ObjNewType_ by ReplayCursorCreate; the
   single instance is kept in _ReplayCursor_pObject. */
struct ReplayCursor_t {
    int mUnknown0;
    float mPos[3];
    int mUnknown16;
    void *mUnknown20;
    int mUnknown24;
    unsigned char mUnknown28[192];
    int mUnknown220;
    unsigned char mbVisible;
};

extern "C" {
int FieldGetStaticsArchive(void);
int ConGetCurrentContext(void);
void MatSetStack(int a);
void MatPush(void);
void MatPop(void);
void MatTranslate(void *a);
int ObjNewType_(int a, int size, int c, void (*pInit)(ReplayCursor_t *, int *),
                void (*pRelease)(ReplayCursor_t *));
int ObjDelType(int a);
void ObjSetListObjFunc(int handle, int a, int b, int (*pCallback)(ReplayCursor_t *));
int ObjNewInList(int handle, int a, int b, int *pDesc);
void ObjRemoveFromList(int handle, ReplayCursor_t *pObject);
void ObjSetPriority(int handle, ReplayCursor_t *pObject, int b);
void TMRenderBindTexture(int a, int b, int c);
void ModelObjSetFlags(void *p, int flags);
void ModelObjInit(void *p, int a);
void ModelObjReset(void *p);
void ModelObjSetModel(void *p, int a);
void ModelObjStoreMatrix(void *p, int a);
void ModelObjDraw(void *p, int a);
void ModelObjSetParamNop(void *p, int a);
void ModelObjSetAmbientColor(void *p, int a, float b, float c, float d, float e);
void ModelObjRelocateModelRes(int a);
}

static ReplayCursor_t *_ReplayCursor_pObject = 0;

extern "C" {
void ReplayCursorObjInit(ReplayCursor_t *pObject, int *pArgs)
{
    pObject->mPos[0] = 0.0f;
    pObject->mPos[1] = 0.0f;
    pObject->mPos[2] = 0.01f;
    pObject->mbVisible = 0;
    pObject->mUnknown20 = (void *)pArgs[0];
    pObject->mUnknown24 = pArgs[1];
    pObject->mUnknown220 = ResLoad(pObject->mUnknown20, pObject->mUnknown24, 1);
    ModelObjRelocateModelRes(pObject->mUnknown220);
    ModelObjInit(pObject->mUnknown28, 6);
    ModelObjSetModel(pObject->mUnknown28, pObject->mUnknown220);
    ModelObjSetParamNop(pObject->mUnknown28, 3);
    ModelObjSetFlags(pObject->mUnknown28, 0x400008);
}

void ReplayCursorObjRelease(ReplayCursor_t *pObject)
{
    ModelObjReset(pObject->mUnknown28);
    if (pObject->mUnknown220 != 0) {
        if (ResIsLoaded(pObject->mUnknown20, pObject->mUnknown24)) {
            ResUnLoad(pObject->mUnknown20, pObject->mUnknown24);
        }
    }
}

int ReplayCursorObjDraw(ReplayCursor_t *pObject)
{
    float v[3];

    if (pObject->mUnknown220 != 0 && pObject->mbVisible == 1) {
        MatSetStack(VptGetMatrixStack());
        MatPush();
        v[0] = pObject->mPos[0];
        v[1] = pObject->mPos[1];
        v[2] = 0.0f;
        MatTranslate(v);
        ModelObjStoreMatrix(pObject->mUnknown28, ConGetCurrentContext());
        MatSetStack(VptGetMatrixStack());
        MatPop();
        ModelObjSetAmbientColor(pObject->mUnknown28, ConGetCurrentContext(), 0.25f, 0.25f, 0.75f, 1.0f);
        TMRenderBindTexture(0, 0, 0);
        ModelObjDraw(pObject->mUnknown28, ConGetCurrentContext());
    }
    return 0;
}

void ReplayCursorCreate(int handle)
{
    int desc[2];

    ObjNewType_(10, sizeof(ReplayCursor_t), 1, ReplayCursorObjInit, ReplayCursorObjRelease);
    ObjSetListObjFunc(handle, 10, 0, ReplayCursorObjDraw);
    desc[0] = FieldGetStaticsArchive();
    desc[1] = 7;
    _ReplayCursor_pObject = (ReplayCursor_t *)ObjNewInList(handle, 10, 0, desc);
    ObjSetPriority(handle, _ReplayCursor_pObject, 3);
}

void ReplayCursorDestroy(int handle)
{
    if (_ReplayCursor_pObject != 0) {
        ObjRemoveFromList(handle, _ReplayCursor_pObject);
        VptTrashObject((int)_ReplayCursor_pObject);
    }
    VptFlushObjectTrashSync();
    ObjDelType(10);
}

void ReplayCursorSetPos(const float *pValue, int)
{
    ReplayCursor_t *pObject = _ReplayCursor_pObject;

    if (pObject == 0) {
        return;
    }
    pObject->mPos[0] = pValue[0];
    pObject->mPos[1] = pValue[1];
    pObject->mPos[2] = pValue[2];
}

void ReplayCursorSetVisible(unsigned char value)
{
    ReplayCursor_t *pObject = _ReplayCursor_pObject;

    if (pObject == 0) {
        return;
    }
    pObject->mbVisible = value;
}

int ReplayCursorGetPos(float *pValue)
{
    ReplayCursor_t *pObject = _ReplayCursor_pObject;
    int result = 0;

    if (pObject->mbVisible != 0) {
        result = 1;
        pValue[0] = pObject->mPos[0];
        pValue[1] = pObject->mPos[1];
        pValue[2] = pObject->mPos[2];
    }
    return result;
}
}
