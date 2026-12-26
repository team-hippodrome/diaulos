// The battle rules' setting and the answers of the running battle (rules.h, port_rules.h).
#include "rules.h"
#include "port_rules.h"
#include "../generated/rule_ids.h"

#include <libultraship/libultraship.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

namespace Port {

namespace {

#include "../generated/rule_table.inc"

constexpr int kOwnRuleSet = 0;
constexpr const char* kSetting = "gRules.Choice";

using Answers = std::array<uint8_t, RULE_COUNT>; // by rule, the option's index

Answers AnswersOf(int ruleSet) {
    Answers a;
    for (int r = 0; r < RULE_COUNT; r++) a[r] = (uint8_t)RuleOptionOf(r, ruleSet);
    return a;
}

struct Choice {
    int base = kOwnRuleSet; // what it is written down as a change of
    Answers answers = AnswersOf(kOwnRuleSet);
};

// Skips what this version does not know; false: not even the rule set.
bool Parse(const std::string& text, Choice& out) {
    std::istringstream words(text);
    std::string word;
    out.base = -1;
    words >> word;
    for (int s = 0; s < (int)std::size(kRuleSets); s++) {
        if (word == kRuleSets[s].id) out.base = s;
    }
    if (out.base < 0) return false;
    out.answers = AnswersOf(out.base);
    while (words >> word) {
        for (int r = 0; r < RULE_COUNT; r++) {
            const auto options = RuleOptions(r);
            for (int o = 0; o < (int)options.size(); o++) {
                if (word == std::string(kRules[r].id) + "=" + options[o].id) out.answers[r] = (uint8_t)o;
            }
        }
    }
    return true;
}

Choice& Current() {
    static Choice choice = [] {
        Choice c;
        const char* env = getenv("PORT_RULES");
        const std::string text = env != nullptr ? env : CVarGetString(kSetting, "");
        if (!text.empty() && !Parse(text, c)) {
            fprintf(stderr, "[rules] not a choice of rules: %s\n", text.c_str());
            c = Choice();
        }
        return c;
    }();
    return choice;
}

bool sOwnRules = false; // the running battle keeps this game's own rules

} // namespace

std::span<const RuleSet> RuleSets() {
    return kRuleSets;
}
std::span<const Rule> Rules() {
    return kRules;
}
std::span<const RuleOption> RuleOptions(int rule) {
    return std::span(kRuleOptions).subspan(kRules[rule].firstOption, kRules[rule].optionCount);
}

int RuleOptionOf(int rule, int ruleSet) {
    const auto options = RuleOptions(rule);
    for (int o = 0; o < (int)options.size(); o++) {
        if (options[o].In(ruleSet)) return o;
    }
    return 0; // (gen_rules.py makes sure that there is one)
}

void ChooseRuleSet(int ruleSet) {
    Current() = { ruleSet, AnswersOf(ruleSet) };
    if (getenv("PORT_RULES") != nullptr) return;
    CVarSetString(kSetting, RulesText().c_str());
    CVarSave();
}

int ChosenRuleSet() {
    for (int s = 0; s < (int)std::size(kRuleSets); s++) {
        if (Current().answers == AnswersOf(s)) return s;
    }
    return -1;
}

std::string RulesText() {
    const Choice& c = Current();
    const Answers base = AnswersOf(c.base);
    std::string text = kRuleSets[c.base].id;
    for (int r = 0; r < RULE_COUNT; r++) {
        if (c.answers[r] != base[r]) text += std::string(" ") + kRules[r].id + "=" + RuleOptions(r)[c.answers[r]].id;
    }
    return text;
}

} // namespace Port

extern "C" void Port_Rules_KeepOwn(int keep) {
    Port::sOwnRules = keep != 0;
}

extern "C" int Port_RuleAnswer(int rule) {
    return Port::sOwnRules ? Port::RuleOptionOf(rule, Port::kOwnRuleSet) : Port::Current().answers[rule];
}

extern "C" void Port_Rules_Log(void) {
    if (Port::ChosenRuleSet() == Port::kOwnRuleSet) return;
    fprintf(stderr, "[rules] this battle: %s\n",
            Port::sOwnRules ? Port::kRuleSets[Port::kOwnRuleSet].id : Port::RulesText().c_str());
}
