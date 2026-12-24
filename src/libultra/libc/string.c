/* libultra: func_80061AD0, strlen, memcpy. One retail object (string.o in the SDK archive). */
/* module: 0x80061AD0 0x80061B60 */


/* strchr: first occurrence of a character in a string, or 0. Not aliased:
 * host string.h defines strchr as a macro. */
char *func_80061AD0(const char *string, int character) {
    while (*string != (char)character) {
        if (*string == 0) return 0;
        string++;
    }
    return (char *)string;
}

/* strlen: length of a string. Not aliased (compiler builtin). */
int func_80061B10(const char *string) {
    const char *end = string;
    while (*end != 0) end++;
    return end - string;
}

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
