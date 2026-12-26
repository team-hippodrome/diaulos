#include "global.h"
#include "71E10.h"
#include "728D0.h"
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: ResourceManager_LoadImage is declared in port_types.h



s32 Rules_AllowsDuplicateSpecies(BattleRules *arg0) { return arg0 ? ((arg0->unk_40 << 1) >> 31) : 0; } // PORT: typed

s32 Rules_AllowsDuplicateItems(BattleRules *arg0) { return arg0 ? ((arg0->unk_40 << 2) >> 31) : 0; } // PORT: typed

s32 Rules_IsChallengeCup(BattleRules *arg0) {
    s16 value = arg0->unk_34; // PORT: typed

    return value > 0 && value < 5;
}

extern s32 BitArray_Test(u8 *, s32); // PORT: the bit array is a pointer

s32 func_8007126C(BattleRules *arg0, s32 arg1, s32 arg2) { // PORT: arg0 is the rules record
    if (Port_Gags_IsMissingno(arg1 + 1)) { // PORT: the Missingno Rental: the rules' list of species has no bit for it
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

s32 func_8007131C(R *arg0){s32 result=0; s32 count=0; s32 i,j,k; R *p=arg0; while(count<6){if(p->pad[0]==0||(p->pad[0]>=0xFC&&!Port_Gags_IsMissingno(p->pad[0])/* PORT */))break;result+=p->value;count++;p++;} for(i=0;i<count;i++)for(j=i+1;j<count;j++)for(k=j+1;k<count;k++){s32 v=arg0[i].value+arg0[j].value+arg0[k].value;if(result>=v)result=v;}return result;}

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
BattleRules *BattleRules_GetPreset(s32 arg0) { if (arg0 < 0 || arg0 >= 14) return NULL; return D_8009F828[arg0]; }

void *func_800718E4(BattleRules *arg0) { return ResourceManager_LoadImage(arg0 != NULL ? arg0->unk_3A : 8); } // PORT: typed

s16 func_80071914(BattleRules *arg0) { // PORT: typed
    return arg0 ? arg0->unk_3C : -1;
}
