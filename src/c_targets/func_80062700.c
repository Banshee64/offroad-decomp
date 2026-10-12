extern unsigned int D_80085AC0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
void func_80062700(unsigned int mask) {
    unsigned int saved = func_80061D00();
    D_80085AC0 |= mask;
    func_80061D20(saved);
}
