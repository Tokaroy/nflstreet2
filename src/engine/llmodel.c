/* The GameCube model layer the game's renderers call: blend buffers re-blended for face shapes,
   skeleton and pose matrices, swap-part states, model levels of detail and the per-frame level
   budget, texture descriptors and material and render-pass binding, render packets and draw
   contexts, bounding-box projection, and model texture loading and copying. */

#include "engine/texfile.h"
#include "engine/llmodel.h"

#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>
#include <stddef.h>

/* The fill routine is declared with an unsigned long size, as src/engine/PJoyDrvr.c does: the
   type differs from GCC's built-in memset, so constant clears stay ordinary calls (no crclr). */
void *memcpy(void *dest, const void *src, size_t num);
void *memset(void *dest, int ch, unsigned long count);
int strcmp(const char *s1, const char *s2);

/* A blend buffer: the TM buffer the blended vertices go to, then the model blended into it. */
typedef struct ModelBlend_t {
    void *mpData;
    unsigned int mSize;
    char mUnknown8[8];
    char mModel[0x34];
} ModelBlend_t;

typedef struct ModelClusterModel_t {
    char mUnknown0[12];
    int *mpClusterDef;
    void *mpNodes;
} ModelClusterModel_t;

typedef struct ModelClusterObj_t {
    int mUnknown0;
    int mbLockedCache;
} ModelClusterObj_t;

/* Swap-part states: two dirty words, then one state byte per part (255 = none). */
typedef struct ModelSwapStates_t {
    unsigned int mDirty[2];
    unsigned char mState[64];
} ModelSwapStates_t;

typedef struct ModelSwapList_t {
    unsigned int mNumParts;
} ModelSwapList_t;

typedef struct ModelSwapModel_t {
    char mUnknown0[20];
    ModelSwapList_t *mpSwapList;
} ModelSwapModel_t;

/* A projected screen box: minimum x, y, z, then maximum x, y. */
typedef struct ModelScreenBox_t {
    float mMinX;
    float mMinY;
    float mMinZ;
    char mUnknown12[4];
    float mMaxX;
    float mMaxY;
    char mUnknown24[8];
} ModelScreenBox_t;

/* A registered model instance that the level budget rates and moves between levels. */
typedef struct ModelLodInstance_t {
    int mLevel;
    float mArea;
    float mDistance;
    float mClippedArea;
    float mDepth;
    unsigned int mClipFlags;
    ModelLodSet_t *mpLodSet;
    float *mpBBox;
    void *mpMatrix;
    void *mpUnknown36;
} ModelLodInstance_t;

typedef struct ModelTexLib_t {
    char mUnknown0[36];
    void *mpTexNode;
} ModelTexLib_t;

typedef struct ModelTexDesc_t {
    const char *mpName;
    char mUnknown4[16];
    void *mpTexNode;
    ModelTexLib_t *mpTexLib;
    void *mpData;
} ModelTexDesc_t;

typedef struct ModelMaterialEntry_t {
    char mUnknown0[8];
    short mUnknown8;
    char mUnknown10[2];
    const char *mpTexName;
    char mUnknown16[32];
} ModelMaterialEntry_t;

typedef struct ModelMaterialTable_t {
    int mCount;
    ModelMaterialEntry_t *mpEntries;
} ModelMaterialTable_t;

typedef struct ModelMaterialModel_t {
    char mUnknown0[24];
    ModelMaterialTable_t *mpMaterials;
} ModelMaterialModel_t;

typedef struct ModelMaterialList_t {
    unsigned int mCount;
} ModelMaterialList_t;

typedef struct ModelFloatArray_t {
    unsigned int mCount;
    float *mpValues;
    int mMode;
} ModelFloatArray_t;

/* 16-byte bone record of the skeleton ModelPoseBuildMatrices walks: position, then the parent index. */
typedef struct ModelPoseBone_t {
    float mPos[3];
    short mParent;
    short mUnknown14;
} ModelPoseBone_t;

typedef struct ModelPoseSkeleton_t {
    char mUnknown0[6];
    unsigned short mNumBones;
    char mUnknown8[8];
    ModelPoseBone_t mBones[1];
} ModelPoseSkeleton_t;

/* Pose block of ModelPoseBuildMatrices (AnimPose_t's +0x30 angle triples and +0x34 matrices). */
typedef struct ModelPose_t {
    char mUnknown0[48];
    short *mpAngles;
    Mtx44 *mpMatrices;
} ModelPose_t;

/* 0x90-byte draw context: the object matrix at +0x40, then three scale floats that start at 1. */
typedef struct ModelDrawContext_t {
    char mUnknown0[64];
    Mtx44 mMatrix;
    float mScale[3];
    char mUnknown140[4];
} ModelDrawContext_t;

/* A render packet: a model with its swap states, geometry list, cluster object, float array and
   material lists, and the dirty masks its setters raise. */
typedef struct ModelPacket_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    void *mpModel;
    int mUnknown16;
    ModelSwapStates_t mSwap;
    int mNumGeoms;
    short mGeoms[64];
    void *mpClusterObj;
    void *mpFloatArray;
    void *mpMaterialLists[2];
} ModelPacket_t;

typedef struct ModelTexChunkInfo_t {
    char mUnknown0[8];
    int mSize;
} ModelTexChunkInfo_t;

typedef struct ModelTexSet_t {
    char mUnknown0[40];
    void *mpData;
    void *mpMaterials;
} ModelTexSet_t;

typedef struct ModelTexOwner_t {
    char mUnknown0[88];
    ModelTexSet_t *mpTexSet;
} ModelTexOwner_t;

