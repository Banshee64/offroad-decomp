/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u32 resource;
    u32 file;
    u32 loaded;
    u32 cache;
} LoadEntry;
extern LoadEntry D_8006E190[12];
typedef struct {
    u8 unk00[0x18];
    u32 tag;
    u32 id;
    u32 unk20;
    u8 unk24[0x4C - 0x24];
    u32 asset;
    u32 cache;
} SpawnObject;
extern SpawnObject *D_80096A50[];
extern u32 D_8006D9E8[];
extern void func_80044410(void), func_80040E60(void), func_80040E84(u32);
extern SpawnObject *func_80044598(u32);
extern u32 func_80040DE8(u32, u32 *);

/* Spawn one object per id (loading its shared asset once), then run the
   first four default ids. */
void func_80031054(u32 *ids, s32 count)
{
    s32 i, n;
    u32 id;
    u32 cached;
    SpawnObject *object;

    for (i = 11; i >= 0; i--) D_8006E190[i].cache = 0;
    func_80044410();
    func_80040E60();
    for (i = 0; i < count; i++) {
        id = ids[i];
        func_80040E84(id);
        object = func_80044598(D_8006E190[id].resource);
        if (!D_8006E190[id].cache)
            D_8006E190[id].loaded = func_80040DE8(D_8006E190[id].file, &D_8006E190[id].cache);
        object->asset = D_8006E190[id].loaded;
        cached = D_8006E190[id].cache;
        object->tag = (i << 16) | 0x2000;
        object->unk20 = 0;
        object->id = id;
        object->cache = cached;
        D_80096A50[i] = object;
    }
    func_80040E60();
    n = 4;
    if (count < 4) n = count;
    for (i = 0; i < n; i++) func_80040E84(D_8006D9E8[i]);
}
