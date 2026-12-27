#include "global.h"
#include "fragment44.h"
#include "47580.h"
#include "4CC20.h"
#include "4F800.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: func_8AC01354 is declared in fragment43.h
void func_8AF00130(s32);



// Not referenced by code or data (debug format strings); they open this file's .rodata.
const char D_8AF29940[] = "MBLKID_ItemName cf = %d\n";
const char D_8AF2995C[] = "MBLKID_ItemNameOld cf = %d\n";
const char D_8AF29978[] = "MBLKID_ItemExp cf = %d\n";
const char D_8AF29990[] = "MBLKID_ItemExpOld cf = %d\n";
const char D_8AF299AC[] = "MBLKID_SkillExp cf = %d\n";
const char D_8AF299C8[] = "ogSetPage_ITEM_MENU()\n";
const char D_8AF299E0[] = "ogSetPage_ITEM_MENU() step 0.1\n";
const char D_8AF29A00[] = "ogSetPage_ITEM_MENU() step 0.3\n";
const char D_8AF29A20[] = "ogSetPage_ITEM_MENU() step 0.5\n";
const char D_8AF29A40[] = "ogSetPage_ITEM_MENU() step 1\n";
const char D_8AF29A60[] = "ogSetPage_ITEM_MENU() step 2\n";
const char D_8AF29A80[] = "ogSetPage_ITEM_MENU() step 3\n";
const char D_8AF29AA0[] = "ogSetPage_ITEM_MENU() step 4\n";
const char D_8AF29AC0[] = "ogSetPage_ITEM_MENU() step 5\n";
const char D_8AF29AE0[] = "ogSetPage_ITEM_MENU() End\n";


/* mkdraft:func_8AF179C0 begin */
// PORT: func_8AC015B0 is declared in fragment43.h

s32 func_8AF179C0(s32 mode, UiNode *record) {
    s16 x;
    s16 y;
    UiNode *preserved;
    s16 values[2];

    preserved = record;
    switch (mode) {
    case 0:
        preserved->status &= 0xFFFD;
        break;
    case 1:
        UiTree_GetDrawOrigin(values);
        x = preserved->x + values[0];
        y = preserved->y + values[1];
        func_8AC015B0(x, y, D_8AF35000, D_8AF27430, D_8AF35008);
        break;
    }
    return 0;
}
/* mkdraft:func_8AF179C0 end */

/* mkdraft:func_8AF17A5C begin */
// PORT: func_8AC015B0 is declared in fragment43.h

s32 func_8AF17A5C(s32 mode, UiNode *record) {
    s16 x;
    s16 y;
    UiNode *preserved;
    s16 values[2];

    preserved = record;
    switch (mode) {
    case 0:
        preserved->status &= 0xFFFD;
        break;
    case 1:
        UiTree_GetDrawOrigin(values);
        x = preserved->x + values[0];
        y = preserved->y + values[1];
        func_8AC015B0(x, y, D_8AF35004, D_8AF27434, D_8AF3500A);
        break;
    }
    return 0;
}
/* mkdraft:func_8AF17A5C end */

// PORT: D_8AF27170 / D_8AF27390 / D_8AF272B0 are the N64's raw big-endian 0x20-byte text-entry records (u8 blobs);
// F43TextEntry is a host struct (a host pointer, 0x28 bytes), so func_8AC01354 and Fragment43_DrawTextEntries read
// them as garbage (Font_MeasureTextExtent faulted on the "text" pointer). Decode them into host-order copies.
// PORT: D_8AF34D78..D_8AF34EE0 are four 0x78-byte N64 blocks of lifted storage, too small for the host F43_49A8State
// (it holds a copy of a UiImageNode); the four name/kokan/aka/kin image states live here instead.
static F43_49A8State sItemMenuStates[4];
static F43TextEntry sItemMenuEntries[10];
static F43TextEntry sItemMenuEntriesSmall[5];
static F43TextEntry sItemMenuEntriesLarge[7];

