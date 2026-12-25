#include "global.h"
#include "fragment44.h"
#include "44300.h"
struct SceneLoadContext *PokeIcon_AllocLoadContext(u32 flags); // PORT: as defined in src/41B60.c
#include "47580.h"
#include "638E0.h"
#include "641E0.h"
#include "4AC10.h"
#include "4F800.h"
#include "4C2E0.h"
#include "44E70.h"


s32 func_8AF0EFF0(void *arg0) {
    void *temp_v0;

    temp_v0 = (*(void **)((u8 *)(arg0) + (0x18)));
    Ui_DrawGradientQuad(0, 0, (*(u16 *)((u8 *)(temp_v0) + (4))), (*(u16 *)((u8 *)(temp_v0) + (6))), &D_8AF26450, &D_8AF26454);
    return 0;
}

extern s32 func_8004C594(s32, s32);
// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h

s32 func_8AF0F040(s32 mode, UiNode *record) {
    s16 index;
    u8 first;
    u8 second;
    char *first_name;
    s32 lookup;

    index = ((s16)(intptr_t)record->userData);
    if (mode != 0 && mode == 1) {
        func_8004C594(3, index);
        lookup = index - 1;
        func_8004C54C(0x2C, (void *)Text_GetString(2, lookup));
        func_8004C54C(0x2D, (void *)Text_GetString(3, lookup));
        func_8004C54C(0x2E, (void *)Text_GetString(1, lookup));
        first = func_8AF01530(Pokemon_GetType1(index));
        second = func_8AF01530(Pokemon_GetType2(index));
        if (first == second) {
            func_8004C54C(0x2F, (void *)Text_GetString(0xC, D_8AF263C4[first]));
        } else {
            first_name = Text_GetString(0xC, D_8AF263C4[first]);
            sprintf(D_8AF26A30, "%s/%s", first_name, Text_GetString(0xC, D_8AF263C4[second]));
            func_8004C54C(0x2F, (void *)D_8AF26A30);
        }
    }
    return 0;
}


void func_8AF0F1A0(s32 mode, UiNode *record) {
    s16 index;
    s16 values[2];
    s16 *entry;

    index = ((s16)(intptr_t)record->userData);
    if (mode != 0 && mode == 1) {
        UiTree_GetDrawOrigin(values);
        entry = D_8AF2F9E0[index];
        entry[0] = index + 1;
        entry[1] = record->x + values[0];
        entry[2] = record->y + values[1];
    }
}

extern u8 *Pokemon_GetEvolutions(u8);
extern u8 Move_GetType(u8);

void func_8AF0F220(u8 code) {
    struct EvolutionEntry {
        u8 method;
        u8 requirement;
        u8 species;
    };
    u8 *entry;
    u8 *copy;
    s16 index;

    entry = (u8 *)Pokemon_GetEvolutions(code);
    if (entry != NULL) {
        for (;;) {
            if (entry[0] == 0) {
                break;
            }
            D_8AF2F9DE++;
            index = D_8AF2F9DE;
            D_8AF2F9D0[index] = entry[2];
            copy = D_8AF2FA70[index];
            *(struct EvolutionEntry *)copy = *(struct EvolutionEntry *)entry;
            func_8AF0F220(entry[2]);
            entry += 3;
        }
    }
}

// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AC06E98 is declared in fragment43.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: UiNode_SetCallback is declared in 4EE50.h
// PORT: func_8AC02C80 is declared in fragment43.h

extern void func_8004C4B0();
extern s32 ResourceManager_LoadTextureFile(s32);
extern void Font_ClearItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Font_SetItemGroupAsset(s32 index, void *asset, void *callback, s32 arg3); // PORT: pointers (47580.h)
extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
// PORT: func_8AC00FAC is declared in fragment43.h
// PORT: func_8AC02770 is declared in fragment43.h
// PORT: func_8004C54C is declared in port_types.h
extern void *D_8AF2BA88;
// PORT: D_8AF2FA08 is declared in fragment44.h
// PORT: D_8AF2FA20 is declared in fragment44.h
// PORT: D_8AF2FA38 is declared in fragment44.h
// PORT: D_8AF2FA50 is declared in fragment44.h
// PORT: D_8AF2FA88 is declared in fragment44.h

