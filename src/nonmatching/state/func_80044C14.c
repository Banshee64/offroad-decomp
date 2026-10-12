#include "offroad_scheduler_matching.h"
extern u32 *D_8012C270;
extern s32 D_8012C368[], D_8010389C[], D_80102058;
extern u32 D_8015E688, D_8010223C, D_800970B0, D_801067B8;
extern void func_80044CE0(void *, s32, s32, s32);
extern void func_80044DE0(void *, void *, s32, s32);

void func_80044C14(s32 searchCount, s32 index)
{
    /* These globals contain spatial-window endpoint IDs, not timestamps. */
    s32 window_span;
    if (searchCount != 0 && D_8012C270[0] != 0) {
        window_span = (s32)((u32)D_8012C368[index] - (u32)D_8010389C[index]);
        if (window_span < 0) window_span = (s32)((u32)window_span + (u32)D_80102058);
        func_80044CE0(&D_8015E688, searchCount, window_span, index);
        func_80044DE0(&D_8010223C, &D_800970B0, searchCount, window_span);
        func_80044CE0(&D_801067B8, searchCount, window_span, index);
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
