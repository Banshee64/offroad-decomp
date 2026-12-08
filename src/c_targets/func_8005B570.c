/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 (*D_8008DF40)(s32, s32);
extern s32 D_8008DF44;

#define sErrorCallback D_8008DF40
#define sErrorCallbackArg D_8008DF44

void SeqLoadReportError(s32 error)
{
    if (sErrorCallback != 0) {
        sErrorCallback(sErrorCallbackArg, error);
    }
}
