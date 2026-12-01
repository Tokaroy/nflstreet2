#ifndef GAME_PLYRCTRLGETTEAMPAD_H
#define GAME_PLYRCTRLGETTEAMPAD_H

/* Returns the byte stored for team 0 or 1, or 0xFF for any other value. */
extern "C" unsigned char PlyrCtrlGetTeamPad(int team);

#endif
