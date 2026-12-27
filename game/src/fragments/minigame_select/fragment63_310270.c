#include "global.h"
#include "fragment63.h"
#include "44E70.h"
#include "dp_intro.h"
#include "36300.h"
#include "3D630.h"
#include "3280.h"
#include "3A00.h"
#include "40600.h"
#include "4CC20.h"
#include "fragment64_shared.h"
#include "geo.h"

// The four score panels (MinigameScorePanels, main menu N64 +0x8C): one 320x36 picture per player showing the
// portrait, nine marks for the games won and the total, plus the effect models that fly marks between panels.
// PORT: typed with host structs (were N64 offsets); the N64 offsets are given in fragment63.h.

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void Model_InitDisplayObject(u8*, s16, s16, void*);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
s32 func_87F0AFD0(u8*, f32*, f32*, s16*);
extern void func_87F0B4AC(void *, f32 *, f32 *, s16 *);
extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, s16 *, f32, f32, f32, s32, s32);
extern void func_87F0B24C(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void GeoRender_ApplyMaterialState();
extern void Audio_PlayDefaultSound(u16);
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script); // PORT: as defined in game/src/40600.c
extern void func_87E134C0(void);
extern void func_87E13490(void);
extern void func_87F0BD10();
extern void Audio_PlaySoundForPlayer(s32, u8, void *);
extern void GfxImage_FillRectangle(Gfx **, s32, s32, s32, s32, u16);

// PORT: the panel a slot shows (slot model.unk_000.unk_14 -> render data -> data; N64 slot 0x38, then 0xC)
#define PANEL(slot) ((MinigameScorePanel *)((MinigameRenderData *)(slot)->model.unk_000.unk_14)->data)
// PORT: an effect slot's record (N64 slot 0x38)
#define EFFECT(slot) ((MinigameEffectRecord *)(slot)->model.unk_000.unk_14)
#define MOTION_MOVING(motion) (*(s32 *)((motion) + 0x84))

// The player whose record is selected (MG_PLAYER_SELECTED), or -1.
int ListSlots_FindSelectedRecord(MinigameScorePanels *context) {
    s32 i;

    for (i = 0; i != 4; i++) {
        if (MG_SESSION_PLAYER(context->session, i)->flags & MG_PLAYER_SELECTED) {
            return i;
        }
    }
    return -1;
}

void func_87E0C93C(void) {
    MinigameModelSlot *state = D_87F119DC;
    func_87F0B4AC(PANEL(state)->motion, &state->model.unk_024.x, &state->model.unk_030.x, &state->model.unk_01E.x);
}

void func_87E0C974(s32 arg0, s32 arg1) {
    MinigameRenderData *context;

    if (arg0 == 5) {
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        context = (MinigameRenderData *)D_8009491C->unk_000.unk_14; // PORT: typed
        gSPSegment(D_800D0510++, 0xF, context->image->img_p);
        gSPDisplayList(D_800D0510++, context->displayList);
        GeoRender_ApplyMaterialState();
    }
}

// PORT: sets a colour by byte (the N64 stored the 0xRRGGBBAA word)
static void ListSlots_SetColor(SlotPanelColor *color, u32 rgba) {
    color->channels.r = rgba >> 24;
    color->channels.g = rgba >> 16;
    color->channels.b = rgba >> 8;
    color->channels.a = rgba;
}

void func_87E0CA2C(MinigameScorePanels *arg0, s32 arg1) {
    MinigameScorePanel *entry;
    s32 color1;

    entry = &arg0->entries[arg1];
    entry->index = arg1;
    entry->record = MG_SESSION_PLAYER(arg0->session, arg1);
    entry->resource = (*(u8 *)(arg0->session + 0x2182) & (1 << arg1)) ? arg1 + 6 : arg1 + 2;
    entry->tick = 0;
    entry->flags &= ~0x80;
    switch (arg1) {
        case 0:
            color1 = 0xC8D2FFFF;
            ListSlots_SetColor(&entry->color, 0x32325AFF);
            break;
        case 1:
            color1 = 0xC3FFC3FF;
            ListSlots_SetColor(&entry->color, 0x324632FF);
            break;
        case 2:
            color1 = 0xFFCDCDFF;
            ListSlots_SetColor(&entry->color, 0x5A3232FF);
            break;
        case 3:
            color1 = 0xFFF5A5FF;
            ListSlots_SetColor(&entry->color, 0x5A3C28FF);
            break;
    }
    func_87F0BD30(&entry->background, 0x140, 0x24, color1);
    ListSlots_ResetEntryState(arg0, arg1);
}