static void Fragment44_DecodeTextEntries(F43TextEntry *dst, const u8 *src, s32 count) {
    s32 i;

    for (i = 0; i < count; i++, src += 0x20) {
        memset(&dst[i], 0, sizeof(dst[i]));
        dst[i].state = (s16)((src[0] << 8) | src[1]);
        dst[i].x = (s16)((src[2] << 8) | src[3]);
        dst[i].y = (s16)((src[4] << 8) | src[5]);
        dst[i].unk_06 = (s16)((src[6] << 8) | src[7]);
        dst[i].archive = (s32)(((u32)src[8] << 24) | (src[9] << 16) | (src[10] << 8) | src[11]);
        dst[i].entry = (s32)(((u32)src[12] << 24) | (src[13] << 16) | (src[14] << 8) | src[15]);
        dst[i].text = NULL;
        dst[i].width = (s16)((src[0x14] << 8) | src[0x15]);
        memcpy(dst[i].normal, src + 0x16, 4);
        memcpy(dst[i].selected, src + 0x1A, 4);
        memcpy(dst[i].unk_1E, src + 0x1E, 2);
    }
}

void func_8AF17AF8(void) {
    Fragment44_DecodeTextEntries(sItemMenuEntries, D_8AF27170, 10);
    D_8AF35000 = (u8 *)sItemMenuEntries;
    D_8AF27430 = func_8AC01354(sItemMenuEntries, 10);
    D_8AF34D70 = D_8AF34FAC;
    switch (D_8AF34FAC) {
        case 2:
            Fragment44_DecodeTextEntries(sItemMenuEntriesSmall, D_8AF27390, 5);
            D_8AF35004 = (u8 *)sItemMenuEntriesSmall;
            D_8AF27434 = func_8AC01354(sItemMenuEntriesSmall, 5);
            return;
        case 3:
            Fragment44_DecodeTextEntries(sItemMenuEntriesLarge, D_8AF272B0, 7);
            D_8AF35004 = (u8 *)sItemMenuEntriesLarge;
            D_8AF27434 = func_8AC01354(sItemMenuEntriesLarge, 7);
            return;
    }
}

//!bug Declared s32 to agree with the later prototype, but never returns a value.
s32 func_8AF17BA8() {
    D_8AF34FE0->status &= 0xFFFD;
    D_8AF34FD0->status &= 0xFFFD;
    D_8AF34FE4->status &= 0xFFFD;
    D_8AF34FD4->status &= 0xFFFD;
    D_8AF34FE8->status &= 0xFFFD;
    D_8AF34FD8->status &= 0xFFFD;
    D_8AF34FEC->status &= 0xFFFD;
    D_8AF34FDC->status &= 0xFFFD;
    switch (D_8AF3500C) {
    case 0:
        D_8AF34FC8->status |= 0x1;
        D_8AF34FCC->status |= 0x1;
        D_8AF34FC0->status &= 0xFFFE;
        D_8AF34FC4->status &= 0xFFFE;
        D_8AF34FE8->status |= 0x2;
        D_8AF34FD8->status |= 0x2;
        D_8AF34FEC->status |= 0x2;
        D_8AF34FDC->status |= 0x2;
        break;
    case 8:
        D_8AF34FC8->status |= 0x1;
        D_8AF34FCC->status |= 0x1;
        D_8AF34FC0->status &= 0xFFFE;
        D_8AF34FC4->status &= 0xFFFE;
        break;
    case 7:
        D_8AF34FC8->status |= 0x1;
        D_8AF34FCC->status |= 0x1;
        D_8AF34FC0->status |= 0x1;
        D_8AF34FC4->status |= 0x1;
        D_8AF34FE0->status |= 0x2;
        D_8AF34FD0->status |= 0x2;
        D_8AF34FE4->status |= 0x2;
        D_8AF34FD4->status |= 0x2;
        break;
    case 9:
        D_8AF34FC8->status |= 0x1;
        D_8AF34FCC->status |= 0x1;
        D_8AF34FC0->status &= 0xFFFE;
        D_8AF34FC4->status &= 0xFFFE;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        D_8AF34FC8->status |= 0x1;
        D_8AF34FCC->status |= 0x1;
        D_8AF34FC0->status |= 0x1;
        D_8AF34FC4->status |= 0x1;
        break;
    default:
        D_8AF34FC0->status &= 0xFFFE;
        D_8AF34FC4->status &= 0xFFFE;
        D_8AF34FC8->status &= 0xFFFE;
        D_8AF34FCC->status &= 0xFFFE;
        break;
    }
}


