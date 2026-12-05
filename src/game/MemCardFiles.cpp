/* Memory card save files: the table of the game's save types (options, user
   records, exported players) and the files known on the card for each, with
   their names, descriptions and data checksums. It decides which files have
   unsaved changes, picks unique file names and starts card saves and loads for
   the memory card screens. */

#include "engine/dbmodules.h"
#include <stdio.h>
#include <string.h>

#include "engine/memcardmgr.h"
#include "game/MemCardFiles.h"
#include "game/PlayerSave.h"
#include "game/MemCardCallbacks.h"
#include "engine/MemAlloc.h"
#include "game/ResOpenDevice.h"
#include "game/ResLoad.h"
#include "game/DbUserSetCurrent.h"

struct SaveSlot {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    unsigned char mInUse;
    unsigned char mUnknownD;
    unsigned char mUnknownE;
    unsigned char mUnknownF;
    char mUnknown10[0x11];
    char mUnknown21[0x20];
    char mUnknown41[0xF];
};

struct SaveType {
    unsigned int mUnknown0;
    int mUnknown4;
    unsigned char mMaxSlots;
    unsigned char mNumUsed;
    const char *mpUnknownC;
    const char *mpUnknown10;
    SaveSlot *mpSlots;
};

struct SaveFileDesc {
    int mUnknown0;
    int mUnknown4;
    char mGameCode[8];
    const char *mpUnknown10;
};

struct SaveComment {
    char mTitle[0x20];
    char mComment[0x20];
};

extern "C" {

extern SaveStreamOps_t gChecksumCRC32StreamType;
extern char File_IconsStr[];

void MemCardMgrInit(void);
void MemCardMgrSetFileTypes(SaveFileDesc *, int);
void MemCardMgrSetCallbacks(int (*)(char *, int, MemCardComment *), void (*)(void), void (*)(int, unsigned char **, unsigned int *), void (*)(int));
int MemCEnableCache(int, int);
void MemCardMgrSetFileOptions(int, int);
void MemCardMgrShutdown(void);
int ResGetSize(void *, int);
int MemCardMgrGetFileSize(int, unsigned int, int);
int MemCardMgrGetFileCapacity(int, unsigned int, int);
void DbUserSave(SaveRequest_t *, SaveStreamOps_t *);
int MemCardMgrGetSlot(void);
void MemCardMgrGetFileName(char *, int);
int MemCardMgrGetCardType(int);
void MemCardMgrFormatCardType(int, int, char *, int);
void UserProfileTouch(signed char);
int MemCardMgrGetFileType(void);
int MemCardUpdateSaveLoad(int, int *, int *);
int MemCardMgrGetResult(int *);
void MemCardMgrSetFileType(int);
void MemCardMgrSetFileHeader(SaveComment *);
void MemCardMgrSetFileSize(int);
int MemCardUIIsNameFree(int, const char *);
void SysReleaseTimeFunc(void);

unsigned int MemCardFilesGetFileSize(int type);
int MemCardFilesComputeChecksum(int type, int index);
void MemCardFilesRemoveSlot(int type, int index);
int MemCardFilesIsChanged(int type, int index);
void MemCardFilesGetSlotName(int type, int index, char *buf, int size);
int MemCardFilesIsUsed(int type, int index);
void MemCardFilesGetSaveTarget(int *pType, int *pIndex);
}

void *_MemCardFiles_pResDevice = 0;
int _MemCardFiles_iSaveType = -1;
int _MemCardFiles_iSaveIndex = -1;
int _MemCardFiles_iLoadType = -1;
int _MemCardFiles_iLoadIndex = -1;
int _MemCardFiles_iOperation = 0;
unsigned char _MemCardFiles_bUseSlotState = 0;

SaveType _MemCardFiles_aTypes[4] = {
    { 0, 0, 0, 0, "All", "All", 0 },
    { 0x3000, 1, 1, 0, "Options", "Options", 0 },
    { 0x2F400, 2, 2, 0, "UserID", "UserID", 0 },
    { 0x100, 0, 2, 0, "Plyr Export", "Player", 0 },
};

SaveFileDesc _MemCardFiles_aFileDescs[4] = {
    { 0, 0, "GN7E-69", 0 },
    { 1, 0, "GN7E-69", 0 },
    { 0x10, 0, "GN7E-69", 0 },
    { 0x10, 0, "GN7E-69", 0 },
};

