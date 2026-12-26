// The summary cards' 3D models (hippodrome-utils docs/specs/PARTY_SUMMARY_BARS.md, "Model"), as Stadion's
// card_models.c: every card shows its own copy of the Pokémon's model, animated, drawn by the game's own model
// renderer the way the rental and registration screens draw their model previews (43700.c ModelPreview_*: the preview
// scene D_80094C64, a camera, a light and the model node; the model and its idle animation loaded by the scene worker,
// 41B60.c, into a SceneLoadContext of the card's own). Compiled with the game code.
//
// The copies live outside the game's memory pools (host buffers of their own), so the battle's allocations do not
// change; each copy also carries its own species effect state (the model callback library keeps its particles in the
// model data). Each frame, after the battle's HUD, they are drawn into one off-screen picture per side (a
// libultraship framebuffer that summary_bars.cpp creates and shows: G_SETFB), one cell per card.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "geo.h"
#include "43700.h"
#include "memmap.h"
#include "main_pool.h"
#include "641E0.h"

#include "enhancements/enhancements.h"
#include "enhancements/card_models.h"
#include "interp.h"

#define CARD_LAYOUT_POOL 0x8000   // the preview scene's nodes
#define CARD_MODEL_BUFFER 0x60000 // the model and one animation (PokeIcon_AllocLoadContext's 0x26000, host-sized)
#define CARD_MODEL_DL_ROOM (0x8000 / 8 * (s32)sizeof(Gfx)) // a model's display list (N64 bytes, host-sized)
#define CARD_EFFECT_WARMUP 32 // frames a held model's species effects run before they hold (PortEnh_CardModelsDraw)
#define IDLE_ANIM 1 // the previews' idle (ModelPreview_RefreshSelection)
#define SPECIES_PIDGEOTTO 17
#define SPECIES_PIDGEOT 18

extern Gfx *D_800D0510; // the frame's display list
extern u8 D_80094C64;   // the model preview scene's geo layout
extern void *D_80126F40; // its model node, reported while it is built (ModelPreview_CaptureGeoNode)
extern void Gfx_ApplyScissorRect(void **);
extern s32 Gfx_GetDisplayListRemaining(void);
extern void Geo_RenderRootNode(u8 *node);
extern s32 ModelAnim_SetSpeed(u8 *object, s32 speed);
extern void ModelAnim_SetFrame(u8 *object, s16 frame);
extern s32 ModelAnim_IsFinished(void *object);
extern void ModelAnim_SetEventFrame(u8 *object, s16 frame);
extern void func_8003EF60(u8 *object); // the event track (the eyes' texture changes) held where it is
extern void ModelAnim_ResumeEventTrack(u8 *object); // ... and stepped again
extern u16 Port_ModelAnimEndFrame(const void *curve);
extern void Model_SetFogBlendColor(void *object, s32 r, s32 g, s32 b, u8 amount); // the model's material colour and amount
extern void ModelPreview_Update(u8 *state); // ModelPreview: rotation controls (off here) and the species' scale
extern u16 D_80094904; // the model frame counter (GeoRender_AdvanceFrameCounter): animations step once per new value
extern s16 D_80129078; // the species effects' clock (func_80070860, once per model drawn)
extern void Port_GuRandomSeed(unsigned int seed); // ultralib gu/random.c
extern unsigned int Port_GuRandomState(void);

typedef struct CardModel {
    const u8 *record;  // whose model it shows (a party row; another one's while transformed)
    u8 requested, loaded;
    s32 speed; // 16.16
    s16 species; // the model's species
    s16 anim;    // the animation bound (-1 none yet)
    s16 eyes;    // the event track bound (-1 none)
    u8 faintStarted, faintHeld;
    u16 faintFrame;           // frames since its fainting animation started
    PortEnhCardCues cues;     // what its battle model showed (cues.species 0: never in battle yet)
    u32 random; // the card's own guRandom state (its species effects draw from it: Moltres's embers)
    u16 frame;  // its own model frame counter (D_80094904)
    s16 tick;   // its own species effect clock (D_80129078)
    void *layoutMemory;
    void *layout; // the preview scene's root
    SceneLoadContext load;
    ModelPreviewState preview;
} CardModel;

static CardModel *sCards[2][HU_SIDE_MAX];

