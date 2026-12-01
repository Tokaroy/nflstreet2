#ifndef GAME_LIVEPLAYPHASE_H
#define GAME_LIVEPLAYPHASE_H

/* The game phase that runs while the ball is live. The game calls the
   current phase object's OnEnter, OnUpdate and OnExit from its phase table;
   mini-games and the tutorial install derived objects. */

class LivePlayPhase {
public:
    virtual void InitState();
    virtual void Shutdown();
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit();
};

#endif