extern "C" {

void MemCardFilesGetIcon(int type, unsigned char **pOptional, unsigned int *pOut)
{
    MemCardGetIcon(_MemCardFiles_pResDevice, _MemCardFiles_aTypes[type].mUnknown4, pOptional, pOut);
}

void MemCardFilesFreeIcon(int type)
{
    ResUnLoad(_MemCardFiles_pResDevice, _MemCardFiles_aTypes[type].mUnknown4);
}

void MemCardFilesSetSlotName(SaveSlot *slot, const char *name)
{
    unsigned int len = strlen(name);
    unsigned int i;

    strcpy(slot->mUnknown10, name);
    for (i = len; i < sizeof(slot->mUnknown10); i++) {
        slot->mUnknown10[i] = 0;
    }
}

int MemCardFilesFindName(int type, const char *name, unsigned int index, unsigned int *pIndex)
{
    char buf[0x20];
    int unused = 1;
    unsigned int i;

    for (i = index; i < _MemCardFiles_aTypes[type].mMaxSlots; i++) {
        SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[i];
        if (slot->mInUse) {
            MemCardFilesGetSlotName(type, i, buf, 0x20);
            if (strcmp(name, buf) == 0) {
                unused = 0;
                break;
            }
        }
    }
    if (pIndex) {
        *pIndex = i;
    }
    return unused;
}

void MemCardFilesInit(void)
{
    unsigned int i;

    _MemCardFiles_pResDevice = ResOpenDevice(File_IconsStr, 0x2C);
    MemCardMgrInit();
    MemCardMgrEnablePolling(0);
    for (i = 0; i <= 3; i++) {
        _MemCardFiles_aFileDescs[i].mpUnknown10 = _MemCardFiles_aTypes[i].mpUnknown10;
        _MemCardFiles_aFileDescs[i].mUnknown4 = MemCardFilesGetFileSize(i);
        _MemCardFiles_aTypes[i].mNumUsed = 0;
        if (_MemCardFiles_aTypes[i].mMaxSlots) {
            _MemCardFiles_aTypes[i].mpSlots = (SaveSlot *)MemAllocMem(_MemCardFiles_aTypes[i].mMaxSlots * sizeof(SaveSlot), 0, 0);
            memset(_MemCardFiles_aTypes[i].mpSlots, 0, _MemCardFiles_aTypes[i].mMaxSlots * sizeof(SaveSlot));
        }
    }
    MemCardMgrSetFileTypes(_MemCardFiles_aFileDescs, 4);
    MemCardMgrSetCallbacks(MemCardGetNameFromComment, MemCardNullCallback, MemCardFilesGetIcon, MemCardFilesFreeIcon);
    MemCardMgrSetGameCode("GN7E-69", 0);
    MemCEnableCache(1, 0x8000);
    MemCardMgrSetFileOptions(1, 1);
}

void MemCardFilesShutdown(void)
{
    int i;

    MemCardMgrShutdown();
    ResClose(_MemCardFiles_pResDevice);
    for (i = 0; i < 4; i++) {
        if (_MemCardFiles_aTypes[i].mpSlots) {
            MemFree(_MemCardFiles_aTypes[i].mpSlots);
            _MemCardFiles_aTypes[i].mpSlots = 0;
        }
    }
}

unsigned int MemCardFilesGetFileSize(int type)
{
    return MemCardMgrGetFileSize(type, _MemCardFiles_aTypes[type].mUnknown0, ResGetSize(_MemCardFiles_pResDevice, _MemCardFiles_aTypes[type].mUnknown4));
}

int MemCardFilesGetDataSize(int type)
{
    return MemCardMgrGetFileCapacity(type, _MemCardFiles_aTypes[type].mUnknown0, ResGetSize(_MemCardFiles_pResDevice, _MemCardFiles_aTypes[type].mUnknown4));
}

int MemCardFilesComputeChecksum(int type, int index)
{
    SaveRequest_t request;
    int result = -1;

    request.mUnknown10 = 0;
    request.mTarget = (int)&result;
    switch (type) {
    case 3:
        DbUserSetCurrent(DbUserGetId((signed char)index));
        PlayerSaveOnSave(&request, &gChecksumCRC32StreamType);
        break;
    case 2:
        DbUserSetCurrent(DbUserGetId((signed char)index));
        DbUserSave(&request, &gChecksumCRC32StreamType);
        break;
    case 1:
        DbEvasSaveStream(&result, &gChecksumCRC32StreamType);
        break;
    }
    return result;
}

void MemCardFilesUpdateSlot(int type, int index, int value)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    if (slot->mInUse) {
        slot->mUnknown0 = MemCardMgrGetPort();
        slot->mUnknown4 = MemCardMgrGetSlot();
        slot->mUnknown8 = value;
        MemCardMgrGetFileTitle(slot->mUnknown10, 0x11);
        MemCardMgrGetFileName(slot->mUnknown21, 0x20);
        MemCardMgrFormatCardType(MemCardMgrGetCardType(slot->mUnknown0), slot->mUnknown0, slot->mUnknown41, 0x20);
        if (_MemCardFiles_bUseSlotState) {
            slot->mUnknownF = 0;
        }
        slot->mUnknownE = 0;
    }
}