extern char _LLModel_szBase[];
extern char _LLModel_szOver[];
extern char _LLModel_szOnePass[];
extern char _LLModel_szTwoPass[];
extern const float _LLModel_fZero[];
extern const float _LLModel_fOne[];
static unsigned int _LLModel_auLodBudget[8] = {6, 14, 100, 100, 100, 100, 0, 0};
static ModelScreenBox_t _LLModel_ScreenBox = {-1.0f, -1.0f, 0.0f, {0}, 1.0f, 1.0f, {0}};
/* A second box, -1 and 1 in all four lanes. No code of this build reads it; NFL Street's GameCube
   build has the same 32 bytes right after its copy of _LLModel_ScreenBox, unreferenced there too. */
static float _LLModel_afUnusedBox[2][4] = {{-1.0f, -1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}};
static unsigned int _LLModel_auLodCount[8];
static void *_LLModel_apLodInstances[136];
static int _LLModel_nLodInstances = 0;
static void *_LLModel_pMaterialLib = 0;
static int _LLModel_iOnePassShader;
static int _LLModel_iTwoPassShader;

double fabs(double);

extern void MatPush(void);
extern void MatPushUnit(void);
extern void MatPop(void);
extern void MatCat(Mtx44 m);
extern void MatStore(Mtx44 m);
extern void MatLoadSlot(int a);
extern void *MemAllocMem(int size, int a, int b);
extern int MemFree(void *p);
extern int ResLoad(void *pData, int index, int a);
extern int ResCopyToBuffer(void *pArchive, int id, void *pDest);
extern int ResUnLoad(void *pData, int index);
extern int ResIsLoaded(void *pData, int index);
extern void LLTexCopyFlush(void *pDst, void *pSrc, unsigned int size);
extern void TMModelResRelocate(void *p);
extern void *TMModelResGetChunk(void *p, unsigned int tag, void *pOut);
extern void TMModelReset(void *p);
extern void TMModelClone(void *pDst, void *pSrc);
extern void TMModelBindModelRes(void *p, void *pData);
extern void TMModelRemapMaterials(void *p, void *pRef);
extern void TMModelRemapClusters(void *p, void *q);
extern void TMModelResetChannels(void *p);
extern void TMModelAllocChannels(void *p);
extern void TMModelFreeChannels(void *p);
extern void TMMaterialBindTextureClut(const char *pName, void *pTexture, void *pPalette);
extern void TMMaterialBindShader(int handle);
extern void TMMaterialListAlloc(void *p, int a);
extern void TMMaterialListFree(void *p);
extern void TMMaterialListSelect(void *p, int a);
extern void TMRenderBindModel(void *p);
extern void TMRenderBindClusterObj(void *p);
extern void TMRenderBindMaterialList(void *p);
extern void TMRenderGeomList(short *pValues, int count);
extern void TMRenderGeomListDirect(short *pValues, int count);
extern int TMShaderLibGetShader(const char *pName);
extern void TMTexLibLoad(void *p, int a);
extern void TMTexLibUnload(void *p);
extern void *TMTexLibGetTextureByTexNode(void *p);
extern void *TMTexLibGetClutByTexNode(void *p, int a);
extern void TMClusterObjInitObj(void *p);
extern void TMClusterObjAllocMatrices(ModelClusterObj_t *pJoints, int a);
extern void TMClusterObjSynthesizeMatrices(ModelClusterObj_t *pJoints, void *p, int *q, void *pPose);
extern void TMClusterObjSynthesizeMatricesSlerp(ModelClusterObj_t *pJoints, void *p, int *q, void *pPose, unsigned char *pFlags);
extern void TMTevSetTevOp(int a, int b, int c);
extern void TMClipProjection(int a);
extern void TMClipMatrix(int a);
extern void TMClipMatrixWorld(int a, void *p, void *q);
extern unsigned int TMClipBBox(void *p, void *q, int a);
extern int TMClipVertex(float *pNdc, float *pClip, float *pPos);
extern void TMBufferNew(void *p, int a, int b);
extern void TMBufferDelete(void *p);
extern void TMBufferReset(void *p);
/* FAKEMATCH: declared returning int (the src/engine/tmblend.c definition is void; the result is never used), which gives ModelBlendUpdate's argument move order. */
extern int TMBlendSetWeights(short *pValues, int count);
extern void TMBlendBegin(void *p);
extern void TMBlendEnd(void);
extern void TMBlendBindModel(void *p);
extern void TMBlendGeomAll(void);
extern int TMSwapGetGeomRefs(ModelSwapList_t *pList, short *pOut, unsigned int index, int value);
extern void LLCacheLockedEnable(void);
extern void _MathSinCos16(int angle, void *pTable, float *pSin, float *pCos);
extern float _Math_Taylor[];

