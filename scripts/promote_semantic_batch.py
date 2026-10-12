#!/usr/bin/env python3
import argparse
import csv
import subprocess
import sys
from pathlib import Path


CANDIDATES = {
    "func_8006330C": """
typedef struct {
    unsigned char *base;
    unsigned char *cur;
    int len;
} SemanticAudioHeap;
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    void *state;
    short pan;
    short volume;
    short cvol_l;
    short cvol_r;
    short dry_amount;
    short wet_amount;
    unsigned short left_rate_low;
    short left_rate;
    short left_target;
    unsigned short right_rate_low;
    short right_rate;
    short right_target;
    int delta;
    int segment_end;
    int first;
    void *control_list;
    void *control_tail;
    void *sources;
    int motion;
} SemanticEnvMixer;
extern void func_80064F50(void *, void *, void *, int);
extern void func_80064220(void);
extern void func_8006476C(void);
extern void *func_8005C3C0(void *, int, SemanticAudioHeap *, int, int);
void func_8006330C(SemanticEnvMixer *mixer, SemanticAudioHeap *heap) {
    func_80064F50(mixer, func_80064220, func_8006476C, 4);
    mixer->state = func_8005C3C0(0, 0, heap, 1, 0x50);
    mixer->first = 1;
    mixer->motion = 0;
    mixer->volume = 1;
    mixer->left_target = 1;
    mixer->right_target = 1;
    mixer->cvol_l = 1;
    mixer->cvol_r = 1;
    mixer->dry_amount = 0;
    mixer->wet_amount = 0;
    mixer->left_rate = 1;
    mixer->left_rate_low = 0;
    mixer->left_rate = 1;
    mixer->left_rate_low = 0;
    mixer->delta = 0;
    mixer->segment_end = 0;
    mixer->pan = 0;
    mixer->control_list = 0;
    mixer->control_tail = 0;
    mixer->sources = 0;
}
""",
    "func_800633C4": """
typedef struct {
    unsigned char *base;
    unsigned char *cur;
    int len;
} SemanticAudioHeap;
typedef void *(*SemanticDmaFactory)(void **);
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    void *state;
    void *loop_state;
    int loop[3];
    void *table;
    int book_size;
    SemanticDmaFactory dma;
    void *dma_state;
    int sample;
    int last_sample;
    int first;
    int memory_input;
} SemanticLoadFilter;
extern void func_80064F50(void *, void *, void *, int);
extern void func_80063600(void);
extern void func_80063DE0(void);
extern void *func_8005C3C0(void *, int, SemanticAudioHeap *, int, int);
void func_800633C4(SemanticLoadFilter *filter, SemanticDmaFactory dma_new,
                   SemanticAudioHeap *heap) {
    func_80064F50(filter, func_80063600, func_80063DE0, 0);
    filter->state = func_8005C3C0(0, 0, heap, 1, 0x20);
    filter->loop_state = func_8005C3C0(0, 0, heap, 1, 0x20);
    filter->dma = dma_new(&filter->dma_state);
    filter->last_sample = 0;
    filter->first = 1;
    filter->memory_input = 0;
}
""",
    "func_80063474": """
typedef struct {
    unsigned char *base;
    unsigned char *cur;
    int len;
} SemanticAudioHeap;
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    void *state;
    float ratio;
    int upitch;
    float delta;
    int first;
    void *control_list;
    void *control_tail;
    int motion;
} SemanticResampler;
extern void func_80064F50(void *, void *, void *, int);
extern void func_800650E0(void);
extern void func_800652CC(void);
extern void *func_8005C3C0(void *, int, SemanticAudioHeap *, int, int);
void func_80063474(SemanticResampler *resampler, SemanticAudioHeap *heap) {
    func_80064F50(resampler, func_800650E0, func_800652CC, 1);
    resampler->state = func_8005C3C0(0, 0, heap, 1, 0x20);
    resampler->delta = 0.0f;
    resampler->first = 1;
    resampler->motion = 0;
    resampler->ratio = 1.0f;
    resampler->upitch = 0;
    resampler->control_list = 0;
    resampler->control_tail = 0;
}
""",
    "func_80063500": """
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    int source_count;
    int max_sources;
    void *sources;
} SemanticAuxBus;
extern void func_80064F50(void *, void *, void *, int);
extern void func_80064110(void);
extern void func_800641EC(void);
void func_80063500(SemanticAuxBus *bus, void *sources, int max_sources) {
    func_80064F50(bus, func_80064110, func_800641EC, 6);
    bus->source_count = 0;
    bus->max_sources = max_sources;
    bus->sources = sources;
}
""",
    "func_8006355C": """
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    int source_count;
    int max_sources;
    void *sources;
} SemanticMainBus;
extern void func_80064F50(void *, void *, void *, int);
extern void func_80064F70(void);
extern void func_800650B0(void);
void func_8006355C(SemanticMainBus *bus, void *sources, int max_sources) {
    func_80064F50(bus, func_80064F70, func_800650B0, 7);
    bus->source_count = 0;
    bus->max_sources = max_sources;
    bus->sources = sources;
}
""",
    "func_800635B8": """
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    int dram_output;
    int first;
} SemanticSave;
extern void func_80064F50(void *, void *, void *, int);
extern void func_80065F70(void);
extern void func_80066070(void);
void func_800635B8(SemanticSave *save) {
    func_80064F50(save, func_80065F70, func_80066070, 3);
    save->dram_output = 0;
    save->first = 1;
}
""",
    "func_80063600": """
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
#define SEMANTIC_LOAD_ADPCM(packet, count, address) { \
    SemanticAdpcmCommand *_a = (SemanticAdpcmCommand *)(packet); \
    _a->w0 = 0x0B000000 | ((count) & 0x00FFFFFF); \
    _a->w1 = (unsigned int)(address); \
}
#define SEMANTIC_DMEM_MOVE(packet, input, output, count) { \
    SemanticAdpcmCommand *_a = (SemanticAdpcmCommand *)(packet); \
    _a->w0 = 0x0A000000 | ((input) & 0x00FFFFFF); \
    _a->w1 = ((output) << 16) | ((count) & 0xFFFF); \
}
#define SEMANTIC_CLEAR_BUFFER(packet, destination, count) { \
    SemanticAdpcmCommand *_a = (SemanticAdpcmCommand *)(packet); \
    _a->w0 = 0x02000000 | ((destination) & 0x00FFFFFF); \
    _a->w1 = (unsigned int)(count); \
}
extern SemanticAdpcmCommand *func_80063F8C(
    SemanticAdpcmCommand *, SemanticAdpcmFilter *, int, int,
    short, short, unsigned int
);
SemanticAdpcmCommand *func_80063600(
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
        ptr = func_80063F8C(ptr, decoder, samples, byte_count,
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
            ptr = func_80063F8C(ptr, decoder, samples, byte_count,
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
        ptr = func_80063F8C(ptr, decoder, sample_count - overflow_samples,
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
""",
    "func_80063A44": """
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
#define SEMANTIC_RAW_SET_BUFFER(packet, input, output, count) { \
    SemanticRawCommand *_a = (SemanticRawCommand *)(packet); \
    _a->w0 = 0x08000000 | ((input) & 0xFFFF); \
    _a->w1 = ((output) << 16) | ((count) & 0xFFFF); \
}
#define SEMANTIC_RAW_LOAD_BUFFER(packet, source) { \
    SemanticRawCommand *_a = (SemanticRawCommand *)(packet); \
    _a->w0 = 0x04000000; \
    _a->w1 = (unsigned int)(source); \
}
#define SEMANTIC_RAW_DMEM_MOVE(packet, input, output, count) { \
    SemanticRawCommand *_a = (SemanticRawCommand *)(packet); \
    _a->w0 = 0x0A000000 | ((input) & 0x00FFFFFF); \
    _a->w1 = ((output) << 16) | ((count) & 0xFFFF); \
}
#define SEMANTIC_RAW_CLEAR_BUFFER(packet, destination, count) { \
    SemanticRawCommand *_a = (SemanticRawCommand *)(packet); \
    _a->w0 = 0x02000000 | ((destination) & 0x00FFFFFF); \
    _a->w1 = (unsigned int)(count); \
}
SemanticRawCommand *func_80063A44(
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
""",
    "func_80063DE0": """
typedef struct {
    unsigned int start;
    unsigned int end;
    unsigned int count;
    short state[16];
} SemanticLoadAdpcmLoop;
typedef struct {
    unsigned int start;
    unsigned int end;
    unsigned int count;
} SemanticLoadRawLoop;
typedef struct {
    int order;
    int predictors;
    short book[1];
} SemanticLoadBook;
typedef union {
    struct {
        SemanticLoadAdpcmLoop *loop;
        SemanticLoadBook *book;
    } adpcm;
    struct {
        SemanticLoadRawLoop *loop;
    } raw;
} SemanticLoadWaveInfo;
typedef struct {
    unsigned char *base;
    int length;
    unsigned char type;
    unsigned char flags;
    short padding;
    SemanticLoadWaveInfo info;
} SemanticLoadWaveTable;
typedef int (*SemanticLoadDma)(int, int, void *);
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
    SemanticLoadWaveTable *table;
    int book_size;
    SemanticLoadDma dma;
    void *dma_state;
    int sample;
    int last_sample;
    int first;
    int memory_input;
} SemanticLoadParamFilter;
extern void func_80063600(void);
extern void func_80063A44(void);
extern void func_800660A0(void *, void *, int);
void func_80063DE0(void *filter, int parameter_id, void *parameter) {
    SemanticLoadParamFilter *decoder = (SemanticLoadParamFilter *)filter;
    switch (parameter_id) {
    case 5:
        decoder->table = (SemanticLoadWaveTable *)parameter;
        decoder->memory_input = (int)decoder->table->base;
        decoder->sample = 0;
        switch (decoder->table->type) {
        case 0:
            decoder->handler = func_80063600;
            decoder->table->length = 9 * (decoder->table->length / 9);
            decoder->book_size = 2 * decoder->table->info.adpcm.book->order *
                decoder->table->info.adpcm.book->predictors * 8;
            if (decoder->table->info.adpcm.loop != 0) {
                decoder->loop.start = decoder->table->info.adpcm.loop->start;
                decoder->loop.end = decoder->table->info.adpcm.loop->end;
                decoder->loop.count = decoder->table->info.adpcm.loop->count;
                func_800660A0(decoder->table->info.adpcm.loop->state,
                    decoder->loop_state, 32);
            } else {
                decoder->loop.start = decoder->loop.end =
                    decoder->loop.count = 0;
            }
            break;
        case 1:
            decoder->handler = func_80063A44;
            if (decoder->table->info.raw.loop != 0) {
                decoder->loop.start = decoder->table->info.raw.loop->start;
                decoder->loop.end = decoder->table->info.raw.loop->end;
                decoder->loop.count = decoder->table->info.raw.loop->count;
            } else {
                decoder->loop.start = decoder->loop.end =
                    decoder->loop.count = 0;
            }
            break;
        }
        break;
    case 4:
        decoder->last_sample = 0;
        decoder->first = 1;
        decoder->sample = 0;
        if (decoder->table != 0) {
            decoder->memory_input = (int)decoder->table->base;
            if (decoder->table->type == 0) {
                if (decoder->table->info.adpcm.loop != 0)
                    decoder->loop.count =
                        decoder->table->info.adpcm.loop->count;
            } else if (decoder->table->type == 1) {
                if (decoder->table->info.raw.loop != 0)
                    decoder->loop.count = decoder->table->info.raw.loop->count;
            }
        }
        break;
    default:
        break;
    }
}
""",
    "func_80063F8C": """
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
#define SEMANTIC_DECODE_SET_BUFFER(packet, input, output, count) { \
    SemanticDecodeCommand *_a = (SemanticDecodeCommand *)(packet); \
    _a->w0 = 0x08000000 | ((input) & 0xFFFF); \
    _a->w1 = ((output) << 16) | ((count) & 0xFFFF); \
}
#define SEMANTIC_DECODE_LOAD_BUFFER(packet, source) { \
    SemanticDecodeCommand *_a = (SemanticDecodeCommand *)(packet); \
    _a->w0 = 0x04000000; \
    _a->w1 = (unsigned int)(source); \
}
#define SEMANTIC_DECODE_SET_LOOP(packet, address) { \
    SemanticDecodeCommand *_a = (SemanticDecodeCommand *)(packet); \
    _a->w0 = 0x0F000000; \
    _a->w1 = (unsigned int)(address); \
}
#define SEMANTIC_DECODE_ADPCM(packet, flags, address) { \
    SemanticDecodeCommand *_a = (SemanticDecodeCommand *)(packet); \
    _a->w0 = 0x01000000 | (((flags) & 0xFF) << 16); \
    _a->w1 = (unsigned int)(address); \
}
SemanticDecodeCommand *func_80063F8C(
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
__asm__("nop; nop; nop");
""",
    "func_80064110": """
typedef struct SemanticAuxCommand {
    unsigned int w0;
    unsigned int w1;
} SemanticAuxCommand;
typedef struct SemanticAuxFilter SemanticAuxFilter;
typedef SemanticAuxCommand *(*SemanticAuxHandler)(
    SemanticAuxFilter *, short *, int, int, SemanticAuxCommand *
);
struct SemanticAuxFilter {
    SemanticAuxFilter *source;
    SemanticAuxHandler handler;
    void *set_param;
    short input;
    short output;
    int type;
};
typedef struct {
    SemanticAuxFilter filter;
    int source_count;
    int max_sources;
    SemanticAuxFilter **sources;
} SemanticAuxBus;
#define SEMANTIC_AUX_CLEAR_BUFFER(packet, destination, count) { \
    SemanticAuxCommand *_a = (SemanticAuxCommand *)(packet); \
    _a->w0 = 0x02000000 | ((destination) & 0x00FFFFFF); \
    _a->w1 = (unsigned int)(count); \
}
SemanticAuxCommand *func_80064110(
    void *filter, short *output, int output_count, int sample_offset,
    SemanticAuxCommand *commands
) {
    SemanticAuxCommand *ptr = commands;
    SemanticAuxBus *bus = (SemanticAuxBus *)filter;
    SemanticAuxFilter **sources = bus->sources;
    int i;

    SEMANTIC_AUX_CLEAR_BUFFER(ptr++, 1728, output_count << 1);
    SEMANTIC_AUX_CLEAR_BUFFER(ptr++, 2048, output_count << 1);
    for (i = 0; i < bus->source_count; i++) {
        ptr = sources[i]->handler(
            sources[i], output, output_count, sample_offset, ptr
        );
    }
    return ptr;
}
""",
    "func_800641EC": """
typedef struct SemanticAuxParamFilter SemanticAuxParamFilter;
struct SemanticAuxParamFilter {
    SemanticAuxParamFilter *source;
    void *handler;
    void *set_param;
    short input;
    short output;
    int type;
};
typedef struct {
    SemanticAuxParamFilter filter;
    int source_count;
    int max_sources;
    SemanticAuxParamFilter **sources;
} SemanticAuxParamBus;
int func_800641EC(void *filter, int parameter_id, void *parameter) {
    SemanticAuxParamBus *bus = (SemanticAuxParamBus *)filter;
    SemanticAuxParamFilter **sources = bus->sources;

    switch (parameter_id) {
    case 2:
        sources[bus->source_count++] = (SemanticAuxParamFilter *)parameter;
        break;
    default:
        break;
    }
    return 0;
}
__asm__("nop");
""",
    "func_80064220": """
typedef struct SemanticEnvCommand {
    unsigned int w0;
    unsigned int w1;
} SemanticEnvCommand;
typedef struct SemanticEnvFilter SemanticEnvFilter;
typedef int (*SemanticEnvPullSetParam)(SemanticEnvFilter *, int, void *);
struct SemanticEnvFilter {
    SemanticEnvFilter *source;
    void *handler;
    SemanticEnvPullSetParam set_param;
    short input;
    short output;
    int type;
};
typedef struct SemanticEnvPullControl {
    struct SemanticEnvPullControl *next;
    int delta;
    short type;
    short padding;
    int data;
    int more_data;
    int still_more_data;
    int yet_still_more_data;
} SemanticEnvPullControl;
typedef struct {
    SemanticEnvPullControl *next;
    int delta;
    short type;
    short unity;
    float pitch;
    short volume;
    unsigned char pan;
    unsigned char effect_mix;
    int samples;
    void *wave;
} SemanticEnvStartAlt;
typedef struct {
    SemanticEnvPullControl *next;
    int delta;
    short type;
    short unity;
    void *wave;
} SemanticEnvStart;
typedef struct {
    char padding[0xD8];
    int offset;
} SemanticEnvPhysicalVoice;
typedef struct {
    SemanticEnvPullControl *next;
    int delta;
    short type;
    short padding;
    SemanticEnvPhysicalVoice *physical_voice;
} SemanticEnvFree;
typedef struct {
    SemanticEnvFilter filter;
    void *state;
    short pan;
    short volume;
    short current_volume_left;
    short current_volume_right;
    short dry_amount;
    short wet_amount;
    unsigned short left_rate_low;
    short left_rate;
    short left_target;
    unsigned short right_rate_low;
    short right_rate;
    short right_target;
    int delta;
    int segment_end;
    int first;
    SemanticEnvPullControl *control_list;
    SemanticEnvPullControl *control_tail;
    SemanticEnvFilter **sources;
    int motion;
} SemanticEnvPullMixer;
extern short D_80085C90[];
extern char D_80087D60;
extern char D_80087D64;
extern void *D_80084D00;
extern void func_80062DC0(void *, void *, int);
extern SemanticEnvCommand *func_80064840(
    void *, short *, short *, int, int, SemanticEnvCommand *
);
extern float func_80064EC4(float, int, short, unsigned short);
extern void func_8005C8B8(SemanticEnvPullControl *);
extern void func_8005C924(void *, SemanticEnvPhysicalVoice *);
SemanticEnvCommand *func_80064220(
    void *filter, short *output, int output_count, int sample_offset,
    SemanticEnvCommand *commands
) {
    SemanticEnvCommand *ptr = commands;
    SemanticEnvPullMixer *mixer = (SemanticEnvPullMixer *)filter;
    short input;
    int last_offset;
    int this_offset = sample_offset;
    int samples;
    short local_output = 0;
    int squared_volume;
    SemanticEnvPullControl *this_control;

    input = 0;
    while (mixer->control_list != 0) {
        last_offset = this_offset;
        this_offset = mixer->control_list->delta;
        samples = this_offset - last_offset;
        if (samples > output_count) {
            break;
        }
        if (samples < 0) {
            func_80062DC0(&D_80087D60, &D_80087D64, 105);
        }
        if (samples > 160) {
            func_80062DC0(&D_80087D60, &D_80087D64, 106);
        }

        switch (mixer->control_list->type) {
        case 13:
        {
            SemanticEnvStartAlt *parameter =
                (SemanticEnvStartAlt *)mixer->control_list;
            SemanticEnvFilter *audio_filter = (SemanticEnvFilter *)mixer;
            int temporary;

            if (parameter->unity) {
                mixer->filter.set_param(&mixer->filter, 8, 0);
            }
            mixer->filter.set_param(&mixer->filter, 5, parameter->wave);
            mixer->filter.set_param(&mixer->filter, 9, 0);
            mixer->first = 1;
            mixer->delta = 0;
            mixer->segment_end = parameter->samples;
            temporary = ((int)parameter->volume * (int)parameter->volume) >> 15;
            mixer->volume = (short)temporary;
            mixer->pan = parameter->pan;
            mixer->dry_amount = D_80085C90[parameter->effect_mix];
            mixer->wet_amount = D_80085C90[127 - parameter->effect_mix];

            if (parameter->samples) {
                mixer->current_volume_left = 1;
                mixer->current_volume_right = 1;
            } else {
                mixer->current_volume_left =
                    (mixer->volume * D_80085C90[mixer->pan]) >> 15;
                mixer->current_volume_right =
                    (mixer->volume * D_80085C90[127 - mixer->pan]) >> 15;
            }
            if (audio_filter->source) {
                union {
                    float f;
                    int i;
                } data;
                data.f = parameter->pitch;
                audio_filter->source->set_param(
                    audio_filter->source, 7, (void *)data.i
                );
            }
        }
            break;
        case 16:
        case 12:
        case 11:
            ptr = func_80064840(
                mixer, &input, &local_output, samples, sample_offset, ptr
            );
            if (mixer->delta >= mixer->segment_end) {
                mixer->left_target =
                    (mixer->volume * D_80085C90[mixer->pan]) >> 15;
                mixer->right_target =
                    (mixer->volume * D_80085C90[127 - mixer->pan]) >> 15;
                mixer->delta = mixer->segment_end;
                mixer->current_volume_left = mixer->left_target;
                mixer->current_volume_right = mixer->right_target;
            } else {
                mixer->current_volume_left = func_80064EC4(
                    (float)mixer->current_volume_left, mixer->delta,
                    mixer->left_rate, mixer->left_rate_low
                );
                mixer->current_volume_right = func_80064EC4(
                    (float)mixer->current_volume_right, mixer->delta,
                    mixer->right_rate, mixer->right_rate_low
                );
            }
            if (mixer->current_volume_left == 0) {
                mixer->current_volume_left = 1;
            }
            if (mixer->current_volume_right == 0) {
                mixer->current_volume_right = 1;
            }
            if (mixer->control_list->type == 12) {
                mixer->pan = (short)mixer->control_list->data;
            }
            if (mixer->control_list->type == 11) {
                mixer->delta = 0;
                squared_volume = mixer->control_list->data;
                squared_volume = (squared_volume * squared_volume) >> 15;
                mixer->volume = (short)squared_volume;
                mixer->segment_end = mixer->control_list->more_data;
            }
            if (mixer->control_list->type == 16) {
                mixer->dry_amount = D_80085C90[mixer->control_list->data];
                mixer->wet_amount =
                    D_80085C90[127 - mixer->control_list->data];
            }
            mixer->first = 1;
            break;
        case 14:
        {
            SemanticEnvStart *parameter =
                (SemanticEnvStart *)mixer->control_list;
            if (parameter->unity) {
                mixer->filter.set_param(&mixer->filter, 8, 0);
            }
            mixer->filter.set_param(&mixer->filter, 5, parameter->wave);
            mixer->filter.set_param(&mixer->filter, 9, 0);
        }
            break;
        case 15:
            ptr = func_80064840(
                mixer, &input, &local_output, samples, sample_offset, ptr
            );
            mixer->filter.set_param(&mixer->filter, 4, 0);
            break;
        case 0:
        {
            void *driver = D_80084D00;
            SemanticEnvFree *parameter =
                (SemanticEnvFree *)mixer->control_list;
            parameter->physical_voice->offset = 0;
            func_8005C924(driver, parameter->physical_voice);
        }
            break;
        default:
            ptr = func_80064840(
                mixer, &input, &local_output, samples, sample_offset, ptr
            );
            mixer->filter.set_param(
                &mixer->filter, mixer->control_list->type,
                (void *)mixer->control_list->data
            );
            break;
        }
        local_output += samples << 1;
        output_count -= samples;
        this_control = mixer->control_list;
        mixer->control_list = mixer->control_list->next;
        if (mixer->control_list == 0) {
            mixer->control_tail = 0;
        }
        func_8005C8B8(this_control);
    }

    ptr = func_80064840(
        mixer, &input, &local_output, output_count, sample_offset, ptr
    );
    if (mixer->delta > mixer->segment_end) {
        mixer->delta = mixer->segment_end;
    }
    return ptr;
}
""",
    "func_8006476C": """
typedef struct SemanticEnvParamFilter SemanticEnvParamFilter;
typedef int (*SemanticEnvSetParam)(SemanticEnvParamFilter *, int, void *);
struct SemanticEnvParamFilter {
    SemanticEnvParamFilter *source;
    void *handler;
    SemanticEnvSetParam set_param;
    short input;
    short output;
    int type;
};
typedef struct SemanticEnvControl {
    struct SemanticEnvControl *next;
    int delta;
    short type;
    short padding;
    int data;
    int more_data;
    int still_more_data;
    int yet_still_more_data;
} SemanticEnvControl;
typedef struct {
    SemanticEnvParamFilter filter;
    void *state;
    short pan;
    short volume;
    short current_volume_left;
    short current_volume_right;
    short dry_amount;
    short wet_amount;
    unsigned short left_rate_low;
    short left_rate;
    short left_target;
    unsigned short right_rate_low;
    short right_rate;
    short right_target;
    int delta;
    int segment_end;
    int first;
    SemanticEnvControl *control_list;
    SemanticEnvControl *control_tail;
    SemanticEnvParamFilter **sources;
    int motion;
} SemanticEnvParamMixer;
int func_8006476C(void *filter, int parameter_id, void *parameter) {
    SemanticEnvParamFilter *audio_filter = (SemanticEnvParamFilter *)filter;
    SemanticEnvParamMixer *mixer = (SemanticEnvParamMixer *)filter;

    switch (parameter_id) {
    case 3:
        if (mixer->control_tail) {
            mixer->control_tail->next = (SemanticEnvControl *)parameter;
        } else {
            mixer->control_list = (SemanticEnvControl *)parameter;
        }
        mixer->control_tail = (SemanticEnvControl *)parameter;
        break;
    case 4:
        mixer->first = 1;
        mixer->motion = 0;
        mixer->volume = 1;
        if (audio_filter->source) {
            audio_filter->source->set_param(
                audio_filter->source, 4, parameter
            );
        }
        break;
    case 9:
        mixer->motion = 1;
        if (audio_filter->source) {
            audio_filter->source->set_param(
                audio_filter->source, 9, parameter
            );
        }
        break;
    case 1:
        audio_filter->source = (SemanticEnvParamFilter *)parameter;
        break;
    default:
        if (audio_filter->source) {
            audio_filter->source->set_param(
                audio_filter->source, parameter_id, parameter
            );
        }
        break;
    }
    return 0;
}
""",
    "func_80064840": """
typedef struct SemanticSubframeCommand {
    unsigned int w0;
    unsigned int w1;
} SemanticSubframeCommand;
typedef struct SemanticSubframeFilter SemanticSubframeFilter;
typedef SemanticSubframeCommand *(*SemanticSubframeHandler)(
    void *, short *, int, int, SemanticSubframeCommand *
);
typedef int (*SemanticSubframeSetParam)(void *, int, void *);
struct SemanticSubframeFilter {
    SemanticSubframeFilter *source;
    SemanticSubframeHandler handler;
    SemanticSubframeSetParam set_param;
    short input;
    short output;
    int type;
};
typedef struct {
    SemanticSubframeFilter filter;
    void *state;
    short pan;
    short volume;
    short current_volume_left;
    short current_volume_right;
    short dry_amount;
    short wet_amount;
    unsigned short left_rate_low;
    short left_rate;
    short left_target;
    unsigned short right_rate_low;
    short right_rate;
    short right_target;
    int delta;
    int segment_end;
    int first;
    void *control_list;
    void *control_tail;
    SemanticSubframeFilter **sources;
    int motion;
} SemanticSubframeMixer;
#define SEMANTIC_SUBFRAME_SET_BUFFER(packet, flags, input, output, count) { \
    SemanticSubframeCommand *_a = (SemanticSubframeCommand *)(packet); \
    _a->w0 = 0x08000000 | (((flags) & 0xFF) << 16) | \
        ((input) & 0xFFFF); \
    _a->w1 = (((output) & 0xFFFF) << 16) | ((count) & 0xFFFF); \
}
#define SEMANTIC_SUBFRAME_SET_VOLUME(packet, flags, volume, target, rate) { \
    SemanticSubframeCommand *_a = (SemanticSubframeCommand *)(packet); \
    _a->w0 = 0x09000000 | (((flags) & 0xFFFF) << 16) | \
        ((volume) & 0xFFFF); \
    _a->w1 = (((target) & 0xFFFF) << 16) | ((rate) & 0xFFFF); \
}
#define SEMANTIC_SUBFRAME_ENV_MIXER(packet, flags, state) { \
    SemanticSubframeCommand *_a = (SemanticSubframeCommand *)(packet); \
    _a->w0 = 0x03000000 | (((flags) & 0xFF) << 16); \
    _a->w1 = (unsigned int)(state); \
}
extern short D_80085C90[];
extern char D_80087D60;
extern char D_80087D64;
extern void func_80062DC0(void *, void *, int);
extern unsigned int func_80062D10(void *);
extern short func_80064C44(double, double, int, unsigned short *);
SemanticSubframeCommand *func_80064840(
    void *filter, short *input, short *output, int output_count,
    int sample_offset, SemanticSubframeCommand *commands
) {
    SemanticSubframeCommand *ptr = commands;
    SemanticSubframeMixer *mixer = (SemanticSubframeMixer *)filter;
    SemanticSubframeFilter *source = mixer->filter.source;

    if (mixer->motion != 1 || !output_count) {
        return ptr;
    }
    if (!source) {
        func_80062DC0(&D_80087D60, &D_80087D64, 368);
    }
    ptr = source->handler(source, input, output_count, sample_offset, commands);

    SEMANTIC_SUBFRAME_SET_BUFFER(
        ptr++, 0, *input, 1088 + *output, output_count << 1
    );
    SEMANTIC_SUBFRAME_SET_BUFFER(
        ptr++, 8, 1408 + *output, 1728 + *output, 2048 + *output
    );
    if (mixer->first) {
        mixer->first = 0;
        mixer->left_target =
            (mixer->volume * D_80085C90[mixer->pan]) >> 15;
        mixer->left_rate = func_80064C44(
            (double)mixer->current_volume_left,
            (double)mixer->left_target,
            mixer->segment_end,
            &mixer->left_rate_low
        );
        mixer->right_target =
            (mixer->volume * D_80085C90[127 - mixer->pan]) >> 15;
        mixer->right_rate = func_80064C44(
            (double)mixer->current_volume_right,
            (double)mixer->right_target,
            mixer->segment_end,
            &mixer->right_rate_low
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 6, mixer->current_volume_left, 0, 0
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 4, mixer->current_volume_right, 0, 0
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 2, mixer->left_target,
            mixer->left_rate, mixer->left_rate_low
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 0, mixer->right_target,
            mixer->right_rate, mixer->right_rate_low
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 8, mixer->dry_amount, 0, mixer->wet_amount
        );
        SEMANTIC_SUBFRAME_ENV_MIXER(
            ptr++, 9, func_80062D10(mixer->state)
        );
    } else {
        SEMANTIC_SUBFRAME_ENV_MIXER(
            ptr++, 8, func_80062D10(mixer->state)
        );
    }
    *input += output_count << 1;
    mixer->delta += output_count;
    return ptr;
}
""",
    "func_80064B40": """
double func_80064B40(double value, int *exponent) {
    double absolute_value;

    *exponent = 0;
    if (value == 0.0) {
        return value;
    }
    absolute_value = value > 0.0 ? value : -value;
    for (; absolute_value >= 1.0; absolute_value *= 0.5) {
        ++*exponent;
    }
    for (; absolute_value < 0.5; absolute_value += absolute_value) {
        --*exponent;
    }
    return value > 0.0 ? absolute_value : -absolute_value;
}
""",
    "func_80064C20": """
double func_80064C20(double input, int exponent) {
    int scale;

    if (exponent) {
        scale = 1 << exponent;
        input *= (double)scale;
    }
    return input;
}
""",
    "func_80064C44": """
static __inline__ double semantic_frexpf(double value, int *exponent) {
    double absolute_value;

    *exponent = 0;
    if (value == 0.0) return value;
    absolute_value = value > 0.0 ? value : -value;
    for (; absolute_value >= 1.0; absolute_value *= 0.5) ++*exponent;
    for (; absolute_value < 0.5; absolute_value += absolute_value) --*exponent;
    return value > 0.0 ? absolute_value : -absolute_value;
}
static __inline__ double semantic_ldexpf(double input, int exponent) {
    int scale;
    if (exponent) {
        scale = 1 << exponent;
        input *= (double)scale;
    }
    return input;
}
short func_80064C44(
    double volume, double target, int count, unsigned short *rate_low
) {
    short result;
    double inverse_count = 1.0 / count;
    double epsilon;
    double rate;
    double factor;
    double mantissa;
    int fixed_inverse;
    int exponent;
    int index;

    if (count == 0) {
        if (target >= volume) {
            *rate_low = 0xFFFF;
            return 0x7FFF;
        } else {
            *rate_low = 0;
            return 0;
        }
    }
    if (target < 1.0) {
        target = 1.0;
    }
    if (volume <= 0) {
        volume = 1;
    }
    {
        double logarithm_table[] = {
            -0.912537, -0.752072, -0.607683, -0.476438,
            -0.356144, -0.245112, -0.142019, -0.045804
        };

        fixed_inverse = (int)semantic_ldexpf(inverse_count, 30);
        mantissa = semantic_frexpf(target / volume, &exponent);
        index = (int)semantic_ldexpf(mantissa, 4);
        epsilon = (logarithm_table[index - 8] + exponent) *
            0.69314718055994530942;
        epsilon /= semantic_ldexpf(1, 30);
        factor = 1.0 + epsilon;
        rate = 1.0;
        while (fixed_inverse) {
            if (fixed_inverse & 1) {
                rate = rate * factor;
            }
            factor *= factor;
            fixed_inverse >>= 1;
        }
    }
    rate *= (rate *= (rate *= rate));
    result = (short)rate;
    *rate_low = (short)(0xFFFF * (rate - (float)result));
    return (short)rate;
}
""",
    "func_80064EC4": """
float func_80064EC4(
    float initial_volume, int samples, short rate_high,
    unsigned short rate_low
) {
    float rate;
    float factor;
    int i;

    samples >>= 3;
    if (samples == 0) {
        return initial_volume;
    }
    rate = ((float)(rate_high << 16) + (float)rate_low) / 65536;
    factor = 1.0;
    for (i = 0; i < 32; i++) {
        if (samples & 1) {
            factor *= rate;
        }
        samples >>= 1;
        if (samples == 0) {
            break;
        }
        rate *= rate;
    }
    initial_volume *= factor;
    return initial_volume;
}
""",
    "func_8004D3E4": "void func_8004D3E4(void) {}",
    "func_8005CAA0": "void func_8005CAA0(int *state) { *state = 0; }",
    "func_8005D0E0": """
typedef struct { char pad[0x16]; short value; } SemanticTarget;
void func_8005D0E0(int unused, SemanticTarget *target, short value) {
    target->value = value;
}
""",
    "func_8004D8BC": """
extern void func_8005FFF0(void);
void func_8004D8BC(void) { func_8005FFF0(); }
""",
    "func_80051414": """
extern void func_8005738C(void);
void func_80051414(void) { func_8005738C(); }
""",
    "func_80051434": """
extern void func_800573A4(void);
void func_80051434(void) { func_800573A4(); }
""",
    "func_80046EB0": """
extern void func_80046ED0(int value);
void func_80046EB0(void) { func_80046ED0(0x20); }
""",
    "func_80041004": """
extern void func_8004DFE8(int mode, int value);
void func_80041004(void) { func_8004DFE8(4, 0); }
""",
    "func_8004212C": """
extern void func_80042150(void *address);
void func_8004212C(void *address) {
    func_80042150((char *)address + 0x40000000);
}
""",
    "func_8004FE60": """
extern char D_801039A0;
extern void func_80062570(void *queue, int count, int state);
void func_8004FE60(void) { func_80062570(&D_801039A0, 4, 1); }
""",
    "func_80066610": """
extern char D_8015E5E8;
extern void func_80062570(void *queue, int count, int state);
void func_80066610(void) { func_80062570(&D_8015E5E8, 0, 0); }
""",
    "func_800078A4": """
extern int D_800963B8;
extern int D_80101F7C;
extern void func_800078D4(void);
void func_800078A4(int value) {
    D_800963B8 = value;
    D_80101F7C = 0;
    func_800078D4();
}
""",
    "func_800078D4": """
extern int D_800962F8;
extern int D_800962FC;
extern int D_80096300;
extern int D_800CF614;
extern int D_80103A1C;
void func_800078D4(void) {
    D_800962F8 = 0;
    D_800962FC = 0;
    D_80096300 = 0;
    D_800CF614 = 0;
    D_80103A1C = 0;
}
""",
    "func_8004046C": """
extern int D_8009714C;
extern void func_800404C4(void);
void func_8004046C(void) { D_8009714C = 0x1C; func_800404C4(); }
""",
    "func_80040498": """
extern int D_8009714C;
extern void func_800404C4(void);
void func_80040498(void) { D_8009714C = 0x18; func_800404C4(); }
""",
    "func_800453D0": """
extern char D_800970C4;
extern void func_800454B4(int index, void *table, int value);
void func_800453D0(int value) { func_800454B4(0, &D_800970C4, value); }
""",
    "func_800453FC": """
extern char D_80095988;
extern void func_800454B4(int index, void *table, int value);
void func_800453FC(int value) { func_800454B4(0, &D_80095988, value); }
""",
    "func_80045428": """
extern char D_8015E688;
extern void func_800454B4(int index, void *table, int value);
void func_80045428(int value) { func_800454B4(0, &D_8015E688, value); }
""",
    "func_80045454": """
extern char D_801067B8;
extern void func_800454B4(int index, void *table, int value);
void func_80045454(int value) { func_800454B4(0, &D_801067B8, value); }
""",
    "func_80040E60": """
extern int D_800963E0[12];
void func_80040E60(void) {
    int i;
    for (i = 11; i >= 0; i--) D_800963E0[i] = 0;
}
""",
    "func_800489A8": """
extern unsigned char D_80105DA8[256];
void func_800489A8(void) {
    int i;
    for (i = 255; i >= 0; i--) D_80105DA8[i] = 0;
}
""",
    "func_8004CC7C": """
typedef struct SemanticNode { int pad0; struct SemanticNode *next; struct SemanticNode *prev; } SemanticNode;
void func_8004CC7C(SemanticNode *node) {
    node->prev->next = node->next;
    if (node->next != 0) node->next->prev = node->prev;
}
""",
    "func_8005C32C": """
typedef struct SemanticNode { struct SemanticNode *next; struct SemanticNode *prev; } SemanticNode;
void func_8005C32C(SemanticNode *node, SemanticNode *target) {
    node->next = target->next;
    node->prev = target;
    if (target->next != 0) target->next->prev = node;
    target->next = node;
}
""",
    "func_8005C34C": """
typedef struct SemanticNode { struct SemanticNode *next; struct SemanticNode *prev; } SemanticNode;
void func_8005C34C(SemanticNode *node) {
    if (node->next != 0) node->next->prev = node->prev;
    if (node->prev != 0) node->prev->next = node->next;
}
__asm__("nop; nop");
""",
    "func_80061EF0": """
extern char D_80085AD0;
typedef struct { void *head; void *tail; int validCount; int first; int msgCount; void *buffer; } SemanticQueue;
void func_80061EF0(SemanticQueue *queue, void *buffer, int count) {
    queue->head = &D_80085AD0;
    queue->tail = &D_80085AD0;
    queue->validCount = 0;
    queue->first = 0;
    queue->msgCount = count;
    queue->buffer = buffer;
}
""",
    "func_800612D0": """
typedef struct {
    void *head;
    void *tail;
    int valid_count;
    int first;
    int message_count;
    void *buffer;
} SemanticPiQueue;
extern int D_80085AA0;
extern SemanticPiQueue D_800D53F8;
extern void *D_80090390;
extern void func_80061EF0(SemanticPiQueue *queue, void *buffer, int count);
extern int func_80062570(SemanticPiQueue *queue, void *message, int flags);
void func_800612D0(void) {
    D_80085AA0 = 1;
    func_80061EF0(&D_800D53F8, &D_80090390, 1);
    func_80062570(&D_800D53F8, 0, 0);
}
""",
    "func_80061324": """
typedef struct {
    void *head;
    void *tail;
    int valid_count;
    int first;
    int message_count;
    void *buffer;
} SemanticPiQueue;
extern int D_80085AA0;
extern SemanticPiQueue create_queue __asm__("__osPiAccessQueue");
extern SemanticPiQueue send_queue __asm__("__osPiAccessQueue");
extern SemanticPiQueue receive_queue __asm__("__osPiAccessQueue");
extern void *D_80090390;
extern void func_80061EF0(SemanticPiQueue *queue, void *buffer, int count);
extern int func_80062570(SemanticPiQueue *queue, void *message, int flags);
extern int func_800623F0(SemanticPiQueue *queue, void **message, int flags);
void func_80061324(void) {
    void *message;
    if (!D_80085AA0) {
        D_80085AA0 = 1;
        func_80061EF0(&create_queue, &D_80090390, 1);
        func_80062570(&send_queue, 0, 0);
    }
    func_800623F0(&receive_queue, &message, 1);
}
""",
    "func_80061390": """
typedef struct SemanticPiQueue SemanticPiQueue;
extern SemanticPiQueue D_800D53F8;
extern int func_80062570(SemanticPiQueue *queue, void *message, int flags);
void func_80061390(void) {
    func_80062570(&D_800D53F8, 0, 0);
}
""",
    "func_800613C0": """
typedef struct {
    int active;
    void *thread;
    void *command_queue;
    void *event_queue;
    void *access_queue;
    void *dma;
    void *edma;
} SemanticPiManager;
typedef struct {
    unsigned short type;
    unsigned char priority;
    unsigned char status;
    void *return_queue;
    void *dram_address;
    unsigned int device_address;
    unsigned int size;
    void *pi_handle;
} SemanticPiMessage;
extern SemanticPiManager D_80085A70;
extern void *func_800684C0(void);
extern int func_800622B0(void *queue, void *message, int flags);
extern int func_80062570(void *queue, void *message, int flags);
int func_800613C0(
    SemanticPiMessage *message, int priority, int direction,
    unsigned int device_address, void *dram_address, unsigned int size,
    void *return_queue
) {
    register int result;
    if (!D_80085A70.active) return -1;
    if (direction == 0) message->type = 11;
    else message->type = 12;
    message->priority = priority;
    message->return_queue = return_queue;
    message->dram_address = dram_address;
    message->device_address = device_address;
    message->size = size;
    message->pi_handle = 0;
    if (priority == 1)
        result = func_800622B0(func_800684C0(), message, 0);
    else
        result = func_80062570(func_800684C0(), message, 0);
    return result;
}
""",
    "func_800609F0": """
typedef struct {
    void *head;
    void *tail;
    int valid_count;
    int first;
    int message_count;
    void *buffer;
} SemanticManagerQueue;
typedef struct {
    int active;
    void *thread;
    SemanticManagerQueue *command_queue;
    SemanticManagerQueue *event_queue;
    SemanticManagerQueue *access_queue;
    void *dma;
    void *edma;
} SemanticDeviceManager;
extern SemanticDeviceManager D_80085A70;
extern int D_80085AA0;
extern SemanticManagerQueue D_800D53F8;
extern char D_8008F1C0;
extern char D_8008F370[0x1000];
extern SemanticManagerQueue D_80090370;
extern void *D_80090388;
extern void func_80061EF0(SemanticManagerQueue *queue, void *buffer, int count);
extern void func_800612D0(void);
extern void func_800626A0(int event, SemanticManagerQueue *queue, void *message);
extern int func_80061FF0(void *thread);
extern void func_80062740(void *thread, int priority);
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80061F20(
    void *thread, int id, void (*entry)(void *), void *argument,
    void *stack, int priority
);
extern void func_800628B0(void *thread);
extern void func_80060F10(void *manager);
extern int func_800683F0(int direction, unsigned int device_address,
                        void *dram_address, unsigned int size);
extern int func_80060B80(void *handle, int direction,
                        unsigned int device_address, void *dram_address,
                        unsigned int size);
void func_800609F0(
    int priority, SemanticManagerQueue *command_queue,
    void *command_buffer, int command_count
) {
    unsigned int saved_mask;
    int old_priority;
    int current_priority;
    if (!D_80085A70.active) {
        func_80061EF0(command_queue, command_buffer, command_count);
        func_80061EF0(&D_80090370, &D_80090388, 1);
        if (!D_80085AA0) func_800612D0();
        func_800626A0(8, &D_80090370, (void *)0x22222222);
        old_priority = -1;
        current_priority = func_80061FF0(0);
        if (current_priority < priority) {
            old_priority = current_priority;
            func_80062740(0, priority);
        }
        saved_mask = func_80061D00();
        D_80085A70.active = 1;
        D_80085A70.thread = &D_8008F1C0;
        D_80085A70.command_queue = command_queue;
        D_80085A70.event_queue = &D_80090370;
        D_80085A70.access_queue = &D_800D53F8;
        D_80085A70.dma = func_800683F0;
        D_80085A70.edma = func_80060B80;
        func_80061F20(&D_8008F1C0, 0, func_80060F10, &D_80085A70,
                     &D_8008F370[0x1000], priority);
        func_800628B0(&D_8008F1C0);
        func_80061D20(saved_mask);
        if (old_priority != -1) func_80062740(0, old_priority);
    }
}
""",
    "func_80060D50": """
typedef struct SemanticPiHandle {
    struct SemanticPiHandle *next;
    unsigned char type;
    unsigned char latency;
    unsigned char page_size;
    unsigned char release_duration;
    unsigned char pulse;
    unsigned char domain;
    unsigned char pad0A[2];
    unsigned int base_address;
    unsigned int speed;
    unsigned char transfer_info[0x60];
} SemanticPiHandle;
extern SemanticPiHandle CartRomHandle;
extern SemanticPiHandle *__osPiTable;
extern int func_80068350(unsigned int address, unsigned int *value);
extern void func_80061790(void *address, int size);
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
SemanticPiHandle *func_80060D50(void) {
    unsigned int domain = 0;
    unsigned int saved_mask;
    if (CartRomHandle.base_address == 0xB0000000) return &CartRomHandle;
    CartRomHandle.type = 0;
    CartRomHandle.base_address = 0xB0000000;
    func_80068350(0, &domain);
    CartRomHandle.latency = domain & 0xFF;
    CartRomHandle.pulse = (domain >> 8) & 0xFF;
    CartRomHandle.page_size = (domain >> 16) & 0xF;
    CartRomHandle.release_duration = (domain >> 20) & 0xF;
    CartRomHandle.domain = 0;
    func_80061790(&CartRomHandle.transfer_info, 0x60);
    saved_mask = func_80061D00();
    CartRomHandle.next = __osPiTable;
    __osPiTable = &CartRomHandle;
    func_80061D20(saved_mask);
    return &CartRomHandle;
}
""",
    "func_80060E20": """
typedef struct SemanticPiHandle {
    struct SemanticPiHandle *next;
    unsigned char type;
    unsigned char latency;
    unsigned char page_size;
    unsigned char release_duration;
    unsigned char pulse;
    unsigned char domain;
    unsigned char pad0A[2];
    unsigned int base_address;
    unsigned int speed;
    unsigned char transfer_info[0x60];
} SemanticPiHandle;
extern SemanticPiHandle LeoDiskHandle;
extern SemanticPiHandle *__osPiTable;
extern SemanticPiHandle *__osDiskHandle;
extern void func_80061790(void *address, int size);
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
SemanticPiHandle *func_80060E20(void) {
    unsigned int saved_mask;
    LeoDiskHandle.type = 2;
    LeoDiskHandle.base_address = 0xA5000000;
    LeoDiskHandle.latency = 3;
    LeoDiskHandle.pulse = 6;
    LeoDiskHandle.page_size = 6;
    LeoDiskHandle.release_duration = 2;
    LeoDiskHandle.domain = 1;
    *(volatile unsigned int *)0xA4600024 = LeoDiskHandle.latency;
    *(volatile unsigned int *)0xA4600028 = LeoDiskHandle.pulse;
    *(volatile unsigned int *)0xA460002C = LeoDiskHandle.page_size;
    *(volatile unsigned int *)0xA4600030 = LeoDiskHandle.release_duration;
    func_80061790(&LeoDiskHandle.transfer_info, 0x60);
    saved_mask = func_80061D00();
    LeoDiskHandle.next = __osPiTable;
    __osPiTable = &LeoDiskHandle;
    __osDiskHandle = &LeoDiskHandle;
    func_80061D20(saved_mask);
    return &LeoDiskHandle;
}
""",
    "func_80060B80": """
typedef struct SemanticPiHandle {
    struct SemanticPiHandle *next;
    unsigned char type;
    unsigned char latency;
    unsigned char page_size;
    unsigned char release_duration;
    unsigned char pulse;
    unsigned char domain;
    unsigned char pad0A[2];
    unsigned int base_address;
    unsigned int speed;
    unsigned char transfer_info[0x60];
} SemanticPiHandle;
extern SemanticPiHandle *D_80085A90[2];
extern unsigned int func_80062D10(void *address);
int func_80060B80(
    SemanticPiHandle *handle, int direction, unsigned int device_address,
    void *dram_address, unsigned int size
) {
    unsigned int status;
    unsigned int domain;
    SemanticPiHandle *current_handle;
    status = *(volatile unsigned int *)0xA4600010;
    while (status & 3)
        status = *(volatile unsigned int *)0xA4600010;
    domain = handle->domain;
    if (D_80085A90[domain] != handle) {
        current_handle = D_80085A90[domain];
        if (domain == 0) {
            if (current_handle->latency != handle->latency)
                *(volatile unsigned int *)0xA4600014 = handle->latency;
            if (current_handle->page_size != handle->page_size)
                *(volatile unsigned int *)0xA460001C = handle->page_size;
            if (current_handle->release_duration != handle->release_duration)
                *(volatile unsigned int *)0xA4600020 = handle->release_duration;
            if (current_handle->pulse != handle->pulse)
                *(volatile unsigned int *)0xA4600018 = handle->pulse;
        } else {
            if (current_handle->latency != handle->latency)
                *(volatile unsigned int *)0xA4600024 = handle->latency;
            if (current_handle->page_size != handle->page_size)
                *(volatile unsigned int *)0xA460002C = handle->page_size;
            if (current_handle->release_duration != handle->release_duration)
                *(volatile unsigned int *)0xA4600030 = handle->release_duration;
            if (current_handle->pulse != handle->pulse)
                *(volatile unsigned int *)0xA4600028 = handle->pulse;
        }
        D_80085A90[domain] = handle;
    }
    *(volatile unsigned int *)0xA4600000 = func_80062D10(dram_address);
    *(volatile unsigned int *)0xA4600004 =
        (handle->base_address | device_address) & 0x1FFFFFFF;
    switch (direction) {
    case 0:
        *(volatile unsigned int *)0xA460000C = size - 1;
        break;
    case 1:
        *(volatile unsigned int *)0xA4600008 = size - 1;
        break;
    default:
        return -1;
    }
    return 0;
}
""",
    "func_80060F10": """
typedef struct SemanticDevBlockInfo {
    unsigned int error_status;
    void *dram_address;
    void *c2_address;
    unsigned int sector_size;
    unsigned int c1_error_count;
    unsigned int c1_error_sector[4];
} SemanticDevBlockInfo;
typedef struct SemanticDevTransferInfo {
    unsigned int command_type;
    unsigned short transfer_mode;
    unsigned short block_number;
    int sector_number;
    unsigned int device_address;
    unsigned int bm_control_shadow;
    unsigned int sequence_control_shadow;
    SemanticDevBlockInfo block[2];
} SemanticDevTransferInfo;
typedef struct SemanticDevPiHandle {
    struct SemanticDevPiHandle *next;
    unsigned char type;
    unsigned char latency;
    unsigned char page_size;
    unsigned char release_duration;
    unsigned char pulse;
    unsigned char domain;
    unsigned char padding[2];
    unsigned int base_address;
    unsigned int speed;
    SemanticDevTransferInfo transfer_info;
} SemanticDevPiHandle;
typedef struct SemanticDevMessageHeader {
    unsigned short type;
    unsigned char priority;
    unsigned char status;
    void *return_queue;
} SemanticDevMessageHeader;
typedef struct SemanticDevIoMessage {
    SemanticDevMessageHeader header;
    void *dram_address;
    unsigned int device_address;
    unsigned int size;
    SemanticDevPiHandle *pi_handle;
} SemanticDevIoMessage;
typedef int (*SemanticDevDma)(
    int direction, unsigned int device_address, void *dram_address,
    unsigned int size
);
typedef int (*SemanticDevEdma)(
    SemanticDevPiHandle *handle, int direction, unsigned int device_address,
    void *dram_address, unsigned int size
);
typedef struct SemanticDeviceManager {
    int active;
    void *thread;
    void *command_queue;
    void *event_queue;
    void *access_queue;
    SemanticDevDma dma;
    SemanticDevEdma edma;
} SemanticDeviceManager;
extern int func_800623F0(void *queue, void *message, int flags);
extern void func_80062520(unsigned int mask);
extern int func_80068580(
    SemanticDevPiHandle *handle, unsigned int address, unsigned int value
);
extern int func_800684E0(
    SemanticDevPiHandle *handle, unsigned int address, unsigned int *value
);
extern void func_80062700(unsigned int mask);
extern int func_80062570(void *queue, void *message, int flags);
extern void func_80062D70(void);
void func_80060F10(void *arguments) {
    SemanticDevIoMessage *message;
    void *event_message;
    void *dummy_message;
    int result;
    SemanticDeviceManager *manager;
    int send_another_message;

    send_another_message = 0;
    message = 0;
    result = 0;
    manager = (SemanticDeviceManager *)arguments;
    while (1) {
        func_800623F0(manager->command_queue, &message, 1);
        if (message->pi_handle != 0 &&
            message->pi_handle->type == 2 &&
            (message->pi_handle->transfer_info.command_type == 0 ||
             message->pi_handle->transfer_info.command_type == 1)) {
            SemanticDevBlockInfo *block_info;
            SemanticDevTransferInfo *transfer_info;
            transfer_info = &message->pi_handle->transfer_info;
            block_info = &transfer_info->block[transfer_info->block_number];
            transfer_info->sector_number = -1;
            if (transfer_info->transfer_mode != 3) {
                block_info->dram_address =
                    (void *)((unsigned int)block_info->dram_address -
                             block_info->sector_size);
            }
            if (transfer_info->transfer_mode == 2 &&
                message->pi_handle->transfer_info.command_type == 0)
                send_another_message = 1;
            else
                send_another_message = 0;
            func_800623F0(manager->access_queue, &dummy_message, 1);
            func_80062520(0x00100401);
            func_80068580(
                message->pi_handle, 0x05000510,
                transfer_info->bm_control_shadow | 0x80000000
            );
            while (1) {
                func_800623F0(manager->event_queue, &event_message, 1);
                transfer_info = &message->pi_handle->transfer_info;
                block_info =
                    &transfer_info->block[transfer_info->block_number];
                if (block_info->error_status == 29) {
                    unsigned int status;
                    volatile unsigned long *pi_status_register;
                    func_80068580(
                        message->pi_handle, 0x05000510,
                        transfer_info->bm_control_shadow | 0x10000000
                    );
                    func_80068580(
                        message->pi_handle, 0x05000510,
                        transfer_info->bm_control_shadow
                    );
                    func_800684E0(
                        message->pi_handle, 0x05000508, &status
                    );
                    if (status & 0x02000000) {
                        func_80068580(
                            message->pi_handle, 0x05000510,
                            transfer_info->bm_control_shadow | 0x01000000
                        );
                    }
                    block_info->error_status = 4;
                    pi_status_register = (volatile unsigned long *)
                        ((unsigned long)(0x04600010) | 0xA0000000);
                    __asm__ (
                        "" : "=r"(pi_status_register) :
                        "0"(pi_status_register), "r"(block_info)
                    );
                    *pi_status_register = (unsigned long)2;
                    func_80062700(0x00100C01);
                }
                func_80062570(
                    message->header.return_queue, message, 0
                );
                if (send_another_message != 1) break;
                if (message->pi_handle->transfer_info.block[0].error_status != 0)
                    break;
                send_another_message = 0;
            }
            func_80062570(manager->access_queue, 0, 0);
            if (message->pi_handle->transfer_info.block_number == 1)
                func_80062D70();
        } else {
            switch (message->header.type) {
            case 11:
                func_800623F0(manager->access_queue, &dummy_message, 1);
                result = manager->dma(
                    0, message->device_address, message->dram_address,
                    message->size
                );
                break;
            case 12:
                func_800623F0(manager->access_queue, &dummy_message, 1);
                result = manager->dma(
                    1, message->device_address, message->dram_address,
                    message->size
                );
                break;
            case 15:
                func_800623F0(manager->access_queue, &dummy_message, 1);
                result = manager->edma(
                    message->pi_handle, 0, message->device_address,
                    message->dram_address, message->size
                );
                break;
            case 16:
                func_800623F0(manager->access_queue, &dummy_message, 1);
                result = manager->edma(
                    message->pi_handle, 1, message->device_address,
                    message->dram_address, message->size
                );
                break;
            case 10:
                func_80062570(message->header.return_queue, message, 0);
                result = -1;
                break;
            default:
                result = -1;
                break;
            }
            if (result == 0) {
                func_800623F0(manager->event_queue, &event_message, 1);
                func_80062570(
                    message->header.return_queue, message, 0
                );
                func_80062570(manager->access_queue, 0, 0);
            }
        }
    }
}
""",
    "func_80051334": """
extern int D_80084A74;
int func_80051334(void) { return D_80084A74 != 0; }
""",
    "func_80051358": """
extern int D_80084A78;
int func_80051358(void) { return D_80084A78 != 0; }
""",
    "func_800684C0": """
typedef struct {
    int active;
    int pad;
    void *cmd_queue;
} SemanticPiDevMgr;
extern SemanticPiDevMgr D_80085A70;
void *func_800684C0(void) {
    if (!D_80085A70.active) return 0;
    return D_80085A70.cmd_queue;
}
""",
    "func_800660E0": """
int func_800660E0(void) {
    return *(volatile int *)0xA450000C < 0;
}
""",
    "func_800660A0": """
void func_800660A0(void *src, void *dest, int len) {
    int i;
    unsigned char *s = (unsigned char *)src;
    unsigned char *d = (unsigned char *)dest;
    for (i = 0; i < len; i++) *d++ = *s++;
}
__asm__("nop; nop; nop");
""",
    "func_80064F50": """
typedef struct {
    void *source;
    void *handler;
    void *setParam;
    short inp;
    short outp;
    int type;
} SemanticFilter;
void func_80064F50(SemanticFilter *filter, void *handler, void *setParam, int type) {
    filter->source = 0;
    filter->handler = handler;
    filter->setParam = setParam;
    filter->inp = 0;
    filter->outp = 0;
    filter->type = type;
}
""",
    "func_80069150": """
int func_80069150(void) {
    return (*(volatile unsigned int *)0xA4800018 & 3) != 0;
}
""",
    "func_80061868": """
extern void func_80069C60(void);
void func_80061868(void) { func_80069C60(); }
""",
    "func_80061884": """
extern void func_80069C40(void);
void func_80061884(void) { func_80069C40(); }
""",
    "func_800618D8": """
extern void func_80069C60(void);
void func_800618D8(void) { func_80069C60(); }
""",
    "func_800618F4": """
extern void func_80069AD0(void);
void func_800618F4(void) { func_80069AD0(); }
""",
    "func_80061AD0": """
char *func_80061AD0(const char *string, int character) {
    while (*string != (char)character) {
        if (*string == 0) return 0;
        string++;
    }
    return (char *)string;
}
""",
    "func_80061B10": """
int func_80061B10(const char *string) {
    const char *end = string;
    while (*end != 0) end++;
    return end - string;
}
""",
    "func_80064F70": """
typedef struct SemanticAcmd {
    unsigned int w0;
    unsigned int w1;
} SemanticAcmd;
typedef struct SemanticAudioFilter SemanticAudioFilter;
typedef SemanticAcmd *(*SemanticAudioHandler)(
    SemanticAudioFilter *, short *, int, int, SemanticAcmd *
);
struct SemanticAudioFilter {
    SemanticAudioFilter *source;
    SemanticAudioHandler handler;
    void *setParam;
    short inp;
    short outp;
    int type;
};
typedef struct {
    SemanticAudioFilter filter;
    int sourceCount;
    int maxSources;
    SemanticAudioFilter **sources;
} SemanticMainBus;
#define SEMANTIC_CLEAR_BUFFER(pkt, destination, count) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = 0x02000000 | ((destination) & 0x00FFFFFF); \
    _a->w1 = (unsigned int)(count); \
}
#define SEMANTIC_SET_BUFFER(pkt, count) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = 0x08000000; \
    _a->w1 = (unsigned int)(count) & 0xFFFF; \
}
#define SEMANTIC_MIX(pkt, input, output) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = 0x0C007FFF; \
    _a->w1 = ((input) << 16) | (output); \
}
SemanticAcmd *func_80064F70(
    void *filter, short *outp, int outCount, int sampleOffset, SemanticAcmd *commands
) {
    SemanticAcmd *ptr = commands;
    SemanticMainBus *mainBus = (SemanticMainBus *)filter;
    SemanticAudioFilter **sources = mainBus->sources;
    int i;

    SEMANTIC_CLEAR_BUFFER(ptr++, 1088, outCount << 1);
    SEMANTIC_CLEAR_BUFFER(ptr++, 1408, outCount << 1);

    for (i = 0; i < mainBus->sourceCount; i++) {
        ptr = sources[i]->handler(sources[i], outp, outCount, sampleOffset, ptr);
        SEMANTIC_SET_BUFFER(ptr++, outCount << 1);
        SEMANTIC_MIX(ptr++, 1728, 1088);
        SEMANTIC_MIX(ptr++, 2048, 1408);
    }
    return ptr;
}
__asm__("nop; nop; nop; nop");
""",
    "func_80006C10": """
extern int D_801001A0;
extern int D_801001A4;
extern int D_8006DA10;
int func_80006C10(int value) {
    int result = value - D_801001A0;
    if (D_8006DA10 == 2) {
        int alternate = value - D_801001A4;
        if (alternate < result) result = alternate;
    }
    return result;
}
""",
    "func_80046738": """
extern int D_80101D6C;
extern float D_80080720[];
float func_80046738(void) {
    int index = D_80101D6C;
    float result = D_80080720[index];
    D_80101D6C = (index + 1) & 0x3FF;
    return result;
}
""",
    "func_80046888": """
extern int D_80102238;
extern float D_80080720[];
float func_80046888(void) {
    int index = D_80102238;
    float result = D_80080720[index];
    D_80102238 = (index + 1) & 0x3FF;
    return result;
}
""",
    "func_8004E858": """
unsigned int func_8004E858(unsigned int *data) {
    unsigned int saved = data[2];
    unsigned int checksum = 0;
    int i;
    data[2] = 0;
    for (i = 0; i < 0x200; i++) checksum ^= data[i];
    data[2] = saved;
    return checksum;
}
""",
    "func_800501A0": """
void func_800501A0(unsigned char *dst, unsigned char value, int count) {
    while (count-- != 0) *dst++ = value;
}
""",
    "func_80057B70": """
void func_80057B70(unsigned char *dst, const unsigned char *src, int count) {
    while (count-- != 0) *dst++ = *src++;
}
""",
    "func_80061B34": """
void *func_80061B34(void *dst, const void *src, int count) {
    unsigned char *out = dst;
    const unsigned char *in = src;
    if (count != 0) {
        do {
            *out++ = *in++;
        } while (--count != 0);
    }
    return dst;
}
""",
    "func_80062520": """
extern unsigned int D_80085AC0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
void func_80062520(unsigned int mask) {
    unsigned int saved = func_80061D00();
    D_80085AC0 &= ~mask | 0x401;
    func_80061D20(saved);
}
__asm__("nop; nop");
""",
    "func_800626A0": """
typedef struct { void *queue; void *message; } SemanticEventState;
extern SemanticEventState D_8012C178[];
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
void func_800626A0(int event, void *queue, void *message) {
    SemanticEventState *state;
    unsigned int saved = func_80061D00();
    state = &D_8012C178[event];
    state->queue = queue;
    state->message = message;
    func_80061D20(saved);
}
__asm__("nop; nop");
""",
    "func_80062700": """
extern unsigned int D_80085AC0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
void func_80062700(unsigned int mask) {
    unsigned int saved = func_80061D00();
    D_80085AC0 |= mask;
    func_80061D20(saved);
}
""",
    "func_800629D0": """
typedef struct SemanticThreadLink {
    struct SemanticThreadLink *next;
} SemanticThreadLink;
void func_800629D0(SemanticThreadLink **queue, SemanticThreadLink *thread) {
    SemanticThreadLink *current = *queue;
    while (current != 0) {
        if (current == thread) {
            *queue = current->next;
            return;
        }
        queue = &current->next;
        current = current->next;
    }
}
__asm__("nop; nop; nop");
""",
    "func_80062A10": """
typedef struct SemanticTimer {
    struct SemanticTimer *next;
    struct SemanticTimer *prev;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
} SemanticTimer;
extern SemanticTimer *D_80085AF0;
extern unsigned long long D_80097160;
extern unsigned int D_80090438;
extern unsigned int D_8009613C;
void func_80062A10(void) {
    SemanticTimer *timer = D_80085AF0;
    D_80097160 = 0;
    D_80090438 = 0;
    D_8009613C = 0;
    timer->value = 0;
    timer->interval = 0;
    timer->prev = timer;
    timer->next = timer;
    timer->queue = 0;
    timer->message = 0;
}
""",
    "func_80062D10": """
extern unsigned int func_80068F30(unsigned int address);
unsigned int func_80062D10(unsigned int address) {
    if (address >= 0x80000000U && address < 0xA0000000U) return address & 0x1FFFFFFF;
    if (address >= 0xA0000000U && address < 0xC0000000U) return address & 0x1FFFFFFF;
    return func_80068F30(address);
}
__asm__("nop; nop; nop");
""",
    "func_80062D70": """
typedef struct SemanticYieldThread {
    void *next;
    int priority;
    void *queue;
    void *tlnext;
    short state;
} SemanticYieldThread;
extern SemanticYieldThread *D_80085AE0;
extern SemanticYieldThread *D_80085AD8;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068C34(SemanticYieldThread **queue);
void func_80062D70(void) {
    unsigned int saved = func_80061D00();
    D_80085AE0->state = 2;
    func_80068C34(&D_80085AD8);
    func_80061D20(saved);
}
__asm__("nop; nop");
""",
    "func_80061F20": """
typedef struct {
    char pad00[0x18];
    unsigned long long a0;
    char pad20[0xB0];
    unsigned long long sp;
    char padD8[0x08];
    unsigned long long ra;
    char padE8[0x10];
    unsigned int sr;
    unsigned int pc;
    char pad100[0x08];
    unsigned int rcp;
    unsigned int fpcsr;
} SemanticCreateContext;
typedef struct SemanticCreateThread {
    struct SemanticCreateThread *next;
    int priority;
    struct SemanticCreateThread **queue;
    struct SemanticCreateThread *tlnext;
    unsigned short state;
    unsigned short flags;
    int id;
    int fp;
    int pad1C;
    SemanticCreateContext context;
} SemanticCreateThread;
extern SemanticCreateThread *D_80085ADC;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068F10(void);
void func_80061F20(
    SemanticCreateThread *thread, int id, void (*entry)(void *), void *arg,
    void *stack, int priority
) {
    register unsigned int saved;
    unsigned int mask;
    thread->id = id;
    thread->priority = priority;
    thread->next = 0;
    thread->queue = 0;
    thread->context.pc = (unsigned int)entry;
    thread->context.a0 = (unsigned long long)arg;
    thread->context.sp = (unsigned long long)stack - 16;
    thread->context.ra = (unsigned long long)func_80068F10;
    mask = 0x003FFF01;
    thread->context.sr = 0xFF03;
    thread->context.rcp = (mask & 0x003F0000) >> 16;
    thread->context.fpcsr = 0x01000800;
    thread->fp = 0;
    thread->state = 1;
    thread->flags = 0;
    saved = func_80061D00();
    thread->tlnext = D_80085ADC;
    D_80085ADC = thread;
    func_80061D20(saved);
}
""",
    "func_80062010": """
extern unsigned int D_80090438;
extern unsigned long long D_80097160;
extern unsigned int func_80061B60(void);
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
unsigned long long func_80062010(void) {
    unsigned int temporary;
    unsigned int elapsed;
    unsigned long long current;
    register unsigned int saved;
    saved = func_80061D00();
    temporary = func_80061B60();
    elapsed = temporary - D_80090438;
    current = D_80097160;
    func_80061D20(saved);
    return current + elapsed;
}
__asm__("nop; nop; nop");
""",
    "func_800620A0": """
typedef struct {
    unsigned int instruction1;
    unsigned int instruction2;
    unsigned int instruction3;
    unsigned int instruction4;
} SemanticExceptionVector;
extern int D_80000300;
extern int D_8000030C;
extern char D_8000031C[];
extern unsigned long long D_80085AB0;
extern int D_80085AB8;
extern unsigned int D_8012C260;
extern SemanticExceptionVector D_800685D0;
extern void func_80061790(void *address, int size);
extern void func_80061C80(void *address, int size);
extern void func_80061E40(void *address, int size);
extern int func_80066390(unsigned int address, unsigned int *value);
extern int func_80066420(unsigned int address, unsigned int value);
extern unsigned int func_80068F20(void);
extern void func_80069000(unsigned int value);
extern void func_80069010(unsigned int value);
extern void func_80069020(void);
extern int func_80068350(unsigned int address, unsigned int *value);
void func_800620A0(void) {
    unsigned int pifData;
    unsigned int clock = 0;
    D_8012C260 = 1;
    func_80069010(func_80068F20() | 0x20000000);
    func_80069000(0x01000800);
    while (func_80066390(0x1FC007FC, &pifData)) {
    }
    while (func_80066420(0x1FC007FC, pifData | 8)) {
    }
    *(SemanticExceptionVector *)0x80000000 = D_800685D0;
    *(SemanticExceptionVector *)0x80000080 = D_800685D0;
    *(SemanticExceptionVector *)0x80000100 = D_800685D0;
    *(SemanticExceptionVector *)0x80000180 = D_800685D0;
    func_80061E40((void *)0x80000000, 0x190);
    func_80061C80((void *)0x80000000, 0x190);
    func_80069020();
    func_80068350(4, &clock);
    clock &= ~0xF;
    if (clock != 0) D_80085AB0 = clock;
    D_80085AB0 = D_80085AB0 * 3 / 4;
    if (D_8000030C == 0) func_80061790(D_8000031C, 0x40);
    if (D_80000300 == 0) D_80085AB8 = 49656530;
    else if (D_80000300 == 2) D_80085AB8 = 48628316;
    else D_80085AB8 = 48681812;
}
""",
    "func_80066270": """
typedef struct {
    unsigned char type;
    unsigned char pad01[3];
    unsigned int control;
} SemanticViMode;
typedef struct {
    unsigned short state;
    unsigned short retraceCount;
    void *frameBuffer;
    SemanticViMode *mode;
    unsigned int control;
    char pad10[0x20];
} SemanticViContext;
extern int D_80000300;
extern SemanticViContext D_80085DB0[2];
extern SemanticViContext *D_80085E10;
extern SemanticViContext *D_80085E14;
extern SemanticViMode D_80085E30;
extern SemanticViMode D_80085E80;
extern SemanticViMode D_80085ED0;
extern void func_80061790(void *address, int size);
extern void func_8005E110(void);
void func_80066270(void) {
    func_80061790(D_80085DB0, sizeof(D_80085DB0));
    D_80085E10 = &D_80085DB0[0];
    D_80085E14 = &D_80085DB0[1];
    D_80085E14->retraceCount = 1;
    D_80085E10->retraceCount = 1;
    D_80085E14->frameBuffer = (void *)0x80000000;
    D_80085E10->frameBuffer = (void *)0x80000000;
    if (D_80000300 == 0) D_80085E14->mode = &D_80085E80;
    else if (D_80000300 == 2) D_80085E14->mode = &D_80085ED0;
    else D_80085E14->mode = &D_80085E30;
    D_80085E14->state = 0x20;
    D_80085E14->control = D_80085E14->mode->control;
    while (*(volatile unsigned int *)0xA4400010 > 10) {
    }
    *(volatile unsigned int *)0xA4400000 = 0;
    func_8005E110();
}
__asm__("nop; nop; nop");
""",
    "func_80066390": """
extern char D_80087F0C;
extern char D_80087F10;
extern int func_80069150(void);
extern void func_80062DC0(void *file, void *line, int error);
int func_80066390(unsigned int address, unsigned int *value) {
    if (address & 3) func_80062DC0(&D_80087F0C, &D_80087F10, 0x33);
    if (value == 0) func_80062DC0(&D_80087F0C, &D_80087F10, 0x34);
    if (func_80069150()) return -1;
    *value = *(volatile unsigned int *)(0xA0000000 | address);
    return 0;
}
""",
    "func_80066420": """
extern char D_80087F1C;
extern char D_80087F20;
extern int func_80069150(void);
extern void func_80062DC0(void *file, void *line, int error);
int func_80066420(unsigned int address, unsigned int value) {
    if (address & 3) func_80062DC0(&D_80087F1C, &D_80087F20, 0x34);
    if (func_80069150()) return -1;
    *(volatile unsigned int *)(0xA0000000 | address) = value;
    return 0;
}
__asm__("nop");
""",
    "func_80062740": """
typedef struct SemanticPriorityThread {
    struct SemanticPriorityThread *next;
    int priority;
    struct SemanticPriorityThread **queue;
    struct SemanticPriorityThread *tlnext;
    unsigned short state;
} SemanticPriorityThread;
extern SemanticPriorityThread *D_80085AD8;
extern SemanticPriorityThread *D_80085AE0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_800629D0(
    SemanticPriorityThread **queue, SemanticPriorityThread *thread
);
extern void func_80068C34(SemanticPriorityThread **queue);
extern void func_80068D3C(
    SemanticPriorityThread **queue, SemanticPriorityThread *thread
);
void func_80062740(SemanticPriorityThread *thread, int priority) {
    register unsigned int saved = func_80061D00();
    if (thread == 0) thread = D_80085AE0;
    if (thread->priority != priority) {
        thread->priority = priority;
        if (thread != D_80085AE0 && thread->state != 1) {
            func_800629D0(thread->queue, thread);
            func_80068D3C(thread->queue, thread);
        }
        if (D_80085AE0->priority < D_80085AD8->priority) {
            D_80085AE0->state = 2;
            func_80068C34(&D_80085AD8);
        }
    }
    func_80061D20(saved);
}
__asm__("nop; nop");
""",
    "func_80062810": """
typedef struct SemanticSetTimer SemanticSetTimer;
struct SemanticSetTimer {
    SemanticSetTimer *next;
    SemanticSetTimer *prev;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
};
extern SemanticSetTimer *D_80085AF0;
extern unsigned long long func_80062C00(SemanticSetTimer *timer);
extern void func_80062BA0(unsigned long long time);
int func_80062810(
    SemanticSetTimer *timer, unsigned long long value,
    unsigned long long interval, void *queue, void *message
) {
    unsigned long long time;
    timer->next = 0;
    timer->prev = 0;
    timer->value = value;
    timer->interval = interval;
    if (value == 0) timer->value = interval;
    timer->queue = queue;
    timer->message = message;
    time = func_80062C00(timer);
    if (D_80085AF0->next == timer) func_80062BA0(time);
    return 0;
}
__asm__("nop; nop; nop");
""",
    "func_80062A64": """
typedef struct SemanticInterruptTimer SemanticInterruptTimer;
struct SemanticInterruptTimer {
    SemanticInterruptTimer *next;
    SemanticInterruptTimer *prev;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
};
extern SemanticInterruptTimer *D_80085AF0;
extern unsigned int D_80103374;
extern unsigned int func_80061B60(void);
extern int func_80062570(void *queue, void *message, int flags);
extern void func_80062BA0(unsigned long long time);
extern unsigned long long func_80062C00(SemanticInterruptTimer *timer);
extern void func_80068FF0(unsigned int count);
void func_80062A64(void) {
    SemanticInterruptTimer *timer;
    unsigned int count;
    unsigned int elapsed;
    if (D_80085AF0->next == D_80085AF0) return;
    while (1) {
        timer = D_80085AF0->next;
        if (timer == D_80085AF0) {
            func_80068FF0(0);
            D_80103374 = 0;
            break;
        }
        count = func_80061B60();
        elapsed = count - D_80103374;
        D_80103374 = count;
        if (elapsed < timer->value) {
            timer->value -= elapsed;
            func_80062BA0(timer->value);
            return;
        } else {
            timer->prev->next = timer->next;
            timer->next->prev = timer->prev;
            timer->next = 0;
            timer->prev = 0;
            if (timer->queue != 0) {
                func_80062570(timer->queue, timer->message, 0);
            }
            if (timer->interval != 0) {
                timer->value = timer->interval;
                func_80062C00(timer);
            }
        }
    }
}
""",
    "func_80062BA0": """
extern unsigned int D_80103374;
extern unsigned int func_80061B60(void);
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068FF0(unsigned int count);
void func_80062BA0(unsigned long long time) {
    unsigned long long newTime;
    unsigned int saved;
    saved = func_80061D00();
    D_80103374 = func_80061B60();
    newTime = D_80103374 + time;
    func_80068FF0(newTime);
    func_80061D20(saved);
}
""",
    "func_80062C00": """
typedef struct SemanticInsertTimer SemanticInsertTimer;
struct SemanticInsertTimer {
    SemanticInsertTimer *next;
    SemanticInsertTimer *prev;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
};
extern SemanticInsertTimer *D_80085AF0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
unsigned long long func_80062C00(SemanticInsertTimer *timer) {
    SemanticInsertTimer *position;
    unsigned long long time;
    unsigned int saved;
    saved = func_80061D00();
    for (position = D_80085AF0->next, time = timer->value;
         position != D_80085AF0 && time > position->value;
         time -= position->value, position = position->next) {
    }
    timer->value = time;
    if (position != D_80085AF0) position->value -= time;
    timer->next = position;
    timer->prev = position->prev;
    position->prev->next = timer;
    position->prev = timer;
    func_80061D20(saved);
    return time;
}
__asm__("nop; nop");
""",
    "func_800622B0": """
typedef struct SemanticMesgThread SemanticMesgThread;
typedef struct {
    SemanticMesgThread *mtqueue;
    SemanticMesgThread *fullqueue;
    int validCount;
    int first;
    int msgCount;
    void **msg;
} SemanticMesgQueue;
struct SemanticMesgThread {
    SemanticMesgThread *next;
    int priority;
    SemanticMesgThread **queue;
    SemanticMesgThread *tlnext;
    unsigned short state;
};
extern SemanticMesgThread *D_80085AE0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068C34(SemanticMesgThread **queue);
extern SemanticMesgThread *func_80068D84(SemanticMesgThread **queue);
extern void func_800628B0(SemanticMesgThread *thread);
int func_800622B0(SemanticMesgQueue *queue, void *message, int flag) {
    register unsigned int saved = func_80061D00();
    while (queue->validCount >= queue->msgCount) {
        if (flag == 1) {
            D_80085AE0->state = 8;
            func_80068C34(&queue->fullqueue);
        } else {
            func_80061D20(saved);
            return -1;
        }
    }
    queue->first = (queue->first + queue->msgCount - 1) % queue->msgCount;
    queue->msg[queue->first] = message;
    queue->validCount++;
    if (queue->mtqueue->next != 0) {
        func_800628B0(func_80068D84(&queue->mtqueue));
    }
    func_80061D20(saved);
    return 0;
}
__asm__("nop; nop; nop");
""",
    "func_800623F0": """
typedef struct SemanticMesgThread SemanticMesgThread;
typedef struct {
    SemanticMesgThread *mtqueue;
    SemanticMesgThread *fullqueue;
    int validCount;
    int first;
    int msgCount;
    void **msg;
} SemanticMesgQueue;
struct SemanticMesgThread {
    SemanticMesgThread *next;
    int priority;
    SemanticMesgThread **queue;
    SemanticMesgThread *tlnext;
    unsigned short state;
};
extern SemanticMesgThread *D_80085AE0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068C34(SemanticMesgThread **queue);
extern SemanticMesgThread *func_80068D84(SemanticMesgThread **queue);
extern void func_800628B0(SemanticMesgThread *thread);
int func_800623F0(SemanticMesgQueue *queue, void **message, int flags) {
    register unsigned int saved;
    saved = func_80061D00();
    while (queue->validCount == 0) {
        if (flags == 0) {
            func_80061D20(saved);
            return -1;
        }
        D_80085AE0->state = 8;
        func_80068C34(&queue->mtqueue);
    }
    if (message != 0) {
        *message = queue->msg[queue->first];
    }
    queue->first = (queue->first + 1) % queue->msgCount;
    queue->validCount--;
    if (queue->fullqueue->next != 0) {
        func_800628B0(func_80068D84(&queue->fullqueue));
    }
    func_80061D20(saved);
    return 0;
}
__asm__("nop; nop; nop");
""",
    "func_80062570": """
typedef struct SemanticMesgThread SemanticMesgThread;
typedef struct {
    SemanticMesgThread *mtqueue;
    SemanticMesgThread *fullqueue;
    int validCount;
    int first;
    int msgCount;
    void **msg;
} SemanticMesgQueue;
struct SemanticMesgThread {
    SemanticMesgThread *next;
    int priority;
    SemanticMesgThread **queue;
    SemanticMesgThread *tlnext;
    unsigned short state;
};
extern SemanticMesgThread *D_80085AE0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068C34(SemanticMesgThread **queue);
extern SemanticMesgThread *func_80068D84(SemanticMesgThread **queue);
extern void func_800628B0(SemanticMesgThread *thread);
int func_80062570(SemanticMesgQueue *queue, void *message, int flags) {
    register unsigned int saved;
    register int last;
    saved = func_80061D00();
    while (queue->validCount >= queue->msgCount) {
        if (flags == 1) {
            D_80085AE0->state = 8;
            func_80068C34(&queue->fullqueue);
        } else {
            func_80061D20(saved);
            return -1;
        }
    }
    last = (queue->first + queue->validCount) % queue->msgCount;
    queue->msg[last] = message;
    queue->validCount++;
    if (queue->mtqueue->next != 0) {
        func_800628B0(func_80068D84(&queue->mtqueue));
    }
    func_80061D20(saved);
    return 0;
}
""",
    "func_800628B0": """
typedef struct SemanticStartThread SemanticStartThread;
struct SemanticStartThread {
    SemanticStartThread *next;
    int priority;
    SemanticStartThread **queue;
    SemanticStartThread *tlnext;
    unsigned short state;
};
extern SemanticStartThread *D_80085AD8;
extern SemanticStartThread *D_80085AE0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068C34(SemanticStartThread **queue);
extern void func_80068D3C(SemanticStartThread **queue, SemanticStartThread *thread);
extern SemanticStartThread *func_80068D84(SemanticStartThread **queue);
extern void func_80068D94(void);
void func_800628B0(SemanticStartThread *thread) {
    register unsigned int saved = func_80061D00();
    switch (thread->state) {
    case 8:
        thread->state = 2;
        func_80068D3C(&D_80085AD8, thread);
        break;
    case 1:
        if (thread->queue == 0 || thread->queue == &D_80085AD8) {
            thread->state = 2;
            func_80068D3C(&D_80085AD8, thread);
        } else {
            thread->state = 8;
            func_80068D3C(thread->queue, thread);
            func_80068D3C(&D_80085AD8, func_80068D84(thread->queue));
        }
        break;
    }
    if (D_80085AE0 == 0) {
        func_80068D94();
    } else if (D_80085AE0->priority < D_80085AD8->priority) {
        D_80085AE0->state = 2;
        func_80068C34(&D_80085AD8);
    }
    func_80061D20(saved);
}
__asm__("nop; nop");
""",
    "func_80066EB0": """
unsigned short func_80066EB0(unsigned char *data, int count) {
    int i;
    unsigned int sum = 0;
    unsigned char *current = data;
    for (i = 0; i < count; i++) {
        sum += *current++;
        sum &= 0xffff;
    }
    return sum;
}
""",
    "func_80066490": """
extern char D_80087F30;
extern char D_80087F34;
extern int func_80069150(void);
extern void func_80062DC0(void *file, void *line, int error);
extern void func_80061E40(void *address, int size);
extern void func_80061BD0(void *address, int size);
extern unsigned int func_80062D10(void *address);
int func_80066490(int direction, void *dram_address) {
    if ((unsigned int)dram_address & 3) {
        func_80062DC0(&D_80087F30, &D_80087F34, 0x37);
    }
    if (func_80069150()) return -1;
    if (direction == 1) func_80061E40(dram_address, 64);
    *(volatile unsigned int *)0xA4800000 = func_80062D10(dram_address);
    if (direction == 0) {
        *(volatile unsigned int *)0xA4800004 = 0x1FC007C0;
    } else {
        *(volatile unsigned int *)0xA4800010 = 0x1FC007C0;
    }
    if (direction == 0) func_80061BD0(dram_address, 64);
    return 0;
}
__asm__("nop; nop");
""",
    "func_80066640": """
unsigned char func_80066640(unsigned short address) {
    unsigned char value;
    unsigned char mask;
    int i;
    value = 0;
    for (i = 0; i < 16; i++) {
        if (value & 0x10) mask = 0x15;
        else mask = 0;
        value <<= 1;
        value |= (unsigned char)((address & 0x400) ? 1 : 0);
        address <<= 1;
        value ^= mask;
    }
    return value & 0x1f;
}
""",
    "func_80066688": """
unsigned char func_80066688(unsigned char *data) {
    unsigned char value;
    unsigned char mask;
    int i;
    int bit;
    value = 0;
    for (i = 0; i <= 32; i++, data++) {
        for (bit = 7; bit >= 0; bit--) {
            if (value & 0x80) mask = 0x85;
            else mask = 0;
            value <<= 1;
            if (i == 32) value &= -1;
            else value |= ((*data & (1 << bit)) ? 1 : 0);
            value ^= mask;
        }
    }
    return value;
}
__asm__("nop");
""",
    "func_80066924": """
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char datacrc;
} SemanticRamPacket;
typedef struct {
    unsigned int ram[15];
    unsigned int status;
} SemanticPifRam;
extern SemanticPifRam D_8012C2E8;
extern unsigned char func_80066640(unsigned short address);
void func_80066924(int channel, unsigned short address) {
    unsigned char *ptr;
    SemanticRamPacket packet;
    int i;
    ptr = (unsigned char *)D_8012C2E8.ram;
    for (i = 15; i >= 0; i--) ((unsigned int *)&D_8012C2E8)[i] = 0;
    D_8012C2E8.status = 1;
    packet.dummy = 0xff;
    packet.txsize = 3;
    packet.rxsize = 0x21;
    packet.command = 2;
    packet.address = (address << 5) | func_80066640(address);
    packet.datacrc = 0xff;
    for (i = 0; i < 32; i++) packet.data[i] = 0xff;
    if (channel != 0) {
        for (i = 0; i < channel; i++) *ptr++ = 0;
    }
    *(SemanticRamPacket *)ptr = packet;
    ptr += sizeof(SemanticRamPacket);
    ptr[0] = 0xfe;
}
__asm__("nop");
""",
    "func_800666F0": """
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char datacrc;
} SemanticRamReadPacket;
extern unsigned char D_8012C2E8[64];
extern unsigned char D_80102110;
extern void func_800665A4(void);
extern void func_80066610(void);
extern void func_80066924(int channel, unsigned short address);
extern int func_80066490(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
extern unsigned char func_80066688(unsigned char *data);
extern int func_800601B0(void *queue, int channel);
int func_800666F0(void *queue, int channel, unsigned short address,
                  unsigned char *buffer) {
    int result;
    int i;
    unsigned char *ptr;
    SemanticRamReadPacket packet;
    int retry;
    result = 0;
    ptr = D_8012C2E8;
    retry = 2;
    func_800665A4();
    D_80102110 = 2;
    func_80066924(channel, address);
    result = func_80066490(1, D_8012C2E8);
    func_800623F0(queue, 0, 1);
    do {
        result = func_80066490(0, D_8012C2E8);
        func_800623F0(queue, 0, 1);
        ptr = D_8012C2E8;
        if (channel != 0) {
            for (i = 0; i < channel; i++) ptr++;
        }
        packet = *(SemanticRamReadPacket *)ptr;
        result = (packet.rxsize & 0xc0) >> 4;
        if (result == 0) {
            unsigned char crc = func_80066688(packet.data);
            if (crc != packet.datacrc) {
                result = func_800601B0(queue, channel);
                if (result != 0) {
                    func_80066610();
                    return result;
                }
                result = 4;
            } else {
                for (i = 0; i < 32; i++) *buffer++ = packet.data[i];
            }
        } else {
            result = 1;
        }
        if (result != 4) break;
    } while (retry-- >= 0);
    func_80066610();
    return result;
}
""",
    "func_80066AD0": """
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char datacrc;
} SemanticRamWritePacket;
extern unsigned char D_8012C2E8[64];
extern unsigned char D_80102110;
extern void func_800665A4(void);
extern void func_80066610(void);
extern void func_80066CF0(int channel, unsigned short address,
                         unsigned char *buffer);
extern int func_80066490(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
extern unsigned char func_80066688(unsigned char *data);
extern int func_800601B0(void *queue, int channel);
int func_80066AD0(void *queue, int channel, unsigned short address,
                  unsigned char *buffer, int force) {
    int result;
    int i;
    unsigned char *ptr;
    SemanticRamWritePacket packet;
    int retry;
    result = 0;
    ptr = D_8012C2E8;
    retry = 2;
    if (force != 1 && address < 7 && address != 0) return 0;
    func_800665A4();
    D_80102110 = 3;
    func_80066CF0(channel, address, buffer);
    result = func_80066490(1, D_8012C2E8);
    func_800623F0(queue, 0, 1);
    do {
        result = func_80066490(0, D_8012C2E8);
        func_800623F0(queue, 0, 1);
        ptr = D_8012C2E8;
        if (channel != 0) {
            for (i = 0; i < channel; i++) ptr++;
        }
        packet = *(SemanticRamWritePacket *)ptr;
        result = (packet.rxsize & 0xc0) >> 4;
        if (result == 0) {
            if (func_80066688(buffer) != packet.datacrc) {
                result = func_800601B0(queue, channel);
                if (result != 0) {
                    func_80066610();
                    return result;
                }
                result = 4;
            }
        } else {
            result = 1;
        }
        if (result != 4) break;
    } while (retry-- >= 0);
    func_80066610();
    return result;
}
""",
    "func_80066CF0": """
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char datacrc;
} SemanticWritePacket;
typedef struct {
    unsigned int ram[15];
    unsigned int status;
} SemanticWritePifRam;
extern SemanticWritePifRam D_8012C2E8;
extern unsigned char func_80066640(unsigned short address);
void func_80066CF0(int channel, unsigned short address, unsigned char *buffer) {
    unsigned char *ptr;
    SemanticWritePacket packet;
    int i;
    ptr = (unsigned char *)D_8012C2E8.ram;
    for (i = 15; i >= 0; i--) ((unsigned int *)&D_8012C2E8)[i] = 0;
    D_8012C2E8.status = 1;
    packet.dummy = 0xff;
    packet.txsize = 0x23;
    packet.rxsize = 1;
    packet.command = 3;
    packet.address = (address << 5) | func_80066640(address);
    packet.datacrc = 0xff;
    for (i = 0; i < 32; i++) packet.data[i] = *buffer++;
    if (channel != 0) {
        for (i = 0; i < channel; i++) *ptr++ = 0;
    }
    *(SemanticWritePacket *)ptr = packet;
    ptr += sizeof(SemanticWritePacket);
    ptr[0] = 0xfe;
}
__asm__("nop; nop");
""",
    "func_80066EE8": """
int func_80066EE8(unsigned short *data, unsigned short *checksum,
                  unsigned short *inverted_checksum) {
    unsigned short value;
    unsigned int offset;
    value = 0;
    *inverted_checksum = 0;
    *checksum = *inverted_checksum;
    for (offset = 0; offset < 28; offset += 2) {
        value = *(unsigned short *)((unsigned char *)data + offset);
        *checksum += value;
        *inverted_checksum += ~value;
    }
    return 0;
}
""",
    "func_8006720C": """
typedef struct {
    int status;
    void *queue;
    register int channel __asm__("$4");
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticCheckPfs;
typedef struct {
    unsigned int repaired;
    unsigned int random;
    unsigned long long serial_mid;
    unsigned long long serial_low;
    unsigned short deviceid;
    unsigned char banks;
    unsigned char version;
    unsigned short checksum;
    unsigned short inverted_checksum;
} SemanticCheckPackId;
extern int func_800678EC(SemanticCheckPfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
static __inline int semantic_check_id_checksum(unsigned short *data,
                                      unsigned short *checksum,
                                      unsigned short *inverted_checksum) {
    unsigned short value;
    unsigned int offset;
    value = 0;
    *inverted_checksum = 0;
    *checksum = *inverted_checksum;
    for (offset = 0; offset < 28; offset += 2) {
        value = *(unsigned short *)((unsigned char *)data + offset);
        *checksum += value;
        *inverted_checksum += ~value;
    }
    return 0;
}
int func_8006720C(SemanticCheckPfs *pfs, SemanticCheckPackId *pack_id) {
    unsigned short index[4];
    int result;
    unsigned short sum;
    unsigned short inverted_sum;
    int i;
    int j;
    result = 0;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    index[0] = 1;
    index[1] = 3;
    index[2] = 4;
    index[3] = 6;
    for (i = 1; i < 4; i++) {
        result = func_800666F0(pfs->queue, pfs->channel, index[i],
                               (unsigned char *)pack_id);
        if (result != 0) return result;
        semantic_check_id_checksum((unsigned short *)pack_id, &sum,
                                   &inverted_sum);
        if (pack_id->checksum == sum &&
            pack_id->inverted_checksum == inverted_sum) break;
    }
    if (i == 4) return 10;
    for (j = 0; j < 4; j++) {
        if (j != i) {
            result = func_80066AD0(pfs->queue, pfs->channel, index[j],
                                   (unsigned char *)pack_id, 1);
            if (result != 0) return result;
        }
    }
    return 0;
}
""",
    "func_80066F2C": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticRepairPfs;
typedef struct {
    unsigned int repaired;
    unsigned int random;
    unsigned long long serial_mid;
    unsigned long long serial_low;
    unsigned short deviceid;
    unsigned char banks;
    unsigned char version;
    unsigned short checksum;
    unsigned short inverted_checksum;
} SemanticRepairPackId;
extern int func_800678EC(SemanticRepairPfs *pfs);
extern unsigned int func_80061B60(void);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
static __inline int semantic_repair_id_checksum(
    unsigned short *data, unsigned short *checksum,
    unsigned short *inverted_checksum
) {
    unsigned short value;
    unsigned int offset;
    value = 0;
    *inverted_checksum = 0;
    *checksum = *inverted_checksum;
    for (offset = 0; offset < 28; offset += 2) {
        value = *(unsigned short *)((unsigned char *)data + offset);
        *checksum += value;
        *inverted_checksum += ~value;
    }
    return 0;
}
int func_80066F2C(SemanticRepairPfs *pfs, SemanticRepairPackId *bad_id,
                  SemanticRepairPackId *new_id) {
    int result;
    unsigned char temp[32];
    unsigned char comparison[32];
    unsigned char mask;
    int i;
    int j;
    unsigned short index[4];
    result = 0;
    mask = 0;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    new_id->repaired = -1;
    new_id->random = func_80061B60();
    new_id->serial_mid = bad_id->serial_mid;
    new_id->serial_low = bad_id->serial_low;
    for (j = 0; j < 62;) {
        pfs->activebank = j;
        result = func_800678EC(pfs);
        if (result != 0) return result;
        result = func_800666F0(pfs->queue, pfs->channel, 0, temp);
        if (result != 0) return result;
        temp[0] = j | 0x80;
        for (i = 1; i < 32; i++) temp[i] = ~temp[i];
        result = func_80066AD0(pfs->queue, pfs->channel, 0, temp, 0);
        if (result != 0) return result;
        result = func_800666F0(pfs->queue, pfs->channel, 0, comparison);
        if (result != 0) return result;
        for (i = 0; i < 32; i++) {
            if (comparison[i] != temp[i]) break;
        }
        if (i != 32) break;
        if (j > 0) {
            pfs->activebank = 0;
            result = func_800678EC(pfs);
            if (result != 0) return result;
            result = func_800666F0(pfs->queue, pfs->channel, 0, temp);
            if (result != 0) return result;
            if (temp[0] != 0x80) break;
        }
        j++;
    }
    pfs->activebank = 0;
    result = func_800678EC(pfs);
    if (result != 0) return result;
    if (j > 0) mask = 1;
    else mask = 0;
    new_id->deviceid = (bad_id->deviceid & (unsigned short)~1) | mask;
    new_id->banks = j;
    new_id->version = bad_id->version;
    semantic_repair_id_checksum((unsigned short *)new_id, &new_id->checksum,
                                &new_id->inverted_checksum);
    index[0] = 1;
    index[1] = 3;
    index[2] = 4;
    index[3] = 6;
    for (i = 0; i < 4; i++) {
        result = func_80066AD0(pfs->queue, pfs->channel, index[i],
                               (unsigned char *)new_id, 1);
        if (result != 0) return result;
    }
    result = func_800666F0(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) return result;
    for (i = 0; i < 32; i++) {
        if (temp[i] != ((unsigned char *)new_id)[i]) return 10;
    }
    return 0;
}
""",
    "func_800678EC": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticSelectPfs;
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
int func_800678EC(SemanticSelectPfs *pfs) {
    unsigned char temp[32];
    int i;
    int result;
    result = 0;
    for (i = 0; i < 32; i++) temp[i] = pfs->activebank;
    result = func_80066AD0(pfs->queue, pfs->channel, 1024, temp, 0);
    return result;
}
__asm__("nop; nop");
""",
    "func_800681CC": """
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned char typeh;
    unsigned char typel;
    unsigned char status;
    unsigned char dummy1;
} SemanticRequestPacket;
typedef struct {
    unsigned int ram[15];
    unsigned int status;
} SemanticRequestPifRam;
extern SemanticRequestPifRam D_8012C2E8;
extern unsigned char D_80102110;
extern unsigned char D_800970E4;
void func_800681CC(unsigned char command) {
    unsigned char *ptr;
    unsigned int *pif_status;
    SemanticRequestPacket packet;
    int i;
    D_80102110 = command;
    for (i = 15; i >= 0; i--) ((unsigned int *)&D_8012C2E8)[i] = 0;
    pif_status = &D_8012C2E8.status;
    ptr = (unsigned char *)pif_status - 60;
    *pif_status = 1;
    packet.dummy = 0xff;
    packet.txsize = 1;
    packet.rxsize = 3;
    packet.command = command;
    packet.typeh = 0xff;
    packet.typel = 0xff;
    packet.status = 0xff;
    packet.dummy1 = 0xff;
    for (i = 0; i < D_800970E4; i++) {
        *(SemanticRequestPacket *)ptr = packet;
        ptr += sizeof(SemanticRequestPacket);
    }
    *ptr = 0xfe;
}
__asm__("nop");
""",
    "func_80067370": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticGetIdPfs;
typedef struct {
    unsigned int repaired;
    unsigned int random;
    unsigned long long serial_mid;
    unsigned long long serial_low;
    unsigned short deviceid;
    unsigned char banks;
    unsigned char version;
    unsigned short checksum;
    unsigned short inverted_checksum;
} SemanticGetPackId;
extern int func_800678EC(SemanticGetIdPfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_8006720C(SemanticGetIdPfs *pfs, SemanticGetPackId *id);
extern int func_80066F2C(SemanticGetIdPfs *pfs, SemanticGetPackId *bad_id,
                        SemanticGetPackId *new_id);
static __inline int semantic_get_id_checksum(
    unsigned short *data, unsigned short *checksum,
    unsigned short *inverted_checksum
) {
    unsigned short value;
    unsigned int offset;
    value = 0;
    *inverted_checksum = 0;
    *checksum = *inverted_checksum;
    for (offset = 0; offset < 28; offset += 2) {
        value = *(unsigned short *)((unsigned char *)data + offset);
        *checksum += value;
        *inverted_checksum += ~value;
    }
    return 0;
}
int func_80067370(SemanticGetIdPfs *pfs) {
    int i;
    unsigned short sum;
    unsigned short inverted_sum;
    unsigned char temp[32];
    SemanticGetPackId new_id;
    int result;
    SemanticGetPackId *id;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    result = func_800666F0(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) return result;
    semantic_get_id_checksum((unsigned short *)temp, &sum, &inverted_sum);
    id = (SemanticGetPackId *)temp;
    if (id->checksum != sum || id->inverted_checksum != inverted_sum) {
        result = func_8006720C(pfs, id);
        if (result == 10) {
            result = func_80066F2C(pfs, id, &new_id);
            if (result != 0) return result;
            id = &new_id;
        } else if (result != 0) {
            return result;
        }
    }
    if ((id->deviceid & 1) == 0) {
        result = func_80066F2C(pfs, id, &new_id);
        if (result != 0) return result;
        id = &new_id;
        if ((id->deviceid & 1) == 0) return 11;
    }
    for (i = 0; i < 32; i++) pfs->id[i] = ((unsigned char *)id)[i];
    pfs->version = id->version;
    pfs->banks = id->banks;
    pfs->inode_start_page = pfs->banks * 2 + 3;
    pfs->dir_size = 16;
    pfs->inode_table = 8;
    pfs->minode_table = (pfs->banks + 1) * 8;
    pfs->dir_table = pfs->minode_table + pfs->banks * 8;
    result = func_800666F0(pfs->queue, pfs->channel, 7, pfs->label);
    if (result != 0) return result;
    return 0;
}
""",
    "func_80067550": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticCheckIdPfs;
extern int func_800678EC(SemanticCheckIdPfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
int func_80067550(SemanticCheckIdPfs *pfs) {
    int i;
    unsigned char temp[32];
    int result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    result = func_800666F0(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) {
        if (result != 2) return result;
        result = func_800666F0(pfs->queue, pfs->channel, 1, temp);
        if (result != 0) return result;
    }
    for (i = 0; i < 32; i++) {
        if (pfs->id[i] != temp[i]) return 2;
    }
    return 0;
}
""",
    "func_80067614": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticInodePfs;
typedef struct { unsigned short page[128]; } SemanticInode;
extern int func_800678EC(SemanticInodePfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
static __inline unsigned short semantic_inode_sum(unsigned char *data,
                                                   int count) {
    int i;
    unsigned int sum;
    unsigned char *current;
    sum = 0;
    current = data;
    for (i = 0; i < count; i++) {
        sum += *current++;
        sum &= 0xffff;
    }
    return sum;
}
int func_80067614(SemanticInodePfs *pfs, SemanticInode *inode,
                  unsigned char flag, unsigned char bank) {
    unsigned char sum;
    int i;
    int result;
    register int offset __asm__("$3");
    unsigned char *address;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    if (bank > 0) offset = 1;
    else offset = pfs->inode_start_page;
    if (flag == 1) {
        ((unsigned char *)inode)[1] = semantic_inode_sum(
            (unsigned char *)&inode->page[offset], (128 - offset) * 2);
    }
    for (i = 0; i < 8; i++) {
        address = (unsigned char *)inode->page + i * 32;
        if (flag == 1) {
            result = func_80066AD0(pfs->queue, pfs->channel,
                pfs->inode_table + bank * 8 + i, address, 0);
            result = func_80066AD0(pfs->queue, pfs->channel,
                pfs->minode_table + bank * 8 + i, address, 0);
        } else {
            result = func_800666F0(pfs->queue, pfs->channel,
                pfs->inode_table + bank * 8 + i, address);
        }
        if (result != 0) return result;
    }
    if (flag == 0) {
        sum = semantic_inode_sum((unsigned char *)&inode->page[offset],
                                 (128 - offset) * 2);
        if (sum != ((unsigned char *)inode)[1]) {
            for (i = 0; i < 8; i++) {
                address = (unsigned char *)inode->page + i * 32;
                result = func_800666F0(pfs->queue, pfs->channel,
                    pfs->minode_table + bank * 8 + i, address);
            }
            if (sum != ((unsigned char *)inode)[1]) return 3;
            for (i = 0; i < 8; i++) {
                address = (unsigned char *)inode->page + i * 32;
                result = func_80066AD0(pfs->queue, pfs->channel,
                    pfs->inode_table + bank * 8 + i, address, 0);
            }
        } else {
            for (i = 0; i < 8; i++) {
                address = (unsigned char *)inode->page + i * 32;
                result = func_80066AD0(pfs->queue, pfs->channel,
                    pfs->minode_table + bank * 8 + i, address, 0);
            }
        }
    }
    return 0;
}
""",
    "func_80068050": """
typedef struct {
    unsigned short type;
    unsigned char status;
    unsigned char error;
} SemanticPlugStatus;
typedef struct SemanticMesgQueue SemanticMesgQueue;
typedef struct {
    unsigned long ramarray[15];
    unsigned long pifstatus;
} SemanticPifRam;
typedef struct {
    SemanticPlugStatus data[4];
    void *message;
    unsigned char bitpattern;
    unsigned char reserve[19];
} SemanticPlugLocals;
extern SemanticPifRam D_8012C2E8;
extern unsigned char D_800970E4;
extern void func_800665A4(void);
extern void func_80066610(void);
extern void func_800681CC(unsigned char command);
extern void func_80068290(unsigned char *pattern, SemanticPlugStatus *data);
extern long func_80066490(long direction, void *address);
extern long func_800623F0(SemanticMesgQueue *queue, void **message, long flags);
long func_80068050(SemanticMesgQueue *queue, unsigned char *pattern) {
    register SemanticMesgQueue *queue_value __asm__("$18");
    register unsigned char *pattern_value __asm__("$23");
    register long result __asm__("$22");
    register SemanticPifRam *pif_value __asm__("$20");
    register SemanticPlugStatus *data_base __asm__("$21");
    register void **message_ptr __asm__("$17");
    SemanticPlugLocals locals;
    register unsigned char bits __asm__("$19");
    register int crc_error_count __asm__("$16");
    __asm__ ("" : "=r"(queue_value) : "0"(queue));
    __asm__ ("" : "=r"(pattern_value) : "0"(pattern), "r"(queue_value));
    result = 0;
    __asm__ ("" : "=r"(bits) : "0"(0), "r"(pattern_value));
    __asm__ ("" : "=r"(crc_error_count) : "0"(3), "r"(bits));
    __asm__ volatile ("" : : "r"(crc_error_count));
    func_800665A4();
    pif_value = &D_8012C2E8;
    message_ptr = &locals.message;
    data_base = locals.data;
    while (1) {
        __asm__ volatile ("L8006809C_semantic:");
        func_800681CC(0);
        result = func_80066490(1, pif_value);
        func_800623F0(queue_value, message_ptr, 1);
        result = func_80066490(0, pif_value);
        func_800623F0(queue_value, message_ptr, 1);
        __asm__ volatile (
            ".set noreorder\n"
            "addiu $4,$sp,0x24\n"
            "jal func_80068290\n"
            "addiu $5,$sp,0x10\n"
            ".set reorder"
            : : : "$4", "$5", "$31", "memory"
        );
        __asm__ volatile (
            ".set noreorder\n"
            "lui $2,%%hi(D_800970E4)\n"
            "lbu $2,%%lo(D_800970E4)($2)\n"
            "blez $2,3f\n"
            "move $4,$0\n"
            "move $5,$2\n"
            "move $3,%3\n"
            "1:\n"
            "lbu $2,2($3)\n"
            "andi $2,$2,4\n"
            "bnezl $2,2f\n"
            "addiu $4,$4,1\n"
            "j 3f\n"
            "addiu %2,%2,-1\n"
            "2:\n"
            "slt $2,$4,$5\n"
            "bnez $2,1b\n"
            "addiu $3,$3,4\n"
            "3:\n"
            "lui $3,%%hi(D_800970E4)\n"
            "lbu $3,%%lo(D_800970E4)($3)\n"
            "xor $2,$4,$3\n"
            "sltu $2,$0,$2\n"
            "subu $2,$0,$2\n"
            "and %2,%2,$2\n"
            "bgtz %2,L8006809C_semantic\n"
            "nop\n"
            "beqz $3,5f\n"
            "move $4,$0\n"
            "li $6,1\n"
            "move $5,$3\n"
            "addiu $3,$sp,0x10\n"
            "4:\n"
            "lbu $2,3($3)\n"
            "bnezl $2,6f\n"
            "addiu $4,$4,1\n"
            "lbu $2,2($3)\n"
            "andi $2,$2,1\n"
            "beqzl $2,6f\n"
            "addiu $4,$4,1\n"
            "sllv $2,$6,$4\n"
            "or %0,%0,$2\n"
            "addiu $4,$4,1\n"
            "6:\n"
            "slt $2,$4,$5\n"
            "bnez $2,4b\n"
            "addiu $3,$3,4\n"
            "5:\n"
            ".set reorder"
            : "=r"(bits)
            : "0"(bits), "r"(crc_error_count), "r"(data_base)
            : "$2", "$3", "$4", "$5", "$6"
        );
        func_80066610();
        *pattern_value = bits;
        __asm__ volatile ("" : : "r"(result));
        return result;
    }
}
""",
    "func_80068290": """
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned char typeh;
    unsigned char typel;
    unsigned char status;
    unsigned char dummy1;
} SemanticInitPacket;
typedef struct {
    unsigned short type;
    unsigned char status;
    unsigned char error;
} SemanticContStatus;
extern unsigned char D_8012C2E8[64];
extern unsigned char D_800970E4;
void func_80068290(unsigned char *pattern, SemanticContStatus *data) {
    unsigned char *ptr;
    SemanticInitPacket packet;
    int i;
    unsigned char bits;
    bits = 0;
    ptr = D_8012C2E8;
    for (i = 0; i < D_800970E4;
         i++, ptr += sizeof(SemanticInitPacket), data++) {
        packet = *(SemanticInitPacket *)ptr;
        data->error = (packet.rxsize & 0xc0) >> 4;
        if (data->error == 0) {
            data->type = (packet.typel << 8) | packet.typeh;
            data->status = packet.status;
            bits |= 1 << i;
        }
    }
    *pattern = bits;
}
""",
    "func_80068350": """
extern char D_80087F40;
extern char D_80087F44;
extern void func_80062DC0(void *file, void *line, int error);
int func_80068350(unsigned int device_address, unsigned int *data) {
    unsigned int status;
    unsigned int address;
    if (data == 0) func_80062DC0(&D_80087F40, &D_80087F44, 0x3d);
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    address = *(unsigned int *)0x80000308 | device_address;
    *data = *(volatile unsigned int *)(address | 0xA0000000);
    return 0;
}
""",
    "func_800683F0": """
extern unsigned int func_80062D10(void *address);
int func_800683F0(int direction, unsigned int device_address,
                  void *dram_address, unsigned int size) {
    unsigned int status;
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    *(volatile unsigned int *)0xA4600000 = func_80062D10(dram_address);
    *(volatile unsigned int *)0xA4600004 =
        (*(unsigned int *)0x80000308 | device_address) & 0x1fffffff;
    switch (direction) {
    case 0:
        *(volatile unsigned int *)0xA460000c = size - 1;
        break;
    case 1:
        *(volatile unsigned int *)0xA4600008 = size - 1;
        break;
    default:
        return -1;
    }
    return 0;
}
""",
    "func_800684E0": """
typedef struct {
    unsigned char pad[12];
    unsigned int base_address;
} SemanticPiHandleRead;
extern char D_80087F50;
extern char D_80087F54;
extern void func_80062DC0(void *file, void *line, int error);
int func_800684E0(SemanticPiHandleRead *handle, unsigned int device_address,
                  unsigned int *data) {
    unsigned int status;
    unsigned int address;
    if (data == 0) func_80062DC0(&D_80087F50, &D_80087F54, 0x29);
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    address = handle->base_address | device_address;
    *data = *(volatile unsigned int *)(address | 0xA0000000);
    return 0;
}
""",
    "func_80068580": """
typedef struct {
    unsigned char pad[12];
    unsigned int base_address;
} SemanticPiHandleWrite;
int func_80068580(SemanticPiHandleWrite *handle, unsigned int device_address,
                  unsigned int data) {
    unsigned int status;
    unsigned int address;
    while ((status = *(volatile unsigned int *)0xA4600010) & 3) {}
    address = handle->base_address | device_address;
    *(volatile unsigned int *)(address | 0xA0000000) = data;
    return 0;
}
""",
    "func_800573BC": """
extern int D_8008B6B0[2];
void func_800573BC(int value) { D_8008B6B0[0] = value; D_8008B6B0[1] = value; }
""",
    "func_80040DC0": """
extern int D_8006EBD0;
extern int D_8006EBDC;
extern int D_8006EBD8;
extern int D_8006EBD4;
void func_80040DC0(void) { D_8006EBD0 = D_8006EBD4; D_8006EBD8 = D_8006EBDC; }
""",
    "func_800602B0": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticMotorPfs;
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char data_crc;
} SemanticMotorFormat;
extern unsigned char D_8012C2E8[64];
extern unsigned char D_8012C020[4][64];
extern unsigned char D_80102110;
extern void func_800665A4(void);
extern void func_80066610(void);
extern int func_80066490(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
int func_800602B0(SemanticMotorPfs *pfs) {
    int i;
    int result;
    unsigned char *pointer;
    SemanticMotorFormat response;
    pointer = D_8012C2E8;
    func_800665A4();
    D_80102110 = 3;
    func_80066490(1, D_8012C020[pfs->channel]);
    func_800623F0(pfs->queue, 0, 1);
    result = func_80066490(0, D_8012C2E8);
    func_800623F0(pfs->queue, 0, 1);
    pointer = D_8012C2E8;
    if (pfs->channel != 0) {
        for (i = 0; i < pfs->channel; i++) pointer++;
    }
    response = *(SemanticMotorFormat *)pointer;
    result = (response.rxsize & 0xc0) >> 4;
    if (result == 0 && response.data_crc != 0) result = 4;
    func_80066610();
    return result;
}
""",
    "func_80060440": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticMotorPfs;
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char data_crc;
} SemanticMotorFormat;
extern unsigned char D_8012C2E8[64];
extern unsigned char D_80096188[4][64];
extern unsigned char D_80102110;
extern void func_800665A4(void);
extern void func_80066610(void);
extern int func_80066490(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
int func_80060440(SemanticMotorPfs *pfs) {
    int i;
    int result;
    unsigned char *pointer;
    SemanticMotorFormat response;
    pointer = D_8012C2E8;
    func_800665A4();
    D_80102110 = 3;
    func_80066490(1, D_80096188[pfs->channel]);
    func_800623F0(pfs->queue, 0, 1);
    result = func_80066490(0, D_8012C2E8);
    func_800623F0(pfs->queue, 0, 1);
    pointer = D_8012C2E8;
    if (pfs->channel != 0) {
        for (i = 0; i < pfs->channel; i++) pointer++;
    }
    response = *(SemanticMotorFormat *)pointer;
    result = (response.rxsize & 0xc0) >> 4;
    if (result == 0 && response.data_crc != 0xeb) result = 4;
    func_80066610();
    return result;
}
""",
    "func_800605D0": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticMotorInitPfs;
typedef struct {
    unsigned int ram[15];
    unsigned int status;
} SemanticMotorPifRam;
typedef struct {
    unsigned char dummy;
    unsigned char txsize;
    unsigned char rxsize;
    unsigned char command;
    unsigned short address;
    unsigned char data[32];
    unsigned char data_crc;
} SemanticMotorInitFormat;
extern unsigned char D_800962D8[32];
extern unsigned char D_80090498[32];
extern SemanticMotorPifRam D_80096188[4];
extern SemanticMotorPifRam D_8012C020[4];
extern unsigned char func_80066640(unsigned short address);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
static __inline void semantic_make_motor_data(
        int channel, unsigned short address, unsigned char *buffer,
        SemanticMotorPifRam *motor_data) {
    unsigned char *pointer;
    SemanticMotorInitFormat command;
    int i;
    pointer = (unsigned char *)motor_data->ram;
    for (i = 0; i < 15; i++) motor_data->ram[i] = 0;
    motor_data->status = 1;
    command.dummy = -1;
    command.txsize = 0x23;
    command.rxsize = 1;
    command.command = 3;
    command.address = (address << 5) | func_80066640(address);
    command.data_crc = -1;
    for (i = 0; i < 32; i++) command.data[i] = *buffer++;
    if (channel != 0) {
        for (i = 0; i < channel; i++) *pointer++ = 0;
    }
    *(SemanticMotorInitFormat *)pointer = command;
    pointer += sizeof(SemanticMotorInitFormat);
    pointer[0] = 0xfe;
}
int func_800605D0(void *queue, SemanticMotorInitPfs *pfs, int channel) {
    int i;
    int result;
    unsigned char temporary[32];
    pfs->queue = queue;
    pfs->channel = channel;
    pfs->status = 0;
    pfs->activebank = 128;
    for (i = 0; i < 32; i++) temporary[i] = 128;
    result = func_80066AD0(queue, channel, 1024, temporary, 0);
    if (result == 2)
        result = func_80066AD0(queue, channel, 1024, temporary, 0);
    if (result != 0) return result;
    result = func_800666F0(queue, channel, 1024, temporary);
    if (result == 2) result = 4;
    if (result != 0) return result;
    if (temporary[31] != 128) return 11;
    for (i = 0; i < 32; i++) {
        D_800962D8[i] = 1;
        D_80090498[i] = 0;
    }
    semantic_make_motor_data(channel, 1536, D_800962D8,
                             &D_80096188[channel]);
    semantic_make_motor_data(channel, 1536, D_80090498,
                             &D_8012C020[channel]);
    return 0;
}
""",
    "func_8005EAB0": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticAllocatePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticAllocatePage;
typedef struct { SemanticAllocatePage page[128]; } SemanticAllocateInode;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticAllocatePage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticAllocateDir;
extern int func_80067550(SemanticAllocatePfs *pfs);
extern int func_8005FBA0(SemanticAllocatePfs *pfs,
                        unsigned short company_code,
                        unsigned int game_code,
                        unsigned char *game_name,
                        unsigned char *ext_name, int *file_number);
extern int func_8005FD30(SemanticAllocatePfs *pfs, int *bytes_unused);
extern int func_80067614(SemanticAllocatePfs *pfs,
                        SemanticAllocateInode *inode,
                        unsigned char flag, unsigned char bank);
extern int func_8005EE40(SemanticAllocatePfs *pfs,
                        SemanticAllocateInode *inode,
                        int file_size_in_pages, int *first_page,
                        unsigned char bank, int *decleared, int *last_page);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
int func_8005EAB0(SemanticAllocatePfs *pfs, unsigned short company_code,
                  unsigned int game_code, unsigned char *game_name,
                  unsigned char *ext_name, int file_size_in_bytes,
                  int *file_number) {
    int start_page;
    int decleared;
    int last_page;
    int old_last_page;
    int j;
    int result;
    int file_size_in_pages;
    SemanticAllocateInode inode;
    SemanticAllocateInode backup_inode;
    SemanticAllocateDir directory;
    unsigned char bank;
    unsigned char old_bank;
    int first_time;
    int bytes_unused;
    SemanticAllocatePage first_page;
    old_last_page = 0;
    result = 0;
    old_bank = 0;
    first_time = 0;
    if (company_code == 0 || game_code == 0) return 5;
    file_size_in_pages = (file_size_in_bytes + 255) / 256;
    if ((pfs->status & 1) == 0) return 5;
    result = func_80067550(pfs);
    if (result == 2) return result;
    result = func_8005FBA0(pfs, company_code, game_code, game_name,
                           ext_name, file_number);
    if (result != 0) {
        if (result != 5) return result;
    }
    if (*file_number != -1) return 9;
    result = func_8005FD30(pfs, &bytes_unused);
    if (file_size_in_bytes > bytes_unused) return 7;
    if (file_size_in_pages != 0) {
        result = func_8005FBA0(pfs, 0, 0, 0, 0, file_number);
        if (result != 0) {
            if (result != 5) return result;
        }
        if (*file_number == -1) return 8;
        for (bank = 0; bank < pfs->banks; bank++) {
            result = func_80067614(pfs, &inode, 0, bank);
            if (result != 0) return result;
            result = func_8005EE40(pfs, &inode, file_size_in_pages,
                                   &start_page, bank, &decleared, &last_page);
            if (result != 0) return result;
            if (start_page != -1) {
                if (first_time == 0) {
                    first_page.fields.page = start_page;
                    first_page.fields.bank = bank;
                } else {
                    backup_inode.page[old_last_page].fields.bank = bank;
                    backup_inode.page[old_last_page].fields.page = start_page;
                    result = func_80067614(pfs, &backup_inode, 1, old_bank);
                    if (result != 0) return result;
                }
                for (j = 0; j < 128; j++)
                    backup_inode.page[j].value = inode.page[j].value;
                old_last_page = last_page;
                old_bank = bank;
                first_time++;
                if (file_size_in_pages > decleared)
                    file_size_in_pages -= decleared;
                else {
                    file_size_in_pages = 0;
                    break;
                }
            }
        }
        if (file_size_in_pages > 0 || start_page == -1) return 3;
        backup_inode.page[old_last_page].fields.bank = bank;
        backup_inode.page[old_last_page].fields.page = start_page;
        result = func_80067614(pfs, &backup_inode, 1, old_bank);
        if (result != 0) return result;
        directory.start_page = first_page;
        directory.company_code = company_code;
        directory.game_code = game_code;
        directory.data_sum = 0;
        for (j = 0; j < 16; j++) directory.game_name[j] = *game_name++;
        for (j = 0; j < 4; j++) directory.ext_name[j] = *ext_name++;
        result = func_80066AD0(pfs->queue, pfs->channel,
            pfs->dir_table + *file_number, (unsigned char *)&directory, 0);
        if (result != 0) return result;
        return result;
    }
    return 5;
}
""",
    "func_8005EE40": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticDeclarePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticDeclarePage;
typedef struct { SemanticDeclarePage page[128]; } SemanticDeclareInode;
extern int func_8005F00C(SemanticDeclarePfs *pfs, int page_number,
                        unsigned char *data, unsigned char bank);
int func_8005EE40(SemanticDeclarePfs *pfs, SemanticDeclareInode *inode,
                  int file_size_in_pages, int *first_page,
                  unsigned char bank, int *decleared, int *last_page) {
    int j;
    int start_page;
    int old_page;
    unsigned char data[32];
    int i;
    int result;
    int offset;
    result = 0;
    offset = 1;
    if (bank == 0) offset = pfs->inode_start_page;
    for (j = offset; j < 128; j++) {
        if (inode->page[j].value == 3) break;
    }
    if (j == 128) {
        *first_page = -1;
        return result;
    }
    for (i = 0; i < 32; i++) data[i] = 0;
    start_page = j;
    *decleared = 1;
    old_page = j++;
    while (file_size_in_pages > *decleared && j < 128) {
        if (inode->page[j].value == 3) {
            inode->page[old_page].fields.bank = bank;
            inode->page[old_page].fields.page = j;
            result = func_8005F00C(pfs, old_page, data, bank);
            if (result != 0) return result;
            old_page = j;
            (*decleared)++;
        }
        j++;
    }
    *first_page = start_page;
    if (j == 128) {
        if (file_size_in_pages > *decleared) {
            *last_page = old_page;
            return result;
        }
    }
    inode->page[old_page].value = 1;
    result = func_8005F00C(pfs, old_page, data, bank);
    *last_page = 0;
    return result;
}
""",
    "func_8005F540": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticReadWritePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticReadWritePage;
typedef struct { SemanticReadWritePage page[128]; } SemanticReadWriteInode;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticReadWritePage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticReadWriteDir;
extern int func_80067550(SemanticReadWritePfs *pfs);
extern int func_800678EC(SemanticReadWritePfs *pfs);
extern int func_80067614(SemanticReadWritePfs *pfs,
                        SemanticReadWriteInode *inode,
                        unsigned char flag, unsigned char bank);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
static __inline int semantic_get_next_page(SemanticReadWritePfs *pfs,
                                  unsigned char *bank,
                                  SemanticReadWriteInode *inode,
                                  SemanticReadWritePage *page) {
    int result;
    if (page->fields.bank != *bank) {
        *bank = page->fields.bank;
        result = func_80067614(pfs, inode, 0, *bank);
        if (result != 0) return result;
    }
    *page = inode->page[page->fields.page];
    if (page->value < pfs->inode_start_page ||
        page->fields.bank >= pfs->banks || page->fields.page <= 0 ||
        page->fields.page >= 128) {
        if (page->value == 1) return 5;
        return 3;
    }
    return 0;
}
int func_8005F540(SemanticReadWritePfs *pfs, int file_number,
                  unsigned char flag, int offset, int size_in_bytes,
                  unsigned char *data_buffer) {
    int result;
    SemanticReadWriteDir directory;
    SemanticReadWriteInode inode;
    SemanticReadWritePage current_page;
    int current_block;
    int size_in_blocks;
    unsigned char *buffer;
    unsigned char bank;
    unsigned short block_number;
    if (file_number >= pfs->dir_size || file_number < 0) return 5;
    if (size_in_bytes <= 0 || (size_in_bytes & 31) != 0) return 5;
    if (offset < 0 || (offset & 31) != 0) return 5;
    if ((pfs->status & 1) == 0) return 5;
    result = func_80067550(pfs);
    if (result == 2) return result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    result = func_800666F0(pfs->queue, pfs->channel,
        pfs->dir_table + file_number, (unsigned char *)&directory);
    if (result != 0) return result;
    if (directory.start_page.value < pfs->inode_start_page ||
        directory.start_page.fields.bank >= pfs->banks ||
        directory.start_page.fields.page <= 0 ||
        directory.start_page.fields.page >= 128) {
        if (directory.start_page.value == 1) return 5;
        return 3;
    }
    if (flag == 0 && (directory.status & 2) == 0) return 6;
    bank = -1;
    current_block = offset / 32;
    current_page = directory.start_page;
    while (current_block >= 8) {
        result = semantic_get_next_page(pfs, &bank, &inode, &current_page);
        if (result != 0) return result;
        current_block -= 8;
    }
    size_in_blocks = size_in_bytes / 32;
    buffer = data_buffer;
    while (size_in_blocks > 0) {
        if (current_block == 8) {
            result = semantic_get_next_page(pfs, &bank, &inode,
                                            &current_page);
            if (result != 0) return result;
            current_block = 0;
        }
        if (pfs->activebank != current_page.fields.bank) {
            pfs->activebank = current_page.fields.bank;
            result = func_800678EC(pfs);
            if (result != 0) return result;
        }
        block_number = current_page.fields.page * 8 + current_block;
        if (flag == 0)
            result = func_800666F0(pfs->queue, pfs->channel, block_number,
                                   buffer);
        else
            result = func_80066AD0(pfs->queue, pfs->channel, block_number,
                                   buffer, 0);
        if (result != 0) return result;
        buffer += 32;
        current_block++;
        size_in_blocks--;
    }
    if (flag == 1 && (directory.status & 2) == 0) {
        directory.status |= 2;
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
        result = func_80066AD0(pfs->queue, pfs->channel,
            pfs->dir_table + file_number, (unsigned char *)&directory, 0);
        if (result != 0) return result;
    }
    return 0;
}
""",
    "func_8005F00C": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticClearPfs;
extern int func_800678EC(SemanticClearPfs *pfs);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
int func_8005F00C(SemanticClearPfs *pfs, int page_number,
                  unsigned char *data, unsigned char bank) {
    int i;
    int result;
    result = 0;
    pfs->activebank = bank;
    result = func_800678EC(pfs);
    if (result != 0) return result;
    for (i = 0; i < 8; i++) {
        result = func_80066AD0(pfs->queue, pfs->channel,
            page_number * 8 + i, data, 0);
        if (result != 0) break;
    }
    pfs->activebank = 0;
    result = func_800678EC(pfs);
    return result;
}
""",
    "func_8005F464": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticBlockPfs;
extern int func_800678EC(SemanticBlockPfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern unsigned short func_80066EB0(unsigned char *data, int count);
int func_8005F464(SemanticBlockPfs *pfs, unsigned char page_number,
                  unsigned short *sum, unsigned char bank) {
    int i;
    int result;
    unsigned char data[32];
    result = 0;
    pfs->activebank = bank;
    result = func_800678EC(pfs);
    if (result != 0) return result;
    for (i = 0; i < 8; i++) {
        result = func_800666F0(pfs->queue, pfs->channel,
            page_number * 8 + i, data);
        if (result != 0) {
            pfs->activebank = 0;
            func_800678EC(pfs);
            return result;
        }
        *sum = *sum + func_80066EB0(data, sizeof(data));
    }
    pfs->activebank = 0;
    result = func_800678EC(pfs);
    return result;
}
__asm__("nop; nop; nop");
""",
    "func_8005FBA0": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticFindPfs;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    unsigned short start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticFindDir;
extern int func_80067550(SemanticFindPfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
int func_8005FBA0(SemanticFindPfs *pfs, unsigned short company_code,
                  unsigned int game_code, unsigned char *game_name,
                  unsigned char *ext_name, int *file_number) {
    int directory_index;
    int i;
    SemanticFindDir directory;
    int result;
    int failed;
    result = func_80067550(pfs);
    if (result == 2) return result;
    for (directory_index = 0; directory_index < pfs->dir_size;
         directory_index++) {
        result = func_800666F0(pfs->queue, pfs->channel,
            pfs->dir_table + directory_index, (unsigned char *)&directory);
        if (result != 0) return result;
        if (directory.company_code == company_code &&
            directory.game_code == game_code) {
            failed = 0;
            if (game_name != 0) {
                for (i = 0; i < 16; i++) {
                    if (directory.game_name[i] != game_name[i]) {
                        failed = 1;
                        break;
                    }
                }
            }
            if (ext_name != 0 && !failed) {
                for (i = 0; i < 4; i++) {
                    if (directory.ext_name[i] != ext_name[i]) {
                        failed = 1;
                        break;
                    }
                }
            }
            if (!failed) {
                *file_number = directory_index;
                return result;
            }
        }
    }
    *file_number = -1;
    return 5;
}
""",
    "func_8005FD30": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticFreePfs;
typedef struct { unsigned short page[128]; } SemanticFreeInode;
extern int func_80067550(SemanticFreePfs *pfs);
extern int func_80067614(SemanticFreePfs *pfs, SemanticFreeInode *inode,
                        unsigned char flag, unsigned char bank);
int func_8005FD30(SemanticFreePfs *pfs, int *bytes_unused) {
    int i;
    int pages;
    SemanticFreeInode inode;
    int result;
    unsigned char bank;
    int offset;
    pages = 0;
    if ((pfs->status & 1) == 0) return 5;
    result = func_80067550(pfs);
    if (result == 2) return result;
    for (bank = 0; bank < pfs->banks; bank++) {
        result = func_80067614(pfs, &inode, 0, bank);
        if (result != 0) return result;
        if (bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        for (i = offset; i < 128; i++) {
            if (inode.page[i] == 3) pages++;
        }
    }
    *bytes_unused = pages * 256;
    return 0;
}
""",
    "func_8005FFF0": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticRepairIdPfs;
typedef struct {
    unsigned int repaired;
    unsigned int random;
    unsigned long long serial_mid;
    unsigned long long serial_low;
    unsigned short deviceid;
    unsigned char banks;
    unsigned char version;
    unsigned short checksum;
    unsigned short inverted_checksum;
} SemanticRepairIdPack;
extern int func_800678EC(SemanticRepairIdPfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_80066EE8(unsigned short *data, unsigned short *checksum,
                        unsigned short *inverted_checksum);
extern int func_8006720C(SemanticRepairIdPfs *pfs,
                        SemanticRepairIdPack *id);
extern int func_80066F2C(SemanticRepairIdPfs *pfs,
                        SemanticRepairIdPack *bad_id,
                        SemanticRepairIdPack *new_id);
int func_8005FFF0(SemanticRepairIdPfs *pfs) {
    int i;
    unsigned short sum;
    unsigned short inverted_sum;
    unsigned char temp[32];
    SemanticRepairIdPack new_id;
    int result;
    SemanticRepairIdPack *id;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    result = func_800666F0(pfs->queue, pfs->channel, 1, temp);
    if (result != 0) return result;
    func_80066EE8((unsigned short *)temp, &sum, &inverted_sum);
    id = (SemanticRepairIdPack *)temp;
    if (id->checksum != sum || id->inverted_checksum != inverted_sum) {
        result = func_8006720C(pfs, id);
        if (result == 10) {
            result = func_80066F2C(pfs, id, &new_id);
            if (result != 0) return result;
            id = &new_id;
        } else if (result != 0) {
            return result;
        }
    }
    if ((id->deviceid & 1) == 0) {
        result = func_80066F2C(pfs, id, &new_id);
        if (result != 0) return result;
        id = &new_id;
        if ((id->deviceid & 1) == 0) return 11;
    }
    for (i = 0; i < 32; i++) pfs->id[i] = ((unsigned char *)id)[i];
    pfs->version = id->version;
    pfs->banks = id->banks;
    pfs->inode_start_page = pfs->banks * 2 + 3;
    pfs->dir_size = 16;
    pfs->inode_table = 8;
    pfs->minode_table = (pfs->banks + 1) * 8;
    pfs->dir_table = pfs->minode_table + pfs->banks * 8;
    result = func_800666F0(pfs->queue, pfs->channel, 7, pfs->label);
    if (result != 0) return result;
    return 0;
}
__asm__("nop; nop; nop");
""",
    "func_800601B0": """
typedef struct {
    unsigned short type;
    unsigned char status;
    unsigned char error;
} SemanticStatusData;
extern unsigned char D_8012C2E8[64];
extern void func_800681CC(unsigned char command);
extern void func_80068290(unsigned char *pattern, SemanticStatusData *data);
extern int func_80066490(int direction, void *address);
extern int func_800623F0(void *queue, void *message, int flags);
int func_800601B0(void *queue, int channel) {
    int result;
    void *message;
    SemanticStatusData data[4];
    unsigned char pattern;
    result = 0;
    func_800681CC(0);
    result = func_80066490(1, D_8012C2E8);
    func_800623F0(queue, &message, 1);
    result = func_80066490(0, D_8012C2E8);
    func_800623F0(queue, &message, 1);
    func_80068290(&pattern, data);
    if ((data[channel].status & 1) != 0 &&
        (data[channel].status & 2) != 0) return 2;
    if (data[channel].error != 0 ||
        (data[channel].status & 1) == 0) return 1;
    if ((data[channel].status & 4) != 0) return 4;
    return result;
}
__asm__("nop; nop; nop");
""",
    "func_8005FE40": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticInitPfs;
typedef struct {
    unsigned int repaired;
    unsigned int random;
    unsigned long long serial_mid;
    unsigned long long serial_low;
    unsigned short deviceid;
    unsigned char banks;
    unsigned char version;
    unsigned short checksum;
    unsigned short inverted_checksum;
} SemanticInitPackId;
extern void func_800665A4(void);
extern void func_80066610(void);
extern int func_800601B0(void *queue, int channel);
extern int func_800678EC(SemanticInitPfs *pfs);
extern int func_80066EE8(unsigned short *data, unsigned short *checksum,
                        unsigned short *inverted_checksum);
extern int func_8006720C(SemanticInitPfs *pfs, SemanticInitPackId *id);
extern int func_80066F2C(SemanticInitPfs *pfs, SemanticInitPackId *bad_id,
                        SemanticInitPackId *new_id);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_80067940(SemanticInitPfs *pfs);
int func_8005FE40(void *queue, SemanticInitPfs *pfs, int channel) {
    int i;
    int result;
    unsigned short sum;
    unsigned short inverted_sum;
    unsigned char temp[32];
    SemanticInitPackId *id;
    SemanticInitPackId new_id;
    result = 0;
    func_800665A4();
    result = func_800601B0(queue, channel);
    func_80066610();
    if (result != 0) return result;
    pfs->queue = queue;
    pfs->channel = channel;
    pfs->status = 0;
    pfs->activebank = 0;
    result = func_800678EC(pfs);
    if (result != 0) return result;
    func_80066EE8((unsigned short *)temp, &sum, &inverted_sum);
    id = (SemanticInitPackId *)temp;
    if (id->checksum != sum || id->inverted_checksum != inverted_sum) {
        result = func_8006720C(pfs, id);
        if (result != 0) return result;
    }
    if ((id->deviceid & 1) == 0) {
        result = func_80066F2C(pfs, id, &new_id);
        if (result != 0) return result;
        id = &new_id;
        if ((id->deviceid & 1) == 0) return 11;
    }
    for (i = 0; i < 32; i++) pfs->id[i] = ((unsigned char *)id)[i];
    pfs->version = id->version;
    pfs->banks = id->banks;
    pfs->inode_start_page = pfs->banks * 2 + 3;
    pfs->dir_size = 16;
    pfs->inode_table = 8;
    pfs->minode_table = (pfs->banks + 1) * 8;
    pfs->dir_table = pfs->minode_table + pfs->banks * 8;
    result = func_800666F0(pfs->queue, pfs->channel, 7, pfs->label);
    if (result != 0) return result;
    result = func_80067940(pfs);
    pfs->status |= 1;
    return result;
}
""",
    "func_80067D8C": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticCachePfs;
typedef union {
    struct { unsigned char bank; unsigned char page; } fields;
    unsigned short value;
} SemanticCachePage;
typedef struct { SemanticCachePage page[128]; } SemanticCacheInode;
typedef struct {
    SemanticCacheInode inode;
    unsigned char bank;
    unsigned char map[256];
} SemanticInodeCache;
extern int func_80067614(SemanticCachePfs *pfs, SemanticCacheInode *inode,
                        unsigned char flag, unsigned char bank);
int func_80067D8C(SemanticCachePfs *pfs, SemanticInodeCache *cache) {
    int i;
    int map_index;
    unsigned char bank;
    unsigned int current_bank;
    int offset;
    unsigned int bank_shift;
    unsigned int comparison_bank;
    SemanticCachePage target_page;
    SemanticCacheInode inode;
    int result;
    for (i = 0; i < 256; i++) cache->map[i] = 0;
    cache->bank = 0xff;
    for (bank = 0; bank < pfs->banks; bank++) {
        current_bank = bank;
        if (current_bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        result = func_80067614(pfs, &inode, 0, current_bank);
        if (result != 0 && result != 3) return result;
        i = offset;
        if (i < 128) {
            bank_shift = current_bank % 8;
            comparison_bank = current_bank;
            for (; i < 128; i++) {
                target_page = inode.page[i];
                if (target_page.value >= pfs->inode_start_page &&
                    target_page.fields.bank != comparison_bank) {
                    map_index = (target_page.fields.page / 4) +
                        ((target_page.fields.bank % 8) * 32);
                    cache->map[map_index] |= 1 << bank_shift;
                }
            }
        }
    }
    return 0;
}
""",
    "func_80067EE4": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticCorruptPfs;
typedef union {
    struct { unsigned char bank; unsigned char page; } fields;
    unsigned short value;
} SemanticInodeUnit;
typedef struct { SemanticInodeUnit page[128]; } SemanticCorruptInode;
typedef struct {
    SemanticCorruptInode inode;
    unsigned char bank;
    unsigned char map[256];
} SemanticCorruptCache;
extern int func_80067614(SemanticCorruptPfs *pfs,
                        SemanticCorruptInode *inode,
                        unsigned char flag, unsigned char bank);
int func_80067EE4(SemanticCorruptPfs *pfs, SemanticInodeUnit file_page,
                  SemanticCorruptCache *cache) {
    int i;
    int map_index;
    int hits;
    unsigned char bank;
    unsigned int current_bank;
    int offset;
    int result;
    hits = 0;
    result = 0;
    map_index = (file_page.fields.page / 4) +
        ((file_page.fields.bank % 8) * 32);
    for (bank = 0; bank < pfs->banks; bank++) {
        current_bank = bank;
        if (current_bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        if (current_bank == file_page.fields.bank ||
            (cache->map[map_index] & (1 << (current_bank % 8)))) {
            if (current_bank != cache->bank) {
                result = func_80067614(pfs, &cache->inode, 0, current_bank);
                if (result != 0 && result != 3) return result;
                cache->bank = bank;
            }
            for (i = offset; hits < 2 && i < 128; i++) {
                if (cache->inode.page[i].value == file_page.value) hits++;
            }
            if (hits > 1) return 2;
        }
    }
    return hits;
}
__asm__("nop");
""",
    "func_8005F960": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticStatePfs;
typedef struct { unsigned short page[128]; } SemanticStateInode;
typedef union {
    unsigned short value;
    struct {
        unsigned char bank;
        unsigned char page;
    } fields;
} SemanticStatePage;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticStatePage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticStateDir;
typedef struct {
    int file_size;
    unsigned int game_code;
    unsigned short company_code;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticFileState;
extern int func_80067550(SemanticStatePfs *pfs);
extern int func_800678EC(SemanticStatePfs *pfs);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_80067614(SemanticStatePfs *pfs, SemanticStateInode *inode,
                        unsigned char flag, unsigned char bank);
int func_8005F960(SemanticStatePfs *pfs, int file_number,
                  SemanticFileState *state) {
    int result;
    int pages;
    SemanticStateInode inode;
    SemanticStateDir directory;
    unsigned short next_page;
    int i;
    unsigned char bank;
    unsigned char start_page;
    if (file_number >= pfs->dir_size || file_number < 0) return 5;
    if ((pfs->status & 1) == 0) return 5;
    result = func_80067550(pfs);
    if (result == 2) return result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    result = func_800666F0(pfs->queue, pfs->channel,
        pfs->dir_table + file_number, (unsigned char *)&directory);
    if (result != 0) return result;
    if (directory.company_code == 0 || directory.game_code == 0) return 5;
    if (directory.start_page.value < pfs->inode_start_page) return 3;
    pages = 0;
    start_page = directory.start_page.fields.page;
    bank = directory.start_page.fields.bank;
    while (bank < pfs->banks) {
        result = func_80067614(pfs, &inode, 0, bank);
        if (result != 0) return result;
        next_page = inode.page[start_page];
        pages++;
        while (next_page >= pfs->inode_start_page) {
            pages++;
            next_page = inode.page[next_page & 0xff];
            if ((next_page >> 8) != bank) {
                bank = next_page >> 8;
                start_page = next_page & 0xff;
                break;
            }
        }
        if (next_page == 1) break;
    }
    if (next_page != 1) return 3;
    state->file_size = pages * 256;
    state->company_code = directory.company_code;
    state->game_code = directory.game_code;
    for (i = 0; i < 16; i++) state->game_name[i] = directory.game_name[i];
    for (i = 0; i < 4; i++) state->ext_name[i] = directory.ext_name[i];
    return 0;
}
__asm__("nop");
""",
    "func_8005F2CC": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticReleasePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticReleasePage;
typedef struct { SemanticReleasePage page[128]; } SemanticReleaseInode;
extern long func_8005F464(SemanticReleasePfs *pfs, unsigned char page_number,
                         unsigned short *sum, unsigned char bank);
long func_8005F2CC(SemanticReleasePfs *pfs, SemanticReleaseInode *inode,
                   unsigned char start_page, unsigned short *sum,
                   unsigned char bank, SemanticReleasePage *last_page,
                   int flag) {
    SemanticReleasePage next_page;
    SemanticReleasePage old_page;
    long result;
    unsigned int initial_page;
    register int offset __asm__("$3");
    result = 0;
    next_page = inode->page[start_page];
    initial_page = next_page.value;
    if (initial_page != 1) {
        if (next_page.fields.bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
    } else {
        if (bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
    }
    if (next_page.fields.page < offset && next_page.value != 1) return 3;
    __asm__ ("" : : "r"(initial_page));
    *last_page = next_page;
    if (flag == 1) inode->page[start_page].value = 3;
    result = func_8005F464(pfs, start_page, sum, bank);
    if (result != 0) return result;
    if (next_page.value == 1) return 0;
    while (next_page.value >= pfs->inode_start_page) {
        old_page = next_page;
        next_page = inode->page[next_page.fields.page];
        inode->page[old_page.fields.page].value = 3;
        result = func_8005F464(pfs, old_page.fields.page, sum, bank);
        if (result != 0) return result;
        if (next_page.fields.bank != bank) break;
    }
    if (next_page.value >= pfs->inode_start_page) {
        inode->page[next_page.fields.page].value = 3;
    }
    *last_page = next_page;
    return 0;
}
""",
    "func_8005F0A0": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticDeletePfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticDeletePage;
typedef struct { SemanticDeletePage page[128]; } SemanticDeleteInode;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticDeletePage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticDeleteDir;
extern int func_80067550(SemanticDeletePfs *pfs);
extern int func_800678EC(SemanticDeletePfs *pfs);
extern int func_8005FBA0(SemanticDeletePfs *pfs, unsigned short company_code,
                        unsigned int game_code, unsigned char *game_name,
                        unsigned char *ext_name, int *file_number);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_80067614(SemanticDeletePfs *pfs, SemanticDeleteInode *inode,
                        unsigned char flag, unsigned char bank);
extern int func_8005F2CC(SemanticDeletePfs *pfs, SemanticDeleteInode *inode,
                        unsigned char start_page, unsigned short *sum,
                        unsigned char bank, SemanticDeletePage *last_page,
                        int flag);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
int func_8005F0A0(SemanticDeletePfs *pfs, unsigned short company_code,
                  unsigned int game_code, unsigned char *game_name,
                  unsigned char *ext_name) {
    int file_number;
    int i;
    int result;
    SemanticDeleteInode inode;
    SemanticDeleteDir directory;
    unsigned short sum;
    SemanticDeletePage last_page;
    unsigned char start_page;
    unsigned char bank;
    sum = 0;
    if (company_code == 0 || game_code == 0) return 5;
    if ((pfs->status & 1) == 0) return 5;
    result = func_80067550(pfs);
    if (result == 2) return result;
    if (pfs->activebank != 0) {
        pfs->activebank = 0;
        result = func_800678EC(pfs);
        if (result != 0) return result;
    }
    result = func_8005FBA0(pfs, company_code, game_code, game_name,
                           ext_name, &file_number);
    if (result != 0) return result;
    if (file_number == -1) return 5;
    result = func_800666F0(pfs->queue, pfs->channel,
        pfs->dir_table + file_number, (unsigned char *)&directory);
    if (result != 0) return result;
    start_page = directory.start_page.fields.page;
    for (bank = directory.start_page.fields.bank; bank < pfs->banks;) {
        result = func_80067614(pfs, &inode, 0, bank);
        if (result != 0) return result;
        result = func_8005F2CC(pfs, &inode, start_page, &sum, bank,
                               &last_page, 1);
        if (result != 0) return result;
        result = func_80067614(pfs, &inode, 1, bank);
        if (result != 0) return result;
        if (last_page.value == 1) break;
        bank = last_page.fields.bank;
        start_page = last_page.fields.page;
    }
    if (bank >= pfs->banks) return 3;
    directory.game_code = 0;
    directory.company_code = 0;
    directory.start_page.value = 0;
    directory.data_sum = 0;
    for (i = 0; i < 16; i++) directory.game_name[i] = 0;
    for (i = 0; i < 4; i++) directory.ext_name[i] = 0;
    directory.status = 0;
    result = func_80066AD0(pfs->queue, pfs->channel,
        pfs->dir_table + file_number, (unsigned char *)&directory, 0);
    return result;
}
""",
    "func_80067940": """
typedef struct {
    int status;
    void *queue;
    int channel;
    unsigned char id[32];
    unsigned char label[32];
    int version;
    int dir_size;
    int inode_table;
    int minode_table;
    int dir_table;
    int inode_start_page;
    unsigned char banks;
    unsigned char activebank;
} SemanticCheckerPfs;
typedef union {
    unsigned short value;
    struct { unsigned char bank; unsigned char page; } fields;
} SemanticCheckerPage;
typedef struct { SemanticCheckerPage page[128]; } SemanticCheckerInode;
typedef struct {
    unsigned int game_code;
    unsigned short company_code;
    SemanticCheckerPage start_page;
    unsigned char status;
    unsigned char reserved;
    unsigned short data_sum;
    unsigned char ext_name[4];
    unsigned char game_name[16];
} SemanticCheckerDir;
typedef struct {
    SemanticCheckerInode inode;
    unsigned char bank;
    unsigned char map[256];
} SemanticCheckerCache;
extern int func_80067550(SemanticCheckerPfs *pfs);
extern int func_80067370(SemanticCheckerPfs *pfs);
extern int func_80067D8C(SemanticCheckerPfs *pfs,
                        SemanticCheckerCache *cache);
extern int func_80067EE4(SemanticCheckerPfs *pfs,
                        SemanticCheckerPage file_page,
                        SemanticCheckerCache *cache);
extern int func_800666F0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer);
extern int func_80066AD0(void *queue, int channel, unsigned short address,
                        unsigned char *buffer, int force);
extern int func_80067614(SemanticCheckerPfs *pfs,
                        SemanticCheckerInode *inode,
                        unsigned char flag, unsigned char bank);
extern int func_800678EC(SemanticCheckerPfs *pfs);
int func_80067940(SemanticCheckerPfs *pfs) {
    int i;
    int result;
    SemanticCheckerPage next_page;
    SemanticCheckerInode checked_inode;
    SemanticCheckerInode temporary_inode;
    SemanticCheckerDir directory;
    SemanticCheckerPage file_next_node[16];
    SemanticCheckerCache cache;
    int fixed;
    unsigned char bank;
    int current_corruption;
    int previous_corruption;
    int offset;
    fixed = 0;
    result = func_80067550(pfs);
    if (result == 2) result = func_80067370(pfs);
    if (result != 0) return result;
    result = func_80067D8C(pfs, &cache);
    if (result != 0) return result;
    for (i = 0; i < pfs->dir_size; i++) {
        result = func_800666F0(pfs->queue, pfs->channel,
            pfs->dir_table + i, (unsigned char *)&directory);
        if (result != 0) return result;
        if (directory.company_code != 0 && directory.game_code != 0) {
            next_page = directory.start_page;
            current_corruption = 0;
            previous_corruption = 0;
            bank = 0xff;
            while (next_page.value >= pfs->inode_start_page &&
                   next_page.fields.bank < pfs->banks &&
                   next_page.fields.page > 0 &&
                   next_page.fields.page < 128) {
                if (bank != next_page.fields.bank) {
                    bank = next_page.fields.bank;
                    result = func_80067614(pfs, &temporary_inode, 0, bank);
                    if (result != 0 && result != 3) return result;
                }
                current_corruption =
                    func_80067EE4(pfs, next_page, &cache) -
                    previous_corruption;
                if (current_corruption != 0) break;
                previous_corruption = 1;
                next_page = temporary_inode.page[next_page.fields.page];
            }
            if (current_corruption == 0 && next_page.value == 1) continue;
            directory.company_code = 0;
            directory.game_code = 0;
            directory.start_page.value = 0;
            directory.status = 0;
            directory.data_sum = 0;
            if (pfs->activebank != 0) {
                pfs->activebank = 0;
                result = func_800678EC(pfs);
                if (result != 0) return result;
            }
            result = func_80066AD0(pfs->queue, pfs->channel,
                pfs->dir_table + i, (unsigned char *)&directory, 0);
            if (result != 0) return result;
            fixed++;
        } else {
            if (directory.company_code == 0 && directory.game_code == 0)
                continue;
            directory.company_code = 0;
            directory.game_code = 0;
            directory.start_page.value = 0;
            directory.status = 0;
            directory.data_sum = 0;
            if (pfs->activebank != 0) {
                pfs->activebank = 0;
                result = func_800678EC(pfs);
                if (result != 0) return result;
            }
            result = func_80066AD0(pfs->queue, pfs->channel,
                pfs->dir_table + i, (unsigned char *)&directory, 0);
            if (result != 0) return result;
            fixed++;
        }
    }
    for (i = 0; i < pfs->dir_size; i++) {
        result = func_800666F0(pfs->queue, pfs->channel,
            pfs->dir_table + i, (unsigned char *)&directory);
        if (result != 0) return result;
        if (directory.company_code != 0 && directory.game_code != 0 &&
            directory.start_page.value >=
                *(unsigned short *)((unsigned char *)&pfs->inode_start_page + 2)) {
            file_next_node[i].value = directory.start_page.value;
        } else {
            file_next_node[i].value = 0;
        }
    }
    for (bank = 0; bank < pfs->banks; bank++) {
        result = func_80067614(pfs, &temporary_inode, 0, bank);
        if (result != 0 && result != 3) return result;
        if (bank > 0) offset = 1;
        else offset = pfs->inode_start_page;
        for (i = 0; i < offset; i++)
            checked_inode.page[i].value = temporary_inode.page[i].value;
        for (; i < 128; i++) checked_inode.page[i].value = 3;
        for (i = 0; i < pfs->dir_size; i++) {
            while (file_next_node[i].fields.bank == bank &&
                   file_next_node[i].value >=
                       *(unsigned short *)((unsigned char *)&pfs->inode_start_page + 2)) {
                unsigned char page = file_next_node[i].fields.page;
                file_next_node[i] = checked_inode.page[page] =
                    temporary_inode.page[page];
            }
        }
        result = func_80067614(pfs, &checked_inode, 1, bank);
        if (result != 0) return result;
    }
    if (fixed) pfs->status |= 2;
    else pfs->status &= ~2;
    return 0;
}
""",
}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--result", required=True)
    parser.add_argument("--only", nargs="*", metavar="NAME")
    parser.add_argument(
        "--keep-failed",
        action="store_true",
        help="Keep failed candidates installed for follow-up compiler diagnostics.",
    )
    args = parser.parse_args()

    repo = Path(__file__).resolve().parent.parent
    originals = {}
    selected = []
    for name, source in CANDIDATES.items():
        if args.only and name not in args.only:
            continue
        path = repo / "src" / "c_targets" / f"{name}.c"
        if not path.exists():
            continue
        original = path.read_text()
        if "OFFROAD_GAS_EXACT" not in original and ".word" not in original:
            continue
        originals[name] = original
        selected.append(name)
        path.write_text(source.strip() + "\n")

    print(f"candidates\t{len(selected)}")
    if not selected:
        return 0

    result = subprocess.run(
        [sys.executable, str(repo / "scripts" / "probe_kmc_targets.py"), *selected],
        cwd=repo,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    result_path = repo / args.result
    result_path.parent.mkdir(parents=True, exist_ok=True)
    result_path.write_text(result.stdout)

    statuses = {}
    for row in csv.DictReader(result.stdout.splitlines(), delimiter="\t"):
        if row.get("name"):
            statuses[row["name"]] = row.get("status", "error")

    promoted = []
    restored = []
    for name in selected:
        status = statuses.get(name, "missing_result")
        if status == "exact":
            promoted.append(name)
        elif not args.keep_failed:
            (repo / "src" / "c_targets" / f"{name}.c").write_text(originals[name])
            restored.append((name, status))
        else:
            restored.append((name, f"kept_{status}"))

    print(f"promoted\t{len(promoted)}")
    print(f"restored\t{len(restored)}")
    for name, status in restored:
        print(f"restore\t{name}\t{status}")
    print(f"result\t{result_path}")
    return 0 if promoted else 1


if __name__ == "__main__":
    raise SystemExit(main())
