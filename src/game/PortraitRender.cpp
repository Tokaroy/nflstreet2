/* Create-a-player portrait rendering. Sets up the portrait models with
   their poses and materials, draws them into a black block
   in the centre of the frame buffer, reads the 128x128 block back and turns
   it into an 8-bit image with an RGB5A3 palette for the portrait job. */

#include <dolphin/gx/GXPixel.h>
#include <string.h>
#include "engine/MemAlloc.h"
#include "game/FMCAPPORT.h"
#include "game/PlyrObj.h"
#include "game/CAPPortrait.h"
#include "game/PlaModel.h"
#include "engine/viewport.h"
#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXVert.h>
#include <dolphin/gx/GXCpu2Efb.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/gx/GXTev.h>

typedef float PortraitMtx44_t[4][4];

struct PortraitVec3_t {
    float mUnknown0;
    float mUnknown4;
    float mUnknown8;
};

/* Argument of ModelPoseBuildMatrices: a halfword-triple table at +0x30 and an output buffer at +0x34. */
struct PortraitPoseDesc_t {
    char mUnknown0[48];
    SkeletonJointTriple_t *mpUnknown48;
    PortraitMtx44_t *mpUnknown52;
};

extern "C" {
void GlibClearZBuffer(void);
void MatMakeUnitMatrix(PortraitMtx44_t m);
void MatSetStack(void);
void MatPush(void);
void MatPushUnit(void);
void MatPop(void);
void MatCat(PortraitMtx44_t m);
void MatLoad(PortraitMtx44_t m);
void MatRotZYX(int a, int b, int c);
void C_MTXOrtho(PortraitMtx44_t m, float t, float b, float l, float r, float n, float f);
void MatTranslate(PortraitVec3_t *p);
void MatScale(float a);
void MatStore(PortraitMtx44_t m);
void MatSetSlot(int a, PortraitMtx44_t m);
void MatLoadSlot(int a);
void MatStoreSlot(int a);
void MatCatSlot(int a);
int PortraitGetSkeletonParam(int index);
void TMMaterialListSetMatDefs(ModelPartBinding_t *pObject, void *p);
void TMRenderReset(void);
void TMRenderSetBlendMode(int a);
void TMRenderSetZRange(float a, float b);
void TMTexLibRegistryReset(void);
void TMTexLibRegister(const char *pName, void *p);
void ModelClusterBuildMatrices(void *a, void *b, SkeletonJointTriple_t *pTriples, unsigned int c);
void ModelPoseBuildMatrices(PortraitPoseDesc_t *pObject, AnimSkeleton_t *pData, PortraitMtx44_t *pOut);
void ModelClusterInit(SkeletonPose_t *pObject, int a, int b);
void ModelClusterFree(SkeletonPose_t *pObject);
void ModelClusterSetSkeleton(SkeletonPose_t *pObject, AnimSkeleton_t *pData);
void ModelSwapSetState(void *pObject, int a, int b);
void ModelTexDescBindModel(ModelPartBinding_t *pObject, ModelLodModel_t *pModel, ModelTexSlot_t *pDesc);
void ModelMaterialListAlloc(ModelPartBinding_t *pObject, int a);
void ModelMaterialListFree(ModelPartBinding_t *pObject);
void ModelPacketInit(ModelDrawObject_t *pObject, int a);
void ModelPacketFree(ModelDrawObject_t *pObject);
void ModelPacketSetModel(ModelDrawObject_t *pObject, void *p);
void ModelPacketSetBlendModel(ModelDrawObject_t *pObject, void *p);
void ModelPacketDraw(int a, ModelDrawObject_t *pObject, int b);
void ModelPacketSetClusterObj(ModelDrawObject_t *pObject, SkeletonPose_t *p);
void ModelPacketSetFloatArray(ModelDrawObject_t *pObject, void *p);
void ModelPacketSetMaterialList(ModelDrawObject_t *pObject, int a, ModelPartBinding_t *p);
void ModelPacketSetMode(ModelDrawObject_t *pObject, int a);
int LLLightLoadSetTinted(int a, float x, float y, float z);
void GXSetChanMatColor(int a, GXColor color);
void GXSetNumChans(int a);
void GXSetChanCtrl(int a, int b, int c, int d, int e, int f, int g);
extern "C" void GXInitTexObj(GXTexObj *pObj, void *p, int a, int b, int c, int d, int e, int f);
extern "C" void GXLoadTexObj(GXTexObj *pObj, int a);
void GXSetProjection(PortraitMtx44_t m, int a);
void GXGetProjectionv(float *p);
void GXLoadPosMtxImm(PortraitMtx44_t m, int a);
void GXSetCurrentMtx(int a);
void GXSetClipMode(int a);
}

