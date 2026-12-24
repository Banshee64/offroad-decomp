/* libaudio: alEnvmixerPull, alEnvmixerParam, _pullSubFrame, _frexpf, _ldexpf, _getRate, _getVol. One retail object (env.o in the SDK archive). */
/* module: 0x80064220 0x80064F50 */
/* kmc-rodata: 0x80087D70 */
#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern short eqpower[];
/* rodata strings "EX" and "env.c" passed to the assert stub __assert */
extern char envAssertExpr;
extern char envAssertFile;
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
            __assert(&envAssertExpr, &envAssertFile, 105);
        }
        if (samples > 160) {
            __assert(&envAssertExpr, &envAssertFile, 106);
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

/*
 * alEnvmixerParam: queues parameter updates (ADD_UPDATE), resets or starts the mixer,
 * sets its source, and passes other parameters on to the source filter.
 */
int alEnvmixerParam(void *filter, int paramID, void *param) {
    ALFilter *audioFilter = (ALFilter *)filter;
    ALEnvMixer *mixer = (ALEnvMixer *)filter;

    switch (paramID) {
    case AL_FILTER_ADD_UPDATE:
        if (mixer->ctrlTail) {
            mixer->ctrlTail->next = (ALParam *)param;
        } else {
            mixer->ctrlList = (ALParam *)param;
        }
        mixer->ctrlTail = (ALParam *)param;
        break;
    case AL_FILTER_RESET:
        mixer->first = 1;
        mixer->motion = 0;
        mixer->volume = 1;
        if (audioFilter->source) {
            audioFilter->source->setParam(
                audioFilter->source, AL_FILTER_RESET, param
            );
        }
        break;
    case AL_FILTER_START:
        mixer->motion = 1;
        if (audioFilter->source) {
            audioFilter->source->setParam(
                audioFilter->source, AL_FILTER_START, param
            );
        }
        break;
    case AL_FILTER_SET_SOURCE:
        audioFilter->source = (ALFilter *)param;
        break;
    default:
        if (audioFilter->source) {
            audioFilter->source->setParam(
                audioFilter->source, paramID, param
            );
        }
        break;
    }
    return 0;
}

/* rodata strings "EX" and "env.c" passed to the assert stub __assert */
extern short _getRate(double, double, int, unsigned short *);
/*
 * _pullSubFrame: pulls outputCount samples from the mixer's source and emits the
 * envelope mix into the main and aux buffers; the first call of a segment sets
 * the volume ramps (via _getRate) toward the pan/volume targets.
 */
Acmd *_pullSubFrame(
    void *filter, short *input, short *output, int outputCount,
    int sampleOffset, Acmd *commands
) {
    Acmd *ptr = commands;
    ALEnvMixer *mixer = (ALEnvMixer *)filter;
    ALFilter *source = mixer->filter.source;

    if (mixer->motion != 1 || !outputCount) {
        return ptr;
    }
    if (!source) {
        __assert(&envAssertExpr, &envAssertFile, 368);
    }
    ptr = source->handler(source, input, outputCount, sampleOffset, commands);

    aSetBuffer(
        ptr++, 0, *input, AL_MAIN_L_OUT + *output, outputCount << 1
    );
    aSetBuffer(
        ptr++, A_AUX, AL_MAIN_R_OUT + *output, AL_AUX_L_OUT + *output,
        AL_AUX_R_OUT + *output
    );
    if (mixer->first) {
        mixer->first = 0;
        mixer->ltgt =
            (mixer->volume * eqpower[mixer->pan]) >> 15;
        mixer->lratm = _getRate(
            (double)mixer->cvolL,
            (double)mixer->ltgt,
            mixer->segEnd,
            &mixer->lratl
        );
        mixer->rtgt =
            (mixer->volume * eqpower[127 - mixer->pan]) >> 15;
        mixer->rratm = _getRate(
            (double)mixer->cvolR,
            (double)mixer->rtgt,
            mixer->segEnd,
            &mixer->rratl
        );
        aSetVolume(
            ptr++, A_VOL | A_LEFT, mixer->cvolL, 0, 0
        );
        aSetVolume(
            ptr++, A_VOL | A_RIGHT, mixer->cvolR, 0, 0
        );
        aSetVolume(
            ptr++, A_LEFT | A_RATE, mixer->ltgt,
            mixer->lratm, mixer->lratl
        );
        aSetVolume(
            ptr++, A_RIGHT | A_RATE, mixer->rtgt,
            mixer->rratm, mixer->rratl
        );
        aSetVolume(
            ptr++, A_AUX, mixer->dryamt, 0, mixer->wetamt
        );
        aEnvMixer(
            ptr++, A_INIT | A_AUX, osVirtualToPhysical(mixer->state)
        );
    } else {
        aEnvMixer(
            ptr++, A_CONTINUE | A_AUX, osVirtualToPhysical(mixer->state)
        );
    }
    *input += outputCount << 1;
    mixer->delta += outputCount;
    return ptr;
}

/* _frexpf: splits value into a mantissa in [0.5, 1) and a power-of-two *exponent. */
double _frexpf(double value, int *exponent) {
    double magnitude;

    *exponent = 0;
    if (value == 0.0) {
        return value;
    }
    magnitude = value > 0.0 ? value : -value;
    for (; magnitude >= 1.0; magnitude *= 0.5) {
        ++*exponent;
    }
    for (; magnitude < 0.5; magnitude += magnitude) {
        --*exponent;
    }
    return value > 0.0 ? magnitude : -magnitude;
}

/* _ldexpf: value * 2^exponent (exponent 0 returns value unchanged). */
double _ldexpf(double value, int exponent) {
    int scale;

    if (exponent) {
        scale = 1 << exponent;
        value *= (double)scale;
    }
    return value;
}

/*
 * _getRate: the per-8-sample volume ramp factor that takes volume to target over
 * count samples, as a 16.16 fixed-point value (high half returned, low half
 * in *rateLow). The frexpf/ldexpf helpers are inlined copies of 80064B40/C20.
 */
static __inline__ double semantic_frexpf(double value, int *exponent) {
    double magnitude;

    *exponent = 0;
    if (value == 0.0) return value;
    magnitude = value > 0.0 ? value : -value;
    for (; magnitude >= 1.0; magnitude *= 0.5) ++*exponent;
    for (; magnitude < 0.5; magnitude += magnitude) --*exponent;
    return value > 0.0 ? magnitude : -magnitude;
}
static __inline__ double semantic_ldexpf(double input, int exponent) {
    int scale;
    if (exponent) {
        scale = 1 << exponent;
        input *= (double)scale;
    }
    return input;
}
short _getRate(
    double volume, double target, int count, unsigned short *rateLow
) {
    short result;
    double inverseCount = 1.0 / count;
    double epsilon;
    double rate;
    double factor;
    double mantissa;
    int fixedInverse;
    int exponent;
    int index;

    if (count == 0) {
        if (target >= volume) {
            *rateLow = 0xFFFF;
            return 0x7FFF;
        } else {
            *rateLow = 0;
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
        double logTable[] = {
            -0.912537, -0.752072, -0.607683, -0.476438,
            -0.356144, -0.245112, -0.142019, -0.045804
        };

        fixedInverse = (int)semantic_ldexpf(inverseCount, 30);
        mantissa = semantic_frexpf(target / volume, &exponent);
        index = (int)semantic_ldexpf(mantissa, 4);
        epsilon = (logTable[index - 8] + exponent) *
            0.69314718055994530942;
        epsilon /= semantic_ldexpf(1, 30);
        factor = 1.0 + epsilon;
        rate = 1.0;
        while (fixedInverse) {
            if (fixedInverse & 1) {
                rate = rate * factor;
            }
            factor *= factor;
            fixedInverse >>= 1;
        }
    }
    rate *= (rate *= (rate *= rate));
    result = (short)rate;
    *rateLow = (short)(0xFFFF * (rate - (float)result));
    return (short)rate;
}

/* _getVol: applies a 16.16 ramp rate once per 8 samples: volume * rate^(samples/8). */
float _getVol(
    float volume, int samples, short rateHigh,
    unsigned short rateLow
) {
    float rate;
    float factor;
    int i;

    samples >>= 3;
    if (samples == 0) {
        return volume;
    }
    rate = ((float)(rateHigh << 16) + (float)rateLow) / 65536;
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
    volume *= factor;
    return volume;
}
