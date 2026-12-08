/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 (*D_80084A90)(s32, s32);
extern s32 D_80084A94;

#define sErrorCallback D_80084A90
#define sErrorCallbackArg D_80084A94

void SeqSetErrorCallback(s32 (*callback)(s32, s32), s32 arg)
{
    sErrorCallback = callback;
    sErrorCallbackArg = arg;
}
