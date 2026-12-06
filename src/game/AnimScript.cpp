// AnimScript.cpp: the animation script ('anms') scene player behind celebrations
// and cut-scenes: scene banks, casting players into roles, tags, events and the scene queue.


extern "C" PlyrInfo_t *AnmsGetLeadPlayer(AnmsSceneParams_t *pParams, AnmsSeqBank_t *pActor)
{
    return pActor->mUnknown4 ? pParams->mUnknown14[0] : 0;
}

extern "C" int PlayResultSeqStart(int value, int *pData)
{
    PlayResultSeqRequest_t *pRequest = (PlayResultSeqRequest_t *)pData;
    unsigned short *rows[50];
    int started = 0;
    unsigned int pick = 0;
    int kind;
    unsigned int count;
    int id;

    _Anms_bCastScaled = 0;
    memset(rows, 0, sizeof(rows));
    _Anms_pState->mUnknown80.mUnknownE4E = 0;
    if (!PracticeIsActive()) {
        memset(pRequest, 0, 0xFF);
        pRequest->mRequest.mUnknown4 = 3;
        kind = AnmsGetPlayOutcome((ScrmPlayResult_t *)value);
        count = AnmsFindCelebRows(_Anms_pState->mUnknown80.mUnknownE40, (ScrmPlayResult_t *)value,
                            _Anms_pState->mpUnknown0, rows, 50);
        if (count != 0) {
            if (count > 1) {
                unsigned int i;

                pick = SyncRandGetRange(0, count);
                for (i = 0; i < count; i++) {
                    if (pick != i && _Anms_aPostPlayScripts[(short)rows[pick][0]].mUnknown8 > _Anms_aPostPlayScripts[(short)rows[i][0]].mUnknown8) {
                        pick = i;
                    }
                    if ((short)rows[i][2] == 1) {
                        pick = i;
                        break;
                    }
                }
            } else {
                pick = 0;
            }
            id = (short)rows[pick][0];
        } else {
            id = -1;
        }
        if (id != -1) {
            if (!AnmsCelebRollChance(kind)) {
                id = -1;
            }
            if (id != -1) {
                pRequest->mRequest.mUnknown0 = _Anms_aPostPlayScripts[id].mUnknown0;
                pRequest->mRequest.mUnknown8 = 1;
                pRequest->mRequest.mUnknownC = _Anms_aPostPlayScripts[id].mUnknown4;
                pRequest->mRequest.mUnknown4 = 3;
                if (rows[pick] != 0) {
                    pRequest->mRequest.mUnknown10 = (short)rows[pick][1];
                } else {
                    pRequest->mRequest.mUnknown10 = -1;
                }
                pRequest->mHandle = AnmsRequestScene(&pRequest->mRequest);
                if (pRequest->mHandle != -1) {
                    AnmsSeqBank_t *pActor = AnmsGetScript(pRequest->mRequest.mUnknown0, pRequest->mRequest.mUnknown4);

                    if (pActor != 0) {
                        PlyrInfo_t *p = AnmsGetLeadPlayer(&pRequest->mRequest, pActor);

                        pRequest->mRequest.mUnknownE0.mUnknown4.mWord = -1;
                        pRequest->mRequest.mUnknownE0.mUnknown8.mWord = -1;
                        pRequest->mRequest.mUnknownE0.mUnknown0 = 0;
                        _Anms_aPostPlayScripts[id].mUnknown8++;
                        if (AnimSeqCamGetFileFlag(pActor) == 0) {
                            pRequest->mRequest.mUnknownE0.mUnknown4.mWord = 1;
                            pRequest->mRequest.mUnknownE0.mUnknown8.mWord = 0;
                            pRequest->mRequest.mUnknownE0.mUnknown0 = 1;
                        }
                        _Anms_pState->mUnknown80.mCharacters[pRequest->mHandle].mUnknownE0 = pRequest->mRequest.mUnknownE0;
                        if (p != 0) {
                            int id = p->mId;
                            unsigned char type = id;

                            if (type == 1) {
                                PostPlaySetSkipAllowed(gPostPlayPhase, 0, (unsigned char)(id >> 8));
                                _Anms_pState->mUnknown80.mUnknownE4F[0] = type;
                                AudmonEventPostId(128, &p->mMotion.mPos, p->mId, pRequest->mRequest.mUnknownC, 0, 0);
                            }
                        }
                    }
                    started = 1;
                    PlyrObjsSetDrawFlag(0);
                    _Anms_bSavedTrails = ParticleTrailSetEnabled(0);
                }
            }
        }
        AnmsResetContext((AnmsContext_t *)_Anms_pState->mUnknown80.mUnknownE40);
    }
    return started;
}

extern "C" int AnmsCelebUpdate(int *p)
{
    int result = 0;

    if (AnmsUpdateScene(*p) != 0) {
        result = 1;
    }
    return result;
}

extern "C" void AnmsCelebStop(int *pData)
{
    PlayResultSeqRequest_t *pRequest = (PlayResultSeqRequest_t *)pData;
    AnmsSeqBank_t *pActor;
    unsigned short i = 0;

    AnmsEndScene(pRequest->mHandle);
    pActor = AnmsGetScript(pRequest->mRequest.mUnknown0, pRequest->mRequest.mUnknown4);
    for (; i < pActor->mUnknown4; i++) {
        PlyrInfo_t *p = pRequest->mRequest.mUnknown14[i];

        if (p->mIdBytes[3] == 1 && p->mUnknown9[2] != 0) {
            PlyrStateMsg_t message;

            memset(&message, 0, sizeof(message));
            if (p->mIdBytes[2] == ScrmGetOffenseTeam()) {
                message.mId = 13;
            } else {
                message.mId = 14;
            }
            PlyrStateQueuePush(0, p->mpState, &message, p);
        }
    }
    PlyrObjsSetDrawFlag(1);
    ParticleTrailSetEnabled(_Anms_bSavedTrails);
    _Anms_iOutlineCount = 0;
}

extern "C" void AnmsCelebGetTime(int *p)
{
    AnmsGetSceneRemaining(*p);
}

extern "C" int AnimSeqDynSlotAcquire(AnmsSceneParams_t *pRequest, int *pSlot)
{
    AnmsSeqBank_t *pActor = AnmsGetScript(pRequest->mUnknown0, pRequest->mUnknown4);
    int load = 1;
    unsigned int i = 0;
    int id = AnmsGetBankFileBase(pRequest->mUnknown4) + pActor->mUnknown2;

    for (i = 0; i < 2; i++) {
        if (_AnimSeq_aDynSlots[i].mUnknown0 == id) {
            if (_AnimSeq_aDynSlots[i].mUnknown8 == pRequest->mUnknown0) {
                load = 0;
                _AnimSeq_aDynSlots[i].mUnknown4++;
                pRequest->mUnknownD8.mWord = i;
            } else {
                load = 0;
                AnimFileCopyBigFileInfo(pActor, AnmsGetScript(_AnimSeq_aDynSlots[i].mUnknown8, _AnimSeq_aDynSlots[i].mUnknownC));
                _AnimSeq_aDynSlots[i].mUnknown4++;
                pRequest->mUnknownD8.mWord = i;
            }
            break;
        }
    }
    if (load) {
        for (i = 0; i < 2; i++) {
            if (_AnimSeq_aDynSlots[i].mUnknown4 == 0) {
                AnimFileLoadSeqDynamicAsync(i, id, pActor);
                _AnimSeq_aDynSlots[i].mUnknown0 = id;
                _AnimSeq_aDynSlots[i].mUnknown8 = pRequest->mUnknown0;
                _AnimSeq_aDynSlots[i].mUnknownC = pRequest->mUnknown4;
                _AnimSeq_aDynSlots[i].mUnknown4++;
                pRequest->mUnknownD8.mWord = i;
                break;
            }
        }
    }
    if (*pSlot != i) {
        *pSlot = i;
    }
    return i < 2;
}

extern "C" int AnimSeqVirtualLoad(AnmsSceneParams_t *pRequest, void *pData, int size)
{
    AnmsSeqBank_t *pActor = AnmsGetScript(pRequest->mUnknown0, pRequest->mUnknown4);
    int handle = AnimFileLoadSeqVirtualAsync(AnmsGetBankFileBase(pRequest->mUnknown4) + pActor->mUnknown2, pData, size, pActor, 0);

    pRequest->mUnknownD8.mWord = handle | 0x80000000;
    return handle != 0xFFFF;
}

/* Builds the play-area outline for character's actor: the spots of p, the
   actor's start sample, its marker items (turned by p's facing and placed
   at p) and its end sample go into _Anms_avOutline (at most ten, closed back
   to the first spot) while _AnimSeq_vAreaMin/_AnimSeq_vAreaMax track their minimum
   and maximum, widened by 2. Every other player of either team inside that
   box, and not one of character's own players, is pushed out past the far
   side by a random 2 to 7 units; for character kinds up to 2 the player is
   first stopped. */
extern "C" void AnimSeqPushPlayersFromArea(AnmsCharacter_t *pCharacter, AnmsSeqBank_t *pActor, PlyrInfo_t *p)
{
    float length = AnimSeqncrGetLength(pActor);
    unsigned char i;
    unsigned char team;

    _AnimSeq_vAreaMin.mX = p->mMotion.mPos.mX;
    _AnimSeq_vAreaMin.mY = p->mMotion.mPos.mY;
    _Anms_iOutlineCount = 0;
    _AnimSeq_vAreaMax.mX = p->mMotion.mPos.mX;
    _AnimSeq_vAreaMax.mY = p->mMotion.mPos.mY;
    if (GamePlayGetMode() == 4 && AnmsGetCameraSpot(&_Anms_avOutline[_Anms_iOutlineCount], pCharacter, pActor, p, 0.0f)) {
        int index = _Anms_iOutlineCount;

        _Anms_iOutlineCount = index + 1;
        // FAKEMATCH: the two Y reads through (&spot)->mY form the element address before the +4 load (add r11,r0,r31; lfs 4(r11))
        _AnimSeq_vAreaMin.mX = _Anms_avOutline[index].mX;
        _AnimSeq_vAreaMin.mY = (&_Anms_avOutline[index])->mY;
        _AnimSeq_vAreaMax.mX = _Anms_avOutline[index].mX;
        _AnimSeq_vAreaMax.mY = (&_Anms_avOutline[index])->mY;
    }
    for (i = 0; i < pActor->mUnknownC[0] && (unsigned int)_Anms_iOutlineCount < 10; i++) {
        AnimSeqItem_t *pItem = AnimSeqncrGetItemPtr(pActor, i);

        if (*pItem->mpUnknown10 == 0) {
            _Anms_avOutline[_Anms_iOutlineCount].mX = pItem->mUnknown4;
            _Anms_avOutline[_Anms_iOutlineCount].mY = -pItem->mUnknownC;
            Vec2Rotate(&_Anms_avOutline[_Anms_iOutlineCount], &_Anms_avOutline[_Anms_iOutlineCount], p->mMotion.mFacing + 0x400000);
            _Anms_avOutline[_Anms_iOutlineCount].mX += p->mMotion.mPos.mX;
            _Anms_avOutline[_Anms_iOutlineCount].mY += p->mMotion.mPos.mY;
            if (_Anms_iOutlineCount == 0) {
                _AnimSeq_vAreaMin.mX = _Anms_avOutline[0].mX;
                _AnimSeq_vAreaMin.mY = _Anms_avOutline[0].mY;
                _AnimSeq_vAreaMax.mX = _Anms_avOutline[0].mX;
                _AnimSeq_vAreaMax.mY = _Anms_avOutline[0].mY;
            } else {
                _AnimSeq_vAreaMin.mX = _Anms_avOutline[_Anms_iOutlineCount].mX <= _AnimSeq_vAreaMin.mX ? _Anms_avOutline[_Anms_iOutlineCount].mX : _AnimSeq_vAreaMin.mX;
                _AnimSeq_vAreaMin.mY = _Anms_avOutline[_Anms_iOutlineCount].mY <= _AnimSeq_vAreaMin.mY ? _Anms_avOutline[_Anms_iOutlineCount].mY : _AnimSeq_vAreaMin.mY;
                _AnimSeq_vAreaMax.mX = _Anms_avOutline[_Anms_iOutlineCount].mX >= _AnimSeq_vAreaMax.mX ? _Anms_avOutline[_Anms_iOutlineCount].mX : _AnimSeq_vAreaMax.mX;
                _AnimSeq_vAreaMax.mY = _Anms_avOutline[_Anms_iOutlineCount].mY >= _AnimSeq_vAreaMax.mY ? _Anms_avOutline[_Anms_iOutlineCount].mY : _AnimSeq_vAreaMax.mY;
            }
            _Anms_iOutlineCount++;
        }
    }
    if (GamePlayGetMode() == 4 && AnmsGetCameraSpot(&_Anms_avOutline[_Anms_iOutlineCount], pCharacter, pActor, p, length - 1.0f)) {
        int index = _Anms_iOutlineCount;

        _AnimSeq_vAreaMin.mX = _Anms_avOutline[index].mX <= _AnimSeq_vAreaMin.mX ? _Anms_avOutline[index].mX : _AnimSeq_vAreaMin.mX;
        _AnimSeq_vAreaMin.mY = _Anms_avOutline[index].mY <= _AnimSeq_vAreaMin.mY ? _Anms_avOutline[index].mY : _AnimSeq_vAreaMin.mY;
        _AnimSeq_vAreaMax.mX = _Anms_avOutline[index].mX >= _AnimSeq_vAreaMax.mX ? _Anms_avOutline[index].mX : _AnimSeq_vAreaMax.mX;
        _AnimSeq_vAreaMax.mY = _Anms_avOutline[index].mY >= _AnimSeq_vAreaMax.mY ? _Anms_avOutline[index].mY : _AnimSeq_vAreaMax.mY;
        _Anms_iOutlineCount++;
        if (_Anms_avOutline[index].mX != _Anms_avOutline[0].mX || _Anms_avOutline[index].mY != _Anms_avOutline[0].mY) {
            _Anms_avOutline[_Anms_iOutlineCount] = _Anms_avOutline[0];
            _Anms_iOutlineCount++;
        }
    }
    _AnimSeq_vAreaMin.mX -= 2.0f;
    _AnimSeq_vAreaMin.mY -= 2.0f;
    _AnimSeq_vAreaMax.mX += 2.0f;
    _AnimSeq_vAreaMax.mY += 2.0f;
    _Anms_bPlayersPushed = 1;
    for (team = 0; team < 2; team++) {
        unsigned int count = ScrmGetTeamPlayerCount(team);
        unsigned short j;

        for (j = 0; j < count; j++) {
            PlyrInfo_t *pPlayer = PlyrGet(team, j);
            int found = 0;
            unsigned short k;
            FieldPoint_t pos;
            float offset;

            if (pPlayer == p) {
                continue;
            }
            for (k = 0; k < pActor->mUnknown4; k++) {
                if (pPlayer == pCharacter->mUnknown14[k]) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                continue;
            }
            if ((unsigned int)pCharacter->mUnknown4 <= 2) {
                pPlayer->mpUnknown4->mUnknown20 &= ~1;
                PlyrStateQueueExitAndClear(0, pPlayer->mpState, pPlayer);
                pPlayer->mUnknown512.mUnknown14 = 3;
                pPlayer->mUnknown512.mUnknown8 = pPlayer->mUnknown512.mUnknown4 = pPlayer->mMotion.mFacing;
                pPlayer->mUnknown512.mUnknown0 = 0.0f;
            }
            pos.mX = pPlayer->mMotion.mPos.mX;
            // FAKEMATCH: storing Y through (&pos)-> keeps &pos in its own register (addi r9,r1,8; mr r30,r9) for the pos.mY uses
            (&pos)->mY = pPlayer->mMotion.mPos.mY;
            if (pos.mX < _AnimSeq_vAreaMin.mX || pos.mX > _AnimSeq_vAreaMax.mX || pos.mY < _AnimSeq_vAreaMin.mY ||
                pos.mY > _AnimSeq_vAreaMax.mY) {
                continue;
            }
            offset = ((float)SyncRandGetRange(0, 50) * 0.05f + 1.0f) * 2.0f;
            if (_AnimSeq_vAreaMax.mX - pos.mX > pos.mX - _AnimSeq_vAreaMin.mX) {
                pos.mX = _AnimSeq_vAreaMax.mX + offset >= pos.mX ? _AnimSeq_vAreaMax.mX + offset : pos.mX;
            } else {
                pos.mX = _AnimSeq_vAreaMin.mX - offset <= pos.mX ? _AnimSeq_vAreaMin.mX - offset : pos.mX;
            }
            offset = ((float)SyncRandGetRange(0, 50) * 0.05f + 1.0f) * 2.0f;
            if (_AnimSeq_vAreaMax.mY - pos.mY > pos.mY - _AnimSeq_vAreaMin.mY) {
                pos.mY = _AnimSeq_vAreaMax.mY + offset >= pos.mY ? _AnimSeq_vAreaMax.mY + offset : pos.mY;
            } else {
                pos.mY = _AnimSeq_vAreaMin.mY - offset <= pos.mY ? _AnimSeq_vAreaMin.mY - offset : pos.mY;
            }
            if (pos.mY >= ScrmGetEndLineY()) {
                pos.mY = _AnimSeq_vAreaMin.mY - offset;
            }
            pPlayer->mMotion.mPos.mX = pos.mX;
            pPlayer->mMotion.mPos.mY = pos.mY;
        }
    }
}

