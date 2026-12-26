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
    const u8 *p = sBattleAnimScriptCursor + offset;
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

// One entry per script command: handler and command length in bytes.

void BattleAnimScript_CmdEnd(void) {
    sBattleAnimScriptCursor = NULL;
}

void BattleAnimScript_CmdClearAnchorMode(void) {
    sBattleAnimSingleAnchorMode = 0;
    sBattleAnimScriptCursor += 4;
}

void BattleAnimScript_CmdNop(void) {
    sBattleAnimScriptCursor += 4;
}

void BattleAnimScript_CmdEndBlock(void) {
    sBattleAnimScriptEmitter = NULL;
    sBattleAnimSingleAnchorMode = 0;
    sBattleAnimScriptCursor += 4;
}

void BattleAnimScript_CmdCallFunc(void) {
    // PORT: the function and its arguments are N64 words of the script (was a call through the script's word)
    ((void (*)(s32, s32))Lift_ResolveCode(Port_ScriptWord(4)))(Port_ScriptWord(8), Port_ScriptWord(0xC));
    sBattleAnimScriptCursor += 0x10;
}

// Script command handler: steps the script pointer sBattleAnimScriptCursor past this command, then
// skips whole commands (length from the command's sBattleAnimScriptCmdTable entry) until it reaches
// command 3 or the command 10 whose zero-based occurrence number equals sBattleAnimScriptBranchIndex.
void BattleAnimScript_CmdSwitchBranch(void) {
    s32 index;
    u8 cmd;

    index = 0;
    sBattleAnimScriptCursor += 4;
    while (TRUE) {
        cmd = *sBattleAnimScriptCursor;
        if (cmd == 10) {
            if (index == sBattleAnimScriptBranchIndex) {
                break;
            }
            index++;
        } else if (cmd == 3) {
            break;
        }
        sBattleAnimScriptCursor += sBattleAnimScriptCmdTable[cmd].size; // PORT: typed (was the word at cmd * 8 + 4)
    }
}

void BattleAnimScript_CmdBranchCase(void) {
    sBattleAnimScriptCursor += 4;
}


void BattleAnimScript_CmdBreakBranch(void) {
    u8 cmd;

    sBattleAnimScriptCursor += 4;
    while (TRUE) {
        cmd = *sBattleAnimScriptCursor;
        if (cmd == 3) {
            break;
        }
        if (cmd == 0) {
            break;
        }
        sBattleAnimScriptCursor += sBattleAnimScriptCmdTable[cmd].size; // PORT: typed (was the word at cmd * 8 + 4)
    }
}
extern s16 sBattleAnimScriptMoveId;
extern ScriptCommand sBattleAnimScriptCmdTable[];
extern u8 *sActiveSnapshotPtr;
extern s32 BattleActor_GetSideIndex(ActivePokemon *);
extern s32 Pokemon_IsShinyDvs(s32);
// PORT: Util_ConvertAddrToVirtAddr is declared in memmap.h
extern BattleEffectSpawn *ParticleEmitter_Create(void); // PORT: game/src/fragments/battle_engine/fragment79_375530.c
void BattleAnimScript_CmdSpawnModel(void) {
    BattleEffectEmitter *source;

    // PORT: the descriptor lifted as BattleEffectEmitter (was the N64 word resolved by Util_ConvertAddrToVirtAddr and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectEmitter);
    sBattleAnimScriptEmitter = ParticleEmitter_Create();
    if (sBattleAnimScriptEmitter == NULL) {
        sBattleAnimScriptCursor = NULL;
    } else {
        sBattleAnimScriptEmitter->source = source;
        sBattleAnimScriptEmitter->delay = source->delay;
        sBattleAnimScriptEmitter->period = source->period;
        sBattleAnimScriptEmitter->repeat = source->repeat;
        sBattleAnimScriptEmitter->kind = 0;
        sBattleAnimScriptEmitter->moveId = sBattleAnimScriptMoveId;
    }
    sBattleAnimScriptCursor += 8;
}

void BattleAnimScript_CmdSpawnBillboard(void) {
    BattleEffectEmitter *source;

    // PORT: the descriptor lifted as BattleEffectEmitter (was the N64 word resolved by Util_ConvertAddrToVirtAddr and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectEmitter);
    sBattleAnimScriptEmitter = ParticleEmitter_Create();
    if (sBattleAnimScriptEmitter == NULL) {
        sBattleAnimScriptCursor = NULL;
    } else {
        sBattleAnimScriptEmitter->source = source;
        sBattleAnimScriptEmitter->delay = source->delay;
        sBattleAnimScriptEmitter->period = source->period;
        sBattleAnimScriptEmitter->repeat = source->repeat;
        sBattleAnimScriptEmitter->kind = 1;
        sBattleAnimScriptEmitter->moveId = sBattleAnimScriptMoveId;
    }
    sBattleAnimScriptCursor += 8;
}

