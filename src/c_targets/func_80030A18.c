#include "offroad_dma_matching.h"
extern char D_80106788[16];
extern s32 func_80030D98(char *);
extern void func_80030CDC(char *, char *), func_80030718(char **, s32);
char *func_80030A18(s32 value, char *suffix)
{
    char *text;
    SCHEDULER_RESULT(char *, result);
    s32 length = func_80030D98(suffix);
    text = D_80106788 + 15 - length;
    func_80030CDC(text, suffix);
    if (value <= 0) {
        *--text = '0';
    } else {
        func_80030718(&text, value);
    }
    result = text;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
