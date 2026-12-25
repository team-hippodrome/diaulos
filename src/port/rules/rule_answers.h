// For the rule functions (this directory's .c files) only: what the answer to a question is in this battle.
#ifndef PORT_RULE_ANSWERS_H
#define PORT_RULE_ANSWERS_H

#include "global.h"

#include "port_rules.h"
#include "generated/rule_ids.h"

// RULE_IS(SLEEP_LENGTH, ONE_TO_SIX): whether the option "one_to_six" of the rule sleep.length is on
#define RULE_IS(rule, option) (Port_RuleAnswer(RULE_##rule) == RULE_##rule##__##option)

s32 Rules_ModeFollowsThem(void); // battle.c: whether the mode on the screen is one whose battles follow the player's rules

#endif
