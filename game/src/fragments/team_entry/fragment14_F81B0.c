#include "global.h"
#include "fragment14.h"
#include "mod_cups.h" // PORT
#include "fragments/battle_setup_ui_support/fragment18.h"
#include "enhancements/enhancements.h" // PORT: level adjustment (an enhancement)
s32 func_81700974(s32 arg0, s32 arg1, s32 arg2, s32 arg3, const char *arg4, u8 *arg5, u8 *arg6, s32 arg7); // PORT: declaration kept from the port branch (merge)

// The rental/party setup screen's state machine: one slot (player) at a time, Fragment14State.active picks the
// phase (0 slot dialog, 1 rental list, 2 confirm panel, 3 controller dialog, 4 rental list for a chosen controller,
// 5-7 box view, 8 canceled, 9 done).

u8 func_8005D92C(s32);
u8 func_800606F4(s32);
extern void GbPak_EnablePullShutdown(u8);
extern s32 GbSave_LoadMainSaveAndBoxSpecies(s32);
extern s8 *HAL_Strcpy(s8 *, s8 *);

void func_81300020(s32 arg0) {
    main_pool_pop_state(0x50504354);
    main_pool_push_state(0x50504354);
    GbPak_EnablePullShutdown((u8)arg0);
    GbSave_LoadMainSaveAndBoxSpecies(arg0);
}

s32 func_81300064(s32 arg0) {
    if ((arg0 >= 0) && (arg0 < 4) && (func_8005D92C(arg0) == 7) && (func_800606F4(arg0) > 0)) {
        return 1;
    }
    return 0;
}

// Requests phase arg1; Fragment14_EnterSelectionState runs at the start of the next update.
void func_813000BC(Fragment14State *arg0, s32 arg1) {
    arg0->requested = arg1;
    arg0->pending = 1;
}

void func_813000DC(Fragment14PartyPanel *arg0) {
}

// Whether fewer than two slots are human players.
s32 func_813000E4(Fragment14State *arg0) {
    unk_D_8009DF70_24 *data = arg0->data;
    s32 count = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (data->unk_900[i] >= 0 && data->unk_900[i] < 4) {
            count++;
        }
    }
    return count < 2;
}

void Fragment14_UpdateTitleText(Fragment14State *arg0, s32 arg1) {
    char *text;

    if (arg1 != 0) {
        text = Text_GetString(0xF, 0x5D);
    } else if ((arg0->data->unk_950 & 0xFF00) == 0x200) {
        arg1 = arg0->data->unk_940->unk_3E;
        if (arg1 >= 0) {
            text = Text_GetString(0xF, arg1);
        } else {
            text = arg0->data->unk_940->name;
        }
    } else {
        text = Text_GetString(0xF, 0x2B);
    }
    if (text != arg0->title) {
        func_81700B8C(1, text);
        func_81700CDC(1);
        arg0->title = text;
    }
}

// The grid's controller mask: bit 0, plus the slot's controller.
void func_81300244(Fragment14State *arg0, s32 arg1, s32 arg2) {
    s32 *mask = (s32 *)&D_81312A40;

    func_81601A38(mask, 0);
    func_81601A78(mask, 1);
    if ((arg1 < 4) && (arg1 >= 0)) {
        func_81601B00(mask, arg1, 1);
    }
    Fragment14_ResetGrid((u8 *)&arg0->grid, 0x9B, 0xE1, arg2, mask);
}

// The current slot's controller, or 0 for a computer slot.
s32 func_813002D0(Fragment14State *arg0) {
    s8 value = arg0->data->unk_900[arg0->slot];

    if ((value < 4) && (value >= 0)) {
        return value;
    }
    return 0;
}

// The next slot from arg1 in direction arg2 that takes part (unk_900 >= -1), or one past either end.
s32 func_81300314(Fragment14State *arg0, s32 arg1, s32 arg2) {
    do {
        arg1 += arg2;
        if (arg1 < 0 || arg1 >= 4) {
            break;
        }
        if (arg0->data->unk_900[arg1] >= -1) {
            break;
        }
    } while (1);
    return arg1;
}

