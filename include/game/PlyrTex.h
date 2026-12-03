#ifndef GAME_PLYRTEX_H
#define GAME_PLYRTEX_H

#include "game/FMCAPPORT.h"
#include "engine/tmtexlib.h"

struct PlyrObj_t;

/* Entry of the table walked by PlyrTexApplyFilters: a texture name looked up with
   ModelTexDescFind, a flag, and the descriptor passed to TMTexLibSetFilterParm. */
struct PlyrTexPartFilter {
    const char *mpName;
    unsigned char mUnknown4;
    TMTexFilterDesc_t mUnknown8;
};

extern "C" {
void PlyrTexRequestNameplate(PlyrObj_t *pPlayer);
void *PlyrTexGetLib(int player);
void PlyrTexFreeDesc(ModelTexSlot_t *pDesc);
void PlyrTexCopy(void *pDest, void *pSrc, unsigned int size);
void PlyrTexApplyFilters(ModelTexSlot_t *pDescs, PlyrTexPartFilter *pEntries);
}

#endif
