/* ido: 5.3 */
/* section: .bss 0x8008B680 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern u8 D_80084B17;

void SeqDoStopAll(s32 useRelease, s32 release)
{
    u8 n;
    u8 left;
    SeqInstance *inst;
    u8 *list;
    s32 cnt;
    s32 m;
    SeqTrack *t;
    s32 old;

    if (SeqIsOpen() != 0) {
        SeqLock();
        n = (u8)gSeqMaxInstances;
        left = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (left != 0) {
            if (useRelease) {
                old = SynthGetRelease();
                SynthSetRelease(release);
            }
            while (n--) {
                if (inst->active && inst->stopPending) {
                    cnt = inst->numTracks;
                    inst->stopPending = 0;
                    list = inst->tracks;
                    m = gSeqPlayer->tracksPerInstance;
                    while (m--) {
                        if (*list != SEQ_NO_TRACK) {
                            t = &gSeqPlayer->tracks[*list];
                            gSeqDrivers[t->driver][SEQ_OP_STOP](t);
                            if (--cnt == 0) {
                                break;
                            }
                        }
                        list++;
                    }
                    if (--left == 0) {
                        break;
                    }
                }
                inst++;
            }
            if (useRelease) {
                SynthSetRelease(old);
            }
        }
        SeqUnlock();
    }
}

/* Retail never sets `active` here, so SeqOpCallback skips the new entry. */
void SeqAddCallback(u8 id, void (*func)(u8, s16))
{
    static u8 i;
    static u8 used;
    static SeqCallback *e;

    if (SeqIsOpen() != 0) {
        SeqLock();
        used = gSeqPlayer->numCallbacks;
        i = D_80084B17;
        if (used != i) {
            e = gSeqPlayer->callbacks;
            while (i--) {
                if (e->active == 0) {
                    e->id = id;
                    e->value = 0;
                    e->func = func;
                    gSeqPlayer->numCallbacks++;
                    break;
                }
                e++;
            }
        }
        SeqUnlock();
    }
}

void SeqRemoveCallback(u8 id)
{
    static u8 i;
    static u8 left;
    static SeqCallback *e;

    if (SeqIsOpen() != 0) {
        SeqLock();
        left = gSeqPlayer->numCallbacks;
        if (left != 0) {
            i = D_80084B17;
            e = gSeqPlayer->callbacks;
            while (i--) {
                if (e->active != 0) {
                    if (e->id == id) {
                        e->active = 0;
                        gSeqPlayer->numCallbacks--;
                        break;
                    }
                    if (--left == 0) {
                        break;
                    }
                }
                e++;
            }
        }
        SeqUnlock();
    }
}

u8 SeqGetEffectVolume(void)
{
    if (SeqIsOpen() == 0) {
        return 0;
    }
    return gSeqEffectVolume;
}

u8 SeqGetMusicVolume(void)
{
    if (SeqIsOpen() == 0) {
        return 0;
    }
    return gSeqMusicVolume;
}
