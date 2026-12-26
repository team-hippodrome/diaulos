#include "global.h"
#include "fragment11.h"
#include "47580.h"
#include "4AC10.h"
#include "4CC20.h"
#include "controller.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 Deck_FindFirstFreeTeamSlot(void);
void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
void func_80051830(void*, void*);
void func_80051864(void *, void *);
void Save_CommitTypedRecord(s32, s32);
s32 Save_GetEntryTrainerId(s32, s32);
s32 Save_GetEntryTrainerName(s32, s32, u8*);
s32 Save_SetEntryTrainerInfo(s32, s32, void*, u8*, u16);
s32 Save_FlushDirtyBanks(void);
s32 Save_SelectTeamGroup(s32);
s32 Save_ReadTeam(void*, s32);
s32 Save_WriteTeam(void*, s32);



void func_8160A270(PartyPanel *arg0) { // PORT: typed
    s32 i;

    for (i = 0; i < 6; i++) {
        arg0->entries[i].flags &= 0xFFFD;
    }
}
s32 func_8160A2E8(s32 arg0) {
    return ((arg0 % 3) * 0x9A) + 0xC;
}

s32 func_8160A31C(s32 arg0) {
    s32 quotient = arg0 / 3;
    return quotient * 65 + 9;
}

PartyPanel *func_8160A33C(PartyPanel *arg0, s32 arg1) { // PORT: typed
    while (arg1-- > 0) {
        arg0 = arg0->next;
    }
    return arg0;
}

PartyPanel *func_8160A360(PartyPanel *arg0, s32 arg1) { // PORT: typed
    while (arg1-- > 0) {
        arg0 = arg0->prev;
    }
    return arg0;
}

void func_8160A384(PartyPanel *arg0, s32 arg1, s32 arg2, s32 arg3) { // PORT: typed
    u8 pad[4];
    u8 buffer[0x180];
    PartyPanelEntry *src;
    u8 *dst;
    u8 *end;

    Save_SelectTeamGroup(arg1);
    _bzero(buffer, 0x180);
    src = arg0->entries;
    dst = buffer + 0x10;
    end = buffer + 0x178;
    while (dst != end) {
        func_80051864(src, dst);
        dst += 0x3C;
        src++;
    }
    buffer[0x178] = (u8)arg3;
    Save_WriteTeam(buffer, arg2);
    Save_SetEntryTrainerInfo(0x10, arg2, arg0->name, (u8 *)arg0->name, arg0->trainerId);
    Save_CommitTypedRecord(0x10, arg2);
}

/* mkdraft:func_8160A438 begin */
extern u8* Icon_LoadForPokemon(u8* destination, s32 id, u8* mon);// PORT: as defined in game/src/4CC20.c


s32 func_8160A438(PartyPanel *arg0, s32 arg1, s32 arg2) { // PORT: typed
    u8 pad[4];
    u8 buffer[0x180];
    PartyPanelEntry *entry;
    u8 *dst;

    _bzero(buffer, 0x180);
    Save_SelectTeamGroup(arg1);
    Save_ReadTeam(buffer, arg2);
    arg0->trainerId = Save_GetEntryTrainerId(0x10, arg2);
    Save_GetEntryTrainerName(0x10, arg2, (u8 *)arg0->name);
    entry = arg0->entries;
    dst = buffer + 0x10;
    while (dst != buffer + 0x178) {
        func_80051830(entry, dst);
        if (entry->species > 0) {
            Icon_LoadForPokemon(entry->icon, 0, (u8 *)entry);
        }
        dst += 0x3C;
        PARTY_PANEL_ENTRY_ID(entry) = 0;
        entry++;
    }
    return buffer[0x178];
}
/* mkdraft:func_8160A438 end */

/* mkdraft:func_8160A50C begin */

// Advances each nonzero byte of the six-byte group at 0x0B-0x10 of arg0 by
// (s32)(func_816092FC() * 8.0f); a byte whose sum reaches 0x100 stores 0 instead.
// Returns 1 when at least one byte of the group was nonzero. func_8160A6AC clears
// the same group.


s32 func_8160A50C(PartyPanel *arg0) { // PORT: typed
    f32 scale;
    s32 result;
    s32 value;
    s32 i;

    scale = func_816092FC();
    result = 0;
    for (i = 0; i < 6; i++) {
        if (arg0->flash[i] == 0) { // PORT: typed
            continue;
        }
        result = 1;
        value = arg0->flash[i] + (s32)(scale * 8.0f);
        if (value >= 0x100) {
            value = 0;
        }
        arg0->flash[i] = value;
    }
    return result;
}
/* mkdraft:func_8160A50C end */

