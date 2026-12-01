#ifndef GAME_FEPLYRLOAD_H
#define GAME_FEPLYRLOAD_H

struct PlyrObj_t;

extern "C" {
void FEPlyrLoadInit(void);
void FEPlyrLoadShutdown(void);
unsigned char FEPlyrLoadIsActive(void);
void FEPlyrLoadRequest(int index, const char *pName, unsigned char priority, int force);
void FEPlyrLoadRequestReload(int index, unsigned char priority);
void FEPlyrLoadSetPriority(int index, unsigned char priority);
unsigned char FEPlyrLoadIsQueued(int index);
unsigned char FEPlyrLoadIsShown(PlyrObj_t *pPlayer);
void FEPlyrLoadGetScale(PlyrObj_t *pPlayer, float *pScale);
unsigned char FEPlyrLoadSetScaleRamp(unsigned char value);
}

#endif
