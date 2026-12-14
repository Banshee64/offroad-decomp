#include "offroad_names.h"
extern void __umoddi3(void);
/* __ll_rem: 64-bit remainder (tail call into __umoddi3). */
void __ll_rem(void) { __umoddi3(); }
