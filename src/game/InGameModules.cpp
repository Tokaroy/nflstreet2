/* The in-game modules: the 60 flow modules (animation, ball, players, camera, collision,
   effects, sound, replay, play book and the rest) that the in-game group starts and stops
   around a game. Each module names itself, lists the modules it depends on and sets up or
   tears down its subsystem; the file's static initializer builds every module object and
   its dependency table. */
#include "game/InGameModules.h"
#include "game/StyleTracker.h"
#include "game/GameObjList.h"
#include "game/GameState.h"
#include "game/GameVpt.h"
#include "game/InGame.h"
#include "game/GameModules.h"
#include "game/SysModules.h"
#include "game/SndgCrowd.h"
#include "game/SndgPathfinder.h"
#include "game/Collide.h"
#include "game/BigObjInst.h"
#include "game/PauseMenu.h"
#include "game/Ball.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/TDbCompilePerformOp.h"
#include "game/DefPred.h"

extern "C" {
extern void *gpReplay;
extern void *gLevelData;

void VptManagerInit(void);
void VptManagerShutdown(void);
void *ReplayCreate(void);
void ReplayDestroy(void *p);
void ReplayBufferInit(void);
void ReplayChannelsInit(int a);
void PlyrMgrRegister(int a);
void PlyrMgrReset(void);
void PlyrMgrEmptyPass(void);
int PlyrObjsCreate(unsigned short count, int a, int b);
int PlyrObjsDestroy(int a);
void PlyrObjsRegisterState(void);
void BigObjSetupBigObjects(int a, int b);
void BigObjShutdownObjects(int a);
void BigObjCreateAnimBall(int a);
void BigObjAddAllObjects(int a);
void BigObjRegisterSave(void);
void DivotInit(void);
void DivotReplayRegister(void);
void FieldArrowInit(int a);
void FieldArrowShutdown(void);
void EnvObjAddObjType(int a);
void PlyrNameTagReadTextColor(void);
void BigObjAnimRegisterHandlers(void);
void PhysAddPlayers(void);
void PhysAddBall(void);
int LevelGetObjectCount(void);
void SndgReplayInit(void);
void SndgReplayShutdown(void);
void SndgReplayRegister(void);
void SndgIGInitAudio(void);
void SndgIGShutdownAudio(void);
unsigned char PortDbCountSidePlayers(int a);
void PlayerAnimSysInit(int a);
void PlayerAnimSysShutdown(int a);
void PlayerAnimLoadInGameFiles(void);
void AnmsSysInit(void);
void AnmsSysShutdown(void);
void AnimPlaybackSysInit(void *p);
void AnimPlaybackSysShutdown(void);
void CatchSysInit(void);
void CatchSysShutdown(void);
void CatchUpInit(void);
void CatchUpShutdown(void);
void GameClockInit(int a, int b);
void GameClockStopTimer(int a);
void StadiumInit(void);
void StadiumShutdown(void);
void GamebreakerInit(void);
void GamebreakerShutdown(void);
void GameSkillInit(void);
void GameSkillShutdown(void);
void GamePlayInit(float a);
void GamePlayShutdown(void);
void HotRtInit(void);
void HotRtShutdown(void);
void ResHoldInit(int a, int b);
void ResHoldShutdown(void);
void CallbackListInit(int a);
void CallbackListShutdown(void);
void PlayMotionInit(void);
void PlayMotionShutdown(void);
void GameEventInit(void);
void GameEventShutdown(void);
void PenaltyCallInit(void);
void PenaltyCallShutdown(void);
void PlyrRegisterRatingsChannel(void);
void PlyrCtrlInit(int a);
void PlyrCtrlShutdown(void);
void PlyrCtrlLoadPadTeams(void);
void TimedSlotsInit(int a);
void TimedSlotsShutdown(void);
void PracticeStateInit(void);
void PracticeStateShutdown(void);
void SortListReset(void);
void FieldCreateObjects(int a);
void FieldDestroyObjects(int a);
void SurfaceComputeFractions(void *p);
int GameInfoGetTeamIds(int *pA, int *pB);
void TurboInit(unsigned char a, unsigned char b);
void TurboShutdown(void);
void TurboResetMeters(unsigned char a, unsigned char b);
void PlyrAnimReplayRegister(void);
void PlyrStateQueueInit(int a);
void PlyrStateQueueShutdown(void);
void AssignInputInit(int a);
void AssignInputShutdown(void);
void AssignZoneShiftInit(void);
void AssignZoneShiftShutdown(void);
void AssignEngageSysInit(void);
void AssignEngageSysShutdown(void);
void AssignPlayInfoInit(void);
void AssignPlayInfoShutdown(void);
void AssignPursueInit(int a);
void AssignPursueShutdown(void);
void CamGameStart(void *pObject);
void CollTypesRegister(void);
void CollTypesUnregister(void);
void StatcollStart(void);
void ParticleSysInit(int a);
void ParticleSysShutdown(int a);
void ParticleSysReplayRegister(void);
void ParticlesInit(void);
void ParticlesShutdown(void);
void ScreenTintInit(int a);
void ScreenTintShutdown(int a);
void PassIconStateStart(void);
int MiniGameIsEnabled(void);
int MiniGameStart(void);
void MiniGameStop(void);
int MiniGameGetType(void);
int TutorialIsActive(void);
void TutorialLessonStart(void);
void TutorialLessonStop(void);
void RouteArrowSysInit(int a);
void RouteArrowSysShutdown(void);
void PlaModelSetLodMode(int a);
void PlaModelInitPlayerModels(void);
void PlaModelResetPlayerModels(void);
void PlaModelInitMorphHead(int a, int b);
void PlaModelFreeMorphHead(void);
void PlaTexCacheInit(int a);
void PlaTexCacheLoadDefaults(void);
void PlaTexCacheShutdown(void);
void EnvSkyObjCreate(void *pOwner);
void EnvSkyObjDestroy(void *pOwner);
void PlyrStarRegisterReplay(void);
void PlayArtMemInit(void *p);
void PlayArtMemShutdown(void);
void PlayBookPostInit(void);
void PlayBookAlloc(void);
void PlayBookClear(void);
void PlayBookLoadAudibleTable(void);
void PlayBookOpenAndRegister(int a, int b, int c, int d, int e, int f, int g, int h);
void PlayBookReopen(int a, int b, int c, int d, int e, int f, int g);
void PlayBookCloseDatabases(int a);
void PlayTrackInit(void);
void PlayTrackShutdown(void);
void ScrmLoadFieldDimensions(void);
int ScrmGetGameTime(void);
void SubDepthInit(void);
void SubDepthShutdown(void);
void BannerAlloc(void);
void BannerClearAll(void);
void CoinTossAllocState(void);
void CoinTossClearState(void);
void TeamLogoTintMatchup(int a, int b);
void TeamLogoInit(void);
void TeamLogoShutdown(void);
void FldObjAddObjType(int a);
void LevelLightsInit(void);
void PlyrRenderSetViewport(Viewport_t *pObject);
void SimpShadowInit(void);
void SimpShadowShutdown(void);
int ResSync(int a);
void ResTrackLabel(const char *pText);
void VptFlushObjectTrashSync(void);
void LLLightAttachViewport(Viewport_t *pObject);
void LLLightDetachViewport(Viewport_t *pObject);
}

