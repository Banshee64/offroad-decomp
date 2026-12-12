#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern unsigned int D_80090438;
extern unsigned long long D_80097160;
extern unsigned int func_80061B60(void);
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
unsigned long long osGetTime(void) {
    unsigned int temporary;
    unsigned int elapsed;
    unsigned long long current;
    register unsigned int saved;
    saved = func_80061D00();
    temporary = func_80061B60();
    elapsed = temporary - D_80090438;
    current = D_80097160;
    func_80061D20(saved);
    return current + elapsed;
}
