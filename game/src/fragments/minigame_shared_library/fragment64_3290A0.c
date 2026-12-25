#include "global.h"
#include "72C30.h" // PORT: MinigameSession
#include "4EE50.h" // PORT: UiNode
#include "fragment64_shared.h"
#include "fragment64.h"
#include "3280.h"
#include "3A00.h"
#include "44E70.h"
#include "47580.h"
#include "4CC20.h"
#include "4EE50.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 Display_GetRefreshRate(void);
// PORT: Text_GetString is declared in port_types.h



/* mkdraft:func_87F06430 begin */

// Writes a three-component vector to arg0; callers copy the components in order into
// consecutive f64 fields of a position. x varies with the row index arg1, y is constant
// and z is zero. Both x and y are scaled by the sine/cosine ratio (a tangent) at table
// element 113, byte offset 0x1C4.

void func_87F06430(f32 *arg0, s32 arg1) {
    arg0[0] = D_80087E50[113] / D_80088E50[113] * 1000.0f * 1.3333334f * (2.0f * ((46.5f + (f32) arg1 * 39.0f) / 320.0f) - 1.0f);
    arg0[1] = D_80087E50[113] / D_80088E50[113] * 1000.0f * 0.45416665f;
    arg0[2] = 0.0f;
}
/* mkdraft:func_87F06430 end */

s32 func_87F064DC(s32 arg0, s32 arg1) {
    return 1;
}

s32 func_87F064EC(s32 arg0) {
    s32 result;

    switch (arg0) {
        case 97: result = 0; break;
        case 110: result = 10; break;
        case 106: result = 5; break;
        case 108: result = 8; break;
        case 103: result = 7; break;
        case 105: result = 11; break;
        case 100: result = 6; break;
        case 111: result = 9; break;
        case 107: result = 2; break;
        case 109: result = 1; break;
        case 153: result = 4; break;
        case 154: result = 3; break;
        default: result = 0; break;
    }
    return result;
}

s32 func_87F065B4(s32 move, s32 base, u8 *item) {
    s32 offset;

    switch (move) {
    case 97:
        offset = 0;
        break;
    case 110:
        offset = 4;
        break;
    case 106:
        switch (*item) {
        case 0xAC:
            offset = 0x8;
            break;
        case 0x19:
            offset = 0xC;
            break;
        }
        break;
    case 108:
        switch (*item) {
        case 0xAF:
            offset = 0x10;
            break;
        case 0x8A:
            offset = 0x14;
            break;
        }
        break;
    case 103:
        switch (*item) {
        case 0xAD:
            offset = 0x18;
            break;
        case 0xAE:
            offset = 0x1C;
            break;
        }
        break;
    case 105:
        offset = 0x20;
        break;
    case 100:
        offset = 0x24;
        break;
    case 111:
        offset = 0x28;
        break;
    case 107:
        switch (*item) {
        case 0x7F:
            offset = 0x2C;
            break;
        case 0x7B:
            offset = 0x30;
            break;
        case 0xD4:
            offset = 0x34;
            break;
        }
        break;
    case 109:
        offset = 0x38;
        break;
    case 0x99:
        offset = 0x3C;
        break;
    case 0x9A:
        offset = 0x40;
        break;
    default:
        offset = 0;
        break;
    }
    return offset + base;
}

/* mkdraft:func_87F06734 begin */
// Fills each player row's mon name: the Game Boy nickname, or a generated name from text file 0x44 for a default mon.
// PORT: typed (MinigameInstructions, MinigameSession.mons; read the N64 pointer table at its offsets).
void func_87F06734(s32 a0, MinigameInstructions *out, MinigameSession *session) {
    s32 i;

    for (i = 0; i != 4; i++) {
        u8 *entry = MG_SESSION_MON(session, i, func_87F064EC(a0));

        if (*(s8 *)entry == 0) {
            out->names[i] = Text_GetString(0x44, func_87F065B4(a0, i, entry + 4));
            out->fromGameBoy[i] = 0;
        } else {
            out->names[i] = (const char *)(entry + 0x38);
            out->fromGameBoy[i] = 1;
        }
    }
}
/* mkdraft:func_87F06734 end */

// FAKE: this aggregate preserves the packed color's stack home in
// func_87F06D24; a plain u32 keeps that caller's color in a register.

