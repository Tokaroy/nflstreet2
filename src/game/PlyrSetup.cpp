// PlyrSetup.cpp: player setup for a game: cheats, saving and restoring ratings,
// animation handlers, database records and team models.


extern "C" void CheatApplySettings(PlyrDbRatings_t *p)
{
    if (CheatFlagsIsSet(0x28) != 0) {
        p->mUnknown10 = 0xFF;
    }
    if (CheatFlagsIsSet(0x29) != 0) {
        p->mUnknownC = 0xFF;
    }
    if (CheatFlagsIsSet(0x2A) != 0) {
        p->mUnknown14 = 0xFF;
    }
    if (CheatFlagsIsSet(0x2B) != 0) {
        p->mUnknown0 = p->mUnknown4 = 0;
    }
}

extern "C" void PlyrWriteRatings(BitStream_t *pStream)
{
    for (unsigned char team = 0; team <= 1; team++) {
        for (unsigned char index = 0; index <= 6; index++) {
            short *pRatings = PlyrGet(team, index)->mRatings;
            WriteBitStream(pStream, pRatings[0], 16);
            WriteBitStream(pStream, pRatings[1], 16);
            WriteBitStream(pStream, pRatings[2], 16);
            WriteBitStream(pStream, pRatings[3], 16);
            WriteBitStream(pStream, pRatings[4], 16);
            WriteBitStream(pStream, pRatings[5], 16);
            WriteBitStream(pStream, pRatings[6], 16);
            WriteBitStream(pStream, pRatings[7], 16);
            WriteBitStream(pStream, pRatings[8], 16);
            WriteBitStream(pStream, pRatings[9], 16);
        }
    }
}

extern "C" void PlyrReadRatings(BitStream_t *pStream0, BitStream_t *pStream1,
                            BitStream_t *pStream2, BitStream_t *pStream3, float t)
{
    for (unsigned char team = 0; team <= 1; team++) {
        for (unsigned char index = 0; index <= 6; index++) {
            short *pRatings = PlyrGet(team, index)->mRatings;
            pRatings[0] = ReadBitStream(pStream1, 16);
            pRatings[1] = ReadBitStream(pStream1, 16);
            pRatings[2] = ReadBitStream(pStream1, 16);
            pRatings[3] = ReadBitStream(pStream1, 16);
            pRatings[4] = ReadBitStream(pStream1, 16);
            pRatings[5] = ReadBitStream(pStream1, 16);
            pRatings[6] = ReadBitStream(pStream1, 16);
            pRatings[7] = ReadBitStream(pStream1, 16);
            pRatings[8] = ReadBitStream(pStream1, 16);
            pRatings[9] = ReadBitStream(pStream1, 16);
            for (unsigned char i = 0; i <= 9; i++) {
                if (pStream2) ReadBitStream(pStream2, 16);
                if (pStream3) ReadBitStream(pStream3, 16);
                if (pStream0) ReadBitStream(pStream0, 16);
            }
        }
    }
}

static inline short _RatingMin(short a, short b)
{
    return a > b ? b : a;
}

extern "C" void PlyrAdjustRatings(short *pRatings, int team, int index, float *pOut)
{
    unsigned short id = *(unsigned short *)((char *)pOut + 8);
    unsigned short bonuses[10];
    float scale = 1.0f;

    PlayerLookGetBonuses(team, id, bonuses);
    for (unsigned int i = 0; i <= 9; i++) {
        short value = pRatings[i];

        short clamped;

        value += (short)bonuses[i];
        if (value > 0) {
            clamped = _RatingMin(value, 255);
            // FAKEMATCH: compiled-out assert; its empty do-while keeps the clamp's moves inside this arm (no early cr7 compare)
            do { } while (0);
        } else {
            clamped = 1;
        }
        value = TutorialScaleCpuRating(team, i, clamped);
        value = MiniGameAdjustRating(team, i, value);
        value = GameSkillAdjustRating(team, i, value);
        value = CatchUpAdjustRating(team, i, value);
        value = GamebreakerAdjustRating(team, index, i, value);
        pRatings[i] = (short)(value * scale * DefPredGetRatingScale(team, (unsigned char)id, i));
    }
}

