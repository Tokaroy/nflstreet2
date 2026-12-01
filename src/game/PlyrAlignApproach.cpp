/* Selects approach commands and advances lane movement during player alignment. */

#include "game/Object_80039F5C.h"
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
extern "C" {
extern float lbl_803EAD38, lbl_803EAD3C, lbl_803EAD40, lbl_803EAD44,
    lbl_803EAD48;
FieldPoint_t ScrmGetTeamSetupSpot(int);
void Vec2Sub(void *, void *, void *);
int MathArcTan2(float, float);
int MathAngleDiff(int, int);
int PlyrTurnAnimFindArrive(Object_80039F5C *, int *, FieldPoint_t, int, int);
int PlyrTurnAnimFindStart(Object_80039F5C *, int *, FieldPoint_t, int, int);
int PlyrTurnAnimBegin(Object_80039F5C *, int, FieldPoint_t, int, int);
void PlayerReleaseJointCtrls(Object_80039F5C *);
int PlayerActionIsFacingPoint(Object_80039F5C *, FieldPoint_t *, float);
void PlyrAlignStartShuffle(Object_80039F5C *, PlyrAlignApproachState_t *, int, float);
void PlyrTurnSetTarget(Object_80039F5C *, int, int, int, float);
int ScrmGetDefenseTeam(void);
int ScrmGetOffenseTeam(void);
int AssignFindNearestInLane(Object_80039F5C *, int, void *, int, float, int, float);
int PlayerActionIsNearLine(Object_80039F5C *);
void PlayerPathStartSideAnim(Object_80039F5C *, int, int);
int PlayerPathIsLaneClear(Object_80039F5C *, FieldPoint_t *);

void PlyrAlignMoveToTarget(Object_80039F5C *player, FieldPoint_t *target, int angle) {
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
      (!(distance <= lbl_803EAD44) && state->unk_0x24) || state->unk_0x3) {
    PlayerReleaseJointCtrls(player);
    int facing = MathArcTan2(delta.mY, delta.mX);
    if (PlayerActionIsFacingPoint(player, target, distance)) {
      PlyrAlignStartShuffle(player, state, facing,
                  fabsf(player->mMotion.mPos.mX - target->mX));
      return;
    }
    if (state->unk_0x3)
      return;
    if (state->unk_0x24) {
      float strength = 0.72f;
      if (!(distance > lbl_803EAD3C))
        strength = (distance / lbl_803EAD3C) * strength;
      PlyrTurnSetTarget(player, 0xC00000, 2, 0, lbl_803EAD40);
      player->mUnknown512.mUnknown0 = strength;
      player->mUnknown512.mUnknown14 = 1;
      player->mUnknown512.mUnknown8 = facing;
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
    player->mUnknown512.mUnknown4 = facing;
    unsigned int count = ScrmGetTeamPlayerCount(ScrmGetDefenseTeam());
    for (unsigned char i = 0; i < count; ++i) {
      int value;
      if (AssignFindNearestInLane(player, player->mIdBytes[2], &value, 0x155555, 5.0f,
                      facing, 1.0f)) {
        if (MathAngleDiff(facing, 0) <= 0x2AAAA9) {
          player->mUnknown512.mUnknown4 += (int)(lbl_803EAD48 * 46603.379f);
          break;
        }
        if (MathAngleDiff(facing, 0x800000) <= 0x2AAAA9) {
          player->mUnknown512.mUnknown4 -= (int)(lbl_803EAD48 * 46603.379f);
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
          ScrmGetTeamSetupSpot(player->mIdBytes[2]).mY + 0.15625f + lbl_803EAD38)) {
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
    state->unk_0x1 = 0;
  }
}
void PlyrAlignUpdateLane(Object_80039F5C *player) {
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
                  lbl_803EAD38 * 0.5f)) {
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
