/* Game-event sounds: turns the in-game audio events (hits, footsteps, catches, whistles,
   crowd moments, pauses) into sound effects, music modes and crowd reactions, and streams
   the crowd and level sound banks during a game. */

#include "game/PlayBookGetPlay.h"
#include "game/SndgPathfinder.h"
#include "game/TurboState.h"
#include "game/PlyrObj.h"
#include "game/LevelSurface.h"
#include "game/ScrmGetBallSpot.h"
#include "game/Replay.h"
#include "game/SndgCrowd.h"
#include "game/PlyrInfo.h"
#include "game/AudmonEvent.h"
#include "game/Ball.h"
#include "game/PlayBookDb.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/Vec3Magnitude.h"
#include "game/GameModeType.h"
#include "game/SyncRandGetRange.h"

struct SndgEventRecord_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    float mUnknownC;
    float mUnknown10;
    unsigned short mUnknown14;
};

extern "C" {

int GameOptionsGet(int id);
int GamebreakerIsActive(int index);
void SndgSetVolumeOption(unsigned int index, unsigned int value);
void SndgAmbStopAllAndCue(void);
void SndgMusicSetMode(int mode);
void SndgMusicPause(void);
void SndgMusicResume(void);
void SndgAmbObjStop(int type, unsigned int index);
void SndgAmbPostCue(int type);
int SndgAmbObjExists(int type, unsigned int index);
unsigned int SndgAmbObjFindSlot(int type, int value);
void SndgSoundObjControl(int type, int mode, Vec3_t *pPos, void *pObject, int index);
void SndgSoundObjUpdateFromEvent(int type, AudmonEvent_t *pRecord);
void SndgFadeOutChannelGroup(void);
void SndgSpchSetPlayFlags(int flags);
void SndgSituationReset(void);
unsigned char ReplayIsShowing(Replay_t *p);
int GamebreakerSceneIsRunning(void);
int SndgMusicGetMode(void);
int PlayAlignHasSlots(PlayBookPlay_t *pRecord);
int ScrmGetSnapOffense(void);
static const unsigned int _SndgEvent_aCrowdEvents[4] = {5, 10, 12, 15};
extern float gPlyrMoveFwdSpeed;
static int _SndgEvent_iPatchHandle = 0x7FFFFFFF;
static unsigned char _SndgEvent_uCrowdBankA = 0;
static unsigned char _SndgEvent_uCrowdBankB = 1;
static unsigned char _SndgEvent_uCrowdExtraBank = 0;
static unsigned char _SndgEvent_uBank77Step = 0;
static unsigned char _SndgEvent_uLevelBankStep = 0;
static unsigned char _SndgEvent_uBank145StepA = 0;
static unsigned char _SndgEvent_uBank145StepB = 0;
// FAKEMATCH: the target has this zero byte in the file's .sdata (0x803EA6CB) but no code reads or writes it
static unsigned char _SndgEvent_uUnusedBankStep = 0;
static unsigned char _SndgEvent_bInit = 0;
static unsigned char _SndgEvent_bPostRecords = 1;
static unsigned char _SndgEvent_bCrowdCycle = 1;
static unsigned char _SndgEvent_uLightHitVariant = 0;
static unsigned char _SndgEvent_uHeavyHitVariant = 0;
static unsigned char _SndgEvent_uFootstepVariant = 0;
static unsigned char _SndgEvent_uTackleHeavyVariant = 0;
static unsigned char _SndgEvent_uTackleMediumVariant = 0;
static unsigned char _SndgEvent_uTackleLightVariant = 0;
static unsigned char _SndgEvent_uUnusedVariant = 0;
static unsigned char _SndgEvent_uSfx18Variant = 0;
static unsigned char _SndgEvent_uSfx24Variant = 0;
static unsigned char _SndgEvent_uDelayedSfxVariant = 0;
static unsigned char _SndgEvent_uSfx34Variant = 0;
static unsigned char _SndgEvent_uSfx35Variant = 0;
static unsigned char _SndgEvent_uSfx66Variant = 0;
static unsigned char _SndgEvent_uTeamBankVariant = 0;
static unsigned int _SndgEvent_uCrowdEventStep = 0;
static unsigned char _SndgEvent_bEvent117 = 1;
static unsigned char _SndgEvent_uBankCycleStep = 0;
static int _SndgEvent_iDelayedTime = -1;
static unsigned char _SndgEvent_bFullVolume = 0;
static unsigned int _SndgEvent_uReplaySfxStep = 0;
static int _SndgEvent_iCrowdReloadMode = 3;
static unsigned char _SndgEvent_bMusicMode7 = 0;
static unsigned char _SndgEvent_bMusicHold = 0;
static unsigned char _SndgEvent_bBankCycling = 1;
static unsigned char _SndgEvent_bCrowdBankToggle = 1;
void SndgEventCycleCrowdBanks(void);
void SndgEventCycleBanks145(void);
void SndgEventLoadFormationBank(void);
void SndgEventCycleBanks77(void);
void SndgEventLoadLevelBank(void);
void SndgEventLoadTeamBanks(void);
int SndgEventPlayVariant18(Vec3_t *pPos);
int SndgEventPlayVariant24(Vec3_t *pPos);
void SndgEventQueueDelayed(Vec3_t *pPos);
int SndgEventPlayGroup(int id, Vec3_t *pPos);
int SndgEventPlayGroupVolume(int id, Vec3_t *pPos, unsigned int volume);
int SndgEventGetFootstepSfx(int unused, int value);


int ScrmGetDown(void);
int MiniGameGetType(void);
int ScrmGetOffenseTeam(void);
int ScrmGetDefenseTeam(void);
PlayBookFormation_t *PlayBookGetFormation(int side);
int SndgSfxIsPlaying(int id);
void SndgSfxStop(int id);
int SndgRequestBank(unsigned int channel, int id, void (*callback)(int handle));
int SndgIsBankIndexLoaded(int channel, int id);
int SndgIsBankReady(unsigned int channel);
int SndgSfxPlayVolume(int id, Vec3_t *pos, unsigned char volume);
unsigned char SndgSfxGetVolume(int id);
unsigned char SndgIsInit(void);
void SndgNullUpdate(void);
int StadiumGetVenue(void);
int FileHostCheckActive(void);
void FileDebugProcess(void);
void SndService(void);
int SndPatchOver(int handle);
unsigned int SysGetSystemTime(void);
void Vec2Sub(void *out, void *a, void *b);
int SyncRandBitPoolNew(int a, int b);
int SyncRandBitPoolDraw(int handle);
void SyncRandBitPoolDelete(int handle);
static unsigned char _SndgEvent_auGroupVariant[11] = {0};
static const unsigned char _SndgEvent_aSfxGroups[][2] = {
    {0x44, 4}, {0x66, 2}, {0x4C, 2}, {0x48, 4}, {0x50, 4}, {0x54, 4},
    {0x58, 4}, {0x5C, 4}, {0x60, 4}, {0x64, 2}, {0x4E, 2},
};
static Vec3_t _SndgEvent_DelayedPos;
static int _SndgEvent_iCrowdBankPool;
static int _SndgEvent_iRandomPool1;
static int _SndgEvent_iFormationPoolLarge;
static int _SndgEvent_iFormationPoolMedium;
static int _SndgEvent_iFormationPoolSmall;
static int _SndgEvent_iRandomPool5;
static int _SndgEvent_iRandomPool6;
static int _SndgEvent_iRandomPool7;
static int _SndgEvent_iRandomPool8;


void SndgSfxSetVolume(int index, int value, unsigned char volume);
int SndgSfxPlay(int index, Vec3_t *p);


int SndgEventPlaySfx34(Vec3_t *p);
int SndgEventPlaySfx35(Vec3_t *p);
void SndgEventSetSfx34Volume(void);
int SndgEventGetSurfaceSfx(int value);
void SndgEventSetCrowdCycle(int value);

void SndgEventInit(void)
{
    _SndgEvent_bInit = _SndgEvent_bPostRecords = 1;
}

void SndgEventShutdown(void)
{
}

void SndgEventSetSfx5Volume(int value)
{
    SndgSfxSetVolume(5, value, 0);
}

void SndgEventProcess(AudmonEvent_t *p)
{
    int value;
    Vec3_t *pos;

    switch (p->mType) {
    case 53: SndgSfxPlay(48, &p->mPos); break;
    case 50: SndgSfxPlay(55, &p->mPos); break;
    case 51: SndgSfxPlay(56, &p->mPos); break;
    case 52: SndgSfxPlay(57, &p->mPos); break;
    case 48:
        SndgCrowdTriggerEvent(14, PlyrRefGetPlayer(&p->mUnknown0)->mIdBytes[2]);
        SndgSfxPlay(54, &p->mPos);
        break;
    case 49:
        SndgCrowdTriggerEvent(15, PlyrRefGetPlayer(&p->mUnknown0)->mIdBytes[2]);
        SndgSfxPlay(53, &p->mPos);
        break;
    case 132: SndgAmbStopAllAndCue(); SndgCrowdTriggerEvent(2, 0); break;
    case 126: SndgMusicSetMode(10); break;
    case 127: SndgMusicSetMode(11); break;
    case 107: case 128:
        if ((unsigned char)(GameOptionsGet(5) * 10) > 52 && !GamebreakerIsActive(0) && !GamebreakerIsActive(1)) SndgSetVolumeOption(2, 52);
        break;
    case 109: case 130: SndgSetVolumeOption(2, (unsigned char)(GameOptionsGet(5) * 10) & ~1U); break;
    case 88: {
        value = 15;
        PlyrInfo_t *player = PlyrRefGetPlayer(&p->mUnknown0);
        PlyrObj_t *pose = (PlyrObj_t *)player->mpUnknown4;
        if (pose && pose->mUnknown972) value = ((LevelSurface_t *)pose->mUnknown972)->mSurface;
        int id = SndgEventGetSurfaceSfx(value);
        if (BallGetCurrentHolder() == player) {
            SndgSfxPlayVolume(id, &p->mPos,
                (unsigned char)(SndgSfxGetVolume(id) * 2 <= 127 ? SndgSfxGetVolume(id) * 2 : 127));
        } else SndgSfxPlay(id, &p->mPos);
        break;
    }
    case 97: {
        TurboState_t *table = TurboGetBlock();
        value = 0;
        unsigned char index = 0;
        unsigned int side = ((unsigned int)p->mUnknown0 >> 8) & 255;
        while (index < 2) {
            if (table->mEntries[side][index].mRef == p->mUnknown0) { value = table->mEntries[side][index].mUnknown10 == 1; break; }
            index++;
        }
        int id;
        if (p->mUnknown10.mValue == 12) {
            SndgEventPlayVariant24(&p->mPos);
            break;
        }
        if (p->mUnknown10.mValue == 34) id = value ? 46 : 45;
        else if (p->mUnknown10.mValue == 35) id = value ? 48 : 47;
        else if (p->mUnknown10.mValue == 36) id = value ? 50 : 49;
        else if (p->mUnknown10.mValue == 43) id = value ? 52 : 51;
        else break;
        pos = &p->mPos;
        SndgSfxPlay(id, pos);
        SndgEventPlayVariant18(pos);
        break;
    }
    case 36: {
        value = 15;
        PlyrInfo_t *player = PlyrRefGetPlayer(&p->mUnknown0);
        PlyrObj_t *pose = (PlyrObj_t *)player->mpUnknown4;
        if (pose && pose->mUnknown972) value = ((LevelSurface_t *)pose->mUnknown972)->mSurface;
        int state = StadiumGetVenue();
        _SndgEvent_uFootstepVariant = (_SndgEvent_uFootstepVariant + 1) % 2;
        SndgSfxPlay(_SndgEvent_uFootstepVariant + SndgEventGetFootstepSfx(state, value), &p->mPos);
        break;
    }
    case 101: SndgEventPlaySfx34(&p->mPos); break;
    case 102: SndgEventSetSfx34Volume(); break;
    case 103: SndgEventPlaySfx35(&p->mPos); break;
    case 62:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(108, &p->mPos);
        } else { SndgEventPlayGroup(10, &p->mPos); SndgEventQueueDelayed(&p->mPos); }
        break;
    case 63:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(104, &p->mPos);
        } else {
            unsigned char volume;
            if (_SndgEvent_bFullVolume) volume = 100;
            else {
                unsigned int scaled = p->mUnknown10.mValue * 4;
                if (scaled > 24) volume = (unsigned char)(scaled > 100 ? 100 : scaled);
                else volume = 25;
            }
            SndgEventPlayGroupVolume(0, &p->mPos, volume);
        }
        break;
    case 65:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(106, &p->mPos);
        } else SndgEventPlayGroup(3, &p->mPos);
        break;
    case 66:
        if (p->mUnknown14) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(105, &p->mPos);
        }
        break;
    case 67:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(110, &p->mPos);
        } else {
            unsigned char volume;
            if (_SndgEvent_bFullVolume) volume = 100;
            else {
                unsigned int scaled = p->mUnknown10.mValue * 4;
                if (scaled > 24) volume = (unsigned char)(scaled > 100 ? 100 : scaled);
                else volume = 25;
            }
            SndgEventPlayGroupVolume(2, &p->mPos, volume);
        }
        break;
    case 68:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(106, &p->mPos);
        } else { SndgEventPlayGroup(4, &p->mPos); SndgEventQueueDelayed(&p->mPos); }
        break;
    case 69:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(108, &p->mPos);
        } else { SndgEventPlayGroup(5, &p->mPos); SndgEventQueueDelayed(&p->mPos); }
        break;
    case 70:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(108, &p->mPos);
        } else { SndgEventPlayGroup(6, &p->mPos); SndgEventQueueDelayed(&p->mPos); }
        break;
    case 72:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(105, &p->mPos);
        }
        break;
    case 73:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(110, &p->mPos);
        } else {
            unsigned char volume;
            if (_SndgEvent_bFullVolume) volume = 100;
            else {
                unsigned int scaled = p->mUnknown10.mValue * 4;
                if (scaled > 24) volume = (unsigned char)(scaled > 100 ? 100 : scaled);
                else volume = 25;
            }
            SndgEventPlayGroupVolume(8, &p->mPos, volume);
        }
        break;
    case 64: case 74:
        if (p->mUnknown14 || !p->mUnknown0) SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
        SndgEventPlayGroup(9, &p->mPos);
        break;
    case 75:
        if (p->mUnknown14) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(111, &p->mPos);
        } else SndgEventPlayGroup(8, &p->mPos);
        break;
    case 76:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(112, &p->mPos);
        }
        break;
    case 77:
        if (p->mUnknown14 || !p->mUnknown0) {
            SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
            SndgSfxPlay(107, &p->mPos);
        } else { SndgEventPlayGroup(8, &p->mPos); SndgEventQueueDelayed(&p->mPos); }
        break;
    case 47: SndgAmbObjStop(4, (unsigned char)p->mUnknown18); break;
    case 78:
        SndgEventPlayGroup(1, &p->mPos);
        if (p->mUnknown14) SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
        else SndgEventQueueDelayed(&p->mPos);
        break;
    case 86: case 87:
        if (SndgAmbObjExists(7, 0)) SndgSoundObjControl(7, 2, &p->mPos, 0, 0);
        else SndgSoundObjControl(7, 1, &p->mPos, 0, 0);
        break;
    case 85: SndgSoundObjUpdateFromEvent(12, p); break;
    case 81: SndgSoundObjUpdateFromEvent(5, p); break;
    case 79: SndgSoundObjUpdateFromEvent(8, p); break;
    case 80: SndgSoundObjUpdateFromEvent(11, p); break;
    case 82: SndgSoundObjUpdateFromEvent(9, p); break;
    case 83: SndgSoundObjUpdateFromEvent(10, p); break;
    case 84:
        if (SndgAmbObjExists(6, (unsigned char)SndgAmbObjFindSlot(6, p->mUnknown18))) SndgSoundObjControl(6, 2, &p->mPos, 0, 0);
        else SndgSoundObjControl(6, 1, &p->mPos, 0, 0);
        break;
    case 44: _SndgEvent_bFullVolume = 1; break;
    case 46: SndgEventQueueDelayed(&p->mPos); break;
    case 96: if (p->mUnknown10.mValue <= 4) SndgEventPlayVariant18(&p->mPos); break;
    case 22: SndgSfxPlay(132, 0); break;
    case 23: SndgSfxPlay(133, 0); break;
    case 8: SndgMusicSetMode(3); break;
    case 9: SndgMusicSetMode(4); break;
    case 11: SndgMusicSetMode(14); break;
    case 10: SndgMusicSetMode(15); break;
    case 13: SndgMusicSetMode(16); break;
    case 12: SndgMusicSetMode(17); break;
    case 15:
        if (p->mUnknown10.mValue && !ReplayIsShowing(gpReplay) && !SndgSfxIsPlaying(62)) SndgSfxPlay(62, 0);
        break;
    case 17: if (!SndgSfxIsPlaying(60)) SndgSfxPlay(60, 0); break;
    case 20: SndgSfxPlay(61, 0); break;
    case 18: SndgSfxPlay(58, &p->mPos); break;
    case 125:
        if (MiniGameGetType()) {
            _SndgEvent_uBankCycleStep = (_SndgEvent_uBankCycleStep + 1) % 4;
            switch (_SndgEvent_uBankCycleStep) {
            case 0: SndgEventCycleCrowdBanks(); break;
            case 1: SndgEventCycleBanks145(); SndgEventCycleBanks77(); break;
            case 2: SndgEventCycleCrowdBanks(); SndgEventLoadLevelBank(); break;
            case 3: SndgEventCycleBanks145(); break;
            }
        }
        break;
    case 115: if (MiniGameGetType()) SndgEventLoadFormationBank(); break;
    case 112: if (MiniGameGetType()) SndgEventLoadTeamBanks(); break;
    case 113:
        SndgSfxPlay(130, 0);
        SndgAmbPostCue(2);
        SndgMusicPause();
        SndgCrowdTriggerEvent(2, 0);
        break;
    case 114:
        SndgAmbPostCue(3);
        if (!p->mUnknown10.mValue) SndgMusicResume();
        SndgCrowdTriggerEvent(3, 0);
        break;
    case 95: if (MiniGameGetType()) SndgSfxPlay(63, 0); break;
    case 89: SndgCrowdTriggerEvent(4, (unsigned char)p->mUnknown10.mValue); break;
    case 94: SndgCrowdTriggerEvent(11, (unsigned char)p->mUnknown10.mValue); break;
    case 92: SndgCrowdTriggerEvent(9, (unsigned char)p->mUnknown10.mValue); SndgSfxPlay(134, 0); break;
    case 90: SndgCrowdTriggerEvent(13, (unsigned char)p->mUnknown10.mValue); break;
    case 24: SndgSfxPlay(136, 0); break;
    case 25: SndgSfxPlay(137, 0); break;
    case 26: SndgSfxPlay(138, 0); break;
    case 35: {
        PlyrInfo_t *a = (PlyrInfo_t *)p->mUnknown10.mpObject;
        PlyrInfo_t *b = (PlyrInfo_t *)p->mUnknown14;
        int id;
        if (a->mUnknown560.mUnknown28 > gPlyrMoveFwdSpeed * 3144.409912109375f ||
            b->mUnknown560.mUnknown28 > gPlyrMoveFwdSpeed * 3144.409912109375f || GamebreakerSceneIsRunning()) {
            _SndgEvent_uHeavyHitVariant = (_SndgEvent_uHeavyHitVariant + 1) % 3;
            id = _SndgEvent_uHeavyHitVariant + 15;
        } else {
            _SndgEvent_uLightHitVariant = (_SndgEvent_uLightHitVariant + 1) % 3;
            id = _SndgEvent_uLightHitVariant + 12;
        }
        unsigned char volume;
        pos = &a->mMotion.mPos;
        if (GamebreakerSceneIsRunning()) volume = SndgSfxGetVolume(id);
        else {
            volume = (unsigned char)((a->mUnknown560.mUnknown28 + a->mUnknown560.mUnknown28) * SndgSfxGetVolume(id) / (gPlyrMoveFwdSpeed * 100621.1171875f) > SndgSfxGetVolume(id)
                ? SndgSfxGetVolume(id)
                : (a->mUnknown560.mUnknown28 + a->mUnknown560.mUnknown28) * SndgSfxGetVolume(id) / (gPlyrMoveFwdSpeed * 100621.1171875f));
        }
        SndgSfxPlayVolume(id, pos, volume);
        break;
    }
    case 27:
        SndgSfxPlay(p->mUnknown10.mValue == 1, &p->mPos);
        SndgSfxPlay(5, &p->mPos);
        break;
    case 140:
        SndgSituationReset();
        _SndgEvent_iDelayedTime = -1;
        _SndgEvent_bFullVolume = _SndgEvent_bMusicMode7 = 0;
        break;
    case 144: SndgSfxPlay(1, &p->mPos); break;
    case 157: {
        PlyrInfo_t *player = PlyrRefGetPlayer(&p->mUnknown0);
        if (MiniGameGetType() != 1) {
            if (!_SndgEvent_bMusicHold) SndgMusicSetMode(9);
            else _SndgEvent_bMusicHold = 0;
            SndgCrowdTriggerEvent(5, player->mIdBytes[2]);
        } else if (_SndgEvent_bCrowdCycle) {
            SndgEventSetCrowdCycle(0);
            _SndgEvent_uCrowdEventStep = (_SndgEvent_uCrowdEventStep + 1) % 4;
            SndgCrowdTriggerEvent(_SndgEvent_aCrowdEvents[_SndgEvent_uCrowdEventStep], player->mIdBytes[2]);
        }
        break;
    }
    case 104:
        SndgSfxPlay(64, &p->mPos);
        if (MiniGameGetType()) {
            PlyrInfo_t *player = PlyrRefGetPlayer(&p->mUnknown0);
            if (!_SndgEvent_bMusicHold) SndgMusicSetMode(7);
            SndgCrowdTriggerEvent(6, player->mIdBytes[2]);
            _SndgEvent_bMusicMode7 = 1;
        }
        break;
    case 105:
        if (MiniGameGetType()) {
            PlyrInfo_t *player = PlyrRefGetPlayer(&p->mUnknown0);
            // FAKEMATCH: the hold flag is cleared in both arms instead of once after the if; same stores
            if (!_SndgEvent_bMusicHold || SndgMusicGetMode() == 7) {
                SndgMusicSetMode(8);
                _SndgEvent_bMusicHold = 0;
            } else _SndgEvent_bMusicHold = 0;
            SndgCrowdTriggerEvent(7, player->mIdBytes[2]);
            _SndgEvent_bMusicMode7 = 0;
        }
        break;
    case 175:
        _SndgEvent_uTackleLightVariant = (_SndgEvent_uTackleLightVariant + 1) % 2;
        SndgSfxPlay(_SndgEvent_uTackleLightVariant + 10, &p->mPos);
        break;
    case 43: SndgEventPlayVariant24(&p->mPos); break;
    case 37: {
        unsigned int amount = p->mUnknown10.mValue;
        int state = p->mUnknown14;
        int previous = p->mUnknown18;
        SndgFadeOutChannelGroup();
        PlyrInfo_t *player = PlyrRefGetPlayer(&p->mUnknown0);
        int id;
        if (((unsigned int)state <= 1 || state == 3 || state == 5 || state == 7) &&
            ((unsigned int)previous <= 1 || previous == 3 || previous == 5 || previous == 7)) {
            if (!((float)amount <= gPlyrMoveFwdSpeed * 12577.6396484375f)) {
                _SndgEvent_uTackleHeavyVariant = (_SndgEvent_uTackleHeavyVariant + 1) % 2;
                id = _SndgEvent_uTackleHeavyVariant + 6;
            } else if ((float)amount > gPlyrMoveFwdSpeed * 3144.409912109375f) {
                _SndgEvent_uTackleMediumVariant = (_SndgEvent_uTackleMediumVariant + 1) % 2;
                id = _SndgEvent_uTackleMediumVariant + 8;
            } else {
                _SndgEvent_uTackleLightVariant = (_SndgEvent_uTackleLightVariant + 1) % 2;
                id = _SndgEvent_uTackleLightVariant + 10;
            }
        } else {
            if (!((float)amount <= gPlyrMoveFwdSpeed * 12577.6396484375f)) {
                _SndgEvent_uTackleMediumVariant = (_SndgEvent_uTackleMediumVariant + 1) % 2;
                id = _SndgEvent_uTackleMediumVariant + 8;
            } else {
                _SndgEvent_uTackleLightVariant = (_SndgEvent_uTackleLightVariant + 1) % 2;
                id = _SndgEvent_uTackleLightVariant + 10;
            }
        }
        SndgSfxPlay(id, &p->mPos);
        if ((unsigned int)(id - 6) <= 1) {
            SndgSpchSetPlayFlags(4);
            if (!SndgSfxIsPlaying(60)) SndgSfxPlay(60, &p->mPos);
            SndgEventQueueDelayed(&p->mPos);
        }
        if ((unsigned int)(id - 10) > 1) {
            int eligible = 0;
            if (player && (player->mFlags & 0x10000000)) {
                if (!(player->mMotion.mPos.mY >= ScrmGetBallSpot().mY)) {
                    if (PlayAlignHasSlots(PlayBookGetPlay(ScrmGetSnapOffense()))) eligible = BallGetCurrentHolder() == player;
                }
            }
            if (eligible) SndgCrowdTriggerEvent(8, player->mIdBytes[2]);
        }
        break;
    }
    case 124: ScrmGetPlayResult(); break;
    case 139:
        SndgEventSetSfx5Volume(50);
        SndgAmbObjStop(4, (unsigned char)p->mUnknown18);
        if (_SndgEvent_bMusicMode7) {
            SndgMusicSetMode(8);
            _SndgEvent_bMusicMode7 = 0;
        }
        break;
    case 14: case 21: case 38: case 71: case 91: case 93: case 99: case 111: case 121: case 122: break;
    // FAKEMATCH: the empty case labels 0, 1, 16 and 19 leave no compare in the target; they only
    // balance the compare tree like the target's (root 75, then 37 and 102) and change no result
    case 0: case 1: case 16: case 19: break;
    }
}

