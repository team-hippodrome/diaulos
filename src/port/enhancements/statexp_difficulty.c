// Stat Exp difficulty (hippodrome-utils docs/specs/STATEXP_DIFFICULTY.md). Compiled with the game code. Four launcher
// settings (enhancements.h: a Minimum and a Maximum for rental Pokémon, the same for the opponents') hold each Pokémon's
// five stat experience words in a range; its stats are then worked out again with the game's own formula
// (Pokemon_CalculateStat), so the battle uses them from the first send-out on.
//
// When: Battle_InitState (fragment79), once both teams' party rows are in the battle block and before the leads'
// battle state is copied from them. The rows are the battle's own copy, never the N64 save or a Game Boy cartridge,
// so nothing outside the battle changes. Running it again on the same rows (a resumed battle) changes nothing.
//
// Whose: the COM's side (team byte 0x49A, its AI level, not 0) takes the Opponent bounds. A human side takes the
// Rental bounds on its rental Pokémon only (party row flag 0x1E bit 2, set by the rental list, func_8130785C; the
// Challenge Cup's random teams are rentals too). Pokémon from a Game Boy cartridge are the player's own and keep
// theirs. Not in Free Battle (the spec), nor in the title's demo battle.
//
// The range each row was held in is kept for the speed estimates (battle_cards.c, memory_screen.c).
#include <stdio.h>

#include "global.h"
#include "variables.h"
#include "6AA80.h"
#include "fragments/battle_engine/fragment79.h"

#include "enhancements/enhancements.h"

#include <hippodrome/statexp_difficulty.h>
#include <hippodrome/stats.h>

extern u32 Pokemon_CalculateStat(s32 stat, s32 species, u16 stat_exp, u16 level, u16 dvs); // game/src/615D0.c

#define TEAM_COUNT 7         // party count
#define TEAM_ROWS 0x18       // 12 party rows of 0x58 (native order)
#define TEAM_COM_LEVEL 0x49A // 0 for a human trainer
#define ROW_SIZE 0x58
#define ROW_SPECIES 0x00
#define ROW_STAT_EXP 0x0C // u16 HP, Attack, Defense, Speed, Special
#define ROW_DVS 0x16
#define ROW_LEVEL 0x1D
#define ROW_FLAGS 0x1E // bit 2: from the rental table
#define ROW_HP 0x26
#define ROW_MAX_HP 0x28
#define ROW_STATS 0x2A // u16 Attack, Defense, Speed, Sp. Atk, Sp. Def
#define ROW_FLAG_RENTAL 0x04

#define MODE_FAMILY_FREE_BATTLE 0x200
#define MODE_FAMILY_CUP 0x000
#define CUP_CHALLENGE 2

#define U16_AT(p, off) (*(u16*)((p) + (off)))

static u16 sRange[2][12][2]; // [side][row]: the stat exp range the row was held in (0..65535 when not held)

int Port_Enh_StatExpRange(int side, int row, unsigned short* se_min, unsigned short* se_max) {
    if (side < 0 || side > 1 || row < 0 || row >= 12) {
        *se_min = 0;
        *se_max = HU_STAT_EXP_MAX;
        return 0;
    }
    *se_min = sRange[side][row][0];
    *se_max = sRange[side][row][1];
    return *se_min != 0 || *se_max != HU_STAT_EXP_MAX;
}

static s32 IsFreeBattle(void) {
    return D_8009DF70 != NULL && (D_8009DF70->unk_00 & 0xFF00) == MODE_FAMILY_FREE_BATTLE;
}

void Port_Enh_StatExpOpponentRange(unsigned short* se_min, unsigned short* se_max) {
    hu_se_bounds b;
    *se_min = 0;
    *se_max = HU_STAT_EXP_MAX;
    if (IsFreeBattle()) return;
    Port_Enh_StatExpBounds(HU_SE_OPPONENT, &b);
    hu_se_bounds_se_range(&b, HU_SE_OPPONENT, se_min, se_max);
}

static void ResetRanges(void) {
    s32 s, r;
    for (s = 0; s < 2; s++) {
        for (r = 0; r < 12; r++) {
            sRange[s][r][0] = 0;
            sRange[s][r][1] = HU_STAT_EXP_MAX;
        }
    }
}

// The rows are the battle's own: the Challenge Cup's random team is all rentals (its rows carry no rental flag).
static s32 IsChallengeCup(void) {
    const unk_D_8009DF70* ctx = D_8009DF70;
    return ctx != NULL && (ctx->unk_00 & 0xFF00) == MODE_FAMILY_CUP && (ctx->unk_00 & 0xFF) == CUP_CHALLENGE;
}

