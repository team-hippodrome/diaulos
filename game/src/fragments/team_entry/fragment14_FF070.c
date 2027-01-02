#include "global.h"
#include "controller.h"
#include "fragment14.h"
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)
#include "mod_cups.h" // PORT
#include "44E70.h"
#include "47580.h"
#include "4AC10.h"
#include "4CC20.h"
#include "585D0.h"
#include "615D0.h"
#include "71E10.h"
#include "728D0.h"
#include "audio_cue_dispatch.h"
#include "controller.h"
#include "cheats.h" // PORT
#include "DiaulosPort.h" // PORT: LZ
#include "enhancements/battle_cards.h" // PORT: the trainer memory screen
#include "enhancements/enhancements.h" // PORT: better rental navigation (an enhancement)
#include "hippodrome/rental_nav.h" // PORT
#include "641E0.h"
#include "74020.h"

// The rental list: the deck pages (fragment14_FF070.c) the rental screen scrolls through, four Pokemon per page.

extern u8 D_8009F860;

s32 func_81306EE0(Fragment14RentalList *arg0, s32 arg1) {
    u8 v1 = D_8009F860;
    if (arg1 == arg0->deckCount) {
        if (v1 == 1) {
            return 4;
        }
        return v1;
    }
    return v1;
}

extern f32 (*D_8160BD1C)(f32);

s32 func_81306F20(Fragment14RentalList *arg0) {
    return (s32)(D_8160BD1C((16 - arg0->scale) / 16) * 23.0f);
}

// The list's frame color: highlighted while the party is full (states 1, 2 and 6) or while picking (2 and 5).
extern f32 (*D_8160BD08)(f32);
f32 func_81306F74(Fragment14RentalList *arg0, s16 *arg1) {
    f32 scale;
    s16 *color;

    color = arg0->color;
    if (arg0->state == 6 || arg0->state == 1 || arg0->state == 2) {
        if (arg0->unk_137F0 != 0) {
            color = func_81609530(func_81302BB0(&arg0->owner->party) ? 2 : 4);
        }
    }
    if (arg0->state == 5 || arg0->state == 2) {
        if (arg0->unk_137EC != 0) {
            color = func_81609530(8);
        }
    }
    scale = D_8160BD08(arg0->scale / 16);
    func_8160945C(arg1, color, func_81609530(3), scale);
    return scale;
}

void func_8130707C(Fragment14RentalList *arg0, s32 arg1) {
    s16 sp30[4];
    s16 sp28[4];
    f32 sp24;

    sp24 = arg0->scale;
    arg0->scale = 0.0f;
    func_81306F74(arg0, sp30);
    arg0->scale = 16.0f;
    func_81306F74(arg0, sp28);
    if (arg1 != 0) {
        func_81609A90(sp30, sp28);
    } else {
        func_81609A90(sp28, sp30);
    }
    arg0->scale = sp24;
}

// The scroll bar beside the list.
void func_81307128(Fragment14RentalList *arg0, s32 arg1, s32 arg2) {
    s32 sp38;
    s32 sp34;
    s32 n = (arg0->rows[arg0->deck].count + 3) / 4 - 2;

    arg0->unk_137B8 = (func_8160762C(arg0->scroll, n, &sp38, &sp34) - arg0->unk_137B8) * 0.35f + arg0->unk_137B8;
    // PORT: retail also passes sp38/sp34 (whether there is a page above/below); Fragment11_DrawScrollBar never reads them.
    Fragment11_DrawScrollBar(arg1 + 7, arg2 + 7, 0x13, 0x8E, arg0->unk_137B8);
}

void func_813071FC(void) {
}

Fragment14RentalPage *func_81307204(Fragment14RentalPage *arg0, s32 arg1) {
    while (arg1-- > 0) {
        arg0 = arg0->next;
    }
    return arg0;
}

// Whether the list is open and idle enough to draw the deck tabs.
s32 func_81307228(Fragment14RentalList *arg0) {
    if (arg0->scale < 16.0f) {
        return 0;
    }
    switch (arg0->state) {
    case 3:
    case 7:
    case 8:
    case 9:
    case 10:
        return 1;
    default:
        return 0;
    }
}

// The deck tabs, the deck selector and the left/right arrows. Widget ids are four-letter tags.
void func_8130728C(Fragment14RentalList *arg0, void *arg1, s32 arg2, s32 arg3) {
    s32 x;

    if (func_81307228(arg0) != 0 && func_81600DA8(arg1, (void *)0x54455854) != 0) { // 'TEXT'
        func_81600F0C(arg0->owner->imageId, (s16)(arg2 - 0x2F), (s16)(arg3 - 0x37), 0x280, 0x10);
        func_816078C4(arg2 + 0x111, arg3 - 0x37, arg0->state != 11, func_81306EE0(arg0, arg0->deck), arg0->deck,
                      arg0->deckCount);
    }
    if (func_81600DA8(arg1, (void *)0x424F5853) != 0) { // 'BOXS'
        if (arg0->unk_137E8 != 0) {
            func_81606B5C(arg2 + 0x30, arg3 - 0x20, arg0->mask, arg0->deckCount);
        } else {
            func_816068C0(arg2 + 0x57, func_81306F20(arg0) + arg3 - 0x20, arg0->mask, arg0->deckCount);
        }
    }
    if (func_81600DA8(arg1, (void *)0x4C5F4254) != 0) { // 'L_BT'
        x = (arg0->unk_137E8 != 0) ? 7 : 46;
        func_8160710C((s32)((f32)(arg2 + x) - arg0->x), func_81306F20(arg0) + arg3 - 0x23);
    }
    if (func_81600DA8(arg1, (void *)0x525F4254) != 0) { // 'R_BT'
        x = (arg0->unk_137E8 != 0) ? 0x1F9 : 0x1D4;
        func_816071AC((s32)((f32)(arg2 + x) + arg0->y), func_81306F20(arg0) + arg3 - 0x23);
    }
}

void func_813074E4(Fragment14RentalList *arg0, void *arg1, s32 arg2, s32 arg3) {
    arg2 += (arg0->unk_137E8 != 0) ? 0x30 : 0x57;
    arg3 = func_81306F20(arg0) + arg3 - 0x20;
    if (func_81600DA8(arg1, (void *)0x494E4449) != 0) { // 'INDI'
        func_81606F88(arg2, arg3, arg0->unk_137BC, arg0->unk_137E8);
    }
}