extern void GbPak_DisablePullShutdown(s32);

void func_81300350(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        GbPak_DisablePullShutdown(i & 0xFF);
    }
}

extern void GbSave_GetTrainerIdAndName(s32, void *);

// Sets up the rental list and the party panel for the current slot. arg1: the controller; arg2: the Game Pak slot
// whose trainer name to show; arg3: start from an empty party (else the slot's saved one).
void Fragment14_ConfigureControllerSelection(Fragment14State *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5,
                                             s32 arg6) {
    char name[16];
    s32 id;
    s64 info[2];
    unk_D_8009DF70_60 *party;

    if (arg2 < 4 && arg2 >= 0) {
        func_81300020(arg2);
        arg0->status = func_81300064(arg2);
    }
    func_81300244(arg0, arg2, arg1);
    func_81307DC0(&arg0->list, arg0, arg1, arg2, arg0->rentalTable);
    id = 0;
    name[0] = '\0'; // D_81312180, an empty string
    if (arg2 < 4 && arg2 >= 0) {
        GbSave_GetTrainerIdAndName(arg2, info);
        HAL_Strcpy((s8 *)name, (s8 *)info + 2);
        id = *(u16 *)info;
        if (func_81300064(arg2) != 0) {
            arg0->data->unk_955 |= 1 << arg0->slot;
        } else {
            arg0->data->unk_955 &= ~(1 << arg0->slot);
        }
    }
    party = (arg3 != 0) ? NULL : arg0->data->unk_000[arg0->slot];
    func_81302EE4(&arg0->party, arg0, name, id, party, arg0->color);
    func_8130A460(&arg0->list, arg4, arg6, func_81609530(3));
    func_81304178(&arg0->party, (arg3 != 0) ? func_81302290(arg0) : -1, arg5, arg6);
}

// Draws the setup panel's name and description rows, then keeps the description as the panel title. The 0x200/0x300
// values of the mode word pick row `index` of D_81311D30/D_81311D3C (one 3-byte color per row).
void func_81300570(Fragment14State *arg0) {
    s32 index = 0;
    char *name;
    char *text;
    BattleRules *rules = arg0->data->unk_940;

    func_817000A4();
    if ((arg0->data->unk_950 & 0xFF00) == 0x200) {
        name = Text_GetString(0xF, 0x30);
        text = (rules->unk_3E >= 0) ? Text_GetString(0xF, rules->unk_3E) : rules->name;
        index = 1;
    } else {
        text = Text_GetString(0xF, 0x2B);
        name = (rules->unk_3E >= 0) ? Text_GetString(0xF, rules->unk_3E) : rules->name;
        if ((arg0->data->unk_950 & 0xFF00) == 0x300) {
            index = 2;
        }
    }
    func_81700974(0, 0, 0x30, 0x10, name, D_81311D30 + index * 3, D_81311D3C + index * 3, arg0->data->unk_94C);
    func_81700974(1, 0x280, 0x30, 8, text, D_81311D30 + index * 3, D_81311D3C + index * 3, 0);
    func_81700C0C(0);
    func_81700C0C(1);
    arg0->title = text;
}

// Moves to the next taking-part slot in direction arg1 and picks its first phase.
void Fragment14_AdvanceSelectionSlot(Fragment14State *arg0, s32 arg1) {
    s32 next;

    next = func_81300314(arg0, arg0->slot, arg1);
    if (next < 0) {
        func_813000BC(arg0, 8);
    } else if (next >= 4) {
        func_813000BC(arg0, 9);
    } else {
        arg0->slot = next;
        switch ((u8)arg0->data->unk_93C[arg0->slot]) {
        case 4:
            memset(arg0->data->unk_000[arg0->slot], 0, sizeof(arg0->data->unk_000[arg0->slot]));
            func_813000BC(arg0, 5);
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 6:
            func_813000BC(arg0, 1);
            break;
        default:
            func_813000BC(arg0, 0);
            break;
        }
    }
}

