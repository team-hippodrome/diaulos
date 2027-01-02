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
constexpr const char* kCustomSetting = "gRules.Custom";
constexpr const char* kFairySetting = "gRules.Fairy"; // an option's name; none: the rule set's own

using Answers = std::array<uint8_t, RULE_COUNT>; // by rule, the option's index

Answers AnswersOf(int ruleSet) {
    Answers a;
    for (int r = 0; r < RULE_COUNT; r++) a[r] = (uint8_t)RuleOptionOf(r, ruleSet);
    return a;
}

struct Choice {
    bool custom = false;
    int base = kOwnRuleSet; // what it is written down as a change of
    Answers answers = AnswersOf(kOwnRuleSet);
};

// Skips what this version does not know; false: not even the rule set.
bool Parse(const std::string& text, Choice& out) {
    std::istringstream words(text);
    std::string word;
    out.base = -1;
    words >> word;
    const bool custom = word == "custom";
    if (custom) words >> word;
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
    out.custom = custom || out.answers != AnswersOf(out.base);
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

// PORT_RULES says all of it by itself.
int& Fairy() {
    static int fairy = [] {
        const std::string text = getenv("PORT_RULES") == nullptr ? CVarGetString(kFairySetting, "") : "";
        const auto options = RuleOptions(RULE_POKEMON_FAIRY);
        for (int o = 0; o < (int)options.size(); o++) {
            if (text == options[o].id) return o;
        }
        return -1;
    }();
    return fairy;
}

int Answer(int rule) {
    if (rule == RULE_POKEMON_FAIRY && !Current().custom && Fairy() >= 0) return Fairy();
    return Current().answers[rule];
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

static void Save() {
    if (getenv("PORT_RULES") != nullptr) return;
    const std::string text = RulesText();
    CVarSetString(kSetting, text.c_str());
    if (Current().custom) CVarSetString(kCustomSetting, text.c_str());
    CVarSave();
}

void ChooseRuleSet(int ruleSet) {
    Current() = { false, ruleSet, AnswersOf(ruleSet) };
    Save();
}

int ChosenRuleSet() {
    return Current().custom ? -1 : Current().base;
}

void ChooseCustomRules() {
    Choice& c = Current();
    if (c.custom) return;
    if (Choice kept; Parse(CVarGetString(kCustomSetting, ""), kept)) c = kept;
    c.custom = true;
    Save();
}

int ChosenOption(int rule) {
    return Current().answers[rule];
}

void ChooseOption(int rule, int option) {
    Current().answers[rule] = (uint8_t)option;
    Save();
}

void SetAllRules(int ruleSet) {
    Current() = { true, ruleSet, AnswersOf(ruleSet) };
    Save();
}

int FairyRule() {
    return RULE_POKEMON_FAIRY;
}

int FairyChartRule() {
    return RULE_DAMAGE_FAIRY_CHART;
}

int ChosenFairy() {
    return Fairy();
}

void ChooseFairy(int option) {
    Fairy() = option;
    if (getenv("PORT_RULES") != nullptr) return;
    CVarSetString(kFairySetting, option < 0 ? "" : RuleOptions(RULE_POKEMON_FAIRY)[option].id);
    CVarSave();
}

std::string RulesText() {
    const Choice& c = Current();
    const Answers base = AnswersOf(c.base);
    std::string text = std::string(c.custom ? "custom " : "") + kRuleSets[c.base].id;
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
    return Port::sOwnRules ? Port::RuleOptionOf(rule, Port::kOwnRuleSet) : Port::Answer(rule);
}

extern "C" void Port_Rules_Log(void) {
    const bool fairy = Port::ChosenRuleSet() >= 0 && Port::ChosenFairy() >= 0;
    if (Port::ChosenRuleSet() == Port::kOwnRuleSet && !fairy) return;
    if (Port::sOwnRules) {
        fprintf(stderr, "[rules] this battle: %s\n", Port::kRuleSets[Port::kOwnRuleSet].id);
        return;
    }
    std::string text = Port::RulesText();
    const auto add = [&text](int rule) {
        const std::string name = std::string(" ") + Port::kRules[rule].id + "=";
        if (text.find(name) == std::string::npos) text += name + Port::RuleOptions(rule)[Port::Answer(rule)].id;
    };
    if (fairy) add(RULE_POKEMON_FAIRY);
    // Named even where it is the rule set's own: most sets have no Fairy types, so their name does not tell it.
    if (Port::Answer(RULE_POKEMON_FAIRY) != RULE_POKEMON_FAIRY__NONE) add(RULE_DAMAGE_FAIRY_CHART);
    fprintf(stderr, "[rules] this battle: %s\n", text.c_str());
}
