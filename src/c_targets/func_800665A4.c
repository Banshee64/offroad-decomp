#include "offroad_types.h"
extern s32 D_80085E20;  /* __osSiAccessQueueEnabled */
extern u8 D_8015E5E8[]; /* __osSiAccessQueue */
extern void *D_800903A0[];
extern void func_80061EF0(void *, void **, s32); /* osCreateMesgQueue */
extern s32 func_80062570(void *, void *, s32);   /* osSendMesg */
extern s32 func_800623F0(void *, void **, s32);  /* osRecvMesg */

/* __osSiCreateAccessQueue (also emitted at 0x80066550), inlined here */
static __inline__ void create_access_queue(void)
{
    D_80085E20 = 1;
    func_80061EF0(D_8015E5E8, D_800903A0, 1);
    func_80062570(D_8015E5E8, 0, 0);
}

/* __osSiGetAccess */
void func_800665A4(void)
{
    void *dummy;

    if (!D_80085E20) {
        create_access_queue();
    }
    func_800623F0(D_8015E5E8, &dummy, 1);
}