void func_81307570(Fragment14RentalList *arg0, void *arg1, s32 arg2, s32 arg3) {
    s32 offset = (arg0->unk_137E8 != 0) ? 0x30 : 0x57;
    if (arg0->scale < 16.0f) {
        return;
    }
    arg2 += offset;
    arg3 -= 0x20;
    if (func_81600DA8(arg1, arg0) == 0) {
        return;
    }
    func_81606FE0(arg2, arg3, arg0->unk_137BC, arg0->unk_137E8);
}

// Deck loading debug strings. No retail code references them.
#ifndef VERSION_JP
const char D_81312540[] = "Loading %d\n";
const char D_8131254C[] = "Loaded.\n";
#endif

extern s32 Deck_ReadEntries(u8 *buffer, s32 remaining, u8 *handle);
extern s32 GbSave_GetRecordListCount(s32 arg0, s32 arg1);
extern u8 *Deck_Open(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
extern s32 Deck_Close(u8 *arg0);
extern s32 Deck_SetCursor(u8 *, s32);
extern void Pokemon_RecalcStats(u8 *);
extern void Pokemon_HealFully(u8 *);
extern void Pokemon_FromPresetRecord(u8 *, u8 *);
extern void Icon_LoadForPokemon(u8 *, s32, u8 *);

// Fills row arg1 with the rentable Pokemon of deck arg1 (or of the rental table for the last row) and sorts it.
s32 func_81307600(Fragment14RentalList *arg0, s32 arg1) {
    u8 buffer[0x58];
    u8 *deck;
    s32 j;
    s32 mode;
    s32 handle;
    s32 total;
    s32 i;
    s32 k;
    Fragment14RentalRow *row;
    // PORT: the "Any Pokémon in the party" cheat: no rules, so the list holds every Pokemon of the cartridge (no eggs)
    BattleRules *rules = Port_CheatOnForPort(PORT_CHEAT_ANY_PARTY, arg0->controller) ? NULL : arg0->owner->data->unk_940;

    i = 0;
    row = &arg0->rows[arg1];
    row->count = row->unk_01 = 0;
    total = arg0->deckCount;
    if (arg1 < total) {
        mode = (arg1 == 0) ? 0x20 : 0x21;
        handle = (arg1 > 0) ? arg1 - 1 : 0;
        if (arg0->slot < 4 && arg0->slot >= 0 && GbSave_GetRecordListCount(arg0->slot, 0x21) >= arg1) {
            deck = Deck_Open(mode, arg0->slot, handle, 0);
            if (deck != NULL) {
                while (Deck_ReadEntries(buffer, 1, deck) != 0) {
                    if (!(buffer[0x1E] & 1) &&
                        (func_8007126C(rules, buffer[0] - 1, buffer[0x1D]) != 0 || // PORT: rules
                         Port_LevelAdjust_Lists(rules, buffer) != 0)) { // PORT: level adjustment
                        row->items[0][row->count] = buffer[0];
                        for (k = 1; k < 5; k++) {
                            row->items[k][row->count] = i;
                        }
                        row->count++;
                    }
                    i++;
                }
                Deck_Close(deck);
            }
        }
    } else if (arg1 == total && arg0->table != NULL) {
        row->count = arg0->table[0] + Port_ModRentals_Count(); // PORT: the custom cups' Pokémon follow the table's
        for (j = 0; j < row->count; j++) {
            row->items[0][j] = j < arg0->table[0] ? arg0->table[j * 0x18 + 5]
                                                  : MOD_RENTAL_SPECIES | Port_ModRentals_Row(j - arg0->table[0])[1];
            for (k = 1; k < 5; k++) {
                row->items[k][j] = j;
            }
        }
    }
    func_8130A88C(row);
    return row->count;
}

// Loads page arg2 of the current deck into arg1's four entries.
s32 func_8130785C(Fragment14RentalList *arg0, Fragment14RentalPage *arg1, s32 arg2) {
    s32 k;
    s32 idx;
    u8 *deck;
    s32 count;
    u16 buf[8]; // PORT: was u8
    Fragment14RentalRow *record;
    Fragment14RentalRow *rec2;
    s32 i;
    BattleRules *rules = Port_CheatOnForPort(PORT_CHEAT_ANY_PARTY, arg0->controller) ? NULL : arg0->owner->data->unk_940; // PORT

    arg1->unk_33A8 = arg0->slot;
    arg1->unk_33AA = arg0->deck;
    count = 0;
    for (i = 0; i < 4; i++) {
        arg1->entries[i].species = 0;
        memset(arg1->entries[i].id, 0, sizeof(arg1->entries[i].id));
    }
    if (arg0->deck < arg0->deckCount) {
        record = &arg0->rows[arg0->deck];
        if (arg0->slot < 4 && arg0->slot >= 0 && GbSave_GetRecordListCount(arg0->slot, 0x21) >= arg0->deck) {
            if (arg0->deck == 0) {
                deck = Deck_Open(0x20, arg0->slot, 0, 0);
            } else {
                deck = Deck_Open(0x21, arg0->slot, arg0->deck - 1, 0);
            }
            if (deck != NULL) {
                i = arg2 * 4;
                for (k = 0; k != 4; k++) {
                    if (i < record->count) {
                        idx = func_81306EE0(arg0, arg0->deck);
                        buf[count] = record->items[idx][i];
                        if (Deck_SetCursor(deck, buf[count]) != 0) {
                            count += Deck_ReadEntries((u8 *)&arg1->entries[k], 1, deck);
                            if (arg0->deck == 0) {
                                Pokemon_RecalcStats((u8 *)&arg1->entries[k]);
                            }
                            arg0->portFromLevel[arg1 - arg0->pages][k] =
                                Port_LevelAdjust_Fit(rules, (u8 *)&arg1->entries[k]); // PORT: level adjustment
                            Pokemon_HealFully((u8 *)&arg1->entries[k]);
                        }
                        i++;
                    }
                }
                Deck_Close(deck);
            }
        }
    } else if (arg0->table != NULL) {
        rec2 = &arg0->rows[arg0->deckCount];
        i = arg2 * 4;
        for (k = 0; k != 4; k++) {
            if (i < rec2->count) { // PORT: was the table's count, which is without the cups' Pokémon
                idx = func_81306EE0(arg0, arg0->deck);
                buf[count] = rec2->items[idx][i];
                if (buf[count] < arg0->table[0]) {
                    Pokemon_FromPresetRecord((u8 *)&arg1->entries[count], arg0->table + buf[count] * 0x18 + 4);
                    Port_ModCup_FinishRental((u8 *)&arg1->entries[count], arg0->table + buf[count] * 0x18 + 4); // PORT: one out of a save file
                } else { // PORT: a custom cup's Pokémon (mod_rentals.h)
                    Port_ModRentals_Show(1);
                    Pokemon_FromPresetRecord((u8 *)&arg1->entries[count], Port_ModRentals_Row(buf[count] - arg0->table[0]));
                    Port_ModRentals_Show(0);
                    arg1->entries[count].flags |= MOD_RENTAL_FLAG;
                }
                i++;
                arg1->entries[count].flags |= 4;
                count++;
            }
        }
    }
    for (i = 0; i < count; i++) {
        PartyPanelEntry *entry = &arg1->entries[i];

        Port_ModRentals_Show(entry->flags & MOD_RENTAL_FLAG); // PORT
        Icon_LoadForPokemon(entry->icon, 0, (u8 *)entry);
        Port_ModRentals_Show(0);
        if (arg0->deck >= arg0->deckCount) {
            entry->id[0] = 5;
        } else {
            entry->id[0] = arg0->slot + 1;
        }
        entry->id[2] = buf[i];
        entry->id[1] = arg0->deck;
        entry->id[3] = entry->species;
        if (entry->flags & MOD_RENTAL_FLAG) { // PORT: a deck of their own, as the game's can fill all of id[2]
            entry->id[0] = 6;
            entry->id[2] = buf[i] - arg0->table[0];
        }
    }
    // Rules flag bit 26 clear: the rules allow no held items.
    if (((arg0->owner->data->unk_940->unk_40 << 5) >> 31) == 0) {
        for (i = 0; i < count; i++) {
            arg1->entries[i].item = 0;
        }
    }
    return count;
}

// PORT: level adjustment: its panel, about the cartridge Pokemon under the list's cursor (none with the card open)
void Fragment14_PortLevelPanel(Fragment14RentalList *arg0, void *arg1) {
    BattleRules *rules = Port_CheatOnForPort(PORT_CHEAT_ANY_PARTY, arg0->controller) ? NULL : arg0->owner->data->unk_940;
    Fragment14RentalPage *page = func_81307204(arg0->page, arg0->row);
    s32 shown = Fragment14_PortListCursorShown(arg0) && arg0->deck < arg0->deckCount;

    Port_LevelAdjust_PanelUpdate(arg1, rules, shown ? (u8 *)&page->entries[arg0->column] : NULL,
                                 arg0->portFromLevel[page - arg0->pages][arg0->column]);
}

// Loads the three visible pages starting at the scroll position.
void func_81307C94(Fragment14RentalList *arg0) {
    s32 i;
    Fragment14RentalPage *page;

    page = arg0->page;
    i = 0;
    do {
        func_8130785C(arg0, page, arg0->scroll + i);
        i++;
        page = page->next;
    } while (i != 3);
}

// Points the rows' five sort orders into storage: 30 entries each per deck, 254 for the rental table row
// (PORT: MOD_RENTAL_ROWS).
void func_81307D08(Fragment14RentalList *arg0) {
    s32 offset = 0;
    s32 i;
    s32 j;
    s32 step;

    for (i = 0; i < arg0->deckCount + 1; i++) {
        step = (i != arg0->deckCount) ? 0x1E : MOD_RENTAL_ROWS;
        for (j = 0; j < 5; j++) {
            arg0->rows[i].items[j] = arg0->storage + offset;
            offset += step;
        }
    }
}

void func_81307DC0(Fragment14RentalList *arg0, struct Fragment14State *arg1, s32 arg2, s32 arg3, u8 *arg4) {
    s32 i;

    arg0->scroll = 0;
    arg0->portScrollRows = 1; // PORT
    arg0->owner = arg1;
    arg0->controller = arg2;
    arg0->state = 1;
    arg0->column = 0;
    arg0->row = 0;
    arg0->slot = arg3;
    arg0->page = &arg0->pages[0];
    arg0->timer = 0;
    arg0->delay = 1;
    arg0->scale = 0.0f;
    arg0->table = arg4;
    arg0->x = 0.0f;
    arg0->y = 0.0f;
    arg0->unk_137C4 = 0.0f;
    arg0->unk_137CC = 0.0f;
    arg0->mask = 0;
    arg0->nextState = 0;
    arg0->unk_137E8 = 1;
    arg0->deckCount = (arg0->unk_137E8 != 0) ? 15 : 10;
    for (i = 0; i < 6; i++) {
        arg0->pages[i].next = &arg0->pages[(i + 1) % 6];
        arg0->pages[i].prev = &arg0->pages[(i + 5) % 6];
    }
    func_81307D08(arg0);
    for (i = 15; i >= 0; i--) {
        if (func_81307600(arg0, i) > 0) {
            arg0->deck = i;
            arg0->mask |= 1 << i;
        }
    }
}

extern f32 func_816092FC(void);

// Adds this frame's step to D_81311F80 and returns 1 each time the total passes 30, keeping the
// remainder; returns 0 otherwise.
s32 func_81308014(void) {
    // Function-scope static: retail reloads its %hi for each access, which IDO does not
    // do for an extern or a file-scope static (both get one cached address register).
    static f32 D_81311F80 = 0.0f;

    D_81311F80 += func_816092FC();
    if (D_81311F80 > 30.0f) {
        D_81311F80 -= 30.0f;
        return 1;
    }
    return 0;
}

// IDO pads this object's .data section to 16 bytes, so the retail words at 0x81311F84-0x81311F8C
// are carried here to keep the following data blob in place. No code references them.
s32 D_81311F84[] = { 7680, 38400 };
f32 D_81311F8C = 0.43f;

extern Gfx *D_800D0510;
extern void func_816059CC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *color);
extern void Icon_Draw(s32 arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4);
// PORT: Text_GetString is declared in port_types.h
extern s32 func_81601EAC(u8, u8);
extern void func_81608550(s32, s32, s32, s32, f32);
extern Gfx D_80094E38[];
extern Gfx D_80094F50[];

