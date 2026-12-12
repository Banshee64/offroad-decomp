/* kmc-flags: -g */
#include "offroad_types.h"
extern int osPfsFindFile(void *, u16, u32, u8 *, u8 *, int *);
int PakFindFile(void *a, u32 b, u32 c, u8 *d, u8 *e, int *f) {
    int result = osPfsFindFile(a, (u16)b, c, d, e, f);
    return result;
}
