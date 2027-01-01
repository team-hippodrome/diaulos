// The battle's side summary cards, speed estimates and trainer memory (hippodrome-utils docs/specs
// PARTY_SUMMARY_BARS.md, SPEED_STAT_ESTIMATE.md, TRAINER_MEMORY.md), kept from the battle's own state. Stadion's
// battle_enhancements.c, for Stadium 2's engine. Compiled with the game code, so game/ holds only decomp code.
//
// Stadium 2 runs its battle engine on a thread of its own (BattleThread_MainLoop), which works out a whole turn before the
// presentation (the UI loop, Battle_MainLoop) shows it. The cards change as the screen shows the change, so they follow
// the presentation: the HP and status of the Pokémon out are the HUD's (sSideDisplayStates, the shown values), a send-out is
// the HUD's (a BattleSnapshot side change of kind 4), a move is revealed when "<user> used <move>!" comes up, a
// picked Pokémon not sent out yet when it strikes in BEAT UP. What
// the engine decides (who moved first, from Speed) is kept until the turn's first move comes up on screen.
//
// Block layouts (team sBattleTeams, party rows, battle state sBattleActiveMons): project memory diaulos-battle-state-layout.
//
// Held items: the viewer's own are known from the start; the others' come up when a battle message names them (the
// messages with the item-name token #42, see Port_EnhBattleText), or when the viewer can work them out: a Quick Claw
// (Port_EnhTurnOrder), a Bright Powder (Port_EnhSureHitMissed), a King's Rock (Port_EnhKingsRockFlinch); each only
// once the party row is checked to really hold it (HoldsItem). The card keeps the item it brought,
// also once it is eaten or stolen.
//
// Trainer memory: against a COM trainer of a cup (not the Challenge Cup, whose teams are random), a Gym Leader Castle
// room or the rival, what the cards learn is kept in <save>.memory: the team, each Pokémon sent out, each move used and
// each narrowed speed estimate and each held item seen. With the setting on, the opponent's cards start from what the memory already knows.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "6AA80.h"
#include "641E0.h"
#include "638E0.h"
#include "fragments/battle_engine/fragment79.h"
#include "fragments/battle_order_select/fragment12.h" // the order screen's state (D_81407BB8)

#include "enhancements/enhancements.h"
#include "enhancements/battle_cards.h"
#include "enhancements/card_models.h"
#include "rules/port_rules.h"

#include <hippodrome/speed_estimate.h>
#include <hippodrome/summary_card.h>
#include <hippodrome/trainer_memory.h>

// Team block (sBattleTeams[side]) bytes
#define TEAM_PARTY_COUNT 7
#define TEAM_BROUGHT 8
#define TEAM_ACTIVE 10    // the engine's active row
#define TEAM_ROWS 0x18    // 0x58-byte party rows
#define TEAM_NAME 0x48C   // the trainer's name, NUL-ended: up to 10 game characters (73C80.c decodes the 10-byte GB
                          // name into it), so it runs to TEAM_COM at most
#define TEAM_COM 0x49A    // the COM's AI level; 0 for a human trainer
#define ROW_SIZE 0x58
// Party row bytes
#define ROW_SPECIES 0x00
#define ROW_ITEM 0x01
#define ROW_MOVES 0x02
#define ROW_DVS 0x16 // native u16
#define ROW_LEVEL 0x1D
#define ROW_STATUS 0x24
#define ROW_HP 0x26
#define ROW_MAX_HP 0x28
#define ROW_SPEED 0x2E
// Battle state (sBattleActiveMons[side]) bytes
#define STATE_SUBSTATUS4 0x10 // 0x10: behind a substitute
#define STATE_SUBSTATUS5 0x11 // 0x01: badly poisoned, 0x08: transformed
#define STATE_SPEED_STAGE 0x20 // 7 = no change
#define STATE_SPEED_RAW 0x36
#define STATE_SPEED 0x40       // with its stage and paralysis, as the turn order compares it
// HUD values (sSideDisplayStates[side], BattleSnapshotDisplayState)
typedef struct ShownMon {
    /* 0x00 */ u32 name;
    /* 0x04 */ f32 hp;
    /* 0x08 */ u16 maxHp;
    /* 0x0A */ u16 status;
    /* 0x0C */ u16 dvs;
    /* 0x0E */ u8 level;
    /* 0x0F */ u8 species;
    /* 0x10 */ u8 tail[8];
} ShownMon;

#define MOVE_TRANSFORM 144
#define MOVE_BATON_PASS 226
#define SPECIES_MAX 251


