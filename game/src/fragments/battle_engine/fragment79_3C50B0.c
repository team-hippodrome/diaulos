#include "global.h"
#include "fragment79.h"
#include "rules/port_rules.h" // PORT: the battle rules (src/port/rules)
#include "638E0.h"
#include "615D0.h"


extern void BattleStats_ApplyStageMultiplier(u8 *, u16, u8);
void BattleMoveState_RefreshSelectedStats(u8 side) {
    u8 *stat_base;
    u8 selected_record;

    selected_record = sBattleTeams[side][10];
    stat_base = (u8 *)((MoveStatSide *)sComTrackedMoveMemory + side) + selected_record * sizeof(MoveStatRecord);
    BattleStats_ApplyStageMultiplier((u8 *)&((MoveStatSide *)sComTrackedMoveMemory + side)->attack, *(u16 *)(stat_base + 32), sBattleActiveMons[side][30]);
    BattleStats_ApplyStageMultiplier((u8 *)&((MoveStatSide *)sComTrackedMoveMemory + side)->defense, *(u16 *)(stat_base + 34), sBattleActiveMons[side][31]);
    BattleStats_ApplyStageMultiplier((u8 *)&((MoveStatSide *)sComTrackedMoveMemory + side)->speed, *(u16 *)(stat_base + 36), sBattleActiveMons[side][32]);
    BattleStats_ApplyStageMultiplier((u8 *)&((MoveStatSide *)sComTrackedMoveMemory + side)->special_attack, *(u16 *)(stat_base + 38), sBattleActiveMons[side][33]);
    BattleStats_ApplyStageMultiplier((u8 *)&((MoveStatSide *)sComTrackedMoveMemory + side)->special_defense, *(u16 *)(stat_base + 40), sBattleActiveMons[side][34]);
    stat_base = (u8 *)((MoveStatSide *)sComTrackedMoveMemory + side);
    if (sBattleActivePartyMons[side][36] & 0x40) {
        *(u16 *)(stat_base + 12) >>= PortRule_ParalysisShift(2); // PORT: rule: Speed under paralysis
    }
    if (sBattleActivePartyMons[side][36] & 0x10) {
        *(u16 *)(stat_base + 8) >>= 1;
    }
    ((MoveStatSide *)sComTrackedMoveMemory)[side].records[sBattleTeams[side][10]].unk_0B = sBattleActivePartyMons[side][1];
    ((MoveStatSide *)sComTrackedMoveMemory)[1 - side].records[sBattleTeams[1 - side][10]].unk_0B = sBattleActivePartyMons[1 - side][1];
}

void BattleCom_RefreshAllTrackedStats(void) {
    BattleMoveState_RefreshSelectedStats(0);
    BattleMoveState_RefreshSelectedStats(1);
}

void BattleMoveState_CopySelectedMoves(u8 side) {
    u8 *base;
    u8 *current;
    u8 *selected;
    s32 i;

    base = sComTrackedMoveMemory + side * 0x132;
    current = base + 2;
    selected = base;
    selected += sBattleTeams[side][0xA] * 0x18;
    selected += 0x12;
    for (i = 0; i < 4; i++) {
        current[i + 1] = selected[i + 1];
    }
}

void BattleMoveState_RecordMoveAgainstSlot(u8 side, u8 selected, u8 opposing, u8 move) {
    if (Move_GetPower(move) != 0) {
        switch (Move_GetEffect(move)) {
            case 3:
            case 7:
            case 8:
            case 26:
            case 38:
            case 89:
            case 144:
            case 148:
            case 154:
                break;
            default:
                D_8419EE17[side * 306 + selected * 24 + opposing] = move;
                break;
        }
    }
}

extern void BattleCom_SetMonTrackedFlag(u8, u8, u8);
void BattleMoveState_ApplySelectedMoveEffects(u8 side, u8 move) {
    u8 effect;
    u8 other;
    u8 selected;
    u8 opposing;

    effect = Move_GetEffect(move);
    other = 1 - side;
    selected = sBattleTeams[side][0xA];
    opposing = sBattleTeams[other][0xA];
    switch (effect) {
        case 0x59:
            BattleCom_SetMonTrackedFlag(side, selected, 0x4);
            break;
        case 0x90:
            BattleCom_SetMonTrackedFlag(side, selected, 0x8);
            break;
        case 0x62:
            BattleCom_SetMonTrackedFlag(side, selected, 0x10);
            break;
    }
    BattleMoveState_RecordMoveAgainstSlot(side, selected, opposing, move);
}

