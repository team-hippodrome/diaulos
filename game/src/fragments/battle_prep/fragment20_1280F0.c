#include "global.h"
#include "fragment20.h"
extern Func826002BCState *D_82615324; // PORT: before its first use (merge)
#include "3280.h"
#include "4420.h"
#include "47580.h"
#include "4CC20.h"
#include "6AA80.h"
#include "6DDA0.h"
#include "78D0.h"
#include "8470.h"
#include "36220.h"
#include "enhancements/enhancements.h" // PORT: Harder vs Rival
#include "DiaulosPort.h" // PORT: Battle Debug
extern void _bzero(void *arg0, s32 arg1);


// PORT: BinArchive_Open is declared in port_types.h
// PORT: BinArchive_GetFile is declared in port_types.h
extern s32 Save_LoadSuspendRecord(u8 *arg0, u8 *arg1);// PORT: as defined in game/src/517E0.c


void func_82600020(BattlePrepContext *arg0) {
    void *archive; // PORT: a pointer (was 32-bit)
    u8 *desc;
    s32 flag;
    s32 i;

    archive = BinArchive_Open(RomTable_GetArchiveAddress(0xB), 0, 1, 0);
    flag = 0;
    _bzero(arg0, US_JP(0x920, 0x8C0));
    {
        s16 n = *(s16 *)((u8 *)D_82615324 + 4);
        if (n >= 0) {
            // PORT: the debug menu's Battle Debug trainer (debug_battle.c), the Cup format's cup tables (glc_cups.c), else
            // BinArchive_GetFile
            arg0->table = Port_BattleDebug_LoadTable(archive, n);
            // PORT: Harder vs Rival (enhancements/harder_rival.c) adds three Pokémon to the Rival's row
            Port_Enh_HarderRivalPatchTable(arg0->table, *(u16 *)((u8 *)D_82615324 + 8), *((u8 *)D_82615324 + 0xF));
            Port_GlcExtra_TestPatchTable(arg0->table, n); // PORT: extra Gym Leader Castle trainers test aid (glc_extra_trainers.c)
        } else {
            arg0->table = NULL;
        }
    }
    arg0->altTable = NULL;
    if ((*(u16 *)((u8 *)D_82615324 + 8) & 0xFF00) == 0x700 &&
        *(u8 *)((u8 *)D_82615324 + 0x7C) == 3) {
        flag = 1;
    }
    if (flag != 0) {
        arg0->altTable = BinArchive_GetFile(archive, 5);
    }
    arg0->state = (u8 *)D_82615324;
    arg0->cursor = *(s16 *)((u8 *)D_82615324 + 0x88);
    if (arg0->table != NULL) {
        if (BattleSetup_IsAcademyTrainerSet(*(s16 *)((u8 *)D_82615324 + 4)) == 1) {
            arg0->rowCount = arg0->table[0] / 2;
            for (i = 0; i < arg0->rowCount; i++) {
                arg0->rowIndices[i] = i * 2 + 1;
            }
        } else {
            arg0->rowCount = arg0->table[0];
            for (i = 0; i < arg0->rowCount; i++) {
                arg0->rowIndices[i] = i;
            }
        }
    }
    arg0->result = 0;
    for (i = 0, desc = (u8 *)arg0->descs; i < 2; i++) {
        s32 off;
        s32 j;
        if (*(s8 *)((u8 *)D_82615324 + 6) != 0) {
            off = i * 2;
            if (*(s8 *)((u8 *)D_82615324 + off + 1) != -2) {
                *(s16 *)desc = 2;
            } else {
                *(s16 *)desc = 1;
            }
        } else {
            off = i;
            *(s16 *)desc = 1;
        }
        j = 0;
        while (j < 2) {
            *(s8 *)(desc + 2 + j) = -2;
            j++;
        }
        for (j = 0; j < *(s16 *)desc; j++) {
            *(s8 *)(desc + 2 + j) = *(s8 *)((u8 *)D_82615324 + off + j);
        }
        if (*(s16 *)desc == 1) {
            *(u8 *)(desc + 6) =
                (*(u8 *)((u8 *)D_82615324 + 0x7E) & (1 << off)) != 0;
        }
        desc += US_JP(0x428, 0x3F8);
    }
    Save_LoadSuspendRecord(arg0->unk_900, 0);
    TrailEffect_Initialize();
}

