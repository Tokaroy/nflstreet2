/* Player model switches: sets and reads the per-part switch values that choose which
   pieces of a player model are shown. */

#include "game/PlyrObj.h"
#include "engine/llmodel.h"

extern "C" {
static int _PlyrSwitch_aKeyParts[31][2] = {
    {2, 6},
    {1, 4},
    {1, 4},
    {1, 4},
    {1, 6},
    {13, 0},
    {4, 0},
    {9, 0},
    {9, 0},
    {10, 0},
    {7, 0},
    {7, 0},
    {12, 2},
    {12, 3},
    {4, 0},
    {6, 0},
    {4, 0},
    {5, 0},
    {6, 0},
    {52, 1},
    {52, 1},
    {3, 1},
    {1, 1},
    {1, 1},
    {1, 1},
    {1, 8},
    {1, 8},
    {1, 7},
    {1, 0},
    {1, 11},
    {1, 11},
};

int PlyrSwitchGet(int index, int key);

void PlyrSwitchSet(int index, int key, int value)
{
    PlyrObj_t *pObject = PlyrObjsGet(index);
    ModelSwapSetState(&pObject->mUnknown1164[_PlyrSwitch_aKeyParts[key][1]].mUnknown20, key, value);
    switch (key) {
    case 6:
        ModelSwapSetState(&pObject->mUnknown1164[10].mUnknown20, 6, value);
        break;
    case 25:
    case 26:
        if (PlyrSwitchGet(index, 27) != 255)
            ModelSwapSetState(&pObject->mUnknown1164[8].mUnknown20, key, value);
        else
            ModelSwapSetState(&pObject->mUnknown1164[8].mUnknown20, key, 255);
        break;
    case 27:
        ModelSwapSetState(&pObject->mUnknown1164[7].mUnknown20, key, value);
        break;
    case 28:
        ModelSwapSetState(&pObject->mUnknown1164[9].mUnknown20, 28, value);
        break;
    case 29:
    case 30:
        ModelSwapSetState(&pObject->mUnknown1164[11].mUnknown20, key, value);
        break;
    case 0:
        ModelSwapSetState(&pObject->mUnknown1164[6].mUnknown20, 0, value);
        break;
    case 5:
    default:
        break;
    }
}

int PlyrSwitchGet(int index, int key)
{
    PlyrObj_t *pObject = PlyrObjsGet(index);
    return pObject->mUnknown1164[_PlyrSwitch_aKeyParts[key][1]].mUnknown20.mUnknown8[key];
}
}
