extern int func_80066100(void);
extern void func_80066130(unsigned int status);

/* osSpTaskStartGo: wait for SP readiness, then clear halt/broke/signals. */
void func_8005DA8C(void *task)
{
    while (func_80066100()) {
    }
    func_80066130(0x125);
}

#ifndef OFFROAD_HOST_TEST
/* Original alignment bytes before osSpTaskYield. */
__asm__(".space 8");
#endif
