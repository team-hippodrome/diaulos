// Hue choice (hippodrome-utils docs/specs/HUE_CHANGE.md): every Pokémon gets a colour the player can pick, kept in
// <flash save>.hue beside the save (hippodrome/hue_choice.h). Stadium 2 turns a nicknamed Pokémon's colour by a hue
// worked out from its nickname, OT ID and OT name (Model_ComputeNicknameColorVariant, and Model_ComputeNicknameColorForSpecies for Transform); a stored choice
// replaces that hue wherever the game asks those two for it (the team entry card and lists, the order screen, battle,
// the lab, the mini-games). The picker is on the Pokémon card of the team entry screen (fragment14: a rental, a Game
// Boy Pokémon or a registered team's Pokémon before a cup, a castle or Free Battle): L / R step the hue round the
// colour wheel by 15°, the stick turns it smoothly, the D-pad's left / right by 1° and Z goes back to the game's own hue. In Stadium 2 the card's LZ
// (the port's extra button, DiaulosPort.h PORT_BTN_LZ) also turns the Pokémon shiny, or back (Port_MonShiny).
//
// Restricted (the default, as the spec asks for Stadium 1 and 2) keeps the picker inside the species' own nickname
// hue range, the two s16 in degrees of the species table D_801270B0 that SpeciesTable_GetNicknameHueLimit returns; Unrestricted allows
// the whole wheel; Off leaves the game's hues alone (CVar gEnhancements.HueChoice: 0 off, 1 unrestricted,
// 2 restricted). Ported from Stadion's src/port/enhancements/hue_picker.c.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "controller.h"
#include "variables.h"
#include "3FBE0.h"
#include "4C2E0.h"
#include "47580.h"
#include "audio_cue_dispatch.h"
#include "641E0.h" // Pokemon_IsShinyDvs

#include "DiaulosPort.h"
#include "enhancements/hue_choice.h"

#include <hippodrome/hue_choice.h>
#include <hippodrome/trainer_memory.h> // enum hu_game

extern int32_t CVarGetInteger(const char* name, int32_t defaultValue); // libultraship's console variables

// The party record's bytes (the layout Model_ComputeNicknameColorVariant reads, unk_func_8003F5AC_arg1)
#define MON_SPECIES(mon) ((mon)[0])
#define MON_OT_ID(mon) (*(const u16*)((mon) + 0x06))
#define MON_DVS(mon) (*(const u16*)((mon) + 0x16)) // as Pokemon_IsShinyDvs's shiny check reads them

#define SPECIES_LAST 251

// Menu sounds (Audio_PlayCue cues as the card's own menu uses them)
#define SFX_SCROLL 1 // the cursor moves
#define SFX_BACK 3   // back / cancel
#define SFX_BUZZ 5   // not possible (a move slot with no move)

#define HUE_OFF 0
#define HUE_UNRESTRICTED 1
#define HUE_RESTRICTED 2

static s32 HueMode(void) {
    s32 mode = CVarGetInteger("gEnhancements.HueChoice", HUE_RESTRICTED);
    return (mode == HUE_UNRESTRICTED || mode == HUE_RESTRICTED) ? mode : HUE_OFF;
}

static s32 HueLog(void) {
    return PORT_GETENV_ONCE("PORT_HUE_LOG") != NULL;
}

// ---- the stores, beside the save ----

// <flash save>.hue: the hues picked. <flash save>.shiny: the Pokémon LZ turned shiny or back, in the same format and
// under the same fingerprint, its value 1 (shiny) or 0 (not shiny); kept only while it differs from the game's own.
typedef struct SideFile {
    const char* ext;
    hu_hue_store* store;
    char path[1024];
} SideFile;

static SideFile sHues = { "hue" };
static SideFile sShinies = { "shiny" };

