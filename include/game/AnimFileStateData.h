#ifndef GAME_ANIMFILESTATEDATA_H
#define GAME_ANIMFILESTATEDATA_H

struct AnimFileStateSample_t {
    float mUnknown0;
    float mValue;
    unsigned char mUnknown8[4];
};

/* Object whose address AnimFileGetStateData returns. Only the accessed fields are
   declared; mValues holds mCount entries. */
struct AnimFileStateData_t {
    unsigned char mUnknown0[4];
    unsigned int mCount;
    unsigned char mUnknown8[4];
    float mUnknown12;
    float mUnknown16;
    int mUnknown20;
    AnimFileStateSample_t mValues[1];
};

#endif