void ModelBlendInit(ModelBlend_t *pBlock, void *pSource, int a);
void ModelBlendFree(ModelBlend_t *pBlock);
void ModelBlendUpdate(ModelBlend_t *pBlock, short *pValues, int count);
void ModelClusterBuildMatrices(ModelClusterModel_t *pModel, ModelClusterObj_t *pJoints, void *pPose, unsigned int mask);
void ModelClusterBuildMatricesSlerp(ModelClusterModel_t *pModel, ModelClusterObj_t *pJoints, void *pPose, unsigned int mask, unsigned char *pFlags);
void ModelClusterInit(void *pJoints, int a, int b);
void ModelClusterFree(void *pJoints);
void ModelClusterSetSkeleton(void *pJoints, void *pSkeleton);
void ModelClusterBeginPose(void);
int ModelSwapBuildGeomList(short *pOut, ModelSwapModel_t *pModel, ModelSwapStates_t *pValues);
void ModelSwapReset(ModelSwapStates_t *pValues);
void ModelSwapSetState(void *p, int index, int value);
void ModelLodBindData(ModelLod_t *pLod, void *pData, void *p);
void ModelLodLoadRes(ModelLodSet_t *pObject, ModelLod_t *pLods, const char *pName, int a, void *pData, void *p);
void ModelLodLoad(ModelLodSet_t *pObject, ModelLod_t *pLods, const char *pName, int a, void *pArchive, AnimSkeleton_t *pSkeleton, void **ppData, int load);
void ModelLodUnload(ModelLodSet_t *pObject);
float ModelBoxArea(ModelScreenBox_t *pBox);
void ModelBoxClip(ModelScreenBox_t *pBox);
int ModelLodSelectBySize(ModelLodSet_t *pObject, float value);
int ModelLodSelectByBox(ModelLodSet_t *pObject, void *pBox);
ModelLodModel_t *ModelLodGetModel(ModelLodSet_t *pObject, int index);
void ModelLodInstancesInit(void);
void ModelLodInstancesShutdown(void);
void ModelLodAddInstance(void *p);
void ModelLodRemoveInstance(void *p);
void ModelLodRateInstance(ModelLodInstance_t *p, unsigned int *pCounts, ModelScreenBox_t *pClip);
int ModelLodDemoteInstance(ModelLodInstance_t **ppList, unsigned int count, int key);
void ModelSetMaterialLib(void *p);
void ModelLodSetBudgets(void *pSource, int count);
ModelTexDesc_t *ModelTexDescFind(ModelTexDesc_t *pDescs, const char *pName);
void ModelTexDescBindModel(ModelMaterialList_t *pObject, ModelMaterialModel_t *pModel, ModelTexDesc_t *pDescs);
void ModelMaterialBindTexture(void *p, int a, int b, ModelTexDesc_t *pA, ModelTexDesc_t *pB, int c);
void ModelTexDescLoad(void *pData, ModelTexDesc_t *pDesc, int a, int b);
void ModelTexDescUnload(ModelTexDesc_t *pDesc);
void ModelMaterialListAlloc(void *p, int a);
void ModelMaterialListFree(void *p);
void ModelPassShadersInit(int a);
void ModelPassShadersClear(void);
void ModelFloatArrayFree(ModelFloatArray_t *pArray);
void ModelFloatArraySetMode(ModelFloatArray_t *pArray, int value);
void ModelPacketSetDirty(ModelPacket_t *pPart, int mask);
void ModelPacketInit(ModelPacket_t *pPart, int a);
void ModelPacketFree(ModelPacket_t *pPart);
void ModelPacketSetModel(ModelPacket_t *pPart, void *pRecord);
void ModelPacketSetBlendModel(ModelPacket_t *pPart, ModelBlend_t *pBlock);
void ModelDrawContextInit(void *p);
void ModelDrawContextBegin(void *p);
void ModelDrawContextSetMatrix(ModelDrawContext_t *pObject, Mtx44 a, Mtx44 b);
int ModelDrawContextFinish(void *p);
void ModelPacketUpdateGeomList(ModelPacket_t *pPart);
void ModelPacketDraw(int a, ModelPacket_t *pPart, int mode);
void ModelPacketSetClusterObj(ModelPacket_t *pPart, void *p);
void ModelPacketSetFloatArray(ModelPacket_t *pPart, void *p);
void ModelPacketSetMaterialList(ModelPacket_t *pPart, int index, void *p);
void ModelClipBBox(void *pIn, void *pOut);
unsigned int ModelProjectBBox(float *pBox, void *m, void *p, void *q);
void ModelPacketSetMode(void *p, int a);
void ModelDrawContextSetMode(void *p, int a);
void ModelDrawContextSetClipFlags(void *p, unsigned int a);
void ModelTexLoad(int a, ModelTexSet_t *pSprite, const char *pName, int b);
void ModelTexLoadEx(int a, ModelTexSet_t *pSprite, int c, int d, const char *pName, int e);
void ModelTexUnload(ModelTexSet_t *pSprite, int keep);
void ModelTexCopyImage(ModelTexOwner_t *pHolder, int index, void *pData, unsigned char sourceIndex);
void ModelTexCopyPalette(ModelTexSet_t *pSprite, int index, void *pData, unsigned char sourceIndex, int offset);

void ModelBlendInit(ModelBlend_t *pBlock, void *pSource, int a)
{
    TMBufferNew(pBlock, a, 32);
    if (pSource != 0) {
        TMModelClone(pBlock->mModel, pSource);
        TMModelAllocChannels(pBlock->mModel);
    } else {
        TMModelReset(pBlock->mModel);
    }
}

void ModelBlendFree(ModelBlend_t *pBlock)
{
    TMModelFreeChannels(pBlock->mModel);
    TMBufferDelete(pBlock);
}

/* Re-blends the block's model geometry with the given blend weights and flushes it for the GPU. */
void ModelBlendUpdate(ModelBlend_t *pBlock, short *pValues, int count)
{
    TMModelResetChannels(pBlock->mModel);
    TMBufferReset(pBlock);
    TMBlendBegin(pBlock);
    TMBlendBindModel(pBlock->mModel);
    TMBlendSetWeights(pValues, count);
    TMBlendGeomAll();
    TMBlendEnd();
    DCFlushRange(pBlock->mpData, pBlock->mSize);
}