extern u8 D_8009F860;
extern void PokeIcon_InitResourceArchives(void);
extern u8 *Icon_LoadForPokemon(u8 *destination, s32 id, u8 *mon); // PORT: as defined in game/src/4CC20.c
extern void Cont_SetRepeatDelays(s16, s16);
extern s32 Save_EnsureBankLoaded(s32);
extern s32 Save_SelectTeamGroup(s32);
extern void Deck_CompactRegisteredTeams(void);
extern u8 func_8005D8CC(s32);

void func_81300830(Fragment14State *arg0, u8 *arg1, unk_D_8009DF70_24 *arg2, u8 *arg3) {
    SceneLoadContext *resource;
    ModelPreviewState *model;
    s32 i;
    s8 value;

    memset(arg0, 0, sizeof(*arg0));
    if (D_8009F860 >= 4) {
        D_8009F860 = 1;
    } else if (D_8009F860 <= 0) {
        D_8009F860 = 1;
    }
    PokeIcon_InitResourceArchives();
    resource = PokeIcon_AllocLoadContext(1);
    model = ModelPreview_Create(resource, 0x38, 0x38);
    Icon_LoadForPokemon(arg0->emptyIcon, 0x84, NULL);
    arg0->data = arg2;
    arg0->data->unk_955 = 0;
    Cont_SetRepeatDelays(8, 2);
    if ((s8)arg0->data->unk_944 >= 0) {
        Save_EnsureBankLoaded(0);
        Save_EnsureBankLoaded(1);
        Save_SelectTeamGroup((s8)arg0->data->unk_944);
        Deck_CompactRegisteredTeams();
    }
    arg0->unk_1A13C = 0;
    arg0->mode = 0;
    memcpy(arg0->rect2, func_81609530(7), sizeof(arg0->rect2));
    memcpy(arg0->rect, arg0->rect2, sizeof(arg0->rect));
    arg0->active = -1;
    arg0->requested = -1;
    arg0->imageId = arg3;
    arg0->color[0] = 0xFF;
    arg0->color[1] = 0xFF;
    arg0->color[2] = 0xFF;
    arg0->rentalTable = Port_ModRentals_Table(arg1, arg2); // PORT: with the new Pokémon of the custom cups
    arg0->pending = 0;
    // Rules flag bit 26 (held items allowed): the detail window gets the item grid.
    func_8130E99C(&arg0->detail, (((arg0->data->unk_940->unk_40 << 5) >> 31) != 0) ? &arg0->grid : NULL, resource,
                  model);
    for (i = 3; i >= 0; i--) {
        value = arg0->data->unk_93C[i];
        if ((value >= 0) && (value < 4) && (func_8005D8CC(value) != 0)) {
            arg0->data->unk_93C[i] = -1;
        }
        if (arg0->data->unk_93C[i] < 0) {
            memset(arg0->data->unk_000[i], 0, sizeof(arg0->data->unk_000[i]));
        }
        if (arg0->data->unk_900[i] >= -1) {
            arg0->slot = i;
        }
    }
    arg0->slot = -1;
    Fragment14_AdvanceSelectionSlot(arg0, 1);
    func_81311CFC(&arg0->menu);
    func_81300570(arg0);
    main_pool_push_state(0x50504354);
}

void func_81300B48(Fragment14State *arg0) {
}

s32 Fragment14_GetSelectionExitStatus(Fragment14State *arg0) {
    switch (arg0->active) {
    case 8:
        return -1;
    case 9:
        return 1;
    default:
        return 0;
    }
}

void func_81300BA0(Fragment14State *arg0) {
    func_8130A570(&arg0->list, 0);
    func_81304208(&arg0->party);
    func_81311C18(&arg0->menu);
}