static ModuleDependency sAnimintfDependencies[] = { GetAnimData(), GetGameState(), 0 };
Animintf gAnimintf;

ModuleDependency *Animintf::GetDependencies() { return sAnimintfDependencies; }
ModuleDependency *Animintf::GetLinks() { return 0; }
const char *Animintf::GetName() { return "Animintf"; }

int Animintf::Init()
{
    PlayerAnimSysInit(1);
    PlayerAnimLoadInGameFiles();
    return 1;
}

int Animintf::Shutdown()
{
    PlayerAnimSysShutdown(0);
    return 1;
}

static ModuleDependency sAnimScriptManDependencies[] = { GetGameState(), 0 };
AnimScriptMan gAnimScriptMan;

ModuleDependency *AnimScriptMan::GetDependencies() { return sAnimScriptManDependencies; }
ModuleDependency *AnimScriptMan::GetLinks() { return 0; }
const char *AnimScriptMan::GetName() { return "AnimScriptMan"; }

int AnimScriptMan::Init()
{
    AnmsSysInit();
    return 1;
}

int AnimScriptMan::Shutdown()
{
    AnmsSysShutdown();
    return 1;
}

static ModuleDependency sArrowDependencies[] = { GetGameObjList(), GetGameState(), GetLight(), 0 };
Arrow gArrow;

ModuleDependency *Arrow::GetDependencies() { return sArrowDependencies; }
ModuleDependency *Arrow::GetLinks() { return 0; }
const char *Arrow::GetName() { return "Arrow"; }

int Arrow::Init()
{
    RouteArrowSysInit(GameObjList::GetListHandle());
    FieldArrowInit(GameObjList::GetListHandle());
    return 1;
}

int Arrow::Shutdown()
{
    RouteArrowSysShutdown();
    FieldArrowShutdown();
    return 1;
}

static ModuleDependency sAssDependencies[] = { GetGameState(), GetAnimintf(), GetAssJoy(), 0 };
Ass gAss;

ModuleDependency *Ass::GetDependencies() { return sAssDependencies; }
ModuleDependency *Ass::GetLinks() { return 0; }
const char *Ass::GetName() { return "Ass"; }

int Ass::Init()
{
    PlyrStateQueueInit(33);
    AssignZoneShiftInit();
    return 1;
}

int Ass::Shutdown()
{
    AssignZoneShiftShutdown();
    PlyrStateQueueShutdown();
    return 1;
}

static ModuleDependency sAssJoyDependencies[] = { GetGameState(), GetContext(), 0 };
AssJoy gAssJoy;

ModuleDependency *AssJoy::GetDependencies() { return sAssJoyDependencies; }
ModuleDependency *AssJoy::GetLinks() { return 0; }
const char *AssJoy::GetName() { return "AssJoy"; }

int AssJoy::Init()
{
    AssignInputInit(10);
    return 1;
}

int AssJoy::Shutdown()
{
    AssignInputShutdown();
    return 1;
}

static ModuleDependency sBallDependencies[] = { GetGameObjList(), GetGameState(), GetLight(), GetShadows(), GetStaData(), GetPlyr(), GetCld(), GetEffects(), GetSimpShadow(), GetBigObj(), 0 };
Ball gBall;

ModuleDependency *Ball::GetDependencies() { return sBallDependencies; }
ModuleDependency *Ball::GetLinks() { return 0; }
const char *Ball::GetName() { return "Ball"; }

int Ball::Init()
{
    int mode = 1;

    if (MiniGameGetType() == 1) {
        mode = 3;
    }
    BallsStart(mode);
    BallsCreateModels(GameObjList::GetListHandle());
    PhysAddBall();
    BigObjCreateAnimBall(GameObjList::GetListHandle());
    return 1;
}

int Ball::Shutdown()
{
    BallsDestroyModels(GameObjList::GetListHandle());
    return 1;
}

static ModuleDependency sBannerDependencies[] = { GetGameState(), 0 };
Banner gBanner;

ModuleDependency *Banner::GetDependencies() { return sBannerDependencies; }
ModuleDependency *Banner::GetLinks() { return 0; }
const char *Banner::GetName() { return "Banner"; }