// Draws one page (four Pokemon) of the list at (x0, y), clipped to the list frame at (x1, y1).
void func_81308078(Fragment14RentalList *arg0, s16 x0, s16 y, s16 x1, s16 y1, Fragment14RentalPage *arg5) {
    Fragment14PartyPanel *party = &arg0->owner->party;
    PartyPanelEntry *entries = arg5->entries;
    u8 col[4];
    s32 i;
    s32 sx;
    s32 item;
    char buf[0x1C];

    if (x1 + 0x224 < x0 || x0 + 0x224 < x1 || y + 0x28 < y1 || y1 + 0x9F < y) {
        return;
    }
    func_81605950();
    func_8160771C(arg5->unk_33AA, arg0->mask, arg0->deckCount);
    col[0] = 0;
    col[1] = 0;
    col[2] = 0;
    col[3] = arg0->scale * 100.0f / 16;
    for (i = 0; i < 4; i++) {
        sx = x0 + i * 0x80;
        if (sx > x1 + 0x224 || sx + 0x80 < x1) continue;
        if (entries[i].species == 0) continue;
        if (func_81304678(party, &entries[i]) || !func_8130456C(party, &entries[i])) {
            col[3] = 0x32;
        } else {
            col[3] = 0x64;
        }
        func_816059CC(sx - 8, y - 6, 0x85, 0x34, col);
    }
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, arg0->scale * 255.0f / 16);
    for (i = 0; i < 4; i++) {
        sx = x0 + i * 0x80;
        if (sx <= x1 + 0x224 && sx + 0x80 >= x1 && entries[i].species != 0) {
            Icon_Draw(sx + 2, y + 2, entries[i].icon, 0, 1);
        }
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(4, 1);
    for (i = 0; i < 4; i++) {
        sx = x0 + i * 0x80;
        if (sx <= x1 + 0x224 && sx + 0x80 >= x1 && entries[i].species != 0 && !func_81304678(party, &entries[i])) {
            if (func_8130456C(party, &entries[i])) {
                Font_SetEnvColor(0xFF, 0xFF, 0xFF, (s32)(arg0->scale * 255.0f / 16));
            } else {
                Font_SetEnvColor(0x96, 0x96, 0x96, (s32)(arg0->scale * 255.0f / 16));
            }
            Font_SetActive(4, 1);
            Font_Printf(sx + 0x29, y + 2, entries[i].name);
            Font_SetActive(4, -1);
            sprintf(buf, "%s %d", Text_GetString(0xD, 0x15), entries[i].level);
            Font_Printf(sx + 0x29, y + 0x16, buf);
        }
    }
    Font_EndDraw();
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, arg0->scale * 255.0f / 16);
    func_8160852C();
    for (i = 0; i < 4; i++) {
        s32 species = entries[i].species;

        sx = x0 + i * 0x80;
        item = entries[i].item;
        if (!func_81304678(party, &entries[i]) && sx <= x1 + 0x224 && sx + 0x80 >= x1 && species != 0) {
            func_81608550(sx + 0x65, y + 0x16, item,
                          func_81601EAC(item, (entries[i].flags & MOD_RENTAL_FLAG) ? 0 : species) != 0 /* PORT */ && func_81304884(party, item) == 0, arg0->scale / 16);
        }
    }
    func_8160324C(arg0->scale / 16);
    for (i = 0; i < 4; i++) {
        if (func_81304678(party, &entries[i])) {
            func_81603984(x0 + i * 0x80 + 0x2D, y + 0xA);
        }
    }
}

extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
extern void Gfx_FillRectRgb(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5, u8 arg6); // PORT: as defined in src/44E70.c
extern void Ui_DrawGoldCorners(s32, s32, s32, s32);
extern f32 (*D_8160BD00)(f32);
extern void func_81607408(void);
extern Gfx D_80094D90[];

// PORT: whether func_8130881C draws the list's cursor.
s32 Fragment14_PortListCursorShown(Fragment14RentalList *arg0) {
    return arg0->state == 3 || (arg0->state >= 7 && arg0->state <= 10);
}

// Draws the list: three pages, sliding sideways while changing decks (state 7) or vertically while
// scrolling (state 8), then the cursor.
void func_8130881C(Fragment14RentalList *arg0, void *arg1) {
    f32 fx;
    f32 fy;
    s16 pos[4]; // PORT: func_81306F74 writes a whole rectangle (retail declares two s16s)
    f32 r;
    s32 x;
    s32 y;
    s32 s1;
    s32 i;
    Fragment14RentalPage *page;
    s16 t1;
    f32 k;
    s32 sx;

    func_81306F74(arg0, pos);
    x = pos[0] + 0x1F;
    y = pos[1] + 0xB;
    func_8130728C(arg0, arg1, pos[0], pos[1]);
    if (func_81600DA8(arg1, arg0) == 0) {
        return;
    }
    func_813074E4(arg0, arg1, pos[0], pos[1]);
    Gfx_SetScissorRect(&D_800D0510, 0, 0, 0x280, 0x1E0);
    func_816048E0(pos[0], pos[1], 0x224, 0x9F, 0.0f);
    r = D_8160BD00((f32)arg0->timer / (f32)arg0->delay);
    if (arg0->delay < 0) {
        r = -r;
    }
    switch (arg0->state) {
    case 7:
        sx = (arg0->delay > 0) ? 0x1FB : -0x1FB;
        Gfx_SetScissorRect(&D_800D0510, (s16)x, (s16)y, 0x1F5, 0x86);
        gSPDisplayList(D_800D0510++, D_80094D90);
        Gfx_FillRectRgb((s16)((s16)(s32)((f32)x - 501.0f * r) - 6), (s16)y, 6, 0x86, 200, 200, 200);
        Gfx_FillRectRgb((s16)((s16)(s32)((f32)x - 501.0f * r) + 0x1F5), (s16)y, 6, 0x86, 200, 200, 200);
        t1 = sx + (s16)(s32)((f32)x - 501.0f * r);
        for (i = 0, s1 = y, page = arg0->page; i < 0x8D; i += 0x2F) {
            func_81308078(arg0, t1, (s16)s1, pos[0], pos[1], page);
            s1 += 0x2F;
            page = page->next;
        }
        for (i = 0, s1 = y; i != 0x8D; i += 0x2F) {
            func_81308078(arg0, (s16)(s32)((f32)x - 501.0f * r), (s16)s1, pos[0], pos[1], page);
            s1 += 0x2F;
            page = page->next;
        }
        func_81607408();
        func_81307128(arg0, pos[0], pos[1]);
        break;
    case 8:
        Gfx_SetScissorRect(&D_800D0510, (s16)x, (s16)y, 0x1F5, 0x86);
        s1 = (s16)(s32)((f32)y - 47.0f * r * arg0->portScrollRows); // PORT: by portScrollRows rows (retail: one)
        if (arg0->delay > 0) {
            page = func_81307204(arg0->page, 6 - arg0->portScrollRows); // PORT: (a ring of six; retail: prev)
            for (i = 0; i != 0x2F * (3 + arg0->portScrollRows); i += 0x2F) {
                func_81308078(arg0, (s16)x, (s16)(s1 + i), pos[0], pos[1], page);
                page = page->next;
            }
        } else {
            page = arg0->page;
            for (i = 0; i != 0x2F * (3 + arg0->portScrollRows); i += 0x2F) {
                func_81308078(arg0, (s16)x, (s16)(s1 + i - 0x2F * arg0->portScrollRows), pos[0], pos[1], page);
                page = page->next;
            }
        }
        Gfx_SetScissorRect(&D_800D0510, 0, 0, 0x280, 0x1E0);
        func_81307128(arg0, pos[0], pos[1]);
        break;
    default:
        page = arg0->page;
        for (i = 0, s1 = y; i != 0x8D; i += 0x2F) {
            func_81308078(arg0, (s16)x, (s16)s1, pos[0], pos[1], page);
            s1 += 0x2F;
            page = page->next;
        }
        func_81307128(arg0, pos[0], pos[1]);
        break;
    }
    fx = (f32)(arg0->column * 128 + x);
    fy = (f32)(arg0->row * 47 + y);
    if (arg0->state == 10) {
        k = (0.0f < r) ? -1.0f : 1.0f;
        fy += (r + k) * 47.0f;
    } else if (arg0->state == 9) {
        k = (0.0f < r) ? -1.0f : 1.0f;
        fx += (r + k) * 128.0f;
    }
    switch (arg0->state) {
    case 3:
    case 7:
    case 8:
    case 9:
    case 10:
        Ui_DrawGoldCorners((s32)fx, (s32)fy, 0x75, 0x28);
        break;
    default:
        break;
    }
    func_81307570(arg0, arg1, pos[0], pos[1]);
}

extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c

// State 11: the detail window is open on the selected Pokemon; 1 rents it, 2 backs out.
void func_81308E3C(Fragment14RentalList *arg0) {
    s32 value;
    s16 status;
    Fragment14RentalPage *page;

    status = func_8130F578(&arg0->owner->detail, &value);
    if (status > 0) {
        arg0->state = 3;
    }
    if (status == 1) {
        page = func_81307204(arg0->page, arg0->row);
        if (func_81304444(&arg0->owner->party, &page->entries[arg0->column], value) != 0) {
            arg0->dirty = 1;
        }
        arg0->state = 4;
    } else if (status == 2) {
        arg0->state = 3;
    }
}

// A: open the detail window on the Pokemon under the cursor, if it can be rented.
void func_81308F54(Fragment14RentalList *arg0) {
    Fragment14PartyPanel *party = &arg0->owner->party;
    Fragment14RentalPage *page;
    PartyPanelEntry *entry;
    s32 mode;
    s32 flags[8];
    s16 offset[4];
    s16 rect[4];
    s16 position[4];

    page = func_81307204(arg0->page, arg0->row);
    entry = &page->entries[arg0->column];
    if (func_8130456C(party, entry) != 0) {
        func_81306F74(arg0, offset);
        rect[0] = arg0->column * 128 + offset[0] + 31;
        rect[1] = arg0->row * 47 + offset[1] + 11;
        rect[2] = 117;
        rect[3] = 40;
        func_813049AC(party, position);
        func_81304788(party, flags, func_8160A920(&party->base));
        mode = func_81302BB0(party) ? 0x98 : 0x92;
        func_8130EB04(&arg0->owner->detail, arg0->controller, entry, 0, (unk_D_8130EB04 *)flags,
                      (unk_func_8130D45C *)rect, (unk_func_8130D45C *)position, mode);
        Audio_PlayCue(144);
        arg0->state = 11;
    } else {
        Audio_PlayCue(5);
    }
}

// B: take back the last pick, or leave the list when the party is empty.
void func_8130911C(Fragment14RentalList *arg0) {
    s32 result = func_8130437C(&arg0->owner->party);

    if (result == -1) {
        arg0->unk_137F0 = 0;
        arg0->dirty = 1;
        arg0->scale = 16.0f;
        arg0->state = 6;
        Audio_PlayCue(3);
    } else if (result == 1) {
        arg0->dirty = 1;
        arg0->state = 4;
        Audio_PlayCue(3);
    }
}

// Start: confirm the party.
void func_813091E0(Fragment14RentalList *arg0) {
    // PORT: retail also passes arg0 in a1; func_813042E4 takes one argument.
    if (func_813042E4(&arg0->owner->party) != 0) {
        arg0->dirty = 1;
        arg0->state = 4;
        Audio_PlayCue(2);
    } else if (Port_Enh_RentalNavigationEnabled()) {
        Audio_PlayCue(5); // PORT: not enough Pokemon yet
    }
}

// R: the next deck that has rentable Pokemon. Each row remembers its scroll position in unk_01.
void func_8130924C(Fragment14RentalList *arg0) {
    s16 index;
    s16 start;

    index = arg0->deck;
    start = arg0->deck;
    do {
        index = (index + 0x11) % 16;
    } while (index != start && arg0->rows[index].count == 0);

    if (index != start) {
        arg0->deck = index;
        arg0->page = func_81307204(arg0->page, 3);
        arg0->rows[start].unk_01 = arg0->scroll;
        arg0->scroll = arg0->rows[index].unk_01;
        Audio_PlayCue(10);
        func_81307C94(arg0);
        arg0->timer = 0;
        arg0->delay = 0x12;
        arg0->state = 7;
        arg0->unk_137DC = 1;
    }
}

