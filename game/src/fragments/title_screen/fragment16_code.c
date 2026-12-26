#include "global.h"
#include "controller.h"
#include "fragment16.h"
#include "4EE50.h"
// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u32 func_800033A8(void);
s32 Game_GetLanguageMode(void);
#include "44E70.h"
#include "517E0.h"
#include "6670.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "4CC20.h"
extern void _bzero(void *, s32);


// The initializer clears this 0x144-byte state: a 22-byte header,
// a 15-by-20 signed-byte grid, and natural trailing alignment.
//@src/2CA0.c
// PORT: not static: the decomp's asm-side names D_82001D58 (controls[0]), D_82001D5C (controls[2]), D_82001D6C
// (fill_counter) and D_82001E70 (cells, 14 rows in) are this object on the N64; on the host they would be separate
// lifted storage, so every access goes through it (fragment16.h).
F16State1D58 sState1D58;

// PORT: ResourceManager_LoadImage is declared in port_types.h
void Fragment16_InitGridState(void) {
    F16State1D58 *state = &sState1D58;

    _bzero(&sState1D58, sizeof(sState1D58));
    state->controls[0] = 0;
    state->controls[1] = 0;
    state->controls[2] = D_82001ED6;
    state->controls[3] = Save_GetRivalRoundsBeaten();
    state->resources[0] = ResourceManager_LoadImage(0);
    state->resources[1] = ResourceManager_LoadImage(1);
    state->resources[2] = ResourceManager_LoadImage(28);
}

s32 func_82000098(void) {
    s32 ret = 0;
    F16State1D58 *state = &sState1D58;
    if (state->controls[2] < state->controls[3]) { // PORT: was D_82001D58 + 4 / + 6
        state->controls[0] = 1;
        state->controls[1] = 0;
        state->fill_counter = -1; // PORT: was D_82001D6C
        ret = 1;
        Audio_PlayCue(350);
    }
    return ret;
}

/* mkdraft:Fragment16_UpdateGridFill begin */
// Legacy view of controls[2], retaining its existing object symbol.

// Fill the transition grid; once every cell reaches five, commit the
// target selection to the saved settings and the current state.
void Fragment16_UpdateGridFill(void) {
    s32 found;
    s32 index;
    s32 level;
    s8 *base;
    s8 *p;
    s16 *sel;
    s16 *flag;
    F16State1D58 *state = &sState1D58;

    flag = &state->controls[0]; // PORT: was &D_82001D58
    if (*flag == 1) {
        found = 1;
        sel = &state->fill_counter; // PORT: was &D_82001D6C
        if (*sel < 300) {
            *sel = *sel + 1;
        }
        level = 14;
        base = &state->cells[14][0] - 0x16; // PORT: was D_82001E70 (row 14 is read at base + 0x16, the N64 offset of cells)
        for (; level >= 0; level--) {
            index = 0;
            p = base + 0x16;
            for (; index < 20; index++, p++) {
                if (*sel >= 33 - index - level) {
                    if (*p < 5) {
                        (*p)++;
                    }
                }
                if (*p != 5) {
                    found = 0;
                }
            }
            base -= 0x14;
        }
        if (found != 0) {
            s16 *controls = state->controls;
            s16 selection;
            controls[0] = 0;
            controls[1] = 0;
            selection = controls[3];
            D_82001ED6 = selection;
            controls[2] = selection; // PORT: was D_82001D5C
            Save_SetOptions((Quad800548C4 *)D_82001ED0);
        }
    }
}
/* mkdraft:Fragment16_UpdateGridFill end */

/* mkdraft:func_820001F0 begin */


