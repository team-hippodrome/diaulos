#include "global.h"
#include "controller.h"
#include "fragment14.h"
void func_81304BB0(Fragment14ConfirmPanel *arg0, s32 arg1) {
    s16 sp30[4];
    s16 sp28[4];
    f32 sp24;

    sp24 = arg0->unk_0C;
    arg0->unk_0C = 0.0f;
    Fragment14_InterpolatePanelRectangle(arg0, (u8 *)sp30);
    arg0->unk_0C = 16.0f;
    Fragment14_InterpolatePanelRectangle(arg0, (u8 *)sp28);
    if (arg1 != 0) {
        func_81609A90(sp30, sp28);
    } else {
        func_81609A90(sp28, sp30);
    }
    arg0->unk_0C = sp24;
}

void func_81304C3C(Fragment14ConfirmPanel *arg0, struct Fragment14State *arg1, s32 arg2) {
    arg0->state = 0;
    arg0->owner = arg1;
    arg0->controller = (u8)arg2;
    arg0->unk_10 = 0.0f;
    arg0->unk_0C = 0.0f;
}

Frag14Entry D_81312470[1] = { { 0x22, 2, 1, 0 } };


void func_81304C58(Fragment14ConfirmPanel *arg0, u8 *arg1) {
    if (arg1 == NULL) {
        arg0->unk_14 = 0;
    } else {
        memcpy(arg0->origin, arg1, sizeof(arg0->origin));
    }
    switch (arg0->state) {
        case 0:
        case 5:
            arg0->unk_0C = 0.0f;
            /* fall through */
        case 4:
            arg0->state = 1;
            arg0->cursor = 0;
            break;
        case 1:
        case 2:
        case 3:
            break;
    }
    func_81304BB0(arg0, 1);
}
f32 Fragment14_InterpolatePanelRectangle(Fragment14ConfirmPanel *arg0, u8 *arg1) {
    f32 progress;
    u8 *origin;

    origin = (u8 *)arg0->origin;
    progress = 1.0f;
    /* Keep the integer divisor: IDO lowers / 16.0f differently. */
    switch (arg0->state) {
    case 1:
        progress = arg0->unk_0C / 16;
        break;
    case 0:
    case 3:
    case 4:
    case 5:
        progress = arg0->unk_0C / 16;
        switch (arg0->cursor) {
        case 0:
            origin = func_81609530(0);
            break;
        case 1:
        case 2:
            origin = func_81609530(1);
            break;
        case 3:
            origin = func_81609530(0);
            break;
        }
        break;
    case 2:
    default:
        break;
    }
    func_8160945C((s16 *)arg1, (s16 *)origin, func_81609530(2), progress > 0.5f ? 1.0f : progress + progress);
    return progress;
}

s32 func_81304E14(Fragment14ConfirmPanel *arg0) {
    arg0->unk_0C = 0.0f;
    return 0;
}

f32 func_816092FC(void);
s32 func_81304E24(Fragment14ConfirmPanel *arg0) {
    arg0->unk_0C += func_816092FC();
    if (arg0->unk_0C >= 16.0f) {
        arg0->unk_0C = 16.0f;
        arg0->state = 2;
    }
    return 1;
}

extern void Audio_PlayCue(s32);
s32 Fragment14_UpdatePanelInput(Fragment14ConfirmPanel *arg0) {
    u16 pressed;
    ControllerState *controller;

    controller = &D_800CE060[arg0->controller];
    arg0->unk_0C = 16.0f;
    pressed = controller->buttonsRepeat;
    if (pressed & 0x8000) {
        switch (arg0->cursor) {
        case 0:
            if (func_81302290(arg0->owner) >= 10) {
                Audio_PlayCue(5);
                arg0->state = 3;
                break;
            }
            /* fall through */
        case 1:
        case 2:
            Audio_PlayCue(0xA3);
            arg0->state = 4;
            func_81304BB0(arg0, 0);
            break;
        case 3:
            Audio_PlayCue(3);
            arg0->state = 4;
            func_81304BB0(arg0, 0);
            break;
        }
    } else if (pressed & 0x4000) {
        arg0->cursor = 3;
        Audio_PlayCue(3);
        arg0->state = 4;
        func_81304BB0(arg0, 0);
    } else if (pressed & 0x400) {
        if (arg0->cursor < 3) {
            arg0->cursor++;
            Audio_PlayCue(1);
        }
    } else if (pressed & 0x800) {
        if (arg0->cursor > 0) {
            arg0->cursor--;
            Audio_PlayCue(1);
        }
    }
    return 1;
}

s32 func_8130500C(Fragment14ConfirmPanel *arg0) {
    s32 result;

    result = func_81311C70(&arg0->owner->menu, D_81311F40, arg0->controller, -1);
    arg0->unk_0C = 16.0f;
    if (result == 0) {
        goto done;
    }
    arg0->state = 2;
done:
    return 1;
}

