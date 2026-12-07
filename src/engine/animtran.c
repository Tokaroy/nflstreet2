/* Animation state transitions: when an object changes animation state, picks the transition rule
   between the outgoing and incoming animations and cross-fades, cuts or plays a transition clip. */
#include "engine/animst.h"

void _AnimTranSetTransOutWgt(AnimStInfo_t *p, unsigned short key, int frames);
AnimTranInfo_t *_AnimTranGetBestTransition(AnimStateTransList_t *pTable, AnimHeader_t *pObject, AnimChannel_t *pRecords,
                                 unsigned short fromAnim, unsigned short fromFileNum, unsigned short fromReadPos,
                                 unsigned short state, unsigned short toAnim, unsigned short toFileNum);

/* The transition list _AnimTranGetStateTransitions fills (COMMON; the units.json storage map places it). */
AnimStateTransList_t AnimTran_TransListArray;

int _AnimTranGetStateTransitions(unsigned short type, unsigned short key)
{
    AnimFileGetTransList(type, key, &AnimTran_TransListArray);
    return AnimTran_TransListArray.mCount;
}

unsigned int _AnimTranFindBestChannel(AnimStInfo_t *p, AnimHeader_t *pObject, AnimChannel_t *pRecords, unsigned short key)
{
    float highest = 0.0f;
    unsigned int best = 0xFFFF;
    unsigned int count = AnimChanGetNumActiveByState(pObject, pRecords, key);
    unsigned short i;

    for (i = 0; i < count; i++) {
        unsigned int index = AnimChanGetStateChannelByIndex(pObject, pRecords, key, i);

        if (highest < pRecords[index].mUnknown30.mUnknown0) {
            highest = pRecords[index].mUnknown30.mUnknown0;
            best = index;
        }
    }
    return best;
}

void _AnimTranSetTransOutWgt(AnimStInfo_t *p, unsigned short key, int frames)
{
    int i;

    for (i = 0; i < 4; i++) {
        if (p->mUnknown4[i].mUnknown0 == key
            || ((p->mUnknown4[i].mUnknown0 & 0x8000) && p->mUnknown4[i].mUnknown0 != 0xFFFF)) {
            AnimWgtSetLinear(&p->mUnknown4[i].mUnknown4C, -1.0f, 0.0f, frames);
        }
    }
}