int Banner::Init()
{
    BannerAlloc();
    return 1;
}

int Banner::Shutdown()
{
    BannerClearAll();
    return 1;
}

static ModuleDependency sBigObjDependencies[] = { GetGameState(), GetGameObjList(), GetSimpShadow(), GetEnv(), 0 };
BigObj gBigObj;

ModuleDependency *BigObj::GetDependencies() { return sBigObjDependencies; }
ModuleDependency *BigObj::GetLinks() { return 0; }
const char *BigObj::GetName() { return "BigObj"; }

int BigObj::Init()
{
    unsigned short count = LevelGetObjectCount() + 1;

    ResTrackLabel("BigObjSetupBigObjectsStart");
    BigObjSetupBigObjects(count, GameObjList::GetListHandle());
    ResTrackLabel("BigObjSetupBigObjectsFinish");
    ResTrackLabel("BObjInfoStateInitStart");
    BigObjInstInit(104, 10);
    ResTrackLabel("BObjInfoStateInitFinish");
    ResTrackLabel("GenObjSetupAnimationsStart");
    BigObjAnimRegisterHandlers();
    ResTrackLabel("GenObjSetupAnimationsFinish");
    ResTrackLabel("BigObjAddAllObjectsStart");
    BigObjAddAllObjects(GameObjList::GetListHandle());
    ResTrackLabel("BigObjAddAllObjectsFinish");
    return 1;
}

int BigObj::Shutdown()
{
    BigObjInstShutdown();
    VptFlushObjectTrashSync();
    BigObjShutdownObjects(GameObjList::GetListHandle());
    return 1;
}

static ModuleDependency sBlockDependencies[] = { GetGameState(), 0 };
Block gBlock;

ModuleDependency *Block::GetDependencies() { return sBlockDependencies; }
ModuleDependency *Block::GetLinks() { return 0; }
const char *Block::GetName() { return "Block"; }

int Block::Init()
{
    AssignEngageSysInit();
    return 1;
}

int Block::Shutdown()
{
    AssignEngageSysShutdown();
    return 1;
}

static ModuleDependency sCamGameDependencies[] = { GetGameState(), GetGameVpt(), GetVptMgr(), 0 };
CamGame gCamGame;

ModuleDependency *CamGame::GetDependencies() { return sCamGameDependencies; }
ModuleDependency *CamGame::GetLinks() { return 0; }
const char *CamGame::GetName() { return "CamGame"; }

int CamGame::Init()
{
    CamGameStart(GameVpt::GetViewport());
    return 1;
}

int CamGame::Shutdown()
{
    return 1;
}

static ModuleDependency sCamScriptDependencies[] = { GetAnimData(), 0 };
CamScript gCamScript;

ModuleDependency *CamScript::GetDependencies() { return sCamScriptDependencies; }
ModuleDependency *CamScript::GetLinks() { return 0; }
const char *CamScript::GetName() { return "CamScript"; }

int CamScript::Init()
{
    AnimPlaybackSysInit(gAnimData.GetArchive());
    return 1;
}

int CamScript::Shutdown()
{
    AnimPlaybackSysShutdown();
    return 1;
}

static ModuleDependency sCatchDependencies[] = { GetGameState(), GetAnimintf(), 0 };
Catch gCatch;

ModuleDependency *Catch::GetDependencies() { return sCatchDependencies; }
ModuleDependency *Catch::GetLinks() { return 0; }
const char *Catch::GetName() { return "Catch"; }

int Catch::Init()
{
    CatchSysInit();
    return 1;
}

int Catch::Shutdown()
{
    CatchSysShutdown();
    return 1;
}

static ModuleDependency sCatchUpDependencies[] = { GetGameState(), 0 };
CatchUp gCatchUp;

ModuleDependency *CatchUp::GetDependencies() { return sCatchUpDependencies; }
ModuleDependency *CatchUp::GetLinks() { return 0; }
const char *CatchUp::GetName() { return "CatchUp"; }

int CatchUp::Init()
{
    CatchUpInit();
    return 1;
}

int CatchUp::Shutdown()
{
    CatchUpShutdown();
    return 1;
}

static void *sCldDependencies[] = { 0 };
Cld gCld;

ModuleDependency *Cld::GetDependencies() { return (ModuleDependency *)sCldDependencies; }
ModuleDependency *Cld::GetLinks() { return 0; }
const char *Cld::GetName() { return "Cld"; }

int Cld::Init()
{
    CollideInit(100);
    CollTypesRegister();
    return 1;
}

int Cld::Shutdown()
{
    CollideShutdown();
    CollTypesUnregister();
    return 1;
}

static ModuleDependency sClockDependencies[] = { GetScrmRule(), GetMiniGame(), GetTutorialGame(), GetGameState(), 0 };
Clock gClock;

ModuleDependency *Clock::GetDependencies() { return sClockDependencies; }
ModuleDependency *Clock::GetLinks() { return 0; }
const char *Clock::GetName() { return "Clock"; }

int Clock::Init()
{
    GameClockInit(ScrmGetGameTime(), 60);
    return 1;
}

int Clock::Shutdown()
{
    GameClockStopTimer(2);
    return 1;
}

static ModuleDependency sCoinTossDependencies[] = { GetGameState(), 0 };
CoinToss gCoinToss;

ModuleDependency *CoinToss::GetDependencies() { return sCoinTossDependencies; }
ModuleDependency *CoinToss::GetLinks() { return 0; }
const char *CoinToss::GetName() { return "CoinToss"; }

int CoinToss::Init()
{
    CoinTossAllocState();
    return 1;
}

int CoinToss::Shutdown()
{
    CoinTossClearState();
    return 1;
}

static ModuleDependency sEffectsDependencies[] = { GetParticles(), 0 };
Effects gEffects;