void SndgEventProcessInPlay(AudmonEvent_t *p)
{
    if (!ScrmGetDown()) return;
    switch (p->mType) {
    case 117: _SndgEvent_bEvent117 = 1; break;
    case 118: SyncRandGetRange(1, 2); break;
    case 116: {
        unsigned char side = ((unsigned char *)&p->mUnknown10)[3];
        if (GameModeTypeGet() == 11 && MiniGameGetType() == 15) break;
        if (side != ScrmGetOffenseTeam()) break;
        if (SndgSfxIsPlaying(66) || SndgSfxIsPlaying(67)) break;
        _SndgEvent_uSfx66Variant = (_SndgEvent_uSfx66Variant + 1) % 2;
        if (_SndgEvent_uSfx66Variant == 0) SndgSfxPlay(66, 0);
        else SndgSfxPlay(67, 0);
        break;
    }
    case 140:
        if (GameModeTypeGet() == 11 && MiniGameGetType() == 15) break;
        SndgSfxStop(66);
        SndgSfxStop(67);
        SndgSfxPlay(65, &p->mPos);
        break;
    }
}

void SndgEventCycleCrowdBanks(void)
{
    if (!_SndgEvent_bBankCycling) return;
    if (_SndgEvent_bCrowdBankToggle) {
        unsigned char id;
        int busy;
        do {
            _SndgEvent_uCrowdBankA = (_SndgEvent_uCrowdBankA + 1) % 30;
            id = _SndgEvent_uCrowdBankA;
            busy = SndgIsBankIndexLoaded(4, id);
        } while (busy);
        SndgRequestBank(3, id, 0);
        _SndgEvent_bCrowdBankToggle = busy;
    } else {
        unsigned char id;
        do {
            _SndgEvent_uCrowdBankB = (_SndgEvent_uCrowdBankB + 1) % 30;
            id = _SndgEvent_uCrowdBankB;
        } while (SndgIsBankIndexLoaded(3, id));
        SndgRequestBank(4, id, 0);
        _SndgEvent_bCrowdBankToggle = 1;
    }
    _SndgEvent_uCrowdExtraBank = (_SndgEvent_uCrowdExtraBank + 1) % 10;
    SndgRequestBank(5, _SndgEvent_uCrowdExtraBank + 30, 0);
}

