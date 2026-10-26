/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_8006DA10;
extern u32 D_80102058, D_801001BC[], D_801001AC[], D_8010389C[];
extern u32 *D_8012C270;

/* Finds the first player whose timer window has not closed and returns the live
   object tagged with id, or id itself when there is none. */
u32 func_8003E2C8(u32 id, u32 now)
{
    s32 i;
    s32 elapsed;
    u32 *object;
    u32 key;

    for (i = 0; i < D_8006DA10; i++) {
        elapsed = now - D_8010389C[i];
        if (elapsed < 0) elapsed += D_80102058;
        elapsed -= D_801001AC[i];
        if ((s32)D_801001BC[i] >= elapsed) break;
    }
    if (i < D_8006DA10) {
        key = (id << 16) | 0x8000;
        for (object = D_8012C270; object; object = (u32 *)object[0]) {
            if (key == object[6]) return (u32)object;
        }
    }
    return id;
}
