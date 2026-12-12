#include "offroad_scheduler_matching.h"

extern void func_8005E8E0(void *output, void *input);

/* Adapt a caller input to the worker's fixed two-word local output buffer. */
void osContGetQuery(void *input) {
    u32 output[2];
    func_8005E8E0(output, input);
}
