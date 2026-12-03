#ifndef GAME_PLYRCOLLIDE_H
#define GAME_PLYRCOLLIDE_H

#include "game/CollideBounce.h"
#include "game/CollideContacts.h"

extern "C" {
void PlyrCollideResolve2D(PlyrInfo_t *pA, PlyrInfo_t *pB);
void PlyrCollideRecordImpulse(PlyrInfo_t *p, PlyrInfo_t *pOther, float *pImpulse);
float PlyrCollideAddImpulse(PlyrCollideBlock_t *pBlock, Vec3_t *pImpulse, Vec3_t *pPoint, Vec3_t *pCentre);
unsigned int PlyrCollidePartWeight(int part);
void PlyrCollideSetPartFlags(PlyrCollideBlock_t *pBlock, int part, int otherPart);
void PlyrCollideRecordContact(CollideContact_t *pContact, PlyrCollideState_t *pState, int second);
int PlyrCollideIsExempt(PlyrInfo_t *p, PlyrInfo_t *pOther);
int PlyrCollideIsLightContact(CollideContactList_t *pContacts, unsigned int partA, unsigned int partB);
void PlyrCollideMotion(PlyrInfo_t *pA, PlyrInfo_t *pB);
void PlyrCollideContacts(PlyrInfo_t *pA, CollideObject_t *pRecordA, PlyrInfo_t *pB, CollideObject_t *pRecordB, CollideContactList_t *pContacts);
void PlyrCollideResetBlock(PlyrCollideBlock_t *pBlock);
void PlyrCollideClearExempt(PlyrInfo_t *p);
void PlyrCollideAddExempt(PlyrInfo_t *p, PlyrInfo_t *pOther);
void PlyrCollideRemoveExempt(PlyrInfo_t *p, PlyrInfo_t *pOther);
}

#endif
