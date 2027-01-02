#include "global.h"
#include "fragment79.h"
#include "move_effects.h" // PORT: a mod's own move effects
#include "geo.h"

/* mkdraft:BattleAnim_Initialize begin */
extern s32 sPrimaryAnimPhaseMode;
extern s32 sDigMoundEventPending;
// PORT: sBattleStageLightTints is declared in a header

// as1 orders the independent instructions of one block by the .loc line of the
// statement each came from, and statements on equal lines keep ugen order. ugen
// emits the `sw $zero, sDigMoundEventPending` store before the 0xFF `li`, so the li takes
// retail's position (after the byte pointer's address add, before that store)
// only when its line is later than the pointer's and no later than the store's.
// These directives pin those line numbers to this text instead of to the file
// position, so the schedule does not change when the function moves; the first
// anchors the body, the second is the line of the first 0xFF store.
//@{matching_notes/IDO_TRICKS.md}
#line 21

/* Resets battle animation queue, scale, and stage-tint globals and initializes the asset table, effect display pool, emitter pool, particle pool, and effect callbacks. */
void BattleAnim_Initialize(void) {
    u8 *c = (u8 *)(&sBattleStageLightTints);

    Port_MoveEffects_Reset(); // PORT
    sPrimaryAnimQueuedId = 0;
    sPrimaryAnimPending = 0;
    sSecondaryAnimPending = 0;
    sPrimaryAnimPhaseMode = 0;
    sBattleAnimDefaultScale.x = 1.0f;
    sBattleAnimDefaultScale.y = 1.0f;
    sBattleAnimDefaultScale.z = 1.0f;
    sDigMoundEventPending = 0;
#line 26
    c[0] = 0xFF;
    c[1] = c[0]; // FAKE: nine literal 0xFF stores score diff 80
    c[2] = c[1];
    c[4] = c[2];
    c[5] = c[4];
    c[6] = c[5];
    c[8] = c[6];
    c[9] = c[8] & 0xFFFF;  // FAKE: diff 50 without the truncation
    c[10] = c[9] & 0xFFFF; // FAKE: diff 50 without the truncation
    BattleAnim_ResetAssetTable();
    BattleAnim_InitEffectDisplayPool();
    ParticleEmitter_InitPool();
    Particle_InitPool();
    BattleAnim_InitEffectCallbackSlots();
    func_84105CA8();
}

/* mkdraft:BattleAnim_Initialize end */

extern s32 BattleAnimScript_Run(u16, u16);
extern s32 BattleAnim_StartProceduralEffect(s32, u16);

/* Dispatches a decoded 16-bit move animation word either to the bytecode script runner (below 0x2000) or to a procedural effect (0x2000+), setting persistence from bit 0x1000. */
s32 BattleAnim_DispatchAnimWord(u16 arg0, u16 arg1) {
    if (arg0 < MOVE_ANIM_WORD_EFFECT) {
        return BattleAnimScript_Run(arg0, arg1);
    }
    if (arg0 & MOVE_ANIM_WORD_EFFECT_PERSIST) {
        sProceduralEffectPersist = 1;
        return BattleAnim_StartProceduralEffect(arg0 - (MOVE_ANIM_WORD_EFFECT | MOVE_ANIM_WORD_EFFECT_PERSIST), arg1);
    }
    sProceduralEffectPersist = 0;
    return BattleAnim_StartProceduralEffect(arg0 - MOVE_ANIM_WORD_EFFECT, arg1);
}

/* Dispatches every 16-bit word in a zero-terminated move animation word list via BattleAnim_DispatchAnimWord. */
void BattleAnim_DispatchAnimWordList(u16 *arg0, u16 arg1) {
    u16 value;
    value = *arg0;
    while (value != 0) {
        BattleAnim_DispatchAnimWord(value, arg1);
        arg0++;
        value = *arg0;
    }
}

/* mkdraft:BattleAnim_ProcessPrimaryQueue begin */
extern s32 sPrimaryAnimPhaseMode;

// Dispatches on sPrimaryAnimPhaseMode for index sPrimaryAnimQueuedId: reads a 16-bit table word and
// either plays the list at D_84162A30[word] (0x8000 set) or forwards the word to
// BattleAnim_DispatchAnimWord, then clears sPrimaryAnimPending. Case 0 reads sMoveAnimRecords + index*8 and,
// when 0x4000 is set, re-indexes through D_84172A18; case 1 reads sMoveAnimRecords +
// index*8 and uses it as an index into D_84172A1A; case 2 reads
// D_84182A5E + index*8. Case 1 leaves its index load unnamed, so uopt keeps it
// as a one-use expression temporary in a `t` register (t5 in the retail body);
// naming it in a local puts it in a global web register instead (score 130).

