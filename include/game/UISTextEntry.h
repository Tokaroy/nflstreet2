#ifndef GAME_UISTEXTENTRY_H
#define GAME_UISTEXTENTRY_H

/* 12-byte text argument passed by address in message argument lists and in
   the list given to UISLoadModalScreen: a length word at +4 and a string pointer at
   +8. */
struct UISTextEntry_t {
    int mUnknown0;
    int mLength;
    char *mpText;
};

#endif
