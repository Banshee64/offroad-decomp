#include "offroad_names.h"
#include "offroad_libaudio.h"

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
