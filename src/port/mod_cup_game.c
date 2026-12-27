// Custom cups in the game (mod_cups.h): the Custom Cups menu, which the main menu opens (fragment17), and the driver that
// plays a cup from its rental screen to its last battle. The driver is the Stadium cups' (Game_State08_Stadium, 674D0.c): team
// entry, battle prep, order select, battle, after the battle, parade. The cup's rentals, trainers and texts come in where
// the game asks for its own (mod_cups.cpp), so it has these differences:
// - only the cup's rentals can be entered: no team of the player's has a place in its rules (func_81301648, fragment14);
// - nothing goes to the game's save. "Suspend" is left out of the menu after a loss (func_82605FE4's, fragment20);
// - the simulator decides the battles. If it does something the game cannot show, the program stops as in Battle Debug, and
//   Start in this menu goes on from that turn, with the cup as it stood.
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "main_pool.h"
#include "controller.h"
#include "67F00.h"
#include "6AA80.h"
#include "71E10.h"
#include "229E0.h"

#include "DiaulosPort.h"
#include "enhancements/enhancements.h"
#include "language_rom.h"
#include "mod_cups.h"
#include "showdown_battle.h"
#include "simulator_setup.h"

#define VISIBLE_ROWS 8
#define RENTALS_ONLY 6      // team entry's answer to "Choose from which entry?"
#define PRIME_CUP_RULES 12  // the game's rule set the cups' begins as
#define CUP_STAGE 26        // the Prime Cup's
#define CUP_MUSIC 8         // the Prime Cup's (func_8006A51C)

extern u8 fragment15_ROM_START[];
extern u8 fragment27_ROM_START[];
extern u8 fragment67_ROM_START[];
extern u8 fragment68_ROM_START[];
extern u8 fragment82_ROM_START[];
extern u8 D_8009DEF8[]; // the cups' scene config (674D0.c)

extern SceneContext67B8C* func_8006A160(s32 arg0, void* arg1, void* arg2);
extern s32 func_8006A328(u16 value);
extern s32 BattleSetup_SetRoom(s32 value);
extern s32 BattleSetup_GetStage(void);
extern void func_8006A2EC(void);
extern unk_D_8009DF70_2C* func_8006C58C(void);
extern unk_D_8009DF70_2C* func_8006C644(void);
extern unk_8006C714_result* BattleSetup_CreateDemoSceneArgs(void);
extern void BattleSetup_FreeDemoSceneArgs(void* arg0);
extern unk_D_8009DF70* D_8009DF70;

extern void Gfx_InitDisplayListBuffers(s32, s32);
extern void Gfx_FreeDisplayListBuffers(void);
extern u8* Font_Init(s32 flags, s32 side);
extern void func_80047610(void);
extern void func_8004C398(void);
extern void StageContext_Deactivate(void);
extern void BgStage_AdvanceFrame(void);
extern void StageLoader_RunFrames(s32 frames);
extern void BgStage_DrawFrame(void);
extern void StageFade_StartFromOpaque(s32);
extern void StageFade_StartFromTransparent(s32);
extern u8 StageContext_GetFadeMode(void);
extern void StageContext_SetClearColor(s32);
extern void Game_ReadInputs(void);
extern void Audio_PlayCue(u32 sound);
extern void Audio_FadeOutAllForStage(s32 frames);
extern void Font_EnableTwoCycleTexturing(void);
extern void Font_DisableTwoCycleTexturing(void);
extern void Font_DrawAlignedText(s32 x, s32 y, s32 mode, const char* text);
extern void Font_SetActive(s32 a0, s32 a1);
extern void Font_SetEnvColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_SetPrimColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);
extern void Audio_ResetModeSelector(void);

static s32 sRequested;
static s32 sCursor, sTop, sSuspended;
static s32 sOffered; // the simulator's download, once by itself

void Port_ModCups_Request(void) {
    sRequested = 1;
}

