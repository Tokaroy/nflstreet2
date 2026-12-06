/* Glow and trail rendering: projects each glow to the screen, tests it against
   the field depth, draws its flare and ghost quads, draws the players' particle
   trails, and loads and frees the glow textures that GlowTrail.cpp uses. */
#include "engine/viewport.h"
#include "game/Glow.h"
#include "game/ParticleTrail.h"
#include "engine/texfile.h"
#include "game/ResLoad.h"
#include "game/GameOptions.h"
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXVert.h>
#include <dolphin/mtx.h>
#include <dolphin/os/OSCache.h>
#include <math.h>
#include <stddef.h>

extern "C" {
void TMRenderReset(void);
void TMRenderSetBlendMode(int);
void MatSetStack(int);
void MatPush(void);
void MatPushUnit(void);
void MatPop(void);
void MatCatSlot(int);
void MatLoadSlot(int);
Mtx44Ptr MatGetCurMatrixPtr(void);
void MatStore(Mtx44);
void GXSetProjection(Mtx44, int);
void GXGetProjectionv(float *);
float Vec3DotProduct(void *, void *);
void Vec2Lerp(float *, float *, float *, float);
void Vec3Mat33Mul(Vec3_t *, Vec3_t *);
void Vec4Mat44Mul(float *, float *);
float SyncRandGetFloat(int);
unsigned char ParticleTrailIsEnabled(void);
GlowTexture_t *GlowGetTexture(int);
void GlowTransformPoint(Vec3_t *, Vec3_t *);
int GlibGetWidescreenMode(void);
int GlibGetScreenLetterBoxHeight(void);
int GlibGetScreenHeight(void);
unsigned int FieldMarkerReadDepth(float, float);
int TexGetNumMaterials(void *);
int TexGetNumPalettes(void *);
void TMTextureTexNew(void *, void *, int, int, int, int, int, int);
void TMTextureClutNew(void *, void *, int, int, int);
void TMTextureTexDelete(void *);
void TMTextureClutDelete(void *);
float GlowProject(float *, Vec3_t *);
static float _GlowRender_ScreenCenter[2] = {0.0f, 0.0f};
extern ParticleTrailColor_t gParticleTrail_aPointColors[];
}

extern "C" {
void ParticleTrailDraw(ParticleTrailSet_t *p)
{
    if (!ParticleTrailIsEnabled()) return;
    ParticleTrailColor_t color;
    Mtx44 matrix;
    TMRenderReset();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, 1, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    MatStore(matrix);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(matrix, 0);
    if (p->mUnknown23C) TMRenderSetBlendMode(6);
    else TMRenderSetBlendMode(2);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    color = p->mUnknown240;
    for (unsigned int i = 0; i <= 3; ++i) {
        ParticleTrail_t *trail = &p->mTrails[i];
        if (trail->mCount > 1) {
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, (unsigned short)(trail->mCount + 2));
            color.mUnknownC = p->mUnknown240.mUnknownC;
            int toggle = trail->mToggle;
            GXPosition3f32(trail->mSource[toggle].mX, trail->mSource[toggle].mY, trail->mSource[toggle].mZ);
            GXColor4u8((unsigned char)(color.mUnknown0 * 255.0f), (unsigned char)(color.mUnknown4 * 255.0f),
                       (unsigned char)(color.mUnknown8 * 255.0f), (unsigned char)(color.mUnknownC * 255.0f));
            toggle = !toggle;
            GXPosition3f32(trail->mSource[toggle].mX, trail->mSource[toggle].mY, trail->mSource[toggle].mZ);
            GXColor4u8((unsigned char)(color.mUnknown0 * 255.0f), (unsigned char)(color.mUnknown4 * 255.0f),
                       (unsigned char)(color.mUnknown8 * 255.0f), (unsigned char)(color.mUnknownC * 255.0f));
            for (unsigned int j = 0; j < trail->mCount; ++j) {
                if (p->mUnknown23C) {
                    ParticleTrailColor_t *entry = &gParticleTrail_aPointColors[j];
                    color.mUnknown0 = entry->mUnknown0;
                    color.mUnknown4 = entry->mUnknown4;
                    color.mUnknown8 = entry->mUnknown8;
                    color.mUnknownC = (entry->mUnknownC - j * (entry->mUnknownC / trail->mCount)) * p->mUnknown230;
                } else {
                    float alpha = p->mUnknown240.mUnknownC;
                    color.mUnknownC = (alpha - j * (alpha / trail->mCount)) * p->mUnknown230;
                }
                GXPosition3f32(trail->mPoints[trail->mHead].mX, trail->mPoints[trail->mHead].mY, trail->mPoints[trail->mHead].mZ);
                GXColor4u8((unsigned char)(color.mUnknown0 * 255.0f),
                           (unsigned char)(color.mUnknown4 * 255.0f),
                           (unsigned char)(color.mUnknown8 * 255.0f),
                           (unsigned char)(color.mUnknownC * 255.0f));
                trail->mHead++;
                trail->mHead %= 8;
            }
        }
    }
    GXClearVtxDesc();
    TMRenderSetBlendMode(1);
}

