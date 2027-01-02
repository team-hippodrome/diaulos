#include "global.h"
#include "fragment14.h"
#include "3EA20.h"
#include "44E70.h"
#include "47580.h"
#include "4C2E0.h"
#include "4CC20.h"
#include "638E0.h"
#include "63CF0.h"
#include "641E0.h"
#include "audio_cue_dispatch.h"
#include "fragments/menu_widget_library/fragment11.h"
#include "controller.h"
#include "rules/port_rules.h" // PORT: the battle rules (src/port/rules)
#include "enhancements/hue_choice.h" // PORT: hue choice (an enhancement)
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 Font_MeasureTextExtent(s32, s32, const char*, ...);
void Font_Printf(s32, s32, const char*, ...);
void Font_SetActive(s32, s32);
void Font_SetEnvColor(s32, s32, s32, s32);
void Font_ResetDrawState(void);
void Font_EndDraw(void);
// PORT: Text_GetString is declared in port_types.h
s32 func_81600DA8(void*, void*);
void func_81608918(s32, s32, f32*);



s32 func_8130CE30(Fragment14Detail *arg0) {
    return arg0->grid != 0;
}

extern s32 func_81601FA0(u8);
extern f32 func_816092FC(void);
s32 func_8130CE3C(Fragment14Detail *arg0) {
    s32 result;
    u8 selector;
    if (arg0->mode == 1) {
        return 0;
    }
    selector = arg0->item;
    if (selector == 0) {
        return 0;
    }
    result = func_81601FA0(selector) == 0;
    if (result == 0) {
        result = func_81601980((s32 *)&arg0->unk_3C.unk_00, arg0->item) != 0;
    }
    return result;
}

extern s32 func_81601FA0(u8);
extern f32 func_816092FC(void);
s32 func_8130CEAC(Fragment14Detail *arg0) {
    s32 result;
    if ((arg0->mode == 1) || (func_8130CE30(arg0) == 0)) {
        result = 2;
    } else {
        result = 3;
    }
    return result;
}

/* Overlay rectangle filled from an eased window-close progress: arg0 carries
 * the s16 origin (+8/+0xA) and the close progress at +0x2C, which the
 * func_8130F09C update in this file drives toward 1.0f. D_8160BD18 and
 * D_8160BD1C are the easing function-pointer tables shared with the matched
 * grid code (Fragment14_ComputeGridRectangles in fragment14_FF070.c); the
 * rectangle layout and the trailing func_816072FC finalize call match
 * func_8130D45C below, which fills the same struct without easing. */

extern f32 (*D_8160BD18)(f32);
extern f32 (*D_8160BD1C)(f32);

/* mkdraft:func_8130CEF0 begin */
extern f32 (*D_8160BD18)(f32);
extern f32 (*D_8160BD1C)(f32);


f32 func_8130CEF0(Fragment14Detail *arg0, u8 *arg1) {
    f32 scale;
    f32 a;
    f32 b;
    u8 *ptr;

    scale = 1.0f;
    if (arg0->progress < 1) {
        if (arg0->state == 3 && arg0->cursor == 0) {
            ptr = (u8 *)&arg0->from;
        } else {
            ptr = (u8 *)&arg0->to;
        }
        scale = arg0->progress / 1;
        a = D_8160BD18(scale);
        b = D_8160BD1C(scale);
        *(s16 *)(arg1 + 0) = *(s16 *)ptr + (arg0->x - *(s16 *)ptr) * a;
        *(s16 *)(arg1 + 2) = *(s16 *)(ptr + 2) + (arg0->y - *(s16 *)(ptr + 2)) * b;
        *(s16 *)(arg1 + 4) = *(s16 *)(ptr + 4) + (0x224 - *(s16 *)(ptr + 4)) * a;
        *(s16 *)(arg1 + 6) = *(s16 *)(ptr + 6) + (0xC7 - *(s16 *)(ptr + 6)) * b;
    } else {
        *(s16 *)(arg1 + 0) = arg0->x;
        *(s16 *)(arg1 + 2) = arg0->y;
        *(s16 *)(arg1 + 4) = 0x224;
        *(s16 *)(arg1 + 6) = 0xC7;
    }
    func_816072FC(arg1);
    return scale;
}
/* mkdraft:func_8130CEF0 end */

