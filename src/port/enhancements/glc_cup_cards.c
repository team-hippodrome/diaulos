// The castle map's trainer cards in the Gym Leader Castle's Cup format (glc_cups.c, Continues in GLC = Cup).
//
// The game's map shows one card for the hovered gym (its leader), and A unfolds the gym's trainers as a column of
// cards above or below it (fragment21_144790.c: state 3 opens, 5 folds back). A cup has eight trainers, more than the
// column holds, so in the Cup format:
// - Hovering a Johto cup shows its three gym leaders as a column of three cards (the 3rd cup: Rocket's male Executive,
//   Pryce, Clair). The Kanto and Elite Four cups keep the game's own card.
// - A lays the cup out as two sets of four cards, read left to right, top to bottom. The leaders' cards widen and move
//   to their places while the other cards slide in from the left (left column) and the right (right column). In the
//   Kanto and Elite Four cups every card slides in, and the hover card slides away.
// - B folds back the same way.
// - Each card keeps the colour of the gym its trainer comes from, stepped by its row as the game steps a gym's list
//   (func_82506BEC). CAL and EARL, who have no gym, take the Elite Four's.
// The leaders' extra cards are window records kind 1, ids 2 and 3 (0 is the game's hover card, 1 the Elite Four's
// four-face card).
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "main_pool.h"
#include "fragments/gym_leader_castle/fragment21.h"

#include "enhancements/enhancements.h"

#define CUP_FIGHTS 8
#define GRID_GAP 8
#define SCREEN_W 640    // the window records' coordinates (the 4:3 screen at 640 x 480)
#define OFF_SCREEN 0x280 // as the game slides its records in and out
#define TEXT_GYMS 0x31   // text file of the gym names (the hover cards)
#define TEXT_CLASSES 0x29
#define EXTRA_ID_FIRST 2
#define SOUND_UNFOLD 273 // as the game's state 3 / state 5 play them
#define SOUND_FOLD 0x112
#define ELITE_FOUR_GYM 14

extern void func_800226C0(s32);
extern void* func_8004DC6C(s32);
extern s32 func_8004EB40(u16*);

// ---- each gym's colour, from the three map menus' layouts (the 'wi_0'... text node of its entry) ----

static u8 sGymColor[32][4];
static u8 sGymColorKnown[32];

static void ScanMenuColors(CastleMenuConfig* menu, s32 script) {
    u8* res;
    u8* cmd;
    s32 i, guard;
    main_pool_push_state(0x67636363); // 'gccc'
    res = func_8004DC6C(script);
    for (cmd = res, guard = 0; cmd != NULL && UI_CMD_U16(cmd, 0) != 0 && guard < 4096; guard++) {
        u16 kind = UI_CMD_U16(cmd, 0);
        if (kind == 0x13) {
            for (i = 0; i < menu->count; i++) {
                s32 gym = menu->entries[i].trainerId;
                if (UI_CMD_S32(cmd, 4) == menu->entries[i].nodeWI && gym >= 0 && gym < 32) {
                    memcpy(sGymColor[gym], cmd + 0x14, 4);
                    sGymColorKnown[gym] = 1;
                }
            }
        }
        if (kind >= 20 || func_8004EB40((u16*)cmd) <= 0) {
            break;
        }
        cmd += func_8004EB40((u16*)cmd);
    }
    main_pool_pop_state(0x67636363);
}

void Port_GlcCupCards_LoadColors(void) {
    static s32 sDone;
    if (sDone || !Port_GlcCup_Active()) {
        return;
    }
    ScanMenuColors(&D_82508684, 0xCB); // Johto (func_82502EBC)
    ScanMenuColors(&D_825086CC, 0xD1); // Elite Four
    ScanMenuColors(&D_82508714, 0xD4); // Kanto
    sDone = sGymColorKnown[5] && sGymColorKnown[ELITE_FOUR_GYM] && sGymColorKnown[24];
}

// ---- the cup under the cursor ----

