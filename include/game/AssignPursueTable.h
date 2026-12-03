#ifndef GAME_ASSIGNPURSUETABLE_H
#define GAME_ASSIGNPURSUETABLE_H

/* Eight-byte entry of the third array: a distance and the player index it
   belongs to (AssignPursueFillDistances). */
struct AssignPursueDist_t {
    float mUnknown0;
    unsigned char mUnknown4;
};

/* 24-byte state allocated through SyncStateRegister under the id 'purs'
   (AssignPursueInit) and returned by AssignPursueGet. Its four arrays each hold
   mUnknown16 elements. */
struct AssignPursueTable_t {
    unsigned char *mpUnknown0;
    unsigned char *mpUnknown4;
    AssignPursueDist_t *mpUnknown8;
    int *mpUnknown12;
    short mUnknown16;
    unsigned char mUnknown18;
    unsigned char mUnknown19;
    unsigned char mUnknown20;
    char mUnknown21[3];
};

extern "C" AssignPursueTable_t *AssignPursueGet(void);

#endif