void func_87E0CB88(void) {
    ResourceManager_LoadTextureFile(0x1B2);
    ResourceManager_LoadTextureFile(0x160);
    ResourceManager_LoadTextureFile(0x1B4);
    ResourceManager_LoadTextureFile(0x161);
    ResourceManager_LoadTextureFile(0x19F);
}

void func_87E0CBC8(MinigameScorePanels *arg0) {
    void *temp = MainPool_AllocState(main_pool_get_available(), 0); // PORT: a pool (was s32)
    arg0->geo = process_geo_layout(temp, D_87E1A400);
    MainPool_FinalizeAllocation(temp);
}

void func_87E0CC18(MinigameScorePanels *arg0) {
    MinigameModelSlot *node;
    s32 i;
    f32 scale;

    func_87F0ADE0(&arg0->panel, 4);
    scale = 0.7f;
    for (i = 0; i < 4; i++) {
        func_87E0CA2C(arg0, i);
        node = func_87F0AEC0(&arg0->panel, func_87E0C93C, 0x0F000000, 320, 36, ListSlots_DrawPanel, &arg0->entries[i]);
        if (node != NULL) {
            ModelRenderer_ClearDisplayObject(&node->model);
            Model_InitDisplayObject(&node->model, 0, -1, arg0->geo);
            node->model.unk_030.z = scale;
            node->model.unk_030.y = scale;
            node->model.unk_030.x = scale;
            node->model.unk_024.x = D_87E1A434[i][0];
            node->model.unk_024.y = D_87E1A434[i][1];
            node->model.unk_024.z = D_87E1A434[i][2];
            func_87F0AFD0(arg0->entries[i].motion, &node->model.unk_024.x, &node->model.unk_030.x, &node->model.unk_01E.x);
            node->model.unk_000.unk_01 &= ~1;
        }
    }
    func_87E11E18(&arg0->effects, 3);
}

void func_87E0CD84(MinigameScorePanels *arg0) {
    func_87F02684(&arg0->panel.pool);
    func_87E134C0();
}

void func_87E0CDAC(MinigameScorePanels *arg0) {
    MinigameModelSlot *node;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        node->model.unk_000.unk_01 &= ~1;
    }
}

// Marks arg1's marks from its score on, arg2 of them, as new (pulsing).
void func_87E0CDDC(MinigameScorePanels *arg0, s32 arg1, s32 arg2) {
    MinigameScorePanel *entry = &arg0->entries[arg1];
    s32 start;
    s32 end;
    s32 i;

    entry->tick = 0;
    for (i = 0; i < *(s32 *)(arg0->session + 0x2188); i++) {
        start = entry->record->score;
        end = entry->record->score + arg2;
        if (start <= i && i < end) {
            entry->marks[i].flags |= 3;
        }
    }
}

// Marks arg1's last arg2 marks as lost (dimmed).
void func_87E0CE60(MinigameScorePanels *arg0, s32 arg1, s32 arg2) {
    MinigameScorePanel *entry = &arg0->entries[arg1];
    s32 i;
    s32 value;

    entry->tick = 0;
    for (i = 0; i < *(s32 *)(arg0->session + 0x2188); i++) {
        value = entry->record->score;
        if (i >= value - arg2 && i < value) {
            entry->marks[i].flags |= 5;
        }
    }
}

// Refresh nine slot flags and clear each slot value to -1.
void ListSlots_ResetEntryState(MinigameScorePanels *arg0, s32 arg1) {
    MinigameScorePanel *entry = &arg0->entries[arg1];
    MinigameScoreMark *slot = entry->marks;
    s32 i;

    for (i = 0; i < 9; i++, slot++) {
        if (i < entry->record->score) {
            slot->flags = 1;
        } else {
            slot->flags = 0;
        }
        if (i < *(s32 *)(arg0->session + 0x2188)) {
            slot->flags |= 8;
        }
        slot->value = -1;
    }
}

