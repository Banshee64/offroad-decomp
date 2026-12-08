/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

typedef struct {
    s32 hdr[2];
    s32 dramAddr;
    s32 devAddr;
    s32 size;
    s32 piHandle;
} IoMesg;

extern void osInvalDCache(s32, s32);
extern s32 osPiStartDma(IoMesg *, s32, s32, s32, s32, s32, s32 *);
extern s32 osRecvMesg(s32 *, s32 *, s32);

/* Read from ROM and wait for the DMA to finish. */
s32 AudioReadRom(s32 romAddr, s32 dst, s32 size)
{
    IoMesg io;
    s32 msg;

    if (gAudioReady == 0) {
        return 0;
    }
    if (size == 0) {
        return 0;
    }
    osInvalDCache(dst, size);
    osPiStartDma(&io, 1, 0, romAddr, dst, size, gAudioReadQueue);
    osRecvMesg(gAudioReadQueue, &msg, 1);
    return size;
}