/* Two three-float corners of a box (x and y negated when ScrmIsFieldFlipped is
   set). Each object BigObjInstGet lists whose x and y lie inside the box gets
   x and y moved: past the corner on the side farther from it, by
   2 * (1 + 0.05 * SyncRandGetRange(0, 50)), unless already beyond that, and
   the result goes to PhysSetObjectPosition for the matching BigObjGet owner. */
extern "C" void AnmsClearObjectsFromArea(void)
{
    float lo[3];
    float hi[3];
    float pos[3];
    int i;

    lo[0] = ScrmIsFieldFlipped() ? -_AnimSeq_vAreaMin.mX : _AnimSeq_vAreaMin.mX;
    lo[1] = ScrmIsFieldFlipped() ? -_AnimSeq_vAreaMin.mY : _AnimSeq_vAreaMin.mY;
    lo[2] = _AnimSeq_vAreaMin.mZ;
    hi[0] = ScrmIsFieldFlipped() ? -_AnimSeq_vAreaMax.mX : _AnimSeq_vAreaMax.mX;
    hi[1] = ScrmIsFieldFlipped() ? -_AnimSeq_vAreaMax.mY : _AnimSeq_vAreaMax.mY;
    hi[2] = _AnimSeq_vAreaMax.mZ;
    for (i = 0; i < BigObjGetCount(); i++) {
        BigObjInst *pObject = BigObjInstGet(i);

        pos[0] = pObject->mState.mUnknown0;
        pos[1] = pObject->mState.mUnknown4;
        pos[2] = pObject->mState.mUnknown8;
        if (pos[0] >= lo[0] && pos[0] <= hi[0] && pos[1] >= lo[1] && pos[1] <= hi[1]) {
            float margin = 2.0f * (SyncRandGetRange(0, 50) * 0.05f + 1.0f);

            if (hi[0] - pos[0] > pos[0] - lo[0]) {
                pos[0] = (hi[0] + margin >= pos[0]) ? hi[0] + margin : pos[0];
            } else {
                pos[0] = (lo[0] - margin <= pos[0]) ? lo[0] - margin : pos[0];
            }
            margin = 2.0f * (SyncRandGetRange(0, 50) * 0.05f + 1.0f);
            if (hi[1] - pos[1] > pos[1] - lo[1]) {
                pos[1] = (hi[1] + margin >= pos[1]) ? hi[1] + margin : pos[1];
            } else {
                pos[1] = (lo[1] - margin <= pos[1]) ? lo[1] - margin : pos[1];
            }
            PhysSetObjectPosition(BigObjGet(i), pos);
        }
    }
}

/* Places character index's players at the start of its actor. When the
   first player's id byte +3 is 1 it is set up first: if GamePlayGetMode
   returns 1 or 7 it goes to the origin and its facing alternates between
   0 and 0x800000 on each call; otherwise character kind 1 takes
   GamebreakerSceneAdjustSpot's spot facing 0x400000, kinds 0 and 5 keep it, and other kinds (kind 3 with sub-kind up to 7 faces 0x400000,
   the rest face 0x800000 for positive x) are clamped to x in [-1, 1] and
   y within ScrmGetEndLineY() - 8. AnimSeqPushPlayersFromArea then runs, and every player
   gets its frame spot and facing from AnmsGetCastSpot unless actor flag
   0x400 is set. */


extern "C" int AnmsPlaceCast(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
    PlyrInfo_t *p = pCharacter->mUnknown14[0];
    unsigned short i;

    if (p->mIdBytes[3] == 1) {
        if (GamePlayGetMode() == 1 || GamePlayGetMode() == 7) {
            p->mMotion.mPos.mX = 0.0f;
            p->mMotion.mPos.mY = 0.0f;
            p->mMotion.mFacing = _Anms_iCastFacingFlip != 0 ? 0x800000 : 0;
            _Anms_iCastFacingFlip = (_Anms_iCastFacingFlip + 1) & 1;
        } else {
            int kind = pCharacter->mUnknown4;

            if (kind != 5) {
                if (kind == 1) {
                    GamebreakerSceneAdjustSpot((FieldPoint_t *)&p->mMotion.mPos);
                    p->mMotion.mFacing = 0x400000;
                } else if (kind != 0) {
                    float limit;

                    if (kind == 3 && (unsigned int)pCharacter->mUnknown0 <= 7) {
                        p->mMotion.mFacing = 0x400000;
                    } else if (p->mMotion.mPos.mX > 0.0f) {
                        p->mMotion.mFacing = 0x800000;
                    } else {
                        p->mMotion.mFacing = 0;
                    }
                    limit = 1.0f;
                    if (p->mMotion.mPos.mX < -limit) {
                        p->mMotion.mPos.mX = -limit;
                    } else if (p->mMotion.mPos.mX > limit) {
                        p->mMotion.mPos.mX = limit;
                    }
                    limit = ScrmGetEndLineY() - 8.0f;
                    if (p->mMotion.mPos.mY < -limit) {
                        p->mMotion.mPos.mY = -limit;
                    } else if (p->mMotion.mPos.mY > limit) {
                        p->mMotion.mPos.mY = limit;
                    }
                }
            }
        }
        pCharacter->mUnknown8 |= 0x20;
    }
    AnimSeqPushPlayersFromArea(pCharacter, pActor, p);
    for (i = 0; i < pActor->mUnknown4; i++) {
        Vec3_t spot;
        int angle;
        unsigned char found;
        int result;

        p = pCharacter->mUnknown14[i];
        if ((unsigned int)pCharacter->mUnknown4 <= 2 && p->mUnknown9[2] != 0) {
            p->mpUnknown4->mUnknown20 |= 1;
        }
        if (pActor->mUnknown8 & 0x400) {
            p->mpUnknown4->mUnknown20 |= 0x2000;
            pCharacter->mUnknown8 |= 0x20;
        }
        result = AnmsGetCastSpot(pCharacter, p, pCharacter->mUnknown14[0], i, &spot, &angle);
        AnmsFindCastTag(pCharacter, 0x434C4950 /* 'CLIP' */, 0, &found);
        if (result != 0) {
            pCharacter->mUnknown8 |= 8;
        }
        if (found != 0) {
            pCharacter->mUnknown8 |= 0x20;
        }
        if (!(pActor->mUnknown8 & 0x400)) {
            MotionClear(&p->mMotion);
            p->mUnknown500 = 0;
            p->mUnknown504 = 0.0f;
            p->mMotion.mPos.mX = spot.mX;
            p->mMotion.mPos.mY = spot.mY;
            p->mMotion.mPos.mZ = spot.mZ;
            p->mMotion.mUnknown12.mX = spot.mX;
            p->mMotion.mUnknown12.mY = spot.mY;
            p->mMotion.mUnknown12.mZ = spot.mZ;
            p->mpUnknown796->mUnknown8 = p->mMotion.mFacing = angle;
        }
    }
    AnmsPlaceBallObjects(index);
    return 1;
}

extern "C" void AnmsCastStartState(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
    unsigned short i;

    for (i = 0; i < pActor->mUnknown4; i++) {
        PlyrInfo_t *p = pCharacter->mUnknown14[i];

        if (p != 0 && p->mUnknown9[2] != 0) {
            PlyrStateMsg_t message;

            memset(&message, 0, sizeof(message));
            message.mUnknown1[0] = index;
            message.mUnknown1[1] = i;
            if (p->mIdBytes[3] == 1 || p->mIdBytes[3] == 3) {
                message.mId = 50;
                PlyrStateQueueSet(0, p->mpState, &message, p);
                if (p->mpState->mId != message.mId) {
                    PlyrStateQueueClear(0, p->mpState);
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                }
            }
        }
    }
}

extern "C" AnmsSeqBank_t *AnmsGetSceneScript(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);

    return AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
}

extern "C" void AnmsStartSceneCamera(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
    unsigned char selected;

    if (pActor->mUnknown4 > 1) {
        pCharacter->mUnknownDC[0] = 0;
    }
    selected = pCharacter->mUnknownE0.mUnknown0;
    if (FELoopIsMainFEActive() == 0 && selected != 0) {
        PlyrInfo_t *p;
        GameCamera_t *pCamera;
        int ref;

        PlyrStarSetShown(0, 0);
        CamGameSelectCamera(2);
        p = AnmsGetLeadPlayer(pCharacter, pActor);
        PlyrRefSetPlayer(p, &ref);
        pCamera = CamGameGetCamera(2);
        pCamera->mUnknown100 = ref;
        pCamera->mUnknownF8 = p->mMotion.mPos.mX;
        pCamera->mUnknownFC = p->mMotion.mPos.mY;
        CamGameResumeAll();
        CamGameSetModeAll(10);
        CamGameSetFocusAll(0, 0);
        CamMainMsg(pCamera, 3, 0);
    }
}

extern "C" void AnmsStopCamShot(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

    if (pCharacter != 0 && (pCharacter->mUnknown8 & 1)) {
        int ref;

        PlyrRefSetPlayer(AnmsGetLeadPlayer(pCharacter, pActor), &ref);
        CamShotGetPlayer();
        CamShotRequestStop();
        if (GamePlayGetMode() != 0 && GamePlayGetMode() != 7 && GamePlayGetMode() != 1) {
            GamePlayGetMode();
        }
        pCharacter->mUnknown8 &= ~1;
    }
}

/* Ground spot of character's selected sample at time: the sample's x and
   negated z curves (scaled by p's scale unless actor flag 0x200 is set),
   taken relative to the actor's first frame, turned by the camera and p's
   facing and placed at p. Returns whether character has a selection. */
extern "C" int AnmsGetCameraSpot(Vec3_t *pOut, AnmsCharacter_t *pCharacter, AnmsSeqBank_t *pActor,
                           PlyrInfo_t *p, float time)
{
    int result = 0;
    GameCamera_t *pCamera = CamGameGetCamera(0);
    float scale = 1.0f;
    CamCurveSelection_t *pSelection = &pCharacter->mUnknownE0;

    if (!(pActor->mUnknown8 & 0x200)) {
        scale = p->mUnknown768;
    }
    if (pSelection->mUnknown0 != 0) {
        AnimSeqCamSample_t *pSample;

        if (pSelection->mUnknown4.mWord == -1 || pSelection->mUnknown8.mWord == -1) {
            pSample = AnimSeqCamFindFirstCamera(pActor);
        } else {
            pSample = AnimSeqCamFindCamera(pActor, 1, pSelection->mUnknown4.mParts[1], pSelection->mUnknown8.mParts[1]);
        }
        if (pSample != 0) {
            pOut->mX = CurveListEvaluate(time, &pSample->mCurves[0], 0) * scale;
            pOut->mY = -CurveListEvaluate(time, &pSample->mCurves[2], 0) * scale;
            pOut->mX -= pActor->mUnknown18->mUnknown34;
            pOut->mY += pActor->mUnknown18->mUnknown3C;
            Vec2Rotate(pOut, pOut,
                        pCamera->mUnknown10C - (int)(pActor->mUnknown18->mUnknown30 * 2670176.75f) + p->mMotion.mFacing + 0x400000);
            pOut->mX += p->mMotion.mPos.mX;
            pOut->mY += p->mMotion.mPos.mY;
            pOut->mZ = 0.0f;
        }
        result = 1;
    }
    return result;
}

extern "C" void AnmsPlaceBall(AnmsCharacter_t *pCharacter, AnmsActorProp_t *pEntry, BigObjInst *pBall)
{
    Vec3_t pos;
    int angle;

    AnmsGetStartSpot(pCharacter, AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4), pCharacter->mUnknown14[0],
                &pos, &angle);
    MotionClear((Motion_t *)&pBall->mState.mUnknown0);
    if (ScrmIsFieldFlipped() != 0) {
        angle = (angle + 0x800000) & 0xFFFFFF;
        pBall->mState.mUnknown0 = -pos.mX;
        pBall->mState.mUnknown4 = -pos.mY;
        pBall->mState.mUnknown8 = pos.mZ;
        pBall->mState.mUnknown24 = angle;
        pBall->mUnknown428->mUnknown56 = angle;
    } else {
        pBall->mState.mUnknown0 = pos.mX;
        pBall->mState.mUnknown4 = pos.mY;
        pBall->mState.mUnknown8 = pos.mZ;
        pBall->mState.mUnknown24 = angle;
        pBall->mUnknown428->mUnknown56 = angle;
    }
}

