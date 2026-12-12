/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern int osPfsReadWriteFile(void *, u32, int, int, int, void *);
int PakWriteNote(void *a, u32 *b, void *c) {
    int result = osPfsReadWriteFile(a, *b, 1, 0, 0x800, c);
    return result;
}