static hu_hue_store* Load(SideFile* f) {
    hu_hue_io r;
    if (f->store != NULL) {
        return f->store;
    }
    f->store = hu_hue_store_new();
    snprintf(f->path, sizeof f->path, "%s.%s", Port_FlashFilePath(), f->ext);
    r = hu_hue_load(f->store, f->path);
    if (r == HU_HUE_CORRUPT || r == HU_HUE_IO_ERROR) {
        // keep the damaged file as <file>.bad, so the next write does not lose what was in it
        char bad[1040];
        snprintf(bad, sizeof bad, "%s.bad", f->path);
        remove(bad);
        rename(f->path, bad);
        fprintf(stderr, "[hue] %s could not be read (%d), kept as %s\n", f->path, (int)r, bad);
    }
    return f->store;
}

static void SaveFile(SideFile* f) {
    if (f->store == NULL || !hu_hue_dirty(f->store)) {
        return;
    }
    if (hu_hue_save(f->store, f->path) != HU_HUE_OK) {
        fprintf(stderr, "[hue] could not write %s\n", f->path);
    }
}

static hu_hue_store* Store(void) {
    return Load(&sHues);
}

static void Save(void) {
    SaveFile(&sHues);
}

// ---- which Pokémon, and its hues ----

// The fields that make a Pokémon itself, in this order: the game, its species, its original trainer's ID and its DVs.
// Its names stay out, so a renamed Pokémon keeps its colour; experience, level, moves and HP change as it grows.
static hu_hue_id HueId(const u8* mon) {
    u8 head[6];
    head[0] = HU_GAME_STADIUM_2;
    head[1] = MON_SPECIES(mon);
    head[2] = (u8)(MON_OT_ID(mon) >> 8);
    head[3] = (u8)MON_OT_ID(mon);
    head[4] = (u8)(MON_DVS(mon) >> 8);
    head[5] = (u8)MON_DVS(mon);
    return hu_hue_id_of(head, sizeof head);
}

static s32 ValidSpecies(s32 species) {
    return species > 0 && species <= SPECIES_LAST;
}

// Restricted: the species' range in degrees (as hippodrome/hue_choice.h takes it) and 1; unrestricted: 0.
static s32 HueRange(s32 species, s16* lo, s16* hi) {
    if (HueMode() != HUE_RESTRICTED || !ValidSpecies(species)) {
        return 0;
    }
    *lo = SpeciesTable_GetNicknameHueLimit(species, 0);
    *hi = SpeciesTable_GetNicknameHueLimit(species, 1);
    return 1;
}

// The stored choice or the game's hue, held inside the species' range when the setting says so (a choice picked
// while unrestricted stays stored and comes back when switching back).
static s16 Resolve(hu_hue_id id, s32 species, s16 game_shift) {
    s16 lo, hi;
    s16 v = hu_hue_resolve(Store(), id, game_shift);
    return HueRange(species, &lo, &hi) ? hu_hue_clamp(v, lo, hi) : v;
}

static s32 sBypass; // set while the game's own hue is asked for

// ---- replay hues ----

// Random hues for the Pokémon of Showdown replays (Mobile Stadium's Battle Data, showdown_replay_game.cpp). Showdown
// logs carry no colours, so the launcher's Aesthetics option gives them some (CVar gEnhancements.ReplayHues: 0 off,
// 1 the Pokémon that are not nicknamed, 2 all of them). Each one's hue comes from its fingerprint, so it keeps the same
// colour on every screen and every time the replay is watched. The hues allowed follow the hue choice: the whole
// wheel when it is Unrestricted, otherwise (Restricted, or Off) the hues a nickname can give the species.
#define REPLAY_HUES_OFF 0
#define REPLAY_HUES_NOT_NICKNAMED 1
#define REPLAY_HUES_ALL 2

extern int Port_ShowdownReplays_MonKind(int species, unsigned otId, unsigned dvs); // 0 no, 1 plain, 2 nicknamed

static s32 ReplayHuesMode(void) {
    s32 mode = CVarGetInteger("gEnhancements.ReplayHues", REPLAY_HUES_OFF);
    return (mode == REPLAY_HUES_NOT_NICKNAMED || mode == REPLAY_HUES_ALL) ? mode : REPLAY_HUES_OFF;
}

