/* Starts up and shuts down in-game audio for the SndgIG module: sound banks, crowd, ambience, the
   game-event callback and the in-game speech (commentary) system, in a fixed order. */

#include "game/AudmonEvent.h"
#include "game/GameModeType.h"
#include "game/SndgCrowd.h"

struct SndgConfig_t;

extern "C" {
void SndgAmbInit(void);
void SndgAmbShutdown(void);
void SndgAmbPostCue(int type);
void SndgInit(SndgConfig_t *pInit);
void SndgShutdown(void);
void SndgChannelsCreateStreams(int withThird);
void SndgChannelsDestroyStreams(void);
void SndgApplyVolumeOptions(void);
void SndgEventInit(void);
void SndgEventShutdown(void);
void SndgEventLoadLevelBank(void);
void SndgEventPostRecord(void *pRecord);
void SndgEventInitRandom(void);
void SndgEventFreeRandom(void);
void SndgEventSetMusicHold(int value);
void SpchIGInit(void);
void SpchIGShutdown(void);
int StadiumHasCrowd(void);
void GameEventAddListener(void (*pCallback)(void *));
int GameInfoGetTeamIds(int *pA, int *pB);
void ResTrackLabel(const char *pText);

extern SndgConfig_t gSndgIGConfig;
}

static int _SndgIG_iReserved;

extern "C" void SndgIGLogStartupInfo(void)
{
    char s0[19];
    char s1[19];
    char s2[17];
    char s3[17];
    char s4[25];
    char s5[25];
    int a;
    int b;

    a = 0;
    b = 0;
    s0[sizeof(s0) - 1] = 0;
    s1[sizeof(s1) - 1] = 0;
    s2[sizeof(s2) - 1] = 0;
    s3[sizeof(s3) - 1] = 0;
    s4[sizeof(s4) - 1] = 0;
    s5[sizeof(s5) - 1] = 0;
    GameInfoGetTeamIds(&a, &b);
}

extern "C" void SndgIGInitAudio(void)
{
    SndgInit(&gSndgIGConfig);
    _SndgIG_iReserved = 0;
    AudmonEventStartInGame();
    GameEventAddListener(SndgEventPostRecord);
    SndgChannelsCreateStreams(GameModeTypeGet() == 11);
    SndgAmbInit();
    SndgAmbPostCue(0);
    if (StadiumHasCrowd()) {
        SndgCrowdTriggerEvent(0, 0);
    }
    SndgEventInit();
    SndgEventInitRandom();
    SndgEventSetMusicHold(0);
    SndgIGLogStartupInfo();
    SndgApplyVolumeOptions();
    SndgEventLoadLevelBank();
    ResTrackLabel("SpchIGInitStart");
    SpchIGInit();
    ResTrackLabel("SpchIGInitFinish");
}

extern "C" void SndgIGShutdownAudio(void)
{
    SpchIGShutdown();
    SndgAmbShutdown();
    SndgEventShutdown();
    SndgEventFreeRandom();
    SndgChannelsDestroyStreams();
    SndgShutdown();
}