ModuleDependency *Effects::GetDependencies() { return sEffectsDependencies; }
ModuleDependency *Effects::GetLinks() { return 0; }
const char *Effects::GetName() { return "Effects"; }

int Effects::Init()
{
    ParticlesInit();
    return 1;
}

int Effects::Shutdown()
{
    ParticlesShutdown();
    return 1;
}

static ModuleDependency sEnvDependencies[] = { GetGameObjList(), GetGRand(), GetStaData(), GetGameVpt(), GetScrmRule(), GetScreenTint(), 0 };
Env gEnv;

ModuleDependency *Env::GetDependencies() { return sEnvDependencies; }
ModuleDependency *Env::GetLinks() { return 0; }
const char *Env::GetName() { return "Env"; }

int Env::Init()
{
    ResTrackLabel("EnvMgrInitStart");
    StadiumInit();
    ResTrackLabel("EnvMgrInitFinish");
    EnvSkyObjCreate((void *)GameObjList::GetListHandle());
    ResTrackLabel("EnvObjAddObjTypeStart");
    EnvObjAddObjType(GameObjList::GetListHandle());
    ResTrackLabel("EnvObjAddObjTypeFinish");
    ResTrackLabel("FldObjAddObjTypeStart");
    FldObjAddObjType(GameObjList::GetListHandle());
    ResTrackLabel("FldObjAddObjTypeFinish");
    DivotInit();
    SurfaceComputeFractions(gLevelData);
    PlyrNameTagReadTextColor();
    ScrmLoadFieldDimensions();
    return 1;
}

int Env::Shutdown()
{
    StadiumShutdown();
    EnvSkyObjDestroy((void *)GameObjList::GetListHandle());
    return 1;
}

static ModuleDependency sGameBrkDependencies[] = { GetGameState(), GetEffects(), 0 };
GameBrk gGameBrk;

ModuleDependency *GameBrk::GetDependencies() { return sGameBrkDependencies; }
ModuleDependency *GameBrk::GetLinks() { return 0; }
const char *GameBrk::GetName() { return "GameBrk"; }

int GameBrk::Init()
{
    GamebreakerInit();
    return 1;
}

int GameBrk::Shutdown()
{
    GamebreakerShutdown();
    return 1;
}

static ModuleDependency sGameIntfDependencies[] = { GetGameState(), 0 };
GameIntf gGameIntf;

ModuleDependency *GameIntf::GetDependencies() { return sGameIntfDependencies; }
ModuleDependency *GameIntf::GetLinks() { return 0; }
const char *GameIntf::GetName() { return "GameIntf"; }

int GameIntf::Init()
{
    PassIconStateStart();
    return 1;
}

int GameIntf::Shutdown()
{
    return 1;
}

static ModuleDependency sGamePlayDependencies[] = { GetGameState(), GetGameObjList(), GetIGMisc(), GetUIS(), GetCamScript(), GetPenalty(), GetScrmRule(), GetJoyMsg(), GetGRand(), GetStatics(), GetClock(), GetGameBrk(), GetPlyr(), GetBall(), GetPlyrCtrl(), GetSndgIG(), GetPursuit(), GetPlayInfo(), GetAudmon(), GetAnimintf(), GetAss(), GetVptMgr(), GetDefPred(), 0 };
GamePlay gGamePlay;

ModuleDependency *GamePlay::GetDependencies() { return sGamePlayDependencies; }
ModuleDependency *GamePlay::GetLinks() { return 0; }
const char *GamePlay::GetName() { return "GamePlay"; }

int GamePlay::Init()
{
    GamePlayInit(0.0f);
    return 1;
}

int GamePlay::Shutdown()
{
    GamePlayShutdown();
    return 1;
}

static ModuleDependency sGameSkillDependencies[] = { GetGameState(), GetTutorialGame(), 0 };
GameSkill gGameSkill;

ModuleDependency *GameSkill::GetDependencies() { return sGameSkillDependencies; }
ModuleDependency *GameSkill::GetLinks() { return 0; }
const char *GameSkill::GetName() { return "GameSkill"; }

int GameSkill::Init()
{
    GameSkillInit();
    return 1;
}

int GameSkill::Shutdown()
{
    GameSkillShutdown();
    return 1;
}

static ModuleDependency sHotRtDependencies[] = { GetGameState(), 0 };
HotRt gHotRt;

ModuleDependency *HotRt::GetDependencies() { return sHotRtDependencies; }
ModuleDependency *HotRt::GetLinks() { return 0; }
const char *HotRt::GetName() { return "HotRt"; }

int HotRt::Init()
{
    HotRtInit();
    return 1;
}

int HotRt::Shutdown()
{
    HotRtShutdown();
    return 1;
}

static void *sID3ReadDependencies[] = { 0 };
ID3Read gID3Read;

ModuleDependency *ID3Read::GetDependencies() { return (ModuleDependency *)sID3ReadDependencies; }
ModuleDependency *ID3Read::GetLinks() { return 0; }
const char *ID3Read::GetName() { return "ID3Read"; }

int ID3Read::Init()
{
    ResHoldInit(1, 2);
    return 1;
}

int ID3Read::Shutdown()
{
    ResHoldShutdown();
    return 1;
}

static ModuleDependency sIGNetEventDependencies[] = { GetGameState(), GetGRand(), GetDbgPrint(), 0 };
IGNetEvent gIGNetEvent;

ModuleDependency *IGNetEvent::GetDependencies() { return sIGNetEventDependencies; }
ModuleDependency *IGNetEvent::GetLinks() { return 0; }
const char *IGNetEvent::GetName() { return "IGNetEvent"; }

int IGNetEvent::Init()
{
    return 1;
}

int IGNetEvent::Shutdown()
{
    return 1;
}

