// PlayerMoveState.cpp: runs the movement-state handler for a player's current
// movement state each frame, and the turn-in-place handler.



extern "C" void PlayerMoveAnimUpdateState(Object_80039F5C *p)
{
    _PlayerMoveAnim_apStateFuncs[p->mUnknown512.mUnknown14](p);
}

extern "C" void PlayerMoveAnimUpdateTurn(Object_80039F5C *p)
{
    unsigned short key=AnimStGetCurrentState(p->mpUnknown792);
    PlyrMoveCmd_t *next=&p->mUnknown528;
    PlyrMoveCmd_t *current=&p->mUnknown512;
    int difference=MathAngleDiff(current->mUnknown4,current->mUnknown8);
    if(difference<=0x2E38E2 || current->mUnknown0==0.0f) {
        key=74; next->mUnknown14=1;
        next->mUnknown4=current->mUnknown4;
        next->mUnknown8=current->mUnknown8;
        p->mUnknown528.mUnknown0=p->mUnknown512.mUnknown0;
    } else if(difference<=0x56C16B && !(p->mUnknown492>gPlyrMoveSideSpeed)) {
        key=160;
        float speed=gPlyrMoveSideSpeed*0.18f/gPlyrMoveSideSpeed;
        next->mUnknown0=current->mUnknown0>=speed?current->mUnknown0:speed;
        next->mUnknown14=current->mUnknown14;
        next->mUnknown4=current->mUnknown4;
    } else if(difference>0x56C16B && !(p->mUnknown492>gPlyrMoveBackSpeed)) {
        key=74;next->mUnknown0=current->mUnknown0;
        next->mUnknown14=current->mUnknown14;
        next->mUnknown4=current->mUnknown4;
    } else {
        // FAKEMATCH: the do-while(0) block weights these pointer uses by loop depth so the next pointer outranks current in register allocation.
        do {
            next->mUnknown14=1;
            next->mUnknown4=current->mUnknown4;
            next->mUnknown8=current->mUnknown8;
        } while(0);
        p->mUnknown528.mUnknown0=p->mUnknown512.mUnknown0;
    }
    if(!PlayerMoveAnimCheckReverse(p,key) && AnimStGetCurrentState(p->mpUnknown792)!=key)
        AnimStStartState(p->mpUnknown792,p->mpUnknown796,p->mpUnknown800,key,1.0f,p);
}
