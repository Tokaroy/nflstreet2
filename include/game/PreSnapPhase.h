#ifndef GAME_PRESNAPPHASE_H
#define GAME_PRESNAPPHASE_H

/* The game phase before the snap: play selection, the pre-snap speech and the
   play clock, until the offense snaps the ball. Mini-games and the tutorial
   install derived objects. */

class PreSnapPhase {
public:
    virtual ~PreSnapPhase() {}
    virtual void InitState();
    virtual void Shutdown();
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit(float dt);
    virtual void UnusedHook();
    virtual unsigned char AllowsPressPrompts() { return 1; }
    virtual void ReleaseHeldBalls();
    virtual void AssignControlledPlayers();
    virtual void SetupCamera();
    virtual int CanSnap();

    int GetPickTime();
    void SetPickTime(short value);
    int GetSnapTime();
    void SetSnapTime(short value);
    void SetTempo(int value);
    int GetTempo();
    int IsSlotInLookMode(int index);
    int IsSlotLocked(int index);
    int IsSkipRequested();
};

/* .sdata word whose initial value is the object at 0x803EC914, the .sbss word
   in which 0x800CF100 stores this vtable. */
extern PreSnapPhase *gPreSnapPhase;

#endif
