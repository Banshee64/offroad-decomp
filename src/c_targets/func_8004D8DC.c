/* kmc-flags: -g */
#include "offroad_types.h"
extern int osPfsReadWriteFile(void *, u32, int, int, int, void *);
int PakReadNote(void *a, u32 *b, void *c) {
    int result = osPfsReadWriteFile(a, *b, 0, 0, 0x800, c);
    return result;
}
