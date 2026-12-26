#include "global.h"
#include "fragment14.h"
#include "47580.h"
#include "4CC20.h"
#include "audio_cue_dispatch.h"
#include "fragments/menu_widget_library/fragment11.h"
#include "controller.h"


// PORT: Text_GetString is declared in port_types.h
extern void func_8004C594(s32, s32);


// Text box layout; func_813110F0 sizes and positions the box from its entries' strings.


// Binds arg0 to record arg1 and computes the box size from the widest entry string
// (Font_MeasureTextExtent) and the total line count (Text_CountLines), then places the box by its
// alignment. Returns 0 without changes if arg1 is already bound, otherwise 1.
//@src/47580.c
s32 func_813110F0(Frag14State *arg0, Frag14Record *arg1, s32 arg2) {
    char buf[256];
    s32 i;
    s32 max_width;
    s32 line_count;
    void *str;
    s32 width;

    if (arg1 == arg0->owner) {
        return 0;
    }
    arg0->owner = arg1;
    arg0->unk_1C = 0;
    arg0->unk_0C = arg2;
    line_count = 0;
    max_width = 0;
    for (i = 0; i < arg1->entry_count; i++) {
        if (arg0->unk_0C < 0) {
            str = Text_GetString(arg1->unk_1E, arg0->owner->entries[i].unk_00);
        } else {
            func_8004C594(3, arg0->unk_0C);
            str = Text_FormatString(buf, sizeof(buf), arg1->unk_1E, arg0->owner->entries[i].unk_00);
        }
        width = Font_MeasureTextExtent(arg1->font, arg1->unk_17 + 2, str);
        if (max_width < width) {
            max_width = width;
        }
        line_count += Text_CountLines(str);
        if (i > 0) {
            if (arg1->entries[i].value != arg1->entries[i - 1].value) {
                arg0->unk_1C = 1;
            }
        }
    }
    arg0->box_width = arg1->unk_13 + max_width + arg1->unk_12;
    arg0->box_height =
        (arg1->line_height * line_count) + arg1->unk_15 - arg1->line_height + arg1->unk_10 + arg1->unk_11;
    arg0->box_x = arg1->anchor_x - arg0->box_width / 2;
    switch (arg1->align_x) {
        case 1:
            arg0->box_x = arg1->anchor_x - arg0->box_width;
            break;
        case -1:
            arg0->box_x = arg1->anchor_x;
            break;
        case 0:
            arg0->box_x = arg1->anchor_x - arg0->box_width / 2;
            break;
    }
    // The default vertical position uses anchor_x, not anchor_y; only align_y values -1, 0
    // and 1 overwrite it.
    arg0->box_y = arg1->anchor_x - arg0->box_height / 2;
    switch (arg1->align_y) {
        case 1:
            arg0->box_y = arg1->anchor_y - arg0->box_height;
            break;
        case -1:
            arg0->box_y = arg1->anchor_y;
            break;
        case 0:
            arg0->box_y = arg1->anchor_y - arg0->box_height / 2;
            break;
    }
    return 1;
}


/* mkdraft:func_81311368 begin */
extern f32 (*D_8160BD18)(f32, u8 *);
extern f32 (*D_8160BD1C)(f32);


f32 func_81311368(Frag14State *arg0, s16 *arg1) {
    f32 scale;
    f32 h;
    f32 w;
    f32 base_w;
    f32 prod;

    scale = 0.0f;
    if ((arg0->owner != NULL) && (arg0->status != 0)) {
        if (arg0->unk_04 > 0.0f) {
            if (arg0->unk_04 < 16) {
                scale = arg0->unk_04 / 16;
            } else {
                scale = 1.0f;
            }
        }
    }
    D_8160BD18(scale, (u8 *)arg1);
    w = D_8160BD1C(scale);

    // PORT: the box fields by name (the decomp read them at their N64 offsets 0x10-0x16, which on the host are
    // unk_0C and box_x/box_y: the rental confirm menu sat at the top left, empty, never finishing its opening)
    h = (f32)arg0->box_height;
    base_w = (f32)arg0->box_width;
    prod = h * w;
    arg1[1] = (s16)(s32)((f32)arg0->box_y + ((h - prod) / 2));
    //!bug: retail's minuend is reloaded from the same address as base_w, so this term is always 0 and arg1[0]
    // receives only the box origin.
    arg1[0] = (s16)(s32)((((f32)arg0->box_width - base_w) / 2) + (f32)arg0->box_x);
    arg1[3] = (s16)(s32)(prod);

    arg1[2] = (s16)(s32)base_w;
    func_816072FC(arg1);
    return scale;
}
/* mkdraft:func_81311368 end */

/* mkdraft:func_813114B8 begin */

