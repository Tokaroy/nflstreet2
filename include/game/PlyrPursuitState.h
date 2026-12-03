#ifndef GAME_PLYRPURSUITSTATE_H
#define GAME_PLYRPURSUITSTATE_H

/* View of the player object's state block at +336 that the turning and
   ball-carrier pursuit code reads. */
struct PlyrPursuitState_t {
    char mUnknown0[5];
    unsigned char mUnknown5;
    char mUnknown6[3];
    unsigned char mUnknown9;
    char mUnknownA[1];
    unsigned char mUnknown11;
};

#endif