// Clears bytes 0x0B-0x10 of arg0.
void func_8160A6AC(PartyPanel *arg0) { // PORT: typed
    s32 i;

    for (i = 0; i < 6; i++) {
        arg0->flash[i] = 0; // PORT: typed
    }
}

extern u8* Icon_LoadForPokemon(u8* destination, s32 id, u8* mon);// PORT: as defined in game/src/4CC20.c
void func_8160A6D0(PartyPanel *arg0, s32 arg1) { // PORT: typed
    if (arg0->entries[arg1].species != 0) {
        Icon_LoadForPokemon(arg0->entries[arg1].icon, 0x84, 0);
    }
}

extern u8* Icon_LoadForPokemon(u8* destination, s32 id, u8* mon);// PORT: as defined in game/src/4CC20.c
void func_8160A72C(PartyPanel *arg0) { // PORT: typed
    s32 i;

    for (i = 0; i < 6; i++) {
        Icon_LoadForPokemon(arg0->entries[i].icon, 0x84, 0);
    }
}

s32 func_8160A780(s32 arg0, s32 slot) {
    s32 i;
    s32 count;
    s32 removed;
    u8 buffer[384];

    removed = 0;
    count = Deck_FindFirstFreeTeamSlot();
    Save_SelectTeamGroup(arg0);
    for (i = slot; i < count; i++) {
        removed = 1;
        _bzero(buffer, sizeof(buffer));
        if (i + 1 < count) {
            Save_ReadTeam(buffer, i + 1);
        }
        Save_WriteTeam(buffer, i);
        Save_CommitTypedRecord(0x10, i);
    }
    if (removed) {
        Save_FlushDirtyBanks();
    }
    return removed;
}

s32 func_8160A844(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3) { // PORT: arg1 (the name) is a pointer
    u8 pad[4];
    u8 buffer[0x180];
    u8 *src;
    u8 *dst;
    u8 *zero_dst;

    Save_SelectTeamGroup(arg2);
    Save_ReadTeam(buffer, arg3);
    Save_GetEntryTrainerName(0x10, arg3, arg1);
    src = arg0;
    zero_dst = arg0;
    arg0 = buffer + 0x178;
    dst = buffer + 0x10;
    while (dst != arg0) {
        func_80051830(src, dst);
        dst += 0x3C;
        src += US_JP(0x60, 0x5C);
        zero_dst += US_JP(0x60, 0x5C);
        *(s32 *)(zero_dst - 8) = 0;
    }
    return buffer[0x178];
}

// The number of filled entries before the first empty one.
s32 func_8160A8DC(PartyPanel *arg0) { // PORT: typed
    s32 i = 0;
    if (arg0->entries[0].species != 0) {
        do {
            i++;
            if (i >= 6) {
                break;
            }
        } while (arg0->entries[i].species != 0);
    }
    return i;
}

s32 func_8160A920(PartyPanel *arg0) { // PORT: typed
    return arg0->cursor;
}

void func_8160A928(PartyPanel *arg0, s32 arg1) { // PORT: typed
    arg1 += 6;
    arg1 %= 6;
    arg0->previousCursor = arg1;
    arg0->cursor = arg1;
    arg0->cursorProgress = 0.0f;
}

void func_8160A94C(PartyPanel *arg0) { // PORT: typed
    s32 i;

    for (i = 0; i < 6; i++) {
        arg0->entries[i].species = 0;
    }
}

void func_8160A994(PartyPanel *arg0) { // PORT: typed
    func_8160A94C(arg0);
    arg0->trainerId = 0;
    arg0->name[0] = D_8160C2E0 & 0xFFFFu;
}

// Whether the panel is full.
// PORT: the N64 passes on the a0 its caller left (every caller's a0 is the panel), so this takes it.
s32 func_8160A9CC(PartyPanel *arg0) {
    return func_8160A8DC(arg0) >= 6;
}

/* mkdraft:func_8160A9F0 begin */


// The lowest level total of any three of the panel's Pokemon (600 at most).
s32 func_8160A9F0(PartyPanel *arg0) { // PORT: typed
    s32 limit = func_8160A8DC(arg0);
    s32 best_sum = 0x258;
    s32 i, j, k;

    for (i = 0; i < limit; i++) {
        for (j = i + 1; j < limit; j++) {
            for (k = j + 1; k < limit; k++) {
                s32 sum = arg0->entries[i].level + arg0->entries[j].level + arg0->entries[k].level;
                if (best_sum >= sum) {
                    best_sum = sum;
                }
            }
        }
    }
    return best_sum;
}
/* mkdraft:func_8160A9F0 end */