extern "C" void AnmsPlaceBallObjects(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    unsigned int i = 0;
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

    for (; i < pActor->mUnknown6; i++) {
        if (pActor->mpUnknown20[i].mId == 0x4A4D4100) {
            BigObjInst *pBall = BallModelGetLinkedObj(BallGetModel(BallGetCurrent()));

            AnmsPlaceBall(pCharacter, &pActor->mpUnknown20[i], pBall);
        }
    }
}

extern "C" int AnmsStartBallAnims(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    unsigned int i = 0;
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

    for (; i < pActor->mUnknown6; i++) {
        if (pActor->mpUnknown20[i].mId == 0x4A4D4100) {
            ObjModel_t *pBlock = BallGetModel(BallGetCurrent());

            pBlock->mUnknown680 = BigObjAnimRestart(BallModelGetLinkedObj(pBlock), pCharacter->mUnknown4, pCharacter->mUnknown0, 0, i);
            BallSetVisible(BallGetCurrent(), 1);
            BallStateChange(BallGetCurrent(), 8, 0);
        }
    }
    return 1;
}

extern "C" void AnmsStopBallAnims(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    unsigned int i = 0;
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

    for (; i < pActor->mUnknown6; i++) {
        if (pActor->mpUnknown20[i].mId == 0x4A4D4100) {
            ObjModel_t *pBlock = BallGetModel(BallGetCurrent());

            if (pBlock->mUnknown680 != 0xFFFF) {
                BigObjPhysics_t *pExtra = pBlock->mpUnknown676->mUnknown428;

                AnimChanStopAnim((AnimHeader_t *)pExtra->mUnknown48, (AnimChannel_t *)pExtra->mUnknown60,
                            pBlock->mUnknown680);
                pBlock->mUnknown680 = 0xFFFF;
            }
            BallStateChange(BallGetCurrent(), 5, 0);
        }
    }
}

extern "C" int AnmsBindCastProps(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    unsigned short i = 0;
    int result = 1;
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

    for (; i < pActor->mUnknown4; i++) {
        AnmsSeqPlayer_t *pFrame = AnimSeqncrGetPlayerPtr(pActor, i);

        switch (pFrame->mUnknown20) {
        case 0x42414C4C:
            if (BallsExist()) {
                Ball_t *pBall = pCharacter->mUnknown74[i];

                if (pBall == 0) {
                    PlyrInfo_t *pCarrier = BallGetCurrentHolder();

                    pBall = pCarrier != 0 ? BallFindHeldBy(pCarrier) : BallGetCurrent();
                }
                if (pBall != 0) {
                    pCharacter->mUnknown74[i] = pBall;
                } else {
                    result = 0;
                }
            } else {
                PlyrInfo_t *p = AnmsGetLeadPlayer(pCharacter, pActor);

                if (p != 0) {
                    p->mFlags |= 0x40000;
                }
            }
            break;
        case 0x434C4950:
            result = 0;
            break;
        case 0:
        case 0x434F494E:
        case 0x48454C4D:
        case 0x4E4F4E45:
        case 0x54504859:
            break;
        default:
            pFrame->mUnknown20 = 0;
            break;
        }
        if (!result) {
            break;
        }
    }
    return result;
}

extern "C" void AnimSeqReleaseTaggedBalls(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    unsigned short i = 0;
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

    for (; i < pActor->mUnknown4; i++) {
        switch (AnimSeqncrGetPlayerPtr(pActor, i)->mUnknown20) {
        case 0x42414C4C:
            if (BallsExist()) {
                if (pCharacter->mUnknown74[i] != 0) {
                    BallReleaseStill(pCharacter->mUnknown74[i], 5, 0);
                }
            } else if (pCharacter->mUnknown14[0] != 0) {
                pCharacter->mUnknown14[0]->mFlags &= ~0x40000;
            }
            break;
        case 0:
        case 0x434C4950:
        case 0x434F494E:
        case 0x48454C4D:
        case 0x4E4F4E45:
        case 0x54504859:
            break;
        }
    }
}

extern "C" int AnmsSetupCastBalls(AnmsCharacter_t *pCharacter, AnmsSeqBank_t *pActor)
{
    if (BallsExist()) {
        unsigned char found;
        int i;

        AnmsFindCastTag(pCharacter, 0x42414C4C /* 'BALL' */, 0, &found);
        for (i = 0; i < pActor->mUnknown4; i++) {
            PlyrInfo_t *p = pCharacter->mUnknown14[i];

            if (p != 0) {
                Ball_t *pBall = BallFindHeldBy(p);

                if (pBall != 0) {
                    if (AnmsGetBallMode() == 0) {
                        Vec3_t velocity;
                        Vec3_t direction;
                        Vec3_t pos;
                        float speed;

                        BallReleaseStill(pBall, 5, 0);
                        BallGetVelocity(pBall, &velocity);
                        speed = Vec3Magnitude(&velocity);
                        if (speed < _Anms_fMinBallSpeed) {
                            if (speed != 0.0f) {
                                Vec3Scale(&velocity, &velocity, _Anms_fMinBallSpeed / speed);
                            } else {
                                BallGetPosition(pBall, &pos);
                                Vec2FromAngle((Vec2_t *)&direction, p->mMotion.mFacing, _Anms_fMinBallSpeed);
                                direction.mZ = 0.0f;
                                BallSetVelocity(pBall, &direction);
                            }
                        }
                    } else if (AnmsGetBallMode() == 1) {
                        if (pActor->mUnknown18 != 0) {
                            if (pActor->mUnknown18->mUnknown0[0x13] == 0) {
                                PlyrBallHandSet(p, 1);
                            } else {
                                PlyrBallHandSet(p, 2);
                            }
                        }
                    }
                }
                if (pBall == 0 && AnmsGetBallMode() == 1 && i == 0) {
                    BallSetVisible(BallGetCurrent(), 1);
                    BallGiveToPlayer(BallGetCurrent(), p);
                }
            }
        }
    }
    return 1;
}

extern "C" int AnmsGetRemainingTime(int index, float *pOut)
{
    AnmsCharacter_t *pCharacter;
    int result = 0;

    pCharacter = AnmsGetScene(index);
    if (pCharacter != 0) {
        PlyrInfo_t *p = AnmsGetLeadPlayer(pCharacter, AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4));
        float start;
        float end;

        if (p->mIdBytes[3] == 1 && PlayerActionCharAnimGetTime(p, &start, &end) != 0) {
            if (pOut != 0) {
                *pOut = end - start;
            }
            if (end - start > 1.0f) {
                result = 1;
            }
        }
    }
    return result;
}

extern "C" int AnmsShouldEndEarly(void)
{
    unsigned char result = 0;

    if (FELoopIsMainFEActive() == 0) {
        switch (GamePlayGetMode()) {
        case 4:
            result = PostPlayGetSkipState(gPostPlayPhase) != 0;
            break;
        case 2:
            result = gPreSnapPhase->IsSkipRequested();
            break;
        }
    }
    return result;
}

extern "C" void AnmsCastDisableCollision(int index, int force)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

    if (pActor->mUnknown4 > 1 || !(pActor->mUnknown8 & 0x10) || force == 1) {
        unsigned short i;

        for (i = 0; i < pActor->mUnknown4; i++) {
            pCharacter->mUnknown14[i]->mFlags |= 8;
        }
    }
}

extern "C" void AnmsCastEnableCollision(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
    unsigned short i;

    for (i = 0; i < pActor->mUnknown4; i++) {
        PlyrInfo_t *p = pCharacter->mUnknown14[i];

        if (p != 0) {
            p->mFlags &= ~8;
        }
    }
}

/* Start spot and 24-bit facing for character's actor: the spot is p's
   position unless the actor's first frame gives one (stored z, x, y).
   Character kind 5 takes the facing from the frame and, for sub-kinds 3, 5
   and 7, a fixed spot written back to the frame; other sub-kinds take the
   spot from frame +0x34 and -(+0x3C). Actor flags 1/2 with a
   negative x/y mirror the facing. */
extern "C" void AnmsGetStartSpot(AnmsCharacter_t *pCharacter, AnmsSeqBank_t *pActor, PlyrInfo_t *p,
                            Vec3_t *pOut, int *pAngle)
{
    int mirror = 0;
    AnmsSeqFirstPlayer_t *pFrame = AnimSeqncrGetFirstPlayerPtr(pActor);

    pOut->mX = p->mMotion.mPos.mX;
    pOut->mY = p->mMotion.mPos.mY;
    pOut->mZ = p->mMotion.mPos.mZ;
    if (pFrame->mUnknown1C != 0.0f || pFrame->mUnknown20 != 0.0f || pFrame->mUnknown24 != 0.0f) {
        pOut->mX = pFrame->mUnknown24;
        pOut->mY = pFrame->mUnknown1C;
        pOut->mZ = pFrame->mUnknown20;
    }
    if (((pActor->mUnknown8 & 1) && pOut->mX < 0.0f) || ((pActor->mUnknown8 & 2) && pOut->mY < 0.0f)) {
        mirror = 1;
    }
    if (pCharacter->mUnknown4 == 5) {
        *pAngle = ((int)(pFrame->mUnknown30 * 2670176.75f) - 0x400000) & 0xFFFFFF;
        switch ((unsigned int)pCharacter->mUnknown0) {
        case 3:
            pOut->mX = pFrame->mUnknown24 = -24.197f;
            pOut->mY = pFrame->mUnknown1C = 47.9f;
            pOut->mZ = pFrame->mUnknown20 = 0.0f;
            break;
        case 5:
            pOut->mX = pFrame->mUnknown24 = -15.535f;
            pOut->mY = pFrame->mUnknown1C = 21.259f;
            pOut->mZ = pFrame->mUnknown20 = 0.0f;
            break;
        case 7:
            pOut->mX = pFrame->mUnknown24 = -15.658f;
            pOut->mY = pFrame->mUnknown1C = -2.154f;
            pOut->mZ = pFrame->mUnknown20 = 0.0f;
            break;
        default:
            pOut->mX = pFrame->mUnknown34;
            pOut->mY = -pFrame->mUnknown3C;
            pOut->mZ = 0.0f;
            break;
        }
    } else {
        *pAngle = AnmsGetPlayerFacing(p);
    }
    if (mirror != 0) {
        *pAngle = (0x800000 - *pAngle) & 0xFFFFFF;
    }
}

extern "C" int AnmsSyncSave(void *p, void *pBuffer)
{
    memcpy(pBuffer, p, sizeof(AnmsState_t));
    return 1;
}

extern "C" int AnmsSyncRestore(void *p, void *pBuffer)
{
    ((AnmsState_t *)p)->mUnknown80 = ((AnmsState_t *)pBuffer)->mUnknown80;
    return 1;
}

extern "C" int AnmsSyncGetSize(void *p)
{
    return sizeof(AnmsState_t);
}

extern "C" int AnmsSyncCompare(void *p, void *q)
{
    AnmsState_t *pBlock = (AnmsState_t *)p;
    AnmsState_t *pOther = (AnmsState_t *)q;
    int result;

    if (pOther != 0) {
        result = memcmp(&pBlock->mUnknown80, &pOther->mUnknown80, sizeof(AnmsSyncData_t));
    } else {
        result = Crc32Update(&pBlock->mUnknown80, sizeof(AnmsSyncData_t), 0);
    }
    return result;
}

extern "C" float AnmsGetCameraDistance(PlyrInfo_t *p, GameCamera_t *pCamera)
{
    Vec3_t delta;

    Vec3Sub(&delta, &p->mpUnknown4->mUnknown4, pCamera->mHeader.mUnknown04);
    return Vec3Magnitude(&delta);
}

/* Updates bit 0 of every player's +4 block flags. With active set, players
   other than state 50 whose camera distance is at most character index's
   distance + 0.5 get it cleared; otherwise players with +11 set get it set.
   The BallGetCurrentHolder player's BallGetCurrent entry gets the same change (in the
   set path even when +11 is clear) in its word at +0x14, written through
   the ObjModel_t view (whose +0x14 is that flags word). */
extern "C" void AnmsHideOccluders(int index, int active)
{
    GameCamera_t *pCamera = 0;
    float distance = 0.0f;
    int side;

    if (active != 0) {
        AnmsCharacter_t *pCharacter = &_Anms_pState->mUnknown80.mCharacters[index];
        PlyrInfo_t *pTarget = AnmsGetSceneFirstPlayer(pCharacter);

        AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
        if (AnimSeqCamGetFileNum() == 0) {
            pCamera = CamGameGetCamera(2);
        }
        distance = AnmsGetCameraDistance(pTarget, pCamera);
    }
    if (FELoopIsMainFEActive() == 0) {
        for (side = 0; side <= 1; side++) {
            unsigned int count = ScrmGetTeamPlayerCount((unsigned char)side);
            unsigned int i;

            for (i = 0; i < count; i++) {
                PlyrInfo_t *p = PlyrGet((unsigned char)side, i);

                if (active != 0 && p->mpState->mId != 50) {
                    if (AnmsGetCameraDistance(p, pCamera) <= distance + 0.5f) {
                        p->mpUnknown4->mUnknown20 &= ~1;
                        if (p == BallGetCurrentHolder()) {
                            ((ObjModel_t *)BallGetCurrent())->mUnknown20 &= ~1;
                        }
                    }
                } else {
                    if (p->mUnknown9[2] != 0) {
                        p->mpUnknown4->mUnknown20 |= 1;
                    }
                    if (p == BallGetCurrentHolder()) {
                        ((ObjModel_t *)BallGetCurrent())->mUnknown20 |= 1;
                    }
                }
            }
        }
    }
}

/* With enable set (and not already applied), saves every player's scale and
   rescales them by 1.03 over the scale of character's first object, then
   sets that character's objects to 1.03. With enable clear (and applied),
   restores the saved scales. */
extern "C" void AnmsSetCastScale(AnmsCharacter_t *pCharacter, int enable)
{
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
    unsigned int side;
    unsigned int i;

    if (enable != 0) {
        if (pActor != 0 && _Anms_bCastScaled == 0) {
            float ratio = 1.03f / pCharacter->mUnknown14[0]->mUnknown768;

            for (side = 0; side <= 1; side++) {
                unsigned int count = ScrmGetTeamPlayerCount((unsigned char)side);

                for (i = 0; i < count; i++) {
                    PlyrInfo_t *p = PlyrGet((unsigned char)side, i);

                    float scale = p->mUnknown768;

                    _Anms_afSavedScales[side * 7 + i] = scale;
                    PlyrSetScale(p, scale * ratio);
                }
            }
            for (i = 0; i < pActor->mUnknown4; i++) {
                PlyrSetScale(pCharacter->mUnknown14[i], 1.03f);
            }
            _Anms_bCastScaled = 1;
        }
    } else if (pActor != 0 && _Anms_bCastScaled != 0) {
        for (side = 0; side <= 1; side++) {
            unsigned int count = ScrmGetTeamPlayerCount((unsigned char)side);

            for (i = 0; i < count; i++) {
                PlyrSetScale(PlyrGet((unsigned char)side, i), _Anms_afSavedScales[side * 7 + i]);
            }
        }
        _Anms_bCastScaled = 0;
    }
}

