#include "offroad_names.h"
#include "offroad_os.h"
extern __OSViContext *__osViCurr;

/* __osViGetCurrentContext: returns __osViCurr. */
__OSViContext *__osViGetCurrentContext(void) {
    return __osViCurr;
}
