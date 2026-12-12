#include "offroad_names.h"
typedef struct {
    unsigned int w0;
    unsigned int w1;
} SemanticAdpcmCommand;
typedef struct {
    unsigned int start;
    unsigned int end;
    unsigned int count;
    short state[16];
} SemanticAdpcmLoop;
typedef struct {
    int order;
    int predictors;
    short book[1];
} SemanticAdpcmBook;
typedef struct {
    SemanticAdpcmLoop *loop;
    SemanticAdpcmBook *book;
} SemanticAdpcmInfo;
typedef struct {
    unsigned char *base;
    int length;
    unsigned char type;
    unsigned char flags;
    short padding;
    SemanticAdpcmInfo info;
} SemanticWaveTable;
typedef int (*SemanticAdpcmDma)(int, int, void *);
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
    SemanticWaveTable *table;
    int book_size;
    SemanticAdpcmDma dma;
    void *dma_state;
    int sample;
    int last_sample;
    int first;
    int memory_input;
} SemanticAdpcmFilter;
#define SEMANTIC_LOAD_ADPCM(packet, count, address) {     SemanticAdpcmCommand *_a = (SemanticAdpcmCommand *)(packet);     _a->w0 = 0x0B000000 | ((count) & 0x00FFFFFF);     _a->w1 = (unsigned int)(address); }
#define SEMANTIC_DMEM_MOVE(packet, input, output, count) {     SemanticAdpcmCommand *_a = (SemanticAdpcmCommand *)(packet);     _a->w0 = 0x0A000000 | ((input) & 0x00FFFFFF);     _a->w1 = ((output) << 16) | ((count) & 0xFFFF); }
#define SEMANTIC_CLEAR_BUFFER(packet, destination, count) {     SemanticAdpcmCommand *_a = (SemanticAdpcmCommand *)(packet);     _a->w0 = 0x02000000 | ((destination) & 0x00FFFFFF);     _a->w1 = (unsigned int)(count); }
extern SemanticAdpcmCommand *_decodeChunk(
    SemanticAdpcmCommand *, SemanticAdpcmFilter *, int, int,
    short, short, unsigned int
);
SemanticAdpcmCommand *alAdpcmPull(
    void *filter, short *output, int output_count, int sample_offset,
    SemanticAdpcmCommand *commands
) {
    SemanticAdpcmCommand *ptr = commands;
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
    SemanticAdpcmFilter *decoder = (SemanticAdpcmFilter *)filter;

    if (output_count == 0) return ptr;
    input = 0;
    SEMANTIC_LOAD_ADPCM(ptr++, decoder->book_size,
        ((unsigned int)decoder->table->info.book->book) & 0x1FFFFFFF);
    looped = output_count + decoder->sample > decoder->loop.end &&
        decoder->loop.count != 0;
    if (looped) sample_count = decoder->loop.end - decoder->sample;
    else sample_count = output_count;
    if (decoder->last_sample) left = 16 - decoder->last_sample;
    else left = 0;
    samples = sample_count - left;
    if (samples < 0) samples = 0;
    frame_count = (samples + 15) >> 4;
    byte_count = frame_count * 9;

    if (looped) {
        ptr = _decodeChunk(ptr, decoder, samples, byte_count,
            *output, input, decoder->first);
        if (decoder->last_sample) *output += decoder->last_sample << 1;
        else *output += 32;
        decoder->last_sample = decoder->loop.start & 0xF;
        decoder->memory_input = (int)decoder->table->base +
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
            samples = sample_count - 16 + decoder->last_sample;
            if (samples < 0) samples = 0;
            frame_count = (samples + 15) >> 4;
            byte_count = frame_count * 9;
            ptr = _decodeChunk(ptr, decoder, samples, byte_count,
                operation, input, decoder->first | 2);
            SEMANTIC_DMEM_MOVE(ptr++,
                operation + (decoder->last_sample << 1), buffer_end,
                sample_count << 1);
        }
        decoder->last_sample = (output_count + decoder->last_sample) & 0xF;
        decoder->sample += output_count;
        decoder->memory_input += 9 * frame_count;
        return ptr;
    }

    sample_count = frame_count << 4;
    overflow = decoder->memory_input + byte_count -
        ((int)decoder->table->base + decoder->table->length);
    if (overflow < 0) overflow = 0;
    overflow_samples = (overflow / 9) << 4;
    if (overflow_samples > sample_count + left)
        overflow_samples = sample_count + left;
    byte_count -= overflow;
    if (overflow_samples - (overflow_samples & 0xF) < output_count) {
        decoded = 1;
        ptr = _decodeChunk(ptr, decoder, sample_count - overflow_samples,
            byte_count, *output, input, decoder->first);
        if (decoder->last_sample) *output += decoder->last_sample << 1;
        else *output += 32;
        decoder->last_sample = (output_count + decoder->last_sample) & 0xF;
        decoder->sample += output_count;
        decoder->memory_input += 9 * frame_count;
    } else {
        decoder->last_sample = 0;
        decoder->memory_input += 9 * frame_count;
    }
    if (overflow_samples) {
        decoder->last_sample = 0;
        if (decoded) zero_start = (left + sample_count - overflow_samples) << 1;
        else zero_start = 0;
        SEMANTIC_CLEAR_BUFFER(ptr++, zero_start + *output,
            overflow_samples << 1);
    }
    return ptr;
}