extern "C" void AnmsLoadBanks(void)
{
    MemPushGroupLabel(-1);
    MemSetGroupLabel(-1, "ANIMSCRIPT_PROJ");
    AnmsLoadBank(0);
    AnmsLoadBank(1);
    AnmsLoadBank(2);
    AnmsLoadBank(3);
    AnmsLoadBank(4);
    AnmsLoadBank(5);
    MemPopGroupLabel(-1);
}

extern "C" void AnmsUnloadBanks(void)
{
    AnmsUnloadBank(0);
    AnmsUnloadBank(1);
    AnmsUnloadBank(2);
    AnmsUnloadBank(3);
    AnmsUnloadBank(4);
    AnmsUnloadBank(5);
}

extern "C" void AnmsInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_Anms_pState, sizeof(AnmsState_t), 0, 0x616E6D73);

    SyncStateSetCallbacks(pHandle, 0, 0, 0, AnmsSyncCompare);
    SyncStateSetSaveCallbacks(pHandle, AnmsSyncSave, AnmsSyncGetSize, AnmsSyncRestore);
    SyncStateCommit(pHandle);
    _Anms_bSavedTrails = 0;
    _Anms_bOverlayBusy = 0;
    _Anms_bPauseBlocked = 0;
    _Anms_bHudIconsHidden = 0;
    _Anms_bPlayersPushed = 0;
    _Anms_iOutlineCount = 0;
    _Anms_bEndRequested = 0;
    _Anms_bCastScaled = 0;
    _Anms_iCastFacingFlip = 0;
    _Anms_bForceNoCollision = 0;
    AnimSeqDynSlotsReset();
}

extern "C" void AnmsReset(void)
{
    _Anms_bSavedTrails = 0;
    _Anms_bOverlayBusy = 0;
    _Anms_bPauseBlocked = 0;
    _Anms_bHudIconsHidden = 0;
    _Anms_bPlayersPushed = 0;
    _Anms_iOutlineCount = 0;
    _Anms_bEndRequested = 0;
    _Anms_bCastScaled = 0;
    _Anms_iCastFacingFlip = 0;
    AnimSeqDynSlotsReset();
}

extern "C" int AnmsFindFreeScene(void)
{
    int result = -1;
    unsigned short i;

    for (i = 0; i <= 3; i++) {
        if (AnmsGetScene(i) == 0) {
            result = i;
            break;
        }
    }
    return result;
}

extern "C" int AnmsIsSceneActive(unsigned char index)
{
    AnmsCharacter_t *pCharacter = &_Anms_pState->mUnknown80.mCharacters[index];
    int result = 0;

    if (pCharacter->mUnknown0 != -1 && pCharacter->mUnknown38C != 8) {
        result = 1;
    }
    return result;
}

extern "C" int AnmsIsScenePlaying(unsigned char index)
{
    AnmsCharacter_t *pCharacter = &_Anms_pState->mUnknown80.mCharacters[index];
    int result = 0;

    if (pCharacter->mUnknown0 != -1) {
        result = pCharacter->mUnknown38C == 5;
    }
    return result;
}

extern "C" int AnmsIsSceneLoaded(unsigned char index)
{
    AnmsCharacter_t *pCharacter = &_Anms_pState->mUnknown80.mCharacters[index];
    int result = 0;

    if (pCharacter->mUnknownD8.mWord < 0) {
        result = AnimFileGetVirtualLoadStatus(pCharacter->mUnknownD8.mParts[1]) == 1;
    } else if (AnimFileGetDynamicLoadStatus(pCharacter->mUnknownD8.mParts[1]) == 1) {
        result = 1;
    }
    return result;
}

/* Steps character index's state machine (+0x38C) once and returns 0 when the
   sequence ends or cannot start. 0: wait until AnmsIsSceneLoaded(index) reports
   ready, clear the frame counter 0x803EA8D0. 1: count frames, start
   PauseBlock once, then wait for AnmsIsCastReady (kind 1 counts as ready) and,
   when GamePlayGetMode was 4 on entry, until the frame counter exceeds 120; when
   AnimSeqCamFindCamera finds no sample for the +0xE0 selection, clear its two ids and
   keep +0xE0 set only if AnimSeqCamFindFirstCamera returns a fallback sample; then go to 2
   (flag 1, via AnmsGetSceneScript), 3 (kind other than 1 with GamePlayGetMode 4, or
   GamePlayGetMode 2; starts InGameOverlayOpen) or 4. 2: wait for AnmsIsCameraReady, then 3 or
   4 the same way; like 1, kind 1 counts as ready. 3: in those modes wait for
   InGameOverlayGetState to report 1, then go to 4. 4: set up the players and objects
   (AnmsBindCastProps, AnmsSetupCastBalls, AnmsStartBallAnims, AnmsPlaceCast, AnmsClearObjectsFromArea and the
   rest), and when the block's +0xECF byte is set pass PostPlaySetSkipAllowed the team
   of the character's first player (AnmsGetLeadPlayer), or 2 when there is none or
   PlyrCtrlGetTeamPad rejects it with 0xFF, then clear +0xECF; go to 5. 5: once
   AnmsShouldEndEarly is set or AnmsGetRemainingTime reports nothing left, hand over to 6 in
   those modes, else set 8 and return 0; until then, while AnmsGetRemainingTime reports
   a value under 15 it calls InGameOverlayHide and sets 0x803EA8C8. 6: wait for
   InGameOverlayGetState to report 1, then set 8 and return 0. States 5 and 6 return at
   once; 8's body runs on a later call. 8: for kinds up to 2 set bit 0 of the
   +0x14 word of the block at +4 of each of the 14 objects whose +0xB byte is
   set; for every kind clear 0x803EA8BD and 0x803EA8C0 and end. On an end it calls
   AudmonEventPostId(0x82, ...) when SpchIGGetSceneSpeaker is set, runs AnmsPauseUnblock and
   AnmsRestoreHudIcons, calls AnmsSetCastScale(character, 0) unless GamePlayGetMode is 7, and
   calls TimeScaleSet(1.0f). */
extern "C" int AnmsUpdateScene(int index)
{
    AnmsCharacter_t *pCharacter = &_Anms_pState->mUnknown80.mCharacters[index];
    int result = 1;
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
    int single = pCharacter->mUnknown4 == 1;
    float remaining;

    switch (pCharacter->mUnknown38C) {
    case 0:
        _Anms_bEndRequested = 0;
        if (AnmsIsSceneLoaded(index) == 0) {
            break;
        }
        _Anms_uSceneFrames = 0;
        pCharacter->mUnknown38C = 1;
    case 1: {
        int mode = GamePlayGetMode();
        int ready;

        _Anms_uSceneFrames++;
        if (AnmsShouldEndEarly() != 0 && pCharacter->mUnknown4 != 0) {
            result = 0;
            break;
        }
        if (_Anms_bPauseBlocked == 0 && pCharacter->mUnknown4 != 4 &&
            (pCharacter->mUnknown4 != 2 || pCharacter->mUnknown0 != 1)) {
            PauseBlock();
            _Anms_bPauseBlocked = 1;
        }
        ready = AnmsIsCastReady(index);
        if (single) {
            ready = 1;
        }
        if (ready == 0 || (mode == 4 && _Anms_uSceneFrames <= 120)) {
            break;
        }
        CelebrationSetReplayPrompt(0);
        if (pCharacter->mUnknownE0.mUnknown0 != 0 &&
            AnimSeqCamFindCamera(pActor, 1, pCharacter->mUnknownE0.mUnknown4.mParts[1], pCharacter->mUnknownE0.mUnknown8.mParts[1]) == 0) {
            AnimSeqCamSample_t *pSample = AnimSeqCamFindFirstCamera(pActor);

            pCharacter->mUnknownE0.mUnknown4.mWord = -1;
            pCharacter->mUnknownE0.mUnknown8.mWord = -1;
            if (pSample != 0) {
                pCharacter->mUnknownE0.mUnknown0 = 1;
            } else {
                pCharacter->mUnknownE0.mUnknown0 = 0;
            }
        }
        if (pCharacter->mUnknown8 & 1) {
            AnmsGetSceneScript(index);
            pCharacter->mUnknown38C = 2;
        } else if ((pCharacter->mUnknown4 != 1 && GamePlayGetMode() == 4) || GamePlayGetMode() == 2) {
            InGameOverlayOpen(pCharacter->mUnknown4 == 0);
            pCharacter->mUnknown38C = 3;
            _Anms_bOverlayBusy = 1;
        } else {
            pCharacter->mUnknown38C = 4;
        }
    }
    case 2:
        if (pCharacter->mUnknown38C == 2) {
            int done = 0;
            int ready;

            if (AnmsIsCameraReady(index) != 0 && result != 0) {
                done = 1;
            }
            ready = done;
            if (single) {
                ready = 1;
            }
            if (ready != 0) {
                if ((pCharacter->mUnknown4 != 1 && GamePlayGetMode() == 4) || GamePlayGetMode() == 2) {
                    InGameOverlayOpen(pCharacter->mUnknown4 == 0);
                    pCharacter->mUnknown38C = 3;
                    _Anms_bOverlayBusy = 1;
                } else {
                    pCharacter->mUnknown38C = 4;
                }
            } else {
                if (AnmsShouldEndEarly() != 0 && pCharacter->mUnknown4 != 0) {
                    result = 0;
                }
                break;
            }
        }
    case 3:
        if ((pCharacter->mUnknown4 != 1 && GamePlayGetMode() == 4) || GamePlayGetMode() == 2) {
            if (InGameOverlayGetState() == 1) {
                HudPost3AOff();
                InGameOverlayShow();
                pCharacter->mUnknown38C = 4;
                _Anms_bOverlayBusy = 0;
            }
            break;
        }
    case 4:
        RouteArrowSetEnabled(0);
        PassIconObjSetEnabled(0);
        _Anms_bHudIconsHidden = 1;
        if (_Anms_pState->mUnknown80.mUnknownE4F[0] != 0) {
            int team = 2;
            AnmsCharacter_t *pOther = AnmsGetScene(index);
            PlyrInfo_t *pPlayer = AnmsGetLeadPlayer(pOther, AnmsGetScript(pOther->mUnknown0, pOther->mUnknown4));

            if (pPlayer != 0 && PlyrCtrlGetTeamPad(pPlayer->mIdBytes[2]) != 0xFF) {
                team = pPlayer->mIdBytes[2];
            }
            PostPlaySetSkipAllowed(gPostPlayPhase, 1, team);
            _Anms_pState->mUnknown80.mUnknownE4F[0] = 0;
        }
        if (AnmsBindCastProps(index) == 0 || AnmsSetupCastBalls(pCharacter, pActor) == 0 || AnmsStartBallAnims(index) == 0 ||
            AnmsPlaceCast(index) == 0) {
            result = 0;
            break;
        }
        AnmsClearObjectsFromArea();
        AnmsCastStartState(index);
        AnmsCastDisableCollision(index, _Anms_bForceNoCollision);
        pCharacter->mUnknown38C = 5;
        AnmsSetCastScale(pCharacter, 1);
        AnmsStartSceneCamera(index);
        ReplayHandleCommand(gpReplay, 3, 0);
    case 5:
        if (AnmsShouldEndEarly() != 0 || AnmsGetRemainingTime(index, &remaining) == 0) {
            if ((pCharacter->mUnknown4 != 1 && GamePlayGetMode() == 4) || GamePlayGetMode() == 2) {
                if (_Anms_bEndRequested == 0 && AnmsShouldEndEarly() != 0 && InGameOverlayGetState() != 3) {
                    break;
                }
                if (InGameOverlayGetState() != 0) {
                    InGameOverlayHide();
                }
                if (SpchIGGetSceneSpeaker() != 0) {
                    AudmonEventPostId(0x82, 0, 0, 0, 0, 0);
                }
                pCharacter->mUnknown38C = 6;
                _Anms_bOverlayBusy = 1;
            } else {
                pCharacter->mUnknown38C = 8;
                result = 0;
            }
        } else if (((pCharacter->mUnknown4 != 1 && GamePlayGetMode() == 4) || GamePlayGetMode() == 2) &&
                   InGameOverlayGetState() != 0 && remaining < 15.0f) {
            InGameOverlayHide();
            _Anms_bEndRequested = 1;
        }
        break;
    case 6:
        if (InGameOverlayGetState() == 1) {
            InGameOverlayReset();
            pCharacter->mUnknown38C = 8;
            _Anms_bOverlayBusy = 0;
            result = 0;
        }
        break;
    case 7:
        break;
    case 8:
        if ((unsigned int)pCharacter->mUnknown4 <= 2) {
            unsigned short i;

            for (i = 0; i < 14; i++) {
                PlyrInfo_t *p = PlyrObjsFindPlayer((ObjModel_t *)PlyrObjsGet(i));

                if (p->mUnknown9[2] != 0) {
                    p->mpUnknown4->mUnknown20 |= 1;
                }
            }
        }
        result = 0;
        _Anms_bOverlayBusy = 0;
        _Anms_bPlayersPushed = 0;
        break;
    }
    if (result == 0) {
        if (SpchIGGetSceneSpeaker() != 0) {
            AudmonEventPostId(0x82, 0, 0, 0, 0, 0);
        }
        AnmsPauseUnblock();
        AnmsRestoreHudIcons();
        if (GamePlayGetMode() != 7) {
            AnmsSetCastScale(pCharacter, 0);
        }
        TimeScaleSet(1.0f);
    }
    return result;
}

extern "C" int AnmsStartScene(AnmsSceneParams_t *pParams, void *pBuffer, int size)
{
    int slot = AnmsFindFreeScene();

    if (slot != -1) {
        int started;

        AnmsGetScript(pParams->mUnknown0, pParams->mUnknown4);
        if (pBuffer != 0) {
            started = AnimSeqVirtualLoad(pParams, pBuffer, size);
        } else {
            started = AnimSeqDynSlotAcquire(pParams, &slot);
        }
        if (started) {
            *(AnmsSceneParams_t *)&_Anms_pState->mUnknown80.mCharacters[slot] = *pParams;
            memset(_Anms_pState->mUnknown80.mCharacters[slot].mUnknownEC, 0, 28);
            _Anms_pState->mUnknown80.mCharacters[slot].mUnknown38C = 0;
        } else {
            slot = -1;
        }
    }
    return slot;
}

