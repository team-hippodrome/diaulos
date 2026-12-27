#include "global.h"
#include "controller.h"
#include "fragment64.h"
#include "4EE50.h"
#include "8470.h"
#include "3A00.h"
#include "3280.h"
#include "4CC20.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)



// This file's .data (16-byte section at 0x87F0F600): two prim/env colour
// endpoint pairs blended by func_87F00944, D_87F0F610, and func_87F00944's
// pulse timer static.
u8 D_87F0F600[4] = { 0xFF, 0xFF, 0x64, 0xFF };
u8 D_87F0F604[4] = { 0xA0, 0x46, 0x00, 0xFF };
u8 D_87F0F608[4] = { 0xA0, 0x78, 0x00, 0xFF };
u8 D_87F0F60C[4] = { 0x46, 0x28, 0x00, 0xFF };
static MinigameCore sMinigameCore;
MinigameCore *D_87F0F610 = &sMinigameCore;
u32 func_87F00930(void) {
    return ((u32)D_87F0F610->flags) >> 7;
}

// Color pair handed to func_87F00944. The callee reads both words byte-by-byte
// and rebuilds each as (r << 24) | (g << 16) | (b << 8) | a, so the word
// stores big-endian RGBA.

// Declared with a return value so $v0 counts as live after the call, which
// gives retail's temp registers.
extern s32 UiTree_GetDrawOrigin(s16 *);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h

// One channel of the prim/env pulse: from[i] * (1 - w) + to[i] * w.
#define PULSE_CHANNEL(from, to, i) ((u32)((f32)(from)[i] * iw + (f32)(to)[i] * w) & 0xFF)
#define PULSE_CHANNEL_R(from, to) ((u32)((f32)(to)[0] * w + (f32)(from)[0] * iw) & 0xFF)

// Draws a sprite at arg0's position. With arg3 set, the prim/env colors pulse
// between D_87F0F600/D_87F0F604 and D_87F0F608/D_87F0F60C over a 41-frame
// cycle; otherwise arg1/arg2 are used as given. The OR operands are written in
// the order IDO needs to evaluate the channels like retail.
void func_87F00944(UiImageNode *arg0, unk_func_87F01110_color arg1, unk_func_87F01110_color arg2, s32 arg3) { // PORT: arg0 is the image node (was u8 * read at N64 offsets)
    static s32 sPulseTimer = 0; // D_87F0F614
    s32 pad; // keeps pos at sp+0x48
    s16 pos[2];
    f32 w;
    f32 iw;

    UiTree_GetDrawOrigin(pos);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetCombine(D_800D0510++, 0x30FE61, 0x55FEF379);
    if (arg3 != 0) {
        sPulseTimer++;
        if (sPulseTimer >= 0x29) {
            sPulseTimer = 0;
        }
        w = (1.0f - D_80088E50[(u16)(u32)(D_87F11460 * ((f32)sPulseTimer / 40.0f)) >> 4]) * 0.5f;
        iw = 1.0f - w;
        {
            Gfx *_g = D_800D0510++;
            _g->words.w0 = 0xFA000000;
            _g->words.w1 = (PULSE_CHANNEL(D_87F0F600, D_87F0F608, 1) << 16) | (PULSE_CHANNEL(D_87F0F600, D_87F0F608, 2) << 8) |
                           (PULSE_CHANNEL_R(D_87F0F600, D_87F0F608) << 24) | 0xFF;
        }
        {
            Gfx *_g = D_800D0510++;
            _g->words.w0 = 0xFB000000;
            _g->words.w1 = (PULSE_CHANNEL(D_87F0F604, D_87F0F60C, 1) << 16) | (PULSE_CHANNEL(D_87F0F604, D_87F0F60C, 2) << 8) |
                           (PULSE_CHANNEL_R(D_87F0F604, D_87F0F60C) << 24) | 0xFF;
        }
    } else {
        {
            Gfx *_g = D_800D0510++;
            _g->words.w0 = 0xFA000000;
            _g->words.w1 = ((arg1.rgba[1] & 0xFF) << 16) | ((arg1.rgba[2] & 0xFF) << 8) | (arg1.rgba[3] & 0xFF) |
                           ((arg1.rgba[0] & 0xFF) << 24);
        }
        {
            Gfx *_g = D_800D0510++;
            _g->words.w0 = 0xFB000000;
            _g->words.w1 = ((arg2.rgba[1] & 0xFF) << 16) | ((arg2.rgba[2] & 0xFF) << 8) | (arg2.rgba[3] & 0xFF) |
                           ((arg2.rgba[0] & 0xFF) << 24);
        }
    }
    Texture_Draw(arg0->node.x + pos[0], arg0->node.y + pos[1],
                  ResourceManager_GetTexture(arg0->archive, arg0->entry), 0, 0); // PORT: N64 +0x8, +0xA, +0x24, +0x26
    gSPDisplayList(D_800D0510++, D_80094F50);
}