// PORT: an effect word's pair (0x4000 set: sMoveAnimIndirectWords, else D_84172A18) and list (0x8000 set: sMoveAnimWordLists); the
// decomp indexed D_84172A18 / D_84162A30 with the flag bit in the index.
static u16 *Port_EffectPair(s32 word) {
    return (word & 0x4000) ? sMoveAnimIndirectWords[word - 0x4000] : D_84172A18[word];
}

static u16 *Port_EffectList(s32 word) {
    return sMoveAnimWordLists[word - 0x8000];
}

// PORT: for src/port/move_effects.cpp: what a move plays in a phase (-1: it has no such phase), and the Pokémon that is for
int Port_EffectWords(int move, int phase, unsigned short *words, int most) {
    s32 value = phase == PORT_EFFECTS_IMPACT ? sMoveAnimRecords[move].mode2Word : sMoveAnimRecords[move].animWord;
    s32 pair = phase != PORT_EFFECTS_IMPACT && !(value & 0x8000) && (value & 0x4000) != 0, count = 0;
    const u16 *list;
    if (phase == PORT_EFFECTS_CHARGE && !pair) return -1;
    if (pair) value = Port_EffectPair(value)[phase == PORT_EFFECTS_CHARGE];
    if (!(value & 0x8000)) {
        words[0] = value;
        return 1;
    }
    for (list = Port_EffectList(value); *list != 0 && count < most; list++) words[count++] = *list;
    return count;
}

extern S1_Vec3f *GeoRender_FindAnchorPosition(u8 *object, s16 id, S1_Vec3f *out);
void Port_EffectOwner(int anchor, f32 *place, int *yaw) {
    S1_Vec3f at;
    place[0] = sBattleAnimCurrentOwner->displayObject.unk_024.x;
    place[1] = 0.0f;
    place[2] = sBattleAnimCurrentOwner->displayObject.unk_024.z;
    *yaw = sBattleAnimCurrentOwner->displayObject.unk_01E.y;
    if (anchor < 0) return;
    if (!GeoRender_FindAnchorPosition((u8 *)sBattleAnimCurrentOwner, anchor, &at)) BattleActor_GetDefaultAnchorPosition(sBattleAnimCurrentOwner, &at.x);
    place[0] = at.x;
    place[1] = at.y;
    place[2] = at.z;
}

/* Processes the pending primary move animation request sPrimaryAnimQueuedId according to phase mode sPrimaryAnimPhaseMode (0 attack, 1 charge, 2 impact), resolving list and indirect words. */
void BattleAnim_ProcessPrimaryQueue(void) {
    s32 index;
    s32 flag;
    s32 value;

    if (sPrimaryAnimPending == 0) return;
    if (Port_MoveEffects_Play(sPrimaryAnimQueuedId, sPrimaryAnimPhaseMode == 2   ? PORT_EFFECTS_IMPACT // PORT
                                                    : sPrimaryAnimPhaseMode == 1 ? PORT_EFFECTS_CHARGE
                                                                                 : PORT_EFFECTS_STARTUP)) {
        sPrimaryAnimPending = 0;
        return;
    }
    switch (sPrimaryAnimPhaseMode) {
    case 0:
        index = sPrimaryAnimQueuedId;
        flag = sMoveAnimRecords[index].animWord;
        if (flag & 0x8000) {
            BattleAnim_DispatchAnimWordList(Port_EffectList(flag), index);
        } else if (flag & 0x4000) {
            value = Port_EffectPair(flag)[0];
            if (value & 0x8000) {
                BattleAnim_DispatchAnimWordList(Port_EffectList(value), index);
            } else {
                BattleAnim_DispatchAnimWord(value, index);
            }
        } else {
            BattleAnim_DispatchAnimWord(sMoveAnimRecords[index].animWord, index);
        }
        break;
    case 1:
        index = sPrimaryAnimQueuedId;
        value = Port_EffectPair(sMoveAnimRecords[index].animWord)[1];
        if (value & 0x8000) {
            BattleAnim_DispatchAnimWordList(Port_EffectList(value), index);
        } else {
            BattleAnim_DispatchAnimWord(value, index);
        }
        break;
    case 2:
        index = sPrimaryAnimQueuedId;
        value = sMoveAnimRecords[index].mode2Word;
        if (value & 0x8000) {
            BattleAnim_DispatchAnimWordList(Port_EffectList(value), index);
        } else {
            BattleAnim_DispatchAnimWord(value, index);
        }
        break;
    }
    sPrimaryAnimPending = 0;
}