void ModelClusterBuildMatrices(ModelClusterModel_t *pModel, ModelClusterObj_t *pJoints, void *pPose, unsigned int mask)
{
    int *pSkeleton;
    void *pBones;

    if (pModel != 0) {
        pSkeleton = pModel->mpClusterDef;
        pBones = pModel->mpNodes;
        if (pSkeleton != 0 && pBones != 0) {
            if (pJoints->mbLockedCache != 0) {
                LLCacheLockedEnable();
            }
            TMClusterObjAllocMatrices(pJoints, pSkeleton[1]);
            TMClusterObjSynthesizeMatrices(pJoints, pBones, pSkeleton, pPose);
        }
    }
}

void ModelClusterBuildMatricesSlerp(ModelClusterModel_t *pModel, ModelClusterObj_t *pJoints, void *pPose, unsigned int mask,
                 unsigned char *pFlags)
{
    int *pSkeleton;
    void *pBones;

    if (pModel != 0) {
        pSkeleton = pModel->mpClusterDef;
        pBones = pModel->mpNodes;
        if (pSkeleton != 0 && pBones != 0) {
            if (pJoints->mbLockedCache != 0) {
                LLCacheLockedEnable();
            }
            TMClusterObjAllocMatrices(pJoints, pSkeleton[1]);
            TMClusterObjSynthesizeMatricesSlerp(pJoints, pBones, pSkeleton, pPose, pFlags);
        }
    }
}

/* Builds the local matrix of one bone from its three angles and position and
   concatenates it with the parent's matrix (as in src/engine/tmclusterobj.c). */
static inline void _ModelBuildBoneMatrix(ModelPoseBone_t *pBone, int rz, int ry, int rx, Mtx44 *pParent,
                                         Mtx44 *pOut)
{
    float sx, cx, sy, cy, sz, cz;
    float sxsy, cxsy;
    Mtx44 mtx;

    _MathSinCos16(rx, _Math_Taylor, &sx, &cx);
    _MathSinCos16(ry, _Math_Taylor, &sy, &cy);
    _MathSinCos16(rz, _Math_Taylor, &sz, &cz);
    cxsy = cx * sy;
    sxsy = sx * sy;
    mtx[0][3] = pBone->mPos[0];
    mtx[1][3] = pBone->mPos[1];
    mtx[2][3] = pBone->mPos[2];
    mtx[0][0] = cz * cy;
    mtx[1][0] = sz * cy;
    mtx[2][0] = -sy;
    mtx[0][1] = -sz * cx + cz * sxsy;
    mtx[1][1] = cz * cx + sz * sxsy;
    mtx[2][1] = cy * sx;
    mtx[0][2] = sz * sx + cz * cxsy;
    mtx[1][2] = -cz * sx + sz * cxsy;
    mtx[2][2] = cy * cx;
    PSMTXConcat(*pParent, mtx, *pOut);
}

/* Builds every bone matrix of pPose under the current matrix, into the locked-cache buffer
   pCache when given (then copied to the pose's matrices) or into the pose's matrices. */
void ModelPoseBuildMatrices(ModelPose_t *pPose, ModelPoseSkeleton_t *pSkeleton, Mtx44 *pCache)
{
    Mtx44 *pMatrices = pCache ? pCache : pPose->mpMatrices;
    short *pAngles = pPose->mpAngles;
    Mtx44 root;
    ModelPoseBone_t *pBone;
    short *pRot;
    unsigned int i;

    if (pCache != 0) {
        LLCacheLockedEnable();
        if (LCQueueLength() != 0) {
            LCQueueWait(0);
        }
    }
    MatStore(root);
    pBone = pSkeleton->mBones;
    pRot = pAngles;
    _ModelBuildBoneMatrix(pBone, pRot[2], pRot[1], pRot[0], &root, pMatrices);
    for (i = 1; i < pSkeleton->mNumBones; i++) {
        int parent;

        pBone = &pSkeleton->mBones[i];
        pRot = &pAngles[i * 3];
        parent = pBone->mParent;
        _ModelBuildBoneMatrix(pBone, pRot[2], pRot[1], pRot[0], &pMatrices[parent], &pMatrices[i]);
    }
    if (pCache != 0) {
        DCFlushRange(pPose->mpMatrices, i * sizeof(Mtx44));
        LCStoreData(pPose->mpMatrices, pCache, i * sizeof(Mtx44));
    } else {
        DCStoreRange(pMatrices, i * sizeof(Mtx44));
    }
}

void ModelClusterInit(void *pJoints, int a, int b)
{
    TMClusterObjInitObj(pJoints);
}

void ModelClusterFree(void *pJoints)
{
}

void ModelClusterSetSkeleton(void *pJoints, void *pSkeleton)
{
}

void ModelClusterBeginPose(void)
{
}

int ModelSwapBuildGeomList(short *pOut, ModelSwapModel_t *pModel, ModelSwapStates_t *pValues)
{
    int total = 0;
    ModelSwapList_t *pList;
    unsigned int count;
    unsigned int i;

    if (pModel != 0) {
        pList = pModel->mpSwapList;
        count = 0;
        if (pList != 0) {
            count = pList->mNumParts;
        }
        if (count >= 64) {
            count = 64;
        }
        for (i = 0; i < count; i++) {
            if (pValues->mState[i] != 255) {
                total += TMSwapGetGeomRefs(pList, &pOut[total], i, pValues->mState[i]);
            }
        }
    }
    return total;
}

void ModelSwapReset(ModelSwapStates_t *pValues)
{
    unsigned int i;

    for (i = 0; i < 64; i++) {
        pValues->mState[i] = 255;
        pValues->mDirty[i >> 5] |= 1 << (i & 3);
    }
}

