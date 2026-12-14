#include "offroad_names.h"
extern void __divdi3(void);
/* __ll_div: signed 64-bit divide (tail call into __divdi3). */
void __ll_div(void) { __divdi3(); }
