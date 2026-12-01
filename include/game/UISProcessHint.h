#ifndef GAME_UISPROCESSHINT_H
#define GAME_UISPROCESSHINT_H

/* One word of the argument block posted through UISProcessHint. */
union UISHintArgT {
    int i;
    float f;
    void *p;
};

/* count is the number of argument words at pArgs. */
extern "C" void UISProcessHint(void *p, int id, int count, void *pArgs);

#endif
