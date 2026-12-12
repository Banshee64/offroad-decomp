/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 gSeqMemory;

/* Memory passed to or allocated by SeqOpen. */
s32 SeqGetMemory(void)
{
    return gSeqMemory;
}
