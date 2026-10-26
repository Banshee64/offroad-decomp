/* kmc-flags: -g */
#include "offroad_types.h"
extern int func_8005F540(void *, u32, int, int, int, void *);
int func_8004D8DC(void *a, u32 *b, void *c) {
    int result = func_8005F540(a, *b, 0, 0, 0x800, c);
    return result;
}