// Project the glow, test visibility, and draw its flare and ghost images.
void GlowRender(Glow_t *p)
{
    float projected[4];
    float saved[7];
    Vec3_t corners[4];
    Vec3_t facing;
    float angle = 1.0f;
    float size = 0.0f;
    Vec3_t axis = {0.0f, 0.0f, -1.0f};
    Vec3_t position;
    Mtx44 projection;
    GXGetProjectionv(saved);
    float screen[2], center[2];
    float visibility = GlowProject(projected, &p->mUnknown18);
    screen[0] = projected[0];
    screen[1] = projected[1];
    if (p->mUnknown4 == 1) {
        MatSetStack(VptGetMatrixStack());
        MatPush();
        MatLoadSlot(3);
        Vec3Mat33Mul(&facing, &p->mUnknown24);
        angle = Vec3DotProduct(&facing, &axis);
        if (angle < 0.0f) angle = 0.0f;
        MatPop();
    }
    if (p->mUnknown34) {
        if (++p->mUnknown35 >= p->mUnknown34) {
            p->mUnknown35 = 0;
            GlowElement_t *record = p->mUnknown0;
            float value = SyncRandGetFloat(1) * (p->mUnknown30 + p->mUnknown30) - p->mUnknown30 + 1.0f;
            if (value > p->mUnknown0->mUnknown14) value = p->mUnknown0->mUnknown14;
            else value = SyncRandGetFloat(1) * (p->mUnknown30 + p->mUnknown30) - p->mUnknown30 + 1.0f;
            record->mUnknown14 = value;
        }
    }
    if (p->mUnknown11) p->mUnknown14 += p->mUnknown38;
    else p->mUnknown14 -= p->mUnknown38;
    p->mUnknown14 = p->mUnknown14 < 0.0f ? 0.0f : (p->mUnknown14 > 1.0f ? 1.0f : p->mUnknown14);
    if (p->mUnknown14 != 0.0f) {
        float alpha = p->mUnknown0->mUnknown14 * (angle * 0.95f + 0.050000011920928955f) * visibility * p->mUnknown14;
        alpha = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
        int previous = -1;
        // FAKEMATCH: the ghost byte offset is a hand-stepped cursor recomputed in the for-step instead of
        // &p->mUnknown3C[i]; loop strength reduction then reduces only the for-step copy, as in the target.
        unsigned int ghostOffset = offsetof(Glow_t, mUnknown3C);
        for (unsigned int i = 0; i <= p->mUnknown36; ++i, ghostOffset = i * sizeof(GlowGhost_t) + offsetof(Glow_t, mUnknown3C)) {
            GlowElement_t *record;
            if (i == p->mUnknown36) {
                record = p->mUnknown0;
                Vec2Lerp(center, screen, _GlowRender_ScreenCenter, 1.0f);
            } else {
                GlowGhost_t *ghost = reinterpret_cast<GlowGhost_t *>((char *)p + ghostOffset);
                // FAKEMATCH: the record is read through the integer sum offset + p instead of ghost->mUnknown0; it only sets
                // the operand order of the indexed load.
                record = *reinterpret_cast<GlowElement_t **>(ghostOffset + (size_t)p);
                Vec2Lerp(center, screen, _GlowRender_ScreenCenter, ghost->mUnknown4);
            }
            GlowTexImage_t *image = &GlowGetTexture(record->mUnknown0)->mUnknown10;
            if (record->mUnknown0 != previous) {
                if (image->mUnknown54) {
                    GXLoadTlut((GXTlutObj *)(image->mUnknown2C + 4), 0);
                    GXInitTexObjTlut((GXTexObj *)image->mUnknown0, 0);
                }
                GXLoadTexObj((GXTexObj *)image->mUnknown0, GX_TEXMAP0);
            }
            previous = record->mUnknown0;
            switch (p->mUnknownC) {
            case 2:
                GXSetZCompLoc(GX_DISABLE);
                GXSetZMode(GX_ENABLE, GX_LEQUAL, GX_DISABLE);
                break;
            case 1:
                GXSetZCompLoc(GX_DISABLE);
                GXSetZMode(GX_DISABLE, GX_ALWAYS, GX_DISABLE);
                break;
            default:
                GXSetZCompLoc(GX_DISABLE);
                GXSetZMode(GX_DISABLE, GX_ALWAYS, GX_DISABLE);
                break;
            }
            size = (angle * 0.45f + 0.55f) * record->mUnknown4;
            float halfSize = size * 0.5f;
            if (p->mUnknown8 == 1 && i == p->mUnknown36) {
                GXSetProjectionv(saved);
                GlowTransformPoint(&position, &p->mUnknown18);
                corners[0].mX = position.mX - halfSize;
                corners[0].mY = position.mY - halfSize;
                corners[0].mZ = position.mZ;
                corners[1].mX = position.mX - halfSize;
                corners[1].mY = position.mY + halfSize;
                corners[1].mZ = position.mZ;
                corners[2].mX = position.mX + halfSize;
                corners[2].mY = position.mY - halfSize;
                corners[2].mZ = position.mZ;
                corners[3].mX = position.mX + halfSize;
                corners[3].mY = position.mY + halfSize;
                corners[3].mZ = position.mZ;
            } else {
                C_MTXOrtho(projection, 240.0f, -240.0f, -320.0f, 320.0f, 1.0f, 1250.0f);
                projection[0][3] = 0.0f;
                projection[1][3] = 0.0f;
                projection[2][3] = 0.0f;
                GXSetProjection(projection, 1);
                center[0] *= 320.0f;
                center[1] *= 240.0f;
                corners[0].mX = center[0] - size;
                corners[0].mY = center[1] - size;
                corners[0].mZ = 250.0f;
                corners[1].mX = center[0] - size;
                corners[1].mY = center[1] + size;
                corners[1].mZ = 250.0f;
                corners[2].mX = center[0] + size;
                corners[2].mY = center[1] - size;
                corners[2].mZ = 250.0f;
                corners[3].mX = center[0] + size;
                corners[3].mY = center[1] + size;
                corners[3].mZ = 250.0f;
            }
            GXColor color;
            color.r = (unsigned char)(record->mUnknown8 * 255.0f);
            color.g = (unsigned char)(record->mUnknownC * 255.0f);
            color.b = (unsigned char)(record->mUnknown10 * 255.0f);
            color.a = (unsigned char)(alpha * 255.0f);
            GXSetChanMatColor(GX_COLOR0A0, color);
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 4);
            Vec3_t *vertex = corners;
            GXPosition3f32(vertex->mX, vertex->mY, vertex->mZ);
            vertex++;
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(vertex->mX, vertex->mY, vertex->mZ);
            vertex++;
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition3f32(vertex->mX, vertex->mY, vertex->mZ);
            vertex++;
            GXTexCoord2f32(0.0f, 1.0f);
            GXPosition3f32(vertex->mX, vertex->mY, vertex->mZ);
            GXTexCoord2f32(1.0f, 1.0f);
        }
    }
    GXSetProjectionv(saved);
    GXSetZMode(GX_ENABLE, GX_LEQUAL, GX_ENABLE);
}