void BattleMoveState_UpdateMoveSlot(u8 side, u8 slot) {
    u8 selected;
    u8 move;

    selected = sBattleTeams[side][10];
    if (slot < 4) {
        move = sBattleActiveMons[side][(u32)slot + 5];
        ((MoveStatSide *)sComTrackedMoveMemory)[side].records[selected].moves[(u32)slot] = move;
        ((MoveStatSide *)sComTrackedMoveMemory)[side].moves[(u32)slot] = move;
        BattleMoveState_ApplySelectedMoveEffects(side, move);
    }
}

u8 BattleCom_GetRecordedMatchupMove(u8 arg0, u8 arg1, u8 arg2) {
    return D_8419EE17[arg0 * 0x132 + arg1 * 0x18 + arg2];
}

extern s32 func_800630C0(u8);
u8 BattleMoveState_FindStrongestMove(u8 side, u8 category) {
    u8 active_side;
    u16 best_power;
    u8 best_move;
    s32 slot;
    u8 move;

    active_side = BattleCom_GetDecidingSide();
    best_move = 0;
    best_power = 1;
    for (slot = 0; slot < 4; slot++) {
        if (active_side == side) {
            move = sBattleActiveMons[active_side][slot + 5];
        } else {
            move = ((MoveStatSide *)sComTrackedMoveMemory)[side].moves[slot];
        }
        if (move != 0xFF) {
            switch (category) {
                case 0:
                    if (func_800630C0(move) && best_power < Move_GetPower(move)) {
                        best_power = Move_GetPower(move);
                        best_move = move;
                    }
                    break;
                case 1:
                    if (!func_800630C0(move) && best_power < Move_GetPower(move)) {
                        best_power = Move_GetPower(move);
                        best_move = move;
                    }
                    break;
            }
        }
    }
    return best_move;
}

extern u8 *BattleCom_GetTrainerProfile(u8);



void BattleCom_InitTrackedMonRecord(u8 arg0, u8 arg1) {
    MoveStatRecord *record;
    u8 *context;
    s32 i;
    u8 *party;
    context = BattleCom_GetTrainerProfile(1 - arg0);
    party = sBattleTeams[arg0] + arg1 * 88 + 24;
    if (party[0] == 202) {
        record = &((MoveStatSide *)sComTrackedMoveMemory)[arg0].records[arg1];
        for (i = 0; i < 4; i++) {
            record->moves[i] = party[i + 2];
        }
        record->flags |= 0x1E;
    } else if (*(u32 *)context & 0x8000) {
        record = &((MoveStatSide *)sComTrackedMoveMemory)[arg0].records[arg1];
        for (i = 0; i < 4; i++) {
            record->moves[i] = (i == 0 ? (record->flags |= 2, party[i + 2]) : party[i + 2]);
        }
    } else {
        record = &((MoveStatSide *)sComTrackedMoveMemory)[arg0].records[arg1];
        i = 0;
        do {
            record->moves[i] = 255;
            i++;
        } while (i < 4);
    }
    for (i = 0; i < 6; i++) {
        record->unk_05[i] = 0;
    }
    record->unk_0B = party[1] ? 255 : 0;
    record->unk_0C[0] = 70;
    record->attack = Pokemon_CalculateStat(1, party[0], ((0U - context[4]) << 8) + 0xFF00, party[29], *(u16 *)(party + 22));
    record->defense = Pokemon_CalculateStat(2, party[0], ((0U - context[4]) << 8) + 0xFF00, party[29], *(u16 *)(party + 22));
    record->speed = *(u16 *)(party + 46);
    record->special_attack = Pokemon_CalculateStat(4, party[0], ((0U - context[4]) << 8) + 0xFF00, party[29], *(u16 *)(party + 22));
    record->special_defense = Pokemon_CalculateStat(5, party[0], ((0U - context[4]) << 8) + 0xFF00, party[29], *(u16 *)(party + 22));
}