void func_8AF0F2EC(void) {
    s16 *entry;
    UiNode *root;
    s16 *p;
    s16 a5a;
    s32 i;
    UiNode *o;
    s16 count;
    s32 key;
    u8 *rec;
    s16 *e;

    func_8004C4B0(8);
    func_8004C4B0(2);
    func_8004C4B0(3);
    func_8004C4B0(1);
    ResourceManager_LoadTextureFile(0x138);
    Font_ClearItemGroups(D_8AF2FF18, 2);
    Font_SetItemGroups(D_8AF2FF18, 2);
    Font_SetItemGroupAsset(0, ResourceManager_GetTexture(0x138, 0), 0, 0);
    Font_SetItemGroupAsset(1, ResourceManager_GetTexture(0x138, 1), 0, 0);

    p = D_8AF2BA90[9];
    p += D_8AF2D302;
    a5a = *--p;
    D_8AF2F9CE = a5a;
    ("ogSetPage_PM_SINKA() scr_ID = %d\n", a5a);
    entry = &D_8AF26A34[a5a];
    func_8AF00504(*entry);
    root = func_8AF003A8(*entry);
    func_8AC06E98((void *)root);
    D_8AF2FA8C = NULL;
    D_8AF2FA90 = NULL;
    _bzero((s32 *)D_8AF2F9D0, 0xE);
    D_8AF2F9CC = func_8AC00FAC((u8)D_8AF2D302) /* PORT: the species low byte (was D_8AF2D303, byte 3 of the big-endian word at D_8AF2D300) */;
    D_8AF2F9DE = 0;
    D_8AF2F9D0[0] = D_8AF2F9CC;
    func_8AF0F220(D_8AF2F9CC);

    count = 0;
    for (i = 0; i < 7; i++) {
        if (D_8AF2F9D0[i] > 0) {
            ("SINKA POKEMON[%d] '%s'\n", i, Species_GetName(D_8AF2F9D0[i]));
            count++;
        }
    }

    if (D_8AF2F9CC == 0x3C || D_8AF2F9CC == 0x2B) {
        D_8AF2FA08[0] = (UiNode *)func_8AC06D8C(root, 0x77695F32);
        D_8AF2FA08[1] = (UiNode *)func_8AC06D8C(root, 0x77695F31);
    } else {
        D_8AF2FA08[0] = (UiNode *)func_8AC06D8C(root, 0x77695F31);
        D_8AF2FA08[1] = (UiNode *)func_8AC06D8C(root, 0x77695F32);
    }
    D_8AF2FA08[2] = (UiNode *)func_8AC06D8C(root, 0x77695F33);
    D_8AF2FA08[3] = (UiNode *)func_8AC06D8C(root, 0x77695F34);
    D_8AF2FA08[4] = (UiNode *)func_8AC06D8C(root, 0x77695F35);
    D_8AF2FA08[5] = (UiNode *)func_8AC06D8C(root, 0x77695F36);
    func_8AC02C80(root, 0x725F6C5F, 0x725F725F, D_8AF2F9A0);
    D_8AF2BA88 = (void *)PokeIcon_AllocLoadContext(1);

    switch (D_8AF2F9CE) {
    case 0:
    case 1:
        D_8AF26A44 = PokeIcon_CreateRenderList(D_8AF2BA88, count, 0x80, 0x80);
        break;
    case 2:
    case 6:
        D_8AF26A44 = PokeIcon_CreateRenderList(D_8AF2BA88, count, 0x54, 0x54);
        break;
    case 3:
    case 4:
    case 5:
        D_8AF26A44 = PokeIcon_CreateRenderList(D_8AF2BA88, count, 0x40, 0x40);
        break;
    default:
        D_8AF26A44 = PokeIcon_CreateRenderList(D_8AF2BA88, count, 0x40, 0x20);
        break;
    }

    for (i = 0; i < count; i++) {
        PokeIcon_SetSlotSpecies(D_8AF26A44, i, D_8AF2F9D0[i]);
    }
    e = D_8AF2F9E0[0];
    for (i = 0; i < 6; i++, e += 3) {
        *e = 0;
        if (D_8AF2FA08[i] != NULL) {
            ("pane_win[%d] = 0x%08x\n", i, D_8AF2FA08[i]);
            UiNode_SetCallback(D_8AF2FA08[i], func_8AF0F1A0, (void *)i);
            PokeIcon_SetSlotBackdropCallback(D_8AF26A44, i, func_8AF0EFF0);
        }
    }
    func_8004C54C(0x19, Species_GetName(D_8AF2D302));
    D_8AF2FA88 = (UiNode *)func_8AC06D8C(root, 0x736C6966);
    UI_TEXT(D_8AF2FA88)->archive = 0x3B;
    UI_TEXT(D_8AF2FA88)->entry = a5a + 0x56;

    if (D_8AF2F9CC == 0x3C || D_8AF2F9CC == 0x2B) {
        D_8AF2FA20[1] = (UiNode *)func_8AC06D8C(root, 0x706F5F31);
        D_8AF2FA20[0] = (UiNode *)func_8AC06D8C(root, 0x706F5F32);
        D_8AF2FA38[1] = (UiNode *)func_8AC06D8C(root, 0x64655F31);
        D_8AF2FA38[0] = (UiNode *)func_8AC06D8C(root, 0x64655F32);
    } else {
        D_8AF2FA20[0] = (UiNode *)func_8AC06D8C(root, 0x706F5F31);
        D_8AF2FA20[1] = (UiNode *)func_8AC06D8C(root, 0x706F5F32);
        D_8AF2FA38[0] = (UiNode *)func_8AC06D8C(root, 0x64655F31);
        D_8AF2FA38[1] = (UiNode *)func_8AC06D8C(root, 0x64655F32);
    }
    D_8AF2FA20[2] = (UiNode *)func_8AC06D8C(root, 0x706F5F33);
    D_8AF2FA20[3] = (UiNode *)func_8AC06D8C(root, 0x706F5F34);
    D_8AF2FA20[4] = (UiNode *)func_8AC06D8C(root, 0x706F5F35);
    D_8AF2FA20[5] = (UiNode *)func_8AC06D8C(root, 0x706F5F36);
    D_8AF2FA38[2] = (UiNode *)func_8AC06D8C(root, 0x64655F33);
    D_8AF2FA38[3] = (UiNode *)func_8AC06D8C(root, 0x64655F34);
    D_8AF2FA38[4] = (UiNode *)func_8AC06D8C(root, 0x64655F35);
    D_8AF2FA38[5] = (UiNode *)func_8AC06D8C(root, 0x64655F36);

    for (i = 0; i < 6; i++) {
        if (D_8AF2FA20[i] != NULL && D_8AF2FA38[i] != NULL && D_8AF2F9D0[i] > 0) {
            UI_TEXT(D_8AF2FA20[i])->archive = 0;
            UI_TEXT(D_8AF2FA20[i])->entry = D_8AF2F9D0[i] - 1;
            UiNode_SetCallback(D_8AF2FA38[i], func_8AF0F040, (void *)(s32)D_8AF2F9D0[i]);
        }
    }

    D_8AF2FA50[0] = NULL;
    if (D_8AF2F9CC == 0x3C || D_8AF2F9CC == 0x2B) {
        D_8AF2FA50[1] = (UiNode *)func_8AC06D8C(root, 0x6C765F32);
        D_8AF2FA50[2] = (UiNode *)func_8AC06D8C(root, 0x6C765F33);
        D_8AF2FA50[3] = (UiNode *)func_8AC06D8C(root, 0x6C765F31);
    } else if (D_8AF2F9CC == 0xEC) {
        D_8AF2FA50[1] = (UiNode *)func_8AC06D8C(root, 0x6C765F33);
        D_8AF2FA50[2] = (UiNode *)func_8AC06D8C(root, 0x6C765F32);
        D_8AF2FA50[3] = (UiNode *)func_8AC06D8C(root, 0x6C765F31);
    } else {
        D_8AF2FA50[1] = (UiNode *)func_8AC06D8C(root, 0x6C765F31);
        D_8AF2FA50[2] = (UiNode *)func_8AC06D8C(root, 0x6C765F32);
        D_8AF2FA50[3] = (UiNode *)func_8AC06D8C(root, 0x6C765F33);
    }
    D_8AF2FA50[4] = (UiNode *)func_8AC06D8C(root, 0x6C765F34);
    D_8AF2FA50[5] = (UiNode *)func_8AC06D8C(root, 0x6C765F35);

    switch (*entry) {
    case 0x2A:
        func_8AC02770(root, 0x79615F31, D_8AF2FB28, 0xA);
        if ((s16)D_8AF2F9CE == 0) {
            o = (UiNode *)D_8AF2FA08[1];
            o->status &= ~2;
            D_8AF2FA50[1]->status &= ~2;
            D_8AF2FA38[1]->status &= ~1;
            o = (UiNode *)func_8AC06D8C(root, 0x79615F31);
            o->status &= ~1;
            o = (UiNode *)func_8AC06D8C(root, 0x6F6E6F66);
            o->status &= ~1;
        } else {
            o = (UiNode *)func_8AC06D8C(root, 0x6E617369);
            o->status &= ~1;
        }
        break;
    case 0x33:
        func_8AC02770(root, 0x79615F31, D_8AF2FB28, 0xA);
        D_8AF2FA8C = (void *)func_8AC06D8C(root, 0x6F6E5F31);
        D_8AF2FA90 = (void *)func_8AC06D8C(root, 0x6F6E5F32);
        if (D_8AF2F9CC == 0x4F) {
            o = (UiNode *)D_8AF2FA8C;
            o->status &= ~2;
            D_8AF2FA50[2]->status &= ~2;
            func_8AC02770(root, 0x6F6E5F32, D_8AF2FAC8, 0xA);
        } else {
            o = (UiNode *)D_8AF2FA90;
            o->status &= ~2;
            D_8AF2FA50[3]->status &= ~2;
            func_8AC02770(root, 0x6F6E5F31, D_8AF2FA98, 0xA);
        }
        break;
    case 0x1F:
        func_8AC02770(root, 0x79616A69, D_8AF2FAF8, 0xA);
        func_8AC02770(root, 0x79615F32, D_8AF2FB58, 0xA);
        func_8AC02770(root, 0x79615F33, D_8AF2FB88, 0xA);
        break;
    case 0x25:
        func_8AC02770(root, 0x79615F31, D_8AF2FB28, 0xA);
        func_8AC02770(root, 0x79615F32, D_8AF2FB58, 0xA);
        func_8AC02770(root, 0x79615F33, D_8AF2FB88, 0xA);
        func_8AC02770(root, 0x79615F34, D_8AF2FBB8, 0xA);
        func_8AC02770(root, 0x79615F35, D_8AF2FBE8, 0xA);
        break;
    }

    for (i = 0; i < 7; i++) {
        if (D_8AF2FA50[i] == NULL) {
            continue;
        }
        rec = D_8AF2FA70[i];
        switch (rec[0]) {
        case 1:
            switch (i) {
            case 1:
                UI_TEXT(D_8AF2FA50[i])->archive = 0x3B;
                UI_TEXT(D_8AF2FA50[i])->entry = 0x48;
                sprintf(D_8AF2FC18, "%d", D_8AF2FA70[1][1]); // PORT: was D_8AF2FA74
                func_8004C54C(0x3B, (void *)D_8AF2FC18);
                break;
            case 2:
                UI_TEXT(D_8AF2FA50[i])->archive = 0x3B;
                UI_TEXT(D_8AF2FA50[i])->entry = 0x49;
                sprintf(D_8AF2FD18, "%d", D_8AF2FA70[2][1]); // PORT: was D_8AF2FA77
                func_8004C54C(0x3C, (void *)D_8AF2FD18);
                break;
            default:
                UI_TEXT(D_8AF2FA50[i])->archive = 0;
                UI_TEXT(D_8AF2FA50[i])->entry = 0;
                break;
            }
            break;
        case 2:
            UI_TEXT(D_8AF2FA50[i])->archive = 8;
            UI_TEXT(D_8AF2FA50[i])->entry = rec[1] - 1;
            break;
        case 3:
            UI_TEXT(D_8AF2FA50[i])->archive = 0x3B;
            switch (rec[1]) {
            case 1:
                UI_TEXT(D_8AF2FA50[i])->entry = 0x4A;
                break;
            case 2:
                UI_TEXT(D_8AF2FA50[i])->entry = 0x4B;
                break;
            case 3:
                UI_TEXT(D_8AF2FA50[i])->entry = 0x4C;
                break;
            }
            break;
        case 4:
            UI_TEXT(D_8AF2FA50[i])->archive = 0x3B;
            switch (rec[1]) {
            case 0x52:
                UI_TEXT(D_8AF2FA50[i])->entry = 0x4E;
                break;
            case 0x8F:
                UI_TEXT(D_8AF2FA50[i])->entry = 0x4F;
                break;
            case 0x97:
                UI_TEXT(D_8AF2FA50[i])->entry = 0x50;
                break;
            case 0xAC:
                UI_TEXT(D_8AF2FA50[i])->entry = 0x51;
                break;
            default:
                UI_TEXT(D_8AF2FA50[i])->entry = 0x4D;
                break;
            }
            break;
        case 5:
            UI_TEXT(D_8AF2FA50[i])->archive = 0x3B;
            UI_TEXT(D_8AF2FA50[i])->entry = 0x52;
            break;
        case 6:
            UI_TEXT(D_8AF2FA50[i])->archive = 0x3B;
            UI_TEXT(D_8AF2FA50[i])->entry = 0x53;
            break;
        case 7:
            UI_TEXT(D_8AF2FA50[i])->archive = 0x3B;
            UI_TEXT(D_8AF2FA50[i])->entry = 0x54;
            break;
        default:
            UI_TEXT(D_8AF2FA50[i])->archive = 0;
            UI_TEXT(D_8AF2FA50[i])->entry = D_8AF2F9D0[i] - 1;
            break;
        }
    }
    if (D_8AF2F9CC == 0x4F) {
        UI_TEXT(D_8AF2FA50[3])->archive = 0x3B;
        UI_TEXT(D_8AF2FA50[3])->entry = 0x4E;
    }
    ("ogSetPage_PM_SINKA() End.\n");
}