void func_87E0D0A0(MinigameScorePanels *arg0) {
    MinigameModelSlot *node;
    s32 i = 0;
    u8 *object;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        object = PANEL(node)->motion;
        func_87F0B1A4(object, &node->model.unk_024.x, D_87E1A464[i][0], D_87E1A464[i][1], D_87E1A464[i][2], i * 5 + 10, 0x5000);
        func_87F0B2F4(object, &node->model.unk_01E.x, 0.0f, 0.0f, 0.0f, i * 5 + 10, 0x8000);
        func_87F0B24C(object, &node->model.unk_030.x, 0.7f, 0.7f, 0.7f, i * 5 + 10, 0);
        i++;
    }
}

void func_87E0D18C(MinigameScorePanels *arg0) {
    MinigameModelSlot *node;
    s32 i = 0;
    u8 *object;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        object = PANEL(node)->motion;
        func_87F0B1A4(object, &node->model.unk_024.x, D_87E1A464[i][0], D_87E1A464[i][1], D_87E1A464[i][2], i * 5 + 5, 0x5000);
        func_87F0B2F4(object, &node->model.unk_01E.x, 0.0f, 0.0f, 0.0f, i * 5 + 5, 0x8000);
        func_87F0B24C(object, &node->model.unk_030.x, 0.7f, 0.7f, 0.7f, i * 5 + 5, 0);
        i++;
    }
}

void ListSlots_StartAlternatingAnimations(MinigameScorePanels *state) {
    MinigameModelSlot *node;
    s32 i = 0;
    u8 *object;
    f32 angle;
    s32 duration;
    f32 *position;

    for (node = state->panel.pool.head; node != NULL; node = node->next) {
        position = D_87E1A434[i];
        object = PANEL(node)->motion;
        angle = (i % 2) ? -360.0f : 360.0f;
        duration = (i % 2) * 5 + 10;
        func_87F0B1A4(object, &node->model.unk_024.x, position[0], position[1], position[2], duration, 0x2000);
        func_87F0B2F4(object, &node->model.unk_01E.x, 0.0f, angle, 0.0f, duration, 0);
        i++;
    }
}

void func_87E0D3A0(MinigameScorePanels *arg0) {
    func_87E0D18C(arg0);
}

void func_87E0D3C0(MinigameScorePanels *arg0) {
    arg0->mode = 3;
    arg0->timer = 0;
    arg0->count = *(s8 *)(arg0->session + 0x218D);
    func_87E0D18C(arg0);
}

void func_87E0D3F4(MinigameScorePanels *arg0) {
    arg0->mode = 4;
    arg0->timer = 0;
    func_87E0D18C(arg0);
}

void func_87E0D41C(MinigameScorePanels *arg0) {
    func_87E0D18C(arg0);
}

// Lifts the panels of the players with MG_PLAYER_FLAG20 set.
void func_87E0D43C(MinigameScorePanels *arg0) {
    MinigameModelSlot *node;
    s32 i = 0;
    s32 found = 0;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next, i++) {
        if (MG_SESSION_PLAYER(arg0->session, i)->flags & MG_PLAYER_FLAG20) {
            func_87F0B1A4(PANEL(node)->motion, &node->model.unk_024.x, node->model.unk_024.x, node->model.unk_024.y,
                          node->model.unk_024.z + 20.0f, 10, 0x1000);
            found = 1;
        }
    }
    if (found) {
        Audio_PlayDefaultSound(0xCF16);
    }
}

void func_87E0D500(MinigameScorePanels *arg0) {
    ListSlots_StartAlternatingAnimations(arg0);
}

