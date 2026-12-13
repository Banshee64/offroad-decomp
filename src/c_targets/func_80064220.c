#include "offroad_names.h"
#include "offroad_libaudio.h"

extern short eqpower[];
/* rodata strings "EX" and "env.c" passed to the assert stub func_80062DC0 */
extern char D_80087D60;
extern char D_80087D64;
extern void func_80062DC0(void *, void *, int);
extern Acmd *_pullSubFrame(
    void *, short *, short *, int, int, Acmd *
);
extern float _getVol(float, int, short, unsigned short);
extern void __freeParam(ALParam *);
extern void _freePVoice(ALSynth *, PVoice *);
Acmd *alEnvmixerPull(
    void *filter, short *output, int output_count, int sample_offset,
    Acmd *commands
) {
    Acmd *ptr = commands;
    ALEnvMixer *mixer = (ALEnvMixer *)filter;
    short input;
    int last_offset;
    int this_offset = sample_offset;
    int samples;
    short local_output = 0;
    int squared_volume;
    ALParam *this_control;

    input = 0;
    while (mixer->ctrlList != 0) {
        last_offset = this_offset;
        this_offset = mixer->ctrlList->delta;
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

        switch (mixer->ctrlList->type) {
        case AL_FILTER_START_VOICE_ALT:
        {
            ALStartParamAlt *parameter =
                (ALStartParamAlt *)mixer->ctrlList;
            ALFilter *audio_filter = (ALFilter *)mixer;
            int temporary;

            if (parameter->unity) {
                mixer->filter.setParam(&mixer->filter, AL_FILTER_SET_UNITY_PITCH, 0);
            }
            mixer->filter.setParam(&mixer->filter, AL_FILTER_SET_WAVETABLE, parameter->wave);
            mixer->filter.setParam(&mixer->filter, AL_FILTER_START, 0);
            mixer->first = 1;
            mixer->delta = 0;
            mixer->segEnd = parameter->samples;
            temporary = ((int)parameter->volume * (int)parameter->volume) >> 15;
            mixer->volume = (short)temporary;
            mixer->pan = parameter->pan;
            mixer->dryamt = eqpower[parameter->fxMix];
            mixer->wetamt = eqpower[127 - parameter->fxMix];

            if (parameter->samples) {
                mixer->cvolL = 1;
                mixer->cvolR = 1;
            } else {
                mixer->cvolL =
                    (mixer->volume * eqpower[mixer->pan]) >> 15;
                mixer->cvolR =
                    (mixer->volume * eqpower[127 - mixer->pan]) >> 15;
            }
            if (audio_filter->source) {
                union {
                    float f;
                    int i;
                } data;
                data.f = parameter->pitch;
                audio_filter->source->setParam(
                    audio_filter->source, AL_FILTER_SET_PITCH, (void *)data.i
                );
            }
        }
            break;
        case AL_FILTER_SET_FXAMT:
        case AL_FILTER_SET_PAN:
        case AL_FILTER_SET_VOLUME:
            ptr = _pullSubFrame(
                mixer, &input, &local_output, samples, sample_offset, ptr
            );
            if (mixer->delta >= mixer->segEnd) {
                mixer->ltgt =
                    (mixer->volume * eqpower[mixer->pan]) >> 15;
                mixer->rtgt =
                    (mixer->volume * eqpower[127 - mixer->pan]) >> 15;
                mixer->delta = mixer->segEnd;
                mixer->cvolL = mixer->ltgt;
                mixer->cvolR = mixer->rtgt;
            } else {
                mixer->cvolL = _getVol(
                    (float)mixer->cvolL, mixer->delta,
                    mixer->lratm, mixer->lratl
                );
                mixer->cvolR = _getVol(
                    (float)mixer->cvolR, mixer->delta,
                    mixer->rratm, mixer->rratl
                );
            }
            if (mixer->cvolL == 0) {
                mixer->cvolL = 1;
            }
            if (mixer->cvolR == 0) {
                mixer->cvolR = 1;
            }
            if (mixer->ctrlList->type == AL_FILTER_SET_PAN) {
                mixer->pan = (short)mixer->ctrlList->data.i;
            }
            if (mixer->ctrlList->type == AL_FILTER_SET_VOLUME) {
                mixer->delta = 0;
                squared_volume = mixer->ctrlList->data.i;
                squared_volume = (squared_volume * squared_volume) >> 15;
                mixer->volume = (short)squared_volume;
                mixer->segEnd = mixer->ctrlList->moredata.i;
            }
            if (mixer->ctrlList->type == AL_FILTER_SET_FXAMT) {
                mixer->dryamt = eqpower[mixer->ctrlList->data.i];
                mixer->wetamt =
                    eqpower[127 - mixer->ctrlList->data.i];
            }
            mixer->first = 1;
            break;
        case AL_FILTER_START_VOICE:
        {
            ALStartParam *parameter =
                (ALStartParam *)mixer->ctrlList;
            if (parameter->unity) {
                mixer->filter.setParam(&mixer->filter, AL_FILTER_SET_UNITY_PITCH, 0);
            }
            mixer->filter.setParam(&mixer->filter, AL_FILTER_SET_WAVETABLE, parameter->wave);
            mixer->filter.setParam(&mixer->filter, AL_FILTER_START, 0);
        }
            break;
        case AL_FILTER_STOP_VOICE:
            ptr = _pullSubFrame(
                mixer, &input, &local_output, samples, sample_offset, ptr
            );
            mixer->filter.setParam(&mixer->filter, AL_FILTER_RESET, 0);
            break;
        case AL_FILTER_FREE_VOICE:
        {
            ALSynth *driver = &alGlobals->drvr;
            ALFreeParam *parameter =
                (ALFreeParam *)mixer->ctrlList;
            parameter->pvoice->offset = 0;
            _freePVoice(driver, parameter->pvoice);
        }
            break;
        default:
            ptr = _pullSubFrame(
                mixer, &input, &local_output, samples, sample_offset, ptr
            );
            mixer->filter.setParam(
                &mixer->filter, mixer->ctrlList->type,
                (void *)mixer->ctrlList->data.i
            );
            break;
        }
        local_output += samples << 1;
        output_count -= samples;
        this_control = mixer->ctrlList;
        mixer->ctrlList = mixer->ctrlList->next;
        if (mixer->ctrlList == 0) {
            mixer->ctrlTail = 0;
        }
        __freeParam(this_control);
    }

    ptr = _pullSubFrame(
        mixer, &input, &local_output, output_count, sample_offset, ptr
    );
    if (mixer->delta > mixer->segEnd) {
        mixer->delta = mixer->segEnd;
    }
    return ptr;
}