// PORT: func_8AC007FC is declared in fragment43.h
extern void func_8AF00130(s32);
// PORT: func_8AC06D70 is declared in fragment43.h


s32 func_8AF1000C(void) {
    s16 result;

    ("ogDrawPage_PM_SINKA() icon_size = %d  pic_man = 0x%08x\n");
    func_8AC007FC();
    result = 12;
    if ((*(u16 *)((u8 *)D_8AF263C0 + 8) & 0x4000) && PokeIcon_IsListIdle(D_8AF26A44)) {
        func_8AF00130(3);
        result = 10;
        D_8AF26A44 = 0;
    }
    if (D_8AF2FA8C != NULL && D_8AF2FA8C->callback != NULL) {
        func_8AC06D70(D_8AF2FA98, (u32)0xB93732FF, (u32)0xC39B6EFF, 3);
    }
    if (D_8AF2FA90 != NULL && D_8AF2FA90->callback != NULL) {
        func_8AC06D70(D_8AF2FAC8, (u32)0xB93732FF, (u32)0xC39B6EFF, 5);
    }
    switch ((s16)D_8AF2F9CE) {
    case 1:
        func_8AC06D70(D_8AF2FB28, (u32)0xB93732FF, (u32)0xC39B6EFF, 5);
        break;
    case 2: case 6:
        func_8AC06D70(D_8AF2FB28, (u32)0xB93732FF, (u32)0xC39B6EFF, 0);
        break;
    case 3: case 4:
        if (D_8AF2F9CC == 0xEC) {
            func_8AC06D70(D_8AF2FAF8, (u32)0xB93732FF, (u32)0xC39B6EFF, 3);
        } else {
            func_8AC06D70(D_8AF2FAF8, (u32)0xB93732FF, (u32)0xC39B6EFF, 0);
        }
        func_8AC06D70(D_8AF2FB58, (u32)0xB93732FF, (u32)0xC39B6EFF, 0);
        func_8AC06D70(D_8AF2FB88, (u32)0xB93732FF, (u32)0xC39B6EFF, 5);
        break;
    case 5:
        func_8AC06D70(D_8AF2FB28, (u32)0xB93732FF, (u32)0xC39B6EFF, 3);
        func_8AC06D70(D_8AF2FB58, (u32)0xB93732FF, (u32)0xC39B6EFF, 3);
        func_8AC06D70(D_8AF2FB88, (u32)0xB93732FF, (u32)0xC39B6EFF, 0);
        func_8AC06D70(D_8AF2FBB8, (u32)0xB93732FF, (u32)0xC39B6EFF, 5);
        func_8AC06D70(D_8AF2FBE8, (u32)0xB93732FF, (u32)0xC39B6EFF, 5);
        break;
    }
    return result;
}

