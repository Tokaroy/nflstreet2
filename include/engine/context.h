#ifndef ENGINE_CONTEXT_H
#define ENGINE_CONTEXT_H

/* One entry of a controller context table: the action id it reports, its flags (0x8000 ends the
   table), the pad value it reads, its dead zone and scale, and the inverse dead zone that
   ConSetChannelInfo fills in when the table is installed. */
typedef struct ConEntry_t {
    unsigned int mId;
    unsigned short mFlags;
    unsigned short mIndex;
    float mDeadZone;
    float mScale;
    float mInvDeadZone;
} ConEntry_t;

#endif
