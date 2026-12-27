#include "global.h"
#include "fragment14.h"
#include "mod_cups.h" // PORT
#include "72720.h"
#include "4420.h"
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)
#include "enhancements/uber_rentals.h" // PORT
#include "enhancements/easy_rentals.h" // PORT
u8 StageContext_GetFadeMode(void); // PORT: declaration kept from the port branch (merge)
s32 StageFade_StartFromTransparent(s32 duration); // PORT: declaration kept from the port branch (merge)
void StageContext_Deactivate(void); // PORT: declaration kept from the port branch (merge)

// PORT: D_446E30 is declared in a header
// PORT: D_447D00 is declared in a header

// The empty record func_8130251C copies into the selection slots.
const u8 D_813122A0[16] = { 0 };

// PORT: the screen state and the fragment's globals are host-defined. On the N64 they are 0x1A170 bytes at 0x81317800
// and the words at 0x81331970..0x81331984 (the tail of a 0x1A188-byte block func_813029F0 zeroes).
Fragment14State D_81317800;
u8 *D_81331970;                  // the background image (Fragment14_PreloadSelectionResource)
void *D_81331974;                // the widget tree
u8 *D_81331978;                  // the rental table (func_80071B20)
unk_D_8009DF70_24 *D_8133197C;   // the setup record
void *D_81331980;                // the rental archive
s32 D_81331984;                  // 1: cancelled

// Registers the background (widget D_81331970), its lower half (+2) and the title strip (+1).
void func_81302390(void *arg0) {
    func_81600A34(arg0, D_81331970, 0, 0, 0, 0x280, 0x1E0);
    func_81600A34(arg0, D_81331970 + 2, 0, 0, 0xF0, 0x280, 0xF0);
    func_81600A34(arg0, D_81331970 + 1, 1, 0, 0, 0x280, 0x46);
}

extern void func_81700908(void);
void func_81302438(void *arg0) {
    if (func_81600DA8(arg0, D_81331970)) {
        func_81600F0C(D_81331970, 0, 0, 640, 480);
        func_81700908();
        return;
    }
    if (func_81600DA8(arg0, D_81331970 + 2)) {
        func_81600F0C(D_81331970, 0, 240, 640, 240);
    }
    if (func_81600DA8(arg0, D_81331970 + 1)) {
        func_81600F0C(D_81331970, 0, 0, 640, 70);
        func_81700908();
    }
}

extern void func_8000612C(void);
// PORT: BinArchive_Open is declared in port_types.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void func_8130251C(void) {
    void *blk;
    s32 i;

    func_8000612C();
    for (i = 0; i < 4; i++) {
        memcpy(&D_8133197C->unk_904[i], D_813122A0, 1);
    }
    D_81331980 = BinArchive_Open((void *)(uintptr_t)RomTable_GetArchiveAddress(0xB), 0, 1, 0);
    D_81331978 = func_80071B20(D_81331980, func_80071914(D_8133197C->unk_940));
    D_81331978 = Port_UberRentals_Table(D_81331978, D_8133197C->unk_940, D_8133197C->unk_950); // PORT: uber rentals
    D_81331978 = Port_EasyRentals_Table(D_81331978); // PORT: easy rentals, the ubers too
    D_81331978 = Port_Gags_RentalTable(D_81331978); // PORT: with the Missingno Rental
    D_81331978 = Port_ModCup_RentalTable(D_81331978); // PORT: or a custom cup's own
    blk = MainPool_AllocState(main_pool_get_available(), 0);
    D_81331974 = func_81600E28(blk, 1, 0x1C);
    MainPool_FinalizeAllocation(blk);
    func_81300830(&D_81317800, D_81331978, D_8133197C, D_81331970);
    Audio_RequestIfChanged(0x1B);
}

extern void BgStage_DrawFrame(void);
extern void BgStage_AdvanceFrame(void);
void func_81302634(void) {
    BgStage_DrawFrame();
    func_81302438(D_81331974);
    Fragment14_DrawSelectionState(&D_81317800, D_81331974);
    BgStage_AdvanceFrame();
}

extern s32 BattleSetup_GetCastleRegion(s32);
extern void StageContext_SetClearColor(s32);
void func_8130267C(unk_D_8009DF70_24 *arg0) {
    if (arg0->unk_940->unk_34 == 6) {
        s32 result = BattleSetup_GetCastleRegion((u16)arg0->unk_952);
        if (result == 0 || result == 1 || result == 2)
            StageContext_SetClearColor(1);
    }
}

extern void Audio_FadeOutMusic(s32);
extern void func_81700D44(s32);