f32 func_8130D098(Fragment14Detail *arg0, unk_func_8130D45C *arg1) {
    f32 progress;
    f32 scale;

    progress = arg0->progress;
    scale = 1.0f;
    /* FAKE: division by 1. Keep the divisor int-spelled: IDO lowers progress / 1.0f to a multiply
     * (same lowering as the / 16 in Fragment14_InterpolatePanelRectangle,
     * //@src/fragments/14/fragment14_FCD40.c). */
    if (progress < 1) {
        scale = progress / 1;
    }
    /* The double adds keep the integer base as the left operand; writing the
     * product first flips add.d's operands and rotates the FPU temp
     * assignment of every statement after these two. */
    arg1->unk_00 = (s16)(s32)(arg0->x + 27 + (1.0f - D_8160BD18(scale)) * 36.5);
    arg1->unk_02 = (s16)(s32)(arg0->y + 37 + (1.0f - D_8160BD1C(scale)) * 36.5);
    arg1->unk_04 = (s16)(s32)(D_8160BD18(scale) * 73.0f);
    arg1->unk_06 = (s16)(s32)(D_8160BD1C(scale) * 73.0f);
    func_816072FC(arg1);
    return scale;
}
f32 func_8130D1FC(Fragment14Detail *arg0, unk_func_8130D45C *arg1) {
    f32 t;
    const s16 colors[4][4] = {
        { 401, 0, 147, 146 },
        { 401, 0, 147, 49 },
        { 474, 73, 0, 0 },
        { 474, 24, 0, 0 },
    };
    s32 row;

    // Retail divides the progress by 1, like func_8130D098; a float 1.0f divisor becomes a multiply.
    t = arg0->progress / 1;
    row = arg0->mode >= 2;
    func_8160945C((s16 *)arg1, (s16 *)colors[row + 2], (s16 *)colors[row], t);
    arg1->unk_00 += arg0->x;
    arg1->unk_02 += arg0->y;
    if (arg0->mode < 2 && arg0->state >= 5) {
        arg1->unk_06 += D_8160BD1C(arg0->moveProgress / 12.0f) * 53.0f;
    }
    func_816072FC(arg1);
    return t;
}
f32 func_8130D340(Fragment14Detail *arg0, unk_func_8130D45C *arg1) {
    f32 t;
    f32 w;
    f32 h;

    if (arg0->moveProgress < 12.0f) {
        t = arg0->moveProgress / 12.0f;
    } else {
        t = 1.0f;
    }
    w = D_8160BD18(t);
    h = D_8160BD1C(t);
    arg1->unk_04 = 302.0f * w;
    arg1->unk_06 = 135.0f * h;
    arg1->unk_00 = arg0->x + (302 - arg1->unk_04) / 2 + 246;
    arg1->unk_02 = arg0->y + (135 - arg1->unk_06) / 2;
    func_816072FC(arg1);
    return t;
}

void func_8130D45C(Fragment14Detail *arg0, unk_func_8130D45C* arg1, unk_func_8130D45C* arg2) {
    unk_func_8130D45C var_sp18;

    var_sp18 = *arg2;
    func_8160732C(&var_sp18, arg2);
    arg1->unk_00 = arg0->x + 157;
    arg1->unk_02 = arg0->y + 112;
    arg1->unk_04 = 72;
    arg1->unk_06 = 72;
    func_8160724C((s16*)arg1, (s16*)&var_sp18);
    func_816072FC(arg1);
}

