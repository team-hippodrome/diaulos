#include "global.h"
#include "controller.h"
#include "fragment64.h"
#include "4EE50.h"
#include "dp_intro.h"
#include "3280.h"
#include "3A00.h"


/* mkdraft:func_87F01DA0 begin */


void func_87F00944(UiImageNode *arg0, unk_func_87F01110_color c1, unk_func_87F01110_color c2, s32 arg3); // PORT: as defined (fragment64_3235A0.c)


s32 func_87F01DA0(s32 arg0, void *arg1) {
    s32 flag;
    unk_func_87F01110_color c1; // PORT: the callee's byte-order colour (was Color_RGBA8_u32, whose bytes it read reversed)
    unk_func_87F01110_color c2;
    // FAKE: unused locals that widen the frame to 0x30 so c1, c2 and the callee's
    // color home slots land at 0x24/0x28; without them the object differs in its
    // stack offsets (score 90).
    Color_RGBA8_u32 t1;
    Color_RGBA8_u32 t2;

    flag = 0;
    switch (arg0) {
    case 0:
        ((UiNode *)arg1)->status &= 0xFFFD;
        break;
    case 1:
        switch ((u32)(uintptr_t)((UiNode *)arg1)->userData) {
        case 0:
            if (D_87F11980->selected == 1) {
                flag = 1;
            }
            break;
        case 1:
            if (D_87F11980->selected == 2) {
                flag = 1;
            }
            break;
        case 2:
            if (D_87F11980->selected == 3) {
                flag = 1;
            }
            break;
        }
        c1.rgba[0] = 0xFF, c1.rgba[1] = 0xFF, c1.rgba[2] = 0xEB, c1.rgba[3] = 0xAA; // PORT: by byte: FFFFEBAA
        c2.rgba[0] = 0xAA, c2.rgba[1] = 0x5A, c2.rgba[2] = 0x00, c2.rgba[3] = 0xFF; // AA5A00FF
        func_87F00944((UiImageNode *)arg1, c1, c2, flag);
        break;
    }
    return 1;
}
/* mkdraft:func_87F01DA0 end */

void func_87F01E8C(s32 arg0, u8 *arg1) {
    s32 flag;
    u32 mode;

    switch (arg0) {
        case 0:
            ((UiNode *)arg1)->status &= 0xFFFD;
            break;
        case 1:
            mode = (u32)(uintptr_t)((UiNode *)arg1)->userData;
            switch (mode) {
                case 0:
                    flag = 1;
                    break;
                case 1:
                    flag = 2;
                    break;
                case 2:
                    flag = 3;
                    break;
            }
            if (flag == D_87F11980->selected) {
                ((UiNode *)arg1)->status |= 2;
            } else {
                ((UiNode *)arg1)->status &= 0xFFFD;
            }
            break;
    }
}

/* mkdraft:func_87F01F34 begin */
extern void *UiScript_Load(s32);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: UiScript_Build is declared in 4EE50.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void UiScript_LoadResources(u8 *, s32 *);
extern void *func_87F0AB08(TreeNode_80050428 *arg0, s32 arg1, void (*arg2)(s32, u8 *), void *arg3);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32D260.c
extern void func_87F0AA80(TreeNode_80050428 *, s32, void *); // PORT: as defined in fragment64_32D260.c