// Frag14Entry with offset 0x06 typed as a mode word. The draw path compares it with 0 and
// passes it to Font_PrintfAligned as its mode argument; func_813110F0 never reads offset 0x06.

// Draws one line of the record's text: fetches (or formats into buf) the string for entry
// arg1, sets the highlight color and font, then emits the line either left-aligned at the box
// edge or centered in it, depending on the entry's mode word.
//@src/47580.c


void func_813114B8(Frag14State *arg0, s16 arg1) {
    // The three consecutive s16 at 0x10 in Frag14State: box[0] = box_x, box[1] = box_y,
    // box[2] = box_width. The retail code keeps this one base pointer and addresses the
    // fields at 0, 2 and 4 off it.
    s16 *box;
    Frag14Record *rec;
    char buf[0x100];
    void *str;

    rec = arg0->owner;
    box = &arg0->box_x;
    if (arg0->unk_0C < 0) {
        str = Text_GetString(rec->unk_1E, arg0->owner->entries[arg1].unk_00);
    } else {
        func_8004C594(3, arg0->unk_0C);
        str = Text_FormatString(buf, 0x100, rec->unk_1E, arg0->owner->entries[arg1].unk_00);
    }
    // White when the entry is the selected one, opaque black otherwise.
    if (arg0->unk_1C != 0 && arg1 == arg0->index) {
        Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
    } else {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    }
    Font_SetActive(rec->font, rec->unk_17 + 2);
    if (((Frag14EntryExt *)arg0->owner->entries)[arg1].unk_06 == 0) {
        Font_Printf(box[0] + rec->unk_12,
                      box[1] + rec->unk_10 + rec->line_height * arg1, str);
        return;
    }
    Font_PrintfAligned(box[2] / 2 + box[0],
                  box[1] + rec->unk_10 + rec->line_height * arg1,
                  ((Frag14EntryExt *)arg0->owner->entries)[arg1].unk_06, str);
}
/* mkdraft:func_813114B8 end */
extern void Fragment11_DrawThickPanelFrame(s32, s32, s32, s32);
extern void func_81608044(s32, s32, s32, s32, f32, s32 *);
extern void Font_ResetDrawState(void);
extern void Font_SetLineHeight(s32);
extern void Font_EndDraw(void);
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_GetHeight(void *);
// PORT: Texture_Draw is declared in port_types.h

// Draws the framed panel and its child object for one fragment record. The 0.1f
// cutoff is written as a literal: IDO emits it as the function's first .rodata
// word, which is where retail keeps D_81312A00, so no named definition is needed
// (a `const f32` goes to .data and would shift the whole section).


void func_81311650(Frag14State *arg0, void *arg1) {
    Frag14Record *record;
    s16 rect[4];
    f32 alpha;
    s16 i;

    record = arg0->owner;
    if (record == NULL) {
        return;
    }
    if (arg0->status == 0) {
        return;
    }
    if (func_81600DA8(arg1, arg0) == 0) {
        return;
    }
    alpha = 1.0f - func_81311368(arg0, rect);
    Fragment11_DrawThickPanelFrame(rect[0], rect[1], rect[2], rect[3]);
    func_81608044(rect[0] + 8, rect[1] + 8, rect[2] - 0x13, rect[3] - 0x13, alpha,
                  (s32 *)(D_81312170 + *(s8 *)record * 3));
    if (alpha > 0.1f) {
        return;
    }
    func_816073A0(rect);
    Font_ResetDrawState();
    Font_SetLineHeight(record->line_height);
    for (i = 0; i < record->entry_count; i++) {
        func_813114B8(arg0, i);
    }
    Font_EndDraw();
    if (arg0->index >= 0 && arg0->unk_1C != 0) {
        // The position summands are written box_y + unk_10 + product: IDO flattens
        // same-typed additions left to right, and only this order puts the two
        // loads and the addu of the product last (any other order scores 205-360).
        func_81608918(arg0->box_x + record->unk_12 - 42,
                      arg0->box_y + record->unk_10 + record->line_height * arg0->index,
                      (f32 *)&arg0->unk_08);
    }
    if (record->unk_04 != 0) {
        void *gfx;
        gfx = (void *)ResourceManager_GetTexture(0x11B, 0);
        gSPDisplayList(D_800D0510++, D_80094E38);
        Texture_Draw(arg0->box_x + 17,
                      arg0->box_y + arg0->box_height / 2 - Texture_GetHeight(gfx),
                      gfx, 0, 0);
        gSPDisplayList(D_800D0510++, D_80094F50);
    }
    func_81607408();
}

/* mkdraft:func_81311894 begin */



