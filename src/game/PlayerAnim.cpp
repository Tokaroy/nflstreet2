// PlayerAnim.cpp: starts the player animation system: loads the resident and
// front-end animation files, sets up the frame cache and the animation opcode callback.


extern "C" void PlayerAnimLoadResident(int id,int flag,void *data)
{
    int i=0;
    while(_PlayerAnim_aResidentFiles[i].mId!=-1 && _PlayerAnim_aResidentFiles[i].mId!=id) ++i;
    if(_PlayerAnim_aResidentFiles[i].mId==id) AnimFileLoadResidentData(_PlayerAnim_aResidentFiles[i].mHandle,data);
    else if(flag) AnimFileLoadResidentAsync(id,data);
    else AnimFileLoadResident(id,data);
}

extern "C" int PlayerAnimUserOpcodeCallback(void *object,int event,unsigned int key)
{
    Object_80039F5C *p=(Object_80039F5C *)object;
    BigObjInst *placed=(BigObjInst *)object;
    int mode=0;
    int result=0;
    if(!FELoopIsMainFEActive() && object==BallModelGetLinkedObj(BallGetModel(BallGetCurrent()))) return 1;
    void *collection;
    switch(event) {
    case 0xD000:case 0xD001:case 0xD002:case 0xD003:case 0xD004:case 0xD005:
        collection=placed->mUnknown428->mUnknown1300;break;
    default:collection=p->mpUnknown792;break;
    }
    unsigned int active=AnimStGetCurrentState(collection);
    if(key==active || key==0xFFFF || event==0xC01A) {
        switch(event) {
        case 0xC01F:
            if(AnimSeqGetOpcodeParameter()==1) AudmonEventPostId(43,&p->mMotion.mPos,p->mId,0,0,0);
            else AudmonEventPostId(35,&p->mMotion.mPos,p->mId,(int)p,(int)p,0);
            result=1;break;
        case 0xC00C:p->mFlags|=0x40000;result=1;break;
        case 0xC001:p->mFlags|=0x800;p->mFlags|=0x100000;result=1;break;
        case 0xC028:p->mFlags|=0x40000000;result=1;break;
        case 0xC002:p->mFlags&=~0x10000;p->mFlags&=~0x800;result=1;break;
        case 0xC023:if(AnimSeqGetOpcodeParameter()==1) PlayerMoveClear(p);result=1;break;
        case 0xC003:p->mFlags|=0x1000;result=1;break;
        case 0xC018:p->mFlags|=0x2000;result=1;break;
        case 0xC00D:
            p->mUnknown1240.mUnknown0=(short)AnimSeqGetOpcodeParameter();
            p->mUnknown1240.mUnknown2=(signed char)AnimSeqGetOpcodeParameter();
            if(p->mUnknown1240.mUnknown2!=7) {
                PlyrContactFinish(p,0,p->mUnknown1240.mUnknown0,0);
                if(PlyrIsTackleAnim(p) && p->mpState->mId==16) p->mFlags|=0x10000;
            } else {
                PhysPlayerHitObject(p);AudmonEventPostId(46,&p->mMotion.mPos,p->mId,0,0,0);
            }
            result=1;break;
        case 0xC00F:
            if(AnimSeqGetOpcodeParameter()==2) p->mFlags|=0x80000;else p->mFlags&=~0x80000;result=1;break;
        case 0xC014:p->mUnknown1240.mUnknown3=(unsigned char)AnimSeqGetOpcodeParameter();result=1;break;
        case 0xC00E:
            if(AnimSeqGetOpcodeParameter()==2) p->mFlags&=~8;else p->mFlags|=8;result=1;break;
        case 0xC000:case 0xC027:
            p->mUnknown9[0]=(unsigned char)AnimSeqGetOpcodeParameter();result=1;break;
        case 0xC006:p->mFlags|=1;result=1;break;
        case 0xC004:p->mFlags|=4;result=1;break;
        case 0xC007:p->mFlags|=0x40;result=1;break;
        case 0xC008:p->mFlags|=0x80;result=1;break;
        case 0xC010: {
            int index=AnimChanGetStateChannelByIndex(p->mpUnknown796,p->mpUnknown800,10,0);
            if(index==0xFFFF) index=AnimChanGetStateChannelByIndex(p->mpUnknown796,p->mpUnknown800,(unsigned short)key,0);
            if(index!=0xFFFF) mode=AnimChanIsMirrored(&p->mpUnknown800[index]);
            PlyrHandOpcodeSetPose(p,mode);result=1;break;
        }
        case 0xC011:PlyrHandOpcodeSetBothPoses(p);result=1;break;
        case 0xC00B:p->mFlags|=0x100;result=1;break;
        case 0xC015: {
            int selection=2;
            int index=AnimChanGetStateChannelByIndex(p->mpUnknown796,p->mpUnknown800,(unsigned short)key,0);
            mode=AnimChanIsMirrored(&p->mpUnknown800[index]);
            if(AnimSeqGetOpcodeParameter()==2) selection=1;
            if(mode) selection=selection==2?1:2;
            if(!PlayerActionAnimIsPitchArmed(p)) fn_800D7A0C(p,selection);
            result=1;break;
        }
        case 0xC017: {
            int index=AnimChanGetStateChannelByIndex(p->mpUnknown796,p->mpUnknown800,(unsigned short)key,0);
            if(index!=0xFFFF) mode=AnimChanIsMirrored(&p->mpUnknown800[index]);
            else mode=p->mUnknown776==1;
            int selection=AnimSeqGetOpcodeParameter();int *record;
            switch(selection) {
            case 1:record=&p->mUnknown16;break;
            case 2:record=mode?&p->mUnknown200:&p->mUnknown108;break;
            // FAKEMATCH: case 3 repeats the default body; the target tests 3 as its own node and cross-jumps it into the default
            case 3:record=mode?&p->mUnknown108:&p->mUnknown200;break;
            default:record=mode?&p->mUnknown108:&p->mUnknown200;break;
            }
            if(event==0xC017) PlyrTrackEnable(p,record);
            else {
                PlyrTrackDisable(p,(Block_8009C6F4 *)record,8);
                PlyrTrackRelease(p,(Block_8009C6F4 *)&p->mUnknown16,8);
            }
            result=1;break;
        }
        case 0xC019:PlyrHandOpcodeNull(p);result=1;break;
        case 0xC01A:AnimChanGetStateChannelByIndex(p->mpUnknown796,p->mpUnknown800,(unsigned short)key,0);result=1;break;
        case 0xC01C: {
            short bone=(short)(AnimSeqGetOpcodeParameter()-1);
            short effect=(short)(AnimSeqGetOpcodeParameter()-1);
            float position[4];int angles[3];Quat_801EB488 rotation;
            PlyrPoseGetBoneTransform((Object_8003DEC4 *)p->mpUnknown4,_PlayerAnim_aiEffectBones[bone],position,angles);
            QuatFromEuler(&rotation,angles[2],angles[1],angles[0]);
            ParticlesSpawnAt(_PlayerAnim_aiParticleEffects[effect],position,&rotation.mX,0);
            result=1;break;
        }
        case 0xC022:ParticleTrailStopAfterimage((Object_8003DEC4 *)p->mpUnknown4);result=1;break;
        case 0xC020:AnmsPostOpcodeAudio();result=1;break;
        case 0xC005:result=1;break;
        case 0xC009:result=1;break;
        case 0xC00A:result=1;break;
        case 0xC01D:result=1;break;
        case 0xC024: {
            unsigned int effect=(unsigned int)AnimSeqGetOpcodeParameter()-1;
            if(effect<=26) GamebreakerScenePostEvent(effect,p);result=1;break;
        }
        case 0xC01E:
            AnimChanGetStateChannelByIndex(p->mpUnknown796,p->mpUnknown800,(unsigned short)key,0);
            ReplayEventAddForCode(p,AnimSeqGetOpcodeParameter());result=1;break;
        case 0xD000:placed->mUnknown428->mUnknown1708|=1;result=1;break;
        case 0xD003: {
            int value=AnimSeqGetOpcodeParameter();BigObj_t *owner=BigObjGet(placed->mUnknown4);
            if(value) owner->mUnknown232_31=1;else owner->mUnknown232_31=0;result=1;break;
        }
        case 0xD001:placed->mUnknown424=AnimSeqGetOpcodeParameter();result=1;break;
        case 0xD002:placed->mUnknown428->mUnknown1708|=8;result=1;break;
        case 0xD005:placed->mUnknown428->mUnknown1708|=0x20;result=1;break;
        case 0xC026: {
            unsigned int time=AnimSeqGetOpcodeParameter();unsigned int scale=AnimSeqGetOpcodeParameter();
            TimeScaleRamp((float)time*0.001f,(float)scale*0.1f);result=1;break;
        }
        case 0xC012:AnimSeqGetOpcodeParameter();AnimSeqGetOpcodeParameter();AnimSeqGetOpcodeParameter();result=1;break;
        case 0xC013:PlyrHandOpcodeStartAnim(p);result=1;break;
        case 0xC016:case 0xC01B:case 0xC021:case 0xD004:
            AnimSeqGetOpcodeParameter();result=1;break;
        case 0xC025:break;
        }
    } else {
    switch(event) {
    case 0xC013:PlyrHandOpcodeStartAnim(p);result=1;break;
    case 0xC010:PlyrHandOpcodeSetPose(0,0);result=1;break;
    case 0xC019:PlyrHandOpcodeNull(0);result=1;break;
    case 0xC011:PlyrHandOpcodeSetBothPoses(0);result=1;break;
    case 0xC012:AnimSeqGetOpcodeParameter();AnimSeqGetOpcodeParameter();AnimSeqGetOpcodeParameter();result=1;break;
    case 0xC003:
        if(p->mIdBytes[3]==1 && (key==69 || key==178) && !(PlayerAnimSlotFindValue(p,key)<=_PlayerAnim_fC003MinValue))
            p->mFlags|=0x1000;
        result=1;break;
    case 0xC018:
        if(p->mIdBytes[3]==1 && (key==69 || key==178) && !(PlayerAnimSlotFindValue(p,key)<=_PlayerAnim_fC018MinValue))
            p->mFlags|=0x2000;
        result=1;break;
    case 0xC01F:case 0xC023:case 0xD004:AnimSeqGetOpcodeParameter();result=1;break;
    case 0xC009:result=1;break;
    default:result=PlayerAnimSkipOpcodeCallback(object,event,key);break;
    }
    }
    return result;
}

