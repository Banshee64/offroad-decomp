#include "offroad_names.h"
#include "offroad_libaudio.h"

Acmd *alRaw16Pull(
    void *filter, short *output, int output_count, int sample_offset,
    Acmd *commands
) {
    Acmd *ptr = commands;
    int byte_count;
    int dram_location;
    int dram_alignment;
    int dmem_alignment;
    int overflow;
    int zero_start;
    int sample_count;
    int operation;
    ALLoadFilter *decoder = (ALLoadFilter *)filter;

    if (output_count == 0) return ptr;
    if (output_count + decoder->sample > decoder->loop.end &&
        decoder->loop.count != 0) {
        sample_count = decoder->loop.end - decoder->sample;
        byte_count = sample_count << 1;
        if (sample_count > 0) {
            dram_location = decoder->dma(decoder->memin, byte_count,
                decoder->dmaState);
            dram_alignment = dram_location & 7;
            byte_count += dram_alignment;
            aSetBuffer(ptr++, 0, *output, 0,
                byte_count + 8 - (byte_count & 7));
            aLoadBuffer(ptr++, dram_location - dram_alignment);
        } else {
            dram_alignment = 0;
        }
        *output += dram_alignment;
        decoder->memin = (int)decoder->table->base +
            (decoder->loop.start << 1);
        decoder->sample = decoder->loop.start;
        operation = *output;
        while (output_count > sample_count) {
            operation += sample_count << 1;
            output_count -= sample_count;
            if (decoder->loop.count != -1 && decoder->loop.count != 0)
                decoder->loop.count--;
            sample_count = output_count <
                decoder->loop.end - decoder->loop.start
                ? output_count : decoder->loop.end - decoder->loop.start;
            byte_count = sample_count << 1;
            dram_location = decoder->dma(decoder->memin, byte_count,
                decoder->dmaState);
            dram_alignment = dram_location & 7;
            byte_count += dram_alignment;
            if (operation & 7) dmem_alignment = 8 - (operation & 7);
            else dmem_alignment = 0;
            aSetBuffer(ptr++, 0, operation + dmem_alignment, 0,
                byte_count + 8 - (byte_count & 7));
            aLoadBuffer(ptr++, dram_location - dram_alignment);
            if (dram_alignment || dmem_alignment) {
                aDMEMMove(ptr++,
                    operation + dram_alignment + dmem_alignment,
                    operation, sample_count << 1);
            }
        }
        decoder->sample += output_count;
        decoder->memin += output_count << 1;
        return ptr;
    }

    byte_count = output_count << 1;
    overflow = decoder->memin + byte_count -
        ((int)decoder->table->base + decoder->table->len);
    if (overflow < 0) overflow = 0;
    if (overflow > byte_count) overflow = byte_count;
    if (overflow < byte_count) {
        if (output_count > 0) {
            byte_count -= overflow;
            dram_location = decoder->dma(decoder->memin, byte_count,
                decoder->dmaState);
            dram_alignment = dram_location & 7;
            byte_count += dram_alignment;
            aSetBuffer(ptr++, 0, *output, 0,
                byte_count + 8 - (byte_count & 7));
            aLoadBuffer(ptr++, dram_location - dram_alignment);
        } else {
            dram_alignment = 0;
        }
        *output += dram_alignment;
        decoder->sample += output_count;
        decoder->memin += output_count << 1;
    } else {
        decoder->memin += output_count << 1;
    }
    if (overflow) {
        zero_start = (output_count << 1) - overflow;
        if (zero_start < 0) zero_start = 0;
        aClearBuffer(ptr++, zero_start + *output, overflow);
    }
    return ptr;
}
