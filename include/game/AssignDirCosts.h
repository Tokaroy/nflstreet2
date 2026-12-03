#ifndef GAME_ASSIGNDIRCOSTS_H
#define GAME_ASSIGNDIRCOSTS_H

/* Eight per-direction costs, one per 45-degree sector, cleared and filled by
   AssignDirEvaluate/AssignDirEvaluateVs through the callback table _Assign_aDirScorers. */
struct AssignDirCosts_t {
    float mCost[8];
};

#endif
