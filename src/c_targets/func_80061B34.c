/* memcpy: byte copy, returns dst. Not aliased (compiler builtin). */
void *func_80061B34(void *dst, const void *src, int count) {
    unsigned char *out = dst;
    const unsigned char *in = src;
    if (count != 0) {
        do {
            *out++ = *in++;
        } while (--count != 0);
    }
    return dst;
}
