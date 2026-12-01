#ifndef GAME_STYLE_TRACKER_H
#define GAME_STYLE_TRACKER_H

/* Style awards, combinations and Gamebreaker meter events. */
struct PlyrInfo_t;
struct GameEventRecord_t;
struct AudmonEvent_t;

extern "C" {
typedef void (*StyleAwardCallback)(int, int, const char *, int, int, int, int);
unsigned short StyleTrackerGetEventCount(int side, int index);
float StyleTrackerGetMeterFraction(int side);
void StyleTrackerSetMeter(int side, int value, int arg);
void StyleTrackerSetMeterFraction(int side, float t, int arg);
int StyleTrackerGetTotal(int side);
void StyleTrackerSetTotal(int side, int value);
int StyleTrackerGetWinner();
void StyleTrackerOnTouchdown(void);
void StyleTrackerOnCarrierStopped(float a);
void StyleTrackerOnSafety(void);
void StyleTrackerOnTackle(PlyrInfo_t *p, float a);
void StyleTrackerOnBrokenTackle(PlyrInfo_t *p);
void StyleTrackerOnTackleContest(int flag, PlyrInfo_t *p);
void StyleTrackerOnTurnoverOnDowns(void);
void StyleTrackerOnTouchback(int flag);
void StyleTrackerOnFirstDown(void);
void StyleTrackerOnStyleFirstDown(void);
void StyleTrackerOnConversion(void);
void StyleTrackerOnDefensiveConversion(void);
void StyleTrackerOnFailedConversion(void);
void StyleTrackerOnFumbleRecovery(PlyrInfo_t *p);
void StyleTrackerOnFumble(PlyrInfo_t *p, int team);
void StyleTrackerRefreshUserPlayers(void);
void StyleTrackerOnPumpFake(PlyrInfo_t *p);
void StyleTrackerSetStylePassPending(unsigned char flag);
void StyleTrackerSetPassSubtype(int value);
void StyleTrackerBeginStiffArm(int flag);
void StyleTrackerResolveStiffArm(PlyrInfo_t *p, int flag);
void StyleTrackerBeginJuke(PlyrInfo_t *p, int kind);
void StyleTrackerFinishJuke(PlyrInfo_t *p);
void StyleTrackerBeginSpin(PlyrInfo_t *p, int kind, unsigned char flag);
void StyleTrackerFinishSpin(PlyrInfo_t *p);
void StyleTrackerOnMoveResult(int value);
void StyleTrackerBeginPumpInteraction(void);
int StyleTrackerUpdateRun(int active, int a, int b);
void StyleTrackerAwardDive(PlyrInfo_t *p, int kind, unsigned char flag);
void StyleTrackerBeginHurdle(PlyrInfo_t *p, int kind, unsigned char flag);
void StyleTrackerFinishHurdle(PlyrInfo_t *p);
void StyleTrackerSetCatchFlags(int a, int b, unsigned char c);
void StyleTrackerAwardCatch(PlyrInfo_t *p);
void StyleTrackerOnCarrierContact(PlyrInfo_t *p);
void StyleTrackerOnInterception(int a, PlyrInfo_t *p);
void StyleTrackerBeginPitch(int flag, PlyrInfo_t *p);
void StyleTrackerFinishPitch(int team, int a, int b);
void StyleTrackerEndDefensiveMove(PlyrInfo_t *p);
void StyleTrackerOnCarrierActionTwo(PlyrInfo_t *p);
void StyleTrackerOnCarrierActionFive(PlyrInfo_t *p);
void StyleTrackerOnActionThree(void);
void StyleTrackerAwardHotspot(PlyrInfo_t *p, unsigned int count, int changed);
void StyleTrackerAwardStrip(int team);
void StyleTrackerOnActionFour(void);
void StyleTrackerEndPlay(void);
void StyleTrackerHandleGameEvent(GameEventRecord_t *pRecord);
void StyleTrackerHandleAudioEvent(AudmonEvent_t *pRecord);
void StyleTrackerReset(void);
void StyleTrackerInit(void);
void StyleTrackerResetDefaults();
void StyleTrackerSetEnabled(int a);
unsigned char StyleTrackerGetCatchStreak(int team);
void StyleTrackerMarkCatchOpportunity(int team);
unsigned char StyleTrackerGetStyleCatchStreak(int team);
unsigned int StyleTrackerAddProfilePoints(int side, unsigned int value);
void StyleTrackerSetAwardCallback(StyleAwardCallback a);
}

#endif