void func_8AF17F0C(UiNode *arg0, s32 arg1, s32 arg2) {
    UiColor_Set(UI_TEXT(arg0)->color, arg1);
    UiColor_Set(UI_TEXT(arg0)->color2, arg2);
}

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


void func_8AF17F18(void) {
    D_8AF34FB0->status = (u16) (D_8AF34FB0->status & 0xFFFE);
    D_8AF34FB4->status = (u16) (D_8AF34FB4->status & 0xFFFE);
    func_8AF17F0C(D_8AF34FE0, -0x3C5FA501, -0x1E3C7301);
    func_8AF17F0C(D_8AF34FE4, -0x3C5FA501, -0x1E3C7301);
    func_8AF17F0C(D_8AF34FE8, -0x3C5FA501, -0x1E3C7301);
    func_8AF17F0C(D_8AF34FEC, -0x3C5FA501, -0x1E3C7301);
    switch (D_8AF3500C) {                           /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        switch (D_8AF34FAC) {                       /* switch 2; irregular */
        case 2:                                     /* switch 2 */
            D_8AF34FB0->status = (u16) (D_8AF34FB0->status | 1);
            func_8AF17F0C(D_8AF34FE8, -0xFF01, -0xFF01);
            return;
        case 3:                                     /* switch 2 */
            D_8AF34FB4->status = (u16) (D_8AF34FB4->status | 1);
            func_8AF17F0C(D_8AF34FEC, -0xFF01, -0xFF01);
            return;
        }
        break;
    case 7:                                         /* switch 1 */
        switch (D_8AF34FAE) {                       /* switch 3; irregular */
        case 0:                                     /* switch 3 */
            D_8AF34FB0->status = (u16) (D_8AF34FB0->status | 1);
            func_8AF17F0C(D_8AF34FE0, -0xFF01, -0xFF01);
            return;
        case 1:                                     /* switch 3 */
            D_8AF34FB4->status = (u16) (D_8AF34FB4->status | 1);
            func_8AF17F0C(D_8AF34FE4, -0xFF01, -0xFF01);
            return;
        }
        break;
    }
}

void func_8AF180F4(void) {
    D_8AF3500C = 0;
    D_8AF34FAC = 2;
    D_8AF34FAE = 0;
    D_8AF34FFC = 0;
    D_8AF35008 = 0;
    D_8AF3500A = 0;
}

void func_8AF1812C(void) {
    f32 first = 0.6f;
    f32 second = 0.01f;
    D_8AF34F70->scaleX = first;
    D_8AF34F70->scaleY = first;
    D_8AF34F74->scaleX = second;
    D_8AF34F74->scaleY = second;
    D_8AF34F70->x = 120.0f;
    D_8AF34F70->y = 180.0f;
}

void func_8AF18190(void) {
    f32 first = 0.6f;
    f32 second = 0.01f;
    D_8AF34F78->scaleX = first;
    D_8AF34F78->scaleY = first;
    D_8AF34F7C->scaleX = second;
    D_8AF34F7C->scaleY = second;
    D_8AF34F78->x = 120.0f;
    D_8AF34F78->y = 260.0f;
}

/* mkdraft:func_8AF181F4 begin */
extern void Font_ClearItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroupAsset(s32 index, void *asset, void *callback, s32 arg3); // PORT: pointers (47580.h)
extern s32 func_8004C4B0(s32 value);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: UiNode_SetCallback is declared in 4EE50.h
// PORT: func_8AC02C80 is declared in fragment43.h
/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC06E98 is declared in fragment43.h
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AF00504 is declared in fragment44.h


