#include "global.h"
#include "fragment44.h"
#include "4AC10.h"
#include "4F800.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void Ui_DrawGoldCorners(s32, s32, s32, s32);
// PORT: func_8AC05F00 is declared in fragment43.h
// PORT: func_8AC06800 is declared in fragment43.h
// PORT: func_8AC06834 is declared in fragment43.h


// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC02C80 is declared in fragment43.h
// PORT: UiNode_SetCallback is declared in 4EE50.h
// PORT: func_8004C54C is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h
extern s16 D_8AF39A00[0x100], D_8AF39C00[0x100]; // item lists (0x200 bytes each). PORT: sized: unsized the lifter stretched the first over the bss up to 0x8AF3A6F8, making the later globals aliases at N64 offsets
// PORT: declared in fragment44.h with host types
// PORT: declared in fragment44.h with host types

extern s16 D_8AF3A080, D_8AF3A082;
// PORT: Texture_Draw is declared in port_types.h

// Not referenced by code or data (debug format strings); they open this file's .rodata.
const char D_8AF2A0F0[] = "ogSetPage_EGG_NAME_S1() target = [%s]\n";
const char D_8AF2A118[] = "size of OG_WIN_TYPE = %d\n";
const char D_8AF2A134[] = "Egg Group %d\n";
const char D_8AF2A144[] = "ogSetPage_EGG_NAME_S1() end\n";
const char D_8AF2A164[] = "";
const char D_8AF2A168[] = "";
const char D_8AF2A16C[] = "";
const char D_8AF2A170[] = "EGG_NAME_S2 : ogSetCursorMode() step1\n";
const char D_8AF2A198[] = "EGG_NAME_S2 : ogSetCursorMode() step2\n";
const char D_8AF2A1C0[] = "pane_wi_1(%d,%d) pane_wi_2(%d,%d)\n";
/* mkdraft:func_8AF20ED0 begin */
// PORT: func_8AC007B8 is declared in fragment43.h
// PORT: func_8AC00738 is declared in fragment43.h

s32 func_8AF20ED0(s32 arg0, UiNode *arg1) {
    struct { s32 pad[2]; s16 angles[2]; } scratch;
    F44ListObject *ptr;
    s16 x;
    s16 y;
    s16 z;
    s16 w;

    ptr = arg1->userData;
    if ((arg0 != 0) && (arg0 == 1)) {
        UiTree_GetDrawOrigin(scratch.angles);
        x = arg1->x + scratch.angles[0];
        y = arg1->y + scratch.angles[1];
        z = arg1->width;
        w = arg1->height;
        ptr->x = x;
        ptr->y = y;
        func_8AC007B8(x, y, z, w);
        func_8AF02F18(ptr);
        func_8AC00738();
    }
    return 0;
}
/* mkdraft:func_8AF20ED0 end */

void func_8AF20F64(F44ListObject *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4,
                    u8 arg5, u8 arg6, u8 arg7, u8 arg8, u8 arg9, u8 arg10,
                    s32 arg11, s32 arg12, const F44ListBody *arg13) {
    arg0->unk_18 = arg1;
    arg0->x = arg2;
    arg0->y = arg3;
    arg0->unk_10 = arg4;
    arg0->colors[0] = arg5;
    arg0->colors[1] = arg6;
    arg0->colors[2] = arg7;
    arg0->colors[3] = arg8;
    arg0->colors[4] = arg9;
    arg0->colors[5] = arg10;
    arg0->kind = arg11;
    arg0->unk_14 = -1;
    arg0->unk_1C = arg12;
    arg0->body = *arg13;
}

void func_8AF20FF8(UiNode *arg0, F44ListObject *destination) {
    F44ListBody packet;
    UiNode *node;
    F44ListBody *settings;
    s32 x;
    s32 y;

    node = arg0;
    settings = &packet;
    x = node->x;
    y = node->y;
    _bzero(settings, sizeof(packet));
    settings->grid.width = node->width;
    settings->grid.height = node->height;
    settings->grid.speed = 13;
    settings->grid.columnStep = 85;
    settings->grid.rowStep = 65;
    settings->grid.columns = 3;
    settings->grid.visibleRows = 2;
    settings->grid.scroll = 0;
    settings->grid.targetScroll = 0;
    settings->grid.column = 0;
    settings->grid.cursorRow = 0;
    settings->grid.moving = 0;
    settings->grid.unk_3E = 1;
    settings->grid.left = 5;
    settings->grid.top = 0;
    settings->grid.cellTop = 65;
    func_8AF20F64(destination, 10, x, y, 8, 0, 0, 0, 100, 100, 100, 4, 11, settings);
}

/* mkdraft:func_8AF210FC begin */
// PORT: func_8AC06570 is declared in fragment43.h
// PORT: Fragment44_InitializeScrollList is declared in fragment44.h

void func_8AF210FC(s16 arg0) {
    F44ListObject *ptr;

    D_8AF3A008 = arg0;
    switch (D_8AF3A008) {
    case 0:
        func_8AF20FF8(D_8AF3A000, D_8AF279B0);
        Fragment44_InitializeScrollList(D_8AF279B0, D_8AF39A00, &D_8AF2BE28, 0x494C5331);
        ptr = D_8AF279B0;
        ptr->body.grid.mode = 1;
        func_8AC06570(&D_8AF39FE0, (s16)ptr->body.grid.count, 0x41, 3, 2, 0xA); // PORT: low half of the word
        break;
    case 1:
        func_8AF20FF8(D_8AF3A004, &D_8AF279B0[1]);
        Fragment44_InitializeScrollList(&D_8AF279B0[1], D_8AF39C00, &D_8AF2BE48, 0x494C5332);
        ptr = &D_8AF279B0[1];
        ptr->body.grid.mode = 1;
        func_8AC06570(&D_8AF39FF0, (s16)ptr->body.grid.count, 0x41, 3, 2, 0xA); // PORT: low half of the word
        break;
    }
}
/* mkdraft:func_8AF210FC end */