extern "C" void PlyrFetchDbRatings(QueryCursor cursor, int index, short *pRatings, void *pOut)
{
    int values[10];
    cursor.mUnknown4 = index;
    TDbCompilePerformOp(0,
        "fetch from \x8a 'IGAP' into \x82 and 'MUJP' into \x82 and 'KTBP' into \x82 and "
        "'HTCP' into \x82 and 'DPSP' into \x82 and 'KATP' into \x82 and 'SSPP' into \x82 and "
        "'KLBP' into \x82 and 'VOCP' into \x82 and 'TFDP' into \x82\n",
        &cursor, &values[0], &values[1], &values[2], &values[3], &values[4],
        &values[5], &values[6], &values[7], &values[8], &values[9]);
    if (GameModeTypeGet() == 0) CheatApplySettings((PlyrDbRatings_t *)values);
    short *pOtherRatings = (short *)pOut;
    for (unsigned short i = 0; i <= 9; i++) {
        int value = ((short)values[i] * 255) / 99;
        pRatings[i] = value;
        pOtherRatings[i] = value;
    }
}

extern "C" void PlyrRestoreRatings(PlyrRatings_t *pDst, const PlyrRatings_t *pSrc)
{
    *pDst = *pSrc;
}

extern "C" void PlyrGetAbilityName(int index, char *pDest, int size)
{
    strnzcpy(pDest, _PlyrRatings_aAttrNames[index], size);
}

// FAKEMATCH: never-called inline helper; only the string is evidenced
static inline const char *_PlyrSetupGetPlayerQuery(void)
{
    return "select \x8c into \x85 from 'YALP' where 'DIGP' = \x85\n";
}

extern "C" void PlyrRegisterRatingsChannel(void)
{
    ReplayRegisterChannel(PlyrWriteRatings, PlyrReadRatings, 0x8C0, "Player Abilities");
}

