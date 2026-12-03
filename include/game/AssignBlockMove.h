#ifndef GAME_ASSIGNBLOCKMOVE_H
#define GAME_ASSIGNBLOCKMOVE_H

/* One move of the list AssignEngagePickMoveTable returns from _Assign_apBlockMoves; AssignEngageUpdateMoves
   walks it until key 0xFFFF. */
struct AssignBlockMove_t {
    int mKey;
    float mUnknown4;
    int mUnknown8;
};

#endif