// Z/L: the previous deck that has rentable Pokemon.
void func_81309394(Fragment14RentalList *arg0) {
    s16 next;
    s16 start;

    next = arg0->deck;
    start = arg0->deck;
    do {
        next = (next + 0xF) % 16;
    } while (next != start && arg0->rows[next].count == 0);

    if (next != start) {
        arg0->deck = next;
        Audio_PlayCue(10);
        arg0->page = func_81307204(arg0->page, 3);
        arg0->rows[start].unk_01 = arg0->scroll;
        arg0->scroll = arg0->rows[next].unk_01;
        func_81307C94(arg0);
        arg0->timer = 0;
        arg0->delay = -0x12;
        arg0->state = 7;
        arg0->unk_137E0 = 1;
    }
}

// Left.
void func_813094E0(Fragment14RentalList *arg0) {
    if (arg0->column > 0) {
        arg0->column--;
        arg0->timer = -1;
        arg0->delay = -7;
        arg0->state = 9;
        Audio_PlayCue(1);
    }
}

// Right.
void func_81309550(Fragment14RentalList *arg0) {
    if (arg0->column < 3) {
        arg0->column++;
        arg0->timer = 1;
        arg0->delay = 7;
        arg0->state = 9;
        Audio_PlayCue(1);
    }
}

// Scrolls the pages up one, over arg1 frames; arg2 keeps the slide going from where it is.
void func_813095C4(Fragment14RentalList *arg0, u16 arg1, s32 arg2) {
    if (arg0->scroll > 0) {
        if (func_8130785C(arg0, arg0->page->prev, arg0->scroll - 1)) {
            Audio_PlayCue(1);
            arg0->scroll--;
            arg0->page = arg0->page->prev;
            if (arg2 != 0) {
                arg0->timer += arg1;
            } else {
                arg0->timer = 0;
            }
            arg0->delay = -arg1;
            arg0->portScrollRows = 1; // PORT
            arg0->state = 8;
        }
    }
}

// Up: the cursor, or the pages once it is at the top.
void func_813096B4(Fragment14RentalList *arg0) {
    if (arg0->row != 0) {
        arg0->row--;
        arg0->timer = -1;
        arg0->delay = -2;
        arg0->state = 10;
        Audio_PlayCue(1);
    } else {
        func_813095C4(arg0, 8, 0);
    }
}

// Scrolls the pages down one.
void func_81309740(Fragment14RentalList *arg0, s32 arg1, s32 arg2) {
    if (func_8130785C(arg0, func_81307204(arg0->page, 3), arg0->scroll + 3) != 0) {
        Audio_PlayCue(1);
        arg0->scroll++;
        arg0->page = arg0->page->next;
        arg0->timer = (arg2 != 0) ? (arg0->timer - (u16)arg1) : 0;
        arg0->delay = (u16)arg1;
        arg0->portScrollRows = 1; // PORT
        arg0->state = 8;
    }
}

// PORT: better rental navigation: C-Up / C-Down move by a page, the three rows shown (hu_rn_page; retail scrolls one
// row). The rows slide in from the ring of six pages, so there is one ready for each row of the step.
static void Fragment14_PortScrollPage(Fragment14RentalList *arg0, s32 down) {
    hu_rn_grid from;
    hu_rn_grid to;
    s32 rows;
    s32 i;

    from.first_row = arg0->scroll;
    from.cursor = (arg0->scroll + arg0->row) * 4 + arg0->column;
    to = hu_rn_page(from, arg0->rows[arg0->deck].count, 4, 3, down ? 1 : -1);
    if (to.cursor == from.cursor && to.first_row == from.first_row) {
        return;
    }
    Audio_PlayCue(1);
    arg0->row = to.cursor / 4 - to.first_row;
    arg0->column = to.cursor % 4;
    rows = down ? to.first_row - from.first_row : from.first_row - to.first_row;
    if (rows == 0) {
        arg0->timer = down ? 1 : -1;
        arg0->delay = down ? 2 : -2;
        arg0->state = 10;
        return;
    }
    for (i = 0; i < rows; i++) {
        func_8130785C(arg0, func_81307204(arg0->page, down ? 3 + i : 5 - i),
                      down ? from.first_row + 3 + i : from.first_row - 1 - i);
    }
    arg0->scroll = to.first_row;
    arg0->page = func_81307204(arg0->page, down ? rows : 6 - rows);
    arg0->portScrollRows = rows;
    arg0->timer = 0;
    arg0->delay = down ? 8 : -8;
    arg0->state = 8;
}

// Down: the cursor, or the pages once it is at the bottom.
void func_81309820(Fragment14RentalList *arg0) {
    if (arg0->row < 2) {
        arg0->row++;
        arg0->timer = 1;
        arg0->delay = 2;
        arg0->state = 10;
        Audio_PlayCue(1);
    } else {
        func_81309740(arg0, 8, 0);
    }
}

// C-right: cycles the sort order and goes back to the top.
void func_813098B0(Fragment14RentalList *arg0) {
    D_8009F860 += 1;
    arg0->column = 0;
    arg0->row = 0;
    arg0->scroll = 0;
    if (D_8009F860 >= 4) {
        D_8009F860 = 1;
    }
    func_81307C94(arg0);
    Audio_PlayCue(0x12);
}

// State 3: input.
void func_81309928(Fragment14RentalList *arg0) {
    ControllerState *controller = &D_800CE060[arg0->controller];
    u16 a1;
    s32 v1;

    a1 = controller->buttonsRepeat;
    arg0->scale = 16.0f;
    v1 = controller->buttonsRepeat;
    if (Port_Enh_RentalNavigationEnabled()) { // PORT: better rental navigation
        if (Port_LZPressed(arg0->controller)) {
            if (Fragment14_PortEditItem(&arg0->owner->party) != 0) {
                Audio_PlayCue(2);
                arg0->state = 4;
            } else {
                Audio_PlayCue(5);
            }
            arg0->dirty = 1;
            return;
        }
        if (v1 & 0x2000) {
            if (Fragment14_PortHoverNext(&arg0->owner->party) != 0) {
                Audio_PlayCue(1);
            }
            arg0->dirty = 1;
            return;
        }
        if (!(v1 & 0xFF30) && (v1 & 0xC)) { // (as retail's order below: the other buttons first)
            Fragment14_PortScrollPage(arg0, (v1 & 0x8) == 0);
            arg0->dirty = 1;
            return;
        }
    }
    if (v1 & 0x8000) { func_81308F54(arg0); }
    else if (v1 & 0x4000) { func_8130911C(arg0); }
    else if (v1 & 0x1000) { func_813091E0(arg0); }
    else if (a1 & 0x10) { func_8130924C(arg0); }
    else if (a1 & 0x20) { func_81309394(arg0); }
    else if (v1 & 0x200) { func_813094E0(arg0); }
    else if (v1 & 0x100) { func_81309550(arg0); }
    else if (v1 & 0x800) { func_813096B4(arg0); }
    else if (v1 & 0x400) { func_81309820(arg0); }
    else if (v1 & 0x8) { func_813095C4(arg0, 2, 0); }
    else if (v1 & 0x4) { func_81309740(arg0, 2, 0); }
    else if (a1 & 0x1) { func_813098B0(arg0); }
    arg0->dirty = 1;
}