// Sets up the screen's archive (overlay 0x8A): clears the work buffers, looks up its
// nodes and clip tables, prints the two-digit value from D_8AF37799 and shows the panels.
void func_8AF2123C(void) {
    extern UiNode *D_8AF3A04C;
    // PORT: func_8AF00504 is declared in fragment44.h
    // PORT: func_8AF003A8 is declared in fragment44.h
    // PORT: func_8AC06E98 is declared in fragment43.h
    /* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
    // PORT: UiNode_SetCallback is declared in 4EE50.h
    /* PORT: func_8AC05ED4 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
    // PORT: func_8AC02C80 is declared in fragment43.h
    extern void func_8AF1E32C(void *, u8);
    extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
    // PORT: func_8004C54C is declared in port_types.h
    // PORT: Text_GetString is declared in port_types.h
    UiNode *archive;
    UiNode *n;
    void *r; // PORT: a pointer (was 32-bit)
    UiNode *a;
    UiNode *b;
    u8 packed;
    u8 tens;
    u8 ones;
    void *tensText; // PORT: a pointer (was 32-bit)
    s32 onesChar;
    s32 tensChar;

    _bzero(D_8AF279B0, 2 * sizeof(F44ListObject) + 0x100);
    _bzero(&D_8AF39FE0, sizeof(MenuScrollState));
    _bzero(&D_8AF39FF0, sizeof(MenuScrollState));
    func_8AF00504(0x8A);
    archive = func_8AF003A8(0x8A);
    D_8AF3A04C = archive;
    func_8AC06E98(archive);
    D_8AF3A000 = func_8AC06D8C(D_8AF3A04C, 0x77695F31);
    UiNode_SetCallback(D_8AF3A000, func_8AF20ED0, D_8AF279B0);
    D_8AF3A004 = func_8AC06D8C(D_8AF3A04C, 0x77695F32);
    UiNode_SetCallback(D_8AF3A004, func_8AF20ED0, &D_8AF279B0[1]);
    D_8AF3A03C = func_8AC06D8C(D_8AF3A04C, 0x79613175);
    D_8AF3A040 = func_8AC06D8C(D_8AF3A04C, 0x79613173);
    D_8AF3A044 = func_8AC06D8C(D_8AF3A04C, 0x79613275);
    D_8AF3A048 = func_8AC06D8C(D_8AF3A04C, 0x79613273);
    func_8AC05ED4(D_8AF3A04C, 0x79613175, &D_8AF39E00);
    func_8AC05ED4(D_8AF3A04C, 0x79613173, &D_8AF39E78);
    func_8AC05ED4(D_8AF3A04C, 0x79613275, &D_8AF39EF0);
    func_8AC05ED4(D_8AF3A04C, 0x79613273, &D_8AF39F68);
    D_8AF3A03C->status &= 0xFFFE;
    D_8AF3A040->status &= 0xFFFE;
    D_8AF3A044->status &= 0xFFFE;
    D_8AF3A048->status &= 0xFFFE;
    func_8AC02C80(D_8AF3A04C, 0x725F6C5F, 0x725F725F, D_8AF3A010);
    packed = func_8AF01654(D_8AF37799);
    tens = (packed & 0xF0) >> 4;
    ones = packed & 0xF;
    func_8AF1E32C(D_8AF39A00, tens);
    func_8AF1E32C(D_8AF39C00, ones);
    r = Species_GetName(D_8AF37798);
    func_8004C54C(0x19, r);
    n = func_8AC06D8C(D_8AF3A04C, 0x736C6966);
    UI_TEXT(n)->archive = 0x3B;
    UI_TEXT(n)->entry = 0x104;
    n->status &= 0xFFFD;
    tensChar = tens + 0xEB;
    tensText = Text_GetString(0x3B, tensChar);
    onesChar = ones + 0xEB;
    r = Text_GetString(0x3B, onesChar);
    sprintf((char *)&D_8AF279B0[2], "%s/%s", tensText, r);
    func_8004C54C(0x44, &D_8AF279B0[2]);
    a = func_8AC06D8C(D_8AF3A04C, 0x67755F31);
    UI_TEXT(a)->archive = 0x3B;
    UI_TEXT(a)->entry = tensChar;
    b = func_8AC06D8C(D_8AF3A04C, 0x67755F32);
    UI_TEXT(b)->archive = 0x3B;
    UI_TEXT(b)->entry = onesChar;
    n->status |= 2;
    D_8AF3A000->status |= 1;
    D_8AF3A03C->status |= 1;
    D_8AF3A040->status |= 1;
    D_8AF3A004->status |= 1;
    D_8AF3A044->status |= 1;
    D_8AF3A048->status |= 1;
    func_8AF210FC(0);
    func_8AF210FC(1);
    D_8AF3A008 = 0;
}

// Not referenced by code (debug strings); they follow func_8AF2123C's format string in .rodata.
const char D_8AF2A1EC[] = "ogSetPage_EGG_NAME_S2() end.\n";
const char D_8AF2A20C[] = "";
const char D_8AF2A210[] = "===== TRAINER CLASS =====\n";
const char D_8AF2A22C[] = "===== JIMREADER CLASS =====\n";
const char D_8AF2A24C[] = "===== SITENNOU CLASS =====\n";
const char D_8AF2A268[] = "===== HANABI 1  hantei_1 = %d\n";
const char D_8AF2A288[] = "/////// HANABI 1 !!!!  //////////\n";
const char D_8AF2A2AC[] = "pane_msg1 = 0x%08x\n";
const char D_8AF2A2C0[] = "result: Player Win !\n";
const char D_8AF2A2D8[] = "result: Com Win !\n";
const char D_8AF2A2EC[] = "old_hantei = %d\n";
const char D_8AF2A300[] = "write to flash. com[%d]< hantei_1 %d >   hantei_2 %d\n";
const char D_8AF2A338[] = "OG_BATTLE_MODE_RETURN_WIN2: orgClearFlg = %d  ClassFlag = %d\n";
const char D_8AF2A378[] = "Battle start! class %d trainer(%d)\n";
const char D_8AF2A39C[] = "jump Hint step 1\n";
const char D_8AF2A3B0[] = "jump Hint step 2\n";
const char D_8AF2A3C4[] = "jump Hint step 3\n";
const char D_8AF2A3D8[] = "jump Hint end \n";

/* mkdraft:func_8AF21610 begin */
// PORT: func_8AC0602C is declared in fragment43.h
// PORT: func_8AC060E4 is declared in fragment43.h
// PORT: func_8AC0686C is declared in fragment43.h
extern void func_8AF00130(s32);


s16 func_8AF21610(void) {
    s16 result = 0x1B;
    F44ListObject *ptr;
    s32 state;
    s32 temp;

    state = D_8AF3A008;
    switch (state) {
    case 0:
        ptr = D_8AF279B0;
        temp = func_8AF0326C(ptr);
        func_8AC0602C(&D_8AF39E00, D_8AF2BDC6, 1);
        func_8AC060E4(&D_8AF39E78, D_8AF2BDC6, 1);
        func_8AC0602C(&D_8AF39EF0, D_8AF2BDC6, 0);
        func_8AC060E4(&D_8AF39F68, D_8AF2BDC6, 0);
        func_8AC0686C(&D_8AF39FE0, ptr->body.grid.row);
        break;
    case 1:
        ptr = &D_8AF279B0[1];
        temp = func_8AF0326C(ptr);
        func_8AC0602C(&D_8AF39EF0, D_8AF2BDC6, 1);
        func_8AC060E4(&D_8AF39F68, D_8AF2BDC6, 1);
        func_8AC0602C(&D_8AF39E00, D_8AF2BDC6, 0);
        func_8AC060E4(&D_8AF39E78, D_8AF2BDC6, 0);
        func_8AC0686C(&D_8AF39FF0, ptr->body.grid.row);
        break;
    default:
        temp = 0;
        break;
    }
    if (temp == 0) {
        if ((D_8AF3A008 == 0) && (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x100)) {
            func_8AF00130(1);
            D_8AF3A008 = 1;
        } else if ((D_8AF3A008 == 1) && (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x200)) {
            func_8AF00130(1);
            D_8AF3A008 = 0;
        } else if (*(u16 *)(((u8 *)D_8AF263C0) + 8) & 0x4000) {
            func_8AF00130(3);
            D_8AF3A008 = -1;
            result = 0x18;
            D_8AF3A03C->status &= 0xFFFE;
            D_8AF3A040->status &= 0xFFFE;
            D_8AF3A044->status &= 0xFFFE;
            D_8AF3A048->status &= 0xFFFE;
        }
    }
    return result;
}
/* mkdraft:func_8AF21610 end */

void func_8AF21864(void) {
    F44ListObject *base;

    base = D_8AF279B0;
    if (func_8AC06800(&D_8AF39FE0, base->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF39E00);
    }
    if (func_8AC06834(&D_8AF39FE0, base->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF39E78);
    }
    if (D_8AF3A008 == 0) {
        Ui_DrawGoldCorners(base->x, base->y, 255, 195);
    }
    base = &D_8AF279B0[1];
    if (func_8AC06800(&D_8AF39FF0, base->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF39EF0);
    }
    if (func_8AC06834(&D_8AF39FF0, base->body.grid.row) != 0) {
        func_8AC05F00(&D_8AF39F68);
    }
    if (D_8AF3A008 == 1) {
        Ui_DrawGoldCorners(base->x, base->y, 255, 195);
    }
}

/* mkdraft:func_8AF21960 begin */

// Pulses the button image the player is asked to press on the Skill Test screens: a sine between 0.7 and 1.3 of its size,
// one period every 8 calls; arg1 is the angle.
// PORT: typed (was the N64 offsets 0x40 and 0x44). On the host those are the image node's colors, so the scale never
// changed and the floats were written over the button's prim and env colors.
void func_8AF21960(F43_49A8State *arg0, u16 *arg1) {
    f32 scale;
    u16 temp_v0;

    temp_v0 = *arg1;
    scale = 0.3f;
    // karodo: empty block. Its line boundary keeps the 1.0f materialization attributed
    // here instead of uopt's entry constant pool, so as1 schedules it next to the multiplies.
    if (arg0) {
    }
    arg0->scaleX = D_80088E50[temp_v0 >> 4] * scale + 1.0f;
    arg0->scaleY = D_80088E50[temp_v0 >> 4] * scale + 1.0f;
    temp_v0 += 0x2000;
    *arg1 = temp_v0;
}
/* mkdraft:func_8AF21960 end */

s32 func_8AF219B4(s32 arg0, UiNode *arg1) {
    struct { s16 x; s16 y; } pos;
    s16 x;
    s16 y;
    s16 index;
    struct unk_D_8AF279F0 *record;
    s32 texture;
    UiNode *node;
    index = (s16)(intptr_t)arg1->userData;
    record = &D_8AF3A198[index];
    switch (arg0) {
    case 0:
        node = record->nodes[4];
        node->status &= ~1;
        memcpy(UI_IMAGE(record->nodes[4])->primColor, UI_PANEL(D_8AF3A124)->fillColor, 4);
        break;
    case 1:
        UiTree_GetDrawOrigin(&pos.x);
        x = pos.x;
        x += arg1->x;
        y = pos.y;
        y += arg1->y;
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        texture = record->picture[0];
        if (index == D_8AF3A082 && record->status == 1) texture = record->picture[1];
        Texture_Draw(x, y, record->textures[texture], 0, 0);
        switch (*(u16 *)&D_8AF3A080) {
        case 9:
            node = record->nodes[4];
            node->status |= 1;
            break;
        case 0:
            if (index == D_8AF3A082) {
                node = record->nodes[4];
                node->status |= 1;
                Ui_DrawSelectionCorners(x, y, 64, 64, 255, 255, 0, 1);
            } else {
                node = record->nodes[4];
                node->status &= ~1;
            }
            break;
        case 3: case 4: case 5: case 6: case 7:
            if (index == D_8AF3A082) {
                node = record->nodes[4];
                node->status |= 1;
            } else {
                node = record->nodes[4];
                node->status &= ~1;
            }
            break;
        default:
            node = record->nodes[4];
            node->status &= ~1;
            break;
        }
        break;
    }
    return 0;
}
s16 func_8AF21C04(void) {
    NodeA1FC *entry = D_8AF2BDD8;
    s16 result;

    switch (entry->unk_00) {
        case 0:
            result = 0;
            break;
        case 1:
            result = 7;
            break;
        case 2:
            result = 0xC;
            break;
        default:
            result = 0;
            break;
    }
    result += entry->unk_01;
    return result;
}

void func_8AF21C58(void) {
    struct unk_D_8AF279F0 *record = &D_8AF3A198[D_8AF3A082];
    s16 mode = record->status;

    switch (mode) {
    case 1:
        D_8AF3A0B0->status |= 2;
        D_8AF3A0B4->status &= ~2;
        break;
    case 2:
        D_8AF3A0B0->status &= ~2;
        D_8AF3A0B4->status |= 2;
        break;
    default:
        D_8AF3A0B0->status &= ~2;
        D_8AF3A0B4->status &= ~2;
        break;
    }
}

/* mkdraft:func_8AF21D14 begin */
extern u8 func_80054410(s32 arg0);

void func_8AF21D14(void) {
    s16 value;
    struct unk_D_8AF279F0 *entry;

    D_8AF2BDD8->unk_01 = (u8) D_8AF3A082;
    value = func_8AF21C04();
    UI_TEXT(D_8AF3A094)->entry = value + 0xBA;
    entry = &D_8AF3A198[D_8AF3A082];
    if (entry->status == 1) {
        UiColor_Set(UI_TEXT(D_8AF3A094)->color, 0xC8C8C8FF);
        UiColor_Set(UI_TEXT(D_8AF3A094)->color2, 0xC8C8C8FF);
    } else {
        UiColor_Set(UI_TEXT(D_8AF3A094)->color, -1);
        UiColor_Set(UI_TEXT(D_8AF3A094)->color2, -1);
    }
    if (D_8AF2BA6E == 1) {
        switch (D_8AF3A174) {
        case 1:
            UI_TEXT(D_8AF3A08C)->entry = (value * 10) + 3;
            break;
        case 2:
            UI_TEXT(D_8AF3A08C)->entry = (value * 10) + 6;
            break;
        default:
        case 3:
            UI_TEXT(D_8AF3A08C)->entry = (value * 10) + 8;
            break;
        }
    } else {
        switch (func_80054410(value)) {
        case 1:
            UI_TEXT(D_8AF3A08C)->entry = (value * 10) + 1;
            break;
        case 2:
            UI_TEXT(D_8AF3A08C)->entry = (value * 10) + 2;
            break;
        default:
        case 3:
            UI_TEXT(D_8AF3A08C)->entry = value * 10;
            break;
        }
    }
    func_8AF21C58();
}
/* mkdraft:func_8AF21D14 end */

void func_8AF21EE0(void) {
    s16 temp_v0;
    D_8AF2BDD8->unk_01 = (u8)D_8AF3A082;
    temp_v0 = func_8AF21C04();
    switch (D_8AF3A176) {
    case 4:
        UI_TEXT(D_8AF3A090)->entry = (s16)(((temp_v0 * 5) * 2) + 4);
        return;
    case 5:
        UI_TEXT(D_8AF3A090)->entry = (s16)(((temp_v0 * 5) * 2) + 5);
        return;
    case 6:
        UI_TEXT(D_8AF3A090)->entry = (s16)(((temp_v0 * 5) * 2) + 7);
        return;
    case 7:
    default:
        UI_TEXT(D_8AF3A090)->entry = (s16)(((temp_v0 * 5) * 2) + 9);
        return;
    }
}

extern u8 Save_GetAcademySectionClearFlag(s32);
void func_8AF21FBC(s16 arg0) {
    s32 i;
    s16 flags[6];
    s16 *flag;

    i = 0;
    flag = flags;
    do {
        *flag = Save_GetAcademySectionClearFlag(i);
        i++;
        flag++;
    } while (i != 6);
    switch (arg0) {
    case 1:
        UI_TEXT(D_8AF3A090)->entry = 226;
        break;
    case 2:
        if ((flags[2] == 1) && (flags[5] == 1)) {
            UI_TEXT(D_8AF3A090)->entry = 230;
        } else if (flags[2] == 1) {
            UI_TEXT(D_8AF3A090)->entry = 229;
        } else if ((flags[1] == 1) && (flags[4] == 1)) {
            UI_TEXT(D_8AF3A090)->entry = 228;
        } else if ((flags[0] == 1) && (flags[3] == 1)) {
            UI_TEXT(D_8AF3A090)->entry = 228;
        } else {
            UI_TEXT(D_8AF3A090)->entry = 227;
        }
        break;
    }
    UI_TEXT(D_8AF3A098)->entry = 242;
}

// PORT: func_8AF00504 is declared in fragment44.h
// PORT: func_8AF003A8 is declared in fragment44.h
UiNode *func_8AF220E8(void) {
    UiNode *sp1C;
    u8 temp_v0 = D_8AF2BDD8->unk_00;
    switch (temp_v0) {
    case 0:
        D_8AF3A19C = 7;
        D_8AF3A198 = D_8AF279F0;
        func_8AF00504(0x51);
        sp1C = func_8AF003A8(0x51);
        break;
    case 1:
        D_8AF3A19C = 5;
        D_8AF3A198 = D_8AF27BCC;
        func_8AF00504(0x47);
        sp1C = func_8AF003A8(0x47);
        break;
    case 2:
        D_8AF3A19C = 4;
        D_8AF3A198 = D_8AF27D20;
        func_8AF00504(0x3C);
        sp1C = func_8AF003A8(0x3C);
        break;
    }
    return sp1C;
}

void func_8AF221C4(void) {
    D_8AF3A160->status &= ~1;
    D_8AF3A164->status &= ~1;
    D_8AF3A168->status &= ~1;
    if (D_8AF3A080 == 3) {
        switch (D_8AF3A140) {
            case 0:
                D_8AF3A160->status |= 1;
                break;
            case 1:
                D_8AF3A164->status |= 1;
                break;
            case 2:
                D_8AF3A168->status |= 1;
                break;
        }
    }
}

s32 func_8AF2228C(void) {
    struct unk_D_8AF279F0 *entry;
    u8 *party;
    s32 result;
    s32 a, b, c, x, y, z;

    result = 0;
    entry = &D_8AF3A198[D_8AF3A082];
    a = entry->species[0];
    b = entry->species[1];
    c = entry->species[2];
    party = (u8 *)D_8AF2BDD8->next;
    x = party[0x18];
    y = party[US_JP(0x70, 0x6C)];
    party += US_JP(0xC8, 0xC0); // FAKE
    z = *party;
    if (x == a && y == b && z == c) {
        result = 1;
    }
    if (x == a && y == c && z == b) {
        result = 1;
    }
    if (x == b && y == a && z == c) {
        result = 1;
    }
    if (x == b && y == c && z == a) {
        result = 1;
    }
    if (x == c && y == a && z == b) {
        result = 1;
    }
    if (x == c && y == b && z == a) {
        result = 1;
    }
    return result;
}

s32 func_8AF22384(void) {
    u8 *entry = (u8 *)D_8AF2BDD8->next;
    s32 first = *(u16 *)(entry + 0x3E);
    s32 second = *(u16 *)(entry + US_JP(0x96, 0x92));
    s32 third;
    entry += US_JP(0xC8, 0xC0);
    third = *(u16 *)(entry + 0x26);
    if ((first > 0) && (second > 0) && (third > 0)) {
        return 1;
    }
    return 0;
}

/* mkdraft:func_8AF223C8 begin */
extern u8 func_80054410(s32 arg0);

s32 func_8AF223C8(void) {
    s16 ret;
    s16 count;
    s32 i;
    s32 mode;
    struct unk_D_8AF279F0 *entry;

    mode = 0;
    count = 0;
    if (D_8AF2BDD8->unk_00 == 1) {
        mode = 7;
    } else if (D_8AF2BDD8->unk_00 == 2) {
        mode = 0xC;
    }
    entry = D_8AF3A198;
    i = 0;
    if (D_8AF3A19C > 0) {
        do {
            ret = func_80054410(mode + i);
            entry->status = ret;
            if ((D_8AF3A148 != 0) && (i == D_8AF3A14C)) {
                entry->nodes[0]->status &= ~2;
                entry->nodes[1]->status &= ~2;
                if (ret == 1) {
                    count += 1;
                }
            } else {
                switch (ret) {
                case 1:
                    entry->nodes[0]->status |= 2;
                    count += 1;
                    entry->nodes[1]->status &= ~2;
                    break;
                case 2:
                    entry->nodes[0]->status &= ~2;
                    entry->nodes[1]->status |= 2;
                    break;
                default:
                    entry->nodes[0]->status &= ~2;
                    entry->nodes[1]->status &= ~2;
                    break;
                }
            }
            i += 1;
            entry++;
        } while (i < D_8AF3A19C);
    }
    return count;
}
/* mkdraft:func_8AF223C8 end */

extern void Save_CommitTypedRecord(s32, s32);
extern void Save_SetAcademySectionClearFlag(s32, s32);
extern void Save_FlushBank(s32);

void func_8AF22594(void) {
    if (func_8AF223C8() >= D_8AF3A19C) {
        D_8AF3A144 = Save_GetAcademySectionClearFlag(D_8AF2BDD8->unk_00);
        Save_SetAcademySectionClearFlag(D_8AF2BDD8->unk_00, 1);
        Save_CommitTypedRecord(0x13, 0);
        Save_FlushBank(3);
    }
}

// PORT: func_8AC07AF4 is declared in fragment43.h
// PORT: Text_GetString is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
extern void Audio_PlayMusic(s32);
extern void func_8AF00130(s32);
void func_8AF22608(s16 arg0) {
    s32 pad[1]; // FAKE
    D_8AF3A080 = arg0;
    D_8AF3A140 = 0;
    D_8AF3A142 = 0;
    switch (*(u16 *)&D_8AF3A080) {
        case 0:
            func_8AF21D14();
            D_8AF3A08C->status |= 2;
            D_8AF3A090->status &= ~2;
            D_8AF3A094->status |= 2;
            D_8AF3A098->status &= ~2;
            D_8AF3A0BC->status &= ~1;
            D_8AF3A0C0->status |= 1;
            D_8AF3A0A0->status &= ~2;
            D_8AF3A09C->status &= ~2;
            D_8AF3A0B8->status &= ~1;
            D_8AF3A150->status &= ~1;
            D_8AF3A124->status |= 1;
            D_8AF3A154->status &= ~1;
            D_8AF3A134->status &= ~1;
            D_8AF3A138->status &= ~1;
            D_8AF3A13C->status &= ~1;
            D_8AF3A0A4->status &= ~2;
            D_8AF3A0A8->status &= ~2;
            D_8AF3A0AC->status &= ~2;
            break;
        case 1:
            D_8AF3A08C->status &= ~2;
            D_8AF3A090->status &= ~2;
            D_8AF3A094->status &= ~2;
            D_8AF3A098->status &= ~2;
            D_8AF3A0BC->status |= 1;
            D_8AF3A0C0->status &= ~1;
            D_8AF3A0B8->status &= ~1;
            D_8AF3A150->status |= 1;
            D_8AF3A124->status &= ~1;
            D_8AF3A154->status &= ~1;
            D_8AF3A128->status |= 2;
            D_8AF3A12C->status &= ~2;
            D_8AF3A130->status &= ~2;
            D_8AF3A13C->status |= 1;
            D_8AF3A134->status &= ~1;
            break;
        case 2:
            D_8AF3A08C->status &= ~2;
            D_8AF3A090->status &= ~2;
            D_8AF3A094->status &= ~2;
            D_8AF3A098->status &= ~2;
            D_8AF3A0BC->status |= 1;
            D_8AF3A0C0->status &= ~1;
            D_8AF3A0B8->status &= ~1;
            D_8AF3A150->status &= ~1;
            D_8AF3A124->status &= ~1;
            D_8AF3A154->status &= ~1;
            D_8AF3A128->status &= ~2;
            D_8AF3A12C->status |= 2;
            D_8AF3A130->status |= 2;
            D_8AF3A13C->status |= 1;
            D_8AF3A134->status &= ~1;
            break;
        case 4:
        case 6:
            func_8AF21D14();
            D_8AF3A08C->status |= 2;
            D_8AF3A090->status &= ~2;
            D_8AF3A094->status |= 2;
            D_8AF3A098->status &= ~2;
            D_8AF3A0BC->status &= ~1;
            D_8AF3A0C0->status &= ~1;
            D_8AF3A0B8->status &= ~1;
            D_8AF3A150->status &= ~1;
            D_8AF3A124->status |= 1;
            D_8AF3A154->status &= ~1;
            D_8AF3A13C->status &= ~1;
            D_8AF3A134->status &= ~1;
            D_8AF3A0A4->status &= ~2;
            D_8AF3A0A8->status &= ~2;
            D_8AF3A0AC->status &= ~2;
            if (D_8AF3A174 == 1) {
                if (func_8AC07AF4(0x140, 0xC8, D_8AF279C4, D_8AF279C8) != 0) {
                    func_8AF00130(0xCE);
                }
                Audio_PlayMusic(0x49);
                D_8AF3A194 = 1;
            }
            break;
        case 5:
        case 7:
            D_8AF3A08C->status |= 2;
            D_8AF3A090->status |= 2;
            D_8AF3A094->status |= 2;
            D_8AF3A098->status &= ~2;
            D_8AF3A0BC->status &= ~1;
            D_8AF3A0C0->status &= ~1;
            D_8AF3A0A0->status &= ~2;
            D_8AF3A09C->status &= ~2;
            D_8AF3A0B8->status |= 1;
            D_8AF3A150->status |= 1;
            D_8AF3A124->status |= 1;
            D_8AF3A154->status &= ~1;
            D_8AF3A13C->status &= ~1;
            D_8AF3A134->status &= ~1;
            D_8AF3A138->status |= 1;
            D_8AF3A0A4->status &= ~2;
            D_8AF3A0A8->status &= ~2;
            D_8AF3A0AC->status &= ~2;
            break;
        case 8:
            D_8AF3A08C->status |= 2;
            D_8AF3A090->status |= 2;
            D_8AF3A094->status |= 2;
            D_8AF3A098->status &= ~2;
            D_8AF3A0BC->status &= ~1;
            D_8AF3A0C0->status &= ~1;
            D_8AF3A0A0->status &= ~2;
            D_8AF3A09C->status &= ~2;
            D_8AF3A0B8->status |= 1;
            D_8AF3A150->status |= 1;
            D_8AF3A124->status &= ~1;
            D_8AF3A154->status &= ~1;
            D_8AF3A13C->status &= ~1;
            D_8AF3A134->status &= ~1;
            D_8AF3A138->status |= 1;
            D_8AF3A0A4->status &= ~2;
            D_8AF3A0A8->status &= ~2;
            D_8AF3A0AC->status &= ~2;
            func_8AF21FBC(1);
            break;
        case 10:
            D_8AF3A08C->status &= ~2;
            D_8AF3A090->status |= 2;
            D_8AF3A094->status &= ~2;
            D_8AF3A098->status &= ~2;
            D_8AF3A0BC->status &= ~1;
            D_8AF3A0C0->status &= ~1;
            D_8AF3A0B0->status &= ~2;
            D_8AF3A0B4->status &= ~2;
            D_8AF3A0A0->status &= ~2;
            D_8AF3A09C->status &= ~2;
            D_8AF3A0B8->status |= 1;
            D_8AF3A150->status |= 1;
            D_8AF3A124->status &= ~1;
            D_8AF3A154->status &= ~1;
            D_8AF3A13C->status &= ~1;
            D_8AF3A134->status &= ~1;
            D_8AF3A138->status |= 1;
            D_8AF3A0A4->status &= ~2;
            D_8AF3A0A8->status &= ~2;
            D_8AF3A0AC->status &= ~2;
            func_8AF21FBC(2);
            break;
        case 9:
            D_8AF3A08C->status &= ~2;
            D_8AF3A090->status |= 2;
            D_8AF3A094->status &= ~2;
            D_8AF3A098->status |= 2;
            D_8AF3A0BC->status &= ~1;
            D_8AF3A0C0->status &= ~1;
            D_8AF3A0B0->status &= ~2;
            D_8AF3A0B4->status &= ~2;
            D_8AF3A0A0->status &= ~2;
            D_8AF3A09C->status &= ~2;
            D_8AF3A0B8->status &= ~1;
            D_8AF3A150->status &= ~1;
            D_8AF3A124->status |= 1;
            D_8AF3A154->status &= ~1;
            D_8AF3A13C->status &= ~1;
            D_8AF3A134->status &= ~1;
            D_8AF3A0A4->status &= ~2;
            D_8AF3A0A8->status &= ~2;
            D_8AF3A0AC->status &= ~2;
            break;
        case 3:
            D_8AF3A08C->status |= 2;
            D_8AF3A090->status &= ~2;
            D_8AF3A094->status |= 2;
            D_8AF3A098->status &= ~2;
            D_8AF3A0BC->status &= ~1;
            D_8AF3A0C0->status &= ~1;
            D_8AF3A0B8->status |= 1;
            D_8AF3A150->status |= 1;
            D_8AF3A124->status |= 1;
            D_8AF3A154->status &= ~1;
            D_8AF3A13C->status &= ~1;
            D_8AF3A134->status &= ~1;
            D_8AF3A138->status &= ~1;
            D_8AF3A0A0->status |= 2;
            D_8AF3A09C->status &= ~2;
            D_8AF3A090->status &= ~2;
            D_8AF3A0A4->status |= 2;
            D_8AF3A0A8->status |= 2;
            D_8AF3A0AC->status |= 2;
            func_8AF21EE0();
            D_8AF3A140 = 0;
            func_8004C54C(0xC, Text_GetString(0x38, func_8AF21C04() + 0xBA));
            break;
    }
}

extern void ResourceManager_LoadTextureFile(s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void Font_ClearItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroupAsset(s32 index, void *asset, void *callback, s32 arg3); // PORT: pointers (47580.h)
// PORT: func_8AC07A8C is declared in fragment43.h
/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c
// PORT: func_8AC06400 is declared in fragment43.h
// PORT: func_8AC02C80 is declared in fragment43.h
// PORT: UiNode_SetCallback is declared in 4EE50.h
extern u8* ResourceManager_LoadTrainerImage(u8* destination, s32 id, s32 index);// PORT: as defined in game/src/4CC20.c
// PORT: func_8AC0080C is declared in fragment43.h
// PORT: func_8AC006F4 is declared in fragment43.h
extern void func_80054488(s32, u8);

// Setup for window 31, opened by the fragment 44 menu dispatcher (case 31 in
// fragment44_1EE290.c). Loads this window's assets from the archive returned by
// func_8AF220E8 by four-character tag. For each of the D_8AF3A19C 0x44-byte records
// at D_8AF3A198, it resolves the three tags stored at +4/+8/+0xC and the per-index
// 'ff_N'/'fb_N' assets, registers func_8AF219B4 on the third asset, and caches
// three ResourceManager_LoadTrainerImage lookups for the record's halfword id. The starting record
// D_8AF3A082 comes from the caller's object (kind 1), D_8AF3A084 (when D_8AF26564
// is set) or 0.
//@src/fragments/44/fragment44_1EE290.c
void func_8AF233B4(void) {
    UiNode *archive;
    struct unk_D_8AF279F0 *entry;
    s32 i;
    s16 slot;
    UiNodeCallback callback;
    s16 result;

    D_8AF3A148 = 0;
    ResourceManager_LoadTextureFile(147);
    func_8AC07A8C();
    ResourceManager_LoadTextureFile(187);
    ResourceManager_LoadTextureFile(50);
    Font_ClearItemGroups(D_8AF3A050, 3);
    Font_SetItemGroups(D_8AF3A050, 3);
    Font_SetItemGroupAsset(0, ResourceManager_GetTexture(187, 0), 0, 0);
    Font_SetItemGroupAsset(1, ResourceManager_GetTexture(187, 1), 0, 0);
    Font_SetItemGroupAsset(2, ResourceManager_GetTexture(50, 1), 0, 0);
    archive = func_8AF220E8();
    D_8AF3A08C = func_8AC06D8C(archive, 'msg1');
    UI_TEXT(D_8AF3A08C)->archive = 56;
    D_8AF3A090 = func_8AC06D8C(archive, 'msg2');
    D_8AF3A094 = func_8AC06D8C(archive, 'name');
    D_8AF3A098 = func_8AC06D8C(archive, 'endd');
    D_8AF3A09C = func_8AC06D8C(archive, 'true');
    D_8AF3A0A0 = func_8AC06D8C(archive, 'shob');
    D_8AF3A0A4 = func_8AC06D8C(archive, 'yes1');
    D_8AF3A0A8 = func_8AC06D8C(archive, 'no01');
    D_8AF3A0AC = func_8AC06D8C(archive, 'no02');
    D_8AF3A128 = func_8AC06D8C(archive, 'mes0');
    D_8AF3A12C = func_8AC06D8C(archive, 'mes1');
    D_8AF3A130 = func_8AC06D8C(archive, 'mes2');
    D_8AF3A13C = func_8AC06D8C(archive, 'Abtn');
    D_8AF3A134 = func_8AC06D8C(archive, 'AAAA');
    D_8AF3A138 = func_8AC06D8C(archive, 'aaaa');
    func_8AC05E40(archive, 'Abtn', D_8AF3A220);
    func_8AC06400(D_8AF3A220, D_8AF3A13C);
    func_8AC05E40(archive, 'AAAA', D_8AF3A298);
    func_8AC06400(D_8AF3A298, D_8AF3A134);
    func_8AC05E40(archive, 'aaaa', D_8AF3A310);
    func_8AC06400(D_8AF3A310, D_8AF3A138);
    D_8AF3A0B0 = func_8AC06D8C(archive, 'nmST');
    D_8AF3A0B4 = func_8AC06D8C(archive, 'nmRV');
    D_8AF3A0B8 = func_8AC06D8C(archive, 'swin');
    D_8AF3A0BC = func_8AC06D8C(archive, 'stme');
    D_8AF3A0C0 = func_8AC06D8C(archive, 'strt');
    D_8AF3A150 = func_8AC06D8C(archive, 'joba');
    D_8AF3A124 = func_8AC06D8C(archive, 'wind');
    D_8AF3A154 = func_8AC06D8C(archive, 'abtn');
    func_8AC05E40(archive, 'abtn', D_8AF3A1A8);
    func_8AC06400(D_8AF3A1A8, D_8AF3A154);
    func_8AC02C80(archive, 'r_l_', 'r_r_', D_8AF3A0C8);
    func_8AC02C80(archive, 'sanl', 'sanr', D_8AF3A0F8);
    entry = D_8AF3A198;
    callback = func_8AF219B4;
    for (i = 0; i < D_8AF3A19C; i++) {
        entry->nodes[0] = func_8AC06D8C(archive, entry->unk_04);
        entry->nodes[1] = func_8AC06D8C(archive, entry->unk_08);
        entry->nodes[2] = func_8AC06D8C(archive, entry->unk_0C);
        entry->nodes[3] = func_8AC06D8C(archive, i + 'ff_1');
        entry->nodes[4] = func_8AC06D8C(archive, i + 'fb_1');
        UiNode_SetCallback(entry->nodes[2], callback, (void *)(intptr_t)i);
        entry->textures[0] = ResourceManager_LoadTrainerImage(0, entry->id, 0);
        entry->textures[1] = ResourceManager_LoadTrainerImage(0, entry->id, 1);
        entry->textures[2] = ResourceManager_LoadTrainerImage(0, entry->id, 2);
        entry++;
    }
    D_8AF3A160 = func_8AC06D8C(archive, 'yub1');
    D_8AF3A164 = func_8AC06D8C(archive, 'yub2');
    D_8AF3A168 = func_8AC06D8C(archive, 'yub3');
    UiNode_SetCallback(D_8AF3A160, func_8AF013D8, 0);
    UiNode_SetCallback(D_8AF3A164, func_8AF013D8, 0);
    UiNode_SetCallback(D_8AF3A168, func_8AF013D8, 0);
    if (D_8AF2BA6E == 1) {
        D_8AF3A082 = D_8AF2BDD8->unk_01;
        func_8AF22608(0);
        func_8AC0080C(8);
    } else if (D_8AF26564 != 0) {
        D_8AF3A082 = D_8AF3A084;
        func_8AF22608(0);
        func_8AC0080C(4);
        func_8AC006F4();
        func_8AC00738();
    } else {
        D_8AF3A082 = 0;
        func_8AF22608(0);
    }
    D_8AF3A084 = 0;
    if ((D_8AF2BA6E == 1) && (D_8AF2BDD8->unk_02 != 0)) {
        D_8AF2BA6E = 0;
    }
    if (D_8AF2BA6E == 1) {
        D_8AF3A174 = 3;
        D_8AF3A176 = 7;
        switch (D_8AF2BDD8->next->unk_9C6) {
            case 0:
            case 4:
                if (func_8AF2228C() != 0) {
                    D_8AF3A174 = 1;
                    if (func_8AF22384() != 0) {
                        D_8AF3A176 = 4;
                    } else {
                        D_8AF3A176 = 5;
                    }
                } else {
                    D_8AF3A174 = 2;
                    D_8AF3A176 = 6;
                }
                func_8AF22608(4);
                break;
            default:
            case 1:
            case 2:
            case 3:
                func_8AF22608(6);
                break;
        }
        slot = func_8AF21C04();
        result = func_80054410(slot);
        if (result != 1) {
            if ((result != 2) && (D_8AF3A174 == 1)) {
                D_8AF3A148 = 1;
                D_8AF3A14C = slot;
            }
            // PORT: the N64 code passed byte 1 of the s16 result (its low byte, big-endian); the host's byte 1 is
            // the high byte (0), which saved every Skill Test win as unplayed: no cleared mark and never a star
            func_80054488(slot, (u8)D_8AF3A174);
            Save_CommitTypedRecord(19, 0);
            Save_FlushBank(3);
        }
    } else if (D_8AF2BA6E == 1) {
        // Unreachable: the preceding test already took every D_8AF2BA6E == 1 path.
        // It is kept because the original code tests and stores it.
        D_8AF2BA6E = 0;
    }
    func_8AF22594();
    func_8AF21D14();
    func_8AF21EE0();
    D_8AF3A170 = 0;
}

// PORT: func_8AC006B8 is declared in fragment43.h
void func_8AF23B38(void) {
    func_8AC006B8(56, 26, 584, 454);
}

#include "global.h"
#include "26850.h"
extern void Audio_PlayMusic(s32);
extern void func_8AF00130(s32);
// PORT: func_8AC07AF4 is declared in fragment43.h

// PORT: func_8AC006F4 is declared in fragment43.h
// PORT: func_8AC007FC is declared in fragment43.h
// PORT: func_8AC0080C is declared in fragment43.h
// PORT: func_8AC00824 is declared in fragment43.h

s16 func_8AF23B64(void)
{
  s16 var_v0;
  u8 *node;
  u16 temp_t0_unused;
  s16 temp_t2;
  s16 sp32;
  s32 temp_t0;
  u8 sp28[4];
  var_v0 = 0x1F;
  if (D_8AF2BDDC < 2)
  {
    goto label_1;
  }
  func_8AC007FC();
label_1:
  if (D_8AF2BA68 == 2)
  {
    return var_v0;
  }
  func_8AF221C4();
  switch (*(u16 *) (&D_8AF3A080))
  {
    case 0:
      node = D_8AF263C0;
      temp_t0 = *((u16 *) (node + 8));
      if (temp_t0 & 0x4000)
      {
        func_8AF00130(3);
        D_8AF2BA6E = 0;
        var_v0 = 0x24;
        break;
      }
      if (temp_t0 & 0x10)
      {
        func_8AF00130(0xC0);
        func_8AF22608(1);
        break;
      }
      if (temp_t0 & 0x8000)
      {
        func_8AF00130(0xC0);
        func_8AF22608(3);
        break;
      }
      node = D_8AF263C0;
      if (((*((u16 *) (node + 0xC))) & 0x200) && (D_8AF3A082 > 0))
      {
        func_8AF00130(1);
        D_8AF3A082 -= 1;
        D_8AF2BA6E = 0;
        func_8AF21D14();
      }
      else
        if ((*((u16 *) (node + 0xC))) & 0x100)
        {
          if (D_8AF3A082 < (D_8AF3A19C - 1))
          {
            func_8AF00130(1);
            D_8AF3A082 += 1;
            D_8AF2BA6E = 0;
            func_8AF21D14();
          }
        }
      break;

    case 1:
      func_8AF21960(D_8AF3A220, &D_8AF3A388);
      temp_t0 = *((u16 *) (((u8 *) D_8AF263C0) + 8));
      if (temp_t0 & 0x4000)
      {
        func_8AF00130(3);
        func_8AF22608(0);
        func_8AC00824();
      }
      else
        if (temp_t0 & 0x8000)
        {
          func_8AF00130(0xC1);
          func_8AF22608(2);
        }
      break;

    case 2:
      func_8AF21960(D_8AF3A220, &D_8AF3A38C);
      temp_t0 = *((u16 *) (((u8 *) D_8AF263C0) + 8));
      if (temp_t0 & 0x4000)
      {
        func_8AF00130(3);
        func_8AF22608(1);
      }
      else
        if (temp_t0 & 0x8000)
        {
          func_8AF00130(3);
          func_8AF22608(0);
          func_8AC00824();
        }
      break;

    case 4:
      if (D_8AF3A194 != 0)
      {
        if (Audio_GetPlayingNoteCount() == 0)
        {
          Audio_PlayMusic(7);
          D_8AF3A194 = 0;
          if (D_8AF3A148 != 0)
          {
            D_8AF3A148 = 0;
            func_8AF223C8();
            func_8AF21C58();
          }
        }
      }
      else
      {
        D_8AF3A154->status |= 1;
        func_8AF21960(D_8AF3A1A8, &D_8AF3A38C[1]);
        if ((*((u16 *) (((u8 *) D_8AF263C0) + 8))) & 0x8000)
        {
          func_8AF22608(5);
          func_8AF00130(0xC2);
        }
      }
      break;

    case 5:
      func_8AF21960(D_8AF3A310, &D_8AF3A390);
      if ((*((u16 *) (((u8 *) D_8AF263C0) + 8))) & 0x8000)
      {
        func_8AF00130(0xC2);
        Save_GetAcademySectionClearFlag(D_8AF2BDD8->unk_00);
        if (((*(u8 *) (&D_8AF3A144)) == 0) && (Save_GetAcademySectionClearFlag(D_8AF2BDD8->unk_00) == 1) && (D_8AF3A174 == 1))
        {
          func_8AF22608(8);
          func_8AC0080C(4);
        }
        else
        {
          func_8AF22608(0);
          D_8AF2BA6E = 0;
          func_8AC0080C(4);
          func_8AC006F4();
          func_8AC00738();
        }
      }
      break;

    case 8:
      func_8AF21960(D_8AF3A310, &D_8AF3A390[1]);
      if ((*((u16 *) (((u8 *) D_8AF263C0) + 8))) & 0x8000)
      {
        func_8AF22608(9);
        Audio_PlayMusic(0x4A);
      }
      break;

    case 9:
      if (D_8AF3A142 < 0x87)
      {
        temp_t0 = (guRandom() % 6) + 5;
        if ((D_8AF2BDC4 % ((u32) temp_t0)) == 0)
        {
          *((Color_RGB8 *) sp28) = *((Color_RGB8 *) (D_8AF279CC + ((guRandom() % 3) * 3)));
          sp32 = (guRandom() % 0xC8) - 0x64;
          temp_t2 = (guRandom() % 0x64) - 0x32;
          if (func_8AC07AF4(sp32 + 0x140, temp_t2 + 0xC8, D_8AF279C4, sp28) != 0)
          {
            func_8AF00130(0xCF);
          }
        }
      }
      if (((u32) Audio_GetPlayingNoteCount() < 2) && (D_8AF3A142 >= 0xB5))
      {
        func_8AF22608(0xA);
        func_8AC0080C(4);
        D_8AF3A194 = 1;
      }
      else
      {
        D_8AF3A142 += 1;
      }
      break;

    case 10:
      if ((D_8AF3A194 != 0) && (Audio_GetPlayingNoteCount() == 0))
      {
        Audio_PlayMusic(7);
        D_8AF3A194 = 0;
      }
      func_8AF21960(D_8AF3A310, &D_8AF3A394);
      if ((*((u16 *) (((u8 *) D_8AF263C0) + 8))) & 0x8000)
      {
        func_8AF00130(0xC2);
        func_8AF22608(0);
        D_8AF2BA6E = 0;
        func_8AC0080C(4);
        func_8AC006F4();
        func_8AC00738();
        var_v0 = 0x24;
      }
      break;

    case 6:
      D_8AF3A154->status |= 1;
      func_8AF21960(D_8AF3A1A8, &D_8AF3A394[1]);
      if ((*((u16 *) (((u8 *) D_8AF263C0) + 8))) & 0x8000)
      {
        func_8AF00130(0xC2);
        func_8AF22608(7);
        func_8AC0080C(4);
      }
      break;

    case 7:
      func_8AF21960(D_8AF3A310, &D_8AF3A398);
      if ((*((u16 *) (((u8 *) D_8AF263C0) + 8))) & 0x8000)
      {
        func_8AF00130(0xC2);
        func_8AF22608(0);
        D_8AF2BA6E = 0;
        func_8AC0080C(4);
        func_8AC006F4();
        func_8AC00738();
      }
      break;

    case 3:
      func_8AF21960(D_8AF3A310, &D_8AF3A398[1]);
      temp_t0 = *((u16 *) (((u8 *) D_8AF263C0) + 8));
      if (temp_t0 & 0x4000)
      {
        func_8AF00130(3);
        func_8AF22608(0);
        break;
      }
      if (temp_t0 & 0x8000)
      {
        switch (D_8AF3A140)
        {
          case 0:
            func_8AF00130(0xC1);
            D_8AF2BDD8->unk_01 = (u8) D_8AF3A082;
            D_8AF2BA68 = 2;
            func_8AC006F4();
            func_8AC00738();
            break;

          case 1:
            func_8AF00130(0xC2);
            switch (D_8AF2BDD8->unk_00)
            {
              case 0:
                var_v0 = 3;
                D_8AF2BA6E = 0;
                break;

              case 1:
                var_v0 = 4;
                D_8AF2BA6E = 0;
                break;

              case 2:
                var_v0 = 5;
                D_8AF2BA6E = 0;
                break;

            }
            func_8AF079FC(D_8AF2BDD8->unk_00, D_8AF3A082);
            D_8AF3A084 = D_8AF3A082;
            func_8AC0080C(4);
            func_8AC006F4();
            func_8AC00738();
            break;

          case 2:
            func_8AF00130(3);
            func_8AF22608(0);
            break;

        }
        break;
      }
      if (temp_t0 & 0x800)
      {
        if (D_8AF3A140 > 0)
        {
          func_8AF00130(1);
          D_8AF3A140 -= 1;
        }
      }
      else
        if (temp_t0 & 0x400)
        {
          if (D_8AF3A140 < 2)
          {
            func_8AF00130(1);
            D_8AF3A140 += 1;
          }
        }
      break;

  }

  return var_v0;
}

extern void Font_ResetDrawState();
extern void Font_EndDraw();
// PORT: func_8AC005D8 is declared in fragment43.h
// PORT: func_8AC075A8 is declared in fragment43.h
void func_8AF2447C(void) {
    if (D_8AF2BA6E == 1) {
        func_8AF23B38();
        func_8AC005D8();
        func_8AC075A8();
    }
    Font_ResetDrawState();
    Font_EndDraw();
}
