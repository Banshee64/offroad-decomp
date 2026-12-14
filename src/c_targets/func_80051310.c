/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 (*gSeqErrorCallback)(s32, s32);
extern s32 gSeqErrorCallbackArg;

#define sErrorCallback gSeqErrorCallback
#define sErrorCallbackArg gSeqErrorCallbackArg

/* Set the error callback and the first argument SeqReportError passes to it. */
void SeqSetErrorCallback(s32 (*callback)(s32, s32), s32 arg)
{
    sErrorCallback = callback;
    sErrorCallbackArg = arg;
}
