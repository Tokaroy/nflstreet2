#ifndef GAME_PLAYARTPLAYER_H
#define GAME_PLAYARTPLAYER_H

struct PlayArtStep_t {
    float mUnknown0, mUnknown4, mUnknown8, mUnknownC;
    int mUnknown10, mUnknown14, mUnknown18, mUnknown1C, mUnknown20;
};

struct PlayArtPlayer_t {
    union {
        unsigned char mUnknown0[8];
        struct { int mUnknown0Word, mUnknown4Word; };
    };
    float mUnknown8;
    float mUnknownC;
    unsigned int mUnknown10;
    union {
        unsigned char mUnknown14[0x1B8];
        struct {
            int mUnknown14Word, mUnknown18Word;
            PlayArtStep_t mUnknown1C[12];
        };
    };
};

/* The playbook record used by the route and slot helpers. */
struct PlayBookPlay_t;
typedef PlayBookPlay_t PlayArtPlay_t;

#endif
