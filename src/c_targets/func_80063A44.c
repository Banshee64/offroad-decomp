#include "offroad_names.h"
typedef struct {
    unsigned int w0;
    unsigned int w1;
} SemanticRawCommand;
typedef struct {
    unsigned char *base;
    int length;
    unsigned char type;
    unsigned char flags;
    short padding;
    void *loop;
} SemanticRawWaveTable;
typedef int (*SemanticRawDma)(int, int, void *);
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short input;
    short output;
    int type;
    void *state;
    void *loop_state;
    struct {
        unsigned int start;
        unsigned int end;
        unsigned int count;
    } loop;
    SemanticRawWaveTable *table;
    int book_size;
    SemanticRawDma dma;
    void *dma_state;
    int sample;
    int last_sample;
    int first;
    int memory_input;
} SemanticRawFilter;
#define SEMANTIC_RAW_SET_BUFFER(packet, input, output, count) {     SemanticRawCommand *_a = (SemanticRawCommand *)(packet);     _a->w0 = 0x08000000 | ((input) & 0xFFFF);     _a->w1 = ((output) << 16) | ((count) & 0xFFFF); }
#define SEMANTIC_RAW_LOAD_BUFFER(packet, source) {     SemanticRawCommand *_a = (SemanticRawCommand *)(packet);     _a->w0 = 0x04000000;     _a->w1 = (unsigned int)(source); }
#define SEMANTIC_RAW_DMEM_MOVE(packet, input, output, count) {     SemanticRawCommand *_a = (SemanticRawCommand *)(packet);     _a->w0 = 0x0A000000 | ((input) & 0x00FFFFFF);     _a->w1 = ((output) << 16) | ((count) & 0xFFFF); }
#define SEMANTIC_RAW_CLEAR_BUFFER(packet, destination, count) {     SemanticRawCommand *_a = (SemanticRawCommand *)(packet);     _a->w0 = 0x02000000 | ((destination) & 0x00FFFFFF);     _a->w1 = (unsigned int)(count); }
SemanticRawCommand *alRaw16Pull(
    void *filter, short *output, int output_count, int sample_offset,
    SemanticRawCommand *commands
) {
    SemanticRawCommand *ptr = commands;
    int byte_count;
    int dram_location;
    int dram_alignment;
    int dmem_alignment;
    int overflow;
    int zero_start;
    int sample_count;
    int operation;
    SemanticRawFilter *decoder = (SemanticRawFilter *)filter;

    if (output_count == 0) return ptr;
    if (output_count + decoder->sample > decoder->loop.end &&
        decoder->loop.count != 0) {
        sample_count = decoder->loop.end - decoder->sample;
        byte_count = sample_count << 1;
        if (sample_count > 0) {
            dram_location = decoder->dma(decoder->memory_input, byte_count,
                decoder->dma_state);
            dram_alignment = dram_location & 7;
            byte_count += dram_alignment;
            SEMANTIC_RAW_SET_BUFFER(ptr++, *output, 0,
                byte_count + 8 - (byte_count & 7));
            SEMANTIC_RAW_LOAD_BUFFER(ptr++, dram_location - dram_alignment);
        } else {
            dram_alignment = 0;
        }
        *output += dram_alignment;
        decoder->memory_input = (int)decoder->table->base +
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
            dram_location = decoder->dma(decoder->memory_input, byte_count,
                decoder->dma_state);
            dram_alignment = dram_location & 7;
            byte_count += dram_alignment;
            if (operation & 7) dmem_alignment = 8 - (operation & 7);
            else dmem_alignment = 0;
            SEMANTIC_RAW_SET_BUFFER(ptr++, operation + dmem_alignment, 0,
                byte_count + 8 - (byte_count & 7));
            SEMANTIC_RAW_LOAD_BUFFER(ptr++, dram_location - dram_alignment);
            if (dram_alignment || dmem_alignment) {
                SEMANTIC_RAW_DMEM_MOVE(ptr++,
                    operation + dram_alignment + dmem_alignment,
                    operation, sample_count << 1);
            }
        }
        decoder->sample += output_count;
        decoder->memory_input += output_count << 1;
        return ptr;
    }

    byte_count = output_count << 1;
    overflow = decoder->memory_input + byte_count -
        ((int)decoder->table->base + decoder->table->length);
    if (overflow < 0) overflow = 0;
    if (overflow > byte_count) overflow = byte_count;
    if (overflow < byte_count) {
        if (output_count > 0) {
            byte_count -= overflow;
            dram_location = decoder->dma(decoder->memory_input, byte_count,
                decoder->dma_state);
            dram_alignment = dram_location & 7;
            byte_count += dram_alignment;
            SEMANTIC_RAW_SET_BUFFER(ptr++, *output, 0,
                byte_count + 8 - (byte_count & 7));
            SEMANTIC_RAW_LOAD_BUFFER(ptr++, dram_location - dram_alignment);
        } else {
            dram_alignment = 0;
        }
        *output += dram_alignment;
        decoder->sample += output_count;
        decoder->memory_input += output_count << 1;
    } else {
        decoder->memory_input += output_count << 1;
    }
    if (overflow) {
        zero_start = (output_count << 1) - overflow;
        if (zero_start < 0) zero_start = 0;
        SEMANTIC_RAW_CLEAR_BUFFER(ptr++, zero_start + *output, overflow);
    }
    return ptr;
}
