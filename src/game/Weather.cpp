/* Level weather: keeps a box of falling particles (spinning textured flakes
   or line streaks, by the level's weather mode) that drift with the wind and leave
   splash records when they wrap, and draws that box tiled over the part of
   the field the camera sees. */
#include "engine/animTexLib.h"
#include "game/ParticleSys.h"
#include "engine/viewport.h"
#include "engine/vptmanager.h"
#include "game/Object_80039F5C.h"
#include <string.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/mtx.h>
#include <math.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXPixel.h>

struct WeatherParticle_t {
  Vector_80039F5C mUnknown0;
  GXColor mUnknownC;
};
struct WeatherBounds_t {
  float mUnknown0[3];
  unsigned char mUnknownC[4];
  float mUnknown10[3];
};
struct WeatherCameraView_t {
  unsigned char mUnknown0[4];
  Vector_80039F5C mUnknown4;
  unsigned char mUnknown10[0x10];
  float mUnknown20;
  unsigned char mUnknown24[4];
  Viewport_t *mUnknown28;
  unsigned char mUnknown2C[0x70];
  int mUnknown9C;
  unsigned char mUnknownA0[0x64];
  Vector_80039F5C mUnknown104;
  unsigned char mUnknown110[0x3C];
  Vector_80039F5C mUnknown14C;
  unsigned char mUnknown158[0xDF4];
  Vector_80039F5C mUnknownF4C;
};
extern "C" {
static float _Weather_afCellBox[2][4] = {{0.0f, 0.0f, 0.0f, 0.0f}, {16.0f, 16.0f, 8.0f, 0.0f}};
static Vector_80039F5C _Weather_vDrift = {0.0f, 0.0f, 0.0f};
static Vector_80039F5C _Weather_avRepeatSteps[4] = {
    {0.0f, 0.0f, 0.0f}, {-1.0f, -1.0f, 1.0f}, {1.0f, -1.0f, 0.0f}, {-1.0f, 1.0f, 1.0f}};
static Vector_80039F5C _Weather_avCornerOffsets[4] = {
    {-0.12f, -0.12f, 0.0f}, {-0.12f, 0.12f, 0.0f}, {0.12f, 0.12f, 0.0f}, {0.12f, -0.12f, 0.0f}};
static Vector_80039F5C _Weather_avLineEnds[2] = {{0.0f, 0.0f, -0.05f}, {0.0f, 0.0f, 0.05f}};
static int _Weather_iSpinAngle = 0;
static int _Weather_iRepeatSpin = 0x400000;
static unsigned int _Weather_uParticleCount = 96;
static float _Weather_fWindScale = 0.285f;
static float _Weather_fLastWind = 0.0f;
static float _Weather_afTexCoords[8];
static Mtx44 _Weather_afViewMatrix;
static WeatherParticle_t _Weather_aParticles[96];
static WeatherParticle_t _Weather_aSplashes[96];
static unsigned int _Weather_uRepeats;
static unsigned int _Weather_uCellsDrawn;
static unsigned int _Weather_uCloseRepeats;
static int _Weather_iMode;
static float _Weather_fFallSpeed;
static unsigned char _Weather_uParticleAlpha;
static unsigned char _Weather_uSplashAlpha;
static unsigned char _Weather_uSplashFade;
static unsigned char _Weather_auFlakeColor[4];
static unsigned char _Weather_auStreakColor[4];
static unsigned char _Weather_auSplashColor[4];
static AnimTex_t *_Weather_pAnimTex;
static int _Weather_iDrawPass;
float SyncRandGetFloat(int);
void DCFlushRange(void *, int);
void DCStoreRange(void *, int);
void MatSetStack(int);
void MatPushUnit(void);
void MatPop(void);
void MatPush(void);
void MatTranslate(void *);
void MatRotZ(int);
void Vec3Mat34Mul(void *, void *);
float *MatGetCurMatrixPtr(void);
void GXLoadPosMtxImm(float *, int);
float *MatInvertRigid(void);
int ScrmIsFieldFlipped(void);
int StadiumGetWindDir(void);
void Vec2FromAngle(void *, int, float);
void Vec3Add(void *, void *, void *);
void MatCat(void *);
void TMClipMatrix(int);
unsigned int TMClipBBox(void *, void *, int);
void WeatherDrawLines(unsigned int);
void WeatherDrawQuads(unsigned int);
int StadiumGetWeatherMode(void);
int StadiumGetVenue(void);
float StadiumGetPrecipLevel(void);
float StadiumGetWindLevel(void);
void MatGetSlot(int, void *);
void TMClipProjection(int);
void MatCatSlot(int);
void MatStore(void *);
void GXSetNumChans(int);
void GXSetChanCtrl(int, int, int, int, int, int, int);

void WeatherInitParticles(WeatherParticle_t *entry, unsigned int count) {
  unsigned char *color = _Weather_auFlakeColor;
  _Weather_pAnimTex = ParticleSysGetAnimTex(0);
  if (_Weather_iMode == 2)
    color = _Weather_auStreakColor;
  for (unsigned int i = 0; i < count; ++i, ++entry) {
    entry->mUnknown0.mX = SyncRandGetFloat(1) * 15.9999f;
    entry->mUnknown0.mY = SyncRandGetFloat(1) * 15.9999f;
    entry->mUnknown0.mZ = SyncRandGetFloat(1) * 7.9999f;
    entry->mUnknownC.r = color[0];
    entry->mUnknownC.g = color[1];
    entry->mUnknownC.b = color[2];
    entry->mUnknownC.a = _Weather_uParticleAlpha;
  }
  _Weather_afTexCoords[0] = _Weather_pAnimTex->mGX.mFrames[0].mU0;
  _Weather_afTexCoords[1] = _Weather_pAnimTex->mGX.mFrames[0].mV0;
  _Weather_afTexCoords[2] = _Weather_pAnimTex->mGX.mFrames[0].mU0;
  _Weather_afTexCoords[3] = _Weather_pAnimTex->mGX.mFrames[0].mV1;
  _Weather_afTexCoords[4] = _Weather_pAnimTex->mGX.mFrames[0].mU1;
  _Weather_afTexCoords[5] = _Weather_pAnimTex->mGX.mFrames[0].mV1;
  _Weather_afTexCoords[6] = _Weather_pAnimTex->mGX.mFrames[0].mU1;
  _Weather_afTexCoords[7] = _Weather_pAnimTex->mGX.mFrames[0].mV0;
  DCFlushRange(_Weather_afTexCoords, 32);
}
void WeatherUpdateParticles(WeatherParticle_t *entries, unsigned int count, float speed,
                 float step) {
  MatSetStack(VptGetMatrixStack());
  MatPushUnit();
  MatTranslate(&_Weather_vDrift);
  MatRotZ(_Weather_iSpinAngle);
  for (unsigned int i = 0; i < count; ++i) {
    WeatherParticle_t *entry = &entries[i];
    entry->mUnknown0.mZ += speed * step;
    if (!(entry->mUnknown0.mZ > 0.0f)) {
      Vec3Mat34Mul(&_Weather_aSplashes[i], &entry->mUnknown0);
      _Weather_aSplashes[i].mUnknownC.r = _Weather_auSplashColor[0];
      _Weather_aSplashes[i].mUnknownC.g = _Weather_auSplashColor[1];
      _Weather_aSplashes[i].mUnknownC.b = _Weather_auSplashColor[2];
      _Weather_aSplashes[i].mUnknownC.a = _Weather_uSplashAlpha;
      _Weather_aSplashes[i].mUnknown0.mZ = 0.0f;
      entry->mUnknown0.mZ += 8.0f;
    } else if (!(entry->mUnknown0.mZ <= 8.0f)) {
      Vec3Mat34Mul(&_Weather_aSplashes[i], &entry->mUnknown0);
      _Weather_aSplashes[i].mUnknownC.r = _Weather_auSplashColor[0];
      _Weather_aSplashes[i].mUnknownC.g = _Weather_auSplashColor[1];
      _Weather_aSplashes[i].mUnknownC.b = _Weather_auSplashColor[2];
      _Weather_aSplashes[i].mUnknown0.mZ = 0.0f;
      _Weather_aSplashes[i].mUnknownC.a = 0;
      entry->mUnknown0.mZ -= 8.0f;
    } else
      entry->mUnknownC.a = _Weather_uParticleAlpha;
    if (_Weather_aSplashes[i].mUnknownC.a) {
      int decay = (int)(_Weather_uSplashFade * step);
      if (_Weather_aSplashes[i].mUnknownC.a > decay)
        _Weather_aSplashes[i].mUnknownC.a -= decay;
      else
        _Weather_aSplashes[i].mUnknownC.a = 0;
    }
  }
  MatPop();
  DCStoreRange(_Weather_aParticles, _Weather_uParticleCount * 16);
  DCStoreRange(_Weather_aSplashes, _Weather_uParticleCount * 16);
}
void WeatherSetDrawPass(int mode) {
  if (_Weather_iDrawPass == mode)
    return;
  if (mode == 0) {
    GXSetArray(GX_VA_POS, _Weather_aParticles, 16);
    GXSetArray(GX_VA_CLR0, &_Weather_aParticles[0].mUnknownC, 16);
    GXSetArray(GX_VA_TEX0, _Weather_afTexCoords, 8);
    if (_Weather_iMode == 2) {
      GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
      GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
      GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    } else {
      GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
      GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
      GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    }
    GXSetNumTevStages(1);
  } else if (mode == 1) {
    GXSetArray(GX_VA_POS, _Weather_aSplashes, 16);
    GXSetArray(GX_VA_CLR0, &_Weather_aSplashes[0].mUnknownC, 16);
    GXSetArray(GX_VA_TEX0, _Weather_afTexCoords, 8);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetNumTevStages(1);
  }
  _Weather_iDrawPass = mode;
}
void WeatherLoadCornerMatrices(int mode) {
  Vector_80039F5C *offset;
  float *matrix;
  if (mode == 1 || _Weather_iMode == 1) {
    matrix = MatGetCurMatrixPtr();
    float saved[3];
    saved[0] = matrix[3];
    saved[1] = matrix[7];
    saved[2] = matrix[11];
    offset = _Weather_avCornerOffsets;
    int slot = 3;
    for (int i = 0; i <= 3; ++i) {
      matrix[3] = saved[0] + offset[i].mX;
      matrix[7] = saved[1] + offset[i].mY;
      matrix[11] = saved[2] + offset[i].mZ;
      GXLoadPosMtxImm(matrix, slot);
      slot += 3;
    }
    matrix[3] = saved[0];
    matrix[7] = saved[1];
    matrix[11] = saved[2];
  } else {
    offset = _Weather_avLineEnds;
    MatPush();
    MatTranslate(&offset[0]);
    GXLoadPosMtxImm(MatGetCurMatrixPtr(), 3);
    MatPop();
    MatPush();
    MatTranslate(&offset[1]);
    GXLoadPosMtxImm(MatGetCurMatrixPtr(), 6);
    MatPop();
  }
}
void WeatherGetViewExtent(float *matrix, Vector_80039F5C *out, float depth) {
  out->mX = ((-matrix[2] + matrix[14]) * depth) / matrix[0];
  out->mY = ((-matrix[6] + matrix[14]) * depth) / matrix[5];
  out->mZ = depth;
}
void WeatherGetFrustumBounds(float *matrix, WeatherBounds_t *bounds, float a, float b) {
  MatSetStack(VptGetMatrixStack());
  MatPush();
  MatInvertRigid();
  Vector_80039F5C low, high, point, transformed;
  WeatherGetViewExtent(matrix, &low, a);
  WeatherGetViewExtent(matrix, &high, b);
  bounds->mUnknown0[0] = bounds->mUnknown0[1] = bounds->mUnknown0[2] = 10000.0f;
  bounds->mUnknown10[0] = bounds->mUnknown10[1] = bounds->mUnknown10[2] =
      -10000.0f;
  for (unsigned int i = 0; i <= 7; ++i) {
    Vector_80039F5C *v = (i & 4) ? &high : &low;
    point.mX = v->mX;
    if ((i & 1) == 0)
      point.mX = -point.mX;
    point.mY = v->mY;
    if (!(i & 2))
      point.mY = -point.mY;
    point.mZ = v->mZ;
    Vec3Mat34Mul(&transformed, &point);
    if (!(transformed.mZ >= bounds->mUnknown0[2]))
      bounds->mUnknown0[2] = transformed.mZ;
    if (!(transformed.mZ <= bounds->mUnknown10[2]))
      bounds->mUnknown10[2] = transformed.mZ;
    if (!(transformed.mY >= bounds->mUnknown0[1]))
      bounds->mUnknown0[1] = transformed.mY;
    if (!(transformed.mY <= bounds->mUnknown10[1]))
      bounds->mUnknown10[1] = transformed.mY;
    if (!(transformed.mX >= bounds->mUnknown0[0]))
      bounds->mUnknown0[0] = transformed.mX;
    if (!(transformed.mX <= bounds->mUnknown10[0]))
      bounds->mUnknown10[0] = transformed.mX;
  }
  MatPop();
}
void WeatherGetDrawBounds(WeatherBounds_t *bounds, float *matrix,
                 Vector_80039F5C *position) {
  int special = 0;
  WeatherCameraView_t *view = (WeatherCameraView_t *)VptManagerGetCurrentCamera(0);
  Viewport_t *object = view->mUnknown28;
  position->mX = view->mUnknown4.mX;
  position->mY = view->mUnknown4.mY;
  position->mZ = view->mUnknown4.mZ;
  Vector_80039F5C point;
  switch (view->mUnknown9C) {
  case 14:
    point.mX = view->mUnknown14C.mX;
    point.mY = view->mUnknown14C.mY;
    point.mZ = view->mUnknown14C.mZ;
    if (ScrmIsFieldFlipped()) {
      point.mX = -point.mX;
      point.mY = -point.mY;
    }
    special = 1;
    break;
  case 15:
    point.mX = view->mUnknown104.mX;
    point.mY = view->mUnknown104.mY;
    point.mZ = view->mUnknown104.mZ;
    special = 1;
    break;
  case 17:
    if (!(view->mUnknown20 >= 30.0f)) {
      point.mX = view->mUnknownF4C.mX;
      point.mY = view->mUnknownF4C.mY;
      point.mZ = view->mUnknownF4C.mZ;
      special = 1;
    }
    break;
  }
  float depth = !(view->mUnknown20 <= 55.0f) ? -16.0f : -32.0f;
  unsigned int count;
  if (special) {
    count = _Weather_uCloseRepeats;
    bounds->mUnknown0[0] = point.mX - 16.0f;
    bounds->mUnknown10[0] = point.mX + 16.0f;
    bounds->mUnknown0[1] = point.mY - 16.0f;
    bounds->mUnknown10[1] = point.mY + 16.0f;
    bounds->mUnknown10[2] = bounds->mUnknown0[2] = 0.0f;
  } else {
    WeatherGetFrustumBounds(matrix, bounds, -object->mUnknown232,
                -object->mUnknown232 + depth);
    count = 1;
  }
  _Weather_uRepeats = count;
}
void WeatherUpdateDrift(float a, float b, float step) {
  Vector_80039F5C v;
  Vec2FromAngle(&v, StadiumGetWindDir(), (a * b) * step);
  v.mZ = 0.0f;
  Vec3Add(&_Weather_vDrift, &_Weather_vDrift, &v);
  float *position = &_Weather_vDrift.mX;
  for (int i = 0; i < 2; ++i) {
    if (!(position[i] < 8.0f))
      position[i] = -8.0f;
    else if (!(position[i] >= -8.0f))
      position[i] = 8.0f;
  }
  if (_Weather_iMode == 2 && !(fabsf(_Weather_fLastWind - a) <= 0.1f)) {
    _Weather_fLastWind = a;
    _Weather_avLineEnds[0].mX = v.mX * 0.5f;
    _Weather_avLineEnds[0].mY = v.mY * 0.5f;
    _Weather_avLineEnds[1].mX = -v.mX * 0.5f;
    _Weather_avLineEnds[1].mY = -v.mY * 0.5f;
  }
}
void WeatherUpdateSpin(float a, float step) {
  switch (_Weather_iMode) {
  case 1:
    _Weather_iSpinAngle += (int)((a * 20480.0f + 4096.0f) * step);
    break;
  case 2:
    _Weather_iSpinAngle = 0;
    break;
  }
}
void WeatherDrawCell(float x, float y, float z) {
  Vector_80039F5C point;
  point.mX = x;
  point.mY = y;
  point.mZ = z;
  MatPush();
  MatTranslate(&point);
  MatPush();
  MatCat(_Weather_afViewMatrix);
  TMClipMatrix(0);
  unsigned int flags = TMClipBBox(_Weather_afCellBox, 0, 0) & 63;
  if (!flags) {
    WeatherSetDrawPass(0);
    if (_Weather_uRepeats > 1) {
      for (unsigned int i = 0; i < _Weather_uRepeats; ++i) {
        WeatherLoadCornerMatrices(0);
        if (_Weather_iMode == 2)
          WeatherDrawLines(_Weather_uParticleCount);
        else
          WeatherDrawQuads(_Weather_uParticleCount);
        if (_Weather_iMode == 1)
          MatRotZ(_Weather_iRepeatSpin);
        else
          MatTranslate(&_Weather_avRepeatSteps[i]);
      }
    } else {
      WeatherLoadCornerMatrices(0);
      if (_Weather_iMode == 2)
        WeatherDrawLines(_Weather_uParticleCount);
      else
        WeatherDrawQuads(_Weather_uParticleCount);
    }
    ++_Weather_uCellsDrawn;
  }
  MatPop();
  if (!flags && !(z > 0.0f)) {
    WeatherSetDrawPass(1);
    WeatherLoadCornerMatrices(1);
    WeatherDrawQuads(_Weather_uParticleCount);
  }
  MatPop();
}
void WeatherInit(void) {
  _Weather_iMode = StadiumGetWeatherMode();
  _Weather_fLastWind = 0.0f;
  if (_Weather_iMode) {
    switch (_Weather_iMode) {
    case 2:
      if (StadiumGetVenue() == 2) {
        _Weather_uParticleAlpha = 20;
        _Weather_uSplashAlpha = 20;
        _Weather_fFallSpeed = -0.3f;
        _Weather_uSplashFade = 8;
        _Weather_uParticleCount = 10;
      } else {
        _Weather_uParticleAlpha = 100;
        _Weather_uSplashAlpha = 100;
        _Weather_fFallSpeed = -0.3f;
        _Weather_uSplashFade = 8;
        _Weather_uParticleCount = 96;
      }
      _Weather_auStreakColor[0] = 120;
      _Weather_auStreakColor[1] = 120;
      _Weather_auStreakColor[2] = 120;
      _Weather_auSplashColor[0] = 180;
      _Weather_auSplashColor[1] = 180;
      _Weather_auSplashColor[2] = 180;
      _Weather_uCloseRepeats = 1;
      break;
    case 1:
      _Weather_fFallSpeed = -0.05f;
      _Weather_uParticleAlpha = 120;
      _Weather_uSplashAlpha = 120;
      _Weather_uSplashFade = 2;
      _Weather_auFlakeColor[0] = 255;
      _Weather_auFlakeColor[1] = 255;
      _Weather_auFlakeColor[2] = 255;
      _Weather_auSplashColor[0] = 255;
      _Weather_auSplashColor[1] = 255;
      _Weather_auSplashColor[2] = 255;
      _Weather_uCloseRepeats = 4;
      _Weather_uParticleCount = 96;
      break;
    }
    WeatherInitParticles(_Weather_aParticles, 96);
  }
  memset(_Weather_aSplashes, 0, 0x600);
  _Weather_vDrift.mX = _Weather_vDrift.mY = _Weather_vDrift.mZ = 0.0f;
}
void WeatherShutdown(void) { _Weather_iMode = 0; }
void WeatherUpdate(float step) {
  if (!_Weather_iMode)
    return;
  float value = StadiumGetPrecipLevel();
  switch (_Weather_iMode) {
  case 2:
    _Weather_uParticleCount = (unsigned int)(value * 96.0f);
    break;
  case 1:
    _Weather_uParticleCount = (unsigned int)(value * 96.0f);
    break;
  }
  float a = StadiumGetWindLevel();
  WeatherUpdateDrift(a, _Weather_fWindScale, step);
  WeatherUpdateSpin(a, step);
  WeatherUpdateParticles(_Weather_aParticles, 96, _Weather_fFallSpeed, step);
}
void WeatherRender(void) {
  if (!_Weather_iMode)
    return;
  _Weather_iDrawPass = -1;
  GXLoadTlut(&_Weather_pAnimTex->mGX.mTlutObj, 0);
  GXLoadTexObj(&_Weather_pAnimTex->mGX.mTexObj, GX_TEXMAP0);
  MatSetStack(VptGetMatrixStack());
  Mtx44 matrix;
  MatGetSlot(2, matrix);
  TMClipProjection(0);
  MatPushUnit();
  MatCatSlot(3);
  MatTranslate(&_Weather_vDrift);
  WeatherBounds_t bounds;
  int range[3][2];
  Vector_80039F5C position;
  WeatherGetDrawBounds(&bounds, matrix[0], &position);
  MatPop();
  range[0][0] = (int)((bounds.mUnknown0[0] - 15.0f) * 0.0625f);
  range[1][0] = (int)((bounds.mUnknown0[1] - 15.0f) * 0.0625f);
  range[2][0] = (int)(bounds.mUnknown0[2] * 0.125f);
  range[0][1] = (int)((bounds.mUnknown10[0] + 15.0f) * 0.0625f);
  range[1][1] = (int)((bounds.mUnknown10[1] + 15.0f) * 0.0625f);
  range[2][1] = (int)((bounds.mUnknown10[2] + 7.0f) * 0.125f);
  if (range[2][0] < 0)
    range[2][0] = 0;
  if (range[2][1] < 0)
    range[2][1] = 0;
  _Weather_uCellsDrawn = 0;
  MatPushUnit();
  MatTranslate(&_Weather_vDrift);
  MatRotZ(_Weather_iSpinAngle);
  MatStore(_Weather_afViewMatrix);
  MatPop();
  GXInvalidateVtxCache();
  GXClearVtxDesc();
  GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
  GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
  GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
  GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
  GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
  GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
  GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 1, 1, 0, 0, 2);
  GXSetNumTexGens(1);
  GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
  for (int z = range[2][0]; z <= range[2][1]; ++z)
    for (int x = range[0][0]; x <= range[0][1]; ++x)
      for (int y = range[1][0]; y <= range[1][1]; ++y)
        if (_Weather_uCellsDrawn <= 21)
          WeatherDrawCell((float)(x * 16), (float)(y * 16), (float)(z * 8));
  GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
  GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
  GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
}
}
