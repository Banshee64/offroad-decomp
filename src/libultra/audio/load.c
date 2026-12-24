/* libaudio: alAdpcmPull, alRaw16Pull, alLoadParam, _decodeChunk. One retail object (load.o in the SDK archive). */
/* module: 0x80063600 0x80064110 */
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

extern Acmd *alRaw16Pull(void *, s16 *, s32, s32, Acmd *);
extern void alCopy(void *, void *, int);
/*
 * alLoadParam: load filter parameters: SET_WAVETABLE picks the ADPCM or raw16 pull
 * handler and copies the wave loop; RESET rewinds to the start of the wave.
 */
void alLoadParam(void *filter, s32 paramID, void *param) {
    ALLoadFilter *decoder = (ALLoadFilter *)filter;
    switch (paramID) {
    case AL_FILTER_SET_WAVETABLE:
        decoder->table = (ALWaveTable *)param;
        decoder->memin = (int)decoder->table->base;
        decoder->sample = 0;
        switch (decoder->table->type) {
        case AL_ADPCM_WAVE:
            decoder->filter.handler = alAdpcmPull;
            decoder->table->len = 9 * (decoder->table->len / 9);
            decoder->bookSize = 2 * decoder->table->waveInfo.adpcmWave.book->order *
                decoder->table->waveInfo.adpcmWave.book->npredictors * 8;
            if (decoder->table->waveInfo.adpcmWave.loop != 0) {
                decoder->loop.start = decoder->table->waveInfo.adpcmWave.loop->start;
                decoder->loop.end = decoder->table->waveInfo.adpcmWave.loop->end;
                decoder->loop.count = decoder->table->waveInfo.adpcmWave.loop->count;
                alCopy(decoder->table->waveInfo.adpcmWave.loop->state,
                    decoder->lstate, 32);
            } else {
                decoder->loop.start = decoder->loop.end =
                    decoder->loop.count = 0;
            }
            break;
        case AL_RAW16_WAVE:
            decoder->filter.handler = alRaw16Pull;
            if (decoder->table->waveInfo.rawWave.loop != 0) {
                decoder->loop.start = decoder->table->waveInfo.rawWave.loop->start;
                decoder->loop.end = decoder->table->waveInfo.rawWave.loop->end;
                decoder->loop.count = decoder->table->waveInfo.rawWave.loop->count;
            } else {
                decoder->loop.start = decoder->loop.end =
                    decoder->loop.count = 0;
            }
            break;
        }
        break;
    case AL_FILTER_RESET:
        decoder->lastsam = 0;
        decoder->first = 1;
        decoder->sample = 0;
        if (decoder->table != 0) {
            decoder->memin = (int)decoder->table->base;
            if (decoder->table->type == AL_ADPCM_WAVE) {
                if (decoder->table->waveInfo.adpcmWave.loop != 0)
                    decoder->loop.count =
                        decoder->table->waveInfo.adpcmWave.loop->count;
            } else if (decoder->table->type == AL_RAW16_WAVE) {
                if (decoder->table->waveInfo.rawWave.loop != 0)
                    decoder->loop.count = decoder->table->waveInfo.rawWave.loop->count;
            }
        }
        break;
    default:
        break;
    }
}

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
