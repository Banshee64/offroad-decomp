/* Audio heap init: align the base up to 16 bytes, then set the length, a
 * zero allocation count and the cursor. Covers 0x8005C380..0x8005C3C0;
 * 0x8005C3A0 is only the join label reached by the aligned arm's j. */
typedef struct {
    unsigned char *base;
    unsigned char *cur;
    int len;
    int count;
} AudioHeap;

void func_8005C380(AudioHeap *hp, unsigned char *base, int len) {
    int extraAlign = 16 - ((int)base & 15);

    if (extraAlign != 16) {
        hp->base = base + extraAlign;
    } else {
        hp->base = base;
    }
    hp->len = len;
    hp->count = 0;
    hp->cur = hp->base;
}
