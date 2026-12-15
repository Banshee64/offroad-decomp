#include "offroad_types.h"
#include "offroad_os.h"

/* __osSetFpcCsr: replace the FPU control/status register and return its old value. */
u32 __osSetFpcCsr(u32 value) {
    u32 previous;

    __asm__ volatile("cfc1 %0, $31\n\tctc1 %1, $31"
                     : "=r"(previous) : "r"(value));
    return previous;
}
