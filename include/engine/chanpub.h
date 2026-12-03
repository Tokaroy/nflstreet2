#ifndef ENGINE_CHANPUB_H
#define ENGINE_CHANPUB_H

/* One voice channel of the sound library's global state (sndgs +0x1CC points to the array):
   the playing patch handle, group and priority, start time and the volume, pitch and envelope
   state the mixer reads. */
typedef struct CHANPUB {
    int m0;
    short m4[8];
    int m14;
    int m18;
    unsigned short m1C;
    short m1E;
    unsigned short m20;
    unsigned char m22;
    unsigned char m23;
    unsigned short m24;
    unsigned char m26;
    unsigned char m27;
    short m28;
    unsigned char m2A;
    unsigned char m2B;
    int m2C;
    float m30;
    float m34;
    float m38;
    int m3C;
    int m40;
    int m44;
    float m48;
    unsigned short m4C;
    unsigned char m4E;
    unsigned char mUnknown4F;
    unsigned short m50[6];
    signed char m5C;
    signed char m5D;
    signed char m5E;
    signed char m5F;
    unsigned char m60;
    unsigned char mUnknown61[3];
    float *m64;
    signed char m68;
    unsigned char m69;
    unsigned char m6A;
    unsigned char m6B;
    unsigned char m6C;
    unsigned char m6D;
    unsigned short m6E;
    struct SndEnvStage_t *m70;
    int m74;
    signed char *m78;
    int m7C;
    signed char *m80;
    short m84;
    short m86;
    short m88;
    unsigned short m8A;
    unsigned short m8C;
    unsigned short m8E;
} CHANPUB;

#endif