extern void func_81607360(s16 *arg0); // PORT: as defined in src/fragments/menu_widget_library/fragment11_D9DE0.c
extern void func_81607408();
extern void func_81600F0C(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);// PORT: as defined in game/src/fragments/menu_widget_library/fragment11_D7BC0.c
extern void Icon_Draw(s32 arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4);// PORT: as defined in game/src/4CC20.c
extern void func_816099E0(s32, s32, s32, f32);
// PORT: Text_GetString is declared in port_types.h

// PORT: arg4 (the frame color), arg5 (the title bar's widget id), arg7 (the clip rect) and arg8 (the icon drawn
// for empty entries) are pointers (were s32s).
void func_8160ABF0(s32 arg0, s32 arg1, PartyPanelEntry *arg2, u8 *arg3, u8 *arg4, void *arg5, f32 arg6, s16 *arg7,
                   u8 *arg8, s32 arg9) {
    s32 i;
    s32 x;
    s32 y;
    u8 *p;
    f32 a;
    char *s4;

    if (arg7 != 0) {
        func_81607360(arg7);
    }
    if (arg5 != 0) {
        func_81600F0C(arg5, arg0, arg1 - 0x12, 0x1D9, 0x12);
    } else {
        func_81608044(arg0, arg1 - 0x12, 0x1D9, 0x12, 0.0f, (s32 *)&D_8160BF1C);
    }
    if (arg9 != 0) {
        func_81607408();
    }
    func_81604944(arg0, arg1, 0x1D9, 0x8F, arg4 != 0 ? (s32 *)arg4 : (s32 *)&D_8160BF14, (s32 *)&D_8160BF10);
    gSPDisplayList(D_800D0510++, D_80094E38);
    a = 255.0f * arg6;
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, (u32)a);
    for (i = 0; i < 6; i++) {
        p = arg8;
        if (arg2[i].species != 0) {
            p = arg2[i].icon;
        }
        if (p != 0) {
            x = func_8160A2E8(i);
            Icon_Draw(x + arg0, func_8160A31C(i) + arg1, p, 0, 1);
        }
    }
    if (i) {} // FAKE
    func_8160852C();
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, (u32)a);
    for (i = 0; i < 6; i++) {
        if (arg2[i].species != 0) {
            x = func_8160A2E8(i);
            y = func_8160A31C(i);
            func_81608550(x + arg0, y + arg1 + 0x29, arg2[i].item, 1, arg6);
        }
    }
    if (arg8 != 0) {
        for (i = 0; i < 6; i++) {
            f32 f = (f32)((u8 *)arg3)[i] / 255.0f;
            if (((u8 *)arg3)[i] != 0) {
                x = func_8160A2E8(i);
                y = func_8160A31C(i);
                func_816099E0(x + arg0 + 0x10, y + arg1 + 0x10, 1, f);
            }
        }
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, (s32)a);
    for (i = 0; i < 6; i++) {
        u8 *rec = (u8 *)&arg2[i];
        if (*rec != 0) {
            s4 = D_8160C2E4;
            Font_MeasureTextExtent(4, 1, (char *)rec + 0x34);
            if (rec[1] != 0) {
                s4 = Text_GetString(8, rec[1] - 1);
            }
            Font_SetActive(4, -1);
            y = func_8160A2E8(i);
            x = func_8160A31C(i);
            Font_Printf(y + arg0 + 0x29, x + arg1 + 0x16, D_8160C2E8, Text_GetString(0xD, 0x15), rec[0x1D]);
            Font_SetActive(4, 1);
            x = func_8160A2E8(i);
            Font_Printf(x + arg0 + 0x14, func_8160A31C(i) + arg1 + 0x29, s4);
            Font_SetActive(4, 1);
            y = func_8160A2E8(i);
            x = func_8160A31C(i);
            Font_Printf(y + arg0 + 0x29, x + arg1 + 2, D_8160C2F0, (char *)rec + 0x34, func_816087C8(rec));
        }
    }
    Font_EndDraw();
    func_81608A38(arg0, arg1, 7, arg6);
    if (arg7 != 0) {
        func_81607408();
    }
}