s32 func_8AF1025C(s16 code) {
    s32 result;

    switch (code) {
    case 0: case 1:
        result = 0x80;
        break;
    case 2: case 6:
        result = 0x54;
        break;
    case 3: case 4: case 5:
        result = 0x40;
        break;
    default:
        result = -1;
        break;
    }
    return result;
}


/* Preserve one logical source line for IDO's instruction scheduling. */
void func_8AF102AC(s16 x, s16 y, u8 *image) { \
    s32 row; \
    s32 i; \
    u8 *texture; \
    switch (D_8AF2F9CE) { \
    case 0: case 1: \
        row = y; \
        i = 0; \
        texture = image; \
        do { \
            Gfx_DrawTextureRgba16(x, row, 128, 16, texture, 128, 0); \
            i += 4096; \
            row += 16; \
            texture += 4096; \
        } while (i != 32768); \
        break; \
    case 2: case 6: \
        row = y; \
        i = 0; \
        texture = image; \
        do { \
            Gfx_DrawTextureRgba16(x, row, 84, 21, texture, 84, 0); \
            i += 3528; \
            row += 21; \
            texture += 3528; \
        } while (i != 14112); \
        break; \
    case 3: case 4: case 5: \
        Gfx_DrawTextureRgba16(x, y, 64, 32, image, 64, 0); \
        Gfx_DrawTextureRgba16(x, y + 32, 64, 32, image + 0x1000, 64, 0); \
        break; \
    } \
}

struct B4410State;
extern Gfx *D_800D0510;
extern Gfx D_80094E38[];

void func_8AF1043C(void) {
    s32 i;

    func_8AF1025C((s16)D_8AF2F9CE);
    if (D_8AF26A44 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, G_RM_AA_OPA_SURF, G_RM_AA_OPA_SURF2);
        for (i = 0; i < 6UL; i++) {
            if (D_8AF2F9E0[i][0] != 0) {
                if (D_8AF2F9D0[i] == 0) {
                    continue;
                }

                func_8AF102AC(D_8AF2F9E0[i][1], D_8AF2F9E0[i][2], (u8 *)PokeIcon_GetImage((struct B4410State *)D_8AF26A44, i));
            }
        }
    }
}


