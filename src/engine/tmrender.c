/* TM renderer state: start and end of each frame and viewport, the default GX pipeline, and
   binding of models, shaders, textures with their palettes, materials, blend and depth modes. */

#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/gx/GXGet.h>
#include "engine/tmlib.h"
#include "engine/MemAlloc.h"

/* The render state: the bound geometry, cluster object, materials, viewport and hooks. */
TMRenderState_t TMRender_State;

/* Set by TMRenderInit and cleared by TMRenderShutdown. */
static unsigned char _TMRender_bInitialized = 0;

/* The texture bound when a material names none. */
static TMTexture_t *_TMRender_pDefaultTexture = 0;

/* The texture transform bound to each of the four texture coordinates (-2: none yet). */
static int _TMRender_TexXFormIdx[4] = { -2, -2, -2, -2 };

/* The palette data of the 32-bit indirect palettes and whether they are enabled. */
static void *_TMRender_pRemapClutData16 = 0;
static void *_TMRender_pRemapClutData256 = 0;
static unsigned char _TMRender_b32BitIndirectClutsEnabled = 0;

/* The null texture and the palettes of the 4-bit and 8-bit indirect textures. */
static TMTexture_t _TMRender_NullTexture;
static TMClut_t _TMRender_RemapClut16;
static TMClut_t _TMRender_RemapClut256;

void TMRenderDisable32BitIndirectCluts(void)
{
    if (_TMRender_b32BitIndirectClutsEnabled) {
        MemFree(_TMRender_pRemapClutData16);
        _TMRender_pRemapClutData16 = 0;
        MemFree(_TMRender_pRemapClutData256);
        _TMRender_pRemapClutData256 = 0;
        _TMRender_b32BitIndirectClutsEnabled = 0;
    }
}

void TMRenderInit(void)
{
    TMTextureMakeNullTexture(&_TMRender_NullTexture);
    TMRenderSetDefaultTexture(&_TMRender_NullTexture);
    TMRenderReset();
    _TMRender_bInitialized = 1;
}

void TMRenderShutdown(void)
{
    TMTextureTexDelete(&_TMRender_NullTexture);
    _TMRender_bInitialized = 0;
    _TMRender_pDefaultTexture = 0;
    TMRenderDisable32BitIndirectCluts();
}

void TMRenderSetDefaultTexture(TMTexture_t *pTexture)
{
    if (pTexture != 0) {
        _TMRender_pDefaultTexture = pTexture;
    } else {
        _TMRender_pDefaultTexture = &_TMRender_NullTexture;
    }
}

void TMRenderReset(void)
{
    TMRenderState_t *pState = &TMRender_State;

    TMRenderBindModel(0);
    TMRenderBindMaterialList(0);
    pState->mpMaterial = 0;
    pState->mpShader = 0;
    pState->mNumHooks = 0;
    pState->mBlendMode = 0;
    pState->mBindFunc = 0;
}

