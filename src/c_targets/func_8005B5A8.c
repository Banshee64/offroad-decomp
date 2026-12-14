/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 (*gSeqLoadErrorCallback)(s32, s32);
extern s32 gSeqLoadErrorCallbackArg;

#define sErrorCallback gSeqLoadErrorCallback
#define sErrorCallbackArg gSeqLoadErrorCallbackArg

/* Set the sequence loader error callback and the first argument
 * SeqLoadReportError passes to it. */
void SeqLoadSetErrorCallback(s32 (*callback)(s32, s32), s32 arg)
{
    sErrorCallback = callback;
    sErrorCallbackArg = arg;
}
