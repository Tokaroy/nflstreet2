// PlayMotion.cpp: pre-snap motion: picking and sending a player in motion before
// the snap.


extern "C" int _PlayMotionIsOffMotionSpot(int group, int index, int ref)
{
    int result = 0;
    Object_80039F5C *p = PlyrRefGetPlayer(&ref);

    if (p != 0) {
        PlayMotionEntry_t *pEntry = &_PlayMotion_pState->mEntries[group][index];
        FieldPoint_t *pPoint;

        if (PlayBookGetFormation(p->mIdBytes[2])->mUnknown8.mUnknownF == 1) {
            pPoint = &pEntry->mpUnknown0[0]->mUnknown18;
        } else {
            pPoint = &pEntry->mpUnknown0[0]->mUnknown10;
        }
        if (PlayMotionIsAtSpot(p, pPoint) == 0) {
            result = 1;
        }
    }
    return result;
}

extern "C" int _PlayMotionIsSlotPlayer(int group, int index, int ref)
{
    PlayMotionEntry_t *pEntry = &_PlayMotion_pState->mEntries[group][index];
    int none;

    PlyrRefSetPlayer(0, &none);
    if (ref != none && pEntry->mUnknown28[0] == ref) {
        return 1;
    }
    return 0;
}

extern "C" int _PlayMotionIsRouteFree(Object_80039F5C *p)
{
    unsigned int i = 0;
    PlayBookPlay_t *pRecord = PlayBookGetPlay(p->mIdBytes[2]);
    PlayBookFormation_t *pObject = PlayBookGetFormation(p->mIdBytes[2]);

    for (; i <= 3; i++) {
        if (PlayAlignRouteHasCommand(pRecord, pObject, p, _PlayMotion_auBlockingCmds[i]) == 1) {
            return 0;
        }
    }
    return 1;
}

extern "C" void PlayMotionPruneEntries(void)
{
    unsigned int i;
    unsigned int j;

    for (i = 0; i <= 1; i++) {
        for (j = 0; j <= 4; j++) {
            PlayMotionEntry_t *pEntry = &_PlayMotion_pState->mEntries[i][j];
            Object_80039F5C *p = PlyrRefGetPlayer(&pEntry->mUnknown28[0]);

            if (p != 0 && _PlayMotionIsRouteFree(p) == 0) {
                memset(pEntry, 0, sizeof(PlayMotionEntry_t));
            }
        }
    }
}

// FAKEMATCH: never-called inline helper; it stands in for the .data table that this unit does not compile
static inline const char *_StrippedNames_80296AA4(int index)
{
    switch (index) {
    case 0: return "M1ri";
    case 1: return "M2ri";
    case 2: return "M3ri";
    case 3: return "M4ri";
    case 4: return "M5ri";
    case 5: return "M1le";
    case 6: return "M2le";
    case 7: return "M3le";
    case 8: return "M4le";
    }
    return "M5le";
}