typedef struct Card {
    s32 gym; // castle gym, or < 0 an extra trainer
    u8 color[4];
    s16 klass, name; // text entries (0x29, 0x2A)
    void* image;
} Card;

static CastleSlot* CursorSlot(void) {
    return &gCastleSlots[gCastle.cursor];
}

static s32 CursorCup(void) {
    if (gCastle.config == NULL || gCastle.cursor < 0 || gCastle.cursor >= gCastle.config->count) {
        return -1;
    }
    return Port_GlcCup_CupOfGym(gCastle.config->entries[gCastle.cursor].trainerId);
}

// The extra trainers have no gym of their own, so their cards get colours picked for them (bike, Dec 12):
// Cal #528A6D, Earl #E3E39A. Alpha follows the Elite Four's card.
static const u8 kExtraColor[GLC_EXTRA_COUNT][3] = {
    [GLC_EXTRA_CAL] = { 0x52, 0x8A, 0x6D },
    [GLC_EXTRA_EARL] = { 0xE3, 0xE3, 0x9A },
};

static s32 GymColor(s32 gym, u8* out) {
    if (gym < 0) {
        s32 extra = -1 - gym;
        if (extra >= GLC_EXTRA_COUNT) {
            return 0;
        }
        memcpy(out, kExtraColor[extra], 3);
        out[3] = sGymColorKnown[ELITE_FOUR_GYM] ? sGymColor[ELITE_FOUR_GYM][3] : 0xFF;
        return 1;
    }
    if (gym >= 32 || !sGymColorKnown[gym]) {
        return 0;
    }
    memcpy(out, sGymColor[gym], 4);
    return 1;
}

static s32 CardOf(s32 cup, s32 index, Card* c) {
    CastleSlot* slot = CursorSlot();
    MsgTable* tbl = (MsgTable*)slot->trainerData;
    s32 row, count, k;
    if (tbl == NULL || index >= tbl->count || Port_GlcCup_FightSource(cup, index, &c->gym, &row, &count) < 0) {
        return 0;
    }
    c->klass = (s16)(tbl->e[index].pad[0] - 1);
    c->name = (s16)(tbl->e[index].pad[1] - 1);
    c->image = slot->images[index];
    if (!GymColor(c->gym, c->color)) {
        memcpy(c->color, UI_TEXT(slot->wiNode)->color, 4);
    }
    for (k = 0; k < 3; k++) { // the game's list step (func_82506BEC): 25 brighter per row above the gym's last
        s32 v = c->color[k] + 25 * (count - 1 - row);
        c->color[k] = (u8)(v > 255 ? 255 : v);
    }
    return 1;
}

// The gym-name text entry of a gym's hover card, from its entry in the current menu (-1 none).
static s16 GymText(s32 gym) {
    s32 i;
    for (i = 0; gCastle.config != NULL && i < gCastle.config->count; i++) {
        if (gCastle.config->entries[i].trainerId == gym) {
            return gCastle.config->entries[i].unk_22;
        }
    }
    return gCastle.config != NULL ? gCastle.config->entries[gCastle.cursor].unk_22 : -1;
}

// ---- layout ----

static s32 ColumnWidth(void) {
    s32 w = D_82508FF0.header.unk_12;
    s32 fit = (SCREEN_W - 3 * GRID_GAP) / 2;
    return w < fit ? w : fit;
}

static void GridPos(s32 index, Vec2s* pos) {
    s32 w = ColumnWidth();
    s32 col = index & 1, row = index >> 1;
    pos->x = (s16)(SCREEN_W / 2 + (col == 0 ? -GRID_GAP / 2 - w : GRID_GAP / 2));
    // the game's list grows down from the hover card (flags bit 0) or up from it (the Elite Four's, at the bottom)
    if (D_82508FF0.header.flags & 1) {
        pos->y = (s16)(D_82508FF0.recordPos.y + row * D_82508FF0.header.unk_10);
    } else {
        pos->y = (s16)(D_82508FF0.recordPos.y - (CUP_FIGHTS / 2 - 1 - row) * D_82508FF0.header.unk_10);
    }
}

