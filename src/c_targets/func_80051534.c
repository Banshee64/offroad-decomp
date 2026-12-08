/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 D_80084A84;

/* Memory passed to or allocated by SeqOpen. */
s32 SeqGetMemory(void)
{
    return D_80084A84;
}
