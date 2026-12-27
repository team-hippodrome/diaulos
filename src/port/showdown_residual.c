// The end of a turn of a battle Showdown's simulator decides (showdown_battle.cpp), shown from its events.
//
// The game's own end of turn (Battle_ProcessEndOfTurnEffects) stops at the first faint for a replacement and goes on with the new
// Pokémon; the simulator runs all of it and asks afterwards. So its events are played here in their order instead,
// with the texts, animations and HP bar changes the game's functions use for each (fragment79_393CA0.c, named below).
#include "global.h"
#include "fragments/battle_engine/fragment79.h"

#include "showdown_battle.h"

extern void BattleSnapshot_BuildUserActionFailHeader(u8 side); // the idle animation its status asks for
extern void BattleText_BindActiveMonNames(u8 side);
extern s32* Move_GetName(u8 move);
extern s32* Item_GetName(u8 item);
extern s32 BattleItem_TryCureMajorStatus(u8 side);  // the berries against a status
extern void BattleItem_TryCureConfusion(u8 side); // Bitter Berry, Miracle Berry
extern void BattleSnapshot_BuildCurrentHeader(u8 side, u8 animation);
extern void BattleSnapshot_AppendCurrentText(u16 text);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8 side, s16 arg1, u16 arg2, u8 arg3, u8 arg4);
extern void BattleDialogue_ArmEvent(u8 side, u8 arg1);
extern void BattleSnapshot_SetCurrentTextMeta(u8 side, s16 arg1);
extern void BattleSnapshot_SetCurrentSideChange(u8 side, s16 arg1, s16 delta, u8 kind);
extern void BattleSnapshot_SetCurrentSideStatus(u8 side, s16 arg1, u16 status);
extern void func_8004C594(s32 slot, s32 number);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern void Battle_ProcessPpRestoringHeldItems(void);

#define TEXT_NAME 0x1A  // text argument slots: a nickname
#define TEXT_NAME2 0x1C
#define TEXT_MOVE 0x1E
#define TEXT_ITEM 0x2A

// The side's HP becomes hp; its bar moves with the record being written
static void SetHp(u8 side, s32 hp) {
    u16* current = &sBattleActivePartyMons[side]->hp;
    s32 delta = hp - *current;
    if (delta != 0) {
        BattleSnapshot_SetCurrentSideChange(side, -1, (s16)delta, 1);
    }
    *current = (u16)hp;
}

static void Say(u8 side, u16 text) {
    BattleSnapshot_SetCurrentTextMeta(side, -1);
    func_8004C54C(TEXT_NAME, sBattleActivePartyMons[side]->nickname);
    func_8004C54C(TEXT_NAME2, sBattleActivePartyMons[side]->nickname);
    BattleSnapshot_AppendCurrentText(text);
}

