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
#include "cup_select.h"
#include "enhancements/enhancements.h"
#include "language_rom.h"
#include "mod_cups.h"
#include "mod_music.h"
#include "showdown_battle.h"
#include "simulator_setup.h"

#define VISIBLE_ROWS 8
#define MONS_IN_A_JUMP VISIBLE_ROWS // Left and Right in a list of Pokémon
#define RENTALS_ONLY 6      // team entry's answer to "Choose from which entry?"
#define PRIME_CUP_RULES 12  // the game's rule set the cups' begins as
#define CUP_STAGE 26        // the Prime Cup's
#define CUP_MUSIC 8         // the Prime Cup's (func_8006A51C)
#define MENU_SONG 0x25      // the main menu's (65820.c)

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
extern void Audio_ResetRequestId(void);

static s32 sRequested;
static s32 sCursor, sTop, sSuspended;
static s32 sSelect = -1; // the select screen that is open (cup_select.h); -1: none
static s32 sCup;         // the cup picked last, in the list or on a select screen
static s32 sMusic;       // what the menu plays (mod_music.h); -1: nothing yet
static s32 sOffered; // the simulator's download, once by itself
// The player's saves for the cup, and the Pokémon in one of them (cup_saves.cpp)
static s32 sSaveCount, sSaveCursor, sSaveTop, sMonCursor, sMonTop;

void Port_ModCups_Request(void) {
    sRequested = 1;
}

int Port_ModCups_Take(void) {
    s32 requested = sRequested;
    sRequested = 0;
    return requested;
}

// ---- the menu ----

void CupMenu_SetMusic(int music) {
    if (music != sMusic) {
        sMusic = music;
        Port_ModMusic_Play(music, MENU_SONG);
    }
}

static void FillRect(s32 x, s32 y, s32 w, s32 h, u16 rgba5551) {
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_FILL);
    gDPSetRenderMode(D_800D0510++, G_RM_NOOP, G_RM_NOOP2);
    gDPSetFillColor(D_800D0510++, ((u32)rgba5551 << 16) | rgba5551);
    gDPFillRectangle(D_800D0510++, x, y, x + w - 1, y + h - 1);
    gDPPipeSync(D_800D0510++);
}

#define RGBA5551(r, g, b) (u16)((((r) >> 3) << 11) | (((g) >> 3) << 6) | (((b) >> 3) << 1) | 1)

#define ROW_Y(row) (90 + (row) * 27)

// The background, the title and the bar behind the chosen row (-1: none)
static void DrawFrame(const char* title, s32 row) {
    BgStage_DrawFrame();
    FillRect(0, 0, 640, 480, RGBA5551(16, 24, 64));
    FillRect(24, 312, 592, 112, RGBA5551(32, 48, 104));
    if (row >= 0) {
        FillRect(24, ROW_Y(row) - 1, 592, 26, RGBA5551(48, 72, 144));
    }

    Font_ResetDrawState();
    Font_SetActive(16, 0);
    Font_EnableTwoCycleTexturing();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_SetPrimColor(0, 0, 0xFF, 0xFF);
    Font_DrawAlignedText(320, 34, 1, title);
    Font_DisableTwoCycleTexturing();
}

void CupMenu_DrawLines(int y, const char* text) {
    char line[256];
    while (*text != '\0') {
        size_t length = strcspn(text, "\n");
        snprintf(line, sizeof line, "%.*s", (int)length, text);
        Font_DrawAlignedText(40, y, 0, line);
        y += 26;
        text += length + (text[length] == '\n');
    }
}

// The panel below the list
static void DrawPanel(s32 row, const char* text) {
    CupMenu_DrawLines(320 + row * 26, text);
}

static void EndFrame(const char* keys) {
    Font_SetEnvColor(0xC0, 0xC0, 0xC0, 0xFF);
    Font_DrawAlignedText(320, 442, 1, Port_GameTextString(keys));
    Font_EndDraw();
    BgStage_AdvanceFrame();
}

static void SetRowColor(s32 usable, s32 chosen) {
    if (!usable) {
        Font_SetEnvColor(0x90, 0x90, 0x90, 0xFF);
    } else if (chosen) {
        Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
    } else {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    }
}