void _AnimTranDoTransition(AnimStInfo_t *p, AnimHeader_t *pObject, AnimChannel_t *pRecords, unsigned short key,
                 unsigned short previous, int state, void *pOwner)
{
    // FAKEMATCH: the table is read through the alias pTable except the per-slot state test, which reads
    // AnimTran_TransListArray directly (the alias there reserves r11 in the prologue); one function-scope frames is
    // shared by the case 1 frame count and the case 3 duration, which keeps the duration in f31 as in the target.
    AnimStateTransList_t *pTable = &AnimTran_TransListArray;
    int fallback = 1;
    int i;
    float frames;

    for (i = 0; i < 4; i++) {
        if (p->mUnknown4[i].mUnknown0 == 0xFFFF) {
            p->mUnknown4[i].mUnknown6 = AnimFileGetTransitionStateFromObjType(pObject->mUnknown2);
            continue;
        }
        if (p->mUnknown4[i].mUnknown2 != state) {
            continue;
        }
        p->mUnknown4[i].mUnknown2 = 1;
        if (AnimTran_TransListArray.mState != previous) {
            _AnimTranGetStateTransitions(pObject->mUnknown2, previous);
        }
        if (pTable->mCount != 0) {
            unsigned short slotKey = p->mUnknown4[i].mUnknown0;
            unsigned int from = _AnimTranFindBestChannel(p, pObject, pRecords, slotKey);
            unsigned int to = _AnimTranFindBestChannel(p, pObject, pRecords, key);

            if (from != 0xFFFF && to != 0xFFFF) {
                AnimTranInfo_t *pTransition;

                pTransition = _AnimTranGetBestTransition(pTable, pObject, pRecords, pRecords[from].mUnknown2, pRecords[from].mUnknown4,
                                          pRecords[from].mUnknown4C.mUnknown18, key, pRecords[to].mUnknown2,
                                          pRecords[to].mUnknown4);
                if (pTransition == 0) {
                    pTransition = _AnimTranGetBestTransition(pTable, pObject, pRecords, pRecords[from].mUnknown2,
                                              pRecords[from].mUnknown4, pRecords[from].mUnknown4C.mUnknown18, key,
                                              0xFFFF, 0);
                }
                if (pTransition == 0) {
                    pTransition = _AnimTranGetBestTransition(pTable, pObject, pRecords, 0xFFFF, 0, 0, key, pRecords[to].mUnknown2,
                                              pRecords[to].mUnknown4);
                }
                if (pTransition == 0) {
                    pTransition = _AnimTranGetBestTransition(pTable, pObject, pRecords, 0xFFFF, 0, 0, key, 0xFFFF, 0);
                }
                if (pTransition != 0) {
                    switch (pTransition->mUnknown4) {
                    case 0:
                        AnimWgtSet(&p->mUnknown4[i].mUnknown4C, 0.0f, 0.0f, 0, 0);
                        fallback = 0;
                        break;
                    case 1: {
                        frames = pTransition->mUnknown6 * pRecords[from].mUnknown4C.mUnknown4 *
                                     (1.0f - pTransition->mUnknown8) +
                                 pTransition->mUnknown6 * pRecords[to].mUnknown4C.mUnknown4 * pTransition->mUnknown8;

                        _AnimTranSetTransOutWgt(p, slotKey, (unsigned int)frames);
                        AnimWgtSetLinear(&p->mUnknown4[i + 2].mUnknown4C, 0.0f,
                                    p->mUnknown4[i + 2].mUnknown4C.mUnknown4, (unsigned int)frames);
                        fallback = 0;
                        break;
                    }
                    case 2:
                        AnimWgtSet(&p->mUnknown4[i].mUnknown4C, 0.0f, 0.0f, 0, 0);
                        fallback = 0;
                        break;
                    case 3: {
                        int file;
                        int index;
                        int result;

                        p->mUnknown4[i].mUnknown6 = AnimFileGetTransitionStateFromObjType(pObject->mUnknown2);
                        file = AnimFileGetSlotFromFileNum(pObject->mUnknown2, pTransition->mUnknownC);
                        if (file != 0xFFFFFF &&
                            (index = AnimChanStartAnimPerState(pObject, pRecords, (unsigned short)file, pTransition->mUnknownE,
                                                               1.0f, 0xFFFF, pOwner, p->mUnknown4[i].mUnknown6)) != -1) {
                            unsigned int fade;
                            unsigned int hold;
                            float delay;

                            frames = AnimSeqGetLife(pRecords[index].mUnknown4C.mpUnknown0);
                            fade = frames * (1.0f - pTransition->mUnknown8) * 0.5f;
                            hold = (unsigned int)frames - fade * 2;
                            AnimWgtSetLinear(&p->mUnknown4[i].mUnknown4C, -1.0f, 0.0f, fade);
                            AnimWgtSetLinearInAndOut(&p->mUnknown4[i + 1].mUnknown4C, fade, hold, -1.0f, 1.0f);
                            AnimWgtSetLinear(&p->mUnknown4[i + 2].mUnknown4C, 0.0f, p->mUnknown4[i + 2].mUnknown4C.mUnknown4, fade);
                            delay = (float)hold;
                            delay += (float)fade;
                            AnimStSetStateDelay(p, key, delay);
                            AnimChanSetDelayByState(pObject, pRecords, key, delay);
                            result = 0;
                        } else {
                            result = 1;
                        }
                        fallback = result;
                        break;
                    }
                    }
                }
            }
        }
        if (fallback == 1) {
            AnimWgtSetLinear(&p->mUnknown4[i].mUnknown4C, -1.0f, 0.0f, 10);
        }
    }
}

AnimTranInfo_t *_AnimTranGetBestTransition(AnimStateTransList_t *pTable, AnimHeader_t *pObject, AnimChannel_t *pRecords,
                                 unsigned short fromAnim, unsigned short fromFileNum, unsigned short fromReadPos,
                                 unsigned short state, unsigned short toAnim, unsigned short toFileNum)
{
    AnimTranInfo_t *pResult = 0;
    unsigned short key;
    int i;

    if (toAnim != 0xFFFF) {
        key = toFileNum | 0x8000;
    } else {
        key = 0xFFFF;
        toAnim = state;
    }
    for (i = 0; i < pTable->mCount; i++) {
        AnimFileStateTrans_t *pGroup = pTable->mEntries[i].mpUnknown4;
        int j;

        for (j = 0; j < pGroup->mCount; j++) {
            if ((pGroup->mEntries[j].mUnknown0 == key || (key == 0xFFFF && !(pGroup->mEntries[j].mUnknown0 & 0x8000))) &&
                pGroup->mEntries[j].mUnknown2 == toAnim && pGroup->mEntries[j].mUnknown4 == fromAnim) {
                if (fromAnim != 0xFFFF) {
                    if (fromReadPos >= pGroup->mEntries[j].mUnknown6 && fromReadPos <= pGroup->mEntries[j].mUnknown8) {
                        pResult = pGroup->mEntries[j].mpUnknownC;
                    }
                } else {
                    pResult = pGroup->mEntries[j].mpUnknownC;
                }
            }
        }
    }
    return pResult;
}