void BattleAnimScript_CmdSpawnOrtho(void) {
    BattleEffectEmitter *source;

    // PORT: the descriptor lifted as BattleEffectEmitter (was the N64 word resolved by Util_ConvertAddrToVirtAddr and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectEmitter);
    sBattleAnimScriptEmitter = ParticleEmitter_Create();
    if (sBattleAnimScriptEmitter == NULL) {
        sBattleAnimScriptCursor = NULL;
    } else {
        sBattleAnimScriptEmitter->source = source;
        sBattleAnimScriptEmitter->delay = source->delay;
        sBattleAnimScriptEmitter->period = source->period;
        sBattleAnimScriptEmitter->repeat = source->repeat;
        sBattleAnimScriptEmitter->kind = 7;
    }
    sBattleAnimScriptCursor += 8;
}

void BattleAnimScript_CmdSpawnBackdropBlend(void) {
    BattleEffectColorCue *source;

    // PORT: the descriptor lifted as BattleEffectColorCue (was the N64 word resolved by Util_ConvertAddrToVirtAddr and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectColorCue);
    sBattleAnimScriptEmitter = ParticleEmitter_Create();
    if (sBattleAnimScriptEmitter == NULL) {
        sBattleAnimScriptCursor = NULL;
    } else {
        sBattleAnimScriptEmitter->source = source;
        sBattleAnimScriptEmitter->delay = source->delay;
        sBattleAnimScriptEmitter->period = 0;
        sBattleAnimScriptEmitter->repeat = 1;
        sBattleAnimScriptEmitter->kind = 2;
    }
    sBattleAnimScriptCursor += 8;
}

void BattleAnimScript_CmdSpawnCameraOverlay(void) {
    BattleEffectColorCue *source;

    // PORT: the descriptor lifted as BattleEffectColorCue (was the N64 word resolved by Util_ConvertAddrToVirtAddr and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectColorCue);
    sBattleAnimScriptEmitter = ParticleEmitter_Create();
    if (sBattleAnimScriptEmitter == NULL) {
        sBattleAnimScriptCursor = NULL;
    } else {
        sBattleAnimScriptEmitter->source = source;
        sBattleAnimScriptEmitter->delay = source->delay;
        sBattleAnimScriptEmitter->period = 0;
        sBattleAnimScriptEmitter->repeat = 1;
        sBattleAnimScriptEmitter->kind = 4;
    }
    sBattleAnimScriptCursor += 8;
}

void BattleAnimScript_CmdSpawnScreenQuad(void) {
    BattleEffectColorCue *source;

    // PORT: the descriptor lifted as BattleEffectColorCue (was the N64 word resolved by Util_ConvertAddrToVirtAddr and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectColorCue);
    sBattleAnimScriptEmitter = ParticleEmitter_Create();
    if (sBattleAnimScriptEmitter == NULL) {
        sBattleAnimScriptCursor = NULL;
    } else {
        sBattleAnimScriptEmitter->source = source;
        sBattleAnimScriptEmitter->delay = source->delay;
        sBattleAnimScriptEmitter->period = 0;
        sBattleAnimScriptEmitter->repeat = 1;
        sBattleAnimScriptEmitter->kind = 8;
    }
    sBattleAnimScriptCursor += 8;
}

void BattleAnimScript_CmdSpawnModelTint(void) {
    BattleEffectTint *source;

    // PORT: the descriptor lifted as BattleEffectTint (was the N64 word resolved by Util_ConvertAddrToVirtAddr and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectTint);
    sBattleAnimScriptEmitter = ParticleEmitter_Create();
    if (sBattleAnimScriptEmitter == NULL) {
        sBattleAnimScriptCursor = NULL;
    } else {
        sBattleAnimScriptEmitter->source = source;
        sBattleAnimScriptEmitter->delay = source->delay;
        sBattleAnimScriptEmitter->period = 0;
        sBattleAnimScriptEmitter->repeat = 1;
        sBattleAnimScriptEmitter->kind = 5;
    }
    sBattleAnimScriptCursor += 8;
}

void BattleAnimScript_CmdSpawnStageLightTint(void) {
    BattleEffectLayerCue *source;

    // PORT: the descriptor lifted as BattleEffectLayerCue (was the N64 word resolved by Util_ConvertAddrToVirtAddr and read raw)
    source = PORT_LIFT_AS(Port_ScriptWord(4), BattleEffectLayerCue);
    sBattleAnimScriptEmitter = ParticleEmitter_Create();
    if (sBattleAnimScriptEmitter == NULL) {
        sBattleAnimScriptCursor = NULL;
    } else {
        sBattleAnimScriptEmitter->source = source;
        sBattleAnimScriptEmitter->delay = source->delay;
        sBattleAnimScriptEmitter->period = 0;
        sBattleAnimScriptEmitter->repeat = 1;
        sBattleAnimScriptEmitter->kind = 6;
    }
    sBattleAnimScriptCursor += 8;
}

