/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 (*gSeqLoadErrorCallback)(s32, s32);
extern s32 gSeqLoadErrorCallbackArg;

#define sErrorCallback gSeqLoadErrorCallback
#define sErrorCallbackArg gSeqLoadErrorCallbackArg

/* Pass an error code to the callback set by SeqLoadSetErrorCallback, if there
 * is one. */
void SeqLoadReportError(s32 error)
{
    if (sErrorCallback != 0) {
        sErrorCallback(sErrorCallbackArg, error);
    }
}
