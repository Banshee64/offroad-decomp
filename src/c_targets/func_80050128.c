/* kmc-flags: -g */
#include "offroad_audio.h"
#include "offroad_sound.h"

extern u8 D_8012C508[]; /* audio heap (ALHeap) */
extern s32 gSoundReady;
extern void *alHeapDBAlloc(void *file, s32 line, void *heap, s32 num, u32 size);
extern u32 SeqGetRangeLoadSize(s32 firstId, s32 count);
extern void SeqLoadRange(s32 firstId, s32 count, void *dst);

/* Load every sequence, then let the game start sounds. */
void func_80050128(void)
{
    u32 size = SeqGetRangeLoadSize(0, SeqGetNumSequences());
    void *memory = alHeapDBAlloc(0, 0, D_8012C508, 1, size);

    SeqLoadRange(0, SeqGetNumSequences(), memory);
    gSoundReady = 1;
}
/* OFFROAD_TRAILING_ZERO_PADDING */