s32 func_81305068(Fragment14ConfirmPanel *arg0) {
    arg0->unk_0C = (f32) (arg0->unk_0C - func_816092FC());
    if (arg0->unk_0C <= 0.0f) {
        arg0->unk_0C = 0.0f;
        arg0->state = 5;
    }
    return 1;
}

s32 func_813050C0(Fragment14ConfirmPanel *arg0) {
    arg0->unk_0C = 0.0f;
    return 0;
}
void Fragment14_UpdatePanelState(Fragment14ConfirmPanel *arg0, void *arg1) {
    s16 rectangle[4];
    s32 active;

    active = 0;
    switch (arg0->state) {
    case 0:
        active = func_81304E14(arg0);
        break;
    case 1:
        active = func_81304E24(arg0);
        break;
    case 2:
        active = Fragment14_UpdatePanelInput(arg0);
        break;
    case 3:
        active = func_8130500C(arg0);
        break;
    case 4:
        active = func_81305068(arg0);
        break;
    case 5:
        active = func_813050C0(arg0);
        break;
    }
    Fragment14_InterpolatePanelRectangle(arg0, (u8 *)&rectangle);
    func_81600A34(arg1, arg0, active, rectangle[0], rectangle[1], rectangle[2], rectangle[3]);
}
extern Gfx *D_800D0510;
// PORT: D_80094D90 is declared in a header
extern void Gfx_FillRectRgb(s16, s16, s16, s16, u8, u8, u8);
extern void Font_ResetDrawState(void);
extern void Font_SetActive(s32, s32);
extern void Font_SetLineHeight(s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
// PORT: Text_GetString is declared in port_types.h
extern void Font_Printf(s32, s32, const char *, ...);
extern void Font_PrintfAligned(s32, s32, s32, const char *, ...);
extern void Font_EndDraw(void);
extern void func_81607408(void);
void Fragment14_DrawPanelContents(Fragment14PanelRect *rectangle, f32 arg1, s32 arg2, f32 *arg3, void *arg4) {
    s32 lower_height;
    s32 lower_y;
    s32 header_height;
    s32 text_x;
    s32 index;

    lower_height = (s32)(122.0f * arg1);
    lower_y = rectangle->y + rectangle->height - lower_height - 12;
    text_x = (s32)(rectangle->x + rectangle->width - 323.0f);
    func_816048E0(rectangle->x, rectangle->y, rectangle->width, rectangle->height, 0.0f);
    func_816073A0(rectangle);
    header_height = (s32)(34.0f * arg1);
    func_816054FC(rectangle->x + 7, rectangle->y + 7, rectangle->width - 17, header_height);
    gSPDisplayList(D_800D0510++, D_80094D90);
    Gfx_FillRectRgb(rectangle->x + 7, lower_y, rectangle->width - 17, lower_height, 120, 160, 255);
    func_81603598(106, 185, 9, -1, arg1);
    Font_ResetDrawState();
    Font_SetActive(8, 1);
    Font_SetLineHeight(28);
    Font_SetEnvColor(255, 255, 255, (s32)(255.0f * arg1));
    if (header_height >= 4) {
        Font_Printf(rectangle->x + 20, (s32)(rectangle->y + 14 - ((1.0f - arg1) * 34.0f)), Text_GetString(15, 0x4B));
        Font_PrintfAligned(rectangle->x + rectangle->width - 24, (s32)(rectangle->y + 14 - ((1.0f - arg1) * 34.0f)), 2,
            Text_GetString(15, *(s16 *)((u8 *)arg4 + 0x3E)));
        Font_Printf(rectangle->x + 53, lower_y + 12, Text_GetString(15, 0x4A));
    }
    Font_SetActive(16, 1);
    for (index = 0; index < 4; index++) {
        Font_Printf(text_x, rectangle->y + index * 32 + 53, Text_GetString(15, index + 0x46));
    }
    Font_EndDraw();
    if (arg1 > 0.99f && arg2 >= 0 && arg2 < 4) {
        func_81608918(text_x - 40, rectangle->y + arg2 * 32 + 53, arg3);
    }
    func_81607408();
}
void Fragment14_DrawSelectionPanel(Fragment14ConfirmPanel *arg0, void *arg1) {
    u8 rectangle[8];
    f32 progress;
    f32 opacity;

    if (arg0->state != 0 && func_81600DA8(arg1, arg0) != 0) {
        progress = Fragment14_InterpolatePanelRectangle(arg0, (u8 *)rectangle);
        if (progress > 0.5f) {
            opacity = (progress - 0.5f) * 2.0f;
        } else {
            opacity = 0.0f;
        }
        Fragment14_DrawPanelContents((Fragment14PanelRect *)rectangle, opacity, arg0->cursor, &arg0->unk_10,
            arg0->owner->data->unk_940);
    }
}

s32 Fragment14_GetPanelResult(Fragment14ConfirmPanel *arg0) {
    s32 index;

    if (arg0->state != 5) {
        return 0;
    }
    index = arg0->cursor;
    return index >= 3 ? -1 : index + 1;
}
