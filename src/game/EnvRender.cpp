/* Level environment rendering: the sky object's layers, the level fog
   settings and the "Environment" model with its layered draw passes. */
#include "engine/viewport.h"
#include "engine/vptmanager.h"
#include "game/GameVpt.h"
#include "game/InGame.h"
#include "game/Object_80039F5C.h"
#include "game/skyobj.h"
#include "game/EnvFogSettings.h"


/* Item of the type-6 pool of src/game/EnvObj.cpp. */
struct EnvObj {
    char mUnknown0[4];
    Vector_80039F5C mUnknown4;
    char mUnknown10[4];
    int mUnknown14;
    char mUnknown18[8];
    int mUnknown20;
    Object_80235588 mUnknown24[9];
    Object_80235588 mUnknown6E4[10];
    char mUnknownE64[0x30];
};

/* Item of the type-25 pool of src/game/EnvObj.cpp. */
struct EnvObjOverlay {
    char mUnknown0[0x14];
    EnvObj *mpUnknown14;
};

struct EnvViewport {
    char mUnknown0[4];
    Vector_80039F5C mUnknown4;
};

extern "C" {
unsigned char ScreenTintIsActive(int index);
void FieldMarkerDrawBeams(void);
void EnvApplyFog(void);
void FieldMarkerDrawArrows(void);
int StadiumCheckCamPastNearEnd(void);
int StadiumCheckCamPastFarEnd(void);
int StadiumShowsMarkerBeams(void);
int StadiumShowsMarkerArrows(void);
int ConGetCurrentContext(void);
void MatSetStack(int a);
void MatPush(void);
void MatPop(void);
void MatTranslate(void *p);
void TMRenderReset(void);
void ModelObjSetFlags(Object_80235588 *p, int flags);
void ModelObjSetSwapStateFromFlags(Object_80235588 *p, int flags);
void ModelObjSetSwapState(Object_80235588 *p, int a);
void ModelObjInit(Object_80235588 *p, int a);
void ModelObjReset(Object_80235588 *p);
void ModelObjSetModel(Object_80235588 *p, int handle);
void ModelObjStoreMatrix(Object_80235588 *p, int handle);
void ModelObjDraw(Object_80235588 *p, int handle);
void ModelObjSetTextures(Object_80235588 *p, void *pElement, int a);
void ModelObjSetParamNop(Object_80235588 *p, int a);
void ModelObjSetAmbientColor(Object_80235588 *p, int a, float b, float c, float d, float e);
void ModelObjSetFlagsNop(Object_80235588 *p, int a);
void ModelObjSetDepthOffset(Object_80235588 *p, float a);
void ModelObjSetEyePos(Vector_80039F5C *p);
void LLFogSetViewport(Viewport_t *p);
void LLFogSetType(int a);
void LLFogSetRange(float a, float b);
void LLFogSetColor(int r, int g, int b);
int LLFogEnable(int a);
void LLFogSetDensity(float a);
}

static EnvFogSettings _EnvRender_aFogSettings[12] = {
    { 350.0f, 4000.0f, 4, 0.45f, 0xBEA0A0 },
    { 55.0f, 600.0f, 4, 0.12f, 0x453D3D },
    { 350.0f, 4000.0f, 4, 0.6f, 0xD2CC60 },
    { 45.0f, 7000.0f, 4, 0.6f, 0xB89584 },
    { 50.0f, 7000.0f, 4, 0.2f, 0xAA7444 },
    { 40.0f, 3500.0f, 4, 0.75f, 0x4C9C73 },
    { 90.0f, 5000.0f, 4, 0.25f, 0x5082C8 },
    { 350.0f, 1500.0f, 4, 0.1f, 0x453D3D },
    { 5.0f, 7500.0f, 4, 0.25f, 0x846039 },
    { 280.0f, 5500.0f, 4, 0.13f, 0x4B9FC8 },
    { 35.0f, 2000.0f, 5, 0.4f, 0xD4A895 },
    { 30.0f, 1600.0f, 5, 0.3f, 0x846039 },
};
static float _EnvRender_fLayer3Value = 0.0001f;