// Saves the party panel's six Pokemon (and its trainer name and id) into slot arg2 of the setup record.
void func_81300BE8(Fragment14State *arg0, Fragment14PartyPanel *arg1, s32 arg2) {
    unk_D_8009DF70_24 *data = arg0->data;
    s32 i;

    if (arg2 >= 0 && arg2 < 4) {
        for (i = 0; i < 6; i++) {
            // The 0x58-byte party record, then the id word.
            memcpy(&data->unk_000[arg2][i].unk_00, &arg1->base.entries[i], sizeof(data->unk_000[arg2][i].unk_00));
            memcpy(data->unk_000[arg2][i].unk_58, arg1->base.entries[i].id, 4);
        }
        // Rules flag bit 26 clear: no held items.
        if (((data->unk_940->unk_40 << 5) >> 31) == 0) {
            for (i = 0; i < 6; i++) {
                ((u8 *)&data->unk_000[arg2][i])[1] = 0;
            }
        }
        if (arg1->base.name[0] != 0) {
            HAL_Strcpy((s8 *)&data->unk_904[arg2], (s8 *)arg1->base.name);
            data->unk_934[arg2] = arg1->base.trainerId;
        } else {
            if (data->unk_900[arg2] >= 0 && data->unk_900[arg2] < 4) {
                HAL_Strcpy((s8 *)&data->unk_904[arg2], (s8 *)Text_GetString(15, data->unk_900[arg2] + 98));
            }
            data->unk_934[arg2] = 0;
        }
    }
}

// Phase 0: the slot dialog (rentals, Game Pak, box...).
void func_81300E34(Fragment14State *arg0) {
    s32 count;
    s16 *control;
    s32 idle;
    s32 result;

    func_81300350();
    arg0->status = 0;
    Fragment14_UpdateTitleText(arg0, 0);
    func_8130FC80(&arg0->dialog, (s8)arg0->data->unk_944 >= 0, arg0->data->unk_940->unk_34 != 14, arg0->color,
                  arg0->imageId);
    result = func_813002D0(arg0);
    idle = arg0->mode == 0;
    if (arg0->slot == 0) {
        control = func_81609530(5);
    } else {
        control = arg0->rect2;
    }
    count = func_81302290(arg0);
    func_8130FD10(&arg0->dialog, result, arg0->data->unk_93C[arg0->slot], arg0->data->unk_900[arg0->slot], arg0->slot,
                  idle, (unk_D_8130FD10 *)arg0->rect2, (unk_D_8130FD10 *)control, 0, count);
    arg0->mode = 1;
}

// Phase 1: the rental list.
void Fragment14_InitSelectionAdvance(Fragment14State *arg0) {
    s32 selected;
    s32 exhausted;

    selected = arg0->data->unk_93C[arg0->slot];
    exhausted = func_81300314(arg0, arg0->slot, 1) >= 4;
    Fragment14_UpdateTitleText(arg0, 0);
    func_81300350();
    arg0->status = 0;
    Fragment14_ConfigureControllerSelection(arg0, func_813002D0(arg0), selected, 0, 0, exhausted, exhausted);
    arg0->mode = 1;
}

// Phase 2: the confirm panel.
void Fragment14_InitSelectionPreview(Fragment14State *arg0) {
    Fragment14_UpdateTitleText(arg0, 1);
    func_81300350();
    arg0->status = 0;
    func_81304C3C(&arg0->confirm, arg0, func_813002D0(arg0));
    func_81304C58(&arg0->confirm, (u8 *)arg0->rect2);
    arg0->mode = 0;
}

// Phase 3: the controller dialog.
void func_813010B0(Fragment14State *arg0) {
    s32 count;
    s32 idle;
    s32 result;

    Fragment14_UpdateTitleText(arg0, 1);
    func_81300350();
    arg0->status = 0;
    func_8130FC80(&arg0->dialog, 0, arg0->data->unk_940->unk_34 != 14, arg0->color, arg0->imageId);
    result = func_813002D0(arg0);
    idle = arg0->mode == 0;
    count = func_81302290(arg0);
    func_8130FD10(&arg0->dialog, result, arg0->data->unk_93C[arg0->slot], arg0->data->unk_900[arg0->slot], arg0->slot,
                  idle, (unk_D_8130FD10 *)arg0->rect2, (unk_D_8130FD10 *)arg0->rect2, 1, count);
    arg0->mode = 1;
}