void func_81311894(Frag14State *arg0) {
    s16 count;
    s32 spare; // FAKE: unused word at 0x20(sp); keeps the frame at 0x28
    u16 flags;
    ControllerState *entry;
    Frag14Record *record;


    record = (Frag14Record *)*(void **)arg0;
    count = record->entry_count;
    if (arg0->unk_1A >= 0) {
        entry = &D_800CE060[arg0->unk_1A];
        flags = entry->buttonsRepeat;
        if (entry->buttonsRepeat & 0x8000) {
            s16 idx = arg0->index;
            arg0->status = 3;
            if (idx >= 0) {
                Audio_PlayCue(arg0->owner->entries[idx].sfx);
            }
        } else if (entry->buttonsRepeat & 0x4000) {
            Audio_PlayCue(record->cancelSfx);
            arg0->index = -1;
            arg0->status = 3;
        }
        if (arg0->unk_1C != 0) {
            if (flags & 0x800) {
                Audio_PlayCue(1);
                arg0->index = arg0->index - 1;
                if (arg0->index < 0) {
                    arg0->index = count - 1;
                }
            } else if (flags & 0x400) {
                Audio_PlayCue(1);
                arg0->index = arg0->index + 1;
                if (arg0->index >= count) {
                    arg0->index = 0;
                }
            }
        }
    }
    arg0->unk_04 = 16.0f;
}
/* mkdraft:func_81311894 end */

extern f32 func_816092FC(void);
void func_813119E4(Frag14State *arg0) {
    f32 step = func_816092FC();
    arg0->unk_04 += step;
    if (arg0->unk_04 >= 16.0f) {
        arg0->unk_04 = 16.0f;
        arg0->status = 2;
    }
}

void func_81311A3C(Frag14State *arg0) {
    f32 step = func_816092FC();
    arg0->unk_04 -= step;
    if (arg0->unk_04 <= 0.0f) {
        arg0->unk_04 = 0.0f;
        arg0->status = 4;
    }
}

void func_81311A90(Frag14State *arg0) {
    arg0->unk_04 = 0.0f;
}

void func_81311A9C(Frag14State *arg0) {
    arg0->owner = NULL;
    arg0->unk_04 = 0.0f;
}
void func_81311AAC(Frag14State *arg0, void *arg1) {
    s32 flag = 0;
    s16 rect[4];

    if (arg0->owner != NULL) {
        switch (arg0->status) {
        case 2:
            func_81311894(arg0);
            flag = arg0->unk_1C;
            break;
        case 1:
            func_813119E4(arg0);
            flag = 1;
            break;
        case 3:
            func_81311A3C(arg0);
            flag = 1;
            break;
        case 4:
            func_81311A90(arg0);
            break;
        case 0:
            func_81311A9C(arg0);
            return;
        default:
            return;
        }
        func_81311368(arg0, rect);
        func_81600A34(arg1, arg0, flag, rect[0], rect[1], rect[2], rect[3]);
    }
}

void func_81311B98(Frag14State *arg0, void *arg1, s32 arg2, s32 arg3) {
    s32 sp20 = arg2;

    func_813110F0(arg0, arg1, arg3);
    switch (arg0->status) {
        case 2:
            arg0->unk_04 = 16.0f;
            return;
        case 0:
        case 4:
            arg0->unk_04 = 0.0f;
            break;
        case 1:
        case 3:
            break;
    }
    arg0->status = 1;
    arg0->index = 0;
    arg0->unk_1A = sp20;
}

void func_81311C18(Frag14State *arg0) {
    arg0->index = -1;
    switch (arg0->status) {
        case 0:
        case 4:
            arg0->unk_04 = 0.0f;
            return;
        case 2:
            arg0->unk_04 = 16.0f;
            break;
        case 1:
        case 3:
            break;
    }
    arg0->status = 3;
}

s32 func_81311C70(void *arg0, void *arg1, s32 arg2, s32 arg3) {
    Frag14State *state = arg0;
    Frag14Record *record = arg1;
    s16 result;
    s8 index;
    if ((record == state->owner) && (state->status == 4)) {
        index = state->index;
        state->status = 0;
        if (index >= 0) {
            result = record->entries[index].value;
        } else {
            result = record->fallback;
        }
        return (result << 16) >> 16;
    }
    if (state->status != 3) {
        func_81311B98(arg0, arg1, arg2, arg3);
    }
    return 0;
}

void func_81311CFC(Frag14State *arg0) {
    arg0->owner = NULL;
    arg0->index = -1;
    arg0->unk_1A = 0;
    arg0->status = 0;
    arg0->box_x = 0;
    arg0->box_y = 0;
    arg0->box_width = 0;
    arg0->box_height = 0;
    arg0->unk_04 = 0.0f;
    arg0->unk_08 = 0.0f;
}