extern "C" void PlyrAnimInstallGameHandlers(void)
{
    PlayerAnimStateFillDefaults(_PlyrAnim_apHandlers, 248);
    // FAKEMATCH: statement order only. The source keeps the runs of the Xbox build's counterpart (NFLBig.xbe
    // 0x63F10: 43,44,165,193 / 160,159,157 / 69,178,236 / ...) and the order inside each run; it differs only
    // in the order of the runs and in splitting the Xbox build's one TurnInPlace run of eight into three
    // (100,47 / 116,201,82,153 / 217,239). The target fixes which statements precede the 34th, 68th and 102nd store
    // (153, 196, 63) and the allocation rank of the handler addresses; of the 1,848 run orders that fit
    // those facts six compile to the target and this is one of them, picked by compiling (r18gc8). The
    // stores are independent, so every order fills the table identically
    // (evidence.tsv source-form row 0x800B4A88).
    _PlyrAnim_apHandlers[43] = PlayerLocoHandleMomentumState;
    _PlyrAnim_apHandlers[44] = PlayerLocoHandleMomentumState;
    _PlyrAnim_apHandlers[165] = PlayerLocoHandleMomentumState;
    _PlyrAnim_apHandlers[193] = PlayerLocoHandleMomentumState;
    _PlyrAnim_apHandlers[74] = PlayerLocoCyclePhase;
    _PlyrAnim_apHandlers[73] = PlayerActionAnimTurnPhase;
    _PlyrAnim_apHandlers[160] = PlayerActionAnimSpeedBlendPhase;
    _PlyrAnim_apHandlers[159] = PlayerActionAnimSpeedBlendPhase;
    _PlyrAnim_apHandlers[157] = PlayerActionAnimSpeedBlendPhase;
    _PlyrAnim_apHandlers[67] = CatchAnimStateUpdate;
    _PlyrAnim_apHandlers[227] = CatchAnimStateUpdate;
    _PlyrAnim_apHandlers[69] = PlayerPassAnimFacingCallback;
    _PlyrAnim_apHandlers[178] = PlayerPassAnimFacingCallback;
    _PlyrAnim_apHandlers[236] = PlayerPassAnimFacingCallback;
    _PlyrAnim_apHandlers[77] = PlayerLocoMoveCmdPhase;
    _PlyrAnim_apHandlers[84] = PlayerActionAnimFacingCallback;
    _PlyrAnim_apHandlers[85] = PlayerActionAnimReactionPhase;
    _PlyrAnim_apHandlers[86] = PlayerActionAnimReactionPhase;
    _PlyrAnim_apHandlers[91] = PlayerActionAnimDepthPhase;
    _PlyrAnim_apHandlers[37] = PlyrTakeSnapSelectAnim;
    _PlyrAnim_apHandlers[176] = PlyrTakeSnapSelectAnim;
    _PlyrAnim_apHandlers[203] = PlayerActionAnimIdlePhase;
    _PlyrAnim_apHandlers[100] = PlayerActionAnimTurnInPlacePhase;
    _PlyrAnim_apHandlers[47] = PlayerActionAnimTurnInPlacePhase;
    _PlyrAnim_apHandlers[68] = PlyrSwatPickAnim;
    _PlyrAnim_apHandlers[70] = PlyrAnimTurnPhase;
    _PlyrAnim_apHandlers[207] = PlyrAnimTurnPhase;
    _PlyrAnim_apHandlers[192] = PlyrAnimTurnPhase;
    _PlyrAnim_apHandlers[204] = PitchAnimFacingCallback;
    _PlyrAnim_apHandlers[48] = LooseBallAnimEvent;
    _PlyrAnim_apHandlers[116] = PlayerActionAnimTurnInPlacePhase;
    _PlyrAnim_apHandlers[201] = PlayerActionAnimTurnInPlacePhase;
    _PlyrAnim_apHandlers[82] = PlayerActionAnimTurnInPlacePhase;
    _PlyrAnim_apHandlers[153] = PlayerActionAnimTurnInPlacePhase;
    _PlyrAnim_apHandlers[154] = CarrierSpinAnimCallback;
    _PlyrAnim_apHandlers[188] = CarrierSpinAnimCallback;
    _PlyrAnim_apHandlers[155] = PlyrTurnAnimCallback;
    _PlyrAnim_apHandlers[185] = PlyrTurnAnimCallback;
    _PlyrAnim_apHandlers[189] = PlyrAlignTurnPhase;
    _PlyrAnim_apHandlers[206] = PlyrPostPlayReactSelectAnim;
    _PlyrAnim_apHandlers[217] = PlayerActionAnimTurnInPlacePhase;
    _PlyrAnim_apHandlers[239] = PlayerActionAnimTurnInPlacePhase;
    _PlyrAnim_apHandlers[93] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[94] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[95] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[164] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[96] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[30] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[31] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[202] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[200] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[66] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[172] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[238] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[173] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[175] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[174] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[181] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[186] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[183] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[182] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[184] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[234] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[247] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[135] = PlayerActionAnimDirectionPhase;
    _PlyrAnim_apHandlers[191] = PlayerActionAnimDirectionPhase;
    _PlyrAnim_apHandlers[177] = PlayerActionAnimDirectionPhase;
    _PlyrAnim_apHandlers[196] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[210] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[197] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[195] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[224] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[228] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[230] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[229] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[237] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[225] = CatchAnimStateUpdate;
    _PlyrAnim_apHandlers[235] = PlyrAnimPairAlignHandler;
    _PlyrAnim_apHandlers[79] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[25] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[49] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[52] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[55] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[50] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[53] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[54] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[51] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[106] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[107] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[243] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[59] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[60] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[56] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[61] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[150] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[149] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[151] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[148] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[147] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[146] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[62] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[63] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[123] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[120] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[121] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[119] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[125] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[118] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[131] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[130] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[124] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[122] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[231] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[233] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[241] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[242] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[161] = PlayerActionAnimGenericPhase;
    _PlyrAnim_apHandlers[143] = PlyrTurnAnimHandler;
    _PlyrAnim_apHandlers[144] = PlyrTurnAnimHandler;
    _PlyrAnim_apHandlers[10] = (PlyrAnimHandler_t)AnmsCastClipHandler;
    _PlyrAnim_apHandlers[214] = FEPlyrPoseTransitionCallback;
}

