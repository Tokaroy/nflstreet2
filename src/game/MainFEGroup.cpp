/* The main front-end flow group: its stages (loading, first start, main
   menu, online, exit to the game or exit the program), the stage changes
   it allows, the modules each stage needs, and the per-frame step that
   moves the front end from one stage to the next. */
#include "game/FlowGroupC.h"
#include "game/MainFEGroup.h"
#include "game/FlowManagerC.h"
#include "game/FELoop.h"
#include "game/FMCAPPORT.h"
#include "game/GameState.h"
#include "game/GameModules.h"


extern "C" {
void BootInstallResetCallback(void);
void BootRemoveResetCallback(void);
void SndgMusicFadeOut(unsigned int delay, int wait);
void SndgMusicFadeIn(unsigned int delay);
void GameTextSetBootFinished(unsigned char a);
extern const char _MainFEGroup_szName[];
extern FlowStageEntry_t _MainFEGroup_aStages[];
extern FlowTransitionEntry_t _MainFEGroup_aTransitions[];
extern ModuleDependency _MainFEGroup_aFirstStartModules[];
extern ModuleDependency _MainFEGroup_aFirstStartCompleteModules[];
extern ModuleDependency _MainFEGroup_aLoadingModules[];
extern ModuleDependency _MainFEGroup_aMainMenuModules[];
extern ModuleDependency _MainFEGroup_aOnlineModules[];
extern ModuleDependency _MainFEGroup_aExitModules[];
}

FlowStageEntry_t _MainFEGroup_aStages[] = {
    { 9, "FE Loading" },
    { 7, "FE FirstStart" },
    { 8, "FE FirstStartComplete" },
    { 10, "FE MainMenu" },
    { 11, "FE Online" },
    { 12, "FE ExitToInGame" },
    { 14, "FE ExitProgram" },
    { -1, 0 },
};

FlowTransitionEntry_t _MainFEGroup_aTransitions[] = {
    { 7, 8 },
    { 8, 9 },
    { 9, 10 },
    { 9, 11 },
    { 10, 12 },
    { 10, 14 },
    { 10, 11 },
    { 11, 9 },
    { 11, 12 },
    { -1, -1 },
};

const char _MainFEGroup_szName[] = "MainFE Group";

void MainLoopQuit();

MODULE_OBJECT(LoadingFE)
MODULE_OBJECT(FEDLL)
MODULE_OBJECT(UIListener)
MODULE_OBJECT(DbColPal)
MODULE_OBJECT(FMMainFEInit)
MODULE_OBJECT(Timg)
MODULE_OBJECT(FESnd)
MODULE_OBJECT(StatGen)
MODULE_OBJECT(FEPlyr)

MainFEGroup gMainFEGroup;

ModuleDependency _MainFEGroup_aFirstStartModules[] = {
    GetQkl(),
    GetGRender(),
    GetFEDLL(),
    GetUIListener(),
    GetGameState(),
    GetTimg(),
    GetGRand(),
    GetGameStateActivate(),
    GetFESnd(),
    GetUIS(),
    0,
};

ModuleDependency _MainFEGroup_aFirstStartCompleteModules[] = {
    GetQkl(),
    GetGRender(),
    GetFEDLL(),
    GetUIListener(),
    0,
};

ModuleDependency _MainFEGroup_aLoadingModules[] = {
    GetGRender(),
    GetLoadingFE(),
    GetFEDLL(),
    GetQkl(),
    GetUIListener(),
    GetDbColPal(),
    GetFMMainFEInit(),
    GetMemAudit(),
    GetGameState(),
    GetTimg(),
    GetGRand(),
    GetScrmRule(),
    GetFEPlyBk(),
    GetAnmsCelebration(),
    GetAudmon(),
    GetGameStateActivate(),
    GetFESnd(),
    GetStatGen(),
    GetFEPlyr(),
    GetRumble(),
    GetUIS(),
    GetFMCAPPORT(),
    0,
};

ModuleDependency _MainFEGroup_aMainMenuModules[] = {
    GetGRender(),
    GetFEDLL(),
    GetFELoop(),
    GetUIListener(),
    GetDbColPal(),
    GetFMMainFEInit(),
    GetMemAudit(),
    GetGameState(),
    GetTimg(),
    GetGRand(),
    GetScrmRule(),
    GetFEPlyBk(),
    GetAnmsCelebration(),
    GetAudmon(),
    GetGameStateActivate(),
    GetFESnd(),
    GetStatGen(),
    GetFEPlyr(),
    GetRumble(),
    GetUIS(),
    GetFMCAPPORT(),
    0,
};

ModuleDependency _MainFEGroup_aOnlineModules[] = {
    GetMemAudit(),
    GetFEDLL(),
    0,
};

ModuleDependency _MainFEGroup_aExitModules[] = {
    GetFEDLL(),
    GetMemAudit(),
    0,
};

const char *MainFEGroup::GSGetGroupName() { return _MainFEGroup_szName; }
FlowStageEntry_t *MainFEGroup::GSGetStageList() { return _MainFEGroup_aStages; }
FlowTransitionEntry_t *MainFEGroup::GSGetTransitionList() { return _MainFEGroup_aTransitions; }

ModuleDependency *MainFEGroup::GSGetStageModuleList(int id)
{
    switch (id) {
    case 7:
        return _MainFEGroup_aFirstStartModules;
    case 8:
        return _MainFEGroup_aFirstStartCompleteModules;
    case 9:
        return _MainFEGroup_aLoadingModules;
    case 10:
        return _MainFEGroup_aMainMenuModules;
    case 12:
    case 14:
        return _MainFEGroup_aExitModules;
    case 11:
        return _MainFEGroup_aOnlineModules;
    default:
        return 0;
    }
}

void MainFEGroup::GSProcess()
{
    GSFlowManagerC *p = &gGSFlowManager;

    if (p->IsGroupStarted(3) == 0) {
        switch (p->GetActiveStage(2)) {
        case 7:
            gFELoop.Boot();
            p->QueueTransition(2, 8);
            break;
        case 8:
            GameTextSetBootFinished(1);
            p->QueueTransition(2, 9);
            break;
        case 9:
            BootInstallResetCallback();
            p->QueueTransition(2, 10);
            break;
        case 10:
            if (!gFELoop.Update()) {
                BootRemoveResetCallback();
                if (!p->GetNumQueuedTransitions()) {
                    p->QueueTransition(2, 14);
                }
            }
            break;
        case 12:
            p->StopGroup(2);
            p->StartGroup(1, -1);
            break;
        case 14:
            MainLoopQuit();
            break;
        }
    }
}

int MainFEGroup::GSTransition(int a, int b)
{
    switch (b) {
    case 12:
        SndgMusicFadeOut(250, 1);
        break;
    case 10:
        SndgMusicFadeIn(250);
        break;
    }
    return 1;
}

extern "C" int MainFEGroupIsStarted(FlowGroupC *pGroup) { return pGroup->IsStarted(); }

extern "C" int MainFEGroupIsFirstStart(FlowGroupC *pGroup)
{
    int result = 0;
    int stage = pGroup->GetActiveStage();

    if (MainFEGroupIsStarted(pGroup) && (stage == 7 || stage == 8)) {
        result = 1;
    }
    return result;
}
