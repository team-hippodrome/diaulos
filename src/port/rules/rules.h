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
    const char* category;
    const char* title;
    const char* question;
    int firstOption, optionCount;
};

std::span<const RuleSet> RuleSets(); // the first is this game's own
std::span<const Rule> Rules();
std::span<const RuleOption> RuleOptions(int rule);
int RuleOptionOf(int rule, int ruleSet); // the option a rule set has

void ChooseRuleSet(int ruleSet);
int ChosenRuleSet(); // -1: Custom, the player's own mix

// Custom. The mix is kept while a rule set is chosen (gRules.Custom); the first one starts as the chosen rule set.
void ChooseCustomRules();
int ChosenOption(int rule);
void ChooseOption(int rule, int option);
void SetAllRules(int ruleSet); // of the mix

// The Fairy type is a switch of its own beside the rule sets: an option of pokemon.fairy in place of the chosen set's
// (gRules.Fairy; bike's decision). Custom has the rule in its mix instead.
int FairyRule(); // pokemon.fairy
int FairyChartRule(); // damage.fairy_chart
int ChosenFairy(); // -1: the rule set's own
void ChooseFairy(int option);

// The choice as one line of text: a rule set, or "custom", a rule set and the rules that differ from it ("custom crystal
// sleep.length=one_to_three"; "custom" can be left out).
// The setting holds this. PORT_RULES overrides it (and is then not saved).
std::string RulesText();

} // namespace Port
