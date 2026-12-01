/* Draws on-field arrows as flat ribbons along a list of points, with an
   arrow head, block or ellipse end piece, width and brightness tapering
   along the arrow and an optional dashed body. */
#include "game/PlyrInfo.h"
#include "game/Point2.h"
#include "game/Vec3Magnitude.h"
#include "game/Vec2Add.h"
#include <dolphin/mtx.h>
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXVert.h>
#include <dolphin/gx/GXTev.h>

/* A trail of points drawn as a flat ribbon with an end piece selected by
   mType. The width and brightness are interpolated along the trail. */
struct ArrowPath {
    unsigned int mCount;
    int mUnknown4;
    Vec3_t *mpPoints;
    int mType;
    float mRadiusX;
    float mRadiusY;
    int mAngleOffset;
    float mWidth;
    unsigned char mColor[3];
    float mEndWidth;
    float mEndBrightness;
    unsigned char mDashed;
};

/* Fan vertex of ArrowDrawEllipseEnd; the 2D calls build its first two members. */
struct ArrowFanVertex {
    Point2_t mXY;
    float mZ;
    float mW;
};

extern "C" {
int MathSinCos(int angle, float *pFirst, float *pSecond);
float MathInvSqrt(float value);
void MatStore(Mtx44 m);
void TMRenderReset(void);
void TMRenderSetBlendMode(int a);
void TMRenderSetZRange(float a, float b);
void Vec3Normalize(Vec3_t *pOut, Vec3_t *pV);
void Vec3Scale(Vec3_t *pOut, Vec3_t *pV, float scale);
void Vec2FromAngle(Point2_t *pOut, int angle, float length);
int Vec3Equal(Vec3_t *pA, Vec3_t *pB, float epsilon);
void Vec3Add(Vec3_t *pOut, Vec3_t *pA, Vec3_t *pB);
void Vec3Lerp(Vec3_t *pOut, Vec3_t *pA, Vec3_t *pB, float t);
int LLFogEnable(int a);
void GXSetNumChans(int a);
void GXSetChanCtrl(int a, int b, int c, int d, int e, int f, int g);
void GXLoadPosMtxImm(Mtx44 m, int a);
void GXSetCurrentMtx(int a);

float ArrowGetWidth(ArrowPath *pTrail, unsigned int index)
{
    return pTrail->mWidth * ((pTrail->mEndWidth - 1.0f) * index / pTrail->mCount + 1.0f);
}

void ArrowGetColor(ArrowPath *pTrail, unsigned int index, unsigned char *pColor)
{
    float brightness = (pTrail->mEndBrightness - 1.0f) * index / pTrail->mCount + 1.0f;

    pColor[0] = (float)pTrail->mColor[0] * brightness;
    pColor[1] = (float)pTrail->mColor[1] * brightness;
    pColor[2] = (float)pTrail->mColor[2] * brightness;
}

/* Draws one quad of the ribbon at height 0 in the given colour. */
static inline void _ArrowDrawQuad(Vec3_t *pA, Vec3_t *pB, Vec3_t *pC,
                            Vec3_t *pD, unsigned char *pColor)
{
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(pA->mX, pA->mY, 0.0f);
    GXColor4u8(pColor[0], pColor[1], pColor[2], 200);
    GXPosition3f32(pB->mX, pB->mY, 0.0f);
    GXColor4u8(pColor[0], pColor[1], pColor[2], 200);
    GXPosition3f32(pC->mX, pC->mY, 0.0f);
    GXColor4u8(pColor[0], pColor[1], pColor[2], 200);
    GXPosition3f32(pD->mX, pD->mY, 0.0f);
    GXColor4u8(pColor[0], pColor[1], pColor[2], 200);
}

/* Draws the ribbon segment from point index - 1 to point index, joined to
   the segment drawn before it through pLeft and pRight. */
int ArrowDrawSegment(int unused, ArrowPath *pTrail, unsigned int index, Vec3_t *pLeft,
                Vec3_t *pRight)
{
    Vec3_t left1;
    Vec3_t left0;
    Vec3_t right1;
    Vec3_t right0;
    Vec3_t a1;
    Vec3_t a0;
    Vec3_t b1;
    Vec3_t b0;
    Vec3_t side;
    Vec3_t side0;
    Vec3_t side1;
    unsigned char color[3];
    float width0;
    float width1;
    float x;
    unsigned char i;

    width0 = ArrowGetWidth(pTrail, index - 1);
    width1 = ArrowGetWidth(pTrail, index);
    Vec3Sub(&side, &pTrail->mpPoints[index], &pTrail->mpPoints[index - 1]);
    x = side.mX;
    side.mX = side.mY;
    side.mY = -x;
    side.mZ = 0.0f;
    Vec3Normalize(&side, &side);
    Vec3Scale(&side0, &side, width0);
    Vec3Scale(&side1, &side, width1);
    Vec3Add(&left0, &pTrail->mpPoints[index - 1], &side0);
    Vec3Sub(&right0, &pTrail->mpPoints[index - 1], &side0);
    Vec3Add(&left1, &pTrail->mpPoints[index], &side1);
    Vec3Sub(&right1, &pTrail->mpPoints[index], &side1);
    ArrowGetColor(pTrail, index - 1, color);
    if (pTrail->mDashed) {
        for (i = 0; i < 15; i++) {
            Vec3Lerp(&a0, &left1, &left0, (i * 2) / 29.0f);
            Vec3Lerp(&b0, &right1, &right0, (i * 2) / 29.0f);
            Vec3Lerp(&a1, &left1, &left0, (i * 2 + 1) / 29.0f);
            Vec3Lerp(&b1, &right1, &right0, (i * 2 + 1) / 29.0f);
            _ArrowDrawQuad(&a1, &a0, &b0, &b1, color);
        }
    } else {
        _ArrowDrawQuad(&left1, &left0, &right0, &right1, color);
    }
    if (index < pTrail->mCount - 1) {
        _ArrowDrawQuad(&left1, pLeft, pRight, &right1, color);
    }
    pLeft->mX = left0.mX;
    pLeft->mY = left0.mY;
    pLeft->mZ = left0.mZ;
    pRight->mX = right0.mX;
    pRight->mY = right0.mY;
    pRight->mZ = right0.mZ;
    return 0;
}

/* Arrow head at point index. */
int ArrowDrawHead(int unused, ArrowPath *pTrail, unsigned int index)
{
    Vec3_t tip;
    Vec3_t left;
    Vec3_t right;
    Vec3_t direction;
    Vec3_t forward;
    unsigned char color[3];
    float width;
    float t;
    Vec3_t *pPoints;

    width = ArrowGetWidth(pTrail, index);
    ArrowGetColor(pTrail, index - 1, color);
    Vec3Sub(&direction, &pTrail->mpPoints[index], &pTrail->mpPoints[index - 1]);
    Vec3Normalize(&direction, &direction);
    width *= 3.0f;
    Vec3Scale(&forward, &direction, width);
    t = direction.mX;
    direction.mX = direction.mY;
    direction.mY = -t;
    direction.mZ = 0.0f;
    Vec3Normalize(&direction, &direction);
    Vec3Scale(&direction, &direction, width);
    Vec3Add(&tip, &pTrail->mpPoints[index], &forward);
    Vec3Add(&left, &pTrail->mpPoints[index], &direction);
    Vec3Sub(&right, &pTrail->mpPoints[index], &direction);
    pPoints = pTrail->mpPoints;
    _ArrowDrawQuad(&left, &tip, &right, &pPoints[index], color);
    return 0;
}

/* Rectangular cap at point index: 2 * width long and 4 * width across. */
int ArrowDrawBlockEnd(int unused, ArrowPath *pTrail, unsigned int index)
{
    Vec3_t corner0;
    Vec3_t corner1;
    Vec3_t corner2;
    Vec3_t corner3;
    Vec3_t base;
    Vec3_t direction;
    Vec3_t side;
    unsigned char color[3];
    float width;

    width = ArrowGetWidth(pTrail, index);
    ArrowGetColor(pTrail, index - 1, color);
    Vec3Sub(&direction, &pTrail->mpPoints[index], &pTrail->mpPoints[index - 1]);
    Vec3Normalize(&direction, &direction);
    Vec3Scale(&direction, &direction, width + width);
    Vec3Sub(&base, &pTrail->mpPoints[index], &direction);
    side.mX = -direction.mY;
    side.mY = direction.mX;
    side.mZ = 0.0f;
    Vec3Add(&corner1, &base, &side);
    Vec3Add(&corner0, &pTrail->mpPoints[index], &side);
    side.mX = direction.mY;
    side.mY = -direction.mX;
    side.mZ = 0.0f;
    Vec3Add(&corner3, &base, &side);
    Vec3Add(&corner2, &pTrail->mpPoints[index], &side);
    _ArrowDrawQuad(&corner0, &corner1, &corner3, &corner2, color);
    return 0;
}

/* Ellipse of radii mRadiusX and mRadiusY around point index, drawn as a
   fan of 30 vertices. */
int ArrowDrawEllipseEnd(int unused, ArrowPath *pTrail, unsigned int index)
{
    ArrowFanVertex vertex;
    unsigned char color[3];
    Point2_t center;
    float first;
    float second;
    float angle;
    float steps;
    float radius;
    float a;
    float b;
    int offset;
    int phase;

    ArrowGetColor(pTrail, index - 1, color);
    ArrowGetWidth(pTrail, index);
    center.mX = pTrail->mpPoints[index].mX;
    center.mY = pTrail->mpPoints[index].mY;
    a = pTrail->mRadiusX;
    b = pTrail->mRadiusY;
    offset = pTrail->mAngleOffset;
    vertex.mZ = 0.0f;
    vertex.mW = 1.0f;
    steps = 28.0f;
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 30);
    vertex.mXY.mX = center.mX;
    vertex.mXY.mY = center.mY;
    GXPosition3f32(vertex.mXY.mX, vertex.mXY.mY, vertex.mZ);
    GXColor4u8(color[0], color[1], color[2], 50);
    for (angle = 0.0f; angle <= steps; angle += 1.0f) {
        phase = angle * 360.0f / steps * (16777216.0f / 360.0f);
        MathSinCos(phase, &first, &second);
        radius = b * a * MathInvSqrt(a * a * second * second + b * b * first * first);
        Vec2FromAngle(&vertex.mXY, phase + offset, radius);
        Vec2Add(&vertex.mXY, &vertex.mXY, &center);
        GXPosition3f32(vertex.mXY.mX, vertex.mXY.mY, vertex.mZ);
        GXColor4u8(color[0], color[1], color[2], 50);
    }
    return 0;
}