static void TrioPos(s32 k, Vec2s* pos) {
    *pos = D_82508FF0.recordPos;
    pos->y += (s16)(k * D_82508FF0.header.unk_10);
}

// Leader k's record: the game's hover card for the last (the cup's last trainer), ids 2 and 3 for the others.
static Fragment21PoolNode* LeaderRecord(s32 k) {
    return Fragment21_FindRecord(1, k == 2 ? 0 : EXTRA_ID_FIRST + k);
}

static s32 TrioShown(void) {
    Fragment21PoolNode* r = Fragment21_FindRecord(1, EXTRA_ID_FIRST);
    return r != NULL && r->phase != 0;
}

static void SetCardFields(Fragment21PoolNode* r, const Card* c, s16 gymText) {
    memcpy(r->color, c->color, 4);
    memcpy(r->start_color, c->color, 4);
    memcpy(r->target_color, c->color, 4);
    r->unk_2C = gymText;
    r->unk_2E = c->name;
    r->unk_30 = gymText;
    r->image = c->image;
    r->next_image = c->image;
    r->unk_58 = r->unk_2A;
    r->unk_5A = r->unk_2C;
    r->unk_5C = r->unk_2E;
    r->frame = -1;
    r->opacity = 0xFF;
}

static Fragment21PoolNode* NewLeaderRecord(s32 id) {
    Fragment21PoolNode* r = Fragment21_FindRecord(1, id);
    if (r == NULL) {
        r = Fragment21_FindFreeRecord();
        if (r == NULL) {
            return NULL;
        }
        memset(r, 0, sizeof(*r));
        r->kind = 1;
        r->id = (s16)id;
        r->unk_0A = (s16)(id * 10 + 50);
    }
    r->variant = 0;
    r->phase = 0;
    r->frame = -1;
    r->width = D_82508FF0.header.unk_0E;
    r->height = D_82508FF0.header.unk_10;
    r->unk_2A = TEXT_GYMS;
    return r;
}

static void UpdatePrimaryCount(void) {
    s32 n = 1;
    if (Fragment21_FindRecord(1, EXTRA_ID_FIRST) != NULL || Fragment21_FindRecord(1, EXTRA_ID_FIRST + 1) != NULL) {
        n = EXTRA_ID_FIRST + 2; // the close transition walks ids 1 .. count - 1
    } else if (Fragment21_FindRecord(1, 1) != NULL) {
        n = 2;
    }
    D_82508FF0.header.primary_record_count = (s16)n;
}

// Points the hover cards at the cup under the cursor. immediate: the cards were just made (no colour fade).
static void ShowHover(s32 immediate) {
    s32 cup = CursorCup();
    s32 places[3], n, k;
    Card c;
    Fragment21PoolNode* r;
    Vec2s pos;
    if (cup < 0) {
        return;
    }
    n = Port_GlcCup_Leaders(cup, places);
    if (n == 0) {
        // one card: the cup's last trainer in his own gym's colour; the leaders' cards leave
        for (k = 0; k < 2; k++) {
            r = Fragment21_FindRecord(1, EXTRA_ID_FIRST + k);
            if (r != NULL && r->phase == 2) {
                func_82504D94(r, 0);
            }
        }
        r = Fragment21_FindRecord(1, 0);
        if (r != NULL && CardOf(cup, CUP_FIGHTS - 1, &c)) {
            s16 gymText = GymText(c.gym);
            if (immediate) {
                SetCardFields(r, &c, gymText);
            } else {
                Fragment21_SetRecordColorTransition(0, c.color, gymText, TEXT_GYMS, gymText, c.name, c.image);
            }
            if (!immediate && r->y != D_82508FF0.recordPos.y) {
                func_82504D40(r, &D_82508FF0.recordPos);
            }
        }
        return;
    }
    for (k = 0; k < 3; k++) {
        s16 gymText;
        if (!CardOf(cup, places[k], &c)) {
            continue;
        }
        gymText = GymText(c.gym);
        TrioPos(k, &pos);
        if (k < 2 && (immediate || Fragment21_FindRecord(1, EXTRA_ID_FIRST + k) == NULL ||
                      Fragment21_FindRecord(1, EXTRA_ID_FIRST + k)->phase == 0)) {
            // a new (or hidden) leader card: placed, then it slides in with the hover card (or now)
            r = NewLeaderRecord(EXTRA_ID_FIRST + k);
            if (r == NULL) {
                continue;
            }
            r->x = pos.x;
            r->y = pos.y;
            SetCardFields(r, &c, gymText);
            if (!immediate) {
                func_82504C50(r, 0);
            }
            continue;
        }
        r = LeaderRecord(k);
        if (r == NULL) {
            continue;
        }
        if (immediate) {
            r->x = pos.x;
            r->y = pos.y;
            SetCardFields(r, &c, gymText);
        } else {
            Fragment21_SetRecordColorTransition(r->id, c.color, gymText, TEXT_GYMS, gymText, c.name, c.image);
            if (r->y != pos.y) {
                func_82504D40(r, &pos);
            }
        }
    }
    UpdatePrimaryCount();
}