void MemCardFilesAddSlot(int type, int index, int value, const char *name)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    if (slot->mInUse) {
        MemCardFilesRemoveSlot(type, index);
    }
    _MemCardFiles_aTypes[type].mNumUsed++;
    slot->mInUse = 1;
    slot->mUnknownD = 1;
    if (type == 2 || type == 3) {
        UserProfileTouch(index);
    }
    slot->mUnknown0 = MemCardMgrGetPort();
    slot->mUnknown4 = MemCardMgrGetSlot();
    MemCardMgrGetSlotInfo((signed char)slot->mUnknown4, type, slot->mUnknown21, 0x20, 0, 0, 0);
    MemCardMgrFormatCardType(MemCardMgrGetCardType(slot->mUnknown0), slot->mUnknown0, slot->mUnknown41, 0x20);
    slot->mUnknown8 = value;
    if (_MemCardFiles_bUseSlotState) {
        slot->mUnknownF = 0;
    }
    slot->mUnknownE = 0;
    MemCardFilesSetSlotName(slot, name);
}

int MemCardFilesPollOperation(int *arg)
{
    int done;

    switch (MemCardMgrGetFileType()) {
    case 1:
    case 2:
    case 3:
        _MemCardFiles_iOperation = MemCardUpdateSaveLoad(_MemCardFiles_iOperation, &done, arg);
        break;
    default:
        done = MemCardMgrGetResult(arg);
        break;
    }
    if (done) {
        _MemCardFiles_iOperation = 0;
    }
    return done;
}

void MemCardFilesGetTypeName(int type, char *buf, int size)
{
    strcpy(buf, _MemCardFiles_aTypes[type].mpUnknownC);
}

void MemCardFilesGetDefaultName(int type, char *buf, int size)
{
    strcpy(buf, _MemCardFiles_aTypes[type].mpUnknown10);
}

void MemCardFilesResetSlot(int type, int index, int update)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    if (!slot->mInUse) {
        _MemCardFiles_aTypes[type].mNumUsed++;
        slot->mInUse = 1;
        slot->mUnknownD = 1;
    }
    slot->mUnknown0 = -1;
    slot->mUnknown4 = -1;
    slot->mUnknown8 = -1;
    strcpy(slot->mUnknown10, " ");
    strcpy(slot->mUnknown21, "unsaved");
    strcpy(slot->mUnknown41, " ");
    if (update) {
        slot->mUnknown8 = MemCardFilesComputeChecksum(type, index);
    }
}

void MemCardFilesStoreChecksum(int type, int index)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    slot->mUnknown8 = MemCardFilesComputeChecksum(type, index);
}

void MemCardFilesInvalidateChecksum(int type, int index)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    slot->mUnknown8 = MemCardFilesComputeChecksum(type, index) + 1;
}

int MemCardFilesNeedsSave(int type, int index)
{
    int result = 0;

    if (MemCardFilesIsUsed(type, index) && MemCardFilesIsChanged(type, index)) {
        result = 1;
    }
    return result;
}

void MemCardFilesRemoveSlot(int type, int index)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    if (slot->mInUse) {
        _MemCardFiles_aTypes[type].mNumUsed--;
        slot->mInUse = 0;
    }
}

void MemCardFilesClearSlotInfo(int type, int index)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    slot->mUnknown0 = -1;
    slot->mUnknown4 = -1;
    slot->mUnknown8 = -1;
    slot->mUnknownE = 0;
    strcpy(slot->mUnknown21, "unsaved");
    strcpy(slot->mUnknown41, " ");
}

void MemCardFilesClearSlotPort(int type, int index)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    slot->mUnknown0 = -1;
}

void MemCardFilesCopySlot(int dstType, int dstIndex, int srcType, int srcIndex)
{
    SaveSlot *dst = &_MemCardFiles_aTypes[dstType].mpSlots[dstIndex];
    SaveSlot *src = &_MemCardFiles_aTypes[srcType].mpSlots[srcIndex];

    if (!dst->mInUse) {
        _MemCardFiles_aTypes[dstType].mNumUsed++;
    }
    *dst = *src;
}

