#include "global.h"
#include "71E10.h"
#include "728D0.h"
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)
#include "mod_rentals.h" // PORT

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: ResourceManager_LoadImage is declared in port_types.h

/* Returns bit 30 of rules arg0's flag word (+0x40), or 0 for NULL. When it is 0 the team checks (event battle team
 * validation, team entry) reject a team that holds the same species twice. */


s32 Rules_AllowsDuplicateSpecies(BattleRules *arg0) { return arg0 ? ((arg0->unk_40 << 1) >> 31) : 0; } // PORT: typed

/* Returns bit 29 of rules arg0's flag word (+0x40), or 0 for NULL. When it is 0 the team checks (event battle team
 * validation, team entry) reject two Pokemon holding the same item. */
s32 Rules_AllowsDuplicateItems(BattleRules *arg0) { return arg0 ? ((arg0->unk_40 << 2) >> 31) : 0; } // PORT: typed

/* Returns 1 when rules arg0's id (+0x34) is 1-4: the four rule sets of the Stadium cup with four classes and no level
 * limits (BattleSetup_GetRulesForRoom gives them to cup 2's rooms 1-4), the Challenge Cup with its rental Pokemon. The
 * mobile stadium team swap copies the rental part for them. */
s32 Rules_IsChallengeCup(BattleRules *arg0) {
    s16 value = arg0->unk_34; // PORT: typed

    return value > 0 && value < 5;
}

extern s32 BitArray_Test(u8 *, s32); // PORT: the bit array is a pointer

/*
 * Returns 0 when arg1 >= 0xFB. When arg0 is nonzero, returns 1 only if arg2 lies between the struct's unk_36 and unk_37 bytes and
 * BitArray_Test accepts arg1 for the table at unk_14. When arg0 is 0, returns 1.
 * Called by func_800712DC (same file), func_8130456C (//@src/fragments/team_entry/fragment14_FAD40.c) and
 * func_81307600 (//@src/fragments/team_entry/fragment14_FF070.c).
 */
s32 func_8007126C(BattleRules *arg0, s32 arg1, s32 arg2) { // PORT: arg0 is the rules record
    // PORT: the Missingno Rental and a cup's Pokémon among the rentals (mod_rentals.h): the rules' list of species has no
    // bit for them
    if (Port_Gags_IsMissingno(arg1 + 1) || Port_ModRentals_Is(arg1 + 1)) {
        return arg0 == NULL || (arg2 >= arg0->minLevel && arg2 <= arg0->maxLevel);
    }
    if (arg1 >= 0xFB) {
        return 0;
    }
    if (arg0 != NULL) {
        return arg2 >= arg0->minLevel &&
               arg2 <= arg0->maxLevel &&
               BitArray_Test(arg0->allowed, arg1) != 0;
    } else {
        return 1;
    }
}

/*
 * Reads the entry's pad[0] byte as a 1-based index; returns 0 when it is zero, otherwise func_8007126C(arg0, index - 1, value).
 * Called by func_800714E8 (same file).
 * Unreachable in US: only caller func_800714E8 (same file) has no static callers.
 */
s32 func_800712DC(BattleRules *arg0, void *arg1) { // PORT: arg0 is the rules record
    u8 value = *(u8 *)arg1;
    s32 result = 0;
    if (value <= 0) goto empty;
    result = func_8007126C(arg0, value - 1, ((R *)arg1)->value);
    goto finish;
empty:
    result = 0;
finish:
    return result;
}

/*
 * Sums the value field of up to six consecutive entries, stopping at an entry whose pad[0] is 0 or at least 0xFC. Returns the sum.
 * Called by func_800714E8 (same file).
 * Unreachable in US: only caller func_800714E8 (same file) has no static callers.
 */
s32 func_8007131C(R *arg0){s32 result=0; s32 count=0; s32 i,j,k; R *p=arg0; while(count<6){if(p->pad[0]==0||(p->pad[0]>=0xFC&&!Port_Gags_IsMissingno(p->pad[0])/* PORT */))break;result+=p->value;count++;p++;} for(i=0;i<count;i++)for(j=i+1;j<count;j++)for(k=j+1;k<count;k++){s32 v=arg0[i].value+arg0[j].value+arg0[k].value;if(result>=v)result=v;}return result;}

