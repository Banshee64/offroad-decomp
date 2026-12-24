/* libaudio: alCopy. One retail object (copy.o in the SDK archive). */
/* module: 0x800660A0 0x800660E0 */
#include "offroad_names.h"

/* alCopy: byte copy of len bytes from src to dest. */
void alCopy(void *src, void *dest, int len) {
    int i;
    unsigned char *s = (unsigned char *)src;
    unsigned char *d = (unsigned char *)dest;
    for (i = 0; i < len; i++) *d++ = *s++;
}