static void Draw(void) {
    const s32 count = Port_CupSelect_Rows();
    char text[256];
    ModCupInfo cup;
    CupSelectInfo select;
    s32 i, at;

    DrawFrame(Port_GameTextString("PORT_CUPS_TITLE"), count > 0 ? sCursor - sTop : -1);
    if (count == 0) {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        Font_DrawAlignedText(320, 180, 1, Port_GameTextString("PORT_CUPS_NONE"));
    }
    for (i = sTop; i < count && i < sTop + VISIBLE_ROWS; i++) {
        const s32 y = ROW_Y(i - sTop);
        const s32 index = Port_CupSelect_Row(i, &at);
        if (at >= 0) {
            Port_CupSelect_Info(at, &select);
            SetRowColor(select.problem[0] == '\0', i == sCursor);
            Font_DrawAlignedText(40, y, 0, select.name);
        } else {
            Port_ModCups_Info(index, &cup);
            SetRowColor(cup.problem[0] == '\0', i == sCursor);
            Font_DrawAlignedText(40, y, 0, cup.name);
        }
        if (at >= 0 ? select.cups > 0 && select.cleared == select.cups : cup.cleared) {
            Font_DrawAlignedText(600, y, 2, Port_GameTextString("PORT_CUPS_CLEARED"));
        }
    }
    if (count > 0) {
        const s32 index = Port_CupSelect_Row(sCursor, &at);
        const char *problem, *description;
        if (at >= 0) {
            Port_CupSelect_Info(at, &select);
            snprintf(text, sizeof text, Port_GameTextString("PORT_CUPS_SELECT_INFO"), select.cups, select.cleared);
            problem = select.problem;
            description = select.description;
        } else {
            Port_ModCups_Info(index, &cup);
            snprintf(text, sizeof text, Port_GameTextString("PORT_CUPS_INFO"), cup.level, cup.trainers, cup.rentals);
            problem = cup.problem;
            description = cup.description;
        }
        if (problem[0] != '\0') {
            Font_SetEnvColor(0xFF, 0x90, 0x90, 0xFF);
            CupMenu_DrawLines(322, problem);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
            Font_DrawAlignedText(40, 322, 0, text);
            CupMenu_DrawLines(350, description);
        }
    }
    EndFrame(sSuspended >= 0 ? "PORT_CUPS_KEYS_RESUME" : "PORT_CUPS_KEYS");
}

// How many Pokémon of all saves come along
static void DrawChosen(void) {
    char text[64];
    snprintf(text, sizeof text, Port_GameTextString("PORT_SAVES_CHOSEN"), Port_CupSaves_Chosen(), CUP_SAVES_MOST);
    Font_SetEnvColor(0xC0, 0xC0, 0xC0, 0xFF);
    Font_DrawAlignedText(600, 62, 2, text);
}

// The saves; the first row is for the cup's rentals alone
static void DrawSaves(void) {
    char text[256];
    CupSaveInfo save;
    s32 i;

    DrawFrame(Port_GameTextString("PORT_SAVES_TITLE"), sSaveCursor - sSaveTop);
    for (i = sSaveTop; i <= sSaveCount && i < sSaveTop + VISIBLE_ROWS; i++) {
        const s32 y = ROW_Y(i - sSaveTop);
        SetRowColor(1, i == sSaveCursor);
        if (i == 0) {
            Font_DrawAlignedText(40, y, 0, Port_GameTextString("PORT_SAVES_RENTALS"));
            continue;
        }
        Port_CupSaves_Save(i - 1, &save);
        if (save.chosen > 0) {
            snprintf(text, sizeof text, "%s  (%d)", save.game, save.chosen);
            Font_DrawAlignedText(40, y, 0, text);
        } else {
            Font_DrawAlignedText(40, y, 0, save.game);
        }
        snprintf(text, sizeof text, Port_GameTextString("PORT_SAVES_COUNT"), save.mons);
        Font_DrawAlignedText(600, y, 2, text);
    }
    DrawChosen();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    if (sSaveCursor > 0) {
        Port_CupSaves_Save(sSaveCursor - 1, &save);
        DrawPanel(0, save.file);
    }
    DrawPanel(1, Port_CupSaves_Help());
    EndFrame(Port_CupSaves_Chosen() > 0 ? "PORT_SAVES_KEYS_START" : "PORT_SAVES_KEYS");
}

static void DrawMons(void) {
    char text[64];
    CupSaveInfo save;
    CupSaveMonInfo mon;
    s32 i;

    Port_CupSaves_Save(sSaveCursor - 1, &save);
    DrawFrame(save.game, sMonCursor - sMonTop);
    for (i = sMonTop; i < save.mons && i < sMonTop + VISIBLE_ROWS; i++) {
        const s32 y = ROW_Y(i - sMonTop);
        Port_CupSaves_Mon(sSaveCursor - 1, i, &mon);
        SetRowColor(mon.problem[0] == '\0', i == sMonCursor);
        Font_DrawAlignedText(40, y, 0, mon.place);
        if (mon.chosen) {
            Font_SetEnvColor(0x80, 0xFF, 0x80, 0xFF);
        }
        Font_DrawAlignedText(170, y, 0, mon.name);
        snprintf(text, sizeof text, Port_GameTextString("PORT_SAVES_LEVEL"), mon.level);
        Font_DrawAlignedText(600, y, 2, text);
    }
    DrawChosen();
    Port_CupSaves_Mon(sSaveCursor - 1, sMonCursor, &mon);
    if (mon.problem[0] != '\0') {
        Font_SetEnvColor(0xFF, 0x90, 0x90, 0xFF);
        DrawPanel(0, mon.problem);
    } else {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        DrawPanel(0, mon.details);
    }
    EndFrame(Port_CupSaves_Chosen() > 0 ? "PORT_SAVES_KEYS_MONS_START" : "PORT_SAVES_KEYS_MONS");
}

