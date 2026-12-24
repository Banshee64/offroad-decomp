/* libultra: osAiGetLength. One retail object (aigetlen.o in the SDK archive). */
/* module: 0x8005D6A0 0x8005D6B0 */
#include "offroad_audio.h"

/* osAiGetLength: bytes left in the current AI DMA buffer (AI_LEN register). */
int osAiGetLength(void) {
    return *(volatile int *)0xA4500004;
}
