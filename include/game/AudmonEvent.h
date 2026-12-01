#ifndef GAME_AUDMONEVENT_H
#define GAME_AUDMONEVENT_H

#include "game/PlyrInfo.h"

/* Record returned by AudmonEventGetRecord and handed to the registered callbacks. */
struct AudmonEvent_t {
    int mUnknown0;
    Vec3_t mPos;
    union {
        unsigned int mValue;
        void *mpObject;
    } mUnknown10;
    int mUnknown14;
    int mUnknown18;
    int mUnknown1C;
    unsigned short mType;
};

#include "engine/Callback_80238570.h"

extern "C" {
void AudmonEventInit(void);
void AudmonEventShutdown(void);
void AudmonEventStartInGame(void);
void AudmonEventClear(void);
void AudmonEventPost(int type, Vec3_t *pPos);
void AudmonEventPostArgs(int type, Vec3_t *pPos, int a, int b, int c);
void AudmonEventPostId(int type, Vec3_t *pPos, int id, int a, int b, int c);
void AudmonEventAddListener(AudmonEventFn_t pCallback);
void AudmonEventRemoveListener(AudmonEventFn_t pCallback);
}

#endif
