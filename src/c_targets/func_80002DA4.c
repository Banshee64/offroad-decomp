/* kmc-flags: -g */
#include "offroad_types.h"
extern void func_80001CB0(u8 *, u8 *);
extern void func_80001DCC(u8 *);
extern void func_800021D4(u8 *);
extern void func_800024FC(u8 *);
extern void func_800028EC(u8 *);

void func_80002DA4(u8 *arg0)
{
    func_80001CB0(arg0, arg0 + 0x20);
    func_80001DCC(arg0);
    func_800021D4(arg0);
    func_800024FC(arg0);
    func_800028EC(arg0);
}
