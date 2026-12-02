/* Play art: builds the route diagrams of the plays shown in the play-select slots from the
   playbook database (player spots, routes and receiver boxes) and draws them through the
   front-end draw callback; the PlayArtMem module loads and frees their textures. */

#include "game/PlayArtState.h"
#include "game/PlayArt.h"
#include "game/Vec2Add.h"
#include "game/Vec2Distance.h"
#include <string.h>
#include "game/PlayBookTeam.h"
#include "game/PlyrCtrlGetTeamPad.h"

#include "game/PlayArtPlayer.h"
#include <math.h>
#include "game/PlyrInfo.h"
#include "game/PlayBookDb.h"
#include "game/PlayBookGetPlay.h"
#include "game/PlaySet.h"
#include "game/PlyrStateQueueFind.h"
#include "game/PlyrStateMsg.h"
#include "game/State_803EB098.h"
#include "game/DbQueryTable.h"
#include "game/TDbCompilePerformOp.h"
#include "game/QueryStatus.h"

static PlayArtPlayer_t _PlayArt_aPlayers[9][11];
static unsigned char _PlayArt_aFlip[3][9];
static PlayArtState_t _PlayArt_aStates[3][9];

extern "C" {
int PlayAlignLoadSetPlayers(void *, int, signed char, int, PlayArtPlayer_t *);
int PlayAlignLoadPlayRoutes(void *, int, int, PlayArtPlayer_t *);
int PlayAlignLoadRouteSteps(void *, PlayArtPlayer_t *, int, unsigned char);
void PlayAlignSwapOuterSlots(PlayArtPlay_t *, int);
void PlayArtSetPlayerColors(PlayArtPlay_t *, PlayArtState_t *, PlayArtPlayer_t *, int, int, unsigned char);
int PlayAlignBuildSlotRects(PlayArtPlay_t *, PlayArtState_t *, PlayArtPlayer_t *);
PlayBookTeam_t *PlayBookGetTeam(int);
void UISGameSetDrawMode(int);
int GameModeTypeIsSpecial(void);
int MiniGameGetType(void);
int PracticeIsActive(void);
void PlyrIconQueueAdd(float, float, void *, unsigned char);
void UISViewObjSetDrawFunc(void (*)(int, float, float, float, float));
void PlyrIconShutdown(void);
int ResSetMemFlags(int);
void PlayArtRenderLoadTextures(int);
void PlayArtRenderUnloadTextures(void);

static int _PlayArt_aiActionIds[4] = {22, 85, 92, 40};
static unsigned char _PlayArt_aActionColors[4][3] = {
    {255,255,255}, {218,171,0}, {255,255,255}, {255,255,255}
};
static PlayArtVertex_t _PlayArt_aEndSizes[6] = {
    {15.0f,11.0f}, {10.0f,20.0f}, {10.0f,21.0f},
    {25.0f,20.0f}, {35.0f,25.0f}, {57.0f,30.0f}
};
static float _PlayArt_aPlayerBoxHalfSizes[7][2] = {
    {6.0f,4.8f}, {6.0f,4.8f}, {6.0f,4.8f}, {6.0f,4.8f},
    {6.0f,4.8f}, {6.0f,4.8f}, {6.0f,4.8f}
};
static int _PlayArt_aiRouteWidths[3] = {7,3,9};
static int _PlayArt_iColor0R = 255;
static int _PlayArt_iColor0B = 255;
static int _PlayArt_iColor0G = 255;
static int _PlayArt_iColor1R = 218;
static int _PlayArt_iColor1G = 171;
static int _PlayArt_iColor1B = 0;
static int _PlayArt_iColor2R = 218;
static int _PlayArt_iColor2G = 171;
static int _PlayArt_iColor2B = 0;
static int _PlayArt_iColor3R = 218;
static int _PlayArt_iColor3G = 171;
static int _PlayArt_iColor3B = 0;
static int _PlayArt_iSlot0R = 205;
static int _PlayArt_iSlot0G = 8;
static int _PlayArt_iSlot0B = 16;
static int _PlayArt_iSlot1R = 0;
static int _PlayArt_iSlot1G = 169;
static int _PlayArt_iSlot1B = 95;
static int _PlayArt_iSlot2R = 160;
static int _PlayArt_iSlot2G = 160;
static int _PlayArt_iSlot2B = 160;
int ScrmGetDown(void);
int PauseIsOpen(void);
void PlayAlignBuildCurveStrip(PlayArtVertex_t *, PlayArtVertex_t *, int, int);
void PlayAlignBuildSegmentStrip(PlayArtVertex_t *, PlayArtVertex_t *, int);

void PlayArtBuildArrowQuad(PlayArtVertex_t *points, PlayArtVertex_t *out, int width, int length)
{
    PlayArtVertex_t direction;
    direction.mY = points[0].mY - points[1].mY;
    direction.mX = points[0].mX - points[1].mX;
    float magnitude = sqrtf(direction.mX * direction.mX + direction.mY * direction.mY);
    if (magnitude != 0.0f) {direction.mX /= magnitude; direction.mY /= magnitude;}
    PlayArtVertex_t side;
    side.mX = -direction.mY;
    side.mY = -direction.mX;
    side.mX *= 0.5f * width;
    side.mY *= 0.5f * width;
    direction.mX *= 0.5f * length;
    direction.mY *= 0.5f * length;
    out[0].mX = points[0].mX + side.mX;
    out[0].mY = points[0].mY - side.mY;
    out[1].mX = points[0].mX - side.mX;
    out[1].mY = points[0].mY + side.mY;
    out[2].mX = out[0].mX + direction.mX;
    out[2].mY = out[0].mY + direction.mY;
    out[3].mX = out[1].mX + direction.mX;
    out[3].mY = out[1].mY + direction.mY;
}

int PlayArtAddQuad(PlayArtVertex_t *out, int count, int, PlayArtVertex_t *quad)
{
    out[count++] = quad[0];
    out[count++] = quad[1];
    out[count++] = quad[3];
    out[count++] = quad[2];
    return count;
}

#define PLAYART_CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : !((v) <= (hi)) ? (hi) : (v))

int PlayArtBuildRoute(PlayArtPlayer_t *record, int capacity, void *vertexBuffer, void *arrowBuffer,
                void *kindBuffer, void *colorBuffer, int extend)
{
    PlayArtVertex_t *vertices = (PlayArtVertex_t *)vertexBuffer;
    PlayArtVertex_t (*arrows)[4] = (PlayArtVertex_t (*)[4])arrowBuffer;
    int *kinds = (int *)kindBuffer, *colors = (int *)colorBuffer;
    PlayArtVertex_t starts[13], ends[13], controls[3] = {0};
    int count = 0;
    PlayArtVertex_t strip[20] = {0};
    PlayArtVertex_t axis[2];
    int drawn = 0;
    int stop = 0;
    for (int i = 0; i <= 11 && !stop; ++i) {
        PlayArtStep_t *step = &record->mUnknown1C[i];
        int hasArrow = 1;
        if (!step->mUnknown14) hasArrow = 0;
        kinds[i] = step->mUnknown14;
        colors[i] = step->mUnknown20;
        int width = _PlayArt_aiRouteWidths[step->mUnknown1C];
        if (record->mUnknown4Word) {
            int link = step->mUnknown18 == 15 ? i : step->mUnknown18;
            // FAKEMATCH: the start floats +8/+0xC are read as one vertex through a cast, for the target's word copy
            if (!i) starts[0] = *(PlayArtVertex_t *)&record->mUnknown8;
            else if (link == i) starts[i] = ends[i-1];
            else starts[i] = ends[link];
        }
        PlayArtVertex_t zero;
        zero.mX = zero.mY = 0.0f;
        // FAKEMATCH: the unused zero pair is kept in memory (the target stores both words every step and never reads them)
        (void)&zero;
        int moved;
        switch ((unsigned int)step->mUnknown10) {
        default:
            if (step->mUnknown10 == -1) stop = 1;
            break;
        case 0:
            controls[0] = starts[i];
            Vec2Add(&controls[1], &step->mUnknown0, starts);
            controls[1].mX = PLAYART_CLAMP(controls[1].mX, 4.0f, 116.0f);
            controls[1].mY = PLAYART_CLAMP(controls[1].mY, 4.0f, 96.0f);
            ends[i] = controls[1];
            PlayAlignBuildSegmentStrip(controls, strip, width);
            count = PlayArtAddQuad(vertices, count, capacity, strip);
            moved = 0;
            if (fabsf(controls[0].mX - controls[1].mX) != 0.0f || fabsf(controls[0].mY - controls[1].mY) != 0.0f) moved = 1;
            if (moved == 1) drawn = 1;
            break;
        case 2:
            for (int j = 0; j < 2; ++j) {
                controls[0] = starts[i];
                if (!j) Vec2Add(&controls[1], &step->mUnknown0, starts);
                else Vec2Add(&controls[1], &step->mUnknown8, starts);
                controls[1].mX = PLAYART_CLAMP(controls[1].mX, 4.0f, 116.0f);
                controls[1].mY = PLAYART_CLAMP(controls[1].mY, 4.0f, 96.0f);
                ends[i] = controls[1];
                PlayAlignBuildSegmentStrip(controls, strip, width);
                count = PlayArtAddQuad(vertices, count, capacity, strip);
                moved = 0;
                if (fabsf(controls[0].mX - controls[1].mX) != 0.0f || fabsf(controls[0].mY - controls[1].mY) != 0.0f) moved = 1;
                if (moved == 1) drawn = 1;
            }
            break;
        case 1: {
            controls[0] = starts[i];
            Vec2Add(&controls[1], &step->mUnknown0, starts);
            Vec2Add(&controls[2], &step->mUnknown8, starts);
            controls[1].mX = PLAYART_CLAMP(controls[1].mX, 4.0f, 116.0f);
            controls[1].mY = PLAYART_CLAMP(controls[1].mY, 4.0f, 96.0f);
            controls[2].mX = PLAYART_CLAMP(controls[2].mX, 4.0f, 116.0f);
            controls[2].mY = PLAYART_CLAMP(controls[2].mY, 4.0f, 96.0f);
            ends[i] = controls[2];
            int samples = (int)(Vec2Distance(&controls[0], &controls[1]) * 0.175f + 2.0f);
            if (samples > 8) samples = 8;
            PlayAlignBuildCurveStrip(controls, strip, samples, width);
            for (int j = 0; j < samples; ++j) {
                vertices[count++] = strip[j*2];
                vertices[count++] = strip[j*2+1];
            }
            drawn = 1;
            break;
        }
        }
        if (hasArrow) {
            if (!drawn && extend) {
                controls[1] = starts[i];
                starts[i].mY -= 8.0f;
                controls[0] = starts[i];
                controls[1].mX = PLAYART_CLAMP(controls[1].mX, 4.0f, 116.0f);
                controls[1].mY = PLAYART_CLAMP(controls[1].mY, 4.0f, 96.0f);
                ends[i] = controls[1];
                PlayAlignBuildSegmentStrip(controls, strip, width);
                count = PlayArtAddQuad(vertices, count, capacity, strip);
            }
            if (step->mUnknown10 == 1) {axis[0] = controls[2]; axis[1] = controls[1];}
            else {axis[0] = ends[i]; axis[1] = starts[i];}
            if (fabsf(axis[0].mX - axis[1].mX) == 0.0f && fabsf(axis[0].mY - axis[1].mY) == 0.0f) {
                axis[1].mX += 1.0f;
                axis[1].mY += 1.0f;
            }
            if ((unsigned int)(step->mUnknown14 - 3) < 3) {
                strip[0].mX = _PlayArt_aEndSizes[kinds[i]].mX * 0.5f;
                strip[0].mY = _PlayArt_aEndSizes[kinds[i]].mY * 0.5f;
                arrows[i][0].mX = axis[0].mX - strip[0].mX;
                arrows[i][0].mY = axis[0].mY + strip[0].mY;
                arrows[i][1].mX = axis[0].mX + strip[0].mX;
                arrows[i][1].mY = axis[0].mY + strip[0].mY;
                arrows[i][2].mX = axis[0].mX - strip[0].mX;
                arrows[i][2].mY = axis[0].mY - strip[0].mY;
                arrows[i][3].mX = axis[0].mX + strip[0].mX;
                arrows[i][3].mY = axis[0].mY - strip[0].mY;
            } else {
                PlayArtBuildArrowQuad(axis, strip, (int)_PlayArt_aEndSizes[kinds[i]].mX, (int)_PlayArt_aEndSizes[kinds[i]].mY);
                arrows[i][0].mX = strip[0].mX;
                arrows[i][0].mY = strip[0].mY;
                arrows[i][1].mX = strip[1].mX;
                arrows[i][1].mY = strip[1].mY;
                arrows[i][2].mX = strip[2].mX;
                arrows[i][2].mY = strip[2].mY;
                arrows[i][3].mX = strip[3].mX;
                arrows[i][3].mY = strip[3].mY;
            }
        }
    }
    return count;
}

void PlayArtSetPlayerColors(PlayArtPlay_t *record, PlayArtState_t *state, PlayArtPlayer_t *entry, int team, int index, unsigned char)
{
    unsigned char (*slots)[4] = record->mUnknown1C;
    int found = 0;
    unsigned char secondaryR = 231, secondaryG = 217, secondaryB = 50;
    unsigned char r = 130, g = 130, b = 130;

    if (!ScrmGetDown() && !PauseIsOpen()) {
        r = (unsigned char)_PlayArt_iColor2R; g = (unsigned char)_PlayArt_iColor2G; b = (unsigned char)_PlayArt_iColor2B;
    } else {
        int inherited = 1;
        void *queue = PlayAlignGetRoute(record, (unsigned char)team, (unsigned short)index);
        unsigned char i;
        for (i = 0; i <= 3; ++i) {
            if (PlyrStateQueueFind(0, queue, (unsigned char)_PlayArt_aiActionIds[i], 0xFFFF) != 0xFFFF) {
                secondaryR = _PlayArt_aActionColors[i][0];
                secondaryG = _PlayArt_aActionColors[i][1];
                secondaryB = _PlayArt_aActionColors[i][2];
                found = 1;
                break;
            }
        }
        if (!found) {
            secondaryR = 255;
            secondaryG = 255;
            secondaryB = 255;
        }
        if (inherited) {
            switch ((unsigned int)entry->mUnknown14Word) {
            // FAKEMATCH: the 10-15 body is written twice (10-12, 13-15); it only shapes the compare tree (root 12)
            case 10: case 11: case 12:
                r = (unsigned char)_PlayArt_iColor3R; g = (unsigned char)_PlayArt_iColor3G; b = (unsigned char)_PlayArt_iColor3B;
                inherited = 0;
                break;
            case 13: case 14: case 15:
                r = (unsigned char)_PlayArt_iColor3R; g = (unsigned char)_PlayArt_iColor3G; b = (unsigned char)_PlayArt_iColor3B;
                inherited = 0;
                break;
            case 16: case 17: case 18:
                r = (unsigned char)_PlayArt_iColor1R; g = (unsigned char)_PlayArt_iColor1G; b = (unsigned char)_PlayArt_iColor1B;
                inherited = 0;
                break;
            case 5: case 6: case 7: case 8: case 9:
                r = (unsigned char)_PlayArt_iColor0R; g = (unsigned char)_PlayArt_iColor0G; b = (unsigned char)_PlayArt_iColor0B;
                inherited = 0;
                break;
            }
        }
        if (inherited) {
            unsigned int kind = entry->mUnknown14Word;
            switch ((unsigned int)record->mUnknown14) {
            case 12: case 13: case 14: case 15: case 16: case 17: case 18:
                if (record->mUnknownC == index) {
                    r = (unsigned char)_PlayArt_iColor2R; g = (unsigned char)_PlayArt_iColor2G; b = (unsigned char)_PlayArt_iColor2B;
                } else {
                    r = (unsigned char)_PlayArt_iColor0R; g = (unsigned char)_PlayArt_iColor0G; b = (unsigned char)_PlayArt_iColor0B;
                }
                break;
            case 1: case 2: case 3: case 4: case 5: case 38:
                if (!kind) {
                    int matched = 0;
                    for (i = 0; i <= 2; ++i) {
                        if (slots[i][0] == index) {
                            switch (i) {
                            case 0: r = (unsigned char)_PlayArt_iSlot0R; g = (unsigned char)_PlayArt_iSlot0G; b = (unsigned char)_PlayArt_iSlot0B; break;
                            case 1: r = (unsigned char)_PlayArt_iSlot1R; g = (unsigned char)_PlayArt_iSlot1G; b = (unsigned char)_PlayArt_iSlot1B; break;
                            case 2: r = (unsigned char)_PlayArt_iSlot2R; g = (unsigned char)_PlayArt_iSlot2G; b = (unsigned char)_PlayArt_iSlot2B; break;
                            }
                            matched = 1;
                            break;
                        }
                    }
                    if (!matched) {
                        r = (unsigned char)_PlayArt_iColor0R; g = (unsigned char)_PlayArt_iColor0G; b = (unsigned char)_PlayArt_iColor0B;
                    }
                } else {
                    r = (unsigned char)_PlayArt_iColor0R; g = (unsigned char)_PlayArt_iColor0G; b = (unsigned char)_PlayArt_iColor0B;
                    for (i = 0; i <= 2; ++i) {
                        if (slots[i][0] == index) {
                            if (PlyrStateQueueFind(0, queue, 19, 0xFFFF) != 0xFFFF || PlyrStateQueueFind(0, queue, 21, 0xFFFF) != 0xFFFF) {
                                switch (i) {
                                case 0: r = (unsigned char)_PlayArt_iSlot0R; g = (unsigned char)_PlayArt_iSlot0G; b = (unsigned char)_PlayArt_iSlot0B; break;
                                case 1: r = (unsigned char)_PlayArt_iSlot1R; g = (unsigned char)_PlayArt_iSlot1G; b = (unsigned char)_PlayArt_iSlot1B; break;
                                case 2: r = (unsigned char)_PlayArt_iSlot2R; g = (unsigned char)_PlayArt_iSlot2G; b = (unsigned char)_PlayArt_iSlot2B; break;
                                }
                            }
                            break;
                        }
                    }
                }
                break;
            case 11: case 37:
                if (!kind) {
                    r = (unsigned char)_PlayArt_iColor0R; g = (unsigned char)_PlayArt_iColor0G; b = (unsigned char)_PlayArt_iColor0B;
                }
                break;
            // FAKEMATCH: no-op cases 23-35 and 36 (a dead store keeps its label apart); they only shape the compare tree
            case 23: case 24: case 25: case 26: case 27: case 28:
            case 29: case 30: case 31: case 32: case 33: case 34: case 35:
                break;
            case 36:
                inherited = 0;
                break;
            case 21:
                switch (kind) {
                case 19: case 20:
                    r = (unsigned char)_PlayArt_iColor2R; g = (unsigned char)_PlayArt_iColor2G; b = (unsigned char)_PlayArt_iColor2B;
                    break;
                default:
                    r = (unsigned char)_PlayArt_iColor0R; g = (unsigned char)_PlayArt_iColor0G; b = (unsigned char)_PlayArt_iColor0B;
                    break;
                }
                break;
            }
        }
    }
    state->mUnknown2020[index].r = r;
    state->mUnknown2020[index].g = g;
    state->mUnknown2020[index].b = b;
    state->mUnknown2020[index].a = 255;
    state->mUnknown204C[index].r = secondaryR;
    state->mUnknown204C[index].g = secondaryG;
    state->mUnknown204C[index].b = secondaryB;
    state->mUnknown204C[index].a = 255;
}

void PlayArtReadPositions(int tag, void *pInput, void *, int a, int b, signed char c, int group, int index)
{
    unsigned char *input = (unsigned char *)pInput;
    PlayAlignLoadSetPlayers((void *)tag, a, c, b, _PlayArt_aPlayers[index]);
    for (int i = 0; i < 11; ++i) {
        _PlayArt_aStates[group][index].mUnknown2078[i] = input[i * 0x28 + 0x8F];
    }
}

void PlayArtReadRoutes(int tag, void *, int a, int b, int, int index)
{
    PlayAlignLoadPlayRoutes((void *)tag, a, b, _PlayArt_aPlayers[index]);
}

void PlayArtBuild(int tag, PlayBookPlay_t *object, int, int, int, int group, int index, int first, unsigned char count, void *)
{
    PlayArtState_t *state = &_PlayArt_aStates[group][index];
    int remaining = 0x128;
    int used;
    if (first == 0)
        used = 0;
    else
        used = state->mUnknown940[first];
    PlayAlignLoadRouteSteps((void *)tag, _PlayArt_aPlayers[index], first, count);
    int flag = 1;
    if ((unsigned int)object->mUnknown14 <= 36)
        flag = (unsigned int)object->mUnknown14 <= 30;
    state->mUnknown2083 = flag;
    if (_PlayArt_aFlip[group][index]) {
        PlayAlignSwapOuterSlots(object, 1);
    }
    int i;
    for (i = first; i < count; ++i) {
        PlayArtPlayer_t *record = &_PlayArt_aPlayers[index][i];
        state->mUnknown940[i] = used;
        float x = record->mUnknown8;
        float y = record->mUnknownC;
        float dx = _PlayArt_aPlayerBoxHalfSizes[record->mUnknown10][0];
        float dy = _PlayArt_aPlayerBoxHalfSizes[record->mUnknown10][1];
        state->mUnknown2084[i][0] = x - dx;
        state->mUnknown2084[i][1] = y - dy;
        state->mUnknown2084[i][2] = x + dx;
        state->mUnknown2084[i][3] = y + dy;
        unsigned char value = PlayBookGetTeam((unsigned char)group)->mUnknown20.mUnknown10;
        PlayArtSetPlayerColors(object, state, record, group, i, value);
        state->mUnknown2134[i] = record->mUnknown10;
        memset(state->mUnknown19F0[i], 0, 0x30);
        int size = PlayArtBuildRoute(record, remaining, state->mUnknown0 + used * 8,
            state->mUnknown970[i], state->mUnknown19F0[i], state->mUnknown1E10[i], flag);
        used += size;
        remaining -= size;
    }
    state->mUnknown940[i] = used;
    PlayAlignBuildSlotRects(object, state, _PlayArt_aPlayers[index]);
}

void PlayArtDraw(int code, float x, float y, float, float)
{
    UISGameSetDrawMode(5);
    int flag = 1;
    if ((!GameModeTypeIsSpecial() && MiniGameGetType() != 3 && PlyrCtrlGetTeamPad(0) != 0xFF && PlyrCtrlGetTeamPad(1) != 0xFF) || PracticeIsActive()) {
        flag = 0;
    }
    switch ((unsigned int)code) {
    case 0: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[1][0], _PlayArt_aFlip[1][0]); break;
    case 1: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[1][1], _PlayArt_aFlip[1][1]); break;
    case 4:
        if (flag) { PlyrIconQueueAdd(x, y, &_PlayArt_aStates[1][4], _PlayArt_aFlip[1][4]); break; }
    case 2: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[1][2], _PlayArt_aFlip[1][2]); break;
    case 5:
        if (flag) { PlyrIconQueueAdd(x, y, &_PlayArt_aStates[1][5], _PlayArt_aFlip[1][5]); break; }
    case 3: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[1][3], _PlayArt_aFlip[1][3]); break;
    case 6: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[1][6], _PlayArt_aFlip[1][6]); break;
    case 7: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[1][7], _PlayArt_aFlip[1][7]); break;
    case 10: if (flag) goto case14;
    case 8: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[0][0], _PlayArt_aFlip[0][0]); break;
    case 11: if (flag) goto case15;
    case 9: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[0][1], _PlayArt_aFlip[0][1]); break;
    case 12: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[0][4], _PlayArt_aFlip[0][4]); break;
    case 13: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[0][5], _PlayArt_aFlip[0][5]); break;
    case 14:
        if (flag) { PlyrIconQueueAdd(x, y, &_PlayArt_aStates[0][6], _PlayArt_aFlip[0][6]); break; }
    case14: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[0][2], _PlayArt_aFlip[0][2]); break;
    case 15:
        if (flag) { PlyrIconQueueAdd(x, y, &_PlayArt_aStates[0][7], _PlayArt_aFlip[0][7]); break; }
    case15: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[0][3], _PlayArt_aFlip[0][3]); break;
    default: PlyrIconQueueAdd(x, y, &_PlayArt_aStates[2][code - 16], _PlayArt_aFlip[2][code - 16]); break;
    }
}