extern "C" void AnmsCastStartedScene(int handle)
{
    if (handle != -1) {
        AnmsCharacter_t *pCharacter = AnmsGetScene(handle);
        unsigned char found;

        AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
        if (AnmsCastScene(pCharacter, 0) != 0) {
            AnmsFindCastTag(pCharacter, 0x42414C4C /* 'BALL' */, 0, &found);
            if (found == 0) {
                _Anms_pState->mUnknown80.mUnknownE4E = 0;
                *(AnmsSceneParams_t *)&_Anms_pState->mUnknown80.mCharacters[handle] = *pCharacter;
                memset(_Anms_pState->mUnknown80.mCharacters[handle].mUnknownEC, 0, 0x1C);
                _Anms_pState->mUnknown80.mCharacters[handle].mUnknown38C = 0;
            } else if (_Anms_pState->mUnknown80.mUnknownE4E == 0) {
                _Anms_pState->mUnknown80.mUnknownE4E = 1;
                *(AnmsSceneParams_t *)&_Anms_pState->mUnknown80.mCharacters[handle] = *pCharacter;
                memset(_Anms_pState->mUnknown80.mCharacters[handle].mUnknownEC, 0, 0x1C);
                _Anms_pState->mUnknown80.mCharacters[handle].mUnknown38C = 0;
            }
        }
    }
}

extern "C" int AnmsRequestScene(AnmsSceneParams_t *pRequest)
{
    int invalid = -1;
    int slot = AnmsFindFreeScene();

    if (slot != invalid) {
        AnmsGetScript(pRequest->mUnknown0, pRequest->mUnknown4);
        if (AnmsCastScene(pRequest, 0) && AnimSeqDynSlotAcquire(pRequest, &slot)) {
            unsigned char found;

            AnmsFindCastTag(pRequest, 0x42414C4C /* 'BALL' */, 0, &found);
            if (!found) {
                _Anms_pState->mUnknown80.mUnknownE4E = 0;
                *(AnmsSceneParams_t *)&_Anms_pState->mUnknown80.mCharacters[slot] = *pRequest;
                memset(_Anms_pState->mUnknown80.mCharacters[slot].mUnknownEC, 0, 28);
                _Anms_pState->mUnknown80.mCharacters[slot].mUnknown38C = 0;
            } else if (_Anms_pState->mUnknown80.mUnknownE4E == 0) {
                _Anms_pState->mUnknown80.mUnknownE4E = 1;
                *(AnmsSceneParams_t *)&_Anms_pState->mUnknown80.mCharacters[slot] = *pRequest;
                memset(_Anms_pState->mUnknown80.mCharacters[slot].mUnknownEC, 0, 28);
                _Anms_pState->mUnknown80.mCharacters[slot].mUnknown38C = 0;
            } else {
                slot = invalid;
            }
        } else {
            slot = invalid;
        }
    }
    return slot;
}

extern "C" void AnmsReleaseCastStates(int team)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(team);

    if (pCharacter != 0) {
        AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
        unsigned short i;

        for (i = 0; i < pActor->mUnknown4; i++) {
            PlyrInfo_t *p = pCharacter->mUnknown14[i];

            if (p != 0 && p->mIdBytes[3] == 1 && p->mpState->mId == 50 && p->mUnknown344 == team) {
                PlyrStateQueueCallHandler(0, p->mpState, 1, 0, p);
                PlyrStateQueueRemove(0, p->mpState, 50);
            }
        }
    }
}

/* Ends character handle's playback: puts each player back on its pose
   spot (actor flag 0x400; 0x800 takes the block's own spot and turn, and
   ScrmIsFieldFlipped mirrors), restarts players whose state animation exists,
   runs the per-character clean-up and then releases the slot, freeing it
   once its table entry's use count drops to zero. */
extern "C" void AnmsEndScene(int handle)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(handle);

    if (pCharacter != 0) {
        AnmsSeqBank_t *pActor;
        unsigned short i;

        _Anms_bOverlayBusy = 0;
        pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
        (_Anms_pState->mUnknown80.mCharacters + handle)->mUnknown38C = 8;
        _Anms_pState->mUnknown80.mUnknownE4E = 0;
        AnmsReleaseCastStates(handle);
        for (i = 0; i < pActor->mUnknown4; i++) {
            PlyrInfo_t *p = pCharacter->mUnknown14[i];

            if (p != 0) {
                if (pActor->mUnknown8 & 0x400) {
                    p->mpUnknown4->mUnknown20 &= ~0x2000;
                    if (pActor->mUnknown8 & 0x800) {
                        ObjModel_t *pBlock = p->mpUnknown4;

                        p->mMotion.mFacing = (pBlock->mUnknown44.mUnknown32 + pBlock->mUnknown36) & 0xFFFFFF;
                        p->mMotion.mPos.mX = pBlock->mUnknown920;
                        p->mMotion.mPos.mY = pBlock->mUnknown936;
                        p->mMotion.mPos.mZ = 0.0f;
                    } else {
                        ObjModel_t *pBlock = p->mpUnknown4;

                        p->mMotion.mFacing = pBlock->mUnknown44.mUnknown32;
                        p->mMotion.mPos.mX = pBlock->mUnknown44.mUnknown8[2];
                        p->mMotion.mPos.mY = -pBlock->mUnknown44.mUnknown8[0];
                        p->mMotion.mPos.mZ = 0.0f;
                    }
                    if (ScrmIsFieldFlipped()) {
                        p->mMotion.mFacing = (p->mMotion.mFacing + 0x800000) & 0xFFFFFF;
                        p->mMotion.mPos.mX = -p->mMotion.mPos.mX;
                        p->mMotion.mPos.mY = -p->mMotion.mPos.mY;
                    }
                }
                AnmsSeqPlayer_t *pFrame = AnimSeqncrGetPlayerPtr(pActor, i);
                int id = AnimFileGetSlotFromFileNum(pFrame->mUnknown42 | 0x4000, pFrame->mUnknown14);

                if (id != 0xFFFFFF && AnimFileGetSiblingSlot(id, 0x400) != 0xFFFFFF) {
                    PlyrOverlayAnimStopAll(p);
                    PlyrOverlayAnimNotify(p, 2, 0);
                }
            }
        }
        AnmsStopCamShot(handle);
        AnimSeqReleaseTaggedBalls(handle);
        AnmsStopBallAnims(handle);
        AnmsCastEnableCollision(handle);
        AnmsHideOccluders(handle, 0);
        if (pCharacter->mUnknownD8.mWord & 0x80000000) {
            AnimFileUnloadSlotVirtual(pCharacter->mUnknownD8.mParts[1]);
            memset(&_Anms_pState->mUnknown80.mCharacters[handle], 0, sizeof(AnmsCharacter_t));
            _Anms_pState->mUnknown80.mCharacters[handle].mUnknown0 = -1;
        } else if (--_AnimSeq_aDynSlots[pCharacter->mUnknownD8.mWord].mUnknown4 == 0) {
            memset(&_Anms_pState->mUnknown80.mCharacters[handle], 0, sizeof(AnmsCharacter_t));
            _Anms_pState->mUnknown80.mCharacters[handle].mUnknown0 = -1;
        } else {
            (_Anms_pState->mUnknown80.mCharacters + handle)->mUnknown38C = 0;
        }
        if (FELoopIsMainFEActive() == 0) {
            BallsSetVisible(1);
        }
        AnmsPauseUnblock();
        AnmsRestoreHudIcons();
    }
}

extern "C" void AnmsLoad(void *p)
{
    AnmsState_t *pBlock = _Anms_pState;
    unsigned char i;
    unsigned short j;

    AnmsResetContext((AnmsContext_t *)pBlock->mUnknown80.mUnknownE40);
    pBlock->mUnknown80.mUnknownE4E = 0;
    if (CelebrationBlockExists(0)) {
        CelebrationBlocksSetEntry(0, &_Anms_sCelebBlockEntry);
    }
    pBlock->mpUnknown7C = p;
    for (i = 0; i < 4; i++) {
        memset(&pBlock->mUnknown80.mCharacters[i], 0, sizeof(AnmsCharacter_t));
        pBlock->mUnknown80.mCharacters[i].mUnknown0 = -1;
    }
    pBlock->mpUnknown0 = (CondTable_t *)ResLoad(p, 2, 1);
    for (j = 0; j < 66; j++) {
        _Anms_aPostPlayScripts[j].mUnknownC = 0;
    }
    for (j = 0; j < pBlock->mpUnknown0->mUnknown8; j++) {
        int index = AnmsCondRowGetId(pBlock->mpUnknown0, j);

        if (index != -1) {
            _Anms_aPostPlayScripts[index].mUnknownC = 1;
        }
    }
    _Anms_sCastOverride.mUnknown0 = 0;
    _Anms_sCastOverride.mUnknown2 = 0;
    AnmsLoadBanks();
}

extern "C" void AnmsUnload(void)
{
    if (CelebrationBlockExists(0)) {
        CelebrationBlocksClearEntry(0);
    }
    ResUnLoad(_Anms_pState->mpUnknown7C, 2);
    AnmsUnloadBanks();
}

/* Spot and 24-bit facing for p at frame frameIndex of character's actor.
   With actor flag 0x400 the actor's first frame moves pRef by its offset and
   turn (or p copies pRef) and p's own spot is returned. Otherwise the start
   comes from AnmsGetStartSpot, and a nonzero frameIndex takes that frame's
   offset and turn: flag 0x10 keeps p's spot, flag 0x20 turns the offset
   through the matrix stack around the start. For index 0 AnimSeqncrGetPlayerPtr
   returns the actor's +0x18 record; other indexes return 0x30-byte entries
   of the array at actor +0x1C. Only fields below +0x30 (+0x18..+0x24) are
   read from that frame, and those offsets line up in both, so the
   AnmsSeqFirstPlayer_t view is used for it. */
extern "C" int AnmsGetCastSpot(AnmsCharacter_t *pCharacter, PlyrInfo_t *p, PlyrInfo_t *pRef,
                           unsigned short frameIndex, Vec3_t *pOut, int *pAngle)
{
    Vec3_t spot;
    Vec3_t start;
    int angles[3];
    int angle;
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

    if (pActor->mUnknown8 & 0x400) {
        AnmsSeqFirstPlayer_t *pFrame = AnimSeqncrGetFirstPlayerPtr(pActor);

        if (!(pActor->mUnknown8 & 0x800)) {
            p->mMotion.mFacing = 0;
            p->mMotion.mPos.mX = 0.0f;
            p->mMotion.mPos.mY = 0.0f;
            p->mMotion.mPos.mZ = 0.0f;
            p->mpUnknown796->mUnknown8 = 0;
        }
        pActor->mUnknown18->mUnknown30 = -pFrame->mUnknown18;
        pFrame->mUnknown34 = 0.0f;
        pFrame->mUnknown38 = 0.0f;
        pFrame->mUnknown3C = 0.0f;
        if (p == pRef) {
            pRef->mMotion.mPos.mX += pFrame->mUnknown1C;
            pRef->mMotion.mPos.mY += pFrame->mUnknown20;
            pRef->mMotion.mPos.mZ += pFrame->mUnknown24;
            pRef->mMotion.mFacing += (int)(pFrame->mUnknown18 * 2670176.75f);
        } else {
            p->mMotion.mPos = pRef->mMotion.mPos;
            p->mMotion.mFacing = pRef->mMotion.mFacing;
        }
        spot.mX = p->mMotion.mPos.mX;
        spot.mY = p->mMotion.mPos.mY;
        spot.mZ = p->mMotion.mPos.mZ;
        pOut->mX = spot.mX;
        pOut->mY = spot.mY;
        pOut->mZ = spot.mZ;
        *pAngle = p->mMotion.mFacing;
        return 0;
    }
    AnmsGetStartSpot(pCharacter, pActor, pRef, &start, &angle);
    spot.mX = start.mX;
    spot.mY = start.mY;
    spot.mZ = start.mZ;
    if (frameIndex != 0) {
        AnmsSeqFirstPlayer_t *pFrame = (AnmsSeqFirstPlayer_t *)AnimSeqncrGetPlayerPtr(pActor, frameIndex);

        if (pActor->mUnknown8 & 0x10) {
            spot.mX = p->mMotion.mPos.mX;
            spot.mY = p->mMotion.mPos.mY;
            spot.mZ = p->mMotion.mPos.mZ;
        } else {
            pCharacter->mUnknown8 |= 0x20;
            if (pActor->mUnknown8 & 0x20) {
                MatPush();
                MatMakeUnit();
                MatTranslate(&start.mX);
                MatRotZ(AnmsGetPlayerFacing(pRef));
                spot.mX = pFrame->mUnknown24;
                spot.mY = pFrame->mUnknown1C;
                spot.mZ = pFrame->mUnknown20;
                MatTranslate(&spot.mX);
                angle = (int)(pFrame->mUnknown18 * 2670176.75f);
                MatRotZ(angle);
                MatGetPos(&spot.mX);
                MatGetRotByOrder(angles, 0);
                angle = angles[2];
                MatPop();
            } else {
                spot.mX = pFrame->mUnknown24;
                spot.mY = pFrame->mUnknown1C;
                spot.mZ = pFrame->mUnknown20;
                angle = (int)(pFrame->mUnknown18 * 2670176.75f);
            }
        }
    }
    pOut->mX = spot.mX;
    pOut->mY = spot.mY;
    pOut->mZ = spot.mZ;
    *pAngle = angle;
    return 0;
}

extern "C" int AnmsGetPlayerFacing(PlyrInfo_t *p)
{
    PlyrObj_t *pModel;
    Vec3_t offset;
    float matrix[4][4];
    Vec2_t delta;

    if (p->mUnknown9[0] == 8 || p->mUnknown9[0] == 1) {
        return p->mMotion.mFacing;
    }
    pModel = (PlyrObj_t *)p->mpUnknown4;
    MatPush();
    MatMulMatrices((float *)matrix, (float *)pModel->mUnknown908, (float *)pModel->mUnknown44.mUnknown52[13]);
    MatLoad((float *)matrix);
    MatGetPos((float *)&offset);
    MatPop();
    if (ScrmIsFieldFlipped() != 0) {
        offset.mX = -offset.mX;
        offset.mY = -offset.mY;
    }
    Vec2Sub(&delta, &p->mMotion.mPos, &offset);
    return MathArcTan2(delta.mY, delta.mX);
}

extern "C" AnmsSeqBank_t *AnmsGetScript(int a, int b)
{
    return _Anms_pState->mEntries[b].mpUnknown0->mpUnknown8[a];
}

extern "C" AnmsCharacter_t *AnmsGetScene(unsigned int index)
{
    AnmsState_t *pBlock = _Anms_pState;
    AnmsCharacter_t *pCharacter = 0;

    if (pBlock != 0 && index <= 3 && pBlock->mUnknown80.mCharacters[index].mUnknown0 != -1) {
        pCharacter = &pBlock->mUnknown80.mCharacters[index];
    }
    return pCharacter;
}

extern "C" void *AnmsGetSceneAttachments(unsigned int index)
{
    void *p = 0;

    if (index <= 3 && _Anms_pState->mUnknown80.mCharacters[index].mUnknown0 != -1) {
        p = _Anms_pState->mUnknown80.mCharacters[index].mUnknownEC;
    }
    return p;
}

