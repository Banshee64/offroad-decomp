#include "offroad_names.h"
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
int alEnvmixerParam(void *filter, int parameter_id, void *parameter) {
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
