extern void *alGlobals;
extern void func_8005C410(void *globals, void *config);

/* alInit: publish the first synthesizer before running its constructor. */
void func_8005C2D0(void *globals, void *config)
{
    if (alGlobals == 0) {
        alGlobals = globals;
        func_8005C410(globals, config);
    }
}