int Port_ModCups_Take(void) {
    s32 requested = sRequested;
    sRequested = 0;
    return requested;
}

// ---- the menu ----

static void FillRect(s32 x, s32 y, s32 w, s32 h, u16 rgba5551) {
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_FILL);
    gDPSetRenderMode(D_800D0510++, G_RM_NOOP, G_RM_NOOP2);
    gDPSetFillColor(D_800D0510++, ((u32)rgba5551 << 16) | rgba5551);
    gDPFillRectangle(D_800D0510++, x, y, x + w - 1, y + h - 1);
    gDPPipeSync(D_800D0510++);
}

#define RGBA5551(r, g, b) (u16)((((r) >> 3) << 11) | (((g) >> 3) << 6) | (((b) >> 3) << 1) | 1)

static void Draw(void) {
    const s32 count = Port_ModCups_Count();
    char text[256];
    ModCupInfo info;
    s32 i;

    BgStage_DrawFrame();
    FillRect(0, 0, 640, 480, RGBA5551(16, 24, 64));
    FillRect(24, 312, 592, 112, RGBA5551(32, 48, 104));
    if (count > 0) {
        FillRect(24, 89 + (sCursor - sTop) * 27, 592, 26, RGBA5551(48, 72, 144));
    }

    Font_ResetDrawState();
    Font_SetActive(16, 0);
    Font_EnableTwoCycleTexturing();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_SetPrimColor(0, 0, 0xFF, 0xFF);
    Font_DrawAlignedText(320, 34, 1, Port_GameTextString("PORT_CUPS_TITLE"));
    Font_DisableTwoCycleTexturing();

    if (count == 0) {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        Font_DrawAlignedText(320, 180, 1, Port_GameTextString("PORT_CUPS_NONE"));
    }
    for (i = sTop; i < count && i < sTop + VISIBLE_ROWS; i++) {
        const s32 y = 90 + (i - sTop) * 27;
        Port_ModCups_Info(i, &info);
        if (info.problem[0] != '\0') {
            Font_SetEnvColor(0x90, 0x90, 0x90, 0xFF);
        } else if (i == sCursor) {
            Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        }
        Font_DrawAlignedText(40, y, 0, info.name);
        if (info.cleared) {
            Font_DrawAlignedText(600, y, 2, Port_GameTextString("PORT_CUPS_CLEARED"));
        }
    }
    if (count > 0) {
        Port_ModCups_Info(sCursor, &info);
        if (info.problem[0] != '\0') {
            Font_SetEnvColor(0xFF, 0x90, 0x90, 0xFF);
            Font_DrawAlignedText(40, 322, 0, info.problem);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
            snprintf(text, sizeof text, Port_GameTextString("PORT_CUPS_INFO"), info.level, info.trainers, info.rentals);
            Font_DrawAlignedText(40, 322, 0, text);
            Font_DrawAlignedText(40, 350, 0, info.description);
        }
    }
    Font_SetEnvColor(0xC0, 0xC0, 0xC0, 0xFF);
    Font_DrawAlignedText(320, 442, 1, Port_GameTextString(sSuspended >= 0 ? "PORT_CUPS_KEYS_RESUME" : "PORT_CUPS_KEYS"));
    Font_EndDraw();
    BgStage_AdvanceFrame();
}

enum { FADING_IN, PICKING, FADING_OUT, DONE };
enum { PICKED_BACK, PICKED_CUP, PICKED_RESUME };

static s32 OfferSimulator(void) {
    s32 ready = Port_SimulatorSetup_Ask();
    sOffered = 1;
    if (ready) {
        sSuspended = Port_ModCups_Suspended(); // (the cups are read again)
    }
    return ready;
}

