/* Defender alignment before the snap: walks or turns a player to his alignment spot (approach,
   shuffle and turn animations, sidestepping a defender found in his lane) and runs the lane
   approach phases. */

#include "game/PlyrInfo.h"
#include "game/ScrmPlayResult.h"
#include "game/AudmonEvent.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/Vec3Magnitude.h"
#include "game/AnimStCalls.h"
#include <math.h>

struct PlyrAlignApproachState_t {
  unsigned char unk_0x0, unk_0x1, unk_0x2, unk_0x3;
  FieldPoint_t mLaneTargets[2];
  unsigned short mLaneTargetIndex;
  unsigned char unk_0x16[8];
  unsigned short mLanePhase;
  unsigned char unk_0x20[4];
  int unk_0x24;
  unsigned char unk_0x28[16];
  int mLaneApproachHeading;
  unsigned char unk_0x3C[16];
  unsigned char unk_0x4C, unk_0x4D;
};
static float _PlyrAlign_fSetupDepth = 1.2f;
static float _PlyrAlign_fSlowRange = 3.0f;
static float _PlyrAlign_fTurnScale = 0.75f;
static float _PlyrAlign_fArriveRangeNear = 0.4f;
static float _PlyrAlign_fLaneSteerAngle = 60.0f;
extern "C" {
FieldPoint_t ScrmGetTeamSetupSpot(int);
void Vec2Sub(void *, void *, void *);
int MathArcTan2(float, float);
int MathAngleDiff(int, int);
int PlyrTurnAnimFindArrive(PlyrInfo_t *, int *, FieldPoint_t, int, int);
int PlyrTurnAnimFindStart(PlyrInfo_t *, int *, FieldPoint_t, int, int);
int PlyrTurnAnimBegin(PlyrInfo_t *, int, FieldPoint_t, int, int);
void PlayerReleaseJointCtrls(PlyrInfo_t *);
int PlayerActionIsFacingPoint(PlyrInfo_t *, FieldPoint_t *, float);
void PlyrAlignStartShuffle(PlyrInfo_t *, PlyrAlignApproachState_t *, int, float);
void PlyrTurnSetTarget(PlyrInfo_t *, int, int, int, float);
int ScrmGetDefenseTeam(void);
int ScrmGetOffenseTeam(void);
int AssignFindNearestInLane(PlyrInfo_t *, int, void *, int, float, int, float);
int PlayerActionIsNearLine(PlyrInfo_t *);
void PlayerPathStartSideAnim(PlyrInfo_t *, int, int);
int PlayerPathIsLaneClear(PlyrInfo_t *, FieldPoint_t *);

void PlyrAlignMoveToTarget(PlyrInfo_t *player, FieldPoint_t *target, int angle) {
  PlyrAlignApproachState_t *state = (PlyrAlignApproachState_t *)&player->mUnknown336;
  FieldPoint_t goal;
  FieldPoint_t delta;
  goal = ScrmGetTeamSetupSpot(player->mIdBytes[2]);
  int value;
  Vec2Sub(&delta, target, &player->mMotion.mPos);
  float distance = Vec2Magnitude(&delta);
  int direction = MathArcTan2(delta.mY, delta.mX);
  if (!(player->mMotion.mUnknown28 <= 0.006f)) {
    int beyond = target->mY > goal.mY + 2.0f;
    if (!state->unk_0x24) {
      if (PlyrTurnAnimFindArrive(player, &value, *target, angle, beyond)) {
        PlyrTurnAnimBegin(player, value, *target, angle, beyond);
        state->unk_0x4C = 1;
        return;
      }
    }
  }
  if ((!(distance <= 0.65f) && !state->unk_0x24) ||
      (!(distance <= _PlyrAlign_fArriveRangeNear) && state->unk_0x24) || state->unk_0x3) {
    PlayerReleaseJointCtrls(player);
    int facing;
    int isFacing;
    // FAKEMATCH: do-while(0) loop-depth weighting raises facing's register priority
    do {
      facing = MathArcTan2(delta.mY, delta.mX);
      isFacing = PlayerActionIsFacingPoint(player, target, distance);
    } while (0);
    if (isFacing) {
      // FAKEMATCH: do-while(0) loop-depth weighting for the facing, state and target registers
      do { PlyrAlignStartShuffle(player, state, facing,
                  fabsf(player->mMotion.mPos.mX - target->mX)); } while (0);
      return;
    }
    if (state->unk_0x3)
      return;
    if (state->unk_0x24) {
      float strength = 0.72f;
      if (!(distance > _PlyrAlign_fSlowRange))
        strength = (distance / _PlyrAlign_fSlowRange) * strength;
      PlyrTurnSetTarget(player, 0xC00000, 2, 0, _PlyrAlign_fTurnScale);
      player->mUnknown512.mUnknown0 = strength;
      player->mUnknown512.mUnknown14 = 1;
      // FAKEMATCH: do-while(0) loop-depth weighting raises facing's register priority
      do { player->mUnknown512.mUnknown8 = facing; } while (0);
    } else {
      if (!(distance <= 8.0f)) {
        if (!(player->mMotion.mUnknown28 >= 0.006f)) {
          int option = 0;
          if (player->mFlags & 0x40000)
            option = 1;
          if (PlyrTurnAnimFindStart(player, &value, *target, direction, option))
            goto selected;
          if (option) {
            if (PlyrTurnAnimFindStart(player, &value, *target, direction, 0))
              goto selected;
          }
        }
        player->mUnknown512.mUnknown14 = 1;
        player->mUnknown512.mUnknown0 = 0.72f;
        player->mUnknown512.mUnknown8 = facing;
        goto adjust;
      } else {
        if (!(player->mMotion.mUnknown28 >= 0.006f) &&
            MathAngleDiff(facing, angle) <= 0x11C71B) {
          int option = 0;
          if (player->mFlags & 0x40000)
            option = 1;
          if (!state->unk_0x24) {
            if (PlyrTurnAnimFindStart(player, &value, *target, direction, option))
              goto selected;
            if (option) {
              if (PlyrTurnAnimFindStart(player, &value, *target, direction, 0))
                goto selected;
            }
          }
        }
        goto rest;
      }
    selected: {
        PlyrTurnAnimBegin(player, value, *target, direction, 0);
        state->unk_0x4D = 1;
        return;
      }
    rest:
      if (!(distance <= 2.0f)) {
        if (MathAngleDiff(facing, angle) > 0x18E38E) {
          player->mUnknown512.mUnknown14 = 3;
          player->mUnknown512.mUnknown8 = angle;
          player->mUnknown512.mUnknown0 = 0.5f;
        } else {
          player->mUnknown512.mUnknown14 = 3;
          player->mUnknown512.mUnknown8 = angle;
          player->mUnknown512.mUnknown0 = 0.5f;
        }
      } else if (MathAngleDiff(facing, angle) > 0x18E38E) {
        player->mUnknown512.mUnknown14 = 3;
        player->mUnknown512.mUnknown8 = angle;
        player->mUnknown512.mUnknown0 = 0.4f;
      } else {
        player->mUnknown512.mUnknown14 = 3;
        player->mUnknown512.mUnknown8 = angle;
        player->mUnknown512.mUnknown0 = 0.2f;
      }
    }
  adjust:
    // FAKEMATCH: do-while(0) puts the store in its own block, so the team call issues first
    do { player->mUnknown512.mUnknown4 = facing; } while (0);
    int team = ScrmGetDefenseTeam();
    unsigned char i = 0;
    // FAKEMATCH: empty do-while(0) keeps the counter's li between the two team calls
    do { } while (0);
    unsigned int count = ScrmGetTeamPlayerCount(team);
    for (; i < count; ++i) {
      int value;
      if (AssignFindNearestInLane(player, player->mIdBytes[2], &value, 0x155555, 5.0f,
                      facing, 1.0f)) {
        if (MathAngleDiff(facing, 0) <= 0x2AAAA9) {
          player->mUnknown512.mUnknown4 += (int)(_PlyrAlign_fLaneSteerAngle * 46603.379f);
          break;
        }
        if (MathAngleDiff(facing, 0x800000) <= 0x2AAAA9) {
          player->mUnknown512.mUnknown4 -= (int)(_PlyrAlign_fLaneSteerAngle * 46603.379f);
          break;
        }
      }
    }
    player->mFlags &= ~0x40000u;
    return;
  }
  {
    int current = AnimStGetCurrentState(player->mpUnknown792);
    if (!(player->mMotion.mPos.mY >=
          ScrmGetTeamSetupSpot(player->mIdBytes[2]).mY + 0.15625f + _PlyrAlign_fSetupDepth)) {
      if (current != 86) {
        player->mUnknown512.mUnknown14 = 3;
        player->mUnknown512.mUnknown4 = 0x400000;
        player->mUnknown512.mUnknown8 = angle;
        player->mUnknown512.mUnknown0 = 0.2f;
      }
      return;
    }
    int limit = 0x38E38;
    if (!state->unk_0x24)
      limit = 0xE38E3;
    if (!state->unk_0x3 &&
        MathAngleDiff(player->mMotion.mFacing, angle) > limit) {
      player->mUnknown512.mUnknown8 = angle;
      player->mUnknown512.mUnknown14 = 1;
      player->mUnknown512.mUnknown4 = angle;
      player->mUnknown512.mUnknown0 = 0.0f;
      player->mMotion.mUnknown28 = 0.0f;
      return;
    }
    if (MathAngleDiff(player->mMotion.mFacing, player->mMotion.mUnknown32) >
            0x2E38E3 &&
        MathAngleDiff(player->mMotion.mFacing, 0xC00000) <= 0x18E38D &&
        (current == 74 || current == 160 || current == 73) &&
        !PlayerActionIsNearLine(player)) {
      AnimStStartState(player->mpUnknown792, player->mpUnknown796,
                  player->mpUnknown800, 73, 1.0f, player);
      AnimStStartState(player->mpUnknown792, player->mpUnknown796,
                  player->mpUnknown800, 85, 1.0f, player);
    }
    // FAKEMATCH: do-while(0) loop-depth weighting raises the state pointer's register priority
    do { state->unk_0x1 = 0; } while (0);
  }
}
void PlyrAlignUpdateLane(PlyrInfo_t *player) {
  PlyrAlignApproachState_t *state = (PlyrAlignApproachState_t *)&player->mUnknown336;
  FieldPoint_t delta;
  switch (state->mLanePhase) {
  case 0: {
    Vec2Sub(&delta, &state->mLaneTargets[state->mLaneTargetIndex],
                &player->mMotion.mPos);
    Vec2Magnitude(&delta);
    MathArcTan2(delta.mY, delta.mX);
    state->mLanePhase = 2;
    break;
  }
  case 3: {
    if (AnimStGetCurrentState(player->mpUnknown792) != 28) {
      PlayerPathStartSideAnim(player, 1, 1);
      break;
    }
    int change = 0;
    if (player->mFlags & 4) {
      player->mFlags &= ~4u;
      change = 1;
    } else if (PlayerPathIsLaneClear(player, &state->mLaneTargets[state->mLaneTargetIndex]) != 1 ||
               !(player->mMotion.mPos.mY >=
                 state->mLaneTargets[state->mLaneTargetIndex].mY + 0.3f))
      change = 1;
    if (change == 1) {
      PlayerPathStartSideAnim(player, 8, 1);
      state->mLanePhase = 1;
    }
    break;
  }
  case 2: {
    if (PlayerPathIsLaneClear(player, &state->mLaneTargets[state->mLaneTargetIndex]) == 1) {
      Vec2Sub(&delta, &state->mLaneTargets[state->mLaneTargetIndex],
                  &player->mMotion.mPos);
      float distance = Vec2Magnitude(&delta);
      int direction = MathArcTan2(delta.mY, delta.mX);
      if (!(distance <= 0.3f) && MathAngleDiff(direction, 0xC00000) <= 0x2AAAA9) {
        if (player->mUnknown560.mFlags.mBytes[0] ||
            !(player->mMotion.mPos.mY >=
              ScrmGetTeamSetupSpot(player->mIdBytes[2]).mY + 0.15625f +
                  _PlyrAlign_fSetupDepth * 0.5f)) {
          PlayerPathStartSideAnim(player, 1, 2);
          state->mLanePhase = 1;
        } else {
          player->mUnknown512.mUnknown15 = 28;
          player->mUnknown512.mUnknown14 = 1;
          player->mUnknown512.mUnknown8 = direction;
          player->mUnknown512.mUnknown4 = direction;
          player->mUnknown512.mUnknown0 = 0.15f;
        }
      } else {
        FieldPoint_t goal = ScrmGetTeamSetupSpot(ScrmGetOffenseTeam());
        FieldPoint_t point = goal;
        FieldPoint_t offset;
        point.mY -= 5.0f;
        Vec2Sub(&offset, &point, &player->mMotion.mPos);
        state->mLaneApproachHeading = MathArcTan2(offset.mY, offset.mX);
        PlayerPathStartSideAnim(player, 1, 2);
        state->mLanePhase = 1;
      }
    } else {
      PlayerPathStartSideAnim(player, 1, 1);
      state->mLanePhase = 1;
    }
    break;
  }
  case 1:
    if (player->mFlags & 4) {
      player->mFlags &= ~4u;
      PlayerPathStartSideAnim(player, 8, 1);
    }
    break;
  }
  switch (state->mLanePhase) {
  case 2:
  case 3:
    AudmonEventPostId(119, &player->mMotion.mPos, player->mId, 0, 0, 0);
    break;
  }
}
}