/* Drops each point that lies on the point before it. */
void ArrowRemoveRepeatedPoints(ArrowPath *pTrail)
{
    unsigned int i;
    unsigned int j;
    unsigned int removed = 0;

    for (i = 0; i < pTrail->mCount - removed - 1; i++) {
        if (Vec3Equal(&pTrail->mpPoints[i], &pTrail->mpPoints[i + 1], 1e-7f)) {
            for (j = i + 1; j < pTrail->mCount - removed - 1; j++) {
                pTrail->mpPoints[j].mX = pTrail->mpPoints[j + 1].mX;
                pTrail->mpPoints[j].mY = pTrail->mpPoints[j + 1].mY;
                pTrail->mpPoints[j].mZ = pTrail->mpPoints[j + 1].mZ;
            }
            removed++;
        }
    }
    pTrail->mCount -= removed;
}

void ArrowDraw(ArrowPath *pTrail)
{
    Vec3_t left;
    Vec3_t right;
    Mtx44 view;
    unsigned int i;
    int state;

    if (pTrail->mCount == 0) {
        return;
    }
    TMRenderReset();
    ArrowRemoveRepeatedPoints(pTrail);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 1, 1, 2, 1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    MatStore(view);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(view, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    if (pTrail->mType == 3) {
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    } else {
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        TMRenderSetZRange(0.01f, 0.01f);
    }
    TMRenderSetBlendMode(2);
    state = LLFogEnable(0);
    if (pTrail->mType == 0) {
        ArrowDrawHead(0, pTrail, pTrail->mCount - 1);
    } else if (pTrail->mType == 1) {
        ArrowDrawBlockEnd(0, pTrail, pTrail->mCount - 1);
    } else if (pTrail->mType == 2) {
        ArrowDrawEllipseEnd(0, pTrail, pTrail->mCount - 1);
    } else if (pTrail->mType == 3) {
        ArrowDrawHead(0, pTrail, pTrail->mCount - 1);
    }
    for (i = pTrail->mCount - 1; i != 0; i--) {
        ArrowDrawSegment(0, pTrail, i, &left, &right);
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    TMRenderSetZRange(0.0f, 1.0f);
    TMRenderSetBlendMode(1);
    LLFogEnable(state);
}
}
