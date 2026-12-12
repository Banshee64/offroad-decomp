#include "offroad_names.h"
extern char D_8015E5E8;
extern void osSendMesg(void *queue, int count, int state);
void func_80066610(void) { osSendMesg(&D_8015E5E8, 0, 0); }
