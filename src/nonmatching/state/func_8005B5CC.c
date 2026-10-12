#include "offroad_scheduler_matching.h"

extern int D_8008DF38;

int func_8005B5CC(int value) {
    register int limit __asm__("$14");
    SCHEDULER_RESULT(int, result);
    if (value < 0) goto false;
    limit = D_8008DF38;
    result = 1;
    if (value < limit) goto done;
false:
    result = 0;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
