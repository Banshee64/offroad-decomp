/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Number of active instances of sequence `seqId`. */
s32 SeqCountPlaying(s32 seqId)
{
    s32 count;
    SeqInstance *inst;
    u32 n;
    s32 total;

    if (SeqIsLoaded(seqId) == 0) {
        return 0;
    }
    total = 0;
    SeqLock();
    count = gSeqPlayer->numActive;
    inst = gSeqPlayer->instances;
    n = gSeqMaxInstances;
    if (count != 0) {
        while (n--) {
            if (inst->active) {
                count--;
                if (seqId == inst->seqId) {
                    total++;
                }
                if (count == 0) {
                    break;
                }
            }
            inst++;
        }
    }
    SeqUnlock();
    return total;
}

/* Collect the distinct sequence ids of the active instances. */
s32 SeqListPlaying(s32 *out)
{
    s32 count;
    SeqInstance *inst;
    u32 n;
    s32 pad; /* stack padding: retail frame size */
    s32 total;
    s32 found;
    s32 i;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    total = 0;
    SeqLock();
    count = gSeqPlayer->numActive;
    inst = gSeqPlayer->instances;
    n = gSeqMaxInstances;
    if (count != 0) {
        while (n--) {
            found = 0;
            if (inst->active) {
                for (i = 0; i < total; i++) {
                    if (inst->seqId == out[i]) {
                        found = 1;
                        break;
                    }
                }
                count--;
                if (!found) {
                    out[total++] = inst->seqId;
                }
                if (count == 0) {
                    break;
                }
            }
            inst++;
        }
    }
    SeqUnlock();
    return total;
}

/* Number of active instances started with tag `tag`. */
s32 SeqCountTag(s32 tag)
{
    s32 count;
    SeqInstance *inst;
    u32 n;
    s32 total;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    total = 0;
    SeqLock();
    count = gSeqPlayer->numActive;
    inst = gSeqPlayer->instances;
    n = gSeqMaxInstances;
    if (count != 0) {
        while (n--) {
            if (inst->active) {
                count--;
                if (tag == inst->tag) {
                    total++;
                }
                if (count == 0) {
                    break;
                }
            }
            inst++;
        }
    }
    SeqUnlock();
    return total;
}

/* Collect the distinct tags of the active instances. */
s32 SeqListTags(s32 *out)
{
    s32 count;
    SeqInstance *inst;
    u32 n;
    s32 pad; /* stack padding: retail frame size */
    s32 total;
    s32 found;
    s32 i;

    if (SeqIsOpen() == 0) {
        return 0;
    }
    total = 0;
    SeqLock();
    count = gSeqPlayer->numActive;
    inst = gSeqPlayer->instances;
    n = gSeqMaxInstances;
    if (count != 0) {
        while (n--) {
            found = 0;
            if (inst->active) {
                for (i = 0; i < total; i++) {
                    if (inst->tag == out[i]) {
                        found = 1;
                        break;
                    }
                }
                count--;
                if (!found) {
                    out[total++] = inst->tag;
                }
                if (count == 0) {
                    break;
                }
            }
            inst++;
        }
    }
    SeqUnlock();
    return total;
}
