#include "global.h"
#include "port_endian.h" // PORT
#include "controller.h"
#include "fragment16.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8 StageContext_GetFadeMode(void);
void StageContext_SetClearColor(u16);
s32 StageFade_StartFromOpaque(s32);
s32 StageFade_StartFromTransparent(s32);
s32 func_800061EC(void);
void StageLoader_RunFrames(s32);
void Audio_FadeOutAllForStage(s32);
void Game_ReadInputs(void);
s32 func_82000098(void);
void func_82000CB0(void);
void func_82000CE0(void);
#include "3280.h"
#include "4420.h"
#include "47580.h"
#include "4AC10.h"
#include "4CC20.h"
#include "517E0.h"
#include "6DDA0.h"
#include "78D0.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "26850.h"
#include "36220.h"
#include "3A00.h"
#include "4F800.h"
#include "4EE50.h"

// Shared fragment 16 state owned by fragment16_code.c and the fragment data.
void func_82000DE0(void) {
}

extern s32 D_82001EB4;
// PORT: BinArchive_Open is declared in port_types.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: the UI layout functions (UiNode_SetCallback, UiScript_Build, UiTree_FindNode) are declared in 4EE50.h and 4F800.h
#include "4F800.h"
extern void *UiScript_Load(s32); // PORT: as defined in game/src/4CC20.c (the decomp passed a second argument)
extern void UiScript_LoadResources(u8* cursor, s32* errors);// PORT: as defined in game/src/4CC20.c
// PORT: main_pool_get_available is declared in main_pool.h

// Fragment 16 (title screen) setup. Resets the menu state words, sets the
// version-stamp delay D_82001D50 to half the current VI count plus 10, and
// zeroes the layout dims at D_82001EB8/D_82001EBC..D_82001EC0. Opens UI
// window config 0xA1; when that succeeds, func_82000DE8 stores its handle,
// finalizes a main-pool allocation for D_82001CD0, and registers the
// title/kuro/moji/EXPA archive callbacks func_82000D10/D24/D64/D80 through
// UiNode_SetCallback. Finishes by resetting the fade state (func_8200070C) and
// caching resource 0x10's word at offset 0xC in D_82001EB4.
void func_82000DE8(void) {
    void *sp20; // PORT: the layout script and pool state are pointers (were s32)
    void *temp_v0;
    void *sp1C;
    void *temp_v0_2;

    Fragment16_InitGridState();
    D_82001CD4 = 0;
    func_82000DE0();
    D_82001EC4 = 0;
    D_82001EC8 = 0;
    D_82001EAC = 0;
    D_82001EB0 = 0;
    D_82001D50 = (Display_GetRefreshRate() / 2) + 0xA;
    (*(s16 *)((u8 *)(&D_82001EB8) + (2))) = 0;
    D_82001EBE = 0;
    (*(s16 *)((u8 *)(&D_82001EB8) + (0))) = (s16) (*(s16 *)((u8 *)(&D_82001EB8) + (2)));
    D_82001EBC = D_82001EBE;
    D_82001EC0 = 0x170;
    D_82001CD0 = NULL;
    temp_v0 = UiScript_Load(0xA1);
    if (temp_v0 != NULL) {
        sp20 = temp_v0;
        UiScript_LoadResources(temp_v0, 0);
        temp_v0_2 = MainPool_AllocState(main_pool_get_available(), 0);
        sp1C = temp_v0_2;
        D_82001CD0 = UiScript_Build(temp_v0_2, sp20);
        MainPool_FinalizeAllocation(sp1C);
        UiNode_SetCallback(UiTree_FindNode(D_82001CD0, 0x7469746C), (UiNodeCallback) func_82000D10, NULL);
        UiNode_SetCallback(UiTree_FindNode(D_82001CD0, 0x6B75726F), (UiNodeCallback) func_82000D24, NULL);
        UiNode_SetCallback(UiTree_FindNode(D_82001CD0, 0x6D6F6A69), (UiNodeCallback) func_82000D64, NULL);
        UiNode_SetCallback(UiTree_FindNode(D_82001CD0, 0x45585041), (UiNodeCallback) func_82000D80, NULL);
    }
    func_8200070C();
    D_82001EB4 = ((S1_BinArchive *)BinArchive_Open(RomTable_GetArchiveAddress(0x10), 0, 1, 1))->num_files; // PORT: typed (was +0xC)
}

