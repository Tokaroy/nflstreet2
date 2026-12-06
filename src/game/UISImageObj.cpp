/* UI Studio image object of the game: the screen object that draws a quad (or,
   when scaled about a centre, a ten-vertex strip) with per-corner colours,
   positions and texture coordinates, its texture taken from an item of one of
   the uis_lib_*.dat libraries through a resource bank, with a reference-counted
   cache of the loaded texture libraries, and the bank's set-up and shut-down.
   The game never calls it (the UI Studio library's own image node,
   src/engine/uigimagenode.c, draws these objects), so the linker discards all
   of its code and keeps only its constants and storage. The bodies follow the
   counterpart file of the Xbox build of this game (0x1EBE40-0x1EDB6C), and its
   GameCube drawing follows the GX idiom of uigimagenode.c and
   LLUIGTextureNode.c: 12.4 fixed-point positions and 8.8 texture coordinates
   sent as GX_S16 with fraction bits, a texture matrix for the power-of-two
   scale, an indirect stage for RGBA8 palettes. */

#include <dolphin/gx/GXBump.h>
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXTransform.h>
#include "engine/UIGNode.h"
extern "C" {
#include "engine/dslist.h"
#include "engine/tmlib.h"
}
#include "game/ResBank.h"

/* One cached texture library: the library item it holds, the loaded TM
   library, its power-of-two texture scale, its users and whether it loaded. */
struct UISImageTex_t {
    unsigned short mLib;        /* 0x00 */
    unsigned short mItem;       /* 0x02 */
    TMTexLib_t mTexLib;         /* 0x04 */
    float mScaleS;
    float mScaleT;
    int mRefs;
    unsigned char mbLoaded;
};

/* The image object as UI Studio hands it to the message handler. */
struct UISImageObj_t {
    unsigned short mLib;            /* 0x00 */
    unsigned short mItem;           /* 0x02 */
    unsigned short mPaletteLib;     /* 0x04 */
    unsigned short mPaletteItem;    /* 0x06 */
    unsigned short mFlags;          /* 0x08 */
    short mTexture;                 /* 0x0A */
    UISImageTex_t *mpTex;           /* 0x0C */
    GXColor mColors[4];             /* 0x10 */
    short mCoords[4][2];            /* 0x20 */
    short mPos[4][3];               /* 0x30 */
    unsigned short mScale[2];       /* 0x48 */
};

/* One vertex as the senders pass it to GX. */
struct UISImageVertex_t {
    GXColor mColor;
    short mSt[2];
    short mPos[3];
};

/* A pending texture swap: the object and the library item it changes to. */
struct UISImageSwap_t {
    unsigned short mLib;
    unsigned short mItem;
    UISImageObj_t *mpObj;
};

/* The searched key of the cache list. */
struct UISImageKey_t {
    unsigned short mLib;
    unsigned short mItem;
};