extern void UiTree_GetDrawOrigin(s16 *);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h

// Draws an image node in environment colour `color` (0xRRGGBBAA). PORT: typed (UiImageNode; the colour by value, its
// bytes were read in big-endian order).
void func_87F06804(u8 *node, struct unk_func_87F06804 color) {
    s32 x;
    s16 origin[2];
    s32 y;
    void *texture; // PORT: a pointer (was 32-bit)

    UiTree_GetDrawOrigin(origin);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetCombine(D_800D0510++, 0x50D2A1, 0xFFA7FFFF);
    gDPSetColor(D_800D0510++, G_SETENVCOLOR, color.unk_0);
    texture = ResourceManager_GetTexture(((UiImageNode *)node)->archive, ((UiImageNode *)node)->entry);
    x = ((UiNode *)node)->x + origin[0];
    y = ((UiNode *)node)->y + origin[1];
    Texture_Draw(x, y, texture, 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

void func_87F0691C(s32 kind, u8 *node) {
    s32 value;
    struct unk_func_87F06804 color;
    f32 scale;
    f32 wave;

    switch (kind) {
        case 0:
            ((UiNode *)node)->status &= ~2;
            break;
        case 1:
            // FAKE: repeating the phase expression preserves the retail FP
            // register allocation; a cached phase changes the rounding registers.
            if ((((f32)(D_87F15B88->frames % 360) * 5.0f) * 182.0416718f) >= 0.0f) {
                value = (s32)((((f32)(D_87F15B88->frames % 360) * 5.0f) * 182.0416718f) + 0.5f);
            } else {
                value = (s32)((((f32)(D_87F15B88->frames % 360) * 5.0f) * 182.0416718f) - 0.5f);
            }
            wave = (D_80087E50[(u16)value >> 4] + 1.0f) * 0.5f;
            scale = 455.0f * wave;
            if (scale >= 100.0f) {
                value = (s32)((scale - 100.0f) + 0.5f);
            } else {
                value = (s32)((scale - 100.0f) - 0.5f);
            }
            if (value < 0) {
                value = 0;
            }
            if (value >= 256) {
                value = 255;
            }
            color.unk_0 = 0xFFE60000 | value;
            func_87F06804(node, color);
            break;
    }
}

void func_87F06AA8(s32 kind, u8 *node) {
    s32 value;
    union {
        struct unk_func_87F06804 packed;
        struct { u8 r, g, b, a; } channels;
    } color;
    f32 scale;
    f32 wave;

    switch (kind) {
        case 0:
            ((UiNode *)node)->status &= ~2;
            break;
        case 1:
            // FAKE: the repeated phase expressions preserve the retail FP
            // register allocation, as in func_87F0691C.
            if ((s32)(intptr_t)((UiNode *)node)->userData == 0) {
                if ((((f32)(D_87F15B88->frames % 360) * 5.0f) * 182.0416718f) >= 0.0f) {
                    value = (s32)((((f32)(D_87F15B88->frames % 360) * 5.0f) * 182.0416718f) + 0.5f);
                } else {
                    value = (s32)((((f32)(D_87F15B88->frames % 360) * 5.0f) * 182.0416718f) - 0.5f);
                }
                wave = (D_80087E50[(u16)value >> 4] + 1.0f) * 0.5f;
                color.packed.unk_0 = 0xFFE600FF;
            } else {
                if ((((f32)(D_87F15B88->frames % 360) * 5.0f) * 182.0416718f) >= 0.0f) {
                    value = (s32)((((f32)(D_87F15B88->frames % 360) * 5.0f) * 182.0416718f) + 0.5f);
                } else {
                    value = (s32)((((f32)(D_87F15B88->frames % 360) * 5.0f) * 182.0416718f) - 0.5f);
                }
                wave = (1.0f - D_80087E50[(u16)value >> 4]) * 0.5f;
                color.packed.unk_0 = 0x8CDCFFFF;
            }
            scale = 455.0f * wave;
            if (scale >= 100.0f) {
                value = (s32)((scale - 100.0f) + 0.5f);
            } else {
                value = (s32)((scale - 100.0f) - 0.5f);
            }
            if (value < 0) {
                value = 0;
            }
            if (value >= 256) {
                value = 255;
            }
            color.packed.unk_0 = (color.packed.unk_0 & ~0xFF) | value; // PORT: alpha by value (was the 4th byte)
            func_87F06804(node, color.packed);
            break;
    }
}

/* mkdraft:func_87F06D24 begin */

// The literals 182.0416718f and 455.0f land at .rodata +0x94/+0x98, the slots the
// replaced pragma filled with D_87F115D4 and D_87F115D8.
//@asm/us/nonmatchings/fragments/64/fragment64_3290A0/func_87F06D24.s

void func_87F06D24(s32 kind, u8 *node) {
    // FAKE: unused; it shifts the other locals so the frame stays 0x38
    // (diff score 2 without it).
    u32 color;
    struct unk_func_87F06804 s;
    s32 value;
    s32 limit;
    f32 scale;
    f32 tmp;

    switch (kind) {
        case 0:
            ((UiNode *)node)->status &= ~2;
            return;
        case 1:
            limit = 360;
            value = (D_87F15B88->frames - ((s32)(intptr_t)((UiNode *)node)->userData * 4)) % limit;
            // FAKE: the product is written out in all three places; naming it in a
            // temporary adds a mov.s (diff score 3 with a named temporary).
            if (((((f32) value) * 10.0f) * 182.0416718f) >= 0.0f) {
                value = (s32) (((((f32) value) * 10.0f) * 182.0416718f) + 0.5f);
            } else {
                value = (s32) (((((f32) value) * 10.0f) * 182.0416718f) - 0.5f);
            }
            tmp = (D_80087E50[((u16) value) >> 4] + 1.0f) * 0.5f;
            scale = 455.0f * tmp;
            if (scale >= 100.0f) {
                value = (s32) ((scale - 100.0f) + 0.5f);
            } else {
                value = (s32) ((scale - 100.0f) - 0.5f);
            }
            if (value < 0) {
                value = 0;
            }
            if (value >= 256) {
                value = 255;
            }
            s.unk_0 = 0xFFE60000 | value;
            func_87F06804(node, s);
            break;
    }
}
/* mkdraft:func_87F06D24 end */



extern void Save_EnsureBankLoaded(s32);

extern void func_8005493C(u16 *);


extern void func_8004C4B0(s32);

extern void *UiScript_Load(s32);

// PORT: main_pool_get_available is declared in main_pool.h

// PORT: MainPool_AllocState is declared in main_pool.h

extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c

extern void GeoNode_CreateContainer(void *, void *); // PORT: void * where the definition takes a pointer

// PORT: UiScript_Build is declared in 4EE50.h

// PORT: MainPool_FinalizeAllocation is declared in main_pool.h

extern void UiScript_LoadResources(u8* cursor, s32* errors);// PORT: as defined in game/src/4CC20.c


extern void func_87F0A6C8(TreeNode_80050428 *arg0, s32 arg1, u32 *arg2, u32 *arg3);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32D260.c

extern void func_87F0A988(TreeNode_80050428 *arg0, s32 arg1, s32 arg2, s32 arg3, u32 *arg4, u32 *arg5);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32D260.c

extern void func_87F0AA80(TreeNode_80050428 *arg0, s32 arg1, void *arg2); // PORT: as defined in fragment64_32D260.c (arg0 was s32, which truncated the tree)

extern void *func_87F0AB08(TreeNode_80050428 *arg0, s32 arg1, void (*arg2)(s32, u8 *), void *arg3);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32D260.c

extern void func_87F0A688(TreeNode_80050428 *arg0, s32 arg1, s32 arg2);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32D260.c

// Builds the instructions screen of mini-game arg0 (its id: 97 Pichu's Power Plant, ...) into arg1 for session arg2.
// PORT: typed (MinigameInstructions; were N64 offsets, with the pool and node pointers truncated to s32).
void func_87F06EAC(s32 arg0, MinigameInstructions *arg1, MinigameSession *arg2) {
u16 sp48[4];
void *state;
u32 color1;
u32 color2;
u32 *colors2;
u32 *colors3;
Save_EnsureBankLoaded(3);
func_8005493C(sp48);
D_87F15B88 = arg1;
arg1->frames = 0;
func_87F0E390(&arg1->input, (u8 *)arg2);
func_8004C4B0(68);
arg1->archive = UiScript_Load(arg0);
if (arg1->archive != NULL) {
state = MainPool_AllocState(main_pool_get_available(), 0);
arg1->geo = process_geo_layout(state, D_87F10D00);
GeoNode_CreateContainer(0, D_87F15B70);
arg1->tree = UiScript_Build(state, arg1->archive);
MainPool_FinalizeAllocation(state);
UiScript_LoadResources(arg1->archive, (s32 *)&arg1->status);
ResourceManager_LoadTextureFile(427);
ResourceManager_LoadTextureFile(428);
arg1->status |= 3;
switch (arg0) {
case 97: colors2 = D_87F10D6C; break;
case 110: colors2 = D_87F10D74; break;
case 106: colors2 = D_87F10D7C; break;
case 108: colors2 = D_87F10D84; break;
case 103: colors2 = D_87F10D8C; break;
case 105: colors2 = D_87F10D94; break;
case 100: colors2 = D_87F10D9C; break;
case 111: colors2 = D_87F10DA4; break;
case 107: colors2 = D_87F10DAC; break;
case 109: colors2 = D_87F10DB4; break;
case 153: colors2 = D_87F10DBC; break;
case 154: colors2 = D_87F10DC4; break;
default: colors2 = D_87F10D6C; break;
}
func_87F0A6C8((TreeNode_80050428 *)arg1->tree, 0x544C3143, colors2, colors2+1);
color1 = 0x2F2FC3FF;
color2 = 0x000000FF;
func_87F0A6C8((TreeNode_80050428 *)arg1->tree, 0x504D3143, &color1, &color2);
color1 = 0x2D7908FF;
func_87F0A6C8((TreeNode_80050428 *)arg1->tree, 0x504D3243, &color1, &color2);
color1 = 0xD11C1CFF;
func_87F0A6C8((TreeNode_80050428 *)arg1->tree, 0x504D3343, &color1, &color2);
color1 = 0xDD8200FF;
func_87F0A6C8((TreeNode_80050428 *)arg1->tree, 0x504D3443, &color1, &color2);
switch (arg0) {
case 97: colors2 = D_87F10DCC;
colors3 = D_87F10E2C; break;
case 110: colors2 = D_87F10DD4;
colors3 = D_87F10E34; break;
case 106: colors2 = D_87F10DDC;
colors3 = D_87F10E34; break;
case 108: colors2 = D_87F10DE4;
colors3 = D_87F10E2C; break;
case 103: colors2 = D_87F10DEC;
colors3 = D_87F10E34; break;
case 105: colors2 = D_87F10DF4;
colors3 = D_87F10E34; break;
case 100: colors2 = D_87F10DFC;
colors3 = D_87F10E34; break;
case 111: colors2 = D_87F10E04;
colors3 = D_87F10E2C; break;
case 107: colors2 = D_87F10E0C;
colors3 = D_87F10E34; break;
case 109: colors2 = D_87F10E14;
colors3 = D_87F10E2C; break;
case 153: colors2 = D_87F10E1C;
colors3 = D_87F10E2C; break;
case 154: colors2 = D_87F10E24;
colors3 = D_87F10E34; break;
default: colors2 = D_87F10DCC;
colors3 = D_87F10E2C; break;
}
func_87F0A988((TreeNode_80050428 *)arg1->tree, 1, 0x57443141, 0x57443142, colors2, colors2+1);
func_87F0A988((TreeNode_80050428 *)arg1->tree, 1, 0x57443241, 0x57443242, colors3, colors3+1);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x535F4D31, &D_87F10F98);

switch (arg0) {
case 97:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D31, &D_87F10E98);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x545F4D31, &D_87F10FC0);
break;
case 110:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x4C5F4D31, &D_87F11164);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x525F4D31, &D_87F11180);
break;
case 106:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D33, &D_87F10F30);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x425F4D31, &D_87F10F84);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x4A5F4D32, &D_87F11148);
break;
case 108:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x545F4D33, &D_87F11010);
break;
case 103:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D35, &D_87F10E98);
break;
case 105:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D32, &D_87F10EB0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x45565031, func_87F06AA8, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x45565032, func_87F06AA8, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x45565033, func_87F06AA8, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x45565034, func_87F06AA8, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x45565035, func_87F06AA8, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x45565036, func_87F06AA8, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x45565037, func_87F06AA8, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x45565038, func_87F06AA8, 1);
break;
case 100:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D34, &D_87F10EC4);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x4A5F4D33, &D_87F11100);
break;
case 111:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x545F4D34, &D_87F10FE8);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x44425031, func_87F0691C, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x44425032, func_87F0691C, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x44425033, func_87F0691C, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x44425034, func_87F0691C, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x44425035, func_87F0691C, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x44425036, func_87F0691C, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x44425037, func_87F0691C, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x44425038, func_87F0691C, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x44425039, func_87F0691C, 0);
if (sp48[0] & 1) func_87F0A688((TreeNode_80050428 *)arg1->tree, 0x4742415F, 0);
if (sp48[0] & 2) func_87F0A688((TreeNode_80050428 *)arg1->tree, 0x43554245, 4);
break;
case 107:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D32, &D_87F10EB0);
break;
case 109:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D32, &D_87F10EB0);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x545F4D32, &D_87F11070);
break;
case 153:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D32, &D_87F10EB0);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x545F4D31, &D_87F10FC0);
break;
case 154:
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D33, &D_87F10EDC);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x4A5F4D31, &D_87F110B8);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x4f545031, func_87F06D24, 0);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x4f545032, func_87F06D24, 1);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x4f545033, func_87F06D24, 2);
func_87F0AB08((TreeNode_80050428 *)arg1->tree, 0x4f545034, func_87F06D24, 3);
break;
default: func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x415F4D31, &D_87F10E50);
func_87F0AA80((TreeNode_80050428 *)arg1->tree, 0x545F4D31, &D_87F10FC0);
break;
}
arg1->humanPorts = arg2->unk_2182;
func_87F06734(arg0, arg1, arg2);
}
}
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...);// PORT: as defined in game/src/47580.c


