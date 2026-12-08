/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 D_8008DF38;

#define sNumSequences D_8008DF38

s32 SeqGetNumSequences(void)
{
    return sNumSequences;
}