extern "C" {
void GXLoadLightObjImm(GXLightObj *pLight, GXLightID light);
void *DSNewListNode(void *pList);
void *DSGetListNode(void *pList, int mode);
void DSDelListNode(void *pList, void *pNode);
void *DSNextListNode(void *pList, void *pNode);
int DSSearchList(void *pList, void *pStart, void *pKey, void *pResult, int (*pFunc)(void *, void *, void *));

/* The swap list of pending texture changes lives in its own file (the Xbox build's
   0x1EFF60-0x1F0040: list creation 0x1EFF90, which the Xbox init inlines, deletion
   0x1EFFB0, node allocation 0x1EFFC0, insertion 0x1EFFD0, removal 0x1EFFF0 and the
   search by object 0x1F0010). */
void UISImageSwapInit(void);
void UISImageSwapShutdown(void);
UISImageSwap_t *UISImageSwapNew(void);
void UISImageSwapAdd(UISImageSwap_t *pSwap);
void UISImageSwapRemove(UISImageSwap_t *pSwap);
UISImageSwap_t *UISImageSwapFind(UISImageObj_t *pObj);

/* The immediate-mode vertex helpers the Xbox build calls (0x22F8B0 colour, 0x22F880
   texture coordinate, 0x22F850 position, 0x22F790 begin, 0x22FB50 end); on the
   GameCube they take the GX fixed-point values. */
void UISPrimBegin(int type, int count);
void UISPrimColor(unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void UISPrimTexCoord(short s, short t);
void UISPrimPosition(short x, short y, short z);
void UISPrimEnd(void);
}

extern GXLightObj LLUIGTexLightObj;
extern char *gUISLibFileNames[];

static float _UISImageObj_afTexMtx[4][4] = {
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
};
static unsigned int _UISImageObj_uMatColor = 0;
static unsigned int _UISImageObj_uLightColor = 0;
static int _UISImageObj_iChannelMode = 0;
static void *_UISImageObj_pTexList;
static ResBank_t *_UISImageObj_pBank;

static int _UISImageObjTexCompare(void *pNode, void *pKey, void *pResult)
{
    UISImageTex_t *pTex = (UISImageTex_t *)pNode;
    UISImageKey_t *pK = (UISImageKey_t *)pKey;

    if (pTex->mLib == pK->mLib && pTex->mItem == pK->mItem) {
        *(UISImageTex_t **)pResult = pTex;
        return 0;
    }
    return -1;
}

static UISImageTex_t *_UISImageObjFindTex(unsigned short lib, unsigned short item)
{
    UISImageKey_t key;
    UISImageTex_t *pTex = 0;

    key.mLib = lib;
    key.mItem = item;
    DSSearchList(_UISImageObj_pTexList, 0, &key, &pTex, _UISImageObjTexCompare);
    return pTex;
}

/* Selects texture node index of a cached library into GX texture map 0, with its palette. */
static unsigned char _UISImageObjBindTex(int index, UISImageTex_t *pTex)
{
    TMTexLib_t *pLib = &pTex->mTexLib;
    TMTexNode_t *pNode = 0;
    TMTexture_t *pTexture = 0;
    TMClut_t *pClut = 0;
    unsigned char bOk = 1;

    if (pLib->mpTexNodes != 0) {
        pNode = &pLib->mpTexNodes[index];
    } else {
        bOk = 0;
    }
    if (pLib->mpTextures != 0 && pNode->mTextureIndex < pLib->mNumTextures) {
        pTexture = &pLib->mpTextures[pNode->mTextureIndex];
    } else {
        bOk = 0;
    }
    if (pNode == 0) {
        bOk = 0;
    } else if (pNode->mNumCluts > 0) {
        if (pLib->mpCluts == 0 || pNode->mFirstClut >= pLib->mNumCluts) {
            bOk = 0;
        } else {
            pClut = &pLib->mpCluts[pNode->mFirstClut];
        }
    }
    if (!bOk) {
        pTexture = 0;
        pClut = 0;
    }
    if (pTexture != 0) {
        TMTextureSetFilter(pTexture, GX_LINEAR, GX_LINEAR, 0.0f, 0, 0, GX_ANISO_1);
        if (pClut != 0) {
            GXLoadTlut(&pClut->u.maTlut[0], GX_TLUT15);
        }
        GXLoadTexObj(&pTexture->mObj, GX_TEXMAP0);
    }
    return bOk;
}

static unsigned int _UISImageObjRoundToPowerOf2(unsigned int x)
{
    int i = 0;

    while (x & (x - 1)) {
        x = (x + (1 << i) - 1) & -(1 << i);
        i++;
    }
    return x;
}

/* Empty in the Xbox build too (0x1EBF30). */
extern "C" void UISImageObjUpdate(void)
{
}

/* Fetches the object's texture library entry, loading the library item the first time. */
static UISImageTex_t *_UISImageObjGetTex(UISImageTex_t **ppTex, unsigned short lib, unsigned short item, int index)
{
    UISImageTex_t *pTex = *ppTex;
    TexFileHeader_t *pData;
    TMTexture_t *pTexture;
    unsigned int width;
    unsigned int height;

    if (pTex == 0 || pTex->mLib != lib || pTex->mItem != item) {
        pTex = _UISImageObjFindTex(lib, item);
        *ppTex = pTex;
    }
    if (pTex->mbLoaded) {
        return pTex;
    }
    pData = (TexFileHeader_t *)ResBankGetData(_UISImageObj_pBank, lib, item);
    if (pData == 0) {
        return 0;
    }
    TMTexLibLoad(&pTex->mTexLib, pData);
    if (_UISImageObjBindTex(index, pTex)) {
        pTexture = &pTex->mTexLib.mpTextures[pTex->mTexLib.mpTexNodes[index].mTextureIndex];
        width = _UISImageObjRoundToPowerOf2(pTexture->mWidth);
        height = _UISImageObjRoundToPowerOf2(pTexture->mHeight);
        pTex->mScaleS = (float)width / (float)pTexture->mWidth;
        pTex->mScaleT = (float)height / (float)pTexture->mHeight;
        pTex->mbLoaded = 1;
    } else {
        TMTexLibUnload(&pTex->mTexLib);
    }
    return pTex;
}

static unsigned char _UISImageObjIsTexLoaded(UISImageTex_t **ppTex, unsigned short lib, unsigned short item, int index)
{
    UISImageTex_t *pTex = _UISImageObjGetTex(ppTex, lib, item, index);

    if (pTex != 0 && pTex->mbLoaded) {
        return 1;
    }
    return 0;
}

/* Takes one reference to a library item's cache entry, creating it and starting the load. */
static void _UISImageObjAddTex(UISImageTex_t **ppTex, int index, unsigned short lib, unsigned short item)
{
    UISImageTex_t *pTex = _UISImageObjFindTex(lib, item);

    ResBankOpenFile(_UISImageObj_pBank, lib);
    if (_UISImageObj_pBank != 0) {
        ResBankLoad(_UISImageObj_pBank, lib, item, 1);
    }
    *ppTex = 0;
    if (pTex == 0) {
        pTex = (UISImageTex_t *)DSNewListNode(_UISImageObj_pTexList);
        pTex->mLib = lib;
        pTex->mItem = item;
        pTex->mbLoaded = 0;
        pTex->mRefs = 1;
        DSAddListNode(_UISImageObj_pTexList, pTex, 1);
    } else {
        pTex->mRefs++;
    }
    _UISImageObjGetTex(ppTex, lib, item, index);
}

static void _UISImageObjCreate(UISImageObj_t *pObj)
{
    int i;

    if (pObj->mFlags & 2) {
        _UISImageObjAddTex(&pObj->mpTex, pObj->mTexture, pObj->mLib, pObj->mItem);
        if (!(pObj->mFlags & 1)) {
            for (i = 0; i < 4; i++) {
                pObj->mColors[i].r = 255;
                pObj->mColors[i].g = 255;
                pObj->mColors[i].b = 255;
                pObj->mColors[i].a = 255;
            }
        }
    }
}

/* Empty in the Xbox build too (0x1EC160). */
extern "C" void UISImageObjFlush(void)
{
}

/* The vertex colour an object starts with: white for a textured object without
   its own colours (0x1EC170). */
extern "C" unsigned int UISImageObjDefaultColor(unsigned char flags)
{
    if (!(flags & 1) && (flags & 2)) {
        return 0xFFFFFF;
    }
    return 0;
}

static inline void _UISImageObjSendTexVertex(UISImageVertex_t *pV)
{
    UISPrimColor(pV->mColor.r, pV->mColor.g, pV->mColor.b, pV->mColor.a);
    UISPrimTexCoord(pV->mSt[0], pV->mSt[1]);
    UISPrimPosition(pV->mPos[0], pV->mPos[1], pV->mPos[2]);
}

static inline void _UISImageObjSendColorVertex(UISImageVertex_t *pV)
{
    UISPrimColor(pV->mColor.r, pV->mColor.g, pV->mColor.b, pV->mColor.a);
    UISPrimPosition(pV->mPos[0], pV->mPos[1], pV->mPos[2]);
}

static inline short _UISImageObjLerpShort(short a, short b, short c, short d, float s, float t)
{
    float lo = a + (b - a) * s;
    float hi = d + (c - d) * s;

    return lo + (hi - lo) * t;
}

static inline unsigned char _UISImageObjLerpByte(unsigned int a, unsigned int b, unsigned int c, unsigned int d,
                                                 float s, float t)
{
    float lo = a + (int)(b - a) * s;
    float hi = d + (int)(c - d) * s;

    return lo + (hi - lo) * t;
}

/* Sends a textured object's vertices: the quad, or a ten-vertex strip about the scale centre. */
static void _UISImageObjSendTextured(UISImageObj_t *pObj)
{
    UISImageVertex_t aVtx[8];
    float aS[4];
    float aT[4];
    UIGMaterialColorState_t *pState = (UIGMaterialColorState_t *)UIGRenderGetColorState();
    float S;
    float T;
    int i;
    unsigned int j;

    for (i = 0; i < 4; i++) {
        aVtx[i].mColor.r = ((float)pObj->mColors[i].r + pState->unk_00[4]) * pState->unk_00[0];
        aVtx[i].mColor.g = ((float)pObj->mColors[i].g + pState->unk_00[5]) * pState->unk_00[1];
        aVtx[i].mColor.b = ((float)pObj->mColors[i].b + pState->unk_00[6]) * pState->unk_00[2];
        aVtx[i].mColor.a = ((float)pObj->mColors[i].a + pState->unk_00[7]) * pState->unk_00[3];
        aVtx[i].mSt[0] = pObj->mCoords[i][0];
        aVtx[i].mSt[1] = pObj->mCoords[i][1];
        aVtx[i].mPos[0] = pObj->mPos[i][0];
        aVtx[i].mPos[1] = pObj->mPos[i][1];
        aVtx[i].mPos[2] = pObj->mPos[i][2];
    }
    if (pObj->mFlags & 8) {
        S = pObj->mScale[0] * (1.0f / 131070.0f);
        T = pObj->mScale[1] * (1.0f / 131070.0f);
        aS[0] = 0.5f - S;
        aS[1] = S + 0.5f;
        aS[2] = S + 0.5f;
        aS[3] = 0.5f - S;
        aT[0] = 0.5f - T;
        aT[1] = 0.5f - T;
        aT[2] = T + 0.5f;
        aT[3] = T + 0.5f;
        for (i = 0, j = 4; j < 8; j++, i++) {
            aVtx[j].mColor.r = _UISImageObjLerpByte(aVtx[0].mColor.r, aVtx[1].mColor.r, aVtx[2].mColor.r, aVtx[3].mColor.r, aS[i], aT[i]);
            aVtx[j].mColor.g = _UISImageObjLerpByte(aVtx[0].mColor.g, aVtx[1].mColor.g, aVtx[2].mColor.g, aVtx[3].mColor.g, aS[i], aT[i]);
            aVtx[j].mColor.b = _UISImageObjLerpByte(aVtx[0].mColor.b, aVtx[1].mColor.b, aVtx[2].mColor.b, aVtx[3].mColor.b, aS[i], aT[i]);
            aVtx[j].mColor.a = _UISImageObjLerpByte(aVtx[0].mColor.a, aVtx[1].mColor.a, aVtx[2].mColor.a, aVtx[3].mColor.a, aS[i], aT[i]);
            aVtx[j].mSt[0] = _UISImageObjLerpShort(aVtx[0].mSt[0], aVtx[1].mSt[0], aVtx[2].mSt[0], aVtx[3].mSt[0], aS[i], aT[i]);
            aVtx[j].mSt[1] = _UISImageObjLerpShort(aVtx[0].mSt[1], aVtx[1].mSt[1], aVtx[2].mSt[1], aVtx[3].mSt[1], aS[i], aT[i]);
            aVtx[j].mPos[0] = _UISImageObjLerpShort(aVtx[0].mPos[0], aVtx[1].mPos[0], aVtx[2].mPos[0], aVtx[3].mPos[0], aS[i], aT[i]);
            aVtx[j].mPos[1] = _UISImageObjLerpShort(aVtx[0].mPos[1], aVtx[1].mPos[1], aVtx[2].mPos[1], aVtx[3].mPos[1], aS[i], aT[i]);
            aVtx[j].mPos[2] = _UISImageObjLerpShort(aVtx[0].mPos[2], aVtx[1].mPos[2], aVtx[2].mPos[2], aVtx[3].mPos[2], aS[i], aT[i]);
        }
        UISPrimBegin(GX_TRIANGLESTRIP, 10);
        _UISImageObjSendTexVertex(&aVtx[0]);
        _UISImageObjSendTexVertex(&aVtx[4]);
        _UISImageObjSendTexVertex(&aVtx[1]);
        _UISImageObjSendTexVertex(&aVtx[5]);
        _UISImageObjSendTexVertex(&aVtx[2]);
        _UISImageObjSendTexVertex(&aVtx[6]);
        _UISImageObjSendTexVertex(&aVtx[3]);
        _UISImageObjSendTexVertex(&aVtx[7]);
        _UISImageObjSendTexVertex(&aVtx[0]);
        _UISImageObjSendTexVertex(&aVtx[4]);
    } else {
        UISPrimBegin(GX_QUADS, 4);
        _UISImageObjSendTexVertex(&aVtx[0]);
        _UISImageObjSendTexVertex(&aVtx[1]);
        _UISImageObjSendTexVertex(&aVtx[2]);
        _UISImageObjSendTexVertex(&aVtx[3]);
    }
}

/* Sends an untextured object's vertices, as _UISImageObjSendTextured does without texture coordinates. */
static void _UISImageObjSendColored(UISImageObj_t *pObj)
{
    UISImageVertex_t aVtx[8];
    float aS[4];
    float aT[4];
    UIGMaterialColorState_t *pState = (UIGMaterialColorState_t *)UIGRenderGetColorState();
    float S;
    float T;
    int i;
    unsigned int j;

    for (i = 0; i < 4; i++) {
        aVtx[i].mColor.r = ((float)pObj->mColors[i].r + pState->unk_00[4]) * pState->unk_00[0];
        aVtx[i].mColor.g = ((float)pObj->mColors[i].g + pState->unk_00[5]) * pState->unk_00[1];
        aVtx[i].mColor.b = ((float)pObj->mColors[i].b + pState->unk_00[6]) * pState->unk_00[2];
        aVtx[i].mColor.a = ((float)pObj->mColors[i].a + pState->unk_00[7]) * pState->unk_00[3];
        aVtx[i].mPos[0] = pObj->mPos[i][0];
        aVtx[i].mPos[1] = pObj->mPos[i][1];
        aVtx[i].mPos[2] = pObj->mPos[i][2];
    }
    if (pObj->mFlags & 8) {
        S = pObj->mScale[0] * (1.0f / 131070.0f);
        T = pObj->mScale[1] * (1.0f / 131070.0f);
        aS[0] = 0.5f - S;
        aS[1] = S + 0.5f;
        aS[2] = S + 0.5f;
        aS[3] = 0.5f - S;
        aT[0] = 0.5f - T;
        aT[1] = 0.5f - T;
        aT[2] = T + 0.5f;
        aT[3] = T + 0.5f;
        for (i = 0, j = 4; j < 8; j++, i++) {
            aVtx[j].mColor.r = _UISImageObjLerpByte(aVtx[0].mColor.r, aVtx[1].mColor.r, aVtx[2].mColor.r, aVtx[3].mColor.r, aS[i], aT[i]);
            aVtx[j].mColor.g = _UISImageObjLerpByte(aVtx[0].mColor.g, aVtx[1].mColor.g, aVtx[2].mColor.g, aVtx[3].mColor.g, aS[i], aT[i]);
            aVtx[j].mColor.b = _UISImageObjLerpByte(aVtx[0].mColor.b, aVtx[1].mColor.b, aVtx[2].mColor.b, aVtx[3].mColor.b, aS[i], aT[i]);
            aVtx[j].mColor.a = _UISImageObjLerpByte(aVtx[0].mColor.a, aVtx[1].mColor.a, aVtx[2].mColor.a, aVtx[3].mColor.a, aS[i], aT[i]);
            aVtx[j].mPos[0] = _UISImageObjLerpShort(aVtx[0].mPos[0], aVtx[1].mPos[0], aVtx[2].mPos[0], aVtx[3].mPos[0], aS[i], aT[i]);
            aVtx[j].mPos[1] = _UISImageObjLerpShort(aVtx[0].mPos[1], aVtx[1].mPos[1], aVtx[2].mPos[1], aVtx[3].mPos[1], aS[i], aT[i]);
            aVtx[j].mPos[2] = _UISImageObjLerpShort(aVtx[0].mPos[2], aVtx[1].mPos[2], aVtx[2].mPos[2], aVtx[3].mPos[2], aS[i], aT[i]);
        }
        UISPrimBegin(GX_TRIANGLESTRIP, 10);
        _UISImageObjSendColorVertex(&aVtx[0]);
        _UISImageObjSendColorVertex(&aVtx[4]);
        _UISImageObjSendColorVertex(&aVtx[1]);
        _UISImageObjSendColorVertex(&aVtx[5]);
        _UISImageObjSendColorVertex(&aVtx[2]);
        _UISImageObjSendColorVertex(&aVtx[6]);
        _UISImageObjSendColorVertex(&aVtx[3]);
        _UISImageObjSendColorVertex(&aVtx[7]);
        _UISImageObjSendColorVertex(&aVtx[0]);
        _UISImageObjSendColorVertex(&aVtx[4]);
    } else {
        UISPrimBegin(GX_QUADS, 4);
        _UISImageObjSendColorVertex(&aVtx[0]);
        _UISImageObjSendColorVertex(&aVtx[1]);
        _UISImageObjSendColorVertex(&aVtx[2]);
        _UISImageObjSendColorVertex(&aVtx[3]);
    }
}

/* Draws the object: binds its texture (or none), sets up the GX formats, colour channel,
   blending and texture matrix, and sends the vertices. */
static void _UISImageObjRender(UISImageObj_t *pObj)
{
    UISImageTex_t *pTex = 0;
    UIGMaterialColorState_t *pColor;
    TMTexture_t *pTexture;
    f32 Mtx[2][3];
    int Mode;

    if (pObj->mFlags & 2) {
        pTex = _UISImageObjGetTex(&pObj->mpTex, pObj->mLib, pObj->mItem, pObj->mTexture);
        if (pTex == 0 || !pTex->mbLoaded) {
            return;
        }
        _UISImageObjBindTex(pObj->mTexture, pTex);
    }
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 4);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
    if (pObj->mFlags & 4) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    } else {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    }
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    pColor = (UIGMaterialColorState_t *)UIGRenderGetColorState();
    if (*(unsigned int *)&pColor->mMaterialColor != _UISImageObj_uMatColor ||
        *(unsigned int *)&pColor->mLightColor != _UISImageObj_uLightColor) {
        GXSetChanMatColor(GX_COLOR0A0, pColor->mMaterialColor);
        GXInitLightColor(&LLUIGTexLightObj, pColor->mLightColor);
        GXLoadLightObjImm(&LLUIGTexLightObj, GX_LIGHT7);
        _UISImageObj_uMatColor = *(unsigned int *)&pColor->mMaterialColor;
        _UISImageObj_uLightColor = *(unsigned int *)&pColor->mLightColor;
    }
    Mode = pObj->mFlags & 2;
    if (Mode != _UISImageObj_iChannelMode) {
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT7, GX_DF_NONE, GX_AF_NONE);
        GXSetNumTevStages(1);
        if (Mode != 0) {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
            GXSetNumTexGens(1);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        } else {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
            GXSetNumTexGens(0);
            GXSetVtxDesc(GX_VA_TEX0, GX_NONE);
        }
        _UISImageObj_iChannelMode = Mode;
    }
    if (pTex != 0) {
        _UISImageObj_afTexMtx[0][0] = pTex->mScaleS;
        _UISImageObj_afTexMtx[1][1] = pTex->mScaleT;
        GXLoadTexMtxImm(_UISImageObj_afTexMtx, GX_TEXMTX0, GX_MTX2x4);
        pTexture = &pTex->mTexLib.mpTextures[pTex->mTexLib.mpTexNodes[pObj->mTexture].mTextureIndex];
        if (pTex->mTexLib.mpTexNodes[pObj->mTexture].mNumCluts > 0 &&
            pTex->mTexLib.mpCluts[pTex->mTexLib.mpTexNodes[pObj->mTexture].mFirstClut].mType == GX_TF_RGBA8) {
            GXSetNumIndStages(1);
            GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0, GX_TEXMAP0);
            Mtx[0][0] = 1.0f / 1024.0f;
            Mtx[0][1] = 0.0f;
            Mtx[0][2] = 0.0f;
            Mtx[1][0] = 0.0f;
            Mtx[1][1] = 1.0f / 1024.0f;
            Mtx[1][2] = 0.0f;
            GXSetIndTexMtx(GX_ITM_0, Mtx, 10);
            GXSetTevIndirect(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_ITF_4, GX_ITB_NONE, GX_ITM_0, GX_ITW_0,
                             GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
        }
        _UISImageObjSendTextured(pObj);
        GXSetNumIndStages(0);
        GXSetTevDirect(GX_TEVSTAGE0);
    } else {
        _UISImageObjSendColored(pObj);
    }
    UISPrimEnd();
}