// Tables func_8130D4E0 (still assembly) reads.
const s16 D_81312750[4] = { 24, 48, 24, 0 };
const s16 D_81312758[4] = { 0, 24, 48, 24 };
const u16 D_81312760[4] = { 6, 5, 3, 4 };
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
void func_8130D4E0(Fragment14Detail *arg0, s16 *pos) {
    static f32 D_813120B0 = 0.0f;
    s32 i;
    s32 blink;

    D_813120B0 += func_816092FC();
    gSPDisplayList(D_800D0510++, D_80094E38);
    for (i = 0; i < 4; i++) {
        blink = (i == arg0->move) && (func_8160BCB0(D_813120B0, 32.0f) > 16.0f);
        if (blink) {
            gDPSetEnvColor(D_800D0510++, 0x80, 0x80, 0x80, 0xFF);
        }
        Texture_Draw(pos[0] + D_81312750[i], pos[1] + D_81312758[i], ResourceManager_GetTexture(51, D_81312760[i]), 1, 0);
        if (blink) {
            gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
        }
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
}


// The highlight color func_8130E99C packs and func_8130D6A4 (still assembly) reads, then the
// data of the still-assembly func_8130D6A4 and func_8130DEB8.
u8 D_813120B4[4] = { 0x64, 0x96, 0xFF, 0x00 };
s32 D_813120B8[3] = { 0x1C, 0x1E00, 0x9600 };
// PORT: RGBA colors the panels are drawn with (the N64 words 0x00000064), as bytes so the host reads them in N64 order.
u8 D_813120C4[4] = { 0, 0, 0, 100 };
u8 D_813120C8[4] = { 0, 0, 0, 100 };
u8 D_813120CC[4] = { 0, 0, 0, 100 };
u8 D_813120D0[4] = { 0, 0, 0, 100 };
u8 D_813120D4[4] = { 0, 0, 0, 100 };

extern void Fragment11_DrawThickPanelFrame(s32, s32, s32, s32);
extern void func_81607B1C(s32, s32, s32, s32, f32, u8 *, u8 *);
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c
extern void func_81607408(void);


// PORT: whether the card shows beside the item grid, which takes the buttons then: opened for the grid (mode 3, the
// party panel's state 10) or its own grid open (state 4). The hue choice is locked out there.
static s32 Fragment14_PortChangingItem(Fragment14Detail *arg0) {
    return arg0->mode == 3 || arg0->state == 4;
}

void func_8130D6A4(Fragment14Detail *arg0) {
    f32 opacity;
    unk_func_8130D45C rect;
    s32 start_y;
    s32 text_y;
    s32 i;
    s32 count;
    s32 *stride;
    start_y = arg0->x + 0x1B;
    text_y = arg0->y + 0x25;
    opacity = 1.0f - func_8130D098(arg0, &rect);
    Fragment11_DrawThickPanelFrame(rect.unk_00, rect.unk_02, rect.unk_04, rect.unk_06);
    func_81607B1C(rect.unk_00 + 8, rect.unk_02 + 8, rect.unk_04 - 0x13, rect.unk_06 - 0x13, opacity, D_813120B4,
                  D_813120B4);
    if (arg0->image != 0 && opacity < 0.1f) {
        func_816073A0(&rect);
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetAlphaCompare(D_800D0510++, G_AC_NONE);
        gDPSetRenderMode(D_800D0510++, 0, 0x0F0A7008);
        /* Blit the 56-column texture at +0x60 one strip per step: strip i starts at
         * row i (0x70 bytes per row) and covers MIN(0x37 - i, stride) rows, drawn
         * 54 columns wide at (start_y + 8, text_y + i + 7). */
        stride = D_813120B8;
        for (i = 1; i < 0x37; i += stride[0]) {
            count = MIN(0x37 - i, stride[0]);
            gDPLoadTextureBlock(D_800D0510++, (u8 *)(arg0->image) + (i * 0x70) + 2, G_IM_FMT_RGBA,
                                G_IM_SIZ_16b, 56, count, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP,
                                G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            GfxRect_DrawTextured((s16)(start_y + 8), (s16)(text_y + i + 7), 0x36, (s16)count, 0x20, 0, 0x400, 0x400,
                                 0);
        }

        gSPDisplayList(D_800D0510++, D_80094F50);
        // PORT: the hue choice enhancement's bar over the model picture (nothing while it is off)
        if (!Fragment14_PortChangingItem(arg0)) {
            Port_HuePickerDraw(start_y + 8, text_y + 8, 0x36, 0x36, (const u8 *)arg0->data);
        }
        func_81607408();
    }
}

/* mkdraft:func_8130DA04 begin */

void func_8130DA04(Fragment14Detail *arg0, void *arg1) {
    unk_func_8130D45C rectangle;
    f32 fade;
    s32 origin_x;
    s32 origin_y;
    // FAKE: never read. The extra stack slot moves the origin_y + lift temp that
    // Texture_Draw and the last Font_Printf share to the retail sp+0x3C; without
    // this declaration that temp is spilled at sp+0x40 (diff score 8).
    s32 lower_y;
    s32 index;
    s32 lift;
    void *label;

    fade = 1.0f - func_8130D1FC(arg0, &rectangle);
    origin_x = arg0->x + 0x191;
    origin_y = arg0->y;
    if (func_81600DA8(arg1, (u8 *)arg0 + 1) != 0) {
        func_816048E0(rectangle.unk_00, rectangle.unk_02, rectangle.unk_04, rectangle.unk_06, fade);
        if (!(fade > 0.1f)) {
            func_816073A0(&rectangle);
            if (arg0->mode < 2) {
                lift = 0;
                if (arg0->state >= 5) {
                    fade = D_8160BD18(arg0->moveProgress / 12.0f);
                    lift = 28.0f * fade;
                }
                func_81608918(origin_x + 0x13, arg0->cursor * 0x15 + origin_y + 0x26, (f32 *)&arg0->cursorPhase);
                gSPDisplayList(D_800D0510++, D_80094E38);
                Texture_Draw(origin_x + 0xE, (origin_y + lift) + 0x6C, ResourceManager_GetTexture(0x33, 2), 0, 0);
                Texture_Draw(origin_x + 0xE, origin_y + 0xA2, ResourceManager_GetTexture(0x33, 1), 0, 0);
                gSPDisplayList(D_800D0510++, D_80094F50);
                Font_ResetDrawState();
                Font_SetActive(4, 1);
                label = Text_GetString(0xF, arg0->mode + 1);
                Font_SetActive(4, 1);
                Font_Printf(origin_x - Font_MeasureTextExtent(4, 1, label) / 2 + 0x49, origin_y + 0xE, label);
                index = 0;
                if (func_8130CEAC(arg0) > 0) {
                    do {
                        if (index == arg0->cursor) {
                            Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
                        } else if (index == 0 && func_8130CE3C(arg0) != 0) {
                            Font_SetEnvColor(0x80, 0x80, 0x80, 0xFF);
                        } else {
                            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
                        }
                        switch (index) {
                        case 0:
                            Font_Printf(origin_x + 0x45, origin_y + 0x26 + index * 0x15, Text_GetString(0xF, 4));
                            break;
                        case 1:
                            Font_Printf(origin_x + 0x45, origin_y + 0x26 + index * 0x15, Text_GetString(0xF, 5));
                            break;
                        case 2:
                            Font_Printf(origin_x + 0x45, origin_y + 0x26 + index * 0x15, Text_GetString(0xF, 6));
                            break;
                        }
                        index++;
                    } while (index < func_8130CEAC(arg0));
                }
                Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
                Font_Printf(origin_x + 0x27, (origin_y + lift) + 0x70, Text_GetString(0xF, 7));
                Font_Printf(origin_x + 0x27, origin_y + 0xA6, Text_GetString(0xF, 8));
                Font_EndDraw();
            } else {
                gSPDisplayList(D_800D0510++, D_80094E38);
                Texture_Draw(origin_x + 0xE, origin_y + 0xB, ResourceManager_GetTexture(0x33, 2), 0, 0);
                gSPDisplayList(D_800D0510++, D_80094F50);
                Font_ResetDrawState();
                Font_SetActive(4, 1);
                Font_Printf(origin_x + 0x27, origin_y + 0xF, Text_GetString(0xF, 7));
                Font_EndDraw();
            }
            func_81607408();
        }
    }
}
/* mkdraft:func_8130DA04 end */

extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
extern void func_816059CC(s32, s32, s32, s32, u8 *);
extern s32 *Move_GetName(u8);
extern u8 Move_GetType(u8 arg0); // PORT: as defined in src/638E0.c
extern void Font_PrintfAligned(s32, s32, s32, const char *, ...);
extern void *Species_GetName(s32);
extern u8 Pokemon_GetType1(u8 arg0); // PORT: as defined in src/641E0.c
extern u8 Pokemon_GetType2(u8 arg0); // PORT: as defined in src/641E0.c
extern void func_81607408(void);
extern u8 D_813120C4[4], D_813120C8[4], D_813120CC[4], D_813120D0[4], D_813120D4[4];
extern Gfx D_80094E38[], D_80094F50[];
extern const s32 D_813127C0[4];
extern const s32 D_813127D0[4];
// PORT: what a card of a custom cup's Pokémon looks up is its own (mod_rentals.h)
static void Fragment14_PortShowCard(Fragment14Detail *arg0) {
    Port_ModRentals_Show(arg0->data != NULL && (arg0->data->flags & MOD_RENTAL_FLAG));
}

static void Fragment14_DrawDetail(Fragment14Detail *arg0, void *arg1);
void func_8130DEB8(Fragment14Detail *arg0, void *arg1) {
    Fragment14_PortShowCard(arg0);
    Fragment14_DrawDetail(arg0, arg1);
    Port_ModRentals_Show(0);
}

static void Fragment14_DrawDetail(Fragment14Detail *arg0, void *arg1) { // PORT: func_8130DEB8's body
    s32 flag;
    s32 i;
    s32 x;
    s32 y;
    u8 *data;
    void *lbl;
    unk_func_8130D45C rect;
    unk_func_8130D45C rect2;
    f32 fade;
    s32 w;
    s32 xo1;
    void *lbl2;
    void *name;
    s32 xo;

    flag = 0;
    x = arg0->x;
    y = arg0->y;
    data = (u8 *)arg0->data;
    fade = 1.0f - func_8130CEF0(arg0, (u8 *)&rect);
    func_8130D45C(arg0, &rect2, &rect);
    if (arg0->state == 0) {
        return;
    }
    if (func_81600DA8(arg1, arg0) != 0) {
        if (arg0->grid != NULL) {
            if (arg0->grid->raw[0x87] == 1 || arg0->grid->raw[0x87] == 2 || arg0->grid->raw[0x87] == 3) {
                flag = 1;
            }
        }
        func_816048E0(rect.unk_00, rect.unk_02, rect.unk_04, rect.unk_06, fade);
        Gfx_SetScissorRect(&D_800D0510, rect.unk_00 + 8, rect.unk_02 + 8, rect.unk_04 - 0x13, rect.unk_06 - 0x13);
        if (fade <= 0.1f && data[0] > 0 && (data[0] < 0xFC || Port_Gags_IsMissingno(data[0]) /* PORT */)) {
            func_81605908(x + 0x95, y + 0x74, 0x40, 0x40, D_813120C4);
            func_81605950();
            if (func_8130CE30(arg0)) {
                func_816059CC(x + 0x192, y + 0x8B, 0x89, 0x33, D_813120CC);
            }
            func_816059CC(x + 0x66, y + 0x24, 0x98, 0x4B, D_813120C8);
            func_816059CC(x + 0x103, y + 0x20, 0x83, 0x6C, D_813120D0);
            func_816059CC(x + 6, y + 0xA, 0x215, 0x20, D_813120D4);
            gSPDisplayList(D_800D0510++, D_80094E38);
            for (i = 0; i < 4; i++) {
                xo1 = D_813127C0[i] - 10;
                if (data[2 + i] <= 0) {
                    break;
                }
                if (i == 0 || i == 3) {
                    xo1 -= Font_MeasureTextExtent(4, 1, (const char *)Move_GetName(data[2 + i]));
                }
                func_81603C84(x + xo1 - 0x17, D_813127D0[i] + y - 2, PortRule_MoveTypeOf(data[0], data[2 + i])); // PORT: rule: Pixilate, was Move_GetType(data[2 + i])
            }
            gSPDisplayList(D_800D0510++, D_80094F50);
            Font_ResetDrawState();
            Font_SetActive(4, 1);
            for (i = 0; i < 4; i++) {
                xo = D_813127C0[i] - 10;
                if (data[2 + i] <= 0) {
                    break;
                }
                name = Move_GetName(data[2 + i]);
                if (i == 0 || i == 3) {
                    xo -= Font_MeasureTextExtent(4, 1, name);
                }
                func_81602DA4(PortRule_MoveTypeOf(data[0], data[2 + i])); // PORT: rule: Pixilate, was Move_GetType(data[2 + i])
                Font_Printf(x + xo, D_813127D0[i] + y, name);
            }
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
            Font_SetActive(8, 1);
            Font_Printf(x + 0xE, y + 0xE, "%s%s", data + 0x34, func_816087C8(data));
            Font_SetActive(4, 1);
            Font_Printf(x + 0x89, y + 0x12, Text_GetString(0xD, 0x15));
            Font_SetActive(8, 1);
            Font_Printf(x + 0x98, y + 0xE, "%d", data[0x1D]);
            if (flag == 0) {
                Font_SetActive(4, 1);
                Font_Printf(x + 0xE2, y + 0x12, "%s%03d", Text_GetString(0xD, 0x11), Port_ModRentals_Number(data) /* PORT */);
                Font_SetActive(4, 1);
                Font_Printf(x + 0x13A, y + 0x12, Species_GetName(data[0]));
            }
            Font_SetActive(4, 0);
            Font_Printf(x + 0x6E, y + 0x2C, "%s%s", Text_GetString(0xD, 2), Text_GetString(0xD, 0x1C));
            Font_SetActive(8, 1);
            Font_Printf(x + 0x98, y + 0x28, "%d", *(u16 *)(data + 0x28));
            if (flag == 0) {
                Font_SetActive(4, 2);
                Font_Printf(x + 0x10B, y + 0x28, Text_GetString(0xD, 3));
                Font_Printf(x + 0x10B, y + 0x3B, Text_GetString(0xD, 4));
                Font_Printf(x + 0x10B, y + 0x4E, Text_GetString(0xD, 6));
                Font_Printf(x + 0x10B, y + 0x61, Text_GetString(0xD, 7));
                Font_Printf(x + 0x10B, y + 0x74, Text_GetString(0xD, 5));
                Font_SetActive(4, 1);
                Font_PrintfAligned(x + 0x17E, y + 0x28, 2, "%d", *(u16 *)(data + 0x2A));
                Font_PrintfAligned(x + 0x17E, y + 0x3B, 2, "%d", *(u16 *)(data + 0x2C));
                Font_PrintfAligned(x + 0x17E, y + 0x4E, 2, "%d", *(u16 *)(data + 0x30));
                Font_PrintfAligned(x + 0x17E, y + 0x61, 2, "%d", *(u16 *)(data + 0x32));
                Font_PrintfAligned(x + 0x17E, y + 0x74, 2, "%d", *(u16 *)(data + 0x2E));
            }
            if (func_8130CE30(arg0)) {
                lbl = (void *)Text_GetString(0xD, 8);
                lbl2 = "";
                if (arg0->item != 0) {
                    lbl2 = (void *)Text_GetString(8, arg0->item - 1);
                }
                Font_SetActive(4, 1);
                Font_PrintfAligned(x + 0x1D9, y + 0x93, 1, lbl);
                if (func_8130CE3C(arg0)) {
                    Font_SetEnvColor(0x80, 0x80, 0x80, 0xFF);
                }
                Font_PrintfAligned(x + 0x1D8, y + 0xA5, 1, lbl2);
                Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
            }
            Font_SetActive(4, 2);
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
            Font_Printf(x + 0x6E, y + 0x44, "%s%s", Text_GetString(0xD, 0x12), Text_GetString(0xD, 0x16));
            func_81602DA4(Pokemon_GetType1(data[0]));
            w = Font_MeasureTextExtent(4, 2, "%s%s", Text_GetString(0xD, 0x12), Text_GetString(0xD, 0x16));
            Font_Printf(w + x + 0x6E, y + 0x44, Type_GetName(Pokemon_GetType1(data[0])));
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
            if (Pokemon_GetType1(data[0]) != Pokemon_GetType2(data[0])) {
                Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
                Font_Printf(x + 0x6E, y + 0x57, "%s%s", Text_GetString(0xD, 0x13), Text_GetString(0xD, 0x16));
                func_81602DA4(Pokemon_GetType2(data[0]));
                w = Font_MeasureTextExtent(4, 2, "%s%s", Text_GetString(0xD, 0x13), Text_GetString(0xD, 0x16));
                Font_Printf(w + x + 0x6E, y + 0x57, Type_GetName(Pokemon_GetType2(data[0])));
                Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
            }
            Font_EndDraw();
        }
        func_81607408();
    }
    if (func_81600DA8(arg1, (u8 *)arg0 + 4) != 0 && fade <= 0.1f) {
        func_8130D4E0(arg0, (s16 *)&rect2);
    }
    if (func_81600DA8(arg1, (u8 *)arg0 + 3) != 0) {
        func_8130D6A4(arg0);
    }
    func_8130DA04(arg0, arg1);
    if (arg0->state >= 5 && func_81600DA8(arg1, (u8 *)arg0 + 2) != 0) {
        unk_func_8130D45C rect3;
        s32 idx = arg0->move;
        f32 t; // FAKE: the result is unused, but retail's frame has this slot
        u8 *cnts;

        t = func_8130D340(arg0, &rect3);
        cnts = data + idx;
        func_81606304(rect3.unk_00, rect3.unk_02, rect3.unk_04, rect3.unk_06, cnts[2], data[0]); // PORT: with the Pokémon that knows the move
    }
}

// Column offsets and row heights func_8130DEB8 walks. D_813127D0 and D_813127DC are one
// 4-entry table; IDO turns the 4-iteration loops into pointer compares against D_813127E0.
// The four moves sit next to the C-Up, C-Right, C-Down and C-Left buttons.
const s32 D_813127C0[4] = { 179, 254, 230, 155 };
// PORT: one 4-entry table on the host too. Split as [3] + D_813127DC[1], D_813127D0[3] (the C-Left move's row)
// read past the array, and the C-Left move was drawn at the top of the detail panel.
const s32 D_813127D0[4] = { 116, 140, 164, 140 };
const s32 D_813127DC[1] = { 140 };

extern u8 D_813120B4[];
extern s32 ModelPreview_SetClearColor(u8 *, u16);
void func_8130E99C(Fragment14Detail *arg0, Fragment14Grid *arg1, void *arg2, ModelPreviewState *arg3) {
    u16 color;
    arg0->state = 0;
    arg0->controller = 0;
    arg0->image = NULL;
    arg0->grid = arg1;
    arg0->id = 0;
    arg0->resource = arg2;
    arg0->model = arg3;
    arg0->data = NULL;
    arg0->unk_12 = 0;
    arg0->unk_10 = 0;
    arg0->unk_0C = 0x2F;
    arg0->unk_0E = 0xFF;
    arg0->x = 0x2F;
    arg0->y = 0xFF;
    arg0->dirty = 0;
    arg0->timer = 0;
    arg0->cursorPhase = 0.0f;
    arg0->moveProgress = 0.0f;
    arg0->progress = 1.0f;
    arg3->flags &= 0xFFFD;
    arg0->model->flags &= 0xFFFB;
    arg0->model->flags |= 0x100;
    color = (((D_813120B4[2] >> 2) & 0x3E) |
             (((D_813120B4[1] * 8) & 0x7C0) |
              ((D_813120B4[0] << 8) & 0xF800)) | 1) & 0xFFFF;
    ModelPreview_SetClearColor((u8 *)arg0->model, color);
}

void func_8130EA8C(Fragment14Detail *arg0, PartyPanelEntry *arg1) {
    if ((arg0->data != arg1) || (PARTY_PANEL_ENTRY_ID(arg1) != arg0->id)) {
        arg0->data = arg1;
        arg0->id = PARTY_PANEL_ENTRY_ID(arg1);
        arg0->dirty = 1;
        arg0->item = arg1->item;
        func_81601D24(arg0->unk_3C.unk_00, (arg1->flags & MOD_RENTAL_FLAG) ? 0 : arg1->species); // PORT
        arg0->timer = 2;
        arg0->image = 0;
    }
}
// The 0x20-byte record func_8130EB04 copies to +0x3C (func_81601A38 initializes it otherwise).
void func_8130EB04(Fragment14Detail *arg0, s16 arg1, PartyPanelEntry *arg2, s16 arg3, unk_D_8130EB04 *arg4, unk_func_8130D45C *arg5,
                   unk_func_8130D45C *arg6, s32 arg7) {
    arg0->sfx = arg7;
    if (arg2->species == 0) {
        func_8130F5AC(arg0);
        arg0->data = 0;
        arg0->state = 0;
        arg0->progress = 0.0f;
        return;
    }
    switch (arg0->state) {
        case 0:
            arg0->move = -1;
            arg0->unk_12 = 0;
            arg0->unk_10 = 0;
            arg0->progress = 0.0f;
        case 2:
        case 3:
            arg0->state = 2;
            break;
        case 1:
        case 4:
        case 5:
        case 6:
        case 7:
            break;
    }
    arg0->mode = arg3;
    arg0->controller = arg1;
    arg0->to = *arg5;
    arg0->from = *arg6;
    if (arg4 != NULL) {
        arg0->unk_3C = *arg4;
    } else {
        func_81601A38(arg0->unk_3C.unk_00, 0);
    }
    func_8130EA8C(arg0, arg2);
    if (func_8130CE3C(arg0)) {
        arg0->cursor = func_8130CEAC(arg0) - 1;
    } else {
        arg0->cursor = 0;
    }
}

void func_8130EC94(Fragment14Detail *arg0) {
    arg0->data = 0;
}

/* mkdraft:func_8130EC9C begin */
extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
// PORT: D_800CE060 is declared in a header

/* m2c field-access helper (see matching_notes/TECHNIQUES.md). */
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))