void SndgEventCycleBanks145(void)
{
    if (!_SndgEvent_bBankCycling) return;
    if ((_SndgEvent_uSfx18Variant + 1) % 6 <= 2) {
        int id;
        do {
            _SndgEvent_uBank145StepA = (_SndgEvent_uBank145StepA + 1) % 10;
            id = _SndgEvent_uBank145StepA + 145;
        } while (SndgIsBankIndexLoaded(14, id));
        SndgRequestBank(13, id, 0);
    } else {
        int id;
        do {
            _SndgEvent_uBank145StepB = (_SndgEvent_uBank145StepB + 1) % 10;
            id = _SndgEvent_uBank145StepB + 145;
        } while (SndgIsBankIndexLoaded(13, id));
        SndgRequestBank(14, id, 0);
    }
}

void SndgEventLoadFormationBank(void)
{
    if (!_SndgEvent_bBankCycling) return;
    PlayBookFormation_t *p = PlayBookGetFormation(ScrmGetDefenseTeam());
    unsigned int count = 0;
    for (int i = 0; i < 7; ++i) {
        float x = p->mUnknown8.mUnknown84[0][i].mUnknown10.mX;
        float y = p->mUnknown8.mUnknown84[0][i].mUnknown10.mY;
        if (!(x <= -6.0f) && !(x >= 6.0f) && !(y >= 3.0f)) ++count;
    }
    int id;
    if (count > 2) id = SyncRandBitPoolDraw(_SndgEvent_iFormationPoolLarge) + 40;
    else if (count > 1) id = SyncRandBitPoolDraw(_SndgEvent_iFormationPoolMedium) + 56;
    else id = SyncRandBitPoolDraw(_SndgEvent_iFormationPoolSmall) + 72;
    SndgRequestBank(6, id, 0);
}