extern "C" void PlayMotionBuildEntries(void)
{
    int team = ScrmGetOffenseTeam();
    PlayBookFormation_t *pObject = PlayBookGetFormation(team);
    int count = ScrmGetTeamPlayerCount(team);
    const char *names[2];
    unsigned int group;

    names[1] = 0;
    memset(_PlayMotion_pState, 0, sizeof(_PlayMotion_pState->mEntries));
    for (group = 0; group <= 1; group++) {
        unsigned int slot;

        for (slot = 0; slot <= 4; slot++) {
            PlayMotionEntry_t *pEntry = &_PlayMotion_pState->mEntries[group][slot];
            short i;

            for (i = 0; i < count; i++) {
                int row;

                names[0] = _PlayMotion_aSlotNames[group][slot];
                row = PlaySetFindRow(pObject, (unsigned char)i, names);
                if (row != -1 && pEntry->mUnknown46 <= 4) {
                    Object_80039F5C *pPlayer = PlyrGet(team, i);
                    PlayBookPosition_t *pZone;

                    pEntry->mUnknown3C[pEntry->mUnknown46] = row;
                    pZone = &pObject->mUnknown8.mUnknown84[row][i];
                    pEntry->mpUnknown0[pEntry->mUnknown46] = pZone;
                    PlyrRefSetPlayer(pPlayer, &pEntry->mUnknown28[pEntry->mUnknown46]);
                    names[0] = "Norm";
                    row = PlaySetFindRow(pObject, (unsigned char)i, names);
                    pEntry->mUnknown41[pEntry->mUnknown46] = row;
                    pEntry->mpUnknown14[pEntry->mUnknown46] = &pObject->mUnknown8.mUnknown84[row][i];
                    if (pEntry->mpUnknown0[0] != 0 && (pZone->mUnknownE & 1) && pEntry->mUnknown46 != 0) {
                        PlayBookPosition_t *pSwap;
                        int ref;

                        pSwap = pEntry->mpUnknown0[0];
                        pEntry->mpUnknown0[0] = pEntry->mpUnknown0[pEntry->mUnknown46];
                        pEntry->mpUnknown0[pEntry->mUnknown46] = pSwap;
                        ref = pEntry->mUnknown28[0];
                        pEntry->mUnknown28[0] = pEntry->mUnknown28[pEntry->mUnknown46];
                        pEntry->mUnknown28[pEntry->mUnknown46] = ref;
                        pSwap = pEntry->mpUnknown14[0];
                        pEntry->mpUnknown14[0] = pEntry->mpUnknown14[pEntry->mUnknown46];
                        pEntry->mpUnknown14[pEntry->mUnknown46] = pSwap;
                        row = pEntry->mUnknown3C[0];
                        pEntry->mUnknown3C[0] = pEntry->mUnknown3C[pEntry->mUnknown46];
                        pEntry->mUnknown3C[pEntry->mUnknown46] = row;
                        row = pEntry->mUnknown41[0];
                        pEntry->mUnknown41[0] = pEntry->mUnknown41[pEntry->mUnknown46];
                        pEntry->mUnknown41[pEntry->mUnknown46] = row;
                    }
                    pEntry->mUnknown46++;
                }
            }
        }
    }
    PlayMotionPruneEntries();
}

extern "C" void PlayMotionSelectFirst(void)
{
    int team = ScrmGetOffenseTeam();
    int count = ScrmGetTeamPlayerCount(team);
    unsigned int index;

    for (index = 0; index <= 4; index++) {
        short i;

        for (i = 0; i < count; i++) {
            int ref;
            unsigned int group;

            PlyrRefSetPlayer(PlyrGet(team, i), &ref);
            for (group = 0; group <= 1; group++) {
                if (_PlayMotionIsSlotPlayer(group, index, ref) != 0 && _PlayMotionIsOffMotionSpot(group, index, ref) != 0) {
                    _PlayMotion_pState->mUnknown2D4 = index;
                    _PlayMotion_pState->mUnknown2D0 = ref;
                    _PlayMotion_pState->mUnknown2D8 = group;
                    return;
                }
            }
        }
    }
    _PlayMotion_pState->mUnknown2E4 = 0;
}

extern "C" void PlayMotionCycleSelection(int direction)
{
    int ref;
    int team;
    PlayBookFormation_t *pObject;
    unsigned int count;
    Object_80039F5C *p;
    PlayMotionEntry_t *pEntry;

    PlyrRefSetPlayer(0, &ref);
    if (_PlayMotion_pState->mUnknown2D0 == ref) {
        PlayMotionSelectFirst();
        return;
    }
    team = ScrmGetOffenseTeam();
    pObject = PlayBookGetFormation(team);
    count = ScrmGetTeamPlayerCount(team);
    p = PlyrRefGetPlayer(&_PlayMotion_pState->mUnknown2D0);
    pEntry = &_PlayMotion_pState->mEntries[_PlayMotion_pState->mUnknown2D8][_PlayMotion_pState->mUnknown2D4];
    if (p != 0 && PlayMotionIsAtSpot(p, pObject->mUnknown8.mUnknownF == 1 ? &pEntry->mpUnknown14[0]->mUnknown18
                                                                    : &pEntry->mpUnknown14[0]->mUnknown10)) {
        int step = 1;
        int slot;
        unsigned int tries;

        if (direction == 1) {
            step = -1;
        }
        slot = _PlayMotion_pState->mUnknown2D4;
        slot += step;
        if (slot > 4) {
            slot = 0;
        }
        if (slot < 0) {
            slot = 4;
        }
        for (tries = 0; tries <= 4; tries++) {
            unsigned short i;

            for (i = 0; i < count; i++) {
                unsigned int group;

                PlyrRefSetPlayer(PlyrGet(team, i), &ref);
                for (group = 0; group <= 1; group++) {
                    if (_PlayMotionIsSlotPlayer(group, slot, ref) != 0 && _PlayMotionIsOffMotionSpot(group, slot, ref) != 0) {
                        _PlayMotion_pState->mUnknown2D4 = slot;
                        _PlayMotion_pState->mUnknown2D0 = ref;
                        _PlayMotion_pState->mUnknown2D8 = group;
                        return;
                    }
                }
            }
            slot += step;
            if (slot > 4) {
                slot = 0;
            }
            if (slot < 0) {
                slot = 4;
            }
        }
    }
}