void PlayArtStart(int)
{
    memset(_PlayArt_aFlip[0], PlayBookGetTeam(0)->mUnknown20.mUnknown10, 9);
    memset(_PlayArt_aFlip[1], PlayBookGetTeam(1)->mUnknown20.mUnknown10, 9);
    memset(_PlayArt_aFlip[2], 0, 9);
    UISViewObjSetDrawFunc(PlayArtDraw);
}
void PlayArtSetFlip(signed char group, int value, int index)
{
    if (index == -1) {
        memset(_PlayArt_aFlip[group], value, 9);
    } else {
        _PlayArt_aFlip[group][index] = value;
    }
}
void PlayArtStop(void)
{
    UISViewObjSetDrawFunc(0);
    PlyrIconShutdown();
}
void PlayArtMemInit(int value)
{
    int saved = ResSetMemFlags(4);
    PlayArtRenderLoadTextures(value);
    ResSetMemFlags(saved);
}
void PlayArtMemShutdown(void)
{
    PlayArtRenderUnloadTextures();
}
void PlayArtResetAll(void)
{
    memset(_PlayArt_aPlayers, 0, sizeof(_PlayArt_aPlayers));
    memset(_PlayArt_aStates, 0, sizeof(_PlayArt_aStates));
}
void PlayArtResetTeam(int group)
{
    memset(_PlayArt_aStates[group], 0, sizeof(_PlayArt_aStates[group]));
}

int PlayArtLoadRouteId(void *db, int play, int slot)
{
    int route = 0;
    TDbCompilePerformOp(0, "use \x8c select 'LTRA' into \x85 from 'SYLP' where 'LYLP' = \x85 and 'osop' = \x85\n",
                db, &route, play, slot);
    return route;
}

void PlayArtLoadPlayRoutes(void *db, int play, PlayArtPlayer_t *players)
{
    for (int i = 0; i < 7; ++i) {
        int route = 0;
        TDbCompilePerformOp(0, "use \x8c select 'LTRA' into \x85 from 'SYLP' where 'LYLP' = \x85 and 'osop' = \x85\n",
                    db, &route, play, i);
        players[i].mUnknown0Word = route;
        int action;
        TDbCompilePerformOp(0, "use \x8c select 'tcna' into \x85 from 'LTRA' where 'LTRA' = \x85\n", db, &action, route);
        players[i].mUnknown4Word = action;
    }
    PlayAlignLoadRouteSteps(db, players, 0, 7);
}
}