void ModelSwapSetState(void *p, int index, int value)
{
    ModelSwapStates_t *pValues = p;

    if (pValues->mState[index] != value) {
        pValues->mState[index] = value;
        pValues->mDirty[(unsigned int)index >> 5] |= 1 << (index & 3);
    }
}

void ModelLodBindData(ModelLod_t *pLod, void *pData, void *p)
{
    ModelLodModel_t *pRecord = &pLod->mUnknown1C;

    pLod->mpUnknown18 = pData;
    TMModelReset(pRecord);
    pLod->mpUnknown10 = pRecord;
    TMModelResRelocate(pLod->mpUnknown18);
    TMModelBindModelRes(pRecord, pLod->mpUnknown18);
    TMModelRemapMaterials(pRecord, _LLModel_pMaterialLib);
    if (p != 0) {
        TMModelRemapClusters(pRecord, p);
    }
}

void ModelLodLoadRes(ModelLodSet_t *pObject, ModelLod_t *pLods, const char *pName, int a, void *pData,
                 void *p)
{
    int fresh = 1;

    pObject->mUnknownC = 0;
    pObject->mpUnknown0 = pName;
    pObject->mUnknown4 = a;
    pObject->mpUnknown10 = pLods;
    pObject->mpUnknown8 = pData;
    for (; pLods->mId != 0xFFFF; pLods++) {
        if (pLods->mId != 0) {
            if (ResIsLoaded(pData, pLods->mId) != 0) {
                fresh = 0;
            }
            pLods->mpUnknown18 = (void *)ResLoad(pData, pLods->mId, 1);
            TMModelReset(&pLods->mUnknown1C);
            pLods->mpUnknown10 = &pLods->mUnknown1C;
            if (pLods->mpUnknown18 != 0) {
                TMModelResRelocate(pLods->mpUnknown18);
                TMModelBindModelRes(&pLods->mUnknown1C, pLods->mpUnknown18);
                if (_LLModel_pMaterialLib != 0) {
                    if (fresh) {
                        TMModelRemapMaterials(&pLods->mUnknown1C, _LLModel_pMaterialLib);
                    } else {
                        pLods->mUnknown1C.mpUnknown18 = _LLModel_pMaterialLib;
                    }
                }
                if (p != 0) {
                    TMModelRemapClusters(&pLods->mUnknown1C, p);
                }
            }
        } else {
            TMModelReset(&pLods->mUnknown1C);
            pLods->mpUnknown10 = 0;
        }
        pObject->mUnknownC++;
    }
}

void ModelLodLoad(ModelLodSet_t *pObject, ModelLod_t *pLods, const char *pName, int a, void *pArchive,
                 AnimSkeleton_t *pSkeleton, void **ppData, int load)
{
    int n = 0;

    pObject->mUnknownC = 0;
    pObject->mpUnknown0 = pName;
    pObject->mUnknown4 = a;
    pObject->mpUnknown10 = pLods;
    pObject->mpUnknown8 = pArchive;
    for (; pLods->mId != 0xFFFF; pLods++) {
        if (pLods->mId != 0) {
            if (load != 0) {
                ResCopyToBuffer(pArchive, pLods->mId, ppData[n]);
            }
            pLods->mpUnknown18 = ppData[n];
            TMModelReset(&pLods->mUnknown1C);
            pLods->mpUnknown10 = &pLods->mUnknown1C;
            if (pLods->mpUnknown18 != 0) {
                TMModelResRelocate(pLods->mpUnknown18);
                TMModelBindModelRes(&pLods->mUnknown1C, pLods->mpUnknown18);
                if (_LLModel_pMaterialLib != 0) {
                    TMModelRemapMaterials(&pLods->mUnknown1C, _LLModel_pMaterialLib);
                }
                if (pSkeleton != 0) {
                    TMModelRemapClusters(&pLods->mUnknown1C, pSkeleton);
                }
            }
            n++;
        } else {
            pLods->mpUnknown10 = 0;
        }
        pObject->mUnknownC++;
    }
}

void ModelLodUnload(ModelLodSet_t *pObject)
{
    unsigned int count = pObject->mUnknownC;
    ModelLod_t *pLods = pObject->mpUnknown10;
    unsigned int i;

    for (i = 0; i < count; i++) {
        ModelLod_t *pLod = &pLods[i];

        if (pLod->mId != 0) {
            ResUnLoad(pObject->mpUnknown8, pLod->mId);
            pLod->mpUnknown18 = 0;
            pLod->mpUnknown10 = 0;
            if (pLod->mUnknown1C.mUnknown1C != 0) {
                TMModelFreeChannels(&pLods[i].mUnknown1C);
            }
            TMModelReset(&pLod->mUnknown1C);
        }
    }
    pObject->mpUnknown10 = 0;
    pObject->mUnknownC = 0;
}

float ModelBoxArea(ModelScreenBox_t *pBox)
{
    return fabs((pBox->mMaxX - pBox->mMinX) * (pBox->mMaxY - pBox->mMinY));
}

void ModelBoxClip(ModelScreenBox_t *pBox)
{
}

int ModelLodSelectBySize(ModelLodSet_t *pObject, float value)
{
    int count = pObject->mUnknownC;
    ModelLod_t *pLods = pObject->mpUnknown10;
    int i;

    for (i = 0; i < count; i++) {
        if (pLods[i].mpUnknown10 != 0 && value > pLods[i].mUnknown0) {
            break;
        }
    }
    while (i > 0 && pLods[i].mId == 0xFFFF) {
        i--;
    }
    return i;
}

int ModelLodSelectByBox(ModelLodSet_t *pObject, void *pBox)
{
    return ModelLodSelectBySize(pObject, ModelBoxArea(pBox));
}

