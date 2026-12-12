#include "offroad_names.h"
typedef struct SemanticSubframeCommand {
    unsigned int w0;
    unsigned int w1;
} SemanticSubframeCommand;
typedef struct SemanticSubframeFilter SemanticSubframeFilter;
typedef SemanticSubframeCommand *(*SemanticSubframeHandler)(
    void *, short *, int, int, SemanticSubframeCommand *
);
typedef int (*SemanticSubframeSetParam)(void *, int, void *);
struct SemanticSubframeFilter {
    SemanticSubframeFilter *source;
    SemanticSubframeHandler handler;
    SemanticSubframeSetParam set_param;
    short input;
    short output;
    int type;
};
typedef struct {
    SemanticSubframeFilter filter;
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
    void *control_list;
    void *control_tail;
    SemanticSubframeFilter **sources;
    int motion;
} SemanticSubframeMixer;
#define SEMANTIC_SUBFRAME_SET_BUFFER(packet, flags, input, output, count) {     SemanticSubframeCommand *_a = (SemanticSubframeCommand *)(packet);     _a->w0 = 0x08000000 | (((flags) & 0xFF) << 16) |         ((input) & 0xFFFF);     _a->w1 = (((output) & 0xFFFF) << 16) | ((count) & 0xFFFF); }
#define SEMANTIC_SUBFRAME_SET_VOLUME(packet, flags, volume, target, rate) {     SemanticSubframeCommand *_a = (SemanticSubframeCommand *)(packet);     _a->w0 = 0x09000000 | (((flags) & 0xFFFF) << 16) |         ((volume) & 0xFFFF);     _a->w1 = (((target) & 0xFFFF) << 16) | ((rate) & 0xFFFF); }
#define SEMANTIC_SUBFRAME_ENV_MIXER(packet, flags, state) {     SemanticSubframeCommand *_a = (SemanticSubframeCommand *)(packet);     _a->w0 = 0x03000000 | (((flags) & 0xFF) << 16);     _a->w1 = (unsigned int)(state); }
extern short eqpower[];
extern char D_80087D60;
extern char D_80087D64;
extern void func_80062DC0(void *, void *, int);
extern unsigned int func_80062D10(void *);
extern short _getRate(double, double, int, unsigned short *);
SemanticSubframeCommand *_pullSubFrame(
    void *filter, short *input, short *output, int output_count,
    int sample_offset, SemanticSubframeCommand *commands
) {
    SemanticSubframeCommand *ptr = commands;
    SemanticSubframeMixer *mixer = (SemanticSubframeMixer *)filter;
    SemanticSubframeFilter *source = mixer->filter.source;

    if (mixer->motion != 1 || !output_count) {
        return ptr;
    }
    if (!source) {
        func_80062DC0(&D_80087D60, &D_80087D64, 368);
    }
    ptr = source->handler(source, input, output_count, sample_offset, commands);

    SEMANTIC_SUBFRAME_SET_BUFFER(
        ptr++, 0, *input, 1088 + *output, output_count << 1
    );
    SEMANTIC_SUBFRAME_SET_BUFFER(
        ptr++, 8, 1408 + *output, 1728 + *output, 2048 + *output
    );
    if (mixer->first) {
        mixer->first = 0;
        mixer->left_target =
            (mixer->volume * eqpower[mixer->pan]) >> 15;
        mixer->left_rate = _getRate(
            (double)mixer->current_volume_left,
            (double)mixer->left_target,
            mixer->segment_end,
            &mixer->left_rate_low
        );
        mixer->right_target =
            (mixer->volume * eqpower[127 - mixer->pan]) >> 15;
        mixer->right_rate = _getRate(
            (double)mixer->current_volume_right,
            (double)mixer->right_target,
            mixer->segment_end,
            &mixer->right_rate_low
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 6, mixer->current_volume_left, 0, 0
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 4, mixer->current_volume_right, 0, 0
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 2, mixer->left_target,
            mixer->left_rate, mixer->left_rate_low
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 0, mixer->right_target,
            mixer->right_rate, mixer->right_rate_low
        );
        SEMANTIC_SUBFRAME_SET_VOLUME(
            ptr++, 8, mixer->dry_amount, 0, mixer->wet_amount
        );
        SEMANTIC_SUBFRAME_ENV_MIXER(
            ptr++, 9, func_80062D10(mixer->state)
        );
    } else {
        SEMANTIC_SUBFRAME_ENV_MIXER(
            ptr++, 8, func_80062D10(mixer->state)
        );
    }
    *input += output_count << 1;
    mixer->delta += output_count;
    return ptr;
}
