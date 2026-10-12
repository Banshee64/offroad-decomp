#include "offroad_scheduler_matching.h"
/* Not a generic success flag: low space or sixteen successful file-state queries returns one. */
extern u32 D_80000300, D_800839C4[];
extern u8 D_800D5328[][104], D_800839C0[], D_800839B0[];
extern s32 func_8004D5C0(void *, u32, u32, void *, void *, s32 *);
extern s32 func_8005FD30(void *, u32 *), func_8005F960(void *, s32, void *);
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#define KEEP(value) ((void)0)
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#define KEEP(value) __asm__ volatile("" : "=r"(value) : "0"(value))
#endif
s32 func_8004E0F0(u32 port)
{
    u8 state[32];
    s32 file;
    u32 free_bytes;
    LOCAL(u8 *, device, "$16");
    LOCAL(u32, offset, "$17");
    LOCAL(u8 *, base, "$18");
    LOCAL(u32, loop_offset, "$16");
    LOCAL(u8 *, loop_base, "$17");
    u32 game = 0x4e4f4645U;
    SCHEDULER_RESULT(s32, result);
    if (!D_80000300) game = 0x4e4f4650U;
    if (!D_800839C4[port]) { result = 0; goto done; }
    result = port * 13;
    KEEP(result);
    offset = (u32)result << 3;
    base = (u8 *)D_800D5328;
    device = (u8 *)(offset + (unsigned long)base);
    if (!func_8004D5C0(device, 0x3544, game, D_800839B0, D_800839C0, &file)) {
        result = 0; goto done;
    }
    if (func_8005FD30(device, &free_bytes)) { result = 0; goto done; }
    if (free_bytes < 0x800) { result = 1; goto done; }
    file = 0;
    loop_offset = offset;
    loop_base = base;
    KEEP(loop_offset);
    KEEP(loop_base);
    do {
        if (func_8005F960((u8 *)(loop_offset + (unsigned long)loop_base), file, state)) { result = 0; goto done; }
        file++;
    } while (file < 16);
    result = 1;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
