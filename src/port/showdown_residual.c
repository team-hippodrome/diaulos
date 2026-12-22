// The end of a turn of a battle Showdown's simulator decides (showdown_battle.cpp), shown from its events.
//
// The game's own end of turn (func_84133440) stops at the first faint for a replacement and goes on with the new
// Pokémon; the simulator runs all of it and asks afterwards. So its events are played here in their order instead,
// with the texts, animations and HP bar changes the game's functions use for each (fragment79_393CA0.c, named below).
#include "global.h"
#include "fragments/battle_engine/fragment79.h"

#include "showdown_battle.h"

extern void func_84124594(u8 side); // the idle animation its status asks for
extern void func_84124E44(u8 side);
extern s32* func_80062CE0(u8 move);
extern s32* func_800635E0(u8 item);
extern s32 func_84125778(u8 side);  // the berries against a status
extern void func_841259D4(u8 side); // Bitter Berry, Miracle Berry
extern void func_84134CBC(u8 side, u8 animation);
extern void func_84135B00(u16 text);
extern s32 func_841360C0(u8 side, s16 arg1, u16 arg2, u8 arg3, u8 arg4);
extern void func_84136218(u8 side, u8 arg1);
extern void func_84136678(u8 side, s16 arg1);
extern void func_84136A9C(u8 side, s16 arg1, s16 delta, u8 kind);
extern void func_84136B9C(u8 side, s16 arg1, u16 status);
extern void func_8004C594(s32 slot, s32 number);
extern void BattleRecord_AdvanceWriteSlot(void);
extern void Battle_ProcessPpRestoringHeldItems(void);

#define TEXT_NAME 0x1A  // text argument slots: a nickname
#define TEXT_NAME2 0x1C
#define TEXT_MOVE 0x1E
#define TEXT_ITEM 0x2A

// The side's HP becomes hp; its bar moves with the record being written
static void SetHp(u8 side, s32 hp) {
    u16* current = (u16*)(D_84195200[side] + 0x26);
    s32 delta = hp - *current;
    if (delta != 0) {
        func_84136A9C(side, -1, (s16)delta, 1);
    }
    *current = (u16)hp;
}

static void Say(u8 side, u16 text) {
    func_84136678(side, -1);
    func_8004C54C(TEXT_NAME, D_84195200[side] + 0x34);
    func_8004C54C(TEXT_NAME2, D_84195200[side] + 0x34);
    func_84135B00(text);
}

