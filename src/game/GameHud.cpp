/* In-game HUD messages: posts the score and down displays, the per-controller "Mash" and "Press" button prompts, short alert and callout texts, and the HUD show/hide toggles to the UI object. */
#include <string.h>
#include "game/Object_80039F5C.h"
#include "game/Entry_80219044.h"
#include "game/Challenge.h"
#include "game/AudmonEvent.h"
#include "game/HudEvents.h"
#include "game/GameOptions.h"
#include "game/UISLoadScreen.h"
#include "game/UISProcessHint.h"
#include "game/PlyrCtrlGetTeamPad.h"

extern "C" {
extern void *gUISMainInfo;

int ChallengeIsActive(void);
int VptManagerGetPassIcons(void);
int GamebreakerIsActive(int team);
int GamebreakerIsEarned(int team);
Object_80039F5C *PlyrCtrlGetPadPlayer(int index);
int PlyrCtrlGetPadTeam(int index);
int MiniGameGetType(void);
int TutorialIsActive(void);
int ScrmGetDown(void);
int ScrmGetOffenseTeam(void);
int ScrmGetConversionKind(void);
int GameTextFindPlayerPad(int index);
int sprintf(char *pBuffer, const char *pFormat, ...);
void UISUnloadScreen(void *p, int a, int b, int c);

unsigned char HudGetPadSlot(int id);
void HudEnableMashCycle(unsigned char value);
void HudCycleMashPrompt(void);
void HudSetScore(int a, int b);
}

static unsigned char _Hud_bMashCycle = 0;
static char _Hud_szMash[] = "Mash";
static char _Hud_szPress[] = "Press";
static int _Hud_iMashOffenseId = 0;
static int _Hud_iMashDefenseId = 0;
static unsigned char _Hud_uMashOffensePad = 4;
static unsigned char _Hud_uMashDefensePad = 4;
static unsigned char _Hud_uMashArg = 0;
static unsigned char _Hud_uMashNextPad = 0;
static unsigned char _Hud_bHidden = 0;

static char _Hud_szMessage[0x52];
static Entry_80219044 _Hud_ScoreText;
static Entry_80219044 _Hud_MessageText;
static Entry_80219044 _Hud_MashText;
static Entry_80219044 _Hud_PressText;
static char _Hud_szScore[4];

