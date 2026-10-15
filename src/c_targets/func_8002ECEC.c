/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 sound;
    u32 flags;
    s32 hi;
    s32 lo;
    s32 fadeHi;
    s32 fadeLo;
    float scaleHi;
    float scaleLo;
    float max;
} SoundZone; /* 0x24 bytes */

typedef struct {
    u8 unk0[0x20];
    s32 id;
    u8 unk24[0x10];
    float x;
} ZoneObject;

typedef struct {
    ZoneObject *obj;
    s32 wait;
    SoundZone *zones;
    s32 zone;
    s32 unk10;
    s32 handle;
    s32 sound;
    s32 volume;
    s32 target;
} ZoneData;

typedef struct {
    u8 unk0[4];
    void *next;
    u8 unk8[0xC];
    ZoneData d;
} ZoneTask;

typedef struct {
    u32 flags;
    u8 unk4[0x70];
    float x;
    u8 unk78[0x2F4 - 0x78];
} Vehicle; /* 0x2F4 bytes */

typedef struct {
    s16 count;
    s16 sound;
    u8 unk4[0xC];
} SoundSlot;

extern ZoneTask *D_80106000;
extern Vehicle D_80103BF0[];
extern s32 D_800D5310[];
extern s32 D_8006D708;
extern s32 D_8006DA10;
extern float D_8007F94C;
extern SoundSlot *D_80081830;
extern s32 D_800D5924;
extern s32 D_80102210;
extern u8 D_8002F2FC[];
extern u8 D_8002F42C[];
extern s32 func_80006C10(s32);
extern void func_80043E28(void *, s32);
extern void func_80043EBC(void *, s32);
extern void func_8004407C(s32);
extern s32 func_80044158(s32, s32);
extern s32 func_8004424C(void *);
extern void func_80046EE0(s32, s32);
extern s32 func_80047668(s32);
extern void func_80048068(s32);

/* Sound-zone step: fade the zone's sound with track position and distance. */
void func_8002ECEC(void)
{
    SoundZone *z;
    ZoneData *d;
    s32 pos;
    s32 sound;
    s32 v;
    s32 h;
    float dist;
    float dist2;

    z = &D_80106000->d.zones[D_80106000->d.zone];
    d = &D_80106000->d;
    if (z->sound == 0x28B) {
        D_8006D708++;
    }
    pos = D_80103BF0[D_800D5310[0]].flags & 8;
    if (D_8006DA10 == 2) {
        pos &= D_80103BF0[D_800D5310[1]].flags;
    }
    pos |= z->sound == 0;
    pos |= D_80102210 == 4;
    if (!pos) {
        if (D_80106000->d.wait != 0 && func_80044158(D_80106000->d.wait, -1) == 0) {
            pos = 1;
        }
    }
    if (pos) {
        func_80043EBC(D_8002F2FC, 0);
        return;
    }
    if (z->flags & 4) {
        pos = func_80006C10(d->target);
    } else {
        pos = func_80006C10(D_80106000->d.obj->id);
    }
    if (pos < z->lo) {
        d->zone++;
    } else {
        sound = 0;
        if (pos < z->hi) {
            sound = z->sound;
        }
        if (sound != 0) {
            if (sound != d->sound) {
                d->handle = func_80047668(sound);
            }
            if (d->handle != 0) {
                d->sound = D_80081830[d->handle].sound;
            } else {
                d->sound = 0;
            }
            if (sound == d->sound) {
                if (pos < 0) {
                    pos += z->fadeLo;
                    if (pos > 0) {
                        pos = 0;
                    }
                    if (z->flags & 1) {
                        dist = D_80106000->d.obj->x - D_80103BF0[D_800D5310[0]].x;
                        if (dist < 0.0f) {
                            dist = -dist;
                        }
                        if (D_8006DA10 == 2) {
                            dist2 = D_80106000->d.obj->x - D_80103BF0[D_800D5310[1]].x;
                            if (dist2 < 0.0f) {
                                dist2 = -dist2;
                            }
                            if (dist < dist2) {
                                dist2 = dist;
                            }
                            dist = dist2;
                        }
                        pos -= (s32)(dist * D_8007F94C);
                        if (pos < z->lo) {
                            pos = z->lo;
                        }
                    }
                    d->volume = z->scaleLo * (float)(pos - z->lo);
                } else {
                    pos -= z->fadeHi;
                    if (pos < 0) {
                        pos = 0;
                    }
                    if (z->flags & 1) {
                        dist = D_80106000->d.obj->x - D_80103BF0[D_800D5310[0]].x;
                        if (dist < 0.0f) {
                            dist = -dist;
                        }
                        if (D_8006DA10 == 2) {
                            dist2 = D_80106000->d.obj->x - D_80103BF0[D_800D5310[1]].x;
                            if (dist2 < 0.0f) {
                                dist2 = -dist2;
                            }
                            if (dist < dist2) {
                                dist2 = dist;
                            }
                            dist = dist2;
                        }
                        pos += (s32)(dist * D_8007F94C);
                        if (pos > z->hi) {
                            pos = z->hi;
                        }
                    }
                    d->volume = z->scaleHi * (float)(z->hi - pos);
                }
                if (z->max < (float)d->volume) {
                    d->volume = z->max;
                }
                func_80046EE0(d->handle, d->volume);
                if (z->flags & 2) {
                    h = func_8004424C(D_8002F42C);
                    if (h != 0) {
                        func_8004407C(h);
                    }
                    v = d->volume - 0x10;
                    if (v <= 0) {
                        v = 0;
                    }
                    v = D_800D5924 - v;
                    if (v <= 0) {
                        v = 1;
                    }
                    func_80046EE0(0, v);
                }
            } else {
                if (d->handle != 0 && (z->flags & 2) && D_80081830->count < D_800D5924 &&
                    func_8004424C(D_8002F42C) == 0) {
                    func_80043E28(D_8002F42C, 0x2800);
                }
                d->handle = 0;
                d->sound = 0;
                d->volume = 0;
            }
        } else if (d->handle != 0) {
            if ((z->flags & 2) && D_80081830->count < D_800D5924 && func_8004424C(D_8002F42C) == 0) {
                func_80043E28(D_8002F42C, 0x2800);
            }
            if (d->sound == D_80081830[d->handle].sound) {
                func_80048068(d->handle);
            }
            d->handle = 0;
            d->sound = 0;
            d->volume = 0;
        }
    }
    func_80043EBC(D_80106000->next, 1);
}