extern s32 D_82001EB0, D_82001EB4;
extern Color_RGB8 D_82001CF0, D_82001CF4, D_82001CF8, D_82001CFC;
extern char D_82001D10[], D_82001D24[], D_82001D2C[];
// PORT: Text_GetString is declared in port_types.h
void Fragment16_DrawVersionStamp(void) {
    s8 month[4];
    s8 day[4];
    s8 hour[4];
    s8 minute[4];

    _bcopy((u8 *)(u32)D_82001CD4, month, 2);
    if (month[0] == '0') {
        month[0] = month[1];
        month[1] = 0;
    }
    month[2] = 0;
    _bcopy((u8 *)(u32)D_82001CD4 + 2, day, 2);
    if (day[0] == '0') {
        day[0] = day[1];
        day[1] = 0;
    }
    day[2] = 0;
    _bcopy((u8 *)(u32)D_82001CD4 + 4, hour, 2);
    hour[2] = 0;
    _bcopy((u8 *)(u32)D_82001CD4 + 6, minute, 2);
    minute[2] = 0;
    Font_SetActive(0x10, 0);
    Font_SetEnvColor(255, 255, 255, 255);
    Font_PrintfAligned(600, 50, 2, D_82001D10, month, day, hour, minute);
}

void Fragment16_DrawSelectionList(void) {
    s32 i;
    Color_RGB8 top = D_82001CF0;
    Color_RGB8 bottom = D_82001CF4;
    s16 *entry;
    s32 y;

    Ui_DrawGradientPanel(100, 30, 300, 420, (u8 *)&top, (u8 *)&bottom);
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    for (i = 0, entry = D_82001C10, y = 50; i < 19; i++, entry++, y += 20) {
        if (i == D_82001EAC) {
            Font_SetEnvColor(255, 255, 0, 255);
        } else {
            Font_SetEnvColor(255, 255, 255, 255);
        }
        Font_Printf(120, y, Text_GetString(0x42, *entry));
    }
    Font_EndDraw();
}

void Fragment16_DrawSelectionPopup(void) {
    char *name;
    char buffer[0x80];
    s32 width;

    name = Text_GetString(0x16, D_82001EB0 + 1);
    {
        Color_RGB8 top = D_82001CF8;
        Color_RGB8 bottom = D_82001CFC;
        if (name != NULL) {
            sprintf(buffer, D_82001D24, D_82001EB0, name);
        } else {
            sprintf(buffer, D_82001D2C, D_82001EB0);
        }
        width = Font_MeasureTextExtent(8, 0, buffer);
        Ui_DrawGradientPanel(140, 140, width + 40, 60, (u8 *)&top, (u8 *)&bottom);
        Font_ResetDrawState();
        Font_SetActive(8, 0);
        Font_SetEnvColor(255, 255, 255, 255);
        if (name != NULL) {
            Font_Printf(160, 160, buffer);
        } else {
            Font_Printf(160, 160, buffer);
        }
        Font_EndDraw();
    }
}

void func_82001304(void) {
    Font_ResetDrawState();
    if (D_82001CD4 != 0) {
        Fragment16_DrawVersionStamp();
    }
    Font_EndDraw();
}

extern void GfxImage_FillRectangle(void *, s32, s32, s32, s32, s32);
extern void Gfx_SetScissorRect(void *, s32, s32, s32, s32);
// Scrolling ticker text: drawn twice side by side, moving left 2 px per frame
// and wrapping once a full copy has scrolled off.
void func_82001344(void) {
    static s32 sTickerX = 0xA0;
    char *text;
    s32 w;
    s32 x;
    s32 flag;

    if (func_800061EC() != 0) {
        return;
    }
    text = Text_GetString(0x16, 0);
    w = Font_MeasureTextExtent(0x10, 0, text);
    x = sTickerX;
    flag = 0;
    if (D_82001EBC > 0 && D_82001EBE > 0) {
        GfxImage_FillRectangle(&D_800D0510, *(s16 *)&D_82001EB8, *(s16 *)(&D_82001EB8 + 2), D_82001EBC, D_82001EBE, 1);
        flag = 1;
        Gfx_SetScissorRect(&D_800D0510, *(s16 *)&D_82001EB8, *(s16 *)(&D_82001EB8 + 2), D_82001EBC, D_82001EBE);
    }
    Font_ResetDrawState();
    Font_SetActive(0x10, 0);
    Font_Printf(x, D_82001EC0, text);
    x += w + 0x78;
    Font_Printf(x, D_82001EC0, text);
    Font_EndDraw();
    sTickerX -= 2;
    if (sTickerX <= -w) {
        sTickerX += w + 0x78;
    }
    if (flag != 0) {
        Gfx_SetScissorRect(&D_800D0510, 0, 0, 0x280, 0x1E0);
    }
}