// 1 and the hue (1/64 degree, in `species`' range) when `mon` is a replay's Pokémon that the option colours
static s32 ReplayHue(const u8* mon, s32 species, s16* out) {
    s32 mode = ReplayHuesMode();
    s32 kind;
    u64 h;
    s32 lo, hi, span;

    if (mode == REPLAY_HUES_OFF) {
        return 0;
    }
    kind = Port_ShowdownReplays_MonKind(MON_SPECIES(mon), MON_OT_ID(mon), MON_DVS(mon));
    if (kind == 0 || (mode == REPLAY_HUES_NOT_NICKNAMED && kind == 2)) {
        return 0;
    }
    h = HueId(mon);
    h ^= h >> 29;
    if (HueMode() == HUE_UNRESTRICTED) {
        *out = (s16)(h % HU_HUE_FULL_TURN);
    } else {
        lo = SpeciesTable_GetNicknameHueLimit(species, 0);
        hi = SpeciesTable_GetNicknameHueLimit(species, 1);
        span = (hi - lo) * HU_HUE_UNITS_PER_DEGREE;
        *out = (s16)(lo * HU_HUE_UNITS_PER_DEGREE + (span > 0 ? (s32)(h % (u64)(span + 1)) : 0));
    }
    return 1;
}

s16 Port_HueShift(const u8* mon, s32 species, s16 game_shift) {
    hu_hue_id id;
    s16 v;
    s32 replay;

    if (mon == NULL || sBypass || !ValidSpecies(MON_SPECIES(mon)) || !ValidSpecies(species)) {
        return game_shift;
    }
    replay = ReplayHue(mon, species, &v);
    if (!replay && HueMode() == HUE_OFF) {
        return game_shift;
    }
    id = HueId(mon);
    if (!replay) {
        v = Resolve(id, species, game_shift);
    }
    if (HueLog()) {
        static hu_hue_id logged[64];
        static s32 n;
        s32 i;
        for (i = 0; i < n && logged[i] != id; i++) {
        }
        if (i == n && n < 64) {
            logged[n++] = id;
            fprintf(stderr, "[hue] species %d (range of %d) id %016llx game %d -> %d%s\n", MON_SPECIES(mon), species,
                    (unsigned long long)id, game_shift, v, replay ? " (replay)" : "");
        }
    }
    return v;
}

// The hue the game itself gives `mon` (Model_ComputeNicknameColorVariant without the player's choice).
static s16 GameShift(const u8* mon) {
    ColorAdjustment v;
    sBypass = 1;
    v = Model_ComputeNicknameColorVariant((unk_func_8003F5AC_arg1*)mon);
    sBypass = 0;
    return v.unk_00;
}

// ---- shiny (LZ) ----

// What the game itself says (Pokemon_IsShinyDvs, the Game Boy rule: Defense, Speed and Special DVs 10, Attack 2, 3, 6, 7,
// 10, 11, 14 or 15).
static s32 GameShiny(const u8* mon) {
    return Pokemon_IsShinyDvs(MON_DVS(mon)) != 0;
}

s32 Port_ShinyOf(const u8* mon, s32 game_shiny) {
    s16 v;
    if (mon == NULL || !ValidSpecies(MON_SPECIES(mon)) || HueMode() == HUE_OFF) {
        return game_shiny;
    }
    return hu_hue_get(Load(&sShinies), HueId(mon), &v) ? v != 0 : game_shiny;
}

s32 Port_MonShiny(const u8* mon) {
    return mon != NULL ? Port_ShinyOf(mon, GameShiny(mon)) : 0;
}