void SndgEventCycleBanks77(void)
{
    if (_SndgEvent_bBankCycling) {
        _SndgEvent_uBank77Step = (_SndgEvent_uBank77Step + 1) % 5;
        SndgRequestBank(7, _SndgEvent_uBank77Step + 77, 0);
    }
}

void SndgEventLoadLevelBank(void)
{
    int base = 118;
    if (_SndgEvent_bBankCycling) {
        switch (StadiumGetVenue()) {
        case 3: base = 133; break;
        case 9: base = 121; break;
        case 4: base = 130; break;
        case 6: base = 139; break;
        case 7: base = 139; break;
        case 8: base = 139; break;
        case 10: base = 127; break;
        case 0: case 5: case 11: base = 136; break;
        case 2: break;
        // FAKEMATCH: case 1 repeats the initial base 118 and leaves no compare in the target; it only shapes the dispatch tree
        case 1: base = 118; break;
        }
        _SndgEvent_uLevelBankStep = (_SndgEvent_uLevelBankStep + 1) % 3;
        SndgRequestBank(8, base + _SndgEvent_uLevelBankStep, 0);
    }
}

void SndgEventSetReplayKind(int value)
{
}

void SndgEventReloadCrowdBanks(void)
{
    if (!SndgIsInit()) return;
    if (_SndgEvent_bBankCycling) {
        switch (_SndgEvent_iCrowdReloadMode) {
        case 0: {
            SndgNullUpdate();
            unsigned char id;
            _SndgEvent_uCrowdBankA = SyncRandBitPoolDraw(_SndgEvent_iCrowdBankPool);
            id = _SndgEvent_uCrowdBankA;
            while (SndgIsBankIndexLoaded(3, id)) {
                _SndgEvent_uCrowdBankA = SyncRandBitPoolDraw(_SndgEvent_iCrowdBankPool);
                id = _SndgEvent_uCrowdBankA;
            }
            if (MiniGameGetType()) {
                while (!SndgIsBankReady(3)) {
                    if (FileHostCheckActive()) FileDebugProcess();
                    SndService();
                }
            }
            SndgRequestBank(3, id, 0);
            _SndgEvent_uCrowdBankB = SyncRandBitPoolDraw(_SndgEvent_iCrowdBankPool);
            id = _SndgEvent_uCrowdBankB;
            while (SndgIsBankIndexLoaded(4, id)) {
                _SndgEvent_uCrowdBankB = SyncRandBitPoolDraw(_SndgEvent_iCrowdBankPool);
                id = _SndgEvent_uCrowdBankB;
            }
            if (MiniGameGetType()) {
                while (!SndgIsBankReady(4)) {
                    if (FileHostCheckActive()) FileDebugProcess();
                    SndService();
                }
            }
            SndgRequestBank(4, id, 0);
            break;
        }
        case 1: case 2: SndgNullUpdate(); break;
        }
    }
    _SndgEvent_iCrowdReloadMode = 3;
}

