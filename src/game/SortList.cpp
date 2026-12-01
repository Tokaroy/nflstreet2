// SortList.cpp: sorted player lists for closest-body searches.


extern "C" int _SortListCompare(SortListEntry_t *pA, SortListEntry_t *pB)
{
    if (pA->mpUnknown0->mUnknown8 > pB->mpUnknown0->mUnknown8) {
        return -1;
    }
    return 0;
}

extern "C" void _SortListSwap(SortListEntry_t *pA, SortListEntry_t *pB)
{
    SortListEntry_t entry = *pA;

    *pA = *pB;
    *pB = entry;
}

extern "C" int _SortListTestBody(Block_80170E64 *p, Block_80170E64 *pOther, float *pBest, int maxAngle,
                           float range, float radiusSq)
{
    Vector_80039F5C end;
    Vector_80039F5C closest;
    FieldPoint_t delta;
    float distance;
    float factor;
    float distanceSq;
    float rangeSq;

    Vec2Sub(&delta, &pOther->mUnknown4, &p->mUnknown4);
    rangeSq = range * range;
    distanceSq = delta.mX * delta.mX + delta.mY * delta.mY;
    if (distanceSq < radiusSq) {
        if (distanceSq < *pBest) {
            *pBest = distanceSq;
            return 1;
        }
    } else if (distanceSq < rangeSq &&
               MathAngleDiff(MathArcTan2(delta.mY, delta.mX), p->mUnknown36) < maxAngle) {
        Vec2FromAngle((Vec2_t *)&end, p->mUnknown36, range);
        end.mX += p->mUnknown4.mX;
        end.mY += p->mUnknown4.mY;
        end.mZ = p->mUnknown4.mZ;
        Vec3ClosestPointOnSegment(&p->mUnknown4, &end, &pOther->mUnknown4, &closest, &distance, &factor);
        if (radiusSq > distance * distance && distanceSq < *pBest) {
            *pBest = distanceSq;
            return 1;
        }
    }
    return 0;
}

extern "C" void SortListReset(void)
{
    unsigned int i;

    for (i = 0; i < 3; i++) {
        _SortList_aiCounts[i] = 0;
    }
}

extern "C" void SortListAdd(SortListItem_t *pItem, short a, unsigned short b, int index)
{
    _SortList_aEntries[index][_SortList_aiCounts[index]].mpUnknown0 = pItem;
    _SortList_aEntries[index][_SortList_aiCounts[index]].mUnknown4 = a;
    _SortList_aEntries[index][_SortList_aiCounts[index]++].mUnknown6 = b;
}

extern "C" void SortListSortAll(void)
{
    unsigned int i;

    for (i = 0; i < 3; i++) {
        SortArray(1, _SortList_aEntries[i], _SortList_aiCounts[i], sizeof(SortListEntry_t), _SortListCompare, _SortListSwap, 0, 0);
    }
}

extern "C" SortListEntry_t *SortListFindClosest(Object_80039F5C *p, float *pDistance, int maxAngle, float range,
                                       float radius)
{
    Block_80170E64 *pBlock = p->mpUnknown4;
    float radiusSq = (radius * 2.0f) * (radius * 2.0f);
    int side = pBlock->mUnknown4.mX >= 0.0f;
    float best = 3.4028235e38f;
    SortListEntry_t *pResult = 0;
    SortListEntry_t *pEntry;
    Block_80170E64 *pOther;
    float dy;
    unsigned int i;

    for (i = 0; i < _SortList_aiCounts[side]; i++) {
        pEntry = &_SortList_aEntries[side][i];
        pOther = (Block_80170E64 *)pEntry->mpUnknown0;
        if (pOther == pBlock) {
            continue;
        }
        dy = pOther->mUnknown4.mY - pBlock->mUnknown4.mY;
        if (dy > range) {
            break;
        }
        if (dy > -range && fabsf(pOther->mUnknown4.mX - pBlock->mUnknown4.mX) < range &&
            _SortListTestBody(pBlock, pOther, &best, maxAngle, range, radiusSq)) {
            pResult = pEntry;
        }
    }
    if (p->mIdBytes[3] != 1) {
        for (i = 0; i < _SortList_aiCounts[2]; i++) {
            pEntry = &_SortList_aEntries[2][i];
            pOther = (Block_80170E64 *)pEntry->mpUnknown0;
            if (pOther == pBlock) {
                continue;
            }
            dy = pOther->mUnknown4.mY - pBlock->mUnknown4.mY;
            if (dy > range) {
                break;
            }
            if (dy > -range && fabsf(pOther->mUnknown4.mX - pBlock->mUnknown4.mX) > ScrmGetSidelineX() - range &&
                _SortListTestBody(pBlock, pOther, &best, maxAngle, range, radiusSq)) {
                pResult = pEntry;
            }
        }
    }
    if (pResult != 0) {
        *pDistance = sqrtf(best);
    }
    return pResult;
}
