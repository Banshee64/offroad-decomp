/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 (*D_80084A90)(s32, s32);
extern s32 D_80084A94;

#define sErrorCallback D_80084A90
#define sErrorCallbackArg D_80084A94

void SeqReportError(s32 error)
{
    if (sErrorCallback != 0) {
        sErrorCallback(sErrorCallbackArg, error);
    }
}