#undef PULSE_CHANNEL
#undef PULSE_CHANNEL_R

/* mkdraft:func_87F01110 begin */

extern void func_87F00944(UiImageNode *arg0, unk_func_87F01110_color arg1, unk_func_87F01110_color arg2, s32 arg3);

// Always returns 1. arg0 == 0 only clears bit 1 of the u16 at arg1 + 2.
// arg0 == 1 picks a color pair for func_87F00944: the word at D_87F0F610 + 0x10
// selects a row (0..2), the word at arg1 + 0x20 a column, and the word at
// D_87F0F610 + 0x30 must equal the pair's value (row 0: columns 0/1/2 require
// 2/3/4; rows 1 and 2: columns 0/1 require 2 and 4). func_87F01870 writes the
// row word. //@{src/fragments/64/fragment64_3235A0.c}

s32 func_87F01110(s32 arg0, u8 *arg1) {
    u32 mode;
    unk_func_87F01110_color prim;
    unk_func_87F01110_color env;
    s32 selected;

    selected = 0;
    switch (arg0) {
    case 0:
        (*(u16 *)(arg1 + 2)) = (u16) ((*(u16 *)(arg1 + 2)) & 0xFFFD);
        break;
    case 1:
        switch (D_87F0F610->mode) {
        case 0:
            switch ((mode = (u32)(uintptr_t)((UiNode *)arg1)->userData)) {
            case 0:
                if (D_87F0F610->selected == 2) {
                    selected = 1;
                }
                break;
            case 1:
                if (D_87F0F610->selected == 3) {
                    selected = 1;
                }
                break;
            case 2:
                if (D_87F0F610->selected == 4) {
                    selected = 1;
                }
                break;
            }
            break;
        case 1:
            switch ((mode = (u32)(uintptr_t)((UiNode *)arg1)->userData)) {
            case 0:
                if (D_87F0F610->selected == 2) {
                    selected = 1;
                }
                break;
            case 1:
                if (D_87F0F610->selected == 4) {
                    selected = 1;
                }
                break;
            }
            break;
        case 2:
            switch ((mode = (u32)(uintptr_t)((UiNode *)arg1)->userData)) {
            case 0:
                if (D_87F0F610->selected == 2) {
                    selected = 1;
                }
                break;
            case 1:
                if (D_87F0F610->selected == 4) {
                    selected = 1;
                }
                break;
            }
            break;
        }
        // PORT: set by byte (a word store reverses the bytes on the host): FFFFEBFF, AA5A00FF
        prim.rgba[0] = 0xFF, prim.rgba[1] = 0xFF, prim.rgba[2] = 0xEB, prim.rgba[3] = 0xFF;
        env.rgba[0] = 0xAA, env.rgba[1] = 0x5A, env.rgba[2] = 0x00, env.rgba[3] = 0xFF;
        func_87F00944((UiImageNode *)arg1, prim, env, selected);
        break;
    }
    return 1;
}
/* mkdraft:func_87F01110 end */

