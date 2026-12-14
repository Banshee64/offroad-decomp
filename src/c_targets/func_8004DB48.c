/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern int osPfsReadWriteFile(void *, u32, int, int, int, void *);
/* Write 0x800 bytes from buffer to the start of note *fileNoPtr. */
int PakWriteNote(void *pfs, u32 *fileNoPtr, void *buffer) {
    int result = osPfsReadWriteFile(pfs, *fileNoPtr, 1, 0, 0x800, buffer);
    return result;
}
