// Battle rules: single moves.
#include "rule_answers.h"

s32 PortRule_BellyDrumLowHpStages(void) {
    return RULE_IS(MOVES_BELLY_DRUM_LOW_HP, RAISES_ATTACK_2) ? 2 : 0;
}
