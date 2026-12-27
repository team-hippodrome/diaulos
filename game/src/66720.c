#include "global.h"
#include "DiaulosPort.h"
#include "65820.h"

extern u8 fragment15_ROM_START;
extern u8 fragment67_ROM_START;
extern u8 fragment68_ROM_START;
extern void Port_BootSceneApply(void); // PORT: PORT_BOOT_SCENE (src/port/boot_scene.cpp)

void Game_State17_Boot(void) {
    Fragment_LoadAndCall(((u32)((s32)&D_83F00000 & 0x0FF00000) >> 20) - 0x10,
        &fragment15_ROM_START, &fragment16_ROM_START, 0, 0);
    Fragment_LoadAndCall(((u32)((s32)&D_82900000 & 0x0FF00000) >> 20) - 0x10,
        &fragment67_ROM_START, &fragment68_ROM_START, 0, 0);
    Game_SetState(1);
    Port_BootSceneApply(); // PORT: PORT_BOOT_SCENE: the first boot goes on into the requested scene
}