#define VALID(s, i) ((s) >= 0 && (s) <= 1 && (i) >= 0 && (i) < HU_SIDE_MAX)

static void FreeCard(s32 s, s32 i) {
    CardModel *c = sCards[s][i];
    if (c == NULL) return;
    if (c->requested && !c->loaded) {
        SceneLoader_WaitModelLoad(&c->load); // (wait for the worker: it writes into the buffer)
    }
    // Smooth motion's in-between pictures draw the last frames again, cards included: none may read this memory once
    // it is freed (an in-between picture being drawn finishes first)
    Port_InterpMapsChanged();
    if (c->load.modelBuffers[0] != NULL) {
        Port_VForgetRange(c->load.modelBuffers[0], CARD_MODEL_BUFFER); // the model and animation blobs
        free(c->load.modelBuffers[0]);
    }
    free(c->layoutMemory);
    free(c);
    sCards[s][i] = NULL;
}

void PortEnh_CardModelsFree(void) {
    s32 s, i;
    for (s = 0; s < 2; s++) {
        for (i = 0; i < HU_SIDE_MAX; i++) {
            FreeCard(s, i);
        }
    }
}

// Asks the scene worker for `record`'s model (its form, shininess and nickname colour, as the previews show it).
void PortEnh_CardModelsLoad(s32 side, s32 card, const u8 *record) {
    CardModel *c;
    void *pool;
    if (!VALID(side, card) || record == NULL) return;
    if (sCards[side][card] != NULL && sCards[side][card]->record == record) return;
    FreeCard(side, card);
    c = calloc(1, sizeof(CardModel));
    if (c == NULL) return;
    sCards[side][card] = c;
    c->record = record;
    c->species = (s16)Pokemon_GetDisplaySpecies((u8 *)record);
    c->anim = c->eyes = -1;
    c->layoutMemory = malloc(CARD_LAYOUT_POOL);
    PokeIcon_InitLoadContext(&c->load, 1, CARD_MODEL_BUFFER);
    c->load.modelBuffers[0] = malloc(CARD_MODEL_BUFFER);
    if (c->layoutMemory == NULL || c->load.modelBuffers[0] == NULL) {
        FreeCard(side, card);
        return;
    }
    // the preview scene (ModelPreview_BuildScene, in a pool of the card's own)
    pool = MainPool_InitState(c->layoutMemory, CARD_LAYOUT_POOL);
    D_80126F40 = NULL;
    c->layout = process_geo_layout((S1_MemoryBlock *)pool, &D_80094C64);
    c->preview.model = D_80126F40;
    if (c->layout == NULL || c->preview.model == NULL) {
        FreeCard(side, card);
        return;
    }
    c->preview.flags = 0; // no rotation controls, no turning, the model set when it has loaded (not at once)
    c->preview.clearColor = 1;
    c->preview.width = c->preview.height = PORT_ENH_CARD_CELL;
    c->preview.scale = 1.0f;
    c->preview.resource = &c->load;
    c->preview.layout = c->layout;
    ModelPreview_ClearSelection(&c->preview.selection);
    c->requested = (u8)ModelPreview_SetSelection((u8 *)&c->preview, 1, (intptr_t)record, 1);
    c->speed = 0x10000;
    c->random = 174823885u + (u32)(side * HU_SIDE_MAX + card) * 2654435761u;
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] card model: side %d card %d species %u requested %d\n", side, card, record[0],
                c->requested);
    }
}

s32 PortEnh_CardModelReady(s32 side, s32 card) {
    return VALID(side, card) && sCards[side][card] != NULL && sCards[side][card]->loaded &&
           Port_Enh_CardModelFramebuffer(side) > 0;
}

static void SetSpeed(CardModel *c, s32 speed) {
    if (c->speed != speed) {
        ModelAnim_SetSpeed(c->preview.model, speed);
        c->speed = speed;
    }
}

// Binds animation `anim` of the model's bank (loaded into the card's own animation buffer, as the battle loads its).
static void Play(CardModel *c, s32 anim, s32 speed) {
    if (c->anim != anim && ModelAnim_SetResourceAnimation(&c->load, c->preview.model, anim)) {
        c->anim = (s16)anim;
        c->speed = 0x10000; // (bound at normal speed)
    }
    SetSpeed(c, speed);
}