void func_81309ACC(Fragment14RentalList *arg0) {
    arg0->scale = 0.0f;
}

// States 7-10: run the slide; when it ends, keep going if the button is still held.
void func_81309AE0(Fragment14RentalList *arg0) {
    ControllerState *controller = &D_800CE060[arg0->controller];
    s32 mode;

    mode = arg0->state;
    if (arg0->delay > 0) {
        arg0->timer += func_816092FC();
        if (arg0->timer >= arg0->delay) {
            arg0->state = 3;
            if (mode == 8) {
                if ((controller->buttonsRepeat & 4) && Port_Enh_RentalNavigationEnabled()) {
                    Fragment14_PortScrollPage(arg0, 1); // PORT
                } else if (controller->buttonsRepeat & 4) {
                    func_81309740(arg0, 2, 1);
                } else if (controller->buttonsRepeat & 0x400) {
                    func_81309740(arg0, 8, 1);
                }
            }
            if (mode == 7) {
                if (controller->buttonsHeld & 0x10) {
                    func_8130924C(arg0);
                }
            }
        }
    } else {
        arg0->timer = arg0->timer - func_816092FC();
        if (arg0->timer <= arg0->delay) {
            arg0->state = 3;
            if (mode == 8) {
                if ((controller->buttonsRepeat & 8) && Port_Enh_RentalNavigationEnabled()) {
                    Fragment14_PortScrollPage(arg0, 0); // PORT
                } else if (controller->buttonsRepeat & 8) {
                    func_813095C4(arg0, 2, 1);
                } else if (controller->buttonsRepeat & 0x800) {
                    func_813095C4(arg0, 8, 1);
                }
            }
            if (mode == 7) {
                if (controller->buttonsHeld & 0x20) {
                    func_81309394(arg0);
                }
            }
        }
    }
    arg0->dirty = 1;
}

void func_81309D00(Fragment14RentalList *arg0) {
    u8 v = arg0->nextState;

    if (v) {
        arg0->state = v;
        arg0->nextState = 0;
    }
}

// State 5: open.
void func_81309D34(Fragment14RentalList *arg0) {
    arg0->scale += func_816092FC();
    if (arg0->scale <= 0.0f) {
        arg0->scale = 0.0f;
    } else if (arg0->scale >= 16.0f) {
        arg0->scale = 16.0f;
        arg0->state = 4;
    }
    arg0->dirty = 1;
}

// State 6: close.
void func_81309DD8(Fragment14RentalList *arg0) {
    f32 scale;

    arg0->scale = (f32)(arg0->scale - func_816092FC());
    scale = arg0->scale;
    if (scale <= 0.0f) {
        arg0->state = 2;
        arg0->scale = 0.0f;
    } else if (scale >= 16.0f) {
        arg0->scale = 16.0f;
    }
    arg0->dirty = 1;
}

f32 func_81309E80(f32 arg0) {
    f32 result;
    if (arg0 > 0.0f) {
        result = arg0;
    } else {
        result = -arg0;
    }
    return result;
}

// Eases the deck arrows out (x: left, y: right) after a deck change and back in.
void func_81309EB0(Fragment14RentalList *arg0) {
    f32 tx, ty, step;

    tx = arg0->unk_137E0 ? D_81311F90 : 0.0f;
    ty = arg0->unk_137DC ? D_81311F90 : 0.0f;
    step = func_816092FC() * D_81311F9C;
    if (func_81309E80(arg0->y - ty) < step) {
        arg0->y = ty;
        arg0->unk_137DC = 0;
    } else if (ty < arg0->y) {
        arg0->y -= step;
    } else {
        arg0->y += step;
    }
    if (func_81309E80(arg0->x - tx) < step) {
        arg0->x = tx;
        arg0->unk_137E0 = 0;
    } else if (tx < arg0->x) {
        arg0->x -= step;
    } else {
        arg0->x += step;
    }
}

extern void func_81606E84(s16 *, s32, s32, f32, s32);

void func_8130A044(Fragment14RentalList *arg0, void *arg1) {
    s32 dirty;
    s32 prev;
    s32 mode;
    s16 pos[4]; // PORT: func_81306F74 writes a whole rectangle (retail declares two s16s)
    s32 x;
    s32 y;
    s16 rect[4];

    dirty = 0;
    prev = D_8009F860;
    if (Port_Enh_RentalNavigationEnabled()) { // PORT: better rental navigation: LZ edits an item, C-Left the memory
        Port_LZClaim();
        Port_EnhRentalListFrame(arg0->controller, arg0->state == 3,
                                Fragment14_PortListCursorShown(arg0));
    }
    mode = arg0->state;
    switch (arg0->state) {
    case 1:
    case 2:
        func_81309ACC(arg0);
        return;
    case 4:
        func_81309D00(arg0);
        break;
    case 5:
        func_81309D34(arg0);
        dirty = 1;
        break;
    case 6:
        func_81309DD8(arg0);
        dirty = 1;
        break;
    case 3:
        func_81309928(arg0);
        dirty = 1;
        break;
    case 11:
        func_81308E3C(arg0);
        break;
    case 7:
    case 8:
    case 9:
    case 10:
        func_81309AE0(arg0);
        dirty = 1;
        break;
    }
    func_81309EB0(arg0);
    if (dirty == 0 && arg0->dirty != 0) {
        dirty = 1;
        arg0->dirty = 0;
    }
    func_81306F74(arg0, pos);
    x = pos[0];
    y = pos[1];
    if (func_81307228(arg0) != 0) {
        func_81600A34(arg1, (void *)0x54455854, arg0->state == 7 || prev != D_8009F860 || mode != arg0->state,
                      x - 0x2F, y - 0x37, 0x280, 0x10);
    }
    func_81600A34(arg1, (void *)0x424F5853, 0, ((arg0->unk_137E8 != 0) ? 0x30 : 0x57) + x,
                  func_81306F20(arg0) + y - 0x20, (arg0->unk_137E8 != 0) ? 0x1C4 : 0x178, 0x17);
    func_81600A34(arg1, (void *)0x4C5F4254, 0, (s32)((f32)(((arg0->unk_137E8 != 0) ? 7 : 0x2E) + x) - arg0->x),
                  func_81306F20(arg0) + y - 0x23, 0x20, 0x18);
    func_81600A34(arg1, (void *)0x525F4254, 0, (s32)(arg0->y + (f32)(((arg0->unk_137E8 != 0) ? 0x1F9 : 0x1D4) + x)),
                  func_81306F20(arg0) + y - 0x23, 0x20, 0x18);
    arg0->unk_137BC = arg0->unk_137BC + ((f32)arg0->deck - arg0->unk_137BC) * 0.4f;
    func_81606E84(rect, ((arg0->unk_137E8 != 0) ? 0x30 : 0x57) + x, func_81306F20(arg0) + y - 0x20, arg0->unk_137BC,
                  arg0->unk_137E8);
    func_81600A34(arg1, (void *)0x494E4449, 0, rect[0], rect[1], rect[2], rect[3]);
    func_81600A34(arg1, arg0, dirty, x, y, 0x224, 0x9F);
}