extern "C" void AnmsSetContextValue(int index, short value, PlyrInfo_t *p)
{
    short *pValues = _Anms_pState->mUnknown80.mUnknownE40;

    pValues[index] = value;
}

extern "C" int AnmsGetContextValue(int index)
{
    short *pValues = _Anms_pState->mUnknown80.mUnknownE40;

    return pValues[index];
}

extern "C" int AnmsGetBallMode(void)
{
    return _Anms_pState->mUnknown80.mUnknownE4E;
}

extern "C" Ball_t *AnmsFindCastTag(AnmsSceneParams_t *pRequest, int id, AnmsSeqPlayer_t **ppFrame, unsigned char *pFound)
{
    AnmsSeqBank_t *pActor = AnmsGetScript(pRequest->mUnknown0, pRequest->mUnknown4);
    Ball_t *result = 0;
    int i;

    *pFound = 0;
    for (i = 0; i < pActor->mUnknown4; i++) {
        AnmsSeqPlayer_t *pFrame = AnimSeqncrGetPlayerPtr(pActor, i);

        if (pFrame->mUnknown20 == id) {
            result = pRequest->mUnknown74[i];
            *pFound = 1;
            if (ppFrame != 0) {
                *ppFrame = pFrame;
            }
            break;
        }
    }
    return result;
}

/* Handler 10 of the table PlyrAnimInstallFrontEndHandlers fills: on mode 0 starts the clip the
   player's frame names and flags its channel. */
extern "C" int AnmsCastClipHandler(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, void *pB, PlyrInfo_t *pC,
                           unsigned int mode)
{
    if (mode == 0) {
        AnmsCastClipState_t *pState = (AnmsCastClipState_t *)&pC->mUnknown336Block;
        unsigned char index = pC->mUnknown1008.mUnknown2;
        unsigned char anim = pC->mUnknown1011;
        AnmsSeqPlayer_t *pFrame = AnimSeqncrGetPlayerPtr(AnmsGetScript(pC->mUnknown1008.mUnknown0, pC->mUnknown1008.mUnknown1), index);
        AnimChannel_t *pChannels = (AnimChannel_t *)pB;

        pState->mChannel = AnimChanStartAnim((AnimHeader_t *)pA, pChannels,
                                       AnimFileGetSlotFromFileNum(pC->mpUnknown796->mUnknown2 | 0x4000, pFrame->mUnknown14), anim,
                                       key, pC, 1.0f);
        if (pFrame->mUnknown19 != 0) {
            pChannels[pState->mChannel].mUnknown7 |= 0x20;
        } else {
            pChannels[pState->mChannel].mUnknown7 |= 0x10;
        }
        if (pFrame->mUnknown16[2] != 0) {
            AnimChanSetMirrored(&pChannels[pState->mChannel], 1);
        } else {
            AnimChanSetMirrored(&pChannels[pState->mChannel], 0);
        }
    }
    return 0;
}

extern "C" int AnmsCelebGetScriptId(int index)
{
    return _Anms_aPostPlayScripts[index].mUnknown0;
}

extern "C" int AnmsBankGetEntryParam(int kind, int index)
{
    int result = 999;

    switch (kind) {
    case 0:
    case 1:
        break;
    case 3:
        result = _Anms_aPostPlayScripts[index].mUnknown4;
        break;
    case 4:
        result = _Anms_aPreGameScripts[index].mUnknown4;
        break;
    case 5:
        result = _Anms_aStoryScripts[index].mUnknown4;
        break;
    case 2:
        result = _Anms_aPostGameScripts[index].mUnknown4;
        break;
    }
    return result;
}

extern "C" int AnmsBankFindEntryParam(int kind, int value)
{
    int result = 999;
    unsigned int i;

    switch (kind) {
    case 2:
        break;
    case 3:
        for (i = 0; i < AnmsGetBankScriptCount(kind); i++) {
            if (_Anms_aPostPlayScripts[i].mUnknown0 == value) {
                result = _Anms_aPostPlayScripts[i].mUnknown4;
                break;
            }
        }
        break;
    case 4:
        for (i = 0; i < AnmsGetBankScriptCount(kind); i++) {
            if (_Anms_aPreGameScripts[i].mUnknown0 == value) {
                result = _Anms_aPreGameScripts[i].mUnknown4;
                break;
            }
        }
        break;
    case 5:
        for (i = 0; i < AnmsGetBankScriptCount(kind); i++) {
            if (_Anms_aStoryScripts[i].mUnknown0 == value) {
                result = _Anms_aStoryScripts[i].mUnknown4;
                break;
            }
        }
        break;
    }
    return result;
}

extern "C" int AnmsFindPoidPair(int key, int *pA, int *pB)
{
    int found = 0;
    int i;

    for (i = 0; i <= 12; i++) {
        if (_Anms_aPoidPairs[i].mUnknown0 == key) {
            found = 1;
            *pA = _Anms_aPoidPairs[i].mUnknown4;
            *pB = _Anms_aPoidPairs[i].mUnknown8;
            break;
        }
    }
    return found;
}

extern "C" int AnmsFindPlayerPair(int key, PlyrInfo_t **ppA, PlyrInfo_t **ppB)
{
    int a = 0x7FFF;
    int b = 0x7FFF;
    int found = AnmsFindPoidPair(key, &a, &b);

    if (found) {
        if (a != 0x7FFF) {
            *ppA = PlyrFindByPoid(a);
        } else {
            *ppA = 0;
        }
        if (b != 0x7FFF) {
            *ppB = PlyrFindByPoid(b);
        } else {
            *ppB = 0;
        }
    }
    return found;
}

extern "C" void AnmsCelebSetEnabled(unsigned short index, unsigned char value)
{
    _Anms_aPostPlayScripts[index].mUnknownC = value;
}

extern "C" void AnmsStopCastAnims(int handle)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(handle);

    if (pCharacter != 0) {
        unsigned short i = 0;
        AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

        for (; i < pActor->mUnknown4; i++) {
            PlyrInfo_t *p = pCharacter->mUnknown14[i];

            if (p->mIdBytes[3] == 1 || p->mIdBytes[3] == 3) {
                AnimChanStopByStateIndex((AnimHeader_t *)p->mUnknown1244, (AnimChannel_t *)(p->mUnknown1244 + 12), 10);
                PlyrOverlayAnimStopAll(p);
            }
        }
    }
}

extern "C" void AnimSeqDynSlotsReset(void)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        _AnimSeq_aDynSlots[i].mUnknown0 = -1;
        _AnimSeq_aDynSlots[i].mUnknown4 = 0;
    }
}

extern "C" void AnmsPauseUnblock(void)
{
    if (_Anms_bPauseBlocked) {
        PauseUnblock();
        _Anms_bPauseBlocked = 0;
    }
}

extern "C" void AnmsRestoreHudIcons(void)
{
    if (_Anms_bHudIconsHidden) {
        RouteArrowSetEnabled(1);
        PassIconObjSetEnabled(1);
        _Anms_bHudIconsHidden = 0;
    }
}

extern "C" int AnmsIsCastOverride(void)
{
    return _Anms_sCastOverride.mUnknown0;
}

extern "C" void AnmsLoadBank(int index)
{
    void *pData;

    _Anms_pState->mEntries[index].mUnknown10 = _Anms_aBankFiles[index].mUnknown1C;
    _Anms_pState->mEntries[index].mUnknown8 = _Anms_aBankFiles[index].mUnknown14;
    _Anms_pState->mEntries[index].mUnknownC = _Anms_aBankFiles[index].mUnknown18;
    pData = _Anms_pState->mpUnknown7C;
    _Anms_pState->mEntries[index].mpUnknown0 = (AnmsScriptTable_t *)ResLoad(pData, _Anms_aBankFiles[index].mUnknown14, 1);
    AnimSeqncrRelocateSeqFile((struct AnimSeqncrFile_t *)_Anms_pState->mEntries[index].mpUnknown0);
    _Anms_pState->mEntries[index].mUnknown4 = ResLoad(pData, _Anms_aBankFiles[index].mUnknown18, 1);
    AnimSeqncrRelocateTable((struct AnimSeqncrTable_t *)_Anms_pState->mEntries[index].mUnknown4);
}

extern "C" void AnmsUnloadBank(int index)
{
    void *pData = _Anms_pState->mpUnknown7C;

    ResUnLoad(pData, _Anms_pState->mEntries[index].mUnknown8);
    ResUnLoad(pData, _Anms_pState->mEntries[index].mUnknownC);
    _Anms_pState->mEntries[index].mUnknown8 = 0;
    _Anms_pState->mEntries[index].mUnknownC = 0;
    _Anms_pState->mEntries[index].mUnknown10 = 0;
    _Anms_pState->mEntries[index].mpUnknown0 = 0;
    _Anms_pState->mEntries[index].mUnknown4 = 0;
}

extern "C" int AnmsGetBankScriptCount(int index)
{
    AnmsScriptTable_t *pTable = _Anms_pState->mEntries[index].mpUnknown0;
    int count = 0;

    if (pTable != 0) {
        count = pTable->mUnknown4;
    }
    return count;
}

extern "C" int AnmsGetBankFileBase(int index)
{
    return _Anms_pState->mEntries[index].mUnknown10;
}

extern "C" int AnmsIsScenePaused(int index)
{
    AnmsCharacter_t *pCharacter = &_Anms_pState->mUnknown80.mCharacters[index];

    return pCharacter->mUnknown38C == 7;
}

extern "C" int AnmsIsOverlayBusy(void)
{
    return _Anms_bOverlayBusy;
}

extern "C" void AnmsPostOpcodeAudio(void)
{
    if (GamePlayGetMode() == 1) {
        AudmonEventPostArgs(108, 0, PreGameIntroGetSide(gPreGamePhase), 0, 0);
    } else if (GamePlayGetMode() == 7) {
        AudmonEventPostArgs(108, 0, GameEndGetSceneParity(), 0, 0);
    } else {
        AudmonEventPostId(129, 0, 0, 0, 0, 0);
    }
}

extern "C" float AnmsGetSceneRemaining(int index)
{
    float value = 0.0f;

    AnmsGetRemainingTime(index, &value);
    return value;
}

extern "C" unsigned int AnmsGetOutlineCount(void)
{
    return _Anms_iOutlineCount;
}

extern "C" Vec3_t *AnmsGetOutlinePoint(int index)
{
    return &_Anms_avOutline[index];
}

extern "C" int AnmsCelebRollChance(int kind)
{
    int result = 1;

    if ((MiniGameIsEnabled() != 0 && MiniGameGetCurrent()->mUnknown8[12] == 0) || ScrmGetWinner() != 2 || ChallengeIsActive() != 0) {
        result = 0;
    } else if (kind != 14) {
        if ((kind == 1 && ScrmGetPlayDown() != 4) || _Anms_aiCelebChance[kind] == 0) {
            result = 0;
        } else {
            result = _Anms_aiCelebChance[kind] > SyncRandGetRange(0, 100) + 1;
        }
    }
    return result;
}

extern "C" int AnmsGetLineupId(unsigned int a, unsigned int b)
{
    int result = -1;

    if (a <= 4 && b <= 4) {
        result = _Anms_aiLineupIds[a][b];
    }
    return result;
}

extern "C" void AnmsWaitSceneLoad(int index)
{
    AnmsCharacter_t *pCharacter = &_Anms_pState->mUnknown80.mCharacters[index];
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
    int id = AnmsGetBankFileBase(pCharacter->mUnknown4) + pActor->mUnknown2;
    int handle = AnimFileGetResFile();

    while (ResIsLoading((void *)handle, id) != 0) {
    }
}

extern "C" void AnmsSetForceNoCollision(unsigned char value)
{
    _Anms_bForceNoCollision = value;
}

extern "C" PlyrInfo_t *AnmsPreviewCastLead(unsigned short id)
{
    PlyrInfo_t *result = 0;

    if (AnmsFindFreeScene() != -1) {
        memset(&_Anms_sPreviewParams, 0, sizeof(_Anms_sPreviewParams));
        _Anms_sPreviewParams.mUnknown0 = id;
        _Anms_sPreviewParams.mUnknown4 = 3;
        if (AnmsCastScene(&_Anms_sPreviewParams, 1) && _Anms_sPreviewParams.mUnknown14[0]->mIdBytes[3] == 1) {
            result = _Anms_sPreviewParams.mUnknown14[0];
        }
    }
    return result;
}

extern "C" int AnmsCelebCondCallback(unsigned int index, int operand, int value, unsigned short *pRow)
{
    short kind = AnmsCelebGetScriptId(*pRow);
    unsigned char result = 0;
    PlyrInfo_t *p;

    switch (index) {
    case 2:
        p = AnmsPreviewCastLead(kind);
        if (p != 0 && operand != 0) {
            int team;

            if (operand == 1) {
                team = ScrmGetSnapOffense();
            } else {
                team = ScrmGetSnapDefense();
            }
            result = p->mIdBytes[2] == team;
        } else {
            result = 1;
        }
        break;
    case 3:
        result = (short)SyncRandGetRange(0, 100) < operand;
        break;
    case 4:
        if (operand != 0) {
            p = AnmsPreviewCastLead(kind);
            if (p != 0) {
                result = operand == p->mUnknown2918;
            }
        } else {
            result = 1;
        }
        break;
    case 5:
        p = AnmsPreviewCastLead(kind);
        if (p != 0 && operand != 0) {
            result = p->mUnknown2919 == operand;
        } else {
            result = 1;
        }
        break;
    }
    return result;
}

extern "C" int AnmsGetPlayKind(ScrmPlayResult_t *p)
{
    int result = 0;

    PlayBookGetPlay(ScrmGetSnapOffense());
    if (p->mUnknown18 & 0x8000) {
        result = 1;
    }
    if (ScrmGetPlayDown() == 6) {
        result = 2;
    }
    return result;
}

extern "C" int AnmsGetPlayYards(ScrmPlayResult_t *p)
{
    FieldPoint_t spot;
    float y;
    short yards;

    spot = ScrmGetPlayStartSpot();
    y = p->mUnknown08.mY;

    if (ScrmGetOffenseTeam() != ScrmGetSnapOffense()) {
        spot.mY = -spot.mY;
    }
    if (p->mUnknown1D == 0) {
        yards = (int)(y - spot.mY);
    } else {
        yards = (int)(ScrmGetGoalLineY() - spot.mY);
    }
    if (p->mUnknown1D != 0 && yards < 0) {
        yards = 0;
    }
    return yards;
}

/* Situation kind of p, from its +0x1D state and, for state 0, its flags,
   AnmsGetContextValue(1) and the yards AnmsGetPlayYards gives; 14 when nothing applies. */
