#ifndef GAME_PLAYERCURSOR_H
#define GAME_PLAYERCURSOR_H

extern "C" {
int TDbQryRetrieve(int handle, int a, int b, void *pRecord);
}

struct PlayerCursor {
    PlayerCursor() : mUnknown0(0), mUnknown4(0), mUnknown8(-1), mUnknown12(-1), mUnknown16(-1) {}
    ~PlayerCursor() {}
    int Read(void *pRecord) { return TDbQryRetrieve(mUnknown0, 0, 0, pRecord); }

    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknown12;
    int mUnknown16;
    char mUnknown20[24];
};

/* Optional second argument of PlayerCursorOpen and PlayerCursorOpenDefault: four words, read
   only when the pointer is non-null. */
struct PlayerCursorQuery {
    PlayerCursorQuery() : mUnknown0(0), mUnknown4(0), mUnknown8(0), mUnknown12(0) {}

    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknown12;
};

/* Row filled by PlayerDbReadGear: bytes +0x00 to +0x0D and the 14 words at +0x10.
   PlayerLook_t (include/game/PlayerLookRecord.h) holds one at +0x20. */
struct PlayerGear_t {
    unsigned char mUnknown00;
    unsigned char mUnknown01;
    unsigned char mUnknown02;
    unsigned char mUnknown03;
    unsigned char mUnknown04;
    unsigned char mUnknown05;
    char mUnknown06[2];
    unsigned char mUnknown08;
    unsigned char mUnknown09;
    unsigned char mUnknown0A;
    unsigned char mUnknown0B;
    unsigned char mUnknown0C;
    unsigned char mUnknown0D;
    char mUnknown0E[2];
    unsigned int mValues[14];
};

extern "C" {
void PlayerCursorOpenDefault(PlayerCursor *pObject, PlayerCursorQuery *pDesc);
void PlayerCursorOpen(PlayerCursor *pObject, PlayerCursorQuery *pDesc, int tag);
void PlayerCursorClose(PlayerCursor *pObject);
int PlayerDbGetTeamId(PlayerCursor *pObject);
int PlayerDbSeekId(PlayerCursor *pObject, int a, int *pResult);
void PlayerDbGetLastName(PlayerCursor *pObject, char *pBuffer, int size);
int PlayerDbGetNameKey(PlayerCursor *pObject, char *pBuffer, int size);
int PlayerDbGetPybt(PlayerCursor *pObject);
int PlayerDbGetHeight(PlayerCursor *pObject);
int PlayerDbGetPbpo(PlayerCursor *pObject);
void PlayerGetGearRatings(PlayerCursor *pObject, int *pValues);
int PlayerDbReadGear(PlayerCursor *pObject, PlayerGear_t *pInfo);
void PlayerDbWriteGear(PlayerCursor *pObject, PlayerGear_t *pInfo);
void PlayerDbSetPickedFlag(PlayerCursor *pObject, unsigned char side, int a);
}

#endif