static s32 Update(s32 state, s32* picked) {
    ControllerState* pad = D_80087200;
    const s32 count = Port_ModCups_Count(), previous = sCursor;
    ModCupInfo info;

    switch (state) {
    case FADING_IN:
        if (StageContext_GetFadeMode() == 0) {
            state = PICKING;
            if (!sOffered && count > 0 && Port_SimulatorSetup_Needed()) {
                OfferSimulator();
            }
        }
        break;
    case PICKING:
        if (count > 0) {
            if (pad->buttonsRepeat & U_JPAD) {
                sCursor = sCursor > 0 ? sCursor - 1 : count - 1;
            }
            if (pad->buttonsRepeat & D_JPAD) {
                sCursor = sCursor + 1 < count ? sCursor + 1 : 0;
            }
        }
        if (previous != sCursor) {
            Audio_PlayCue(1);
        }
        if (pad->buttonsPressed & B_BUTTON) {
            *picked = PICKED_BACK;
            state = FADING_OUT;
            Audio_PlayCue(3);
        } else if ((pad->buttonsPressed & START_BUTTON) && sSuspended >= 0) {
            *picked = PICKED_RESUME;
            state = FADING_OUT;
            Audio_PlayCue(2);
        } else if ((pad->buttonsPressed & A_BUTTON) && count > 0) {
            Port_ModCups_Info(sCursor, &info);
            if (info.problem[0] != '\0' && Port_SimulatorSetup_Needed()) {
                Audio_PlayCue(2);
                OfferSimulator();
            } else if (info.problem[0] == '\0') {
                *picked = PICKED_CUP;
                state = FADING_OUT;
                Audio_PlayCue(2);
            } else {
                Audio_PlayCue(4);
            }
        }
        if (state == FADING_OUT) {
            Audio_FadeOutAllForStage(15); // (team entry's Audio_SetModeBlocking waits for the music's end)
            StageFade_StartFromTransparent(5);
        }
        break;
    case FADING_OUT:
        if (StageContext_GetFadeMode() == 1) {
            state = DONE;
        }
        break;
    }
    if (sCursor < sTop) {
        sTop = sCursor;
    } else if (sCursor >= sTop + VISIBLE_ROWS) {
        sTop = sCursor - VISIBLE_ROWS + 1;
    }
    return state;
}

static s32 Pick(void) {
    StageContextRecord* config;
    s32 state = FADING_IN, picked = PICKED_BACK;

    main_pool_push_state(0x63757073); // 'cups'
    Gfx_InitDisplayListBuffers(0x10000, 0);
    config = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    ResourceManager_Init(3);
    Font_Init(0x1B, 0);
    Cont_EnableStickAsDpad(D_80087200);
    StageContext_Activate(config);
    sSuspended = Port_ModCups_Suspended();
    Audio_SetModeBlocking(2, 0, 0); // the main menu's music
    StageLoader_RunFrames(2);
    StageContext_SetClearColor(1); // black: the parade leaves the fades white
    StageFade_StartFromOpaque(5);
    do {
        Game_ReadInputs();
        Draw();
        state = Update(state, &picked);
    } while (state != DONE);
    StageContext_Deactivate();
    Cont_ResetInputModes();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x63757073);
    return picked;
}

// ---- the cup ----

// How the cup stands, for the suspend record: what a battle's end and the battles after it need
typedef struct Standing {
    s32 battle, continues;
    u8 entry[offsetof(unk_D_8009DF70_24, unk_940)];
    u8 slots;
    unk_D_8009DF70_2C prep;
} Standing;

static Standing sStanding;

static void Note(void) {
    unk_D_8009DF70* setup = D_8009DF70;
    sStanding.battle = setup->unk_12;
    sStanding.continues = setup->unk_18;
    memcpy(sStanding.entry, setup->unk_24, sizeof sStanding.entry);
    sStanding.slots = setup->unk_24->unk_955;
    sStanding.prep = *setup->unk_2C;
    Port_ModCup_Note(setup->unk_12, (const u8*)&sStanding, sizeof sStanding);
}