void func_87F01F34(void *arg0) { // PORT: typed (arg0 is the session, was s32; the menu was read at N64 offsets)
    void *state;
    s32 pad[7]; // FAKE: fills the frame to 0x58 and puts state at 0x54; scores 98 without it.
    void (*callback)(s32, u8 *); // FAKE: unreferenced; its home at 0x24 sets the frame to 0x58 and the saved-callback slot to 0x24; scores 50 without it.
    s32 temp_v0;
    s32 temp_v0_2;

    D_87F11980 = &D_87F11988;
    D_87F11980->selected = 1;
    D_87F11980->flags |= 0x10000000;
    D_87F11980->alpha = 0;
    func_87F0E390(&D_87F11980->input, (u8 *)arg0);
    D_87F11980->archive = UiScript_Load(0x75);
    if (D_87F11980->archive != NULL) {
        state = MainPool_AllocState(main_pool_get_available(), 0);
        D_87F11980->tree = UiScript_Build(state, D_87F11980->archive);
        MainPool_FinalizeAllocation(state);
        UiScript_LoadResources(D_87F11980->archive, &D_87F11980->status);
        func_87F0AB08((TreeNode_80050428 *)D_87F11980->tree, 0x504E4331, func_87F01DA0, 0);
        func_87F0AB08((TreeNode_80050428 *)D_87F11980->tree, 0x504E4332, func_87F01DA0, 1);
        func_87F0AB08((TreeNode_80050428 *)D_87F11980->tree, 0x504E4333, func_87F01DA0, 2);
        func_87F0AB08((TreeNode_80050428 *)D_87F11980->tree, 0x504B4D33, func_87F01E8C, 0);
        func_87F0AB08((TreeNode_80050428 *)D_87F11980->tree, 0x504B4D34, func_87F01E8C, 1);
        func_87F0AB08((TreeNode_80050428 *)D_87F11980->tree, 0x504B4D32, func_87F01E8C, 2);
        func_87F0AA80((TreeNode_80050428 *)D_87F11980->tree, 0x504B4D33, &D_87F1121C);
        func_87F0AA80((TreeNode_80050428 *)D_87F11980->tree, 0x504B4D34, &D_87F11298);
        func_87F0AA80((TreeNode_80050428 *)D_87F11980->tree, 0x504B4D32, &D_87F11234);
    }
}
/* mkdraft:func_87F01F34 end */

/* mkdraft:func_87F02104 begin */
extern void Audio_PlayDefaultSound(u16);

s32 func_87F02104(void) {
    s32 result;
    u8 *p;
    s32 input_flags;
    u16 buttons;
    s32 i;

    result = 0;
    input_flags = func_87F0E610(&D_87F11980->input, Display_GetRefreshRate() * 2);
    buttons = input_flags;

    if (D_87F11980->flags & 0x10000000) {
        D_87F11980->flags &= 0xEFFFFFFF;
        p = (u8 *)D_800CE060;
        for (i = 0; i != 8; i += 2) {
            D_87F11980->controllerFlags[i / 2] = ((ControllerState *)p)->flags;
            Cont_EnableStickAsDpad((ControllerState *)p);
            p += sizeof(ControllerState);
        }
        if (D_87F11980->input.session[0x2182] != 0) {
            D_87F11980->selected = 1;
        } else {
            D_87F11980->selected = 2;
        }
        D_87F11980->alpha = 0;
    }

    if (buttons & 0x8000) {
        s32 mode = D_87F11980->selected;
        result = mode;
        if (mode == 1) {
            D_87F11980->flags |= 0x10000000;
        }
        p = (u8 *)D_800CE060;
        for (i = 0; i < 4; i++) {
            ((ControllerState *)p)->flags = D_87F11980->controllerFlags[i];
            p += sizeof(ControllerState);
        }
        Audio_PlayDefaultSound(0xCF02);
    } else {
        D_87F11980->selected = D_87F11980->selected
            + ((buttons & 0x400) > 0) - ((buttons & 0x800) > 0);
        if (D_87F11980->selected <= 0) {
            D_87F11980->selected = 3;
        }
        if (D_87F11980->selected >= 4) {
            D_87F11980->selected = 1;
        }
        if (buttons & 0xC00) {
            Audio_PlayDefaultSound(0xCF01);
        }
    }

    if (D_87F11980->alpha < 0xA0) {
        D_87F11980->alpha = D_87F11980->alpha + 0x14;
    } else {
        D_87F11980->alpha = 0xB4;
    }
    return result;
}
/* mkdraft:func_87F02104 end */

extern void func_87F08FA0(u8); extern void UiTree_Draw(void *); void func_87F022F0(void) { func_87F08FA0(D_87F11980->alpha); UiTree_Draw(D_87F11980->tree); }

void func_87F02328(void) { D_87F11980->alpha = 0; }
