#include "offroad_names.h"
#include "offroad_libaudio.h"

extern Acmd *_decodeChunk(
    Acmd *, ALLoadFilter *, int, int,
    short, short, unsigned int
);
/*
 * alAdpcmPull: emits the commands that decode outputCount ADPCM samples into DMEM at
 * *output, wrapping around the sample loop (decoding each pass to decodeOut and
 * moving it to bufferEnd) and zero-filling past the end of the wave.
 */
Acmd *alAdpcmPull(
    void *filter, short *output, int outputCount, int sampleOffset,
    Acmd *commands
) {
    Acmd *ptr = commands;
    short input;
    int samples;
    int frameCount;
    int byteCount;
    int overflow;
    int zeroStart;
    int overflowSamples;
    int sampleCount;
    int decodeOut;
    int left;
    int bufferEnd;
    int decoded = 0;
    int looped = 0;
    ALLoadFilter *decoder = (ALLoadFilter *)filter;

    if (outputCount == 0) return ptr;
    input = 0;
    aLoadADPCM(ptr++, decoder->bookSize,
        ((unsigned int)decoder->table->waveInfo.adpcmWave.book->book) & 0x1FFFFFFF);
    looped = outputCount + decoder->sample > decoder->loop.end &&
        decoder->loop.count != 0;
    if (looped) sampleCount = decoder->loop.end - decoder->sample;
    else sampleCount = outputCount;
    if (decoder->lastsam) left = 16 - decoder->lastsam;
    else left = 0;
    samples = sampleCount - left;
    if (samples < 0) samples = 0;
    frameCount = (samples + 15) >> 4;
    byteCount = frameCount * 9;

    if (looped) {
        ptr = _decodeChunk(ptr, decoder, samples, byteCount,
            *output, input, decoder->first);
        if (decoder->lastsam) *output += decoder->lastsam << 1;
        else *output += 32;
        decoder->lastsam = decoder->loop.start & 0xF;
        decoder->memin = (int)decoder->table->base +
            9 * ((int)(decoder->loop.start >> 4) + 1);
        decoder->sample = decoder->loop.start;
        bufferEnd = *output;
        while (outputCount > sampleCount) {
            outputCount -= sampleCount;
            decodeOut = (bufferEnd + ((frameCount + 1) << 5)) & ~0x1F;
            bufferEnd += sampleCount << 1;
            if (decoder->loop.count != -1 && decoder->loop.count != 0)
                decoder->loop.count--;
            sampleCount = outputCount <
                decoder->loop.end - decoder->loop.start
                ? outputCount : decoder->loop.end - decoder->loop.start;
            samples = sampleCount - 16 + decoder->lastsam;
            if (samples < 0) samples = 0;
            frameCount = (samples + 15) >> 4;
            byteCount = frameCount * 9;
            ptr = _decodeChunk(ptr, decoder, samples, byteCount,
                decodeOut, input, decoder->first | 2);
            aDMEMMove(ptr++,
                decodeOut + (decoder->lastsam << 1), bufferEnd,
                sampleCount << 1);
        }
        decoder->lastsam = (outputCount + decoder->lastsam) & 0xF;
        decoder->sample += outputCount;
        decoder->memin += 9 * frameCount;
        return ptr;
    }

    sampleCount = frameCount << 4;
    overflow = decoder->memin + byteCount -
        ((int)decoder->table->base + decoder->table->len);
    if (overflow < 0) overflow = 0;
    overflowSamples = (overflow / 9) << 4;
    if (overflowSamples > sampleCount + left)
        overflowSamples = sampleCount + left;
    byteCount -= overflow;
    if (overflowSamples - (overflowSamples & 0xF) < outputCount) {
        decoded = 1;
        ptr = _decodeChunk(ptr, decoder, sampleCount - overflowSamples,
            byteCount, *output, input, decoder->first);
        if (decoder->lastsam) *output += decoder->lastsam << 1;
        else *output += 32;
        decoder->lastsam = (outputCount + decoder->lastsam) & 0xF;
        decoder->sample += outputCount;
        decoder->memin += 9 * frameCount;
    } else {
        decoder->lastsam = 0;
        decoder->memin += 9 * frameCount;
    }
    if (overflowSamples) {
        decoder->lastsam = 0;
        if (decoded) zeroStart = (left + sampleCount - overflowSamples) << 1;
        else zeroStart = 0;
        aClearBuffer(ptr++, zeroStart + *output,
            overflowSamples << 1);
    }
    return ptr;
}