// Phase 4: the rental list for the controller picked in phase 3.
void Fragment14_InitSelectedController(Fragment14State *arg0) {
    s32 selected = arg0->selected;

    Fragment14_UpdateTitleText(arg0, 1);
    func_81300350();
    arg0->status = 0;
    if (selected >= 0 && selected < 4) {
        GbPak_EnablePullShutdown(selected);
    }
    Fragment14_ConfigureControllerSelection(arg0, func_813002D0(arg0), selected, 1, 0, 1, 0);
    arg0->mode = 1;
}

// The remembered box, when one player picks for everyone.
s8 func_8130125C(Fragment14State *arg0, unk_D_8009DF70_60 *arg1) {
    s32 count;
    s8 value;

    count = func_81302290(arg0);
    if (func_813000E4(arg0) != 0) {
        value = arg0->data->unk_954;
        if ((value >= 0) && (value < count)) {
            return value;
        }
    }
    return -1;
}

// Phase 5: the box view (pick a team).
void Fragment14_InitSelectionPanelMode0(Fragment14State *arg0) {
    s32 selected = 0;

    Fragment14_UpdateTitleText(arg0, 0);
    func_81300350();
    arg0->status = 0;
    if (arg0->slot == 0 && arg0->data->unk_93C[arg0->slot] == 4) {
        selected = func_8130125C(arg0, arg0->data->unk_000[arg0->slot]);
        if (selected < 0) {
            selected = 0;
        }
    }
    func_8130B220(&arg0->box, arg0, func_813002D0(arg0), selected);
    func_8130B320(&arg0->box, arg0->rect, 0, func_81300314(arg0, arg0->slot, 1) >= 4);
    arg0->mode = 0;
}

// Phase 6: the box view (store a team).
void Fragment14_InitSelectionPanelMode2(Fragment14State *arg0) {
    func_81300350();
    arg0->status = 0;
    Fragment14_UpdateTitleText(arg0, 1);
    func_8130B220(&arg0->box, arg0, func_813002D0(arg0), 0);
    func_8130B320(&arg0->box, arg0->rect, 2, 0);
    arg0->mode = 0;
}

// Phase 7: the box view (delete a team).
void Fragment14_InitSelectionPanelMode1(Fragment14State *arg0) {
    Fragment14_UpdateTitleText(arg0, 1);
    func_81300350();
    arg0->status = 0;
    func_8130B220(&arg0->box, arg0, func_813002D0(arg0), 0);
    func_8130B320(&arg0->box, arg0->rect, 1, 0);
    arg0->mode = 0;
}

void func_813014D0(Fragment14State *arg0) {
    Fragment14_UpdateTitleText(arg0, 0);
    func_81300350();
    arg0->status = 0;
}

void func_8130150C(Fragment14State *arg0) {
    Fragment14_UpdateTitleText(arg0, 0);
    func_81300350();
    arg0->status = 0;
}

void Fragment14_UpdateSlotDialog(Fragment14State *arg0, void *arg1) {
    s32 result;

    func_81310894(&arg0->dialog, arg1);
    result = func_8131109C(&arg0->dialog);
    func_8130F7B8(&arg0->dialog, arg0->rect);
    switch (result) {
    case 4:
        func_813000BC(arg0, 5);
        break;
    case 5:
        func_813000BC(arg0, 2);
        break;
    case -1:
        arg0->data->unk_93C[arg0->slot] = -1;
        Fragment14_AdvanceSelectionSlot(arg0, -1);
        break;
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
        arg0->data->unk_93C[arg0->slot] = result;
        func_813000BC(arg0, 1);
        break;
    default:
        break;
    }
}