void ListSlots_UpdateAlternatingAnimations(MinigameScorePanels *state) {
    MinigameModelSlot *node;
    s32 i = 0;
    MinigameScorePanel *object;
    f32 angle;
    s32 duration;
    f32 *position;

    for (node = state->panel.pool.head; node != NULL; node = node->next) {
        position = D_87E1A434[i];
        object = PANEL(node);
        if (object->record->score < *(s32 *)(state->session + 0x2188)) {
            angle = (i % 2) ? -360.0f : 360.0f;
            duration = (i % 2) * 5 + 10;
            func_87F0B1A4(object->motion, &node->model.unk_024.x, position[0], position[1], position[2], duration, 0x2000);
            func_87F0B2F4(object->motion, &node->model.unk_01E.x, 0.0f, angle, 0.0f, duration, 0);
        } else {
            func_87F0B1A4(object->motion, &node->model.unk_024.x, 0, 90.0f, node->model.unk_024.z, 20, 0x4000);
        }
        i++;
    }
}

void func_87E0D6BC(MinigameScorePanels *arg0) {
    MinigameModelSlot *node;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        func_87F0B1A4(PANEL(node)->motion, &node->model.unk_024.x, node->model.unk_024.x,
                      node->model.unk_024.y - -120.0f, node->model.unk_024.z, 30, 0x3000);
    }
}

void func_87E0D73C(MinigameScorePanels *arg0) {
    ListSlots_StartAlternatingAnimations(arg0);
}

void func_87E0D75C(MinigameScorePanels *arg0) {
    u8 *data;
    s32 index;

    arg0->mode = 2;
    arg0->timer = 0;
    arg0->count = 0;
    index = ListSlots_FindSelectedRecord(arg0);
    if (index == -1) {
        *(s8 *)(arg0->session + 0x218D) = 0;
        return;
    }
    data = arg0->session;
    if (MG_SESSION_PLAYER(data, index)->score + *(s8 *)(data + 0x218D) > *(s32 *)(data + 0x2188)) {
        *(s8 *)(data + 0x218D) = *(s32 *)(data + 0x2188) - MG_SESSION_PLAYER(data, index)->score;
    }
}

// Marks the best scores; returns 1 on a tie (the roulette then cycles among them).
s32 func_87E0D7D8(MinigameScorePanels *arg0) {
    s32 i;
    s32 max = 0;
    s32 count = 0;
    s32 ret;
    MinigameScorePanel *entry;

    func_87E0D18C(arg0);
    for (i = 0, entry = arg0->entries; i < 4; i++, entry++) {
        if (i == 0 || max < entry->record->score) {
            max = entry->record->score;
        }
    }
    arg0->selected = -1;
    for (i = 0, entry = arg0->entries; i != 4; i++, entry++) {
        if (max - entry->record->score == 0) {
            entry->flags |= 0x80;
            count++;
            if (arg0->selected == -1) {
                arg0->selected = i;
            }
        }
    }
    if (count == 1) {
        arg0->mode = 1;
        ret = 0;
    } else {
        arg0->mode = 0;
        ret = 1;
    }
    arg0->cycles = 0;
    arg0->timer = 0;
    arg0->cycleLimit = (Math_NextLcg() % 9) + 8;
    return ret;
}

// Marks the worst scores; a single one is pointed at.
void func_87E0D8EC(MinigameScorePanels *arg0) {
    s32 i;
    s32 min = 0;
    s32 count = 0;
    MinigameScorePanel *entry;

    func_87E0D0A0(arg0);
    for (i = 0, entry = arg0->entries; i < 4; i++, entry++) {
        if (i == 0 || entry->record->score < min) {
            min = entry->record->score;
        }
    }
    arg0->selected = -1;
    for (i = 0, entry = arg0->entries; i != 4; i++, entry++) {
        if (min - entry->record->score == 0) {
            entry->flags |= 0x80;
            count++;
            if (arg0->selected == -1) {
                arg0->selected = i;
            }
        } else {
            entry->flags &= 0x7F;
        }
    }
    if (count == 1) {
        arg0->mode = 0;
        arg0->timer = 0;
        arg0->cycles = 0x3C;
        func_87E13558(&arg0->panel.pool.items[arg0->selected], -123.0f, -2.0f, 0.0f, 1);
    } else {
        arg0->mode = 0;
        arg0->cycles = 0;
        arg0->timer = 0;
    }
    arg0->cycleLimit = (Math_NextLcg() % 9) + 4;
}