enum { FADING_IN, PICKING, PICKING_PLACE, PICKING_SAVE, PICKING_MONS, FADING_OUT, DONE };
enum { PICKED_BACK, PICKED_CUP, PICKED_RESUME };

static s32 OfferSimulator(void) {
    s32 ready = Port_SimulatorSetup_Ask();
    sOffered = 1;
    if (ready) {
        sSuspended = Port_ModCups_Suspended(); // (the cups are read again)
    }
    return ready;
}

// Up and Down in a list of count rows, Left and Right by jump rows (0: they do nothing). Answers whether it moved
static s32 MoveCursor(s32* cursor, s32* top, s32 count, s32 jump) {
    const u16 pressed = D_80087200->buttonsRepeat;
    const s32 previous = *cursor;

    if (pressed & U_JPAD) {
        *cursor = *cursor > 0 ? *cursor - 1 : count - 1;
    }
    if (pressed & D_JPAD) {
        *cursor = *cursor + 1 < count ? *cursor + 1 : 0;
    }
    if (pressed & L_JPAD) {
        *cursor = *cursor > jump ? *cursor - jump : jump > 0 ? 0 : *cursor;
    }
    if (pressed & R_JPAD) {
        *cursor = *cursor + jump < count ? *cursor + jump : count - 1;
    }
    if (*cursor < *top) {
        *top = *cursor;
    } else if (*cursor >= *top + VISIBLE_ROWS) {
        *top = *cursor - VISIBLE_ROWS + 1;
    }
    if (previous != *cursor) {
        Audio_PlayCue(1);
    }
    return previous != *cursor;
}

// The first Pokémon of another box, C-Left and C-Right
static void MoveBox(s32 count, s32 step) {
    CupSaveMonInfo mon;
    s32 box, i = sMonCursor;

    Port_CupSaves_Mon(sSaveCursor - 1, i, &mon);
    box = mon.box;
    while (i + step >= 0 && i + step < count && mon.box == box) {
        i += step;
        Port_CupSaves_Mon(sSaveCursor - 1, i, &mon);
    }
    if (mon.box == box) {
        return;
    }
    box = mon.box;
    while (i > 0) { // back to the box's first
        Port_CupSaves_Mon(sSaveCursor - 1, i - 1, &mon);
        if (mon.box != box) {
            break;
        }
        i--;
    }
    sMonCursor = sMonTop = i;
    Audio_PlayCue(1);
}

// A on a cup, in the list or on a select screen. Answers the state after it
static s32 PickCup(s32 state, s32 cup, s32* picked) {
    ModCupInfo info;

    Port_ModCups_Info(cup, &info);
    if (info.problem[0] != '\0') {
        const s32 offer = Port_SimulatorSetup_Needed();
        Audio_PlayCue(offer ? 2 : 4);
        if (offer) {
            OfferSimulator();
        }
        return state;
    }
    *picked = PICKED_CUP;
    sCup = cup;
    sSaveCount = Port_CupSaves_Open(cup);
    sSaveCursor = sSaveTop = 0;
    Audio_PlayCue(2);
    return sSaveCount > 0 ? PICKING_SAVE : FADING_OUT;
}

