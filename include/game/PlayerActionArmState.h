#ifndef GAME_PLAYERACTIONARMSTATE_H
#define GAME_PLAYERACTIONARMSTATE_H

#include "game/PlyrInfo.h"

/* Record passed as the first argument of PlayerActionAnimPitchTryStart and PlayerActionAnimArmPitch.
   The accessed prefix is declared; the original full size is not established. */
struct PlayerActionArmState_t {
    unsigned char mUnknown0;
    unsigned char mUnknown1;
    char mUnknown2[2];
    float mUnknown4;
    float mUnknown8;
    int mUnknown12;
    float mUnknown16;
    float mUnknown20;
};

extern "C" {
void PlayerActionAnimPitchTryStart(PlayerActionArmState_t *pRecord, PlyrInfo_t *p);
}

#endif
