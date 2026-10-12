/* kmc-flags: -g */
#include "offroad_types.h"
extern void func_80043FF0(void);

/* Callback that only calls func_80043FF0 (cf. func_8004C098..func_8004C0D8). */
void func_8004C0F8(void)
{
    func_80043FF0();
}
