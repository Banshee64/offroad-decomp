/* libultra: __osViGetCurrentContext. One retail object (vigetcurrcontext.o in the SDK archive). */
/* module: 0x80066380 0x80066390 */
#include "offroad_names.h"
#include "offroad_os.h"

extern __OSViContext *__osViCurr;

/* __osViGetCurrentContext: returns __osViCurr. */
__OSViContext *__osViGetCurrentContext(void) {
    return __osViCurr;
}
