/* Start and stop of the ball-following camera mode, and its mode record. */

#include "game/cammain.h"

static unsigned char _CamBall_bActive = 0;

extern "C" {
void CamBallMsgFunc(GameCamera_t *pCamera, int msg, int arg);

void CamBallInit(GameCamera_t *pCamera, CameraDesc_t *pDesc)
{
    pCamera->mUnknownDC = CamBallMsgFunc;
    _CamBall_bActive = 1;
}

void CamBallUninit(GameCamera_t *pCamera)
{
    _CamBall_bActive = 0;
}
}

CamMode_t CamBallMode = { CamBallInit, CamBallUninit, 0 };
