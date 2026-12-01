#ifndef GAME_GAMEPLAYSTATE_H
#define GAME_GAMEPLAYSTATE_H

/* 16-byte block allocated under the id 'gply' by GamePlayInit: the current
   and previous game mode, then a flag and a value set by GamePlayStartFreeze. */
struct GamePlayState_t {
    int mUnknown0;
    int mUnknown4;
    unsigned char mUnknown8;
    unsigned char mUnknown9[3];
    float mUnknownC;
};

/* Enter, update and exit handlers of each game mode, indexed by mode. */
struct GamePlayMode_t {
    void (*mpEnter)(float dt);
    void (*mpUpdate)(float dt);
    void (*mpExit)(float dt);
};

#endif