void func_81301648(Fragment14State *arg0, void *arg1) {
    s32 result;

    func_8130A044(&arg0->list, arg1);
    func_81303EF4(&arg0->party, arg1);
    func_813000DC(&arg0->party);
    func_8130F2C4(&arg0->detail, arg1);
    Fragment14_UpdateGridState((u8 *)&arg0->grid, arg1);
    func_81311AAC(&arg0->menu, arg1);
    Fragment14_PortLevelPanel(&arg0->list, arg1); // PORT: level adjustment
    func_81306F74(&arg0->list, arg0->rect);
    result = func_81304AD0(&arg0->party);
    if (result == 0) {
        return;
    }
    if (result > 0) {
        func_81300BE8(arg0, &arg0->party, arg0->slot);
        Fragment14_AdvanceSelectionSlot(arg0, 1);
    } else if (result < 0) {
        memset(arg0->data->unk_000[arg0->slot], 0, sizeof(arg0->data->unk_000[arg0->slot]));
        arg0->data->unk_93C[arg0->slot] = -1;
        if (Port_ModCup_Active()) { // PORT: a custom cup has its rentals only, no "Choose from which entry?" to go back to
            Fragment14_AdvanceSelectionSlot(arg0, -1);
        } else {
            func_813000BC(arg0, 0);
        }
    }
}

void Fragment14_UpdateSelectionPreview(Fragment14State *arg0, void *arg1) {
    s32 result;

    Fragment14_UpdatePanelState(&arg0->confirm, arg1);
    result = Fragment14_GetPanelResult(&arg0->confirm);
    if (result < 0) {
        func_813000BC(arg0, 0);
    } else if (result > 0) {
        switch (result) {
        case 1:
            func_813000BC(arg0, 3);
            break;
        case 2:
            func_813000BC(arg0, 6);
            break;
        case 3:
            func_813000BC(arg0, 7);
            break;
        }
    }
    Fragment14_InterpolatePanelRectangle(&arg0->confirm, (u8 *)arg0->rect);
    func_81311AAC(&arg0->menu, arg1);
}

void Fragment14_UpdateSelectionPage(Fragment14State *arg0, void *arg1) {
    s32 result;

    func_8130A044(&arg0->list, arg1);
    func_81303EF4(&arg0->party, arg1);
    func_8130F2C4(&arg0->detail, arg1);
    Fragment14_UpdateGridState((u8 *)&arg0->grid, arg1);
    func_81311AAC(&arg0->menu, arg1);
    Fragment14_PortLevelPanel(&arg0->list, arg1); // PORT: level adjustment
    func_81306F74(&arg0->list, arg0->rect);
    result = func_81304AD0(&arg0->party);
    if (result > 0) {
        func_813000BC(arg0, 2);
    } else if (result < 0) {
        func_813000BC(arg0, 3);
    }
}

void Fragment14_UpdateControllerDialog(Fragment14State *arg0, void *arg1) {
    s32 result;

    func_81310894(&arg0->dialog, arg1);
    result = func_8131109C(&arg0->dialog);
    func_8130F7B8(&arg0->dialog, arg0->rect);
    switch (result) {
    case -1:
        func_813000BC(arg0, 2);
        break;
    case 0:
    case 1:
    case 2:
    case 3:
        arg0->selected = result;
        func_813000BC(arg0, 4);
        break;
    case 6:
        arg0->selected = -1;
        func_813000BC(arg0, 4);
        break;
    default:
        break;
    }
}

