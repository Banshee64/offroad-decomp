#include "offroad_audio.h"
/* osAiGetLength: bytes left in the current AI DMA buffer (AI_LEN register). */
int osAiGetLength(void) {
    return *(volatile int *)0xA4500004;
}
