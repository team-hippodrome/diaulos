#include "global.h"
#include "enhancements/hue_choice.h" // PORT: LZ's shiny choice in battle
#include "fragment79.h"
#include "641E0.h"
#include "3E40.h"

// PORT: the scripts stay in their raw N64 form (big-endian words; Lift_Resolve leaves unnamed data as bytes). A command
// is a word whose top byte is its number, followed by argument words. These read the words of the command being run.
void *Lift_Resolve(u32 addr);     // PORT: src/port/data_lift.c
void *Lift_ResolveCode(u32 addr); // PORT: src/port/data_lift.c
static u32 Port_ScriptWord(s32 offset) {
    const u8 *p = D_84190170 + offset;
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

// One entry per script command: handler and command length in bytes.

void func_84107CE0(void) {
    D_84190170 = NULL;
}

void func_84107CEC(void) {
    D_84190178 = 0;
    D_84190170 += 4;
}

void func_84107D0C(void) {
    D_84190170 += 4;
}

void func_84107D24(void) {
    D_84190174 = NULL;
    D_84190178 = 0;
    D_84190170 += 4;
}

void func_84107D4C(void) {
    // PORT: the function and its arguments are N64 words of the script (was a call through the script's word)
    ((void (*)(s32, s32))Lift_ResolveCode(Port_ScriptWord(4)))(Port_ScriptWord(8), Port_ScriptWord(0xC));
    D_84190170 += 0x10;
}

// Script command handler: steps the script pointer D_84190170 past this command, then
// skips whole commands (length from the command's D_8416A218 entry) until it reaches
// command 3 or the command 10 whose zero-based occurrence number equals D_8416A210.
void func_84107D90(void) {
    s32 index;
    u8 cmd;

    index = 0;
    D_84190170 += 4;
    while (TRUE) {
        cmd = *D_84190170;
        if (cmd == 10) {
            if (index == D_8416A210) {
                break;
            }
            index++;
        } else if (cmd == 3) {
            break;
        }
        D_84190170 += D_8416A218[cmd].size; // PORT: typed (was the word at cmd * 8 + 4)
    }
}

void func_84107E08(void) {
    D_84190170 += 4;
}


void func_84107E20(void) {
    u8 cmd;

    D_84190170 += 4;
    while (TRUE) {
        cmd = *D_84190170;
        if (cmd == 3) {
            break;
        }
        if (cmd == 0) {
            break;
        }
        D_84190170 += D_8416A218[cmd].size; // PORT: typed (was the word at cmd * 8 + 4)
    }
}
extern s16 D_8416A214;
extern ScriptCommand D_8416A218[];
extern u8 *D_84193DD0;
extern s32 func_8411E1F8(ActivePokemon *);
extern s32 func_8006456C(s32);
// PORT: func_80003240 is declared in memmap.h
extern BattleEffectSpawn *func_84105DD0(void); // PORT: game/src/fragments/battle_engine/fragment79_375530.c
void func_84107E70(void) {
    BattleEffectEmitter *source;

    // PORT: the descriptor lifted as BattleEffectEmitter (was the N64 word resolved by func_80003240 and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectEmitter);
    D_84190174 = func_84105DD0();
    if (D_84190174 == NULL) {
        D_84190170 = NULL;
    } else {
        D_84190174->source = source;
        D_84190174->delay = source->delay;
        D_84190174->period = source->period;
        D_84190174->repeat = source->repeat;
        D_84190174->kind = 0;
        D_84190174->moveId = D_8416A214;
    }
    D_84190170 += 8;
}

void func_84107F18(void) {
    BattleEffectEmitter *source;

    // PORT: the descriptor lifted as BattleEffectEmitter (was the N64 word resolved by func_80003240 and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectEmitter);
    D_84190174 = func_84105DD0();
    if (D_84190174 == NULL) {
        D_84190170 = NULL;
    } else {
        D_84190174->source = source;
        D_84190174->delay = source->delay;
        D_84190174->period = source->period;
        D_84190174->repeat = source->repeat;
        D_84190174->kind = 1;
        D_84190174->moveId = D_8416A214;
    }
    D_84190170 += 8;
}

void func_84107FC4(void) {
    BattleEffectEmitter *source;

    // PORT: the descriptor lifted as BattleEffectEmitter (was the N64 word resolved by func_80003240 and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectEmitter);
    D_84190174 = func_84105DD0();
    if (D_84190174 == NULL) {
        D_84190170 = NULL;
    } else {
        D_84190174->source = source;
        D_84190174->delay = source->delay;
        D_84190174->period = source->period;
        D_84190174->repeat = source->repeat;
        D_84190174->kind = 7;
    }
    D_84190170 += 8;
}

void func_84108060(void) {
    BattleEffectColorCue *source;

    // PORT: the descriptor lifted as BattleEffectColorCue (was the N64 word resolved by func_80003240 and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectColorCue);
    D_84190174 = func_84105DD0();
    if (D_84190174 == NULL) {
        D_84190170 = NULL;
    } else {
        D_84190174->source = source;
        D_84190174->delay = source->delay;
        D_84190174->period = 0;
        D_84190174->repeat = 1;
        D_84190174->kind = 2;
    }
    D_84190170 += 8;
}

void func_841080F8(void) {
    BattleEffectColorCue *source;

    // PORT: the descriptor lifted as BattleEffectColorCue (was the N64 word resolved by func_80003240 and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectColorCue);
    D_84190174 = func_84105DD0();
    if (D_84190174 == NULL) {
        D_84190170 = NULL;
    } else {
        D_84190174->source = source;
        D_84190174->delay = source->delay;
        D_84190174->period = 0;
        D_84190174->repeat = 1;
        D_84190174->kind = 4;
    }
    D_84190170 += 8;
}

void func_84108190(void) {
    BattleEffectColorCue *source;

    // PORT: the descriptor lifted as BattleEffectColorCue (was the N64 word resolved by func_80003240 and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectColorCue);
    D_84190174 = func_84105DD0();
    if (D_84190174 == NULL) {
        D_84190170 = NULL;
    } else {
        D_84190174->source = source;
        D_84190174->delay = source->delay;
        D_84190174->period = 0;
        D_84190174->repeat = 1;
        D_84190174->kind = 8;
    }
    D_84190170 += 8;
}

void func_84108228(void) {
    BattleEffectTint *source;

    // PORT: the descriptor lifted as BattleEffectTint (was the N64 word resolved by func_80003240 and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectTint);
    D_84190174 = func_84105DD0();
    if (D_84190174 == NULL) {
        D_84190170 = NULL;
    } else {
        D_84190174->source = source;
        D_84190174->delay = source->delay;
        D_84190174->period = 0;
        D_84190174->repeat = 1;
        D_84190174->kind = 5;
    }
    D_84190170 += 8;
}

void func_841082C0(void) {
    BattleEffectLayerCue *source;

    // PORT: the descriptor lifted as BattleEffectLayerCue (was the N64 word resolved by func_80003240 and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectLayerCue);
    D_84190174 = func_84105DD0();
    if (D_84190174 == NULL) {
        D_84190170 = NULL;
    } else {
        D_84190174->source = source;
        D_84190174->delay = source->delay;
        D_84190174->period = 0;
        D_84190174->repeat = 1;
        D_84190174->kind = 6;
    }
    D_84190170 += 8;
}

void func_84108358(void) {
    s32 index;

    index = func_8411E1F8(D_84190194);
    if (Port_BattleShiny(index, func_8006456C(*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x14))) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
        D_8416A210 = 1;
    } else {
        D_8416A210 = 0;
    }
}