extern u8 *Icon_LoadForPokemon(u8 *destination, s32 id, u8 *mon); // PORT: as defined in game/src/4CC20.c
// PORT: the hue choice enhancement changed the card's Pokémon's color: build its model again with the new hue
// (Model_ComputeNicknameColorVariant applies it as the model loads), turned as it was.
static void Fragment14_PortHueChanged(Fragment14Detail *arg0) {
    ModelPreviewState *preview = arg0->model;
    Vec3s rotation;

    if (preview == NULL || preview->model == NULL || arg0->data == NULL) {
        return;
    }
    rotation = ((S1_unk_D_86002F58_004_000 *)preview->model)->unk_01E;
    ModelPreview_SetPokemon(preview, arg0->data);
    ((S1_unk_D_86002F58_004_000 *)preview->model)->unk_01E = rotation;
    // and the entry's icon (the list's and, once picked, the party panel's copy of it), as the lists draw it
    Icon_LoadForPokemon(arg0->data->icon, 0, (u8 *)arg0->data);
}

void func_8130EC9C(Fragment14Detail *arg0) {
    s32 sp34;
    ControllerState *temp_v1;
    u8 *sp2C;
    s32 sp28;
    u16 sp26;
    u16 sp24;
    s32 sp20;
    void *sp30;
    s32 temp_v0;
    s32 var_v0;
    s8 temp_v0_2;
    u8 temp_v0_3;

    // PORT: while the card is open LZ toggles shiny and the stick turns the hue (hue choice), but not beside the item
    // grid: there the stick is the grid's D-pad (analog to digital)
    if (!Fragment14_PortChangingItem(arg0)) {
        Port_HuePickerClaim();
    }
    sp34 = 0;
    temp_v1 = &D_800CE060[arg0->controller];
    sp2C = (u8 *)arg0->data;
    sp28 = -1;
    sp26 = temp_v1->buttonsRepeat;
    sp30 = temp_v1;
    sp24 = temp_v1->buttonsPressed;
    temp_v0 = func_8130CE3C(arg0);
    sp20 = temp_v0;
    if ((s32) arg0->mode < 2) {
        if (temp_v1->buttonsRepeat & 0x8000) {
            temp_v0_2 = arg0->cursor;
            if (temp_v0_2 == 2) {
                func_81306C18((u8 *)arg0->grid, (s32) arg0->item, &arg0->unk_3C, 0);
                temp_v0_3 = arg0->mode;
                arg0->state = 4;
                switch (temp_v0_3) {                /* irregular */
                case 1:
                    Audio_PlayCue(0x96);
                    break;
                case 0:
                case 2:
                    Audio_PlayCue(2);
                    break;
                }
            } else if (temp_v0_2 == 1) {
                Audio_PlayCue(3);
                arg0->state = 3;
                arg0->progress = 1.0f;
            } else {
                Audio_PlayCue(arg0->sfx);
                arg0->state = 3;
                arg0->progress = 1.0f;
            }
        } else if (sp26 & 0x4000) {
            Audio_PlayCue(3);
            arg0->cursor = 1;
            arg0->state = 3;
            arg0->progress = 1.0f;
        } else if (sp26 & 0x800) {
            if (temp_v0 != 0) {
                var_v0 = 1;
            } else {
                var_v0 = 0;
            }
            if (var_v0 < arg0->cursor) {
                Audio_PlayCue(1);
                arg0->cursor = (s8) (arg0->cursor - 1);
            }
        } else if (sp26 & 0x400) {
            if (arg0->cursor < (func_8130CEAC(arg0) - 1)) {
                Audio_PlayCue(1);
                arg0->cursor = (s8) (arg0->cursor + 1);
            }
        } else {
            sp34 = 1;
        }
    } else {
        sp34 = 1;
    }
    arg0->move = -1;
    if ((sp34 != 0) && (arg0->mode != 3)) {
        if ((sp20 != 0) && (arg0->cursor == 0)) {
            arg0->cursor = 1;
        } else if (sp24 & 8) {
            sp28 = 0;
        } else if (sp24 & 1) {
            sp28 = 1;
        } else if (sp24 & 4) {
            sp28 = 2;
        } else if (sp24 & 2) {
            sp28 = 3;
        }
    }
    if (sp28 >= 0) {
        if ((s32) (sp2C + sp28)[2] > 0) {
            Audio_PlayCue(0x91);
            arg0->move = (s8) sp28;
            arg0->state = 5;
        } else {
            Audio_PlayCue(5);
        }
    }
    if (arg0->state == 1 && sp28 < 0 && arg0->timer == 0 && !Fragment14_PortChangingItem(arg0) &&
        Port_HuePickerInput((const u8 *)sp2C, temp_v1)) {
        Fragment14_PortHueChanged(arg0); // PORT: L / R / Z, the stick and the D-pad pick its hue (an enhancement)
    }
    arg0->moveProgress = 0.0f;
}
/* mkdraft:func_8130EC9C end */