ModelLodModel_t *ModelLodGetModel(ModelLodSet_t *pObject, int index)
{
    ModelLodModel_t *pRecord = 0;

    if (index >= 0 && index < pObject->mUnknownC) {
        pRecord = &pObject->mpUnknown10[index].mUnknown1C;
    }
    return pRecord;
}

void ModelLodInstancesInit(void)
{
    _LLModel_nLodInstances = 0;
}

void ModelLodInstancesShutdown(void)
{
    _LLModel_nLodInstances = 0;
}

void ModelLodAddInstance(void *p)
{
    _LLModel_apLodInstances[_LLModel_nLodInstances++] = p;
}

void ModelLodRemoveInstance(void *p)
{
    unsigned int i;

    for (i = 0; i < _LLModel_nLodInstances; i++) {
        void *pEntry = _LLModel_apLodInstances[i];

        if (pEntry == p) {
            _LLModel_nLodInstances--;
            _LLModel_apLodInstances[i] = _LLModel_apLodInstances[_LLModel_nLodInstances];
            _LLModel_apLodInstances[_LLModel_nLodInstances] = pEntry;
            break;
        }
    }
}

void ModelLodRateInstance(ModelLodInstance_t *p, unsigned int *pCounts, ModelScreenBox_t *pClip)
{
    ModelScreenBox_t box;
    float ndc[3];

    p->mArea = 0.0f;
    p->mClippedArea = 0.0f;
    if (p->mpBBox != 0 && p->mpMatrix != 0) {
        p->mClipFlags = ModelProjectBBox(p->mpBBox, p->mpMatrix, p->mpUnknown36, &box);
        TMClipVertex(ndc, 0, 0);
        p->mDepth = ndc[2];
        if (pClip != 0
            && (box.mMinX > pClip->mMaxX || box.mMaxX < pClip->mMinX
                || box.mMinY > pClip->mMaxY || box.mMaxY < pClip->mMinY)) {
            p->mClipFlags |= 0x3F;
        }
        if ((p->mClipFlags & 0x3F) == 0) {
            p->mArea = ModelBoxArea(&box);
            ModelBoxClip(&box);
            p->mClippedArea = ModelBoxArea(&box);
        } else {
            p->mArea = 0.0f;
        }
        p->mDistance = -box.mMinZ;
    }
    if (p->mpLodSet != 0) {
        p->mLevel = ModelLodSelectBySize(p->mpLodSet, p->mArea);
        pCounts[p->mLevel]++;
    }
}

int ModelLodDemoteInstance(ModelLodInstance_t **ppList, unsigned int count, int key)
{
    unsigned int i;
    int best = -1;
    float bestValue = 10000.0f;

    for (i = 0; i < count; i++) {
        ModelLodInstance_t *p = ppList[i];

        if (p->mpLodSet != 0 && p->mLevel == key && p->mArea < bestValue) {
            bestValue = p->mArea;
            best = i;
        }
    }
    if (best >= 0) {
        ppList[best]->mLevel++;
        return 1;
    }
    return 0;
}

/* Rates every registered instance (clipped to the screen box when mode is 1), then moves
   instances down one detail level while a level holds more than its budget plus what the
   level above left unused. */
void ModelLodBalance(int mode)
{
    ModelScreenBox_t *pClip;
    unsigned int i;
    unsigned int level;

    if (mode == 1) {
        pClip = &_LLModel_ScreenBox;
    } else {
        pClip = 0;
    }
    memset(_LLModel_auLodCount, 0, sizeof(_LLModel_auLodCount));
    for (i = 0; i < _LLModel_nLodInstances; i++) {
        ModelLodRateInstance(_LLModel_apLodInstances[i], _LLModel_auLodCount, pClip);
    }
    for (level = 0; level <= 6; level++) {
        if (level == 0) {
            if (_LLModel_auLodCount[level] > _LLModel_auLodBudget[level]) {
                do {
                    if (!ModelLodDemoteInstance((ModelLodInstance_t **)_LLModel_apLodInstances, _LLModel_nLodInstances, level)) {
                        break;
                    }
                    _LLModel_auLodCount[level]--;
                    _LLModel_auLodCount[level + 1]++;
                } while (_LLModel_auLodCount[level] > _LLModel_auLodBudget[level]);
            }
        } else {
            while (_LLModel_auLodCount[level] > _LLModel_auLodBudget[level]
                                             + (_LLModel_auLodBudget[level - 1] - _LLModel_auLodCount[level - 1])) {
                if (!ModelLodDemoteInstance((ModelLodInstance_t **)_LLModel_apLodInstances, _LLModel_nLodInstances, level)) {
                    break;
                }
                _LLModel_auLodCount[level]--;
                _LLModel_auLodCount[level + 1]++;
            }
        }
    }
}

void ModelSetMaterialLib(void *p)
{
    _LLModel_pMaterialLib = p;
}

void ModelLodSetBudgets(void *pSource, int count)
{
    memcpy(_LLModel_auLodBudget, pSource, count * 4);
}

ModelTexDesc_t *ModelTexDescFind(ModelTexDesc_t *pDescs, const char *pName)
{
    for (; pDescs->mpName != 0; pDescs++) {
        if (strcmp(pDescs->mpName, pName) == 0) {
            return pDescs;
        }
    }
    return 0;
}