/* Drops one reference to the object's cache entry, unloading the library item with the last. */
static void _UISImageObjReleaseTex(UISImageObj_t *pObj, unsigned short lib, unsigned short item)
{
    UISImageTex_t *pTex = _UISImageObjFindTex(lib, item);
    UISImageSwap_t *pSwap;

    if (pObj->mFlags & 0x4000) {
        pSwap = UISImageSwapFind(pObj);
        UISImageSwapRemove(pSwap);
        pObj->mFlags &= ~0x4000;
    }
    if (_UISImageObj_pBank != 0) {
        ResBankUnload(_UISImageObj_pBank, lib, item);
    }
    ResBankCloseFile(_UISImageObj_pBank, lib);
    if (--pTex->mRefs == 0) {
        if (pTex->mbLoaded) {
            pTex->mbLoaded = 0;
            TMTexLibUnload(&pTex->mTexLib);
        }
        DSDelListNode(_UISImageObj_pTexList, pTex);
    }
}

static void _UISImageObjDestroy(UISImageObj_t *pObj)
{
    if (pObj->mFlags & 2) {
        _UISImageObjReleaseTex(pObj, pObj->mLib, pObj->mItem);
    }
}

/* Creates the two lists and the bank of the 21 uis_lib_*.dat libraries. */
extern "C" void UISImageObjInit(void)
{
    ResBankDesc_t desc;

    UISImageSwapInit();
    _UISImageObj_pTexList = DSNewList(1, 0, 128, sizeof(UISImageTex_t), 0, 0);
    desc.mUnknown0 = 1;
    desc.mUnknown4 = 21;
    desc.mUnknown8 = 0;
    desc.mUnknown12 = gUISLibFileNames;
    _UISImageObj_pBank = ResBankCreate(&desc);
}

