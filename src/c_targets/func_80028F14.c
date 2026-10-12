/* kmc-flags: -g */
#include "offroad_types.h"
extern void func_80043FF0(void);

/* Callback wrapper (address stored as data) around func_80043FF0. */
void func_80028F14(void)
{
    func_80043FF0();
}