void ModelTexDescBindModel(ModelMaterialList_t *pObject, ModelMaterialModel_t *pModel, ModelTexDesc_t *pDescs)
{
    ModelMaterialTable_t *pList = pModel->mpMaterials;
    int count;
    int i;

    if (pList != 0) {
        count = pList->mCount;
        if (count > pObject->mCount) {
            count = pObject->mCount;
        }
        for (i = 0; i < count; i++) {
            ModelMaterialEntry_t *pEntry = &pList->mpEntries[i];

            if (pEntry != 0 && pEntry->mUnknown8 > 0) {
                ModelTexDesc_t *pDesc = ModelTexDescFind(pDescs, pEntry->mpTexName);

                if (pDesc != 0) {
                    ModelMaterialBindTexture(pObject, i, 0, pDesc, pDesc, 0);
                    ModelMaterialBindTexture(pObject, i, 1, 0, 0, 0);
                }
            }
        }
    }
}

void ModelMaterialBindTexture(void *p, int a, int b, ModelTexDesc_t *pA, ModelTexDesc_t *pB, int c)
{
    void *pTexture = 0;
    void *pPalette = 0;

    if (pA != 0) {
        pTexture = TMTexLibGetTextureByTexNode(pA->mpTexNode);
    }
    if (pB != 0) {
        pPalette = TMTexLibGetClutByTexNode(pB->mpTexNode, c);
    }
    TMMaterialListSelect(p, a);
    if (b == 0) {
        TMMaterialBindTextureClut(_LLModel_szBase, pTexture, pPalette);
    } else if (pTexture != 0) {
        TMMaterialBindShader(_LLModel_iTwoPassShader);
        TMMaterialBindTextureClut(_LLModel_szOver, pTexture, pPalette);
    } else {
        TMMaterialBindShader(_LLModel_iOnePassShader);
    }
}

void ModelTexDescLoad(void *pData, ModelTexDesc_t *pDesc, int a, int b)
{
    pDesc->mpData = pData;
    pDesc->mpTexLib = MemAllocMem(40, 0, 0);
    TMTexLibLoad(pDesc->mpTexLib, (int)pDesc->mpData);
    pDesc->mpTexNode = pDesc->mpTexLib->mpTexNode;
}

void ModelTexDescUnload(ModelTexDesc_t *pDesc)
{
    if (pDesc->mpTexLib != 0) {
        TMTexLibUnload(pDesc->mpTexLib);
        MemFree(pDesc->mpTexLib);
        pDesc->mpTexLib = 0;
    }
}

void ModelMaterialListAlloc(void *p, int a)
{
    TMMaterialListAlloc(p, a);
}

void ModelMaterialListFree(void *p)
{
    TMMaterialListFree(p);
}

void ModelPassShadersInit(int a)
{
    _LLModel_iOnePassShader = TMShaderLibGetShader(_LLModel_szOnePass);
    _LLModel_iTwoPassShader = TMShaderLibGetShader(_LLModel_szTwoPass);
}

void ModelPassShadersClear(void)
{
    /* FAKEMATCH: the volatile store keeps the address in r9 (addi r9,r13 / stw 0(r9)). */
    *(volatile int *)&_LLModel_iTwoPassShader = 0;
    _LLModel_iOnePassShader = 0;
}

/* Allocates count zeroed floats for pArray. */
void ModelFloatArrayAlloc(ModelFloatArray_t *pArray, unsigned int count)
{
    unsigned int i;

    pArray->mCount = count;
    pArray->mpValues = MemAllocMem(count * sizeof(float), 0, 0);
    for (i = 0; i < pArray->mCount; i++) {
        pArray->mpValues[i] = _LLModel_fZero[0];
    }
}

void ModelFloatArrayFree(ModelFloatArray_t *pArray)
{
    MemFree(pArray->mpValues);
}

void ModelFloatArraySetMode(ModelFloatArray_t *pArray, int value)
{
    if (pArray->mMode != value) {
        pArray->mMode = value;
    }
}

/* Clears the 0x90-byte block and sets its three scale floats +0x80..+0x88 to 1. */
void ModelDrawContextReset(ModelDrawContext_t *pBlock)
{
    memset(pBlock, 0, sizeof(ModelDrawContext_t));
    pBlock->mScale[0] = _LLModel_fOne[0];
    pBlock->mScale[1] = _LLModel_fOne[0];
    pBlock->mScale[2] = _LLModel_fOne[0];
}

void ModelPacketSetDirty(ModelPacket_t *pPart, int mask)
{
    pPart->mUnknown4 |= mask;
    pPart->mUnknown8 |= mask;
}

void ModelPacketInit(ModelPacket_t *pPart, int a)
{
    pPart->mUnknown0 = 1;
    pPart->mpModel = 0;
    pPart->mUnknown16 = 0;
    pPart->mpMaterialLists[0] = 0;
    pPart->mpMaterialLists[1] = 0;
    pPart->mpClusterObj = 0;
    pPart->mpFloatArray = 0;
    ModelSwapReset(&pPart->mSwap);
    ModelPacketSetDirty(pPart, 0x411);
}

void ModelPacketFree(ModelPacket_t *pPart)
{
}

void ModelPacketSetModel(ModelPacket_t *pPart, void *pRecord)
{
    if (pPart->mpModel != pRecord) {
        pPart->mpModel = pRecord;
        pPart->mSwap.mDirty[0] = -1;
        pPart->mSwap.mDirty[1] = -1;
        ModelPacketSetDirty(pPart, 0x411);
    }
}

void ModelPacketSetBlendModel(ModelPacket_t *pPart, ModelBlend_t *pBlock)
{
    ModelPacketSetModel(pPart, pBlock->mModel);
}

void ModelDrawContextInit(void *p)
{
    ModelDrawContextReset(p);
}

void ModelDrawContextBegin(void *p)
{
}