static void EnhLog(const char* fmt, ...) {
    va_list ap;
    if (!Port_Enh_Log()) return;
    va_start(ap, fmt);
    fprintf(stderr, "[enh] ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
}

static u8* Team(s32 s) {
    return (u8*)sBattleTeams[s];
}

// On the battle order screen the cards read its own party records (sOrderRows, the same 0x58-byte rows); in battle,
// the engine's team blocks.
static s32 sOrderSelect;
static u8* sOrderRows[2][6];

static u8* Row(s32 s, s32 row) {
    if (sOrderSelect) return sOrderRows[s][(row >= 0 && row < 6) ? row : 0];
    return Team(s) + TEAM_ROWS + row * ROW_SIZE;
}

static u16 Half(const u8* p) {
    u16 v;
    memcpy(&v, p, 2); // (native order on the host)
    return v;
}

static const ShownMon* Shown(s32 s) {
    return (const ShownMon*)((u8*)sSideDisplayStates + s * sizeof(ShownMon));
}

static u8 BaseSpeed(u8 species) {
    return (species >= 1 && species <= SPECIES_MAX) ? Pokemon_GetBaseStat(species, 3) : 0;
}

static hu_status StatusOf(u8 condition, s32 toxic) {
    if (condition & 0x07) return HU_STATUS_SLEEP;
    if (condition & 0x20) return HU_STATUS_FREEZE;
    if (condition & 0x10) return HU_STATUS_BURN;
    if (condition & 0x40) return HU_STATUS_PARALYSIS;
    if (condition & 0x08) return toxic ? HU_STATUS_TOXIC : HU_STATUS_POISON;
    return HU_STATUS_NONE;
}

static s32 IsCom(s32 s) {
    return Team(s) != NULL && Team(s)[TEAM_COM] != 0;
}

// ---- the trainer memory key ----

// D_8009DF70's mode: the family in the high byte, the variant in the low one (BattleSetup_GetTrainerSetForRoom picks the trainer set).
#define MODE_FAMILY_CUP 0x000    // Stadium: variant 0 Little Cup, 1 Poké Cup, 2 Challenge Cup, 3 Prime Cup
#define MODE_FAMILY_CASTLE 0x300 // Gym Leader Castle: the room in unk_02 (5..24)
#define MODE_FAMILY_RIVAL 0x600
#define CUP_POKE 1
#define CUP_CHALLENGE 2

// A key is the trainer as the game picks it: `cup` the mode (family >> 4 | variant), `division` the Poké Cup's ball
// class or the castle's room, `round` Round 1 / 2 and `trainer` the battle's place in the cup or room (D_8009DF70
// unk_12, the order the trainers are met in, which is fixed; `trainer` < 0 takes it). Free Battle, Battle Now!, the
// Challenge Cup (random teams) and the rest have no memory. (Also the memory screen's, memory_screen.c.)
s32 PortEnh_TmKey(hu_tm_key* key, s32 trainer) {
    const unk_D_8009DF70* ctx = D_8009DF70;
    s32 family, variant, division;
    if (ctx == NULL) return 0;
    if (trainer < 0) trainer = ctx->unk_12;
    if (trainer < 0 || trainer > 0xFF) return 0;
    family = ctx->unk_00 & 0xFF00;
    variant = ctx->unk_00 & 0xFF;
    switch (family) {
        case MODE_FAMILY_CUP:
            if (variant > 3 || variant == CUP_CHALLENGE) return 0;
            division = (variant == CUP_POKE) ? ctx->unk_02 : 0;
            break;
        case MODE_FAMILY_CASTLE:
            division = ctx->unk_02;
            // the Cup format's fights are keyed as in the castle's own (glc_cups.c), so memory carries over
            {
                s32 d, t;
                if (Port_GlcCup_MemoryKey(ctx->unk_02, trainer, &d, &t)) {
                    division = d;
                    trainer = t;
                }
            }
            break;
        case MODE_FAMILY_RIVAL:
            division = 0;
            break;
        default:
            return 0;
    }
    key->game = HU_GAME_STADIUM_2;
    key->cup = (u8)((family >> 4) | variant);
    key->division = (u8)division;
    key->round = (ctx->unk_04 & 1) ? 1 : 0;
    key->trainer = (u8)trainer;
    return 1;
}

// ---- the cards ----

static hu_side sSides[2];
static s8 sCardOfRow[2][6]; // party row -> card, -1 none
static s8 sRowOfCard[2][6];
static s32 sViewer = -1; // the side whose own Pokémon are fully known (1P against the COM), -1 with two humans
static s32 sShownRow[2]; // the party row the HUD shows, -1 none yet
// Each party row's HP and status (GB bits) as the screen last showed them: the HUD's for the Pokémon out, the party
// row's for the others, held while the engine has sent one out ahead of the HUD (see Port_EnhBattleFrame).
static u16 sPresentedHp[2][6];
static u8 sPresentedStatus[2][6];
static s32 sReady;
static s32 sHasKey;
static hu_tm_key sKey;

// What the engine showed about Speed this turn, applied once the turn's first move comes up on screen.
static struct {
    s32 pending;
    s32 card;
    hu_turn_result result;
    u16 opponentSpeed;
    hu_speed_mods mods;
    u16 trueSpeed;
    hu_speed_range fallback;
} sSpeedSeen;
static s32 sSpeedCompared;
// A Quick Claw the viewer can work out (see Port_EnhTurnOrder), put on the card once the turn starts on screen.
static struct {
    s32 pending;
    s32 card;
    u16 item;
} sQuickClawSeen;
// A Bright Powder the viewer can work out (see Port_EnhSureHitMissed), by the side whose move missed: put on the
// target's card once the miss comes up on screen.
static struct {
    s32 pending;
    s32 target;
    s32 row;
    u16 item;
} sPowderMiss[2];
// A King's Rock the viewer can work out (see Port_EnhKingsRockFlinch), by the side that flinches: put on the holder's
// card once "<target> flinched!" comes up on screen.
static struct {
    s32 pending;
    s32 holder;
    s32 row;
    u16 item;
} sRockFlinch[2]; // by the side that flinches
static const u8* sTransformedInto[2][6]; // a transformed card's target (its party row), for its model
// Each side's Speed stage (-6..6) as the screen has shown it. The engine's (STATE_SPEED_STAGE) is already at the end of
// the turn while it plays out (ICY WIND's drop, AGILITY's rise): the shown one moves when the message saying so comes
// up (Port_EnhBattleText), and takes the engine's again when the next turn is ordered (both are then the same).
static s8 sShownStage[2];
// How many paralysis cuts each side's Speed has on it, as the screen has shown it. Being paralyzed is not enough: the
// game cuts Speed when the paralysis lands, when the Pokémon comes in and when all its stats are worked out again (HAZE,
// PSYCH UP), but a change of its Speed stage works Speed out from the raw stat without the cut (BattleStats_RecalculateSingleStat), so a
// paralyzed Pokémon hit by ICY WIND or using AGILITY has no cut left. Moves with the screen like sShownStage.
static u8 sShownCuts[2];
static u8 sBatonPass[2]; // BATON PASS shown used: the Pokémon it sends out keeps the stages

// The stat exp range card `card` of side `s` is held in (Stat Exp difficulty, statexp_difficulty.c): the range its
// party row got when the battle started; on the order screen (before the battle) the range the settings will give.
static void SeRangeOf(s32 s, s32 card, u16* lo, u16* hi);

static void SeRangeOf(s32 s, s32 card, u16* lo, u16* hi) {
    *lo = 0;
    *hi = HU_STAT_EXP_MAX;
    if (s < 0 || s > 1 || card < 0 || card >= HU_SIDE_MAX) return;
    if (!sOrderSelect) {
        Port_Enh_StatExpRange(s, sRowOfCard[s][card], lo, hi);
    } else if (sViewer >= 0 && s != sViewer) {
        Port_Enh_StatExpOpponentRange(lo, hi); // the COM's, as the battle will hold it
    }
}

static s32 CardOfRow(s32 s, s32 row) {
    return (row >= 0 && row < 6) ? sCardOfRow[s][row] : -1;
}

// The hidden side's cards are in an order that does not tell which were brought: the engine keeps the brought ones in
// its first rows (in the order they were picked), so the cards go by species and level instead.
static void OrderCards(s32 s, s32 count, s32 hidden) {
    s32 i, j;
    for (i = 0; i < count; i++) sRowOfCard[s][i] = (s8)i;
    for (i = 1; hidden && i < count; i++) {
        for (j = i; j > 0; j--) {
            const u8* a = Row(s, sRowOfCard[s][j - 1]);
            const u8* b = Row(s, sRowOfCard[s][j]);
            if (a[ROW_SPECIES] < b[ROW_SPECIES] ||
                (a[ROW_SPECIES] == b[ROW_SPECIES] && a[ROW_LEVEL] <= b[ROW_LEVEL])) {
                break;
            }
            s8 t = sRowOfCard[s][j - 1];
            sRowOfCard[s][j - 1] = sRowOfCard[s][j];
            sRowOfCard[s][j] = t;
        }
    }
    memset(sCardOfRow[s], -1, sizeof(sCardOfRow[s]));
    for (i = 0; i < count; i++) sCardOfRow[s][(s32)sRowOfCard[s][i]] = (s8)i;
}

static void InitSideOf(s32 s, s32 count, s32 brought) {
    s32 i, k;
    if (count < 1 || count > 6) count = 6;
    if (brought < 1 || brought > count) brought = count;
    if (sOrderSelect) {
        // the order screen lists the party in its own order, for both sides: the cards follow it
        for (i = 0; i < count; i++) sRowOfCard[s][i] = (s8)i;
        memset(sCardOfRow[s], -1, sizeof(sCardOfRow[s]));
        for (i = 0; i < count; i++) sCardOfRow[s][i] = (s8)i;
        hu_side_init_order_select(&sSides[s], count, brought, s == sViewer ? HU_REVEAL_ALL : HU_REVEAL_AS_USED);
    } else {
        OrderCards(s, count, s != sViewer);
        hu_side_init(&sSides[s], count, brought, s == sViewer ? HU_REVEAL_ALL : HU_REVEAL_AS_USED);
    }
    for (i = 0; i < count; i++) {
        const u8* row = Row(s, sRowOfCard[s][i]);
        u16 moves[HU_CARD_MOVES];
        for (k = 0; k < HU_CARD_MOVES; k++) moves[k] = row[ROW_MOVES + k];
        hu_side_set_mon(&sSides[s], i, row[ROW_SPECIES], row[ROW_LEVEL], Half(row + ROW_HP), Half(row + ROW_MAX_HP),
                        moves, BaseSpeed(row[ROW_SPECIES]), s == sViewer ? Half(row + ROW_SPEED) : 0);
        sSides[s].cards[i].item = (s == sViewer) ? row[ROW_ITEM] : 0; // (the held item once known)
        if (s != sViewer) {
            u16 lo, hi;
            SeRangeOf(s, i, &lo, &hi);
            if (lo != 0 || hi != HU_STAT_EXP_MAX) { // the estimate starts from the held range
                sSides[s].cards[i].speed = hu_speed_initial_se(BaseSpeed(row[ROW_SPECIES]), row[ROW_LEVEL], lo, hi);
                sSides[s].cards[i].transform_speed = sSides[s].cards[i].speed;
            }
        }
    }
    for (i = 0; i < 6; i++) {
        const u8* row = Row(s, i);
        sPresentedHp[s][i] = (i < count) ? Half(row + ROW_HP) : 0;
        sPresentedStatus[s][i] = (i < count) ? row[ROW_STATUS] : 0;
    }
    if (s == sViewer && !sOrderSelect) {
        u8 mask = 0;
        for (i = 0; i < brought; i++) mask |= (u8)(1 << CardOfRow(s, i));
        hu_side_set_picked(&sSides[s], mask); // (its own picks are known)
    }
    sShownRow[s] = -1;
}

static void InitSide(s32 s) {
    InitSideOf(s, Team(s)[TEAM_PARTY_COUNT], Team(s)[TEAM_BROUGHT]);
}

static void ApplyMemory(s32 h);

// The trainer memory of the COM's side: the team it showed, and what the memory already knows (moves seen, speeds).
static void InitMemory(void) {
    s32 h = (sViewer >= 0) ? !sViewer : -1;
    hu_tm_team_entry team[HU_TM_TEAM_MAX];
    char name[TEAM_COM - TEAM_NAME + 1];
    s32 i, k, count;

    sHasKey = h >= 0 && IsCom(h) && PortEnh_TmKey(&sKey, -1);
    if (!sHasKey) {
        return;
    }
    EnhLog("memory key: game %d cup 0x%02x division %d round %d trainer %d", sKey.game, sKey.cup, sKey.division,
           sKey.round, sKey.trainer);
    // (the order screen showed the whole team)
    for (i = 0; i < sSides[h].count; i++) {
        const u8* row = Row(h, i);
        team[i].species = row[ROW_SPECIES];
        team[i].level = row[ROW_LEVEL];
        for (k = 0; k < HU_TM_MOVES; k++) team[i].moves[k] = row[ROW_MOVES + k];
    }
    count = sSides[h].count;
    // The Rival: Harder vs Rival (harder_rival.c) gives him three more Pokémon, which stay in the memory also after
    // a battle with the option off (his own three only): what the memory knows of them is kept, after his team.
    if (sKey.cup == (MODE_FAMILY_RIVAL >> 4)) {
        const hu_tm_trainer* known = hu_tm_find(Port_Enh_Memory(), sKey);
        for (i = 0; known != NULL && i < known->team_count && count < HU_TM_TEAM_MAX; i++) {
            const hu_tm_mon* m = &known->team[i];
            for (k = 0; k < count && team[k].species != m->species; k++) {
            }
            if (k < count || m->species == 0) continue; // (in this battle's team)
            team[count].species = m->species;
            team[count].level = m->level;
            memcpy(team[count].moves, m->moves, sizeof(team[count].moves));
            count++;
        }
    }
    hu_tm_record_team(Port_Enh_Memory(), sKey, team, count);
    // (all of it: 8 bytes cut EXECUTIVE, and the other ROMs' EJECUTIVO, SIEGFRIED, DOMINIQUE, LENA&ALICE...)
    memcpy(name, Team(h) + TEAM_NAME, TEAM_COM - TEAM_NAME);
    name[TEAM_COM - TEAM_NAME] = '\0';
    hu_tm_record_name(Port_Enh_Memory(), sKey, name);
    Port_Enh_SaveMemory();

    ApplyMemory(h);
}

// What the memory already knows of side `h` (the COM's) goes on its cards: the moves seen and the speed estimates.
static void ApplyMemory(s32 h) {
    const hu_tm_trainer* t = hu_tm_find(Port_Enh_Memory(), sKey);
    s32 i, k;
    if (!Port_Enh_TrainerMemoryEnabled() || t == NULL) {
        return; // the memory is still kept, but these cards start from scratch
    }
    for (i = 0; i < sSides[h].count; i++) {
        hu_card* c = &sSides[h].cards[i];
        const hu_tm_mon* m = hu_tm_find_mon(t, c->species);
        hu_speed_range known;
        if (m == NULL) continue;
        u16 lo, hi;
        SeRangeOf(h, i, &lo, &hi);
        if (hu_tm_mon_speed(m, BaseSpeed(c->species), lo, hi, &known)) {
            const u16 true_speed = Half(Row(h, sRowOfCard[h][i]) + ROW_SPEED);
            bool was_reset = false;
            c->speed = hu_speed_validate(hu_speed_intersect(c->speed, known), true_speed, c->speed, &was_reset);
            if (was_reset) {
                EnhLog("speed estimate failsafe: card %d memory %u-%u excludes its speed; reset", (int)i, known.min,
                       known.max);
                hu_tm_clear_speed(Port_Enh_Memory(), sKey, c->species);
            }
            c->transform_speed = c->speed;
        }
        for (k = 0; k < HU_CARD_MOVES; k++) {
            if (hu_tm_move_seen(m, c->moves[k])) c->revealed |= (u8)(1 << k);
        }
        if (m->item != 0) c->item = m->item;
        EnhLog("memory: card %d (species %u) speed %u-%u, moves seen 0x%x, item %u", (int)i, c->species, c->speed.min,
               c->speed.max, c->revealed, m->item);
    }
}

void Port_EnhBattleBegin(void) {
    if (sOrderSelect) Port_EnhOrderSelectEnd();
    sReady = 0;
    sSpeedSeen.pending = 0;
    memset(sPowderMiss, 0, sizeof(sPowderMiss));
    memset(sRockFlinch, 0, sizeof(sRockFlinch));
    if (sBattleTeams[0] == NULL || sBattleTeams[1] == NULL) {
        return;
    }
    sViewer = (!IsCom(0) && IsCom(1)) ? 0 : (IsCom(0) && !IsCom(1)) ? 1 : -1;
    InitSide(0);
    InitSide(1);
    InitMemory();
    memset(sTransformedInto, 0, sizeof(sTransformedInto));
    memset(sShownStage, 0, sizeof(sShownStage));
    memset(sShownCuts, 0, sizeof(sShownCuts));
    memset(sBatonPass, 0, sizeof(sBatonPass));
    PortEnh_CardModelsFree();
    sReady = 1;
    EnhLog("battle: viewer %d, cards %d/%d (brought %d/%d), mode 0x%04x", (int)sViewer, sSides[0].count,
           sSides[1].count, sSides[0].brought, sSides[1].brought, D_8009DF70 != NULL ? D_8009DF70->unk_00 : 0xFFFF);
}

// The HUD shows side `s`'s Pokémon paralyzed.
static s32 ShownParalyzed(s32 s) {
    const s32 row = sShownRow[s];
    return row >= 0 && row < 6 && (sPresentedStatus[s][row] & 0x40) != 0;
}

void Port_EnhSentOut(int side, int row) {
    s32 c;
    if (!sReady || side < 0 || side > 1) return;
    c = CardOfRow(side, row);
    sShownRow[side] = row;
    if (!sBatonPass[side]) sShownStage[side] = 0; // (stages start neutral, unless BATON PASS passed them on)
    sBatonPass[side] = 0;
    sShownCuts[side] = (u8)ShownParalyzed(side); // (Battle_InitializeActivePokemon, Battle_ApplySwitchInState)
    if (c < 0) return;
    hu_side_send_out(&sSides[side], c);
    EnhLog("sent out: side %d card %d (species %u)", side, (int)c, sSides[side].cards[c].species);
    if (sHasKey && side != sViewer) {
        hu_tm_record_sent_out(Port_Enh_Memory(), sKey, sSides[side].cards[c].species, sSides[side].cards[c].level);
    }
}

// The Game Boy games' numbers, with the paralysis cut of the battle's rules
static const hu_speed_rules* SpeedRules(void) {
    static hu_speed_rules sRules;
    sRules = hu_gb_speed_rules;
    sRules.paralysis.den = (u16)(1 << PortRule_ParalysisShift(2));
    return &sRules;
}

// The stage and paralysis cuts that take side `s`'s raw Speed to the Speed the turn order compares, read back from the
// engine's own numbers. Not from the status: a paralyzed Pokémon can have no cut left (see sShownCuts), and TRANSFORM
// copies the target's Speed with its cut.
static hu_speed_mods ModsOf(s32 s) {
    const u8* st = (u8*)sBattleActiveMons[s];
    hu_speed_mods m = hu_speed_mods_none();
    u16 v;
    m.stage = (s8)(st[STATE_SPEED_STAGE] - 7);
    v = hu_apply_stage(SpeedRules(), Half(st + STATE_SPEED_RAW), m.stage);
    while (v > Half(st + STATE_SPEED) && v > 1) {
        v = v >> PortRule_ParalysisShift(2);
        if (v == 0) v = 1;
        m.paralysis_cuts++;
    }
    return m;
}

// The sanity check behind every item the viewer works out (Quick Claw, Bright Powder, King's Rock): party row `row` of
// side `s` really holds `item`, and it has the held effect `effect` (Item_GetEffect). An inference that fails it (an
// edge case the reasoning missed) is logged and dropped, so a card never shows an item its Pokémon does not hold.
static s32 HoldsItem(s32 s, s32 row, u16 item, u8 effect, const char* why) {
    const u8* r;
    if (Team(s) == NULL || row < 0 || row >= Team(s)[TEAM_PARTY_COUNT]) return 0;
    r = Row(s, row);
    if (item != 0 && r[ROW_ITEM] == item && Item_GetEffect((u8)item) == effect) return 1;
    EnhLog("item sanity check failed (%s): side %d row %d holds item %u (effect %u), inferred item %u (effect %u)", why,
           (int)s, (int)row, r[ROW_ITEM], Item_GetEffect(r[ROW_ITEM]), item, effect);
    return 0;
}

// Both used moves of the same priority bracket and Speed did not decide (Battle_SelectTurnOrder): a Quick Claw went off
// for the side that moved first. Stadium 2 says nothing when it does, but the viewer can still work it out when the COM
// moved first while even the top of its Speed estimate is below the viewer's Speed: then its card shows the item. When
// the estimate still overlaps the viewer's Speed, moving first could have been Speed, so nothing is revealed.
#define ITEM_EFFECT_QUICK_CLAW 74 // Item_GetEffect: QUICK CLAW (item 73)
static void QuickClawTurn(s32 h, s32 card, int order) {
    const u8* row = Row(h, Team(h)[TEAM_ACTIVE]);
    const u16 mySpeed = Half(((u8*)sBattleActiveMons[sViewer]) + STATE_SPEED);
    hu_speed_range shown;
    u8 item;
    if (order - 1 != h || Battle_CompareMovePriority() != 0) return; // the viewer moved first, or priority decided
    item = row[ROW_ITEM];
    if (sSides[h].cards[card].item == item) return;
    if (!HoldsItem(h, Team(h)[TEAM_ACTIVE], item, ITEM_EFFECT_QUICK_CLAW, "Quick Claw")) return;
    shown = hu_speed_shown(hu_card_shown_speed(&sSides[h].cards[card]), SpeedRules(), ModsOf(h));
    if (shown.max >= mySpeed) return; // (a tie is a coin flip)
    sQuickClawSeen.pending = 1;
    sQuickClawSeen.card = card;
    sQuickClawSeen.item = item;
    EnhLog("turn: side %d first by Quick Claw (estimate up to %u vs %u)", h, shown.max, mySpeed);
}

static void ApplyQuickClawSeen(void) {
    const s32 h = !sViewer;
    hu_card* c;
    if (!sQuickClawSeen.pending) return;
    sQuickClawSeen.pending = 0;
    c = &sSides[h].cards[sQuickClawSeen.card];
    c->item = sQuickClawSeen.item;
    EnhLog("item: side %d card %d (species %u) holds item %u (Quick Claw went off)", h, (int)sQuickClawSeen.card,
           c->species, sQuickClawSeen.item);
    if (sHasKey) {
        hu_tm_record_item(Port_Enh_Memory(), sKey, c->species, sQuickClawSeen.item);
        Port_Enh_SaveMemory();
    }
}

void Port_EnhSpeedCompared(void) {
    sSpeedCompared = 1;
}

// Speed decided the turn's order (Battle_CompareSpeedOrder: both used moves of the same priority bracket and no Quick Claw went
// off): the hidden Pokémon is at least as fast as the viewer's if it moved first, at most as fast if second. Only
// against the COM, and not while either side is transformed (a copied Speed says nothing of its own).
void Port_EnhTurnOrder(int order) {
    s32 compared = sSpeedCompared;
    s32 h, card;
    const u8 *mine, *theirs;
    sSpeedCompared = 0;
    if (!sReady) return;
    // the turn's orders are in and no move has run: the engine's stages are what the screen has shown
    for (h = 0; h < 2; h++) {
        if (sShownStage[h] != (s8)(((u8*)sBattleActiveMons[h])[STATE_SPEED_STAGE] - 7)) {
            EnhLog("speed stage: side %d shown %d, engine %d at the turn's start", h, sShownStage[h],
                   ((u8*)sBattleActiveMons[h])[STATE_SPEED_STAGE] - 7);
        }
        sShownStage[h] = (s8)(((u8*)sBattleActiveMons[h])[STATE_SPEED_STAGE] - 7);
        if (sShownCuts[h] != ModsOf(h).paralysis_cuts) {
            EnhLog("speed cuts: side %d shown %d, engine %d at the turn's start", h, sShownCuts[h],
                   ModsOf(h).paralysis_cuts);
        }
        sShownCuts[h] = ModsOf(h).paralysis_cuts;
    }
    sSpeedSeen.pending = 0;
    sQuickClawSeen.pending = 0;
    memset(sPowderMiss, 0, sizeof(sPowderMiss));
    memset(sRockFlinch, 0, sizeof(sRockFlinch));
    if (sHasKey) {
        Port_Enh_SaveMemory(); // last turn's moves and speeds (a battle can end by a reset)
    }
    if (sViewer < 0 || (order != 1 && order != 2)) return;
    h = !sViewer;
    mine = (u8*)sBattleActiveMons[sViewer];
    theirs = (u8*)sBattleActiveMons[h];
    card = CardOfRow(h, Team(h)[TEAM_ACTIVE]);
    if (card < 0 || (mine[STATE_SUBSTATUS5] & 8) || (theirs[STATE_SUBSTATUS5] & 8)) return;
    if (!compared) {
        QuickClawTurn(h, card, order);
        return;
    }
    sSpeedSeen.pending = 1;
    sSpeedSeen.card = card;
    sSpeedSeen.result = (order - 1 == h) ? HU_MOVED_FIRST : HU_MOVED_SECOND;
    sSpeedSeen.opponentSpeed = Half(mine + STATE_SPEED);
    sSpeedSeen.mods = ModsOf(h);
    sSpeedSeen.trueSpeed = Half(theirs + STATE_SPEED_RAW);
    {
        u16 lo, hi;
        SeRangeOf(h, card, &lo, &hi);
        sSpeedSeen.fallback =
            hu_speed_initial_se(BaseSpeed(sSides[h].cards[card].species), sSides[h].cards[card].level, lo, hi);
    }
    EnhLog("turn: side %d first by Speed (%u vs %u: stage %d, paralysis cuts %d)", order - 1, sSpeedSeen.opponentSpeed,
           Half(theirs + STATE_SPEED), (int)sSpeedSeen.mods.stage, (int)sSpeedSeen.mods.paralysis_cuts);
}

static void ApplySpeedSeen(void) {
    s32 h = !sViewer;
    hu_card* c;
    bool was_reset = false;
    if (!sSpeedSeen.pending) return;
    sSpeedSeen.pending = 0;
    c = &sSides[h].cards[sSpeedSeen.card];
    if (hu_speed_observe_checked(&c->speed, sSpeedSeen.result, sSpeedSeen.opponentSpeed, SpeedRules(),
                                 sSpeedSeen.mods, sSpeedSeen.trueSpeed, sSpeedSeen.fallback, &was_reset)) {
        c->transform_speed = c->speed;
        EnhLog("speed estimate: card %d now %u-%u", sSpeedSeen.card, c->speed.min, c->speed.max);
        if (sHasKey) {
            u16 lo, hi;
            SeRangeOf(h, sSpeedSeen.card, &lo, &hi);
            hu_tm_record_speed_se(Port_Enh_Memory(), sKey, c->species, BaseSpeed(c->species), c->speed, lo, hi);
        }
    } else if (was_reset) {
        c->transform_speed = c->speed;
        EnhLog("speed estimate failsafe: card %d reset to %u-%u", sSpeedSeen.card, c->speed.min, c->speed.max);
        if (sHasKey) hu_tm_clear_speed(Port_Enh_Memory(), sKey, c->species);
    }
}

// Reveals `move` on `side`'s card `c` when it is one of the card's own moves.
static void RevealMove(int side, s32 c, int move, const char* why) {
    hu_card* card = &sSides[side].cards[c];
    s32 k;
    for (k = 0; k < HU_CARD_MOVES; k++) {
        if (card->moves[k] != 0 && card->moves[k] == move) {
            hu_side_move_used(&sSides[side], c, k);
            EnhLog("move: side %d card %d slot %d move %d (%s)", side, (int)c, (int)k, move, why);
            if (sHasKey && side != sViewer) {
                hu_tm_record_move(Port_Enh_Memory(), sKey, card->species, (u16)move);
                Port_Enh_SaveMemory(); // (a reset can end the battle at any time)
            }
            return;
        }
    }
}

// The "used" move and its user's side announced in each battle record (sBattleSnapshotQueue's 30 records), written on the
// engine's thread ahead of the presentation.
#define RECORD_COUNT 30
static u8 sRecordMove[RECORD_COUNT];
static u8 sRecordSide[RECORD_COUNT];
// BEAT UP's strike in each record: 1 + the striking party row, 0 for none, and its side.
static u8 sRecordStriker[RECORD_COUNT];
static u8 sRecordStrikerSide[RECORD_COUNT];

void Port_EnhMoveAnnounced(int record, int side, int move) {
    if (record < 0 || record >= RECORD_COUNT) return;
    if (move == 0) sRecordStriker[record] = 0; // (a fresh record)
    sRecordMove[record] = (u8)move;
    sRecordSide[record] = (u8)side;
}

void Port_EnhBeatUpStrike(int record, int side, int row) {
    if (record < 0 || record >= RECORD_COUNT || row < 0 || row >= 6) return;
    sRecordStriker[record] = (u8)(row + 1);
    sRecordStrikerSide[record] = (u8)side;
}

// BEAT UP shows each Pokémon of the user's picked team that strikes ("<Pokémon>'s attack!", with its model): it is now
// known to be picked, without having been sent out. Those it leaves out have fainted or have a status condition, so
// they have been out before: a whole BEAT UP reveals the team, and the cards still Unknown become Not Picked.
static void RevealStriker(int record) {
    const s32 side = sRecordStrikerSide[record];
    s32 c;
    if (sRecordStriker[record] == 0 || side > 1) return;
    c = CardOfRow(side, sRecordStriker[record] - 1);
    if (c < 0 || (sSides[side].cards[c].flags & HU_CARD_F_PICK_KNOWN)) return;
    hu_side_pick(&sSides[side], c);
    EnhLog("picked: side %d card %d (species %u) strikes in BEAT UP", (int)side, (int)c, sSides[side].cards[c].species);
}

// "<user> used <move>!" comes up in the message box: the move is revealed. Not every move then goes through the "used"
// step (Port_EnhMovePresented): SUBSTITUTE plays through set 11, and a move calling another (SLEEP TALK, METRONOME,
// MIRROR MOVE) shares its message with the called one ("ABRA used SLEEP TALK!" then "ABRA's TACKLE!"), whose "used" step
// only knows the called move.
void Port_EnhRecordPresented(int record) {
    s32 side, c;
    if (!sReady || record < 0 || record >= RECORD_COUNT) return;
    RevealStriker(record);
    if (sRecordMove[record] == 0) return;
    side = sRecordSide[record];
    if (side > 1) return;
    ApplySpeedSeen(); // (the turn has started on screen)
    ApplyQuickClawSeen();
    if (sRecordMove[record] == MOVE_BATON_PASS) sBatonPass[side] = 1;
    c = CardOfRow(side, sShownRow[side]);
    if (c < 0 || (sSides[side].cards[c].flags & HU_CARD_F_TRANSFORMED)) return;
    RevealMove(side, c, sRecordMove[record], "message");
}

// "<user> used <move>!": the move is revealed (even if it then misses or fails; a Pokémon that could not act shows no
// such line). Only a move of the card's own moveset, and not while it is transformed (its moves are copies). A move
// another one calls comes up the same way (SLEEP TALK picks one of the card's own). Port_EnhRecordPresented reveals the
// moves this step does not see.
void Port_EnhMovePresented(int side, int move) {
    s32 c;
    hu_card* card;
    if (!sReady || side < 0 || side > 1) return;
    ApplySpeedSeen(); // (the turn has started on screen)
    ApplyQuickClawSeen();
    if (move == MOVE_BATON_PASS) sBatonPass[side] = 1;
    c = CardOfRow(side, sShownRow[side]);
    if (c < 0) return;
    card = &sSides[side].cards[c];
    if (!(card->flags & HU_CARD_F_TRANSFORMED)) {
        RevealMove(side, c, move, "used");
    }
    if (move == MOVE_TRANSFORM && (((u8*)sBattleActiveMons[side])[STATE_SUBSTATUS5] & 8) && !(card->flags & HU_CARD_F_TRANSFORMED)) {
        // the copied Speed: the viewer knows its own exactly; the other side's is its estimate
        s32 o = !side;
        s32 oc = CardOfRow(o, sShownRow[o]);
        hu_speed_range copied = (oc >= 0) ? hu_card_shown_speed(&sSides[o].cards[oc]) : card->speed;
        hu_side_transform(&sSides[side], c, ((u8*)sBattleActiveMons[side])[0], copied);
        if (c < 6) sTransformedInto[side][c] = Row(o, sShownRow[o]);
        sShownStage[side] = sShownStage[o]; // (its stages and its Speed as it is are copied too: BattleEffect_ApplyTransform)
        sShownCuts[side] = sShownCuts[o];
        EnhLog("transform: side %d card %d into species %u", side, (int)c, ((u8*)sBattleActiveMons[side])[0]);
    }
}

// The battle messages that name a held item (text file 16; #42 is the item's name), each about the item's holder
// (the record's side): THIEF taking it (45), LEFTOVERS (64), an item protecting from a status (71), a berry restoring
// HP (72), curing confusion (95), FOCUS BAND (134), BERSERK GENE (151) and MYSTERYBERRY (153).
#define TEXT_BATTLE 0x10
#define TEXT_ITEM_TOKEN "#42"
#define ITEM_MAX 255

static s32 NamesItem(s32 textId) {
    switch (textId) {
        case 45: case 64: case 71: case 72: case 95: case 134: case 151: case 153: return 1;
        default: return 0;
    }
}

// The item a formatted line names: the template's text around #42 (from the last placeholder before it) must surround
// the item's name exactly; the longest name that fits wins (GOLD BERRY over BERRY). 0 if none.
static u16 ItemNamedBy(s32 textId, const char* line) {
    const char* tpl = (const char*)Text_GetString(TEXT_BATTLE, textId);
    const char *token, *lit, *p;
    size_t litLen, postLen, lineLen;
    s32 anchored = 1;
    u16 best = 0;
    size_t bestLen = 0;
    s32 item;
    if (tpl == NULL || line == NULL || (token = strstr(tpl, TEXT_ITEM_TOKEN)) == NULL) return 0;
    lit = tpl;
    for (p = tpl; p < token; p++) {
        if (p[0] == '#' && p + 3 <= token) {
            lit = p + 3;
            anchored = 0;
        }
    }
    litLen = (size_t)(token - lit);
    postLen = strlen(token + 3);
    lineLen = strlen(line);
    for (item = 1; item <= ITEM_MAX; item++) {
        const char* name = (const char*)Item_GetName((u8)item);
        size_t nameLen = (name != NULL) ? strlen(name) : 0;
        size_t tail = litLen + nameLen + postLen;
        const char* at;
        if (nameLen == 0 || nameLen <= bestLen || tail > lineLen || (anchored && tail != lineLen)) continue;
        at = line + lineLen - tail;
        if (memcmp(at, lit, litLen) == 0 && memcmp(at + litLen, name, nameLen) == 0 &&
            memcmp(at + litLen + nameLen, token + 3, postLen) == 0) {
            best = (u16)item;
            bestLen = nameLen;
        }
    }
    return best;
}

// The battle messages that change a Speed stage on screen (text file 16): #43 is "<Pokémon>'s <stat>" (stat names from
// entry 13 on, SPEED being 13): "#43 fell!" / "sharply fell!" / "went up!" / "went way up!" (141-144), each about the
// Pokémon of the line's side (the one whose stat changes: ICY WIND's target, AGILITY's user). HAZE: "All stat changes
// were eliminated!" (104); PSYCH UP: "It copied the stat changes of #28!" (73).
#define TEXT_STAT_SPEED 13
#define TEXT_STAGES_COPIED 73
#define TEXT_STAGES_CLEARED 104
#define TEXT_STAT_FELL 141
#define TEXT_STAT_SHARPLY_FELL 142
#define TEXT_STAT_ROSE 143
#define TEXT_STAT_SHARPLY_ROSE 144

static void SpeedStageText(s32 side, s32 textId, const char* line) {
    const char* speed;
    s32 delta = 0;
    switch (textId) {
        case TEXT_STAGES_CLEARED:
            sShownStage[0] = sShownStage[1] = 0;
            sShownCuts[0] = (u8)ShownParalyzed(0); // (all stats worked out again, with the cut: BattleStats_RecalculateSideStats)
            sShownCuts[1] = (u8)ShownParalyzed(1);
            EnhLog("speed stage: both sides 0 (all stat changes eliminated)");
            return;
        case TEXT_STAGES_COPIED:
            sShownStage[side] = sShownStage[!side];
            sShownCuts[side] = (u8)ShownParalyzed(side); // (as for HAZE)
            EnhLog("speed stage: side %d copied %d", (int)side, sShownStage[side]);
            return;
        case TEXT_STAT_FELL: delta = -1; break;
        case TEXT_STAT_SHARPLY_FELL: delta = -2; break;
        case TEXT_STAT_ROSE: delta = 1; break;
        case TEXT_STAT_SHARPLY_ROSE: delta = 2; break;
        default: return;
    }
    speed = (const char*)Text_GetString(TEXT_BATTLE, TEXT_STAT_SPEED);
    if (speed == NULL || line == NULL || strstr(line, speed) == NULL) return;
    sShownStage[side] = (s8)(sShownStage[side] + delta);
    if (sShownStage[side] < -6) sShownStage[side] = -6;
    if (sShownStage[side] > 6) sShownStage[side] = 6;
    // (Speed worked out from the raw stat, without the paralysis cut unless the rules keep it: BattleStats_RecalculateSingleStat)
    sShownCuts[side] = (u8)(PortRule_CutsStay() && ShownParalyzed(side));
    EnhLog("speed stage: side %d now %d (\"%s\")", (int)side, sShownStage[side], line);
}

// A move of 100% accuracy (not one that skips the roll, like SWIFT or FAINT ATTACK) missed while both sides' stages
// still left it sure to hit: the user's accuracy at least neutral and the target's evasion no higher than that (all
// shown on screen). Stadium 2 has no 1/256 miss (BattleMove_CheckHitAccuracy skips the roll at 255), and moves that cannot connect
// (FLY, DIG, PROTECT, DREAM EATER on an awake target) fail before the roll, so the only thing left that can make it
// miss is the target's held BRIGHT POWDER: its card shows it once "<user>'s attack missed!" comes up.
#define ITEM_EFFECT_BRIGHT_POWDER 0x4D // Item_GetEffect: BRIGHT POWDER (item 3, -20 accuracy)
#define TEXT_BUT_MISSED 85 // "But #26's attack missed!"
#define TEXT_MISSED 86     // "#26's attack missed!"

void Port_EnhSureHitMissed(int attacker, int target, int item) {
    if (!sReady || attacker < 0 || attacker > 1 || target < 0 || target > 1 || attacker == target) return;
    if (Team(target) == NULL || !HoldsItem(target, Team(target)[TEAM_ACTIVE], (u16)item, ITEM_EFFECT_BRIGHT_POWDER,
                                           "Bright Powder")) {
        return;
    }
    sPowderMiss[attacker].pending = 1;
    sPowderMiss[attacker].target = target;
    sPowderMiss[attacker].row = Team(target)[TEAM_ACTIVE];
    sPowderMiss[attacker].item = (u16)item;
    EnhLog("miss: side %d missed a sure hit on side %d row %d (item %d)", attacker, target, sPowderMiss[attacker].row,
           item);
}

static void PowderMissText(s32 side, s32 textId) {
    s32 t, c;
    hu_card* card;
    if ((textId != TEXT_MISSED && textId != TEXT_BUT_MISSED) || !sPowderMiss[side].pending) return;
    sPowderMiss[side].pending = 0;
    t = sPowderMiss[side].target;
    c = CardOfRow(t, sPowderMiss[side].row);
    if (c < 0) return;
    card = &sSides[t].cards[c];
    if (card->item != sPowderMiss[side].item) {
        EnhLog("item: side %d card %d (species %u) holds item %u (a sure hit missed)", (int)t, (int)c, card->species,
               sPowderMiss[side].item);
    }
    card->item = sPowderMiss[side].item;
    if (sHasKey && t != sViewer) {
        hu_tm_record_item(Port_Enh_Memory(), sKey, card->species, card->item);
        Port_Enh_SaveMemory(); // (a reset can end the battle at any time)
    }
}

// A move with no flinch chance of its own (its command stream has no flinch command: not BITE, STOMP, SKY ATTACK,
// SNORE...) made the target flinch: only the user's KING'S ROCK (command 0x44, BattleCommand_ApplyHeldFlinch) can
// have done it. The flinch shows only if the target had not moved yet this turn, as "<target> flinched!": then the
// user's card shows the item.
#define ITEM_EFFECT_KINGS_ROCK 0x4B // Item_GetEffect: KING'S ROCK (item 82, 30/256)
#define TEXT_FLINCHED 90           // "#26 flinched!"

void Port_EnhKingsRockFlinch(int attacker, int target, int item, int ownFlinchChance) {
    if (!sReady || attacker < 0 || attacker > 1 || target < 0 || target > 1 || attacker == target) return;
    if (ownFlinchChance) {
        EnhLog("flinch: side %d by King's Rock, but the move can flinch on its own", target);
        return;
    }
    if (Team(attacker) == NULL ||
        !HoldsItem(attacker, Team(attacker)[TEAM_ACTIVE], (u16)item, ITEM_EFFECT_KINGS_ROCK, "King's Rock")) {
        return;
    }
    sRockFlinch[target].pending = 1;
    sRockFlinch[target].holder = attacker;
    sRockFlinch[target].row = Team(attacker)[TEAM_ACTIVE];
    sRockFlinch[target].item = (u16)item;
    EnhLog("flinch: side %d by side %d row %d's King's Rock (item %d)", target, attacker, sRockFlinch[target].row, item);
}

static void RockFlinchText(s32 side, s32 textId) {
    s32 h, c;
    hu_card* card;
    if (textId != TEXT_FLINCHED || !sRockFlinch[side].pending) return;
    sRockFlinch[side].pending = 0;
    h = sRockFlinch[side].holder;
    c = CardOfRow(h, sRockFlinch[side].row);
    if (c < 0) return;
    card = &sSides[h].cards[c];
    if (card->item != sRockFlinch[side].item) {
        EnhLog("item: side %d card %d (species %u) holds item %u (a flinch with no flinch chance)", (int)h, (int)c,
               card->species, sRockFlinch[side].item);
    }
    card->item = sRockFlinch[side].item;
    if (sHasKey && h != sViewer) {
        hu_tm_record_item(Port_Enh_Memory(), sKey, card->species, card->item);
        Port_Enh_SaveMemory(); // (a reset can end the battle at any time)
    }
}

void Port_EnhBattleText(int side, int textId, const char* line) {
    s32 c;
    u16 item;
    hu_card* card;
    if (!sReady || side < 0 || side > 1) return;
    SpeedStageText(side, textId, line);
    PowderMissText(side, textId);
    RockFlinchText(side, textId);
    if (!NamesItem(textId)) return;
    c = CardOfRow(side, sShownRow[side]);
    item = ItemNamedBy(textId, line);
    if (c < 0 || item == 0) {
        EnhLog("item message %d: side %d card %d, no item in \"%s\"", textId, side, (int)c, line);
        return;
    }
    card = &sSides[side].cards[c];
    if (card->item != item) EnhLog("item: side %d card %d (species %u) holds item %u", side, (int)c, card->species, item);
    card->item = item;
    if (sHasKey && side != sViewer) {
        hu_tm_record_item(Port_Enh_Memory(), sKey, card->species, item);
        Port_Enh_SaveMemory(); // (a reset can end the battle at any time)
    }
}

// GSC type ids (the move data's) -> hippodrome-utils' types
u8 PortEnh_HuType(u8 t) {
    switch (t) {
        case 0x00: return HU_TYPE_NORMAL;
        case 0x01: return HU_TYPE_FIGHTING;
        case 0x02: return HU_TYPE_FLYING;
        case 0x03: return HU_TYPE_POISON;
        case 0x04: return HU_TYPE_GROUND;
        case 0x05: return HU_TYPE_ROCK;
        case 0x07: return HU_TYPE_BUG;
        case 0x08: return HU_TYPE_GHOST;
        case 0x09: return HU_TYPE_STEEL;
        case TYPE_FAIRY: return HU_TYPE_FAIRY;
        case 0x14: return HU_TYPE_FIRE;
        case 0x15: return HU_TYPE_WATER;
        case 0x16: return HU_TYPE_GRASS;
        case 0x17: return HU_TYPE_ELECTRIC;
        case 0x18: return HU_TYPE_PSYCHIC;
        case 0x19: return HU_TYPE_ICE;
        case 0x1A: return HU_TYPE_DRAGON;
        case 0x1B: return HU_TYPE_DARK;
        default: return HU_TYPE_UNKNOWN; // (0x13, Curse's ???)
    }
}

#define TEXT_MOVE_NAMES 6 // Text_GetString table: entry move - 1 (0 = POUND)
#define ROW_NICKNAME 0x34
#define NAME_MALE 0xA9   // the font's ♂ (text table 13 entry 29)
#define NAME_FEMALE 0xBE // ♀ (entry 30)
#define NICKNAME_LEN 11
extern s32 func_80064474(u8 species, u16 dvs); // 641E0.c: 0 genderless, 1 male, 2 female

// What the summary bars draw (summary_bars.cpp), each frame the HUD is up.
static void Publish(void) {
    static PortEnhBattleView v;
    s32 s, i, k;
    memset(&v, 0, sizeof(v));
    v.viewer = sViewer;
    v.orderSelect = (uint8_t)sOrderSelect;
    for (s = 0; s < 2; s++) {
        const s32 active = CardOfRow(s, sShownRow[s]);
        v.sides[s] = sSides[s];
        for (i = 0; i < sSides[s].count; i++) {
            const hu_card* c = &sSides[s].cards[i];
            const u8* r = Row(s, sRowOfCard[s][i]);
            hu_speed_range sr = hu_card_shown_speed(c);
            char nick[NICKNAME_LEN + 1];
            // its nickname (an unnamed Pokémon's is its species name); it stays while transformed
            memcpy(nick, r + ROW_NICKNAME, NICKNAME_LEN);
            nick[NICKNAME_LEN] = '\0';
            // its gender as the game shows it after a name (the order screen's func_81405CC4: species and DVs); a
            // name that ends with that same symbol (Nidoran's species names) gives it to the card's mark instead
            v.gender[s][i] = (u8)func_80064474(r[ROW_SPECIES], Half(r + ROW_DVS));
            if (v.gender[s][i] != 0) {
                const u8 mark = v.gender[s][i] == 1 ? NAME_MALE : NAME_FEMALE;
                const size_t len = strlen(nick);
                if (len > 1 && (u8)nick[len - 1] == mark) nick[len - 1] = '\0';
            }
            Port_TextToUtf8(nick, v.names[s][i], PORT_ENH_TEXT);
            for (k = 0; k < HU_CARD_MOVES; k++) {
                const u16 move = c->moves[k];
                v.moveTypes[s][i][k] = HU_TYPE_UNKNOWN;
                if (move >= 1 && move <= 251) {
                    Port_TextToUtf8((const char*)Text_GetString(TEXT_MOVE_NAMES, move - 1), v.moves[s][i][k],
                                    PORT_ENH_TEXT);
                    v.moveTypes[s][i][k] = PortEnh_HuType(PortRule_MoveTypeOf(c->model_species, (u8)move));
                }
            }
            // speed as the turn order compares it now: stage and paralysis applied to the active one, while the
            // engine's battle state is still that Pokémon's (the engine runs ahead of the screen: across a switch it
            // already holds the incoming one's Speed while the HUD still shows the one leaving)
            if (!sOrderSelect && i == active && (c->flags & HU_CARD_F_ACTIVE) && Team(s) != NULL &&
                Team(s)[TEAM_ACTIVE] == sShownRow[s]) {
                hu_speed_mods m = ModsOf(s);
                // the engine is ahead of the screen while the turn plays out: the stage and the paralysis cut are the
                // ones shown (ICY WIND, AGILITY, THUNDER WAVE, BODY SLAM's side effect, a PRZCUREBERRY)
                const s32 ahead = m.paralysis_cuts != sShownCuts[s] || m.stage != sShownStage[s];
                m.paralysis_cuts = sShownCuts[s];
                m.stage = sShownStage[s];
                if (s == sViewer && !(c->flags & HU_CARD_F_TRANSFORMED)) {
                    if (!ahead) {
                        sr = hu_speed_exact(Half(((u8*)sBattleActiveMons[s]) + STATE_SPEED));
                    } else {
                        sr = hu_speed_exact(
                            hu_effective_speed(SpeedRules(), Half(((u8*)sBattleActiveMons[s]) + STATE_SPEED_RAW), m));
                    }
                } else {
                    sr = hu_speed_shown(sr, SpeedRules(), m);
                }
            } else if (sOrderSelect ? (r[ROW_STATUS] & 0x40) != 0 : c->status == HU_STATUS_PARALYSIS) {
                // a paralyzed one on the bench: Battle_InitializeActivePokemon quarters its Speed again as it comes
                // in (stages start neutral), so that is the Speed it will have
                hu_speed_mods m = hu_speed_mods_none();
                m.paralysis_cuts = 1;
                sr = hu_speed_shown(sr, SpeedRules(), m);
            }
            v.speed[s][i] = sr;
            if (c->item != 0) {
                Port_TextToUtf8((const char*)Item_GetName((u8)c->item), v.items[s][i], PORT_ENH_TEXT);
            }
            v.modelReady[s][i] = (u8)PortEnh_CardModelReady(s, i);
            v.species[s][i] = c->model_species;
        }
    }
    Port_Enh_PublishBattle(&v);
}

// The engine's active Pokémon of side s is party row `row` while the HUD still shows another (or none yet): the engine
// has sent it out ahead of the screen, and its party row already holds what the turn will do to it.
static s32 EngineAhead(s32 s, s32 row) {
    return !sOrderSelect && Team(s) != NULL && Team(s)[TEAM_ACTIVE] == row && row != sShownRow[s];
}

int32_t Port_EnhShownRow(int32_t side) {
    return (sReady && side >= 0 && side <= 1) ? sShownRow[side] : -1;
}

int32_t Port_EnhHeldPartyRow(int32_t side, int32_t row, uint16_t* hp, uint8_t* status) {
    if (!sReady || side < 0 || side > 1 || row < 0 || row >= sSides[side].count || !EngineAhead(side, row)) return 0;
    *hp = sPresentedHp[side][row];
    *status = sPresentedStatus[side][row];
    return 1;
}

// Each frame: the HP and status the HUD shows for the Pokémon out, the party's for the others.
void Port_EnhBattleFrame(void) {
    s32 s, i;
    if (!sReady) return;
    for (s = 0; s < 2; s++) {
        hu_side* side = &sSides[s];
        for (i = 0; i < side->count; i++) {
            const s32 row = sRowOfCard[s][i];
            const u8* r = Row(s, row);
            u16 hp;
            hu_status status;
            if (row == sShownRow[s]) {
                const ShownMon* m = Shown(s);
                hp = (m->hp > 1.0f) ? (u16)m->hp : (m->hp > 0.0f) ? 1 : 0; // (as the HUD shows it)
                status = StatusOf((u8)m->status, (((u8*)sBattleActiveMons[s])[STATE_SUBSTATUS5] & 1) != 0);
                hu_side_set_substitute(side, i, (((u8*)sBattleActiveMons[s])[STATE_SUBSTATUS4] & 0x10) != 0);
                if (((sPresentedStatus[s][row] ^ (u8)m->status) & 0x40) != 0) {
                    sShownCuts[s] = (m->status & 0x40) != 0; // (paralyzed: Speed is cut; cured: worked out again)
                    EnhLog("speed cuts: side %d now %d (paralysis shown)", (int)s, sShownCuts[s]);
                }
                sPresentedStatus[s][row] = (u8)m->status;
            } else if (EngineAhead(s, row)) {
                // the engine has already sent it out while the HUD still shows the one leaving: its party row now
                // runs ahead of the screen (the turn's end-of-turn burn or poison damage, Spikes, a status, paralysis),
                // so the card keeps what was last shown until the HUD shows it come in
                continue;
            } else {
                hp = Half(r + ROW_HP);
                status = StatusOf(r[ROW_STATUS], 0);
                sPresentedStatus[s][row] = r[ROW_STATUS];
            }
            sPresentedHp[s][row] = hp;
            hu_side_set_hp(side, i, hp);
            hu_side_set_status(side, i, status);
            if (hp == 0 && (side->cards[i].flags & HU_CARD_F_SENT_OUT)) {
                if (!(side->cards[i].flags & HU_CARD_F_FAINTED)) EnhLog("fainted: side %d card %d", s, (int)i);
                hu_side_faint(side, i);
            }
        }
        hu_side_tick(side);
    }
    Publish();
}

// What side s's battle model shows from its species' battle cues (rows of 0x14 bytes: [0] animation, [1] event track,
// -1 none): fainting (row 253, eyes at its byte 0xA: BattleAnim_InitFaintTimingAndCamera/BattleAnim_ClampFaintFinalFrame), frozen (row 254 on frame 6, or 0
// for the sFreezeFrameZeroSpecies species: BattleAnim_ApplyFreezePose), asleep (row 261, BattleAnim_ApplySleepPose: every species plays the row's animation,
// for most the battle idle; Wigglytuff, Golbat, Primeape, Victreebel, Voltorb, Exeggutor, Weezing and Crobat have one of
// their own. The BattleAnim_UsesFullSleepAnim species leave out the row's eyes).
#define CUE_ROW(n) ((n) * 0x14)
#define CUE_IDLE 251
#define CUE_FAINT 253
#define CUE_FREEZE 254
#define CUE_SLEEP 261
extern ActivePokemon* sBattleActors[2];
extern s32 BattleAnim_UsesFullSleepAnim(ActivePokemon*);
static void BattleCues(s32 s, PortEnhCardCues* cues) {
    const ActivePokemon* a = sBattleActors[s];
    const u8* r;
    memset(cues, 0, sizeof(*cues));
    cues->card = -1;
    if (a == NULL || a->animationRecords == NULL || sShownRow[s] < 0) return;
    r = (const u8*)a->animationRecords;
    cues->card = (s16)CardOfRow(s, sShownRow[s]);
    cues->species = a->displayObject.modelId;
    cues->battleAnim = a->displayObject.unk_040.unk_00;
    cues->faintAnim = r[CUE_ROW(CUE_FAINT)];
    cues->faintEvents = (s8)r[CUE_ROW(CUE_FAINT) + 1];
    cues->faintEyesFrame = r[CUE_ROW(CUE_FAINT) + 0xA];
    cues->freezeAnim = r[CUE_ROW(CUE_FREEZE)];
    cues->freezeEvents = (s8)r[CUE_ROW(CUE_FREEZE) + 1];
    cues->freezeFrame = BattleScene_U16ArrayContains((u16)a->displayObject.modelId, sFreezeFrameZeroSpecies, 10) ? 0 : 6;
    cues->noEyeTrack = BattleAnim_UsesFullSleepAnim((ActivePokemon*)a) != 0;
    cues->sleepAnim = r[CUE_ROW(CUE_SLEEP)];
    // (the battle idle: the card keeps its own idle, the preview's)
    if (!cues->noEyeTrack && cues->sleepAnim == r[CUE_ROW(CUE_IDLE)]) cues->sleepAnim = -1;
    cues->sleepEvents = (s8)r[CUE_ROW(CUE_SLEEP) + 1];
}

// The cards' models: each card's own Pokémon (its target's while transformed), drawn after the HUD.
void Port_EnhBattleDraw(void) {
    PortEnhCardCues cues[2];
    s32 s, i;
    if (!sReady || !Port_Enh_SummaryBarsEnabled()) return;
    for (s = 0; s < 2; s++) {
        for (i = 0; i < sSides[s].count; i++) {
            const u8* into = (sSides[s].cards[i].flags & HU_CARD_F_TRANSFORMED) ? sTransformedInto[s][i] : NULL;
            PortEnh_CardModelsLoad(s, i, into != NULL ? into : Row(s, sRowOfCard[s][i]));
        }
    }
    for (s = 0; s < 2; s++) BattleCues(s, &cues[s]);
    PortEnh_CardModelsDraw(sSides, cues);
}

void Port_EnhBattleEnd(void) {
    PortEnh_CardModelsFree();
    if (sReady && sHasKey) {
        Port_Enh_SaveMemory();
    }
    if (sReady && Port_Enh_Log()) {
        s32 s, i;
        for (s = 0; s < 2; s++) {
            for (i = 0; i < sSides[s].count; i++) {
                const hu_card* c = &sSides[s].cards[i];
                EnhLog("end: side %d card %d species %u hp %u/%u state %d revealed 0x%x speed %u-%u", s, (int)i,
                       c->species, c->hp, c->max_hp, (int)hu_card_get_state(c), c->revealed, c->speed.min,
                       c->speed.max);
            }
        }
    }
    sReady = 0;
}

// ---- the battle order screen (fragment12) ----
// The summary bars show both parties there too, as the battle will start them (PARTY_SUMMARY_BARS "State"): every card
// starts Unknown, the viewer's picks mark theirs Picked (the rest Not Picked once all are picked); the COM's picks stay
// hidden. The opponent's cards start from what the trainer memory knows. A tag battle (two trainers a side) has no
// cards. The battle starts its own (Port_EnhBattleBegin).
void Port_EnhOrderSelectFrame(void) {
    Fragment12State* st = &D_81407BB8;
    s32 s, i;

    if (!Port_Enh_SummaryBarsEnabled()) return;
    for (s = 0; s < 2; s++) {
        const Fragment12Selection* sel = st->sides[s].selections[0];
        if (sel == NULL || st->sides[s].selections[1] != NULL) return; // (none yet, or a tag battle)
    }
    if (!sOrderSelect) {
        const Fragment12Selection* sel0 = st->sides[0].selections[0];
        const Fragment12Selection* sel1 = st->sides[1].selections[0];
        s32 count[2];
        PortEnh_CardModelsFree();
        sReady = 0;
        sOrderSelect = 1;
        sViewer = (sel0->controller >= 0 && sel1->controller < 0) ? 0 : (sel0->controller < 0 && sel1->controller >= 0) ? 1 : -1;
        for (s = 0; s < 2; s++) {
            const Fragment12Selection* sel = st->sides[s].selections[0];
            count[s] = 0;
            for (i = 0; i < 6; i++) {
                sOrderRows[s][i] = (u8*)&sel->entries[i];
                if (sOrderRows[s][i][ROW_SPECIES] != 0) count[s] = i + 1;
            }
            InitSideOf(s, count[s], sel->count);
        }
        sHasKey = sViewer >= 0 && PortEnh_TmKey(&sKey, -1);
        if (sHasKey) ApplyMemory(!sViewer);
        memset(sTransformedInto, 0, sizeof(sTransformedInto));
        EnhLog("order select: viewer %d, cards %d/%d, picks %d/%d, memory %d, row0 species %u hp %u/%u speed %u", (int)sViewer,
               sSides[0].count, sSides[1].count, sel0->count, sel1->count, (int)sHasKey, sOrderRows[0][0][ROW_SPECIES],
               Half(sOrderRows[0][0] + ROW_HP), Half(sOrderRows[0][0] + ROW_MAX_HP), Half(sOrderRows[0][0] + ROW_SPEED));
    }
    // the viewer's picks (order[] holds the picked entries; the COM's are not shown, so its cards stay Unknown)
    for (s = 0; s < 2; s++) {
        const Fragment12Selection* sel = st->sides[s].selections[0];
        u8 picked = 0;
        if (s != sViewer) continue;
        for (i = 0; i < 6; i++) {
            if (sel->order[i] >= 0 && sel->order[i] < sSides[s].count) picked |= (u8)(1 << sel->order[i]);
        }
        for (i = 0; i < sSides[s].count; i++) { // (take-backs first)
            if (!(picked & (1 << i))) hu_side_unpick(&sSides[s], i);
        }
        for (i = 0; i < sSides[s].count; i++) {
            if (picked & (1 << i)) hu_side_pick(&sSides[s], i);
        }
    }
    for (s = 0; s < 2; s++) {
        hu_side_tick(&sSides[s]);
        for (i = 0; i < sSides[s].count; i++) PortEnh_CardModelsLoad(s, i, Row(s, i));
    }
    PortEnh_CardModelsDraw(sSides, NULL);
    Publish();
}

void Port_EnhOrderSelectEnd(void) {
    if (!sOrderSelect) return;
    PortEnh_CardModelsFree();
    sOrderSelect = 0;
    sViewer = -1;
}
