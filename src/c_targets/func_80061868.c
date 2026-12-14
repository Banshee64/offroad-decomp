#include "offroad_names.h"
extern void __umoddi3(void);
/* __ull_rem: unsigned 64-bit remainder (tail call into __umoddi3). */
void __ull_rem(void) { __umoddi3(); }