// LZ on the card: the other way round from what it shows now. 1 (it changed).
static s32 ShinyToggle(const u8* mon) {
    hu_hue_store* store = Load(&sShinies);
    hu_hue_id id = HueId(mon);
    s32 game = GameShiny(mon);
    s32 next = !Port_MonShiny(mon);
    if (next == game) {
        hu_hue_unset(store, id);
    } else {
        hu_hue_set(store, id, (s16)next);
    }
    Audio_PlayCue(next ? SFX_SCROLL : SFX_BACK);
    SaveFile(&sShinies);
    if (HueLog()) {
        fprintf(stderr, "[hue] species %d id %016llx shiny %d (game %d)\n", MON_SPECIES(mon), (unsigned long long)id,
                next, game);
    }
    return 1;
}

// The battle's presentation records (fragment79, sBattleSnapshotQueue: 30 records the engine writes ahead of what the screen
// shows, copied one at a time to sActiveSnapshot) carry each side's DVs, not the whole Pokémon, so what LZ chose rides
// beside them: set where a record takes a side's DVs from its party row, copied with the record, and read where the
// battle asks Pokemon_IsShinyDvs. 0: the game's own, else 1 + what to show (0 / 1).
#define BATTLE_RECORDS 30
static s8 sRecordShiny[BATTLE_RECORDS][2];
static s8 sShownShiny[2];

void Port_BattleRecordClear(s32 record) {
    if (record >= 0 && record < BATTLE_RECORDS) {
        sRecordShiny[record][0] = sRecordShiny[record][1] = 0;
    }
}

void Port_BattleRecordSide(s32 record, s32 side, const u8* row) {
    s32 game, shown;
    s8* slot;
    if (side != 0 && side != 1) {
        return;
    }
    if (record == -1) {
        slot = &sShownShiny[side];
    } else if (record >= 0 && record < BATTLE_RECORDS) {
        slot = &sRecordShiny[record][side];
    } else {
        return;
    }
    game = row != NULL && GameShiny(row);
    shown = row != NULL ? Port_ShinyOf(row, game) : game;
    *slot = shown != game ? (s8)(1 + shown) : 0;
}

void Port_BattleRecordShown(s32 record) {
    if (record >= 0 && record < BATTLE_RECORDS) {
        sShownShiny[0] = sRecordShiny[record][0];
        sShownShiny[1] = sRecordShiny[record][1];
    } else {
        sShownShiny[0] = sShownShiny[1] = 0;
    }
}

s32 Port_BattleShiny(s32 side, s32 game_shiny) {
    if ((side == 0 || side == 1) && sShownShiny[side] != 0) {
        return sShownShiny[side] - 1;
    }
    return game_shiny;
}

// ---- the picker ----

// L / R: a 15° step; Z: the game's own hue. 1 when the hue changed.
static s32 HueButtons(const u8* mon, u16 pressed) {
    hu_hue_store* store = Store();
    s32 species = MON_SPECIES(mon);
    hu_hue_id id = HueId(mon);
    s16 now = Resolve(id, species, GameShift(mon));
    s16 next, lo, hi;

    if (pressed & Z_TRIG) {
        if (!hu_hue_get(store, id, NULL)) {
            return 0; // already the game's own
        }
        hu_hue_unset(store, id);
        Audio_PlayCue(SFX_BACK);
    } else {
        s32 dir = (pressed & R_TRIG) ? 1 : -1;
        next = HueRange(species, &lo, &hi) ? hu_hue_step_in_range(now, dir, lo, hi) : hu_hue_step(now, dir);
        if (hu_hue_signed(next) == hu_hue_signed(now)) {
            Audio_PlayCue(SFX_BUZZ); // at an end of the species' range
            return 0;
        }
        hu_hue_set(store, id, next);
        Audio_PlayCue(SFX_SCROLL);
    }
    Save();
    return 1;
}

// The stick turns the hue smoothly, for the hues between L / R's steps: its tilt left / right sets the speed, from
// 1/64° an update at the edge of the dead zone to 3° an update at full tilt (squared, so a light touch is fine enough
// to land on single degrees). The D-pad's left / right move it by exactly 1° a press (and repeat while held, as the
// game's menus do). Restricted stops at the ends of the species' range. The file is written once both are let go.
// The game's own dead-zoned stick (stickXNorm, up to 64) drives it; the card claims the stick's X axis, so the analog to
// digital enhancement leaves it to the hue there (Port_HuePickerClaim).
// (The curve is hippodrome/hue_choice.h's hu_hue_stick_step, shared with Stadion and Plethron.)
static s32 sNudgeDirty;
static f32 sStickCarry; // the part of a unit not applied yet

