#ifndef ENGINE_MEMCARDMGR_H
#define ENGINE_MEMCARDMGR_H

/* Memory-card manager (src/engine/memcardmgr.c) and the card format call of src/engine/memorycard.c,
   as the game's memory-card screens call them. */
extern "C" {
int MemCFormatPort(int, char *, int);
void MemCardMgrEnablePolling(int);
void MemCardMgrSetIdleMode(int);
void MemCardMgrStartOperation(int);
void MemCardMgrUnmount(int);
void MemCardMgrSetPort(int);
int MemCardMgrGetPort();
void MemCardMgrSetFileStrings(const char *, const char *);
void MemCardMgrSetSlot(int);
void MemCardMgrSetGameCode(const char *, int);
void MemCardMgrGetFileTitle(char *, int);
int MemCardMgrGetSlotInfo(int, int, char *, int, char *, int, unsigned char *);
void MemCardMgrGetSlotEntryName(int, int, char *, int);
int MemCardMgrFindSlot(const char *, int, unsigned char *);
int MemCardMgrIsSlotCorrupt(int, int);
}

#endif