extern "C" int PlayerAnimSkipOpcodeCallback(void *,int event,unsigned int)
{
    int handled=0;
    switch(event) {
    case 0xC010:case 0xC012:case 0xC019:
        AnimSeqGetOpcodeParameter();
    case 0xC009:case 0xC00D:case 0xC011:case 0xC026:
        AnimSeqGetOpcodeParameter();
    case 0xC000:case 0xC00E:case 0xC00F:case 0xC014:case 0xC015:case 0xC016:
    case 0xC017:case 0xC01A:case 0xC01B:case 0xC01E:case 0xC01F:
    case 0xC021:case 0xC022:case 0xC023:case 0xC024:case 0xC025:case 0xC027:
    case 0xD004:
        AnimSeqGetOpcodeParameter();
    case 0xC001:case 0xC002:case 0xC003:case 0xC004:case 0xC005:case 0xC006:
    case 0xC007:case 0xC008:case 0xC00A:case 0xC00B:case 0xC00C:case 0xC018:
    case 0xC01C:case 0xC01D:case 0xC020:case 0xC028:
    case 0xD000:case 0xD001:case 0xD002:case 0xD003:case 0xD005:
        handled=1;
    }
    return handled;
}

extern "C" void PlayerAnimCacheInit(void)
{
    AnimCacheInit(1,11);
    AnimCacheSetUpObjectType(1,248,1250);
}

