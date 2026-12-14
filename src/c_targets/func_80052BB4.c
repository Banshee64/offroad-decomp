/* ido: 5.3 */
/* section: .bss 0x8008B680 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Stop every track of the stop-pending instances through its driver, with a
 * temporary voice release time when useRelease is set. */
void SeqDoStopAll(s32 useRelease, s32 release)
{
    u8 n;
    u8 left;
    SeqInstance *inst;
    u8 *list;
    s32 tracksLeft;
    s32 slots;
    SeqTrack *track;
    s32 saved;

    if (SeqIsOpen() != 0) {
        SeqLock();
        n = (u8)gSeqMaxInstances;
        left = gSeqPlayer->numActive;
        inst = gSeqPlayer->instances;
        if (left != 0) {
            if (useRelease) {
                saved = SynthGetRelease();
                SynthSetRelease(release);
            }
            while (n--) {
                if (inst->active && inst->stopPending) {
                    tracksLeft = inst->numTracks;
                    inst->stopPending = 0;
                    list = inst->tracks;
                    slots = gSeqPlayer->tracksPerInstance;
                    while (slots--) {
                        if (*list != SEQ_NO_TRACK) {
                            track = &gSeqPlayer->tracks[*list];
                            gSeqDrivers[track->driver][SEQ_OP_STOP](track);
                            if (--tracksLeft == 0) {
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
                SynthSetRelease(saved);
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
    static SeqCallback *entry;

    if (SeqIsOpen() != 0) {
        SeqLock();
        used = gSeqPlayer->numCallbacks;
        i = (u8)gSeqMaxCallbacks;
        if (used != i) {
            entry = gSeqPlayer->callbacks;
            while (i--) {
                if (entry->active == 0) {
                    entry->id = id;
                    entry->value = 0;
                    entry->func = func;
                    gSeqPlayer->numCallbacks++;
                    break;
                }
                entry++;
            }
        }
        SeqUnlock();
    }
}

void SeqRemoveCallback(u8 id)
{
    static u8 i;
    static u8 left;
    static SeqCallback *entry;

    if (SeqIsOpen() != 0) {
        SeqLock();
        left = gSeqPlayer->numCallbacks;
        if (left != 0) {
            i = (u8)gSeqMaxCallbacks;
            entry = gSeqPlayer->callbacks;
            while (i--) {
                if (entry->active != 0) {
                    if (entry->id == id) {
                        entry->active = 0;
                        gSeqPlayer->numCallbacks--;
                        break;
                    }
                    if (--left == 0) {
                        break;
                    }
                }
                entry++;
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