/* Unloads every cached library, deletes both lists and destroys the bank. */
extern "C" void UISImageObjShutdown(void)
{
    UISImageTex_t *pTex = (UISImageTex_t *)DSGetListNode(_UISImageObj_pTexList, 0);

    while (pTex != 0) {
        if (pTex->mbLoaded) {
            TMTexLibUnload(&pTex->mTexLib);
        }
        pTex = (UISImageTex_t *)DSNextListNode(_UISImageObj_pTexList, pTex);
    }
    DSDelList(_UISImageObj_pTexList);
    _UISImageObj_pTexList = 0;
    if (_UISImageObj_pBank != 0) {
        ResBankDestroy(_UISImageObj_pBank);
    }
    _UISImageObj_pBank = 0;
    UISImageSwapShutdown();
}

extern "C" void UISImageObjLoadItem(int lib, int item)
{
    ResBankOpenFile(_UISImageObj_pBank, lib);
    if (_UISImageObj_pBank != 0) {
        ResBankLoad(_UISImageObj_pBank, lib, item, 0);
    }
}

extern "C" void UISImageObjLoadLibrary(int lib)
{
    ResBankOpenFile(_UISImageObj_pBank, lib);
    if (_UISImageObj_pBank != 0) {
        ResBankLoad(_UISImageObj_pBank, lib, -1, 0);
    }
}

