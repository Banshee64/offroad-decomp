#include "offroad_names.h"
#include "offroad_libaudio.h"

/*
 * alRaw16Pull: emits the commands that load outputCount raw 16-bit samples into DMEM
 * at *output, wrapping around the sample loop and zero-filling past the end of
 * the wave.
 */
Acmd *alRaw16Pull(
    void *filter, short *output, int outputCount, int sampleOffset,
    Acmd *commands
) {
    Acmd *ptr = commands;
    int byteCount;
    int dramLocation;
    int dramAlignment;
    int dmemAlignment;
    int overflow;
    int zeroStart;
    int sampleCount;
    int outPos;
    ALLoadFilter *decoder = (ALLoadFilter *)filter;

    if (outputCount == 0) return ptr;
    if (outputCount + decoder->sample > decoder->loop.end &&
        decoder->loop.count != 0) {
        sampleCount = decoder->loop.end - decoder->sample;
        byteCount = sampleCount << 1;
        if (sampleCount > 0) {
            dramLocation = decoder->dma(decoder->memin, byteCount,
                decoder->dmaState);
            dramAlignment = dramLocation & 7;
            byteCount += dramAlignment;
            aSetBuffer(ptr++, 0, *output, 0,
                byteCount + 8 - (byteCount & 7));
            aLoadBuffer(ptr++, dramLocation - dramAlignment);
        } else {
            dramAlignment = 0;
        }
        *output += dramAlignment;
        decoder->memin = (int)decoder->table->base +
            (decoder->loop.start << 1);
        decoder->sample = decoder->loop.start;
        outPos = *output;
        while (outputCount > sampleCount) {
            outPos += sampleCount << 1;
            outputCount -= sampleCount;
            if (decoder->loop.count != -1 && decoder->loop.count != 0)
                decoder->loop.count--;
            sampleCount = outputCount <
                decoder->loop.end - decoder->loop.start
                ? outputCount : decoder->loop.end - decoder->loop.start;
            byteCount = sampleCount << 1;
            dramLocation = decoder->dma(decoder->memin, byteCount,
                decoder->dmaState);
            dramAlignment = dramLocation & 7;
            byteCount += dramAlignment;
            if (outPos & 7) dmemAlignment = 8 - (outPos & 7);
            else dmemAlignment = 0;
            aSetBuffer(ptr++, 0, outPos + dmemAlignment, 0,
                byteCount + 8 - (byteCount & 7));
            aLoadBuffer(ptr++, dramLocation - dramAlignment);
            if (dramAlignment || dmemAlignment) {
                aDMEMMove(ptr++,
                    outPos + dramAlignment + dmemAlignment,
                    outPos, sampleCount << 1);
            }
        }
        decoder->sample += outputCount;
        decoder->memin += outputCount << 1;
        return ptr;
    }

    byteCount = outputCount << 1;
    overflow = decoder->memin + byteCount -
        ((int)decoder->table->base + decoder->table->len);
    if (overflow < 0) overflow = 0;
    if (overflow > byteCount) overflow = byteCount;
    if (overflow < byteCount) {
        if (outputCount > 0) {
            byteCount -= overflow;
            dramLocation = decoder->dma(decoder->memin, byteCount,
                decoder->dmaState);
            dramAlignment = dramLocation & 7;
            byteCount += dramAlignment;
            aSetBuffer(ptr++, 0, *output, 0,
                byteCount + 8 - (byteCount & 7));
            aLoadBuffer(ptr++, dramLocation - dramAlignment);
        } else {
            dramAlignment = 0;
        }
        *output += dramAlignment;
        decoder->sample += outputCount;
        decoder->memin += outputCount << 1;
    } else {
        decoder->memin += outputCount << 1;
    }
    if (overflow) {
        zeroStart = (outputCount << 1) - overflow;
        if (zeroStart < 0) zeroStart = 0;
        aClearBuffer(ptr++, zeroStart + *output, overflow);
    }
    return ptr;
}
