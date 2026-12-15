/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

/* Read from ROM and wait for the DMA to finish. */
s32 AudioReadRom(u32 romAddr, void *dst, s32 size)
{
    OSIoMesg io;
    OSMesg msg;

    if (gAudioReady == 0) {
        return 0;
    }
    if (size == 0) {
        return 0;
    }
    osInvalDCache(dst, size);
    osPiStartDma(&io, 1, 0, romAddr, dst, size, &gAudioReadQueue);
    osRecvMesg(&gAudioReadQueue, &msg, 1);
    return size;
}