extern "C" int PlayMotionIsAtSpot(Object_80039F5C *p, FieldPoint_t *pPoint)
{
    FieldPoint_t spot;
    FieldPoint_t target;

    spot = ScrmGetBallSpot();
    target.mX = spot.mX + pPoint->mX;
    target.mY = spot.mY + pPoint->mY;
    Vec2Sub(&target, &p->mMotion.mPos, &target);
    return Vec2Magnitude(&target) < 0.5f;
}

extern "C" void PlayMotionStartRandom(int index, unsigned char chance)
{
    int team = ScrmGetOffenseTeam();
    unsigned char i;
    int ref;
    unsigned char roll;

    ScrmGetTeamPlayerCount(team);
    roll = SyncRandGetRange(0, 4);
    PlyrRefSetPlayer(PlyrGet(team, index), &ref);
    for (i = 0; i <= 4; i++) {
        if (roll < chance) {
            if (_PlayMotionIsSlotPlayer(1, i, ref) != 0) {
                _PlayMotion_pState->mUnknown2D4 = i;
                _PlayMotion_pState->mUnknown2D0 = ref;
                _PlayMotion_pState->mUnknown2D8 = 1;
                PlayMotionSendLeft();
                return;
            }
            if (_PlayMotionIsSlotPlayer(0, i, ref) != 0) {
                _PlayMotion_pState->mUnknown2D4 = i;
                _PlayMotion_pState->mUnknown2D0 = ref;
                _PlayMotion_pState->mUnknown2D8 = 0;
                PlayMotionSendRight();
                return;
            }
        } else {
            if (_PlayMotionIsSlotPlayer(0, i, ref) != 0) {
                _PlayMotion_pState->mUnknown2D4 = i;
                _PlayMotion_pState->mUnknown2D0 = ref;
                _PlayMotion_pState->mUnknown2D8 = 0;
                PlayMotionSendRight();
                return;
            }
            if (_PlayMotionIsSlotPlayer(1, i, ref) != 0) {
                _PlayMotion_pState->mUnknown2D4 = i;
                _PlayMotion_pState->mUnknown2D0 = ref;
                _PlayMotion_pState->mUnknown2D8 = 1;
                PlayMotionSendLeft();
                return;
            }
        }
    }
    _PlayMotion_pState->mUnknown2E4 = 0;
}

