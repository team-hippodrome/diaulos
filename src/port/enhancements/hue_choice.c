// Hue choice (hippodrome-utils docs/specs/HUE_CHANGE.md): every Pokémon gets a colour the player can pick, kept in
// <flash save>.hue beside the save (hippodrome/hue_choice.h). Stadium 2 turns a nicknamed Pokémon's colour by a hue
// worked out from its nickname, OT ID and OT name (func_8003F5AC, and func_8003F6E0 for Transform); a stored choice
// replaces that hue wherever the game asks those two for it (the team entry card and lists, the order screen, battle,
// the lab, the mini-games). The picker is on the Pokémon card of the team entry screen (fragment14: a rental, a Game
// Boy Pokémon or a registered team's Pokémon before a cup, a castle or Free Battle): L / R step the hue round the
// colour wheel by 15°, the stick turns it smoothly and Z goes back to the game's own hue.
//
// Restricted (the default, as the spec asks for Stadium 1 and 2) keeps the picker inside the species' own nickname
// hue range, the two s16 in degrees of the species table D_801270B0 that func_8004B920 returns; Unrestricted allows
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

#include "DiaulosPort.h"
#include "enhancements/hue_choice.h"

#include <hippodrome/hue_choice.h>
#include <hippodrome/trainer_memory.h> // enum hu_game

extern int32_t CVarGetInteger(const char* name, int32_t defaultValue); // libultraship's console variables

// The party record's bytes (the layout func_8003F5AC reads, unk_func_8003F5AC_arg1)
#define MON_SPECIES(mon) ((mon)[0])
#define MON_OT_ID(mon) (*(const u16*)((mon) + 0x06))
#define MON_DVS(mon) (*(const u16*)((mon) + 0x16)) // as func_8006456C's shiny check reads them

#define SPECIES_LAST 251

// Menu sounds (func_800226C0 cues as the card's own menu uses them)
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

// ---- the store, beside the save ----

static hu_hue_store* sStore;
static char sPath[1024];

static hu_hue_store* Store(void) {
    hu_hue_io r;
    if (sStore != NULL) {
        return sStore;
    }
    sStore = hu_hue_store_new();
    snprintf(sPath, sizeof sPath, "%s.hue", Port_FlashFilePath());
    r = hu_hue_load(sStore, sPath);
    if (r == HU_HUE_CORRUPT || r == HU_HUE_IO_ERROR) {
        // keep the damaged file as <file>.bad, so the next write does not lose what was in it
        char bad[1040];
        snprintf(bad, sizeof bad, "%s.bad", sPath);
        remove(bad);
        rename(sPath, bad);
        fprintf(stderr, "[hue] %s could not be read (%d), kept as %s\n", sPath, (int)r, bad);
    }
    return sStore;
}

static void Save(void) {
    if (sStore == NULL || !hu_hue_dirty(sStore)) {
        return;
    }
    if (hu_hue_save(sStore, sPath) != HU_HUE_OK) {
        fprintf(stderr, "[hue] could not write %s\n", sPath);
    }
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
    *lo = func_8004B920(species, 0);
    *hi = func_8004B920(species, 1);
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

s16 Port_HueShift(const u8* mon, s32 species, s16 game_shift) {
    hu_hue_id id;
    s16 v;

    if (mon == NULL || sBypass || !ValidSpecies(MON_SPECIES(mon)) || !ValidSpecies(species) || HueMode() == HUE_OFF) {
        return game_shift;
    }
    id = HueId(mon);
    v = Resolve(id, species, game_shift);
    if (HueLog()) {
        static hu_hue_id logged[64];
        static s32 n;
        s32 i;
        for (i = 0; i < n && logged[i] != id; i++) {
        }
        if (i == n && n < 64) {
            logged[n++] = id;
            fprintf(stderr, "[hue] species %d (range of %d) id %016llx game %d -> %d\n", MON_SPECIES(mon), species,
                    (unsigned long long)id, game_shift, v);
        }
    }
    return v;
}

// The hue the game itself gives `mon` (func_8003F5AC without the player's choice).
static s16 GameShift(const u8* mon) {
    ColorAdjustment v;
    sBypass = 1;
    v = func_8003F5AC((unk_func_8003F5AC_arg1*)mon);
    sBypass = 0;
    return v.unk_00;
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
        func_800226C0(SFX_BACK);
    } else {
        s32 dir = (pressed & R_TRIG) ? 1 : -1;
        next = HueRange(species, &lo, &hi) ? hu_hue_step_in_range(now, dir, lo, hi) : hu_hue_step(now, dir);
        if (hu_hue_signed(next) == hu_hue_signed(now)) {
            func_800226C0(SFX_BUZZ); // at an end of the species' range
            return 0;
        }
        hu_hue_set(store, id, next);
        func_800226C0(SFX_SCROLL);
    }
    Save();
    return 1;
}

