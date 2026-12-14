#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_libaudio.h"

/*
 * _decodeChunk: DMAs byteCount bytes of ADPCM frames to DMEM `input` and emits the
 * decode of `samples` samples to `output` (with the loop state when flags & 2).
 */
Acmd *_decodeChunk(
    Acmd *ptr, ALLoadFilter *decoder,
    int samples, int byteCount, short output, short input,
    unsigned int flags
) {
    int dramAlignment;
    int dramLocation;
    if (byteCount > 0) {
        dramLocation = decoder->dma(decoder->memin, byteCount,
            decoder->dmaState);
        dramAlignment = dramLocation & 7;
        byteCount += dramAlignment;
        aSetBuffer(ptr++, 0, input, 0,
            byteCount + 8 - (byteCount & 7));
        aLoadBuffer(ptr++, dramLocation - dramAlignment);
    } else {
        dramAlignment = 0;
    }
    if (flags & 2) {
        aSetLoop(ptr++,
            ((unsigned int)decoder->lstate) & 0x1FFFFFFF);
    }
    aSetBuffer(ptr++, 0, input + dramAlignment, output,
        samples << 1);
    aADPCMdec(ptr++, flags,
        ((unsigned int)decoder->state) & 0x1FFFFFFF);
    decoder->first = 0;
    return ptr;
}
