#include "offroad_scheduler_matching.h"

extern int D_80102210, D_8006DA10;
extern u32 D_8006D008, D_800903BC[];
extern void func_8004CDD0(void), func_8004CF20(void), func_8004D030(void);
extern void func_80048188(void);
extern OffroadSchedulerItem *func_80043CF0(OffroadSchedulerCallback, u32);
extern OffroadSchedulerItem *func_80043E28(OffroadSchedulerCallback, u32);

#ifdef OFFROAD_HOST_TEST
#define LOCAL_TEST(flags, value) (*(flags) & (value))
#define ENTRY_READY(value) ((void)0)
#else
/* Keep the local mask after its flag reload and retain the ROM's delay slots. */
#define LOCAL_TEST(flags, value) ({ u32 bits = *(flags); \
    register u32 m __asm__("$3"); \
    __asm__ volatile("" : "=r"(bits) : "0"(bits) : "$3"); \
    m = (value); __asm__ volatile("" : "=r"(m) : "0"(m)); bits & m; })
#define ENTRY_READY(value) __asm__ volatile("nop" : : "r"(value))
#endif

void func_800110B0(void) {
    int i;
#ifndef OFFROAD_HOST_TEST
    u8 frame_reserve[8];
    register u32 first_mask __asm__("$19");
    register u32 second_mask __asm__("$18");
#else
    u32 first_mask, second_mask;
#endif
    volatile u32 *flags;
    OffroadSchedulerCallback entry;
    OffroadSchedulerItem *item;
    if (D_80102210 != 3) goto done;
    if (!(D_8006D008 & 1)) goto done;
    i = 0;
    if (D_8006DA10 <= 0) goto done;
    first_mask = 0x00100000;
    second_mask = 0x00200000;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(first_mask), "r"(second_mask));
#endif
    flags = D_800903BC;
    do {
        if (*flags & first_mask) { entry = func_8004CDD0; ENTRY_READY(entry); }
        else if (*flags & second_mask) { entry = func_8004CF20; ENTRY_READY(entry); }
        else if (LOCAL_TEST(flags, 0x00400000)) entry = func_8004D030;
        else goto extra;
        item = func_80043CF0(entry, 2);
        item->unk14 = i;
extra:
        if (LOCAL_TEST(flags, 0x00020000) && D_8006DA10 < 2)
            func_80043E28(func_80048188, 2);
        i++;
        flags++;
    } while (i < D_8006DA10);
done:
#ifndef OFFROAD_HOST_TEST
    /* Preserve the original frame's unused eight-byte local area. */
    __asm__ volatile("" : "=m"(frame_reserve));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();

/* Preserve the unreferenced return-only tail without assigning it a role. */
void func_800111E4(void) {}
