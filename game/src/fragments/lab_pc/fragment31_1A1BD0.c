#include "global.h"
#include "fragment30_globals.h"
void func_88002720(s16 *arg0, u16 arg1, F29TextMask *arg2); // PORT: as defined in fragment29_168330.c
#include "controller.h"
#include "fragment31.h"
#include "47580.h"
#include "dp_intro.h"
#include "44E70.h"
#include "3280.h"
#include "audio_cue_dispatch.h"
#include "fragment30_globals.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)



#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

/* PORT: MainPool_AllocAligned is declared in main_pool.h */       /* extern */
/* PORT: MainPool_AllocState is declared in main_pool.h */              /* extern */
/* PORT: MainPool_FinalizeAllocation is declared in main_pool.h */           /* extern */
/* PORT: Util_Malloc is declared in port_types.h */                          /* extern */
M2C_UNK ResourceManager_LoadTextureFile(M2C_UNK);                     /* extern */
/* PORT: ResourceManager_GetTexture is declared in port_types.h */                /* extern */
s8 Save_GetRecordListCount(M2C_UNK);                          /* extern */
s32 GbSave_GetRecordCapacity(M2C_UNK);                         /* extern */
/* PORT: main_pool_get_available is declared in main_pool.h */                      /* extern */
/* PORT: main_pool_push_state is declared in main_pool.h */              /* extern */

void func_8822E950(void) {
    void *sp24; // PORT: the pool state is a pointer (was s32, truncated)
    s32 sp20;
    void *temp_v0;

    main_pool_push_state(0x50495550);
    D_88234970 = Util_Malloc(sizeof(LabPcBoxGrid)); // PORT: was 0x30
    sp20 = GbSave_GetRecordCapacity(0x21);
    if (Save_GetRecordListCount(0x11) < sp20) {
        D_88234970->capacity = GbSave_GetRecordCapacity(0x21);
    } else {
        D_88234970->capacity = Save_GetRecordListCount(0x11);
    }
    temp_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    sp24 = temp_v0;
    D_88234970->iconBuffer = MainPool_AllocAligned(temp_v0, D_88234970->capacity * 0xC80, 8);
    MainPool_FinalizeAllocation(sp24);
    ResourceManager_LoadTextureFile(0x9A);
    D_88234970->images[0] = ResourceManager_GetTexture(0x9A, 0);
    ResourceManager_LoadTextureFile(0xF1);
    D_88234970->images[1] = ResourceManager_GetTexture(0xF1, 0);
    ResourceManager_LoadTextureFile(0xF3);
    D_88234970->images[2] = ResourceManager_GetTexture(0xF3, 0);
}
// PORT: Util_Free is declared in port_types.h
// PORT: main_pool_pop_state is declared in main_pool.h
void func_8822EA80(void) {
    Util_Free(*(void **)(&D_88234970));
    main_pool_pop_state(0x50495550);
}


void func_8822EAB0(void) {
    D_88234970->node->window.drawEnabled = 0;
}


void func_8822EAC4(void) {
    D_88234970->node->window.drawEnabled = 1;
}

extern void func_8000612C();

void func_8822EADC(void) {
    func_8000612C();
    D_88234970->node->window.updateEnabled = 1;
}

void func_88802DCC(s32 mode, u8 *pokemon, void (*open)(void), void (*draw)(void), void (*close)(void), void *swap, u8 arg6, u8 arg7);// PORT: as defined in game/src/fragments/lab_ui_support/fragment37_code.c
extern u8 func_882313A4;

void func_8822EB10(u8 *arg0) { // PORT: a pointer to the record (was s32, truncated)
    func_88802DCC(0, arg0, func_8822EAB0, func_8822EADC, func_8822EAC4, &func_882313A4, 0, 1);
    D_88234970->node->window.updateEnabled = 0;
}



extern void func_88004990(u8, s32);