extern "C" void PlayMotionMovePlayers(Object_80039F5C *p, int group)
{
    int found = 0;
    int alternate = 0;
    PlayBookFormation_t *pObject;
    PlayMotionEntry_t *pEntry;
    unsigned int slot;
    int ref;

    if (p == 0) {
        return;
    }
    pObject = PlayBookGetFormation(p->mIdBytes[2]);
    PlyrRefSetPlayer(p, &ref);
    for (slot = 0; slot <= 4; slot++) {
        pEntry = &_PlayMotion_pState->mEntries[group][slot];
        if (pEntry->mUnknown28[0] == ref) {
            break;
        }
    }
    if (slot <= 4) {
        found = 1;
        p = PlyrRefGetPlayer(&pEntry->mUnknown28[0]);
        if (!PlayMotionIsAtSpot(p, pObject->mUnknown8.mUnknownF == 1 ? &pEntry->mpUnknown14[0]->mUnknown18
                                                               : &pEntry->mpUnknown14[0]->mUnknown10)) {
            if (!PlayMotionIsAtSpot(p, pObject->mUnknown8.mUnknownF == 1 ? &pEntry->mpUnknown0[0]->mUnknown18
                                                                   : &pEntry->mpUnknown0[0]->mUnknown10)) {
                if (group != _PlayMotion_pState->mUnknown2D8) {
                    alternate = 1;
                }
            } else {
                found = 0;
            }
        } else {
            _PlayMotion_pState->mUnknown2D8 = group;
        }
    } else {
        pEntry = &_PlayMotion_pState->mEntries[_PlayMotion_pState->mUnknown2D8][_PlayMotion_pState->mUnknown2D4];
        p = PlyrRefGetPlayer(&pEntry->mUnknown28[0]);
        if (!PlayMotionIsAtSpot(p, pObject->mUnknown8.mUnknownF == 1 ? &pEntry->mpUnknown14[0]->mUnknown18
                                                               : &pEntry->mpUnknown14[0]->mUnknown10)) {
            alternate = 1;
            found = 1;
        }
    }
    if (found) {
        unsigned short i;

        for (i = 0; i < pEntry->mUnknown46; i++) {
            p = PlyrRefGetPlayer(&pEntry->mUnknown28[i]);
            if (_PlayMotionIsRouteFree(p)) {
                PlayBookPosition_t *pZone;
                unsigned char row;
                FieldPoint_t *pPoint;

                if (alternate) {
                    pZone = pEntry->mpUnknown14[i];
                    row = pEntry->mUnknown41[i];
                } else {
                    pZone = pEntry->mpUnknown0[i];
                    row = pEntry->mUnknown3C[i];
                }
                pPoint = &pZone->mUnknown10;
                if (pObject->mUnknown8.mUnknownF == 1) {
                    pPoint = &pZone->mUnknown18;
                }
                if (!PlayMotionIsAtSpot(p, pPoint)) {
                    Message_800F01CC message;

                    PlaySetSwapRow(pObject, row, p->mIdBytes[1]);
                    PlaySetGetEntry(pObject, p->mIdBytes[1], 0);
                    PlyrStateQueueClear(0, p->mpState);
                    _PlayMotion_pState->mUnknown2E5 = 1;
                    if (p->mFlags & 0x40000) {
                        PlyrSnapperSetStore(PlyrGet(p->mIdBytes[2], 0), 1, 0);
                        memset(&message, 0, sizeof(message));
                        message.mId = 51;
                        message.mUnknown1[0] = 16;
                        PlyrStateQueueAppend(0, p->mpState, &message, p);
                    }
                    memset(&message, 0, sizeof(message));
                    message.mId = 61;
                    PlyrStateQueueAppend(0, p->mpState, &message, p);
                }
            }
        }
    }
}

extern "C" void PlayMotionUpdateNothing(void)
{
}

extern "C" int PlayMotionCanSend(Object_80039F5C *p, int value)
{
    if (p == 0 || _PlayMotion_pState->mUnknown2E4 == 0) {
        return 0;
    }

    int result = 1;
    int team = ScrmGetOffenseTeam();
    unsigned short i = 0;
    unsigned int count = ScrmGetTeamPlayerCount(team);

    for (; i < count; i++) {
        Object_80039F5C *pPlayer = PlyrGet(team, i);
        if (pPlayer->mpState->mId != 61 && pPlayer->mMotion.mUnknown28 > gPlyrMoveFwdSpeed * 0.14f) {
            result = 0;
            break;
        }
    }
    if (result) {
        if (p->mpState->mId == 61) {
            if (_PlayMotion_pState->mUnknown2E0 == value) {
                result = 0;
            } else {
                _PlayMotion_pState->mUnknown2E0 = 2;
            }
            if (MiniGameGetType() == 2) {
                result = 0;
            }
        } else if (_PlayMotion_pState->mUnknown2E0 != value && _PlayMotion_pState->mUnknown2E0 == 2) {
            if (p->mMotion.mPos.mX < ScrmGetBallSpot().mX + -4.0f) {
                _PlayMotion_pState->mUnknown2E0 = 1;
            } else if (p->mMotion.mPos.mX > ScrmGetBallSpot().mX + 4.0f) {
                _PlayMotion_pState->mUnknown2E0 = 0;
            }
        }
    }
    return result;
}

extern "C" void PlayMotionUpdateActive(void)
{
    int team = ScrmGetOffenseTeam();
    unsigned char count = 0;

    if (_PlayMotion_pState->mUnknown2E5 != 0) {
        unsigned char i = 0;
        unsigned int n = ScrmGetTeamPlayerCount(team);

        for (; i < n; i++) {
            if (PlyrStateQueueFind(0, PlyrGet(team, i)->mpState, 61, 0xFFFF) != 0xFFFF) {
                count++;
            }
        }
    }
    if (count == 0) {
        _PlayMotion_pState->mUnknown2E5 = count;
    }
}

