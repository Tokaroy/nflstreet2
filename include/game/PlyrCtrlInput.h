#ifndef GAME_PLYRCTRLINPUT_H
#define GAME_PLYRCTRLINPUT_H

#include "game/PlyrInfo.h"

/* 104-byte record that PlyrCtrlReadInput fills for a player through AssignInputGet,
   which copies one of the blocks AssignInputRead builds into it. Only accessed
   members are named. */
struct PlyrCtrlInput_t {
    unsigned int mUnknown0;
    float mUnknown4;
    float mUnknown8;
    float mUnknown12;
    float mUnknown16;
    int mUnknown20;
    float mUnknown24[12];
    float mUnknown72[5];
    union {
        unsigned char mBytes92[9];
        struct {
            unsigned char mUnknown92;
            unsigned char mUnknown93;
            unsigned char mUnknown94;
            unsigned char mUnknown95;
            unsigned char mUnknown96;
            unsigned char mUnknown97;
            unsigned char mUnknown98;
            char mUnknown99[2];
        };
    };
    char mUnknown101[3];
};

extern "C" {
void PlyrCtrlReadInput(PlyrInfo_t *p, PlyrCtrlInput_t *pInput);
}

#endif
