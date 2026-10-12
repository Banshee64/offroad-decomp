/* kmc-flags: -g */
#include "offroad_types.h"
extern char D_80106770[2];
extern void func_8002FDD0(s32, s32, char *);

/* Draw a single character at (x, y). */
void func_8003048C(s32 x, s32 y, char c)
{
    char *text = D_80106770;

    text[0] = c;
    text[1] = 0;
    func_8002FDD0(x, y, text);
}