extern "C" int _PlayMotionCompare(void *p, void *q)
{
    PlayMotionState_t *pBlock = (PlayMotionState_t *)p;
    int result;
    int i;
    int j;

    if (q != 0) {
        result = SyncStateCompareBytes(p, q, sizeof(PlayMotionState_t));
    } else {
        result = Crc32Update(&pBlock->mUnknown2D0, 22, 0);
        for (i = 0; i <= 1; i++) {
            for (j = 0; j < 5; j++) {
                result = Crc32Update(pBlock->mEntries[i][j].mUnknown28, 31, result);
            }
        }
    }
    return result;
}

extern "C" void PlayMotionInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_PlayMotion_pState, sizeof(PlayMotionState_t), 0, 0x6D6D6F74);
    PlayMotionState_t *pBlock;

    SyncStateSetCallbacks(pHandle, 0, 0, 0, _PlayMotionCompare);
    pBlock = (PlayMotionState_t *)SyncStateGetData(pHandle);
    memset(pBlock, 0, sizeof(PlayMotionState_t));
    PlyrRefSetPlayer(0, &pBlock->mUnknown2D0);
    pBlock->mUnknown2E4 = 1;
    pBlock->mUnknown2D4 = 0;
    pBlock->mUnknown2E5 = 0;
    pBlock->mUnknown2E0 = 2;
    SyncStateCommit(pHandle);
}

extern "C" void PlayMotionShutdown(void)
{
}

extern "C" void PlayMotionReset(void)
{
    PlayBookFormation_t *pObject;

    memset(_PlayMotion_pState, 0, sizeof(PlayMotionState_t));
    PlyrRefSetPlayer(0, &_PlayMotion_pState->mUnknown2D0);
    _PlayMotion_pState->mUnknown2D4 = 0;
    _PlayMotion_pState->mUnknown2E4 = 1;
    _PlayMotion_pState->mUnknown2E5 = 0;
    pObject = PlayBookGetFormation(ScrmGetOffenseTeam());
    if (pObject != 0) {
        _PlayMotion_pState->mUnknown2DC = pObject->mUnknown8.mUnknown8;
    }
}

extern "C" void PlayMotionUpdate(void)
{
    PlayBookFormation_t *pObject = PlayBookGetFormation(ScrmGetOffenseTeam());

    PlayMotionUpdateActive();
    PlayMotionUpdateNothing();
    if (pObject->mUnknown8.mUnknown8 != _PlayMotion_pState->mUnknown2DC) {
        PlayMotionReset();
    }
}

extern "C" void PlayMotionBegin(void)
{
    PlayMotionBuildEntries();
    if (_PlayMotion_pState->mUnknown2E4 != 0 && _PlayMotion_pState->mUnknown2E5 == 0) {
        PlayMotionCycleSelection(0);
        _PlayMotion_pState->mUnknown2E0 = 2;
    }
}

extern "C" void PlayMotionSendRight(void)
{
    Object_80039F5C *p = PlyrRefGetPlayer(&_PlayMotion_pState->mUnknown2D0);

    if (PlayMotionCanSend(p, 0) != 0 && _PlayMotion_pState->mUnknown2E0 != 0) {
        PlayMotionBuildEntries();
        PlayMotionMovePlayers(p, 0);
        _PlayMotion_pState->mUnknown2E0 = 0;
    }
}

extern "C" void PlayMotionSendLeft(void)
{
    Object_80039F5C *p = PlyrRefGetPlayer(&_PlayMotion_pState->mUnknown2D0);

    if (PlayMotionCanSend(p, 1) != 0 && _PlayMotion_pState->mUnknown2E0 != 1) {
        PlayMotionBuildEntries();
        PlayMotionMovePlayers(p, 1);
        _PlayMotion_pState->mUnknown2E0 = 1;
    }
}

extern "C" int PlayMotionGetSelectedRef(void)
{
    return _PlayMotion_pState->mUnknown2D0;
}

static inline void _PointCopy(FieldPoint_t *pDst, const FieldPoint_t *pSrc)
{
    pDst->mX = pSrc->mX;
    pDst->mY = pSrc->mY;
}

