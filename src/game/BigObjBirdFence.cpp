/* Object handlers that start the object's animation on placement, restore its
   saved state and pass a hit on to the entries of its node list whose names
   match, and a chain of "RIGHT"/"LEFT" linked objects that start their
   animations in turn. */
#include "game/BigObjNode.h"
#include "game/BigObj.h"

/* The two linked objects at BigObjInst +420 of a chained object. */
struct BigObjFenceLinks_t {
    BigObj_t *mpLeft;
    BigObj_t *mpRight;
};

extern "C" {
void BigObjAnimClearFlags(BigObjPhysics_t *pExtra);
void BigObjEmitParticles(void *p, float value, BigObjInst *pObject, BigObj_t *pItem);
void DynObjSetPartState(BigObj_t *pItem, int a, int b);
BigObj_t *BigObjFindLinkedByGroup(int key);
void BigObjClearFlag(BigObj_t *pItem);
void BigObjSetFlag(BigObj_t *pItem);
void AudmonEventPostId(int type, Vector_80039F5C *pPos, int id, int a, int b, int c);
int ScrmIsFieldFlipped(void);
int AnimStStartState(void *pA, void *pB, void *pC, unsigned short key, float value, void *p);
unsigned short AnimStGetCurrentState(void *p);
void AnimStCutToCurrentState(void *pA, void *pB, void *pC, void *p);
char *strncpy(char *pDest, const char *pSource, int count);
int strcmp(const char *pText0, const char *pText1);
char *strstr(char *pText, const char *pPattern);
unsigned int strlen(const char *pText);
char *strupr(char *pText);
}

static inline void StartAnim(BigObjInst *pObject, unsigned short key, float value)
{
    BigObjAnimClearFlags(pObject->mUnknown428);
    BigObjPhysics_t *pExtra = pObject->mUnknown428;
    AnimStStartState(pExtra->mUnknown1300, pExtra->mUnknown48, pExtra->mUnknown60, key, value, pObject);
}

