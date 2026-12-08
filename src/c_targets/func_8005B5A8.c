/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 (*D_8008DF40)(s32, s32);
extern s32 D_8008DF44;

#define sErrorCallback D_8008DF40
#define sErrorCallbackArg D_8008DF44

void SeqLoadSetErrorCallback(s32 (*callback)(s32, s32), s32 arg)
{
    sErrorCallback = callback;
    sErrorCallbackArg = arg;
}
