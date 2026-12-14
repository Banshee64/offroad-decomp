#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern short eqpower[];
/* rodata strings "EX" and "env.c" passed to the assert stub func_80062DC0 */
extern char D_80087D60;
extern char D_80087D64;
extern void func_80062DC0(void *, void *, int);
extern unsigned int osVirtualToPhysical(void *);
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
        func_80062DC0(&D_80087D60, &D_80087D64, 368);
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
