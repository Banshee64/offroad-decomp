/* kmc-flags: -g */
/* Try cached offsets first, then the inclusive range from the captured base.
   `words` is retail's second copy of the object pointer (move s6,s3 at
   entry, lw 40(s6) after the cache loop). */
#include "offroad_types.h"
extern u32 *D_800963BC;
extern u32 D_8009714C, D_8012C4FC;
extern s32 func_80040648(u32, u32, float);

s32 func_80040554(u32 *object, s32 count)
{
    u32 *words;
    u32 offset, i, remaining, base;

    words = object;
    base = object[11];
    if (count > 0) {
        remaining = count - 1;
        i = 0;
        do {
            offset = D_800963BC[i];
            if ((s32)offset >= 0 && func_80040648(object[11] + offset, object[8], 0.0f) == 1) goto found;
            remaining--;
            i++;
        } while ((s32)remaining >= 0);
    }
    remaining = words[10];
    offset = 0;
    do {
        if (func_80040648(base + offset, object[8], 1.0f) == 1) goto found;
        offset += D_8009714C;
    } while ((s32)--remaining >= 0);
    return 0;
found:
    D_8012C4FC = offset;
    return 1;
}
