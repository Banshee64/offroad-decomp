#include "offroad_names.h"
extern void __udivdi3(void);
/* __ull_div: unsigned 64-bit divide (tail call into __udivdi3). */
void __ull_div(void) { __udivdi3(); }
