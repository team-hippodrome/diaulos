// Battle rules: where they hold, and how a battle ends.
#include "rule_answers.h"
#include "fragments/battle_engine/fragment79.h"
#include "6AA80.h"

#define MODE_FAMILY_ACADEMY 0x400
#define MODE_FAMILY_MOBILE 0x700
#define EFFECT_SELF_DESTRUCT 7

// The Academy teaches this game's own rules, and a battle that Mobile Stadium records is played back with them.
void PortRule_BattleBegins(void) {
    s32 family = D_8009DF70 != NULL ? D_8009DF70->unk_00 & 0xFF00 : 0;
    s32 played_back = ((u8*)sBattleContext)[0x9C2] == 2 || sBattleDemoMode[0] != 0; // a record, the title's demo

    Port_Rules_KeepOwn(played_back || family == MODE_FAMILY_ACADEMY || family == MODE_FAMILY_MOBILE);
    Port_Rules_Log();
}

void PortRule_BattleEnds(void) {
    Port_Rules_KeepOwn(0);
}

s32 PortRule_ExploderLoses(s32 effect) {
    return effect == EFFECT_SELF_DESTRUCT && !RULE_IS(END_BOTH_LAST_FAINT, DRAW);
}
