#ifndef ENGINE_MODELOBJ_H
#define ENGINE_MODELOBJ_H

struct TMGeom_t;

/* 0xC0-byte block set up by 0x80235588 and passed to 0x802355E4; partial layout. */
typedef struct ModelObj_t {
    int mUnknown0;
    int mUnknown4;
    float mUnknown8[4][4];
    float mUnknown72;
    char mUnknown76[8];
    void *mpUnknown84;
    void *mpUnknown88;
    char mUnknown92[8];
    struct {
        char mUnknown0[8];
        struct TMGeom_t *mpUnknown8;
        char mUnknown12[8];
        int mUnknown20;
        char mUnknown24[28];
    } mUnknown100;
    char mUnknown152[32];
    int mUnknown184;
    float mUnknown188;
} ModelObj_t;

#endif
