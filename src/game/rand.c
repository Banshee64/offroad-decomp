/* Random numbers from the 1024-entry table (0x80046700-0x800469E0).
 * One retail object: a pad word follows it. */
/* module: 0x80046700 0x800469E0 */
/* kmc-flags: -g */
/* kmc-rodata: 0x800879D0 */
#include "offroad_types.h"
#include "offroad_racer.h"
#include "offroad_names.h"
#include "offroad_dma_matching.h"

extern u32 gRandIndex;
extern u32 gRandIndexA;
extern float gRandTable[];
extern float RandSignedA(void);
extern float RandSigned(void);

/* Seed both random-table cursors (gRandIndex, gRandIndexA) with seed & 0x3FF. */
void RandSetIndex(u32 seed)
{
    seed &= 0x3FF;
    gRandIndex = seed;
    gRandIndexA = seed;
}

/* Skip one entry of the random table (cursor gRandIndex). */
void RandSkip(void)
{
    gRandIndex++;
}

/* Next value of the 1024-entry random table gRandTable, cursor gRandIndexA. */
float RandSignedA(void) {
    u32 index = gRandIndexA;
    float sample = gRandTable[index];

    gRandIndexA = (index + 1) & 0x3FF;
    return sample;
}

/* |RandSignedA()|, like RandAbs for RandSigned. */
float RandAbsA(void)
{
    float value = RandSignedA();

    return __builtin_fabsf(value);
}

/* Random integer in [-n, n] from RandSignedA (a value in [-1, 1)). */
s32 RandRangeA(s32 n)
{
    float range = 2.0f * n + 0.99999f;

    return (s32)(range * ((RandSignedA() + 1.0f) * 0.5f)) - n;
}

/* Random integer in [0, limit] from |RandSignedA() * (limit + 0.99999)|. */
s32 RandUpToA(u32 limit)
{
    double converted = (double)limit;
    float fraction = 0.99999f;
    float extent, sample;
    s32 result;
    extent = (float)converted + fraction;
    sample = RandSignedA();
    result = (s32)__builtin_fabsf(extent * sample);
    return result;
}

/* Next value of the 1024-entry random table gRandTable, cursor gRandIndex. */
float RandSigned(void) {
    u32 index = gRandIndex;
    float sample = gRandTable[index];
    gRandIndex = (index + 1) & 0x3FF;
    return sample;
}

/* |RandSigned()|: a random value in [0, 1). */
float RandAbs(void) {
    float value = RandSigned();

    return __builtin_fabsf(value);
}

/* Random integer in [-n, n] from RandSigned (a value in [-1, 1)). */
s32 RandRange(s32 n)
{
    float range = 2.0f * n + 0.99999f;

    return (s32)(range * ((RandSigned() + 1.0f) * 0.5f)) - n;
}

/* Random integer in [0, limit] from |RandSigned() * (limit + 0.99999)|. */
s32 RandUpTo(u32 limit)
{
    double converted = (double)limit;
    float fraction = 0.99999f;
    float extent, sample;
    s32 result;
    extent = (float)converted + fraction;
    sample = RandSigned();
    result = (s32)__builtin_fabsf(extent * sample);
    return result;
}