static s32 Update(s32 state, s32* picked) {
    ControllerState* pad = D_80087200;
    const s32 count = Port_CupSelect_Rows();
    const s32 under = sSelect >= 0 ? PICKING_PLACE : PICKING; // where the cups are picked
    CupSelectInfo select;
    s32 cup, at;
    CupSaveInfo save;
    const s32 before = state;

    switch (state) {
    case FADING_IN:
        if (StageContext_GetFadeMode() == 0) {
            state = under;
            if (!sOffered && count > 0 && Port_SimulatorSetup_Needed()) {
                OfferSimulator();
            }
        }
        break;
    case PICKING:
        if (count > 0) {
            MoveCursor(&sCursor, &sTop, count, 0);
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
            cup = Port_CupSelect_Row(sCursor, &at);
            if (at < 0) {
                state = PickCup(state, cup, picked);
                break;
            }
            Port_CupSelect_Info(at, &select);
            if (select.problem[0] == '\0') {
                sSelect = at;
                CupSelect_Open(at);
                CupSelect_StartMusic();
                state = PICKING_PLACE;
            }
            Audio_PlayCue(select.problem[0] == '\0' ? 2 : 4);
        }
        break;
    case PICKING_PLACE:
        at = CupSelect_Update(&cup);
        if (at == CUP_SELECT_BACK) {
            sSelect = -1;
            CupMenu_SetMusic(0);
            state = PICKING;
            Audio_PlayCue(3);
        } else if (at == CUP_SELECT_CUP) {
            state = PickCup(state, cup, picked);
        }
        break;
    case PICKING_SAVE:
        MoveCursor(&sSaveCursor, &sSaveTop, sSaveCount + 1, 0);
        if (pad->buttonsPressed & B_BUTTON) {
            Port_CupSaves_Close();
            state = under;
            Audio_PlayCue(3);
        } else if ((pad->buttonsPressed & A_BUTTON) && sSaveCursor > 0) {
            sMonCursor = sMonTop = 0;
            state = PICKING_MONS;
            Audio_PlayCue(2);
        } else if ((pad->buttonsPressed & A_BUTTON) || ((pad->buttonsPressed & START_BUTTON) && Port_CupSaves_Chosen() > 0)) {
            if (pad->buttonsPressed & A_BUTTON) {
                Port_CupSaves_Close(); // rentals only
            }
            state = FADING_OUT;
            Audio_PlayCue(2);
        }
        break;
    case PICKING_MONS:
        Port_CupSaves_Save(sSaveCursor - 1, &save);
        MoveCursor(&sMonCursor, &sMonTop, save.mons, MONS_IN_A_JUMP);
        if (pad->buttonsPressed & (L_CBUTTONS | R_CBUTTONS)) {
            MoveBox(save.mons, (pad->buttonsPressed & L_CBUTTONS) ? -1 : 1);
        }
        if (pad->buttonsPressed & B_BUTTON) {
            state = PICKING_SAVE;
            Audio_PlayCue(3);
        } else if (pad->buttonsPressed & A_BUTTON) {
            Audio_PlayCue(Port_CupSaves_Toggle(sSaveCursor - 1, sMonCursor) ? 2 : 4);
        } else if ((pad->buttonsPressed & START_BUTTON) && Port_CupSaves_Chosen() > 0) {
            state = FADING_OUT;
            Audio_PlayCue(2);
        }
        break;
    case FADING_OUT:
        if (StageContext_GetFadeMode() == 1) {
            state = DONE;
        }
        break;
    }
    if (state == FADING_OUT && before != FADING_OUT) {
        Audio_FadeOutAllForStage(15); // (team entry's Audio_SetModeBlocking waits for the music's end)
        StageFade_StartFromTransparent(5);
    }
    return state;
}

static s32 Pick(void) {
    StageContextRecord* config;
    s32 state = FADING_IN, picked = PICKED_BACK;

    main_pool_push_state(0x63757073); // 'cups'
    Gfx_InitDisplayListBuffers(0x10000, 0);
    config = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    ResourceManager_Init(7);
    Font_Init(0x1B, 0);
    Cont_EnableStickAsDpad(D_80087200);
    StageContext_Activate(config);
    sSuspended = Port_ModCups_Suspended();
    Audio_SetModeBlocking(2, 0, 0); // the main menu's sounds
    sMusic = -1;
    if (sSelect >= 0) {
        CupSelect_StartMusic();
    } else {
        CupMenu_SetMusic(0);
    }
    StageLoader_RunFrames(2);
    StageContext_SetClearColor(1); // black: the parade leaves the fades white
    StageFade_StartFromOpaque(5);
    do {
        Game_ReadInputs();
        if (state == PICKING_SAVE || (state >= FADING_OUT && Port_CupSaves_Chosen() > 0)) {
            DrawSaves();
        } else if (state == PICKING_MONS) {
            DrawMons();
        } else if (sSelect >= 0) {
            CupSelect_Draw();
        } else {
            Draw();
        }
        state = Update(state, &picked);
    } while (state != DONE);
    Audio_ResetRequestId(); // (the main menu starts its song again)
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
            sCup = sSuspended;
        } else {
            Port_CupSaves_Bring(sCup);
        }
        Port_CupSaves_Close();
        if (Port_ModCup_Begin(sCup, picked == PICKED_RESUME)) {
            if (picked == PICKED_CUP) {
                Play(0);
            } else if (Port_ModCup_Standing((u8*)&sStanding, sizeof sStanding)) {
                Play(1);
            }
            Port_ModCup_End();
        }
    }
}
