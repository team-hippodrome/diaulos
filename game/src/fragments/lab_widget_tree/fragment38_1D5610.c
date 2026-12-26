#include "global.h"
#include "fragment30_globals.h"
void func_88002720(s16 *arg0, u16 arg1, F29TextMask *arg2); // PORT: as defined in fragment29_168330.c
#include "controller.h"
#include "fragment38.h"
#include "269B0.h"
#include "3280.h"
#include "36220.h"
#include "36300.h"
#include "3E40.h"
#include "3EA20.h"
#include "43700.h"
#include "4420.h"
#include "44E70.h"
#include "47580.h"
#include "4C2E0.h"
#include "4CC20.h"
#include "585D0.h"
#include "615D0.h"
#include "C180.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "fragment30_globals.h"

u8 *fragment38_main(void) {
    return (u8 *)D_88904190->unk_6C;
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: Util_Malloc is declared in port_types.h
extern s32 func_8004C4B0(s32);
extern void func_88004FF0(s32);
extern ModelPreviewState *ModelPreview_Create(void *,s32,s32);
extern s32 ModelPreview_SetBackgroundCallback(u8 *, void *);
extern void func_88005714(void *);

void LabPC_InitEvolutionView(void) {
    main_pool_push_state(0x45564F56);
    D_88904190 = Util_Malloc(sizeof(*D_88904190)); // PORT: host layout (348 bytes on the N64)
    func_8004C4B0(69);
    ResourceManager_LoadTextureFile(53);
    func_88004FF0(58);
    D_88904190->unk_150 = (s16)(u32)(((f32)Display_GetRefreshRate() * 20.0f) / 2);
    D_88904190->unk_152 = (s16)(u32)(((f32)Display_GetRefreshRate() * 2.0f) / 2);
    D_88904190->unk_154 = (s16)(u32)(((f32)Display_GetRefreshRate() * 10.0f) / 2);
    D_88904190->unk_156 = (s16)(u32)(((f32)Display_GetRefreshRate() * 2.0f) / 2);
    D_88904190->unk_158 = (s16)(u32)(((f32)Display_GetRefreshRate() * 2.0f) / 2);
    D_88904190->unk_15A = (s32)((245760.0f / (f32)Display_GetRefreshRate()) + (0.0f < 245760.0f / (f32)Display_GetRefreshRate() ? 0.5f : -0.5f));
    D_88904190->unk_60 = ModelPreview_Create(D_80128C64, 208, 141);
    D_88904190->unk_60->flags &= 0xFFFD;
    ModelPreview_SetBackgroundCallback(((u8 *)D_88904190->unk_60), (void *)func_88005714);
}

// PORT: Util_Free is declared in port_types.h
// PORT: main_pool_pop_state is declared in main_pool.h
void func_88900494(void) {
    Util_Free(D_88904190);
    main_pool_pop_state(0x45564F56);
}

extern s32 func_880007B0(u8 *arg0);// PORT: as defined in game/src/fragments/pokemon_lab_support/fragment29_166060.c
s32 func_889004C4(void) {
    s32 result;
    s32 zero;

    result = 0;
    if (D_88904190->unk_11C != 0) {
        zero = 0;
        result = zero;
        if (func_880007B0(D_88904190->unk_68) != 0) {
            if (D_88904190->unk_13C >= 0xA6) {
                result = 1;
            }
        }
    }
    return result;
}

s32 func_88900528(s32 arg0) {
    s32 result = 0;

    switch (arg0) {
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            result = 1;
            break;
    }
    return result;
}

void func_8890055C(void) {
    D_88904190->unk_120 = 0;
    D_88904190->unk_124 = 1;
    D_88904190->unk_13E = (s16)(u32)((f32)Display_GetRefreshRate() / 2);
}

void func_88900638(void) {
    D_88904190->unk_120 = 0;
    if ((func_88902B70(D_88904190->unk_68) != 4) &&
        (func_889004C4() == 0)) {
        D_88904190->unk_124 = 6;
    } else {
        D_88904190->unk_124 = 7;
    }
    D_88904190->unk_13E =
        (s16)(u32)((f32)Display_GetRefreshRate() / 2);
}

void func_88900754(void) {
    if (D_88904190->choice.result != 0) {
        ((LabWindowNode *)D_88904190->pane.window)->window.updateEnabled = 1;
    }
}

extern void Input_SetRepeatController(void *arg0);
void func_8890077C(void) {
    Input_SetRepeatController(D_80087200);
}

extern void func_88004990(u8, s32);

void LabPC_HandleChoiceInput(void) {
    LabPCTextList *list = &D_88904190->choice.layout;
    s32 special_sound;

    if (((D_80087200->buttonsPressed) & 0x8000) && list->selected == 0) {
        special_sound = 0;
        switch (D_88904190->unk_120) {
        case 9:
            if (func_889004C4() != 0) {
                D_88904190->unk_124 = 12;
                *(s32 *)(D_88904190->choice.window + 32) = 0;
                LabPC_OpenChoiceWindow(0);
            } else {
                D_88904190->unk_124 = 13;
                func_88004990((D_88904190->choice.window)[0], 0);
                func_88900DB4();
            }
            break;
        case 11:
            special_sound = 1;
            D_88904190->unk_124 = 10;
            func_88004990((D_88904190->choice.window)[0], 0);
            break;
        case 12:
            if (func_88902B70(D_88904190->unk_68) == 4) {
                D_88904190->unk_124 = 13;
                func_88004990((D_88904190->choice.window)[0], 0);
                func_88900DB4();
            } else {
                D_88904190->unk_124 = 6;
                func_88004990((D_88904190->choice.window)[0], 0);
            }
            break;
        case 14:
            D_88904190->unk_124 = 6;
            func_88004990((D_88904190->choice.window)[0], 0);
            func_88004990((D_88904190->pane.window)[0], 0);
            break;
        }
        D_88904190->unk_120 = 0;
        D_88904190->unk_13E = D_8800EF18;
        if (special_sound != 0) {
            Audio_PlayCue(334);
        } else {
            Audio_PlayCue(D_88904190->unk_148);
        }
    } else if ((D_80087200->buttonsPressed) & 0xC000) {
        Audio_PlayCue(D_88904190->unk_14C);
        switch (D_88904190->unk_120) {
        case 9:
            D_88904190->unk_124 = 11;
            *(s32 *)(D_88904190->choice.window + 32) = 0;
            LabPC_OpenChoiceWindow(0);
            break;
        case 11:
            D_88904190->unk_124 = 7;
            func_88004990((D_88904190->choice.window)[0], 0);
            break;
        case 12:
            if (func_88902B70(D_88904190->unk_68) == 4) {
                D_88904190->unk_124 = 11;
                *(s32 *)(D_88904190->choice.window + 32) = 0;
                LabPC_OpenChoiceWindow(0);
            } else {
                D_88904190->unk_124 = 10;
                func_88004990((D_88904190->choice.window)[0], 0);
            }
            break;
        case 14:
            D_88904190->unk_124 = 13;
            func_88004990((D_88904190->choice.window)[0], 0);
            D_88904190->choice.result = 1;
            break;
        }
        D_88904190->unk_120 = 0;
        D_88904190->unk_13E = D_8800EF18;
    } else {
        func_88002720(&list->selected, list->count, &list->mask);
    }
}

// PORT: LabPC_DrawSelectableTextList is declared in fragment38.h
void func_88900ADC(void) {
    LabPC_DrawSelectableTextList(D_88904190->choice.window, &D_88904190->choice.layout);
}

extern void LabPC_InitTwoChoiceDialog(LabPCChoiceDialog *);


void LabPC_OpenChoiceWindow(s32 mode) {
    u8 slot;
    s16 x;
    s16 y;
    s32 style;

    switch (mode) {
    case 0:
        x = D_88904190->unk_12D + 528;
        y = D_88904190->unk_12E + 442;
        style = 8;
        break;
    case 1:
        x = D_88904190->unk_12D + 528;
        y = D_88904190->unk_12E + 345;
        style = 2;
        break;
    }
    LabPC_InitTwoChoiceDialog(&D_88904190->choice);
    slot = func_88004804(
        &D_88904190->choice.layout, 0, x, y, style, 1,
        D_88904190->unk_129, D_88904190->unk_12A, D_88904190->unk_12B,
        (s32 *)LabPC_HandleChoiceInput, (s32 *)func_88900ADC, (s32 *)func_8890077C, (s32 *)func_88900754, 1, 2);
    D_88904190->choice.window = (u8 *)&D_8800ED50[slot];
    D_88904190->unk_12C = 3;
}

void func_88900C54(void) {
    Input_SetRepeatController(D_80087200);
}




void LabPC_HandleMovePaneInput(void) {
    LabPCControllerMovePane *pane = &D_88904190->pane;
    u32 pressed = D_80087200->buttonsPressed;

    if (pressed & 0x8000) {
        Audio_PlayCue(D_88904190->unk_148);
        *(s32 *)(pane->window + 44) = 0;
        D_889041A0 = pane->selected;
        D_88904190->unk_120 = 0;
        D_88904190->unk_124 = 14;
        D_88904190->unk_13E = D_8800EF18;
        LabPC_OpenChoiceWindow(1);
    } else if (pressed & 0x4000) {
        Audio_PlayCue(D_88904190->unk_14C);
        func_88004990(pane->window[0], 0);
        D_88904190->unk_120 = 0;
        D_88904190->unk_124 = 11;
        D_88904190->unk_13E = D_8800EF18;
        LabPC_OpenChoiceWindow(0);
    } else {
        func_88002720(&pane->selected, pane->count, D_88006020);
    }
}

// PORT: LabPC_DrawMoveDetails is declared in fragment38.h
void func_88900D8C(void) {
    LabPC_DrawMoveDetails(&D_88904190->pane);
}

extern void func_889035A0(void *, u8 *, s16, s16);


void func_88900DB4(void) {
    s32 result;

    func_889035A0(&D_88904190->pane, D_88904190->unk_68,
                  D_88904190->unk_12D, D_88904190->unk_12E);
    result = func_88004804(
        0, 3,
        (s16)(D_88904190->unk_12D + 0x153),
        (s16)(D_88904190->unk_12E + 0x98),
        0, 1,
        D_88904190->unk_129,
        D_88904190->unk_12A,
        D_88904190->unk_12B,
        (s32 *)LabPC_HandleMovePaneInput, (s32 *)func_88900D8C, (s32 *)func_88900C54, (s32 *)&D_88000E4C, 1, 1);
    D_88904190->pane.window = (u8 *)&D_8800ED50[result];
    *(s16 *)(D_88904190->pane.window + 0x10) = 0xBE;
    *(s16 *)(D_88904190->pane.window + 0x12) = 0xC5;
    D_88904190->unk_12C = 3;
}

extern void func_8002602C(void);

void func_88900EE4(void) {
    Audio_PlayCue(D_88904190->unk_148);
    func_8002602C();
    func_88004990(*(u8 *)(D_88904190->unk_00), 0);
    *(s32 *)(D_88904190->unk_00 + 0x34) = 1;
    D_88904190->unk_130();
}

extern void func_80060F68(s8 *, s8 *);

extern u8 func_880032C4(void);

extern void Audio_PlayMusic(s32);

extern void Audio_FadeOutMusic(s32);

extern void func_88902BE0(u8 *, u8);



// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h

extern void ModelPreview_SetPokemon(void *, void *);

void func_88900F54(void) {
    enum { ready_status = 1 };
    u16 old_hp;
    s8 name[64];
    u16 ready;
    if (D_88904190->unk_12C != 0 && ready_status == func_880032C4()) {
        D_88904190->unk_12C -= 1;
        if (D_88904190->unk_12C == 0) *(s32 *)(D_88904190->unk_00 + 52) = 0;
        return;
    }
    switch (D_88904190->unk_120) {
    case 0:
        D_88904190->unk_13E -= D_88904190->unk_140;
        if (D_88904190->unk_13E <= 0) {
            D_88904190->unk_120 = D_88904190->unk_124;
            switch (D_88904190->unk_120) {
            case 1:
                D_88904190->unk_13E = D_88904190->unk_150;
                D_88904190->unk_140 = 1;
                Audio_PlayMusic(48);
                Audio_PlayCue(325);
                break;
            case 6:
                func_88902BE0(D_88904190->unk_68, D_88904190->unk_13C);
                Audio_PlayMusic(50);
                break;
            case 5:
                D_88904190->unk_13E = (u32)(((f32)Display_GetRefreshRate() * 0.4f) / 2);
                Audio_PlayCue(148);
                break;
            }
        }
        break;
    case 1:
        D_88904190->unk_13E -= D_88904190->unk_140;
        D_88904190->unk_142 = (D_88904190->unk_150 - D_88904190->unk_13E) * 240 / D_88904190->unk_150;
        D_88904190->unk_146 = 4096 - D_88904190->unk_13E * 2816 / D_88904190->unk_150;
        D_88904190->unk_144 += D_88904190->unk_15A;
        if (D_88904190->unk_150 - D_88904190->unk_152 == D_88904190->unk_13E) {
            D_88904190->unk_120 = 2;
            D_88904190->unk_13E = D_88904190->unk_154;
        } else if (D_88904190->unk_13E <= 0) {

            old_hp = *(u16 *)((D_88904190->unk_68) + 40);
            func_80060F68(name, Species_GetName((D_88904190->unk_68)[0]));
            if (HAL_Strcmp((s8 *)(D_88904190->unk_68 + 52), name) == 0) {
                func_80060F68(name, Species_GetName(D_88904190->unk_134));
                HAL_Strcpy((s8 *)(D_88904190->unk_68 + 52), name);
            }
            (D_88904190->unk_68)[0] = D_88904190->unk_134;
            Pokemon_RecalcStats(D_88904190->unk_68);

            *(u16 *)((D_88904190->unk_68) + 38) = *(u16 *)((D_88904190->unk_68) + 40) + *(u16 *)((D_88904190->unk_68) + 38) - old_hp;
            D_88904190->unk_134 = 0;
            D_88904190->unk_13C = func_88902E4C(&D_88904190->unk_138, D_88904190->unk_68, D_88904190->unk_11A);
            if (D_88904190->unk_13C != 0) LabPC_FormatColoredMoveName(D_88904190->unk_9A, D_88904190->unk_13C);
            if (D_88904190->unk_5C == 0) {

                switch ((D_88904190->unk_68)[0]) {
                case 186: case 199: case 208: case 212: case 230: case 233:
                    (D_88904190->unk_68)[1] = 0;
                    break;
                }
            }
            while (Display_IsFrameReady() == 0) {}
            ModelPreview_SetPokemon(D_88904190->unk_60, D_88904190->unk_68);

            ModelAnim_SetResourceAnimation(D_88904190->unk_60->resource, D_88904190->unk_60->model, D_88904190->unk_135);
            ((S1_unk_D_86002F58_004_000 *)D_88904190->unk_60->model)->unk_040.unk_0C = 0;
            D_88904190->unk_60->flags &= 0xFFFB;
            D_88904190->unk_120 = 3;
            D_88904190->unk_13E = D_88904190->unk_156;
            D_88904190->unk_140 = 1;
            D_88904190->unk_128 |= 4;
        } else if (D_88904190->unk_13E >= D_88904190->unk_150) {
            D_88904190->unk_120 = 4;
            D_88904190->unk_13E = D_88904190->unk_158;
            D_88904190->unk_140 = 1;
            D_88904190->unk_142 = 0;
            D_88904190->unk_144 = 0;
            D_88904190->unk_146 = 0;
        }
        break;
    case 2:
        D_88904190->unk_144 += D_88904190->unk_15A;
        if ((D_88904190->unk_128 & 1) && (D_80087200->buttonsPressed & 0x4000)) {
            D_88904190->unk_120 = 1;
            D_88904190->unk_13E = D_88904190->unk_150 - D_88904190->unk_152;
            D_88904190->unk_140 = -1;
            D_88904190->unk_128 |= 2;
            Audio_PlayCue(335);
            Audio_FadeOutMusic(30);
        } else {
            D_88904190->unk_13E -= D_88904190->unk_140;
            if (D_88904190->unk_13E <= 0 || (D_80087200->buttonsPressed & 0x8000)) {
                D_88904190->unk_120 = 1;
                D_88904190->unk_13E = D_88904190->unk_150 - D_88904190->unk_152;
                D_88904190->unk_140 = D_88904190->unk_13E / D_88904190->unk_156;
            }
        }
        break;
    case 3:
        D_88904190->unk_13E -= D_88904190->unk_140;
        D_88904190->unk_142 = 240 * D_88904190->unk_13E / D_88904190->unk_156;
        D_88904190->unk_146 = 1280 - (D_88904190->unk_13E * -2816) / D_88904190->unk_156;
        D_88904190->unk_144 += D_88904190->unk_15A;
        if (D_88904190->unk_13E == 25) Audio_FadeOutMusic(30);
        else if (D_88904190->unk_13E == 15) Audio_PlayGbCry((D_88904190->unk_68)[0]);
        else if (D_88904190->unk_13E <= 0) {
            D_88904190->unk_120 = 4;
            D_88904190->unk_13E = D_88904190->unk_158;
            D_88904190->unk_140 = 1;
            D_88904190->unk_142 = 0;
            D_88904190->unk_144 = 0;
            D_88904190->unk_146 = 0;
            ((S1_unk_D_86002F58_004_000 *)D_88904190->unk_60->model)->unk_040.unk_0C = 65536;
            Audio_PlayMusic(49);
        }
        break;
    case 4:
        if ((D_88904190->unk_128 & 4) && ModelAnim_IsFinished(D_88904190->unk_60->model)) {

            if (D_88904190->unk_135 == ((S1_unk_D_86002F58_004_000 *)D_88904190->unk_60->model)->unk_040.unk_00) {
                ModelAnim_SetResourceAnimation(D_88904190->unk_60->resource, D_88904190->unk_60->model, 1);
                D_88904190->unk_60->flags |= 4;
                D_88904190->unk_128 |= 8;
                break;
            }
        }
        if (D_88904190->unk_13E != 0) {
            D_88904190->unk_13E -= D_88904190->unk_140;
            if (D_88904190->unk_13E < 0) D_88904190->unk_13E = 0;
        } else {
            ready = 1;
            if (D_88904190->unk_128 & 4) ready = (D_88904190->unk_128 & 8) != 0;
            if (ready) {
                if ((D_88904190->unk_128 & 4) && D_88904190->unk_13C) {
                    if (D_80087200->buttonsPressed & 0x8000) {
                        Audio_PlayCue(D_88904190->unk_148);
                        func_88900638();
                        Audio_PlayMusic(8);
                    }
                } else if (D_80087200->buttonsPressed & 0xC000) {
                    func_88900EE4();
                    Audio_PlayMusic(8);
                }
            }
        }
        break;
    case 5:
        if (D_88904190->unk_13E != 0) D_88904190->unk_13E -= 1;
        else if (D_80087200->buttonsPressed & 0xC000) func_88900EE4();
        break;
    case 6: case 10:
        if (D_80087200->buttonsPressed & 0x8000) {
            if (D_88904190->unk_120 == 6) Audio_PlayMusic(8);
            D_88904190->unk_13C = func_88902CF0(&D_88904190->unk_138, D_88904190->unk_68, D_88904190->unk_11A);
            if (D_88904190->unk_13C != 0) {
                LabPC_FormatColoredMoveName(D_88904190->unk_9A, D_88904190->unk_13C);
                D_88904190->unk_120 = 0;
                if (func_88902B70(D_88904190->unk_68) != 4 && func_889004C4() == 0) D_88904190->unk_124 = 6;
                else D_88904190->unk_124 = 7;
                D_88904190->unk_13E = D_8800EF18;
                Audio_PlayCue(D_88904190->unk_148);
            } else if (D_88904190->unk_134 != 0) {
                Audio_PlayCue(D_88904190->unk_148);
                func_8890055C();
            } else func_88900EE4();
        }
        break;
    case 7:
        if (D_80087200->buttonsPressed & 0x8000) {
            Audio_PlayCue(D_88904190->unk_148);
            D_88904190->unk_120 = 0;
            if (func_88902B70(D_88904190->unk_68) == 4) D_88904190->unk_124 = 8;
            else {
                D_88904190->unk_124 = 12;
                LabPC_OpenChoiceWindow(0);
            }
            D_88904190->unk_13E = D_8800EF18;
        }
        break;
    case 8:
        if (D_80087200->buttonsPressed & 0x8000) {
            Audio_PlayCue(D_88904190->unk_148);
            D_88904190->unk_120 = 0;
            D_88904190->unk_124 = 9;
            D_88904190->unk_13E = D_8800EF18;
            LabPC_OpenChoiceWindow(0);
        }
        break;
    }
}






extern u8 *ModelPreview_Render(u8 *);
extern void BgStage_DrawFrame(void);
extern void func_88002C2C(s32, s32, s32);
extern s32 Texture_GetWidth(u8 *);
extern void func_88002CB8(s16, s16, s32, s32);
extern void func_88002EC0(s16, s16, s32, s32, s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h

extern void Font_DrawString(u8 *, s32, s32, void *, s32);
extern void Gfx_SetScissorRect(Gfx **, s16, s16, s32, s32);
extern void func_880015F4(s16 arg0, s16 arg1, u16 arg2, u16 arg3, s16 *arg4, s32 arg5, s32 arg6, s32 arg7);// PORT: as defined in game/src/fragments/pokemon_lab_support/fragment29_166060.c

#define GW(a, b) { Gfx *_g = (Gfx *)(D_800D0510++); _g->words.w0 = (u32)(a); _g->words.w1 = (u32)(b); } // PORT: host Gfx words
#define PX(d) ((s16)(D_88904190->unk_12D + (d)))
#define PY(d) ((s16)(D_88904190->unk_12E + (d)))

void func_88901A24(void) {
    u32 i;
    u16 strId;
    u8 *tex;
    s16 y;
    u8 pct;
    s32 flag;

    flag = 0;
    if (D_88904190->unk_12C != 0) {
        if (D_88904190->unk_120 != 13 && D_88904190->unk_120 != 14) {
            flag = 1;
        }
    }
    D_88904190->unk_64 = ModelPreview_Render(((u8 *)D_88904190->unk_60));
    BgStage_DrawFrame();
    gSPDisplayList(D_800D0510++, D_80094E38);
    Texture_LoadBlock(D_8800ECC4);
    Texture_LoadMultiBlock(D_8800ECC0, 0x80, 1);
    func_88002C2C(D_88904190->unk_129, D_88904190->unk_12A, D_88904190->unk_12B);
    if (flag != 0) {
        GfxRect_DrawTextured(PX(0xA4), PY(0x97), 0x16B, 0xA7, 0, 0, (s32)((1024.0f * (f32)Texture_GetWidth(D_8800ECC4)) / 363.0f + (0.0f < (((f32)Texture_GetWidth(D_8800ECC4) * 1024.0f) / 363.0f) ? 0.5f : -0.5f)), 0, 0);
    }
    if (D_88904190->unk_120 == 12) {
        GW(0xE7000000, 0);
        GW(0xFB000000, 0xFFAA8CFF);
    }
    GfxRect_DrawTextured(PX(0xA4), PY(0x147), 0x16B, 0x72, 0, 0, (s32)((1024.0f * (f32)Texture_GetWidth(D_8800ECC4)) / 363.0f + (0.0f < (((f32)Texture_GetWidth(D_8800ECC4) * 1024.0f) / 363.0f) ? 0.5f : -0.5f)), 0, 0);
    GW(0xE7000000, 0);
    GW(0xE200001C, 0x0F0A7008);
    if (flag != 0) {
        if (D_88904190->unk_120 == 12) {
            GW(0xFB000000, ((D_88904190->unk_12A & 0xFF) << 16) | ((D_88904190->unk_12B & 0xFF) << 8) | 0xFF | ((D_88904190->unk_129 & 0xFF) << 24));
        }
        func_88002CB8(PX(0x9F), PY(0x92), 0x178, 0xB4);
        if (D_88904190->unk_120 == 12) {
            GW(0xE7000000, 0);
            GW(0xFB000000, 0xFFAA8CFF);
        }
    }
    func_88002CB8(PX(0x9F), PY(0x142), 0x178, 0x7F);
    if (flag != 0) {
        Texture_LoadMultiBlock(D_8800ECC8, 0x100, 2);
        GW(0xE7000000, 0);
        GW(0xFB000000, -1);
        func_88002EC0(PX(0xEE), PY(0xA1), 0xD6, 0x93, 3);
    }
    switch (D_88904190->unk_120) {
        case 6:
        case 7:
        case 8:
        case 10:
            gSPDisplayList(D_800D0510++, D_80094E00);
            Texture_Draw(D_88904190->unk_12D + 0x1E9, D_88904190->unk_12E + 0x195, ResourceManager_GetTexture(0x35, D_88903E48[D_88904190->unk_13D]), 0, 0x200000);
            D_88904190->unk_13D++;
            if (D_88904190->unk_13D >= 0xCU) {
                D_88904190->unk_13D = 0;
            }
        break;
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    if (D_88904190->unk_120 != 0) {
        char buf[0x100];

        Font_ResetDrawState();
        Font_SetActive(8, 1);
        Font_SetLineHeight(0x1A);
        if (func_88900528(D_88904190->unk_120) != 0) {
            func_8004C54C(0x1A, D_88904190->unk_68 + 0x34);
            switch (D_88904190->unk_120) {
                case 8:
                case 13:
                case 14:
                    break;
                default:
                    func_8004C54C(0x41, (u8 *)D_88904190->unk_9A);
                    break;
            }
        } else {
            func_8004C54C(0x1A, (u8 *)D_88904190->unk_6C);
        }
        switch (D_88904190->unk_120) {
            case 1:
            case 2:
            case 3:
                strId = 6;
                break;
            case 4:
                if (D_88904190->unk_128 & 2) {
                    strId = 7;
                } else {
                    func_8004C54C(0x22, Species_GetName(*D_88904190->unk_68));
                    strId = 8;
                }
                break;
            case 5:
                if ((D_88904190->unk_68)[0x1E] & 1) {
                    func_8004C54C(0x20, (D_88904190->unk_68) + 0x34);
                } else {
                    func_8004C54C(0x20, Species_GetName((D_88904190->unk_68)[0]));
                }
                func_8004C54C(0x15, (u8 *)D_88904190->unk_8C);
                strId = 9;
                break;
            case 6: strId = 10; break;
            case 7: strId = 11; break;
            case 8: strId = 12; break;
            case 9: strId = 13; break;
            case 10: strId = 14; break;
            case 11: strId = 15; break;
            case 12: strId = 16; break;
            case 13: strId = 17; break;
            case 14: strId = 18; break;
        }
        Font_DrawString(D_8800687C, D_88904190->unk_12D + 0xAE, D_88904190->unk_12E + 0x14F,
                      Text_FormatString(buf, 0x100, 0x45, strId), 1);
        Font_EndDraw();
    }
    switch (D_88904190->unk_120) {
        case 1:
        case 2:
        case 3:
            gSPDisplayList(D_800D0510++, D_88903E10);
            switch (D_88904190->unk_120) {
                case 1:
                    pct = ((D_88904190->unk_150 - D_88904190->unk_13E) * 255) / D_88904190->unk_150;
                    break;
                case 2:
                    pct = (D_88904190->unk_152 * 255) / D_88904190->unk_150;
                    break;
                case 3:
                    pct = (D_88904190->unk_13E * 255) / D_88904190->unk_156;
                    break;
            }
            GW(0xFA000000 | (pct & 0xFF), -1);
            Gfx_SetScissorRect(&D_800D0510, PX(0xF1), PY(0xA4), 0xD0, 0x8D);
            tex = D_88904190->unk_64;
            y = D_88904190->unk_12E + 0xA4;
            for (i = 0; i != 0x8D; y++, i++, tex += 0x1A0) {
                gDPSetTextureImage(D_800D0510++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, tex);
                GW(0xF5100000, 0x07080200);
                GW(0xE6000000, 0);
                GW(0xF3000000, 0x070CF028);
                GW(0xE7000000, 0);
                GW(0xF5106800, 0x00080200);
                GW(0xF2000000, 0x0033C000);
                GfxRect_DrawTextured(
                    D_88904190->unk_12D + (s32)(((f32)D_88904190->unk_142 * D_80087E50[(u16)(D_88904190->unk_146 * i + D_88904190->unk_144) >> 4]) + (0.0f < ((f32)D_88904190->unk_142 * D_80087E50[(u16)(D_88904190->unk_146 * i + D_88904190->unk_144) >> 4]) ? 0.5f : -0.5f)) + 0xF1,
                    y, 0xD0, 1, -0x10, -0x10, 0x400, 0x400, 0);
            }
            break;
        default:
            gSPDisplayList(D_800D0510++, D_80094E00);
            switch (D_88904190->unk_120) {
                case 13:
                case 14:
                    Gfx_SetScissorRect(&D_800D0510, PX(0xF1), PY(0xA4), 0x62, 0x8D);
                    break;
            }
            func_880015F4(PX(0xF1), PY(0xA4), 0xD0, 0x8D, (s16 *)D_88904190->unk_64, 0, 2, 0);
            break;
    }
    Gfx_SetScissorRect(&D_800D0510, 0, 0, 0x280, 0x1E0);
}

#undef GW
#undef PX
#undef PY

// PORT: BinArchive_Open is declared in port_types.h
// PORT: BinArchive_GetFile is declared in port_types.h

// Evolution dispatcher for the lab PC's evolution view (LabPC_OpenEvolutionView
// passes its kind/mode through). Mode 0 evolves by level through
// func_88903220, 1 through LabPC_FindLevelUpEvolution with the clock flag,
// 2/4/7 through the table lookups func_8890311C and func_889031EC, and
// 3/5/6 through the fire/water/leaf stone checks. The resulting species is
// stored at D_88904190->unk_134; when it is nonzero the function pushes the
// 'EXCL' main-pool state, opens the archive RomTable_GetArchiveAddress(0) returns, and
// copies byte 0x13B0 of the entry BinArchive_GetFile selects with species - 1
// into (*(u8 *)&D_88904190->unk_135) before popping the state again.
void func_88902624(s32 mode, u8 *pokemon, s8 level) {
    typedef struct { u8 bytes[0x136]; } ResourceRecord;
    u8 *record;

    switch (mode) {
        case 0:
            D_88904190->unk_134 = func_88903220(pokemon, level);
            break;
        case 1:
            D_88904190->unk_134 = LabPC_FindLevelUpEvolution(pokemon, 1);
            break;
        case 2:
            D_88904190->unk_134 = func_88903084(pokemon[0]);
            break;
        case 3:
            D_88904190->unk_134 = LabPC_FindFireStoneEvolution(pokemon[0]);
            break;
        case 4:
            D_88904190->unk_134 = func_8890311C(pokemon[0]);
            break;
        case 5:
            D_88904190->unk_134 = LabPC_FindWaterStoneEvolution(pokemon[0]);
            break;
        case 6:
            D_88904190->unk_134 = LabPC_FindLeafStoneEvolution(pokemon[0]);
            break;
        case 7:
            D_88904190->unk_134 = func_889031EC(pokemon[0]);
            break;
    }
    if (D_88904190->unk_134 != 0) {
        main_pool_push_state(0x4558434C);
        record = (ResourceRecord *)RomTable_GetArchiveAddress(0);
        record = (ResourceRecord *)BinArchive_Open(record, 0, 1, 1);
        (*(u8 *)&D_88904190->unk_135) = ((u8 *)BinArchive_GetFile(record, D_88904190->unk_134 - 1))[0x13B0];
        main_pool_pop_state(0x4558434C);
    }
}

extern void ModelPreview_SetPokemon(void *, void *);
extern void func_88005048(void);

// PORT: the N64 sound buffer sits at 0x880068C0 inside fragment 30's bss (0x8380 bytes, up to 0x8800EC40). Here D_880068C0
// aliases D_88006860 + 96, whose storage is only 3120 bytes, so the audio DMA overwrote the globals that follow it (D_8800EF18,
// the window open/close time, among them): the view's window then counted down in state 2 and closed by itself, handing
// the input back to the list. The sound engine gets a buffer of its own.
static u8 sEvolutionAudioBuffer[0x8400] __attribute__((aligned(16)));

u8 LabPC_OpenEvolutionView(s32 kind, u8 *pokemon, s8 slot, s32 context,
                         s32 *cb2, s32 *cb3, void (*done)(void), u8 delay) {
    ModelPreview_SetPokemon(D_88904190->unk_60, pokemon);
    Audio_InitializeBufferMemory(sEvolutionAudioBuffer);
    if (kind == 0) {
        D_88904190->unk_12D = -26;
        D_88904190->unk_12E = -57;
        Color_SetRGB((Color_RGBA8 *)((u8 *)&D_88904190->unk_129), 230, 255, 240);
        D_88904190->unk_148 = 2;
        D_88904190->unk_14C = 3;
    } else {
        D_88904190->unk_12D = US_JP(8, 0);
        D_88904190->unk_12E = 0;
        Color_SetRGB((Color_RGBA8 *)((u8 *)&D_88904190->unk_129), 220, 220, 180);
        D_88904190->unk_148 = 71;
        D_88904190->unk_14C = 72;
    }
    D_88904190->unk_00 = (u8 *)&D_8800ED50[func_88004804(
        0, 3, (s16)(D_88904190->unk_12D + 159),
        (s16)(D_88904190->unk_12E + 146), 0, 2,
        D_88904190->unk_129, D_88904190->unk_12A, D_88904190->unk_12B,
        (s32 *)func_88900F54, (s32 *)func_88901A24, cb2, cb3, delay, 0)];
    *(s16 *)(D_88904190->unk_00 + 16) = 376;
    *(s16 *)(D_88904190->unk_00 + 18) = 303;
    D_88904190->unk_5C = kind;
    D_88904190->unk_68 = pokemon;
    D_88904190->unk_11A = slot;
    D_88904190->unk_11C = context;
    D_88904190->unk_130 = done;
    HAL_Strcpy((s8 *)((u8 *)&D_88904190->unk_6C), (s8 *)(pokemon + 52));
    GbSave_GetPlayerName(slot, (void *)D_88904190->unk_8C);
    func_88902624(kind, pokemon, slot);
    D_88904190->unk_12C = 3;
    D_88904190->unk_128 = 0;
    if (kind == 1) {
        D_88904190->unk_128 |= 1;
        D_88904190->unk_13C = func_88902E4C(&D_88904190->unk_138, pokemon, slot);
    }
    if (kind == 1 && D_88904190->unk_13C != 0) {
        LabPC_FormatColoredMoveName((char *)((u8 *)&D_88904190->unk_9A), D_88904190->unk_13C);
        func_88900638();
    } else if (kind == 0 && D_88904190->unk_134 == 0) {
        D_88904190->unk_120 = 0;
        D_88904190->unk_124 = 5;
        D_88904190->unk_13E = (s16)(u32)((f32)Display_GetRefreshRate() / 2);
    } else {
        func_8890055C();
    }
    D_88904190->unk_13D = 0;
    (*(u8 *)&D_88904190->unk_140) = 1;
    D_88904190->unk_142 = 0;
    D_88904190->unk_144 = 0;
    D_88904190->unk_146 = 0;
    func_88005048();
    return D_88904190->unk_134;
}