// Draws the player rows: the colour bars, the badges (1P-4P or COM, texture 0x1AB) and the names.
// PORT: typed (MinigameInstructions).
void func_87F0785C(MinigameInstructions *arg0) {
    f32 alpha;
    f32 value;
    s32 angle;
    s32 i;
    s16 *tex;
    s32 y;

    value = (f32) (arg0->frames % 360U) * 5.0f * 182.0416718f;
    if (value >= 0.0f) {
        angle = (s32) (value + 0.5f);
    } else {
        angle = (s32) (value - 0.5f);
    }
    value = D_80087E50[(u16) angle >> 4] + 0.5f;

    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetCombine(D_800D0510++, 0xFC30FE61, 0x55FEF379);
    gDPSetEnvColor(D_800D0510++, 0, 0, 0, 0xFF);
    Texture_LoadBlock((void *) ResourceManager_GetTexture(0x1AB, 0));
    gDPSetPrimColor(D_800D0510++, 0, 0, 0x2F, 0x2F, 0xC3, 0xFF);
    GfxRect_DrawTextured(0xBB, 0x27, 0x62, 0xC, 0, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured(0x11D, 0x27, 8, 0xC, 0xE0, 0, -0x400, 0x400, 0);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0x2D, 0x79, 0x08, 0xFF);
    GfxRect_DrawTextured(0xBB, 0x35, 0x62, 0xC, 0, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured(0x11D, 0x35, 8, 0xC, 0xE0, 0, -0x400, 0x400, 0);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0xD1, 0x1C, 0x1C, 0xFF);
    GfxRect_DrawTextured(0xBB, 0x43, 0x62, 0xC, 0, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured(0x11D, 0x43, 8, 0xC, 0xE0, 0, -0x400, 0x400, 0);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0xDD, 0x82, 0x00, 0xFF);
    GfxRect_DrawTextured(0xBB, 0x51, 0x62, 0xC, 0, 0, 0x400, 0x400, 0);
    GfxRect_DrawTextured(0x11D, 0x51, 8, 0xC, 0xE0, 0, -0x400, 0x400, 0);
    gDPPipeSync(D_800D0510++);
    gDPSetCombine(D_800D0510++, 0xFCFFD3FF, 0xFFA4FE7F);

    alpha = value * 255.0f;
    if (alpha < 0.0f) {
        alpha = 0.0f;
    }
    if (alpha > 255.0f) {
        alpha = 255.0f;
    }
    gDPSetEnvColor(D_800D0510++, 0, 0, 0, (u32) alpha);
    tex = (s16 *) ResourceManager_GetTexture(0x1AC, 0);
    Texture_LoadBlock(tex);
    for (i = 0; i < 4; i++) {
        if (arg0->fromGameBoy[i] != 0) {
            GfxRect_DrawTextured(0xC0, (s16) (i * 0xE + 0x28), tex[0], tex[1], 0, 0, 0x400, 0x400, 0);
        }
    }

    gDPPipeSync(D_800D0510++);
    gDPSetCombine(D_800D0510++, 0xFCFFD3FF, 0xFFA4FE7F);
    alpha = (1.0f - value) * 255.0f;
    if (alpha < 0.0f) {
        alpha = 0.0f;
    }
    if (alpha > 255.0f) {
        alpha = 255.0f;
    }
    for (i = 0, y = 0x29; i < 4; i++) {
        if (arg0->fromGameBoy[i] != 0) {
            gDPSetEnvColor(D_800D0510++, 0, 0, 0, (u32) alpha);
        } else {
            gDPSetEnvColor(D_800D0510++, 0, 0, 0, 0xFF);
        }
        if (arg0->humanPorts & (1 << i)) {
            tex = (s16 *) ResourceManager_GetTexture(0x1AB, i + 2);
        } else {
            tex = (s16 *) ResourceManager_GetTexture(0x1AB, 1);
        }
        Texture_LoadBlock(tex);
        GfxRect_DrawTextured(0xBD, (s16) y, tex[0], tex[1], 0, 0, 0x400, 0x400, 0);
        y += 0xE;
    }

    Font_ResetDrawState();
    Font_SetActive(1, 0);
    for (i = 0; i < 4; i++) {
        if (arg0->names[i] != NULL) {
            y = i * 0xE + 0x28;
            Font_SetEnvColor(0, 0, 0, 0xAA);
            Font_PrintfAligned(0xF9, y, 1, arg0->names[i]);
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
            Font_PrintfAligned(0xF8, y, 1, arg0->names[i]);
        }
    }
    Font_EndDraw();
}

