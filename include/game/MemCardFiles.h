#ifndef GAME_MEMCARDFILES_H
#define GAME_MEMCARDFILES_H

/* Save-slot queries of src/game/MemCardFiles.cpp used by the other memory-card screens. */
extern "C" {
int MemCardFilesIsSlotSaved(int, int);
int MemCardFilesGetSlotPort(int, int);
}

#endif