// Sets or clears bit 1 of the u16 at arg1 + 2. arg0 == 0 always clears it.
// arg0 == 1 clears it unless a mode pairing matches: the word at
// D_87F0F610 + 0x10 picks a row (0..2), the word at arg1 + 0x20 picks a
// column, and the word at D_87F0F610 + 0x30 must equal the column's
// required value (row 0: columns 0/1/2 require 2/3/4; rows 1 and 2:
// columns 0/1 require 2 and 4). func_87F01870 writes both state words.
void func_87F012BC(s32 arg0, void *arg1) {
    s32 temp_v0;
    u32 temp_v0_2;
    u32 temp_v0_3;
    u32 temp_v0_4;

    switch (arg0) {                                 /* irregular */
    case 0:
        (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) & 0xFFFD);
        return;
    case 1:
        temp_v0 = D_87F0F610->mode;
        switch (temp_v0) {                          /* irregular */
        case 0:
            temp_v0_2 = ((s32)(intptr_t)((UiNode *)arg1)->userData);
            switch (temp_v0_2) {                    /* irregular */
            case 0:
                if (D_87F0F610->selected == 2) {
                    (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) | 2);
                    return;
                }
                (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) & 0xFFFD);
                return;
            case 1:
                if (D_87F0F610->selected == 3) {
                    (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) | 2);
                    return;
                }
                (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) & 0xFFFD);
                return;
            case 2:
                if (D_87F0F610->selected == 4) {
                    (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) | 2);
                    return;
                }
                (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) & 0xFFFD);
                return;
            }
            break;
        case 1:
            temp_v0_3 = ((s32)(intptr_t)((UiNode *)arg1)->userData);
            switch (temp_v0_3) {                    /* irregular */
            case 0:
                if (D_87F0F610->selected == 2) {
                    (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) | 2);
                    return;
                }
                (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) & 0xFFFD);
                return;
            case 1:
                if (D_87F0F610->selected == 4) {
                    (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) | 2);
                    return;
                }
                (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) & 0xFFFD);
                return;
            }
            break;
        case 2:
            temp_v0_4 = ((s32)(intptr_t)((UiNode *)arg1)->userData);
            switch (temp_v0_4) {                    /* irregular */
            case 0:
                if (D_87F0F610->selected == 2) {
                    (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) | 2);
                    return;
                }
                (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) & 0xFFFD);
                return;
            case 1:
                if (D_87F0F610->selected == 4) {
                    (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) | 2);
                    return;
                }
                (*(u16 *)((u8 *)arg1 + 2)) = (u16) ((*(u16 *)((u8 *)arg1 + 2)) & 0xFFFD);
                return;
            }
            break;
        }
        break;
    }
}

/* mkdraft:func_87F014C4 begin */
// Sound setup for one player slot: loads bank arg1 into the slot's resource
// field, starts a sequence player for it, and registers that bank's sequences
// and channels on the player node. arg0 is the slot index (the table entry is
// D_87F0F610 + arg0 * 4: resource at +0x14, player node at +0x20); arg1 is the
// bank id. func_87F01870 calls it with (0, 118) for the one-player mode and
// (1, 194), (2, 121) for the two-player mode.
extern void *UiScript_Load(s32 id);
// PORT: UiScript_Build is declared in 4EE50.h
extern void func_87F0AA80(void *node, s32 id, void *data);
extern void *func_87F0AB08(void *node, s32 id, void (*callback)(s32, void *), void *arg);
// FAKE: the callee returns void (//@src/4CC20.c) but is declared with an s32
// result, because the discarded result keeps v0 reserved in uopt's temp
// coloring. A void declaration scores 20 (the slot pointer lands in $v1).
extern s32 UiScript_LoadResources(u8 *cursor, s32 *errors);
// Not declared by the included headers; the prototype is required because an
// implicit int result also keeps v0 reserved after the call (score 15).
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h

