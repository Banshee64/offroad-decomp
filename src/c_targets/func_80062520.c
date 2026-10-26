/* OFFROAD_TRAILING_ZERO_PADDING */
extern unsigned int D_80085AC0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
void func_80062520(unsigned int mask) {
    unsigned int saved = func_80061D00();
    D_80085AC0 &= ~mask | 0x401;
    func_80061D20(saved);
}
