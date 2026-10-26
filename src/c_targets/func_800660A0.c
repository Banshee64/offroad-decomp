/* OFFROAD_TRAILING_ZERO_PADDING */
void func_800660A0(void *src, void *dest, int len) {
    int i;
    unsigned char *s = (unsigned char *)src;
    unsigned char *d = (unsigned char *)dest;
    for (i = 0; i < len; i++) *d++ = *s++;
}