#define EYES_LAST 0x7FFF

// The eyes: event track `track` held on `frame` (EYES_LAST: its last frame), or none (-1). Battle_* set the frame and then
// hold the track (BattleAnim_ApplyFreezePose) or set it every frame; held here, the shown frame is the one set minus one
// (ModelAnim_SetEventFrame), so `frame` + 1 is set.
static void Eyes(CardModel *c, s32 track, s32 frame) {
    u8 *model = c->preview.model;
    s32 end;
    if (track < 0) {
        if (c->eyes >= 0) {
            ModelAnim_SetEventTrack(model, -1);
            ModelAnim_ResumeEventTrack(model);
            c->eyes = -1;
        }
        return;
    }
    if (c->eyes != track) {
        if (!ModelAnim_SetEventTrack(model, track)) return;
        c->eyes = (s16)track;
        if (Port_Enh_Log()) fprintf(stderr, "[enh] card model: species %d eyes: event track %d\n", c->species, track);
    }
    end = Port_ModelAnimEndFrame(((S1_unk_D_86002F58_004_000 *)model)->unk_054.unk_04);
    if (frame > end - 1) frame = end - 1;
    ModelAnim_SetEventFrame(model, (s16)(frame + 1));
    func_8003EF60(model);
}

// The look (the spec's "Model"), as the battle model shows it: idle (half speed when statused), held when not picked,
// tinted with the status colour; frozen: the species' frozen pose (held on frame 6 of its cue row 254, with its eyes);
// asleep: its own sleeping animation or the idle, with closed eyes; fainting: its fainting animation, started with the
// battle model's, with the eyes shut at the cue's frame, then held on its last frame, in grey. Cards whose Pokémon has
// not been in battle yet (so its cues are unknown) hold their pose for these.
static void SetLook(CardModel *c, const hu_card *card, const PortEnhCardCues *battle) {
    const hu_model_look look = hu_card_model_look(card, PORT_ENH_FAINT_FRAMES);
    const PortEnhCardCues *cues = (c->cues.species == c->species) ? &c->cues : NULL;
    const s32 inBattle = battle != NULL && battle->species == c->species;
    hu_rgb tint = look.tint;
    f32 amount = look.tint_amount;
    s32 eyes = -1, eyesFrame = EYES_LAST;
    if (inBattle) {
        c->cues = *battle;
        if (c->species == SPECIES_PIDGEOTTO || c->species == SPECIES_PIDGEOT) {
            // Their battle poses are flown (battle idle 0), not perched like the idle the cards frame (preview
            // idle 1): the frozen pose is above the card, so they hold their perched idle when frozen. (Their fainting
            // animation falls from there into the card, as the battle model's does.)
            c->cues.freezeAnim = -1;
        }
    }
    if (cues == NULL && inBattle) cues = &c->cues;
    if (look.anim != HU_ANIM_FAINT) c->faintStarted = c->faintHeld = 0;
    switch (look.anim) {
    case HU_ANIM_FAINT:
        if (c->faintHeld) {
            eyes = c->eyes; // (as they were when it finished)
            eyesFrame = (cues != NULL) ? cues->faintEyesFrame : EYES_LAST;
            break;
        }
        if (!c->faintStarted && cues != NULL && cues->faintAnim >= 0 &&
            (!inBattle || battle->battleAnim == cues->faintAnim)) {
            c->faintStarted = 1; // with the battle model's (or now, if it has left the field)
            if (Port_Enh_Log()) fprintf(stderr, "[enh] card model: species %d fainting (animation %d)\n", c->species, cues->faintAnim);
            c->faintFrame = 0;
            c->anim = -1; // (from its start)
            Play(c, cues->faintAnim, 0x10000);
        }
        if (c->faintStarted) {
            c->faintFrame++;
            if (cues->faintEvents >= 0 && c->faintFrame >= cues->faintEyesFrame) {
                eyes = cues->faintEvents;
                eyesFrame = cues->faintEyesFrame;
            }
            if (ModelAnim_IsFinished(c->preview.model)) {
                c->faintHeld = 1;
                SetSpeed(c, 0);
                if (Port_Enh_Log()) fprintf(stderr, "[enh] card model: species %d fainted after %d frames\n", c->species, c->faintFrame);
            }
        } else if (cues == NULL || cues->faintAnim < 0) {
            c->faintHeld = 1; // (its fainting animation is not known: it stops where it is)
            SetSpeed(c, 0);
        } else {
            Play(c, IDLE_ANIM, 0x10000); // idling until the battle model faints
        }
        break;
    case HU_ANIM_SLEEP:
        if (cues != NULL && cues->sleepAnim >= 0) {
            Play(c, cues->sleepAnim, 0x10000);
            if (cues->noEyeTrack && ModelAnim_IsFinished(c->preview.model)) ModelAnim_SetFrame(c->preview.model, 0);
            if (!cues->noEyeTrack || c->species == 0x6E) eyes = cues->sleepEvents; // (0x6E: Weezing; BattleAnim_ApplySleepPose)
        } else {
            Play(c, IDLE_ANIM, (s32)(look.anim_speed * 0x10000));
            if (cues != NULL) eyes = cues->sleepEvents;
        }
        break;
    case HU_ANIM_FROZEN:
        if (cues != NULL && cues->freezeAnim >= 0) {
            Play(c, cues->freezeAnim, 0);
            ModelAnim_SetFrame(c->preview.model, cues->freezeFrame);
            eyes = cues->freezeEvents;
            eyesFrame = cues->freezeFrame - 1; // (BattleAnim_ApplyFreezePose sets the frame, then holds the track)
        } else {
            if (c->anim < 0) Play(c, IDLE_ANIM, 0);
            SetSpeed(c, 0); // the pose it has, held
        }
        break;
    case HU_ANIM_HOLD:
        if (c->anim != IDLE_ANIM) Play(c, IDLE_ANIM, 0);
        SetSpeed(c, 0);
        break;
    default:
        Play(c, IDLE_ANIM, (s32)(look.anim_speed * 0x10000));
        break;
    }
    Eyes(c, eyes, eyesFrame);
    if (look.anim == HU_ANIM_FAINT) {
        tint.r = tint.g = tint.b = 0x80;
        amount = c->faintHeld ? 0.7f : 0.0f;
    }
    Model_SetFogBlendColor(c->preview.model, tint.r, tint.g, tint.b,
                  (u8)(amount <= 0.0f ? 0 : amount >= 1.0f ? 0xFF : (s32)(amount * 0xFF)));
}

