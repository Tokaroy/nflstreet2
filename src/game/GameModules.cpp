/* Nine small modules the front-end and in-game groups list: AnimData and
   StaData (each opens a data archive), Audmon, GRand (seeds the game
   random numbers), IGMisc (in-game data archive), MemAudit (records
   which loop is running), Qkl (opens the loop's .qkl file), ScrmRule and
   UIS. Each gives its dependencies and name and has Init and Shutdown. */
#include "game/FELoop.h"
#include "engine/rand.h"
#include "game/InGame.h"
#include "game/ResOpenDevice.h"
#include "game/TDbCompilePerformOp.h"
#include "game/AudmonEvent.h"
#include "game/GameState.h"
#include "game/GameModules.h"
#include "game/MainFEGroup.h"

extern "C" {
extern char File_AnimdataStr[];
extern char File_IgdataStr[];
extern char File_StatmodStr[];
extern char File_FEQuickloadStr[];
extern char File_GameQuickloadStr[];

void PlayResultSysInit(void);
void PlayResultSysShutdown(void);
int StadiumGetVenue(void);
void ScrmInit(void);
void ScrmShutdown(void);
void ScrmSetTeamScore(int which, short value);
void ScrmClearDriveBallPlaced(void);
void UISGameInit(void);
void UISGameShutdown(void);
int snprintf(char *pBuffer, int size, const char *pFormat, ...);
int sprintf(char *pBuffer, const char *pFormat, ...);
char *strncpy(char *pDest, const char *pSource, int count);
void ResTrackLabel(const char *pText);
int ResQuickloadOpenDevice(const char *pName, int unknown);
int ResQuickloadClose(const char *pName);
void SyncRandInit(int unknown, int seed);
void SyncRandShutdown(void);
}

static ModuleDependency _GameModules_aAnimDataDependencies[] = { GetRes(), 0 };
AnimData gAnimData;

ModuleDependency *AnimData::GetDependencies() { return _GameModules_aAnimDataDependencies; }
ModuleDependency *AnimData::GetLinks() { return 0; }
const char *AnimData::GetName() { return "AnimData"; }

int AnimData::Init()
{
    mData.mp = ResOpenDevice(File_AnimdataStr, 44);
    InGameIsPlaying();
    return 1;
}

int AnimData::Shutdown()
{
    ResClose(mData.mp);
    mData.mp = 0;
    return 1;
}

void *AnimData::GetArchive() { return mData.mp; }

static ModuleDependency _GameModules_aAudmonDependencies[] = { GetGameState(), 0 };
Audmon gAudmon;

ModuleDependency *Audmon::GetDependencies() { return _GameModules_aAudmonDependencies; }
ModuleDependency *Audmon::GetLinks() { return 0; }
const char *Audmon::GetName() { return "Audmon"; }

int Audmon::Init()
{
    AudmonEventInit();
    return 1;
}

int Audmon::Shutdown()
{
    AudmonEventShutdown();
    return 1;
}

static ModuleDependency _GameModules_aGRandDependencies[] = { GetGameState(), 0 };
GRand gGRand;

ModuleDependency *GRand::GetDependencies() { return _GameModules_aGRandDependencies; }
ModuleDependency *GRand::GetLinks() { return 0; }
const char *GRand::GetName() { return "GRand"; }

int GRand::Init()
{
    SyncRandInit(2, MathGetRandomSeed());
    return 1;
}

int GRand::Shutdown()
{
    SyncRandShutdown();
    return 1;
}

static ModuleDependency _GameModules_aIGMiscDependencies[] = { GetSys(), GetRes(), 0 };
IGMisc gIGMisc;

ModuleDependency *IGMisc::GetDependencies() { return _GameModules_aIGMiscDependencies; }
ModuleDependency *IGMisc::GetLinks() { return 0; }
const char *IGMisc::GetName() { return "IGMisc"; }

int IGMisc::Init()
{
    mData.mp = ResOpenDevice(File_IgdataStr, 44);
    return 1;
}

int IGMisc::Shutdown()
{
    ResClose(mData.mp);
    mData.mp = 0;
    return 1;
}

static ModuleDependency _GameModules_aMemAuditDependencies[] = { GetSys(), 0 };
MemAudit gMemAudit;
static const char *_GameModules_pszMemAuditLoopName = 0;

