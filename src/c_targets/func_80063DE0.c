#include "offroad_names.h"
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
extern void alAdpcmPull(void);
extern void alRaw16Pull(void);
extern void alCopy(void *, void *, int);
void alLoadParam(void *filter, int parameter_id, void *parameter) {
    SemanticLoadParamFilter *decoder = (SemanticLoadParamFilter *)filter;
    switch (parameter_id) {
    case 5:
        decoder->table = (SemanticLoadWaveTable *)parameter;
        decoder->memory_input = (int)decoder->table->base;
        decoder->sample = 0;
        switch (decoder->table->type) {
        case 0:
            decoder->handler = alAdpcmPull;
            decoder->table->length = 9 * (decoder->table->length / 9);
            decoder->book_size = 2 * decoder->table->info.adpcm.book->order *
                decoder->table->info.adpcm.book->predictors * 8;
            if (decoder->table->info.adpcm.loop != 0) {
                decoder->loop.start = decoder->table->info.adpcm.loop->start;
                decoder->loop.end = decoder->table->info.adpcm.loop->end;
                decoder->loop.count = decoder->table->info.adpcm.loop->count;
                alCopy(decoder->table->info.adpcm.loop->state,
                    decoder->loop_state, 32);
            } else {
                decoder->loop.start = decoder->loop.end =
                    decoder->loop.count = 0;
            }
            break;
        case 1:
            decoder->handler = alRaw16Pull;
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
