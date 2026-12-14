#include "offroad_names.h"
/* Fill wrapper with (dst, length, value) argument order; forwards to the
 * memset at 80069800. Range must end at 0x800698D0 (the hand-written
 * 64-bit multiply that follows is a separate asm range). */
void *func_80069800(void *dst, int c, unsigned int n);

void *MemFill(void *dst, unsigned int n, int c) {
    return func_80069800(dst, c, n);
}