ModuleDependency *MemAudit::GetDependencies() { return _GameModules_aMemAuditDependencies; }
ModuleDependency *MemAudit::GetLinks() { return 0; }
const char *MemAudit::GetName() { return "MemAudit"; }

int MemAudit::Init()
{
    if (InGameIsPlaying()) {
        _GameModules_pszMemAuditLoopName = "GameLoop";
    } else if (FELoopIsMainFEActive()) {
        _GameModules_pszMemAuditLoopName = "FELoop";
    } else {
        _GameModules_pszMemAuditLoopName = "unknown";
    }
    return 1;
}

int MemAudit::Shutdown()
{
    _GameModules_pszMemAuditLoopName = 0;
    return 1;
}

static ModuleDependency _GameModules_aQklDependencies[] = { GetRes(), 0 };
Qkl gQkl;

ModuleDependency *Qkl::GetDependencies() { return _GameModules_aQklDependencies; }
ModuleDependency *Qkl::GetLinks() { return 0; }
const char *Qkl::GetName() { return "Qkl"; }

int Qkl::Init()
{
    char text[24];

    if (MainFEGroupIsStarted(&gMainFEGroup)) {
        ResTrackLabel("FELoopEnterStart");
    } else {
        sprintf(text, "GameLoopEnterStart%d", StadiumGetVenue());
        ResTrackLabel(text);
    }

    if (MainFEGroupIsStarted(&gMainFEGroup)) {
        strncpy(mFileName.mText, File_FEQuickloadStr, sizeof(mFileName.mText));
    } else {
        snprintf(mFileName.mText, sizeof(mFileName.mText), "%s%d.qkl", File_GameQuickloadStr, StadiumGetVenue());
    }
    ResQuickloadOpenDevice(mFileName.mText, 44);
    return 1;
}

int Qkl::Shutdown()
{
    char text[24];

    ResQuickloadClose(mFileName.mText);
    mFileName.mText[0] = 0;

    if (MainFEGroupIsStarted(&gMainFEGroup)) {
        ResTrackLabel("FELoopEnterFinish");
    } else {
        sprintf(text, "GameLoopEnterFinish%d", StadiumGetVenue());
        ResTrackLabel(text);
    }
    return 1;
}

static ModuleDependency _GameModules_aScrmRuleDependencies[] = { GetGameState(), 0 };
ScrmRule gScrmRule;

ModuleDependency *ScrmRule::GetDependencies() { return _GameModules_aScrmRuleDependencies; }
ModuleDependency *ScrmRule::GetLinks() { return 0; }
const char *ScrmRule::GetName() { return "ScrmRule"; }

int ScrmRule::Init()
{
    PlayResultSysInit();
    ScrmInit();
    if (!FELoopIsMainFEActive()) {
        int csag;
        int cshg;

        TDbCompilePerformOp(0, "select 'CSAG' into \x85 and 'CSHG' into \x85 from 'FNIG'\n", &csag, &cshg);
        ScrmSetTeamScore(1, csag);
        ScrmSetTeamScore(0, cshg);
        ScrmClearDriveBallPlaced();
    }
    return 1;
}

int ScrmRule::Shutdown()
{
    ScrmShutdown();
    PlayResultSysShutdown();
    return 1;
}

static ModuleDependency _GameModules_aStaDataDependencies[] = { GetRes(), 0 };
StaData gStaData;

ModuleDependency *StaData::GetDependencies() { return _GameModules_aStaDataDependencies; }
ModuleDependency *StaData::GetLinks() { return 0; }
const char *StaData::GetName() { return "StaData"; }

int StaData::Init()
{
    mData.mp = ResOpenDevice(File_StatmodStr, 44);
    return 1;
}

int StaData::Shutdown()
{
    ResClose(mData.mp);
    mData.mp = 0;
    return 1;
}

void *StaData::GetArchive() { return mData.mp; }

static ModuleDependency _GameModules_aUISDependencies[] = { GetGRender(), 0 };
UIS gUIS;

ModuleDependency *UIS::GetDependencies() { return _GameModules_aUISDependencies; }
ModuleDependency *UIS::GetLinks() { return 0; }
const char *UIS::GetName() { return "UIS"; }

int UIS::Init()
{
    UISGameInit();
    return 1;
}

int UIS::Shutdown()
{
    UISGameShutdown();
    return 1;
}