/* mkdraft:BattleAnim_ProcessPrimaryQueue end */

/* mkdraft:BattleAnim_ProcessSecondaryQueue begin */
void BattleAnim_ProcessSecondaryQueue(void) {
    s32 idx;
    s32 value;

    if (sSecondaryAnimPending != 0) {
        idx = sSecondaryAnimQueuedId;
        value = sMoveAnimRecords[idx].animWord; // PORT: typed (were N64 strides)
        if (value & 0x8000) {
            BattleAnim_DispatchAnimWordList(Port_EffectList(value), idx);
        } else {
            BattleAnim_DispatchAnimWord(value, idx);
        }
        sSecondaryAnimPending = 0;
    }
}

/* mkdraft:BattleAnim_ProcessSecondaryQueue end */

/* Advances per-frame delay timers for waiting particles (unhiding models when ready) and increments frame age unk_7F for active unpaused particles. */
void Particle_TickFrameCounters(void) {
    BattleParticle *actor = sParticlePool;
    s32 i;
    S1_unk_D_86002F58_004_000 *model;
    BattleEffectLook *look;
    u32 flags;
    s32 timer;

    for (i = 0; i < 300; i++, actor++) {
        if (actor->active == 0) {
            continue;
        }
        flags = actor->flags;
        if (flags & 0x800) {
            timer = actor->unk_81;
            if (timer != 0) {
                timer = --actor->unk_81;
            }
            if (timer == 0) {
                Particle_ClearFlags(actor, 0x800);
                model = actor->model;
                if (model == NULL) {
                    continue;
                }
                if (actor->descriptor == NULL) {
                    continue;
                }
                look = ((BattleEffectEmitter *)actor->descriptor)->look; // PORT: typed (was descriptor + 0x14)
                if (look == NULL || look->modelId == 0) {
                    continue;
                }
                model->unk_000.unk_01 |= 1;
                if (look->animId != 0) {
                    actor->model->unk_000.unk_02 |= 0x20;
                }
            }
        } else if (!(flags & 0x80)) {
            actor->frame++;
        }
    }
}

/* Executes one full battle animation simulation frame: particle timers, camera snapshot, primary/secondary queues, emitters, particles, and procedural effects. */
void BattleAnim_UpdateFrame(S1_unk_D_86002F34_00C *arg0) { // PORT: a camera node (was u8 *)
    Particle_TickFrameCounters();
    BattleAnim_UpdateCamera(arg0);
    BattleAnim_ProcessPrimaryQueue();
    BattleAnim_ProcessSecondaryQueue();
    ParticleEmitter_TickAll();
    Particle_UpdatePool();
    BattleAnim_UpdateEffectCallbacks(arg0);
    // Observe the queues after their final update, without changing lifetime or
    // claiming that an actor callback finishing also drained its visual work.
    {
        extern int Port_XcheckVisualEnabled(void);
        extern void Port_XcheckVisualProbe(unsigned, unsigned, unsigned,
                                          unsigned, unsigned, unsigned);
        if (Port_XcheckVisualEnabled()) {
            unsigned updates = 0, draws = 0, particles = 0, spawns = 0;
            s32 i;
            for (i = 0; i < 8; i++) {
                if (sEffectUpdateCallbacks[i] != NULL) updates |= 1u << i;
                if (sEffectDrawCallbacks[i] != NULL) draws |= 1u << i;
            }
            if (sParticlePool != NULL) {
                for (i = 0; i < 300; i++) particles += sParticlePool[i].active != 0;
            }
            if (sParticleEmitterPool != NULL) {
                for (i = 0; i < 64; i++) spawns += (sParticleEmitterPool[i].flags & 1) != 0;
            }
            Port_XcheckVisualProbe(updates, draws, sBattleAnimScriptCursor != NULL,
                                  (sPrimaryAnimPending != 0) | ((sSecondaryAnimPending != 0) << 1),
                                  particles, spawns);
        }
    }
// PORT: D_80094908 is declared in a header
}

// PORT: Gfx_AllocDisplayList is declared in port_types.h

extern Gfx *D_800D0510;
extern unk_D_84190074 *sParticleMatrixPool; // PORT: a pointer (was s32)


