#include "offroad_scheduler_matching.h"

extern void __osContGetInitData(void *output, void *input);

/* Adapt a caller input to the worker's fixed two-word local output buffer. */
void osContGetQuery(void *input) {
    u32 output[2];
    __osContGetInitData(output, input);
}