// The Elite Four's four-face card (record 1) shows the four from the cup's own fights, not its first four fights
// (the 5th cup opens with CAL).
static void ShowEliteFourFaces(s32 cup) {
    Fragment21PoolNode* r = Fragment21_FindRecord(1, 1);
    s32 i, n = 0, gym, row, count;
    if (r == NULL || r->variant != 1) {
        return;
    }
    for (i = 0; i < CUP_FIGHTS && n < 4; i++) {
        if (Port_GlcCup_FightSource(cup, i, &gym, &row, &count) > 0 && gym == ELITE_FOUR_GYM) {
            r->images[n++] = CursorSlot()->images[i];
        }
    }
    if (n == 4) {
        r->image = r->images[3];
    }
}

// func_82502960 made the hover card for the cursor's entry.
void Port_GlcCupCards_HoverMade(void) {
    if (CursorCup() >= 0) {
        ShowHover(1);
        ShowEliteFourFaces(CursorCup());
    }
}

// State 1: the hover cards slide in together.
void Port_GlcCupCards_SlideIn(void) {
    s32 k;
    if (CursorCup() < 0) {
        return;
    }
    for (k = 0; k < 2; k++) {
        func_82504C50(Fragment21_FindRecord(1, EXTRA_ID_FIRST + k), 0);
    }
}

// The cursor moved (the game has just pointed the hover card at the new entry).
void Port_GlcCupCards_CursorMoved(void) {
    if (CursorCup() >= 0) {
        ShowHover(0);
        ShowEliteFourFaces(CursorCup());
    }
}

// ---- unfolding (state 3) and folding (state 5) ----

static s32 sPlaces[3];
static s32 sLeaderCount;

static s32 IsLeaderPlace(s32 index) {
    s32 k;
    for (k = 0; k < sLeaderCount; k++) {
        if (sPlaces[k] == index) {
            return 1;
        }
    }
    return 0;
}