extern void BgStage_DrawFrame(void);
// PORT: UiTree_Draw is declared in 4F800.h
extern void BgStage_AdvanceFrame(void);
void func_820014C4(void) {
    BgStage_DrawFrame();
    if (func_8006D268(0x202) != 0 && ((D_80087200->buttonsPressed) & 4) != 0) {
        sState1D58.controls[2] = (s16)((sState1D58.controls[2] + 1) % 3); // PORT: was D_82001D58 + 4
    }
    func_820006B8();
    UiTree_Draw(D_82001CD0);
    Fragment16_DrawFadingOverlay();
    func_82001344();
    if (D_82001EC4 != 0) {
        Fragment16_DrawSelectionList();
    }
    if (D_82001EC8 != 0) {
        Fragment16_DrawSelectionPopup();
    }
    func_82001304();
    BgStage_AdvanceFrame();
}

s32 Fragment16_HandleSelectionInput(void) {
    s32 result = 0;
    s32 previousSelection = D_82001EB0;
    if ((D_80087200->buttonsRepeat) & 0x200) {
        D_82001EB0--;
        if (D_82001EB0 < 0) {
            D_82001EB0 = D_82001EB4 - 1;
        }
    }
    if ((D_80087200->buttonsRepeat) & 0x100) {
        D_82001EB0++;
        if (D_82001EB0 >= D_82001EB4) {
            D_82001EB0 = 0;
        }
    }
    if (previousSelection != D_82001EB0) {
        Audio_PlayCue(1);
    }
    if ((D_80087200->buttonsPressed) & 0x8000) {
        result = 1;
        Audio_PlayCue(2);
    }
    if ((D_80087200->buttonsPressed) & 0x4000) {
        result = -1;
        Audio_PlayCue(3);
    }
    return result;
}

s32 func_82001688(void) {
    s32 result = 0;
    if (Audio_GetPlayingNoteCount() == 0) {
        result = 1;
    } else if (func_8006D268(0x201) != 0 && ((D_80087200->buttonsPressed) & 2) != 0) {
        result = 1;
    }
    return result;
}

s32 Fragment16_HandleListInput(void) {
    s32 result = 0;
    s32 previousSelection;

    if ((sFadeState.flags & 2) || D_82001EC4 != 0) { // PORT: was D_82001EA2
        if (D_82001EC4 != 0) {
            previousSelection = D_82001EAC;
            if ((D_80087200->buttonsRepeat) & 0x800) {
                if (--D_82001EAC < 0) {
                    D_82001EAC = 18;
                }
            }
            if ((D_80087200->buttonsRepeat) & 0x400) {
                if (++D_82001EAC >= 19) {
                    D_82001EAC = 0;
                }
            }
            if (previousSelection != D_82001EAC) {
                Audio_PlayCue(1);
            }
        }
        if ((D_80087200->buttonsPressed) & 0x9000) {
            result = 1;
            Audio_PlayCue(0x32);
        }
    }
    if (result == 0) {
        if (func_82001688() != 0) {
            result = -1;
            D_82001EAC = -1;
        }
    }
    return result;
}

s32 func_8200180C(void) {
    s32 result = 0;
    if (sState1D58.controls[0] == 0) result = 1; // PORT: was D_82001D58
    return result;
}

/* mkdraft:func_8200182C begin */
// Dispatches the fragment16 sequence: mode 0/1 run the intro handlers
// (func_82000098/func_8200180C, entering mode 2 on completion), mode 2 runs
// the list/selection input handlers (case 4's body sits before case 3's in the
// source because IDO lays case bodies out in source order and retail has
// Fragment16_HandleSelectionInput's body at 0x8200193C, before Fragment16_HandleSelectionInput-of-D_82001EA0's
// check at 0x82001988), and modes 3/5 finish the sequence through the fade.
// Case numbers are the jump-table targets of jtbl_82001D30.
// Fragment16_HandleListInput / Fragment16_HandleSelectionInput are the linker aliases of
// Fragment16_HandleListInput / Fragment16_HandleSelectionInput
// (linker_scripts/us/aliases.ld); the alias spelling is used because the
// retail relocation symbols carry those names.
extern s32 Fragment16_HandleListInput();
extern s32 Fragment16_HandleSelectionInput();

