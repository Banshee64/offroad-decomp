#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_libaudio.h"

Acmd *_decodeChunk(
    Acmd *ptr, ALLoadFilter *decoder,
    int samples, int byte_count, short output, short input,
    unsigned int flags
) {
    int dram_alignment;
    int dram_location;
    if (byte_count > 0) {
        dram_location = decoder->dma(decoder->memin, byte_count,
            decoder->dmaState);
        dram_alignment = dram_location & 7;
        byte_count += dram_alignment;
        aSetBuffer(ptr++, 0, input, 0,
            byte_count + 8 - (byte_count & 7));
        aLoadBuffer(ptr++, dram_location - dram_alignment);
    } else {
        dram_alignment = 0;
    }
    if (flags & 2) {
        aSetLoop(ptr++,
            ((unsigned int)decoder->lstate) & 0x1FFFFFFF);
    }
    aSetBuffer(ptr++, 0, input + dram_alignment, output,
        samples << 1);
    aADPCMdec(ptr++, flags,
        ((unsigned int)decoder->state) & 0x1FFFFFFF);
    decoder->first = 0;
    return ptr;
}
