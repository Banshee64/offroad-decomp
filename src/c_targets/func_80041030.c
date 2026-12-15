/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"
#include "offroad_os.h"

extern void VideoInit(void), RetraceCallback(void);
extern volatile s32 gRetraceCount;
extern u8 gAssetRomTable[];
extern void AssetLoadHudFonts(void), PadInit(void), TaskInit(void);
extern void BootStub(void), BootClearWriteOnlyFlags(void);
extern void GameStateInit(void), GameMainStub(void);
extern void ClockClear(void), GameModeStartTask(void);
extern void GameLoop(void);

/* Game entry: start video and wait five retraces, set up the asset table,
 * fonts, pads, tasks, sound and game state, then start GameModeStartTask and
 * run the main loop. */
void GameMain(void)
{
    VideoInit();
    VideoSetTickCallback(RetraceCallback);
    while (gRetraceCount < 5) {}
    gRetraceCount = 0;
    AssetTableSet((AssetEntry *)gAssetRomTable, 41); /* the ROM table holds AssetEntry records */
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