void func_87F014C4(s32 arg0, s32 arg1) {
    u8 *pool_block;
    s32 pad[8]; // FAKE: named-local area; without it the callback pointer spills to 0x24 instead of 0x20 (score 202)
    void *resource;

    resource = UiScript_Load(arg1);
    D_87F0F610->resource[arg0] = resource;
    if (resource != NULL) {
        pool_block = MainPool_AllocState(main_pool_get_available(), 0);
        D_87F0F610->node[arg0] = UiScript_Build(pool_block, D_87F0F610->resource[arg0]);
        MainPool_FinalizeAllocation(pool_block);
        UiScript_LoadResources(D_87F0F610->resource[arg0], &D_87F0F610->errors);
        // 'PNC1'..'PNC3' channel ids and 'PKM1'..'PKM4' sequence ids.
        // func_87F01110 and func_87F012BC are the per-sequence callbacks;
        // func_87F012BC sets or clears bit 1 of the node's flags word.
        switch (arg1) {
        case 118:
            func_87F0AB08(D_87F0F610->node[arg0], 0x504E4331, func_87F01110, NULL);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504E4332, func_87F01110, (void *)1);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504E4333, func_87F01110, (void *)2);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504B4D31, func_87F012BC, NULL);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504B4D34, func_87F012BC, (void *)1);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504B4D32, func_87F012BC, (void *)2);
            func_87F0AA80(D_87F0F610->node[arg0], 0x504B4D31, &D_87F1121C);
            func_87F0AA80(D_87F0F610->node[arg0], 0x504B4D32, &D_87F11234);
            func_87F0AA80(D_87F0F610->node[arg0], 0x504B4D34, &D_87F11298);
            return;
        case 194:
            func_87F0AB08(D_87F0F610->node[arg0], 0x504E4331, func_87F01110, NULL);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504E4332, func_87F01110, (void *)1);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504B4D31, func_87F012BC, NULL);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504B4D32, func_87F012BC, (void *)1);
            func_87F0AA80(D_87F0F610->node[arg0], 0x504B4D31, &D_87F1121C);
            func_87F0AA80(D_87F0F610->node[arg0], 0x504B4D32, &D_87F11234);
            return;
        case 121:
            func_87F0AB08(D_87F0F610->node[arg0], 0x504E4331, func_87F01110, NULL);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504E4332, func_87F01110, (void *)1);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504B4D34, func_87F012BC, NULL);
            func_87F0AB08(D_87F0F610->node[arg0], 0x504B4D32, func_87F012BC, (void *)1);
            func_87F0AA80(D_87F0F610->node[arg0], 0x504B4D34, &D_87F11298);
            func_87F0AA80(D_87F0F610->node[arg0], 0x504B4D32, &D_87F11234);
            break;
        }
    }
}
/* mkdraft:func_87F014C4 end */

void func_87F01870(void *arg0) {
    D_87F0F610 = &sMinigameCore;
    D_87F0F610->session = arg0;
    D_87F0F610->selected = 2;
    D_87F0F610->flags &= ~0x80; // Clears the bit func_87F00930 returns.
    D_87F0F610->alpha = 0;
    func_87F0E390(&D_87F0F610->input, D_87F0F610->session); // TODO(port): D_87F0F610 is read at N64 offsets; its session at 0xC overlaps the host MinigameInput
    switch (D_87F0F610->session[0x2180]) {
        case 0:
            D_87F0F610->mode = 0;
            func_87F014C4(0, 118);
            break;
        case 1:
            D_87F0F610->mode = 1;
            func_87F014C4(1, 194);
            func_87F014C4(2, 121);
            break;
    }
}

void func_87F01934(void) {
    ControllerState *entry = D_800CE060;
    s32 offset;

    for (offset = 0; offset < 8; offset += 2) {
        D_87F0F610->controllerFlags[offset / 2] = entry->flags;
        Cont_EnableStickAsDpad(entry);
        entry++;
    }
}

/* mkdraft:func_87F019A4 begin */
void func_87F019A4(void) {
    ControllerState *entry = D_800CE060;
    s32 offset;

    for (offset = 0; offset < 8; offset += 2) {
        entry->flags = D_87F0F610->controllerFlags[offset / 2];
        entry++;
    }
}
/* mkdraft:func_87F019A4 end */