void SndgEventOnReplayCase1(void)
{
}

void SndgEventOnReplayCase2(void)
{
}

void SndgEventLoadTeamBanks(void)
{
    int side = ScrmGetOffenseTeam();
    unsigned char value = 0;
    unsigned short index = 0;
    unsigned int count = ScrmGetTeamPlayerCount(side);
    for (; index < count; ++index) {
        PlyrInfo_t *p = PlyrGet(side, index);
        if (!p->mUnknown2914) { value = p->mUnknown2912; break; }
    }
    _SndgEvent_uTeamBankVariant = (_SndgEvent_uTeamBankVariant + 1) % 3;
    int id, other;
    if (!ScrmGetOffenseTeam()) {
        if (value <= 2) { id = _SndgEvent_uTeamBankVariant + 85; other = _SndgEvent_uTeamBankVariant + 100; }
        else { id = _SndgEvent_uTeamBankVariant + 82; other = _SndgEvent_uTeamBankVariant + 94; }
    } else {
        if (value <= 2) { id = _SndgEvent_uTeamBankVariant + 91; other = _SndgEvent_uTeamBankVariant + 112; }
        else { id = _SndgEvent_uTeamBankVariant + 88; other = _SndgEvent_uTeamBankVariant + 106; }
    }
    SndgRequestBank(2, id, 0);
    SndgRequestBank(16, other, 0);
}