static void Play(const ShowdownResidual* event) {
    static const u8 kWeatherText[4][2] = { { 0, 0 }, { 0x22, 0x21 }, { 0x3B, 0x3A }, { 0xB1, 0xB0 } };
    static const u8 kWeatherAnimation[4][2] = { { 0, 0 }, { 0x32, 0x35 }, { 0x31, 0x34 }, { 0x30, 0x33 } };
    u8 side = (u8)event->side;
    BattleTeam* team = sBattleTeams[side];
    BattleMonRuntime* state = sBattleActiveMons[side];
    s32 weather;

    switch (event->kind) {
    case SHOWDOWN_RESIDUAL_WEATHER: // Battle_StepWeatherEffects
    case SHOWDOWN_RESIDUAL_WEATHER_END:
        weather = sBattleContext->weather & 3;
        if (weather == 0) {
            Port_ShowdownBattle_Gap("weather the game does not have up");
            return;
        }
        BattleSnapshot_SetCurrentTextMeta(0, -1);
        BattleSnapshot_AppendCurrentText(kWeatherText[weather][event->kind == SHOWDOWN_RESIDUAL_WEATHER_END]);
        BattleSnapshot_BuildCurrentHeader(0, kWeatherAnimation[weather][event->kind == SHOWDOWN_RESIDUAL_WEATHER_END]);
        if (event->kind == SHOWDOWN_RESIDUAL_WEATHER_END) {
            BattleSnapshot_AdvanceWriteSlot(); // (this record still shows the weather)
            sBattleContext->weather = 0;
            return;
        }
        sBattleContext->weatherTurns--;
        break;
    case SHOWDOWN_RESIDUAL_SANDSTORM:
        SetHp(side, event->value);
        Say(side, 0xB3);
        BattleSnapshot_BuildCurrentHeader(side, 0x48);
        break;
    case SHOWDOWN_RESIDUAL_WRAP: // Battle_ApplyTrappingDamage
        BattleText_BindActiveMonNames(side);
        BattleSnapshot_SetCurrentTextMeta(side, -1);
        func_8004C54C(TEXT_MOVE, Move_GetName(state->unk_1C));
        state->unk_1B--;
        SetHp(side, event->value);
        BattleDialogue_ArmEvent(side, 7);
        BattleSnapshot_TryQueueCurrentDialogue(side, -1, 60, 7, 0);
        BattleSnapshot_AppendCurrentText(161);
        BattleSnapshot_BuildCurrentHeader(side, state->unk_1C == 250 ? 80 : state->unk_1C == 83 ? 76 : state->unk_1C == 128 ? 88 : 69);
        break;
    case SHOWDOWN_RESIDUAL_WRAP_END:
        BattleText_BindActiveMonNames(side);
        BattleSnapshot_SetCurrentTextMeta(side, -1);
        func_8004C54C(TEXT_MOVE, Move_GetName(state->unk_1C));
        state->unk_1B = 0;
        BattleSnapshot_AppendCurrentText(162);
        BattleSnapshot_BuildUserActionFailHeader(side);
        break;
    case SHOWDOWN_RESIDUAL_PERISH: // Battle_StepPerishSongCounters
        state->unk_13[4] = (u8)event->value;
        BattleSnapshot_SetCurrentTextMeta(side, -1);
        func_8004C54C(TEXT_NAME, sBattleActivePartyMons[side]->nickname);
        func_8004C594(1, event->value);
        BattleSnapshot_AppendCurrentText(0x28);
        if (event->value == 0) {
            state->subStatus1 &= ~SUBSTATUS1_PERISH_SONG;
            SetHp(side, 0);
        }
        BattleSnapshot_BuildCurrentHeader(side, event->value == 0 ? 0x57 : 0x49);
        break;
    case SHOWDOWN_RESIDUAL_LEFTOVERS: // Battle_ProcessLeftoversHealing
        SetHp(side, event->value);
        func_8004C54C(TEXT_ITEM, Item_GetName(sBattleActivePartyMons[side]->heldItem));
        Say(side, 0x40);
        BattleSnapshot_BuildCurrentHeader(side, 0x4A);
        break;
    case SHOWDOWN_RESIDUAL_HP_BERRY: // Battle_ProcessLowHpHeldItems
        SetHp(side, event->value);
        func_8004C54C(TEXT_ITEM, Item_GetName(sBattleActivePartyMons[side]->heldItem));
        Say(side, 72);
        BattleSnapshot_BuildCurrentHeader(side, 74);
        BattleSnapshot_AdvanceWriteSlot();
        sBattleActivePartyMons[side]->heldItem = 0;
        return;
    case SHOWDOWN_RESIDUAL_PP_BERRY:
        Battle_ProcessPpRestoringHeldItems();
        return;
    case SHOWDOWN_RESIDUAL_THAW: // Battle_RollFreezeThaw
        BattleSnapshot_SetCurrentSideStatus(side, -1, 0);
        Say(side, 0x77);
        BattleSnapshot_BuildCurrentHeader(side, 0x2C);
        BattleSnapshot_AdvanceWriteSlot();
        sBattleActivePartyMons[side]->statusCondition = 0;
        return;
    case SHOWDOWN_RESIDUAL_SAFEGUARD_END: // Battle_StepSafeguardTimers
        team->sideScreens &= ~SIDE_SCREEN_SAFEGUARD;
        Say(side, 0x59);
        BattleSnapshot_BuildUserActionFailHeader(side);
        break;
    case SHOWDOWN_RESIDUAL_LIGHT_SCREEN_END: // Battle_StepScreenTimers
        team->sideScreens &= ~SIDE_SCREEN_LIGHT_SCREEN;
        Say(side, 74);
        BattleSnapshot_BuildUserActionFailHeader(side);
        break;
    case SHOWDOWN_RESIDUAL_REFLECT_END:
        team->sideScreens &= ~SIDE_SCREEN_REFLECT;
        Say(side, 155);
        BattleSnapshot_BuildUserActionFailHeader(side);
        break;
    case SHOWDOWN_RESIDUAL_STATUS_BERRY: // (against the sleep of Rest the game eats it only now)
        if (sBattleActivePartyMons[side]->heldItem != 0) {
            BattleItem_TryCureMajorStatus(side);
        }
        return;
    case SHOWDOWN_RESIDUAL_CONFUSION_BERRY: // (against the confusion a rampage just left)
        state->subStatus3 |= SUBSTATUS3_CONFUSED;
        BattleItem_TryCureConfusion(side);
        return;
    case SHOWDOWN_RESIDUAL_DISABLE_END: // (the game's own comes before the side's next move)
        state->unk_13[2] = state->disabledMove = 0;
        Say(side, 159);
        BattleSnapshot_BuildUserActionFailHeader(side);
        break;
    case SHOWDOWN_RESIDUAL_ENCORE_END: // Battle_StepEncoreTimers
        state->subStatus5 &= ~SUBSTATUS5_ENCORED;
        Say(side, 0x31);
        BattleSnapshot_BuildUserActionFailHeader(side);
        break;
    default:
        return;
    }
    BattleSnapshot_AdvanceWriteSlot();
}

int Port_ShowdownBattle_PlayResidual(void) {
    ShowdownResidual events[32];
    int count, i;

    if (!Port_ShowdownBattle_Active()) {
        return 0;
    }
    count = Port_ShowdownBattle_ResidualEvents(events, 32);
    for (i = 0; i < 2; i++) { // Safeguard, Light Screen, Reflect: a turn less, as Battle_StepSafeguardTimers and Battle_StepScreenTimers count
        BattleTeam* team = sBattleTeams[i];
        if ((team->sideScreens & SIDE_SCREEN_SAFEGUARD) && team->safeguardTurns > 0) team->safeguardTurns--;
        if ((team->sideScreens & SIDE_SCREEN_LIGHT_SCREEN) && team->lightScreenTurns > 0) team->lightScreenTurns--;
        if ((team->sideScreens & SIDE_SCREEN_REFLECT) && team->reflectTurns > 0) team->reflectTurns--;
    }
    for (i = 0; i < count; i++) {
        Play(&events[i]);
    }
    return 1;
}
