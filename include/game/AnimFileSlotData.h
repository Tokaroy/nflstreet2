#ifndef GAME_ANIMFILESLOTDATA_H
#define GAME_ANIMFILESLOTDATA_H

/* Record returned by AnimFileGetPtrFromSlot for a valid handle (the word at entry +12
   of the 32-byte handle table); AnimFileGetFrame forwards it to AnimFileGetFramePerState. */
struct AnimFileSlotData_t {
    char mUnknown0[3];
    unsigned char mUnknown3;
};

extern "C" {
AnimFileSlotData_t *AnimFileGetPtrFromSlot(int handle);
}

#endif
