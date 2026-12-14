/* kmc-flags: -g */
#include "offroad_sound.h"

extern void VideoInit(void), RetraceCallback(void);
extern void VideoSetTickCallback(void (*callback)(void));
extern volatile s32 gRetraceCount;
extern u8 gAssetRomTable[];
extern void AssetTableSet(void *, s32);
extern void AssetLoadHudFonts(void), PadInit(void), TaskInit(void);
extern void BootStub(void), BootClearWriteOnlyFlags(void);
extern void GameStateInit(void), GameMainStub(void);
extern void ClockClear(void), PadStartRead(void), GameModeStartTask(void);
extern void TaskCreate(void (*callback)(void), u32 flags);
extern void GameLoop(void);
extern s32 gNumPlayers, gFrameFuncDefault, gFrameFunc;

/* Game entry: start video and wait five retraces, set up the asset table,
 * fonts, pads, tasks, sound and game state, then start GameModeStartTask and
 * run the main loop. */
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
    BootStub();
    BootClearWriteOnlyFlags();
    SoundInit();
    MasterVolumeInit();
    GameStateInit();
    gNumPlayers = 1;
    GameMainStub();
    ClockClear();
    PadStartRead();
    TaskCreate(GameModeStartTask, 0xD000);
    gFrameFunc = gFrameFuncDefault;
    GameLoop();
}