void func_8822EB78(void) {
    u8 index;
    s16 start[2];

    if (D_80087200->buttonsPressed & 0x4000) {
        Audio_PlayCue(0x48);
        D_880068B8 = 1;
        func_88004990(D_88234970->node->id, 0);
        return;
    }
    if (D_80087200->buttonsPressed & 0x8000) {
        index = D_88234970->x + D_88234970->y * 6;
        if (index >= D_88234970->box->count) {
            Audio_PlayCue(0x49);
            return;
        }
        Audio_PlayCue(0x47);
        D_882345F4 = (u8 *)D_88234970->box->entries[index];
        func_8822EB10(D_882345F4 + 8);
        return;
    }
    start[0] = D_88234970->x;
    start[1] = D_88234970->y;
    if (D_80087200->buttonsRepeat & 0x800) {
        D_88234970->y--;
        if (D_88234970->y < 0) {
            D_88234970->y = 4;
        }
    } else if (D_80087200->buttonsRepeat & 0x400) {
        D_88234970->y++;
        if (D_88234970->y >= 5) {
            D_88234970->y = 0;
        }
    }
    if (D_80087200->buttonsRepeat & 0x200) {
        D_88234970->x--;
        if (D_88234970->x < 0) {
            D_88234970->x = 5;
        }
    } else if (D_80087200->buttonsRepeat & 0x100) {
        D_88234970->x++;
        if (D_88234970->x >= 6) {
            D_88234970->x = 0;
        }
    }
    // FAKE: these are the same x/y reads as the Grid fields above; written as byte
    // offsets because only this form makes IDO load start[] before the grid fields
    // in each compare (t3=start[0], t4=grid->x, t5=start[1], t6=grid->y). The typed
    // `D_88234970->x/y` form scores 60.
    if (start[0] != D_88234970->x || start[1] != D_88234970->y) {
        Audio_PlayCue(0x46);
    }
}


#define SCALE_ROUND(k, v, d) ((k) * (v) / (d) + (((v) * (k) / (d) > 0.0f) ? 0.5f : -0.5f))
#define RAND_OFFSET(k) ((f32)(k) * Display_GetRefreshRate() / 60.0f + ((Display_GetRefreshRate() * (f32)(k) / 60.0f > 0.0f) ? 0.5f : -0.5f))



extern void func_88002BA0(u8, u8, u8);
extern void func_88002C2C(u8, u8, u8);
extern void func_88002EC0(s16, s16, u16, u16, u8);
extern s32 TextureFont_Begin(s32, s32);
extern void TextureFont_SetSpacing(s32);
extern s32 Texture_LoadMultiBlock(u8 *, s32, s32);
extern s32 Texture_LoadBlock(u8 *);
extern s32 Texture_GetWidth(u8 *);
extern void TextureFont_Printf(s32 x, s32 y, s32 alignment, const char *format, ...);
extern void Icon_Draw(s32, s32, void *, s32, s32);
extern void func_880002F4(void *, s16);
extern s16 Envelope_Advance(void *);
extern void func_88000308(u8 *, s16);
extern s32 func_880007B0(u8 *);
extern void func_88000488(s32 *, s32);
extern s32 Font_DrawString(u8 *, s32, s32, const char *, s32);
extern s32 func_80064474(u8, u16);
// PORT: Text_GetString is declared in port_types.h
extern void func_880009A8(s32, s16, s16, s16, s16, s16, s16);
#define G8(p, off) (*(u8 *)((u8 *)(p) + (off)))
#define GP(p, off) (*(u8 **)((u8 *)(p) + (off)))
#define GH(p, off) (*(s16 *)((u8 *)(p) + (off)))
#define GW(p, off) (*(s32 *)((u8 *)(p) + (off)))
#define GRID ((u8 *)D_88234970) // scalars only; pointers are named fields