void SndgEventPostBallContact(PlyrInfo_t *p, Ball_t *ball)
{
    Vec3_t pos, velocity;
    FieldPoint_t delta;
    BallGetPosition(ball, &pos);
    int nearby = 0;
    BallGetVelocity(ball, &velocity);
    if (p->mIdBytes[3] == 1) {
        Vec2Sub(&delta, &pos, &p->mMotion);
        nearby = Vec2Magnitude(&delta) < 0.3f;
    }
    AudmonEventPostArgs(28, &pos, (unsigned int)(Vec3Magnitude(&velocity) * 65536.0f), nearby, ball->mState.mIndex);
}

void SndgEventPostBallValue(int *value, Ball_t *ball)
{
    Vec3_t pos;
    BallGetPosition(ball, &pos);
    AudmonEventPostId(29, &pos, *value, 0, 0, ball->mState.mIndex);
}

void SndgEventPostRecord(void *record)
{
    SndgEventRecord_t *p = (SndgEventRecord_t *)record;
    Vec3_t pos;
    pos.mX = p->mUnknownC;
    pos.mY = p->mUnknown10;
    pos.mZ = 0.0f;
    if (_SndgEvent_bPostRecords) AudmonEventPostId((unsigned short)(p->mUnknown14 + 137), &pos, p->mUnknown0, p->mUnknown4, p->mUnknown8, 0);
}