// func_825038A4: the list's cards, made hidden in their places (secondary records, id = place in the cup).
s32 Port_GlcCupCards_MakeRows(void* slotArg) {
    CastleSlot* slot = slotArg;
    s32 cup = CursorCup(), i;
    Card c;
    Vec2s pos;
    if (cup < 0 || slot != CursorSlot()) {
        return 0;
    }
    sLeaderCount = TrioShown() ? Port_GlcCup_Leaders(cup, sPlaces) : 0;
    for (i = 0; i < CUP_FIGHTS; i++) {
        Fragment21PoolNode* r;
        if (IsLeaderPlace(i) || !CardOf(cup, i, &c)) {
            continue;
        }
        r = Fragment21_FindFreeRecord();
        if (r == NULL) {
            break;
        }
        memset(r, 0, sizeof(*r));
        GridPos(i, &pos);
        r->kind = 2;
        r->id = (s16)i;
        r->unk_0A = (s16)(i + 1);
        r->frame = -1;
        r->x = pos.x;
        r->y = pos.y;
        r->width = (s16)ColumnWidth();
        r->height = D_82508FF0.header.unk_10;
        r->opacity = 0xFF;
        r->unk_2A = TEXT_CLASSES;
        r->unk_2C = c.klass;
        r->unk_2E = c.name;
        r->unk_30 = c.klass; // (as func_82506BEC)
        r->image = c.image;
        memcpy(r->color, c.color, 4);
        memcpy(r->start_color, c.color, 4);
        memcpy(r->target_color, c.color, 4);
        D_82508FF0.header.secondary_record_count++;
    }
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] glc cup cards: cup %d unfolds, %d leaders move\n", cup + 1, (int)sLeaderCount);
    }
    return 1;
}

static void ForEachRow(void (*fn)(Fragment21PoolNode*, s32)) {
    s32 i;
    for (i = 0; i < CUP_FIGHTS; i++) {
        Fragment21PoolNode* r = Fragment21_FindRecord(2, i);
        if (r != NULL) {
            fn(r, i);
        }
    }
}

static void SlideRowIn(Fragment21PoolNode* r, s32 index) {
    r->phase = 1;
    r->timer = 0;
    r->offset_x = r->transition_offset_x = (s16)((index & 1) ? OFF_SCREEN : -OFF_SCREEN);
    r->offset_y = r->transition_offset_y = 0;
}

static void SlideRowOut(Fragment21PoolNode* r, s32 index) {
    if (r->phase == 2) {
        r->phase = 5;
        r->timer = 0;
        r->transition_offset_x = (s16)((index & 1) ? OFF_SCREEN : -OFF_SCREEN);
        r->transition_offset_y = 0;
    }
}

static s32 sRowsBusy;
static void CountBusyIn(Fragment21PoolNode* r, s32 index) {
    sRowsBusy += r->phase != 2;
}
static void CountBusyOut(Fragment21PoolNode* r, s32 index) {
    sRowsBusy += r->phase != 0;
}

static s32 LeadersAt(s32 phase) {
    s32 k;
    for (k = 0; k < sLeaderCount; k++) {
        Fragment21PoolNode* r = LeaderRecord(k);
        if (r != NULL && r->phase != phase) {
            return 0;
        }
    }
    return 1;
}

static s32 LeadersWidth(s32 width) {
    s32 k;
    for (k = 0; k < sLeaderCount; k++) {
        Fragment21PoolNode* r = LeaderRecord(k);
        if (r != NULL && r->width != width) {
            return 0;
        }
    }
    return 1;
}

// State 3 (Fragment21_UpdateLayoutTransition). 1: done here.
s32 Port_GlcCupCards_Unfold(void* context) {
    Fragment21Context* ctx = context;
    Fragment21Header* h = &ctx->header;
    Fragment21PoolNode* primary = Fragment21_FindRecord(1, 0);
    s32 k, cup = CursorCup();
    Vec2s pos;
    Card c;
    if (cup < 0) {
        return 0;
    }
    switch (h->unk_02) {
        case 0:
            Fragment21_RequestClose();
            if (sLeaderCount > 0) {
                for (k = 0; k < sLeaderCount; k++) {
                    func_82504CC8(LeaderRecord(k), ColumnWidth());
                }
                h->unk_02 = 1;
            } else {
                func_82504D94(primary, 0); // the hover card leaves to the left
                ForEachRow(SlideRowIn);
                h->unk_02 = 2;
            }
            break;
        case 1:
            if (LeadersWidth(ColumnWidth()) && LeadersAt(2)) {
                for (k = 0; k < sLeaderCount; k++) {
                    Fragment21PoolNode* r = LeaderRecord(k);
                    if (r == NULL || !CardOf(cup, sPlaces[k], &c)) {
                        continue;
                    }
                    Fragment21_SetRecordColorTransition(r->id, c.color, r->unk_30, TEXT_CLASSES, c.klass, c.name,
                                                        c.image);
                    GridPos(sPlaces[k], &pos);
                    func_82504D40(r, &pos);
                }
                ForEachRow(SlideRowIn);
                h->unk_02 = 2;
            }
            break;
        case 2:
            sRowsBusy = 0;
            ForEachRow(CountBusyIn);
            if (sRowsBusy == 0 && (sLeaderCount > 0 ? LeadersAt(2) : primary == NULL || primary->phase == 0)) {
                h->state = 4;
                h->unk_04 = 0;
                h->flags &= 0xFFF7;
                func_800226C0(SOUND_UNFOLD);
            }
            break;
    }
    return 1;
}

