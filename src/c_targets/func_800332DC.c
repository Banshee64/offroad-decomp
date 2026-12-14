/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile u32 gCreditsTextFlags, gCreditsAuxX, gCreditsPromptSuffix, gCreditsTextX, gCreditsTextY, D_800970A4, gCreditsAuxY, gCreditsCountX, gCreditsCountY;
/* D_800970A4: write-only, cleared here with the credits text words; never read */
extern u32 gTextCreditsToStart[];

/* Set the credits text layout: flags 4, text at (256, 352), count at
   (256, 332), aux at (20, 352), prompt suffix gTextCreditsToStart.
   QUESTIONABLE (judgement call): exact only with the three values held in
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
    Word textFlags = {4};
    Word x = {256};
    Word y = {352};
    gCreditsTextFlags = textFlags.v;
    gCreditsAuxX = 20;
    gCreditsPromptSuffix = (u32)(unsigned long)gTextCreditsToStart;
    gCreditsTextX = x.v;
    gCreditsTextY = y.v;
    D_800970A4 = 0;
    gCreditsAuxY = y.v;
    gCreditsCountX = x.v;
    gCreditsCountY = 332;
}