void func_8822EDA8(void) {
    u8 **ent;
    u32 o;
    u8 *buf;
    u32 l;
    u8 g;
    u8 col[3];
    s32 j;
    u32 idx;
    s16 x;
    s16 y;

    gSPDisplayList(D_800D0510++, D_80094DE0);
    gDPSetFillColor(D_800D0510++, 0x09A909A9);
    for (l = 0, y = 0x73; l < 5; l++, y += 0x42) {
        for (j = 0, x = 0x3B, idx = l * 6; j < 6U; j++, x += 0x57, idx++) {
            if (G8(GRID, 0x1C) == idx + (G8(GRID, 0x1C) - G8(GRID, 0x1C))) { // FAKE: the (x - x) term folds to 0; it makes uopt keep the load as the first bne operand
                gDPPipeSync(D_800D0510++);
                gDPSetFillColor(D_800D0510++, 0x39CF39CF);
            }
            gDPFillRectangle(D_800D0510++, x, y, x + 0x55, y + 0x40);
        }
    }
    gDPPipeSync(D_800D0510++);
    gDPSetFillColor(D_800D0510++, 0x7D3F7D3F);
    for (j = 0, x = 0x91; j < 5; j++, x += 0x57) {
        gDPFillRectangle(D_800D0510++, x, 0x73, x, 0x1BB);
    }
    for (o = 0, y = 0xB4; o < 4; o++, y += 0x42) {
        gDPFillRectangle(D_800D0510++, 0x3B, y, 0x243, y);
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    func_88002BA0(0xFF, 0xFF, 0xFF);
    TextureFont_Begin(0xEF, 0);
    TextureFont_SetSpacing(1);
    Texture_LoadMultiBlock(D_88234970->images[1], 0x100, 1);
    Texture_LoadMultiBlock(D_88234970->images[2], 0x180, 2);

    o = 0;
    ent = (u8 **)D_88234970->box->entries;
    for (y = 0x91; o < 5; o++, y += 0x42) {
        for (j = 0, x = 0x49, idx = o * 6; j < 6U; j++, x += 0x57, idx++, ent++) {
            if (D_88234970->box->count == idx + (D_88234970->box->count - D_88234970->box->count)) { // FAKE: see above
                o = 5;
                break;
            }
            if (!(G8(*ent, 0x26) & 1)) {
                GfxRect_DrawTexturedTile(x - 9, y, GH(D_88234970->images[1], 0), GH(D_88234970->images[1], 2), 0, 0, 0x400, 0x400, 0, 1);
                if (G8(*ent, 8) == 0xFC) {
                    for (l = 0; l < 2; l++) {
                        GfxRect_DrawTexturedTile(x + l * 9, y, GH(D_88234970->images[2], 0), GH(D_88234970->images[2], 2), 0, 0, 0x400, 0x400, 0, 2);
                    }
                } else {
                    TextureFont_Printf(x, y, 0, "%d", G8(*ent, 0x25));
                }
            }
        }
    }
    buf = D_88234970->iconBuffer;
    for (o = 0, y = 0x77; o < 5; o++, y += 0x42) {
        for (j = 0, x = 0x64, idx = o * 6; j < 6; j++, x += 0x57, idx++, buf += 0xC80) {
            if (D_88234970->box->count == idx + (D_88234970->box->count - D_88234970->box->count)) { // FAKE: see above
                o = 5;
                break;
            }
            Icon_Draw(x, y, buf, 0, 0);
        }
    }
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xAA, 0x00, 0xFF);
    Texture_LoadBlock(D_88234970->images[0]);
    o = 0;
    ent = (u8 **)D_88234970->box->entries;
    for (y = 0x7D; o < 5; o++, y += 0x42) {
        for (j = 0, x = 0x52, idx = o * 6; j < 6; j++, x += 0x57, idx++, ent++) {
            if (D_88234970->box->count == idx + (D_88234970->box->count - D_88234970->box->count)) { // FAKE: see above
                o = 5;
                break;
            }
            if (!(G8(*ent, 0x26) & 1) && G8(*ent, 9) != 0) {
                GfxRect_DrawTextured(x, y, GH(D_88234970->images[0], 0), GH(D_88234970->images[0], 2), 0, 0, 0x400, 0x400, 0);
            }
        }
    }
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 0xDC, 0xDC, 0xB4, 0xFF);
    Texture_LoadMultiBlock(D_8800ECC8, 0x180, 2);
    func_88002EC0(0x38, 0x70, 0x20F, 0x14F, 3);
    func_88002C2C(0xDC, 0xDC, 0xB4);
    Texture_LoadBlock(D_8800ECC4);
    GfxRect_DrawTextured(0x38, 0x4E, 0x20F, 0x22, 0, 0, SCALE_ROUND(1024.0f, Texture_GetWidth(D_8800ECC4), 527.0f), 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    GW(GRID, 0x2C) = 0;
    if (D_88234970->node->window.updateEnabled == 0) {
        func_880002F4(GRID + 0x1E, (s16)((s32)RAND_OFFSET(5) + (s32)RAND_OFFSET(8) + (s32)RAND_OFFSET(30)));
    }
    func_88000308(col, (s16)Envelope_Advance(GRID + 0x1E));
    {
        Gfx *g = D_800D0510++;
        g->words.w0 = 0xFA000000;
        g->words.w1 = _SHIFTL(col[1], 16, 8) | _SHIFTL(col[2], 8, 8) | _SHIFTL(col[0], 24, 8) | _SHIFTL(0xFF, 0, 8);
    }
    Font_SetActive(4, 1);
    o = 0;
    ent = (u8 **)D_88234970->box->entries;
    for (y = 0xA0; o < 5; o++, y += 0x42) {
        for (j = 0, x = 0x40, idx = o * 6; j < 6; j++, x += 0x57, idx++, ent++) {
            if (D_88234970->box->count == idx + (D_88234970->box->count - D_88234970->box->count)) { // FAKE: see above
                o = 5;
                break;
            }
            if (func_880007B0(*ent + 8) == 0) {
                func_88000488((s32 *)(GRID + 0x2C), 1);
            }
            Font_DrawString(D_8800687C, x, y, (const char *)(*ent + 0x3C), 1);
            func_88000488((s32 *)(GRID + 0x2C), 0);
            if (!(G8(*ent, 0x26) & 1) && G8(*ent, 8) != 0xFC) {
                l = func_80064474(G8(*ent, 8), *(u16 *)(*ent + 0x1E));
                g = l;
                if (l != 0) {
                    Font_DrawString(D_8800687C, x + 1, y - 0x23, Text_GetString(0x26, g - 1), 1);
                }
            }
        }
    }
    Font_SetActive(0x10, 1);
    Font_DrawAlignedText(0x13F, 0x53, 1, D_8823466C[D_88234970->box->group->index][D_88234970->box->index]);
    Font_EndDraw();
    func_880009A8(D_88234970->node->window.updateEnabled, GH(GRID, 4) * 87 + 0x3B, GH(GRID, 6) * 66 + 0x73, 0x56, 0x41, 0, 0);
}