// Phase 5: a team was picked from a box (or the view was canceled).
void Fragment14_UpdateSelectionCommit(Fragment14State *arg0, void *arg1) {
    unk_D_8009DF70_24 *data = arg0->data;
    s32 result;

    func_8130C334(&arg0->box, arg1);
    func_81311AAC(&arg0->menu, arg1);
    func_8130F2C4(&arg0->detail, arg1);
    func_8130B3B8(&arg0->box, arg0->rect);
    result = func_8130CDD4(&arg0->box);
    if (result < 0) {
        if (func_813000E4(arg0) != 0 && arg0->slot == 0) {
            data->unk_954 = 0;
        }
        func_813000BC(arg0, 0);
    } else if (result > 0) {
        if (func_813000E4(arg0) != 0 && arg0->slot == 0) {
            data->unk_954 = result - 1;
        }
        if (func_8160A844((u8 *)data->unk_000[arg0->slot], (u8 *)&data->unk_904[arg0->slot], (s8)data->unk_944,
                          result - 1) != 0) {
            data->unk_955 |= 1 << arg0->slot;
        } else {
            data->unk_955 &= ~(1 << arg0->slot);
        }
        if (*(s8 *)&data->unk_904[arg0->slot] == 0) {
            HAL_Strcpy((s8 *)&data->unk_904[arg0->slot], (s8 *)Text_GetString(0xF, data->unk_900[arg0->slot] + 0x62));
        }
        data->unk_93C[arg0->slot] = 4;
        Fragment14_AdvanceSelectionSlot(arg0, 1);
        arg0->mode = 1;
    }
}

// Phases 6 and 7.
void func_81301BDC(Fragment14State *arg0, void *arg1) {
    func_8130C334(&arg0->box, arg1);
    func_81311AAC(&arg0->menu, arg1);
    func_8130F2C4(&arg0->detail, arg1);
    func_8130B3B8(&arg0->box, arg0->rect);
    if (func_8130CDD4(&arg0->box)) {
        func_813000BC(arg0, 2);
    }
}

void func_81301C54(Fragment14State *arg0, void *arg1) {
    func_8130C334(&arg0->box, arg1);
    func_81311AAC(&arg0->menu, arg1);
    func_8130F2C4(&arg0->detail, arg1);
    func_8130B3B8(&arg0->box, arg0->rect);
    if (func_8130CDD4(&arg0->box)) {
        func_813000BC(arg0, 2);
    }
}

void func_81301CCC(Fragment14State *arg0, void *arg1) {
}

void func_81301CD8(Fragment14State *arg0, void *arg1) {
}

void func_81301CE4(Fragment14State *arg0, void *arg1) {
    func_81311030(&arg0->dialog, arg1);
    func_8130F7B8(&arg0->dialog, arg0->rect);
}

void func_81301D28(Fragment14State *arg0, void *arg1) {
    func_8130881C(&arg0->list, arg1);
    func_8130302C(&arg0->party, arg1);
    func_8130DEB8(&arg0->detail, arg1);
    func_813060C8(&arg0->grid, arg1);
    func_81311650(&arg0->menu, arg1);
    Port_LevelAdjust_PanelDraw(arg1); // PORT: level adjustment
}

void func_81301D94(Fragment14State *arg0, void *arg1) {
    func_81311030(&arg0->dialog, arg1);
    func_8130F7B8(&arg0->dialog, arg0->rect);
}

void func_81301DD8(Fragment14State *arg0, void *arg1) {
    Fragment14_DrawSelectionPanel(&arg0->confirm, arg1);
    func_81311650(&arg0->menu, arg1);
}

void func_81301E14(Fragment14State *arg0, void *arg1) {
    func_8130881C(&arg0->list, arg1);
    func_8130302C(&arg0->party, arg1);
    func_8130DEB8(&arg0->detail, arg1);
    func_813060C8(&arg0->grid, arg1);
    func_81311650(&arg0->menu, arg1);
    Port_LevelAdjust_PanelDraw(arg1); // PORT: level adjustment
}

void func_81301E80(Fragment14State *arg0, void *arg1) {
    func_8130CB5C(&arg0->box, arg1);
    func_81311650(&arg0->menu, arg1);
    func_8130DEB8(&arg0->detail, arg1);
}

void func_81301EC4(Fragment14State *arg0, void *arg1) {
    func_8130CB5C(&arg0->box, arg1);
    func_81311650(&arg0->menu, arg1);
    func_8130DEB8(&arg0->detail, arg1);
}

void func_81301F08(Fragment14State *arg0, void *arg1) {
    func_8130CB5C(&arg0->box, arg1);
    func_81311650(&arg0->menu, arg1);
    func_8130DEB8(&arg0->detail, arg1);
}

