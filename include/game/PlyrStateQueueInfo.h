#ifndef GAME_PLYRSTATEQUEUEINFO_H
#define GAME_PLYRSTATEQUEUEINFO_H

struct PlyrStateHandlerSet_t;

struct PlyrStateQueueInfo_t {
    unsigned short mUnknown0;
    unsigned short mCount;
    PlyrStateHandlerSet_t *mpHandlers;
};

extern "C" void PlyrStateQueueRegister(int kind, PlyrStateQueueInfo_t *pQueue);

#endif
