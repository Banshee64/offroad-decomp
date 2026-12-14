/* Fill n bytes at dst with the byte c (libc memset): byte and halfword
 * heads up to word alignment, a word loop, then halfword/byte tails. */
void *func_80069800(void *dst, int c, unsigned int n) {
    unsigned char *cursor;
    unsigned int words;

    if (n != 0) {
        c &= 0xFF;
        c |= c << 8;
        c |= c << 16;
        cursor = dst;
        if ((unsigned int)cursor & 1) {
            *cursor++ = c;
            n--;
        }
        words = n >> 2;
        if (n >= 2 && ((unsigned int)cursor & 2)) {
            *(unsigned short *)cursor = c;
            cursor += 2;
            n -= 2;
            words = n >> 2;
        }
        while (words-- != 0) {
            *(unsigned int *)cursor = c;
            cursor += 4;
        }
        if (n & 2) {
            *(unsigned short *)cursor = c;
            cursor += 2;
        }
        if (n & 1) {
            *cursor = c;
        }
    }
    return dst;
}
