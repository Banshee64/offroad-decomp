/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile u32 gCreditsTextFlags, D_801032EC, gCreditsPromptSuffix, gCreditsTextX, D_801021B8, D_800970A4, D_8012C20C, D_8015E638, gCreditsCountY;
extern u32 gTextCreditsToStart[];

/* QUESTIONABLE (judgement call): exact only with the three values held in
   single-member union locals. Retail materialises 4/256/352 at the top
   (li v0,4; li a0,256; li v1,352) ahead of their first stores. GCC 2.7.2's
   sched1 sinks any single-set pseudo to its first use (sched.c
   birthing_insn_p: reg_n_sets == 1), so retail's pseudos had two sets.
   A union constructor emits a CLOBBER before the store (expr.c
   store_constructor), which flow keeps and counts as a set. No other
   natural source found that gives an SImode pseudo a second set. */
typedef union { u32 v; } Word;

void CreditsLayoutInit(void)
{
    Word m = {4};
    Word x = {256};
    Word y = {352};
    gCreditsTextFlags = m.v;
    D_801032EC = 20;
    gCreditsPromptSuffix = (u32)(unsigned long)gTextCreditsToStart;
    gCreditsTextX = x.v;
    D_801021B8 = y.v;
    D_800970A4 = 0;
    D_8012C20C = y.v;
    D_8015E638 = x.v;
    gCreditsCountY = 332;
}