static void SetFramebuffer(s32 fb) {
    gDPPipeSync(D_800D0510++);
    if (fb > 0) {
        gsSPSetFB(D_800D0510, fb);
    } else {
        gsSPResetFB(D_800D0510);
    }
    D_800D0510++;
}

void PortEnh_CardModelsDraw(const hu_side sides[2], const PortEnhCardCues cues[2]) {
    s32 s, i;
    // PORT_NO_CARD_MODELS=1: the models are not drawn (a run nobody looks at, drawing off: they are about half of a
    // battle frame's CPU there; the code only the models run goes unreached then)
    static int sOff = -1;
    if (sOff < 0) sOff = getenv("PORT_NO_CARD_MODELS") != NULL;
    if (sOff) return;
    for (s = 0; s < 2; s++) {
        const s32 fb = Port_Enh_CardModelFramebuffer(s);
        s32 any = 0;
        // finished loads: the model and its idle animation set (ModelPreview_RefreshSelection; waits for the animation)
        for (i = 0; i < sides[s].count && i < HU_SIDE_MAX; i++) {
            CardModel *c = sCards[s][i];
            if (c != NULL && c->requested && !c->loaded && SceneLoader_PollModelLoad(&c->load)) {
                if (c->load.loadedModel != NULL) {
                    ModelPreview_RefreshSelection(&c->preview);
                    c->loaded = 1;
                    c->speed = 0x10000;
                    c->anim = IDLE_ANIM; // (ModelPreview_RefreshSelection binds it)
                    if (Port_Enh_Log()) fprintf(stderr, "[enh] card model: side %d card %d loaded\n", s, i);
                } else {
                    c->requested = 0; // (the worker found no model)
                }
            }
            any |= (c != NULL && c->loaded);
        }
        // no room for the cards in the window (a 16:9 picture in a 16:9 window): twelve models nobody would see
        if (fb <= 0 || !any || !Port_Enh_CardsShown()) continue;
        SetFramebuffer(fb);
        for (i = 0; i < sides[s].count && i < HU_SIDE_MAX; i++) {
            CardModel *c = sCards[s][i];
            S1_unk_D_86002F34_00C *camera;
            s32 left = i * PORT_ENH_CARD_CELL;
            if (c == NULL || !c->loaded) continue;
            // a model takes up to ~32 KB of the frame's display list: with less room left it is not drawn this frame
            // (its cell keeps the last picture)
            if (Gfx_GetDisplayListRemaining() < CARD_MODEL_DL_ROOM) continue;
            SetLook(c, &sides[s].cards[i], (cues != NULL && cues[s].card == i) ? &cues[s] : NULL);
            camera = ((S1_GraphNode *)c->layout)->unk_0C;
            GeoCamera_SetViewport(camera, left, 0, PORT_ENH_CARD_CELL, PORT_ENH_CARD_CELL);
            GeoCamera_SetPerspective(camera, 30.0f, 100.0f, 12800.0f);
            gDPPipeSync(D_800D0510++);
            gDPSetCycleType(D_800D0510++, G_CYC_FILL);
            gDPSetRenderMode(D_800D0510++, G_RM_NOOP, G_RM_NOOP2);
            gDPSetScissor(D_800D0510++, G_SC_NON_INTERLACE, left, 0, left + PORT_ENH_CARD_CELL, PORT_ENH_CARD_CELL);
            gDPSetFillColor(D_800D0510++,
                            (GPACK_RGBA5551(0x30, 0x3C, 0x60, 1) << 16) | GPACK_RGBA5551(0x30, 0x3C, 0x60, 1));
            gDPFillRectangle(D_800D0510++, left, 0, left + PORT_ENH_CARD_CELL - 1, PORT_ENH_CARD_CELL - 1);
            gDPPipeSync(D_800D0510++);
            gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
            ModelPreview_Update((u8 *)&c->preview); // (the species' scale)
            // The battle's own models must look and move as without the cards: the cards run on their own frame
            // counter and effect clock (the battle's texture animations, the wing flames, are timed by both), and the
            // model callback library's species effects draw from a guRandom state of their own (the battle's
            // effects and the random team rolls draw from the game's). Drawing a card also copies its frame counter
            // into the particles' frame words (FrameCounter_Update: D_80128C00 and the masks, shifts and divisions of it up to
            // D_80128C54; ParticleMath_RandomRange adds D_80128C00 to its draws), so those are put back too: left at the last card's
            // counter, the battle's own particles drew other random numbers than the original's (Cotton Spore's
            // puffs spread to other places).
            // A held model (not picked, frozen, fainted: speed 0) keeps its frame counter, so its species effects
            // hold too: the library steps and spawns its particles only on a new frame (ModelRenderer_AdvanceFrame sets the pool
            // header's flag from D_80094904) and picks its texture frames from the counter (Moltres's flames). A model
            // held from its first frame runs CARD_EFFECT_WARMUP frames first, so it holds effects to show (Gastly's
            // gas, Weezing's smoke: their particles live up to 16 frames); its pose does not move meanwhile.
            {
                const unsigned int random = Port_GuRandomState();
                const u16 frame = D_80094904;
                const s16 tick = D_80129078;
                const u32 particleFrame = D_80128C00;
                const s32 held = (c->speed == 0 && c->frame >= CARD_EFFECT_WARMUP);
                Port_GuRandomSeed(c->random);
                D_80094904 = held ? c->frame : ++c->frame;
                D_80129078 = c->tick;
                Geo_RenderRootNode(c->layout);
                c->random = Port_GuRandomState();
                if (!held) c->tick = D_80129078;
                D_80129078 = tick;
                // (the 21 words after D_80128C00 all follow from it: the game's function sets them again. Copying them as
                // one block from &D_80128C00, a single u32, is what macOS's checked memcpy aborts on.)
                D_80094904 = particleFrame;
                FrameCounter_Update();
                D_80094904 = frame;
                Port_GuRandomSeed(random);
            }
        }
        SetFramebuffer(0);
    }
    Gfx_ApplyScissorRect((void **)&D_800D0510); // the game's own scissor again
}
