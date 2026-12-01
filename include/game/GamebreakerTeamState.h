#ifndef GAME_GAMEBREAKERTEAMSTATE_H
#define GAME_GAMEBREAKERTEAMSTATE_H

/* 164-byte block allocated for each team by GamebreakerInit; the two block
   pointers are the .sbss words _Gamebreaker_apTeamState. */
struct GamebreakerTeamState_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknownC;
    unsigned int mUnknown10;
    unsigned char mUnknown14[4];
    int mUnknown18;
    int mUnknown1C;
    unsigned char mUnknown20[4];
    short mUnknown24[10];
    short mUnknown38[10];
    unsigned char mUnknown4C[8];
    unsigned int mUnknown54;
    float mUnknown58;
    int mUnknown5C;
    int mUnknown60;
    unsigned char mUnknown64;
    unsigned char mUnknown65[3];
    int mUnknown68;
    int mUnknown6C;
    unsigned char mUnknown70[4];
    int mUnknown74[11];
    int mUnknownA0;
};

#endif