static PortraitVec3_t _PortraitRender_vTranslate = {0.0f, -0.7f, -1.6f};
static PortraitVec3_t _PortraitRender_vRotate = {0.0f, 0.0f, 0.0f};
static float _PortraitRender_fScale = 1.0f;
static float _PortraitRender_fZFar = 0.9999f;
static GXTexObj _PortraitRender_TexObj;
static PortraitMtx44_t _PortraitRender_ModelMtx;
static PortraitMtx44_t _PortraitRender_ProjMtx;
static PortraitMtx44_t _PortraitRender_afProjection;
static void *_PortraitRender_pCapture;

extern "C" {

void PortraitRenderClearPartValues(ModelDrawObject_t *pObject, unsigned int index)
{
    if (pObject->mpUnknown12 != 0) {
        switch (index) {
        case 0:
            ModelSwapSetState(pObject->mUnknown20, 1, 0);
            ModelSwapSetState(pObject->mUnknown20, 2, 0);
            ModelSwapSetState(pObject->mUnknown20, 3, 0);
            break;
        case 1:
            ModelSwapSetState(pObject->mUnknown20, 4, 0);
        case 2:
            ModelSwapSetState(pObject->mUnknown20, 0, 0);
            break;
        }
    }
}

void PortraitRenderAllocCapture(void **ppBuffer)
{
    *ppBuffer = MemAllocMem(0x80000, 0x100, 0);
    GXInitTexObj(&_PortraitRender_TexObj, _PortraitRender_pCapture, 128, 128, 6, 0, 0, 0);
}

void PortraitRenderFreeCapture(void **ppBuffer)
{
    MemFree(*ppBuffer);
    *ppBuffer = 0;
}

void PortraitRenderInitPoses(PortraitJob_t *pObject)
{
    unsigned int i;
    unsigned int j;
    AnimSkeleton_t *pData0;
    AnimSkeleton_t *pData1;

    for (i = 0; i <= 1; i++) {
        AnimSkeleton_t *pData = PortraitGetSkeleton(i);
        int value = PortraitGetSkeletonParam(i);

        ModelClusterInit(&pObject->mUnknown588[i], value, 0);
        ModelClusterSetSkeleton(&pObject->mUnknown588[i], pData);
    }

    pData0 = PortraitGetSkeleton(0);
    memset(pObject->mUnknown1340, 0, sizeof(pObject->mUnknown1340));
    pData1 = PortraitGetSkeleton(1);
    memset(pObject->mUnknown1520, 0, sizeof(pObject->mUnknown1520));
    for (j = 0; j < pData0->mUnknown6; j++) {
        pObject->mUnknown1340[j].mUnknown0 = pData0->mUnknown1040[j][0];
        pObject->mUnknown1340[j].mUnknown2 = pData0->mUnknown1040[j][1];
        pObject->mUnknown1340[j].mUnknown4 = pData0->mUnknown1040[j][2];
    }
    for (j = 0; j < 19; j++) {
        pObject->mUnknown1520[j].mUnknown0 = pData1->mUnknown1040[j][0];
        pObject->mUnknown1520[j].mUnknown2 = pData1->mUnknown1040[j][1];
        pObject->mUnknown1520[j].mUnknown4 = pData1->mUnknown1040[j][2];
    }
}

void PortraitRenderFreePoses(PortraitJob_t *pObject)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        ModelClusterFree(&pObject->mUnknown588[i]);
    }
}

void PortraitRenderBindMaterials(PortraitJob_t *pObject)
{
    ModelLodModel_t *pResult = PlaModelGetPartLod(0, 0, 0);
    ModelPartBinding_t *pUnknown612 = &pObject->mUnknown612;
    void *pElement = pObject->mUnknown384[0].mpUnknown24;
    ModelTexSlot_t *pDescs = pObject->mUnknown384;

    TMTexLibRegistryReset();
    TMTexLibRegister("capport", pElement);
    ModelMaterialListAlloc(pUnknown612, 0x38);
    TMMaterialListSetMatDefs(pUnknown612, pResult->mpUnknown18);
    ModelTexDescBindModel(pUnknown612, pResult, pDescs);
    TMTexLibRegistryReset();
}