// Opens the rental list from the rectangle arg3.
s32 func_8130A460(Fragment14RentalList *arg0, s32 arg1, s32 arg2, s16 *arg3) {
    arg0->state = 5;
    arg0->scale = 0.0f;
    arg0->unk_137B8 = 0.0f;
    arg0->unk_137BC = (f32)(u32)arg0->deck;
    arg0->x = 0.0f;
    arg0->y = 0.0f;
    arg0->unk_137C4 = 0.0f;
    arg0->unk_137CC = 0.0f;
    arg0->unk_137DC = 0;
    arg0->unk_137E0 = 0;
    memcpy(arg0->color, arg3, sizeof(arg0->color));
    arg0->unk_137EC = arg1;
    arg0->unk_137F0 = arg2;
    func_81307C94(arg0);
    func_8130707C(arg0, 1);
    return 1;
}

// Closes the rental list (from state 4).
s32 func_8130A570(Fragment14RentalList *arg0, s32 arg1) {
    if (arg0->state != 4) {
        return 0;
    }
    arg0->unk_137F0 = arg1;
    arg0->nextState = 6;
    func_8130707C(arg0, 0);
    return 1;
}

void func_8130A5D0(Fragment14RentalList *arg0) {
    arg0->dirty = 1;
}

// Moves the cursor forward to the first Pokemon that can still be rented (at most 12 steps).
void func_8130A5E4(Fragment14RentalList *arg0) {
    s32 count;

    for (count = 0; count != 12; count++) {
        Fragment14RentalPage *page = func_81307204(arg0->page, arg0->row);

        if (func_8130456C(&arg0->owner->party, &page->entries[arg0->column]) != 0) {
            break;
        }
        arg0->column += 1;
        if (arg0->column == 4) {
            arg0->column = 0;
            arg0->row = (arg0->row + 1) % 3;
        }
    }
}

// Back to input after a pick (from state 4).
s32 func_8130A708(Fragment14RentalList *arg0) {
    if (arg0->state == 4) {
        // PORT: the retail call passes no argument; arg0 is still in a0 there.
        // PORT: with the panel's cursor on a picked Pokemon, or after LZ's item edit, the list's cursor stays where it was
        if (Fragment14_PortHoveredEntry(&arg0->owner->party) < 0 && !arg0->owner->party.portItemEdit) {
            func_8130A5E4(arg0);
        }
        arg0->nextState = 3;
        return 1;
    }
    return 0;
}

s32 func_8130A760(Fragment14RentalList *arg0) {
    return arg0->state == 2;
}

// Sorts sort order arg1 of a row by callback(species): a bubble sort that permutes items[arg1].
// PORT: 16-bit entries and a longer buffer (MOD_RENTAL_ROWS)
void func_8130A778(Fragment14RentalRow *arg0, s32 arg1, u8 (*callback)(u16)) {
    u8 buffer[MOD_RENTAL_ROWS];
    s32 i;
    s32 j;
    u16 value;
    u8 tmp;

    for (i = 0; i < arg0->count; i++) {
        buffer[i] = callback(arg0->items[0][i]);
    }
    for (i = 0; i < arg0->count; i++) {
        for (j = arg0->count - 1; j > 0; j--) {
            if (buffer[j] < buffer[j - 1]) {
                tmp = buffer[j];
                value = arg0->items[arg1][j];
                buffer[j] = buffer[j - 1];
                arg0->items[arg1][j] = arg0->items[arg1][j - 1];
                buffer[j - 1] = tmp;
                arg0->items[arg1][j - 1] = value;
            }
        }
    }
}

u8 func_8130A880(u8 arg0) {
    return arg0;
}

extern u8 Pokemon_GetJohtoDexNumber(u8);
// PORT: the cups' Pokémon (mod_rentals.h) come last in both Pokédex orders
static u8 Fragment14_PortDexRank(u16 species) {
    return (species & MOD_RENTAL_SPECIES) ? 0xFF : func_8130A880(species);
}
static u8 Fragment14_PortJohtoRank(u16 species) {
    return (species & MOD_RENTAL_SPECIES) ? 0xFF : Pokemon_GetJohtoDexNumber(species);
}
static u8 Fragment14_PortNameRank(u16 species) {
    if (Port_ModCup_Active()) {
        return Port_ModCup_NameRank(species);
    }
    return (species & MOD_RENTAL_SPECIES) ? Port_ModRentals_NameRank(species) : Port_Gags_NameRank(species);
}

void func_8130A88C(Fragment14RentalRow *arg0) {
    // PORT: were func_8130A880, Pokemon_GetJohtoDexNumber and Species_GetNameRank: with mods' Pokémon and the Missingno Rental
    func_8130A778(arg0, 2, Fragment14_PortDexRank);
    func_8130A778(arg0, 3, Fragment14_PortJohtoRank);
    func_8130A778(arg0, 4, Fragment14_PortNameRank);
}