void TMRenderBeginFrame(void)
{
    GXColor ambColor = {0xC0, 0xC0, 0xC0, 0xFF};
    GXColor matColor = {0xFF, 0xFF, 0xFF, 0xFF};

    TMRenderReset();
    TMRenderSetBlendMode(1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetDither(GX_FALSE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanAmbColor(GX_COLOR0A0, ambColor);
    GXSetChanMatColor(GX_COLOR0A0, matColor);
    GXSetChanAmbColor(GX_COLOR1A1, ambColor);
    GXSetChanMatColor(GX_COLOR1A1, matColor);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD4, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD5, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD6, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetTexCoordGen(GX_TEXCOORD7, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetCurrentMtx(GX_PNMTX0);
    TMClusterObjResetMatrices();
    TMRenderBindShader(0);
    TMProfBeginFrame();
}

void TMRenderBeginViewport(void)
{
    TMRenderState_t *pState = &TMRender_State;

    GXGetViewportv(&pState->mViewport.mLeft);
}

void TMRenderEndFrame(void)
{
    TMProfEndFrame();
}

void TMRenderBindModel(TMModel_t *pModel)
{
    TMRenderState_t *pState = &TMRender_State;

    if (pModel != 0) {
        if (TMRender_State.mpGeom != pModel->mpGeom) {
            pState->mUnknown60 = -1;
            TMRender_State.mpGeom = pModel->mpGeom;
        }
        pState->mpSwap = pModel->mpSwap;
        pState->mpChannels = pModel->mpChannels;
        pState->mpInst = pModel->mpInst;
        pState->mpRint = pModel->mpRint;
        pState->mpFade = pModel->mpFade;
        pState->mpExtn = pModel->mpExtn;
        pState->mpSkel = pModel->mpSkel;
        TMRenderBindTexXformList(pModel->mpTxfm);
    } else {
        TMRender_State.mpGeom = 0;
        pState->mpSwap = 0;
        pState->mpChannels = 0;
        pState->mpInst = 0;
        pState->mpRint = 0;
        pState->mpFade = 0;
        pState->mpExtn = 0;
        pState->mpSkel = 0;
        TMRenderBindTexXformList(0);
        pState->mUnknown60 = -1;
    }
    pState->mLod = 0;
}

void TMRenderBindClusterObj(TMClusterObj_t *pClusterObj)
{
    TMRender_State.mpClusterObj = pClusterObj;
    if (pClusterObj != 0) {
        GXSetArray(GX_POS_MTX_ARRAY, pClusterObj->mpMatrices, 0x30);
        GXSetArray(GX_NRM_MTX_ARRAY, pClusterObj->mpMatrices, 0x10);
    }
}

void TMRenderBindShader(TMShader_t *pShader)
{
    TMRenderState_t *pState = &TMRender_State;

    if (pShader == 0) {
        pShader = TMShaderLibGetShader(0);
    }
    if (pShader != pState->mpShader) {
        TMShader_t *pOld = pState->mpShader;

        pState->mBindFunc = 0;
        if (pOld != 0 && pOld->mUnbindFunc != 0) {
            pOld->mUnbindFunc(pOld);
        }
        TMShaderCodeLoad(pShader->mpDef->mUnknown14);
        if (pShader->mBindFunc != 0) {
            pShader->mBindFunc(pShader);
        }
        pState->mpShader = pShader;
    }
}

void TMRenderBindTexture(GXTexMapID id, TMTexture_t *pTexture, TMClut_t *pClut)
{
    if (pTexture != 0) {
        if (pClut != 0) {
            if (pClut->mType == 0) {
                GXLoadTlut(&pClut->u.maTlut[0], id);
                GXInitTexObjTlut(&pTexture->mObj, id);
            } else if (pClut->mType == 1) {
                GXTexMapID indirectId = id + 4;

                if (GXGetTexObjFmt(&pTexture->mObj) == GX_TF_C4) {
                    GXLoadTlut(&_TMRender_RemapClut16.u.maTlut[0], id);
                    GXInitTexObjTlut(&pTexture->mObj, id);
                } else {
                    GXLoadTlut(&_TMRender_RemapClut256.u.maTlut[0], id);
                    GXInitTexObjTlut(&pTexture->mObj, id);
                }
                GXLoadTexObj(&pClut->u.mObj, indirectId);
            } else {
                u32 secondId = id + 8;

                GXLoadTlut(&pClut->u.maTlut[0], id);
                GXLoadTlut(&pClut->u.maTlut[1], secondId);
                GXInitTexObjTlut(&pTexture->mObj, id);
            }
        }
        GXLoadTexObj(&pTexture->mObj, id);
        if (pClut != 0 && pClut->mType == 2) {
            GXInitTexObjTlut(&pTexture->mObj, id + 8);
            GXLoadTexObj(&pTexture->mObj, id + 4);
            GXInitTexObjTlut(&pTexture->mObj, id);
        }
    } else if (_TMRender_pDefaultTexture != 0) {
        TMRenderBindTexture(id, _TMRender_pDefaultTexture, 0);
    }
}

void TMRenderBindMaterial(TMMaterial_t *pMaterial)
{
    TMRenderState_t *pState = &TMRender_State;

    if (pMaterial == pState->mpMaterial) {
        return;
    }
    if (pMaterial != 0) {
        TMShader_t *pShader = pMaterial->mpShader;

        TMRenderBindShader(pShader);
        if (pState->mBindFunc == 0) {
            int i;
            int j;

            for (i = 0; i < pShader->mNumTextures; i++) {
                TMRenderBindTexture(i, pMaterial->mpParms[i].mpTexture, pMaterial->mpParms[i].mpClut);
            }
            for (j = 0; j < pShader->mNumConsts; j++) {
                TMShaderParmDef_t *pParm = &pShader->mpFirstConst[j];
                TMMaterialConst_t *pValue = &pMaterial->maConsts[pParm->mUnknown11];

                switch (pParm->mType) {
                case 2:
                    GXSetTevColor(pParm->mIndex + 1, pValue->mColor);
                    break;
                case 3:
                    GXSetTevKColor(pParm->mIndex, pValue->mColor);
                    break;
                case 4:
                    GXSetChanMatColor(pParm->mIndex, pValue->mColor);
                    break;
                case 5:
                    GXSetChanAmbColor(pParm->mIndex, pValue->mColor);
                    break;
                case 6: {
                    float *pScale = &pValue->mFloat;
                    f32 mtx[4][4];

                    mtx[0][0] = pScale[0];
                    mtx[0][1] = 0.0f;
                    mtx[0][2] = 0.0f;
                    mtx[0][3] = pScale[2];
                    mtx[1][0] = 0.0f;
                    mtx[1][1] = pScale[1];
                    mtx[1][2] = 0.0f;
                    mtx[1][3] = pScale[3];
                    GXLoadTexMtxImm(mtx, GX_TEXMTX0, GX_MTX2x4);
                    GXSetTexCoordGen(pParm->mIndex, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
                    break;
                }
                }
            }
        } else {
            pState->mBindFunc(pMaterial);
        }
    } else {
        TMRenderBindShader(0);
    }
    pState->mpMaterial = pMaterial;
}

void TMRenderBindMaterialIndex(int index)
{
    if (TMRender_State.mpMaterialList != 0) {
        TMRenderBindMaterial(TMMaterialListGetMaterial(TMRender_State.mpMaterialList, index));
    }
}

void TMRenderBindMaterialList(TMMaterialList_t *pList)
{
    TMRender_State.mpMaterialList = pList;
}

void TMRenderBindTexXformList(void *pTexXForm)
{
    TMRender_State.mpTexXForm = pTexXForm;
    _TMRender_TexXFormIdx[0] = -2;
    _TMRender_TexXFormIdx[1] = -2;
    _TMRender_TexXFormIdx[2] = -2;
    _TMRender_TexXFormIdx[3] = -2;
}

void TMRenderSetBlendMode(unsigned int mode)
{
    TMRenderState_t *pState = &TMRender_State;

    if (mode != pState->mBlendMode) {
        switch (mode) {
        case 1:
            GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
            break;
        case 2:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
            break;
        case 3:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_NOOP);
            break;
        case 4:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCALPHA, GX_LO_NOOP);
            break;
        case 5:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
            break;
        case 6:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
            break;
        }
        pState->mBlendMode = mode;
    }
}

void TMRenderSetZRange(float nearZ, float farZ)
{
    TMRenderState_t *pState = &TMRender_State;
    TMRenderViewport_t *pViewport;

    pState->mViewport.mNear = nearZ;
    pState->mViewport.mFar = farZ;
    pViewport = &pState->mViewport;
    GXSetViewport(pViewport->mLeft, pViewport->mTop, pViewport->mWidth, pViewport->mHeight, pViewport->mNear,
                  pViewport->mFar);
}

void TMRenderSetZMode(GXBool compareEnable, GXCompare func, GXBool updateEnable)
{
    GXSetZMode(compareEnable, func, updateEnable);
}