int MemCardFilesIsSlotChanged(int type, int index)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];
    int changed = 0;

    if (_MemCardFiles_bUseSlotState) {
        if (slot->mUnknownF == 2) {
            slot->mUnknownF = 0;
            if (slot->mUnknown8 != MemCardFilesComputeChecksum(type, index)) {
                slot->mUnknownF = 1;
            }
        }
        if (slot->mUnknownF == 1) {
            changed = 1;
        }
    } else if (slot->mUnknown8 != MemCardFilesComputeChecksum(type, index)) {
        changed = 1;
    }
    return changed;
}

int MemCardFilesIsChanged(int type, int index)
{
    int changed = 0;
    SaveSlot *slot;
    int t;
    int i;

    if (type == 0) {
        for (t = 1; !changed && t <= 3; t++) {
            for (i = 0; !changed && i < _MemCardFiles_aTypes[t].mMaxSlots; i++) {
                slot = &_MemCardFiles_aTypes[t].mpSlots[i];
                if (slot->mInUse) {
                    changed = MemCardFilesIsSlotChanged(t, i);
                }
            }
        }
    } else if (index == 0xFF) {
        for (i = 0; !changed && i < _MemCardFiles_aTypes[type].mMaxSlots; i++) {
            slot = &_MemCardFiles_aTypes[type].mpSlots[i];
            if (slot->mInUse) {
                changed = MemCardFilesIsSlotChanged(type, i);
            }
        }
    } else {
        changed = MemCardFilesIsSlotChanged(type, index);
    }
    return changed;
}

int MemCardFilesQuerySlot(int a, int b)
{
    return 0;
}

int MemCardFilesIsSlotSaved(int type, int index)
{
    return strcmp(_MemCardFiles_aTypes[type].mpSlots[index].mUnknown21, "unsaved") != 0;
}

int MemCardFilesGetSlotPort(int type, int index)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    return slot->mUnknown0;
}

int MemCardFilesGetSlotFileNumber(int type, int index)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    return slot->mUnknown4;
}

void MemCardFilesRenameSlot(int type, int index, char *name)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    slot->mUnknownE = 0;
    slot->mUnknown0 = -1;
    slot->mUnknown4 = -1;
    strcpy(slot->mUnknown41, " ");
    MemCardFilesSetSlotName(slot, name);
}

void MemCardFilesSetSlotLocation(int type, int index, int a, int b)
{
    SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];

    slot->mUnknown0 = a;
    slot->mUnknown4 = b;
}

void MemCardFilesGetSlotName(int type, int index, char *buf, int size)
{
    strcpy(buf, _MemCardFiles_aTypes[type].mpSlots[index].mUnknown10);
}

int MemCardFilesIsUsed(int type, int index)
{
    int used = 0;
    int i;

    if (type == 0) {
        used = 1;
    } else if (index == 0xFF) {
        for (i = 0; i < _MemCardFiles_aTypes[type].mMaxSlots; i++) {
            if (_MemCardFiles_aTypes[type].mpSlots[i].mInUse) {
                used = 1;
            }
        }
    } else {
        SaveSlot *slot = &_MemCardFiles_aTypes[type].mpSlots[index];
        used = slot->mInUse;
    }
    return used;
}

void MemCardFilesGetListedSlot(int type, int n, int *pType, int *pIndex, int all)
{
    int count = 0;
    int t;
    unsigned int i;

    for (t = 1; t <= 3; t++) {
        if (type == t || type == 0) {
            for (i = 0; i < _MemCardFiles_aTypes[t].mMaxSlots; i++) {
                SaveSlot *slot = &_MemCardFiles_aTypes[t].mpSlots[i];
                if (slot->mInUse && slot->mUnknownD && (all || MemCardFilesIsChanged(t, i))) {
                    if (count == n) {
                        *pType = t;
                        *pIndex = i;
                        return;
                    }
                    count++;
                }
            }
        }
    }
}

void MemCardFilesSetSaveTarget(int a, int b)
{
    _MemCardFiles_iSaveType = a;
    _MemCardFiles_iSaveIndex = b;
    MemCardMgrSetFileType(a);
}

void MemCardFilesGetSaveTarget(int *a, int *b)
{
    if (a) {
        *a = _MemCardFiles_iSaveType;
    }
    if (b) {
        *b = _MemCardFiles_iSaveIndex;
    }
}