static void *sIGOnlineDependencies[] = { 0 };
IGOnline gIGOnline;

ModuleDependency *IGOnline::GetDependencies() { return (ModuleDependency *)sIGOnlineDependencies; }
ModuleDependency *IGOnline::GetLinks() { return 0; }
const char *IGOnline::GetName() { return "IGOnline"; }

int IGOnline::Init()
{
    return 1;
}

int IGOnline::Shutdown()
{
    return 1;
}

static ModuleDependency sJoyMsgDependencies[] = { GetGameState(), 0 };
JoyMsg gJoyMsg;

ModuleDependency *JoyMsg::GetDependencies() { return sJoyMsgDependencies; }
ModuleDependency *JoyMsg::GetLinks() { return 0; }
const char *JoyMsg::GetName() { return "JoyMsg"; }

int JoyMsg::Init()
{
    CallbackListInit(3);
    return 1;
}

int JoyMsg::Shutdown()
{
    CallbackListShutdown();
    return 1;
}

static ModuleDependency sLightDependencies[] = { GetGameVpt(), GetGameState(), GetEnv(), 0 };
Light gLight;

ModuleDependency *Light::GetDependencies() { return sLightDependencies; }
ModuleDependency *Light::GetLinks() { return 0; }
const char *Light::GetName() { return "Light"; }

int Light::Init()
{
    LLLightAttachViewport(GameVpt::GetViewport());
    LevelLightsInit();
    return 1;
}

int Light::Shutdown()
{
    LLLightDetachViewport(GameVpt::GetViewport());
    return 1;
}

static ModuleDependency sMiMDependencies[] = { GetGameState(), 0 };
MiM gMiM;

ModuleDependency *MiM::GetDependencies() { return sMiMDependencies; }
ModuleDependency *MiM::GetLinks() { return 0; }
const char *MiM::GetName() { return "MiM"; }

int MiM::Init()
{
    PlayMotionInit();
    return 1;
}

int MiM::Shutdown()
{
    PlayMotionShutdown();
    return 1;
}

static ModuleDependency sMonitorDependencies[] = { GetGameState(), 0 };
Monitor gMonitor;

ModuleDependency *Monitor::GetDependencies() { return sMonitorDependencies; }
ModuleDependency *Monitor::GetLinks() { return 0; }
const char *Monitor::GetName() { return "Monitor"; }

int Monitor::Init()
{
    GameEventInit();
    return 1;
}

int Monitor::Shutdown()
{
    GameEventShutdown();
    return 1;
}

static ModuleDependency sParticlesDependencies[] = { GetGameState(), GetGameObjList(), GetGameVpt(), GetEnv(), GetStaData(), GetBigObj(), 0 };
Particles gParticles;

ModuleDependency *Particles::GetDependencies() { return sParticlesDependencies; }
ModuleDependency *Particles::GetLinks() { return 0; }
const char *Particles::GetName() { return "Particles"; }

int Particles::Init()
{
    ParticleSysInit(GameObjList::GetListHandle());
    return 1;
}

int Particles::Shutdown()
{
    ParticleSysShutdown(GameObjList::GetListHandle());
    return 1;
}

static ModuleDependency sPauseDependencies[] = { GetRumble(), GetPractice(), GetReplay(), GetClock(), GetPenalty(), GetScrmRule(), GetGamePlay(), GetCelebration(), 0 };
Pause gPause;

ModuleDependency *Pause::GetDependencies() { return sPauseDependencies; }
ModuleDependency *Pause::GetLinks() { return 0; }
const char *Pause::GetName() { return "Pause"; }

int Pause::Init()
{
    PauseInit();
    return 1;
}

int Pause::Shutdown()
{
    PauseShutdown();
    return 1;
}

static ModuleDependency sPenaltyDependencies[] = { GetGameState(), 0 };
Penalty gPenalty;

ModuleDependency *Penalty::GetDependencies() { return sPenaltyDependencies; }
ModuleDependency *Penalty::GetLinks() { return 0; }
const char *Penalty::GetName() { return "Penalty"; }

int Penalty::Init()
{
    PenaltyCallInit();
    return 1;
}

int Penalty::Shutdown()
{
    PenaltyCallShutdown();
    return 1;
}

static ModuleDependency sPlayArtMemDependencies[] = { GetGameState(), GetIGMisc(), GetGLIB(), 0 };
PlayArtMem gPlayArtMem;

ModuleDependency *PlayArtMem::GetDependencies() { return sPlayArtMemDependencies; }
ModuleDependency *PlayArtMem::GetLinks() { return 0; }
const char *PlayArtMem::GetName() { return "PlayArtMem"; }

int PlayArtMem::Init()
{
    PlayArtMemInit(gIGMisc.mData.mp);
    return 1;
}

int PlayArtMem::Shutdown()
{
    PlayArtMemShutdown();
    return 1;
}

static ModuleDependency sPlayInfoDependencies[] = { GetGameState(), GetBall(), 0 };
PlayInfo gPlayInfo;

ModuleDependency *PlayInfo::GetDependencies() { return sPlayInfoDependencies; }
ModuleDependency *PlayInfo::GetLinks() { return 0; }
const char *PlayInfo::GetName() { return "PlayInfo"; }

int PlayInfo::Init()
{
    AssignPlayInfoInit();
    return 1;
}

int PlayInfo::Shutdown()
{
    AssignPlayInfoShutdown();
    return 1;
}

static ModuleDependency sPlayTrackDependencies[] = { GetGameState(), 0 };
PlayTrack gPlayTrack;

ModuleDependency *PlayTrack::GetDependencies() { return sPlayTrackDependencies; }
ModuleDependency *PlayTrack::GetLinks() { return 0; }
const char *PlayTrack::GetName() { return "PlayTrack"; }

