#include "offroad_types.h"

#ifdef OFFROAD_HOST_TEST
extern volatile u32 test_sp_status, test_sp_pc;
#define SP_STATUS test_sp_status
#define SP_PC test_sp_pc
#else
#define SP_STATUS (*(volatile u32 *)0xA4040010)
#define SP_PC (*(volatile u32 *)0xA4080000)
#endif

/* __osSpSetPc: only change the RSP program counter when halted. */
s32 func_80066140(u32 pc)
{
    s32 result;
    if (SP_STATUS & 1) {
        SP_PC = pc;
        result = 0;
    } else {
        result = -1;
    }
    return result;
}
