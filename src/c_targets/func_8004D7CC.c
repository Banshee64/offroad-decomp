#include "offroad_scheduler_matching.h"
extern int func_8005F960(void *, int, void *), func_8005FD30(void *, int *);
void func_8004D7CC(void *device_arg, u8 *records_arg, int *results_arg, int *count_arg) {
#ifdef OFFROAD_HOST_TEST
    void *device;
    u8 *records;
    int *results, *count, i;
#else
    register void *device __asm__("$19");
    register int *count __asm__("$20");
    register int i __asm__("$16");
    register int *results __asm__("$18");
    register u8 *records __asm__("$17");
#endif
    device = device_arg;
    count = count_arg;
    i = 0;
    results = results_arg;
    records = records_arg;
    for (; i < 16; i++) {
        *results++ = func_8005F960(device, i, records);
        records += 32;
    }
    if (func_8005FD30(device, count)) *count = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