void func_87E0DA4C(MinigameScorePanels *arg0) {
    s32 i;
    MinigameModelSlot *node;

    arg0->mode = 4;
    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        node->model.unk_000.unk_01 |= 1;
    }
    for (i = 0; i != 4; i++) {
        ListSlots_ResetEntryState(arg0, i);
    }
    func_87E134C0();
    func_87E13490();
    func_87E13480(0);
    func_87E1366C();
}

void func_87E0DAE0(MinigameScorePanels *arg0, u8 *session) {
    arg0->phase = 1;
    arg0->session = session;
    arg0->mode = 4;
    arg0->timer = 0;
    arg0->selected = -1;
    func_87F0BD10();
    func_87E0CB88();
    func_87E0CBC8(arg0);
    func_87E0CC18(arg0);
}

// The tie roulette: the hand steps among the best panels until it has gone round cycleLimit times.
void ListSlots_UpdateEntryCycling(MinigameScorePanels *context) {
    s32 previous;

    if (context->timer > context->cycles) {
        previous = context->selected;
        do {
            context->selected++;
            if (context->selected >= 4) {
                context->selected = 0;
            }
        } while (!(context->entries[context->selected].flags & 0x80)); // PORT: the flag byte (was a bitfield)
        context->timer = 0;
        context->cycles++;
        func_87E13558(&context->panel.pool.items[context->selected], -123.0f, -2.0f, 0.0f, 1);
        if (previous == context->selected) {
            if (context->cycles <= context->cycleLimit) {
                context->cycles = context->cycleLimit;
            } else {
                Audio_PlayDefaultSound(0xCF01);
            }
        } else {
            Audio_PlayDefaultSound(0xCF01);
        }
    }
    if (context->cycleLimit < context->cycles) {
        context->mode = 1;
        context->timer = 0;
        func_87E13654();
        Audio_PlayDefaultSound(0xCF02);
    }
}

s32 func_87E0DC78(MinigameScorePanels *arg0) {
    s32 result = 0;
    if (arg0->timer >= 0x29) {
        result = 1;
    }
    return result;
}

// PORT: func_87F026E8 is declared in port_types.h

// A mark flying from one panel to another: pulses on arrival, then counts for the selected player.
void ListSlots_UpdateTransferAnimation(void) {
    MinigameModelSlot *state = D_87F119DC;
    MinigameScorePanels *context = state->data;
    MinigameEffectRecord *record = EFFECT(state);
    u8 *model = record->motion;
    f32 angle;
    f32 scale;
    f32 sine;
    s32 rounded;
    s32 selected;

    func_87F0B4AC(model, &state->model.unk_024.x, &state->model.unk_030.x, &state->model.unk_01E.x);
    if (MOTION_MOVING(model) != 0) {
        angle = ((f32)*(s32 *)(model + 0x6C) / (f32)*(s32 *)(model + 0x70)) * 180.0f * 182.04167f;
        if (angle >= 0.0f) {
            rounded = (s32)(angle + 0.5f);
        } else {
            rounded = (s32)(angle - 0.5f);
        }
        sine = D_80087E50[(u16)rounded >> 4];
        scale = 0.5f * sine + 1.0f;
        state->model.unk_030.z = scale;
        state->model.unk_030.y = scale;
        state->model.unk_030.x = scale;
        Audio_PlayDefaultSound(0xCE0E);
    }
    if (MOTION_MOVING(model) == 0) {
        selected = ListSlots_FindSelectedRecord(context);
        if (selected != -1) {
            MG_SESSION_PLAYER(context->session, selected)->score++;
            ListSlots_ResetEntryState(context, selected);
        }
        func_87F026E8(D_87F119D8, D_87F119DC);
        Audio_PlayDefaultSound(0xCF0C);
    }
}

