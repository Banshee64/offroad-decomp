#include "offroad_names.h"
#include "offroad_libaudio.h"

extern Acmd *_decodeChunk(
    Acmd *, ALLoadFilter *, int, int,
    short, short, unsigned int
);
Acmd *alAdpcmPull(
    void *filter, short *output, int output_count, int sample_offset,
    Acmd *commands
) {
    Acmd *ptr = commands;
    short input;
    int samples;
    int frame_count;
    int byte_count;
    int overflow;
    int zero_start;
    int overflow_samples;
    int sample_count;
    int operation;
    int left;
    int buffer_end;
    int decoded = 0;
    int looped = 0;
    ALLoadFilter *decoder = (ALLoadFilter *)filter;

    if (output_count == 0) return ptr;
    input = 0;
    aLoadADPCM(ptr++, decoder->bookSize,
        ((unsigned int)decoder->table->waveInfo.adpcmWave.book->book) & 0x1FFFFFFF);
    looped = output_count + decoder->sample > decoder->loop.end &&
        decoder->loop.count != 0;
    if (looped) sample_count = decoder->loop.end - decoder->sample;
    else sample_count = output_count;
    if (decoder->lastsam) left = 16 - decoder->lastsam;
    else left = 0;
    samples = sample_count - left;
    if (samples < 0) samples = 0;
    frame_count = (samples + 15) >> 4;
    byte_count = frame_count * 9;

    if (looped) {
        ptr = _decodeChunk(ptr, decoder, samples, byte_count,
            *output, input, decoder->first);
        if (decoder->lastsam) *output += decoder->lastsam << 1;
        else *output += 32;
        decoder->lastsam = decoder->loop.start & 0xF;
        decoder->memin = (int)decoder->table->base +
            9 * ((int)(decoder->loop.start >> 4) + 1);
        decoder->sample = decoder->loop.start;
        buffer_end = *output;
        while (output_count > sample_count) {
            output_count -= sample_count;
            operation = (buffer_end + ((frame_count + 1) << 5)) & ~0x1F;
            buffer_end += sample_count << 1;
            if (decoder->loop.count != -1 && decoder->loop.count != 0)
                decoder->loop.count--;
            sample_count = output_count <
                decoder->loop.end - decoder->loop.start
                ? output_count : decoder->loop.end - decoder->loop.start;
            samples = sample_count - 16 + decoder->lastsam;
            if (samples < 0) samples = 0;
            frame_count = (samples + 15) >> 4;
            byte_count = frame_count * 9;
            ptr = _decodeChunk(ptr, decoder, samples, byte_count,
                operation, input, decoder->first | 2);
            aDMEMMove(ptr++,
                operation + (decoder->lastsam << 1), buffer_end,
                sample_count << 1);
        }
        decoder->lastsam = (output_count + decoder->lastsam) & 0xF;
        decoder->sample += output_count;
        decoder->memin += 9 * frame_count;
        return ptr;
    }

    sample_count = frame_count << 4;
    overflow = decoder->memin + byte_count -
        ((int)decoder->table->base + decoder->table->len);
    if (overflow < 0) overflow = 0;
    overflow_samples = (overflow / 9) << 4;
    if (overflow_samples > sample_count + left)
        overflow_samples = sample_count + left;
    byte_count -= overflow;
    if (overflow_samples - (overflow_samples & 0xF) < output_count) {
        decoded = 1;
        ptr = _decodeChunk(ptr, decoder, sample_count - overflow_samples,
            byte_count, *output, input, decoder->first);
        if (decoder->lastsam) *output += decoder->lastsam << 1;
        else *output += 32;
        decoder->lastsam = (output_count + decoder->lastsam) & 0xF;
        decoder->sample += output_count;
        decoder->memin += 9 * frame_count;
    } else {
        decoder->lastsam = 0;
        decoder->memin += 9 * frame_count;
    }
    if (overflow_samples) {
        decoder->lastsam = 0;
        if (decoded) zero_start = (left + sample_count - overflow_samples) << 1;
        else zero_start = 0;
        aClearBuffer(ptr++, zero_start + *output,
            overflow_samples << 1);
    }
    return ptr;
}