float GlowProject(float *out, Vec3_t *position)
{
    float clip[4];
    float normalized[3];
    float point[4];
    float result;
    MatSetStack(VptGetMatrixStack());
    MatPush();
    MatLoadSlot(4);
    point[0] = position->mX;
    point[1] = position->mY;
    point[2] = position->mZ;
    point[3] = 1.0f;
    Vec4Mat44Mul(clip, point);
    float reciprocal = 1.0f / clip[3];
    normalized[0] = clip[0] * reciprocal;
    normalized[1] = clip[1] * reciprocal;
    normalized[2] = clip[2];
    if (!(normalized[2] < -clip[3] || normalized[0] < -2.5f || normalized[0] > 2.5f || normalized[1] < -2.5f || normalized[1] > 2.5f)) {
        normalized[2] *= reciprocal;
        out[0] = normalized[0];
        out[1] = normalized[1];
        out[2] = normalized[2];
        out[3] = 1.0f;
        result = 1.0f;
        float x = fabsf(normalized[0]);
        float y = fabsf(normalized[1]);
        if (x > y) {
            if (!(x < 1.3f)) result = 1.0f - (x - 1.3f) * 0.8333333134651184f;
        } else {
            if (!(y < 1.3f)) result = 1.0f - (y - 1.3f) * 0.8333333134651184f;
        }
    } else {
        result = 0.0f;
    }
    MatPop();
    return result;
}

