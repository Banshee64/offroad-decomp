/* Fill n bytes at dst with the byte c (libc memset): byte and halfword
 * heads up to word alignment, a word loop, then halfword/byte tails. */
void *func_80069800(void *dst, int c, unsigned int n) {
    unsigned char *p;
    unsigned int w;

    if (n != 0) {
        c &= 0xFF;
        c |= c << 8;
        c |= c << 16;
        p = dst;
        if ((unsigned int)p & 1) {
            *p++ = c;
            n--;
        }
        w = n >> 2;
        if (n >= 2 && ((unsigned int)p & 2)) {
            *(unsigned short *)p = c;
            p += 2;
            n -= 2;
            w = n >> 2;
        }
        while (w-- != 0) {
            *(unsigned int *)p = c;
            p += 4;
        }
        if (n & 2) {
            *(unsigned short *)p = c;
            p += 2;
        }
        if (n & 1) {
            *p = c;
        }
    }
    return dst;
}