extern "C" {

/* Returns the slot of controller id: in modes above 1, controllers whose
   PlyrCtrlGetPadTeam value is 1 fill the slots from the front and those with 0 from
   the back; otherwise each controller keeps its own index. */
unsigned char HudGetPadSlot(int id)
{
    char order[4];
    int first = 0;
    int last = 3;
    unsigned char i;

    for (i = 0; i <= 3; i++) {
        order[i] = -1;
    }
    for (i = 0; i <= 3; i++) {
        int index = GameTextFindPlayerPad(i);

        if (index != -1) {
            int side = PlyrCtrlGetPadTeam(index);
            int mode = MiniGameGetType();

            if (mode != 0 && mode != 1) {
                if (side == 1) {
                    order[first++] = i;
                } else if (side == 0) {
                    order[last--] = i;
                }
            } else if (side == 1 || side == 0) {
                order[i] = i;
            }
        }
    }
    for (i = 0; i <= 3; i++) {
        if ((unsigned char)order[i] == id) {
            return i;
        }
    }
    return 0;
}

int HudIsPadPromptAllowed(unsigned char id)
{
    return 1;
}

void HudUpdateMashPrompt(unsigned char id)
{
    int args[4];
    Object_80039F5C *p;
    unsigned char own;

    if (TutorialIsActive()) {
        return;
    }
    p = 0;
    {
        int index = GameTextFindPlayerPad(id);

        if (index != -1) {
            p = PlyrCtrlGetPadPlayer(index);
        }
    }
    if (p == 0) {
        return;
    }
    own = (p->mId >> 8 & 0xFF) == ScrmGetOffenseTeam();
    args[2] = _Hud_uMashArg;
    _Hud_MashText.mpText = _Hud_szMash;
    args[3] = (int)&_Hud_MashText;
    _Hud_MashText.mLength = strlen(_Hud_MashText.mpText);
    if (p->mUnknown8 != 0xFF) {
        if (!own) {
            if (_Hud_iMashDefenseId == p->mId && _Hud_uMashDefensePad != id) {
                if (_Hud_uMashDefensePad != 4) {
                    args[0] = HudGetPadSlot(_Hud_uMashDefensePad);
                    args[1] = 0;
                    if (VptManagerGetPassIcons()) {
                        UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
                    }
                }
                args[0] = HudGetPadSlot(id);
                args[1] = 1;
                if (VptManagerGetPassIcons() && HudIsPadPromptAllowed(id)) {
                    UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
                }
                _Hud_uMashDefensePad = id;
            }
        }
        if (own) {
            if (_Hud_iMashOffenseId == p->mId && _Hud_uMashOffensePad != id) {
                if (_Hud_uMashOffensePad != 4) {
                    args[0] = HudGetPadSlot(_Hud_uMashOffensePad);
                    args[1] = 0;
                    if (VptManagerGetPassIcons()) {
                        UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
                    }
                }
                args[0] = HudGetPadSlot(id);
                args[1] = 1;
                if (VptManagerGetPassIcons() && HudIsPadPromptAllowed(id)) {
                    UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
                }
                _Hud_uMashOffensePad = id;
            }
        }
    }
    if (!own) {
        if (_Hud_uMashDefensePad == id && (_Hud_iMashDefenseId == 0 || _Hud_iMashDefenseId != p->mId)) {
            args[0] = HudGetPadSlot(id);
            args[1] = 0;
            if (VptManagerGetPassIcons()) {
                UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
            }
            _Hud_uMashDefensePad = 4;
        }
    }
    if (own) {
        if (_Hud_uMashOffensePad == id && (_Hud_iMashOffenseId == 0 || _Hud_iMashOffenseId != p->mId)) {
            args[0] = HudGetPadSlot(id);
            args[1] = 0;
            if (VptManagerGetPassIcons()) {
                UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
            }
            _Hud_uMashOffensePad = 4;
        }
    }
}

void HudReset(void)
{
    _Hud_bMashCycle = 1;
    _Hud_iMashOffenseId = 0;
    _Hud_iMashDefenseId = 0;
    _Hud_uMashOffensePad = 4;
    _Hud_uMashDefensePad = 4;
    _Hud_uMashNextPad = 0;
    _Hud_bHidden = 0;
    HudSetGameBreakerMeter(0, 0.0f, 0, 0);
    HudSetGameBreakerMeter(1, 0.0f, 0, 0);
    HudSetEvent1A(0, 0);
    HudSetEvent1A(1, 0);
    if (ChallengeIsActive()) {
        HudSetScore(0, ChalGetCurrent()->mUnknown1AC);
        HudSetScore(1, ChalGetCurrent()->mUnknown1A8);
    } else {
        HudSetScore(0, 0);
        HudSetScore(1, 0);
    }
    HudSetGameBreakerMeter(1, 0.0f, 0, 0);
    HudSetGameBreakerMeter(0, 0.0f, 0, 0);
    HudSetGameBreakerLevel(0, 0);
    HudSetGameBreakerLevel(1, 0);
    HudResetGameBreaker(0);
    HudResetGameBreaker(1);
}

void HudStart(void)
{
    HudReset();
    switch (MiniGameGetType()) {
    case 0:
    case 1:
    case 2:
        UISLoadScreen(gUISMainInfo, 3, 0x10, 0, 0);
        break;
    default:
        UISLoadScreen(gUISMainInfo, 3, 3, 0, 0);
        if (TutorialIsActive()) {
            UISLoadScreen(gUISMainInfo, 7, 0x10, 0, 0);
        }
        break;
    }
    HudCycleMashPrompt();
    HudEnableMashCycle(1);
}

void HudEnableMashCycle(unsigned char value)
{
    _Hud_bMashCycle = value;
}

void HudCycleMashPrompt(void)
{
    if (_Hud_bMashCycle) {
        HudUpdateMashPrompt(_Hud_uMashNextPad);
        _Hud_uMashNextPad++;
        _Hud_uMashNextPad %= 4;
    }
}

void HudSetScore(int a, int b)
{
    int args[2];

    switch (GameOptionsGet(14)) {
    case 1:
    case 2:
        break;
    default:
        args[0] = a != 0;
        sprintf(_Hud_szScore, "%d", b);
        _Hud_ScoreText.mpText = _Hud_szScore;
        args[1] = (int)&_Hud_ScoreText;
        _Hud_ScoreText.mLength = strlen(_Hud_ScoreText.mpText);
        UISProcessHint(gUISMainInfo, 0x8000000B, 2, args);
        break;
    }
}

void HudSetDown(void)
{
    int args[1];
    int count = ScrmGetDown();

    if (count > 4) {
        count = ScrmGetDown() + ScrmGetConversionKind();
    }
    args[0] = count;
    UISProcessHint(gUISMainInfo, 0x80000010, 1, args);
}

void HudShowAlert(const char *pText)
{
    Entry_80219044 *args[1];

    strncpy(_Hud_szMessage, pText, 0x1D);
    args[0] = &_Hud_MessageText;
    args[0]->mpText = _Hud_szMessage;
    args[0]->mLength = strlen(args[0]->mpText);
    UISProcessHint(gUISMainInfo, 0x8000000C, 1, args);
    AudmonEventPost(0x13, 0);
}

void HudShowCallout(const char *pText)
{
    Entry_80219044 *args[1];

    strncpy(_Hud_szMessage, pText, sizeof(_Hud_szMessage));
    args[0] = &_Hud_MessageText;
    args[0]->mpText = _Hud_szMessage;
    args[0]->mLength = strlen(args[0]->mpText);
    UISProcessHint(gUISMainInfo, 0x80000018, 1, args);
    AudmonEventPost(0x13, 0);
}

void HudSetMashPlayers(int a, int b, unsigned char c)
{
    _Hud_iMashOffenseId = a;
    _Hud_iMashDefenseId = b;
    _Hud_uMashArg = c;
}

void HudHideMashPrompts(void)
{
    int args[4];

    args[2] = 0;
    _Hud_MashText.mpText = _Hud_szMash;
    args[3] = (int)&_Hud_MashText;
    _Hud_MashText.mLength = strlen(_Hud_MashText.mpText);
    if (_Hud_uMashDefensePad != 4) {
        args[0] = HudGetPadSlot(_Hud_uMashDefensePad);
        args[1] = 0;
        if (VptManagerGetPassIcons()) {
            UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
        }
        _Hud_uMashDefensePad = 4;
    }
    if (_Hud_uMashOffensePad != 4) {
        args[0] = HudGetPadSlot(_Hud_uMashOffensePad);
        args[1] = 0;
        if (VptManagerGetPassIcons()) {
            UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
        }
        _Hud_uMashOffensePad = 4;
    }
}

void HudClearMashPlayers(int a, int b)
{
    if (_Hud_iMashOffenseId == a && _Hud_iMashDefenseId == b) {
        _Hud_iMashOffenseId = 0;
        _Hud_iMashDefenseId = 0;
    }
}

void HudShowPressPrompt(int team)
{
    int args[4];

    if (PlyrCtrlGetTeamPad(team) == 0xFF || !GamebreakerIsEarned(team) || GamebreakerIsActive(team)) {
        return;
    }
    if (team == 0) {
        args[0] = 3;
    } else if (team == 1) {
        args[0] = 0;
    }
    args[1] = 1;
    args[2] = 1;
    _Hud_PressText.mpText = _Hud_szPress;
    args[3] = (int)&_Hud_PressText;
    _Hud_PressText.mLength = strlen(_Hud_PressText.mpText);
    if (VptManagerGetPassIcons()) {
        UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
    }
}

void HudHidePressPrompt(int team)
{
    int args[4];

    if (PlyrCtrlGetTeamPad(team) == 0xFF) {
        return;
    }
    if (team == 0) {
        args[0] = 3;
    } else if (team == 1) {
        args[0] = 0;
    }
    args[1] = 0;
    args[2] = 1;
    _Hud_PressText.mpText = _Hud_szPress;
    args[3] = (int)&_Hud_PressText;
    _Hud_PressText.mLength = strlen(_Hud_PressText.mpText);
    if (VptManagerGetPassIcons()) {
        UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
    }
}

void HudStop(void)
{
    HudReset();
    switch (MiniGameGetType()) {
    case 0:
    case 1:
    case 2:
        UISUnloadScreen(gUISMainInfo, 3, 0x10, 1);
        break;
    default:
        UISUnloadScreen(gUISMainInfo, 3, 3, 1);
        if (TutorialIsActive()) {
            UISUnloadScreen(gUISMainInfo, 7, 0x10, 1);
        }
        break;
    }
    HudEnableMashCycle(0);
}

void HudPost3AOn(void)
{
    int args[1];

    args[0] = 1;
    UISProcessHint(gUISMainInfo, 0x8000003A, 1, args);
}

void HudPost3AOff(void)
{
    int args[1];

    args[0] = 0;
    UISProcessHint(gUISMainInfo, 0x8000003A, 1, args);
}

void HudHide(void)
{
    int args[1];

    _Hud_bHidden = 1;
    args[0] = 0;
    UISProcessHint(gUISMainInfo, 0x8000001B, 1, args);
}

void HudUnhide(void)
{
    int args[1];

    _Hud_bHidden = 0;
    args[0] = 1;
    UISProcessHint(gUISMainInfo, 0x8000001B, 1, args);
}

void HudHideOverlay(void)
{
    int args[1];

    _Hud_bHidden = 1;
    args[0] = 1;
    if (!TutorialIsActive()) {
        UISProcessHint(gUISMainInfo, 0x80000067, 1, args);
    }
}

void HudShowOverlay(void)
{
    int args[1];

    _Hud_bHidden = 0;
    args[0] = 0;
    UISProcessHint(gUISMainInfo, 0x80000067, 1, args);
}

unsigned char HudIsHidden(void)
{
    return _Hud_bHidden;
}

}
