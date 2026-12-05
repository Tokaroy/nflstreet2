#ifndef GAME_ANMSSEQPLAYER_H
#define GAME_ANMSSEQPLAYER_H

struct AnmsSeqBank_t;

/* 48-byte frame record returned by AnimSeqncrGetPlayerPtr: index 0 gives the record
   Actor +0x18 points to, index n the (n-1)th record of the array Actor +0x1C
   points to. */
struct AnmsSeqPlayer_t {
    unsigned int mUnknown0;
    char mUnknown4[10]; unsigned short mUnknown14;
    char mUnknown16[3]; unsigned char mUnknown19;
    unsigned int mUnknown20; char mUnknown24[4]; float mUnknown28, mUnknown32; char mUnknown36[6]; unsigned short mUnknown42;
    unsigned char mUnknown44[4];
};

/* The callers extend the index to 16 bits (clrlwi r4,r29,16 at 0x800AA3AC). */
extern "C" AnmsSeqPlayer_t *AnimSeqncrGetPlayerPtr(AnmsSeqBank_t *pActor, unsigned short index);

#endif