void func_81301F4C(Fragment14State *arg0, void *arg1) {
}

void func_81301F58(Fragment14State *arg0, void *arg1) {
}

void Fragment14_EnterSelectionState(Fragment14State *arg0, s32 arg1) {
    arg0->pending = 0;
    arg0->requested = arg1;
    arg0->active = arg1;
    memcpy(arg0->rect2, arg0->rect, sizeof(arg0->rect2));
    switch (arg0->active) {
    case 0: func_81300E34(arg0); break;
    case 1: Fragment14_InitSelectionAdvance(arg0); break;
    case 2: Fragment14_InitSelectionPreview(arg0); break;
    case 3: func_813010B0(arg0); break;
    case 4: Fragment14_InitSelectedController(arg0); break;
    case 5: Fragment14_InitSelectionPanelMode0(arg0); break;
    case 6: Fragment14_InitSelectionPanelMode2(arg0); break;
    case 7: Fragment14_InitSelectionPanelMode1(arg0); break;
    case 8: func_813014D0(arg0); break;
    case 9: func_8130150C(arg0); break;
    default: break;
    }
}

void func_8130209C(Fragment14State *arg0, void *arg1) {
    if (arg0->pending != 0) {
        Fragment14_EnterSelectionState(arg0, arg0->requested);
    }
    switch (arg0->active) {
    case 0: Fragment14_UpdateSlotDialog(arg0, arg1); break;
    case 1: func_81301648(arg0, arg1); break;
    case 2: Fragment14_UpdateSelectionPreview(arg0, arg1); break;
    case 3: Fragment14_UpdateControllerDialog(arg0, arg1); break;
    case 4: Fragment14_UpdateSelectionPage(arg0, arg1); break;
    case 5: Fragment14_UpdateSelectionCommit(arg0, arg1); break;
    case 6: func_81301BDC(arg0, arg1); break;
    case 7: func_81301C54(arg0, arg1); break;
    case 8: func_81301CCC(arg0, arg1); break;
    case 9: func_81301CD8(arg0, arg1); break;
    }
    func_81609CB8();
}

void Fragment14_DrawSelectionState(Fragment14State *arg0, void *arg1) {
    switch (arg0->active) {
    case 0: func_81301CE4(arg0, arg1); break;
    case 1: func_81301D28(arg0, arg1); break;
    case 2: func_81301DD8(arg0, arg1); break;
    case 3: func_81301D94(arg0, arg1); break;
    case 4: func_81301E14(arg0, arg1); break;
    case 5: func_81301E80(arg0, arg1); break;
    case 6: func_81301EC4(arg0, arg1); break;
    case 7: func_81301F08(arg0, arg1); break;
    case 8: func_81301F4C(arg0, arg1); break;
    case 9: func_81301F58(arg0, arg1); break;
    default: break;
    }
}

extern s32 Deck_FindFirstFreeTeamSlot(void);

// The number of teams in the selected box (0 when none is selected).
s32 func_81302290(Fragment14State *arg0) {
    s8 value = arg0->data->unk_944;

    if (value < 0) {
        return 0;
    }
    Save_SelectTeamGroup(value);
    return Deck_FindFirstFreeTeamSlot();
}

s32 func_813022D8(Fragment14State *arg0) {
    return (s8)arg0->data->unk_944 >= 0;
}

extern void Save_FlushDirtyBanks(void);

// Stores the party panel arg1 as a new team in the selected box, if it has room.
s32 func_813022F4(Fragment14State *arg0, PartyPanel *arg1) {
    s32 count;

    if (func_813022D8(arg0) != 0) {
        count = func_81302290(arg0);
        if (count < 0xA) {
            func_8160A270(arg1);
            func_8160A384(arg1, (s8)arg0->data->unk_944, count, arg0->status);
            arg0->unk_1A13C = 1;
            Save_FlushDirtyBanks();
            return 1;
        }
    }
    return 0;
}