void ModelDrawContextSetMatrix(ModelDrawContext_t *pObject, Mtx44 a, Mtx44 b)
{
    MatPush();
    if (b != 0) {
        MatCat(b);
    }
    if (a != 0) {
        MatCat(a);
    }
    MatStore(pObject->mMatrix);
    MatPop();
}

int ModelDrawContextFinish(void *p)
{
    return 0;
}

void ModelPacketUpdateGeomList(ModelPacket_t *pPart)
{
    if (pPart->mpModel != 0 && (pPart->mSwap.mDirty[0] | pPart->mSwap.mDirty[1]) != 0) {
        pPart->mNumGeoms = ModelSwapBuildGeomList(pPart->mGeoms, pPart->mpModel, &pPart->mSwap);
        ModelPacketSetDirty(pPart, 1);
        pPart->mSwap.mDirty[0] = 0;
        pPart->mSwap.mDirty[1] = 0;
    }
}

void ModelPacketDraw(int a, ModelPacket_t *pPart, int mode)
{
    ModelPacketUpdateGeomList(pPart);
    TMRenderBindModel(pPart->mpModel);
    TMRenderBindMaterialList(pPart->mpMaterialLists[0]);
    TMRenderBindClusterObj(pPart->mpClusterObj);
    switch (mode) {
    case 0:
        TMRenderGeomList(pPart->mGeoms, pPart->mNumGeoms);
        break;
    case 1:
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        TMTevSetTevOp(0, 0, 1);
        TMRenderGeomListDirect(pPart->mGeoms, pPart->mNumGeoms);
        break;
    }
}

void ModelPacketSetClusterObj(ModelPacket_t *pPart, void *p)
{
    pPart->mpClusterObj = p;
}

void ModelPacketSetFloatArray(ModelPacket_t *pPart, void *p)
{
    if (p != pPart->mpFloatArray) {
        ModelPacketSetDirty(pPart, 1);
        pPart->mpFloatArray = p;
    }
}

void ModelPacketSetMaterialList(ModelPacket_t *pPart, int index, void *p)
{
    pPart->mpMaterialLists[index] = p;
}

void ModelClipBBox(void *pIn, void *pOut)
{
    TMClipProjection(0);
    TMClipMatrix(0);
    TMClipBBox(pIn, pOut, 0);
}

unsigned int ModelProjectBBox(float *pBox, void *m, void *p, void *q)
{
    unsigned int result;

    MatPushUnit();
    MatLoadSlot(3);
    TMClipProjection(0);
    TMClipMatrixWorld(0, p, m);
    result = TMClipBBox(pBox, q, 0);
    MatPop();
    return result;
}

void ModelPacketSetMode(void *p, int a)
{
}

void ModelDrawContextSetMode(void *p, int a)
{
}

void ModelDrawContextSetClipFlags(void *p, unsigned int a)
{
}

void ModelTexLoad(int a, ModelTexSet_t *pSprite, const char *pName, int b)
{
    ModelTexLoadEx(a, pSprite, 0, 0, pName, b);
}

void ModelTexLoadEx(int a, ModelTexSet_t *pSprite, int c, int d, const char *pName, int e)
{
    ModelTexChunkInfo_t *pHeader;
    void *pText = TMModelResGetChunk((void *)a, 0x54657874, &pHeader);

    if (pText != 0) {
        if (e == 0) {
            pSprite->mpData = MemAllocMem(pHeader->mSize, 0, 0);
            LLTexCopyFlush(pSprite->mpData, pText, pHeader->mSize);
        } else {
            pSprite->mpData = pText;
        }
        TMTexLibLoad(pSprite, (int)pSprite->mpData);
    }
    pSprite->mpMaterials = TMModelResGetChunk((void *)a, 0x4D61746C, 0);
}

void ModelTexUnload(ModelTexSet_t *pSprite, int keep)
{
    if (pSprite->mpData != 0) {
        TMTexLibUnload(pSprite);
        if (keep == 0) {
            MemFree(pSprite->mpData);
        }
    }
}

void ModelTexCopyImage(ModelTexOwner_t *pHolder, int index, void *pData, unsigned char sourceIndex)
{
    ModelTexSet_t *pSprite = pHolder->mpTexSet;
    TexFileMaterial_t *pDst;
    TexFileMaterial_t *pSrc;
    TexFileImage_t *pDstImage;
    TexFileImage_t *pSrcImage;

    TexMipmapRelocate(pData);
    pDst = TexGetMaterialByIndex(pSprite->mpData, index);
    pSrc = TexGetMaterialByIndex(pData, sourceIndex);
    pDstImage = TexGetTextureByIndex(pSprite->mpData, pDst->mUnknown4);
    pSrcImage = TexGetTextureByIndex(pData, pSrc->mUnknown4);
    LLTexCopyFlush(pDstImage->mpUnknownC, pSrcImage->mpUnknownC, pDstImage->mUnknown8);
}

void ModelTexCopyPalette(ModelTexSet_t *pSprite, int index, void *pData, unsigned char sourceIndex, int offset)
{
    TexFileMaterial_t *pDst;
    TexFileMaterial_t *pSrc;
    TexFilePalette_t *pDstImage;
    TexFilePalette_t *pSrcImage;

    TexMipmapRelocate(pData);
    pDst = TexGetMaterialByIndex(pSprite->mpData, index);
    pSrc = TexGetMaterialByIndex(pData, sourceIndex);
    pDstImage = TexGetPaletteByIndex(pSprite->mpData, pDst->mUnknown8 + offset);
    pSrcImage = TexGetPaletteByIndex(pData, pSrc->mUnknown8 + offset);
    LLTexCopyFlush(pDstImage->mpUnknown8, pSrcImage->mpUnknown8, pDstImage->mUnknown4);
}
