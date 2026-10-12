#include "offroad_types.h"

typedef struct OffroadStream {
    u32 unused00;
    u8 *cursor;
} OffroadStream;

extern void func_800501D4(void *destination, const void *source, u32 size, OffroadStream *stream);

void func_800573D0(const void *source, u32 size, OffroadStream *stream)
{
    func_800501D4(stream->cursor, source, size, stream);
    stream->cursor += size;
}