extern "C" void PlyrAnimInstallFrontEndHandlers(void)
{
    PlayerAnimStateFillDefaults(_PlyrAnim_apHandlers, 248);
    _PlyrAnim_apHandlers[82] = PlayerActionAnimIdlePhase;
    _PlyrAnim_apHandlers[74] = PlayerLocoCyclePhase;
    _PlyrAnim_apHandlers[10] = (PlyrAnimHandler_t)AnmsCastClipHandler;
    _PlyrAnim_apHandlers[214] = FEPlyrPoseTransitionCallback;
}

extern "C" void PlyrLoadDbRecord(QueryCursor cursor, int index, void *pData)
{
    PlyrDbRecord_t *pOut = (PlyrDbRecord_t *)pData;
    // FAKEMATCH: values[0] and values[1] are never used; they put the 16 query slots at the target's stack offsets.
    int values[18];

    cursor.mUnknown4 = index;
    TDbCompilePerformOp(0,
        "fetch from \x8a 'ANFP' into \x88 and 'ANLP' into \x88 and 'NKNP' into \x88 and "
        "'TGWP' into \x82 and 'TGHP' into \x82 and 'IKSP' into \x82 and 'NAHP' into \x82 and "
        "'SOPP' into \x82 and 'DIGP' into \x82 and 'LCUP' into \x82 and 'LECP' into \x82 and "
        "'1TGS' into \x82 and '2TGS' into \x82 and '3TGS' into \x82 and '4TGS' into \x82 and "
        "'NSPP' into \x82 and 'TBYP' into \x82 and 'XELP' into \x82 and 'TLFP' into \x82\n",
        &cursor, pOut->mUnknown27, pOut->mUnknown48, pOut->mUnknown69,
        &values[2], &values[3], &values[4], &values[5], &values[6], &values[7], &values[9], &values[10],
        &values[12], &values[13], &values[14], &values[15], &values[11], &values[16], &values[8], &values[17]);
    strcpy(pOut->mUnknown69, pOut->mUnknown48);
    pOut->mUnknown20 = values[16];
    if (GameModeTypeGet() == 0) {
        if (CheatFlagsIsSet(30) || CheatFlagsIsSet(34)) {
            pOut->mUnknown0 = (float)values[3] * 0.33;
        } else if (CheatFlagsIsSet(31)) {
            pOut->mUnknown0 = (float)values[3] * 1.5;
        } else if (CheatFlagsIsSet(44)) {
            pOut->mUnknown0 = (float)values[3] * (SyncRandGetFloat(0) + 0.5f);
        } else {
            pOut->mUnknown0 = (float)values[3];
        }
    } else {
        pOut->mUnknown0 = (float)values[3];
    }
    pOut->mUnknown4 = (float)values[2] + 160.0f;
    pOut->mUnknown12 = values[4];
    pOut->mUnknown13 = values[5];
    pOut->mUnknown16 = values[6];
    pOut->mUnknown8 = values[7];
    pOut->mUnknown22 = values[8];
    pOut->mUnknown17 = values[9];
    pOut->mUnknown18 = values[10];
    pOut->mUnknown19 = values[11];
    pOut->mUnknown23 = values[12];
    pOut->mUnknown24 = values[13];
    pOut->mUnknown25 = values[14];
    pOut->mUnknown26 = values[15];
    pOut->mUnknown21 = values[17];
}

extern "C" void PlyrAttachTeamModels(unsigned char team)
{
    unsigned short i;
    unsigned int count = ScrmGetTeamPlayerCount(team);

    for (i = 0; i < count; i++) {
        PlyrAttachModel(PlyrGet(team, i));
    }
}

extern "C" void PlyrAttachTeamModelsAndTags(int team)
{
    unsigned short i;
    unsigned int count = ScrmGetTeamPlayerCount(team);

    for (i = 0; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);

        PlyrAttachModel(p);
        PlyrSetNameTagAndScale(p);
    }
}

extern "C" void PlyrSetNameTagAndScale(PlyrInfo_t *p)
{
    if (p) {
        PlyrObj_t *model = (PlyrObj_t *)p->mpUnknown4;
        char name[48];
        strcpy(name, p->mUnknown2927 + 21);
        strupr(name);
        PlyrNameTagSetText(model->mUnknown988, p->mUnknown2927 + 42);
        float scale = p->mUnknown2900;
        scale *= 0.013888889f;
        if (scale == 0.0f) {
            scale = 1.0f;
        }
        PlyrSetScale(p, scale);
    }
}