// Turns the hue by `units` (1/64°). 1 when it changed; at an end of the species' range 0 (and a buzz, if `buzz`).
static s32 HueNudge(const u8* mon, s32 units, s32 buzz) {
    s32 species = MON_SPECIES(mon);
    hu_hue_id id = HueId(mon);
    s16 now = Resolve(id, species, GameShift(mon));
    s16 next, lo, hi;

    next = HueRange(species, &lo, &hi) ? hu_hue_turn_in_range(now, units, lo, hi) : hu_hue_turn(now, units);
    if (hu_hue_signed(next) == hu_hue_signed(now)) {
        if (buzz) {
            Audio_PlayCue(SFX_BUZZ); // at an end of the species' range
        }
        return 0;
    }
    if (hu_hue_crosses_step(now, next)) {
        Audio_PlayCue(SFX_SCROLL); // a tick each time it crosses one of L / R's steps
    }
    hu_hue_set(Store(), id, next);
    sNudgeDirty = 1;
    return 1;
}

static s32 HueStick(const u8* mon, f32 stick_x) {
    s32 units = hu_hue_stick_step(&sStickCarry, stick_x);
    return units != 0 ? HueNudge(mon, units, 0) : 0;
}

void Port_HuePickerClaim(void) {
    if (HueMode() != HUE_OFF) {
        Port_LZClaim();
        Port_StickClaim(PORT_STICK_X); // left / right turn the hue; up / down stay the D-pad's (the card's menu)
    }
}

s32 Port_HuePickerInput(const u8* mon, const ControllerState* cont) {
    s32 changed;

    if (mon == NULL || cont == NULL || !ValidSpecies(MON_SPECIES(mon)) || HueMode() == HUE_OFF) {
        return 0;
    }
    if (Port_LZPressed((s32)(cont - D_800CE060))) {
        return ShinyToggle(mon);
    }
    if (cont->buttonsPressed & (L_TRIG | R_TRIG | Z_TRIG)) {
        return HueButtons(mon, cont->buttonsPressed);
    }
    if (cont->buttonsRepeat & (L_JPAD | R_JPAD)) {
        s32 dir = (cont->buttonsRepeat & R_JPAD) ? 1 : -1;
        if ((cont->buttonsRepeat & (L_JPAD | R_JPAD)) == (L_JPAD | R_JPAD)) {
            return 0;
        }
        return HueNudge(mon, dir * HU_HUE_UNITS_PER_DEGREE, (cont->buttonsPressed & (L_JPAD | R_JPAD)) != 0);
    }
    changed = HueStick(mon, cont->stickXNorm);
    if (!changed && sNudgeDirty && cont->stickXNorm == 0.0f && !(cont->buttonsHeld & (L_JPAD | R_JPAD))) {
        sNudgeDirty = 0;
        Save(); // the stick and the D-pad were let go
    }
    return changed;
}

// ---- the hue bar ----