void func_8822FA0C(void) {
    func_8000612C();
    D_880068B8 = 0;
}

extern void func_88001900();


void func_8822FA30(void) {
    func_88001900();
    D_880068B4 = 1;
}

/* mkdraft:func_8822FA58 begin */


extern u8 *Icon_LoadForPokemon(u8 *destination, s32 id, u8 *mon);
extern void func_88000288(void *arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5, u8 arg6, u8 arg7);

#define RAND_OFFSET(k) ((f32)(k) * Display_GetRefreshRate() / 60.0f + ((Display_GetRefreshRate() * (f32)(k) / 60.0f > 0.0f) ? 0.5f : -0.5f))


void func_8822FA58(void *arg0) {
    u32 i;
    u8 **src;
    u8 *node;

    src = (u8 **)((Box *)arg0)->entries;
    node = (u8 *)&D_8800ED50[func_88004804(0, 3, 0x33, 0x49, 0, 2, 0xDC, 0xDC, 0xB4, &func_8822EB78, &func_8822EDA8, (s32 *)func_8822FA0C, (s32 *)func_8822FA30, 0, 0)];
    D_88234970->node = (LabWindowNode *)node;
    D_88234970->node->window.targetWidth = 0x21C;
    D_88234970->node->window.targetHeight = 0x17E;
    D_88234970->box = arg0;
    D_88234970->y = 0;
    D_88234970->x = D_88234970->y;
    node = D_88234970->iconBuffer;
    for (i = 0; i < *(u8 *)((u8 *)arg0 + 0x15); i++) {
        u8 *obj = *src;
        Icon_LoadForPokemon(node, obj[8], obj + 8);
        node += 0xC80;
        src++;
    }
    func_88000288((u8 *)D_88234970 + 0x1E, (s16)((s32)RAND_OFFSET(5) + (s32)RAND_OFFSET(8) + (s32)RAND_OFFSET(30)), 0xFF, 0, (s32)RAND_OFFSET(5), (s32)RAND_OFFSET(8), (s32)RAND_OFFSET(30), (s32)RAND_OFFSET(8));
    D_880068B4 = 0;
}
/* mkdraft:func_8822FA58 end */

