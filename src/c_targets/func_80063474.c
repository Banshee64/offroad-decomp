#include "offroad_names.h"
typedef struct {
    unsigned char *base;
    unsigned char *cur;
    int len;
} SemanticAudioHeap;
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    void *state;
    float ratio;
    int upitch;
    float delta;
    int first;
    void *control_list;
    void *control_tail;
    int motion;
} SemanticResampler;
extern void alFilterNew(void *, void *, void *, int);
extern void alResamplePull(void);
extern void alResampleParam(void);
extern void *func_8005C3C0(void *, int, SemanticAudioHeap *, int, int);
void alResampleNew(SemanticResampler *resampler, SemanticAudioHeap *heap) {
    alFilterNew(resampler, alResamplePull, alResampleParam, 1);
    resampler->state = func_8005C3C0(0, 0, heap, 1, 0x20);
    resampler->delta = 0.0f;
    resampler->first = 1;
    resampler->motion = 0;
    resampler->ratio = 1.0f;
    resampler->upitch = 0;
    resampler->control_list = 0;
    resampler->control_tail = 0;
}