extern "C" void UISImageObjOpenLibrary(int lib)
{
    ResBankOpenFile(_UISImageObj_pBank, lib);
}

extern "C" void UISImageObjCloseLibrary(int lib)
{
    ResBankCloseFile(_UISImageObj_pBank, lib);
}

extern "C" void UISImageObjUnloadItem(int lib, int item)
{
    if (_UISImageObj_pBank != 0) {
        ResBankUnload(_UISImageObj_pBank, lib, item);
    }
    ResBankCloseFile(_UISImageObj_pBank, lib);
}

extern "C" void UISImageObjCloseAll(void)
{
    ResBankCloseFile(_UISImageObj_pBank, -1);
}

/* The UI Studio message handler of the image object. */
extern "C" void UISImageObjAction(UISImageObj_t *pObj, int message, int unused, void *pData)
{
    UISImageSwap_t *pSwap;
    unsigned short lib;
    unsigned short item;
    int i;

    switch (message) {
    case 0:
        {
            float x = ((float *)pData)[1] * 16.0f;
            float y = ((float *)pData)[2] * 16.0f;
            float z = ((float *)pData)[3] * 16.0f;

            i = ((int *)pData)[0];
            pObj->mPos[i][0] = x;
            pObj->mPos[i][1] = y;
            pObj->mPos[i][2] = z;
        }
        break;
    case 1:
        {
            float s = ((float *)pData)[1] * 256.0f;
            float t = ((float *)pData)[2] * 256.0f;

            i = ((int *)pData)[0];
            pObj->mCoords[i][0] = s;
            pObj->mCoords[i][1] = t;
        }
        break;
    case 2:
        {
            unsigned char r = ((int *)pData)[1];
            unsigned char g = ((int *)pData)[2];
            unsigned char b = ((int *)pData)[3];

            if (((int *)pData)[0] == -1) {
                for (i = 3; i >= 0; i--) {
                    pObj->mColors[i].r = r;
                    pObj->mColors[i].g = g;
                    pObj->mColors[i].b = b;
                }
            } else {
                i = ((int *)pData)[0];
                pObj->mColors[i].r = r;
                pObj->mColors[i].g = g;
                pObj->mColors[i].b = b;
            }
        }
        break;
    case 3:
        {
            unsigned char a = ((int *)pData)[1];

            if (((int *)pData)[0] == -1) {
                for (i = 3; i >= 0; i--) {
                    pObj->mColors[i].a = a;
                }
            } else {
                pObj->mColors[((int *)pData)[0]].a = a;
            }
        }
        break;
    case 4:
        if ((pObj->mFlags & 2) && pObj->mTexture != ((short *)pData)[0]) {
            _UISImageObjFindTex(pObj->mLib, pObj->mItem);
            ResBankGetData(_UISImageObj_pBank, pObj->mLib, pObj->mItem);
            pObj->mTexture = ((short *)pData)[0];
        }
        break;
    case 5:
        lib = ((unsigned short *)pData)[0];
        item = ((unsigned short *)pData)[1];
        if (item == 0) {
            item = pObj->mItem;
        }
        if (item == 0xFFFF) {
            item = pObj->mItem;
        }
        if (lib == 0xFFFF) {
            lib = pObj->mLib;
        }
        if (item == pObj->mItem && lib == pObj->mLib && !(pObj->mFlags & 0x4000)) {
            break;
        }
        if (!(pObj->mFlags & 0x4000) && (pObj->mFlags & 0x8000)) {
            _UISImageObjDestroy(pObj);
            pObj->mLib = lib;
            pObj->mItem = item;
            pObj->mpTex = 0;
            pObj->mFlags = (pObj->mFlags & 0x7FFD) | 2;
            _UISImageObjCreate(pObj);
            break;
        }
        pSwap = UISImageSwapFind(pObj);
        if (pSwap != 0) {
            if (pSwap->mLib == item && pSwap->mItem == lib) {
                break;
            }
            UISImageSwapRemove(pSwap);
        }
        pSwap = UISImageSwapNew();
        pSwap->mLib = item;
        pSwap->mItem = lib;
        pSwap->mpObj = pObj;
        UISImageSwapAdd(pSwap);
        pObj->mFlags |= 0x4000;
        break;
    case 6:
        {
            float x = ((float *)pData)[0];
            float y = ((float *)pData)[1];

            if (!(x <= 1.0f)) {
                x = 1.0f;
            }
            if (!(x >= 0.0f)) {
                x = 0.0f;
            }
            pObj->mScale[0] = x * 65535.0f;
            if (!(y <= 1.0f)) {
                y = 1.0f;
            }
            if (!(y >= 0.0f)) {
                y = 0.0f;
            }
            pObj->mScale[1] = y * 65535.0f;
        }
        break;
    case 7:
        {
            unsigned short lib2 = ((unsigned short *)pData)[0];
            unsigned short item2 = ((unsigned short *)pData)[1];

            if (item2 != 0xFFFF && lib2 != 0xFFFF) {
                pObj->mPaletteLib = lib2;
                pObj->mPaletteItem = item2;
            }
        }
        break;
    case -1:
        _UISImageObjCreate(pObj);
        break;
    case -2:
        if (pObj->mFlags & 0x8000) {
            pObj->mFlags &= 0x7FFF;
            _UISImageObjDestroy(pObj);
            pObj->mFlags |= 2;
            _UISImageObjCreate(pObj);
        } else if (pObj->mFlags & 0x4000) {
            if (_UISImageObjIsTexLoaded(&pObj->mpTex, pObj->mLib, pObj->mItem, pObj->mTexture)) {
                pSwap = UISImageSwapFind(pObj);
                lib = pSwap->mLib;
                item = pSwap->mItem;
                _UISImageObjDestroy(pObj);
                pObj->mFlags |= 2;
                pObj->mLib = item;
                pObj->mItem = lib;
                pObj->mpTex = 0;
                _UISImageObjCreate(pObj);
            }
        } else {
            _UISImageObjRender(pObj);
        }
        break;
    case -3:
        _UISImageObjDestroy(pObj);
        break;
    }
}
