// Battle rules: where they hold, and how a battle ends.
#include "rule_answers.h"
#include "fragments/battle_engine/fragment79.h"
#include "6AA80.h"
#include "showdown_battle.h"

#define MODE_FAMILY_ACADEMY 0x400
#define MODE_FAMILY_MOBILE 0x700
#define EFFECT_SELF_DESTRUCT 7

static s32 sLastToFaint = -1; // of those that a move's hit did not knock out

// The Academy teaches this game's own rules, and a battle that Mobile Stadium records is played back with them. A battle
// that Showdown's simulator decides has its rules from there.
static s32 KeepsOwn(void) {
    s32 family = D_8009DF70 != NULL ? D_8009DF70->unk_00 & 0xFF00 : 0;

    return family == MODE_FAMILY_ACADEMY || family == MODE_FAMILY_MOBILE || Port_ShowdownBattle_Decides();
}

// There is a mode from the choice of the party to the end of its last battle. The Pokédex and the PC have none.
s32 Rules_ModeFollowsThem(void) {
    return D_8009DF70 != NULL && !KeepsOwn();
}

void PortRule_BattleBegins(void) {
    s32 played_back = ((u8*)sBattleContext)[0x9C2] == 2 || sBattleDemoMode[0] != 0; // a record, the title's demo

    sLastToFaint = -1;
    Port_Rules_KeepOwn(played_back || KeepsOwn());
    Port_Rules_Log();
}

void PortRule_BattleEnds(void) {
    Port_Rules_KeepOwn(0);
}

void PortRule_LosesHp(s32 side, s32 faints) {
    if (faints) sLastToFaint = side;
}

// A hit knocks its target out before the user faints from recoil, but Self-Destruct and Explosion do so to their user
// first.
s32 PortRule_BothFainted(s32 effect, s32 user) {
    s32 last = sLastToFaint;

    sLastToFaint = -1;
    if (RULE_IS(END_BOTH_LAST_FAINT, DRAW)) return 2;
    if (effect == EFFECT_SELF_DESTRUCT) return 1 - user;
    return RULE_IS(END_BOTH_LAST_FAINT, LAST_ONE_WINS) && last >= 0 ? last : 2;
}

s32 PortRule_HurtsAtEndOfTurn(void) {
    return RULE_IS(STATUS_DAMAGE_TIME, END_OF_TURN);
}

s32 PortRule_FasterSide(void) {
    return sBattleActiveMons[1]->modifiedSpeed > sBattleActiveMons[0]->modifiedSpeed;
}