extern "C" void PlayPickWeightedPlayer(void)
{
    PlayMotionBuildEntries();
    unsigned char total = 0;
    PlayBookFormation_t *pTeam = PlayBookGetFormation(ScrmGetOffenseTeam());
    PlayBookPlay_t *pRecord = PlayBookGetPlay(ScrmGetOffenseTeam());
    unsigned int count = ScrmGetTeamPlayerCount(ScrmGetOffenseTeam());
    unsigned int roll = SyncRandGetRange(0, 100);

    for (unsigned char i = 0; i <= 4; i++) {
        total += pRecord->mUnknown28[i][1];
        int kind = pRecord->mUnknown28[i][2];
        if (roll < total) {
            int index = pRecord->mUnknown28[i][0];
            if (pTeam->mUnknown8.mUnknownF != 0) {
                switch (kind) {
                case 0:
                    kind = 4;
                    break;
                case 1:
                    kind = 3;
                    break;
                case 2:
                    break;
                case 3:
                    kind = 1;
                    break;
                case 4:
                    kind = 0;
                    break;
                }
                PlayBookPosition_t *pEntry = &pTeam->mUnknown8.mUnknown84[0][index];
                FieldPoint_t pos;
                FieldPoint_t mirror;

                _PointCopy(&pos, &pEntry->mUnknown10);
                _PointCopy(&mirror, &pEntry->mUnknown18);
                if (pos.mX == mirror.mX && pos.mY == mirror.mY) {
                    mirror.mX = -mirror.mX;
                    for (unsigned char j = 0; j < count; j++) {
                        if (j == index) {
                            continue;
                        }
                        pEntry = &pTeam->mUnknown8.mUnknown84[0][j];
                        pos.mX = (pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mX;
                        pos.mY = (pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mY;
                        if (pos.mX == mirror.mX && pos.mY == mirror.mY) {
                            index = j;
                            break;
                        }
                    }
                }
            }
            PlayMotionStartRandom(index, kind);
            return;
        }
    }
}

extern "C" int PlayMotionPlayHasCounts(void)
{
    PlayBookPlay_t *pRecord = PlayBookGetPlay(ScrmGetOffenseTeam());
    unsigned char total = 0;
    unsigned char i;

    for (i = 0; i <= 4; i++) {
        total += pRecord->mUnknown28[i][1];
    }
    return total != 0;
}

static inline void PickPlay(void)
{
    short play = GameClockGetTimerValue(0) - 2;

    play -= SyncRandGetRange(0, 3);
    if (play <= 2) {
        play = SyncRandGetRange(0, 2) + 3;
    }
    gPreSnapPhase->SetSnapTime(play);
}

extern "C" int PlayMotionCheckSnap(void)
{
    float right = 0.0f;
    int team = ScrmGetOffenseTeam();
    float left = 0.0f;

    if (PlyrCtrlGetTeamPad(team) != 0xFF || AssignIsPlayType21() != 0 || AssignIsPlayType16() != 0) {
        return 1;
    }
    if (_PlayMotion_pState->mUnknown2E5 == 0) {
        return 1;
    }
    if (GameClockGetTimerValue(0) <= 2) {
        return 1;
    }

    unsigned int count = ScrmGetTeamPlayerCount(team);
    for (unsigned short i = 0; i < count; i++) {
        Object_80039F5C *p = PlyrGet(team, i);
        switch (p->mUnknown2914) {
        case 0:
            break;
        case 5:
            left = p->mMotion.mPos.mX;
            break;
        case 9:
            right = p->mMotion.mPos.mX;
            break;
        }
    }

    float x = PlyrRefGetPlayer(&_PlayMotion_pState->mUnknown2D0)->mMotion.mPos.mX;
    FieldPoint_t los;
    los = ScrmGetBallSpot();

    if ((AssignPlayHasSlots() != 0 || AssignIsPlayType14() != 0) && !(x < left - 0.5f) && x <= right + 0.5f) {
        PickPlay();
        return 0;
    }
    if (AssignIsPlayType11To18() == 0) {
        return 1;
    }
    if (!(x < AssignPlayInfoGetSpotX() - 0.5f) && x <= AssignPlayInfoGetSpotX() + 0.5f) {
        return 1;
    }
    if (!(x < left - 0.5f) && !(x > right + 0.5f)) {
        PickPlay();
        return 0;
    }
    if ((AssignIsPlayType11To18() != 0 && (AssignPlayInfoGetSpotIndex() & 1) == 0 && x < los.mX)
        || (AssignIsPlayType11To18() != 0 && (AssignPlayInfoGetSpotIndex() & 1) != 0 && x > los.mX)) {
        return 0;
    }
    return 1;
}

extern "C" int PlayMotionIsActive(void)
{
    return _PlayMotion_pState->mUnknown2E5;
}
