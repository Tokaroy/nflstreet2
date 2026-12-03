#ifndef GAME_PLYRDBRATINGS_H
#define GAME_PLYRDBRATINGS_H

/* The first six rating words of a player database record; CheatApplySettings overrides
   some of them when the matching cheat flags are set. */
struct PlyrDbRatings_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknownC;
    int mUnknown10;
    int mUnknown14;
};

extern "C" void CheatApplySettings(PlyrDbRatings_t *p);

#endif
