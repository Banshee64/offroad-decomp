extern int D_80084A74;

int func_80051334(void) {
    register int value __asm__("$14");
    register int result __asm__("$2");
    value = D_80084A74;
    result = 1;
    if (value) return result;
    return 0;
}