/* mkdraft:func_8160B128 begin */
extern void func_81607360(s16 *arg0); // PORT: as defined in src/fragments/menu_widget_library/fragment11_D9DE0.c
extern void func_81607408();
extern void func_81605D24(s32, s32, s32, s32, u8 *);
extern void func_8160615C(s32, s32, s32, f32);
extern void func_81605F94(s32, s32, s32, u8 *, f32);
extern void Font_ResetDrawState(void);
extern void Font_SetActive(s32, s32);
extern void Font_SetEnvColor(s32, s32, s32, s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h


void func_8160B128(s32 x, s32 y, s32 arg2, s32 arg3, s32 arg4, s8 *arg5, u16 arg6, s32 arg7, f32 scale, s16 *rect) { // PORT: rect is a pointer
    s32 valid;
    s32 cond;

    cond = arg7 > 0 && arg7 < 6;
    if (rect != 0) {
        func_81607360(rect);
    }
    valid = arg2 >= 0;
    func_81605D24(x - 6, y - 9, (cond ? 0xB1 : 0) + 0x121, 0x28, D_8160BF24[valid ? 4 : arg4]);
    if (valid) {
        func_8160615C(x, y, arg2 + 1, 1.0f);
    } else {
        func_81605F94(x - 1, y - 0x12, arg3, D_8160BF20, 1.0f);
    }
    if (cond) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetEnvColor(D_800D0510++, 0xFF, 0x6E, 0x3C, 0xFF);
        Texture_Draw(x + 0x12E, y - 0x11, ResourceManager_GetTexture(0x30, 0), 0, 0);
        gSPDisplayList(D_800D0510++, D_80094F50);
    }
    Font_ResetDrawState();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, (s32)(255.0f * scale));
    if (arg5[0] != 0) {
        Font_SetActive(8, 1);
        Font_Printf(x + 0x34, y - 0x11, (char *)arg5);
        Font_SetActive(4, 0);
        Font_Printf(x + 0x9F, y - 0xD, D_8160C2F8, Text_GetString(0xD, 9), arg6);
    }
    if (cond) {
        Font_SetActive(4, 0);
        Font_Printf(x + 0x142, y - 0xF, Text_GetString(0xF, arg7 + 0x3A));
    }
    Font_EndDraw();
    if (rect != 0) {
        func_81607408();
    }
}
/* mkdraft:func_8160B128 end */

extern void Ui_DrawSelectionCorners(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4, u8 arg5, u8 arg6, s32 arg7); // PORT: as defined in src/4AC10.c
extern void Ui_DrawGoldCorners(s32 arg0, s32 arg1, s32 arg2, s32 arg3); // PORT: as defined in src/4AC10.c
// PORT: arg7 (the title bar's widget id), arg8 (the clip rect) and arg13 (the icon for empty entries) are pointers.
void func_8160B3E0(PartyPanel *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, f32 arg6, void *arg7,
                   s16 *arg8, s32 arg9, s32 arg10, s32 arg11, s32 arg12, u8 *arg13) {
    s16 rect[4];
    s32 var_v1;

    func_8160ABF0(arg1, arg2, arg0->entries, arg0->flash, (arg3 < 0) ? arg0->color : NULL, arg7, arg6, arg8, arg13,
                  arg12);
    if (arg9 != 0) {
        var_v1 = func_8160A8DC(arg0);
    } else {
        var_v1 = 0;
    }
    func_8160B128(arg1, arg2, arg3, arg4, arg5, (s8 *)arg0->name, arg0->trainerId, var_v1, arg6, arg8);
    if (arg10 != 0) {
        func_8160B5BC(arg0, rect);
        if (arg11 == 2) {
            // PORT: another cursor on the screen moves the corners this frame. They share one phase, which every
            // Ui_DrawGoldCorners steps, so a second one would run both at twice the speed (better rental navigation)
            Ui_DrawPulsingCorners(rect[0] + arg1, rect[1] + arg2, rect[2], rect[3], (u16 *)D_80095114, 0xF0, 0xD4, 0x68, 0);
            return;
        }
        if (arg11 != 0) {
            Ui_DrawGoldCorners(rect[0] + arg1, rect[1] + arg2, rect[2], rect[3]);
            return;
        }
        Ui_DrawSelectionCorners(rect[0] + arg1, rect[1] + arg2, rect[2], rect[3], 0x96, 0x96, 0x5A, 0);
    }
}

extern void func_81604944(s32, s32, s32, s32, s32 *, s32 *);
extern void func_81607360(s16 *arg0); // PORT: as defined in src/fragments/menu_widget_library/fragment11_D9DE0.c
extern void func_81607408();
extern void func_81608A38(s32, s32, u8, f32);
void func_8160B54C(s32 arg0, s32 arg1, s16 *arg2) { // PORT: arg2 (the clip rect) is a pointer
    func_81607360(arg2);
    func_81604944(arg0, arg1, 0x1D9, 0x8F, &D_8160BF18, &D_8160BF10);
    func_81608A38(arg0, arg1, 7, 1.0f);
    func_81607408();
}