static void DeleteRow(Fragment21PoolNode* r, s32 index) {
    func_82506FB8(index);
}

// State 5 (func_82507250). 1: done here.
s32 Port_GlcCupCards_Fold(void* context) {
    Fragment21Context* ctx = context;
    Fragment21Header* h = &ctx->header;
    Fragment21PoolNode* primary = Fragment21_FindRecord(1, 0);
    s32 k, cup = CursorCup();
    Vec2s pos;
    Card c;
    if (cup < 0) {
        return 0;
    }
    switch (h->unk_02) {
        case 0:
            ForEachRow(SlideRowOut);
            for (k = 0; k < sLeaderCount; k++) {
                Fragment21PoolNode* r = LeaderRecord(k);
                s16 gymText;
                if (r == NULL || !CardOf(cup, sPlaces[k], &c)) {
                    continue;
                }
                gymText = GymText(c.gym);
                Fragment21_SetRecordColorTransition(r->id, c.color, gymText, TEXT_GYMS, gymText, c.name, c.image);
                TrioPos(k, &pos);
                func_82504D40(r, &pos);
            }
            if (sLeaderCount == 0) {
                func_82504C50(primary, 0); // the hover card comes back
            }
            func_82507B18();
            func_800226C0(SOUND_FOLD);
            h->unk_02 = 1;
            break;
        case 1:
            if (sLeaderCount > 0 && LeadersAt(2) && !LeadersWidth(D_82508FF0.header.unk_0E)) {
                for (k = 0; k < sLeaderCount; k++) {
                    func_82504CC8(LeaderRecord(k), D_82508FF0.header.unk_0E);
                }
            }
            sRowsBusy = 0;
            ForEachRow(CountBusyOut);
            if (sRowsBusy == 0) {
                ForEachRow(DeleteRow);
                h->unk_02 = 2;
            }
            break;
        case 2:
            if (sLeaderCount > 0 ? LeadersAt(2) && LeadersWidth(D_82508FF0.header.unk_0E)
                                 : primary == NULL || primary->phase == 2) {
                h->state = 2;
                h->unk_04 = 0;
                h->flags &= 0xFFF7;
            }
            break;
    }
    return 1;
}

// ---- the map's time of day ----

// The map darkens as the cursor climbs the castle (func_82502120, by the cursor's entry). In the Cup format every node
// has the light of its cup's last node on the map (Goldenrod, Olivine, Blackthorn on Johto's): the gyms before Cianwood
// have no dimming, so by its first node the 2nd cup would look like the 1st.
s32 Port_GlcCup_DimEntry(s32 cursor) {
    CastleMenuConfig* menu = gCastle.config;
    s32 cup, i;
    if (menu == NULL || cursor < 0 || cursor >= menu->count) {
        return cursor;
    }
    cup = Port_GlcCup_CupOfGym(menu->entries[cursor].trainerId);
    for (i = menu->count - 1; cup >= 0 && i > cursor; i--) {
        if (Port_GlcCup_CupOfGym(menu->entries[i].trainerId) == cup) {
            return i;
        }
    }
    return cursor;
}