extern "C" int AnmsGetPlayOutcome(ScrmPlayResult_t *p)
{
    int kind = 14;

    if (p->mUnknown1D != 0) {
        switch (p->mUnknown1D) {
        case 6:
        case 9:
            kind = 2;
            break;
        case 2:
            kind = 11;
            break;
        case -2:
            kind = 8;
            break;
        case 3:
        case -3:
            kind = 3;
            break;
        }
    } else if (AnmsGetPlayKind(p) == 2) {
        kind = 12;
    } else if (p->mUnknown18 & 0x800) {
        kind = 4;
    } else {
        kind = AnmsGetContextValue(1);
        switch (kind) {
        case 6:
        case 7:
        case 9:
        case 10:
            break;
        case 3:
            if (ScrmGetSnapOffense() == ScrmGetOffenseTeam()) {
                kind = 14;
            }
            break;
        case 5:
            if (!(p->mUnknown18 & 0x10000)) {
                break;
            }
            /* fall through */
        default:
            if (p->mUnknown18 & 0x40) {
                kind = 14;
                if (ScrmGetSnapOffense() == ScrmGetOffenseTeam()) {
                    kind = 1;
                }
            } else {
                float yards = AnmsGetPlayYards(p);

                if (yards > 0.0f) {
                    kind = 0;
                } else if (yards < 0.0f) {
                    kind = 13;
                }
            }
            break;
        }
    }
    return kind;
}

extern "C" void AnmsBuildCondKeys(short *pValues, ScrmPlayResult_t *p)
{
    pValues[0] = AnmsGetPlayKind(p);
    pValues[1] = AnmsGetPlayOutcome(p);
}

extern "C" unsigned int AnmsFindCelebRows(short *pValues, ScrmPlayResult_t *p, CondTable_t *pTable, unsigned short **ppOut, unsigned int max)
{
    AnmsBuildCondKeys(pValues, p);
    return CondTableFindRows(pTable, pValues, ppOut, max, AnmsCelebCondCallback);
}

extern "C" int AnmsCondRowGetId(CondTable_t *pTable, int index)
{
    unsigned short *pRow = (unsigned short *)((char *)pTable + pTable->mUnknown4);
    int result = -1;

    pRow += index * (pTable->mUnknownC + pTable->mUnknown10);
    AnmsCondCell_t *pCell = (AnmsCondCell_t *)(pRow + pTable->mUnknownC);
    if (pCell->mValue > 0) {
        result = pRow[0];
    }
    return result;
}

extern "C" void AnmsResetContext(AnmsContext_t *p)
{
    memset(p, 0, sizeof(AnmsContext_t));
    _Anms_pPlayResult = 0;
    p->mUnknown2 = sizeof(AnmsContext_t);
}

extern "C" void AnmsSetPlayResult(ScrmPlayResult_t *value)
{
    _Anms_pPlayResult = value;
}

extern "C" void AnmsQueueEntryReset(AnmsQueueEntry_t *p)
{
    p->mpUnknown0 = 0;
    p->mUnknown8 = -1;
    p->mpUnknown4 = 0;
    p->mUnknownC = 0;
    p->mUnknown10 = 0;
    {
        Vec3_t *pV = &p->mUnknown14;

        pV->mX = pV->mY = pV->mZ = 0.0f;
    }
    p->mUnknown24 = 0;
}

extern "C" void AnmsQueueResetEntries(AnmsQueueEntry_t *p, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        AnmsQueueEntryReset(&p[i]);
    }
}

/* Starts the 'anmm' entry's request for the players its two refs name
   (flag 4 adds 8, flag 8 adds 1 to the request flags) and stores the
   handle; flag 1 then turns the first player to the entry's angle in
   degrees, flag 2 moves it to the entry's spot. Returns whether a handle
   was granted. */

extern "C" int AnimSeqQueueEntryStart(AnmsQueueEntry_t *p)
{
    // FAKEMATCH: the two scene players are kept in one two-element local array (a register pair: its halves get
    // consecutive registers and the copy of the first survives cse); two plain locals give 91.70%. Searched form.
    PlyrInfo_t *players[2];
    AnmsSceneParams_t request;

    players[0] = PlyrRefGetPlayer((int *)&p->mpUnknown0);
    players[1] = PlyrRefGetPlayer((int *)&p->mpUnknown4);
    request.mUnknown0 = p->mUnknown8;
    request.mUnknown8 = 4;
    request.mUnknown14[0] = players[0];
    request.mUnknown14[1] = players[1];
    request.mUnknownD4 = 0;
    if (p->mUnknownC & 4) {
        request.mUnknown8 = 12;
    }
    if (p->mUnknownC & 8) {
        request.mUnknown8 |= 1;
    }
    p->mUnknown8 = AnmsRequestScene(&request);
    if (p->mUnknownC & 1) {
        int angle = (int)((float)p->mUnknown10 * 46603.38f);

        players[0]->mMotion.mFacing = angle;
        players[0]->mpUnknown796->mUnknown8 = angle;
        players[0]->mMotion.mUnknown28 = 0.0f;
        players[0]->mUnknown512.mUnknown14 = 0;
    }
    if (p->mUnknownC & 2) {
        Vec3_t *pPos = &players[0]->mMotion.mPos;

        pPos->mX = p->mUnknown14.mX;
        pPos->mY = p->mUnknown14.mY;
        players[0]->mMotion.mUnknown28 = 0.0f;
        players[0]->mUnknown512.mUnknown14 = 0;
    }
    return p->mUnknown8 != -1;
}

extern "C" int AnmsQueueEntryUpdate(AnmsQueueEntry_t *p)
{
    return AnmsUpdateScene(p->mUnknown8);
}

extern "C" void AnmsQueueEntryEnd(AnmsQueueEntry_t *p)
{
    AnmsEndScene(p->mUnknown8);
    p->mUnknown8 = -1;
}

extern "C" void AnmsQueueFlush(void)
{
    AnmsQueueEntry_t *p;
    int count;
    int i;

retry:
    p = _Anms_pQueue;
    count = 0;
    for (i = 0; i < 10; i++) {
        switch (p->mUnknown24) {
        case 0:
            break;
        case 2:
            p->mUnknown24 = 3;
        case 1:
        case 3:
        case 4:
            count++;
            break;
        }
        p++;
    }
    if (count != 0) {
        AnmsQueueUpdate();
    }
    if (count > 0) {
        goto retry;
    }
}

extern "C" void AnmsSysInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_Anms_pQueue, 10 * sizeof(AnmsQueueEntry_t), 0, 0x616E6D6D);

    AnmsQueueResetEntries((AnmsQueueEntry_t *)SyncStateGetData(pHandle), 10);
    SyncStateCommit(pHandle);
    AnmsInit();
}

extern "C" void AnmsQueueUpdate(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        AnmsQueueEntry_t *p = &_Anms_pQueue[i];

        switch (p->mUnknown24) {
        case 0:
            break;
        case 1:
            if (AnimSeqQueueEntryStart(p) == 1) {
                p->mUnknown24 = 2;
            } else {
                p->mUnknown24 = 4;
            }
            break;
        case 2:
            if (AnmsQueueEntryUpdate(p) == 0) {
                p->mUnknown24 = 3;
            }
            break;
        case 3:
            AnmsQueueEntryEnd(p);
            p->mUnknown24 = 4;
            break;
        case 4:
            if (p->mpCallback20 != 0) {
                if (p->mpUnknown0 != 0) {
                    p->mpCallback20(p->mpUnknown0);
                }
                if (p->mpUnknown4 != 0) {
                    p->mpCallback20(p->mpUnknown4);
                }
            }
            AnmsQueueEntryReset(p);
            p->mUnknown24 = 0;
            break;
        }
    }
}

extern "C" void AnmsSysShutdown(void)
{
    if (_Anms_pQueue != 0) {
        AnmsQueueFlush();
        AnmsPauseUnblock();
        AnmsQueueResetEntries(_Anms_pQueue, 10);
    }
    AnmsReset();
}

extern "C" int AnmsIsFixedCastTag(unsigned int id)
{
    switch (id) {
    case 0x544D4B30:
    case 0x544D4B31:
    case 0x544D4B32:
    case 0x544D4B33:
    case 0x544D4B34:
    case 0x544D4B35:
    case 0x544D4B36:
    case 0x544D4B37:
    case 0x544D4B38:
    case 0x544D4B39:
    case 0x544D4F30:
    case 0x544D4F31:
    case 0x544D4F32:
    case 0x544D4F33:
    case 0x544D4F34:
    case 0x544D4F35:
    case 0x544D4F36:
    case 0x544D4F37:
    case 0x544D4F38:
    case 0x544D4F39:
        return 0;
    }
    return 1;
}

extern "C" int AnmsCastPickNearest(int key, AnmsSceneParams_t *pRequest, AnmsSeqBank_t *pActor, PlyrInfo_t *pObject,
                           float range)
{
    int result = 1;
    unsigned int i;

    for (i = 1; i < pActor->mUnknown4; i++) {
        AnmsSeqPlayer_t *pFrame = AnimSeqncrGetPlayerPtr(pActor, i);

        if (AnmsIsFixedCastTag(pFrame->mUnknown0) == key && pRequest->mUnknown14[i] == 0) {
            PlyrInfo_t *pCandidates[24];
            unsigned short count;
            Vec2_t target;
            Vec2_t delta;
            PlyrInfo_t *pBest = 0;
            float best = range;
            unsigned short j;
            int found;

            target.mX = pObject->mMotion.mPos.mX + pFrame->mUnknown28;
            target.mY = pObject->mMotion.mPos.mY + pFrame->mUnknown32;
            found = AnimSeqListRoleCandidates(pActor, i, pObject, pCandidates, &count);
            for (j = 0; j < count; j++) {
                PlyrInfo_t *p = pCandidates[j];

                if (AnmsIsPlayerTaken(p, pRequest, pActor->mUnknown4) == 0) {
                    float distance;

                    Vec2Sub(&delta, &p->mMotion.mPos, &target);
                    distance = Vec2Magnitude(&delta);
                    if (distance < range) {
                        if (pBest == 0) {
                            pBest = p;
                            best = distance;
                        } else if (found && distance < best) {
                            pBest = p;
                            best = distance;
                        }
                        if (!found) {
                            pRequest->mUnknown8 |= 0x10;
                        }
                    }
                }
            }
            pRequest->mUnknown14[i] = pBest;
            if (pBest == 0) {
                result = 0;
                break;
            }
        }
        if (pRequest->mUnknown14[i] != 0) {
            pFrame->mUnknown42 = pRequest->mUnknown14[i]->mpUnknown796->mUnknown2;
        }
    }
    return result;
}

extern "C" int AnmsIsPlayerTaken(PlyrInfo_t *p, AnmsSceneParams_t *pRequest, unsigned int count)
{
    int result = 0;
    unsigned short i;

    if (p->mIdBytes[3] == 1) {
        result = p->mpState->mId == 50;
    }
    if (result == 0) {
        for (i = 0; i < count; i++) {
            if (pRequest->mUnknown14[i] == p) {
                result = 1;
                break;
            }
        }
    }
    return result;
}

extern "C" void AnmsGetReplayEventPlayer(int id, PlyrInfo_t **ppObject, unsigned short *pFound)
{
    int found = 0;

    if (ReplayEventExists(gpReplay, id) != 0) {
        PlyrInfo_t *p = ReplayEventGetObject(gpReplay, id);

        if (p->mUnknown9[2] != 0) {
            *ppObject = p;
            found = 1;
        }
    }
    *pFound = found;
}

extern "C" void AnmsGetPlayersByRole(unsigned int position, PlyrInfo_t **ppOut, unsigned short *pCount)
{
    unsigned char count = 0;
    int team = ScrmGetSnapOffense();
    int *pSlots;

    switch (position) {
    case 0x51425F5F: /* 'QB__' */
        pSlots = _Anms_aQbSlots;
        team = ScrmGetSnapOffense();
        break;
    case 0x48425F5F: /* 'HB__' */
        pSlots = _Anms_aHbSlots;
        team = ScrmGetSnapOffense();
        break;
    case 0x46425F5F: /* 'FB__' */
        pSlots = _Anms_aFbSlots;
        team = ScrmGetSnapOffense();
        break;
    case 0x54455F5F: /* 'TE__' */
        pSlots = _Anms_aTeSlots;
        team = ScrmGetSnapOffense();
        break;
    case 0x57525F5F: /* 'WR__' */
        pSlots = _Anms_aWrSlots;
        team = ScrmGetSnapOffense();
        break;
    case 0x4B5F5F5F: /* 'K___' */
        pSlots = _Anms_aKSlots;
        team = ScrmGetSnapOffense();
        break;
    case 0x505F5F5F: /* 'P___' */
        pSlots = _Anms_aPSlots;
        team = ScrmGetSnapOffense();
        break;
    case 0x4F4C5F5F: /* 'OL__' */
        pSlots = _Anms_aiOLineSlots;
        team = ScrmGetSnapOffense();
        break;
    case 0x444C5F5F: /* 'DL__' */
        pSlots = _Anms_aiDLineSlots;
        team = ScrmGetSnapDefense();
        break;
    case 0x4C425F5F: /* 'LB__' */
        pSlots = _Anms_aiLinebackerSlots;
        team = ScrmGetSnapDefense();
        break;
    case 0x44425F5F: /* 'DB__' */
        pSlots = _Anms_aiDBackSlots;
        team = ScrmGetSnapDefense();
        break;
    case 0x53535F5F: /* 'SS__' */
        pSlots = _Anms_aSsSlots;
        team = ScrmGetSnapDefense();
        break;
    default:
        pSlots = 0;
        break;
    }
    if (pSlots != 0) {
        unsigned short i;

        for (i = 0; pSlots[i] != -1; i++) {
            PlyrInfo_t *p;

            do {
                p = PlyrFindByRole(team, pSlots[i], count);
                if (p != 0 && p->mUnknown9[2] != 0) {
                    ppOut[count++] = p;
                }
            } while (p != 0);
        }
    }
    *pCount = count;
}