void BattleAnimScript_SelectShinyBranch(void) {
    s32 index;

    index = BattleActor_GetSideIndex(sBattleAnimCurrentOwner);
    if (Port_BattleShiny(index, Pokemon_IsShinyDvs(*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x14))) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
        sBattleAnimScriptBranchIndex = 1;
    } else {
        sBattleAnimScriptBranchIndex = 0;
    }
}

void BattleAnimScript_CmdSelectVariant(void) {
    s32 index;

    switch (sBattleAnimScriptMoveId) {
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
            sBattleAnimScriptBranchIndex = 0;
            switch (sBattleAnimCurrentOwner->displayObject.modelId) {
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
                    sBattleAnimScriptBranchIndex = 1;
                    break;
            }
            break;
        case 217:
            if (sActiveSnapshotPtr[9] & 0x40) { sBattleAnimScriptBranchIndex = 1; } else { sBattleAnimScriptBranchIndex = 0; }
            break;
        case 168:
            if (sActiveSnapshotPtr[9] & 0x20) { sBattleAnimScriptBranchIndex = 1; } else { sBattleAnimScriptBranchIndex = 0; }
            break;
        case 173:
            index = BattleActor_GetSideIndex(sBattleAnimSecondaryOwner);
            if ((*(u16 *)((u8 *)sActiveSnapshotPtr + (index << 4) + 0x10) & 7) == 0) {
                sBattleAnimScriptBranchIndex = 0;
            } else if ((sActiveSnapshotPtr[9] & 7) == 1) {
                sBattleAnimScriptBranchIndex = 1;
            } else {
                sBattleAnimScriptBranchIndex = 2;
            }
            break;
        case 274:
        case 290:
        case 292:
        case 298:
        case 299:
            BattleAnimScript_SelectShinyBranch();
            break;
    }
    sBattleAnimScriptCursor += 4;
}

void BattleAnimScript_CmdSetSingleAnchorMode(void) {
    sBattleAnimSingleAnchorMode = 1;
    sBattleAnimScriptCursor += 4;
}

void BattleAnimScript_Run(u16 arg0, u16 arg1) {
    u8 *script;

    // PORT: the script table holds N64 addresses; the script is read in its raw form (see Port_ScriptWord)
    sBattleAnimScriptCursor = sBattleAnimScriptTable[arg0] != 0 ? (u8 *)Lift_Resolve(sBattleAnimScriptTable[arg0]) : NULL;
    sBattleAnimScriptMoveId = arg1;
    script = sBattleAnimScriptCursor;
    if (script != NULL) {
        do {
            sBattleAnimScriptCmdTable[*script].callback();
            script = sBattleAnimScriptCursor;
        } while (script != NULL);
    }
}
s32 sBattleAnimScriptBranchIndex = 0;
s16 sBattleAnimScriptMoveId = 0;
// Defining the table in this file also makes as1 treat BattleAnimScript_CmdSelectVariant's entry as an
// address-taken label, which retail's delay-slot fill in its outer switch needs.
ScriptCommand sBattleAnimScriptCmdTable[] = {
    { BattleAnimScript_CmdEnd, 4 },
    { BattleAnimScript_CmdClearAnchorMode, 4 },
    { BattleAnimScript_CmdNop, 4 },
    { BattleAnimScript_CmdEndBlock, 4 },
    { BattleAnimScript_CmdSpawnModel, 8 },
    { BattleAnimScript_CmdSpawnBackdropBlend, 8 },
    { BattleAnimScript_CmdSpawnCameraOverlay, 8 },
    { BattleAnimScript_CmdSpawnModelTint, 8 },
    { BattleAnimScript_CmdSpawnBillboard, 8 },
    { BattleAnimScript_CmdSwitchBranch, 4 },
    { BattleAnimScript_CmdBranchCase, 4 },
    { BattleAnimScript_CmdBreakBranch, 4 },
    { BattleAnimScript_CmdCallFunc, 16 },
    { BattleAnimScript_CmdSpawnStageLightTint, 8 },
    { BattleAnimScript_CmdSpawnOrtho, 8 },
    { BattleAnimScript_CmdSpawnScreenQuad, 8 },
    { BattleAnimScript_CmdSelectVariant, 4 },
    { BattleAnimScript_CmdSetSingleAnchorMode, 4 },
    { NULL, 0 },
};
