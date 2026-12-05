/* Memory card helpers for the front end: maps a request to its save type and writes a size as
   "N block(s)" for the memory card messages; also an event hook and start/stop hooks that do nothing;
   and the plain-text message builders for each card action (delete, format, load, rename, save and
   the card status). */
#include <stdio.h>
#include <string.h>
#include "game/MemCardUtil.h"

#define MEMCARDUTIL_RULE "--------------------------------------------------------------------------------------------------------------------------------"
#define MEMCARDUTIL_RULE_SHORT "----------------------------------------"

/* The card's slot letter, or the name of the device given. */
static void _MemCardUtilFormatDevice(int port, const char *pName, char *pOut)
{
    if (pName == 0) {
        sprintf(pOut, "%c", 'A' + port);
    } else {
        sprintf(pOut, "%s", pName);
    }
}

/* Deleting, deleted or not deleted: a 128-dash rule and up to four lines. */
static void _MemCardUtilDeleteText(int state, int port, const char *pFile, char *pRule, char *pText1,
                                   char *pText2, char *pText3, char *pText4)
{
    char slot[16];

    _MemCardUtilFormatDevice(port, 0, slot);
    strcpy(pRule, MEMCARDUTIL_RULE);
    switch (state) {
    case 0:
        strcpy(pText1, pFile);
        strcat(pText1, "from Memory Card Slot ");
        strcat(pText1, slot);
        strcat(pText1, ".");
        strcpy(pText2, "Do not turn off power");
        strcpy(pText3, "or remove Memory Card");
        strcpy(pText4, "in Memory Card Slot ");
        strcat(pText4, slot);
        strcat(pText4, ".");
        break;
    case 1:
        strcpy(pText1, "File deleted from Memory Card");
        strcpy(pText2, "in Memory Card Slot ");
        strcat(pText2, slot);
        strcat(pText2, ".");
        break;
    default:
        strcpy(pText1, "Unable to delete from Memory Card");
        strcpy(pText2, "in Memory Card Slot ");
        strcat(pText2, slot);
        strcat(pText2, ".");
        break;
    }
}

/* Formatted, damaged or not formatted: a 40-dash rule and two lines. */
static void _MemCardUtilFormatText(int state, int port, char *pRule, char *pText1, char *pText2)
{
    char slot[16];

    _MemCardUtilFormatDevice(port, 0, slot);
    strcpy(pRule, MEMCARDUTIL_RULE_SHORT);
    switch (state) {
    case 0:
        strcpy(pText1, "Format successful on Memory Card");
        strcpy(pText2, "in Memory Card Slot ");
        strcat(pText2, slot);
        strcat(pText2, ".");
        break;
    case 1:
        strcpy(pText1, "The Memory Card in Memory Card Slot ");
        strcat(pText1, slot);
        strcpy(pText2, "is damaged and cannot be used.");
        break;
    default:
        strcpy(pText1, "Unable to format Memory Card");
        strcpy(pText2, "in Memory Card Slot ");
        strcat(pText2, slot);
        strcat(pText2, ".");
        break;
    }
}

/* Loaded (perhaps corrupt), not loaded, or loading. */
static void _MemCardUtilLoadText(int state, int port, char *pText1, char *pText2)
{
    char slot[16];

    _MemCardUtilFormatDevice(port, 0, slot);
    switch (state) {
    case 0:
        strcpy(pText1, "File loaded from Memory Card");
        strcpy(pText2, "Slot ");
        strcat(pText2, slot);
        strcat(pText2, ".  Saved data may be corrupt.");
        break;
    case 1:
        strcpy(pText1, "Unable to load from Memory Card in Memory Card");
        strcpy(pText2, "Slot ");
        strcat(pText2, slot);
        strcat(pText2, ".");
        break;
    case 2:
        strcpy(pText1, "Unable to load from Memory Card");
        strcpy(pText2, "in Memory Card Slot ");
        strcat(pText2, slot);
        strcat(pText2, ".");
        break;
    default:
        strcpy(pText1, "Do not turn off power");
        strcat(pText1, " or remove Memory Card");
        strcpy(pText2, "in Memory Card Slot ");
        strcat(pText2, slot);
        strcat(pText2, ".");
        break;
    }
}