void GlowRenderInit(void) {}
void GlowRenderShutdown(void) {}

void GlowTextureLoad(GlowTexture_t *p)
{
    GlowTexImage_t *texture = &p->mUnknown10;
    void *data = (void *)ResLoad(p->mUnknown0, p->mUnknown4, 1);
    p->mUnknown8 = (int)data;
    TexMipmapRelocate(data);
    TexGetNumMaterials(data);
    int count = TexGetNumPalettes(data);
    TexFileImage_t *image = TexGetTextureByIndex(data, 0);
    GXInvalidateTexAll();
    DCFlushRange(image->mpUnknownC, image->mWidth * image->mHeight * 4);
    TMTextureTexNew(texture->mUnknown0, image->mpUnknownC, image->mWidth, image->mHeight, image->mFormat, 0, image->mWidth * image->mHeight * 4, 0);
    if (count > 0) {
        int entries = 16;
        if (image->mFormat == 9) entries = 256;
        TexFilePalette_t *palette = TexGetPaletteByIndex(data, 0);
        int bytes = entries + entries;
        DCFlushRange(palette->mpUnknown8, bytes);
        TMTextureClutNew(p->mUnknown10.mUnknown2C, palette->mpUnknown8, palette->mUnknown2, entries, bytes);
        texture->mUnknown54 = 1;
    } else texture->mUnknown54 = 0;
}

void GlowTextureUnload(GlowTexture_t *p)
{
    TMTextureTexDelete(p->mUnknown10.mUnknown0);
    if (p->mUnknown10.mUnknown54) {
        TMTextureClutDelete(p->mUnknown10.mUnknown2C);
        p->mUnknown10.mUnknown54 = 0;
    }
    ResUnLoad(p->mUnknown0, p->mUnknown4);
}

void GlowDraw(void *unused, Glow_t *p)
{
    float projected[4];
    float visibility = GlowProject(projected, &p->mUnknown18);
    if (p->mUnknownC == 1) {
        float depth = projected[2] + 1.0f;
        depth = depth < 0.0f ? 0.0f : (depth > 1.0f ? 1.0f : depth);
        unsigned int value = (unsigned int)(depth * 16777215.0f);
        if (!(projected[0] <= -1.0f || projected[0] >= 1.0f || projected[1] <= -1.0f || projected[1] >= 1.0f)) {
            if (GameOptionsGet(6) == 1 || GlibGetWidescreenMode() == 1) {
                int height = GlibGetScreenLetterBoxHeight();
                projected[1] *= (float)height / (float)GlibGetScreenHeight();
            }
            if (value > FieldMarkerReadDepth(projected[0], projected[1]) || !GlowIsOnScreen((Vec3_t *)projected)) p->mUnknown11 = 0;
            else p->mUnknown11 = 1;
        } else {
            p->mUnknown11 = 0;
        }
    } else if (p->mUnknownC == 0 || p->mUnknownC == 2) p->mUnknown11 = 1;
    if (visibility > 0.0f) GlowRender(p);
    else p->mUnknown11 = 0;
}
}
