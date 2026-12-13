#include "offroad_names.h"
#include "offroad_libaudio.h"

extern Acmd *alAdpcmPull(void *, s16 *, s32, s32, Acmd *);
extern Acmd *alRaw16Pull(void *, s16 *, s32, s32, Acmd *);
extern void alCopy(void *, void *, int);
void alLoadParam(void *filter, int parameter_id, void *parameter) {
    ALLoadFilter *decoder = (ALLoadFilter *)filter;
    switch (parameter_id) {
    case AL_FILTER_SET_WAVETABLE:
        decoder->table = (ALWaveTable *)parameter;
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