// PORT: the effects in the world, without the flat ones on the screen. Their matrices go into a buffer of their own, or
// the ordinary drawing after this would find its 364 places used up.
extern Mtx *gPortMirrorMatrix; // 39C70.c
// (behind Particle_RenderWorld: in the world, with the camera in the projection matrix)
static void Port_DrawModEffects(S1_unk_D_86002F34_00C *scene) {
    Gfx *list = Port_MoveEffects_Models(scene->unk_60.mtxf.mf);
    if (list != NULL) gSPDisplayList(D_800D0510++, list);
}

static void Port_DrawMirroredEffects(S1_unk_D_86002F34_00C *scene) {
    unk_D_84190074 *matrices = sParticleMatrixPool;
    s32 used = sParticleMatrixPoolIndex;
    sParticleMatrixPool = Gfx_AllocDisplayList(0x5BE0);
    sParticleMatrixPoolIndex = 0;
    gSPPerspNormalize(D_800D0510++, scene->unk_24.perspNorm);
    gSPMatrix(D_800D0510++, PORT_PHYS(scene->unk_24.mtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
    gSPMatrix(D_800D0510++, PORT_PHYS(scene->unk_60.p_mtxf), G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
    gSPMatrix(D_800D0510++, gPortMirrorMatrix, G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
    gSPDisplayList(D_800D0510++, sParticleRenderSetupDL);
    Particle_RenderWorld(scene);
    Port_DrawModEffects(scene);
    gSPDisplayList(D_800D0510++, sParticleRenderCleanupDL);
    sParticleMatrixPool = matrices;
    sParticleMatrixPoolIndex = used;
}

/* Handles battle animation render sub-passes: allocates the 0x5BE0-byte matrix pool on pass 0, renders procedural effects plus 3D and 2D ortho particles on pass 3, and calls post-pass stub on pass 4. */
void BattleAnim_RenderPass(S1_unk_D_86002F34_00C *arg0, s32 arg1) { // PORT: a camera node (was u8 *)
    // Active scene transform state. Geo_NodePerspective reads the same
    // projection (0x24, 0x28) and camera (0x60) fields.
    //@src/340C0.c
    S1_unk_D_86002F34_00C *scene = D_80094908; // PORT: typed (was u8 *)

    switch (arg1) {
    case 0:
        sParticleMatrixPool = Gfx_AllocDisplayList(0x5BE0);
        sParticleMatrixPoolIndex = 0;
        break;
    case 1:
        break;
    case 2:
        break;
    case 3:
        if (gPortMirrorMatrix != NULL) { // PORT: the water of an arena mod mirrors the effects too (Port_DrawArena)
            Port_DrawMirroredEffects(scene);
            break;
        }
        BattleAnim_DrawEffectCallbacks(arg0);
        gSPPerspNormalize(D_800D0510++, scene->unk_24.perspNorm);
        gSPMatrix(D_800D0510++, PORT_PHYS(scene->unk_24.mtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
        gSPMatrix(D_800D0510++, PORT_PHYS(scene->unk_60.p_mtxf), G_MTX_NOPUSH | G_MTX_MUL | G_MTX_PROJECTION);
        gSPDisplayList(D_800D0510++, sParticleRenderSetupDL);
        Particle_RenderWorld(scene);
        Port_DrawModEffects(scene); // PORT
        gSPDisplayList(D_800D0510++, sParticleRenderCleanupDL);
        // Projection matrix occupies the last 0x60 bytes of the 0x5BE0-byte buffer.
        guOrtho((Mtx *)((u8 *)sParticleMatrixPool + 0x5B80), 0.0f, 320.0f, 0.0f, 240.0f, -2.0f, 2.0f, 1.0f);
        gSPMatrix(D_800D0510++, PORT_PHYS((u8 *)sParticleMatrixPool + 0x5B80), // PORT: was (s32 + 0x5B80) & 0x1FFFFFFF
                  G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
        Particle_RenderOrtho(arg0);
        gSPDisplayList(D_800D0510++, sParticleRenderCleanupDL);
        break;
    case 4:
        func_84105CF0();
        break;
    }
}

/* Top-level battle animation presentation event dispatcher routing init (0), per-frame update (2), and render passes (5). */
s32 BattleAnim_DispatchPresentation(s32 arg0, S1_unk_D_86002F34_00C *arg1, s32 arg2) { // PORT: arg1 is a camera node (was u8 *)
    switch (arg0) {
    case 0:
        BattleAnim_Initialize();
        break;
    case 2:
        BattleAnim_UpdateFrame(arg1);
        break;
    case 5:
        BattleAnim_RenderPass(arg1, arg2);
        break;
    }
    return 0;
}