/* Renamed or not renamed. */
static void _MemCardUtilRenameText(int state, int port, char *pText1, char *pText2)
{
    char slot[16];

    _MemCardUtilFormatDevice(port, 0, slot);
    if (state == 0) {
        strcpy(pText1, "File renamed on Memory Card");
    } else {
        strcpy(pText1, "Unable to rename on Memory Card");
    }
    strcpy(pText2, "in Memory Card Slot ");
    strcat(pText2, slot);
    strcat(pText2, ".");
}

/* Saved, not saved for want of plays, or not saved. */
static void _MemCardUtilSaveText(int state, int port, char *pText1, char *pText2)
{
    char slot[16];

    _MemCardUtilFormatDevice(port, 0, slot);
    switch (state) {
    case 0:
        strcpy(pText1, "File saved on Memory Card");
        strcpy(pText2, "");
        break;
    case 1:
        sprintf(pText1, "Unable to save to Memory Card in Memory Card Slot %s", slot);
        strcpy(pText2, "because you have no plays in your playbook.");
        break;
    default:
        strcpy(pText1, "Unable to save to Memory Card");
        sprintf(pText2, "in Memory Card Slot %s.", slot);
        break;
    }
}

/* The state of the card in a slot. */
static void _MemCardUtilStatusText(int status, int port, char *pText1, char *pText2)
{
    pText2[0] = 0;
    switch (status) {
    case 0:
        strcpy(pText1, "No Memory Card found");
        break;
    case 1:
        strcpy(pText1, "Unformatted Memory Card");
        break;
    case 2:
        strcpy(pText1, "Incompatible Memory Card");
        break;
    case 3:
        strcpy(pText1, "Corrupt Memory Card");
        break;
    case 4:
        strcpy(pText1, "Damaged Memory Card");
        break;
    case 5:
        strcpy(pText1, "The Memory Card");
        strcpy(pText2, "is formatted for another market.");
        break;
    case 6:
        strcpy(pText1, "Another device");
        break;
    }
    if (status == 0) {
        strcpy(pText2, "Please insert a Memory Card.");
    } else if (status == 7) {
        strcpy(pText1, "Memory Card found");
        sprintf(pText2, "Slot %c", 'A' + port);
    }
}

extern "C" {

void CommaFormatInt(int value, char *pOut, int size);

void MemCardUtilHandleEvent(int a, int b, float c)
{
}

void MemCardUtilInit(void)
{
}

void MemCardUtilShutdown(void)
{
}

int MemCardUtilGetSaveType(int value)
{
    switch (value) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        return 1;
    case 7:
        return 3;
    case 8:
        return 2;
    case 0:
        return 0;
    }
    return 0;
}

/* Writes a byte count as a number of 8 KB blocks, rounded up, followed by
   " block" or " blocks" and pText when one is given; a negative count
   writes a blank. */
void MemCardUtilFormatBlocks(int value, char *pOut, int size, int unused, const char *pText)
{
    int blocks;

    if (value < 0) {
        strcpy(pOut, " ");
        return;
    }
    blocks = 1;
    if ((value & 0x1FFF) == 0) {
        blocks = 0;
    }
    blocks += value >> 13;
    if (pText) {
        CommaFormatInt(blocks, pOut, size);
        if (blocks == 1) {
            strcat(pOut, " block ");
            strcat(pOut, pText);
        } else {
            strcat(pOut, " blocks ");
            strcat(pOut, pText);
        }
    } else {
        CommaFormatInt(blocks, pOut, size);
        if (blocks == 1) {
            strcat(pOut, " block");
        } else {
            strcat(pOut, " blocks");
        }
    }
}
}