int PlayTrack::Init()
{
    PlayTrackInit();
    return 1;
}

int PlayTrack::Shutdown()
{
    PlayTrackShutdown();
    return 1;
}

void PlayBook::OpenTeamPlayBooks(int flag)
{
    int a;
    int b;
    int c;
    int d;
    int e;
    int f;

    GameInfoGetTeamIds(&a, &b);
    if (InGameIsDemo()) {
        c = 59;
        d = 59;
        e = 59;
        f = 59;
    } else {
        TDbCompilePerformOp(0, "select 'IPHG' into \x85 and 'IPAG' into \x85 and 'PDHG' into \x85 and 'PDAG' into \x85 from 'FNIG'\n", &c, &d, &e, &f);
    }
    if (flag) {
        PlayBookOpenAndRegister((int)gIGMisc.mData.mp, a, b, c, d, e, f, 1);
    } else {
        PlayBookReopen(a, b, c, d, e, f, 1);
    }
}

static ModuleDependency sPlayBookDependencies[] = { GetGameState(), GetPlyr(), GetIGMisc(), 0 };
static ModuleDependency sPlayBookLinks[] = { GetFEPlyBk(), 0 };
PlayBook gPlayBook;

ModuleDependency *PlayBook::GetDependencies() { return sPlayBookDependencies; }
ModuleDependency *PlayBook::GetLinks() { return sPlayBookLinks; }
const char *PlayBook::GetName() { return "PlayBook"; }

int PlayBook::Init()
{
    PlayBookAlloc();
    PlayBookClear();
    OpenTeamPlayBooks(1);
    PlayBookPostInit();
    PlayBookLoadAudibleTable();
    return 1;
}

int PlayBook::Shutdown()
{
    PlayBookCloseDatabases(1);
    return 1;
}

void PlayBook::ReopenTeamPlayBooks()
{
    OpenTeamPlayBooks(0);
}

static ModuleDependency sPlyrDependencies[] = { GetGRender(), GetAnimData(), GetGameObjList(), GetGameVpt(), GetGameState(), GetCld(), GetEffects(), GetLight(), GetShadows(), GetSimpShadow(), GetParticles(), GetAss(), GetBlock(), GetCatch(), GetAudmon(), GetBigObj(), GetUIS(), 0 };
Plyr gPlyr;

ModuleDependency *Plyr::GetDependencies() { return sPlyrDependencies; }
ModuleDependency *Plyr::GetLinks() { return 0; }
const char *Plyr::GetName() { return "Plyr"; }

int Plyr::Init()
{
    ResTrackLabel("PlyrObjsInitStart");
    PlaTexCacheInit(14);
    PlaTexCacheLoadDefaults();
    PlaModelSetLodMode(1);
    PlaModelInitPlayerModels();
    PlaModelInitMorphHead(1, 1);
    PlyrObjsCreate(14, GameObjList::GetListHandle(), 0);
    PlaModelFreeMorphHead();
    ResTrackLabel("PlyrObjsInitFinish");
    ResTrackLabel("PlaStateInitStart");
    PlyrMgrRegister(14);
    ResTrackLabel("PlaStateInitFinish");
    PlyrMgrEmptyPass();
    PlyrRenderSetViewport(GameVpt::GetViewport());
    PhysAddPlayers();
    return 1;
}

int Plyr::Shutdown()
{
    PlyrMgrReset();
    PlyrObjsDestroy(GameObjList::GetListHandle());
    PlaModelResetPlayerModels();
    PlaTexCacheShutdown();
    return 1;
}

static ModuleDependency sPlyrCtrlDependencies[] = { GetAssJoy(), 0 };
PlyrCtrl gPlyrCtrl;

ModuleDependency *PlyrCtrl::GetDependencies() { return sPlyrCtrlDependencies; }
ModuleDependency *PlyrCtrl::GetLinks() { return 0; }
const char *PlyrCtrl::GetName() { return "PlyrCtrl"; }

int PlyrCtrl::Init()
{
    PlyrCtrlInit(10);
    PlyrCtrlLoadPadTeams();
    return 1;
}

int PlyrCtrl::Shutdown()
{
    PlyrCtrlShutdown();
    return 1;
}

static void *sPlyrMsgDependencies[] = { 0 };
PlyrMsg gPlyrMsg;

ModuleDependency *PlyrMsg::GetDependencies() { return (ModuleDependency *)sPlyrMsgDependencies; }
ModuleDependency *PlyrMsg::GetLinks() { return 0; }
const char *PlyrMsg::GetName() { return "PlyrMsg"; }

int PlyrMsg::Init()
{
    TimedSlotsInit(10);
    return 1;
}

int PlyrMsg::Shutdown()
{
    TimedSlotsShutdown();
    return 1;
}

static ModuleDependency sPracticeDependencies[] = { GetGameState(), GetBall(), 0 };
Practice gPractice;

ModuleDependency *Practice::GetDependencies() { return sPracticeDependencies; }
ModuleDependency *Practice::GetLinks() { return 0; }
const char *Practice::GetName() { return "Practice"; }

int Practice::Init()
{
    PracticeStateInit();
    return 1;
}

int Practice::Shutdown()
{
    PracticeStateShutdown();
    return 1;
}

static ModuleDependency sPursuitDependencies[] = { GetGameState(), 0 };
Pursuit gPursuit;

ModuleDependency *Pursuit::GetDependencies() { return sPursuitDependencies; }
ModuleDependency *Pursuit::GetLinks() { return 0; }
const char *Pursuit::GetName() { return "Pursuit"; }

int Pursuit::Init()
{
    AssignPursueInit(7);
    return 1;
}

int Pursuit::Shutdown()
{
    AssignPursueShutdown();
    return 1;
}