extern void Audio_PlayDefaultSound(s32);
extern void Audio_UnmuteMusic();
void func_87F019F0(void) {
    Audio_UnmuteMusic();
    if (D_87F0F610->selected == 2) {
        Audio_PlayDefaultSound(0xCF08);
        return;
    }
    Audio_PlayDefaultSound(0xCF02);
}

/* mkdraft:func_87F01A40 begin */
extern void Audio_PlayDefaultSound(s32);
extern void Audio_PauseSfxAndMuteMusic(void);

// FAKE: two no-op spellings that shift uopt's colour walk, both semantically
// identical to the plain forms beside them. `>> 7` is the same test as
// `(s8)D_87F0F610->flags >= 0` (retail's `lb` + `bltzl`): uopt allocates a temp
// for the shift, then folds the shift into the branch, so the temp claims a
// colour and emits no instruction. `& 0xFF` is a no-op on the u8 lvalue read
// by `|=`; its temp folds into the `ori` and claims the colour that the
// `lbu`'s temp would otherwise take. Without the shift form the function
// scores 390, without the mask 365.

s32 func_87F01A40(void) {
    s32 result;
    u16 buttons;

    buttons = func_87F0E610(&D_87F0F610->input, -1);
    if (StageContext_GetFadeMode() != 0) {
        result = 2;
        goto end;
    }
    if (D_87F0F610->session[0x2180] == 4) {
        result = 0;
        goto end;
    }
    if ((((u32)D_87F0F610->flags) >> 7) == 0) {
        if (buttons & 0x1000) {
            func_87F01934();
            result = 1;
            D_87F0F610->flags = (D_87F0F610->flags & 0xFF) | 0x80;
            switch (D_87F0F610->session[0x2180]) {
            case 0:
                D_87F0F610->mode = 0;
                break;
            case 1:
                D_87F0F610->mode = 1;
                break;
            }
            Audio_PauseSfxAndMuteMusic();
            goto end;
        }
        result = 0;
        goto end;
    }
    result = 1;
    switch (D_87F0F610->mode) {
    case 0:
        D_87F0F610->selected += ((buttons & 0x400) > 0) - ((buttons & 0x800) > 0);
        if (D_87F0F610->selected < 2) {
            D_87F0F610->selected = 4;
        }
        if (D_87F0F610->selected > 4) {
            D_87F0F610->selected = 2;
        }
        break;
    case 1:
    case 2:
        D_87F0F610->selected += (((buttons & 0x400) > 0) - ((buttons & 0x800) > 0)) * 2;
        if (D_87F0F610->selected < 2) {
            D_87F0F610->selected = 4;
        }
        if (D_87F0F610->selected > 4) {
            D_87F0F610->selected = 2;
        }
        break;
    }
    if (buttons & 0xC00) {
        Audio_PlayDefaultSound(0xCF01);
    }
    if (D_87F0F610->alpha < 0xA0) {
        D_87F0F610->alpha += 0x14;
    } else {
        D_87F0F610->alpha = 0xB4;
    }
    if (buttons & 0x9000) {
        if (D_87F0F610->mode == 1) {
            if (D_87F0F610->selected == 4) {
                D_87F0F610->mode = 2;
                D_87F0F610->selected = 2;
                Audio_PauseSfxAndMuteMusic();
                goto end;
            }
            func_87F019A4();
            result = D_87F0F610->selected;
            if (result == 2) {
                D_87F0F610->flags &= ~0x80;
                D_87F0F610->alpha = 0;
            }
            func_87F019F0();
            goto end;
        } else {
            func_87F019A4();
            result = D_87F0F610->selected;
            if (result == 2) {
                D_87F0F610->flags &= ~0x80;
                D_87F0F610->alpha = 0;
            }
            func_87F019F0();
            goto end;
        }
    }
end:
    return result;
}
/* mkdraft:func_87F01A40 end */

extern void UiTree_Draw(struct UiNode *arg0);// PORT: as defined in game/src/4F800.c
void func_87F01D44(void) {
    if ((u32)D_87F0F610->flags >> 7) {
        func_87F08FA0(D_87F0F610->alpha);
        UiTree_Draw(D_87F0F610->node[D_87F0F610->mode]);
    }
}
