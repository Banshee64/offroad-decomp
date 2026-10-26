/* kmc-flags: -g */
/* Run the alternate update followed by its continuation. */
#include "offroad_dma_matching.h"
extern void func_80047104(void),func_80047238(void);
void func_80047210(void)
{
    func_80047104();func_80047238();
}
