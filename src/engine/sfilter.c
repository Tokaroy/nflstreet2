/* Sound filter chain (sfilter.c): inserts a filter node into a chain ordered by priority, and removes
   one. */

#include "engine/sndsys.h"

extern "C" {

void SFILTER_add(SndFilterNode_t **list, SndFilterNode_t *node)
{
    SndFilterNode_t *prev;
    SndFilterNode_t *cur;

    prev = 0;
    cur = *list;
    while (cur != 0 && cur->m18 < node->m18) {
        prev = cur;
        cur = cur->m8;
    }
    node->m8 = cur;
    if (cur != 0) {
        cur->m10 = node;
    }
    if (prev == 0) {
        *list = node;
    } else {
        prev->m8 = node;
        node->m10 = prev;
    }
}

void SFILTER_remove(SndFilterNode_t **list, SndFilterNode_t *node)
{
    SndFilterNode_t *prev = *list;
    if (node == prev) {
        *list = prev->m8;
        return;
    }
    while (prev->m8 != 0 && prev->m8 != node) {
        prev = prev->m8;
    }
    if (prev->m8 != 0 && prev->m8 == node) {
        node = node->m8;
        if (node != 0) {
            node->m10 = prev;
        }
        prev->m8 = prev->m8->m8;
    }
}

}
