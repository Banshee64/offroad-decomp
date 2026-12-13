#include "offroad_names.h"
#include "offroad_libaudio.h"

int alEnvmixerParam(void *filter, int parameter_id, void *parameter) {
    ALFilter *audio_filter = (ALFilter *)filter;
    ALEnvMixer *mixer = (ALEnvMixer *)filter;

    switch (parameter_id) {
    case AL_FILTER_ADD_UPDATE:
        if (mixer->ctrlTail) {
            mixer->ctrlTail->next = (ALParam *)parameter;
        } else {
            mixer->ctrlList = (ALParam *)parameter;
        }
        mixer->ctrlTail = (ALParam *)parameter;
        break;
    case AL_FILTER_RESET:
        mixer->first = 1;
        mixer->motion = 0;
        mixer->volume = 1;
        if (audio_filter->source) {
            audio_filter->source->setParam(
                audio_filter->source, AL_FILTER_RESET, parameter
            );
        }
        break;
    case AL_FILTER_START:
        mixer->motion = 1;
        if (audio_filter->source) {
            audio_filter->source->setParam(
                audio_filter->source, AL_FILTER_START, parameter
            );
        }
        break;
    case AL_FILTER_SET_SOURCE:
        audio_filter->source = (ALFilter *)parameter;
        break;
    default:
        if (audio_filter->source) {
            audio_filter->source->setParam(
                audio_filter->source, parameter_id, parameter
            );
        }
        break;
    }
    return 0;
}