extern "C" {
int BigObjBirdUpdate(BigObjInst *pObject, BigObj_t *pItem, int mode)
{
    BigObjPhysics_t *pExtra = pObject->mUnknown428;

    if (mode == 0) {
        if (pObject->mUnknown196 != -1) {
            StartAnim(pObject, pObject->mUnknown196, 1.0f);
        }
    } else if (mode == 2) {
        pObject->mState.mUnknown0 = pObject->mState.mUnknown104;
        pObject->mState.mUnknown4 = pObject->mState.mUnknown108;
        pObject->mState.mUnknown8 = pObject->mState.mUnknown112;
        pObject->mState.mUnknown88 = pObject->mState.mUnknown116;
        pObject->mState.mUnknown92 = pObject->mState.mUnknown120;
        pObject->mState.mUnknown96 = pObject->mState.mUnknown124;
        pObject->mState.mUnknown100 = pObject->mState.mUnknown128;
        pObject->mState.mUnknown24 = pObject->mState.mUnknown132;
        pExtra->mUnknown56 = pObject->mState.mUnknown132;
        if (pObject->mUnknown196 != -1 &&
            AnimStGetCurrentState(pObject->mUnknown428->mUnknown1300) != pObject->mUnknown196) {
            StartAnim(pObject, pObject->mUnknown196, 1.0f);
        }
        DynObjSetPartState(pItem, 0, 0);
        pItem->mUnknown232_31 = 1;
        if (pObject->mState.mGroup != -1) {
            BigObjSetFlag(BigObjFindLinkedByGroup(pObject->mState.mGroup));
        } else {
            BigObjSetFlag(pItem);
        }
        pObject->mUnknown380 = 0;
    } else {
        if (pExtra->mUnknown1708 & 1) {
            pItem->mUnknown232_31 = 0;
            pExtra->mUnknown1708 &= ~1;
        }
        if (pObject->mUnknown380 &&
            AnimStGetCurrentState(pObject->mUnknown428->mUnknown1300) == pObject->mUnknown196) {
            if (pObject->mState.mGroup != -1) {
                BigObjClearFlag(BigObjFindLinkedByGroup(pObject->mState.mGroup));
            } else {
                BigObjClearFlag(pItem);
            }
            Vector_80039F5C pos;
            pos.mX = pObject->mUnknown360.mX;
            pos.mY = pObject->mUnknown360.mY;
            pos.mZ = pObject->mUnknown360.mZ;
            if (ScrmIsFieldFlipped()) {
                pos.mX = -pos.mX;
                pos.mY = -pos.mY;
            }
            BigObjNode_t *pNode = pObject->mUnknown312;
            pObject->mUnknown380 = 0;
            float value = pObject->mUnknown372;
            for (; pNode; pNode = pNode->mpNext) {
                if (strcmp(pNode->mName, pObject->mUnknown316) == 0) {
                    if (pNode->mId != -1) {
                        StartAnim(pObject, pNode->mId, 1.0f);
                    }
                    if (pNode->mUnknown104 != -1 && pNode->mUnknown108 != -1) {
                        DynObjSetPartState(pItem, pNode->mUnknown104, pNode->mUnknown108);
                    }
                    if (pNode->mUnknown92) {
                        AudmonEventPostId(pNode->mUnknown92, &pos, pObject->mUnknown376, (unsigned int)value,
                                    pObject->mUnknown381, 0);
                    }
                    BigObjEmitParticles(pNode->mUnknown128, value, pObject, pItem);
                    break;
                }
            }
        }
    }
    return 1;
}

void BigObjFenceSwing(BigObj_t *pItem, BigObjNode_t *pNode)
{
    BigObjPhysics_t *pExtra = pItem->mUnknown472->mUnknown428;
    BigObjFenceLinks_t *pPair = (BigObjFenceLinks_t *)pItem->mUnknown472->mUnknown420;
    char name[64];

    strncpy(name, pNode->mName, 64);
    strupr(name);
    if (strstr(name, "RIGHT")) {
        if (pPair->mpRight) {
            pExtra->mUnknown1704 = pItem->mUnknown472->mUnknown424;
            StartAnim(pItem->mUnknown472, pNode->mId, 1.0f);
            if (pPair->mpRight) {
                for (BigObjNode_t *pOther = pPair->mpRight->mUnknown472->mUnknown312; pOther;
                     pOther = pOther->mpNext) {
                    strncpy(name, pOther->mName, 64);
                    strupr(name);
                    if (strstr(name, "LEFT")) {
                        if (pOther->mId != -1 &&
                            AnimStGetCurrentState(pPair->mpRight->mUnknown472->mUnknown428->mUnknown1300) !=
                                pOther->mId) {
                            BigObjInst *pObject = pPair->mpRight->mUnknown472;
                            pObject->mUnknown428->mUnknown1704 = pObject->mUnknown424;
                            StartAnim(pPair->mpRight->mUnknown472, pOther->mId, 1.0f);
                            BigObjFenceSwing(pPair->mpRight, pOther);
                        }
                        break;
                    }
                }
            }
            if (pPair->mpLeft) {
                pPair->mpLeft->mUnknown472->mUnknown428->mUnknown1708 |= 1;
            }
        }
    } else if (pPair->mpLeft) {
        pExtra->mUnknown1704 = pItem->mUnknown472->mUnknown424;
        StartAnim(pItem->mUnknown472, pNode->mId, 1.0f);
        if (pPair->mpRight) {
            pPair->mpRight->mUnknown472->mUnknown428->mUnknown1708 |= 1;
        }
        if (pPair->mpLeft) {
            for (BigObjNode_t *pOther = pPair->mpLeft->mUnknown472->mUnknown312; pOther;
                 pOther = pOther->mpNext) {
                strncpy(name, pOther->mName, 64);
                strupr(name);
                if (strstr(name, "RIGHT")) {
                    if (pOther->mId != -1 &&
                        AnimStGetCurrentState(pPair->mpLeft->mUnknown472->mUnknown428->mUnknown1300) !=
                            pOther->mId) {
                        BigObjInst *pObject = pPair->mpLeft->mUnknown472;
                        pObject->mUnknown428->mUnknown1704 = pObject->mUnknown424;
                        StartAnim(pPair->mpLeft->mUnknown472, pOther->mId, 1.0f);
                        BigObjFenceSwing(pPair->mpLeft, pOther);
                    }
                    break;
                }
            }
        }
    }
}

int BigObjFenceUpdate(BigObjInst *pObject, BigObj_t *pItem, int mode)
{
    BigObjPhysics_t *pExtra = pObject->mUnknown428;

    if (mode == 0) {
        if (pObject->mUnknown196 != -1) {
            pExtra->mUnknown1704 = 1;
            StartAnim(pObject, pObject->mUnknown196, 1.0f);
        }
    } else {
        if (pExtra->mUnknown1708 & 1) {
            if (pObject->mUnknown196 != -1) {
                pExtra->mUnknown1704 = 1;
                StartAnim(pObject, pObject->mUnknown196, 1.0f);
                BigObjPhysics_t *pAnim = pObject->mUnknown428;
                AnimStCutToCurrentState(pAnim->mUnknown1300, pAnim->mUnknown48, pAnim->mUnknown60, pObject);
            }
            pExtra->mUnknown1708 &= ~1;
        }
        if (pObject->mUnknown380) {
            float x = pObject->mUnknown360.mX;
            float y = pObject->mUnknown360.mY;
            float z = pObject->mUnknown360.mZ;
            pObject->mUnknown380 = 0;
            Vector_80039F5C pos;
            pos.mX = x;
            pos.mY = y;
            pos.mZ = z;
            float value = pObject->mUnknown372;
            if (ScrmIsFieldFlipped()) {
                pos.mX = -pos.mX;
                pos.mY = -pos.mY;
            }
            for (BigObjNode_t *pNode = pObject->mUnknown312; pNode; pNode = pNode->mpNext) {
                if (strcmp(pNode->mName, pObject->mUnknown316) == 0) {
                    if (pObject->mUnknown381 == 0) {
                        if (pNode->mId != -1 &&
                            AnimStGetCurrentState(pObject->mUnknown428->mUnknown1300) == pObject->mUnknown196) {
                            BigObjFenceSwing(pItem, pNode);
                        }
                        BigObjEmitParticles(pNode->mUnknown128, pObject->mUnknown372, pObject, pItem);
                    }
                    if (pNode->mUnknown92) {
                        AudmonEventPostId(pNode->mUnknown92, &pos, pObject->mUnknown376, (unsigned int)value,
                                    pObject->mUnknown381, 0);
                    }
                    break;
                }
            }
        }
    }
    return 1;
}

int BigObjGetNameNumber(BigObj_t *pItem)
{
    int value = 0;
    unsigned int i = 0;

    if (pItem) {
        unsigned int length = strlen(pItem->mName);

        while (i < length && (unsigned char)pItem->mName[i] - '0' > 9u) {
            i++;
        }
        while (i < length && (unsigned char)pItem->mName[i] - '0' <= 9u) {
            int digit = pItem->mName[i] - '0';
            value = value * 10 + digit;
            i++;
        }
    }
    return value;
}
}
