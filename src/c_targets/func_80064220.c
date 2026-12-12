#include "offroad_names.h"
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
extern short eqpower[];
extern char D_80087D60;
extern char D_80087D64;
extern void *D_80084D00;
extern void func_80062DC0(void *, void *, int);
extern SemanticEnvCommand *_pullSubFrame(
    void *, short *, short *, int, int, SemanticEnvCommand *
);
extern float _getVol(float, int, short, unsigned short);
extern void __freeParam(SemanticEnvPullControl *);
extern void _freePVoice(void *, SemanticEnvPhysicalVoice *);
SemanticEnvCommand *alEnvmixerPull(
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
            mixer->dry_amount = eqpower[parameter->effect_mix];
            mixer->wet_amount = eqpower[127 - parameter->effect_mix];

            if (parameter->samples) {
                mixer->current_volume_left = 1;
                mixer->current_volume_right = 1;
            } else {
                mixer->current_volume_left =
                    (mixer->volume * eqpower[mixer->pan]) >> 15;
                mixer->current_volume_right =
                    (mixer->volume * eqpower[127 - mixer->pan]) >> 15;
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
            ptr = _pullSubFrame(
                mixer, &input, &local_output, samples, sample_offset, ptr
            );
            if (mixer->delta >= mixer->segment_end) {
                mixer->left_target =
                    (mixer->volume * eqpower[mixer->pan]) >> 15;
                mixer->right_target =
                    (mixer->volume * eqpower[127 - mixer->pan]) >> 15;
                mixer->delta = mixer->segment_end;
                mixer->current_volume_left = mixer->left_target;
                mixer->current_volume_right = mixer->right_target;
            } else {
                mixer->current_volume_left = _getVol(
                    (float)mixer->current_volume_left, mixer->delta,
                    mixer->left_rate, mixer->left_rate_low
                );
                mixer->current_volume_right = _getVol(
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
                mixer->dry_amount = eqpower[mixer->control_list->data];
                mixer->wet_amount =
                    eqpower[127 - mixer->control_list->data];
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
            ptr = _pullSubFrame(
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
            _freePVoice(driver, parameter->physical_voice);
        }
            break;
        default:
            ptr = _pullSubFrame(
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
        __freeParam(this_control);
    }

    ptr = _pullSubFrame(
        mixer, &input, &local_output, output_count, sample_offset, ptr
    );
    if (mixer->delta > mixer->segment_end) {
        mixer->delta = mixer->segment_end;
    }
    return ptr;
}
