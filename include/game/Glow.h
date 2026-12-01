#ifndef GAME_GLOW_H
#define GAME_GLOW_H

#include "game/Vec3.h"

/* One sprite of a glow: texture index, size, then red, green, blue and alpha. */
struct GlowElement_t { int mUnknown0; float mUnknown4, mUnknown8, mUnknownC, mUnknown10, mUnknown14; };

/* A ghost sprite of a glow and its position on the line through the screen centre. */
struct GlowGhost_t { GlowElement_t *mUnknown0; float mUnknown4; };

/* One glow: its main sprite, mode words, visibility and fade, position and direction, flicker
   and the ghost sprites that follow it across the screen. */
struct Glow_t {
    GlowElement_t *mUnknown0;
    int mUnknown4, mUnknown8, mUnknownC;
    unsigned char mUnknown10, mUnknown11;
    char mUnknown12[2];
    float mUnknown14;
    Vec3_t mUnknown18, mUnknown24;
    float mUnknown30;
    unsigned char mUnknown34, mUnknown35, mUnknown36;
    char mUnknown37;
    float mUnknown38;
    GlowGhost_t mUnknown3C[17];
};

/* The GX side of a glow texture: the TM texture and palette objects and
   whether the palette was created. */
struct GlowTexImage_t {
    unsigned char mUnknown0[44];
    unsigned char mUnknown2C[40];
    unsigned char mUnknown54;
    char mUnknown55[3];
};

/* One glow texture: the resource it is loaded from and its GX texture and palette. */
struct GlowTexture_t {
    void *mUnknown0;
    int mUnknown4, mUnknown8;
    unsigned char mUnknownC;
    char mUnknownD[3];
    GlowTexImage_t mUnknown10;
};

/* On/off flicker state of one level glow (0x24 bytes). */
struct GlowFlicker_t {
    int mUnknown0;
    int mUnknown4;
    unsigned short mUnknown8;
    char mUnknownA[2];
    float mUnknownC, mUnknown10, mUnknown14, mUnknown18, mUnknown1C;
    float mUnknown20;
};

extern "C" int GlowIsOnScreen(Vec3_t *);

#endif