// Clamps one party row's stat exp and works its stats out again. HP keeps the damage already taken.
static void ApplyRow(u8* row, const hu_se_bounds* bounds, hu_se_side who, s32 side, s32 index) {
    uint16_t se[HU_SE_STAT_COUNT];
    u16 old_max, new_max, hp;
    s32 i;

    for (i = 0; i < HU_SE_STAT_COUNT; i++) se[i] = U16_AT(row, ROW_STAT_EXP + i * 2);
    hu_se_bounds_apply(bounds, who, se);
    for (i = 0; i < HU_SE_STAT_COUNT; i++) U16_AT(row, ROW_STAT_EXP + i * 2) = se[i];
    hu_se_bounds_se_range(bounds, who, &sRange[side][index][0], &sRange[side][index][1]);

    old_max = U16_AT(row, ROW_MAX_HP);
    new_max = (u16)Pokemon_CalculateStat(0, row[ROW_SPECIES], se[0], row[ROW_LEVEL], U16_AT(row, ROW_DVS));
    // Attack, Defense, Speed from their own words; Sp. Atk and Sp. Def both from Special (as Pokemon_FromPresetRecord does)
    for (i = 0; i < 5; i++) {
        U16_AT(row, ROW_STATS + i * 2) = (u16)Pokemon_CalculateStat(
            i + 1, row[ROW_SPECIES], se[i < 3 ? i + 1 : 4], row[ROW_LEVEL], U16_AT(row, ROW_DVS));
    }
    U16_AT(row, ROW_MAX_HP) = new_max;
    hp = U16_AT(row, ROW_HP);
    if (hp != 0) {
        s32 v = (s32)hp + (s32)new_max - (s32)old_max;
        U16_AT(row, ROW_HP) = (u16)(v < 1 ? 1 : v > new_max ? new_max : v);
    }
    if (Port_Enh_Log()) {
        fprintf(stderr,
                "[enh] statexp: side %d row %d species %d L%d %s se %u/%u/%u/%u/%u HP %u Atk %u Def %u Spe %u SpA %u "
                "SpD %u\n",
                (int)side, (int)index, row[ROW_SPECIES], row[ROW_LEVEL], who == HU_SE_RENTAL ? "rental" : "opponent",
                se[0], se[1], se[2], se[3], se[4], new_max, U16_AT(row, ROW_STATS), U16_AT(row, ROW_STATS + 2),
                U16_AT(row, ROW_STATS + 4), U16_AT(row, ROW_STATS + 6), U16_AT(row, ROW_STATS + 8));
    }
}

// Battle_InitState: both teams' party rows are in the battle block (sBattleTeams[side]).
void Port_Enh_StatExpBattleStart(u8* const teams[2]) {
    hu_se_bounds bounds[2]; // [hu_se_side]
    s32 challenge;
    s32 s, r;

    ResetRanges();
    if (sBattleContext == NULL || ((u8*)sBattleContext)[0x9C2] == 2) return; // the title's demo battle
    if (IsFreeBattle()) return;
    Port_Enh_StatExpBounds(HU_SE_OPPONENT, &bounds[HU_SE_OPPONENT]);
    Port_Enh_StatExpBounds(HU_SE_RENTAL, &bounds[HU_SE_RENTAL]);
    if (!hu_se_bounds_active(&bounds[HU_SE_OPPONENT]) && !hu_se_bounds_active(&bounds[HU_SE_RENTAL])) return;
    challenge = IsChallengeCup();

    for (s = 0; s < 2; s++) {
        u8* team = teams[s];
        s32 count;
        hu_se_side who;
        if (team == NULL) continue;
        who = team[TEAM_COM_LEVEL] != 0 ? HU_SE_OPPONENT : HU_SE_RENTAL;
        if (!hu_se_bounds_active(&bounds[who])) continue;
        count = team[TEAM_COUNT];
        if (count > 12) count = 12;
        for (r = 0; r < count; r++) {
            u8* row = team + TEAM_ROWS + r * ROW_SIZE;
            if (row[ROW_SPECIES] == 0 || row[ROW_SPECIES] > 251) continue;
            if (who == HU_SE_RENTAL && !challenge && !(row[ROW_FLAGS] & ROW_FLAG_RENTAL)) continue; // the player's own
            ApplyRow(row, &bounds[who], who, s, r);
        }
    }
}