static void Play(const ShowdownResidual* event) {
    static const u8 kWeatherText[4][2] = { { 0, 0 }, { 0x22, 0x21 }, { 0x3B, 0x3A }, { 0xB1, 0xB0 } };
    static const u8 kWeatherAnimation[4][2] = { { 0, 0 }, { 0x32, 0x35 }, { 0x31, 0x34 }, { 0x30, 0x33 } };
    u8 side = (u8)event->side;
    u8* battle = (u8*)D_841951F0;
    u8* team = (u8*)D_841951F8[side];
    u8* state = D_84195208[side];
    s32 weather;

    switch (event->kind) {
    case SHOWDOWN_RESIDUAL_WEATHER: // func_841324EC
    case SHOWDOWN_RESIDUAL_WEATHER_END:
        weather = battle[0x9C4] & 3;
        if (weather == 0) {
            Port_ShowdownBattle_Gap("weather the game does not have up");
            return;
        }
        func_84136678(0, -1);
        func_84135B00(kWeatherText[weather][event->kind == SHOWDOWN_RESIDUAL_WEATHER_END]);
        func_84134CBC(0, kWeatherAnimation[weather][event->kind == SHOWDOWN_RESIDUAL_WEATHER_END]);
        if (event->kind == SHOWDOWN_RESIDUAL_WEATHER_END) {
            BattleRecord_AdvanceWriteSlot(); // (this record still shows the weather)
            battle[0x9C4] = 0;
            return;
        }
        battle[0x9C5]--;
        break;
    case SHOWDOWN_RESIDUAL_SANDSTORM:
        SetHp(side, event->value);
        Say(side, 0xB3);
        func_84134CBC(side, 0x48);
        break;
    case SHOWDOWN_RESIDUAL_WRAP: // Battle_ApplyTrappingDamage
        func_84124E44(side);
        func_84136678(side, -1);
        func_8004C54C(TEXT_MOVE, func_80062CE0(state[0x1C]));
        state[0x1B]--;
        SetHp(side, event->value);
        func_84136218(side, 7);
        func_841360C0(side, -1, 60, 7, 0);
        func_84135B00(161);
        func_84134CBC(side, state[0x1C] == 250 ? 80 : state[0x1C] == 83 ? 76 : state[0x1C] == 128 ? 88 : 69);
        break;
    case SHOWDOWN_RESIDUAL_WRAP_END:
        func_84124E44(side);
        func_84136678(side, -1);
        func_8004C54C(TEXT_MOVE, func_80062CE0(state[0x1C]));
        state[0x1B] = 0;
        func_84135B00(162);
        func_84124594(side);
        break;
    case SHOWDOWN_RESIDUAL_PERISH: // func_8413293C
        state[0x17] = (u8)event->value;
        func_84136678(side, -1);
        func_8004C54C(TEXT_NAME, D_84195200[side] + 0x34);
        func_8004C594(1, event->value);
        func_84135B00(0x28);
        if (event->value == 0) {
            state[0xD] &= ~0x10;
            SetHp(side, 0);
        }
        func_84134CBC(side, event->value == 0 ? 0x57 : 0x49);
        break;
    case SHOWDOWN_RESIDUAL_LEFTOVERS: // func_84132A94
        SetHp(side, event->value);
        func_8004C54C(TEXT_ITEM, func_800635E0(D_84195200[side][1]));
        Say(side, 0x40);
        func_84134CBC(side, 0x4A);
        break;
    case SHOWDOWN_RESIDUAL_HP_BERRY: // Battle_ProcessLowHpHeldItems
        SetHp(side, event->value);
        func_8004C54C(TEXT_ITEM, func_800635E0(D_84195200[side][1]));
        Say(side, 72);
        func_84134CBC(side, 74);
        BattleRecord_AdvanceWriteSlot();
        D_84195200[side][1] = 0;
        return;
    case SHOWDOWN_RESIDUAL_PP_BERRY:
        Battle_ProcessPpRestoringHeldItems();
        return;
    case SHOWDOWN_RESIDUAL_THAW: // func_84132D44
        func_84136B9C(side, -1, 0);
        Say(side, 0x77);
        func_84134CBC(side, 0x2C);
        BattleRecord_AdvanceWriteSlot();
        D_84195200[side][0x24] = 0;
        return;
    case SHOWDOWN_RESIDUAL_SAFEGUARD_END: // func_84132E40
        team[0xB] &= ~4;
        Say(side, 0x59);
        func_84124594(side);
        break;
    case SHOWDOWN_RESIDUAL_LIGHT_SCREEN_END: // func_84132F34
        team[0xB] &= ~8;
        Say(side, 74);
        func_84124594(side);
        break;
    case SHOWDOWN_RESIDUAL_REFLECT_END:
        team[0xB] &= ~0x10;
        Say(side, 155);
        func_84124594(side);
        break;
    case SHOWDOWN_RESIDUAL_STATUS_BERRY: // (against the sleep of Rest the game eats it only now)
        if (D_84195200[side][1] != 0) {
            func_84125778(side);
        }
        return;
    case SHOWDOWN_RESIDUAL_CONFUSION_BERRY: // (against the confusion a rampage just left)
        state[0xF] |= 0x80;
        func_841259D4(side);
        return;
    case SHOWDOWN_RESIDUAL_DISABLE_END: // (the game's own comes before the side's next move)
        state[0x15] = state[0x25] = 0;
        Say(side, 159);
        func_84124594(side);
        break;
    case SHOWDOWN_RESIDUAL_ENCORE_END: // func_841331F8
        state[0x11] &= ~0x10;
        Say(side, 0x31);
        func_84124594(side);
        break;
    default:
        return;
    }
    BattleRecord_AdvanceWriteSlot();
}

int Port_ShowdownBattle_PlayResidual(void) {
    ShowdownResidual events[32];
    int count, i;

    if (!Port_ShowdownBattle_Active()) {
        return 0;
    }
    count = Port_ShowdownBattle_ResidualEvents(events, 32);
    for (i = 0; i < 2; i++) { // Safeguard, Light Screen, Reflect: a turn less, as func_84132E40 and func_84132F34 count
        u8* team = (u8*)D_841951F8[i];
        int k;
        for (k = 0; k < 3; k++) {
            if ((team[0xB] & (4 << k)) && team[0xC + k] > 0) {
                team[0xC + k]--;
            }
        }
    }
    for (i = 0; i < count; i++) {
        Play(&events[i]);
    }
    return 1;
}
