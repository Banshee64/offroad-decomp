#include "offroad_scheduler_matching.h"
extern void func_8004CB28(u32, u32), func_8004CAC8(u32, u32);
extern void func_8004CB80(u32, u32), func_8004C83C(u32, u32);

void func_8004C7E4(u32 id, u32 mask)
{
    func_8004CB28(id, mask);
    func_8004CAC8(id, mask);
    func_8004CB80(id, mask);
    func_8004C83C(id, mask);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
