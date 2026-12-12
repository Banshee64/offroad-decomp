/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 (*gSeqLoadErrorCallback)(s32, s32);
extern s32 gSeqLoadErrorCallbackArg;

#define sErrorCallback gSeqLoadErrorCallback
#define sErrorCallbackArg gSeqLoadErrorCallbackArg

void SeqLoadSetErrorCallback(s32 (*callback)(s32, s32), s32 arg)
{
    sErrorCallback = callback;
    sErrorCallbackArg = arg;
}
