/* kmc-flags: -g */
/* kmc-rodata: 0x80087AF8 44 */
#include "offroad_types.h"

extern s32 D_800839C4[];
extern s32 D_800839CC[];
extern u8 D_800D5328[][104];
extern u8 D_801037C0[][104];
extern u8 D_80094960[];
extern s32 func_8004D85C(void *, s32);
extern s32 func_8004D88C(void *, s32);

/* Run the pak routine on the separate pak stack that grows down from
   D_80094960; retail keeps the stack top in a frame slot and switches
   through $8 around each call. */
#define PAK_STACK_ENTER(top) \
    __asm__ volatile("lw $8, %0\n\tsw $29, 0($8)\n\taddiu $8, $8, -8\n\taddu $29, $8, $0" : : "m"(top) : "$8", "memory")
#define PAK_STACK_LEAVE() __asm__ volatile("addiu $29, $29, 8\n\tlw $29, 0($29)" : : : "memory")

/* Initialise the Controller Pak on `port`. Status 10 (damaged file system)
   is repaired once; status 2 retries. Returns 0 when the pak is ready, 1
   after a repair or on other errors, 2 when the repair failed and 6 for
   statuses 3/4. */
s32 func_8004E680(s32 port)
{
    u8 *top;
    s32 result;

    top = D_80094960;
    PAK_STACK_ENTER(top);
    D_800839CC[port] = 0;
    D_800839C4[port] = 0;
    result = func_8004D85C(D_800D5328[port], port);
    PAK_STACK_LEAVE();
    if (result == 10) {
        s32 repaired;

        PAK_STACK_ENTER(top);
        repaired = func_8004D88C(D_801037C0[port], port);
        PAK_STACK_LEAVE();
        if (repaired == 0) {
            D_800839CC[port] = 1;
            return 1;
        }
    }
    switch (result) {
    case 0:
        D_800839C4[port] = 1;
        return 0;
    case 2:
        return func_8004E680(port);
    case 3:
    case 4:
        return 6;
    case 10:
        return 2;
    default:
        return 1;
    }
}