void SndgEventInitRandom(void)
{
    _SndgEvent_iCrowdBankPool = SyncRandBitPoolNew(1, 30);
    _SndgEvent_iRandomPool1 = SyncRandBitPoolNew(1, 10);
    _SndgEvent_iFormationPoolLarge = SyncRandBitPoolNew(1, 16);
    _SndgEvent_iFormationPoolMedium = SyncRandBitPoolNew(1, 16);
    _SndgEvent_iFormationPoolSmall = SyncRandBitPoolNew(1, 5);
    _SndgEvent_iRandomPool5 = SyncRandBitPoolNew(1, 5);
    _SndgEvent_iRandomPool6 = SyncRandBitPoolNew(1, 3);
    _SndgEvent_iRandomPool7 = SyncRandBitPoolNew(1, 10);
    _SndgEvent_iRandomPool8 = SyncRandBitPoolNew(1, 13);
    _SndgEvent_uCrowdBankB = 1;
    _SndgEvent_uLightHitVariant = 0;
    _SndgEvent_uHeavyHitVariant = 0;
    _SndgEvent_uFootstepVariant = 0;
    _SndgEvent_uTackleHeavyVariant = 0;
    _SndgEvent_uTackleMediumVariant = 0;
    _SndgEvent_uTackleLightVariant = 0;
    _SndgEvent_uUnusedVariant = 0;
    _SndgEvent_uBankCycleStep = 0;
    _SndgEvent_uCrowdBankA = 0;
    _SndgEvent_uSfx66Variant = 0;
    _SndgEvent_uTeamBankVariant = 0;
}

void SndgEventFreeRandom(void)
{
    SyncRandBitPoolDelete(_SndgEvent_iCrowdBankPool);
    SyncRandBitPoolDelete(_SndgEvent_iRandomPool1);
    SyncRandBitPoolDelete(_SndgEvent_iFormationPoolLarge);
    SyncRandBitPoolDelete(_SndgEvent_iFormationPoolMedium);
    SyncRandBitPoolDelete(_SndgEvent_iFormationPoolSmall);
    SyncRandBitPoolDelete(_SndgEvent_iRandomPool5);
    SyncRandBitPoolDelete(_SndgEvent_iRandomPool6);
    SyncRandBitPoolDelete(_SndgEvent_iRandomPool7);
    SyncRandBitPoolDelete(_SndgEvent_iRandomPool8);
}