s32 func_8200182C(s32 arg0) {
    s32 var_s0;
    u8 *temp_v0_3;
    s32 temp_v0;

    var_s0 = arg0;
    switch (arg0) {
        case 0:
            if (!StageContext_GetFadeMode()) {
                if (func_82000098()) {
                    var_s0 = 1;
                } else {
                    var_s0 = 2;
                    func_82000CB0();
                }
            }
            break;
        case 1:
            if (func_8200180C()) {
                var_s0 = 2;
                func_82000CB0();
            }
            break;
        case 2:
            switch (Fragment16_HandleListInput()) {
                case 1:
                    temp_v0_3 = (u8 *)(&D_82001C38) + (D_82001EAC << 3);
                    // PORT: D_82001C38 is lifted as bytes (declared u8[]): its 8-byte entries keep the N64's
                    // big-endian words, so the next state (5 = leave the title) read as 0x05000000 and START did nothing
                    var_s0 = (s32)Port_ReadBE32(temp_v0_3 + 4);
                    switch (var_s0) {
                        case 5:
                            var_s0 = 3;
                            func_82000CE0();
                            break;
                        case 4:
                            D_82001EC8 = 1;
                            break;
                    }
                    break;
                case -1:
                    var_s0 = 5;
                    StageContext_SetClearColor(1);
                    StageFade_StartFromTransparent(5);
                    Audio_FadeOutAllForStage(15);
                    break;
            }
            break;
        case 4:
            temp_v0 = Fragment16_HandleSelectionInput();
            if (temp_v0 == 1) {
                var_s0 = 5;
                StageContext_SetClearColor(1);
                StageFade_StartFromTransparent(5);
                Audio_FadeOutAllForStage(15);
            } else if (temp_v0 == -1) {
                var_s0 = 2;
                D_82001EC8 = 0;
            }
            break;
        case 3:
            if (sFadeState.mode == 5) { // PORT: was D_82001EA0
                var_s0 = 5;
                StageContext_SetClearColor(1);
                StageFade_StartFromTransparent(5);
                Audio_FadeOutAllForStage(15);
            }
            break;
        case 5:
            if (StageContext_GetFadeMode() == 1) {
                var_s0 = 6;
            }
            break;
    }
    return var_s0;
}
/* mkdraft:func_8200182C end */

s32 func_8200182C(s32);
void func_820019EC(void) {
    s32 temp_v0;
    s32 var_s1;

    var_s1 = 0;
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(0xA);
    do {
        Game_ReadInputs();
        Fragment16_UpdateGridFill();
        func_82000794();
        func_820014C4();
        if (D_82001D50 != 0) {
            D_82001D50 -= 1;
        }
        temp_v0 = func_8200182C(var_s1);
        var_s1 = temp_v0;
    } while (temp_v0 != 6);
}

/* mkdraft:func_82001A78 begin */
s32 func_82001A78(void) {
    s32 result;

    if (D_82001EC4 != 0) {
        result = (D_82001EAC & 0xFF) << 8;
        result |= 2;
        result |= (D_82001EB0 & 0xFF) << 16;
    } else if (D_82001EAC == -1) {
        result = 1;
    } else {
        result = 0;
    }
    return result;
}
/* mkdraft:func_82001A78 end */

extern u8 D_1000000[];
extern u8 D_446E30[], D_447D00[];
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern s32 Save_EnsureBankLoaded(s32);
extern void Save_GetOptions(void *);
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
extern void func_8004C4B0(s32);
// PORT: StageContext_Activate is declared in port_types.h
extern void StageContext_Deactivate(void);
extern void func_80047610(void);
extern void Save_CommitTypedRecord(s32, s32);
s32 fragment16_main(s32 arg0, s32 arg1) {
    void *context; // PORT: a pointer (was 32-bit)

    main_pool_push_state(0x5449544C);
    Save_EnsureBankLoaded(3);
    Save_GetOptions(D_82001ED0);
    Gfx_InitDisplayListBuffers(0x10000, 0);
    context = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    ResourceManager_Init(0x107);
    func_8004C4B0(0x16);
    func_8004C4B0(0x41);
    func_8004C4B0(0x42);
    ResourceManager_LoadTextureFile(0x13D);
    Font_Init(0x18, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_82000DE8();
    StageContext_Activate(context);
    func_820019EC();
    StageContext_Deactivate();
    func_80047610();
    Gfx_FreeDisplayListBuffers();
    Save_CommitTypedRecord(0x14, 0);
    Save_FlushDirtyBanks();
    main_pool_pop_state(0x5449544C);
    return func_82001A78();
}
