extern void *alGlobals;
extern void func_8005CAA0(void *globals);

/* alClose: delete the supplied synthesizer while the global remains visible. */
void func_8005C2FC(void *globals)
{
    if (alGlobals != 0) {
        func_8005CAA0(globals);
        alGlobals = 0;
    }
}