static void Restore(void) {
    unk_D_8009DF70* setup = D_8009DF70;
    BattleSetup_SetBattleIndex(sStanding.battle);
    func_8006B7D8(sStanding.continues);
    memcpy(setup->unk_24, sStanding.entry, sizeof sStanding.entry);
    setup->unk_24->unk_955 = sStanding.slots;
    *setup->unk_2C = sStanding.prep;
}

static void SetRules(void) {
    BattleRules rules = *BattleRules_GetPreset(PRIME_CUP_RULES);
    memset(rules.name, 0, sizeof rules.name);
    strncpy(rules.name, Port_ModCup_Name(), sizeof rules.name - 1);
    memset(rules.allowed, 0xFF, sizeof rules.allowed);
    rules.unk_34 = 14; // custom
    rules.unk_3E = -1; // (its name is above)
    rules.minLevel = 1;
    rules.maxLevel = 100;
    rules.levelSumLimit = 600;
    BattleSetup_SetRules(14);
    BattleSetup_SetCustomRules(&rules);
}

static void Play(s32 resume) {
    SceneConfig67B8C config = *(SceneConfig67B8C*)D_8009DEF8;
    SceneContext67B8C* context;
    s32 state = resume ? 6 : 3;
    void* arg;

    main_pool_push_state(0x62747063);
    context = func_8006A160(0, NULL, NULL); // (without the game's suspended cup)
    func_8006AC28(0);
    func_8006ABD8(&config);
    BattleSetup_SetModeCode(MOD_CUP_MODE);
    func_8006B7D8(0);
    func_8006A328(1);
    BattleSetup_SetRoom(0);
    SetRules();
    BattleSetup_SetTrainerSet(MOD_CUP_MODE, 0, 0);
    BattleSetup_SetBattleIndex(0);
    BattleSetup_SetStage(CUP_STAGE);
    if (resume) {
        Restore();
    }

    do {
        main_pool_push_state(0x62746C70);
        switch (state) {
        case 3: // team entry
            BattleSetup_ResetTeamEntry();
            BattleSetup_SetBattleIndex(0);
            func_8006B7D8(0);
            Audio_SetModeBlocking(7, 0, 0);
            state = 0;
            arg = BattleSetup_BuildTeamEntryArgs();
            if (arg != NULL) {
                ((unk_D_8009DF70_24*)arg)->unk_93C[0] = RENTALS_ONLY;
                Fragment_Load((((u32)D_81700000 & 0x0FF00000) >> 20) - 0x10, fragment18_ROM_START, fragment19_ROM_START);
                Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 0x10, fragment11_ROM_START, fragment12_ROM_START);
                if (Fragment_LoadAndCall((((u32)D_81300000 & 0x0FF00000) >> 20) - 0x10, fragment14_ROM_START,
                                         fragment15_ROM_START, 0, (uintptr_t)arg) == 1) {
                    state = 4;
                }
            }
            break;
        case 4: // battle prep
            Port_ModCup_SetBattle(BattleSetup_GetBattleIndex());
            Fragment_Load((((u32)D_84300000 & 0x0FF00000) >> 20) - 0x10, fragment81_ROM_START, fragment82_ROM_START);
            Audio_SetModeBlocking(9, 0, 0);
            state = 5;
            if (func_8006C58C() != NULL) {
                Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 0x10, fragment20_ROM_START,
                                     fragment21_ROM_START, 1, (uintptr_t)context->unk_2C);
                BattleSetup_SetBattleIndex(*(s16*)((u8*)context->unk_2C + 0x88));
                BattleSetup_SetBattleCount(*(s16*)((u8*)context->unk_2C + 0x8A));
            }
            break;
        case 5: // order select
            arg = BattleSetup_BuildOrderSelectArgs();
            state = 0;
            if (arg != NULL) {
                Fragment_Load((((u32)D_84200000 & 0x0FF00000) >> 20) - 0x10, fragment80_ROM_START, fragment81_ROM_START);
                Fragment_Load((((u32)D_81600000 & 0x0FF00000) >> 20) - 0x10, fragment11_ROM_START, fragment12_ROM_START);
                Fragment_LoadAndCall((((u32)D_81400000 & 0x0FF00000) >> 20) - 0x10, fragment12_ROM_START,
                                     fragment13_ROM_START, 0, (uintptr_t)arg);
                state = 6;
            }
            break;
        case 6: { // the battle
            unk_D_8009DF70_1C* block = BattleSetup_BuildBattleArgs();
            ShowdownBattleSetup setup = { MOD_CUP_MODE, 0, BattleSetup_GetBattleIndex(), -1, 0, CUP_STAGE };
            Audio_SelectStageAudioConfig(CUP_STAGE);
            state = 8;
            Port_ModCup_SetBattle(BattleSetup_GetBattleIndex());
            BattleSetup_SetBattleCount(Port_ModCup_Trainers());
            Audio_SetModeBlocking(8, CUP_MUSIC, BattleSetup_GetBattleIndex() + 1);
            Audio_RequestIfChanged(0x5A);
            Fragment_Load((((u32)D_81100000 & 0x0FF00000) >> 20) - 0x10, fragment27_ROM_START, fragment28_ROM_START);
            if (resume) {
                resume = 0;
                if (!Port_ShowdownBattle_Resume(&setup, block->unk_000[0], sizeof block->unk_000)) {
                    state = 0;
                    break;
                }
            }
            Port_ShowdownBattle_SetSetup(&setup);
            Note();
            Fragment_LoadAndCall((((u32)D_84100000 & 0x0FF00000) >> 20) - 0x10, fragment79_ROM_START,
                                 fragment80_ROM_START, CUP_STAGE, (uintptr_t)block);
            break;
        }
        case 8: // after the battle
            Audio_SetModeBlocking(0xA, 0, 0);
            state = 0;
            if (func_8006C644() != NULL) {
                const s32 result = Fragment_LoadAndCall((((u32)D_82600000 & 0x0FF00000) >> 20) - 0x10,
                                                        fragment20_ROM_START, fragment21_ROM_START, 2,
                                                        (uintptr_t)context->unk_2C);
                func_8006B7D8(*(s16*)((u8*)context->unk_2C + 0x8C));
                switch (result) {
                case 1: // continue after a loss
                case 6:
                    state = 4;
                    break;
                case 2: // a win
                    if (BattleSetup_IsFinalBattle() != 0) {
                        state = 9;
                    } else {
                        state = 4;
                        BattleSetup_SetBattleIndex(BattleSetup_GetBattleIndex() + 1);
                    }
                    break;
                case 3: // enter again
                case 4:
                    state = 3;
                    break;
                }
            }
            Port_ShowdownBattle_AfterResults();
            break;
        case 9: // the cup is won
            Port_ModCup_Cleared();
            Audio_ResetModeSelector();
            Audio_SetModeBlocking(0xA, 0, 0);
            state = 0;
            arg = BattleSetup_CreateDemoSceneArgs();
            if (arg != NULL) {
                Fragment_LoadAndCall((((u32)D_82900000 & 0x0FF00000) >> 20) - 0x10, fragment67_ROM_START,
                                     fragment68_ROM_START, 1, (uintptr_t)arg);
                BattleSetup_FreeDemoSceneArgs(arg);
            }
            break;
        }
        main_pool_pop_state(0x62746C70);
    } while (state != 0);
    func_8006A2EC();
    main_pool_pop_state(0x62747063);
}

void Port_ModCups_Run(void) {
    s32 picked;
    while ((picked = Pick()) != PICKED_BACK) {
        if (picked == PICKED_RESUME) {
            sCursor = sSuspended;
        }
        if (Port_ModCup_Begin(sCursor)) {
            if (picked == PICKED_CUP) {
                Play(0);
            } else if (Port_ModCup_Standing((u8*)&sStanding, sizeof sStanding)) {
                Play(1);
            }
            Port_ModCup_End();
        }
    }
}
