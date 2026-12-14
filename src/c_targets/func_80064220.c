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
/*
 * alEnvmixerPull: walks the envelope mixer's queued parameter updates in sample
 * order, mixing the sub-frame before each one (start/stop/free voice, volume,
 * pan, fx amount), then mixes the rest of the frame.
 */
Acmd *alEnvmixerPull(
    void *filter, short *output, int outputCount, int sampleOffset,
    Acmd *commands
) {
    Acmd *ptr = commands;
    ALEnvMixer *mixer = (ALEnvMixer *)filter;
    short input;
    int lastOffset;
    int thisOffset = sampleOffset;
    int samples;
    short outPos = 0;
    int volumeSq;
    ALParam *thisParam;

    input = 0;
    while (mixer->ctrlList != 0) {
        lastOffset = thisOffset;
        thisOffset = mixer->ctrlList->delta;
        samples = thisOffset - lastOffset;
        if (samples > outputCount) {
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
            ALStartParamAlt *param =
                (ALStartParamAlt *)mixer->ctrlList;
            ALFilter *audioFilter = (ALFilter *)mixer;
            int startVolumeSq;

            if (param->unity) {
                mixer->filter.setParam(&mixer->filter, AL_FILTER_SET_UNITY_PITCH, 0);
            }
            mixer->filter.setParam(&mixer->filter, AL_FILTER_SET_WAVETABLE, param->wave);
            mixer->filter.setParam(&mixer->filter, AL_FILTER_START, 0);
            mixer->first = 1;
            mixer->delta = 0;
            mixer->segEnd = param->samples;
            startVolumeSq = ((int)param->volume * (int)param->volume) >> 15;
            mixer->volume = (short)startVolumeSq;
            mixer->pan = param->pan;
            mixer->dryamt = eqpower[param->fxMix];
            mixer->wetamt = eqpower[127 - param->fxMix];

            if (param->samples) {
                mixer->cvolL = 1;
                mixer->cvolR = 1;
            } else {
                mixer->cvolL =
                    (mixer->volume * eqpower[mixer->pan]) >> 15;
                mixer->cvolR =
                    (mixer->volume * eqpower[127 - mixer->pan]) >> 15;
            }
            if (audioFilter->source) {
                union {
                    float f;
                    int i;
                } pitchBits;
                pitchBits.f = param->pitch;
                audioFilter->source->setParam(
                    audioFilter->source, AL_FILTER_SET_PITCH, (void *)pitchBits.i
                );
            }
        }
            break;
        case AL_FILTER_SET_FXAMT:
        case AL_FILTER_SET_PAN:
        case AL_FILTER_SET_VOLUME:
            ptr = _pullSubFrame(
                mixer, &input, &outPos, samples, sampleOffset, ptr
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
                volumeSq = mixer->ctrlList->data.i;
                volumeSq = (volumeSq * volumeSq) >> 15;
                mixer->volume = (short)volumeSq;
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
            ALStartParam *param =
                (ALStartParam *)mixer->ctrlList;
            if (param->unity) {
                mixer->filter.setParam(&mixer->filter, AL_FILTER_SET_UNITY_PITCH, 0);
            }
            mixer->filter.setParam(&mixer->filter, AL_FILTER_SET_WAVETABLE, param->wave);
            mixer->filter.setParam(&mixer->filter, AL_FILTER_START, 0);
        }
            break;
        case AL_FILTER_STOP_VOICE:
            ptr = _pullSubFrame(
                mixer, &input, &outPos, samples, sampleOffset, ptr
            );
            mixer->filter.setParam(&mixer->filter, AL_FILTER_RESET, 0);
            break;
        case AL_FILTER_FREE_VOICE:
        {
            ALSynth *driver = &alGlobals->drvr;
            ALFreeParam *param =
                (ALFreeParam *)mixer->ctrlList;
            param->pvoice->offset = 0;
            _freePVoice(driver, param->pvoice);
        }
            break;
        default:
            ptr = _pullSubFrame(
                mixer, &input, &outPos, samples, sampleOffset, ptr
            );
            mixer->filter.setParam(
                &mixer->filter, mixer->ctrlList->type,
                (void *)mixer->ctrlList->data.i
            );
            break;
        }
        outPos += samples << 1;
        outputCount -= samples;
        thisParam = mixer->ctrlList;
        mixer->ctrlList = mixer->ctrlList->next;
        if (mixer->ctrlList == 0) {
            mixer->ctrlTail = 0;
        }
        __freeParam(thisParam);
    }

    ptr = _pullSubFrame(
        mixer, &input, &outPos, outputCount, sampleOffset, ptr
    );
    if (mixer->delta > mixer->segEnd) {
        mixer->delta = mixer->segEnd;
    }
    return ptr;
}