void BattleMoveState_RefreshSelectedMoves(u8 side) {
    u8 *base;
    u8 *current;
    u8 *selected;
    s32 i;

    base = sComTrackedMoveMemory + side * 0x132;
    current = base + 2;
    selected = base;
    selected += sBattleTeams[side][0xA] * 0x18;
    selected += 0x12;
    for (i = 0; i < 4; i++) {
        current[i + 1] = selected[i + 1];
    }
}

void BattleMoveState_CopyPartyStatToRecord(u8 side, u8 slot, u8 stat) {
    u8 *party;

    party = sBattleTeams[side] + slot * 88 + 24;
    switch (stat) {
        case 0:
            ((MoveStatSide *)sComTrackedMoveMemory)[side].records[slot].attack = *(u16 *)(party + 42);
            break;
        case 1:
            ((MoveStatSide *)sComTrackedMoveMemory)[side].records[slot].defense = *(u16 *)(party + 44);
            break;
        case 2:
            ((MoveStatSide *)sComTrackedMoveMemory)[side].records[slot].speed = *(u16 *)(party + 46);
            break;
        case 3:
            ((MoveStatSide *)sComTrackedMoveMemory)[side].records[slot].special_attack = *(u16 *)(party + 48);
            break;
        case 4:
            ((MoveStatSide *)sComTrackedMoveMemory)[side].records[slot].special_defense = *(u16 *)(party + 50);
            break;
    }
}

void BattleCom_InitSideTrackedMemory(u8 arg0) {
    s32 i;
    D_8419EE01[arg0 * 0x132] = 1;
    i = 0;
    while (i < sBattleTeams[arg0][7]) {
        BattleCom_InitTrackedMonRecord(arg0, i);
        i++;
    }
    BattleMoveState_RefreshSelectedMoves(arg0);
}

void BattleCom_InitAllTrackedMemory(void) {
    s32 i;
    i = 0;
    while (i != 2) {
        BattleCom_InitSideTrackedMemory(i);
        i += 1;
    }
}

u8 *BattleCom_GetTrackedMemoryArray(void) {
    return sComTrackedMoveMemory;
}

u8 *BattleCom_GetSideTrackedMemory(u8 arg0) {
    return sComTrackedMoveMemory + arg0 * 0x132;
}

u8 *BattleCom_GetMonTrackedRecord(u8 arg0, u8 arg1) {
    return sComTrackedMoveMemory + arg0 * 0x132 + arg1 * 0x18 + 0x12;
}

u8 *BattleCom_GetActiveTrackedMoves(u8 arg0) {
    return sComTrackedMoveMemory + arg0 * 0x132 + 2;
}

s32 BattleCom_HasMonTrackedFlag(u8 arg0, u8 arg1, u8 arg2) {
    return (D_8419EE12[arg0 * 0x132 + arg1 * 0x18] & arg2) != 0;
}

void BattleCom_SetMonTrackedFlag(u8 arg0, u8 arg1, u8 arg2) {
    sComTrackedMoveMemory[arg0 * 0x132 + arg1 * 0x18 + 0x12] |= arg2;
}

void BattleCom_ClearMonTrackedFlag(u8 arg0, u8 arg1, u8 arg2) {
    sComTrackedMoveMemory[arg0 * 0x132 + arg1 * 0x18 + 0x12] &= ~arg2;
}

void BattleCom_SetSideTrackedFlag(u8 arg0, u8 arg1) {
    sComTrackedMoveMemory[arg0 * 0x132] |= arg1;
}

s32 BattleCom_HasSideTrackedFlag(u8 arg0, u8 arg1) {
    return (sComTrackedMoveMemory[arg0 * 0x132] & arg1) != 0;
}

void BattleCom_ClearSideTrackedFlag(u8 arg0, u8 arg1) {
    sComTrackedMoveMemory[arg0 * 0x132] &= ~arg1;
}

s32 BattleCom_PassDebugNameStub(void *arg0, s32 arg1) { // PORT: callers pass pointers
    return (s32)(intptr_t)arg0;
}

void func_8415680C(void) {
}

void func_84156814(void) {}