// PORT: D_800CE060 is declared in a header
extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
void func_8130EF88(Fragment14Detail *arg0) {
    ControllerState *input = &D_800CE060[arg0->controller];
    u8 *counts = (u8 *)arg0->data;
    s32 dir = -1;
    s32 cur;

    arg0->moveProgress = 12.0f;
    cur = arg0->move;
    if ((counts + cur)[2] == 0 || (input->buttonsPressed & 0xC000)) {
        Audio_PlayCue(3);
        arg0->state = 7;
        return;
    }
    if (input->buttonsPressed & 8) {
        dir = 0;
    } else if (input->buttonsPressed & 1) {
        dir = 1;
    } else if (input->buttonsPressed & 4) {
        dir = 2;
    } else if (input->buttonsPressed & 2) {
        dir = 3;
    }
    if (dir >= 0) {
        if ((counts + dir)[2] > 0) {
            if (dir == cur) {
                Audio_PlayCue(5);
            } else {
                Audio_PlayCue(2);
                arg0->move = dir;
            }
        } else {
            Audio_PlayCue(5);
        }
    }
}

extern f32 func_816092FC(void);
void func_8130F09C(Fragment14Detail *arg0) {
    f32 step = func_816092FC();
    arg0->progress += step;
    if (arg0->progress >= 1.0f) {
        arg0->progress = 1.0f;
        arg0->state = 1;
        arg0->move = -1;
    }
}

extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
void func_8130F0FC(Fragment14Detail *arg0) {
    s32 status;
    void *target;
    target = arg0->grid;
    if (target != NULL) {
        status = func_81306B0C(target);
        if (status != -1) {
            if (status == -2) {
                arg0->state = 1;
            }
            if (status >= 0) {
                arg0->cursor = 0;
                arg0->item = status;
                arg0->state = 3;
                arg0->progress = 1.0f;
                Audio_PlayCue(arg0->sfx);
            }
        }
    } else {
        arg0->state = 3;
    }
}

extern f32 func_816092FC(void);
void func_8130F184(Fragment14Detail *arg0) {
    s32 sp18;
    s32 speed;
    speed = ((arg0->state == 3) && (arg0->cursor == 0)) ? 0x32 : 1;
    sp18 = speed;
    arg0->progress = arg0->progress - (func_816092FC() * (f32)speed);
    if (arg0->progress <= 0.0f) {
        arg0->state = 0;
        arg0->progress = 0.0f;
        arg0->move = -1;
    }
}

void func_8130F218(Fragment14Detail *arg0) {
    f32 step = func_816092FC();
    arg0->moveProgress += step;
    if (arg0->moveProgress >= 12.0f) {
        arg0->moveProgress = 12.0f;
        arg0->state = 6;
    }
}

