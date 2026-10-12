#include "offroad_scheduler_matching.h"

/* alHeapCheck is a release-build no-op; debug validation is compiled out. */
s32 func_800571DC(heap)
void *heap;
{
    SCHEDULER_RESULT(s32, result);
#ifdef OFFROAD_HOST_TEST
    result = 0;
#else
    __asm__ volatile("sw %0, 0($29)" : : "r"(heap));
    __asm__ volatile("or %0, $0, $0" : "=r"(result));
#endif
    return result;
}