void PortraitRenderFreeMaterials(PortraitJob_t *pObject)
{
    ModelMaterialListFree(&pObject->mUnknown612);
}

void PortraitRenderInitDrawObjects(PortraitJob_t *pObject)
{
    unsigned int i;

    for (i = 0; i <= 2; i++) {
        ModelPacketInit(&pObject->mUnknown620[i], 0x100);
    }
}

void PortraitRenderFreeDrawObjects(PortraitJob_t *pObject)
{
    unsigned int i;

    for (i = 0; i <= 2; i++) {
        ModelPacketFree(&pObject->mUnknown620[i]);
    }
}

void PortraitRenderPoseModels(PortraitJob_t *pObject)
{
    PortraitPoseDesc_t desc;
    PortraitMtx44_t matrices[40];
    SkeletonJointTriple_t triples[19];
    AnimSkeleton_t *pData0;
    AnimSkeleton_t *pData1;
    unsigned int i;
    ModelPartBinding_t *pUnknown612 = &pObject->mUnknown612;

    MatPushUnit();
    MatTranslate(&_PortraitRender_vTranslate);
    MatRotZYX((int)(_PortraitRender_vRotate.mUnknown8 * 46603.379f), (int)(_PortraitRender_vRotate.mUnknown4 * 46603.379f),
                (int)(_PortraitRender_vRotate.mUnknown0 * 46603.379f));
    MatScale(_PortraitRender_fScale);
    MatStore(_PortraitRender_ModelMtx);
    GXLoadPosMtxImm(_PortraitRender_ModelMtx, 0);
    GXSetCurrentMtx(0);
    MatPop();

    pData0 = PortraitGetSkeleton(0);
    pData1 = PortraitGetSkeleton(1);
    for (i = 0; i <= 2; i++) {
        ModelDrawObject_t *pElement = &pObject->mUnknown620[i];
        SkeletonPose_t *pUnknown588 = 0;

        switch (i) {
        case 0:
            pUnknown588 = &pObject->mUnknown588[0];
            ModelPacketSetBlendModel(pElement, PortraitGetModel(pObject, 0));
            break;
        case 1:
            pUnknown588 = &pObject->mUnknown588[0];
            ModelPacketSetBlendModel(pElement, PortraitGetModel(pObject, 0));
            break;
        case 2:
            pUnknown588 = &pObject->mUnknown588[1];
            ModelPacketSetModel(pElement, PortraitGetModel(pObject, 1));
            break;
        }
        ModelPacketSetFloatArray(pElement, 0);
        ModelPacketSetClusterObj(pElement, pUnknown588);
        ModelPacketSetMaterialList(pElement, 0, pUnknown612);
        ModelPacketSetMode(pElement, 15);
        PortraitRenderClearPartValues(pElement, i);
    }

    pObject->mUnknown1340[13].mUnknown0 = 0xF342;
    desc.mpUnknown48 = pObject->mUnknown1340;
    desc.mpUnknown52 = matrices;
    MatPushUnit();
    ModelPoseBuildMatrices(&desc, pData0, 0);
    MatPop();

    MatPushUnit();
    MatLoad(_PortraitRender_ModelMtx);
    if (pObject->mUnknown620[0].mpUnknown12 != 0) {
        MatPush();
        ModelClusterBuildMatrices(pObject->mUnknown620[0].mpUnknown12, pObject->mUnknown588,
                    pObject->mUnknown1340, 0xE0000000);
        MatPop();
    }
    if (pObject->mUnknown620[2].mpUnknown12 != 0) {
        MatPush();
        MatCat(matrices[13]);
        memcpy(triples, pData1->mUnknown1040, sizeof(triples));
        triples[0].mUnknown0 = pObject->mUnknown1340[13].mUnknown0;
        triples[0].mUnknown2 = pObject->mUnknown1340[13].mUnknown2;
        triples[0].mUnknown4 = pObject->mUnknown1340[13].mUnknown4;
        ModelClusterBuildMatrices(pObject->mUnknown620[2].mpUnknown12, pObject->mUnknown620[2].mpUnknown224,
                    triples, 0xE0000000);
        MatPop();
    }
    MatPop();
}

void PortraitRenderCapture(PortraitJob_t *pObject)
{
    unsigned int *pOut;
    unsigned int y;
    unsigned int x;
    u32 color;
    u32 depth;

    GXDrawDone();
    pOut = (unsigned int *)_PortraitRender_pCapture;
    for (y = 160; y < 288; y++) {
        for (x = 256; x < 384; x++) {
            GXPeekARGB(x, y, &color);
            GXPeekZ(x, y, &depth);
            if (depth > 0xFF0000) {
                color = 0xFF00FF00;
            }
            *pOut++ = color;
        }
    }
    GXDrawDone();
}

