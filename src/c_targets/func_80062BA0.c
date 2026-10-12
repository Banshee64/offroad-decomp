extern unsigned int D_80103374;
extern unsigned int func_80061B60(void);
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068FF0(unsigned int count);
void func_80062BA0(unsigned long long time) {
    unsigned long long newTime;
    unsigned int saved;
    saved = func_80061D00();
    D_80103374 = func_80061B60();
    newTime = D_80103374 + time;
    func_80068FF0(newTime);
    func_80061D20(saved);
}
