// Battle rules: damage and what comes with it.
#include "rule_answers.h"
#include "items.h"
#include "types.h"
#include "641E0.h"
#include "fragments/battle_engine/fragment79.h"

#define BASE_SPEED 3
#define SCOPE_LENS_CHANCE 30
#define STATUS_BURN 0x10
#define SANDSTORM_BLOWS 3
#define DITTO 132

extern u8 sBattleAttackerSide, sBattleDefenderSide, sBattleCritFlag; // the user, the target, whether the hit is critical

// Whether an item that boosts `type` in this game does so.
s32 PortRule_ItemBoosts(s32 item, s32 type) {
    if (type != DRAGON) return 1;
    if (RULE_IS(ITEMS_DRAGON_BOOST, DRAGON_SCALE)) return item != DRAGON_FANG;
    if (RULE_IS(ITEMS_DRAGON_BOOST, DRAGON_FANG)) return item == DRAGON_FANG;
    return 1;
}

s32 PortRule_ItemBoost(s32 own) {
    return RULE_IS(ITEMS_TYPE_BOOST, TWENTY) ? 20 : own;
}

// Transform changes the species in battle, not the one in the party.
s32 PortRule_MetalPowderGuards(s32 species, s32 transformed, s32 side) {
    if (transformed && RULE_IS(ITEMS_METAL_POWDER, ALWAYS)) species = sBattleActivePartyMons[side]->species;
    return species == DITTO;
}

s32 PortRule_RecoilTaken(s32 opponents_left) {
    return opponents_left > 0 || RULE_IS(RECOIL_WINNING_HIT, TAKEN);
}

// high: 1 for a move such as Slash, 2 for a Lucky Punch or a Stick. item: Scope Lens.
u8 PortRule_CriticalChance(u8 own, u8 species, s32 focus, s32 high, s32 item) {
    static const u8 kStages[] = { 11, 32, 128, 255 }; // 1/24, 1/8, 1/2, always (the roll is below 256)
    static const u8 kEarlierStages[] = { 16, 32, 64, 85, 128 }; // 1/16, 1/8, 1/4, 1/3, 1/2
    const s32 stage = (focus ? 2 : 0) + high + (item ? 1 : 0);
    s32 chance;

    if (RULE_IS(DAMAGE_CRITICAL_CHANCE, LOW)) return kStages[stage > 3 ? 3 : stage];
    if (RULE_IS(DAMAGE_CRITICAL_CHANCE, SIXTEENTH)) return kEarlierStages[stage > 4 ? 4 : stage];
    if (!RULE_IS(DAMAGE_CRITICAL_CHANCE, SPEED)) return own;
    chance = Pokemon_GetBaseStat(species, BASE_SPEED) * 4 >> (5 - (focus ? 3 : 0) - (high ? 2 : 0));
    if (chance > 255) chance = 255;
    if (item) chance += SCOPE_LENS_CHANCE;
    return chance > 255 ? 255 : chance;
}

u32 PortRule_CriticalDamage(u32 damage) {
    if (RULE_IS(DAMAGE_CRITICAL_DAMAGE, LEVEL)) return damage;
    damage = RULE_IS(DAMAGE_CRITICAL_DAMAGE, HALF_MORE) ? damage * 3 / 2 : damage * 2;
    return damage >= 65536 ? 65535 : damage;
}

s32 PortRule_CriticalLevel(s32 level, s32 critical) {
    return critical && RULE_IS(DAMAGE_CRITICAL_DAMAGE, LEVEL) ? level * 2 : level;
}

s32 PortRule_CriticalIgnoresAll(void) {
    return RULE_IS(DAMAGE_CRITICAL_STAGES, ALL);
}

// Each stat on its own: the stages that would make the hit weaker are left out, and the screens with them.
void PortRule_CriticalStats(s32 stat, u16* attack, u16* defense) {
    unk_D_84195208* user = (unk_D_84195208*)sBattleActiveMons[sBattleAttackerSide];
    unk_D_84195208* target = (unk_D_84195208*)sBattleActiveMons[sBattleDefenderSide];
    const u16* own = &user->unk_32;
    const u16* others = &target->unk_32;

    if (sBattleCritFlag != 1 || !RULE_IS(DAMAGE_CRITICAL_STAGES, HARMFUL)) return;
    *attack = own[stat + 5];
    if (sBattleActiveMons[sBattleAttackerSide]->statStages[stat] < 7) {
        *attack = own[stat];
        if (stat == 0 && (sBattleActivePartyMons[sBattleAttackerSide]->statusCondition & STATUS_BURN)) *attack >>= 1;
    }
    *defense = others[stat + 1 + (sBattleActiveMons[sBattleDefenderSide]->statStages[stat + 1] > 7 ? 0 : 5)];
}

s32 PortRule_ExplosionHalvesDefense(void) {
    return !RULE_IS(DAMAGE_EXPLOSION, FULL_DEFENSE);
}

s32 PortRule_SandGuards(s32 defense, s32 weather, u8 type1, u8 type2) {
    if (weather != SANDSTORM_BLOWS || (type1 != ROCK && type2 != ROCK)) return defense;
    return RULE_IS(DAMAGE_SAND_GUARD, ROCK_TYPES) ? defense * 3 / 2 : defense;
}

s32 PortRule_AccuracyAt(s32 own, s32 accuracy, s32 index) {
    static const u16 kPercent[13] = { 25, 28, 33, 40, 50, 66, 100, 150, 200, 250, 300, 350, 400 };
    if (!RULE_IS(ACCURACY_STAGES, QUARTER_TO_QUADRUPLE)) return own;
    return accuracy * kPercent[index] / 100;
}

s32 PortRule_SureMovesMiss(void) {
    return RULE_IS(ACCURACY_SURE_MOVES, MISS_1_IN_256);
}