void func_820001F0(F16State1D58 *arg0) { // PORT: typed (was s16 *)
    s32 x;
    s32 y;
    s32 width;
    s32 height;
    s32 index;
    s32 alpha;
    s32 step;

    Gfx_ResetScreenScissor();
    width = 640;
    height = 480;
    step = 32;
    for (y = 0; y < height; y += step) {
        for (x = 0; x < width; x += step) {
            u8 *texture; // PORT: a pointer (was s32)

            index = (y / step) * 20 + (x / step);
            texture = (u8 *)arg0->resources[arg0->controls[3]] + index * 0x200;
            if (arg0->cells[0][index] == 5) {
                gDPLoadTextureBlock(D_800D0510++, (u8 *)(texture), G_IM_FMT_RGBA, G_IM_SIZ_16b, 16, 16, 0,
                                    G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
                gSPTextureRectangle(D_800D0510++, x << 2, y << 2, (x + step) << 2, (y + step) << 2, G_TX_RENDERTILE,
                                    0, 0, 0x200, 0x200);
            }
        }
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    for (y = 0; y < height; y += step) {
        for (x = 0; x < width; x += step) {
            u8 *texture; // PORT: a pointer (was s32)

            index = (y / step) * 20 + (x / step);
            texture = (u8 *)arg0->resources[arg0->controls[3]] + index * 0x200;
            alpha = arg0->cells[0][index] * 255 / 5;
            if (alpha > 0 && alpha < 255) {
                gDPPipeSync(D_800D0510++);
                gDPSetEnvColor(D_800D0510++, 255, 255, 255, alpha);
                gDPLoadTextureBlock(D_800D0510++, (u8 *)(texture), G_IM_FMT_RGBA, G_IM_SIZ_16b, 16, 16, 0,
                                    G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
                gSPTextureRectangle(D_800D0510++, x << 2, y << 2, (x + step) << 2, (y + step) << 2, G_TX_RENDERTILE,
                                    0, 0, 0x200, 0x200);
            }
        }
    }
}
/* mkdraft:func_820001F0 end */

extern void Gfx_DrawScreenBackground(u8 *);
void func_820006B8(void) {
    F16State1D58 *base = &sState1D58; // PORT: typed (was D_82001D58 and raw offsets)
    Gfx_DrawScreenBackground(base->resources[base->controls[2]]);
    if (base->controls[0] == 1) {
        func_820001F0(base);
    }
}

// PORT: the PRESS START blink state (D_82001EA0 on the N64). The decomp's static and the D_82001EA0..D_82001EAA
// accesses are one object at one address there; here the C object owns it and every access goes through it (the
// lifted D_82001EA0 was a second, never-written copy, so PRESS START never drew).
Fragment16FadeState sFadeState;


s32 func_8200070C(void) {
    Fragment16FadeState *fade = &sFadeState;

    _bzero(&sFadeState, sizeof(sFadeState)); // PORT: was D_82001EA0, 0xC
    fade->mode = 0;
    fade->counter = 0;
    fade->alpha = 0;
    fade->x = 0x140; // PORT: was D_82001EA8
    if (Game_GetLanguageMode() == 0) {
        fade->y = 0x178; // PORT: was D_82001EAA
    } else {
        fade->y = 0x141;
    }
    if (func_800061EC()) {
        fade->flags |= 1;
    }
}


// Steps the overlay fade: mode 1 waits, then covers the screen and starts the
// mode-2 blink; mode 3 pulses until the overlay is opaque past the limit, then
// mode 4 ramps it back to clear and finishes in mode 5.
void func_82000794(void) {
    // Phase lengths in frames (D_82001CD8..D_82001CEC). IDO reloads them
    // after calls only as statics of this function.
    static s32 sBlinkFadeIn = 16;
    static s32 sBlinkHold = 20;
    static s32 sBlinkFadeOut = 16;
    static s32 sPulseFadeIn = 2;
    static s32 sPulseHold = 1;
    static s32 sPulseFadeOut = 2;
    s32 pad[2];
    s32 period;
    s32 limit;
    s32 phase;
    Fragment16FadeState *fade = &sFadeState;

    period = sPulseFadeIn + sPulseHold + sPulseFadeOut;
    switch (fade->mode) {
        case 1:
            fade->counter++;
            if (fade->counter < Display_GetRefreshRate() * 2 / 5) {
                fade->mode = 2;
                fade->alpha = 255;
                fade->flags |= 2;
                fade->counter = sBlinkHold;
            }
            break;
        case 2:
            fade->counter = (fade->counter + 1) % 64;
            if (fade->counter < sBlinkFadeIn) {
                fade->alpha = fade->counter * 255 / sBlinkFadeIn;
            } else if (fade->counter < sBlinkFadeIn + sBlinkHold) {
                fade->alpha = 255;
            } else if (fade->counter < sBlinkFadeIn + sBlinkHold + sBlinkFadeOut) {
                phase = fade->counter - sBlinkFadeIn - sBlinkHold;
                fade->alpha = 255 - phase * 255 / sBlinkFadeOut;
            } else {
                fade->alpha = 0;
            }
            break;
        case 3:
            fade->counter++;
            if (D_82001D50 != 0) {
                limit = Display_GetRefreshRate() * 3 / 5;
            } else {
                limit = 10;
            }
            if (fade->counter >= limit && fade->alpha == 255) {
                fade->mode = 4;
                fade->alpha = 255;
                fade->counter = 0;
            } else {
                phase = fade->counter % period;
                if (phase < sPulseFadeIn) {
                    fade->alpha = phase * 255 / sPulseFadeIn;
                } else if (phase < sPulseFadeIn + sPulseHold) {
                    fade->alpha = 255;
                } else if (phase < sPulseFadeIn + sPulseHold + sPulseFadeOut) {
                    fade->alpha = 255 - (phase - sPulseFadeIn - sPulseHold) * 255 / sPulseFadeOut;
                } else {
                    fade->alpha = 0;
                }
            }
            break;
        case 4:
            limit = Display_GetRefreshRate() * 2 / 5;
            fade->counter++;
            fade->alpha = 255 - fade->counter * 255 / limit;
            if (fade->counter < limit) {
                fade->mode = 5;
                fade->alpha = 0;
                fade->counter = 0;
            }
            break;
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
void Fragment16_DrawFadingOverlay(void) {
    void *texture; // PORT: a pointer (was 32-bit)
    if (sFadeState.mode != 0 && sFadeState.alpha > 0) { // PORT: was D_82001EA0, D_82001EA4.alpha
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetEnvColor(D_800D0510++, 255, 255, 255, sFadeState.alpha);
        texture = ResourceManager_GetTexture(0x13D, 0);
        Texture_Draw(sFadeState.x, sFadeState.y, texture, 1, 0);
    }
}

// func_82000794 dispatches on the fade mode and steps counter each frame;
// Fragment16_DrawFadingOverlay draws the overlay quad with alpha as the env-color
// alpha. func_8200070C clears the state during fragment setup.

// Starts fade sequence mode 1: the screen is held clear, then instantly covered (the
// mode-1 exit in func_82000794 sets alpha = 255, flags bit 1, and mode 2).
void func_82000CB0(void) {
    Fragment16FadeState *fade = &sFadeState;
    if (fade->flags & 1) {
        fade->mode = 1;
        fade->counter = 0;
        fade->alpha = 0;
    }
}

// Requires the Fragment16FadeState typedef and sFadeState declaration above.

// Starts fade sequence mode 3: the overlay alpha pulses, and once it reaches 255 after
// the sequence length, func_82000794 enters mode 4, which ramps the overlay back to clear.
void func_82000CE0(void) {
    Fragment16FadeState *fade = &sFadeState;
    if (fade->flags & 1) {
        fade->mode = 3;
        fade->counter = 0;
        fade->alpha = 0;
    }
}

// The title logo ('titl'): modulate by the primitive color, opaque render mode.
s32 func_82000D10(s32 arg0, u8 *arg1) {
    if (arg0 == 0) {
        ((UiImageNode *)arg1)->renderMode = 0x21; // PORT: typed (was arg1[0x28])
    }
    return 0;
}


s32 func_82000D24(s32 arg0, void *arg1) {
    if (arg0 == 0) {
        (*(s16 *)((u8 *)(&D_82001EB8) + (0))) = (s16) (*(s16 *)((u8 *)(arg1) + (8)));
        (*(s16 *)((u8 *)(&D_82001EB8) + (2))) = (s16) (*(s16 *)((u8 *)(arg1) + (0xA)));
        D_82001EBC = (*(s16 *)((u8 *)(arg1) + (0xC)));
        D_82001EBE = (*(s16 *)((u8 *)(arg1) + (0xE)));
    }
    return 0;
}


s32 func_82000D64(s32 arg0, void *arg1) {
    if (arg0 == 0) {
        D_82001EC0 = (*(s16 *)((u8 *)(arg1) + (0xA)));
    }
    return 0;
}

s32 func_82000D80(s32 arg0, void *arg1) {
    switch (arg0) {                                 /* irregular */
    case 1:
        break;
    case 0:
        if (func_800033A8() != 0) {
            (*(u16 *)((u8 *)(arg1) + (2))) = (u16) ((*(u16 *)((u8 *)(arg1) + (2))) | 2);
        } else {
            (*(u16 *)((u8 *)(arg1) + (2))) = (u16) ((*(u16 *)((u8 *)(arg1) + (2))) & 0xFFFD);
        }
        break;
    }
    return 0;
}
