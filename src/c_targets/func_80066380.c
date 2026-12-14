#include "offroad_names.h"
extern void *__osViCurr;

/* __osViGetCurrentContext: returns __osViCurr. */
void *__osViGetCurrentContext(void) {
    return __osViCurr;
}
