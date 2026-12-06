/* 3D models shown in the user interface screens: loads them from the UIS libraries,
   swaps in their textures and draws them at a given position, rotation and scale. */

#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXCull.h>
#include "engine/viewport.h"
#include "game/ResBank.h"
#include "game/UISModel.h"

static const char *_UISModel_pObjName = "UISMODELOBJ";

extern "C" {
ResBank_t *_UISModel_pLibCache = 0;
extern char *gUISGameLibFiles[];
int FELoopIsMainFEActive(void);
int ConGetCurrentContext(void);
void MatSetStack(int);
void MatPush(void);
void MatPop(void);
void MatRotX(int);
void MatRotY(int);
void MatRotZ(int);
void MatTranslate(void *);
void MatScaleCol(float, float, float);
int ObjNewType_(int, int, int, void (*)(UISModel_t *, UISModelDesc_t *), void (*)(UISModel_t *));
int ObjDelType(int);
int ObjSetListObjFunc(void *, int, int, int (*)(UISModel_t *, int));
void ModelTexLoadEx(int, void *, int, int, const char *, int);
void ModelTexUnload(void *, int);
void ModelTexCopyImage(void *, int, void *, unsigned char);
void ModelTexCopyPalette(void *, int, void *, unsigned char, int);
void ModelObjSetFlags(void *, int);
void ModelObjClearFlags(void *, int);
void ModelObjInit(void *, int);
void ModelObjReset(void *);
void ModelObjSetModel(void *, int);
void ModelObjStoreMatrix(void *, int);
void ModelObjDraw(void *, int);
void ModelObjRender(void *, int, int);
void ModelObjSetTexturesDefault(void *, void *);
void ModelObjSetAmbientColor(void *, int, float, float, float, float);
void ModelObjSetDepthOffset(void *, float);
void ModelObjSetModeNop(void *, int);
int ModelObjIsModelRes(int);
void ModelObjRelocateModelRes(int);
int LLLightLoadSet(int);

void UISModelBind(UISModel_t *pObject, UISModelDesc_t *pDesc)
{
    int data = ResBankGetData(_UISModel_pLibCache, pDesc->mUnknown00, pDesc->mUnknown02);
    pObject->mUnknown198 |= 1;
    if (pObject->mUnknown198 & 1) {
        pObject->mUnknown14 = data;
        ModelObjRelocateModelRes(data);
        if (ModelObjIsModelRes(pObject->mUnknown14) == 0) {
            pObject->mUnknown14 = 0;
        }
        ModelObjInit(&pObject->mUnknown48, 6);
        ModelObjSetModel(&pObject->mUnknown48, pObject->mUnknown14);
        ModelTexLoadEx(pObject->mUnknown14, pObject->mUnknown18, 0, 0, "UISModel", 0);
        ModelObjSetTexturesDefault(&pObject->mUnknown48, pObject->mUnknown18);
        if (FELoopIsMainFEActive()) {
            if (pObject->mUnknown1CE == 26) {
                ModelObjSetDepthOffset(&pObject->mUnknown48, 15000.0f);
                ModelObjClearFlags(&pObject->mUnknown48, 0x4000);
            } else {
                ModelObjSetDepthOffset(&pObject->mUnknown48, 0.0f);
            }
        } else {
            ModelObjSetDepthOffset(&pObject->mUnknown48, 20000.0f);
        }
    }
}

void UISModelInit(UISModel_t *pObject, UISModelDesc_t *pDesc)
{
    pObject->mUnknown04 = 0.0f;
    pObject->mUnknown08 = 0.0f;
    pObject->mUnknown0C = 0.0f;
    pObject->mUnknown1CC = pDesc->mUnknown00;
    pObject->mUnknown1CE = pDesc->mUnknown02;
    pObject->mUnknown19C = pDesc->mUnknown04;
    pObject->mUnknown1B4 = pDesc->mUnknown1C;
    pObject->mUnknown1C0 = pDesc->mUnknown28;
    pObject->mUnknown1A8 = (int)(pDesc->mUnknown10.mX * 46603.37890625f);
    pObject->mUnknown1AC = (int)(pDesc->mUnknown10.mY * 46603.37890625f);
    pObject->mUnknown1B0 = (int)(pDesc->mUnknown10.mZ * 46603.37890625f);
    pObject->mUnknown1D4 = 0;
    pObject->mUnknown1D0 = 0.0f;
    pObject->mUnknown1DC = pObject->mUnknown1DA = pObject->mUnknown1D8 = -1;
    pObject->mUnknown1DE = 0;
    pObject->mUnknown198 = 0;
    pObject->mUnknown1E4 = 255;
    ResBankOpenFile(_UISModel_pLibCache, pDesc->mUnknown00);
    ResBankLoad(_UISModel_pLibCache, pDesc->mUnknown00, pDesc->mUnknown02, 0);
    UISModelBind(pObject, pDesc);
}

void UISModelFree(UISModel_t *pObject)
{
    if (pObject->mUnknown198 & 1) {
        ModelObjReset(&pObject->mUnknown48);
        ModelTexUnload(pObject->mUnknown18, 0);
    }
    ResBankUnload(_UISModel_pLibCache, pObject->mUnknown1CC, pObject->mUnknown1CE);
    ResBankCloseFile(_UISModel_pLibCache, pObject->mUnknown1CC);
}

int UISModelDraw(UISModel_t *pObject, int value)
{
    int context = ConGetCurrentContext();
    MatSetStack(VptGetMatrixStack());
    MatPush();
    MatTranslate(&pObject->mUnknown19C);
    MatRotX(pObject->mUnknown1A8);
    MatRotY(pObject->mUnknown1AC);
    MatRotZ(pObject->mUnknown1B0);
    MatScaleCol(pObject->mUnknown1C0.mX, pObject->mUnknown1C0.mY, pObject->mUnknown1C0.mZ);
    if (pObject->mUnknown198 & 1) {
        if (pObject->mUnknown1E4 == 255) {
            ModelObjStoreMatrix(&pObject->mUnknown48, context);
            if (pObject->mUnknown1D4) {
                ModelObjClearFlags(&pObject->mUnknown48, 0x20000);
            }
            ModelObjRender(&pObject->mUnknown48, context, LLLightLoadSet(5));
        } else {
            GXSetCullMode(GX_CULL_FRONT);
            ModelObjSetAmbientColor(&pObject->mUnknown48, context, 0.5f, 0.5f, 0.5f, 0.0f);
            ModelObjStoreMatrix(&pObject->mUnknown48, context);
            ModelObjDraw(&pObject->mUnknown48, context);
            ModelObjSetFlags(&pObject->mUnknown48, 0x100);
            ModelObjSetAmbientColor(&pObject->mUnknown48, context, 0.5f, 0.5f, 0.5f, 0.2f);
            ModelObjSetFlags(&pObject->mUnknown48, 2);
            ModelObjStoreMatrix(&pObject->mUnknown48, context);
            ModelObjDraw(&pObject->mUnknown48, context);
            ModelObjClearFlags(&pObject->mUnknown48, 0x100);
            GXSetCullMode(GX_CULL_NONE);
        }
        MatSetStack(VptGetMatrixStack());
        MatPop();
    }
    return 0;
}

void UISModelCopyTexture(UISModel_t *pObject, void *pData, int index, int component)
{
    if (pObject->mUnknown198 & 1) {
        UISModelRender_t *pState = &pObject->mUnknown48;
        unsigned char part = component;
        ModelTexCopyImage(pState, index, pData, part);
        ModelTexCopyPalette(pState->mpUnknown58, index, pData, part, 0);
    }
}

void UISModelApplyTextures(UISModel_t *pObject, void *pData)
{
    UISModelCopyTexture(pObject, pData, 4, 0);
    UISModelCopyTexture(pObject, pData, 5, 1);
    UISModelCopyTexture(pObject, pData, 3, 2);
    ResBankUnload(_UISModel_pLibCache, pObject->mUnknown1D8, pObject->mUnknown1DA);
    ResBankCloseFile(_UISModel_pLibCache, pObject->mUnknown1D8);
    pObject->mUnknown1DE &= ~1;
}

int UISModelUpdateTextures(UISModel_t *pObject)
{
    int result = 1;
    if (pObject->mUnknown1DE & 1) {
        void *pData = (void *)ResBankGetData(_UISModel_pLibCache, pObject->mUnknown1D8, pObject->mUnknown1DA);
        if (pData) {
            UISModelApplyTextures(pObject, pData);
        } else {
            result = 0;
        }
    }
    return result;
}

int UISModelRegister(void *pHandle, int count)
{
    int result = ObjNewType_(19, sizeof(UISModel_t), count, UISModelInit, UISModelFree);
    if (pHandle) {
        result = ObjSetListObjFunc(pHandle, 19, 0, UISModelDraw);
    }
    if (!_UISModel_pLibCache) {
        ResBankDesc_t desc;
        desc.mUnknown0 = 1;
        desc.mUnknown4 = 21;
        desc.mUnknown12 = gUISGameLibFiles;
        desc.mUnknown8 = 0;
        _UISModel_pLibCache = ResBankCreate(&desc);
        result = (int)_UISModel_pLibCache;
    }
    return result;
}

void UISModelUnregister(void)
{
    VptFlushObjectTrashSync();
    ObjDelType(19);
    ResBankDestroy(_UISModel_pLibCache);
    _UISModel_pLibCache = 0;
}

void UISModelDrawReady(UISModel_t *pObject, int value)
{
    if ((pObject->mUnknown198 & 1) && pObject->mUnknown14 && UISModelUpdateTextures(pObject)) {
        UISModelDraw(pObject, value);
    }
}

void UISModelSetDrawMode(UISModel_t *pObject, unsigned char value)
{
    pObject->mUnknown1E4 = value;
    if (pObject->mUnknown198 & 1) {
        ModelObjSetModeNop(&pObject->mUnknown48, value >> 2);
    }
}
}