static ModuleDependency sRenderBinDependencies[] = { GetGameObjList(), GetGameState(), 0 };
RenderBin gRenderBin;

ModuleDependency *RenderBin::GetDependencies() { return sRenderBinDependencies; }
ModuleDependency *RenderBin::GetLinks() { return 0; }
const char *RenderBin::GetName() { return "RenderBin"; }

int RenderBin::Init()
{
    return 1;
}

int RenderBin::Shutdown()
{
    return 1;
}

static ModuleDependency sReplayDependencies[] = { GetGameStateActivate(), GetReplayFrame(), 0 };
Replay gReplay;

ModuleDependency *Replay::GetDependencies() { return sReplayDependencies; }
ModuleDependency *Replay::GetLinks() { return 0; }
const char *Replay::GetName() { return "Replay"; }

int Replay::Init()
{
    GameState::GetStore();
    gpReplay = ReplayCreate();
    return 1;
}

int Replay::Shutdown()
{
    ResSync(0);
    ReplayDestroy(gpReplay);
    gpReplay = 0;
    return 1;
}

static void *sReplayFrameDependencies[] = { 0 };
ReplayFrame gReplayFrame;

ModuleDependency *ReplayFrame::GetDependencies() { return (ModuleDependency *)sReplayFrameDependencies; }
ModuleDependency *ReplayFrame::GetLinks() { return 0; }
const char *ReplayFrame::GetName() { return "ReplayFrame"; }

int ReplayFrame::Init()
{
    ReplayChannelsInit(0);
    BallsReplayRegister();
    PlyrStarRegisterReplay();
    PlyrObjsRegisterState();
    BigObjRegisterSave();
    DivotReplayRegister();
    SndgReplayRegister();
    ParticleSysReplayRegister();
    PlyrRegisterRatingsChannel();
    PlyrAnimReplayRegister();
    ReplayBufferInit();
    return 1;
}

int ReplayFrame::Shutdown()
{
    return 1;
}

static ModuleDependency sScreenTintDependencies[] = { GetGameState(), GetGameObjList(), GetGameVpt(), GetStaData(), 0 };
ScreenTint gScreenTint;

ModuleDependency *ScreenTint::GetDependencies() { return sScreenTintDependencies; }
ModuleDependency *ScreenTint::GetLinks() { return 0; }
const char *ScreenTint::GetName() { return "ScreenTint"; }

int ScreenTint::Init()
{
    ScreenTintInit(GameObjList::GetListHandle());
    return 1;
}

int ScreenTint::Shutdown()
{
    ScreenTintShutdown(GameObjList::GetListHandle());
    return 1;
}

static ModuleDependency sShadowsDependencies[] = { GetGameObjList(), GetGameState(), GetLight(), 0 };
Shadows gShadows;

ModuleDependency *Shadows::GetDependencies() { return sShadowsDependencies; }
ModuleDependency *Shadows::GetLinks() { return 0; }
const char *Shadows::GetName() { return "Shadows"; }

int Shadows::Init()
{
    return 1;
}

int Shadows::Shutdown()
{
    return 1;
}

static ModuleDependency sSideAvoidDependencies[] = { GetGameState(), 0 };
SideAvoid gSideAvoid;

ModuleDependency *SideAvoid::GetDependencies() { return sSideAvoidDependencies; }
ModuleDependency *SideAvoid::GetLinks() { return 0; }
const char *SideAvoid::GetName() { return "SideAvoid"; }

int SideAvoid::Init()
{
    SortListReset();
    return 1;
}

int SideAvoid::Shutdown()
{
    return 1;
}

static ModuleDependency sSimpShadowDependencies[] = { GetGameState(), GetGRender(), GetStaData(), 0 };
SimpShadow gSimpShadow;

ModuleDependency *SimpShadow::GetDependencies() { return sSimpShadowDependencies; }
ModuleDependency *SimpShadow::GetLinks() { return 0; }
const char *SimpShadow::GetName() { return "SimpShadow"; }

int SimpShadow::Init()
{
    SimpShadowInit();
    return 1;
}

int SimpShadow::Shutdown()
{
    SimpShadowShutdown();
    return 1;
}

static ModuleDependency sSndgIGDependencies[] = { GetPractice(), GetUIS(), GetMonitor(), GetSndgPathfinder(), GetSndgCrowd(), GetMiniGame(), 0 };
SndgIG gSndgIG;

ModuleDependency *SndgIG::GetDependencies() { return sSndgIGDependencies; }
ModuleDependency *SndgIG::GetLinks() { return 0; }
const char *SndgIG::GetName() { return "SndgIG"; }

int SndgIG::Init()
{
    SndgIGInitAudio();
    return 1;
}

int SndgIG::Shutdown()
{
    SndgIGShutdownAudio();
    return 1;
}

static ModuleDependency sSndgReplayDependencies[] = { GetGameState(), 0 };
SndgReplay gSndgReplay;

ModuleDependency *SndgReplay::GetDependencies() { return sSndgReplayDependencies; }
ModuleDependency *SndgReplay::GetLinks() { return 0; }
const char *SndgReplay::GetName() { return "SndgReplay"; }

int SndgReplay::Init()
{
    SndgReplayInit();
    return 1;
}

int SndgReplay::Shutdown()
{
    SndgReplayShutdown();
    return 1;
}

static ModuleDependency sStatcollDependencies[] = { GetGameState(), 0 };
Statcoll gStatcoll;

ModuleDependency *Statcoll::GetDependencies() { return sStatcollDependencies; }
ModuleDependency *Statcoll::GetLinks() { return 0; }
const char *Statcoll::GetName() { return "Statcoll"; }

int Statcoll::Init()
{
    StatcollStart();
    return 1;
}

int Statcoll::Shutdown()
{
    return 1;
}

