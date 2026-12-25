// Battle rules: damage and what comes with it.
#include "rule_answers.h"
#include "items.h"
#include "types.h"

// Whether an item that boosts `type` in this game does so.
s32 PortRule_ItemBoosts(s32 item, s32 type) {
    return !(type == DRAGON && item == DRAGON_FANG && RULE_IS(ITEMS_DRAGON_BOOST, DRAGON_SCALE));
}

s32 PortRule_RecoilTaken(s32 opponents_left) {
    return opponents_left > 0 || RULE_IS(RECOIL_WINNING_HIT, TAKEN);
}