extern "C" int AnimSeqListRoleCandidates(AnmsSeqBank_t *pActor, unsigned short index, PlyrInfo_t *pObject,
                           PlyrInfo_t **ppOut, unsigned short *pCount)
{
    unsigned short count = 0;
    int result;
    AnmsSeqPlayer_t *pFrame;
    unsigned short i;

    memset(ppOut, 0, 24 * sizeof(PlyrInfo_t *));
    result = 1;
    pFrame = AnimSeqncrGetPlayerPtr(pActor, index);
    switch (pFrame->mUnknown0) {
    case 0x42414C43: /* 'BALC' */
    case 0x46524543: /* 'FREC' */ {
        PlyrInfo_t *pCarrier = BallGetCurrentHolder();

        ppOut[0] = pCarrier;
        if (pCarrier != 0) {
            if (pCarrier->mIdBytes[3] != 1) {
                ppOut[0] = 0;
                count = 0;
                goto check;
            }
        } else {
            i = AnmsGetContextValue(6);
            if (i != 0xFF) {
                ppOut[0] = PlyrGet(i >> 8, i & 0xFF);
            } else {
                ppOut[0] = pCarrier;
            }
            if (ppOut[0] == 0) {
                goto check;
            }
        }
        count = 1;
    check:
        if (ppOut[0] != 0 && ppOut[0]->mUnknown9[0] != 8 && ppOut[0]->mUnknown9[0] != 1) {
            ppOut[0] = 0;
            count = 0;
        }
        break;
    }
    case 0x51425F5F: /* 'QB__' */
    case 0x48425F5F: /* 'HB__' */
    case 0x46425F5F: /* 'FB__' */
    case 0x54455F5F: /* 'TE__' */
    case 0x57525F5F: /* 'WR__' */
    case 0x4B5F5F5F: /* 'K___' */
    case 0x505F5F5F: /* 'P___' */
    case 0x4F4C5F5F: /* 'OL__' */
    case 0x444C5F5F: /* 'DL__' */
    case 0x4C425F5F: /* 'LB__' */
    case 0x44425F5F: /* 'DB__' */
    case 0x53535F5F: /* 'SS__' */
        AnmsGetPlayersByRole(pFrame->mUnknown0, ppOut, &count);
        break;
    case 0x544D4B30: /* 'TMK0' */
    case 0x544D4B31:
    case 0x544D4B32:
    case 0x544D4B33:
    case 0x544D4B34:
    case 0x544D4B35:
    case 0x544D4B36:
    case 0x544D4B37:
    case 0x544D4B38:
    case 0x544D4B39: /* 'TMK9' */
        if (pObject != 0) {
            unsigned int total = ScrmGetActivePlayerCount(pObject->mIdBytes[2]);

            for (i = 0; i < total; i++) {
                ppOut[count++] = PlyrGet(pObject->mIdBytes[2], i);
            }
        }
        break;
    case 0x544D4B53: /* 'TMKS' */
        if (pObject != 0) {
            unsigned int total = ScrmGetActivePlayerCount(pObject->mIdBytes[2]);

            for (i = 0; i < total; i++) {
                ppOut[count++] = PlyrGet(pObject->mIdBytes[2], i);
            }
            for (i = 0; i < count; i++) {
                unsigned int j;

                for (j = 0; j < count - i - 1; j++) {
                    PlyrInfo_t *pA = ppOut[j];
                    PlyrInfo_t *pB = ppOut[j + 1];

                    if (fabsf(pA->mUnknown768 - pObject->mUnknown768) > fabsf(pB->mUnknown768 - pObject->mUnknown768)) {
                        ppOut[j] = pB;
                        ppOut[j + 1] = pA;
                    }
                }
            }
            result = 0;
        }
        break;
    case 0x50454E43: /* 'PENC' */
        if (PenaltyCallGetCount()) {
            ppOut[0] = PenaltyCallGetPlayer(0);
            count = 1;
        }
        break;
    case 0x544D4F30: /* 'TMO0' */
    case 0x544D4F31:
    case 0x544D4F32:
    case 0x544D4F33:
    case 0x544D4F34:
    case 0x544D4F35:
    case 0x544D4F36:
    case 0x544D4F37:
    case 0x544D4F38:
    case 0x544D4F39: /* 'TMO9' */
        if (pObject != 0) {
            unsigned int total = ScrmGetActivePlayerCount(pObject->mIdBytes[2] ^ 1);

            for (i = 0; i < total; i++) {
                ppOut[count++] = PlyrGet(pObject->mIdBytes[2] ^ 1, i);
            }
        }
        break;
    case 0x544D4F53: /* 'TMOS' */
        if (pObject != 0) {
            unsigned int total = ScrmGetActivePlayerCount(pObject->mIdBytes[2] ^ 1);

            for (i = 0; i < total; i++) {
                ppOut[count++] = PlyrGet(pObject->mIdBytes[2] ^ 1, i);
            }
            for (i = 0; i < count; i++) {
                unsigned int j;

                for (j = 0; j < count - i - 1; j++) {
                    PlyrInfo_t *pA = ppOut[j];
                    PlyrInfo_t *pB = ppOut[j + 1];

                    if (fabsf(pA->mUnknown768 - pObject->mUnknown768) > fabsf(pB->mUnknown768 - pObject->mUnknown768)) {
                        ppOut[j] = pB;
                        ppOut[j + 1] = pA;
                    }
                }
            }
            result = 0;
        }
        break;
    case 0x52454632: /* 'REF2' */
    case 0x52454633: /* 'REF3' */
    case 0x52454653: /* 'REFS' */
    case 0x5441434B: /* 'TACK' */
        AnmsGetReplayEventPlayer(7, ppOut, &count);
        break;
    case 0x544E4F52: /* 'TNOR' */
        if (ReplayEventExists(gpReplay, 4) && ScrmGetSnapOffense() != ScrmGetOffenseTeam()) {
            AnmsGetReplayEventPlayer(4, ppOut, &count);
        } else {
            if (ReplayEventExists(gpReplay, 7)) {
                AnmsGetReplayEventPlayer(7, ppOut, &count);
            } else if (ReplayEventExists(gpReplay, 38)) {
                AnmsGetReplayEventPlayer(38, ppOut, &count);
            } else {
                AnmsGetReplayEventPlayer(5, ppOut, &count);
            }
            if (count != 0) {
                int team = ppOut[0]->mIdBytes[2];

                if (team == ScrmGetSnapOffense()) {
                    ppOut[0] = 0;
                    count = 0;
                }
            }
        }
        break;
    case 0x5341434B: /* 'SACK' */
        AnmsGetReplayEventPlayer(22, ppOut, &count);
        break;
    case 0x43415443: /* 'CATC' */
        AnmsGetReplayEventPlayer(3, ppOut, &count);
        break;
    case 0x494E545F: /* 'INT_' */
        AnmsGetReplayEventPlayer(4, ppOut, &count);
        break;
    case 0x50415353: /* 'PASS' */
        AnmsGetReplayEventPlayer(18, ppOut, &count);
        break;
    case 0x46554D42: /* 'FUMB' */
        AnmsGetReplayEventPlayer(8, ppOut, &count);
        break;
    case 0x50444546: /* 'PDEF' */
        if (ReplayEventExists(gpReplay, 38)) {
            AnmsGetReplayEventPlayer(38, ppOut, &count);
        } else {
            AnmsGetReplayEventPlayer(5, ppOut, &count);
        }
        break;
    case 0x49524543: /* 'IREC' */
        AnmsGetReplayEventPlayer(17, ppOut, &count);
        break;
    case 0x50503031: /* 'PP01' */
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[0];
        break;
    case 0x50503032:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[1];
        break;
    case 0x50503033:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[2];
        break;
    case 0x50503034:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[3];
        break;
    case 0x50503035:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[4];
        break;
    case 0x50503036:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[5];
        break;
    case 0x50503037:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[6];
        break;
    case 0x50503038:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[7];
        break;
    case 0x50503039:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[8];
        break;
    case 0x50503130: /* 'PP10' */
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[9];
        break;
    case 0x50503131:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[10];
        break;
    case 0x50503132:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[11];
        break;
    case 0x50503133:
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[12];
        break;
    case 0x50503134: /* 'PP14' */
        ppOut[count++] = (PlyrInfo_t *)_Anms_aiPinnedPlayers[13];
        break;
    case 0x43483031: /* 'CH01' */
    case 0x43483032:
    case 0x43483033:
    case 0x43483034:
    case 0x43483035:
    case 0x43483036:
    case 0x43483037:
    case 0x43483038:
    case 0x43483039: /* 'CH09' */
    case 0x434D3031: /* 'CM01' */
    case 0x434D3032: /* 'CM02' */
    case 0x4C434F41: /* 'LCOA' */
    case 0x494E4A5F: /* 'INJ_' */
    case 0x57434F41: /* 'WCOA' */
    // FAKEMATCH: placeholder tags. The dispatch tree needs seven more break-only cases, one between
    // each of CH09/CM01, CM02/DB__, DB__/DL__, HB__/INJ_, IREC/K___, LCOA/OL__ and TNOR/WCOA (their
    // compares are deleted, only balance_case_nodes counts them); the real tag values are not recoverable.
    case 0x43524F57: /* 'CROW' */
    case 0x43484552: /* 'CHER' */
    case 0x44455F5F: /* 'DE__' */
    case 0x484C5F5F: /* 'HL__' */
    case 0x4A554447: /* 'JUDG' */
    case 0x4C4A5F5F: /* 'LJ__' */
    case 0x554D505F: /* 'UMP_' */
        break;
    }
    *pCount = count;
    return result;
}

extern "C" int AnmsIsPlayerReady(PlyrInfo_t *p)
{
    int result = 1;

    if (p->mIdBytes[3] == 1) {
        switch (p->mpState->mId) {
        case 10:
        case 11:
        case 12:
        case 16:
        case 17:
            result = 0;
            break;
        }
    }
    return result;
}

extern "C" void AnmsClearPinnedPlayers(void)
{
    memset(_Anms_aiPinnedPlayers, 0, sizeof(_Anms_aiPinnedPlayers));
}

extern "C" void AnmsSetPinnedPlayer(int index, int value)
{
    _Anms_aiPinnedPlayers[index] = value;
}

extern "C" int AnmsGetPinnedPlayer(int index)
{
    return _Anms_aiPinnedPlayers[index];
}

/* Picks and checks the first player for request: the held one, or else the
   first one AnimSeqListRoleCandidates lists for the actor. When flag is set and the
   request has a 'BALL' frame, a new pick is dropped unless BallFindHeldBy (on
   the player) or AnmsIsCastOverride holds. Unless request flag 0x40 is set, a new
   pick is also dropped when GamePlayGetMode returns 4 and it is a kind 1 player
   whose x is past +/-ScrmGetSidelineX with MathAngleDiff of its facing against 0
   or 0x800000 under 0x400000, or when the frame has a nonzero offset and
   the player is at least range (30, or 100000 with flag 4 or AnmsIsCastOverride)
   from the frame's 2-D offset. The pick is stored back in the request. A
   kept player passes its record's +2 halfword to the frame, loses object
   flag 0x40000 when BallsExist is 0 and it is kind 3, and runs the
   AnmsCastPickNearest pass with key 1, then the pass with key 0 only if the first
   succeeds. */
extern "C" int AnmsCastScene(AnmsSceneParams_t *pRequest, int flag)
{
    int result = 0;
    float range;
    AnmsSeqBank_t *pActor;
    AnmsSeqFirstPlayer_t *pFrame;
    PlyrInfo_t *pHeld;
    PlyrInfo_t *p;

    if (pRequest->mUnknown8 & 4) {
        range = 100000.0f;
    } else {
        range = 30.0f;
    }
    if (AnmsIsCastOverride() != 0) {
        range = 100000.0f;
    }
    pActor = AnmsGetScript(pRequest->mUnknown0, pRequest->mUnknown4);
    pFrame = AnimSeqncrGetFirstPlayerPtr(pActor);
    pHeld = pRequest->mUnknown14[0];
    if (pHeld == 0) {
        PlyrInfo_t *list[24];
        unsigned short count;
        unsigned char found;

        AnimSeqListRoleCandidates(pActor, 0, 0, list, &count);
        p = list[0];
        if (p != 0) {
            found = 0;
            if (flag != 0) {
                AnmsFindCastTag(pRequest, 0x42414C4C /* 'BALL' */, 0, &found);
            }
            if (found == 0 || BallFindHeldBy(p) != 0 || AnmsIsCastOverride() != 0) {
                if (!(pRequest->mUnknown8 & 0x40) && GamePlayGetMode() == 4 && p != 0 && p->mIdBytes[3] == 1) {
                    if ((p->mMotion.mPos.mX > ScrmGetSidelineX() && MathAngleDiff(p->mMotion.mFacing, 0) < 0x400000) ||
                        (p->mMotion.mPos.mX < -ScrmGetSidelineX() && MathAngleDiff(p->mMotion.mFacing, 0x800000) < 0x400000)) {
                        p = 0;
                    }
                }
                if (p != 0 && (pFrame->mUnknown1C != 0.0f || pFrame->mUnknown20 != 0.0f || pFrame->mUnknown24 != 0.0f)) {
                    float delta[2];
                    float spot[2];
                    float distance;

                    spot[0] = pFrame->mUnknown24;
                    spot[1] = pFrame->mUnknown1C;
                    Vec2Sub(delta, &p->mMotion.mPos, spot);
                    distance = Vec2Magnitude(delta);
                    if (!(pRequest->mUnknown8 & 0x40) && distance >= range) {
                        p = 0;
                    }
                }
            } else {
                p = 0;
            }
        }
        pRequest->mUnknown14[0] = p;
    } else {
        p = pHeld;
    }
    if (p != 0) {
        pFrame->mUnknown2A = p->mpUnknown796->mUnknown2;
        if (BallsExist() == 0 && p->mIdBytes[3] == 3) {
            p->mFlags &= ~0x40000;
        }
        result = AnmsCastPickNearest(1, pRequest, pActor, p, range);
        if (result != 0) {
            result = AnmsCastPickNearest(0, pRequest, pActor, p, range);
        }
    }
    return result;
}

extern "C" int AnmsIsCastReady(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    int result = 1;
    int i;
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);

    for (i = 0; i < pActor->mUnknown4; i++) {
        if (AnmsIsPlayerReady(pCharacter->mUnknown14[i]) == 0) {
            result = 0;
            break;
        }
    }
    return result;
}

extern "C" int AnmsIsCameraReady(int index)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(index);
    int result = 1;

    AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
    if (pCharacter->mUnknownE0.mUnknown0 == 0 && FELoopIsMainFEActive() == 0 && GamePlayGetMode() == 4) {
        result = CelebrationBlocksIsReplayRunning() == 0;
    }
    return result;
}

extern "C" PlyrInfo_t *AnmsGetSceneFirstPlayer(AnmsCharacter_t *pCharacter)
{
    return pCharacter->mUnknown14[0];
}

extern "C" PlyrInfo_t *AnmsGetSceneSecondPlayer(AnmsCharacter_t *pCharacter)
{
    PlyrInfo_t *p = 0;

    if (AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4)->mUnknown4 > 1) {
        p = pCharacter->mUnknown14[1];
    }
    return p;
}

extern "C" int AnmsGetPinnedTagIndex(unsigned int id)
{
    int result = 0;

    switch (id) {
    case 0x50503031:
        result = 0;
        break;
    case 0x50503032:
        result = 1;
        break;
    case 0x50503033:
        result = 2;
        break;
    case 0x50503034:
        result = 3;
        break;
    case 0x50503035:
        result = 4;
        break;
    case 0x50503036:
        result = 5;
        break;
    case 0x50503037:
        result = 6;
        break;
    case 0x50503038:
        result = 7;
        break;
    case 0x50503039:
        result = 8;
        break;
    case 0x50503130:
        result = 9;
        break;
    case 0x50503131:
        result = 10;
        break;
    case 0x50503132:
        result = 11;
        break;
    case 0x50503133:
        result = 12;
        break;
    case 0x50503134:
        result = 13;
        break;
    }
    return result;
}
