#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    unsigned int w0;
    unsigned int w1;
} SemanticDecodeCommand;
typedef int (*SemanticDecodeDma)(int, int, void *);
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short input;
    short output;
    int type;
    void *state;
    void *loop_state;
    int loop[3];
    void *table;
    int book_size;
    SemanticDecodeDma dma;
    void *dma_state;
    int sample;
    int last_sample;
    int first;
    int memory_input;
} SemanticDecodeFilter;
#define SEMANTIC_DECODE_SET_BUFFER(packet, input, output, count) {     SemanticDecodeCommand *_a = (SemanticDecodeCommand *)(packet);     _a->w0 = 0x08000000 | ((input) & 0xFFFF);     _a->w1 = ((output) << 16) | ((count) & 0xFFFF); }
#define SEMANTIC_DECODE_LOAD_BUFFER(packet, source) {     SemanticDecodeCommand *_a = (SemanticDecodeCommand *)(packet);     _a->w0 = 0x04000000;     _a->w1 = (unsigned int)(source); }
#define SEMANTIC_DECODE_SET_LOOP(packet, address) {     SemanticDecodeCommand *_a = (SemanticDecodeCommand *)(packet);     _a->w0 = 0x0F000000;     _a->w1 = (unsigned int)(address); }
#define SEMANTIC_DECODE_ADPCM(packet, flags, address) {     SemanticDecodeCommand *_a = (SemanticDecodeCommand *)(packet);     _a->w0 = 0x01000000 | (((flags) & 0xFF) << 16);     _a->w1 = (unsigned int)(address); }
SemanticDecodeCommand *_decodeChunk(
    SemanticDecodeCommand *ptr, SemanticDecodeFilter *decoder,
    int samples, int byte_count, short output, short input,
    unsigned int flags
) {
    int dram_alignment;
    int dram_location;
    if (byte_count > 0) {
        dram_location = decoder->dma(decoder->memory_input, byte_count,
            decoder->dma_state);
        dram_alignment = dram_location & 7;
        byte_count += dram_alignment;
        SEMANTIC_DECODE_SET_BUFFER(ptr++, input, 0,
            byte_count + 8 - (byte_count & 7));
        SEMANTIC_DECODE_LOAD_BUFFER(ptr++, dram_location - dram_alignment);
    } else {
        dram_alignment = 0;
    }
    if (flags & 2) {
        SEMANTIC_DECODE_SET_LOOP(ptr++,
            ((unsigned int)decoder->loop_state) & 0x1FFFFFFF);
    }
    SEMANTIC_DECODE_SET_BUFFER(ptr++, input + dram_alignment, output,
        samples << 1);
    SEMANTIC_DECODE_ADPCM(ptr++, flags,
        ((unsigned int)decoder->state) & 0x1FFFFFFF);
    decoder->first = 0;
    return ptr;
}
