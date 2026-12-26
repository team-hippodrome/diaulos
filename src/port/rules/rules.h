// The battle rules as a setting (gRules.Choice): the player's rule set, and any single rules changed from it. For the
// launcher and rules.cpp; the battle engine's side is port_rules.h. The tables come from rules.json
// (tools/gen_rules.py). Stadion's design.
#pragma once

#include <cstdint>
#include <span>
#include <string>

namespace Port {

struct RuleSet {
    const char* id;
    const char* name;
    const char* about;
};

struct RuleOption {
    const char* id;
    uint32_t ruleSets; // the rule sets that have it, a bit each
    const char* label;
    const char* detail;
    bool In(int ruleSet) const { return (ruleSets >> ruleSet & 1) != 0; }
};

struct Rule {
    const char* id;
    const char* title;
    int firstOption, optionCount;
};

std::span<const RuleSet> RuleSets(); // the first is this game's own
std::span<const Rule> Rules();
std::span<const RuleOption> RuleOptions(int rule);
int RuleOptionOf(int rule, int ruleSet); // the option a rule set has

void ChooseRuleSet(int ruleSet);
int ChosenRuleSet(); // the rule set all rules match, or -1: a mix

// The choice as one line of text: a rule set, then the rules that differ from it ("crystal sleep.length=one_to_three").
// The setting holds this. PORT_RULES overrides it (and is then not saved).
std::string RulesText();

} // namespace Port
