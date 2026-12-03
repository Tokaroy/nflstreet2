#ifndef GAME_PLYRSTATEMSG_H
#define GAME_PLYRSTATEMSG_H

/* 4-byte message cleared by memset and posted to a player's queue
   through PlyrStateQueueInsertNext, PlyrStateQueueAppend or PlyrStateQueueSet. */
struct PlyrStateMsg_t {
    unsigned char mId;
    unsigned char mUnknown1[3];
};

struct PlyrInfo_t;
struct PlyrStateQueueEntry_t;

extern "C" {
void PlyrStateQueueInsertNext(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
void PlyrStateQueueAppend(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
void PlyrStateQueueSet(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
}

#endif