void func_8AF10540(void) {
    if (D_8AF26A44 != 0) {
        PokeIcon_UpdateListLoads(D_8AF26A44, 0);
    }
}

// PORT: func_8AC015B0 is declared in fragment43.h

s32 func_8AF10570(s32 mode, UiNode *record) {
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
        func_8AC015B0(x, y, (D_8AF26A58), D_8AF26F1C, D_8AF30FF8);
        break;
    }
    return 0;
}

s32 func_8AF1060C(s32 mode, UiNode *record) {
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
        func_8AC015B0(x, y, (D_8AF26B98), D_8AF26F24, D_8AF30FFC);
        break;
    }
    return 0;
}

// PORT: func_8AC01574 is declared in fragment43.h

s32 func_8AF106A8(s32 mode, UiNode *record) {
    UiNode *preserved;
    s16 x;
    s16 y;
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
        if (D_8AF31000 == 3) {
            func_8AC01574(x, y, D_8AF26DD8, D_8AF26F20, D_8AF30FFA);
        } else {
            func_8AC015B0(x, y, D_8AF26DD8, D_8AF26F20, D_8AF30FFA);
        }
        break;
    }
    return 0;
}

s32 func_8AF10784(s32 mode, UiNode *record) {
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
        func_8AC015B0(x, y, (&D_8AF30158[D_8AF30FFA * 13]), D_8AF26F28, D_8AF30FFE);
        break;
    }
    return 0;
}


void func_8AF10840(void) {
    D_8AF3011C->status &= ~2;
    D_8AF30128->status &= ~2;
    D_8AF30120->status &= ~2;
    D_8AF3012C->status &= ~2;
    D_8AF30124->status &= ~2;
    D_8AF30130->status &= ~2;
}

void func_8AF108BC(void) {
    (D_8AF3011C->status) = (u16) ((D_8AF3011C->status) | 2);
    (D_8AF30128->status) = (u16) ((D_8AF30128->status) | 2);
    (D_8AF30120->status) = (u16) ((D_8AF30120->status) | 2);
    (D_8AF3012C->status) = (u16) ((D_8AF3012C->status) | 2);
    (D_8AF30124->status) = (u16) ((D_8AF30124->status) | 2);
    (D_8AF30130->status) = (u16) ((D_8AF30130->status) | 2);
}

void func_8AF10938(UiNode *arg0, s32 arg1, s32 arg2) {
    UiColor_Set(UI_TEXT(arg0)->color, arg1);
    UiColor_Set(UI_TEXT(arg0)->color2, arg2);
}


void func_8AF10944(void) {
    D_8AF300C8->status &= ~1;
    D_8AF300CC->status &= ~1;
    D_8AF300D0->status &= ~1;
    func_8AF10938(D_8AF30128, (s32)0xC3A05AFF, (s32)0xE1C38CFF);
    func_8AF10938(D_8AF3012C, (s32)0xC3A05AFF, (s32)0xE1C38CFF);
    func_8AF10938(D_8AF30130, (s32)0xC3A05AFF, (s32)0xE1C38CFF);
    if (D_8AF31000 == 0) {
        switch (D_8AF300C4) {
        case 0:
            D_8AF300C8->status |= 1;
            func_8AF10938(D_8AF30128, (s32)0xFFFF00FF, (s32)0xFFFF00FF);
            break;
        case 2:
            D_8AF300CC->status |= 1;
            func_8AF10938(D_8AF3012C, (s32)0xFFFF00FF, (s32)0xFFFF00FF);
            break;
        case 1:
            D_8AF300D0->status |= 1;
            func_8AF10938(D_8AF30130, (s32)0xFFFF00FF, (s32)0xFFFF00FF);
            break;
        }
    }
}

extern Color_RGBA8 D_8AF26A50;
extern Color_RGBA8 D_8AF26A54;

void func_8AF10AB8(void) {
    F43TextEntry *bank;
    F43TextEntry *record;
    s32 count;
    s32 first;
    s32 i;
    s16 *descriptor;
    s32 group;

    _bzero(D_8AF30158, 9 * 13 * sizeof(F43TextEntry)); // 0xEA0 on the N64
    descriptor = &D_8AF26EF8[0][0];
    for (group = 0; group < 9; group++) {
        count = descriptor[1];
        first = descriptor[0];
        bank = &D_8AF30158[group * 13]; // banks of 13 entries (0x1A0 bytes on the N64)
        record = bank;
        for (i = 0; i < count; i++) {
            record->state = 1;
            record->x = 0;
            record->y = i * 0x18;
            record->archive = 0x3B;
            record->entry = first + i;
            memcpy(record->normal, &D_8AF26A50, 4);
            memcpy(record->selected, &D_8AF26A54, 4);
            record++;
        }
        descriptor += 2;
    }
}

void func_8AF10CD4(void) {
    D_8AF31000 = 0;
    D_8AF30FF8 = 0;
    D_8AF30FFC = 0;
    D_8AF30FFA = 0;
    D_8AF30FFE = 0;
    D_8AF300C4 = 0;
}

// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
// PORT: func_8AC06E98 is declared in fragment43.h
/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC02C80 is declared in fragment43.h
// PORT: func_8AC01354 is declared in fragment43.h
// PORT: func_8AC0080C is declared in fragment43.h