extern "C" {
void EnvSkyInit(EnvSkyObj_t *pInstance)
{
    Object_80235588 *pLayer = &pInstance->mUnknown48;
    int handle = pInstance->mUnknown14;
    char *pElement = pInstance->mUnknown18;

    ModelObjInit(pLayer, 0);
    ModelObjSetModel(pLayer, handle);
    ModelObjSetTextures(pLayer, pElement, 1);
    ModelObjSetSwapStateFromFlags(pLayer, 0);
    ModelObjSetFlags(pLayer, 0x400008);
    ModelObjInit(&pInstance->mUnknown108, 0);
    ModelObjSetModel(&pInstance->mUnknown108, handle);
    ModelObjSetTextures(&pInstance->mUnknown108, pElement, 1);
    ModelObjSetSwapStateFromFlags(&pInstance->mUnknown108, 0x2000000);
    ModelObjSetFlags(&pInstance->mUnknown108, 0x40020A);
    EnvApplyFog();
}

void EnvSkyShutdown(EnvSkyObj_t *pInstance)
{
    LLFogSetType(0);
    LLFogEnable(0);
}

void EnvSkyDraw(EnvSkyObj_t *pInstance, int unused)
{
    int handle = ConGetCurrentContext();

    TMRenderReset();
    ModelObjSetAmbientColor(&pInstance->mUnknown48, 0, 0.5f, 0.5f, 0.5f, 0.51f);
    ModelObjSetAmbientColor(&pInstance->mUnknown48, 1, 0.5f, 0.5f, 0.5f, 0.51f);
    ModelObjSetAmbientColor(&pInstance->mUnknown108, 0, 0.5f, 0.5f, 0.5f, 0.51f);
    ModelObjSetAmbientColor(&pInstance->mUnknown108, 1, 0.5f, 0.5f, 0.5f, 0.51f);
    MatSetStack(VptGetMatrixStack());
    MatPush();
    MatTranslate(&pInstance->mUnknown4);
    ModelObjStoreMatrix(&pInstance->mUnknown48, handle);
    ModelObjDraw(&pInstance->mUnknown48, handle);
    ModelObjStoreMatrix(&pInstance->mUnknown108, handle);
    ModelObjDraw(&pInstance->mUnknown108, handle);
    MatSetStack(VptGetMatrixStack());
    MatPop();
}

EnvFogSettings *EnvGetFogSettings(int index)
{
    EnvFogSettings *pEntry;

    switch (index) {
    case 0:
        pEntry = &_EnvRender_aFogSettings[0];
        break;
    case 2:
        pEntry = &_EnvRender_aFogSettings[1];
        break;
    case 3:
        pEntry = &_EnvRender_aFogSettings[2];
        break;
    case 1:
        pEntry = &_EnvRender_aFogSettings[3];
        break;
    case 7:
        pEntry = &_EnvRender_aFogSettings[4];
        break;
    case 6:
        pEntry = &_EnvRender_aFogSettings[5];
        break;
    case 8:
        pEntry = &_EnvRender_aFogSettings[6];
        break;
    case 9:
        pEntry = &_EnvRender_aFogSettings[7];
        break;
    case 4:
        pEntry = &_EnvRender_aFogSettings[9];
        break;
    case 5:
        pEntry = &_EnvRender_aFogSettings[8];
        break;
    case 10:
        pEntry = &_EnvRender_aFogSettings[10];
        break;
    case 11:
        pEntry = &_EnvRender_aFogSettings[11];
        break;
    default:
        pEntry = &_EnvRender_aFogSettings[0];
        break;
    }
    return pEntry;
}

void EnvApplyFog(void)
{
    EnvFogSettings *pEntry = StadiumGetFogSettings();
    unsigned int color = StadiumGetFogColor() & 0xFFFFFF;
    float density = StadiumGetFogDensity();

    if (density > 0.0f) {
        LLFogSetType(pEntry->mUnknown8);
    } else {
        LLFogSetType(0);
    }
    if (InGameIsPlaying()) {
        LLFogSetViewport(GameVpt::GetViewport());
    }
    LLFogSetColor(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF);
    LLFogSetRange(pEntry->mUnknown0, pEntry->mUnknown4);
    LLFogSetDensity(density);
    LLFogEnable(1);
}

void EnvLayersInit(EnvObj *pObject)
{
    unsigned int i;

    ModelObjInit(&pObject->mUnknown24[2], 6);
    ModelObjSetModel(&pObject->mUnknown24[2], pObject->mUnknown20);
    ModelObjSetTextures(&pObject->mUnknown24[2], pObject->mUnknownE64, 1);
    ModelObjSetParamNop(&pObject->mUnknown24[2], 4);
    ModelObjSetFlags(&pObject->mUnknown24[2], 0x303);
    ModelObjSetFlagsNop(&pObject->mUnknown24[2], 0x60);
    ModelObjSetSwapStateFromFlags(&pObject->mUnknown24[2], 0);

    ModelObjInit(&pObject->mUnknown24[5], 6);
    ModelObjSetModel(&pObject->mUnknown24[5], pObject->mUnknown20);
    ModelObjSetTextures(&pObject->mUnknown24[5], pObject->mUnknownE64, 1);
    ModelObjSetParamNop(&pObject->mUnknown24[5], 4);
    ModelObjSetFlags(&pObject->mUnknown24[5], 0x303);
    ModelObjSetFlagsNop(&pObject->mUnknown24[5], 0x60);
    ModelObjSetSwapStateFromFlags(&pObject->mUnknown24[5], 0x200);

    ModelObjInit(&pObject->mUnknown24[6], 6);
    ModelObjSetModel(&pObject->mUnknown24[6], pObject->mUnknown20);
    ModelObjSetTextures(&pObject->mUnknown24[6], pObject->mUnknownE64, 1);
    ModelObjSetParamNop(&pObject->mUnknown24[6], 4);
    ModelObjSetFlags(&pObject->mUnknown24[6], 0x303);
    ModelObjSetFlagsNop(&pObject->mUnknown24[6], 0x60);
    ModelObjSetSwapStateFromFlags(&pObject->mUnknown24[6], 0x400);

    ModelObjInit(&pObject->mUnknown24[3], 6);
    ModelObjSetModel(&pObject->mUnknown24[3], pObject->mUnknown20);
    ModelObjSetTextures(&pObject->mUnknown24[3], pObject->mUnknownE64, 1);
    ModelObjSetParamNop(&pObject->mUnknown24[3], 4);
    ModelObjSetFlagsNop(&pObject->mUnknown24[3], 0x10);
    ModelObjSetSwapStateFromFlags(&pObject->mUnknown24[3], 1);
    ModelObjSetDepthOffset(&pObject->mUnknown24[3], 1.0f);
    ModelObjSetFlags(&pObject->mUnknown24[3], 0x303);

    ModelObjInit(&pObject->mUnknown24[0], 6);
    ModelObjSetModel(&pObject->mUnknown24[0], pObject->mUnknown20);
    ModelObjSetTextures(&pObject->mUnknown24[0], pObject->mUnknownE64, 1);
    ModelObjSetParamNop(&pObject->mUnknown24[0], 4);
    ModelObjSetFlagsNop(&pObject->mUnknown24[0], 0x60);
    ModelObjSetSwapStateFromFlags(&pObject->mUnknown24[0], 0x2000000);
    ModelObjSetFlags(&pObject->mUnknown24[0], 0x303);

    ModelObjInit(&pObject->mUnknown24[4], 6);
    ModelObjSetModel(&pObject->mUnknown24[4], pObject->mUnknown20);
    ModelObjSetTextures(&pObject->mUnknown24[4], pObject->mUnknownE64, 1);
    ModelObjSetParamNop(&pObject->mUnknown24[4], 4);
    ModelObjSetFlagsNop(&pObject->mUnknown24[4], 0x60);
    ModelObjSetSwapStateFromFlags(&pObject->mUnknown24[4], 0x4000000);
    ModelObjSetFlags(&pObject->mUnknown24[4], 0x303);

    ModelObjInit(&pObject->mUnknown24[1], 6);
    ModelObjSetModel(&pObject->mUnknown24[1], pObject->mUnknown20);
    ModelObjSetTextures(&pObject->mUnknown24[1], pObject->mUnknownE64, 1);
    ModelObjSetParamNop(&pObject->mUnknown24[1], 4);
    ModelObjSetFlagsNop(&pObject->mUnknown24[1], 0x60);
    ModelObjSetSwapStateFromFlags(&pObject->mUnknown24[1], 0x2000);
    ModelObjSetFlags(&pObject->mUnknown24[1], 0x800303);

    ModelObjInit(&pObject->mUnknown24[7], 6);
    ModelObjSetModel(&pObject->mUnknown24[7], pObject->mUnknown20);
    ModelObjSetTextures(&pObject->mUnknown24[7], pObject->mUnknownE64, 1);
    ModelObjSetParamNop(&pObject->mUnknown24[7], 4);
    ModelObjSetSwapStateFromFlags(&pObject->mUnknown24[7], 0x10000000);
    ModelObjSetFlags(&pObject->mUnknown24[7], 0x100502);

    ModelObjInit(&pObject->mUnknown24[8], 6);
    ModelObjSetModel(&pObject->mUnknown24[8], pObject->mUnknown20);
    ModelObjSetTextures(&pObject->mUnknown24[8], pObject->mUnknownE64, 1);
    ModelObjSetParamNop(&pObject->mUnknown24[8], 4);
    ModelObjSetSwapStateFromFlags(&pObject->mUnknown24[8], 0x20000000);
    ModelObjSetFlags(&pObject->mUnknown24[8], 0x20050A);

    for (i = 0; i < 9; i++) {
        ModelObjSetAmbientColor(&pObject->mUnknown24[i], 0, 1.0f, 1.0f, 1.0f, 0.51f);
        ModelObjSetAmbientColor(&pObject->mUnknown24[i], 1, 1.0f, 1.0f, 1.0f, 0.51f);
    }
    for (i = 0; i < 10; i++) {
        ModelObjInit(&pObject->mUnknown6E4[i], 6);
        ModelObjSetModel(&pObject->mUnknown6E4[i], pObject->mUnknown20);
        ModelObjSetTextures(&pObject->mUnknown6E4[i], pObject->mUnknownE64, 1);
        ModelObjSetParamNop(&pObject->mUnknown6E4[i], 4);
        ModelObjSetSwapState(&pObject->mUnknown6E4[i], i + 7);
        ModelObjSetFlags(&pObject->mUnknown6E4[i], 0x24050A);
        ModelObjSetAmbientColor(&pObject->mUnknown6E4[i], 0, 1.0f, 1.0f, 1.0f, 0.51f);
        ModelObjSetAmbientColor(&pObject->mUnknown6E4[i], 1, 1.0f, 1.0f, 1.0f, 0.51f);
    }
    pObject->mUnknown14 = 0;
}

void EnvLayersFree(EnvObj *pObject)
{
    unsigned int i;

    for (i = 0; i < 9; i++) {
        ModelObjReset(&pObject->mUnknown24[i]);
    }
    for (i = 0; i < 10; i++) {
        ModelObjReset(&pObject->mUnknown6E4[i]);
    }
}

int EnvDrawOverlay(EnvObjOverlay *pOwner)
{
    EnvObj *pObject = pOwner->mpUnknown14;
    int handle = ConGetCurrentContext();
    float alpha = 0.1f;

    MatSetStack(VptGetMatrixStack());
    MatPush();
    MatTranslate(&pObject->mUnknown4);
    ModelObjSetEyePos(&((EnvViewport *)VptManagerGetCurrentCamera(0))->mUnknown4);
    if (ScreenTintIsActive(1) == 0) {
        ModelObjStoreMatrix(&pObject->mUnknown24[0], handle);
        ModelObjDraw(&pObject->mUnknown24[0], handle);
        ModelObjStoreMatrix(&pObject->mUnknown24[8], handle);
        ModelObjDraw(&pObject->mUnknown24[8], handle);
    }
    if (StadiumCheckCamPastNearEnd()) {
        ModelObjSetAmbientColor(&pObject->mUnknown24[6], 0, 1.0f, 1.0f, 1.0f, alpha);
        ModelObjSetAmbientColor(&pObject->mUnknown24[6], 1, 1.0f, 1.0f, 1.0f, alpha);
        ModelObjStoreMatrix(&pObject->mUnknown24[6], handle);
        ModelObjDraw(&pObject->mUnknown24[6], handle);
    }
    if (StadiumCheckCamPastFarEnd()) {
        ModelObjSetAmbientColor(&pObject->mUnknown24[5], 0, 1.0f, 1.0f, 1.0f, alpha);
        ModelObjSetAmbientColor(&pObject->mUnknown24[5], 1, 1.0f, 1.0f, 1.0f, alpha);
        ModelObjStoreMatrix(&pObject->mUnknown24[5], handle);
        ModelObjDraw(&pObject->mUnknown24[5], handle);
    }
    MatSetStack(VptGetMatrixStack());
    MatPop();
    return 0;
}

int EnvDraw(EnvObj *pObject)
{
    int handle = ConGetCurrentContext();
    unsigned int i;

    MatSetStack(VptGetMatrixStack());
    MatPush();
    MatTranslate(&pObject->mUnknown4);
    ModelObjSetEyePos(&((EnvViewport *)VptManagerGetCurrentCamera(0))->mUnknown4);
    ModelObjStoreMatrix(&pObject->mUnknown24[4], handle);
    ModelObjDraw(&pObject->mUnknown24[4], handle);
    ModelObjStoreMatrix(&pObject->mUnknown24[1], handle);
    ModelObjDraw(&pObject->mUnknown24[1], handle);
    ModelObjStoreMatrix(&pObject->mUnknown24[2], handle);
    ModelObjDraw(&pObject->mUnknown24[2], handle);
    ModelObjSetDepthOffset(&pObject->mUnknown24[3], _EnvRender_fLayer3Value);
    ModelObjStoreMatrix(&pObject->mUnknown24[3], handle);
    ModelObjDraw(&pObject->mUnknown24[3], handle);
    if (!StadiumCheckCamPastNearEnd()) {
        ModelObjSetAmbientColor(&pObject->mUnknown24[6], 0, 1.0f, 1.0f, 1.0f, 0.51f);
        ModelObjSetAmbientColor(&pObject->mUnknown24[6], 1, 1.0f, 1.0f, 1.0f, 0.51f);
        ModelObjStoreMatrix(&pObject->mUnknown24[6], handle);
        ModelObjDraw(&pObject->mUnknown24[6], handle);
    }
    if (!StadiumCheckCamPastFarEnd()) {
        ModelObjSetAmbientColor(&pObject->mUnknown24[5], 0, 1.0f, 1.0f, 1.0f, 0.51f);
        ModelObjSetAmbientColor(&pObject->mUnknown24[5], 1, 1.0f, 1.0f, 1.0f, 0.51f);
        ModelObjStoreMatrix(&pObject->mUnknown24[5], handle);
        ModelObjDraw(&pObject->mUnknown24[5], handle);
    }
    if (ScreenTintIsActive(1) != 0) {
        ModelObjStoreMatrix(&pObject->mUnknown24[0], handle);
        ModelObjDraw(&pObject->mUnknown24[0], handle);
        ModelObjStoreMatrix(&pObject->mUnknown24[8], handle);
        ModelObjDraw(&pObject->mUnknown24[8], handle);
    }
    for (i = 0; i < 10; i++) {
        ModelObjStoreMatrix(&pObject->mUnknown6E4[i], handle);
        ModelObjDraw(&pObject->mUnknown6E4[i], handle);
    }
    MatSetStack(VptGetMatrixStack());
    MatPop();
    if (StadiumShowsMarkerBeams()) {
        FieldMarkerDrawBeams();
    }
    if (StadiumShowsMarkerArrows()) {
        FieldMarkerDrawArrows();
    }
    return 0;
}
}
