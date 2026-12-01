#ifndef GAME_GAMEENDPHASE_H
#define GAME_GAMEENDPHASE_H

/* The game phase after the final whistle: it plays the end-of-game scene,
   opens the game summary, shows the feat awards and the game leaders and then
   stops the game. Mini-games install derived objects. */

class GameEndPhase {
public:
    virtual void InitState();
    virtual void Shutdown();
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit();
    virtual void ShowEndScreen();
    virtual void HideEndScreen();
    virtual void OpenSummaryScreen();
    virtual void CloseSummaryScreen();
    virtual int SkipsLeaderScene();
    virtual int SkipsCelebration();
};

/* The active game-end phase object. */
extern GameEndPhase *gGameEndPhase;

#endif