void func_8AF181F4(void) {
    UiNode *temp_v0_2;
    // FAKE: no instruction reads this local; the only C read is the copy-propagated
    // D_8AF34FF0 assignment below. Its named-local home slot moves the compiler's $a1
    // spill from 0x24(sp) to the retail 0x20(sp); diff score 8 without it.
    UiNode *temp_v0_3;
    UiNode *temp_v0;
    UiNode *d_8af34fcc_val; // PORT: holds a pointer

    func_8004C4B0(8);
    func_8004C4B0(0xA);
    func_8004C4B0(9);
    func_8004C4B0(0xB);
    func_8004C4B0(7);
    ResourceManager_LoadTextureFile(0x37U);
#ifndef VERSION_JP
    ResourceManager_LoadTextureFile(0x143U);
#endif
    Font_ClearItemGroups(D_8AF35030, 2);
    Font_SetItemGroups(D_8AF35030, 2);
    Font_SetItemGroupAsset(0, ResourceManager_GetTexture(0x37, 0), 0, 0);
#ifdef VERSION_JP
    Font_SetItemGroupAsset(1, ResourceManager_GetTexture(0x37, 1), 0, 0);
#else
    if (func_8AF00020() != 0) {
        Font_SetItemGroupAsset(1, ResourceManager_GetTexture(0x37, 1), 0, 0);
    } else {
        Font_SetItemGroupAsset(1, ResourceManager_GetTexture(0x143, 0), 0, 0);
    }
#endif
    func_8AF00504(0x78);
    func_8AF00504(0x35);
    temp_v0 = func_8AF003A8(0x78);
    func_8AC06E98(temp_v0);
    D_8AF34FC0 = func_8AC06D8C(temp_v0, 0x6E616D65);
    D_8AF34FC4 = func_8AC06D8C(temp_v0, 0x6B6F6B61);
    D_8AF34FC8 = func_8AC06D8C(temp_v0, 0x616B615F);
    D_8AF34FCC = func_8AC06D8C(temp_v0, 0x6B696E5F);
#ifndef VERSION_JP
    if (func_8AF00020() != 0) {
        d_8af34fcc_val = D_8AF34FCC;
        UI_IMAGE(d_8af34fcc_val)->archive = 0xB1;
        UI_IMAGE(d_8af34fcc_val)->entry = 1;
    } else {
        d_8af34fcc_val = D_8AF34FCC;
        UI_IMAGE(d_8af34fcc_val)->archive = 0x143;
        UI_IMAGE(d_8af34fcc_val)->entry = 1;
    }
#endif
    func_8AC05E40(temp_v0, 0x6E616D65, &sItemMenuStates[0]);
    func_8AC05E40(temp_v0, 0x6B6F6B61, &sItemMenuStates[1]);
    func_8AC05E40(temp_v0, 0x616B615F, &sItemMenuStates[2]);
    func_8AC05E40(temp_v0, 0x6B696E5F, &sItemMenuStates[3]);
    D_8AF34F58 = &sItemMenuStates[0];
    D_8AF34F5C = &sItemMenuStates[1];
    D_8AF34F60 = &sItemMenuStates[2];
    D_8AF34F64 = &sItemMenuStates[3];
    D_8AF34FB0 = func_8AC06D8C(temp_v0, 0x74655F31);
    D_8AF34FB4 = func_8AC06D8C(temp_v0, 0x74655F33);
    UiNode_SetCallback(D_8AF34FB0, func_8AF013D8, NULL);
    UiNode_SetCallback(D_8AF34FB4, func_8AF013D8, NULL);
    D_8AF34FB8 = func_8AC06D8C(temp_v0, 0x626F6F6B);
    D_8AF34FBC = func_8AC06D8C(temp_v0, 0x70616765);
    D_8AF34FD0 = func_8AC06D8C(temp_v0, 0x6E5F7769);
    D_8AF34FD4 = func_8AC06D8C(temp_v0, 0x6B5F7769);
    D_8AF34FD8 = func_8AC06D8C(temp_v0, 0x615F7769);
    D_8AF34FDC = func_8AC06D8C(temp_v0, 0x675F7769);
    D_8AF34FE0 = func_8AC06D8C(temp_v0, 0x6E5F665F);
    D_8AF34FE4 = func_8AC06D8C(temp_v0, 0x6B5F665F);
    D_8AF34FE8 = func_8AC06D8C(temp_v0, 0x615F665F);
    D_8AF34FEC = func_8AC06D8C(temp_v0, 0x675F665F);
    D_8AF35020 = func_8AC06D8C(temp_v0, 0x6E6E6E6E);
    D_8AF35024 = func_8AC06D8C(temp_v0, 0x6E5F6E5F);
    D_8AF35020->status = (u16) (D_8AF35020->status & 0xFFFE);
    D_8AF35020->status = (u16) (D_8AF35020->status & 0xFFFD);
    D_8AF35028 = func_8AC06D8C(temp_v0, 0x6B6B6B6B);
    D_8AF3502C = func_8AC06D8C(temp_v0, 0x6B5F6B5F);
    D_8AF35028->status = (u16) (D_8AF35028->status & 0xFFFE);
    D_8AF35028->status = (u16) (D_8AF35028->status & 0xFFFD);
    UiNode_SetCallback(D_8AF35024, (s32 *) func_8AF179C0, NULL);
    UiNode_SetCallback(D_8AF3502C, (s32 *) func_8AF17A5C, NULL);
    temp_v0_2 = func_8AF003A8(0x35);
#ifdef VERSION_JP
    D_8AF34FF0 = func_8AC06D8C(temp_v0_2, 0x7469746C);
#else
    temp_v0_3 = func_8AC06D8C(temp_v0_2, 0x7469746C);
    D_8AF34FF0 = temp_v0_3;
#endif
    UI_TEXT(D_8AF34FF0)->archive = 0x36;
    UI_TEXT(D_8AF34FF0)->entry = 0x10;
    func_8AC02C80(temp_v0_2, 0x74697431, 0x74697432, &D_8AF34F80);
    func_8AF17AF8();
    func_8AF17F18();
    switch (D_8AF3500C) {                           /* switch 1; irregular */
    case 1:                                         /* switch 1 */
        D_8AF34F78 = D_8AF34F58;
        D_8AF34F7C = D_8AF34F5C;
        func_8AF17BA8();
        func_8AF1812C();
        func_8AF18190();
        return;
    case 4:                                         /* switch 1 */
        D_8AF34F7C = D_8AF34F58;
        D_8AF34F78 = D_8AF34F5C;
        func_8AF17BA8();
        func_8AF1812C();
        func_8AF18190();
        return;
    case 0:                                         /* switch 1 */
    case 7:                                         /* switch 1 */
        switch (D_8AF34FAC) {                       /* switch 2; irregular */
        case 2:                                     /* switch 2 */
            D_8AF34F70 = D_8AF34F60;
            D_8AF34F74 = D_8AF34F64;
            func_8AF17BA8();
            func_8AF1812C();
            return;
        case 3:                                     /* switch 2 */
            D_8AF34F74 = D_8AF34F60;
            D_8AF34F70 = D_8AF34F64;
            func_8AF17BA8();
            func_8AF1812C();
            return;
        }
        break;
    }
}
/* mkdraft:func_8AF181F4 end */