// Sends a mark from the chosen panel (selected) to the selected player's panel.
void func_87E0DE34(MinigameScorePanels *arg0) {
    s32 slot;
    s32 selected;
    MinigamePlayerRecord *other;
    MinigamePlayerRecord *entry;
    MinigameModelSlot *t0;
    MinigameModelSlot *s2;
    MinigameModelSlot *obj;
    u8 *motion;

    selected = ListSlots_FindSelectedRecord(arg0);
    if (selected == -1) {
        slot = arg0->selected;
        entry = MG_SESSION_PLAYER(arg0->session, slot);
        selected = slot;
    } else {
        entry = MG_SESSION_PLAYER(arg0->session, selected);
        slot = arg0->selected;
    }
    other = MG_SESSION_PLAYER(arg0->session, slot);
    t0 = &arg0->panel.pool.items[slot];
    s2 = &arg0->panel.pool.items[selected];
    obj = func_87E12070(&arg0->effects, ListSlots_UpdateTransferAnimation, 0);
    if (obj != NULL) {
        obj->data = arg0;
        obj->model.unk_024 = t0->model.unk_024;
        obj->model.unk_024.x += ((-160.0f + (f32)(other->score * 0x1B + 0x10)) + 12.0f) * t0->model.unk_030.x;
        obj->model.unk_030 = t0->model.unk_030;
        motion = EFFECT(obj)->motion;
        func_87F0AFD0(motion, &obj->model.unk_024.x, &obj->model.unk_030.x, &obj->model.unk_01E.x);
        if ((((f32)Display_GetRefreshRate() / 60.0f) * 20.0f) >= 0.0f) {
            slot = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 20.0f) + 0.5f);
        } else {
            slot = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 20.0f) - 0.5f);
        }
        func_87F0B1A4(motion, &obj->model.unk_024.x,
                      (((-160.0f + (f32)(entry->score * 0x1B + 0x2B)) + 12.0f) * s2->model.unk_030.x) + s2->model.unk_024.x,
                      s2->model.unk_024.y, s2->model.unk_024.z, slot, 0);
    }
}

s32 func_87E0E110(MinigameScorePanels *arg0) {
    s32 sp24 = 0;
    s32 *sp20;
    s32 temp;

    sp20 = &arg0->entries[arg0->selected].record->score;
    if ((*(s8 *)(arg0->session + 0x218D) == arg0->count) && (arg0->effects.pool.used == 0)) {
        sp24 = 1;
    } else {
        if ((((f32)Display_GetRefreshRate() / 60.0f) * 20.0f) >= 0.0f) {
            temp = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 20.0f) + 0.5f);
        } else {
            temp = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 20.0f) - 0.5f);
        }
        if (temp + 1 < arg0->timer) {
            if (*sp20 == 0) {
                *(s8 *)(arg0->session + 0x218D) = arg0->count;
            } else if (arg0->count < *(s8 *)(arg0->session + 0x218D)) {
                func_87E0DE34(arg0);
                arg0->timer = 0;
                (*sp20)--;
                ListSlots_ResetEntryState(arg0, arg0->selected);
                arg0->count++;
            }
        }
    }
    return sp24;
}

// An effect that arrived: the player (record->player) gains a mark.
void func_87E0E2C8(MinigameModelSlot *arg0) {
    s32 player = EFFECT(arg0)->player;
    MinigameScorePanels *panels = arg0->data;
    MinigamePlayerRecord *record = MG_SESSION_PLAYER(panels->session, player);

    if (record->score < *(s32 *)(panels->session + 0x2188)) {
        record->score++;
        ListSlots_ResetEntryState(panels, player);
    }
}

void func_87E0E32C(void) {
    MinigameModelSlot *slot = D_87F119DC;
    MinigameEffectRecord *record = EFFECT(slot);
    u8 buf[4];

    func_87F0B4AC(record->motion, &slot->model.unk_024.x, &slot->model.unk_030.x, &slot->model.unk_01E.x);
    if (MOTION_MOVING(record->motion) != 0) {
        func_87E015F4(&slot->model.unk_024, (s8 *)buf);
        Audio_PlaySoundForPlayer(0xCE0E, ((u8 *)record)[3] /* PORT: the low byte of player (N64 byte 3) */, buf);
    }
    if (MOTION_MOVING(record->motion) == 0) {
        func_87E0E2C8(D_87F119DC);
        func_87F026E8(D_87F119D8, D_87F119DC);
        Audio_PlayDefaultSound(0xCF0C);
    }
}

