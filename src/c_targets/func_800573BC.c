/* ido: 5.3 */
typedef int s32;
typedef struct {
    s32 base;
    s32 pos;
} Stream;

extern Stream D_8008B6B0;

/* Open the global read stream at base; callers keep the returned stream. */
Stream *func_800573BC(s32 base)
{
    Stream *s = &D_8008B6B0;

    s->base = base;
    s->pos = base;
    return s;
}
