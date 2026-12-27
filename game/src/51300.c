#include "global.h"
#include <PR/os_internal_reg.h>
#include "4F800.h"
#include "4CC20.h"
#include "56F90.h"
#include "585D0.h"
#include "615D0.h"
#include "65820.h"
#include "dp_intro.h"
#include "3280.h"
#include "3E40.h"
#include "47580.h"
#include "57C0.h"
extern void _bzero(void *, s32);

extern void Sched_InitClientQueue();
extern void Sched_AddClient();
void GbTower_AudioThread(s32 arg0) {
    CallbackThread_80050700 callback = (CallbackThread_80050700)Util_ConvertAddrToVirtAddr(D_815097B0);
    __osSetFpcCsr(0x01000C01);
    Sched_InitClientQueue(gGbAudioClient, 0, 1);
    Sched_AddClient(gGbAudioClient);
loop:
    Sched_WaitClientQueue(gGbAudioClient);
    if (gSched.shutdownCounter >= 0x15) {
        goto loop;
    }
    callback(gGbAudioClient);
    goto loop;
}

void GbTower_EmuThread(s32 arg0) {
    CallbackThread_800507B8 callback1 = (CallbackThread_800507B8)Util_ConvertAddrToVirtAddr(D_81509440);
    CallbackThread_800507B8 callback2 = (CallbackThread_800507B8)Util_ConvertAddrToVirtAddr(D_81509674);
    __osSetFpcCsr(0x01000C01);
    Sched_InitClientQueue(gGbEmuClient, 0, 1);
    Sched_AddClient(gGbEmuClient);
    callback1(gGbEmuClient);
    osStartThread(&gGbAudioClient->thread);
loop:
    Sched_WaitClientQueue(gGbEmuClient);
    if (gSched.shutdownCounter >= 0x15) {
        goto loop;
    }
    callback2(gGbEmuClient);
    goto loop;
}

// PORT: main_pool_alloc is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h

// PORT: ResourceManager_Init is declared in port_types.h
extern u8 *Icon_LoadForPokemon(u8 *, s32, u8 *);
extern void func_8004C398(void);
// Builds six 40-by-40 RGBA16 party-icon slots for the GB Tower state at +0x2204.
// Deck_ReadEntries supplies the party records; Icon_LoadForPokemon renders each icon.
//@src/615D0.c
//@src/4CC20.c
u8 *GbTower_LoadPartyIcons(void) {
    u8 *result;
    u8 *allocated;
    s32 port;
    u8 party[6][88];
    u8 *handle;
    s32 count;
    s32 i;
    u8 *cursor;

    allocated = (u8 *)main_pool_alloc(19200, 0);
    result = NULL;
    if (allocated != NULL) {
        port = GbSave_GetActivePort();
        _bzero(allocated, 19200);
        if (port != -1) {
            main_pool_push_state(0x6769636E);
            if (GbSave_LoadMainSaveBuffer(port) != 0) {
                handle = Deck_Open(32, port, 0, 0);
                count = Deck_ReadEntries(party[0], 6, handle);
                Deck_Close(handle);
                ResourceManager_Init(8);
                cursor = allocated;
                for (i = 0; i < count; i++) {
                    Icon_LoadForPokemon(cursor, 0, party[i]);
                    cursor += 3200;
                }
                func_8004C398();
                result = allocated;
            }
            main_pool_pop_state(0x6769636E);
        }
    }
    return result;
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_alloc is declared in main_pool.h
extern void Fragment_Load(s32, void *, void *);
extern void *Font_OpenArchive(void);// PORT: as defined in game/src/47580.c
// PORT: Font_GetFontAsset is declared in 47580.h

// Same code as Pokemon Stadium's GbTower_Start (src/gb_tower_audio.c): allocates the
// emulator state (D_801281B0) and audio thread (D_801281B4), loads the fragment at
// 0x81500000, and starts both threads. GS takes both fonts from the archive returned
// by Font_OpenArchive, stores GbTower_LoadPartyIcons's result at 0x2204, and keeps the poll mask
// in D_801281B8.
void GbTower_Start(void *arg0) {
    void *archive;

    main_pool_push_state(0x4742454D);
    gGbEmuClient = main_pool_alloc(sizeof(GbEmuClient), 0);
    gGbAudioClient = main_pool_alloc(sizeof(GbAudioClient), 0);
    Fragment_Load((((u32)D_81500000 & 0x0FF00000) >> 20) - 0x10, D_15877A0, D_15B9B60);
    archive = Font_OpenArchive();
    gGbEmuClient->font1 = (u8 *)Font_GetFontAsset(archive, 1);
    gGbEmuClient->font2 = (u8 *)Font_GetFontAsset(archive, 2);
    gGbEmuClient->partyIcons = (u16 (*)[6][0x640])GbTower_LoadPartyIcons();
    memcpy(&gGbEmuClient->buttonBindings, arg0, GB_EMU_CLIENT_LAUNCH_SIZE);
    osCreateMesgQueue(&gGbEmuClient->queue, &gGbEmuClient->exitMesg, 1);
    osCreateThread(&gGbAudioClient->thread, 10, GbTower_AudioThread, NULL,
                   gGbAudioClient->stack + sizeof(gGbAudioClient->stack), 17);
    osCreateThread(&gGbEmuClient->thread, 8, GbTower_EmuThread, NULL,
                   gGbEmuClient->stack + sizeof(gGbEmuClient->stack), 15);
    D_801281B8 = GbTower_SetPollMask(0);
    osStartThread(&gGbEmuClient->thread);
}


void *GbTower_RecvExitMesg(void) {
    void *sp1C;

    osRecvMesg(&gGbEmuClient->queue, &sp1C, 1);
    return sp1C;
}

extern void Sched_RemoveClient();
/* Stops the GB Tower emulator: restores the caller's state and poll mask,
 * blanks the screen, destroys both threads and frees their memory.
 * pj64 (Dec 20 hunt on a382167): hit exiting GB Tower back to White City, called from Game_State04_GbTower+0x17C. */
// PORT: main_pool_pop_state is declared in main_pool.h
void GbTower_Stop(void *arg0) {
    memcpy(arg0, &gGbEmuClient->buttonBindings, GB_EMU_CLIENT_LAUNCH_SIZE);
    GbTower_SetPollMask(D_801281B8);
    osViBlack(1);
    Display_ApplyPendingVideoMode();
    Sched_RemoveClient(gGbEmuClient);
    Sched_RemoveClient(gGbAudioClient);
    osDestroyThread(&gGbEmuClient->thread);
    osDestroyThread(&gGbAudioClient->thread);
    main_pool_pop_state(0x4742454D);
}
