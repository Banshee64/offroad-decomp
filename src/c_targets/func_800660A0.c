#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
/* alCopy: byte copy of len bytes from src to dest. */
void alCopy(void *src, void *dest, int len) {
    int i;
    unsigned char *s = (unsigned char *)src;
    unsigned char *d = (unsigned char *)dest;
    for (i = 0; i < len; i++) *d++ = *s++;
}