void func_8AF10D08(void) {
    UiNode *page;

    func_8AF00504(0x1B);
    func_8AF00504(0x35);
    page = func_8AF003A8(0x1B);
    func_8AC06E98((void *)page);
    func_8AC05E40(page, 0x6E616D65, D_8AF2FF40);
    func_8AC05E40(page, 0x74797065, D_8AF2FFB8);
    func_8AC05E40(page, 0x6B6F6B61, D_8AF30030);
    D_8AF300A8 = D_8AF2FF40;
    D_8AF300AC = D_8AF2FFB8;
    D_8AF300B0 = D_8AF30030;
    D_8AF300D8 = (void *)func_8AC06D8C(page, 0x6E616D65);
    D_8AF300DC = (void *)func_8AC06D8C(page, 0x74797065);
    D_8AF300E0 = (void *)func_8AC06D8C(page, 0x6B6F6B61);
    D_8AF300C8 = (void *)func_8AC06D8C(page, 0x74655F31);
    D_8AF300CC = (void *)func_8AC06D8C(page, 0x74655F32);
    D_8AF300D0 = (void *)func_8AC06D8C(page, 0x74655F33);
    UiNode_SetCallback((void *)D_8AF300C8, (void *)func_8AF013D8, NULL);
    UiNode_SetCallback((void *)D_8AF300CC, (void *)func_8AF013D8, NULL);
    UiNode_SetCallback((void *)D_8AF300D0, (void *)func_8AF013D8, NULL);
    D_8AF300D4 = (void *)func_8AC06D8C(page, 0x626F6F6B);
    D_8AF3011C = (void *)func_8AC06D8C(page, 0x6E5F7769);
    D_8AF30120 = (void *)func_8AC06D8C(page, 0x745F7769);
    D_8AF30124 = (void *)func_8AC06D8C(page, 0x6B5F7769);
    D_8AF30128 = (void *)func_8AC06D8C(page, 0x6E5F3230);
    D_8AF3012C = (void *)func_8AC06D8C(page, 0x745F3230);
    D_8AF30130 = (void *)func_8AC06D8C(page, 0x6B5F3230);
    D_8AF30134 = (void *)func_8AC06D8C(page, 0x6E6E6E6E);
    D_8AF30138 = (void *)func_8AC06D8C(page, 0x6E5F6E5F);
    D_8AF30134->status &= 0xFFFE;
    D_8AF30134->status &= 0xFFFD;
    D_8AF3013C = (void *)func_8AC06D8C(page, 0x74747474);
    D_8AF30140 = (void *)func_8AC06D8C(page, 0x745F745F);
    D_8AF3013C->status &= 0xFFFE;
    D_8AF3013C->status &= 0xFFFD;
    D_8AF30144 = (void *)func_8AC06D8C(page, 0x6B6B6B6B);
    D_8AF30148 = (void *)func_8AC06D8C(page, 0x6B5F6B5F);
    D_8AF30144->status &= 0xFFFE;
    D_8AF30144->status &= 0xFFFD;
    D_8AF3014C = (void *)func_8AC06D8C(page, 0x6B326B32);
    D_8AF30150 = (void *)func_8AC06D8C(page, 0x6B5F325F);
    D_8AF3014C->status &= 0xFFFE;
    D_8AF3014C->status &= 0xFFFD;
    UiNode_SetCallback((void *)D_8AF30138, (void *)func_8AF10570, NULL);
    UiNode_SetCallback((void *)D_8AF30140, (void *)func_8AF1060C, NULL);
    UiNode_SetCallback((void *)D_8AF30148, (void *)func_8AF106A8, NULL);
    UiNode_SetCallback((void *)D_8AF30150, (void *)func_8AF10784, NULL);
    page = func_8AF003A8(0x35);
    func_8AC02C80(page, 0x74697431, 0x74697432, D_8AF300E8);
    D_8AF30114 = (void *)func_8AC06D8C(page, 0x7469746C);
    UI_TEXT(D_8AF30114)->archive = 0x36;
    UI_TEXT(D_8AF30114)->entry = 0x10;
    D_8AF26F1C = func_8AC01354(D_8AF26A58, 10);
    D_8AF26F20 = func_8AC01354(D_8AF26DD8, 9);
    D_8AF26F24 = func_8AC01354(D_8AF26B98, 18);
    func_8AF10AB8();
    func_8AC01354(&D_8AF30158[D_8AF30FFA * 13], 13);
    func_8AF10944();
    switch (D_8AF31000) {
    case 1:
        D_8AF300B8 = D_8AF300A8;
        D_8AF300BC = D_8AF300AC;
        D_8AF300C0 = D_8AF300B0;
        func_8AF10840();
        goto scale;
    case 4:
        D_8AF300BC = D_8AF300A8;
        D_8AF300B8 = D_8AF300AC;
        D_8AF300C0 = D_8AF300B0;
        func_8AF10840();
        goto scale;
    case 2: case 3:
        D_8AF300BC = D_8AF300A8;
        D_8AF300C0 = D_8AF300AC;
        D_8AF300B8 = D_8AF300B0;
        func_8AF10840();
        goto scale;
    case 0:
    default:
        break;
    }
scale:
    if (D_8AF31000 != 0) {
        D_8AF300B8->scaleX = 0.6f;
        D_8AF300B8->scaleY = 0.6f;
        D_8AF300BC->scaleX = 0.01f;
        D_8AF300BC->scaleY = 0.01f;
        D_8AF300C0->scaleX = 0.01f;
        D_8AF300C0->scaleY = 0.01f;
        D_8AF300B8->x = 120.0f;
        D_8AF300B8->y = 180.0f;
    }
#ifndef VERSION_JP
    func_8AC0080C(4);
#endif
}

void func_8AF11358(f32 *arg0, f32 arg1, f32 arg2) {
    f32 value = *arg0;
    if (arg1 < value) {
        value -= arg2;
        if (value < arg1) value = arg1;
        *arg0 = value;
    }
}

void func_8AF11398(f32 *arg0, f32 arg1, f32 arg2) {
    f32 value = *arg0;
    if (value < arg1) {
        value += arg2;
        if (arg1 < value) value = arg1;
        *arg0 = value;
    }
}
// PORT: func_8AC06400 is declared in fragment43.h

