/* Run the update followed by its continuation. */
#include "offroad_dma_matching.h"
extern void func_8004714C(void),func_80047238(void);
void func_800471E8(void)
{
    func_8004714C();func_80047238();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
