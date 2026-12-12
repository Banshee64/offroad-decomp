/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 (*gSeqErrorCallback)(s32, s32);
extern s32 gSeqErrorCallbackArg;

#define sErrorCallback gSeqErrorCallback
#define sErrorCallbackArg gSeqErrorCallbackArg

void SeqReportError(s32 error)
{
    if (sErrorCallback != 0) {
        sErrorCallback(sErrorCallbackArg, error);
    }
}
