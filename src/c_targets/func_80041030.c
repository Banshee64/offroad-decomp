/* kmc-flags: -g */
#include "offroad_sound.h"

extern void VideoInit(void), RetraceCallback(void);
extern void VideoSetTickCallback(void (*callback)(void));
extern volatile s32 gRetraceCount;
extern u8 gAssetRomTable[];
extern void AssetTableSet(void *, s32);
extern void AssetLoadHudFonts(void), PadInit(void), TaskInit(void);
extern void func_80048350(void), func_80045940(void);
extern void GameStateInit(void), func_80044450(void);
extern void ClockClear(void), PadStartRead(void), GameModeStartTask(void);
extern void TaskCreate(void (*callback)(void), u32 flags);
extern void GameLoop(void);
extern s32 gNumPlayers, gFrameFuncDefault, gFrameFunc;

void GameMain(void)
{
    VideoInit();
    VideoSetTickCallback(RetraceCallback);
    while (gRetraceCount < 5) {}
    gRetraceCount = 0;
    AssetTableSet(gAssetRomTable, 41);
    AssetLoadHudFonts();
    PadInit();
    TaskInit();
    func_80048350();
    func_80045940();
    SoundInit();
    MasterVolumeInit();
    GameStateInit();
    gNumPlayers = 1;
    func_80044450();
    ClockClear();
    PadStartRead();
    TaskCreate(GameModeStartTask, 0xD000);
    gFrameFunc = gFrameFuncDefault;
    GameLoop();
}