void MemCardFilesStartSave(int flag)
{
    char date[0x11];
    SaveComment comment;
    char name[0x80];

    MemCardFilesGetTypeName(_MemCardFiles_iSaveType, name, 0x80);
    MemCardMgrGetFileTitle(date, 0x11);
    memset(&comment, 0, sizeof(comment));
    strcpy(comment.mTitle, "NFL STREET 2");
    sprintf(comment.mComment, "%s-%s", name, date);
    MemCardMgrSetFileHeader(&comment);
    MemCardMgrSetFileSize(MemCardFilesGetDataSize(_MemCardFiles_iSaveType));
    _MemCardFiles_iOperation = 1;
    if (flag) {
        MemCardMgrStartOperation(4);
    } else {
        MemCardMgrStartOperation(5);
    }
}

void MemCardFilesSetLoadTarget(int a, int b)
{
    _MemCardFiles_iLoadType = a;
    _MemCardFiles_iLoadIndex = b;
    MemCardMgrSetFileType(a);
}

void MemCardFilesGetLoadTarget(int *a, int *b)
{
    if (a) {
        *a = _MemCardFiles_iLoadType;
    }
    if (b) {
        *b = _MemCardFiles_iLoadIndex;
    }
}

void MemCardFilesStartLoad(void)
{
    _MemCardFiles_iOperation = 7;
    MemCardMgrStartOperation(3);
}

void MemCardFilesMakeName(int type, char *name, int unique)
{
    char buf[0x20];
    int curType;
    int curIndex;
    int maxLen;
    int i;

    if (type == 1) {
        MemCardFilesGetDefaultName(1, name, 0x20);
        sprintf(name, "%s", name);
        return;
    }
    MemCardFilesGetSaveTarget(&curType, &curIndex);
    MemCardFilesGetSlotName(curType, curIndex, name, 0x20);
    maxLen = 12;
    name[maxLen] = 0;
    if (MemCardUIIsNameFree(type, name) && (!unique || MemCardFilesFindName(type, name, 0, 0))) {
        return;
    }
    if (strlen(name) > maxLen - 1) {
        name[maxLen - 1] = 0;
    }
    for (i = 1; i <= 12; i++) {
        sprintf(buf, "%s%d", name, i);
        if (MemCardUIIsNameFree(type, buf) && (!unique || MemCardFilesFindName(type, buf, 0, 0))) {
            break;
        }
    }
    if (!MemCardUIIsNameFree(type, buf) || (unique && !MemCardFilesFindName(type, buf, 0, 0))) {
        if (strlen(name) > maxLen - 1) {
            name[maxLen - 1] = 0;
        }
        for (i = 13; i <= 99; i++) {
            sprintf(buf, "%s%d", name, i);
            if (MemCardUIIsNameFree(type, buf) && (!unique || MemCardFilesFindName(type, buf, 0, 0))) {
                break;
            }
        }
    }
    strcpy(name, buf);
}

void MemCardFilesIdle(void)
{
    SysReleaseTimeFunc();
}

int MemCardFilesGetTotalSize(void)
{
    int total = MemCardFilesGetFileSize(1);

    total += MemCardFilesGetFileSize(2);
    total += MemCardFilesGetFileSize(3);
    return total;
}

int MemCardFilesFindNameOnPort(int value, int type, const char *name, unsigned int *pIndex)
{
    unsigned int i = 0;
    int found;
    int result;

    do {
        // FAKEMATCH: two do { } while (0) wrappers around the loop body; the extra loop depth changes global-alloc's
        // weighted reference counts, so the found flag takes r10 and the two slot-search temporaries r11 as in the
        // target (evidence.tsv source-form row of MemCardFilesFindNameOnPort).
        do {
            do {
                result = MemCardFilesFindName(type, name, i, pIndex) == 0;
                if (result && value != MemCardFilesGetSlotPort(type, *pIndex)) {
                    found = 0;
                    for (i = *pIndex + 1; i < _MemCardFiles_aTypes[2].mMaxSlots && !found;) {
                        if (_MemCardFiles_aTypes[type].mpSlots[i].mInUse) {
                            found = 1;
                        } else {
                            i++;
                        }
                    }
                    if (!found) {
                        result = 0;
                        for (i = *pIndex + 1; i < _MemCardFiles_aTypes[3].mMaxSlots && !found;) {
                            if (_MemCardFiles_aTypes[type].mpSlots[i].mInUse) {
                                found = 1;
                            } else {
                                i++;
                            }
                        }
                    }
                } else {
                    found = 0;
                }
            } while (0);
        } while (0);
    } while (found);
    return result;
}

}