void PortraitRenderBegin2D(int textured, unsigned int color, GXTexObj *pTexture, float alpha)
{
    PortraitMtx44_t view;
    PortraitMtx44_t projection;
    GXColor fill = {0, 0, 0, 255};
    unsigned int r;
    unsigned int g;
    unsigned int b;

    if (textured) {
        fill.r = 255;
        fill.g = 255;
        fill.b = 255;
    } else {
        r = color & 0xFF;
        g = (color >> 8) & 0xFF;
        b = (color >> 16) & 0xFF;
        fill.r = r > 255 ? 255 : r;
        fill.g = g > 255 ? 255 : g;
        fill.b = b > 255 ? 255 : b;
    }
    fill.a = alpha * 255.0f;
    GXSetNumChans(1);
    GXSetChanMatColor(4, fill);
    GXSetChanCtrl(4, 0, 0, 0, 1, 0, 2);
    if (textured) {
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 4);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetZMode(GX_DISABLE, GX_ALWAYS, GX_DISABLE);
        GXSetCullMode(GX_CULL_NONE);
        GXSetClipMode(1);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXLoadTexObj(pTexture, 0);
    } else {
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
        GXSetNumTexGens(0);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 4);
        GXSetZMode(GX_DISABLE, GX_ALWAYS, GX_DISABLE);
        GXSetCullMode(GX_CULL_NONE);
        GXSetClipMode(1);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    }
    GXGetProjectionv(_PortraitRender_afProjection[0]);
    C_MTXOrtho(projection, 0.0f, 448.0f, 0.0f, 640.0f, 1.0f, 2.0f);
    GXSetProjection(projection, 1);
    MatMakeUnitMatrix(view);
    GXLoadPosMtxImm(view, 0);
    GXSetCurrentMtx(0);
}

void PortraitRenderEnd2D(void)
{
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_NOOP);
    GXSetProjection(_PortraitRender_afProjection, 0);
    GXSetZMode(GX_ENABLE, GX_LEQUAL, GX_ENABLE);
    GXSetClipMode(0);
}

void PortraitRenderClearBackground(void)
{
    PortraitRenderBegin2D(0, 0, 0, 1.0f);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 4);
    GXPosition3f32(256.0f, 160.0f, -1.0f);
    GXPosition3f32(384.0f, 160.0f, -1.0f);
    GXPosition3f32(256.0f, 288.0f, -1.0f);
    GXPosition3f32(384.0f, 288.0f, -1.0f);
    PortraitRenderEnd2D();
}

void PortraitRenderAfterCapture(void)
{
}

void PortraitRenderSetCamera(void)
{
    GXGetProjectionv(_PortraitRender_afProjection[0]);
    VptPerspective(_PortraitRender_ProjMtx, 45.0f, 4.0f / 3.0f, 1.0f, 200.0f);
    GXSetProjection(_PortraitRender_ProjMtx, 0);
    VptGetMatrixStack();
    MatSetStack();
    MatPush();
    MatSetSlot(2, _PortraitRender_ProjMtx);
    MatLoadSlot(1);
    MatCatSlot(2);
    MatStoreSlot(6);
    MatPop();
}

void PortraitRenderDrawModels(PortraitJob_t *pObject)
{
    int mask;

    PortraitRenderSetCamera();
    TMRenderReset();
    GXColor white = {255, 255, 255, 255};
    mask = LLLightLoadSetTinted(2, 1.0f, 1.0f, 1.0f);
    GXSetChanMatColor(4, white);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 1, 0, 0, mask, 2, 2);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_FRONT);
    TMRenderSetBlendMode(1);
    ModelPacketDraw(0, &pObject->mUnknown620[0], 0);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
    TMRenderSetBlendMode(2);
    TMRenderSetZRange(0.0f, _PortraitRender_fZFar);
    ModelPacketDraw(0, &pObject->mUnknown620[1], 0);
    ModelPacketDraw(0, &pObject->mUnknown620[2], 0);
    PortraitRenderEnd2D();
}