s16 func_8AF113D8(void) {
    s16 ret;
    s32 v1;
    s16 sub;
    s16 prev;
    f32 scale;

    prev = D_8AF31000;
    if (D_8AF31000 == 1 || D_8AF31000 == 2 || D_8AF31000 == 3 || D_8AF31000 == 4) {
        func_8AC007FC();
    }
    ret = 13;
    switch (D_8AF31000) {
    case 0:
        v1 = *(u16 *)((u8 *)D_8AF263C0 + 8);
        if (v1 & 0x4000) {
            func_8AF00130(3);
            return 7;
        }
        sub = D_8AF300C4;
        switch (D_8AF300C4) {
        case 0:
            if (v1 & 0x100) {
                D_8AF300C4 = 2;
            } else if (v1 & 0x8000) {
                func_8AF00130(0xC0);
                D_8AF31000 = 5;
                D_8AF30FF8 = 0;
                D_8AF30118 = (s32)D_8AF300A8->x;
                D_8AF3011A = (s32)D_8AF300A8->y;
                func_8AF10840();
            }
            break;
        case 2:
            if (v1 & 0x200) {
                D_8AF300C4 = 0;
            } else if (v1 & 0x100) {
                D_8AF300C4 = 1;
            } else if (v1 & 0x8000) {
                func_8AF00130(0xC0);
                D_8AF31000 = 7;
                D_8AF30FFC = 0;
                D_8AF31002 = 0;
                D_8AF31004 = 0;
                D_8AF30118 = (s32)D_8AF300AC->x;
                D_8AF3011A = (s32)D_8AF300AC->y;
                func_8AF10840();
            }
            break;
        case 1:
            if (v1 & 0x200) {
                D_8AF300C4 = 2;
            } else if (v1 & 0x8000) {
                func_8AF00130(0xC0);
                D_8AF31000 = 6;
                D_8AF30FFA = 0;
                D_8AF30FFE = 0;
                D_8AF30118 = (s32)D_8AF300B0->x;
                D_8AF3011A = (s32)D_8AF300B0->y;
                func_8AF10840();
            }
            break;
        }
        if (sub != D_8AF300C4) {
            func_8AF00130(1);
        }
        break;
    case 1:
        v1 = *(u16 *)((u8 *)D_8AF263C0 + 8);
        if (v1 & 0x8000) {
            func_8AF00130(0xC1);
            ret = 14;
            func_8AF12E7C();
            func_8AF124A8(D_8AF30FF8);
        } else if (v1 & 0x4000) {
            func_8AF00130(3);
            D_8AF31000 = 8;
        } else {
            v1 = *(u16 *)((u8 *)D_8AF263C0 + 0xC);
            if ((v1 & 0x800) && D_8AF30FF8 > 0) {
                func_8AF00130(1);
                D_8AF30FF8 -= 1;
            } else if ((v1 & 0x400) && D_8AF30FF8 < D_8AF26F1C - 1) {
                func_8AF00130(1);
                D_8AF30FF8 += 1;
            }
        }
        break;
    case 4:
        v1 = *(u16 *)((u8 *)D_8AF263C0 + 8);
        if (v1 & 0x8000) {
            func_8AF00130(0xC1);
            ret = 14;
            func_8AF12E7C();
            func_8AF125D0(D_8AF30FFC);
        } else if (v1 & 0x4000) {
            func_8AF00130(3);
            D_8AF31000 = 10;
        } else {
            v1 = *(u16 *)((u8 *)D_8AF263C0 + 0xC);
            if ((v1 & 0x800) && D_8AF31004 > 0) {
                D_8AF31004 -= 1;
                func_8AF00130(1);
            } else if ((v1 & 0x400) && D_8AF31004 < 8) {
                D_8AF31004 += 1;
                func_8AF00130(1);
            } else if ((v1 & 0x200) && D_8AF31002 > 0) {
                D_8AF31002 -= 1;
                func_8AF00130(1);
            } else if ((v1 & 0x100) && D_8AF31002 <= 0) {
                D_8AF31002 += 1;
                func_8AF00130(1);
            }
        }
        D_8AF30FFC = D_8AF31004 + D_8AF31002 * 9;
        break;
    case 2:
        v1 = *(u16 *)((u8 *)D_8AF263C0 + 8);
        if (v1 & 0x8000) {
            func_8AF00130(0xC1);
            D_8AF26F28 = D_8AF26EFA[D_8AF30FFA][0];
            func_8AC01354(&D_8AF30158[D_8AF30FFA * 13], D_8AF26F28);
            if (D_8AF26F28 > 0) {
                D_8AF30FFE = 0;
                D_8AF31000 = 3;
            } else {
                ret = 14;
                func_8AF12E7C();
                func_8AF127E8(D_8AF30FFA, -1);
            }
        } else if (v1 & 0x4000) {
            func_8AF00130(3);
            D_8AF31000 = 9;
        } else {
            v1 = *(u16 *)((u8 *)D_8AF263C0 + 0xC);
            if ((v1 & 0x800) && D_8AF30FFA > 0) {
                func_8AF00130(1);
                D_8AF30FFA -= 1;
            } else if ((v1 & 0x400) && D_8AF30FFA < D_8AF26F20 - 1) {
                func_8AF00130(1);
                D_8AF30FFA += 1;
            }
        }
        break;
    case 3:
        v1 = *(u16 *)((u8 *)D_8AF263C0 + 8);
        if (v1 & 0x8000) {
            func_8AF00130(0xC1);
            ret = 14;
            func_8AF12E7C();
            func_8AF127E8(D_8AF30FFA, D_8AF30FFE);
        } else if (v1 & 0x4000) {
            func_8AF00130(3);
            D_8AF31000 = 2;
        } else {
            v1 = *(u16 *)((u8 *)D_8AF263C0 + 0xC);
            if ((v1 & 0x800) && D_8AF30FFE > 0) {
                func_8AF00130(1);
                D_8AF30FFE -= 1;
            } else if ((v1 & 0x400) && D_8AF30FFE < D_8AF26F28 - 1) {
                func_8AF00130(1);
                D_8AF30FFE += 1;
            }
        }
        break;
    }

    if (prev != D_8AF31000) {
        if (D_8AF31000 == 1 || D_8AF31000 == 2 || D_8AF31000 == 3 || D_8AF31000 == 4) {
            func_8AC0080C(4);
        }
    }

    switch (D_8AF31000) {
    case 0:
        func_8AC06400(D_8AF300A8, D_8AF300D8);
        func_8AC06400(D_8AF300AC, D_8AF300DC);
        func_8AC06400(D_8AF300B0, D_8AF300E0);
        switch (D_8AF300C4) {
        case 0:
            D_8AF300B4 = D_8AF300A8;
            break;
        case 2:
            D_8AF300B4 = D_8AF300AC;
            break;
        case 1:
            D_8AF300B4 = D_8AF300B0;
            break;
        default:
            D_8AF300B4 = D_8AF300A8;
            break;
        }
        scale = 1.1f;
        D_8AF300B4->scaleX = scale;
        D_8AF300B4->scaleY = scale;
        break;
    case 1:
    case 5:
    case 8:
        D_8AF300B8 = D_8AF300A8;
        D_8AF300BC = D_8AF300AC;
        D_8AF300C0 = D_8AF300B0;
        scale = 1.1f;
        break;
    case 4:
    case 7:
    case 10:
        D_8AF300BC = D_8AF300A8;
        D_8AF300B8 = D_8AF300AC;
        D_8AF300C0 = D_8AF300B0;
        scale = 1.1f;
        break;
    case 2:
    case 3:
    case 6:
    case 9:
        D_8AF300BC = D_8AF300A8;
        D_8AF300C0 = D_8AF300AC;
        D_8AF300B8 = D_8AF300B0;
        scale = 1.1f;
        break;
    default:
        scale = 1.1f;
        break;
    }

    switch (D_8AF31000) {
    case 5:
    case 6:
    case 7:
        func_8AF11358(&D_8AF300B8->scaleX, 0.6f, 0.1f);
        func_8AF11358(&D_8AF300BC->scaleX, 0.01f, 0.4f);
        func_8AF11358(&D_8AF300C0->scaleX, 0.01f, 0.4f);
        func_8AF11358(&D_8AF300B8->scaleY, 0.6f, 0.1f);
        func_8AF11358(&D_8AF300BC->scaleY, 0.01f, 0.4f);
        func_8AF11358(&D_8AF300C0->scaleY, 0.01f, 0.4f);
        D_8AF300B8->x += (120.0f - D_8AF300B8->x) * 0.25f;
        D_8AF300B8->y += (180.0f - D_8AF300B8->y) * 0.25f;
        if (-0.2f < 120.0f - D_8AF300B8->x) {
            D_8AF300B8->x = 120.0f;
        }
        if (-0.2f < 180.0f - D_8AF300B8->y) {
            D_8AF300B8->y = 180.0f;
        }
        if ((s16)(s32)D_8AF300B8->x == 120 &&
            (s16)(s32)D_8AF300B8->y == 180) {
            switch (D_8AF31000) {
            case 5:
                D_8AF31000 = 1;
                break;
            case 7:
                D_8AF31000 = 4;
                break;
            case 6:
                D_8AF31000 = 2;
                break;
            }
        }
        break;
    case 8:
    case 9:
    case 10:
        func_8AF11398(&D_8AF300B8->scaleX, scale, 0.1f);
        func_8AF11398(&D_8AF300BC->scaleX, 1.0f, 0.4f);
        func_8AF11398(&D_8AF300C0->scaleX, 1.0f, 0.4f);
        func_8AF11398(&D_8AF300B8->scaleY, 1.1f, 0.1f);
        func_8AF11398(&D_8AF300BC->scaleY, 1.0f, 0.4f);
        func_8AF11398(&D_8AF300C0->scaleY, 1.0f, 0.4f);
        D_8AF300B8->x += ((f32)D_8AF30118 - D_8AF300B8->x) * 0.25f;
        D_8AF300B8->y += ((f32)D_8AF3011A - D_8AF300B8->y) * 0.25f;
        if ((f32)D_8AF30118 - D_8AF300B8->x < 1.0f) {
            D_8AF300B8->x = (f32)D_8AF30118;
        }
        if ((f32)D_8AF3011A - D_8AF300B8->y < 1.0f) {
            D_8AF300B8->y = (f32)D_8AF3011A;
        }
        if (D_8AF30118 == (s16)(s32)D_8AF300B8->x &&
            D_8AF3011A == (s16)(s32)D_8AF300B8->y) {
            D_8AF31000 = 0;
            func_8AF108BC();
        }
        break;
    }

    func_8AF10944();
    switch (*(u16 *)&D_8AF31000) {
    case 1:
        D_8AF30134->status |= 1;
        D_8AF3013C->status &= 0xFFFE;
        D_8AF30144->status &= 0xFFFE;
        D_8AF3014C->status &= 0xFFFE;
        break;
    case 4:
        D_8AF30134->status &= 0xFFFE;
        D_8AF3013C->status |= 1;
        D_8AF30144->status &= 0xFFFE;
        D_8AF3014C->status &= 0xFFFE;
        break;
    case 2:
        D_8AF30134->status &= 0xFFFE;
        D_8AF3013C->status &= 0xFFFE;
        D_8AF30144->status |= 1;
        D_8AF3014C->status &= 0xFFFE;
        break;
    case 3:
        D_8AF30134->status &= 0xFFFE;
        D_8AF3013C->status &= 0xFFFE;
        D_8AF30144->status |= 1;
        D_8AF3014C->status |= 1;
        break;
    case 0:
    default:
        D_8AF30134->status &= 0xFFFE;
        D_8AF3013C->status &= 0xFFFE;
        D_8AF30144->status &= 0xFFFE;
        D_8AF3014C->status &= 0xFFFE;
        break;
    }
    return ret;
}


void func_8AF12398(void) {
    Font_ResetDrawState();
    Font_EndDraw();
}