// The stick turns the hue smoothly, for the hues between L / R's steps: its tilt left / right sets the speed, from
// 1/64° an update at the edge of the dead zone to 3° an update at full tilt (squared, so a light touch is fine enough
// to land on single degrees). Restricted stops at the ends of the species' range. The file is written once the stick
// is let go. The game's own dead-zoned stick (stickXNorm, up to 64) drives it.
#define HUE_STICK_FULL 64.0f
#define HUE_STICK_MAX_UNITS 192.0f

static s32 sStickDirty;
static f32 sStickCarry; // the part of a unit not applied yet

static s32 HueStick(const u8* mon, f32 stick_x) {
    s32 species = MON_SPECIES(mon);
    hu_hue_id id;
    s16 now, next, lo, hi;
    f32 t, d;
    s32 units;

    if (stick_x == 0.0f) {
        sStickCarry = 0.0f;
        if (sStickDirty) {
            sStickDirty = 0;
            Save();
        }
        return 0;
    }
    t = stick_x / HUE_STICK_FULL;
    if (t > 1.0f) t = 1.0f;
    if (t < -1.0f) t = -1.0f;
    d = t * (t < 0.0f ? -t : t) * HUE_STICK_MAX_UNITS;
    if (d > -1.0f && d < 1.0f) d = (d < 0.0f) ? -1.0f : 1.0f; // never stalls inside the live range
    sStickCarry += d;
    units = (s32)sStickCarry;
    sStickCarry -= (f32)units;
    if (units == 0) {
        return 0;
    }
    id = HueId(mon);
    now = Resolve(id, species, GameShift(mon));
    next = (s16)(hu_hue_signed(now) + units);
    if (HueRange(species, &lo, &hi)) {
        next = hu_hue_clamp(next, lo, hi);
    }
    if (hu_hue_signed(next) == hu_hue_signed(now)) {
        return 0; // at an end of the species' range
    }
    if (hu_hue_degrees(now) / 15 != hu_hue_degrees(next) / 15) {
        func_800226C0(SFX_SCROLL); // a tick each time it crosses one of L / R's steps
    }
    hu_hue_set(Store(), id, next);
    sStickDirty = 1;
    return 1;
}

s32 Port_HuePickerInput(const u8* mon, const ControllerState* cont) {
    if (mon == NULL || cont == NULL || !ValidSpecies(MON_SPECIES(mon)) || HueMode() == HUE_OFF) {
        return 0;
    }
    if (cont->buttonsPressed & (L_TRIG | R_TRIG | Z_TRIG)) {
        return HueButtons(mon, cont->buttonsPressed);
    }
    return HueStick(mon, cont->stickXNorm);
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

// The game font (func_800496A4's font 4, as the card's own labels) and the bar's layout
#define BAR_FONT 4
#define BAR_H 15
#define KEY_W 10

void Port_HuePickerDraw(s32 x, s32 y, s32 w, s32 h, const u8* mon) {
    char buf[16];
    s16 shift, lo = 0, hi = 0;
    s32 chosen, restricted, tw;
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
    if (!chosen) {
        shift = GameShift(mon);
    }
    restricted = HueRange(species, &lo, &hi);
    if (restricted) {
        shift = hu_hue_clamp(shift, lo, hi);
        // compared as signed hues: the store keeps a choice modulo a full turn (-20 degrees comes back as 340)
        dim_l = hu_hue_signed(hu_hue_step_in_range(shift, -1, lo, hi)) == hu_hue_signed(shift);
        dim_r = hu_hue_signed(hu_hue_step_in_range(shift, 1, lo, hi)) == hu_hue_signed(shift);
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
    gSPDisplayList(D_800D0510++, D_80094E38); // the game's 2D state again

    func_800498C4();
    func_800496A4(BAR_FONT, 1);
    func_8004972C(0xFF, 0xFF, 0xFF, dim_l ? 0x60 : 0xFF);
    func_800495BC(x + 1 + (KEY_W - func_80049148(BAR_FONT, 1, "L")) / 2, by + 1, "L");
    func_8004972C(0xFF, 0xFF, 0xFF, dim_r ? 0x60 : 0xFF);
    func_800495BC(x + w - KEY_W - 1 + (KEY_W - func_80049148(BAR_FONT, 1, "R")) / 2, by + 1, "R");
    func_8004972C(0xFF, 0xFF, 0xFF, 0xFF);
    tw = func_80049148(BAR_FONT, 1, "%s", buf);
    func_800495BC(x + KEY_W + 1 + (w - 2 * (KEY_W + 1) - tw) / 2, by + 1, "%s", buf); // between the keys
    if (chosen) {
        func_800495BC(x + w - KEY_W - 1 + (KEY_W - func_80049148(BAR_FONT, 1, "Z")) / 2, y + 1, "Z");
    }
    func_800499EC();
    gSPDisplayList(D_800D0510++, D_80094F50);
}
