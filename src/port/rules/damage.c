// Battle rules: damage and what comes with it.
#include "rule_answers.h"
#include "items.h"
#include "types.h"
#include "641E0.h"

#define BASE_SPEED 3
#define SCOPE_LENS_CHANCE 30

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

s32 PortRule_RecoilTaken(s32 opponents_left) {
    return opponents_left > 0 || RULE_IS(RECOIL_WINNING_HIT, TAKEN);
}

// high: a move such as Slash, or a Lucky Punch or a Stick. item: Scope Lens.
u8 PortRule_CriticalChance(u8 own, u8 species, s32 focus, s32 high, s32 item) {
    s32 chance;

    if (!RULE_IS(DAMAGE_CRITICAL_CHANCE, SPEED)) return own;
    chance = Pokemon_GetBaseStat(species, BASE_SPEED) * 4 >> (5 - (focus ? 3 : 0) - (high ? 2 : 0));
    if (chance > 255) chance = 255;
    if (item) chance += SCOPE_LENS_CHANCE;
    return chance > 255 ? 255 : chance;
}

s32 PortRule_CriticalDoublesDamage(void) {
    return !RULE_IS(DAMAGE_CRITICAL_DAMAGE, LEVEL);
}

s32 PortRule_CriticalLevel(s32 level, s32 critical) {
    return critical && !PortRule_CriticalDoublesDamage() ? level * 2 : level;
}

s32 PortRule_CriticalIgnoresAll(void) {
    return RULE_IS(DAMAGE_CRITICAL_STAGES, ALL);
}

s32 PortRule_AccuracyAt(s32 own, s32 accuracy, s32 index) {
    static const u16 kPercent[13] = { 25, 28, 33, 40, 50, 66, 100, 150, 200, 250, 300, 350, 400 };
    if (!RULE_IS(ACCURACY_STAGES, QUARTER_TO_QUADRUPLE)) return own;
    return accuracy * kPercent[index] / 100;
}

s32 PortRule_SureMovesMiss(void) {
    return RULE_IS(ACCURACY_SURE_MOVES, MISS_1_IN_256);
}