// The cursor's rect within the panel, between the previous and the current entry while it moves.
void func_8160B5BC(PartyPanel *arg0, s16 *arg1) { // PORT: typed
    f32 ratio;
    f32 inv_ratio;

    arg1[2] = 140;
    arg1[3] = 57;
    if (arg0->cursor == arg0->previousCursor) {
        arg1[0] = func_8160A2E8(arg0->cursor);
        arg1[1] = func_8160A31C(arg0->cursor);
        return;
    }
    ratio = arg0->cursorProgress / 4;
    inv_ratio = 1.0f - ratio;
    arg1[0] = (s16)((func_8160A2E8(arg0->cursor) * ratio) + (func_8160A2E8(arg0->previousCursor) * inv_ratio));
    arg1[1] = (s16)((func_8160A31C(arg0->cursor) * ratio) + (func_8160A31C(arg0->previousCursor) * inv_ratio));
}

// PORT: D_800CE060 is declared in a header
// Moves the cursor around the 3x2 grid with the D-pad; returns whether it is moving.
s32 func_8160B6E4(PartyPanel *arg0) { // PORT: typed
    s8 a3;
    s8 v1;
    u16 a2;
    ControllerState *entry;

    a3 = arg0->previousCursor;
    v1 = arg0->cursor;
    if (v1 == a3) {
        entry = &D_800CE060[arg0->controller];
        a2 = entry->buttonsRepeat;
        if ((a2 & 0x800) && (v1 >= 3)) {
            Audio_PlayCue(1);
            a3 = arg0->previousCursor;
            arg0->cursor -= 3;
            v1 = arg0->cursor;
        } else if ((a2 & 0x400) && (v1 < 3)) {
            Audio_PlayCue(1);
            a3 = arg0->previousCursor;
            arg0->cursor += 3;
            v1 = arg0->cursor;
        } else if ((a2 & 0x100) && (v1 % 3 != 2)) {
            Audio_PlayCue(1);
            a3 = arg0->previousCursor;
            arg0->cursor += 1;
            v1 = arg0->cursor;
        } else if ((a2 & 0x200) && (v1 % 3 != 0)) {
            Audio_PlayCue(1);
            a3 = arg0->previousCursor;
            arg0->cursor -= 1;
            v1 = arg0->cursor;
        }
    }
    return v1 != a3;
}

f32 func_816092FC();

s32 func_8160B828(PartyPanel *arg0) { // PORT: typed
    if (arg0->cursor != arg0->previousCursor) {
        arg0->cursorProgress = func_816092FC() + arg0->cursorProgress;
        if (arg0->cursorProgress >= 4.0f) {
            arg0->previousCursor = arg0->cursor;
            arg0->cursorProgress = 0.0f;
        }
        return 1;
    }
    arg0->cursorProgress = 0.0f;
    return 0;
}

void func_8160B8A8(PartyPanel *arg0, s32 arg1, u8 *arg2) { // PORT: typed; arg2 (the frame color) is a pointer
    arg0->previousCursor = 0;
    arg0->controller = arg1;
    arg0->color = arg2;
    arg0->cursor = arg0->previousCursor;
    arg0->cursorProgress = 0.0f;
    func_8160A6AC(arg0);
}

s32 func_8160B8E0(PartyPanel *arg0, PartyPanelEntry *arg1, s32 arg2, s32 arg3) { // PORT: typed
    PartyPanelEntry *entry = &arg0->entries[arg2];

    if (PARTY_PANEL_ENTRY_ID(entry) == 0 || PARTY_PANEL_ENTRY_ID(arg1) != PARTY_PANEL_ENTRY_ID(entry) ||
        arg1->species != entry->species) {
        *entry = *arg1;
        arg0->flash[arg2] = 1;
        if (arg3 != 0) {
            Audio_PlayCue(0x98);
        }
        return 1;
    }
    return 0;
}

s32 func_8160B9A0(PartyPanel *arg0, s32 arg1, s32 arg2) { // PORT: typed
    PartyPanelEntry *entry = &arg0->entries[arg1];
    if (entry->species != 0) {
        entry->species = 0;
        PARTY_PANEL_ENTRY_ID(entry) = 0;
        arg0->flash[arg1] = 1;
        if (arg2 != 0) {
            Audio_PlayCue(0x98);
        }
        return 1;
    }
    return 0;
}