void func_8130F270(Fragment14Detail *arg0) {
    f32 step = func_816092FC();
    arg0->moveProgress -= step;
    if (arg0->moveProgress <= 0.0f) {
        arg0->state = 1;
        arg0->moveProgress = 0.0f;
    }
}
extern s32 ModelAnim_SetSpeed(u8 *arg0, s32 arg1);
// FAKE: ModelPreview_SetPokemon is void at its definition (src/43700.c); an int return reserves v0
// across this call, and the countdown local read from arg0+0x70 then takes v1.
// Declaring the real void return gives diff score 35.
extern f32 func_816092FC(void);


static void Fragment14_UpdateDetail(Fragment14Detail *arg0, u8 *arg1);
void func_8130F2C4(Fragment14Detail *arg0, u8 *arg1) {
    Fragment14_PortShowCard(arg0); // PORT
    Fragment14_UpdateDetail(arg0, arg1);
    Port_ModRentals_Show(0);
}

static void Fragment14_UpdateDetail(Fragment14Detail *arg0, u8 *arg1) { // PORT: func_8130F2C4's body
    s32 timer;
    s32 flag = 0;
    unk_func_8130D45C sp58;
    unk_func_8130D45C sp50;
    unk_func_8130D45C sp48;
    unk_func_8130D45C sp40;
    unk_func_8130D45C sp38;

    switch (arg0->state) {
        case 0:
            func_8130EC94(arg0);
            return;
        case 1:
            func_8130EC9C(arg0);
            break;
        case 2:
            func_8130F09C(arg0);
            break;
        case 3:
            func_8130F184(arg0);
            break;
        case 4:
            func_8130F0FC(arg0);
            break;
        case 5:
            func_8130F218(arg0);
            break;
        case 7:
            func_8130F270(arg0);
            break;
        case 6:
            func_8130EF88(arg0);
            break;
    }
    if (*(s32 *)arg0 != 0) {
        flag = 1;
        *(s32 *)arg0 = 0;
    }
    func_8130CEF0(arg0, (u8 *)&sp58);
    func_81600A34(arg1, arg0, flag, sp58.unk_00, sp58.unk_02, sp58.unk_04, sp58.unk_06);
    func_8130D45C(arg0, &sp40, &sp58);
    func_81600A34(arg1, (u8 *)arg0 + 4, arg0->move >= 0, sp40.unk_00, sp40.unk_02, sp40.unk_04, sp40.unk_06);
    func_8130D098(arg0, &sp48);
    func_81600A34(arg1, (u8 *)arg0 + 3, 1, sp48.unk_00, sp48.unk_02, sp48.unk_04, sp48.unk_06);
    func_8130D1FC(arg0, &sp50);
    func_81600A34(arg1, (u8 *)arg0 + 1, arg0->state == 1, sp50.unk_00, sp50.unk_02, sp50.unk_04, sp50.unk_06);
    if (arg0->state >= 5) {
        func_8130D340(arg0, &sp38);
        func_81600A34(arg1, (u8 *)arg0 + 2, 1, sp38.unk_00, sp38.unk_02, sp38.unk_04, sp38.unk_06);
    }
    timer = arg0->timer;
    if (timer != 0) {
        arg0->timer -= 1;
        if (arg0->timer == 0) {
            ModelPreview_SetPokemon(arg0->model, arg0->data);
        }
        timer = arg0->timer;
    }
    if (arg0->timer == 0) {
        switch (arg0->state) {
            case 1:
            case 4:
            case 5:
            case 6:
            case 7:
                if (arg0->model != NULL) {
                    ModelAnim_SetSpeed(arg0->model->model, func_816092FC() * 32768.0f);
                    arg0->image = ModelPreview_Render((u8 *)arg0->model);
                }
                break;
        }
    }
}

s16 func_8130F578(Fragment14Detail *arg0, s32 *arg1) {
    s16 result = 0;
    if (arg1 != NULL) {
        *arg1 = arg0->item;
    }
    if (arg0->state == 0) {
        result = arg0->cursor + 1;
    }
    return result;
}

void func_8130F5AC(Fragment14Detail *arg0) {
    u8 *target;
    switch (arg0->state) {
        case 4:
            target = (u8 *)arg0->grid;
            if (target != NULL) {
                Fragment14_BeginGridClose(target);
            }
        case 5:
        case 6:
        case 7:
            arg0->moveProgress = 0.0f;
        case 1:
            arg0->progress = 1.0f;
        case 2:
        case 3:
            arg0->state = 3;
        case 0:
        default:
            break;
    }
}
