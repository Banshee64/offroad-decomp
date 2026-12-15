/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"
/* Write 0x800 bytes from buffer to the start of note *fileNoPtr. */
s32 PakWriteNote(OSPfs *pfs, s32 *fileNoPtr, void *buffer) {
    int result = osPfsReadWriteFile(pfs, *fileNoPtr, 1, 0, 0x800, buffer);
    return result;
}
