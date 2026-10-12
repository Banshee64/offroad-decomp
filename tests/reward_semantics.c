#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "offroad_rewards.h"

void func_800464AC(OffroadRewardEntity *, int, int);
void func_80046600(OffroadRewardEntity *, int);
void func_80046624(OffroadRewardEntity *, int);
void func_80046654(OffroadRewardEntity *, int);
void func_800466D8(OffroadRewardEntity *, int);
OffroadRewardApply D_80080028[4] = {
    func_80046600, func_80046654, func_80046624, func_800466D8
};
const char *D_80080038[4] = {" NITRO", "0K CASH", " SUPERNITRO", " ANTI-CRUSH HELMET"};
int D_80102218[2][4], D_800D5310[2], D_80097168[2];
signed char D_800959A0[2];
OffroadRewardEntity D_80103BF0[2];
OffroadSchedulerItem *D_80101F84[2], *currentSchedulerItem;
int D_8006DA10, D_8006D0A0, D_800969AC, D_801033E0;
u32 D_80100130;
static OffroadSchedulerItem task;
static int slot, fail, allocations, sounds, draws, toggles, delay, drawnY, drawnAmount;
static const char *drawnLabel;

int func_8003142C(OffroadRewardEntity *entity) { (void)entity; return slot; }
void func_800475FC(int id, int volume, float pitch, int owner) {
    assert(id == 0x43B && volume == 255 && pitch == 1.0f && owner == slot);
    sounds++;
}
OffroadSchedulerItem *func_80043E6C(OffroadSchedulerCallback callback, u32 mask) {
    assert(callback == func_800462F8 && mask == 0x2800);
    allocations++;
    if (fail) return 0;
    task.callback = callback;
    return &task;
}
void func_80043EBC(void *callback, int value) {
    assert(callback == currentSchedulerItem->callback);
    delay = value;
}
void func_8002FB10(int value) { assert(value == (toggles % 2 == 0)); toggles++; }
void func_80030B00(int x, int y, int amount, const char *label) {
    assert(x == 256); draws++; drawnY = y; drawnAmount = amount; drawnLabel = label;
}
static void reset(void) {
    memset(&task, 0, sizeof(task));
    memset(D_80103BF0, 0, sizeof(D_80103BF0));
    memset(D_80102218, 0, sizeof(D_80102218));
    memset(D_800959A0, 0, sizeof(D_800959A0));
    memset(D_80101F84, 0, sizeof(D_80101F84));
    memset(D_80097168, 0, sizeof(D_80097168));
    D_800D5310[0] = 0; D_800D5310[1] = 1;
    slot = fail = allocations = sounds = draws = toggles = delay = 0;
    D_8006DA10 = D_8006D0A0 = 0; D_800969AC = 1;
    D_80100130 = 0x80; D_801033E0 = 0;
    currentSchedulerItem = &task; task.callback = func_800462F8;
}
int main(void) {
    int first, pending;
    OffroadRewardEntity *e = &D_80103BF0[0];
    assert(sizeof(*e) == 0x2F4);
    assert(offsetof(OffroadRewardEntity, nitro) == 0x2C8);
    assert(offsetof(OffroadRewardEntity, helmetValue) == 0x2C0);
    reset(); e->nitro = 98; func_80046600(e, 4); assert(e->nitro == 99);
    func_80046600(e, -105); assert(e->nitro == -6);
    e->flags = 4; func_80046624(e, 110); assert(e->nitro == 99 && e->flags == 0x1000004);
    func_800466D8(e, 3); assert(e->helmetValue == 3600);
    func_80046654(&D_80103BF0[1], 9); assert(D_80097168[0] == 0);
    func_80046654(e, 9); assert(D_80097168[0] == 9);

    reset(); func_800464AC(e, REWARD_CASH, 3);
    assert(D_80097168[0] == 12 && sounds == 0 && allocations == 0);
    e->flags = 2; fail = 1; func_800464AC(e, REWARD_NITRO, 105);
    assert(e->nitro == 99 && D_80102218[0][0] == 105 && sounds == 1);
    assert(!D_800959A0[0] && !D_80101F84[0]);
    fail = 0; func_800464AC(e, REWARD_CASH, 2);
    assert(D_80102218[0][1] == 8 && task.unk14 == 1 && task.unk18 == 120);
    assert(task.unk1C == 0 && D_800959A0[0] == 1 && D_80101F84[0] == &task);
    task.unk18 = 59; func_800464AC(e, REWARD_CASH, 1); assert(task.unk18 == 60);
    task.unk18 = 75; func_800464AC(e, REWARD_CASH, 1); assert(task.unk18 == 75);
    task.unk18 = 10; func_800464AC(e, REWARD_HELMET, 1); assert(task.unk18 == 10);
    D_80101F84[0] = 0; func_800464AC(e, REWARD_NITRO, 1); assert(allocations == 2);

    reset(); slot = 1; e = &D_80103BF0[1]; e->flags = 2;
    func_800464AC(e, REWARD_HELMET, 2);
    D_80102218[1][REWARD_CASH] = 8; D_8006DA10 = 1;
    task.unk18 = 1; func_800462F8();
    assert(task.unk18 == 0 && task.unk14 == REWARD_HELMET && delay == 1);
    assert(draws == 1 && toggles == 2 && drawnY == 352 && drawnAmount == 2);
    assert(drawnLabel == D_80080038[3] && D_80100130 == 0x84 && D_801033E0 == 32);
    D_800969AC = 5; func_800462F8();
    assert(task.unk14 == REWARD_CASH && task.unk18 == 115 && D_80102218[1][3] == 0);
    D_8006DA10 = 0; D_8006D0A0 = 0; func_800462F8(); assert(drawnY == 262);
    D_8006D0A0 = 1; draws = toggles = 0; task.unk18 = 0; func_800462F8();
    assert(draws == 0 && toggles == 0 && delay == -1);
    assert(!D_800959A0[1] && !D_80101F84[1] && D_80102218[1][1] == 0);
    for (first = 0; first < 4; first++) {
        for (pending = 0; pending < 4; pending++) {
            reset(); task.unk14 = first; task.unk18 = 0;
            D_80102218[0][first] = 2; D_80102218[0][pending] = 3;
            D_800959A0[0] = 1; D_80101F84[0] = &task;
            D_800969AC = 125; func_800462F8();
            assert(D_80102218[0][first] == 0);
            if (first == pending) {
                assert(delay == -1 && !D_800959A0[0] && !D_80101F84[0]);
            } else {
                assert(delay == 1 && task.unk14 == (u32)pending);
                assert((s32)task.unk18 == -5 && D_800959A0[0]);
            }
        }
    }
    puts("reward semantics: all six functions passed");
    return 0;
}