/* Debug view of the capture: draws the 128x128 capture texture back over the capture
   block. No GameCube code: nothing calls it and SN's linker discarded it, leaving its
   constants at the end of this file's .rodata and _PortraitRender_TexObj, which
   PortraitRenderAllocCapture sets up over the capture buffer, without a reader.
   Counterpart: the Xbox prototype's viewport callback 0x1F57E0 (installed and removed
   through 0x1F5B27), which draws the portrait texture 0x620FD0 as one textured quad;
   here the quad is the capture block of PortraitRenderClearBackground and
   PortraitRenderCapture, with GX texture coordinates 0 to 1. The name is descriptive. */
void PortraitRenderDrawCapture(void)
{
    PortraitRenderBegin2D(1, 0, &_PortraitRender_TexObj, 1.0f);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 4);
    GXPosition3f32(256.0f, 160.0f, -1.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(384.0f, 160.0f, -1.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(256.0f, 288.0f, -1.0f);
    GXTexCoord2f32(0.0f, 1.0f);
    GXPosition3f32(384.0f, 288.0f, -1.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    PortraitRenderEnd2D();
}

void PortraitRenderInit(PortraitJob_t *pObject)
{
    PortraitRenderAllocCapture(&_PortraitRender_pCapture);
    PortraitRenderInitPoses(pObject);
    PortraitRenderBindMaterials(pObject);
    PortraitRenderInitDrawObjects(pObject);
}

void PortraitRenderShutdown(PortraitJob_t *pObject)
{
    PortraitRenderFreeDrawObjects(pObject);
    PortraitRenderFreeMaterials(pObject);
    PortraitRenderFreePoses(pObject);
    PortraitRenderFreeCapture(&_PortraitRender_pCapture);
}

void PortraitRenderDraw(PortraitJob_t *pObject)
{
    PortraitRenderPoseModels(pObject);
    PortraitRenderClearBackground();
    PortraitRenderDrawModels(pObject);
    PortraitRenderCapture(pObject);
    PortraitRenderAfterCapture();
    GlibClearZBuffer();
}

void PortraitRenderGetColor(unsigned char (*pColors)[4], int index, unsigned char *pR, unsigned char *pG,
                 unsigned char *pB, unsigned char *pA)
{
    unsigned char *pColor = pColors[index];

    *pR = pColor[3];
    *pG = pColor[2];
    *pB = pColor[1];
    *pA = pColor[0];
}

/* Converts up to 16 colours starting at start into RGB5A3 texels, padding the block of 16
   with zeros; returns the next output position. */
unsigned short *PortraitRenderPackColors(unsigned char (*pColors)[4], unsigned int count, unsigned int start,
                            unsigned short *pDst)
{
    unsigned int n = count - start;
    unsigned int i;
    unsigned short *pOut;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    unsigned short texel;

    if (n > 16) {
        n = 16;
    }
    pOut = pDst;
    for (i = 0; i < n; i++) {
        PortraitRenderGetColor(pColors, start + i, &r, &g, &b, &a);
        if (a > 0xDF) {
            texel = ((r & 0xF8) << 7) | ((g & 0xF8) << 2) | (b >> 3) | 0x8000;
        } else {
            texel = ((r & 0xF0) << 4) | (g & 0xF0) | (b >> 4) | ((a & 0xE0) << 7);
        }
        *pOut = texel;
        pOut++;
    }
    for (; i < 16; i++) {
        *pOut++ = 0;
    }
    return pOut;
}

void PortraitRenderPackPalette(unsigned char (*pColors)[4], unsigned short *pOut, unsigned int count)
{
    unsigned int blocks = (count + 15) >> 4;
    unsigned int i;

    for (i = 0; i < blocks; i++) {
        pOut = PortraitRenderPackColors(pColors, count, i * 16, pOut);
    }
}

void PortraitRenderQuantize(PortraitJob_t *pObject)
{
    void **ppImage = &_PortraitRender_pCapture;
    unsigned char (*pColors)[4];
    int count;

    pObject->mpUnknown1636->AddImage((unsigned int *)*ppImage, 128, 128);
    pColors = (unsigned char (*)[4])MemAllocMem(0x400, 0, 0);
    memset(pColors, 0, 0x400);
    pObject->mpUnknown1636->BuildPalette((unsigned int *)pColors, 0, 0);
    count = pObject->mpUnknown1636->GetLeafCount();
    memset(pObject->mpUnknown8, 0, 0x400);
    PortraitRenderPackPalette(pColors, (unsigned short *)pObject->mpUnknown8, count);
    MemFree(pColors);
    pObject->mpUnknown1636->MapImage((unsigned int *)*ppImage, 128, 128, (unsigned char *)pObject->mpUnknown4);
}
}