void func_826002BC(BattlePrepContext *arg0) {
    s16 *fallback;
    s32 i;
    s32 a;
    s32 b;
    s16 *out;
    RecordSelectionPartyDescriptor *desc;

    fallback = (s16 *)&arg0->textSizes[D_82615324->selection];
    for (i = 0; i < 2; i++) {
        a = D_82615324->sides[i];
        b = D_82615324->members[i];
        out = D_82615324->pairs[i];
        desc = &arg0->descs[i];
        if (a == -1) {
            if (desc->owners[0] >= 0) {
                if (desc->count == 1) {
                    out[0] = 0x40;
                    if (desc->unk_06[0] != 0) {
                        out[1] = 0;
                    } else {
                        out[1] = 1;
                    }
                } else {
                    out[0] = 0x41;
                    out[1] = 0;
                }
            } else {
                out[0] = fallback[0];
                out[1] = fallback[1];
            }
        } else {
            out[0] = a;
            out[1] = b;
        }
    }
}

/* mkdraft:func_826003BC begin */
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
extern s32 func_8004C4B0(s32);
extern u8 D_1000000[], D_446E30[], D_447D00[];
// PORT: StageContext_Activate is declared in port_types.h
extern void func_80047610(void);
extern void func_8004C398(void);
extern void Save_CommitTypedRecord(s32, s32);
extern s32 Save_FlushBank(s32);
extern s32 Save_EnsureBankLoaded(s32);
extern s32 func_8006D268(u16);


// Fragment entry: push the 'EYEC' pool state, run the 'mprc' phase loop until it
// reports phase 3, then tear the display down and return the selection result.


BattlePrepContext D_82615A80;

s32 func_826003BC(s32 arg0, void *arg1) {
    void *configuration; // PORT: a pointer (was 32-bit)
    s32 mode;
    s32 state;

    state = arg0;
    main_pool_push_state(0x45594543);
    D_82615324 = arg1;
    mode = *(u16 *)((u8 *)D_82615324 + 8) & 0xFF00;
    if (mode != 0x200 && mode != 0x400 && func_8006D268(0x101) != 0 && arg0 == 1) {
        state = 0;
    }
    Gfx_InitDisplayListBuffers(0x10000, 0);
    configuration = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    ResourceManager_Init(0x43);
    func_8004C4B0(0x29);
    func_8004C4B0(0x48);
    func_8004C4B0(0x2A);
    func_8004C4B0(0x12);
    func_8004C4B0(0x46);
    func_8004C4B0(0x47);
    Font_Init(0xC, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    Save_EnsureBankLoaded(3);
    func_82600020(&D_82615A80);
    StageContext_Activate(configuration);
    do {
        main_pool_push_state(0x6D707263);
        switch (state) {
        case 0:
            state = 1;
            if (D_82615A80.table != NULL) {
                func_826005F0(&D_82615A80);
                func_826009A0();
            }
            break;
        case 1:
            state = 3;
            func_826020C0(&D_82615A80);
            func_82602A0C();
            break;
        case 2:
            state = 3;
            RecordSelection_InitializeDisplayContext(&D_82615A80);
            RecordSelection_RunPhaseLoop();
            break;
        }
        main_pool_pop_state(0x6D707263);
    } while (state != 3);
    func_826002BC(&D_82615A80);
    StageContext_Deactivate();
    Save_CommitTypedRecord(0x14, 0);
    Save_FlushBank(3);
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x45594543);
    return D_82615A80.result;
}
/* mkdraft:func_826003BC end */