static ModuleDependency sStaticsDependencies[] = { GetGRender(), GetGameObjList(), GetGameState(), GetLight(), GetStaData(), GetShadows(), GetSimpShadow(), GetPractice(), GetEnv(), GetPlyrCtrl(), 0 };
Statics gStatics;

ModuleDependency *Statics::GetDependencies() { return sStaticsDependencies; }
ModuleDependency *Statics::GetLinks() { return 0; }
const char *Statics::GetName() { return "Statics"; }

int Statics::Init()
{
    ResTrackLabel("StaticModelInitStart");
    FieldCreateObjects(GameObjList::GetListHandle());
    ResTrackLabel("StaticModelInitFinish");
    return 1;
}

int Statics::Shutdown()
{
    VptFlushObjectTrashSync();
    FieldDestroyObjects(GameObjList::GetListHandle());
    return 1;
}

static void *sSubDependencies[] = { 0 };
Sub gSub;

ModuleDependency *Sub::GetDependencies() { return (ModuleDependency *)sSubDependencies; }
ModuleDependency *Sub::GetLinks() { return 0; }
const char *Sub::GetName() { return "Sub"; }

int Sub::Init()
{
    SubDepthInit();
    return 1;
}

int Sub::Shutdown()
{
    SubDepthShutdown();
    return 1;
}

static ModuleDependency sTrkDependencies[] = { GetGameState(), GetGameBrk(), GetMiniGame(), 0 };
Trk gTrk;

ModuleDependency *Trk::GetDependencies() { return sTrkDependencies; }
ModuleDependency *Trk::GetLinks() { return 0; }
const char *Trk::GetName() { return "Trk"; }

int Trk::Init()
{
    StyleTrackerInit();
    return 1;
}

int Trk::Shutdown()
{
    StyleTrackerResetDefaults();
    return 1;
}

static void _TurboGetTeamSizes(unsigned char *pA, unsigned char *pB)
{
    unsigned char a;
    unsigned char b;

    switch (MiniGameGetType()) {
    case 0:
    case 1:
        a = ScrmGetActivePlayerCount(0);
        b = ScrmGetActivePlayerCount(1);
        break;
    case 2:
        a = b = ScrmGetActivePlayerCount(0);
        break;
    default:
        b = PortDbCountSidePlayers(0) > PortDbCountSidePlayers(1) ? PortDbCountSidePlayers(0) : PortDbCountSidePlayers(1);
        if (b <= 2) {
            a = b = 2;
        } else {
            a = b;
        }
        break;
    }
    *pA = a;
    *pB = b;
}

static ModuleDependency sTurboDependencies[] = { GetGameState(), 0 };
Turbo gTurbo;

ModuleDependency *Turbo::GetDependencies() { return sTurboDependencies; }
ModuleDependency *Turbo::GetLinks() { return 0; }
const char *Turbo::GetName() { return "Turbo"; }

int Turbo::Init()
{
    unsigned char a;
    unsigned char b;

    _TurboGetTeamSizes(&a, &b);
    TurboInit(a, b);
    return 1;
}

int Turbo::Shutdown()
{
    TurboShutdown();
    return 1;
}

void Turbo::ResetMeters()
{
    unsigned char a;
    unsigned char b;

    _TurboGetTeamSizes(&a, &b);
    TurboResetMeters(a, b);
}

static void *sColorStyleDependencies[] = { 0 };
ColorStyle gColorStyle;

ModuleDependency *ColorStyle::GetDependencies() { return (ModuleDependency *)sColorStyleDependencies; }
ModuleDependency *ColorStyle::GetLinks() { return 0; }
const char *ColorStyle::GetName() { return "ColorStyle"; }

int ColorStyle::Init()
{
    int a;
    int b;

    GameInfoGetTeamIds(&a, &b);
    TeamLogoInit();
    TeamLogoTintMatchup(a, b);
    return 1;
}

int ColorStyle::Shutdown()
{
    VptFlushObjectTrashSync();
    TeamLogoShutdown();
    return 1;
}

static ModuleDependency sVptMgrDependencies[] = { GetGameState(), 0 };
VptMgr gVptMgr;

ModuleDependency *VptMgr::GetDependencies() { return sVptMgrDependencies; }
ModuleDependency *VptMgr::GetLinks() { return 0; }
const char *VptMgr::GetName() { return "VptMgr"; }

int VptMgr::Init()
{
    VptManagerInit();
    return 1;
}

int VptMgr::Shutdown()
{
    VptManagerShutdown();
    return 1;
}

static ModuleDependency sMiniGameDependencies[] = { GetGameState(), GetEnv(), GetPlyrCtrl(), 0 };
MiniGame gMiniGame;

ModuleDependency *MiniGame::GetDependencies() { return sMiniGameDependencies; }
ModuleDependency *MiniGame::GetLinks() { return 0; }
const char *MiniGame::GetName() { return "MiniGame"; }

int MiniGame::Init()
{
    if (MiniGameIsEnabled()) {
        MiniGameStart();
    }
    return 1;
}

int MiniGame::Shutdown()
{
    if (MiniGameIsEnabled()) {
        MiniGameStop();
    }
    return 1;
}

static ModuleDependency sTutorialGameDependencies[] = { GetGameState(), GetEnv(), GetTrk(), 0 };
TutorialGame gTutorialGame;

ModuleDependency *TutorialGame::GetDependencies() { return sTutorialGameDependencies; }
ModuleDependency *TutorialGame::GetLinks() { return 0; }
const char *TutorialGame::GetName() { return "TutorialGame"; }

int TutorialGame::Init()
{
    if (TutorialIsActive()) {
        TutorialLessonStart();
    }
    return 1;
}

int TutorialGame::Shutdown()
{
    if (TutorialIsActive()) {
        TutorialLessonStop();
    }
    return 1;
}