extern "C" void PlayerAnimFrameCacheCreate(void)
{
    AnimFrameCacheSetCustomFunc(AnimExtnReadMotion);
    _PlayerAnim_pFrameCache=AnimFrameCacheCreate(256,178);
    _PlayerAnim_pBigObjFrameCache=AnimFrameCacheCreate(20,178);
}

extern "C" void PlayerAnimFrameCacheDestroy(void)
{
    AnimFrameCacheDestroy(_PlayerAnim_pFrameCache);
    AnimFrameCacheDestroy(_PlayerAnim_pBigObjFrameCache);
    AnimFrameCacheClearCustomFunc();
}

extern "C" void PlayerAnimLoadCoreFiles(int flag)
{
    PlayerAnimLoadResident(65,flag,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(66,flag,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(67,flag,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(68,flag,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(69,flag,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(70,flag,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(74,flag,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(82,flag,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(75,flag,_PlayerAnim_pFrameCache);
}

extern "C" void PlayerAnimPreloadAlloc(void)
{
    void *archive=ResOpenDevice(File_AnimdataStr,44);
    int size=0,largest=0;
    for(int i=0;_PlayerAnim_aResidentFiles[i].mId!=-1;++i) {
        int amount=ResGetSize(archive,_PlayerAnim_aResidentFiles[i].mId);
        if(_PlayerAnim_aResidentFiles[i].mUnknown4) {
            if(amount<=largest) amount/=5;
            else {int previous=largest;largest=amount;amount=largest/5+(largest-previous);}
        }
        size+=amount+512;
    }
    ResClose(archive);
    _PlayerAnim_pPreloadBuffer=fn_801D2BB0(1,size,2,0);
}

extern "C" void PlayerAnimPreloadFiles(void)
{
    AnimInit(1);AnimSequencerInit(60.0f);
    AnimData *pModule=&gAnimData;
    FlowModulePreStart(pModule);FlowModuleStart(pModule,0);
    _PlayerAnim_sInGameFileConfig.mpArchive=pModule->GetArchive();
    AnimSetUserOpcodeCallbacks(PlayerAnimUserOpcodeCallback,PlayerAnimSkipOpcodeCallback);
    AnimFileSetCustomRelocateFunc(AnimExtnRelocateFile);AnimFileSetFreeFunc(AnimExtnFreeFile);
    AnimFileStart(&_PlayerAnim_sInGameFileConfig);ResSync(0);
    if(_PlayerAnim_pPreloadBuffer) {fn_801D2BD0(_PlayerAnim_pPreloadBuffer);_PlayerAnim_pPreloadBuffer=0;}
    for(int i=0;_PlayerAnim_aResidentFiles[i].mId!=-1;++i)
        _PlayerAnim_aResidentFiles[i].mHandle=AnimFileLoadAllocated(_PlayerAnim_aResidentFiles[i].mId,1,2,_PlayerAnim_aResidentFiles[i].mUnknown7);
    AnimFileStop();AnimSequencerShutdown();AnimShutdown();FlowModuleStop(&gAnimData,0);
}

extern "C" void PlayerAnimSysInit(int flag)
{
    if(flag) _PlayerAnim_sInGameFileConfig.mpArchive=gAnimData.GetArchive();
    else _PlayerAnim_sFrontEndFileConfig.mpArchive=gAnimData.GetArchive();
    AnimInit(1);AnimSequencerInit(60.0f);
    AnimSetUserOpcodeCallbacks(PlayerAnimUserOpcodeCallback,PlayerAnimSkipOpcodeCallback);
    AnimFileSetCustomRelocateFunc(AnimExtnRelocateFile);AnimFileSetFreeFunc(AnimExtnFreeFile);
    PlayerAnimFrameCacheCreate();AnimWgtInit(4);
    if(flag) AnimFileStart(&_PlayerAnim_sInGameFileConfig);else AnimFileStart(&_PlayerAnim_sFrontEndFileConfig);
    AnimStInit(11);PlayerAnimCacheInit();
}

extern "C" void PlayerAnimSysShutdown(void)
{
    AnimStShutdown();AnimCacheShutdown();PlayerAnimFrameCacheDestroy();AnimFileStop();
    AnimWgtShutdown();AnimShutdown();AnimSequencerShutdown();
}

extern "C" void PlayerAnimLoadInGameFiles(void)
{
    PlayerAnimLoadResident(81,0,0);PlayerAnimLoadResident(64,0,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(72,0,_PlayerAnim_pFrameCache);PlayerAnimLoadResident(73,0,_PlayerAnim_pFrameCache);
    PlayerAnimLoadResident(78,0,0);PlayerAnimLoadResident(79,0,0);PlayerAnimLoadResident(80,0,0);
    PlayerAnimLoadCoreFiles(0);BigObjAnimLoadResident(_PlayerAnim_pBigObjFrameCache);
}

extern "C" void PlayerAnimInGameHook(void) {}

extern "C" void PlayerAnimLoadFrontEndFiles(void)
{
    AnimFileLoadResident(71,0);AnimFileLoadResident(81,0);AnimFileLoadResident(76,0);
    AnimFileLoadResident(77,0);AnimFileLoadResident(80,0);AnimFileLoadResident(83,0);
    PlayerAnimLoadResident(72,0,_PlayerAnim_pFrameCache);
}

extern "C" void PlayerAnimUnloadFrontEndFiles(void)
{
    AnimFileUnloadFile(71);AnimFileUnloadFile(81);AnimFileUnloadFile(76);
    AnimFileUnloadFile(77);AnimFileUnloadFile(80);AnimFileUnloadFile(83);AnimFileUnloadFile(72);
}