/* mkdraft:func_87F07FE8 begin */
extern void GfxImage_ClearDepthRectangle(void **, s32, s32, s32, s32);
extern void UiTree_Draw(u8 *arg0);// PORT: as defined in game/src/4F800.c
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c


void func_87F07FE8(MinigameInstructions *arg0) { // PORT: typed (were N64 offsets)
    D_87F15B88 = arg0;
    D_87F15B88->frames++;
    GfxImage_ClearDepthRectangle((void **)&D_800D0510, 0, 0, 0x140, 0xF0);
    UiTree_Draw(arg0->tree);
    gSPDisplayList(D_800D0510++, D_80094DE0);
    gDPPipeSync(D_800D0510++);
    gDPSetFillColor(D_800D0510++, 0x00010001);
    gDPFillRectangle(D_800D0510++, 21, 15, 298, 15);
    gDPFillRectangle(D_800D0510++, 21, 222, 298, 222);
    gDPFillRectangle(D_800D0510++, 21, 15, 21, 222);
    gDPFillRectangle(D_800D0510++, 298, 15, 298, 222);
    gDPPipeSync(D_800D0510++);
    gDPSetFillColor(D_800D0510++, 0x9CE79CE7);
    // The two top-border fills share one source line. IDO's as1 breaks scheduling
    // ties by .loc line: on separate lines the shared 0xF64A4374 lui (also stored
    // by the 297,16 rectangle below) is emitted before the 0x58374 lui; one line
    // reproduces retail's order.
    gDPFillRectangle(D_800D0510++, 22, 16, 297, 16); gDPFillRectangle(D_800D0510++, 22, 221, 297, 221);
    gDPFillRectangle(D_800D0510++, 22, 16, 22, 221);
    gDPFillRectangle(D_800D0510++, 297, 16, 297, 221);
    Geo_RenderRootNode(arg0->geo);
    func_87F0785C(arg0);
}
/* mkdraft:func_87F07FE8 end */

s32 func_87F08208(MinigameInstructions *arg0) { // PORT: typed (were N64 offsets)
    s32 result = 0;
    u32 flags;

    flags = func_87F0E610(&arg0->input, Display_GetRefreshRate() * 2);
    if (flags & 0x1000) {
        result = 1;
    } else if ((arg0->input.session[0x2180] == 0) &&
               (u16)(flags & 0x4000)) { // FAKE: u16 cast of the masked flags; diff score 10 without it.
        result = 2;
    }
    return result;
}