void func_841083B0(void) {
    s32 index;

    switch (D_8416A214) {
        case 10:
        case 15:
        case 22:
        case 154:
        case 163:
        case 206:
        case 210:
        case 211:
        case 231:
        case 232:
            D_8416A210 = 0;
            switch (D_84190194->displayObject.modelId) {
                case 0x23:
                case 0x34:
                case 0x42:
                case 0x47:
                case 0x69:
                case 0x7B:
                case 0x86:
                case 0xB0:
                case 0xB5:
                case 0xBE:
                case 0xCD:
                case 0xD1:
                case 0xD4:
                case 0xD9:
                case 0xF8:
                case 0xFA:
                    D_8416A210 = 1;
                    break;
            }
            break;
        case 217:
            if (D_84193DD0[9] & 0x40) { D_8416A210 = 1; } else { D_8416A210 = 0; }
            break;
        case 168:
            if (D_84193DD0[9] & 0x20) { D_8416A210 = 1; } else { D_8416A210 = 0; }
            break;
        case 173:
            index = func_8411E1F8(D_84190198);
            if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x10) & 7) == 0) {
                D_8416A210 = 0;
            } else if ((D_84193DD0[9] & 7) == 1) {
                D_8416A210 = 1;
            } else {
                D_8416A210 = 2;
            }
            break;
        case 274:
        case 290:
        case 292:
        case 298:
        case 299:
            func_84108358();
            break;
    }
    D_84190170 += 4;
}

void func_84108630(void) {
    D_84190178 = 1;
    D_84190170 += 4;
}

void func_84108654(u16 arg0, u16 arg1) {
    u8 *script;

    // PORT: the script table holds N64 addresses; the script is read in its raw form (see Port_ScriptWord)
    D_84190170 = D_84182154[arg0] != 0 ? (u8 *)Lift_Resolve(D_84182154[arg0]) : NULL;
    D_8416A214 = arg1;
    script = D_84190170;
    if (script != NULL) {
        do {
            {
                extern int Port_MoveShow_Wants(void); extern int Port_MoveShow_Delay(void); extern unsigned Port_MoveShow_Tint(void);
                u8 c = *script; s32 makes = (c >= 4 && c <= 8) || (c >= 13 && c <= 15);
                if (makes && !Port_MoveShow_Wants()) { D_84190170 += D_8416A218[c].size; script = D_84190170; continue; }
                D_8416A218[c].callback();
                if (makes && D_84190174 != NULL) { D_84190174->portTint = Port_MoveShow_Tint(); D_84190174->delay += Port_MoveShow_Delay(); }
            }
            script = D_84190170;
        } while (script != NULL);
    }
}
s32 D_8416A210 = 0;
s16 D_8416A214 = 0;
// Defining the table in this file also makes as1 treat func_841083B0's entry as an
// address-taken label, which retail's delay-slot fill in its outer switch needs.
ScriptCommand D_8416A218[] = {
    { func_84107CE0, 4 },
    { func_84107CEC, 4 },
    { func_84107D0C, 4 },
    { func_84107D24, 4 },
    { func_84107E70, 8 },
    { func_84108060, 8 },
    { func_841080F8, 8 },
    { func_84108228, 8 },
    { func_84107F18, 8 },
    { func_84107D90, 4 },
    { func_84107E08, 4 },
    { func_84107E20, 4 },
    { func_84107D4C, 16 },
    { func_841082C0, 8 },
    { func_84107FC4, 8 },
    { func_84108190, 8 },
    { func_841083B0, 4 },
    { func_84108630, 4 },
    { NULL, 0 },
};