static void FillRect(s32 x, s32 y, s32 w, s32 h, u8 r, u8 g, u8 b, u8 a) {
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineMode(D_800D0510++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(D_800D0510++, 0, 0, r, g, b, a);
    gDPFillRectangle(D_800D0510++, x, y, x + w - 1, y + h - 1);
    gDPPipeSync(D_800D0510++);
}

// The game font (Font_SetActive's font 4, as the card's own labels) and the bar's layout
#define BAR_FONT 4
#define BAR_H 15
#define KEY_W 10

void Port_HuePickerDraw(s32 x, s32 y, s32 w, s32 h, const u8* mon) {
    char buf[16];
    s16 shift, lo = 0, hi = 0;
    s32 chosen, shiny_set, restricted, tw, lzw = 0;
    s32 dim_l = 0, dim_r = 0;
    s32 by = y + h - BAR_H;
    s32 species;
    hu_hue_id id;

    if (mon == NULL || !ValidSpecies(MON_SPECIES(mon)) || HueMode() == HUE_OFF) {
        return;
    }
    species = MON_SPECIES(mon);
    id = HueId(mon);
    chosen = hu_hue_get(Store(), id, &shift);
    shiny_set = hu_hue_get(Load(&sShinies), id, NULL);
    if (!chosen) {
        shift = GameShift(mon);
    }
    restricted = HueRange(species, &lo, &hi);
    if (restricted) {
        shift = hu_hue_clamp(shift, lo, hi);
        // compared as signed hues: the store keeps a choice modulo a full turn (-20 degrees comes back as 340)
        dim_l = hu_hue_at_limit(shift, -1, lo, hi);
        dim_r = hu_hue_at_limit(shift, 1, lo, hi);
    }
    if (restricted && hi - lo < 360) {
        snprintf(buf, sizeof buf, "%+d", hu_hue_signed(shift) / HU_HUE_UNITS_PER_DEGREE);
    } else {
        snprintf(buf, sizeof buf, "%d", hu_hue_degrees(shift));
    }
    if (hu_hue_degrees(shift) == 0) {
        snprintf(buf, sizeof buf, "0");
    }

    FillRect(x, by, w, BAR_H, 0x00, 0x00, 0x00, 0xA0);
    FillRect(x + 1, by + 1, KEY_W, BAR_H - 2, 0xFF, 0xFF, 0xFF, dim_l ? 0x18 : 0x48);
    FillRect(x + w - KEY_W - 1, by + 1, KEY_W, BAR_H - 2, 0xFF, 0xFF, 0xFF, dim_r ? 0x18 : 0x48);
    if (chosen) {
        // a Z key in the picture's top right corner while a hue is picked: Z goes back to the game's own
        FillRect(x + w - KEY_W - 2, y, KEY_W + 2, BAR_H, 0x00, 0x00, 0x00, 0xA0);
        FillRect(x + w - KEY_W - 1, y + 1, KEY_W, BAR_H - 2, 0xFF, 0xFF, 0xFF, 0x48);
    }
    if (shiny_set) {
        // an LZ key in the top left corner while LZ has made it shiny (or not shiny): LZ turns it back
        lzw = Font_MeasureTextExtent(BAR_FONT, 1, "LZ") + 4;
        FillRect(x, y, lzw + 2, BAR_H, 0x00, 0x00, 0x00, 0xA0);
        FillRect(x + 1, y + 1, lzw, BAR_H - 2, 0xFF, 0xFF, 0xFF, 0x48);
    }
    gSPDisplayList(D_800D0510++, D_80094E38); // the game's 2D state again

    Font_ResetDrawState();
    Font_SetActive(BAR_FONT, 1);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, dim_l ? 0x60 : 0xFF);
    Font_Printf(x + 1 + (KEY_W - Font_MeasureTextExtent(BAR_FONT, 1, "L")) / 2, by + 1, "L");
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, dim_r ? 0x60 : 0xFF);
    Font_Printf(x + w - KEY_W - 1 + (KEY_W - Font_MeasureTextExtent(BAR_FONT, 1, "R")) / 2, by + 1, "R");
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    tw = Font_MeasureTextExtent(BAR_FONT, 1, "%s", buf);
    Font_Printf(x + KEY_W + 1 + (w - 2 * (KEY_W + 1) - tw) / 2, by + 1, "%s", buf); // between the keys
    if (chosen) {
        Font_Printf(x + w - KEY_W - 1 + (KEY_W - Font_MeasureTextExtent(BAR_FONT, 1, "Z")) / 2, y + 1, "Z");
    }
    if (shiny_set) {
        Font_Printf(x + 3, y + 1, "LZ");
    }
    Font_EndDraw();
    gSPDisplayList(D_800D0510++, D_80094F50);
}