// Sends one mark to every selected player whose score is below the target.
void func_87E0E3EC(MinigameScorePanels *arg0) {
    MinigamePlayerRecord *record;
    MinigameModelSlot *entry;
    MinigameModelSlot *node;
    s32 i;
    s32 frame;
    s32 offset;

    for (i = 0; i != 4; i++) {
        record = MG_SESSION_PLAYER(arg0->session, i);
        if (record->flags & MG_PLAYER_SELECTED) {
            entry = &arg0->panel.pool.items[i];
            if (record->score < *(s32 *)(arg0->session + 0x2188)) {
                node = func_87E12070(&arg0->effects, func_87E0E32C, i);
                if (node != NULL) {
                    node->data = arg0;
                    node->model.unk_024 = entry->model.unk_024;
                    node->model.unk_024.x += 160.0f;
                    node->model.unk_030 = entry->model.unk_030;
                    func_87F0AFD0(EFFECT(node)->motion, &node->model.unk_024.x, &node->model.unk_030.x, &node->model.unk_01E.x);
                    if ((((f32)Display_GetRefreshRate() / 60.0f) * 20.0f) >= 0.0f) {
                        frame = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 20.0f) + 0.5f);
                    } else {
                        frame = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * 20.0f) - 0.5f);
                    }
                    if ((((f32)Display_GetRefreshRate() / 60.0f) * (f32)(i * 2)) >= 0.0f) {
                        offset = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * (f32)(i * 2)) + 0.5f);
                    } else {
                        offset = (s32)((((f32)Display_GetRefreshRate() / 60.0f) * (f32)(i * 2)) - 0.5f);
                    }
                    func_87F0B1A4(EFFECT(node)->motion, &node->model.unk_024.x,
                        (((-160.0f + (f32)(record->score * 0x1B + 0x2B)) + 12.0f) * entry->model.unk_030.x) + entry->model.unk_024.x,
                        node->model.unk_024.y, node->model.unk_024.z, frame - offset, 0);
                }
            }
        }
    }
}

s32 func_87E0E714(MinigameScorePanels *arg0) {
    s32 sp24 = 0;
    s32 var_v1;

    if ((arg0->count == 0) && (arg0->effects.pool.used == 0)) {
        sp24 = 1;
    } else {
        if ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) >= 0.0f) {
            var_v1 = (s32) ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) + 0.5f);
        } else {
            var_v1 = (s32) ((((f32) Display_GetRefreshRate() / 60.0f) * 20.0f) - 0.5f);
        }
        if ((var_v1 + 1) < arg0->timer) {
            if (arg0->count > 0) {
                arg0->count--;
                func_87E0E3EC(arg0);
                arg0->timer = 0;
            }
        }
    }
    return sp24;
}

// Returns 1 once no panel is moving.
s32 func_87E0E850(MinigameScorePanels *arg0) {
    MinigameModelSlot *node;
    s32 result = 1;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        if (MOTION_MOVING(PANEL(node)->motion) != 0) {
            result = 0;
        }
    }
    return result;
}

s32 ListSlots_UpdateState(MinigameScorePanels *state) {
    s32 i;
    s32 result = 1;

    if (func_87E0E850(state)) {
        state->phase = 1;
    } else {
        state->phase = 0;
    }
    if (state->phase == 1) {
        switch ((u32)state->mode) {
            case 3:
                if (func_87E0E714(state)) result = 0;
                break;
            case 2:
                if (func_87E0E110(state)) result = 0;
                break;
            case 0:
                ListSlots_UpdateEntryCycling(state);
                break;
            case 1:
                if (func_87E0DC78(state)) result = 0;
                break;
            case 4:
                result = 0;
                break;
        }
    }
    for (i = 0; i < 4; i++) {
        state->entries[i].tick++;
    }
    func_87E120F8(&state->effects);
    func_87F0277C(&state->panel.pool);
    state->timer++;
    return result;
}