extern void Input_SetRepeatController(void *); // PORT: a pointer

void func_8822FF80(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

extern void func_88211168(s32 arg0, s8 *arg1);// PORT: as defined in game/src/fragments/lab_pc/fragment31_183700.c
void func_8822FFA8(void) {
    if (D_88234980->confirmed != 0) {
        func_88001900();
    } else {
        func_88211168(1 - D_88234980->body.text.selected, 0);
    }
    D_880068B4 = 1;
    Util_Free((void *) D_88234980);
}

extern void func_88004990(u8 arg0, s32 arg1);
void func_88230010(void) {
    func_88004990(D_88234980->window->id, 0);
    D_880068B8 = 1;
}

void func_88230048(void) {
    LabPCTextList *menu = &D_88234980->body.text; // PORT: named fields (were N64 offsets)

    if (D_80087200->buttonsPressed & 0x4000) {
        Audio_PlayCue(72);
        func_88230010();
        D_88234980->confirmed = 1;
        D_88234724 = 0;
        return;
    }
    if (D_80087200->buttonsPressed & 0x8000) {
        Audio_PlayCue(93);
        func_88230010();
        D_88234980->confirmed = 0;
        return;
    }
    func_88002720(&menu->selected, menu->count, &menu->mask);
}

extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c
void func_882300E4(void) {
    func_8821D930((u8 *)&D_88234980->body);
}

/* mkdraft:func_8823010C begin */
// PORT: Text_GetString is declared in port_types.h


extern void *Text_GetString(s32, s32);
// PORT: func_88002AA8 is declared in fragment30_globals.h


void func_8823010C(u8 *heading) {
    s32 i;

    D_88234980 = Util_Malloc(sizeof(LabPcConfirmDialog)); // PORT: host layout (was 0x60 with N64 offsets)
    for (i = 0; i != 2; i++) {
        D_88234980->choices[i] = Text_GetString(0x22, i + 0x13);
    }
    func_88002AA8(&D_88234980->body.text, 0, D_88234980->choices, 2U, 8, 1, 6, 0, 0, 0, 0, 0, 0, D_88006020);
    D_88234980->body.heading[0] = heading;
    D_88234980->body.align = 0;
    D_88234980->body.font = 4;
    D_88234980->body.spacingX = 1;
    D_88234980->body.spacingY = 4;
    D_88234980->window = &D_8800ED50[func_88004804(&D_88234980->body, 2, 0x140, 0xF0, 4, 1, 0xDC, 0xDC, 0xB4,
                                                   func_88230048, func_882300E4, func_8822FF80, func_8822FFA8, 0, 0)];
    D_880068B4 = 0;
    D_88234724 = 1;
}
/* mkdraft:func_8823010C end */