void func_8AF18808(f32 *arg0, f32 arg1, f32 arg2) {
    f32 value = *arg0;
    if (arg1 < value) {
        value -= arg2;
        if (value < arg1) value = arg1;
        *arg0 = value;
    }
}

void func_8AF18848(f32 *arg0, f32 arg1, f32 arg2) {
    f32 value = *arg0;
    if (value < arg1) {
        value += arg2;
        if (arg1 < value) value = arg1;
        *arg0 = value;
    }
}




extern s16 D_8AF34FF4, D_8AF34FF6, D_8AF34FF8, D_8AF34FFA;






/* PORT: func_8AC06400 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c

// Frame handler of the Library's Items menu: the two game books (D_8AF34F60, D_8AF34F64), then the "by name" and
// "by effect" books (D_8AF34F58, D_8AF34F5C). The picked book shrinks into the left column and the other one shrinks
// away.
// PORT: the books' scale and position are typed fields. The decomp's raw offsets (0x40 to 0x4C) are the N64's, and
// F43_49A8State is larger on the host, so the books never moved and covered the ones of the next page.
s16 func_8AF18888(void) {
    s16 result = 19;
    f32 scale;
    s16 old_selection;
    s16 old_column;
    switch (D_8AF3500C) {
    case 0:
        if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x4000) {
            func_8AF00130(3);
            return 7;
        }
        old_selection = D_8AF34FAC;
        switch (D_8AF34FAC) {
        case 2:
            if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x100) {
                D_8AF34FAC = 3;
                func_8AF17AF8();
            } else if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x8000) {
                func_8AF00130(192);
                D_8AF3500C = 8;
                D_8AF34FF4 = (s16)D_8AF34F60->x;
                D_8AF34FF6 = (s16)D_8AF34F60->y;
                func_8AF17BA8();
            }
            break;
        case 3:
            if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x200) {
                D_8AF34FAC = 2;
                func_8AF17AF8();
            } else if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x8000) {
                func_8AF00130(192);
                D_8AF3500C = 8;
                D_8AF34FF4 = (s16)D_8AF34F64->x;
                D_8AF34FF6 = (s16)D_8AF34F64->y;
                func_8AF17BA8();
            }
            break;
        }
        if (old_selection != D_8AF34FAC) func_8AF00130(1);
        break;
    case 7:
        if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x4000) {
            func_8AF00130(3);
            D_8AF3500C = 9;
            func_8AF17BA8();
            break;
        }
        old_column = D_8AF34FAE;
        switch (D_8AF34FAE) {
        case 0:
            if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x100) D_8AF34FAE = 1;
            else if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x8000) {
                func_8AF00130(192);
                D_8AF3500C = 2;
                D_8AF35008 = 0;
                D_8AF34FF8 = (s16)D_8AF34F58->x;
                D_8AF34FFA = (s16)D_8AF34F58->y;
                func_8AF17BA8();
            }
            break;
        case 1:
            if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x200) D_8AF34FAE = 0;
            else if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x8000) {
                func_8AF00130(192);
                D_8AF3500C = 5;
                D_8AF3500A = 0;
                D_8AF34FF8 = (s16)D_8AF34F5C->x;
                D_8AF34FFA = (s16)D_8AF34F5C->y;
                func_8AF17BA8();
            }
            break;
        }
        if (old_column != D_8AF34FAE) func_8AF00130(1);
        break;
    case 1:
        if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x8000) {
            func_8AF00130(193);
            result = 20;
            func_8AF1A72C();
            switch (D_8AF34FAC) {
            case 2: func_8AF19E50(D_8AF35008); break;
            case 3: func_8AF19E24(D_8AF35008); break;
            }
        } else if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x4000) {
            func_8AF00130(3); D_8AF3500C = 3; func_8AF17BA8();
        } else if ((*(u16 *)(((u8 *)D_8AF263C0) + 12) & 0x800) && D_8AF35008 > 0) {
            func_8AF00130(1); D_8AF35008--;
        } else if ((*(u16 *)(((u8 *)D_8AF263C0) + 12) & 0x400) && D_8AF35008 < D_8AF27430 - 1) {
            func_8AF00130(1); D_8AF35008++;
        }
        break;
    case 4:
        if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x8000) {
            func_8AF00130(193);
            result = 20;
            func_8AF1A72C();
            switch (D_8AF34FAC) {
            case 2: {
                // PORT: D_8AF2739E is the N64's raw big-endian table; read the text id as big-endian (the native read
                // gave a negative id, Text_GetString returned NULL and the list title printed "(null)")
                const u8 *id = (const u8 *)&D_8AF2739E[D_8AF3500A][0];
                func_8AF1A1B8(D_8AF3500A, (s16)((id[0] << 8) | id[1]));
                break;
            }
            case 3: func_8AF1A0DC(D_8AF3500A); break;
            }
        } else if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x4000) {
            func_8AF00130(3); D_8AF3500C = 6; func_8AF17BA8();
        } else if ((*(u16 *)(((u8 *)D_8AF263C0) + 12) & 0x800) && D_8AF3500A > 0) {
            func_8AF00130(1); D_8AF3500A--;
        } else if ((*(u16 *)(((u8 *)D_8AF263C0) + 12) & 0x400) && D_8AF3500A < D_8AF27434 - 1) {
            func_8AF00130(1); D_8AF3500A++;
        }
        break;
    }
    switch (D_8AF3500C) {
    case 0:
        func_8AC06400(D_8AF34F60, D_8AF34FC8);
        func_8AC06400(D_8AF34F64, D_8AF34FCC);
        switch (D_8AF34FAC) {
        case 2: D_8AF34F68 = D_8AF34F60; break;
        case 3: D_8AF34F68 = D_8AF34F64; break;
        default: D_8AF34F68 = D_8AF34F60; break;
        }
        scale = 1.1f;
        D_8AF34F68->scaleX = scale;
        D_8AF34F68->scaleY = scale;
        break;
    case 8: case 9:
        switch (D_8AF34FAC) {
        case 2: D_8AF34F70 = D_8AF34F60; D_8AF34F74 = D_8AF34F64; break;
        case 3: D_8AF34F74 = D_8AF34F60; D_8AF34F70 = D_8AF34F64; break;
        }
        scale = 1.1f;
        break;
    case 7:
        func_8AC06400(D_8AF34F58, D_8AF34FC0);
        func_8AC06400(D_8AF34F5C, D_8AF34FC4);
        switch (D_8AF34FAE) {
        case 0: D_8AF34F6C = D_8AF34F58; break;
        case 1: D_8AF34F6C = D_8AF34F5C; break;
        default: D_8AF34F6C = D_8AF34F58; break;
        }
        D_8AF34F6C->scaleX = 1.1f;
        D_8AF34F6C->scaleY = 1.1f;
        scale = 1.1f;
        break;
    case 1: case 2: case 3:
        D_8AF34F78 = D_8AF34F58;
        D_8AF34F7C = D_8AF34F5C;
        scale = 1.1f;
        break;
    case 4: case 5: case 6:
        D_8AF34F7C = D_8AF34F58;
        D_8AF34F78 = D_8AF34F5C;
        scale = 1.1f;
        break;
    default: scale = 1.1f; break;
    }
    switch (D_8AF3500C) {
    case 8:
        func_8AF18808(&D_8AF34F70->scaleX, 0.6f, 0.1f);
        func_8AF18808(&D_8AF34F74->scaleX, 0.01f, 0.4f);
        func_8AF18808(&D_8AF34F70->scaleY, 0.6f, 0.1f);
        func_8AF18808(&D_8AF34F74->scaleY, 0.01f, 0.4f);
        D_8AF34F70->x += (120.0f - D_8AF34F70->x) * 0.25f;
        D_8AF34F70->y += (180.0f - D_8AF34F70->y) * 0.25f;
        if (120.0f - D_8AF34F70->x > -0.2f) D_8AF34F70->x = 120.0f;
        if (180.0f - D_8AF34F70->y > -0.2f) D_8AF34F70->y = 180.0f;
        if ((s16)D_8AF34F70->x == 120 && (s16)D_8AF34F70->y == 180) { D_8AF3500C = 7; func_8AF17BA8(); }
        break;
    case 9:
        func_8AF18848(&D_8AF34F70->scaleX, scale, 0.1f);
        func_8AF18848(&D_8AF34F74->scaleX, 1.0f, 0.4f);
        func_8AF18848(&D_8AF34F70->scaleY, 1.1f, 0.1f);
        func_8AF18848(&D_8AF34F74->scaleY, 1.0f, 0.4f);
        D_8AF34F70->x += (D_8AF34FF4 - D_8AF34F70->x) * 0.25f;
        D_8AF34F70->y += (D_8AF34FF6 - D_8AF34F70->y) * 0.25f;
        if (D_8AF34FF4 - D_8AF34F70->x < 1.0f) D_8AF34F70->x = D_8AF34FF4;
        if (D_8AF34FF6 - D_8AF34F70->y < 1.0f) D_8AF34F70->y = D_8AF34FF6;
        if (D_8AF34FF4 == (s16)D_8AF34F70->x && D_8AF34FF6 == (s16)D_8AF34F70->y) { D_8AF3500C = 0; func_8AF17BA8(); }
        break;
    case 2: case 5:
        func_8AF18808(&D_8AF34F78->scaleX, 0.6f, 0.1f);
        func_8AF18808(&D_8AF34F7C->scaleX, 0.01f, 0.4f);
        func_8AF18808(&D_8AF34F78->scaleY, 0.6f, 0.1f);
        func_8AF18808(&D_8AF34F7C->scaleY, 0.01f, 0.4f);
        D_8AF34F78->x += (120.0f - D_8AF34F78->x) * 0.25f;
        D_8AF34F78->y += (180.0f - D_8AF34F78->y) * 0.25f;
        if (120.0f - D_8AF34F78->x > -0.2f) D_8AF34F78->x = 120.0f;
        if (260.0f - D_8AF34F78->y > -0.2f) D_8AF34F78->y = 260.0f;
        if ((s16)D_8AF34F78->x == 120 && (s16)D_8AF34F78->y == 260) {
            switch (D_8AF3500C) { case 2: D_8AF3500C = 1; break; case 5: D_8AF3500C = 4; break; }
            func_8AF17BA8();
        }
        break;
    case 3: case 6:
        func_8AF18848(&D_8AF34F78->scaleX, scale, 0.1f);
        func_8AF18848(&D_8AF34F7C->scaleX, 1.0f, 0.4f);
        func_8AF18848(&D_8AF34F78->scaleY, 1.1f, 0.1f);
        func_8AF18848(&D_8AF34F7C->scaleY, 1.0f, 0.4f);
        D_8AF34F78->x += (D_8AF34FF8 - D_8AF34F78->x) * 0.25f;
        D_8AF34F78->y += (D_8AF34FFA - D_8AF34F78->y) * 0.25f;
        if (D_8AF34FF8 - D_8AF34F78->x < 1.0f) D_8AF34F78->x = D_8AF34FF8;
        if (D_8AF34FFA - D_8AF34F78->y < 1.0f) D_8AF34F78->y = D_8AF34FFA;
        if (D_8AF34FF8 == (s16)D_8AF34F78->x && D_8AF34FFA == (s16)D_8AF34F78->y) { D_8AF3500C = 7; func_8AF17BA8(); }
        break;
    }
    func_8AF17F18();
    switch (D_8AF3500C) {
    case 1:
        ((u16 *)D_8AF35020)[1] |= 1;
        ((u16 *)D_8AF35028)[1] &= ~1;
        break;
    case 4:
        ((u16 *)D_8AF35028)[1] |= 1;
        ((u16 *)D_8AF35020)[1] &= ~1;
        break;
    case 0:
    default:
        ((u16 *)D_8AF35020)[1] &= ~1;
        ((u16 *)D_8AF35028)[1] &= ~1;
        break;
    }
    return result;
}
void func_8AF19850(void) {
    Font_ResetDrawState();
    Font_EndDraw();
}