void ListSlots_DrawPanel(MinigameRenderData *context) {
    f32 angle;
    f32 pulse;
    s32 rounded;
    MinigameScorePanel *entry;
    MinigameScoreMark *slot;
    s32 frame;
    s32 i;

    entry = context->data;
    angle = (f32)(entry->tick % 360U) * 15.0f * 182.04167f;
    if (angle >= 0.0f) {
        rounded = (s32)(angle + 0.5f);
    } else {
        rounded = (s32)(angle - 0.5f);
    }
    pulse = 1.0f - D_80088E50[(u16)rounded >> 4];
    GfxImage_FillRectangle(&D_800D0510, 0, 0, 320, 36, 0xFFFE);
    func_87F0BD48(&entry->background);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetTextureFilter(D_800D0510++, G_TF_POINT);
    gDPSetRenderMode(D_800D0510++, G_RM_CLD_SURF, G_RM_CLD_SURF2);
    gDPSetCombine(D_800D0510++, 0x377E6E, 0x11FCF279);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0, 0, 0, 0);
    Texture_Draw(5, 5, ResourceManager_GetTexture(434, entry->resource), 0, 0);
    func_87F0D600(func_87E0167C(), entry->index, 5, 5, 1.0f, 1.0f);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetTextureFilter(D_800D0510++, G_TF_POINT);
    gDPSetRenderMode(D_800D0510++, G_RM_CLD_SURF, G_RM_CLD_SURF2);
    if (entry->record->flags & MG_PLAYER_TESTED) { // PORT: the flag byte (was (word << 17) >> 31)
        Texture_Draw(13, 0, ResourceManager_GetTexture(436, 0), 0, 0);
    }
    gDPPipeSync(D_800D0510++);
    slot = entry->marks;
    for (i = 0; i < 9; i++, slot++) {
        if (slot->flags & 8) {
            Texture_LoadBlock((u8 *)ResourceManager_GetTexture(352, D_87E1A494[5]));
            gDPSetCombine(D_800D0510++, 0xFFD3FF, 0xFFA6FF7F);
            gDPSetEnvColor(D_800D0510++, 0, 0, 0, 64);
            GfxRect_DrawTextured((s16)(i * 27 + 43), 6, 24, 24, 0, 0, 1024, 1024, 0);
        }
        if (slot->flags & 2) {
            slot->color.channels.a = 64.0f * pulse;
            slot->color.channels.r = slot->color.channels.g = slot->color.channels.b = 255;
            frame = 5;
        } else if (slot->flags & 4) {
            slot->color.channels.r = slot->color.channels.g = slot->color.channels.b = 64;
            frame = ((s32)entry->tick % 14) / 2;
        } else {
            slot->color.channels.r = slot->color.channels.g = slot->color.channels.b = 255;
            frame = ((s32)entry->tick % 14) / 2;
        }
        if (slot->flags & 1) {
            if (slot->color.channels.a < 245) {
                slot->color.channels.a += 10;
            } else {
                slot->color.channels.a = 255;
            }
            Texture_LoadBlock((u8 *)ResourceManager_GetTexture(352, D_87E1A494[frame]));
            gDPSetCombine(D_800D0510++, 0x50D2A1, 0xFFA7FFFF);
            gDPSetEnvColor(D_800D0510++, slot->color.channels.r, slot->color.channels.g, slot->color.channels.b, slot->color.channels.a);
            GfxRect_DrawTextured((s16)(i * 27 + 43), 6, 24, 24, 0, 0, 1024, 1024, 0);
        }
    }
    gDPPipeSync(D_800D0510++);
    gDPSetRenderMode(D_800D0510++, G_RM_CLD_SURF, G_RM_CLD_SURF2);
    gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFEF379);
    gDPSetEnvColor(D_800D0510++, entry->color.channels.r, entry->color.channels.g, entry->color.channels.b, entry->color.channels.a);
    Texture_Draw(286, 6, ResourceManager_GetTexture(353, 0), 0, 0);
    gDPPipeSync(D_800D0510++);
    gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF279);
    Texture_Draw(294, 10, ResourceManager_GetTexture(415, entry->record->score), 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

void func_87E0F124(MinigameScorePanels *arg0) {
    func_87F0AF4C(&arg0->panel);
}

// The panel slot of player arg1.
MinigameModelSlot *func_87E0F144(MinigameScorePanels *arg0, s32 arg1) {
    return &arg0->panel.pool.items[arg1];
}