void SndgEventUpdatePatch(void)
{
    if (_SndgEvent_iPatchHandle != 0x7FFFFFFF && SndPatchOver(_SndgEvent_iPatchHandle)) _SndgEvent_iPatchHandle = 0x7FFFFFFF;
}

void SndgEventNull(void)
{
}

void SndgEventPlayReplaySfx(int id)
{
    SndgSfxPlayVolume(_SndgEvent_uReplaySfxStep + id, 0, 127);
    if (++_SndgEvent_uReplaySfxStep > 2) _SndgEvent_uReplaySfxStep = 2;
}

int SndgEventPlayVariant18(Vec3_t *pos)
{
    unsigned int step = SyncRandGetRange(1, 2) + 1;
    _SndgEvent_uSfx18Variant = (_SndgEvent_uSfx18Variant + step) % 6;
    return SndgSfxPlay(_SndgEvent_uSfx18Variant + 18, pos);
}

int SndgEventPlayVariant24(Vec3_t *pos)
{
    unsigned int step = SyncRandGetRange(1, 2) + 1;
    _SndgEvent_uSfx24Variant = (_SndgEvent_uSfx24Variant + step) % 4;
    return SndgSfxPlay(_SndgEvent_uSfx24Variant + 24, pos);
}

void SndgEventUpdateDelayed(void)
{
    if (_SndgEvent_iDelayedTime > 0 && SysGetSystemTime() >= (unsigned int)_SndgEvent_iDelayedTime) {
        _SndgEvent_uDelayedSfxVariant = (_SndgEvent_uDelayedSfxVariant + 1) % 6;
        _SndgEvent_iDelayedTime = -1;
        SndgSfxPlay(_SndgEvent_uDelayedSfxVariant + 28, &_SndgEvent_DelayedPos);
    }
}

void SndgEventQueueDelayed(Vec3_t *pos)
{
    if (_SndgEvent_iDelayedTime == -1) {
        _SndgEvent_iDelayedTime = SysGetSystemTime() + 6;
        _SndgEvent_DelayedPos.mX = pos->mX;
        _SndgEvent_DelayedPos.mY = pos->mY;
        _SndgEvent_DelayedPos.mZ = pos->mZ;
    }
}

int SndgEventPlaySfx34(Vec3_t *p)
{
    _SndgEvent_uSfx34Variant = 0;
    return SndgSfxPlay(34, p);
}

int SndgEventPlaySfx35(Vec3_t *p)
{
    _SndgEvent_uSfx35Variant = 0;
    return SndgSfxPlay(35, p);
}

void SndgEventSetSfx34Volume(void)
{
    SndgSfxSetVolume(_SndgEvent_uSfx34Variant + 34, 100, 0);
}

int SndgEventPlayGroup(int id, Vec3_t *pos)
{
    if (++_SndgEvent_auGroupVariant[id] >= _SndgEvent_aSfxGroups[id][1]) _SndgEvent_auGroupVariant[id] = 0;
    return SndgSfxPlay(_SndgEvent_aSfxGroups[id][0] + _SndgEvent_auGroupVariant[id], pos);
}

int SndgEventPlayGroupVolume(int id, Vec3_t *pos, unsigned int volume)
{
    if (++_SndgEvent_auGroupVariant[id] >= _SndgEvent_aSfxGroups[id][1]) _SndgEvent_auGroupVariant[id] = 0;
    int sound = _SndgEvent_aSfxGroups[id][0] + _SndgEvent_auGroupVariant[id];
    return SndgSfxPlayVolume(sound, pos, (unsigned char)((volume * SndgSfxGetVolume(sound)) / 100));
}

int SndgEventGetFootstepSfx(int unused, int value)
{
    int result = 36;
    int choice = SyncRandGetRange(1, 2);
    switch (value) {
    case 2: case 4: result = choice ? 36 : 38; break;
    case 1: case 10: result = 40; break;
    case 9: break;
    // FAKEMATCH: the empty surface labels 0 and 15 sit on the default arm; they only shape the
    // compare tree (the bounds checks after 1 and 10) and change no result
    case 0: case 15:
    default: result = 38; break;
    }
    return result;
}

int SndgEventGetSurfaceHitSfx(int a, int value)
{
    switch (value) {
    case 10:
        return 108;
    case 9:
        return 111;
    // FAKEMATCH: the empty surface labels 0, 1 and 15 sit on the default arm; they only shape the
    // compare tree (root 3, then 10, then 9) and change no result
    case 0:
    case 1:
    case 15:
    case 3:
    default:
        return 105;
    }
}

int SndgEventGetSurfaceSfx(int value)
{
    int result = 42;
    switch (value) {
    case 2:
    case 3:
        // FAKEMATCH: compiled-out assert in form; its loop notes let jump optimization move the
        // left half of the compare tree after the right half, as the target lays it out
        do { } while (0);
        break;
    case 4:
    case 6:
        result = 43;
        break;
    case 0:
    case 1:
    case 8:
        result = 44;
        break;
    // FAKEMATCH: the empty case labels 9 and 10 (surface ids that already reach the default 44)
    // leave no compare in the target; they only move the compare tree root to 4 and change no result
    case 9:
    case 10:
    default:
        result = 44;
        break;
    }
    return result;
}

void SndgEventSetCrowdCycle(int value)
{
    _SndgEvent_bCrowdCycle = value;
}

void SndgEventSetMusicHold(int value)
{
    _SndgEvent_bMusicHold = value;
}

}
