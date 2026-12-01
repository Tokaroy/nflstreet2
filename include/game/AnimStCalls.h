#ifndef GAME_ANIMSTCALLS_H
#define GAME_ANIMSTCALLS_H

struct AnimStStateData_t;

/* Calls on the collection of four 100-byte records whose halfword +4 is the
   key (AnimStGetStateData compares it with lhz 4 and returns the record + 16 or
   null; AnimStGetCurrentState returns the halfword +4 of the record whose halfword +6
   is 3, or 0xFFFF). */
extern "C" {
int AnimStStartState(void *pA, void *pB, void *pC, unsigned short key, float value, void *p);
AnimStStateData_t *AnimStGetStateData(void *p, unsigned short key);
unsigned short AnimStGetCurrentState(void *p);
void AnimStSetStateFlags(void *p, unsigned short key, unsigned short flags);
float AnimStGetStateDelay(void *p, unsigned short key);
}

#endif