/*
 * Validates the roster array against the rules record at arg0 (unk_38 limit, unk_40 flag bits). Counts the entries with
 * pad[0] != 0 and requires each to pass func_800712DC. Compares the level sum (or func_8007131C) with unk_38, and when
 * the flag bits allow, rejects duplicate pad[0] values and duplicate pad[1] items. Returns 0 on the first failed check,
 * otherwise 1. No caller found in code or data statically.
 */
s32 func_800714E8(BattleRules *rules, R *roster) { // PORT: typed rules
    s32 index_or_limit;
    s32 other_index;
    s32 team_count;
    s32 level_sum;

    // Between roster passes, the index temporary carries the chosen level limit.
    level_sum = 0;
    team_count = 0;
    while (team_count < 6) {
        if (roster[team_count].pad[0] == 0) {
            break;
        }
        team_count++;
    }
    if (team_count == 0) {
        return 0;
    }
    if ((rules->unk_40 >> 31) != 0 && team_count < 6) {
        return 0;
    }
    for (index_or_limit = 0; index_or_limit < team_count; index_or_limit++) {
        level_sum += roster[index_or_limit].value;
        if (func_800712DC(rules, &roster[index_or_limit]) == 0) {
            return 0;
        }
    }
    if ((rules->unk_40 >> 31) != 0) {
        index_or_limit = level_sum;
    } else {
        index_or_limit = func_8007131C(roster);
    }
    if (rules->levelSumLimit < index_or_limit) {
        return 0;
    }
    if (((rules->unk_40 << 1) >> 31) == 0) {
        for (index_or_limit = 0; index_or_limit < team_count; index_or_limit++) {
            for (other_index = index_or_limit + 1; other_index < team_count; other_index++) {
                if (roster[index_or_limit].pad[0] == roster[other_index].pad[0]) {
                    return 0;
                }
            }
        }
    }
    if (((rules->unk_40 << 2) >> 31) == 0) {
        for (index_or_limit = 0; index_or_limit < team_count; index_or_limit++) {
            u8 item = roster[index_or_limit].pad[1];
            if (item == 0) {
                continue;
            }
            for (other_index = index_or_limit + 1; other_index < team_count; other_index++) {
                if (roster[other_index].pad[1] == 0) {
                    continue;
                }
                if (item == roster[other_index].pad[1]) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

/* Returns 1 when arg1 is within rules arg0's level-sum limit (+0x38; 155 for the Poke Cup classes), when the limit is
 * 0 or when arg0 is NULL. The event battle team check passes the sum of the three lowest levels of the team. */
s32 Rules_IsLevelSumWithinLimit(BattleRules *arg0, s32 arg1) { // PORT: typed
    u16 temp_v1;

    if ((arg0 == NULL) || (temp_v1 = arg0->levelSumLimit, (temp_v1 == 0))) {
        return 1;
    }
    return (s32) temp_v1 >= arg1;
}

// PORT: D_8009F828 is the rules pointer table: 14 pointers to BattleRules records, lifted as pointers. Index 14 (custom
// rules, which callers take from the context instead) read the next variable, D_8009F860, on the N64; here it is NULL.
extern BattleRules *D_8009F828[14];
/* Returns preset battle rules `arg0` (0..14) from D_8009F828, or NULL. */
BattleRules *BattleRules_GetPreset(s32 arg0) { if (arg0 < 0 || arg0 >= 14) return NULL; return D_8009F828[arg0]; }

/*
 * Returns ResourceManager_LoadImage applied to the unk_3A byte of arg0, or to 8 when arg0 is NULL. No caller found in code or data statically.
 */
void *func_800718E4(BattleRules *arg0) { return ResourceManager_LoadImage(arg0 != NULL ? arg0->unk_3A : 8); } // PORT: typed

/*
 * Returns the s16 unk_3C field of arg0, or -1 when arg0 is NULL.
 * Called by func_8130251C (//@src/fragments/team_entry/fragment14_FA520.c).
 */
s16 func_80071914(BattleRules *arg0) { // PORT: typed
    return arg0 ? arg0->unk_3C : -1;
}