s32 func_813026D0(s32 arg0) {
    s32 next_state;
    s32 tmp;
    s32 var;

    next_state = arg0;
    switch (arg0) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            return 1;
        }
        break;
    case 1:
        switch (Fragment14_GetSelectionExitStatus(&D_81317800)) {
        case -1:
            Audio_FadeOutMusic(10);
            D_81331984 = 1;
            func_81700D44(0);
            func_81700D44(1);
            D_81311D54 = 5;
            if (D_81311D50 != 0) {
                StageFade_StartFromTransparent(5);
                return 3;
            }
            return 3;
        case 1:
            func_8130267C(D_8133197C);
            StageFade_StartFromTransparent(5);
            Audio_FadeOutMusic(10);
            func_81700D44(0);
            func_81700D44(1);
            D_81331984 = 0;
            D_81311D54 = 5;
            return 3;
        }
        break;
    case 3:
        tmp = D_81311D54;
        var = tmp < 1;
        tmp -= 1;
        D_81311D54 = tmp;
        if (var) {
            var = (D_81311D50 != 0) ? 2 : 4;
            return var;
        }
        break;
    case 2:
        if (StageContext_GetFadeMode() == 1) {
            return 4;
        }
        break;
    }
    return next_state;
}

extern u8 StageContext_GetFadeMode(void); // PORT: as defined in src/8470.c
extern void StageLoader_RunFrames(s32);
extern s32 StageFade_StartFromOpaque(s32 duration); // PORT: as defined in src/8470.c
extern void Game_ReadInputs(void);
extern void func_8170024C(void);
void func_81302854(void) {
    s32 state = 0;

    if (StageContext_GetFadeMode() != 0) {
        StageLoader_RunFrames(2);
        StageFade_StartFromOpaque(1);
    }
    do {
        Game_ReadInputs();
        func_816018CC(1);
        func_81600954(D_81331974);
        func_81302390(D_81331974);
        func_8170024C();
        func_8130209C(&D_81317800, D_81331974);
        func_81600B30(D_81331974);
        func_81302634();
        state = func_813026D0(state);
    } while (state != 4);
    Port_ModRentals_Leave(D_8133197C); // PORT: the teams stand: the custom cups' Pokémon on them get numbers for the battles
}

// PORT: ResourceManager_LoadImage is declared in port_types.h
// Loads the background image for the rules. PORT: returns it; retail falls off the end with ResourceManager_LoadImage's result
// still in v0, and func_813029F0 stores that as D_81331970.
void *Fragment14_PreloadSelectionResource(unk_D_8009DF70_24 *arg0) {
    u16 message;
    BattleRules *metadata = arg0->unk_940;
    message = metadata->unk_3A;
    switch (metadata->unk_34) {
    case 6:
        switch (BattleSetup_GetCastleRegion((u16)arg0->unk_952)) {
        case 0:
            message = 0x1A;
            break;
        case 1:
            message = 0x1B;
            break;
        case 2:
            message = 0xD;
            break;
        }
        break;
    case 0xE:
        message = 0x17;
        break;
    }
    switch (arg0->unk_950 & 0xFF00) {
    case 0x400:
        message = 0xE;
        break;
    case 0x500:
        message = 0x2E;
        break;
    }
    return ResourceManager_LoadImage(message);
}

/* mkdraft:func_813029F0 begin */
s32 Gfx_FreeDisplayListBuffers();
s32 Gfx_InitDisplayListBuffers(s32, s32);
s32 StageLoader_WaitForRetrace();
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: StageContext_GetCurrent is declared in port_types.h
// PORT: StageContext_Activate is declared in port_types.h
s32 StageLoader_EmitSegments();
u8 *Font_Init(s32 flags, s32 side);// PORT: as defined in game/src/47580.c
// PORT: ResourceManager_Init is declared in port_types.h
s32 func_8004C398();
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h

s32 func_813029F0(uintptr_t arg0, uintptr_t arg1) { // PORT: arg1 is the setup record (BattleSetup_BuildTeamEntryArgs)
    void *sp24; // PORT: a pointer (was 32-bit)
    void *temp_v0;

    memset(&D_81317800, 0, sizeof(D_81317800));
    D_81331970 = NULL;
    D_81331974 = NULL;
    D_81331978 = NULL;
    D_81331980 = NULL;
    D_81331984 = 0;
    D_8133197C = (unk_D_8009DF70_24 *)arg1;
    main_pool_push_state(0x50504B50);
    temp_v0 = StageContext_GetCurrent();
    D_81311D50 = temp_v0 == NULL;
    sp24 = temp_v0;
    if (D_81311D50 != 0) {
        Gfx_InitDisplayListBuffers(0x1D800, 0);
        sp24 = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    }
    ResourceManager_Init(0xF);
    D_81331970 = Fragment14_PreloadSelectionResource(D_8133197C);
    Font_Init(0x1C, 0);
    func_816031F4();
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_8130251C();
    if (D_81311D50 != 0) {
        StageContext_Activate(sp24);
    } else {
        StageLoader_EmitSegments();
    }
    func_81302854();
    if (D_81311D50 != 0) {
        StageContext_Deactivate();
    } else {
        StageLoader_WaitForRetrace();
    }
    func_8004C398();
    if (D_81311D50 != 0) {
        Gfx_FreeDisplayListBuffers();
    }
    main_pool_pop_state(0x50504354);
    main_pool_pop_state(0x50504B50);
    return D_81331984 == 0 ? 1 : 0;
}
/* mkdraft:func_813029F0 end */
